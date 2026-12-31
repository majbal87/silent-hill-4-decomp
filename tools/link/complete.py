"""Build the PC program from source, the libraries included: the game's files (src/), and Microsoft's libraries from libs/pc, libs/xbox and the C runtime source of the owner's kit, joined by the stock linker, and
compare the result with the owner's program byte for byte. What no source gives yet comes from Microsoft's library files and is counted apart.
The sister tools: final.py links the same program with Microsoft's ready-made library files (the PC proof; this tool changes nothing of it). tools/xbox/link/complete.py does the same work for the Xbox.
The page about it: docs/pc-complete-file.md. The tool's own test: prove_complete.py
What it does
  1. Libraries: runs libs/tools/judge_pc.py over everything (compile, compare). A function or a piece of data is taken only when the judge says MATCH
  2. Writes library files of our own (ourlibs.py), one for each of Microsoft's, with the members that the program needs and nothing else:
       ours        all that the program has of the member is right: the member is our object, as the compiler made it
       mixed       only some pieces are right: Microsoft's object, in which our pieces stand in place of its own
       names       nothing of it is in the program, and we have no source: the linker took it only because code that it removed later asked for it. An object with nothing but its names
       Microsoft's something of it is in the program, and nothing of that is right yet
     Code that the linker left out of a member asked for names, and other removed code asks for its names: these are given back to our objects as names without a byte (complete-removed-names.tsv)
     The import libraries (kernel32.lib and the others) are written from our list libs/pc/imports.tsv. strmbase.lib is compiled from the SDK's source, as before
  3. Runs final.py, as it stands, with these files in the place of Microsoft's: the linker lays everything out, the result is compared with the owner's program byte for byte
  4. Counts where each byte came from. final.py's own count must agree. The file can be equal and most of it Microsoft's, so the count is held against the last accepted run, part by part (tools/link/accepted.tsv)
  5. The link by names (konami.py, as it stands): LINK.EXE gets our library files on its command line and must find in them by itself every name that somebody asks for. It must take the members and the functions of
     DLLs in the order of the owner's program and keep the same pieces
Nothing is written into work/link or build/: this tool has a folder of its own.
Usage: python3 -I tools/link/complete.py [--without] [--no-names] [--keep] [-v] [--accept [--fewer]]
  --without             the same WITHOUT Microsoft's library files: none is opened, and no member of one. What the steps above read from them comes from lists of ours, libs/pc/frames.tsv above all, and from the owner's
                        program; what no source gives is a hole, filled from that program after everything of ours was compared. How: tools/link/without.py. Says which files it opened, and how its numbers differ
                        from those of the last run with the files (--beside <folder>: that run's folder, if it is not work/pc-libs/complete)
  --no-names            without step 5
  --keep                with the copy of the game's sources that the last run took (as final.py --keep: it does not say EQUAL when src/ has changed since)
  -v                    every member with where it comes from, and all of final.py's words
  --accept              writes tools/link/accepted.tsv: how many bytes come from source today, for each part of the program, the game's and the libraries' apart. Only from libs/pc itself, with Microsoft's files and with the
                        names, and only if nothing else is wrong. Where a number has fallen it needs --fewer too, so that nobody takes it down by mistake
  --accepted <file>     another list in the place of tools/link/accepted.tsv, to read and to write: for trials
  --work <folder>       another folder for the results than work/pc-libs/complete (with --without: work/pc-libs/complete-without)
  --tree <folder>       a copy of libs/pc in its place
  --microsoft           Microsoft's files alone, nothing of ours: must give the same file. Shows what the tool does without our sources, so it is not held against the last accepted run
  --write-frames        writes libs/pc/frames.tsv (or that of the copy) anew from Microsoft's library files, then goes on
  --spoil <name>        changes one byte of this piece of ours after the judge has called it right; --misdirect <name> leads one of its links to another name. The tool must see it (prove_complete.py does that)
Results, in the folder: final.exe the program; complete-members.tsv every member: whose it is; complete-not-ours.tsv the pieces that still come from Microsoft's files; complete-from-file.tsv the stretches that come from the
owner's file; complete-removed-names.tsv the names given back; complete-counts.tsv the table; complete-opened.tsv (--without) the files that were opened; final.txt what final.py said; konami.txt, konami.tsv the findings of the link by names; lib/ the library files; judge/ our objects
Exit status: 0 the file is the owner's in every byte, everything that the judge calls right is in it as ours, nothing that matched before is lost, no member either that was equal as a whole (libs/pc/matched.txt), the link by names found
everything, the members in our lists are those that the linker takes, and in no part of the program do fewer bytes come from the game's source, or from the libraries', than in the last accepted run; memory without a value counts too
(tools/link/accepted.tsv). (That Microsoft's files still give a part, or with --without that there are holes, is no fault: the table says how much.) 1 a file was made, but one of these is not so: the lines BUT say which. 2 no file was made."""
import sys, os
if os.name == 'nt' and __name__ == '__main__' and not hasattr(sys, 'sh4_windows'): import subprocess, pathlib; sys.exit(subprocess.run([sys.executable, '-I', pathlib.Path(__file__).resolve().parents[2] / 'tools/windows.py', *sys.argv]).returncode)   # on Windows: through tools/windows.py
import sys; sys.dont_write_bytecode = True
import os, re, io, time, shutil, struct, pathlib, argparse, contextlib, collections, subprocess, hashlib
ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'libs/tools'), str(ROOT / 'tools/link'), str(ROOT / 'tools')]
WAY = {'own': 'libs/pc', 'from-xbox.tsv': 'libs/xbox', 'from-kit.tsv': 'the kit\'s source'}          # the judge's word for how a member gets its source, and ours
COLUMNS = ['the game', *WAY.values(), 'SDK source', 'import list', 'Microsoft', 'the linker', 'the file', 'different']
STRMBASE = 'strmbase.lib'
REST, THEIRS, FRAME, REST_WORDS = 'Microsoft', 'Microsoft\'s', 'Microsoft\'s object', 'of Microsoft\'s'          # what is not ours comes from there. With --without it is a hole
class Failed(Exception): pass

