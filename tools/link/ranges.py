"""How far can an instruction of the game reach? An analysis of the machine code of one function at a time, used by room_reach.py.

It follows every register and every place on the stack through the function and says for each access to memory, each call and each address
that is stored somewhere, which numbers the address can be. What it knows of a number:
  (sym, mul, lo, hi)     mul * sym + something from lo to hi; sym None: just the number
  a sym is something not known: a parameter ('arg', k), a register at the start ('in', reg), what an instruction read ('ld', address), a
  place that changes in a loop ('phi', address of the loop, place), two ways that meet ('join', address, place)
  each sym has limits, which comparisons (cmp, test, dec + jump) make narrower on the way they allow
Loops: a place that goes up or down by a fixed step in each round is found by itself; the number of rounds follows from any of the loop's
comparisons (T below), and then the limits of all such places follow: so a pointer that walks beside a counter gets its end too.
It begins with "anything" at every loop and only gets narrower (ROUNDS passes), so every pass alone is right.
What it does not see, and says so (a limit of INF): addresses read from memory, limits that come from data.
Assumed: no overflow of 32 bits; a called function keeps ebx, esi, edi, ebp; a write through an unknown pointer does not hit the function's own
saved numbers on the stack."""
import re, bisect, math
INF = 1 << 40
R32 = 'eax ecx edx ebx esp ebp esi edi'.split()
PART = {}
for i, r in enumerate('a c d b'.split()):
    f = R32[i]; PART[r + 'l'] = (f, 8, 0); PART[r + 'h'] = (f, 8, 8); PART[r + 'x'] = (f, 16, 0)
for r in 'esp ebp esi edi'.split(): PART[r[1:]] = (r, 16, 0)
WIDTH = {'byte': 1, 'word': 2, 'dword': 4, 'qword': 8, 'tbyte': 10, 'xmmword': 16, 'mmword': 8}
ROUNDS = 6
num = lambda n: (None, 0, n, n)
TOP = (None, 0, -INF, INF)
rxmem = re.compile(r'(?:(\w+) ptr )?(?:(\w\w):)?\[([^\]]*)\]')

def parse_op(t):
    """'reg' name | 'imm' number | 'mem' (width, segment, {reg: factor}, displacement) | 'other'"""
    t = t.strip()
    if t in R32: return ('reg', t)
    if t in PART: return ('part', t)
    m = rxmem.search(t)
    if m:
        regs = {}; disp = 0
        for sg, x in re.findall(r'([+-]?)\s*([\w*]+)', m[3]):
            q = x.split('*')
            if len(q) == 2: k, r = (int(q[0], 0), q[1]) if q[0][:1].isdigit() else (int(q[1], 0), q[0]); regs[r] = regs.get(r, 0) + k
            elif x in R32: regs[x] = regs.get(x, 0) + 1
            elif x in ('eiz', 'riz'): pass
            else: disp += -int(x, 0) if sg == '-' else int(x, 0)
        return ('mem', WIDTH.get(m[1], 0), m[2], tuple(regs.items()), signed(disp))
    m = re.match(r'-?(0x[0-9a-f]+|\d+)$', t)
    if m: return ('imm', signed(int(t, 0) if not t.startswith('-') else -int(t[1:], 0)))
    return ('other', t)

def split_ops(o):
    o = re.sub(r'<[^>]*>', '', o).split('#')[0]; out = []; d = 0; cur = ''
    for c in o:
        if c == '[': d += 1
        if c == ']': d -= 1
        if c == ',' and not d: out.append(cur); cur = ''
        else: cur += c
    if cur.strip(): out.append(cur)
    return [parse_op(x) for x in out]

def signed(v):
    v &= 0xffffffff
    return v - (1 << 32) if v >> 31 else v

class State:
    __slots__ = 'reg slot rng ne flags pushes'.split()
    def __init__(s): s.reg = {}; s.slot = {}; s.rng = {}; s.ne = {}; s.flags = None; s.pushes = 0
    def copy(s):
        t = State(); t.reg = dict(s.reg); t.slot = dict(s.slot); t.rng = dict(s.rng); t.ne = dict(s.ne); t.flags = s.flags; t.pushes = s.pushes; return t

