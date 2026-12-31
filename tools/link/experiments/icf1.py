"""Linker experiment: does /OPT:ICF merge constant data, and which copy survives (answer: yes; not always the first).
Run from anywhere: python3 -I tools/link/experiments/icf1.py    It works in work/link/exp/run (made if missing) and prints the result.
One of the experiments behind the lines marked E in docs/final-link.md."""
import os, pathlib as _pl
_HERE = _pl.Path(__file__).resolve().parent; _RUN = _HERE.parent.parent.parent / 'work/link/exp/run'; _RUN.mkdir(parents=True, exist_ok=True); os.chdir(_RUN)
import sys; sys.path.append(str(_HERE.parent.parent)); from setup import need; need('toolchain')
import subprocess,sys,re,os
exec(open(_HERE / 'lib1.py').read().split("lib('abc.lib'")[0].split('_RUN); os.chdir(_RUN)',1)[-1] if False else open(_HERE / 'lib1.py').read().split("lib('abc.lib'")[0])
files={'mm':'extern const int zconst, zconst2; extern const float fz2;\nint cmp0(float x){return x>0.0f;}\nfloat k1(float x){return x*65536.0f;}\nvoid *roots[]={cmp0,k1,&zconst,&zconst2,&fz2};\nint entry(void){return (int)roots[0];}'}
for n,t in files.items(): open(n+'.c','w').write(t)
p=subprocess.run([W,B+'/CL.EXE','/nologo','/c','/O2','/GS',*[n+'.c' for n in files]],capture_output=True,text=True)
if 'error' in p.stdout: print(p.stdout)
import struct
# z.obj: a table, then a 4-byte zero COMDAT (align 4), a second one (align 8), and a COMDAT with the bytes of 65536.0f
write_obj('z.obj',[dict(name='.rdata',data=b'\x01\x02\x03\x04'*4,flags=RDATA,align=4),
                   dict(name='.rdata',data=b'\0\0\0\0',flags=RDATA,align=4,comdat=2),
                   dict(name='.rdata',data=b'\0\0\0\0',flags=RDATA,align=8,comdat=2),
                   dict(name='.rdata',data=struct.pack('<f',65536.0),flags=RDATA,align=4,comdat=2)],
          [('_ztable',1,0,2),('_zconst',2,0,2),('_zconst2',3,0,2),('_fz2',4,0,2)])
link('icf_obj',['mm.obj','z.obj'])
link('icf_obj_rev',['z.obj','mm.obj'])
lib('z.lib',['z.obj'])
link('icf_lib',['mm.obj','z.lib'])
link('noicf',['mm.obj','z.obj'],opts=('/OPT:REF','/OPT:NOICF'))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
