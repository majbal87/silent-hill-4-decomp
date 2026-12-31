"""Read the declarations of functions and variables out of the text of the Xbox tree, without a compiler. Made for tools/xbox/defined.py.
  Scan(folders)   .decls: [Decl(name, type, file, line, is it a definition?, static?, in C++?)]; .odd: [(file, line, text)] what could not be read
  show(type)      the type as text, with every typedef resolved
A type is a tuple: ('base', 'int' or 'struct x'), ('const', T), ('ptr', T), ('arr', length or None, T), ('fn', T, (parameters) or None for f(), convention).
How far it goes: it reads the text of each file as it stands. #if is not worked out except for `#if 0` (both ways of any other are read); names of macros that stand for a
type or a word are filled in, macros with arguments are not; the inside of functions is not read, so a declaration that stands in a function's body is found
by a plain search only (Scan.inner); classes of C++ are passed over: the compiler writes their types into the names, and defined.py sees those.
Usage as a program:  python3 -I tools/xbox/decls.py <name>     every declaration of it"""
import re, sys, pathlib, collections
R = pathlib.Path(__file__).resolve().parent.parent.parent
Decl = collections.namedtuple('Decl', 'name type file line body static cpp const')
TOK = re.compile(r'\s+|(?P<s>L?"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\')|(?P<n>\.?\d[\w.]*(?:(?<=[eE])[+-]\d+f?)?)|(?P<w>[A-Za-z_]\w*)|(?P<p>\.\.\.|::|->|<<|>>|.)', re.S)
BASE = set('void char short int long float double signed unsigned __int64 __int32 __int16 __int8 bool wchar_t'.split())
SKIP = set('extern register auto inline __inline __forceinline volatile __w64 mutable virtual explicit __unaligned'.split())
CONV = {'__cdecl': '', '__stdcall': '__stdcall', '__fastcall': '__fastcall', 'WINAPI': '__stdcall', 'CALLBACK': '__stdcall', 'APIENTRY': '__stdcall', 'STDMETHODCALLTYPE': '__stdcall', 'PASCAL': '__stdcall'}
class Odd(Exception): pass

def tidy(T):
    """a constant array is an array of constants"""
    if T[0] == 'const' and T[1][0] == 'arr': return ('arr', T[1][1], tidy(('const', T[1][2])))
    if T[0] == 'const' and T[1][0] == 'const': return tidy(T[1])
    return T[:-1] + (tidy(T[-1]),) if T[0] in ('const', 'ptr', 'arr') else T
def clean(t):
    """comments and preprocessor lines out, every line kept in its place; -> (text, {macro: what it stands for})"""
    t = re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', lambda m: m[0] if m[0][0] in '"\'' else re.sub(r'[^\n]', ' ', m[0]), t, flags=re.S)
    out = []; mac = {}; L = t.split('\n'); i = 0; off = []       # off: for each open #if: is this part left out?
    while i < len(L):
        l = L[i]
        if re.match(r'\s*#', l):
            j = i
            while L[j].endswith('\\') and j + 1 < len(L): j += 1
            whole = ' '.join(x.rstrip('\\') for x in L[i:j + 1]); m = re.match(r'\s*#\s*(\w+)\s*(.*)', whole)
            if m:
                if m[1] in ('if', 'ifdef', 'ifndef'): off.append(m[1] == 'if' and m[2].strip() == '0')
                elif m[1] in ('else', 'elif') and off: off[-1] = m[1] == 'else' and False
                elif m[1] == 'endif' and off: off.pop()
                elif m[1] == 'define' and not any(off):
                    d = re.match(r'(\w+)(\(?)\s*(.*)', m[2])
                    if d and not d[2]: mac[d[1]] = d[3].strip()
            out += [''] * (j + 1 - i); i = j + 1; continue
        out.append('' if any(off) else l); i += 1
    return '\n'.join(out), mac

