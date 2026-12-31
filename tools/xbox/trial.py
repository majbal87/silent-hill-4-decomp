"""trial.py: the shared part of the Xbox tree's search tools (mutate.py, variants.py, places.py, filler.py in this folder). It
- finds a function in a file of xbox/src by its `// XBOX 0x...` line and takes the game's bytes from there,
- builds many wordings of the file at once, with the judge's compiler and settings (tools/xbox/match.py: 7.1, /O2 /arch:SSE, the file's `// FLAGS`),
  in a folder of its own under build/search, never in build/xbox/tree,
- counts what differs: `bytes`, exactly as the judge counts them (links left out), and `far`, a number that also falls when only a part gets better:
  it lays the instructions beside each other and adds 10 for each that is too many or missing, 1 for each register, 1 for each stack place, 2 for each
  number that differs. 0 bytes and the same length is a match but for the links, which only the judge checks.
For speed the functions behind the wanted one (and those in front, if that changes nothing) are left out of the trial files when it does not use them;
that is only done when the function's bytes stay the same without them. A match is always built again in the whole file (`Case.whole`)."""
import sys, re, os, struct, subprocess, pathlib, difflib, shutil, atexit, bisect, hashlib, concurrent.futures as cf
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
from xbe import Xbe
from known import only_xbox; only_xbox()
W = R / 'toolchain/wibo/wibo'; CL = 'toolchain/msvc7.1/Bin/cl.exe'; FLAGS = ['/O2', '/arch:SSE']; X = Xbe()
u = lambda b, f, o: struct.unpack_from('<' + f, b, o)
TMP = R / 'build/search' / f'run-{os.getpid()}'
JOBS = int(os.environ.get('SH4_JOBS', '4'))

_places = []
def game(a):
    """the game's bytes of the function at a: up to the next place that the tree names, or the next 16-byte line behind filler, without the filler"""
    if not _places:
        P = set()
        for f in (R / 'xbox/src').rglob('*.c*'): P.update(int(x, 16) for x in re.findall(r'^\s*//\s*XBOX (0x[0-9a-fA-F]+)', f.read_text(errors='replace'), re.M))
        _places.extend(sorted(P))
    va, t = X.text; o = a - va; k = bisect.bisect_right(_places, a); end = (_places[k] if k < len(_places) else va + len(t)) - va; e = (o + 16) & ~15
    while e < end and not (t[e - 1] == 0xcc and (t[e - 2] in (0xcc, 0xc3) or t[e - 4] == 0xc2)): e += 16
    return bytes(t[o:min(e, end)]).rstrip(b'\xcc')

def tmp():
    if not TMP.exists():
        TMP.mkdir(parents=True); me = os.getpid(); atexit.register(lambda: os.getpid() == me and shutil.rmtree(TMP, ignore_errors=True))
    return TMP

# ---- reading an object file
def plain(n):
    if n.startswith('?'):
        sp = {'?0': '{c}', '?1': '~{c}'}
        if n[1:3] in sp and '$' not in n.split('@@')[0]: q = n[3:].split('@@')[0].split('@'); return '::'.join(q[::-1]) + '::' + sp[n[1:3]].format(c=q[0])
        q = n[1:].split('@@')[0]; return n if '?' in q or '$' in q else '::'.join(q.split('@')[::-1])
    if n.startswith('@'): return n[1:].split('@')[0]
    n = n.split('@')[0]; return n[1:] if n.startswith('_') else n
def funcs(o, only=None):
    """{name: (bytes, [(offset, symbol, kind)])}, the padding cut off as the judge does"""
    b = pathlib.Path(o).read_bytes(); n = u(b, 'H', 2)[0]; sp, ns = u(b, 'II', 8); st = sp + 18 * ns; S = [u(b, '8s6I2HI', 20 + 40 * i) for i in range(n)]; Y = []; i = 0
    while i < ns:
        e = b[sp + 18 * i:sp + 18 * i + 18]; v, s, t, cl, ax = u(e, 'IhHBB', 8)
        nm = e[:8].rstrip(b'\0') if e[:4] != b'\0' * 4 else b[st + u(e, 'I', 4)[0]:st + u(e, 'I', 4)[0] + 400].split(b'\0', 1)[0]
        Y += [(nm.decode('latin1'), v, s, t)] + [None] * ax; i += 1 + ax
    out = {}
    for y in Y:
        if y and y[2] > 0 and y[3] == 0x20 and (only is None or plain(y[0]) == only):
            s = S[y[2] - 1]; end = min([z[1] for z in Y if z and z[2] == y[2] and z[3] == 0x20 and z[1] > y[1]] + [s[3]]); code = b[s[4] + y[1]:s[4] + end]
            rel = [(a - y[1], Y[k][0], t) for a, k, t in (u(b, 'IIH', s[5] + 10 * j) for j in range(s[7])) if y[1] <= a < end]
            last = max([r[0] + 4 for r in rel] + [0]); m = len(code)
            while m > last and code[m - 1] == 0x90: m -= 1
            out[plain(y[0])] = (code[:m], rel)
    return out

