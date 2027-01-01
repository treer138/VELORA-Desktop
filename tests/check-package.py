"""Static checks for the CPU auto-installer (pefile, capstone)."""
from pathlib import Path
import pefile as pe, capstone as cs, zipfile, collections
out=Path(__file__).resolve().parents[1]/'build'
def check(name):
    p=pe.PE(str(out/name))
    if name in ('base.exe','adaptive.exe','Velora-Setup.exe'):
        version=p.VS_FIXEDFILEINFO[0]
        assert version.ProductVersionMS==0x10000 and version.ProductVersionLS==3
    setup=name=='Velora-Setup.exe'
    assert p.FILE_HEADER.Machine==(0x14c if setup else 0x8664)
    vector=name in ('adaptive.exe','Velora-CPU-Test.exe')
    assert p.OPTIONAL_HEADER.Subsystem==(3 if name=='Velora-CPU-Test.exe' else 2)
    decoder=cs.Cs(cs.CS_ARCH_X86,cs.CS_MODE_32 if setup else cs.CS_MODE_64)
    decoder.detail=True
    groups=collections.Counter()
    packed=0
    for sec in p.sections:
        if not sec.Characteristics & 0x20000000: continue
        data=sec.get_data()[:sec.Misc_VirtualSize]
        end=0
        for ins in decoder.disasm(data,0):
            groups.update(decoder.group_name(g) for g in ins.groups)
            end+=ins.size
            if ins.mnemonic in ('vmulpd','vaddpd','vsubpd') and 'ymm' in ins.op_str:packed+=1
            if not vector:assert not ins.mnemonic.startswith('v'),ins.mnemonic
        assert len(data)==end, (name,len(data),end)
    print(name,dict(groups),packed,"packed double operations")
    if vector:assert packed>20
    assert not any(groups[k] for k in ('avx512','bmi2','fma','fma4','sse41','sse42','sse3','ssse3'))
    assert bool(groups['avx2'])==vector
    imports={e.dll.lower():{i.name for i in e.imports} for e in p.DIRECTORY_ENTRY_IMPORT}
    if name in ('base.exe','adaptive.exe'):assert imports[b'core.dll']=={b'v4_process'}
    if setup:
        assert b'core.dll' not in imports
        content={(t.id,r.id):p.get_data(l.data.struct.OffsetToData,l.data.struct.Size)
            for t in p.DIRECTORY_ENTRY_RESOURCE.entries for r in t.directory.entries for l in r.directory.entries}
        assert b'asInvoker' in content[24,1]
        for i,n in enumerate(('base.exe','adaptive.exe','core.dll','Notices.txt'),201):
            assert content[10,i]==(out/n).read_bytes()
for f in ('base.exe','adaptive.exe','core.dll','Velora-CPU-Test.exe','Velora-Setup.exe'):check(f)
with zipfile.ZipFile(out/'VELORA-Desktop-1.0.0-beta.3-windows-x64.zip') as z:
    assert z.testzip() is None
    assert z.read('Velora-Setup.exe')==(out/'Velora-Setup.exe').read_bytes()
    assert set(z.namelist())=={'Velora-Setup.exe','Notices.txt','00-시작하기.txt','CPU-Test/core.dll','CPU-Test/Velora-CPU-Test.exe'}
    for n in ('core.dll','Velora-CPU-Test.exe'):assert z.read('CPU-Test/'+n)==(out/n).read_bytes()
print('CPU instruction groups, architecture, embedded payloads and archive OK')
