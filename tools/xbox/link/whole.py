"""An extra check: gives Microsoft's linker the WHOLE objects of all files, with nothing of the owner's program, and looks at what it makes of them. link/final.py cuts the objects into pieces and
puts each at its address itself, so it cannot see what this shows:
  names    which names stay undefined: they must be Microsoft's (tools/xbox/libnames.txt) and all of those; and whether a name is defined twice
  order    whether the functions of a file stand in the program's order: the linker takes them as the compiler wrote them. tools/xbox/order.tsv lists the files where they do not, today;
           any other is a fault. (The bytes of each function are right there too. Another order says that the developers' text had its functions, or the calls between them, in another order)
  distance how many neighbours, two functions that follow each other in the program, lie as far from each other in this link
The files are given to the linker in the order of the program's addresses. It drops what nothing uses and makes identical functions one, as the game's linker did (/OPT:REF, /OPT:ICF);
places that several functions share, and the copies of inline functions, are left out of the comparison: which of them stays is the linker's own affair. The result is no program that could run: Microsoft's library is missing.
Usage: python3 -I tools/xbox/link/whole.py [-v] [--write]      after link/final.py, whose objects it takes. If the source or a header has changed since, it stops. -v: the first functions that stand otherwise, for each file; --write: writes order.tsv
SH4_XBOX_TREE=<folder> looks at a copy of the tree, as in final.py. Writes work/xbox/link/whole. Exit status: 0 as described above. 1 not so. 2 nothing was linked."""
import sys, os, re, shutil, struct, hashlib, subprocess, pathlib, collections
if any(a in ('-h', '--help') for a in sys.argv[1:]): sys.exit(__doc__)
R = pathlib.Path(__file__).resolve().parent.parent.parent.parent
for p in ('tools/link', 'tools/xbox'): sys.path.insert(0, str(R / p))
from coff import Obj, plain
TREE = (R / os.environ.get('SH4_XBOX_TREE', 'xbox')).resolve(); OTHER = '' if TREE == R / 'xbox' else '-' + re.sub(r'[^A-Za-z0-9]+', '-', TREE.name)
OBJ = R / f'build/xbox/link{OTHER}'; D = R / f'work/xbox/link{OTHER}/whole'; LIST = R / 'tools/xbox/order.tsv'; bad = []
LINE = re.compile(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\('); files = sorted([*(TREE / 'src').rglob('*.c'), *(TREE / 'src').rglob('*.cpp')]); at = {}; who = collections.Counter()
for f in files:
    rel = f.relative_to(TREE).as_posix(); at[rel] = {n: int(a, 16) for a, _, n in LINE.findall(f.read_text(errors='replace'))}
for l in (R / 'tools/xbox/generated.tsv').read_text().splitlines():
    if l.startswith('0x'): q = l.split('\t'); at.get(q[1][5:], {}).update({q[2]: int(q[0], 16)}) if int(q[0], 16) < 0x172251 else None
for d in at.values(): who.update(d.values())
own = {rel: {n: a for n, a in d.items() if who[a] == 1} for rel, d in at.items()}      # the functions with a place of their own
data = {}                          # files without a function: by their block of variables
for l in (R / 'tools/xbox/rooms.tsv').read_text().splitlines():
    if l.startswith('xbox/') and '\t.data\t' in l: q = l.split('\t'); data[q[0][5:]] = int(q[2], 16)
order = sorted(at, key=lambda rel: (data.get(rel, 1 << 31), min(own[rel].values(), default=1 << 31)))      # .data has a block of nearly every file; the files of code alone go in by their first function
place = lambda rel: min(own[rel].values(), default=None); coded = sorted((rel for rel in at if place(rel)), key=place); rest = [rel for rel in order if not place(rel)]
src = coded + rest; shutil.rmtree(D, ignore_errors=True); D.mkdir(parents=True); miss = [rel for rel in src if not (OBJ / rel).with_suffix('.obj').exists()]
if miss: print(f'{len(miss)} files have no object (first {miss[0]}): run tools/xbox/link/final.py before', file=sys.stderr); sys.exit(2)
HEADERS = hashlib.sha1(b''.join(p.relative_to(TREE).as_posix().encode() + b'\0' + p.read_bytes() for d in ('include', 'src') for p in sorted((TREE / d).rglob('*.h')))).hexdigest()
def key(c): m = re.search(r'^// FLAGS (.*)', c.read_text(errors='replace'), re.M); return hashlib.sha1('|'.join([HEADERS, '0', '/O2', '/arch:SSE', *(m[1].split() if m else [])]).encode() + c.read_bytes()).hexdigest()      # as link/final.py writes it beside each object
old = [rel for rel in src if not (k := (OBJ / rel).with_suffix('.key')).exists() or k.read_text() != key(TREE / rel)]
if old: print(f'{len(old)} files or their headers have changed since tools/xbox/link/final.py built them (first {old[0]}): run it before', file=sys.stderr); sys.exit(2)
for i, rel in enumerate(src): shutil.copyfile((OBJ / rel).with_suffix('.obj'), D / f'f{i:03d}.obj')
W = R / 'toolchain/wibo/wibo'; L = next(p for p in (R / 'toolchain/msvc7.1/Bin').iterdir() if p.name.lower() == 'link.exe')
(D / 'link.rsp').write_text('\n'.join(['/NOLOGO', '/SUBSYSTEM:XBOX', '/FIXED:NO', '/NODEFAULTLIB', '/INCREMENTAL:NO', '/OPT:REF', '/OPT:ICF', '/ENTRY:main', '/FORCE:UNRESOLVED', '/MAP:out.map', '/OUT:out.exe'] + [f'f{i:03d}.obj' for i in range(len(src))]) + '\n')
p = subprocess.run([str(W), str(L), '@link.rsp'], cwd=D, capture_output=True, text=True, errors='replace'); said = p.stdout + p.stderr; (D / 'said.txt').write_text(said)
if not (D / 'out.map').exists(): print('the linker made nothing: ' + said[:1500]); sys.exit(2)
# ---- names
open_ = collections.defaultdict(set)
for l in said.split('\n'):
    m = re.match(r'f(\d+)\.obj : error LNK20(?:01|19): unresolved external symbol (?:"[^"]*" \()?([^\s)]+)', l)
    if m: open_[m[2]].add(src[int(m[1])])
    elif re.search(r'LNK(2005|4006|4088|1169)', l) and not re.search('LNK4088', l): bad.append('the linker: ' + re.sub(r'f(\d+)\.obj', lambda m: src[int(m[1])], l.strip())[:300])
lib = {l.split('\t')[0] for l in (R / 'tools/xbox/libnames.txt').read_text().splitlines() if l and l[0] != '#'}
for n in sorted(open_.keys() - lib): bad.append(f'{plain(n)} is defined nowhere and is no name of Microsoft\'s: used in {", ".join(sorted(open_[n])[:4])}')
print(f'whole link: {len(src)} objects; {len(open_)} names stay undefined, {len(open_.keys() & lib)} of them Microsoft\'s (tools/xbox/libnames.txt has {len(lib)}' + (f'; not asked for by what the linker kept: {", ".join(sorted(map(plain, lib - open_.keys()))[:8])}' if lib - open_.keys() else '') + ')')
# ---- order and distance, from the linker's map
ours = collections.defaultdict(dict); M = [(src[int(m[4])], plain(m[2]), int(m[1], 16), m[3]) for m in re.finditer(r'^ 0001:([0-9a-f]{8})\s+(\S+)\s+[0-9a-f]{8} f ([i ]?)\s*f(\d+)\.obj', (D / 'out.map').read_text(errors='replace'), re.M)]
folded = collections.Counter(q[2] for q in {(f, n, a) for f, n, a, _ in M})      # made one with an identical function: at the other's place, wherever that is
for f, n, a, inline in M:
    if folded[a] == 1 and inline != 'i': ours[f].setdefault(n, a)      # of an inline function of a header the linker keeps the first file's copy
turned = {}; near = same = n = 0; gone = []; S = []
for rel in coded:
    P = sorted((a, f) for f, a in own[rel].items()); have = [(a, f, ours[rel][f]) for a, f in P if f in ours[rel]]; n += len(have); gone += [f'{f} ({rel})' for a, f in P if f not in ours[rel]]; S += [(a, o) for a, f, o in have]
    # the order in the file: by the pieces of the object, which the linker lays one behind the other (so it holds also for the functions that this link left out)
    o_ = Obj((OBJ / rel).with_suffix('.obj')); seq = [(own[rel][plain(y.name)], plain(y.name)) for x in o_.sections if x.flags & 0x20 for y in o_.syms_in(x.num) if y.type == 0x20 and plain(y.name) in own[rel]]
    back = [f for (a, f), (a2, _) in zip(seq, seq[1:]) if a2 < a]      # its follower in our object stands in front of it in the program
    if back: turned[rel] = back
S.sort()
for (a, o), (a2, o2) in zip(S, S[1:]): near += 1; same += a2 - a == o2 - o
print(f'functions with a place of their own: {n} in this link' + (f', {len(gone)} left out: dropped, because nothing the linker kept uses them, made one with another, or inline functions of a header ({", ".join(gone[:3])}{" ..." if len(gone) > 3 else ""})' if gone else '') + f'; {same} of {near} neighbours at the program\'s distance ({100 * same / max(near, 1):.1f}%)')
known = {l.split('\t')[0][5:]: int(l.split('\t')[1]) for l in LIST.read_text().splitlines() if l.startswith('xbox/')} if LIST.exists() else {}
if '--write' in sys.argv and not OTHER:
    LIST.write_text('# Files whose functions the compiler writes in another order than the program has them. The bytes of each function are right; tools/xbox/link/final.py puts each at its place, so it does\n# not see the order. Made by tools/xbox/link/whole.py --write, which reports every other file. breaks: how often the next function of our object stands in front of it in the program.\n# file\tbreaks\tthe functions with such a follower\n'
                    + ''.join(f'xbox/{rel}\t{len(v)}\t{" ".join(v[:12])}{" ..." if len(v) > 12 else ""}\n' for rel, v in sorted(turned.items()))); known = {rel: len(v) for rel, v in turned.items()}
print(f'order: in {len(coded) - len(turned)} of {len(coded)} files the functions stand as in the program, in {len(turned)} they do not; {len(turned.keys() & known.keys())} of these are on the list tools/xbox/order.tsv')
for rel in sorted(turned):
    if rel not in known or len(turned[rel]) > known[rel]: bad.append(f'{rel}: the functions come out in another order than in the program, {"more than" if rel in known else "and"} tools/xbox/order.tsv {"says" if rel in known else "does not have it"}: {", ".join(turned[rel][:5])} ha{"s" if len(turned[rel]) == 1 else "ve"} a follower that stands in front of it in the program')
    if '-v' in sys.argv: print(f'  {rel}: {", ".join(turned[rel][:6])}')
for rel in sorted(known.keys() - turned.keys()): bad.append(f'{rel} is on the list tools/xbox/order.tsv, but its functions come out in the program\'s order (now)')
for x in bad: print('WRONG  ' + x)
print('no fault' if not bad else f'{len(bad)} faults'); sys.exit(bool(bad))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
