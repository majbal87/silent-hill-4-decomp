"""Build src/**/*.c with the original compiler and compare every function, byte for byte, with the game's program.
In the source, put the PC address on the line above each function:   // PC 0x00421a10
(// PC-EDITED 0x... for a function that was changed by hand later: it is compared with the program as it was before, see tools/hand-edits.tsv)
Bytes the linker fills in (addresses of other functions and data) are 'links', and every link is checked by what it points to:
- a function: the game must call the address that function has in our source, in names/*.tsv (names we corrected) or, failing those,
  in work/names2.tsv (the guesses). A clash means the code or the name is wrong: find out which, and correct the name in names/<folder>.tsv
  (columns: pc_address, name, why) if it was the name.
- a number or text constant: the game must hold the same value there.
- a switch table: every entry must lead to the same place inside the function.
- a global variable: the same name must be at the same address everywhere it is used. Addresses found are written to work/symbols.tsv.
Names: a call to a function that exists nowhere has the same bytes as the right one. So a run without file names also looks whether every name that the
sources use is defined, and only once (tools/link/defined.py; for the names of Microsoft's libraries tools/link/libnames.txt). Those that are not are printed as NAMES lines.
Data: every variable or table our source fills in is compared with the game's bytes too, once some matching function shows where it is. Wrong
contents are printed as DATA lines and count as a failure; data nobody points to yet is only counted ("place not known").
Ties: for some instructions the compiler's choice between two equal orders depends only on how much is declared before the function, not
on the code. If a function that is otherwise right differs only so, put  // TIE  on a line of the file: the file is then also built with
1 to 64 meaningless declarations in front, and the best build counts. --ties tries this on every file that does not match, as a question.
C++ files (.cpp) work too: put // PC above `void Class::method(...)`. A file that needs more compiler settings says so in a line
// FLAGS /GX    (and says why).
Lost: tools/matched.txt lists the functions that matched before. One that is in the list and does not match any more, or has lost its // PC line, is printed
as a LOST line and is a failure: else it would only leave the count. So is a list that is not there, or that lacks a function that matches (LIST lines).
Nothing writes the list by itself: --accept does, in a run without file names, and says what went out of it and what came in.
Usage: python3 -I tools/match.py [-v] [--ties] [--flags "/O2 ..."] [file.c ...]
       python3 -I tools/match.py --accept
Exit status: 0 nothing wrong was found: every function matches, no table is wrong, none that matched before is lost, tools/matched.txt is whole and all names are defined once. The functions named in a line
// TIE: count as open all the same; the last lines name them. 1 something does not match or a file does not compile (the lines above the last ones say what). 2 nothing was
compared: the compiler, wibo or the game's program is missing or the wrong one, or a file named is missing, is no .c or .cpp file or does not lie in this project."""
import sys, os
if os.name == 'nt' and __name__ == '__main__' and not hasattr(sys, 'sh4_windows'): import subprocess, pathlib; sys.exit(subprocess.run([sys.executable, '-I', pathlib.Path(__file__).resolve().parents[1] / 'tools/windows.py', *sys.argv]).returncode)   # on Windows: through tools/windows.py
import sys,re,struct,subprocess,pathlib,argparse,collections,concurrent.futures as cf
R=pathlib.Path(__file__).resolve().parent.parent
import os; os.nice(10)   # low priority: a full run takes minutes
ap=argparse.ArgumentParser(); ap.add_argument('files',nargs='*'); ap.add_argument('-v',action='store_true'); ap.add_argument('--ties',action='store_true'); ap.add_argument('--cl',default='7.0'); ap.add_argument('--flags',default='/O2 /GS'); ap.add_argument('--accept',action='store_true'); A=ap.parse_args()
if A.accept and A.files: print('--accept writes the list of all functions that match, so it goes only without file names',file=sys.stderr); sys.exit(2)
sys.path.append(str(R/'tools')); from setup import need; need('toolchain',*([] if A.cl=='7.0' else [f'toolchain/msvc{A.cl}/Bin']),'work/sh4.exe',status=2)
for f in A.files:
  if not pathlib.Path(f).is_file(): print(f'{f}: there is no such file',file=sys.stderr); sys.exit(2)
  if R not in pathlib.Path(f).resolve().parents: print(f'{f}: does not lie in this project ({R}), and only files in it can be compared',file=sys.stderr); sys.exit(2)
  if pathlib.Path(f).suffix.lower() not in ('.c','.cpp'): print(f'{f}: is no .c or .cpp file',file=sys.stderr); sys.exit(2)
