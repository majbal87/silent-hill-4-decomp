"""Which functions of the PC source are in the Xbox program too, byte for byte?
Builds src/**/*.c and *.cpp with one compiler and one set of settings, and looks for each function's bytes anywhere in the Xbox program's code
(section .text). Bytes the linker fills in (addresses of other functions and of data) are left open. A function shorter than --min bytes is not
looked for: it would be found by chance.
What a hit means: the Xbox program holds the same instructions. It does not show that the function has the same name there, nor that what it calls is the same.
What no hit means: nothing yet. Another compiler or other settings alone change the bytes of many functions (see docs/xbox/toolchain.md).
  FOUND    one place      MANY     several places (identical functions; the order of the file decides later)      NONE     no place
Usage: python3 -I tools/xbox/find.py [--cl 7.1] [--flags "/O2"] [--noalign] [--min 32] [-v] [file.c ...]
       --noalign   16-byte alignment (__declspec(align(16))) switched off: tools/xbox/noalign.h
Writes work/xbox/find-<settings>.tsv (file, function, PC address, bytes, links, places, Xbox addresses) and prints the counts.
Exit status: 0 it ran; 2 the compiler, wibo or the Xbox program is missing."""
import sys, re, os, struct, subprocess, pathlib, argparse, collections, concurrent.futures as cf
R = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(R / 'tools/xbox')); from xbe import Xbe, DEFAULT
ap = argparse.ArgumentParser(); ap.add_argument('files', nargs='*'); ap.add_argument('--cl', default='7.1'); ap.add_argument('--flags', default='/O2')
ap.add_argument('--noalign', action='store_true'); ap.add_argument('--min', type=int, default=32); ap.add_argument('-v', action='store_true'); ap.add_argument('--jobs', type=int, default=6)
A = ap.parse_args(); os.nice(10)
W = R / 'toolchain/wibo/wibo'; B = R / f'toolchain/msvc{A.cl}/Bin'
if not (W.exists() and B.is_dir() and DEFAULT.exists()): print(f'missing: {W}, {B} or {DEFAULT}', file=sys.stderr); sys.exit(2)
CL = next(p for p in B.iterdir() if p.name.lower() == 'cl.exe')
TAG = re.sub(r'[^A-Za-z0-9]+', '-', f'{A.cl} {A.flags}' + (' noalign' if A.noalign else '')).strip('-')
u = lambda b, f, o: struct.unpack_from('<' + f, b, o)
def extra(c):
    m = re.search(r'^// FLAGS (.*)', c.read_text(errors='replace'), re.M); return m[1].split() if m else []
