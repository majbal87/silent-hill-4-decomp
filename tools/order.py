"""order.py: the order in memory of variables without a value, told from their NAMES alone. No compiler is run.

THE RULE (found by experiment and in C1.DLL at 0x106016b6; checked against the compiler on 1,299 file statics at once;
`--selftest` repeats the check with 524 statics, of the file and inside a function, and 325 globals)
  Every variable gets a number from 0 to 1023, its KEY, made from its name only:
      h = 0xb170a1bf
      for every 4 characters of the name, as one little-endian number d:   h = (d + h) * 1025;  h ^= h >> 6
      for every character c left over (0 to 3 of them):                    h = (c + h) * 1025;  h ^= h >> 6
      h = h * 1664525 + 0x3c6ef35f                                         (all in 32 bits)
      key = (h ^ (h >> 16)) & 1023
  The variables of one file that have no value stand in memory by rising key. Two with the same key: the one declared LATER stands
  first (the first declaration counts, an `extern` line in a header too). Type and size play no part; each is aligned as its type asks.
  What "the name" is:
    a variable of the file, `static` or not, in C and in C++:   the plain name as written (`pause_work`)
    a `static` inside a C function:                             `?name@?N??function@@9@9`, N = 1 for the function's outermost block,
                                                                2, 3, ... for the further `{` blocks of that function in the order they open
  What comes where:
    1. variables without `=`: by key. `static` ones the source never mentions are left out (see 4). This is the first part of the block.
    2. variables written with `= 0` (or `= {0}`), static or not, inside functions too: behind part 1, in the order written.
    3. in a C file, a variable without `static` and without `=` is not in the block at all: the linker puts it at the far end of the
       program (0x13d6200 to 0x13dc3fc), the last file's first, and inside one file again by rising key, same key: declared later first.
       If several files have it so, the first of them in link order counts (tried with the linker). But a variable of an aligned type (`__declspec(align(16))`)
       stays in its file's block and follows rule 1. So does every such variable of a C++ file.
    4. a `static` that the source mentions gets its place even when no code is left that uses it (dead code, a static or inline function
       nobody calls, a function the linker removes later); one that is never mentioned gets none.
    5. each stands on its type's line; anything of 64 bytes or more, array or structure, starts on a multiple of 8 whatever it holds.
  C++ extras (seen, not needed so far): a `static` inside a C++ function gets a section of its own, in the reverse of the order declared;
  static members of a class (`int K::x;`) do not follow the plain name's key.

USE
  python3 -I tools/order.py NAME...                 the order of these names (given in the order declared); also from standard input
  python3 -I tools/order.py -k NAME...              the same with each name's key
  python3 -I tools/order.py --fit 'a b ? d' NAME... which of the names can stand at the `?` of a wanted order (several `?` allowed)
  SH4_LINK=<you> python3 -I tools/order.py --file src/.../x.c [old=new] [name+0] [name-0] [name+s] [name-s]
        the file's variables in the game's order with their keys, what breaks the rule, and the prototype's names for the file.
        It reads work/link-<you> (run tools/link/ready.py first). The extra words try a change without touching the source:
        old=new another name; name+0 "written with = 0"; name-0 "written without a value"; name+s / name-s with / without `static`.
  SH4_LINK=<you> python3 -I tools/order.py --all [-v]   every file: in order or not (-v: the whole report of those that are not)
  python3 -I tools/order.py --selftest              compiles 850 names and compares (needs the toolchain; a few seconds)
A name inside a function is written  function/name  or  function/N/name  (N the block number), or as the object file has it.
From Python: key(name), order(names), local(function, name, block)."""
import sys, struct, re, pathlib, collections
R = pathlib.Path(__file__).resolve().parent.parent
M32 = 0xffffffff

def c1hash(name):
    """the 32-bit hash the compiler's first pass gives an identifier (C1.DLL and C1XX.DLL of 13.00.9466)"""
    s = name.encode('latin1'); h = 0xb170a1bf; i = 0; n = len(s)
    while n - i >= 4:
        t = ((struct.unpack_from('<I', s, i)[0] + h) * 0x401) & M32; h = t ^ (t >> 6); i += 4
    while i < n:
        c = s[i] - 256 if s[i] > 127 else s[i]
        t = ((c + h) * 0x401) & M32; h = t ^ (t >> 6); i += 1
    return (h * 0x19660d + 0x3c6ef35f) & M32

