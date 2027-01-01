"""Use the exact same Blood 0.0.30 math functions for the vector and reference DSP."""
from pathlib import Path
import os, re, subprocess, sys, tempfile
def build(out,windows):
    out=Path(out).resolve()
    env=dict(os.environ,BLOOD_CPU='none')
    with tempfile.TemporaryDirectory() as work:
        root=Path(work)
        (root/'package.blood').write_text('Package { name: "velmath", version: "0.1.0" }\n')
        (root/'main.blood').write_text('namespace velmath\npub fn main() { assert 10.0f64.pow(0.75).tanh()>0.5 }\n')
        args=['--target','x86_64-pc-windows-msvc'] if windows else []
        subprocess.run(['blood','build','velmath.main','--offline','--emit','ir',*args,'-o','ir'],cwd=root,env=env,check=True)
        ir=next(p.read_text(encoding='utf-8') for p in (root/'ir').glob('*shard_std*.ll') if 'define hidden fastcc noundef double @blood$std.f64.tanh$' in p.read_text(encoding='utf-8'))
        # The math shard contains its tables. Internalize them for standalone
        # linking. Add two C calling convention wrappers, leaving the kernels intact.
        ir=ir.replace('available_externally hidden constant','internal constant').replace('define hidden fastcc','define internal fastcc')
        for name,params,arguments in [('pow','double %x, double %y','double %x, double %y'),('tanh','double %x','double %x')]:
            symbol=re.search(r'define internal fastcc noundef double (@blood\$std\.f64\.'+name+r'\$[a-f0-9]+)\(',ir)[1]
            ir+='\ndefine double @ve_'+name+'('+params+') {\n  %v = call fastcc double '+symbol+'('+arguments+')\n  ret double %v\n}\n'
        (root/'functions.ll').write_text(ir,encoding='utf-8')
        cc=[os.environ.get('ZIG','zig'),'cc','-target','x86_64-windows-gnu','-mcpu=baseline'] if windows else ['clang','-mmacosx-version-min=15.0']
        subprocess.run([*cc,'-ffp-contract=off','-O3','-c','functions.ll','-o',out],cwd=root,env=env,check=True)
if __name__=='__main__':build(sys.argv[1],'--windows' in sys.argv)
