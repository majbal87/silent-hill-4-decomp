"""variants_aligned.py template.c func [limit]: like tools/variants.py ({{a|||b}}, {{1:a|||b}} together), but ranks by how many instructions differ after aligning.
A variant with 0 differing instructions should then be checked with match.py."""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys,re,itertools,subprocess,pathlib,struct,random,difflib,tempfile,shutil,atexit,os
R=pathlib.Path(__file__).resolve().parent.parent; W=R/('work/try/vt-'+str(os.getpid())); atexit.register(lambda: shutil.rmtree(W,ignore_errors=True)); W.mkdir(parents=True)
sys.path.append(str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('toolchain','work/sh4.exe')
exe=(R/'work/sh4.exe').read_bytes(); u=lambda b,f,o:struct.unpack_from('<'+f,b,o)
SEC=[(0x401000,0x1b5294,0x200),(0x5b7000,0x1d302,0x1b5600),(0x5d5000,0xd2d76,0x1d2a00)]
def rd(a,n):
  for va,rs,ro in SEC:
    if va<=a<va+rs: return exe[ro+a-va:ro+a-va+n]
def func(o,name):
  b=o.read_bytes(); n=u(b,'H',2)[0]; sp,ns=u(b,'II',8); st=sp+18*ns; i=0; L=[]
  while i<ns:
    e=b[sp+18*i:sp+18*i+18]; nm=(e[:8].rstrip(b'\0') if e[:4]!=b'\0'*4 else b[st+u(e,'I',4)[0]:].split(b'\0',1)[0]).decode('latin1'); v,s,t,cl,ax=u(e,'IhHBB',8)
    if t==0x20 and s>0: L.append((s,v,nm.split('@')[0].lstrip('_')))
    i+=1+ax
  for s,v,nm in L:
    if nm==name:
      z=u(b,'8s6I2HI',20+40*(s-1)); end=min([x[1] for x in L if x[0]==s and x[1]>v]+[z[3]]); c=bytearray(b[z[4]+v:z[4]+end])
      for j in range(z[7]):
        a,k,t=u(b,'IIH',z[5]+10*j)
        if v<=a<end and t==6: struct.pack_into('<I',c,a-v,(u(c,'I',a-v)[0]+0x5000000)&0xffffffff)
      while c and c[-1] in(0x90,0xcc): c.pop()
      return bytes(c)
def dis(b):
  hdr=struct.pack('<HHIIIHH',0x14c,1,0,20+40+len(b),0,0,0); sec=struct.pack('<8sIIIIIIHHI',b'.text',0,0,len(b),60,0,0,0,0,0x60500020)
  f=W/'d.obj'; f.write_bytes(hdr+sec+bytes(b)+struct.pack('<I',4))
  t=subprocess.run(['xcrun','llvm-objdump','-d','--no-show-raw-insn','--x86-asm-syntax=intel',str(f)],capture_output=True,text=True).stdout; L=[]
  for l in t.split('\n'):
    m=re.match(r'\s*([0-9a-f]+):\s+(.*)',l)
    if not m: continue
    s=re.sub(r'\s+',' ',re.sub(r'\s*<.*?>','',m[2].strip()))
    if re.match(r'j|call',s) and '[' not in s: s=s.split()[0]
    s=re.sub(r'0x[0-9a-f]{6,}',lambda q:'G' if 0x400000<=int(q[0],16)<0x6000000 else q[0],s); L.append(s)
  while L and (L[-1].split() or ['nop'])[0] in ('nop','int3'): L.pop()
  return L
src=pathlib.Path(sys.argv[1]).read_text(); fn=sys.argv[2]; lim=int(sys.argv[3]) if len(sys.argv)>3 else 300
A=int(re.search(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?\b'+fn+r'\s*\(',src)[1],16)
sys.path.insert(0,str(R/'tools')); from setup import sizes; sz=sizes()[A]
G=dis(rd(A,sz))
parts=re.split(r'\{\{(.*?)\}\}(?!\})',src,flags=re.S); groups={}; slots=[]
for i in range(1,len(parts),2):
  p=parts[i]; m=re.match(r'(\d+):',p); k=('g',m[1]) if m else ('a',i); alts=(p[m.end():] if m else p).split('|||'); slots.append((i,k,alts)); groups[k]=len(alts)
ks=list(groups); combos=list(itertools.product(*[range(groups[k]) for k in ks]))
if len(combos)>lim: random.seed(1); combos=random.sample(combos,lim)
fl=[]
for n,c in enumerate(combos):
  d=dict(zip(ks,c)); q=list(parts)
  for i,k,alts in slots: q[i]=alts[d[k]]
  f=W/f'v{n}.c'; f.write_text(''.join(q)); fl.append(f)
CL='toolchain/msvc7.0/Bin/'+next(p.name for p in (R/'toolchain/msvc7.0/Bin').iterdir() if p.name.lower()=='cl.exe')
for i in range(0,len(fl),40):
  r=subprocess.run(['toolchain/wibo/wibo',CL,'/nologo','/c','/O2','/GS','/Iinclude','/Itoolchain/msvc7.0/Include',f'/Fo{W.relative_to(R)}/',*[str(f.relative_to(R)) for f in fl[i:i+40]]],cwd=R,capture_output=True,text=True,errors='replace')
  if ' error ' in r.stdout: print(re.findall(r'.*error.*',r.stdout)[:3])
res=[]; seen={}
for n,f in enumerate(fl):
  o=f.with_suffix('.obj')
  if not o.exists(): continue
  c=func(o,fn)
  if c is None: continue
  if c not in seen:
    D=dis(c); s=difflib.SequenceMatcher(None,D,G,autojunk=False); seen[c]=max(len(D),len(G))-sum(m.size for m in s.get_matching_blocks())
  res.append((seen[c],n,len(c)))
res.sort(); print(len(combos),'variants,',len(seen),'different; game',len(G),'instructions')
for d,n,l in res[:10]: print(f'v{n} {d} instructions differ, len={l} {dict(zip([str(k[1]) for k in ks],combos[n]))}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