def local(function, name, block=1):
    """the name the compiler hashes for a static inside a C function"""
    return f'?{name}@?{block}??{function}@@9@9'

def spoken(n):
    """function/name, function/N/name, an object file's name (_x, ?x@?1??f@@9@9) or a plain name -> the name that is hashed"""
    if '/' in n:
        q = n.split('/'); return local(q[0], q[-1], int(q[1]) if len(q) == 3 else 1)
    return n

def from_object(n):
    """an object file's symbol -> the name that is hashed"""
    if n.startswith('?'):
        if re.match(r'\?\w+@@3', n): return n[1:].split('@@')[0]          # a C++ global: ?name@@3HA -> name
        return n
    return n[1:] if n.startswith('_') else n

def key(name):
    h = c1hash(spoken(name)); return (h ^ (h >> 16)) & 0x3ff

def order(names):
    """names in the order of their first declaration -> their order in memory"""
    names = list(dict.fromkeys(names))
    return [n for _, _, n in sorted((key(n), -i, n) for i, n in enumerate(names))]

def show(n):
    """a hashed name, short for people: ?x@?1??f@@9@9 -> f/x"""
    m = re.fullmatch(r'\?(\w+)@\?(\d+)\?\?(\w+)@@9@9', n)
    if m: return f'{m[3]}/{m[1]}' if m[2] == '1' else f'{m[3]}/{m[2]}/{m[1]}'
    return n

# ---------------------------------------------------------------- which names fit a wanted order
def fit(wanted, candidates):
    """wanted: names in the wanted order with '?' for the unknown ones. For each '?': the candidates whose key lies between its neighbours'."""
    out = []
    for i, w in enumerate(wanted):
        if w != '?': continue
        lo = next((x for x in reversed(wanted[:i]) if x != '?'), None); hi = next((x for x in wanted[i + 1:] if x != '?'), None)
        a = key(lo) if lo else 0; b = key(hi) if hi else 1023; good = []
        for c in candidates:
            k = key(c)
            if a <= k <= b:
                note = ''
                if lo and k == a: note = f' (same key as {lo}: only if declared before it)'
                if hi and k == b: note += f' (same key as {hi}: only if declared after it)'
                good.append((k, c, note))
        out.append((i, lo, a, hi, b, sorted(good)))
    return out

# ---------------------------------------------------------------- the prototype's names for a file
def proto_names(rel):
    """the prototype's variables for a source file: [(name, size or None, type text, where)], where = '' for the file's own, else the
    function that has it as a static. Statics inside functions are told apart from plain locals by the program's symbols (`name$123`),
    which stand next to the file's other local symbols."""
    p = R / 'original/ps2-e3-prototype/dwarf2cpp/E3' / rel.replace('src/', '', 1)
    if not p.exists(): return None
    b = (R / 'original/ps2-e3-prototype/SLUS_208.73').read_bytes(); u = lambda f, o: struct.unpack_from('<' + f, b, o)
    sho = u('I', 32)[0]; S = [u('10I', sho + 40 * i) for i in range(u('H', 48)[0])]; t = next(x for x in S if x[1] == 2); st = S[t[6]][4]
    Y = []                                                      # (name, address, size, kind, local?)
    for i in range(0, t[5], 16):
        n, v, z, inf, _, sh = u('IIIBBH', t[4] + i)
        Y.append((b[st + n:b.index(b'\0', st + n)].decode('latin1'), v, z, inf & 15, inf >> 4 == 0))
    size = {}; stat = {}; addr = {}
    for n, v, z, k, loc in Y:
        if k == 1: size.setdefault(n, z); stat.setdefault(n, loc); addr.setdefault(n, v)
    text = p.read_text(errors='replace'); starts = {int(a, 16) for a in re.findall(r'// Start address: (0x[0-9a-f]+)', text)}
    out = []; fn = None; depth = 0; locs = collections.defaultdict(dict); tops = []
    for l in text.splitlines():
        if not l.strip() or l.startswith(('typedef', '//')): continue
        if l.startswith('{'): depth = 1; continue
        if l.startswith('}'): depth = 0; fn = None; continue
        if depth == 0:
            m = re.match(r'^(?!struct |union |enum |class )(.*?)\b(\w+)((?:\[\w*\])*);\s*$', l)
            if m and '(' not in l.replace('(*', ''): tops.append((m[2], size.get(m[2]), ('static ' if stat.get(m[2]) else '') + (m[1] + m[3]).strip() + (f' @{addr[m[2]]:x}' if m[2] in addr else ''), ''))
            m = re.match(r'^[\w\s\*]+?\b(\w+)\(.*\)\s*$', l)
            if m: fn = m[1]
        elif fn:
            m = re.match(r'^\t(?!//)(.*?)\b(\w+)((?:\[\w*\])*);\s*$', l)
            if m: locs[m[2]].setdefault(fn, (m[1] + m[3]).strip())
    topn = {x[0] for x in tops}
    anchor = [i for i, (n, v, z, k, loc) in enumerate(Y) if loc and ((k == 2 and v in starts) or (k == 1 and n in topn))]
    lo, hi = (min(anchor) - 40, max(anchor) + 40) if anchor else (0, len(Y))
    for i, (n, v, z, k, loc) in enumerate(Y):
        if k == 1 and '$' in n and lo <= i <= hi and n.split('$')[0] in locs:
            for f, ty in locs[n.split('$')[0]].items(): out.append((n.split('$')[0], z, ty, f + ('' if anchor else ' ?')))
    return tops + sorted(set(out))

