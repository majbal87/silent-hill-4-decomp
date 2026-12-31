"""Write an Xbox program with OUR functions in it, also where their bytes are not the original's: to play a change, or the functions that are still open.
link/final.py cannot do that: it puts the owner's bytes in the place of whatever differs. (link/free.py can too, and without the bounds named here: it links the whole game anew. This tool changes as
little as it can: all else stays the owner's, byte for byte.) This tool goes the other way. It takes the owner's default.xbe, builds the source, and
puts every function whose code differs from the program's into the original's place, linked to the program's addresses. With xbox/ as it stands these are the open functions
(tools/xbox/open.txt): today none, so the file it makes is the owner's again; with a change in xbox/ or in a copy of it (SH4_XBOX_TREE=<folder with src and include>, built with its own headers) the changed ones too.
Where a function or variable stands, and how much room it has, comes from the lists in tools/xbox (places.tsv, matched.txt, open.txt, generated.tsv, rooms.tsv) and never from the changed
source or from the judge's last run. (A function of Microsoft's that nothing in the finished tree uses: the address beside its declaration in xbox/include.) So the same source gives the same file, whatever was run between, and nothing is written behind the room of a function that it names.
What it cannot take over, it names (NOT IN IT, with the reason) and ends with 1; the original's stays in its place:
  function   longer than its room (up to the next function's place: 0 to 15 bytes more than the original). At a place that it shares with others, unless every one of them becomes the
             same: the linker made identical functions one, so changing one changes all that stand there. Gone from the source, or its // XBOX line is, or that line has another address.
             A new one that no function with a place has inside it. (A function with another name or in another file is the same one, if its line went with it and the old one is gone)
  what goes  a changed function that calls a changed one which stays out, or is called by one, stays out too, whatever kept the other out (also: its file was not given). The compiler
  with it    chooses anew with each change in which registers the functions of a file hand over their values, and which registers they leave alone, so ours and the original's do not fit
             each other. That holds inside a file also through functions between the two that do not change. (Whether this very pair would still have fitted is not looked at.) The same
             for a changed function that uses a table with changed values, and for one that a table leads to which is another in the source. Two that both go in fit, and so does
             everything that is the same in both programs
  number     a number that a function uses and that the program does not have (13.0f * 1.2f gives a new one; `x += x * 0.2f` uses one that it has)
  text       a text that the program does not have
  variable   a new one, one that is gone, or one of another size. A function that uses a new or larger one stays out too
  table      changed values of variables are compared with the program and named, never put in
  header     with file names: a header that is not the finished tree's and that other files read too. What it changes in them is not looked at, but for the functions
             that call one which is put in, or are called by it: run the tool without file names
It looks at the functions and at the variables of every file it is given, also of files without a function.
What it does not see: that two functions which do not call each other mean the same by what they share: a structure's fields in another order, another meaning of a number in it, a
function that is called by an address kept in a variable. If one of two such functions stays out, the other can still go in: look at what is named before you play.
What it does not see either: a change that changes no byte. So it also says which functions of the files the program does not have at all (tools/xbox/not-in-program.tsv).
The signature is the original's and does not fit a changed file: emulators and modified consoles do not ask.
Usage: python3 -I tools/xbox/link/own.py [file.c ...] [-o out.xbe] [-b base.xbe]      Without files: the whole tree (some minutes the first time).
       -o   another file than work/xbox/link/own.xbe. In the project only below work/ and build/, never into original/, and never over a file that is no Xbox program
       -b   into this file and not into the owner's (one made by this tool before). A function that is the original's again is put back there (`back`); what the file holds
            at places that belong to none of the files given stays and is named (`stays`), and what is NOT IN IT stays as that file has it (`OLDER`, if that is a version of ours). Whether the functions of that file fit each other
            is not looked at: one made by an older version of this tool can hold two that do not
Writes work/xbox/link/own.xbe. The result is Konami's program for the most part: it stays on this computer.
Exit status: 0 everything that differs is in it. 1 something is not. 2 nothing was made."""
import sys, os
if os.name == 'nt' and __name__ == '__main__' and not hasattr(sys, 'sh4_windows'): import subprocess, pathlib; sys.exit(subprocess.run([sys.executable, '-I', pathlib.Path(__file__).resolve().parents[3] / 'tools/windows.py', *sys.argv]).returncode)   # on Windows: through tools/windows.py
import sys, os, re, struct, hashlib, pathlib, bisect, collections, argparse, concurrent.futures as cf
R = pathlib.Path(__file__).resolve().parent.parent.parent.parent
for p in ('tools/xbox', 'tools/link', 'tools/xbox/link', 'tools/xbox/behave'): sys.path.insert(0, str(R / p))
if any(a in ('-h', '--help') for a in sys.argv[1:]): print(__doc__); sys.exit(0)
import ours, xbewrite, known, ctext
from xbe import Xbe, DEFAULT
from coff import plain
u = lambda b, f, o=0: struct.unpack_from('<' + f, b, o)
def stop(why): print(why + '\nNothing was made.', file=sys.stderr); sys.exit(2)
ap = argparse.ArgumentParser(prog='own.py', usage='python3 -I tools/xbox/link/own.py [file.c ...] [-o out.xbe] [-b base.xbe]      (-h: what it does)', add_help=False, allow_abbrev=False)
ap.add_argument('files', nargs='*'); ap.add_argument('-o'); ap.add_argument('-b'); A = ap.parse_intermixed_args()
TREE = (R / os.environ.get('SH4_XBOX_TREE', 'xbox')).resolve()
if not (TREE / 'src').is_dir() or not (TREE / 'include').is_dir() or R not in TREE.parents: stop(f'{TREE}: a tree is a folder in this project with src and include in it')
P = known.Places()
if not P.rows: stop('tools/xbox/places.tsv is not there or empty: git checkout tools/xbox/places.tsv brings it back')
def output(p):                     # where may the result go? The owner's file is what every proof rests on, and a source file is gone when a program is written over it
    q = p.resolve()
    if q.is_dir(): stop(f'-o {p}: that is a folder')
    if q.exists() and q.samefile(DEFAULT) or any(d.exists() and d.samefile(R / 'original') for d in q.parents): stop(f'-o {p}: the folder of the original game is not written to')
    if R in q.parents and q.relative_to(R).parts[0] not in ('work', 'build'): stop(f'-o {p}: in the project the result goes below work/ or build/ only, which git leaves alone')
    if TREE in q.parents: stop(f'-o {p}: that is in the source tree')
    if q.exists() and q.open('rb').read(4) != b'XBEH': stop(f'-o {p}: that file is there and is no Xbox program')
    return p
