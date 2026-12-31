"""Shared model for the link tools: every object of the frozen copy, where its pieces sit in the game, and how that is known.
A PIECE is one section of an object (one function, one constant, or a file's block of variables). The linker places whole sections and
never single variables, so "one address per piece" is the whole layout of the program.

  M = Model()        loads work/link/objs.tsv (made by tools/link/build.py), the objects, the // PC lines and the game's program
  M.units            one Unit per source file;  M.order: the units in link order (the order of their code in the game)
  Unit.pieces        the object's sections that go into the program, in the object's own order
  Piece.addr, .how   where the piece is in the game, and how that is known:
                       'pc'    a // PC line in the source names the address (code only)
                       'refs'  matching code or data of ours points at it there: the address is read from the game's bytes at our links
                       'fit'   nothing points at it, but its bytes stand exactly where the file's data must continue (variables only); or it is a
                               block without values that fills the room between its neighbours' blocks exactly (fit_bss)
                       'order' nothing points at it and it is only the 12 bytes every C file's data begins with (or begins with them):
                               the game has these 12 bytes once per file, in link order, so the place follows from counting (fit_order)
  Piece.role         'held'  the game's bytes at .addr are this file's own copy
                     'dup'   the same thing, but the copy in the game belongs to another file (an inline function or constant many files have,
                             or a function the linker merged with an identical one)
                     'away'  it has an address, but outside every file's stretch that we know
                     'gone'  no address: nothing that matches calls it, so as far as we know it is not in the game
  M.ext              addresses of names no object defines for itself: other files' and libraries' functions and data, shared constants,
                     uninitialised globals (which the linker places one by one)
  M.support(...)     how many separate links of ours agree on an address: 1 means the address was only read off the game once and proves nothing
  M.trios, M.trio_runs, Unit.trio, Unit.room    the 12 bytes: see fit_order
The game's bytes are Konami's: coff.Exe() takes the later changes by hand back (tools/hand-edits.tsv).
Nothing here writes into the source tree."""
import sys, re, struct, subprocess, pathlib, collections, bisect
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from coff import R, Obj, Exe, plain, u, WORK, insert_pieces, crc, lock
sys.path.append(str(R / 'tools')); from setup import need; need('toolchain', 'work/sh4.exe', status=2)      # every tool that links comes by here
from mkobj import obj_bytes, TEXT
F = WORK / 'frozen'
T0, T1 = 0x401000, 0x5b6290                       # the code section (the header's size has 4 bytes more: they are the unpacking tool's, see whole.rebuild)
LIBCODE0 = 0x575de0                               # the first library function: the C runtime's _cfltcvt_init, in its fpinit.obj. Our last file ends exactly here
COMMON0 = 0x13d6200                               # where the game's uninitialised globals begin (the last file's first: kt_scene_global_work)
D0, D1 = 0x5d5000, 0x6a7d76                       # variables with values (the bytes of .data that are in the file)
LIBDATA0 = 0x6a2fa4                               # the libraries' first variables with values: _fltused and _ldused (0x9875, 0x9873) of the C runtime's fpinit.obj, read from the original libcmt.lib; the game's own end before it
LIBBSS0 = 0x13d5128                               # the libraries' first variables without a value: 8 bytes of the same fpinit.obj, on a line of 8
BSS0, BSS1 = 0x6a7d80, 0x13de000                  # variables without: the linker starts them on a 32-byte line behind D1
IMAGE1 = 0x13e3000                                # the end of the program in memory
CRT0, CRT1 = 0x5d5000, 0x5d5080                   # the start-up lists (.CRT$XCA to .CRT$XTZ) at the head of .data
DATA1 = (0x13de000, 0x13de8d4)                    # the section .data1: constants of D3DX's code that Intel's compiler made
KINDS = ('.text', '.rdata', '.data', '.bss', '.data1')
# every group of pieces, in the order the linker lays the program out. Seen in the game and in real links (docs/final-link.md): inside
# .text the groups stand sorted by name; .xdata is merged in behind .rdata; .CRT is merged in before .data.
# A list, not a tuple: with the libraries (Model(libs=...)) their groups are put in at their places (.rdata$r, .rtc$IAA, .CRT$XCA ...).
GROUPS = ['.text', '.text$x', '.text$yc', '.text$yd', '.rdata', '.xdata$x', '.CRT$XCU', '.data', '.bss']
_SECTION = {'.text': 0, '.rdata': 1, '.rtc': 2, '.xdata': 3, '.CRT': 4, '.data': 5, '.bss': 6, '.data1': 7}
def build_sources(keep):
    """final.py and konami.py begin with this: build.py, and from here to their end nobody else works in WORK -> (its last line, what went wrong or ''). With keep no new copy of
    the sources is taken, but the objects are made to fit the copy that is there: the run before may have been broken off."""
    r = subprocess.run([sys.executable, '-I', str(R / 'tools/link/build.py'), *(['--keep'] if keep else [])], cwd=R, capture_output=True, text=True, errors='replace', **lock())
    last = (r.stdout.strip().splitlines() or [''])[-1]
    if r.returncode: return last, 'build.py: ' + (r.stderr.strip()[-800:] or last or f'it ended with {r.returncode} and said nothing')
    if ' 0 failed' in last: return last, ''
    L = re.findall(r'^FAILED (\S+) ?(.*?)(?=^FAILED |^\d+ (?:done|objects)\b|\Z)', r.stdout, re.M | re.S); out = [f'{len(L)} of the source files do{"es" * (len(L) == 1)} not compile:']
    for rel, log in L[:10]:
        e = [l.strip() for l in log.splitlines() if re.search(r'\berror\b', l)] or [' '.join(log.split())[-300:] or 'the compiler gave no object and said nothing']
        out.append(f'   FAILED {rel}: {e[0]}' + (f'   (and {len(e) - 1} more)' if len(e) > 1 else ''))
    return last, '\n'.join(out + ([f'   ... and {len(L) - 10} more; python3 -I tools/match.py names them all'] if len(L) > 10 else []))
def older():
    """the files of the project that the copy has not, or has in another form"""
    A, B = ({str(p.relative_to(t)): p for d in ('src', 'include', 'names') for p in (t / d).rglob('*') if p.is_file() and p.name[0] != '.'} for t in (R, F))
    return sorted(n for n in A.keys() | B.keys() if n not in A or n not in B or A[n].read_bytes() != B[n].read_bytes())
def group_key(g):
    """where a group stands in the program: its section's place, then its name behind the $ (the linker sorts those by name; seen in its map)"""
    b, _, x = g.partition('$'); return (_SECTION[b], x)