def options():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for a in ('--without', '--no-names', '--keep', '--microsoft', '--write-frames', '--accept', '--fewer', '-v'): p.add_argument(a, action='store_true')
    p.add_argument('--accepted', default='tools/link/accepted.tsv', metavar='FILE')
    p.add_argument('--work'); p.add_argument('--tree', default='libs/pc'); p.add_argument('--beside', default='work/pc-libs/complete')
    for a in ('--spoil', '--misdirect'): p.add_argument(a, action='append', default=[], metavar='NAME')
    A = p.parse_args(); A.work = A.work or 'work/pc-libs/complete' + '-without' * A.without
    if A.without and (A.microsoft or A.write_frames): p.error('--without opens none of Microsoft\'s library files; --microsoft and --write-frames need them')
    if A.accept and (A.no_names or A.without or A.microsoft or A.accepted == 'tools/link/accepted.tsv' and (A.tree != 'libs/pc' or A.spoil or A.misdirect)) or A.fewer and not A.accept:
        p.error('--accept takes src/ and libs/ as they are, with Microsoft\'s files, with the names and with nothing changed on purpose (into another list, --accepted, it writes from a copy too); --fewer goes with --accept')
    return A

# ---------------------------------------------------------------------------------------------------------------------------------
class Member:
    """One member of a library file of ours. whose: 'ours', 'mixed', 'names', or REST. way: where its source is. ours: the numbers of its sections that are ours (all of them, if the member is). name: as the library has it"""
    def __init__(s, library, short, name, theirs): s.library, s.short, s.name, s.theirs = library, short, name, theirs; s.b = theirs; s.whose = REST; s.way = ''; s.ours = set(); s.asks = []; s.gives = []; s.left = {}; s.shown = s.why = ''

def libraries(A, WORK, but, note, objects, kit, without):
    """The judge over all sources -> (the judge, [Member]). objects: the game's, kit: Microsoft's library files, or our frames of them"""
    import judge_pc as J, ourlibs, libs as LB, coff
    J.OUT = WORK / 'judge'; tree = (ROOT / A.tree).resolve(); j = J.Judge(tree); j.run(list(J.LIBRARIES)); out = []
    for l, m, shown, words in j.broken: but(f'{shown} does not compile, so {m} is {THEIRS}: ' + (next((t.strip() for t in words.splitlines() if 'error' in t.lower()), '') or ' '.join(words.split())[-300:]))
    for text, l in j.faults:
        if not (without and re.search('says `(not )?equal`, but', text)): but(f'the judge: {text}')          # whether a member is equal as a whole, what the linker left out included, only the library file can say
    objects_of = {(l, m): j.out / l / ((file.name if how == 'own' else f'{how[:-4]}-{file.name}') + '.obj') for l, m, file, how, flags, shown in j.sources}
    if without: f = objects_of.get(('STRMIIDS', 'strmiids.obj')); kit[STRMBASE] = without.strmbase(f.read_bytes() if ('STRMIIDS', 'strmiids.obj') in j.mine else None)
    now = collections.Counter()
    for r in j.rows:
        if r[3] == 'MATCH' and r[9] != 'left out': now[r[0], r[1], r[4], r[5]] += r[7]
        if r[3] == 'DIFFERENT' and r[4] == 'data' and r[9] != 'left out' and (r[0], r[1], r[5]) not in j.waived: note(f'{r[5]} of {r[1]} is wrong in our source ({r[8][:120]}), so it is {THEIRS}')
    for k, n in sorted(j.accepted.items()):
        if now[k] < n: but(f'{k[3]} ({k[2]}, {k[0]} {k[1]}) matched before and does not now (matched.txt)')
    for k in sorted(j.sound) if not without else ():     # (without Microsoft's files nobody can say it)
        if j.whole.get(k) != [] and not j.line.get(k): but(f'{k[1]} of {k[0]} was equal as a whole before and is not now (matched.txt): ' + ('; '.join(j.whole[k])[:300] if k in j.whole else 'it has no source that compiles'))
    source = {(l, m): (file, how) for l, m, file, how, flags, shown in j.sources}
    for l in J.LIBRARIES:
        t = j.truth[l]
        for m, w in t.objects.items():
            same = lambda o: [(x.name, x.size, x.data) for x in o.sections[1:]] == [(x.name, x.size, x.data) for x in w.sections[1:]]
            name, d = next((n, d) for n, d in t.where[m.lower()] if d[:4] != b'\0\0\xff\xff' and same(J.Object(d))); q = Member(l, m, name, d); q.w = w; out.append(q)
            q.at = {z: (a, t.how[m, z]) for (mm, z), a in t.at.items() if mm == m}
            if (l, m) not in j.mine or A.microsoft: q.left = {z.number: 'no source of ours' if not A.microsoft else '--microsoft' for z in w.pieces}; continue
            o, q.shown = j.mine[l, m]; file, how = source[l, m]; q.way = WAY[how]; b = objects_of[l, m].read_bytes()
            loose = verdicts(j, q, o, [r for r in j.rows if r[0] == l and r[1] == m])
            for z, why in q.left.items(): why.startswith('right, but') and but(f'{q.shown}: section {z} of {m} is {why}')
            passes = ('some pieces that the linker left out', 'it does not ask', 'it asks other files for names in another order', 'its orders to the linker', 'the pieces stand in another order in the object', 'the sections without a byte are not the same', *['ours has more: '] * bool(without))          # a link shows what of it matters. A frame has nothing of what the linker left out: if a piece of ours were too many in the program, everything behind it would stand elsewhere
            other = [f'{r[5]}, a variable without a value, is not right' for r in loose if r[3] != 'MATCH' and r[9] != 'left out'] + [y for y in j.whole[l, m] if y != 'not all pieces match' and not y.startswith(passes)]
            q.why = '; '.join(other)
            if not other and all(q.at[z][1] == 'shared' and why.startswith('NOT THERE') for z, why in q.left.items() if z in q.at): q.whose = 'ours'; q.o = o; q.plain = b
            elif q.twin: blend(j, q, o, but)
    # A name that only code asks for which the linker removes afterwards must exist all the same. The judge does not look at that: for it such a function or identifier is "left out"
    names = lambda o: {y.name for y in o.symbols if y and y.cls == 2 and (y.sec != 0 or y.value)}; wants = lambda o: {y.name for y in o.symbols if y and y.cls == 2 and y.sec == 0 and not y.value}
    taken = [t for t in LB.take(objects, kit)[0] if t.obj]; short = lambda n: n.replace('\\', '/').split('/')[-1]; whose = {v: k for k, v in J.LIBRARIES.items()}; go = {(whose[t.lib], short(t.member)) for t in taken if t.lib in whose and short(t.member).lower().endswith('.obj')}; listed = {(q.library, q.short) for q in out}
    for l, m in sorted(listed - go): but(f'{m} of {l} stands in {"taken" if not any(mm == m for mm, _ in j.truth[l].at) else "pieces"}.tsv, but the linker does not take it: nothing asks for it')
    for l, m in sorted(go - listed): but(f'the linker takes {m} of {l}, and neither pieces.tsv nor taken.tsv has it')
    asked = set().union(*(wants(o) for _, o in objects), *(wants(t.obj) for t in taken)); files = {v: k for k, v in J.LIBRARIES.items()}; have = collections.defaultdict(list)
    for who, o in objects: [have[n].append(who) for n in names(o)]
    for t in taken: [have[n].append((files.get(t.lib), t.member)) for n in names(t.obj)]
    for q in out:
        nothing = q.whose != 'ours' and not A.microsoft and not any(how == 'own' for _, how in q.at.values())          # nothing of its own is in the program: the linker took it only because removed code asks for it
        if q.whose != 'ours' and not nothing: continue
        theirs = coff.Obj('', q.theirs); has = names(coff.Obj('', q.plain)) if q.whose == 'ours' else set(); q.gives = sorted(n for n in (names(theirs) - has) & asked if have[n] == [(q.library, q.name)])
        ask = wants(coff.Obj('', q.plain)) if q.whose == 'ours' else set(); q.asks = [y.name for y in theirs.symbols if y and y.cls == 2 and y.sec == 0 and not y.value and y.name not in ask]
        if q.whose == 'ours': q.b = ourlibs.with_names(q.plain, q.asks, q.gives) if q.asks or q.gives else q.plain; q.ours = {x.number for x in q.o.sections[1:]}
        else: q.whose = 'names'; q.b = ourlibs.names_only(q.asks, q.gives); q.way = ''; q.ours = set()
    if not without: frames_list(A, but, j, out, asked, have)
    return j, out

