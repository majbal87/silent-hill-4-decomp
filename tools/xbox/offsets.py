"""Are the offsets that stand in the comments of our structures the Xbox's?
Many fields say where they lie (`int enemy_near;  /* 394 ... */`) and many structures how large they are (`} X;  /* 0x400 bytes */`). The tree began as a copy
of the PC source, and on the Xbox a structure can be packed closer. The bytes do not show a wrong comment, so this tool asks the compiler for each of them.
Usage: python3 -I tools/xbox/offsets.py [--fix] [file ...]      without files: all of xbox/include and xbox/src. --fix writes the right number into the comment.
A field inside a named inner structure may be counted from the start of either structure. A structure without a name gets one in a copy of the file. Not looked at: classes, bit fields, structures that do not compile here
(named at the end). SH4_XBOX_TREE=<folder> looks at a copy of the tree. Exit status: 0 all right, 1 a wrong offset or size, 2 nothing was looked at."""
import sys,os,re,struct,subprocess,pathlib,concurrent.futures as cf
R=pathlib.Path(__file__).resolve().parent.parent.parent; X=(R/os.environ.get('SH4_XBOX_TREE','xbox')).resolve(); OUT=R/'build/xbox/offsets'; OUT.mkdir(parents=True,exist_ok=True)
FIX='--fix' in sys.argv; args=[a for a in sys.argv[1:] if a!='--fix']
def stop(why): print(why,file=sys.stderr); sys.exit(2)
if __name__=='__main__':
  if any(a in ('-h','--help') for a in args): print(__doc__); sys.exit(0)
  if not (X/'src').is_dir() or R not in X.parents: stop(f'{X}: a tree is a folder in this project with src and include in it')
  for a in args:
    if a[:1]=='-': stop(__doc__)
    if not pathlib.Path(a).is_file() or X not in pathlib.Path(a).resolve().parents or pathlib.Path(a).suffix not in ('.h','.c','.cpp'): stop(f'{a}: no .h, .c or .cpp file of {X}')
W=R/'toolchain/wibo/wibo'; CL=next(p for p in (R/'toolchain/msvc7.1/Bin').iterdir() if p.name.lower()=='cl.exe')
FIELD=re.compile(r'/\*\s*(0x)?([0-9a-f]{2,5})(?=[\s:.,;]|\*/)')
def clean(t):   # the text with comments and strings blanked, every character at its place
  return re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"',lambda m:re.sub(r'[^\n]',' ',m[0]),t,flags=re.S)
def close(c,i):
  d=0
  while i<len(c):
    d+=(c[i]=='{')-(c[i]=='}')
    if d==0: return i
    i+=1
  raise ValueError
def name(decl):   # the first name a declaration declares
  d=re.sub(r'\[[^\]]*\]','',decl).split(',')[0]; m=re.search(r'\(\s*(?:__\w+\s*)?\*\s*(\w+)',d)
  if m: return m[1]
  if ':' in d: return None
  m=re.search(r'(\w+)\s*$',d); return m[1] if m else None
def fields(t,c,a,b,path,out,outer):   # the declarations between two braces
  i=a
  while i<b:
    j=i
    while j<b and c[j] not in ';{': j+=1
    if j>=b: return
    head=c[i:j]
    if c[j]=='{':
      e=close(c,j); k=c.index(';',e); decl=c[e+1:k]; n=name(decl) if decl.strip() else None; ar='[0]' if '[' in decl else ''
      if not re.search(r'\benum\b',head): fields(t,c,j+1,e,path+([n+ar] if n else []),out,path if n else outer)
      if n: note(t,k,path+[n],out,outer)
      i=k+1; continue
    n=name(head)
    if n and head.strip() and not head.strip().startswith('#'): note(t,j,path+[n],out,outer)
    i=j+1
def note(t,semi,path,out,outer):
  eol=t.find('\n',semi); m=FIELD.search(t,semi,eol if eol>0 else len(t))
  if m and not t[semi+1:m.start()].strip(): out.append((path,outer,m.start(2),m.end(2)))
def structs(t):
  c=clean(t); res=[]
  for m in re.finditer(r'\b(typedef\s+)?struct\b\s*(\w+)?\s*\{',c):
    if c.count('{',0,m.start())!=c.count('}',0,m.start())+ext(c,m.start()): continue
    try: e=close(c,m.end()-1); k=c.index(';',e)
    except ValueError: continue
    tail=c[e+1:k]
    T=(name(tail) if m[1] and tail.strip() else None) or (('struct '+m[2]) if m[2] else None)
    if not T: T=f'UNNAMED@{m.end()-1}'      # neither tag nor typedef name (`static struct { ... } work;`): build() gives it one in a copy of the file
    out=[]; fields(t,c,m.end(),e,[],out,[]); eol=t.find('\n',k); s=re.compile(r'/\*\s*(0x[0-9a-f]+)( bytes)?').search(t,k,eol if eol>0 else len(t))
    if s and (t[k+1:s.start()].strip() or not s[2] and int(s[1],16)>=0x10000): s=None      # so large and without the word bytes: an address
    if out or s: res.append((T,out,(s.start(1),s.end(1)) if s else None))
  return res
