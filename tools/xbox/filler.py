"""filler.py <xbox/src/file.c> <function> ...: does a function hang on the count of names in front of its file (a tie, docs/open-functions.md)?
Builds the file with 0 to 63 unused declarations in front (`int tie_1(int a, int b);`, five names each, as tools/xbox/match.py --ties does, and one name each)
and prints for every different result how many bytes differ and which counts give it. One line only: the function does not hang on it."""
import sys
if __name__ == '__main__' and len(sys.argv) < 3: sys.exit(__doc__)
import sys; sys.path.insert(0, str(__import__('pathlib').Path(__file__).resolve().parent))
from trial import Case
def ask(src, fn, N=64):
    c = Case(src, fn); out = {}
    for how, line in (('declarations', 'int tie_{i}(int a, int b);'), ('names', 'extern int tie_{i};')):
        res = {}
        for n, r in enumerate(c.build([''.join(line.format(i=i) + ' ' for i in range(n)) + '\n' + c.text for n in range(N)])):
            if r[0] is None: res.setdefault(None, []).append(n)
            else: res.setdefault(c.score(r)[::-1], []).append(n)
        out[how] = res
    return out
if __name__ == '__main__':
    for fn in sys.argv[2:]:
        for how, res in ask(sys.argv[1], fn).items():
            print(f'{fn}, 0 to 63 {how} in front: ' + ('always the same, ' + '%d bytes, far %d' % next(iter(res)) if len(res) == 1 else ''))
            if len(res) > 1:
                for k, v in sorted(res.items()): print(f'    {k[0]} bytes differ (far {k[1]}): with ' + ' '.join(map(str, v)))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