def build(c):
    src = c
    o = R / 'build/xbox' / TAG / c.relative_to(R).with_suffix('.obj'); o.parent.mkdir(parents=True, exist_ok=True)
    if o.exists() and o.stat().st_mtime > max(c.stat().st_mtime, NEWEST): return o, ''
    if A.noalign and '? 1 : -1]' in c.read_text(errors='replace'):   # a size check in the file itself: build a copy without it
        q = R / 'build/xbox/src-noalign' / c.relative_to(R); q.parent.mkdir(parents=True, exist_ok=True); q.write_text(c.read_text(errors='replace').replace('? 1 : -1]', '? 1 : 1]')); c = q
    tmp = o.with_suffix(f'.{os.getpid()}.tmp.obj')
    p = subprocess.run([W, CL, '/nologo', '/c', *A.flags.split(), *extra(c), *(['/I.', '/FItools/xbox/noalign.h', '/Ibuild/xbox/include-noalign'] if A.noalign else []), '/Iinclude',
                        '/I' + str(CL.parent.parent.relative_to(R) / 'Include'), '/Itoolchain/msvc7.0/Include', *([f'/I{src.parent.relative_to(R)}'] if c != src else []), f'/Fo{tmp.relative_to(R)}', str(c.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
    if p.returncode == 0 and tmp.exists(): os.replace(tmp, o)
    else: tmp.unlink(missing_ok=True); o.unlink(missing_ok=True)
    return o, p.stdout + p.stderr
def plain(n):   # as in tools/match.py
    if n.startswith('?'):
        special = {'?0': '{c}', '?1': '~{c}'}
        if n[1:3] in special and '$' not in n.split('@@')[0]: q = n[3:].split('@@')[0].split('@'); return '::'.join(q[::-1]) + '::' + special[n[1:3]].format(c=q[0])
        q = n[1:].split('@@')[0]
        return n if '?' in q or '$' in q else '::'.join(q.split('@')[::-1])
    if n.startswith('@'): return n[1:].split('@')[0]
    n = n.split('@')[0]; return n[1:] if n.startswith('_') else n
def funcs(o):   # name -> (bytes, [(offset, target, kind)]) as in tools/match.py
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
            while m > last and code[m - 1] in (0x90, 0xcc): m -= 1
            out[plain(y[0])] = (code[:m], rel)
    return out
X = Xbe(); TVA, T = X.text
def places(code, rel):
    open_ = bytearray(len(code))
    for off, t, k in rel: open_[off:off + 4] = b'\1\1\1\1'
    runs = [(m.end() - m.start(), m.start()) for m in re.finditer(rb'\0+', bytes(open_))]
    if not runs: return []
    n, at = max(runs); key = code[at:at + n]; fixed = [i for i in range(len(code)) if not open_[i]]; out = []; p = T.find(key)
    while p >= 0:
        s = p - at
        if s >= 0 and s + len(code) <= len(T) and all(T[s + i] == code[i] for i in fixed): out.append(TVA + s)
        p = T.find(key, p + 1)
    return out
if A.noalign:   # the headers check the PC's sizes of structures (typedef char x[sizeof(T) == n ? 1 : -1]); without alignment the sizes are others, so a copy without the checks stands in front
    d = R / 'build/xbox/include-noalign'; d.mkdir(parents=True, exist_ok=True)
    for h in (R / 'include').rglob('*.h'):
        t = h.read_text(errors='replace').replace('? 1 : -1]', '? 1 : 1]'); q = d / h.relative_to(R / 'include'); q.parent.mkdir(parents=True, exist_ok=True)
        if not q.exists() or q.read_text(errors='replace') != t: q.write_text(t)
NEWEST = max(p.stat().st_mtime for p in [*(R / 'include').rglob('*.h'), R / 'tools/xbox/noalign.h'])
files = [pathlib.Path(f).resolve() for f in A.files] or sorted([*(R / 'src').rglob('*.c'), *(R / 'src').rglob('*.cpp')])
with cf.ThreadPoolExecutor(A.jobs) as ex: built = list(ex.map(build, files))
rows = []; C = collections.Counter(); bytes_ = collections.Counter(); broken = []
for f, (o, log) in zip(files, built):
    rel_f = str(f.relative_to(R))
    if not o.exists(): broken.append((rel_f, log)); continue
    pc = {n: a for a, n in re.findall(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?([\w:~]+)\s*\(', f.read_text())}
    for n, (code, rel) in funcs(o).items():
        if n not in pc: continue
        fixedn = len(code) - 4 * len(rel)
        if len(code) < A.min or fixedn < A.min // 2: k = 'SHORT'; hits = []
        else: hits = places(code, rel); k = 'FOUND' if len(hits) == 1 else 'MANY' if hits else 'NONE'
        C[k] += 1; bytes_[k] += len(code); rows.append((rel_f, n, pc[n], len(code), len(rel), k, ' '.join(f'{h:#x}' for h in hits[:8])))
        if A.v: print(f'{k:6} {rel_f} {n} {len(code)} bytes ' + ' '.join(f'{h:#x}' for h in hits[:4]))
out = R / 'work/xbox'; out.mkdir(parents=True, exist_ok=True)
if not A.files: (out / f'find-{TAG}.tsv').write_text('file\tfunction\tpc_address\tbytes\tlinks\tresult\txbox_addresses\n' + ''.join('\t'.join(map(str, r)) + '\n' for r in rows))
for f, log in broken[:10]: print(f'BUILD FAILED {f}: ' + next((l.strip() for l in log.splitlines() if re.search(r'\berror\b', l)), ' '.join(log.split())[-200:]))
tot = sum(C.values()); long_ = tot - C['SHORT']; lb = sum(bytes_.values()) - bytes_['SHORT']
print(f'{TAG}: {tot} functions with a PC address in {len(files) - len(broken)} files ({len(broken)} files do not compile); {C["SHORT"]} shorter than {A.min} bytes, not looked for')
if long_: print(f'  of the other {long_} ({lb} bytes): one place {C["FOUND"]} ({bytes_["FOUND"]} bytes, {100 * bytes_["FOUND"] / lb:.1f}%), several places {C["MANY"]} ({bytes_["MANY"]} bytes), no place {C["NONE"]} ({bytes_["NONE"]} bytes)')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
