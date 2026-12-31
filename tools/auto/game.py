"""Reads the game's program and the compiler's object files, and holds the check used by automatch.py and autoverify.py.
same(): every byte equal, except the 4-byte addresses the linker fills in ('links'). ends(): the game's function stops where ours stops.
links(): every link goes where the game's goes: functions and variables by the address in their name, switch tables by position,
constants the compiler made (numbers, text) by comparing their content. Anything it cannot decide is '?', never 'right'."""
import re,struct,csv,pathlib,collections,functools
R=pathlib.Path(__file__).resolve().parents[2]
import sys; sys.path.append(str(R/'tools')); from setup import need; need('toolchain','work/sh4.exe','work/pc/functions.tsv')
exe=(R/'work/sh4.exe').read_bytes(); u=lambda b,f,o:struct.unpack_from('<'+f,b,o)
pe=u(exe,'I',60)[0]; so=pe+24+u(exe,'H',pe+20)[0]
SEC=[(0x400000+u(exe,'I',so+40*i+12)[0],*u(exe,'II',so+40*i+16),u(exe,'I',so+40*i+8)[0]) for i in range(u(exe,'H',pe+6)[0])]
def rd(a,n):
  for va,rs,ro,vs in SEC:
    if va<=a<va+max(rs,vs):
      b=exe[ro+a-va:ro+min(a-va+n,rs)] if a<va+rs else b''
      return b+b'\0'*(min(n,va+max(rs,vs)-a)-len(b))
  return b''
def tsv(p): return list(csv.DictReader(open(p,encoding='latin1'),delimiter='\t',quoting=3))
ROWS=tsv(R/'work/pc/functions.tsv'); STARTS=sorted(int(r['address'],16) for r in ROWS)
LIB=collections.defaultdict(set); LIB['ftol2'].add(0x575e30); LIB['CIpow'].add(0x5766b0); LIB['security_cookie'].add(0x6a2fb8)   # the compiler's own helpers, recognised by their code
for r in ROWS:
  if not re.match(r'FUN_[0-9a-f]{8}$',r['name']): LIB[r['name'].lstrip('_')].add(int(r['address'],16))
# imports
IAT={}
o=u(exe,'I',pe+24+96+8)[0]+0x400000
def cstr(a):
  s=b''
  while (c:=rd(a+len(s),1)) not in(b'\0',b''): s+=c
  return s.decode('latin1')
while True:
  ilt,_,_,nm,iat=struct.unpack('<5I',rd(o,20))
  if not nm: break
  k=0
  while (_v:=u(rd(0x400000+(ilt or iat)+4*k,4),'I',0)[0]):
    if not _v>>31: IAT[cstr(0x400000+_v+2)]=0x400000+iat+4*k
    k+=1
  o+=20
class Obj:
  def __init__(s,b):
    s.b=b; n=u(b,'H',2)[0]; sp,ns=u(b,'II',8); st=sp+18*ns; s.S=[u(b,'8s6I2HI',20+40*i) for i in range(n)]; s.Y=[]; i=0
    while i<ns:
      e=b[sp+18*i:sp+18*i+18]; nm=e[:8].rstrip(b'\0') if e[:4]!=b'\0'*4 else b[st+u(e,'I',4)[0]:].split(b'\0',1)[0]
      v,sec,t,cl,ax=u(e,'IhHBB',8); s.Y+=[(nm.decode('latin1'),v,sec,t,cl)]+[None]*ax; i+=1+ax
  def rels(s,sec):
    q=s.S[sec-1]; return [u(s.b,'IIH',q[5]+10*j) for j in range(q[7])]
  def raw(s,sec):
    q=s.S[sec-1]; return s.b[q[4]:q[4]+q[3]] if q[4] else b'\0'*q[3]
  def funcs(s): return {plain(y[0]):y for y in s.Y if y and y[2]>0 and y[3]==0x20}
def plain(n):
  m=re.match(r'\?(\w+)@',n) or re.match(r'@(.*)@\d+$',n) or re.match(r'_(.*)@\d+$',n) or re.match(r'_(.*)$',n); return m[1] if m else n
def address(n):
  "every address an outside name can stand for; empty = not known"
  if n.startswith('__imp_'): k=plain(n[6:]); return {IAT[k]} if k in IAT else set()
  p=plain(n)
  if p.startswith('thunk_'): return LIB.get(p,set())
  m=re.search(r'_([0-9a-f]{8})(?:_[a-z]\w*)?$',p)
  return {int(m[1],16)} if m else LIB.get(p.lstrip('_'),set())
def same(ob,y,a,code=None,depth=0):
  "compare the obj's function y with the game at a. returns (bytes ok?, length, link verdict, note)"
  sec=y[2]; raw=ob.raw(sec); end=min([z[1] for z in ob.Y if z and z[2]==sec and z[3]==0x20 and z[1]>y[1]]+[len(raw)])
  c=raw[y[1]:end]; rel=[(o-y[1],ob.Y[k],t) for o,k,t in ob.rels(sec) if y[1]<=o<end]
  m=len(c); last=max([r[0]+4 for r in rel]+[0])
  while m>last and c[m-1] in(0x90,0xcc): m-=1
  c=c[:m]; g=rd(a,m)
  if len(g)<m: return False,m,'','past the end'
  x=bytearray(c); h=bytearray(g)
  for r in rel: x[r[0]:r[0]+4]=h[r[0]:r[0]+4]=b'\0\0\0\0'
  return x==h,m,c,g,rel
