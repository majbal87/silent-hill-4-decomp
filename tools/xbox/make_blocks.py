"""Makes tools/xbox/blocks.tsv: where the Xbox program has the block of variables of each file at which nothing in the code points.
The Xbox twin of tools/make_blocks.py. tools/xbox/match.py and tools/xbox/link/final.py read the list and compare every byte of the block
at that place, so a wrong place shows at once (but for a block that is only the three numbers of sh4.h: see below).

How a place is found. What docs/final-link.md says of the PC program ("The order of the object files", "The 12 bytes") holds for the Xbox
program too, and is used here:
  - a file's variables with values are one block, in the order written; the blocks stand in the order of the files;
  - the order of the files is the order of their code. A file without code stands behind the file before it in its folder (alphabetical), or,
    when it is the first of its folder, in front of the next; for the few where that is not so, the table AFTER below says where, and why;
  - FIXED POINTS are the blocks whose place the links give: something of ours that is the game's points at one of their variables
    (work/xbox/link/pieces.tsv, column `place` = links). All of them stand in that order;
  - between two fixed points the blocks of the files between are laid one behind the other, each on its own alignment, zeros between. The
    run is taken only when every byte of every block is the game's there and the run ends where the next fixed point begins. Then each
    block's place is written to the list. Where a run does not fit, nothing of it is taken, except a block of more than the three numbers
    whose bytes stand at exactly one place of the run; the run is printed (and written to work/xbox/link/blocks-open.txt) as a finding: a
    file of the game that we lack, one of ours too many, or variables that are other than the game's.
CONSTANT TABLES (a file's block in .rdata) at which nothing points are looked for by their bytes alone: one of 16 bytes or more is taken when
its bytes stand at exactly one place of the game's constants, on the block's alignment. (Their order among the texts and numbers that the
linker merges is not the files' order alone, so no run is laid there.)
VARIABLES WITHOUT VALUES (.bss) have no bytes to compare, only room. A block at which nothing points is laid behind the block of the file in front of it, on
its own alignment, when all such blocks of the run fill the room up to the next fixed point (less than one line of that block's alignment stays over).
A block that is only the three numbers (0.49, 1.0, 1.4427: ftoi_ofs, float_one, float_log2e) has the same bytes wherever the game has
them, 423 times in the Xbox program. Its place follows by counting alone: as many files between two fixed points as the game has sets of the
numbers there. Which of several such neighbors has which set cannot be told and makes no difference to any byte.

After a change to variables tools/xbox/link/final.py --rooms must write tools/xbox/rooms.tsv again, too, once nothing is wrong.
Usage: python3 -I tools/xbox/match.py --accept     (in your own working copy: the link needs the list of matching functions)
       python3 -I tools/xbox/link/final.py          (builds the objects into build/xbox/link, writes pieces.tsv)
       python3 -I tools/xbox/make_blocks.py         (writes tools/xbox/blocks.tsv; then the judge and the link once more)
       python3 -I tools/xbox/make_blocks.py --show  (the whole row of blocks with places, nothing written)
Exit status: 0 every run fits. 1 some do not (the list is written all the same). 2 nothing was made."""
import sys, re, struct, pathlib, collections
R = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(R / 'tools/xbox')); sys.path.insert(0, str(R / 'tools/link'))
TRIO = struct.pack('<fff', 0.49, 1.0, 1.44269504)
up = lambda v, a: (v + a - 1) // a * a
FIRST = 0x20ff00        # the first block of the game in .data: libvu0.c's. In front of it stand 96 bytes of the C library's lists of start and end functions (addresses into Microsoft's code)

# Files without code whose place is not the one the rule gives. file: the file it stands behind (None: behind all others).
AFTER = {
    # src/pc is not in alphabetical order in the game (docs/final-link.md lists the PC's order: ... gs_state, mem_copy, d3d_pshader ... save_file, timer, save_data, sound ...)
    'src/pc/mem_copy.c': 'src/pc/gs_state.c',                       # its three numbers stand between gs_state.c's and d3d_pshader.c's (0x2697bc), as on the PC
    'src/pc/save_data.cpp': 'src/pc/save_file.cpp',                 # the second copy of the saved game's picture (0x2923d8) stands between save_file.cpp's texts and the sound's file names
    'src/pc/d3d_state_names.c': None,                               # the last file of the game, on the PC too
    # the three files between light.c and model3_env.c: the one that has only the three numbers and no code stands in front of model3.c on the Xbox (0x2a33c0)
    'src/sglib/renderer/TErender/model3_2.c': 'src/sglib/renderer/TErender/light.c',
}

