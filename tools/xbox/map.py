"""Where is each function of the PC source in the Xbox program?
Gives every function that has a // PC line its place in the Xbox program, or says that it has none, and lists the Xbox functions that no PC
function claims. The sources are built as tools/xbox/find.py builds them (its settings are this tool's too).

How a place is found, in this order (the column `found_by` names it):
  one place              the function's bytes stand at exactly one place of the Xbox program (find.py), and that place fits the order
  one place, moved       the same, but the place does not fit the order of the functions around it (a function or file that moved)
  several places, order  the bytes stand at several places; exactly one of them lies between the neighbours' places
  order, instructions    between two functions already placed, ours and the Xbox program's beginnings are paired in order, by how alike their
                         instructions are (addresses and call targets made neutral)
  order alone            the same pairing, but the instructions are not alike: as many of ours as of theirs were left, so they are paired by
                         their order. THIS IS A GUESS until `confirmed_by` names something
  calls                  a function whose bytes are equal calls it there
  calls, shared place    the same, and another function stands there already: the Xbox program's linker made identical functions one, as
                         the PC's did (`notes` names the other one). Calls do not overrule a place the bytes alone gave, nor each other:
                         such a case is a clash (work/xbox/map-clashes.tsv), and there the calling function may differ from ours
What confirms a place (the column `confirmed_by`): bytes (the bytes are equal, links left open), instructions (likeness of 0.5 or more),
calls (a function whose bytes are equal calls it there). Empty: nothing does; the place is a guess.

Verdicts:
  EQUAL      the bytes are equal; bytes the linker fills in are left open. Switch tables lead to the same places. `notes` says when a
             constant (number or text) behind a link differs, or when a call leads elsewhere than the map says
  SAME       the same instructions in the same order; only numbers in them differ (offsets, sizes, constants, addresses)
  CLOSE      likeness of 0.5 or more (1 is the same; the share of instructions that pair up in order)
  DIFFERENT  less
  NO PLACE   no place was found. That is not yet "the Xbox program does not have it"
Likeness is measured on our build with this compiler and these settings, not on Konami's Xbox source: another setting alone changes it.

Where a function begins in the Xbox program: tools/xbox/starts.py, less the places that only a chance byte shows, plus the places where the
bytes of a PC function stand, plus functions nobody calls that follow another one without filler (see class Game).
Writes work/xbox/map.tsv, work/xbox/xbox-only.tsv (beginnings in the game's range that no PC function claims: with the PC functions placed
before and behind them), work/xbox/symbols.tsv (where functions without a // PC line and variables are, read from the links of functions
whose bytes are equal), work/xbox/map-clashes.tsv, work/xbox/call-differences.tsv (what the Xbox function calls and ours does not, and the
other way round, over the placed functions whose bytes are not equal) and work/xbox/map.settings (the settings, for tools/xbox/cmp.py).
Usage: python3 -I tools/xbox/map.py [--cl 7.1] [--flags "/O2 /arch:SSE"] [--align] [-v]
Exit status: 0 it ran; 2 something it needs is missing."""
import sys, re, os, struct, subprocess, pathlib, argparse, collections, bisect, difflib, tempfile, statistics
R = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(R / 'tools/xbox')); sys.path.insert(0, str(R / 'tools/link'))
ap = argparse.ArgumentParser(); ap.add_argument('--cl', default='7.1'); ap.add_argument('--flags', default='/O2 /arch:SSE'); ap.add_argument('--align', action='store_true'); ap.add_argument('-v', action='store_true')
A = ap.parse_args() if __name__ == '__main__' else ap.parse_args([])
from xbe import Xbe, DEFAULT
from coff import Obj
import starts as ST
u = lambda b, f, o: struct.unpack_from('<' + f, b, o)
TAG = re.sub(r'[^A-Za-z0-9]+', '-', f'{A.cl} {A.flags}' + ('' if A.align else ' noalign')).strip('-')
OUT = R / 'work/xbox'
T_PAIR, T_CLOSE = 0.4, 0.5      # likeness from which two functions are paired in order; from which a function counts as CLOSE

def plain(n):   # as in tools/match.py
    if n.startswith('?'):
        special = {'?0': '{c}', '?1': '~{c}'}
        if n[1:3] in special and '$' not in n.split('@@')[0]: q = n[3:].split('@@')[0].split('@'); return '::'.join(q[::-1]) + '::' + special[n[1:3]].format(c=q[0])
        q = n[1:].split('@@')[0]
        return n if '?' in q or '$' in q else '::'.join(q.split('@')[::-1])
    if n.startswith('@'): return n[1:].split('@')[0]
    n = n.split('@')[0]; return n[1:] if n.startswith('_') else n

class Fn:
    __slots__ = 'file name pc code rel labels obj hits result x how conf like verdict notes ins votes voters callers idx tab share calls'.split()