# ---------------------------------------------------------------- one file against the game
_print = print
_M = None
def model():
    global _M
    if _M is None:
        sys.path.insert(0, str(R / 'tools/link'))
        from model import Model
        _M = Model()
    return _M

def unit_of(rel):
    M = model(); rel = rel.rstrip('/')
    un = next((x for x in M.units if x.rel == rel or x.rel.endswith('/' + rel)), None)
    if un is None: sys.exit(f'{rel}: not among the compiled files of the link folder (run tools/link/ready.py first)')
    return un

def entries(un, changes=()):
    """every variable without a value of one compiled file: dicts with name (as hashed), old (before the tried changes), size, off (in our
    block; None for a global the linker places), addr (in the game, or None), zero (written with = 0), static, common, votes (links that tell addr)"""
    M = model(); cpp = un.rel.endswith('.cpp'); text = un.src.read_text(errors='replace')
    ren = {}; plus0 = set(); minus0 = set(); pluss = set(); minuss = set()
    for c in changes:
        if '=' in c: a, b = c.split('=', 1); ren[spoken(a)] = spoken(b)
        elif c.endswith('+0'): plus0.add(spoken(c[:-2]))
        elif c.endswith('-0'): minus0.add(spoken(c[:-2]))
        elif c.endswith('+s'): pluss.add(spoken(c[:-2]))
        elif c.endswith('-s'): minuss.add(spoken(c[:-2]))
        else: sys.exit(f'do not understand {c}')
    plain_text = re.sub(r'/\*.*?\*/|//[^\n]*', lambda m: re.sub(r'[^\n]', ' ', m[0]), text, flags=re.S)
    TYPE = r'(?:(?:[A-Za-z_]\w*|__declspec\(\s*align\(\d+\)\s*\))[ \t\*]+)+'
    def written(n):
        """(where in the source the variable is written, is it written with `= ...`): a guess from the text; the object's own order is the check"""
        b = re.fullmatch(r'\?(\w+)@\?\d+\?\?(\w+)@@9@9', n)
        if b:
            f = re.search(r'\b' + re.escape(b[2]) + r'\s*\([^;{}]*\)\s*\{', plain_text)
            m = re.compile(r'\bstatic\b[^;]*?\b' + re.escape(b[1]) + r'[ \t]*(?:\[[^\]\n]*\][ \t]*)*([=;,])').search(plain_text, f.end() if f else 0)    # also the 2nd name of `static int a = 0, b;`
            return (m.end(), m[1] == '=') if m else ((f.end() if f else -1), False)
        m = re.search(r'^[ \t]*' + TYPE + r'(?:[^;(){}\n]*,[ \t\*]*)?' + re.escape(n) + r'[ \t]*(?:\[[^\]\n]*\][ \t]*)*([=;,])', plain_text, re.M)
        if m: return m.end(), m[1] == '='
        m = re.search(r'\b' + re.escape(n) + r'\b', plain_text)
        return (m.start() if m else -1), False
    has_value = lambda n: written(n)[1]
    E = []
    for p in un.pieces:
        if p.group != '.bss' or p.comdat: continue
        S = [y for y in p.syms if not y.name.startswith(('$', '.'))]
        for i, y in enumerate(S):
            end = S[i + 1].value if i + 1 < len(S) else p.size
            a = p.symvotes[y.value].most_common(1)[0][0] if y.value in p.symvotes else None
            E.append(dict(name=from_object(y.name), size=end - y.value, off=y.value, addr=a, zero=None, static=y.cls == 3, common=False, votes=sum(p.symvotes[y.value].values()) if y.value in p.symvotes else 0))
    # which of them were written with "= 0": the object has the ones without a value first, by key
    E.sort(key=lambda e: e['off']); k = 0
    while k < len(E) and (k == 0 or key(E[k]['name']) >= key(E[k - 1]['name'])) and not has_value(E[k]['name']): k += 1
    for i, e in enumerate(E): e['zero'] = i >= k
    for y in un.obj.symbols:
        if y and y.cls == 2 and y.sec == 0 and y.value:
            E.append(dict(name=from_object(y.name), size=y.value, off=None, sym=y.idx, addr=M.ext.get(y.name), zero=False, static=False, common=True, votes=sum(M.extvotes[y.name].values()) if y.name in M.extvotes else 0))
    # where each is written in the source: the order of the "= 0" ones. Two with the same key: our object's own order tells which was
    # declared later (a declaration in a header counts, which the text of the .c file does not show)
    for i, e in enumerate(E):
        e['decl'] = written(e['name'])[0] * 1000 + i
        e['tie'] = e['off'] if e['off'] is not None and not e['zero'] else -e['sym'] if e['common'] else 10 ** 12 - e['decl']
    for e in E:
        e['old'] = e['name']
        if e['name'] in ren: e['name'] = ren[e['name']]
        if e['old'] in plus0: e['zero'] = True; e['common'] = False
        if e['old'] in minus0: e['zero'] = False; e['common'] = not e['static'] and not cpp
        if e['old'] in pluss: e['static'] = True; e['common'] = False
        if e['old'] in minuss: e['static'] = False; e['common'] = not e['zero'] and not cpp
    return E

