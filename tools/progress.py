"""How far the decompilation is, in functions and in bytes of the game's code. Usage: python3 -I tools/progress.py [saved output of match.py]
Runs the full check first (tools/match.py), and for the two C++ files with functions made from templates tools/prove_templates.py; writes
docs/progress.md. The game's code is every byte from 0x401000 to the libraries (0x575de0) that is not padding between functions."""
import subprocess,sys,re,pathlib,collections
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('toolchain','work/sh4.exe')
from our_names import Source, source_files, word, group, ident, without_comments
R=pathlib.Path(__file__).resolve().parent.parent; LO,HI=0x401000,0x575de0
run=lambda *a:subprocess.run([sys.executable,'-I',*a],cwd=R,stdout=subprocess.PIPE,text=True).stdout
o=pathlib.Path(sys.argv[1]).read_text() if len(sys.argv)>1 else run('tools/match.py')
exe=(R/'work/sh4.exe').read_bytes(); code=exe[LO-0x401000+512:HI-0x401000+512]
lines=re.findall(r'^(MATCH|DIFFERENT) +0x([0-9a-f]{8}) (\S+) (\d+) bytes.*',o,re.M); missing=re.findall(r'^(?:MISSING|BUILD FAILED|DATA|HIDDEN|LOST|LIST|NAMES).*',o,re.M)
if not lines: sys.exit('match.py gave no result:\n'+o[-600:])
at={}   # address -> (bytes, right in one of the files that claim it)
for k,a,n,z in lines: a=int(a,16); was=at.get(a,(0,False)); at[a]=(max(was[0],int(z)),was[1] or k=='MATCH')
# functions made from templates, and those the compiler writes itself: no // PC line can stand for them
tmpl={}; bad=[]
for f in ('src/pc/resource_cache.cpp','src/pc/movie_graph.cpp'):
  q=run('tools/prove_templates.py',f,'-v'); last=q.rstrip().split('\n')[-1]
  if last!='PROVEN': bad.append(f'{f}: templates {last}'); continue
  for a,z in re.findall(r'^\s+([0-9a-f]{8})\s+(\d+) \S',q[q.index('functions:'):].split('tables and texts')[0],re.M):
    a=int(a,16)
    if LO<=a<HI and a not in at: tmpl[a]=int(z)
m=re.search(r'^\d+ of them are ties:.*: (.*)$',o,re.M); ties=m[1].split(', ') if m else []   # they count as open: docs/open-functions.md
inf=collections.defaultdict(int)   # functions compared with bytes that were put back by inference
for l in (R/'tools/hand-edits.tsv').read_text().splitlines():
  c=l.split('\t')
  if l.startswith('0x') and c[3]=='inferred' and int(c[0],16)<HI: a=max(x for x in at if x<=int(c[0],16)); inf[a]+=len(c[1])//2
name={int(a,16):n for _,a,n,_ in lines}
def cover(A):   # bytes of the game's code inside these functions; what lies behind a function up to the next one's start and is padding does not count
  m=bytearray(HI-LO)
  for a,z in A.items():
    if LO<=a<HI: m[a-LO:a-LO+z]=b'\1'*len(m[a-LO:a-LO+z])
  return m
ours=cover({**{a:z for a,(z,_) in at.items()},**tmpl}); right=cover({**{a:z for a,(z,g) in at.items() if g},**tmpl})
import itertools
gap=0; i=0; gaps=[]
for k,g in itertools.groupby(range(HI-LO),key=lambda i:ours[i]):
  g=list(g)
  if not k and (b:=code[g[0]:g[-1]+1].strip(b'\x90\xcc')): gap+=len(b); gaps.append((LO+g[0]+len(code[g[0]:g[-1]+1])-len(code[g[0]:g[-1]+1].lstrip(b'\x90\xcc')),len(b)))
# functions of src/ that are not in the program: what uses what is read from the source (tools/our_names.py takes it apart)
def words(ks):
    for x in ks:
        if group(x): yield from words(x.k)
        elif ident(x): yield x[0]
