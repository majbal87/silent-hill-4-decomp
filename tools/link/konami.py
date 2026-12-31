"""The link as Konami did it (docs/final-link.md, "The complete link"): how far does the REAL link of our objects agree with the game?
  python3 -I tools/link/konami.py            take a new copy of the sources, compile what changed (build.py), link, compare
  python3 -I tools/link/konami.py --keep     use the copy that is there
  python3 -I tools/link/konami.py --no-libs  as if the original libraries were not here (point 1b below)
  SH4_LINK=name ...                          in a folder of your own (work/link-name), as with the other link tools
Writes work/link/real/konami/ (objects, link.rsp, out.exe, out.map, out.pdb), work/link/konami.txt (every finding) and
work/link/konami.tsv (every piece: where the game has it, where the link put it). Prints one screen.
Exit status: 0 the link's file is the game's in every byte.  1 a link was made and it differs (the screen says how far it agrees). That is
so today, and no fault of the sources: final.py is the proof.  2 no link (a file does not compile, a tool failed, the linker refused, or the compiler, wibo or the game's program is missing, or the command was not understood): then nothing printed before is a result.

What is different from final.py (reallink.py). There a file that does not fit is replaced by the original's bytes, names of outside
things are handed over as addresses, merging of identical functions is switched off and pieces the game lacks are taken out beforehand.
Here NOTHING of that is done:
  - every object goes to LINK.EXE 7.0 as the compiler made it (but for point 1c), in the game's file order (model.order), with
    /DEBUG /OPT:REF /OPT:ICF. Names are resolved by names. No address of the game's own part is given to the linker.
  - the linker decides what is kept, what is removed, what is merged and which copy survives.
  - the original libraries stand on the command line in the order the game shows (libs.ORDER), with the SDK's three sample files behind
    our last file (libs.SAMPLES); the linker takes the members it needs and makes the import tables.
These things are still put in, and each is counted and listed:
  1a. NAMES THAT REMOVED CODE ASKED FOR (libs.REMOVED). Konami's objects held functions the linker removed and we do not have. What they
     asked the libraries for shows in the order of the game's libraries and imports. A few objects without a byte name just that.
  1b. WHERE THE ORIGINAL LIBRARIES ARE NOT HERE (tools/link/libs.py says it) a stand-in takes their place: everything behind the game's own part of each group comes from the original as one
     object (libs() below says which stretch under which name). It defines the library names our objects use, at their place in
     that stretch, and where the libraries' bytes point at a public name of ours the stand-in asks for that name (so the linker keeps
     it, as it did for Konami). Import tables, .data1 and the resources are original bytes too. The pieces of the libraries that the
     game's linker merged pieces of OURS into are given as pieces of their own, so that the linker can merge them again (MERGED_INTO_LIB).
     The linker's choice between identical functions depends on every piece of the program, so without the real libraries it means nothing.
  1c. WHAT REMOVED CODE LEFT (removed.tsv). A few small pieces that the game has, constants most of them, belong to functions the linker removed and we do
     not have. They are put into the objects of the files they stand with, before the link; the screen says how many, how long and into how many objects.
  2. OPEN FUNCTIONS. A function of ours whose bytes are not the game's yet has another length and would shift all code behind it. Its
     piece gets the game's bytes (and the links found in them). Only those; they are counted as taken.
  3. NAMES NOBODY DEFINES. A name our objects use and none defines stops the linker. Each is listed as a finding; to see the rest all
     the same, a stand-in gives the name the place the game has it at: as a second name of the public name that stands there, or else
     as a fixed number. Links through such names are counted as taken.
Everything the tool knows about the game's layout comes from model.py, and is used only AFTER the link, to compare.

How the result is read off: the linker's .pdb lists every piece of every object that went into the program (section, offset, size,
checksum, object); these are matched with the object's own sections in order. The .map gives the address of every name. No name is
added to our objects for this.

Counting. A byte is BUILT when it came out of this link from one of our objects, lies at the game's address and equals the game's byte;
from a member of the libraries it counts as Microsoft's.
The bytes of an open function, of the stand-ins and 4-byte links through a name of point 3 are TAKEN. Since one piece too many shifts
everything behind it, the screen also says how many pieces are right APART FROM THE SHIFT: the piece's own bytes are the game's and every
link in it points at the same thing as in the game."""
import sys, os
if os.name == 'nt' and __name__ == '__main__' and not hasattr(sys, 'sh4_windows'): import subprocess, pathlib; sys.exit(subprocess.run([sys.executable, '-I', pathlib.Path(__file__).resolve().parents[2] / 'tools/windows.py', *sys.argv]).returncode)   # on Windows: through tools/windows.py
import sys, os, re, struct, subprocess, pathlib, collections, bisect, shutil, zlib, time, difflib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from model import *
from mkobj import write_obj, TEXT, DATA, RDATA, BSS
import whole as WH, defined, libs as LB
from coff import imports, IMPDIR
os.nice(15)
W = R / 'toolchain/wibo/wibo'; LINK = R / 'toolchain/msvc7.0/Bin/LINK.EXE'
OUTNAME = 'konami'

# ---------------------------------------------------------------------------------------------------------------------------------
# What is the libraries' in the game's file. Each line: the name the stretch goes by for the linker, from, to, alignment, and how the
# border to the game's own part is known. Everything in these stretches is TAKEN.
ENTRY = 0x5778cd                       # the program's entry point (in the C runtime)
def libs():
    return [
        ('.text',     LIBCODE0, 0x5b5a10, 16, 'the libraries\' code: C runtime, D3DX, DirectShow base classes, jump stubs'),
        ('.text$x',   0x5b5ab2, 0x5b6140, 1,  'the libraries\' C++ clean-up code; their exception tables at 0x5d2d50 name 0x5b5ab2 as the first'),
        ('.idata$5',  0x5b7000, 0x5b7268, 4,  'the import address table'),
        ('.rdata',    0x5c9a00, 0x5d2a8c, 32, 'the libraries\' constants; they begin with the C runtime\'s 4294967296.0. The 32-byte line is the libraries\' too (no piece of ours asks for more than 16)'),
        ('.rdata$r',  0x5d2ad0, 0x5d2b68, 4,  'type information of the C runtime\'s classes (behind the debug record)'),
        ('.xdata$x',  0x5d2d50, 0x5d3524, 4,  'the libraries\' exception tables'),
        ('.idata$2',  0x5d3524, 0x5d35ec, 4,  'the import directory'),
        ('.idata$3',  0x5d35ec, 0x5d3600, 4,  'its end'),
        ('.idata$4',  0x5d3600, 0x5d3868, 4,  'the import name table'),
        ('.idata$6',  0x5d3868, 0x5d4302, 2,  'the import names'),
        ('.CRT$XCA',  0x5d5000, 0x5d5008, 4,  'the start-up lists of the C runtime before our C++ files\' entries'),
        ('.CRT$XCZ',  0x5d5024, 0x5d505c, 4,  'and behind them'),
        ('.data',     0x6a2fa4, 0x6a2fc0, 4,  'the libraries\' variables with values: they begin with _fltused and _ldused of the C runtime\'s fpinit.obj (0x9875, 0x9873); the first one library code uses is 0x6a2fb8'),
        ('.data',     0x6a2fc0, 0x6a7d76, 64, 'the same; one piece of them asks for a 64-byte line (the game\'s .data begins at 0x5d5080, ours ask for 16 at most)'),
        ('.bss',      LIBBSS0, 0x13d6200, 8, 'the libraries\' variables without values'),
    ]
# Globals without a value that stand BEHIND the game's own (0x13d6200 to 0x13dc3fc): the C runtime's and D3DX's. The linker places such
# globals in the reverse of the order it met them, so the stand-in for these is the very first object of the link.
LIBCOMMON = [(0x13dc3fc, 0x13dc400), (0x13dc400, 0x13dd800)]
# Pieces of the libraries that the game's linker merged pieces of OURS into (identical bytes, the libraries' copy survived).
# Given as pieces of their own (COMDAT), so that /OPT:ICF can do the same again: (address, size, alignment, what)
MERGED_INTO_LIB = [(0x5ce064, 4, 4, 'the number 0.0'), (0x5d05bc, 4, 4, 'the number 1/65536'), (0x5d274c, 20, 4, 'a table of functions of the DirectShow base classes')]
# Game data inside the game's own part that is never source (model.PICTURES): given as an object of its own, behind the file named.
# (from, to, alignment, the file it follows in the link, what)
GAMEDATA = [(0x5ff7a8, 0x6017d0, 8, 'src/pc/save_data.cpp', 'two pictures (Xbox XPR0, 4,096 bytes each) and the 40 bytes between them, twice the text L"GAME DATA": the save files\' icon and title. Which of save_file.cpp, timer.c and save_data.cpp they are part of is not known')]

class Failed(Exception): pass
at = lambda a: f'_at_{a:08x}'

# ---------------------------------------------------------------------------------------------------------------------------------
def ours(M): return [un for un in M.order if not un.lib]

def census(M):
    """names of our objects: who defines, who uses. Returns (defs {name: [(unit, sym)]}, undef {name: [units]}, common {name: size})"""
    defs = collections.defaultdict(list); undef = collections.defaultdict(list); common = {}
    for un in ours(M):
        for y in un.obj.symbols:
            if not y or y.cls != 2: continue
            if y.sec > 0: defs[y.name].append((un, y))
            elif y.sec == 0:
                if y.value: common[y.name] = max(common.get(y.name, 0), y.value)
                else: undef[y.name].append(un)
    return defs, undef, common

