"""Is every name that the Xbox sources use defined somewhere, only once, and declared everywhere as what it is? The Xbox twin of tools/link/defined.py.
A call of a function that exists nowhere, or that another file declares with other parameters, leaves the same bytes as the right call, because the address of a
call is the linker's to fill in. So the judge's comparison does not show it, and tools/xbox/match.py asks here when it builds the whole tree.
  python3 -I tools/xbox/defined.py            looks at the objects of the judge's last build (build/xbox/tree) and at the text of xbox/
  python3 -I tools/xbox/defined.py -v         also lists every declaration that is written out in a source file and not in a header, and what the scan could not read
  python3 -I tools/xbox/defined.py --write    writes tools/xbox/libnames.txt again (needs work/xbox/libnames.tsv, which tools/xbox/libnames.py makes)
What it looks for:
  nowhere     a name that is used, that no object of ours defines or gives room (a global without a value), and that is not in tools/xbox/libnames.txt
  twice       a name that two objects define so that the linker must refuse. Not counted: copies of inline functions and of texts, of which the linker keeps one
  types       a function or variable that two declarations give different types (tools/xbox/decls.py reads them; parameters' own names do not count, and an array
              without a length fits every length). VIEWS below are the ones that are meant so, each with its reason
  undeclared  a function of ours that a C file calls without a declaration in reach: the compiler then takes any arguments
  two names   a variable without a definition whose place in the Xbox program lies inside a variable of ours with another name; two variables of ours that overlap
  left over   a declaration in a header or a source of ours for something that no file defines and no function's text names. What a file keeps to itself (static) counts for that file
              only: a declaration elsewhere of the same name means something that is not there. "not on the Xbox" in the comment on its line or on the line
              above says that it is known and stays (some functions' bytes hang on the number of declarations in front of them)
tools/xbox/libnames.txt says which names are Microsoft's: those that the sources ask for, no others, the place of each (a call that leads elsewhere is a fault: two exchanged
library calls show only here), and how each is known:
  table     work/xbox/libnames.tsv has the name (open signature sets), and where the judge read an address for it, it is the table's
  kernel    the kernel's table (tools/xbox/kernel.py)
  pc list   tools/link/libnames.txt has it, so Microsoft's own libraries of the PC compiler do; its place here lies in Microsoft's part of the program
  place     only that matching code calls it in Microsoft's part of the program. The name was chosen by whoever wrote the call
  no place  the compiler or the PC list has it, but no matching code shows a place
What this does not see: a declaration inside a function's body without `extern`; a name that is defined but is not the right one, when both have the same bytes
(the places of identical functions are one); an address nothing that matches points to.
Exit status: 0 all is right. 1 something is not. 2 there are no objects."""
import sys, re, ast, json, pathlib, collections, importlib.util
R = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(R / 'tools/link')); sys.path.insert(0, str(R / 'tools/xbox'))
from coff import Obj, plain
import decls as D
_s = importlib.util.spec_from_file_location('defined_pc', R / 'tools/link/defined.py'); _m = importlib.util.module_from_spec(_s); _s.loader.exec_module(_m)      # the PC's tool has the same name
census, users, PCLIST = _m.census, _m.users, _m.listed
LIST = R / 'tools/xbox/libnames.txt'; TABLE = R / 'work/xbox/libnames.tsv'; OBJS = R / 'build/xbox/tree'
LIBS = ((0x172251, 0x17f15c), (0x17f160, 0x1fc674))      # Microsoft's code: the end of .text, and the sections D3D to XPP with their data
SHARED = {0x172250: 'the empty function', 0x73670: 'the one that returns 0', 0xf1bd0: 'the one that returns 1'}      # many functions of the game became one there: the place says nothing about the name
COMPILER = {'__fltused': 'the compiler asks for it wherever a file uses floats'}
_door = 'a stage\'s doors: each table is a structure of its own, of which StageDoors (game_scenelink.c) is only the beginning'; _rail = 'a file of rails: head and points in one structure, which en_wheel.h shows as the heads it begins with'
VIEWS = {**{f'{x}_doors': _door for x in 'rl sb fr mz bd ie hs cm'.split()}, **{f'en_raildata_{x}': _rail for x in ('bd', 'hs', 'test')}}      # as in the PC source
theirs = lambda a: any(lo <= a < hi for lo, hi in LIBS)

