"""Which functions of library files (.lib, .obj) are in the program, and do they fill a stretch of it?
Usage: python3 -I tools/link/lib_match.py <file.lib> [<more.lib> ...] <from> <to> [<from> <to> ...]      addresses in hex
       -v lists every piece found, -g every place that is not explained (else the 12 largest)
Every code section of every member is looked for in the stretches, link addresses left out. (The program as Konami built it: coff.Exe
takes the changes by hand back.) Says how much of each stretch is explained
by the libraries together, what is not, and for each library: how many of its members are in the program, and which of them DIFFER.
A member differs when some of its code is found and a piece of it that the linker cannot leave out (code that is not a COMDAT:
/OPT:REF removes only COMDATs) is not. The right version of a library explains (nearly) all of its stretch and has no member that differs.
Pieces with fewer than 8 bytes outside link addresses are too small to tell by themselves: they are tried only at the start of a place
that nothing else explains, and counted apart.
This is the quick test. The full proof of a version is the complete link with the real libraries (tools/link/konami.py), which compares
every byte of the libraries' code and data at the game's addresses."""
import sys,re,pathlib,collections
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
from coff import Obj,Exe
from libs import members
V='-v' in sys.argv; G='-g' in sys.argv
A=[a for a in sys.argv[1:] if a not in('-v','-g')]; LIBS=[a for a in A if a.lower().endswith(('.lib','.obj'))]; A=[a for a in A if a not in LIBS]
if not LIBS or not A or len(A)%2: sys.exit(__doc__)
exe=Exe(); T=[(int(A[i],16),exe.rd(int(A[i],16),int(A[i+1],16)-int(A[i],16))) for i in range(0,len(A),2)]
def pieces(o):
  """(name, code, the bytes of it that are link addresses, is it a COMDAT) for every code section of an object"""
  for x in o.sections:
    if x.kind()!='.text' or not x.data: continue
    code=x.data; mask={i for off,k,t in x.relocs for i in range(off,off+4)}
    while code and code[-1] in(0x90,0xcc) and len(code)-1 not in mask: code=code[:-1]
    n=[y.name for y in o.syms_in(x.num) if y.cls in(2,3) and y.name[0] not in '.$']
    if code: yield (n[0] if n else '?',code,mask,bool(x.flags&0x1000))
rx=lambda code,mask: re.compile(b''.join(b'[\\x00-\\xff]' if i in mask else re.escape(code[i:i+1]) for i in range(len(code))),re.S)
cov=[bytearray(len(t)) for _,t in T]; ok=[]; per={}; small=[]
for L in LIBS:
  b=pathlib.Path(L).read_bytes(); st=per[L]=dict(tot=0,small=0,found=0,bytes=0,mem=collections.defaultdict(lambda:[0,[]])); k=0
  for n,d,off in members(b) if b[:8]==b'!<arch>\n' else [('the object',b,0)]:
    if len(d)<20 or d[:2]!=b'\x4c\x01': continue      # imports, and what is no object
    k+=1; key=(k,pathlib.PureWindowsPath(n).name)
    for nm,code,mask,comdat in pieces(Obj(n,d)):
      st['tot']+=1
      if len(code)-len([m for m in mask if m<len(code)])<8: st['small']+=1; small.append((L,key,nm,code,mask)); continue
      r=rx(code,mask); hit=0
      for (a,t),c in zip(T,cov):
        for m in r.finditer(t):
          hit+=1; ok.append((a+m.start(),len(code),nm,key[1],L)); c[m.start():m.end()]=b'\1'*len(code)
      if hit: st['found']+=1; st['mem'][key][0]+=1
      elif not comdat: st['mem'][key][1].append((nm,len(code)))
def gaps(t,c,a):
  i=0
  while i<len(t):
    if not c[i]:
      j=i
      while j<len(t) and not c[j]: j+=1
      if t[i:j].strip(b'\x90\xcc\0'): yield a+i,j-i
      i=j
    else: i+=1
nsmall=0      # second pass: the small pieces, only at the start of a place nothing explains (after filler)
for (a,t),c in zip(T,cov):
  again=True
  while again:
    again=False
    for x,z in list(gaps(t,c,a)):
      o=x-a
      while o<x-a+z and t[o] in(0x90,0xcc): o+=1
      best=None
      for L,key,nm,code,mask in small:
        if len(code)<=x-a+z-o and (best is None or len(code)>len(best[3])) and all(i in mask or t[o+i]==code[i] for i in range(len(code))): best=(L,key,nm,code)
      if best: L,key,nm,code=best; c[o:o+len(code)]=b'\2'*len(code); ok.append((a+o,len(code),nm+'  (too small to tell by itself)',key[1],L)); nsmall+=1; again=True
ok=sorted(set(ok))
if V: print(*[f'{a:#x} {z:6} {n}   ({m}, {pathlib.Path(L).name})' for a,z,n,m,L in ok],sep='\n')
for (a,t),c in zip(T,cov):
  pad=sum(1 for i,x in enumerate(t) if not c[i] and x in(0x90,0xcc,0)); e=sum(1 for x in c if x==1); e2=sum(1 for x in c if x==2)
  print(f'{a:#x} to {a+len(t):#x}: {len(t):,} bytes, {e:,} explained by the libraries ({e/len(t):.1%}), {e2:,} more by pieces too small to tell by themselves, {pad:,} of the rest are filler, {len(t)-e-e2-pad:,} not explained')
  g=sorted(((z,x) for x,z in gaps(t,c,a)),reverse=True)
  for z,x in (g if G else g[:12]): print(f'   not explained: {x:#x}, {z} bytes: {t[x-a:x-a+min(z,16)].hex()}')
for L in LIBS:
  st=per[L]; M=st['mem']; inprog=[k for k in M if M[k][0]]; differ=[k for k in inprog if M[k][1]]
  print(f'{pathlib.Path(L).name}: {st["found"]} of its {st["tot"]} code pieces are in the program ({st["small"]} too small to tell); {len(inprog)} members have code in the program, {len(differ)} of them DIFFER')
  for k in differ: print(f'   differs: {k[1]}: {M[k][0]} pieces found, not found: '+', '.join(f'{n} ({z} bytes)' for n,z in M[k][1][:6])+(' ...' if len(M[k][1])>6 else ''))
print(f'{len(ok)} places in all, {nsmall} of them pieces too small to tell by themselves')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