class Scan:
    def __init__(s, folders, extra=()):
        s.named = set(); s.named_in = collections.defaultdict(set)   # every word that stands inside a function's body; the same for each file
        s.decls = []; s.odd = []; s.typedefs = {}; s.macros = {}; s.inner = []; s.enums = {}; T = []
        files = sorted(p for f in folders for p in pathlib.Path(f).rglob('*') if p.suffix.lower() in ('.h', '.c', '.cpp'))
        for p in [*extra, *files]:
            t, mac = clean(p.read_text(errors='replace')); T.append((p, t)); s.macros.update({k: v for k, v in mac.items() if k not in s.macros})
        s.words = {k: [m[0] for m in TOK.finditer(v) if m[0].strip()] for k, v in s.macros.items() if v and len(v) < 60 and re.fullmatch(r'[\w\s*()]+', v) and not re.match(r'\d|\(\s*-?\d', v)}
        for k in ('BYTE:unsigned char', 'WORD:unsigned short', 'UINT:unsigned int', 'INT:int', 'BOOL:int', 'LONG:long', 'ULONG:unsigned long', 'DWORD:unsigned long', 'HRESULT:long', 'size_t:unsigned int'): s.typedefs[k.split(':')[0]] = ('base', k.split(':')[1])      # Windows' own, whose headers are not read
        s.words.update({k: [] for k, v in s.macros.items() if not v}); s.words.update(PC_FLOATS_HERE=[], PC_FLOATS_LATER=[])     # sh4.h: a whole table, not a word
        # headers in front: their typedefs serve the sources; twice, because a header may use a later one's
        order = [x for x in T if x[0].suffix == '.h'] + [x for x in T if x[0].suffix != '.h']
        for again in (0, 1):
            s.decls = []; s.odd = []; s.inner = []
            for p, t in (order if again else [x for x in order if x[0].suffix == '.h']): s.read(p, t)
    def tokens(s, t):
        out = []; line = 1
        for m in TOK.finditer(t):
            x = m[0]
            if x.strip():
                w = s.words.get(x) if m['w'] else None
                if w is not None and x not in ('NULL', 'TRUE', 'FALSE') and x not in s.typedefs and x not in CONV: out += [(q, line) for q in w]
                else: out.append((x, line))
            line += x.count('\n')
        return out
    @staticmethod
    def close(k, i, a, b):
        d = 0
        while i < len(k):
            if k[i][0] == a: d += 1
            elif k[i][0] == b:
                d -= 1
                if not d: return i
            i += 1
        return len(k) - 1
    def read(s, p, t):
        k = s.tokens(t); i = 0; rel = p.relative_to(R).as_posix() if R in p.parents else str(p); s.rel = rel; s.cpp = p.suffix == '.cpp'; s.local = {}; stat = []; c_depth = []
        while i < len(k):
            x, line = k[i]
            if not stat and x == 'extern' and i + 2 < len(k) and k[i + 1][0] == '"C"':
                if k[i + 2][0] == '{': c_depth.append(1); i += 3; continue
                i += 2; stat.append(('extern', line)); continue
            if x == '}' and not stat: i += 1; continue
            if x == ';':
                if stat: s.statement(stat, None)
                stat = []; i += 1; continue
            if x == '{':
                j = s.close(k, i, '{', '}'); words = [q[0] for q in stat]
                if words[:1] == ['namespace']: i += 1; stat = []; continue
                if s.is_function(words):
                    s.statement(stat, k[i:j + 1]); stat = []; i = j + 1; continue
                if 'enum' in words and '=' not in words: s.enum(k[i + 1:j])
                stat.append(('{}', line)); i = j + 1; continue
            if x == '(':          # taken whole, so a ; or { in it does no harm
                j = s.close(k, i, '(', ')'); stat += k[i:j + 1]; i = j + 1; continue
            stat.append((x, line)); i += 1
        if stat: s.odd.append((rel, stat[0][1], ' '.join(q[0] for q in stat[:12])))
    def enum(s, k):
        v = -1; i = 0; w = [q[0] for q in k]
        while i < len(w):
            j = i
            while j < len(w) and w[j] != ',': j += 1
            if '=' in w[i:j]: v = s.number(w[i + 2:j])
            elif v is not None: v += 1
            if i < j: s.enums[w[i]] = v
            i = j + 1
    def number(s, w):
        out = []
        for x in w:
            if x in s.enums and s.enums[x] is not None: out.append(str(s.enums[x]))
            elif re.fullmatch(r'0[xX][0-9a-fA-F]+[uUlL]*|\d+[uUlL]*', x): out.append(x.rstrip('uUlL'))
            elif x in s.macros and re.fullmatch(r'[\w\s()+*/<>-]+', s.macros[x]) and x not in s.macros[x]:
                v = s.number([m[0] for m in TOK.finditer(s.macros[x]) if m[0].strip()])
                if v is None: return None
                out.append(f'({v})')
            elif x in '()+-*/' or x in ('<<', '>>'): out.append('//' if x == '/' else x)
            else: return None
        try: return int(eval(' '.join(re.sub(r'^0+(?=\d)', '', q) if q.isdigit() else q for q in out), {'__builtins__': {}}))
        except Exception: return None
    def is_function(s, w):
        if not w or '=' in w or w[0] in ('typedef', 'class', 'template'): return False
        if '(' not in w: return False
        if w[0] in ('struct', 'union', 'enum') and w.index('(') < 3: return False
        d = [x for x in w if x not in ('const',)]
        while d[-1] == ']': d = d[:len(d) - 1 - d[::-1].index('[')]    # a function that gives a pointer to an array
        return d[-1] == ')' or (':' in w and ')' in w)           # the second: a constructor with its list
    # ---- one declaration
    def statement(s, stat, body):
        line = stat[0][1]; w = [q[0] for q in stat]; lines = [q[1] for q in stat]
        if w[0] in ('class', 'template', 'using', '__pragma', '__asm', 'friend') or '::' in w[:w.index('(')] if '(' in w else w[0] in ('class', 'template', 'using', '__pragma', '__asm'): return
        if 'operator' in w: return
        s.at = 0; s.w = w
        try:
            td = static = ext = False; base = None; const = False; words = []; name_base = None
            while s.at < len(w):
                x = w[s.at]
                if x == 'typedef': td = True
                elif x == 'static': static = True
                elif x == 'extern': ext = True
                elif x == '__declspec': s.at = s.shut(s.at + 1)
                elif x in SKIP: pass
                elif x == 'const': const = True
                elif x in ('struct', 'union', 'enum', 'class'):
                    if base or words: raise Odd
                    tag = None
                    while w[s.at + 1:s.at + 2] == ['__declspec']: s.at = s.shut(s.at + 2) - 0
                    if s.at + 1 < len(w) and re.match(r'[A-Za-z_]', w[s.at + 1]): s.at += 1; tag = w[s.at]
                    if w[s.at + 1:s.at + 2] == [':']:               # a base class
                        while s.at + 1 < len(w) and w[s.at + 1] != '{}': s.at += 1
                    if w[s.at + 1:s.at + 2] == ['{}']: s.at += 1
                    base = ('base', f'{"struct" if x == "class" else x} {tag}') if tag else ('base', f'{x} (no name) {s.rel}:{line}'); name_base = tag
                elif x in BASE:
                    if base: break
                    words.append(x)
                elif re.match(r'[A-Za-z_]', x) and not base and not words and x not in CONV:
                    if s.at + 1 < len(w) and w[s.at + 1] in ('(',) and not (s.at + 2 < len(w) and w[s.at + 2] in ('*', '__stdcall', '__cdecl', 'WINAPI')) and x not in s.typedefs and x not in s.local: base = ('base', 'int'); continue     # no type: int f()
                    base = s.typedef(x)
                else: break
                s.at += 1
            if words: base = ('base', s.plainwords(words))
            if base is None: raise Odd
            if s.at >= len(w): return                                # only a structure
            if const: base = ('const', base)
            first = True
            while s.at < len(w):
                name, make = s.declarator()
                T = tidy(make(base))
                if s.at < len(w) and w[s.at] == ':' and not body: s.at += 2
                init = s.at < len(w) and w[s.at] == '='
                if name is None: raise Odd
                if td:
                    if T[0] == 'base' and '(no name)' in T[1]: T = ('base', name)
                    elif T[0] == 'base' and T[1].split()[0] in ('struct', 'union', 'enum'): pass
                    (s.typedefs if s.rel.endswith('.h') else s.local)[name] = T
                    if s.rel.endswith('.h') is False: s.typedefs.setdefault(name, T)
                else:
                    fn = T[0] == 'fn'
                    if s.at < len(w) and w[s.at] == ':': s.at = len(w)
                    s.decls.append(Decl(name, T, s.rel, lines[min(s.name_at, len(lines) - 1)], bool(body) if fn else init or not ext, static, s.cpp, const))
                    if body and fn: s.inside(body)
                if init:
                    d = 0
                    while s.at < len(w) and not (w[s.at] == ',' and d == 0): d += (w[s.at] in '([') - (w[s.at] in ')]'); s.at += 1
                if s.at < len(w):
                    if w[s.at] != ',': raise Odd
                    s.at += 1
        except (Odd, IndexError, RecursionError): s.odd.append((s.rel, line, ' '.join(w[:14])))
    def inside(s, k):
        """declarations inside a function's body: `extern ...;`, and prototypes of functions"""
        s.named.update(q[0] for q in k); s.named_in[s.rel].update(q[0] for q in k); i = 0; start = 1
        for i in range(1, len(k)):
            if k[i][0] in (';', '{', '}'):
                part = k[start:i]; start = i + 1
                if k[i][0] == ';' and part and part[0][0] == 'extern' : s.inner.append((s.rel, part[0][1], ' '.join(q[0] for q in part), part))
    def typedef(s, x):
        if x in s.local: return s.local[x]
        if x in s.typedefs: return s.typedefs[x]
        return ('base', x)
    @staticmethod
    def plainwords(w):
        w = list(w); u_ = 'unsigned' in w; g = 'signed' in w; r = [x for x in w if x not in ('signed', 'unsigned')]
        if 'long' in r and r.count('long') == 1 and 'double' not in r: r = ['long']
        if 'short' in r: r = ['short']
        r = {'__int32': 'int', '__int16': 'short', '__int8': 'char'}.get(' '.join(r), ' '.join(r)) or 'int'
        return ('unsigned ' if u_ else 'signed ' if g and r == 'char' else '') + r
    def shut(s, i):
        d = 0
        while True:
            d += (s.w[i] == '(') - (s.w[i] == ')')
            if not d: return i
            i += 1
    def declarator(s):
        """-> (name or None, a function that puts the declarator round a type)"""
        w = s.w; pre = []; conv = ''
        while s.at < len(w):
            x = w[s.at]
            if x in ('*', '&'): pre.append('ptr')
            elif x == 'const': pre.append('const')
            elif x in CONV: conv = CONV[x]
            elif x in SKIP: pass
            elif x == '__declspec': s.at = s.shut(s.at + 1)
            else: break
            s.at += 1
        name = None; inner = lambda T: T
        if s.at < len(w) and w[s.at] == '(' and s.at + 1 < len(w) and (w[s.at + 1] in ('*', '(', '&') or w[s.at + 1] in CONV and w[s.at + 2] in ('*',) or re.match(r'[A-Za-z_]\w*$', w[s.at + 1]) and w[s.at + 2] == ')' and w[s.at + 1] not in s.typedefs and w[s.at + 1] not in BASE):
            s.at += 1; name, inner = s.declarator()
            if w[s.at] != ')': raise Odd
            s.at += 1
        elif s.at < len(w) and re.match(r'[A-Za-z_]', w[s.at]): name = w[s.at]; s.name_at = s.at; s.at += 1
        post = []
        while s.at < len(w) and w[s.at] in ('[', '('):
            if w[s.at] == '[':
                j = s.at
                while w[j] != ']': j += 1
                post.append(('arr', s.number(w[s.at + 1:j]) if j > s.at + 1 else None)); s.at = j + 1
            else: at = getattr(s, 'name_at', 0); post.append(('fn', s.params(), conv)); s.name_at = at; conv = ''
            while s.at < len(w) and w[s.at] == 'const' : s.at += 1
        def make(T):
            for q in pre: T = ('ptr', T) if q == 'ptr' else ('const', T)
            for q in reversed(post): T = ('arr', q[1], T) if q[0] == 'arr' else ('fn', T, q[1], q[2])
            return inner(T)
        return name, make
    def params(s):
        w = s.w; end = s.shut(s.at); s.at += 1
        if s.at == end: s.at += 1; return ()  if s.cpp else None
        out = []
        while s.at < end:
            if w[s.at] == '...': out.append(('base', '...')); s.at += 1
            else:
                const = False; base = None; words = []
                while s.at < end:
                    x = w[s.at]
                    if x == 'const': const = True
                    elif x in SKIP: pass
                    elif x in ('struct', 'union', 'enum'): s.at += 1; base = ('base', f'{x} {w[s.at]}')
                    elif x in BASE: words.append(x)
                    elif re.match(r'[A-Za-z_]', x) and not base and not words and x not in CONV: base = s.typedef(x)
                    else: break
                    s.at += 1
                if words: base = ('base', s.plainwords(words))
                if base is None: raise Odd
                if const: base = ('const', base)
                n, make = s.declarator(); T = tidy(make(base))
                while T[0] == 'const': T = T[1]                      # a parameter's own const says nothing to the caller
                if T[0] == 'arr': T = ('ptr', T[2])
                if T[0] == 'fn': T = ('ptr', T)
                if s.at < end and w[s.at] == '=':
                    while s.at < end and w[s.at] != ',': s.at += 1
                out.append(T)
            if s.at < end:
                if w[s.at] != ',': raise Odd
                s.at += 1
        s.at = end + 1
        return () if out == [('base', 'void')] else tuple(out)

