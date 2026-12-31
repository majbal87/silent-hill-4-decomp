"""Our compiled functions for the behaviour tests: builds a source file as tools/xbox/match.py does, takes a function out of the object, and links it to the
Xbox program's own addresses, so that it can run beside the original.
Where a name's address comes from, in this order:
  own       in the function's own piece of the object (its switch tables, itself)
  number    a number constant: a copy of ours, in the read-only place beside the function
  text      a text: where the game has the same text (the one the original function names, if it names one); else a copy of ours, which is said
  line      a function with a // XBOX line in its source: that line
  matched   tools/xbox/places.tsv: what the finished tree's matching code points at (tools/xbox/known.py). A changed tree does not change that list
  header    a function of Microsoft's library: the address beside its declaration in xbox/include
  block     a variable of a file whose block has a known place (by another of its variables, or by tools/xbox/blocks.tsv): that place and the distance inside the block
  copy      none of these, and the object has the function: a second function of ours is loaded, too. This is said
A name that has none of them makes the function NOT TESTABLE, with the name as the reason."""
import sys, re, struct, subprocess, pathlib, hashlib, os
R = pathlib.Path(__file__).resolve().parent.parent.parent.parent
for p in ('tools/xbox', 'tools/link'): sys.path.insert(0, str(R / p))
from coff import Obj, plain
import known
u = lambda b, f, o=0: struct.unpack_from('<' + f, b, o)
WIBO = R / 'toolchain/wibo/wibo'; BIN = R / 'toolchain/msvc7.1/Bin'; OUT = R / 'build/xbox/behave'; FLAGS = ['/O2', '/arch:SSE']
SRC = R / 'xbox/src'; RDATA = 0x1fc680, 0x20fe9c      # the program's section of constants
LINE = re.compile(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\(([^;{]*?)\)\s*(?:const)?\s*(?:/\*.*?\*/\s*|//[^\n]*\n\s*)*(?::[^{;]*)?[{;]', re.S)      # a comment may stand in front of the {
def compile_file(src, near=None, tree=None):
    """source file -> Obj. near: the source file whose folder and settings count, when src is a changed copy of one file; tree: the tree whose headers count (a folder with src and
    include; without it xbox/). An object is kept by a checksum of the text, the settings and every header of the tree, so a changed header makes a new one"""
    src = pathlib.Path(src); near = pathlib.Path(near or src); tree = pathlib.Path(tree or R / 'xbox'); text = src.read_bytes()
    flags = FLAGS + (re.search(r'^// FLAGS (.*)', near.read_text(errors='replace'), re.M) or [0, ''])[1].split()
    key = hashlib.sha1(text + repr((flags, str(near.relative_to(tree)), headers(tree))).encode()).hexdigest()[:20]; o = OUT / 'obj' / f'{near.stem}-{key}.obj'
    if not o.exists():
        o.parent.mkdir(parents=True, exist_ok=True); cl = next(p for p in BIN.iterdir() if p.name.lower() == 'cl.exe'); tmp = o.with_suffix(f'.{os.getpid()}.obj')
        p = subprocess.run([str(WIBO), str(cl), '/nologo', '/c', *flags, '/I' + str((tree / 'include').relative_to(R)), '/I' + str(near.parent.relative_to(R)), '/Itoolchain/msvc7.1/Include', '/Itoolchain/msvc7.0/Include', f'/Fo{tmp.relative_to(R)}', str(src.resolve().relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
        if p.returncode or not tmp.exists(): tmp.unlink(missing_ok=True); raise SystemExit(f'{src} does not compile:\n{p.stdout}{p.stderr}')
        os.replace(tmp, o)
    return Obj(o)
_h = {}
def headers(tree):
    """a checksum of every header of a tree, those beside the sources too (pc/shaders)"""
    if tree not in _h: _h[tree] = hashlib.sha1(b''.join(p.relative_to(tree).as_posix().encode() + b'\0' + p.read_bytes() for d in ('include', 'src') for p in sorted((tree / d).rglob('*.h')))).hexdigest()
    return _h[tree]
_names = {}
def names():
    """-> what the project knows of the program's names: lines {file: {name: (address, static?, result, parameters)}}, glob {name: address}, syms {name or 'file name': address},
    seen {the same: which matching code showed it, 'file:function'}, at {address: [(file, name)]}: the // XBOX lines. syms and seen are tools/xbox/places.tsv's"""
    if _names: return _names
    lines = {}; glob = {}; at = {}; P = known.Places()
    if not P.rows: raise SystemExit('tools/xbox/places.tsv is not there or empty: git checkout tools/xbox/places.tsv brings it back')
    for f in sorted([*SRC.rglob('*.c'), *SRC.rglob('*.cpp')]):
        T = f.read_text(errors='replace'); rel = str(f.relative_to(R)); d = lines[rel] = {}
        for a, q, n, par in LINE.findall(T):
            st = bool(re.search(r'\bstatic\b', q)); d[n] = (int(a, 16), st, q.strip(), par); at.setdefault(int(a, 16), []).append((rel, n))
            if not st: glob[n] = int(a, 16)
    _names.update(lines=lines, glob=glob, syms=P.syms, at=at, seen=P.seen); return _names
def base_name(n):
    n = plain(n) if n[0] in '?@' else n.split('@')[0]; return n[1:] if n.startswith('_') else n
class NoAddress(Exception): pass

class Linker:
    """puts functions of one object into the machine's place for our code"""
    def __init__(s, m, obj, rel, at=None, give=None):
        s.m = m; s.o = obj; s.rel = rel; s.next = at or 0x04000000; s.said = []; s.done = {}; s.how = {}; s.N = names(); s.give = give or {}; s.orig = b''; s.blocks = {}; s.sites = []
    def room(s, n, al=16): a = (s.next + al - 1) // al * al; s.next = a + n; return a
    def sec_of(s, fn):
        for y in s.o.symbols:
            if y and y.type == 0x20 and y.sec > 0 and plain(y.name) == fn: return s.o.sections[y.sec - 1], y
        return None, None
    def load(s, fn):
        """-> (address of our function, bytes of it)"""
        x, y = s.sec_of(fn)
        if x is None: raise NoAddress(f'{fn} is not in our object')
        others = [z for z in s.o.symbols if z and z.type == 0x20 and z.sec == x.num and z.value > y.value]; end = min([z.value for z in others] + [x.size])
        if (x.num, y.value) in s.done: return s.done[(x.num, y.value)]
        a = s.room(end - y.value); size = end - y.value; s.done[(x.num, y.value)] = (a, size); code = bytearray(x.data[y.value:end]); s.m.w(a, bytes(code))
        while size and code[size - 1] == 0x90: size -= 1
        s.done[(x.num, y.value)] = (a, size)
        for off, k, t in x.relocs:
            if not y.value <= off < end: continue
            o = off - y.value; z = s.o.symbols[k]; add = u(code, 'i', o)[0]
            to = a + z.value - y.value if z.sec == x.num and y.value <= z.value < end else s.where(z, t, fn, add)
            v = to + add - (a + o + 4) if t == 0x14 else to + add
            if t not in (6, 0x14): raise NoAddress(f'a link of kind {t:#x} to {z.name}')
            s.m.w32(a + o, v); s.sites.append((a + o, t, to, z.name, fn))
        return a, size
    def note(s, how, what): s.how.setdefault(how, []).append(what)
    def where(s, z, t, fn, add=0):
        n = base_name(z.name); N = s.N
        if n in s.give: s.note('given', n); return s.give[n]
        if z.name.startswith('__real@') or z.name.startswith('__xmm@'):
            d = bytes.fromhex(re.search(r'@([0-9a-f]+)$', z.name)[1])[::-1]; a = s.done.get(z.name)
            if a is None: a = s.done[z.name] = s.room(len(d), 8); s.m.w(a, d)
            s.note('number', z.name); return a
        if z.name.startswith('??_C'):
            x = s.o.sections[z.sec - 1]; d = x.data[z.value:]; img = bytes(s.m.base['img'].view); L = []; p = img.find(d)
            while p >= 0: L.append(p + 0x10000); p = img.find(d, p + 1)
            named = [a for a in L if struct.pack('<I', a) in s.orig]
            L.sort(key=lambda a: not RDATA[0] <= a < RDATA[1])      # a short text can stand by chance among the instructions, too: the constants first
            if named or L: s.note('text', d); return (named or L)[0]
            a = s.done.get(z.name)
            if a is None: a = s.done[z.name] = s.room(len(d), 4); s.m.w(a, d)
            s.said.append(f'the game has no text {d!r}: a copy of ours is used'); return a
        own = N['lines'].get(s.rel, {})
        if n in own: s.note('line', n); return own[n][0]
        if z.cls == 3 and f'{s.rel} {n}' in N['syms']: s.note('matched', n); return N['syms'][f'{s.rel} {n}']
        if n in N['glob'] and z.cls != 3: s.note('line', n); return N['glob'][n]
        if z.cls != 3 and n in N['syms']: s.note('matched', n); return N['syms'][n]
        lib = next((a for a, v in library().items() if v[0] == n), None)
        if lib: s.note('header', n); return lib
        if z.type == 0x20 and z.sec > 0:
            s.said.append(f'{n} stands in our object as a function of its own, and no address of it is known: ours is called'); return s.load(plain(z.name))[0]
        if z.sec > 0:
            b = s.block(z.sec, z.value)
            if b is not None: s.note('block', n); return b + z.value
        raise NoAddress(f'no address is known for {n}')
    def block(s, num, value=0):
        """where the game has the place `value` of this section of our object, less `value`: by the nearest names before and behind it whose place is known"""
        if num not in s.blocks:
            c = {}
            for y in s.o.symbols:
                if y and y.sec == num and y.cls in (2, 3) and not y.name.startswith(('$', '.', '??_', '__real')):
                    n = base_name(y.name); a = s.N['syms'].get(f'{s.rel} {n}' if y.cls == 3 else n)
                    if a is not None: c[y.value] = a - y.value
            if not c:      # nothing in it has a known place: tools/xbox/blocks.tsv, made from the order of the files
                for l in (R / 'tools/xbox/blocks.tsv').read_text().splitlines():
                    q = l.split('\t')
                    if q[0] == s.rel and q[1] == s.o.sections[num - 1].name: c.update({y.value: int(q[3], 16) - y.value for y in s.o.symbols if y and y.sec == num and plain(y.name) == q[2]})
            s.blocks[num] = c
        c = s.blocks[num]; before = max((v for v in c if v <= value), default=None); behind = min((v for v in c if v >= value), default=None)
        if before is None and behind is None: return None
        if None not in (before, behind) and c[before] != c[behind]: s.said.append(f'the neighbours of the variable at +{value:#x} of its block give two places for it ({c[before] + value:#x}, {c[behind] + value:#x}): the first is taken')
        return c[before] if before is not None else c[behind]

def offsets(rel, want, inc=()):
    """numbers the compiler knows (offsetof, sizeof, enum names): {key: C expression} -> {key: value}. The file is compiled with a list of them at its end"""
    f = R / rel; keys = list(want); body = '\n'.join(f'  (int)({want[k]}),' for k in keys)
    t = OUT / 'probe' / (hashlib.sha1((rel + body + repr(inc)).encode()).hexdigest()[:16] + f.suffix); t.parent.mkdir(parents=True, exist_ok=True)
    cpp = f.suffix == '.cpp'
    t.write_text(f'#include "{f.name}"\n' + ''.join(f'#include "{i}"\n' for i in inc) + '#include <stddef.h>\n' + ('extern "C" ' if cpp else '') + 'int behave_numbers[] = {\n' + body + '\n};\n')
    o = compile_file(t, f); y = next(y for y in o.symbols if y and y.name == '_behave_numbers'); x = o.sections[y.sec - 1]
    return dict(zip(keys, u(x.data, f'{len(keys)}i', y.value)))

def kinds_of(params, structs=()):
    """a C parameter list -> the letters machine.Stop knows"""
    out = ''; params = re.sub(r'/\*.*?\*/', '', params, flags=re.S).strip()
    if params in ('', 'void'): return ''
    for p in params.split(','):
        p = ' '.join(p.split())
        if '*' in p or '[' in p: out += 'p'
        elif re.search(r'\b(sgVec4|sgVec3|sgQuat|sgVector\w*)\b', p): out += 'p16'
        elif re.search(r'\bsgMat4\b', p): out += 'p64'
        elif re.search(r'\b(sgMatrixPtr|sgVectorPtr)\b', p): out += 'p'
        elif re.search(r'\bfloat\b|\bFLOAT\b', p): out += 'f'
        elif re.search(r'\bdouble\b', p): out += 'd'
        elif re.search(r'\b(u64|s64|__int64|LONGLONG)\b', p): out += 'q'
        elif re.search(r'\bD3DXVECTOR3\b', p): out += 'v12'
        elif p == '...': return None
        else: out += 'i'
    return out
_lib = {}
def library():
    """the library functions our headers declare: {address: (name, kinds, result, callee clears the stack?)}"""
    if _lib: return _lib
    for h in sorted((R / 'xbox/include').glob('xbox_*.h')):
        for l in re.sub(r',\s*\n\s*', ', ', h.read_text(errors='replace')).splitlines():
            m = re.match(r'\s*(?:extern "C" )?([\w ]+?[\s*]+)(__stdcall|__fastcall|__cdecl|WINAPI)?\s*(\w+)\(([^;]*)\)(?: const)?;\s*/\*\s*(?:\d+:\s*)?(0x[0-9a-f]+)', l)
            if not m: continue
            res, cc, n, par, a = m.groups(); k = kinds_of(par)
            if k is None or int(a, 16) in _lib or int(a, 16) <= 0x172250: continue
            if cc == '__fastcall': q = re.findall(r'[a-z]\d*', k); k = ''.join('<>'[i:i + 1] + c for i, c in enumerate(q))
            r = 'v' if res.strip() == 'void' else 'f' if 'float' in res and '*' not in res else 'i'
            _lib[int(a, 16)] = (n, k, r, cc in ('__stdcall', '__fastcall', 'WINAPI'))
    return _lib
if __name__ == '__main__':
    for a, v in sorted(library().items()): print(hex(a), *v)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
