"""Which functions of the PC program does something lead to, and which stand in it with nothing that uses them?
Run tools/link/konami.py or tools/link/final.py first: this reads their objects (work/link). With the original libraries here (docs/libraries.md); it does not work without.

Who refers to what is taken from the links of the objects whose bytes are the program's (all of the game's code, constants and variables, and the members of Microsoft's libraries):
the compiler wrote down for each four bytes whether they are an address, and of which name. So a number that happens to look like an address is no reference, and an address
in front of, in or behind a table (`table[i - 1]`, the end of a loop) still counts for the right table, because the link names it. The bytes at each link are the program's.
Then a walk from what surely runs: the entry point, and with it the C runtime's start-up lists (.CRT), which are read from the first to the last. Instructions of a function that no
way through the function reaches (behind a jump that is always taken) do not count.
  function   one piece of code; of Microsoft's assembly files the whole section
  variable   from one name of a file's block to the next; a stage's list (objs/scene_obj_data*.c, LIST ... LIST_END) is one thing, for it is read from its start to its end though every entry has a name
Groups:  NOTHING    no reference at all
         LOOP       only functions that are not reached themselves refer to it (or the instructions behind a jump that is always taken)
         TABLE      only a table (variable) that nothing reads holds its address, or code that only such a table leads to
         POINTER    code that runs gives its address away, but to nothing: into a variable that nothing reads, into a row of a table that is never used (UNUSED_ROWS), or to a function
                    that does nothing at all
         reached
Usage: python3 -I tools/reached.py [--now] [name or address ...]
  without a name   the counts and the lists; writes work/reached.tsv (every function: address, name, file, group, calls, jumps, addresses, from where)
  with one         every reference to that function or variable
  --now            today's program with the changes made by hand after Konami (tools/hand-edits.tsv) instead of Konami's
  --never          also every instruction that no way through its function reaches
  --check          the second look, at the bytes alone: every place of the file where a function's address stands, or where a call or jump leads to one, and that is no link;
                   and every place where an address in an unread table stands"""
import sys, os, re, struct, bisect, collections, subprocess, pathlib
R = pathlib.Path(__file__).resolve().parent.parent; sys.path.insert(0, str(R / 'tools/link'))
from model import Model, T0, T1, LIBCODE0
from coff import plain, WORK
import libs as LB
NOW = '--now' in sys.argv; CHECK = '--check' in sys.argv; ASK = [a for a in sys.argv[1:] if not a.startswith('--')]
LEADS = ('call', 'jump', 'address', 'call by new code')
STORES = set('mov fst fstp fist fistp movss movsd movaps movups movlps movhps movq movd'.split())
# read from the instructions, for the walk cannot see how far a table is read: the link that fills the row: (where the instruction with the end of the loop has its number, that number, what it is)
UNUSED_ROWS = {0x5028a4: (0x5028d8, 0x10836c4, 'the fifth row of caW.CamMvFuncInfoAry: CameraAnotherSceneInit (0x5028c0) calls the SceneInitFunc of four rows only')}
u32 = lambda b, o=0: struct.unpack_from('<I', b, o)[0]

class Node:
    __slots__ = 'addr size kind name file lib out into dead'.split()          # kind 'f' function, 'v' variable; out {node: [(at, how)]}; into [(node, at, how)]
    def __repr__(s): return f'{s.name} ({s.addr:#x}{"" if s.kind == "f" else ", " + s.file})'

def nice(n):
    m = re.match(r'\?(\w+)@\?\w+\?\?(\w+)@', n)
    return f'{m[1]} of {m[2]}' if m else plain(n) if not n.startswith('?') or n.startswith('??') else n[1:].split('@@')[0].replace('@', ' of ')

