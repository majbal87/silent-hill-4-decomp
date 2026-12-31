"""Build the Xbox program file from our objects and compare it with the owner's (original/xbox-us/default.xbe).
What it does:
  1. builds xbox/src with the Xbox program's compiler and settings (as tools/xbox/match.py does), into build/xbox/link;
  2. takes PIECES from our objects, each as the compiler made it, with its links:
       code   every function the judge accepted (tools/xbox/matched.txt) whose bytes this build gives. Its place is the // XBOX line's
       data   every block of a file's variables, every table, text and number constant, whose place can be told (a piece of ours points
              at it, see 'read' below) and whose bytes are the game's there. Variables without a starting value: their block is taken
              when everything that points into it agrees on one place. A block of variables with values at which nothing points is
              placed by tools/xbox/blocks.tsv (made by tools/xbox/make_blocks.py from the order of the files), and compared likewise.
              Pictures inside the program (tools/xbox/pictures.tsv) are game data and never source: where a block of ours holds one,
              its bytes are carried from the owner's file inside our piece and counted apart. The source gives only its first letters: those are compared
     Everything else is CARRIED from the owner's file as nameless stretches of bytes: functions that do not match yet, code only the Xbox
     has, the rest of the data, Microsoft's library code (the end of .text; the sections D3D, D3DX, XGRPH, DSOUND, XMV, XPP, DOLBY);
  3. links all of it with the stock linker of toolchain/msvc7.1 (LINK 7.10, /SUBSYSTEM:XBOX, through wibo), pieces in the game's order. Every
     link of our pieces is resolved by the linker, by name. A name's place is given in one of three ways, and the count keeps them apart:
       own    the name is defined by one of our pieces: nothing is taken
       place  the name stands in carried bytes, and the source says where (a function's // XBOX line)
       read   the name stands in carried bytes (a variable, a text, a number, a library function), and its address was read from the owner's
              program at a place where a piece of ours points to it. Such a link proves nothing by itself
     Identical functions that share a place in the game are given once; the linker's own merging (/OPT:ICF) is off: which copy it would
     keep is not predictable by a simple rule (docs/final-link.md).
  4. moves the linked program to the Xbox's addresses with the linker's own relocation table, writes the Xbox file (xbewrite.py) and compares
     it with the owner's. A piece of ours that comes out different is said by name and carried in the next link, so the result shows
     exactly which pieces the linker reproduces.
"EQUAL" alone proves little: what is not ours is carried. So a piece of ours that is WRONG is carried too, and the file is still equal. Under the result the tool therefore names
every piece of ours that ought to be in the file and is not ("BUT ..."), and ends with 1. What counts are the bytes that come from our objects, and that no such line is there.
A BUT line also names room in the program's data and memory that nothing of ours fills and that no alignment explains: a variable that is too small, or one that is missing, shows there.
tools/xbox/gaps.tsv lists the gaps that are known, each with the reason. What stays unseen: a variable that is too small by less than the next block's alignment leaves free anyway.
The functions that are known to differ (tools/xbox/open.txt) are carried and named, and are no BUT line. Whether one of them has changed since the list was written, the judge says (OPEN).
SH4_XBOX_TREE=<folder> in front of the command links a copy of the tree (a folder with src and include); its output goes to work/xbox/link-<name of the folder>.
Usage: python3 -I tools/xbox/link/final.py [-v] [--only <part of a path>] [--spoil <function>] [--code] [--rooms]
       --only    take our pieces from the files that match only (a small trial)
       --code    code pieces only, all data carried
       --rooms   after a change to variables: writes tools/xbox/rooms.tsv (place and size of every file's block of variables) again, if nothing is wrong. Without it the list is compared
       --spoil   a test of this tool: one byte of that function's piece is changed before the link. The tool must name it as different
Writes work/xbox/link/default.xbe, work/xbox/link/pieces.tsv (every piece of ours: part, address, bytes, file, name, links by kind, and where
its place is from: source = the // XBOX line, links = something of ours points at it, list = tools/xbox/blocks.tsv),
work/xbox/link/not-taken.tsv (data of ours whose place is known but whose bytes are not the game's there, and pieces that came out different
in the link: each is a thing to look at in the source) and work/xbox/link/data-open.tsv (data of ours that has no place, with the reason) and work/xbox/link/carried-data.tsv (every stretch of
.rdata and .data that is carried from the owner's file) and work/xbox/link/read-names.tsv (every name whose address was read from the owner's
program: what it is, where, and which pieces of ours point at it) and work/xbox/link/links.tsv (every link of our pieces) and work/xbox/link/variables.tsv
(every variable, text and number of our pieces of data); tools/xbox/reached.py reads both.
Exit status: 0 the file equals the owner's in every byte and no piece of ours is wrong. 1 one of the two is not so. 2 nothing was made (compiler, wibo, the program or a tool missing; a file does not compile)."""
import sys, os
if os.name == 'nt' and __name__ == '__main__' and not hasattr(sys, 'sh4_windows'): import subprocess, pathlib; sys.exit(subprocess.run([sys.executable, '-I', pathlib.Path(__file__).resolve().parents[3] / 'tools/windows.py', *sys.argv]).returncode)   # on Windows: through tools/windows.py
import sys, os, re, struct, subprocess, pathlib, hashlib, collections, bisect, argparse, shutil, concurrent.futures as cf
R = pathlib.Path(__file__).resolve().parent.parent.parent.parent
sys.path.insert(0, str(R / 'tools/xbox')); sys.path.insert(0, str(R / 'tools/link')); sys.path.insert(0, str(R / 'tools/xbox/link'))
ap = argparse.ArgumentParser(usage=__doc__); ap.add_argument('-v', action='store_true'); ap.add_argument('--only', default=''); ap.add_argument('--spoil', default=''); ap.add_argument('--code', action='store_true'); ap.add_argument('--rooms', action='store_true'); ap.add_argument('--jobs', type=int, default=6)
A = ap.parse_args(); os.nice(10)
from xbe import Xbe, DEFAULT
from coff import Obj, plain
from mkobj import obj_bytes
import xbewrite
TREE = (R / os.environ.get('SH4_XBOX_TREE', 'xbox')).resolve(); OTHER = '' if TREE == R / 'xbox' else '-' + re.sub(r'[^A-Za-z0-9]+', '-', TREE.name)
W = R / 'toolchain/wibo/wibo'; BIN = R / 'toolchain/msvc7.1/Bin'; OUT = R / f'work/xbox/link{OTHER}'; OBJ = R / f'build/xbox/link{OTHER}'
if not (W.exists() and BIN.is_dir() and DEFAULT.exists() and (TREE / 'src').is_dir() and (R / 'tools/xbox/matched.txt').exists()):
    print('missing: toolchain/wibo/wibo, toolchain/msvc7.1, original/xbox-us/default.xbe, xbox/src or tools/xbox/matched.txt', file=sys.stderr); sys.exit(2)
CL = next(p for p in BIN.iterdir() if p.name.lower() == 'cl.exe'); LINK = next(p for p in BIN.iterdir() if p.name.lower() == 'link.exe')
u = lambda b, f, o: struct.unpack_from('<' + f, b, o)
X = Xbe(); ORIG = X.b; SEC = {n: (va, vs, ra, rs, fl) for n, va, vs, ra, rs, fl in X.sec}
TEXT0, TEXT1 = SEC['.text'][0], SEC['.text'][0] + SEC['.text'][1]
GAME_END = 0x172251                # Microsoft's library code begins here in .text (docs/xbox/program-facts.md, part 6)
GAME_DATA0, GAME_DATA_END = 0x20ff00, 0x32e7f8      # the game's variables in .data: from libvu0.c's block to the end of d3d_state_names.c's (tools/xbox/make_blocks.py walks every block between and prints the end).
                                                   # In front stand 96 bytes of addresses of library functions (the C library's lists of what to call at start and end), behind them the library's own data