def path_key(rel):
    p = rel.split('/')[1:]; return [(0 if i == len(p) - 1 else 1, c) for i, c in enumerate(p)]      # a folder's files, then its folders

def file_order(tree=None):
    """the files of xbox/src ('src/...') in the order the game has them"""
    tree = tree or R / 'xbox'
    files = sorted((str(f.relative_to(tree)) for f in [*tree.glob('src/**/*.c'), *tree.glob('src/**/*.cpp')]), key=path_key)
    at = {f: [int(x, 16) for x in re.findall(r'//\s*XBOX (0x[0-9a-fA-F]+)', (tree / f).read_text(errors='replace'))] for f in files}
    claims = collections.Counter(a for f in files for a in set(at[f]))
    code = {}
    for f in files:       # the middle one of a file's functions, of those no other file names too (identical functions were made one and stand in the first file that had them)
        a = sorted(x for x in at[f] if claims[x] == 1) or sorted(at[f])
        if a: code[f] = a[len(a) // 2]
    order = sorted(code, key=code.get); folder = lambda f: f.rsplit('/', 1)[0]
    late = []
    for i, f in enumerate(files):
        if f in code: continue
        if f in AFTER: late.append(f); continue
        prev = next((files[j] for j in range(i - 1, -1, -1) if files[j] in order), None)
        nxt = next((files[j] for j in range(i + 1, len(files)) if files[j] in order), None)
        if prev is not None and (folder(prev) == folder(f) or nxt is None or folder(nxt) != folder(f)): order.insert(order.index(prev) + 1, f)
        elif nxt is not None: order.insert(order.index(nxt), f)
        else: order.append(f)
    for f in late:
        if AFTER[f] is None: order.append(f)
        else: order.insert(order.index(AFTER[f]) + 1, f)
    return order

def block_of(obj, part='.data'):
    """the block of variables with values (or, part='.rdata', of constant tables) of an object file: (bytes, places of links in it, alignment, names in order) or None"""
    from coff import Obj, plain
    ob = Obj(obj)
    for x in ob.sections:
        if x.name == part and x.size and not x.flags & 0x1000 and x.data is not None:
            ys = [plain(y.name) for y in ob.syms_in(x.num) if not y.name.startswith('$')]
            return x.data, frozenset(i for off, _, _ in x.relocs for i in range(off, off + 4)), x.align, ys
    return None

class Game:
    def __init__(s, part='.data'):
        from xbe import Xbe
        X = Xbe(); sec = {n: (va, vs, ra, rs) for n, va, vs, ra, rs, fl in X.sec}
        s.lo = sec[part][0]; s.hi = s.lo + sec[part][3]; s.d = X.rd(s.lo, s.hi - s.lo)
    def fits(s, a, b, mask):
        if a < s.lo or a + len(b) > s.hi: return False
        g = s.d[a - s.lo:a - s.lo + len(b)]
        return g == b if not mask else all(g[i] == b[i] or i in mask for i in range(len(b)))
    def zero(s, a, b): return not s.d[a - s.lo:b - s.lo].strip(b'\0')
    def trios(s, a, b): return [a + m.start() for m in re.finditer(re.escape(TRIO), s.d[a - s.lo:b - s.lo]) if (a + m.start()) % 4 == 0]

def fixed_points(part='.data', what='variables with values of the file'):
    """file -> (address, size) of the blocks whose place the links give"""
    P = {}; f = R / 'work/xbox/link/pieces.tsv'
    if not f.exists(): print('work/xbox/link/pieces.tsv is not there: run tools/xbox/link/final.py first', file=sys.stderr); sys.exit(2)
    rows = [l.split('\t') for l in f.read_text().splitlines()]; head = rows[0]
    if 'place' not in head: print('work/xbox/link/pieces.tsv has no column `place`: it was written by an older tools/xbox/link/final.py; run it again', file=sys.stderr); sys.exit(2)
    ip = head.index('place')
    for c in rows[1:]:
        if c[0] == part and what in c[4] and c[ip] == 'links': P[c[3]] = (int(c[1], 16), int(c[2]))
    return P

def runs(order, B, P):
    """the files that have a block, cut at the fixed points: [(fixed point before or None, [files between], fixed point behind or None)]"""
    out = []; cur = []; prev = None
    for f in order:
        if f in P: out.append((prev, cur, f)); prev = f; cur = []
        elif f in B: cur.append(f)
    out.append((prev, cur, None)); return out

def main():
    from coff import Obj, plain
    from known import only_xbox; only_xbox()
    show = '--show' in sys.argv; G = Game(); order = file_order(); P = fixed_points(); B = {}
    for f in order:
        o = R / 'build/xbox/link' / pathlib.Path(f).with_suffix('.obj')
        if not o.exists(): print(f'{o.relative_to(R)} is not there: run tools/xbox/link/final.py first', file=sys.stderr); sys.exit(2)
        b = block_of(o)
        if b: B[f] = b
    last = FIRST; bad = []
    for f in order:       # the fixed points themselves must stand in the order of the files
        if f in P:
            if P[f][0] < last: bad.append(f)
            last = max(last, P[f][0] + P[f][1])
    if bad: print('these files\' blocks stand out of the order of the files (their place is from the links, so the order here is wrong): ' + ', '.join(bad)); sys.exit(2)
    took = {}; open_ = []; row = []; end = FIRST; wide = []
    for prev, fs, nxt in runs(order, B, P):
        s = P[prev][0] + P[prev][1] if prev else FIRST
        if prev: row.append((P[prev][0], P[prev][1], prev, 'links'))
        if nxt is None and not fs: end = s; break
        at = s; got = []; why = ''
        for f in fs:
            b, mask, al, names = B[f]; a = up(at, al)
            if not G.zero(at, a): why = f'{f}: its block would begin at {a:#x}, but the {a - at} bytes before are not zeros'; break
            if not G.fits(a, b, mask):
                g = G.d[a - G.lo:a - G.lo + len(b)]; i = next((i for i in range(len(b)) if i not in mask and (i >= len(g) or g[i] != b[i])), 0)
                why = f'{f}: its block ({len(b)} bytes) would begin at {a:#x}, but byte +{i:#x} is not the game\'s'; break
            got.append((f, a)); at = a + len(b)
        if not why and nxt is not None:
            e = P[nxt][0]
            if at > e: why = f'the blocks end at {at:#x}, behind the place of the next fixed point ({e:#x})'
            elif not (G.zero(at, e) and e - at < 16): why = f'the blocks end at {at:#x}; the {e - at} bytes up to the next fixed point ({e:#x}) are not explained by them'
            elif up(at, B[nxt][2] if nxt in B else 4) != e: wide.append(f'{nxt}: its block begins at {e:#x}, {e - up(at, B[nxt][2])} bytes of zeros behind the line its alignment ({B[nxt][2]}) asks for: the game\'s block stands on a line of 16')
        if not why:
            for f, a in got: took[f] = a; row.append((a, len(B[f][0]), f, 'the run'))
            if nxt is None: end = at
            continue
        e = P[nxt][0] if nxt else None; lone = []
        for f in fs:      # a block of more than the three numbers that stands at one place only of the run
            b, mask, al, names = B[f]
            if len(b) > 12 and e is not None:
                w = [a for a in range(up(s, al), e - len(b) + 1, al) if G.fits(a, b, mask)]
                if len(w) == 1: took[f] = w[0]; lone.append(f); row.append((w[0], len(b), f, 'alone'))
        tr = G.trios(s, e) if e else []
        open_.append(f'DOES NOT FIT: {s:#x} to ' + (f'{e:#x} ({e - s} bytes, the three numbers {len(tr)} times)' if e else 'the end') + f', behind {prev} and before {nxt}\n   {why}\n'
                     + ''.join(f'   {f}: {len(B[f][0])} bytes, alignment {B[f][2]}' + (', begins with the three numbers' if B[f][0][:12] == TRIO else '') + (f'; found alone at {took[f]:#x}' if f in lone else '') + '\n' for f in fs))
    if show:
        for a, n, f, how in sorted(row): print(f'{a:#010x} {n:7}  {how:8} {f}')
    lines = [f'xbox/{f}\t.data\t{B[f][3][0]}\t{took[f]:#010x}' for f in sorted(took)]
    # constant tables: by their bytes alone
    C = Game('.rdata'); PC = fixed_points('.rdata', 'constants of the file'); nc = 0; lostc = []
    for f in order:
        if f in PC: continue
        b = block_of(R / 'build/xbox/link' / pathlib.Path(f).with_suffix('.obj'), '.rdata')
        if not b or len(b[0]) < 16 or not b[3]: continue
        data, mask, al, names = b
        w = [a for a in range(up(C.lo, al), C.hi - len(data) + 1, al) if C.d[a - C.lo] == data[0] or 0 in mask]
        w = [a for a in w if C.fits(a, data, mask)]
        if len(w) == 1: lines.append(f'xbox/{f}\t.rdata\t{names[0]}\t{w[0]:#010x}'); nc += 1; row.append((w[0], len(data), f, 'constants'))
        else: lostc.append(f'{f} ({len(data)} bytes, first {names[0]}): ' + ('nowhere' if not w else f'at {len(w)} places'))
    # variables without values: by the room between two fixed points
    PB = fixed_points('.bss', 'variables without values of the file'); BB = {}; nb = 0; roomy = []
    for f in order:
        ob = Obj(R / 'build/xbox/link' / pathlib.Path(f).with_suffix('.obj'))
        for x in ob.sections:
            ys = [y for y in ob.syms_in(x.num) if not y.name.startswith('$')]
            if x.name == '.bss' and x.size and ys: BB[f] = (x.size, x.align, plain(ys[0].name), ys[0].value)      # the first name need not stand at the block's beginning: a variable that no code uses has room but no name
    for prev, fs, nxt in runs(order, BB, PB):
        if not fs or prev is None or nxt is None: continue
        at = PB[prev][0] + PB[prev][1]; got = []
        for f in fs: a = up(at, BB[f][1]); got.append((f, a)); at = a + BB[f][0]
        e = PB[nxt][0]
        if at <= e and up(at, BB[nxt][1]) == e:
            for f, a in got: lines.append(f'xbox/{f}\t.bss\t{BB[f][2]}\t{a + BB[f][3]:#010x}'); nb += 1; row.append((a, BB[f][0], f, 'room'))
        else: roomy.append(f'{PB[prev][0] + PB[prev][1]:#x} to {e:#x}: {e - PB[prev][0] - PB[prev][1]} bytes, but ' + ', '.join(f'{f} has {BB[f][0]}' for f in fs))
    lines.sort()
    if not show:
        (R / 'tools/xbox/blocks.tsv').write_text('# Made by tools/xbox/make_blocks.py: where the Xbox program has the block of variables of a file when nothing in the code points at any of them.\n'
            '# The place follows from the order of the files and the sizes of their blocks; tools/xbox/match.py and tools/xbox/link/final.py compare the whole block there.\n'
            'file\tsection\tfirst variable\taddress\n' + '\n'.join(lines) + '\n')
        (R / 'work/xbox/link/blocks-open.txt').write_text('\n'.join(open_) + '\n' if open_ else '')
    print('\n'.join(open_))
    if wide: print('blocks that stand on a wider line in the game than our object asks for (the link lays them at the game\'s place all the same):\n   ' + '\n   '.join(wide))
    print(f'{len(P)} blocks have their place from the links; {len(took)} more from the order of the files' + ('' if show else ' (tools/xbox/blocks.tsv)') + f'; {len(open_)} runs do not fit' + (' (work/xbox/link/blocks-open.txt)' if open_ and not show else ''))
    print(f'constant tables at which nothing points: {nc} found by their bytes at one place' + (f'; not found so: {"; ".join(lostc)}' if lostc else ''))
    print(f'variables without values at which nothing points: {nb} blocks fill the room between their neighbors' + (f'; not so: {"; ".join(roomy)}' if roomy else ''))
    print(f'the game\'s last block ends at {end:#x}; behind it .data has {G.hi - end} more bytes in the file: the data of Microsoft\'s library' if not open_ or end != FIRST else 'where the game\'s last block ends is not known while the last run does not fit')
    sys.exit(1 if open_ else 0)

if __name__ == '__main__': main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
