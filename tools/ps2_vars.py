"""Every variable with a fixed place that the prototype's debug data names for a source file, the ones its linker threw away included.
  python3 -I tools/ps2_vars.py misc_movie.c [sd/sd.c ...]     one or more files (the end of the path is enough)
  python3 -I tools/ps2_vars.py --dead                         only the thrown-away ones, of all files
Columns: static or global (at file level the prototype's own word; the PC often has `static` where the prototype has not), name (function/name for a
static inside a function), bytes, type, address, where (values: it has a value; zeros: it has none, or 0; DEAD: nothing used it, so it has no
address), and its key, the number that says where the PC's compiler puts it (tools/order.py).
What it is for: a room in the game's variables that no object of ours fills. A DEAD variable of the file, or of a neighbour without other
variables, is the first thing to try: it still gets its place on the PC when the source mentions it. A file's variables that other files define
are listed too (gamew, playerw): the debug data does not say whose they are."""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('original/ps2-e3-prototype/SLUS_208.73')
import sys, pathlib, struct
R = pathlib.Path(__file__).resolve().parent.parent; sys.path.insert(0, str(R / 'tools'))
from ps2_dwarf import Dwarf
import order
ELF = R / 'original/ps2-e3-prototype/SLUS_208.73'
ZEROS = 0x3cb300                                    # behind this the main program has no bytes in its file; the levels' parts stand from LEVELS on
LEVELS = 0x1ed3f00
SIZE = {1: 1, 2: 1, 3: 1, 4: 2, 5: 2, 6: 2, 7: 4, 8: 4, 9: 4, 10: 8, 11: 8, 12: 8, 14: 4, 15: 8, 20: 0, 21: 1}
NAME = {1: 'char', 2: 'char', 3: 'uchar', 4: 'short', 5: 'short', 6: 'ushort', 7: 'int', 8: 'int', 9: 'uint', 10: 'long', 11: 'long', 12: 'ulong', 14: 'float', 15: 'double', 20: 'void', 21: 'bool'}

def main():
    if len(sys.argv) < 2: sys.exit(__doc__)
    d = Dwarf(str(ELF)); dead = sys.argv[1] == '--dead'; want = [] if dead else sys.argv[1:]
    def size(t):
        if not t: return 0, '?'
        if t[0] in 'pr': return 4, '*' + size(t[1])[1]
        if t[0] in 'cv': return size(t[1])
        if t[0] == 'f': return SIZE.get(t[1], 16), NAME.get(t[1], hex(t[1]))
        e = d.E[t[1]]
        if e['tag'] == 'array':
            D, el = d.dims(e); s, n = size(el)
            for x in D: s *= x
            return s, n + ''.join(f'[{x}]' for x in D)
        return e.get('size', 0), e.get('name') or e['tag']
    def walk(e, fn):
        for k in e['kids']:
            if k['tag'] in ('gvar', 'lvar'):
                l = d.loc(k)
                if l and l[0] == 'mem': yield fn, k, l[1]
            yield from walk(k, k.get('name') if k['tag'] in ('func', 'sfunc') else fn)
    rows = {}
    for un in d.units:
        f = un.get('name', '?').replace('\\', '/').split('E3/', 1)[-1]
        if not dead and not any(f == w or f.endswith('/' + w) for w in want): continue
        for fn, k, a in walk(un, None):
            if dead and a: continue
            rows.setdefault(f, {}).setdefault((fn, k.get('name'), a), k)
    for f in sorted(rows):
        print(f)
        for (fn, n, a), k in rows[f].items():
            s, t = size(k['type']); key = order.key(order.local(fn, n) if fn else n)
            where = 'DEAD' if not a else 'zeros' if ZEROS <= a < LEVELS else 'values'
            if a >= LEVELS: where = 'a level\'s, values or zeros'
            print(f"   {'static' if k['tag'] == 'lvar' else 'global'} {(fn + '/' if fn else '') + str(n):46} {s:7}  {t:26} {a:#x}  {where}  key {key}")
    if not rows: print('no such file in the prototype')

if __name__ == '__main__': main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
