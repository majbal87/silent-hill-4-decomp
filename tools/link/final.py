"""The one command: make the program file from what we have and compare it with the game's, byte by byte.
  python3 -I tools/link/final.py            take a new copy of the sources and compile what changed (build.py), then the steps below
  python3 -I tools/link/final.py --keep     use the copy that is there; if the sources are others by now, it says so and does not say EQUAL
  python3 -I tools/link/final.py --no-libs  as if the original libraries were not here (see below)
  python3 -I tools/link/final.py --accept   also write tools/link/ready.txt again, the list of the files that are ready. Nothing else ever writes it
Steps:
  1. LINK.EXE 7.0 links every file that is ready, with /DEBUG, in the game's order; the rest of the program is given as blobs of the
     original's bytes (reallink.py --whole; its first comment says what is changed in our objects, and what "ready" means).
     Where the original libraries are here (docs/libraries.md; tools/link/libs.py says it), their members are linked like our files, and
     the import tables are made from Microsoft's import libraries. Without them all of that is blobs too.
  2. The linker's file is rebuilt into the form the game's file has (whole.rebuild): the header as the unpacking tool left it, sections on
     512-byte lines, the facts of Konami's debug record that no link of ours can give.
  3. The changes by hand are put in (tools/hand-edits.tsv, and their new code that lies behind the code section's end).
  4. The result, work/link/final.exe, is compared with work/sh4.exe byte by byte, and every byte is counted:
       built     it came out of the linker from one of our objects, at the game's address (links: only where the linker itself found the target)
       Microsoft it came out of the linker in the same way from Microsoft's libraries, or from Microsoft's source compiled here
       linker    the linker, or the rebuilding by rule, made it without the original: header fields, the debug directory, filler
       taken     everything else: the original's bytes (blobs), addresses the tool gave, fields put in from the original, changes by hand.
                 Pictures are game data and stay taken for good (the project's standard); they are counted under their own heading.
  5. The names: does every name that the sources use exist, and only once (defined.py)? The bytes do not show it, for the address of a call is the linker's.
  6. The merged functions. Konami's linker kept one of several functions with the same bytes. The copies it left out are left out here too, so a fault
     in one of them is not in the file that is compared. Each is held against the game on its own, at the place of the copy that was kept: its bytes, and
     where its calls and addresses lead. (An inline function of a header stands in many objects; one right copy of it is enough.)
  7. The shared numbers and texts. Where several files use the same number or text, the file has one copy of it, so a wrong one in another file is not in
     the file that is compared. Each is held against the game's bytes at the place where the code that uses it finds it in the game.
Equal alone says little: a file of ours that does not fit is replaced by the original's bytes. So a file of src/ that is not linked is a fault,
whatever the comparison says, and so is a stretch of the game's own part that comes from no file. What counts is `built`.
Exit status: 0 only when the file is made, equals the game's in every byte, every file of src/ is linked, none is LOST (gone since tools/link/ready.txt
was written), that list is whole, all names are defined once, no merged function and no shared number or text is wrong, and (--keep) the copy is the sources of today. 1: made, but one of these is
not so (the last lines say which). 2: not made (a file does not compile, a tool failed, the compiler, wibo or the game's program is missing, or the command was not understood; nothing printed
before is a result)."""
import sys, os
if os.name == 'nt' and __name__ == '__main__' and not hasattr(sys, 'sh4_windows'): import subprocess, pathlib; sys.exit(subprocess.run([sys.executable, '-I', pathlib.Path(__file__).resolve().parents[2] / 'tools/windows.py', *sys.argv]).returncode)   # on Windows: through tools/windows.py
import sys, os, subprocess, pathlib, collections, shutil
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from model import *
import reallink, whole, defined, libs as LB

