"""Which functions does the source name, and the compiler drops them all the same? No byte of the program says whether such a text is right.
A function without a place of its own is mostly inside others: the compiler has put it there (inline), and their bytes prove it. But where nothing comes of the call, the compiler leaves the
whole function out: `if (Count() == MAX) AllDone();` with an empty AllDone leaves neither the test nor Count. The name stands in the text of a compared function, so a search for names does
not see it. This tool asks the compiler: it builds the file with that function cut short (it returns 0 at once, its text stands behind the return and is dead; if that changes nothing, 1; a structure: an empty one),
and looks whether any compared function that names it, or names one that names it, comes out with other bytes. If none does, it is dropped.
tools/xbox/match.py calls look() in a run over the whole tree and compares the answer with tools/xbox/not-in-program.tsv (kind `dropped`): one that is not listed is a fault (EXTRA).
Looked at: functions of the source files and inline functions of the headers. Not looked at: a function whose text is empty; one that only the preprocessor's lines name.
What it does not see: a function of which only a part is dropped.
The answers are kept in build/xbox/dropped.json, each with a checksum of the file and of all headers that it reads, so only what has changed is asked again.
It is no program of its own: python3 -I tools/xbox/match.py runs it."""
import sys, os, re, json, hashlib, shutil, subprocess, pathlib, itertools, collections, concurrent.futures as cf
R = pathlib.Path(__file__).resolve().parent.parent.parent
for p in ('tools/xbox', 'tools/link'): sys.path.insert(1, str(R / p))
import ctext
from coff import Obj, plain
W = R / 'toolchain/wibo/wibo'; BIN = R / 'toolchain/msvc7.1/Bin'; KEEP = R / 'build/xbox/dropped.json'; TMP = R / f'build/xbox/dropped-{os.getpid()}'; FLAGS = ['/O2', '/arch:SSE']
def shape(o):
    """{function: its bytes and what each link names} of an object; labels go by the place they stand for"""
    out = {}
    for y in o.symbols:
        if not (y and y.type == 0x20 and y.sec > 0): continue
        x = o.sections[y.sec - 1]; end = min([z.value for z in o.symbols if z and z.type == 0x20 and z.sec == y.sec and z.value > y.value] + [x.size]); L = []
        for off, k, t in x.relocs:
            if y.value <= off < end: z = o.symbols[k]; L.append((off - y.value, t, z.value - y.value if z.sec == y.sec and z.name[0] == '$' else z.name))
        out[plain(y.name)] = (x.data[y.value:end], L)
    return out
def cut(text, x, value):
    """the text with the function x cut short -> (text, does it return nothing?)"""
    i = x.end - len(x.body); void = re.search(r'\bvoid\b', x.head) and '*' not in x.head or '::' in x.name and not x.head
    kind = re.sub(r'\b(static|extern|__inline|__forceinline|inline)\b', '', x.head).strip(); first = 'return;' if void else f'static {kind} cut_; return cut_;' if value is None else f'return {value};'
    return text[:i] + '{ ' + first + ' ' + text[i:x.end] + ' }' + text[x.end:], void
