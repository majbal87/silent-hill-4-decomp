"""Writes src/sh4/game/objs/scene_obj_data*.c (the objects of every scene) from your copy of the game. Used once; since then the
SOURCE is the truth: correct names and comments there. This stays as the record of how the source was made, and to compare with it.
  python3 -I tools/tables/scene_obj_data.py <folder>      writes the files into <folder>; never straight over src

Where each thing comes from:
- the numbers: the game's bytes at 0x655420 to 0x694b78 (work/sh4.exe).
- which list belongs to which stage: obj_datas and obj_datas_l at 0x6553a4 (game_objset.c). The lists' names, and the order of the files: the
  prototype's symbols scene_obj_data_..._start.
- names of functions and events: our own sources, by address, as the link tools know them (tools/link/model.py; run
  SH4_LINK=<name> python3 -I tools/link/ready.py src first, and call this with the same SH4_LINK). Where the linker merged several equal functions
  into one address, the prototype decides: its relocation lists name the function behind each word of its own lists. Twelve of the prototype's seventeen
  lists are as long as the game's, so the words correspond one to one; in the others the names are laid side by side in order.
- names of items, kinds and types: the enums of our headers."""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys, re, struct, pathlib, collections
R = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(R / 'tools/link'))
from model import Model, plain, u
OUT = pathlib.Path(sys.argv[1])
M = Model(); X = M.exe
END = 0xf0f0f0f0
FUNC, CNST, DEST, REND, EVENT, HIT_CHECK, CAM_CHECK = 2, 3, 4, 5, 24, 31, 37
POINTERS = (FUNC, CNST, DEST, REND, EVENT, HIT_CHECK, CAM_CHECK)

# ---- the lists: file, (name, from, to) ..., the stage's constant, how the stage's scenes are called, the headers its names stand in, what it is
def lists(*q): return q
S = lambda n: 'scene_obj_data' + n + '_start'
FILES = [
    ('', [(S(''), 0x655420, 0x655580), ('scene_obj_data_3ldk_old', 0x655580, 0x657e8c), ('scene_obj_data_3ldk_l_old', 0x657e8c, 0x65a92c)], 'rl', -1),
    ('_3ldk', [(S('_3ldk'), 0x65a930, 0x65d214), (S('_3ldk_l'), 0x65d214, 0x65fcb4)], 'rl', -1),
    ('_building', [(S('_building'), 0x65fcc0, 0x6632c8), (S('_building_l'), 0x6632c8, 0x667d30)], 'bd', 0),
    ('_forest', [(S('_forest'), 0x667d30, 0x66c558), (S('_forest_l'), 0x66c558, 0x672084)], 'fr', 0),
    ('_home', [(S('_home'), 0x672090, 0x6763dc)], 'ie', 0),
    ('_hospital', [(S('_hospital'), 0x6763e0, 0x679db0)], 'hs', 0),
    ('_laststage', [(S('_laststage'), 0x679db0, 0x679fe4)], 'ls', 0),
    ('_pasthome', [(S('_pasthome'), 0x679ff0, 0x67e264)], 'cm', 0),
    ('_spiral', [(S('_spiral'), 0x67e270, 0x67ef5c)], 'st', 0),
    ('_subway', [(S('_subway'), 0x67ef60, 0x683aa0), (S('_subway_l'), 0x683aa0, 0x688408)], 'sb', 0),
    ('_tunnel', [(S('_tunnel'), 0x688410, 0x6888bc)], 'gt', 0),
    ('_water', [(S('_water'), 0x6888c0, 0x68e578), (S('_water_l'), 0x68e578, 0x694b78)], 'mz', 0),
]
HEAD = {
    '': '''sh4/game/objs/scene_obj_data.c: the objects of the scenes that belong to no stage: only the player. Behind it stand two lists of room 302
   that nothing uses, an older state of those in scene_obj_data_3ldk.c. Whether they were a file of their own is not known, and their names are ours.''',
    '_3ldk': 'sh4/game/objs/scene_obj_data_3ldk.c: the objects of room 302, for the first and the second half of the game.',
    '_building': 'sh4/game/objs/scene_obj_data_building.c: the objects of the building world, for the first and the second half of the game.',
    '_forest': 'sh4/game/objs/scene_obj_data_forest.c: the objects of the forest world, for the first and the second half of the game.',
    '_home': 'sh4/game/objs/scene_obj_data_home.c: the objects of the apartment world.',
    '_hospital': 'sh4/game/objs/scene_obj_data_hospital.c: the objects of the hospital world.',
    '_laststage': 'sh4/game/objs/scene_obj_data_laststage.c: the objects of the last stage.',
    '_pasthome': 'sh4/game/objs/scene_obj_data_pasthome.c: the objects of the apartment world of the past.',
    '_spiral': 'sh4/game/objs/scene_obj_data_spiral.c: the objects of the spiral stairs.',
    '_subway': 'sh4/game/objs/scene_obj_data_subway.c: the objects of the subway world, for the first and the second half of the game.',
    '_tunnel': 'sh4/game/objs/scene_obj_data_tunnel.c: the objects of the tunnels, the ways from room 302 into the worlds.',
    '_water': 'sh4/game/objs/scene_obj_data_water.c: the objects of the water prison world, for the first and the second half of the game.',
}
WORDS = '''   scene_obj_data.h explains the words. The file's name is ours, after the developers' names of its lists.'''

