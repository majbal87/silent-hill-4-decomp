"""registers.py <xbox/src/file.c> <function> [--text form.c] [-b] [-a] [-r N] [--raw]: which register compiler 7.1 gives to what in one function, and why.
Prints for each round the values (v1, v2 ...: variables, temporaries, constants used more than once) in the order they are served, each with its priority, the registers that were
free, the one it got, and what each block b0, b1 ... gave to the priority. -b also prints each block: its instructions, N (how many different values it mentions), W (its weight:
2 to the power of the loop depth), what it mentions and what only lives through it. -a every value there is, -r N only round N, --raw the lines of reg71.c (its head says what each is).
The rule (the same as 7.0's; tools/compiler/rl.py and docs/how-to-do-a-file.md, "Registers"): priority = sum over the blocks of mentions * N * W, less N * W for each block it lives
through without a mention. What 7.1 adds: xbox/README.md, "Registers".
To compare two wordings: write the function's text into a file and hand it over with --text; the difference of two priorities says how many points are missing.
It builds with a reading copy of the compiler (made at the first use in work/xbox/compiler/reg; make.py's list REG, reg71.c). It only reads along: the judge alone proves a match."""
import sys
if __name__ == '__main__' and len([x for x in sys.argv[1:] if not x.startswith('-')]) < 2: sys.exit(__doc__)
import subprocess, pathlib, struct
HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent)); sys.path.insert(1, str(HERE.parent.parent)); sys.path.insert(2, str(HERE.parent.parent / 'compiler'))
import trial, rl
R = trial.R; COPY = R / 'work/xbox/compiler/reg'
def ready(copy, src, hooks):
    """makes a reading copy of the compiler if there is none, or if what it is made from is newer"""
    s = max((HERE / n).stat().st_mtime for n in (src, 'make.py'))
    if (copy / 'c2.dll').exists() and (copy / 'c2.dll').stat().st_mtime > s: return
    import importlib.util
    sp = importlib.util.spec_from_file_location('xmake', HERE / 'make.py'); m = importlib.util.module_from_spec(sp); sp.loader.exec_module(m); m.make(getattr(m, hooks), src, copy)
def names():
    b = (R / 'toolchain/msvc7.1/Bin/c2.dll').read_bytes(); L = []
    while 1:
        o = struct.unpack_from('<I', b, 0x1743a8 + 4 * len(L))[0] - 0x10700000
        t = b[o:o + 24].split(b'\0')[0] if 0x1000 <= o < len(b) else b''
        if not (t and len(t) < 24 and all(32 <= c < 127 for c in t)): return L
        L.append(t.decode())
def log(case, func, copy=COPY, src='reg71.c', hooks='REG', head='@F '):
    """what a reading copy prints for the file with this wording of the function, only the function's own lines"""
    ready(copy, src, hooks); t = trial.tmp(); f = t / f'log{case.sfx}'; f.write_text(case.make(func), errors='surrogateescape')
    p = subprocess.run([str(trial.W), str((copy / 'cl.exe').relative_to(R)), '/nologo', '/c', *trial.FLAGS, *case.flags, '/Ixbox/include', f'/I{case.path.parent.relative_to(R)}', '/Itoolchain/msvc7.1/Include', '/Itoolchain/msvc7.0/Include', f'/Fo{t.relative_to(R)}/', str(f.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
    on = False; out = []
    for l in (p.stdout + p.stderr).split('\n'):
        if l.startswith(head): v = l.split()[-1]; on = trial.plain(v) == case.fn or v.lstrip('_').split('@')[0] == case.fn
        if on and l.startswith('@'): out.append(l)
    return out
if __name__ == '__main__':
    a = sys.argv[1:]; c = trial.Case(a[0], a[1]); f = pathlib.Path(a[a.index('--text') + 1]).read_text().rstrip('\n') if '--text' in a else c.func
    L = log(c, f); rl._names = names(); N = {}
    if '--raw' in a: print('\n'.join(L)); sys.exit()
    for l in L:
        if l.startswith('@N'): N[l.split()[1][2:]] = l.split(None, 2)[2]
    fn = rl.parse('\n'.join(l for l in L if not l.startswith('@N')))
    print('names:', ' '.join(f'v{k}={v}' for k, v in N.items()))
    if fn: rl.show(fn[0], blocks='-b' in a, only=int(a[a.index('-r') + 1]) if '-r' in a else None)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