def read_objects():
    """every function with a // PC line, file by file, in the order the compiler wrote them"""
    import csv
    rows = {(r['file'], r['function']): r for r in csv.DictReader(open(OUT / f'find-{TAG}.tsv'), delimiter='\t', quoting=3)}
    files = sorted({f for f, n in rows}); per = {}
    for f in files:
        o = Obj(R / 'build/xbox' / TAG / pathlib.Path(f).with_suffix('.obj')); S = o.sections; L = {}
        fs = [y for y in o.symbols if y and y.sec > 0 and y.type == 0x20]
        for y in fs:
            s = S[y.sec - 1]; end = min([z.value for z in fs if z.sec == y.sec and z.value > y.value] + [s.size]); code = s.data[y.value:end]
            rel = [(a - y.value, o.symbols[k], t) for a, k, t in s.relocs if y.value <= a < end]
            last = max([r[0] + 4 for r in rel] + [0]); m = len(code)
            while m > last and code[m - 1] in (0x90, 0xcc): m -= 1
            lab = {z.name: z.value - y.value for z in o.symbols if z and z.sec == y.sec and z.name.startswith('$L') and y.value <= z.value < end}
            L[plain(y.name)] = (code[:m], rel, lab)
        out = []   # in the order the compiler wrote them into the object file: neither the source's order nor always the PC's (the PC's linker made identical functions one)
        for n in [plain(y.name) for y in sorted(fs, key=lambda y: (y.sec, y.value))]:
            if (f, n) not in rows: continue
            F = Fn(); F.file = f; F.name = n; r = rows[(f, n)]; F.pc = int(r['pc_address'], 16); F.code, F.rel, F.labels = L[n]; F.obj = o
            F.result = r['result']; F.hits = [int(h, 16) for h in r['xbox_addresses'].split()]; F.x = None; F.how = ''; F.conf = set(); F.like = None; F.verdict = ''; F.notes = []; F.votes = collections.Counter(); F.voters = {}; F.callers = 0; F.share = None
            out.append(F)
        per[f] = out
    return per

# ---------------------------------------------------------------- instructions
def disasm(blob, offs):
    """the instructions of a block of code, one list for each beginning in offs (sorted): {beginning: [(offset, text)]}"""
    offs = sorted(set(offs)); n = len(offs)
    sec = struct.pack('<8sIIIIIIHHI', b'.text', 0, 0, len(blob), 60, 0, 0, 0, 0, 0x60500020)
    sym = b''.join(struct.pack('<8sIhHBB', b'f%07x' % o, o, 1, 0x20, 2, 0) for o in offs)
    hdr = struct.pack('<HHIIIHH', 0x14c, 1, 0, 60 + len(blob), n, 0, 0)
    with tempfile.NamedTemporaryFile(suffix='.obj', delete=False) as f: f.write(hdr + sec + bytes(blob) + sym + struct.pack('<I', 4)); nm = f.name
    t = subprocess.run(['xcrun', 'llvm-objdump', '-d', '--no-show-raw-insn', '--x86-asm-syntax=intel', nm], capture_output=True, text=True).stdout
    pathlib.Path(nm).unlink(); out = {o: [] for o in offs}; cur = None; rx = re.compile(r'\s*([0-9a-f]+):\s+(.*)'); i = 0
    for l in t.split('\n'):
        m = rx.match(l)
        if not m: continue
        a = int(m[1], 16)
        while i < n and offs[i] <= a: cur = out[offs[i]]; i += 1
        if cur is not None: cur.append((a, re.sub(r'\s+', ' ', re.sub(r' <[^>]*>', '', m[2])).strip()))
    return out
NUM = re.compile(r'-?0x[0-9a-f]+|(?<![\w.(])-?\d+\b')
def _num(m):
    s = m[0]; v = abs(int(s, 16) if 'x' in s else int(s)); return 'A' if 0x10000 <= v < 0x1000000 else s
def norm(t):
    """an instruction with addresses and call targets made neutral: every number that can be an address in the Xbox program becomes A"""
    m = t.split(' ', 1)[0]
    if '[' not in t:
        if m[0] == 'j' or m.startswith('loop'): return m + ' L'
        if m == 'call' and 'x' in t: return 'call F'
    return NUM.sub(_num, t)
shape = lambda t: NUM.sub('N', t)
def tidy(L, lo, hi, base):
    """a function's instructions without the filler behind it and without its switch tables (they stand behind the code and are no instructions)"""
    cut = hi
    for a, t in L:
        for m in re.finditer(r'\[(?:4\*\w+ \+ |\w+ \+ |\w+\*4 \+ )?0x([0-9a-f]+)\]', t):
            v = int(m[1], 16) - base
            if lo < v < cut and (t.startswith(('jmp', 'movzx', 'mov')) and ('4*' in t or '*4' in t or 'byte ptr' in t)): cut = v
    L = [(a, t) for a, t in L if a < cut]
    while L and L[-1][1] in ('int3', 'nop'): L.pop()
    return L
