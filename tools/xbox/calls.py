"""Which of Microsoft's library functions does the Xbox game code call?
Reads the code of section .text instruction by instruction (llvm-objdump, from the first byte on; where data stands between functions it may
misread a few instructions) and keeps every direct call and every jump that leaves .text for one of the library sections
(D3D, D3DX, XGRPH, DSOUND, XMV, XPP). Calls through a pointer are not seen. Microsoft's own code inside .text (XAPI, the C runtime; from
--libs on, default 0x172251: the first function that does not begin on a 16-byte line, right after the last one tools/xbox/find.py found, kt_scene.c's ktSetAtmosphereAmbient at 0x1721d0) is counted apart from the game's.
Usage: python3 -I tools/xbox/calls.py [--libs 0x172251] [--top 15] [--to <address>] [--section DSOUND]
       --to <address>      list every place that calls this address (any address, also inside .text)
       --section <name>    list every target in that section with its callers
Writes work/xbox/calls.tsv (from, function it stands in, PC name if tools/xbox/find.py found one, kind, to, section of to)."""
import sys, re, struct, pathlib, bisect, argparse, collections
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
from xbe import Xbe
import starts
import importlib.util
_a = sys.argv; sys.argv = [_a[0], '0']   # dis.py wants an argument when it is loaded; it is loaded under another name, as Python has a module dis of its own
_s = importlib.util.spec_from_file_location('xbox_dis', R / 'tools/xbox/dis.py'); _m = importlib.util.module_from_spec(_s); _s.loader.exec_module(_m); dis = _m.dis; sys.argv = _a
ap = argparse.ArgumentParser(); ap.add_argument('--libs', default='0x172251'); ap.add_argument('--top', type=int, default=15); ap.add_argument('--to'); ap.add_argument('--section')
A = ap.parse_args(); LIBS = int(A.libs, 16)
x = Xbe(); va, t = x.text; S = starts.starts(); names = {}
f = R / 'work/xbox/find-7-1-O2-arch-SSE-noalign.tsv'
if f.exists():
    for l in f.read_text().split('\n')[1:]:
        c = l.split('\t')
        if len(c) > 6 and c[5] == 'FOUND': names[int(c[6], 16)] = c[1]
def fn(a): i = bisect.bisect_right(S, a) - 1; return S[i] if i >= 0 else 0
out = R / 'work/xbox/calls.tsv'
if not out.exists() or out.stat().st_mtime < pathlib.Path(__file__).stat().st_mtime:
    rows = []
    for at, s in dis(t, va):
        m = re.match(r'(call|jmp) 0x([0-9a-f]+)$', s)
        if m:
            to = int(m[2], 16); sec = x.where(to)
            if sec and (m[1] == 'call' or sec != '.text'): rows.append((at, fn(at), m[1], to, sec))
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text('from\tfunction\tpc_name\tkind\tto\tsection\n' + ''.join(f'{a:#x}\t{g:#x}\t{names.get(g, "")}\t{k}\t{to:#x}\t{sec}\n' for a, g, k, to, sec in rows))
rows = [(int(c[0], 16), int(c[1], 16), c[2], c[3], int(c[4], 16), c[5]) for c in (l.split('\t') for l in out.read_text().split('\n')[1:] if l)]
lab = lambda g, n: f'{g:#x}' + (f' ({n})' if n else '')
if A.to:
    v = int(A.to, 16)
    for a, g, n, k, to, sec in rows:
        if to == v: print(f'{a:#x} {k} in {lab(g, n)}')
    sys.exit()
if A.section:
    T = collections.defaultdict(list)
    for a, g, n, k, to, sec in rows:
        if sec == A.section and a < LIBS: T[to].append((a, g, n))
    for to in sorted(T): print(f'{to:#x}  {len(T[to])} places in {len({g for a, g, n in T[to]})} functions: ' + ', '.join(sorted({lab(g, n) for a, g, n in T[to]})[:12]))
    sys.exit()
print(f'.text {va:#x} to {va + len(t):#x}; counted as game code below {LIBS:#x}, as Microsoft\'s code inside .text from there on')
print('section   targets called by game code / places / game functions that call     targets called only by Microsoft\'s code in .text')
for nm in ('D3D', 'D3DX', 'XGRPH', 'DSOUND', 'XMV', 'XPP', 'DOLBY'):
    g = [r for r in rows if r[5] == nm and r[0] < LIBS]; m = [r for r in rows if r[5] == nm and r[0] >= LIBS]
    print(f'{nm:8} {len({r[4] for r in g}):5} / {len(g):5} / {len({r[1] for r in g}):5}          {len({r[4] for r in m} - {r[4] for r in g}):5}')
gl = [r for r in rows if r[5] == '.text' and r[0] < LIBS and r[4] >= LIBS]
print(f'.text    {len({r[4] for r in gl}):5} / {len(gl):5} / {len({r[1] for r in gl}):5}          (game code calling Microsoft\'s code inside .text: XAPI and the C runtime)')
for nm in ('DSOUND', 'XMV', 'D3D'):
    c = collections.Counter(); d = collections.defaultdict(set); nmz = {}
    for a, g, n, k, to, sec in rows:
        if sec == nm and a < LIBS: c[g] += 1; d[g].add(to); nmz[g] = n
    print(f'game functions with the most calls into {nm}  ({len(c)} functions call it):')
    for g, k in c.most_common(A.top): print(f'  {lab(g, nmz[g]):45} {k:4} calls, {len(d[g])} different targets')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
