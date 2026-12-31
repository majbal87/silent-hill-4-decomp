"""The rooms (docs/final-link.md, "The rooms"): can anything in the game reach one of the 53 places of its memory that no code names?
  SH4_LINK=<you> python3 -I tools/link/room_reach.py              one line for each room, and what stays open (run tools/link/ready.py first)
  SH4_LINK=<you> python3 -I tools/link/room_reach.py 0x107c138    everything known about the room there: each access of its neighbours
  SH4_LINK=<you> python3 -I tools/link/room_reach.py --all        the whole program: every access with an address the code makes, from anywhere
  SH4_LINK=<you> python3 -I tools/link/room_reach.py --test       planted mistakes; each must be reported
  SH4_LINK=<you> python3 -I tools/link/room_reach.py --read "<variable>" <from> <to> "<why>"      after reading: writes the line of room_reach.tsv
                                                                  for this variable (its name or address; from, to: bytes from its start; to may be
                                                                  `end`, or `up`: how far up is not said, it is only never below `from`)
The first run reads every function (about eight minutes of computing, two at a time) and keeps the result in work/link-<you>/reach.pkl; later runs read only what changed.

How: ranges.py follows the numbers through the machine code of each function, so for every access to memory, every "rep stos/movs", every memset
and every address handed to a function it gives the lowest and the highest place that can be reached. A function that gets an address is asked
what it does with it (its own calls included), with the other arguments of this very call. Numbers that all callers give, and numbers in memory
whose every value stands in the code, are used as limits. What has no limit in the code (it comes from a file, or from a pointer in memory) needs
a line in room_reach.tsv: variable, how far it is really reached and why, read in the source and in the game's data. Such a line
holds only as long as the bytes of all functions with such an access to it are the same; after a change it is void and the room is open again.

  direct     values in the program that are an address in the room, by what they are: "loop end" (only compared with), "instruction" (used: the
             room is used), "table" (at a line of 4 bytes in the constants or data: looks like a pointer), "chance" (across two numbers)
  before     the nearest variable in front; how many bytes before the room the highest access to any neighbour in front ends
  behind     the nearest variable behind; how many bytes behind the room the lowest access to any neighbour behind begins
             (neighbours: the three nearest variables on each side and all within 256 bytes)
  how        code: from the machine code alone; read: for one of the neighbours a line of room_reach.tsv was needed
  verdict    not reached | REACHED (by what) | OPEN (by what: an access without a limit that nobody has read yet)
Not seen: writes through pointers that stand in memory (only that such a pointer was made), code outside the program (Windows, the DLLs), and a
mistake of the game with an index from far away; --all says how many such places there are. Exit status 0: every room not reached; 1: not; 2: no result."""
import sys, os, re, struct, subprocess, pathlib, collections, bisect, pickle, hashlib, multiprocessing
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import ranges
from ranges import INF
from coff import R as ROOT, WORK, Exe
FACTS = pathlib.Path(__file__).resolve().parent / 'room_reach.tsv'
# address and the most bytes it can have (docs/final-link.md); tools/run-test/rooms_watch.c has the same table
ROOMS = [(0x6a7d80, 8), (0x6e8dbc, 8), (0x6e8dcc, 4), (0x6e8dd4, 12), (0x6e8dec, 4), (0x6e8e58, 28), (0x6e8e78, 16), (0x6e8e8c, 12), (0xecb19c, 4), (0xecb1b8, 24),
    (0xecb1d8, 8), (0xecb1e8, 24), (0xecb214, 4), (0xed7508, 16), (0xf28f50, 32), (0xfce6a4, 4), (0xfce6ac, 4), (0xfce6b8, 8), (0xfd1980, 4), (0xfd1988, 4),
    (0xfd5c80, 3600), (0xfd6b28, 88), (0x1076c90, 12), (0x1076cd0, 16), (0x107a090, 264), (0x107be44, 4), (0x107c078, 4), (0x107c138, 24), (0x1084a50, 20),
    (0x1084a80, 120), (0x1084b78, 4), (0x108d010, 1720), (0x108eb50, 8), (0x108f974, 12), (0x1090bdc, 4), (0x1092250, 16), (0x1092318, 120), (0x1092398, 120),
    (0x10a18f0, 16), (0x10a3340, 16), (0x1236d88, 120), (0x137fa28, 8), (0x13cce20, 16), (0x13cd668, 100), (0x13cdc2c, 20), (0x13cdd40, 4), (0x13d1a1c, 4),
    (0x13d1a58, 4), (0x13d1a70, 4), (0x13d1aa8, 4), (0x13d1ae8, 8), (0x13d29f8, 8476), (0x13d4b38, 1520)]
LO, HI = 0x5d5000, 0x13de000              # the program's variables, with a value and without
LIB0, LIB1 = 0x575de0, 0x5b6294           # library code: its functions are not ours; LIBS says what those do that the game hands an address to
NEAR, NEAR_BYTES = 3, 256                 # a room's neighbours: so many variables on each side, and all that are so near
FAR = 1 << 31
WIDE = 0x1f000                            # limits wider than this (and than the variable) are none: they only say "a 16-bit number"
NOT_ADDRESSES = {0xffffff: 'a colour, or the largest depth', 0x1000101: 'a word for the PS2\'s vector unit'}      # numbers that happen to lie among the variables
# code written by hand into spare places after Konami (docs/hand-edits.md): from, to
NEWCODE = [(0x5816e1, 0x5816f0, 'new code: d3dReset'), (0x581f31, 0x581f40, 'new code: OptBrightnessHandle'), (0x5a9350, 0x5a9360, 'new code: sgScreenWindowAspect'),
           (0x5a9360, 0x5a9379, 'new code: sfCameraInit'), (0x5b6290, 0x5b62b2, 'new code: Player3ldkGetUIWork')]
