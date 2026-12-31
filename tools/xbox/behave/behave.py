"""Behaviour tests: runs the Xbox program's own function and our compiled one on the same inputs in a processor emulator and compares what comes out: the
result, the registers a caller relies on, the state of the x87 stack, every byte of the program's memory and of the heap, and every call into
Microsoft's library (and into the game functions a test answers itself) with its arguments, in order.
Usage: toolchain/unicorn-venv/bin/python -I tools/xbox/behave/behave.py [options] [function ...]
  without names   every test of cases.py
  --cases N       that many inputs for each function instead of the test's own number        --seed N    other random inputs (7)
  --cw 27f        the x87 control word(s), hexadecimal, with commas (27f,37f,7f: 53, 64 and 24 bits of precision; 27f is what the program sets at its start)
  --changes       change our function on purpose in every way listed under `changes` below, one at a time, and count how many are noticed
  --source FILE   take our function from this source file (a changed copy) and not from xbox/src
  --twin          run the original against a copy of itself: must always be SAME (a test of the tool and of the inputs)
  --show          only print the two functions' instructions side by side, with the addresses of both
  -v              every differing case, and the changes nobody noticed
  --tsv FILE      write the table there
Verdicts: SAME on n inputs, with the part of the original's instructions they ran and the conditional jumps that went both ways;
DIFFERENT with the first input that shows it (the inputs go from simple to large); NOT TESTABLE with the reason.
Exit status: 0 all SAME, 1 something else. The addresses of variables come from tools/xbox/places.tsv, a list in the project."""
import sys, re, struct, random, pathlib, argparse, collections, time, bisect
H = pathlib.Path(__file__).resolve().parent; sys.path.insert(0, str(H))
from machine import *
import ours
from ours import R, NoAddress
from known import only_xbox
import importlib.util
def _tool(name):      # tools/xbox/dis.py: loaded by its path, as Python has a module of that name, and with an argument, as it prints its help without one
    q = importlib.util.spec_from_file_location('xbox_' + name, R / f'tools/xbox/{name}.py'); v = importlib.util.module_from_spec(q); old = sys.argv; sys.argv = ['x', 'x']
    try: q.loader.exec_module(v)
    finally: sys.argv = old
    return v
dis = _tool('dis').dis

# ---------------------------------------------------------------- code
class Code:
    """the instructions of one function that can be reached from its start: jumps are followed, switch tables read; .end is behind the last instruction, .size with the tables"""
    def __init__(s, read, base, limit=0x6000):
        b = read(base, limit); s.base = base; at = {}; todo = [base]; seen = set(); size = 0
        def sweep(a):
            for q, t in dis(b[a - base:], a): L.append((q, t))
        L = []; sweep(base); L.sort(); L.append((base + limit, ''))
        for i, (q, t) in enumerate(L[:-1]): at[q] = (t, L[i + 1][0] - q)
        while todo:
            a = todo.pop()
            while a not in seen:
                if a not in at:      # the straight reading lost its step (a table between the code): read again from here
                    L = []; sweep(a); at.update({q: (t, L[i + 1][0] - q) for i, (q, t) in enumerate(L[:-1]) if q not in at})
                    if a not in at: break
                seen.add(a); t, l = at[a]; m = re.match(r'j\w+ (0x[0-9a-f]+)$', t)
                if m and base <= int(m[1], 16) < base + limit and (int(m[1], 16) - base < 0x5f00): todo.append(int(m[1], 16))
                m = re.match(r'jmp dword ptr \[4\*\w+ \+ (0x[0-9a-f]+)\]', t)
                if m:
                    o = int(m[1], 16) - base
                    while o + 4 <= len(b) and base <= u32(b, o) < int(m[1], 16) and o < limit: todo.append(u32(b, o)); o += 4
                    size = max(size, o + 0x100)
                if re.match(r'(jmp|ret|int3)', t): break
                a += l
        s.ins = sorted((a, *at[a]) for a in seen); s.end = max(a + l for a, t, l in s.ins); s.size = max(s.end - base, size); s.b = b[:s.size]
    def reached(s, cov, edges):
        """-> (instructions run, all; conditional jumps that went both ways, all)"""
        hit = set()
        for a, n in cov.items():
            for q, t, l in s.ins[bisect.bisect_left(s.ins, (a,)):]:
                if q >= a + n: break
                hit.add(q)
        ends = collections.defaultdict(set)
        for f, to in edges:
            if f: ends[f + cov.get(f, 0)].add(to)
        both = jumps = 0; one = []
        for a, t, l in s.ins:
            m = re.match(r'j(?!mp)\w+ (0x[0-9a-f]+)', t)
            if m:
                jumps += 1; w = {int(m[1], 16), a + l} & ends[a + l]; both += len(w) == 2
                if len(w) == 1: one.append(a)
        return len(hit), len(s.ins), both, jumps, [a for a, t, l in s.ins if a not in hit], one