def bag(a, b):
    if not a or not b: return 0.0
    return 2 * sum((a & b).values()) / (sum(a.values()) + sum(b.values()))
def likeness(a, b):
    if a == b: return 1.0
    if len(a) * len(b) > 6_000_000: return bag(collections.Counter(a), collections.Counter(b))
    return difflib.SequenceMatcher(None, a, b, autojunk=False).ratio()

# ---------------------------------------------------------------- the Xbox side
class Game:
    def __init__(s, known=()):
        s.x = Xbe(); s.va, s.t = s.x.text; s.end = s.va + len(s.t)
        raw = [a for a in ST.starts()]; s.seen = ST.table()['how']
        # A beginning that only the filler before it or a number in the data shows can be chance: one byte CC before a 16-byte line stands inside
        # instructions too. Such a place counts only when the instructions, read from the beginnings that calls lead to, end exactly there
        # with filler, ret or jmp before it, or when five bytes of filler stand before it (0.1 as a float ends in CC CC, so two are not enough).
        sure = [a for a in raw if a % 16 == 0 and 'call' in s.seen[a]]; prevtext = {}
        for o, L in disasm(s.t, [0] + [a - s.va for a in sure]).items():
            for (a0, t0), (a1, t1) in zip(L, L[1:]): prevtext[a1 + s.va] = t0
        known = {a for a in known if a % 16 == 0}; s.proved = sorted(known - set(raw)); s.saved = sorted(a for a in known & set(raw) if 'call' not in s.seen[a]); raw = sorted(set(raw) | known)
        for a in s.proved: s.seen[a] = {'bytes of a PC function'}
        ok = lambda a: a in known or 'call' in s.seen[a] or prevtext.get(a, '').startswith(('int3', 'ret', 'jmp')) or ('filler' in s.seen[a] and s.t[a - s.va - 5:a - s.va] == b'\xcc' * 5)
        s.saved = [a for a in s.saved if not (prevtext.get(a, '').startswith(('int3', 'ret', 'jmp')) or s.t[a - s.va - 5:a - s.va] == b'\xcc' * 5)]
        s.chance = [a for a in raw if a % 16 == 0 and not ok(a)]
        d = disasm(s.t, [a - s.va for a in raw if a % 16 == 0 and ok(a)])
        # a beginning nobody calls, behind a function that ends exactly on a 16-byte line (so no filler shows it): split where a function
        # ends with ret or jmp on such a line and no jump crosses the line in either direction
        s.split = []; s.ins = {}
        for o, L in d.items():
            parts = s._split(o, L)
            for p in parts: s.ins[p[0][0] + s.va] = p
            s.split += [p[0][0] + s.va for p in parts[1:]]
        s.starts = sorted(s.ins); s.unaligned = [a for a in raw if a % 16]
        s.size = {a: 0 for a in s.starts}
        for i, a in enumerate(s.starts):
            e = (s.starts[i + 1] if i + 1 < len(s.starts) else s.end) - s.va; b = a - s.va
            while e > b and s.t[e - 1] == 0xcc: e -= 1
            s.size[a] = e - b
        s.code = {}; s.calls = {}
        for a, L in s.ins.items():
            L = tidy(L, a - s.va, a - s.va + s.size[a], s.va); s.code[a] = [norm(t) for _, t in L]; c = s.calls[a] = []
            for _, t in L:
                m = re.match(r'(call|jmp) 0x([0-9a-f]+)$', t)
                if m and (m[1] == 'call' or not a <= int(m[2], 16) + s.va < a + s.size[a]): c.append(int(m[2], 16) + s.va)
                m = re.match(r'(call|jmp) dword ptr \[0x([0-9a-f]+)\]$', t)
                if m: c.append('through the pointer at ' + hex(int(m[2], 16)))
        s.bag = {a: collections.Counter(c) for a, c in s.code.items()}
    def _split(s, o, L):
        if not L: return []
        end = L[-1][0] + 1; tg = []   # (from, to) of every jump inside
        for a, t in L:
            m = re.match(r'(j\w+|loop\w*) 0x([0-9a-f]+)$', t)
            if m: tg.append((a, int(m[2], 16)))
            m = re.match(r'jmp dword ptr \[(?:4\*\w+ \+ |\w+\*4 \+ )0x([0-9a-f]+)\]', t)
            if m:
                p = int(m[1], 16) - s.va
                while o <= p < end and p + 4 <= len(s.t):
                    v = u(s.t, 'I', p)[0] - s.va
                    if not o <= v < end: break
                    tg.append((a, v)); tg.append((a, p)); p += 4
        cuts = []
        for i in range(1, len(L)):
            a, t = L[i]; pt = L[i - 1][1]
            if a % 16 == 0 and (pt.startswith('ret') or pt.startswith('jmp')) and t not in ('int3', 'nop'):
                lo = cuts[-1] if cuts else o
                if not any((lo <= f < a) != (lo <= to < a) for f, to in tg if f >= lo and to >= lo): cuts.append(a)
        if not cuts: return [L]
        out = []; b = [o] + cuts + [end + 1]
        for i in range(len(b) - 1):
            p = [(a, t) for a, t in L if b[i] <= a < b[i + 1]]
            if p: out.append(p)
        return out
    def range_ok(s, a): return s.va <= a < s.end and a % 16 == 0
    def masked_equal(s, F, a):
        c = F.code; g = s.x.rd(a, len(c))
        if len(g) < len(c): return False
        open_ = bytearray(len(c))
        for off, y, k in F.rel: open_[off:off + 4] = b'\1\1\1\1'
        return all(open_[i] or c[i] == g[i] for i in range(len(c)))

