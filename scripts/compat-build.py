"""Build the offline Windows package from the verified Beta 2 DSP.
Run with Blood 0.0.30, Python 3, pefile 2024.8.26 and Zig 0.13.0, on Mac or Windows.
The published unmodified release ZIP must be at build/beta2.zip.
"""
from pathlib import Path
import os, sys, subprocess, struct, hashlib, zipfile, pefile, shutil
root=Path(__file__).resolve().parents[1]
out=root/'build'
src=root/'src/windows'
zig=shutil.which(os.environ.get('ZIG','zig'))
def run(*args):
    subprocess.run([zig,*args],cwd=src,check=True)
def record(t,r,l,data):
    return struct.pack('<IIHHHHIHHII',len(data),32,65535,t,65535,r,0,0x1030 if data else 0,l,0,0)+data+bytes(-len(data)%4)
def build():
    assert subprocess.check_output([zig,'version'],text=True).strip()=='0.13.0'
    archive=out/'beta2.zip'
    if hashlib.sha256(archive.read_bytes()).hexdigest()!='80ea0a88a3af71e0601a072b646a473619b17d7052e1d2252b7bfa5c48fc5b8a':
        raise ValueError('Unexpected Beta 2 release ZIP')
    with zipfile.ZipFile(archive) as z:
        (out/'core.dll').write_bytes(z.read('core.dll'))
        original=pefile.PE(data=z.read('Velora.exe'))
    # Keep the icons from the pinned archive. Update both fixed and localized
    # version fields in its resource template for the macOS cross-build.
    res=resources(original,{3,6,14})
    version=resources(original,{16})[32:]
    fixed=struct.pack('<IIII',0x10000,2,0x10000,2)
    assert version.count(fixed)==1
    version=version.replace(fixed,struct.pack('<IIII',0x10000,3,0x10000,3))
    for old,new in [('beta.2','beta.3'),('Beta 2','Beta 3')]:
        version=version.replace(old.encode('utf-16le'),new.encode('utf-16le'))
    (out/'ui.res').write_bytes(res+version)
    buildHosts()
def resources(original,types):
    res=record(0,0,0,b'')
    for t in original.DIRECTORY_ENTRY_RESOURCE.entries:
        if t.id not in types: continue
        for r in t.directory.entries:
            for l in r.directory.entries:
                data=original.get_data(l.data.struct.OffsetToData,l.data.struct.Size)
                res+=record(t.id,r.id,l.id,data)
    return res
def buildHosts():
    (out/'core.def').write_text('LIBRARY core.dll\nEXPORTS\nv4_process\nv4_energy\n')
    run('dlltool','-m','i386:x86-64','-d',out/'core.def','-l',out/'core.lib')
    subprocess.run([sys.executable,root/'scripts/math-object.py',out/'math.obj','--windows'],check=True)
    for adaptive in (False,True):
        run('cc','-target','x86_64-windows-gnu','-mcpu=baseline',*(['-DVELORA_ADAPTIVE',out/'math.obj'] if adaptive else []),'windows.c',out/'ui.res',out/'core.lib','-ffp-contract=off','-O2','-s','-lole32','-luuid','-ladvapi32','-lshell32','-lcomctl32','-lcomdlg32','-lgdi32','-luser32','-Wl,--subsystem,windows','-o',out/('adaptive.exe' if adaptive else 'base.exe'))
    package()
def package():
    run('cc','-target','x86_64-windows-gnu','-mcpu=baseline','-DVELORA_ADAPTIVE',root/'tests/compare.c',out/'math.obj',out/'core.lib','-ffp-contract=off','-O2','-s','-luser32','-o',out/'Velora-CPU-Test.exe')
    res=resources(pefile.PE(str(out/'base.exe')),{3,14,16})
    res+=record(24,1,0,(src/"setup.manifest").read_bytes())
    legal=[root/'LICENSE',root/'THIRD_PARTY_NOTICES.md',*sorted((root/'licenses').glob('*'))]
    (out/'Notices.txt').write_bytes(b'\r\n\r\n'.join(f.name.encode()+b'\r\n'+f.read_bytes() for f in legal))
    for key,file in enumerate(['base.exe','adaptive.exe','core.dll','Notices.txt'],201):
        res+=record(10,key,0,(out/file).read_bytes())
    (out/'setup.res').write_bytes(res)
    run('cc','-target','x86-windows-gnu','-mcpu=baseline','setup.c',out/'setup.res','-O2','-s','-lole32','-luuid','-lshell32','-luser32','-Wl,--subsystem,windows','-o',out/'Velora-Setup.exe')
    with zipfile.ZipFile(out/'VELORA-Desktop-1.0.0-beta.3-windows-x64.zip','w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        z.write(out/'Velora-Setup.exe','Velora-Setup.exe')
        z.writestr('00-시작하기.txt',(root/'docs/windows-auto.txt').read_text(encoding='utf-8').replace('\n','\r\n').encode('utf-8-sig'))
        z.write(out/'Notices.txt','Notices.txt')
        for f in ('core.dll','Velora-CPU-Test.exe'):z.write(out/f,'CPU-Test/'+f)
if __name__=='__main__':
    if len(sys.argv)==3 and sys.argv[1]=='--package':
        out=Path(sys.argv[2]).resolve()
        package()
    elif len(sys.argv)==1:build()
    else:raise SystemExit("usage: compat-build.py [--package build-directory]")
