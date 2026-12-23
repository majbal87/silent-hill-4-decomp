"""A program of your own: compiles the sources AS THEY ARE and links them with Microsoft's original linker and libraries. No code and no
data of the game's program is put back in, so what you change in src/ is changed in the program (docs/changing-the-game.md).
  python3 -I tools/link/own.py                   -> work/own/sh4-own.exe, with sh4-own.pdb and sh4-own.map (names for a debugger)
  python3 -I tools/link/own.py --without-edits   -> work/own/sh4-own-2004.exe: without the changes made after Konami (GOG_EDITS is not set,
                                                 and ole32.dll is imported, not GOG's dshow.dll): the program of 2004 with its faults, as far as it can be
                                                 known: of the 28 places changed since then 19 are inferred, and the manifest is the later one
  python3 -I tools/link/own.py --tree FOLDER     another copy of the project's src and include, for a trial
  python3 -I tools/link/own.py --test            the check of the checks: plants sixteen changes and faults in a copy; each must be reported
Beside it: .txt, the report with all lists in full, and .tsv, every function: where it is now, where the game has it. Those of the run before are
kept as sh4-own.before.txt and sh4-own.before.tsv, so that two runs can be compared: diff work/own/sh4-own.before.txt work/own/sh4-own.txt

final.py and konami.py are another thing: they build Konami's program to prove the sources, and give the game's bytes to whatever differs.

What is made, and from what:
  1. The sources are copied and compiled (build.py: with the compiler Konami used, Microsoft's, and the same settings). A file that names GOG_EDITS, or whose headers do, is
     compiled a second time with it set: the 27 places that somebody changed in the finished program after Konami, written as C (docs/hand-edits.md).
  2. LINK.EXE gets our objects in the game's order (a file the game does not have: behind them), then the original libraries.
     They are not optional here: tools/link/libs.py says what is missing. The 28th place: the six functions of ole32.dll are imported from
     dshow.dll, a file GOG lays beside the program; the import library for it is ole32.lib with the other name (same length).
  3. From your copy of the game's program come only the resources: the messages of fatal errors in six languages, the mouse pointer, the icon, the
     version, the manifest (it tells Windows that the program knows about large screens). Their addresses are links here, so they may lie anywhere.
     The two pictures in the game's data (model.PICTURES) are left out: nothing in the program points at them.
Then the result is read back and checked; any of this ends with "CHECK FAILED" and exit status 1:
  - every link in every piece of code and data leads to the thing whose name stands in the object; none leads into nowhere
  - each function is laid beside the game's, addresses masked and followed (a link must lead to the same thing in both). What is not the same
    is listed by name: changed by GOG_EDITS, changed by you, new, no longer there. All others are the same but for addresses.
  - sections, header, resources, entry point, the lists of functions that run before WinMain, the imports
  - wibo loads a copy that ends at its first instruction: so the file can be loaded and its tables of imports read. The game is NOT started.
  - the places where the sources lean on something that moving things about could break (LEANS below, and numbers used as addresses)
Exit status 0: made, and all checks passed. 1: made, but look at what a check says. 2: not made. That the program RUNS is shown by none of this."""
import sys, os, re, struct, subprocess, pathlib, collections, shutil, hashlib, tempfile, atexit, time
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import coff
OUT = coff.R / 'work/own'; coff.WORK = OUT / 'build'          # a folder of its own; before the other tools are loaded, which take it from there
import build as B, model, libs as LB, whole as WH, konami as KON
from model import *
from mkobj import write_obj, RDATA

SWITCH = 'GOG_EDITS'
W = R / 'toolchain/wibo/wibo'; LINK = R / 'toolchain/msvc7.0/Bin/LINK.EXE'
# what GOG's dshow.dll of the version 1.0 GOG v7 (87116) gives out (read from the file)
DSHOW = {'CoCreateGuid', 'CoCreateInstance', 'CoCreateInstanceEx', 'CoFreeUnusedLibraries', 'CoInitialize', 'CoInitializeEx', 'CoTaskMemAlloc', 'CoTaskMemFree', 'CoUninitialize'}

# Where the sources read beyond a variable, into whatever stands beside it. All were made by Konami's developers, by mistake, and do no harm as
# long as the same bytes stand there: (file, variable, from, to: bytes from its beginning, what happens). The check: the bytes there are the
# game's. If one fails, give the variable what it lacks (an end mark, one entry less in the loop) instead of keeping the order.
LEANS = [
    ('src/sh4/sys/sound/sf_sound.c', 'labelTable', 16, 28, 'sdCheckMenuVolume looks for a -1 that the table does not have, and finds it in seqMan behind it'),
    ('src/sh4/game/eileen/eileen_event.c', 'forest_words', 800, 804, 'ForestReadEventCreate goes over 17 entries, and there are 16: the scene of the 17th is a number in insane_types'),
    ('src/sglib/renderer/TErender/model3_env.c', 'test_kinds', -16, -12, 'Model3EnvSetTEST takes the number in front of the table when it does not find a value')]

GAMEFILES = set((R / 'tools/link/ready.txt').read_text().split())          # the files the game was made of

class Stop(Exception): pass
def stop(msg): raise Stop(msg)

# ---------------------------------------------------------------------------------------------------------------------------------
# 1. the sources, compiled
def copy_of(tree):
    F_ = B.F; F_.mkdir(parents=True, exist_ok=True)
    for d in ('src', 'include'): subprocess.run(['rsync', '-a', '--delete', str(tree / d), str(F_) + '/'], check=True)
    if not (F_ / 'toolchain').exists(): (F_ / 'toolchain').symlink_to(R / 'toolchain')
    (F_ / 'WHEN').write_text(time.strftime('%Y-%m-%d %H:%M:%S') + '\n')

def compile_all(tree, say):
    B.freeze = lambda: copy_of(tree); argv = sys.argv; sys.argv = ['build.py']
    import io, contextlib
    log = io.StringIO()
    try:
        with contextlib.redirect_stdout(log): B.main()
    finally: sys.argv = argv
    bad = [l for l in log.getvalue().split('FAILED ')[1:]]
    if bad: stop('the compiler refused ' + '\n'.join(re.split(r'\n\d+ (?:objects|done)', l)[0].strip() for l in bad)[:3000])
    n = re.search(r'(\d+) source files, (\d+) to compile', log.getvalue()); say(f'{n[1]} source files, {n[2]} compiled now' if n else log.getvalue().strip())

def names_switch(c):
    """does the file, or a header it reaches, name the switch?"""
    seen = set(); todo = [c]
    while todo:
        p = todo.pop()
        if p in seen: continue
        seen.add(p)
        if re.search(rf'\b{SWITCH}\b', p.read_text(errors='replace')): return True
        todo += [q for x in B.includes(p) for q in (p.parent / x, B.F / 'include' / x) if q.is_file()]
    return False

def compile_with_switch(M):
    """{source: its object's bytes, compiled with GOG_EDITS}: only the files that name it"""
    out = {}; flags = B.FLAGS
    for un in M.units:
        if un.lib or not names_switch(un.src): continue
        if un.rel in LB.REAL_HEADERS: out[un.rel] = LB.with_headers(B.F, un.rel, un.flags.split() + ['/D' + SWITCH]).read_bytes(); continue
        try: B.FLAGS = flags + ['/D' + SWITCH]; o, log = B.compile_one(un.src, un.tie, B.F / 'edits' / un.rel.replace('/', '_').rsplit('.', 1)[0] / 'e.obj')
        finally: B.FLAGS = flags
        if o is None: stop(f'the compiler refused {un.rel} with {SWITCH} set:\n{log[-1500:]}')
        out[un.rel] = o.read_bytes()
    return out

def warnings_of(rels, switch):
    """what the compiler says about files you changed: a function nobody declared, a variable without a value, a way out without a result"""
    out = []
    for rel in rels:
        c = B.F / rel; p = subprocess.run([W, B.CL, '/nologo', '/c', '/W4', *B.FLAGS, *(['/D' + SWITCH] if switch else []), *B.extra(c), '/Iinclude', '/Itoolchain/msvc7.0/Include', '/Fowarnings.obj', rel], cwd=B.F, capture_output=True, text=True, errors='replace')
        for l in (p.stdout + p.stderr).splitlines():
            m = re.search(r'\((\d+)\) : warning (C4013|C4700|C4701|C4715|C4716|C4133|C4047|C4024): (.*)', l)
            if m: out.append(f'{rel}, line {m[1]}: {m[3]}')
    (B.F / 'warnings.obj').unlink(missing_ok=True); return sorted(set(out))