# ---------------------------------------------------------------- tests
SPECS = collections.OrderedDict()
class Spec:
    """One test. setup(c) lays out memory (c.m), and gives the arguments (c.args), registers (c.regs) and answers (c.answers) for case c.i; c.r is that case's random generator.
    kinds: the parameters as in machine.Stop (from the source's // XBOX line when None; `this` as {'ecx'} by setup); ret: what the result is: i eax, b al, s ax, f st0, v none, q edx:eax.
    stops: {game function: kinds or (kinds, result) or None}: these are answered by the test, all other game functions run. n: number of cases"""
    def __init__(s, name, file, setup, n=1000, kinds=None, ret=None, stops=None, addr=None, note='', give=None, watch_out=''):
        s.name, s.file, s.setup, s.n, s.kinds, s.ret, s.stops, s.addr, s.note, s.give = name, 'xbox/src/' + file, setup, n, kinds, ret, stops or {}, addr, note, give or {}; s.fn = name.split(' (')[0]      # 'function (what this second test of it leaves out)'
def test(name, file, **k):
    def d(f): SPECS[name] = Spec(name, file, f, **k); return f
    return d
def again(name, of, change, **k):
    """a second test of a function: the first one's inputs, after which change(c) takes something out of them"""
    o = SPECS[of]
    def setup(c): o.setup(c); change(c)
    SPECS[name] = Spec(name, o.file[len('xbox/src/'):], setup, k.pop('n', o.n), o.kinds, o.ret, o.stops, o.addr, **k); SPECS[name].give = o.give
class Case:
    def __init__(s, m, seed, i): s.m, s.i, s.r = m, i, random.Random(seed * 1000003 + i); s.args = []; s.regs = {}; s.answers = {}; s.heap = HEAP
    def new(s, n, al=16):
        """room on the heap, filled with junk: a store that is left out must show, so what the function writes to never holds the right value before"""
        a = (s.heap + al - 1) // al * al; s.heap = a + n; s.junk(a, n); return a
    def call(s, name, *args, file=None):
        """lets one of the game's own functions prepare something (a constructor); both sides get the same"""
        r = s.m.call(A(name, file), b''.join(struct.pack('<f', v) if isinstance(v, float) else struct.pack('<I', v & 0xffffffff) for v in args))
        if r.end != 'returned': raise SystemExit(f'the test calls {name}, and it does not return: {r.end}')
        return r.regs['eax']
    def junk(s, a, n): s.m.w(a, s.r.getrandbits(8 * n).to_bytes(n, 'little'))
    def floats(s, a, n, lo=-1000.0, hi=1000.0): s.m.wf(a, *(s.r.uniform(lo, hi) for _ in range(n)))
    def pick(s, *v): return s.r.choice(v)
    def near(s, *v):
        """a value on a border, or the next float below or above it"""
        x = s.r.choice(v); k = s.r.randrange(3); return x if k == 0 or x == 0 else i2f(f2i(x) + (1 if k == 1 else -1))
    def d3d(s): """junk in the library's tables of states, which the game writes itself"""; s.junk(0x18fd28, 0x208 + 0xa8 * 4)
def A(name, file=None):
    """the address of a variable or function; file: for one the file keeps to itself"""
    N = ours.names(); f = 'xbox/src/' + file if file else ''
    for v in (N['syms'].get(f'{f} {name}') if file else None, (N['lines'].get(f, {}).get(name) or [None])[0], N['glob'].get(name), N['syms'].get(name)):
        if v is not None: return v
    if file:      # a variable at which nothing that matches points: by its place in the file's block
        if f not in _link: _link[f] = ours.Linker(None, ours.compile_file(R / f), f)
        for y in _link[f].o.symbols:
            if y and y.sec > 0 and y.type != 0x20 and ours.base_name(y.name) == name and _link[f].block(y.sec, y.value) is not None: return _link[f].block(y.sec, y.value) + y.value
    raise NoAddress(f'no address is known for {name}')