class Uses(Source):
    """what each function of a file mentions, and what stands outside functions: the values of variables, macros"""
    def __init__(s, path):
        s.uses = {}; s.top = set(); s.last = None; s.deep = 0; s.macro = {}
        super().__init__(path)
        t = re.sub(r'\\[ \t]*\n', ' ', without_comments(path.read_text(errors='replace')))
        for m in re.finditer(r'^[ \t]*#[ \t]*define[ \t]+(\w+)([^\n]*)', t, re.M): s.macro.setdefault(m[1], set()).update(re.findall(r'[A-Za-z_]\w*', m[2]))
    def statement(s, d, owner, where, has_body):
        n = len(s.out); super().statement(d, owner, where, has_body)
        if has_body: s.last = next((x.name for x in s.out[n:] if x.kind == 'function'), '')
        elif where == 'file':
            i = next((i for i, x in enumerate(d) if word(x) == '='), None)
            if i is not None: s.top |= set(words(d[i:]))
    def block(s, ks, owner, where):
        if where == 'file':
            for a, b in zip(ks, ks[1:]):
                if ident(a) and word(a).isupper() and group(b, '('): s.top |= set(words(b.k))      # a line of a table that is written with macros
        super().block(ks, owner, where)
    def body(s, ks):
        if s.deep == 0: s.uses.setdefault(s.last or '?', set()).update(words(ks))
        s.deep += 1; super().body(ks); s.deep -= 1
def not_in_program(placed):
    """[(file, name)] of the functions in src/ that have no // PC line and that nothing in the program uses: no function that is there, no table, no macro that one of these uses. placed: the names with such a line"""
    F = {str(p.relative_to(R)): Uses(p) for p in source_files()}; own = {}; where = collections.defaultdict(list)
    macro = collections.defaultdict(set)
    for f, s in F.items():
        for n, w in s.macro.items(): macro[n] |= w
        for x in s.out:
            if x.kind == 'function' and x.how in ('body', 'method', 'static') and x.name in s.uses: where[x.name].append(f)
    done = set(); todo = []; seen = set()
    def use(w, f):
        if w in macro and w not in seen: seen.add(w); [use(x, f) for x in list(macro[w])]
        L = [f] if f in where.get(w, ()) else where.get(w, ())
        for g in L:
            if (g, w) not in done: done.add((g, w)); todo.append((g, w))
    for f, s in F.items():
        for w in s.top: use(w, f)
        for n in s.uses:
            if n in placed or n == '?' or '::' in n: done.add((f, n)); todo.append((f, n))
    while todo:
        f, n = todo.pop()
        for w in F[f].uses.get(n, ()): use(w, f)
    return sorted((f, n) for n, fs in where.items() for f in fs if (f, n) not in done and f.startswith('src/') and not f.endswith('.h'))
