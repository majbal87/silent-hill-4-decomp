"""Find every function of Microsoft's library code in the Xbox program: follow the instructions from known beginnings, then read what is left between them.
This made the list libs/xbox/functions.tsv (address, bytes, library), against which libs/tools/judge.py counts; how sure the list is: docs/xbox/library-code.md.
Beginnings, by sureness:
  A  something leads there: a call or jump from read code (the game's or the library's), the program's start, a function in the open lists of names, an address held by read code (push/mov) or by a 4-byte cell of data
  B  nothing found leads there, but the bytes after the end of the function before read whole as instructions up to an end (ret, jmp)
Usage: python3 -I tools/xbox/library_scan.py
Reads the program and three lists that other tools make: work/xbox/calls.tsv (tools/xbox/calls.py), work/xbox/libnames.tsv (tools/xbox/libnames.py), work/xbox/link/links.tsv (tools/xbox/link/final.py).
Writes work/xbox/library-scan/functions.tsv: address, bytes (its instructions and the jump tables of its switches), library, what leads to it. Prints how much of each library it read, and whether
its list is the one in libs/ (if that folder is here). Exit status: 0 the same list, or no list to compare with; 1 another one; 2 something is missing.
From Python: scan() gives everything it found."""
import sys,struct,bisect,pathlib,collections,csv
R=pathlib.Path(__file__).resolve().parents[2]; sys.path.insert(0,str(R/'tools/xbox'))
from xbe import Xbe; from x86len import one
for f,by in ('original/xbox-us/default.xbe','tools/setup.py --xbox "<the disc image, or default.xbe>"'),('work/xbox/calls.tsv','tools/xbox/calls.py'),('work/xbox/libnames.tsv','tools/xbox/libnames.py'),('work/xbox/link/links.tsv','tools/xbox/link/final.py'):
  if not (R/f).exists(): print(f'{f} is missing: python3 -I {by} makes it',file=sys.stderr); sys.exit(2)
X=Xbe(); LIB0=0x172251      # the first of Microsoft's functions in .text
SEC={s[0]:(s[1],s[2],s[4]) for s in X.sec}      # name -> address, size in memory, size in the file
TXT=(LIB0,SEC['.text'][0]+SEC['.text'][1])
GAME4=[(0x17f100,0x17f15a)]
RANGE={'.text':TXT}; RANGE.update({n:(SEC[n][0],SEC[n][0]+SEC[n][2]) for n in('D3D','D3DX','XGRPH','DSOUND','XMV','XPP')})
B={n:X.rd(a,e-a) for n,(a,e) in RANGE.items()}
NOTCODE=[(0x179280,0x179288)]      # the letters VC20XC00, a mark in front of the runtime's exception handler
def rng(a):
  for n,(s,e) in RANGE.items():
    if s<=a<e and not GAME4[0][0]<=a<GAME4[0][1]: return n
  return None
