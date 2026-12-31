"""xj.py <file.c|cpp> <function> [-v] [old=new ...]: what the branch optimiser (cross-jumping pass) did in one function. Built with bin_xj."""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys, re, subprocess, pathlib, os
R = pathlib.Path(__file__).resolve().parent.parent.parent; HERE = R / 'work/try'; HERE.mkdir(parents=True, exist_ok=True)
NAMES = None
def run(src, fn, reps=(), bindir='toolchain/patched/bin_xj', keep=None, flags=()):
    p = pathlib.Path(src); text = p.read_text(errors='replace') if '\n' not in str(src) else src
    suffix = p.suffix if '\n' not in str(src) else '.c'
    for a, b in reps:
        assert a in text, a; text = text.replace(a, b, 1)
    c = HERE / f'xj-{os.getpid()}{suffix}'; c.write_text(text); o = c.with_suffix('.obj')
    q = subprocess.run([R / 'toolchain/wibo/wibo', f'{bindir}/CL.EXE', '/nologo', '/c', '/O2', '/GS', *flags, '/Iinclude', '/Itoolchain/msvc7.0/Include', f'/Fo{o.relative_to(R)}', str(c.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
    log = q.stdout + q.stderr
    c.unlink()
    if keep: os.replace(o, keep)
    else: o.unlink(missing_ok=True)
    out = []; on = False
    for l in log.split('\n'):
        if l.startswith('@D 1 ') or l.startswith('@D 0 '): on = l.split()[-1].lstrip('_').split('@')[0] == fn or fn in l.split()[-1]
        if on and l.startswith('@'): out.append(l)
        if not l.startswith('@') and l.strip() and 'error' in l: print(l)
    return out
def pretty(lines):
    for l in lines:
        if l.startswith('@d'):
            l = re.sub(r'\b1\.t\w+<R(\d+)[^>]*>', lambda m: ['?', 'eax', 'ecx', 'edx', 'ebx', 'esp', 'ebp', 'esi', 'edi'][int(m[1])] if int(m[1]) < 9 else 'R' + m[1], l)
            l = re.sub(r'\b1\.t8000<[^>]*>', 'fl', l)
            l = re.sub(r'\b7\.t\w+<#(-?\d+)(:-?\d+)?>', r'\1', l)
            l = re.sub(r'\b4\.t\w+<(\S+?):k3>', r'L\1', l)
            l = re.sub(r'\b([234])\.t\w+<(\S+?):k\d+(\+\d+)?>', r'[\2\3]', l)
            l = re.sub(r'\b1\.t\w+<v\w+ (\S+?):k\d+>', r'st?', l)
        print(l)
if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if not x.startswith('-')]
    reps = [tuple(x.split('=', 1)) for x in a[2:]]
    L = run(a[0], a[1], reps, bindir='toolchain/patched/bin_xjv' if '-V' in sys.argv else 'toolchain/patched/bin_xj')
    if '-v' not in sys.argv and '-V' not in sys.argv: L = [l for l in L if not l.startswith('@d')]
    pretty(L)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
