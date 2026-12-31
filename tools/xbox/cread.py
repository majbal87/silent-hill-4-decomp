"""cread.py: reads the text of one C (or simple C++) function into statements and expressions, each with its place in the text, for mutate.py.
It knows what this project's sources use and no more; a statement it does not understand becomes `raw` and is left alone.
types(case, func) asks clang (Xcode's) for the type of every expression, by place in the text."""
import re, json, subprocess, pathlib
KW = {'if', 'else', 'for', 'while', 'do', 'switch', 'case', 'default', 'return', 'break', 'continue', 'goto', 'sizeof'}
BUILTIN = {'void', 'char', 'short', 'int', 'long', 'float', 'double', 'signed', 'unsigned', 'const', 'volatile', 'static', 'register', 'struct', 'union', 'enum', '__int64', 'bool', 'extern', '__declspec'}
TOK = re.compile(r'(?P<ws>\s+|//[^\n]*|/\*.*?\*/)|(?P<str>"(?:\\.|[^"\\])*")|(?P<chr>\'(?:\\.|[^\'\\])*\')|(?P<num>0[xX][0-9a-fA-F]+[uUlL]*|(?:\d+\.\d*|\.\d+|\d+)(?:[eE][-+]?\d+)?(?:[fFlLuU]|i64|ui64)*)|(?P<id>[A-Za-z_]\w*(?:::[A-Za-z_~]\w*)*)|(?P<op><<=|>>=|\.\.\.|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|[-+*/%&|^~!<>=?:;,.(){}\[\]#\\])', re.S)
class N:
    __slots__ = ('kind', 's', 'e', 'k', 'v', 'up')
    def __init__(self, kind, s, e, k=(), v=None): self.kind, self.s, self.e, self.k, self.v, self.up = kind, s, e, list(k), v, None
    def __repr__(self): return f'{self.kind}[{self.s}:{self.e}]' + (f'<{self.v}>' if self.v else '') + (repr(self.k) if self.k else '')
def walk(n):
    yield n
    for c in n.k:
        if c is not None: yield from walk(c)
_types = {}
def typenames(root, extra=''):
    if not _types:
        t = ''.join(p.read_text(errors='replace') for p in (root / 'xbox/include').rglob('*.h'))
        _types['h'] = _scan(t)
    return _types['h'] | _scan(extra) | BUILTIN | {'BOOL', 'BYTE', 'WORD', 'DWORD', 'HRESULT', 'HANDLE', 'LONG', 'UINT', 'FLOAT', 'LPVOID', 'size_t', 'FILE', 'REFERENCE_TIME', 'ULONG'}
def _scan(t):
    t = re.sub(r'//[^\n]*|/\*.*?\*/', ' ', t, flags=re.S)
    return set(re.findall(r'typedef[^;{}]*?\b(\w+)\s*(?:\[[^\]]*\]\s*)*;', t)) | set(re.findall(r'\}\s*(?:\w+\s*,\s*\*\s*)?\**(\w+)\s*(?:\[[^\]]*\]\s*)*;', t)) | set(re.findall(r'typedef[^;{}]*?\(\s*(?:\w+\s*)?\*\s*(\w+)\s*\)', t)) | set(re.findall(r'\b(?:class|struct|union|enum)\s+(\w+)\s*[{:]', t))
