"""stages.py <xbox/src/file.c> <function> [--text form.c] [-a] [-o]: what compiler 7.1 makes of one function, step by step: its own instructions in front of each step
of its back end. A step is printed when something differs from the one before (-a: every one); -o: one file for each step in work/xbox/compiler/stages, to compare two wordings
with diff. It builds with a reading copy of the compiler (made at the first use in work/xbox/compiler/il; make.py's list IL, il71.c); tools/compiler/stages.py is the PC's."""
import sys
if __name__ == '__main__' and len([x for x in sys.argv[1:] if not x.startswith('-')]) < 2: sys.exit(__doc__)
import pathlib, re, importlib.util
HERE = pathlib.Path(__file__).resolve().parent; sys.path.insert(0, str(HERE))
import registers as g, trial
sp = importlib.util.spec_from_file_location('pcstages', HERE.parent.parent / 'compiler/stages.py'); S = importlib.util.module_from_spec(sp); sp.loader.exec_module(S)
S.OPS = {0x263: 'SET', 0x278: 'ADD', 0x279: 'SUB', 0x27c: 'SHL', 0x27d: 'AND', 0x27e: 'OR', 0x283: 'SHR', 0x288: 'CMP', 0x291: 'JCC', 0x292: 'JMP', 0x2c3: 'label', 0x274: 'RET', 0x290: 'CALL', 0x260: 'ARG'}
COPY = g.R / 'work/xbox/compiler/il'
def stages(case, func):
    out = []; syms = {}
    for l in g.log(case, func, COPY, 'il71.c', 'IL', '@D '):
        if l.startswith('@D'): out.append((int(l.split()[1], 16), []))
        elif re.search(r' k(0d|12|1b|0f|10|14) ', l): out[-1][1].append(S.pretty(l, syms))
    return out
if __name__ == '__main__':
    a = sys.argv[1:]; c = trial.Case(a[0], a[1]); f = pathlib.Path(a[a.index('--text') + 1]).read_text().rstrip('\n') if '--text' in a else c.func; prev = None
    d = g.R / 'work/xbox/compiler/stages'
    if '-o' in a: d.mkdir(parents=True, exist_ok=True); [x.unlink() for x in d.iterdir()]
    for n, (tag, L) in enumerate(stages(c, f)):
        if '-o' in a: (d / f'{n:02}-{tag:02x}.txt').write_text('\n'.join(L) + '\n'); continue
        if L != prev or '-a' in a: print(f'--- step {tag:#x}'); print('\n'.join('   ' + x for x in L))
        prev = L
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
