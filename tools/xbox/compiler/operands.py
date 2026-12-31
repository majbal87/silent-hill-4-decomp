"""operands.py <xbox/src/file.c> <function> [-a] [--text form.c]: how compiler 7.1 sorts the operands of + * & | ^ == != in one function (reading copy, make.py).
The rule is the one of 7.0 (docs/how-to-do-a-file.md, "Floats"): each operand has a key, the larger goes first, equal ones keep their order. Seen in the
copy's lines: key = level << 24 | size << 16 | 16 bits; a variable has 32 * its number, in C2.DLL 13.10.3077 as in 13.00.9466; the sort is at 0x1075cd0c.
The operands stand from the last to the first as the instructions take them. One line for each operation that the compiler sorted: as it first met it -> as it last left it.
-a: also those that it left as they were. id: the variable's number (hexadecimal), + n base: a read at [base + n]."""
import sys
if __name__ == '__main__' and len(sys.argv) < 3: sys.exit(__doc__)
import sys, re, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent)); sys.path.insert(1, str(pathlib.Path(__file__).resolve().parent.parent)); sys.path.insert(2, str(pathlib.Path(__file__).resolve().parent.parent.parent))
import trial
from frame import log
OPS = {0x278: '+', 0x27a: '*', 0x27d: '&', 0x27e: '|', 0x27f: '^', 0x289: '==', 0x28a: '!='}      # two more than in 7.0
def sorts(L):
    N = {}
    for l in L:
        m = re.match(r'@S op(\w+) n(\w+) (before|after):(.*)', l)
        if m: t = ' , '.join(re.sub(r'k\d+ key (\w+)', r'\1', x) for x in re.findall(r'\[([^\]]*)\]', m[4])); e = N.setdefault((m[2], m[1], tuple(sorted(t.split(' , ')))), [int(m[1], 16), t, t]); e[2] = t
    return list(N.values())
if __name__ == '__main__':
    a = sys.argv[1:]; c = trial.Case(a[0], a[1]); f = pathlib.Path(a[a.index('--text') + 1]).read_text().rstrip('\n') if '--text' in a else c.func
    for op, x, y in sorts(log(c, f)):
        if x != y or '-a' in a: print(f'{OPS.get(op, hex(op)):4} {x}' + (f'   ->   {y}' if x != y else ''))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
