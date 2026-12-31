"""Build the whole Xbox program from source: the game's files (xbox/) AND the library's (libs/xbox/), joined by the stock linker, and compare the result with the owner's file byte for byte.
The sister tools: final.py links the game's objects and takes everything of Microsoft's from the owner's file. This tool takes from that file only what no source gives yet.
The page about it: docs/xbox/complete-file.md. The tool's own test: prove_complete.py
What it does
  1. Game: runs the first two parts of final.py as they stand there (compile, cut the objects into pieces, find each piece's place). Nothing of it is written twice, so a change of final.py counts here too
  2. Libraries: runs libs/tools/judge.py over everything (compile, compare) and cuts those objects into pieces the same way. A function is taken when the judge says MATCH. Its place is the one of
     libs/xbox/<LIBRARY>/places.tsv. A text, a number or a table of the compiler's gets its place from the piece that points at it
  3. The link: LINK 7.10 (/SUBSYSTEM:XBOX, through wibo) gets the pieces in the order in which the program has them, each with its own names and its links open. The linker gives every piece its address and
     fills in every link by name. (Public names are the compiler's; a private one gets its file added, because two files may use the same.) The table of kernel functions is made by the linker too, from an import library that LIB makes out of libs/xbox/kernel.tsv; the order of its entries is given
  4. THE LINKER NEVER GETS A BYTE OF THE OWNER'S FILE. Where no source of ours has something, it gets a HOLE of the right length, filled with the byte 0xE5. So whatever is right behind the link is ours
     or the linker's. Every piece is compared there; one that is not equal is named and is a hole in the next link
  5. Only then are the holes, and nothing else, filled from the owner's file, the Xbox file is written (xbewrite.py), and compared
  6. The names: a second link, of the WHOLE objects as the compiler wrote them, says which names nothing defines and which are defined twice; and how many functions the linker lays where the
     program has them when only the order of the files is given. Nothing of it goes into the file. The names count for the exit status, the order does not
  7. The count: how many bytes come from source, held against the last accepted run
Usage: python3 -I tools/xbox/link/complete.py [-v] [--tree <folder>] [--no-names] [--accept [--fewer]]
       -v           names everything, not only the first forty
       --tree       a copy of libs/xbox in its place (it must lie in the project); SH4_XBOX_TREE=<folder> in front of the command: a copy of xbox/, as in final.py. The results of a copy go to
                    work/xbox/link/complete-<name of the copy>/ and not into the files named below
       --no-names   without step 6. The last line says then that the names were not looked at
       --accept     writes tools/xbox/link/accepted.tsv: how many bytes come from source today, for each part of the program, the game's and the libraries' apart. Only from xbox/ and libs/xbox themselves, with
                    the names, and only if nothing else is wrong. Where a number has fallen it needs --fewer too, so that nobody takes it down by mistake
       --accepted   another list in the place of tools/xbox/link/accepted.tsv, to read and to write: for trials
       --judge      another judge in the place of libs/tools/judge.py: try a changed one here before it goes in, because this tool runs its code
       --xtlid      another list in the place of tools/xbox/link/xtlid.tsv
       --write-xtlid   writes tools/xbox/link/xtlid.tsv anew: the numbers from the program, the names from the pieces (or, for a function that does not match yet, from the lists) that stand at the addresses
                       beside them. After a name in it has changed
       --spoil <function>, --misdirect <function>   two tests of the tool itself, for prove_complete.py: after the piece was found right and before the link, one byte of it is changed, or its first
                    link by name gets the name of another function. The tool must name it as different after the link
Writes into work/xbox/link/
  complete.xbe             the program
  complete-from-file.tsv   every stretch that comes from the owner's file: where in the file, address, bytes, part, what it is
  complete-names.tsv       names that nothing defines, and names defined more than once
  complete-order.tsv       where the linker, left to itself with the whole objects, lays two neighbours otherwise than the program has them
  complete-pieces.tsv      every piece of ours: part, address, bytes, game or library, file, name, its links by kind, how its place was found
Kinds of links: own    the name is defined by a piece of ours that stands in the program: the linker resolved it, nothing is taken
                kernel an entry of the table of kernel functions, made by the linker
                list   the name stands in a hole; a list (places.tsv, or a // XBOX line) says where
                number no place but a number, by places.tsv
                read   no list has the name: its address was read from the owner's program at the very place where the link stands. Such a link proves nothing by itself
THE RULE. The file is made equal by filling the holes from the owner's file, so it is equal whatever is missing: that alone says nothing about the sources. The exit status is 0 only if all of this is so:
  1. the file equals the owner's in every byte;
  2. no piece of ours is wrong or gone: its bytes, its links, its place, the section that its source names; and all that libs/xbox/matched.txt has is there;
  3. the judge of the libraries has nothing against the tree: no BUILD FAILED, FAULT, LOST or WRONG (a library function that does not match yet is none of these);
  4. every name is defined, and once: the linker makes a program of the whole objects by itself, without /FORCE. (--no-names leaves this out, but for one thing: a name that only a list knows, at a place
     where a piece of ours stands that is called otherwise.)
  5. in no part of the program do fewer bytes come from the game's source or from the libraries' than in the last accepted run (tools/xbox/link/accepted.tsv); memory without a value counts too.
Each thing that is not so has a line BUT, and the last line says yes or no and how many bytes are from source. OPEN names a library function that does not match yet: it is taken from the owner's file and is no
fault, as long as the last accepted run did not have it either.
Exit status: 0 all five. 1 one of them is not so. 2 nothing was made (something is missing, the game does not compile, the linker failed, the tool broke down)."""
import sys, os
if os.name == 'nt' and __name__ == '__main__' and not hasattr(sys, 'sh4_windows'): import subprocess, pathlib; sys.exit(subprocess.run([sys.executable, '-I', pathlib.Path(__file__).resolve().parents[3] / 'tools/windows.py', *sys.argv]).returncode)   # on Windows: through tools/windows.py
import sys, os, re, struct, argparse, pathlib, hashlib, collections, bisect, shutil, subprocess, importlib.util, traceback, fcntl
R = pathlib.Path(__file__).resolve().parents[3]
for q in ('tools/xbox', 'tools/link', 'tools/xbox/link'): sys.path.insert(0, str(R / q))
ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
ap.add_argument('-v', action='store_true'); ap.add_argument('--tree', default='libs/xbox'); ap.add_argument('--no-names', action='store_true'); ap.add_argument('--judge', default='libs/tools/judge.py'); ap.add_argument('--xtlid', default='tools/xbox/link/xtlid.tsv'); ap.add_argument('--write-xtlid', action='store_true'); ap.add_argument('--spoil', default=''); ap.add_argument('--misdirect', default=''); ap.add_argument('--accept', action='store_true'); ap.add_argument('--fewer', action='store_true'); ap.add_argument('--accepted', default='tools/xbox/link/accepted.tsv'); ap.add_argument('--jobs', type=int, default=6)
A = ap.parse_args()
def stop(why): print(why, file=sys.stderr); sys.exit(2)
def crashed(*what): traceback.print_exception(*what); sys.stdout.flush(); os._exit(2)      # a tool that breaks down has judged nothing: 2, not Python's own 1
sys.excepthook = crashed
from coff import Obj, plain
from mkobj import obj_bytes
import xbewrite
LIBTREE = (R / A.tree).resolve(); COPY = LIBTREE != R / 'libs/xbox' or os.environ.get('SH4_XBOX_TREE', 'xbox') != 'xbox'
if not LIBTREE.is_dir() or R not in LIBTREE.parents: stop(f'--tree {A.tree}: no such folder in the project')
ACCEPT = (R / A.accepted).resolve()
if A.accept and (A.no_names or A.accepted == 'tools/xbox/link/accepted.tsv' and (COPY or A.spoil or A.misdirect or A.judge != 'libs/tools/judge.py' or A.xtlid != 'tools/xbox/link/xtlid.tsv')) or A.fewer and not A.accept:
    stop('--accept takes xbox/ and libs/xbox as they are, with the names and with nothing changed on purpose (into another list, --accepted, it writes from a copy too); --fewer goes with --accept')
TAG = '-'.join(['complete'] + [re.sub(r'\W+', '-', pathlib.Path(t).name if t.count('/') < 3 else '-'.join(pathlib.Path(t).parts[-2:])) for t, usual in ((A.tree, 'libs/xbox'), (os.environ.get('SH4_XBOX_TREE', 'xbox'), 'xbox')) if t != usual])
LINKDIR = R / 'work/xbox/link'; WORK = LINKDIR / TAG; RESULT = WORK if COPY else LINKDIR; WORK.mkdir(parents=True, exist_ok=True)
_lock = open(WORK / 'lock', 'w'); fcntl.flock(_lock, fcntl.LOCK_EX)      # two runs on one tree would write over each other's objects: the second waits
WIBO = R / 'toolchain/wibo/wibo'; BIN = R / 'toolchain/msvc7.1/Bin'
u = lambda b, f, o: struct.unpack_from('<' + f, b, o); up = lambda v, a: (v + a - 1) // a * a
HOLE = 0xE5; DIR32, SECREL, REL32 = 6, 0x0b, 0x14
MS = ['D3D', 'D3DX', 'XGRPH', 'DSOUND', 'XMV', 'XPP']      # each holds a library: its code, behind it its tables and variables, behind them those without a value
ORDER = ['.text', *MS, '.rdata', '.data', 'DOLBY']      # the sections that a link makes, in the program's order

# ---------------------------------------------------------------- 1. the game's pieces, by final.py
def game_part():
    path = R / 'tools/xbox/link/final.py'; text = path.read_text(); mark = '\ndef plan(placed):'
    if text.count(mark) != 1: stop('tools/xbox/link/final.py has changed: complete.py runs it up to its function plan(), and that is not there (once) any more')
    ns = {'__name__': 'final_part', '__file__': str(path)}; old = sys.argv; sys.argv = [str(path), '--jobs', str(A.jobs)]
    try: exec(compile(text[:text.index(mark)], str(path), 'exec'), ns)
    finally: sys.argv = old
    lack = [n for n in 'X ORIG SEC OCC TWINS OBJS WRONG PLACE placed_all syms_of final_name pictures_in PICTURES GAME_END LEFTOUT'.split() if n not in ns]
    if lack: stop(f'tools/xbox/link/final.py has changed: complete.py needs its {", ".join(lack)}')
    return ns