# ---------------------------------------------------------------------------------------------------------------------------------
# what the game's program says about these sources: which function, constant and variable of ours stands where in it
class Sources(Model):
    """The model of the link tools for sources that may have been changed. (known.tsv names places of pieces that nothing points at, and stops
    when their bytes are others: here a changed piece keeps its place. removed.tsv is for the proven build only.)"""
    def place_code(s):
        kn = model.known
        def fitting():
            K = kn(); P = {(un.rel, p.name): p for un in s.units for p in un.pieces}
            return {k: a for k, a in K.items() if k not in P or s.is_same(P[k], a)}
        model.known = fitting
        try: super().place_code()
        finally: model.known = kn
        for k, a in kn().items():
            for un in s.units:
                if un.rel == k[0]:
                    for p in un.pieces:
                        if p.name == k[1] and p.addr is None and (p.kind == '.bss') == (a >= BSS0): p.addr = a; p.how = 'pc'

    def link_order(s):          # a file of yours has no place in the game: it must not be counted among those that have (fit_order)
        super().link_order(); s.order = [un for un in s.order if un.lib or un.rel in GAMEFILES]
        for un in s.units: un.index = None
        for i, un in enumerate(s.order): un.index = i

# ---------------------------------------------------------------------------------------------------------------------------------
# 2. and 3. the link
def resources(exe, path):
    """the resources of the player's copy as an object whose addresses are links (in the program they are counted from its start)"""
    a, b = WH.RSRC; d = bytearray(exe.rd(a, b - a)); leaves = []
    def walk(o, depth):
        if depth > 3: stop('the resources of work/sh4.exe have a form this tool does not know')
        named, ids = struct.unpack_from('<HH', d, o + 12)
        for i in range(named + ids):
            n, to = struct.unpack_from('<II', d, o + 16 + 8 * i)
            walk(to & 0x7fffffff, depth + 1) if to >> 31 else leaves.append(to)
    walk(0, 1); first = min(struct.unpack_from('<I', d, o)[0] for o in leaves) + coff.BASE - a; rel = []
    for o in leaves:
        at = struct.unpack_from('<I', d, o)[0] + coff.BASE - a - first
        if not 0 <= at < b - a - first: stop('a resource of work/sh4.exe lies outside its section')
        struct.pack_into('<I', d, o, at); rel.append((o, '_resources', 7))          # 7: counted from the program's start
    # (by these two names, as Microsoft's converter gives them: under the plain name .rsrc the linker crashes. whole.py)
    write_obj(path, [dict(name='.rsrc$01', flags=RDATA, align=4, data=bytes(d[:first]), relocs=rel), dict(name='.rsrc$02', flags=RDATA, align=4, data=bytes(d[first:]))], [('_resources', 2, 0, 2)])

def finish(path, pdb, ident):
    """the same sources give the same file: in place of the time of the link stands a number made of what was linked, and of the .pdb only its name (a debugger
    looks for it beside the program)"""
    e = coff.Exe(path); b = bytearray(e.b); pe = struct.unpack_from('<I', b, 60)[0]; a, n = directory(e, 6); o = e.off(coff.BASE + a); size, _, at = struct.unpack_from('<3I', b, o + 16)
    if n != 28 or b[at:at + 4] != b'RSDS' or b[at + 4:at + 20] != ident: stop('the debug record is not where the linker says')
    b[pe + 8:pe + 12] = b[o + 4:o + 8] = ident[:4]; b[at + 24:at + size] = pdb.encode().ljust(size - 24, b'\0'); path.write_bytes(b)

class Own: pass
def link(M, L, edits, switch, name, say):
    D = coff.WORK / 'link'; shutil.rmtree(D, ignore_errors=True); D.mkdir(parents=True); K = Own(); K.D = D; K.open_links = {}; K.parts = []; L = dict(L)
    # ---- our objects: the game's files in the game's order, then files the game does not have
    order = [un for un in M.order if not un.lib]; K.newfiles = [un for un in M.units if not un.lib and un.index is None]; K.units = []; K.objname = {}; K.twin = {}
    if switch:
        d = L['ole32.lib'].read_bytes().replace(b'ole32', b'dshow'); (D / 'dshow.lib').write_bytes(d); L['ole32.lib'] = D / 'dshow.lib'
    for i, un in enumerate(order + K.newfiles):
        v = un
        if un.rel in edits: v = Unit(); v.rel = un.rel; v.src = un.src; v.index = un.index; v.obj = Obj(un.obj.path, edits[un.rel]); M.cut(v)
        f = f'{i:03d}_' + re.sub(r'\W+', '_', un.rel[4:]) + '.obj'; (D / f).write_bytes(v.obj.b); K.objname[f.lower(), f] = v; K.units.append(v); K.twin[id(v)] = un
    # ---- what of the libraries comes in, and names that nobody defines
    taken, missing = LB.take([(un, un.obj) for un in K.units], L)
    if missing:
        who = lambda n: ', '.join(sorted({un.rel for un in K.units for y in un.obj.symbols if y and y.name == n and y.sec == 0})[:4]) or 'the libraries'
        stop('names that are used and that neither the sources nor the libraries define:\n' + '\n'.join(f'   {plain(n)}, used in {who(n)}' for n in missing[:40]))
    byname = {(un.lib, un.member): un for un in M.libunits}
    for t in taken:
        if t.obj is None or any(x.name.startswith('.idata') for x in t.obj.sections): continue
        un = byname.get((t.lib, t.member)) or M.lib_unit(t.lib, t.member, t.data); un.index = None
        lib = 'dshow.lib' if switch and t.lib == 'ole32.lib' else t.lib; K.objname[lib.lower(), t.member] = un; K.units.append(un); K.twin[id(un)] = un
    # ---- the rest: resources, libraries, the .pdb (in /tmp, because the linker writes its whole path into the program: see finish)
    resources(M.exe, D / 'resources.obj')
    for n in LB.ORDER:
        if not (switch and n == 'ole32.lib'): shutil.copyfile(L[n], D / n)
    h = hashlib.sha256()          # (not the objects as they are: the compiler writes the time and your folder into them)
    for un in K.units:
        for p in un.pieces: h.update(repr((p.name, p.size, p.data, [(off, t, un.obj.symbols[k].name) for off, k, t in p.relocs])).encode())
    ident = h.digest()[:16]; WH.identifier(D, ident)
    tmp = pathlib.Path(tempfile.mkdtemp(prefix='sh4-own-', dir='/tmp')); atexit.register(shutil.rmtree, tmp, ignore_errors=True); pdb = tmp / (name + '.pdb')
    (D / 'link.rsp').write_text('\n'.join(['/NOLOGO', '/NODEFAULTLIB', '/INCREMENTAL:NO', '/SUBSYSTEM:WINDOWS', '/BASE:0x400000', '/FIXED', '/OPT:REF', '/OPT:ICF', '/DEBUG',
        f'/PDB:Z:\\tmp\\{tmp.name}\\{name}.pdb', '/MAP:out.map', '/OUT:out.exe', *[f_ for f, f_ in K.objname if f_.endswith('.obj') and (D / f_).exists() and f == f_.lower()], 'resources.obj',
        *['dshow.lib' if switch and n == 'ole32.lib' else n for n in LB.ORDER]]) + '\n')
    p = subprocess.run([W, LINK, '@link.rsp'], cwd=D, capture_output=True, text=True, errors='replace')
    msg = [l for l in (p.stdout + p.stderr).splitlines() if l.strip() and 'LNK4099' not in l and not ('LNK4089' in l and 'OLEAUT32' in l)]          # 4099: a library without its .pdb; 4089: only code of strmbase.lib that is left out asks for OLEAUT32
    if p.returncode or not all(f.exists() for f in (D / 'out.exe', D / 'out.map', pdb)): stop('LINK.EXE made no program:\n' + '\n'.join('   ' + l[:300] for l in msg[:30]))
    finish(D / 'out.exe', name + '.pdb', ident); K.messages = msg; shutil.copyfile(pdb, D / 'out.pdb'); say(f'{len(order)} files of the game' + (f' and {len(K.newfiles)} new ones' if K.newfiles else '') + f', {len(edits)} of them with {SWITCH}' * bool(switch) + f'; {len([t for t in taken if t.obj])} members and {len([t for t in taken if t.imp])} imports of the libraries')
    return K

