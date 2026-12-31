"""Do the prototype's structures and signatures fit the PC program? Decide which ones may be applied, and say why.
Usage: python3 -I tools/check_types.py [names table]     (default work/names.tsv; needs the columns pc_address, name, ps2_address)
TYPED=<folder> in front of the command works in another folder than work/typed; the other typed tools know it too.
Needs work/typed/ps2_types.json, ps2-access.tsv (ps2_types.py, ps2_access.py), pc-access.tsv + .params (TracePointers.java),
pc-calls.tsv (CallCleanup.java) and work/typed/control/c (ExportAll.java on the untyped program). work/typed/leave.txt may list
addresses to leave alone (typed_text.sh finds those whose text got worse, with past_end.py). Writes in work/typed/:
  layout-check.tsv      one line per structure: sizes, verdict, evidence counts, contradictions
  signature-check.tsv   one line per named function: apply or not, and why not
  pc_types.json         what ApplyTypes.java loads: PC layouts and the accepted signatures
  pc_types.h            the same types as C for the PC compiler, gaps written out as pad fields
  pc_protos.tsv         accepted signatures as C
The PC layout is worked out, not guessed per field: the same declarations laid out by Microsoft's rules (enums take 4 bytes), with
4-float vectors kept at multiples of 16. Per structure the program then picks 'aligned' or 'plain' by what the PC code does:
+1 for each PC access that lands on a field of the right size, -3 for one that lands across fields or in a gap (block copies excepted),
+4 for each field that the same function uses in both builds. Landing on some field proves little (most structures are full of
4-byte fields), so the verdict rests on the last test, repeated with all PC offsets moved by 4 to 16 bytes as a counter-check. Verdicts:
  agrees        3 or more fields used by the same function in both builds, 2 or more functions, clearly better than any moved version
                (1.2 times), no contradiction
  likely        some evidence and no contradiction, but too few functions, or a moved version would fit about as well
  no evidence   nothing named touches it; its layout is only worked out
Even in a structure that agrees, a field is only given to Ghidra up to its last checked place: the PC build put new fields into some
structures (sgCamera has two extra matrices), and that shifts everything behind them. A place is checked when the same function uses the
same field there in both builds, or when the headers in include/ have the field there (src-check.tsv, made by
check_against_src.py from pc_types_full.json). Fields behind it, and structures with no checked place, stay plain bytes. fields-check.tsv lists all.
  contradicted  some PC access does not fit, or a moved version fits better; it is not applied: pointers to it become void *"""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need
import sys,os,json,csv,collections,pathlib,re
R=pathlib.Path(__file__).resolve().parent.parent; sys.path.insert(0,str(R/'tools'))
from pc_layout import *; from ps2_types import ctype,order
T_=os.environ.get('TYPED','work/typed'); need(*[] if __name__=='__main__' and len(sys.argv)>1 else ['work/names.tsv'],*[T_+'/'+x for x in ('ps2_types.json','ps2-access.tsv','pc-access.tsv','pc-calls.tsv')]); O=R/T_; J=json.load(open(O/'ps2_types.json')); T=J['types']; F={f['address']:f for f in J['functions']}
isst=lambda n:n in T and T[n]['kind']!='enum'; isfl=lambda t:t[0]=='f' and t[1] in('float','double')
def rd(p):
  A=collections.defaultdict(lambda: collections.defaultdict(set)); X=collections.defaultdict(set)
  for l in open(p):
    f,pa,o,z,rw=l.rstrip('\n').split('\t')
    if o[0]=='x': X[f].add(pa); continue
    if 0<=int(o,16)<0x20000: A[f][pa].add((int(o,16),int(z)))
  return A,X
P,PX=rd(O/'pc-access.tsv'); Q,_=rd(O/'ps2-access.tsv')
N=[(r['pc_address'],r['ps2_address'],r['name']) for r in csv.DictReader(open(sys.argv[1] if __name__=='__main__' and len(sys.argv)>1 else R/'work/names.tsv'),delimiter='\t',quoting=3)]; pn={a:b for a,b,_ in N}
def tgt(t):
  """The structure a pointer leads to; one that is only a list of open length counts as its item."""
  n=target(t)
  while isst(n) and T[n]['size']==0 and len(T[n]['members'])==1 and T[n]['members'][0][2][0]=='a' and target(['p',T[n]['members'][0][2][2]]): n=target(['p',T[n]['members'][0][2][2]])
  return n