class Look:
    def __init__(s, root, files, deps, done, extra):
        """root: the folder with src and include; files: [source file]; deps {file: the headers it read, by their paths in the project}; done {file: names of the functions that are compared};
        extra(file) -> its own settings"""
        s.root = root; s.done = done; s.extra = extra; s.rel = lambda f: 'xbox/' + f.relative_to(root).as_posix(); s.base = {}; s.n = itertools.count(); h = {}
        def sum_(p):
            if p not in h: h[p] = hashlib.sha1(p.read_bytes()).hexdigest()
            return h[p]
        s.key = {f: hashlib.sha1(repr(('1', FLAGS, extra(f), sum_(f), [(s.rel(R / d), sum_(R / d)) for d in deps[f]])).encode()).hexdigest() for f in files if f in deps}; s.deps = {f: {R / d for d in deps[f]} for f in s.key}
        s.text = {f: f.read_text(errors='surrogateescape') for f in files}; s.split = {f: ctext.split(s.text[f]) for f in files}
        s.heads = {p: p.read_text(errors='surrogateescape') for d in ('include', 'src') for p in sorted((root / d).rglob('*.h'))}; s.hsplit = {p: ctext.split(t) for p, t in s.heads.items()}
        s.mac = {}; [s.mac.update(x[2]) for x in s.hsplit.values()]
    def build(s, f, text=None, head=None):
        """-> the object of f, or of f with another text, or with another text of one header (header, text); None if it does not compile"""
        d = TMP / f'{f.stem}-{next(s.n)}'; d.mkdir(parents=True); src = f; inc = s.root / 'include'
        if text is not None: src = d / f.name; src.write_text(text, errors='surrogateescape')
        if head:
            inc = d / 'include'; inc.mkdir()
            for p in (s.root / 'include').iterdir(): (inc / p.name).write_text(head[1], errors='surrogateescape') if p == head[0] else (inc / p.name).symlink_to(p)
        rel = lambda p: str(p.relative_to(R)); cl = next(p for p in BIN.iterdir() if p.name.lower() == 'cl.exe'); o = d / 'o.obj'
        p = subprocess.run([str(W), str(cl), '/nologo', '/c', *FLAGS, *s.extra(f), '/I' + rel(inc), '/I' + rel(f.parent), '/Itoolchain/msvc7.1/Include', '/Itoolchain/msvc7.0/Include', f'/Fo{rel(o)}', rel(src)], cwd=R, capture_output=True, text=True, errors='replace')
        r = shape(Obj(o)) if not p.returncode and o.exists() else None; shutil.rmtree(d); return r
    def users(s, f, name):
        """the compared functions of f whose text leads to the name, through others without a place and through macros and inline functions"""
        if f not in s.base:
            B = collections.defaultdict(set); fs, _, mac = s.split[f]; m = {**s.mac, **mac}
            for x in [x for p in s.deps[f] if p in s.hsplit for x in s.hsplit[p][0]] + list(fs): B[x.name] |= {w for w in ctext.used(re.findall(r'\w+', x.body), m)}
            s.base[f] = [B, None]
        B = s.base[f][0]; seen = {name}; todo = [name]; out = set()
        while todo:
            n = todo.pop().split('::')[-1]
            for k, words in B.items():
                if n in words and k not in seen:
                    seen.add(k)
                    if k in s.done[f]: out.add(k)
                    else: todo.append(k)
        return out
    def shown(s, f, x, header=None):
        """does a compared function of f that leads to x change when x is cut short? -> True, False, or None: no trial compiles"""
        U = s.users(f, x.name); some = False
        if not U: return False
        if s.base[f][1] is None: s.base[f][1] = s.build(f)
        for v in (0, 1, None):
            if v is None and some: break
            t, void = cut(s.heads[header] if header else s.text[f], x, v); r = s.build(f, head=(header, t)) if header else s.build(f, t)
            if r is None: continue
            some = True
            if any(r.get(u) != s.base[f][1].get(u) for u in U): return True
            if void: break
        return False if some else None
def look(root, files, deps, done, extra, named, hnamed, jobs=4):
    """named [(file, function)]: those without a place that something names; hnamed [(header, function)] likewise -> ([(file or header as in the lists, function)] that are dropped, how many were
    asked, [those of which no trial compiles])"""
    L = Look(root, files, deps, done, extra); kept = json.loads(KEEP.read_text()) if KEEP.exists() else {}; TODO = []; words = lambda x: re.search(r'\w', x.body)
    for f, n in named:
        x = next((x for x in L.split[f][0] if x.name == n), None)
        if x and words(x) and f in L.key: TODO.append((L.rel(f), n, x, None, [f]))
    for h, n in hnamed:
        x = next((x for x in L.hsplit[h][0] if x.name == n), None)
        if x and words(x) and h.parent == root / 'include': TODO.append((L.rel(h), n, x, h, [f for f in L.key if h in L.deps[f]]))
    def ask(q):
        rel, n, x, h, F = q; k = f'{rel} {n}'; was = kept.get(k)
        if was and was[0] and any(L.rel(f) == was[1] and L.key[f] == was[2] for f in F): return k, was      # shown by a file that is as it was
        all_ = hashlib.sha1(''.join(L.key[f] for f in F).encode()).hexdigest()
        if was and was[0] is False and was[2] == all_: return k, was
        got = [None]
        for f in (f for f in F if L.users(f, n)):
            r = L.shown(f, x, h); got.append(r)
            if r: return k, [True, L.rel(f), L.key[f]]
        return k, [False if False in got or len(got) == 1 else None, '-', all_]
    try:
        with cf.ThreadPoolExecutor(jobs) as ex: got = dict(ex.map(ask, TODO))
    finally: shutil.rmtree(TMP, ignore_errors=True)
    KEEP.parent.mkdir(parents=True, exist_ok=True); t = KEEP.with_suffix(f'.{os.getpid()}.tmp'); t.write_text(json.dumps({**kept, **got})); os.replace(t, KEEP)
    pick = lambda v: [(rel, n) for rel, n, *_ in TODO if got[f'{rel} {n}'][0] is v]; return pick(False), len(TODO), pick(None)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
