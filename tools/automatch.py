"""Find, without anybody reading a function, C that compiles to the game's exact bytes.
Usage, from the project folder:
  python3 -I tools/automatch.py --ghidra     first, or after work/ghidra changed: export Ghidra's text again (2-3 minutes)
  python3 -I tools/automatch.py              compile every game function once and judge it (2-3 minutes)
  python3 -I tools/automatch.py --search     try single rewrites on what is still different, small functions first; then run the line above.
                                             --minutes 30  --max 260 (largest function, bytes)  --rounds 3  --only 200 (a sample)
                                             What it finds is kept, and a second run goes on with the rest; --again tries all once
                                             more (after a change in tools/auto)
Other compiler settings can be added at the end after --flags, for example --flags "/O2 /GS /Oa".
How: tools/ghidra/AutoExport.java decompiles a copy of the project so that every caller shows every argument, also the ones the
compiler passes in registers to static functions. tools/auto/text.py turns each text into C for the 2002 compiler. tools/auto/rewrite.py
holds the rewrites. Most keep the meaning, some change a type; the bytes decide, and only an identical result is kept
(work/auto/found.json).
Writes work/auto/result.tsv, and the C of the identical ones in work/auto/c. Then run tools/autoverify.py: it builds and checks again."""
import sys,pathlib
R=pathlib.Path(__file__).resolve().parent.parent; sys.path.insert(0,str(R/'tools/auto'))
import json,argparse,shutil,difflib,random,zlib,time,os
from build import *
import rewrite
ap=argparse.ArgumentParser(); ap.add_argument('--ghidra',action='store_true'); ap.add_argument('--search',action='store_true'); ap.add_argument('--again',action='store_true'); ap.add_argument('--max',type=int,default=260)
ap.add_argument('--rounds',type=int,default=3); ap.add_argument('--only',type=int,default=10**9); ap.add_argument('--minutes',type=float,default=30); ap.add_argument('--flags',default='/O2 /GS'); ap.add_argument('--jobs',type=int,default=5)
D=R/'work/auto'; FOUND=D/'found.json'; TRIED=D/'tried.json'

def ghidra():
  P=D/'gproj'; shutil.rmtree(P,ignore_errors=True); shutil.rmtree(D/'text',ignore_errors=True); shutil.copytree(R/'work/ghidra',P,ignore=shutil.ignore_patterns('*.lock*'))
  sys.path.insert(0,str(R/'tools')); from setup import ghidra; head,env=ghidra()
  p=subprocess.run([head,P,'sh4','-process','-noanalysis','-max-cpu',str(A.jobs),'-scriptPath',R/'tools/ghidra','-postScript','AutoExport.java',D/'text','5','575000'],env=env,capture_output=True,text=True)
  (D/'ghidra.log').write_text(p.stdout+p.stderr); TRIED.unlink(missing_ok=True); print(*re.findall(r'ROUND .*?(?= \(Ghidra)',p.stdout),sep='\n')
  n=len(list((D/'text/round4').glob('*.c'))); print(n,'texts'); sys.exit(n==0)

def make(src,ad,s,o):
  src.over={ad:s}; t=emit(src,ad,o); src.over={}; return t
def plain(src,src0,flags):
  "before any rewriting: the same functions from Ghidra's first round, where a caller still shows arguments that the called function never uses"
  V={r['address']:r['result'] for r in tsv(D/'result.tsv')}
  todo=[a for a in GAME if V.get(a)!='proven' and a not in src.found and src0(a)]; it=[(a,)+emit(src0,a,{}) for a in todo]
  r=build(it,jobs=A.jobs,flags=flags); mend(it,r,jobs=A.jobs,flags=flags); w=[a for a in todo if judge(r[a],a)[0]=='proven']; print(f"Ghidra's first round: {len(todo)} tried, {len(w)} proven",flush=True)
  for a in w: src.found[a]=dict(s={},o={},path=['round0'],src=0)
  FOUND.write_text(json.dumps(src.found))