G = game_part(); X = G['X']; ORIG = G['ORIG']; SEC = G['SEC']; syms_of = G['syms_of']; final_name = G['final_name']; pictures_in = G['pictures_in']; GAME_END = G['GAME_END']
if not X.right: stop(X.wrong)
TEXT0 = SEC['.text'][0]; DATA0, DATA_FILE, DATA1 = SEC['.data'][0], SEC['.data'][0] + SEC['.data'][3], SEC['.data'][0] + SEC['.data'][1]
def mem(a, n): return X.rd(a, n)                        # the owner's program as it stands in memory
def raw(a, n):                                          # only what the file itself holds
    nm = X.where(a)
    if nm is None: return b''
    va, vs, ra, rs, fl = SEC[nm]; return ORIG[ra + a - va:ra + min(a - va + n, rs)] if a - va < rs else b''
def in_file(a, e):                                      # how many bytes of a..e the file holds
    nm = X.where(a); return max(0, min(e, SEC[nm][0] + SEC[nm][3]) - a) if nm else 0

class Piece:
    """A section of a compiled object (or some functions of it), as the linker gets it. lo: where it begins in that section"""
    __slots__ = 'origin file name addr size data relocs align obj sec lo part how code note blank'.split()
    def end(s): return s.addr + s.size
    def names(s): return [(y, y.value - s.lo) for y in syms_of(s.obj, s.sec) if s.lo <= y.value <= s.lo + s.size] if s.lo or not isinstance(s.sec, int) else [(y, y.value) for y in syms_of(s.obj, s.sec)]
def part_of(a):                                         # the stretch of the program an address lies in
    nm = X.where(a); return '.bss' if nm == '.data' and a >= DATA_FILE else nm
def differs(p, a=None):                                 # where the bytes of a piece are not the program's; links and holes left open
    a = p.addr if a is None else a; g = mem(a, p.size)
    if len(g) < p.size: return [0]
    open_ = {i for off, _, _ in p.relocs for i in range(off, off + 4)} | p.blank; d = p.data if p.data is not None else bytes(p.size)
    return [i for i in range(p.size) if i not in open_ and d[i] != g[i]]
WRONG = [(w, n, 'xbox/' + f if f[:4] == 'src/' else f) for w, n, f in G['WRONG']]      # (what is wrong, name, file): every line of it is a line BUT and ends the run with 1
OPEN = []                                               # (address, bytes, name, file, the judge's words): library functions that do not match yet
NOTES = []
def of_game(q):
    p = Piece(); p.origin = 'game'; p.file = q.file; p.name = q.func; p.addr = q.addr; p.size = q.size; p.relocs = q.relocs; p.align = q.align; p.obj = q.obj; p.sec = q.sec; p.lo = 0; p.part = q.out; p.how = q.how
    p.code = q.out == '.text'; p.note = ''; p.data = q.data; p.blank = frozenset()
    if q.pict:                                          # a picture inside a block of the game: game data that is never source. final.py puts the owner's bytes there; here they are a hole in the piece
        d = bytearray(next(x for x in q.obj.sections if x.num == q.sec).data); p.blank = frozenset(i for i in pictures_in(q.addr, q.size) if not d[i])
        for i in p.blank: d[i] = HOLE
        p.data = bytes(d)
    return p
GAME = [of_game(q) for q in G['placed_all']()]; GAMETWINS = [of_game(q) for q in G['TWINS']]

# ---------------------------------------------------------------- 2. the libraries' pieces, by judge.py
spec = importlib.util.spec_from_file_location('judge', R / A.judge); J = importlib.util.module_from_spec(spec); spec.loader.exec_module(J)
J.OUT = WORK / 'libs'
try:
    j = J.Judge(LIBTREE); FILES = j.run(J.LIBRARIES)
    lack = [n for o, L in ((J, 'private'), (j, 'verdicts data objects places starts size library p broken out faults against_accepted'), (j.places, 'rows find absent kernel'), (j.p, 'kernel')) for n in L.split() if not hasattr(o, n)]
except (AttributeError, TypeError) as e: lack = [str(e)]
if lack: stop(f'{A.judge} has changed: complete.py runs its code and needs its {", ".join(lack)}')
LIBOBJ = {name: Obj(j.out / (name + '.obj')) for name in j.objects}      # library/file -> the same object, read by coff.py
for f, words in j.broken: WRONG.append(('it does not compile: ' + (next((l.strip() for l in words.splitlines() if 'error' in l.lower()), '') or words.strip()[-200:]), 'the whole file', 'libs/xbox/' + str(f.relative_to(LIBTREE))))
ACCEPTED = {}                                           # what stands in libs/xbox/matched.txt: (address, kind) -> (library, name, bytes)
for l in (LIBTREE / 'matched.txt').read_text().splitlines() if (LIBTREE / 'matched.txt').exists() else []:
    q = l.split()
    if q and q[0][:2] == '0x': ACCEPTED[(int(q[0], 16), q[1])] = (q[2], q[3], int(q[4]))
WORD = {(v.file, v.name): v for v in j.verdicts}; DATAWORD = {(v.file, v.name): v for v in j.data}; DROPPED = collections.Counter()
def lib_piece(name, ob, x, lo, size, addr, how, title, note=''):
    p = Piece(); p.origin = 'library'; p.file = 'libs/xbox/' + name; p.name = title; p.addr = addr; p.size = size; p.obj = ob; p.sec = x.num; p.lo = lo; p.how = how; p.part = part_of(addr); p.note = note; p.blank = frozenset()
    p.code = bool(x.flags & 0x20); p.data = x.data[lo:lo + size] if x.data is not None else None; p.relocs = [(off - lo, k, t) for off, k, t in x.relocs if lo <= off < lo + size]; p.align = x.align if not lo else 1; return p
LIBCODE = []; ODD = []
for name, o in sorted(j.objects.items()):
    ob = LIBOBJ[name]
    for number, F in sorted(o.functions.items()):
        x = ob.sections[number - 1]; V = [(f, next((WORD[(name, n.name)] for n in f[2] if (name, n.name) in WORD), None)) for f in F]; here = [(f, v) for f, v in V if v and v.address is not None]
        for f, v in V:
            if not v or v.address is None: DROPPED[v.word if v else 'without a word of the judge'] += 1
            if v and v.word == 'NO PLACE': NOTES.append(f'{v.name} in libs/xbox/{name}: a function without a place in places.tsv, so it is not in the program')
        for f, v in here:
            if v.word == 'FROM GAME': DROPPED[v.word] += 1
            elif v.word != 'MATCH':
                if (v.address, 'function') in ACCEPTED: WRONG.append((f'it matched before (matched.txt), and the judge says {v.word} now: {v.text[:160]}', v.name, 'libs/xbox/' + name))
                else: OPEN.append((v.address, j.size.get(v.address, 0), v.name, 'libs/xbox/' + name, f'{v.word}: {v.text}'))
        good = [(f, v) for f, v in here if v.word == 'MATCH']
        if not good: continue
        if len(good) == len(F) and len({v.address - f[0] for f, v in good}) == 1:      # the whole section stands in the program as the compiler wrote it, with what stands in front of its first function
            f, v = good[0]; LIBCODE.append(lib_piece(name, ob, x, 0, x.size, v.address - f[0], 'list', ' '.join(q.name for _, q in good[:3]) + (' ...' if len(good) > 3 else '')))
        else:
            for f, v in good: LIBCODE.append(lib_piece(name, ob, x, f[0], f[1] - f[0], v.address, 'list', v.name)); ODD.append(v.name)

# ---- where the pieces stand: no two on one place
OCC = collections.defaultdict(list); STARTS = collections.defaultdict(list); TWINS = []         # part -> [(address, piece)] in order; pieces that are identical to one that stands there: the linker of the original kept one, the others lend their names
def put(p):
    """-> 'placed', 'twin' or why not"""
    if p.part is None: return 'the program has nothing at this address'
    if p.addr % p.align: return f'the compiler wants it on a line of {p.align} bytes, but {p.addr:#x} is not on one'
    L = OCC[p.part]; i = bisect.bisect_left(STARTS[p.part], p.addr)
    for k in (i - 1, i):
        if 0 <= k < len(L):
            q = L[k][1]
            if q.addr == p.addr and q.size == p.size and (q.data or bytes(q.size)) == (p.data or bytes(p.size)): TWINS.append((p, q)); return 'twin'
            if q.addr < p.end() and p.addr < q.end(): return f'it claims bytes of {q.name[:80]} ({q.file}) at {q.addr:#x}'
    L.insert(i, (p.addr, p)); STARTS[p.part].insert(i, p.addr); return 'placed'
def placed_all(): return [p for part in ORDER[:-1] + ['.bss', 'DOLBY'] for _, p in OCC[part]]
for p in GAME:
    r = put(p)
    if r != 'placed': WRONG.append((r, p.name, p.file))
at_ = {(p.part, p.addr): p for p in GAME}
for p in GAMETWINS:
    if (p.part, p.addr) in at_: TWINS.append((p, at_[(p.part, p.addr)]))
def take(p):                                            # a library piece: into the program, if its bytes are right
    d = differs(p)
    if d: WRONG.append((f'its bytes are not the program\'s at {p.addr:#x}: {len(d)} differ, first at +{d[0]:#x}', p.name, p.file)); return False
    r = put(p)
    if r not in ('placed', 'twin'): WRONG.append((r, p.name, p.file))
    return r in ('placed', 'twin')
for p in sorted(LIBCODE, key=lambda p: (p.addr, p.file)): take(p)

