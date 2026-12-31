"""order.py <xbox/src/file.c> <function> [--text form.c] [-a] : how compiler 7.1 puts the instructions of one function in order (a reading copy of its
own, made by the first run into work/xbox/compiler/order; the real compiler alone proves a match). For each stretch of instructions it prints
  - every instruction in the order BEFORE: number, priority, longest chain behind it, how many wait for it, marks, name, operands, whom it holds up,
  - every step: which it took (unit), and what else could have gone, with its priority and the step from which it can go.
Without -a only the stretches in which the order changes. The rule is 7.0's (docs/how-to-do-a-file.md,
"Two instructions swapped"); what was learned with this tool stands in xbox/README.md ("An instruction a step early or late", "Registers in turn")."""
import sys
if __name__ == '__main__' and len(sys.argv) < 3: sys.exit(__doc__)
import sys, re, struct, subprocess, pathlib, importlib.util
HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent)); sys.path.insert(1, str(HERE.parent.parent))
import trial
R = trial.R
def copy(name):
    """the reading copy's cl.exe (make.py of this folder; its name is also that of the PC's tool, so it is loaded by its place)"""
    m = importlib.util.module_from_spec(importlib.util.spec_from_file_location('xbox_make', HERE / 'make.py')); m.__spec__.loader.exec_module(m); return m.need(name)
_names = []
def opname(op):
    if not _names:
        b = (R / 'toolchain/msvc7.1/Bin/c2.dll').read_bytes(); s = lambda v: b[v - 0x10700000:b.index(b'\0', v - 0x10700000)].decode('latin1')
        _names.extend(s(struct.unpack_from('<I', b, 0x1743a8 + 4 * i)[0]) for i in range(0x249))
    return _names[op] if 0 <= op < len(_names) else f'({op:x})'
def log(case, func, name='order'):
    cl = copy(name)
    t = trial.tmp(); f = t / f'log{case.sfx}'; f.write_text(case.make(func), errors='surrogateescape')
    p = subprocess.run([str(trial.W), cl, '/nologo', '/c', *trial.FLAGS, *case.flags, '/Ixbox/include', f'/I{case.path.parent.relative_to(R)}', '/Itoolchain/msvc7.1/Include', '/Itoolchain/msvc7.0/Include', f'/Fo{t.relative_to(R)}/', str(f.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
    on = False; out = []
    for l in (p.stdout + p.stderr).split('\n'):
        if l.startswith('@F '): on = trial.plain(l[3:].strip()) == case.fn or l[3:].strip().lstrip('_').split('@')[0] == case.fn
        if on and l.startswith('@'): out.append(l)
    return out
def stretches(L):
    """[{nodes: {number: dict}, steps: [(step, busy, [(number, unit)], [(number, priority, from)])]}]"""
    S = []
    for l in L:
        if l.startswith('@g'): S.append(dict(nodes={}, steps=[]))
        elif l.startswith('@n'):
            m = re.match(r'@n (\d+) op (\S+) prio (\S+) height (\d+) after (\d+) marks (\S+) \|(.*?) \|(.*)', l)
            S[-1]['nodes'][int(m[1])] = dict(op=int(m[2], 16) if m[2] != 'ffffffff' else -1, prio=int(m[3], 16), height=int(m[4]), after=int(m[5]), marks=int(m[6], 16),
                                             to=[tuple(int(y, 16 if i == 2 else 10) for i, y in enumerate(x.split(':'))) for x in m[7].split()], text=m[8].strip())
        elif l.startswith('@c'):
            m = re.match(r'@c (\d+) busy (.*?) :(.*?) \|(.*)', l)
            S[-1]['steps'].append((int(m[1]), m[2], [tuple(map(int, x.split('/'))) for x in m[3].split()], [(int(a), int(b, 16), int(c)) for a, b, c in re.findall(r'(\d+)\((\w+),(\d+)\)', m[4])]))
    return S
def show(s):
    for k, n in s['nodes'].items():
        print(f'  #{k:<3} prio {n["prio"]:6x} chain {n["height"]:3} after {n["after"]:2} marks {n["marks"]:2x}  {opname(n["op"]):9} {n["text"]:60} -> ' + ' '.join(f'{a}+{b}' for a, b, c in n['to']))
    for st, busy, took, rest in s['steps']:
        print(f'  step {st:3} busy {busy:12} takes ' + (', '.join(f'#{a} {opname(s["nodes"][a]["op"])} (unit {u})' for a, u in took if a in s['nodes']) or 'nothing') + '   others: ' + ' '.join(f'#{a}({p:x},{c})' for a, p, c in rest if a not in [x[0] for x in took]))
if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if x != '-a']; c = trial.Case(a[0], a[1]); f = pathlib.Path(a[a.index('--text') + 1]).read_text().rstrip('\n') if '--text' in a else c.func
    for i, s in enumerate(stretches(log(c, f))):
        o = [x[0] for st in s['steps'] for x in st[2]]
        if '-a' in sys.argv or o != sorted(o): print(f'stretch {i + 1}: {len(s["nodes"])} instructions'); show(s)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
