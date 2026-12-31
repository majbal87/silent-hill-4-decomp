"""One function of ours beside the Xbox program's instructions.
Usage: python3 -I tools/xbox/cmp.py <file.c> <function> [xbox address] [--cl 7.1] [--flags "/O2 /arch:SSE"] [--noalign] [-a]
Without an address the place comes from work/xbox/map.tsv (tools/xbox/map.py makes it), and the line of the map is printed first: how the place
was found and what confirms it. A place that nothing confirms is a guess. Without --cl, --flags and --noalign the file is built with the
settings the map was made with (work/xbox/map.settings); with any of them, as tools/xbox/find.py builds it.
Links (addresses the linker fills in) take the Xbox program's bytes at the same offset, so a link never shows as a difference.
-a prints every line, not only the neighbourhood of the differences.
Exit status: 0 the two were compared, the same or not. 1 the file does not build. 2 wrong use: no such file, function or address, or no place known."""
import sys, subprocess, pathlib, difflib, re, shlex
def odd(s): print(s, file=sys.stderr); sys.exit(2)
if sys.argv[1:] in (['-h'], ['--help']): print(__doc__); sys.exit(0)
if len([a for a in sys.argv[1:] if a != '-a']) < 2: odd(__doc__)
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
args = sys.argv[1:]; ALL = '-a' in args; args = [a for a in args if a != '-a']
src, fn = args[0], args[1]; addr = None; rest = args[2:]; xlen = None
if not pathlib.Path(src).is_file(): odd(f'{src}: there is no such file')
if R not in pathlib.Path(src).resolve().parents: odd(f'{src}: does not lie in this project ({R}), and only files in it can be compared')
if rest and re.fullmatch(r'(0x)?[0-9a-fA-F]+', rest[0]): addr = int(rest[0], 16); rest = rest[1:]
if rest and not rest[0].startswith('-'): odd(f'{rest[0]}: is no address and no option')
if not rest and (R / 'work/xbox/map.settings').exists(): rest = shlex.split((R / 'work/xbox/map.settings').read_text())
if addr is None:
    m = R / 'work/xbox/map.tsv'
    if not m.exists(): odd('no address given and no work/xbox/map.tsv: run python3 -I tools/xbox/map.py, or give the address')
    rel_src = str(pathlib.Path(src).resolve().relative_to(R)); head = m.read_text().splitlines()[0].split('\t')
    row = next((dict(zip(head, l.split('\t'))) for l in m.read_text().splitlines()[1:] if l.split('\t')[:2] == [rel_src, fn]), None)
    if row is None: odd(f'the map has no line for {fn} in {rel_src}')
    if not row['xbox_address']: odd(f'the map has no place for {fn}: {row["verdict"]}')
    addr = int(row['xbox_address'], 16); xlen = int(row['xbox_bytes']) if row['xbox_bytes'] else None
    print(f'map: {row["verdict"]} at {row["xbox_address"]}, likeness {row["likeness"]}; found by: {row["found_by"]}; confirmed by: {row["confirmed_by"] or "NOTHING, the place is a guess"}' + (f'; {row["notes"]}' if row['notes'] else ''))
sys.argv = ['find.py', *rest, src]
import io, contextlib
with contextlib.redirect_stdout(io.StringIO()) as log: import find
o = find.built[0][0]
if not o.exists(): sys.exit('BUILD FAILED\n' + find.built[0][1])
F = find.funcs(o)
if fn not in F: odd(f'{fn} is not in {src}; it has: ' + ' '.join(F))
from dis import dis
code, rel = F[fn]; x = find.X; n = len(code)
if x.where(addr) is None: odd(f'{addr:#x}: the Xbox program has nothing at this address')
g = x.rd(addr, n + 4096); glen = 1
while glen < len(g) and not (g[glen] == 0xcc and all(b == 0xcc for b in g[glen:glen + (-(addr + glen)) % 16]) and (addr + glen) % 16 or (addr + glen) % 16 == 0 and g[glen - 1] in (0xc3, 0xcc) and glen >= n): glen += 1
if glen == len(g) and not xlen: odd(f'{addr:#x}: no end of a function is found behind this address, so it is hardly the start of one')
game = g[:max(glen, 1)].rstrip(b'\xcc') if glen < n else g[:glen]
if xlen: game = g[:xlen]
ours = bytearray(code)
for off, t, k in rel:
    if off + 4 <= len(game): ours[off:off + 4] = game[off:off + 4]
def lines(b):
    L = []
    for a, s in dis(b):
        s = re.sub(r'\b(j\w+|call) 0x([0-9a-f]+)', lambda m: f'{m[1]} {int(m[2], 16) - a:+d}' if m[1] != 'call' else 'call ...', s); L.append(s)
    return L
A, B = lines(ours), lines(game); sm = difflib.SequenceMatcher(None, A, B, autojunk=False); same = sum(j2 - j1 for t, i1, i2, j1, j2 in sm.get_opcodes() if t == 'equal')
print(f'{fn}: ours {len(code)} bytes, {len(A)} instructions; Xbox at {addr:#x}: {len(game)} bytes, {len(B)} instructions; {same} instructions the same' + ('; BYTES EQUAL' if bytes(ours) == game else ''))
for t, i1, i2, j1, j2 in sm.get_opcodes():
    if t == 'equal':
        if ALL: [print(f'    {s:50} {s}') for s in A[i1:i2]]
        elif i2 - i1 > 4: print(f'    {A[i1]:50} {A[i1]}\n    ... {i2 - i1 - 2} lines the same\n    {A[i2 - 1]:50} {A[i2 - 1]}')
        else: [print(f'    {s:50} {s}') for s in A[i1:i2]]
    else:
        for k in range(max(i2 - i1, j2 - j1)): print(f'  ! {A[i1 + k] if i1 + k < i2 else "":50} {B[j1 + k] if j1 + k < j2 else ""}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