def ext(c,i): return len(re.findall(r'extern\s*" *C *"\s*\{|extern\s+\{',c[:i]))   # an open extern "C" block is no structure around this one
def build(f,items,cpp,pre):
  t=None; un=sorted({int(T.split('@')[1]) for T,_ in items if T.startswith('UNNAMED@')},reverse=True)
  if un:
    t=f.read_text(errors='surrogateescape')
    for i in un: t=t[:i]+f' UNNAMED_{i} '+t[i:]
    items=[(T.replace('UNNAMED@','struct UNNAMED_'),q) for T,q in items]
  lines=[]
  for n,(T,path) in enumerate(items):
    lines.append(f'(unsigned)sizeof({T})' if path is None else f'(unsigned)&(({T} *)0)->{".".join(path)}')
  rel=f.relative_to(R); src=(''.join(f'#include "{p}"\n' for p in pre)+(t+'\n' if t is not None else f'#include "{f.name}"\n' if f.suffix=='.h' else f'#include "{rel}"\n'))
  src+='extern '+('"C" ' if cpp else '')+'unsigned offsets_asked[];\nunsigned offsets_asked[] = { 0x51f15eed, 0x0ff5e75a,\n'+',\n'.join(lines)+'\n};\n'
  s=OUT/(re.sub(r'\W','_',str(rel))+('.cpp' if cpp else '.c')); s.write_text(src,errors='surrogateescape'); o=s.with_suffix('.obj'); o.unlink(missing_ok=True)
  p=subprocess.run([W,CL,'/nologo','/c','/O2','/arch:SSE','/I.','/I'+str(f.parent.relative_to(R)),'/I'+str((X/'include').relative_to(R)),'/I'+str(CL.parent.parent.relative_to(R)/'Include'),'/Itoolchain/msvc7.0/Include',f'/Fo{o.relative_to(R)}',str(s.relative_to(R))],cwd=R,capture_output=True,text=True,errors='replace')
  if not o.exists(): return None,p.stdout+p.stderr
  b=o.read_bytes(); i=b.find(struct.pack('<II',0x51f15eed,0x0ff5e75a)); return struct.unpack_from(f'<{len(items)}I',b,i+8),''
def ask(f):
  t=f.read_text(errors='surrogateescape'); S=structs(t); good=[]; bad=[]
  if not S: return f,0,[],[]
  def tryall(S):
    items=[]
    for T,out,s in S:
      if s: items.append((T,None))
      for path,outer,_,_ in out:
        items.append((T,path))
        if outer!=[] or len(path)>1: items.append((T,path[:-1]))
    for cpp in ([True] if f.suffix=='.cpp' else [False,True] if f.suffix=='.h' else [False]):
      for pre in ([],['gamemain.h'],['pc_d3d.h'],['windows.h'],['xbox_dsound.h','xbox_d3d.h'],['pc_sound.h']) if f.suffix=='.h' else ([],):
        v,log=build(f,items,cpp,pre)
        if v is not None: return dict(zip([(T,tuple(p) if p is not None else None) for T,p in items],v)),''
    return None,log
  v,log=tryall(S); V={}
  if v is not None: V=v
  else:
    for s in S:
      v,l=tryall([s])
      if v is None: bad.append(f'{f.relative_to(R)}: {s[0]}: '+next((x.strip() for x in l.splitlines() if 'error' in x),'?'))
      else: V.update(v)
  wrong=[]; n=0
  for T,out,s in S:
    if s and (T,None) in V:
      n+=1; h=int(t[s[0]:s[1]],16)
      if h!=V[(T,None)]: wrong.append((s[0],s[1],T,'size',h,V[(T,None)],'0x'+format(V[(T,None)],'x')))
    for path,outer,a,b in out:
      if (T,tuple(path)) not in V: continue
      n+=1; h=int(t[a:b],16); w=V[(T,tuple(path))]; own=w-V[(T,tuple(path[:-1]))] if (T,tuple(path[:-1])) in V else w
      if h not in (w,own): wrong.append((a,b,T,'.'.join(path),h,w,format(w,f'0{b-a}x')))
  if FIX and wrong:
    for a,b,*_,new in sorted(wrong,reverse=True): t=t[:a]+new+t[b:]
    f.write_text(t,errors='surrogateescape')
  return f,n,wrong,bad
if __name__=='__main__':
  F=[pathlib.Path(a).resolve() for a in args] or sorted(p for d in ('include','src') for p in (X/d).rglob('*') if p.suffix in ('.h','.c','.cpp'))
  tot=w=0; B=[]
  with cf.ThreadPoolExecutor(3) as ex:
    for f,n,wrong,bad in ex.map(ask,F):
      tot+=n; w+=len(wrong); B+=bad
      for a,b,T,p,h,x,new in wrong: print(f'WRONG    {f.relative_to(R)} {T}.{p}: the comment says {h:#x}, the compiler {x:#x}')
  for b in B: print('NOT READ',b)
  print(f'{tot} offsets and sizes asked, {w} wrong'+(' and put right' if FIX and w else '')+f'; {len(B)} structures not read'); sys.exit(2 if not tot else w>0)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