_USERS = None
def other_users(un, objname):
    """the other compiled files that use this name of the object file (then it cannot be `static`)"""
    global _USERS
    if _USERS is None:
        _USERS = collections.defaultdict(set)
        for v in model().units:
            for y in v.obj.symbols:
                if y and y.cls == 2 and y.sec == 0: _USERS[y.name].add(v.rel)
    return _USERS.get(objname, set()) - {un.rel}

def suggest(un):
    """what would give the game's order with the fewest guesses: the block is [names by rising key][`= 0` ones as written], so find where
    the second part most likely begins (the cut that leaves the most names in rising order before it and the fewest out of it), then say
    which variables behind the cut to write with `= 0`, which before it stand at a place their name does not give (the name is wrong, or
    for a static inside a function the block number), and which globals need `static`. Returns (change words for --file, notes)."""
    COMMON0 = sys.modules['model'].COMMON0; cpp = un.rel.endswith('.cpp')
    E = entries(un); G = sorted((e for e in E if e['addr'] is not None and e['addr'] < COMMON0), key=lambda e: e['addr'])
    obj = lambda e: e['name'] if e['name'].startswith('?') else '_' + e['name']
    K = [(key(e['name']), e['tie']) for e in G]; notes = []
    limit = len(G)
    for i, e in enumerate(G):
        if e['common'] and other_users(un, obj(e)):          # (a global our object has in its block, an aligned one, stays there without a value)
            notes.append(f"{show(e['name'])} is used by other files, so it cannot be `static`: it and all behind it were written with `= 0`"); limit = i; break
    def rising(n):           # the longest rising run among the first n: its members
        best = []            # per element: (length, previous index)
        for i in range(n):
            l, pv = 1, None
            for j in range(i):
                if K[j] <= K[i] and best[j][0] + 1 > l: l, pv = best[j][0] + 1, j
            best.append((l, pv))
        if not best: return []
        i = max(range(n), key=lambda i: (best[i][0], -i)); run = []
        while i is not None: run.append(i); i = best[i][1]
        return run[::-1]
    pn = proto_names(un.rel) or []; proven = {(fn.rstrip(' ?') + '/' if fn else '') + n for n, z, ty, fn in pn}
    def cost(n):             # a name of ours out of place is cheap to doubt, the prototype's is not; each `= 0` is a small guess too
        run = set(rising(n))
        return sum(4 if re.sub(r'/\d+/', '/', show(G[i]['name'])) in proven else 1.5 for i in range(n) if i not in run) + (len(G) - n)
    s = min(range(limit + 1), key=lambda n: (cost(n), -n))
    while s and G[s - 1]['zero']: s -= 1          # what we already write with `= 0` at the cut stays so
    run = set(rising(s))
    ch = []
    for i, e in enumerate(G[:s]):
        if e['zero']: ch.append(show(e['name']) + '-0')
        if e['common']: ch.append(show(e['name']) + '+s')
        if i not in run:
            lo = max((K[j][0] for j in run if j < i), default=0); hi = min((K[j][0] for j in run if j > i), default=1023)
            notes.append(f"{show(e['name'])} (key {K[i][0]}) stands where a key from {lo} to {hi} belongs: another name" + (', or another block number' if e['name'].startswith('?') else '') + (', or it is the first of the `= 0` ones' if all(j < i for j in run) else ''))
    for e in G[s:]:
        if not e['zero']: ch.append(show(e['name']) + '+0')
    tail = G[s:]
    if any(a['decl'] > b['decl'] for a, b in zip(tail, tail[1:])):
        notes.append('the `= 0` ones must be written in this order (ours are written in another): ' + ', '.join(show(e['name']) for e in tail))
    for e in E:
        if e['addr'] is not None and e['addr'] >= COMMON0 and not e['common']: ch.append(show(e['name']) + ('-s' if e['static'] else '-0'))
    return ch, notes