def dist(ob,y,a):
  r=same(ob,y,a)
  if len(r)<5: return 9999,r[1]
  _,m,c,g,rel=r; k={i for q in rel for i in range(q[0],q[0]+4)}
  return sum(c[i]!=g[i] and i not in k for i in range(m)),m
import bisect
def called():
  "every address that some call or jump in the program goes to"
  t=rd(0x401000,0x1b5294); r=set()
  for m in re.finditer(b'[\xe8\xe9]',t):
    i=m.start()
    if i+5<=len(t): r.add((0x401000+i+5+u(t,'i',i+1)[0])&0xffffffff)
  return r
CALLED=None
def ends(a,m):
  """the game's function ends at a+m: only padding up to the next 16-byte line, and no other function starts inside.
  Without this 0x524fd0 passed: 'return 6', but written by hand over the start of a longer function, whose rest still follows."""
  i=bisect.bisect_right(STARTS,a)
  global CALLED
  CALLED=CALLED or called()
  while i<len(STARTS) and STARTS[i]<a+m:   # a start inside: real only if something calls it (Ghidra also lists starts guessed from numbers in data)
    if STARTS[i] in CALLED: return False
    i+=1
  e=a+m; pad=rd(e,-e%16); nxt=STARTS[i] if i<len(STARTS) else 1<<32
  return e==nxt or all(b in(0x90,0xcc) for b in pad)
def links(ob,y,a,c,g,rel):
  "'' = every link right; else what is wrong; '?' first = cannot be checked"
  unk=''
  for off,t,k in rel:
    if k not in(6,0x14): return f'reloc type {k}'
    add=u(c,'i',off)[0]; v=u(g,'I',off)[0]; game=(a+off+4+v if k==0x14 else v)&0xffffffff
    nm,val,sec,ty,cl=t
    if sec==y[2] and cl in(3,6,2):   # inside our own code: jump tables, case labels
      if game!=(a+val-y[1]+add)&0xffffffff: return f'{nm} inside the function goes to {game:#x}'
      continue
    if sec>0 and ty!=0x20:           # data the compiler made: compare its content
      w=data(ob,sec,val,game-add)
      if w=='?': unk=unk or f'?{nm}'
      elif w: return f'{nm}: {w}'
      continue
    if sec==-1: return f'absolute symbol {nm}'
    A=address(nm)
    if not A: unk=unk or f'?{nm}'; continue
    if (game-add)&0xffffffff not in A: return f'{nm}{add:+#x} but game has {game:#x}'
    if len(A)>1: unk=unk or f'?ambiguous {nm}'
  return unk
def data(ob,sec,val,ga):
  raw=ob.raw(sec); nx=min([z[1] for z in ob.Y if z and z[2]==sec and z[1]>val and z[4] in(2,3)]+[len(raw)])
  if [r for r in ob.rels(sec) if val<=r[0]<nx]: return '?'
  d=raw[val:nx]
  if not d: return '?'
  z=d.rstrip(b'\0'); d=z+b'\0'*min(1,len(d)-len(z)) if any(32<=b<127 for b in z) and len(d) not in(4,8) else d
  return '' if rd(ga&0xffffffff,len(d))==d else f'content differs at {ga:#x}'
def dis_many(codes):
  "disassemble many byte strings with one objdump run: list of lists of (offset, text)"
  import subprocess,tempfile,os
  blob=bytearray(); st=[]
  for c in codes: st.append(len(blob)); blob+=c+b'\x90'*(16+(-len(c)%16))
  h=struct.pack('<HHIIIHH',0x14c,1,0,60+len(blob),1,0,0)+struct.pack('<8s6I2HI',b'.text',0,0,len(blob),60,0,0,0,0,0x60000020)
  f=tempfile.mktemp(suffix='.obj'); open(f,'wb').write(h+bytes(blob)+struct.pack('<8sIhHBB',b'f',0,1,0x20,2,0)+struct.pack('<I',4))
  t=subprocess.run(['objdump','-d','--x86-asm-syntax=intel',f],capture_output=True,text=True).stdout; os.unlink(f)
  out=[[] for _ in codes]; k=0
  for m in re.finditer(r'^\s*([0-9a-f]+): ((?:[0-9a-f]{2} )+)[ \t]*(.*)$',t,re.M):
    a=int(m[1],16)
    while k+1<len(st) and a>=st[k+1]: k+=1
    if m[3] and a-st[k]<len(codes[k]): out[k].append((a-st[k],re.sub(r'\s+',' ',re.sub(r' <f[^>]*>','',m[3]))))
  return out
SIZE={r['address']:int(r['size']) for r in ROWS}
GAME=[r['address'] for r in ROWS if r['source']!='ANALYSIS' and r['thunk']!='true' and int(r['address'],16)<0x575000]
def judge(ob,ad,name=None):
  "(verdict, bytes that differ, length, note)"
  if isinstance(ob,str): return 'does not compile',9999,0,ob
  y=ob.funcs().get(name or 'FUN_'+ad)
  if not y: return 'missing',9999,0,''
  a=int(ad,16); q=same(ob,y,a); d,m=dist(ob,y,a)
  if not q[0]: return 'different',d,m,''
  if m<SIZE[ad] or not ends(a,m): return 'different',d,m,'the game function is longer'
  l=links(ob,y,a,*q[2:])
  return ('proven' if not l else 'not checkable' if l[0]=='?' else 'wrong link'),0,m,l
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
