"""A real link with the linker Konami used, Microsoft's (LINK.EXE 7.0): does it put our objects where the game has them?
  python3 -I tools/link/reallink.py src/sglib/            link the objects of that folder for real
  python3 -I tools/link/reallink.py --all                 every file
  ... --force                                             also the files that are known not to fit (see below); expect everything behind them to shift
  ... --whole                                             the whole program file: also the import tables (from import libraries), the debug
                                                          record (/DEBUG), .data1 and the resources. tools/link/final.py uses this.
Needs tools/link/build.py first. Writes work/link/real/<name>/ (objects, link.rsp, out.exe, out.map) and prints the result.
Ends with an error (exit 1) when the linker gives no program or no map: then nothing is known, and nothing is printed that looks like a result.

How: the chosen files' objects go to the linker as the compiler made them, in the game's file order. Everything else of the program is
given as blocks of the original's bytes ("blobs": plain objects without names of their own, made by mkobj.py), one for each stretch
between our pieces, so that every piece of ours can land at its real address if, and only if, the linker lays our objects out as
Konami's laid out theirs. Then the output is compared with the game: where each piece landed, and the bytes.
The same goes for the side groups (.text$x, .text$yc, .text$yd, .xdata$x, .CRT$XCU): each is a run of its own in the program
(model.GROUPS gives their order), and a blob in a group carries that group's name.

What is changed in our objects before the link, and why (each is a thing the final link must get right by itself):
  1. Names of things outside the chosen files are replaced by the address the game has them at (_at_00575ed6); the blobs define these.
  2. A piece that the game does not hold in this file (an inline function or constant another file holds; a function the linker folded into
     an identical one elsewhere) is taken out and its name pointed at the game's address, UNLESS it is shared by name and the first chosen
     file that has it is the holder: that case is left to the linker, to see it pick the first.
     Folding of identical functions (/OPT:ICF) is switched off: which of several identical pieces survives depends on the whole program
     (docs/final-link.md), so a part link cannot repeat it.
  3. Uninitialised globals (which the linker places one by one, by a rule that needs all files) are pointed at the game's address.
  4. Every piece the game holds is named as needed (/INCLUDE), because the callers of most of them sit in blobs the linker cannot read.
Files that cannot fit are left out (given as blobs) and listed with the first reason: a gap or wrong order inside the file's code or data,
a block in another part of the program than the game has it, a function without a place that the linker would keep, variables the game's
file has and ours lacks. A file whose block stands out of the files' order is named ONCE, as the culprit; the files behind it are judged
without it.

Counting (the table "built or taken"): a byte is BUILT when it comes out of the linker from one of our objects, at the game's address.
The 4 bytes of a link count as built only when the linker itself found the target's place among the chosen files; where this tool had to
give the address, they are TAKEN. (Change 2 for a merged function: the tool says which copy the game kept, the linker where it stands. That
counts as built; how many such links there are is told.) Everything in a blob is taken. With the original libraries (tools/link/libs.py,
--whole only) their members are linked like our files, and a byte that comes out of one of them counts as Microsoft's, in a class of its own."""
import sys, os, struct, subprocess, pathlib, collections, bisect, re, shutil, zlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from model import *
from mkobj import write_obj, TEXT, DATA, RDATA, BSS
import libs as LB
os.nice(15)
W = R / 'toolchain/wibo/wibo'; LINK = R / 'toolchain/msvc7.0/Bin/LINK.EXE'
REG = {'.text': (T0, T1), '.rdata': (0x5b7000, 0x5b7000 + 0x1d302), '.data': (D0, D1), '.bss': (BSS0, BSS1), '.data1': DATA1}   # the linker starts the uninitialised part on a 32-byte line: 0x6a7d76 -> 0x6a7d80
FLAG = {'.text': TEXT, '.rdata': RDATA, '.data': DATA, '.bss': BSS, '.data1': DATA}
at = lambda a: f'_at_{a:08x}'

class LinkFailed(Exception): pass

def held_span(un, g):
    a = [(p.addr, p.addr + p.size) for p in un.pieces if p.group == g and p.role == 'held']
    return (min(x[0] for x in a), max(x[1] for x in a)) if a else None

