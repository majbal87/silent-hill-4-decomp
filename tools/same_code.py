"""same_code.py file.c func : where in the game does code equal to our compiled function stand (links ignored)?"""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('work/sh4.exe')
import sys,re,struct,csv,pathlib
R=pathlib.Path(__file__).resolve().parent.parent; sys.argv,av=['x','/dev/null'],sys.argv
exe=(R/'work/sh4.exe').read_bytes()
b=(R/'build/7.0'/pathlib.Path(av[1]).with_suffix('.obj')).read_bytes(); u=lambda b,f,o:struct.unpack_from('<'+f,b,o)
n=u(b,'H',2)[0]; sp,ns=u(b,'II',8); st=sp+18*ns; L=[]; i=0
while i<ns:
  e=b[sp+18*i:sp+18*i+18]; nm=(e[:8].rstrip(b'\0') if e[:4]!=b'\0'*4 else b[st+u(e,'I',4)[0]:].split(b'\0',1)[0]).decode('latin1'); v,s,t,cl,ax=u(e,'IhHBB',8)
  if t==0x20 and s>0: L.append((s,v,nm.lstrip('_')))
  i+=1+ax
for f in av[2:]:
  for s,v,nm in L:
    if nm!=f: continue
    z=u(b,'8s6I2HI',20+40*(s-1)); end=min([x[1] for x in L if x[0]==s and x[1]>v]+[z[3]]); c=b[z[4]+v:z[4]+end].rstrip(b'\x90'); rel=[a-v for a in (u(b,'IIH',z[5]+10*j)[0] for j in range(z[7])) if v<=a<end]
    p=b''.join(b'.' if any(r<=k<r+4 for r in rel) else re.escape(c[k:k+1]) for k in range(len(c)))
    print(f,len(c),[hex(0x401001+m.start()) for m in re.finditer(b'(?s)(?=\x90'+p+b'|\xcc'+p+b'|\xc3'+p+b')',exe[0x200:0x200+0x1b5294])])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