def scan():
  names={}; kinds={}
  for r in csv.DictReader(open(R/'work/xbox/libnames.tsv'),delimiter='\t',quoting=csv.QUOTE_NONE):
    a=int(r['address'],16); names.setdefault(a,(r['name'],r['library'],r['how found'],r['kind']))
  start=collections.defaultdict(set)            # address -> who says so
  code={}                                       # instruction start -> length
  own={}                                        # instruction start -> function that first reached it
  tables={}                                     # jump or index tables inside code: address -> (bytes, kind, users function)
  ref=collections.defaultdict(set)              # target -> {(from function or 'game'/'data', at, kind)}
  datarefs=collections.defaultdict(set)         # function -> {data address}
  inner=set()                                   # code reached only by exception tables
  noret=set(); work=[]
  def seed(a,why):
    if rng(a) is None: return
    if a not in start: work.append(a)
    start[a].add(why)
  def flow(f0,first=None):
    n=rng(f0); s,e=RANGE[n]; b=B[n]; todo=[first or f0]; hist=[]
    while todo:
      a=todo.pop(); prev=[]
      while s<=a<e and a not in code:
        r=one(b,a-s,a)
        if r is None: bad.append((f0,a)); break
        l,k,t,F,c=r; code[a]=l; own[a]=f0; cls[a]=c; prev.append((a,l,k,F))
        for p,v,kk in F:
          if kk=='fs': continue
          if rng(v) or X.where(v): refs.append((f0,a,v,kk,a+p))
        if k=='jcc': todo.append(t)
        elif k=='jmp':
          if rng(t): jm.append((f0,a,t)); todo.append(t)
          else: ref[t].add((f0,a,'jmp'))
          break
        elif k=='call':
          ref[t].add((f0,a,'call'))
          if rng(t): seed(t,'call')
        elif k in('ret','trap'): break
        elif k=='int3':
          if len(prev)>1 and prev[-2][2]=='seq' and b[a-s+1]!=0xcc: a+=1; continue      # a stop for the debugger in the middle of a function, not filler
          break
        elif k=='ijmp':
          m=b[a-s+1] if b[a-s]==0xff else 0
          if F and m==0x24 and (b[a-s+2]>>6)==2 and (b[a-s+2]&7)==5:       # jmp [reg*4+table]
            T=F[0][1]; 
            if rng(T)==n: jt.append((f0,a,T,prev[-14:])); 
            else: odd.append((f0,a,T))
          break
        a+=l
        if a in start and a!=f0: fall.append((f0,a)); break
        if one.__name__ and k=='call' and t in noret: break
  bad=[];refs=[];jm=[];jt=[];odd=[];fall=[];cls={}
  # seeds
  seed(X.entry,'entry')
  for l in (R/'work/xbox/calls.tsv').read_text().splitlines()[1:]:
    q=l.split('\t'); a=int(q[0],16); to=int(q[4],16)
    if a<LIB0 and rng(to): ref[to].add(('game',a,q[3])); seed(to,'game')
  for l in (R/'work/xbox/link/links.tsv').read_text().splitlines()[1:]:
    q=l.split('\t'); a=int(q[1],16); to=int(q[2],16)+0
    if rng(to) and q[4]!='call': ref[to].add(('game',a,'address')); 
    if rng(to) and to not in start and to in names and names[to][3]=='function': seed(to,'game')
  for a,(nm,lib,how,k) in names.items():
    if k=='function' and rng(a): seed(a,'name')
  tabs_done=set()
  def tableread():
    ch=False
    while jt:
      f0,a,T,prev=jt.pop(); n=rng(T); s,e=RANGE[n]; b=B[n]
      if (T) in tabs_done: continue
      tabs_done.add(T); ch=True
      # how many entries: from  cmp reg,N ; ja  just before, else as long as the cells point near
      lim=None; idx=None
      for (pa,pl,pk,pF) in prev[::-1]:
        o=pa-s
        if lim is None and b[o]==0x83 and (b[o+1]>>3&7)==7: lim=b[o+pl-1]+1
        if lim is None and b[o]==0x3d: lim=struct.unpack_from('<I',b,o+1)[0]+1
        if lim is None and b[o]==0x3c: lim=b[o+1]+1
        if lim is None and b[o]==0x83 and (b[o+1]>>3&7)==4: lim=b[o+pl-1]+1
        if idx is None and b[o]==0x0f and b[o+1]==0xb6 and pF and rng(pF[0][1])==n: idx=pF[0][1]
        if idx is None and b[o]==0x8a and pF and rng(pF[0][1])==n: idx=pF[0][1]
      if idx and lim:
        tables[idx]=(lim,'index',f0); cells=max(b[idx-s:idx-s+lim],default=0)+1
      else: cells=None
      k=0; L=[]
      while T-s+4*k+4<=len(b) and k<1024:
        v=struct.unpack_from('<I',b,T-s+4*k)[0]
        if rng(v)!=n or abs(v-a)>0x4000: break
        if cells is not None and k>=cells: break
        if cells is None and lim and k>=lim: break
        if (T+4*k) in code: break
        if lim is None and k and ((T+4*k) in tabs_done or T+4*k in start): break
        L.append(v); k+=1
      tables[T]=(4*k,'jump',f0)
      for v in L:
        if v not in code: flow(f0,v)
    return ch
  def pump():
    while work or jt or jm:
      while work:
        a=work.pop()
        flow(a)
      tableread(); 
      jm2[:]=jm2+jm; jm.clear()
  jm2=[]; weak=[False]; pump()
  # addresses in read code that name code: push offset f / mov [..],offset f / cells of data
  seen=set()
  def addresses():
    n0=len(start)
    for (f0,a,v,kk,p) in list(refs):
      if (a,v) in seen: continue
      seen.add((a,v))
      if rng(v) and v not in tables and kk=='imm' and v not in code and plausible(v) and boundary(v): seed(v,'address in code'); ref[v].add((f0,a,'address'))
      elif rng(v) and kk=='imm' and v in start: ref[v].add((f0,a,'address'))
      elif not (rng(v) and v in code): datarefs[f0].add(v)
    pump(); return len(start)!=n0
  def plausible(v):
    n=rng(v); s,e=RANGE[n]; b=B[n]; a=v; k=0; last=''
    # the byte before must be filler, or the end of something read
    while a<e and k<400:
      r=one(b,a-s,a)
      if r is None or r[4]=='rare': return False
      if r[1]=='int3': return k>1 and last=='call'
      if r[1]=='trap': return False
      last=r[1]
      k+=1
      if r[1] in('ret','jmp','ijmp'): return k>0
      if (a in code) : return True
      a+=r[0]
    return False
  # cells of data (4-byte lines) that hold an address inside the library's code
  cover=[]; D={}
  def datacells():
    n0=len(start)
    blocks=[(SEC['.rdata'][0],X.rd(SEC['.rdata'][0],SEC['.rdata'][1])),(SEC['.data'][0],X.rd(SEC['.data'][0],SEC['.data'][2]))]
    for n in RANGE:
      s,e=RANGE[n]; blocks.append((s,B[n]))
    for s,b in blocks:
      for o in range((-s)%4,len(b)-3,4):
        v=struct.unpack_from('<I',b,o)[0]
        if rng(v) is None: continue
        if rng(s+o) and incode(s+o): continue
        D[s+o]=v
    # exception tables of C functions: cells (level, filter, handler), level -1 or small
    for p,v in sorted(D.items()):
      pre=None
      if v in code or v in tables: continue
      if scope(p): inner.add(v); continue
      if v not in start and plausible(v) and boundary(v): seed(v,'address in data')
    pump()
    for v in sorted(inner):
      if v not in code and v not in start:
        i=bisect.bisect_right(SS(),v)-1; flow(SS()[i],v)
    pump(); return len(start)!=n0
  def SS(): return sorted(start)
  def incode(a):
    for q in range(a,a-12,-1):
      if q in code: return q+code[q]>a
    return any(t<=a<t+z[0] for t,z in tables.items())
  def scope(p):
    # filter at p: p-4 level, p+4 handler. handler at p: p-8 level, p-4 filter (0 or code)
    def u(a): 
      q=X.rd(a,4); return struct.unpack('<I',q)[0] if len(q)==4 else 0
    lev=lambda q:q==0xffffffff or q<16
    def rec(a): return lev(u(a)) and (u(a+4)==0 or rng(u(a+4)) ) and rng(u(a+8)) is not None
    if X.where(p)!='.rdata' and rng(p) is None: return False
    for a in(p-4,p-8):
      if rec(a):
        q=a
        for _ in range(8):       # the table's first record has level -1
          if u(q)==0xffffffff: return True
          q-=12
          if not rec(q): break
    return False
  def boundary(v):
    # what stands before v: filler, or the end of an instruction that ends a function, or a table
    n=rng(v); s=RANGE[n][0]; b=B[n]
    if v==s: return True
    pr=next((q for q in range(v-1,v-12,-1) if q in code and q+code[q]>=v),None)
    if pr is not None: return pr+code[pr]==v and one(b,pr-s,pr)[1] in('ret','jmp','ijmp','int3')
    if b[v-s-1] in(0xcc,0x90): return True
    if any(t+z[0]==v for t,z in tables.items()): return True
    return weak[0] and b[v-s] in(0x55,0x56,0x53,0x57,0x8b) and (v%16==0 or (not incode(v-1) and sum(w==v for w in D.values())>1))
  def tails():
    n0=len(start); L=SS()
    for f0,a,t in sorted(jm2,key=lambda q:q[2]):
      i=bisect.bisect_right(L,t)-1; g=L[i]
      if t in start or g==f0: continue
      h=L[bisect.bisect_right(L,a)-1]
      if g==h: continue
      n=rng(t); b=B[n]; p=t-RANGE[n][0]
      pr=next((q for q in range(t-1,t-12,-1) if q in code and q+code[q]==t),None)
      if pr is None or one(b,pr-RANGE[n][0],pr)[1] in('ret','jmp','ijmp','int3'): start[t].add('tail jump'); own_fix(t); L=SS()
    return len(start)!=n0
  def own_fix(t): pass
  def settle():
    while datacells() or addresses() or tails(): pass
  settle()
  # B: what is left
  def left(n):
    s,e=RANGE[n]; m=bytearray(e-s)
    for a,l in code.items():
      if s<=a<e: m[a-s:a-s+l]=b'\1'*l
    for a,(l,k,f) in tables.items():
      if s<=a<e: m[a-s:a-s+l]=b'\2'*l
    if n=='.text':
      for g,h in GAME4+NOTCODE: m[g-s:h-s]=b'\3'*(h-g)
    out=[]; o=0
    while o<len(m):
      if m[o]==0:
        p=o
        while p<len(m) and m[p]==0: p+=1
        out.append((s+o,s+p)); o=p
      else: o+=1
    return m,out
  NOPS=[b'\x8d\xa4\x24\x00\x00\x00\x00',b'\x8d\x9b\x00\x00\x00\x00',b'\x8d\x64\x24\x00',b'\x8d\x49\x00',b'\x8b\xff',b'\x90',b'\xcc',b'\x8d\x40\x00',b'\x05\x00\x00\x00\x00',b'\x8d\x6d\x00',b'\x8d\x5b\x00',b'\x8d\x7f\x00',b'\x8b\xc0',b'\x8d\x52\x00',b'\x8d\x76\x00']
  def trim(a,e,b,s):
    while a<e:
      for q in NOPS:
        if b[a-s:a-s+len(q)]==q and a+len(q)<=e: a+=len(q); break
      else: break
    return a
  dead={}
  def leftovers():
    for a in [q for q,v in dead.items() if not v]: del dead[a]
    for n in RANGE:
      s,e=RANGE[n]; b=B[n]
      for it in range(60):
        _,G=left(n); ch=False
        for g,h in G:
          a=trim(g,h,b,s)
          if a>=h or a in dead or (b[a-s]==0xeb and (a+2+(b[a+1-s]^128)-128) in code): continue     # a short jump behind a jump: filler of a loop's head
          # straight reading from a: must be good instructions, no rare or system ones first, end in ret/jmp inside the gap or run into read code
          q=a; k=0; ok=False; far=a; last=''
          while q<h:
            r=one(b,q-s,q)
            if r is not None and r[1]=='int3' and k and last=='call': ok=True; break
            if r is None or r[4]=='rare' or r[1] in('int3','trap'): break
            if q+r[0]>h: break
            k+=1
            if r[1]=='jcc' or r[1]=='jmp':
              if rng(r[2])!=n and r[1]=='jcc': break
              if r[1]=='jcc' or a<=r[2]<h: far=max(far,r[2])
            if r[1]=='call' and not (rng(r[2]) or r[2] in ref or 0x11000<=r[2]<LIB0 and False): break
            q+=r[0]; last=r[1]
            if r[1] in('ret','jmp','ijmp') and q>far: ok=True; break
          else: ok= q==h and k>=2 and (h in code)
          zeros=b[a-s:min(h,a+16)-s].count(0)
          if ok and not (k<3 and zeros>=3 and not (last=='jmp' and rng(r[2]))) and zeros<12:
            dead[a]=1; start[a].add('left over'); flow(a); pump(); 
            while addresses(): pass
            ch=True
          else: dead[a]=0
        if not ch: break
  leftovers(); weak[0]=True; settle(); leftovers(); settle()
  # a beginning first found by reading on, that an address in code or data names after all
  im=collections.defaultdict(list)
  for f0,a,v,kk,p in refs: im[v].append((f0,a,'address'))
  for a in start:
    if a in im and rng(a) and any(q[2]=='address' for q in im[a]):
      start[a].add('address in code')
      for q in im[a]: ref[a].add(q)
    if a in D.values(): start[a].add('address in data')
  # who owns an instruction: the nearest beginning in front of it
  L=SS()
  for a in own: own[a]=L[bisect.bisect_right(L,a)-1]
  # a jump to a place: a tail call if the place is a beginning
  S=sorted(start)
  for f0,a,t in jm2:
    if t in start and t!=f0: ref[t].add((own.get(a,f0),a,'jmp'))
  for p,v in D.items():
    if v in start: ref[v].add(('data',p,'cell'))
  return dict(start=start,code=code,own=own,tables=tables,ref=ref,datarefs=datarefs,names=names,cls=cls,inner=inner,bad=bad,odd=odd,fall=fall,refs=refs,left={n:left(n) for n in RANGE},D=D,trim=trim)
