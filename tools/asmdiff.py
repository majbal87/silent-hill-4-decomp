"""Show WHERE a function differs from the game's, as instructions side by side (match.py only says how many bytes).
Usage: python3 -I tools/asmdiff.py <file.c> <function> [game address] [-a] [--flags "/O2"]
       python3 -I tools/asmdiff.py <file.c> ALL          one line for each function that has a // PC line (links not checked)
  file.c     any C file (a finished one in src/ or a trial in work/try/); built exactly as tools/match.py builds it
  function   the function's name in that file; its game address comes from the '// PC 0x...' line above it, or from the third argument
  -a         print every line, not only the neighbourhood of the differences
Links (addresses the linker fills in) are filled with the game's own bytes at the same offset, so a link never shows as a difference
here; tools/match.py is what checks them. Jump targets are shown as distances, so that one extra instruction does not mark every
later jump. Not part of the proof."""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('toolchain','work/sh4.exe')
import sys,re,struct,subprocess,pathlib,difflib,tempfile
R=pathlib.Path(__file__).resolve().parent.parent
args=[a for a in sys.argv[1:] if not a.startswith('-')]; ALL='-a' in sys.argv
flags='/O2 /GS'
if '--flags' in sys.argv: flags=sys.argv[sys.argv.index('--flags')+1]; args.remove(flags)
src=pathlib.Path(args[0]).resolve(); fn=args[1]
CL=next(p for p in (R/'toolchain/msvc7.0/Bin').iterdir() if p.name.lower()=='cl.exe'); W=R/'toolchain/wibo/wibo'
exe=(R/'work/sh4.exe').read_bytes(); u=lambda b,f,o:struct.unpack_from('<'+f,b,o)
pe=u(exe,'I',60)[0]; so=pe+24+u(exe,'H',pe+20)[0]
SEC=[(0x400000+u(exe,'I',so+40*i+12)[0],*u(exe,'II',so+40*i+16)) for i in range(u(exe,'H',pe+6)[0])]
def rd(a,n):
  for va,rs,ro in SEC:
    if va<=a<va+rs: return exe[ro+a-va:ro+a-va+n]
  return b''
out=R/'build/asmdiff'; out.mkdir(parents=True,exist_ok=True); o=out/(src.stem+'.obj'); o.unlink(missing_ok=True)
p=subprocess.run([W,CL,'/nologo','/c',*flags.split(),'/Iinclude','/Itoolchain/msvc7.0/Include',f'/Fo{o.relative_to(R)}',str(src.relative_to(R))],cwd=R,capture_output=True,text=True,errors='replace')
log=(p.stdout+p.stderr).strip()
if not o.exists(): sys.exit('BUILD FAILED\n'+log)
if log.count('\n'): print(log)
def funcs(o):
  b=o.read_bytes(); n=u(b,'H',2)[0]; sp,ns=u(b,'II',8); st=sp+18*ns; S=[u(b,'8s6I2HI',20+40*i) for i in range(n)]; Y=[]; i=0
  while i<ns:
    e=b[sp+18*i:sp+18*i+18]; nm=e[:8].rstrip(b'\0') if e[:4]!=b'\0'*4 else b[st+u(e,'I',4)[0]:].split(b'\0',1)[0]
    v,s,t,cl,ax=u(e,'IhHBB',8); Y+=[(nm.decode('latin1'),v,s,t)]+[None]*ax; i+=1+ax
  res={}
  for y in Y:
    if y and y[2]>0 and y[3]==0x20:
      s=S[y[2]-1]; end=min([z[1] for z in Y if z and z[2]==y[2] and z[3]==0x20 and z[1]>y[1]]+[s[3]]); code=b[s[4]+y[1]:s[4]+end]
      rel=[(a-y[1],Y[k][0],t) for a,k,t in (u(b,'IIH',s[5]+10*j) for j in range(s[7])) if y[1]<=a<end]
      last=max([r[0]+4 for r in rel]+[0]); m=len(code)
      while m>last and code[m-1] in(0x90,0xcc): m-=1
      res[y[0].split('@')[0].lstrip('_')]=(code[:m],rel)
  return res