# ---- names
def link_name(p, y): return y.name if y.cls == 2 else f'{y.name}?{p.file}?{y.idx}'      # the one name of a symbol in the link: a public name as it is, a private one with its file and its number there
def is_section(ob, y): return y.cls == 3 and y.sec > 0 and y.naux and y.value == 0 and y.name == ob.sections[y.sec - 1].name
def constant(n): return n.startswith(('??_C@', '__real@', '__xmm@'))
def lib_file(p): return p.file[len('libs/xbox/'):] if p.origin == 'library' else None
class Names:
    """Every name that the pieces in the program define, and where a link of a piece leads"""
    def __init__(s):
        s.spot = collections.defaultdict(list); s.public = collections.defaultdict(dict)      # (object, section) -> [(lo, hi, address, piece, the one that stands there)]; public name -> {address: (piece, the one that stands there)}
        for p, q in [(p, p) for p in placed_all()] + TWINS:
            if isinstance(p.sec, int): s.spot[(id(p.obj), p.sec)].append((p.lo, p.lo + p.size, p.addr, p, q))
            for y, at in p.names():
                if y.cls == 2: s.public[y.name].setdefault(p.addr + at, (p, q))
    def lead(s, p, i):
        """link i of the piece p -> (address of the name, kind, the name in the link)"""
        off, k, t = p.relocs[i]; y = p.obj.symbols[k]; add = u(p.data, 'i', off)[0]; there = u(mem(p.addr + off, 4), 'I', 0)[0]; shown = ((p.addr + off + 4 + there if t == REL32 else there) - add) & 0xffffffff
        for _ in range(3):
            P = s.public.get(y.name, {}) if y.cls in (2, 105) else {}
            if y.cls == 2 and constant(y.name):         # a text or a number: its name is made of its contents, and the program may hold it twice. The place that the program goes to counts, and must be ours
                if shown in P: return shown, 'own', y.name if shown == next(iter(P)) else f'{y.name}?{P[shown][0].file}'
                break
            if y.sec > 0:
                at = add if is_section(p.obj, y) else y.value; hit = [q for q in s.spot.get((id(p.obj), y.sec), []) if q[0] <= at <= q[1]]
                if hit: lo, hi, a, piece, _ = next((q for q in hit if at < q[1]), hit[0]); return a + y.value - lo, 'own', link_name(piece, y)
            if P: a = next(iter(P)); return a, 'own', y.name
            if y.cls == 105 and y.aux and y.name not in s.public: y = p.obj.symbols[u(y.aux, 'I', 0)[0]]; continue      # a second name that the compiler gave: the first one counts
            break
        file = lib_file(p); n0 = final_name(p.file, y)
        r = j.places.find(y.name, file if y.cls == 3 else None) if not constant(y.name) and not y.name.startswith(('$', '.')) else None
        if r and r[2] == 'kernel': return r[0], 'kernel', y.name
        if r and r[1] == 'number': return r[0], 'number', y.name
        if y.sec == -1: return y.value, 'number', y.name
        if not file and n0 in G['PLACE']: return G['PLACE'][n0], 'list', n0
        if r: return r[0], 'list', n0
        return shown, 'read', f'{n0}?at?{shown:x}'

# ---- data: a section is taken when the names in it give one place, by the lists or by what points at it, and its bytes are the program's there
def is_data(x): return x.size and not x.flags & 0xa20 and not x.name.startswith(('.debug', '.drectve', '.tls'))
WAIT = [(name, x) for name, ob in sorted(LIBOBJ.items()) for x in ob.sections if is_data(x)]; COMMON = {}      # COMMON: `int x;` without a value; the linker gives each its room
def title(ob, x):
    ys = [y for y in ob.syms_in(x.num) if not y.name.startswith('$')] or ob.syms_in(x.num)
    if not ys: return x.name
    n = ys[0].name; return 'text ' + repr((x.data or b'').split(b'\0')[0][:30].decode('latin1')) if n.startswith('??_C') else 'number ' + n[7:] if n.startswith('__real@') else n + (f' and {len(ys) - 1} more' if len(ys) > 1 else '')
def by_lists(name, ob, x):                              # -> {place of the section: names that say so}
    B = collections.defaultdict(list)
    for y in ob.syms_in(x.num):
        r = j.places.find(y.name, name if y.cls == 3 else None) if not J.private(y.name) else None
        if r and r[1] in ('data', 'merged'): B[r[0] - y.value].append(y.name)
    return B
later = []
for name, x in WAIT:                                    # first the lists
    ob = LIBOBJ[name]; B = by_lists(name, ob, x); absent = [y.name for y in ob.syms_in(x.num) if j.places.absent.get((y.name, name if y.cls == 3 else ''))]
    if not B: later.append((name, x)); DROPPED['data: left out by the linker, or a stand-in'] += bool(absent); continue
    a = max(B, key=lambda b: len(B[b])); note = next((v.word for y in ob.syms_in(x.num) for v in [DATAWORD.get((name, y.name))] if v and v.word == 'EQUAL BUT'), '')
    if len(B) > 1: WRONG.append(('its variables do not lie to each other as in the program: ' + ', '.join(f'{B[b][0]} wants the block at {b:#x}' for b in sorted(B)[:3]), title(ob, x), 'libs/xbox/' + name)); continue
    p = lib_piece(name, ob, x, 0, x.size, a, 'list', title(ob, x), note)
    if p.part is None: WRONG.append((f'the program has nothing at {a:#x}', p.name, p.file)); continue
    if p.part == '.bss' and p.data is not None:
        if p.data.strip(b'\0') or p.relocs: WRONG.append((f'it has a value, but {a:#x} lies in the memory without values', p.name, p.file)); continue
        p.data = None
    elif p.data is None and p.part == '.data': WRONG.append((f'it has no value here, but its place, {a:#x}, lies among the values', p.name, p.file)); continue
    take(p)
for name, ob in sorted(LIBOBJ.items()):                 # `int x;` in C
    for y in ob.symbols:
        if y and y.cls == 2 and y.sec == 0 and y.value and y.name not in COMMON:
            r = j.places.find(y.name); COMMON[y.name] = r
            if not r: continue
            p = Piece(); p.origin = 'library'; p.file = 'libs/xbox/' + name; p.name = y.name; p.addr = r[0]; p.size = y.value; p.data = None; p.relocs = []; p.obj = ob; p.sec = G['Common'](y); p.lo = 0; p.part = part_of(r[0]); p.how = 'list'; p.code = False; p.note = ''; p.blank = frozenset()
            p.align = 1
            while p.align < min(p.size, 32): p.align *= 2
            take(p)
while True:                                             # then what points at it
    N = Names(); seen = collections.defaultdict(set); new = 0
    for p in placed_all() + [t for t, _ in TWINS]:
        for i in range(len(p.relocs)):
            off, k, t = p.relocs[i]; y = p.obj.symbols[k]
            if t not in (DIR32, REL32) or y.sec <= 0 and y.cls != 2: continue
            a, kind, n = N.lead(p, i)
            if kind == 'read': seen[(id(p.obj), y.sec) if y.sec > 0 else y.name].add(a - (y.value if y.sec > 0 else 0)); y.cls == 2 and seen[y.name].add(a)
    left = []
    for name, x in later:
        ob = LIBOBJ[name]; B = set(seen.get((id(ob), x.num), ())) or {a - y.value for y in ob.syms_in(x.num) if y.cls == 2 for a in seen.get(y.name, ())}
        if not B: left.append((name, x)); continue
        new += 1; ok = False
        for a in sorted(B):
            p = lib_piece(name, ob, x, 0, x.size, a, 'link', title(ob, x))
            d = differs(p) if p.part else [0]
            if d: WRONG.append((f'something of ours points at {a:#x} for it, but the program has other bytes there ({len(d)} differ)', p.name, p.file))
            else: take(p)
    later = left
    if not new: break
def why_left(name, x):
    ob = LIBOBJ[name]; ys = ob.syms_in(x.num); y = ys[0] if ys else None
    if y is None: return 'without a name'
    if any(j.places.absent.get((q.name, name if q.cls == 3 else '')) for q in ys): return 'left out by the linker, or a stand-in'
    return 'a copy: another file\'s stands in the program' if y.cls == 2 and y.name in N.public else 'nothing in the program points at it'
LEFT = collections.Counter(why_left(name, x) for name, x in later)
for name, x in later:
    if why_left(name, x) == 'nothing in the program points at it' and not all(J.private(y.name) for y in LIBOBJ[name].syms_in(x.num)): NOTES.append(f'{title(LIBOBJ[name], x)} of libs/xbox/{name}: no list says where it stands and nothing in the program points at it')

# ---- the section. The pieces are laid by their addresses, so nothing else would tell that a source names another section than the one where the program has the piece. A build of whole files goes by these names alone
MERGED = {}                                             # what the sources tell the linker to join: `#pragma comment(linker, "/merge:D3D_RD=D3D")`
for ob in [*G['OBJS'].values(), *LIBOBJ.values()]:
    for x in ob.sections:
        if x.name == '.drectve': MERGED.update(re.findall(r'/merge:([^\s=]+)=([^\s"]+)', (x.data or b'').decode('latin1'), re.I))
def home(name):                                         # the program's section in which a section of an object ends
    n = name.split('$')[0]; seen = set()
    while n in MERGED and n not in seen: seen.add(n); n = MERGED[n]
    return '.data' if n == '.bss' else n
HOMES = collections.defaultdict(set)                    # public name -> the sections of all who define it: of equal texts, constants and inline functions the linker keeps the one it meets first
for ob in [*G['OBJS'].values(), *LIBOBJ.values()]:
    for y in ob.symbols:
        if y and y.cls == 2 and y.sec > 0: HOMES[y.name].add(home(ob.sections[y.sec - 1].name))
for p in placed_all():
    if p.origin != 'library' or not isinstance(p.sec, int): continue
    H = {home(p.obj.sections[p.sec - 1].name)}.union(*(HOMES[y.name] for y, _ in p.names() if y.cls == 2 and p.obj.sections[p.sec - 1].sel))
    if X.where(p.addr) in H: continue
    say = f'its source puts it into the section {p.obj.sections[p.sec - 1].name}, which ends in {" or ".join(sorted(H))}, but the program has it in {X.where(p.addr)} ({p.addr:#x})'
    if {constant(y.name) for y, _ in p.names() if y.cls == 2} == {True} and p.obj.sections[p.sec - 1].sel: NOTES.append(f'{p.name} in {p.file}: {say}. So the original had the same one in another file, which the linker met first, and none of ours has it')
    else: WRONG.append((say, p.name, p.file))

# ---------------------------------------------------------------- 3. the link
KERNEL = [n for n, a in sorted(j.p.kernel.items(), key=lambda t: t[1])]; KERNEL_END = X.thunk + 4 * len(KERNEL) + 4      # the table's numbers in the program's order, and its end with the zero behind it
IMPORTS = {}                                            # number -> the name as the objects write it (__imp__NtClose@4)
for ob in [*G['OBJS'].values(), *LIBOBJ.values()]:
    for y in ob.symbols:
        if y and y.name.startswith('__imp_') and y.name[6:].lstrip('_@').split('@')[0] in j.places.kernel: IMPORTS.setdefault(j.places.kernel[y.name[6:].lstrip('_@').split('@')[0]], y.name)