def disassemble(b, exe, tables):
    """[(address, name, operands)] of the whole code; the tables of jumps [(from, to)] are blanked first, they would be read as instructions"""
    b = bytearray(b); f = WORK / 'reached.exe'; i = b.index(b'.text\0\0\0') + 16; struct.pack_into('<I', b, i, 0x1b5400)      # the last code of the changes by hand stands behind the end that the header gives
    for x, y in tables: o = exe.off(x); b[o:o + y - x] = b'\x90' * (y - x)
    f.write_bytes(b); p = subprocess.run(['/usr/bin/objdump', '-d', '--x86-asm-syntax=intel', '--no-show-raw-insn', str(f)], capture_output=True, text=True); f.unlink()
    if p.returncode: sys.exit('objdump: ' + p.stderr[:300])
    out = []
    for l in p.stdout.splitlines():
        m = re.match(r'^\s+([0-9a-f]+):\s+(.*)$', l)
        if m: t = m[2].split('\t'); out.append((int(m[1], 16), t[0].strip(), ' '.join(x.strip() for x in t[1:])))
    return out

class Program:
    def __init__(s):
        L = LB.find()
        if not L: sys.exit('the original libraries are not here (docs/libraries.md): without them it is not known what Microsoft\'s code refers to')
        M = s.M = Model(L); s.exe = M.exe; s.b = M.exe.now if NOW else M.exe.b; s.nodes = []; s.lists = {}
        s.held = sorted((p for un in M.units for p in un.pieces if p.role == 'held' and p.addr is not None), key=lambda p: (p.addr, p.size))
        for p in s.held: s.cut(p)
        for n, z in M.common.items():
            if M.ext.get(n): s.node('v', M.ext[n], z, nice(n), 'a global', None)
        s.nodes.sort(key=lambda n: n.addr); s.at = [n.addr for n in s.nodes]
        s.also(); s.code(); s.refer(); s.hand(); s.walk()

    def rd(s, a, n): o = s.exe.off(a); return s.b[o:o + n] if o is not None else b''
    def node(s, kind, a, z, name, file, lib):
        n = Node(); n.addr, n.size, n.kind, n.name, n.file, n.lib = a, z, kind, name, file, lib; n.out = collections.defaultdict(list); n.into = []; n.dead = True; s.nodes.append(n); return n
    def cut(s, p):
        """a piece as nodes: code by its functions, variables by their names"""
        un = p.unit; f = un.rel; code = p.group.startswith('.text'); one = code and not un.lib or p.comdat or not code and p.kind == '.rdata' and len(p.syms) < 2
        ys = [y for y in p.syms if not (y.name.startswith('.') and y.cls == 3)]
        if code and un.lib: ys = [y for y in ys if y.cls == 2] or ys          # a section of Microsoft's assembly files is one piece: its functions jump and run into each other without a link
        if one or code or not ys: s.node('f' if code else 'v', p.addr, p.size, nice(p.name) if p.name else nice(ys[0].name) if ys else p.nice(), f, un.lib); return
        cuts = {}
        for y in ys: cuts.setdefault(y.value, y.name)
        if min(cuts) > 0: cuts[0] = f'the start of {p.group}'
        V = sorted(cuts); run = '/scene_obj_data' in f and p.kind == '.data'; heads = {y.value for y in ys if y.cls == 2}
        for i, v in enumerate(V):
            n = s.node('f' if code else 'v', p.addr + v, (V[i + 1] if i + 1 < len(V) else p.size) - v, nice(cuts[v]), f, un.lib)
            if run and v in heads: head = n; s.lists[head] = []
            elif run and s.lists: s.lists[head].append(n)

    def also(s):
        """the other names a function goes by: identical functions the linker made one, by their // PC lines and links"""
        s.other = collections.defaultdict(dict)
        for un in s.M.units:
            for p in un.pieces:
                if p.role == 'dup' and p.addr is not None and p.kind == '.text':
                    n = s.find(p.addr)
                    if n and n.addr == p.addr: s.other[n.addr].setdefault(p.nice(), un.rel)

    def find(s, a):
        i = bisect.bisect_right(s.at, a) - 1
        if i < 0: return None
        n = s.nodes[i]
        return n if a < n.addr + max(n.size, 1) else None

    def code(s):
        """the instructions of the game's functions, and which of them no way through the function reaches"""
        s.tables = []; end = {}; door = s.door = collections.defaultdict(set)         # door: places inside a function that something else names (the blocks of __except and catch, the handlers in .text$x)
        for p in s.held:
            for off, k, t in p.relocs if p.data is not None else ():
                y = p.unit.obj.symbols[k]; q = p.unit.bysec.get(y.sec) if y.sec > 0 else None
                if q is not None and q is not p and q.kind == '.text' and q.addr is not None: door[q.addr].add(q.addr + y.value)
        for p in s.held:
            if p.unit.lib or not p.group.startswith('.text') or not p.relocs: continue
            own = {o: k for o, k, t in p.relocs if t == 6 and p.unit.obj.symbols[k].sec == p.sec.num}      # links to a place in the function itself: `jmp [eax*4 + table]`, and the table's entries
            T = [p.unit.obj.symbols[k].value + u32(p.data, o) for o, k in own.items()]
            door[p.addr] |= {p.addr + t for t in T}; T = [t for t in T if t in own]
            if T: end[p.addr] = p.addr + min(T); s.tables.append((p.addr + min(T), p.addr + p.size))
        L = disassemble(s.b, s.exe, s.tables); at = [q[0] for q in L]; s.never = []; s.ins = {}
        for n in s.nodes:
            if n.kind != 'f' or n.lib: continue
            e = end.get(n.addr, n.addr + n.size); i, j = bisect.bisect_left(at, n.addr), bisect.bisect_left(at, e); I = L[i:j]
            if not I or I[0][0] != n.addr or any(m in ('<unknown>', '') for a, m, o in I): sys.exit(f'{n} cannot be read as instructions')
            s.ins[n.addr] = I; idx = {q[0]: k for k, q in enumerate(I)}; seen = set(); todo = [0] + [idx[x] for x in door[n.addr] if x in idx]
            if e < n.addr + n.size:
                d = s.rd(e, n.addr + n.size - e)      # the table's entries (the links in it) are ways into the function
                for k in range(0, len(d) - 3, 4):
                    if u32(d, k) in idx: todo.append(idx[u32(d, k)])
            while todo:
                k = todo.pop()
                while k < len(I) and k not in seen:
                    seen.add(k); a, m, o = I[k]; t = re.match(r'(0x[0-9a-f]+)', o) if m[0] == 'j' or m.startswith('loop') else None
                    if t and int(t[1], 16) in idx: todo.append(idx[int(t[1], 16)])
                    w = s.away(n, a, m, o); todo += [idx[to] for at_, to in s.newcode(w) if to in idx] if w else []
                    if m in ('jmp', 'ret', 'retf', 'int3', 'ud2'): break
                    k += 1
            for k, (a, m, o) in enumerate(I):
                if k not in seen and m not in ('nop', 'int3') and not (m in ('mov', 'lea') and re.match(r'(\w+), \[?\1( \+ (0x0|0|eiz))*\]?$', o)): s.never.append((n, a, m, o))
        s.dead_at = {a for n, a, m, o in s.never}; s.start = {a for I in s.ins.values() for a, m, o in I}

    def refer(s):
        """every link of every piece of the program, as references between nodes"""
        s.idle = {a for a, I in s.ins.items() if [m for _, m, o in I if m not in ('nop', 'int3')] == ['ret'] or [(m, o) for _, m, o in I if m != 'nop'][:-1] == [('xor', 'eax, eax')]}      # ret; or `return 0`
        for a, v, what in UNUSED_ROWS.values():
            if u32(s.rd(a, 4)) != v: sys.exit(f'UNUSED_ROWS: {a:#x} does not hold {v:#x} ({what})')
        s.odd = []; s.linkat = {}; ins = sorted((a, m, o) for I in s.ins.values() for a, m, o in I); at_ = [q[0] for q in ins]; s.stored = []
        for p in s.held:
            if p.data is None: continue
            for off, k, t in p.relocs:
                y = p.unit.obj.symbols[k]; at = p.addr + off; add = struct.unpack_from('<i', p.data, off)[0]; v = u32(s.rd(at, 4)); full = (at + 4 + v if t == 0x14 else v) & 0xffffffff; to = full - add & 0xffffffff
                if NOW and s.changed(at): continue
                s.linkat[at] = full
                if y.name.startswith('.') and y.cls == 3: to = full
                src = s.find(at); dst = s.find(to); how = 'address'; never = False
                if t == 0x14: how = 'call' if s.rd(at - 1, 1) == b'\xe8' else 'jump'
                if dst is None or dst.kind == 'f' and to != dst.addr and dst is not src:
                    if not src.lib and not (dst and dst.lib) and not y.name.startswith(('__imp_', '$', '__except_list')): s.odd.append((src, at, to, y.name))      # not: an import, a block of __except or catch, the chain of handlers at 0
                    if dst is None: continue
                if src.kind == 'f' and not src.lib:
                    a, m, o = ins[bisect.bisect_right(at_, at) - 1]; never = a in s.dead_at; into = o.split(', ')[0]
                    if t == 6 and m in STORES and '[' in into and f'{v:#x}' in into and not (dst.kind == 'f' and not into.startswith('dword ptr [0x')): how = 'written'          # the instruction only writes there
                    elif at in UNUSED_ROWS: how = 'put into a row that is never used'
                    elif t == 6 and m == 'mov' and dst.kind == 'f' and re.match(r'dword ptr \[0x[0-9a-f]+\]$', into):       # `pointer = function`: the variable has it from now on, whoever reads that
                        g = s.find(int(into[11:-1], 16))
                        if g is not None: s.stored.append((src, g, dst, at, never)); continue
                    if dst.kind == 'f' and m == 'push' and t == 6:       # handed to a function: to one that does nothing?
                        i = bisect.bisect_right(at_, at)
                        while ins[i][1] not in ('call', 'ret', 'jmp') and ins[i][1][0] != 'j': i += 1
                        if ins[i][1] == 'call' and ins[i][2][:2] == '0x' and int(ins[i][2].split()[0], 16) in s.idle: how = 'handed to a function that does nothing'
                if dst is src: continue
                s.edge(src, dst, at, how, never)
        for src, g, dst, at, never in s.stored:
            if s.read(g): s.edge(src, dst, at, 'address', never)
            else: s.edge(src, dst, at, f'put into {g.name}, which nothing reads')
    def read(s, g): return any(how == 'address' for q, at, how in g.into)
    def changed(s, at): return any(a < at + 4 and at < a + len(k) for a, k, w, sure, what in s.exe.edits)      # the link itself was written over
    def edge(s, src, dst, at, how, never=False):
        dst.into.append((src, at, how + (', never run' if never else '')))
        if not never and how in LEADS: src.out[dst].append((at, how))

    def newcode(s, t):
        """today's program: a piece of the new code of the changes by hand at t (to its ret or last jump) -> [(at, address it calls or jumps to)]"""
        nm, va, rs, ro, fl, vs = s.exe.sec[0]; d = s.b[ro + t - va:ro + t - va + 48]; i = 0; out = []      # not by rd: the last one stands behind the end that the header gives
        while i < len(d) - 5 and d[i] != 0xc3:
            if d[i] in (0xe8, 0xe9): out.append((t + i + 1, t + i + 5 + struct.unpack_from('<i', d, i + 1)[0] & 0xffffffff))
            if d[i] == 0xe9: break
            i += 5 if d[i] in (0xe8, 0xb8) else 1
        return out
    def away(s, n, x, m, o):
        """an instruction that goes to new code: its address there, else None"""
        t = re.match(r'0x[0-9a-f]+', o) if NOW and m in ('jmp', 'call') else None; t = int(t[0], 16) if t else 0
        return t if t and not n.addr <= t < n.addr + n.size and s.gap(t) else None
    def gap(s, t): f = s.find(t); return T0 <= t < T1 + 4 and (f is None or f.kind != 'f' or f.addr != t and f.lib is not None)
    def hand(s):
        """today's program: what the functions reach through the new code"""
        for a, I in s.ins.items():
            n = s.find(a)
            for x, m, o in I:
                t = s.away(n, x, m, o)
                for at, to in s.newcode(t) if t else ():
                    f = s.find(to)
                    if f is not n: s.edge(n, f, at, 'call by new code')

    def walk(s):
        first = s.find(s.M.entry); todo = [first]; first.dead = False; s.roots = [first]
        crt = [(p.group[:7], n) for p in s.held if p.group.startswith(('.CRT', '.rtc')) for n in s.nodes[bisect.bisect_left(s.at, p.addr):bisect.bisect_left(s.at, p.addr + p.size)]]
        for a, L in s.lists.items():
            for b in L: a.out[b].append((a.addr, 'one list'))
        while todo:
            n = todo.pop(); more = list(n.out)
            for g, c in crt:
                if c is n: more += [d for h, d in crt if h == g]           # the runtime reads each list (.CRT$XC, $XI, $XP, $XT) from its A to its Z
            for d in more:
                if d.dead: d.dead = False; todo.append(d)
        s.F = [n for n in s.nodes if n.kind == 'f']
    def table(s, n): return any(d.kind == 'f' for d in n.out)
    def group(s, n):
        if not n.dead: return 'reached'
        if not n.into: return 'NOTHING'
        seen = {n}; todo = [n]                    # who is at the bottom: a table nobody reads, or only functions?
        while todo:
            for q, at, how in todo.pop().into:
                if how not in LEADS and how != 'written' and 'never run' not in how: return 'POINTER'
                if q.kind == 'v' and 'never run' not in how: return 'TABLE'
                if q not in seen and q.dead: seen.add(q); todo.append(q)
        return 'LOOP'