def ours(fns):
    """our functions' instructions: links take values that read as addresses, switch tables lead into the function itself"""
    BASE = 0x100000; blob = bytearray(); at = []
    for F in fns:
        fo = len(blob); at.append(fo); c = bytearray(F.code)
        for off, y, k in F.rel:
            if k == 6:
                add = u(F.code, 'i', off)[0]
                v = BASE + fo + F.labels[y.name] + add if y.name in F.labels else 0x800000
                c[off:off + 4] = struct.pack('<I', v & 0xffffffff)
            elif k == 0x14: c[off:off + 4] = b'\0\0\0\0'
        blob += c + b'\xcc' * (16 + -len(c) % 16)
    d = disasm(blob, at)
    for F, fo in zip(fns, at):
        F.tab = None; L = tidy(d[fo], fo, fo + len(F.code), BASE); F.ins = [norm(t) for _, t in L]
        at1 = {off: y for off, y, k in F.rel}   # what each call instruction calls: the link stands one byte behind its beginning, two for a call through a pointer
        F.calls = [y for a, t in L if t.startswith(('call', 'jmp')) for y in [at1.get(a - fo + (2 if '[' in t else 1))] if y is not None and y.name not in F.labels and not y.name.startswith('$')]

# ---------------------------------------------------------------- placing
def lis(seq):
    """the longest run of items that rise: [(key, value)] sorted by key -> indexes kept"""
    tails = []; prev = [-1] * len(seq); idx = []
    for i, (_, v) in enumerate(seq):
        j = bisect.bisect_left(tails, v)
        if j == len(tails): tails.append(v); idx.append(i)
        else: tails[j] = v; idx[j] = i
        prev[i] = idx[j - 1] if j else -1
    out = []; i = idx[-1] if idx else -1
    while i >= 0: out.append(i); i = prev[i]
    return out[::-1]

def fill(seq, G, claimed):
    """pair what is not placed with the Xbox beginnings between the placed neighbours, in order. claimed: Xbox address -> function"""
    chain = [F for F in seq if F.x is not None and 'moved' not in F.how and F.share is None]
    keep = lis([(F.idx, F.x) for F in chain]); chain = [chain[i] for i in keep]
    bounds = [(-1, G.va - 1)] + [(F.idx, F.x) for F in chain] + [(len(seq), G.end)]
    for (i0, x0), (i1, x1) in zip(bounds, bounds[1:]):
        P = [F for F in seq[i0 + 1:i1] if F.x is None]
        if not P: continue
        lo = bisect.bisect_right(G.starts, x0); hi = bisect.bisect_left(G.starts, x1)
        X = [a for a in G.starts[lo:hi] if a not in claimed]
        if x0 >= G.va and x0 in claimed:   # beginnings inside the body of the placed function before the gap are no functions
            e = x0 + len(claimed[x0].code) if 'bytes' in claimed[x0].conf else x0
            X = [a for a in X if a >= e]
        if i1 == len(seq): X = X[:4 * len(P) + 200]
        if not X: continue
        pairs = align(P, X, G)
        # what is left between two pairs: as many of ours as of theirs -> by their order alone
        done = dict(pairs); pi = [-1] + sorted(done) + [len(P)]; rev = {v: k for k, v in done.items()}; xs = [-1] + sorted(rev) + [len(X)]
        for (a0, a1), (b0, b1) in zip(zip(pi, pi[1:]), zip(xs, xs[1:])):
            if a1 - a0 - 1 == b1 - b0 - 1 > 0:
                for k in range(1, a1 - a0): place(P[a0 + k], X[b0 + k], 'order alone', claimed)
        for i, j in pairs: place(P[i], X[j], 'order, instructions', claimed)