# ---- cutting code into instructions (32-bit code as this compiler writes it)
_MODRM1 = set(range(0x80, 0x90)) | {0x62, 0x63, 0x69, 0x6b, 0xc0, 0xc1, 0xc4, 0xc5, 0xc6, 0xc7, 0xf6, 0xf7, 0xfe, 0xff} | set(range(0xd0, 0xd4)) | set(range(0xd8, 0xe0)) | {a + b for a in range(0, 0x40, 8) for b in range(4)}
_I8 = {a + 4 for a in range(0, 0x40, 8)} | {0x6a, 0x6b, 0x80, 0x82, 0x83, 0xa8, 0xc0, 0xc1, 0xc6, 0xcd, 0xd4, 0xd5} | set(range(0x70, 0x80)) | set(range(0xb0, 0xb8)) | set(range(0xe0, 0xe8)) | {0xeb}
_I4 = {a + 5 for a in range(0, 0x40, 8)} | {0x68, 0x69, 0x81, 0xa9, 0xc7, 0xe8, 0xe9} | set(range(0xb8, 0xc0))
_NOMOD2 = {5, 6, 8, 9, 0xb, 0x77, 0xa0, 0xa1, 0xa2, 0xa8, 0xa9, 0xaa} | set(range(0x30, 0x38)) | set(range(0x80, 0x90)) | set(range(0xc8, 0xd0))
_GROUP = {0x80, 0x81, 0x83, 0xc0, 0xc1, 0xd0, 0xd1, 0xd2, 0xd3, 0xf6, 0xf7, 0xfe, 0xff, 0x8f} | set(range(0xd8, 0xe0))
def cut(c, mask=()):
    """[(what, registers, stack place or None, other numbers, links?)] of a stretch of code"""
    out = []; i = 0; n = len(c)
    while i < n:
        s = i; pre = b''
        while i < n and c[i] in (0x66, 0xf2, 0xf3, 0x64, 0x2e, 0x3e): pre += c[i:i + 1]; i += 1
        if i >= n: break
        op = c[i]; i += 1; two = op == 0x0f
        if two:
            if i >= n: break
            op = c[i]; i += 1; mod = op not in _NOMOD2; im = 1 if op in (0x70, 0x71, 0x72, 0x73, 0xa4, 0xac, 0xba, 0xc2, 0xc4, 0xc5, 0xc6) else 4 if 0x80 <= op < 0x90 else 0
        else:
            mod = op in _MODRM1; im = 1 if op in _I8 else (2 if b'\x66' in pre and op not in (0xe8, 0xe9) else 4) if op in _I4 else 4 if 0xa0 <= op < 0xa4 else 2 if op in (0xc2, 0xca) else 3 if op == 0xc8 else 0
        key = [pre, two, op]; regs = []; stack = None; nums = []; jump = not two and (op in (0xe8, 0xe9, 0xeb) or 0x70 <= op < 0x80) or two and 0x80 <= op < 0x90
        if jump: key = ['j', (op & 15) if op not in (0xe8, 0xe9, 0xeb) else 'call' if op == 0xe8 else 'jmp']
        if mod and i < n:
            m = c[i]; i += 1; md, rg, rm = m >> 6, m >> 3 & 7, m & 7; grp = not two and op in _GROUP or two and op in (0xba, 0x71, 0x72, 0x73, 0x18, 0xae)
            if grp: key.append(rg)
            else: regs.append(rg)
            if md == 3:
                key.append('r'); regs.append(rm)
            else:
                key.append('m'); base = rm; idx = None; d = {0: 0, 1: 1, 2: 4}[md]
                if rm == 4 and i < n:
                    sb = c[i]; i += 1; base = sb & 7; idx = sb >> 3 & 7; idx = None if idx == 4 else idx; key.append(sb >> 6 if idx is not None else 's')
                    if base == 5 and md == 0: base = None; d = 4
                elif rm == 5 and md == 0: base = None; d = 4
                if key[-1] == 's' and base == 4: key.pop()
                dv = 0 if not d or i + d > n else u(c, 'b' if d == 1 else 'i', i)[0]
                if i in mask: dv = 'link'
                i += d
                if base == 4: stack = dv
                else: nums.append(dv); regs.append(base)
                if idx is not None: regs.append(idx)
            if not two and op in (0xf6, 0xf7) and rg < 2: im = 1 if op == 0xf6 else 2 if b'\x66' in pre else 4
        elif not two and (0x40 <= op < 0x60 or 0x90 < op < 0x98 or 0xb0 <= op < 0xc0): regs.append(op & 7); key[2] = op & 0xf8
        elif two and 0xc8 <= op: regs.append(op & 7); key[2] = 0xc8
        if im:
            if not jump: nums.append('link' if i in mask else bytes(c[i:i + im]).rstrip(b'\0') if im != 4 or not mod else u(c, 'i', i)[0] if i + 4 <= n else 0)
            i += im
        if not two and op in (0x83, 0x81): key[2] = 0x81; nums[-1:] = [u(c, 'b', i - 1)[0] if op == 0x83 and i <= n else nums[-1] if nums else 0]
        out.append((tuple(map(str, key)), tuple(regs), stack, tuple(nums), s))
    return out