def run(src,src0,flags):
  "judge every function: the found rewrite if there is one, else the plain text"
  found=src.found; it=[]
  for ad in GAME:
    f=found.get(ad); q=src0 if f and f.get('src')==0 else src; s=q(ad)
    if not s: continue
    t,e=make(q,ad,dict(s,**f['s']) if f else s,f['o'] if f else {})
    if t: it.append((ad,t,e))
  r=build(it,jobs=A.jobs,flags=flags); T=mend(it,r,jobs=A.jobs,flags=flags); E={a:e for a,_,e in it}
  shutil.rmtree(D/'c',ignore_errors=True); (D/'c').mkdir(parents=True); V={}
  for ad in GAME:
    if ad not in r: V[ad]=('no text',0,0,''); continue
    V[ad]=judge(r[ad],ad)
    if V[ad][0] in('proven','not checkable'): (D/'c'/f'{ad}.{E[ad]}').write_text(T[ad],encoding='latin1',errors='replace')
  with open(D/'result.tsv','w') as f:
    f.write('address\tsize\tresult\tdiffering\tlength\tnote\n')
    for ad,(v,d,m,n) in V.items(): f.write(f"{ad}\t{SIZE[ad]}\t{v}\t{d}\t{m}\t{re.sub(chr(92)+'s+',' ',n)[:200]}\n")
  C=collections.Counter(x[0] for x in V.values()); print(len(V),'functions',dict(C)); print('identical bytes',sum(V[a][2] for a in V if V[a][0]=='proven'),'; from a rewrite',sum(a in found and V[a][0]=='proven' for a in V))
  return V

NRM=lambda l: re.sub(r'^(j\w+|call) .*',r'\1',l)
def game_code(ads):
  "the game's instructions, with the addresses the linker filled in blanked like ours"
  return {a:[re.sub(r'0x(?:5[b-f]|6[0-9a-f]|[7-9a-f][0-9a-f]|1[0-3][0-9a-f]{2})[0-9a-f]{4}\b','0x0',NRM(x)) for _,x in d] for a,d in zip(ads,dis_many([rd(int(a,16),SIZE[a]) for a in ads]))}
def likeness(res,G):
  "2 = proven, else how alike the instructions are (0 to 1), -1 = does not compile"
  need=[];out={}
  for k,(ob,ad) in res.items():
    j=judge(ob,ad)
    if j[0]=='proven': out[k]=2
    elif j[0] in('does not compile','missing'): out[k]=-1
    else: need.append((k,ad,bytes(same(ob,ob.funcs()['FUN_'+ad],int(ad,16))[2] or b'')))
  for (k,ad,_),d in zip(need,dis_many([c for *_,c in need]) if need else []): out[k]=difflib.SequenceMatcher(None,G[ad],[NRM(x) for _,x in d],autojunk=False).ratio()
  return out
def choices(o,s):
  "settings for the whole function"
  if re.search('local_|Stack_',s['body']):
    for m in(5,3,0): yield f'merge{m}',dict(o,merge=m)     # how stack variables are put back together
  if kind(s)=='static':
    for q in range(1,6): yield f'perm{q}',dict(o,perm=q)   # order of the parameters of a static function
  if 'bool' in s['body'] or 'bool' in s['ret']: yield 'boolint',dict(o,bool='int')
  if 'code' in s['body']: yield 'com2',dict(o,com=2); yield 'com0',dict(o,com=0)   # which calls through pointers are __stdcall
  yield 'pfloat',dict(o,pfloat=1); yield 't10',dict(o,t10='double'); yield 't10b',dict(o,t10='double',f10=0); yield 'fret',dict(o,fret=0)
  if s['ret']=='void': yield 'retint',dict(o,ret='int')
  if 'FUN_' in s['body']: yield 'kr',dict(o,decl='kr'); yield 'keepf',dict(o,keepf=1)
  if kind(s)=='fast': yield 'asstatic',dict(o,asstatic=1); yield 'asstatic1',dict(o,asstatic=1,perm=1)
  if frame(s['name'][-8:]) in('E','A') and s['G']: yield 'noal',dict(o,al=False)