F=funcs(o)
if fn=='ALL':   # one line for every function of the file that has a // PC line
  for a,n in re.findall(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?(\w+)\s*\(',src.read_text()):
    if n not in F: print(f'MISSING   {a} {n}'); continue
    c,rel=F[n]; g=rd(int(a,16),len(c)); mask={i for r in rel for i in range(r[0],r[0]+4)}
    d=[i for i in range(len(c)) if i not in mask and (i>=len(g) or c[i]!=g[i])]
    print(('same     ' if not d else 'DIFFERENT'),a,n,len(c),'bytes',f'first difference at {d[0]:#x}, {len(d)} bytes' if d else '')
  sys.exit()
if fn not in F: sys.exit(f'{fn} is not in the object file; it has: '+' '.join(F))
code,rel=F[fn]
if len(args)>2: addr=int(args[2],16)
else:
  m=re.search(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?\b'+re.escape(fn)+r'\s*\(',src.read_text())
  if not m: sys.exit('no // PC line above the function and no address given')
  addr=int(m[1],16)
# the game's function: up to the next run of padding that ends on a 16-byte boundary, or the same length as ours if longer
n=len(code); g=rd(addr,max(n,16)+4096); end=None
fsz={}
try:
  import csv
  from setup import sizes; fsz=sizes()
except Exception: pass
glen=fsz.get(addr,n)
while glen<len(g) and not (g[glen] in (0x90,0xcc) and all(x in (0x90,0xcc) for x in g[glen:glen+(-(addr+glen))%16])): glen+=1   # Ghidra's size can stop short
game=g[:glen]
ours=bytearray(code)
for off,t,k in rel:
  if off+4<=len(game): ours[off:off+4]=game[off:off+4]
def dis(b):
  hdr=struct.pack('<HHIIIHH',0x14c,1,0,20+40+len(b),0,0,0)
  sec=struct.pack('<8sIIIIIIHHI',b'.text',0,0,len(b),60,0,0,0,0,0x60500020)
  with tempfile.NamedTemporaryFile(suffix='.obj',delete=False) as f: f.write(hdr+sec+bytes(b)+struct.pack('<I',4)); nm=f.name
  t=subprocess.run(['xcrun','llvm-objdump','-d','--no-show-raw-insn','--x86-asm-syntax=intel',nm],capture_output=True,text=True).stdout
  pathlib.Path(nm).unlink(); L=[]
  for l in t.split('\n'):
    m=re.match(r'\s*([0-9a-f]+):\s+(.*)',l)
    if not m: continue
    a=int(m[1],16); ins=re.sub(r'\s+',' ',m[2].strip()); ins=re.sub(r'\s*<.*?>','',ins)
    q=re.match(r'(j\w+|call|loop\w*)\s+0x([0-9a-f]+)$',ins)
    if q and q[1]!='call': ins=f'{q[1]} {int(q[2],16)-a:+#x}'
    elif q: ins=f'call {(addr+int(q[2],16))&0xffffffff:#x}'
    L.append((a,ins))
  return L
A=dis(ours); B=dis(game)
sm=difflib.SequenceMatcher(None,[x[1] for x in A],[x[1] for x in B],autojunk=False)
same=sum(j2-j1 for tag,i1,i2,j1,j2 in sm.get_opcodes() if tag=='equal')
print(f'{fn} at {addr:#x}: ours {len(code)} bytes / {len(A)} instructions, game {glen} bytes / {len(B)} instructions, {len(B)-same} of the game\'s instructions not matched'
      +('   BYTES IDENTICAL (links not checked here)' if bytes(ours)==bytes(game) else ''))
rows=[]
for tag,i1,i2,j1,j2 in sm.get_opcodes():
  if tag=='equal':
    for k in range(i2-i1): rows.append((' ',A[i1+k],B[j1+k]))
  else:
    for k in range(max(i2-i1,j2-j1)): rows.append(('|',A[i1+k] if i1+k<i2 else None,B[j1+k] if j1+k<j2 else None))
show=set()
for i,r in enumerate(rows):
  if r[0]!=' ' or ALL: show.update(range(max(0,i-4),min(len(rows),i+5)))
prev=-1
for i,r in enumerate(rows):
  if i not in show: continue
  if i!=prev+1: print('      ...')
  prev=i; f=lambda x:f'{x[0]:4x}: {x[1]}' if x else ''
  print(f'{r[0]} {f(r[1]):54} {f(r[2])}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