def short_block(M, un):
    """(from, to) if the game's block of this file's variables goes on behind ours: variables that are still to be written. None if not,
    or if it cannot be said (the file's place among the 12 bytes is not known, or the block does not begin there)."""
    p = un.lead
    if not un.room or p is None or p.role != 'held' or un.trio_how == 'neighbour' or p.addr != un.room[0]: return None
    end = max(q.addr + q.size for q in un.pieces if q.group == '.data' and q.role == 'held' and un.room[0] <= q.addr < un.room[1])
    gap = un.room[1] - end
    if gap <= 0 or (gap < 16 and not any(M.exe.rd(end, gap))): return None      # up to 15 zero bytes: the next file's block starts on its own line
    return end, un.room[1]

def part_of(M, un):
    """the file whose block this file's variables lie in, if it has no code and the game has its variables inside another file's block"""
    k = next((k for v, k, how in M.trio_odd if v is un and how == 'part'), None)
    if k is None: return None
    return next((v for v in M.order if v.trio == k), None), M.trios[k]

def contiguous(M, un, groups=GROUPS):
    """is every piece the game holds for this file right behind the one before, in our object's order, with the game's bytes apart from links?"""
    why = []; po = part_of(M, un)
    if po: why.append(f'.data: its variables stand inside the block that begins at {po[1]:#x}' + (f', which is {po[0].rel[4:]}\'s' if po[0] else '') + ': in the game they are part of that file, not a file of their own')
    for k in groups:
        seq = [p for p in un.pieces if p.group == k and p.role == 'held']
        for a, b in zip(seq, seq[1:]):
            e = a.addr + a.size; e += -e % b.align
            if b.addr != e: why.append(f'{k}: {b.label()[:30]} at {b.addr:#x}, expected {e:#x}'); break
        for p in seq:
            if p.kind == '.text' and p.data is not None and not p.same: why.append(f'{k}: {p.nice()[:40]} at {p.addr:#x} has other bytes than the game (the function does not match yet)'); break
        for p in un.pieces:
            if p.group != k or p.comdat: continue
            if p.role != 'held':
                run = next((r for r in M.trio_runs if un in r[4] and not r[5]), None) if p is un.lead else None
                why.append(f'{k}: block {p.label()[:30]} has no place' + (f': the game has {run[3] - run[2] - 1} files between {run[0].rel[4:] if run[0] else "the start"} and {run[1].rel[4:] if run[1] else "the end"}, we have {len(run[4])}' if run else '')); break
            if len(p.votes) > 1: why.append(f'{k}: block {p.label()[:30]}: variables in another order'); break
            if p.data is not None and not p.same: why.append(f'{k}: block {p.label()[:30]} at {p.addr:#x} has other bytes than the game (variables more, fewer or elsewhere)'); break
            if not p.plain and M.links_agree(p) is False: why.append(f'{k}: block {p.label()[:30]} at {p.addr:#x}: its entries stand in another order than the game\'s'); break
            if p.how in ('fit', 'order') and M.links_agree(p) is False: why.append(f'{k}: block {p.label()[:30]}: at {p.addr:#x}, where the order of the files puts it, the game\'s addresses point elsewhere than ours'); break
    return why

def not_ready(M, un, kept):
    """why this file's object cannot land right, or []. (The order of the files among each other is judged afterwards, see out_of_order.)"""
    why = contiguous(M, un)
    for p in un.pieces:
        if p.role == 'held' and p.plain and not (REG[p.kind][0] <= p.addr < REG[p.kind][1]): why.append(f'{p.group}: {p.label()[:30]} stands at {p.addr:#x}, another part of the program')
        if id(p) in kept: why.append(f'{p.nice()[:40]} has no place in the game, but {kept[id(p)].nice()[:40]} points at it, so the linker keeps it')
    for p in un.pieces:
        if p.kind == '.bss' and p.role == 'held' and not p.comdat and p.addr >= COMMON0: why.append(f'.bss: block {p.label()[:30]} stands at {p.addr:#x}, among the globals the linker places one by one: in the game it is a global without a value (not static, not "= 0")')
    sb = short_block(M, un)
    if sb:
        others = sorted({v.rel[4:] for v, k, how in M.trio_odd if k == un.trio and v is not un})
        why.append(f'.data: the game\'s block of this file goes on for {sb[1] - sb[0]} bytes behind ours ({sb[0]:#x}-{sb[1]:#x}): ' + (f'{", ".join(others[:3])}{" ..." if len(others) > 3 else ""} has variables there, they belong into this file' if others else 'variables still to be written'))
    return why

