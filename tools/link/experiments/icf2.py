"""Linker experiment: three objects with the same ten constants: who survives merging (answer: first, second or third, depending on content).
Run from anywhere: python3 -I tools/link/experiments/icf2.py    It works in work/link/exp/run (made if missing) and prints the result.
One of the experiments behind the lines marked E in docs/final-link.md."""
import os, pathlib as _pl
_HERE = _pl.Path(__file__).resolve().parent; _RUN = _HERE.parent.parent.parent / 'work/link/exp/run'; _RUN.mkdir(parents=True, exist_ok=True); os.chdir(_RUN)
import sys; sys.path.append(str(_HERE.parent.parent)); from setup import need; need('toolchain')
import subprocess,sys,re,os,struct
exec(open(_HERE / 'lib1.py').read().split("lib('abc.lib'")[0].split('_RUN); os.chdir(_RUN)',1)[-1] if False else open(_HERE / 'lib1.py').read().split("lib('abc.lib'")[0])
contents=[b'\0\0\0\0',struct.pack('<f',1.0),struct.pack('<f',2.0),struct.pack('<f',65536.0),b'\0'*8,struct.pack('<d',1.0),b'\xff\xff\xff\xff',b'abc\0',struct.pack('<f',1/65536.0),b'\1\0\0\0']
names=[]
for o in '123':
    secs=[dict(name='.rdata',data=bytes([int(o)])*8,flags=RDATA,align=4)]; syms=[(f'_tab{o}',1,0,2)]
    for i,c in enumerate(contents):
        secs.append(dict(name='.rdata',data=c,flags=RDATA,align=len(c),comdat=2)); syms.append((f'_k{o}_{i}',len(secs),0,2)); names.append(f'k{o}_{i}')
    write_obj(f'o{o}.obj',secs,syms)
open('mm.c','w').write('extern const int '+','.join(names)+';\nconst void *roots[]={'+','.join('&'+n for n in names)+'};\nint entry(void){return (int)roots[0];}')
p=subprocess.run([W,B+'/CL.EXE','/nologo','/c','/O2','/GS','mm.c'],capture_output=True,text=True)
def show(tag,inputs,opts=('/OPT:REF','/OPT:ICF')):
    p=subprocess.run([W,B+'/LINK.EXE','/nologo','/NODEFAULTLIB','/ENTRY:entry','/SUBSYSTEM:WINDOWS','/BASE:0x400000','/FIXED',*opts,f'/MAP:{tag}.map',f'/OUT:{tag}.exe',*inputs,'stub.obj'],capture_output=True,text=True)
    if p.stdout.strip(): print(p.stdout)
    at={}
    for l in open(tag+'.map').read().splitlines():
        q=l.split()
        if len(q)>=4 and re.match(r'0002:',q[0]) and q[1].startswith(('_k','_tab')): at.setdefault(int(q[2],16),[]).append(q[1][1:])
    # which object's range each address is in
    tabs=sorted((a,n[0]) for a,n in at.items() if n[0].startswith('tab'))
    res=[]
    for i,c in enumerate(contents):
        a=[x for x,n in at.items() if f'k1_{i}' in n][0]; owner=[t for t in tabs if t[0]<=a][-1][1]
        res.append(f'{i}:{owner[-1]}@{a&0xfff:x}')
    print(tag,' '.join(res), '| tabs',[(hex(a&0xfff),n) for a,n in tabs])
show('o123',['mm.obj','o1.obj','o2.obj','o3.obj']); show('o321',['mm.obj','o3.obj','o2.obj','o1.obj']); show('o213',['mm.obj','o2.obj','o1.obj','o3.obj'])
show('icf2',['mm.obj','o1.obj','o2.obj','o3.obj'],opts=('/OPT:REF','/OPT:ICF=2'))
show('icf1',['mm.obj','o1.obj','o2.obj','o3.obj'],opts=('/OPT:REF','/OPT:ICF=1'))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
