"""Linker experiment: in what order does LINK.EXE 7.0 write the import tables?
Answers: the directory lists the DLLs in the order of their libraries on the command line; the address table (and the table beside it)
has the DLLs sorted by name, capitals first; the names stand in the order in which the objects first use each import, one DLL's batch
after the other, each DLL's own name behind its first batch; inside one DLL's part of the address table the order is neither of these
(three links below give three orders. Understood since: all imports ever named, sorted with an unstable qsort, docs/final-link.md, "What the linker does").
Also: LIB.EXE /DEF with "f1@4" in the list makes a library that imports the name "f1@4"; a dummy DLL link imports "f1".
Run from anywhere: python3 -I tools/link/experiments/imports.py    It works in work/link/exp/run (made if missing) and prints the result.
One of the experiments behind the lines marked E in docs/final-link.md."""
import os, pathlib as _pl
_HERE = _pl.Path(__file__).resolve().parent; _RUN = _HERE.parent.parent.parent / 'work/link/exp/run'; _RUN.mkdir(parents=True, exist_ok=True); os.chdir(_RUN)
import sys; sys.path.append(str(_HERE.parent.parent)); from setup import need; need('toolchain')
import sys, struct, subprocess
R = str(_HERE.parent.parent.parent); W = R + '/toolchain/wibo/wibo'; B = R + '/toolchain/msvc7.0/Bin'
sys.path.insert(0, R + '/tools/link')
from mkobj import *
u = lambda b, f, o: struct.unpack_from('<' + f, b, o)
def run(*a):
    p = subprocess.run([W, *a], capture_output=True, text=True, errors='replace'); out = (p.stdout + p.stderr).strip()
    if p.returncode: print('   FAILED:', out[:400])
    return p.returncode
def deflib(dll, names):
    open(f'{dll}.def', 'w').write(f'LIBRARY {dll}.dll\nEXPORTS\n' + ''.join(n + '\n' for n in names))
    return run(B + '/LIB.EXE', '/NOLOGO', '/MACHINE:IX86', f'/DEF:{dll}.def', f'/OUT:{dll}.lib')
deflib('aaa', [f'f{i}@4' for i in range(1, 8)]); deflib('Bbb', [f'g{i}@4' for i in range(1, 6)]); deflib('ccc', ['h1@4', 'h2@4'])
def user(name, calls):   # an object whose code calls the imports in this order
    code = b''; rel = []
    for c in calls: rel.append((len(code) + 2, f'__imp__{c}', 6)); code += b'\xff\x15\0\0\0\0'
    write_obj(name + '.obj', [dict(name='.text', flags=TEXT, align=16, data=code + b'\xc3', relocs=rel)], [(f'_{name}', 1, 0, 2)] + [(f'__imp__{c}', 0, 0, 2) for c in calls])
user('m1', ['g2@4', 'f3@4', 'f1@4', 'h2@4']); user('m2', ['f5@4', 'g1@4', 'f2@4']); user('m3', ['f7@4', 'g5@4'])
def show(tag, inputs):
    if os.path.exists(tag + '.exe'): os.remove(tag + '.exe')
    run(B + '/LINK.EXE', '/NOLOGO', '/NODEFAULTLIB', '/ENTRY:m1', '/SUBSYSTEM:WINDOWS', '/BASE:0x400000', '/FIXED', '/OPT:REF', f'/OUT:{tag}.exe', *inputs, '/INCLUDE:_m2', '/INCLUDE:_m3')
    if not os.path.exists(tag + '.exe'): print(tag, 'NO PROGRAM'); return
    b = open(tag + '.exe', 'rb').read(); pe = u(b, 'I', 60)[0]; n = u(b, 'H', pe + 6)[0]; so = pe + 24 + u(b, 'H', pe + 20)[0]
    secs = [u(b, '8s4I', so + 40 * i) for i in range(n)]; off = lambda rva: next(s[4] + rva - s[2] for s in secs if s[2] <= rva < s[2] + max(s[1], s[3]))
    d = u(b, 'II', pe + 24 + 96 + 8)[0]; i = 0; print(tag, ' '.join(inputs))
    while True:
        ilt, ts, fwd, name, iat = u(b, '5I', off(d) + 20 * i)
        if not (ilt or name or iat): break
        fs = []; j = 0
        while True:
            v = u(b, 'I', off(ilt) + 4 * j)[0]
            if not v: break
            fs.append((b[off(v) + 2:].split(b'\0', 1)[0].decode(), v)); j += 1
        print(f'   directory entry {i}: {b[off(name):].split(bytes(1), 1)[0].decode():8} address table at {iat:#x}: {" ".join(f[0] for f in fs)};  names in the order they stand: {" ".join(f[0] for f in sorted(fs, key=lambda f: f[1]))}, then the DLL\'s name at {name:#x}'); i += 1
print('m1 uses g2 f3 f1 h2, m2 uses f5 g1 f2, m3 uses f7 g5 (f: aaa.dll, g: Bbb.dll, h: ccc.dll)')
show('t1', ['m1.obj', 'm2.obj', 'm3.obj', 'aaa.lib', 'Bbb.lib', 'ccc.lib'])
show('t2', ['m1.obj', 'm2.obj', 'm3.obj', 'ccc.lib', 'Bbb.lib', 'aaa.lib'])
show('t3', ['m3.obj', 'm2.obj', 'm1.obj', 'aaa.lib', 'Bbb.lib', 'ccc.lib'])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
