"""Is every name that the sources use defined somewhere, and only once? A call to a function that exists nowhere leaves the same bytes as the right
call, because the address of a call is the linker's to fill in. So comparing bytes does not show it, and tools/match.py and tools/link/final.py ask here.
  python3 -I tools/link/defined.py            looks at the objects of the last build (tools/link/build.py) with the original libraries: are all
                                              names defined, and is the list below right?
  python3 -I tools/link/defined.py --write    writes that list again
A name counts as defined if an object of ours defines it, or gives it room (a global without a value), or a library of Microsoft's has it.
  - With the original libraries (tools/link/libs.py) final.py looks into the libraries themselves.
  - Without them, and always in match.py, tools/link/libnames.txt says which names are theirs: those that the sources ask for, and no others. A new call
    of a function of Windows or of the C runtime has to be put there (--write, which needs the libraries).
    Beside that such a name must stand in the libraries' part of the program. Four do not, MERGED below: the linker made these functions of the
    DirectShow base classes one with functions of ours that have the same code, and so their place is in the game's own part.
What this does not see: a name that is defined but is not the one Konami's developers wrote, when both functions have the same bytes.
Exit status: 0 all is right. 1 a name is defined nowhere or twice, or the list is not right. 2 the libraries or the objects are not here."""
import sys, pathlib, collections
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from coff import R, WORK, Obj, plain
LIST = R / 'tools/link/libnames.txt'
GAME = (0x401000, 0x575de0)                # the game's own code; behind it stand the libraries
MERGED = {'?OnWaitStart@CBaseVideoRenderer@@UAEXXZ', '?OnWaitEnd@CBaseVideoRenderer@@UAEXXZ', '?Active@CBaseRenderer@@UAEJXZ', '?GetPinCount@CBaseRenderer@@UAEHXZ'}

def listed(): return {l for l in LIST.read_text().splitlines() if l and l[0] != '#'} if LIST.exists() else set()

def census(objs):
    """objs [(file, Obj)] -> (names that are used and that none of them defines, {name that two of them define so that the linker must refuse: [files]})"""
    defs = collections.defaultdict(list); room = set(); asked = set()
    for rel, o in objs:
        for y in o.symbols:
            if not y or y.cls != 2: continue
            if y.sec: defs[y.name].append((rel, o.sections[y.sec - 1].sel if y.sec > 0 else 0))
            elif y.value: room.add(y.name)
            else: asked.add(y.name)
    return asked - set(defs) - room, {n: [rel for rel, sel in D] for n, D in defs.items() if len(D) > 1 and any(sel in (0, 1) for rel, sel in D)}      # 0, 1: not one of the shared pieces, of which the linker keeps one

def users(name, objs):
    """'src/a.c (function, function)' for every file that uses the name"""
    out = []
    for rel, o in objs:
        for y in o.symbols:
            if y and y.name == name and y.cls == 2 and y.sec == 0:
                f = sorted({plain((x.comdat_sym or o.syms_in(x.num)[0]).name) for x in o.sections if any(k == y.idx for off, k, t in x.relocs) and (x.comdat_sym or o.syms_in(x.num))})
                out.append(rel + (f' ({", ".join(f[:4])}{" ..." if len(f) > 4 else ""})' if f else ''))
    return ', '.join(out[:6]) + (f' and {len(out) - 6} more files' if len(out) > 6 else '') or 'the libraries'

def look(objs, missing=None, place=None):
    """missing: what no object and no library defines, if somebody looked into the libraries; None: the list decides, and place(name) -> its address in the game,
    or None. -> (is all right?, [lines to print]); the last line is the count that tools/setup.py reads"""
    open_, two = census(objs); L = listed(); real = missing is not None; say = []
    away = [] if real else sorted(n for n in (open_ & L) - MERGED if place and place(n) is not None and GAME[0] <= place(n) < GAME[1])
    nowhere = sorted(missing if real else open_ - L)
    for n in nowhere: say.append(f'NAMES    {plain(n)} is defined nowhere, neither in src/ nor in Microsoft\'s libraries' + ('' if real else ' as far as tools/link/libnames.txt lists them') + f': used in {users(n, objs)}')
    for n in away: say.append(f'NAMES    {plain(n)} is a name of Microsoft\'s libraries, but the game has a function of its own there ({place(n):#x}): used in {users(n, objs)}')
    for n, U in sorted(two.items()): say.append(f'NAMES    {plain(n)} is defined twice, so the linker would refuse: in {", ".join(U)}')
    if nowhere and not real: say.append('         (a name of Windows or of the C runtime that is new in the sources: python3 -I tools/link/defined.py --write puts it into the list; it needs the original libraries)' if LIST.exists() else '         (tools/link/libnames.txt, the list of the libraries\' names, is not there)')
    n4 = len(open_ & MERGED)
    say.append(f'names: nobody defines {len(nowhere) + len(away)}, defined twice {len(two)}' + ('' if real else f'; {len(open_ & L)} are Microsoft\'s by the list tools/link/libnames.txt' + (f', {n4} of them functions of the DirectShow base classes that the linker made one with functions of the game: {", ".join(sorted(plain(n) for n in open_ & MERGED))}' if n4 else '')))
    return not (nowhere or away or two), say

def main():
    import libs as LB
    L = LB.find(); F = WORK / 'frozen'
    if L is None: print('The original libraries are not all here: python3 -I tools/link/libs.py says what is missing.'); return 2
    if not (WORK / 'objs.tsv').exists(): print('There are no objects: python3 -I tools/link/build.py makes them.'); return 2
    objs = [(q[0], Obj(F / q[1])) for q in (l.split('\t') for l in (WORK / 'objs.tsv').read_text().splitlines()[1:]) if q[4] == 'ok']
    missing = LB.take(objs, L)[1]; good, say = look(objs, missing); print(*say, sep='\n'); now = census(objs)[0] - set(missing); was = listed()
    if '--write' in sys.argv and now != was:
        LIST.write_text('# The names of Microsoft\'s libraries that the sources use, as the compiler writes them. Made by tools/link/defined.py --write, which looked each up in the\n# libraries. For whoever does not have these: a name that is neither here nor in the sources is defined nowhere.\n' + ''.join(n + '\n' for n in sorted(now)))
        print(f'tools/link/libnames.txt: {len(was)} names before, {len(now)} now'); was = now
    for n in sorted(now - was): print(f'NOT IN THE LIST: {n}')
    for n in sorted(was - now): print(f'IN THE LIST, but the sources do not ask the libraries for it: {n}')
    print(f'tools/link/libnames.txt: {len(was)} names, ' + ('right' if was == now else 'NOT RIGHT (--write writes it again)'))
    return 0 if good and was == now else 1

if __name__ == '__main__': sys.exit(main())
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
