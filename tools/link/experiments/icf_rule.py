"""Linker experiment: which copy of identical functions survives /OPT:ICF (answer: the first ALIVE one in a list of all COMDAT pieces
of the group, in the order read, after that list was sorted with the C runtime's qsort by (number of links, size). qsort is not stable,
so the survivor is neither the first nor the last file's: it follows from the whole list. The checksum the compiler writes plays no part.)
Run from anywhere: python3 -I tools/link/experiments/icf_rule.py    It works in work/link/exp/icf (made if missing) and prints the result.
It compiles files that hold the same small functions under other names (several copies in one file too, with and without links, each
followed by a function of its own that tells the copies apart), links them with LINK.EXE 7.0 /OPT:REF /OPT:ICF, reads from the map which
copy was kept, and compares with the emulation (konami.ms_qsort, the rule in konami.merge_rule). Seen: 150 of 150, and with
three more test series (other bodies, functions reached by tables or by calls, checksums rewritten) 280 of 280 in 30 links.
The rule was read in LINK.EXE (0x448320 the pass, 0x448510 the comparison, 0x485560 the list, 0x4491d0 who is merged into whom) and in
MSVCR70.DLL (qsort at 0x7c00317f). One of the experiments behind the lines marked E in docs/final-link.md."""
import os, sys, subprocess, struct, re, random, bisect, pathlib as _pl
_HERE = _pl.Path(__file__).resolve().parent; R = str(_HERE.parent.parent.parent); _RUN = _HERE.parent.parent.parent / 'work/link/exp/icf'; _RUN.mkdir(parents=True, exist_ok=True); os.chdir(_RUN)
import sys; sys.path.append(str(_HERE.parent.parent)); from setup import need; need('toolchain')
W = R + '/toolchain/wibo/wibo'; B = R + '/toolchain/msvc7.0/Bin'
sys.path.insert(0, R + '/tools/link')
from coff import Obj
from mkobj import write_obj
bodies = ['return a + b;', 'return a - b;', 'return a ^ b;', 'return 0;', '', 'return a + gv1;', 'return h1(a) + b;', 'return h1(a) + h2(b);', 'gv1 = a; gv2 = b; return h2(a);', 'return gv1 + gv2 + gv3 + a;']

def make(nfiles, seed, copies):
    rnd = random.Random(seed); names = []
    for f in range(nfiles):
        t = ['extern int gv1, gv2, gv3; int h1(int); int h2(int);']; order = [(i, c) for i in range(len(bodies)) for c in range(copies)]; rnd.shuffle(order)
        for i, c in order:
            n = f'f{f}_{i}_{c}'; t.append(f'{"void" if bodies[i] == "" else "int"} {n}(int a, int b) {{ {bodies[i]} }}'); names.append(n)
            t.append(f'int g{n}(int a, int b) {{ return a * {rnd.randrange(3, 99999)} + b * {rnd.randrange(3, 999)} + {"gv2" if rnd.random() < .5 else "7"}; }}'); names.append('g' + n)
        open(f'x{f}.c', 'w').write('\n'.join(t) + '\n')
    open('mm.c', 'w').write(''.join(f'int {n}();\n' for n in names) + 'int gv1 = 1, gv2 = 2, gv3 = 3;\n#pragma optimize("", off)\nint h1(int a) { return a * 77; }\nint h2(int a) { return a * 99 + 5; }\n#pragma optimize("", on)\nvoid *roots[] = {' + ','.join(names) + '};\nint entry(void) { return (int)roots[0]; }\n')
    p = subprocess.run([W, B + '/CL.EXE', '/nologo', '/c', '/O2', '/GS', 'mm.c'] + [f'x{f}.c' for f in range(nfiles)], capture_output=True, text=True)
    if p.returncode: sys.exit('the compiler failed: ' + p.stdout[-600:])

def link(objs):
    write_obj('stub.obj', [], [('__fltused', -1, 0x9875, 2)])
    p = subprocess.run([W, B + '/LINK.EXE', '/nologo', '/NODEFAULTLIB', '/ENTRY:entry', '/SUBSYSTEM:WINDOWS', '/BASE:0x400000', '/FIXED', '/OPT:REF', '/OPT:ICF', '/MAP:t.map', '/OUT:t.exe', *objs, 'stub.obj'], capture_output=True, text=True)
    if p.returncode: sys.exit('the linker failed: ' + p.stdout[-600:])
    rows = sorted((int(q[2], 16), q[1][1:]) for q in (l.split() for l in open('t.map').read().splitlines()) if len(q) >= 4 and re.match(r'0001:', q[0]) and q[1].startswith(('_f', '_g')))
    at = {n: a for a, n in rows}; ga = [(a, n) for a, n in rows if n.startswith('g')]; gaa = [a for a, n in ga]
    kept = {a: ga[bisect.bisect_right(gaa, a)][1][1:] for a, n in rows if n.startswith('f') and bisect.bisect_right(gaa, a) < len(ga)}      # the function right behind tells which copy stands there
    return at, kept

def main():
    import konami
    i32 = lambda x: (x & 0xffffffff) - (1 << 32) if x & 0x80000000 else x & 0xffffffff
    ok = tot = first = 0
    for nfiles, seed, copies in ((1, 1, 2), (1, 2, 3), (2, 3, 2), (3, 4, 2), (1, 5, 4), (4, 6, 3), (2, 7, 5), (6, 8, 1), (8, 9, 1), (3, 10, 1), (5, 11, 1), (2, 12, 1), (4, 13, 1), (3, 14, 4), (7, 15, 2)):
        make(nfiles, seed, copies); objs = ['mm.obj'] + [f'x{f}.obj' for f in range(nfiles)]; at, kept = link(objs); E = []
        for on in objs:
            o = Obj(on)
            E += [(len(x.relocs), x.size, x.comdat_sym.name[1:]) for x in o.sections if x.name == '.text' and x.sel and x.comdat_sym]
        A = list(E); konami.ms_qsort(A, lambda x, y: i32(x[0] - y[0]) if x[0] != y[0] else i32(x[1] - y[1])); pos = {e[2]: i for i, e in enumerate(A)}; read = {e[2]: i for i, e in enumerate(E)}
        for i in range(len(bodies)):
            mem = [f'f{f}_{i}_{c}' for f in range(nfiles) for c in range(copies)]
            if len(mem) < 2 or len({at[m] for m in mem}) != 1 or at[mem[0]] not in kept: continue
            tot += 1; ok += min(mem, key=lambda m: pos[m]) == kept[at[mem[0]]]; first += min(mem, key=lambda m: read[m]) == kept[at[mem[0]]]
    print(f'{tot} groups of identical functions merged in 15 links; the emulation names the copy the linker kept in {ok}; "the first one read" would be right in {first}')
    return 0 if ok == tot else 1

if __name__ == '__main__': sys.exit(main())
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
