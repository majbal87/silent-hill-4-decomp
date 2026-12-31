"""stages.py <file.c> <function> [old=new ...] [-a]: the IL of one function at the stage borders of the compiler's back end (bin_il); prints a stage only when it differs from the one before."""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys, re, subprocess, pathlib, os
R = pathlib.Path(__file__).resolve().parent.parent.parent; HERE = R / 'work/try'; HERE.mkdir(parents=True, exist_ok=True)
OPS = {0x249: 'ASSIGN', 0x276: 'ADD', 0x278: 'MUL', 0x272: 'RET', 0x290: 'GOTO', 0x2c1: 'label', 0x277: 'SUB', 0x279: 'DIV'}
REG = ['?', 'eax', 'ecx', 'edx', 'ebx', 'esp', 'ebp', 'esi', 'edi']
def run(src, fn, reps=(), flags=()):
    p = pathlib.Path(src); text = p.read_text(errors='replace')
    for a, b in reps:
        assert a in text, a; text = text.replace(a, b, 1)
    c = HERE / f'st-{os.getpid()}{p.suffix}'; c.write_text(text); o = c.with_suffix('.obj')
    q = subprocess.run([R / 'toolchain/wibo/wibo', 'toolchain/patched/bin_il/CL.EXE', '/nologo', '/c', '/O2', '/GS', *flags, '/Iinclude', '/Itoolchain/msvc7.0/Include', f'/Fo{o.relative_to(R)}', str(c.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
    c.unlink(); o.unlink(missing_ok=True)
    stages = []; on = False
    for l in (q.stdout + q.stderr).split('\n'):
        if l.startswith('@D '):
            v = l.split(); on = v[-1].lstrip('_').split('@')[0] == fn
            if on: stages.append((int(v[1], 16), []))
        elif on and l.startswith('@d'): stages[-1][1].append(l)
        elif 'error' in l: print(l)
    return stages
def pretty(l, syms):
    def name(s):
        if s not in syms: syms[s] = f's{len(syms)}'
        return syms[s]
    v = l.split(None, 4); op = v[4] if len(v) > 4 else ''
    op = re.sub(r'^op([0-9a-f]+)', lambda m: OPS.get(int(m[1], 16), 'op' + m[1]), op)
    op = re.sub(r'\b1\.t(\w+)<R(\d+)[^>]*>', lambda m: REG[int(m[2])] if int(m[2]) < 9 else 'R' + m[2], op)
    op = re.sub(r'\b1\.t8000<[^>]*>', 'fl', op)
    op = re.sub(r'\b7\.t\w+<#(-?\d+)(:-?\d+)?>', r'#\1', op)
    op = re.sub(r'\b4\.t\w+<(\S+?):k3>', r'L\1', op)
    op = re.sub(r'\b1\.t(\w+)<v\w+ (\S+?):k\d+>', lambda m: 't' + name(m[2])[1:] if m[2].startswith('$') else m[2], op)
    op = re.sub(r'\b2\.t(\w+)<(\S+?):k\d+(\+\d+)?>', lambda m: (name(m[2]) if m[2].startswith('$') else m[2]) + (m[3] or ''), op)
    return f'{v[2]} {op}'
if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if not x.startswith('-')]
    S = run(a[0], a[1], [tuple(x.split('=', 1)) for x in a[2:]]); prev = None; syms = {}
    for tag, lines in S:
        body = [pretty(l, syms) for l in lines if ' k0d ' in l or ' k12 ' in l or ' k1b ' in l or ' k0f ' in l or ' k10 ' in l or ' k14 ' in l]
        if body != prev or '-a' in sys.argv:
            print(f'--- stage {tag:#x}'); print('\n'.join('   ' + b for b in body))
        prev = body
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