def frames_list(A, but, j, members, asked, have):
    """The list for --without against the library files. The judge looks whether each line is true; here also whether a name is missing that something asks for"""
    import frames; from coff import Obj
    f = (ROOT / A.tree).resolve() / 'frames.tsv'; need = {}
    for q in members: need[q.library, q.short] = {y.name for y in Obj('', q.theirs).symbols if y and y.cls == 2 and y.sec > 0 and y.sec not in q.at and y.name in asked and have[y.name] == [(q.library, q.name)]}
    if A.write_frames: f.write_bytes((frames.HEAD + frames.text([r for q in members for r in frames.lines(q.name, q.theirs, set(q.at), need[q.library, q.short], q.library, q.short)])).encode('latin1'))
    said = {t for t, _ in j.faults}; bad = [t for t, _ in frames.check(f, j.truth) if t not in said]; listed = frames.read(f)[0] if f.exists() else {}
    for k, N in need.items():
        lack = N - {b[3] for b in listed[k].besides.values()} if k in listed else (); bad += [f'frames.tsv: {k[1]} lacks {sorted(lack)[0]}' + f' and {len(lack) - 1} more names' * (len(lack) > 1) + ', which removed code asks for (--write-frames writes the list anew)'] if lack else []
    for t in bad[:20]: but(t)

def game_objects(WORK, kit):
    """[(name, object)]: everything that asks the libraries for something, in no particular order"""
    import libs as LB; from coff import Obj; from mkobj import obj_bytes; F = WORK / 'frozen'; out = []
    for l in (WORK / 'objs.tsv').read_text().splitlines()[1:]: src, obj, flags, *_ = l.split('\t'); out.append((src, Obj(LB.with_headers(F, src, flags.split()) or F / obj)))
    return out + [(f, Obj(f, LB.sample(kit, f + '.obj'))) for f in LB.SAMPLES] + [('removed code', Obj('', obj_bytes([], [(n, 0, 0, 2) for n in names]))) for _, names, _ in LB.REMOVED]

def verdicts(j, q, o, rows):
    """q.twin {number of a section of Microsoft's: our section that is equal to it}; q.left {the others: why}. The judge gives a line for each item of each section, in this order, and
    then one for each variable to which the linker gives its room: -> these"""
    rows = iter(rows); q.twin = {}; used = set(); w = q.w
    for z in w.pieces:
        R = [next(rows) for g in w.of[z.number]]; assert all(r[7] == g.end - g.start for r, g in zip(R, w.of[z.number]))
        bad = next((r for r in R if r[3] != 'MATCH'), None)
        if bad: q.left[z.number] = f'{bad[3]}: {bad[8]}'[:200]; continue
        x = next((x for x in o.pieces if x.number not in used and o.group(x) == w.group(z) and x.size == z.size and len(o.of[x.number]) == len(w.of[z.number]) and not any(j.same(o, f, w, g, {}) for f, g in zip(o.of[x.number], w.of[z.number]))), None)
        if x is None: q.left[z.number] = 'right, but the tool finds no section of ours that is its twin'
        else: q.twin[z.number] = x; used.add(x.number)
    return list(rows)

def blend(j, q, o, but):
    """a member that is not right as a whole: our pieces into Microsoft's object. Each link of ours is looked up by what OURS leads to: the name, or for a name that only the compiler made the twin of the piece"""
    import ourlibs, judge_pc as J
    w = q.w; back = {x.number: z for z, x in q.twin.items()}; pieces = {}; public = collections.defaultdict(list)
    for k, y in enumerate(w.symbols):
        if y and not y.is_section and y.storage in (2, 3, 105): public[y.name].append(k)
    record = {y.section: k for k, y in enumerate(w.symbols) if y and y.is_section}
    def lead(x, at, k, kind):
        g = j.goal(o, x.number, at, kind, k)
        if g[0] == 'name': return next((i for i in public[g[1]] if w.symbols[i].section == 0), None), g[2]
        if g[0] == 'number': i = next((i for i in public[o.symbols[k].name] if w.symbols[i].section == -1), None); return i, g[1] - (w.symbols[i].value if i is not None else 0)
        f = o.item(g[1], g[2]); n = next((y.name for y in f.names if not J.private(y.name) or y.name in public), None) if f else None; i = next((i for i in public.get(n, ()) if w.symbols[i].section > 0), None)
        if i is not None: return i, g[2] - f.start          # by its name: names stand at the start of a piece
        z = back.get(g[1]); return (record.get(z), g[2]) if z else (None, 0)
    for z, x in q.twin.items():
        if x.flags & 0x80: q.ours.add(z); continue
        data = bytearray(x.data); links = []; lost = None
        for at, k, kind in x.links:
            i, add = lead(x, at, k, kind)
            if i is None: lost = o.symbols[k].name; break
            struct.pack_into('<i', data, at, add); links.append((at, i, kind))
        if lost: q.left[z] = f'right, but the tool cannot say what {lost} is in Microsoft\'s object'; but(f'{q.shown}: section {z} of {q.short} is {q.left[z]}')
        else: pieces[z] = bytes(data), links; q.ours.add(z)
    if pieces or q.ours: q.whose = 'mixed'; q.b = ourlibs.mixed(q.theirs, pieces)
    else: q.whose = REST; q.way = ''

