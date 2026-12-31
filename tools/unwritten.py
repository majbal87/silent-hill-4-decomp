"""Bytes of the game's code (0x401000 to 0x575de0) that no function in match.py's list covers. Usage: python3 -I tools/unwritten.py <output of match.py> [minimum]"""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('work/sh4.exe')
import sys,re,struct,pathlib,csv
R=pathlib.Path(__file__).resolve().parent.parent
exe=(R/'work/sh4.exe').read_bytes(); u=lambda f,o:struct.unpack_from('<'+f,exe,o)
pe=u('I',60)[0]; so=pe+24+u('H',pe+20)[0]
SEC=[(0x400000+u('I',so+40*i+12)[0],*u('II',so+40*i+16)) for i in range(u('H',pe+6)[0])]
def rd(a,n):
  for va,rs,ro in SEC:
    if va<=a<va+rs: return exe[ro+a-va:ro+a-va+n]
LO,HI=0x401000,0x575de0
cov=bytearray(HI-LO); st=[]
for l in open(sys.argv[1]):
  m=re.match(r'(MATCH|DIFFERENT)\s+(0x[0-9a-f]+) (\S+) (\d+) bytes',l)
  if not m: continue
  a,n=int(m[2],16),int(m[4]); st.append((a,n,m[3],m[1]))
  for i in range(max(a,LO),min(a+n,HI)): cov[i-LO]=1
code=rd(LO,HI-LO); i=0; tot=0; st.sort()
while i<len(cov):
  if cov[i]: i+=1; continue
  j=i
  while j<len(cov) and not cov[j]: j+=1
  g=code[i:j]
  if g.strip(b'\x90\xcc')!=b'' :
    a=LO+i; s=len(g)-len(g.lstrip(b'\x90')); e=len(g.rstrip(b'\x90\xcc'))
    prev=max((x for x in st if x[0]<a),default=None); nxt=min((x for x in st if x[0]>=LO+j),default=None)
    print(f'{a+s:#x}..{LO+i+e:#x} {e-s:5d} bytes  after {prev and prev[2]}, before {nxt and nxt[2]}'); tot+=e-s
  i=j
print('total',tot)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