# ---------------------------------------------------------------------------------------------------------------------------------
# the result, read back
class Reader:
    """where things are in the new program and in the game's, and whether two pieces are the same but for addresses"""
    def __init__(s, M, K):
        s.M = M; s.K = K; KON.read_result(M, K); s.out = K.out; s.exe = M.exe; s.q = {}; s.memo = {}
        s.abs = {y.name: y.value for un in K.units for y in un.obj.symbols if y and y.sec == -1 and y.cls == 2}          # names that are plain numbers (the C runtime's __except_list)
        for un in K.units:                          # each piece of the new program and its twin in the model of the switched-off sources
            u_ = K.twin[id(un)]
            if u_ is un:
                for p in un.pieces: s.q[id(p)] = p
                continue
            keys = {k: p for k, p in s.keys(u_)}
            for k, p in s.keys(un): s.q[id(p)] = keys.get(k)
        for un in K.units:                          # (read_result takes a merged piece's place from the first link that names it, without a look at the bytes)
            for p in un.pieces:
                if id(p) in K.named and id(p) not in K.landed and not (s.bytes_at(s.out, p, K.named[id(p)]) and p.comdat != 5): del K.named[id(p)]
        s.settle(); s.tell_apart(); s.settle()

    def keys(s, un):
        n = collections.Counter()
        for p in un.pieces:
            own = un.bysec.get(p.sec.assoc) if p.comdat == 5 else None
            k = (p.group, p.name if p.comdat and p.comdat != 5 and not p.name.startswith('$') else '', own.name if own else ''); n[k] += 1; yield (*k, n[k]), p

    def settle(s):
        """pieces without a name in the linker's lists that were merged into an identical one: found by the links that lead to them"""
        again = True; N = s.K.named
        while again:
            again = False
            for un in s.K.units:
                for p in un.pieces:
                    a = s.K.landed.get(id(p))
                    if a is None or p.data is None: continue
                    for off, k, t in p.relocs:
                        y = un.obj.symbols[k]; tp = un.bysec.get(y.sec) if y.sec > 0 else None
                        if tp is None or id(tp) in N or tp.comdat == 2 and tp.name in s.K.cname: continue
                        to = s.leads(s.out, p, a, off, t) - y.value
                        s.memo.clear()
                        if s.bytes_at(s.out, tp, to) and not s.links(s.out, s.new, tp, to): N[id(tp)] = to; again = True

    def tell_apart(s):
        """The linker's list of pieces has no names, and KON.read_result goes by size and checksum. Pieces of one file with the same bytes that differ only
        in their links (two small functions, each calling another one) can be taken for each other: here the names in the map and the links decide."""
        L = s.K.landed; N = s.K.named; mapname = {id(un): f[1] if f[0] == f[1].lower() else f'{f[0][:-4]}:' + f[1].replace('\\', '/').split('/')[-1] for f, un in s.K.objname.items()}
        for turn in range(4):
            moved = 0
            for un in s.K.units:
                same = collections.defaultdict(list)
                for p in un.pieces:
                    if p.data is not None and p.relocs: same[p.group, p.data, tuple((off, t) for off, k, t in p.relocs)].append(p)
                for P in same.values():
                    A = [(p, L[id(p)]) for p in P if id(p) in L]
                    if len(P) < 2 or not A: continue
                    at = lambda q, a: any(s.K.by.get((mapname[id(un)], y.name)) == a + y.value for y in q.syms)          # the map has its name there
                    if all(not s.links(s.out, s.new, p, a) and (at(p, a) or not any(at(q, a) for q in P)) for p, a in A): continue
                    free = list(P); now = {}
                    for by_name in (True, False):
                        for p, a in A:
                            if a in now: continue
                            q = next((q for q in free if at(q, a)), None) if by_name else next((q for q in [p, *free] if q in free and not s.links(s.out, s.new, q, a)), None)
                            if q is not None: now[a] = q; free.remove(q)
                    for p, a in A:
                        if a not in now and p in free: now[a] = p; free.remove(p)
                    if len(now) != len(A) or all(now[a] is p for p, a in A): continue
                    for p in P: L.pop(id(p), None); N.pop(id(p), None)
                    for a, p in now.items(): L[id(p)] = N[id(p)] = a
                    moved += 1
            s.memo.clear()
            if not moved: break
            s.settle()

    @staticmethod
    def leads(e, p, a, off, t):
        """where the link at a + off leads in a program, what our object adds to it taken off"""
        d = e.rd(a, p.size).ljust(p.size, b'\0'); v = struct.unpack_from('<I', d, off)[0]; add = struct.unpack_from('<i', p.data, off)[0]
        return ((a + off + 4 + v if t == 0x14 else v + (coff.BASE if t == 7 else 0)) - add) & 0xffffffff

    @staticmethod
    def bytes_at(e, p, a):
        """are the bytes of the piece, links left out, those of the program at a?"""
        if p.data is None: return True
        g = e.rd(a, p.size)
        if not g and any(p.data): return False
        g = g.ljust(p.size, b'\0'); pos = 0
        for off in sorted(r[0] for r in p.relocs):
            if p.data[pos:off] != g[pos:off]: return False
            pos = off + 4
        return p.data[pos:] == g[pos:]

    def new(s, un, y):
        """where a symbol of an object is in the new program, or None"""
        if y.sec > 0:
            p = un.bysec.get(y.sec); a = s.K.named.get(id(p)) if p is not None else None
            if a is not None: return a + y.value
        if y.sec == -1 or y.sec == 0 and y.name in s.abs: return s.abs.get(y.name, y.value)
        c = s.K.cname.get(y.name)
        if c: return c[0]
        return s.new(un, un.obj.symbols[u(y.aux, 'I', 0)[0]]) if y.cls == 105 else None

    def old(s, un, y):
        """where the game has it, or None (it does not have it, or nothing shows where)"""
        if y.sec <= 0 and y.name in s.abs: return s.abs[y.name]
        v = s.K.twin[id(un)]
        if v is un: return s.M.game_addr(un, y)
        if y.sec <= 0: return s.M.game_addr(v, y)
        p = un.bysec.get(y.sec); q = s.q.get(id(p)) if p is not None else None
        if y.cls == 2:
            z = next((z for z in v.obj.symbols if z and z.cls == 2 and z.name == y.name), None); return s.M.game_addr(v, z) if z else None
        if q is None: return None
        z = next((z for z in q.syms if z.name == y.name and z.value == y.value), None) or next((z for z in q.syms if z.name == y.name), None)
        if z is not None: return s.M.game_addr(v, z)
        return q.addr + y.value if q.addr is not None and q.data == p.data else None

    def right(s, e, where, un, y, to, depth=0):
        """does an address in program e hold what the symbol names? Either it is where that thing is, or an identical copy that the linker kept in its place"""
        a = where(un, y)
        if a == to: return True
        p = un.bysec.get(y.sec) if y.sec > 0 else None
        if p is None and y.name in s.M.defs and s.M.defs[y.name][0][1].comdat: un, p, y = s.M.defs[y.name][0]
        if p is None or p.kind == '.bss' or p.size > 4096 or depth > 6 or not p.comdat and p.group in ('.data', '.rdata') and not any(z.name.startswith('$') for z in p.syms): return False
        k = (id(e), id(p), to - y.value)
        if k not in s.memo:
            s.memo[k] = True          # a ring of links: right, if the rest is
            s.memo[k] = s.bytes_at(e, p, to - y.value) and all(s.right(e, where, un, un.obj.symbols[i], s.leads(e, p, to - y.value, off, t), depth + 1) for off, i, t in p.relocs)
        return s.memo[k]

    def links(s, e, where, p, a):
        """the links of a piece at a that do not lead where the object's names say: [(offset, name, where it leads)]"""
        un = p.unit; return [(off, un.obj.symbols[k].name, to) for off, k, t in p.relocs for to in [s.leads(e, p, a, off, t)] if not s.right(e, where, un, un.obj.symbols[k], to)] if p.data is not None else []

    def the_games(s, p):
        """None: the piece is the game's but for addresses. Else in words what differs"""
        q = s.q.get(id(p)); g = q.addr if q is not None else None
        if g is None:          # the game may have it as another one of the file's pieces: the same bytes and links, of which each linker kept one
            for z in p.unit.pieces:
                q = s.q.get(id(z)) if z is not p and z.group == p.group and z.data == p.data else None
                if q is not None and q.addr is not None and s.bytes_at(s.exe, p, q.addr) and not s.links(s.exe, s.old, p, q.addr): return None
            return 'not in the game'
        if p.kind == '.bss' and any(s.exe.rd(g, p.size)): return 'other contents'          # all zeros here, and the game has values there
        if p.kind == '.bss':          # without contents: only the places of the variables and the room up to the next file's block can tell
            if not hasattr(s, 'bss'): s.bss = sorted({z.addr for un in s.M.units for z in un.pieces if z.kind == '.bss' and z.addr is not None} | {LIBBSS0})
            i = bisect.bisect_right(s.bss, g); room = s.bss[i] - g if i < len(s.bss) else p.size
            return None if q.size == p.size and len(q.votes) < 2 and 0 <= room - p.size < 32 else 'other variables'
        if q.size != p.size or not s.bytes_at(s.exe, p, g): return f'{q.size:,} bytes before, {p.size:,} now' if q.size != p.size and q is not p else 'other instructions' if p.kind == '.text' else 'other contents'
        bad = s.links(s.exe, s.old, p, g)
        return None if not bad else 'uses something else: ' + ', '.join(sorted({plain(n) for o, n, t in bad})[:4])

