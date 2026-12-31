"""mutate.py <xbox/src/file.c> <function> [-m minutes] [-1] [-u] [-o folder] [-s seed] [-t form.c] [-k kinds] [-n matches]: the machine search for one function of the Xbox tree.
It rewrites the function in every small way it knows (list below), one change at a time, builds each and compares it with the Xbox program; then it
goes on from the best results, and from random sets of changes, until the time is up (default 5 minutes) or the function matches.
  -1  only the single changes, as a table: for each kind of change that alters the code, how many bytes then differ
  -u  leave out the unnatural changes (marked * below)
  -k  only these kinds, as `-k brackets,cast`;  -n  go on until so many matches are found (default 1)
  -t  start from another wording of the function, the text in form.c, and not from the source's
Prints the best forms found and writes them to build/search/<function>/ : best.txt (list), best-1.c ... (the function's text), best-1.diff.
A form with 0 bytes was built again in the whole file and is a match but for the links: put it in and run the judge.
The changes need not mean the same in C: the bytes decide. So a match means what the program means, but a near form need not.
Kinds: swap (the sides of + * == & | < ...), group (another order or grouping of a sum or product), brackets*, cast, temp (a value or an address first put
into a variable, in the block or at the top of the function), undo (a variable replaced by its value), order (a statement at another place), decl (a declaration at
another place, in another block, its value given there or later), type (int, unsigned, short ... of a local), two (one variable for two, two for one),
assign (x += y, x = x + y, in two steps, chained), if (turned, nested, with an early way out, a tail in both branches), loop (for, while, do), index (a[i], *(a + i)),
call (Inline twins, sgVectorCopy or sgVector3Copy), number (0 or 0.0f, / 2 or * 0.5), dead* (a variable nobody reads), inline* (a value through a small inline function)."""
import sys
if __name__ == '__main__' and len(sys.argv) < 3: sys.exit(__doc__)
import sys, re, time, random, itertools, difflib, pathlib, heapq, os
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import trial, cread
from cread import walk
R = trial.R
ATOM = ('id', 'num', 'str', 'paren', 'call', 'idx', 'mem', 'post')
ASSOC = ('+', '*', '&', '|', '^'); TURN = {'<': '>', '>': '<', '<=': '>=', '>=': '<=', '==': '==', '!=': '!='}; NEG = {'<': '>=', '>': '<=', '<=': '>', '>=': '<', '==': '!=', '!=': '=='}
UNNATURAL = ('brackets', 'dead', 'inline')
class Mut:
    """all small changes of one text of the function: self.M = [([(start, end, new text), ...], kind, what)]"""
    def __init__(self, case, func, tn, known):
        self.f = func; self.case = case; self.tn = tn; self.M = []; self.root, self.params = cread.read(func, tn); self.known = known; self.seen = set()
        self.nodes = list(walk(self.root)); self.locals = {}; self.ty = {}
        for n in self.nodes:
            if n.kind == 'decl' and not re.search(r'\b(static|extern)\b', n.v):
                for v in n.k: self.locals.setdefault(v.v[0], []).append((n, v))
        self.uses = {}
        for n in self.nodes:
            if n.kind == 'id': self.uses.setdefault(n.v, []).append(n)
        self.n = 1 + max([int(x) for x in re.findall(r'\bt(\d+)_\b', func)] + [0]); self.gen()
    def t(self, n): return self.f[n.s:n.e]
    def add(self, ed, kind, what):
        ed = [x for x in ed if self.f[x[0]:x[1]] != x[2]]
        if not ed: return
        k = tuple(sorted(ed))
        if k in self.seen: return
        self.seen.add(k); self.M.append((ed, kind, what))
    def type(self, n):
        t = self.known.get(self.norm(self.t(n)))
        if t: return t
        if n.kind == 'paren': return self.type(n.k[0])
        if n.kind == 'cast': return n.v
        if n.kind == 'num': return 'float' if re.search(r'[.]|\df$', n.v or '') and not n.v.startswith('0x') else 'int'
        if n.kind == 'id' and n.v in self.locals: d, v = self.locals[n.v][0]; return re.sub(r'\b(const|register)\s+', '', d.v) + (' ' + v.v[1] if v.v[1] else '') + v.v[2]
        if n.kind == 'id': 
            for a, b in self.params:
                if b == n.v: return a
        if n.kind == 'bin':
            if n.v in TURN or n.v in ('&&', '||'): return 'int'
            a, b = self.type(n.k[0]), self.type(n.k[1]); return 'float' if 'float' in (a, b) else a or b
        if n.kind == 'un' and n.v in '-+': return self.type(n.k[0])
        if n.kind == 'tern': return self.type(n.k[1])
        return None
    @staticmethod
    def norm(s): return re.sub(r'\s+', '', s)
    def local_type(self, t):   # a type a variable can have, from clang's words
        if not t: return None
        t = t.strip()
        if '(' in t or 'anonymous' in t or t.startswith('void') and '*' not in t: return None
        m = re.match(r'(.*?)\s*\[\d*\]$', t)
        if m and '[' not in m[1]: t = m[1] + ' *'
        elif '[' in t: return None
        t = re.sub(r'^const (?!.*\*)', '', t); return t if t.endswith('*') else t + ' '
    def stmt(self, n):   # the statement an expression stands in, and the block of that statement (None when it is a branch without braces)
        while n.up is not None and n.kind not in ('expr', 'return', 'decl', 'if', 'while', 'for', 'do', 'switch', 'raw'): n = n.up
        return n, (n.up if n.up is not None and n.up.kind == 'block' else None)
    def ind(self, n):
        i = self.f.rfind('\n', 0, n.s) + 1; return re.match(r'[ \t]*', self.f[i:n.s])[0]
    def lvalue(self, n):   # is it written to, or its address taken?
        while n.up is not None and n.up.kind == 'paren': n = n.up
        u = n.up; return u is not None and (u.kind == 'asg' and u.k[0] is n or u.kind == 'post' or u.kind == 'un' and u.v in ('&', '++', '--') or u.kind == 'mem' and u.v[0] == '.' or u.kind == 'var')
    def ids(self, n): return {x.v for x in walk(n) if x.kind == 'id'}
    def P(self, n): return self.t(n) if n.kind in ATOM else '(' + self.t(n) + ')'
    def top(self):   # behind the declarations of the outer block: where a new one can go
        e = self.root.s + 1
        for x in self.root.k:
            if x.kind != 'decl': break
            e = x.e
        return e
    def gen(self):
        for n in self.nodes:
            getattr(self, 'g_' + n.kind, lambda n: None)(n)
            if n.kind in ('bin', 'mem', 'idx', 'call', 'un', 'cast', 'id', 'tern', 'num'): self.g_any(n)
        self.variables(); self.dead()
    # ---- expressions
    def g_bin(self, n):
        a, b = n.k; A, B = self.t(a), self.t(b); w = f'{self.t(n)[:60]}'
        if n.v in ASSOC + ('==', '!='):
            self.add([(a.s, a.e, B if b.kind in ATOM or n.v in ('==', '!=') else self.P(b) if n.v == '*' or b.kind == 'bin' and cread.Reader.PREC[b.v] <= cread.Reader.PREC[n.v] else B), (b.s, b.e, A if a.kind != 'bin' or n.v in ('==', '!=') or cread.Reader.PREC[a.v] > cread.Reader.PREC[n.v] else '(' + A + ')')], 'swap', w)
        if n.v in TURN: self.add([(n.s, n.e, f'{B} {TURN[n.v]} {A}')], 'swap', w); self.add([(n.s, n.e, f'!({A} {NEG[n.v]} {B})')], 'if', w + ' turned')
        if n.v in ('&&', '||'): self.add([(n.s, n.e, f'{B} {n.v} {A}')], 'swap', w); self.add([(n.s, n.e, f'!({"!" + self.P(a)} {"||" if n.v == "&&" else "&&"} {"!" + self.P(b)})')], 'if', w + ' turned')
        if n.v in ('+', '-', '*', '/') and not (n.up.kind == 'bin' and cread.Reader.PREC[n.up.v] == cread.Reader.PREC[n.v] and n.up.k[0] is n):
            hi = n.v in '*/'; T = []        # the terms of a sum or product
            def flat(x, inv):
                if x.kind == 'bin' and x.v in (('*', '/') if hi else ('+', '-')): flat(x.k[0], inv); flat(x.k[1], inv != (x.v in '-/'))
                elif x.kind == 'paren' and x.k[0].kind == 'bin' and x.k[0].v in (('*', '/') if hi else ('+', '-')): flat(x.k[0], inv)
                else: T.append((inv, self.t(x) if x.kind in ATOM + ('un', 'cast') or not hi else self.P(x)))
            flat(n, False); p, m = ('*', '/') if hi else ('+', '-')
            if 3 <= len(T) <= 6:
                L = list(itertools.permutations(T)) if len(T) <= 4 else [T[:i] + [T[j]] + T[i:j] + T[j + 1:] for i in range(len(T)) for j in range(i + 1, len(T))]
                for q in L:
                    if q[0][0]: continue
                    s = q[0][1]
                    for i, x in q[1:]: s += f' {m if i else p} {x}'
                    self.add([(n.s, n.e, s)], 'group', w)
                    if len(T) <= 4:
                        for i in range(1, len(q) - 1):
                            if not q[i][0]: self.add([(n.s, n.e, ' '.join([q[0][1]] + [f'{m if a else p} {x}' for a, x in q[1:i]]) + f' {p} (' + q[i][1] + ''.join(f' {m if a else p} {x}' for a, x in q[i + 1:]) + ')')], 'group', w)
            if len(T) == 2 and T[1][0] and not hi: self.add([(n.s, n.e, f'-{T[1][1]} + {T[0][1]}')], 'group', w); self.add([(n.s, n.e, f'-({T[1][1]} - {T[0][1]})')], 'group', w)
            # a * b + a * c
            if not hi and len(T) == 2 and a.kind == b.kind == 'bin' and a.v == b.v == '*':
                for i in (0, 1):
                    for j in (0, 1):
                        if self.t(a.k[i]) == self.t(b.k[j]): self.add([(n.s, n.e, f'({self.t(a.k[1 - i])} {n.v} {self.t(b.k[1 - j])}) * {self.t(a.k[i])}')], 'group', w)
        if n.v == '*' :
            for x, y in ((a, b), (b, a)):
                if x.kind == 'paren' and x.k[0].kind == 'bin' and x.k[0].v in '+-': q = x.k[0]; self.add([(n.s, n.e, f'({self.P(q.k[0])} * {self.P(y)} {q.v} {self.P(q.k[1])} * {self.P(y)})')], 'group', w)
        for x in (b,):
            if x.kind == 'num' and re.fullmatch(r'\d+\.\d*f', x.v):
                v = float(x.v[:-1])
                if v and n.v in '*/': r = 1 / v; s = repr(r) + 'f'; self.add([(n.s, n.e, f'{A} {"/" if n.v == "*" else "*"} {s}')], 'number', w); self.add([(n.s, n.e, f'{A} {"/" if n.v == "*" else "*"} (1.0f / {x.v})')], 'number', w)
                if v == 2 and n.v == '*': self.add([(n.s, n.e, f'({self.P(a)} + {self.P(a)})')], 'number', w)
    def g_num(self, n):
        v = n.v or ''
        if n.up.kind == 'label': return
        if v == '0.0f': self.add([(n.s, n.e, '0')], 'number', self.around(n)); self.add([(n.s, n.e, '0.0')], 'number', self.around(n))
        elif re.fullmatch(r'\d+\.0f', v): self.add([(n.s, n.e, v[:-3])], 'number', self.around(n))
        elif re.fullmatch(r'\d+\.\d*f', v): self.add([(n.s, n.e, v[:-1])], 'number', self.around(n))
    def around(self, n): i = self.f.rfind('\n', 0, n.s) + 1; j = self.f.find('\n', n.e); return self.f[i:j].strip()[:70]
    def g_un(self, n):
        a = n.k[0]
        if n.v == '!' and n.up.kind in ('if', 'bin', 'while', 'asg', 'return'): self.add([(n.s, n.e, f'{self.t(a)} == 0')], 'if', self.t(n)[:60])
        if n.v == '*' and a.kind in ATOM: self.add([(n.s, n.e, f'{self.P(a)}[0]')], 'index', self.t(n)[:60])
        if n.v == '*' and a.kind == 'paren' and a.k[0].kind == 'bin' and a.k[0].v == '+': self.add([(n.s, n.e, f'{self.P(a.k[0].k[0])}[{self.t(a.k[0].k[1])}]')], 'index', self.t(n)[:60])
        if n.v in ('++', '--') and n.up.kind in ('expr', 'for'): self.add([(n.s, n.e, f'{self.t(a)}{n.v}')], 'assign', self.t(n)); self.add([(n.s, n.e, f'{self.t(a)} = {self.t(a)} {n.v[0]} 1')], 'assign', self.t(n))
        if n.v == '&' and a.kind == 'idx': self.add([(n.s, n.e, f'({self.t(a.k[0])} + {self.t(a.k[1])})')], 'index', self.t(n)[:60])
        if n.v == '-': self.add([(n.s, n.e, f'({self.P(a)} * -1.0f)')], 'number', self.t(n)[:60]); self.add([(n.s, n.e, f'(0.0f - {self.P(a)})')], 'number', self.t(n)[:60])
    def g_post(self, n):
        a = n.k[0]
        if n.up.kind in ('expr', 'for'): self.add([(n.s, n.e, f'{n.v}{self.t(a)}')], 'assign', self.t(n)); self.add([(n.s, n.e, f'{self.t(a)} = {self.t(a)} {n.v[0]} 1')], 'assign', self.t(n)); self.add([(n.s, n.e, f'{self.t(a)} {n.v[0]}= 1')], 'assign', self.t(n))
    def g_idx(self, n):
        a, b = n.k; self.add([(n.s, n.e, f'(*({self.t(a)} + {self.t(b)}))')], 'index', self.t(n)[:60])
        if n.up.kind == 'mem' and n.up.v[0] == '.': self.add([(n.up.s, n.up.e, f'({self.t(a)} + {self.t(b)})->{n.up.v[1:]}')], 'index', self.t(n.up)[:60])
    def g_mem(self, n):
        if n.v.startswith('->'): self.add([(n.s, n.e, f'(*{self.P(n.k[0])}).{n.v[2:]}')], 'index', self.t(n)[:60])
        a = n.k[0]
        if n.v[0] == '.' and a.kind == 'id' and a.v not in self.locals: self.add([(n.s, n.e, f'(&{a.v})->{n.v[1:]}')], 'index', self.t(n)[:60])
    def g_paren(self, n): self.add([(n.s, n.e, self.t(n.k[0]))], 'group', self.t(n)[:60] + ' without brackets')
    def g_cast(self, n): self.add([(n.s, n.e, self.t(n.k[0]))], 'cast', self.t(n)[:60] + ' without the cast')
    def g_tern(self, n):
        c, a, b = n.k; self.add([(n.s, n.e, f'(!{self.P(c)} ? {self.t(b)} : {self.t(a)})')], 'if', self.t(n)[:60] + ' turned')
        p = n.up
        while p.kind == 'paren': p = p.up
        if p.kind == 'asg' and p.up.kind == 'expr' and p.up.up.kind == 'block': L = self.t(p.k[0]); i = self.ind(p.up); self.add([(p.up.s, p.up.e, f'if ({self.t(c)}) {L} {p.v} {self.t(a)};\n{i}else {L} {p.v} {self.t(b)};')], 'if', self.t(n)[:60] + ' as if')
    CALLS = {'sgVectorCopy': ['sgVector3Copy', 'sgVectorCopyInline'], 'sgVector3Copy': ['sgVectorCopy'], 'sgVectorAdd': ['sgVector3Add'], 'sgVector3Add': ['sgVectorAdd'], 'sgVectorSub': ['sgVector3Sub'], 'sgVector3Sub': ['sgVectorSub'], 'sgVector3Scale': ['sgVectorScale'], 'sgVectorScale': ['sgVector3Scale']}
    _hdr = None
    def g_call(self, n):
        f = n.k[0]
        if f.kind != 'id': return
        if Mut._hdr is None: Mut._hdr = set(re.findall(r'\b(\w+)\s*\(', ''.join((R / 'xbox/include' / h).read_text(errors='replace') for h in ('sg_math.h', 'sh4.h'))))
        for g in self.CALLS.get(f.v, []) + [f.v + 'Inline', re.sub('Inline$', '', f.v)] + [h for h in Mut._hdr if h.startswith(f.v) and h != f.v and len(h) - len(f.v) < 10]:
            if g != f.v and (g in Mut._hdr): self.add([(f.s, f.e, g)], 'call', f'{f.v} -> {g}')
        A = n.k[1:]
        if re.search(r'Dot|Add|MaxF|MinF|DistXZ|Dist', f.v) and len(A) >= 2: self.add([(A[-1].s, A[-1].e, self.t(A[-2])), (A[-2].s, A[-2].e, self.t(A[-1]))], 'swap', self.t(n)[:60])
        up = n.up
        if up.kind == 'expr' and f.v in ('sgVectorSet', 'sgVector3Set') and len(A) >= 4:
            i = self.ind(up); D = self.t(A[0]); L = [f'{D}[{k}] = {self.t(a)};' for k, a in enumerate(A[1:])]
            self.add([(up.s, up.e, ('\n' + i).join(L) if up.up.kind == 'block' else '{ ' + ' '.join(L) + ' }')], 'call', self.t(n)[:60] + ' written out')
            self.add([(up.s, up.e, ('\n' + i).join(L[::-1]) if up.up.kind == 'block' else '{ ' + ' '.join(L[::-1]) + ' }')], 'call', self.t(n)[:60] + ' written out, last first')
        if up.kind == 'expr' and re.fullmatch(r'sgVector3?(Add|Sub|Scale|Copy)', f.v) and len(A) in (2, 3):
            D = self.t(A[0]); op = {'Add': '+', 'Sub': '-'}.get(f.v[-3:]); L = []
            for k in range(3 if '3' in f.v else 4):
                x = f'{self.P(A[1])}[{k}]'; L.append(f'{D}[{k}] = ' + (x if 'Copy' in f.v else f'{x} {op} {self.P(A[2])}[{k}]' if op else f'{x} * {self.P(A[2])}') + ';')
            self.add([(up.s, up.e, '{ ' + ' '.join(L) + ' }')], 'call', self.t(n)[:60] + ' written out')
    def g_asg(self, n):
        a, b = n.k; A, B = self.t(a), self.t(b); w = self.t(n)[:70]; st = n.up.kind == 'expr'; ty = self.type(a) or ''
        if n.v == '=':
            if b.kind != 'init' : self.add([(b.s, b.e, f'({B})')], 'brackets', w)
            q = b
            while q.kind == 'paren': q = q.k[0]
            if q.kind == 'bin':
                L, Rr = self.t(q.k[0]), self.t(q.k[1])
                if self.norm(L) == self.norm(A) and q.v not in TURN: self.add([(n.s, n.e, f'{A} {q.v}= {Rr}')], 'assign', w)
                if self.norm(Rr) == self.norm(A) and q.v in '+*&|': self.add([(n.s, n.e, f'{A} {q.v}= {L}')], 'assign', w)
                if st and q.v in '+-*/&|':
                    s1 = f'{A} = {L}; {A} {q.v}= {Rr};'; self.add([(n.up.s, n.up.e, s1 if n.up.up.kind == 'block' else '{ ' + s1 + ' }')], 'assign', w + ' in two steps')
                    if q.v in '+*&|': s1 = f'{A} = {Rr}; {A} {q.v}= {L};'; self.add([(n.up.s, n.up.e, s1 if n.up.up.kind == 'block' else '{ ' + s1 + ' }')], 'assign', w + ' in two steps, turned')
            if b.kind == 'asg' and st: self.add([(n.up.s, n.up.e, '{ ' + f'{B}; {A} = {self.t(b.k[0])};' + ' }')], 'assign', w); self.add([(n.up.s, n.up.e, '{ ' + f'{A} = {self.t(b.k[1])}; {B};' + ' }')], 'assign', w)
        elif n.v in ('+=', '-=', '*=', '/=', '|=', '&=', '^='):
            o = n.v[:-1]; self.add([(n.s, n.e, f'{A} = {A} {o} {self.P(b)}')], 'assign', w); self.add([(n.s, n.e, f'{A} {n.v} ({B})')], 'brackets', w)
            self.add([(n.s, n.e, f'{A} = ({A} {o} {self.P(b)})')], 'brackets', w)
            if o in '+*|&^': self.add([(n.s, n.e, f'{A} = {self.P(b)} {o} {A}')], 'assign', w + ' turned'); self.add([(n.s, n.e, f'{A} = ({self.P(b)} {o} {A})')], 'brackets', w + ' turned')
            if o == '-': self.add([(n.s, n.e, f'{A} += -{self.P(b)}')], 'assign', w)
            if o == '+' and b.kind == 'un' and b.v == '-': self.add([(n.s, n.e, f'{A} -= {self.t(b.k[0])}')], 'assign', w)
    def once(self, n): return sum(1 for x in self.nodes if x.kind == n.kind and self.norm(self.t(x)) == self.norm(self.t(n)))
    def g_any(self, n):
        if n.up is None: return
        if n.kind == 'id' and (n.up.kind == 'call' and n.up.k[0] is n or n.v not in self.locals and n.v not in [p[1] for p in self.params] and (n.v.isupper() or self.type(n) is None)): return
        T = self.t(n); w = T[:60]; ty = self.type(n); lt = self.local_type(ty); isf = ty in ('float', 'const float'); lv = self.lvalue(n)
        if n.up.kind not in ('paren', 'expr', 'asg') and not lv and (isf or n.kind == 'bin') and n.kind != 'num': self.add([(n.s, n.e, f'({T})')], 'brackets', self.around(n) + ' : ' + w)
        if n.up.kind == 'cast' and n.up.v == 'float' : pass
        elif isf and not lv and n.kind != 'num': self.add([(n.s, n.e, f'(float){self.P(n)}')], 'cast', self.around(n) + ' : ' + w)
        elif lt and lt.strip() in ('int', 'unsigned int', 'u32', 's32', 'short', 'unsigned short', 'unsigned char', 'u8', 'u16', 's16', 'char') and not lv and n.kind in ('id', 'mem', 'idx', 'call'):
            for q in ('int', 'u32', 'float'):
                if q != lt.strip(): self.add([(n.s, n.e, f'({q}){self.P(n)}')], 'cast', self.around(n) + ' : ' + w)
        if n.kind == 'num': 
            if not isf: return
        st, bl = self.stmt(n)
        if st.kind in ('raw', 'while', 'for', 'do') and not (st.kind == 'for' and st.k[0] is not None and st.k[0].s <= n.s < st.k[0].e): return
        if lv and n.kind in ('mem', 'idx') or not lv and n.kind in ('mem', 'idx') and lt:   # the address in a variable
            pt = self.local_type(ty)
            if pt and self.type(n) and n.kind != 'id':
                v = f't{self.n}_'; i = self.ind(st); same = [x for x in self.nodes if x.kind == n.kind and x.s >= st.s and self.norm(self.t(x)) == self.norm(T) and (bl is None and x.e <= st.e or bl is not None and x.e <= bl.e)]
                d = f'{{ {pt}*{v} = &{T}; '
                if bl is not None:
                    self.add([(st.s, st.s, d), (n.s, n.e, f'(*{v})'), (st.e, st.e, ' }')], 'temp', f'&{w}, here only') if st.kind != 'decl' else None
                    if len(same) > 1: self.add([(self.top(), self.top(), f'\n    {pt}*{v};'), (st.s, st.s, f'{v} = &{T};\n{i}')] + [(x.s, x.e, f'(*{v})') for x in same], 'temp', f'&{w}, from here on') if st.s >= self.top() else None
                else: self.add([(st.s, st.s, d), (n.s, n.e, f'(*{v})'), (st.e, st.e, ' }')], 'temp', f'&{w}, here only')
        if lv or not lt: return
        v = f't{self.n}_'; i = self.ind(st); L = [lt] + (['int '] if lt.strip() in ('short', 'unsigned short', 'char', 'unsigned char', 'u8', 'u16', 's16', 's8') else [])
        same = [x for x in self.nodes if x.kind == n.kind and x.s >= st.s and self.norm(self.t(x)) == self.norm(T) and not self.lvalue(x) and x.e <= (bl or st).e]
        for ty_ in L:
            if st.kind == 'decl':
                if st.up.kind == 'block' and st.e <= self.top():     # a declaration's value: a declaration in front
                    self.add([(st.s, st.s, f'{ty_}{v} = {T};\n{i}'), (n.s, n.e, v)], 'temp', w + ', in a declaration')
                continue
            if n.kind != 'id' or True:
                self.add([(st.s, st.s, f'{{ {ty_}{v} = {T}; '), (n.s, n.e, v), (st.e, st.e, ' }')], 'temp', w + ', here only')
                if st.s >= self.top(): self.add([(self.top(), self.top(), f'\n    {ty_}{v};'), (st.s, st.s, (f'{v} = {T};\n{i}' if bl else f'{{ {v} = {T}; ')), (n.s, n.e, v)] + ([] if bl else [(st.e, st.e, ' }')]), 'temp', w + ', at the top')
            if len(same) > 1 and bl is not None and st.s >= self.top():
                self.add([(self.top(), self.top(), f'\n    {ty_}{v};'), (st.s, st.s, f'{v} = {T};\n{i}')] + [(x.s, x.e, v) for x in same], 'temp', w + f', for {len(same)} uses')
        if n.kind in ('bin', 'call', 'mem', 'idx') and lt.strip() in ('float', 'int', 'u32', 'unsigned int') or n.kind == 'id' and lt.strip() == 'float':
            q = lt.strip(); h = f'static __inline {q} same{self.n}_({q} x) {{ return x; }}\n'; self.add([(0, 0, h), (n.s, n.e, f'same{self.n}_({T})')], 'inline', w)
        if n.kind == 'bin' and n.v in '+-*/' and lt.strip() in ('float', 'int'):   # the operation as a small function
            q = lt.strip(); a, b = n.k
            self.add([(0, 0, f'static __inline {q} op{self.n}_({q} a, {q} b) {{ return a {n.v} b; }}\n'), (n.s, n.e, f'op{self.n}_({self.t(a)}, {self.t(b)})')], 'inline', w + ' as a function of its two sides')
            if n.v in '+*': self.add([(0, 0, f'static __inline {q} op{self.n}_({q} a, {q} b) {{ return b {n.v} a; }}\n'), (n.s, n.e, f'op{self.n}_({self.t(a)}, {self.t(b)})')], 'inline', w + ' as a function of its two sides, turned')
            fr = sorted(self.ids(n) & (set(self.locals) | {p[1] for p in self.params})); ts = []
            for x in fr:
                y = next((self.local_type(self.type(z)) for z in walk(n) if z.kind == 'id' and z.v == x), None); ts.append(y and f'{y}{x}')
            if fr and all(ts): self.add([(0, 0, f'static __inline {q} calc{self.n}_({", ".join(ts)}) {{ return {T}; }}\n'), (n.s, n.e, f'calc{self.n}_({", ".join(fr)})')], 'inline', w + ' as a function of its variables')
    # ---- statements
    def g_block(self, n):
        K = n.k; m = len(K)
        def span(x): return (x.s, x.e)
        for i in range(m):
            a = K[i]
            if a.kind == 'label': continue
            for j in range(i + 1, min(m, i + 9)):     # a behind K[j]
                if K[j].kind == 'label': break
                kind = 'decl' if a.kind == 'decl' else 'order'
                if a.kind == 'decl' and K[j].kind != 'decl' and self.case.sfx == '.c' and self.case.sfx != '.cpp': break
                if j == i + 1: self.add([(a.s, a.e, self.t(K[j])), (K[j].s, K[j].e, self.t(a))], kind, f'{self.t(a)[:50]} <-> {self.t(K[j])[:40]}'); 
                else:
                    self.add([(a.s, a.e, ''), (K[j].e, K[j].e, '\n' + self.ind(K[j]) + self.t(a))], kind, f'{self.t(a)[:50]} behind {self.t(K[j])[:40]}')
                    if a.kind != 'decl' or True: self.add([(K[j].s, K[j].e, ''), (a.s, a.s, self.t(K[j]) + '\n' + self.ind(a))], kind, f'{self.t(K[j])[:50]} in front of {self.t(a)[:40]}') if K[j].kind == a.kind or a.kind != 'decl' and K[j].kind != 'decl' else None
        # stretches of statements in a block of their own
        first = next((i for i in range(m) if K[i].kind != 'decl'), m)
        for i in range(first, m):
            for j in (i, i + 1, i + 2, i + 4):
                if j < m and not any(x.kind in ('label', 'decl') for x in K[i:j + 1]) and not (i == first and j == m - 1) and not (i == j and K[i].kind != 'expr'): self.add([(K[i].s, K[i].s, '{ '), (K[j].e, K[j].e, ' }')], 'decl', f'a block around {self.t(K[i])[:40]} ... {self.t(K[j])[:30]}')
        for i in range(m - 1):     # x = ..; x op= ..  -> one line; a = E; b = E -> a = b = E
            a, b = K[i], K[i + 1]
            if a.kind == b.kind == 'expr' and a.k[0].kind == b.k[0].kind == 'asg':
                p, q = a.k[0], b.k[0]
                if p.v == '=' and self.norm(self.t(p.k[0])) == self.norm(self.t(q.k[0])) and len(q.v) == 2 and q.v != '==': self.add([(a.s, b.e, f'{self.t(p.k[0])} = {self.P(p.k[1])} {q.v[0]} {self.P(q.k[1])};')], 'assign', self.t(a)[:40] + ' ' + self.t(b)[:40])
                if p.v == q.v == '=' and self.norm(self.t(p.k[1])) == self.norm(self.t(q.k[1])): self.add([(a.s, b.e, f'{self.t(p.k[0])} = {self.t(q.k[0])} = {self.t(p.k[1])};')], 'assign', self.t(a)[:40] + ' chained'); self.add([(a.s, b.e, f'{self.t(q.k[0])} = {self.t(p.k[0])} = {self.t(p.k[1])};')], 'assign', self.t(a)[:40] + ' chained, turned')
            if a.kind == 'if' and b.kind == 'if' and a.k[2] is None and b.k[2] is None:
                self.add([(b.s, b.s, 'else ')], 'if', 'else in front of ' + self.t(b)[:40])
                if self.norm(self.t(a.k[1])) == self.norm(self.t(b.k[1])): self.add([(a.s, b.e, f'if ({self.t(a.k[0])} || {self.t(b.k[0])}) {self.t(a.k[1])}')], 'if', 'joined ' + self.t(b)[:40])
            if a.kind == 'expr' and b.kind == 'if' and b.k[2] is not None:   # what stands in front, at the beginning of both branches
                self.add([(a.s, a.e, '')] + [(z.s, z.e, self.front(z, self.t(a))) for z in b.k[1:]], 'if', f'{self.t(a)[:40]} at the beginning of both branches')
            if a.kind == 'if' and b.kind in ('expr', 'return'):   # a tail in both branches; or an else around what follows
                x, y = a.k[1], a.k[2]; tx = self.t(b); i_ = self.ind(a)
                if y is not None: self.add([(x.s, x.e, self.into(x, tx)), (y.s, y.e, self.into(y, tx)), (b.s, b.e, '')], 'if', f'{tx[:40]} in both branches')
                else: self.add([(x.s, x.e, self.into(x, tx) + f'\n{i_}else {tx}'), (b.s, b.e, '')], 'if', f'{tx[:40]} in both branches')
            if a.kind == 'if' and a.k[2] is None and self.leaves(a.k[1]) and b.kind != 'decl': e = K[-1].e; self.add([(b.s, b.s, 'else { '), (e, e, ' }')], 'if', 'else behind ' + self.t(a)[:40]) if not any(x.kind == 'label' for x in K[i:]) else None
        if m and K[-1].kind == 'if' and K[-1].k[2] is None and n is self.root and K[-1].k[1].kind == 'block': a = K[-1]; self.add([(a.s, a.e, f'if (!{self.P(a.k[0]) if a.k[0].kind not in ("bin",) else "(" + self.t(a.k[0]) + ")"}) return;\n    {self.t(a.k[1])}')], 'if', 'early way out')
        if m > 1 and n is self.root and K[-1].kind == 'return' and K[-2].kind == 'if' and K[-2].k[2] is None:
            a = K[-2]; self.add([(a.s, a.e, f'if (!({self.t(a.k[0])})) {self.t(K[-1])}\n    {self.t(a.k[1])}')], 'if', 'early way out')
            self.add([(a.k[1].s, a.k[1].e, self.into(a.k[1], self.t(K[-1])))], 'if', 'a return of its own')
    def leaves(self, n):
        while n.kind == 'block' and n.k: n = n.k[-1]
        return n.kind in ('return', 'break', 'continue', 'goto')
    def front(self, x, s): return '{ ' + s + self.f[x.s + 1:x.e] if x.kind == 'block' else '{ ' + s + ' ' + self.t(x) + ' }'
    def into(self, x, s): return self.f[x.s:x.e - 1].rstrip() + ' ' + s + ' }' if x.kind == 'block' else '{ ' + self.t(x) + ' ' + s + ' }'
    def g_if(self, n):
        c, a, b = n.k; C = self.t(c); w = f'if ({C[:50]})'; bl = n.up.kind == 'block'
        q = c
        while q.kind == 'paren': q = q.k[0]
        neg = f'{self.t(q.k[0])} {NEG[q.v]} {self.t(q.k[1])}' if q.kind == 'bin' and q.v in NEG else self.t(q.k[0]) if q.kind == 'un' and q.v == '!' else f'!{self.P(q)}'
        X = self.t(a) if a.kind == 'block' else '{ ' + self.t(a) + ' }'
        if b is not None:
            Y = self.t(b) if b.kind == 'block' else '{ ' + self.t(b) + ' }'; self.add([(n.s, n.e, f'if ({neg}) {Y} else {X}')], 'if', w + ' turned')
            sa, sb = [z.k[0] if z.kind == 'block' and len(z.k) == 1 else z for z in (a, b)]
            if sa.kind == sb.kind == 'expr' and sa.k[0].kind == sb.k[0].kind == 'asg' and sa.k[0].v == sb.k[0].v and self.norm(self.t(sa.k[0].k[0])) == self.norm(self.t(sb.k[0].k[0])): self.add([(n.s, n.e, f'{self.t(sa.k[0].k[0])} {sa.k[0].v} {C} ? {self.t(sa.k[0].k[1])} : {self.t(sb.k[0].k[1])};')], 'if', w + ' as ? :')
            if sa.kind == sb.kind == 'expr' and sa.k[0].kind == 'asg' and bl and self.t(sa.k[0].k[0]) == self.t(sb.k[0].k[0] if sb.k[0].kind == 'asg' else sb): self.add([(n.s, n.e, f'{self.t(sb)}\n{self.ind(n)}if ({C}) {self.t(sa)}')], 'if', w + ' the else first'); self.add([(n.s, n.e, f'{self.t(sa)}\n{self.ind(n)}if ({neg}) {self.t(sb)}')], 'if', w + ' the then first')
            if bl and self.leaves(a): self.add([(n.s, n.e, f'if ({C}) {self.t(a)}\n{self.ind(n)}{self.t(b)}')], 'if', w + ' without else')
            if bl and a.kind == b.kind == 'block' and a.k and b.k and self.norm(self.t(a.k[-1])) == self.norm(self.t(b.k[-1])): self.add([(a.k[-1].s, a.k[-1].e, ''), (b.k[-1].s, b.k[-1].e, ''), (n.e, n.e, '\n' + self.ind(n) + self.t(a.k[-1]))], 'if', w + ' the common end behind')
            if bl and a.kind == b.kind == 'block' and a.k and b.k and self.norm(self.t(a.k[0])) == self.norm(self.t(b.k[0])): self.add([(a.k[0].s, a.k[0].e, ''), (b.k[0].s, b.k[0].e, ''), (n.s, n.s, self.t(a.k[0]) + '\n' + self.ind(n))], 'if', w + ' the common beginning in front')
        else:
            if q.kind == 'bin' and q.v == '&&': self.add([(c.s, c.e, self.t(q.k[0])), (a.s, a.s, f'if ({self.t(q.k[1])}) ')], 'if', w + ' nested')
            if q.kind == 'bin' and q.v == '||' and bl: self.add([(n.s, n.e, f'if ({self.t(q.k[0])}) {self.t(a)}\n{self.ind(n)}else if ({self.t(q.k[1])}) {self.t(a)}')], 'if', w + ' twice')
            z = a.k[0] if a.kind == 'block' and len(a.k) == 1 else a
            if z.kind == 'if' and z.k[2] is None: self.add([(n.s, n.e, f'if ({self.P(c) if c.kind == "bin" and c.v == "||" else C} && {self.P(z.k[0]) if z.k[0].kind == "bin" and z.k[0].v == "||" else self.t(z.k[0])}) {self.t(z.k[1])}')], 'if', w + ' joined')
            if a.kind == 'block' and n.up.kind == 'block' and n.up.up is not None and n.up.up.kind in ('for', 'while') and n is n.up.k[-1]: self.add([(n.s, n.e, f'if ({neg}) continue;\n{self.ind(n)}{self.t(a)}')], 'if', w + ' as continue')
        if c.kind in ('id', 'mem', 'call', 'idx'): self.add([(c.s, c.e, f'{C} != 0')], 'if', w)
        if q.kind == 'bin' and q.v == '!=' and self.t(q.k[1]) == '0': self.add([(c.s, c.e, self.t(q.k[0]))], 'if', w)
        if q.kind == 'bin' and q.v == '==' and self.t(q.k[1]) == '0': self.add([(c.s, c.e, '!' + self.P(q.k[0]))], 'if', w)
    def g_for(self, n):
        a, c, s, b = n.k; A = self.t(a) + '; ' if a else ''; C = self.t(c) if c else '1'; S = ' ' + self.t(s) + ';' if s else ''; w = self.f[n.s:b.s][:60]; B = self.f[b.s + 1:b.e - 1].rstrip() if b.kind == 'block' else ' ' + self.t(b); bl = n.up.kind == 'block'
        for t, l in ((f'{A}while ({C}) {{{B}{S} }}', 'while'), (f'{A}do {{{B}{S} }} while ({C});', 'do'), (f'{A}for (;;) {{ if (!({C})) break;{B}{S} }}', 'for (;;)'), (f'{A}for (; {C}; {self.t(s) if s else ""}) {self.t(b)}', 'the start in front'), (f'{A}if ({C}) do {{{B}{S} }} while ({C});', 'if, do')): self.add([(n.s, n.e, t if bl else '{ ' + t + ' }')], 'loop', w + ' -> ' + l)
        m = re.fullmatch(r'(\w+) = 0', self.t(a)) if a else None; k = re.fullmatch(r'(\w+) < (\w+)', C)
        if m and k: self.add([(c.s, c.e, f'{k[1]} != {k[2]}')], 'loop', w + ' !='); self.add([(c.s, c.e, f'{k[1]} <= {k[2]} - 1')], 'loop', w + ' <=') ; self.add([(c.s, c.e, f'{k[2]} > {k[1]}')], 'loop', w + ' turned')
    def g_while(self, n):
        c, b = n.k; C = self.t(c); B = self.f[b.s + 1:b.e - 1].rstrip() if b.kind == 'block' else ' ' + self.t(b); w = self.f[n.s:b.s][:60]
        for t, l in ((f'for (; {C};) {self.t(b)}', 'for'), (f'if ({C}) {{ do {{{B} }} while ({C}); }}', 'if, do'), (f'for (;;) {{ if (!({C})) break;{B} }}', 'for (;;)')): self.add([(n.s, n.e, t)], 'loop', w + ' -> ' + l)
        if b.kind == 'block' and b.k and b.k[-1].kind == 'expr': z = b.k[-1]; self.add([(n.s, n.e, f'for (; {C}; {self.t(z)[:-1]}) {{{self.f[b.s + 1:z.s].rstrip()} }}')], 'loop', w + ' -> for with the step')
    def g_do(self, n):
        b, c = n.k; C = self.t(c); w = 'do ... while (' + C[:50] + ')'
        if b.kind == 'block': B = self.f[b.s + 1:b.e - 1].rstrip(); self.add([(n.s, n.e, f'for (;;) {{{B} if (!({C})) break; }}')], 'loop', w + ' -> for (;;)'); self.add([(n.s, n.e, f'while ({C}) {self.t(b)}')], 'loop', w + ' -> while')
    def g_return(self, n):
        if n.k and n.k[0].kind not in ('id', 'num'):
            sig = re.sub(r'\b(static|__inline|__forceinline|inline|const)\b', '', self.f[max(self.f.rfind('}\n', 0, self.root.s) + 1, 0):self.root.s]); m = re.search(r'([\w ]+?[\s*]+)[\w:~]+\s*\(', sig)
            if m and self.top() <= n.s: ty = m[1].strip(); self.add([(self.top(), self.top(), f'\n    {ty} t{self.n}_;'), (n.s, n.e, (f't{self.n}_ = {self.t(n.k[0])}; return t{self.n}_;' if n.up.kind == 'block' else f'{{ t{self.n}_ = {self.t(n.k[0])}; return t{self.n}_; }}'))], 'temp', self.t(n)[:50])
        if n.k:
            for v in self.locals:
                if re.fullmatch(r'r|ret|rtv|result|flag', v): self.add([(n.s, n.e, (f'{v} = {self.t(n.k[0])}; return {v};' if n.up.kind == 'block' else f'{{ {v} = {self.t(n.k[0])}; return {v}; }}'))], 'temp', self.t(n)[:50] + ' through ' + v)
    # ---- variables
    def variables(self):
        top = self.top()
        for v, L in self.locals.items():
            if len(L) != 1: continue
            d, x = L[0]; nm, star, arr = x.v; U = [u for u in self.uses.get(v, [])]; W = [u for u in U if self.lvalue(u) and not (u.up.kind == 'un' and u.up.v == '&')]; T = d.v + ' ' + star
            whole = (d.s, d.e, '') if len(d.k) == 1 else None
            if whole is None:     # out of a common declaration
                i = d.k.index(x); cut = (d.k[i - 1].e, x.e, '') if i else (x.s, d.k[1].s, ''); self.add([cut, (d.e, d.e, f'\n{self.ind(d)}{T}{self.f[x.s + len(star):x.e]};')], 'decl', f'{v} declared by itself, behind'); self.add([cut, (d.s, d.s, f'{T}{self.f[x.s + len(star):x.e]};\n{self.ind(d)}')], 'decl', f'{v} declared by itself, in front')
                if i: self.add([(d.k[0].s, d.k[0].e, self.t(x)), (x.s, x.e, self.t(d.k[0]))], 'decl', f'{v} first in its declaration')
                if i and i + 1 < len(d.k) or i == 0: self.add([(x.s, x.e, self.t(d.k[i + 1])), (d.k[i + 1].s, d.k[i + 1].e, self.t(x))], 'decl', f'{v} <-> the next in its declaration')
            rm = whole or cut
            if x.k and x.k[0].kind != 'init' and d.up.kind == 'block':     # the value later
                E = self.t(x.k[0]); e = d.e
                for q in d.up.k:
                    if q.kind == 'decl' and q.s >= d.s: e = q.e
                self.add([(x.s, x.e, star + nm), (e, e, f'\n{self.ind(d)}{nm} = {E};')], 'decl', f'{v} gets its value behind the declarations')
                fu = min([u.s for u in U] or [0])
                for q in d.up.k:
                    if q.s <= fu < q.e and q.kind != 'decl': self.add([(x.s, x.e, star + nm), (q.s, q.s, f'{nm} = {E};\n{self.ind(q)}')], 'decl', f'{v} gets its value where it is first used')
            if not x.k:
                b = d.up; st = [q for q in b.k if q.kind != 'decl' and any(q.s <= u.s < q.e for u in U)]
                if arr == '' and st and st[0].kind == 'expr' and st[0].k[0].kind == 'asg' and st[0].k[0].v == '=' and self.t(st[0].k[0].k[0]) == v and not (self.ids(st[0].k[0].k[1]) & {v}):   # the value at the declaration
                    self.add([(x.s, x.e, f'{star}{nm} = {self.t(st[0].k[0].k[1])}'), (st[0].s, st[0].e, '')], 'decl', f'{v} gets its value at its declaration')
                if len(st) == 1:   # into the inner block that uses it
                    z = st[0]
                    while True:
                        c = [q for q in walk(z) if q.kind == 'block' and q is not z and all(q.s < u.s < q.e for u in U)]
                        if not c: break
                        z = c[0]; self.add([rm, (z.s + 1, z.s + 1, f'\n{self.ind(z)}    {T}{nm}{arr};')], 'decl', f'{v} into an inner block')
                if len(st) > 1 and b.kind == 'block' and not any(q.kind in ('label', 'decl') for q in b.k[b.k.index(st[0]):b.k.index(st[-1]) + 1]): self.add([rm, (st[0].s, st[0].s, f'{{ {T}{nm}{arr}; '), (st[-1].e, st[-1].e, ' }')], 'decl', f'{v} in a block around its uses')
            if d.up is not self.root and d.up.kind == 'block' and not x.k: self.add([rm, (top, top, f'\n    {T}{nm}{arr};')], 'decl', f'{v} at the top of the function') if top <= d.s else None
            if d.up.kind == 'block' and not x.k and d.up.up is not None and d.up is not self.root:
                q = d.up.up
                while q is not None and q.kind != 'block': q = q.up
                if q is not None: e = [z.e for z in q.k if z.kind == 'decl' and z.e < d.s]; p = e[-1] if e else q.s + 1; self.add([rm, (p, p, f'\n{self.ind(d)[4:]}{T}{nm}{arr};')], 'decl', f'{v} one block further out')
            if arr == '' and star == '':
                b = d.v.strip(); C = {'int': ('u32', 's16', 'long'), 'u32': ('int',), 'unsigned int': ('int',), 'short': ('int', 'u16'), 's16': ('int', 'u16'), 'u16': ('int', 's16'), 'u8': ('int', 's8', 'u32'), 'char': ('int',), 'float': ('double',), 'BOOL': ('int',), 'unsigned char': ('int',), 'unsigned short': ('int',)}.get(b, ())
                for q in C: self.add([rm, (d.s, d.s, f'{q} {self.t(x)};\n{self.ind(d)}')], 'type', f'{v}: {q}') if len(d.k) > 1 else self.add([(d.s, x.s, q + ' ')], 'type', f'{v}: {q}')
            if arr and re.search(r'\[4\]$', arr) and d.v.strip() == 'float' and not x.k: self.add([(d.s, d.e, f'sgVec4 {nm}{arr[:-3]};')], 'type', f'{v}: sgVec4') if whole else None
            if d.v.strip() == 'sgVec4' and arr == '': self.add([(d.s, d.e, f'float {nm}[4];')], 'type', f'{v}: float[4]') if whole else None
            # undo: a variable set once
            setter = None
            if x.k and not W: setter = (x.k[0], [rm])
            elif not x.k and len(W) == 1 and W[0].up.kind == 'asg' and W[0].up.v == '=' and W[0].up.up.kind == 'expr': setter = (W[0].up.k[1], [rm, (W[0].up.up.s, W[0].up.up.e, '' if W[0].up.up.up.kind == 'block' else ';')])
            if setter and arr == '' and not any(u.up.kind == 'un' and u.up.v == '&' for u in U) and setter[0].kind != 'init':
                E = self.P(setter[0]); us = [u for u in U if u not in W]
                if us: self.add(setter[1] + [(u.s, u.e, E) for u in us], 'undo', f'{v} -> {E[:50]}')
                if len(us) > 1:
                    for u in us: self.add([(u.s, u.e, E)], 'undo', f'{v} -> {E[:40]} in {self.around(u)[:40]}')
            # two for one: from each further assignment on a variable of its own
            S = [u for u in W if u.up.kind == 'asg' and u.up.v == '=' and u.up.up.kind == 'expr' and not (self.ids(u.up.k[1]) & {v})]
            if arr == '' and len(S) + (1 if x.k else 0) > 1:
                for k, u in enumerate(S):
                    if k == 0 and not x.k: continue
                    nx = S[k + 1].s if k + 1 < len(S) else len(self.f); nv = f'{v}{self.n}'; self.add([(d.e, d.e, f'\n{self.ind(d)}{T}{nv};')] + [(z.s, z.e, nv) for z in U if u.s <= z.s < nx], 'two', f'{v} set again in line {self.f[:u.s].count(chr(10)) + 1}: another variable')
        V = [(v, L[0]) for v, L in self.locals.items() if len(L) == 1]
        for i, (a, (da, xa)) in enumerate(V):       # one for two
            for b, (db, xb) in V[i + 1:]:
                if (da.v, xa.v[1], xa.v[2]) == (db.v, xb.v[1], xb.v[2]) and not xb.k:
                    for keep, gone, d, x in ((a, b, db, xb), (b, a, da, xa)):
                        if x.k: continue
                        z = next(q for q in d.k if q is x); rm = (d.s, d.e, '') if len(d.k) == 1 else ((d.k[d.k.index(z) - 1].e, z.e, '') if d.k.index(z) else (z.s, d.k[1].s, ''))
                        self.add([rm] + [(u.s, u.e, keep) for u in self.uses.get(gone, [])], 'two', f'{keep} also for {gone}')
        for ty, p in self.params:      # a parameter through a copy, or changed in place
            if '(' in ty or not self.uses.get(p): continue
            nv = f'{p}{self.n}'; self.add([(self.root.s + 1, self.root.s + 1, f'\n    {ty}{"" if ty.endswith("*") else " "}{nv} = {p};')] + [(u.s, u.e, nv) for u in self.uses[p]], 'temp', f'the parameter {p} copied')
            t = ty.strip()
            for v, (d, x) in V:
                if x.v[2] == '' and (d.v + ' ' + x.v[1]).replace(' ', '') == t.replace(' ', '') and x.k: rm = (d.s, d.e, '') if len(d.k) == 1 else None; e = max(q.e for q in d.up.k if q.kind == 'decl') if d.up.kind == 'block' else None; self.add([rm, (e, e, f'\n    {p} = {self.t(x.k[0])};')] + [(u.s, u.e, p) for u in self.uses.get(v, [])], 'two', f'the parameter {p} also for {v}') if rm and e else None
    def dead(self):
        t = self.top()
        for s in ('int d_;', 'float d_;', 'sgVec4 d_;', 'sgMat4 d_;', 'float d_[4];', 'int d_ = 0;', 'float d_ = 0.0f;', 'float d_ = 1.0f;', 'int d_ = 1;'):
            s = s.replace('d_', f'd{self.n}_'); self.add([(t, t, '\n    ' + s)], 'dead', s + ' at the top'); self.add([(self.root.s + 1, self.root.s + 1, '\n    ' + s)], 'dead', s + ' first')
        for n in self.nodes:
            if n.kind == 'expr' and n.up.kind == 'block':
                for s in ('{ float d_ = 1.0f; }', '{ int d_ = 0; }', '{ }'): self.add([(n.s, n.s, s + ' ')], 'dead', f'{s} in front of {self.t(n)[:50]}')
        for v, L in self.locals.items():
            d, x = L[0]
            if len(L) == 1 and x.v[2] == '' and not x.k and x.v[1] == '' and d.v.strip() in ('int', 'float', 'u32', 'short', 'u8', 's16', 'u16') and d.up.kind == 'block': self.add([(x.e, x.e, ' = 0')], 'dead', f'{v} = 0 at its declaration'); self.add([(max(q.e for q in d.up.k if q.kind == 'decl'),) * 2 + (f'\n{self.ind(d)}{v} = 0;',)], 'dead', f'{v} = 0 behind the declarations')
            if len(L) == 1 and x.v[2] == '' and not x.k and x.v[1]: self.add([(x.e, x.e, ' = 0')], 'dead', f'{v} = 0 at its declaration')
