"""Makes tools/xbox/our-names.tsv: the names that only the Xbox tree has and that are ours, not the developers'. Read with it: docs/our-names.tsv, the
list for the PC tree, which holds here too for every name that both trees have.
Usage: python3 -I tools/xbox/our_names_xbox.py            counts, and says what the list lacks or has too much; exit status 0: nothing
       python3 -I tools/xbox/our_names_xbox.py --write    writes the list anew (what stands in the column "rests on" is kept)
It needs the PS2 prototype's program file (docs/setting-up.md) and uses the reading parts of tools/our_names.py, whose head says what counts as a name and
what it cannot see: parameters and other local variables; a #define without a value; whether a developers' name stands on the right thing.
How a name comes into the list: xbox/ defines it; src/ and include/ do not define it under the same kind; and the prototype does not have it for the same
kind of thing. For a field of a structure the prototype's structure of the same name is asked; where none fits, the name is in the list with the
word `unsure`.
Left out: names that begin with IDirect3D, D3D, XG and the like in the headers for Microsoft's library (LIBRARY below): they are Microsoft's, and
tools/xbox/libnames.txt says how each is known; and the names unused_..., which say themselves what they are."""
import sys, re, pathlib, collections, csv
R = pathlib.Path(__file__).resolve().parents[2]; sys.path.insert(0, str(R / 'tools')); sys.path.insert(0, str(R / 'tools/xbox'))
import our_names as N
OUT = R / 'tools/xbox/our-names.tsv'
LIBRARY = {'xbox/include/xbox_d3d.h', 'xbox/include/xbox_d3d_sg.h', 'xbox/include/xbox_dsound.h', 'xbox/include/xbox_xapi.h', 'xbox/include/xbox_xmv.h'}
files = lambda d: sorted(p for x in ('src', 'include') for p in (R / d / x).rglob('*') if p.suffix in ('.c', '.cpp', '.h'))
def notes(p):
    """the file's comments with their lines, and the lines themselves"""
    T = p.read_text(errors='replace'); C = [(T.count('\n', 0, m.start()) + 1, T.count('\n', 0, m.end()) + 1, re.sub(r'\s*\n\s*(//)?\s*', ' ', m[0])) for m in re.finditer(r'//[^\n]*(?:\n//[^\n]*)*|/\*.*?\*/', T, re.S)]
    return C, T.split('\n')
OURS = re.compile(r'\b(ours|our name|of ours|by us|our own)\b')
def main():
    N.need(N.PROTO, status=2)
    c = object.__new__(N.Compare); c.proto = N.Prototype(); c.structs = collections.defaultdict(set); c.twins = {}; c.src = {}; c.have = set()
    pc = collections.defaultdict(set); pcfile = collections.defaultdict(set)
    for p in files('.'):
        for n in N.Source(p).out: pc[n.name.rpartition('.')[2] if n.kind == 'field' else n.name].add(n.kind); pcfile[n.name, n.kind].add(str(p.relative_to(R)))
    for p in files('xbox'): f = str(p.relative_to(R)); c.src[f] = N.Source(p).out; c.have.add(p.name.lower())
    for f, ns in c.src.items():
        for n in ns:
            if n.kind == 'field': c.structs[n.name.rpartition('.')[0], f].add(n.name.rpartition('.')[2])
    out = {}; count = collections.Counter(); seen = set()
    for f, ns in c.src.items():
        C, L = notes(R / f); defined = set()
        for n in ns:
            if n.how == 'extern' and f.endswith(('.c', '.cpp')): continue
            if (n.name, n.kind, f) in seen: continue
            seen.add((n.name, n.kind, f)); count['names'] += 1; plain = n.name.rpartition('.')[2]
            if n.how == 'extern' and any((n.name, n.kind) == (m.name, m.kind) and m.how != 'extern' for g, x in c.src.items() if g != f for m in x): continue   # the file that defines it counts
            if (n.name, n.kind) in pcfile or n.kind != 'field' and n.kind in pc.get(n.name, ()): count['in both trees'] += 1; continue
            if plain.startswith('unused_'): count['unused_...'] += 1; continue
            if f in LIBRARY: count["in the headers for Microsoft's library"] += 1; continue
            v = c.verdict(n, f)
            if v == 'theirs': count["only here, and the prototype has it"] += 1; continue
            out[n.name, n.kind, f] = (n, v, C, L)
    return c, out, count
