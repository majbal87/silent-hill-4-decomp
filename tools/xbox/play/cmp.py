"""Compares two runs of the game in the emulator (tools/xbox/play/run.sh): are their pictures, their sound and their saved games the same?
Usage, in build/play:  python3 ../../tools/xbox/play/cmp.py <run> <other run> [-v]
  pictures     <run>/guest_*.png: every picture of one run against the one of the same name of the other. A picture that only one of them has is a fault: the runs did not cover the
               same ground (stop both by the game's own time, GUEST=<seconds> in front of run.sh, and not by the clock)
  sound        <run>.wav, if one of the two is there: every sample, and the length
  saved games  <run>-hdd, if one of the two is there: every file of the console's disk. Left out are bytes 4 to 7 of Partition*.fatx, behind the letters FATX: they change with the time of
               the run, for one and the same program too, and no saved game is in them
run.sh writes all three. -v names the pictures that are the same, too.
Pictures alone miss mistakes: a wrong damage showed only in the sound and in the game's numbers, a wrong saved game only in its file.
Exit status: 0 everything that was compared is the same and nothing is missing. 1 not so. 2 no picture to compare, or wrong use."""
import sys, os, struct, array, pathlib
DOC = __doc__      # sheet.py, read in the next line, brings its own
src = (pathlib.Path(__file__).resolve().parent / 'sheet.py').read_text().split('out,cols,step=')[0]; exec(src)      # rd: reads a picture
A = [a for a in sys.argv[1:] if a != '-v']; VERBOSE = '-v' in sys.argv
if len(A) != 2: print(DOC, file=sys.stderr); sys.exit(2)
a, b = (pathlib.Path(x.rstrip('/')) for x in A); faults = 0; beside = lambda p, end: p.with_name(p.name + end)
def names(p, pat='guest_*.png'): return {f.relative_to(p).as_posix() for f in p.rglob(pat) if f.is_file()} if p.is_dir() else set()
pa, pb = names(a), names(b); same = differ = 0
if not pa & pb: print(f'no picture that both {a} and {b} have: nothing to compare'); sys.exit(2)
for f in sorted(pa | pb):
    if f not in pa or f not in pb: print(f'{f} MISSING in {a if f not in pa else b}'); faults += 1; continue
    if (a / f).read_bytes() == (b / f).read_bytes(): same += 1; VERBOSE and print(f, 'the same file'); continue
    w, h, x = rd(a / f); w2, h2, y = rd(b / f)
    if (w, h) != (w2, h2): print(f'{f} has another size: {w} x {h}, {w2} x {h2}'); differ += 1; continue
    d = [abs(p - q) for p, q in zip(x, y)]; n = sum(1 for i in range(0, len(d), 3) if d[i] or d[i + 1] or d[i + 2])
    if n: print(f'{f} {n} of {w * h} points differ, largest step {max(d)}'); differ += 1
    else: same += 1; VERBOSE and print(f, 'the same in every point')
print(f'pictures: {len(pa & pb)} compared, {same} the same, {differ} differ; {len(pa ^ pb)} missing in one of the two'); faults += differ
def sound(p): d = p.read_bytes(); i = d.find(b'data'); f = d.find(b'fmt '); return struct.unpack('<HHI', d[f + 8:f + 16])[1:], array.array('h', d[i + 8:i + 8 + (len(d) - i - 8) // 2 * 2])
wa, wb = beside(a, '.wav'), beside(b, '.wav')
if wa.exists() != wb.exists(): print(f'sound: {wa if not wa.exists() else wb} is MISSING'); faults += 1
elif wa.exists():
    (fa, x), (fb, y) = sound(wa), sound(wb); n = min(len(x), len(y)); per = fa[0] * fa[1]
    if fa != fb: print(f'sound: other formats, {fa} and {fb} (channels, samples a second)'); faults += 1
    else:
        d = [i for i in range(n) if x[i] != y[i]] if x[:n] != y[:n] else []
        print(f'sound: {n} samples compared ({n / per:.1f} seconds, the loudest {max(map(abs, x[:n]), default=0)}), {len(d)} differ' + (f', the first at second {d[0] / per:.2f}, by up to {max(abs(x[i] - y[i]) for i in d)}' if d else '')
              + (f'; one run is {abs(len(x) - len(y)) / per:.1f} seconds longer' if len(x) != len(y) else '')); faults += bool(d) or len(x) != len(y)
ha, hb = beside(a, '-hdd'), beside(b, '-hdd')
if ha.exists() != hb.exists(): print(f'saved games: {ha if not ha.exists() else hb} is MISSING'); faults += 1
elif ha.exists():
    def disk(p): c = p.read_bytes(); return c[:4] + bytes(4) + c[8:] if p.match('Partition*.fatx') and c[:4] == b'FATX' else c
    fa, fb = names(ha, '*'), names(hb, '*'); d = [f for f in sorted(fa & fb) if disk(ha / f) != disk(hb / f)]
    for f in d: x, y = disk(ha / f), disk(hb / f); print(f'  {f}: ' + (f'{len(x)} and {len(y)} bytes' if len(x) != len(y) else f'{sum(p != q for p, q in zip(x, y))} of {len(x)} bytes differ'))
    for f in sorted(fa ^ fb): print(f'  {f} MISSING in {ha if f not in fa else hb}')
    print(f'saved games: {len(fa & fb)} files compared, {len(d)} differ; {len(fa ^ fb)} missing in one of the two'); faults += len(d) + len(fa ^ fb)
print('THE SAME in everything that was compared' if not faults else f'{faults} FAULTS'); sys.exit(bool(faults))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