def file_report(rel, changes=(), print=print):
    un = unit_of(rel); COMMON0 = sys.modules['model'].COMMON0; cpp = un.rel.endswith('.cpp')
    E = entries(un, changes)
    # our order as the rule gives it
    block = [e for e in E if not e['common']]
    ours = sorted((e for e in block if not e['zero']), key=lambda e: (key(e['name']), e['tie'])) + sorted((e for e in block if e['zero']), key=lambda e: e['decl'])
    for i, e in enumerate(ours): e['rank'] = i
    known = sorted((e for e in block if e['addr'] is not None and e['addr'] < COMMON0), key=lambda e: e['addr'])
    away = [e for e in block if e['addr'] is not None and e['addr'] >= COMMON0]
    # the variables that break the order: those outside the longest run that rises in both orders
    best = []
    for e in known:
        e['run'] = 1 + max((x['run'] for x in best if x['rank'] < e['rank']), default=0); best.append(e)
    need = max((e['run'] for e in known), default=0); bad = []; last = 10 ** 9
    for e in reversed(known):
        if e['run'] == need and e['rank'] < last: need -= 1; last = e['rank']
        else: bad.append(e)
    bad = {id(e) for e in bad}
    print(f'{un.rel}: {len(block)} variables in the block, {len(known)} with an address in the game' + (' (C++: globals without a value stay in the block)' if cpp else ''))
    print('  in the game\'s order. key = the number the name gives; "no value" stand first by rising key, "= 0" behind them as written')
    print('  address      size  gap   key  written    name' + ('  (tried: ' + ' '.join(changes) + ')' if changes else ''))
    prev = None
    for e in known:
        gap = e['addr'] - prev if prev is not None else 0; prev = e['addr'] + e['size']
        print(f"  {e['addr']:#010x} {e['size']:6} {gap if gap else '':>4} {key(e['name']) if not e['zero'] else '':>5}  {'= 0' if e['zero'] else 'no value':9}  {show(e['name'])}" + (f"  (was {show(e['old'])})" if e['old'] != e['name'] else '') + ('   <-- out of order' if id(e) in bad else '') + ('' if e['votes'] > 1 else '   (one link only)'))
    for e in block:
        if e['addr'] is None: print(f"  {'?':>10} {e['size']:6}      {key(e['name']) if not e['zero'] else '':>5}  {'= 0' if e['zero'] else 'no value':9}  {show(e['name'])}   (no matching code tells where the game has it)")
    for e in away:
        print(f"  {e['addr']:#010x} {e['size']:6}      {key(e['name']):>5}  {'= 0' if e['zero'] else 'no value':9}  {show(e['name'])}   <-- the game has it among the globals at the end of the program: no `static`, no value")
    com = sorted((e for e in E if e['common']), key=lambda e: (e['addr'] is None, e['addr'] or 0))
    if com:
        print('  globals without a value (the linker places them, by rising key inside one file):')
        cin = [e for e in com if e['addr'] is not None and e['addr'] >= COMMON0]
        for e in com:
            where = '' if e['addr'] is None else '   <-- inside the files\' blocks in the game: it was `static` or had `= 0`' if e['addr'] < COMMON0 else ''
            wrong = ''
            if e in cin:
                i = cin.index(e)
                if i and (key(cin[i - 1]['name']), cin[i - 1]['tie']) > (key(e['name']), e['tie']): wrong = '   <-- key lower than the one before'
            print(f"  {(hex(e['addr']) if e['addr'] is not None else '?'):>10} {e['size']:6}      {key(e['name']):>5}  {'global':9}  {show(e['name'])}" + (f"  (was {show(e['old'])})" if e['old'] != e['name'] else '') + where + wrong)
    ok = not bad and not away and all(e['addr'] is None or e['addr'] >= COMMON0 for e in com)
    print('  RESULT: ' + ('the names give the game\'s order' if ok else 'not the game\'s order') + (f' ({sum(e["addr"] is None for e in block)} without an address are not judged)' if any(e['addr'] is None for e in block) else ''))
    if not ok and not changes:
        ch, notes = suggest(un)
        if ch: print('  the likeliest repair (try it: add these words to the command): ' + ' '.join(ch))
        for n in notes: print('      ' + n)
    pn = proto_names(un.rel)
    # room between two neighbours that our block does not have: a variable our source lacks
    have = {re.sub(r'.*/', '', show(e['name'])) for e in E}; holes = []
    byoff = sorted((e for e in block if e['off'] is not None), key=lambda e: e['off']); nxt = {id(a): b for a, b in zip(byoff, byoff[1:])}
    for a, b in zip(known, known[1:]):
        if nxt.get(id(a)) is not b: continue
        d = (b['addr'] - a['addr']) - (b['off'] - a['off'])
        if not d: continue
        lo = key(a['name']) if not a['zero'] else None; hi = key(b['name']) if not b['zero'] else None
        if d < 0: holes.append(f"{-d} bytes FEWER in the game between {show(a['name'])} and {show(b['name'])}: in our block {show(b['name'])} is pushed back to its line (anything of 64 bytes or more, a double or an __int64 starts on a multiple of 8, an aligned type on 16); the game's block has that many bytes more than ours somewhere before it, or {show(a['name'])} is smaller there"); continue
        s = f"{d} bytes more in the game between {show(a['name'])} ({a['addr']:#x}) and {show(b['name'])} ({b['addr']:#x}): "
        if lo is None: s += 'a variable written with `= 0` between them that our source lacks'
        else:
            s += f"a variable our source lacks, with a key from {lo} to {hi if hi is not None else 1023}" + ('' if hi is not None else ', or the first of the `= 0` ones')
            c = [f"{fn + '/' if fn else ''}{n} ({key(local(fn.rstrip(' ?'), n) if fn else n)}, {z if z is not None else '?'} bytes)" for n, z, ty, fn in (pn or []) if n not in have and lo <= key(local(fn.rstrip(' ?'), n) if fn else n) <= (hi if hi is not None else 1023) and (z is None or z <= d + 12)]
            if c: s += '. Of the prototype: ' + ', '.join(c)
        holes.append(s)
    if holes:
        print('  ROOM our block lacks (a variable that is only mentioned in code that leaves nothing still gets its place; so does one of a function not written yet):')
        for h in holes: print('      ' + h)
    if print is not _print: print(f'HOLES {len(holes)}')
    if pn is None: print('  the prototype has no file of this name'); return ok
    print('  the prototype\'s variables that this file uses, as its debug data lists them: those of other files too, and not in the order declared.')
    print('  Size, `static` and @address are its program\'s; `in f` = a static inside that function, key given for block 1. For two names with the')
    print('  same key: in the three cases seen, the prototype has the one declared LATER at the LOWER address.')
    for n, z, t, fn in pn:
        fn = fn.rstrip(' ?')
        print(f"      key {key(local(fn, n) if fn else n):4}  size {z if z is not None else '?':>6}  {'ours too' if n in have else '        '}  {t} {n}" + (f'   in {fn}' if fn else ''))
    return ok