BSS_ALIGN = max([p.align for _, p in OCC['.bss']] + [4]); BSS0 = up(DATA_FILE, BSS_ALIGN)      # as in final.py: the linker begins the memory without values, and the constants behind the kernel's table, on a line of the largest alignment in them
RANGE = {n: (SEC[n][0], SEC[n][0] + SEC[n][1]) for n in ORDER}; RANGE['.rdata'] = (up(KERNEL_END, max([p.align for _, p in OCC['.rdata']] + [4])), RANGE['.rdata'][1]); RANGE['.data'] = (DATA0, BSS0); RANGE['.bss'] = (BSS0, DATA1)
def tool(exe, *a, cwd): r = subprocess.run([str(WIBO), str(next(p for p in BIN.iterdir() if p.name.lower() == exe)), *a], cwd=cwd, capture_output=True, text=True, errors='replace'); return (r.stdout + r.stderr).strip()
def import_library(D):
    """xboxkrnl.lib, made by Microsoft's LIB out of the numbers and names of libs/xbox/kernel.tsv. DATA: only the entries of the table; the seven jumps to them stand in imports.asm and rtlunwind.asm"""
    (D / 'xboxkrnl.def').write_text('LIBRARY xboxkrnl.exe\nEXPORTS\n' + ''.join(f'  {n[7:] if n[6] == "_" else n[6:]} @{i} NONAME DATA\n' for i, n in sorted(IMPORTS.items())))
    said = tool('lib.exe', '/NOLOGO', '/MACHINE:X86', '/DEF:xboxkrnl.def', '/OUT:xboxkrnl.lib', cwd=D)
    if not (D / 'xboxkrnl.lib').exists(): stop('LIB made no import library: ' + said[:500])
def rows(part):
    """One part of the program as a row in address order: ('ours', piece) or ('hole', start, end, alignment); between two of them there may be room up to the line that the second asks for: the linker fills it.
    -> [(name of the group, row)]. One of Microsoft's sections is made of groups that /MERGE joins, as the original's evidently were: code (N), tables and variables (N_D), memory without a value (N_U). In XPP
    some tables stand in front of the code: .XPP, because the linker joins them in the order of their names. A group begins on a line of the largest alignment in it. (The sources name their groups themselves,
    libs/xbox/<LIBRARY>/segments.h. Here the names are the tool's, because it has to work out from the program where a group begins.)"""
    lo, hi = RANGE[part]; P = [p for _, p in OCC[part]]
    if part in MS:
        k = next((i for i, p in enumerate(P) if p.code), 0); front = P[:k]; k = next((i for i, p in enumerate(P) if i >= k and not p.code), len(P)); code = P[len(front):k]; m = len(P)
        while m > k and P[m - 1].data is None: m -= 1
        G = [('.' + part, front), (part, code), (part + '_D', P[k:m]), (part + '_U', P[m:])]
    else: G = [(part, P)]
    G = [g for g in G if g[1]] or [(part, [])]; out = []; at = lo
    for k, (g, L) in enumerate(G):
        line = lambda: max(p.align for p in L); row = []
        while k and L and up(at, line()) > L[0].addr:      # the group cannot begin here: its first piece belongs to the one before (the program does not show the border)
            p = L.pop(0)
            if p.addr > at and up(at, p.align) != p.addr: out[-1][1].append(('hole', at, p.addr, 1))
            out[-1][1].append(('ours', p)); at = p.end()
        if k and L and up(at, line()) != L[0].addr: row.append(('hole', up(at, line()), L[0].addr, line())); at = L[0].addr
        for p in L:
            if p.addr > at and up(at, p.align) != p.addr and (row or not k): row += holes(at, p.addr) if p.code else [('hole', at, p.addr, 1)]
            row.append(('ours', p)); at = p.end()
        if L or not k: out.append((g, row))
    if at < hi: out[-1][1].append(('round' if hi - at < 4 and part != '.bss' else 'hole', at, hi, 1))      # round: the kit gives each section a size that 4 divides, with zeros
    return out
def holes(a, e):
    """room among code that no piece fills: a hole for each function that stands there, so that the linker can fill what lies between them as everywhere else"""
    out = []; at = a
    for f in [x for x in j.starts if a <= x < e]:
        al = 1 if up(at, 16) != f else 16
        if f > at and al == 1: out.append(('hole', at, f, 1))
        n = min(j.size[f], e - f); out.append(('hole', f, f + n, al)); at = f + n
    if at < e and up(at, 16) != e: out.append(('hole', at, e, 1))
    return out
def link(tag):
    D = WORK / tag; shutil.rmtree(D, ignore_errors=True); D.mkdir(); import_library(D); N = Names(); objs = []; where = []
    def new(name): objs.append(dict(name=name, sections=[], symbols={}, need={})); return objs[-1]
    links = {}; ROWS = {}; merge = []
    for p in placed_all():
        for i in range(len(p.relocs)): links[(id(p), i)] = N.lead(p, i)
        if id(p) in MISLED:                             # --misdirect
            i = next(i for i in range(len(p.relocs)) if links[(id(p), i)][1] == 'own'); a, n = next((q.addr + d, y.name) for q in placed_all() if q.code and q is not p for y, d in q.names() if y.cls == 2 and q.addr + d != links[(id(p), i)][0])
            links[(id(p), i)] = (a, 'own', n); print(f'--misdirect: link {i} of {A.misdirect} leads to {n} on purpose')
    def lay(part, flags, one):
        """the rows of one part, as sections of objects; one: all in one object, else a new object for each file's run of pieces"""
        cur = new(one) if one else None; last = None; ROWS[part] = []
        for section, row in rows(part):
          empty = section[-2:] == '_U' or part == '.bss'; ROWS[part] += row; fl = flags or (0x60000020 if section == part else 0xC0000080 if empty else 0xC0000040)
          if section != part: merge.append(f'/MERGE:{section}={part}')
          for s in row:
            p = s[1] if s[0] == 'ours' else None
            if cur is None or p and not one and p.file != last: cur = new(f't{len(objs):04d}.obj')
            last = p.file if p else last; a, e = (p.addr, p.end()) if p else s[1:3]; num = len(cur['sections']) + 1
            if empty: sec = dict(name=section, data=None, size=e - a, flags=fl, align=p.align if p else s[3])
            elif p and p.data is None: sec = dict(name=section, data=bytes(p.size), flags=fl, align=p.align)
            elif not p: sec = dict(name=section, data=bytes([0 if s[0] == 'round' else HOLE]) * (e - a), flags=fl, align=s[3])
            else:
                d = bytearray(p.data); rel = []
                for i, (off, k, t) in enumerate(p.relocs):
                    to, kind, n = links[(id(p), i)]
                    if kind == 'number': struct.pack_into('<I', d, off, (u(d, 'I', off)[0] + to) & 0xffffffff)      # a number by the lists, no address
                    else: rel.append((off, n, t)); cur['need'][n] = kind
                sec = dict(name=section, data=bytes(d), flags=fl, align=p.align, relocs=rel)
            cur['sections'].append(sec); where.append((a, e, len(objs) - 1, num))
    lay('.text', 0x60000020, None); [lay(n, 0, None) for n in MS]
    lay('.rdata', 0x40000040, 'rdata.obj'); lay('.data', 0xC0000040, 'data.obj'); lay('.bss', 0xC0000080, 'bss.obj'); lay('DOLBY', 0x60000040, 'dolby.obj')
    where.sort(); starts = [w[0] for w in where]; home = {}
    for p in placed_all(): i = bisect.bisect_left(starts, p.addr); home[id(p)] = next(w for w in where[i:] if w[1] == p.end())
    def define(n, w, value): objs[w[2]]['symbols'][n] = (w[3], value)
    double = collections.defaultdict(set)
    for p, q in [(p, p) for p in placed_all()] + TWINS:      # each piece's own names, at its own section; those of its twins too
        if id(q) not in home: continue
        for y, at in p.names():
            n = link_name(p, y)
            if y.cls == 2 and p.addr + at != next(iter(N.public[y.name])): n = f'{y.name}?{p.file}'; double[y.name].add(p.addr + at)
            w = home[id(q)]
            if y.cls == 2 and p is not q and any(n in ob['symbols'] for ob in objs): continue
            define(n, w, at)
    given = {n: (a, kind) for a, kind, n in links.values() if kind in ('list', 'read')}
    for n, (a, kind) in given.items():                  # a name in a hole: a list, or the program itself, says where
        w = where[max(bisect.bisect_right(starts, a) - 1, 0)]; define(n, w, a - w[0])
    order = new('order.obj'); order['need'] = dict.fromkeys((IMPORTS[n] for n in KERNEL if n in IMPORTS), 'kernel')      # asks for the kernel's functions in the order of the program's table
    order['sections'].append(dict(name='.drectve', data=b' ', flags=0x100a00, align=1)); objs.insert(0, objs.pop())
    for ob in objs: (D / ob['name']).write_bytes(obj_bytes(ob['sections'], [(n, s, v, 2) for n, (s, v) in ob['symbols'].items()] + [(n, 0, 0, 2) for n in ob['need'] if n not in ob['symbols']]))
    (D / 'link.rsp').write_text('\n'.join(['/NOLOGO', '/SUBSYSTEM:XBOX', '/FIXED:NO', '/NODEFAULTLIB', '/INCREMENTAL:NO', '/OPT:NOREF', '/OPT:NOICF', '/ENTRY:mainCRTStartup', '/MAP:out.map', '/OUT:out.exe', *merge] + [ob['name'] for ob in objs] + ['xboxkrnl.lib']) + '\n')
    said = tool('link.exe', '@link.rsp', cwd=D); (D / 'said.txt').write_text(said)
    if not (D / 'out.exe').exists(): stop(f'the linker made no program ({(D / "said.txt").relative_to(R)}): ' + said[:3000])
    b = (D / 'out.exe').read_bytes(); pe = u(b, 'I', 60)[0]; so = pe + 24 + u(b, 'H', pe + 20)[0]; base = u(b, 'I', pe + 52)[0]; S = collections.OrderedDict()
    for i in range(u(b, 'H', pe + 6)[0]): nm, vs, va, rs, ro = u(b, '8s4I', so + 40 * i); S[nm.rstrip(b'\0').decode()] = (va, vs, rs, ro)
    if [s for s in S if s in ORDER] != ORDER: stop(f'the linker laid the sections in another order: {" ".join(S)}')
    K = TEXT0 - S['.text'][0]; off = [f'{n} stands at {S[n][0] + K:#x} with {S[n][1]:#x} bytes, the program has it at {SEC[n][0]:#x} with {SEC[n][1]:#x}' for n in ORDER if (S[n][0] + K, S[n][1]) != SEC[n][:2]]
    if off: stop('the layout is not the program\'s: ' + '; '.join(off))
    img = {n: bytearray(b[S[n][3]:S[n][3] + min(S[n][2], S[n][1])] + bytes(max(0, S[n][1] - S[n][2]))) for n in ORDER}
    delta = (K - base) & 0xffffffff; moved = 0; rva, rsz = u(b, 'II', pe + 24 + 96 + 8 * 5); r0 = S['.reloc'][3] + rva - S['.reloc'][0]; o = r0      # from the linker's addresses to the Xbox's, by the linker's own list of the places that hold one
    while o < r0 + rsz:
        page, size = u(b, 'II', o)
        if not size: break
        for e in u(b, f'{(size - 8) // 2}H', o + 8):
            if e >> 12 == 3:
                a = page + (e & 0xfff); n = next((q for q in ORDER if S[q][0] <= a < S[q][0] + S[q][1]), None)
                if n: struct.pack_into('<I', img[n], a - S[n][0], (u(img[n], 'I', a - S[n][0])[0] + delta) & 0xffffffff); moved += 1
            elif e >> 12: stop(f'the relocation table has an entry of kind {e >> 12}')
        o += size
    return dict(img=img, rows=ROWS, links=links, said=said, objs=len(objs), names=sum(len(ob['symbols']) for ob in objs), moved=moved, entry=K + u(b, 'I', pe + 40)[0], N=N, double=double)
