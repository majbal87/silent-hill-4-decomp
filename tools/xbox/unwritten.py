"""What covers the game's code in the Xbox program (0x11000 to 0x172251), to the byte? The Xbox twin of tools/unwritten.py.
Run tools/xbox/link/final.py first: this reads its list of our pieces (work/xbox/link/pieces.tsv), and the // XBOX lines of the tree.
Every byte of the range is one of these:
  ours      in a function of our objects whose bytes are the program's (final.py linked it at that place)
  open      in a function that has a // XBOX line but no bytes of ours yet (the judge calls it DIFFERENT, or it does not compile that way). It reaches from its
            line to the last byte before the filler in front of the next beginning, whoever knows that beginning: a piece of ours, a line, Ghidra's list
  filler    CC between the end of a function and the next 16-byte line
  unwritten everything else: nobody's. Listed one by one with what Ghidra and tools/xbox/starts.py know of the place
Usage: python3 -I tools/xbox/unwritten.py [-v]      -v lists the open functions too. SH4_XBOX_TREE=<folder> looks at a copy of the tree, as in final.py
Exit status: 0 nothing is unwritten. 1 something is. 2 nothing was looked at."""
import sys, os, re, csv, bisect, pathlib
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
from xbe import Xbe
import starts
LO, HI = 0x11000, 0x172251      # HI: Microsoft's library code begins (tools/xbox/link/final.py, GAME_END)
rows = lambda p: list(csv.DictReader(open(p), delimiter='\t', quoting=csv.QUOTE_NONE)) if p.exists() else []
if any(a in ('-h', '--help') for a in sys.argv[1:]): print(__doc__); sys.exit(0)
TREE = (R / os.environ.get('SH4_XBOX_TREE', 'xbox')).resolve(); P = R / f'work/xbox/link{"" if TREE == R / "xbox" else "-" + re.sub(r"[^A-Za-z0-9]+", "-", TREE.name)}/pieces.tsv'
def stop(why): print(why, file=sys.stderr); sys.exit(2)
if sys.argv[1:] not in ([], ['-v']): stop(__doc__)
if not (TREE / 'src').is_dir() or R not in TREE.parents: stop(f'{TREE}: a tree is a folder in this project with src and include in it')
if not P.exists(): stop(f'{P.relative_to(R)} is not there: python3 -I tools/xbox/link/final.py makes it')
ours = sorted((int(r['address'], 16), int(r['bytes']), r['name'], r['file']) for r in rows(P) if r['part'] == '.text' and int(r['address'], 16) < HI)      # four small functions of the game stand behind Microsoft's code (tools/xbox/generated.tsv): not in this range
lines = {}                      # address -> [(name, file)]
for f in sorted([*(TREE / 'src').rglob('*.c'), *(TREE / 'src').rglob('*.cpp')]):
    for a, n in re.findall(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?([\w:~]+)\s*\(', f.read_text(errors='replace')): lines.setdefault(int(a, 16), []).append((n, str(f.relative_to(R))))
gh = {int(r['address'], 16): r for r in rows(R / 'work/xbox/ghidra/functions.tsv')}; st = starts.table()['how']
code = Xbe().rd(LO, HI - LO); what = bytearray(HI - LO)      # 0 not said, 1 ours, 2 open, 3 filler
for a, n, _, _ in ours:
    i = a - LO
    if any(what[i:i + n]): print(f'NOTE two pieces of ours share bytes at {a:#x}')
    what[i:i + n] = b'\1' * n
GA = sorted(gh)
def inside(a):                  # a byte CC in the middle of an instruction looks like filler to starts.py: no beginning where Ghidra has a function going on
    k = bisect.bisect_left(GA, a) - 1; return k >= 0 and a < GA[k] + int(gh[GA[k]]['size'])
begin = sorted({a for a, *_ in ours} | set(lines) | {a for a in gh if LO <= a < HI} | {a for a in st if LO <= a < HI and a % 16 == 0 and 'filler' in st[a] and not inside(a)})
OPEN = []; BAD = []
i = 0
while i < len(what):
    if what[i]: i += 1; continue
    j = i
    while j < len(what) and not what[j]: j += 1
    a, b = LO + i, LO + j; cuts = [a] + [x for x in begin if a < x < b] + [b]
    for c, d in zip(cuts, cuts[1:]):
        g = code[c - LO:d - LO]; n = len(g.rstrip(b"\xcc")); kind = 3
        if n and c in lines: kind = 2; OPEN.append((c, n, lines[c]))
        elif n: kind = 0; BAD.append((c, n))
        what[c - LO:c - LO + n] = bytes([kind]) * n
        if d % 16 and d != HI and n < len(g): print(f'NOTE the filler at {c + n:#x} does not end on a 16-byte line but at {d:#x}')
        what[c - LO + n:d - LO] = b'\3' * (d - c - n)
    i = j
c = [what.count(bytes([k])) for k in range(4)]; tot = len(what)
print(f'the game\'s code, {LO:#x} to {HI:#x}: {tot} bytes')
print(f'  ours       {c[1]:8}  in {len(ours)} functions ({100 * c[1] / tot:.2f}%)')
print(f'  open       {c[2]:8}  in {len(OPEN)} functions that have a place but do not match yet')
print(f'  filler     {c[3]:8}  (CC)')
print(f'  unwritten  {c[0]:8}  in {len(BAD)} stretches')
if '-v' in sys.argv:
    for a, n, L in OPEN: print(f'OPEN      {a:#010x} {n:5} bytes  {", ".join(x[0] for x in L)}  {L[0][1]}')
A = [a for a, *_ in ours]
for a, n in BAD:
    k = bisect.bisect_right(A, a) - 1; g = gh.get(a)
    print(f'UNWRITTEN {a:#010x} {n:5} bytes  behind {ours[k][2] if k >= 0 else "nothing"} ({ours[k][3] if k >= 0 else ""}), before {ours[k + 1][2] if k + 1 < len(ours) else "the libraries"}; '
          + (f'Ghidra: {g["name"]}, {g["callers"]} callers' if g else 'Ghidra has no function here') + f'; starts.py: {" ".join(sorted(st[a])) if a in st else "no beginning"}')
sys.exit(1 if BAD else 0)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
