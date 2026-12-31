"""The proof for a C++ file whose functions tools/match.py cannot find by name: functions the compiler makes from templates, and its own
helpers (constructors nobody wrote, tables for exceptions, the list of things to construct at start-up).
Usage: python3 -I tools/prove_templates.py <file.cpp> [--range FIRST LAST] [--table ADDRESS] [-v]
Stands on its own (needs only work/sh4.exe and toolchain/, like tools/match.py).

How it works. The file is built exactly as tools/match.py builds it (/O2 /GS and the file's `// FLAGS` line). Then, starting from places
that are known for sure, everything the linker would connect is followed and compared with the game:
  roots   every function with a  // PC 0x...  line above it (plain names, as in match.py), and the file's list of start-up functions
          (the compiler's section .CRT$XCU), whose place in the game is found by its contents or given with --table.
  follow  each piece (a function, a table, a text) that has a place is compared with the game byte for byte. Each link in it (a call, an
          address) is read from the GAME's bytes: that says where the game has the thing our piece points to. If that thing is in our
          object file, it gets that place and is compared in turn; if it is outside (another file, a library), its address is noted, and
          every later use of the same name must give the same address (and the address names/*.tsv has for it, if it is known there).
So a function made from a template is proven at the address the game really calls it at, together with the tables for exceptions and the
objects' construction and destruction that belong to it. Template functions with identical bytes that the linker merged land on one
address. Variables without contents (.bss) are only checked for one address each that no other variable overlaps: the compiler orders
them by a hash of their names, which a decompilation does not have, so their order is reported, not required.
  --range FIRST LAST   also reports every byte of that range of the game that is not part of a proven piece (padding aside)
  // PCT lines         in the source, above a function of a class template, say where the game has it; they are checked against what was
                       found, and a function of the file's own class templates without such a line is reported:
                           // PCT 0x00416370 moved: all                              one address for every kind the template is used with
                           // PCT releaseAll: IDirect3DTexture8 0x00416580, IDirect3DIndexBuffer8 0x004165e0
                       The class is the last `class Name` above the line; its constructor is `Name`, its destructor `~Name`.
  -v                   lists every proven piece with its address, and the names outside the file
Exit code 0: everything reached is identical and every // PCT line is right."""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('toolchain','work/sh4.exe')
import sys,re,struct,subprocess,pathlib,csv
R=pathlib.Path(__file__).resolve().parent
while not (R/'tools/match.py').exists(): R=R.parent
u=lambda b,f,o:struct.unpack_from('<'+f,b,o)
exe=(R/'work/sh4.exe').read_bytes()
pe=u(exe,'I',60)[0]; so=pe+24+u(exe,'H',pe+20)[0]
SEC=[(0x400000+u(exe,'I',so+40*i+12)[0],*u(exe,'II',so+40*i+16)) for i in range(u(exe,'H',pe+6)[0])]
def rd(a,n):
  for va,rs,ro in SEC:
    if va<=a<va+rs: return exe[ro+a-va:ro+a-va+n]
  return b''
def build(c,out,flags='/O2 /GS'):
  CL=next(p for p in (R/'toolchain/msvc7.0/Bin').iterdir() if p.name.lower()=='cl.exe'); W=R/'toolchain/wibo/wibo'
  m=re.search(r'^// FLAGS (.*)',c.read_text(errors='replace'),re.M); extra=m[1].split() if m else []
  out.parent.mkdir(parents=True,exist_ok=True); out.unlink(missing_ok=True)
  p=subprocess.run([W,CL,'/nologo','/c',*flags.split(),*extra,'/Iinclude','/Itoolchain/msvc7.0/Include',f'/Fo{out.relative_to(R)}',str(c.relative_to(R))],cwd=R,capture_output=True,text=True,errors='replace')
  return p.stdout+p.stderr