def plant(members, A):
    """--spoil, --misdirect: an error put into our object after the judge has seen it"""
    from coff import Obj
    for name, how in [(n, 'spoil') for n in A.spoil] + [(n, 'misdirect') for n in A.misdirect]:
        hit = None
        for q in members:
            o = Obj('', q.b)
            for x in o.sections:
                if hit is None and x.data and x.num in q.ours and any(y.name == name for y in o.syms_in(x.num)): hit = q, o, x
        if hit is None: raise Failed(f'--{how} {name}: no piece of ours has this name')
        q, o, x = hit; b = bytearray(q.b); n, sym = struct.unpack_from('<H', b, 2)[0], struct.unpack_from('<I', b, 8)[0]; h = 20 + struct.unpack_from('<H', b, 16)[0] + 40 * (x.num - 1); raw, rel = struct.unpack_from('<II', b, h + 20)
        if how == 'spoil': i = next(i for i in range(x.size - 1, -1, -1) if not any(a <= i < a + 4 for a, _, _ in x.relocs)); b[raw + i] ^= 1
        else:
            r = next(r for r, (a, k, t) in enumerate(x.relocs) if o.symbols[k].cls == 2); k = x.relocs[r][1]; other = next(y.idx for y in o.symbols if y and y.cls == 2 and y.sec == o.symbols[k].sec and y.idx != k and y.type == o.symbols[k].type); struct.pack_into('<I', b, rel + 10 * r + 4, other)
        q.b = bytes(b)

def write_libraries(A, WORK, members, kit, but):
    """-> {library file: its path}: what final.py gets from libs.find(), with ours in the place of Microsoft's"""
    import ourlibs, judge_pc as J; from judge import table
    D = WORK / 'lib'; shutil.rmtree(D, ignore_errors=True); D.mkdir(parents=True); out = dict(kit); listed = {}
    q = ROOT / A.tree / 'imports.tsv'
    if not q.exists(): raise Failed(f'{A.tree}/imports.tsv is not there')
    try: listed = ourlibs.imports(list(table(q)))
    except ourlibs.Wrong as e: raise Failed(f'{A.tree}/imports.tsv {e}')
    files = {J.LIBRARIES[l]: [q for q in members if q.library == l] for l in J.LIBRARIES}
    for f in {*files, *listed}:
        L = listed.get(f, []) + [(q.name, q.b) for q in files.get(f, [])]; (D / f).write_bytes(ourlibs.archive(L)); out[f] = D / f
    (D / 'oldnames.lib').write_bytes(ourlibs.archive([])); out['oldnames.lib'] = D / 'oldnames.lib'          # Konami's linker surely had it; the program needs nothing of it
    gone = [f for f in kit if f.endswith('.lib') and f != STRMBASE and f not in {*files, *listed, 'oldnames.lib'}]
    if gone: but(f'no list of ours gives {", ".join(gone)}: it is {THEIRS}')
    return out

# ---------------------------------------------------------------------------------------------------------------------------------
def count(seen, members, listed):
    """Where each byte of the file comes from -> (one number for each byte: a place in COLUMNS, [(name of a part, from, to)]). The same steps in the same order as in final.py, which counts all of Microsoft's as one"""
    import whole, libs as LB; from model import LIBCODE0, T0, T1, D1
    M, res = seen['M'], seen['res']; how = seen['how']; exe = M.exe; g = exe.now; out = seen['file']; C = {n: i for i, n in enumerate(COLUMNS)}; cls = bytearray([C['the file']]) * len(g)
    import judge_pc; mine = {(q.name, judge_pc.LIBRARIES[q.library]): q for q in members}; imports = 'import list' if listed else REST
    for p, got in res.pieces:
        if got != p.addr or p.data is None or exe.off(p.addr) is None: continue
        o = exe.off(p.addr); un = p.unit; skip = {i for off, k, t in p.relocs if (id(p), off) in res.given for i in range(off, off + 4)}; w = res.out.rd(p.addr, p.size); b = exe.rd(p.addr, p.size)
        if not un.lib: c = 'the game'
        elif un.stub: c = imports
        elif un.lib == STRMBASE or un.lib == 'samples': c = 'SDK source'
        else: q = mine[un.member, un.lib]; c = q.way if p.sec.num in q.ours else REST
        for i in range(min(len(b), len(w))):
            if i not in skip: cls[o + i] = C[c] if b[i] == w[i] else C['different']
    linker = C['the linker']
    def put(a, b, c): cls[a:b] = bytes([c]) * (b - a)
    for a, b in res.filler:
        if exe.off(a) is not None: put(exe.off(a), exe.off(a) + b - a, linker)
    if len(res.live) == len(M.order): put(exe.off(max(p.addr + p.size for p, got in res.pieces if p.kind == '.data')), exe.off(D1 - 1) + 1, linker)
    for a, b in ((whole.IAT[0], whole.IAT[1] - 24), (whole.IMPDIR[0], whole.HINTS[1])):
        for o in range(exe.off(a), exe.off(b - 1) + 1): cls[o] = C[imports] if seen['linked'][o] == exe.b[o] else C['different']
    put(exe.off(whole.IAT[1] - 24), exe.off(whole.IAT[1]), linker)
    for o in range(0x200):
        if how[o] != ord('t'): cls[o] = linker
    pos = 0; between = []
    for nm, va, rs, ro, fl, vs in exe.sec: put(max(pos, 0x200), max(ro, 0x200), linker); between.append((pos, ro)); pos = ro + rs
    put(pos, len(g), linker); between.append((pos, len(g)))
    dd = exe.off(whole.DEBUG_DIR[0]); rec = exe.off(whole.RSDS[0])
    for o in [*range(dd, dd + 28), *range(rec, rec + 4), *range(rec + 20, rec + 24)]:
        if how[o] != ord('t'): cls[o] = linker
    for a, k, w, *_ in exe.edits: put(exe.off(a), exe.off(a) + len(w), C['the file'])
    for a, b in between:
        for o in range(max(a, 0x200), b):
            if g[o]: put(o, o + 1, C['the file'])
    first = exe.off(T0); parts = [('header', 0, 0x200), ('code of the game', first, exe.off(LIBCODE0)), ('code of the libraries', exe.off(LIBCODE0), first + T1 - T0)]
    parts += [(n, exe.sec[i][3], exe.sec[i][3] + exe.sec[i][2]) for i, n in ((1, 'constants, import tables'), (2, 'variables with values'), (3, 'constants of the library (.data1)'), (4, 'resources'))]; return cls, parts, C

