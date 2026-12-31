"""Carry the PS2 prototype's function names over to the PC program.
Evidence used: shared text, shared numbers, who calls whom, and the order of functions inside a source file.
Usage: python3 -I match_names.py <project folder> [--test]   (--test hides 30% of the text-proven pairs and counts how many come back right)
Writes work/names.tsv. Every name is a strong guess, not a proof; the column 'why' says what it rests on."""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys,struct,csv,re,math,collections,random,difflib
R=sys.argv[1]; TEST='--test' in sys.argv; SEED=int(sys.argv[3]) if len(sys.argv)>3 else 1
class Img:
  def __init__(s,p,pc):
    b=s.b=open(p,'rb').read(); u=lambda f,o:struct.unpack_from('<'+f,b,o)
    if pc:
      pe=u('I',60)[0]; n=u('H',pe+6)[0]; o=pe+24+u('H',pe+20)[0]
      s.seg=[(0x400000+u('I',o+40*i+12)[0],*u('II',o+40*i+16)[::-1]) for i in range(n)]
    else: s.seg=[(x[2],x[1],x[4]) for x in (u('8I',u('I',28)[0]+32*i) for i in range(u('H',44)[0])) if x[0]==1]
  def off(s,v):
    for va,o,n in s.seg:
      if va<=v<va+n: return o+v-va
  def text(s,v):
    o=s.off(v)
    if o is None or (o and 32<=s.b[o-1]<127): return
    m=re.match(rb'[\t\n\r -~\x80-\xfc]{5,}\0',s.b[o:o+400])
    return m.group()[:-1].strip() if m else None
  def word(s,v):
    o=s.off(v); return struct.unpack_from('<I',s.b,o)[0] if o is not None and o+4<=len(s.b) else None
isf=lambda w:w is not None and (0x39000000<=w&0x7fffffff<=0x4a000000)
def load(img,refs,pc):
  F=collections.OrderedDict()
  for l in open(refs):
    p=l.rstrip('\n').split('\t'); a=int(p[0],16); S=set();N=set();C=[]
    for t in filter(None,p[1:]):
      k,v=t[0],t[2:]
      if k=='I': n=int(v); continue
      if v.startswith('EXTERNAL'): continue
      v=int(v.split(':')[-1],16)
      if k=='c': C.append(v)
      elif k=='d':
        x=img.text(v)
        if x: S.add(x)
        else:
          w=img.word(v)
          if isf(w) and (not pc or 0x5b7000<=v<0x5d5000): N.add(w)
      elif k=='h' and isf(v): N.add(v)
      elif k=='n' and (v>0x7f and v<0xffffff80) and not (pc and 0x401000<=v<0x13e0000 and v%4==0 and not isf(v)): N.add(v)
    F[a]=dict(S=S,N=N,C=C,n=n)
  return F
P=load(Img(R+'/work/sh4.exe',1),R+'/work/pc/refs.tsv',1); Q=load(Img(R+'/original/ps2-e3-prototype/SLUS_208.73',0),R+'/work/ps2/refs.tsv',0)
lib={int(r['address'],16) for r in csv.DictReader(open(R+'/work/pc/functions.tsv'),delimiter='\t',quoting=3) if r['source']!='DEFAULT' or r['thunk']=='true'}
# The PC linker merged identical functions, so a tiny function with callers may stand for many different ones: never name it.
lib|={a for a in P if P[a]['n']<=3}
info={int(r['address'],16):r for r in csv.DictReader(open(R+'/work/ps2/functions.tsv'),delimiter='\t',quoting=3)}
for F in(P,Q):
  for a in F: F[a]['C']=[c for c in F[a]['C'] if c in F]; F[a]['U']=set()
  for a in F:
    for c in F[a]['C']: F[c]['U'].add(a)
PL,QL=list(P),list(Q); PI={a:i for i,a in enumerate(PL)}; QI={a:i for i,a in enumerate(QL)}
def df(F,k):
  c=collections.Counter()
  for a in F: c.update(F[a][k])
  return c
dN,eN,dS,eS=df(P,'N'),df(Q,'N'),df(P,'S'),df(Q,'S')
wt=lambda x,d,e:max(0,8-math.log2(d[x]*e[x])) if d[x] and e[x] else 2.0
# pairs proven by text: a text used by exactly one function on each side
own=lambda F,d:{x:a for a in F for x in F[a]['S'] if d[x]==1}
op,oq=own(P,dS),own(Q,eS); v=collections.defaultdict(collections.Counter)
for x in op:
  if x in oq and op[x] not in lib: v[op[x]][oq[x]]+=1
seeds={}
for p,c in v.items():
  q,_=c.most_common(1)[0]
  if len(c)==1: seeds[p]=q
