"""Build xbox/src/**/*.c and *.cpp with the Xbox program's compiler and settings and compare every function, byte for byte, with the Xbox program
(original/xbox-us/default.xbe). The Xbox twin of tools/match.py, made from it; what is said there about links, numbers, texts, switch tables, global
variables, data and ties holds here too. What is different:
- the place stands in the line above each function:   // XBOX 0x000f2310 PC 0x004ef4c0     (the PC address is kept for the reader and the map)
  `// XBOX 0x... guess ...`: the place is not confirmed; it is compared all the same.  `// XBOX none ...`: no place known; not compared, counted.
  A function only the Xbox has:   // XBOX 0x00028440
- compiler 7.1 with /O2 /arch:SSE (docs/xbox/toolchain.md says how that was found); headers from xbox/include.
- names are known only from the // XBOX lines and from what matching code points at. The finished tree's are kept in tools/xbox/places.tsv (tools/xbox/known.py says what it holds).
- what else it reports, because the bytes alone would not show it: DATA for a table that has no known place (so nothing compared it), for variables without a value that do
  not lie to each other as in the game, and for a file whose block of variables is not as large as tools/xbox/rooms.tsv says (a new variable, or one of a wrong size); EXTRA for a function that is compared nowhere, also for one that a compared function names while the compiler drops it with
  the call (tools/xbox/dropped.py asks it; only over the whole tree, a minute and a half longer when a widely read header has changed). tools/xbox/not-in-program.tsv lists the ones the program does not have, with the reason;
  PLACE for a // XBOX line with no function under it. With file names EXTRA and HIDDEN (a function without an address line that is not what the game has where a call leads) are
  remarks only: the users of a function stand in other files too. LOOK for a name that code or a table of ours uses where the program has something else, by the list
  tools/xbox/places.tsv: a wrong variable shows so with one file, too. Where several functions share one place (the linker made identical ones one), the bytes do not show which of them a call or table meant.
- tools/xbox/prove_judge.py plants errors in a copy and looks whether this tool and link/final.py name each one.
- tools/xbox/generated.tsv lists the functions that the compiler writes by itself and that no line of a source can stand above; they are compared too.
- in a run over the whole tree it also asks tools/xbox/defined.py whether every name that the sources use is defined, only once, and declared everywhere as
  what it is (for the names of Microsoft's library: tools/xbox/libnames.txt). What is not so is printed as a NAMES line; the line `names: ...` counts. This
  says nothing about bytes and changes no function's verdict.
- tools/xbox/matched.txt lists the functions that matched before. tools/xbox/open.txt lists the ones that are known to differ, each with a checksum of what our compiler makes of it: OPEN
  says that such a function has changed, which `DIFFERENT` alone does not show. LIST says that tools/xbox/places.tsv or matched.txt does not fit a tree in which all else is right.
  --accept writes the three lists, and only when nothing is wrong but the functions of open.txt. A run without it changes none of them: work/xbox/match-symbols.tsv has what the last run saw.
- a trial on a copy of the tree: SH4_XBOX_TREE=work/xbox/align-trial python3 -I tools/xbox/match.py   builds that folder (with src and include in it)
  into build/xbox/tree-<its name> and writes work/xbox/match-symbols-<its name>.tsv. All checks are the same, those of the names and of tools/xbox/matched.txt too.
Usage: python3 -I tools/xbox/match.py [-v] [--ties] [--flags "/O2 ..."] [file.c ...]      python3 -I tools/xbox/match.py --accept
Exit status: 0 every function with a place matches, nothing above is reported, none that matched before is lost and all names are right. 1 something is not so, or
does not compile, or --accept wrote nothing. 2 nothing was compared."""
import sys, os
if os.name == 'nt' and __name__ == '__main__' and not hasattr(sys, 'sh4_windows'): import subprocess, pathlib; sys.exit(subprocess.run([sys.executable, '-I', pathlib.Path(__file__).resolve().parents[2] / 'tools/windows.py', *sys.argv]).returncode)   # on Windows: through tools/windows.py
import sys,re,struct,subprocess,pathlib,argparse,collections,concurrent.futures as cf
R=pathlib.Path(__file__).resolve().parent.parent.parent
import os; os.nice(10)   # low priority: a full run takes minutes
ap=argparse.ArgumentParser(); ap.add_argument('files',nargs='*'); ap.add_argument('-v',action='store_true'); ap.add_argument('--ties',action='store_true'); ap.add_argument('--cl',default='7.1'); ap.add_argument('--flags',default='/O2 /arch:SSE'); ap.add_argument('--accept',action='store_true'); A=ap.parse_args()
if A.accept and A.files: print('--accept writes the list of all functions that match, so it goes only without file names',file=sys.stderr); sys.exit(2)
sys.path.insert(0,str(R/'tools/xbox')); from xbe import Xbe,DEFAULT; import ctext,dropped,known as lists
TREE=(R/os.environ.get('SH4_XBOX_TREE','xbox')).resolve(); OTHER='' if TREE==R/'xbox' else '-'+re.sub(r'[^A-Za-z0-9]+','-',TREE.name)   # the tree that is built; OTHER: a trial copy
if OTHER and (A.accept or R not in TREE.parents): print('a trial tree must lie in this project, and --accept is for xbox/ only',file=sys.stderr); sys.exit(2)
if not ((R/'toolchain/wibo/wibo').exists() and (R/f'toolchain/msvc{A.cl}/Bin').is_dir() and DEFAULT.exists() and (TREE/'src').is_dir()): print('missing: toolchain/wibo/wibo, the compiler, original/xbox-us/default.xbe or xbox/src',file=sys.stderr); sys.exit(2)
for f in A.files:
  if not pathlib.Path(f).is_file(): print(f'{f}: there is no such file',file=sys.stderr); sys.exit(2)
  if TREE not in pathlib.Path(f).resolve().parents: print(f'{f}: does not lie in this project ({R}), and only files in it can be compared',file=sys.stderr); sys.exit(2)
  if pathlib.Path(f).suffix.lower() not in ('.c','.cpp'): print(f'{f}: is no .c or .cpp file',file=sys.stderr); sys.exit(2)