def note(n, C, L):
    """what the source says of the name: `there` (a note at the place), `by name` (elsewhere in the file), `head` (the file's head, for all its names), `no`"""
    plain = re.split(r'[.:]+', n.name)[-1]; k = n.line - 1        # the comments on the name's own line and those that stand right above it
    near = [t for a, b, t in C if a <= n.line + 1 and b >= n.line]
    while True:
        up = [(a, t) for a, b, t in C if b in (k, k - 1) and a <= k]
        if not up: break
        near += [t for _, t in up]; k = min(a for a, _ in up) - 1
        if len(near) > 12: break
    if any(OURS.search(t) for t in near): return 'there'
    if any(OURS.search(t) and re.search(rf'\b{re.escape(plain)}\b', t) for _, _, t in C): return 'by name'
    if any(OURS.search(t) and re.search(r'\bnames?\b', t, re.I) for a, _, t in C if a <= 25): return 'head'
    return 'no'
HEAD = """# The names that only the Xbox tree has and that are ours: neither the PC tree (src, include) has them nor the PS2 prototype, from which the developers' names
# come. For a name that both trees have, docs/our-names.tsv holds here too. Any other name of the Xbox tree is the developers' or, in the headers xbox_*.h for the
# console's library, Microsoft's (tools/xbox/libnames.txt says how each is known).
# Made by tools/xbox/our_names_xbox.py; its head says how. How whole it is: whole for functions, macros, constants, types, variables of
# files, static variables of functions, and fields, as far as the prototype's symbols and debug data show it. NOT in it: parameters and other local variables, a #define without
# a value, the names unused_... (they say themselves what they are), the names of the source files. The prototype has no macros: one that the developers had too
# would stand here as ours. And the comparison goes by the name: that a name of both trees stands for another thing on the Xbox it cannot see. A name of ours is never proof of what a thing is; the column "rests on" says from what it was chosen.
# columns: name; kind; file; rests on; said in the source: there (a note at the place), by name (elsewhere in the file), head (the file's head says it for all), no;
# sure: `ours`, or `unsure` for a field whose structure the prototype may have without a name, so that the field's name could be the developers'
"""
if __name__ == '__main__':
    c, out, count = main(); old = {}
    if OUT.exists():
        for r in csv.DictReader((l for l in open(OUT, encoding='utf-8') if not l.startswith('#')), delimiter='\t', quoting=3): old[r['name'], r['kind'], r['file']] = r
    rows = []; headers = {(name, kind) for name, kind, f in out if f.endswith('.h')}
    for (name, kind, f), (n, v, C, L) in out.items():
        if n.how == 'method' and not f.endswith('.h') and (name, kind) in headers: continue       # a class's function: once, in the header that declares it
        rows.append([name, kind, f, (old.get((name, kind, f)) or {}).get('rests on', ''), note(n, C, L), 'unsure' if v == 'unsure' else 'ours', n.line])
    rows.sort(key=lambda r: (r[2], r[6])); now = {tuple(r[:3]) for r in rows}; bad = 0
    print('names that xbox/ defines:', count['names'], '; of these', ', '.join(f'{v} {k}' for k, v in count.items() if k != 'names')); T = lambda i: ', '.join(f'{v} {k}' for k, v in collections.Counter(r[i] for r in rows).most_common())
    print(f'{len(rows)} names of ours: {T(1)}; said in the source: {T(4)}; {T(5)}')
    if '--write' in sys.argv:
        with open(OUT, 'w', encoding='utf-8') as o:
            o.write(HEAD + 'name\tkind\tfile\trests on\tsaid in the source\tsure\n')
            for r in rows: o.write('\t'.join(r[:6]) + '\n')
        print('written:', OUT.relative_to(R))
    else:
        for k in sorted(now - set(old)): print('missing in the list:', *k); bad = 1
        for k in sorted(set(old) - now): print('in the list, but no such name of ours:', *k); bad = 1
    for r in rows:
        if not r[3]: print('no word on what it rests on:', *r[:3]); bad = 1
    sys.exit(bad)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