def out_of_order(units):
    """Among files that are ready by themselves: whose block stands out of the files' order? For each group the largest set of files whose
    stretches follow each other as the files do is kept; the others are the culprits, each named once: {id(unit): reason}."""
    bad = {}
    for g in GROUPS:
        S = [(un, sp) for un in units for sp in [held_span(un, g)] if sp]
        n = len(S); best = [1] * n; back = [-1] * n
        for i in range(n):
            lo = S[i][1][0]
            for j in range(i):
                if S[j][1][1] <= lo and best[j] + 1 > best[i]: best[i] = best[j] + 1; back[i] = j
        keep = set(); i = max(range(n), key=lambda q: best[q]) if n else -1
        while i >= 0: keep.add(i); i = back[i]
        K = sorted(keep)
        for i in range(n):
            if i in keep or id(S[i][0]) in bad: continue
            un, (lo, hi) = S[i]; j = bisect.bisect_left(K, i); a = S[K[j - 1]] if j else None; b = S[K[j]] if j < len(K) else None
            if a and a[1][1] > lo: bad[id(un)] = f'{g}: stands at {lo:#x}, out of the files\' order: {a[0].rel[4:]}, which comes before it, ends at {a[1][1]:#x}'
            elif b and b[1][0] < hi: bad[id(un)] = f'{g}: stands at {lo:#x}-{hi:#x}, out of the files\' order: {b[0].rel[4:]}, which comes behind it, begins at {b[1][0]:#x}'
            else: bad[id(un)] = f'{g}: stands at {lo:#x}, out of the files\' order'
    return bad

def choose(M, units, force=False):
    """(the files to link, [(file left out, [reasons])])"""
    if force: return list(units), []
    kept = {id(q): by for q, by in M.kept_gone()}; left = {}; ok = []
    for un in units:
        w = not_ready(M, un, kept)
        if w: left[id(un)] = w
        else: ok.append(un)
    bad = out_of_order(ok)
    return [un for un in ok if id(un) not in bad], [(un, left.get(id(un)) or [bad[id(un)]]) for un in units if id(un) in left or id(un) in bad]

