"""A program of your own: compiles the sources AS THEY ARE and links them with Microsoft's original linker and libraries. No code and no
data of the game's program is put back in, so what you change in src/ is changed in the program (docs/changing-the-game.md).
  python3 -I tools/link/own.py                   -> work/own/sh4-own.exe, with sh4-own.pdb and sh4-own.map (names for a debugger)
  python3 -I tools/link/own.py --without-edits   -> work/own/sh4-own-2004.exe: without the changes made after Konami (GOG_EDITS is not set,
                                                 and ole32.dll is imported, not GOG's dshow.dll): the program of 2004 with its faults, as far as it can be
                                                 known: of the 28 places changed since then 19 are inferred, and the manifest is the later one
  python3 -I tools/link/own.py --tree FOLDER     another copy of the project's src and include, for a trial
  python3 -I tools/link/own.py --test            the check of the checks: plants twenty changes and faults in a copy; each must be reported
Beside it: .txt, the report with all lists in full, and .tsv, every function: where it is now, where the game has it. Those of the run before are
kept as sh4-own.before.txt and sh4-own.before.tsv, so that two runs can be compared: diff work/own/sh4-own.before.txt work/own/sh4-own.txt
A run in which nothing differs also leaves sh4-own.same.tsv, the list of its variables: by it a later run tells which variable was changed.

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
  - the variables: by name against the list that a run without changes left (listed, by_name). Without that list the game's program alone has to
    tell, which has no names: then the report says "Not certain which". A change inside #ifdef GOG_EDITS is not told apart from GOG_EDITS itself.
  - sections, header, resources, entry point, the lists of functions that run before WinMain, the imports
  - wibo loads a copy that ends at its first instruction: so the file can be loaded and its tables of imports read. The game is NOT started.
  - the places where the sources lean on something that moving things about could break (LEANS below, and numbers used as addresses)
Exit status 0: made, and all checks passed. 1: made, but look at what a check says (--test: something was not reported). 2: not made.
That the program RUNS is shown by none of this."""
import sys, os
if os.name == 'nt' and __name__ == '__main__' and not hasattr(sys, 'sh4_windows'): import subprocess, pathlib; sys.exit(subprocess.run([sys.executable, '-I', pathlib.Path(__file__).resolve().parents[2] / 'tools/windows.py', *sys.argv]).returncode)   # on Windows: through tools/windows.py
import sys, os, re, struct, subprocess, pathlib, collections, shutil, hashlib, tempfile, atexit, time
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import coff
OUT = coff.R / 'work/own'; coff.WORK = OUT / 'build'          # a folder of its own; before the other tools are loaded, which take it from there
import build as B, model, libs as LB, whole as WH, konami as KON
from model import *
from mkobj import write_obj, RDATA

SWITCH = 'GOG_EDITS'
BLOCKS = {'.data': (D0, D1), '.rdata': (0x5b7000, D0), '.bss': (BSS0, BSS1)}          # where the game has the files' blocks of variables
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
    for d in ('src', 'include'): subprocess.run(['rsync', '-a', '--checksum', '--delete', str(tree / d), str(F_) + '/'], check=True)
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

    laid = {}          # {id(a changed block of variables): {offset of a variable: its place in the game}}, see Reader.learn
    def in_changed(s, un, y):
        """(block, offset) of what a symbol names, if that is a variable of a changed block"""
        tg = s.target(un, y); o = s.owner(tg[1]) if tg[0] == 'def' else tg[1:] if tg[0] == 'piece' else None; return o if o and id(o[0]) in s.laid else None
    def game_addr(s, un, y): o = s.in_changed(un, y); return s.laid[id(o[0])].get(o[1]) if o else super().game_addr(un, y)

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
# words for the report
CONTENT = ('__real@', '??_C@')          # a number or a text of the code: its name is made from its contents, so another one has another name
QUOTE = '"'
def few(L, n=4): return ', '.join(L[:n]) + (f' and {len(L) - n} more' if len(L) > n else '')
def number(b):
    """the shortest decimal that is these 4 or 8 bytes"""
    f = {4: '<f', 8: '<d'}[len(b)]; v = struct.unpack(f, b)[0]; return next((repr(float(t)) for t in (f'{v:.{k}g}' for k in range(1, 18)) if v == v and abs(v) != float('inf') and struct.pack(f, float(t)) == b), str(v))