def variables(p):
    """the variables of a block: [(name, from, to, symbol)]"""
    ys = sorted({y.value: y for y in p.syms if y.name != p.sec.name and not y.name.startswith('.')}.values(), key=lambda y: y.value)
    return [(y.name, y.value, b.value if b else p.size, y) for y, b in zip(ys, ys[1:] + [None])]

def nice(n):
    m = re.match(r'\?(\w+)@\?\w+\?\?(\w+)@', n); return f'{m[1]} in {m[2]}' if m else plain(n)

# ---------------------------------------------------------------------------------------------------------------------------------
# A tie (docs/open-functions.md) comes out of the same source with a few instructions in another order, or with two variables in each other's place
# on the stack. Only that is no change. Everything else in such a function is one, and is reported as in any other function.
def disassemble(codes):
    """for each piece of code: [(offset, length, text)], by the disassembler of Apple's command line tools; None if it is not there"""
    out = []
    with tempfile.TemporaryDirectory(prefix='sh4-own-') as d:
        for i, c in enumerate(codes):
            f = pathlib.Path(d) / f'{i}.obj'; write_obj(f, [dict(name='.text', data=bytes(c), flags=0x60000020)], [('_f', 1, 0, 2)])
            try: t = subprocess.run(['xcrun', 'llvm-objdump', '-d', '--x86-asm-syntax=intel', f], capture_output=True, text=True, errors='replace')
            except OSError: return None
            L = [(int(m[1], 16), len(m[2].split()), ' '.join(re.sub(r'<[^>]*>|#.*', '', m[3]).split())) for m in re.finditer(r'^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} ?)+?) *\t(.*)$', t.stdout, re.M)]
            if t.returncode or sum(n for a, n, x in L) != len(c): return None
            out.append(L)
    return out

def tables(L, code, base):
    """the jumps by a table: {offset of the jump: [offsets it can lead to]}, and where the tables begin: behind the last instruction. base: the address of the code"""
    T = {a: int(m[1], 16) - base for a, n, x in L for m in [re.match(r'jmp dword ptr \[4\*\w+ \+ (0x[0-9a-f]+)\]$', x)] if m}; end = min([t for t in T.values() if 0 <= t < len(code)], default=len(code)); out = {}
    for a, t in T.items():
        if a >= end or not end <= t: continue
        out[a] = []
        while t + 4 <= len(code) and 0 <= (v := struct.unpack_from('<I', code, t)[0] - base) < end and t not in [q for z, q in T.items() if z != a and q > T[a]]: out[a].append(v); t += 4
    return out, end

def in_blocks(L, by_table):
    """The code cut where a jump leaves or arrives -> {offset of the block: Counter of (length, instruction)}, and a Counter that tells the variables on
    the stack apart without their places: for each instruction that reads a place, which instructions may have written what it finds there; for a place whose
    address is taken, all that is done with it. Jumps are named by where they lead, places on the stack only as such."""
    to = {a: int(m[1], 16) for a, n, x in L for m in [re.match(r'(?:j\w+|loop\w*)\s+(0x[0-9a-f]+)$', x)] if m}
    heads = sorted({0, *to.values(), *sum(by_table.values(), [])} | {a + n for a, n, x in L if x.startswith(('j', 'ret', 'loop'))}); frame = len(L) > 1 and L[0][2] == 'push ebp' and L[1][2] == 'mov ebp, esp'
    blocks = collections.defaultdict(collections.Counter); does = collections.defaultdict(list); after = {}; taken = collections.defaultdict(collections.Counter); down = 0; at = {}; b = 0          # down: how far esp stands below its place at the start
    for a, n, x in L:
        if a in heads: b = a
        down = at.get(a, down); used = []
        def place(m):
            v = int(m[4] or '0', 0) * (-1 if m[3] == '-' else 1); used.append((m[1], v - (down if m[1] == 'esp' else 0))); return f'[{m[1]}{m[2] or ""} PLACE]'
        y = re.sub(r'\[(esp%s)((?: \+ (?!0x)[a-z]\w*(?:\*\d)?)?)(?: ([+-]) (0x[0-9a-f]+|\d+))?\]' % ('|ebp' if frame else ''), place, x); me = (b, n, y); blocks[b][n, y] += 1
        for w in used:
            only = re.match(r'(?:mov\w*|fstp?|fistp?|set\w+|pop) (?:\w+ ptr )?\[', y) is not None          # it writes the place and does not read it
            does[b].append((w, me, not only, only or re.match(r'(?:add|sub|and|or|xor|inc|dec|neg|not|sh[lr]|sar|xchg) (?:\w+ ptr )?\[', y) is not None))
            if y.startswith('lea'): taken[w]
        if x.startswith('push'): down += 4
        elif x.startswith('pop'): down -= 4
        m = re.match(r'(add|sub) esp, (-?(?:0x)?[0-9a-f]+)$', x)
        if m: down += int(m[2], 0) * (1 if m[1] == 'sub' else -1)
        for t in [to[a]] if a in to else by_table.get(a, ()): at.setdefault(t, down)
        after[b] = [] if x.startswith('ret') else ([to[a]] if a in to else by_table.get(a, list(heads)) if x.startswith('jmp') else []) + ([] if x.startswith('jmp') else [a + n])
    came = collections.defaultdict(lambda: collections.defaultdict(set)); todo = [0]; done = set(); reads = collections.defaultdict(set)          # which writes reach the start of a block
    while todo:
        b = todo.pop(); now = {w: set(v) for w, v in came[b].items()}; done.add(b)
        for w, me, read, write in does[b]:
            if read: reads[w, me] |= now.get(w) or {'the start'}
            if write: now[w] = {me}
        for c in after.get(b, ()):
            if c not in blocks: continue
            new = [w for w, v in now.items() if not v <= came[c][w]]
            for w in new: came[c][w] |= now[w]
            if new or c not in done: todo.append(c)
    for b in does:
        for w, me, read, write in does[b]:
            if w in taken: taken[w][me] += 1
    return dict(blocks), [[(me, 1), *((x, 0) for x in v)] for (w, me), v in reads.items()] + [list(c.items()) for c in taken.values()]

def same_but_order(ours, game, base, alike):
    """Do two pieces of code have the same instructions, with the same numbers and links, and differ only in their order between two jumps or in which
    variable has which place on the stack? The links of ours are filled in as the game would have them; base is the
    address the game has the function at. alike(number, number of the game): do both lead to
    the same thing, though the addresses are two? None: no disassembler"""
    if len(ours) != len(game): return False
    L = disassemble([ours, game])
    if L is None: return None
    (S, x), (T, y) = tables(L[0], ours, base), tables(L[1], game, base)
    if S != T or x != y or ours[x:] != game[y:]: return False
    (A, P), (B, Q) = (in_blocks([q for q in l if q[0] < x], S) for l in L)
    if A.keys() != B.keys(): return False
    same = {}
    for b in A:
        a, g = A[b] - B[b], B[b] - A[b]; left = list(g.elements())
        for n, x in a.elements():
            m = re.search(r'0x[0-9a-f]{6,}', x)          # an address: the same instruction with one that leads to an identical copy will do
            z = next((z for z in left if m and z[0] == n and (h := re.fullmatch(re.escape(x[:m.start()]) + r'(0x[0-9a-f]+)' + re.escape(x[m.end():]), z[1])) and alike(int(m[0], 16), int(h[1], 16))), None)
            if z is None: return False
            left.remove(z); same[b, n, x] = (b, *z)
        if left: return False
    return collections.Counter(frozenset((same.get(w, w), k) for w, k in x) for x in P) == collections.Counter(map(frozenset, Q))

