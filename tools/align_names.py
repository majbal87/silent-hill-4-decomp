"""Second naming pass. The game keeps the source files in alphabetical order (docs/file-map.md) and each file's functions in the
order they were written, so PC and prototype can be laid side by side as two long lists and aligned, like two copies of a text.
Each pair gets a probability from the alignment itself. Usage: python3 -I tools/align_names.py [--test SEED]
Reads work/names.tsv (never changes it), writes work/names2.tsv."""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('work/names.tsv','work/ps2/functions.tsv')
import sys,math,csv,random,collections,pathlib
ROOT=str(pathlib.Path(__file__).resolve().parent.parent); TESTSEED=int(sys.argv[2]) if '--test' in sys.argv else None
sys.argv=['x',ROOT]; src=open(ROOT+'/tools/match_names.py').read().split('for it in range(60)')[0]; exec(compile(src,'match_names','exec'))
M.clear(); inv.clear()
old={int(r['pc_address'],16):(int(r['ps2_address'],16),r['why']) for r in csv.DictReader(open(ROOT+'/work/names.tsv'),delimiter='\t',quoting=3)}
# the levels' functions share addresses (each level file is loaded at the same place): give every file its own number space
LV={}
for r in csv.DictReader(open(ROOT+'/work/ps2/functions.tsv'),delimiter='\t',quoting=3):
  a=int(r['address'],16)
  if a>=0x1ed3f00: LV[(list(dict.fromkeys([r['file']]))[0],a)]=r
info={a:r for a,r in info.items() if a<0x1ed3f00}; files=sorted({f for f,_ in LV})
for (f,a),r in LV.items(): info[((files.index(f)+1)<<32)+a]=r
# names that finished source files or tables of functions have settled
import re,glob
uniq=collections.defaultdict(list); [uniq[r['name']].append(a) for a,r in info.items()]
settled={}
for f in glob.glob(ROOT+'/names/*.tsv'):
  for r in csv.DictReader(open(f),delimiter='\t',quoting=3): settled[int(r['pc_address'],16)]=r['name']