left=not_in_program({n for _,_,n,_ in lines}); ours_only=[n for _,n in left if n.startswith('unused_')]
# functions with inline assembly in their own text. A macro or an inline function with a few instructions (sgSqrt, ftoi) is no function of the program: named, not counted
asm=[]; small=set(); size={(int(a,16),n):int(z) for _,a,n,z in lines}
for f in sorted([*(R/'src').rglob('*.c'),*(R/'src').rglob('*.cpp'),*(R/'include').rglob('*.h')]):
  s=f.read_text(errors='replace')
  if '__asm' not in s: continue
  s=re.sub(r'/\*.*?\*/',lambda m:re.sub(r'[^\n]',' ',m[0]),s,flags=re.S)
  small|=set(re.findall(r'^#define (\w+)\([^\n]*__asm',s,re.M))|{n for n,b in re.findall(r'^static __(?:force)?inline [^\n(]*?(\w+)\([^\n]*\)(.*?\}[ \t]*$)',s,re.M|re.S) if '__asm' in b}
  for m in re.finditer(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?([\w:~]+)\s*\(',s):
    i=j=s.index('{',m.end()); d=0
    while True:      # to the brace that closes the function
      d+=(s[j]=='{')-(s[j]=='}'); j+=1
      if not d or j==len(s): break
    if '__asm' in s[i:j] and (int(m[1],16),m[2]) in size: asm.append((int(m[1],16),size[int(m[1],16),m[2]]))
written={int(c[2],16):f'{c[3].split(";")[0]}; it comes from {c[0]}' for c in (l.split('\t') for l in (R/'tools/link/known.tsv').read_text().splitlines()) if len(c)>3 and c[2].startswith('0x')}   # what the compiler adds by itself: final.py compares it
bythe=[q for q in gaps if q[0] in written]; gaps=[q for q in gaps if q[0] not in written]; gap_=lambda G:sum(n for _,n in G)
T=sum(ours)+gap; pct=lambda n:'99.99%' if n<T and f'{n/T:.2%}'=='100.00%' else f'{n/T:.2%}'; good=sum(g for _,g in at.values()); openf=[(a,n,z) for k,a,n,z in lines if k!='MATCH']
row=lambda *c:'| '+' | '.join(map(str,c))+' |'
t=f'''# Progress

Made by `tools/progress.py` from the output of `tools/match.py`. The game's code is every byte from {LO:#x} to the libraries at {HI:#x} except the padding
between functions: {T:,} bytes.

| | Places in the program | Bytes | Share of the code |
|---|---|---|---|
| In the source, with a `// PC` line | {len(at):,} | {sum(cover({a:z for a,(z,_) in at.items()})):,} | {pct(sum(cover({a:z for a,(z,_) in at.items()})))} |
| of these: every byte and link right | {good:,} | {sum(cover({a:z for a,(z,g) in at.items() if g})):,} | {pct(sum(cover({a:z for a,(z,g) in at.items() if g})))} |
| Made by the compiler from templates (two C++ files), right | {len(tmpl):,} | {sum(tmpl.values()):,} | {pct(sum(tmpl.values()))} |
| **Right, together** | {good+len(tmpl):,} | {sum(right):,} | {pct(sum(right))} |
{row('Written by the compiler itself, compared by `tools/link/final.py` ('+'; '.join(f'{x:#x}, {written[x]}' for x,_ in bythe)+')',len(bythe),f'{gap_(bythe):,}',pct(gap_(bythe)))+chr(10) if bythe else ''}{row('In no function of ours ('+', '.join(f'{x:#x}' for x,_ in gaps)+')',len(gaps),f'{gap_(gaps):,}',pct(gap_(gaps)))+chr(10) if gaps else ''}
**Places and functions.** The linker keeps one copy of functions with the same code, so {len(lines):,} functions of the source stand at {len(at):,} places. `match.py` counts
functions: {sum(k=='MATCH' for k,*_ in lines):,} of {len(lines):,}.

**Not counted here:** {len(left)-len(ours_only)} functions in `src/` that are not in the program, because nothing there uses them. Most are the prototype's, and several are here because they hold
a variable, a table or a number that the program has. {len(ours_only)} more, named `unused_...`, are ours and only keep a variable in its place. No check proves any of them.

**Assembly.** {len(asm)} small functions ({sum(z for _,z in asm):,} bytes, {pct(sum(z for _,z in asm))} of the game's code) are inline assembly, most likely as in the original.
Not counted: the inline functions and macros of a few instructions each that other functions use ({', '.join(sorted(small))}).

Among the right ones, not proven like the rest:
- ties, whose bytes depend on how many declarations the headers in front of them hold and not on their own text; match.py builds them with filler in front, and they count as
  open (docs/open-functions.md): {', '.join(ties) or 'none'}. Without them match.py counts {sum(k=='MATCH' for k,*_ in lines)-sum(k=='MATCH' and n in ties for k,_,n,_ in lines):,} functions that are right by their own text alone.
- compared with bytes that somebody changed after Konami and that we put back by inference, not knowledge (docs/hand-edits.md): {', '.join(f'{name[a]} ({n} of {at[a][0]} bytes)' for a,n in sorted(inf.items()))}.

## Not right yet

'''+(''.join(f'- 0x{a} {n}, {z} bytes: '+re.sub(r'^\d+ bytes, \d+ links ?','',next(l for l in o.split('\n') if l.startswith('DIFFERENT') and n in l.split()).split(n+' ',1)[1]).strip()+'\n' for a,n,z in openf) or (f'Nothing but the {len(ties)} ties above, which count as open.\n' if ties else 'Nothing.\n'))+''.join(f'- {x}\n' for x in missing+bad)+'\nWhat is known about the open functions: docs/open-functions.md.\n'
(R/'docs/progress.md').write_text(t); print(t); [print(f'in no function: {a:#x}, {n} bytes') for a,n in gaps]
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