def image(F, a, n): nm = X.where(a); return bytes(F['img'][nm][a - SEC[nm][0]:a - SEC[nm][0] + n])
for what in (A.spoil, A.misdirect):
    q = next((p for p in placed_all() if what and p.data is not None and any(what in (y.name, plain(y.name)) for y, _ in p.names())), None)
    if what and not q: stop(f'no piece in the program is called {what}')
    if what and what == A.spoil: i = next(i for i in range(q.size) if not any(o <= i < o + 4 for o, _, _ in q.relocs)); d = bytearray(q.data); d[i] ^= 1; q.data = bytes(d); print(f'--spoil: byte +{i:#x} of {what} changed on purpose')
MISLED = {id(q)} if A.misdirect else set()
for old in WORK.glob('link*'): shutil.rmtree(old)
GONE = []; tries = 0
while True:
    tries += 1; F = link(f'link{tries}'); bad = []
    for p in placed_all():
        if p.data is None: continue
        m, g = image(F, p.addr, p.size), mem(p.addr, p.size); d = [i for i in range(p.size) if m[i] != g[i] and i not in p.blank]
        if d: bad.append(p); WRONG.append((f'it came out different in the link: {len(d)} bytes, first at {p.addr + d[0]:#x}' + next((f', a link to {n.split("?at?")[0].split("?libs/")[0].split("?src/")[0]}' for i, (off, _, _) in enumerate(p.relocs) if off <= d[0] < off + 4 for _, _, n in [F['links'][(id(p), i)]]), ''), p.name, p.file))
    if not bad or tries >= 6: break
    B = set(map(id, bad)); GONE += bad
    for part in OCC: OCC[part] = [(a, p) for a, p in OCC[part] if id(p) not in B]
    TWINS = [(p, q) for p, q in TWINS if id(q) not in B]
placed = placed_all(); N = F['N']; LINKS = F['links']
# a twin is compared too: its bytes were, and each of its links must lead where the program's does
for p, q in TWINS:
    for i, (off, k, t) in enumerate(p.relocs):
        if t not in (DIR32, REL32): continue
        a, kind, n = N.lead(p, i); there = u(mem(p.addr + off, 4), 'I', 0)[0]; add = u(p.data, 'i', off)[0]; shown = ((p.addr + off + 4 + there if t == REL32 else there) - add) & 0xffffffff
        if a != shown: WRONG.append((f'it has the same bytes as {q.name[:60]} at {q.addr:#x}, but its link to {n.split("?at?")[0]} leads to {a:#x} and the program\'s to {shown:#x}', p.name, p.file)); break
# a name that nothing defines and no list has, and a table or number of ours that is not in the program although a piece of ours points at it
for p in placed:
    for i, (off, k, t) in enumerate(p.relocs):
        a, kind, n = LINKS[(id(p), i)]; y = p.obj.symbols[k]
        if kind != 'read': continue
        if y.sec <= 0: WRONG.append((f'{p.name[:80]} uses it, but nothing of ours defines it and no list has it', y.name, p.file)); continue
        x = p.obj.sections[y.sec - 1]
        if x.flags & 0x20: continue
        g = mem(a - y.value, x.size); open_ = {i for o_, _, _ in x.relocs for i in range(o_, o_ + 4)}; d = x.data or bytes(x.size)
        if len(g) < x.size or any(d[i] != g[i] for i in range(x.size) if i not in open_): WRONG.append((f'{p.name[:80]} points at {a:#x} for it, but the program has another value there', title(p.obj, x), p.file))
# what matched.txt has must be in the program, and from us
ours = sorted((p.addr, p.end()) for p in placed); joined = []
for a, e in ours:
    if joined and a <= joined[-1][1]: joined[-1][1] = max(e, joined[-1][1])
    else: joined.append([a, e])
def covered(a, n): i = bisect.bisect_right([q[0] for q in joined], a) - 1; return i >= 0 and a + n <= joined[i][1]
said_ = {(n, f) for _, n, f in WRONG}; given_up = {int(l.split()[1], 16) for l in (LIBTREE / 'matched.txt').read_text().splitlines() if l.startswith('given-up')} if (LIBTREE / 'matched.txt').exists() else set()
if not ACCEPTED: WRONG.append(('it is not there or empty, so nobody can say what is gone', 'the list of what matched', str((LIBTREE / 'matched.txt').relative_to(R))))
for (a, kind), (lib, n, size) in sorted(ACCEPTED.items()):
    if X.where(a) and not covered(a, size) and a not in given_up and not any(m.split()[0] == n for m, _ in said_): WRONG.append((f'it stands in matched.txt ({size} bytes at {a:#x}), and no source of ours gives it (any more)', n, f'libs/xbox/{lib}'))
for f in j.starts:                                      # a library function that no source of ours gives is named too
    if not covered(f, j.size[f]) and not any(q[0] == f for q in OPEN) and (f, 'function') not in ACCEPTED:
        OPEN.append((f, j.size[f], next((n for n, _, k, _ in j.places.rows.get(f, []) if k in ('function', 'merged')), '?'), f'libs/xbox/{j.library[f]}', 'no source gives it'))
# a variable or table that the judge calls DIFFERENT: if it stands in no piece that came out equal, nothing else would tell
for v in j.data:
    if v.word != 'DIFFERENT' or v.address in given_up or any(m.split()[0] == v.name for m, _ in said_): continue
    if covered(v.address, v.size): NOTES.append(f'{v.name} in libs/xbox/{v.file}: the judge says DIFFERENT ({v.text[:100]}), but its piece stands in the program and came out equal in the link')
    else: WRONG.append((f'the judge says DIFFERENT: {v.text[:160]}', v.name, 'libs/xbox/' + v.file))

# whatever else the judge has against the tree: it asks things that the bytes of the file do not show. Ask it for all of them, so that this tool never says yes where the judge says no
for text, who in j.faults: WRONG.append((f'the judge says FAULT: {text}', 'a source or a list', ' and '.join(f'libs/xbox/{l}' for l in sorted(who)) or 'libs/xbox'))
for a, kind in j.against_accepted(J.LIBRARIES)[1]:
    lib, n, size = ACCEPTED[(a, kind)]
    if not any(m.split()[0] == n for _, m, _ in WRONG): WRONG.append((f'the judge says LOST: it stands in matched.txt with {size} bytes at {a:#x} and does not match so any more', n, f'libs/xbox/{lib}'))
# a name that only a list knows, although a piece of ours stands at the place: no source defines it, and a plain link would stop at it
for p in placed:
    for i in range(len(p.relocs)):
        a, kind, n = LINKS[(id(p), i)]
        if kind == 'list' and covered(a, 1): WRONG.append((f'{p.name[:80]} uses it, and nothing defines it. A list has it at {a:#x}, where a piece of ours stands that does not have this name', p.obj.symbols[p.relocs[i][1]].name, p.file))

# ---------------------------------------------------------------- 4. the rest, from the owner's file, and the file
img = F['img']; FROM = []; filler = collections.Counter(); zeros = collections.Counter()      # FROM: (part, start, end, kind): every stretch that is taken from the owner's file
def fill(part, a, e, kind):
    nm = X.where(a); q = a - SEC[nm][0]
    if any(c != HOLE for c in img[nm][q:q + e - a]) and kind != 'filling' and in_file(a, e): stop(f'{a:#x}: this ought to be a hole and is none')      # nothing of ours may be written over
    img[nm][q:q + e - a] = mem(a, e - a); n = in_file(a, e)
    if n and part != '.bss': FROM.append((part, a, a + n, kind))
for part, row in F['rows'].items():
    at = RANGE[part][0]
    for s in row:
        a, e = (s[1].addr, s[1].end()) if s[0] == 'ours' else s[1:3]
        if a > at and part != '.bss':                   # filled by the linker up to the next piece's line: compared like everything else
            d = [i for i in range(a - at) if image(F, at, a - at)[i] != mem(at, a - at)[i]]; k = in_file(at, a); filler[part] += k - (k if d else 0)
            if d: fill(part, at, a, 'filling')
        if s[0] == 'hole': fill(part, a, e, 'hole')
        elif s[0] == 'ours' and s[1].blank:
            L = sorted(s[1].blank); i = 0
            while i < len(L):
                k = i
                while k + 1 < len(L) and L[k + 1] == L[k] + 1: k += 1
                fill(part, a + L[i], a + L[k] + 1, 'picture'); i = k + 1
        at = e
kernel_ok = image(F, X.thunk, KERNEL_END - X.thunk) == mem(X.thunk, KERNEL_END - X.thunk)
if not kernel_ok: WRONG.append(('the linker made another table than the program has', 'the table of kernel functions', 'libs/xbox/kernel.tsv')); img['.rdata'][:KERNEL_END - X.thunk] = mem(X.thunk, KERNEL_END - X.thunk); FROM.append(('.rdata', X.thunk, KERNEL_END, 'hole'))
sections = [dict(name=n, size=SEC[n][1], data=bytes(img[n]), flags=SEC[n][4]) for n in ORDER]
# .XTLID: the kit writes it behind the link: number, library number and address of each library function that the kit lists. Numbers and names: xtlid.tsv; the addresses are the link's
def xtlid():
    q = [l.split('\t') for l in (R / A.xtlid).read_text().splitlines() if l and l[0] != '#']; out = struct.pack('<II', 0, int(q[0][1])); lack = []
    for lib, number, n in q[1:]:
        if n == '?': a = u(ORIG, 'I', SEC['.XTLID'][2] + len(out) + 4)[0]; FROM.append(('.XTLID', SEC['.XTLID'][0] + len(out) + 4, SEC['.XTLID'][0] + len(out) + 8, 'hole'))
        else: a = next(iter(N.public.get(n, ())), None) or next((r[0] for r in [j.places.find(n)] if r), None)
        if a is None: return b'', [n]
        lack += [n] * (n not in N.public)
        out += struct.pack('<II', int(lib) << 16 | int(number), a)
    return out, lack