def apply(f, ed):
    out = []; at = len(f); last = None
    for k, (s, e, new) in sorted(enumerate(ed), key=lambda x: (-x[1][0], -x[1][1], -x[0])):
        if e > at: return None
        out += [f[e:at], new]; at = s
    out.append(f[:at]); return ''.join(reversed(out))
class Search:
    def __init__(self, src, fn, natural=False, seed=1, say=print, text=None, kinds=()):
        self.kinds = kinds; self.c = trial.Case(src, fn); self.source = self.c.func; self.c.func = text or self.c.func; self.tn = cread.typenames(R, self.c.text); self.natural = natural; self.say = say; self.rnd = random.Random(seed)
        r = self.c.reduce(); self.base = self.c.score(r); self.codes = {self.key(r): (self.base, self.c.func, ())}; self.texts = {self.c.func}; self.built = self.failed = 0; self.expanded = set(); self.hits = []; self.known = {}; self.same = []
        self.learn(self.c.func)
    def learn(self, f):
        try:
            for (s, e), t in cread.types(self.c, f, trial.tmp()).items(): self.known.setdefault(Mut.norm(f[s:e]), t)
        except Exception: pass
    @staticmethod
    def key(r): return hash((r[0], tuple(x[0] for x in r[1])))
    def muts(self, f):
        try: M = Mut(self.c, f, self.tn, self.known).M
        except (cread.Bad, RecursionError): return []
        return [m for m in M if not (self.natural and m[1] in UNNATURAL) and (not self.kinds or m[1] in self.kinds)]
    def run(self, L):
        """L: [(text, labels)]; builds them, keeps the best text for each different code; returns [(score, text, labels, new code?)]"""
        L = [x for x in L if x[0] is not None and x[0] not in self.texts]; u = {}
        for f, l in L: u.setdefault(f, l)
        self.texts.update(u); L = list(u.items()); out = []
        for (f, l), r in zip(L, self.c.build([self.c.make(f) for f, _ in L])):
            self.built += 1
            if r[0] is None: self.failed += 1; continue
            s = self.c.score(r); k = self.key(r); new = k not in self.codes
            if new or len(l) < len(self.codes[k][2]): self.codes[k] = (s, f, l)
            out.append((s, f, l, new))
            if s[1] == 0 and len(r[0]) == len(self.c.game) and len(self.hits) < 12:
                w = self.c.whole(f)
                if w and w[1] == 0: self.hits.append((f, l)); self.say(f'  MATCH in the whole file: {" + ".join(f"{a}: {b}" for a, b in l)}')
        return out
    def singles(self, f, l, cap=None):
        M = self.muts(f)
        if cap and len(M) > cap: M = self.rnd.sample(M, cap)
        return [(apply(f, m[0]), l + ((m[1], m[2]),)) for m in M]
    def chain(self, f, l, k):
        for _ in range(k):
            M = self.muts(f)
            if not M: break
            K = {}
            for m in M: K.setdefault(m[1], []).append(m)
            m = self.rnd.choice(K[self.rnd.choice(sorted(K))]); g = apply(f, m[0])     # every kind equally often
            if g is None: continue
            f = g; l = l + ((m[1], m[2]),)
        return f, l
    def best(self, n=10): return sorted(self.codes.values(), key=lambda x: (x[0][1] != 0, x[0], len(x[2])))[:n]
    def go(self, minutes, stop=1):
        t0 = time.time(); end = t0 + 60 * minutes; first = self.run(self.singles(self.c.func, ())); self.first = first
        self.same = [(f, l) for s, f, l, n in first if s == self.base]
        self.say(f'{self.c.fn}: base {self.base[1]} bytes, far {self.base[0]}; {len(first)} single changes built, {self.failed} do not build, {len({self.c.func}) and len(self.codes)} different codes; best {self.best(1)[0][0][::-1]}  ({time.time() - t0:.0f} s)')
        while time.time() < end and len(self.hits) < stop:
            L = sorted(((s, len(l), i, f, l) for i, (s, f, l) in enumerate(self.codes.values())), key=lambda x: x[:3]); todo = [x for x in L if x[3] not in self.expanded]
            if todo and self.rnd.random() < 0.6:     # the best form not yet looked around
                x = todo[0]; self.expanded.add(x[3]); self.learn(x[3]); batch = self.singles(x[3], x[4], 1200)
            else:                                    # random sets from one of the best, or from the text as it is
                batch = []
                for _ in range(240):
                    x = self.rnd.choice(L[:12]) if self.rnd.random() < 0.6 else (0, 0, 0, self.c.func, ()); batch.append(self.chain(x[3], x[4], self.rnd.choice((1, 2, 2, 3, 3, 4, 6))))
            for k in range(0, len(batch), 240):
                self.run(batch[k:k + 240])
                if time.time() > end or len(self.hits) >= stop: break
        self.secs = time.time() - t0; return self.best()
    def shorten(self, f):
        """a match with as few changed lines as possible: takes back every stretch of changed lines that is not needed"""
        while True:
            a = self.source.split('\n'); b = f.split('\n'); O = [o for o in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if o[0] != 'equal']; L = []
            if len(O) < 2: return f
            for t, i, j, k, l in O: L.append('\n'.join(b[:k] + a[i:j] + b[l:]))
            r = self.c.build([self.c.make(x) for x in L]); ok = [x for x, q in zip(L, r) if q[0] is not None and self.c.score(q)[1] == 0 and len(q[0]) == len(self.c.game)]
            if not ok: return f
            f = ok[0]
    def diff(self, f): return ''.join(x + '\n' for x in difflib.unified_diff(self.source.split('\n'), f.split('\n'), 'in the source', 'tried', lineterm='', n=1))
    def write(self, out):
        out.mkdir(parents=True, exist_ok=True)
        for x in out.glob('best*'): x.unlink()
        B = [((0, 0), self.shorten(f), l) for f, l in self.hits] + [x for x in self.best(8) if x[0][1]]; T = [f'{self.c.fn} ({self.c.rel}, {self.c.addr:#x}): in the source {self.base[1]} bytes differ (far {self.base[0]}); {self.built} forms built, {self.failed} did not build, {len(self.codes)} different codes, {len(self.hits)} matches']
        for i, (s, f, l) in enumerate(B, 1): T.append(f'{i}: {s[1]} bytes (far {s[0]}): ' + ' + '.join(f'{a}: {b}' for a, b in l)); (out / f'best-{i}{self.c.sfx}').write_text(f + '\n', errors='surrogateescape'); (out / f'best-{i}.diff').write_text(self.diff(f), errors='surrogateescape')
        (out / 'best.txt').write_text('\n'.join(T) + '\n', errors='surrogateescape'); return T