class Fn:
    """ins: [(address, name, operands as text)]; exe32(a): the four bytes at a, for tables of jumps; pops(target or None, text): how many
    bytes the called function takes off the stack, or None; memory: {address: (lowest, highest)} for numbers in memory whose every value is known; answers: {function: (lowest, highest)} for what a called function gives back"""
    def __init__(s, start, end, ins, exe32, pops, memory={}, answers={}):
        s.memory = memory; s.answers = answers; s.start = start; s.end = end; s.exe32 = exe32; s.pops = pops; s.deflim = {}; s.expand = {}; s.grid = {}
        s.ins = [(a, m, split_ops(o), o) for a, m, o in ins]; s.at = {q[0]: i for i, q in enumerate(s.ins)}
        s.blocks()

    # ---- blocks and loops
    def blocks(s):
        n = len(s.ins); lead = {0}; succ = {}
        for i, (a, m, ops, o) in enumerate(s.ins):
            if m[0] == 'j' or m.startswith('loop'):
                t = s.jumps(i); succ[i] = t
                for x in t: lead.add(x)
                if i + 1 < n: lead.add(i + 1)
            elif m in ('ret', 'retf', 'int3', 'ud2') and i + 1 < n: lead.add(i + 1)
        L = sorted(lead); s.B = {}; s.lead = L
        for k, b in enumerate(L):
            e = L[k + 1] if k + 1 < len(L) else n; a, m, ops, o = s.ins[e - 1]; last = e - 1
            if m == 'jmp': out = [(x, None) for x in succ[last]]
            elif m[0] == 'j' or m.startswith('loop'): out = [(x, m) for x in succ[last]] + ([(e, 'not ' + m)] if e < n else [])
            elif m in ('ret', 'retf', 'int3', 'ud2'): out = []
            else: out = [(e, None)] if e < n else []
            s.B[b] = (e, out)
        # reverse postorder and back edges, from the start
        seen = {}; order = []; st = [(0, iter(s.B[0][1]))]; seen[0] = 1; back = set()
        while st:
            b, it = st[-1]
            for t, c in it:
                if t not in seen: seen[t] = 1; st.append((t, iter(s.B[t][1]))); break
                if seen[t] == 1: back.add((b, t))
            else: seen[b] = 2; order.append(b); st.pop()
        s.order = order[::-1]; s.back = back; s.heads = {t for b, t in back}; pred = {}
        for b in s.order:
            for t, c in s.B[b][1]: pred.setdefault(t, set()).add(b)
        s.body = {}
        for b, h in back:
            L = s.body.setdefault(h, {h}); w = [b]
            while w:
                x = w.pop()
                if x not in L: L.add(x); w += pred.get(x, ())
        s.pred = pred

    def jumps(s, i):
        a, m, ops, o = s.ins[i]
        t = re.match(r'\s*(0x[0-9a-f]+)', o)
        if t: v = int(t[1], 16); return [s.at[v]] if v in s.at else []
        out = []
        if ops and ops[0][0] == 'mem' and ops[0][4] >= s.start:
            x = ops[0][4]
            while s.start <= (s.exe32(x) or 0) < s.end and s.exe32(x) in s.at:
                out.append(s.at[s.exe32(x)]); x += 4
                if x >= s.start + (1 << 20): break
        return sorted(set(out))

    # ---- numbers
    def lim(s, st, y):
        d = s.deflim.get(y, (-INF, INF)); r = st.rng.get(y, d); lo, hi = max(d[0], r[0]), min(d[1], r[1]); g = s.grid.get(y)
        if g:                                   # it goes in fixed steps from a known start: only those numbers are possible
            if hi < INF: hi = g[0] + (hi - g[0]) // g[1] * g[1]
            if lo > -INF: lo = g[0] - (g[0] - lo) // g[1] * g[1]
        return lo, hi
    def iv(s, st, v):
        if v[0] is None: return v[2], v[3]
        lo, hi = s.lim(st, v[0]); m = v[1]; a, b = (m * lo, m * hi) if m > 0 else (m * hi, m * lo)
        return max(-INF, a + v[2]), min(INF, b + v[3])
    def plain(s, st, v):
        lo, hi = s.iv(st, v); return (None, 0, lo, hi)
    def add(s, st, a, b, k=1):
        if k == -1:
            if a[0] is not None and a[0] == b[0] and a[1] == b[1]: return (None, 0, a[2] - b[3], a[3] - b[2])
            b = (b[0], -b[1], -b[3], -b[2])
        if a[0] is None: a, b = b, a
        if b[0] is None: return (a[0], a[1], max(-INF, a[2] + b[2]), min(INF, a[3] + b[3]))
        if a[0] == b[0]: return s.norm((a[0], a[1] + b[1], a[2] + b[2], a[3] + b[3]))
        ia, ib = s.iv(st, a), s.iv(st, b)           # two unknowns: keep the one with fewer limits, put the other in as a number
        if s.final and min(ia[1] - ia[0], ib[1] - ib[0]) >= INF: s.events += [(s.now, 'fold', s.unfold(x), (-INF, INF), None) for x in (a, b)]
        if ia[1] - ia[0] >= ib[1] - ib[0]: return (a[0], a[1], max(-INF, a[2] + ib[0]), min(INF, a[3] + ib[1]))
        return (b[0], b[1], max(-INF, b[2] + ia[0]), min(INF, b[3] + ia[1]))
    def norm(s, v): return (None, 0, v[2], v[3]) if v[1] == 0 else v
    def mul(s, v, k):
        if k == 0: return num(0)
        a, b = sorted((v[2] * k, v[3] * k)); return (v[0], v[1] * k, max(-INF, a), min(INF, b))
    def fresh(s, st, kind, a, lo=-INF, hi=INF, extra=None):
        y = (kind, a) if extra is None else (kind, a, extra); s.deflim[y] = (lo, hi)
        st.rng.pop(y, None); st.ne.pop(y, None); return (y, 1, 0, 0)

    # ---- comparisons
    def refine(s, st, a, op, b):
        """make the limits narrower: a op b holds. False: impossible"""
        ia, ib = s.iv(st, a), s.iv(st, b)
        if op in ('b', 'be', 'a', 'ae'):
            if op in ('b', 'be'):
                if ib[0] >= 0 and ib[1] < INF: s.bound(st, a, 0, ib[1] - (op == 'b')); ia = s.iv(st, a)
                if ia[0] >= 0 and ib[0] >= 0: s.bound(st, b, ia[0] + (op == 'b'), INF)
            else:
                if ia[0] >= 0 and ib[0] >= 0: s.bound(st, a, ib[0] + (op == 'a'), INF)
                if ia[0] >= 0 and ia[1] < INF: s.bound(st, b, 0, ia[1] - (op == 'a'))
        elif op in ('l', 'le'): s.bound(st, a, -INF, ib[1] - (op == 'l')); s.bound(st, b, ia[0] + (op == 'l'), INF)
        elif op in ('g', 'ge'): s.bound(st, a, ib[0] + (op == 'g'), INF); s.bound(st, b, -INF, ia[1] - (op == 'g'))
        elif op == 'e': s.bound(st, a, *ib); s.bound(st, b, *ia)
        elif op == 'ne':
            for x, i in ((a, ib), (b, ia)):
                if i[0] == i[1] and x[2] == x[3]:
                    if x[0] is None:
                        if x[2] == i[0]: return False
                    elif (i[0] - x[2]) % x[1] == 0:
                        e = (i[0] - x[2]) // x[1]; st.ne[x[0]] = st.ne.get(x[0], frozenset()) | {e}; lo, hi = s.lim(st, x[0])
                        if lo == e: lo += 1
                        if hi == e: hi -= 1
                        st.rng[x[0]] = (lo, hi)
        for x in (a, b):
            if x[0] is not None:
                lo, hi = s.lim(st, x[0])
                if lo > hi: return False
            else:
                lo, hi = x[2], x[3]
        ia, ib = s.iv(st, a), s.iv(st, b)
        if op == 'l' and ia[0] >= ib[1] or op == 'le' and ia[0] > ib[1] or op == 'g' and ia[1] <= ib[0] or op == 'ge' and ia[1] < ib[0]: return False
        if op == 'e' and (ia[0] > ib[1] or ib[0] > ia[1]): return False
        return True
    def bound(s, st, v, lo, hi):
        if v[0] is None: return
        m = v[1]; l0, h0 = s.lim(st, v[0])
        if hi < INF:
            q = hi - v[2]
            if m > 0: h0 = min(h0, q // m)
            else: l0 = max(l0, -(q // -m))
        if lo > -INF:
            q = lo - v[3]
            if m > 0: l0 = max(l0, -(-q // m))
            else: h0 = min(h0, -q // -m)
        st.rng[v[0]] = (l0, h0)

    # ---- one instruction
    def addr(s, st, op):
        v = num(op[4])
        for r, k in op[3]: v = s.add(st, v, s.mul(st.reg.get(r, TOP), k)) if r in R32 else TOP
        return v
    def slot_of(s, v): return v[2] if v[0] == ('esp0',) and v[1] == 1 and v[2] == v[3] else None
    def load(s, st, i, op, width, ext=None):
        a = s.addr(st, op); s.event(st, i, 'read', a, width)
        k = s.slot_of(a)
        if k is not None and width == 4 and k in st.slot: return st.slot[k]
        lo, hi = (-INF, INF) if width >= 4 else (0, (1 << 8 * width) - 1) if ext != 'sx' else (-(1 << 8 * width - 1), (1 << 8 * width - 1) - 1)
        if a[0] is None and a[2] == a[3] and width == 4 and a[2] in s.memory:
            lo, hi = s.memory[a[2]]
            if lo == hi: return num(lo)
        v = s.fresh(st, 'ld', s.ins[i][0], lo, hi)
        if k is not None and width == 4: st.slot[k] = v
        return v
    def store(s, st, i, op, v, width):
        a = s.addr(st, op); s.event(st, i, 'write', a, width); k = s.slot_of(a)
        if k is not None:
            for q in list(st.slot):
                if k - 4 < q < k + max(width, 1): del st.slot[q]
            if width == 4 and v is not None: st.slot[k] = v
            elif v is not None: s.event(st, i, 'stored', v, a)
        else:
            if a[0] == ('esp0',):                      # somewhere on the stack: forget what stood there
                for q in list(st.slot):
                    if a[2] - 3 <= q < a[3] + width: del st.slot[q]
            if v is not None: s.event(st, i, 'stored', v, a)
    def get(s, st, i, op, ext=None):
        k = op[0]
        if k == 'reg': return st.reg.get(op[1], TOP)
        if k == 'imm': return num(op[1])
        if k == 'mem': return s.load(st, i, op, op[1] or 4, ext)
        if k == 'part':
            r, w, sh = PART[op[1]]; v = st.reg.get(r, TOP); lo, hi = s.iv(st, v)
            if sh == 0 and ext != 'sx' and lo >= 0 and hi < 1 << w: return v
            if sh == 0 and ext == 'sx' and lo >= -(1 << w - 1) and hi < 1 << w - 1: return v
            return s.fresh(st, 'part', s.ins[i][0], *((0, (1 << w) - 1) if ext != 'sx' else (-(1 << w - 1), (1 << w - 1) - 1)))
        return TOP
    def put(s, st, i, op, v):
        k = op[0]
        if k == 'reg': st.reg[op[1]] = v
        elif k == 'mem': s.store(st, i, op, v, op[1] or 4)
        elif k == 'part':
            r, w, sh = PART[op[1]]; old = s.iv(st, st.reg.get(r, TOP)); new = s.iv(st, v)
            if sh == 0 and old[0] >= 0 and old[1] < 1 << w and new[0] >= 0 and new[1] < 1 << w: st.reg[r] = v
            elif old[0] >= 0 and old[1] < 1 << 16: st.reg[r] = s.fresh(st, 'mix', s.ins[i][0], 0, 65535)
            else: st.reg[r] = s.fresh(st, 'mix', s.ins[i][0])
    def event(s, st, i, kind, v, more=None):
        if s.final: s.events.append((s.ins[i][0], kind, s.unfold(v), s.iv(st, v), more))

    def step(s, st, i):
        a, m, ops, o = s.ins[i]; F = None; keep = False; s.now = a
        E = lambda: s.fresh(st, 'op', a)
        if m == 'mov':
            v = s.get(st, i, ops[1]); keep = True
            if ops[0][0] in ('reg', 'part', 'mem'): s.put(st, i, ops[0], v)
        elif m in ('movzx', 'movsx'): s.put(st, i, ops[0], s.get(st, i, ops[1], 'sx' if m == 'movsx' else None)); keep = True
        elif m == 'lea':
            st.reg[ops[0][1]] = v = s.addr(st, ops[1]) if ops[0][0] == 'reg' else TOP; keep = True
            if v[0] == ('esp0',) and ops[0][1] != 'esp': s.escaped.add(v[2])
        elif m in ('add', 'sub'):
            x, y = s.get(st, i, ops[0]), s.get(st, i, ops[1]); v = s.add(st, x, y, -1 if m == 'sub' else 1)
            if m == 'sub' and ops[0] == ops[1]: v = num(0)
            if m == 'add' and y[0] is None and y[2] == y[3] and y[2] > 0x7fffffff: v = s.add(st, x, num(signed(y[2])))
            s.put(st, i, ops[0], v); F = ('cmp', x, y) if m == 'sub' else ('res', v)
            if ops[0] == ('reg', 'esp') and y[0] is None and m == 'add': st.pushes = 0
        elif m in ('inc', 'dec'):
            v = s.add(st, s.get(st, i, ops[0]), num(1 if m == 'inc' else -1)); s.put(st, i, ops[0], v); F = ('res', v)
        elif m == 'neg': v = s.mul(s.get(st, i, ops[0]), -1); s.put(st, i, ops[0], v); F = ('res', v)
        elif m == 'imul':
            if len(ops) == 1: s.get(st, i, ops[0]); st.reg['eax'] = E(); st.reg['edx'] = s.fresh(st, 'op2', a)
            else:
                x, y = s.get(st, i, ops[-2]), s.get(st, i, ops[-1])
                if x[0] is None and x[2] == x[3]: x, y = y, x
                if y[0] is None and y[2] == y[3]: v = s.mul(x, y[2])
                else:
                    p, q = s.iv(st, x), s.iv(st, y); c = [u * w for u in p for w in q]; v = s.fresh(st, 'op', a, max(-INF, min(c)), min(INF, max(c)))
                s.put(st, i, ops[0], v)
        elif m in ('shl', 'sal'):
            k = ops[1][1] & 31 if len(ops) > 1 and ops[1][0] == 'imm' else 1 if len(ops) == 1 else None; x = s.get(st, i, ops[0])
            v = s.mul(x, 1 << k) if k is not None else E(); s.put(st, i, ops[0], v); F = ('res', v)
        elif m in ('shr', 'sar'):
            k = ops[1][1] & 31 if len(ops) > 1 and ops[1][0] == 'imm' else 1 if len(ops) == 1 else None; x = s.get(st, i, ops[0]); lo, hi = s.iv(st, x)
            if k is None: v = E()
            elif m == 'sar' or lo >= 0: v = s.fresh(st, 'op', a, lo >> k if lo > -INF else -INF, hi >> k if hi < INF else INF)
            else: v = s.fresh(st, 'op', a, 0, (1 << 32 - k) - 1)
            s.put(st, i, ops[0], v); F = ('res', v)
        elif m == 'and':
            x, y = s.get(st, i, ops[0]), s.get(st, i, ops[1]); p, q = s.iv(st, x), s.iv(st, y); v = None
            if ops[0] == ('reg', 'esp'): v = x        # the frame begins at most 15 bytes lower; its places are counted as if it did not
            elif q[0] == q[1] and p[0] == p[1]: v = num(p[0] & q[0])
            elif q[0] == q[1] and q[0] < 0 and x[2] == x[3]:       # and x, -16: down to a line; limits stay
                k = -q[0]; v = s.fresh(st, 'op', a, max(-INF, p[0] - k + 1) if p[0] < 0 else max(0, p[0] - k + 1), p[1])
            elif q[0] >= 0: v = s.fresh(st, 'op', a, 0, min(q[1], p[1]) if p[0] >= 0 else q[1])
            elif p[0] >= 0: v = s.fresh(st, 'op', a, 0, p[1])
            else: v = E()
            s.put(st, i, ops[0], v); F = ('res', v)
        elif m in ('or', 'xor'):
            if m == 'xor' and ops[0] == ops[1]: v = num(0); s.put(st, i, ops[0], v)
            else:
                x, y = s.get(st, i, ops[0]), s.get(st, i, ops[1]); p, q = s.iv(st, x), s.iv(st, y)
                if m == 'or' and q == (-1, -1): v = num(-1)
                elif p[0] >= 0 and q[0] >= 0 and max(p[1], q[1]) < INF: v = s.fresh(st, 'op', a, 0, (1 << max(p[1], q[1]).bit_length()) - 1)
                else: v = E()
                s.put(st, i, ops[0], v)
            F = ('res', v)
        elif m == 'not': s.put(st, i, ops[0], s.add(st, s.mul(s.get(st, i, ops[0]), -1), num(-1)))
        elif m == 'cmp': F = ('cmp', s.get(st, i, ops[0]), s.get(st, i, ops[1]))
        elif m == 'test':
            x = s.get(st, i, ops[0]); y = s.get(st, i, ops[1]) if ops[1] != ops[0] else x; F = ('res', x) if ops[0] == ops[1] else None
        elif m == 'push':
            v = s.get(st, i, ops[0]) if ops and ops[0][0] != 'other' else TOP; e = s.add(st, st.reg['esp'], num(-4)); st.reg['esp'] = e; k = s.slot_of(e); keep = True
            if not (v[0] and v[0][0] == 'in' and v[1:] == (1, 0, 0) and (v[0][1] in ('ebx', 'esi', 'edi', 'ebp') or i < 4)): st.pushes += 1      # not the registers saved at the start
            if k is not None: st.slot[k] = v
        elif m == 'pop':
            e = st.reg['esp']; k = s.slot_of(e); v = st.slot.get(k, TOP) if k is not None else TOP; st.reg['esp'] = s.add(st, e, num(4)); st.pushes = max(0, st.pushes - 1); keep = True
            if ops and ops[0][0] == 'reg': st.reg[ops[0][1]] = v if v != TOP else s.fresh(st, 'pop', a)
        elif m == 'leave':
            e = st.reg['ebp']; k = s.slot_of(e); st.reg['esp'] = s.add(st, e, num(4)); st.reg['ebp'] = st.slot.get(k, TOP) if k is not None else TOP
        elif m == 'xchg' and len(ops) == 2 and ops[0][0] == 'reg' and ops[1][0] == 'reg':
            st.reg[ops[0][1]], st.reg[ops[1][1]] = st.reg.get(ops[1][1], TOP), st.reg.get(ops[0][1], TOP)
        elif m == 'cdq': st.reg['edx'] = s.fresh(st, 'op', a) if s.iv(st, st.reg['eax'])[0] < 0 else num(0)
        elif m in ('idiv', 'div'):
            d = s.get(st, i, ops[0]); lo, hi = s.iv(st, d); x = s.iv(st, st.reg['eax'])
            if lo == hi and 0 < lo:
                st.reg['eax'] = s.fresh(st, 'op', a, x[0] // lo if 0 <= x[0] else -(-x[0] // lo) if x[0] > -INF else -INF, x[1] // lo if x[1] < INF else INF) if m == 'idiv' or x[0] >= 0 else s.fresh(st, 'op', a, 0, (1 << 32) // lo)
                st.reg['edx'] = s.fresh(st, 'op2', a, 0 if x[0] >= 0 or m == 'div' else 1 - lo, lo - 1)
            else: st.reg['eax'] = E(); st.reg['edx'] = s.fresh(st, 'op2', a)
        elif m == 'mul': s.get(st, i, ops[0]); st.reg['eax'] = E(); st.reg['edx'] = s.fresh(st, 'op2', a)
        elif m in ('sbb', 'adc'):
            if ops[0] == ops[1] and m == 'sbb': v = s.fresh(st, 'op', a, -1, 0)
            else: s.get(st, i, ops[0]); s.get(st, i, ops[1]); v = E()
            s.put(st, i, ops[0], v)
        elif m.startswith('set'): s.put(st, i, ops[0], s.fresh(st, 'op', a, 0, 1)); keep = True
        elif m.startswith('cmov'): s.put(st, i, ops[0], E()); keep = True
        elif m == 'call':
            keep = True; s.call(st, i, ops, o); st.flags = None; return
        elif m in ('rep', 'repe', 'repne', 'repz', 'repnz') or m.startswith(('stos', 'movs', 'lods', 'scas', 'cmps')) and m not in ('movss', 'movsd') or m == 'movsd' and 'es:' in o:
            s.string(st, i, m, o)
        elif m == 'jmp':                        # out of the function: a call whose return is this function's own
            keep = True; t = re.match(r'\s*(0x[0-9a-f]+)', o); tgt = int(t[1], 16) if t else None
            if tgt in s.at or ops and ops[0][0] == 'mem' and s.jumps(i): pass
            elif s.final:
                if ops and ops[0][0] == 'mem':
                    v = s.addr(st, ops[0]); tgt = ('import', v[2]) if v[0] is None and v[2] == v[3] else None
                e = s.slot_of(st.reg['esp']); args = [((st.slot[e + 4 * k], s.iv(st, st.slot[e + 4 * k])) if e + 4 * k in st.slot else None) for k in range(1, 25)] if e is not None else []
                s.events.append((a, 'call', tgt, args, {r: (st.reg[r], s.iv(st, st.reg[r])) for r in R32 if r != 'esp' and r in st.reg}))
                if st.reg['esp'] != (('esp0',), 1, 0, 0): s.balance = False
        elif m == 'fnstsw': st.reg['eax'] = E() if ops and ops[0] == ('part', 'ax') else st.reg['eax']
        elif m in ('cpuid', 'rdtsc'):
            for r in ('eax', 'ecx', 'edx', 'ebx'): st.reg[r] = s.fresh(st, 'op', a, extra=r)
        elif m in ('shld', 'shrd', 'bswap', 'bsf', 'bsr', 'rol', 'ror', 'rcl', 'rcr', 'xadd', 'cmpxchg', 'bts', 'btr', 'movd', 'movmskps', 'cvttss2si', 'cvtss2si', 'pextrw') or m in ('cbw', 'cwde', 'lahf', 'cwd'):
            for q in ops[1:]:
                if q[0] == 'mem': s.load(st, i, q, q[1] or 4)
            if m == 'cwde' or m == 'cbw' or m == 'lahf': st.reg['eax'] = E()
            elif ops:
                if ops[0][0] == 'reg': st.reg[ops[0][1]] = E()
                elif ops[0][0] == 'mem': s.store(st, i, ops[0], None, ops[0][1] or 4)
        else:                                   # floating point, MMX: only the memory they touch
            if m == 'xchg':
                for q in ops:
                    if q[0] == 'reg': st.reg[q[1]] = s.fresh(st, 'op', a, extra=q[1])
                    elif q[0] == 'part': st.reg[PART[q[1]][0]] = s.fresh(st, 'op', a, extra=q[1])
            for n, q in enumerate(ops):
                if q[0] != 'mem':
                    if q[0] == 'reg' and n == 0 and not m.startswith(('f', 'p', 'j', 'loop', 'nop', 'int', 'ret', 'wait')): st.reg[q[1]] = E()
                    continue
                w = q[1] or 4; wr = m in ('fst', 'fstp', 'fistp', 'fist', 'fnstcw', 'fstcw', 'fisttp', 'stmxcsr', 'fnstenv', 'fnsave') or n == 0 and len(ops) > 1
                if wr: s.store(st, i, q, None, w)
                elif m not in ('nop',): s.event(st, i, 'read', s.addr(st, q), w)
            keep = True
        if F: st.flags = F
        elif not keep: st.flags = None

    def string(s, st, i, m, o):
        a = s.ins[i][0]; rep = m.startswith('rep'); t = o if rep else m + ' ' + o; w = 4 if re.search(r'\w{4}d\b', t.split()[0]) else 2 if re.search(r'\w{4}w\b', t.split()[0]) else 1
        c = st.reg['ecx'] if rep else num(1); n = s.iv(st, c); op = t.split()[0]; eq = op.startswith(('scas', 'cmps')) and rep
        tot = (0, INF) if n[0] < 0 or n[1] >= INF else (max(0, n[0]) * w, n[1] * w if n[1] < INF else INF)
        for r, what in (('edi', 'write' if op.startswith(('stos', 'movs')) else 'read'), ('esi', 'read')):
            if r == 'edi' and op.startswith('lods') or r == 'esi' and op.startswith(('stos', 'scas')): continue
            v = st.reg.get(r, TOP)
            if s.final:
                lo, hi = s.iv(st, v); exact = c[0] is None and c[2] == c[3]; s.events.append((a, what, v, (lo, hi), max(0, tot[1]) if tot[1] < INF else INF))
                k = s.slot_of(v)
            if what == 'write':
                k = s.slot_of(v)
                if k is not None:
                    for q in list(st.slot):
                        if k <= q and (tot[1] >= INF or q < k + tot[1]): del st.slot[q]
            st.reg[r] = s.add(st, v, num(tot[0]) if tot[0] == tot[1] else (None, 0, 0 if eq else tot[0], tot[1]))
        if rep: st.reg['ecx'] = num(0) if not eq else s.fresh(st, 'op2', a, -INF, max(n[1], 0))
        if op.startswith('lods'): st.reg['eax'] = s.fresh(st, 'op', a)
        if eq and n == (-1, -1): st.reg['ecx'] = s.fresh(st, 'op2', a, -INF, -2)

    def call(s, st, i, ops, o):
        a = s.ins[i][0]; t = re.match(r'\s*(0x[0-9a-f]+)', o); tgt = int(t[1], 16) if t else None
        if ops and ops[0][0] == 'mem':
            v = s.addr(st, ops[0]); s.event(st, i, 'read', v, 4)
            if v[0] is None and v[2] == v[3]: tgt = ('import', v[2])
        if s.final:
            e = s.slot_of(st.reg['esp']); args = []
            if e is not None:
                for k in range(24):
                    if e + 4 * k not in st.slot or e + 4 * k >= 0: args.append(None)
                    else: v = st.slot[e + 4 * k]; args.append((v, s.iv(st, v)))
            regs = {r: (st.reg[r], s.iv(st, st.reg[r])) for r in R32 if r != 'esp' and r in st.reg}
            if s.pops(tgt, a) is None: args = args[:st.pushes]       # not known who is called: it gets no more than was pushed since the last call
            s.events.append((a, 'call', tgt, args, regs))
        p = s.pops(tgt, a)
        if p == 'chkstk':
            n = s.iv(st, st.reg['eax'])
            if n[0] == n[1]: st.reg['esp'] = s.add(st, st.reg['esp'], num(-n[0])); return
            p = 0
        if p is None:                            # not known: a call through a pointer. If "add esp" follows, the caller takes its arguments back;
            p = 4 * st.pushes                    # if not, it is a function of Windows or of an object, which takes what was pushed since the last call
            for a2, m2, ops2, o2 in s.ins[i + 1:i + 9]:
                if m2 == 'add' and ops2[0] == ('reg', 'esp'): p = 0 if ops2[1][1] == p else p; break
                if m2 in ('push', 'call', 'ret', 'pop', 'leave') or m2[0] == 'j': break
        e = st.reg['esp']; k0 = s.slot_of(e); st.pushes = 0
        if p: st.reg['esp'] = s.add(st, e, num(p))
        if k0 is not None:       # what the called function may have changed: its arguments, and variables whose address was given away
            low = min(s.given) if s.given else None
            for q in list(st.slot):
                if q < k0 + p or low is not None and low <= q and (q < 0 or low > 0): del st.slot[q]
        for r in ('eax', 'ecx', 'edx'): st.reg[r] = s.fresh(st, 'call', a, extra=r)
        if tgt in s.answers:
            lo, hi = s.answers[tgt]; st.reg['eax'] = num(lo) if lo == hi else s.fresh(st, 'call', a, lo, hi, 'eax')

    # ---- a pass over the function
    def meet(s, b, L):
        """the states that come to block b, as one"""
        if len(L) == 1: return L[0].copy()
        t = State(); t.pushes = min(x.pushes for x in L); t.flags = L[0].flags if all(x.flags == L[0].flags for x in L) else None
        ks = set(L[0].rng)
        for x in L[1:]: ks &= set(x.rng)
        for y in ks: q = [s.lim(x, y) for x in L]; t.rng[y] = (min(z[0] for z in q), max(z[1] for z in q))
        for y in set.intersection(*(set(x.ne) for x in L)):
            e = frozenset.intersection(*(x.ne[y] for x in L))
            if e: t.ne[y] = e
        for what in ('reg', 'slot'):
            D = [getattr(x, what) for x in L]; out = getattr(t, what)
            for k in D[0]:
                if not all(k in d for d in D): continue
                v = D[0][k]
                for x, d in list(zip(L, D))[1:]:
                    w = d[k]
                    if w == v: continue
                    if w[0] is not None and w[0] == v[0] and w[1] == v[1]: v = (v[0], v[1], min(v[2], w[2]), max(v[3], w[3])); continue
                    q = [s.iv(z, e[k]) for z, e in zip(L, D)]; v = s.fresh(t, 'join', b, extra=k); t.rng[v[0]] = (min(z[0] for z in q), max(z[1] for z in q)); break
                out[k] = v
        return t

    def go(s, known={}):
        """run the passes; returns the events of the last one. known: {parameter's number: (lowest, highest)} for one certain call"""
        first = State()
        for r in R32: first.reg[r] = (('in', r), 1, 0, 0) if r not in known else (None, 0, *known[r])
        first.reg['esp'] = (('esp0',), 1, 0, 0)
        for k in range(1, 25): first.slot[4 * k] = (('arg', k), 1, 0, 0) if k not in known else (None, 0, *known[k])
        s.info = {}; s.given = {k for k in range(-1 << 14, 100, 4)}; s.balance = True; s.final = False; rounds = ROUNDS if s.heads else 2
        for turn in range(rounds):
            s.final = turn == rounds - 1; s.balance = True; s.events = []; s.escaped = set(); IN = {}; OUT = {}; new = {}
            for b in s.order:
                e, outs = s.B[b]; come = [OUT[p, b, k] for p in s.pred.get(b, ()) if (p, b) not in s.back for k in range(9) if (p, b, k) in OUT]
                if b == 0: come.append(first)
                if not come: continue
                st = s.meet(b, come)
                if b in s.heads: IN[b] = st.copy(); s.head(b, st)
                for i in range(b, e): s.step(st, i)
                if s.ins[e - 1][1] == 'ret':
                    if st.reg['esp'] != (('esp0',), 1, 0, 0): s.balance = False
                    s.now = s.ins[e - 1][0]; s.event(st, e - 1, 'returned', st.reg['eax'])
                last = s.ins[e - 1]; only = None
                if last[1] == 'jmp' and len(outs) > 1:         # a table of jumps: only the entries that the number can choose
                    lo, hi = s.iv(st, s.addr(st, last[2][0]))
                    if hi - lo < 4096: only = {s.at.get(s.exe32(x)) for x in range(lo, hi + 1, 4)}
                for t, c in outs:
                    if only is not None and t not in only: continue
                    x = st.copy()
                    if c and not s.edge(x, c): continue
                    k = 0
                    while (b, t, k) in OUT: k += 1
                    OUT[b, t, k] = x
            for h in s.heads:
                if h in IN: new[h] = s.learn(h, IN[h], [OUT[p, h, k] for p, q in s.back if q == h for k in range(9) if (p, h, k) in OUT])
            s.info = new; s.given = s.escaped
        return s.events

    NEG = {'e': 'ne', 'ne': 'e', 'l': 'ge', 'ge': 'l', 'le': 'g', 'g': 'le', 'b': 'ae', 'ae': 'b', 'be': 'a', 'a': 'be', 's': 'ns', 'ns': 's'}
    def edge(s, st, c):
        n = c.startswith('not '); j = c[4:] if n else c; k = j[1:]
        if k not in s.NEG or st.flags is None: return True
        if n: k = s.NEG[k]
        if st.flags[0] == 'cmp':
            if k in ('s', 'ns'): return True
            return s.refine(st, st.flags[1], k, st.flags[2])
        if k in ('b', 'ae', 'be', 'a'): return True
        return s.refine(st, st.flags[1], {'s': 'l', 'ns': 'ge'}.get(k, k), num(0))

    def head(s, h, st):
        """a loop begins: every place that changes in it is a sym of its own, with the limits learned in the pass before"""
        I = s.info.get(h); at = s.ins[h][0]
        for what in ('reg', 'slot'):
            D = getattr(st, what)
            for k in list(D):
                y = ('phi', at, k); E = D[k]
                if I is None: q = None
                else: q = I.get(k, 'gone')
                if q == 'same': continue
                if q == 'gone' and what == 'slot': del D[k]; continue
                s.expand.pop(y, None); st.ne.pop(y, None); s.grid.pop(y, None)
                if q is None or q == 'gone': st.rng[y] = (-INF, INF)
                else:
                    st.rng[y] = q[0]
                    if len(q) > 2 and q[2]: s.grid[y] = q[2]
                    if q[1] is not None and E[0] is not None: s.expand[y] = (E[0], E[1], E[2] + q[1][0], E[3] + q[1][1])
                D[k] = (y, 1, 0, 0)
        st.flags = None

    def unfold(s, v, want=None):
        """a place that changes in a loop, told from what it was before the loop"""
        for n in range(8):
            if v[0] is None or v[0] == want or v[0] not in s.expand: break
            e = s.expand[v[0]]; p, q = sorted((e[2] * v[1], e[3] * v[1])); v = (e[0], e[1] * v[1], max(-INF, v[2] + p), min(INF, v[3] + q))
        return v

    def outside(s, y, h):
        """was the unknown y made outside the loop h (then it is the same in every round)?"""
        if y is None or y[0] in ('arg', 'in', 'esp0'): return True
        i = s.at.get(y[1]) if y[0] != 'join' else y[1]
        return i is not None and s.lead[bisect.bisect_right(s.lead, i) - 1] not in s.body[h]

    def steps_in(s, h, r, iE):
        """a register that goes on by fixed numbers, but not in every round: the largest number that divides them all"""
        g = 0
        if r not in R32: return None
        for b in s.body[h]:
            for a, m, ops, o in s.ins[b:s.B[b][0]]:
                if m == 'call' and r in ('eax', 'ecx', 'edx'): return None
                if m in ('add', 'sub') and ops[0] == ('reg', r) and ops[1][0] == 'imm': g = math.gcd(g, ops[1][1])
                elif m in ('inc', 'dec') and ops[0] == ('reg', r): g = 1
                elif ops and ops[0][0] in ('reg', 'part') and (ops[0][1] == r or PART.get(ops[0][1], ('',))[0] == r) and m not in ('cmp', 'test', 'push'): return None
                elif m in ('xchg', 'cdq', 'idiv', 'div', 'mul', 'imul', 'rep', 'repne', 'repe', 'leave', 'cpuid') and r in o + 'eax edx ecx esi edi': return None
        return (iE[0], g) if g > 1 else None

    def learn(s, h, ent, backs):
        """how each place changes in one round of the loop h, and in how many rounds at most (T)"""
        at = s.ins[h][0]; res = {}; steps = {}; T = INF
        if not backs: return {k: 'same' for D in (ent.reg, ent.slot) for k in D}
        for D, what in ((ent.reg, 'reg'), (ent.slot, 'slot')):
            for k, E in D.items():
                y = ('phi', at, k); vals = []
                for x in backs:
                    d = getattr(x, what)
                    if k not in d: vals = None; break
                    v = d[k]
                    if v != (y, 1, 0, 0) and v[0] != y:
                        w = s.unfold(v, y)
                        if w[0] == y and w[1] == 1: v = w
                    vals.append((v, x))
                if vals is None: res[k] = 'gone'; continue
                if all(v == (y, 1, 0, 0) or v == E and s.outside(E[0], h) for v, x in vals): res[k] = 'same'; continue
                if all(v == E for v, x in vals) and E[0] is None and E[2] == E[3]: res[k] = 'same'; continue
                iE = s.iv(ent, E)
                if all(v[0] == y and v[1] == 1 for v, x in vals):
                    c1, c2 = min(v[2] for v, x in vals), max(v[3] for v, x in vals); steps[k] = (c1, c2, iE)
                    hs = [s.lim(x, y) for v, x in vals]
                    if c1 > 0 and iE[0] > -INF:
                        top = max(q[1] for q in hs)
                        if top < INF: T = min(T, max(0, (top - iE[0]) // c1 + 1) if top >= iE[0] else 0)
                    if c2 < 0 and iE[1] < INF:
                        bot = min(q[0] for q in hs)
                        if bot > -INF: T = min(T, max(0, (iE[1] - bot) // -c2 + 1) if bot <= iE[1] else 0)
                    if c1 == c2 != 0 and iE[0] == iE[1]:
                        ex = [x.ne.get(y, frozenset()) for v, x in vals]; both = frozenset.intersection(*ex)
                        n = [(e - iE[0]) // c1 for e in both if (e - iE[0]) % c1 == 0 and (e - iE[0]) // c1 >= 0]
                        if n: T = min(T, min(n))
                    if c1 == c2 == -1 and iE[1] < INF and iE[0] >= 1:           # n rounds, n not known but limited, down to 0
                        if all(0 in {e - 1 for e in x.ne.get(y, ())} for v, x in vals): T = min(T, iE[1] - 1)
                    res[k] = None
                else:
                    q = [s.iv(x, v) if v[0] != y else None for v, x in vals]; o = [z for z in q if z]
                    selfs = [v for v, x in vals if v[0] == y]
                    if any(v[1] != 1 for v in selfs): res[k] = ((-INF, INF), None); continue
                    lo, hi = min([iE[0]] + [z[0] for z in o]), max([iE[1]] + [z[1] for z in o])
                    for v, x in vals:
                        if v[0] == y:
                            l0, h0 = s.lim(x, y)
                            if v[3] > 0: hi = max(hi, h0 + v[3]) if h0 < INF else INF
                            if v[2] < 0: lo = min(lo, l0 + v[2]) if l0 > -INF else -INF
                    res[k] = ((lo, hi), None)
        for k, (c1, c2, iE) in steps.items():
            y = ('phi', at, k); up = 0 if c2 <= 0 else INF if T >= INF else T * c2; dn = 0 if c1 >= 0 else -INF if T >= INF else T * c1
            lo, hi = max(-INF, iE[0] + dn), min(INF, iE[1] + up)
            D = 'reg' if k in R32 else 'slot'; hs = [s.lim(x, y) for x in backs]
            if c2 > 0: hi = min(hi, max(iE[1], max(q[1] for q in hs) + c2))
            if c1 < 0: lo = max(lo, min(iE[0], min(q[0] for q in hs) + c1))
            res[k] = ((lo, hi), (max(-INF, dn), min(INF, up)), (iE[0], abs(c1)) if c1 == c2 != 0 and iE[0] == iE[1] else s.steps_in(h, k, iE) if iE[0] == iE[1] else None)
        s.trips = getattr(s, 'trips', {}); s.trips[at] = T
        return res
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
