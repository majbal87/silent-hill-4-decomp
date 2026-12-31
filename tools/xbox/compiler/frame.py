"""frame.py <xbox/src/file.c> <function> [--text form.c] : how compiler 7.1 lays out the stack frame of one function (reading copy, make.py), and the rule
it follows, read from its C2.DLL (13.10.3077, 0x10790c80 to 0x10790f31, 0x107ae0c4, 0x107ae9c2):
1. Every local, spilled register and temporary has a size and a count of mentions in the instructions (how the block is nested does not count). In a list
   that is ordered by size, smaller first, and among equal sizes by count, larger first, each takes the first place whose holders are never alive
   with it and whose size is at most twice its own; the count of a place is the sum of its holders'.
2. A frame of up to 0x80 bytes stays in that order.
3. A larger one is sorted, so that the places used most lie where one byte of address is enough: by count * 1000 / size, larger first. The sort is a plain
   quicksort (the middle one is the pivot), so places that are EQUAL come out in an order that depends on how many places there are and where they stood.
4. A place where a parameter came in is in the list too and may be taken by others; it is not part of the frame and stands in front ("parameter").
Each line: place, size, count, count * 1000 / size, who lives there (its own count)."""
import sys
if __name__ == '__main__' and len(sys.argv) < 3: sys.exit(__doc__)
import sys, re, subprocess, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent)); sys.path.insert(1, str(pathlib.Path(__file__).resolve().parent.parent.parent))
import trial
R = trial.R; COPY = 'toolchain/patched/xbox_log/cl.exe'
def log(case, func):
    """what the reading copy prints for the file with this wording of the function, only the function's own lines"""
    if not (R / COPY).exists(): sys.exit('first: python3 -I tools/xbox/compiler/make.py')
    t = trial.tmp(); f = t / f'log{case.sfx}'; f.write_text(case.make(func), errors='surrogateescape')
    p = subprocess.run([str(trial.W), COPY, '/nologo', '/c', *trial.FLAGS, *case.flags, '/Ixbox/include', f'/I{case.path.parent.relative_to(R)}', '/Itoolchain/msvc7.1/Include', '/Itoolchain/msvc7.0/Include', f'/Fo{t.relative_to(R)}/', str(f.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
    on = False; out = []
    for l in (p.stdout + p.stderr).split('\n'):
        if l.startswith('@F '): on = trial.plain(l[3:].strip()) == case.fn or l[3:].strip().lstrip('_').split('@')[0] == case.fn
        elif on and l.startswith('@'): out.append(l)
    return out
def order(P):
    """the compiler's quicksort on [(count, size, ...)]"""
    v = list(P); r = lambda x: (x[3], x[0] * 1000 // x[1])
    def go(a, b):
        while a < b:
            m = (a + b) // 2; v[a], v[m] = v[m], v[a]; last = a
            for i in range(a + 1, b + 1):
                if r(v[a]) < r(v[i]): last += 1; v[last], v[i] = v[i], v[last]
            v[a], v[last] = v[last], v[a]; go(a, last - 1); a = last + 1
    go(0, len(v) - 1); return v
def places(L):
    """(frame, before, after): lists of (count, size, names)"""
    B = []; A = []; T = None; frame = 0
    for l in L:
        if l.startswith('@P'): T = B if 'before' in l else A; T.clear(); frame = int(l.split()[-1]) if 'before' in l else frame
        elif l.startswith('@p'): m = re.match(r'@p size (\d+) refs (-?\d+) flag (\d)(.*)', l); T.append((int(m[2]), int(m[1]), m[4].strip(), int(m[3])))
    return frame, B, A or B
if __name__ == '__main__':
    a = sys.argv[1:]; c = trial.Case(a[0], a[1]); f = pathlib.Path(a[a.index('--text') + 1]).read_text().rstrip('\n') if '--text' in a else c.func
    n, B, A = places(log(c, f)); print(f'{a[1]}: frame {n:#x}, {len(B)} places' + (', not sorted' if n <= 0x80 else '')); at = 0
    for k, s, w, p in sorted(A, key=lambda x: -x[3]):
        print(('  parameter' if p else f'  S+{at:#04x}   ') + f' size {s:3} count {k:3}  {k * 1000 // s:5}  {w}' + ('' if n <= 0x80 else f'   (was number {B.index((k, s, w, p)) + 1})')); at += 0 if p else (s + 3) & ~3
    if n > 0x80 and [x[:2] for x in order(B)] != [x[:2] for x in A]: print('the rule above does not give this order')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