def table_of(cls, parts):
    lines = [f'{"":36}{"bytes":>11}' + ''.join(f'{n:>{max(len(n) + 2, 11)}}' for n in COLUMNS)]; rest = collections.Counter(cls); size = len(cls)
    row = lambda n, k, c: f'{n:36}{k:>11,}' + ''.join(f'{c[i]:>{max(len(x) + 2, 11)},}' for i, x in enumerate(COLUMNS))
    for n, a, b in parts: c = collections.Counter(cls[a:b]); rest.subtract(c); size -= b - a; lines.append(row(n, b - a, c))
    lines.append(row('between the parts, and the end', size, rest)); lines.append(row('in all', len(cls), collections.Counter(cls))); return lines

def counts_of(cls, parts):
    """{part: [bytes for each column]}, the sum last"""
    out = {}; rest = collections.Counter(cls)
    for n, a, b in parts: c = collections.Counter(cls[a:b]); rest.subtract(c); out[n] = [c[i] for i in range(len(COLUMNS))]
    out['between the parts, and the end'] = [rest[i] for i in range(len(COLUMNS))]; out['in all'] = [sum(c[i] for c in out.values()) for i in range(len(COLUMNS))]; return out

def from_source(table, seen, members):
    """{(part, 'game' or 'library'): how many bytes come from source}. "memory of ...": variables without a value, which no byte of the file shows"""
    import judge_pc; C = {n: i for i, n in enumerate(COLUMNS)}; mine = {(q.name, judge_pc.LIBRARIES[q.library]): q for q in members}; out = collections.Counter()
    for n, c in table.items():
        if n != 'in all': out[n, 'game'] += c[C['the game']]; out[n, 'library'] += sum(c[C[x]] for x in (*WAY.values(), 'SDK source', 'import list'))
    for p, got in seen['res'].pieces:
        if got != p.addr or p.data is not None: continue
        q = mine.get((p.unit.member, p.unit.lib)) if p.unit.lib else None
        if q is None or p.sec is not None and p.sec.num in q.ours: out['memory of ' + p.kind, 'library' if p.unit.lib else 'game'] += p.size
    return {k: n for k, n in out.items() if n}

def fallen(A, now):
    """the last accepted run -> ({(part, whose): bytes}, [where fewer bytes come from source now])"""
    f = ROOT / A.accepted; held = {(q[0], q[1]): int(q[2]) for q in (l.split('\t') for l in f.read_text().split('\n')) if len(q) == 3 and q[2].isdigit()} if f.exists() else {}
    if not held: return held, [] if A.accept else [f'{A.accepted} is not there or empty, so nobody can say whether fewer bytes come from source than before (--accept writes it)']
    return held, [f'fewer bytes from source: {n}, {"the game" if k == "game" else "the libraries"}: the last accepted run had {c:,}, now {now.get((n, k), 0):,}' + (', and no source declares the rest' if n.startswith('memory') else f', and the rest comes from {THEIRS if REST == "holes" else "Microsoft" + chr(39) + "s files"} or the owner\'s') for (n, k), c in sorted(held.items()) if now.get((n, k), 0) < c]

def sources_state(A):
    """tells one state of the sources from another, by the files' names, sizes and times"""
    h = hashlib.sha1()
    for d in (ROOT / A.tree, *(ROOT / d for d in ('libs/xbox', 'src', 'include', 'names', 'libs/tools'))):
        for f in sorted(d.rglob('*')) if d.name != 'tools' else [d / n for n in ('judge.py', 'judge_pc.py', 'frames.py')]:
            if f.is_file() and f.name[0] != '.' and '__pycache__' not in f.parts: q = f.stat(); h.update(f'{f.relative_to(d)} {q.st_size} {q.st_mtime_ns}\n'.encode())
    return h.hexdigest()

def beside(A, table, state, members):
    """the difference to the last run with Microsoft's files -> the lines to print"""
    D = ROOT / A.beside; f = D / 'complete-counts.tsv'
    if not f.exists(): return [f'The difference to a run with Microsoft\'s files cannot be said: {A.beside} has none (python3 -I tools/link/complete.py makes it)']
    L = [l.split('\t') for l in f.read_text().split('\n') if l]; that = dict(q for q in L if len(q) == 2); there = {q[0]: [int(x) for x in q[1:]] for q in L if len(q) == len(COLUMNS) + 1 and q[1].isdigit()}
    if that.get('mode') != 'files': return [f'The difference to a run with Microsoft\'s files cannot be said: the last run in {A.beside} was made with --{that.get("mode")}']
    out = []
    for n, c in table.items():
        for w, x, y in zip(COLUMNS, c, there.get(n, [0] * len(c))):
            if x != y: out.append(f'   {n}, {w}: {x:,} here, {y:,} there ({x - y:+,})')
    old = {tuple(q[:2]): q[2] for q in (l.split('\t') for l in (D / 'complete-members.tsv').read_text().split('\n')[1:]) if len(q) > 2}; word = lambda w: REST if w == 'Microsoft' else w
    out += [f'   {q.short} of {q.library}: {q.whose} here, {old.get((q.library, q.short), "not there")} there' for q in members if word(old.get((q.library, q.short), '')) != q.whose]
    if that.get('state') != state: out.append('   (libs/ or the game\'s sources have changed since that run, so a difference may come from there)')
    return [f'Beside the run with Microsoft\'s files ({A.beside}, {that.get("time")}): ' + ('the same number in every row and column, and each member is whose it is there; what is a hole here is Microsoft\'s there' if not out else f'{len(out)} lines of difference')] + out[:40]