def show(T, x=''):
    k = T[0]
    if k == 'base': return (T[1] + ' ' + x).strip()
    if k == 'const': return show(T[1], ('const ' + x).strip()) if T[1][0] == 'ptr' else 'const ' + show(T[1], x)
    if k == 'ptr': return show(T[1], f'(*{x})' if T[1][0] in ('fn', 'arr') else '*' + x)
    if k == 'arr': return show(T[2], f'{x}[{"" if T[1] is None else T[1]}]')
    return show(T[1], (T[3] + ' ' if T[3] else '') + f'{x}({"" if T[2] is None else ", ".join(show(q) for q in T[2]) or "void"})')

def same(a, b):
    """may two declarations with these types stand for one thing? A missing length of an array, or an f() without a list, fits every one; const is told apart"""
    if a == b: return True
    if a[0] != b[0]: return False
    if a[0] == 'arr': return (a[1] is None or b[1] is None or a[1] == b[1]) and same(a[2], b[2])
    if a[0] in ('ptr', 'const'): return same(a[1], b[1])
    if a[0] == 'fn': return same(a[1], b[1]) and a[3] == b[3] and (a[2] is None or b[2] is None or len(a[2]) == len(b[2]) and all(same(x, y) for x, y in zip(a[2], b[2])))
    return False

if __name__ == '__main__':
    if len(sys.argv) < 2: sys.exit(__doc__)
    S = Scan([R / 'xbox/include', R / 'xbox/src'])
    for d in S.decls:
        if d.name in sys.argv[1:]: print(f'{d.file}:{d.line}: {"static " if d.static else ""}{show(d.type, d.name)}{"   (defined here)" if d.body else ""}')
    if '--odd' in sys.argv:
        for o in S.odd: print('ODD', *o)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