def twice(M, defs):
    """names two objects define so that the linker must refuse (not shared pieces, of which it keeps one)"""
    out = []
    for n, D in defs.items():
        if len(D) < 2: continue
        sel = [un.obj.sections[y.sec - 1].sel for un, y in D]
        if any(s in (0, 1) for s in sel): out.append((n, [un.rel for un, y in D]))
    return out

def public_at(M):
    """{game address: public name of ours that stands there}: held pieces first"""
    out = {}
    for want in ('held', 'away', 'dup'):
        for un in M.order:
            for p in un.pieces:
                if p.addr is None or p.role != want: continue
                for y in p.syms:
                    if y.cls == 2: out.setdefault(p.addr + y.value, (y.name, p))
    return out

def open_functions(M):
    """pieces of code whose bytes are not the game's yet: [(piece, the game's length)]. The game's length: up to the next piece
    the game has behind it (ours or the libraries')."""
    starts = sorted({p.addr for un in M.units for p in un.pieces if p.kind == '.text' and p.plain and p.addr is not None} | {LIBCODE0})
    out = []
    for un in M.order:
        for p in un.pieces:
            if p.group == '.text' and p.role == 'held' and p.data is not None and not p.same:
                nxt = starts[bisect.bisect_right(starts, p.addr)]
                out.append((p, nxt - p.addr))
    return out

def game_links(M, p, g, pub):
    """the links in the game's bytes g of function p: [(offset, symbol index in p's object, type)]. Found by the addresses of the names
    the object knows (its own symbols and what it uses): a 4-byte value that is exactly such an address (or the distance to it
    behind a call or jump). Bytes of g at the links are set to the object's way of writing them (what is added to the name's address)."""
    un = p.unit; byaddr = {}
    for y in un.obj.symbols:
        if not y or y.cls not in (2, 3) or y.name.startswith('.'): continue
        a = M.game_addr(un, y) if (y.sec == 0 or un.bysec.get(y.sec) is not None) else None
        if a is None and y.sec == 0:          # nothing that matches uses the name: the piece that defines it may still have its place
            a = next((q.addr + y2.value for u2, q, y2 in M.defs.get(y.name, []) if q.addr is not None), None)
        if a: byaddr.setdefault(a, y.idx)
    adds = collections.defaultdict(set)          # the additions our own version uses with each name: name + 4 and the like
    for off, k, t in p.relocs:
        y = un.obj.symbols[k]; a = M.game_addr(un, y)
        if a: adds[struct.unpack_from('<i', p.data, off)[0]].add((a, k))
    g = bytearray(g); rel = []; i = 0
    while i <= len(g) - 4:
        v = struct.unpack_from('<I', g, i)[0]; hit = None
        if i and g[i - 1] in (0xe8, 0xe9) or (i > 1 and g[i - 2] == 0x0f and 0x80 <= g[i - 1] <= 0x8f):
            tgt = (p.addr + i + 4 + v) & 0xffffffff
            if tgt in byaddr and T0 <= tgt < T1: hit = (byaddr[tgt], 0x14, 0)
        if hit is None and v in byaddr and v >= 0x5b7000: hit = (byaddr[v], 6, 0)
        if hit is None and v >= 0x5b7000:
            for add, S in adds.items():
                k = next((k for a, k in S if a + add == v), None)
                if k is not None and add: hit = (k, 6, add); break
        if hit: rel.append((i, hit[0], hit[1])); struct.pack_into('<i', g, i, hit[2]); i += 4
        else: i += 1
    return bytes(g), rel

def with_game_bytes(un, repl):
    """a copy of the object in which the sections in repl {section number: (bytes, links)} hold other bytes: appended to the file,
    the section's header and its record in the symbol table pointed at them"""
    b = bytearray(un.obj.b); mach, n, ts, sp, ns, opt, ch = struct.unpack_from('<HHIIIHH', b, 0)
    for num, (data, rel) in repl.items():
        o = 20 + opt + 40 * (num - 1); pos = len(b); b += data; rp = len(b)
        for off, k, t in rel: b += struct.pack('<IIH', off, k, t)
        struct.pack_into('<II', b, o + 16, len(data), pos); struct.pack_into('<I', b, o + 24, rp); struct.pack_into('<H', b, o + 32, len(rel))
        for y in un.obj.symbols:
            if y and y.cls == 3 and y.naux and y.sec == num and y.value == 0 and y.name == un.obj.sections[num - 1].name:
                struct.pack_into('<IHHI', b, sp + 18 * (y.idx + 1), len(data), len(rel), 0, crc(data))
    return bytes(b)

def write_names(path, alias, fixed):
    """an object that only gives names: alias [(name, the name it is a second name of)], fixed [(name, number)]"""
    strtab = bytearray(b'\0\0\0\0'); rec = bytearray(); k = 0
    def nm8(n):
        e = n.encode('latin1')
        if len(e) <= 8: return e.ljust(8, b'\0')
        o = len(strtab); strtab.extend(e + b'\0'); return struct.pack('<II', 0, o)
    targets = {}
    for n, t in alias:
        if t not in targets: targets[t] = k; rec += nm8(t) + struct.pack('<IhHBB', 0, 0, 0, 2, 0); k += 1
    for n, t in alias:      # a weak external: "if nobody defines this name, it is that one" (3 = alias)
        rec += nm8(n) + struct.pack('<IhHBB', 0, 0, 0, 105, 1) + struct.pack('<II', targets[t], 3) + bytes(10); k += 2
    for n, v in fixed: rec += nm8(n) + struct.pack('<IhHBB', v & 0xffffffff, -1, 0, 2, 0); k += 1
    struct.pack_into('<I', strtab, 0, len(strtab))
    pathlib.Path(path).write_bytes(struct.pack('<HHIIIHH', 0x14c, 0, 0, 20, k, 0, 0) + bytes(rec) + bytes(strtab))

