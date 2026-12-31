"""Linker experiment: a constant that an object on the command line and a library member both have (answer: the object's copy).
Run from anywhere: python3 -I tools/link/experiments/lib2.py    It works in work/link/exp/run (made if missing) and prints the result.
One of the experiments behind the lines marked E in docs/final-link.md."""
import os, pathlib as _pl
_HERE = _pl.Path(__file__).resolve().parent; _RUN = _HERE.parent.parent.parent / 'work/link/exp/run'; _RUN.mkdir(parents=True, exist_ok=True); os.chdir(_RUN)
import sys; sys.path.append(str(_HERE.parent.parent)); from setup import need; need('toolchain')
import subprocess,sys,re,os
exec(open(_HERE / 'lib1.py').read().split("lib('abc.lib'")[0].split('_RUN); os.chdir(_RUN)',1)[-1] if False else open(_HERE / 'lib1.py').read().split("lib('abc.lib'")[0])
files={'mm':'int fb(int); float ka(float); float kb(float); float kc(float); extern int a_data,b_data,c_data;\nfloat km(float x){return x*3.75f+0.0f*x;}\nint cmp0(float x){return x>0.0f;}\nvoid *roots[]={ka,kb,kc,&a_data,&b_data,&c_data,km,cmp0};\nint entry(void){return fb(3)+(int)roots[0]+"shared_ab"[1];}',
 'ld':'int cmpd(float x){return x<0.0f;}\nfloat kd(float x){return x*3.75f;}'}
for n,t in files.items(): open(n+'.c','w').write(t)
p=subprocess.run([W,B+'/CL.EXE','/nologo','/c','/O2','/GS',*[n+'.c' for n in files]],capture_output=True,text=True)
if 'error' in p.stdout: print(p.stdout)
lib('abc.lib',['la.obj','lb.obj','lc.obj'])
link('mixed',['mm.obj','abc.lib'])
link('mixed2',['abc.lib','mm.obj'])
link('mixed3',['abc.lib','mm.obj'],opts=('/OPT:NOREF','/OPT:NOICF'))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