_link = {}
class Off:
    """numbers of the source, asked of the compiler when they are first needed: O = Off(file, name='offsetof(T, field)', ...); O.name"""
    def __init__(self_, file, inc=(), **want): self_.__dict__.update(_file=file, _want=want, _inc=inc, _got=None)
    def __getattr__(s, n):
        if s._got is None: s.__dict__['_got'] = ours.offsets('xbox/src/' + s._file, s._want, s._inc)
        return s._got[n]
def pack(kinds, args):
    out = b''; k = re.findall(r'[a-zP]\d*', kinds)
    if len(k) != len(args): raise SystemExit(f'the test gives {len(args)} arguments for {kinds}')
    for c, v in zip(k, args):
        out += v if isinstance(v, bytes) else struct.pack('<f', v) if c == 'f' else struct.pack('<Q', v & (1 << 64) - 1) if c == 'q' else struct.pack('<d', v) if c == 'd' else struct.pack('<I', v & 0xffffffff)
    return out

LIBFIX = {      # library functions whose pointers lead to more, or less, than 16 bytes
    'QueryPerformanceCounter': 'o', 'QueryPerformanceFrequency': 'o', 'IDirectSoundBuffer_GetStatus': 'po', 'D3DTexture_LockRect': 'pioPi', 'D3DTexture_GetLevelDesc': 'pio', 'D3DXMatrixTranspose': 'op64', 'XGSetIndexBufferHeader': 'iiiip12i', 'XGSetVertexBufferHeader': 'iiiip12i',
    'D3DDevice_SetVertexShaderConstant1': '<i>p16', 'D3DDevice_SetVertexShaderConstant4': '<i>p64'}
def deep_bins(m, raw, regs):
    v = u32(raw, 4); n, p = struct.unpack('<2I', m.r(v, 8)); return [u32(raw), n, m.r(p, 8 * min(n, 32)).hex()]
def deep_up(m, raw, regs): t, n, p, z = struct.unpack('<4I', raw); return [t, n, z, m.r(p, min(n, 5000) * z).hex()]
def deep_iup(m, raw, regs): t, n, ip, p, z = struct.unpack('<5I', raw); return [t, n, ip, z, p if not STACK <= p < STACK + STACK_SIZE else 'stack']
def deep_const(m, raw, regs): n = u32(raw); return [regs['ecx'], n, m.r(regs['edx'], 4 * min(n, 400)).hex()]
DEEP = {'IDirectSoundBuffer_SetMixBins': deep_bins, 'IDirectSoundBuffer_SetMixBinVolumes': deep_bins, 'IDirectSoundStream_SetMixBinVolumes': deep_bins,
        'D3DDevice_DrawVerticesUP': deep_up, 'D3DDevice_DrawIndexedVerticesUP': deep_iup, 'D3DDevice_SetVertexShaderConstantNotInline': deep_const}

