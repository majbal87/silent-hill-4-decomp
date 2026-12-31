"""il.py: what the compiler's inliner weighs for the calls inside one function (built with the logging copy bin_inl: make.py, inllog.c).
From the shell:  python3 -I tools/compiler/il.py <file.c> <caller>
One line per call it considers, in the order it takes them:
  callee size N        the callee's size in the compiler's own unit; up to 40 it costs nothing of the budget
  budget B             what the caller may still grow by: at the start twice its size, at least 1000; a callee larger than 40 that is
                       larger than what is left stays a call. __forceinline is not counted and not refused.
  cost C / adjusted A  only for functions NOT marked inline: size minus what constant arguments save; A < limit + 5 (14): goes inline.
  weighed W (limit 74) only when A is too large: the cost against how often the call's block runs (often 100000000 = once per call of
                       the caller; a loop multiplies, every `if` divides). W < 74: goes inline. So a call deep inside ifs stays a call.
  pure-call check      last question for a call that would go inline: `in loop` (the call stands in a loop), `callee has call` or
                       `callee has loop`. A function without side effects that has a call or a loop inside is NOT put inline at a call in
                       a loop whose arguments the loop does not change (and not where its result is unused).
The rules were read from C2.DLL (P2\\inline.c: FUN_107715e6, FUN_10771671, FUN_10773f1b); the real compiler alone proves a match."""
import sys, re, subprocess, pathlib, os
R = pathlib.Path(__file__).resolve().parent.parent.parent; D = R / 'work/try'; D.mkdir(parents=True, exist_ok=True)
if not (R / 'toolchain/patched/bin_inl/C2.DLL').exists(): raise SystemExit('toolchain/patched is not there: python3 -I tools/compiler/make.py makes it')

def log(text):
    c = D / f'il-{os.getpid()}.c'; c.write_text(text); o = c.with_suffix('.obj')
    p = subprocess.run([R / 'toolchain/wibo/wibo', 'toolchain/patched/bin_inl/CL.EXE', '/nologo', '/c', '/O2', '/GS', '/Iinclude', '/Itoolchain/msvc7.0/Include',
                        f'/Fo{o.relative_to(R)}', str(c.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
    c.unlink(); o.unlink(missing_ok=True)
    return [l for l in (p.stdout + p.stderr).split('\n') if l.startswith('@')]

def show(lines, caller):
    cur = None
    for l in lines:
        v = l.split()
        if v[0] == '@N':
            cur = v[1].lstrip('_') == caller
            if cur: print(f"{v[2].lstrip('_')}: {v[3]} flags {v[4][5:]} budget {v[7][6:]}" + ('  (__forceinline)' if int(v[4][5:], 16) & 0x2000 else '  (marked inline)' if int(v[4][5:], 16) & 0x80 else ''))
        elif cur and v[0] == '@T': print(f"    cost {v[2][4:]} adjusted {v[3][8:]} (callers {v[4][7:]}; goes inline below {int(v[6][5:]) + 5})")
        elif cur and v[0] == '@W': print(f"    weighed {v[1][7:]} against limit {v[2][5:]} (cost {v[3][4:]}, often {v[4][5:]})")
        elif cur and v[0] == '@P' and len(v) > 4:
            site = int(re.search(r'site18=(\w+)', l)[1], 16); s4c = int(re.search(r'sum4c=(\w+)', l)[1], 16); sc = re.search(r'sumc=(\w+)', l)[1]
            print(f"    pure-call check: {'in loop' if site & 4 else 'not in a loop'}, {'callee has loop' if s4c & 4 else 'no loop'}, {'callee has call' if sc != '0' else 'no call'}, result {'used' if 'result1' in l else 'unused'}")
        elif cur and v[0] == '@C': print('    -> second check reached (it goes inline unless a later test refuses)')

if __name__ == '__main__':
    if len(sys.argv) < 3: sys.exit(__doc__)
    show(log((R / sys.argv[1]).read_text()), sys.argv[2])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