def only_order(Rd, p, g):
    """is a tie the game's function at g but for the order? (same_but_order)"""
    un = p.unit; d = bytearray(p.data); names = collections.defaultdict(list); n = len(d); behind = Rd.exe.rd(g + n, -(g + n) % 16)
    if behind.strip(b'\x90') and behind.strip(b'\xcc'): return False          # the game's function is longer
    for off, k, t in p.relocs:
        y = un.obj.symbols[k]; to = g + y.value if y.sec == p.sec.num else Rd.old(un, y)
        if to is None: return False          # something the game does not have
        v = to + struct.unpack_from('<i', d, off)[0]; names[v & 0xffffffff if t != 0x14 else (v - g) & 0xffffffff].append((y, to))
        struct.pack_into('<I', d, off, (v - (g + off + 4) if t == 0x14 else v - (coff.BASE if t == 7 else 0)) & 0xffffffff)
    alike = lambda v, w: any(Rd.right(Rd.exe, Rd.old, un, y, (to + w - v) & 0xffffffff) for y, to in names.get(v, ()))
    return same_but_order(bytes(d), Rd.exe.rd(g, n), g, alike)

# ---------------------------------------------------------------------------------------------------------------------------------
def changed_block(M, K, Rd, un, p, q, base):
    """A file's block of variables that is another one than the game's, variable by variable: [(name, its place in the block, where the game has it, what is
    different or None)]. Where the game has a variable is shown by the links of matching code; one that no such link names is looked for at its distance
    from the nearest places that are known, before and behind it. The game's block as a whole begins at base.room (model.fit_order)."""
    V = variables(p); known = {}; out = []; old = {n: x for n, x, y, z in variables(q)} if q is not None else {}
    for i, (n, x, y, z) in enumerate(V):
        if n in old and q.symvotes.get(old[n]): known[i] = q.symvotes[old[n]].most_common(1)[0][0]
    marks = [(V[i][1], a) for i, a in known.items()]
    if base.room and p.group == '.data':
        marks.append((0, base.room[0]))
        if 0 <= base.room[1] - base.room[0] - p.size < 16: marks.append((p.size, base.room[0] + p.size))
    marks.sort()
    def there(i, ga):
        n, x, y, z = V[i]
        if p.data is None: return not any(Rd.exe.rd(ga, y - x))          # all zeros here: so must the game's be
        if 0 < known.get(i + 1, 0) - ga < y - x and not any(p.data[x + known[i + 1] - ga:y]): y = x + known[i + 1] - ga          # only the room up to the next one is another
        d = p.data[x:y]; m = {o for off, k, t in p.relocs for o in range(off - x, off - x + 4)}; g = Rd.exe.rd(ga, y - x).ljust(y - x, b'\0')
        return all(c == e for o, (c, e) in enumerate(zip(d, g)) if o not in m) and all(Rd.right(Rd.exe, Rd.old, un, un.obj.symbols[k], ((struct.unpack_from('<I', g, off - x)[0]) - struct.unpack_from('<i', p.data, off)[0]) & 0xffffffff) for off, k, t in p.relocs if x <= off < y)
    for i, (n, x, y, z) in enumerate(V):
        if n.startswith('$'): continue
        ga = known.get(i); how = None
        if ga is not None: how = None if there(i, ga) else 'other contents'
        else:
            before = [a + x - o for o, a in marks if o <= x][-1:]; behind = [a + x - o for o, a in marks if o > x][:1]; sure = before == behind != []          # the same place from both sides: nothing came in between
            if not (sure or p.data is not None) or not any(there(i, a) for a in before + behind): how = 'other contents' if sure else 'new (or nothing in the program shows where the game has it)'
            if sure: ga = before[0]
        out.append((n, x, ga, how))
    return out

def compare(M, K, Rd, edits):
    """every piece of our files in the new program against the game's. Fills K.lists"""
    N = K.lists = collections.defaultdict(list); K.count = collections.Counter(); K.rows = []; ties = set()
    for un in K.units:
        if not un.lib: ties |= set(re.findall(r'^// TIE: (\w+)', un.src.read_text(errors='replace'), re.M))
    K.bad = []; tables = []; names_at = collections.defaultdict(set)
    for un in K.units:
        base = K.twin[id(un)]
        for p in un.pieces:
            a = K.landed.get(id(p)); at = a if a is not None else K.named.get(id(p))
            if p.kind == '.text':
                for y in p.funcs:
                    if at is not None: names_at[at + y.value].add((plain(y.name), un.rel))
            if at is None or a is None and (p.comdat == 2 or p.kind != '.text' or not p.funcs): continue          # not in the program, or only another file's copy of it
            merged = a is None; a = at          # merged: the linker kept another function with the same code in its place
            # ---- is it in the program as our object has it?
            if not Rd.bytes_at(Rd.out, p, a): K.bad.append(f'{un.rel}: {p.nice()[:60]} at {a:#x} has other bytes than its object')
            for off, n, to in Rd.links(Rd.out, Rd.new, p, a): K.bad.append(f'{un.rel}: {p.nice()[:60]}, link at +{off:#x}: {plain(n)} is wanted, it leads to {to:#x}')
            if not merged: K.count['links'] += len(p.relocs); K.count['pieces'] += 1
            # ---- and is it the game's?
            w = Rd.the_games(p); lib = bool(un.lib); q = Rd.q.get(id(p)); g = q.addr if q is not None else None
            if p.kind == '.text' and p.funcs:
                n = p.nice(); K.rows.append((a, p.size, g, 'the same' if w is None else 'new' if g is None else 'changed', n, un.rel))
                if lib: K.count['library functions'] += 1; w and N['library'].append(f'{n[:60]} ({un.rel}): {w}'); continue
                K.count['functions'] += 1
                if w is None: K.count['same functions'] += 1; continue
                by_switch = un is not base and (q is None or q.data != p.data or [(o, un.obj.symbols[k].name.split('$')[0], t) for o, k, t in p.relocs] != [(o, base.obj.symbols[k].name.split('$')[0], t) for o, k, t in q.relocs])
                mine = q is None or q.addr is None or Rd_same(Rd, q) is not None
                if g is None: N['switch' if by_switch and not mine else 'new'].append((un.rel, n, a, g, 'new' if not by_switch or mine else w)); continue
                order = n in ties and mine and only_order(Rd, p, g)
                if order: K.rows[-1] = (*K.rows[-1][:3], 'the same, in another order', *K.rows[-1][4:])
                elif n in ties and mine: w += '; a tie, but more than the order of its instructions is another' if order is False else '; a tie: whether only the order of its instructions is another cannot be said without xcrun llvm-objdump (xcode-select --install)'
                N['ties' if order else 'switch' if by_switch and not mine else 'yours'].append((un.rel, n, a, g, w + (f'; also changed by {SWITCH}' if by_switch and mine else '')))
            elif lib: K.count['library constants and tables'] += 1; w and p.kind != '.bss' and N['library'].append(f'{p.nice()[:60]} ({un.rel}): {w}')
            elif not p.comdat and p.group in ('.data', '.bss', '.rdata'):
                if w is None: K.count['variables'] += len(variables(p)); continue
                for n, x, ga, how in changed_block(M, K, Rd, un, p, q, base):
                    K.count['variables'] += 1
                    if how: N['variables'].append((un.rel, nice(n), K.landed[id(p)] + x, ga, how))
            elif w is None: K.count['constants'] += 1
            elif p.comdat == 5: tables.append((un, p, (un.rel, p.nice()[:60], a, g, w)))          # goes with a function: its table of exceptions
            elif g is None: K.count['new constants'] += 1
            else: N['constants'].append((un.rel, p.nice()[:60], a, g, w))
    # ---- globals without a value, which the linker places one by one
    for n, size in sorted(M.common.items()):
        if n in K.cname and n not in M.ext and n not in M.defs: N['variables'].append(('', nice(n), K.cname[n][0], None, 'new'))
        elif n in K.cname and n not in M.defs and any(M.exe.rd(M.ext[n], size)): K.count['variables'] += 1; N['variables'].append(('', nice(n), K.cname[n][0], M.ext[n], 'other contents'))          # it has a value in the game
    # ---- what the game has and the new program does not
    have = {(un.rel, p.name) for un in K.units for p in un.pieces if id(p) in K.landed or id(p) in K.named} | {('', n) for n in K.cname}
    def twin_there(un, p):          # another function of the file with the same bytes and links is in the program: the linker kept one, and it is all the same which
        return any(z is not p and z.group == p.group and z.data == p.data and [(o, un.obj.symbols[k].name, t) for o, k, t in z.relocs] == [(o, un.obj.symbols[k].name, t) for o, k, t in p.relocs] and (un.rel, z.name) in have for z in un.pieces)
    for un in M.units:
        if un.lib: continue
        for p in un.pieces:
            if p.kind == '.text' and p.role == 'held' and p.plain and p.funcs and (un.rel, p.name) not in have and ('', p.name) not in have and not twin_there(un, p): N['gone'].append((un.rel, p.nice(), None, p.addr, ''))
    # ... because the only ones that used it are changed by the switch: not your doing
    new_text = {(q[0], q[1]) for q in N['switch']}; again = True
    while again:
        again = False
        for q in list(N['gone']):
            users = [(un.rel, p.nice()) for un in M.units if not un.lib for p in un.pieces if p.role == 'held' or p.kind == '.text' for o, k, t in p.relocs if plain(un.obj.symbols[k].name) == q[1] and p.nice() != q[1]]
            if users and all(x in new_text for x in users): N['gone'].remove(q); N['gone by switch'].append(q); new_text.add((q[0], q[1])); again = True
    changed = {(q[0], q[1]) for k in ('switch', 'yours', 'new') for q in N[k]}
    for un, p, q in tables:
        if (un.rel, un.bysec[p.sec.assoc].nice()) not in changed: N['constants'].append(q)
    for un in M.units:
        for a, n in ([] if un.lib else un.missing): N['gone'].append((un.rel, n, None, a, 'its // PC line is there, the function is not'))
    K.names_at = names_at

