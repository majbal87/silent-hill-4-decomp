"""joins.py <xbox/src/file.c> <function> [--text form.c] [-a] : which equal ends of branches compiler 7.1 joins in one function (a reading copy of its own,
made by the first run into work/xbox/compiler/joins; the real compiler alone proves a match). Prints the labels with the jumps that lead to each, as they
stand before the last pass over the branches, and what that pass joins. Of two equal ends the one stays whose jump is the first of its label's list
(docs/how-to-do-a-file.md, "Tests, branches and returns"). -a: every instruction, before and after."""
import sys
if __name__ == '__main__' and len(sys.argv) < 3: sys.exit(__doc__)
import sys, re, pathlib
HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE)); sys.path.insert(1, str(HERE.parent)); sys.path.insert(2, str(HERE.parent.parent))
import trial, order
REG = ['?', 'eax', 'ecx', 'edx', 'ebx', 'esp', 'ebp', 'esi', 'edi']
def pretty(l):
    l = re.sub(r'\bop([0-9a-f]+)\b', lambda m: order.opname(int(m[1], 16)), l); return re.sub(r'\bR(\d+)\b', lambda m: REG[int(m[1])] if int(m[1]) < 9 else m[0], l)
if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if x != '-a']; c = trial.Case(a[0], a[1]); f = pathlib.Path(a[a.index('--text') + 1]).read_text().rstrip('\n') if '--text' in a else c.func
    L = order.log(c, f, 'joins'); at = [i for i, l in enumerate(L) if l.startswith('@D 12')]
    if not at: sys.exit('the compiler did not go through the branches of this function')
    L = L[at[-1]:]; line = {}
    for l in L:
        m = re.match(r'@d (\w+) line(\d+) k(\w+) op\w+(.*)', l)
        if m: line[m[1]] = int(m[2])
    where = lambda x: f'{x} (line {line.get(x, 0)})'
    for l in L:
        if '-a' in sys.argv: print(pretty(l)); continue
        m = re.match(r'@d (\w+) line\d+ k1b op\w+ LABEL (\S+) from(.*)', l)
        if m: print(f'label {m[2]} at {m[1]}: jumps, the newest first: ' + ', '.join(where(x) for x in m[3].split()))
        if l.startswith('@X two'): x, y, z = re.findall(r'\b[0-9a-f]{4,6}\b', l); print(f'joined: the jumps {where(x)} and {where(y)} to the label at {z}')
        elif l.startswith('@X'): print(pretty(l[3:]))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