# ---- names from our headers
def enum(header, first):
    t = re.sub(r'/\*.*?\*/', '', (R / 'include' / header).read_text(), flags=re.S)
    body = next(b for b in re.findall(r'enum\s*\w*\s*\{([^}]*)\}', t) if re.search(r'\b' + first + r'\b', b)); out = {}; v = -1
    for e in body.split(','):
        e = e.strip()
        if not e: continue
        n, _, x = e.partition('='); v = int(x, 0) if x else v + 1; out.setdefault(v, n.strip())
    return out
TYPE = enum('game_objs.h', 'GAME_OBJ_TYPE_NONE'); KIND = enum('enemy.h', 'ENEMY_KIND_CELL'); ITEM = enum('player.h', 'ITEM_SMALL_BULLET')
HIT = enum('game_objs.h', 'OBJ_HIT_CYLINDER'); STAGE = enum('gamemain.h', 'GAME_STAGE_3LDK')
ATTR = {1: 'RANGE', 2: 'FRONT', 4: 'BUTTON', 8: 'ITEM_SIZE', 0x10: 'NOT_HIT'}

# ---- our names by address; the prototype's by place
ours = collections.defaultdict(list); known = set()
for un in M.units:
    for p in un.pieces:
        for y in p.syms:
            if y.name.startswith(('$', '.')): continue
            known.add(plain(y.name))
            if p.addr: ours[p.addr + y.value].append((plain(y.name), un.rel))