def import_faults(M, out):
    """The import tables that the linker made, against the owner's: which function is there, under which number, at which place"""
    import coff; pe = coff.u(out.b, 'I', 60)[0]; read = lambda e, at: {(d, n or h): (h, a) for d, F in coff.imports(e, at) for n, h, a, _ in F}
    try: game, here = read(M.exe, coff.IMPDIR), read(out, coff.BASE + coff.u(out.b, 'I', pe + 24 + 96 + 8)[0])
    except (TypeError, struct.error, UnicodeDecodeError) as e: return [f'the import tables cannot be read ({e})']
    bad = [f'the import tables lack {n} of {d}' for d, n in game if (d, n) not in here] + [f'the import tables have {n} of {d}, which the owner\'s program does not import' for d, n in here if (d, n) not in game]
    bad += [f'the import tables have {n} of {d} with the number {here[d, n][0]}, the owner\'s program with {game[d, n][0]}' for d, n in game if (d, n) in here and here[d, n][0] != game[d, n][0]]
    moved = [(d, n) for d, n in game if (d, n) in here and here[d, n][1] != game[d, n][1]]; return bad[:20] + ([f'{len(moved)} entries of the import address table stand elsewhere than in the owner\'s program, first {moved[0][1]} of {moved[0][0]}'] if moved else [])

def names_link(konami, seen, WORK):
    """step 5 -> [what is not as it must be]"""
    got = {}; keep = konami.library_facts
    def facts(M, K, N): got['M'], got['K'], got['N'] = M, K, N; r = keep(M, K, N); got['facts'] = r; return r
    konami.library_facts = facts; b = io.StringIO()
    try:
        with contextlib.redirect_stdout(b): konami.main()
    except konami.Failed as e: return [f'the linker makes no program from our library files by their names alone: {str(e)[:600]}']
    finally: konami.library_facts = keep; (WORK / 'names.txt').write_text(b.getvalue())
    K, N, (lines, order) = got['K'], got['N'], got['facts']; bad = []
    if K.nobody: bad.append(f'{len(K.nobody)} names that nobody defines: ' + ', '.join(n for n, *_ in K.nobody[:8]))
    if K.twice: bad.append(f'{len(K.twice)} names that two files define: ' + ', '.join(n for n, _ in K.twice[:8]))
    for ok, what in zip(order, ('the members with code', 'the names in the import table', 'the entries of the address table')):
        if not ok: bad.append(f'{what} stand in another order than in the owner\'s program (konami.txt, part 4)')
    # A piece may be there that the owner's program does not have, or be missing, only where the linker had several identical ones to choose from: which it keeps depends on removed code that nobody has
    look = lambda p: (p.kind, p.size, p.data)           # as konami.py tells pieces apart: by their length and their bytes, links not filled in
    game, here = collections.Counter(), collections.Counter()
    for un in got['M'].order:
        for p in un.pieces: game[look(p)] += p.addr is not None; here[look(p)] += id(p) in K.named
    for p, l in N.extra:
        if not game[look(p)]: bad.append(f'{p.nice()[:60]} of {p.unit.rel} is in the program that it makes, and the owner\'s program has nothing like it')
    for p in N.lost:
        if not here[look(p)]: bad.append(f'{p.nice()[:60]} of {p.unit.rel} is missing in the program that it makes')
    seen['by names'] = K, N; return bad