class Bench:
    """one function in one machine: the original, ours, the stops, the counters"""
    def __init__(s, spec, cw=0x27f, source=None, twin=False):
        s.spec = spec; m = s.m = Machine(cw); m.twin = twin; N = ours.names(); L = N['lines'].get(spec.file, {}).get(spec.fn)
        s.addr = spec.addr or (L and L[0])
        if not s.addr: raise NoAddress('no // XBOX line gives its place')
        s.kinds = spec.kinds if spec.kinds is not None else ours.kinds_of(L[3]); q = L[2] if L else ''
        s.ret = spec.ret or ('f' if re.search(r'\bfloat\b', q) and '*' not in q else 'v' if re.search(r'\bvoid\b', q) and '*' not in q else 'q' if re.search(r'\b[us]64\b', q) else 'i')
        for a, (n, k, r, pop) in ours.library().items():
            st = m.stops[a] = Stop(n, LIBFIX.get(n, k), r, pop)
            if a < 0x17f160: m.patch(a, b'\xf4')      # system functions behind the game's code in .text (clock, files, memory): they would ask the kernel or the processor's own clock
            if n in DEEP: st.read = DEEP[n]; st.nargs = sum(st.size(q) for q in st.kinds if not q[0])
        s.stopped = []; s.left = 0
        for n, k in spec.stops.items():
            a = n if isinstance(n, int) else (N['lines'].get(spec.file, {}).get(n) or [None])[0] or N['glob'].get(n) or N['syms'].get(n)
            if a is None: raise NoAddress(f'no address is known for {n}, which the test answers')
            line = next((N['lines'][f][q] for f, q in N['at'].get(a, []) if q == n), None)
            if callable(k): st = k(n)
            else:
                if k is None: k = ours.kinds_of(line[3])
                if isinstance(k, str): q = line[2] if line else ''; k = (k, 'v' if re.search(r'\bvoid\b', q) and '*' not in q else 'f' if re.search(r'\bfloat\b', q) and '*' not in q else 'i')
                st = Stop(str(n), *k)
            m.patch(a, b'\xf4'); m.stops[a] = st; s.stopped.append(str(n))
        s.orig = Code(m.r, s.addr); size = s.orig.size
        if twin:      # the original against a moved copy of itself: calls and jumps out of it are set right, everything else is the same
            code = bytearray(s.orig.b); at = 0x04000000; s.link = None
            for a, t, l in s.orig.ins:
                h = re.match(r'(?:call|j\w+) (0x[0-9a-f]+)$', t)
                if h and not s.addr <= int(h[1], 16) < s.addr + size and l >= 5: struct.pack_into('<i', code, a - s.addr + l - 4, int(h[1], 16) - (at + a - s.addr + l))
            for o in range(len(code) - 3):      # switch tables and their use
                v = u32(code, o)
                if s.addr <= v < s.addr + size and (o >= s.orig.end - s.addr or any(a <= s.addr + o < a + l and '[' in t for a, t, l in s.orig.ins)): struct.pack_into('<I', code, o, v - s.addr + at)
            m.w(at, bytes(code)); s.at, n = at, size
        else:
            obj = ours.compile_file(source or R / spec.file, R / spec.file); s.link = ours.Linker(m, obj, spec.file, give=spec.give); s.link.orig = s.orig.b
            s.at, n = s.link.load(spec.fn)
        m.flush(); s.ours = Code(m.r, s.at, n + 0x20); n = s.ours.size
        m.count('original', s.addr, s.addr + size); m.count('ours', s.at, s.at + n)
    def go(s, seed, i, which):
        """one case on one side -> (Result, changed pages)"""
        m = s.m; m.fill = (0xcd, 0x3f)[i % 2]; m.reset(getattr(s, 'dirty', None)); m.side = which; c = Case(m, seed, i); s.spec.setup(c)
        m.side = which; r = m.call(s.addr if which == 'original' else s.at, pack(s.kinds, c.args), c.regs, c.answers, getattr(s, 'limit', None)); d = m.delta(); s.dirty = d; s.case = c
        return r, d
    def compare(s, a, da, b, db):
        """-> list of what differs between two runs; empty: nothing. An input on which neither comes to its end (made-up input leads both into a crash, often each in its own way) says
        nothing about them: it is no difference, and run() counts it as unusable. When one ends and the other does not, that is a difference"""
        L = []
        if 'returned' not in (a.end, b.end): return []
        if a.end != b.end: return [f'the original: {a.end}; ours: {b.end}']
        if a.end != 'returned': return []
        g = lambda r: dict(i=r.regs['eax'], b=r.regs['eax'] & 0xff, s=r.regs['eax'] & 0xffff, q=(r.regs['edx'], r.regs['eax']), f=r.st0, x=r.xmm0, v=None)[s.ret]
        if g(a) != g(b): L.append(f'result {show(g(a), s.ret)}, ours {show(g(b), s.ret)}')
        for k in ('ebx', 'esi', 'edi', 'ebp'):
            if a.regs[k] != b.regs[k]: L.append(f'{k} on return {a.regs[k]:#x}, ours {b.regs[k]:#x}')
        if a.popped != b.popped: L.append(f'bytes taken off the stack {a.popped}, ours {b.popped}')
        if a.fpu != b.fpu: L.append(f'x87 registers in use on return {a.fpu}, ours {b.fpu}')
        if a.log != b.log:
            i = next((i for i, (p, q) in enumerate(zip(a.log, b.log)) if p != q), min(len(a.log), len(b.log)))
            t = lambda l: str(l[i])[:300] if i < len(l) else 'no more calls'
            L.append(f'call {i + 1} of {len(a.log)} (ours {len(b.log)}): {t(a.log)}, ours {t(b.log)}')
        if da != db:
            for p in sorted(set(da) | set(db)):
                x, y = (d.get(p) or s.base_page(p) for d in (da, db)); o = 0
                while o < 0x1000 and len(L) < 12:
                    if x[o:o + 4] != y[o:o + 4]:
                        v, w = u32(x, o), u32(y, o)
                        if s.addr < v <= s.addr + s.orig.size and s.at < w <= s.at + s.ours.size: s.left += 1; o += 4; continue      # a return address in each: what a called function found in a local it never set
                        L.append(f'memory {p + o:#x} {name_at(p + o)}: {num(v)}, ours {num(w)}')
                    o += 4
        return L
    def base_page(s, a): b = s.m.base['img' if a < STACK else 'heap']; return bytes(b.view[a - b.at:a - b.at + 0x1000])
