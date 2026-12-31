"""Makes tools/xbox/link/library-part.tsv: what of the Xbox program is Microsoft's, and where that part leads into the game's. tools/xbox/link/free.py reads the list: there the game's part may
stand anywhere, and Microsoft's stays at its place.
The list is not guessed from the program's bytes. It comes from the library source in libs/ (tools/setup.py --fetch --library-source), whose compiled pieces are the program's, byte for byte: so every
link of the library is known by its name. Only who wants to make or check the list needs libs/; free.py does not.
Its kinds of lines:
  stay     from, bytes    a stretch of the program's file with code, tables and variables of Microsoft's, the kernel's table and what the linker wrote among them. Nothing of the game's is in it
  memory   from, bytes    the same for its variables without a value, which the file does not hold
  number   at, bytes      a number that a function of Microsoft's reads and that stands in the game's part, because the linker keeps one of two equal numbers. free.py leaves these where they are
  call     at, 4          a call in Microsoft's code of a function that the game's source has: the four bytes that say where to
  start    at, 4          an entry of the C library's list of what to call at the start that belongs to the game
Usage: python3 -I tools/xbox/link/library_part.py            compares the list with what the sources give. Exit status: 0 the same. 1 not. 2 nothing was compared
       python3 -I tools/xbox/link/library_part.py --write    writes it"""
import sys, os
if os.name == 'nt' and __name__ == '__main__' and not hasattr(sys, 'sh4_windows'): import subprocess, pathlib; sys.exit(subprocess.run([sys.executable, '-I', pathlib.Path(__file__).resolve().parents[3] / 'tools/windows.py', *sys.argv]).returncode)   # on Windows: through tools/windows.py
import pathlib, collections
R = pathlib.Path(__file__).resolve().parents[3]; LIST = R / 'tools/xbox/link/library-part.tsv'; WRITE = '--write' in sys.argv
if [a for a in sys.argv[1:] if a != '--write']: print(__doc__); sys.exit(0 if '-h' in sys.argv or '--help' in sys.argv else 2)
if not (R / 'libs/xbox').is_dir(): print('libs/xbox is not there: python3 -I tools/setup.py --fetch --library-source brings it', file=sys.stderr); sys.exit(2)

# ---- the pieces of the program, the game's and the library's, as tools/xbox/link/complete.py finds them: its first parts are run as they stand
path = R / 'tools/xbox/link/complete.py'; text = path.read_text(); mark = '\ndef link(tag):'
if text.count(mark) != 1: print('tools/xbox/link/complete.py has changed: this tool runs it up to its function link(), and that is not there (once) any more', file=sys.stderr); sys.exit(2)
C = {'__name__': 'complete_part', '__file__': str(path)}; sys.argv = [str(path), '--no-names']; exec(compile(text[:text.index(mark)], str(path), 'exec'), C)
X = C['X']; P = sorted(C['placed_all'](), key=lambda p: p.addr); names = C['Names'](); REL32 = C['REL32']; rows = []
if C['WRONG']: print(f'{len(C["WRONG"])} pieces are wrong (tools/xbox/link/complete.py names them): no list from such a tree', file=sys.stderr); sys.exit(2)

# ---- the stretches: from the first to the last piece of Microsoft's between two of the game's. In front of a section's first piece and behind its last stands what the linker wrote (the kernel's table)
for name, va, size, _, in_file, _ in X.sec:
    if name in ('$$XTIMAGE', '.XTLID'): continue                 # not loaded with the program. free.py takes both whole
    for kind, lo, hi in (('stay', va, va + in_file), ('memory', va + in_file, va + size)):
        L = [p for p in P if lo <= p.addr < hi]; run = None
        for p in L + [None]:
            if p and p.origin == 'library': run = [run[0] if run else lo if p is L[0] and kind == 'stay' else p.addr, p.end()]; continue
            if run: rows.append((kind, run[0], (hi if p is None and kind == 'stay' else run[1]) - run[0], name))
            run = None
        if kind == 'stay' and name == '.rdata' and L[0].origin == 'game': rows.append((kind, lo, L[0].addr - lo, name))

# ---- what of the library leads into the game's part
spans = [(p.addr, p.end(), p) for p in P if p.origin == 'game']; reads = collections.defaultdict(set); size = {}
def at(a): return next((p for lo, hi, p in spans if lo <= a < hi), None)
for p in P:
    if p.origin != 'library': continue
    for i, (off, k, t) in enumerate(p.relocs):
        to, kind, n = names.lead(p, i); q = at(to)
        if q is None: continue
        if q.part == '.rdata' and n.startswith('__real@') and to == q.addr: reads[to].add(p.name); size[to] = q.size, n
        elif t == REL32 and to == q.addr: rows.append(('call', p.addr + off, 4, n))
        else: print(f'{p.name} ({p.file}) leads to {to:#x}, into the middle of {q.name} of the game: free.py cannot follow that', file=sys.stderr); sys.exit(2)
rows += [('number', a, size[a][0], f'{size[a][1]}, read by {len(f)} function{"s" if len(f) > 1 else ""} of Microsoft\'s') for a, f in reads.items()]
rows += [('start', p.addr, 4, 'the start of a global object of the game') for p in P if p.origin == 'game' and p.part == '.data' and p.addr < 0x20ff00]

order = ['stay', 'memory', 'number', 'call', 'start']; rows.sort(key=lambda r: (order.index(r[0]), r[1]))
out = ('# What of the Xbox program is Microsoft\'s, and where that part leads into the game\'s. Read by tools/xbox/link/free.py. Made by tools/xbox/link/library_part.py --write out of the library source;\n'
       '# its first lines say what the kinds mean. The addresses are the program\'s.\n# kind\taddress\tbytes\twhat\n' + ''.join(f'{k}\t{a:#010x}\t{n}\t{w}\n' for k, a, n, w in rows))
print(', '.join(f'{n} {k}' for k, n in collections.Counter(r[0] for r in rows).items()) + f'; Microsoft\'s part of the file: {sum(r[2] for r in rows if r[0] == "stay"):,} bytes')
if WRITE: LIST.write_text(out); print(f'written: {LIST.relative_to(R)}'); sys.exit(0)
same = LIST.exists() and LIST.read_text() == out; print('tools/xbox/link/library-part.tsv is ' + ('what the sources give' if same else 'NOT what the sources give: --write makes it anew')); sys.exit(not same)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