class Obj:   # an object file: sections S, symbols Y (name, value, section, type, class), stand-in symbols `weak`
  def __init__(s,path):
    b=s.b=path.read_bytes(); n=u(b,'H',2)[0]; sp,ns=u(b,'II',8); st=sp+18*ns
    s.S=[u(b,'8s6I2HI',20+40*i) for i in range(n)]; s.Y=[]; s.weak={}; i=0
    while i<ns:
      e=b[sp+18*i:sp+18*i+18]; nm=e[:8].rstrip(b'\0') if e[:4]!=b'\0'*4 else b[st+u(e,'I',4)[0]:].split(b'\0',1)[0]
      v,sec,t,cl,ax=u(e,'IhHBB',8); s.Y+=[(nm.decode('latin1'),v,sec,t,cl)]+[None]*ax
      if cl==105 and ax: s.weak[i]=u(b,'I',sp+18*(i+1))[0]   # a stand-in name: this other symbol is used unless somebody defines it
      i+=1+ax
  def secname(s,k): return s.S[k-1][0].rstrip(b'\0').decode('latin1')
  def relocs(s,k): z=s.S[k-1]; return [u(s.b,'IIH',z[5]+10*j) for j in range(z[7])]
def plain(n):   # as in tools/match.py
  if n.startswith('?'):
    special={'?0':'{c}','?1':'~{c}'}
    if n[1:3] in special and '$' not in n.split('@@')[0]: q=n[3:].split('@@')[0].split('@'); return '::'.join(q[::-1])+'::'+special[n[1:3]].format(c=q[0])
    q=n[1:].split('@@')[0]; return n if '?' in q or '$' in q else '::'.join(q.split('@')[::-1])
  if n.startswith('@'): return n[1:].split('@')[0]
  n=n.split('@')[0]; return n[1:] if n.startswith('_') else n
def member(n):   # a function of a class template with one type: (class, function, type), else None
  m=re.match(r'\?(\w+)@\?\$(\w+)@U(\w+)@@@@',n)
  if m: return m[2],m[1],m[3]
  m=re.match(r'\?\?([01])\?\$(\w+)@U(\w+)@@@@',n)
  if m: return m[2],('' if m[1]=='0' else '~')+m[2],m[3]
def find_table(O,k,n):
  """The game's start-up list holds our n entries one after the other. Look for n code addresses in a row whose first leads to a function
  like our first start-up function that also calls a function like the one ours calls (several files' lists look alike)."""
  rel=sorted(O.relocs(k)); first=O.Y[rel[0][1]]
  fz=O.S[first[2]-1]; code=O.b[fz[4]+first[1]:fz[4]+fz[3]]; frel=O.relocs(first[2]); mask={i for r in frel for i in range(r[0],r[0]+4)}
  for va,rs,ro in SEC[1:3]:
    d=exe[ro:ro+rs]
    for off in range(0,len(d)-4*n,4):
      p=u(d,'I',off)[0]
      if not 0x401000<=p<SEC[0][0]+SEC[0][1]: continue
      g=rd(p,len(code))
      if len(g)<len(code) or not all(i in mask or g[i]==code[i] for i in range(len(code))): continue
      ok=all(0x401000<=u(d,'I',off+4*i)[0]<SEC[0][0]+SEC[0][1] for i in range(n))
      for a,si,t in frel:
        y=O.Y[si]
        if t==0x14 and y[2]>0:
          cz=O.S[y[2]-1]; cc=O.b[cz[4]+y[1]:cz[4]+cz[3]]; cm={i for r in O.relocs(y[2]) for i in range(r[0],r[0]+4)}
          T=(p+a+4+u(g,'I',a)[0]-u(code,'i',a)[0])&0xffffffff; gg=rd(T,len(cc))
          if len(gg)<len(cc) or not all(i in cm or gg[i]==cc[i] for i in range(len(cc))): ok=False
      if ok: return va+off