def Rd_same(Rd, q):
    """the_games() for a piece of the switched-off sources itself"""
    if q.kind != '.text' or q.addr is None: return None if q.addr is not None else 'not in the game'
    if not Rd.bytes_at(Rd.exe, q, q.addr): return 'other instructions'
    un = q.unit; return None if all(Rd.right(Rd.exe, lambda v, y: Rd.abs[y.name] if y.sec <= 0 and y.name in Rd.abs else Rd.M.game_addr(v, y), un, un.obj.symbols[k], Rd.leads(Rd.exe, q, q.addr, off, t)) for off, k, t in q.relocs) else 'uses something else'

# ---------------------------------------------------------------------------------------------------------------------------------
# the file as a whole
def directory(e, i):
    b = e.b; pe = struct.unpack_from('<I', b, 60)[0]; return struct.unpack_from('<II', b, pe + 24 + 96 + 8 * i)

def whole_file(M, K, Rd, switch, fail, say):
    e = K.out; g = M.exe; b = e.b; u_ = struct.unpack_from
    # ---- header and sections
    pe = u_('<I', b, 60)[0]; gp = u_('<I', g.b, 60)[0]
    fields = [('machine', 4, '<H'), ('kind of file', 22, '<H'), ('start address', 24 + 28, '<I'), ('system', 24 + 68, '<H'), ('least version of the system', 24 + 48, '<I'), ('DLL flags', 24 + 70, '<H'),
              ('stack', 24 + 72, '<I'), ('stack at once', 24 + 76, '<I'), ('heap', 24 + 80, '<I'), ('heap at once', 24 + 84, '<I')]
    for n, o, f in fields:
        if u_(f, b, pe + o) != u_(f, g.b, gp + o): fail(f'header, {n}: {u_(f, b, pe + o)[0]:#x}, in the game {u_(f, g.b, gp + o)[0]:#x}')
    names = [s_[0] for s_ in e.sec]
    if names != [s_[0] for s_ in g.sec]: fail(f'the sections are {names}, in the game {[s_[0] for s_ in g.sec]}')
    end = coff.BASE; size = u_('<I', b, pe + 24 + 56)[0]
    for nm, va, rs, ro, fl, vs in e.sec:
        if va < end or ro + rs > len(b): fail(f'section {nm} lies over another or beyond the file')
        if fl != next((s_[4] for s_ in g.sec if s_[0] == nm), fl): fail(f'section {nm} has other rights than in the game')
        end = va + vs
    if end > coff.BASE + size: fail('the header gives a size smaller than the sections')
    say('sections: ' + ', '.join(f'{nm} {va:#x} ({vs:,} bytes)' for nm, va, rs, ro, fl, vs in e.sec))
    # ---- entry point
    ent = coff.BASE + u_('<I', b, pe + 40)[0]
    if ent != K.cname.get(ENTRY_NAME, (0,))[0]: fail(f'the entry point {ent:#x} is not WinMainCRTStartup')
    main_ = K.cname.get('_WinMain@16')
    if not main_: fail('there is no WinMain')
    # ---- start-up lists: the same functions in the same order as the game's
    def lists(landed, e, where):
        P = sorted((landed(p), p) for un in K.units for p in un.pieces if p.group.startswith('.CRT') and landed(p) is not None)
        byadd = collections.defaultdict(set)
        for un in K.units:
            for p in un.pieces:
                if p.kind == '.text' and where(p) is not None:
                    for y in p.syms: byadd[where(p) + y.value].add(un.rel.split('#')[0].rsplit('/', 1)[-1] if y.name.startswith('$') else nice(y.name))
        return [(p.group, sorted(byadd.get(v, {f'{v:#x}: nothing known there'}))) for a, p in P for v in struct.unpack(f'<{p.size // 4}I', e.rd(a, p.size).ljust(p.size, b'\0')) if v]
    ours = lists(lambda p: K.landed.get(id(p)), e, lambda p: K.named.get(id(p))); game = lists(lambda p: Rd.q[id(p)].addr if Rd.q.get(id(p)) else None, g, lambda p: Rd.q[id(p)].addr if Rd.q.get(id(p)) else None)
    for a, n in ours:
        if 'nothing known there' in n[0]: fail(f'a start-up list ({a}) holds {n[0]}')
    if [x for x, n in ours] != [x for x, n in game] or any(not set(n) & set(m) for (x, n), (z, m) in zip(ours, game)): K.start_diff = (ours, game)
    say(f'start: entry point {ent:#x} (WinMainCRTStartup), WinMain {main_[0] if main_ else 0:#x}; {len(ours)} functions in the start-up lists, ' + ('others than in the game (see below)' if hasattr(K, 'start_diff') else 'the game\'s, in its order'))
    # ---- imports
    I = {d.lower(): {n or f'#{h}' for n, h, ea, na in fs} for d, fs in coff.imports(e, coff.BASE + directory(e, 1)[0])}; G = {d.lower(): {n or f'#{h}' for n, h, ea, na in fs} for d, fs in coff.imports(g, coff.IMPDIR)}
    if switch: G['dshow.dll'] = G.pop('ole32.dll')
    K.imports = I; diff = [f'{"+" if n in I.get(d, ()) else "-"} {d}: {n}' for d in sorted({*I, *G}) for n in sorted(I.get(d, set()) ^ G.get(d, set()))]
    if switch and I.get('dshow.dll', set()) - DSHOW: fail('GOG\'s dshow.dll has no ' + ', '.join(sorted(I['dshow.dll'] - DSHOW)) + ': Windows would refuse to start the program. Get such a function with GetProcAddress from ole32.dll')
    say(f'imports: {sum(map(len, I.values()))} functions of {len(I)} files, ' + ('the game\'s' + (' (dshow.dll in place of ole32.dll)' if switch else '') if not diff else 'not the game\'s: ' + '; '.join(diff[:12])))
    # ---- resources: the same leaves with the same contents
    def leaves(e, base):
        out = {}
        def walk(o, path):
            d = e.rd(base + o, 16); n, i_ = struct.unpack_from('<HH', d, 12)
            for i in range(n + i_):
                k, to = struct.unpack('<II', e.rd(base + o + 16 + 8 * i, 8))
                if to >> 31: walk(to & 0x7fffffff, path + (k,))
                else: rva, size, cp, z = struct.unpack('<4I', e.rd(base + to, 16)); out[path + (k,)] = e.rd(coff.BASE + rva, size)
        walk(0, ()); return out
    r = directory(e, 2); a = leaves(e, coff.BASE + r[0]) if r[0] else {}; z = leaves(g, WH.RSRC[0])
    if a != z or not all(a.values()): fail('the resources are not those of your copy of the game')
    say(f'resources: {len(a)}, the same as in your copy of the game')
    return diff

def load(K, fail, say):
    """wibo loads a copy of the program whose first instruction ends it"""
    e = K.out; b = bytearray(e.b); pe = struct.unpack_from('<I', b, 60)[0]; o = e.off(coff.BASE + struct.unpack_from('<I', b, pe + 40)[0]); b[o:o + 3] = b'\x33\xc0\xc3'          # xor eax, eax; ret
    f = K.D / 'load.exe'; f.write_bytes(b)
    try: p = subprocess.run([W, f], cwd=K.D, capture_output=True, text=True, errors='replace', timeout=120, env={**os.environ, 'WIBO_DEBUG': '1'})
    except subprocess.TimeoutExpired: fail('wibo did not come back from loading the program'); return
    t = p.stdout + p.stderr; got = len(re.findall(r'\]\s+(?:Name|Ordinal): ', t)); want = sum(map(len, K.imports.values())); f.unlink()
    if got != want or 'We came back' not in t: fail(f'wibo could not load the program ({got} of {want} imports read): ' + ' | '.join(t.splitlines()[-3:])[:400])
    else: say(f'loading: wibo loads the file, reads all {got} imports, goes to the entry point and comes back (the game itself was not started)')

