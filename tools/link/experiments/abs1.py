"""Linker experiment: can outside addresses be given as fixed numbers (answer: for data yes; calls come out 0x400000 too high).
Run from anywhere: python3 -I tools/link/experiments/abs1.py    It works in work/link/exp/run (made if missing) and prints the result.
One of the experiments behind the lines marked E in docs/final-link.md."""
import os, pathlib as _pl
_HERE = _pl.Path(__file__).resolve().parent; _RUN = _HERE.parent.parent.parent / 'work/link/exp/run'; _RUN.mkdir(parents=True, exist_ok=True); os.chdir(_RUN)
import sys; sys.path.append(str(_HERE.parent.parent)); from setup import need; need('toolchain')
import subprocess,sys,re,os,struct
exec(open(_HERE / 'lib1.py').read().split("lib('abc.lib'")[0].split('_RUN); os.chdir(_RUN)',1)[-1] if False else open(_HERE / 'lib1.py').read().split("lib('abc.lib'")[0])
open('mm.c','w').write('int far_fn(int); extern int far_var; int near_fn(int);\nint entry(void){return far_fn(3)+far_var+near_fn(1);}')
subprocess.run([W,B+'/CL.EXE','/nologo','/c','/O2','/GS','mm.c'],capture_output=True,text=True)
# absolute symbols for far_fn and far_var; a filler object that pushes entry to 0x402340; near_fn inside the filler
write_obj('abs.obj',[],[('_far_fn',-1,0x575ed6,2),('_far_var',-1,0x5d5090,2)])
write_obj('fill.obj',[dict(name='.text',data=b'\xcc'*0x1340,flags=TEXT,align=16)],[('_near_fn',1,0x1000,2)])
p=subprocess.run([W,B+'/LINK.EXE','/nologo','/NODEFAULTLIB','/ENTRY:entry','/SUBSYSTEM:WINDOWS','/BASE:0x400000','/FIXED','/OPT:REF','/OPT:NOICF','/MAP:abs.map','/OUT:abs.exe','fill.obj','mm.obj','abs.obj','stub.obj'],capture_output=True,text=True)
print(p.stdout)
print([l for l in open('abs.map').read().splitlines() if re.search('entry|far|near',l)])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