va, vs, ra, rs, fl = SEC['.XTLID']
if A.write_xtlid:
    at_ = collections.defaultdict(list); [at_[a].append(n) for n, P in N.public.items() for a in P]; [at_[a].append(n) for a, rows_ in j.places.rows.items() if a not in at_ for n, scope, k, _ in rows_ if not scope]; listed = lambda a, n: (n in {m for m, _, k, _ in j.places.rows.get(a, []) if k in ('function', 'data')}, n); L = [u(ORIG, 'HHI', o) for o in range(ra + 8, ra + rs, 8)]
    (R / A.xtlid).write_text('# The section .XTLID of the Xbox program: which functions and tables of Microsoft\'s libraries it holds. The kit writes it behind the link: for each one that the kit has on its list, a number and\n'
        '# the address in this program. The numbers were read from the program, as those of libs/xbox/kernel.tsv; tools/xbox/link/complete.py puts the addresses beside them, by the names, from its own link,\n'
        '# and writes this list anew with --write-xtlid.\n'
        '# library (1 and 2 XAPILIB, 8 D3D8, 9 D3DX8, 11 DSOUND, 13 XGRAPHC, 14 XMV: by what the functions are)\tnumber\tname as in the object file (?: no source defines it yet; its address is taken from the owner\'s file)\n'
        + f'version\t{u(ORIG, "I", ra + 4)[0]}\n' + ''.join(f'{lib}\t{number}\t{max(at_[a], key=lambda n: listed(a, n)) if at_[a] else "?"}\n' for number, lib, a in L))
XT, xt_lack = xtlid(); xt_ok = XT == ORIG[ra:ra + rs]
if not xt_ok: WRONG.append((f'the table made by it is not the program\'s' + (f': nobody defines {xt_lack[0]}' if not XT else ''), 'the list of library functions', A.xtlid)); FROM.append(('.XTLID', va, va + rs, 'hole'))
va, vs, ra, rs, fl = SEC['$$XTIMAGE']; sections.append(dict(name='$$XTIMAGE', size=vs, data=ORIG[ra:ra + rs], flags=fl)); FROM.append(('$$XTIMAGE', va, va + rs, 'picture'))
va, vs, ra, rs, fl = SEC['.XTLID']; sections.append(dict(name='.XTLID', size=vs, data=XT if xt_ok else ORIG[ra:ra + rs], flags=fl))
TLS = next(iter(N.public.get('__tls_used', ())), None); entry_ok = F['entry'] == X.entry
if not entry_ok: WRONG.append((f'the link puts the start of the program at {F["entry"]:#x}, the program has it at {X.entry:#x}', '_mainCRTStartup', '-'))
if TLS not in (None, X.tls): WRONG.append((f'it stands at {TLS:#x}, the header names {X.tls:#x}', '__tls_used', '-'))
out, marks, _ = xbewrite.write(sections, xbewrite.carried(ORIG), F['entry'] if entry_ok else X.entry, SEC['.rdata'][0], X.tls, u(ORIG, 'I', 0x180)[0])
same = out == ORIG; RESULT.mkdir(parents=True, exist_ok=True); (RESULT / 'complete.xbe').write_bytes(out); WRONG = list(dict.fromkeys(WRONG)); OPEN = sorted(set(OPEN))

# ---------------------------------------------------------------- 5. the count
HEADER = u(ORIG, 'I', 0x108)[0]; hk = [(a, b) for a, b, k in marks if k == 'carried' and a < HEADER]; from_link = [(0x128, 0x12c)] * entry_ok + [(0x12c, 0x130)] * (TLS == X.tls); hk = [q for q in hk if q not in from_link]
rule = sum(b - a for a, b, k in marks if k == 'rule' and a < HEADER) + 4 * len(from_link); hfile = sum(b - a for a, b in hk)
def tell(a, e, part, kind):
    """what a stretch of the owner's file is, as far as known -> [(start, end, what)]"""
    if kind == 'picture':
        n = next((l.split('\t')[2].split(':')[0] for l in (R / 'tools/xbox/pictures.tsv').read_text().splitlines() if l.startswith('0x') and int(l.split('\t')[0], 16) <= a < int(l.split('\t')[0], 16) + int(l.split('\t')[1], 0)), 'the title picture')
        return [(a, e, f'picture, game data: {n}')]
    why = next((t for x, z, t in KNOWN if x <= a and e <= z), '') if part in ('.rdata', '.data') and e - a < 32 else ''
    cuts = {a, e} | {x for x in j.starts if a < x < e} | {x + j.size[x] for x in j.starts if a < x + j.size[x] < e} | {x for x, r in j.places.rows.items() if a < x < e and any(k in ('function', 'data') for _, _, k, _ in r)} | {x for x in (DEBUGDIR, DEBUGDIR + 28, DEBUG, DEBUG + DEBUGLEN) if a < x < e}
    L = sorted(cuts); out_ = []
    for x, z in zip(L, L[1:]):
        d = raw(x, z - x); names_ = [n for n, _, k, _ in j.places.rows.get(x, []) if k in ('function', 'data', 'merged')]; f = next((f for f in j.starts[max(bisect.bisect_right(j.starts, x) - 1, 0):][:1] if f <= x < f + j.size[f]), None); o_ = next((q for q in OPEN if q[0] == f), None)
        if DEBUGDIR <= x < DEBUGDIR + 28: t = 'the debug directory that Konami\'s linker wrote: time, kind, size and place of the record at the end of .rdata'
        elif why: t = why
        elif DEBUG <= x < DEBUG + DEBUGLEN: t = 'the record of Konami\'s file with debug names (.pdb), written by the linker: its number and its path'
        elif kind == 'filling': t = f'filling between two pieces: the linker writes something else there than the program has ({d[:8].hex()})'
        elif f is not None: t = f'function {names_[0] if names_ else (o_ or (0, 0, "?"))[2]} of {j.library[f]}' + (f', does not match yet ({o_[4].split(";")[0]})' if o_ and o_[4] != 'no source gives it' else ', ours is wrong (BUT)' if (f, 'function') in ACCEPTED else ', no source gives it')
        elif not d.strip(b'\xcc'): t = 'filling behind a function (CC)'
        elif not d.strip(b'\0'): t = 'zeros' + (f': {", ".join(names_[:2])}' if names_ else ', room that no piece of ours explains')
        else: text = d.rstrip(b'\0'); s_ = text.decode('latin1') if len(text) > 3 and all(32 <= c < 127 or c in (9, 10, 13, 0) for c in text) else ''; t = (f'{", ".join(names_[:2])}' if names_ else 'data without a name') + (f', text {s_[:40]!r}' if s_ else f' ({d[:8].hex()}{"..." if len(d) > 8 else ""})')
        if out_ and out_[-1][2] == t: out_[-1] = (out_[-1][0], z, t)
        else: out_.append((x, z, t))
    return out_
DEBUG = u(ORIG, 'I', 0x180)[0]; DEBUGDIR = next((a for a in range(up(KERNEL_END, 16), up(KERNEL_END, 16) + 64, 4) if u(mem(a, 28), '4I', 0)[::2] == (0, 0) and u(mem(a, 28), 'I', 12)[0] == 2), 0); DEBUGLEN = u(mem(DEBUGDIR, 28), 'I', 16)[0] if DEBUGDIR else 72
KNOWN = [(int(q[1], 16), int(q[2], 16), q[4]) for q in (l.split('\t') for l in (R / 'tools/xbox/gaps.tsv').read_text().splitlines()) if len(q) > 4 and q[0] in ('.rdata', '.data') and int(q[3]) < 32]      # what the game's list says of small gaps
FIELDS = {4: 'the signature', 0x104: 'where the program is loaded', 0x114: 'time of the build', 0x124: 'flags', 0x128: 'the start address', 0x12c: 'the thread table\'s address', 0x130: 'size of the stack', 0x134: 'heap, reserved', 0x138: 'heap, at first', 0x13c: 'the linker\'s lost file: its place', 0x140: 'the linker\'s lost file: its size',
          0x144: 'the linker\'s lost file: its checksum', 0x148: 'the linker\'s lost file: its time', 0x180: 'address of the debug record', 0x184: 'the certificate: title, region, keys, dates'}
def field(a):
    if a in FIELDS: return FIELDS[a]
    q = u(ORIG, 'I', 0x120)[0] - X.base; n = len(X.sec)
    if q <= a < q + 0x38 * n: return f'flags of the section {X.sec[(a - q) // 0x38][0]}'
    return 'names and versions of the libraries' if a == u(ORIG, 'I', 0x164)[0] - X.base else 'the file\'s name' if a == u(ORIG, 'I', 0x154)[0] - X.base else 'the file\'s path' if a == u(ORIG, 'I', 0x14c)[0] - X.base else 'the logo picture' if a == u(ORIG, 'I', 0x170)[0] - X.base else 'a field of the header'
table = [(a, X.base + a, b - a, 'headers', field(a)) for a, b in hk] + [(SEC[X.where(a)][2] + x - SEC[X.where(a)][0], x, z - x, part, t) for part, a, e, kind in FROM for x, z, t in tell(a, e, part, kind)]
(RESULT / 'complete-from-file.tsv').write_text('# Every stretch of work/xbox/link/complete.xbe that comes from the owner\'s file. Written by tools/xbox/link/complete.py\nin_the_file\taddress\tbytes\tpart\twhat\n' + ''.join(f'{o:#x}\t{a:#010x}\t{n}\t{part}\t{t}\n' for o, a, n, part, t in sorted(table)))
KINDS = 'own kernel list number read'.split()
def kinds(P): return collections.Counter(LINKS[(id(p), i)][1] for p in P for i in range(len(p.relocs)))
def row_of(p): k = kinds([p]); return [p.part, f'{p.addr:#010x}', p.size, p.origin, p.file, p.name.replace('\t', ' '), *[k[x] for x in KINDS], p.how, p.note]
(RESULT / 'complete-pieces.tsv').write_text('\t'.join(['part', 'address', 'bytes', 'from', 'file', 'name'] + ['links_' + k for k in KINDS] + ['place', 'note']) + '\n' + ''.join('\t'.join(map(str, row_of(p))) + '\n' for p in sorted(placed, key=lambda p: p.addr)))

