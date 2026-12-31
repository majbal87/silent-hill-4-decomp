"""Build the whole program file from what we have today, and say honestly how much of it is ours.
  python3 -I tools/link/build.py      first: a frozen copy of the sources, compiled once
  python3 -I tools/link/image.py      then this. Writes:
      work/link/image.exe     the program: our objects' bytes where an object has the piece, the original's bytes everywhere else
      work/link/report.txt    what agrees and what does not (read its first screen)
      work/link/layout.tsv    every piece of ours with its place in the game: the layout a real link has to give
      work/link/order.tsv     the files in link order, with their stretch of code and of each kind of data
This is NOT a link. Each piece is put at the address the game has it at (the model in tools/link/model.py says how each address is
known); nothing here decides an address. What it proves: with every piece at that address, our bytes are the game's bytes. What it cannot
prove: that the linker puts the pieces there. That is tools/link/reallink.py and the checks of order in the report.
Counting rules (the report's first table):
  built    a byte that comes from one of our objects. A link (4 bytes holding an address) counts as built only if the address it holds
           is known from somewhere else too: a // PC line, or at least two links of ours that agree.
  taken    every other byte: copied from the original. Headers, libraries, code and data nobody wrote yet, padding between sections,
           and links whose target's address was read off this very place.
The program compared with is the game AS KONAMI BUILT IT: the places changed by hand later hold Konami's bytes (tools/hand-edits.tsv, as in
tools/match.py). The changes are put in as the last step, and those bytes count as taken: image.exe is then compared with today's file.
A crash anywhere ends the tool with an error and without the line "whole file": nothing it printed before is a result."""
import sys, struct, pathlib, collections, bisect, csv
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from model import *

def pow2ceil(n):
    a = 1
    while a < n and a < 32: a *= 2
    return a

