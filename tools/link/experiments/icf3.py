"""Linker experiment: the same with 22 four-byte constants and 2 to 6 objects (answer: here always the first: the choice depends on the whole set).
Run from anywhere: python3 -I tools/link/experiments/icf3.py    It works in work/link/exp/run (made if missing) and prints the result.
One of the experiments behind the lines marked E in docs/final-link.md."""
import os, pathlib as _pl
_HERE = _pl.Path(__file__).resolve().parent; _RUN = _HERE.parent.parent.parent / 'work/link/exp/run'; _RUN.mkdir(parents=True, exist_ok=True); os.chdir(_RUN)
import sys; sys.path.append(str(_HERE.parent.parent)); from setup import need; need('toolchain')
import subprocess,sys,re,os,struct
exec(open(_HERE / 'lib1.py').read().split("lib('abc.lib'")[0].split('_RUN); os.chdir(_RUN)',1)[-1] if False else open(_HERE / 'lib1.py').read().split("lib('abc.lib'")[0])
def trial(nobj,contents,tag='t'):
    names=[]
    for o in range(nobj):
        secs=[dict(name='.rdata',data=bytes([o+1])*8,flags=RDATA,align=4)]; syms=[(f'_tab{o}',1,0,2)]
        for i,c in enumerate(contents):
            secs.append(dict(name='.rdata',data=c,flags=RDATA,align=4,comdat=2)); syms.append((f'_k{o}_{i}',len(secs),0,2)); names.append(f'k{o}_{i}')
        write_obj(f'o{o}.obj',secs,syms)
    open('mm.c','w').write('extern const int '+','.join(names)+';\nconst void *roots[]={'+','.join('&'+n for n in names)+'};\nint entry(void){return (int)roots[0];}')
    subprocess.run([W,B+'/CL.EXE','/nologo','/c','/O2','/GS','mm.c'],capture_output=True,text=True)
    p=subprocess.run([W,B+'/LINK.EXE','/nologo','/NODEFAULTLIB','/ENTRY:entry','/SUBSYSTEM:WINDOWS','/BASE:0x400000','/FIXED','/OPT:REF','/OPT:ICF',f'/MAP:{tag}.map',f'/OUT:{tag}.exe','mm.obj',*[f'o{o}.obj' for o in range(nobj)],'stub.obj'],capture_output=True,text=True)
    if p.stdout.strip(): print(p.stdout)
    at={}
    for l in open(tag+'.map').read().splitlines():
        q=l.split()
        if len(q)>=4 and re.match(r'0002:',q[0]) and q[1].startswith(('_k','_tab')): at.setdefault(int(q[2],16),[]).append(q[1][1:])
    tabs=sorted((a,int(n[0][3:])) for a,n in at.items() if n[0].startswith('tab'))
    res=[]
    for i,c in enumerate(contents):
        a=[x for x,n in at.items() if f'k0_{i}' in n][0]; res.append(str([t for t in tabs if t[0]<=a][-1][1]))
    return ''.join(res)
C=[struct.pack('<I',v) for v in (0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,0x3f800000,0x40000000,0x47800000,0x37800000,0xffffffff,0x80000000)]
for n in (2,3,4,5,6): print(n,'objects: survivor index per content:',trial(n,C))
print('fewer contents, 3 objects:',trial(3,C[:5]),trial(3,C[:11]),trial(3,C[16:]))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