class Bad(Exception): pass
class Reader:
    def __init__(self, text, types):
        self.t = text; self.types = types; self.T = []; i = 0
        while i < len(text):
            m = TOK.match(text, i)
            if not m: i += 1; continue
            if m.lastgroup != 'ws':
                if m[0] == '#' and re.search(r'(^|\n)[ \t]*$', text[max(0, i - 80):i]): i = text.find('\n', i); i = len(text) if i < 0 else i; continue
                self.T.append((m.lastgroup, m[0], i, m.end()))
            i = m.end()
        self.i = 0
    def p(self, n=0): return self.T[self.i + n][1] if self.i + n < len(self.T) else ''
    def kind(self, n=0): return self.T[self.i + n][0] if self.i + n < len(self.T) else ''
    def s(self): return self.T[self.i][2]
    def e(self): return self.T[self.i - 1][3]
    def eat(self, x=None):
        if self.i >= len(self.T) or x is not None and self.p() != x: raise Bad(f'{x} wanted, {self.p()} found at {self.T[self.i][2] if self.i < len(self.T) else "the end"}')
        self.i += 1; return self.T[self.i - 1]
    def istype(self, n=0): return self.kind(n) == 'id' and self.p(n) in self.types
    # ---- expressions
    def primary(self):
        s = self.s(); k = self.kind(); x = self.p()
        if x == '(':
            if self.istype(1):       # a cast, if only a type stands in the brackets
                j = self.i + 1
                while j < len(self.T) and (self.T[j][0] == 'id' and self.T[j][1] in self.types or self.T[j][1] == '*' or self.T[j][1] == '(' and self.T[j + 1][1] == '*'): 
                    if self.T[j][1] == '(':
                        d = 0
                        while True:
                            d += {'(': 1, ')': -1}.get(self.T[j][1], 0); j += 1
                            if d == 0: break
                        if self.T[j][1] == '(':
                            while True:
                                d += {'(': 1, ')': -1}.get(self.T[j][1], 0); j += 1
                                if d == 0: break
                        break
                    j += 1
                if self.T[j][1] == ')':
                    ty = self.t[self.T[self.i + 1][2]:self.T[j - 1][3]]; self.i = j + 1; a = self.unary(); return N('cast', s, a.e, [a], ty)
            self.eat('('); a = self.expr(); self.eat(')'); n = N('paren', s, self.e(), [a])
        elif x == '{':
            self.eat(); L = []
            while self.p() != '}':
                L.append(self.assign())
                if self.p() == ',': self.eat()
            self.eat('}'); return N('init', s, self.e(), L)
        elif x == 'sizeof':
            self.eat(); 
            if self.p() == '(':
                d = 0
                while True:
                    d += {'(': 1, ')': -1}.get(self.p(), 0); self.eat()
                    if d == 0: break
            else: self.unary()
            n = N('num', s, self.e(), v='sizeof')
        elif k in ('num', 'chr'): self.eat(); n = N('num', s, self.e(), v=x)
        elif k == 'str':
            while self.kind() == 'str': self.eat()
            n = N('str', s, self.e())
        elif k == 'id' and x not in KW: self.eat(); n = N('id', s, self.e(), v=x)
        else: raise Bad(f'{x} at {s}')
        while True:
            x = self.p()
            if x == '(':
                self.eat(); A = []
                while self.p() != ')':
                    A.append(self.assign())
                    if self.p() == ',': self.eat()
                self.eat(')'); n = N('call', s, self.e(), [n] + A)
            elif x == '[': self.eat(); a = self.expr(); self.eat(']'); n = N('idx', s, self.e(), [n, a])
            elif x in ('.', '->'): self.eat(); f = self.eat(); n = N('mem', s, self.e(), [n], x + f[1])
            elif x in ('++', '--'): self.eat(); n = N('post', s, self.e(), [n], x)
            else: return n
    def unary(self):
        x = self.p(); s = self.s()
        if x in ('-', '!', '~', '*', '&', '+', '++', '--') and self.kind() == 'op': self.eat(); a = self.unary(); return N('un', s, a.e, [a], x)
        return self.primary()
    PREC = {'*': 10, '/': 10, '%': 10, '+': 9, '-': 9, '<<': 8, '>>': 8, '<': 7, '>': 7, '<=': 7, '>=': 7, '==': 6, '!=': 6, '&': 5, '^': 4, '|': 3, '&&': 2, '||': 1}
    def binary(self, lo=1):
        a = self.unary()
        while self.kind() == 'op' and self.PREC.get(self.p(), 0) >= lo:
            op = self.p(); self.eat(); b = self.binary(self.PREC[op] + 1); a = N('bin', a.s, b.e, [a, b], op)
        return a
    def assign(self):
        a = self.binary()
        if self.p() == '?': self.eat(); b = self.expr(); self.eat(':'); c = self.assign(); return N('tern', a.s, c.e, [a, b, c])
        if self.p() in ('=', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '<<=', '>>='): op = self.p(); self.eat(); b = self.assign(); return N('asg', a.s, b.e, [a, b], op)
        return a
    def expr(self):
        a = self.assign()
        while self.p() == ',': self.eat(); b = self.assign(); a = N('comma', a.s, b.e, [a, b])
        return a
    # ---- statements
    def isdecl(self):
        if self.p() in ('static', 'const', 'struct', 'union', 'enum', 'register', 'unsigned', 'signed', 'extern', '__declspec'): return True
        if self.kind() == 'id' and self.kind(1) == 'id' and self.p() not in KW and self.p(1) not in KW and not self.istype(): self.types = self.types | {self.p()}
        if not self.istype(): return False
        j = 1
        while self.istype(j) and self.p(j + 1) not in ('=', ';', ',', '['): j += 1
        while self.p(j) == '*': j += 1
        return self.kind(j) == 'id' and self.p(j) not in KW and self.p(j + 1) in ('=', ';', ',', '[') or self.p(j) == '(' and self.p(j + 1) == '*'
    def decl(self):
        s = self.s(); i0 = self.i
        if self.p() in ('struct', 'union', 'enum') and '{' in (self.p(1), self.p(2)):      # a structure without a name of its own
            d = 0
            while True:
                x = self.p(); self.eat(); d += {'{': 1, '}': -1}.get(x, 0)
                if x == '}' and d == 0: break
        while self.istype() or self.p() == '__declspec':
            if self.p() == '__declspec':
                self.eat(); d = 0
                while True:
                    d += {'(': 1, ')': -1}.get(self.p(), 0); self.eat()
                    if d == 0: break
                continue
            if self.i > i0 and self.p(1) in ('=', ';', ',', '['): break
            self.eat()
            if self.T[self.i - 1][1] in ('struct', 'union', 'enum'): self.eat()
        ty = self.t[s:self.e()]; L = []
        while True:
            ds = self.s(); st = ''
            while self.p() in ('*', 'const'): st += self.p(); self.eat()
            if self.kind() != 'id': raise Bad('declaration')
            nm = self.eat()[1]; ar = self.i
            while self.p() == '[': 
                self.eat()
                if self.p() != ']': self.expr()
                self.eat(']')
            arr = self.t[self.T[ar][2]:self.e()] if self.i > ar else ''; init = None
            if self.p() == '=': self.eat(); init = self.assign()
            L.append(N('var', ds, self.e(), [init] if init else [], (nm, st, arr)))
            if self.p() == ',': self.eat(); continue
            self.eat(';'); return N('decl', s, self.e(), L, ty)
    def stmt(self):
        i0 = self.i; s = self.s()
        try: return self.stmt_()
        except Bad:
            self.i = i0; d = 0      # raw: up to the end of the statement
            while True:
                x = self.p()
                if not x: raise
                if x in '({[': d += 1
                if x in ')}]': d -= 1
                if d < 0: raise
                self.eat()
                if d == 0 and x in (';', '}'): return N('raw', s, self.e())
    def body(self, L):
        while self.p() != '}': L.append(self.stmt())
    def stmt_(self):
        s = self.s(); x = self.p()
        if x == '{': self.eat(); L = []; self.body(L); self.eat('}'); return N('block', s, self.e(), L)
        if x == ';': self.eat(); return N('empty', s, self.e())
        if x == 'if':
            self.eat(); self.eat('('); c = self.expr(); self.eat(')'); a = self.stmt(); b = None
            if self.p() == 'else': self.eat(); b = self.stmt()
            return N('if', s, self.e(), [c, a, b])
        if x == 'while': self.eat(); self.eat('('); c = self.expr(); self.eat(')'); b = self.stmt(); return N('while', s, self.e(), [c, b])
        if x == 'do': self.eat(); b = self.stmt(); self.eat('while'); self.eat('('); c = self.expr(); self.eat(')'); self.eat(';'); return N('do', s, self.e(), [b, c])
        if x == 'for':
            self.eat(); self.eat('('); P = []
            for q in ';;)': P.append(None if self.p() == q else self.expr()); self.eat(q)
            b = self.stmt(); return N('for', s, self.e(), P + [b])
        if x == 'switch': self.eat(); self.eat('('); c = self.expr(); self.eat(')'); b = self.stmt(); return N('switch', s, self.e(), [c, b])
        if x == 'case':
            self.eat(); self.binary(); self.eat(':'); return N('label', s, self.e())
        if x == 'default' or self.kind() == 'id' and x not in KW and self.p(1) == ':': self.eat(); self.eat(':'); return N('label', s, self.e())
        if x == 'return': self.eat(); a = None if self.p() == ';' else self.expr(); self.eat(';'); return N('return', s, self.e(), [a] if a else [])
        if x in ('break', 'continue'): self.eat(); self.eat(';'); return N(x, s, self.e())
        if x == 'goto': self.eat(); self.eat(); self.eat(';'); return N('goto', s, self.e())
        if self.isdecl(): return self.decl()
        a = self.expr(); self.eat(';'); return N('expr', s, self.e(), [a])
