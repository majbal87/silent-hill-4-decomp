"""Which functions of the Xbox tree does the Xbox program really use, and which stand in it with nothing that leads to them?
Run tools/xbox/link/final.py first: this reads its lists (work/xbox/link/pieces.tsv, links.tsv, variables.tsv).
Who refers to a function is known from two sources:
  our pieces    every link of a function or table of ours whose bytes are the program's: a call, a jump, an address taken in code or held in a table. Exact.
  the rest      the bytes of the program that no piece of ours covers (functions that do not match yet, the game's few carried variables, Microsoft's code and data,
                the headers): every place where a call or jump (E8, E9, 0F 8x) leads to the function's first byte or where its address stands, at any offset. A
                number that happens to be equal would count as well; with a few thousand addresses and 1 MB of bytes that is one place by chance or none.
A link of a function to itself does not count.
Then the whole is walked from what surely runs, Microsoft's code and data (the start-up code calls main) and the headers: a function is `reached` when something reached leads to
it. A table is reached when something reached points into it; a scene list (scene_obj_data_*.c) is one table, though every entry is a variable of its own. What only unreached things lead to is not reached either; it is listed apart, with its users.
Last, by name: a function whose place is used, but which none of our objects names (UNNAMED). The linker made identical functions one, so a place can be used by the one name and
not by the other; such a line may stand above a function that the program does not have.
Usage: python3 -I tools/xbox/reached.py [name or address ...]      without a name: the count and the two lists. With one: every reference to that function
Writes work/xbox/reached.tsv (every function with a place: address, names, file, how many calls, jumps and addresses lead to it, from where, and what it is)."""
import sys, re, csv, struct, bisect, pathlib, collections
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
from xbe import Xbe
from known import only_xbox; only_xbox()
L = R / 'work/xbox/link'; rows = lambda p: list(csv.DictReader(open(p), delimiter='\t', quoting=csv.QUOTE_NONE))
for f in ('pieces.tsv', 'links.tsv', 'variables.tsv'):
    if not (L / f).exists(): sys.exit(f'work/xbox/link/{f} is not there: python3 -I tools/xbox/link/final.py makes it')
