"""call_diff.py: over the objects of the last tools/xbox/match.py run, compare what each placed function calls with what the Xbox function at its place calls.
Prints, per called function, in how many of our functions the Xbox has more calls of it (we lack a call) and fewer (we call where the Xbox does not)."""
import sys, re, struct, pathlib, collections
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
from xbe import Xbe
import starts
u = lambda b, f, o: struct.unpack_from('<' + f, b, o)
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
            out[plain(y[0])] = (code, rel)
    return out
x = Xbe(); addr = {}; per = {}
files = sorted([*(R / 'xbox/src').rglob('*.c'), *(R / 'xbox/src').rglob('*.cpp')])
for f in files:
    D = re.findall(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\(', f.read_text(errors='replace')); per[f] = [(int(a, 16), n) for a, _, n in D]
    for a, q, n in D:
        if 'static' not in q: addr[n] = int(a, 16)
name_at = collections.defaultdict(set)
for n, a in addr.items(): name_at[a].add(n)
matched = set()
log = pathlib.Path(sys.argv[1]).read_text(errors='replace') if len(sys.argv) > 1 else ''
for l in log.splitlines():
    if l.startswith('MATCH'): q = l.split(); matched.add((int(q[1], 16), q[2]))
lack = collections.Counter(); extra = collections.Counter(); ex_l = collections.defaultdict(list); ex_e = collections.defaultdict(list); rows = []
for f in files:
    o = R / 'build/xbox/tree' / f.relative_to(R / 'xbox').with_suffix('.obj')
    if not o.exists(): continue
    F = funcs(o); local = {n: a for a, n in per[f]}
    for a, n in per[f]:
        if n not in F or (a, n) in matched: continue
        code, rel = F[n]
        ours = collections.Counter()
        for off, t, k in rel:
            if k == 0x14 and off >= 1 and code[off - 1] in (0xe8, 0xe9):
                nm = plain(t); ours[local.get(nm, addr.get(nm, nm))] += 1
        g = x.rd(a, starts.size(a)); theirs = collections.Counter()
        for m in re.finditer(rb'[\xe8]', g):
            p = m.start()
            if p + 5 <= len(g):
                to = (a + p + 5 + struct.unpack_from('<i', g, p + 1)[0]) & 0xffffffff
                if 0x11000 <= to < 0x1f7000: theirs[to] += 1
        for k in set(ours) | set(theirs):
            d = theirs.get(k, 0) - ours.get(k, 0)
            if isinstance(k, str): d = -ours[k]
            if d > 0: lack[k] += 1; ex_l[k].append(n)
            if d < 0: extra[k] += 1; ex_e[k].append(n)
nm = lambda k: k if isinstance(k, str) else '/'.join(sorted(name_at.get(k, [f'{k:#x}']))[:3]) + (f' {k:#x}' if k in name_at else '')
print('THE XBOX CALLS IT, OURS DOES NOT (functions):')
for k, c in lack.most_common(60): print(f'  {c:5} {nm(k):50} ' + ' '.join(ex_l[k][:5]))
print('OURS CALLS IT, THE XBOX DOES NOT (functions):')
for k, c in extra.most_common(70): print(f'  {c:5} {nm(k):50} ' + ' '.join(ex_e[k][:5]))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
