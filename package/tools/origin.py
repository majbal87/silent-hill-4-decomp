"""Whose code is in Konami's five small programs? A table: functions and bytes.
  python3 -I package/tools/origin.py              all of them that check.py has linked
  python3 -I package/tools/origin.py CheckSpec -v     one, with every function of Konami's

How it is known: check.py links our objects and Microsoft's libraries to a file that equals the original. The linker's map of that link says for each
address which object or library member it came from. So where the file is equal, the table is proven; for a program that is not equal yet it says so.
Kinds:
  Konami's            a function written in package/konami/<program>, with what the compiler makes for the classes declared there (tables of messages,
                      destructors, clean-up for exceptions)
  Microsoft's headers small functions and class templates of MFC, ATL and the C runtime that the compiler put into Konami's objects
  a library           a member of libcmt (C runtime), nafxcw (MFC), atls (ATL), dinput8 (tables of keyboard, mouse and joystick, kept among the code)
  jumps               6 bytes for each function of Windows that is called directly
  filler              between the functions"""
import sys, re, pathlib, collections
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import check
from coff import plain
from libs import members
from programs import PROGRAMS

def own_names(p):
    """(classes, functions) that the sources of a program define"""
    classes = set(); funcs = set()
    for f in check.sources(p).glob('*.[ch]*'):
        t = re.sub(r'/\*.*?\*/|//[^\n]*|"[^"\n]*"', ' ', f.read_text(errors='replace'), flags=re.S)
        classes |= set(re.findall(r'\b(?:class|struct)\s+(?:ATL_NO_VTABLE\s+)?(\w+)\s*(?::[^;{]*)?\{', t))
        funcs |= set(re.findall(r'^(?:[A-Za-z_][\w\s\*&"<>:]*?[\s\*&])(\w+)\s*\([^;{}]*\)\s*(?:throw\(\)\s*)?\{', t, re.M))
    return classes, funcs

def whose(name, classes, funcs):
    """is a piece of one of our objects Konami's (True) or from Microsoft's headers (False)?"""
    q = re.match(r'__(?:unwindfunclet|ehhandler|catch|tryend)\$(.+?)(?:\$\d+)?$', name)
    if q: name = q[1]                                             # clean-up for the function whose name follows
    if name.startswith(('$L', '_$E')): return None                # belongs to the function before it, or to a variable of the file
    q = re.match(r'\?(\w+)@@Y', name)
    if q or not name.startswith('?'): return (q[1] if q else plain(name)) in funcs          # a plain function; those of ATL have @ATL@@ here
    for c in classes:
        if re.search(rf'@{c}@@|\?\?_?[0-9A-Z]{c}@@', name): return True
    return False

def true_size(p, obj, name):
    """the size of a library's piece as its member has it. What stands behind it up to the next name in the map has no name there: dinput8's tables"""
    lib, mem = obj.split(':', 1); T, inc, dirs = check.tools(PROGRAMS[p]['cl']); f = next((q for d in dirs for q in d.iterdir() if q.name.lower() in (lib.lower(), lib.lower() + '.lib')), None)
    for n, d, off in members(f.read_bytes()) if f else ():
        if d[:2] == b'\x4c\x01' and pathlib.PureWindowsPath(n).name.lower() == mem.lower():
            o = check.Obj(n, d)
            for y in o.symbols:
                if y and y.name == name and y.sec > 0: return o.sections[y.sec - 1].size - y.value
    return None

def table(p, verbose):
    D = check.folder(p); f = D / check.linked_as(p).replace('\\', '/'); m = D / 'out.map'
    if not f.exists() or not m.exists(): return None
    g = check.original(p); F = check.File(f); equal = F.b == g.now; classes, funcs = own_names(p); at = {}
    for l in m.read_text(errors='replace').splitlines():
        q = re.match(r'\s+0001:([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(.*)', l)
        if q: at.setdefault(int(q[3], 16), []).append((q[2], 'f' in q[4].split()[:-1], q[4].split()[-1]))
    nm, va, rs, ro, fl, vs = F.sec[0]; T = F.rd(va, rs); A = sorted(a for a in at if va <= a < va + vs) + [va + vs]; bytes_ = collections.Counter(); count = collections.Counter(); own = []; before = {}
    if A[0] > va: A.insert(0, va); at[va] = [('?', False, '?')]
    for a, b in zip(A, A[1:]):
        names = at[a]; obj = names[0][2]; size = b - a; code = T[a - va:b - va]; tail = len(code) - len(code.rstrip(b'\xcc' if b'\xcc' in code[-1:] else b'\x90')); tail = min(tail, 15); fun = any(n[1] for n in names)
        if ':' in obj: kind = obj.split(':')[0].lower().replace('.lib', ''); kind = 'jumps' if obj.lower().endswith(('.dll', '.drv')) else kind
        elif obj == '?': kind = 'filler'
        else:
            w = [x for x in (whose(n[0], classes, funcs) for n in names) if x is not None]; k = any(w) if w else before.get(obj, True); before[obj] = k; kind = "Konami's" if k else "Microsoft's headers"
            if k and fun: own.append((a, size - tail, plain(names[0][0])))
        if any(n[0] == '_DirectInput8Create@20' for n in at.get(b, [])):          # dinput8's tables stand in front of its jump
            z = true_size(p, obj, names[0][0])
            if z and size - z > 1000: bytes_['dinput8'] += size - z - tail; size = z + tail
        bytes_[kind] += size - tail; bytes_['filler'] += tail; count[kind] += fun
    if verbose: print(*[f'   {a:#x} {z:5} {n}' for a, z, n in own], sep='\n')
    return equal, vs, count, bytes_

def main():
    A = sys.argv[1:]; P = [a for a in A if a in PROGRAMS] or list(PROGRAMS)
    for p in P:
        t = table(p, '-v' in A)
        if t is None: print(f"{PROGRAMS[p]['file']}: not linked yet (package/tools/check.py {p})"); continue
        equal, total, count, bytes_ = t; print(f"{PROGRAMS[p]['file']}: {total:,} bytes of code" + ('' if equal else '; NOT EQUAL TO THE ORIGINAL YET, so this is only what our link says'))
        for k in ["Konami's", "Microsoft's headers"] + sorted(x for x in bytes_ if x not in ("Konami's", "Microsoft's headers", 'jumps', 'filler')) + ['jumps', 'filler']:
            if bytes_[k]: print(f'   {k:22}{count[k] or "":>6}{bytes_[k]:>10,}{bytes_[k] / total:>8.1%}')

if __name__ == '__main__': main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