# what functions of the libraries and of Windows read or write at an address they get: argument (from 0): bytes, or ('arg', n): as many as argument n says.
# An argument that is not named is a number, or is only read up to a zero byte (names of files, texts).
LIBS = {'_memset': {0: ('arg', 2)}, '_memcpy': {0: ('arg', 2), 1: ('arg', 2)}, '_memmove': {0: ('arg', 2), 1: ('arg', 2)}, '__ftol2': {}, '_rand': {}, '__CIpow': {}, '__CIacos': {},
    '_printf': {}, '@__security_check_cookie@4': {}, '??2@YAPAXI@Z': {}, '??3@YAXPAX@Z': {}, '__alldiv': {}, '__allshl': {}, '__aullshr': {}, '_malloc': {}, '_free': {},
    '__CxxThrowException@8': {}, '_D3DXMatrixTranspose@8': {0: 64, 1: 64}, '_D3DXMatrixMultiply@12': {0: 64, 1: 64, 2: 64}, '_DirectSoundCreate8@12': {1: 4}, '_DirectInput8Create@20': {3: 4},
    '__imp__ReadFile@20': {1: ('arg', 2), 3: 4, 4: 20}, '__imp__WriteFile@20': {1: ('arg', 2), 3: 4}, '__imp__QueryPerformanceCounter@4': {0: 8}, '__imp__QueryPerformanceFrequency@4': {0: 8},
    '__imp__GetClientRect@8': {1: 16}, '__imp__ClientToScreen@8': {1: 8}, '__imp__GetCursorPos@4': {0: 8}, '__imp__GetWindowPlacement@8': {1: 44}, '__imp__PeekMessageA@20': {0: 28},
    '__imp__TranslateMessage@4': {0: 28}, '__imp__DispatchMessageA@4': {0: 28}, '__imp__RegisterClassExA@4': {0: 48}, '__imp__CreateThread@24': {5: 4}, '__imp__GetOverlappedResult@16': {1: 20, 2: 4},
    '__imp__RegOpenKeyA@12': {2: 4}, '__imp__CoCreateInstance@20': {0: 16, 3: 16, 4: 4}, '__imp__GetModuleFileNameA@12': {1: ('arg', 2)}, '__imp__CloseHandle@4': {}, '__imp__GetLastError@0': {},
    '__imp__CreateFileA@28': {}, '__imp__VirtualFree@12': {}, '__imp__VirtualAlloc@16': {}, '__imp__SetCursorPos@8': {}, '__imp__MessageBoxA@16': {}, '__imp__SetFilePointer@16': {},
    '__imp__GetFileSize@8': {1: 4}, '__imp__Sleep@4': {}, '__imp__timeGetTime@0': {}}
VU = {'CopyVector': 16, 'AddVector': 16, 'SubVector': 16, 'MulVector': 16, 'InnerProduct': 16, 'ScaleVector': 16, 'ScaleVectorXYZ': 16, 'DivVector': 16, 'DivVectorXYZ': 16, 'InterVector': 16,
      'InterVectorXYZ': 16, 'OuterProduct': 16, 'Normalize': 16, 'CopyMatrix': 64, 'MulMatrix': 64, 'TransposeMatrix': 64, 'TransMatrix': 64, 'UnitMatrix': 64, 'ApplyMatrix': 64}      # libvu0's functions, called through pointers (pfn_sceVu0...)

# Direct3D's device is called through its table of functions: place in the table (d3d8.h): (number of arguments, {argument: bytes}); argument 0 is the device itself
DEVICE = {0x50: (8, {7: 4}), 0x5c: (6, {5: 4}), 0x60: (6, {5: 4}), 0x7c: (3, {}), 0x80: (2, {1: 4}), 0x84: (2, {1: 4}), 0x90: (7, {}), 0x94: (3, {2: 64}), 0x98: (3, {2: 64}), 0xa0: (2, {1: 24}), 0xc8: (3, {}),
    0xcc: (3, {2: 4}), 0xf0: (3, {2: 4}), 0xf4: (3, {}), 0xf8: (4, {3: 4}), 0xfc: (4, {}), 0x12c: (5, {3: 4}), 0x130: (2, {}), 0x13c: (4, {2: ('vectors', 3)}), 0x14c: (4, {}), 0x154: (3, {}), 0x15c: (3, {2: 4}),
    0x160: (2, {}), 0x16c: (4, {2: ('vectors', 3)})}

def stop(msg): print('NO RESULT:', msg); sys.exit(2)
h_ = lambda v: ('-' if v < 0 else '') + ('no limit' if abs(v) >= FAR else f'{abs(v):#x}')

def slim(ev):
    """what is needed later: nothing about the stack, nothing about numbers of which nothing is known"""
    out = []; tell = lambda v, i: v[0] is None or v[0][0] in ('arg', 'in', 'call') or i[0] > -FAR and i[1] < FAR or LO <= v[2] < HI
    for q in ev:
        if q[1] == 'call':
            args = [v if v and tell(*v) else None for v in q[3]]
            while args and args[-1] is None: args.pop()
            out.append((q[0], 'call', q[2], args, {r: v for r, v in q[4].items() if tell(*v)}))
        elif q[1] == 'returned' or q[2][0] != ('esp0',) and tell(q[2], q[3]) and not (q[1] == 'stored' and q[4][0] == ('esp0',)): out.append(q)
    return out