def main():
    M = Model(); exe = M.exe; orig = exe.b; out = bytearray(orig); mark = bytearray(len(orig))   # 0 taken, 1 built and equal, 2 built and different
    W = WORK; rep = []; P = lambda *a: rep.append(' '.join(str(x) for x in a))
    held = [p for un in M.units for p in un.pieces if p.role == 'held']
    # a piece with a known address that no file of ours holds in its stretch (role 'away') is still ours: built at that address, once
    seen = {(p.kind, p.addr) for p in held}; stray = []
    for un in M.order + [v for v in M.units if v.index is None]:
        for p in un.pieces:
            if p.role == 'away' and (p.kind, p.addr) not in seen: seen.add((p.kind, p.addr)); stray.append(p)
    # ---------- build
    linkstat = collections.Counter(); diffpieces = []; bsscover = []
    for p in sorted(held + stray, key=lambda p: p.addr):
        if p.data is None: bsscover.append((p.addr, p.addr + p.size, p)); continue
        o = exe.off(p.addr)
        if o is None or exe.off(p.addr + p.size - 1) is None:
            if p.kind in ('.data',) and p.addr >= 0x6a7d76: bsscover.append((p.addr, p.addr + p.size, p))    # ours has values, the game keeps it without
            continue
        d = bytearray(p.data); builtmask = bytearray(b'\1' * p.size)
        for off, k, t in p.relocs:
            y = p.unit.obj.symbols[k]; a = M.addr_of(p.unit, y); add = struct.unpack_from('<i', p.data, off)[0]
            if a is None: linkstat['target unknown'] += 1; builtmask[off:off + 4] = b'\0\0\0\0'; continue
            if M.support(p.unit, y) < 2: linkstat['address read off this place only'] += 1; builtmask[off:off + 4] = b'\0\0\0\0'; continue
            v = a + add - (p.addr + off + 4 if t == 0x14 else 0x400000 if t == 7 else 0)
            struct.pack_into('<I', d, off, v & 0xffffffff); linkstat['built'] += 1
        nd = 0
        for i in range(p.size):
            if not builtmask[i]: continue
            out[o + i] = d[i]; e = d[i] == orig[o + i]; mark[o + i] = 1 if e else 2; nd += not e
        if nd: diffpieces.append((p, nd))
    # ---------- the last step: what was changed by hand after Konami's link. Those bytes are taken, whatever our build gave there.
    ed_built = ed_same = 0
    for a, k, w, sure, what in exe.edits:
        o = exe.off(a); ed_built += sum(1 for i in range(len(k)) if mark[o + i]); ed_same += sum(1 for i in range(len(k)) if mark[o + i] == 1)
        out[o:o + len(w)] = w; mark[o:o + len(w)] = bytes(len(w))
    orig = exe.now
    (W / 'image.exe').write_bytes(out)
    # ---------- the regions of the file
    code_end = exe.off(T0) + (T1 - T0)
    regs = [('header (rewritten by a tool after the link)', 0, 0x200),
            ('code: the game', exe.off(T0), exe.off(LIBCODE0)), ('code: libraries', exe.off(LIBCODE0), code_end)]
    names = {'.rdata': 'constants and import tables (.rdata)', '.data': 'variables with values (.data)', '.data1': 'library constants (.data1)', '.rsrc': 'resources (.rsrc)'}
    for nm, va, rs, ro, fl, vs in exe.sec[1:]: regs.append((names[nm], ro, ro + rs))
    regs.sort(key=lambda r: r[1]); full = []; pos = 0
    for nm, a, b in regs:
        if a > pos: full.append(('filler between sections' + (' (holds the end of a hand edit)' if any(orig[pos:a]) else ''), pos, a))
        full.append((nm, a, b)); pos = b
    if pos < len(orig): full.append(('filler at the end', pos, len(orig)))
    P('THE PROGRAM FILE, BYTE BY BYTE'); P(f'frozen copy of the sources: {(F / "WHEN").read_text().strip()};  {len(M.units)} objects;  file size {len(orig):,}')
    P(f'{"":52}{"bytes":>10}{"built, equal":>14}{"built, differ":>14}{"taken":>10}')
    tot = [0, 0, 0, 0]
    for nm, a, b in full:
        c = collections.Counter(mark[a:b]); row = (b - a, c[1], c[2], c[0]); tot = [x + y for x, y in zip(tot, row)]
        P(f'{nm:52}{row[0]:>10,}{row[1]:>14,}{row[2]:>14,}{row[3]:>10,}')
    P(f'{"whole file":52}{tot[0]:>10,}{tot[1]:>14,}{tot[2]:>14,}{tot[3]:>10,}')
    P(f'built and equal: {tot[1] / tot[0]:.1%} of the file.  image.exe equals the original in {sum(1 for x, y in zip(out, orig) if x == y):,} of {len(orig):,} bytes (taken bytes are equal by definition).')
    ne = sum(len(e[1]) for e in exe.edits)
    P(f'changed by hand after Konami\'s link: {ne} bytes in {len(exe.edits)} places (tools/hand-edits.tsv; {sum(len(e[1]) for e in exe.edits if e[3] == "sure")} bytes sure, the others inferred). They are put in last and count as taken;')
    P(f'  before that step our build had {ed_built} of them, {ed_same} equal to Konami\'s bytes as the table gives them. The new code the changes jump to (docs/hand-edits.md) lies in library space: taken.')
    P(f'pieces built: {len(held):,} that a file of ours holds in its stretch, {len(stray):,} more whose address is known but which stand outside the stretch of every file that has them (see below)')
    P(f'links (4 bytes each): {linkstat["built"]:,} built; taken: {linkstat["target unknown"]:,} whose target has no known address, {linkstat["address read off this place only"]:,} whose address is known from this one place only')
    # game code, taken bytes: where
    g0, g1 = exe.off(T0), exe.off(LIBCODE0); inside = between = 0; homes = sorted(un.home for un in M.units if un.home); hs = [h[0] for h in homes]
    for o in range(g0, g1):
        if mark[o]: continue
        a = T0 + o - g0; i = bisect.bisect_right(hs, a) - 1
        if i >= 0 and a < homes[i][1]: inside += 1
        else: between += 1
    P(f'taken bytes of the game\'s code: {inside:,} inside the stretch of a file we have (functions its source lacks or places wrongly), {between:,} between files (no source yet)')
    bss0 = 0x6a7d76; bss1 = 0x13de000; cov = 0; last = bss0
    for a, b, p in sorted(bsscover, key=lambda t: t[:2]):
        if b > last: cov += b - max(a, last); last = b
    com = [(M.ext[n], sz, n) for n, sz in M.common.items() if n in M.ext]
    comb = sum(sz for a, sz, n in com if bss0 <= a < bss1)
    P(f'memory without bytes in the file (.bss, {bss1 - bss0:,} bytes): {cov:,} claimed by files\' own blocks, {comb:,} by uninitialised globals the linker places one by one')
    P()
    # ---------- pieces that differ
    P('PIECES OF OURS WHOSE BYTES DIFFER FROM THE GAME (open functions, wrong values)'); P(f'{len(diffpieces)} pieces')
    for p, nd in diffpieces: P(f'  {p.addr:#010x} {p.kind:6} {p.label()[:50]:50} {nd:5} of {p.size} bytes  {p.unit.rel}')
    P()
    # ---------- order of files
    with open(W / 'order.tsv', 'w') as f:
        f.write('index\tsource\tcode_from\tcode_to\trdata_from\trdata_to\tdata_from\tdata_to\tbss_from\tbss_to\n')
        for un in M.order:
            sp = lambda k: '\t'.join(f'{x:08x}' for x in un.span[k]) if k in un.span else '\t'
            f.write(f'{un.index}\t{un.rel}\t' + ('\t'.join(f'{x:08x}' for x in un.home) if un.home else '\t') + f'\t{sp(".rdata")}\t{sp(".data")}\t{sp(".bss")}\n')
    with open(W / 'layout.tsv', 'w') as f:
        f.write('address\tsize\tkind\trole\thow\tsame_bytes\tsource\tsection\tname\n')
        for un in M.units:
            for p in un.pieces:
                f.write(f'{p.addr or 0:08x}\t{p.size}\t{p.kind}\t{p.role}\t{p.how or ""}\t{int(p.same)}\t{un.rel}\t{p.sec.num}\t{p.label()}\n')
    P('THE ORDER OF THE FILES'); P(f'{len(M.order)} files have a place (work/link/order.tsv). Their order is the order of their code in the game; files without code stand by their data.')
    nowhere = [un.rel for un in M.units if un.index is None]
    if nowhere: P('no place known (no code and no data that anything matching points at):', ', '.join(nowhere))
    ov = [(a, b) for a, b in zip(M.order, M.order[1:]) if a.home and b.home and b.home[0] < a.home[1]]
    for a, b in ov: P(f'  STRETCHES OVERLAP  {a.rel} {a.home[0]:#x}-{a.home[1]:#x}  and  {b.rel} {b.home[0]:#x}-{b.home[1]:#x}')
    for k in ('.rdata', '.data', '.bss'):
        seq = [(un.span[k], un) for un in M.order if k in un.span]; inv = []
        for (s1, u1), (s2, u2) in zip(seq, seq[1:]):
            if s2[0] < s1[0]: inv.append((u1, s1, u2, s2))
        P(f'  {k}: {len(seq)} files have a stretch; {len(inv)} stand before their neighbour in code order:')
        for u1, s1, u2, s2 in inv: P(f'      {u2.rel} {s2[0]:#x} comes after {u1.rel} {s1[0]:#x} in the code, but before it here')
    P()
    # ---------- functions inside each file
    fn = {}
    try:
        for r in csv.DictReader(open(R / 'work/pc/functions.tsv'), delimiter='\t', quoting=3): fn[int(r['address'], 16)] = (int(r['size']), r['name'])
    except OSError: pass
    fa = sorted(fn)
    def known(a, b):   # what Ghidra's list has in [a, b)
        i = bisect.bisect_left(fa, a); j = bisect.bisect_left(fa, b); return fa[i:j]
    P('FUNCTIONS INSIDE EACH FILE, AGAINST THE PROGRAM')
    P('The compiler writes a file\'s functions into its object in a fixed order, and the linker keeps that order. So inside a file\'s stretch the')
    P('game must show our functions in our object\'s order, each right behind the one before (16-byte lines), nothing between, nothing missing.')
    clean = 0; findings = collections.Counter()
    for un in M.order:
        if not un.home: continue
        L = []; seq = [p for p in un.pieces if p.group == '.text' and p.role == 'held']
        for a, b in zip(seq, seq[1:]):
            e = a.addr + a.size; e += -e % b.align
            if b.addr < a.addr: L.append(f'ORDER   {b.nice()} ({b.addr:#x}) stands before {a.nice()} ({a.addr:#x}) in the game, after it in our object'); findings['order'] += 1
            elif b.addr > e:
                k = known(e, b.addr); L.append(f'GAP     {b.addr - e:6} bytes of the game at {e:#x}-{b.addr:#x}, between {a.nice()} and {b.nice()}: ' + (f'{len(k)} functions in Ghidra\'s list ({", ".join(f"{x:#x}" for x in k[:6])}{" ..." if len(k) > 6 else ""})' if k else 'no function known there')); findings['gap'] += 1; findings['gap bytes'] += b.addr - e
            elif b.addr < e: L.append(f'OVERLAP {b.nice()} ({b.addr:#x}) begins inside {a.nice()} ({a.addr:#x}, {a.size} bytes)'); findings['overlap'] += 1
        for p in seq:
            if not p.same: L.append(f'DIFFERS {p.nice()} ({p.addr:#x})'); findings['differs'] += 1
        for p in un.pieces:
            if p.kind == '.text' and p.role == 'away': L.append(f'AWAY    {p.nice()} has the address {p.addr:#x} ({p.how}), outside this file and outside every file\'s stretch'); findings['away'] += 1
            if p.kind == '.text' and p.role == 'dup' and p.comdat == 1:
                h = M.held_code[p.addr]; findings['merged'] += 1
                if not p.same: L.append(f'MERGED? {p.nice()} is said to be {h.unit.rel}\'s {h.nice()} at {p.addr:#x}, but the bytes differ'); findings['merged, bytes differ'] += 1
        for a, n in un.missing: L.append(f'MISSING {n}: a // PC line ({a:#x}) but no such function in the object'); findings['missing'] += 1
        if L: P(f'{un.rel}  {un.home[0]:#x}-{un.home[1]:#x}'); [P('    ' + x) for x in L]
        else: clean += 1
    P(f'{clean} of {sum(1 for un in M.order if un.home)} files with code: every function in place and in order, nothing between.  Findings: {dict(findings)}')
    P('("merged" = a function of ours whose address lies in another file: the linker folded it into an identical function there. Not a fault.)')
    gone = [p for un in M.units for p in un.pieces if p.kind == '.text' and p.role == 'gone']
    P(f'{len(gone)} functions in our objects have no address at all ({sum(1 for p in gone if p.comdat == 2)} of them inline copies from headers): nothing matching calls them, so the linker would drop them, as Konami\'s did.')
    P()
    if M.known_unused: P('tools/link/known.tsv has lines that name no piece of ours any more: ' + ', '.join(f'{a} {b}' for a, b in M.known_unused)); P()
    kg = M.kept_gone()
    P(f'{len(kg)} pieces without a place in the game would be KEPT by the linker all the same, because a piece it keeps points at them. Each pushes')
    P('everything behind it out of place; the game\'s file did not have it, or had it elsewhere:')
    for q, by in sorted(kg, key=lambda t_: (t_[0].unit.index if t_[0].unit.index is not None else 9999, t_[0].sec.num)): P(f'  {q.unit.rel[4:]:50} {q.group:7} {q.nice()[:44]:44} {q.size:5} bytes, wanted by {by.nice()[:40]}')
    P()
    P('CODE BETWEEN THE FILES (nobody\'s yet)')
    prev = T0; tb = 0; rows = []
    for un in [u for u in M.order if u.home] + [None]:
        lo = un.home[0] if un else LIBCODE0
        if lo > prev:
            k = known(prev, lo); cov = sum(1 for o in range(exe.off(prev), exe.off(lo)) if mark[o]); pad = sum(1 for x in exe.rd(prev, lo - prev) if x in (0x90, 0xcc))
            if lo - prev - cov > 0: rows.append((prev, lo, len(k), cov, pad, un.rel if un else 'the libraries')); tb += lo - prev - cov
        prev = max(prev, un.home[1]) if un else prev
    P(f'{len(rows)} stretches, {tb:,} bytes not built'); 
    awayat = collections.defaultdict(set)
    for un in M.units:
        for p in un.pieces:
            if p.kind == '.text' and p.role == 'away': awayat[p.addr].add(p.nice())
    aa = sorted(awayat)
    for a, b, n, cov, pad, nx in rows:
        P(f'  {a:#x}-{b:#x} {b - a:6} bytes, {n:3} functions in Ghidra\'s list, before {nx}' + (f' ({cov} bytes of it are pieces of other files)' if cov else ''))
        for x in aa[bisect.bisect_left(aa, a):bisect.bisect_left(aa, b)]:
            P(f'        {x:#x} is {" = ".join(sorted(awayat[x])[:4])[:150]}: our objects have it, but no file of ours holds it here')
    P()
    # ---------- data inside each file
    P('VARIABLES, CONSTANTS AND TEXT OF EACH FILE')
    P('A file\'s variables form one block per kind (.data with values, .rdata constant, .bss without values); the linker keeps each block whole and')
    P('puts the blocks in the order of the files. Shared constants and texts (one per value in the whole program) go with the first file that has them.')
    def explain(p):
        """variable by variable: where the game has it, against where our block has it"""
        S = [y for y in p.syms if not y.name.startswith(('$', '.'))]; out = []; base = p.addr
        for i, y in enumerate(S):
            end = S[i + 1].value if i + 1 < len(S) else p.size; n = end - y.value; d = None
            if n <= 0: continue
            if y.value in p.symvotes: d = p.symvotes[y.value].most_common(1)[0][0] - (base + y.value)
            elif p.data is not None:
                mine = p.data[y.value:end]; rl = [r[0] - y.value for r in p.relocs if y.value <= r[0] < end]
                def eq(a):
                    g = exe.rd(a, n)
                    if len(g) < n: return False
                    pos = 0
                    for o in sorted(rl):
                        if mine[pos:o] != g[pos:o]: return False
                        pos = o + 4
                    return mine[pos:] == g[pos:]
                if eq(base + y.value): d = 0
                elif n >= 8 and any(mine):
                    for k in range(4, 2048, 4):
                        if eq(base + y.value - k): d = -k; break
                        if eq(base + y.value + k): d = k; break
            out.append((y.name, y.value, d))
        runs = []
        for nm, off, d in out:
            if runs and runs[-1][0] == d: runs[-1][2] = nm; runs[-1][3] += 1
            else: runs.append([d, nm, nm, 1])
        return '; '.join((f'{r[1]}' + (f' .. {r[2]} ({r[3]})' if r[3] > 1 else '')) + (' in place' if r[0] == 0 else (' (no link of ours tells where)' if p.data is None else ' not found near') if r[0] is None else f' {abs(r[0])} bytes {"later" if r[0] > 0 else "earlier"} in the game') for r in runs[:10]) + (' ...' if len(runs) > 10 else '')
    dclean = 0; dfind = collections.Counter(); sec_of = lambda a: 'the code' if T0 <= a < 0x5b7000 else '.rdata' if a < 0x5d5000 else '.data' if a < bss0 else '.bss' if a < bss1 else 'beyond'
    for un in M.order + [u for u in M.units if u.index is None]:
        L = []
        for p in un.pieces:
            if p.kind == '.text': continue
            if len(p.votes) > 1 and not p.comdat:
                top = p.votes.most_common(1)[0][0]; odd = []
                for off, c in sorted(p.symvotes.items()):
                    for a in c:
                        if a - off != top:
                            nm = next((y.name for y in p.syms if y.value == off), f'+{off:#x}'); odd.append(f'{nm} at {a:#x} (block start would be {a - off:#x})')
                L.append(f'SPLIT   the {p.group} block ({p.size} bytes) starts at {top:#x} by most links, but its variables do not stand as in our object: ' + explain(p)); dfind['split blocks'] += 1
            if p.addr is None and not p.comdat:
                L.append(f'NOPLACE the {p.kind} block ({p.size} bytes: {p.label()[:60]}) is not found: nothing matching points at it and its bytes do not follow the neighbour\'s block'); dfind['blocks without a place'] += 1
            if p.addr is not None and not p.comdat:
                want = {'.data': '.data', '.rdata': '.rdata', '.bss': '.bss'}[p.kind]; got = sec_of(p.addr)
                if got != want:
                    hint = {('.data', '.rdata'): 'the game has it constant (const)', ('.bss', '.data'): 'the game gives it a value', ('.data', '.bss'): 'the game has it without a value', ('.rdata', '.data'): 'the game has it writable (not const)'}.get((want, got), '')
                    L.append(f'SECTION the {p.kind} block ({p.label()[:50]}) stands at {p.addr:#x}, which is {got}: {hint}'); dfind['blocks in another section'] += 1
                elif p.kind == '.bss' and p.addr >= COMMON0:
                    L.append(f'GLOBAL  the .bss block ({p.label()[:50]}) stands at {p.addr:#x}, among the globals the linker places one by one: the game has it as a global without a value, not static and not "= 0"'); dfind['static blocks among the globals'] += 1
                elif p.data is not None and not p.same and len(p.votes) <= 1: L.append(f'VALUES  the {p.group} block at {p.addr:#x} ({p.size} bytes) has other bytes than the game: ' + explain(p)); dfind['blocks with other values'] += 1
        for k in ('.rdata', '.data', '.bss'):
            seq = [p for p in un.pieces if p.group == k and p.role == 'held']
            for a, b in zip(seq, seq[1:]):
                e = a.addr + a.size; e += -e % b.align
                if b.addr < a.addr: L.append(f'ORDER   {k}: {b.label()[:40]} ({b.addr:#x}) stands before {a.label()[:40]} ({a.addr:#x}) in the game, after it in our object'); dfind['order'] += 1
                elif b.addr > e:
                    dfind['gaps'] += 1; dfind['gap bytes'] += b.addr - e
                    L.append(f'GAP     {k}: {b.addr - e} bytes of the game at {e:#x}-{b.addr:#x} between {a.label()[:36]} and {b.label()[:36]}' + (' (all zero)' if not any(exe.rd(e, b.addr - e)) else ''))
                elif b.addr < e: L.append(f'OVERLAP {k}: {b.label()[:40]} ({b.addr:#x}) begins inside {a.label()[:40]} ({a.addr:#x}, {a.size} bytes)'); dfind['overlap'] += 1
        if L: P(un.rel); [P('    ' + x) for x in L]
        else: dclean += 1
    P(f'{dclean} of {len(M.units)} files: no finding.  Findings: {dict(dfind)}')
    P()
    # ---------- the 12 bytes every C file's data starts with
    P('THE 12 BYTES AT THE START OF EACH FILE\'S DATA (0.49, 1.0, 1.4427: ftoi_ofs, float_one, float_log2e of sh4.h)')
    T = M.trios; lead = [un for un in M.order if un.lead]; c = collections.Counter(un.trio_how for un in lead); part = [(un, k) for un, k, how in M.trio_odd if how == 'part']
    P(f'The game\'s data has them {len(T)} times, from {T[0]:#x} to {T[-1]:#x}: once for each object file that included the header, in link order. So each of')
    P(f'these places is the start of one file\'s block of variables. {len(lead)} files of ours begin their data with them. How the place of each is known:')
    P(f'  {c["links"]:4}  links of ours point at the block, and it begins at one of the places')
    P(f'  {c["bytes"]:4}  the block has more than the 12 bytes, and all its bytes follow its neighbour\'s block')
    P(f'  {c["inside"]:4}  links of ours point at variables of the block; they lie behind one of the places, though not where our block has them')
    P(f'  {c["count"]:4}  by counting: between two files known in one of the three ways above the game has exactly as many places as we have files')
    P(f'  {c["neighbour"]:4}  only likely: just the 12 bytes, right behind the neighbour\'s block, in a run whose count does not fit (below)')
    P(f'  {c[None] - len(part) - sum(1 for un, k, how in M.trio_odd if how != "part"):4}  not known: the file stands in a run whose count does not fit')
    P(f'  {len(M.trio_odd):4}  left out of the counting:')
    owner = {un.trio: un for un in M.order if un.trio is not None}
    for un, k, how in M.trio_odd:
        if how == 'part': P(f'        {un.rel[4:]:56} no code, and its variables lie INSIDE the block at {T[k]:#x}' + (f' ({owner[k].rel[4:]})' if k in owner else '') + ': part of that file in the game; its own 12 bytes are too many')
        else: P(f'        {un.rel[4:]:56} its variables lie in the block at {T[k]:#x}' + (f' ({owner[k].rel[4:]})' if k in owner else '') + ', which breaks the order of the files: a variable in the wrong file, or the file in the wrong place')
    bad = [r for r in M.trio_runs if not r[5]]; more = sum(max(0, r[3] - r[2] - 1 - len(r[4])) for r in bad); fewer = sum(max(0, len(r[4]) - (r[3] - r[2] - 1)) for r in bad)
    P(f'{sum(1 for r in M.trio_runs if r[5])} runs between two known files fit ({sum(len(r[4]) for r in M.trio_runs if r[5])} files placed by counting). {len(bad)} runs DO NOT FIT: in them the game has {more} files more than we have,')
    P(f'and we have {fewer} more than the game. Each is a finding: a file of the game that we lack (unwritten, or its variables stand in a neighbour of ours),')
    P('or one of ours too many (two of ours were one file, or the file did not include the header). Sizes are the bytes to the next place.')
    # the prototype's source files, as a hint for the names of files we lack
    proto = []; pd = R / 'original/ps2-e3-prototype/dwarf2cpp/E3'
    key = lambda rel: tuple(x for part_ in [rel.lower().split('/')] for i, q in enumerate(part_) for x in [(i == len(part_) - 1 and 0 or 1, q)])
    if pd.is_dir():
        have = {un.rel[4:].lower() for un in M.units}
        proto = sorted((key(str(f.relative_to(pd))), str(f.relative_to(pd))) for f in pd.rglob('*.c*') if str(f.relative_to(pd)).lower() not in have and str(f.relative_to(pd)).split('/')[0] in ('sglib', 'sh4'))
    homes2 = sorted((un.home[0], un.home[1], un) for un in M.units if un.home)
    for a_, b_, pk, k, bt, fits in bad:
        m_ = k - pk - 1; d_ = m_ - len(bt)
        P(f'  between {a_.rel[4:] if a_ else "the start"} ({("#%d at %#x" % (pk, T[pk])) if pk >= 0 else "-"}) and {b_.rel[4:] if b_ else "the end"} ({("#%d at %#x" % (k, T[k])) if k < len(T) else "-"}): the game has {m_}, we have {len(bt)}: ' + (f'{d_} of the game that we lack' if d_ > 0 else f'{-d_} of ours too many'))
        if bt: P('      ours: ' + ', '.join(f'{un.rel.split("/")[-1]} ({un.lead.size} bytes' + (', likely at %#x' % T[un.trio] if un.trio is not None else '') + ')' for un in bt))
        if m_: P('      the game\'s: ' + ', '.join(f'{T[i]:#x} ({(T[i + 1] if i + 1 < len(T) else LIBDATA0) - T[i]} bytes)' for i in range(pk + 1, k)))
        if a_ and b_ and a_.home and b_.home:       # code nobody has between the files of this run: where a file we lack would stand
            gaps_ = []; chain = [a_] + [un for un in bt if un.home] + [b_]
            for x_, y_ in zip(chain, chain[1:]):
                i = bisect.bisect_left(homes2, (x_.home[1],)); e_ = x_.home[1]
                if y_.home[0] - e_ >= 16 and not any(h[0] < y_.home[0] and h[1] > e_ for h in homes2[i:i + 3] if h[2] is not y_): gaps_.append(f'{e_:#x}-{y_.home[0]:#x} ({y_.home[0] - e_} bytes, behind {x_.rel.split("/")[-1]})')
            if gaps_: P('      code of the game that no file of ours has, in this run: ' + ', '.join(gaps_))
        if d_ > 0 and proto and a_ and b_ and a_.rel.split('/')[1] in ('sglib', 'sh4') and b_.rel.split('/')[1] in ('sglib', 'sh4'):
            ka, kb = key(a_.rel[4:]), key(b_.rel[4:]); cand = [r for kk, r in proto if ka < kk < kb]
            if cand and ka < kb: P('      the PS2 prototype has these source files here, and we do not: ' + ', '.join(cand[:12]) + (' ...' if len(cand) > 12 else ''))
    P()
    # ---------- what the taken bytes of .data are
    P('WHAT THE BYTES OF .data ARE THAT NO OBJECT OF OURS GIVES')
    g0 = exe.off(D0); stretches = []; pos = None; cov = bytearray(D1 - D0); nlink = 0
    for p in held + stray:
        if p.data is not None and D0 <= p.addr < D1: cov[p.addr - D0:p.addr - D0 + p.size] = b'\1' * min(p.size, D1 - p.addr)
    for a_ in range(D0, D1 + 1):
        tk = a_ < D1 and not mark[g0 + a_ - D0]
        if tk and cov[a_ - D0]: nlink += 1; tk = False      # inside a block of ours: a link the counting rule gives to "taken", or a hand edit
        if tk and pos is None: pos = a_
        if pos is not None and not tk: stretches.append((pos, a_)); pos = None
    tset = set(T); cut = []; marks_ = sorted(T + [LIBDATA0] + [x for a_, b_, w_ in PICTURES for x in (a_, b_)])
    for a_, b_ in stretches:       # cut at every one of the 12-byte places: each begins another file's block
        i = bisect.bisect_right(marks_, a_); p0 = a_
        while i < len(marks_) and marks_[i] < b_: cut.append((p0, marks_[i])); p0 = marks_[i]; i += 1
        cut.append((p0, b_))
    PC1 = next(T[un.trio] for un in M.order if un.trio is not None and not un.rel.startswith('src/pc/'))      # the first block of sglib
    runof = {}
    for r in bad:
        for i in range(r[2] + 1, r[3]): runof[i] = r
    def sniff(a_, b_):
        d_ = exe.rd(a_, b_ - a_)
        if b'D3DX8 Shader Assembler' in d_: return f'compiled Direct3D shaders ({d_.count(b"D3DX8 Shader Assembler")} of them carry the text "D3DX8 Shader Assembler") and their vertex declarations'
        if d_[4:8] == b'XPR0' or d_[:4] == b'XPR0': return 'a picture in the Xbox form XPR0 with its header'
        if not any(d_): return 'zero bytes'
        w = struct.unpack_from(f'<{len(d_) // 4}I', d_) if len(d_) >= 4 else (); n_ = max(1, len(w))
        if sum(1 for x in w if T0 <= x < BSS1) > n_ // 3: return 'a table of addresses'
        if sum(1 for x in w if x and 0x38000000 <= (x & 0x7fffffff) <= 0x4c000000) > n_ // 3: return 'a table of floats'
        return 'tables'
    rows = []; cls = collections.Counter()
    for a_, b_ in cut:
        n_ = b_ - a_; d_ = exe.rd(a_, n_); k = bisect.bisect_right(T, a_) - 1; un = owner.get(k)
        pic = next((w_ for pa, pb, w_ in PICTURES if pa <= a_ < pb), None)
        if pic: c_ = 'pictures'; w_ = pic + (f'; in the block that begins with the 12 bytes of {un.rel[4:]}' if un else '')
        elif a_ < T[0]: c_ = 'library'; w_ = 'the C runtime\'s lists of start-up and exit functions, and zero bytes up to the first file'
        elif a_ >= LIBDATA0: c_ = 'library'; w_ = 'variables of the libraries (C runtime, D3DX, DirectShow classes)'
        elif n_ < 16 and not any(d_) and (b_ in tset or (b_ < D1 and cov[b_ - D0])): c_ = 'padding'; w_ = 'zero bytes before the next block'
        elif a_ < PC1: c_ = 'PC part'; w_ = ('the 12 bytes of a file we do not have' if n_ == 12 and a_ in tset else sniff(a_, b_) + (f'; in the block that begins with the 12 bytes of {un.rel[4:]}' if un else '; in the block that begins at %#x, of a file we do not have' % T[k]))
        elif un is not None and un.trio_how != 'neighbour': c_ = 'to write'; w_ = f'in {un.rel[4:]}' + ('' if a_ > T[k] else ', from the start of its block')
        elif un is not None: c_ = 'to write'; w_ = f'in {un.rel[4:]}, or in a file we lack: the count of this run does not fit'
        elif k in runof:
            r = runof[k]; c_ = 'to write'; w_ = f'the block of a file between {r[0].rel[4:] if r[0] else "the start"} and {r[1].rel[4:] if r[1] else "the end"}' + (': one we lack, or ' + ', '.join(u.rel.split("/")[-1] for u in r[4] if u.trio is None) if any(u.trio is None for u in r[4]) else ': one we lack')
        else: c_ = 'to write'; w_ = 'behind the last file\'s 12 bytes: the last file\'s variables, or the first library\'s'
        rows.append((a_, n_, c_, w_)); cls[c_] += n_
    lost = [(un, p) for un in M.order + [v for v in M.units if v.index is None] for p in un.pieces if p.group == '.data' and not p.comdat and p.addr is None]
    nl = sum(p.size for un, p in lost)
    P(f'.data has {D1 - D0:,} bytes in the file. {sum(cov):,} lie in blocks of our objects at their place ({nlink:,} of these count as taken all the same: links whose target\'s')
    P(f'address is known from that one place only, and the changes by hand); {sum(n_ for a_, n_, c_, w_ in rows):,} do not:')
    P(f'  {cls["library"]:9,}  the libraries\': the start-up lists before {T[0]:#x}, and everything from {LIBDATA0:#x} (the first variable library code uses)')
    P(f'  {cls["pictures"]:9,}  pictures: game data, by the project\'s standard never source and never in git. The build takes them from your copy of the game;')
    P(f'             they stay "taken" for good (model.PICTURES):')
    for a_, n_, c_, w_ in rows:
        if c_ == 'pictures': P(f'               {a_:#x} {n_:8,} bytes  {w_}')
    P(f'  {cls["PC part"]:9,}  the PC part\'s other data ({T[0]:#x} to {PC1:#x}, the files before sglib): tables and compiled shaders, which are source. Listed below')
    P(f'  {cls["to write"]:9,}  data of the game\'s files that no object of ours gives at its place: the list below')
    P(f'  {cls["padding"]:9,}  zero bytes before the next block (fewer than 16): the linker\'s padding, likely')
    P(f'Of the "to write" bytes, up to {nl:,} are already written: {len(lost)} blocks of ours have no known place (nothing matching points at them, and')
    P('their run\'s count does not fit); each lies somewhere in the stretches of its run:')
    for un, p in lost: P(f'      {un.rel[4:]:58} {p.size:7} bytes  {p.label()[:50]}')
    P('The PC part (to write, like the list after it):')
    for a_, n_, c_, w_ in rows:
        if c_ == 'PC part': P(f'  {a_:#x} {n_:8,} bytes  {w_}')
    P('To write (address, size, the file it lies in):')
    for a_, n_, c_, w_ in rows:
        if c_ == 'to write': P(f'  {a_:#x} {n_:8,} bytes  {w_}')
    P()
    # ---------- shared constants against the first file that has them
    P('SHARED CONSTANTS AND TEXTS: IS EACH WITH THE FIRST FILE THAT HAS IT?')
    first = {}; where = {}
    for un in M.order:
        for p in un.pieces:
            if p.group == '.rdata' and p.comdat and p.addr: first.setdefault(p.name, un); where[p.name] = p.addr
    spans = sorted((un.span['.rdata'][0], un.span['.rdata'][1], un) for un in M.units if '.rdata' in un.span); st = [x[0] for x in spans]
    def span_at(a):
        i = bisect.bisect_right(st, a) - 1
        return spans[i][2] if i >= 0 and a < spans[i][1] else None
    early = []; late = []; lib = []; withfirst = 0
    for n, un in first.items():
        a = where[n]; h = span_at(a)
        if h is un: withfirst += 1; continue
        if h is None:
            i = bisect.bisect_right(st, a) - 1; before = spans[i][2] if i >= 0 else None
            if before is not None and before.index is not None and before.index < un.index and a < 0x5c7000: early.append((a, n, un, before, False))
            elif a >= 0x5c7000: lib.append((a, n, un))
            continue
        if h.index is not None and un.index is not None and h.index < un.index: early.append((a, n, un, h, True))
        elif h.index is not None and un.index is not None: late.append((a, n, un, h))
    P(f'{len(first)} constants and texts of ours have a place in the game. {withfirst} stand in the stretch of the first of our files that has them (as the linker does it);')
    P(f'{len(first) - withfirst - len(early) - len(late) - len(lib)} stand between the stretches of two files, where nothing can be said yet.')
    P(f'{len(early)} stand EARLIER than the first of our files that has them: the game\'s file there used the')
    P('value and ours does not (yet): a function still missing or written another way. They are hints for those files:')
    for a, n, un, h, inside in sorted(early)[:400]: P(f'  {a:#x} {n[:44]:44} {"inside" if inside else "behind"} {h.rel[4:]:46} first of ours: {un.rel[4:]}')
    P(f'{len(late)} stand LATER than the first of our files that has them: our earlier file has a value the game\'s file did not have. A real link would')
    P('put the constant with the earlier file and push everything behind it:')
    for a, n, un, h in sorted(late)[:400]: P(f'  {a:#x} {n[:44]:44} with {h.rel[4:]:46} but already in: {un.rel[4:]}')
    P(f'{len(lib)} stand in the libraries\' part of .rdata (from 0x5c7000): the linker merged them with an identical constant there (see docs/final-link.md, folding):')
    for a, n, un in sorted(lib): P(f'  {a:#x} {n[:44]:44} first of ours: {un.rel[4:]}')
    P()
    # ---------- uninitialised globals
    P('UNINITIALISED GLOBALS (the linker places them one by one, the last file\'s first)')
    seen = {}; L = []
    for un in M.order:
        for y in un.obj.symbols:
            if y and y.cls == 2 and y.sec == 0 and y.value and y.name not in seen: seen[y.name] = un; L.append((y.name, un))
    pred = L[::-1]; okadj = 0; bad = []; prev = None; outside = []; inblock = []
    hi_bss = COMMON0
    for n, un in pred:
        a = M.ext.get(n)
        if a is None: continue
        if not (bss0 <= a < bss1): outside.append((n, a, un)); continue
        if a < hi_bss: inblock.append((n, a, un)); continue
        if prev:
            pn, pa, pu = prev; e = pa + M.common[pn]; al = pow2ceil(M.common[n]); e += -e % al
            if a == e: okadj += 1
            elif a < pa: bad.append(f'  {n} ({a:#x}, {un.rel[4:]}) should come after {pn} ({pa:#x}, {pu.rel[4:]}) but stands before it')
        prev = (n, a, un)
    P(f'{len(L)} names in our objects; {sum(1 for n, u in L if n in M.ext)} have an address. Going through them in the linker\'s order (last file first, each file\'s names in')
    P(f'reverse order of its object): {okadj} stand exactly behind their predecessor, {len(bad)} stand before it:')
    [P(x) for x in bad[:80]]
    P(f'{len(inblock)} stand below {hi_bss:#x}, among the files\' own blocks: in the game they are part of their file\'s block (static, or written with "= 0"),')
    P('not globals without a value. As written now the linker would move them to the end of the program:')
    for n, a, un in inblock[:200]: P(f'  {n} at {a:#x}, {un.rel[4:]}')
    P(f'{len(outside)} are not in the uninitialised part at all: the game defines them another way (with a value, or in a C++ file, or static):')
    for n, a, un in outside[:120]: P(f'  {n} at {a:#x} ({sec_of(a)}), {un.rel[4:]}')
    P()
    P('SIDE GROUPS (C++ exception code and tables, start-up lists): each stands in its own run, all files\' pieces together in link order')
    grp = collections.defaultdict(list)
    for un in M.order:
        for p in un.pieces:
            if not p.plain: grp[p.group].append(p)
    for g, Q in sorted(grp.items()):
        pl = [p for p in Q if p.addr]; inv = sum(1 for a, b in zip(pl, pl[1:]) if b.addr < a.addr and b.unit is not a.unit) ; adj = sum(1 for a, b in zip(pl, pl[1:]) if b.addr == a.addr + a.size + (-(a.addr + a.size) % b.align))
        P(f'  {g:10} {len(Q):3} pieces in our objects, {len(pl)} with an address' + (f', {min(p.addr for p in pl):#x}-{max(p.addr + p.size for p in pl):#x}; {adj} stand right behind their predecessor, {inv} files out of link order' if pl else ''))
    P()
    # ---------- gaps in the data sections
    P('DATA NOBODY ACCOUNTS FOR')
    refs = collections.defaultdict(lambda: [0, 0])
    try:
        for l in open(R / 'work/pc/refs.tsv'):
            q = l.rstrip('\n').split('\t'); f0 = int(q[0], 16)
            for x in q[1:]:
                if x[:2] == 'd:':
                    try: refs[int(x[2:], 16)][f0 >= LIBCODE0] += 1
                    except ValueError: pass
    except OSError: pass
    ra = sorted(refs)
    def who(a, b):
        i = bisect.bisect_left(ra, a); j = bisect.bisect_left(ra, b); g = sum(refs[x][0] for x in ra[i:j]); l = sum(refs[x][1] for x in ra[i:j]); return g, l
    for nm, lo, hi in (('.rdata', 0x5b7000, 0x5b7000 + 0x1d302), ('.data', 0x5d5000, bss0), ('.bss', bss0, bss1)):
        iv = sorted([(p.addr, p.addr + p.size) for p in held + stray if p.kind != '.text' and lo <= p.addr < hi] + [(a, a + sz) for a, sz, n in com if lo <= a < hi])
        gaps = []; pos = lo
        for a, b in iv:
            if a > pos: gaps.append((pos, a))
            pos = max(pos, b)
        if pos < hi: gaps.append((pos, hi))
        big = [g for g in gaps if g[1] - g[0] >= 16]; tb = sum(b - a for a, b in gaps); cls = collections.Counter(); rows = []
        for a, b in gaps:
            g, l = who(a, b); z = nm == '.bss' or not any(exe.rd(a, b - a))
            c = 'library' if l and not g else 'game' if g and not l else 'both' if g else 'padding' if b - a < 16 and z else 'nobody'
            cls[c] += b - a; rows.append((a, b, c, g, l, z))
        P(f'{nm} {lo:#x}-{hi:#x}: {hi - lo - tb:,} bytes are pieces of ours, {tb:,} are not ({len(gaps)} gaps). Not ours, by who uses them (Ghidra\'s references): ' + ', '.join(f'{k} {v:,}' for k, v in cls.most_common()))
        rows.sort(key=lambda r: r[0] - r[1])
        for a, b, c, g, l, z in sorted(rows[:60]): P(f'  {a:#x}-{b:#x} {b - a:9,} bytes  used by: {c:8} (game code {g}, library code {l} references){"  all zero" if z and nm != ".bss" else ""}')
        if len(rows) > 60: P(f'  ... and {len(rows) - 60} smaller gaps')
    (W / 'report.txt').write_text('\n'.join(rep) + '\n')
    print('\n'.join(rep[:16])); print(f'... full report: work/link/report.txt ({len(rep)} lines)')

if __name__ == '__main__': main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