def check(P):
    """the second look, at the bytes alone"""
    F = {n.addr: n for n in P.F}; D = {}; dead = [n for n in P.nodes if n.kind == 'v' and n.dead and P.table(n)]
    for n in dead:
        for a in range(n.addr, n.addr + n.size + 1): D.setdefault(a, n)          # its end too: a loop that runs up to it
    inside = lambda at: f'inside {P.find(at)}' if P.find(at) else 'between the pieces'
    k = collections.Counter(); T = []; show = []
    for nm, va, rs, ro, fl, vs in P.exe.sec:
        b = P.b[ro:ro + rs]
        for i in range(len(b) - 3):
            v = u32(b, i); at = va + i
            if P.linkat.get(at) == v: continue
            for kind, to in (('number', v), ('jump', at + 4 + v & 0xffffffff if nm == '.text' and (b[i - 1] in (0xe8, 0xe9) or i > 1 and b[i - 2] == 0x0f and b[i - 1] & 0xf0 == 0x80) else 0)):
                if to not in F or P.linkat.get(at) == to or P.find(at) is F[to]: continue
                k[f'{kind} in {nm}' + (', on a line of 4' if at % 4 == 0 and nm != '.text' else '')] += 1
                if F[to].dead or kind == 'jump' or at % 4 == 0 and nm in ('.rdata', '.data'): show.append(f'    {kind} {nm} {at:#x} -> {F[to]!r}, {P.group(F[to])}; {inside(at)}')
            if v in D: T.append(f'    {nm} {at:#x} = {v:#x}, in {D[v]!r}; {inside(at)}')
    print('Places where the four bytes are a function\'s first address, or an E8, E9 or 0F 8x in front of them leads there, and that are no link of an object:'); print('    ' + ', '.join(f'{v} {q}' for q, v in k.most_common()))
    print(f'Of these: jumps, and what leads to a function that is not reached, and what stands on a line of 4 in the constants or variables: {len(show)}'); print('\n'.join(show))
    print(f'Tables with functions in them that nothing reads: {len(dead)}. Places of the file that hold an address in one of them (from its first byte to its end) and are no link: {len(T)}'); print('\n'.join(T))
    print('Links to them:')
    for n in dead: print(f'    {n!r}, {n.size} bytes, {len({d for d in n.out if d.kind == "f"})} functions: ' + ('; '.join(f'{how} at {at:#x} in {q!r}' for q, at, how in n.into) or 'none'))