class World:
    """the program: its functions, the variables, what is known of the numbers. patch: [(address, old bytes, new bytes)], planted mistakes"""
    def __init__(s, patch=()):
        s.game = Exe(); b = bytearray(s.game.now)            # today's program: with the changes by hand
        for a, old, new in patch:
            o = s.game.off(a)
            if bytes(b[o:o + len(old)]) != old or len(old) != len(new): stop(f'the planted mistake at {a:#x} does not fit the program')
            b[o:o + len(new)] = new
        s.b = bytes(b); s.game.b = s.b; s.patch = patch
        s.names(); s.code()

    def u32(s, a):
        d = s.game.rd(a, 4); return struct.unpack('<I', d)[0] if len(d) == 4 else None

    def names(s):
        f = WORK / 'reach-names.pkl'; src = WORK / 'objs.tsv'
        if not src.exists(): stop(f'{src.relative_to(ROOT)} is not there: run tools/link/ready.py with the same SH4_LINK first')
        if not f.exists() or f.stat().st_mtime < src.stat().st_mtime:
            from model import Model
            M = Model(); V = {}; C = {}
            for un in M.units:
                if un.lib: continue
                for p in un.pieces:
                    if p.addr is None: continue
                    if p.kind == '.text': C.setdefault(p.addr, (p.size, p.nice(), un.rel[4:]))
                    elif p.kind in ('.data', '.bss'):
                        ys = sorted((y for y in p.syms if y.name != p.sec.name), key=lambda y: y.value)
                        for i, y in enumerate(ys):
                            e = ys[i + 1].value if i + 1 < len(ys) else p.size
                            if e > y.value: V[p.addr + y.value] = (e - y.value, y.name, un.rel[4:])
            for n, z in M.common.items():
                if M.ext.get(n): V[M.ext[n]] = (z, n, 'a global')
            pickle.dump((V, C, {n: a for n, a in M.ext.items() if a}), open(f, 'wb'))
        V, s.C, s.X = pickle.load(open(f, 'rb')); s.size = dict(ROOMS)
        V = {a: v for a, v in V.items() if a not in s.size and a >= LO}
        for a, (z, n, w) in list(V.items()):                     # a room that our source has no name for lies inside a neighbour: cut it out
            for r, rz in ROOMS:
                if a < r < a + z: V[a] = (r - a, n, w); z = r - a
        s.V = sorted((a, *v) for a, v in V.items()); s.st = [v[0] for v in s.V]; s.byaddr = {a: n for n, a in s.X.items()}
        s.pfn = {a: n[len('_pfn_sceVu0'):] for n, a in s.X.items() if n.startswith('_pfn_sceVu0')}

    def var(s, a):
        i = bisect.bisect_right(s.st, a) - 1; return s.V[i] if i >= 0 else None
    def nice(s, v):
        n = v[2]; m = re.match(r'\?(\w+)@\?1\?\?(\w+)@', n); return f'{m[1]} of {m[2]}' if m else n.split('@')[0].lstrip('?') if n[0] == '?' else n[1:] if n[0] == '_' else n

    # ---- the instructions
    def listing(s, a0=None, a1=None):
        exe = WORK / 'reach.exe'
        b = bytearray(s.b); i = b.index(b'.text\0\0\0') + 16; struct.pack_into('<I', b, i, 0x1b5400)      # the last new code stands behind the end that the header gives
        if not exe.exists() or exe.read_bytes() != b: exe.write_bytes(b)
        cmd = ['/usr/bin/objdump', '-d', '--x86-asm-syntax=intel', '--no-show-raw-insn'] + ([f'--start-address={a0:#x}', f'--stop-address={a1:#x}'] if a0 else []) + [str(exe)]
        p = subprocess.run(cmd, capture_output=True, text=True)
        if p.returncode: stop('objdump: ' + p.stderr[:200])
        rx = re.compile(r'^\s+([0-9a-f]+):\s+(.*)$'); out = []
        for l in p.stdout.splitlines():
            m = rx.match(l)
            if m: t = m[2].split('\t'); out.append((int(m[1], 16), t[0].strip(), ' '.join(x.strip() for x in t[1:])))
        return out

    def code(s):
        """the instructions of each function, its tables of jumps cut off. Kept by the function's bytes"""
        F = dict(s.C); F.update({a: (b - a, n, 'tools/hand-edits.tsv') for a, b, n in NEWCODE}); f = WORK / 'reach-code.pkl'; old = pickle.load(open(f, 'rb')) if f.exists() else {}
        s.F = {}; s.sum = {}; need = []
        for a, (z, n, w) in F.items():
            o = s.game.off(a); k = (a, hashlib.sha1(s.b[o:o + z]).hexdigest()); s.sum[a] = k[1]
            if k in old: s.F[a] = (z, n, w, old[k])
            else: need.append((a, z, n, w, k))
        if need:
            L = s.listing() if len(need) > 40 else []; at = {q[0]: i for i, q in enumerate(L)}
            for a, z, n, w, k in need:
                if a in at:
                    i = j = at[a]
                    while j < len(L) and L[j][0] < a + z: j += 1
                    ins = L[i:j]
                else: ins = s.listing(a, a + z)
                end = a + z
                for x, m, o in ins:
                    if x >= end: break
                    if '*' in o and m in ('jmp', 'movzx', 'mov'):
                        for q in re.findall(r'0x[0-9a-f]{6,7}\b', re.sub(r'<.*?>', '', o)):
                            if x < int(q, 16) < end: end = int(q, 16)
                ins = [q for q in ins if q[0] < end]
                if any(m in ('<unknown>', '') for x, m, o in ins): stop(f'{n} at {a:#x} cannot be read as instructions')
                old[k] = ins; s.F[a] = (z, n, w, ins)
            if not s.patch: pickle.dump(old, open(f, 'wb'), -1)
        (WORK / 'reach.exe').unlink(missing_ok=True)
        s.ret = {}
        for a, f in s.F.items():
            for x, m, o in reversed(f[3]):
                if m == 'ret': s.ret[a] = int(o, 0) if o.strip() else 0; break
        s.calls = {a: sorted({int(o.split()[0], 16) for x, m, o in f[3] if m == 'call' and o[:2] == '0x'}) for a, f in s.F.items()}
        s.reads = {a: sorted({int(q, 16) for x, m, o in f[3] for q in re.findall(r'dword ptr \[(0x[0-9a-f]+)\]', o)}) for a, f in s.F.items()}

    def pops(s, t, a):
        if isinstance(t, tuple):
            if not 0x5b7000 <= t[1] < 0x5b7280: return 0                      # a pointer to a function of the game: the caller cleans up
            m = re.search(r'@(\d+)$', s.byaddr.get(t[1], '')); return int(m[1]) if m else None
        if t is None: return None
        if t in s.ret: return s.ret[t]
        n = s.byaddr.get(t, '')
        if n in ('__chkstk', '__alloca_probe') or t == 0x575ef0: return 'chkstk'
        m = re.search(r'@(\d+)$', n); return int(m[1]) if m and n[0] in '_@' else 0

    # ---- what each function does
    def key(s, a, known): return (a, s.sum[a], tuple(sorted(known.items(), key=str)), tuple((g, s.G[g]) for g in s.reads[a] if g in s.G), tuple((c, s.A[c]) for c in s.calls[a] if c in s.A))
    def events(s, a, known=None):
        k = s.key(a, s.P.get(a, {}) if known is None else known); q = s.kept.get(k)
        if q is None:
            z, n, w, ins = s.F[a]; f = ranges.Fn(a, a + z, ins, s.u32, s.pops, s.G, s.A); q = s.kept[k] = (slim(f.go(dict(k[2]))), f.balance); s.fresh += 1
        return q[0]

    def study(s):
        """every function, three times: with nothing known; then with the numbers all callers give (P), the numbers in memory (G) and what the functions give back (A)"""
        f = WORK / 'reach.pkl'; s.kept = pickle.load(open(f, 'rb')) if f.exists() else {}; s.fresh = 0; s.P = {}; s.G = {}; s.A = {}; used = set()
        words = collections.Counter()
        for nm, va, rs, ro, fl, vs in s.game.sec[:3]:
            d = s.game.rd(va, rs)
            for i in range(4): words.update(v for (v,) in struct.iter_unpack('<I', d[i:i + (len(d) - i) // 4 * 4]) if 0x401000 <= v < 0x5b7000)
        s.taken = {a for a in s.F if a in words}                     # its address stands somewhere: it can be called from anywhere
        only = collections.defaultdict(set)                          # how each address of a variable is named
        for a, fn in s.F.items():
            for x, m, o in fn[3]:
                o = re.sub(r'<[^>]*>', '', o)
                for br, q in re.findall(r'(\[)?[^\[\],]*?\b(0x[0-9a-f]{6,7})\b(?=[^,]*(?:,|$))', o):
                    v = int(q, 16)
                    if LO <= v < HI: only[v].add('plain' if f'dword ptr [{q}]' in o and m[0] != 'f' and m[:2] != 'cv' else 'other')
        s.plain = {v for v, k in only.items() if k == {'plain'} and all(only.get(v + d, set()) == set() for d in (-3, -2, -1, 1, 2, 3))}
        for turn in range(3):
            todo = [a for a in s.F if s.key(a, s.P.get(a, {})) not in s.kept]
            if len(todo) > 300:
                with multiprocessing.get_context('fork').Pool(2) as pool:
                    for k, q in pool.imap_unordered(s.one, todo, chunksize=40): s.kept[k] = q; s.fresh += 1
                if not s.patch: pickle.dump(s.kept, open(f, 'wb'), -1)
            for a in s.F: s.events(a); used.add(s.key(a, s.P.get(a, {})))
            if turn < 2: s.P, s.G, s.A = s.learn()
        s.used = used

    def one(s, a):
        k = s.key(a, s.P.get(a, {})); z, n, w, ins = s.F[a]; f = ranges.Fn(a, a + z, ins, s.u32, s.pops, s.G, s.A); return k, (slim(f.go(dict(k[2]))), f.balance)

    def keep(s):
        if s.patch or not s.fresh: return
        pickle.dump({k: q for k, q in s.kept.items() if k in s.used or k in s.asked}, open(WORK / 'reach.pkl', 'wb'), -1)

    def learn(s):
        P = {}; G = {}; bad = set(); wants = {}
        for a in s.F:
            wants[a] = {q[2][0][1] for q in s.events(a) if q[1] != 'call' and q[2][0] and q[2][0][0] in ('arg', 'in')}
            for q in s.events(a):
                if q[1] == 'call':
                    for r, v in q[4].items():
                        if v[0][0] and v[0][0][0] == 'in': wants[a].add(v[0][0][1])
                    for v in q[3]:
                        if v and v[0][0] and v[0][0][0] in ('arg', 'in'): wants[a].add(v[0][0][1])
        writes = collections.defaultdict(list); wide = []
        for a in s.F:
            for q in s.events(a):
                if q[1] == 'call':
                    t = s.target(q[2])
                    if t in s.F and t not in s.taken:
                        for k in wants[t]:
                            v = q[4].get(k) if isinstance(k, str) else q[3][k - 1] if k <= len(q[3]) else None
                            v = v[1] if v else (-INF, INF); o = P.setdefault(t, {}).get(k); P[t][k] = v if o is None else (min(o[0], v[0]), max(o[1], v[1]))
                elif q[1] == 'stored' and q[4][0] is None and q[4][2] == q[4][3] and q[4][2] in s.plain: writes[q[4][2]].append(q[3])
                elif q[1] == 'write' and not (q[2][0] is None and q[2][2] == q[2][3] and q[4] == 4) and -FAR < q[3][0] and q[3][1] < FAR: wide.append((q[3][0], q[3][1] + q[4]))
        wide.sort()
        for g in s.plain:
            L = writes.get(g, []); d = s.game.rd(g, 4); L = L + [(ranges.signed(struct.unpack('<I', d)[0]),) * 2 if len(d) == 4 else (0, 0)]
            if any(q[0] <= -FAR or q[1] >= FAR for q in L): continue
            p = [q for q in L if LO <= q[0] < HI]
            if p:                                                       # a pointer: 0 is "none" and is not followed
                if len({q for q in p}) == 1 and p[0][0] == p[0][1] and all(q == (0, 0) or q in p for q in L): G[g] = p[0]
                continue
            G[g] = (min(q[0] for q in L), max(q[1] for q in L))
        for x, y in wide:                                               # written as part of something larger: not known
            for g in [g for g in G if x - 4 < g < y] if y - x < 1 << 20 else []: del G[g]
        for t in list(P):
            P[t] = {k: v for k, v in P[t].items() if -0x400000 < v[0] and v[1] < 0x400000}
            if not P[t]: del P[t]
        A = {}
        for a in s.F:
            L = [q[3] for q in s.events(a) if q[1] == 'returned']; p = {q for q in L if LO <= q[0] < HI}
            if not L or any(q[0] <= -FAR or q[1] >= FAR for q in L) or p and (len(p) > 1 or any(q[0] != q[1] for q in p) or any(q not in p and q != (0, 0) for q in L)): continue
            A[a] = next(iter(p)) if p else (min(q[0] for q in L), max(q[1] for q in L))
        return P, G, A

    # ---- addresses that are handed on
    def target(s, t): return t
    def libname(s, t):
        a = t[1] if isinstance(t, tuple) else t; return s.byaddr.get(a, '') if a else ''
    def lib(s, t, k, args, x=0):
        """what a function that is not ours, called at x, does with argument k: (lowest, highest, notes)"""
        if t is None:
            m = re.match(r'dword ptr \[e\w\w \+ (0x[0-9a-f]+)\]', s.text(x)); m = DEVICE.get(int(m[1], 16)) if m else None
            if m and len(args) == m[0]:
                q = m[1].get(k, 0)
                if isinstance(q, int): return 0, q, frozenset()
                c = args[q[1]]
                if c and 0 <= c[1][0] and c[1][1] < 256: return 0, 16 * c[1][1], frozenset()
        if isinstance(t, tuple) and t[1] in s.pfn:
            z = VU.get(s.pfn[t[1]]); return (0, z if k < 3 else 0, frozenset()) if z else (0, INF, frozenset({f'given to {s.pfn[t[1]]}'}))
        n = s.libname(t); m = re.search(r'@(\d+)$', n)
        if m and k >= int(m[1]) // 4: return 0, 0, frozenset()            # it has no such argument: something older on the stack
        if n not in LIBS: return 0, INF, frozenset({'given to ' + (n.lstrip('_') or 'a function that a pointer names')})
        q = LIBS[n].get(k)
        if q is None: return 0, 0, frozenset()
        if isinstance(q, int): return 0, q, frozenset()
        c = args[q[1]] if q[1] < len(args) else None
        if c and c[1][0] >= 0 and c[1][1] < FAR: return 0, c[1][1], frozenset()
        return 0, INF, frozenset({f'{n.lstrip("_")} with a length that is not known'})

    def does(s, a, root, known, seen=(), deep=False):
        """what function a, called with these limits for its other arguments, does with the address in root"""
        key = (a, root, tuple(sorted(known.items(), key=str)), deep)
        if key in s.memo: return s.memo[key]
        if (a, root) in seen: return 0, 0, frozenset()
        if len(seen) > 14: return 0, INF, frozenset({'too deep'})
        lo = hi = 0; notes = set(); seen += ((a, root),); s.asked.add(s.key(a, known)); W = s.F[a][1]; s.events(a, known); lost = not s.kept[s.key(a, known)][1]
        for q in s.events(a, known):
            x, kind = q[:2]
            if kind == 'call':
                for r, v, i in s.handed(q):
                    if v[0] != root or v[1] != 1: continue
                    l, h, n = s.passed(q, r, seen, deep)
                    if (l, h) == (0, 0) and not n: continue
                    lo = min(lo, v[2] + l); hi = max(hi, v[3] + h); notes |= n
                    if 'returned' in n: l, h, n2 = s.after(a, known, q, v[2], v[3]); lo = min(lo, l); hi = max(hi, h); notes = notes - {'returned'} | n2
                continue
            v, i, more = q[2:]
            if v[0] != root: continue
            if kind in ('read', 'write'):
                l, h = (v[2], v[3] + more) if v[1] == 1 else (-INF, INF); lo = min(lo, l); hi = max(hi, h)
                if h >= FAR or l <= -FAR: notes.add(f'{kind} without a limit in {W}')
                elif lost and v[2] != v[3]: notes.add(f'an index in a function whose stack could not be followed to its end, {W}')
            elif kind == 'fold': lo, hi = -INF, INF; notes.add(f'index without a limit in {W}')
            elif kind == 'stored' and v[1] == 1 and more[0] != ('esp0',): notes.add(f'kept in memory by {W}')
            elif kind == 'returned' and v[1] == 1: notes.add('returned'); s.back[key] = (v[2], v[3])
        s.memo[key] = r = (lo, hi, frozenset(notes)); return r

    def text(s, x):
        if not hasattr(s, 'texts'): s.texts = {q[0]: q[2] for f in s.F.values() for q in f[3] if q[1] == 'call'}
        return s.texts.get(x, '')

    def handed(s, q):
        return [(('arg', n + 1), v[0], v[1]) for n, v in enumerate(q[3]) if v] + [(('in', r), v[0], v[1]) for r, v in q[4].items()]

    def passed(s, q, r, seen=(), deep=False):
        """what the function called by q does with what it gets in r. deep: ask with the other arguments of this very call, all the way down"""
        t = q[2]
        if t not in s.F: return s.lib(t, r[1] - 1, q[3], q[0]) if r[0] == 'arg' else (0, 0, frozenset())
        ok = lambda i: -FAR < i[0] and i[1] < FAR and not LO <= i[0] < HI
        if not deep: return s.does(t, r, s.P.get(t, {}), seen)
        known = dict(s.P.get(t, {}))
        for r2, v, i in s.handed(q):
            if r2 != r and r2[1] != 'ebp' and ok(i): known[r2[1]] = i
        return s.does(t, r, known, seen, True)

    def after(s, a, known, q, lo, hi):
        """the called function gives the address back: what does the caller do with it?"""
        l = h = 0; notes = set(); y = ('call', q[0], 'eax'); first = True
        for e in s.events(a, known):
            for v, k, more, n in [(e[2], e[1], e[4], None)] if e[1] != 'call' else [(v, 'given', e, r) for r, v, i in s.handed(e)]:
                if v[0] != y: continue
                if k in ('read', 'write') and v[1] == 1: a0, a1, nt = v[2], v[3] + more, set()
                elif k == 'given' and v[1] == 1:
                    a0, a1, nt = s.passed(more, n)
                    if (a0, a1) == (0, 0) and not nt: continue
                    a0 += v[2]; a1 += v[3]; nt = {x if x != 'returned' else 'given back twice' for x in nt}
                elif k == 'stored' and more[0] == ('esp0',): continue
                elif k == 'returned': a0 = a1 = 0; nt = {'returned'}
                else: a0, a1, nt = 0, 0, {f'kept in memory by {s.F[a][1]}' if k == 'stored' else f'index without a limit in {s.F[a][1]}'}
                l = min(l, a0); h = max(h, a1); notes |= nt
        return lo + l, hi + h, notes

    # ---- every access with an address that the code makes
    def accesses(s):
        s.callers = collections.defaultdict(list)
        for a in s.F:
            for q in s.events(a):
                if q[1] == 'call' and q[2] in s.F: s.callers[q[2]].append((a, q))
        s.literal = {}
        for a, f in s.F.items():
            for x, m, o in f[3]:
                q = re.search(r'\[[^\]]*\b(0x[0-9a-f]{6,7})\]', o)
                if q and LO <= int(q[1], 16) < HI and m != 'lea': s.literal[x] = int(q[1], 16)
        s.memo = {}; s.back = {}; s.asked = set(); out = []; own = lambda b, l, h: s.var(b) and l >= s.var(b)[0] and h <= s.var(b)[0] + s.var(b)[1]
        for a in s.F:
            lost = frozenset() if s.kept[s.key(a, s.P.get(a, {}))][1] else frozenset({'an index in a function whose stack could not be followed to its end'})
            for q in s.events(a):
                if q[1] == 'call':
                    for r, v, i in s.handed(q):
                        if v[0] is None and v[2] in NOT_ADDRESSES: continue
                        if v[0] is None and LO <= v[2] < HI: b = v[2]
                        elif v[0] is not None and LO <= v[2] < HI: b = v[2]
                        elif v[0] is not None and LO <= i[0] < HI and i[1] < HI: b = i[0]
                        else: continue
                        x0, x1 = (v[2], v[3]) if v[0] is None else i
                        l, h, n = s.passed(q, r)
                        if n or not own(b, x0 + l, x1 + h): l, h, n = s.passed(q, r, (), True)
                        how = 'given to ' + (s.F[q[2]][1] if q[2] in s.F else s.libname(q[2]).lstrip('_') or 'a function that a pointer names')
                        if (l, h) == (0, 0) and not n: continue
                        if 'returned' in n: l2, h2, n2 = s.after(a, s.P.get(a, {}), q, 0, 0); l = min(l, l2); h = max(h, h2); n = n - {'returned'} | n2
                        if x1 - x0 >= FAR: n = n | {'index without a limit'}
                        out.append((max(-INF, x0 + l), min(INF, x1 + h), how, a, q[0], frozenset(n), b))
                    continue
                x, kind, v, i, more = q
                b = v[2] if LO <= v[2] < HI else v[3] if v[0] is None and LO <= v[3] < HI else i[0] if LO <= i[0] < HI else None
                if kind in ('read', 'write'):
                    l, h = (v[2], v[3]) if v[0] is None else i; n = frozenset({'index without a limit'} if h - l >= FAR else {'a length without a limit'} if more >= FAR else ()) | (lost if v[0] is not None else frozenset())
                    lit = s.literal.get(x)              # the address that stands in the instruction itself: with an index that has a lower limit it is another one than the lowest
                    if lit is not None and h > lit and (b is None or s.var(lit) != s.var(b)): out.append((l, min(INF, h + more), kind, a, x, n, lit))
                    if b is not None: out.append((l, min(INF, h + more), kind, a, x, n, b))
                elif b is None: continue
                elif kind == 'stored' and v[0] is None and v[2] in NOT_ADDRESSES: pass
                elif kind == 'stored' and more[0] != ('esp0',) and (v[0] is None or i[1] - i[0] < FAR): out.append((i[0], i[1], 'kept in memory', a, x, frozenset({'kept in memory'}), b))
                elif kind == 'returned' and (v[0] is None or i[1] - i[0] < FAR or LO <= v[2] < HI) and a not in s.A:      # what do those do with it who call this function?
                    l, h, n = i[0], i[1], set() if a not in s.taken else {'given back'}
                    for c, e in s.callers.get(a, ()):
                        l2, h2, n2 = s.after(c, s.P.get(c, {}), e, 0, 0); l = min(l, i[0] + l2); h = max(h, i[1] + h2); n |= {'given back' if t == 'returned' else t for t in n2}
                    if (l, h) != i or n: out.append((l, h, 'given back', a, x, frozenset(n), b))
        out += s.on_stack()
        s.acc = []
        for q in out:
            e = s.var(q[6]); n = q[5]
            if not n and q[1] - q[0] > WIDE + (e[1] if e else 0): n = frozenset({'index without a limit but its 16 bits'})
            s.acc.append((*q[:5], n, q[6], e))
        s.acc.sort(key=lambda q: (q[6], q[4]))

    def on_stack(s):
        """addresses of the rooms' neighbours that a function puts away on its stack (an argument is not meant): what is read from there later is not followed"""
        near = set(); out = []
        for r, z in ROOMS: L = s.near(r, z); near |= set(L['before'] + L['behind'])
        near = sorted((v[0], v[0] + v[1]) for v in near); lo = [v[0] for v in near]
        def hit(v): i = bisect.bisect_right(lo, v) - 1; return i >= 0 and v < near[i][1]
        for a, (z, n, w, ins) in s.F.items():
            if not any(m in ('mov', 'lea') and hit(int(q, 16)) for x, m, o in ins for q in re.findall(r'0x[0-9a-f]{6,7}\b', o)) or not any(m == 'mov' and ('[esp' in o or '[ebp' in o) for x, m, o in ins): continue
            for q in ranges.Fn(a, a + z, ins, s.u32, s.pops, s.G, s.A).go(s.P.get(a, {})):
                if q[1] == 'stored' and q[4][0] == ('esp0',) and q[2][0] is None and hit(q[2][2]): out.append((q[2][2], q[2][3], 'kept on the stack', a, q[0], frozenset({'kept on the stack'}), q[2][2]))
        return out

    # ---- values that are an address in a room
    def direct(s):
        s.dir = collections.defaultdict(list); names = {}
        for a, f in s.F.items():
            for x, m, o in f[3]:
                for q in re.findall(r'0x[0-9a-f]{6,7}\b', re.sub(r'<[^>]*>', '', o)):
                    r = s.room(int(q, 16))
                    if r: s.dir[r].append(('loop end' if m == 'cmp' else 'instruction', x, f'{m} {o} in {f[1]}')); names.setdefault(x, []).append(int(q, 16))
        insn = {x for L in s.dir.values() for k, x, w in L}
        for nm, va, rs, ro, fl, vs in s.game.sec[:3]:
            d = s.game.rd(va, rs)
            for i in range(len(d) - 3):
                v = d[i] | d[i + 1] << 8 | d[i + 2] << 16 | d[i + 3] << 24
                if 0x6a7d80 <= v < HI:
                    r = s.room(v)
                    if not r: continue
                    if nm == '.text':
                        if not any(x < va + i < x + 12 and v in names[x] for x in insn if va + i - 12 < x < va + i): s.dir[r].append(('chance', va + i, f'{v:#x} across instructions'))
                    else: s.dir[r].append(('table' if (va + i) % 4 == 0 else 'chance', va + i, f'{v:#x} in {nm}'))
    def room(s, v):
        i = bisect.bisect_right([r[0] for r in ROOMS], v) - 1; return ROOMS[i][0] if i >= 0 and v < ROOMS[i][0] + ROOMS[i][1] else None

    def near(s, r, z):
        """the neighbours of the room at r, the nearest first"""
        i = bisect.bisect_left(s.st, r); L = s.V[max(0, i - 40):i][::-1]; M = s.V[i:i + 40]
        return {'before': [v for k, v in enumerate(L) if k < NEAR or r - v[0] - v[1] <= NEAR_BYTES], 'behind': [v for k, v in enumerate(M) if k < NEAR or v[0] - r - z <= NEAR_BYTES]}

    # ---- the lines of room_reach.tsv
    def users(s, v):
        """the functions with an access to variable v that needs reading, and a sum over their bytes"""
        F = sorted({q[3] for q in s.byvar[v[0]] if q[5] or q[0] < v[0] or q[1] > v[0] + v[1]}); return F, hashlib.sha1(''.join(s.sum[a] for a in F).encode()).hexdigest()[:10]
    def facts(s):
        s.fact = {}; s.void = []; s.factused = set(); s.byvar = collections.defaultdict(list)
        for q in s.acc:
            if q[7]: s.byvar[q[7][0]].append(q)
        for n, l in enumerate(FACTS.read_text().splitlines() if FACTS.exists() else [], 1):
            if not l.strip() or l[0] == '#' or l.startswith('variable\t'): continue
            q = l.split('\t')
            if len(q) != 6: stop(f'{FACTS.name}, line {n}: six columns wanted')
            v = s.var(int(q[0], 16))
            if v is None or v[0] != int(q[0], 16): s.void.append(f'{q[0]} {q[1]}: no variable begins there'); continue          # the name may change, the place does not
            F, sm = s.users(v)
            if sm != q[2]: s.void.append(f'{q[1]}: one of the {len(F)} functions that use it has changed since it was read, or another one is new (now {sm})'); continue
            s.fact[v[0]] = (int(q[3]), v[1] if q[4] == 'end' else FAR if q[4] == 'up' else int(q[4]), q[5])

    def verdicts(s):
        """for each room: {side: (nearest variable, distance or None, how, [what is open])}, and what reaches it"""
        s.direct(); s.facts(); byvar = s.byvar; s.res = {}; s.nofact = {}
        for r, z in ROOMS:
            side = s.near(r, z); hit = []; opn = []; far = {}; read = {}
            for w, L in side.items():
                best = None; read[w] = False
                for v in L:
                    for q in byvar[v[0]]:
                        l, h, how, a, x, n, b, e = q
                        if w == 'behind' and l >= r + z and 'given back' not in n and not any(t.startswith(('kept', 'an index in a')) for t in n): n = ()      # no limit, but only away from the room
                        if w == 'before' and h <= r and 'given back' not in n and not any(t.startswith(('kept', 'an index in a')) for t in n): n = ()
                        if n or l < v[0] and h > v[0] + v[1] and (l < r + z and h > r):
                            f = s.fact.get(v[0])
                            if f is None: opn.append(f'{s.F[a][1]} at {x:#x}, {s.nice(v)}: {how}, {", ".join(sorted(n)) or "limits"}'); s.nofact.setdefault((a, v[0]), []).append(q); continue
                            l, h = v[0] + f[0], v[0] + f[1]; read[w] = True; s.factused.add(v[0])
                        elif l < r + z and h > r and v[0] in s.fact:
                            f = s.fact[v[0]]; l, h = v[0] + f[0], v[0] + f[1]; read[w] = True; s.factused.add(v[0])
                        if l < r + z and h > r: hit.append(f'{s.F[a][1]} at {x:#x}, {how}: {s.nice(v)} from {l - v[0]:+#x} to {h - v[0]:+#x}, that is {min(h, r + z) - max(l, r)} bytes of the room')
                        d = r - h if w == 'before' else l - (r + z); best = d if best is None or d < best else best
                far[w] = best
            for q in s.dir[r]:
                if q[0] in ('instruction', 'table'): hit.append(f'{q[0]} at {q[1]:#x}: {q[2]}')
            s.res[r] = (side, far, read, hit, opn)

    def anywhere(s):
        """accesses with limits, from variables that are no neighbours, that touch a room"""
        out = []
        for q in s.acc:
            l, h, how, a, x, n, b, e = q
            if n: continue
            for r, z in ROOMS:
                if l < r + z and h > r and (not e or e[0] not in s.fact): out.append((r, q))
        return out

def world(patch=()):
    W = World(patch); W.study(); W.accesses(); W.verdicts(); W.keep(); return W

def line(W, r):
    side, far, read, hit, opn = W.res[r]; c = collections.Counter(q[0] for q in W.dir[r]); d = ', '.join(f'{n} {k}' for k, n in sorted(c.items())) or 'none'
    txt = lambda w: f'{W.nice(side[w][0])} ({"nothing reaches out" if far[w] is None else f"{far[w]} away" if far[w] >= 0 else "INTO IT"}, {"read" if read[w] else "code"})' if side[w] else 'nothing'
    v = 'REACHED' if hit else 'OPEN' if opn else 'not reached'
    return f'{r:#x} {dict(ROOMS)[r]:5} bytes | direct: {d} | before: {txt("before")} | behind: {txt("behind")} | {v}'

def everything(W):
    """--all: the accesses of the whole program by what is known of them"""
    c = collections.Counter(); out = collections.defaultdict(list); none = collections.defaultdict(set); size = collections.Counter()
    for l, h, how, a, x, n, b, e in W.acc:
        k = 'without a value' if b >= 0x6a7d80 else 'with a value'
        if n: c[k, 'no limit in the code'] += 1; none[e].add(a); continue
        if e and l >= e[0] and h <= e[0] + e[1]: c[k, 'inside its own variable'] += 1; size[k] += h - l >= 16
        else: c[k, 'limits that go beyond its variable'] += 1; out[e].append((l, h, how, a, x))
    print('Every access with an address that the code itself makes, in all functions of the game (accesses through pointers in memory are not among them):')
    for (k, w), n in sorted(c.items()): print(f'  variables {k}: {n:6,} {w}')
    print(f'  of those inside, 16 bytes or more at once: ' + ', '.join(f'{n:,} {k}' for k, n in size.items()))
    print('Limits that go beyond the variable (often only weak limits, as "a remainder may be negative"):')
    for e, L in sorted(out.items(), key=lambda q: q[0] or ()):
        if e and e[0] >= 0x6a7d80: print(f'  {e[0]:#x} {W.nice(e)}, {e[1]:,} bytes: from {min(q[0] for q in L) - e[0]:+,} to {max(q[1] for q in L) - e[0]:+,}; {len(L)} accesses, the first in {W.F[L[0][3]][1]} at {L[0][4]:#x}')
    n = [e for e in none if e and e[0] >= 0x6a7d80]; print(f'No limit in the code: {len(n)} variables without a value, {sum(len(none[e]) for e in n)} pairs of function and variable')

def report(W):
    n = collections.Counter()
    for r, z in ROOMS:
        print(line(W, r)); side, far, read, hit, opn = W.res[r]; n['REACHED' if hit else 'OPEN' if opn else 'not reached'] += 1
        for t in sorted(set(hit)): print('      REACHED: ' + t)
        for t in sorted(set(opn))[:12]: print('      open: ' + t)
    for t in W.void: print('VOID, a line of room_reach.tsv: ' + t)
    A = W.anywhere()
    for r, q in A: print(f'from far away: {W.F[q[3]][1]} at {q[4]:#x}, {q[2]}, {W.nice(q[7]) if q[7] else hex(q[6])}: {q[0]:#x} to {q[1]:#x} takes in the room {r:#x}')
    print(f'{len(ROOMS)} rooms, {sum(z for r, z in ROOMS):,} bytes: ' + ', '.join(f'{v} {k}' for k, v in sorted(n.items())) + f'; {len({(q[3], q[6]) for r, q in A})} accesses from further away with limits that take in a room')
    return n['not reached'] == len(ROOMS) and not A

X = bytes.fromhex
# planted mistakes, all in one copy of the program (in memory only): place, the game's bytes, ours, the room that must be reported, words that must stand in the report, what it is
PLANTED = [(0x4fb6a0, X('a134c10701'), X('a138c10701'), 0x107c138, 'instruction at 0x4fb6a0', 'an instruction that names a room: GameWaterIsPeeping reads 107c138 instead of 107c134'),
    (0x6a2f38, None, X('00303d01'), 0x13d29f8, 'table at 0x6a2f38', 'an address of a room in a table: 13d3000 in stage_state_names'),
    (0x4fb870, X('83f820'), X('83f828'), 0x107c138, 'GameWaterEffectFallWater at 0x4fb867, write: pipe_se', 'an index one too high: the loop over the four pipe_se goes round five times'),
    (0x555bf1, X('b910000000'), X('b911000000'), 0x1236d88, 'sfStepInit at 0x555bfd, write: sf_step_work', 'a memset four bytes too long: sfStepInit'),
    (0x50c220, X('68ac000000'), X('68b4000000'), 0x108d010, 'MessageInit at 0x50c22a, given to sgQzero: m_handle_work', 'a length eight bytes too long that is handed to a function: MessageInit'),
    (0x555c45, X('8b04854c6d2301'), X('8b0485506d2301'), None, 'sf_step_work: one of the', 'a changed function for which room_reach.tsv has a line')]

def test():
    W = World(); before = {p[0]: W.game.rd(p[0], len(p[2])) for p in PLANTED}
    W = world([(a, old or before[a], new) for a, old, new, r, want, what in PLANTED]); bad = 0
    for a, old, new, r, want, what in PLANTED:
        L = [t for t in W.void] if r is None else W.res[r][3]; ok = any(want in t for t in L); bad += not ok
        print(('reported: ' if ok else 'NOT REPORTED: ') + what); print('      ' + next((t for t in L if want in t), f'wanted: {want}; found: {L[:5]}'))
    return not bad

if __name__ == '__main__':
    A = sys.argv[1:]
    if A == ['--test']: sys.exit(0 if test() else 1)
    W = world()
    if A and A[0].startswith('0x'):
        r = W.room(int(A[0], 16)) or stop('no room there'); print(line(W, r))
        for t in W.dir[r]: print('  ', *t[:1], hex(t[1]), t[2])
        for w in ('before', 'behind'):
            for v in W.res[r][0][w]:
                print(f'  {w}: {v[0]:#x} {v[1]:,} bytes {W.nice(v)} ({v[3]})' + (f'. READ: from {W.fact[v[0]][0]} to {W.fact[v[0]][1]}: {W.fact[v[0]][2]}' if v[0] in W.fact else ''))
                for q in W.acc:
                    if q[7] == v: print(f'      {W.F[q[3]][1]} at {q[4]:#x}: {q[2]}, from {h_(q[0] - v[0])} to {h_(q[1] - v[0])} {", ".join(sorted(q[5]))}' + '')
    elif A and A[0] == '--all': everything(W)
    elif A and A[0] == '--read' and len(A) == 5:
        new = []
        for v in sorted({v for a, v in W.nofact} | {q[7][0] for r, q in W.anywhere() if q[7]}):
            if W.nice(W.var(v)) == A[1] or f'{v:#x}' == A[1]: new.append('\t'.join([f'{v:#x}', W.nice(W.var(v)), W.users(W.var(v))[1], A[2], A[3], A[4]]))
        if len(new) != 1: stop(f'{len(new)} open variables with that name' + (': give the address' if new else ''))
        old = FACTS.read_text().splitlines(); FACTS.write_text('\n'.join([l for l in old if not l.startswith(new[0].split('\t')[0] + '\t')] + new) + '\n'); print(new[0])
    else: sys.exit(0 if report(W) else 1)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
