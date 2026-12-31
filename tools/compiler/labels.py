"""labels.py <file.c> <function> [old=new ...]: the labels of a function and the jumps that lead to each, stage by stage (bin_il); a stage is printed only when something changed.
Why look: of equal ends that jump to the same label the compiler keeps ONE, and which one is decided by the order in this list (docs/how-to-do-a-file.md, "Tests, branches
and returns"). `99<-44,23` reads: at instruction 99 a label, reached from the jumps at 44 and 23; the first one named keeps its code when the final pass compares them.
The numbers are places in the compiler's own list of instructions and move from stage to stage; `-a` shows every stage. The last line is what the final pass gets."""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys, re, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent)); import stages
def labels(lines):
    at = {l.split()[1]: i for i, l in enumerate(lines)}; out = []
    for l in lines:
        if ' LABEL ' not in l: continue
        refs = re.search(r'refs:(.*)', l)[1].split(); out.append(f"{at[l.split()[1]]}<-" + ','.join(str(at.get(r, '?')) for r in refs))
    return out
if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if not x.startswith('-')]; last = None
    for tag, lines in stages.run(a[0], a[1], [tuple(x.split('=', 1)) for x in a[2:]]):
        now = [x.split('<-')[1].count(',') for x in labels(lines)], [re.sub(r'\d+', '', x) for x in labels(lines)]
        order = [[p > q for p, q in zip(v, v[1:])] for v in ([int(n) for n in re.findall(r'\d+', x.split('<-')[1])] for x in labels(lines))]
        if (now, order) != last or '-a' in sys.argv: print(f'stage {tag:#04x}, {len(lines)} instructions:', '  '.join(labels(lines)))
        last = (now, order)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