CL=next(p for p in (R/f'toolchain/msvc{A.cl}/Bin').iterdir() if p.name.lower()=='cl.exe'); W=R/'toolchain/wibo/wibo'
exe=bytearray((R/'work/sh4.exe').read_bytes()); u=lambda b,f,o:struct.unpack_from('<'+f,b,o)
pe=u(exe,'I',60)[0]; so=pe+24+u(exe,'H',pe+20)[0]
SEC=[(0x400000+u(exe,'I',so+40*i+12)[0],*u(exe,'II',so+40*i+16)) for i in range(u(exe,'H',pe+6)[0])]
EDITS={}; SPARE=0   # the program as Konami built it: the later changes by hand are taken back (tools/hand-edits.tsv). SPARE: lines whose old bytes are only filler
for l in (R/'tools/hand-edits.tsv').read_text().splitlines():
  if l.startswith('0x'):
    a,k,n=l.split('\t')[:3]; a=int(a,16); k,n=bytes.fromhex(k),bytes.fromhex(n); o=next(ro+a-va for va,rs,ro in SEC if va<=a<va+rs)
    assert len(k)==len(n) and exe[o:o+len(n)]==n,f'tools/hand-edits.tsv: {a:#x} does not hold {n.hex()}'
    exe[o:o+len(k)]=k; EDITS[a]=len(k); SPARE+=not k.strip(b'\xcc\0')
exe=bytes(exe)
def rd(a,n):
  for va,rs,ro in SEC:
    if va<=a<va+rs: return exe[ro+a-va:ro+a-va+n]
  return b''
def extra(c):
  m=re.search(r'^// FLAGS (.*)',c.read_text(errors='replace'),re.M); return m[1].split() if m else []
def build(c,n=0):
  o=R/'build'/A.cl/c.relative_to(R).with_suffix(f'.tie{n}.obj' if n else '.obj'); o.parent.mkdir(parents=True,exist_ok=True); tmp=o.with_suffix(f'.{os.getpid()}.tmp.obj')   # so two runs at once cannot meet half-written
  p=subprocess.run([W,CL,'/nologo','/c',*A.flags.split(),*extra(c),*(['/I.',f'/FIbuild/tie/{n}.h'] if n else []),'/Iinclude','/I'+str(CL.parent.parent.relative_to(R)/'Include'),f'/Fo{tmp.relative_to(R)}',str(c.relative_to(R))],cwd=R,capture_output=True,text=True,errors='replace')
  if p.returncode==0 and tmp.exists(): os.replace(tmp,o)
  else: tmp.unlink(missing_ok=True); o.unlink(missing_ok=True)
  return (o,p.stdout+p.stderr)
LAB={}
def plain(n):   # the compiler's name for a function or variable -> ours: _f, @f@8 (fastcall), _f@8 (stdcall), ?m@Class@@QAEXXZ (C++) -> Class::m
  if n.startswith('?'):
    special={'?0':'{c}','?1':'~{c}'}
    if n[1:3] in special and '$' not in n.split('@@')[0]: q=n[3:].split('@@')[0].split('@'); return '::'.join(q[::-1])+'::'+special[n[1:3]].format(c=q[0])
    q=n[1:].split('@@')[0]
    return n if '?' in q or '$' in q else '::'.join(q.split('@')[::-1])
  if n.startswith('@'): return n[1:].split('@')[0]
  n=n.split('@')[0]; return n[1:] if n.startswith('_') else n   # the compiler adds one underscore; a second one is the developers'