def align(P, X, G):
    m, n = len(P), len(X); pb = [collections.Counter(F.ins) for F in P]
    W = [[0.0] * n for _ in range(m)]
    for i in range(m):
        li = len(P[i].ins)
        for j in range(n):
            lj = len(G.code[X[j]])
            if li == 0 or lj == 0: continue
            s = bag(pb[i], G.bag[X[j]])
            if s >= T_PAIR: W[i][j] = (s - T_PAIR + 0.02) * min(li, lj, 60) ** 0.5
    B = [[0.0] * (n + 1) for _ in range(m + 1)]
    for i in range(1, m + 1):
        Bi, Bp, Wi = B[i], B[i - 1], W[i - 1]
        for j in range(1, n + 1):
            v = Bp[j] if Bp[j] >= Bi[j - 1] else Bi[j - 1]
            w = Wi[j - 1]
            if w > 0 and Bp[j - 1] + w > v: v = Bp[j - 1] + w
            Bi[j] = v
    out = []; i, j = m, n
    while i and j:
        w = W[i - 1][j - 1]
        if w > 0 and B[i][j] == B[i - 1][j - 1] + w: out.append((i - 1, j - 1)); i -= 1; j -= 1
        elif B[i][j] == B[i - 1][j]: i -= 1
        else: j -= 1
    return out[::-1]
def place(F, a, how, claimed):
    old = claimed.get(a)
    if old is not None and old is not F: old.x = None; old.how = ''; old.conf = set()
    if F.x is not None and claimed.get(F.x) is F: del claimed[F.x]
    F.x = a; F.how = how; F.conf = set(); F.share = None; claimed[a] = F
def share(F, other, claimed):
    """F stands where another function already stands: the Xbox program's linker made identical functions one, as the PC's did"""
    if F.x is not None and claimed.get(F.x) is F: del claimed[F.x]
    F.x = other.x; F.how = 'calls, shared place'; F.conf = set(); F.share = other

def judge(F, G):
    """what the place is worth: bytes, instructions"""
    F.conf -= {'bytes', 'instructions'}; F.like = None
    if F.x is None: F.verdict = 'NO PLACE'; return
    if G.masked_equal(F, F.x): F.conf.add('bytes'); F.like = 1.0; F.verdict = 'EQUAL'; return
    g = G.code.get(F.x)
    if g is None: g = [norm(t) for _, t in tidy(disasm(G.x.rd(F.x, len(F.code) + 64), [0])[0], 0, len(F.code) + 64, -F.x)]
    F.like = likeness(F.ins, g)
    if F.like >= T_CLOSE: F.conf.add('instructions')
    F.verdict = 'SAME' if [shape(t) for t in F.ins] == [shape(t) for t in g] and F.ins else 'CLOSE' if F.like >= T_CLOSE else 'DIFFERENT'