def merged(M):
    """the functions of ours that the game's linker made one with an identical function, so that they are not in the file we make -> (how many, [(piece, what is wrong)])"""
    def wrong(p):
        g = M.exe.rdz(p.addr, p.size); mask = {i for off, k, t in p.relocs for i in range(off, off + 4)}
        n = sum(1 for i, x in enumerate(p.data) if i not in mask and (i >= len(g) or x != g[i]))
        if n: return f'{n} of its {p.size} bytes are not the game\'s'
        for off, t, y, tg, to, add in M.links(p):
            w = M.addr_of(p.unit, y); D = [q for un, q, z in M.defs.get(y.name, ()) if q.comdat == 2 and q.kind == '.rdata'] if tg[0] == 'def' else []
            if w is not None and w != to: return f'at +{off:#x} it uses {plain(y.name)} ({w:#x}), the game uses {to:#x}'
            if D and not M.is_same(D[0], to): return f'at +{off:#x} it uses {D[0].nice()}, the game has something else at {to:#x}'      # a constant that nothing else of ours has: its address was read from this very link
        return ''
    each = []; shared = collections.defaultdict(list)
    for un in M.units:
        if un.lib: continue
        used = {k for p in un.pieces for off, k, t in p.relocs}
        for p in un.pieces:
            if p.kind != '.text' or p.addr is None or p.data is None: continue
            if p.comdat != 2: each += [p] if p.role != 'held' else []
            elif p.sec.comdat_sym.cls == 2: shared[p.name].append(p)
            elif p.role != 'held' and p.sec.comdat_sym.idx in used: each.append(p)      # an inline function that is static is its own file's; one that nothing calls is not in the program
    L = [(p, w) for p in each for w in [wrong(p)] if w]; n = len(each)
    for name, P in shared.items():
        if any(p.role == 'held' for p in P): continue      # the kept copy is in the file that is compared
        n += 1; W = [wrong(p) for p in P]
        if all(W): L.append((P[0], W[0]))
    return n, L

def constants(M):
    """numbers and texts of ours that are not in the file we make, because another file's copy stands there: held against the game's bytes -> (how many, [pieces that are wrong])"""
    P = [p for un in M.units if not un.lib for p in un.pieces if p.kind == '.rdata' and p.comdat and p.role != 'held' and p.addr is not None and p.data is not None]
    return len(P), [p for p in P if not M.is_same(p, p.addr)]

def fail(msg): print('FAILED, NO RESULT:', msg, flush=True); sys.exit(2)