TRIO = struct.pack('<3f', 0.49, 1.0, 1.4426950216293335)      # ftoi_ofs, float_one, float_log2e of sh4.h: the start of each C file's data
# Artwork inside the program. By the project's standard it is game data, never source and never in git: the build takes it from the
# reader's copy of the game, and the tools count it as taken under a heading of its own. (Tables and shaders are source.)
PICTURES = [(0x5ff7a8, 0x6007a8, 'a picture in the Xbox form XPR0, 4096 bytes with its header'), (0x6007d0, 0x6017d0, 'a second XPR0 picture, 4096 bytes')]

ENTRY_NAME = '_WinMainCRTStartup'                 # the entry of a Windows program linked with the C runtime: the linker asks for it by itself

def known():
    """tools/link/known.tsv: {(source, piece name): address} for pieces only library code or a weak name points at"""
    out = {}; f = pathlib.Path(__file__).resolve().parent / 'known.tsv'
    if f.exists():
        for l in f.read_text().splitlines():
            q = l.split('\t')
            if len(q) >= 3 and q[2].startswith('0x'): out[q[0], q[1]] = int(q[2], 16)
    return out
def removed():
    """tools/link/removed.tsv: {source: [(name of the piece it stands in front of or '', name of the shared piece)]}: what functions left that the linker removed"""
    out = collections.defaultdict(list)
    for l in (pathlib.Path(__file__).resolve().parent / 'removed.tsv').read_text().splitlines():
        q = l.split('\t')
        if len(q) >= 4 and q[0].startswith('src/'): out[q[0]].append((q[1], q[2]))
    return out
def piece_bytes(name, find):
    """the bytes of a shared piece by its name: a number has them in the name (__real@bf7fff58), short texts are these two, an inline
    function comes from the first object of ours that has it"""
    if name.startswith('__real@'): return bytes.fromhex(name[7:])[::-1]
    return {'??_C@_00CNPNBAHC@?$AA@': b'\0', '??_C@_06OJHGLDPL@?$CInull?$CJ?$AA@': b'(null)\0'}.get(name) or find(name)
# section names of the objects -> the part of the program they end up in. A name with $ (.text$x) is a group of its own inside that part:
# the linker sorts groups by name and keeps link order inside each, so all .text$x of all files stand together behind all plain .text.
PART = {'.text': '.text', '.rdata': '.rdata', '.xdata': '.rdata', '.rtc': '.rdata', '.data': '.data', '.CRT': '.data', '.bss': '.bss', '.data1': '.data1'}

class Piece:
    __slots__ = 'unit sec kind group plain size align data relocs comdat name syms addr how role votes symvotes funcs same seen'.split()
    def __repr__(s): return f'<{s.unit.rel}:{s.sec.num} {s.kind} {s.name} {s.size:#x} @{s.addr and hex(s.addr)} {s.how} {s.role}>'
    def nice(s):
        l = s.label(); return l if l.startswith(('text ', 'the number')) or ' .. ' in l else plain(l)
    def label(s):
        if s.name.startswith('__real@'): return 'the number ' + s.name[7:]
        if s.name.startswith('??_C@'): return 'text ' + s.name[5:]
        if s.name: return s.name
        n = [y.name for y in s.syms if not y.name.startswith(('$', '.'))]
        return (n[0] + (f' .. {n[-1]}' if len(n) > 1 else '')) if n else s.kind

class Unit:
    trio = None; trio_how = None; lead = None; room = None
    lib = None          # for a member of one of the original libraries: the library's name (rel is then lib/<library>/<member>)
    stub = False        # ... and it is a jump stub the linker makes for an import
    def __repr__(s): return f'<Unit {s.rel}>'

