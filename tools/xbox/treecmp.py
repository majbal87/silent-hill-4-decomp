"""One function of the Xbox tree (xbox/src) beside the Xbox program's instructions at its place. tools/xbox/match.py says how many bytes differ;
this shows where. (tools/xbox/cmp.py does the same for the PC source, built with the map's settings.)
Usage: python3 -I tools/xbox/treecmp.py <xbox/src/file.c> <function> [xbox address] [--flags "/O2 /arch:SSE"] [-a]
The address comes from the function's `// XBOX 0x...` line when none is given. The file is built as match.py builds it. Links (addresses the
linker fills in) take the Xbox program's bytes at the same offset, so a link never shows as a difference; match.py is what checks them.
Jump targets are shown as distances. -a prints every line, not only the neighbourhood of the differences. Not part of any proof."""
import sys, re, os, struct, subprocess, pathlib, difflib
if len(sys.argv) < 3: sys.exit(__doc__)
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
from xbe import Xbe
from dis import dis
args = sys.argv[1:]; ALL = '-a' in args; args = [a for a in args if a != '-a']; flags = '/O2 /arch:SSE'
if '--flags' in args: i = args.index('--flags'); flags = args[i + 1]; del args[i:i + 2]
src = pathlib.Path(args[0]).resolve(); fn = args[1]; u = lambda b, f, o: struct.unpack_from('<' + f, b, o)
if len(args) > 2: addr = int(args[2], 16)
else:
    m = re.search(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?\b' + re.escape(fn) + r'\s*\(', src.read_text(errors='replace'))
    if not m: sys.exit('no // XBOX 0x... line above the function and no address given')
    addr = int(m[1], 16)
CL = next(p for p in (R / 'toolchain/msvc7.1/Bin').iterdir() if p.name.lower() == 'cl.exe'); W = R / 'toolchain/wibo/wibo'
out = R / 'build/xbox/treecmp'; out.mkdir(parents=True, exist_ok=True); o = out / f'{src.stem}.{os.getpid()}.obj'
ex = re.search(r'^// FLAGS (.*)', src.read_text(errors='replace'), re.M)
p = subprocess.run([W, CL, '/nologo', '/c', *flags.split(), *(ex[1].split() if ex else []), '/Ixbox/include', '/Itoolchain/msvc7.1/Include', '/Itoolchain/msvc7.0/Include',
                    f'/Fo{o.relative_to(R)}', str(src.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
if not o.exists(): sys.exit('BUILD FAILED\n' + p.stdout + p.stderr)
def plain(n):   # as in tools/match.py
    if n.startswith('?'):
        special = {'?0': '{c}', '?1': '~{c}'}
        if n[1:3] in special and '$' not in n.split('@@')[0]: q = n[3:].split('@@')[0].split('@'); return '::'.join(q[::-1]) + '::' + special[n[1:3]].format(c=q[0])
        q = n[1:].split('@@')[0]
        return n if '?' in q or '$' in q else '::'.join(q.split('@')[::-1])
    if n.startswith('@'): return n[1:].split('@')[0]
    n = n.split('@')[0]; return n[1:] if n.startswith('_') else n
def funcs(o):
    b = o.read_bytes(); n = u(b, 'H', 2)[0]; sp, ns = u(b, 'II', 8); st = sp + 18 * ns; S = [u(b, '8s6I2HI', 20 + 40 * i) for i in range(n)]; Y = []; i = 0
    while i < ns:
        e = b[sp + 18 * i:sp + 18 * i + 18]; nm = e[:8].rstrip(b'\0') if e[:4] != b'\0' * 4 else b[st + u(e, 'I', 4)[0]:].split(b'\0', 1)[0]
        v, s, t, cl, ax = u(e, 'IhHBB', 8); Y += [(nm.decode('latin1'), v, s, t)] + [None] * ax; i += 1 + ax
    F = {}
    for y in Y:
        if y and y[2] > 0 and y[3] == 0x20:
            s = S[y[2] - 1]; end = min([z[1] for z in Y if z and z[2] == y[2] and z[3] == 0x20 and z[1] > y[1]] + [s[3]]); code = b[s[4] + y[1]:s[4] + end]
            rel = [(a - y[1], Y[k][0], t) for a, k, t in (u(b, 'IIH', s[5] + 10 * j) for j in range(s[7])) if y[1] <= a < end]
            last = max([r[0] + 4 for r in rel] + [0]); m = len(code)
            while m > last and code[m - 1] == 0x90: m -= 1
            F[plain(y[0])] = (code[:m], rel)
    return F
F = funcs(o); o.unlink()
if fn not in F: sys.exit(f'{fn} is not in {args[0]}; it has: ' + ' '.join(F))
code, rel = F[fn]; x = Xbe(); n = len(code); g = x.rd(addr, n + 8192); glen = 1
# the Xbox function: up to filler (CC) that ends on a 16-byte line
while glen < len(g) and not (g[glen] == 0xcc and all(b == 0xcc for b in g[glen:glen + (-(addr + glen)) % 16]) and (addr + glen) % 16) and not ((addr + glen) % 16 == 0 and g[glen - 1] in (0xc3, 0xcc) and glen >= n): glen += 1
game = g[:glen]; ours = bytearray(code)
for off, t, k in rel:
    if off + 4 <= len(game): ours[off:off + 4] = game[off:off + 4]
def lines(b):
    L = []
    for a, s in dis(b):
        L.append(re.sub(r'\b(j\w+|call) 0x([0-9a-f]+)( <[^>]*>)?', lambda m: f'{m[1]} {int(m[2], 16) - a:+d}' if m[1] != 'call' else 'call ...', s))
    return L
A, B = lines(ours), lines(game); sm = difflib.SequenceMatcher(None, A, B, autojunk=False); same = sum(j2 - j1 for t, i1, i2, j1, j2 in sm.get_opcodes() if t == 'equal')
print(f'{fn}: ours {len(code)} bytes, {len(A)} instructions; Xbox at {addr:#x}: {len(game)} bytes, {len(B)} instructions; {same} instructions the same' + ('; BYTES EQUAL (links open)' if bytes(ours) == game else ''))
for t, i1, i2, j1, j2 in sm.get_opcodes():
    if t == 'equal':
        if ALL or i2 - i1 <= 4: [print(f'    {s:52} {s}') for s in A[i1:i2]]
        else: print(f'    {A[i1]:52} {A[i1]}\n    ... {i2 - i1 - 2} lines the same\n    {A[i2 - 1]:52} {A[i2 - 1]}')
    else:
        for k in range(max(i2 - i1, j2 - j1)): print(f'  ! {A[i1 + k] if i1 + k < i2 else "":52} {B[j1 + k] if j1 + k < j2 else ""}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