# ---------------------------------------------------------------- 6. the names: the whole objects, as the compiler wrote them. Which section a thing belongs into, and which are joined, the sources say themselves
def whole_names():
    D = WORK / 'whole'; shutil.rmtree(D, ignore_errors=True); D.mkdir(); import_library(D); files = {}
    first = {}; shared = {id(q) for _, q in TWINS}; [first.setdefault(p.file, p.addr) for p in sorted(placed, key=lambda p: (not p.code, id(p) in shared, p.addr))]      # shared: an inline function that several files have says nothing about where a file stands
    for f, o in sorted([('xbox/' + r, ob) for r, ob in G['OBJS'].items()] + [('libs/xbox/' + r, ob) for r, ob in LIBOBJ.items()], key=lambda t: first.get(t[0].removeprefix('xbox/') if t[0][:5] == 'xbox/' else t[0], 1 << 32)):
        n = f'w{len(files):04d}.obj'; files[n] = f; (D / n).write_bytes(o.b)
    for forced in ([], ['/FORCE']):                     # a second time, by force, only if the linker refuses: then it still says all it has to say, and lays what it can
        (D / 'link.rsp').write_text('\n'.join(['/NOLOGO', '/SUBSYSTEM:XBOX', '/FIXED:NO', '/NODEFAULTLIB', '/INCREMENTAL:NO', '/OPT:REF', '/OPT:ICF', '/ENTRY:mainCRTStartup', *forced, '/MAP:out.map', '/OUT:out.exe', *files, 'xboxkrnl.lib']) + '\n'); said = tool('link.exe', '@link.rsp', cwd=D)
        if (D / 'out.exe').exists() and (D / 'out.map').exists() and 'error LNK' not in said: break
    said = re.sub(r'w\d{4}\.obj', lambda m: files.get(m[0], m[0]), said); (D / 'said.txt').write_text(said); none = collections.defaultdict(set); twice = collections.defaultdict(set); other = []
    for l in said.splitlines():
        a = re.match(r'(\S+) : error LNK20(?:01|19): unresolved external symbol (?:"[^"]*" \()?([^\s)]+)', l); b = re.match(r'(\S+?)(?:\(\S+\))? : (?:warning LNK4006|error LNK2005): (?:"[^"]*" \()?([^\s)]+)\)? already defined in ([^\s;(]+)', l)
        if a: none[a[2]].add(a[1])
        elif b: twice[b[2]] |= {b[1], b[3]}
        elif re.search(r'LNK\d+', l) and 'LNK4088' not in l: other.append(l)
    return none, twice, other, files, (D / 'out.map').exists(), bool(forced)
def by_itself(files):
    """How near does the linker come with whole objects, which nobody cut and nobody put in order but by files? Compares where it lays each function with the program -> {section: [functions, at the program's place in the section, neighbours, of these at the program's
    distance]}; the breaks; library functions that it drops because nothing it keeps leads to them; library functions it keeps although the program does not have them"""
    text = (WORK / 'whole/out.map').read_text(errors='replace'); head = {}; where = {}; count = {}; breaks = []
    for number, n in re.findall(r'^ (\w{4}):\w{8} \w+H (\S+)', text, re.M): head.setdefault(number, {'.XPP$ClassA': 'XPP'}.get(n, n))
    M = [(head[a], int(b, 16), n, i, files.get(f, f)) for a, b, n, i, f in re.findall(r'^ (\w{4}):(\w{8})\s+(\S+)\s+\w{8} f ([i ]) +(\S+)', text, re.M) if a in head]; at_ = collections.defaultdict(set)
    for part, off, n, i, f in M: at_[(part, off)].add((f, n)); where[(f, n)] = (part, off)
    here = {}; twins = {id(q) for _, q in TWINS}; every = set()
    for p, q in [(p, p) for p in placed] + TWINS:
        for y, d in p.names() if p.code else []:
            if y.type == 0x20: f = ('xbox/' if p.file[:4] == 'src/' else '') + p.file; every.add((f, y.name)); p is q and id(p) not in twins and here.__setitem__((f, y.name), p.addr + d)
    for part in ['.text', *MS]:
        L = sorted((a, k) for k, a in here.items() if X.where(a) == part and where.get(k, ('',))[0] == part and len(at_[where[k]]) == 1); c = count[part] = [len(L), 0, 0, 0]
        for (a, k), (b, m) in zip(L, L[1:] + [(0, None)]):
            c[1] += where[k][1] == a - SEC[part][0]
            if m: c[2] += 1; ok = where[m][1] - where[k][1] == b - a; c[3] += ok; ok or breaks.append((part, f'{a:#010x}', k[1], k[0], m[1], m[0], where[m][1] - where[k][1] - (b - a)))
    return count, breaks, sorted((here[k], k) for k in here if k not in where and k[0][:5] == 'libs/'), sorted({(n, f) for part, off, n, _, f in M if f[:5] == 'libs/' and not at_[(part, off)] & every})
if not A.no_names:
    none, twice, other, nfiles, made, forced = whole_names(); lines = []
    if not made: stop('the linker made nothing of the whole objects: ' + ' / '.join(other)[:1500])
    known = collections.defaultdict(set)                # name -> addresses the pieces' link gave it
    for p in placed:
        for i in range(len(p.relocs)): a, kind, n = LINKS[(id(p), i)]; known[p.obj.symbols[p.relocs[i][1]].name].add(a)
    def at(n): r = j.places.find(n); return r[0] if r else min(known[n]) if len(known.get(n, ())) == 1 else None
    def others(n, a):                                   # other names for the same place, in our sources or in the lists
        return sorted({y.name for p in placed if p.addr <= a < p.end() for y, d in p.names() if p.addr + d == a and y.cls == 2 and y.name != n} | {m for m, scope, k, _ in j.places.rows.get(a, []) if m != n and not scope}) if a else []
    for n, F_ in sorted(none.items()):
        r = j.places.find(n); a = at(n); o_ = others(n, a)
        t = f'a number and no place ({r[0]:#x}, places.tsv)' if r and r[1] == 'number' else f'the same place has another name in the sources: {", ".join(o_[:2])}' if o_ else 'the source of it is not written' if r else 'no list has it'
        lines.append(('nobody defines it', n, f'{a:#010x}' if a and not (r and r[1] == 'number') else '-', len(F_), ' '.join(sorted(F_)[:6]) + (' ...' if len(F_) > 6 else ''), t))
    for n, F_ in sorted(twice.items()): a = at(n); lines.append(('defined more than once', n, f'{a:#010x}' if a else '-', len(F_), ' '.join(sorted(F_)[:6]) + (' ...' if len(F_) > 6 else ''), 'the program has it once; the linker takes the first' if a else ''))
    for n, L in sorted(F['double'].items()): lines.append(('the program has it at two places', n, ' '.join(f'{a:#010x}' for a in sorted({*L, next(iter(N.public[n]))})), len({p.file for p in placed for y, _ in p.names() if y.name == n and y.cls == 2}), ' '.join(sorted({p.file for p in placed for y, _ in p.names() if y.name == n and y.cls == 2})), 'the linker keeps one of two equal constants, so in the original one of them has a name of its own'))
    (RESULT / 'complete-names.tsv').write_text('# What Microsoft\'s linker says to the whole objects, all files of the game and of the libraries at once. Written by tools/xbox/link/complete.py\n# files: how many use the name, or define it\nwhat\tname\taddress\tfiles\twhere\tremark\n' + ''.join('\t'.join(map(str, q)) + '\n' for q in lines))

    for n, F_ in sorted(none.items()): WRONG.append((f'nothing defines it, and a plain link stops there: {" ".join(sorted(F_)[:4])}' + (' ...' if len(F_) > 4 else ''), n, 'the link of whole objects'))
    for n, F_ in sorted(twice.items()): WRONG.append((f'it is defined more than once, and a plain link stops there: {" ".join(sorted(F_)[:4])}' + (' ...' if len(F_) > 4 else ''), n, 'the link of whole objects'))
    if forced and not none and not twice: WRONG.append(('the linker makes no program of them by itself: ' + ' / '.join(other)[:300], 'the whole objects', str((WORK / 'whole/said.txt').relative_to(R))))
    count, breaks, unused, more = by_itself(nfiles)
    (RESULT / 'complete-order.tsv').write_text('# Where the linker, given whole objects in the order of their first functions, does not lay two neighbours of the program at the program\'s distance. Written by tools/xbox/link/complete.py\n'
        '# off: how many bytes too far (or, with a minus, too near). A large number says: the original\'s files were divided otherwise, or had their functions in another order\npart\taddress\tfunction\tfile\tits_neighbour\tfile\toff\n' + ''.join('\t'.join(map(str, q)) + '\n' for q in breaks))

# ---------------------------------------------------------------- 7. what there is to say
total = len(ORIG); shown = lambda L: L if A.v else L[:40]
print(f'game: {len([p for p in placed if p.origin == "game"])} pieces of {len(G["OBJS"])} files. libraries: {len([p for p in placed if p.origin == "library"])} pieces of {len(LIBOBJ)} files, the judge says MATCH of functions at {len({v.address for v in j.verdicts if v.word == "MATCH"})} places, {sum(v.word == "MATCH" for v in j.verdicts)} times in all, since several files can have a copy; {sum(p.origin == "library" for p, _ in TWINS)} more library pieces are twins of one that stands there')
if DROPPED or LEFT: print('  of the libraries, not in the program: ' + '; '.join(f'{n} {w}' for w, n in collections.Counter({**DROPPED, **{'data: ' + w: n for w, n in LEFT.items()}}).most_common() if n))       # a piece of data that the lists leave out is counted in both: said once, with the count of the end
if ODD: print(f'  {len(ODD)} functions were cut out of a section that does not stand in the program as a whole: {", ".join(ODD[:6])}{" ..." if len(ODD) > 6 else ""}')
print(f'the link: {F["objs"]} objects, {F["names"]} names, {F["moved"]} addresses moved to the Xbox\'s place' + (f', at the {tries}. try' if tries > 1 else '') + (f'. The linker said: {F["said"][:400]}' if F['said'] else ''))
if F['double']: print(f'  names that two pieces in the program define at two places: {", ".join(f"{n} ({len(a) + 1})" for n, a in list(F["double"].items())[:8])}')
for t in NOTES: print('NOTE  ' + t.replace("text '' in", "the empty text \"\" in") + ' (a remark, not a fault)')
if not A.no_names:
    print(f'the names (whole objects, {len(nfiles)} files): {len(none)} names that nothing defines, {len(twice)} defined more than once' + (f': {(RESULT / "complete-names.tsv").relative_to(R)}. The linker makes a program of them only by /FORCE' if forced else '. The linker makes a program of them by itself'))
    for l in shown(other): print('  the linker also said: ' + l[:300])
    print('  left to itself with these whole objects, in the order of the files only, the linker lays at the program\'s place in the section / at the program\'s distance from the neighbour: '
          + ', '.join(f'{n} {c[1]} of {c[0]} / {c[3]} of {c[2]}' for n, c in count.items()) + f' functions ({(RESULT / "complete-order.tsv").relative_to(R)})')
    if unused: print(f'  {len(unused)} library functions of the program it drops, because nothing that it keeps leads to them: ' + ', '.join(f'{k[1][:50]} {a:#x}' for a, k in unused[:None if A.v else 8]) + (' ...' if len(unused) > 8 and not A.v else ''))
    else: print('  it drops no library function that the program has')
    more = [q for q in more if q[0] not in {o_[2] for o_ in OPEN}]
    if more: print(f'  {len(more)} library functions it keeps, though the program does not have them: ' + ', '.join(f'{n[:50]} ({f[10:]})' for n, f in more[:None if A.v else 8]) + (' ...' if len(more) > 8 and not A.v else ''))