class Model:
    def __init__(s, libs=None):
        """libs: {name: path} of the original libraries (libs.find()), or None. With them the members the program needs are units too
        (s.libunits; Unit.lib says which library), placed like ours by the links that point at them. Without: as before."""
        if libs: import libs as LB
        s.exe = Exe(); s.units = []; s.libunits = []; s.samples = []; s.L = None; s.libsfor = None
        pe = u(s.exe.b, 'I', 60)[0]; s.entry = 0x400000 + u(s.exe.b, 'I', pe + 40)[0]      # the program's entry point (0x5778cd)
        if not (WORK / 'objs.tsv').exists(): raise SystemExit(f'{(WORK / "objs.tsv").relative_to(R)} is not there: python3 -I tools/link/build.py makes it (with SH4_LINK=<name> in front, a folder of your own)')
        rows = [l.split('\t') for l in (WORK / 'objs.tsv').read_text().splitlines()[1:]]
        for src, obj, flags, tie, res, *_ in rows:
            if res != 'ok': continue
            un = Unit(); un.rel = src; un.src = F / src; un.obj = Obj(LB.with_headers(F, src, flags.split()) or F / obj if libs else F / obj); un.tie = int(tie); un.flags = flags
            text = un.src.read_text(errors='replace')
            un.pc = [(int(a, 16), n) for a, q, n in re.findall(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\(', text)]   # PC-EDITED: a function changed by hand in the game (docs/hand-edits.md)
            un.pieces = []; un.bysec = {}
            s.cut(un); s.units.append(un)
        s.add_removed()
        s.common = {}                              # name -> size of the largest declaration
        s.defs = collections.defaultdict(list)     # public name -> [(unit, piece, symbol)]
        for un in s.units: s.names_of(un)
        if libs: s.load_libs(libs)
        GROUPS[:] = sorted(set(GROUPS) | {p.group for un in s.units for p in un.pieces}, key=group_key)
        s.ext = {}; s.extvotes = collections.defaultdict(collections.Counter); s.clash = []
        for a, b, what in PICTURES:      # the list above must fit this program, or nothing below is to be trusted
            if s.exe.rd(a, 4) != b'XPR0' or u(s.exe.rd(a + 4, 4), 'I', 0)[0] != b - a: raise SystemExit(f'model.py: no picture at {a:#x} (PICTURES)')
        s.place_code(); s.settle(); s.link_order(); s.fit(); s.settle(); s.fit_side(); s.fit_side(); s.settle(); s.link_order()
        if s.libunits:       # the libraries' pieces come to their places step by step, each through the one before
            for turn in range(4):
                s.fit_bytes(); s.fit(); s.settle(); s.fit_side(); s.settle(); s.link_order()
        s.fit_order(); s.settle(); s.fit_bss(); s.settle(); s.roles(); s.rooms()

    def add_removed(s):
        """put what removed functions left (removed.tsv) into the objects of the files it stands with"""
        units = {un.rel: un for un in s.units}; s.removed = set()
        def find(name): return next(p.data for un in s.units for p in un.pieces if p.comdat == 2 and p.name == name and not p.relocs)
        for src, L in removed().items():
            un = units.get(src); new = []
            if un is None: raise SystemExit(f'tools/link/removed.tsv: there is no {src}')
            for before, name in L:
                if any(p.name == name for p in un.pieces): raise SystemExit(f'tools/link/removed.tsv: {src} has {name} itself: take the line out')
                q = next((p for p in un.pieces if before and p.name == before), None)
                if before and q is None: raise SystemExit(f'tools/link/removed.tsv: {src} has no piece {before}')
                d = piece_bytes(name, find); new.append((q.sec.num if q else len(un.obj.sections) + 1, '.text' if name[0] == '_' and not name.startswith('__real@') else '.rdata', d, name)); s.removed.add((src, name))
            un.obj = Obj(un.obj.path, insert_pieces(un.obj.b, new)); s.cut(un)

    def cut(s, un):
        """the unit's pieces: the sections of its object that go into the program"""
        un.pieces = []; un.bysec = {}
        for x in un.obj.sections:
            if x.kind() not in PART or x.flags & 0x800 or x.size == 0: continue      # 0x800: left out of the program (.drectve, debug)
            p = Piece(); p.unit = un; p.sec = x; p.kind = PART[x.kind()]; p.group = x.name; p.plain = x.name == p.kind; p.size = x.size; p.align = x.align; p.data = x.data; p.relocs = x.relocs
            p.comdat = x.sel; p.syms = un.obj.syms_in(x.num); p.addr = None; p.how = None; p.role = 'gone'; p.same = False; p.seen = None
            p.votes = collections.Counter(); p.symvotes = {}
            p.name = x.comdat_sym.name if x.comdat_sym else ''; p.funcs = [y for y in p.syms if y.is_func()]
            un.pieces.append(p); un.bysec[x.num] = p

    def names_of(s, un):
        for y in un.obj.symbols:
            if not y: continue
            if y.cls == 2 and y.sec > 0 and y.sec in un.bysec: s.defs[y.name].append((un, un.bysec[y.sec], y))
            if y.cls == 2 and y.sec == 0 and y.value: s.common[y.name] = max(s.common.get(y.name, 0), y.value)

    def load_libs(s, L):
        """The members of the libraries the linker takes for our objects (libs.take), and the SDK's sample files, as units of their own.
        Imports are not units: the import tables are the linker's own work. (Our files' order is not known yet, so the members come in
        another order than in the link, but they are the same ones; link_order sorts them.) A member the game does not have gets no place: nothing in the game
        points at it."""
        import libs as LB
        s.L = L; s.samples = [s.lib_unit('samples', f + '.obj', LB.sample(L, f + '.obj')) for f in LB.SAMPLES]
        ours = [(un, un.obj) for un in s.units]
        for un in s.samples: s.adopt(un)
        taken = LB.take(ours + [(un, un.obj) for un in s.samples], L)[0]
        for t in taken:
            if t.obj is None or any(x.name.startswith('.idata') for x in t.obj.sections): continue
            s.adopt(s.lib_unit(t.lib, t.member, t.data))
        # An imported function that is called by its own name, not through its entry in the address table, gets a jump stub from the linker:
        # `jmp [entry]`, 6 bytes, made from the library's import record. Given as an object with exactly that (Unit.stub).
        asked = {y.name for un in s.units for y in un.obj.symbols if y and y.cls == 2 and y.sec == 0}
        for t in taken:
            if t.imp and t.imp[2] in asked:
                un = s.lib_unit(t.lib, str(t.imp[1]), obj_bytes([dict(name='.text', flags=TEXT, align=2, data=b'\xff\x25\0\0\0\0', relocs=[(2, '__imp_' + t.imp[2], 6)])], [(t.imp[2], 1, 0, 2), ('__imp_' + t.imp[2], 0, 0, 2)]))
                un.stub = True; s.adopt(un)

    def lib_unit(s, lib, member, data):
        un = Unit(); un.lib = lib; un.member = member; un.src = None; un.tie = 0; un.flags = ''; un.pc = []
        un.rel = f'lib/{lib}/' + member.replace('\\', '/').split('/')[-1]
        if any(v.rel == un.rel for v in s.libunits): un.rel += f'#{len(s.libunits)}'
        un.obj = Obj(un.rel, data); s.cut(un); return un

    def adopt(s, un): s.names_of(un); s.units.append(un); s.libunits.append(un)

    # ---- code: the // PC lines
    def place_code(s):
        K = known(); seen = set()
        for un in s.units:
            for p in un.pieces:
                a = K.get((un.rel, p.name))
                if a and (p.kind == '.bss') == (a >= BSS0):      # a nameless line is the block with values, or the one without: the address says which
                    if not s.is_same(p, a): raise SystemExit(f'tools/link/known.tsv: {un.rel} {p.name} is not at {a:#x} in the game (other bytes): take the line out or correct it')
                    p.addr = a; p.how = 'pc'; seen.add((un.rel, p.name))
            byname = {}
            for p in un.pieces:
                if p.kind == '.text':
                    for y in p.funcs: byname.setdefault(plain(y.name), (p, y))
            un.missing = []
            for a, n in un.pc:
                if n not in byname: un.missing.append((a, n)); continue
                p, y = byname[n]
                if p.addr is None: p.addr = a - y.value; p.how = 'pc'
        s.known_unused = sorted(set(K) - seen)       # lines of known.tsv that name no piece of ours any more (image.py lists them)

    def is_same(s, p, a):
        """do our bytes equal the game's at a, links left out? Our padding counts too: the game must have the same."""
        if p.data is None: return True
        g = s.exe.rdz(a, p.size)
        if len(g) < p.size: return False
        if not p.relocs: return p.data == g
        d = p.data; pos = 0
        for off in sorted(r[0] for r in p.relocs):
            if d[pos:off] != g[pos:off]: return False
            pos = off + 4
        return d[pos:] == g[pos:]

    # ---- what our links point at
    def target(s, un, y):
        """who a link's symbol is: ('piece', Piece, offset) | ('def', name) | ('ext', name) | ('abs', value)"""
        if y.cls == 105 and y.name not in s.defs: y = un.obj.symbols[u(y.aux, 'I', 0)[0]]       # a weak name (a deleting destructor's ??_E...) nobody defines stands for the one its record names (??_G...)
        if y.sec > 0:
            p = un.bysec.get(y.sec)
            if p is None: return ('none',)
            if p.comdat and y.cls == 2: return ('def', y.name)       # a shared thing (constant, inline function): one address for the name
            return ('piece', p, y.value)
        if y.sec == -1: return ('abs', y.value)
        if s.libunits and y.name in s.defs: return ('def', y.name)    # one object gives it a value: that one counts, whoever else only gives it room (the C runtime's _FPinit)
        if y.value or y.name in s.common: return ('ext', y.name)      # uninitialised global: the linker gives each its own place
        return ('def', y.name) if y.name in s.defs else ('ext', y.name)

    def links(s, p, a=None):
        """every link of a piece: (offset, type, symbol, target, the address the game has there or None, our addend)"""
        un = p.unit; a = p.addr if a is None else a
        g = s.exe.rd(a, p.size) if a and p.data is not None else b''
        for off, k, t in p.relocs:
            y = un.obj.symbols[k]; add = u(p.data, 'i', off)[0]; to = None
            if len(g) >= off + 4:
                v = u(g, 'I', off)[0]; to = ((a + off + 4 + v) if t == 0x14 else v) - add & 0xffffffff
            yield off, t, y, s.target(un, y), to, add

    def owner(s, name):
        """the one piece a public name stands for, if it is an ordinary definition of one file: (piece, offset), else None"""
        D = s.defs.get(name)
        if D and len(D) == 1 and not D[0][1].comdat: return D[0][1], D[0][2].value
        return None

    def settle(s):
        """read addresses off the game through every link of ours that sits in matching bytes, until nothing new turns up"""
        while True:
            for un in s.units:
                for p in un.pieces: p.votes.clear(); p.symvotes = {}
            s.extvotes.clear()
            for un in s.units:
                for p in un.pieces:
                    if p.seen is None or p.seen[0] != p.addr:      # what a piece at its place says is read once (the names never change)
                        same = bool(p.addr) and p.data is not None and s.is_same(p, p.addr); L = []
                        for off, t, y, tg, to, add in (s.links(p) if same and p.relocs else ()):
                            if to is None: continue
                            if s.libunits and not (T0 <= to < IMAGE1): continue      # no address of the program: an entry the game has empty where a member of a library names something
                            if tg[0] == 'def':
                                o = s.owner(tg[1]); tg = ('piece', o[0], o[1]) if o else ('ext', tg[1])
                            if tg[0] in ('piece', 'ext'): L.append((tg, to))
                        p.seen = (p.addr, same, L)
                    p.same = p.seen[1]
                    for tg, to in p.seen[2]:
                        if tg[0] == 'piece':
                            tg[1].votes[to - tg[2] & 0xffffffff] += 1; tg[1].symvotes.setdefault(tg[2], collections.Counter())[to] += 1
                        else: s.extvotes[tg[1]][to] += 1
            if s.libunits:      # nothing of ours names the program's entry (the C runtime's start-up): the header does
                o = s.owner(ENTRY_NAME)
                if o: o[0].votes[s.entry - o[1]] += 1
                else: s.extvotes[ENTRY_NAME][s.entry] += 1
            new = 0
            for un in s.units:
                for p in un.pieces:
                    if p.addr is None and p.votes: p.addr = p.votes.most_common(1)[0][0]; p.how = 'refs'; new += 1
            for n, c in s.extvotes.items():
                if n not in s.ext: s.ext[n] = c.most_common(1)[0][0]; new += 1
            for un in s.units:       # a shared constant or inline function: every file's copy has the name's address
                for p in un.pieces:
                    if p.addr is None and p.comdat and p.name in s.ext: p.addr = s.ext[p.name] - p.sec.comdat_sym.value; p.how = 'refs'; new += 1
            if not new: break
        s.clash = [(n, dict(c)) for n, c in s.extvotes.items() if len(c) > 1]

    def addr_of(s, un, y):
        """the address a link's symbol has in the layout as we know it, or None"""
        tg = s.target(un, y)
        if tg[0] == 'def':
            o = s.owner(tg[1]); tg = ('piece', o[0], o[1]) if o else ('ext', tg[1])
        if tg[0] == 'piece': return tg[1].addr + tg[2] if tg[1].addr is not None else None
        if tg[0] == 'abs': return tg[1]
        if tg[0] == 'ext': return s.ext.get(tg[1])
        return None

    def game_addr(s, un, y):
        """where the GAME has what a link's symbol names, as well as we know it. Differs from addr_of for a variable inside a block whose
        variables stand in another order than the game's: there the links that point at this very variable say where it is."""
        tg = s.target(un, y)
        if tg[0] == 'def':
            o = s.owner(tg[1]); tg = ('piece', o[0], o[1]) if o else ('ext', tg[1])
        if tg[0] == 'piece' and not tg[1].same and tg[2] in tg[1].symvotes: return tg[1].symvotes[tg[2]].most_common(1)[0][0]
        return s.addr_of(un, y)

    def links_agree(s, p, a=None):
        """does every link of the piece point where the game's bytes at its place (or at a) point? (None: no place)"""
        a = p.addr if a is None else a
        if a is None: return None
        for off, t_, y, tg, to, add in s.links(p, a):
            w = s.addr_of(p.unit, y)
            if w is not None and to is not None and w != to: return False
        return True

    def tells(s, p, a):
        """does a piece of a few bytes say enough to be recognised at a: a byte that is not zero, or links that all point where the game's do?"""
        mask = {i for off, k, t in p.relocs for i in range(off, off + 4)}
        if any(x for i, x in enumerate(p.data) if i not in mask): return True
        L = [(s.addr_of(p.unit, y), to) for off, t, y, tg, to, add in s.links(p, a)]; return bool(L) and all(w is not None and w == to for w, to in L)

    def support(s, un, y):
        """how many of our links agree on this symbol's address; 99 when a // PC line or an absolute value gives it"""
        tg = s.target(un, y)
        if tg[0] == 'def':
            o = s.owner(tg[1]); tg = ('piece', o[0], o[1]) if o else ('ext', tg[1])
        if tg[0] == 'abs': return 99
        if tg[0] == 'piece':
            p = tg[1]
            return 99 if p.how == 'pc' else p.votes.get(p.addr, 0) if p.addr is not None else 0
        if tg[0] == 'ext':
            a = s.ext.get(tg[1]); return s.extvotes[tg[1]].get(a, 0) if a is not None else 0
        return 0

    # ---- the order of the files, and whose copy is whose
    def link_order(s):
        # (a member of a library has no // PC lines: its code is where the links of matching code say it is)
        sure = lambda p: p.how == 'pc' or (p.unit.lib is not None and p.addr is not None)
        claims = collections.Counter(p.addr for un in s.units for p in un.pieces if p.kind == '.text' and sure(p))
        for un in s.units:
            A = sorted(p.addr for p in un.pieces if p.group == '.text' and sure(p) and claims[p.addr] == 1 and (un.lib or p.comdat == 1)) \
                or ([] if un.lib else sorted(p.addr for p in un.pieces if p.group == '.text' and sure(p)))
            un.home = None
            if not A: continue
            i = j = len(A) // 2          # the stretch around the middle function, as far as neighbours are near (the linker keeps a file together)
            while i > 0 and A[i] - A[i - 1] < 0x3000: i -= 1
            while j < len(A) - 1 and A[j + 1] - A[j] < 0x3000: j += 1
            end = max(p.addr + p.size for p in un.pieces if p.kind == '.text' and p.addr == A[j])
            un.home = (A[i], end)
        # functions without a line of their own (inline ones from headers) that touch the stretch belong to it
        for side in (1, 0):
            grew = True
            while grew:
                grew = False
                taken = sorted(un.home for un in s.units if un.home); st = [x[0] for x in taken]
                def free(a, b):
                    i = bisect.bisect_right(st, a) - 1
                    return not (i >= 0 and taken[i][1] > a) and not (i + 1 < len(taken) and taken[i + 1][0] < b)
                for un in s.units:
                    if not un.home: continue
                    lo, hi = un.home
                    for p in un.pieces:
                        if p.group != '.text' or p.addr is None: continue
                        if side and p.addr == hi + (-hi % p.align) and free(hi, p.addr + p.size): hi = p.addr + p.size; grew = True
                        if not side and p.addr + p.size + (-(p.addr + p.size) % (1 if un.lib else 16)) == lo and free(p.addr, lo): lo = p.addr; grew = True
                    if (lo, hi) != un.home:
                        un.home = (lo, hi); taken = sorted(v.home for v in s.units if v.home); st = [x[0] for x in taken]
        code = sorted((un for un in s.units if un.home and not un.lib), key=lambda un: un.home)
        # files without code (tables only): put each behind the file whose data lies just before its own. One file with a block out of
        # place must not drag it along: the place is the one with the fewest files on the wrong side.
        s.order = list(code); span = {'.data': (D0, D1), '.rdata': (0x5b7000, D0), '.bss': (D1, BSS1)}
        memo = {}
        def dkey(un, k):
            if (id(un), k) not in memo:
                a = [p.addr for p in un.pieces if p.group == k and not p.comdat and p.addr and span[k][0] <= p.addr < span[k][1]]
                memo[id(un), k] = min(a) if a else None
            return memo[id(un), k]
        # Its data leaves the place open among neighbours whose own data has no known place (files with only the 12 bytes): there the
        # path decides, because the game's files stand in the order of their paths (docs/final-link.md): a folder's files, then its folders.
        pkey = lambda v: tuple((i < len(q) - 1, x) for q in [v.rel.lower().split('/')[1:]] for i, x in enumerate(q)) if v.rel.split('/')[1] in ('sglib', 'sh4') else None
        # Several places can be equally good: files without a path of the game (src/pc) say nothing. Then the one right behind the last file whose
        # path comes earlier, not behind the src/pc files that follow it: the files of the library "kt" stand behind all of sh4.
        def behind(pc, pk, me):
            T = [i for i in range(len(pc)) if pc[i] == min(pc)]
            return next((i for i in T if i and pk[i - 1] is not None and pk[i - 1] < me), T[-1])
        for un in s.units:
            if un.home or un.lib: continue
            for k in ('.data', '.rdata', '.bss'):
                x = dkey(un, k)
                if x is None: continue
                keys = [dkey(v, k) for v in s.order]; c = sum(1 for kv in keys if kv is not None and kv < x); cost = [c]
                for kv in keys:
                    if kv is not None: c += (kv > x) - (kv < x)
                    cost.append(c)
                best = min(range(len(cost)), key=lambda i: (cost[i], -i)); lo = best      # the place right behind the last file with earlier data ...
                while lo > 0 and cost[lo - 1] == cost[best]: lo -= 1                       # ... and how far before it the data would allow as well
                me = pkey(un)
                if me is not None and lo < best:
                    pk = [pkey(v) for v in s.order[lo:best]]; c = sum(1 for q in pk if q is not None and q < me); pc = [c]
                    for q in pk:
                        if q is not None: c += (q > me) - (q < me)
                        pc.append(c)
                    best = lo + behind(pc, pk, me)
                s.order.insert(best, un); break
            else:      # nothing of it has a known place (only the 12 bytes, or tables nothing matching names): its path alone says where it stands
                me = pkey(un)
                if me is None: un.nowhere = True; continue
                pk = [pkey(v) for v in s.order]; c = sum(1 for q in pk if q is not None and q < me); pc = [c]
                for q in pk:
                    if q is not None: c += (q > me) - (q < me)
                    pc.append(c)
                s.order.insert(behind(pc, pk, me), un)
        if s.libunits:       # behind our last file the SDK's sample files, of which nothing is left in the game, then the libraries' members as the linker takes them
            mine = tuple(un.rel for un in s.order)
            if mine != s.libsfor:
                import libs as LB
                s.libsfor = mine; at = {}
                for i, t in enumerate(LB.take(LB.objects(s), s.L)[0]): at[t.lib, str(t.imp[1]) if t.imp else t.member] = i
                s.libs_in_order = s.samples + sorted((un for un in s.libunits if (un.lib, un.member) in at), key=lambda un: at[un.lib, un.member])
            s.order += s.libs_in_order
        for un in s.units: un.index = None
        for i, un in enumerate(s.order): un.index = i

    def fit(s):
        """a file's block of variables that no matching code points at: it must follow the block of the file before it; take it if the bytes agree"""
        for k in ('.data', '.rdata', '.data1'):
            placed = sorted(p.addr for un in s.order for p in un.pieces if p.group == k and not p.comdat and p.addr)
            cur = None
            for un in s.order:
                for p in un.pieces:
                    if p.group != k or p.comdat: continue
                    if p.addr is not None:
                        cur = p.addr + p.size; continue
                    if cur is None or p.data is None: continue
                    nxt = placed[bisect.bisect_left(placed, cur)] if bisect.bisect_left(placed, cur) < len(placed) else cur + 0x10000
                    a = cur + (-cur % p.align)
                    first = a; few = p.size < 16
                    while a + p.size <= nxt:        # the bytes agree, and so does every address in the block that we know
                        if s.is_same(p, a) and s.links_agree(p, a) and not (few and un.lib and not s.tells(p, a)): p.addr = a; p.how = 'fit'; cur = a + p.size; break
                        a += p.align
                        # a few bytes could be anywhere: only the place right behind the neighbour counts. (In the libraries up to the next
                        # 16-byte line: many of their members have an empty section too, which puts what follows on a line of its own.)
                        if few and (not un.lib or a > first + (-first % 16)): break

    def fit_bss(s):
        """Blocks of variables without a value that no matching code points at. The linker lays these blocks one behind the other in link order, each
        on the line its strictest variable asks for. So where the known block before and the known block behind leave room, and our
        blocks between them, laid out by that rule, end exactly where the known one behind begins, each has its place. (That the room is filled
        is all this shows: what stood in it is another question, see the files' own comments.)"""
        L = []; up = lambda a, n: a + (-a % n); known = lambda i: L[i][0] is not None and L[i][0].addr is not None
        for un in s.order:
            for x in un.obj.sections:
                p = un.bysec.get(x.num)
                if x.name != '.bss': continue
                if p is None: L += [(None, x.align, 0)] if un.lib and not x.size else []       # an empty section takes no room, but what follows it starts on its line
                elif not p.comdat or un.lib and p.addr is not None: L.append((p, p.align, p.size))
        i = 0
        while i < len(L):
            if known(i): i += 1; continue
            j = i
            while j < len(L) and not known(j): j += 1
            cur = L[i - 1][0].addr + L[i - 1][2] if i else BSS0; at = []
            for p, align, size in L[i:j]: cur = up(cur, align); at.append(cur); cur += size
            if up(cur, L[j][1]) == L[j][0].addr if j < len(L) else up(cur, 8) == LIBBSS0:       # without the libraries: theirs begin behind our last
                for (p, align, size), a in zip(L[i:j], at):
                    if p is not None: p.addr = a; p.how = 'fit'
            i = j

    def fit_bytes(s):
        """Pieces of the libraries that nothing points at. A member of a library comes into the program whole, and what of it is not a
        COMDAT stays whether used or not: routines of the C runtime that only removed code called, tables. Such a piece is looked for by
        its bytes in the libraries' part of the program; if they stand at exactly one free place, that is its place."""
        reg = {'.text': (LIBCODE0, T1), '.rdata': (0x5b7280, D0), '.data': (D0, D1), '.data1': DATA1}
        held = sorted((q.addr, q.addr + q.size) for un in s.units for q in un.pieces if q.addr is not None and q.data is not None); hs = [h[0] for h in held]
        def free(a, b):
            i = bisect.bisect_right(hs, a) - 1
            return not (i >= 0 and held[i][1] > a) and not (i + 1 < len(held) and held[i + 1][0] < b)
        for un in s.libunits:
            for p in un.pieces:
                if p.addr is not None or p.comdat or p.data is None or p.kind not in reg: continue
                mask = {i for off, k, t_ in p.relocs for i in range(off, off + 4)}
                if p.size - len(mask) < 8: continue
                lo, hi = reg[p.kind]; d = s.exe.rdz(lo, hi - lo)
                rx = re.compile(b''.join(b'[\\x00-\\xff]' if i in mask else re.escape(p.data[i:i + 1]) for i in range(p.size)), re.S)
                hits = [lo + m.start() for m in rx.finditer(d) if (lo + m.start()) % p.align == 0 and free(lo + m.start(), lo + m.start() + p.size)]
                if len(hits) == 1: p.addr = hits[0]; p.how = 'bytes'; bisect.insort(held, (p.addr, p.addr + p.size)); hs = [h[0] for h in held]

    def fit_side(s):
        """C++ start-up code that nothing calls by name (.text$yc, .text$yd) and the list of it (.CRT$XCU): find each by its bytes"""
        agrees = lambda p, a: s.is_same(p, a) and s.links_agree(p, a)
        for un in s.units:
            for p in un.pieces:
                if p.addr is not None or p.plain: continue
                if p.group in ('.text$yc', '.text$yd'):
                    hits = [a for a in range(T0, T1 - p.size + 1, 16) if s.exe.rd(a, 1) == p.data[:1] and agrees(p, a)]
                    if len(hits) == 1: p.addr = hits[0]; p.how = 'fit'
        for un in s.units:       # a file's list of start-up functions: each entry is found by the function it names
            for p in un.pieces:
                if p.addr is None and p.group.startswith('.CRT') and p.relocs:
                    v = collections.Counter()
                    for off, k, t_ in p.relocs:
                        w = s.addr_of(un, un.obj.symbols[k])
                        if w is None: continue
                        key = struct.pack('<I', w); hits = []
                        for nm, va, rs, ro, fl, vs in s.exe.sec[1:3]:
                            d = s.exe.b[ro:ro + rs]; i = d.find(key)
                            while i >= 0:
                                if i % 4 == 0: hits.append(va + i)
                                i = d.find(key, i + 1)
                        if len(hits) == 1: v[hits[0] - off] += 1
                    if v: p.addr = v.most_common(1)[0][0]; p.how = 'fit'      # entries in another order: links_agree(p) says no
        # An entry of a start-up list whose function nothing else names (the C runtime's own: ___security_init_cookie, ___onexitinit):
        # the list is searched for a pointer at bytes that are that function's. One such place: the entry's, and the function's.
        for un in s.libunits:
            for p in un.pieces:
                if p.addr is not None or not p.group.startswith('.CRT') or len(p.relocs) != 1 or p.size != 4: continue
                off, k, t_ = p.relocs[0]; y = un.obj.symbols[k]; tg = s.target(un, y)
                if tg[0] == 'def':
                    D = s.defs.get(tg[1], []); tg = ('piece', D[0][1], D[0][2].value) if len(D) == 1 else tg
                if tg[0] != 'piece' or tg[1].addr is not None or tg[1].data is None or tg[1].size < 8: continue
                used = {q.addr for v in s.units for q in v.pieces if q.addr is not None and CRT0 <= q.addr < CRT1}
                hits = [a for a in range(CRT0, CRT1, 4) if a not in used and T0 <= s.exe.u32(a) < T1 and s.is_same(tg[1], s.exe.u32(a) - tg[2]) and s.links_agree(tg[1], s.exe.u32(a) - tg[2]) is not False]
                if len(hits) == 1: p.addr = hits[0]; p.how = 'fit'; tg[1].addr = s.exe.u32(hits[0]) - tg[2]; tg[1].how = 'fit'

    def fit_order(s):
        """The 12 bytes (three floats of sh4.h) that begin every C file's variables. The game has them once per object file, and the files
        stand in link order; so a block that nothing points at still has a place: if between two files with a KNOWN place the game has
        exactly as many of these 12 bytes as we have files, each file's block begins at its own. Where the count does not fit, the game
        had a file there that we lack, or we have one too many: nothing new is placed, and the run is a finding.
        A known place: links of ours point at the block or into it, or the block has more than the 12 bytes and they follow its neighbour's.
        (A block of only the 12 bytes that fit() put right behind its neighbour is not known: any file's 12 bytes look the same.)
        Leaves  s.trios      the game's places, in order
                un.lead      the file's block if it begins with the 12 bytes;  un.trio  which of the game's places is the file's, or None
                un.trio_how  'links' links of ours point at the block, and it begins at this place | 'inside' links point at variables of
                             the block; they lie behind this place, but not where our block has them | 'bytes' | 'count' |
                             'neighbour' only the 12 bytes, right behind the neighbour's block, in a run whose count does not fit
                s.trio_runs  [(file before or None, file behind or None, its index, its index, [our files between], fits)]
                s.trio_odd   [(file, index, how)]: files left out of the counting: their known place breaks the order of the files, or
                             (how 'part') the file has no code and its variables lie INSIDE the block that begins at this place: in the
                             game they were part of another file (a table that file included), so our file's own 12 bytes are too many"""
        d = s.exe.rd(D0, D1 - D0); T = s.trios = []; i = d.find(TRIO)
        while i >= 0:
            if i % 4 == 0: T.append(D0 + i)
            i = d.find(TRIO, i + 1)
        num = {a: i for i, a in enumerate(T)}; seq = []
        for un in s.units: un.trio = un.trio_how = un.lead = un.room = None
        for un in s.order:
            for p in un.pieces:
                if p.group == '.data' and not p.comdat and p.data is not None and p.data[:12] == TRIO: un.lead = p; seq.append(un); break
        cand = {}; s.trio_odd = []; part = set()
        for n, un in enumerate(seq):
            p = un.lead
            if p.addr in num and p.votes: cand[n] = (num[p.addr], 'links')
            elif p.addr in num and p.how == 'fit' and p.size > 12: cand[n] = (num[p.addr], 'bytes')
            else:      # variables of the file that the game has in .data: the block's own, and any we wrote without a value
                ks = {bisect.bisect_right(T, a) - 1 for q in un.pieces if not q.comdat and q.kind in ('.data', '.bss') for c in q.symvotes.values() for a in c if T[0] <= a < LIBDATA0}
                if len(ks) == 1 and min(ks) >= 0:
                    if un.home: cand[n] = (ks.pop(), 'inside')
                    else: s.trio_odd.append((un, ks.pop(), 'part')); part.add(n)
        seq = [un for n, un in enumerate(seq) if n not in part]; cand = {n - sum(1 for q in part if q < n): v for n, v in cand.items()}
        # the largest set of known places that agrees with the order of the files; a block's own address weighs more than a variable's
        N = sorted(cand); best = {}; back = {}
        for n in N:
            k, how = cand[n]; w = 1 if how == 'inside' else 1000; best[n] = w; back[n] = None
            for m in N:
                if m >= n: break
                if cand[m][0] < k and best[m] + w > best[n]: best[n] = best[m] + w; back[n] = m
        keep = set(); n = max(N, key=lambda q: best[q]) if N else None
        while n is not None: keep.add(n); n = back[n]
        s.trio_odd += [(seq[n], *cand[n]) for n in N if n not in keep]
        for n in keep: seq[n].trio, seq[n].trio_how = cand[n]
        s.trio_runs = []; pn, pk = -1, -1
        for n in sorted(keep) + [len(seq)]:
            k = cand[n][0] if n < len(seq) else len(T)
            between = seq[pn + 1:n]; fits = len(between) == k - pk - 1
            if between or k - pk - 1:
                s.trio_runs.append((seq[pn] if pn >= 0 else None, seq[n] if n < len(seq) else None, pk, k, between, fits))
                for j, un in enumerate(between):
                    p = un.lead
                    if fits:
                        un.trio = pk + 1 + j; un.trio_how = 'count'
                        if p.addr is None or (p.how == 'fit' and p.size == 12): p.addr = T[un.trio]; p.how = 'order'
                    elif p.addr in num and p.how == 'fit' and pk < num[p.addr] < k: un.trio = num[p.addr]; un.trio_how = 'neighbour'
            pn, pk = n, k

    def rooms(s):
        """un.room = (from, to): the stretch of the game's .data that is this file's block, for files whose place among the 12 bytes is
        known: from its own 12 bytes to the next file's (the next 12 bytes, or an earlier block of a file of ours that has none)."""
        # (pieces of a file without the 12 bytes end a room too, shared ones as well: resource_cache.cpp's type descriptors stand right
        #  behind main.c's block, and the complete link, tools/link/konami.py, puts them there by itself)
        T = s.trios; starts = sorted(p.addr for un in s.units for p in un.pieces if p.group == '.data' and p.role == 'held' and p is not un.lead and un.lead is None)
        for un in s.units:
            if un.trio is None or un.trio + 1 >= len(T): continue
            a, b = T[un.trio], T[un.trio + 1]; i = bisect.bisect_right(starts, a)
            if i < len(starts) and starts[i] < b: b = starts[i]
            un.room = (a, b)

    def same_file(s, kind, table, key):
        """The linker folds identical pieces, and which of two it keeps cannot be told beforehand (docs/final-link.md). When both are the same
        file's, the game's order shows it: a file's pieces stand in the order of its object. So of each address, from the lowest on, the
        piece is the first one behind the piece chosen before. (Where that does not come out, a piece stands out of order: nothing is changed.)"""
        for un in s.order:
            num = {id(p): i for i, p in enumerate(un.pieces)}
            for g in {p.group for p in un.pieces if p.kind == kind}:
                by = collections.defaultdict(list); last = -1; pick = []
                for p in un.pieces:
                    if p.group == g and p.addr is not None: by[p.addr].append(p)
                for a in sorted(by):
                    cur = table.get(key(by[a][0]))
                    if cur is None or cur.unit is not un or cur.group != g: continue
                    q = next((p for p in by[a] if num[id(p)] > last), None)
                    if q is None: pick = []; break
                    last = num[id(q)]; pick.append((cur, q))
                for cur, q in pick:
                    if q is not cur: cur.role = 'gone'; q.role = 'held'; table[key(q)] = q

    def roles(s):
        # code: a function is the file's own when it lies in the file's stretch
        homes = sorted((un.home[0], un.home[1], un) for un in s.units if un.home)
        starts = [h[0] for h in homes]
        def unit_at(a):
            i = bisect.bisect_right(starts, a) - 1
            return homes[i][2] if i >= 0 and a < homes[i][1] else None
        s.unit_at = unit_at
        held = {}
        for un in s.order:
            # the linker folds identical functions, so two of a file's can have one address: the one the source's // PC line names holds it
            for p in sorted(un.pieces, key=lambda p: p.how != 'pc'):
                if p.kind != '.text' or p.addr is None: continue
                if not p.plain:                       # .text$x and the like stand in their own group, far from the file's stretch
                    if p.addr not in held: p.role = 'held'; held[p.addr] = p
                    continue
                if un.home and un.home[0] <= p.addr < un.home[1] and p.addr not in held: p.role = 'held'; held[p.addr] = p
        s.same_file('.text', held, lambda p: p.addr)
        for un in s.units:
            for p in un.pieces:
                if p.kind == '.text' and p.addr is not None and p.role != 'held': p.role = 'dup' if p.addr in held else 'away'
        s.held_code = held
        # data: a file's stretch in each section is spanned by the pieces only it has
        # (whether a constant is one file's own is asked among our files, as it was before the libraries came: a copy in a library
        #  must not change whose stretch a constant of ours spans; for a library's member all objects count)
        names0 = collections.Counter(p.name for un in s.units if not un.lib for p in un.pieces if p.comdat and p.kind != '.text')
        names1 = collections.Counter(p.name for un in s.units for p in un.pieces if p.comdat and p.kind != '.text')
        for un in s.units:
            un.span = {}; names = names1 if un.lib else names0
            for k in ('.rdata', '.data', '.bss', '.data1'):
                own = [p for p in un.pieces if p.group == k and p.addr and (not p.comdat or names[p.name] == 1)]
                if not own: continue
                # keep to the section the most bytes lie in, and to one cluster (a stray address would stretch the span over other files)
                bysec = collections.Counter()
                for p in own: bysec[s.exe.secname(p.addr), p.addr >= 0x6a7d76] += p.size
                where = bysec.most_common(1)[0][0]
                own = sorted((p for p in own if (s.exe.secname(p.addr), p.addr >= 0x6a7d76) == where), key=lambda p: p.addr)
                i = j = max(range(len(own)), key=lambda q: own[q].size)
                while i > 0 and own[i].addr - (own[i - 1].addr + own[i - 1].size) < 0x400: i -= 1
                while j < len(own) - 1 and own[j + 1].addr - (own[j].addr + own[j].size) < 0x400: j += 1
                un.span[k] = (own[i].addr, own[j].addr + own[j].size)
        first = {}           # the linker keeps the first file's copy: a constant an earlier file has too is that file's, not this one's
        for un in s.order:
            for p in un.pieces:
                if p.comdat and p.name: first.setdefault(p.name, un)
        # a shared constant that touches a file's stretch belongs to it: first the end of each stretch grows (the linker gives a thing
        # many files have to the first of them), then the start
        for k in ('.rdata', '.data', '.bss', '.data1'):
            for side in (1, 0):
                grew = True
                while grew:
                    grew = False
                    taken = sorted((un.span[k][0], un.span[k][1]) for un in s.units if k in un.span); st = [x[0] for x in taken]
                    def free(a, b):
                        i = bisect.bisect_right(st, a) - 1
                        return not (i >= 0 and taken[i][1] > a) and not (i + 1 < len(taken) and taken[i + 1][0] < b)
                    for un in s.order:
                        if k not in un.span: continue
                        lo, hi = un.span[k]
                        for p in un.pieces:
                            if p.group != k or p.addr is None: continue
                            if side and hi <= p.addr < hi + max(p.align, 4) and free(hi, p.addr + p.size): hi = p.addr + p.size; grew = True
                            if not side and (not p.comdat or first.get(p.name, un) is un) and lo - max(p.align, 4) < p.addr + p.size <= lo and p.addr < lo and free(p.addr, lo): lo = p.addr; grew = True
                        if (lo, hi) != un.span[k]:
                            un.span[k] = (lo, hi); taken = sorted((v.span[k][0], v.span[k][1]) for v in s.units if k in v.span); st = [x[0] for x in taken]
        # A shared constant that nobody holds yet: the linker keeps the copy of the first file that has it. If the game has it between what
        # the files before that one and behind it hold, it is that file's.
        L = [un for un in s.order if '.rdata' in un.span]; at = {id(un): i for i, un in enumerate(L)}; far = [0]
        for un in L: far.append(max(far[-1], un.span['.rdata'][1]))                    # where the constants of the files before end
        near = [1 << 32] * (len(L) + 1)
        for i in range(len(L) - 1, -1, -1): near[i] = min(near[i + 1], L[i].span['.rdata'][0])       # where those of the files behind begin
        inside = lambda a: any(un.span['.rdata'][0] <= a < un.span['.rdata'][1] for un in L)
        s.own = set()
        for un in s.order:
            for p in un.pieces:
                if p.group != '.rdata' or p.comdat != 2 or p.addr is None or first.get(p.name) is not un or not p.same or inside(p.addr): continue
                i = at.get(id(un), next((at[id(v)] for v in s.order[un.index:] if id(v) in at), len(L)) if un.index is not None else None)
                if i is not None and far[i] <= p.addr and p.addr + p.size <= near[i + (id(un) in at)]: s.own.add(id(p))
        s.held_data = {}
        for k in ('.rdata', '.data', '.bss', '.data1'):
            spans = sorted((un.span[k][0], un.span[k][1], un) for un in s.units if k in un.span); st = [x[0] for x in spans]
            for un in s.order + [v for v in s.units if v.index is None]:
                for p in un.pieces:
                    if p.kind != k or p.addr is None: continue
                    if not p.plain:
                        if (k, p.addr) not in s.held_data: p.role = 'held'; s.held_data[k, p.addr] = p
                        continue
                    sp = un.span.get(k)
                    if (sp and sp[0] <= p.addr < sp[1] or id(p) in s.own) and (k, p.addr) not in s.held_data: p.role = 'held'; s.held_data[k, p.addr] = p
            s.same_file(k, s.held_data, lambda p: (p.kind, p.addr))
            for un in s.units:
                for p in un.pieces:
                    if p.kind == k and p.addr is not None and p.role != 'held': p.role = 'dup' if (k, p.addr) in s.held_data else 'away'

    def kept_gone(s):
        """pieces without a place in the game that the linker would keep all the same, because something it keeps points at them:
        [(piece, the piece that points at it)]. A real link shifts everything behind such a piece."""
        out = {}; work = [p for un in s.units for p in un.pieces if p.role == 'held' and p.relocs]
        while work:
            p = work.pop(); un = p.unit
            for off, k, t_ in p.relocs:
                y = un.obj.symbols[k]; tg = s.target(un, y); q = None
                if tg[0] == 'piece': q = tg[1]
                elif tg[0] == 'def':
                    D = s.defs.get(tg[1], [])
                    if D and all(pp.addr is None for u2, pp, yy in D): q = min(D, key=lambda d: d[0].index if d[0].index is not None else 1 << 30)[1]
                if q is not None and q.addr is None and id(q) not in out: out[id(q)] = (q, p); work.append(q)
        return list(out.values())

if __name__ == '__main__':      # --libs: with the members of the original libraries, if they are here
    import libs as _LB
    M = Model(_LB.find() if '--libs' in sys.argv else None); P = [p for un in M.units for p in un.pieces]
    print(len(M.units), 'objects,', len(P), 'pieces;', len(M.order), 'files have a place in the link order;', len(M.libunits), 'of the objects are members of the libraries')
    if M.libunits:
        Q = [p for un in M.libunits for p in un.pieces]; c = collections.Counter(p.role for p in Q)
        print('   the libraries\' pieces: ' + ', '.join(f'{r} {c[r]} ({sum(p.size for p in Q if p.role == r):,} bytes)' for r in ('held', 'dup', 'away', 'gone')))
    for k in KINDS:
        Q = [p for p in P if p.kind == k]; c = collections.Counter(p.role for p in Q)
        print(f'{k:7} {len(Q):6} pieces {sum(p.size for p in Q):10,} bytes | ' + ', '.join(f'{r} {c[r]} ({sum(p.size for p in Q if p.role == r):,} bytes)' for r in ('held', 'dup', 'away', 'gone')))
    print('names outside our objects:', len(M.ext), ' names with two addresses:', len(M.clash))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
