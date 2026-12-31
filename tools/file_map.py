"""Which stretch of the program's code came from which source file. Read off the // PC lines of our sources, nothing else.
Usage: python3 -I tools/file_map.py    writes docs/file-map.md
The linker puts each file's functions together, one file after the other. An address that several files claim is a function the linker merged
and says nothing about its place; of the others, a file's stretch is the longest unbroken run (a header's inline function stands with the first
file that used it, so a file can have one far away). A stretch ends where the next file's begins."""
import re,collections,itertools,pathlib,sys
R=pathlib.Path(__file__).resolve().parent.parent; END=0x575de0   # the first byte of the libraries
A={}; claim=collections.defaultdict(set)
for f in sorted([*(R/'src').rglob('*.c'),*(R/'src').rglob('*.cpp')]):
  A[f]=[int(x,16) for x in re.findall(r'^//\s*PC(?:-EDITED|T)? (0x[0-9a-fA-F]+)',f.read_text(errors='replace'),re.M)]
  for a in A[f]: claim[a].add(f)
own=sorted((a,next(iter(c))) for a,c in claim.items() if len(c)==1); runs=[(f,[a for a,_ in g]) for f,g in itertools.groupby(own,key=lambda t:t[1])]
best={}
for f,g in runs:
  if len(g)>len(best.get(f,[])): best[f]=g
order=sorted(best,key=lambda f:best[f][0]); first={f:best[f][0] for f in order}
none=[f for f in A if not A[f]]; merged=[f for f in A if A[f] and f not in best]
L=[]; far=[]
for f,n in zip(order,[first[x] for x in order[1:]]+[END]):
  a=first[f]; here=sorted({x for x in A[f] if a<=x<n}); L.append(f"| {f.relative_to(R/'src')} | {a:08x} | {n:08x} | {len(here)} | {n-a:,} |")
  far+=[(f,x) for x in A[f] if not a<=x<n and len(claim[x])==1]
rel=lambda f:str(f.relative_to(R/'src'))
t=f"""# Which part of the program's code came from which source file

Made by `tools/file_map.py` from the `// PC` lines of the sources. {len(order)} files have a stretch of code of their own; each ends where the next begins, padding
included. The code before {order and f'{first[order[0]]:08x}'}: {', '.join(map(rel,merged)) or 'none'}. From {END:08x} on: the libraries (docs/final-link.md, "The libraries").
{len(none)} files have no `// PC` line and are not listed: tables only, or only functions the linker merged or removed. Where every file's constants and
variables stand: `work/link/order.tsv`, after `python3 -I tools/link/image.py`.

| File in src/ | From | To | Functions | Bytes |
|---|---|---|---|---|
"""+'\n'.join(L)+'\n'
if far: t+='\nFunctions of a file that stand outside its stretch (the kept copy of a merged or inline function):\n\n'+''.join(f'- {x:08x} {rel(f)}\n' for f,x in sorted(far,key=lambda t:t[1]))
(R/'docs/file-map.md').write_text(t); print(len(order),'files placed,',len(none),'without a // PC line,',len(merged),'with merged functions only,',len(far),'functions elsewhere')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