out = output(pathlib.Path(A.o)) if A.o is not None else R / 'work/xbox/link/own.xbe'
base = pathlib.Path(A.b) if A.b is not None else None
if base and not base.is_file(): stop(f'-b {base}: there is no such file')
if not DEFAULT.is_file(): stop(f'{DEFAULT} is not there: xbox/README.md, "Set it up"')
X = Xbe(); D = bytearray(base.read_bytes() if base else X.b); BASE = X.base; GAME_END = 0x172251; TEXT_END = X.text[0] + next(vs for nm, va, vs, ra, rs, fl in X.sec if nm == '.text')      # from GAME_END on Microsoft's code
if not X.right: stop(X.wrong)
def off(addr):                     # a place in memory -> its place in the file
    for nm, va, vs, ra, rs, fl in X.sec:
        if va <= addr < va + rs: return ra + addr - va
    raise SystemExit(f'{addr:#x} is not in the file')
_flat = []
def flat():                        # the program as it lies in memory from 0x10000 on, as far as the file has bytes
    if not _flat:
        end = max(va + rs for _, va, vs, ra, rs, fl in X.sec); m = bytearray(end - 0x10000)
        for _, va, vs, ra, rs, fl in X.sec: m[va - 0x10000:va - 0x10000 + rs] = X.b[ra:ra + rs]
        _flat.append(bytes(m))
    return _flat[0]
class Image:                       # what ours.Linker writes to: a scratch memory; the finished code is copied into the file afterwards
    def __init__(s): s.mem = {}; s.base = {'img': type('V', (), {'view': memoryview(flat())})}
    def w(s, at, b): s.mem.update({at + i: v for i, v in enumerate(b)})
    def w32(s, at, v): s.w(at, struct.pack('<I', v & 0xffffffff))
    def r(s, at, n): return bytes(s.mem[at + i] for i in range(n))

# ---- what the project knows of the program, whatever the tree looks like: the places of functions, and who stands at each; the room of each; the blocks of variables
lines_of = lambda f: [l.split() for l in (R / 'tools/xbox' / f).read_text().splitlines() if l.startswith('0x')]
PLACES = sorted({r.address for r in P.rows if r.kind != 'name'} | {int(q[0], 16) for f in ('matched.txt', 'open.txt', 'generated.tsv') for q in lines_of(f)})
SIZE = {}; [SIZE.__setitem__(r.address, max(r.bytes, SIZE.get(r.address, 0))) for r in P.rows if r.kind != 'name']
def room(a0):                      # up to the next function's place, and never further than the 16-byte line behind the original's last byte
    i = bisect.bisect_right(PLACES, a0); end = min(PLACES[i] if i < len(PLACES) else TEXT_END, GAME_END if a0 < GAME_END else a0 + 16)
    return min(end, max(a0 + SIZE.get(a0, 0) + 15 & ~15, a0 + 1)) - a0
if len(D) != len(X.b) or D[:4] != b'XBEH': stop(f'-b {base}: not a program made by this tool')
S = xbewrite.sections_of(bytes(X.b)); SUMS = u(X.b, 'I', 0x120)[0] - BASE
FREE = bytearray(len(X.b))         # which bytes of the file may ever be other than the original's: the rooms of functions, and the sections' checksums
for i in range(len(S)): FREE[SUMS + 0x38 * i + 36:SUMS + 0x38 * i + 56] = b'\1' * 20
for a0 in PLACES: FREE[off(a0):off(a0) + room(a0)] = b'\1' * room(a0)
def outside(d):                    # the first byte that is the original's by right and is not
    return next((i for i in range(0, len(d), 4096) if d[i:i + 4096] != X.b[i:i + 4096] and any(x != y and not f for x, y, f in zip(d[i:i + 4096], X.b[i:i + 4096], FREE[i:i + 4096]))), None)
if base and outside(D) is not None: stop(f'-b {base}: not a program made by this tool: it differs from yours outside of the functions, first near {outside(D):#x}')
ROOMS = {}                         # (file, part) -> (address, bytes): tools/xbox/rooms.tsv, made by link/final.py --rooms
for l in (R / 'tools/xbox/rooms.tsv').read_text().splitlines():
    if l.startswith('xbox/'): q = l.split('\t'); ROOMS[(q[0], q[1])] = (int(q[2], 16), int(q[3]))
COMMON = {k[7:]: v for (f, k), v in ROOMS.items() if k.startswith('common ')}
PICTURES = [(int(q[0], 16), int(q[0], 16) + int(q[1], 0)) for q in (l.split('\t') for l in (R / 'tools/xbox/pictures.tsv').read_text().splitlines()) if q[0].startswith('0x')]
ABSENT = {(q[0], q[1]): q[2] for q in (l.split('\t') for l in (R / 'tools/xbox/not-in-program.tsv').read_text().splitlines()) if q[0].startswith('xbox/')}      # functions that the program does not have -> what kind
RDATA = next((va, va + rs) for nm, va, vs, ra, rs, fl in X.sec if nm == '.rdata'); KERNEL = X.thunk
while X.u32(KERNEL): KERNEL += 4
KERNEL += 4                        # the end of the kernel table, at the start of .rdata: the console writes addresses over it when it loads the program, so no number and no text of ours may be found in it
def finds(d, step=1):              # every place in .rdata where the program has these bytes
    f = flat(); p = f.find(d, KERNEL - 0x10000, RDATA[1] - 0x10000)
    while p >= 0:
        if p % step == 0: yield p + 0x10000
        p = f.find(d, p + 1, RDATA[1] - 0x10000)