def main():
  av=sys.argv[1:]; V='-v' in av; src=pathlib.Path(next(a for a in av if a.endswith(('.cpp','.c')))).resolve(); rng=None
  if '--range' in av: i=av.index('--range'); rng=(int(av[i+1],16),int(av[i+2],16))
  o=R/'build/prove'/src.relative_to(R).with_suffix('.obj'); log=build(src,o)
  if not o.exists(): sys.exit('BUILD FAILED\n'+log)
  O=Obj(o); Y=O.Y; S=O.S; secname=O.secname
  skip=lambda k:secname(k).startswith(('.debug','.drectve'))
  isvar=lambda k:not S[k-1][4] or secname(k).startswith('.bss')
  base={}; why={}; ext={}; var={}; bad=[]; todo=[]; done=set()
  def first_name(k):
    c=[y for y in Y if y and y[2]==k and y[4] in(2,3) and not y[0].startswith(('.','$'))]
    c.sort(key=lambda y:(y[1],y[4]!=2)); return c[0][0] if c else '?'
  def place(k,addr,reason):
    if k in base:
      if base[k]!=addr: bad.append(f'{first_name(k)[:100]} ({secname(k)}) is at {base[k]:#x} ({why[k]}), but {reason} needs it at {addr:#x}')
      return
    base[k]=addr; why[k]=reason; todo.append(k)
  defined={y[0]:y for y in Y if y and y[2]>0 and y[4]==2}
  text=src.read_text()
  # roots: the // PC lines
  byname={}
  for y in Y:
    if y and y[2]>0 and y[3]==0x20: byname.setdefault(plain(y[0]),y)
  per=[(int(a,16),n) for a,n in re.findall(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?([\w:~]+)\s*\(',text)]
  for a,n in per:
    if n not in byname: bad.append(f'MISSING {n}'); continue
    y=byname[n]; place(y[2],a-y[1],f'the // PC line of {n}')
  # root: the start-up list
  for k in range(1,len(S)+1):
    if secname(k)=='.CRT$XCU':
      n=S[k-1][3]//4; tab=int(av[av.index('--table')+1],16) if '--table' in av else find_table(O,k,n)
      if tab: place(k,tab,'the start-up list')
      else: bad.append(f'the start-up list ({n} entries) was not found in the game; give its address with --table')
  pieces=[]
  while todo:
    k=todo.pop(0)
    if k in done: continue
    done.add(k); z=S[k-1]; size=z[3]; b=base[k]; ours=O.b[z[4]:z[4]+size]; game=rd(b,size); game+=bytes(size-len(game)); mask=set()
    for a,si,t in O.relocs(k):
      mask|=set(range(a,a+4)); si=O.weak.get(si,si); y=Y[si]; add=u(ours,'i',a)[0]; g=u(game,'I',a)[0]; at=f'{first_name(k)[:60]}+{a:#x}'
      if y[2]==0 and y[0] in defined: y=defined[y[0]]   # named before it is defined, further down in the same file
      if t==0x14: T=(b+a+4+g-add)&0xffffffff          # a call or jump: relative
      elif t==6: T=(g-add)&0xffffffff                 # an address
      elif t==7: T=(g+0x400000-add)&0xffffffff        # an address counted from the program's start
      else: bad.append(f'{at}: a link of a kind not handled ({t:#x})'); continue
      if y[2]>0:
        if skip(y[2]): continue
        if isvar(y[2]):
          if y[0] in var and var[y[0]][0]!=T-0: bad.append(f'{y[0]} is at {var[y[0]][0]:#x} in {var[y[0]][1]}, but at {T:#x} in {at}')
          var.setdefault(y[0],(T,at,y[1],y[2]))
        else: place(y[2],(T-y[1])&0xffffffff,at)
      elif y[2]==0:
        if y[0] in ext and ext[y[0]][0]!=T: bad.append(f'{y[0]} is at {ext[y[0]][0]:#x} in {ext[y[0]][1]}, but at {T:#x} in {at}')
        ext.setdefault(y[0],(T,at))
      elif y[0]!='__except_list' or T: bad.append(f'{at}: link to the fixed value {y[0]} gives {T:#x}')
    d=[i for i in range(size) if i not in mask and ours[i]!=game[i]]; iscode=bool(z[9]&0x20)
    if d: bad.append(f'DIFFERENT {b:#010x} {first_name(k)[:100]} ({secname(k)}): {len(d)} of {size} bytes differ, first at +{d[0]:#x}')
    pieces.append((b,size,k,'code' if iscode else 'data'))
  pieces.sort(); fn=sorted((base[y[2]]+y[1],y[0],y[2]) for y in Y if y and y[2] in done and y[3]==0x20)
  if V:
    print('functions:')
    for a,n,k in fn: print(f'  {a:08x} {S[k-1][3]:5} {n}')
    print('tables and texts:')
    for b,size,k,kind in pieces:
      if kind!='code': print(f'  {b:08x} {size:5} {secname(k)} {first_name(k)}')
    print('outside this file:')
    for n,(a,w) in sorted(ext.items(),key=lambda t:t[1][0]): print(f'  {a:08x} {n}')
  if var:
    L=sorted(var.items(),key=lambda t:t[1][0]); ours=[n for n,_ in sorted(var.items(),key=lambda t:(t[1][3],t[1][2]))]
    print('variables without contents, in the game\'s order: '+', '.join(f'{n} {v[0]:#x}' for n,v in L))
    if [n for n,_ in L]!=ours: print('  note: our object file has them in another order ('+', '.join(ours)+'); the compiler orders them by a hash of their names')
    for (n1,v1),(n2,v2) in zip(L,L[1:]):
      size=min([y[1] for y in Y if y and y[2]==v1[3] and y[1]>v1[2]]+[S[v1[3]-1][3]])-v1[2]
      if v1[0]+size>v2[0]: bad.append(f'{n1} ({size} bytes at {v1[0]:#x}) runs into {n2} at {v2[0]:#x}')
  known={}
  for f in sorted((R/'names').glob('*.tsv')):
    for r in csv.DictReader(open(f),delimiter='\t',quoting=3): known[r['name']]=int(r['pc_address'],16)
  for n,(a,w) in ext.items():
    if plain(n) in known and known[plain(n)]!=a: bad.append(f'{plain(n)} is at {known[plain(n)]:#x} in names/, but the game uses {a:#x} at {w}')
  # the // PCT lines
  found={}
  for a,n,k in fn:
    m=member(n)
    if m: found.setdefault(m,set()).add(a)
  cls=None; said=set()
  for line in text.split('\n'):
    m=re.search(r'^\s*(?:template\s*<[^>]*>\s*)?class\s+(\w+)',line)
    if m: cls=m[1]
    m=re.match(r'\s*// PCT (?:(0x[0-9a-fA-F]+) )?(~?\w+): (.*)',line)
    if not m: continue
    if m[1]:
      got={k:v for k,v in found.items() if k[0]==cls and k[1]==m[2]}; said|=set(got)
      if not got: bad.append(f'// PCT {m[2]}: no proven function {cls}<...>::{m[2]}')
      for k,v in got.items():
        if v!={int(m[1],16)}: bad.append(f'// PCT {m[2]}: {cls}<{k[2]}>::{m[2]} is at {", ".join(f"{x:#x}" for x in v)}, not at {m[1]}')
    else:
      for t,a in re.findall(r'(\w+) (0x[0-9a-fA-F]+)',m[3]):
        v=found.get((cls,m[2],t)); said.add((cls,m[2],t))
        if v!={int(a,16)}: bad.append(f'// PCT {m[2]}: {cls}<{t}>::{m[2]} is '+('at '+", ".join(f"{x:#x}" for x in v) if v else 'not proven')+f', not at {a}')
  classes=set(re.findall(r'^\s*(?:template\s*<[^>]*>\s*)?class\s+(\w+)',text,re.M))
  for k in sorted(found):
    if k[0] in classes and k not in said: bad.append(f'no // PCT line for {k[0]}<{k[2]}>::{k[1]}, which the game has at {", ".join(f"{x:#x}" for x in found[k])}')
  ncode=sum(1 for p in pieces if p[3]=='code'); places=len({p[0] for p in pieces if p[3]=='code'})
  nb=sum(size for b,size in {(p[0],p[1]) for p in pieces if p[3]=='code'})
  unreached=sum(1 for k in range(1,len(S)+1) if k not in done and not skip(k) and S[k-1][3] and S[k-1][9]&0x20)
  print(f'{len(per)} functions with a // PC line, the start-up list, and from them: {ncode} pieces of code at {places} places of the game ({nb} bytes),')
  print(f'{len(pieces)-ncode} tables and texts, {len(ext)} names outside the file; {unreached} pieces of code of ours are never used (the linker drops those)')
  if rng:
    lo,hi=rng; cov=bytearray(hi-lo); g=rd(lo,hi-lo); gaps=[]; i=0
    for b,size,k,kind in pieces:
      for j in range(max(b,lo),min(b+size,hi)): cov[j-lo]=1
    while i<hi-lo:
      if cov[i]: i+=1; continue
      j=i
      while j<hi-lo and not cov[j]: j+=1
      if any(x not in(0x90,0xcc) for x in g[i:j]) or j-i>15: gaps.append((lo+i,j-i))
      i=j
    print(f'range {lo:#x} to {hi:#x}: '+('every byte is part of a proven piece, or padding between two' if not gaps else 'NOT covered: '+', '.join(f'{a:#x} ({n} bytes)' for a,n in gaps)))
    if gaps: bad.append('the range is not covered')
  for x in bad: print(x)
  print('PROVEN' if not bad else f'NOT PROVEN: {len(bad)} problems'); sys.exit(bool(bad))
if __name__=='__main__': main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