def funcs(o):
  b=o.read_bytes(); n=u(b,'H',2)[0]; sp,ns=u(b,'II',8); st=sp+18*ns; S=[u(b,'8s6I2HI',20+40*i) for i in range(n)]; Y=[]; i=0
  while i<ns:
    e=b[sp+18*i:sp+18*i+18]; nm=e[:8].rstrip(b'\0') if e[:4]!=b'\0'*4 else b[st+u(e,'I',4)[0]:].split(b'\0',1)[0]
    v,s,t,cl,ax=u(e,'IhHBB',8); Y+=[(nm.decode('latin1'),v,s,t)]+[None]*ax; i+=1+ax
  out={}; fs=[y for y in Y if y and y[2]>0 and y[3]==0x20]
  for y in Y:
    if y and y[2]>0 and y[0].startswith('$L'):
      h=[z for z in fs if z[2]==y[2] and z[1]<=y[1]]
      if h: z=max(h,key=lambda z:z[1]); LAB[(plain(z[0]),y[0])]=y[1]-z[1]
  for y in Y:
    if y and y[2]>0 and y[3]==0x20:
      s=S[y[2]-1]; end=min([z[1] for z in Y if z and z[2]==y[2] and z[3]==0x20 and z[1]>y[1]]+[s[3]]); code=b[s[4]+y[1]:s[4]+end]
      rel=[(a-y[1],Y[k][0],t) for a,k,t in (u(b,'IIH',s[5]+10*j) for j in range(s[7])) if y[1]<=a<end]
      last=max([r[0]+4 for r in rel]+[0]); m=len(code)
      while m>last and code[m-1]==0x90: m-=1   # this compiler pads with 0x90; a last byte 0xcc is code (EileenSceneEnd)
      out[plain(y[0])]=(code[:m],rel)
  return out
