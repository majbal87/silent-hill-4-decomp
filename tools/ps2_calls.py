"""The prototype's calls of a function, in code order: settles the name of a function the PC calls at the same place.
Usage: python3 -I tools/ps2_calls.py <function> ..."""
import sys, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('work/ps2/elf-symbols.txt', 'work/ps2/refs.tsv')
R = pathlib.Path(__file__).resolve().parent.parent; N = {}
if len(sys.argv) < 2: sys.exit(__doc__)
for l in open(R / 'work/ps2/elf-symbols.txt', errors='replace'):
    p = l.split()
    if len(p) >= 4 and p[1] == '2': N.setdefault(int(p[0], 16), p[-1])
A = {n: a for a, n in N.items()}
for fn in sys.argv[1:]:
    for l in open(R / 'work/ps2/refs.tsv'):
        p = l.rstrip('\n').split('\t')
        if int(p[0], 16) == A.get(fn): print(fn + ':', ' '.join(N.get(int(x[2:], 16), x) for x in p[1:] if x.startswith('c:')))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
