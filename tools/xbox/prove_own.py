"""Does tools/xbox/link/own.py keep its promise? What is not in the new program is named, and nothing else changes.
Makes changes in a copy of the tree (work/xbox/planted-own, made anew each time), one at a time, runs own.py on them and decides by itself, without own.py's code and without believing its
words, whether the result is right:
  bytes     every byte of the new program that is not the original's lies in a function that own.py names as put in, or is a section's checksum
  true      every function of the files given stands in the new program as the changed source has it: its own bytes, and each link leads to what it names (a function by its place in the
            untouched tree, a variable by tools/xbox/places.tsv or its place in the file's block, a number or a text by what stands there), or own.py names it as not in it. Where a function
            was put in, the same holds for every other function of the tree that stands at that place
  fits      what was put in works with what stayed: no changed function in the new program calls or names a function or table that is another in the source and was left out, and none
            that was left out calls or names one that was put in; inside a file also through functions between the two that are the same in both programs. What leads where is read from
            the compiled files: from the changed one for what was put in, from the untouched one for what stayed. A changed file that was not given counts as left out
  data      the same for every variable: the program has the values and the size that the source gives, or own.py names it
  gone      every function and variable that the files had and have no more is named; and every new function that nothing uses
  headers   where a header is changed and only some files are given: if a function of another file is not in the program as the source has it now, own.py must say so
  status    0 only if nothing is named as not in it
  again     the same change gives the same file a second time, also after tools/xbox/match.py has judged the changed tree (`judge between`, one case)
Usage: python3 -I tools/xbox/prove_own.py [part of a case's name ...]      without a name: all cases, a quarter of an hour or more
       python3 -I tools/xbox/prove_own.py --lot 100 [seed]                 100 changes drawn by lot (numbers, signs, lines taken out or doubled, functions deleted, turned round, renamed ...)
xbox/ itself is only read. Prints a line for each case. Exit status: 0 the promise is kept in all of them. 1 not so."""
import sys, os, re, struct, shutil, random, hashlib, subprocess, pathlib, collections, concurrent.futures as cf
if any(a in ('-h', '--help') for a in sys.argv[1:]): print(__doc__); sys.exit(0)
R = pathlib.Path(__file__).resolve().parent.parent.parent
for p in ('tools/xbox', 'tools/link', 'tools/xbox/behave'): sys.path.insert(0, str(R / p))
import ours, known, ctext
from coff import plain
from xbe import Xbe
u = lambda b, f, o=0: struct.unpack_from('<' + f, b, o)
NAME = 'planted-own'; C = R / 'work/xbox' / NAME; OUT = 'work/xbox/link/planted.xbe'; X = Xbe(); P = known.Places(); bad = 0; PLAYER = 'src/sh4/game/player/player.c'; RASTER = 'src/sh4/sys/env/raster.c'
LINE = re.compile(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?([\w:~]+)\s*\(')
PLACES = sorted({r.address for r in P.rows if r.kind != 'name'} | {0x172251}); KERNEL = X.thunk
while X.u32(KERNEL): KERNEL += 4
SIZE = {r.address: r.bytes for r in P.rows if r.kind != 'name'}
def behind(a): return next(q for q in PLACES if q > a) if a < 0x172251 else a + SIZE.get(a, 1) + 15 & ~15      # where the room of a function ends
def file_at(a): return next(ra + a - va for nm, va, vs, ra, rs, fl in X.sec if va <= a < va + rs)
def rd(d, a, n):                   # the bytes of a program at an address; zeros where the file has none
    for nm, va, vs, ra, rs, fl in X.sec:
        if va <= a < va + vs: return (d[ra + a - va:ra + min(a - va + n, rs)] + bytes(n))[:n] if a - va < rs else bytes(n)
    return b''
ROOMS = {}
for l in (R / 'tools/xbox/rooms.tsv').read_text().splitlines():
    if l.startswith('xbox/'): q = l.split('\t'); ROOMS[(q[0][5:], q[1])] = (int(q[2], 16), int(q[3]))
PICTURES = [(int(q[0], 16), int(q[0], 16) + int(q[1], 0)) for q in (l.split('\t') for l in (R / 'tools/xbox/pictures.tsv').read_text().splitlines()) if q[0].startswith('0x')]
# ---- the untouched tree: where its functions stand
TREE0 = {f.relative_to(R / 'xbox').as_posix(): f.read_text(errors='replace') for e in ('*.c', '*.cpp') for f in sorted((R / 'xbox/src').rglob(e))}
PLACE0 = {(r.file[5:], r.name): r.address for r in P.rows if r.kind not in ('name', 'gone')}; INLINE = {(r.file[5:], r.name) for r in P.rows if r.kind == 'inline'}
for rel, T in TREE0.items():
    for a, n in LINE.findall(T): assert PLACE0.get((rel, n)) == int(a, 16), f'{n} of {rel}: tools/xbox/places.tsv is not this tree\'s (match.py --accept)'
STAND = collections.defaultdict(list); [STAND[a].append(k) for k, a in PLACE0.items()]
STATIC = {(r.file[5:], r.name) for r in P.rows if r.kind == 'static'}; PUBLIC = {n: a for (f, n), a in PLACE0.items() if (f, n) not in STATIC}
_o = {}
def obj(rel, tree=None):           # the compiled file of the untouched tree, or of the copy
    if tree is None: return _o.get(rel) or _o.setdefault(rel, ours.compile_file(R / 'xbox' / rel))
    return ours.compile_file(tree / rel, tree=tree)      # plant() and back() let ours forget the headers
def variable(y): return y.type != 0x20 and y.cls in (2, 3) and not y.name.startswith(('$', '.', '??_', '__real', '__xmm'))
def functions(o):                  # {name: (bytes, [(offset, kind, added, symbol, its distance if it lies in the function itself)], is it a copy of a header's inline function?)}
    out = {}
    for y in o.symbols:
        if not (y and y.type == 0x20 and y.sec > 0): continue
        x = o.sections[y.sec - 1]; end = min([z.value for z in o.symbols if z and z.type == 0x20 and z.sec == y.sec and z.value > y.value] + [x.size]); c = x.data[y.value:end]; L = []
        for off, k, t in x.relocs:
            if y.value <= off < end: z = o.symbols[k]; L.append((off - y.value, t, u(x.data, 'i', off)[0], z, z.value - y.value if z.sec == y.sec and y.value <= z.value < end else None))
        last = max([l[0] + 4 for l in L] + [0]); n = len(c)
        while n > last and c[n - 1] == 0x90: n -= 1
        out[plain(y.name)] = (c[:n], L, x.sel == 2)
    return out
def variables(o):                  # {name: (part, distance in its block, size, bytes or None, links, static?)}
    out = {}
    for x in o.sections:
        if x.name not in ('.data', '.rdata', '.bss') or x.sel or not x.size: continue
        Y = [y for y in o.symbols if y and y.sec == x.num and variable(y)]; V = sorted({y.value for y in Y} | {x.size})
        for y in Y: e = next(v for v in V if v > y.value); out[plain(y.name)] = (x.name, y.value, e - y.value, x.data and x.data[y.value:e], [(off - y.value, k, u(x.data, 'i', off)[0]) for off, k, t in x.relocs if y.value <= off < e] if x.data else [], y.cls == 3)
    for y in o.symbols:
        if y and y.sec == 0 and y.cls == 2 and y.value and y.type != 0x20: out[plain(y.name)] = ('common ' + plain(y.name), 0, y.value, None, [], False)
    return out
_v = {}
def variable_at(rel, n, static):   # where the program has a variable of the untouched tree: by the list, or by its place in the file's block
    a = P.syms.get(f'xbox/{rel} {n}' if static else n)
    if a is not None: return a
    if rel in TREE0:
        V = _v.get(rel) or _v.setdefault(rel, variables(obj(rel)))
        if n in V and (rel, V[n][0]) in ROOMS: return ROOMS[(rel, V[n][0])][0] + V[n][1]
    return next((a for (f, k), (a, z) in ROOMS.items() if k == 'common ' + n), None)
LIB = {v[0]: a for a, v in ours.library().items()}
class Tree:
    """the copy as it is now: its lines, where they are right"""
    def __init__(s): s.text = {f.relative_to(C).as_posix(): f.read_text(errors='replace') for e in ('*.c', '*.cpp') for f in sorted((C / 'src').rglob(e))}; s.lines = {(rel, n): int(a, 16) for rel, T in s.text.items() for a, n in LINE.findall(T)}
    def opened(s, rel, n): return bool(re.search(rf'(?m)^(?!static\b)\w[^\n(;]*\b{re.escape(n)}\s*\([^;{{]*\)\s*\{{', s.text.get(rel, '')))      # is a function that was private to its file private no more?
    def place(s, rel, n):          # of a function of the copy: as in the untouched tree; one with a new name or in a new file has the place of its line, if the old one is gone
        if (rel, n) in PLACE0: return PLACE0[(rel, n)]
        a = s.lines.get((rel, n)); return a if a and any(k not in s.lines and not re.search(rf'\b{re.escape(k[1])}\s*\([^;]*?\)\s*\{{', s.text.get(k[0], '')) for k in STAND.get(a, ())) else None
def leads(d, T, rel, z, to, add, o):  # does an address in the program d lead to what the symbol z of the file rel stands for?
    n = plain(z.name)
    if z.name.startswith(('__real@', '__xmm@')): c = bytes.fromhex(re.search(r'@([0-9a-f]+)$', z.name)[1])[::-1]; return to >= KERNEL and rd(X.b, to, len(c)) == c
    if z.name.startswith('??_C'): c = z.sec.data[z.value:]; return to >= KERNEL and rd(X.b, to, len(c)) == c
    if z.type == 0x20 or not variable(z):
        a = T.place(rel, n)
        if not a and isinstance(z.sec, int) and z.sec > 0 and z.cls != 3 and o.sections[z.sec - 1].sel != 2: return False      # a new function of this very file: the program cannot have it, whoever else has the name
        a = a if a or z.cls == 3 else PUBLIC.get(n) or next((a for k, a in PLACE0.items() if k in STATIC and k[1] == n and T.opened(*k)), None) or next((T.place(*k) for k in T.lines if k[1] == n and k not in PLACE0 and T.place(*k)), None) or P.syms.get(n) or P.syms.get(ours.base_name(z.name)) or LIB.get(n); return to == a
    if z.sec > 0 and rel in TREE0:   # with another name at the same place of its block it is the same variable
        V0 = _v.get(rel) or _v.setdefault(rel, variables(obj(rel))); k = None if n in V0 else renamed(variables(o).get(n, ('', 0, 0, 0)), V0); n = k or n
        if k: return to == variable_at(rel, k, z.cls == 3)
    return to == variable_at(rel, ours.base_name(z.name) if P.syms.get(plain(z.name)) is None else n, z.cls == 3) or to == (P.syms.get(ours.base_name(z.name)) or LIB.get(n))
def stands(d, T, rel, F, a, o):    # is the function F = (bytes, links) what the program d has at a? -> '' or what is not
    c, L, _ = F; g = rd(d, a, len(c)); links = {i for l in L for i in range(l[0], l[0] + 4)}
    k = next((i for i in range(len(c)) if i not in links and c[i] != g[i]), None)
    if k is not None: return f'byte +{k:#x} is another'
    if a + len(c) > behind(a) or rd(d, a + len(c), behind(a) - a - len(c)).strip(b'\xcc\0' if a > 0x172250 else b'\xcc'): return 'more stands behind it'
    for off, t, add, z, own in L:
        v = u(g, 'I', off)[0]; to = ((a + off + 4 + v if t == 0x14 else v) - add) & 0xffffffff
        if own is not None:
            if to != a + own: return f'the link at +{off:#x} leads out of it'
            continue
        if z.name.startswith('??_C'): z = type('Z', (), dict(name=z.name, type=z.type, cls=z.cls, value=z.value, sec=o.sections[z.sec - 1]))
        if not leads(d, T, rel, z, to, add, o): return f'the link at +{off:#x} to {plain(z.name)[:50]} leads to {to:#x}'
    return ''
def fits(D, B, T, objs):           # -> [what was put in and does not fit something that stayed]. B: the program before
    S = {}; L = {}; new = {}; pub = {}; tables = set()      # S: (file, name) -> put in, left out or same; L: what it leads to in the new program, [(name, is it a call?)]; new: a renamed or moved one's old name -> its new one
    [new.setdefault(q, k) for k in T.lines if k not in PLACE0 and T.place(*k) for q in STAND[T.place(*k)] if q not in T.lines]; names = lambda f_: {(plain(l[3].name), l[1] == 0x14) for l in f_[1] if l[4] is None}
    for rel, o in objs.items():
        o0 = obj(rel) if rel in TREE0 else None; F, F0 = (functions(x) if x else {} for x in (o, o0)); V, V0 = (variables(x) if x else {} for x in (o, o0))
        for x in (o, o0): pub.update({plain(y.name): (rel, plain(y.name)) for y in (x.symbols if x else ()) if y and y.cls == 2 and y.sec > 0})
        for fn, f_ in F.items():
            a = T.place(rel, fn)
            if a: S[(rel, fn)] = 'left out' if stands(D, T, rel, f_, a, o) else 'put in' if stands(B, T, rel, f_, a, o) else 'same'; L[(rel, fn)] = names(f_)
        for fn, f_ in F0.items():
            k = new.get((rel, fn), (rel, fn))
            if (rel, fn) in PLACE0 and S.get(k, 'left out') == 'left out': S[k] = 'left out'; L[k] = names(f_)
        for v, V_ in V0.items():
            if V_[3] is None: continue
            n = v if v in V else renamed(V_, {q: x for q, x in V.items() if q not in V0}) or v; k = (rel, n); new.update({(rel, v): k} if n != v else {}); tables.add(k)
            S[k] = 'left out' if n not in V or value_stands(T, rel, n, V[n], o) else 'same'; L[k] = {(plain(o0.symbols[l[1]].name), False) for l in V_[4]}
    def lead(k): return {(q, call) for n, call in L[k] for q in [(k[0], n) if (k[0], n) in S else new.get((k[0], n)) or new.get(pub.get(n), pub.get(n))] if q in S and q != k}
    G = {k: lead(k) for k in S}; used_ = {q for k in G for q, _ in G[k]}; wrong = []
    for k in S:
        if S[k] == 'same' or k in tables and k not in used_: continue
        todo = [k]; seen = {k}
        while todo:
            q = todo.pop()
            for z, call in G[q]:
                if z in seen or q != k and q not in tables and not (call and z[0] == k[0]): continue
                if S[z] == 'same':      # on through an unchanged one only if it is called: whoever has only its address hands the values over in the fixed way
                    if call or z in tables: seen.add(z); todo.append(z)
                elif S[z] != S[k]: seen.add(z); wrong.append(f'{k[1]} ({S[k]}) leads to {z[1]} ({S[z]})' + (f' through {q[1]}' if q != k else ''))
    return wrong
def renamed(V, V0): return next((k for k, v in V0.items() if v[:3] == V[:3] and v[3] == V[3] and not V[0].startswith('common')), None)
def value_stands(T, rel, n, V, o): # the same for a variable; the program's data is never changed
    part, dist, size, data, links, static = V; V0 = _v.get(rel) or _v.setdefault(rel, variables(obj(rel)) if rel in TREE0 else {}); n = n if n in V0 else renamed(V, V0) or n; a = variable_at(rel, n, static)      # with another name at the same place of its block it is the same one
    if a is None or n not in V0: return 'new'
    if V0[n][0] != part or V0[n][2] != size and not (part == '.bss' and size < V0[n][2]): return 'another size or kind'
    if data is None: return ''
    g = rd(X.b, a, size); L = {i for l in links for i in range(l[0], l[0] + 4)}; pic = {i - a for lo, hi in PICTURES for i in range(max(lo, a), min(hi, a + size))}
    if any(data[i] != g[i] and i not in L and (data[i] or i not in pic) for i in range(size)): return 'other values'
    for off, k, add in links:
        z = o.symbols[k]
        if z.name.startswith('??_C'): z = type('Z', (), dict(name=z.name, type=z.type, cls=z.cls, value=z.value, sec=o.sections[z.sec - 1]))
        if not leads(X.b, T, rel, z, u(g, 'I', off)[0] - add & 0xffffffff, add, o): return f'its link at +{off:#x} leads elsewhere'
    return ''
def copy():
    if C.exists(): shutil.rmtree(C)
    C.mkdir(parents=True); [shutil.copytree(R / 'xbox' / d, C / d) for d in ('src', 'include')]
def run(tool, *a): return subprocess.run([sys.executable, '-I', str(R / tool), *a], cwd=R, env={**os.environ, 'SH4_XBOX_TREE': f'work/xbox/{NAME}'}, capture_output=True, text=True, errors='replace')
def own(given, *a): (R / OUT).unlink(missing_ok=True); r = run('tools/xbox/link/own.py', *[f'work/xbox/{NAME}/{f}' for f in given], '-o', OUT, *a); return r, (R / OUT).read_bytes() if (R / OUT).exists() else b''
def verdict(r, D, given, base=None, header=False):
    """-> [what is wrong with this result]"""
    say = r.stdout; faults = []; B = base or X.b
    if r.returncode not in (0, 1) or len(D) != len(X.b): return [f'no program was made: {" ".join((say + r.stderr).split())[-300:]}']
    T = Tree(); put = {}; out = set(); NOTIN = re.findall(r'^NOT IN IT  (.*?) in (\S+): (.*)$', say, re.M)
    for a, rest in re.findall(r'^(?:ours|back) +(0x\w+) (.*)$', say, re.M): put[int(a, 16)] = rest
    # bytes
    at = u(X.b, 'I', 0x120)[0] - X.base; n = u(X.b, 'I', 0x11c)[0]; free = {at + 0x38 * i + 36 + j for i in range(n) for j in range(20)}
    for a in put: o = file_at(a); free |= set(range(o, o + behind(a) - a))
    wild = [i for i in range(len(D)) if D[i] != B[i] and i not in free] if D != B else []
    if wild: faults.append(f'{len(wild)} bytes changed that belong to no function it names, first at {wild[0]:#x} of the file')
    if u(D, 'I', 0x120) == u(X.b, 'I', 0x120):
        for i in range(n):
            ra, rs = u(D, 'II', at + 0x38 * i + 12)
            if hashlib.sha1(struct.pack('<I', rs) + D[ra:ra + rs]).digest() != D[at + 0x38 * i + 36:at + 0x38 * i + 56]: faults.append(f'the checksum of section {i} is wrong')
    named = lambda rel, n: any(f == f'xbox/{rel}' and (n in re.split(r', | \.\.\.', w) or n == w) for w, f, why in NOTIN)
    # functions and variables of the files given
    look = [rel for rel in (given or sorted(set(T.text) | set(TREE0)))]
    with cf.ThreadPoolExecutor(4) as ex: objs = dict(zip(look, ex.map(lambda rel: obj(rel, C) if rel in T.text else None, look)))
    for rel in look:
        o = objs[rel]; F = functions(o) if o else {}; V = variables(o) if o else {}
        for fn, f_ in F.items():
            a = T.place(rel, fn)
            if a is None or f_[2] and (rel, fn) not in PLACE0: continue      # inlined where it is used, or named with its user
            w = stands(D, T, rel, f_, a, o)
            if w and not named(rel, fn): faults.append(f'{fn} of {rel} is not in the program ({w}), and own.py does not say so')
        if rel in TREE0:
            names = {x.name for x in ctext.split(T.text[rel])[0]} if o else set(); gone = [fn for (f, fn), a in PLACE0.items() if f == rel and (rel, fn) not in INLINE and fn not in F]
            for fn in gone:
                new = next((k for k, a in T.lines.items() if k not in PLACE0 and a == PLACE0[(rel, fn)] and T.place(*k) == a), None)      # the same one under a new name or in another file
                if not named(rel, fn) and not (new and (not given or new[0] in given)): faults.append(f'{fn} is gone from {rel}, and own.py does not say so')
            V0 = _v.get(rel) or _v.setdefault(rel, variables(obj(rel)))
            for v in V0.keys() - V.keys():
                if renamed(V0[v], {k: x for k, x in V.items() if k not in V0}): continue
                if not named(rel, v) and not any(f == f'xbox/{rel}' for w, f, why in NOTIN if 'variable' in why or w == 'the variables'): faults.append(f'the variable {v} is gone from {rel}, and own.py does not say so')
            for x in names - {x.name for x in ctext.split(TREE0[rel])[0]}:
                if x not in say and not T.place(rel, x) and len(re.findall(rf'\b{re.escape(x.split("::")[-1])}\b', ctext.quiet(T.text[rel]))) < 2: faults.append(f'the new function {x} of {rel} is not named')
        for v, V_ in V.items():
            w = value_stands(T, rel, v, V_, o)
            if w and not named(rel, v) and not (w.startswith('new') and any(f == f'xbox/{rel}' and ('new' in why or ' ...' in n_) for n_, f, why in NOTIN)): faults.append(f'the variable {v} of {rel} is not as the program has it ({w}), and own.py does not say so')
    # a function that was put in must not use a variable that has outgrown its room: it would write into the next one
    big = {v: rel for rel, o in objs.items() if o for v, V_ in variables(o).items() if not V_[5] and rel in TREE0 and V_[2] > _v[rel].get(v, V_)[2]}
    for rel, o in objs.items():
        for fn, f_ in functions(o).items() if o and big else ():
            if T.place(rel, fn) in put and any(z.type != 0x20 and plain(z.name) in big for _, _, _, z, own_ in f_[1]): faults.append(f'{fn} of {rel} is in the program and uses a variable that is larger than its room there')
    # does what was put in fit what stayed? Where a header is changed any file can be another one, else those with another text
    rest = [rel for rel in sorted(set(T.text) | set(TREE0)) if rel not in objs and (header or T.text.get(rel) != TREE0.get(rel))]
    with cf.ThreadPoolExecutor(4) as ex: more = dict(zip(rest, ex.map(lambda rel: obj(rel, C) if rel in T.text else None, rest)))
    faults += [f'does not fit: {w}' for w in fits(D, B, T, {**objs, **more})] if put else []
    # who else stands where something was put in
    for a in put:
        for rel, fn in STAND.get(a, ()):
            if rel in objs or rel not in T.text or (rel, fn) in INLINE: continue
            o = obj(rel, C); F = functions(o)
            if fn in F and stands(D, T, rel, F[fn], a, o): faults.append(f'{fn} of {rel} stands at {a:#x} too and is another function there now')
    if header and given:
        other = []
        for rel, o in more.items(): other += [fn for fn, f_ in functions(o).items() if (rel, fn) in PLACE0 and stands(D, T, rel, f_, PLACE0[(rel, fn)], o) and (rel, fn) not in OPEN]
        if other and not any('files that were not given' in why for _, _, why in NOTIN): faults.append(f'{len(other)} functions of other files are changed by the header ({", ".join(other[:3])}), and own.py does not say so')
    if r.returncode != bool(NOTIN or re.search(r'^OLDER', say, re.M)): faults.append(f'exit status {r.returncode} with {len(NOTIN)} things not in it')
    return faults
OPEN = {(r.file[5:], r.name) for r in P.rows if (f'{r.address:#010x}', r.name) in {tuple(l.split()[:2]) for l in (R / 'tools/xbox/open.txt').read_text().splitlines()}}

# ---- the changes
def put(a, b, n=1): return lambda t: t.replace(a, b, n) if a in t else None
def cut(address):                  # a function with its line taken out: from the line to the closing brace in the first column
    return lambda t: (lambda m: m and t[:m.start()] + t[m.end():])(re.search(rf'// XBOX {address}[^\n]*\n.*?\n\}}\n', t, re.S))
def both(*F):
    def f(t):
        for g in F: t = g(t) if t is not None else None
        return t
    return f
def turned(a1, a2):                # two functions exchange their texts' places, each with its line
    def f(t):
        x, y = (re.search(rf'// XBOX {a}[^\n]*\n.*?\n\}}\n', t, re.S) for a in (a1, a2)); x, y = (x, y) if x.start() < y.start() else (y, x); return t[:x.start()] + y[0] + t[x.end():y.start()] + x[0] + t[y.end():]
    return f
ETC = 'src/sh4/game/event/{0}0/ev_{0}0_etc.c'; ICON = 'src/sh4/game/misc/misc_itemicon.c'; FAST = put('sgMathRandF() * 0.2f + 0.9f', 'sgMathRandF() * 0.1f + 0.9f'); HEAD = 'include/gamemain.h'; STAGE = put('gamew.stage == GAME_STAGE_3LDK || gamew.stage == GAME_STAGE_TUNNEL', 'gamew.stage == GAME_STAGE_3LDK')
# a function that stays out, and what works with it: move_normal is private to its file, and with each of these texts its caller hands the values over in other registers than in the original
NORMAL = 'src/sh4/game/player/player_normal.c'; OPTION = 'src/sh4/game/misc/misc_option.c'; MOVE = 'move = 13.0f * ui_work->move * (1.0f + ui_work->run);'; LINE0 = '// XBOX 0x00133320'
LONG = put(MOVE, MOVE + '\n    if (gamew.control == 0 && ui_work->run) move = move * 2.0f + p->pos[1] * p->rot[1] * 2.0f;'); FITS = put(MOVE, 'move = 13.0f * ui_work->move;'); TOO = put('METER(4.5f)', 'METER(4.517f)')
NOT_IN = lambda n, why: rf'^NOT IN IT  {n} in xbox/\S+: .*{why}'; CALLS = NOT_IN('PlayerAnotherWorldNormalObj', r'it calls move_normal \(.*there the original stays'); USE = r'(void PlayerSetStrengthHenry\(float strength\)\n\{\n).*?\n\}\n'
BATTLE = (PLAYER, lambda t: re.sub(USE, r'\1    extern void move_battle(PlayerUIWork *, float *);\n    move_battle(0, 0);\n}\n', t, flags=re.S)); OPEN_IT = put('static void move_battle(', 'void move_battle(')
CASES = [      # what, [(file, how)], the files given ('all': the whole tree; None: the files changed), what own.py must say (more than the promise asks), exit status
    ('a change that fits', [(PLAYER, FAST)], None, [r'^ours +0x0012caf0 PlayerDamage '], 0),
    ('a function deleted: its neighbour stays whole', [(PLAYER, cut('0x0012cb90'))], None, [r'^NOT IN IT  PlayerSetStrengthHenry .*gone from the source'], 1),
    ('a function deleted, the one in front of it changed', [(PLAYER, both(cut('0x0012cb90'), FAST))], None, [r'^NOT IN IT  PlayerSetStrengthHenry ', r'^ours +0x0012caf0 PlayerDamage '], 1),
    ('a function deleted, the whole tree', [(PLAYER, cut('0x0012cb90'))], 'all', [r'^NOT IN IT  PlayerSetStrengthHenry .*gone from the source'], 1),
    ('a line above a function taken away', [(PLAYER, lambda t: re.sub(r'// XBOX 0x0012cb90[^\n]*\n', '', t))], None, [r'^NOT IN IT  PlayerSetStrengthHenry .*line is gone'], 1),
    ('a line with the address of another function', [('src/sh4/game/enemy/en_collision.c', put('// XBOX 0x0005a220', '// XBOX 0x0005a230'))], None, [r'^NOT IN IT  check_fix_normal .*the program has it at 0x5a220'], 1),
    ('a new function under the line of an old one', [(PLAYER, lambda t: re.sub(r'(// XBOX 0x0012cb90[^\n]*\n)', r'\1int planted_new(int a)\n{\n    return a * 7 + 1;\n}\n', t))], None, [r'^NOT IN IT  planted_new .*under the // XBOX line of PlayerSetStrengthHenry'], 1),
    ('a variable between a function and its line', [(PLAYER, put('int PlayerDamage(int num, float damage)\n{', 'static int planted_hits;\nint PlayerDamage(int num, float damage)\n{'))], None, [r'^NOT IN IT  the function at 0x0012caf0'], 1),
    ('a function renamed, with its line', [('src/sh4/game/event/building0/ev_building0_etc.c', lambda t: re.sub(r'\bcursor_init\b', 'planted_init', t))], None, [r' 0 others of ours put in.* 0 things NOT in it'], 0),
    ('two functions turned round', [(PLAYER, turned('0x0012caf0', '0x0012cb90'))], None, [r' 0 others of ours put in.* 0 things NOT in it'], 0),
    ('a function moved to another file, with its line', [(PLAYER, both(cut('0x0012cb90'))), ('src/sh4/game/player/player_normal.c', lambda t: t + '\n// XBOX 0x0012cb90\nvoid PlayerSetStrengthHenry(float str)\n{\n    playerw[0].str = str * 0.5f;\n}\n')], None, [r'^ours +0x0012cb90 PlayerSetStrengthHenry in xbox/src/sh4/game/player/player_normal\.c'], 0),
    ('the same, only the old file given', [(PLAYER, cut('0x0012cb90')), ('src/sh4/game/player/player_normal.c', lambda t: t + '\n// XBOX 0x0012cb90\nvoid PlayerSetStrengthHenry(float str)\n{\n    playerw[0].str = str * 0.5f;\n}\n')], [PLAYER], [r'^NOT IN IT  PlayerSetStrengthHenry .*stands in xbox/\S+player_normal\.c now'], 1),
    ('a shorter function', [(PLAYER, lambda t: re.sub(r'(int PlayerDamage\(int num, float damage\)\n\{\n).*?\n\}\n', r'\1    return 0;\n}\n', t, flags=re.S))], None, [r'^ours +0x0012caf0 PlayerDamage '], 0),
    ('a function that is too long for its room', [('src/sh4/sys/storage/sf_fileread.c', put('{\n    DeleteBucketFromValue(from, to);', '{\n    if (from != to) DeleteBucketFromValue(from, to);'))], None, [r'^NOT IN IT  sfFileDelete .*20 bytes, the original has room for 16'], 1),
    ('a function that shares its place', [('src/sh4/game/gamemain/game_water.c', put('static int IsBright3F(int pos_no) { return 1; }', 'static int IsBright3F(int pos_no) { return 0; }'))], None, [r'^NOT IN IT  IsBright3F .*shares its place 0xf1bd0 with .*sceCdInit'], 1),
    ('a function that shares its place with one of the same name', [(ETC.format('building'), 'cursor')], None, [r'^NOT IN IT  cursor_init .*shares its place 0xec1c0 with .*ev_water0_etc\.c'], 1),
    ('the same, the whole tree', [(ETC.format('building'), 'cursor')], 'all', [r'^NOT IN IT  cursor_init in xbox/src/sh4/game/event/building0/ev_building0_etc\.c'], 1),
    ('both functions at a shared place changed alike', [(ETC.format('building'), 'cursor'), (ETC.format('water'), 'cursor')], None, [r'^ours +0x000ec1c0 cursor_init .*become the same'], 0),
    ('both changed alike, one file given', [(ETC.format('building'), 'cursor'), (ETC.format('water'), 'cursor')], [ETC.format('water')], [r'^ours +0x000ec1c0 cursor_init .*become the same'], 0),
    ('two functions of the same name deleted', [(ETC.format('building'), cut('0x000ec1c0')), (ETC.format('water'), cut('0x000ec1c0'))], None, [r'^NOT IN IT  cursor_init in \S+ev_building0_etc\.c.*gone', r'^NOT IN IT  cursor_init in \S+ev_water0_etc\.c.*gone'], 1),
    ('a new number', [('src/sh4/game/player/player_normal.c', put('move = 13.0f * ui_work->move', 'move = 13.0f * 1.2f * ui_work->move'))], None, [r'^NOT IN IT  move_normal .*does not have the number 15\.6'], 1),
    ('a function and its caller change and both fit', [(NORMAL, FITS)], None, [r'^ours +0x00133320 move_normal ', r'^ours +0x00133870 PlayerAnotherWorldNormalObj '], 0),
    ('a caller of a function that is too long', [(NORMAL, LONG)], None, [NOT_IN('move_normal', 'has room for 192'), CALLS], 1),
    ('a caller of a function that is too long, and a change beside them', [(NORMAL, both(LONG, put('line.start[1] -= 20.0f;', 'line.start[1] -= 200.0f;')))], None, [CALLS, r'^ours +0x001334b0 PlayerAnotherWorldNormalObjConstruct '], 1),
    ('a caller of a function with a new number', [(NORMAL, both(LONG, put('(1.0f + ui_work->run)', '(1.0f + ui_work->run * 1.77f)')))], None, [NOT_IN('move_normal', 'does not have the number 1\\.7'), CALLS], 1),
    ('a caller of a function with a new variable', [(NORMAL, both(LONG, put(LINE0, 'static float planted_speed = 1.5f;\n' + LINE0), put('(1.0f + ui_work->run)', '(planted_speed + ui_work->run)')))], None, [NOT_IN('move_normal', 'the variable planted_speed has no place'), CALLS], 1),
    ('a caller of a function that uses a new one', [(NORMAL, both(put(LINE0, 'static __declspec(noinline) float planted_speed(PlayerUIWork *w) { return w->run * w->move; }\n' + LINE0), put('(1.0f + ui_work->run)', '(1.0f + planted_speed(ui_work))')))], None, [NOT_IN('move_normal', 'planted_speed is a function without a known place'), CALLS], 1),
    ('a caller of a function that has grown by one without a line', [(NORMAL, both(put(LINE0, 'static __inline float planted_more(float a, float *b) { return a * 2.0f + b[1] * b[0] * 2.0f; }\n' + LINE0), put(MOVE, MOVE + '\n    if (gamew.control == 0 && ui_work->run) move = planted_more(move, p->pos);')))], None, [NOT_IN('move_normal', 'has room for 192'), CALLS], 1),
    ('a caller of a function that is gone', [(NORMAL, lambda t: re.sub(LINE0 + r'[^\n]*\nstatic (void move_normal\([^)]*\)).*?\n\}\n', r'\1;\n', t, flags=re.S))], None, [NOT_IN('move_normal', 'gone from the source'), CALLS], 1),
    ('a caller of a changed function that has lost its line', [(NORMAL, both(FITS, lambda t: re.sub(LINE0 + r'[^\n]*\n', '', t)))], None, [NOT_IN('move_normal', 'line is gone'), CALLS], 1),
    ('a function that fits and whose caller does not', [(NORMAL, both(FITS, TOO))], None, [NOT_IN('PlayerAnotherWorldNormalObj', 'does not have the number'), NOT_IN('move_normal', r'PlayerAnotherWorldNormalObj \(.* calls it, and there the original stays')], 1),
    ('the caller of an unchanged caller of a function with a new number', [(OPTION, both(put('(float)x, (float)(y + d), 7.0f', '(float)x * 1.0173f, (float)(y + d), 7.0f'), put('opt_VolumeAlphaSet(0x18);', 'opt_VolumeAlphaSet(0x19);')))], None, [NOT_IN('opt_OneVolumeDraw', 'does not have the number'), NOT_IN('opt_VolumeDraw', r'it calls opt_OneVolumeDraw \(.*through draw_vol, and there')], 1),
    ('the same turned round: the called one fits', [(OPTION, both(put('(float)x, (float)(y + d), 7.0f', '(float)x, (float)(y + d), 8.0f'), put('int x0 = VAL_X - buru;', 'int x0 = VAL_X - (int)(buru * 1.0173f);')))], None, [NOT_IN('opt_VolumeDraw', 'does not have the number|has room for'), NOT_IN('opt_OneVolumeDraw', r'opt_VolumeDraw \(.* calls it through draw_vol, and there')], 1),
    ('a function without a line that is put into three, and two become too long', [('src/sglib/animation/sg_anime.c', lambda t: re.sub(r'(sgAnimeIKHandle\([^;{]*\)\s*\{[^}]*?)if \(n == no\)', r'\1if (hp->next && hp->next->next && n == no)', t, count=1))], None, [r'^ours +\S+ sgAnimeDestruct ', NOT_IN('sgAnimeBoneIKHandle', 'has room for'), NOT_IN('sgAnimeCopyAll', 'has room for')], 1),
    ('a caller in another file, only that file given', [(NORMAL, OPEN_IT), BATTLE], [PLAYER], [NOT_IN('PlayerSetStrengthHenry', r'it calls move_battle \(\S+player_normal\.c, not given\)')], 1),
    ('a caller in another file, both given, the called one with a new number', [(NORMAL, both(OPEN_IT, put('ui_work->move > 0.9f', 'ui_work->move > 0.9017f'))), BATTLE], None, [NOT_IN('move_battle', 'does not have the number'), NOT_IN('PlayerSetStrengthHenry', 'it calls move_battle'), NOT_IN('PlayerAnotherWorldNormalObj', 'it calls move_battle')], 1),
    ('a caller in another file, both given, and all fit', [(NORMAL, both(OPEN_IT, put('        sgVectorCopy(pos, p->pos);\n        pos[1] = p->pos[1];\n', '        sgVectorCopy(pos, p->pos);\n'))), BATTLE], None, [r'^ours +\S+ move_battle ', r'^ours +\S+ PlayerSetStrengthHenry ', r'^ours +\S+ PlayerAnotherWorldNormalObj '], 0),
    ('a function with other parameters, the file of its caller not given', [(PLAYER, put('void PlayerSetStrengthHenry(float strength)\n{\n', 'void PlayerSetStrengthHenry(int planted)\n{\n    float strength = (float)planted;\n')), ('include/player.h', put('void PlayerSetStrengthHenry(float strength);', 'void PlayerSetStrengthHenry(int planted);')),
     ('src/sh4/game/gamemain/game_stage.c', put('PlayerSetStrengthHenry(ratio);', 'PlayerSetStrengthHenry((int)ratio);'))], [PLAYER], [NOT_IN('PlayerSetStrengthHenry', r'GameStageStart \(\S+game_stage\.c, not given\) calls it')], 1),
    ('a function taken out of a table: the table stays and leads to it', [('src/sh4/game/event/memo_item.c', both(put('textevent_func_sitdown, memo_func_rot,', 'textevent_func_sitdown, textevent_func_rot,'), put('        if (functbl[aact->step](now_obj)) {', '        if (memo_func_rot(now_obj)) {')))], None, [NOT_IN('memo_func', 'changed values'), NOT_IN('memo_func_rot', 'memo_func leads to it, and that stays')], 1),
    ('a function changed together with the table that it uses', [('src/sh4/game/gamemain/game_item.c', both(put('{ 12, 12, 10, 8 },  /* ITEM_SMALL_BULLET */', '{ 12, 99, 99, 99 },  /* ITEM_SMALL_BULLET */'), put('use_item_default[kind][level] > 1)', 'use_item_default[kind][level] > 2)')))], None, [NOT_IN('GameItemGetDefaultNum', 'it uses use_item_default, whose changed values')], 1),
    ('a new text', [(RASTER, put('/* a color for pcPrimRect', 'extern void sfPrintfEXT(const char *, ...);\n/* a color for pcPrimRect')), (RASTER, lambda t: re.sub(r'(SwapFrameBuffer\([^;{]*\)\s*\n\{)', r'\1\n    sfPrintfEXT("a planted text");', t, count=1))], None, [r'^NOT IN IT .*raster\.c: the program does not have the text .a planted text'], 1),
    ('an empty text, which must not be found in the kernel table', [(PLAYER, both(put('// XBOX 0x0012caf0', 'extern void sfPrintfEXT(const char *, ...);\n// XBOX 0x0012caf0'), lambda t: re.sub(r'(int PlayerDamage\(int num, float damage\)\n\{\n).*?\n\}\n', r'\1    sfPrintfEXT("");\n    return 0;\n}\n', t, flags=re.S)))], None, [r'^ours +0x0012caf0 PlayerDamage '], 0),
    ('a new variable', [(PLAYER, both(put('// XBOX 0x0012caf0', 'static int planted_hits = 3;\n// XBOX 0x0012caf0'), put('    if (playerw[num].invincible) return 0;', '    if (playerw[num].invincible + planted_hits) return 0;')))], None, [r'^NOT IN IT  PlayerDamage .*the variable planted_hits has no place', r'^NOT IN IT  \S*planted_hits.*new'], 1),
    ('a variable that has become larger', [(RASTER, put('unsigned long dither_matrices[9] =', 'unsigned long dither_matrices[12] ='))], None, [r'^NOT IN IT .*raster\.c: a variable that is new, gone, of another size'], 1),
    ('a variable that has got a value', [('src/pc/wait_screen.c', 'value')], None, [r'^NOT IN IT  \S+ in xbox/src/pc/wait_screen\.c'], 1),
    ('the same with the only variable of its file', [('src/sh4/game/gamemain/game_misc.c', 'value')], None, [r'^NOT IN IT  helper_rank .*new kind'], 1),
    ('a variable that is gone', [(PLAYER, lambda t: re.sub(r'(?m)^static void (\*c_anim;|unused_player).*\n', '', t))], None, [r'^NOT IN IT .*player\.c: a variable that is new, gone'], 1),
    ('a variable renamed', [('src/sh4/game/gamemain/game_item.c', lambda t: re.sub(r'\buse_item_default\b', 'planted_default', t))], None, [r' 0 others of ours put in.* 0 things NOT in it'], 0),
    ('a variable that code points at is gone', [('src/sh4/game/gamemain/game_misc.c', 'nothelper')], None, [r'^NOT IN IT  helper_rank .*it is gone'], 1),
    ('a changed table', [('src/sh4/game/gamemain/game_item.c', put('{ 12, 12, 10, 8 },  /* ITEM_SMALL_BULLET */', '{ 12, 99, 99, 99 },  /* ITEM_SMALL_BULLET */'))], None, [r'^NOT IN IT  use_item_default .*changed values are not put in: 3 of its'], 1),
    ('a changed table in a file without a function', [('src/sh4/game/objs/scene_obj_data_water.c', put('POS(205.0f, 0.0f, -525.0f)', 'POS(206.0f, 0.0f, -525.0f)'))], None, [r'^NOT IN IT .*scene_obj_data_water\.c: changed values are not put in'], 1),
    ('two tables exchanged', [('src/sh4/game/event/spiral0/ev_spiral0_etc.c', lambda t: re.sub(r'\bMsgSpiral0_st07_(OpenKey|SealDoor)\b', lambda m: 'MsgSpiral0_st07_' + {'OpenKey': 'SealDoor', 'SealDoor': 'OpenKey'}[m[1]], t))], None, [r'^NOT IN IT|^ours'], None),
    ('new functions that nothing uses', [('src/sh4/sys/apps/sf_step.c', put('// XBOX 0x', 'int planted_public(int a) { return a * 42 + 7; }\nstatic int planted_static(int a) { return a * 3; }\n\n// XBOX 0x'))], None, [r'^NOT IN IT  planted_public .*a new function', r'^NOT IN IT  planted_static .*a new function'], 1),
    ('a new function that the compiler puts into its user', [(PLAYER, both(put('// XBOX 0x0012caf0', 'static __inline int planted_half(int a) { return a >> 1; }\n// XBOX 0x0012caf0'), put('    if (playerw[num].invincible) return 0;', '    if (planted_half(playerw[num].invincible)) return 0;')))], None, [r'^ours +0x0012caf0 PlayerDamage '], 0),
    ('a new function with the name of one in another file', [(PLAYER, both(put('/* Takes health from him:', 'int sfStepGet(void)\n{\n    int i, n = 0;\n\n    for (i = 0; i < 4; i++) {\n        if (playerw[i].life > playerw[i].def) n += i;\n        if (playerw[i].invincible) n -= 2;\n        if (playerw[i].def > 1.0f) n++;\n    }\n    return n;\n}\n\n/* Takes health from him:'), put('    if (GameGetGameLevel() == ACTION_LEVEL_BEGINNER) return 0;\n    mult = sgMathRandF() * 0.2f', '    if (sfStepGet() == 0) return 0;\n    mult = sgMathRandF() * 0.2f')))], None, [NOT_IN('PlayerDamage', 'sfStepGet is a function without a known place')], 1),
    ('two C++ functions of one name with other parameters, the whole tree', [('include/pc_sound.h', put('    int pause(int voice);', '    int pause(float x);\n    int pause(int voice);')), ('src/pc/sound/sound_pack.cpp', put('// XBOX 0x00016760 PC 0x00408ca0\nint SoundPack::pause(int voice)', 'int SoundPack::pause(float x)\n{\n    return x > 0.0f ? 1 : 0;\n}\n\n// XBOX 0x00016760 PC 0x00408ca0\nint SoundPack::pause(int voice)'))], 'all', [NOT_IN('SoundPack::pause', 'functions of this name')], 1),
    ('a method of a C++ class', [('src/pc/sound/sound_pack.cpp', 'method')], None, [r'^ours +0x\w+ SoundPack::'], 0),
    ('two functions of the same name, each private to its file', [('src/sh4/game/effect/particle/fire.c', 'twin')], None, [r'^(ours +0x0003dd30|NOT IN IT ) Generate_OnePtcl in xbox/src/sh4/game/effect/particle/fire\.c'], None),
    ('several changes in several files', [(PLAYER, FAST), ('src/sh4/sys/apps/sf_step.c', put('level++', 'level += 2')), ('src/sh4/sys/storage/sf_fileread.c', cut('0x0016f340')), ('src/sh4/game/gamemain/game_water.c', put('static int IsBright3F(int pos_no) { return 1; }', 'static int IsBright3F(int pos_no) { return 0; }'))], None,
     [r'^ours +0x0012caf0 PlayerDamage ', r'^ours +\S+ sfStepPush ', r'^NOT IN IT  sfFileFlush ', r'^NOT IN IT  IsBright3F '], 1),
    ('a file taken away', [('src/sh4/sys/apps/sf_step.c', 'delete')], 'all', [r'^NOT IN IT  sfStepPush ', r'^NOT IN IT  the variables in xbox/src/sh4/sys/apps/sf_step\.c'], 1),
    ('a changed header, one file given', [(HEAD, STAGE)], ['src/sh4/game/gamemain/game_stage.c'], [r'^ours +\S+ GameStageStart ', r'^NOT IN IT  what this header changes in other files in xbox/include/gamemain\.h'], 1),
    ('a changed header, the whole tree', [(HEAD, STAGE)], 'all', [r'^ours +\S+ PlayerBattleMain '], 0),
    ('a number in a header that changes hundreds of functions, some reached only by their address, the whole tree', [('include/sg_math.h', put('((m) / 0.005f)', '((m) / 0.006f)'))], 'all', [r'^ours +\S+ Make_Splay_Packet '], 1),
    ('a structure in a header that has grown, and a new inline function that nothing uses, the whole tree', [('include/player.h', put('    int who;  ', '    int planted_field[8]; int who;  ')), (HEAD, lambda t: t.replace('__inline int gameInAnotherWorld(void)', 'static __inline int planted_inline(int a) { return a * 3; }\n__inline int gameInAnotherWorld(void)', 1))], 'all',
     [r'^NOT IN IT  \w+ in xbox/src/\S+: the variable playerw is \d+ bytes here and has room for \d+', r'^NOT IN IT  planted_inline in xbox/include/gamemain\.h: a new function'], 1),
    ('a header in which only a comment is changed', [(HEAD, lambda t: '/* planted */\n' + t + '\n// planted, and an empty line\n\n')], ['src/sh4/game/gamemain/game_stage.c'], [r' 0 others of ours put in.* 0 things NOT in it'], 0),
]
def special(rel, t, how):          # changes that need to look at the text first
    if how == 'cursor': m = re.search(r'cursor_init\([^)]*\)\s*\n?\{.*?\n\}', t, re.S); return t[:m.start()] + re.sub(r'\b(0x)?([1-9]\d*)(?=[,)])', lambda q: (q[1] or '') + str(int(q[2]) - 1), m[0], count=1) + t[m.end():]
    if how == 'nothelper': return re.sub(r'\bhelper_rank\b', 'game_special_rank', re.sub(r'(?m)^static int helper_rank;.*\n', 'extern int game_special_rank;\n', t))
    if how == 'value': return re.sub(r'(?m)^(static int \w+);', r'\1 = 5;', t, count=1)
    if how == 'method': return LOT['a number'](t, random.Random(1), want=r'SoundPack::set\w+')
    if how == 'twin': return LOT['a number'](t, random.Random(3), want='Generate_OnePtcl')
# ---- changes drawn by lot
def bodies(t): return [x for x in ctext.split(t)[0] if t[:x.start].rstrip().split('\n')[-1].startswith('// XBOX 0x')]
def inside(t, r, pattern, new, want=None):
    F = [x for x in bodies(t) if not want or re.fullmatch(want, x.name)]; r.shuffle(F); q = ctext.quiet(t)
    for x in F:
        L = [m for m in re.compile(pattern).finditer(q, q.index('{', x.start), x.end)]
        if L: m = r.choice(L); return t[:m.start()] + new(m, r) + t[m.end():]
def whole(t, r):                   # a function with its line: (from, to)
    F = bodies(t); x = r.choice(F) if F else None; return (t.rfind('// XBOX', 0, x.start), x.end, x) if x else None
def rename(t, r): w = whole(t, r); return w and re.sub(rf'(?<![\w:]){re.escape(w[2].name)}\b', w[2].name + '_planted', t) if w and '::' not in w[2].name else None
def turn(t, r):
    F = bodies(t)
    if len(F) < 2: return None
    a, b = sorted(r.sample(F, 2), key=lambda x: x.start); i, j = t.rfind('// XBOX', 0, a.start), t.rfind('// XBOX', 0, b.start); return t[:i] + t[j:b.end] + t[a.end:j] + t[i:a.end] + t[b.end:]
def table(t, r):                   # a number outside of functions
    F = ctext.split(t)[0]; q = ctext.quiet(t); L = [m for m in re.finditer(r'(?<![\w.#])\d+(?:\.\d+f)?(?=\s*[,}])', q) if not any(x.start <= m.start() < x.end for x in F)]
    if L: m = r.choice(L); return t[:m.start()] + (f'{float(m[0][:-1]) + 1}f' if '.' in m[0] else str(int(m[0]) + 1)) + t[m.end():]
LOT = {
    'a number': lambda t, r, want=None: inside(t, r, r'(?<![\w.])\d+(?:\.\d+f)?(?![\w.])', lambda m, r: f'{float(m[0][:-1]) * r.choice((0.5, 2, 1.25))}f' if '.' in m[0] else str(int(m[0]) + r.choice((1, 2, 7))), want),
    'a sign': lambda t, r: inside(t, r, r'(?<=[\w)\] ])(?:==|!=|<=|>=|(?<![-<>=])[<>](?![<>=])| [-+*] )(?=[\w( ])', lambda m, r: {'==': '!=', '!=': '==', '<=': '<', '>=': '>', '<': '<=', '>': '>='}.get(m[0]) or r.choice([x for x in (' - ', ' + ', ' * ') if x != m[0]])),
    'a line out': lambda t, r: inside(t, r, r'(?<=\n)[ \t]+[^\n{};]*[\w)\]] ?(?:=[^\n{};=]*|\([^\n{};]*\));(?=[^\n]*\n)', lambda m, r: '    ;'),
    'a line doubled': lambda t, r: inside(t, r, r'(?<=;\n)[ \t]+[^\n{};]*[\w)\]] ?(?:=[^\n{};=]*|\([^\n{};]*\));(?=[^\n]*\n)', lambda m, r: m[0] + m[0]),
    'a function deleted': lambda t, r: (lambda w: w and t[:w[0]] + t[w[1]:])(whole(t, r)),
    'a function renamed': rename, 'two functions turned round': turn, 'a number in a table': table,
    'a line above a function out': lambda t, r: (lambda w: w and t[:w[0]] + t[t.index('\n', w[0]) + 1:])(whole(t, r)),
    'a new function': lambda t, r: (lambda w: w and t[:w[0]] + 'int planted_new(int a)\n{\n    return a * 11 + 5;\n}\n\n' + t[w[0]:])(whole(t, r)),
    'a new variable': lambda t, r: (lambda w: w and t[:w[0]] + r.choice(('static int planted_v = 9;\n', 'int planted_v;\n', 'float planted_v = 2.5f;\n')) + '\n' + t[w[0]:])(whole(t, r)),
}
def say(what, faults, r, words=(), status=None):
    global bad
    faults = faults + [f'it does not say {w}' for w in words if not re.search(w, r.stdout, re.M)] + ([f'exit status {r.returncode}, not {status}'] if status is not None and r.returncode != status else []); bad += bool(faults)
    L = [l for l in r.stdout.split('\n') if l.startswith(('ours', 'NOT IN IT', 'back', 'OLDER'))]; line = next((l for w in words for l in L if re.search(w, l)), L[0] if L else 'nothing is changed, nothing named')
    print(('kept       ' if not faults else 'NOT KEPT   ') + f'{what}: ' + (' '.join(line.split())[:170] + (f' ... and {len(L) - 1} lines more' if len(L) > 1 else '') if not faults else ' | '.join(faults[:4])), flush=True)
def plant(L):
    ours._h.clear()
    for f, how in L:
        p = C / f; t = p.read_text(errors='surrogateescape')
        if how == 'delete': p.unlink(); continue
        n = special(f, t, how) if isinstance(how, str) else how(t)
        if n is None or n == t: return f
        p.write_text(n, errors='surrogateescape')
def back(L): ours._h.clear(); [shutil.copyfile(R / 'xbox' / f, C / f) for f, _ in L]
def cases(want):
    global bad
    for what, L, given, words, status in CASES:
        if want and not any(w in what for w in want): continue
        f = plant(L)
        if f: print(f'NOT PLANTED {what} in {f}: the source has changed, this list must follow'); bad += 1; back(L); continue
        g = [] if given == 'all' else given or sorted({f for f, _ in L}); r, D = own(g); faults = verdict(r, D, g, header=any(f.endswith('.h') for f, _ in L)); say(what, faults, r, words, status)
        if what == 'a change that fits': chain(D)
        back(L)
def chain(D):
    """-b, the same again, and a judge between: with the copy as the first case has left it"""
    global bad
    r, E = own([PLAYER]); say('the same change again: the same file', [] if D == E else ['another file'], r)
    # a wrong variable, the judge over the whole changed tree, and own.py once more: its places must not follow the change
    f = 'src/sglib/renderer/TErender/sg_terender_light.c'; L = [(f, put('sg_vector_unit_y', 'sg_vector_unit_z'))]; hyena = 'src/sh4/game/enemy/hyena/en_hyena.c'; plant(L); r1, D1 = own([f]); run('tools/xbox/match.py'); r2, D2 = own([f]); r3, D3 = own([hyena])
    say('a judge between', (['the file is another one after the judge has looked at the changed tree'] if D1 != D2 else []) + (['an untouched file changes something'] if D3 != X.b else []) + verdict(r2, D2, [f]), r2, [r'^ours +\S+ sgTERenderLightAdd '], 0); back(L)
    b = 'work/xbox/link/planted-base.xbe'; step = 'src/sh4/sys/apps/sf_step.c'; (R / b).write_bytes(D); two = [(step, put('level++', 'level += 2'))]; plant(two); r, E = own([step], '-b', b)
    say('-b, a second change into the file with the first', verdict(r, E, [step], base=D), r, [r'^ours +\S+ sfStepPush ', r'^stays +0x0012caf0 PlayerDamage'], 0); (R / b).write_bytes(E)
    shutil.copyfile(R / 'xbox' / PLAYER, C / PLAYER); r, G = own([PLAYER], '-b', b); say('-b, the first change taken back', verdict(r, G, [PLAYER], base=E), r, [r'^back +0x0012caf0 PlayerDamage ', r'^stays +\S+ sfStepPush'], 0); (R / b).write_bytes(G)
    p = C / step; p.write_text(p.read_text().replace('level += 2', 'level += 2; sf_step_work.level *= sf_step_work.level * 3 + sf_step_work.level / 7')); r, G2 = own([step], '-b', b); say('-b, the second change grown out of its room', verdict(r, G2, [step], base=G), r, [r'^NOT IN IT  sfStepPush .*has room for', r'^OLDER  sfStepPush'], 1)
    back(two); r, G = own([step], '-b', b); say('-b, all changes taken back: the original again', verdict(r, G, [step], base=(R / b).read_bytes()) + ([] if G == X.b else ['not the original']), r, [r'^back +\S+ sfStepPush '], 0)
    # a function and its caller stand in the base as ours, and the next change fits for one of them only: both stay as the base has them, for they fit each other
    for what, how, words in (('the called one has grown', LONG, [r'^NOT IN IT  move_normal .*has room for', r'^NOT IN IT  PlayerAnotherWorldNormalObj .*it calls move_normal .*keeps what it has']), ('the called one is the original again', TOO, [r'^NOT IN IT  move_normal .*PlayerAnotherWorldNormalObj .*calls it.*keeps what it has'])):
        plant([(NORMAL, FITS)]); r, G = own([NORMAL]); (R / b).write_bytes(G); back([(NORMAL, 0)]); plant([(NORMAL, how)]); r, E = own([NORMAL], '-b', b); back([(NORMAL, 0)])
        say(f'-b, a pair in the base, {what}', verdict(r, E, [NORMAL], base=G) + ([] if E == G and G != X.b else ['not as the base has it']), r, words + [r'^OLDER  move_normal', r'^OLDER  PlayerAnotherWorldNormalObj'], 1)
    x = bytearray(D); x[0x200000] ^= 1; (R / b).write_bytes(x); r, _ = own([PLAYER], '-b', b); say('-b, a program changed outside of its functions', [], r, (), 2); (R / b).unlink()
    # what the result may not be written over
    for what, o in (('the original', 'original/xbox-us/default.xbe'), ('a source file', f'work/xbox/{NAME}/{RASTER}'), ('a file of xbox/', 'xbox/planted.xbe'), ('a file that is no program', 'work/xbox/link/planted.txt')):
        p = R / o; o.endswith('.txt') and p.write_text('mine'); was = p.read_bytes() if p.exists() else None; r = run('tools/xbox/link/own.py', f'work/xbox/{NAME}/{PLAYER}', '-o', o); say(f'-o over {what}', [] if (p.read_bytes() if p.exists() else None) == was else ['it was written over'], r, (), 2); o.endswith('.txt') and p.unlink()
    for what, a in (('-o with nothing behind it', ('-o',)), ('-b with a file that is not there', ('-b', 'nofile.xbe')), ('a file that is not there', ('nofile.c',))): r = run('tools/xbox/link/own.py', *a); say(what, ['a Python error'] if 'Traceback' in r.stderr else [], r, (), 2)
    shutil.copyfile(R / 'xbox' / PLAYER, C / PLAYER); plant([(PLAYER, FAST)])
def lot(n, seed):
    r = random.Random(seed); F = [f for f in TREE0 if LINE.search(TREE0[f])]; i = 0; tally = collections.Counter()
    while i < n:
        f = r.choice(F); kind = r.choice(list(LOT)); t = (C / f).read_text(errors='surrogateescape'); new = LOT[kind](t, r)
        if new is None or new == t: continue
        (C / f).write_text(new, errors='surrogateescape')
        try: obj(f, C)
        except SystemExit: back([(f, 0)]); continue      # does not compile
        q, D = own([f]); w = verdict(q, D, [f]); i += 1; tally['put in' if re.search(r'^ours', q.stdout, re.M) else 'named' if 'NOT IN IT' in q.stdout else 'no byte changes'] += 1; say(f'{i}. {kind}, {f}', w, q)
        if w: k = R / f'work/xbox/planted-own-{seed}-{i}'; k.mkdir(exist_ok=True); shutil.copyfile(C / f, k / pathlib.Path(f).name); (k / 'said.txt').write_text(f'{f}\n{q.stdout}{q.stderr}\n' + '\n'.join(w))
        back([(f, 0)])
    print('by lot: ' + ', '.join(f'{v} {k}' for k, v in tally.items()))

copy(); A = sys.argv[1:]
if '--lot' in A: i = A.index('--lot'); lot(int(A[i + 1]), int(A[i + 2]) if len(A) > i + 2 else 1)
else:
    if not A:
        r, D = own([]); three = set(re.findall(r'^ours +0x\w+ (\S+) ', r.stdout, re.M)); d = re.search(r'(\d+) other than', r.stdout); w = verdict(r, D, [])
        say('the untouched tree: the open functions and nothing else', w + ([] if three == {n for f, n in OPEN} else [f'put in: {", ".join(sorted(three))}']), r, (), 0); print(f'           {d and d[1]} bytes other than the owner\'s')
    cases(A)
shutil.rmtree(C); (R / OUT).unlink(missing_ok=True)
print('the promise is kept in all of them' if not bad else f'{bad} FAULTS'); sys.exit(bool(bad))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
