"""Writes src/sh4/game/gamemain/access_data/scene_access_*.c and scene_start_*.c (see include/scene_access.h) from your copy of the game. Used once;
since then the source is the truth.   python3 -I tools/tables/scene_access.py <folder>
The lists that lie among the variables without a value are lists of zeros: written = { { 0 } }, because they stand in memory in the order of the scenes."""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys, struct, pathlib
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/link'))
from coff import Exe
X = Exe(); OUT = pathlib.Path(sys.argv[1]); DATA_END = 0x6a7d76
WORLD = {'hs': 'the hospital world', 'ie': 'the apartment world', 'rl': 'room 302', 'sb': 'the subway world'}
# file, what, table of lists, words in it, lists of zeros behind the table's own (the game has room for them; no table names them)
F = [('hs', 'access', 0x630250, 35, 0), ('ie', 'access', 0x6309b0, 24, 11), ('rl', 'access', 0x630ab0, 6, 0), ('sb', 'access', 0x631bb8, 26, 0),
     ('ie', 'start', 0x631e50, 24, 0), ('rl', 'start', 0x631f0c, 7, 0), ('sb', 'start', 0x632368, 26, 0)]
def flt(w):
    f = struct.unpack('<f', struct.pack('<I', w))[0]
    s = next(s for n in range(1, 10) for s in [f'{f:.{n}g}'] if struct.pack('<f', float(s)) == struct.pack('<I', w))
    if 'e' in s: s = f'{float(s):.1f}'
    return (s if '.' in s else s + '.0') + 'f'
TYPE = ['ACCESS_END', 'ACCESS_DOOR', 'ACCESS_PASSAGE', 'ACCESS_3', 'ACCESS_4']
for w, what, tab, n, more in F:
    P = [X.u32(tab + 4 * i) for i in range(n)]; data = sorted(p for p in P if p and p < DATA_END) + [tab]
    o = [f'/* sh4/game/gamemain/access_data/scene_{what}_{w}.c (file and names ours): ' + (f'the ways out of the scenes of {WORLD[w]}, a list for each scene.' if what == 'access'
         else f'where the player stands when he comes into a scene of {WORLD[w]}: x, y, z and'), '   Only tables, and nothing reads them: see scene_access.h.' if what == 'access' else '   the angle he looks to. Only tables, and nothing reads them: see scene_access.h.']
    if more: o[-1] += f' The lists {w}{n:02} to {w}{n + more - 1:02} are in no table; that they are there is known\n   from the room they take (the hospital world has {n + more - 1} scenes as well, so the file was likely a copy of its file).'
    o[-1] += ' */'; o += ['#include "sh4.h"', '#include "scene_access.h"', '']
    for i, p in enumerate(P):
        if not p: continue
        name = f'{w}{i:02}'
        if p > DATA_END: o.append(f'static {"SceneAccess" if what == "access" else "SceneStartPos"} {name}[] = {{ {{ 0 }} }};'); continue
        end = data[data.index(p) + 1]; size = 48 if what == 'access' else 16; o.append(f'static {"SceneAccess" if what == "access" else "SceneStartPos"} {name}[] = {{')
        for a in range(p, end - size + 1, size):
            d = [X.u32(a + 4 * k) for k in range(size // 4)]
            if what == 'start': o.append('    { ' + ', '.join(map(flt, d)) + ' },'); continue
            assert d[1] == d[7] == d[11] == 0
            if not any(d): o.append('    { ACCESS_END }'); continue
            o.append(f'    {{ {TYPE[d[0]]}, 0, {d[2]}, {d[3]}, {{ {", ".join(map(flt, d[4:7]))} }}' + (f', {{ {", ".join(map(flt, d[8:11]))} }}' if any(d[8:]) else '') + ' },')
        o.append('};')
    o += [f'static SceneAccess {w}{n + i:02}[] = {{ {{ 0 }} }};' for i in range(more)]
    o += ['', f'{"SceneAccess" if what == "access" else "SceneStartPos"} *scene_{what}_{w}[] = {{']
    line = '   '
    for i, p in enumerate(P):
        t = f' {w}{i:02}' if p else ' 0'; t += ',' if i < n - 1 else ''
        if len(line) + len(t) > 120: o.append(line); line = '   '
        line += t
    o += [line, '};', '']
    (OUT / f'scene_{what}_{w}.c').write_text('\n'.join(o))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