def leans(M, K, Rd, fail, say):
    """what moving and changing things could break"""
    n = 0
    for rel, var, x, y, what in LEANS:
        un = next((v for v in K.units if v.rel == rel), None); z = next((z for z in un.obj.symbols if z and z.name == '_' + var and z.sec > 0), None) if un else None
        if z is None: fail(f'{rel} has no {var} any more, on which something leans ({what}). If it has another name now, correct LEANS in tools/link/own.py'); continue
        a, g = Rd.new(un, z), Rd.old(un, z)
        if a is None: continue                    # not in the program any more
        if g is None or K.out.rd(a + x, y - x) != M.exe.rd(g + x, y - x): fail(f'{rel}, {var}: {what}. Now other bytes stand there')
        else: n += 1
    # a pointer compared with a function's address: if the linker had merged that function with another one, both would be taken for it
    F = set()
    for un in K.units:
        if un.lib: continue
        for p in un.pieces:
            if p.kind != '.text' or p.data is None or id(p) not in K.landed: continue
            d = p.data
            for off, k, t in p.relocs:
                if t != 6 or not (off and d[off - 1] == 0x3d or off > 1 and d[off - 2] == 0x81 and (d[off - 1] >= 0xf8 or 0x38 <= d[off - 1] < 0x40) or off > 2 and d[off - 3] == 0x81 and 0x78 <= d[off - 2] < 0x80 or off > 3 and d[off - 4] == 0x81 and d[off - 3] == 0x7c or off > 5 and d[off - 6] == 0x81 and (d[off - 5] == 0x3d or 0xb8 <= d[off - 5] < 0xc0)): continue
                a = Rd.new(un, un.obj.symbols[k])
                if a in K.names_at: F.add(a)
    alone = 0
    for a in F:
        w = {n for n, r in K.names_at[a]}
        if len(w) == 1: alone += 1
        else: fail(f'a pointer is compared with the address of a function that the linker made one with others of the same code: {", ".join(sorted(w)[:5])}. Give them different code')
    # a number used as an address of the program: nothing is where it was
    rx = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"', re.S); num = used = 0
    for p in sorted([*(B.F / 'src').rglob('*.c'), *(B.F / 'src').rglob('*.cpp'), *(B.F / 'include').rglob('*.h')]):
        t = rx.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), p.read_text(errors='replace'))
        for m in re.finditer(r'\*+\s*(?:const\s*)?\)\s*\(?\s*(0[xX][0-9a-fA-F]+|[1-9]\d{6,})', t):
            v = int(m[1], 0)
            if not 0x401000 <= v < IMAGE1: num += 1
            else: used += 1; fail(f'{p.relative_to(B.F)}, line {t.count(chr(10), 0, m.start()) + 1}: the number {m[1]} is used as an address of the program. Nothing stands at a fixed place here: use the name')
    say(f'leaning places: {n} of {len(LEANS)} reads beyond a variable find what they find in the game; {alone} of {len(F)} functions whose address is compared stand alone; numbers used as addresses of the program: {used} ({num} more are the PS2\'s)')

# ---------------------------------------------------------------------------------------------------------------------------------
# The check of the checks (--test): these changes are made in a copy of the sources, all at once; each must be reported. (file, the text there, ours, words of
# the report, what it is)
NOISE = 'src/sh4/game/effect/filter/game_filter_noise.c'
TWINS = 'src/sh4/game/enemy/twins/en_twins.c'
PLANTED = [
    (NOISE, '{ 32, 0, 0, 0, 0 }', '{ 16, 0, 0, 0, 0 }', r'^    def_tbl  .*other contents', 'a number in a table: the grain in the flat'),
    (NOISE, '(100, 100, 32, 1, 128)', '(60, 60, 32, 1, 128)', r'^    GameFilterNoiseDraw  .*other instructions', 'a number in a function: the grain in the tunnel'),
    (NOISE, 'void GameFilterNoiseDrawAsIs(void)\n{\n    noise_draw();\n', 'void GameFilterNoiseDrawAsIs(void)\n{\n', r'^    GameFilterNoiseDrawAsIs  .*other instructions', 'a function emptied, so that the linker makes it one with other empty ones'),
    (NOISE, 'static FilterNoise target;', 'static FilterNoise target;\nint planted_count;\nstatic int planted_static;\n#include "planted.h"', r'^    planted_static  .*new', 'a new variable'),
    (NOISE, '    current.whitenoise = 0;\n', '    current.whitenoise = planted_in_a_new_file(planted_static++);\n    CoFileTimeNow(0);\n    *(int *)0x1091af0 = planted_count;\n', r'the number 0x1091af0 is used as an address', 'a number used as an address'),
    ('include/planted.h', None, 'int planted_in_a_new_file(int a);\n__declspec(dllimport) long __stdcall CoFileTimeNow(void *t);\n', r'has no CoFileTimeNow', 'a function of Windows that GOG\'s dshow.dll has not'),
    ('src/sh4/game/effect/filter/planted_file.c', None, 'int planted_in_a_new_file(int a) { int b; if (a) b = a * 3; return b; }\n', r'^    planted_in_a_new_file  .*new', 'a new file with a new function'),
    ('src/sh4/game/effect/filter/planted_file.c', '', '', r"local variable 'b' may be used without", 'a variable that has no value'),
    ('src/sh4/sys/sound/sf_sound.c', 'SD_SEQ_MANAGER seqMan[8] = {', 'int planted_table[3] = { 1, 2, 3 };\nSD_SEQ_MANAGER seqMan[8] = {', r'labelTable: .*Now other bytes', 'something put behind a table that is read beyond its end'),
    ('src/sh4/game/misc/misc_title.c', '    return p->is_handle_end;', '    return 1;', r'a pointer is compared .*seq_draw_title_handling', 'a function whose address is compared, with the same code as another'),
    (TWINS, 'METER(5.0f));\n        EnemyClAddMove(obj, vec);\n        break;\n    case 3:', 'METER(5.5f));\n        EnemyClAddMove(obj, vec);\n        break;\n    case 3:', r'^    EnemyTwinsControlEscape  .*a tie, but more than the order', 'another number in a tie, which is no mere matter of order'),
    ('src/sh4/game/misc/misc_result.c', '{ 0x161, 0x162, 0x163, 0x164, 0x165, 0x169, 0x167, 0x168 }', '{ 0 }', r'^    id_result  .*other contents', 'a table set all to 0: the compiler puts it among the variables without contents'),
    ('src/sh4/game/enemy/effect/en_effect_flame.c', 'flame_width = 30.0f;', 'flame_width = 0.0f;', r'^    flame_width  .*other contents', 'a single number set to 0'),
    ('src/pc/main.c', 'int screen_size = 1;', 'int screen_size;', r'^    screen_size  .*other contents', 'a single number whose value is left out'),
    (None, None, None, r'has other bytes than its object', 'a byte of the finished program changed'),
    (None, None, None, r'GameFilterNoiseInit, link at .* it leads to', 'a call in the finished program that leads elsewhere')]
def plant(T):
    for d in ('src', 'include'): subprocess.run(['rsync', '-a', '--delete', str(R / d), str(T) + '/'], check=True)
    for f, a, b, words, what in PLANTED:
        if f is None: continue
        t = (T / f).read_text(encoding='latin1') if a is not None else ''
        if a and a not in t: stop(f'--test: {f} has no longer the text {a!r}; correct PLANTED')
        (T / f).write_text(t.replace(a, b, 1) if a else t + b, encoding='latin1')
def spoil(K):
    """two faults in the linker's file itself: in GameFilterNoiseInit a call goes 16 bytes further, and in GameFilterNoiseSetTarget the first byte is another one"""
    e = coff.Exe(K.D / 'out.exe'); by, pub = KON.read_map(K.D / 'out.map'); b = bytearray(e.b); a = e.off(pub['_GameFilterNoiseInit'][0]); i = b.index(b'\xe8', a)
    struct.pack_into('<i', b, i + 1, struct.unpack_from('<i', b, i + 1)[0] + 16); b[e.off(pub['_GameFilterNoiseSetTarget'][0])] ^= 1; (K.D / 'out.exe').write_bytes(b)