CL=next(p for p in (R/f'toolchain/msvc{A.cl}/Bin').iterdir() if p.name.lower()=='cl.exe'); W=R/'toolchain/wibo/wibo'
X=Xbe(); u=lambda b,f,o:struct.unpack_from('<'+f,b,o); EDITS={}; SPARE=0
def rd(a,n):
  if n<=0 or X.where(a) is None: return b''
  return X.rd(a,n)
def extra(c):
  m=re.search(r'^// FLAGS (.*)',c.read_text(errors='replace'),re.M); return m[1].split() if m else []
import hashlib,json
_F={}
def _files():   # the project's own sources and headers by their path in small letters (the compiler reports paths that way)
  if not _F:
    for top in (TREE.relative_to(R).as_posix(),'build/tie'):   # a copy of the tree reads its own headers
      for q in (R/top).rglob('*'):
        if q.is_file(): _F[q.relative_to(R).as_posix().lower()]=q.relative_to(R).as_posix()
  return _F
def _key(c,deps):   # what an object file was made from: the settings, the source and every header it read
  h=hashlib.sha1(('v2 '+A.cl+' '+A.flags+' '+' '.join(extra(c))).encode())
  for f in [c.relative_to(R).as_posix(),*deps]:
    q=R/f
    if not q.is_file(): return None
    h.update(f.encode()); h.update(q.read_bytes())
  return h.hexdigest()