def variable(y): return y.type != 0x20 and y.cls in (2, 3) and not y.name.startswith(('$', '.', '??_', '__real', '__xmm'))

# ---- the tree: which function stands at which place? The // XBOX lines say it, and the list says whether they are right
SRC = sorted([*(TREE / 'src').rglob('*.c'), *(TREE / 'src').rglob('*.cpp')]); relof = lambda f: 'xbox/' + f.relative_to(TREE).as_posix(); TEXT = {relof(f): f.read_text(errors='replace') for f in SRC}
files = []
for f in A.files:
    q = pathlib.Path(f).resolve()
    if q not in SRC: stop(f'{f}: no .c or .cpp file of the tree {TREE}')
    if q not in files: files.append(q)
files = files or SRC; GIVEN = {relof(f) for f in files}
LINE = re.compile(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\('); _split = {}
def split(rel): return _split.get(rel) or _split.setdefault(rel, ctext.split(TEXT[rel]))
def has(rel, fn): return rel in TEXT and (any(x.name == fn for x in split(rel)[0]) or (rel, fn) in COMPILER)
LISTED = {(r.file, r.name): r.address for r in P.rows if r.how == 'line'}; COMPILER = {(r.file, r.name): r.address for r in P.rows if r.how == 'compiler'}      # COMPILER: functions the compiler writes by itself, without a text
AT = {}; PUBLIC = {}; REFUSED = {}; MOVED = {}; pending = []      # AT: (file, function) -> its place; MOVED: the same function under its old name or in its old file
for rel, T in TEXT.items():
    for a_, q, fn in LINE.findall(T):
        a0 = int(a_, 16); AT.setdefault((rel, fn), a0) if LISTED.get((rel, fn)) == a0 else pending.append((rel, fn, a0)); re.search(r'\bstatic\b', q) or PUBLIC.setdefault(fn, []).append((rel, fn))
AT.update({k: a0 for k, a0 in COMPILER.items() if k[0] in TEXT}); lost = {k: a0 for k, a0 in LISTED.items() if k not in AT}
for rel, fn, a0 in sorted(pending, key=lambda x: (x[2], (x[0], x[1]) not in LISTED, not any(n == x[1] for f, n in lost))):
    here = [k for k, a_ in lost.items() if a_ == a0 and k not in MOVED]; old = next((k for k in here if k[1] == fn), None) or next((k for k in here if k[0] == rel), here[0] if here else None)
    if (rel, fn) in LISTED: REFUSED[(rel, fn)] = f'its // XBOX line says {a0:#x}, but the program has it at {LISTED[(rel, fn)]:#x}'
    elif (rel, fn) in P.fn and P.fn[(rel, fn)].address == a0: AT[(rel, fn)] = a0      # one that had no line and has got the right one
    elif a0 not in P.at: REFUSED[(rel, fn)] = f'its // XBOX line says {a0:#x}, but the program has no function there that is known (tools/xbox/places.tsv)'
    elif old is None: REFUSED[(rel, fn)] = f'its // XBOX line says {a0:#x}, where the program has ' + ', '.join(sorted({n for f, n in P.at[a0]}))
    elif has(*old): REFUSED[(rel, fn)] = f'it stands under the // XBOX line of {old[1]} ({old[0][5:]}), which is still there without one'
    else: AT[(rel, fn)] = a0; MOVED[old] = (rel, fn)
NEWNAME = {v: k for k, v in MOVED.items()}
for k, r in P.fn.items():          # functions without a line, at the place where matching code calls them; what has lost its line stays where the original is
    if r.kind != 'gone': AT.setdefault(k, r.address)
def place_of(rel, fn, static):     # the program's address of a function that code or a table in the file rel names
    if (rel, fn) in AT and (rel, fn) not in MOVED: return AT[(rel, fn)]
    if static: return None
    return next((AT[k] for k in PUBLIC.get(fn, []) if k in AT), None) or P.pub.get(fn) or P.syms.get(fn)
def owners(a0):                    # who stands at a place: (file, function); a header's inline function once, whatever number of files has a copy
    L = {}
    for (f, n), r in P.at.get(a0, {}).items():
        if r.kind == 'gone': continue
        k = MOVED.get((f, n), (f, n)); L.setdefault(('a header', n) if r.kind == 'inline' else k, []).append(k)
    return L
LIB = {}; [LIB.setdefault(v[0], a_) for a_, v in ours.library().items()]      # Microsoft's functions, by the addresses beside their declarations
ours._names.update(lines={}, glob={}, syms=P.syms, at={}, seen=P.seen)

class Link(ours.Linker):
    """the linker of the behaviour tests, but strict: nothing gets a place of our own"""
    lay = {}                       # section number -> (the block's place in the program or None, from which offset on it no longer fits)
    def where(s, z, t, fn, add=0):
        n = ours.base_name(z.name)
        if z.name.startswith(('__real@', '__xmm@')):      # a number: the program must have it, there is no room for one of ours
            d = bytes.fromhex(re.search(r'@([0-9a-f]+)$', z.name)[1])[::-1]; L = list(finds(d, 16 if len(d) == 16 else 4))
            if not L: raise ours.NoAddress(f'the program does not have the number {struct.unpack("<f" if len(d) == 4 else "<d", d[:8])[0]}')
            return next((q for q in L if struct.pack('<I', q) in s.orig), L[0])      # the program has some numbers twice: the one the original function names, if it names one
        if z.name.startswith('??_C'):
            x = s.o.sections[z.sec - 1]; d = x.data[z.value:]; L = list(finds(d))
            if not L: raise ours.NoAddress(f'the program does not have the text {d.rstrip(bytes(1)).decode("latin1")!r}')
            return next((q for q in L if struct.pack('<I', q) in s.orig), next((q for q in L if flat()[q - 0x10001] == 0), L[0]))
        if variable(z) and (z.sec > 0 or z.value or n not in LIB): return s.var(z, n)
        here = {y.name for y in s.o.symbols if y and y.type == 0x20 and y.sec > 0 and plain(y.name) == plain(z.name)}
        if len(here) > 1: raise ours.NoAddress(f'{plain(z.name)} is the name of {len(here)} functions of this file: which one stands in the program is not known')
        if z.sec > 0 and z.type == 0x20 and s.o.sections[z.sec - 1].sel != 2 and (s.rel, plain(z.name)) not in AT: raise ours.NoAddress(f'{plain(z.name)} is a function without a known place in the program: it is new in this file')
        p = place_of(s.rel, plain(z.name), z.cls == 3) or z.cls != 3 and z.sec <= 0 and (P.syms.get(n) or LIB.get(n))
        if not p: raise ours.NoAddress(f'{plain(z.name)} is a function without a known place in the program')
        return p
    def var(s, z, n):
        at = s.known(z)
        if z.sec <= 0:             # another file's, or a "common" one of this file
            if n in GROWN: raise ours.NoAddress(GROWN[n])
            if at is None: at = (COMMON.get(n) or (None,))[0]
            if at is None: raise ours.NoAddress(f'the variable {n} has no place in the program that is known')
            if z.value and n in COMMON and z.value > COMMON[n][1]: raise ours.NoAddress(f'the variable {n} is {z.value} bytes here and has room for {COMMON[n][1]}')
            return at
        b, fits = s.lay.get(z.sec, (None, 0)); Y = sorted({y.value for y in s.o.symbols if y and y.sec == z.sec and variable(y)}); size = next((v for v in Y if v > z.value), s.o.sections[z.sec - 1].size) - z.value
        if at is None:
            if b is None or z.value >= fits: raise ours.NoAddress(f'the variable {n} has no place in the program: it is new, or a new one stands in front of it')
            at = b + z.value
        # does it run into the next one? Its room ends where the next variable whose place is known stands, or with the file's block
        ends = [q for q in (s.known(y) for y in s.o.symbols if y and y.sec == z.sec and variable(y)) if q is not None and q > at]; r = ROOMS.get((s.rel, s.o.sections[z.sec - 1].name))
        if r and r[0] <= at < r[0] + r[1]: ends.append(r[0] + r[1])
        if ends and at + size > min(ends): raise ours.NoAddress(f'the variable {n} is {size} bytes here and has room for {min(ends) - at}')
        return at
    def known(s, y): n = ours.base_name(y.name); return P.syms.get(f'{s.rel} {n}' if y.cls == 3 else n)
    def load(s, fn):               # a second function of ours would need a place of its own
        if s.done and fn != s.first: raise ours.NoAddress(f'{fn} is a function without a known place in the program')
        return super().load(fn)

bname = base and (base.resolve().relative_to(R) if R in base.resolve().parents else base.name); GROWN = {}; done = []; bad = []; back = []; kept = [];      # GROWN: variables of the files given that other files see, and that are new or have no room any more -> why
same = blocks = 0; told = set(); older = []; TABLES = {}; CODE = {}; SITES = {}      # TABLES: file -> [(from, to, name, as in the program?, [(place, name) it points at])]; SITES: (file, function) -> [(place, called?, name)]
def no(what, rel, why):
    if (what, rel, why) not in told: told.add((what, rel, why)); bad.append((what, rel, why))
def look_at_variables(obj, rel, no):
    """compares the file's variables with the program's: names what is new, gone, larger or changed. -> for Link.lay"""
    global blocks
    lay = {}; m = Link(Image(), obj, rel); m.first = None; TABLES[rel] = []; parts = {x.name for x in obj.sections if x.name in ('.data', '.rdata', '.bss') and not x.sel and x.size}; mine = {plain(y.name): y for y in obj.symbols if y and y.sec == 0 and y.cls == 2 and y.value and y.type != 0x20}
    all_ = {ours.base_name(y.name) for y in obj.symbols if y and variable(y)}; now = {ROOMS[(rel, x.name)][0] + y.value for y in obj.symbols if y and y.sec > 0 and variable(y) for x in [obj.sections[y.sec - 1]] if (rel, x.name) in ROOMS and not x.sel}
    for k, a_ in P.syms.items():   # those that the file keeps to itself and that code points at. With another name at the same place it is the same variable
        if k.startswith(rel + ' ') and (rel, k[len(rel) + 1:]) not in P.fn and k[len(rel) + 1:] not in all_ and a_ not in now: no(k[len(rel) + 1:], rel, 'it is gone from the source, or is not private to this file any more: the program keeps its own')
    for (f, k), (a_, n_) in ROOMS.items():
        if f != rel: continue
        if k.startswith('common ') and k[7:] not in mine: no(k[7:], rel, f'the program has it as a variable without a value that other files see ({n_} bytes): it is gone here, or it is `static` or has a value now')
        elif not k.startswith('common ') and k not in parts: no(f'the variables ({k})', rel, f'the program has {n_} bytes of them from this file, and here is none (any more, or of this kind)')
    for x in obj.sections:
        if x.name not in ('.data', '.rdata', '.bss') or x.sel or not x.size: continue
        Y = sorted((y for y in obj.symbols if y and y.sec == x.num and variable(y)), key=lambda y: y.value); r = ROOMS.get((rel, x.name)); blocks += 1; nm = lambda y: plain(y.name)
        if r is None: lay[x.num] = (None, 0); [no(nm(y), rel, f'a new variable, or one of a new kind: the program has no variables of this kind ({x.name}) from this file') for y in Y]; continue
        off_ = [y for y in Y if m.known(y) not in (None, r[0] + y.value)]; fits = off_[0].value if off_ else x.size if x.size == r[1] else None
        if fits != x.size:         # something is new, gone or of another size: between the last variable that fits and the first that does not
            good = [y for y in Y if m.known(y) == r[0] + y.value and (fits is None or y.value < fits)]; v0 = good[-1].value if good else -1
            L = [y for y in Y if y.value > v0 and (fits is None or y.value < fits) and m.known(y) is None]; fits = v0 + 1
            if x.data:             # those that still have the program's values stand where they were: the first that has not is the one
                links = {o + i for o, _, _ in x.relocs for i in range(4)}; V = sorted({y.value for y in Y}); end = lambda y: next((v for v in V if v > y.value), x.size)
                while L and all(i in links or x.data[i] == q for i, q in enumerate(X.rd(r[0] + L[0].value, end(L[0]) - L[0].value), L[0].value)): fits = end(L.pop(0))
                L = L[:1]
            no(', '.join(map(nm, L[:6])) + (' ...' if len(L) > 6 else '') if L else nm(good[-1]) if good else nm(Y[0]), rel, f'a variable that is new, gone, of another size or at another place{" is among these" if len(L) > 1 else ""}: the file\'s variables ({x.name}) take {x.size} bytes here, {r[1]} in the program')
        lay[x.num] = (r[0], fits)
    m.lay = lay
    for y in obj.symbols:
        if y and y.cls == 2 and variable(y) and (y.sec > 0 and y.sec in lay or not y.sec and y.value):
            try: m.var(y, ours.base_name(y.name))
            except ours.NoAddress as e: GROWN.setdefault(ours.base_name(y.name), str(e))
    for n_, y in mine.items():
        if y.value != COMMON.get(n_, (0, 0))[1]: no(n_, rel, f'a variable of {y.value} bytes, the program has ' + (f'{COMMON[n_][1]}' if n_ in COMMON else 'none of this name: it is new'))
    for x in obj.sections:
        if x.num not in lay or x.data is None or lay[x.num][0] is None: continue
        Y = sorted((y for y in obj.symbols if y and y.sec == x.num and variable(y)), key=lambda y: y.value); V = sorted({y.value for y in Y}); links = {o + i for o, _, _ in x.relocs for i in range(4)}
        for y in Y:
            size = next((v for v in V if v > y.value), x.size) - y.value; at = m.known(y); at = lay[x.num][0] + y.value if at is None and y.value < lay[x.num][1] else at
            if at is None: continue                          # named above
            g = X.rd(at, size); wrong = []; to = []; pic = {i - at for lo, hi in PICTURES for i in range(max(lo, at), min(hi, at + size))}
            n_ = sum(x.data[y.value + i] != g[i] for i in range(size) if y.value + i not in links and (i not in pic or x.data[y.value + i]))      # of a picture the source has the first letters only
            if n_: wrong.append(f'{n_} of its {size} bytes are not the program\'s')
            for o, k, t in x.relocs:
                if not y.value <= o < y.value + size: continue
                z = obj.symbols[k]; have = u(g, 'I', o - y.value)[0]; add = u(x.data, 'i', o)[0]
                if z.name.startswith('??_C'):
                    d = obj.sections[z.sec - 1].data[z.value:]
                    if X.rd(have, len(d)) != d: wrong.append(f'its text {d.rstrip(bytes(1)).decode("latin1")!r} is not the program\'s')
                    continue
                try:
                    to.append((m.where(z, t, plain(y.name), add), plain(z.name)))
                    if (to[-1][0] + add) & 0xffffffff != have: wrong.append(f'it leads to {plain(z.name)}, the program\'s elsewhere')
                except ours.NoAddress as e: wrong.append(str(e))
            TABLES[rel].append((at, at + size, plain(y.name), not wrong, to))
            if wrong: no(plain(y.name), rel, 'changed values are not put in: ' + '; '.join(wrong[:3]) + (f' and {len(wrong) - 3} more' if len(wrong) > 3 else ''))
    return lay

def build(f):
    try: return ours.compile_file(f, tree=TREE)
    except SystemExit as e: return str(e)
with cf.ThreadPoolExecutor(4) as ex: built = list(ex.map(build, files))
for o in built:
    if isinstance(o, str): stop(o)
OBJ = {}                           # file -> (object, its variables' places)
for f, obj in zip(files, built): OBJ[relof(f)] = (obj, look_at_variables(obj, relof(f), no))
def load(rels):                    # files that were not given, but one of their functions stands at the same place as a changed one, or calls it, or is called by it
    global blocks
    rels = sorted({f for f in rels if f not in OBJ}); n = blocks
    with cf.ThreadPoolExecutor(4) as ex: L = list(ex.map(lambda f: build(TREE / f[5:]) if f in TEXT else f'{f} is gone', rels))
    for f, o in zip(rels, L): OBJ[f] = (o, None if isinstance(o, str) else look_at_variables(o, f, lambda *a: None))
    blocks = n
def code_of(rel, fn, a0):
    """our function, linked for its place -> its bytes, or the reason (a text) why it cannot stand there"""
    if (rel, fn, a0) not in CODE: CODE[(rel, fn, a0)] = _code_of(rel, fn, a0)
    return CODE[(rel, fn, a0)]
def _code_of(rel, fn, a0):
    if (rel, fn) in REFUSED: return REFUSED[(rel, fn)]
    load([rel])
    if isinstance(OBJ[rel][0], str): return OBJ[rel][0]
    obj, lay = OBJ[rel]; m = Image(); lk = Link(m, obj, rel, at=a0); lk.lay = lay; lk.first = fn; lk.orig = X.rd(a0, room(a0))
    twins = {y.name for y in obj.symbols if y and y.type == 0x20 and y.sec > 0 and plain(y.name) == fn}
    if len(twins) > 1: return f'the file has {len(twins)} functions of this name with other parameters: which one belongs to the place is not known'
    if lk.sec_of(fn)[0] is None: return 'its text makes no code: nothing calls it (any more), so the compiler dropped it' if has(rel, fn) else 'it is gone from the source: the original stays in the program'
    try: at, n = lk.load(fn); SITES[(rel, fn)] = [(to, t == 0x14, plain(z)) for _, t, to, z, _ in lk.sites if not z.startswith(('__real@', '__xmm@', '??_C'))]; return m.r(at, n)
    except ours.NoAddress as e: return str(e)
def original(a0, code): r = room(a0); return code == X.rd(a0, len(code)) and not X.rd(a0, r)[len(code):].strip(b'\xcc\0' if a0 >= GAME_END else b'\xcc')

# ---- the functions of the files given, place by place
WAS = {}                           # place -> the bytes that stood there before this run put others in
TODO = collections.defaultdict(dict)      # place -> {owner: (file, function)}
for f, obj in zip(files, built):
    rel = relof(f); T = TEXT[rel]
    for q in re.finditer(r'(?m)^[ \t]*//\s*XBOX (0x[0-9a-fA-F]+)', T):
        if not LINE.match(T, T.index('//', q.start())): no(f'the function at {q[1]}', rel, 'no function stands directly under its // XBOX line')
    for (f_, fn), why in REFUSED.items():
        if f_ == rel: no(fn, rel, why)
    for (f_, fn), a0 in LISTED.items():
        if f_ != rel or (rel, fn) in REFUSED: continue
        if (rel, fn) in MOVED:
            if MOVED[(rel, fn)][0] not in GIVEN: no(fn, rel, f'it stands in {MOVED[(rel, fn)][0]} now, which was not given')
        elif (rel, fn) in lost: no(fn, rel, 'its // XBOX line is gone or not directly above it: the original stays in the program' if has(rel, fn) else 'it is gone from the source: the original stays in the program')
    here = {plain(y.name) for y in obj.symbols if y and y.type == 0x20 and y.sec > 0}      # copies of headers' inline functions among them: only those of the list, for a file can have one that the linker did not take
    mine = {fn: a0 for (f_, fn), a0 in AT.items() if f_ == rel and (rel, fn) not in REFUSED and (rel, fn) not in lost}
    for fn, a0 in mine.items():
        r = P.fn.get((rel, fn)); inline = r.kind == 'inline' if r else fn not in {x.name for x in split(rel)[0]} and (rel, fn) not in COMPILER
        if fn not in here and inline: continue      # the header has it, and this file needs no copy now
        TODO[a0][('a header', fn) if inline else (rel, fn)] = (rel, fn)
    fs, outside_, mac = split(rel); B = collections.defaultdict(list); [B[x.name].append(x.body) for x in fs]
    for fn in ctext.idle(B, outside_, mac, set(mine) | {n for f_, n in lost if f_ == rel} | {n for f_, n in REFUSED if f_ == rel})[0]:
        if (rel, fn) not in ABSENT and (rel, fn) not in P.inside: no(fn, rel, 'a new function: nothing that has a place uses it, and there is no room for it')
    led = {plain(obj.symbols[k].name) for x in obj.sections if not x.name.startswith('.debug') for _, k, _ in x.relocs}; quiet_ = ctext.quiet(T)      # a function named like some variable: the words of the text do not show that nothing calls it
    for y in obj.symbols:
        if y and y.type == 0x20 and y.cls == 2 and y.sec > 0 and obj.sections[y.sec - 1].sel != 2:
            n_ = plain(y.name); k_ = (rel, n_)
            if k_ not in AT and k_ not in REFUSED and k_ not in lost and k_ not in ABSENT and k_ not in P.inside and n_ not in led and len(re.findall(rf'\b{re.escape(n_.split("::")[-1])}\s*\(', quiet_)) < 2: no(n_, rel, 'a new function: nothing that has a place uses it, and there is no room for it')
for a0 in sorted(TODO):
    O = owners(a0); res = {}; r = room(a0); o = off(a0); orig = X.rd(a0, r); O.update({k: [v] for k, v in TODO[a0].items() if k not in O})
    for k, (rel, fn) in TODO[a0].items(): res[k] = code_of(rel, fn, a0)
    if all(isinstance(c, bytes) and original(a0, c) for c in res.values()):
        same += len(res)
        if D[o:o + r] != orig: WAS[a0] = bytes(D[o:o + r]); D[o:o + r] = orig; back.append((a0, res))
        continue
    others = [k for k in O if k not in res]; new = next((c for c in res.values() if isinstance(c, bytes) and not original(a0, c)), None)
    alike = new is not None and all(c == new for c in res.values()) and all(code_of(*O[k][0], a0) == new for k in others)      # stops at the first that does not become the same
    if alike and a0 < GAME_END and len(new) <= r:
        rel, fn = next(iter(TODO[a0].values())); q = new + b'\xcc' * (r - len(new)); WAS.update({a0: bytes(D[o:o + r])} if D[o:o + r] != q else {}); D[o:o + r] = q; done.append((a0, fn, rel, len(new), sum(x != y for x, y in zip(q, orig)), [k for k in O if k != (rel, fn) and k != ('a header', fn)])); continue
    for k, (rel, fn) in TODO[a0].items():
        c = res[k]; w = [f'{n} ({f[5:] if f != "a header" else f})' for f, n in O if (f, n) != k]
        if isinstance(c, str): no(fn, rel, c)
        elif original(a0, c): same += 1; continue
        elif a0 >= GAME_END: no(fn, rel, 'it stands among Microsoft\'s code, where only the original fits')
        elif len(c) > r: no(fn, rel, f'{len(c)} bytes, the original has room for {r}')
        else: no(fn, rel, f'it shares its place {a0:#x} with {len(w)} other function{"s" * (len(w) > 1)}, which would change too and do not become the same: {", ".join(w)}')
        if base and D[o:o + r] != orig: older.append(fn)
# ---- does each one that was put in fit what stayed? Inside a file the compiler chooses anew, with each change, in which registers two functions hand over their values and which registers a
# function leaves alone. The callers count on it: also through a function between the two that does not change, and also where the function is one that other files can call. A pair
# of which both are the tree's, or both are what stood there, fits. So does one with a function whose bytes are the same in both. All others are taken apart here: neither goes in.
# Between files, and through a table, the way is a fixed one, but the parameters can have changed: there the two themselves count, and nothing between them.
def holders(a0, name=None): return sorted((k for K in owners(a0).values() for k in K if name in (None, k[1])), key=lambda k: k[0] not in GIVEN)
def other(k, a0):                  # is the tree's version of the function k another one than what stands at its place now?
    c = code_of(*k, a0); g = bytes(D[off(a0):off(a0) + room(a0)]); return not isinstance(c, bytes) or c != g[:len(c)] or bool(g[len(c):].strip(b'\xcc\0' if a0 >= GAME_END else b'\xcc'))
def at(i): a0 = PLACES[max(bisect.bisect_right(PLACES, i) - 1, 0)]; return a0 if a0 <= i < a0 + room(a0) else None      # the function that has this byte
_refs = []; MEM_END = 0x10000 + len(flat())
def refs():                        # of the program as it was before this run -> [(function, function that calls or jumps to it)], [(address, place that holds it)], both sorted
    if not _refs:
        f = bytearray(flat()); [f.__setitem__(slice(a0 - 0x10000, a0 - 0x10000 + room(a0)), WAS.get(a0) or D[off(a0):off(a0) + room(a0)]) for a0 in PLACES if base]; C_ = set(); N_ = []
        for m in re.finditer(rb'[\xe8\xe9]|\x0f(?=[\x80-\x8f])', f[:TEXT_END - 0x10000]):
            i = m.start() + 1 + (m[0] == b'\x0f'); to = i + 4 + u(f, 'i', i)[0] + 0x10000
            if to in P.at and at(m.start() + 0x10000): C_.add((to, at(m.start() + 0x10000)))
        for s in range(4): N_ += [(v, i) for i, v in zip(range(s + 0x10000, MEM_END, 4), struct.unpack_from(f'<{(len(f) - s) // 4}I', f, s)) if PLACES[0] <= v < MEM_END and (i < TEXT_END or s == 0 and i >= RDATA[0])]
        _refs.extend((sorted(C_), sorted(N_)))
    return _refs
def held(L, lo, hi): return [q for v, q in L[bisect.bisect_left(L, (lo, 0)):bisect.bisect_left(L, (hi, 0))]]
def table(a):                      # the table of ours that has this address -> (from, to, name, as in the program?, what it points at), or None
    f = next((f for (f, k), (a_, n_) in ROOMS.items() if a_ <= a < a_ + n_), None) if RDATA[0] <= a < MEM_END else None
    if f is None: return None
    load([f]); return next((T for T in TABLES.get(f, ()) if T[0] <= a < T[1]), None) or (a, a + 1, f'a table of {f[5:]} that is gone', False, [])
called = lambda k: f'{k[1]} ({k[0][5:]}' + (')' if k[0] in GIVEN else ', not given)')
STAYS = 'and there ' + (f'{bname} keeps what it has' if base else 'the original stays') + ': the two may not fit together'
def below(rel, fn, a0):            # is something that our function leads to another than in the source? -> the reason, or None
    todo = [(rel, fn, '')]; seen = {a0, *WAS}; tables = []
    while todo:
        f, n, via = todo.pop()
        for to, call, name in sorted(SITES.get((f, n), ()), key=lambda s: not s[1]):      # calls first: only those lead on
            if to in seen or (to, name) in seen or via and not (call and to in P.at): continue
            seen.add((to, name))
            if to not in P.at:
                own_ = next((f_ for (f_, k_), (a_, n_) in ROOMS.items() if a_ <= to < a_ + n_), None); load([own_] if own_ else [])      # the file that has the variable: is it larger there now?
                if name in GROWN: return f'it uses {name}: {GROWN[name]}'
                T = table(to); tables += [T] if T and T[1] > T[0] + 1 else []; continue
            K = holders(to, name) or holders(to); K = [k for k in K if k[0] == rel] or K; k = next((k for k in K if other(k, to)), None)
            if k: return f'it {"calls" if call else "names"} {called(k)}{via}, {STAYS}'
            if call and (rel, name) in K: todo.append((rel, name, f'{via} through {name}'))
    while tables:
        lo, hi, name, same_, L = tables.pop()
        if not same_: return f'it uses {name}, whose changed values are not in the program'
        for to, n in L:
            if to in seen or (to, n) in seen: continue
            seen.add((to, n)); T = table(to) if to not in P.at else None; tables += [T] if T and T[1] > T[0] + 1 else []; k = next((k for k in holders(to, n) or holders(to) if other(k, to)), None) if to in P.at else None
            if k: return f'it uses {name}, which leads to {called(k)}, {STAYS}'
def above(a0):                     # does something in the program lead to our function that is another in the source?
    mine = {f for f, n in holders(a0)}; todo = [(a0, '')]; seen = {a0, *WAS}; tables = [(a0, a0 + 1, '', True)]
    while todo:
        to, via = todo.pop()
        for q in held(refs()[0], to, to + 1):
            K = [k for k in holders(q) if not via or k[0] in mine]
            if q in seen or not K: continue
            seen.add(q)
            if all(other(k, q) for k in K): return f'{called(K[0])} calls it{via}, {STAYS}'
            if any(k[0] in mine for k in K): todo.append((q, f'{via} through {next(k[1] for k in K if k[0] in mine)}'))
    while tables:
        lo, hi, name, same_ = tables.pop()
        for i in held(refs()[1], lo, hi):
            if i >= RDATA[0]:
                T = table(i)
                if T and T[0] not in seen and (not T[3] or any(lo <= to < hi for to, _ in T[4])): seen.add(T[0]); tables.append(T[:4])      # else a number that looks like an address
                continue
            q = at(i); K = holders(q) if q and q not in WAS else []
            if K and not same_: return f'{name} leads to it, and that stays as the program has it'
            if K and q not in seen and all(other(k, q) for k in K): return f'{called(K[0])} leads to it{f" through {name}" if name else ""}, {STAYS}'
if WAS: load({K[0][0] for a0 in WAS for q, n in [(q, None) for q in held(refs()[0], a0, a0 + 1)] + [(to, n) for k in TODO[a0].values() for to, _, n in SITES.get(k, ()) if to in P.at] for K in [holders(q, n) or holders(q)] if K})
more = bool(WAS)
while more:                        # one that is taken out again can be the reason for the next
    more = False
    for a0 in sorted(WAS):
        why = next((w for k in TODO[a0].values() for w in [below(*k, a0)] if w), None) or above(a0)
        if not why: continue
        old = WAS.pop(a0); D[off(a0):off(a0) + len(old)] = old; done = [d for d in done if d[0] != a0]; back = [b for b in back if b[0] != a0]; more = True
        for rel, fn in TODO[a0].values(): no(fn, rel, why); older += [fn] if old != X.rd(a0, len(old)) else []
for a0 in PLACES if base else ():  # what the base holds and no file given has a word on
    o, r = off(a0), room(a0)
    if a0 not in TODO and D[o:o + r] != X.b[o:o + r]: kept.append((a0, ', '.join(sorted({n for f, n in owners(a0)})) or 'a function that is gone from the source'))
if not A.files:                    # the whole tree: is everything there that was?
    for (f_, fn), a0 in lost.items():
        if f_ not in TEXT and (f_, fn) not in MOVED: no(fn, f_, f'no file has it any more at its place, {a0:#010x}: the original stays in the program')
    for rel in sorted({f for f, _ in ROOMS} - set(TEXT)): no('the variables', rel, 'the file is not there (any more): the original\'s stay in the program')
# ---- headers
H = known.headers(TREE); changed = {h for h, s in H.items() if P.headers.get(h) != s}; INC = re.compile(r'(?m)^[ \t]*#[ \t]*include[ \t]*"([^"]+)"')
def reads():                       # {source file: the headers of ours that it reads, through others too}
    TXT = {h: (TREE / h[5:]).read_text(errors='replace') for h in H}; norm = lambda p: os.path.normpath(p).replace(os.sep, '/'); direct = lambda rel, t: {next((q for q in (norm(rel.rsplit('/', 1)[0] + '/' + i), norm('xbox/include/' + i)) if q in H), None) for i in INC.findall(t)} - {None}
    G = {h: direct(h, t) for h, t in TXT.items()}; out = {}
    for rel, t in TEXT.items():
        S_ = set(); todo = direct(rel, t)
        while todo: h = todo.pop(); S_.add(h); todo |= G[h] - S_
        out[rel] = S_
    return out
if changed and A.files:
    who = reads()
    for h in sorted(changed):
        L = [rel for rel, S_ in who.items() if h in S_ and rel not in GIVEN]
        if L: no('what this header changes in other files', h, f'it is not the finished tree\'s, and {len(L)} files that were not given read it too ({", ".join(x.split("/")[-1] for x in L[:4])}{" ..." if len(L) > 4 else ""}): run own.py without file names')
if changed and not A.files:        # and is there an inline function in it that nothing uses?
    W = set(); mac_ = {}; B = {}
    for rel in TEXT: fs, o_, m_ = split(rel); W |= ctext.used(re.findall(r'\w+', o_ + ' '.join(x.body for x in fs)), m_)
    for h in H: fs, o_, m_ = ctext.split((TREE / h[5:]).read_text(errors='replace')); W |= set(re.findall(r'\w+', o_)); mac_.update(m_); [B.setdefault(x.name, []).append(x.body) for x in fs]; [B.setdefault((x.name, 'in'), h) for x in fs]
    for fn in ctext.idle({k: v for k, v in B.items() if isinstance(k, str)}, ' '.join(W), mac_, ())[0]:
        if (B[(fn, 'in')], fn) not in ABSENT and (B[(fn, 'in')], fn) not in P.inside: no(fn, B[(fn, 'in')], 'a new function: nothing uses it, so it is in no function of the program')

names = lambda L: ', '.join(f'{n} ({f[5:] if f != "a header" else f})' for f, n in L)
for a0, fn, f, n, k, w in done: print(f'ours   {a0:#010x} {fn} in {f}: {n} bytes, {k} bytes other than in the original' + (f'; at the same place stand and become the same: {names(w)}' if w else ''))
for a0, res in back: print(f'back   {a0:#010x} {next(iter(res))[1]} in {next(iter(TODO[a0].values()))[0]}: the original\'s again')
for a0, n in kept: print(f'stays  {a0:#010x} {n}: {bname} has another version than the original there, and no file given has this function')
for fn, f, why in bad: print(f'NOT IN IT  {fn} in {f}: {why}')
for fn in older: print(f'OLDER  {fn}: {bname} holds an older version of ours, and that stays in the new file')
absent = sorted(fn for (f, fn), k in ABSENT.items() if f in GIVEN and k != 'helper')
if absent: print(f'not looked at: {len(absent)} function{"s" * (len(absent) > 1)} of these files that the program does not have, so a change there shows nowhere (tools/xbox/not-in-program.tsv)' + (': ' + ', '.join(absent) if A.files else ''))
S = xbewrite.sections_of(bytes(D))
for i, s in enumerate(S): struct.pack_into('20s', D, SUMS + 0x38 * i + 36, hashlib.sha1(struct.pack('<I', len(s['data'])) + s['data']).digest())      # the sections' checksums
if outside(D) is not None: stop(f'a fault of this tool: near {outside(D):#x} of the file it would change bytes that belong to no function')
out.parent.mkdir(parents=True, exist_ok=True); out.write_bytes(D); d = sum(x != y for x, y in zip(D, X.b))
print(f'{len(files)} files: {same} functions are the original\'s in every byte; {len(done)} others of ours put in; {blocks} blocks of variables compared; {len(bad)} things NOT in it' + (f'; {len(back)} put back' if back else '') + (f'; {len(kept)} stay as {bname} has them' if kept else ''))
print(f'{out.resolve().relative_to(R) if R in out.resolve().parents else out}: {len(D)} bytes, {d} other than in the owner\'s file, SHA-1 {hashlib.sha1(D).hexdigest()}')
if bad and done: print('Some of your changes are missing (NOT IN IT above). If they share a structure or a number with what was put in, this program will not work: look at what is named before you play.')
sys.exit(1 if bad or older else 0)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