def read_pdb(path):
    """the linker's list of what went into the program: (objects [(library file or object file, name)], pieces [(section, offset, size, object index, checksum)])"""
    b = pathlib.Path(path).read_bytes()
    if b[:32] != b'Microsoft C/C++ MSF 7.00\r\n\x1aDS\0\0\0': raise Failed(f'{path} is not a .pdb of the kind LINK 7.0 writes')
    bs, fpm, nblk, dirsz, unk, dirmap = struct.unpack_from('<6I', b, 32)
    blocks = lambda L, size: b''.join(b[x * bs:(x + 1) * bs] for x in L)[:size]
    d = blocks(struct.unpack_from(f'<{-(-dirsz // bs)}I', b, dirmap * bs), dirsz)
    ns = struct.unpack_from('<I', d, 0)[0]; sizes = struct.unpack_from(f'<{ns}I', d, 4); pos = 4 + 4 * ns; dbi = None
    for i, s in enumerate(sizes):
        n = 0 if s == 0xffffffff else -(-s // bs)
        if i == 3: dbi = blocks(struct.unpack_from(f'<{n}I', d, pos), s)
        pos += 4 * n
    if dbi is None or struct.unpack_from('<iI', dbi, 0) != (-1, 19990903): raise Failed(f'{path}: the list of pieces has a form this tool does not know')
    modsz, consz = struct.unpack_from('<ii', dbi, 24); p = 64; mods = []
    while p < 64 + modsz:
        e = dbi.index(b'\0', p + 64); name = dbi[p + 64:e].decode('latin1'); e2 = dbi.index(b'\0', e + 1); mods.append((dbi[e + 1:e2].decode('latin1').replace('\\', '/').split('/')[-1].lower(), name)); p = e2 + 1; p += -p % 4
    p = 64 + modsz
    if struct.unpack_from('<I', dbi, p)[0] != 0xf12eba2d: raise Failed(f'{path}: the list of pieces has a form this tool does not know')
    cons = []
    for i in range((consz - 4) // 28):
        sec, _, off, size, ch, mod, _, dcrc, rcrc = struct.unpack_from('<HHiiIHHII', dbi, p + 4 + 28 * i); cons.append((sec, off, size, mod, dcrc))
    return mods, cons

def read_map(path):
    """the linker's map: {(object, name): address} and {name: address} for public names"""
    by = {}; pub = {}; static = False
    for l in pathlib.Path(path).read_text(errors='replace').splitlines():
        if l.strip() == 'Static symbols': static = True; continue
        q = l.split()
        if len(q) < 4 or not re.fullmatch(r'[0-9a-f]{4}:[0-9a-f]{8}', q[0]) or not re.fullmatch(r'[0-9a-f]{8}', q[2]): continue
        a = int(q[2], 16); obj = q[-1]
        by[obj, q[1]] = a
        if not static: pub[q[1]] = (a, obj)
    return by, pub

# ---------------------------------------------------------------------------------------------------------------------------------
class Link: pass

def prepare(M, D, say):
    """write everything the linker gets into D. Returns a Link with what was done (for the comparison and the count)."""
    exe = M.exe; K = Link(); K.D = D; K.real = M.L is not None
    K.defs, undef, K.common = census(M); K.twice = twice(M, K.defs); K.pub = public_at(M)
    K.nobody = []; K.libnames = {}; K.parts = []; K.libuse = []; K.given_names = set(); K.taken = []; K.first = []; K.last = []; K.opts = []
    K.open = open_functions(M)
    if K.real: libraries(M, D, K)
    else: stand_in(M, D, K, undef)
    # ---- our objects: as they are, but for the open functions
    repl = collections.defaultdict(dict); K.open_links = {}
    for p, glen in K.open:
        g, rel = game_links(M, p, exe.rd(p.addr, glen), K.pub); repl[id(p.unit)][p.sec.num] = (g, rel); K.open_links[id(p)] = (glen, len(rel))
    K.objname = {(un.member if un in M.samples else un.lib.lower(), un.member): un for un in M.libunits if not un.stub}      # (library file, name of the member): how the linker's .pdb names it
    rsp = ['/NOLOGO', '/NODEFAULTLIB', '/INCREMENTAL:NO', '/SUBSYSTEM:WINDOWS', '/BASE:0x400000', '/FIXED', '/OPT:REF', '/OPT:ICF', '/DEBUG', '/PDB:' + WH.pdb()[0], '/MAP:out.map', '/OUT:out.exe', *K.opts, *K.first]
    placed = set()
    for un in ours(M):
        f = f'{un.index:03d}_' + re.sub(r'\W+', '_', un.rel[4:]) + '.obj'; K.objname[f.lower(), f] = un
        (D / f).write_bytes(with_game_bytes(un, repl[id(un)]) if id(un) in repl else un.obj.b); rsp.append(f)
        for i, (after, names, what) in enumerate(LB.REMOVED if K.real else ()):
            if un.rel == after: write_obj(D / f'removed_{i}.obj', [], [(n, 0, 0, 2) for n in names]); rsp.append(f'removed_{i}.obj')
        for a, b, al, after, what in GAMEDATA:
            if un.rel == after:
                write_obj(D / f'gamedata_{a:08x}.obj', [dict(name='.data', flags=DATA, align=al, data=exe.rd(a, b - a))], [(f'_gamedata_{a:08x}', 1, 0, 2)]); rsp.append(f'gamedata_{a:08x}.obj'); placed.add(a)
    if len(placed) != len(GAMEDATA): raise Failed('GAMEDATA names a file that is not in the link')
    (D / 'link.rsp').write_text('\n'.join(rsp + K.last) + '\n')
    return K

def libraries(M, D, K):
    """The original libraries on the command line, as Konami had them (libs.ORDER). Nothing of them is given in another way: the linker takes
    the members it needs, and makes the import tables. Of the original's bytes only the resources are put in (and what prepare() lists)."""
    for un in M.samples: (D / un.member).write_bytes(un.obj.b)
    for n in LB.ORDER: shutil.copyfile(M.L[n], D / n)
    K.taken, missing = LB.take(LB.objects(M), M.L)
    where = {n: M.ext.get(n) for n in missing}
    K.nobody = [(n, a, sorted({u.rel for u in M.units if any(y and y.name == n for y in u.obj.symbols)}), 'given the number ' + (hex(a) if a else '0')) for n, a in where.items()]
    write_names(D / 'names.obj', [], [(n, a or 0) for n, a in where.items()]); K.given_names = set(missing)
    try: extra = WH.inputs(M, D, [], data1=False)      # the resources, the stand-in RPCRT4.dll
    except WH.Failed as e: raise Failed(str(e))
    K.last = [un.member for un in M.samples] + LB.ORDER + (['names.obj'] if missing else []) + extra

def stand_in(M, D, K, undef):
    """the libraries' bytes from the original, as one stand-in object (when the libraries are not here)"""
    exe = M.exe; defs = K.defs; common = K.common; pub = K.pub
    K.opts = ['/MERGE:.xdata=.rdata', '/MERGE:.CRT=.data', '/ENTRY:entry_point']; K.first = ['libs_first.obj']
    # ---- the libraries' stand-in: its stretches, cut where a piece of ours was merged into the libraries
    parts = []                                   # [name, from, to, align, comdat, what]
    for nm, a, b, al, what in libs():
        cut = sorted(x for x in MERGED_INTO_LIB if a <= x[0] < b); pos = a
        for ca, cs, cal, cwhat in cut:
            if ca > pos: parts.append([nm, pos, ca, al if pos == a else 1, 0, what])
            parts.append([nm, ca, ca + cs, cal, 2, cwhat]); pos = ca + cs
        if pos < b: parts.append([nm, pos, b, al if pos == a else 1, 0, what])
    K.parts = parts; starts = [x[1] for x in parts]
    def part_of(a):
        i = bisect.bisect_right(starts, a) - 1
        return i if i >= 0 and a < parts[i][2] else None
    inlib = lambda a: a is not None and (part_of(a) is not None or any(x <= a < y for x, y in LIBCOMMON) or WH.DATA1[0] <= a < WH.DATA1[1])
    # ---- names nobody defines
    nobody = sorted(n for n in undef if n not in defs and n not in common)
    libsyms = []; alias = []; fixed = []
    for n in nobody:
        a = M.ext.get(n)
        if n in ('__fltused', '__except_list'): fixed.append((n, 0x9875 if n == '__fltused' else 0)); K.libnames[n] = None; continue
        if inlib(a): K.libnames[n] = a; libsyms.append((n, a)); continue
        # a name of the game's own part that no object defines: a finding
        if a is None: fixed.append((n, 0)); how = 'no address known (nothing that matches uses it): given the number 0'
        elif a in pub and pub[a][0] != n: alias.append((n, pub[a][0])); how = f'given as a second name of {plain(pub[a][0])} ({pub[a][1].unit.rel[4:]}), which stands there'
        else: fixed.append((n, a)); how = 'no public name of ours stands there: given as a fixed number'
        K.nobody.append((n, a, sorted({u.rel for u in undef[n]}), how))
    K.given_names = {n for n, t in alias} | {n for n, v in fixed if n not in ('__fltused', '__except_list')}
    # ---- the libraries' bytes, and what in them points at a public name of ours
    secs = []; syms = []; uses = []; seen = {}; own = {x[0] for x in MERGED_INTO_LIB}
    code = (LIBCODE0, 0x5b5a10)
    for i, (nm, a, b, al, comdat, what) in enumerate(parts):
        k = PART.get(nm.split('$')[0], '.rdata'); fl = 0xC0000040 if nm.startswith('.idata') else {'.text': TEXT, '.rdata': RDATA, '.data': DATA, '.bss': BSS}[k]
        sec = dict(name=nm, flags=fl, align=al, comdat=comdat)
        if k == '.bss': sec['size'] = b - a
        else:
            d = bytearray(exe.rd(a, b - a))
            if len(d) != b - a: raise Failed(f'the game has no bytes for {a:#x}-{b:#x}')
            rel = []; j = 0
            if not nm.startswith('.idata'):
                while j <= len(d) - 4:
                    v = struct.unpack_from('<I', d, j)[0]; hit = None
                    if nm == '.text' and j and d[j - 1] in (0xe8, 0xe9):
                        t = (a + j + 4 + v) & 0xffffffff
                        if T0 <= t < LIBCODE0 and t in pub and pub[t][1].kind == '.text': hit = (t, 0x14)
                    if hit is None and v in pub and not inlib(v) and (pub[v][1].comdat or pub[v][1].kind == '.text') and (0x5b7280 <= v < BSS1 or (nm != '.text' and T0 <= v < LIBCODE0 and j % 4 == 0)): hit = (v, 6)
                    if hit is None and v in own and not (a <= v < b): hit = (v, 6)        # a piece of the libraries given by itself
                    if hit and hit[0] in own:
                        rel.append((j, f'_lib_{hit[0]:08x}', 6)); struct.pack_into('<I', d, j, 0); j += 4
                    elif hit:
                        n = pub[hit[0]][0]
                        if n not in seen: seen[n] = 1; uses.append((n, 0, 0, 2))
                        rel.append((j, n, hit[1])); struct.pack_into('<I', d, j, 0); K.libuse.append((a + j, n, hit[0], pub[hit[0]][1])); j += 4
                    else: j += 1
            sec['data'] = bytes(d); sec['relocs'] = rel
        secs.append(sec)
        syms.append((f'_lib_{a:08x}', i + 1, 0, 2))
    for n, a in libsyms:
        i = part_of(a)
        if i is not None: syms.append((n, i + 1, a - parts[i][1], 2))
    syms.append(('_entry_point', part_of(ENTRY) + 1, ENTRY - parts[part_of(ENTRY)][1], 2))
    write_obj(D / 'libs.obj', secs, syms + uses)
    # the libraries' globals behind ours: the first object of the link (see LIBCOMMON). A global is a name without a section whose value is its size.
    first = [(f'_lib_{a:08x}', 0, b - a, 2) for a, b in LIBCOMMON]
    for n, a in libsyms:
        if part_of(a) is None and not (WH.DATA1[0] <= a < WH.DATA1[1]): raise Failed(f'{n} at {a:#x}: a name inside the libraries\' globals; this tool gives those as two blocks only')
    write_obj(D / 'libs_first.obj', [], first)
    write_names(D / 'names.obj', alias, fixed)
    try: extra = WH.inputs(M, D, [a for n, a in libsyms if WH.DATA1[0] <= a < WH.DATA1[1]])      # .data1, the resources, the stand-in RPCRT4.dll
    except WH.Failed as e: raise Failed(str(e))
    K.last = ['libs.obj', 'names.obj'] + extra

def run(K, say):
    D = K.D; t = time.time()
    for turn in range(2):          # twice into the same .pdb: the game's debug record has age 2
        p = subprocess.run([W, LINK, '@link.rsp'], cwd=D, capture_output=True, text=True, errors='replace')
        if p.returncode: break
    K.messages = [l for l in (p.stdout + p.stderr).splitlines() if l.strip() and 'LNK4099' not in l]; K.seconds = time.time() - t
    (D / 'link.log').write_text('\n'.join(K.messages) + '\n')
    if p.returncode or not all(f.exists() for f in (D / 'out.exe', D / 'out.map', WH.pdb()[1])):
        for l in K.messages[:40]: say('   LINK:', l[:300])
        raise Failed(f'LINK.EXE gave no program (exit {p.returncode}, {len(K.messages)} messages, all in {D}/link.log; the command is in {D}/link.rsp)')
    shutil.copyfile(WH.pdb()[1], D / 'out.pdb')


def read_result(M, K):
    """where every piece went. Sets on K:
      landed {id(piece): address}   pieces of ours that are in the program as themselves
      named  {id(piece): address}   pieces of ours whose name is in the program: itself, or the survivor it was merged into
      libat  [(game from, to, landed address or None, group, comdat, what)]   the stand-in's stretches (and the game data's)
      where  sorted [(address, end, piece)] of landed pieces;  cname {name: (address, object)} every public name"""
    D = K.D; out = K.out = Exe(D / 'out.exe'); base = [va for nm, va, rs, ro, fl, vs in out.sec]
    mods, cons = read_pdb(D / 'out.pdb'); K.by, K.cname = read_map(D / 'out.map')
    bymod = collections.defaultdict(list)
    for sec, off, size, mod, dcrc in cons:
        if 1 <= sec <= len(base): bymod[mods[mod]].append((base[sec - 1] + off, size, dcrc, out.sec[sec - 1][0]))
    K.landed = {}; K.named = {}; K.unmatched = []
    order = {g: i for i, g in enumerate(GROUPS)}
    for f, un in K.objname.items():
        mf = f[1] if f[0] == f[1].lower() else f'{f[0][:-4]}:' + f[1].replace('\\', '/').split('/')[-1]          # how the map names it: libcmt:fpinit.obj
        C = sorted(bymod.get(f, [])); P = sorted(un.pieces, key=lambda p: (order[p.group], p.sec.num)); j = 0
        names = {}
        for p in un.pieces if un.lib else ():
            for y in p.syms:
                if (mf, y.name) in K.by: names.setdefault((K.by[mf, y.name] - y.value, p.size), p)
        for a, size, dcrc, sec in C:
            if dcrc == 0 and un.lib:      # the compilers of some library members wrote no checksums: by the names in the map, then by the size
                p = names.get((a, size)) or next((p for p in P if p.size == size and p.kind.replace('.bss', '.data') == sec and id(p) not in K.landed and not any((mf, y.name) in K.by for y in p.syms)), None)
                if p is not None and id(p) not in K.landed: K.landed[id(p)] = a
                else: K.unmatched.append((mf, a, size))
                continue
            while j < len(P):
                p = P[j]; j += 1
                if size == (K.open_links[id(p)][0] if id(p) in K.open_links else p.size) and (p.data is None or id(p) in K.open_links or dcrc == crc(p.data)): K.landed[id(p)] = a; break
            else: K.unmatched.append((mf, a, size))
        for p in un.pieces:
            for y in p.syms:
                if (mf, y.name) in K.by: K.named[id(p)] = K.by[mf, y.name] - y.value; break
            if id(p) in K.landed: K.named[id(p)] = K.landed[id(p)]
    for f, un in K.objname.items():
        for q in un.pieces:
            l = K.landed.get(id(q))
            if l is None or q.data is None or id(q) in K.open_links: continue
            for off, k, t in q.relocs:
                y = un.obj.symbols[k]; tp = un.bysec.get(y.sec) if y.sec > 0 else None
                if tp is None or id(tp) in K.named or tp.kind != '.text': continue
                v = struct.unpack_from('<I', out.rd(l + off, 4), 0)[0]; add = struct.unpack_from('<i', q.data, off)[0]
                K.named[id(tp)] = ((l + off + 4 + v if t == 0x14 else v) - add - y.value) & 0xffffffff
    K.libat = []
    for nm, a, b, al, comdat, what in K.parts:      # by their names in the map (a merged piece has its name at the survivor's place)
        w = K.cname.get(f'_lib_{a:08x}'); K.libat.append((a, b, w[0] if w else None, nm, comdat, what))
    for a, b, al, after, what in GAMEDATA:
        w = K.cname.get(f'_gamedata_{a:08x}'); K.libat.append((a, b, w[0] if w else None, '.data', 0, what))
    K.where = sorted(((a, a + p.size, p) for un in K.objname.values() for p in un.pieces for a in [K.landed.get(id(p))] if a is not None), key=lambda x: x[:2])

def pow2(n):
    a = 1
    while a < n and a < 32: a *= 2
    return a

def compare(M, K):
    """the findings, as fields of the object returned (text_of and the screen print them)"""
    exe = M.exe; out = K.out; N = Link(); pieces = [p for un in sorted(K.objname.values(), key=lambda un: 1 << 30 if un.index is None else un.index) for p in un.pieces]
    size_of = lambda p: K.open_links[id(p)][0] if id(p) in K.open_links else p.size
    holder = {}                                   # (kind, game address) -> the piece that holds it in the game
    for p in pieces:
        if p.role == 'held': holder[p.kind, p.addr] = p
    wst = [w[0] for w in K.where]
    def piece_at(a):
        i = bisect.bisect_right(wst, a) - 1
        return K.where[i][2] if i >= 0 and a < K.where[i][1] else None
    N.piece_at = piece_at
    # ---- 1. every piece: the game's side (held, away, dup, gone) against ours (own place, merged into another, not there)
    N.both = []; N.extra = []; N.lost = []; N.here_only = []; N.there_only = []; N.name_only_game = []; N.name_only_ours = []
    for p in pieces:
        l = K.landed.get(id(p)); n = K.named.get(id(p))
        if p.role in ('held', 'away'):
            if l is not None: N.both.append((p, l))
            elif p.role == 'held' and n is not None: N.there_only.append((p, n, piece_at(n)))      # the game keeps this copy, ours merged it into another
            elif p.role == 'held': N.lost.append(p)
        elif p.role == 'dup':
            h = holder.get((p.kind, p.addr))
            if l is not None: N.here_only.append((p, l, h))                                         # ours keeps this copy, the game merged it into h
            elif n is None: N.name_only_game.append(p)
        else:
            if l is not None: N.extra.append((p, l))
            elif n is not None: N.name_only_ours.append((p, n))
    into = {n for p, n, q in N.there_only}
    N.other_copy = [(p, l) for p, l in N.extra if l in into]; N.extra = [(p, l) for p, l in N.extra if l not in into]
    # ---- 2. merging: for every address of the game that several of our pieces share, does our link keep the same copy?
    cls = collections.defaultdict(list)
    for p in pieces:
        if p.addr is not None and p.role in ('held', 'dup') and p.comdat: cls[p.kind, p.addr].append(p)
    N.classes = []        # (address, the game's keeper or None, members, our keepers [(piece, address)], same?)
    for (k, a), mem in sorted(cls.items(), key=lambda x: x[0][1]):
        names = {q.name for q in mem}
        if len({(q.unit.rel, q.sec.num) for q in mem}) < 2 or (len(names) < 2 and '' not in names and all(q.comdat == 2 for q in mem)): continue    # one piece, or one shared name many files have: not merging (see 7)
        h = holder.get((k, a)); alive = [(q, K.named[id(q)]) for q in mem if id(q) in K.named]
        keep = sorted({(id(piece_at(x)), x) for q, x in alive if piece_at(x) is not None})
        keepers = [(piece_at(x), x) for i_, x in keep]
        same = len(keepers) == 1 and (h is None or keepers[0][0] is h) and len(alive) == len(mem)
        N.classes.append((a, k, h, mem, keepers, same, len(alive)))
    # ---- 3. shared things (one name in many files, kept once: the first file's that has it). Where the game has it tells which file
    #         was the first there: the file whose own pieces stand around it.
    N.copy = []
    for g in ('.text', '.rdata'):
        allh = sorted((q.addr, q.unit.index, q) for q in pieces if q.group == g and q.role == 'held' and q.unit.index is not None)
        # the pieces that stand in the order of the files (the longest such run): they say whose stretch an address is in
        tails = []; idx = []; back = [None] * len(allh)
        for i_, (a_, ui, q) in enumerate(allh):
            j = bisect.bisect_right(tails, ui)
            if j == len(tails): tails.append(ui); idx.append(i_)
            else: tails[j] = ui; idx[j] = i_
            back[i_] = idx[j - 1] if j else None
        keep = set(); i_ = idx[-1] if idx else None
        while i_ is not None: keep.add(i_); i_ = back[i_]
        anc = [x for i_, x in enumerate(allh) if i_ in keep]; aa = [x[0] for x in anc]; inrun = {id(x[2]) for x in anc}
        for q, l in N.both + [(x[0], x[1]) for x in N.here_only]:
            if q.group != g or q.comdat != 2 or not q.name or id(q) in inrun or q.unit.index is None: continue
            i = bisect.bisect_right(aa, q.addr); A = anc[i - 1] if i else None; B = anc[i] if i < len(anc) else None
            if q.role == 'dup':
                h = holder.get((q.kind, q.addr))
                if h is not None and h.name == q.name and h.unit is not q.unit: N.copy.append((q, l, h.unit, h.unit))
                continue
            if B is not None and not ((A[1] if A is not None else 0) <= q.unit.index <= B[1]): N.copy.append((q, l, A[2].unit if A is not None else M.order[0], B[2].unit))
    # ---- 4. the layout: pieces both have, in the order of OUR program; between two neighbours the game must have the same distance
    chain = collections.defaultdict(list)
    for p, l in N.both:
        if not (p.kind == '.bss' and p.addr >= COMMON0): chain[p.group].append((l, l + size_of(p), p.addr, p.addr + size_of(p), p.align, p))
    for a, b, w, nm, comdat, what in K.libat:
        if w is not None and not comdat: chain[nm if nm in GROUPS else '.rdata' if nm.startswith(('.rdata', '.idata')) else nm].append((w, w + b - a, a, b, 1, None))
    gone_here = collections.defaultdict(list)      # pieces the game has at their own place and our link has not there
    for p in N.lost: gone_here[p.group].append((p.addr, p, 'dropped by our link'))
    for p, n, q in N.there_only: gone_here[p.group].append((p.addr, p, 'merged by our link into ' + (f'{q.unit.rel[4:]}: {q.nice()[:40]}' if q is not None else 'a piece of the libraries')))
    N.holes = collections.defaultdict(list); N.inplace = collections.Counter(); N.total = collections.Counter(); N.first = {}
    for g, C in chain.items():
        C.sort(key=lambda c: c[0]); G = sorted(gone_here.get(g, []), key=lambda x: x[0]); gs = [x[0] for x in G]; prev = None
        for c in C:
            l, le, a, ae, al, p = c
            if p is not None:
                N.total[g] += 1; N.inplace[g] += l == a
                if l != a and g not in N.first: N.first[g] = (a, l - a, p)
            if prev is not None:
                exp = prev[3] + (-prev[3] % al) if p is not None else prev[3]
                if a != exp and a - prev[3] != l - prev[1] and not (p is None and 0 <= a - prev[3] < 64):
                    why = [x for x in G[bisect.bisect_left(gs, prev[3]):bisect.bisect_left(gs, a)]] if a > exp else []
                    N.holes[g].append((prev, c, a - exp, why, a - exp - sum(size_of(x[1]) for x in why)))
            prev = c
    # ---- 5. globals without a value: the linker places each by itself
    N.commons = []
    for n, size in K.common.items():
        w = K.cname.get(n)
        if w and n in M.ext: N.commons.append((w[0], M.ext[n], n, size))
    N.commons.sort(); N.common_holes = []; prev = None
    for w, a, n, size in N.commons:
        if prev is not None:
            exp = prev[1] + prev[3]; exp += -exp % pow2(size)
            if a != exp: N.common_holes.append((prev, (w, a, n, size), a - exp))
        prev = (w, a, n, size)
    # ---- 6. game address -> where the same thing is in our program
    span = sorted((p.addr, p.addr + size_of(p), l - p.addr) for p, l in N.both)
    span += [(a, b, w - a) for a, b, w, nm, comdat, what in K.libat if w is not None]
    span += [(a, a + size, w - a) for w, a, n, size in N.commons]
    for a, b in () if K.real else LIBCOMMON:
        if f'_lib_{a:08x}' in K.cname: span.append((a, b, K.cname[f'_lib_{a:08x}'][0] - a))
    span += ([] if K.real else [(WH.DATA1[0], WH.DATA1[1], 0)]) + [(WH.RSRC[0], WH.RSRC[1], 0), (0x5b7280, 0x5b729c, 0), (WH.RSDS[0], WH.RSDS[1], 0)]
    for p in pieces:                              # a piece our link merged or keeps under another roof: the game's address stands for where its name is in ours
        if p.addr is not None and id(p) in K.named and id(p) not in K.landed: span.append((p.addr, p.addr + p.size, K.named[id(p)] - p.addr))
    for p, l, h in N.here_only: span.append((p.addr, p.addr + p.size, l - p.addr))
    if K.real:      # the import tables are the linker's own: an entry stands for the function it imports; a jump stub goes by its name
        N.imports = imports_of(M, K); G, W = N.imports
        for dll, fs in G.items():
            for n, (ea, na) in fs.items():
                if n in W.get(dll, {}): span.append((ea, ea + 4, W[dll][n][0] - ea))
        span += [(p.addr, p.addr + p.size, K.cname[p.name or p.syms[0].name][0] - p.addr) for un in M.libunits if un.stub for p in un.pieces if p.addr is not None and p.syms[0].name in K.cname]
    span.sort(); sst = [x[0] for x in span]
    def ours(a):
        """where our program has what the game has at a: every answer there is (merged pieces have several), or []"""
        i = bisect.bisect_right(sst, a) - 1; r = []
        while i >= 0 and span[i][0] > a - 0x200000:
            if span[i][0] <= a < span[i][1]: r.append(a + span[i][2])
            elif r or i < bisect.bisect_right(sst, a) - 400: break
            i -= 1
        return r
    N.ours = ours
    # ---- 7. every piece both have: its bytes, and where its links point
    N.right = collections.Counter(); N.wrong = []; mark = {}; N.given_links = 0; N.right_bytes = [0, 0]; N.own_bytes = [sum(p.size for p in pieces if p.role == 'held' and p.data is not None and bool(p.unit.lib) == b) for b in (False, True)]
    for p, l in N.both:
        if p.data is None: N.right[p.group] += 1; continue
        if id(p) in K.open_links:
            continue
        g = exe.rd(p.addr, p.size).ljust(p.size, b'\0'); w = out.rd(l, p.size).ljust(p.size, b'\0'); bad = []; skip = set(); un = p.unit      # (a section's last zero bytes may not be in the file)
        for off, k, t in p.relocs:
            y = un.obj.symbols[k]; skip.update(range(off, off + 4))
            vg = struct.unpack_from('<I', g, off)[0]; vw = struct.unpack_from('<I', w, off)[0]
            tg = (p.addr + off + 4 + vg) & 0xffffffff if t == 0x14 else vg + (0x400000 if t == 7 else 0)
            tw = (l + off + 4 + vw) & 0xffffffff if t == 0x14 else vw + (0x400000 if t == 7 else 0)
            want = ours(tg)
            if tw not in want and not (not want and tg == tw): bad.append((off, y.name, tg, tw, want[0] if want else None))
        same = all(g[i] == w[i] for i in range(p.size) if i not in skip)
        if same and not bad: N.right[p.group] += 1; N.right_bytes[bool(un.lib)] += p.size
        else: N.wrong.append((p, l, same, bad))
        if l == p.addr:
            o = exe.off(p.addr)
            if o is None: continue
            for i in range(len(exe.rd(p.addr, p.size))): mark[o + i] = (3 if un.lib else 1) if g[i] == w[i] else 2
            for off, k, t in p.relocs:
                if un.obj.symbols[k].name in K.given_names:
                    N.given_links += 1
                    for i in range(off, off + 4): mark.pop(o + i, None)
    N.mark = mark
    # ---- 8. who points at what: in our link, at the pieces the game does not have; in the game, at the pieces our link dropped
    want = {id(p) for p, l in N.extra}; N.pointed = collections.defaultdict(list)
    for a, e, q in K.where:
        un = q.unit
        for off, k, t in q.relocs:
            y = un.obj.symbols[k]; T = []
            if y.sec > 0 and un.bysec.get(y.sec) is not None: T = [un.bysec[y.sec]]
            elif y.name in K.defs: T = [u2.bysec[y2.sec] for u2, y2 in K.defs[y.name] if u2.bysec.get(y2.sec) is not None]
            for tp in T:
                if id(tp) in want and tp is not q and q not in N.pointed[id(tp)]: N.pointed[id(tp)].append(q)
    for a, n, t, tp in K.libuse:
        if id(tp) in want: N.pointed[id(tp)].append(None)
    lostat = {p.addr: p for p in N.lost if p.kind == '.text'}; N.game_refs = collections.defaultdict(list)
    if lostat:
        for nm, va, rs, ro, fl, vs in exe.sec[:3]:
            d = exe.b[ro:ro + rs]; code = nm == '.text'
            for tgt in lostat:
                key = struct.pack('<I', tgt); i = d.find(key)
                while i >= 0: N.game_refs[tgt].append(va + i); i = d.find(key, i + 1)
            if code:
                i = d.find(b'\xe8')
                while i >= 0 and i < len(d) - 4:
                    tgt = (va + i + 5 + struct.unpack_from('<i', d, i + 1)[0]) & 0xffffffff
                    if tgt in lostat: N.game_refs[tgt].append(va + i + 1)
                    i = d.find(b'\xe8', i + 1)
                i = d.find(b'\xe9')
                while i >= 0 and i < len(d) - 4:
                    tgt = (va + i + 5 + struct.unpack_from('<i', d, i + 1)[0]) & 0xffffffff
                    if tgt in lostat: N.game_refs[tgt].append(va + i + 1)
                    i = d.find(b'\xe9', i + 1)
    held = sorted((p.addr, p.addr + p.size, p) for p in pieces if p.role == 'held'); hst = [h[0] for h in held]
    def game_piece(a):
        i = bisect.bisect_right(hst, a) - 1
        while i >= 0 and i > bisect.bisect_right(hst, a) - 30:
            if held[i][0] <= a < held[i][1]: return held[i][2]
            i -= 1
        return None
    N.game_piece = game_piece
    # ---- 9. the bytes of the file, address by address
    N.bytes = []; cls_ = lambda a: None
    regs = [('code, the game', T0, LIBCODE0), ('code, libraries and side groups', LIBCODE0, T1), ('.rdata', 0x5b7000, 0x5b7000 + 0x1d302), ('.data (the bytes in the file)', D0, D1), ('.data1', *WH.DATA1), ('.rsrc', *WH.RSRC)]
    for nm, a, b in regs:
        g = exe.rd(a, b - a); w = out.rd(a, b - a); w = w + bytes(len(g) - len(w)); eq = sum(1 for x, y in zip(g, w) if x == y)
        o = exe.off(a); built = sum(1 for i in range(o, o + b - a) if mark.get(i) == 1); lib = sum(1 for i in range(o, o + b - a) if mark.get(i) == 3); differ = sum(1 for i in range(o, o + b - a) if mark.get(i) == 2)
        N.bytes.append((nm, b - a, eq, built, lib))
    return N

def imports_of(M, K):
    """(the game's, our link's): {dll: {function name or number: (its entry in the address table, its name in the table of names)}}"""
    def table(e, d): return {('ole32.dll' if dll == 'dshow.dll' else dll): {n or h: (a, na) for n, h, a, na in fs} for dll, fs in imports(e, d)}
    pe = u(K.out.b, 'I', 60)[0]; return table(M.exe, IMPDIR), table(K.out, 0x400000 + u(K.out.b, 'I', pe + 24 + 96 + 8)[0])

def ms_qsort(a, comp):
    """qsort of the C runtime LINK.EXE 7.0 uses (MSVCR70.DLL, read from its code at 0x7c00317f), on a Python list. Not a stable sort:
    where equal pieces end up depends on the whole list. comp(x, y) -> int."""
    def swap(i, j):
        if i != j: a[i], a[j] = a[j], a[i]
    if len(a) < 2: return
    stack = []; lo = 0; hi = len(a) - 1
    while True:
        size = hi - lo + 1
        if size <= 8:                              # short stretches: the largest goes to the end, again and again
            h = hi
            while h > lo:
                mx = lo
                for q in range(lo + 1, h + 1):
                    if comp(a[q], a[mx]) > 0: mx = q
                swap(mx, h); h -= 1
        else:
            mid = lo + size // 2
            if comp(a[lo], a[mid]) > 0: swap(lo, mid)
            if comp(a[lo], a[hi]) > 0: swap(lo, hi)
            if comp(a[mid], a[hi]) > 0: swap(mid, hi)
            loguy = lo; higuy = hi
            while True:
                if mid > loguy:
                    while True:
                        loguy += 1
                        if not (loguy < mid and comp(a[loguy], a[mid]) <= 0): break
                if mid <= loguy:
                    while True:
                        loguy += 1
                        if not (loguy <= hi and comp(a[loguy], a[mid]) <= 0): break
                while True:
                    higuy -= 1
                    if not (higuy > mid and comp(a[higuy], a[mid]) > 0): break
                if higuy < loguy: break
                swap(loguy, higuy)
                if mid == higuy: mid = loguy
            higuy += 1
            if mid < higuy:
                while True:
                    higuy -= 1
                    if not (higuy > mid and comp(a[higuy], a[mid]) == 0): break
            if mid >= higuy:
                while True:
                    higuy -= 1
                    if not (higuy > lo and comp(a[higuy], a[mid]) == 0): break
            if higuy - lo >= hi - loguy:
                if lo < higuy: stack.append((lo, higuy))
                if loguy < hi: lo = loguy; continue
            else:
                if loguy < hi: stack.append((loguy, hi))
                if lo < higuy: hi = higuy; continue
        if not stack: return
        lo, hi = stack.pop()

def merge_rule(M, K):
    """Which copy of identical pieces LINK.EXE 7.0 keeps (/OPT:ICF), emulated; compared with what the linker did in this link.
    The rule (LINK.EXE's code at 0x448320, and tools/link/experiments/icf_rule.py: 280 of 280 merged groups in 30 test links):
      1. every COMDAT piece of code or constants is put on a list of its group (.text, .rdata ...) as it is READ: objects in command-line
         order, a piece's place in its object; of a name many files have only the first copy. Pieces /OPT:REF removes later are on it too.
      2. the list is sorted with qsort by (number of links in the piece, size).
      3. among equal ones the first IN THE SORTED LIST that is alive survives; later identical ones are merged into it.
    Returns (objects from which the linker kept exactly the functions the rule keeps, objects with functions, merged places)."""
    i32 = lambda x: (x & 0xffffffff) - (1 << 32) if x & 0x80000000 else x & 0xffffffff
    E = []; seen = set(); byname = {(un.lib, un.member): un for un in M.libunits}
    for un in ours(M) + M.samples + [byname[t.lib, t.member] for t in K.taken if (t.lib, t.member) in byname]:
        for p in un.pieces:
            if p.group != '.text' or not p.comdat: continue
            if p.sec.comdat_sym is not None and p.sec.comdat_sym.cls == 2 and p.comdat == 2:
                if p.name in seen: continue
                seen.add(p.name)
            n = K.open_links.get(id(p))
            E.append((n[1] if n else len(p.relocs), n[0] if n else p.size, p))
    A = list(E); ms_qsort(A, lambda x, y: i32(x[0] - y[0]) if x[0] != y[0] else i32(x[1] - y[1])); pos = {id(e[2]): i for i, e in enumerate(A)}
    cls = collections.defaultdict(list)
    for c, s_, p in E:
        if id(p) in K.named: cls[K.named[id(p)]].append(p)
    out = {id(p) for mem in cls.values() for says in [min(mem, key=lambda p: pos[id(p)])] for p in mem if p is not says}       # what the rule merges into another
    # Compared object by object: the pieces the rule leaves alive, in the object's order, against what the linker put into the program from it.
    # (Which of two identical pieces of one object it kept does not show; that the sequence is the same is all there is to see.)
    size = lambda p: K.open_links[id(p)][0] if id(p) in K.open_links else p.size; same = n = 0; listed = {id(p) for c, s_, p in E}
    for un in {id(p.unit): p.unit for c, s_, p in E}.values():
        P = [p for p in un.pieces if id(p) in listed]; rule = [(size(p), p.data) for p in P if id(p) in K.named and id(p) not in out]
        link = [(size(p), p.data) for p in sorted((p for p in P if id(p) in K.landed), key=lambda p: K.landed[id(p)])]; n += 1; same += rule == link
    return same, n, sum(len(mem) > 1 for mem in cls.values())

def library_facts(M, K, N):
    """What the game shows of the names Konami's objects asked the libraries for, in functions the linker removed as well (docs/final-link.md,
    "What the libraries tell"). The linker takes a member, and makes an import, in the order in which the objects first name them; so the order
    of the libraries' members in the code and of the names in the import table is a list of first uses. Where the game's differs from
    ours, an object of ours names something too late, too early or not at all. Returns (lines, the three verdicts for the screen)."""
    name = lambda t: f'{t.lib[:-4]}({t.member.replace(chr(92), "/").split("/")[-1]})' if t.imp is None else str(t.imp[1])
    who = lambda t: 'the program\'s entry' if t.asker is None else t.asker if isinstance(t.asker, str) else t.asker.rel.replace('src/', '').replace('lib/samples/', 'the SDK\'s ') if hasattr(t.asker, 'rel') else name(t.asker)
    L = []; byname = {(un.lib, un.member): un for un in M.libunits}
    # 1. members with code: the game's order is the order of their code
    home = {k: min(a) for k, un in byname.items() for a in [[p.addr for p in un.pieces if p.group == '.text' and p.role == 'held' and p.addr >= LIBCODE0]] if a and un.lib != 'samples'}
    G = sorted((k for k in home), key=home.get); key = lambda t: (t.lib, str(t.imp[1]) if t.imp else t.member); W = [key(t) for t in K.taken if key(t) in home]; T = {key(t): t for t in K.taken}
    G = [name(T[k]) if k in T else k[1] for k in G]; W = [name(T[k]) for k in W]; by = {name(t): t for t in K.taken}
    # 2. the table of import names, and the address table of each DLL
    I, J = N.imports; order = lambda X: [n for na, n in sorted((na, n) for dll, fs in X.items() for n, (ea, na) in fs.items() if na)]
    P, Q = order(I), order(J); slots = lambda X, dll: [n for ea, n in sorted((ea, n) for n, (ea, na) in X.get(dll, {}).items())]
    def differ(what, a, b):
        same = a == b; L.append(f'   {what}: ' + ('THE GAME\'S ORDER' if same else 'another order than the game\'s. Behind which name, what the game has there, what ours has:'))
        for t, i, j, k, l in difflib.SequenceMatcher(None, a, b, False).get_opcodes():
            if t != 'equal': L.append(f'      behind {a[i - 1] if i else "the start"}: the game ' + (', '.join(a[i:j]) or '-') + ' | ours ' + (', '.join(f'{x} (first named by {who(by[x])})' if x in by else x for x in b[k:l]) or '-'))
        return same
    v = [differ(f'the {len(G)} members with code', G, W), differ(f'the {len(P)} names in the import table', P, Q)]
    d = [dll for dll in I if slots(I, dll) == slots(J, dll)]; v.append(len(d) == len(I))
    L.append(f'   the import address table: the game\'s order in {len(d)} of {len(I)} DLLs' + ('' if v[-1] else ', another in ' + ', '.join(x for x in I if x not in d)) + '. (Its order follows from ALL imports ever named, those of removed functions included.)')
    return L, v

def text_of(M, K, N):
    """the long report"""
    L = []; P = lambda *a: L.append(' '.join(str(x) for x in a)); exe = M.exe
    nice = lambda p: f'{p.unit.rel[4:]}: {p.nice()[:60]}' if p is not None else 'the libraries'
    P('THE LINK AS KONAMI DID IT: every finding'); P(f'frozen copy of the sources: {(F / "WHEN").read_text().strip()}; {len(ours(M))} objects; LINK.EXE ran {K.seconds:.0f} s, {len(K.messages)} messages (real/{OUTNAME}/link.log)')
    P(); P(f'1. NAMES NOBODY DEFINES: {len(K.nobody)} (to link at all, a stand-in gave each the game\'s place; links through them count as taken)')
    for n, a, users, how in sorted(K.nobody, key=lambda x: (x[1] or 0, x[0])): P(f'   {a and hex(a) or "-":>10}  {plain(n):44} used by {len(users)}: {", ".join(u[4:] for u in users[:3])}{" ..." if len(users) > 3 else ""} | {how}')
    P(); P(f'2. NAMES DEFINED TWICE: {len(K.twice)}')
    for n, U in K.twice: P(f'   {plain(n)}: {", ".join(U)}')
    P(); P(f'3. OPEN FUNCTIONS, given the game\'s bytes: {len(K.open)}')
    for p, glen in K.open: P(f'   {p.addr:#x} {nice(p)}: ours {p.size} bytes, the game\'s {glen}; {K.open_links[id(p)][1]} links found in the game\'s bytes (ours has {len(p.relocs)})')
    P(); P(f'4. THE STAND-INS: {len(K.parts)} stretches of the libraries, {sum(b - a for nm, a, b, *_ in K.parts):,} bytes; {len(K.libnames)} names of the libraries used by our objects; game data: {sum(b - a for a, b, *_ in GAMEDATA):,} bytes')
    for a, b, w, nm, comdat, what in [] if K.real else K.libat: P(f'   {nm:10} {a:#x}-{b:#x} ' + ('landed at ' + (f'{w:#x}' + ('' if w == a else f' ({w - a:+d})')) if w else 'NOT IN THE PROGRAM') + ('  [a piece of its own, for merging]' if comdat else '') + f'  {what[:110]}')
    if K.real:
        L[-1] = f'4. THE LIBRARIES: {len(K.taken)} members taken, {sum(t.imp is not None for t in K.taken)} of them imports; what their order says of our sources:'; L += N.facts[0]
        P('   (the names a line gives as "first named by" are ours; what the game has earlier, an object before that place named first)')
    c = collections.Counter((n, t, id(p)) for a, n, t, p in K.libuse); byid = {id(p): p for a, n, t, p in K.libuse}
    if not K.real: P(f'   what in the libraries\' bytes points at a public name of ours ({len(K.libuse)} places, {len(c)} names). A 4-byte value that is exactly the address counts; a few may be chance:')
    for (n, t, i), k in sorted(c.items(), key=lambda x: x[0][1]): P(f'      {t:#x} {plain(n)[:50]:50} {nice(byid[i])}  ({k} places)')
    P(); P(f'5. WHAT THE LINKER KEEPS AND DROPS (/OPT:REF)')
    P(f'   5a. kept by our link, absent from the game: {len(N.extra)} pieces, {sum(p.size for p, l in N.extra):,} bytes. Each shifts what stands behind it. Something of ours points at it that does not in the game:')
    for p, l in sorted(N.extra, key=lambda x: x[1]):
        who = N.pointed.get(id(p), []); P(f'      {l:#x} {p.group:9} {p.size:6}  {nice(p)}   <- ' + ('; '.join(nice(q) for q in who[:3]) + (' ...' if len(who) > 3 else '') if who else 'nothing found that points at it'))
    P(f'   5b. in the game, dropped by our link: {len(N.lost)} pieces, {sum(p.size for p in N.lost):,} bytes. Nothing of ours points at it; in the game something does:')
    for p in sorted(N.lost, key=lambda p: p.addr):
        R_ = N.game_refs.get(p.addr, []); src = []
        for a in R_[:6]:
            q = N.game_piece(a)
            if q is None: src.append(f'{a:#x} (' + ('the libraries' if a >= LIBCODE0 and a < T1 else 'no piece of ours') + ')')
            else:
                rel = next((q.unit.obj.symbols[k].name for off, k, t in q.relocs if off == a - q.addr), None)
                src.append(f'{nice(q)} +{a - q.addr:#x}' + (f' (ours names {plain(rel)} there)' if rel else ' (no link of ours there)'))
        P(f'      {p.addr:#x} {p.group:9} {p.size:6}  {nice(p)}   <- ' + ('; '.join(src) + (f' ... {len(R_)} places' if len(R_) > 6 else '') if src else 'no address of it found in the game\'s bytes' if p.kind == '.text' else ''))
    P(f'   5c. a name that lives in the game (merged into another piece) and that our link dropped: {len(N.name_only_game)}')
    for p in sorted(N.name_only_game, key=lambda p: p.addr): P(f'      {p.addr:#x} {p.group:9} {nice(p)}')
    P(f'   5d. a name that our link keeps (merged into another piece) and that is absent from the game: {len(N.name_only_ours)}')
    for p, n in sorted(N.name_only_ours, key=lambda x: x[1]): P(f'      {n:#x} {p.group:9} {nice(p)}  (merged into {nice(N.piece_at(n))})')
    bad = [c for c in N.classes if not c[5]]
    P(); P(f'6. MERGING OF IDENTICAL PIECES (/OPT:ICF): the game has {len(N.classes)} places where several of our pieces share one address; our link keeps the same copy in {len(N.classes) - len(bad)}, another in {len(bad)}:')
    for a, k, h, mem, keepers, same, alive in bad:
        P(f'   {a:#x} {k}: the game keeps ' + (nice(h) if h is not None else 'a copy none of our files holds') + f'; of {len(mem)} pieces of ours {alive} are in our program, kept: ' + ('; '.join(f'{nice(q)} at {x:#x}' for q, x in keepers[:3]) if keepers else 'none') + (' ...' if len(keepers) > 3 else ''))
    P(); P(f'7. ONE NAME IN MANY FILES (constants, texts, functions of headers; the linker keeps the copy of the first file in link order that has it): in {len(N.copy)} cases the game has it with another file than our link.')
    P('   Earlier in the game: a file before ours has it there, in code we lack (the linker keeps a constant even when it removes the function that used it). Later: ours uses it in a file where the game does not.')
    for q, l, A, B in sorted(N.copy, key=lambda x: x[0].addr):
        C = [u.rel.split('/')[-1] for u in M.order[A.index:B.index + 1]]
        where = f'with {A.rel[4:]}' if A is B else f'with one of {len(C)} files from {A.rel[4:]} to {B.rel[4:]}' + (f' ({", ".join(C)})' if len(C) <= 7 else '')
        P(f'   {q.addr:#x} {q.group:7} {q.nice()[:40]:40} ours: {q.unit.rel[4:]}; the game ({"earlier" if B.index < q.unit.index else "later"}): {where}')
    P(); P('8. THE LAYOUT: the pieces both have, in the order of our program. Listed: where the game has another distance between two neighbours than the linker gives')
    for g in [g for g in GROUPS if g in N.holes or g in N.total] + [g for g in N.holes if g not in GROUPS]:
        H = N.holes.get(g, []); un = [h for h in H if h[4] != 0]
        P(f'   {g}: {N.total[g]} pieces both have, {N.inplace[g]} at the game\'s address; {len(H)} places where the distance differs, {len(un)} of them not explained by pieces listed above ({sum(h[4] for h in un if h[4] > 0):,} bytes the game has more, {-sum(h[4] for h in un if h[4] < 0):,} fewer)')
        for prev, c, d, why, rest in H:
            P(f'      game {prev[3]:#x}..{c[2]:#x} between {nice(prev[5])[:60]} and {nice(c[5])[:60]}: the game has {d:+d} bytes' + (f', {rest:+d} unexplained' if why and rest else '' if why else ' that nothing of ours explains' if d > 0 else ': it has them in another order, or ours has more between them'))
            for a, p, how in why[:12]: P(f'           {a:#x} {p.size:6} {nice(p)[:70]}: {how}')
            if len(why) > 12: P(f'           ... {len(why) - 12} more')
    P(); P(f'9. GLOBALS WITHOUT A VALUE (the linker places each by itself): {len(N.commons)} of ours; {sum(1 for w, a, n, s in N.commons if w == a)} at the game\'s address; {len(N.common_holes)} places where the game has another distance between two neighbours')
    for prev, cur, d in N.common_holes: P(f'      game {prev[1] + prev[3]:#x}..{cur[1]:#x} between {plain(prev[2])} and {plain(cur[2])}: the game has {d:+d} bytes')
    P(); P(f'10. PIECES BOTH HAVE WHOSE BYTES OR LINKS ARE NOT THE GAME\'S, the shift apart: {len(N.wrong)}')
    for p, l, same, bad in sorted(N.wrong, key=lambda x: x[0].addr)[:4000]:
        P(f'   {p.addr:#x} {p.group:9} {nice(p)}: ' + ('' if same else 'other bytes; ') + f'{len(bad)} of {len(p.relocs)} links point elsewhere')
        for off, n, tg, tw, want in bad[:4]: P(f'        +{off:#x} {plain(n)[:40]}: the game points at {tg:#x}' + (f' (in ours {want:#x})' if want else ' (which our program does not have)') + f', ours at {tw:#x}' + (f' ({nice(N.piece_at(tw))[:50]})' if N.piece_at(tw) is not None else ''))
    return L

def main():
    t0 = time.time(); say = lambda *a: print(*a, flush=True)
    if set(sys.argv[1:]) - {'--keep', '--no-libs'}: print('not understood. The first lines of tools/link/konami.py say how it is used', file=sys.stderr); return 2
    lock(); last, wrong = build_sources('--keep' in sys.argv)
    if wrong: raise Failed(wrong)
    M = Model(None if '--no-libs' in sys.argv else LB.find()); exe = M.exe
    D = WORK / 'real' / OUTNAME; shutil.rmtree(D, ignore_errors=True); D.mkdir(parents=True)
    for f in ('konami.txt', 'konami.tsv', 'konami.exe'): (WORK / f).unlink(missing_ok=True)       # an old result must not pass for a new one
    K = prepare(M, D, say)
    if K.twice:
        for n, U in K.twice[:20]: say(f'   DEFINED TWICE: {plain(n)}: {", ".join(U)}')
        raise Failed(f'{len(K.twice)} names are defined by two objects: the linker would refuse')
    run(K, say)
    read_result(M, K); N = compare(M, K); N.rule = merge_rule(M, K); N.facts = library_facts(M, K, N) if K.real else None
    (WORK / 'konami.txt').write_text('\n'.join(text_of(M, K, N)) + '\n')
    with open(WORK / 'konami.tsv', 'w') as f:
        f.write('source\tgroup\tpiece\tsize\tgame\trole\tours\tname in ours\n')
        for un in M.order:
            for p in un.pieces:
                f.write(f'{un.rel}\t{p.group}\t{p.nice()[:60]}\t{p.size}\t{p.addr and hex(p.addr) or ""}\t{p.role}\t{id(p) in K.landed and hex(K.landed[id(p)]) or ""}\t{id(p) in K.named and hex(K.named[id(p)]) or ""}\n')
    # ---- the screen
    bad = [c for c in N.classes if not c[5]]
    say(f'THE LINK AS KONAMI DID IT   sources of {(F / "WHEN").read_text().strip()}; {len(ours(M))} objects as the compiler made them, but for the small pieces named next; /DEBUG /OPT:REF /OPT:ICF; {time.time() - t0:.0f} s')
    put = [p for un in ours(M) for p in un.pieces if (un.rel, p.name) in M.removed]
    say(f'put into the objects before the link: {len(put)} small pieces, {sum(p.size for p in put)} bytes, into {len({p.unit.rel for p in put})} objects: what functions left that Konami\'s linker removed and nobody has (tools/link/removed.tsv)')
    if K.real: say(f'the original libraries: {len(K.taken)} members taken, {sum(t.imp is not None for t in K.taken)} of them imports. In the game\'s order: the members with code {"yes" if N.facts[1][0] else "NO"}, the names of the import table {"yes" if N.facts[1][1] else "NO"}, the entries of the address table {"yes" if N.facts[1][2] else "NO"}')
    say((f'put in by the tool: {sum(len(n) for a, n, w in LB.REMOVED)} names that removed code asked for, the resources' if K.real else f'put in by the tool: the libraries ({sum(b - a for nm, a, b, *_ in K.parts) + sum(b - a for a, b in LIBCOMMON):,} bytes in {len(K.parts)} stretches)') + f', game data ({sum(b - a for a, b, *_ in GAMEDATA):,}), the game\'s bytes for {len(K.open)} open functions, a place for {len(K.nobody)} names that are in no object')
    if K.unmatched: say(f'   WARNING: {len(K.unmatched)} pieces of the program could not be matched with an object\'s sections (first: {K.unmatched[0]}): the numbers below are too low')
    away = {n for n, *_ in K.nobody} & defined.MERGED if not K.real else set()
    say(f'names: nobody defines {len(K.nobody) - len(away)}, defined twice {len(K.twice)}' + (f'; {len(away)} functions of the DirectShow base classes, which are not here, stand where functions of the game do: {", ".join(sorted(map(plain, away)))}' if away else ''))
    say(f'kept or dropped (/OPT:REF): our link keeps {len(N.extra)} pieces the game lacks ({sum(p.size for p, l in N.extra):,} bytes) and drops {len(N.lost)} the game has ({sum(p.size for p in N.lost):,} bytes)')
    say(f'merging (/OPT:ICF): of {len(N.classes)} places where the game merged pieces of ours, our link keeps the same copy in {len(N.classes) - len(bad)}, another in {len(bad)}')
    say(f'   the rule of merging, emulated (number of links, then size, sorted by qsort; the first alive in the sorted list survives): gives exactly what the linker kept in {N.rule[0]} of {N.rule[1]} objects ({N.rule[2]} merged places)')
    say(f'one name in many files (the first file\'s copy is kept): the game has it with another file than our link in {len(N.copy)} cases')
    say(f'{"group":10}{"both have":>10}{"at the game address":>21}{"right, shift apart":>20}{"distance differs":>18}{"unexplained":>13}   first piece off its address')
    for g in GROUPS:
        if not N.total[g]: continue
        H = N.holes.get(g, []); un = [h for h in H if h[4] != 0]; fs = N.first.get(g)
        say(f'{g:10}{N.total[g]:>10,}{N.inplace[g]:>21,}{N.right[g]:>20,}{len(H):>18}{len(un):>13}   ' + (f'{fs[0]:#x} {fs[1]:+d} {fs[2].unit.rel.split("/")[-1]}: {fs[2].nice()[:30]}' if fs else 'none'))
    say(f'{"globals":10}{len(N.commons):>10,}{sum(1 for w, a, n, s in N.commons if w == a):>21,}{"":>20}{len(N.common_holes):>18}')
    say(f'right apart from the shift (the piece\'s bytes are the game\'s and every link in it points at the same thing): {N.right_bytes[0]:,} of the {N.own_bytes[0]:,} bytes the game holds of our files ({N.right_bytes[0] / N.own_bytes[0]:.1%})' + (f', {N.right_bytes[1]:,} of the {N.own_bytes[1]:,} it holds of the libraries ({N.right_bytes[1] / N.own_bytes[1]:.1%})' if K.real else ''))
    lib_ok = sum(1 for a, b, w, *_ in K.libat if w == a)
    if not K.real: say(f'stand-ins at the game\'s address: {lib_ok} of {len(K.libat)} stretches')
    tb = sum(x[1] for x in N.bytes); te = sum(x[2] for x in N.bytes); tbu = sum(x[3] for x in N.bytes); tl = sum(x[4] for x in N.bytes)
    say(f'{"bytes of the file":32}{"bytes":>11}{"equal to the game":>19}{"built":>11}{"Microsoft":>11}   (built: from our objects, at the game\'s address, equal; Microsoft: the same from the libraries)')
    for nm, n, eq, built, lib in N.bytes: say(f'{nm:32}{n:>11,}{eq:>19,}{built:>11,}{lib:>11,}')
    say(f'{"all sections":32}{tb:>11,}{te:>19,}{tbu:>11,}{tl:>11,}   {te / tb:.1%} equal, {tbu / tb:.1%} built')
    say(f'every finding: {WORK.relative_to(R)}/konami.txt   every piece: {WORK.relative_to(R)}/konami.tsv   the linker\'s files: {WORK.relative_to(R)}/real/{OUTNAME}/')
    same = te == tb and not K.nobody and not K.open
    if not same: say('exit status 1: this link is not the game\'s file in every byte. That is so today: it shows how far our link agrees with Konami\'s by itself. The proof is tools/link/final.py')
    return 0 if same else 1

if __name__ == '__main__':
    try: sys.exit(main())
    except Failed as e: print('FAILED, NO RESULT:', e, flush=True); sys.exit(2)
    except SystemExit: raise
    except BaseException as e:
        import traceback; traceback.print_exc(); print('FAILED, NO RESULT:', type(e).__name__, e, flush=True); sys.exit(2)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