if A.no_names: print('the names: not looked at (--no-names)')
print(); ALL = collections.defaultdict(collections.Counter)      # part -> where from -> bytes in the file
WHERE = ['game', 'library', 'rule', 'file']
def group(part, a): return ('.text, the game\'s' if a < GAME_END else '.text, Microsoft\'s') if part == '.text' else part
for p in placed:
    if p.part != '.bss': ALL[group(p.part, p.addr)][p.origin] += in_file(p.addr, p.end()) - len(p.blank)
for part, a, e, kind in FROM: ALL[group(part, a)]['pictures' if kind == 'picture' else 'file'] += e - a
sizes = {'.text, the game\'s': GAME_END - TEXT0, '.text, Microsoft\'s': TEXT0 + SEC['.text'][3] - GAME_END, **{n: SEC[n][3] for n in SEC if n != '.text'}}; ALL['.rdata']['rule'] += (KERNEL_END - X.thunk) * kernel_ok; ALL['.XTLID']['rule'] += (SEC['.XTLID'][3] - ALL['.XTLID']['file']) * xt_ok
for n, size in sizes.items(): ALL[n]['fill'] = size - sum(ALL[n].values())
ALL['headers'] = collections.Counter(rule=rule, file=hfile, fill=HEADER - rule - hfile); sizes['headers'] = HEADER; ALL['room between the sections'] = collections.Counter(fill=total - sum(sizes.values())); sizes['room between the sections'] = total - sum(sizes.values())
order_ = ['headers', '.text, the game\'s', '.text, Microsoft\'s', *MS, '.rdata', '.data', 'DOLBY', '$$XTIMAGE', '.XTLID', 'room between the sections']; cols = [('game', 'game\'s source'), ('library', 'library source'), ('rule', 'by rule'), ('fill', 'filling, zeros'), ('pictures', 'pictures, file'), ('file', 'rest, file')]
MEMORY = collections.Counter()                          # (section, game or library) -> bytes of memory without a value that a source declares; in no byte of the file
for p in placed: MEMORY[(X.where(p.addr), p.origin)] += p.size - in_file(p.addr, p.end())
SOURCE = {(n, k): ALL[n][k] for n in order_ for k in ('game', 'library') if ALL[n][k]}; SOURCE.update({('memory of ' + n, k): c for (n, k), c in MEMORY.items() if c}); NOW = sum(c for (n, _), c in SOURCE.items() if not n.startswith('memory'))
HELD = {(q[0], q[1]): int(q[2]) for q in (l.split('\t') for l in ACCEPT.read_text().splitlines()) if len(q) == 3 and q[2].isdigit()} if ACCEPT.exists() else {}; BEFORE = sum(c for (n, _), c in HELD.items() if not n.startswith('memory'))
FEWER = [((f'the last accepted run had {c - SOURCE.get(k, 0):,} bytes more from it: {c:,}, now {SOURCE.get(k, 0):,}. ' + ('No source declares them now' if k[0].startswith('memory') else 'They come from the owner\'s file now'), f'the {"library" if k[1] == "library" else "game"} source', k[0])) for k, c in sorted(HELD.items()) if SOURCE.get(k, 0) < c]
if not HELD and not A.accept: FEWER = [('it is not there or empty, so nobody can say whether something is gone (--accept writes it)', 'the count of the last accepted run', A.accepted)]
FALLEN = [] if A.accept and A.fewer else FEWER; WRONG = list(dict.fromkeys(WRONG + FALLEN))
print(f'{(RESULT / "complete.xbe").relative_to(R)}: {len(out)} bytes, SHA-1 {hashlib.sha1(out).hexdigest()}'); print(f'your copy of the game:        {total} bytes, SHA-1 {hashlib.sha1(ORIG).hexdigest()}')
if same: print(f'EQUAL in every byte. The bytes that no source gives were copied from your copy of the game before the two were compared, so an equal file alone says little: the number that counts is {NOW:,} bytes from source')
else: d = [i for i in range(min(total, len(out))) if out[i] != ORIG[i]]; print(f'DIFFERENT: {len(d) + abs(total - len(out))} bytes, first at {d[0] if d else min(total, len(out)):#x} in the file')
for w, n, f in shown(WRONG): print(f'  BUT {n} in {f}: {w}')
if len(WRONG) > 40 and not A.v: print(f'  ... and {len(WRONG) - 40} more (-v names all)')
for a, n, name, f, t in OPEN: print(f'  OPEN {a:#010x} {name}, {n} bytes, in {f}: {t[:110]}')
print(); print(f'{"Where the bytes come from":26}{"bytes":>10}' + ''.join(f'{t:>16}' for _, t in cols)); S_ = collections.Counter()
for n in order_: print(f'{n:26}{sizes[n]:>10,}' + ''.join(f'{ALL[n][k]:>16,}' if ALL[n][k] else f'{"":>16}' for k, _ in cols)); S_.update(ALL[n])
print(f'{"in all":26}{total:>10,}' + ''.join(f'{S_[k]:>16,}' for k, _ in cols)); print(f'{"":26}{"":>10}' + ''.join(f'{100 * S_[k] / total:>15.2f}%' for k, _ in cols))
print(f'From source {S_["game"] + S_["library"]:,} bytes, {100 * (S_["game"] + S_["library"]) / total:.2f}% of the file' + (f' (the last accepted run: {BEFORE:,})' if HELD else '') + f'; from your copy of the game {S_["pictures"] + S_["file"]:,}: {S_["pictures"]:,} of pictures and {S_["file"]:,} of all else, each stretch in {(RESULT / "complete-from-file.tsv").relative_to(R)}')
mem_ = collections.Counter(); [mem_.update({p.origin: p.size}) for _, p in OCC['.bss']]
print(f'Memory without a value behind .data, {DATA1 - DATA_FILE:,} bytes, not in the file: {mem_["game"]:,} are blocks of the game\'s, {mem_["library"]:,} of the libraries\', placed by the linker; {DATA1 - DATA_FILE - sum(mem_.values()):,} are declared by no source'
      + ''.join(f' ({n:,} of them in one piece at {a:#x})' for n, a in [max((q.addr - p.end(), p.end()) for (_, p), (_, q) in zip(OCC['.bss'], OCC['.bss'][1:]))]) + '. A remark, not a fault')
ROOM = {n: SEC[n][1] - SEC[n][3] - sum(c for (m, _), c in MEMORY.items() if m == n) for n in MS + ['DOLBY']}
if any(ROOM.values()): print('Such memory in the libraries\' own sections that no source declares: ' + ', '.join(f'{n} {c}' for n, c in ROOM.items() if c) + ' bytes. Whether it is room between variables or a variable that is missing, nothing here tells. A remark, not a fault')
for who in ('game', 'library'):
    k = kinds([p for p in placed if p.origin == who]); print(f'links of the {who}\'s pieces: ' + ', '.join(f'{k[x]:,} {x}' for x in KINDS if k[x]))
R_ = collections.defaultdict(set)
for (pid, i), (a, kind, n) in LINKS.items():
    if kind in ('list', 'read'): R_[(kind, n.split('?at?')[0], a)].add(pid)
print(f'names that no piece in the program defines: {sum(k == "list" for k, _, _ in R_)} by a list, {sum(k == "read" for k, _, _ in R_)} read from the program' + (': ' + ', '.join(f'{n[:60]} {a:#x} ({k}, {len(p)})' for (k, n, a), p in sorted(R_.items(), key=lambda t: -len(t[1]))[:None if A.v else 12]) if R_ else ''))
zero_ = [v for v in j.data if v.word == 'EQUAL BUT']
if zero_: print(f'{len(zero_)} variables ({sum(v.size for v in zero_)} bytes) are taken though the judge says EQUAL BUT (its word for right bytes with a remark): ' + ', '.join(f'{v.name[:40]} {v.address:#x}' for v in zero_[:None if A.v else 6]) + (' ...' if len(zero_) > 6 and not A.v else '') + f'. {sum("zeros" in v.text for v in zero_)} of them are zeros, which would be right in any empty place. A remark, not a fault: the judge is libs/tools/judge.py, which compares every library function and variable')
good = same and not WRONG
if A.accept and good:
    ACCEPT.write_text('# How many bytes of the Xbox program come from source, by the last accepted run: part, whose source, bytes. "memory of": memory without a value that a source declares, which is not in the file.\n# Written by tools/xbox/link/complete.py --accept only. A run in which one of these numbers is smaller ends with 1\n' + ''.join(f'{n}\t{k}\t{c}\n' for (n, k), c in sorted(SOURCE.items())))
    print(f'{A.accepted}: written, {NOW:,} bytes from source' + (f', before {BEFORE:,}' if HELD else '') + (f'; {len(FEWER)} numbers taken down on purpose' if HELD and FEWER else ''))
elif A.accept: print('--accept: NOTHING WAS WRITTEN, because of the lines BUT above' + (' (a number that has fallen on purpose needs --fewer too)' if FALLEN else ''))
elif good and any(SOURCE[k] > HELD.get(k, 0) for k in SOURCE): print(f'more from source than in the last accepted run: {NOW:,} bytes for {BEFORE:,} (--accept takes it down)')
if good: print(f'YES: {NOW:,} of the {total:,} bytes come from source, each part no fewer than in the last accepted run; the rest is filling, by rule, or from your copy of the game. No piece is wrong, the judge has nothing against the sources and lists, '
               + ('and the names were NOT looked at (--no-names)' if A.no_names else 'and every name is defined once'))
else: print('NO: ' + ('' if same else 'the file is not equal; ') + f'{len(WRONG)} thing{"s" * (len(WRONG) != 1)} above (BUT) that must not be; {NOW:,} bytes come from source')
sys.exit(0 if good else 1)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