def patch(un, redirect, moved, drop, add):
    """a copy of the object with: undefined names in `redirect` {index: new name} renamed; symbols of pieces taken out, `moved`
    {index: new name}, turned into dead names while every link that used them goes to the new, undefined name; the sections in `drop`
    emptied (no bytes, no links); new public names `add` [(name, section number, offset)]"""
    b = bytearray(un.obj.b); mach, n, ts, sp, ns, opt, ch = struct.unpack_from('<HHIIIHH', b, 0)
    strtab = bytearray(b[sp + 18 * ns:]); body = b[:sp + 18 * ns]; tag = zlib.crc32(un.rel.encode())
    def nm8(name):
        e = name.encode('latin1')
        if len(e) <= 8: return e.ljust(8, b'\0')
        o = len(strtab); strtab.extend(e + b'\0'); return struct.pack('<II', 0, o)
    for i, name in redirect.items(): body[sp + 18 * i:sp + 18 * i + 8] = nm8(name)
    extra = bytearray(); newidx = {}
    for i, name in moved.items():
        body[sp + 18 * i:sp + 18 * i + 8] = nm8(f'_dead_{tag:08x}_{i}')
        newidx[i] = ns + len(extra) // 18; extra += nm8(name) + struct.pack('<IhHBB', 0, 0, 0, 2, 0)
    for i in range(n):
        o = 20 + opt + 40 * i; rs, ro, rp, lp, nr = struct.unpack_from('<IIIIH', body, o + 16)
        for r in range(nr):
            k = struct.unpack_from('<I', body, rp + 10 * r + 4)[0]
            if k in newidx: struct.pack_into('<I', body, rp + 10 * r + 4, newidx[k])
        if (i + 1) in drop:      # no bytes, no links, no alignment, and the mark "not part of the program" (0x800): the linker has nothing to place
            fl = struct.unpack_from('<I', body, o + 36)[0]
            struct.pack_into('<II', body, o + 16, 0, 0); struct.pack_into('<H', body, o + 32, 0); struct.pack_into('<I', body, o + 36, (fl & ~0x00f00000) | 0x00100800)
    # a piece that goes with a function taken out (its clean-up code and table: the game holds one for several identical functions) would go
    # out with it: it goes with a function in front of it that stays
    stays = lambda num: max((p.sec.num for p in un.pieces if p.kind == '.text' and p.comdat in (1, 2) and p.sec.num not in drop and p.sec.num < num), default=0)
    for y in un.obj.symbols:
        if y and y.cls == 3 and y.naux and y.sec > 0 and y.sec not in drop and un.obj.sections[y.sec - 1].sel == 5 and un.obj.sections[y.sec - 1].assoc in drop and stays(y.sec):
            struct.pack_into('<H', body, sp + 18 * (y.idx + 1) + 12, stays(y.sec))
    for name, sec, off in add: extra += nm8(name) + struct.pack('<IhHBB', off, sec, 0, 2, 0)
    struct.pack_into('<I', body, 12, ns + len(extra) // 18); struct.pack_into('<I', strtab, 0, len(strtab))
    return bytes(body) + bytes(extra) + bytes(strtab)

class Result: pass

def link(M, live, D, whole=False, say=print):
    """Link the files `live` (ready or forced) for real in folder D and compare. Returns a Result:
      .out      the linker's program (coff.Exe);  .landed {game address: address in the output} for every name the tool gave
      .pieces   [(piece, where it landed or None)] for every piece of ours given to the linker as it is
      .given    {(piece id, offset): address} of links whose target address this tool supplied (counted as taken)
      .told     the same for links that this tool pointed at another linked piece: the copy the game kept of a merged function. Which copy
                that is this tool had to say; where it stands the linker did
      .blobs    [(group, from, to)]: the original's bytes
      .filler   [(from, to)]: gaps between two pieces that the linker fills by itself to put the second on its line
      .cuts     the stretches the linker made by itself in a --whole link: [(name, from, to)]"""
    exe = M.exe; liveset = set(id(u) for u in live); res = Result(); res.live = live
    # ---- which pieces stay, which names are redirected
    every = whole and M.L is not None and len(live) == len(M.order)      # everything is linked: then the linker places the uninitialised globals too (change 3 is not needed)
    if whole: import whole as WH
    imports = WH.import_names(M) if whole and M.L else [[], []]; later = set(imports[1])
    need = collections.defaultdict(set)        # address -> wanted as a name
    stay = {}                                  # id(piece) -> True for pieces LINK gets as they are
    first_def = {}
    for un in live:
        for p in un.pieces:
            if p.comdat == 2 and p.name and p.name not in first_def: first_def[p.name] = p
    plans = []; res.given = {}
    for un in live:
        red = {}; mov = {}; drop = set(); add = []; o = un.obj
        for p in un.pieces:
            if p.role == 'held': stay[id(p)] = True; continue
            if p.addr is None: continue                                   # no address known: the linker decides (it should drop it)
            if p.comdat == 2 and p.name and first_def[p.name].role == 'held' and first_def[p.name].addr == p.addr: continue   # the linker picks the first by itself
            drop.add(p.sec.num)
        for y in o.symbols:
            if not y or y.cls not in (2, 3, 6, 105): continue      # public, static, label, weak
            if y.cls == 105:      # a weak name stands for another of the object: where that one's piece is taken out, it goes the same way
                y2 = o.symbols[u(y.aux, 'I', 0)[0]]; p = un.bysec.get(y2.sec) if y2.sec > 0 else None
                if p is not None and p.sec.num in drop: mov[y.idx] = at(p.addr + y2.value); need[p.addr + y2.value].add(1)
                continue
            if y.sec > 0:
                p = un.bysec.get(y.sec)
                if un.stub and y.cls == 2: red[y.idx] = '_stub' + y.name; continue      # the import library on the command line defines the name too
                if p is not None and p.sec.num in drop and not (y.cls == 3 and y.naux and y.name == p.sec.name):
                    mov[y.idx] = at(p.addr + y.value); need[p.addr + y.value].add(1)
                continue
            if y.sec == 0 and M.L and y.name.startswith('__imp_'):      # with the libraries the linker finds the imports by itself
                if y.name in later: red[y.idx] = WH.LATER + y.name
                continue
            if y.sec != 0 or every and y.name in M.common: continue
            tg = M.target(un, y)
            if tg[0] == 'def':
                D_ = M.defs[tg[1]]
                if any(id(u2) in liveset and not u2.stub and (pp.role == 'held' or (pp.comdat == 2 and first_def.get(pp.name) is not None and first_def[pp.name].role == 'held')) for u2, pp, yy in D_): continue   # a chosen file defines it: real resolution
            a = M.game_addr(un, y)
            if a is None: continue
            red[y.idx] = at(a); need[a].add(1)
        for p in un.pieces:
            if stay.get(id(p)):
                for off, k, t_ in p.relocs:
                    if (red.get(k) or mov.get(k) or '').startswith('_at_'): res.given[id(p), off] = int((red.get(k) or mov[k])[4:], 16)
        plans.append((un, red, mov, drop, add))
    # every kept piece gets its address as a name, for /INCLUDE and for the check
    include = []
    for un, red, mov, drop, add in plans:
        for p in un.pieces:
            if stay.get(id(p)): add.append((at(p.addr), p.sec.num, 0)); include.append(at(p.addr))
    # names wanted inside kept pieces at other offsets
    spans = sorted((p.addr, p.addr + p.size, p) for un in live for p in un.pieces if stay.get(id(p))); ss = [x[0] for x in spans]
    byunit = {id(un): add for un, red, mov, drop, add in plans}
    blobneed = []; need[0x5778cd].add(1)       # the program's entry point
    for a in sorted(need):
        i = bisect.bisect_right(ss, a) - 1
        if not (i >= 0 and a < spans[i][1]):   # pieces can overlap when a block of ours is longer than the game's: look further back
            i = next((j for j in range(i, max(i - 40, -1), -1) if spans[j][0] <= a < spans[j][1]), -1)
        if i >= 0:
            p = spans[i][2]
            if a != p.addr: byunit[id(p.unit)].append((at(a), p.sec.num, a - p.addr))
        else: blobneed.append(a)
    # a link whose address this tool gave is taken; one that it only pointed at another piece of ours (the copy the game kept of a merged
    # function) is the linker's: the piece's place comes out of the link
    bn = set(blobneed); res.told = {k: a for k, a in res.given.items() if a not in bn}; res.given = {k: a for k, a in res.given.items() if a in bn}
    # ---- what the linker makes by itself in a whole link: cut out of the blobs
    res.cuts = WH.cuts(M, D) if whole else []; regions = WH.regions(M, D) if whole else []
    # ---- blobs: the stretches between our pieces. Each stands in a group (the name of its section) and at a place in the link order:
    # before the first chosen file that has a piece behind it, or behind all files (tail). A stretch between pieces of two groups goes to
    # the tail of the earlier group, where the libraries' share of a group stands.
    blobs = collections.defaultdict(list); tail = []; nblob = 0; covered = []; res.filler = []; res.blobs = []; first = []; last = []
    def blob(g, a, b, ui):
        nonlocal nblob
        k = PART[g.split('$')[0]] if g.split('$')[0] in PART else '.rdata'
        for nm, ca, cb in res.cuts:            # a stretch the linker makes itself: leave it out, and keep the pieces apart
            if a < cb and ca < b:
                if a < ca: blob(g, a, ca, ui)
                if cb < b: blob(g, cb, b, ui)
                return
        syms = [(at(x), 1, x - a, 2) for x in blobneed[bisect.bisect_left(blobneed, a):bisect.bisect_left(blobneed, b)]]
        if not any(s[2] == 0 for s in syms): syms.insert(0, (at(a), 1, 0, 2))
        f = D / f'blob_{g[1:].replace("$", "-")}_{a:08x}.obj'; nblob += 1
        sec = dict(name=g, flags=0xC0000040 if g.startswith('.idata') else FLAG[k], align=1)       # import tables are writable, as Microsoft's import libraries have them
        if k == '.bss': sec['size'] = b - a
        else: sec['data'] = exe.rd(a, b - a)
        if sec.get('data') is not None and len(sec['data']) != b - a: raise LinkFailed(f'the game has no bytes for {a:#x}-{b:#x}')
        write_obj(f, [sec], syms); (blobs[ui] if ui is not None else tail).append(f.name); covered.append((a, b)); res.blobs.append((g, a, b))
    def gap(a, b, bg, g, ui):
        """the stretch a-b between a piece of group bg (None: the start) and a piece of group g of file ui (None: the end): one blob, or
        several where a stretch has a group name of its own (whole links). A blob of the next piece's group stands right before that
        piece's file; every other blob stands behind all files, where the libraries' share of a group is."""
        marks_ = sorted({a, b} | {x for rg, ra, rb in regions for x in (ra, rb) if a < x < b})
        for x, y in zip(marks_, marks_[1:]):
            sg = next((rg for rg, ra, rb in regions if ra <= x < rb), None) or (bg if bg is not None and bg != g else g if g is not None else bg)
            blob(sg, x, y, ui if sg == g else None)
    def filler(a, b, align, k):
        """does the linker fill a-b by itself, putting the next piece on its line? Then the game must have its filler there: int 3 between code, zeros else"""
        # (up to a 32-byte line, not only the piece's own: an empty section of a library's member in between may ask for that much)
        return any(b == a + (-a % al) for al in (align, 4, 8, 16, 32, 64) if al >= align) and (k == '.bss' or set(exe.rdz(a, b - a)) == {0xcc if k == '.text' else 0})
    for k in REG if M.L else [k for k in REG if k != '.data1']:
        lo, hi = REG[k] if k != '.bss' or not every else (BSS0, COMMON0)
        iv = sorted((p.addr, p.addr + p.size, p.unit.index, p.group, p.align) for un in live for p in un.pieces if stay.get(id(p)) and p.kind == k and lo <= p.addr < hi)
        for (a1, b1, u1, g1, l1), (a2, b2, u2, g2, l2) in zip(iv, iv[1:]):
            if GROUPS.index(g2) < GROUPS.index(g1): raise LinkFailed(f'{g2} at {a2:#x} stands before {g1} at {a1:#x}: not the order of the groups (model.GROUPS)')
        pos = lo; before = None; bg = None
        for a, b, ui, g, al in iv:
            if a > pos and bg is not None and filler(pos, a, al, k): res.filler.append((pos, a))
            elif a > pos and not (bg == g and ui == before): gap(pos, a, bg, g, ui)      # between two pieces of one file the linker pads by itself: no blob there
            pos = max(pos, b); before = ui; bg = g
        if pos < hi and not (every and k == '.data' and not any(exe.rd(pos, hi - pos))): gap(pos, hi, bg or k, None, None)       # (zeros at the end of .data are the unpacking tool's, see whole.rebuild)
    if whole:
        try:
            tail += WH.inputs(M, D, blobneed, data1=not M.L)
            if M.L: first, last = WH.import_inputs(M, D, imports)
            if every:      # The linker meets the libraries' globals before ours, for it lays them out behind ours, in the reverse of that order. (In the
                # complete link, tools/link/konami.py, that comes about by itself, and all stand at the game's address. Here the libraries' members
                # stand among the objects, so a first object names their globals in that order.)
                mine = {y.name for un in live if not un.lib for y in un.obj.symbols if y and y.cls == 2 and y.sec == 0 and y.value}
                write_obj(D / 'globals.obj', [], [(n, 0, M.common[n], 2) for a, n in sorted(((M.ext[n], n) for n in M.common if n in M.ext and n not in mine and n not in M.defs), reverse=True)])
                first = ['globals.obj'] + first
        except WH.Failed as e: raise LinkFailed(str(e))
        covered += [WH.RSRC] if M.L else [WH.DATA1, WH.RSRC]; nblob += 1 if M.L else 2
    covered.sort(); cs = [c[0] for c in covered]; outside = []
    for a in blobneed:        # an address that lies in no blob (outside the four parts, or in padding between two pieces of ours): a fixed number
        i = bisect.bisect_right(cs, a) - 1
        if not (i >= 0 and a < covered[i][1]): outside.append(a)
    unknown = set()
    for un, red, mov, drop, add in plans:      # names nobody defines and whose address we do not know: give them 0, and say so
        for y in un.obj.symbols:
            if y and y.cls == 2 and y.sec == 0 and y.idx not in red and not y.value and y.name not in M.common and not (M.L and y.name.startswith('__imp_')):
                if not any(id(u2) in liveset for u2, pp, yy in M.defs.get(y.name, [])): unknown.add(y.name)
    write_obj(D / 'fixed.obj', [], [(at(a), -1, a, 2) for a in outside] + [(n, -1, 0, 2) for n in sorted(unknown)])
    # ---- write the objects and the command
    rsp = ['/NOLOGO', '/NODEFAULTLIB', '/INCREMENTAL:NO', '/SUBSYSTEM:WINDOWS', '/BASE:0x400000', '/FIXED', '/OPT:REF', '/OPT:NOICF', '/MERGE:.xdata=.rdata', '/MERGE:.CRT=.data',
           '/MAP:out.map', '/OUT:out.exe', f'/ENTRY:{at(0x5778cd)[1:]}']
    if whole: rsp += ['/DEBUG', '/PDB:' + WH.pdb()[0]]        # with the options above, /DEBUG leaves /OPT:REF and the layout as they are
    rsp += first
    for un, red, mov, drop, add in plans:
        rsp += blobs.get(un.index, [])
        f = f'{un.index:03d}_' + re.sub(r'\W+', '_', un.rel[4:]) + '.obj'; (D / f).write_bytes(patch(un, red, mov, drop, add)); rsp.append(f)
    rsp += tail + ['fixed.obj'] + last + [f'/INCLUDE:{n}' for n in include]
    (D / 'link.rsp').write_text('\n'.join(rsp) + '\n')
    for turn in range(2 if whole else 1):      # a whole link runs twice into the same .pdb: the game's debug record has age 2
        p = subprocess.run([W, LINK, '@link.rsp'], cwd=D, capture_output=True, text=True, errors='replace')
        if p.returncode: break
    msg = [l for l in (p.stdout + p.stderr).splitlines() if l.strip() and 'LNK4099' not in l]      # LNK4099: Microsoft's own .pdb of a library is not here
    say(f'{nblob} blobs, {len(include)} pieces of ours, {len(unknown)} names without an address (set to 0{": " + ", ".join(sorted(unknown)[:6]) if unknown else ""}), linker messages: {len(msg)}')
    for l in msg[:40]: say('   LINK:', l[:300])
    if p.returncode or not (D / 'out.exe').exists() or not (D / 'out.map').exists():
        raise LinkFailed(f'LINK.EXE gave no program (exit {p.returncode}); the command is in {D}/link.rsp; it says: ' + ' | '.join(msg[:8])[:900])
    res.landed = {}
    for l in (D / 'out.map').read_text(errors='replace').splitlines():
        q = l.split()
        if len(q) >= 3 and q[1].startswith('_at_') and re.fullmatch(r'[0-9a-f]{8}', q[2]): res.landed[int(q[1][4:], 16)] = int(q[2], 16)
    if not res.landed: raise LinkFailed(f'{D}/out.map names none of our pieces')
    res.out = Exe(D / 'out.exe'); res.pieces = [(p, res.landed.get(p.addr)) for un in live for p in un.pieces if stay.get(id(p))]
    res.unknown = unknown; res.messages = msg; res.dir = D
    return res

def marks(M, res):
    """For every byte of the game's file: how the link gave it. {file offset: 1 built and equal to Konami's byte, 3 the same from a library's member, 2 built and different}
    (every other byte is taken). Built: see the first comment."""
    exe = M.exe; out = res.out; mark = {}
    for p, got in res.pieces:
        if got != p.addr or p.data is None: continue
        o = exe.off(p.addr)
        if o is None: continue
        g = exe.rd(p.addr, p.size); w = out.rd(p.addr, p.size); skip = set()
        for off, k, t_ in p.relocs:
            if (id(p), off) in res.given: skip.update(range(off, off + 4))
        for i in range(min(len(g), len(w))):
            if i not in skip: mark[o + i] = (3 if p.unit.lib else 1) if g[i] == w[i] else 2
    return mark

def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]; ready = '--force' not in sys.argv; allu = '--all' in sys.argv; whole = '--whole' in sys.argv
    if not args and not allu: print(__doc__); return 0
    M = Model(LB.find() if whole and '--no-libs' not in sys.argv else None); exe = M.exe
    name = ('whole' if whole else 'all') if allu else re.sub(r'\W+', '_', args[0].strip('/'))
    D = WORK / 'real' / (name + ('' if ready else '_force')); shutil.rmtree(D, ignore_errors=True); D.mkdir(parents=True)
    units = [un for un in M.order if (allu or any(un.rel.startswith(a) for a in args))]
    live, left = choose(M, units, force=not ready)
    # a file the tools cannot even put into the order of the files must not look ready by not being mentioned
    left += [(un, ['has no place in the order of the files: no code with a // PC line, and nothing that matches points at its variables']) for un in M.units if un.index is None and not un.lib and (allu or any(un.rel.startswith(a) for a in args))]
    print(f'{len(live)} files linked for real' + (f', {len(left)} left out as not ready' if ready else ''))
    for un, w in left: print(f'   not ready: {un.rel}: {w[0]}')
    with open(D / 'files.tsv', 'w') as f:       # every file's verdict, for ready.py: a file that is not listed here is not known to be ready
        f.write('source\tverdict\treasons\n'); [f.write(f'{un.rel}\tlinked\t\n') for un in live]; [f.write(f'{un.rel}\tnot ready\t{" | ".join(w)}\n') for un, w in left]
    try: res = link(M, live, D, whole=whole)
    except LinkFailed as e: print('NO RESULT:', e); sys.exit(f'reallink.py: {e}')
    out = res.out
    print('sections of the output:', ', '.join(f'{nm} {va:#x}+{vs:#x}' for nm, va, rs, ro, fl, vs in out.sec))
    tot = collections.Counter(); bad_units = collections.OrderedDict()
    for p, got in res.pieces:
        ok = got == p.addr; tot[p.group, ok] += 1; tot[p.group, 'bytes', ok] += p.size
        if ok and p.data is not None:
            g = exe.rd(p.addr, p.size); o_ = out.rd(p.addr, p.size); tot[p.group, 'equal bytes'] += sum(1 for x, y in zip(g, o_) if x == y)
        if not ok: bad_units.setdefault(id(p.unit), [p.unit, 0, (p, got)])[1] += 1
    print(f'{"group":10}{"pieces":>8}{"at the game address":>24}{"elsewhere":>11}{"bytes in place":>16}{"of them equal to the game":>27}')
    for g in sorted({k[0] for k in tot}, key=GROUPS.index):
        ok, no = tot[g, True], tot[g, False]
        print(f'{g:10}{ok + no:>8}{ok:>24}{no:>11}{tot[g, "bytes", True]:>16,}{tot[g, "equal bytes"]:>27,}')
    print(f'{len(live) - len(bad_units)} of {len(live)} files: every piece landed at the game\'s address')
    for un, nb, (p, got) in bad_units.values():
        print(f'   {un.rel}: {nb} pieces elsewhere; first: {p.group} {p.nice()[:40]} wanted {p.addr:#x}, landed ' + (f'{got:#x} ({got - p.addr:+d})' if got else 'nowhere (dropped by the linker)'))
    # whole-stretch bytes
    for k in ('.text', '.rdata', '.data'):
        iv = [(p.addr, p.size) for p, got in res.pieces if p.kind == k and p.data is not None]
        if not iv: continue
        lo = min(a for a, s_ in iv); hi = max(a + s_ for a, s_ in iv); g = exe.rd(lo, hi - lo); o_ = out.rd(lo, hi - lo)
        if len(o_) == len(g): print(f'{k} {lo:#x}-{hi:#x} (the chosen files\' stretch, blobs between included): {sum(1 for x, y in zip(g, o_) if x == y):,} of {hi - lo:,} bytes equal')
    for p, got in res.pieces:      # a piece in place whose own bytes are not the game's: an open function, or a link that goes wrong
        if got != p.addr or p.data is None: continue
        g = exe.rd(p.addr, p.size); o_ = out.rd(p.addr, p.size); nd = sum(1 for x, y in zip(g, o_) if x != y)
        if nd: print(f'   differs: {p.unit.rel}: {p.group} {p.nice()[:40]} at {p.addr:#x}: {nd} of {p.size} bytes' + ('' if p.same else ' (the function does not match yet)'))
    mk = marks(M, res); c = collections.Counter(mk.values())
    print(f'built or taken, of the file\'s {len(exe.b):,} bytes: {c[1]:,} built by this link and equal to the game, {c[2]:,} built and different, {len(exe.b) - c[1] - c[2]:,} taken (blobs, and addresses this tool gave)')
    return 0

if __name__ == '__main__': sys.exit(main() or 0)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
