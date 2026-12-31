"""exprs.py <xbox/src/file.c> <function> [--text form.c]: compiler 7.1's table of distinct expressions of one function, with the numbers (hexadecimal) that operands.py
shows as `id`, in the order it meets them. tools/compiler/exprs.py says what adds an entry; the table is filled more than once, and the numbers run on."""
import sys
if __name__ == '__main__' and len(sys.argv) < 3: sys.exit(__doc__)
import sys, re, subprocess, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent)); sys.path.insert(1, str(pathlib.Path(__file__).resolve().parent.parent)); sys.path.insert(2, str(pathlib.Path(__file__).resolve().parent.parent.parent))
import trial, order
OPS = {0x24d: '=', 0x252: 'place', 0x263: 'widen', 0x264: 'value', 0x269: 'float set down', 0x278: '+', 0x279: '-', 0x27a: '*', 0x27b: '/', 0x27d: '&', 0x27e: '|', 0x27f: '^', 0x289: '==', 0x28a: '!=',
       0x28b: '<', 0x28c: '>', 0x28d: '<=', 0x28e: '>='}
def table(case, func):
    return [(int(m[1], 16), int(m[2], 16), m[3], m[4].strip()) for m in (re.match(r'@E (\w+) op(\w+) ty(\w+)(.*)', l) for l in order.log(case, func, 'exprs')) if m]
if __name__ == '__main__':
    a = sys.argv[1:]; c = trial.Case(a[0], a[1]); f = pathlib.Path(a[a.index('--text') + 1]).read_text().rstrip('\n') if '--text' in a else c.func
    for n, op, ty, w in table(c, f): print(f'{n:4x} {OPS.get(op, f"op{op:x}"):15} {ty:5} {w}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