def links(seq, G, claimed, byname, infile):
    """read the links of every function whose bytes are equal: where the Xbox program has what it calls and uses"""
    sym = {}; clashes = []; consts = 0
    for F in seq: F.votes = collections.Counter(); F.voters = {}; F.callers = 0; F.conf.discard('calls'); F.notes = [n for n in F.notes if not n.startswith(('constant', 'switch'))]
    for F in seq:
        if 'bytes' not in F.conf: continue
        for off, y, k in F.rel:
            field = G.x.u32(F.x + off); add = u(F.code, 'i', off)[0]
            to = ((F.x + off + 4 + field) if k == 0x14 else field) - add & 0xffffffff
            n = y.name
            if n in F.labels:
                if k == 6 and to != F.x + F.labels[n]: F.notes.append(f'switch entry at +{off:#x} leads elsewhere')
                continue
            if n.startswith('$') or re.match(r'\.(text|data|rdata|bss)', n): continue
            if 'real@' in n:
                h = re.search(r'real@([0-9a-f]+)$', n)
                if h and G.x.rd(to, len(h[1]) // 2) != bytes.fromhex(h[1])[::-1]: F.notes.append(f'constant {n} differs at {to:#x}'); consts += 1
                continue
            if n.startswith('??_C'):
                s = F.obj.sections[y.sec - 1] if y.sec > 0 else None
                if s is not None and s.data is not None and G.x.rd(to, len(s.data) - y.value) != s.data[y.value:]: F.notes.append(f'constant text at +{off:#x} differs at {to:#x}'); consts += 1
                continue
            p = plain(n); isf = y.type == 0x20
            cand = infile.get((F.file, p)) if (y.sec > 0 or y.cls == 3) else None
            if cand is None:
                c = byname.get(p, [])
                cand = infile.get((F.file, p)) if (F.file, p) in infile and len(c) != 1 else (c[0] if len(c) == 1 else None)
            if cand is not None and isf:
                if cand.x == to: cand.callers += 1; cand.conf.add('calls')
                else: cand.votes[to] += 1; cand.voters.setdefault(to, []).append(F)
            elif cand is None:
                key = (F.file + ' ' + p) if y.cls == 3 else p
                sym.setdefault(key, collections.Counter())[(to, 'function' if isf else 'data')] += 1
    return sym, consts

def main():
    if not DEFAULT.exists(): print(f'missing: {DEFAULT}', file=sys.stderr); return 2
    p = subprocess.run([sys.executable, '-I', str(R / 'tools/xbox/find.py'), '--cl', A.cl, '--flags', A.flags, *([] if A.align else ['--noalign'])], capture_output=True, text=True)
    if p.returncode: print(p.stdout + p.stderr, file=sys.stderr); return 2
    print(p.stdout.strip())
    per = read_objects(); G = Game({F.hits[0] for L in per.values() for F in L if F.result == 'FOUND'})
    # the files in the Xbox program's order: by the middle of their one-place hits; a file without any stays behind its PC neighbour
    files = sorted(per, key=lambda f: statistics.median([F.pc for F in per[f]]) if per[f] else 0)
    def xkey(f):
        h = [F.hits[0] for F in per[f] if F.result == 'FOUND']; return statistics.median(h) if h else None
    keyed = []; last = 0
    for i, f in enumerate(files):
        k = xkey(f); last = k if k is not None else last; keyed.append((last, i, f))
    files = [f for _, _, f in sorted(keyed)]
    seq = [F for f in files for F in per[f]]
    for i, F in enumerate(seq): F.idx = i
    ours(seq)
    byname = collections.defaultdict(list); infile = {}
    for F in seq: byname[F.name].append(F); infile[(F.file, F.name)] = F
    claimed = {}
    one = [F for F in seq if F.result == 'FOUND']; keep = set(lis([(F.idx, F.hits[0]) for F in one]))
    for i, F in enumerate(one): place(F, F.hits[0], 'one place' if i in keep else 'one place, moved', claimed)
    def several():
        ch = [F for F in seq if F.x is not None and 'moved' not in F.how and F.share is None]; ch = [ch[i] for i in lis([(F.idx, F.x) for F in ch])]; ci = [F.idx for F in ch]
        for F in seq:
            if F.result == 'MANY' and F.x is None:
                j = bisect.bisect_left(ci, F.idx); lo = ch[j - 1].x if j else 0; hi = ch[j].x if j < len(ch) else G.end
                h = [a for a in F.hits if lo < a < hi and a not in claimed]
                if len(h) == 1: place(F, h[0], 'several places, order', claimed); bisect.insort(ci, F.idx); ch.insert(j, F)
    several()
    clash = []
    for rnd in range(4):
        fill(seq, G, claimed)
        for F in seq: judge(F, G)
        moved = 0
        for it in range(6):
            sym, consts = links(seq, G, claimed, byname, infile); ch = 0; clash = []
            for F in seq:
                if not F.votes: continue
                to, n = F.votes.most_common(1)[0]; twin = G.masked_equal(F, to)
                # calls of equal functions say where a function is. They do not overrule a place that the bytes alone gave (there the caller differs),
                # nor a place that other calls confirm, nor each other
                if len(F.votes) > 1 or F.callers or F.how.startswith('one place') or not G.range_ok(to) or (F.how.startswith('several') and not twin):
                    clash.append((F, to, n, twin)); continue
                other = claimed.get(to)
                if other is None or other is F: place(F, to, 'calls', claimed)
                elif not other.conf or (twin and 'bytes' not in other.conf): place(F, to, 'calls', claimed); judge(other, G)
                else: share(F, other, claimed)
                judge(F, G); F.conf.add('calls'); ch += 1
            moved += ch
            if not ch: break
        several()
        left = sum(F.x is None for F in seq); guess = sum(F.x is not None and not F.conf for F in seq)
        if A.v: print(f'round {rnd + 1}: {left} without a place, {guess} guessed, {moved} placed by calls')
        if rnd < 3:   # take the guesses back and pair again between everything that is confirmed now
            for F in seq:
                if F.x is not None and not F.conf:
                    if claimed.get(F.x) is F: del claimed[F.x]
                    F.x = None; F.how = ''; F.share = None
    for F in seq:
        if F.x is None: F.verdict = 'NO PLACE'
    sym, consts = links(seq, G, claimed, byname, infile)
    for F in seq:
        if F.share is not None: F.notes.append(f'shares the place with {F.share.file}:{F.share.name}')
        if F.votes and F.x is not None:
            to, n = F.votes.most_common(1)[0]; F.notes.append(f'{n} call{"s" if n > 1 else ""} from equal functions lead to {to:#x}' + (', where the same bytes stand' if G.masked_equal(F, to) else ''))
    write(seq, G, claimed, sym, clash)
    report(seq, G, claimed, sym, consts)
    call_differences(seq, G, claimed, sym, byname, infile)
    return 0

def call_differences(seq, G, claimed, sym, byname, infile):
    """what the Xbox function calls and ours does not, and the other way round, counted over every placed function whose bytes are not equal.
    Both sides are turned into Xbox addresses first (ours by the map, library functions by symbols.tsv), so a function that shares its place counts as the same"""
    symat = {}
    for n, c in sym.items():
        (to, kind), k = c.most_common(1)[0]
        if kind == 'function': symat[n] = to
    name = {a: F.name for a, F in claimed.items()}
    for n, a in symat.items(): name.setdefault(a, n.split(' ')[-1])
    only = {a for a, *_ in G.only}
    def ours_to(F, y):
        p = plain(y.name); cand = infile.get((F.file, p)) if (y.sec > 0 or y.cls == 3) else None
        if cand is None:
            c = byname.get(p, []); cand = infile.get((F.file, p)) if (F.file, p) in infile and len(c) != 1 else (c[0] if len(c) == 1 else None)
        if cand is not None: return cand.x if cand.x is not None else 'PC: ' + p + ' (no place in the Xbox program)'
        return symat.get((F.file + ' ' + p) if y.cls == 3 else p, 'PC: ' + p + (' (through a pointer: Windows or a library)' if p.startswith('_imp__') else ''))
    X = collections.defaultdict(list); P = collections.defaultdict(list); n = 0
    for F in seq:
        if F.x is None or not F.conf or 'bytes' in F.conf or F.x not in G.calls: continue
        n += 1; o = collections.Counter(ours_to(F, y) for y in F.calls); x = collections.Counter(G.calls[F.x])
        for k, v in (x - o).items(): X[k].append((F, v))
        for k, v in (o - x).items(): P[k].append((F, v))
    show = lambda k: k if isinstance(k, str) else f'{name[k]} ({k:#x})' if k in name else f'{k:#x} (' + ('claimed by no PC function' if k in only else 'in the game\'s range' if G.range[0] <= k < G.range[1] else 'behind the game: a library') + ')'
    with open(OUT / 'call-differences.tsv', 'w') as f:
        f.write('who_calls_it\tcalled\tfunctions\tcalls\texamples\n')
        for side, D in (('Xbox, where ours does not', X), ('ours (PC source), where the Xbox does not', P)):
            for k, L in sorted(D.items(), key=lambda t: -len(t[1])): f.write(f'{side}\t{show(k)}\t{len(L)}\t{sum(v for _, v in L)}\t{" ".join(F.name for F, _ in L[:5])}\n')
    print(f'calls, in the {n} placed and confirmed functions whose bytes are not equal (work/xbox/call-differences.tsv):')
    for side, D in (('the Xbox function calls it, ours does not', X), ('ours calls it, the Xbox function does not', P)):
        print(f'  {side}: {len(D)} different targets; the most frequent:')
        for k, L in sorted(D.items(), key=lambda t: -len(t[1]))[:14]: print(f'    {len(L):5} functions  {show(k)}')
def folder(f):
    q = f.split('/'); return '/'.join(q[:4]) if q[1] == 'sh4' and len(q) > 4 else '/'.join(q[:2]) if q[1] != 'sh4' else '/'.join(q[:3])
def write(seq, G, claimed, sym, clash):
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / 'map.settings').write_text(f'--cl {A.cl} --flags "{A.flags}"' + ('' if A.align else ' --noalign') + '\n')
    with open(OUT / 'map.tsv', 'w') as f:
        f.write('file\tfunction\tpc_address\txbox_address\tour_bytes\txbox_bytes\tverdict\tlikeness\tfound_by\tconfirmed_by\tnotes\n')
        for F in sorted(seq, key=lambda F: (F.pc, F.file)):
            xs = G.size.get(F.x, '') if F.x is not None else ''
            f.write('\t'.join(map(str, (F.file, F.name, f'{F.pc:#x}', f'{F.x:#x}' if F.x is not None else '', len(F.code), xs, F.verdict, '' if F.like is None else f'{F.like:.2f}', F.how, ' '.join(sorted(F.conf)), '; '.join(F.notes)))) + '\n')
    first = min(claimed); lastf = max(claimed); gend = lastf + max(G.size.get(lastf, 0), 1)
    inside = set()
    for a, F in claimed.items():
        if 'bytes' in F.conf:
            i = bisect.bisect_right(G.starts, a)
            while i < len(G.starts) and G.starts[i] < a + len(F.code): inside.add(G.starts[i]); i += 1
    cl = sorted(claimed); G.only = []; G.inside = inside; G.range = (first, gend)
    with open(OUT / 'xbox-only.tsv', 'w') as f:
        f.write('xbox_address\tbytes\tinstructions\tseen_by\tpc_function_before\tpc_function_after\n')
        for a in G.starts:
            if a in claimed or a in inside or not first <= a < gend: continue
            j = bisect.bisect_left(cl, a); b = claimed[cl[j - 1]] if j else None; n = claimed[cl[j]] if j < len(cl) else None
            seen = ' '.join(sorted(G.seen.get(a, {'split'})))
            G.only.append((a, G.size[a], b, n))
            f.write('\t'.join(map(str, (f'{a:#x}', G.size[a], len(G.code[a]), seen, f'{b.file}:{b.name}' if b else '', f'{n.file}:{n.name}' if n else ''))) + '\n')
    with open(OUT / 'symbols.tsv', 'w') as f:
        f.write('name\tkind\txbox_address\tuses\tother_addresses\n')
        for n, c in sorted(sym.items(), key=lambda t: t[1].most_common(1)[0][0][0]):
            (to, kind), k = c.most_common(1)[0]; f.write(f'{n}\t{kind}\t{to:#x}\t{k}\t{" ".join(f"{a:#x}({m})" for (a, _), m in c.most_common()[1:])}\n')
    with open(OUT / 'map-clashes.tsv', 'w') as f:
        f.write('file\tfunction\tmap_address\tcalls_lead_to\tcalls\tsame_bytes_there\tthere_stands\tfound_by\tconfirmed_by\tcallers\n')
        for F, to, n, twin in clash:
            o = claimed.get(to); who = F.voters.get(to, [])
            f.write('\t'.join(map(str, (F.file, F.name, f'{F.x:#x}' if F.x is not None else '', f'{to:#x}', n, 'yes' if twin else 'no', f'{o.file}:{o.name}' if o else '', F.how, ' '.join(sorted(F.conf)), ' '.join(sorted({c.name for c in who})[:6]) + (' ...' if len({c.name for c in who}) > 6 else '')))) + '\n')
    G.clash = clash