DATA0, DATA_FILE, DATA1 = SEC['.data'][0], SEC['.data'][0] + SEC['.data'][3], SEC['.data'][0] + SEC['.data'][1]      # .data: its bytes in the file end at DATA_FILE; memory without a value goes on to DATA1
# the four stretches our pieces can stand in
RANGE = {'.text': (TEXT0, TEXT1), '.rdata': (SEC['.rdata'][0], SEC['.rdata'][0] + SEC['.rdata'][1]), '.data': (DATA0, DATA_FILE), '.bss': (DATA_FILE, DATA1)}
up = lambda v, a: (v + a - 1) // a * a
def game(a, n):                    # the owner's bytes at an address; shorter where the file has none
    nm = X.where(a)
    if nm is None: return b''
    va, vs, ra, rs, fl = SEC[nm]; return ORIG[ra + a - va:ra + min(a - va + n, rs)] if a - va < rs else b''

# ---------------------------------------------------------------- 1. build
FLAGS = ['/O2', '/arch:SSE']
def extra(c):
    m = re.search(r'^// FLAGS (.*)', c.read_text(errors='replace'), re.M); return m[1].split() if m else []
HEADERS = hashlib.sha1(b''.join(p.relative_to(TREE).as_posix().encode() + b'\0' + p.read_bytes() for d in ('include', 'src') for p in sorted((TREE / d).rglob('*.h')))).hexdigest()
WRONG = []                         # (what is wrong, name, file): pieces of ours that ought to be in the program and are not. Each one is a fault of the source or of a list
def build(c, n=0):               # n > 0: with so many declarations in front of the file, as the judge builds a tie (its files build/tie/<n>.h)
    o = OBJ / c.relative_to(TREE).with_suffix(f'.tie{n}.obj' if n else '.obj'); o.parent.mkdir(parents=True, exist_ok=True)
    key = hashlib.sha1('|'.join([HEADERS, str(n), *FLAGS, *extra(c)]).encode() + c.read_bytes()).hexdigest(); kf = o.with_suffix('.key')      # by content, not by date: a file put back with its old date is another file too
    if o.exists() and kf.exists() and kf.read_text() == key: return o, ''
    tmp = o.with_suffix(f'.{os.getpid()}.tmp.obj')
    p = subprocess.run([W, CL, '/nologo', '/c', *FLAGS, *extra(c), *(['/I.', f'/FIbuild/tie/{n}.h'] if n else []), '/I' + str((TREE / 'include').relative_to(R)), '/I' + str(BIN.parent.relative_to(R) / 'Include'), '/Itoolchain/msvc7.0/Include',
                        f'/Fo{tmp.relative_to(R)}', str(c.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
    if p.returncode == 0 and tmp.exists(): os.replace(tmp, o); kf.write_text(key)
    else: tmp.unlink(missing_ok=True); o.unlink(missing_ok=True)
    return o, p.stdout + p.stderr
files = sorted([*(TREE / 'src').rglob('*.c'), *(TREE / 'src').rglob('*.cpp')])
with cf.ThreadPoolExecutor(A.jobs) as ex: built = list(ex.map(build, files))
broken = [(f, log) for f, (o, log) in zip(files, built) if not o.exists()]
for f, log in broken[:10]: print(f'BUILD FAILED {f.relative_to(R)}: ' + next((l.strip() for l in log.splitlines() if re.search(r'\berror\b', l)), ' '.join(log.split())[-200:]))
if broken: print(f'{len(broken)} files do not compile: nothing was linked'); sys.exit(2)

# ---------------------------------------------------------------- 2. our pieces
ACCEPTED = collections.Counter(tuple(l.split()) for l in (R / 'tools/xbox/matched.txt').read_text().splitlines() if l.strip())   # (address, name) the judge accepted
class Piece:
    __slots__ = 'file func addr data size relocs align obj sec out how pict'.split()
    def end(s): return s.addr + s.size
def final_name(rel, y):
    """the one name a symbol of an object goes by in the link: a public name as it is, a private one with its file (a section's own record with its number too)"""
    return y.name if y.cls == 2 else f'{y.name}?{rel}' + (f'?{y.idx}' if y.name.startswith('.') else '')
class Common:                      # a "common" variable of a C file (no `static`, no value): it stands in no section, the linker gives it its place
    cls = 2; type = 0; idx = 0; value = 0; naux = 0
    def __init__(s, y): s.name = y.name; s.size = y.value
def syms_of(ob, num):              # every symbol that stands in a section, the section's own record too
    if isinstance(num, Common): return [num]
    return [y for y in ob.symbols if y and y.sec == num]
GENERATED = [l.split('\t') for l in (R / 'tools/xbox/generated.tsv').read_text().splitlines() if l.startswith('0x')]      # functions the compiler writes by itself
PLACE = {}            # final name of a function -> the address its // XBOX line gives (for names in carried bytes)
def tie(f, func, a0):
    """a tie: the piece's section in the first build whose bytes are the game's, with 1 to 64 declarations in front of the file -> (object, section, number) or None"""
    if not re.search(r'^// TIE', f.read_text(errors='replace'), re.M): return None
    for n in range(1, 65):
        h = R / f'build/tie/{n}.h'; text = ''.join(f'int tie_{i}(int a, int b);\n' for i in range(n))
        if not h.exists() or h.read_text() != text: h.parent.mkdir(parents=True, exist_ok=True); h.write_text(text)
        o, log = build(f, n)
        if not o.exists(): return None
        ob = Obj(o); x = next((x for x in ob.sections if x.flags & 0x20 and any(y.type == 0x20 and plain(y.name) == func for y in ob.syms_in(x.num))), None)
        if x is None or any(t not in (6, 0x14) for _, _, t in x.relocs): return None
        g = X.rd(a0, x.size); open_ = {i for off, _, _ in x.relocs for i in range(off, off + 4)}
        if all(x.data[i] == g[i] for i in range(x.size) if i not in open_): return ob, x, n
    return None
TIED = []
OPENLIST = {tuple(l.split()[:2]) for l in (R / 'tools/xbox/open.txt').read_text().splitlines() if l.strip()}      # (address, name) of the functions that are known to differ
NOTYET = []; LEFTOUT = []          # functions that are the game's though matched.txt does not name them; the open ones
UNNAMED = []                       # functions without a // XBOX line (file, its path in the tree, object, section): they get their place, if any, from what points at them
pieces = []; skipped = collections.Counter(); OBJS = {}; NOPLACE = set()
for f, (o, log) in zip(files, built):
    rel = str(f.relative_to(TREE)); ob = OBJS[rel] = Obj(o)
    lines = {n: int(a, 16) for a, q, n in re.findall(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\(', f.read_text(errors='replace'))}
    lines.update({q[2]: int(q[0], 16) for q in GENERATED if q[1] == 'xbox/' + rel})
    for x in ob.sections:
        if not x.flags & 0x20 or x.data is None or not x.size: continue
        fs = [y for y in ob.syms_in(x.num) if y.type == 0x20]
        for y in fs:
            if plain(y.name) in lines: PLACE.setdefault(final_name(rel, y), set()).add(lines[plain(y.name)])
        if A.only and A.only not in rel: continue
        named = [(y, lines[plain(y.name)]) for y in fs if plain(y.name) in lines]
        if not named: skipped['no place in the source'] += 1; NOPLACE.add(plain(fs[0].name) if fs else '?'); UNNAMED.append((f, rel, ob, x)) if len(fs) == 1 else None; continue
        def no(why, but=None): skipped[why] += 1; WRONG.append((but or why, plain(named[0][0].name), rel))
        if len({a - y.value for y, a in named}) != 1 or len(named) != len(fs): no('several functions in one piece, places do not fit'); continue
        if any(t not in (6, 0x14) for _, _, t in x.relocs): no('a kind of link this tool does not know'); continue
        a0 = named[0][1] - named[0][0].value; g = X.rd(a0, x.size); open_ = {i for off, _, _ in x.relocs for i in range(off, off + 4)}; same_ = not any(x.data[i] != g[i] for i in range(x.size) if i not in open_)
        if not all((f'{a:#010x}', plain(y.name)) in ACCEPTED for y, a in named):
            if any((f'{a:#010x}', plain(y.name)) in OPENLIST for y, a in named): LEFTOUT.append(plain(named[0][0].name)); continue
            if not same_: no('not accepted by the judge and not on the list of the open ones', f'its bytes are not the game\'s at {a0:#x}, where its line has it'); continue
            NOTYET.append(plain(named[0][0].name))      # the link and the count of what differs decide
        if not same_:
            # the judge's list knows a function by address and name: a tie (the judge builds it with declarations in front of the file), or another file's function of that name
            t = tie(f, plain(named[0][0].name), a0) if len(fs) == 1 else None
            if not t: skipped['accepted by the judge under this name and address, but the bytes of this file\'s build differ, also with declarations in front of the file'] += 1; WRONG.append(('the judge accepted it, but its bytes are not the game\'s in this build', plain(named[0][0].name), rel)); continue
            ob_, x, n = t; TIED.append(f'{plain(named[0][0].name)} ({n})')
        else: ob_ = ob
        p = Piece(); p.file = rel; p.func = plain(named[0][0].name); p.addr = a0; p.data = x.data; p.size = x.size; p.relocs = x.relocs; p.align = x.align; p.obj = ob_; p.sec = x.num; p.out = '.text'; p.how = 'source'; p.pict = 0
        pieces.append(p)
PLACE = {n: next(iter(a)) for n, a in PLACE.items() if len(a) == 1}
if A.spoil:
    q = [p for p in pieces if p.func == A.spoil]
    if not q: print(f'--spoil: no piece of ours is called {A.spoil}'); sys.exit(2)
    i = next(i for i in range(len(q[0].data)) if not any(off <= i < off + 4 for off, _, _ in q[0].relocs)); d = bytearray(q[0].data); d[i] ^= 1; q[0].data = bytes(d)
    print(f'--spoil: byte +{i:#x} of {A.spoil} ({q[0].file}) changed on purpose')

# no two on one place: of several identical pieces the first stands for all (the linker made identical functions and constants one)
OCC = {k: [] for k in RANGE}       # per stretch: [(address, piece)] sorted by address
CLASH = []                         # (piece not taken, the placed one it overlaps)
TWINS = []                         # pieces that share a place with a placed one: only their names are used
def put(p):
    """-> 'placed', 'twin' or why not"""
    lo, hi = RANGE[p.out]; L = OCC[p.out]
    if p.addr % p.align or not (lo <= p.addr and p.end() <= hi): return 'does not fit its stretch or its alignment'
    i = bisect.bisect_left([a for a, _ in L], p.addr)
    for j in (i - 1, i):
        if 0 <= j < len(L):
            q = L[j][1]
            if q.addr == p.addr and q.size == p.size and q.data == p.data: TWINS.append(p); return 'twin'
            if q.addr < p.end() and p.addr < q.end(): CLASH.append((p, q)); return 'overlaps another piece'
    L.insert(i, (p.addr, p)); return 'placed'
pieces.sort(key=lambda p: (p.addr, p.file)); left = collections.Counter()
for p in pieces:
    r = put(p)
    if r not in ('placed', 'twin'): left[r] += 1; WRONG.append((r, p.func, p.file))
def placed_all(): return [p for k in ('.text', '.rdata', '.data', '.bss') for _, p in OCC[k]]

def names_defined(placed):
    """every name our pieces define -> its address: functions, labels, variables, and the names of the twins"""
    d = {}; at = {(p.out, p.addr) for p in placed}
    for p in placed:
        for y in syms_of(p.obj, p.sec): d.setdefault(final_name(p.file, y), p.addr + y.value)
    for p in TWINS:
        if (p.out, p.addr) in at:
            for y in syms_of(p.obj, p.sec): d.setdefault(final_name(p.file, y), p.addr + y.value)
    return d
def observe(placed, own):
    """base name -> address -> [(piece, link number, kind)] for every link of every piece"""
    obs = collections.defaultdict(lambda: collections.defaultdict(list)); base = {(id(p.obj), p.sec): p for p in placed}
    for p in placed:
        ob = p.obj
        if p.data is None: continue
        for i, (off, k, t) in enumerate(p.relocs):
            y = ob.symbols[k]; n0 = final_name(p.file, y); c = u(p.data, 'i', off)[0]
            if y.sec > 0 and (id(ob), y.sec) in base: to = base[(id(ob), y.sec)].addr + y.value; kind = 'own'
            elif n0 in own: to = own[n0]; kind = 'own'
            elif n0 in PLACE: to = PLACE[n0]; kind = 'place'
            else:
                g = game(p.addr + off, 4)
                if len(g) < 4: continue
                g = u(g, 'I', 0)[0]; to = ((p.addr + off + 4 + g if t == 0x14 else g) - c) & 0xffffffff; kind = 'read'
            obs[n0][to].append((p, i, kind))
    return obs

# data: a section of an object is taken when the names in it that our pieces point at agree on one place, and its bytes are the game's there
datastat = collections.Counter()
def kind_of(x): return {'.CRT': 'the start list\'s entry', '.data': 'variables with values', '.rdata': 'constants', '.bss': 'variables without values'}[x.name.split('$')[0]]
NOT = []                           # data that could be placed but is not the game's there: for work/xbox/link/not-taken.tsv
def is_data(x): return (x.name.split('$')[0] in ('.data', '.rdata', '.bss') or x.name == '.CRT$XCU') and x.size and not x.flags & 0x800
BLOCKS = {}                        # tools/xbox/blocks.tsv: (file, section) -> (a variable in it, its address), for blocks at which nothing points
if (R / 'tools/xbox/blocks.tsv').exists():
    for l in (R / 'tools/xbox/blocks.tsv').read_text().splitlines():
        if l.startswith('xbox/src/'): q = l.split('\t'); BLOCKS[(q[0][5:], q[1])] = (q[2], int(q[3], 16))
COMMONS = {}                       # name -> (what became of it, piece)
BYLINK = []                        # (placed, twin or why not; piece): functions without a // XBOX line
PICTURES = []                      # tools/xbox/pictures.tsv: (start, end) of pictures inside the program: game data, never source
if (R / 'tools/xbox/pictures.tsv').exists():
    for l in (R / 'tools/xbox/pictures.tsv').read_text().splitlines():
        if l.startswith('0x'): q = l.split('\t'); PICTURES.append((int(q[0], 16), int(q[0], 16) + int(q[1], 0)))
def pictures_in(a, n): return {i - a for lo, hi in PICTURES for i in range(max(lo, a), min(hi, a + n))}
if not A.code:
    tried = set(); use_list = False
    while True:
        placed = placed_all(); own = names_defined(placed); obs = observe(placed, own); known = {n: next(iter(by)) for n, by in obs.items() if len(by) == 1}; new = 0
        for f, rel, ob, x in UNNAMED:       # code without a // XBOX line: a call or a table of ours says where the game has it
            y = next(y for y in ob.syms_in(x.num) if y.type == 0x20); a = known.get(final_name(rel, y))
            if a is None or (id(ob), x.num) in tried or A.only and A.only not in rel: continue
            if y.cls == 2 and final_name(rel, y) in own: tried.add((id(ob), x.num)); datastat['copies'] += 1; continue      # an inline function of a header: another file's copy is placed, and the linker drops this one
            a -= y.value; tried.add((id(ob), x.num)); g = X.rd(a, x.size); open_ = {i for off, _, _ in x.relocs for i in range(off, off + 4)}
            bad = [i for i in range(x.size) if i not in open_ and x.data[i] != g[i]]
            if bad or a >= GAME_END or any(t not in (6, 0x14) for _, _, t in x.relocs):
                datastat['functions without a // XBOX line: the bytes are not the game\'s at that place'] += 1; NOT.append(('.text', f'{a:#010x}', x.size, rel, plain(y.name), len(bad), f'+{bad[0]:#x}' if bad else '')); continue
            p = Piece(); p.file = rel; p.func = plain(y.name); p.addr = a; p.data = x.data; p.size = x.size; p.relocs = x.relocs; p.align = x.align; p.obj = ob; p.sec = x.num; p.out = '.text'; p.how = 'links'; p.pict = 0
            r = put(p); datastat[r if r in ('placed', 'twin') else 'functions without a // XBOX line: ' + r] += 1; new += r in ('placed', 'twin'); BYLINK.append((r, p))
            if r not in ('placed', 'twin'): WRONG.append((r, p.func, p.file))
        for rel, ob in OBJS.items():       # "common" variables: each is a piece of its own, aligned to its size (at most 32), as the linker does it
            if A.only and A.only not in rel: continue
            for y in ob.symbols:
                if not y or y.cls != 2 or y.sec != 0 or not y.value or y.name in COMMONS or y.name not in known: continue
                p = Piece(); p.file = rel; p.func = plain(y.name); p.addr = known[y.name]; p.size = y.value; p.data = None; p.relocs = []; p.obj = ob; p.sec = Common(y); p.out = '.bss'; p.how = 'links'; p.pict = 0
                p.align = 1
                while p.align < min(p.size, 32): p.align *= 2
                r = put(p); COMMONS[y.name] = (r, p); datastat[r if r in ('placed', 'twin') else 'common variables that the game has in a file\'s own block (not common there)' if 'fit' in r else 'common variables: ' + r] += 1; new += r == 'placed'
        for rel, ob in OBJS.items():
            if A.only and A.only not in rel: continue
            for x in ob.sections:
                if not is_data(x) or (id(ob), x.num) in tried: continue
                bases = {(known[final_name(rel, y)] - y.value) & 0xffffffff for y in syms_of(ob, x.num) if final_name(rel, y) in known}; how = 'links'
                if not bases and use_list and (rel, x.name) in BLOCKS:      # nothing points at it: the list says where one of its variables stands
                    bases = {BLOCKS[(rel, x.name)][1] - y.value for y in syms_of(ob, x.num) if plain(y.name) == BLOCKS[(rel, x.name)][0] and not y.name.startswith('$')}; how = 'list'
                if x.name == '.CRT$XCU' and x.relocs:      # an entry of the C library's list of what to call at the start: the place in the list that holds this function
                    y = ob.symbols[x.relocs[0][1]]; to = own.get(final_name(rel, y)); at_ = [a for a in range(DATA0, GAME_DATA0, 4) if to and u(game(a, 4), 'I', 0)[0] == to]
                    if len(at_) == 1: bases = {at_[0]}; how = 'list'
                if len(bases) != 1: continue
                tried.add((id(ob), x.num)); a = bases.pop(); where = X.where(a)
                p = Piece(); p.file = rel; p.addr = a; p.size = x.size; p.relocs = x.relocs; p.align = x.align; p.obj = ob; p.sec = x.num; p.data = x.data; p.how = how; p.pict = 0
                ys = sorted(ob.syms_in(x.num), key=lambda y: y.value)
                first = next((plain(y.name) for y in ys if y.cls == 2 or not y.name.startswith('$')), plain(ys[0].name) if ys else '')
                p.func = x.name if not ys else 'text ' + repr(x.data.split(b'\0')[0][:24].decode('latin1')) if ys[0].name.startswith('??_C') and x.data else 'number ' + ys[0].name[7:] if ys[0].name.startswith('__real@') else f'{kind_of(x)} of the file, {len(ys)} names, first {first}' if not x.sel else first
                if x.data is None:
                    if not (DATA_FILE <= a and a + x.size <= DATA1): datastat['variables without a value: the place is not in the memory without values'] += 1; WRONG.append((f'it has no value here, but its place, {a:#x}, lies among the values', p.func, rel)); continue
                    p.out = '.bss'
                else:
                    if where not in ('.rdata', '.data') or a + x.size > RANGE[where][1]: datastat['with values: the place is not in the file\'s data'] += 1; WRONG.append((f'it has values here, but its place, {a:#x}, lies in the memory without values or in none', p.func, rel)); continue
                    if any(t != 6 for _, _, t in x.relocs): datastat['a kind of link this tool does not know'] += 1; WRONG.append(('it has a kind of link this tool does not know', p.func, rel)); continue
                    g = game(a, x.size); open_ = {i for off, _, _ in x.relocs for i in range(off, off + 4)}; pic = pictures_in(a, x.size) - open_
                    if pic and len(g) == x.size:      # a picture inside the block: its bytes are the owner's, carried inside our piece
                        d = bytearray(x.data)
                        for i in pic: d[i] = d[i] or g[i]      # the letters that the source gives stay, so a wrong one shows
                        p.data = bytes(d); p.pict = len(pic)
                    bad = [i for i in range(x.size) if i not in open_ and (i >= len(g) or p.data[i] != g[i])]
                    if bad: datastat['with values: the bytes are not the game\'s at that place'] += 1; NOT.append((where, f'{a:#010x}', x.size, rel, p.func, len(bad), f'+{bad[0]:#x}')); continue
                    p.out = where
                r = put(p); datastat[r if r in ('placed', 'twin') else 'data: ' + r] += 1; new += r in ('placed', 'twin')
                if r not in ('placed', 'twin'): WRONG.append((r, p.func, rel))
        if not new:
            if use_list or not BLOCKS: break
            use_list = True      # the list comes last, so that a place the links give is known as such
    for p, q in CLASH: NOT.append((p.out, f'{p.addr:#010x}', p.size, p.file, p.func, 0, f'overlaps {q.func} of {q.file} at {q.addr:#x}'))
    NOT += [('.bss', f'{p.addr:#010x}', p.size, p.file, p.func, 0, r) for r, p in COMMONS.values() if r not in ('placed', 'twin')]
    WRONG += [(q[6] if str(q[6]).startswith('overlaps') else 'its bytes are not the game\'s at its place', q[4], q[3]) for q in NOT]
    # what is left: nothing of ours points at it, or the names in it give several places. For work/xbox/link/data-open.tsv
    OPEN = []
    for rel, ob in OBJS.items():
        if A.only and A.only not in rel: continue
        for x in ob.sections:
            if not is_data(x) or (id(ob), x.num) in tried: continue
            by = collections.defaultdict(list)
            for y in syms_of(ob, x.num):
                if final_name(rel, y) in known: by[(known[final_name(rel, y)] - y.value) & 0xffffffff].append(plain(y.name))
            for y in syms_of(ob, x.num):      # a name with several addresses of its own (the game uses it at more than one place)
                n0 = final_name(rel, y)
                if n0 in obs and len(obs[n0]) > 1: by[0].append(plain(y.name) + ' at ' + '/'.join(f'{a:#x}' for a in sorted(obs[n0])))
            ys = sorted(ob.syms_in(x.num), key=lambda y: y.value)
            why = 'nothing of ours points at it' if not by else 'the names in it do not agree on one place'
            if by or not any(y.name.startswith(('??_C', '__real')) for y in ys): WRONG.append((why, ' '.join(plain(y.name) for y in ys[:4]) or x.name, rel))
            datastat[why] += 1
            OPEN.append((x.name, x.size, x.align, rel, len(ys), ' '.join(plain(y.name) for y in ys[:6]), why, '; '.join((f'{a:#010x}: ' if a else 'no one place: ') + ' '.join(v[:6]) for a, v in sorted(by.items()))))

# Room that nothing of ours fills. Between two pieces the linker leaves only what the second one's alignment asks for; more than that is a variable that is too small or missing
def gaps():
    out = []
    for k, (lo, hi) in (('.rdata', RANGE['.rdata']), ('.data', RANGE['.data']), ('.bss', RANGE['.bss'])):
        at = lo; last = None
        for a, p in OCC[k] + [(hi, None)]:
            if a > at and not (last and p and up(at, p.align) == a and (k == '.bss' or not any(game(at, a - at)))): out.append((k, at, a, last))
            at = p.end() if p else a; last = p
    return out
def last_name(p):                  # the last variable of a piece
    ys = [y for y in syms_of(p.obj, p.sec) if not y.name.startswith(('$', '.'))]; return plain(max(ys, key=lambda y: y.value).name) if ys else p.func
KNOWN = {}                         # tools/xbox/gaps.tsv: (part, from, to) -> why
for l in (R / 'tools/xbox/gaps.tsv').read_text().splitlines() if (R / 'tools/xbox/gaps.tsv').exists() else []:
    if l.startswith('.'): q = l.split('\t'); KNOWN[(q[0], int(q[1], 16), int(q[2], 16))] = q[4]
ROOMLIST = R / 'tools/xbox/rooms.tsv'; OLDROOMS = {(q[0], q[1]): (int(q[2], 16), int(q[3])) for q in (l.split('\t') for l in ROOMLIST.read_text().splitlines() if l.startswith('xbox/'))} if ROOMLIST.exists() else {}
GAPS = gaps() if not A.code and not A.only else []; lost_ = [(int(q[1], 16), int(q[1], 16) + q[2]) for q in NOT] + [(a, a + n) for (f, k), (a, n) in OLDROOMS.items() if f[5:] not in OBJS or any(f == f'xbox/{g}' for _, _, g in WRONG)]      # what is wrong by itself leaves a gap too: said once
for k, a, b, p in GAPS:
    if (k, a, b) not in KNOWN and not any(lo < b and a < hi for lo, hi in lost_): WRONG.append((f'behind it {b - a} bytes of the program ({k}, {a:#x} to {b:#x}) are filled by nothing of ours, more than an alignment explains: it is too small, or a variable is missing (tools/xbox/gaps.tsv lists the known gaps)', last_name(p) if p else 'the beginning of ' + k, p.file if p else '-'))
if GAPS:
    for k, a, b in sorted(set(KNOWN) - {g_[:3] for g_ in GAPS}): WRONG.append((f'tools/xbox/gaps.tsv has a gap from {a:#x} to {b:#x} ({k}) that is not there (any more)', 'the list of gaps', 'tools/xbox/gaps.tsv'))

# The blocks of variables, each with its place and size: tools/xbox/rooms.tsv. link/own.py needs them to see a variable that is new or larger, and a size that changes shows here even
# where the next block's alignment leaves room for it. --rooms writes the list, only when nothing is wrong
ROOMS = {}
for p in [p for k in ('.rdata', '.data', '.bss') for _, p in OCC[k]] + [p for p in TWINS if p.out != '.text']:
    if isinstance(p.sec, Common): ROOMS[(f'xbox/{p.file}', 'common ' + plain(p.sec.name))] = (p.addr, p.size)
    elif p.obj.sections[p.sec - 1].name in ('.rdata', '.data', '.bss') and not p.obj.sections[p.sec - 1].sel: ROOMS[(f'xbox/{p.file}', p.obj.sections[p.sec - 1].name)] = (p.addr, p.size)
if GAPS and not A.rooms:
    old = OLDROOMS; said_ = {(f'xbox/{f}') for _, _, f in WRONG}
    for k in sorted(old.keys() | ROOMS.keys()):
        if old.get(k) != ROOMS.get(k) and k[0] not in said_:
            a, b = ROOMS.get(k), old.get(k); WRONG.append((f'{a[1]} bytes at {a[0]:#x}, but tools/xbox/rooms.tsv has {b[1]} at {b[0]:#x}: a variable is new, gone or of another size' if a and b else 'tools/xbox/rooms.tsv does not have it: new, or its file or name has changed (--rooms writes the list anew)' if a
                                                 else 'tools/xbox/rooms.tsv has it, the source does not (any more, or under this name)', f'the variables ({k[1]})' if not k[1].startswith('common') else k[1][7:], k[0][5:]))

# The linker begins the block of variables without values on a line of the largest alignment any of them asks for. The file does not say where
# that block begins in the game (zeros at the end of the values are not in the file), so the border is laid on the first such line behind
# the file's bytes; the zeros before it are given as values.
BSS_ALIGN = max([p.align for _, p in OCC['.bss']] + [4]); BSS0 = up(DATA_FILE, BSS_ALIGN)
early = [p for _, p in OCC['.bss'] if p.addr < BSS0]; OCC['.bss'] = [(a, p) for a, p in OCC['.bss'] if p.addr >= BSS0]
RANGE['.data'] = (DATA0, BSS0); RANGE['.bss'] = (BSS0, DATA1)
WIDE = [p for p in placed_all() if p.align > 32]      # the linker's file begins its first section elsewhere than Konami's did, by a multiple of 32 bytes only

def plan(placed):
    """names and addresses for one link: -> ({(piece, link number): name}, {name: (address, kind)}, names that had to be split)"""
    own = names_defined(placed); obs = observe(placed, own); names = {}; table = {}; split = collections.Counter(); multi = []
    for n0, by in obs.items():
        if len(by) == 1:
            to, uses = next(iter(by.items())); table[n0] = (to, uses[0][2])
            for p, i, kind in uses: names[(id(p), i)] = n0
            continue
        # one name at several places (a text or number the game keeps more than once): each gets the narrowest name that has one address
        for to, uses in by.items():
            for p, i, kind in uses: multi.append(((id(p), i), (f'{n0}?{p.file}', f'{n0}?{p.file}?{p.func}?{p.addr:x}', f'{n0}?{p.file}?{p.func}?{p.addr:x}?{i}'), to, kind))
        split[n0] += 1
    for lv in range(3):
        seen = collections.defaultdict(set); rest = []
        for k, levels, to, kind in multi: seen[levels[lv]].add(to)
        for k, levels, to, kind in multi:
            if len(seen[levels[lv]]) == 1 or lv == 2: names[k] = levels[lv]; table[levels[lv]] = (to, kind)
            else: rest.append((k, levels, to, kind))
        multi = rest
    for n, a in own.items(): table.setdefault(n, (a, 'own'))
    return names, table, split

def segments(out, placed):
    """one stretch as a row in address order: ('ours', piece) or ('carried', start, end, alignment)"""
    lo, hi = RANGE[out]; row = []; at = lo
    def carried(a, b, nxt):
        if a >= b: return
        if out == '.text':
            e = up(a, 16)       # after a function the linker fills up to the next 16-byte line by itself, where the game has its filler (CC) there
            if row and row[-1][0] == 'ours' and e <= b and set(game(a, e - a)) <= {0xcc}:
                if e < b: row.append(('carried', e, b, 16))
                return
        elif nxt is not None and row and row[-1][0] == 'ours' and up(a, nxt.align) == b and (out == '.bss' or set(game(a, b - a)) <= {0}): return      # data: the room up to the next piece's line, zeros, is the linker's
        row.append(('carried', a, b, 1))
    for p in placed:
        carried(at, p.addr, p); row.append(('ours', p)); at = p.end()
    carried(at, hi, None); return row

def link(tag):
    """-> (the Xbox file's bytes or None, what was said, facts for the count)"""
    placed = placed_all(); names, table, split = plan(placed)
    D = OUT / tag
    if D.exists(): shutil.rmtree(D)
    D.mkdir(parents=True)
    where = []; objs = []                # where: (start, end, object number, section number in it)
    def new(name): objs.append(dict(name=name, sections=[], symbols=[], defined=set())); return objs[-1]
    def add(ob, a, b, **sec): ob['sections'].append(sec); where.append((a, b, len(objs) - 1, len(ob['sections'])))
    def lay(out, name, flags, one):
        """the pieces and the carried stretches of one part, as sections of objects; one: all in one object, else a new object for each file's run of pieces"""
        row = segments(out, [p for _, p in OCC[out]]); cur = new(one) if one else None; curfile = None
        for s in row:
            if s[0] == 'ours':
                p = s[1]
                if not one and (cur is None or p.file != curfile): cur = new(f't{len(objs):04d}.obj'); curfile = p.file
                if out == '.bss': add(cur, p.addr, p.end(), name=name, data=None, size=p.size, flags=flags, align=p.align)
                else: add(cur, p.addr, p.end(), name=name, data=p.data, flags=flags, align=p.align, relocs=[(off, names[(id(p), i)], t) for i, (off, k, t) in enumerate(p.relocs)])
            else:
                _, a, b, al = s
                if cur is None: cur = new(f't{len(objs):04d}.obj')
                if out == '.bss': add(cur, a, b, name=name, data=None, size=b - a, flags=flags, align=al)
                else: g = game(a, b - a); add(cur, a, b, name=name, data=g + bytes(b - a - len(g)), flags=flags, align=al)
        return row
    rows = {'.text': lay('.text', '.text', 0x60000020, None)}
    c = new('carried.obj')              # Microsoft's sections, each one stretch of the owner's bytes; flags chosen so that the linker lays them in the game's order
    for n in ('D3D', 'D3DX', 'XGRPH', 'DSOUND', 'XMV', 'XPP'):
        va, vs, ra, rs, fl = SEC[n]; add(c, va, va + vs, name=n, data=ORIG[ra:ra + rs] + bytes(vs - rs), flags=0xE0000020, align=1)
    rows['.rdata'] = lay('.rdata', '.rdata', 0x40000040, 'rdata.obj'); rows['.data'] = lay('.data', '.data', 0xC0000040, 'data.obj'); rows['.bss'] = lay('.bss', '.bss', 0xC0000080, 'bss.obj')
    c = new('dolby.obj'); va, vs, ra, rs, fl = SEC['DOLBY']; add(c, va, va + vs, name='DOLBY', data=ORIG[ra:ra + rs] + bytes(vs - rs), flags=0x60000040, align=1)
    where.sort(); starts = [w[0] for w in where]
    table['_xbox_entry'] = (X.entry, 'carried'); beyond = 0
    for n, (a, kind) in table.items():
        i = max(bisect.bisect_right(starts, a) - 1, 0)      # the section the address lies in; an address in the linker's filler or past the end counts from the section before
        beyond += not where[i][0] <= a < where[i][1]
        _, _, oi, si = where[i]; objs[oi]['symbols'].append((n, si, a - where[i][0], 2)); objs[oi]['defined'].add(n)
    for ob in objs:
        need = {n for s in ob['sections'] for _, n, _ in s.get('relocs', [])} - ob['defined']
        (D / ob['name']).write_bytes(obj_bytes(ob['sections'], ob['symbols'] + [(n, 0, 0, 2) for n in sorted(need)]))
    (D / 'link.rsp').write_text('\n'.join(['/NOLOGO', '/SUBSYSTEM:XBOX', '/FIXED:NO', '/NODEFAULTLIB', '/INCREMENTAL:NO', '/OPT:NOREF', '/OPT:NOICF', '/ENTRY:xbox_entry', '/MAP:out.map', '/OUT:out.exe'] + [ob['name'] for ob in objs]) + '\n')
    r = subprocess.run([W, LINK, '@link.rsp'], cwd=D, capture_output=True, text=True, errors='replace'); said = (r.stdout + r.stderr).strip()
    if not (D / 'out.exe').exists(): return None, 'the linker made no program: ' + said[:2000], None
    b = (D / 'out.exe').read_bytes(); pe = u(b, 'I', 60)[0]; n = u(b, 'H', pe + 6)[0]; so = pe + 24 + u(b, 'H', pe + 20)[0]; base = u(b, 'I', pe + 52)[0]
    S = collections.OrderedDict()
    for i in range(n):
        nm, vs, va, rs, ro = u(b, '8s4I', so + 40 * i); S[nm.rstrip(b'\0').decode()] = (va, vs, rs, ro)
    K = TEXT0 - S['.text'][0]; notes = []      # Xbox address = the linker's relative address + K
    order = [s for s in S if s != '.reloc']
    if order != ['.text', 'D3D', 'D3DX', 'XGRPH', 'DSOUND', 'XMV', 'XPP', '.rdata', '.data', 'DOLBY']: return None, f'the linker laid the sections in another order: {" ".join(S)}', None
    for nm in order:
        if S[nm][0] + K != SEC[nm][0] or S[nm][1] != SEC[nm][1]: notes.append(f'{nm} stands at {S[nm][0] + K:#x} with {S[nm][1]:#x} bytes, the game has it at {SEC[nm][0]:#x} with {SEC[nm][1]:#x}')
    if notes: return None, 'the layout is not the game\'s: ' + '; '.join(notes), None
    img = {nm: bytearray(b[S[nm][3]:S[nm][3] + min(S[nm][2], S[nm][1])] + bytes(max(0, S[nm][1] - S[nm][2]))) for nm in order}
    # move the program from the linker's address to the Xbox's, with the linker's own table of the places that hold addresses
    delta = (K - base) & 0xffffffff; moved = 0
    rva, rsz = u(b, 'II', pe + 24 + 96 + 8 * 5)
    if rsz:
        rs_va, rs_vs, rs_rs, rs_ro = S['.reloc']; t = b[rs_ro + rva - rs_va:rs_ro + rva - rs_va + rsz]; o = 0
        while o + 8 <= len(t):
            page, size = u(t, 'II', o)
            if not size: break
            for j in range((size - 8) // 2):
                e = u(t, 'H', o + 8 + 2 * j)[0]
                if e >> 12 == 3:
                    a = page + (e & 0xfff); nm = next(q for q in order if S[q][0] <= a < S[q][0] + S[q][1]); q = a - S[nm][0]
                    struct.pack_into('<I', img[nm], q, (u(img[nm], 'I', q)[0] + delta) & 0xffffffff); moved += 1
                elif e >> 12: return None, f'the relocation table has an entry of kind {e >> 12}', None
            o += size
    sections = [dict(name=nm, size=SEC[nm][1], data=bytes(img[nm]), flags=SEC[nm][4]) for nm in order]
    for nm in ('$$XTIMAGE', '.XTLID'):        # two files that the kit puts in after the link: carried whole
        va, vs, ra, rs, fl = SEC[nm]; sections.append(dict(name=nm, size=vs, data=ORIG[ra:ra + rs], flags=fl))
    out, marks, _ = xbewrite.write(sections, xbewrite.carried(ORIG), K + u(b, 'I', pe + 40)[0], SEC['.rdata'][0], X.tls, u(ORIG, 'I', 0x180)[0])
    return out, said, dict(beyond=beyond, rows=rows, names=names, table=table, split=split, moved=moved, objs=len(objs), marks=marks, img=img, placed=placed)

def image_at(F, a, n):             # the linked program's bytes at an Xbox address
    nm = X.where(a); return bytes(F['img'][nm][a - SEC[nm][0]:a - SEC[nm][0] + n])
code0 = [p for _, p in OCC['.text']]
print(f'our pieces of code: {len(code0)} functions of {len({p.file for p in code0})} files, {sum(p.size for p in code0)} bytes; {sum(p.out == ".text" for p in TWINS)} more are identical functions that share a place with one of them'
      + (f'; left out: {", ".join(f"{n} ({w})" for w, n in left.items())}' if left else ''))
if LEFTOUT: print(f'  not taken: {len(LEFTOUT)} functions that are known to differ (tools/xbox/open.txt): {", ".join(LEFTOUT)}')
if NOTYET: print(f'  taken, though tools/xbox/matched.txt does not name them yet: {", ".join(NOTYET)}')
if TIED: print(f'  {len(TIED)} of them are ties, built with meaningless declarations in front of the file (how many: in brackets): ' + ', '.join(TIED))
for why, n in skipped.most_common(): print(f'  not taken: {n} pieces, {why}' + (f' ({len(NOPLACE)} different functions: copies of inline functions that every file carries, and functions without a // XBOX address)' if why == 'no place in the source' else ''))
if not A.code:
    dd = [p for k in ('.rdata', '.data') for _, p in OCC[k]]; bb = [p for _, p in OCC['.bss']]
    print(f'our pieces of data: {len(dd)} with values, {sum(p.size for p in dd)} bytes; {len(bb)} blocks of variables without a value, {sum(p.size for p in bb)} bytes of memory (among them {sum(r == "placed" for r, _ in COMMONS.values())} "common" variables, each a piece of its own); {sum(p.out != ".text" for p in TWINS)} more share a place with one of them')
    for why, n in datastat.most_common():
        if why not in ('placed', 'twin', 'copies'): print(f'  not taken: {n} pieces of data, {why}')
if early: print(f'  not taken: {len(early)} blocks of variables without a value that stand before the border this tool lays ({BSS0:#x})')
if WIDE: print(f'  NOTE: {len(WIDE)} pieces ask for an alignment above 32 bytes; this link can keep that only by chance')
rounds = 0; gone = []
while True:
    rounds += 1
    out, said, F = link(f'link{rounds}')
    if out is None: print(f'LINK {rounds} FAILED: {said}'); sys.exit(1)
    if said: print(f'the linker said: {said[:600]}')
    placed = F['placed']; bad = [p for p in placed if p.data is not None and image_at(F, p.addr, p.size) != game(p.addr, p.size)]
    print(f'link {rounds}: {F["objs"]} objects, {len(F["table"])} names, {F["moved"]} addresses moved to the Xbox\'s place; {len(bad)} of our {len(placed)} pieces come out different from the game')
    if not bad or rounds >= 6: break
    for p in bad[:40 if A.v else 8]:
        d = [i for i, (m, g) in enumerate(zip(image_at(F, p.addr, p.size), game(p.addr, p.size))) if m != g]
        print(f'  DIFFERENT {p.addr:#010x} {p.func} in {p.file} ({p.out}): {len(d)} bytes, first at +{d[0]:#x}')
    gone += bad; B = set(map(id, bad))
    for k in OCC: OCC[k] = [(a, p) for a, p in OCC[k] if id(p) not in B]
OUT.mkdir(parents=True, exist_ok=True); (OUT / 'default.xbe').write_bytes(out)

# ---------------------------------------------------------------- 3. the count
same = out == ORIG; placed = F['placed']; total = len(ORIG)
WRONG += [('it came out different in the link', p.func, p.file) for p in gone]
SECDATA = {}
for p in placed:                   # a link whose name none of our pieces defines gets its address from the owner's program: what stands there must be what our object has under that name
    if p.data is None: continue
    for i, (off, k, t_) in enumerate(p.relocs):
        y = p.obj.symbols[k]
        if (id(p), i) not in F['names'] or F['table'][F['names'][(id(p), i)]][1] != 'read' or y.sec <= 0: continue
        x = next((x for x in p.obj.sections if x.num == y.sec), None)
        if x is None or x.data is None or x.flags & 0x20: continue
        a = F['table'][F['names'][(id(p), i)]][0] - y.value; g = game(a, x.size); open_ = {j for o_, _, _ in x.relocs for j in range(o_, o_ + 4)}
        if any(j not in open_ and (j >= len(g) or x.data[j] != g[j]) for j in range(x.size)): WRONG.append((f'it points at {plain(y.name)[:40]}, but the game has another value there', p.func, p.file))
LIBS = {q[0]: int(q[2], 16) if q[2] != '-' else None for q in (l.split('\t') for l in (R / 'tools/xbox/libnames.txt').read_text().splitlines() if l and l[0] != '#')}      # Microsoft's functions, and where the program has them
OWNNAMES = {y.name for ob in OBJS.values() for y in ob.symbols if y and y.cls == 2 and (y.sec > 0 or y.value)}
for p in placed:                   # a call into Microsoft's library must lead to the function it names: two exchanged calls leave the same bytes
    for i in range(len(p.relocs)):
        n = F['names'].get((id(p), i)); n0 = (n or '').split('?src/')[0]
        if not n or F['table'][n][1] != 'read' or n0.startswith(('??_C', '__real', '__xmm')): continue
        if n0 not in LIBS: n0 in OWNNAMES or p.obj.symbols[p.relocs[i][1]].sec > 0 or WRONG.append((f'it uses {plain(n0)}, which nothing of ours defines and which is no name of Microsoft\'s (tools/xbox/libnames.txt)', p.func, p.file))
        elif LIBS[n0] not in (None, F['table'][n][0]): WRONG.append((f'it calls {plain(n0)}, but the program goes to {F["table"][n][0]:#x} there, and tools/xbox/libnames.txt has that name at {LIBS[n0]:#x}', p.func, p.file))
WRONG = list(dict.fromkeys(WRONG))
kinds = {k: collections.Counter() for k in RANGE}; rows = []
for p in placed:
    k = collections.Counter(F['table'][F['names'][(id(p), i)]][1] for i in range(len(p.relocs)) if (id(p), i) in F['names']); kinds[p.out].update(k)
    rows.append((p.out, f'{p.addr:#010x}', p.size, p.file, p.func, k['own'], k['place'], k['read'], p.how))
(OUT / 'not-taken.tsv').write_text('part\taddress\tbytes\tfile\tname\tbytes_that_differ\tfirst_at\n' + ''.join('\t'.join(map(str, r)) + '\n' for r in sorted(NOT, key=lambda r: r[1]))
                                   + ''.join(f'{p.out}\t{p.addr:#010x}\t{p.size}\t{p.file}\t{p.func}\tdifferent after the link\t\n' for p in gone))
if not A.code: (OUT / 'data-open.tsv').write_text('section\tbytes\talignment\tfile\tnames\tfirst_names\twhy\tplaces_the_names_give\n' + ''.join('\t'.join(map(str, r)) + '\n' for r in sorted(OPEN, key=lambda r: (r[3], r[0]))))
(OUT / 'pieces.tsv').write_text('part\taddress\tbytes\tfile\tname\tlinks_own\tlinks_place\tlinks_read\tplace\n' + ''.join('\t'.join(map(str, r)) + '\n' for r in sorted(rows, key=lambda r: r[1])))
# every stretch of the two data parts that is carried from the owner's file, for whoever looks for what is still not ours
(OUT / 'carried-data.tsv').write_text('part\tfrom\tto\tbytes\n' + ''.join(f'{k}\t{s_[1]:#010x}\t{min(s_[2], RANGE[k][1] if k != ".data" else DATA_FILE):#010x}\t{min(s_[2], DATA_FILE if k == ".data" else s_[2]) - s_[1]}\n' for k in ('.rdata', '.data') for s_ in F['rows'][k] if s_[0] == 'carried' and s_[1] < (DATA_FILE if k == '.data' else s_[2])))
def filler(out, upto=None):
    n = 0; at, hi = RANGE[out]; hi = min(hi, upto or hi)      # .data: up to the end of the file's bytes; the last carried stretch reaches 12 bytes past it, to the border of the memory without values
    for s in F['rows'][out]:
        a, b = (s[1].addr, s[1].end()) if s[0] == 'ours' else (s[1], s[2]); a = min(a, hi); b = min(b, hi); n += a - at; at = b
    return n + hi - at
def links_line(k): return f'{sum(k.values()) * 4} bytes are links the linker filled in: {k["own"] * 4} to names our pieces define, {k["place"] * 4} to functions in carried bytes whose place the source gives, {k["read"] * 4} to names whose address was read from the owner\'s program'
def shaders():                     # tables of our data that hold a vertex shader's machine code: a head word 0x2078 | instructions << 16, then 16 bytes for each instruction
    out = []
    for _, p in OCC['.data']:
        at_ = sorted({y.value for y in syms_of(p.obj, p.sec) if not y.name.startswith(('$', '.'))})
        for v, e in zip(at_, at_[1:] + [p.size]):
            w = u(p.data, 'I', v)[0] if e - v >= 20 else 0
            if w & 0xffff == 0x2078 and e - v >= 4 + 16 * (w >> 16): out.append((p.file, 4 + 16 * (w >> 16)))
    return out
SHADERS = shaders()
pict = {k: sum(p.pict for _, p in OCC[k]) for k in RANGE}; ours = {k: sum(p.size for _, p in OCC[k]) - pict[k] for k in RANGE}; text = SEC['.text'][1]; RANGE['.data'] = (DATA0, DATA_FILE); late = sum(p.size for _, p in OCC['.text'] if p.addr >= GAME_END); gamecode = GAME_END - TEXT0; fill = filler('.text', GAME_END); fill2 = filler('.text') - fill
print()
print(f'work/xbox/link/default.xbe: {len(out)} bytes, SHA-1 {hashlib.sha1(out).hexdigest()}')
print(f'the owner\'s file:           {len(ORIG)} bytes, SHA-1 {hashlib.sha1(ORIG).hexdigest()}')
if not X.right: print(X.wrong)
if same: print('EQUAL in every byte.' if not WRONG else f'EQUAL in every byte, BUT {len(WRONG)} pieces of ours are wrong and not in it: the owner\'s bytes stand in their place.')
else:
    d = [i for i in range(min(len(out), len(ORIG))) if out[i] != ORIG[i]]; print(f'DIFFERENT: {len(d) + abs(len(out) - len(ORIG))} bytes, first at file offset {d[0] if d else min(len(out), len(ORIG)):#x}')
for w, n, f in WRONG[:None if A.v else 40]: print(f'  BUT {n} in {f}: {w}')
if len(WRONG) > 40 and not A.v: print(f'  ... and {len(WRONG) - 40} more (-v names all)')
print(f'Where the bytes of this file come from ({total} bytes):')
print(f'  .text, {text} bytes ({gamecode} the game\'s code; behind it {text - gamecode} of Microsoft\'s library code, with {late} bytes of the game\'s among them: the start and end of sound_engine and player):')
print(f'    from our objects      {ours[".text"]:8} bytes in {len(OCC[".text"])} functions = {100 * ours[".text"] / (gamecode + late):.1f}% of the game\'s code')
print(f'      of these, {links_line(kinds[".text"])}')
print(f'    filler by the linker  {fill + fill2:8} bytes')
print(f'    carried, the game\'s   {gamecode - sum(p.size for _, p in OCC[".text"] if p.addr < GAME_END) - fill:8} bytes: functions that do not match yet, code only the Xbox has, and what stands between')
print(f'    carried, Microsoft\'s  {text - gamecode - late - fill2:8} bytes')
for k in ('.rdata', '.data'):
    size = SEC[k][3]; print(f'  {k}, {size} bytes in the file:')
    print(f'    from our objects      {ours[k]:8} bytes in {len(OCC[k])} pieces = {100 * ours[k] / size:.1f}%' + (f'; of these, {links_line(kinds[k])}' if sum(kinds[k].values()) else ''))
    print(f'    filler by the linker  {filler(k):8} bytes;  carried {size - ours[k] - pict[k] - filler(k):8} bytes' + (' (the kernel table, Microsoft\'s data and the game\'s data we do not place yet)' if k == '.rdata' else f' (Microsoft\'s library data: {DATA_FILE - GAME_DATA_END} behind the game\'s last block at {GAME_DATA_END:#x} and {GAME_DATA0 - DATA0 - sum(p.size for _, p in OCC[".data"] if p.addr < GAME_DATA0)} in front of its first at {GAME_DATA0:#x}; what is more than that is the game\'s: work/xbox/link/carried-data.tsv)'))
    if k == '.data' and SHADERS:
        S_ = [n for f, n in SHADERS if f.endswith('/d3d_vshader.c')]; o_ = [(f, n) for f, n in SHADERS if not f.endswith('/d3d_vshader.c')]
        print(f'    of ours, shader code  {sum(S_) - 4 * len(S_):8} bytes: the {sum((n - 4) // 16 for n in S_)} instructions of {len(S_)} vertex shaders, machine code of the graphics chip that a script wrote out from the program (xbox/src/pc/shaders)'
              + ''.join(f'; {n // 16} more in {f.split("/")[-1]}' for f, n in o_))
    if pict[k]: print(f'    pictures              {pict[k]:8} bytes: game data that is never source (tools/xbox/pictures.tsv), carried inside pieces of ours and not counted as ours')
print(f'  memory without a value behind .data, {DATA1 - DATA_FILE} bytes (not in the file): {ours[".bss"]} bytes are blocks of our objects, placed by the linker')
ms = sum(SEC[n][3] for n in ('D3D', 'D3DX', 'XGRPH', 'DSOUND', 'XMV', 'XPP', 'DOLBY', '.XTLID'))
print(f'  Microsoft\'s sections (D3D, D3DX, XGRPH, DSOUND, XMV, XPP, DOLBY, .XTLID): {ms} bytes carried; the title picture ($$XTIMAGE): {SEC["$$XTIMAGE"][3]} bytes carried')
hk = xbewrite.count(F['marks'], u(ORIG, 'I', 0x108)[0]); print(f'  the headers: {hk.get("rule", 0)} bytes by rule, {hk.get("carried", 0)} carried (signature, certificate, logo and the fields listed in xbewrite.py)')
allours = ours['.text'] + ours['.rdata'] + ours['.data']
shader_ = sum(n - 4 for _, n in SHADERS)
print(f'In all: {allours} bytes of the file come from our objects ({100 * allours / total:.1f}% of the file; {100 * allours / (gamecode + SEC[".rdata"][3] + SEC[".data"][3]):.1f}% of the game\'s code and the two data sections together)' + (f'; {shader_} of them are shader code, without it {allours - shader_} ({100 * (allours - shader_) / total:.1f}% of the file)' if shader_ else '') + '.')
# what the links of kind 'read' point at
rd_ = collections.Counter(); USERS = collections.defaultdict(list); READ = []; CALLABLE = set()      # CALLABLE: names that the objects have as functions
for p in placed:
    for i in range(len(p.relocs)):
        if (id(p), i) in F['names']:
            USERS[F['names'][(id(p), i)]].append(p)
            if p.obj.symbols[p.relocs[i][1]].type == 0x20: CALLABLE.add(F['names'][(id(p), i)])
for n, (a, kind) in F['table'].items():
    if kind == 'read':
        what = 'text' if n.startswith('??_C') else 'number' if n.startswith('__real') else 'function' if n in CALLABLE else 'variable or table'
        where_ = X.where(a) or 'outside the program'; where_ = 'Microsoft\'s code in .text' if where_ == '.text' and a >= GAME_END else where_; rd_[(what, where_)] += 1
        READ.append((what, where_, f'{a:#010x}', n, len(USERS[n]), ' '.join(sorted({f'{p.file}:{p.func.split(" of the file")[0]}' for p in USERS[n]})[:4])))
# every link of every piece of ours, for reached.py: which piece (its address), at which address the link stands, what kind, where the name it goes by stands and
# which number is added to that (an array counted from 1 is addressed one member in front of its beginning, so the sum alone would name its neighbor)
LINKS = []
for p in placed:
    if p.data is None: continue
    for i, (off, k, t) in enumerate(p.relocs):
        if (id(p), i) not in F['names']: continue
        LINKS.append((f'{p.addr:#010x}', f'{p.addr + off:#010x}', f'{F["table"][F["names"][(id(p), i)]][0]:#010x}', u(p.data, 'i', off)[0], 'call' if t == 0x14 else 'address'))
(OUT / 'links.tsv').write_text('piece\tat\tto\tadded\tkind\n' + ''.join('\t'.join(map(str, r)) + '\n' for r in LINKS))
# every variable, table, text and number of our pieces of data: where it stands and up to where (the next name of its section or the section's end)
VARS = []
for p in placed:
    if p.out == '.text': continue
    ys = {}
    for y in syms_of(p.obj, p.sec):
        if not (y.name.startswith('.') and y.name.split('$')[0] in ('.data', '.rdata', '.bss')) and not y.name.startswith('$S'): ys.setdefault(y.value, y)
    at_ = sorted(ys) or [0]
    for v, e in zip(at_, at_[1:] + [p.size]): VARS.append((p.out, f'{p.addr + v:#010x}', e - v, p.file, ys[v].name if v in ys else p.func))
(OUT / 'variables.tsv').write_text('part\taddress\tbytes\tfile\tname\n' + ''.join('\t'.join(map(str, r)) + '\n' for r in sorted(VARS, key=lambda r: r[1])))
(OUT / 'read-names.tsv').write_text('kind\tstands_in\taddress\tname\tpieces_that_point_at_it\tthe_first_of_them\n' + ''.join('\t'.join(map(str, r)) + '\n' for r in sorted(READ, key=lambda r: (r[1], r[2]))))
print(f'names whose address was read from the owner\'s program ({sum(rd_.values())}): ' + ', '.join(f'{n} {w} in {s_}' for (w, s_), n in sorted(rd_.items(), key=lambda t: -t[1])))
if F['beyond']: print(f'{F["beyond"]} names stand in filler or past a section\'s end; they were given their place counted from the section before')
if F['split']: print(f'names that stand at more than one address and got a name per file or per use: {len(F["split"])}, for example ' + ', '.join(list(F['split'])[:4]))
if gone: print(f'{len(gone)} pieces came out different in the link and were carried instead: ' + ', '.join(f'{p.func} ({p.file}, {p.out})' for p in gone[:12]) + (' ...' if len(gone) > 12 else ''))
if A.rooms:
    if not same or WRONG or not GAPS or OTHER or not X.right: print('--rooms: not written, because something is wrong or this is a copy or a part of the tree')
    else:
        ROOMLIST.write_text('# Where the Xbox program has the block of variables of each file, and how large it is: .data and .rdata with values, .bss without; `common x`: the variable x of a C file, neither static\n# nor written with =, which the linker places by itself. Made by tools/xbox/link/final.py --rooms, which compares it in every other run; tools/xbox/link/own.py reads it too.\n# file\tpart\taddress\tbytes\n'
                            + ''.join(f'{f}\t{k}\t{a:#010x}\t{n}\n' for (f, k), (a, n) in sorted(ROOMS.items()))); print(f'tools/xbox/rooms.tsv: {len(ROOMS)} blocks')
sys.exit(0 if same and not WRONG and X.right else 1)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