if __name__ == '__main__':
    P = Program()
    if CHECK: check(P); sys.exit()
    h = lambda n: f'{n.name} of {n.file} ({n.addr:#x})'
    if ASK:
        for w in ASK:
            L = [n for n in P.nodes if (n.addr == int(w, 16) if re.fullmatch(r'0x[0-9a-fA-F]+', w) else n.name == w or w in P.other.get(n.addr, {}))]
            if not L: print(f'{w}: nothing in the program has this name or address')
            for n in L:
                print(f'{h(n)}: {P.group(n)}, {len(n.into)} references' + (f'; also {", ".join(P.other[n.addr])}' if n.addr in P.other else ''))
                for q, at, how in n.into: print(f'    {how:8} at {at:#x} in {h(q)}' + ('  (not reached itself)' if q.dead else ''))
        sys.exit()
    ours = [n for n in P.F if not n.lib]; theirs = [n for n in P.F if n.lib]
    G = {n: P.group(n) for n in P.F}; out = []
    for n in P.F:
        c = collections.Counter(how for q, at, how in n.into)
        out.append('\t'.join([f'{n.addr:#010x}', n.name, n.file, G[n], str(sum(v for k, v in c.items() if k.startswith('call'))), str(c['jump']), str(c['address']), str(sum(v for k, v in c.items() if 'never' in k)), '; '.join(dict.fromkeys(repr(q) for q, _, _ in n.into[:6])), ', '.join(P.other.get(n.addr, {}))]) + '\n')
    (R / ('work/reached-now.tsv' if NOW else 'work/reached.tsv')).write_text('address\tname\tfile\tgroup\tcalls\tjumps\taddresses\tnever_run\tfrom\talso\n' + ''.join(out))
    print(('Today\'s program, with the changes by hand' if NOW else 'The program as Konami built it') + f': {len(ours)} functions of the game, {len(theirs)} of Microsoft\'s')
    for nm, L in (('game', ours), ('Microsoft', theirs)): print(f'  {nm}: ' + ', '.join(f'{v} {k}' for k, v in collections.Counter(G[n] for n in L).most_common()))
    print(f'  reached only by an address (from a table, or handed on), never by a call or jump: {sum(1 for n in ours if G[n] == "reached" and all(how == "address" for _, _, how in n.into))}')
    print(f'links: {len(P.linkat)}; of the game\'s, those that lead into the middle of a function or to nothing known: {len(P.odd)}')
    for q, at, to, y in P.odd[:40]: print(f'    at {at:#x} in {h(q)} -> {to:#x} ({y})')
    print(f'instructions that no way through their function reaches: {len(P.never)} in {len({n for n, _, _, _ in P.never})} functions')
    for g in ('NOTHING', 'LOOP', 'TABLE', 'POINTER'):
        for n in ours:
            if G[n] == g: print(f'{g:8} {n.addr:#x} {n.name} {n.file}: from ' + '; '.join(dict.fromkeys(repr(q) for q, _, _ in n.into[:4])))
    if '--never' in sys.argv:
        for n, a, m, o in P.never: print(f'NEVER RUN {a:#x} {m} {o}  in {h(n)}')
    dv = [n for n in P.nodes if n.kind == 'v' and n.dead and not n.lib and n.file != 'a global']
    print(f'{len(dv)} variables or constants of the game are not reached either')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