# ---- the function in its file
_TOK = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|[{}();]|\n[ \t]*#(?:[^\n\\]|\\\n|\\.)*|[A-Za-z_]\w*', re.S)
def definitions(t):
    """[(start, body, end, name)] of the functions a text defines at its outer level (extern "C" { } and the like are looked into)"""
    out = []; d = 0; par = 0; start = 0; name = None; cand = None; st = []; prev = ''
    for m in _TOK.finditer(t):
        k = m[0]
        if k[0] in '/"\'' and len(k) > 1 or k[0] == '\n': 
            if d == 0 and k[0] != '"' and par == 0 and cand is None and k[0] != '\n': pass
            continue
        if d == 0:
            if k == '(':
                if par == 0 and prev and cand is None: cand = prev
                par += 1
            elif k == ')': par -= 1
            elif k == '{' and par == 0:
                pre = t[start:m.start()]
                if re.search(r'extern\s+"C"\s*$', pre): start = m.end(); cand = None; prev = ''; continue
                d = 1; body = m.start(); fn = cand if cand and re.search(r'\)\s*(const\s*)?$', re.sub(r'//[^\n]*|/\*.*?\*/', '', pre, flags=re.S)) else None
            elif k == '}': start = m.end(); cand = None
            elif k == ';' and par == 0: start = m.end(); cand = None
            elif re.match(r'\w', k): prev = k
        else:
            if k == '{': d += 1
            elif k == '}':
                d -= 1
                if d == 0:
                    if fn: out.append((start, body, m.end(), fn)); start = m.end(); cand = None
    return out
