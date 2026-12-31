"""bss.py file.obj: the variables of a built file, section by section, in address order"""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys,struct,pathlib
b=pathlib.Path(sys.argv[1]).read_bytes(); u=lambda f,o:struct.unpack_from('<'+f,b,o)
n=u('H',2)[0]; sp,ns=u('II',8); st=sp+18*ns; S=[u('8s6I2HI',20+40*i) for i in range(n)]; i=0; Y=[]
while i<ns:
  e=b[sp+18*i:sp+18*i+18]; nm=(e[:8].rstrip(b'\0') if e[:4]!=b'\0'*4 else b[st+struct.unpack_from('<I',e,4)[0]:].split(b'\0',1)[0]).decode('latin1'); v,s,t,cl,ax=struct.unpack_from('<IhHBB',e,8)
  if t!=0x20: Y.append((s,v,nm,cl))
  i+=1+ax
for s,v,nm,cl in sorted(Y):
  if s==0 and v and cl==2: print('COMMON size',hex(v),nm)
  if s>0 and S[s-1][0][:4] in(b'.dat',b'.bss') and not nm.startswith('.'): print(S[s-1][0].rstrip(b'\0').decode(),hex(v),nm)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