def selftest():
    import subprocess, random, os, tempfile
    W = str(R / 'toolchain/wibo/wibo'); B = R / 'toolchain/msvc7.0/Bin'; CL = str(B / next(f for f in os.listdir(B) if f.lower() == 'cl.exe'))
    random.seed(5); words = 'pos rot work flag count timer obj tex buf state id num tbl data mode old new cur max min'.split()
    names = list(dict.fromkeys('_'.join(random.sample(words, random.randint(1, 3))) for _ in range(3000))); random.shuffle(names)
    half = len(names) // 2; glob, stat = names[:half:2], names[1:half:2]; loc = names[half:half + 200]
    text = ''.join(f'static int {n};\n' for n in stat) + ''.join(f'int {n};\n' for n in glob)
    use = lambda ns: ''.join(f'{n}++;' for n in ns)
    text += 'void fn_a(int a) {' + ''.join(f'static int {n};' for n in loc[:100]) + use(loc[:100] + stat) + '{' + ''.join(f'static char {n};' for n in loc[100:150]) + use(loc[100:150]) + '}{' + ''.join(f'static short {n};' for n in loc[150:]) + use(loc[150:]) + '}}\n'
    (R / 'work/try').mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=R / 'work/try', prefix='order-selftest-') as d:
        (pathlib.Path(d) / 't.c').write_text(text)
        r = subprocess.run([W, CL, '/nologo', '/c', '/O2', '/GS', 't.c'], cwd=d, capture_output=True, text=True)
        if not (pathlib.Path(d) / 't.obj').exists(): sys.exit('the compiler gave no object:\n' + r.stdout[-800:] + r.stderr[-400:])
        sys.path.insert(0, str(R / 'tools/link')); from coff import Obj
        o = Obj(pathlib.Path(d) / 't.obj')
    sec = next(x.num for x in o.sections if x.name == '.bss')
    got = [from_object(y.name) for y in o.syms_in(sec)]
    want = order(stat + [local('fn_a', n, 1) for n in loc[:100]] + [local('fn_a', n, 2) for n in loc[100:150]] + [local('fn_a', n, 3) for n in loc[150:]])
    print(f'statics of the file and inside a function: {len(got)} names, order as told: {got == want}')
    gotc = [from_object(y.name) for y in o.symbols if y and y.cls == 2 and y.sec == 0 and y.value]
    print(f'globals without a value: {len(gotc)} names, the object lists them in the reverse of the told order (the linker turns it round): {gotc == order(glob)[::-1]}')
    return got == want and gotc == order(glob)[::-1]

