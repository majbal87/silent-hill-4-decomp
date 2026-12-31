"""Linker experiment: do objects pulled from a library keep the library's order, and which copy of a shared constant is kept (answer: neither library order nor alphabet; the first object that has it).
Run from anywhere: python3 -I tools/link/experiments/lib1.py    It works in work/link/exp/run (made if missing) and prints the result.
One of the experiments behind the lines marked E in docs/final-link.md."""
import os, pathlib as _pl
_HERE = _pl.Path(__file__).resolve().parent; _RUN = _HERE.parent.parent.parent / 'work/link/exp/run'; _RUN.mkdir(parents=True, exist_ok=True); os.chdir(_RUN)
import sys; sys.path.append(str(_HERE.parent.parent)); from setup import need; need('toolchain')
import subprocess,sys,re,os
R=str(_HERE.parent.parent.parent); W=R+'/toolchain/wibo/wibo'; B=R+'/toolchain/msvc7.0/Bin'
sys.path.insert(0,R+'/tools/link')
from mkobj import *
files={'la':'int fc(int);\nfloat ka(float x){return x*3.75f+11.5f;}\nint fa(int x){return x*5+"shared_ab"[x]+"only_a"[x]+fc(x);}\nint a_data=0xaaaa;',
       'lb':'int fa(int);\nfloat kb(float x){return x*11.5f+3.75f;}\nint fb(int x){return fa(x)*3+"shared_ab"[x]+"shared_bc"[x];}\nint b_data=0xbbbb;',
       'lc':'int fc(int x){return x*9+"shared_bc"[x]+"only_c"[x];}\nfloat kc(float x){return x*3.75f;}\nint c_data=0xcccc;',
       'mm':'int fb(int); float ka(float); float kb(float); float kc(float); extern int a_data,b_data,c_data;\nvoid *roots[]={ka,kb,kc,&a_data,&b_data,&c_data};\nint entry(void){return fb(3)+(int)roots[0];}'}
for n,t in files.items(): open(n+'.c','w').write(t)
p=subprocess.run([W,B+'/CL.EXE','/nologo','/c','/O2','/GS',*[n+'.c' for n in files]],capture_output=True,text=True)
if 'error' in p.stdout: print(p.stdout)
write_obj('stub.obj',[],[('__fltused',-1,0x9875,2),('__ftol2',-1,0x500000,2)])
def lib(name,members):
    p=subprocess.run([W,B+'/LIB.EXE','/nologo',f'/OUT:{name}',*members],capture_output=True,text=True)
    if p.stdout.strip(): print(p.stdout)
def link(tag,inputs,opts=('/OPT:REF','/OPT:ICF')):
    p=subprocess.run([W,B+'/LINK.EXE','/nologo','/NODEFAULTLIB','/ENTRY:entry','/SUBSYSTEM:WINDOWS','/BASE:0x400000','/FIXED',*opts,f'/MAP:{tag}.map',f'/OUT:{tag}.exe',*inputs,'stub.obj'],capture_output=True,text=True)
    if p.stdout.strip(): print(p.stdout)
    out=[]
    for l in open(tag+'.map').read().splitlines():
        q=l.split()
        if len(q)>=4 and re.match(r'000[1-9]:',q[0]): out.append(f'{q[2][-4:]} {q[1][:22]}({q[-1]})')
    print(tag,' '.join(out))
lib('abc.lib',['la.obj','lb.obj','lc.obj']); lib('cba.lib',['lc.obj','lb.obj','la.obj'])
link('objs',['mm.obj','la.obj','lb.obj','lc.obj'])
link('libabc',['mm.obj','abc.lib'])
link('libcba',['mm.obj','cba.lib'])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
