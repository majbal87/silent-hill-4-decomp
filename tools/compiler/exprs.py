"""exprs.py <file.c> <function> [old=new ...]: the compiler's table of distinct expressions of one function, in the order it meets them (bin_expr).
Why look: when the two halves of a float sum or product stand the other way round than in the game and one of them goes through a pointer.
The two sides are ordered by a number of 16 bits, the larger first (tools/compiler/operands.py shows it). For a value read at [p + offset] it is
8 + offset + 256 * number(p), so only the last bits of number(p) are left in it: if p is a variable, number(p) mod 8 decides; if p is an
address the compiler keeps (`v + 8`, made once and used again), its place in THIS table mod 4 decides. The last column here is that remainder.
So ask: which remainder does the game need, and what stands in front of the entry that the source has or lacks? One entry each:
  a sum, product or comparison, an address, a read (two entries: the place and the value), a float put into a variable, and a float expression
  in brackets (both "float set down"; brackets round whole numbers count nothing). The same expression written again counts once. Code under `if (0)` and constants count nothing.
Example, and how it was found: docs/solved-functions.md, AdjustMoveVector_EscapeFromObstacles."""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys, re, subprocess, pathlib, os
R = pathlib.Path(__file__).resolve().parent.parent.parent; HERE = R / 'work/try'; HERE.mkdir(parents=True, exist_ok=True)
OPS = {0x24d: '=', 0x250: 'place', 0x261: 'widen', 0x262: 'value', 0x267: 'float set down', 0x276: '+', 0x277: '-', 0x278: '*', 0x279: '/', 0x27b: '&', 0x27c: '|', 0x27d: '^', 0x287: '==', 0x288: '!=',
       0x289: '<', 0x28a: '>', 0x28b: '<=', 0x28c: '>='}
def log(copy, src, reps=(), flags=()):
    """what a reading copy of the compiler prints for a file"""
    p = pathlib.Path(src).resolve(); text = p.read_text(errors='surrogateescape')
    for a, b in reps:
        assert a in text, a; text = text.replace(a, b, 1)
    m = re.search(r'^// FLAGS (.*)', text, re.M)
    c = HERE / f'ex-{os.getpid()}{p.suffix}'; c.write_text(text, errors='surrogateescape'); o = c.with_suffix('.obj')
    q = subprocess.run([R / 'toolchain/wibo/wibo', f'toolchain/patched/{copy}/CL.EXE', '/nologo', '/c', '/O2', '/GS', *(m[1].split() if m else []), *flags, '/Iinclude', '/I' + str(p.parent), '/Itoolchain/msvc7.0/Include',
                        f'/Fo{o.relative_to(R)}', str(c.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
    c.unlink(); o.unlink(missing_ok=True); out = (q.stdout + q.stderr).split('\n')
    for l in out:
        if ' error ' in l: print(l)
    return out
def table(src, fn, reps=()):
    on = False; T = []
    for l in log('bin_expr', src, reps):
        if l.startswith('@F '): on = l.split()[1].lstrip('_').split('@')[0] == fn
        elif on and l.startswith('@E '):
            m = re.match(r'@E (\d+) op(\w+) ty(\w)\w*(.*)', l); T.append((int(m[1]), OPS.get(int(m[2], 16), 'op' + m[2]), 'float' if m[3] == '4' else '', m[4].strip()))
    return T
if __name__ == '__main__':
    T = table(sys.argv[1], sys.argv[2], [tuple(x.split('=', 1)) for x in sys.argv[3:]])
    for n, op, ty, a in T: print(f'e{n:<4d} {op:20s} {ty:6s} {a:60s} mod 4: {n % 4}')
    if not T: print('no such function in the file, or it is put inline everywhere')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