def test():
    T = OUT / 'test'; T.mkdir(parents=True, exist_ok=True); plant(T); import io, contextlib; log = io.StringIO(); global spoiled; spoiled = True
    with contextlib.redirect_stdout(log): code = main(['--tree', str(T)])
    t = (OUT / 'test.txt').read_text(); bad = code != 1
    for f, a, b, words, what in PLANTED: ok = re.search(words, t, re.M) is not None; bad |= not ok; print(('reported: ' if ok else 'NOT REPORTED: ') + what)
    n = re.search(r'FUNCTIONS CHANGED BY YOU: (\d+)', t); ok = n is not None and n[1] == '5'; bad |= not ok; print(('' if ok else 'NOT RIGHT: ') + f'{n and n[1]} functions reported as changed; 5 were')
    shutil.rmtree(T); [(OUT / ('test' + x)).unlink() for x in RESULT]
    return bad
spoiled = False          # set by test()
RESULT = ('.exe', '.pdb', '.map', '.txt', '.tsv')

def main(A):
    switch = '--without-edits' not in A; tree = R
    if '--tree' in A: tree = pathlib.Path(A[A.index('--tree') + 1]).resolve()
    if [a for i, a in enumerate(A) if a not in ('--without-edits', '--tree') and A[i - 1:i] != ['--tree']]: stop('not understood. The first lines of tools/link/own.py say how it is used')
    if not (tree / 'src').is_dir() or not (tree / 'include').is_dir(): stop(f'{tree} has no src and include')
    name = 'test' if spoiled else 'sh4-own' if switch else 'sh4-own-2004'; OUT.mkdir(parents=True, exist_ok=True)
    for x in ('.txt', '.tsv'):                                        # the report of the run before stays, to compare with
        if (OUT / (name + x)).exists() and not spoiled: (OUT / (name + x)).replace(OUT / (name + '.before' + x))
    for x in RESULT: (OUT / (name + x)).unlink(missing_ok=True)       # an old result must not pass for a new one
    if not (R / 'work/sh4.exe').exists(): stop('work/sh4.exe is not there: your copy of the game\'s program (README.md, "Build it")')
    L = LB.find()
    if L is None: stop('the original libraries are needed here, and not all are there:\n' + '\n'.join('   ' + w for w in LB.why()) + '\nWhere they come from: README.md, "The original libraries", and docs/libraries.md.\n'
                       'Without them you can still change a function and look at its code (tools/asmdiff.py) or build Konami\'s program (tools/link/final.py), but not a program with your change in it.')
    text = []; faults = []
    def say(s): print('  ' + s, flush=True); text.append('  ' + s)
    def fail(s): faults.append(s)
    print(f'THE SOURCES AS THEY ARE, {"with" if switch else "WITHOUT"} the changes made after Konami ({SWITCH})' + (f', from {tree}' if tree != R else ''), flush=True)
    compile_all(tree, say); model.removed = lambda: {}
    M = Sources(L); K = link(M, L, compile_with_switch(M) if switch else {}, switch, name, say)
    if spoiled: spoil(K)
    Rd = Reader(M, K); compare(M, K, Rd, switch); N = K.lists; c = K.count
    for l in K.bad[:200]: fail(l)
    if len(K.bad) > 200: fail(f'... and {len(K.bad) - 200} more of this kind')
    say(f'inside: {c["pieces"]:,} pieces of code and data stand in the file as compiled, and all {c["links"]:,} links in them lead where their names say' if not K.bad else f'inside: {len(K.bad)} faults')
    idiff = whole_file(M, K, Rd, switch, fail, say); load(K, fail, say); leans(M, K, Rd, fail, say)
    # ---- what differs from the game
    lines = []; p_ = lines.append; short = lambda a: '' if a is None else f'{a:#x}'
    def table(title, L):
        p_(f'{title}: {len(L)}')
        for rel, n, a, g, w in sorted(L, key=lambda q: (q[0], q[3] or 0, q[1])): p_(f'    {n}  ({rel})  {w}' + (f'; {short(g)} in the game' if g else '') + (f', {short(a)} now' if a and g else f'; at {short(a)}' if a else ''))
    mine = sum(len(N[k]) for k in ('yours', 'new', 'gone', 'variables', 'constants', 'library')) + len(idiff) + hasattr(K, 'start_diff')
    p_('WHAT DIFFERS from Konami\'s program (the game\'s, the changes by hand taken back):')
    places = [e[3] for e in M.exe.edits if e[1].strip(b'\xcc\0')]          # the changed places, without the new code in spare bytes
    if not mine and not N['switch']:
        p_(f'  NOTHING DIFFERS, as far as it can be known: {places.count("inferred")} of the {len(places)} places are inferred, and the manifest is the later one (docs/hand-edits.md)')
        p_('  Every function, variable and table is the game\'s; only the addresses are others')
    if N['switch']: table(f'  functions changed by {SWITCH} (docs/hand-edits.md)', N['switch'])
    if N['gone by switch']: p_('    no longer in the program, because only those used them: ' + ', '.join(q[1] for q in N['gone by switch']))
    if switch and not mine: p_('  Nothing else differs.')
    for k, t in (('yours', '  FUNCTIONS CHANGED BY YOU'), ('new', '  NEW FUNCTIONS'), ('gone', '  functions of the game that are NOT in the program any more'), ('variables', '  VARIABLES AND TABLES that are new or have other contents'), ('constants', '  constants with other contents')):
        if N[k]: table(t, N[k])
    if N['library']: p_(f'  of the libraries, not in the game or not the same: {len(N["library"])}'); lines += ['    ' + x for x in N['library']]
    if idiff: p_('  imports: ' + '; '.join(idiff))
    if hasattr(K, 'start_diff'): p_('  start-up lists: ours ' + str([n[0] for a, n in K.start_diff[0]]) + ', the game\'s ' + str([n[0] for a, n in K.start_diff[1]]))
    if N['ties']: table('  ties: the same instructions, some in another order or with other places on the stack (docs/open-functions.md), no change', N['ties'])
    p_(f'  All others are the same but for addresses: {c["same functions"]:,} of {c["functions"]:,} functions of the game\'s own code, {c["library functions"] - sum(1 for x in N["library"]):,} of the libraries, {c["variables"] - len(N["variables"]):,} variables and tables, {c["constants"]:,} constants and other tables.')
    changed = sorted({r for k in ('yours', 'new') for r, *x in N[k]}); W_ = warnings_of(changed, switch) if changed and len(changed) <= 40 else []
    if len(N['yours']) > 1: p_('  (A function you did not touch may be among those changed, when you added names to a header it uses: the compiler then orders a few instructions\n   another way, or because the compiler put a function you changed into it. docs/changing-the-game.md, "What can break".)')
    if W_: p_('THE COMPILER SAYS about the files with changed functions (some of it is true of Konami\'s lines too):'); lines += ['    ' + x for x in W_]
    if K.messages: p_('THE LINKER SAYS:'); lines += ['    ' + x[:300] for x in K.messages]
    if faults: p_(f'CHECK FAILED: {len(faults)}'); lines += ['    ' + x for x in faults]
    for s, d in (('out.exe', '.exe'), ('out.pdb', '.pdb'), ('out.map', '.map')): shutil.copyfile(K.D / s, OUT / (name + d))
    (OUT / (name + '.txt')).write_text('\n'.join([f'{name}.exe, {time.strftime("%Y-%m-%d %H:%M")}, sources: {tree}'] + text + [''] + lines) + '\n')
    (OUT / (name + '.tsv')).write_text('address\tbytes\tin_the_game\tstate\tname\tfile\n' + ''.join(f'{a:#x}\t{z}\t{short(g)}\t{w}\t{n}\t{r}\n' for a, z, g, w, n, r in sorted(K.rows, key=lambda q: q[0])))
    print('\n'.join(l[:230] for l in lines[:90]) + (f'\n... {len(lines) - 90} more lines in work/own/{name}.txt' if len(lines) > 90 else ''))
    e = OUT / (name + '.exe'); print(f'MADE: work/own/{name}.exe, {e.stat().st_size:,} bytes, sha256 {hashlib.sha256(e.read_bytes()).hexdigest()[:16]}...  Lay it into a copy of the game\'s folder, beside SILENT HILL 4.exe. Whether it runs, only Windows shows.')
    return 1 if faults else 0

if __name__ == '__main__':
    atexit.register(shutil.rmtree, coff.WORK / 'link', ignore_errors=True)
    try: sys.exit(test() if sys.argv[1:] == ['--test'] else main(sys.argv[1:]))
    except (Stop, WH.Failed, KON.Failed) as x: print('NOT MADE:', x); sys.exit(2)
    except SystemExit as x:
        if isinstance(x.code, str): print('NOT MADE:', x.code); sys.exit(2)
        raise
