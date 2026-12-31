"""operands.py <file.c> <function> [old=new ...]: how the compiler sorts the operands of + * & | ^ == != in one function (bin_ord).
One line per sort: operator, then the operands in the order written (as the compiler read them) and in the order after sorting.
key = level<<24 | size<<16 | hash: sorted by falling key, equal keys keep their order."""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys, re, subprocess, pathlib, os
R = pathlib.Path(__file__).resolve().parent.parent.parent; HERE = R / 'work/try'; HERE.mkdir(parents=True, exist_ok=True)
OPS = {0x276: '+', 0x278: '*', 0x27b: '&', 0x27c: '|', 0x27d: '^', 0x287: '==', 0x288: '!='}
def run(src, fn, reps=(), flags=()):
    p = pathlib.Path(src); text = p.read_text(errors='replace')
    for a, b in reps:
        assert a in text, a; text = text.replace(a, b, 1)
    c = HERE / f'ord-{os.getpid()}{p.suffix}'; c.write_text(text); o = c.with_suffix('.obj')
    q = subprocess.run([R / 'toolchain/wibo/wibo', 'toolchain/patched/bin_ord/CL.EXE', '/nologo', '/c', '/O2', '/GS', *flags, '/Iinclude', '/Itoolchain/msvc7.0/Include', f'/Fo{o.relative_to(R)}', str(c.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
    c.unlink(); o.unlink(missing_ok=True)
    out = []; on = False
    for l in (q.stdout + q.stderr).split('\n'):
        if l.startswith('@F '): on = l.split()[1].lstrip('_').split('@')[0] == fn
        elif on and l.startswith('@S'): out.append(l)
        elif 'error' in l: print(l)
    return out
def show(lines, all=False):
    N = {}
    for l in lines:
        m = re.match(r'@S op(\w+) n(\w+)\s+(before|after):(.*)', l); op = OPS.get(int(m[1], 16), m[1])
        items = re.findall(r'\[k(\d+) key (\w+)([^\]]*)\]', m[4])
        txt = ' , '.join(f"{k[1]}" + (f"({k[2].strip()})" if k[2].strip() else '') for k in items)
        e = N.setdefault(m[2], [op, txt, txt]); e[0] = op; e[2] = txt
    for op, first, last in N.values():
        if first != last: print(f'{op:2}  {first}   ->   {last}')
        elif all: print(f'{op:2}  {last}   (as built)')
if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if not x.startswith('-')]
    show(run(a[0], a[1], [tuple(x.split('=', 1)) for x in a[2:]]), '-a' in sys.argv)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