def build(c,n=0):
  """Builds one file. An object file is kept and taken again as long as the settings, the source and every header the compiler read for it are unchanged
  (the list of headers and a checksum of it all stand beside the object as .dep). The trial builds for ties (n > 0) are kept the same way."""
  o=R/('build/xbox/tree'+OTHER)/c.relative_to(TREE).with_suffix(f'.tie{n}.obj' if n else '.obj'); o.parent.mkdir(parents=True,exist_ok=True); tmp=o.with_suffix(f'.{os.getpid()}.tmp.obj')   # so two runs at once cannot meet half-written
  dep=o.with_suffix('.dep')
  if o.exists() and dep.exists():
    try:
      d=json.loads(dep.read_text())
      if d['key']==_key(c,d['deps']): return (o,'')
    except Exception: pass
  p=subprocess.run([W,CL,'/nologo','/c','/showIncludes',*A.flags.split(),*extra(c),*(['/I.',f'/FIbuild/tie/{n}.h'] if n else []),'/I'+str((TREE/'include').relative_to(R)),'/I'+str(CL.parent.parent.relative_to(R)/'Include'),'/Itoolchain/msvc7.0/Include',f'/Fo{tmp.relative_to(R)}',str(c.relative_to(R))],cwd=R,capture_output=True,text=True,errors='replace')
  out=p.stdout+p.stderr; deps=set(); log=[]; whole=True   # whole: every header the compiler named was found again; if not, the object is not kept
  for l in out.splitlines():
    m=re.match(r'\s*Note: including file:\s*(.*\S)',l)
    if not m: log.append(l); continue
    q=m[1].replace('\\','/'); q=re.sub(r'^[A-Za-z]:','',q)   # the compiler writes nested headers as z:\users\... in small letters
    if not q.startswith('/'): q=str(R)+'/'+q
    ql=q.lower(); rl=str(R).lower()+'/'
    if not ql.startswith(rl): continue   # a header outside the project
    rel=ql[len(rl):]
    if rel.startswith('toolchain/'): continue
    real=_files().get(rel)
    if real is None: whole=False
    else: deps.add(real)
  deps=sorted(deps)
  if p.returncode==0 and tmp.exists():
    os.replace(tmp,o)
    k=_key(c,deps) if whole else None
    if k is None: dep.unlink(missing_ok=True)
    else:
      t=dep.with_suffix(f'.{os.getpid()}.tmp'); t.write_text(json.dumps({'key':k,'deps':deps})); os.replace(t,dep)
  else: tmp.unlink(missing_ok=True); o.unlink(missing_ok=True); dep.unlink(missing_ok=True)
  return (o,'\n'.join(log))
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
XLINE=re.compile(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\(')
def stray(T): return [m[1] for m in re.finditer(r'(?m)^[ \t]*//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n',T) if not XLINE.match(T,T.index('//',m.start()))]
def key(f): return 'xbox/'+str(f.relative_to(TREE))   # the file's name in the lists of tools/xbox, also when a copy of the tree is built
STRAY=[]
files=[pathlib.Path(f).resolve() for f in A.files] or sorted([*(TREE/'src').rglob('*.c'),*(TREE/'src').rglob('*.cpp')]); addr={}; per={}; mine={}; NONE={}
for f in files:
  T=f.read_text(errors='replace'); D=re.findall(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\(',T); NONE[f]=len(re.findall(r'//\s*XBOX none',T)); per[f]=[(int(a,16),n) for a,_,n in D]
  STRAY+=[f'PLACE    {a} in {f.relative_to(R)}: a // XBOX line with no function directly under it, so nothing is compared there' for a in stray(T)]
  mine[str(f.relative_to(R))]={n:int(a,16) for a,_,n in D}; addr.update({n:int(a,16) for a,q,n in D if not re.search(r'\bstatic\b',q)})   # a static function is known in its own file only
if A.files:   # with file names, too, every function's place is known from its line in the other files; else a call of the wrong function would pass
  for f in {*(TREE/'src').rglob('*.c'),*(TREE/'src').rglob('*.cpp')}-set(files):
    for a,q,n in re.findall(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\(',f.read_text(errors='replace')):
      if not re.search(r'\bstatic\b',q): addr.setdefault(n,int(a,16))
GEN=R/'tools/xbox/generated.tsv'   # functions the compiler writes by itself: no text has them, so their places stand in a list
for l in GEN.read_text().splitlines() if GEN.exists() else []:
  if l.startswith('0x'): q=l.split('\t'); g_=TREE/q[1][5:]; per[g_].append((int(q[0],16),q[2])) if g_ in per else None
import csv
known={}; known.update(addr)
syms={}; USED={}; PRIV=set()   # USED: where the game has a name of ours, by a link in matching code; PRIV: those that the file keeps to itself (static)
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
  own_f=mine.get(where.split(':')[0],{}); w_=(where.split(':')[0].replace(str(R)+'/',''),n.split(' ')[-1]); USED.setdefault(w_,(to,where))
  if t in own: PRIV.add(w_)
  if n in own_f and k==0x14 or n in own_f and t in own: return '' if own_f[n]==to else f'{n} is at {own_f[n]:#x} in this file, but the game uses {to:#x} here'
  if n in known: return '' if known[n]==to else f'{n} is at {known[n]:#x}, but the game uses {to:#x} here'
  if n in syms and syms[n][0]!=to: return f'{n} is at {to:#x} here but at {syms[n][0]:#x} in {syms[n][1]}'
  syms.setdefault(n,(to,where)); return ''
ok=tot=okb=0
OPEN={tuple(l.split()[:2]):(l.split()+[''])[2] for l in (R/'tools/xbox/open.txt').read_text().splitlines() if l.strip()}; SUMS={}; CHANGED=[]   # (address, name) of the open functions -> checksum of what our compiler made of it
def openkey(n,c,rel):   # the bytes, and what each link names. The compiler counts its labels through the whole file, so a label goes by the place it stands for
  h=hashlib.sha1(c); [h.update(f'{off} {k} {("label "+str(LAB.get((n,t)))) if t[0]=="$" else t}\n'.encode()) for off,t,k in rel]; return h.hexdigest()[:16]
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
    e=a+len(c); tail=e<0x172250 and rd(e,-e%16).strip(b'\x90')!=b'' and rd(e,-e%16).strip(b'\xcc')!=b''
    good=not diff and not bad and not tail; ok+=good; okb+=len(c)*good
    if (f'{a:#010x}',n) in OPEN and not good:
      SUMS[(f'{a:#010x}',n)]=k_=openkey(n,c,rel)
      if k_!=OPEN[(f'{a:#010x}',n)]: CHANGED.append(f'OPEN     {a:#010x} {n} in {f.relative_to(R)} differs otherwise than before: what the compiler makes of it now is not what tools/xbox/open.txt has a checksum of. Its behaviour test says whether it still does the same: toolchain/unicorn-venv/bin/python -I tools/xbox/behave/behave.py {n}')
    L.append(' '.join(map(str,(('MATCH    ' if good else 'DIFFERENT'),f'{a:#010x} {n}',f'{len(c)} bytes, {len(rel)} links',*((f'changed by hand later: {sum(k for x,k in EDITS.items() if a<=x<a+len(c))} bytes put back',) if any(a<=x<a+len(c) for x in EDITS) else ()),*(() if good else (f'{len(diff)} bytes differ, first at {diff[0]:#x}' if diff else '',*bad,'the game function is longer' if tail else ''))))))
    if A.v and not good: L.append(' '.join(('  ours',c.hex(),'\n  game',g.hex())))
  return ok,tot,okb,L
(R/'build/tie').mkdir(parents=True,exist_ok=True); (R/'work/xbox').mkdir(parents=True,exist_ok=True)
for n in range(1,65):
  h=R/f'build/tie/{n}.h'; text=''.join(f'int tie_{i}(int a, int b);\n' for i in range(n))
  if not h.exists() or h.read_text()!=text: tmp=h.with_suffix(f'.{os.getpid()}.tmp'); tmp.write_text(text); os.replace(tmp,h)
PLACE={}; NEED=[]   # functions that match only with declarations in front of the file
filler=0; FILL=[]; DONE=collections.Counter(); TIES=[]   # TIES: `// TIE: name`: functions whose bytes depend on how many declarations stand before them, right today or not
for f,(o,log) in zip(files,built):
  best=judge(f,o,log); plainok=best[0]; plain_=best[3]
  if best[0]<best[1] and o.exists() and (A.ties or re.search(r'^// TIE',f.read_text(errors='replace'),re.M)):
    with cf.ThreadPoolExecutor(4) as ex: more=list(ex.map(lambda n:(n,build(f,n)),range(1,65)))
    for n,(o2,l2) in more:
      if o2.exists():
        r=judge(f,o2,l2)
        if r[0]>best[0]: best=(*r[:3],r[3]+[f'TIE      {f.relative_to(R)}: {n} declarations in front give this result']); 
      if best[0]==best[1]: break
  named=re.search(r'^// TIE: (\w+)',f.read_text(errors='replace'),re.M)
  if best[0]>plainok: NEED+=[l.split()[2] for l in best[3] if l.startswith('MATCH') and l not in plain_]
  if named: TIES.append(named[1])
  elif best[0]>plainok: filler+=best[0]-plainok; FILL.append(f'{f.relative_to(R)} ({best[0]-plainok})')
  DONE.update((l.split()[1],l.split()[2]) for l in best[3] if l.startswith('MATCH')); PLACE.update({l.split()[1]:int(re.search(r'(\d+) bytes',l)[1]) for l in best[3] if l.startswith('MATCH')})
  ok+=best[0]; tot+=best[1]; okb+=best[2]; print(*best[3],sep='\n')
BLOCKS={}   # tools/xbox/blocks.tsv: where the game has the block of a file whose variables nothing in the code points at (made by tools/xbox/make_blocks.py from the order of the files)
if (R/'tools/xbox/blocks.tsv').exists():
  for l in (R/'tools/xbox/blocks.tsv').read_text().splitlines():
    if l.startswith('xbox/src/'): q=l.split('\t'); BLOCKS[(q[0],q[1],q[2])]=int(q[3],16)   # file, section, first variable
PICT=[]; pict=[0]   # tools/xbox/pictures.tsv: pictures inside the program (start, end). Game data, never source: their bytes are not compared, and counted apart
if (R/'tools/xbox/pictures.tsv').exists():
  for l in (R/'tools/xbox/pictures.tsv').read_text().splitlines():
    if l.startswith('0x'): q=l.split('\t'); PICT.append((int(q[0],16),int(q[0],16)+int(q[1],0)))
NOPLACE=[]; LOOSE=[]
ROOMS={}   # tools/xbox/rooms.tsv: how large the block of variables of each file is in the program. A variable of a wrong size at the end of its block moves nothing, so only this shows it
for l in (R/'tools/xbox/rooms.tsv').read_text().splitlines() if (R/'tools/xbox/rooms.tsv').exists() else []:
  if l.startswith('xbox/src/'): q=l.split('\t'); ROOMS[(q[0],q[1])]=(int(q[2],16),int(q[3]))
LISTED=lists.Places(); here=str(TREE.relative_to(R)); inhere=lambda k:here+k[4:] if OTHER and k.startswith('xbox/') else k
was={inhere(k):v for k,v in LISTED.syms.items()}   # the places that the finished tree's names have in the program: tools/xbox/places.tsv
def was_place(rel,n): return was.get(rel+' '+n,was.get(n))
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
  base={}; vals={}   # the variables of a file with values are one block: one known place gives the places of all the others, and all known ones must give the same beginning
  for y in Y:
    if y and y[2]>0 and y[3]!=0x20 and y[4] in(2,3) and not y[0].startswith(('$','.','??_','__real','_real')) and S[y[2]-1][0].rstrip(b'\0') in(b'.data',b'.rdata') and not S[y[2]-1][-1]&0x1000:
      w=place(y[0],y[4])
      if w is not None: b_=base.setdefault(y[2],{}); b_[w-y[1]]=b_.get(w-y[1],0)+1; vals.setdefault(y[2],{}).setdefault(w-y[1],[]).append(plain(y[0]))
  bss={}   # variables without a value: those of one block keep their distances, so all known places must give the same beginning. A wrong size or two exchanged variables show here
  for y in Y:
    if y and y[2]>0 and y[3]!=0x20 and y[4] in(2,3) and not y[0].startswith(('$','.')) and S[y[2]-1][0].rstrip(b'\0')==b'.bss' and not S[y[2]-1][-1]&0x1000:
      w=place(y[0],y[4])
      if w is not None: bss.setdefault(y[2],{}).setdefault(w-y[1],[]).append(plain(y[0]))
  for what,b_ in [('without a value',b_) for b_ in bss.values()]+[('with values',b_) for b_ in vals.values()]:
    if len(b_)>1: most=max(b_.values(),key=len); L.append(f'DATA     {min(b_):#010x} the variables {what} in {rel} do not lie as in the game: '+', '.join(f'{n} (off by {s-next(q for q,v in b_.items() if v is most):+#x})' for s,v in sorted(b_.items()) if v is not most for n in v)[:400]+f'; measured from {most[0]}')
  sizes={s[0].rstrip(b'\0').decode('latin1'):s[3] for s in S if s[0].rstrip(b'\0') in(b'.data',b'.rdata',b'.bss') and not s[-1]&0x1000 and s[3]}; sizes.update({'common '+plain(y[0]):y[1] for y in Y if y and y[2]==0 and y[4]==2 and y[1]})
  for k_ in sorted(sizes.keys()|{b_ for a_,b_ in ROOMS if a_==key(f)}) if ROOMS else []:
    r_=ROOMS.get((key(f),k_)); z_=sizes.get(k_,0)
    if r_ is None or r_[1]!=z_: L.append(f'DATA     {r_[0] if r_ else 0:#010x} {k_[7:] if k_.startswith("common ") else f"the variables ({k_})"} in {rel}: {z_} bytes, tools/xbox/rooms.tsv has {r_[1] if r_ else 0}: a variable is new, gone or of another size (or the list is old: link/final.py --rooms)')
  for y in Y:   # else the list
    if y and y[2]>0 and y[2] not in base and (key(f),S[y[2]-1][0].rstrip(b'\0').decode('latin1'),plain(y[0])) in BLOCKS: base[y[2]]={BLOCKS[(key(f),S[y[2]-1][0].rstrip(b'\0').decode('latin1'),plain(y[0]))]-y[1]:1}
  for y in Y:
    if not y or y[2]<1 or y[3]==0x20 or y[4] not in(2,3) or y[0].startswith(('$','.','??_','__real','_real')): continue
    s=S[y[2]-1]; kind=s[0].rstrip(b'\0').split(b'$')[0]
    if kind not in(b'.data',b'.rdata',b'.bss'): continue
    end=min([z[1] for z in Y if z and z[2]==y[2] and z[1]>y[1] and not z[0].startswith('$')]+[s[3]]); size=end-y[1]; to=place(y[0],y[4])
    if size<=0: continue
    if to is None and y[2] in base: to=max(base[y[2]],key=base[y[2]].get)+y[1]
    if to is None and A.files and kind!=b'.bss':   # with file names: what the list has
      k_=was_place(rel,plain(y[0])); to=k_
    if to is None:
      unk+=1; NOPLACE.append((rel,kind.decode(),plain(y[0]),y[1],size))
      if kind!=b'.bss': (LOOSE if A.files else L).append(f'DATA     ?          {plain(y[0])} in {rel}: no place known, so its {size} bytes are not compared'+('' if A.files else ' (a renamed or moved block of values: python3 -I tools/xbox/make_blocks.py)'))
      continue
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
          if z[4]==3: PRIV.add((rel,nn))
        w=place(z[0],z[4])
        if w is None and z[4] in(2,3) and not z[0].startswith(('$','.','??_')):   # a table that points to another one shows where that is
          kk=plain(z[0]) if z[0][0] in '?@' else z[0].split('@')[0]; kk=kk[1:] if kk.startswith('_') else kk; kk=rel+' '+kk if z[4]==3 else kk
          if kk not in syms: syms[kk]=((u(game,'I',q)[0]-u(ours,'I',q)[0])&0xffffffff,f'{rel}: from {plain(y[0])}'); found[0]+=1
        if w is not None and u(game,'I',q)[0]!=(w+u(ours,'I',q)[0])&0xffffffff: wrong=wrong or f'pointer at +{q:#x} should be {plain(z[0])} ({w:#x}), the game has {u(game,"I",q)[0]:#x}'
    pic={i-to for lo,hi in PICT for i in range(max(lo,to),min(hi,to+size))} if kind!=b'.bss' else set(); pic={i for i in pic if not ours[i]}; pict[0]+=len(pic); size-=len(pic)   # the letters that the source gives are compared
    d=[i for i in range(size+len(pic)) if i not in mask and i not in pic and ours[i]!=game[i]]
    if d and kind==b'.bss': wrong=wrong or f'has a value in the game (at +{d[0]:#x}), ours has none'
    elif d: wrong=wrong or f'{len(d)} bytes differ, first at +{d[0]:#x}'
    if wrong: L.append(f'DATA     {to:#010x} {plain(y[0])} in {rel}: {wrong}')
    elif kind==b'.bss' or not s[4]: empty+=size
    else: good+=size
  return L,good,empty,unk
found=[0]
while True:   # until no table shows a new place
  dl=[]; dg=de=du=0; found[0]=0; pict[0]=0; NOPLACE.clear()
  for f,(o,log) in zip(files,built):
    if o.exists(): x,g_,e_,u_=data(f,o); dl+=x; dg+=g_; de+=e_; du+=u_
  if not found[0]: break
if not A.files:   # a file that is gone takes its variables with it, and the link would carry the program's bytes there
  for a_ in sorted({k[0] for k in ROOMS}-{key(f) for f in files}): dl.append(f'DATA     ?          {a_}: tools/xbox/rooms.tsv has variables of this file, but it is not there')
# Functions without an address line that matching code calls or that stand in a table of ours: mostly functions the linker merged with an identical one of another file. They too must be
# what the game has at the place the call leads to (a wrong comparison hid here once: ev_pasthome_cm11_wm_exec). A static function is known by the links of its own file only, any other
# by the links of the files that have no static one of that name (ev_mz_ladder_exec hid behind a static namesake).
WHERE={}
for (f,n),(to,w) in USED.items():
  if (f,n) not in PRIV: WHERE.setdefault(n,{})[to]=w
seen=hid=0; HL=[]; CALLED=[]; PRIVATE={}; GOOD=set()   # GOOD: an inline function of a header stands in many objects and the linker keeps one: one right copy is enough
def alone(o,n):   # is this the only copy of the function, and no inline one of a header?
  sys.path.insert(1,str(R/'tools/link')); from coff import Obj as O_
  q=O_(o); return any(y and y.type==0x20 and y.sec>0 and plain(y.name)==n and q.sections[y.sec-1].sel in (0,1) for y in q.symbols)
for f,(o,log) in zip(files,built):
  if not o.exists(): continue
  rel=str(f.relative_to(R)); F=funcs(o); K=content(o); O=private(o); PRIVATE[f]={plain(t) for t in O}
  for n,(c,links) in F.items():
    if n in mine[rel] or not c: continue
    own=any(t in O for t in ('_'+n,n)); at=USED.get((rel,n)) if own or (rel,n) not in PRIV else None
    if at is None and not own and n in WHERE: at=next(iter(WHERE[n].items()))
    if at is None: continue
    a=at[0]; g=rd(a,len(c)); mask={i for r in links for i in range(r[0],r[0]+4)}; seen+=1
    diff=[i for i in range(len(c)) if i not in mask and (i>=len(g) or c[i]!=g[i])]
    bad=[w for off,t,k in links if off+4<=len(g) for w in [check(a,g,c,off,t,k,K,f'{rel}:{n}',O)] if w] if not diff else []
    if not diff and not bad: GOOD.add((a,n)); CALLED.append((a,len(c),rel,n,own,at[1]))
    if diff or bad: HL.append((a,n,own or alone(o,n),f'HIDDEN   {a:#010x} {n} in {rel}: '+(f'{len(diff)} of {len(c)} bytes differ from what the game has there' if diff else bad[0])+f' (called by {at[1].split(":")[-1]})'))
# Functions of our .c files that are compared nowhere: not at a place, not where a call leads, and not inside a compared function that has them inline. The program does not have
# them. tools/xbox/not-in-program.tsv lists the known ones with the reason; any other is a function that somebody added or whose // XBOX line is gone. A declaration is no use of a
# function, and a function that the compiler drops because nothing calls it counts too (tools/xbox/ctext.py reads the text).
NOTIN={}; KIND={}
if (R/'tools/xbox/not-in-program.tsv').exists():
  for l in (R/'tools/xbox/not-in-program.tsv').read_text().splitlines():
    if l.startswith('xbox/'): q=l.split('\t'); NOTIN[(q[0],q[1])]=0; KIND[(q[0],q[1])]=q[2]
ABSENT=[]; TEXTS={}; COMPARED={}; NAMED=[]; HNAMED=[]; WORDS=set()   # WORDS: every word in what is compared or stands outside of functions, of all files
for f,(o,log) in zip(files,built):
  if not o.exists(): continue
  rel=str(f.relative_to(R)); fs_,out,mac=ctext.split(f.read_text(errors='replace')); B={}; O=private(o)
  for x in fs_: B.setdefault(x.name,[]).append(x.body)
  TEXTS[rel]=set(B)
  done={n for n in mine[rel]}|{n for n in funcs(o) if (rel,n) in USED or not any(t in O for t in ('_'+n,n)) and n in WHERE}
  todo,words=ctext.idle(B,out,mac,done); WORDS|=words; COMPARED[f]=done; NAMED+=[(f,n) for n in B if n not in done and n not in todo]
  for n in todo:
    if (key(f),n) in NOTIN: NOTIN[(key(f),n)]=1
    else: ABSENT.append(f'EXTRA    {n} in {rel}: compared nowhere, and nothing that is compared uses it. If the program does not have it, tools/xbox/not-in-program.tsv must say so; else its // XBOX line is missing')
if not A.files:   # and the inline functions of the headers: they are compared inside the functions that use them, so one that nothing uses is compared nowhere
  hf=[]; hm={}
  for h_ in sorted(q for d_ in ('include','src') for q in (TREE/d_).rglob('*.h')):
    fs_,out,mac=ctext.split(h_.read_text(errors='replace')); hf+=[(h_,x) for x in fs_]; WORDS|=set(re.findall(r'\w+',out)); hm.update(mac)
  HB={}; [HB.setdefault(x.name,[]).append(x.body) for _,x in hf]; left_=set(ctext.idle(HB,' '.join(WORDS),hm,())[0])
  placed_={n for d in COMPARED.values() for n in d}
  for h_,x in hf:
    if x.name not in left_: x.name in placed_ or HNAMED.append((h_,x.name)); continue
    if (key(h_),x.name) in NOTIN: NOTIN[(key(h_),x.name)]=1
    else: ABSENT.append(f'EXTRA    {x.name} in {h_.relative_to(R)}: an inline function of a header that nothing that is compared uses. tools/xbox/not-in-program.tsv must say so')
  # those that something names can still be dropped by the compiler: it is asked (tools/xbox/dropped.py)
  DEPS={f:json.loads(o.with_suffix('.dep').read_text())['deps'] for f,(o,log) in zip(files,built) if o.exists() and o.with_suffix('.dep').exists()}
  NODEP=[f for f,(o,log) in zip(files,built) if o.exists() and f not in DEPS]   # built, but its list of headers could not be kept: a header was missing or changed while it was compiled (another tool at work in the project?)
  for f in NODEP: ABSENT.append(f'AGAIN    {f.relative_to(R)}: its list of headers could not be kept in this run (a header was missing or changed while it was compiled), so nobody asked whether the compiler drops functions of it. Run the judge again when nothing else is at work')
  if A.flags=='/O2 /arch:SSE' and A.cl=='7.1': gone_,asked,untried=dropped.look(TREE,[f for f in files if f in DEPS],DEPS,COMPARED,extra,[k for k in NAMED if k[0] in DEPS],HNAMED)
  else: gone_,asked,untried=[k for k in KIND if KIND[k]=='dropped'],0,[]   # with other settings nobody knows
  for f,n in gone_:
    if KIND.get((f,n))=='dropped': NOTIN[(f,n)]=1
    else: ABSENT.append(f'EXTRA    {n} in {f}: something that is compared names it, but the compiler drops it with the call, so no byte of the program shows whether it is right. tools/xbox/not-in-program.tsv must say so (kind `dropped`)')
  if untried: print(f'REMARK   not asked whether the compiler drops them, because no trial compiles: '+', '.join(f'{n} ({f})' for f,n in untried))
HL=[x[3] for x in HL if x[2] or (x[0],x[1]) not in GOOD and (f'{x[0]:#010x}',x[1]) not in DONE]; hid=len(HL)
REM='REMARK   ' if A.files else ''   # with file names HIDDEN and EXTRA are remarks: who uses a function stands in the other files too, so only the run over the whole tree decides
if HL: print(*[REM+l for l in HL],sep='\n')
print(f'functions without an address line, checked where calls and tables of the game lead: {seen}, {hid} wrong'+(' as far as these files show it' if hid and A.files else ''))
if dl: print(*dl,sep='\n')
print(f'data: {dg} bytes of contents right (and {de} bytes of variables without a starting value, to which the game gives none either), {len(dl)} variables wrong, {du} with place not known'+(f'; {pict[0]} bytes of pictures in them were not compared, because the source does not give them: game data that is never source (tools/xbox/pictures.tsv)' if pict[0] else ''))
LOOK=[f'LOOK     {n} is at {x:#x} here ({w}), but tools/xbox/places.tsv has it at {was[n]:#x}: the wrong name stands here' for n,(x,w) in syms.items() if was.get(n,x)!=x] if LISTED.rows else [] if A.accept else ['LOOK     tools/xbox/places.tsv is not there, so the places of other files\' variables were not checked: git checkout tools/xbox/places.tsv brings it back']
if LOOK: print(*LOOK,sep='\n')
if A.files: [print(l) for l in sorted(set(LOOSE))]
if STRAY: print(*STRAY,sep='\n')
if ABSENT: print(*[REM+l for l in ABSENT],sep='\n')
if A.files and (HL or ABSENT): print('REMARK   these lines are no fault: the other files were not looked at. python3 -I tools/xbox/match.py over the whole tree decides')
if NOTIN: k_=collections.Counter(KIND[k] for k,v in NOTIN.items() if v); print(f'not in the program: {k_["function"]} functions of these files, {k_["inline"]} inline functions of headers, {k_["helper"]} helpers (unused_...: they only give a variable its place)'+(f' and {k_["dropped"]} functions that compared ones name and the compiler drops (tools/xbox/dropped.py)' if not A.files else '')+', listed with the reason in tools/xbox/not-in-program.tsv')
if not A.files: ABSENT+=[f'EXTRA    {n} of {f} stands in tools/xbox/not-in-program.tsv but is not such a function (any more)' for (f,n),k in NOTIN.items() if not k]; print(*[l for l in ABSENT if 'any more' in l],sep='\n',end='\n' if any('any more' in l for l in ABSENT) else '')
if not A.files:   # what do the files hold? k_: functions with a line, functions without one only, no function but variables (of these: no text but #include and #define), nothing
  k_=collections.Counter()
  for f in files:
    if per[f]: k_['line']+=1; continue
    T=f.read_text(errors='replace'); data_=any(k[0]==key(f) for k in ROOMS); bare_=not [l for l in ctext.quiet(T).split('\n') if l.strip() and not l.strip().startswith('#')]
    k_['other' if ctext.split(T)[0] else 'data' if data_ or not bare_ else 'none']+=1; k_['bare']+=data_ and bare_
  print(f'{len(files)} files: {k_["line"]} have functions with a // XBOX line, {k_["other"]} only functions without one; {k_["data"]+k_["none"]} hold no function: {k_["data"]} hold only variables ({k_["bare"]} of these have no text of their own but #include and #define: the headers bring the variables in), {k_["none"]} only an explanation')
if not A.files: (R/f'work/xbox/match-noplace{OTHER}.tsv').write_text(''.join('\t'.join(map(str,x))+'\n' for x in NOPLACE))
if not A.files and syms:
  with open(R/f'work/xbox/match-symbols{OTHER}.tsv','w') as f: f.write('address\tname\tfirst_seen\n'); [f.write(f'{x:08x}\t{n}\t{w}\n') for n,(x,w) in sorted(syms.items(),key=lambda t:t[1][0])]
named=True; broken=[(str(f.relative_to(R)),log) for f,(o,log) in zip(files,built) if not o.exists()]
if not A.files:   # is every name defined somewhere, and declared as what it is? The bytes do not show it
  if not broken:
    from defined import look,Obj   # tools/xbox/defined.py: tools/xbox stands first in sys.path
    named,L=look([(str(f.relative_to(R)),Obj(o)) for f,(o,log) in zip(files,built)],place=lambda n:syms.get(n,(None,))[0],root=TREE,deps={str(f.relative_to(R)):json.loads(o.with_suffix('.dep').read_text())['deps'] for f,(o,log) in zip(files,built) if o.with_suffix('.dep').exists()}); print(*L,sep='\n')
  else: named=False; print('names: not looked at, because a file does not compile')
lost=[]; done_=collections.Counter(DONE); LP=R/'tools/xbox/open.txt'
bad_=sorted((collections.Counter((f'{a:#010x}',n) for f in files for a,n in per[f])-done_).elements())   # what differs or is missing
faults=not X.right or broken or dl or filler or STRAY or LOOK or HL or ABSENT or not named or [x for x in bad_ if x not in OPEN]   # everything but the open functions and the lists themselves
if not A.files:   # nothing that matched before may vanish from the count, not even by losing its // XBOX line. Only --accept writes the lists: one that follows by itself guards nothing
  lst=R/'tools/xbox/matched.txt'; there=lst.exists(); before=collections.Counter(tuple(l.split()) for l in lst.read_text().splitlines() if l.strip()) if there else collections.Counter()
  gone=sorted((before-DONE).elements()); new=sorted((DONE-before).elements())   # counted: two files can have a function of the same name at the same address (merged), and the list has a line for each
  size=lambda a:len(rd(a,min([q for q in (int(x,16) for x,_ in [*DONE,*OPEN]) if q>a]+[0x172251])-a).rstrip(b'\xcc'))   # an open function: what the program has there, up to the next place
  gen={(g_[1],g_[2]) for g_ in (l.split('\t') for l in GEN.read_text().splitlines() if l.startswith('0x'))}
  ROWS={lists.Row('static' if n in PRIVATE[f] else 'function' if n in TEXTS.get(str(f.relative_to(R)),()) or (key(f),n) in gen else 'inline',a,PLACE.get(f'{a:#010x}') or size(a),key(f),n,'compiler' if (key(f),n) in gen else 'line') for f in files if f in PRIVATE for a,n in per[f]}
  ROWS|={lists.Row('static' if own else 'function' if n in TEXTS[rel] else 'inline',a,z,'xbox'+rel[len(here):],n,'xbox'+w[len(here):]) for a,z,rel,n,own,w in CALLED if ('xbox'+rel[len(here):],n) not in gen}
  held={(r.address,r.name) for r in ROWS}; ROWS|={lists.Row('name',x,'-','xbox'+n.split(' ')[0][len(here):] if ' ' in n else '-',n.split(' ')[-1],'xbox'+w[len(here):]) for n,(x,w) in syms.items() if (x,n.split(' ')[-1]) not in held}
  ROWS|={r._replace(kind='gone') for r in LISTED.rows if r.kind!='name' and r.address not in {q.address for q in ROWS}}
  look_=lambda L:{r[:5] for r in L}; sums=lists.headers(TREE); INSIDE={(key(f),n) for f,n in NAMED+HNAMED}; row_=lambda q:('inside',0,'-',*q); more=look_(ROWS)-look_(LISTED.rows)|{row_(q) for q in INSIDE-LISTED.inside}; less=look_(LISTED.rows)-look_(ROWS)|{row_(q) for q in LISTED.inside-INSIDE}; heads=sorted(k for k in sums.keys()|LISTED.headers.keys() if sums.get(k)!=LISTED.headers.get(k))
  if A.accept and faults: lost=[lst]; print('--accept: NOTHING WAS WRITTEN. The lists are only taken from a run in which nothing is wrong but the functions of tools/xbox/open.txt, and here is more: the lines above say what')
  elif A.accept:
    lst.write_text(''.join(f'{a} {n}\n' for a,n in sorted(DONE.elements()))); print(*[f'taken out of tools/xbox/matched.txt: {a} {n}' for a,n in gone],sep='\n',end='\n' if gone else '')
    print(f'tools/xbox/matched.txt: {sum(before.values())} functions before, {len(gone)} taken out, {len(new)} put in, {sum(DONE.values())} now')
    LP.write_text(''.join(f'{a} {n} {SUMS[(a,n)]}\n' for a,n in sorted(SUMS))); print(f'tools/xbox/open.txt: {len(SUMS)} functions that differ, {len(CHANGED)} with another checksum than before, {len(OPEN)-len(SUMS)} taken out'); CHANGED=[]
    lists.write(ROWS,sums,INSIDE); print(f'tools/xbox/places.tsv: {len(ROWS)} places, {len(INSIDE)} functions without one and {len(sums)} headers; {len(more)} lines new, {len(less)} gone, {len(heads)} headers with another text than before')
  elif not there:
    lost=[lst]; print('LOST     tools/xbox/matched.txt is not there. It lists the functions that matched before, and without it nobody sees when one of them is gone. git checkout tools/xbox/matched.txt brings it back; --accept makes a new one from what matches today')
  else:
    lost=gone+new; print(*[f'LOST     {a} {n}: it matched before (tools/xbox/matched.txt)' for a,n in gone],*[f'LIST     {a} {n} matches, but tools/xbox/matched.txt does not name it: if the function is new, --accept puts it in; if not, the list has lost it' for a,n in new],sep='\n',end='\n' if lost else '')
    if not faults and (more or less or heads): lost=lost+[1]; print(f'LIST     tools/xbox/places.tsv is older than this tree: {len(more)} places are not in it, {len(less)} of its own are not so any more, {len(heads)} headers have another text'+(f' ({", ".join(sorted({x[4] for x in more|less}|set(heads))[:6])})')+'. Nothing else is wrong, so --accept can write it')
if CHANGED: print(*CHANGED,sep='\n')
for f,log in broken[:20]: print(f'BUILD FAILED {f}: '+next((l.strip() for l in log.splitlines() if re.search(r'\berror\b',l)),' '.join(log.split())[-300:] or 'the compiler gave no object and said nothing'))
if len(broken)>20: print(f'BUILD FAILED ... and {len(broken)-20} more, all in the lines above')
if filler: print(f'{filler} of them only with meaningless declarations in front of the file (// TIE), so not as the source stands: '+', '.join(FILL))
if TIES: print(f'{len(TIES)} files have a tie: one of their functions (the first line // TIE names one, others can join it) comes out right only with a certain number of declarations in front of it, which nobody knows any more: '+', '.join(TIES)+'. Today '+(f'only with made-up declarations in front: {", ".join(NEED)}' if NEED else 'all match by their own text'))
noplace=sum(NONE.values())
own_=ok-len(NEED)
print(f'{ok} of {tot} functions with a place match, {sum(PLACE.values())} bytes at {len(PLACE)} places of the program (identical functions share a place); {noplace} more have no place yet (// XBOX none)'+f'; {own_} by their own text alone'+(f'; BUT {len(broken)} FILE{"S DO" if len(broken)>1 else " DOES"} NOT COMPILE (the lines BUILD FAILED above)' if broken else ''))
if not X.right: print(X.wrong)
sys.exit(ok!=tot or not X.right or bool(broken) or bool(dl) or bool(lost) or bool(filler) or bool(STRAY) or bool(LOOK) or bool(CHANGED) or not A.files and (bool(hid) or bool(ABSENT)) or not named)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