def listed():
    """tools/xbox/libnames.txt -> {name as the compiler writes it: (how it is known, its place or None)}"""
    out = {}
    if LIST.exists():
        for l in LIST.read_text().splitlines():
            if l and l[0] != '#': n, how, at = l.split('\t'); out[n] = (how, int(at, 16) if at != '-' else None)
    return out
def table():
    """work/xbox/libnames.tsv -> {name: {its addresses}}, or None"""
    if not TABLE.exists(): return None
    T = collections.defaultdict(set)
    for l in TABLE.read_text().splitlines()[1:]:
        q = l.split('\t')
        if q[5] != 'offset': T[q[1]].add(int(q[0], 16))
    return T
def kernel():
    t = ast.parse((R / 'tools/xbox/kernel.py').read_text())
    return {v.rstrip('*') for x in t.body if isinstance(x, ast.Assign) and getattr(x.targets[0], 'id', '') == 'NAMES' for v in ast.literal_eval(x.value).values()}
bare = lambda n: plain(n[6:] if n.startswith('__imp_') else n)
def known(n, at, T, K, P):
    """how a name that no object defines is known to be Microsoft's -> a word of the list, or None"""
    if at is not None and not theirs(at): return None
    if bare(n) in T: return 'table'
    if bare(n) in K: return 'kernel'
    if at is None: return 'no place' if n in COMPILER or n in P else None
    return 'pc list' if n in P or '__imp_' + n in P else 'place'

def variables(objs):
    """{name: (size, file)} of the public variables our objects define or give room; {name: [files]} for the ones without a value that several give room"""
    V = {}; room = collections.defaultdict(list)
    for rel, o in objs:
        for y in o.symbols:
            if not y or y.cls != 2 or y.type == 0x20: continue
            if not y.sec and y.value: room[y.name].append(rel); V[plain(y.name)] = max(V.get(plain(y.name), (0,)), (y.value, rel))
            elif y.sec > 0 and not y.name.startswith(('??_', '__real', '__xmm')) and o.sections[y.sec - 1].kind() != '.text':
                x = o.sections[y.sec - 1]; V[plain(y.name)] = (min([z.value for z in o.syms_in(y.sec) if z.value > y.value] + [x.size]) - y.value, rel)
    return V, {n: F for n, F in room.items() if len(F) > 1}

