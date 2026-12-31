"""variants.py template.c func  : template holds {{a|||b|||c}} alternatives; all combinations are compiled, ranked by difference with the game.
{{1:a|||b}} groups with same leading number: switch together. Permute lines: {{perm;;l1;;l2;;l3}}"""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys,re,itertools,subprocess,pathlib,struct,random,difflib
R=pathlib.Path(str(__import__('pathlib').Path(__file__).resolve().parent.parent)+'/'); W=R/('work/try/vt-'+str(__import__('os').getpid())); __import__('atexit').register(lambda: __import__('shutil').rmtree(W,ignore_errors=True)); W.mkdir(parents=True,exist_ok=True)
sys.path.append(str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('toolchain','work/sh4.exe')
for f in W.glob('*'): f.unlink()
exe=(R/'work/sh4.exe').read_bytes()
SEC=[(0x401000,0x1b5294,0x200),(0x5b7000,0x1d302,0x1b5600),(0x5d5000,0xd2d76,0x1d2a00)]
def rd(a,n):
  for va,rs,ro in SEC:
    if va<=a<va+rs: return exe[ro+a-va:ro+a-va+n]
u=lambda b,f,o:struct.unpack_from('<'+f,b,o)
def func(o,name):
  b=o.read_bytes(); n=u(b,'H',2)[0]; sp,ns=u(b,'II',8); st=sp+18*ns; i=0; L=[]
  while i<ns:
    e=b[sp+18*i:sp+18*i+18]; nm=(e[:8].rstrip(b'\0') if e[:4]!=b'\0'*4 else b[st+u(e,'I',4)[0]:].split(b'\0',1)[0]).decode('latin1'); v,s,t,cl,ax=u(e,'IhHBB',8)
    if t==0x20 and s>0: L.append((s,v,nm.split('@')[0].lstrip('_')))
    i+=1+ax
  for s,v,nm in L:
    if nm==name:
      z=u(b,'8s6I2HI',20+40*(s-1)); end=min([x[1] for x in L if x[0]==s and x[1]>v]+[z[3]]); c=b[z[4]+v:z[4]+end]; rel=[a-v for a in (u(b,'IIH',z[5]+10*j)[0] for j in range(z[7])) if v<=a<end]
      last=max([r+4 for r in rel]+[0]); m=len(c)
      while m>last and c[m-1] in(0x90,0xcc): m-=1
      return c[:m],rel
  return None
src=pathlib.Path(sys.argv[1]).read_text(); fn=sys.argv[2]; lim=int(sys.argv[3]) if len(sys.argv)>3 else 400
A=int(re.search(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?\b'+fn+r'\s*\(',src)[1],16)
parts=re.split(r'\{\{(.*?)\}\}(?!\})',src,flags=re.S); groups={}; slots=[]
for i in range(1,len(parts),2):
  p=parts[i]
  if p.startswith('perm@@'): alts=['\n'.join(x) for x in itertools.permutations(p.split('@@')[1:])]; k=('a',i)
  else:
    m=re.match(r'(\d+):',p); k=('g',m[1]) if m else ('a',i); alts=(p[m.end():] if m else p).split('|||')
  slots.append((i,k,alts)); groups[k]=len(alts)
ks=list(groups); combos=list(itertools.product(*[range(groups[k]) for k in ks]))
if len(combos)>lim: random.seed(1); combos=random.sample(combos,lim)
fl=[]
for n,c in enumerate(combos):
  d=dict(zip(ks,c)); q=list(parts)
  for i,k,alts in slots: q[i]=alts[d[k]]
  f=W/f'v{n}.c'; f.write_text(''.join(q)); fl.append(f)
CL='toolchain/msvc7.0/Bin/'+next(p.name for p in (R/'toolchain/msvc7.0/Bin').iterdir() if p.name.lower()=='cl.exe')
for i in range(0,len(fl),40):
  r=subprocess.run(['toolchain/wibo/wibo',CL,'/nologo','/c','/O2','/GS','/Iinclude','/Itoolchain/msvc7.0/Include','/Fowork/try/vt-'+str(__import__('os').getpid())+'/',*[str(f.relative_to(R)) for f in fl[i:i+40]]],cwd=R,capture_output=True,text=True,errors='replace')
  if 'error' in r.stdout: print(re.findall(r'.*error.*',r.stdout)[:2])
import re as _r
res=[]
def ins(c): # crude tokens: none; use bytes
  return c
for n,f in enumerate(fl):
  o=f.with_suffix('.obj')
  if not o.exists(): continue
  x=func(o,fn)
  if not x: continue
  c,rel=x; g=bytearray(rd(A,len(c)+16)); c=bytearray(c)
  tail=g[len(c)]; short=tail not in(0x90,0xcc) and (A+len(c))%16!=0
  for r in rel:
    c[r:r+4]=b'\0'*4
  gg=bytearray(g[:len(c)])
  for r in rel:
    if r+4<=len(gg): gg[r:r+4]=b'\0'*4
  d=sum(a!=b for a,b in zip(c,gg)); s=difflib.SequenceMatcher(None,c,g[:len(c)+(8 if short else 0)],autojunk=False).ratio()
  res.append((d+(short),-s,n,len(c)))
res.sort(); print(len(combos),'variants;  best:')
for d,s,n,l in res[:6]: print(f'v{n} differ={d} sim={-s:.3f} len={l} combo={dict(zip([str(k[1]) for k in ks],combos[n]))}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
