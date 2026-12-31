"""Usage: python3 -I tools/xbox/xcmp.py <xbox/src/file.c> [function ...] [-a] [--at 0xADDR]: build a file of the Xbox tree as tools/xbox/match.py does and show each function beside the Xbox program."""
import sys, re, os, struct, subprocess, pathlib, difflib
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
from xbe import Xbe
from dis import dis
args = sys.argv[1:]; ALL = '-a' in args; args = [a for a in args if a != '-a']; AT = None
if '--at' in args: i = args.index('--at'); AT = int(args[i + 1], 16); del args[i:i + 2]
FL = '/O2 /arch:SSE'
if '--flags' in args: i = args.index('--flags'); FL = args[i + 1]; del args[i:i + 2]
src = pathlib.Path(args[0]).resolve(); want = args[1:]
u = lambda b, f, o: struct.unpack_from('<' + f, b, o)
CL = R / 'toolchain/msvc7.1/Bin/cl.exe'; W = R / 'toolchain/wibo/wibo'
o = R / 'build/xbox/xcmp' / (src.stem + f'.{os.getpid()}.obj'); o.parent.mkdir(parents=True, exist_ok=True)
m = re.search(r'^// FLAGS (.*)', src.read_text(errors='replace'), re.M); extra = m[1].split() if m else []
p = subprocess.run([W, CL, '/nologo', '/c', *FL.split(), *extra, '/Ixbox/include', '/Itoolchain/msvc7.1/Include', '/Itoolchain/msvc7.0/Include', f'/Fo{o.relative_to(R)}', str(src.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
if not o.exists(): sys.exit('BUILD FAILED\n' + p.stdout + p.stderr)
if 'warning' in p.stdout: print('\n'.join(l for l in p.stdout.splitlines() if 'warning' in l)[:2000])
def plain(n):
    if n.startswith('?'):
        q = n[1:].split('@@')[0]; return n if '?' in q or '$' in q else '::'.join(q.split('@')[::-1])
    if n.startswith('@'): return n[1:].split('@')[0]
    n = n.split('@')[0]; return n[1:] if n.startswith('_') else n
def funcs(o):
    b = o.read_bytes(); n = u(b, 'H', 2)[0]; sp, ns = u(b, 'II', 8); st = sp + 18 * ns; S = [u(b, '8s6I2HI', 20 + 40 * i) for i in range(n)]; Y = []; i = 0
    while i < ns:
        e = b[sp + 18 * i:sp + 18 * i + 18]; nm = e[:8].rstrip(b'\0') if e[:4] != b'\0' * 4 else b[st + u(e, 'I', 4)[0]:].split(b'\0', 1)[0]
        v, s, t, cl, ax = u(e, 'IhHBB', 8); Y += [(nm.decode('latin1'), v, s, t)] + [None] * ax; i += 1 + ax
    out = {}
    for y in Y:
        if y and y[2] > 0 and y[3] == 0x20:
            s = S[y[2] - 1]; end = min([z[1] for z in Y if z and z[2] == y[2] and z[3] == 0x20 and z[1] > y[1]] + [s[3]]); code = b[s[4] + y[1]:s[4] + end]
            rel = [(a - y[1], Y[k][0], t) for a, k, t in (u(b, 'IIH', s[5] + 10 * j) for j in range(s[7])) if y[1] <= a < end]
            last = max([r[0] + 4 for r in rel] + [0]); m = len(code)
            while m > last and code[m - 1] == 0x90: m -= 1
            out[plain(y[0])] = (code[:m], rel)
    return out
F = funcs(o); o.unlink()
T = src.read_text(errors='replace'); addr = {n: int(a, 16) for a, n in re.findall(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?([\w:~]+)\s*\(', T)}
x = Xbe()
def lines(b):
    L = []
    for a, s in dis(b):
        s = re.sub(r'\b(j\w+|call) 0x([0-9a-f]+)( <[^>]*>)?', lambda m: f'{m[1]} {int(m[2], 16) - a:+d}' if m[1] != 'call' else 'call ...', s); L.append(re.sub(r' #.*', '', s))
    return L
if not want: want = [n for n in F if n in addr]
for fn in want:
    if fn not in F: print(f'{fn}: not in the object; it has: ' + ' '.join(F)); continue
    a = AT if AT is not None else addr.get(fn)
    code, rel = F[fn]
    if a is None:
        print(f'== {fn}: {len(code)} bytes, no place'); [print('    ' + s) for s in lines(bytes(code))]; continue
    import starts
    game = x.rd(a, starts.size(a))
    ours = bytearray(code)
    for off, t, k in rel:
        if off + 4 <= len(game): ours[off:off + 4] = game[off:off + 4]
    A, B = lines(bytes(ours)), lines(game); sm = difflib.SequenceMatcher(None, A, B, autojunk=False); same = sum(j2 - j1 for t, i1, i2, j1, j2 in sm.get_opcodes() if t == 'equal')
    eq = bytes(ours) == game
    print(f'== {fn}: ours {len(code)} bytes, {len(A)} ins; Xbox {a:#x}: {len(game)} bytes, {len(B)} ins; {same} same' + ('; BYTES EQUAL' if eq else ''))
    if eq and not ALL: continue
    for t, i1, i2, j1, j2 in sm.get_opcodes():
        if t == 'equal':
            if ALL or i2 - i1 <= 4: [print(f'    {s:52} {s}') for s in A[i1:i2]]
            else: print(f'    {A[i1]:52} {A[i1]}\n    ... {i2 - i1 - 2} lines the same\n    {A[i2 - 1]:52} {A[i2 - 1]}')
        else:
            for k in range(max(i2 - i1, j2 - j1)): print(f'  ! {A[i1 + k] if i1 + k < i2 else "":52} {B[j1 + k] if j1 + k < j2 else ""}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