# ---------------------------------------------------------------------------------------------------------------------------------
def main():
    global REST, THEIRS, FRAME, REST_WORDS
    A = options(); t0 = time.time(); WORK = (ROOT / A.work).resolve(); buts = []; notes = []; but, note = buts.append, notes.append; state = sources_state(A); without = None
    if A.without: import without as WO; without = WO.Without(ROOT, WORK, (ROOT / A.tree).resolve(), WO.Watch(ROOT)); COLUMNS[COLUMNS.index(REST)] = 'holes'; REST, THEIRS, FRAME, REST_WORDS = 'holes', 'a hole', 'the frame', 'in holes'
    if ROOT not in WORK.parents: raise Failed('--work: the folder must lie in the project')
    if ROOT not in (ROOT / A.tree).resolve().parents or not (ROOT / A.tree).is_dir(): raise Failed('--tree: must be a folder in the project')
    sys.argv = [sys.argv[0]]                            # final.py and the others read the command line too
    import coff; coff.WORK = WORK; coff.lock()          # before the other tools are loaded: they take their folder from there. One run at a time in it
    FILE = WORK / 'final.exe'; FILE.unlink(missing_ok=True)          # an old result must not pass for a new one
    import libs as LB; LB.OUT = WORK / 'libs'
    if without: import judge_pc as J; kit = without.begin(LB, J)
    else: kit = LB.find()
    if kit is None: raise Failed('Microsoft\'s files are not all here: ' + '; '.join(LB.why()[:3]))
    import build, model, reallink, whole, final; proof = ROOT / 'work/link'
    if not (WORK / 'objs.tsv').exists() and not (WORK / 'frozen').exists() and (proof / 'objs.tsv').exists():          # the game's objects that the PC proof made: read, never written. build.py takes one only if its source, its settings and its checksum are the right ones
        shutil.copytree(proof / 'frozen', WORK / 'frozen', symlinks=True); shutil.copyfile(proof / 'objs.tsv', WORK / 'objs.tsv')
    b = io.StringIO(); sys.argv = ['build.py'] + ['--keep'] * A.keep          # as model.build_sources, which starts build.py as a program of its own: that one would work in work/link
    try:
        with contextlib.redirect_stdout(b): build.main()
    finally: sys.argv = [sys.argv[0]]
    said = (b.getvalue().strip().splitlines() or [''])[-1]
    if ' 0 failed' not in said: raise Failed('the game\'s sources do not compile: ' + ' '.join(b.getvalue()[-1500:].split()))
    asking = game_objects(WORK, kit); j, members = libraries(A, WORK, but, note, asking, kit, without); state = sources_state(A) if A.write_frames else state; t1 = time.time()
    if A.spoil or A.misdirect: plant(members, A)
    ours = kit if A.microsoft else write_libraries(A, WORK, members, kit, but); lost = LB.take(asking, ours)[1]
    if lost: raise Failed(f'{len(lost)} names that nothing defines, so the linker would stop: {", ".join(lost[:12])}. A function of a DLL (__imp_) belongs into {A.tree}/imports.tsv')
    seen = {}; LB.find = lambda: ours; link, choose, rebuild = reallink.link, reallink.choose, whole.rebuild
    def link_(M, live, D, *a, **k):
        import judge_pc as J; seen['M'] = M
        if without: without.empty(M, members, J.LIBRARIES)
        seen['res'] = r = link(M, live, D, *a, **k)
        if without: [but(x) for x in without.fill(M, r, D)[:20]]
        return r
    def choose_(*a, **k): r = choose(*a, **k); seen['left'] = r[1]; return r
    def rebuild_(*a, **k): r = rebuild(*a, **k); seen['linked'], seen['how'] = bytes(r[0]), r[1]; return r
    reallink.link, reallink.choose, whole.rebuild, final.build_sources = link_, choose_, rebuild_, lambda keep: (said, ''); b = io.StringIO(); sys.argv = ['final.py'] + ['--keep'] * A.keep
    try:
        with contextlib.redirect_stdout(b): status = final.main()
    except SystemExit as e: status = e.code if isinstance(e.code, int) else 2; isinstance(e.code, str) and b.write(e.code)
    finally: (WORK / 'final.txt').write_text(b.getvalue()); sys.argv = [sys.argv[0]]
    words = b.getvalue().splitlines()
    if status == 2 or not FILE.exists() or 'res' not in seen: raise Failed('final.py made no file: ' + ' '.join(' '.join(words[-6:]).split())[-900:])
    seen['file'] = FILE.read_bytes(); M = seen['M']; g = M.exe.now; t2 = time.time()
    if status:                                          # what final.py names. The pieces behind the first one that stands elsewhere follow from it
        L = [' '.join(l.split()) for l in words if re.match(r'\s*(BUT |LOST |MERGED |SHARED |ELSEWHERE |not ready)', l) and ': lib/' not in l[:60]]; far = [l for l in words if l.strip().startswith('ELSEWHERE')]
        [but('final.py: ' + l) for l in L if not l.startswith('ELSEWHERE')]; far and but(f'final.py: {len(far)} pieces or more stand elsewhere, first: ' + ' '.join(far[0].split()))
        at = next((i for i, l in enumerate(words) if l.startswith('DIFFERENT')), None)
        if at is not None: [but('other bytes than the owner\'s program: ' + ' '.join(l.split())) for l in words[at + 1:at + 13] if re.match(r' +\d+ bytes ', l)]
    for un, why in seen['left']:
        if un.lib: but(f'{un.rel[4:]} did not go into the link as an object, the owner\'s bytes stand in for it: {why[0][:200]}')
    # ---- the order in which the linker goes through the libraries: with ours it must be the same as with Microsoft's
    key = lambda t: (t.lib, t.member if t.imp is None else str(t.imp[1])); objects = LB.objects(M); has, wants = ([key(t) for t in LB.take(objects, L)[0]] for L in (ours, kit)); firsts = [(x, y) for x, y in zip(has, wants) if x != y][:1]
    if has != wants: but(f'the linker takes {len(has)} members and functions of DLLs from our library files, {len(wants)} from {"our frames" if without else "Microsoft" + chr(39) + "s"}, or in another order' + (f': first {firsts[0][0]} in place of {firsts[0][1]}' if firsts else ''))
    for x in import_faults(M, seen['res'].out): but(x)
    # ---- where the bytes come from
    cls, parts, C = count(seen, members, not A.microsoft); tot = collections.Counter(cls); n = {x: tot[i] for x, i in C.items()}
    m = next((re.findall(r'[\d,]+', l) for l in words if l.startswith('whole file')), None); lib = sum(n[x] for x in (*WAY.values(), 'SDK source', 'import list', REST))
    if not m or [int(x.replace(',', '')) for x in m[1:6]] != [n['the game'], lib, n['the linker'], n['the file'], n['different']]: but(f'this tool\'s count is not final.py\'s: the game {n["the game"]:,}, libraries {lib:,}, linker {n["the linker"]:,}, from the file {n["the file"]:,}, different {n["different"]:,}; final.py: {m}')
    with open(WORK / 'complete-from-file.tsv', 'w') as f:
        f.write('address or place in the file\tbytes\tpart of the file\n'); o = 0
        while o < len(cls):
            e = o
            while e < len(cls) and cls[e] == cls[o]: e += 1
            if cls[o] == C['the file']: at = next((va + o - ro for nm, va, rs, ro, fl, vs in M.exe.sec if ro <= o < ro + rs), None); f.write(f'{hex(at) if at else f"file {o:#x}"}\t{e - o}\t{next((nm for nm, a, b_ in parts if a <= o < b_), "between the parts")}\n')
            o = e
    size = lambda q, Z: sum(q.w.sections[z].size for z in Z if z in q.at and q.at[z][1] == 'own' and not q.w.sections[z].flags & 0x80); whose = collections.Counter(q.whose for q in members); part = collections.Counter()
    with open(WORK / 'complete-members.tsv', 'w') as f, open(WORK / 'complete-not-ours.tsv', 'w') as h:
        f.write(f'library\tmember\twhose\tsource\tbytes of ours in the program\tbytes {REST_WORDS}\twhy the member is not ours as a whole\n'); h.write('library\tmember\taddress\tbytes (0: a variable without a value)\tpiece\twhy it is not ours\n')
        for q in members:
            rest = [z for z in q.at if q.whose != 'ours' and z not in q.ours]; all_ = size(q, q.at); no = size(q, rest); part[q.whose, q.way] += all_ - no; f.write(f'{q.library}\t{q.short}\t{q.whose}\t{q.shown}\t{all_ - no}\t{no}\t{"" if q.whose in ("ours", "names") else q.why or ("no source" if not q.shown else "pieces that are not right: complete-not-ours.tsv")}\n')
            if q.whose == 'mixed' and not no: note(f'{q.shown}: every piece of {q.short} is right, and it stays {FRAME} with our pieces all the same: {q.why or "the program has a piece of it from another file, and ours of that is not right"}')
            for z in rest:
                if q.at[z][1] == 'own': x = q.w.sections[z]; h.write(f'{q.library}\t{q.short}\t{q.at[z][0]:#x}\t{0 if x.flags & 0x80 else x.size}\t{next((y.name for i in q.w.of[z][:1] for y in i.names), x.name)}\t{q.left.get(z, "")}\n')
    with open(WORK / 'complete-removed-names.tsv', 'w') as f:
        f.write('library\tmember\tasks or gives\tname\n'); [f.write(f'{q.library}\t{q.short}\t{w}\t{n_}\n') for q in members for w, L in (('gives', q.gives), ('asks', q.asks)) for n_ in L]
    t3 = time.time(); bad = [] if A.no_names else None
    if bad is None:
        import konami; konami.build_sources = lambda keep: (said, ''); bad = names_link(konami, seen, WORK); [but('the link by names: ' + x) for x in bad]
    table = counts_of(cls, parts); (WORK / 'complete-counts.tsv').write_text(f'mode\t{"without" if without else "microsoft" if A.microsoft else "files"}\nstate\t{state}\ntime\t{time.strftime("%Y-%m-%d %H:%M")}\npart\t' + '\t'.join(COLUMNS) + '\n' + ''.join(f'{n_}\t' + '\t'.join(map(str, c)) + '\n' for n_, c in table.items()))
    if without: told, bad = without.opened(); [but(x) for x in bad[:10]]
    now = from_source(table, seen, members); held, fewer = ({}, []) if A.microsoft else fallen(A, now); all_ = lambda d: sum(c for (n_, _), c in d.items() if not n_.startswith('memory'))
    if not (A.accept and A.fewer): [but(x) for x in fewer]
    # ---- the words
    if A.v: print('\n'.join(words)); print()
    print(f'the game\'s sources: {said}')
    print(f'the members that the linker takes from the libraries: {len(members)}. Ours {whose["ours"]}; ours in part, {"the rest holes" if without else f"in {FRAME}"} {whose["mixed"]}; {"holes as a whole" if without else THEIRS} {whose[REST]}; nothing but names, because nothing of them is in the program, {whose["names"]}. For the functions of DLLs the import libraries are ' + ('Microsoft\'s' if A.microsoft else 'written from our list of imports (the column import list)'))
    if not A.microsoft: print('names given back that only removed code asked for: none (complete-removed-names.tsv)' if not any(q.asks or q.gives for q in members) else f'names given back that only removed code asked for: {sum(len(q.asks) for q in members)} that {sum(bool(q.asks) for q in members)} members ask for, {sum(len(q.gives) for q in members)} that {sum(bool(q.gives) for q in members)} members are asked for (complete-removed-names.tsv)')
    if A.v: [print(f'   {q.library:8} {q.short:24} {q.whose:10} {q.shown}') for q in members]
    print(); print('\n'.join(table_of(cls, parts))); print()
    src = n['the game'] + sum(n[x] for x in WAY.values()) + n['SDK source'] + n['import list']; size_ = len(cls)
    print(f'From source: {src:,} of {size_:,} bytes, {src / size_:.2%}. The game\'s {n["the game"]:,}; the libraries\' ' + ', '.join(f'{n[x]:,} from {x}' for x in WAY.values()) + f'; {n["SDK source"]:,} from the DirectX kit\'s source (the column SDK source; strmbase.lib); {n["import list"]:,} from the list of imports' + (f'. The last accepted run: {all_(held):,}' if held else ''))
    print('   of the libraries\': ' + '; '.join(f'{sum(v for (h, _), v in part.items() if h == k):,} bytes {t}' for k, t in (('ours', 'in members that are ours as a whole'), ('mixed', 'in members that are ours in part'))))
    print((f'Holes, for which there is no source yet, filled from the owner\'s program: ' if without else f'From Microsoft\'s ready-made members: ') + f'{n[REST]:,} bytes, {n[REST] / size_:.2%} ({os.path.relpath(WORK, ROOT)}/complete-not-ours.tsv). From your copy of the game: {n["the file"]:,} bytes, {n["the file"] / size_:.2%} (complete-from-file.tsv and final.txt in the same folder say what). Made by the linker: {n["the linker"]:,}')
    if not A.no_names:
        if 'by names' in seen: K, N = seen['by names']; print(f'The link by names: LINK.EXE got our library files, took {len(K.taken)} members and functions of DLLs from them and made a program; names that nobody defines: {len(K.nobody)}'); print(f'   Of several identical pieces it keeps others than the game\'s program in some places ({os.path.relpath(WORK, ROOT)}/konami.txt says where and why); so that second program, linked by names alone, is not equal to the game\'s: that is expected and no fault. The proof is the first program, in the line EQUAL below')
    if without: print(without.told); print('\n'.join(told)); print('\n'.join(beside(A, table, state, members)))
    for x in notes: print('NOTE ' + x)
    for x in buts: print('BUT  ' + x)
    same = seen['file'] == g; print(f'time: libraries {t1 - t0:.0f} s, the link {t2 - t1:.0f} s, counting {t3 - t2:.0f} s' + (f', the link by names {time.time() - t3:.0f} s' if not A.no_names else ''))
    print(('EQUAL in every byte. ' if same else f'DIFFERENT in {sum(x != y for x, y in zip(seen["file"], g)):,} bytes. ') + f'{FILE.relative_to(ROOT)}, {len(seen["file"]):,} bytes, SHA-1 {hashlib.sha1(seen["file"]).hexdigest()}' + ('' if same and not buts else f'. {len(buts)} lines BUT above' * bool(buts)))
    good = same and not buts and not status
    if A.accept and good:
        (ROOT / A.accepted).write_text('# How many bytes of the PC program come from source, by the last accepted run: part, whose source, bytes. The libraries\': libs/pc, libs/xbox, the runtime\'s source in the kit, the DirectX kit\'s source, the list of imports.\n# "memory of": variables '
            'without a value that a source declares; they are not in the file. Written by tools/link/complete.py --accept only. A run in which one of these numbers is smaller ends with 1\n' + ''.join(f'{n_}\t{k}\t{c}\n' for (n_, k), c in sorted(now.items())))
        print(f'{A.accepted}: written, {all_(now):,} bytes from source' + (f', before {all_(held):,}' if held else '') + (f'; {len(fewer)} numbers taken down on purpose' if held and fewer else ''))
    elif A.accept: print('--accept: NOTHING WAS WRITTEN, because of the lines BUT above' + (' (a number that has fallen on purpose needs --fewer too)' if fewer and not A.fewer else ''))
    elif good and held and any(c > held.get(k, 0) for k, c in now.items()): print(f'more from source than in the last accepted run: {all_(now):,} bytes for {all_(held):,} (--accept takes it down)')
    if good and not A.microsoft: print(f'So {all_(now):,} of the {size_:,} bytes come from source, in each part no fewer than in the last accepted run' * (not A.accept))
    elif not good: print(f'NOT AS IT MUST BE: ' + ('' if same else 'the file is not equal; ') + f'{len(buts)} lines BUT above; {all_(now):,} bytes come from source')
    return int(not good)

if __name__ == '__main__':
    try: sys.exit(main())
    except Failed as e: print(f'NO FILE WAS MADE: {e}'); sys.exit(2)
    except SystemExit: raise
    except BaseException as e:
        if type(e).__name__ == 'Failed': print(f'NO FILE WAS MADE: {e}'); sys.exit(2)          # without.py's
        import traceback; traceback.print_exc(); print(f'NO FILE WAS MADE: {type(e).__name__} {e}'); sys.exit(2)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