# labels inside the runtime's assembly routines, reached through packed tables of the runtime: pieces of a function, not functions. The addresses were picked by hand
def piece(a,why): return why=={'left over'} and (a in(0x177ffa,0x1785db,0x1799b8,0x179b82,0x179b89,0x179b9a,0x179ba1,0x17b947) or 0x17b139<=a<0x17b500 and a not in(0x17b13c,0x17b301) or 0x17c9a4<a<0x17caa0 and a!=0x17c9bd)
def lib(a):
  n=rng(a)
  if n=='.text': return 'XAPILIB' if a<0x17827f else 'LIBCMT'      # the border: docs/xbox/library-code.md
  return {'D3D':'D3D8','D3DX':'D3DX8','XGRPH':'XGRAPHC'}.get(n,n)
if __name__=='__main__':
  Z=scan(); start=Z['start']; F=sorted(a for a in start if not piece(a,start[a])); size=collections.Counter()
  for a,l in Z['code'].items(): size[F[bisect.bisect_right(F,a)-1]]+=l
  for t,(l,k,f) in Z['tables'].items(): size[F[bisect.bisect_right(F,t)-1]]+=l
  print('beginnings',len(start),'of them pieces of assembly routines',len(start)-len(F),'read instructions',len(Z['code']),'bad reads',len(Z['bad']),'odd tables',len(Z['odd']))
  for n in RANGE:
    m,G=Z['left'][n]; print(n,sum(rng(a)==n for a in F),'functions, bytes of code',m.count(1),'jump tables',m.count(2),'rest',m.count(0),'of',len(m))
  L=[(f'{a:#x}',str(size[a]),lib(a)) for a in F]; O=R/'work/xbox/library-scan/functions.tsv'; O.parent.mkdir(parents=True,exist_ok=True)
  O.write_text('address\tbytes\tlibrary\twhat leads to it\n'+''.join('\t'.join(q)+'\t'+', '.join(sorted(start[a]))+'\n' for a,q in zip(F,L)))
  print(len(L),'functions,',f'{sum(size.values()):,}','bytes: work/xbox/library-scan/functions.tsv'); there=R/'libs/xbox/functions.tsv'
  if there.exists():
    old=[tuple(l.split('\t')) for l in there.read_text().splitlines() if l and l[0]!='#']; d=sorted(set(old)^set(L))
    print('the same list as libs/xbox/functions.tsv' if old==L else f'not the list of libs/xbox/functions.tsv: {len(d)} lines differ, the first {d[:6]}'); sys.exit(old!=L)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