PS=Layout(T,'ps2'); slots=lambda t:1 if t[0]=='a' else max(1,(PS.sz(t)+3)//4)
def roots(b):
  """(PC slot, PS2 register number, structure) of each structure pointer a prototype function takes."""
  s=k=0; out=[]
  for nm,t in F[b]['params'] if b in F else []:
    n=tgt(t) if t[0] in 'pa' else None
    if isst(n): out.append((f'a{s}',f'i{k}',n))
    k+=not isfl(t); s+=slots(t)
  return out
def retst(b):
  t=F[b]['ret'] if b in F else ['f','void']; n=tgt(t) if t[0]=='p' else None
  return n if isst(n) else None
pure=lambda x:re.sub(r'\[\d+\]','',x)
class View:
  """One choice of layouts, and the evidence as seen through it."""
  def __init__(s,plain): s.L=Layout(T,'pc16',plain); s.lv={}; s.cv={}
  def leaves(s,L,n):
    k=(id(L),n)
    if k not in s.lv: s.lv[k]=L.leaves(n)
    return s.lv[k]
  def cover(s,n):
    if n not in s.cv:
      z=s.L.lay(n)[0]; d=[None]*z
      for o,q in s.leaves(s.L,n).items():
        for w,k,nm,t in q:
          for i in range(o,min(z,o+w)): d[i]=d[i] or (o,w,nm)
      s.cv[n]=d
    return s.cv[n]
  def at(s,L,n,o): z=L.lay(n)[0]; return s.leaves(L,n).get(o%z,[]) if z else []
  def follow(s,L,A,root,n,out):
    """All (path, structure) reachable from a typed root through pointer fields."""
    out[root]=n
    for p in A:
      if p.startswith(root+'.') and '.' not in p[len(root)+1:]:
        for w,k,nm,t in s.at(L,n,int(p[len(root)+1:],16))[:1]:
          m=tgt(t) if t[0]=='p' else None
          if isst(m): s.follow(L,A,p,m,out)
  def evidence(s):
    """[(structure, function or caller, PC accesses, PS2 accesses of the same path in the same function)]"""
    ev=[]
    for a in P:
      b=pn.get(a); q=Q.get(b,{}); rt=roots(b) if b else []
      rt+=[(p,'r:'+pn[p[2:]],retst(pn[p[2:]])) for p in P[a] if p.startswith('r:') and '.' not in p and p[2:] in pn and retst(pn[p[2:]])]
      for pr,qr,n in rt:
        pp={}; s.follow(s.L,P[a],pr,n,pp); qq={}; s.follow(PS,q,qr,n,qq); key=lambda L,rp,x:tuple(x[len(rp):].split('.')[1:])
        def named(L,root,paths):   # the path written with field names, so both builds can be compared
          o={}
          for x in paths:
            c=root; m=n; w=[]
            for st in x[len(root):].split('.')[1:]: h=s.at(L,m,int(st,16))[0]; w.append(pure(h[2])); m=tgt(h[3])
            o[tuple(w)]=x
          return o
        A,B=named(s.L,pr,pp),named(PS,qr,qq)
        for w,x in A.items():
          if P[a].get(x): ev.append((pp[x],a,P[a][x],q.get(B.get(w,''),set()) if b else set(),not w and pr[0]=='a'))
    return ev
  def judge(s,n,ac,det=None):
    """(fitting, misfitting) accesses. Past the end of the structure a misfit only means that the object is something bigger that
    starts with it, or a list; that is a matter for the function (past_end.py), not a misfit of the structure."""
    z=s.L.lay(n)[0]; g=b=0; seen=set(); ms=s.L.lay(n)[2]; tail=ms[-1][0] if ms and ms[-1][1][2][0]=='a' and ms[-1][1][2][1]<=0 else z   # a list of open length at the end
    if not z: return 0,0,seen
    lv=s.leaves(s.L,n); d=s.cover(n)
    for o,w in ac:
      q=o%z; hit=[x for x in lv.get(q,[]) if x[0]==w]
      if hit: g+=1; seen.add(pure(hit[0][2])); continue
      if o>=z or o>=tail: continue
      c=d[q:q+w]; run=w==4 and ((o-4,4) in ac and (o-8,4) in ac or (o+4,4) in ac and (o+8,4) in ac or (o-4,4) in ac and (o+4,4) in ac)
      if len(set(c))==1 and any(c) or run: continue   # part of one field, or inside a block copy
      if c and all(c) and w==4 and n and T[n]['kind']=='struct' and len({x[0] for x in c})>1 and any((o+i,1) in ac or (o+i,2) in ac for i in range(4)): continue   # small neighbours read at once and apart
      b+=1
      if det is not None: det.append((o,w,[x and x[2] for x in dict.fromkeys(c)]))
    return g,b,seen
  def names(s,L,n,ac,shift=0):
    """The 4-byte places (with their full names) that these accesses touch, all offsets moved by 'shift'."""
    z=L.lay(n)[0]; lv=s.leaves(L,n); return {x[2] for o,w in ac for k in range(0,w,4) if 0<=o+k+shift<z for x in lv.get(o+k+shift,[])[:1]}
  def score(s,ev,only=None):
    t=0
    for n,a,pc,ps,_ in ev:
      g,b,_s=s.judge(n,pc); t+=g-3*b+4*len(s.names(s.L,n,pc)&s.names(PS,n,ps))
    return t
def main():
  st=[n for n in T if isst(n)]; differ=[n for n in st if Layout.ps2al(T,n)[1]>=16]   # the ones where 'aligned' or 'plain' can matter
  held=collections.defaultdict(set)
  for m in st:
    for q in T[m]['members']:
      t=q[2]
      while t[0]=='a': t=t[2]
      if t[0]=='t': held[t[1]].add(m)
  def up(n,r=None):
    r=r if r is not None else set()
    if n not in r: r.add(n); [up(m,r) for m in held[n]]
    return r
  plain=set(); gain={}
  for rnd in range(4):
    v=View(plain); ev=v.evidence(); touched={e[0] for e in ev}; before=set(plain)
    for n in differ:
      if not up(n)&touched: continue
      # only evidence in functions that touch n or a holder of n can change; its paths are followed again under each choice
      fn={e[1] for e in ev if e[0] in up(n)}
      def tot(pl):
        w=View(pl); global P; keep=P; P={a:keep[a] for a in fn}; e=w.evidence(); P=keep; return w.score(e)
      a,b=tot(plain),tot(plain^{n}); gain[n]=(a,b) if n not in plain else (b,a)
      if b>a+3: plain^={n}; gain[n]=(a,b)
    print('round',rnd+1,'plain:',sorted(plain))
    if plain==before: break
  v=View(plain); ev=v.evidence(); L=v.L
  conf={}
  # evidence per structure
  by=collections.defaultdict(list); [by[e[0]].append(e) for e in ev]; verdict={}; rows=[]; nm={a:n for a,_,n in N}; bad_fn=collections.defaultdict(list)
  for n in st:
    seen=set(); fns=set(); two=set(); g=both=ps=0; con=[]; mv=collections.Counter(); okp=set()
    for _,a,pc,q,direct in by[n]:
      det=[]; r=v.judge(n,pc,det); g+=r[0]
      if r[0]: fns.add(a)
      if det: con.append((a,det)); bad_fn[a].append((n,det,r[0],direct))
      if q:
        y=v.names(PS,n,q); x=v.names(L,n,pc)&y; both+=len(x); ps+=len(y); seen|=x
        if x: two.add(a)
        z=L.lay(n)[0]; okp|={o+k for o,w in pc for k in range(0,w,4) if o+k<z and any(h[2] in x for h in v.at(L,n,o+k)[:1])}
        for d in (-16,-12,-8,-4,4,8,12,16): mv[d]+=len(v.names(L,n,pc,d)&y)
    # one function against many is a doubt about that function's name, not about the structure
    cf={a for a,_ in con}; real=len(cf)>1 and len(cf)*4>len(fns) or len(cf)>=1 and len(fns-cf)<3; sh=max(mv.values(),default=0)
    verdict[n]='contradicted' if con and real or sh>both+3 else 'agrees' if len(seen)>=3 and len(two)>=2 and both>=1.2*sh else 'likely' if g else 'no evidence'
    conf[n]=okp; z0,z1=T[n]['size'],L.lay(n)[0]; same=z0==z1 and [m[0] for m in T[n]['members']]==[o for o,_ in L.lay(n)[2]]
    al=('plain' if n in plain else 'aligned')+(' (score aligned %d, plain %d)'%gain[n] if n in gain and gain[n][0]!=gain[n][1] else ' (undecided)') if n in differ else ''
    rows.append((n,f'{z0:#x}',f'{z1:#x}','same' if same else 'moved',verdict[n],len(seen),len(two),len(fns),f'{both}/{ps}',sh,al,'; '.join(f"{nm.get(a,a)}: "+', '.join(f'{o:x}:{w}' for o,w,_ in d[:4]) for a,d in con[:5])))
  rows.sort(key=lambda r:(-int(r[8].split('/')[0]),-r[7],r[0]))
  with open(O/'layout-check.tsv','w') as f:
    f.write('structure\tps2_size\tpc_size\toffsets\tverdict\tfields_used_in_both\tfunctions_with_both\tfunctions_on_pc\tsame_place_in_both/ps2_total\tbest_if_moved\talignment\tcontradictions (function: offset:bytes)\n')
    [f.write('\t'.join(map(str,r))+'\n') for r in rows]
  print('structures',len(st),dict(collections.Counter(verdict.values())),'moved',sum(r[3]=='moved' for r in rows))
  src={x['structure']:x for x in csv.DictReader(open(O/'src-check.tsv'),delimiter='\t',quoting=3)} if (O/'src-check.tsv').exists() else {}
  hold=[n for n in reversed(order(T)) if isst(n)]   # holders first, so a checked place inside them also counts for the structures they hold
  for n in hold:
    if n in src and src[n]['checked_to']!='': conf[n].add(int(src[n]['checked_to'],16))
    if n in src and src[n]['fields_elsewhere'] and verdict[n]=='no evidence': verdict[n]='likely'
    for o,m in L.lay(n)[2]:
      t=m[2]; 
      while t[0]=='a': t=t[2]
      if t[0]=='t' and isst(t[1]) and L.sz(t): conf[t[1]]|={(q-o)%L.sz(t) for q in conf[n] if o<=q<o+L.sz(m[2])} if verdict[n]!='contradicted' else set()
  trust={n:max(conf[n],default=-1) for n in st}
  with open(O/'fields-check.tsv','w') as f:
    f.write('structure\tpc_offset\tfield\ttype\tchecked\n')
    for n in st:
      for o,m in L.lay(n)[2]: f.write(f"{n}\t{o:x}\t{m[1]}\t{ctype(m[2])}\t{'contradicted' if verdict[n]=='contradicted' else 'yes' if any(o<=q<o+max(1,L.sz(m[2])) for q in conf[n]) else 'between checked places' if o<=trust[n] else 'no'}\n")
  print('structures with a checked place',sum(trust[n]>=0 and verdict[n]!='contradicted' for n in st))
  # signatures
  par={}; calls=collections.defaultdict(list)
  for l in open(O/'pc-access.tsv.params'):
    p=l.rstrip('\n').split('\t'); par[p[0]]=(p[3:-1],p[-1][4:])
  for l in open(O/'pc-calls.tsv'):
    a,_,c=l.rstrip('\n').split('\t'); calls[a.zfill(8)].append(None if c=='-' else int(c)//4)
  FN={r['address']:r['name'] for r in csv.DictReader(open(O/'control/functions.tsv'),delimiter='\t',quoting=3)}; want={FN[a]:a for a,_,_ in N if a in FN}
  passed=collections.defaultdict(collections.Counter)   # how many parameters the untyped text passes at each call
  for p in sorted((O/'control/c').glob('*.c')):
    t=re.sub(r'"(\\.|[^"\\])*"','""',re.sub(r'/\*.*?\*/','',p.read_text(encoding='latin1'),flags=re.S)); t=t[t.find('{'):]
    for m in re.finditer(r'\b([A-Za-z_]\w*)\(',t):
      if m[1] not in want: continue
      d=1; i=m.end(); c=0
      while d and i<len(t): ch=t[i]; d+=(ch in '([')-(ch in ')]'); c+=ch==',' and d==1; i+=1
      passed[want[m[1]]][c+1 if t[m.end():i-1].strip() else 0]+=1
  hand=set((O/'leave.txt').read_text().split()) if (O/'leave.txt').exists() else set()
  def returns(a):
    """Does the untyped text clearly return something? A number other than 0, or a call's result kept while other work is done."""
    p=O/f'control/c/{a}.c'; l=[x.strip() for x in p.read_text(encoding='latin1').split('\n{',1)[-1].split('\n') if x.strip()] if p.exists() else []
    for i,x in enumerate(l):
      m=re.fullmatch(r'return (.+);',x)
      if not m: continue
      if re.fullmatch(r'0x[0-9a-f]+|-?\d+|true',m[1]) and m[1] not in('0','0x0'): return True
      k=max([j for j in range(i) if re.match(re.escape(m[1])+r' = .*\(.*\);$',l[j])]+[-1]) if re.fullmatch(r'\w+',m[1]) else -1
      if 0<=k<i-1 and not any(y.startswith(('if','}','else','do','while')) for y in l[k+1:i]): return True
    return False
  out=[]; accepted=[]
  for a,b,name in N:
    f=F.get(b); ps,rt=par.get(a,([],'')); why=[]; used=[p.split(':') for p in ps if not p.endswith(':unused')]
    M=max([int(p[0][1:])+max(1,(int(p[1])+3)//4) for p in used if p[0][0]=='a']+[0]); reg=[p[1] for p in used if p[0]=='reg']
    c=calls.get(a,[]); known=[x for x in c if x is not None]; C=min(known) if known else None
    if not f: out.append((a,name,'no signature','','','','the prototype has no description of it')); continue
    E=sum(slots(t) for _,t in f['params'])
    if M<E and not reg and (O/f'control/c/{a}.c').exists(): reg=sorted(set(re.findall(r'\b(?:in|unaff)_([ABCD][LH]|E[A-D]X|E[SD]I)\b',(O/f'control/c/{a}.c').read_text(encoding='latin1'))))
    if reg: why.append('takes parameters in registers'+(': '+' '.join(reg) if reg[0]!='register' else ''))
    G={k:x for k,x in passed[a].items() if k} or passed[a]; top=max(G,key=lambda k:(G[k],-k)) if G else None; share=G[top]/sum(G.values()) if G else 0
    st=', a static function: the compiler may pass the rest in registers' if f['static'] else ''
    if M>E: why.append(f'reads {M} parameters, the prototype has {E}'+(' (none described: maybe a printf-like function or an old-style definition)' if not E else ''))
    elif M<E and top is not None and top<E and share>.5: why.append(f'reads {M} parameters and callers pass {top}, the prototype has {E}'+st)
    elif top is not None and top>E and share==1 and (sum(G.values())>2 and (C is None or C>=top) or C==top): why.append(f'reads {M} parameters but all callers pass {top}, the prototype has {E}')
    s=0
    for pnm,t in f['params']:
      pt=next((p for p in used if p[0]==f'a{s}'),None); acc=[x for x in P[a] if x==f'a{s}'] if a in P else []
      if isfl(t) and acc: why.append(f'{pnm} is a float in the prototype, a pointer here')
      if not isfl(t) and pt and pt[2] in('float','double') : why.append(f'{pnm} is not a float in the prototype, here it is')
      s+=slots(t)
    fr=rt.startswith('float') or rt=='double'
    if fr and not isfl(f['ret']): why.append(f"returns {ctype(f['ret'])} in the prototype, a float here")
    if a in hand: why.append('its typed text reads registers: takes parameters in registers')
    for n,det,g,direct in bad_fn.get(a,[]):
      if verdict[n]!='contradicted' and direct: why.append(f'offsets do not fit {n}: '+', '.join(f'{o:x}:{w}' for o,w,_ in det[:4]))
    ok=not why; ret=f['ret']
    if ok and ret==['f','void'] and rt!='void' and returns(a): ret=['f','unsigned char' if rt in('bool','undefined1','byte','char') else 'int']; why.append('void in the prototype, but it returns a value here: '+ret[1]+' used')
    out.append((a,name,'apply' if ok else 'leave',E,M,'-' if C is None else C,'; '.join(why)))
    if ok: accepted.append({'address':a,'name':name,'ret':ret,'params':f['params']})
  with open(O/'signature-check.tsv','w') as h:
    h.write('pc_address\tname\tdecision\tprototype_parameters\tused_here\tfewest_passed\twhy\n'); [h.write('\t'.join(map(str,x))+'\n') for x in out]
  print('signatures',dict(collections.Counter(x[2] for x in out))); print(collections.Counter(re.sub(r'\b[\w ]*\b(?= is )|\d+|(?<=fit )\w+.*|(?<=registers): .*|(?<=returns ).*',' _',w) for x in out for w in x[6].split('; ') if w).most_common(14))
  FULL=False
  ANY=[['f','int'],['f','float'],['p',['f','void']]]
  def tame(t):
    """A type as Ghidra and the PC compiler should see it. void * stands for a pointer to a contradicted structure, and for a pointer
    to the developers' 4-byte 'anything' union (int, float, pointer: Ghidra would pick a member by itself and write conversions that
    are not in the program). A pointer to a structure that is only a list of open length becomes a pointer to the list's first item."""
    if t[0]=='p':
      q=t[1]
      while q[0]=='a': q=q[2]
      if not FULL and q[0]=='t' and isst(q[1]) and (t[1][0]!='t' or T[q[1]]['size']) and trust[q[1]]<0: return ['p',['f','void']]
      if q[0]=='t' and (verdict.get(q[1])=='contradicted' or T[q[1]]['kind']=='union' and set(map(str,ANY))<={str(m[2]) for m in T[q[1]]['members']}): return ['p',['f','void']]
      if t[1][0]=='t' and T[t[1][1]]['kind']!='enum' and T[t[1][1]]['size']==0 and len(T[t[1][1]]['members'])==1 and T[t[1][1]]['members'][0][2][0]=='a': return ['p',tame(T[t[1][1]]['members'][0][2][2])]
      return ['p',tame(t[1])]
    if t[0]=='t' and isst(t[1]) and (verdict.get(t[1])=='contradicted' or not FULL and trust[t[1]]<0): return ['a',L.sz(t),['f','unsigned char']]
    return ['a',t[1],tame(t[2])] if t[0]=='a' else ['fn',tame(t[1]),[tame(x) for x in t[2]]] if t[0]=='fn' else t
  # PC types: shared memory becomes named unions, gaps stay gaps (the header writes them out)
  for FULL in (True,False):
    PC={}; en=set(); fnames={r['name'] for r in csv.DictReader(open(O/'control/functions.tsv'),delimiter='\t',quoting=3)}|set(T)
    for n in sorted(T):
      x=T[n]
      if x['kind']=='enum':
        vals=[]
        for k,i in x['values']:
          q=k if k not in en and k not in fnames else n+'__'+k
          en.add(q); vals.append([q,i])
        PC[n]={'kind':'enum','size':4,'values':vals}; continue
      z,al,ms=L.lay(n)
      if verdict[n]=='contradicted' or not FULL and trust[n]<0: continue
      if not FULL and x['kind']!='union': ms=[(o,m) for o,m in ms if o<=trust[n]]
      if x['kind']=='union': PC[n]={'kind':'union','size':z,'members':[[0,m[1],m[2]] for _,m in ms]}; continue
      pos={id(m):o for o,m in ms}; M=[]; units=set()
      for e in body(T,n):
        if e[0]=='m' and id(e[1]) not in pos or e[0]=='u' and not all(id(m) in pos for arm in e[3] for m in arm): continue
        if e[0]=='m':
          m=e[1]; o=pos[id(m)]
          if len(m)>3:   # bit fields: only the whole unit is given, the bits' names go in the note
            if o in units: M[-1][3]+=f', {m[1]}:{m[4]}'
            else: units.add(o); M.append([o,f'bits_{o:x}',m[2],f'bits {m[1]}:{m[4]}'])
          else: M.append([o,m[1],m[2]])
        else:
          o=min(pos[id(m)] for arm in e[3] for m in arm); un=f'{n}_u_{o:x}'; UM=[]; hi=0
          for k,arm in enumerate(e[3]):
            if len(arm)==1 and pos[id(arm[0])]==o: UM.append([0,arm[0][1],arm[0][2]]); hi=max(hi,L.sz(arm[0][2])); continue
            sn=f'{un}_s{k}'; q=max(pos[id(m)]+L.sz(m[2]) for m in arm)-o; PC[sn]={'kind':'struct','size':q,'members':[[pos[id(m)]-o,m[1],m[2]] for m in arm]}; UM.append([0,f's{k}',['t',sn]]); hi=max(hi,q)
          PC[un]={'kind':'union','size':hi,'members':UM}; M.append([o,f'u_{o:x}',['t',un]])
      PC[n]={'kind':'struct','size':z,'members':M}
    for x in PC.values():   # one name twice in a structure would not compile
      c=collections.Counter()
      for m in x.get('members',[]):
        if m[1] in('near','far','interrupt','huge'): m[1]+='_'   # words the PC compiler keeps for itself
        c[m[1]]+=1
        if c[m[1]]>1: m[1]+=f'_{m[0]:x}'
    for x in PC.values():
      for m in x.get('members',[]): m[2]=tame(m[2])
    for x in PC.values():   # a list of open length at the end, with filler bytes behind it: give it those bytes
      M=x.get('members',[])
      if x['kind']=='struct' and M and M[-1][2][0]=='a' and M[-1][2][1]<=0 and x['size']>M[-1][0]:
        z=psize(PC,M[-1][2][2]); k=(x['size']-M[-1][0])//z if z else 0
        if k: M[-1][2]=['a',k,M[-1][2][2]]
        else: M.pop()
    if FULL: json.dump({'types':PC},open(O/'pc_types_full.json','w'))
  for f in accepted: f['ret']=tame(f['ret']); f['params']=[[re.sub(r'\W','_',p) or f'param_{i+1}',tame(['p',t[2]] if t[0]=='a' else t)] for i,(p,t) in enumerate(f['params'])]
  FNS={}   # function types get readable names, the same in Ghidra and in the header
  def word(t): return {'f':lambda:re.sub(r'unsigned ','u',t[1]).strip('_').replace(' ','_'),'t':lambda:t[1],'p':lambda:word(t[1])+'p','a':lambda:word(t[2])+str(t[1]),'fn':lambda:'fn'}[t[0]]()
  def tag(t):
    if t[0]=='fn':
      tag(t[1]); [tag(x) for x in t[2]]; del t[3:]; q='fn_'+'_'.join([word(t[1]),*([word(x) for x in t[2]] or ['any'])]); n=q; i=2
      while n in PC or n in FNS and FNS[n]!=t: n=f'{q}_{i}'; i+=1
      FNS.setdefault(n,json.loads(json.dumps(t))); t.append(n)
    elif t[0] in 'pa' : tag(t[1] if t[0]=='p' else t[2])
  for x in PC.values(): [tag(m[2]) for m in x.get('members',[])]
  for f in accepted: tag(f['ret']); [tag(t) for _,t in f['params']]
  json.dump({'order':order(PC),'types':PC,'functions':accepted,'fn':FNS},open(O/'pc_types.json','w'),indent=0)
  with open(O/'pc_types.h','w') as f:
    f.write('/* The prototype\'s types laid out for the PC build, made by tools/check_types.py. "agrees" and the rest: see layout-check.tsv. */\n'); f.write(pc_header(PC,verdict,fns=FNS))
  with open(O/'pc_protos.tsv','w') as f: [f.write(f"{x['address']}\t{x['name']}\t{ctype(x['ret'],x['name']+'('+(', '.join(ctype(t,q) for q,t in x['params']) or 'void')+')')}\n") for x in accepted]
def psize(PC,t): return FS[t[1]] if t[0]=='f' else PC[t[1]]['size'] if t[0]=='t' else t[1]*psize(PC,t[2]) if t[0]=='a' else 4
def gap(a,b): return '  unsigned char '+', '.join(f'field_0x{i:x}' for i in range(a,b))+';' if b-a<=64 else f'  unsigned char field_0x{a:x}[{b-a}];'   # Ghidra's own names for undescribed bytes
def pc_header(PC,verdict,only=None,fns={}):
  od=[n for n in order(PC) if only is None or n in only]; o=['typedef struct { unsigned int w[4]; } u128;']
  o+=[f"typedef {PC[n]['kind']} {n} {n};" for n in od if PC[n]['kind']!='enum']
  o+=[f"typedef enum {n} {{ {', '.join(f'{k} = {i}' for k,i in PC[n]['values'])} }} {n};" for n in od if PC[n]['kind']=='enum']
  o+=[f'typedef {ctype(t,n)};' for n,t in fns.items()]
  for n in od:
    x=PC[n]
    if x['kind']=='enum': continue
    o.append(f"{x['kind']} {n} {{ /* {x['size']:#x} bytes; {verdict.get(n,'')} */"); end=0
    for m in x['members']:
      if x['kind']=='struct' and m[0]>end: o.append(gap(end,m[0]))
      o.append(f"  {ctype(m[2],m[1])}; /* {m[0]:x}{' '+m[3] if len(m)>3 else ''} */"); end=max(end,m[0]+psize(PC,m[2]))
    if x['kind']=='struct' and x['size']>end: o.append(gap(end,x['size']))
    if not x['members'] and not x['size']: o.append('  unsigned char none;')
    o.append('};')
  return '\n'.join(o)+'\n'
if __name__=='__main__': main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