def look(objs, place=None, root=None, deps=None, verbose=False):
    """objs [(file, Obj)]; place(name) -> its address in the Xbox program by the judge's links, or None; root: the folder with src and include;
    deps: {file: the headers it read}. -> (is all right?, [lines to print]); the last line is the count"""
    root = root or R / 'xbox'; place = place or (lambda n: None); say = []; N = collections.OrderedDict(); L = listed(); T = table()
    def bad(kind, text): N[kind] = N.get(kind, 0) + 1; say.append('NAMES    ' + text)
    for k in ('nobody defines', 'defined twice', 'declared with different types', 'called without a declaration', 'two names for one variable', 'left over'): N[k] = 0
    open_, two = census(objs); V, rooms = variables(objs)
    # where each of our functions stands, by its // XBOX line: to say what a name without a definition should have been
    at_place = collections.defaultdict(set); src = {}
    for rel, o in objs:
        src[rel] = (R / rel).read_text(errors='replace')
        for a, q, n in re.findall(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\(', src[rel]): at_place[int(a, 16)].add(n)
    spans = sorted((place(n), z[0], n, z[1]) for n, z in V.items() if place(n) is not None)
    def there(n):
        a = place(plain(n))
        if a is None: return ''
        if a in SHARED: return f'; the Xbox program calls {SHARED[a]} ({a:#x}) there'
        if at_place.get(a): return f'; the Xbox program has {", ".join(sorted(at_place[a]))} there ({a:#x})'
        for b, z, m, f in spans:
            if b <= a < b + z: return f'; that place, {a:#x}, lies in {m} + {a - b:#x} of {f}'
        return f'; its place is {a:#x}'
    # 1. defined nowhere
    for n in sorted(open_):
        a = place(plain(n))
        if n not in L:
            t = there(n); kind = 'two names for one variable' if 'lies in' in t else 'nobody defines'
            bad(kind, f'{plain(n)} is defined nowhere, neither in xbox/src nor in Microsoft\'s libraries as far as tools/xbox/libnames.txt lists them: used in {users(n, objs)}{t}')
        elif a is not None and not theirs(a): bad('nobody defines', f'{plain(n)} is a name of Microsoft\'s libraries, but the game has something of its own there: used in {users(n, objs)}{there(n)}')
        elif a is not None and L[n][1] not in (None, a): bad('nobody defines', f'{plain(n)} is called at {a:#x}, but tools/xbox/libnames.txt has it at {L[n][1]:#x}: another function of Microsoft\'s was meant, or the list is old (defined.py --write). Used in {users(n, objs)}')
        elif a is not None and T and L[n][0] == 'table' and a not in T.get(bare(n), {a}): bad('nobody defines', f'{plain(n)} is called at {a:#x}, but the list of Microsoft\'s names has it at {", ".join(map(hex, sorted(T[bare(n)])))}: used in {users(n, objs)}')
    # 2. defined twice
    for n, U in sorted(two.items()): bad('defined twice', f'{plain(n)} is defined twice, so the linker would refuse: in {", ".join(U)}')
    for n, U in sorted(rooms.items()): bad('defined twice', f'{plain(n)} is given room in {len(U)} files without `extern`; the linker makes them one: {", ".join(U[:6])}')
    # 3. two of our variables on one place
    end = 0; last = None
    for b, z, m, f in spans:
        if b < end and m != last: bad('two names for one variable', f'{m} ({f}) stands at {b:#x}, inside {last}')
        if b + z > end: end = b + z; last = m
    # 4. the declarations
    S = D.Scan([root / 'include', root / 'src']); by = collections.defaultdict(list)
    for d in S.decls:
        if not d.static: by[d.name].append(d)
    for name, L_ in sorted(by.items()):
        types = collections.OrderedDict()
        for d in L_: types.setdefault(d.type, []).append(d)
        K = list(types)
        if name in VIEWS or all(D.same(a, b) for i, a in enumerate(K) for b in K[i + 1:]): continue
        bad('declared with different types', f'{name} is declared with different types: ' + '; '.join(f'{D.show(t, name)} in {", ".join(f"{d.file}:{d.line}" for d in X[:3])}' + (f' and {len(X) - 3} more' if len(X) > 3 else '') + (' (defined there)' if any(d.body for d in X) else '') for t, X in types.items()))
    if deps is not None:
        for rel, o in objs:
            if not rel.endswith('.c'): continue
            reach = {rel, *deps.get(rel, ())}
            for y in o.symbols:
                if y and y.cls == 2 and not y.sec and not y.value and y.name not in L and y.name[0] == '_' and by.get(plain(y.name)) and not any(d.file in reach for d in by[plain(y.name)]):
                    bad('called without a declaration', f'{plain(y.name)} is called in {rel} without a declaration: it is declared in {", ".join(sorted({d.file for d in by[plain(y.name)] if not d.body})) or "no header"}')
    # 5. left over (xbox_*.h describe Microsoft's library, whether used or not)
    have = {plain(y.name) for _, o in objs for y in o.symbols if y and y.cls == 2 and (y.sec or y.value)}; used = {plain(y.name) for _, o in objs for y in o.symbols if y and y.cls == 2 and not y.sec and not y.value}
    bodies = {d.name for d in S.decls if d.body and not d.static}; marked = 0; text = {}; private = {(d.file, d.name) for d in S.decls if d.static}
    named = {n for f, W in S.named_in.items() for n in W if (f, n) not in private}      # a call that the compiler left out, because it can never come there, counts as a use
    for name, L_ in sorted(by.items()):
        H = [d for d in L_ if not pathlib.Path(d.file).name.startswith('xbox_')]
        if not H or name in have or name in used or name in bodies or name in named: continue
        for d in H:
            t = text.setdefault(d.file, (R / d.file).read_text(errors='replace').split('\n'))
            if any('not on the xbox' in x.lower() for x in t[d.line - 2:d.line]): marked += 1
            else: bad('left over', f'{name} is declared in {d.file}:{d.line}, but nothing defines or uses it')
    hand = [(n, d) for n, X in by.items() for d in X if not d.file.endswith('.h') and not d.body and not re.search(r'// XBOX 0x', text.setdefault(d.file, (R / d.file).read_text(errors='replace').split('\n'))[d.line - 2])]      # with a // XBOX line: an inline function of a header whose copy stands here
    here = [(n, d) for n, d in hand if any(x.file == d.file and x.body for x in by[n])]; hand = [x for x in hand if x not in here]
    again = [(n, d) for n, d in hand if len({(x.file, x.line) for x in by[n] if not x.body}) > 1]
    if verbose:
        for n, d in sorted(hand, key=lambda x: (x[1].file, x[1].line)): say.append(f'BY HAND  {d.file}:{d.line}: {D.show(d.type, n)}' + ('   (declared elsewhere too)' if (n, d) in again else ''))
        for o in S.odd: say.append(f'UNREAD   {o[0]}:{o[1]}: {o[2]}')
    good = not any(N.values()); C = collections.Counter(L[n][0] for n in open_ if n in L); old = sorted(set(L) - open_)
    for n in old: say.append(f'         {plain(n)} is in tools/xbox/libnames.txt, but the sources do not ask for it any more')
    say.append('names: ' + ', '.join(f'{k} {v}' for k, v in N.items()) + f'; {sum(C.values())} are Microsoft\'s by the list tools/xbox/libnames.txt ({", ".join(f"{v} {k}" for k, v in C.most_common())}); {len(hand)} declared by hand in a source file, {len(again)} of them also elsewhere; {marked} left over and marked "not on the Xbox"' + (f'; {len(VIEWS)} seen through another type on purpose' if VIEWS else ''))
    return good, say

def main():
    from known import only_xbox; only_xbox()
    objs = []; deps = {}
    for o in sorted(OBJS.rglob('*.obj')):
        if re.search(r'\.(tie\d+|\d+\.tmp|tmp)\.obj$', o.name): continue
        c = next((c for c in ((R / 'xbox' / o.relative_to(OBJS)).with_suffix(x) for x in ('.c', '.cpp')) if c.exists()), None)
        if c is None: continue                                       # the source is gone
        rel = str(c.relative_to(R)); objs.append((rel, Obj(o))); p = o.with_suffix('.dep')
        if p.exists(): deps[rel] = json.loads(p.read_text())['deps']
    if not objs: print('There are no objects: python3 -I tools/xbox/match.py makes them.'); return 2
    at = {}; f = R / 'work/xbox/match-symbols.tsv'
    if f.exists(): at = {q[1]: int(q[0], 16) for q in (l.split('\t') for l in f.read_text().splitlines()[1:])}
    if '--write' in sys.argv:
        T = table()
        if T is None: print('work/xbox/libnames.tsv is not there: python3 -I tools/xbox/libnames.py makes it.'); return 2
        K = kernel(); P = PCLIST(); was = listed(); now = {}
        for n in census(objs)[0]:
            a = at.get(plain(n)); how = known(n, a, T, K, P)
            if how: now[n] = (how, a if a is not None else min(T[bare(n)]) if how == 'table' and len(T.get(bare(n), ())) == 1 else None)      # no code of ours calls it: the table's place
        LIST.write_text('# The names of Microsoft\'s library and of the console\'s kernel that the Xbox sources use, as the compiler writes them; how each is known (tools/xbox/defined.py\n# says what the words mean); its address in the Xbox program, where matching code of ours shows it. Made by tools/xbox/defined.py --write.\n' + ''.join(f'{n}\t{h}\t{a and hex(a) or "-"}\n' for n, (h, a) in sorted(now.items())))
        print(f'tools/xbox/libnames.txt: {len(was)} names before, {len(now)} now')
        for n in sorted(set(now) - set(was)): print(f'  new: {n} ({now[n][0]})')
    good, say = look(objs, place=at.get, deps=deps, verbose='-v' in sys.argv); print(*say, sep='\n')
    return 0 if good else 1

if __name__ == '__main__': sys.exit(main())
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