def main():
    if set(sys.argv[1:]) - {'--keep', '--no-libs', '--accept'}: print('not understood. The first lines of tools/link/final.py say how it is used', file=sys.stderr); return 2
    lock(); keep = '--keep' in sys.argv
    (WORK / 'final.exe').unlink(missing_ok=True)   # an old result must not pass for a new one
    last, wrong = build_sources(keep)
    if wrong: fail(wrong)
    print(last[:160]); old = older() if keep else []
    M = Model(None if '--no-libs' in sys.argv else LB.find()); exe = M.exe; g = exe.now
    D = WORK / 'real/whole'; shutil.rmtree(D, ignore_errors=True); D.mkdir(parents=True)
    live, left = reallink.choose(M, M.order)
    left += [(u, ['has no place in the order of the files: no code with a // PC line, and nothing that matches points at its variables']) for u in M.units if u.index is None and not u.lib]
    print(f'frozen copy of the sources: {(F / "WHEN").read_text().strip()}; {len(M.units) - len(M.libunits)} objects, {sum(not u.lib for u in live)} files ready and linked, {sum(not u.lib for u, w in left)} given as blobs; ' +
          (f'{sum(bool(u.lib) for u in live)} members of the original libraries linked, {sum(bool(u.lib) for u, w in left)} given as blobs' if M.L else 'the original libraries are not used: ' + ('--no-libs' if '--no-libs' in sys.argv else 'python3 -I tools/link/libs.py says what is missing')))
    for u, w in left: print(f'   not ready, a blob in its place: {u.rel}: {w[0][:170]}')
    # a file that does not fit is replaced by the original's bytes, so the program would come out equal all the same: every file must be linked.
    # A file that is no longer in src/ at all shows in tools/link/ready.txt, the list of those that were ready (own.py reads it too). Only --accept
    # writes it, after looking at what was lost: a list that follows by itself guards nothing
    stand_in = sorted(u.rel for u, w in left if not u.lib)
    lst = R / 'tools/link/ready.txt'; now = sorted(u.rel for u in live if not u.lib); was = lst.read_text().split() if lst.exists() else []
    lost = [f for f in was if f not in now]
    if '--accept' in sys.argv: lst.write_text('\n'.join(now) + '\n'); print(f'ready.txt: {len(was)} files before, {len(now)} now'); lost = []
    short = [] if '--accept' in sys.argv else sorted(set(now) - set(was))
    if short: print(f'   LIST tools/link/ready.txt ' + (f'does not name {len(short)} files that are ready ({", ".join(short[:3])}{" ..." if len(short) > 3 else ""})' if lst.exists() else 'is not there') + ': a file that is gone from src/ could not be seen. If the files are new, --accept writes the list again; if not, git checkout tools/link/ready.txt')
    why = {u.rel: r for u, r in left}
    for f in lost: print(f'   LOST {f}: it was ready before, now the original\'s bytes stand in for it: {str(why.get(f, "gone"))[:200]}')
    named, say = defined.look([(u.rel, u.obj) for u in M.units if not u.lib], LB.take(LB.objects(M), M.L)[1] if M.L else None, M.ext.get)
    try:
        res = reallink.link(M, live, D, whole=True, say=lambda *a: None)
        out, how, notes = whole.rebuild(M, D)
    except (reallink.LinkFailed, whole.Failed) as e:
        if not named: print(*say, sep='\n')
        fail(str(e))
    out = bytearray(out); how = bytearray(how)
    bad = [(p, got) for p, got in res.pieces if got != p.addr]
    for p, got in sorted(bad, key=lambda x: x[0].addr)[:20]: print(f'   ELSEWHERE {p.unit.rel}: {p.group} {p.nice()[:40]} wanted {p.addr:#x}, landed ' + (f'{got:#x}' if got else 'nowhere'))
    # which bytes are ours
    mk = reallink.marks(M, res); cls = bytearray(b't' * len(g))                 # 'b' built equal, 'm' Microsoft's, 'd' different, 'l' linker, 't' taken
    for o, v in mk.items(): cls[o] = ord({1: 'b', 3: 'm'}.get(v, 'd'))
    for a, b in res.filler:
        if exe.off(a) is not None: cls[exe.off(a):exe.off(a) + b - a] = b'l' * (b - a)
    if len(live) == len(M.order) and M.L:                                        # the end of .data: zeros
        for o in range(exe.off(max(p.addr + p.size for p, got in res.pieces if p.kind == '.data')), exe.off(D1 - 1) + 1): cls[o] = ord('l')
    if M.L:                                                                      # the import tables, made by the linker from the import libraries
        for a, b in ((whole.IAT[0], whole.IAT[1] - 24), (whole.IMPDIR[0], whole.HINTS[1])):
            for o in range(exe.off(a), exe.off(b - 1) + 1): cls[o] = ord('m') if out[o] == exe.b[o] else ord('d')
        for o in range(exe.off(whole.IAT[1] - 24), exe.off(whole.IAT[1])): cls[o] = ord('l')      # filler up to the constants' line
    for o in range(0x200):                                                       # the header
        if how[o] != ord('t'): cls[o] = ord('l')
    secs = exe.sec; pos = 0
    for nm, va, rs, ro, fl, vs in secs:                                          # filler: zero bytes by rule
        for o in range(pos, ro):
            if o >= 0x200: cls[o] = ord('l')
        pos = ro + rs
    for o in range(pos, len(g)): cls[o] = ord('l')
    dd = exe.off(whole.DEBUG_DIR[0]); rec = exe.off(whole.RSDS[0])               # what the linker wrote for /DEBUG and nothing replaced
    for o in list(range(dd, dd + 28)) + list(range(rec, rec + 4)) + list(range(rec + 20, rec + 24)):
        if how[o] != ord('t'): cls[o] = ord('l')
    # 3. the changes by hand, last
    ne = 0; spare = sum(not k.strip(b'\xcc\0') for a, k, *_ in exe.edits)      # spare: lines whose old bytes are only filler
    for a, k, w, sure, what in exe.edits:
        o = exe.off(a); out[o:o + len(w)] = w; cls[o:o + len(w)] = b't' * len(w); ne += len(w)
    # the new code of the change at 0x52e20a begins on the last 4 bytes of the code section and runs on behind its end, into the filler
    extra = [o for o in range(0x200, len(g)) if cls[o] == ord('l') and g[o] and not out[o] and not any(ro <= o < ro + rs for nm, va, rs, ro, fl, vs in secs)]
    for o in extra: out[o] = g[o]; cls[o] = ord('t')
    (WORK / 'final.exe').write_bytes(out)
    # 4. compare and count
    regs = [('header', 0, 0x200), ('code: the game', exe.off(T0), exe.off(LIBCODE0)), ('code: libraries and side groups', exe.off(LIBCODE0), exe.off(T0) + (T1 - T0)), ('filler between sections', exe.off(T0) + (T1 - T0), exe.sec[1][3])]
    label = {'.rdata': 'constants, import tables (.rdata)', '.data': 'variables with values (.data)', '.data1': 'library constants (.data1)', '.rsrc': 'resources (.rsrc)'}
    for nm, va, rs, ro, fl, vs in secs[1:]: regs.append((label[nm], ro, ro + rs))
    regs.sort(key=lambda r: r[1]); full = []; pos = 0
    for nm, a, b in regs:
        if a > pos: full.append(('filler between sections', pos, a))
        full.append((nm, a, b)); pos = b
    if pos < len(g): full.append(('filler at the end', pos, len(g)))
    print(f'{"":36}{"bytes":>10}{"built":>11}{"Microsoft":>11}{"linker":>9}{"taken":>11}{"different":>11}{"equal to the game":>19}')
    tot = collections.Counter(); eqt = 0
    for nm, a, b in full:
        c = collections.Counter(cls[a:b]); eq = sum(1 for x, y in zip(out[a:b], g[a:b]) if x == y); eqt += eq; tot.update(c)
        print(f'{nm:36}{b - a:>10,}{c[ord("b")]:>11,}{c[ord("m")]:>11,}{c[ord("l")]:>9,}{c[ord("t")]:>11,}{c[ord("d")]:>11,}{eq:>19,}')
    n = len(g)
    print(f'{"whole file":36}{n:>10,}{tot[ord("b")]:>11,}{tot[ord("m")]:>11,}{tot[ord("l")]:>9,}{tot[ord("t")]:>11,}{tot[ord("d")]:>11,}{eqt:>19,}')
    print(f'built: {tot[ord("b")] / n:.1%} of the file' + (f', Microsoft\'s: {tot[ord("m")] / n:.1%}' if M.L else '') + f'. What is taken from the original ({tot[ord("t")]:,} bytes):')
    for what, k in notes: print(f'   {k:6} bytes  {what}')
    print(f'   {ne:6} bytes  the changes by hand ({len(exe.edits) - spare} places, and new code in {spare} stretches of spare bytes; tools/hand-edits.tsv), put in after the link')
    np = sum(1 for a, b, w in PICTURES for o in range(exe.off(a), exe.off(a) + b - a) if cls[o] == ord('t'))
    print(f'   {np:6} bytes  pictures: game data, never source (model.PICTURES); they stay taken for good')
    print(f'   {whole.RSRC[1] - whole.RSRC[0]:6} bytes  resources: the texts of the fatal errors in six languages (ML_ERRMSG), the mouse pointer, the icon, the version, the manifest')
    pic = {o for a, b, w in PICTURES for o in range(exe.off(a), exe.off(a) + b - a)}
    lk = {exe.off(p.addr) + off + i for p, got in res.pieces if got == p.addr and p.data is not None for off, k, t_ in p.relocs if (id(p), off) in res.given for i in range(4)}
    k = sum(1 for o in lk if cls[o] == ord('t')); print(f'   {k:6} bytes  links in our files and the libraries whose address this tool gave, because the target is not linked by itself')
    rest = []
    for g_, a, b in sorted(res.blobs, key=lambda x: x[1]):
        k = sum(1 for o in range(exe.off(a) or 0, (exe.off(a) or 0) + b - a) if cls[o] == ord('t') and o not in pic) if exe.off(a) is not None else 0
        if k: rest.append((a, b, g_, k))
    print(f'   {sum(x[3] for x in rest):6} bytes  other blobs, {len(rest)} of them' + (':' if rest else ''))
    for a, b, g_, k in sorted(rest, key=lambda x: -x[3])[:40]: print(f'            {a:#x}-{b:#x} {g_:8} {k:7} bytes' + ('  between the two pictures: twice the text L"GAME DATA", the title of a saved game' if any(a <= x < b for x, y, w in PICTURES) else ''))
    if extra: print(f'   {len(extra):6} bytes  new code of a change by hand that lies behind the end of the code section (file {extra[0]:#x}-{extra[-1] + 1:#x})')
    k = sum(p.size for p, got in res.pieces if got == p.addr and (p.unit.rel, p.name) in M.removed); at = {p.addr for p, got in res.pieces}; m = sum(1 for (i, off), a in res.told.items() if a in at)
    print(f'Among the built and Microsoft\'s: {k} bytes that functions left which the linker removed and nobody has (tools/link/removed.tsv), and {m:,} links to functions the game merged,\n   where this tool had to say which of the identical copies the game kept (the place is the linker\'s)')
    # what may stand as a blob in the game's own part: the pictures, and the 44 bytes between them. Anything else is code or data without a source
    bare = [(a, b) for a, b, g_, k in rest if (a < LIBCODE0 or CRT1 <= a < LIBDATA0) and not any(a < y and x < b for x, y, w in PICTURES)]
    print(*say, sep='\n')
    nm_, wrong = merged(M)
    for p, w in wrong: print(f'   MERGED   {p.nice()[:60]} in {p.unit.rel} is wrong: {w}. For it and others the game has one function, at {p.addr:#x}')
    print(f'merged functions, held against the copy that the game kept: {nm_}, {len(wrong)} wrong')
    nc_, wrongc = constants(M)
    for p in wrongc: print(f'   SHARED   {p.nice()[:60]} in {p.unit.rel} is wrong: the game has something else at {p.addr:#x}')
    print(f'numbers and texts of which another file\'s copy is in the file: {nc_}, {len(wrongc)} wrong')
    diff = [o for o in range(n) if out[o] != g[o]]
    if bad: print(f'{len(bad)} pieces of ours did not land at the game\'s address (first ones above)')
    if not diff and not bad:
        faults = bool(stand_in or lost or short or bare or wrong or wrongc or old or not named)
        print(('NOT PROVEN: see BUT below. ' if faults else 'EQUAL: ') + f'{WORK.relative_to(R)}/final.exe is the game\'s file in all {n:,} bytes; {tot[ord("b")] / n:.1%} of them come from our sources, {tot[ord("t")] / n:.1%} were taken from the original')
        if old: print(f'BUT THE SOURCES ARE OTHERS THAN THIS COPY OF THEM (--keep): {", ".join(old[:5])}{f" and {len(old) - 5} more" if len(old) > 5 else ""}. Without --keep the sources of today are looked at')
        if stand_in: print(f'BUT NOT EVERY FILE OF src/ IS LINKED. The original\'s bytes stand in for {", ".join(stand_in[:5])}{f" and {len(stand_in) - 5} more" if len(stand_in) > 5 else ""} and hide what is wrong there; the reasons are above')
        if set(lost) - set(stand_in): print(f'BUT FILES WERE LOST: {", ".join(sorted(set(lost) - set(stand_in))[:5])}{" ..." if len(set(lost) - set(stand_in)) > 5 else ""}. tools/link/ready.txt names them, and src/ has them no longer')
        if short: print('BUT THE LIST tools/link/ready.txt IS NOT WHOLE: the line LIST above says what it lacks')
        if bare and not stand_in and not lost: print('BUT A PART OF THE GAME COMES FROM NO FILE OF src/: ' + ', '.join(f'{a:#x}-{b:#x}' for a, b in bare[:5]))
        if not named: print('BUT NOT EVERY NAME IS DEFINED ONCE: the lines NAMES above say which, and where they are used. The bytes hide it')
        if wrong: print(f'BUT {len(wrong)} MERGED FUNCTION{"S ARE" if len(wrong) > 1 else " IS"} WRONG: ' + ', '.join(f'{p.nice()[:60]} in {p.unit.rel}' for p, w in wrong[:5]) + (' ...' if len(wrong) > 5 else '') + '. The file does not show it, for it holds another copy, one with the game\'s bytes; the lines MERGED above say what differs')
        if wrongc: print(f'BUT {len(wrongc)} SHARED NUMBER{"S OR TEXTS ARE" if len(wrongc) > 1 else " OR TEXT IS"} WRONG: the lines SHARED above say which')
        return int(faults)
    print(f'DIFFERENT: {WORK.relative_to(R)}/final.exe differs from the game\'s file in {len(diff):,} bytes:')
    # say where: by piece of ours, else by region
    spans = sorted((exe.off(p.addr), exe.off(p.addr) + p.size, p) for p, got in res.pieces if p.data is not None and exe.off(p.addr) is not None); st = [s[0] for s in spans]
    where = collections.Counter()
    for o in diff:
        i = bisect.bisect_right(st, o) - 1
        if i >= 0 and o < spans[i][1]: p = spans[i][2]; where[f'{p.unit.rel}: {p.group} {p.nice()[:40]} at {p.addr:#x}' + ('' if p.same else ' (does not match yet)')] += 1
        else: where[next((nm for nm, a, b in full if a <= o < b), '?') + (', made by the linker or by rule' if cls[o] == ord('l') else '')] += 1
    for w, k in where.most_common(60): print(f'   {k:6} bytes  {w}')
    return 1

if __name__ == '__main__':
    try: sys.exit(main())
    except SystemExit: raise
    except BaseException as e:
        import traceback; traceback.print_exc(); print('FAILED, NO RESULT:', type(e).__name__, e); sys.exit(2)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