class Case:
    def __init__(self, src, fn, text=None):
        self.path = pathlib.Path(src).resolve(); self.rel = self.path.relative_to(R); self.fn = fn; self.text = text if text is not None else self.path.read_text(errors='surrogateescape'); self.sfx = self.path.suffix
        m = re.search(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?(?<![\w:~])' + re.escape(fn) + r'\s*\(', self.text)
        if not m: sys.exit(f'{src}: no function {fn} with a line // XBOX 0x...')
        self.addr = int(m[1], 16); self.start = self.text.rindex('\n', 0, m.end()) + 1; self.game = game(self.addr); f = re.search(r'^// FLAGS (.*)', self.text, re.M); self.flags = f[1].split() if f else []
        D = definitions(self.text); me = [d for d in D if d[1] > self.start and d[3] == fn.split('::')[-1]]
        if not me: sys.exit(f'{fn}: its text was not understood')
        self.body, self.end = me[0][1], me[0][2]; self.func = self.text[self.start:self.end]; self.defs = D; self.gins = {}
        self.pre, self.post = self.text[:self.start], self.text[self.end:]; self.short = False
    def reduce(self):
        """leave out what the function does not use, if its bytes stay the same"""
        full = self.pre + self.func + self.post; base = self.build([full])[0]
        if base[0] is None: sys.exit('the file itself does not build:\n' + base[1][-1500:])
        need = set(); todo = [self.func]; byname = {}
        for d in self.defs: byname.setdefault(d[3], []).append(d)
        while todo:
            for w in set(re.findall(r'[A-Za-z_]\w*', todo.pop())):
                if w in byname and w not in need: need.add(w); todo += [self.text[d[0]:d[2]] for d in byname[w]]
        def drop(lo, hi):
            out = []; at = lo
            for s, b, e, n in self.defs:
                if s >= lo and e <= hi and n not in need: out.append(self.text[at:b].rstrip() + (' { return 0; }' if re.search(r'\bstatic\b', self.text[s:b]) else ';')); at = e
            return ''.join(out) + self.text[at:hi]
        a, z = drop(0, self.start), drop(self.end, len(self.text))
        if self.sfx == '.c':
            for p, q in ((a, z), (self.pre, z)):
                r = self.build([p + self.func + q])[0]
                if r[0] is not None and r == base: self.pre, self.post, self.short = p, q, True; break
        return base
    def make(self, func): return self.pre + func + self.post
    def _batch(self, a):
        d, items = a; d.mkdir(parents=True, exist_ok=True); names = []
        for n, t in items: (d / f'{n}{self.sfx}').write_text(t, errors='surrogateescape'); names.append(str((d / f'{n}{self.sfx}').relative_to(R)))
        inc = [f'/I{(self.path.parent).relative_to(R)}'] if re.search(r'#include "(?!\w+\.h")', self.text) or self.sfx == '.cpp' else []
        def cl(ns): return subprocess.run(['nice', '-n', '10', str(W), CL, '/nologo', '/c', *FLAGS, *self.flags, '/Ixbox/include', *inc, '/Itoolchain/msvc7.1/Include', '/Itoolchain/msvc7.0/Include', f'/Fo{d.relative_to(R)}/', *ns], cwd=R, capture_output=True, text=True, errors='replace')
        try: log = cl(names).stdout
        except Exception as e: log = str(e)
        out = {}
        for n, _ in items:
            o = d / f'{n}.obj'; r = (None, log)
            if o.exists():
                try: r = funcs(o, self.fn).get(self.fn, (None, 'the function is not in the object'))
                except Exception as e: r = (None, str(e))
            if r[0] is not None: r = (r[0], tuple(r[1]))
            out[n] = r
        shutil.rmtree(d, ignore_errors=True); return out
    def build(self, texts, size=24):
        """[(code, links) or (None, log)] for whole texts of the file"""
        t = tmp(); it = list(enumerate(texts)); Case.n = getattr(Case, 'n', 0) + 1; jobs = [(t / f'{Case.n}-{k}', it[k:k + size]) for k in range(0, len(it), size)]; out = {}
        if len(jobs) == 1: out = self._batch(jobs[0])
        else:
            with cf.ThreadPoolExecutor(JOBS) as ex:
                for r in ex.map(self._batch, jobs): out.update(r)
        return [out[n] for n in range(len(texts))]
    def bytes(self, r):
        """differing bytes as the judge counts them, + 1 when the game's function goes on"""
        c, rel = r; mask = {i for x in rel for i in range(x[0], x[0] + 4)}; g = X.rd(self.addr, len(c)); d = sum(1 for i in range(len(c)) if i not in mask and (i >= len(g) or c[i] != g[i])); e = self.addr + len(c)
        return d + (e < 0x172250 and X.rd(e, -e % 16).strip(b'\x90') != b'' and X.rd(e, -e % 16).strip(b'\xcc') != b'')
    _f = {}
    def score(self, r):
        """(far, bytes)"""
        c, rel = r; h = hashlib.sha1(c + repr([x[0] for x in rel]).encode()).digest()
        if h not in self._f:
            mask = {x[0] for x in rel}; g = bytearray(self.game); k = hash(tuple(sorted(mask)))
            A = cut(c, mask); B = self.gins.get('g')
            if B is None: B = self.gins['g'] = cut(bytes(g))
            # the game's links are told by ours: where ours has a link in the same instruction, the number is not compared
            A = [(*x[:2], None if x[2] == 'link' else x[2], tuple(None if y == 'link' else y for y in x[3]), x[4]) for x in A]
            self._f[h] = (self._far(A, B), self.bytes(r))
        return self._f[h]
    @staticmethod
    def _far(A, B):
        a = [x[0] for x in A]; b = [x[0] for x in B]; n = 0
        for t, i, j, k, l in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
            if t != 'equal': n += 10 * max(j - i, l - k) + 2 * min(j - i, l - k); continue
            for p, q in zip(A[i:j], B[k:l]):
                n += sum(x != y for x, y in zip(p[1], q[1])) + abs(len(p[1]) - len(q[1])) + (p[2] != q[2]) + 2 * sum(x is not None and x != y for x, y in zip(p[3], q[3]))
        return n
    def whole(self, func):
        """the function's score inside the whole file, nothing left out"""
        r = self.build([self.text[:self.start] + func + self.text[self.end:]])[0]
        return self.score(r) if r[0] is not None else None
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