def search(src,todo,rounds,cap=24,flags=('/O2','/GS')):
  "hill climbing: try every single change, keep the one that brings the instructions closest, until the bytes are the game's"
  G=game_code(todo); I={a:{int(m[1],0)&0xffffffff for x in G[a] if (m:=re.search(r', (-?0x[0-9a-f]+|-?\d+)$',x))} for a in todo}
  cur={a:(src(a),{}) for a in todo}; path={a:[] for a in todo}; won={}; hist=collections.Counter(); k5=dict(jobs=A.jobs,flags=flags)
  it=[(a,)+make(src,a,*cur[a]) for a in todo]; r=build(it,**k5); mend(it,r,**k5); best=likeness({a:(r[a],a) for a in todo},G)
  live=[a for a in todo if best[a]<2 and (SIZE[a]<=140 or best[a]>=0.8)]; seen={a:set() for a in todo}
  for rnd in range(rounds):
    items=[];meta={}
    for a in live:
      s,o=cur[a]; L=[(l,s,q) for l,q in choices(o,s)]; first=len(L)
      try: L+=[(l,x,o) for l,x in rewrite.sites(s,I[a])]
      except Exception: hist['(rewrite failed)']+=1
      if len(L)>cap:
        P=[z for i,z in enumerate(L) if i<first or z[0][-1] in '*/'][:cap*2//3]; Q=[z for z in L if not any(z is p for p in P)]; L=P+random.Random(zlib.crc32(a.encode())+rnd).sample(Q,min(len(Q),cap-len(P)))
      for lab,s2,o2 in L:
        try: t,e=make(src,a,s2,o2)
        except Exception: hist['(text failed)']+=1; continue
        h=zlib.crc32(t.encode('latin1','replace'))
        if h in seen[a]: continue
        seen[a].add(h); key=(a,len(items)); items.append((key,t,e)); meta[key]=(lab,s2,o2)
    if not items: break
    t0=time.time(); r=build(items,**k5); mend(items,r,**k5); by=collections.defaultdict(list)
    for k,x in likeness({k:(r[k],k[0]) for k in r},G).items(): by[k[0]].append((x,-k[1]))
    nxt=[]
    for a in live:
      if not by[a]: continue
      x,k=max(by[a]); lab,s2,o2=meta[(a,-k)]
      if x==2: won[a]=dict(s={q:s2[q] for q in('body','params','ret')},o=o2,path=path[a]+[lab]); hist[lab.split(':')[0]]+=1
      elif x>best[a]+1e-9: best[a]=x; cur[a]=(s2,o2); path[a].append(lab); nxt.append(a)
    src.found.update(won); FOUND.write_text(json.dumps(src.found))
    live=nxt
  return won,hist
if __name__=='__main__':
  A=ap.parse_args(); flags=tuple(A.flags.split()); D.mkdir(parents=True,exist_ok=True)
  if A.ghidra: ghidra()
  src=Tidy(Src(D/'text/round4')); src.found=json.loads(FOUND.read_text()) if FOUND.exists() else {}
  src0=Tidy(Src(D/'text/round0')); src0.found=src.found
  if A.search:
    if not TRIED.exists() or A.again: plain(src,src0,flags)
    res={r['address']:r['result'] for r in tsv(D/'result.tsv')}; tried=set(json.loads(TRIED.read_text())) if TRIED.exists() and not A.again else set()
    todo=[a for a in GAME if a not in src.found and a not in tried and res.get(a) in('different','wrong link','does not compile') and SIZE[a]<=A.max and src(a)]
    if A.only<len(todo): todo=random.Random(3).sample(todo,A.only)
    todo.sort(key=lambda a:SIZE[a]); print(len(todo),'functions to try, small ones first'); t0=time.time(); n=k=0; H=collections.Counter()
    while k<len(todo) and time.time()-t0<A.minutes*60:   # in portions, each saved when it is done
      w,h=search(src,todo[k:k+250],A.rounds,flags=flags); n+=len(w); H+=h; tried|=set(todo[k:k+250]); TRIED.write_text(json.dumps(sorted(tried))); k+=250; print(f'{min(k,len(todo))} tried, {n} proven, {(time.time()-t0)/60:.0f} minutes, up to {SIZE[todo[min(k,len(todo))-1]]} bytes',flush=True)
    print(n,'more functions proven, saved in',FOUND); print('last step of each success:',H.most_common(50))
  else: run(src,src0,flags)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