X = Xbe(); LO, HI = 0x11000, 0x172251
code = {int(r['address'], 16): (int(r['bytes']), r['name'], r['file']) for r in rows(L / 'pieces.tsv') if r['part'] == '.text'}
names = collections.defaultdict(list)      # address -> [(name, file)]: every line of the tree, folded functions too
LINE = re.compile(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\(')
for f in sorted([*(R / 'xbox/src').rglob('*.c'), *(R / 'xbox/src').rglob('*.cpp')]):
    for a, q, n in LINE.findall(f.read_text(errors='replace')): names[int(a, 16)].append((n, str(f.relative_to(R / 'xbox'))))
for a, (n, nm, f) in code.items():
    if a not in names: names[a].append((nm, f))
F = sorted(names); fset = set(F)
var = sorted((int(r['address'], 16), int(r['bytes']), r['name'], r['file']) for r in rows(L / 'variables.tsv')); VA = [v[0] for v in var]
CA = sorted(code)
RUN = {}                        # a scene list is written as one variable after the other and read from its start to its end (scene_obj_data.h): one thing here
for a, n, nm, f in var:
    if '/scene_obj_data_' in f: RUN[a] = RUN.setdefault(f, a)
def holder(a):                  # what stands at an address: ('f', address) a function, ('v', address) a variable of ours, ('x', 0) the rest
    i = bisect.bisect_right(CA, a) - 1
    if i >= 0 and a < CA[i] + code[CA[i]][0]: return ('f', CA[i])
    if LO <= a < HI:
        i = bisect.bisect_right(F, a) - 1; return ('f', F[i]) if i >= 0 else ('x', 0)
    i = bisect.bisect_right(VA, a) - 1
    if i >= 0 and a < VA[i] + max(var[i][1], 1): return ('v', RUN.get(VA[i], VA[i]))
    return ('x', 0)
def label(h): return ', '.join(n for n, _ in names[h[1]][:2]) + f' ({h[1]:#x})' if h[0] == 'f' else (lambda v: f'{v[2].lstrip("_")} of {v[3]} ({v[0]:#x})')(var[bisect.bisect_right(VA, h[1]) - 1]) if h[0] == 'v' else 'Microsoft\'s code or data'
REF = collections.defaultdict(list)        # function -> [(from what, at, kind)]
OUTG = collections.defaultdict(set)        # what -> what it leads to
INSIDE = []                                # an address in the middle of another function
covered = bytearray(X.image)
for a, (n, _, _) in code.items(): covered[a - X.base:a - X.base + n] = b'\1' * n
for a, n, _, _ in var: covered[a - X.base:a - X.base + n] = b'\1' * n
def add(src, at, to, kind):
    if to in fset:
        if src != ('f', to): REF[to].append((src, at, kind)); OUTG[src].add(('f', to))
        return
    h = holder(to)
    if h[0] == 'f':
        if h != src: INSIDE.append((src, at, to, kind)); REF[h[1]].append((src, at, kind + ' into it')); OUTG[src].add(h)
    elif h != src: OUTG[src].add(h)
for r in rows(L / 'links.tsv'):
    p, at, to = (int(r[k], 16) for k in ('piece', 'at', 'to')); src = ('f', p) if p in code else holder(at)
    k = r['kind']
    if k == 'call' and X.rd(at - 1, 1) != b'\xe8': k = 'jump'
    if holder(to)[0] == 'x': to += int(r['added'])      # a name that stands for a whole section, or one that is not ours
    add(src, at, to, k)
# what no piece of ours covers, byte by byte
for nm, va, vs, ra, rs, fl in X.sec:
    d = X.b[ra:ra + rs]; o = 0
    while o < len(d):
        if covered[va + o - X.base]: o += 1; continue
        e = o
        while e < len(d) and not covered[va + e - X.base]: e += 1
        incode = nm not in ('.rdata', '.data', '$$XTIMAGE')
        for i in range(o, e):
            if i + 4 <= len(d):
                v = struct.unpack_from('<I', d, i)[0]
                if LO <= v < HI and v in fset: add(holder(va + i) if incode else ('x', 0), va + i, v, 'address')
                elif incode and LO <= va + i < HI and X.where(v): h = holder(v); h[0] == 'v' and OUTG[holder(va + i)].add(h)       # an open function's use of our data
            if incode and d[i] in (0xe8, 0xe9) and i + 5 <= len(d):
                v = va + i + 5 + struct.unpack_from('<i', d, i + 1)[0]
                if v in fset: add(holder(va + i), va + i + 1, v, 'call' if d[i] == 0xe8 else 'jump')
            if incode and d[i] == 0x0f and i + 6 <= len(d) and d[i + 1] & 0xf0 == 0x80:
                v = va + i + 6 + struct.unpack_from('<i', d, i + 2)[0]
                if v in fset: add(holder(va + i), va + i + 2, v, 'jump')
        o = e
hdr = X.b[:X.hdr]
for a in {X.entry}: add(('x', 0), 0, a, 'address') if a in fset else None
seen = {('x', 0)} | {('v', a) for a, n, nm, f in var if nm.startswith('.CRT')}; todo = list(seen)      # .CRT: our two entries in the C library's list of what to call at the start
while todo:
    for h in OUTG[todo.pop()]:
        if h not in seen: seen.add(h); todo.append(h)
if len(sys.argv) > 1:
    for w in sys.argv[1:]:
        at = [int(w, 16)] if re.fullmatch(r'0x[0-9a-fA-F]+', w) else [a for a in F if any(n == w for n, _ in names[a])]
        for a in at or [0]:
            if a not in names: print(f'{w}: no function of the tree has this name or place'); continue
            print(f'{a:#010x} {", ".join(n for n, _ in names[a])}: ' + ('reached' if ('f', a) in seen else 'NOT reached') + f', {len(REF[a])} references')
            for src, p, k in REF[a]: print(f'    {k:8} at {p:#x} in {label(src)}' + ('' if src in seen else '  (not reached itself)'))
    sys.exit()
sys.path.insert(0, str(R / 'tools/link')); from coff import Obj, plain
full = lambda f, y: y.name if y.cls == 2 else f'{y.name}?{f}'      # a static function's name is its file's own
named = set(); mine = {}
for f in sorted([*(R / 'xbox/src').rglob('*.c'), *(R / 'xbox/src').rglob('*.cpp')]):
    rel = str(f.relative_to(R / 'xbox')); o = R / 'build/xbox/link' / pathlib.Path(rel).with_suffix('.obj'); ob = Obj(o); lines = {n: int(a, 16) for a, q, n in LINE.findall(f.read_text(errors='replace'))}
    for x in ob.sections:
        if x.name.startswith('.debug'): continue
        ys = ob.syms_in(x.num); own = {y.name for y in ys}
        for y in ys:
            if y.type == 0x20 and x.flags & 0x20 and plain(y.name) in lines: mine[full(rel, y)] = (lines[plain(y.name)], plain(y.name), rel)
        named |= {full(rel, ob.symbols[k]) for _, k, _ in x.relocs if ob.symbols[k].name not in own}
UN = sorted(v for n, v in mine.items() if n not in named and REF[v[0]])
none = [a for a in F if not REF[a]]; dead = [a for a in F if REF[a] and ('f', a) not in seen]
out = []
for a in F:
    c = collections.Counter(k for _, _, k in REF[a]); what = 'reached' if ('f', a) in seen else 'nothing refers to it' if not REF[a] else 'only unreached things refer to it'
    out.append(f'{a:#010x}\t{" ".join(dict.fromkeys(n for n, _ in names[a]))}\t{names[a][0][1]}\t{c["call"]}\t{c["jump"]}\t{c["address"]}\t{"; ".join(dict.fromkeys(label(s) for s, _, _ in REF[a][:5]))}\t{what}\n')
(R / 'work/xbox/reached.tsv').write_text('address\tnames\tfile\tcalls\tjumps\taddresses\tfrom\twhat\n' + ''.join(out))
only = sum(1 for a in F if ('f', a) in seen and all(k == 'address' for _, _, k in REF[a]))
print(f'{len(F)} places of functions ({sum(len(v) for v in names.values())} names) in the game\'s code: {len(F) - len(none) - len(dead)} reached, {only} of them only by an address (in a table or handed on), never by a call')
print(f'{len(none)} to which nothing refers; {len(dead)} to which only those, or each other, refer; {len(UN)} names whose place is used but which nothing of ours names')
print(f'addresses that lead into the middle of a function: {len(INSIDE)}')
for s, p, to, k in INSIDE[:20]: print(f'    {k} at {p:#x} in {label(s)} -> {to:#x} in {label(holder(to))}')
for a in none: print(f'NOTHING   {a:#010x} {", ".join(dict.fromkeys(n for n, _ in names[a]))}  {names[a][0][1]}')
for a, n, f in UN: print(f'UNNAMED   {a:#010x} {n}  {f}: ' + (f'the place is used under the name {", ".join(dict.fromkeys(m for m, _ in names[a] if m != n))}' if any(m != n for m, _ in names[a]) else 'the only name of ours at this place; used by ' + '; '.join(dict.fromkeys(label(s) for s, _, _ in REF[a][:3]))))
for a in dead: print(f'UNREACHED {a:#010x} {", ".join(dict.fromkeys(n for n, _ in names[a]))}  {names[a][0][1]}: from ' + '; '.join(dict.fromkeys(label(s) for s, _, _ in REF[a][:4])))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