if __name__ == '__main__':
    import argparse
    ap = argparse.ArgumentParser(); ap.add_argument('file'); ap.add_argument('function'); ap.add_argument('-m', type=float, default=5); ap.add_argument('-1', dest='one', action='store_true'); ap.add_argument('-u', action='store_true'); ap.add_argument('-o'); ap.add_argument('-s', type=int, default=1); ap.add_argument('-n', type=int, default=1, help='go on until so many matches are found'); ap.add_argument('-k', default='', help='only these kinds of change, with commas'); ap.add_argument('-t', help='start from this wording of the function (a best-1.c)'); A = ap.parse_args()
    S = Search(A.file, A.function, A.u, A.s, lambda x: print(x, flush=True), pathlib.Path(A.t).read_text(errors='surrogateescape').rstrip('\n') if A.t else None, tuple(x for x in A.k.split(',') if x)); S.go(0 if A.one else A.m, A.n)
    if A.one:
        K = {}
        for s, f, l, n in S.first:
            if s != S.base: K.setdefault(l[0][0], []).append((s, l[0][1]))
        for k, v in sorted(K.items()): print(f'{k}: {len(v)} change the code'); [print(f'    {s[1]:5} bytes, far {s[0]:4}: {w}') for s, w in sorted(v)[:8]]
    out = R / (A.o or 'build/search/' + A.function.replace('::', '.')); print('\n'.join(S.write(out))); print(f'in {out.relative_to(R)}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