def read(func, types):
    """the function's outer block; [(type, name)] of the parameters"""
    from trial import definitions
    r = Reader(func, types); d = 0; P = []; D = definitions(func); at = D[-1][0] if D else 0     # helpers and types may stand in front: the last definition counts
    while r.i < len(r.T) and r.T[r.i][2] < at: r.i += 1
    while r.p() != '{' or d: d += {'(': 1, ')': -1}.get(r.p(), 0); r.eat()
    sig = func[at:r.s()]; m = re.search(r'\((.*)\)\s*(?:const\s*)?$', re.sub(r'//[^\n]*|/\*.*?\*/', '', sig, flags=re.S), re.S)
    for q in (m[1].split(',') if m else []):
        z = re.match(r'\s*(.*?)(\w+)\s*(\[.*)?$', q, re.S)
        if z and z[1].strip(): P.append((z[1].strip() + (' *' if z[3] else ''), z[2]))
    b = r.stmt()
    def link(n):
        for c in n.k:
            if c is not None: c.up = n; link(c)
    link(b); return b, P
def types(case, func, tmpdir):
    """{(start, end): type} of the expressions, places relative to the function's text"""
    f = tmpdir / f'types{case.sfx}'; f.write_text(case.make(func), errors='surrogateescape'); base = len(case.pre.encode('utf-8', 'surrogateescape'))
    R = pathlib.Path(__file__).resolve().parent.parent.parent
    r = subprocess.run(['clang', '-target', 'i386-pc-windows-msvc', '-fms-extensions', '-w', '-ferror-limit=0', '-Ixbox/include', f'-I{case.path.parent}', '-Itoolchain/msvc7.1/Include', '-Itoolchain/msvc7.0/Include', '-fsyntax-only', '-Xclang', '-ast-dump=json', '-Xclang', f'-ast-dump-filter={case.fn}', str(f)], cwd=R, capture_output=True, text=True, errors='replace').stdout
    out = {}; dec = json.JSONDecoder(); i = 0; n = len(func.encode('utf-8', 'surrogateescape'))
    def loc(x): return x.get('expansionLoc', x)
    def go(o):
        t = o.get('type', {}); g = o.get('range', {}); b, e = loc(g.get('begin', {})), loc(g.get('end', {}))
        if 'offset' in b and 'offset' in e and t and not o['kind'].endswith('Decl'):
            k = (b['offset'] - base, e['offset'] + e.get('tokLen', 1) - base)
            if 0 <= k[0] < k[1] <= n and (k not in out or o['kind'] != 'ImplicitCastExpr'): 
                if o['kind'] not in ('ImplicitCastExpr',) or k not in out: out[k] = t['qualType'] if o['kind'] != 'ImplicitCastExpr' else out.get(k, t['qualType'])
        for c in o.get('inner', ()):
            if c: go(c)
    while True:
        i = r.find('{', i)
        if i < 0: break
        try: o, i = dec.raw_decode(r, i)
        except ValueError: break
        if any(c.get('kind') == 'CompoundStmt' for c in o.get('inner', ())): go(o)
    return out
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
