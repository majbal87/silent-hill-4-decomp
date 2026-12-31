"""variants_cpp.py template.c|cpp func [size] [limit]: like tools/variants.py, for C++ too; ranks by differing instructions (diff of the disassembly)"""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys,re,itertools,subprocess,pathlib,struct,random,difflib,os,shutil
R=pathlib.Path(__file__).resolve().parent.parent; os.nice(10)
sys.path.append(str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('toolchain','work/sh4.exe')
T=pathlib.Path(sys.argv[1]).resolve(); src=T.read_text(); fn=sys.argv[2]; size=int(sys.argv[3],0) if len(sys.argv)>3 else 0; lim=int(sys.argv[4]) if len(sys.argv)>4 else 200
W=R/'work/try'/f'vt-{os.getpid()}'; W.mkdir(parents=True)
A=int(re.search(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?(?<![\w:])'+re.escape(fn)+r'\s*\(',src)[1],16)
if not size:
  import csv
  sys.path.insert(0,str(R/'tools')); from setup import sizes; size=sizes()[A]
parts=re.split(r'\{\{(.*?)\}\}(?!\})',src,flags=re.S); groups={}; slots=[]
for i in range(1,len(parts),2):
  p=parts[i]; m=re.match(r'(\d+):',p); k=('g',m[1]) if m else ('a',i); alts=(p[m.end():] if m else p).split('|||')
  slots.append((i,k,alts)); groups[k]=len(alts)
ks=list(groups); combos=list(itertools.product(*[range(groups[k]) for k in ks]))
if len(combos)>lim: random.seed(1); combos=random.sample(combos,lim)
m=re.search(r'^// FLAGS (.*)',src,re.M); ex=m[1].split() if m else []
fl=[]
for n,c in enumerate(combos):
  d=dict(zip(ks,c)); q=list(parts)
  for i,k,alts in slots: q[i]=alts[d[k]]
  f=W/f'v{n}{T.suffix}'; f.write_text(''.join(q)); fl.append(f)
errs=[]
for i in range(0,len(fl),40):
  r=subprocess.run(['toolchain/wibo/wibo','toolchain/msvc7.0/Bin/CL.EXE','/nologo','/c','/O2','/GS',*ex,'/Iinclude','/Itoolchain/msvc7.0/Include',f'/Fo{W.relative_to(R)}/',*[str(f.relative_to(R)) for f in fl[i:i+40]]],cwd=R,capture_output=True,text=True,errors='replace')
  errs+=re.findall(r'.*error.*',r.stdout)
if errs: print(len(errs),'errors',errs[:3])
OD=['xcrun','llvm-objdump','-d','--no-show-raw-insn','--x86-asm-syntax=intel']
def plain(n):
  if n.startswith('?'):
    sp={'?0':'{c}','?1':'~{c}'}
    if n[1:3] in sp: q=n[3:].split('@@')[0].split('@'); return '::'.join(q[::-1])+'::'+sp[n[1:3]].format(c=q[0])
    q=n[1:].split('@@')[0]; return n if '?' in q or '$' in q else '::'.join(q.split('@')[::-1])
  if n.startswith('@'): return n[1:].split('@')[0]
  return n.split('@')[0].lstrip('_')
def clean(s):
  s=re.sub(r'\s+',' ',re.sub(r'<.*?>','',s)).strip().replace('dword ptr ','').replace(' ptr ',' ')
  j=re.match(r'(j\w+|call|loop) (0x[0-9a-f]+)$',s)
  return j[1] if j else s
def ours(o):
  t=subprocess.run(OD+['-r',str(o)],capture_output=True,text=True).stdout; on=False; out=[]
  for l in t.split('\n'):
    m=re.match(r'^([0-9a-f]+) <(.*)>:$',l)
    if m:
      if m[2].startswith('$L') and on: continue
      on=plain(m[2])==fn; continue
    if not on or not l.strip(): continue
    if 'IMAGE_REL' in l:
      if out: out[-1]=re.sub(r'\[0x[0-9a-f]+\]|\b0x[0-9a-f]+(?!.*0x)|\b0$',lambda m:'[G]' if m[0][0]=='[' else 'G',out[-1],count=1)
      continue
    m=re.match(r'\s*([0-9a-f]+):\s*(.*)',l)
    if m: out.append(clean(m[2]))
  while out and out[-1] in('nop','int3'): out.pop()
  return out
def game():
  g=subprocess.run(OD+[f'--start-address={A}',f'--stop-address={A+size}',str(R/'work/sh4.exe')],capture_output=True,text=True).stdout.split('\n')[6:]; out=[]
  for l in g:
    m=re.match(r'\s*([0-9a-f]+):\s*(.*)',l)
    if m:
      s=clean(m[2]); s=re.sub(r'\[0x([0-9a-f]{6,7})\]',lambda m:'[G]' if 0x401000<=int(m[1],16)<0x1400000 else m[0],s); s=re.sub(r'0x([0-9a-f]{6,7})\b',lambda m:'G' if 0x401000<=int(m[1],16)<0x1400000 else m[0],s); out.append(s)
  while out and out[-1] in('nop','int3'): out.pop()
  return out
G=game(); res=[]; seen={}
for n,f in enumerate(fl):
  o=f.with_suffix('.obj')
  if not o.exists(): continue
  a=ours(o); k=tuple(a)
  if k not in seen: seen[k]=sum(max(i2-i1,j2-j1) for t,i1,i2,j1,j2 in difflib.SequenceMatcher(None,a,G,autojunk=False).get_opcodes() if t!='equal')
  res.append((seen[k],n))
res.sort(); print(len(combos),'variants,',len(seen),'different;  best (differing instructions):')
for d,n in res[:8]: print(f'  {d:4}  choice {",".join(map(str,combos[n]))}')
shutil.rmtree(W)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