def num(v): f = i2f(v); return f'{v:#x}' + (f' ({f:.9g})' if v and 1e-12 < abs(f) < 1e12 else '')
def show(v, ret): return f80(v) if ret == 'f' and v is not None else num(v) if isinstance(v, int) else str(v)
def f80(v):
    m, e = v; e &= 0xffff; return f'{(-1 if e >> 15 else 1) * m * 2.0 ** ((e & 0x7fff) - 16383 - 63):.17g}' if e & 0x7fff != 0x7fff and (e & 0x7fff) > 15400 else f'{e:04x}:{m:016x}'
_at = []
def name_at(a):
    if a >= HEAP: return f'heap+{a - HEAP:#x}'
    if not _at:
        N = ours.names(); d = {v: k for k, v in {**N['syms'], **N['glob']}.items()}; _at.extend(sorted(d.items()))
    i = bisect.bisect_right(_at, (a, '\xff')) - 1; return f'{_at[i][1].split(" ")[-1]}+{a - _at[i][0]:#x}' if i >= 0 else '?'

def changes(bench):
    """ways to spoil our function on purpose, one at a time: [(kind, address, what, [(address, bytes)])]"""
    m = bench.m; C = bench.ours; out = []; real = {a: (nm, to) for a, t, to, nm, fn in bench.link.sites if t == 6 and '__real@' in nm}; sites = {a + k for a, *_ in bench.link.sites for k in range(4)}
    for a, t, l in C.ins:
        b = m.r(a, l); op = t.split()[0]
        j = b[0] if 0x70 <= b[0] < 0x80 else b[1] if b[0] == 0xf and l > 1 and 0x80 <= b[1] < 0x90 else None
        if j is not None:
            p = a if l == 2 else a + 1; out.append(('jump turned round', a, t, [(p, bytes([j ^ 1]))]))
            edge = {0x7c: 0x7e, 0x7e: 0x7c, 0x7d: 0x7f, 0x7f: 0x7d, 0x72: 0x76, 0x76: 0x72, 0x73: 0x77, 0x77: 0x73}.get(j if l == 2 else j - 0x10)
            if edge: out.append(('comparison moved by its border (< for <=)', a, t, [(p, bytes([edge if l == 2 else edge + 0x10]))]))
        elif re.match(r'(mov|movss|movsd|movlps|movhps|movaps|movups|movq|fst)\b.* ptr \[[^\]]*\],', t) or re.match(r'fst \w+ ptr', t): out.append(('store left out', a, t, [(a, b'\x90' * l)]))
        elif re.match(r'(fstp|fistp) \w+ ptr', t): out.append(('store left out', a, t, [(a, b'\xdd\xd8' + b'\x90' * (l - 2))]))
        if j is None and re.search(r', -?0x[0-9a-f]+$|^push -?0x[0-9a-f]+$|, -?\d+$|^push \d+$', t) and not re.match(r'\w+ esp,', t) and op not in ('ret',):
            for n in (4, 1):      # the number stands at the instruction's end
                h = re.search(r'(-?(?:0x)?[0-9a-f]+)$', t)[1]; v = int(h, 0) if '0x' in h else int(h)
                if l > n and int.from_bytes(b[-n:], 'little', signed=True) in (v, v - (1 << 32)) or l > n and n == 4 and u32(b, l - 4) == v & 0xffffffff:
                    if not any(a + l - n <= q < a + l for q in sites): out.append(('number changed by one', a, t, [(a + l - n, ((int.from_bytes(b[-n:], 'little') + 1) % (1 << 8 * n)).to_bytes(n, 'little'))]))
                    break
        for q in range(a, a + l):
            if q in real:
                nm, to = real[q]; h = bytes.fromhex(re.search(r'@([0-9a-f]+)$', nm)[1]); v = struct.unpack('>d' if len(h) == 8 else '>f', h)[0]; w = v * (1 + 2 ** -10) if v else 1e-3
                p = OURS + OURS_SIZE - 16; out.append(('float constant changed by a thousandth', a, f'{t} ({v:.7g})', [(p, struct.pack('<d' if len(h) == 8 else '<f', w)), (q, struct.pack('<I', p))]))
    return out