def text(b, wide):
    """in quotes, up to its end mark, 60 letters at the most"""
    t = b[:len(b) // 2 * 2].decode('utf-16le', 'replace') if wide else b.decode('latin1'); t = t.split('\0', 1)[0]
    return QUOTE + ''.join(c if ' ' <= c <= '~' else c.encode('unicode_escape').decode() for c in t[:60]) + QUOTE + ' ...' * (len(t) > 60)
def said(name, data): return number(data) if name[0] == '_' and len(data) in (4, 8) else text(data, name[5:7] == '_1') if name[0] == '?' else None
def said_at(e, name, a):
    """what a program has at a, read as the same kind of thing"""
    n = len(name) // 2 - 3 if name[0] == '_' else 122; b = e.rd(a, n); return said(name, b) if len(b) == n else None

# ---------------------------------------------------------------------------------------------------------------------------------
# the result, read back
class Reader:
    """where things are in the new program and in the game's, and whether two pieces are the same but for addresses"""
    def __init__(s, M, K):
        s.M = M; s.K = K; KON.read_result(M, K); s.out = K.out; s.exe = M.exe; s.q = {}; s.memo = {}; s.begin = {}; s.last = {}; s.starts = []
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
        s.settle(); s.tell_apart(); s.settle(); s.learn()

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
        v = s.K.twin.get(id(un), un)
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
        a = where(un, y); p = un.bysec.get(y.sec) if y.sec > 0 else None
        if a == to: return not (e is s.exe and p is not None and p.name.startswith(CONTENT) and p.data is not None) or s.bytes_at(e, p, to - y.value)          # (the place of a new number is known only from the link that is asked about)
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

    def the_games(s, p): return s.differs(p, s.q.get(id(p)))
    def differs(s, p, q):
        """None: the piece p is the game's but for addresses. Else in words what differs. q: its twin in the model"""
        block = not p.comdat and p.group in BLOCKS and not p.unit.lib; bss = p.kind == '.bss'; g = q.addr if q is not None else None
        if g is None:          # the game may have it as another one of the file's pieces: the same bytes and links, of which each linker kept one
            for z in p.unit.pieces:
                q = s.q.get(id(z)) if z is not p and z.group == p.group and z.data == p.data else None
                if q is not None and q.addr is not None and s.bytes_at(s.exe, p, q.addr) and not s.links(s.exe, s.old, p, q.addr): return None
            return 'not in the game'
        if bss and any(s.exe.rd(g, p.size)): return 'other contents'          # all zeros here, and the game has values there
        lo, hi, sure, more = s.stretch(q) if block else (g, g + p.size, True, False)
        if lo is None: return 'other variables'          # nothing shows where the block is: Block.rows says so of each
        if block: hi = next((a for a in s.moved(q.group) if g + p.size <= a < hi), hi)          # behind it stood a variable that is in another section now: that room is not this block's
        room = hi - g - p.size          # behind the block only the way to the next one's line, or it is longer or shorter
        fits = lo <= g and room >= 0 and (more or room < (min(hi & -hi, 64) if bss else 16) and not any(s.exe.rd(g + p.size, room)))
        if bss: return None if q.size == p.size and len(q.votes) < 2 and fits else 'other variables'          # without contents: only the places of the variables and the room can tell
        if q.size != p.size or not s.bytes_at(s.exe, p, g): return f'{q.size:,} bytes before, {p.size:,} now' if q.size != p.size and q is not p else 'other instructions' + s.length(p, g) if p.kind == '.text' else 'other contents'
        bad = s.links(s.exe, s.old, p, g)
        if bad: return s.others(p, bad)
        return 'other contents' if not fits else 'other variables' if block and len(q.votes) > 1 else None          # (links that do not agree where the block begins)

    def moved(s, k):
        """where the game has, in section k, variables that stand in another section now (one that got a value, a table set all to 0, a const taken away): by the links of matching code"""
        if ('moved', k) not in s.begin: lo, hi = BLOCKS[k]; s.begin['moved', k] = sorted({a for q in s.blocks if q.group != k for c in q.symvotes.values() for a, n in c.most_common(1) if lo <= a < hi})
        return s.begin['moved', k]

    def length(s, p, g):
        """in words, if the game's function at g is longer or shorter than ours: it ends where the next one begins"""
        if not s.starts: s.starts = sorted({z.addr for un in s.M.units for z in un.pieces if z.kind == '.text' and z.addr is not None})
        i = bisect.bisect_right(s.starts, g); n = s.starts[i] - g if i < len(s.starts) else p.size
        return f', {n:,} bytes before, {p.size:,} now' if n != p.size and n < 1 << 16 and p.funcs else ''

    def others(s, p, bad):
        """in words: the links of a piece that do not lead where the game's do"""
        un = p.unit; at = {off: un.obj.symbols[k] for off, k, t in p.relocs}; W = []; X = set()
        for off, n, to in bad:
            v = said(n, un.bysec[at[off].sec].data) if n.startswith(CONTENT) and at[off].sec in un.bysec else None; o = said_at(s.exe, n, to) if v else None
            if v is None: X.add(plain(n))
            elif (v, o) not in W: W.append((v, o))
        return '; '.join(([f'uses something else: {few(sorted(X))}'] if X else []) + ([f'another {"text" if W[0][0][0] == QUOTE else "number"}: ' + few([v + f' (the game has {o})' * bool(o) for v, o in W])] if W else []))

    def unseen(s, q):
        """the names of the variables of a block that no link of matching code places, though code uses them that is changed or new"""
        un = q.unit; users = [z for z in un.pieces if z.kind == '.text' and not z.same and (z.addr is not None or id(z) in s.K.landed)] if len(q.symvotes) < len(q.syms) else []
        used = {un.obj.symbols[k].idx for z in users for o, k, t in z.relocs}; return {y.name for y in q.syms if y.idx in used and y.value not in q.symvotes}

    # ---- where the game has a file's block of variables that was changed, and what the links in it say. Which variable stands where: class Block
    def things(s, k):
        """{where a thing of section k begins in the game: (where it ends or, if it is a changed block, its last known place; not changed?; its id)}"""
        if k not in s.begin:
            B = s.begin[k] = {a: (a, True, 0) for a in s.M.trios} | {a: (b, True, 0) for a, b, w in PICTURES} if k == '.data' else {LIBBSS0: (LIBBSS0, True, 0)} if k == '.bss' else {}; end = 0
            for z in sorted((z for un in s.M.units for z in un.pieces if z.kind == k and z.addr is not None), key=lambda z: z.addr):
                a = z.addr; m = min((c.most_common(1)[0][0] for c in z.symvotes.values()), default=a) if k == '.bss' and not z.unit.lib else a
                if a < end <= m < end + 64: a = m          # without contents, a new variable in front of the others seems to stand in the block before: this one begins with the first that a link names
                end = max(end, z.addr + z.size); e = (s.last.get(id(z), a) + 1, False, id(z)) if id(z) in s.M.laid else (a + z.size, True, id(z))
                if a not in B or not e[1] or B[a][1] and e[0] > B[a][0]: B[a] = e
        return sorted(s.begin[k]), s.begin[k]

    def stretch(s, q):
        """(from, to, sure, open): the game's bytes that can be the block q: from the end of what stands before it to where the next thing begins. sure: that end is
        known. open: the next thing is a changed block and may begin earlier; then that one reports what is left between"""
        k = q.group; S, B = s.things(k); T = s.M.trios if k == '.data' else (); lo, hi = BLOCKS[k]; mine = lambda i: B[S[i]][2] == id(q); where = collections.Counter()
        for a, n in [v for c in q.symvotes.values() for v in c.most_common(1) if lo <= v[0] < hi] or [(q.addr, 1)]:          # (a variable that got a value: links lead to its old place among those without)
            if a is None or not lo <= a < hi: continue
            i = bisect.bisect_right(S, a) - 1
            while i > 0 and mine(i) and S[i] not in T: i -= 1
            where[i] += n
        i = where.most_common(1)[0][0] if where else s.loose(q, S, B)
        if i is None: return (None,) * 4
        j = i + 1
        while j < len(S) and mine(j): j += 1
        e, sure, n = (S[i], True, 0) if mine(i) and S[i] in T else B[S[i]] if i >= 0 and not mine(i) else (lo, False, 0)
        return e if where or k != '.bss' else e + -e % q.align, S[j] if j < len(S) else hi, sure, j < len(S) and not B[S[j]][1] and S[j] not in T

    def loose(s, q, S, B):
        """No link says where a block is: the number in S of what stands before it. The room behind that belongs to nobody, and the block stands there as a whole; or most
        of its variables do; or it is the first such room behind the file before"""
        index = lambda z: -1 if z.unit.index is None else z.unit.index; V = [q.data[x:y].rstrip(b'\0') for n, x, y, z in variables(q)] if q.data else []; free = {}
        near = max(((index(z), z.addr) for z in s.blocks if z.group == q.group and z.addr is not None and index(z) < index(q)), default=(0, 0))[1]
        for i in range(len(S) - 1 if index(q) >= 0 else 0):
            e, sure, n = B[S[i]]; e += -e % q.align if q.data is None else 0; room = S[i + 1] - e; g = s.exe.rd(e, room); n = sum(len(v) for v in V if len(v) > 4 and v in g)
            if (q is q.unit.lead) == (B[S[i]] == (S[i], True, 0)) and (n or sure and (any(g) or q.data is None and room >= q.size)):
                free[i] = 0 <= room - q.size < 16 and s.M.is_same(q, e) and s.M.links_agree(q, e), n, S[i] > near, -abs(S[i] - near)
        return max(free, key=free.get, default=None)

    def learn(s):
        """The tables of a changed block, too, say where the game has the functions and tables they name (model.settle asks only blocks that are the game's as a
        whole). Without that, a function that only such a table names would look new."""
        M = s.M; s.blocks = [q for un in M.order + [un for un in M.units if un.index is None] if not un.lib for q in un.pieces if not q.comdat and q.group in BLOCKS]
        s.own_places(); M.laid = {id(q): {} for q in s.blocks if s.differs(q, q)}
        for turn in range(9 if M.laid else 0):
            laid = {}
            for q in s.blocks:          # placed only by where the file before ends (model.fit, fit_order): not to be trusted if that one was changed
                if q.how in ('fit', 'order') and not q.votes and (q.data == TRIO or s.differs(q, q)): q.addr = None; s.begin = {}
            for q in sorted(s.blocks, key=lambda q: not q.votes):          # those that links name first: they show what is taken
                if q.addr is not None and s.differs(q, q) is None: continue
                b = Block(s, q.unit, q, q); laid[id(q)] = {b.V[i][1]: a for i, a in b.at.items()}; A = [a for a in b.at.values() if b.lo <= a < b.hi]
                q.addr, s.last[id(q)] = (min(A), max(A)) if A else (None, 0); q.how = q.how or 'fit'; s.begin = {}          # there it begins and ends, as far as is known
                if q.data is not None: q.seen = (q.addr, False, b.says())
            if laid == M.laid: break
            M.laid = laid; M.settle(); s.begin = {}; s.memo.clear(); s.own_places()
        s.newcomers()

    def own_places(s):
        """Where links name a function, a text or a number at several places of the game, or at one that is not its own, some code or table uses another one now than the
        game's does. Its place is where its // PC line says, or where its bytes are"""
        M = s.M
        for p in (p for un in M.units if not un.lib for p in un.pieces if p.addr is not None and p.data is not None and (p.kind == '.text' or p.comdat)):
            n = p.name if p.name in M.ext else None; o = p.sec.comdat_sym.value if n else 0; a = M.ext[n] - o if n else p.addr
            if M.is_same(p, a): continue
            p.addr = p.addr if p.how == 'pc' else next((b - o for b in (M.extvotes[n] if n else p.votes) if M.is_same(p, b - o)), a)
            if n: M.ext[n] = p.addr + o

    def newcomers(s):
        """A function that no // PC line places, whose code is another than the game's at the place where links seem to have it, while a function of ours or of the libraries is
        there with the game's code: it is a new one, and what leads to it leads somewhere else than in the game. Sets instead {id(the new one): the game's function there}"""
        M = s.M; s.instead = {}; there = collections.defaultdict(list); lines = collections.defaultdict(set)
        for un in M.units:
            for a, n in un.pc: lines[a].add(n)
            for p in un.pieces:
                if p.kind == '.text' and p.funcs and p.addr is not None and M.is_same(p, p.addr): there[p.addr].append(p)
        for un in M.units:
            for p in () if un.lib else un.pieces:
                if p.kind != '.text' or not p.funcs or p.addr is None or p.how == 'pc' or p.nice() in lines[p.addr] or M.is_same(p, p.addr): continue
                z = [z for z in there[p.addr] if z.name != p.name and (p.comdat != 2 or z.unit.lib)]
                if z or lines[p.addr]: s.instead[id(p)] = min(lines[p.addr], default=None) or z[0].nice(); p.addr = None; p.votes.clear(); p.symvotes = {}; M.ext.pop(p.name, None)
        if s.instead: s.memo.clear()

def variables(p):
    """the variables of a block: [(name, from, to, symbol)]"""
    ys = sorted({y.value: y for y in p.syms if y.name != p.sec.name and not y.name.startswith('.')}.values(), key=lambda y: y.value)
    return [(y.name, y.value, b.value if b else p.size, y) for y, b in zip(ys, ys[1:] + [None])]

class Block:
    """A file's block of variables that is another one than the game's. A table made longer or shorter moves whatever stands behind it, and the game's program has
    neither names nor borders between variables. So each variable is looked for: where matching code or a matching table names it, there it is; the others follow
    in their order, found by their contents. Nothing is left out: what finds no partner with the same bytes and links, here or in the game, is reported (rows).
      V      [(name, from, to, symbol)], see variables();  at  {number in V: address in the game}
      links  [[(offset, symbol's number)]] of each;  c  [the bytes of each that are surely its own, in fours: behind them only zeros];  end  [the same to the byte]
      w      [how much of each says something: its bytes that are not 0, its links]"""
    def __init__(s, Rd, un, p, q):
        s.Rd = Rd; s.un = un; s.p = p; s.V = V = variables(p); s.at = {}; s.links = [[] for v in V]; s.c = []; s.end = []; s.w = []; s.taken = (); i = 0
        for off, k, t in sorted(p.relocs):
            while i < len(V) - 1 and V[i + 1][1] <= off: i += 1
            s.links[i].append((off - V[i][1], k))
        for (n, x, y, z), L in zip(V, s.links):
            d = p.data[x:y] if p.data is not None else b'\1'; c = max(len(d.rstrip(b'\0')), *(o + 4 for o, k in L), 0); s.c.append(min(c + -c % 4, y - x)); s.end.append(c); s.w.append(4 * len(L) + sum(map(bool, d)))
        s.lo, s.hi, s.sure, _ = Rd.stretch(q) if q else (None,) * 4; s.unseen = Rd.unseen(q) if q and p.data is None else ()
        if s.lo is None: return
        # ---- what links say. Several places: some code uses another variable now; then the contents decide, and where the others of the block are
        old = {n: x for n, x, y, z in variables(q)}
        for i, v in enumerate(V):
            C = q.symvotes.get(old.get(v[0]))
            if C: s.at[i] = max(C, key=lambda a: (s.fits(i, a), q.votes[a - old[v[0]]], C[a]))
        wrong = [i for i in s.at if not s.fits(i, s.at[i])]          # each has the contents of the other: the code uses them the other way round
        for i in [i for i in wrong if any(s.w[m] > 7 and s.fits(m, s.at[i]) for m in wrong)]: del s.at[i]
        best = {}; row = []          # of these the most that stand in the same order here and there; any other only if none of them has its place
        for i, a in s.at.items():
            if not s.lo <= a < s.hi: continue
            m = max((m for m in best if s.at[m] < a), key=lambda m: best[m][0], default=None); best[i] = (len(V) + 1 if s.fits(i, a) else 1) + (best[m][0] if m is not None else 0), m
        i = max(best, key=lambda m: best[m][0], default=None)
        while i is not None: row.append(i); i = best[i][1]
        for i in best:
            if i not in row and list(s.at.values()).count(s.at[i]) > 1: del s.at[i]
        s.taken = {s.at[i] for i in best if i in s.at and i not in row}
        # ---- the others, between those: from the last to the first
        s.I = [i for i in range(len(V)) if i in row or i not in s.at]; e = len(s.I); b = s.hi
        for i in row: n = s.I.index(i); a = s.at[i]; ok = s.fits(i, a); s.between(n + 1, e, a + s.size(i), b, a + (s.c[i] if ok else 4), ok); e = n; b = a
        s.between(0, e, s.lo, b, s.lo, s.sure); s.slide(row)
        # ---- where variables stand in the game that are not in this block any more, but in another one
        mine = {id(y) for y in p.syms}; there = [Rd.old(un, y) for y in un.obj.symbols if y and y.cls in (2, 3) and id(y) not in mine and (y.sec == 0 or y.sec in un.bysec and un.bysec[y.sec].kind in BLOCKS)]
        s.stops = [a for a in [*there, *Rd.moved(p.group)] if a and s.lo <= a < s.hi]

    def size(s, i): return s.V[i][2] - s.V[i][1]
    def rd(s, a, b): return s.Rd.exe.rd(a, b - a).ljust(b - a, b'\0') if b > a else b''

    def same(s, i, a, n, links=True):
        """are the first n bytes of variable i those of the game at a, and do its links lead to the same things? (links=None: or to something whose place is not sure)"""
        g = s.rd(a, a + n); pos = 0; un = s.un; Rd = s.Rd
        if s.p.data is None: return not any(g)
        d = s.p.data[s.V[i][1]:][:n]; L = [(o, un.obj.symbols[k]) for o, k in s.links[i] if o + 4 <= n]
        for o, y in L:
            if d[pos:o] != g[pos:o]: return False
            pos = o + 4
        return d[pos:] == g[pos:] and all(Rd.right(Rd.exe, Rd.old, un, y, u(g, 'I', o)[0] - u(d, 'i', o)[0] & 0xffffffff) or links is None and (Rd.old(un, y) is None or Rd.M.in_changed(un, y)) for o, y in L)

    def fits(s, i, a):
        """can the game have variable i at a? The last 15 bytes of its room at the most can be only the way to the next one's line, and need not be there"""
        return a not in s.taken and s.same(i, a, s.c[i]) and not any(s.rd(a + s.c[i], a + s.size(i) - 15))

    def between(s, i, j, a, b, f, sure):
        """gives the variables I[i:j] their places in the game's bytes a to b. f: where the first can begin at the earliest. sure: what stands before them ends at a"""
        I = s.I; todo = [(i, j, a, b, f, sure)]; line = sorted(range(-15, 16), key=abs); bss = s.p.data is None
        while todo:
            i, j, a, b, f, sure = todo.pop()
            if i == j: continue
            left = b - a - sum(map(s.size, I[i:j])); G = [a + s.V[m][1] - s.V[I[i]][1] for m in I[i:j]] if left == 0 or bss and b == s.hi and 0 < left < min(b & -b, 64) else []          # as much room as here: only contents can be other ones
            if bss: s.at.update(zip(I[i:j], G)); continue
            n, k, P = s.run(i, j, f, b)
            if G and (not n or P[0] != G[k - i] and n < sum(s.w[m] for m, g in zip(I[i:j], G) if s.same(m, g, s.size(m)))): s.at.update(zip(I[i:j], G)); continue
            if n: m = I[k + len(P) - 1]; s.at.update(zip(I[k:], P)); todo += [(i, k, a, P[0], f, sure), (k + len(P), j, P[-1] + s.size(m), b, P[-1] + s.c[m], True)]; continue
            while sure and i < j:          # small ones say little: only right behind the one before ...
                m = I[i]; g = next((a + d for d in line if f <= a + d <= b - s.c[m] and not any(s.rd(a, a + d)) and s.fits(m, a + d)), None)
                if g is None: break
                s.at[m] = g; a = g + s.size(m); f = g + s.c[m]; i += 1
            while sure and i < j:          # ... or right before the next one
                m = I[j - 1]; e = b - s.size(m); g = next((e + d for d in line if f <= e + d <= b - s.c[m] and not any(s.rd(e + d + s.c[m], b)) and s.fits(m, e + d)), None)
                if g is None: break
                s.at[m] = b = g; j -= 1
            if sure and i < j and s.alike(I[i], a, b, j == i + 1): s.at[I[i]] = a; i += 1; f = a + 4
            if i < j and b - s.size(I[j - 1]) >= f and s.alike(I[j - 1], b - s.size(I[j - 1]), b, True): s.at[I[j - 1]] = b - s.size(I[j - 1])

    def run(s, i, j, a, b):
        """the longest row of variables of I[i:j] that stands in the game between a and b: (how much it says, 8 at least, its first one, [places])"""
        I = s.I; G = s.rd(a, b); best = (7, 0, []); seen = set(); H = []
        for m in I[i:j]:          # each is looked for by its longest piece without a link, or by a link whose place is known, whatever is rarer
            d = s.p.data[s.V[m][1]:][:s.c[m]]; cut = [-4, *(o for o, k in s.links[m]), len(d)]; find = [max(((o + 4, d[o + 4:e]) for o, e in zip(cut, cut[1:])), key=lambda q: len(q[1]))]
            find += [(o, struct.pack('<I', to + u(d, 'i', o)[0] & 0xffffffff)) for o, k in s.links[m] for to in [s.Rd.old(s.un, s.un.obj.symbols[k])] if to is not None][:1]
            H.append(min(((G.count(q), o, q) for o, q in find if q.strip(b'\0')), default=(0, 0, b'')))
        for most in (20, len(G)):          # first by what does not stand everywhere
            for k, (n, o, q) in zip(range(i, j), H):
                e = G.find(q) if 0 < n <= most else -1
                while e >= 0:
                    P = []; m = k; h = a + e - o; n = 0; e = G.find(q, e + 1)
                    while m < j and (m, h) not in seen and a <= h <= b - s.c[I[m]] and s.fits(I[m], h): seen.add((m, h)); P.append(h); n += s.w[I[m]]; h += s.size(I[m]); m += 1
                    if n > best[0]: best = (n, k, P)
            if best[2]: return best
        return 0, 0, []

    def alike(s, i, a, b, whole):
        """is variable i, though it has other contents, what the game has at a? Likely, if half of the bytes are the same from the beginning on (and, if that is all up to b, from the end)"""
        d = s.p.data[s.V[i][1]:][:s.c[i]]; g = s.rd(a, b).rstrip(b'\0') if whole else s.rd(a, min(b, a + len(d))); n = min(len(d), len(g)); same = lambda v, w: next((i for i, (x, y) in enumerate(zip(v, w)) if x != y), min(len(v), len(w))); m = same(d, g)
        return not s.fits(i, a) and 0 < n <= 2 * (m + (same(d[m:][::-1], g[m:][::-1]) if whole else 0))

    def slide(s, fixed):
        """Which of equal neighbours is the new one, the contents do not tell. In the lists of scenes (scene_obj_data.h) an object begins with its TYPE: so let new and
        missing rows begin there"""
        first = lambda i: re.match(r'_(TYPE|SCENE|END)_\d+$', s.V[i][0]); n = len(s.V); e = 0
        while e < n:
            b = e = e + 1          # b to e: new here; or, if b is e, the game has something more in front of b
            while e < n and e not in s.at: e += 1
            if e >= n or b - 1 not in s.at or b == e and s.at[e] - s.at[b - 1] - s.size(b - 1) < 8: continue
            for step in (-1, 1):
                at = dict(s.at); i, j = b, e
                while 0 < i and j < n and not first(i):
                    m, k = (i - 1, j - 1) if step < 0 else (j, i); g = at[j] - s.size(k) if step < 0 else at[i - 1] + s.size(i - 1)
                    if m in fixed or m not in at or not s.fits(k, g): break
                    del at[m]; at[k] = g; i += step; j += step
                if 0 < i and j < n and first(i): s.at = at; break

    def says(s):
        """what the variables say about places, as model.settle reads it: [(target, address)]. One with another length or other links says, counted from its beginning and
        from its end, only what is found where it says"""
        M = s.Rd.M; out = []; X = [v[1] for v in s.V]; s.rows()
        for d in {a - X[i] for i, (*A, whole) in s.room.items() for a in A}:
            for off, t, y, tg, to, add in M.links(s.p, d):
                i = bisect.bisect_right(X, off) - 1; *A, whole = s.room.get(i, (False,)); p, o = tg[1:] if tg[0] == 'piece' else (None, 0)
                if to is None or X[i] + d not in A: continue
                if tg[0] in ('def', 'ext') and tg[1] in M.defs: v, p, z = M.defs[tg[1]][0]; o = z.value; tg = ('piece', p, o) if M.owner(tg[1]) else ('ext', tg[1])
                if tg[0] in ('piece', 'ext') and (whole or p and p.data is not None and M.is_same(p, to - o)): out.append((tg, to))
        return out

    def rows(s):
        """[(name, its place in the block, where the game has it, what is different or None)]. Sets room {number: (its place, its place counted from the end, is all of it
        the same but for links whose places are not sure?)}"""
        V = s.V; bss = s.p.data is None; out = []; prev = None; s.room = {}; hidden = 'new (or nothing in the program shows where the game has it)'
        if s.lo is None: return [(n, x, None, hidden) for n, x, y, z in V]
        G = sorted({s.hi, *s.stops, *(g for g in s.at.values() if s.lo <= g < s.hi)}); e = G[0]; a = s.lo if s.sure else e          # a to e: what the game has behind the last one that has a place, up to the next
        what = lambda a, b: 0 if bss else len(s.rd(a, b).rstrip(b'\0')); line = lambda v: min(v & -v, s.p.align) if v else s.p.align          # the line something that begins at v can need
        behind = max((m for m, g in s.at.items() if s.lo <= g < s.hi), default=-1)          # the last variable that the game has in this stretch
        for i, (n, x, y, z) in enumerate(V):
            g = s.at.get(i); o = y - x; c = s.c[i]; last = i + 1 == len(V); how = None
            if g is None:
                twin = [f' (or {nice(V[m][0])} is, which stands where the game has these bytes)' for m in (i - 1, i + 1) if not bss and m in s.at and s.fits(i, s.at[m])]
                if bss: how = 'new' if a == e else hidden + f', or {prev} has another size' * bool(prev)
                else: how = f'new or other contents: the game has {what(a, e):,} other bytes ' + (f'behind {prev}' if prev else 'here') if what(a, e) else 'new' + ''.join(twin[:1])
            elif not s.lo <= g < s.hi:
                if not s.same(i, g, o if bss else c): how = 'other contents'
                elif not bss or g < BSS0: how = 'the same contents, but in another section or file'
            else:
                front = what(a, g) if i == 0 else 0; e = G[bisect.bisect_right(G, g)]; r = e - g; c = c if c <= r else s.end[i]; more = what(g + c, e)
                end = last or e == s.hi and i >= behind; direct = e == (s.hi if end else s.at.get(i + 1))          # end: the game has none of the block behind it (those that follow here are new, or stand in another section there)
                here, there = (1, min(e & -e, 64 if bss else 16)) if end else (min(line(e), line(y)),) * 2 if direct else (line(y), line(e))
                room = max(c, o - here + 1, r - there + 1) <= min(o, r); same = c <= r and s.same(i, g, c)          # room: the difference is only the way to the next one's line
                whole = room and not more and c <= r and s.same(i, g, c, None); s.room[i] = g, g if whole else g + what(g, e) + -what(g, e) % 4 - s.c[i], whole
                if n in s.unseen: how = hidden
                elif not same: how = 'other contents' + f', {r:,} bytes before, {o:,} now (up to the next one)' * (direct and not room)
                elif not last and i + 1 not in s.at: how = f'{r:,} bytes at the most before, {o:,} now' if bss and o - r >= here else None          # what is left belongs to that one
                elif more or r > o and not room: how = f'the game has {r - o if r > o else more:,} bytes more at its end or behind it' + ' (a text or number may have stood there)' * (last and s.p.group == '.rdata')
                elif not room: how = f'{r:,} bytes before, {o:,} now (up to the next one)'
                if front: how = (how + '; ' if how else '') + f'the game has {front:,} bytes more in front of it'
                a = g + (o if bss or not same else c); prev = nice(n)
            out.append((n, x, g if how != hidden else None, how))
        return out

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
def compare(M, K, Rd, edits):
    """every piece of our files in the new program against the game's. Fills K.lists"""
    N = K.lists = collections.defaultdict(list); K.count = collections.Counter(); K.rows = []; ties = set()
    for un in K.units:
        if not un.lib: ties |= set(re.findall(r'^// TIE: (\w+)', un.src.read_text(errors='replace'), re.M))
    K.bad = []; tables = []; names_at = collections.defaultdict(set); at_line = collections.defaultdict(set); [at_line[a].add(f) for un in M.units if not un.lib for a, f in un.pc]          # at_line: the functions that the // PC lines have at a place of the game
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
                if g is None:
                    other = Rd.instead.get(id(q)) if q is not None else None; line = f' (if the "// PC" line above {other} is this function\'s, put {other} above that line)' if other in {f for a_, f in base.pc} else ''
                    N['switch' if by_switch and not mine else 'new'].append((un.rel, n, a, g, 'new' + f', used where the game uses {other}' * bool(other) + line if not by_switch or mine else w)); continue
                order = n in ties and mine and only_order(Rd, p, g)
                if order: K.rows[-1] = (*K.rows[-1][:3], 'the same, in another order', *K.rows[-1][4:])
                elif n in ties and mine: w += '; a tie, but more than the order of its instructions is another' if order is False else '; a tie: whether only the order of its instructions is another cannot be said without xcrun llvm-objdump (xcode-select --install)'
                other = min(at_line[g], default=None) or next((z.nice() for v in M.units for z in v.pieces if z is not q and z.kind == '.text' and z.funcs and z.addr == g and z.same), None) if q.how == 'refs' and mine and not order and n not in at_line[g] else None
                if other: w += f'; or it is new, and used where the game uses {other}'
                N['ties' if order else 'switch' if by_switch and not mine else 'yours'].append((un.rel, n, a, g, w + (f'; also changed by {SWITCH}' if by_switch and mine else '')))
            elif lib: K.count['library constants and tables'] += 1; w and p.kind != '.bss' and N['library'].append(f'{p.nice()[:60]} ({un.rel}): {w}')
            elif not p.comdat and p.group in ('.data', '.bss', '.rdata'):
                if w is None: K.count['variables'] += len(variables(p)); continue
                b = Block(Rd, un, p, q); L = b.rows(); K.count['variables'] += len(L); L = [(un.rel, nice(n), a + x, ga, how) for n, x, ga, how in L if how]
                N['variables'] += L or [(un.rel, p.nice(), a, g, w + ', but where in this block could not be found out')] * (w != 'other variables' and not b.stops)          # (then only links do not agree, and the code that has them is reported; stops: a variable went elsewhere, and is reported there)
            elif w is None: K.count['constants'] += 1
            elif p.comdat == 5: tables.append((un, p, (un.rel, p.nice()[:60], a, g, w)))          # goes with a function: its table of exceptions
            elif g is None or p.name.startswith(CONTENT): K.count['new constants'] += 1          # (another number or text: what uses it is reported)
            else: N['constants'].append((un.rel, p.nice()[:60], a, g, w))
    # ---- globals without a value, which the linker places one by one
    ends = sorted({*M.ext.values()}); room = lambda a: next(iter(ends[bisect.bisect_right(ends, a):]), 1 << 32) - a
    for n, size in sorted(M.common.items()):
        if n in K.cname and n not in M.ext and n not in M.defs: N['variables'].append(('', nice(n), K.cname[n][0], None, 'new'))
        elif n in K.cname and n not in M.defs and any(M.exe.rd(M.ext[n], size)): K.count['variables'] += 1; N['variables'].append(('', nice(n), K.cname[n][0], M.ext[n], 'other contents'))          # it has a value in the game
        elif n in K.cname and n not in M.defs and size > room(M.ext[n]): N['variables'].append(('', nice(n), K.cname[n][0], M.ext[n], f'{room(M.ext[n]):,} bytes at the most before, {size:,} now'))
        elif n in K.cname and n not in M.defs and size + 32 <= room(M.ext[n]) < 1 << 24: N['variables'].append(('', nice(n), K.cname[n][0], M.ext[n], f'{room(M.ext[n]):,} bytes before, up to the next one that is known, {size:,} now'))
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
CLOCK = 'src/sh4/game/room/phenom_clock.c'
KINDS = 'src/sh4/game/enemy/en_kind.c'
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
    (TWINS, 'METER(5.0f));\n        EnemyClAddMove(obj, vec);\n        break;\n    case ESCAPE_LOOK:', 'METER(5.5f));\n        EnemyClAddMove(obj, vec);\n        break;\n    case ESCAPE_LOOK:', r'^    EnemyTwinsControlEscape  .*a tie, but more than the order', 'another number in a tie, which is no mere matter of order'),
    ('src/sh4/game/misc/misc_result.c', '{ 0x161, 0x162, 0x163, 0x164, 0x165, 0x169, 0x167, 0x168 }', '{ 0 }', r'^    id_result  .*other contents', 'a table set all to 0: the compiler puts it among the variables without contents'),
    ('src/sh4/game/enemy/effect/en_effect_flame.c', 'flame_width = 30.0f;', 'flame_width = 0.0f;', r'^    flame_width  .*other contents', 'a single number set to 0'),
    ('src/pc/main.c', 'int screen_size = 1;', 'int screen_size;', r'^    screen_size  .*other contents', 'a single number whose value is left out'),
    (CLOCK, 'static int clock_last_frame;', 'static int clock_last_frame = 3;', r'^    clock_last_frame  .*other contents', 'a value for a variable that had none: it goes among those with contents'),
    (CLOCK, 'speed / 12.0f', 'speed / 13.0f', r'^    PhenomClockMain  .*another number: 0\.07', 'another number with a point in a function: its instructions stay the same'),
    (KINDS, '0, EnemyCellDataPreserve, EnemyMushDataPreserve,', '0, EnemyCellDataPreserve, planted_preserve,', r'^    preserve_func  .*other contents', 'a table that leads to a new function'),
    (KINDS, 'static void (*preserve_func[', 'void planted_preserve(sfObj *obj) { EnemyMushDataPreserve(obj); obj->step = 3; }\nstatic void (*preserve_func[', r'^    planted_preserve  .*new', 'the new function of that table'),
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
    T = OUT / 'test'; T.mkdir(parents=True, exist_ok=True); import io, contextlib; log = io.StringIO(); global testing; left = [T, *(OUT / ('test' + x) for x in (*RESULT, '.same.tsv'))]; left[-1].unlink(missing_ok=True)
    try:
        with contextlib.redirect_stdout(log): testing = 'unchanged'; main([]); plant(T); testing = 'planted'; code = main(['--tree', str(T)])          # first the sources as they are: that leaves the list of their variables
        both = (OUT / 'test.txt').read_text().split(AGAIN); bad = code != 1
    except BaseException: print(log.getvalue()); raise
    finally: shutil.rmtree(T, ignore_errors=True); [f.unlink(missing_ok=True) for f in left[1:]]
    if len(both) == 1: print('The sources here are not the unchanged ones, so there is no list of their variables: tried only without it')
    for again, t in enumerate(both):          # the second time only the rows of the lists
        P = [q for q in PLANTED if not again or q[3][0] == '^']; lost = [q[4] for q in P if not re.search(q[3], t, re.M)]; n = re.search(r'FUNCTIONS CHANGED BY YOU: (\d+)', t); ok = n is not None and n[1] == '6'; bad |= bool(lost) or not ok
        if again: print(f'The same as if there were no list of the unchanged sources\' variables: {len(P) - len(lost)} of {len(P)} reported' + ''.join('\nNOT REPORTED then: ' + w for w in lost) + ('' if ok else f'\nNOT RIGHT then: {n and n[1]} functions reported as changed; 6 were'))
        else: print('\n'.join(('NOT REPORTED: ' if q[4] in lost else 'reported: ') + q[4] for q in P) + '\n' + ('' if ok else 'NOT RIGHT: ') + f'{n and n[1]} functions reported as changed; 6 were')
    return bad
testing = False          # set by test(): 'unchanged', then 'planted'
RESULT = ('.exe', '.pdb', '.map', '.txt', '.tsv')
AGAIN = 'THE SAME AGAIN, as if there were no list of the unchanged sources\' variables:'

def main(A):
    switch = '--without-edits' not in A; tree = R
    if '--tree' in A:
        t = A[A.index('--tree') + 1:][:1]
        if not t or t[0].startswith('--'): stop('--tree needs a folder behind it: another copy of the project, with its src and include')
        tree = pathlib.Path(t[0]).resolve()
    if [a for i, a in enumerate(A) if a not in ('--without-edits', '--tree') and A[i - 1:i] != ['--tree']]: stop('not understood. The first lines of tools/link/own.py say how it is used')
    if not (tree / 'src').is_dir() or not (tree / 'include').is_dir(): stop(f'{tree} has no src and include')
    name = 'test' if testing else 'sh4-own' if switch else 'sh4-own-2004'; OUT.mkdir(parents=True, exist_ok=True)
    for x in ('.txt', '.tsv'):                                        # the report of the run before stays, to compare with
        if (OUT / (name + x)).exists() and not testing: (OUT / (name + x)).replace(OUT / (name + '.before' + x))
    for x in RESULT: (OUT / (name + x)).unlink(missing_ok=True)       # an old result must not pass for a new one
    if not (R / 'work/sh4.exe').exists(): stop('work/sh4.exe is not there: your copy of the game\'s program (README.md, "Build it")')
    L = LB.find()
    if L is None: stop('the original libraries are needed here, and not all are there:\n' + '\n'.join('   ' + w for w in LB.why()) + '\npython3 -I tools/setup.py --fetch brings them. Where they come from: docs/setting-up.md, "The original libraries", and docs/libraries.md.\n'
                       'Without them you can still change a function and look at its code (tools/asmdiff.py) or build Konami\'s program (tools/link/final.py), but not a program with your change in it.')
    text = []; faults = []
    def say(s): print('  ' + s, flush=True); text.append('  ' + s)
    def fail(s): faults.append(s)
    print(f'THE SOURCES AS THEY ARE, {"with" if switch else "WITHOUT"} the changes made after Konami ({SWITCH})' + (f', from {tree}' if tree != R else ''), flush=True)
    compile_all(tree, say); model.removed = lambda: {}
    M = Sources(L); K = link(M, L, compile_with_switch(M) if switch else {}, switch, name, say)
    if testing == 'planted': spoil(K)
    Rd = Reader(M, K); compare(M, K, Rd, switch); N = K.lists; c = K.count; N['variables'] = in_one(N['variables'])
    for l in K.bad[:200]: fail(l)
    if len(K.bad) > 200: fail(f'... and {len(K.bad) - 200} more of this kind')
    say(f'inside: {c["pieces"]:,} pieces of code and data stand in the file as compiled, and all {c["links"]:,} links in them lead where their names say' if not K.bad else f'inside: {len(K.bad)} faults')
    idiff = whole_file(M, K, Rd, switch, fail, say); load(K, fail, say); leans(M, K, Rd, fail, say)
    # ---- what differs from the game; the variables by name, if a run in which nothing differed left their list
    same = OUT / (name + '.same.tsv'); T = listed(M, K, Rd); old = read_list(same); lines, mine = report(M, K, N, switch, idiff, False); alone = None
    if not mine and not faults:
        if old != {k: v[:5] for k, v in T.items()}: write_list(same, T)
    elif old is not None:
        alone = lines; N = collections.defaultdict(list, N); rows, N['gone variables'], blind = by_name(T, old); N['variables'] = [q for q in N['variables'] if q[0] in blind] + rows; lines, mine = report(M, K, N, switch, idiff, True)
    changed = sorted({r for k in ('yours', 'new') for r, *x in N[k]}); W_ = warnings_of(changed, switch) if changed and len(changed) <= 40 else []
    if W_: lines += ['THE COMPILER SAYS about the files with changed functions (some of it is true of Konami\'s lines too):'] + ['    ' + x for x in W_]
    if K.messages: lines += ['THE LINKER SAYS:'] + ['    ' + x[:300] for x in K.messages]
    if faults: lines += [f'CHECK FAILED: {len(faults)}'] + ['    ' + x for x in faults]
    more = ['', AGAIN, *alone] if testing and alone else []          # --test: also as it is for somebody who has no such list
    (OUT / (name + '.txt')).write_text('\n'.join([f'{name}.exe, {time.strftime("%Y-%m-%d %H:%M")}, sources: {tree}'] + text + [''] + lines + more) + '\n')
    short = lambda a: '' if a is None else f'{a:#x}'
    (OUT / (name + '.tsv')).write_text('address\tbytes\tin_the_game\tstate\tname\tfile\n' + ''.join(f'{a:#x}\t{z}\t{short(g)}\t{w}\t{n}\t{r}\n' for a, z, g, w, n, r in sorted(K.rows, key=lambda q: q[0])))
    for s, d in (('out.pdb', '.pdb'), ('out.map', '.map'), ('out.exe', '.exe')): shutil.copyfile(K.D / s, OUT / (name + d))
    print('\n'.join(l if len(l) <= 230 else f'{l[:190]} ... (the whole line: work/own/{name}.txt)' for l in lines[:90]) + (f'\n... {len(lines) - 90} more lines in work/own/{name}.txt' if len(lines) > 90 else ''))
    e = OUT / (name + '.exe'); print(f'MADE: work/own/{name}.exe, {e.stat().st_size:,} bytes, sha256 {hashlib.sha256(e.read_bytes()).hexdigest()[:16]}...  Lay it into a copy of the game\'s folder, beside SILENT HILL 4.exe.')
    return 1 if faults else 0

def report(M, K, N, switch, idiff, named):
    """-> (the lines of WHAT DIFFERS, how many things are not the game's and not changed by GOG_EDITS). named: the variables were compared by name, or can be"""
    c = K.count; lines = []; p_ = lines.append; short = lambda a: '' if a is None else f'{a:#x}'
    def table(title, L):
        p_(f'{title}: {len(L)}')
        for rel, n, a, g, w in sorted(L, key=lambda q: (q[0], q[3] or 0, q[1])): p_(f'    {n}  ({rel or "a global"})  {w}' + ('; ' * bool(w) + f'{short(g)} in the game' if g else '') + (f', {short(a)} now' if a and g else f'; at {short(a)}' if a else ''))
    mine = sum(len(N[k]) for k in ('yours', 'new', 'gone', 'variables', 'gone variables', 'constants', 'library')) + len(idiff) + hasattr(K, 'start_diff')
    p_('WHAT DIFFERS from Konami\'s program (the game\'s, the changes by hand taken back):')
    places = [e[3] for e in M.exe.edits if e[1].strip(b'\xcc\0')]          # the changed places, without the new code in spare bytes
    if not mine and not N['switch']:
        p_(f'  NOTHING DIFFERS, as far as it can be known: {places.count("inferred")} of the {len(places)} places are inferred, and the manifest is the later one (docs/hand-edits.md)')
        p_('  Every function, variable and table is the game\'s; only the addresses are others')
    if N['switch']: table(f'  functions changed by {SWITCH} (docs/hand-edits.md)', N['switch'])
    if N['gone by switch']: p_('    no longer in the program, because only those used them: ' + ', '.join(q[1] for q in N['gone by switch']))
    if switch and not mine: p_(f'  Nothing else differs. (A change of yours inside #ifdef {SWITCH} is not told apart from the functions above.)')
    for k, t in (('yours', '  FUNCTIONS CHANGED BY YOU'), ('new', '  NEW FUNCTIONS'), ('gone', '  functions of the game that are NOT in the program any more'), ('variables', '  VARIABLES AND TABLES that are new or have other contents'),
                 ('gone variables', '  variables and tables of the game that are NOT in the program any more'), ('constants', '  constants with other contents')):
        if N[k]: table(t, N[k])
        if N[k] and k == 'variables' and not named: lines.extend(['    (Not certain which: the game\'s program has no names and no borders between variables, so one beside the changed variable can stand here in its place,',
            '     also one of another file. To have them by name, run this once on unchanged sources (--tree FOLDER, a fresh copy of the project), then on yours again.)'])
    if N['library']: p_(f'  of the libraries, not in the game or not the same: {len(N["library"])}'); lines += ['    ' + x for x in N['library']]
    if idiff: p_('  imports: ' + '; '.join(idiff))
    if hasattr(K, 'start_diff'): p_('  start-up lists: ours ' + str([n[0] for a, n in K.start_diff[0]]) + ', the game\'s ' + str([n[0] for a, n in K.start_diff[1]]))
    if N['ties']: table('  ties: the same instructions, some in another order or with other places on the stack (docs/open-functions.md), no change', N['ties'])
    p_(f'  All others are the same but for addresses: {c["same functions"]:,} of {c["functions"]:,} functions of the game\'s own code, {c["library functions"] - sum(1 for x in N["library"]):,} of the libraries, {c["variables"] - len(N["variables"]):,} variables and tables, {c["constants"]:,} constants and other tables.')
    if len(N['yours']) > 1: lines.extend(['  (A function you did not touch may be among those changed: when you added names to a header it uses, the compiler orders a few instructions another way;',
        '   when the compiler put a function you changed into it; or when a table no longer holds the address of a static function, or now does. docs/changing-the-game.md, "What can break".)'])
    return lines, mine

# ---------------------------------------------------------------------------------------------------------------------------------
# The variables by name. The game's program has neither names nor borders between its variables, so from it alone it often cannot be told WHICH variable was
# changed: one beside it can be named in its place (class Block does what can be done). So a run in which nothing differs from the game leaves a list of its
# variables, work/own/<name>.same.tsv: file, name, section, bytes up to the next one, how many of them it needs at the least, a checksum of contents and links,
# place in the game. A later run compares its variables with that list by name. The game's program is then asked only about the lists of scenes
# (scene_obj_data.h), where a row is called by its line and one row more or less gives all rows behind it other names.
# (A static variable that no code uses has room in the compiled file but no name: its bytes count to the one before it, "up to the next one that is used".)
LINES = re.compile(r'_[A-Z][A-Z_0-9]*_\d+$')
THREE = {'_float_log2e', '_float_one', '_ftoi_ofs'}          # sh4.h gives them to every file
def listed(M, K, Rd):
    """{(file, name): (section, bytes, the least, checksum, place in the game or None, place now)} for the variables of the program as linked. File '': a global without a value"""
    T = {}
    for un in K.units:
        for p in () if un.lib else un.pieces:
            a = K.landed.get(id(p)); q = Rd.q.get(id(p)); g = q.addr if q is not None else None
            if p.comdat or p.group not in BLOCKS or a is None: continue
            V = variables(p); L = sorted(p.relocs)
            for (n, x, y, z), nxt in zip(V, V[1:] + [None]):
                line = min(nxt[1] & -nxt[1], p.align) if nxt else 1          # so many bytes less one, in front of the next variable, can be only the way to its line
                d = (p.data[x:y] if p.data is not None else b'').rstrip(b'\0'); l = [(off - x, t, un.obj.symbols[k].name) for off, k, t in L if x <= off < y]
                T[un.rel, n] = (p.group, y - x, max(y - x - line + 1, len(d), *(o + 4 for o, t, m in l), 1), hashlib.sha256(repr((d, l)).encode()).hexdigest()[:12] if d or l else '', g + x if g is not None else None, a + x)
    for n, size in M.common.items():
        if n in K.cname and n not in M.defs: T['', n] = ('.bss', size, size, '', M.ext.get(n), K.cname[n][0])
    return T

def in_one(rows):
    """the three numbers of sh4.h in a new file: one row"""
    for r in {q[0] for q in rows}:
        three = [q for q in rows if q[0] == r and '_' + q[1] in THREE and q[4].startswith('new')]
        if len(three) == 3: rows = [q for q in rows if q not in three] + [(r, 'float_log2e, float_one, ftoi_ofs', min(q[2] for q in three), None, 'new: sh4.h gives them to every file')]
    return rows

def write_list(path, T): path.write_text(''.join('\t'.join(map(str, (*k, *v[:4], '' if v[4] is None else hex(v[4])))) + '\n' for k, v in sorted(T.items())))
def read_list(path):
    try: return {(q[0], q[1]): (q[2], int(q[3]), int(q[4]), q[5], int(q[6], 16) if q[6] else None) for q in (l.split('\t') for l in path.read_text().split('\n') if l)}
    except (OSError, ValueError, IndexError): return None

def by_name(T, old):
    """the variables of this run (T) against those of the run in which nothing differed (old) -> the rows for the report; those that are gone; the files where names do not tell"""
    now = collections.defaultdict(dict); was = collections.defaultdict(dict); rows = []; new = []; gone = {}
    for (r, n), v in T.items(): now[r][n] = v
    for (r, n), v in old.items(): was[r][n] = v
    F = {r for r in {*now, *was} if {n: v[:4] for n, v in now[r].items()} != {n: v[:4] for n, v in was[r].items()}}; blind = {r for r in F if any(LINES.match(n) for n in (*now[r], *was[r]))}
    how = lambda v, o: ', '.join(['other contents'] * (v[3] != o[3]) + ['the same contents, but in another section or file'] * (v[3] == o[3] and v[0] != o[0]) + [f'{o[1]:,} bytes before, {v[1]:,} now (up to the next one that is used)'] * (max(v[2], o[2]) > min(v[1], o[1])))
    for r in sorted(F - blind):
        rows += [(r, nice(n), v[5], was[r][n][4], how(v, was[r][n])) for n, v in now[r].items() if n in was[r]]; new += [(r, n, v) for n, v in now[r].items() if n not in was[r]]
        gone.update({(r, n): o for n, o in was[r].items() if n not in now[r]})
    for r, n, v in new:          # was it in another file, or a global without a value?
        k = next((k for k in gone if k[1] == n), None); o = gone.pop(k) if k else None
        rows.append((r, nice(n), v[5], o[4] if o else None, (how(v, o) or 'the same contents, but in another section or file') if o else 'new'))
    return in_one([q for q in rows if q[4]]), [(r, nice(n), None, o[4], f'{o[1]:,} bytes (up to the next one that is used)') for (r, n), o in gone.items()], blind

if __name__ == '__main__':
    atexit.register(shutil.rmtree, coff.WORK / 'link', ignore_errors=True)
    try: sys.exit(test() if sys.argv[1:] == ['--test'] else main(sys.argv[1:]))
    except (Stop, WH.Failed, KON.Failed) as x: print('NOT MADE:', x); sys.exit(2)
    except SystemExit as x:
        if isinstance(x.code, str): print('NOT MADE:', x.code); sys.exit(2)
        raise
    except Exception:          # a fault of this tool
        import traceback; traceback.print_exc(); print('NOT MADE: own.py itself failed (above), which is no fault of your change. There is no new program in work/own'); sys.exit(2)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
