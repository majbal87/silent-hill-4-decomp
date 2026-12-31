"""Side by side: our build of a source file against the game, instruction by instruction.
Usage: python3 -I tools/cmpfn.py file.c [function ...]   (without functions: a one-line verdict for each)
       -b one-line verdicts only; -a shows all lines, not only the differing ones with context; -d only the differing lines; -s sort by likeness
The proof stays tools/match.py; this only shows where to look."""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('toolchain','work/sh4.exe')
import sys,re,subprocess,pathlib,difflib,csv,functools
R=pathlib.Path(__file__).resolve().parents[1]
dis=lambda *x:subprocess.run(['xcrun','llvm-objdump','-d','--x86-asm-syntax=intel',*x],cwd=R,capture_output=True,text=True).stdout
def build(src):
  o=R/'build/cmp'/src.relative_to(R).with_suffix('.obj'); o.parent.mkdir(parents=True,exist_ok=True); o.unlink(missing_ok=True)
  CL=next(p for p in (R/'toolchain/msvc7.0/Bin').iterdir() if p.name.lower()=='cl.exe')
  p=subprocess.run([R/'toolchain/wibo/wibo',CL,'/nologo','/c','/O2','/GS','/Iinclude','/I'+str((CL.parent.parent/'Include').relative_to(R)),f'/Fo{o.relative_to(R)}',str(src.relative_to(R))],cwd=R,capture_output=True,text=True,errors='replace')
  if not o.exists() or 'warning' in p.stdout: print(p.stdout+p.stderr)
  if not o.exists(): sys.exit(1)
  return o
def norm(t,base):
  t=re.sub(r'\s*<.*?>','',t); m=re.match(r'(j\w+|call)\s+0x([0-9a-f]+)',t)
  if m and m[1]=='jmp' and not 0<=int(m[2],16)-base<0x3000: return 'jmp X'
  if m and m[1]!='call': return f'{m[1]} +{int(m[2],16)-base:x}'
  if m: return 'call X'
  t=re.sub(r'0x[4-9a-f][0-9a-f]{5}\b|0x1[0-9a-f]{6}\b','ADDR',t); return re.sub(r'\[0x[0-9a-f]+\]|\bADDR\b(?!\])',lambda m:'[ADDR]' if m[0][0]=='[' else 'ADDR',t)
def rn(x,b):
  t=norm(x[2],b)
  if x[3]:
    if t.startswith('call'): return 'call dword ptr [ADDR]' if '[' in t else 'call X'
    if t.startswith('jmp') and '[' not in t: return 'jmp X'
    if t.startswith('jmp dword'): return re.sub(r'\]',' + ADDR]',t)
    if re.search(r'\[(0x[0-9a-f]+|ADDR)\]',t): return re.sub(r'\[(0x[0-9a-f]+|ADDR)\]','[ADDR]',t)
    if re.search(r'\[(e|[48]\*)',t): return re.sub(r'\[(.*?)( [+-] 0x[0-9a-f]+)?\]',r'[\1 + ADDR]',t,count=1)
    if '[' not in t: return re.sub(r'0x[0-9a-f]+$','ADDR',t)
    t=re.sub(r'(?<!\w)0x0\b(?!.*0x0\b)|\[0x[0-9a-f]+\]',lambda m:'[ADDR]' if m[0][0]=='[' else 'ADDR',t,count=1)
  return t
def ours(o):
  F={}; cur=None
  for l in dis('-r',str(o)).split('\n'):
    m=re.match(r'[0-9a-f]+ <(.*)>:',l)
    if m: cur=F.setdefault(m[1].split('@')[0].lstrip('_'),[]) if not m[1].startswith('$L') else cur; continue
    m=re.match(r'\s+([0-9a-f]+): ((?:[0-9a-f]{2} )+)\s*(.*)',l)
    if m and cur is not None: cur.append([int(m[1],16),m[2].split(),m[3].replace('\t',' '),'']); continue
    m=re.match(r'\s+([0-9a-f]+):\s+IMAGE_REL\S*\s+(\S+)',l)
    if m and cur: cur[-1][3]=m[2]
  return F
from setup import sizes; SZ=sizes()
@functools.lru_cache(None)
def game(s,least=0):
  gs=SZ.get(s,16); gs=max(gs,least) if least-gs<=16 else gs; G=[]
  for l in dis(f'--start-address={s}',f'--stop-address={s+max(gs,1)}','work/sh4.exe').split('\n'):
    m=re.match(r'\s+([0-9a-f]+): ((?:[0-9a-f]{2} )+)\s*(.*)',l)
    if m: G.append([int(m[1],16),m[2].split(),m[3].replace('\t',' '),''])
  return gs,G,[norm(x[2],s) for x in G]
def compare(O,s):
  b=O[0][0]
  while O and O[-1][2] in('nop','int3'): O.pop()
  size=O[-1][0]+len(O[-1][1])-b; gs,G,B=game(s,size if O[-1][2].startswith('ret') else 0)
  A=[rn(x,b) for x in O]
  if size>gs and A[:len(B)]==B and any(x[3].startswith('$L') and 'jmp' in x[2] for x in O): A=B; size=gs   # a switch table follows
  return A,B,G,size,gs,difflib.SequenceMatcher(None,A,B,autojunk=False)
def show(O,A,B,G,s,sm,ALL,D):
  b=O[0][0]
  for t,i,j,k,l in sm.get_opcodes():
    if t=='equal':
      if D: continue
      r=list(range(i,j))
      if not ALL and len(r)>6: r=r[:3]+[None]+r[-3:]
      for q in r:
        if q is None: print('   ...'); continue
        print(f'   {O[q][0]-b:4x}  {A[q]:42} | {G[k+q-i][0]-s:4x} {B[k+q-i]} {O[q][3]}')
    else:
      for q in range(max(j-i,l-k)):
        x=f'{O[i+q][0]-b:4x}  {A[i+q]:42}' if i+q<j else ' '*48
        y=f'{G[k+q][0]-s:4x} {B[k+q]}' if k+q<l else ''
        print(' * '+x+' | '+y)
def main():
  a=sys.argv[1:]; fl={x for x in a if x[0]=='-'}; a=[x for x in a if x[0]!='-']
  src=pathlib.Path(a[0]).resolve(); want=a[1:]; F=ours(build(src)); out=[]
  for ad,n in re.findall(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?(\w+)\s*\(',src.read_text()):
    if want and n not in want: continue
    if n not in F: print('MISSING',n); continue
    s=int(ad,16); A,B,G,size,gs,sm=compare(F[n],s)
    v=f'same      {ad} {n} {size}' if A==B else f'DIFFERENT {ad} {n} ours {size} game {gs}, {sum(1 for t in sm.get_opcodes() if t[0]!="equal")} places, {sm.ratio():.3f}'
    if '-s' in fl: out.append((sm.ratio(),v)); continue
    print(v)
    if want and '-b' not in fl and (A!=B or '-a' in fl): show(F[n],A,B,G,s,sm,'-a' in fl,'-d' in fl)
  for r,v in sorted(out,reverse=True)[:25]: print(v)
if __name__=='__main__': main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