def run(spec, a, cw=0x27f, source=None, log=print):
    """-> dict with the verdict"""
    t0 = time.time(); out = dict(name=spec.name, addr=0, verdict='', n=0, detail='', cover='', cw=cw)
    out['addr'] = spec.addr or (ours.names()['lines'].get(spec.file, {}).get(spec.fn) or [0])[0]
    try: B = Bench(spec, cw, source, a.twin)
    except NoAddress as e: out.update(verdict='NOT TESTABLE', detail=str(e)); return out
    out['addr'] = B.addr; n = a.cases or spec.n; same = bad = slow = 0; firsts = []; ends = collections.Counter(); keep = []
    try:
        for i in range(n):
            r1, d1 = B.go(a.seed, i, 'original'); seen = sum(map(len, B.m.edges.values())); r2, d2 = B.go(a.seed, i, 'ours'); w = B.compare(r1, d1, r2, d2)
            if w: bad += 1; firsts.append((i, w)); (a.v and bad < 20) and log(f'   case {i}: ' + '\n      '.join(w))
            elif r1.end != 'returned': ends[r1.end.split(' at ')[0] + ('' if r1.end.split(' at ')[0] == r2.end.split(' at ')[0] else ', ours otherwise')] += 1
            else: same += 1
            if a.changes and not w and r1.end == 'returned' and (len(keep) < 40 or seen > getattr(run, 'seen', 0) or i % 5 == 0 or n < 1500) and len(keep) < 1200: keep.append((i, r1, d1)); run.seen = seen
            slow += 'did not end' in (r1.end, r2.end)
            if bad >= 200 or slow >= 3: break      # one that never ends costs the whole count of instructions each time
    except NoAddress as e: out.update(verdict='NOT TESTABLE', detail=str(e)); return out
    hit, all_, both, jumps, miss, one = B.orig.reached(B.m.cov['original'], B.m.edges['original'])
    out.update(n=same + bad, same=same, bad=bad, unusable=sum(ends.values()), ends=dict(ends), hit=hit, ins=all_, both=both, jumps=jumps, miss=miss, one=one, ran=dict(zip(('hit', 'ins'), B.ours.reached(B.m.cov['ours'], B.m.edges['ours'])[:2])), seconds=time.time() - t0, said=(B.link.said if B.link else []) + ([f'{B.left} words of memory hold a return address of the function itself on both sides (a called function copies a local it never set): not counted as different'] if B.left else []), stopped=B.stopped, how={k: len(set(v)) for k, v in B.link.how.items()} if B.link else {})
    out['verdict'] = 'DIFFERENT' if bad else 'SAME' if same else 'NOT TESTABLE'
    if bad: out['detail'] = f'case {firsts[0][0]}: ' + '; '.join(firsts[0][1][:4]); out['firsts'] = firsts
    elif not same: out['detail'] = 'no input brought the original to its end: ' + ', '.join(f'{k} ({v})' for k, v in ends.items())
    if a.changes and same and not bad: out['changes'] = spoil(B, a, keep, log)
    return out
def spoil(B, a, keep, log):
    L = changes(B); m = B.m; B.limit = 20_000_000; res = collections.OrderedDict(); un = []
    m.uncount(); order = list(keep)
    for kind, at, what, parts in L:
        old = [(q, m.r(q, len(d))) for q, d in parts]
        for q, d in parts: m.w(q, d)
        m.flush(); found = False
        for k, (i, r1, d1) in enumerate(order):
            r2, d2 = B.go(a.seed, i, 'ours')
            if r2.end != 'returned' or B.compare(r1, d1, r2, d2): found = True; order.insert(0, order.pop(k)); break
        for q, d in old: m.w(q, d)
        m.flush(); c = res.setdefault(kind, [0, 0]); c[0] += found; c[1] += 1
        if not found: un.append(f'{at - B.at:#x} {what}: {kind}')
    if a.v: log('   not noticed:\n      ' + '\n      '.join(un))
    return dict(kinds=res, found=sum(c[0] for c in res.values()), all=len(L), un=un)