for f in pathlib.Path(ROOT+'/src').rglob('*.c'):
  for a,n in re.findall(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?(\w+)\s*\(',f.read_text(errors='replace')): settled[int(a,16)]=n
if pathlib.Path(ROOT+'/work/table-names.tsv').exists():
  for r in csv.DictReader(open(ROOT+'/work/table-names.tsv'),delimiter='\t',quoting=3):
    if int(r['votes'])>=5: settled.setdefault(int(r['pc_address'],16),r['name'])
if pathlib.Path(ROOT+'/work/call-names.tsv').exists():
  for r in csv.DictReader(open(ROOT+'/work/call-names.tsv'),delimiter='\t',quoting=3): settled.setdefault(int(r['pc_address'],16),r['name'])
old={p:v for p,v in old.items() if p not in settled}; taken=set()
for p,n in settled.items():
  if len(uniq.get(n,()))==1: old[p]=(uniq[n][0],'settled')
# the prototype's functions in the PC's order: folders and files alphabetical, a folder's own files before its subfolders
key=lambda f:[(1,x.lower()) for x in f.replace('F:\\E3\\','').split('\\')[:-1]]+[(0,f.split('\\')[-1].lower())]
QS=[a for a,r in info.items() if r['file'].startswith('F:\\E3\\') and int(r['size'])>8]; QS.sort(key=lambda a:(key(info[a]['file']),a))
# Microsoft's compiler writes a file's functions out in rounds: each round goes through the file in source order and writes every
# function whose callees in the same file are already written. (Shown by a small test, and by the game itself.)
def rounds(l):
  here=set(l); done=set(); out=[]; left=l
  while left:
    rest=[]
    for a in left:
      if {c for c in (Q[a]['C'] if a in Q else []) if c in here and c!=a}<=done: out.append(a); done.add(a)
      else: rest.append(a)
    if len(rest)==len(left): out.append(rest.pop(0)); done.add(out[-1])   # a circle of calls: take the first
    left=rest
  return out
import itertools
QS=[a for _,l in itertools.groupby(QS,key=lambda a:info[a]['file']) for a in rounds(list(l))]; QP={a:i for i,a in enumerate(QS)}
for a in QS:
  if a not in Q: Q[a]=dict(S=set(),N=set(),C=[],U=set(),n=int(info[a]['size'])//4,level=True)   # a level's function: no code, only its size
PS=[a for a in P if a not in lib and a<0x575000]; PP={a:i for i,a in enumerate(PS)}
known={p:q for p,(q,w) in old.items() if q in QP and p in PP}
hid={}
if TESTSEED is not None:
  random.seed(TESTSEED); hid={p:known.pop(p) for p in random.sample(sorted(known),len(known)//4)}
def chain(d):   # the longest set of pairs that keeps both orders
  import bisect
  t=[];ti=[];prev={}; it=sorted(d.items(),key=lambda x:PP[x[0]])
  for p,q in it:
    j=QP[q]; k=bisect.bisect_left(t,j); prev[p]=ti[k-1] if k else None
    if k==len(t): t.append(j); ti.append(p)
    else: t[k]=j; ti[k]=p
  out={}; p=ti[-1] if ti else None
  while p is not None: out[p]=d[p]; p=prev[p]
  return out
R0=[math.log2((P[p]['n']+3)/(Q[q]['n']+3)) for p,q in known.items() if 'level' not in Q[q]]; mu=sum(R0)/len(R0); sd=max(.35,(sum((x-mu)**2 for x in R0)/len(R0))**.5)
def ev(p,q):
  A,B=P[p],Q[q]; r=math.log2((A['n']+3)/(B['n']+3)); s=-((r-mu)/sd)**2/2-math.log(sd)+((r-mu)/2)**2/2+math.log(2); kinds={'size'}
  if 'level' in B: return max(-9,s),kinds
  x=sum(wt(k,dN,eN) for k in A['N']&B['N']); y=sum(wt(k,dN,eN) for k in A['N']^B['N']); s+=.7*x-.25*y
  if x>=4: kinds.add('numbers')
  x=sum(wt(k,dS,eS) for k in A['S']&B['S']); s+=1.5*x
  if x: kinds.add('text')
  for k,name in(('C','calls'),('U','callers')):
    a={M[c] for c in A[k] if c in M}; b={c for c in B[k] if c in inv}; g=sum(max(.5,2.6-.4*math.log2(1+len(Q[c]['U' if k=='C' else 'C']))) for c in a&b); s+=g-.6*len(a^b)
    if g>1: kinds.add(name)
  s-=.25*abs(len(set(A['C']))-len(set(B['C'])))
  return max(-9,min(25,s)),kinds
GP,GQ=-2.2,-0.9
def lse(*v):
  m=max(v); return m if m==-math.inf else m+math.log(sum(math.exp(x-m) for x in v))
def segment(ps,qs):
  n,m=len(ps),len(qs)
  if not n or not m or n*m>3000000: return []
  E=[[ev(p,q) for q in qs] for p in ps]; F=[[-math.inf]*(m+1) for _ in range(n+1)]; G=[[-math.inf]*(m+1) for _ in range(n+1)]; F[0][0]=0; G[n][m]=0
  for i in range(n+1):
    for j in range(m+1):
      if i or j: F[i][j]=lse(F[i-1][j]+GP if i else -math.inf,F[i][j-1]+GQ if j else -math.inf,F[i-1][j-1]+E[i-1][j-1][0] if i and j else -math.inf)
  for i in range(n,-1,-1):
    for j in range(m,-1,-1):
      if i<n or j<m: G[i][j]=lse(G[i+1][j]+GP if i<n else -math.inf,G[i][j+1]+GQ if j<m else -math.inf,G[i+1][j+1]+E[i][j][0] if i<n and j<m else -math.inf)
  Z=F[n][m]; out=[]
  for i in range(n):
    for j in range(m):
      pr=F[i][j]+E[i][j][0]+G[i+1][j+1]-Z
      if pr>-1.2: out.append((ps[i],qs[j],math.exp(min(0,pr)),E[i][j][1]))
  return out
anchors=chain(known); lost=len(known)-len(anchors); prob={p:(1.0,'first pass: '+old[p][1]) for p in anchors}
for rnd in range(8):
  M.clear(); inv.clear(); M.update(anchors); inv.update({q:p for p,q in anchors.items()})
  A=sorted(anchors,key=PP.get); cuts=[(-1,-1)]+[(PP[p],QP[anchors[p]]) for p in A]+[(len(PS),len(QS))]; new={}
  for (i,j),(k,l) in zip(cuts,cuts[1:]):
    for p,q,pr,kinds in segment(PS[i+1:k],QS[j+1:l]):
      if pr>=(.9 if rnd<7 else .5): new[p]=(q,pr,'+'.join(sorted(kinds|{'place'})))
  add={p:v for p,v in new.items() if p not in anchors and v[1]>=.9}
  for p,(q,pr,w) in new.items(): prob[p]=(pr,w)
  final={**anchors,**{p:v[0] for p,v in new.items()}}
  if rnd<7: anchors.update({p:v[0] for p,v in add.items()})
if TESTSEED is not None:
  B=collections.defaultdict(lambda:[0,0])
  for p,q in hid.items():
    if p in final: b=min(int(prob[p][0]*10),9); B[b][0]+=final[p]==q; B[b][1]+=1
  g=sum(final.get(p)==q for p,q in hid.items()); f=sum(p in final for p in hid)
  print(f'seed {TESTSEED}: hidden {len(hid)}, named again {f}, the same name {g}; by probability',{f'{k/10:.1f}+':f'{a}/{n}' for k,(a,n) in sorted(B.items())})
else:
  with open(ROOT+'/work/names2.tsv','w') as f:
    f.write('pc_address\tname\tfile\twhy\tscore\tps2_address\n')
    for p in sorted(final): q=final[p]; f.write(f"{p:08x}\t{info[q]['name']}\t{info[q]['file']}\t{prob[p][1]}\t{prob[p][0]:.2f}\t{q&0xffffffff:08x}\n")
  tb=sum(P[p]['n'] for p in PS); lv=[p for p in final if 'level' in Q[final[p]]]
  print('first pass',len(known),'out of order',lost,'| now named',len(final),'of',len(PS),f"= {sum(P[p]['n'] for p in final)/tb:.0%} of the code | 0.9 or better",sum(prob[p][0]>=.9 for p in final),'| level functions',len(lv))
  print(collections.Counter(prob[p][1] if not prob[p][1].startswith('first') else 'first pass' for p in final).most_common(12)); print([(hex(p),info[q]['name'],old[p][1]) for p,q in known.items() if p not in chain(known)][:12])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
