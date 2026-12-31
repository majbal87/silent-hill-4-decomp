"""Linker experiment: is a static with a value kept in a file's data when only an uncalled inline function uses it (answer: yes, and it shifts the next file's data).
Run from anywhere: python3 -I tools/link/experiments/unused.py    It works in work/link/exp/run (made if missing) and prints the result.
One of the experiments behind the lines marked E in docs/final-link.md."""
import os, pathlib as _pl
_HERE = _pl.Path(__file__).resolve().parent; _RUN = _HERE.parent.parent.parent / 'work/link/exp/run'; _RUN.mkdir(parents=True, exist_ok=True); os.chdir(_RUN)
import sys; sys.path.append(str(_HERE.parent.parent)); from setup import need; need('toolchain')
import subprocess,sys,re,os
exec(open(_HERE / 'lib1.py').read().split("lib('abc.lib'")[0].split('_RUN); os.chdir(_RUN)',1)[-1] if False else open(_HERE / 'lib1.py').read().split("lib('abc.lib'")[0])
files={'ua':'static float never_used = 0.49f;\nint a_var = 0x1111;\nstatic int a_fn_unused(int x){return x+(int)never_used;}\nint a_fn(int x){return x+a_var;}',
       'ub':'int b_var = 0x2222;\nint b_fn(int x){return x+b_var;}',
       'mm':'int a_fn(int); int b_fn(int);\nint entry(void){return a_fn(1)+b_fn(2);}'}
for n,t in files.items(): open(n+'.c','w').write(t)
p=subprocess.run([W,B+'/CL.EXE','/nologo','/c','/O2','/GS',*[n+'.c' for n in files]],capture_output=True,text=True)
from coff import Obj
print('ua.obj sections:',[(x.name,x.size) for x in Obj('ua.obj').sections if x.name in('.data','.bss','.rdata')])
files['ua']='static float never_used = 0.49f;\nint a_var = 0x1111;\n__inline int a_inl(int x){return x+(int)never_used;}\nint a_fn(int x){return x+a_var;}'
open('ua2.c','w').write(files['ua'])
p=subprocess.run([W,B+'/CL.EXE','/nologo','/c','/O2','/GS','ua2.c'],capture_output=True,text=True)
print('ua2.obj (static used only by an inline function nobody calls):',[(x.name,x.size) for x in Obj('ua2.obj').sections if x.name in('.data','.text')])
open('ua3.c','w').write('static float never_used = 0.49f;\nint a_var = 0x1111;\nstatic __inline int a_inl(int x){return x+(int)never_used;}\nint a_fn(int x){return x+a_var;}')
subprocess.run([W,B+'/CL.EXE','/nologo','/c','/O2','/GS','ua3.c'],capture_output=True,text=True)
print('ua3.obj (same, static __inline):',[(x.name,x.size) for x in Obj('ua3.obj').sections if x.name in('.data','.text')])
link('unused',['mm.obj','ua2.obj','ub.obj'])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