def line(o):
    s = f'{o["verdict"]:12} {o["addr"]:#010x} {o["name"]}'
    if 'hit' in o:
        s += f': {o["n"]} inputs' + (f' ({o["bad"]} differ)' if o['bad'] else '') + f', {100 * o["hit"] // max(o["ins"], 1)}% of the instructions run ({o["hit"]} of {o["ins"]}), {o["both"]} of {o["jumps"]} jumps both ways' + (f'; {o["unusable"]} inputs more did not end on either side' if o['unusable'] else '')
        if 'changes' in o: s += f'; {o["changes"]["found"]} of {o["changes"]["all"]} changes made on purpose noticed'
    if o['detail']: s += '\n             ' + o['detail'][:1500]
    for q in o.get('said', []): s += '\n             note: ' + q
    return s
def main():
    ap = argparse.ArgumentParser(usage=__doc__); ap.add_argument('names', nargs='*'); ap.add_argument('--cases', type=int, default=0); ap.add_argument('--seed', type=int, default=7); ap.add_argument('--cw', default='27f'); ap.add_argument('--changes', action='store_true')
    ap.add_argument('--source'); ap.add_argument('--twin', action='store_true'); ap.add_argument('-v', action='store_true'); ap.add_argument('--tsv'); ap.add_argument('--show', action='store_true'); a = ap.parse_args()
    import cases; bad = 0; rows = []
    if a.show:
        import difflib
        for nm in a.names:
            f, _, fn = nm.partition(':'); s = SPECS.get(nm) or Spec(fn, f, None, kinds=''); s.stops = {}      # a test's name, or file:function
            B = Bench(s, source=a.source); P = [[re.sub(r'0x[0-9a-f]+', lambda h: h[0] if not c.base <= int(h[0], 16) < c.end else f'+{int(h[0], 16) - c.base:x}', re.sub('^', '', t)) for _, t, _ in c.ins] for c in (B.orig, B.ours)]
            print(f'{s.name}: the original {B.orig.end - B.orig.base} bytes, ours {B.ours.end - B.ours.base}; ' + ', '.join(f'{k} {len(set(v))}' for k, v in B.link.how.items()), *B.link.said, sep='\n')
            for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, *P, autojunk=False).get_opcodes():
                for k in range(max(i2 - i1, j2 - j1)): i, j = i1 + k, j1 + k; print(' !'[tag != 'equal'], f'{B.orig.ins[i][0]:x} {P[0][i]}'[:62].ljust(62) if i < i2 else ' ' * 62, f'{B.ours.ins[j][0] - B.ours.base:4x} {P[1][j]}'[:62] if j < j2 else '')
        return
    for nm in a.names or SPECS:
        if nm not in SPECS: sys.exit(f'there is no test for {nm}; there are: ' + ' '.join(SPECS))
        for cw in a.cw.split(','):
            o = run(SPECS[nm], a, int(cw, 16), a.source); rows.append(o); print((f'[{cw}] ' if ',' in a.cw else '') + line(o), flush=True); bad += o['verdict'] != 'SAME' or o.get('unusable', 0) > 0
            if a.v and 'hit' in o: print('   not reached: ' + ' '.join(f'{x:#x}' for x in o['miss'][:60]) + ('\n   one way only: ' + ' '.join(f'{x:#x}' for x in o['one'][:60])) + f'\n   {o["seconds"]:.1f} s; links: {o["how"]}; answered: {" ".join(o["stopped"])}')
    if a.tsv:
        with open(a.tsv, 'w') as f:
            f.write('verdict\taddress\tfunction\tcontrol word\tinputs\tdifferent\tinstructions run\tinstructions\tjumps both ways\tjumps\tchanges noticed\tchanges\tdetail\n')
            for o in rows: f.write('\t'.join(map(str, (o['verdict'], f'{o["addr"]:#010x}', o['name'], f'{o["cw"]:x}', o['n'], o.get('bad', ''), o.get('hit', ''), o.get('ins', ''), o.get('both', ''), o.get('jumps', ''), o.get('changes', {}).get('found', ''), o.get('changes', {}).get('all', ''), o['detail']))) + '\n')
    c = collections.Counter(o['verdict'] for o in rows); print(', '.join(f'{v} {k}' for k, v in c.items())); sys.exit(bool(bad))
if __name__ == '__main__':
    only_xbox(); sys.modules['behave'] = sys.modules['__main__']; main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