z=collections.Counter(seeds.values()); seeds={p:q for p,q in seeds.items() if z[q]==1}
hid={}
if TEST:
  random.seed(SEED); k=random.sample(sorted(seeds),len(seeds)*3//10); hid={p:seeds.pop(p) for p in k}
  for p in hid: P[p]['S']=set()   # the text itself may not help either
M={}; why={}; inv={}
def put(p,q,w): M[p]=q; inv[q]=p; why[p]=w
for p,q in seeds.items(): put(p,q,'text')
def score(p,q):
  A,B=P[p],Q[q]; s=0; ev=set()
  x=sum(wt(k,dN,eN) for k in A['N']&B['N']); y=sum(wt(k,dN,eN) for k in A['N']^B['N'])
  if A['N'] or B['N']:
    s+=1.0*x-0.35*y
    if x>=5: ev.add('numbers')
  x=sum(wt(k,dS,eS) for k in A['S']&B['S']); s+=2*x
  if x>=4: ev.add('text')
  for k,name in(('C','calls'),('U','callers')):
    a={M[c] for c in A[k] if c in M}; b={c for c in B[k] if c in inv}
    g=sum(max(.6,3.5-.5*math.log2(1+len(Q[c]['U' if k=='C' else 'C']))) for c in a&b); s+=g-.8*len(a^b)
    if g>=2: ev.add(name)
  la,lb=len(set(A['C'])),len(set(B['C'])); s-=.35*abs(la-lb)
  r=(A['n']+4)/(B['n']*.75+4); s-=1.6*abs(math.log2(r))
  i,j=PI[p],QI[q]
  for d in(1,-1):
    for e in(1,2,3):
      if 0<=i+d*e<len(PL) and PL[i+d*e] in M:
        t=QI[M[PL[i+d*e]]]-j
        if 0<t*d<=e+2 and info[QL[j+t]]['file']==info[q]['file']: s+=2.6 if t*d==e else 1.2; ev.add('order')
        break
  return s,ev
for it in range(60):
  cand=collections.defaultdict(set)
  for p,q in list(M.items()):
    i,j=PI[p],QI[q]
    for d in range(-4,5):
      if not 0<=i+d<len(PL) or PL[i+d] in M or PL[i+d] in lib: continue
      for e in range(-5,6):
        if d*e>0 and 0<=j+e<len(QL) and QL[j+e] not in inv: cand[PL[i+d]].add(QL[j+e])
    for k in('C','U'):
      a={c for c in P[p][k] if c not in M and c not in lib}; b={c for c in Q[q][k] if c not in inv}
      if len(a)*len(b)<=900:
        for c in a: cand[c]|=b
  best={}; rb=collections.defaultdict(list)
  for p,qs in cand.items():
    if not qs: continue
    r=sorted(((*score(p,q),q) for q in qs),key=lambda t:-t[0]); best[p]=r
    for s,e,q in r: rb[q].append((s,p))
  T=max(2.5,8-it*.35); new=0
  for p,r in sorted(best.items(),key=lambda t:-t[1][0][0]):
    s,e,q=r[0]
    if s<T or q in inv or len(e)<(1 if s>9 else 2): continue
    m2=r[1][0] if len(r)>1 else -9; o=max((x for x,pp in rb[q] if pp!=p),default=-9)
    if s-m2<1.2 or s-o<1.2: continue
    put(p,q,'+'.join(sorted(e))); new+=1
  if not new and T==2.5: break
  # drop pairs that later evidence speaks against
  for p in [p for p in M if why[p]!='text' and score(p,M[p])[0]<1]: del inv[M[p]]; del M[p]
if TEST:
  g=sum(M.get(p)==q for p,q in hid.items()); w=[(hex(p),info[M[p]]['name'],info[q]['name']) for p,q in hid.items() if p in M and M[p]!=q]
  print(f'seed {SEED}: hidden {len(hid)} found right {g} wrong {len(w)} not found {len(hid)-g-len(w)}',w[:6])
else:
  game=[a for a in P if a not in lib]
  with open(R+'/work/names.tsv','w') as f:
    f.write('pc_address\tname\tfile\twhy\tscore\tps2_address\n')
    for p in sorted(M): q=M[p]; f.write(f"{p:08x}\t{info[q]['name']}\t{info[q]['file']}\t{why[p]}\t{score(p,q)[0]:.1f}\t{q:08x}\n")
  print('PC functions',len(P),'library/thunk',len(lib),'text-proven',len(seeds),'named',len(M),'bytes of code named',sum(P[p]['n'] for p in M)/sum(P[p]['n'] for p in game))
  print(collections.Counter(why.values()).most_common(12))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