B = (R / 'original/ps2-e3-prototype/SLUS_208.73').read_bytes()
sec = [u(B, '10I', u(B, 'I', 32)[0] + 40 * i) for i in range(u(B, 'H', 48)[0])]; cs = lambda o: B[o:B.index(b'\0', o)].decode('latin1')
sn = [cs(sec[u(B, 'H', 50)[0]][4] + s[0]) for s in sec]; st = next(s for s in sec if s[1] == 2)
sym = [u(B, 'IIIBBH', st[4] + 16 * i) for i in range(st[5] // 16)]; sname = lambda y: cs(sec[st[6]][4] + y[0])
ps2sym = {sname(y): (y[1], y[5]) for y in sym if y[0]}
def ps2_list(name):   # {place in the list: the name behind the word there}, the list's length
    (a, k), (e, _) = ps2sym[name], ps2sym[name[:-5] + 'end']; r = sec[sn.index('.rel' + sn[k])]; out = {}
    for i in range(0, r[5], 8):
        o, inf = u(B, 'II', r[4] + i)
        if a <= o < e and inf & 255 == 2: out[o - a] = sname(sym[inf >> 8])
    return out, e - a

def walk(a, e):   # [address, kind, data words]
    while a < e:
        w = X.u32(a)
        if w == END: yield a, None, []; return
        n = w >> 16; yield a, w & 0xffff, [X.u32(a + 4 + 4 * i) for i in range(n)]; a += 4 + 4 * n
chosen = {}   # address of a pointer word -> name
report = []
def choose(name, a, e, like=None):
    P = [(b + 4, d[0]) for b, k, d in walk(a, e) if k in POINTERS]; q, size = ps2_list(like or name); end = max(b for b, k, d in walk(a, e)) + 4
    if size - (end - a) in (0, 4) and set(q) == {b - a for b, v in P}: names = [q[b - a] for b, v in P]; how = 'word for word'
    else:
        # The longest common row: a word and a name fit when the name is one of those our sources have at the word's address (a merged function has
        # many). Between two fits, as many words as names: those belong together too.
        seq = [q[o] for o in sorted(q)]; own = [{n for n, f in ours[v]} for b, v in P]; names = [None] * len(P); how = 'side by side'
        L = [[0] * (len(seq) + 1) for _ in range(len(P) + 1)]
        for i in range(len(P) - 1, -1, -1):
            for j in range(len(seq) - 1, -1, -1): L[i][j] = max(L[i + 1][j], L[i][j + 1], L[i + 1][j + 1] + 1 if seq[j] in own[i] else 0)
        i = j = 0; gi, gj = [], []
        def gap():
            if len(gi) == len(gj):
                for x, y in zip(gi, gj): names[x] = seq[y]
            gi.clear(); gj.clear()
        while i < len(P) and j < len(seq):
            if seq[j] in own[i] and L[i][j] == L[i + 1][j + 1] + 1: gap(); names[i] = seq[j]; i += 1; j += 1
            elif L[i + 1][j] >= L[i][j + 1]: gi.append(i); i += 1
            else: gj.append(j); j += 1
        gi += range(i, len(P)); gj += range(j, len(seq)); gap()
    for (b, v), n in zip(P, names):
        own = [x for x, f in ours[v]]
        merged = v < 0x575e18
        if n not in own and not (n and merged and n in known):       # not the prototype's: ours, the one that is not a merged guest
            if n: report.append(f'{name} {b:#x} -> {v:#x}: the prototype has {n}, we have {own[:3]}')
            n = own[0] if own else None
        if n is None: raise SystemExit(f'{b:#x}: no name for {v:#x}')
        chosen[b] = n
    print(f'{name:34} {end - a:6} bytes, {len(P):4} links, the prototype {how}')

# ---- writing
def flt(w):
    f = struct.unpack('<f', struct.pack('<I', w))[0]
    for n in range(1, 10):
        s = f'{f:.{n}g}'
        if struct.pack('<f', float(s)) == struct.pack('<I', w): break
    else: raise SystemExit(f'no number for {w:#x}')
    if 'e' in s:
        t = f'{float(s):.12f}'.rstrip('0'); s = t if struct.pack('<f', float(t)) == struct.pack('<I', w) and abs(f) >= 1e-6 else s
        if s.endswith('.'): s += '0'
    return (s if '.' in s or 'e' in s else s + '.0') + 'f'
def bits(v): return ' | '.join(n for b, n in ATTR.items() if v & b) if v and not v & ~0x1f else hex(v)
def num(v): return str(v if v < 1 << 31 else v - (1 << 32))
def item(v): return ITEM.get(v) or num(v)
def file(v): return '-1' if v == 0xffffffff else 'OBJ_FILE(%#x, %d)' % (v & 0xfff, v >> 16 & 0xfff) if v & 0xf000f000 == 0xf000f000 else hex(v)
def id2(v):
    if v >> 16 == 0xffff: return f'GHOST_ID({v & 0xffff})'
    return f'OBJ_ID{"_L" if v >> 31 else ""}({STAGE[v >> 24 & 31]}, {v >> 16 & 255}, {v & 0xffff})'
def entry(k, d, a, typ):
    one = {1: lambda v: f'OBJ({TYPE[v][14:]})', 7: lambda v: f'ENEMY({KIND[v][11:]})', 9: lambda v: f'ROT({flt(v)})', 12: lambda v: f'DIF({v:#x})',
           11: lambda v: f'PRIORITY({v})' if TYPE[typ] == 'GAME_OBJ_TYPE_SEARCH' else f'INI({v:#x})' if v else 'INI(0)', 13: lambda v: f'MODEL({file(v)})', 14: lambda v: f'TEX({file(v)})',
           15: lambda v: f'ITEM({item(v)})', 16: lambda v: f'LEVEL({num(v)})', 18: lambda v: f'HIT({HIT[v][8:]})', 19: lambda v: f'HIT_ATTR({bits(v)})',
           22: lambda v: f'HIT_ROT({flt(v)})', 25: lambda v: f'IF_FLAG({v})', 26: lambda v: f'KIND({v})', 27: lambda v: f'ITEM_SERIAL({v})',
           28: lambda v: f'TRIGGER_ITEM({item(v)})', 30: lambda v: f'DOOR({v})', 35: lambda v: f'CAM_VIEW_ANGLE({flt(v)})',
           36: lambda v: f'CAM_TYPE({["EVCAM_TYPE_ANG", "EVCAM_TYPE_WATCHPOS"][v]})', 38: lambda v: f'IF_NOT_FLAG({v})', 40: lambda v: f'CAM_WIDTH({flt(v)})',
           41: lambda v: f'ID2({id2(v)})', 42: lambda v: f'SERIAL({v})'}
    ptr = {2: 'FUNC', 3: 'CNST', 4: 'DEST', 5: 'REND', 24: 'EVENT', 31: 'HIT_CHECK', 37: 'CAM_CHECK'}
    many = {20: ('CYLINDER', 2), 21: ('CUBE', 3), 29: ('QUAT', 4), 32: ('CAM_POS', 3), 33: ('CAM_WATCH', 3), 34: ('CAM_ANG', 2), 39: ('LOOK_AT', 3)}
    if k == 8: assert len(d) == 4 and d[3] == 0x3f800000; return f'POS({", ".join(map(flt, d[:3]))})'
    if k in many: assert len(d) == many[k][1]; return f'{many[k][0]}({", ".join(map(flt, d))})'
    assert len(d) == 1
    return f'{ptr[k]}({chosen[a + 4]})' if k in ptr else one[k](d[0])
SHORT = {'EventHitExec, EventHitConstruct, EventHitDestruct, EventHitDraw': 'EVENT_HIT_FUNCS',       # two rows of four that come again and again
         'PlayerAnotherWorldNormalObj, PlayerAnotherWorldNormalObjConstruct, PlayerAnotherWorldNormalObjDestruct, PlayerAnotherWorldNormalObjDraw': 'PLAYER_FUNCS'}
def body(a, e, prefix, shift, first):
    out = []; cur = []; kinds = []; typ = None
    def flush():
        if not cur: return
        line = '    '; seen = set(); start = True
        for (k, t) in cur:
            if not start and (len(line) + 1 + len(t) > 140 or seen & set(k)): out.append(line); line = '        '; seen = set(); start = True
            line += ('' if start else ' ') + t; start = False; seen |= set(k)
        out.append(line); cur.clear()
    W = list(walk(a, e)); i = 0
    while i < len(W):
        b, k, d = W[i]
        if k is None: flush(); break
        if k == 0:
            flush(); s = f'SCENE({d[0]})' if out else first + f'{d[0]})'
            if prefix: s += f'{"":{max(1, 12 - len(s))}}/* {prefix}{d[0] + shift:02} */'
            if out: out.append('')
            out.append(s); typ = None
        elif k == 1: flush(); typ = d[0]; cur.append(((1,), entry(k, d, b, typ)))
        elif k == 2 and [x[1] for x in W[i:i + 4]] == [2, 3, 4, 5]:
            f = ', '.join(chosen[x[0] + 4] for x in W[i:i + 4]); cur.append(((2, 3, 4, 5), SHORT.get(f, f'FUNCS({f})'))); i += 3
        else: cur.append(((k,), entry(k, d, b, typ)))
        i += 1
    return out

for tag, L, prefix, shift in FILES:
    for name, a, e in L: choose(name, a, e, {'scene_obj_data_3ldk_old': S('_3ldk'), 'scene_obj_data_3ldk_l_old': S('_3ldk_l')}.get(name))
print('\n'.join(report))
hdr = {h.name: h.read_text(errors='replace') for h in sorted((R / 'include').glob('*.h')) if h.name != 'scene_obj_data.h'}
def reach(h, seen=None):
    seen = set() if seen is None else seen
    if h in hdr and h not in seen:
        seen.add(h)
        for x in re.findall(r'#include "([^"]+)"', hdr[h]): reach(x, seen)
    return seen
SRC = {c: c.read_text(errors='replace') for c in sorted((R / 'src').rglob('*.c'))}
def definition(n):   # a name no header has: its declaration, from the source that defines it
    for c, t in SRC.items():
        m = re.search(r'^(_EventDriver) ' + n + r' = |^((?:int|void) ' + n + r'\([^)]*\))(?=\s*\{)', t, re.M)
        if m: return f'extern {m[1]} {n};' if m[1] else m[2] + ';'
    raise SystemExit(f'{n}: defined nowhere')
for tag, L, prefix, shift in FILES:
    fn = f'scene_obj_data{tag}.c'; have = reach('game_event.h') | reach('enemy.h'); inc = []; nowhere = {}
    names = sorted({chosen[b + 4]: k for name, a, e in L for b, k, d in walk(a, e) if k in POINTERS}.items())
    for n, k in names:
        w = [h for h, t in hdr.items() if re.search(r'\b' + n + r'\b', re.sub(r'/\*.*?\*/', '', t, flags=re.S))]
        if any(h in have for h in w): continue
        if not w: nowhere[n] = k; continue
        h = min(w, key=lambda h: (not h.startswith('ev_'), h)); inc.append(h); have |= reach(h)
    o = [f'/* {HEAD[tag]}', WORDS + ' */', '#define NO_PC_FLOATS                    /* see sh4.h */']
    o += [f'#include "{h}"' for h in ['game_event.h', *sorted(inc)]]      # game_event.h first: gamemain.h has stand-ins for its types
    late = [definition(n) for n in nowhere]
    o += ['#include "scene_obj_data.h"', *late]
    for i, (name, a, e) in enumerate(L):
        o += ['', *body(a, e, prefix if name != S('') else '', shift, f'{"LIST" if i else "LIST_FIRST"}({name}, '), 'LIST_END']
    o += ['']
    (OUT / fn).write_text('\n'.join(o)); print(fn, len(o), 'lines', 'declared here:' if late else '', *nowhere)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
