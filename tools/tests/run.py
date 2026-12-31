"""Runs small programs that show whether a function of our source does what its name and its comment say.

A test is a file tools/tests/<name>.c or .cpp. It includes one source file of the game with #include "../../src/...", gives what that file needs from the
rest of the game (a few lines, written in the test), calls the functions and compares. It has no C library: it begins at `int test(void)` and
returns 0, or the number of the first check that fails, 1 to 200 (CHECK(n, condition) in test.h). Built with the project's compiler, run by wibo.

Usage: python3 -I tools/tests/run.py [name ...]        no name: all of them. Exit status 0: everything passed; 1: not; 2: the compiler or wibo is missing or the wrong one.
What is missing at the link (functions the test does not call) is no error; calling one ends the program."""
import pathlib, re, subprocess, sys, concurrent.futures as cf
R = pathlib.Path(__file__).resolve().parents[2]; T = R / 'tools/tests'; B = R / 'build/tests'
sys.path.append(str(R / 'tools')); from setup import need; need('toolchain', status=2)
BIN = R / 'toolchain/msvc7.0/Bin'; CL, LINK, WIBO = BIN / 'CL.EXE', BIN / 'LINK.EXE', R / 'toolchain/wibo/wibo'

def cl(src, obj): return subprocess.run([WIBO, CL, '/nologo', '/c', '/O2', '/Oi', '/Iinclude', '/Itoolchain/msvc7.0/Include', f'/Fo{obj.relative_to(R)}', str(src.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')

def link(*args): return subprocess.run([WIBO, LINK, '/NOLOGO', '/NODEFAULTLIB', '/INCREMENTAL:NO', '/MACHINE:IX86', *args], cwd=R, capture_output=True, text=True, errors='replace')

def exit_library():
    """An import library for ExitProcess, the one Windows function a test needs: a program that merely returns always ends with 1 under wibo.
    A dummy DLL with that function is linked, and the linker writes the library on the side."""
    lib = B / 'KERNEL32.lib'
    if lib.exists(): return lib
    c, d = B / 'exit.c', B / 'exit.def'; c.write_text('void __stdcall ExitProcess(unsigned int code) {}\n'); d.write_text('LIBRARY KERNEL32\nEXPORTS\n ExitProcess\n')
    cl(c, B / 'exit.obj'); p = link('/DLL', '/NOENTRY', f'/DEF:{d.relative_to(R)}', f'/OUT:{(B / "KERNEL32.dll").relative_to(R)}', f'/IMPLIB:{lib.relative_to(R)}', str((B / 'exit.obj').relative_to(R)))
    (B / 'KERNEL32.dll').unlink(missing_ok=True)
    if not lib.exists(): sys.exit('no import library for ExitProcess:\n' + p.stdout)
    return lib

def run(t):
    """builds and runs one test; gives its name, whether it passed, and what to say about it"""
    text = t.read_text(errors='replace'); what = re.search(r'/\*\s*(.*?)\s*\*/', text, re.S); what = ' '.join(what[1].split()) if what else ''
    obj, exe = B / (t.stem + '.obj'), B / (t.stem + '.exe')
    for f in (obj, exe): f.unlink(missing_ok=True)
    p = cl(t, obj)
    if not obj.exists(): return t.stem, False, 'does not compile:\n' + '\n'.join(l for l in p.stdout.splitlines() if 'error' in l)[:1500]
    p = link('/FORCE', '/SUBSYSTEM:CONSOLE', '/ENTRY:start', f'/OUT:{exe.relative_to(R)}', str(obj.relative_to(R)), str((B / 'KERNEL32.lib').relative_to(R)))
    if not exe.exists(): return t.stem, False, 'does not link:\n' + p.stdout[:1500]
    try: p = subprocess.run([WIBO, exe.relative_to(R)], cwd=R, capture_output=True, text=True, errors='replace', timeout=60)
    except subprocess.TimeoutExpired: return t.stem, False, 'does not end'
    if p.returncode == 0: return t.stem, True, what
    if p.returncode < 0 or p.returncode > 200: return t.stem, False, f'ended with {p.returncode}: probably it called something the test does not give\n{p.stderr[:400]}'
    n = p.returncode; line = next((l.strip() for l in text.splitlines() if re.search(rf'CHECK\(\s*{n}\s*,', l)), '')
    return t.stem, False, f'check {n} fails: {line}'

if __name__ == '__main__':
    B.mkdir(parents=True, exist_ok=True); exit_library()
    have = {x.stem: x for x in sorted(T.iterdir()) if x.suffix in ('.c', '.cpp')}; names = sys.argv[1:] or list(have)
    for n in names:
        if n not in have: sys.exit(f'no test {n}; there are: {", ".join(have)}')
    tests = [have[n] for n in names]
    bad = 0
    with cf.ThreadPoolExecutor(2) as ex:
        for name, ok, say in ex.map(run, tests): bad += not ok; print(('ok    ' if ok else 'FAIL  ') + name + ': ' + say)
    print(f'{len(tests) - bad} of {len(tests)} tests pass'); sys.exit(bool(bad))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