def report(seq, G, claimed, sym, consts):
    V = ['EQUAL', 'SAME', 'CLOSE', 'DIFFERENT', 'NO PLACE']; n = len(seq); c = collections.Counter(F.verdict for F in seq); b = collections.Counter()
    for F in seq: b[F.verdict] += len(F.code)
    tb = sum(b.values())
    print(f'{n} functions of the PC source ({tb} bytes as built here):')
    for v in V: print(f'  {v:10} {c[v]:5}  {100 * c[v] / n:5.1f}%   {b[v]:8} bytes {100 * b[v] / tb:5.1f}%')
    how = collections.Counter((F.how or 'no place', ' '.join(sorted(F.conf)) or ('-' if F.x is None else 'NOTHING: a guess')) for F in seq)
    print('found by / confirmed by:'); [print(f'  {k:5}  {h:24} {cf}') for (h, cf), k in sorted(how.items(), key=lambda t: -t[1])]
    print('by folder (EQUAL, SAME, CLOSE, DIFFERENT, NO PLACE of all):')
    fo = collections.defaultdict(collections.Counter)
    for F in seq: fo[folder(F.file)][F.verdict] += 1
    for d in sorted(fo): print(f'  {d:28} ' + ' '.join(f'{fo[d][v]:5}' for v in V) + f'  of {sum(fo[d].values()):5}')
    notes = collections.Counter('a constant behind a link differs' if x.startswith('constant') else 'a switch entry leads elsewhere' if x.startswith('switch') else 'shares its place' if x.startswith('shares') else 'calls lead elsewhere' for F in seq for x in F.notes)
    print('notes on placed functions: ' + (', '.join(f'{k} {w}' for w, k in notes.items()) or 'none'))
    print(f'clashes (calls of equal functions lead elsewhere than the map says): {len(G.clash)}, of them to a place with the same bytes: {sum(1 for x in G.clash if x[3])} (work/xbox/map-clashes.tsv)')
    ob = sum(s for a, s, _, _ in G.only); after = [a for a in G.starts if a >= G.range[1]]
    print(f'the game\'s range in the Xbox program, by the first and last function placed: {G.range[0]:#x} to {G.range[1]:#x}')
    print(f'Xbox beginnings in it: {sum(G.range[0] <= a < G.range[1] for a in G.starts)}; claimed {len(claimed)}; inside the body of an equal function (no beginnings) {len(G.inside)}; claimed by no PC function {len(G.only)} ({ob} bytes) (work/xbox/xbox-only.tsv)')
    print(f'beginnings found by splitting (nobody calls them, no filler before them): {len(G.split)}; beginnings that only the bytes of a PC function showed: {len(G.proved)}; that the rule against chance would have left out, kept because the bytes of a PC function stand there: {len(G.saved)}; left out: {len(G.chance)} that only a chance byte showed, {len(G.unaligned)} off the 16-byte line ({sum(G.range[0] <= a < G.range[1] for a in G.unaligned)} of them in the game\'s range)')
    print(f'after the game\'s range, up to the end of .text ({G.end:#x}): {len(after)} beginnings: Microsoft\'s libraries, and whatever of the game was linked behind its last known function')
    print(f'PC functions without a place: {c["NO PLACE"]}; symbols.tsv: {len(sym)} other names (library functions, functions of headers, variables) with their Xbox address')
if __name__ == '__main__': sys.exit(main())
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
