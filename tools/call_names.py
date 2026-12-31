"""Name functions by the order of calls: where a PC function and its prototype twin are known, their lists of calls are laid side by side, and
an unnamed call between two named ones takes the twin's name. What is found helps to find more.
Usage: python3 -I tools/call_names.py [--test SEED]     Writes work/call-names.tsv (address, name, votes for, votes against)."""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('original/ps2-e3-prototype/SLUS_208.73','work/sh4.exe','work/names2.tsv','work/pc/functions.tsv','work/ps2/elf-symbols.txt')
import sys,csv,struct,re,pathlib,difflib,collections,random
R=pathlib.Path(__file__).resolve().parent.parent; rd=lambda p:list(csv.DictReader(open(R/p),delimiter='\t',quoting=3)); T=int(sys.argv[2]) if '--test' in sys.argv else None
exe=(R/'work/sh4.exe').read_bytes(); code=exe[512:512+0x1b5294]; el=(R/'original/ps2-e3-prototype/SLUS_208.73').read_bytes()
settled={}; guess={}
for t in (R/'names').glob('*.tsv'):
  for r in csv.DictReader(open(t),delimiter='\t',quoting=3): settled[int(r['pc_address'],16)]=r['name']
for f in (R/'src').rglob('*.c'):
  for a,n in re.findall(r'//\s*PC(?:-EDITED)? 0x([0-9a-fA-F]+)[^\n]*\n[^\n(]*?(\w+)\s*\(',f.read_text(errors='replace')): settled[int(a,16)]=n
for r in rd('work/names2.tsv'):
  if float(r['score'])>=.9: guess[int(r['pc_address'],16)]=r['name']
S=sorted(int(r['address'],16) for r in rd('work/pc/functions.tsv')); st=set(S); nxt=dict(zip(S,S[1:]))
PS={}; dup=set(); at={}
for l in open(R/'work/ps2/elf-symbols.txt'):
  a,k,z,n=l.rstrip('\n').split(' ',3)
  if k=='2':
    a=int(a,16)
    if a<0x1ed3f00: at[a]=n
    if n in PS: dup.add(n)
    PS[n]=(a,int(z))
def pc(a):
  o=[]
  for x in range(a,min(nxt.get(a,a),0x575000)):
    if code[x-0x401000] in(0xe8,0xe9):
      t=(struct.unpack_from('<i',code,x-0x401000+1)[0]+x+5)&0xffffffff if x-0x401000+5<=len(code) else 0
      if t in st and not a<=t<nxt[a]: o.append(t)
  return o
ph=struct.unpack_from('<I',el,28)[0]; _,off,va=struct.unpack_from('<3I',el,ph)
def ps(n):
  a,z=PS[n]; o=[]
  if a>=0x1ed3f00: return o
  for x in range(a,a+z,4):
    i=struct.unpack_from('<I',el,off+x-va)[0]
    if i>>26 in(2,3):
      t=(i&0x3ffffff)<<2
      if t in at and not a<=t<a+z: o.append(at[t])
  return o
C={a:pc(a) for a in S if a<0x575000}
def run(nm):
  while True:
    V=collections.defaultdict(collections.Counter); have=collections.Counter(nm.values())
    for a,n in nm.items():
      if n not in PS or n in dup or a not in C: continue
      A=C[a]; B=ps(n)
      if not A or not B: continue
      X=[nm.get(t,f'#{t:x}') for t in A]
      for tag,i1,i2,j1,j2 in difflib.SequenceMatcher(None,X,B,False).get_opcodes():
        if tag=='replace' and i2-i1==j2-j1:
          for p,q in zip(range(i1,i2),range(j1,j2)):
            if X[p][0]=='#' and not have[B[q]]: V[A[p]][B[q]]+=1
    new={}
    for t,c in V.items():
      (n,k),*r=c.most_common(2); o=sum(c.values())-k
      if t<0x575000 and (k>=3 and o<=k*.2 or k>=2 and not o): new[t]=(n,k,o)
    w=collections.defaultdict(list); [w[n].append((k,t)) for t,(n,k,o) in new.items()]
    new={t:v for t,v in new.items() if max(w[v[0]])[1]==t}
    if not new: return V
    for t,(n,k,o) in new.items(): nm[t]=n; found[t]=(n,k,o)
found={}; base={**guess,**settled}
if T is not None:
  random.seed(T); hid={a:settled[a] for a in random.sample(sorted(a for a in settled if settled[a] in PS and settled[a] not in dup),400)}
  for a in hid: base.pop(a,None)
  run(base); g=sum(a in found and found[a][0]==n for a,n in hid.items()); f=sum(a in found for a in hid); print(f'hidden 400, found {f}, right {g}',[(hex(a),found[a],n) for a,n in hid.items() if a in found and found[a][0]!=n][:6])
else:
  run(base)
  with open(R/'work/call-names.tsv','w') as f: f.write('pc_address\tname\tvotes\tagainst\n'); [f.write(f'{t:08x}\t{n}\t{k}\t{o}\n') for t,(n,k,o) in sorted(found.items())]
  print('new names',len(found))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
