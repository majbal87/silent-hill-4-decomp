"""Linker experiment: how the linker orders globals without a value ("common") (answer: reverse of first sight; size rounded up to a power of two, at most 32, as alignment).
Run from anywhere: python3 -I tools/link/experiments/globals.py    It works in work/link/exp/run (made if missing) and prints the result.
One of the experiments behind the lines marked E in docs/final-link.md."""
import os, pathlib as _pl
_HERE = _pl.Path(__file__).resolve().parent; _RUN = _HERE.parent.parent.parent / 'work/link/exp/run'; _RUN.mkdir(parents=True, exist_ok=True); os.chdir(_RUN)
import sys; sys.path.append(str(_HERE.parent.parent)); from setup import need; need('toolchain')
import subprocess,sys,re,os
R=str(_HERE.parent.parent.parent); W=R+'/toolchain/wibo/wibo'; B=R+'/toolchain/msvc7.0/Bin'
sys.path.insert(0,R+'/tools/link')
from mkobj import *
write_obj('stub.obj',[],[('__fltused',-1,0x9875,2),('__ftol2',-1,0x500000,2)])
def run(tag,files,order=None,opts=('/OPT:REF','/OPT:ICF'),show=r'.'):
    for n,t in files.items(): open(n+'.c','w').write(t)
    p=subprocess.run([W,B+'/CL.EXE','/nologo','/c','/O2','/GS',*[n+'.c' for n in files]],capture_output=True,text=True)
    if 'error' in p.stdout: print(p.stdout)
    order=order or list(files)
    p=subprocess.run([W,B+'/LINK.EXE','/nologo','/NODEFAULTLIB','/ENTRY:entry','/SUBSYSTEM:WINDOWS','/BASE:0x400000','/FIXED',*opts,f'/MAP:{tag}.map',f'/OUT:{tag}.exe',*[n+'.obj' for n in order],'stub.obj'],capture_output=True,text=True)
    if p.stdout.strip(): print(p.stdout)
    m=open(tag+'.map').read()
    out=[]
    for l in m.splitlines():
        q=l.split()
        if len(q)>=4 and re.match(r'000[0-9]:',q[0]) and re.search(show,q[1]): out.append(f'{q[2][-4:]} {q[1]}({q[-1]})')
    print(tag,' '.join(out))
if __name__=='__main__':
    use=lambda names:'int entry(void){return '+'+'.join(f'(int)&{n}' for n in names)+';}'
    # 1: same size, declared in different orders
    n1=['zeta','alpha','mid','beta']
    run('c1',{'x':''.join(f'int {n};\n' for n in n1)+use(n1)},show='alpha|beta|mid|zeta')
    n2=['beta','mid','alpha','zeta']
    run('c2',{'x':''.join(f'int {n};\n' for n in n2)+use(n2)},show='alpha|beta|mid|zeta')
    run('c3',{'x':''.join(f'int {n};\n' for n in n2)+use(n1)},show='alpha|beta|mid|zeta')
    # 4: two objects
    run('c4',{'x':'int zeta; int alpha; extern int mid, beta;'+use(n1),'y':'int mid; int beta;'},show='alpha|beta|mid|zeta')
    run('c5',{'x':'int zeta; int alpha; extern int mid, beta;'+use(n1),'y':'int mid; int beta;'},order=['y','x'],show='alpha|beta|mid|zeta')
    # 6: sizes
    run('c6',{'x':'char s1; short s2; int s4; int s8[2]; int s12[3]; int s16[4]; int s20[5]; int s32[8]; int s36[9]; int s64[16]; int s100[25]; int s400[100];char t1;'+use(['s1','s2','s4','s8','s12','s16','s20','s32','s36','s64','s100','s400','t1'])},show=r'_[st]\d')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