if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['--selftest']: sys.exit(0 if selftest() else 1)
    if a[:1] == ['--file']:
        if len(a) < 2: sys.exit(__doc__)
        file_report(a[1], a[2:]); sys.exit(0)
    if a[:1] == ['--all']:              # every file that has such variables: one line each, or with -v the whole report of those not in order
        for un in model().order + [x for x in model().units if x.index is None]:
            if not any(p.group == '.bss' and not p.comdat for p in un.pieces) and not any(y and y.cls == 2 and y.sec == 0 and y.value for y in un.obj.symbols): continue
            L = []; ok = file_report(un.rel, print=L.append); holes = next((int(l.split()[1]) for l in L if l.startswith('HOLES ')), 0); L = [l for l in L if not l.startswith('HOLES ')]
            print(('in order   ' if ok and not holes else f'order, but {holes} missing ' if ok else 'NOT        ') + L[0])
            if (not ok or holes) and '-v' in a: print('\n'.join(L[1:]))
        sys.exit(0)
    if a[:1] == ['--fit']:
        wanted = a[1].split()
        for i, lo, ka, hi, kb, good in fit(wanted, a[2:]):
            print(f'place {i + 1}, between {lo or "the start"} (key {ka}) and {hi or "the end"} (key {kb}):' + ('' if good else ' none of them fits'))
            for k, c, note in good: print(f'    key {k:4}  {c}{note}')
        sys.exit(0)
    keys = a[:1] == ['-k']; names = a[1:] if keys else a
    if not names and not sys.stdin.isatty(): names = sys.stdin.read().split()
    if not names: sys.exit(__doc__)
    o = order(names)
    print('\n'.join(f'{key(n):4}  {n}' for n in o) if keys else ' '.join(o))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