files=[pathlib.Path(f).resolve() for f in A.files] or sorted([*(R/'src').rglob('*.c'),*(R/'src').rglob('*.cpp')]); addr={}; per={}; mine={}
for f in files:
  D=re.findall(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\(',f.read_text()); per[f]=[(int(a,16),n) for a,_,n in D]
  mine[str(f.relative_to(R))]={n:int(a,16) for a,_,n in D}; addr.update({n:int(a,16) for a,q,n in D if not re.search(r'\bstatic\b',q)})   # a static function is known in its own file only
if A.files:   # with file names, too, every function's place is known from its line in the other files; else a call of a wrong function would pass where neither names/*.tsv nor work/names2.tsv has its place
  for f in {*(R/'src').rglob('*.c'),*(R/'src').rglob('*.cpp')}-set(files):
    for a,q,n in re.findall(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\(',f.read_text()):
      if not re.search(r'\bstatic\b',q): addr.setdefault(n,int(a,16))
import csv
known={}
if (R/'work/names2.tsv').exists():
  dup=set()
  for r in csv.DictReader(open(R/'work/names2.tsv'),delimiter='\t',quoting=3):
    if r['name'] in known: dup.add(r['name'])
    known[r['name']]=int(r['pc_address'],16)
  for n in dup: known.pop(n)
fixed={}
for f in sorted((R/'names').glob('*.tsv')):
  for r in csv.DictReader(open(f),delimiter='\t',quoting=3): fixed[r['name']]=int(r['pc_address'],16)
moved={a:n for n,a in fixed.items()}
known={n:a for n,a in known.items() if a not in moved or moved[a]==n}; known.update(fixed); known.update(addr)
syms={}; USED={}   # USED: where the game has a name of ours, by a link in matching code
def real(t):   # the compiler's name for a number constant carries its value: __real@3f800000 or __real@3ff0000000000000
  h=re.search(r'real@([0-9a-f]+)$',t)[1]; return bytes.fromhex(h)[::-1]
def content(o):   # the bytes behind the compiler's own constants (text), by symbol
  b=o.read_bytes(); n=u(b,'H',2)[0]; sp,ns=u(b,'II',8); st=sp+18*ns; out={}; i=0
  while i<ns:
    e=b[sp+18*i:sp+18*i+18]; nm=e[:8].rstrip(b'\0') if e[:4]!=b'\0'*4 else b[st+u(e,'I',4)[0]:].split(b'\0',1)[0]; v,s,t,cl,ax=u(e,'IhHBB',8)
    if s>0 and nm[:4]==b'??_C':
      z=u(b,'8s6I2HI',20+40*(s-1)); out[nm.decode('latin1')]=b[z[4]+v:z[4]+z[3]]
    i+=1+ax
  return out
def private(o):   # variables a file keeps to itself (static): the same name in another file is another variable
  b=o.read_bytes(); sp,ns=u(b,'II',8); st=sp+18*ns; out=set(); i=0
  while i<ns:
    e=b[sp+18*i:sp+18*i+18]; v,sec,t,cl,ax=u(e,'IhHBB',8)
    if cl==3 and sec>0: out.add((e[:8].rstrip(b'\0') if e[:4]!=b'\0'*4 else b[st+u(e,'I',4)[0]:].split(b'\0',1)[0]).decode('latin1'))
    i+=1+ax
  return out
def check(a,g,c,off,t,k,consts,where,own=()):
  add=u(c,'i',off)[0]; v=u(g,'I',off)[0]; to=((a+off+4+v) if k==0x14 else v)-add & 0xffffffff
  if 'real@' in t: return '' if rd(to,len(real(t)))==real(t) else f'number {t} is not at {to:#x}'
  if t.startswith('??_C'):
    w=consts.get(t); return '' if w and rd(to,len(w))==w else f'text {t} is not at {to:#x}'
  if t.startswith('$L') or re.match(r'\$?SW?\d|\.text|\.data|\.rdata',t): return ''   # inside the function or file: see tables
  n=plain(t) if t[0] in '?@' else t.split('@')[0]; n=n[1:] if n.startswith('_') else n
  if t in own and k!=0x14 and n not in addr: n=where.split(':')[0].replace(str(R)+'/','')+' '+n
  own_f=mine.get(where.split(':')[0],{}); USED.setdefault((where.split(':')[0].replace(str(R)+'/',''),n.split(' ')[-1]),(to,where))
  if n in own_f and k==0x14 or n in own_f and t in own: return '' if own_f[n]==to else f'{n} is at {own_f[n]:#x} in this file, but the game uses {to:#x} here'
  if n in known: return '' if known[n]==to else f'{n} is at {known[n]:#x}, but the game uses {to:#x} here'
  if n in syms and syms[n][0]!=to: return f'{n} is at {to:#x} here but at {syms[n][0]:#x} in {syms[n][1]}'
  syms.setdefault(n,(to,where)); return ''
ok=tot=okb=0
with cf.ThreadPoolExecutor(4) as ex: built=list(ex.map(build,files))
def judge(f,o,log):
  L=[]; ok=tot=okb=0
  if not o.exists(): return 0,len(per[f]),0,[f'BUILD FAILED {f.relative_to(R)}\n{log}']
  F=funcs(o); K=content(o); O=private(o)
  for a,n in per[f]:
    tot+=1
    if n not in F: L.append(f'MISSING  {n}'); continue
    c,rel=F[n]; g=rd(a,len(c)); mask={i for r in rel for i in range(r[0],r[0]+4)}
    diff=[i for i in range(len(c)) if i not in mask and (i>=len(g) or c[i]!=g[i])]; bad=[]
    if not diff:
      for off,t,k in rel:
        if off+4>len(g): bad.append('runs past the end'); break
        w=check(a,g,c,off,t,k,K,f'{f.relative_to(R)}:{n}',O)
        if w: bad.append(w)
        if t.startswith('$L') and k==6:   # a label inside the function: jump tables and their use
          lab=LAB.get((n,t))
          if lab is not None and u(g,'I',off)[0]!=(a+lab+u(c,'i',off)[0])&0xffffffff: bad.append(f'switch entry at {off:#x} leads elsewhere')
    # the game's function must end where ours ends: only padding up to the next 16-byte line (an overwritten function shows here)
    e=a+len(c); tail=a<0x575000 and rd(e,-e%16).strip(b'\x90')!=b'' and rd(e,-e%16).strip(b'\xcc')!=b''
    good=not diff and not bad and not tail; ok+=good; okb+=len(c)*good
    L.append(' '.join(map(str,(('MATCH    ' if good else 'DIFFERENT'),f'{a:#010x} {n}',f'{len(c)} bytes, {len(rel)} links',*((f'changed by hand later: {sum(k for x,k in EDITS.items() if a<=x<a+len(c))} bytes put back',) if any(a<=x<a+len(c) for x in EDITS) else ()),*(() if good else (f'{len(diff)} bytes differ, first at {diff[0]:#x}' if diff else '',*bad,'the game function is longer' if tail else ''))))))
    if A.v and not good: L.append(' '.join(('  ours',c.hex(),'\n  game',g.hex())))
  return ok,tot,okb,L
(R/'build/tie').mkdir(parents=True,exist_ok=True)
for n in range(1,65):
  h=R/f'build/tie/{n}.h'; text=''.join(f'int tie_{i}(int a, int b);\n' for i in range(n))
  if not h.exists() or h.read_text()!=text: tmp=h.with_suffix(f'.{os.getpid()}.tmp'); tmp.write_text(text); os.replace(tmp,h)
filler=0; FILL=[]; DONE=collections.Counter(); TIES=[]   # TIES: `// TIE: name`: functions whose bytes depend on how many declarations stand before them, right today or not
for f,(o,log) in zip(files,built):
  best=judge(f,o,log); plainok=best[0]
  if best[0]<best[1] and o.exists() and (A.ties or re.search(r'^// TIE',f.read_text(),re.M)):
    with cf.ThreadPoolExecutor(4) as ex: more=list(ex.map(lambda n:(n,build(f,n)),range(1,65)))
    for n,(o2,l2) in more:
      if o2.exists():
        r=judge(f,o2,l2); o2.unlink()
        if r[0]>best[0]: best=(*r[:3],r[3]+[f'TIE      {f.relative_to(R)}: {n} declarations in front give this result']); 
      if best[0]==best[1]: break
    for n,(o2,_) in more: o2.unlink(missing_ok=True)
  named=re.search(r'^// TIE: (\w+)',f.read_text(),re.M)
  if named: TIES.append(named[1])
  elif best[0]>plainok: filler+=best[0]-plainok; FILL.append(f'{f.relative_to(R)} ({best[0]-plainok})')
  DONE.update((l.split()[1],l.split()[2]) for l in best[3] if l.startswith('MATCH'))
  ok+=best[0]; tot+=best[1]; okb+=best[2]; print(*best[3],sep='\n')
BLOCKS={}   # tools/blocks.tsv: where the game has the block of a file whose variables nothing in the code points at (from the link: tools/link/ready.py)
if (R/'tools/blocks.tsv').exists():
  for l in (R/'tools/blocks.tsv').read_text().splitlines():
    if l.startswith('src/'): q=l.split('\t'); BLOCKS[(q[0],q[1],q[2])]=int(q[3],16)   # file, section, first variable
NOPLACE=[]
def data(f,o):   # compare the initial contents of this file's variables with the game's
  b=o.read_bytes(); n=u(b,'H',2)[0]; sp,ns=u(b,'II',8); st=sp+18*ns; S=[u(b,'8s6I2HI',20+40*i) for i in range(n)]; Y=[]; i=0
  nm=lambda e:(e[:8].rstrip(b'\0') if e[:4]!=b'\0'*4 else b[st+u(e,'I',4)[0]:].split(b'\0',1)[0]).decode('latin1')
  while i<ns:
    e=b[sp+18*i:sp+18*i+18]; v,sec,t,cl,ax=u(e,'IhHBB',8); Y+=[(nm(e),v,sec,t,cl)]+[None]*ax; i+=1+ax
  rel=str(f.relative_to(R)); L=[]; good=empty=unk=0   # empty: bytes of variables without a value, in ours and in the game
  def place(t,cl):
    k=plain(t) if t[0] in '?@' else t.split('@')[0]; k=k[1:] if k.startswith('_') else k
    if cl==3 and rel+' '+k in syms: return syms[rel+' '+k][0]
    if k in mine.get(rel,{}): return mine[rel][k]
    return known.get(k) or (syms[k][0] if k in syms else None)
  base={}   # the variables of a file with values are one block: one known place gives the places of all the others
  for y in Y:
    if y and y[2]>0 and y[3]!=0x20 and y[4] in(2,3) and not y[0].startswith(('$','.','??_','__real','_real')) and S[y[2]-1][0].rstrip(b'\0') in(b'.data',b'.rdata') and not S[y[2]-1][-1]&0x1000:
      w=place(y[0],y[4])
      if w is not None: b_=base.setdefault(y[2],{}); b_[w-y[1]]=b_.get(w-y[1],0)+1
  for y in Y:   # else the list
    if y and y[2]>0 and y[2] not in base and (rel,S[y[2]-1][0].rstrip(b'\0').decode('latin1'),plain(y[0])) in BLOCKS: base[y[2]]={BLOCKS[(rel,S[y[2]-1][0].rstrip(b'\0').decode('latin1'),plain(y[0]))]-y[1]:1}
  for y in Y:
    if not y or y[2]<1 or y[3]==0x20 or y[4] not in(2,3) or y[0].startswith(('$','.','??_','__real','_real')): continue
    s=S[y[2]-1]; kind=s[0].rstrip(b'\0').split(b'$')[0]
    if kind not in(b'.data',b'.rdata',b'.bss'): continue
    end=min([z[1] for z in Y if z and z[2]==y[2] and z[1]>y[1] and not z[0].startswith('$')]+[s[3]]); size=end-y[1]; to=place(y[0],y[4])
    if size<=0: continue
    if to is None and y[2] in base: to=max(base[y[2]],key=base[y[2]].get)+y[1]
    if to is None: unk+=1; NOPLACE.append((rel,kind.decode(),plain(y[0]),y[1],size)); continue
    ours=bytes(size) if kind==b'.bss' or not s[4] else b[s[4]+y[1]:s[4]+end]; game=rd(to,size); game+=bytes(size-len(game)); mask=set(); wrong=''
    for j in range(s[7]):
      a,k,t=u(b,'IIH',s[5]+10*j)
      if y[1]<=a<end:
        q=a-y[1]; mask|=set(range(q,q+4)); z=Y[k]
        if z[0].startswith('??_C'):
          w=content(o).get(z[0]); 
          if w and rd(u(game,'I',q)[0],len(w))!=w: wrong=wrong or f'text at +{q:#x} differs'
          continue
        if z[3]==0x20:   # a table that holds a function: the game's table says where that function is
          nn=plain(z[0]) if z[0][0] in '?@' else z[0].split('@')[0]; nn=nn[1:] if nn.startswith('_') and z[0][0]=='_' else nn; nn=plain(z[0])
          USED.setdefault((rel,nn),((u(game,'I',q)[0]-u(ours,'I',q)[0])&0xffffffff,f'{rel}:table {plain(y[0])}'))
        w=place(z[0],z[4])
        if w is None and z[4] in(2,3) and not z[0].startswith(('$','.','??_')):   # a table that points to another one shows where that is
          kk=plain(z[0]) if z[0][0] in '?@' else z[0].split('@')[0]; kk=kk[1:] if kk.startswith('_') else kk; kk=rel+' '+kk if z[4]==3 else kk
          if kk not in syms: syms[kk]=((u(game,'I',q)[0]-u(ours,'I',q)[0])&0xffffffff,f'{rel}: from {plain(y[0])}'); found[0]+=1
        if w is not None and u(game,'I',q)[0]!=(w+u(ours,'I',q)[0])&0xffffffff: wrong=wrong or f'pointer at +{q:#x} should be {plain(z[0])} ({w:#x}), the game has {u(game,"I",q)[0]:#x}'
    d=[i for i in range(size) if i not in mask and ours[i]!=game[i]]
    if d and kind==b'.bss': wrong=wrong or f'has a value in the game (at +{d[0]:#x}), ours has none'
    elif d: wrong=wrong or f'{len(d)} bytes differ, first at +{d[0]:#x}'
    if wrong: L.append(f'DATA     {to:#010x} {plain(y[0])} in {rel}: {wrong}')
    elif kind==b'.bss' or not s[4]: empty+=size
    else: good+=size
  return L,good,empty,unk
found=[0]
while True:   # until no table shows a new place
  dl=[]; dg=de=du=0; found[0]=0; NOPLACE.clear()
  for f,(o,log) in zip(files,built):
    if o.exists(): x,g_,e_,u_=data(f,o); dl+=x; dg+=g_; de+=e_; du+=u_
  if not found[0]: break
# Functions without a // PC line that matching code calls or that stand in a table of ours: mostly functions the linker merged with an identical one of another file. They too must be
# what the game has at the place the call leads to (a wrong comparison hid here once: ev_pasthome_cm11_wm_exec).
WHERE={}
for (f,n),(to,w) in USED.items(): WHERE.setdefault(n,{})[to]=w
seen=hid=0; HL=[]; GOOD=set()   # GOOD: an inline function of a header stands in many objects and the linker keeps one: one right copy is enough
for f,(o,log) in zip(files,built):
  if not o.exists(): continue
  rel=str(f.relative_to(R)); F=funcs(o); K=content(o); O=private(o)
  for n,(c,links) in F.items():
    if n in mine[rel] or not c: continue
    at=USED.get((rel,n)); own=any(t in O for t in ('_'+n,n))
    if at is None and not own and len(WHERE.get(n,{}))==1: at=next(iter(WHERE[n].items()))
    if at is None and not own and n in fixed: at=(fixed[n],'names:names/*.tsv')
    if at is None: continue
    a=at[0]; g=rd(a,len(c)); mask={i for r in links for i in range(r[0],r[0]+4)}; seen+=1
    diff=[i for i in range(len(c)) if i not in mask and (i>=len(g) or c[i]!=g[i])]
    bad=[w for off,t,k in links if off+4<=len(g) for w in [check(a,g,c,off,t,k,K,f'{rel}:{n}',O)] if w] if not diff else []
    if not diff and not bad: GOOD.add((a,n))
    if diff or bad: HL.append((a,n,own,f'HIDDEN   {a:#010x} {n} in {rel}: '+(f'{len(diff)} of {len(c)} bytes differ from what the game has there' if diff else bad[0])+f' (called by {at[1].split(":")[-1]})'))
HL=[x[3] for x in HL if x[2] or (x[0],x[1]) not in GOOD and (f'{x[0]:#010x}',x[1]) not in DONE]; hid=len(HL)
if HL: print(*HL,sep='\n')
print(f'functions without an address line, checked where calls and tables of the game lead: {seen}, {hid} wrong')
if dl: print(*dl,sep='\n')
print(f'data: {dg} bytes of contents right (and {de} bytes of variables without a starting value, to which the game gives none either), {len(dl)} variables wrong, {du} with place not known')
if not A.files: (R/'work/noplace.tsv').write_text(''.join('\t'.join(map(str,x))+'\n' for x in NOPLACE))
if not A.files and syms:
  with open(R/'work/symbols.tsv','w') as f: f.write('address\tname\tfirst_seen\n'); [f.write(f'{x:08x}\t{n}\t{w}\n') for n,(x,w) in sorted(syms.items(),key=lambda t:t[1][0])]
lost=[]
if not A.files:   # nothing that matched before may vanish from the count, not even by losing its // PC line. Only --accept writes the list: one that follows by itself guards nothing
  lst=R/'tools/matched.txt'; there=lst.exists(); was=collections.Counter(tuple(l.split()) for l in lst.read_text().splitlines() if l.strip()) if there else collections.Counter()
  gone=sorted((was-DONE).elements()); new=sorted((DONE-was).elements())   # counted: two files can have a function of the same name at the same address (merged), and the list has a line for each
  if A.accept:
    lst.write_text(''.join(f'{a} {n}\n' for a,n in sorted(DONE.elements()))); print(*[f'taken out of tools/matched.txt: {a} {n}' for a,n in gone],sep='\n',end='\n' if gone else '')
    print(f'tools/matched.txt: {sum(was.values())} functions before, {len(gone)} taken out, {len(new)} put in, {sum(DONE.values())} now')
  elif not there:
    lost=[lst]; print('LOST     tools/matched.txt is not there. It lists the functions that matched before, and without it nobody sees when one of them is gone. git checkout tools/matched.txt brings it back; --accept makes a new one from what matches today')
  else:
    lost=gone+new; print(*[f'LOST     {a} {n}: it matched before (tools/matched.txt)' for a,n in gone],*[f'LIST     {a} {n} matches, but tools/matched.txt does not name it: if the function is new, --accept puts it in; if not, the list has lost it' for a,n in new],sep='\n',end='\n' if lost else '')
named=True; broken=[(str(f.relative_to(R)),log) for f,(o,log) in zip(files,built) if not o.exists()]
if not A.files:   # is every name defined somewhere? The bytes do not show it
  if not broken:
    sys.path.insert(0,str(R/'tools/link')); from defined import look; from coff import Obj
    named,L=look([(str(f.relative_to(R)),Obj(o)) for f,(o,log) in zip(files,built)],place=lambda n:syms.get(plain(n),(None,))[0]); print(*L,sep='\n')
  else: named=False; print('names: not looked at, because a file does not compile')
for f,log in broken[:20]: print(f'BUILD FAILED {f}: '+next((l.strip() for l in log.splitlines() if re.search(r'\berror\b',l)),' '.join(log.split())[-300:] or 'the compiler gave no object and said nothing'))
if len(broken)>20: print(f'BUILD FAILED ... and {len(broken)-20} more, all in the lines above')
if filler: print(f'{filler} of them only with meaningless declarations in front of the file (// TIE), so not as the source stands: '+', '.join(FILL))
if TIES: print(f'{len(TIES)} of them are ties: their bytes come out only with the right number of declarations in front, which nobody knows any more: '+', '.join(TIES))
print(f'{ok} of {tot} functions match, {okb} bytes'+(f'; {ok-filler-len(TIES)} by their own text alone' if filler or TIES else '')+f'; tools/hand-edits.tsv is taken on trust: {len(EDITS)-SPARE} places changed after Konami, and new code in {SPARE} stretches of spare bytes'+(f'; BUT {len(broken)} FILE{"S DO" if len(broken)>1 else " DOES"} NOT COMPILE (the lines BUILD FAILED above)' if broken else '')); sys.exit(ok!=tot or bool(broken) or bool(dl) or bool(hid) or bool(lost) or bool(filler) or not named)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
