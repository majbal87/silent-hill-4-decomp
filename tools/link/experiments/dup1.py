"""Linker experiment: a shared constant defined plainly in one object and as a shared piece in another (answer: error LNK2005).
Run from anywhere: python3 -I tools/link/experiments/dup1.py    It works in work/link/exp/run (made if missing) and prints the result.
One of the experiments behind the lines marked E in docs/final-link.md."""
import os, pathlib as _pl
_HERE = _pl.Path(__file__).resolve().parent; _RUN = _HERE.parent.parent.parent / 'work/link/exp/run'; _RUN.mkdir(parents=True, exist_ok=True); os.chdir(_RUN)
import sys; sys.path.append(str(_HERE.parent.parent)); from setup import need; need('toolchain')
import subprocess,sys,re,os,struct
exec(open(_HERE / 'lib1.py').read().split("lib('abc.lib'")[0].split('_RUN); os.chdir(_RUN)',1)[-1] if False else open(_HERE / 'lib1.py').read().split("lib('abc.lib'")[0])
open('mm.c','w').write('float km(float x){return x*3.75f;}\nconst char *s(void){return "hello";}\nvoid *roots[]={km,s};\nint entry(void){return (int)roots[0];}')
subprocess.run([W,B+'/CL.EXE','/nologo','/c','/O2','/GS','mm.c'],capture_output=True,text=True)
from coff import Obj
nm=[y.name for y in Obj('mm.obj').symbols if y and y.name.startswith(('__real','??_C'))]; print(nm)
write_obj('blob.obj',[dict(name='.rdata',data=b'\x11'*8+struct.pack('<f',3.75)+b'hello\0\0\0',flags=RDATA,align=4)],[(nm[0] if 'real' in nm[0] else nm[1],1,8,2),([n for n in nm if n.startswith('??')][0],1,12,2)])
for order in (['blob.obj','mm.obj'],['mm.obj','blob.obj']):
    p=subprocess.run([W,B+'/LINK.EXE','/nologo','/NODEFAULTLIB','/ENTRY:entry','/SUBSYSTEM:WINDOWS','/BASE:0x400000','/FIXED','/OPT:REF','/OPT:NOICF','/MAP:dup.map','/OUT:dup.exe',*order,'stub.obj'],capture_output=True,text=True)
    print(order,p.stdout.strip()[:300])
    print([l.split()[1:4] for l in open('dup.map').read().splitlines() if re.search('real@|_C@',l)])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
