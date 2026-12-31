"""Linker experiment: order of functions, constants, variables with and without values for two objects in both orders; merging of identical functions; padding (answer: see docs/final-link.md, "What the linker does").
Run from anywhere: python3 -I tools/link/experiments/order.py    It works in work/link/exp/run (made if missing) and prints the result.
One of the experiments behind the lines marked E in docs/final-link.md."""
import os, pathlib as _pl
_HERE = _pl.Path(__file__).resolve().parent; _RUN = _HERE.parent.parent.parent / 'work/link/exp/run'; _RUN.mkdir(parents=True, exist_ok=True); os.chdir(_RUN)
import sys; sys.path.append(str(_HERE.parent.parent)); from setup import need; need('toolchain')
import subprocess, sys, re
R = str(_HERE.parent.parent.parent); W = R + '/toolchain/wibo/wibo'; B = R + '/toolchain/msvc7.0/Bin'
sys.path.insert(0, R + '/tools/link')
from mkobj import write_obj
A = 'int a_init1 = 0x11111111;\nchar a_ch = 1;\nint a_zero = 0;\nint a_common;\nint shared_common[3];\nstatic int a_sbss1;\nstatic int a_sbss2[5];\nstatic int a_sinit = 0x22222222;\nconst int a_const = 0x33333333;\ndouble a_dbl = 1.5;\nstatic const char *a_tab[] = { "a_tab_one", "shared_str" };\nvoid a_empty(void) {}\nint a_ret0(void) { return 0; }\nint a_same(int x) { return x * 3 + 1; }\n#pragma optimize("", off)\nint a_noopt(int x) { return x + 1; }\n#pragma optimize("", on)\nint a_unused(int x) { return x * 7 + "a_unused_str"[x]; }\nfloat a_fl1(float x) { return x * 2.5f + 100.0f; }\nconst char *a_str1(void) { return "a_first"; }\nconst char *a_str2(void) { return "shared_str"; }\nint a_use(int x) { a_sbss1 += x; a_sbss2[2]++; a_common++; shared_common[1]++; return a_sbss1 + a_sinit + a_const + a_zero + a_ch + (int)a_dbl + a_tab[x][0]; }\nfloat a_fl2(float x) { return x * 7.25f + 0.0f; }\n'
Bc = 'int b_init1 = 0x44444444;\nint b_zero = 0;\nint b_common;\nchar b_common_small;\nint b_common_big[10];\nint shared_common[3];\nstatic int b_sbss;\nstatic char b_sbss_small;\nconst int b_const = 0x55555555;\n__declspec(align(16)) int b_al16 = 0x66666666;\nvoid b_empty(void) {}\nint b_ret0(void) { return 0; }\nint b_same(int x) { return x * 3 + 1; }\nfloat b_fl1(float x) { return x * 7.25f + 2.5f; }\nfloat b_fl0(float x) { return x * 9.5f + 0.0f; }\nconst char *b_str1(void) { return "shared_str"; }\nconst char *b_str2(void) { return "b_only"; }\nconst char *b_str3(void) { return "a_unused_str"; }\nint b_use(int x) { b_sbss += x; b_sbss_small++; b_common++; b_common_small++; b_common_big[3]++; shared_common[2]++; return b_sbss + b_const + b_zero + b_al16; }\n'
Mc = 'extern void a_empty(void); extern int a_ret0(void); extern int a_same(int); extern int a_noopt(int); extern float a_fl1(float); extern const char *a_str1(void); extern const char *a_str2(void); extern int a_use(int); extern float a_fl2(float);\nextern void b_empty(void); extern int b_ret0(void); extern int b_same(int); extern float b_fl1(float); extern float b_fl0(float); extern const char *b_str1(void); extern const char *b_str2(void); extern const char *b_str3(void); extern int b_use(int);\nextern int a_init1, b_init1;\nvoid *roots[] = { a_empty, a_ret0, a_same, a_noopt, a_fl1, a_str1, a_str2, a_use, a_fl2, b_empty, b_ret0, b_same, b_fl1, b_fl0, b_str1, b_str2, b_str3, b_use, &a_init1, &b_init1 };\nint entry(void) { return (int)roots[0]; }\n'
for n, t in (('a', A), ('b', Bc), ('m', Mc)): open(n + '.c', 'w').write(t)
subprocess.run([W, B + '/CL.EXE', '/nologo', '/c', '/O2', '/GS', 'a.c', 'b.c', 'm.c'], capture_output=True)
write_obj('stub.obj', [], [('__fltused', -1, 0x9875, 2), ('__ftol2', -1, 0x500000, 2)])
for order in (['a.obj', 'b.obj', 'm.obj'], ['m.obj', 'b.obj', 'a.obj']):
    subprocess.run([W, B + '/LINK.EXE', '/nologo', '/NODEFAULTLIB', '/ENTRY:entry', '/SUBSYSTEM:WINDOWS', '/BASE:0x400000', '/FIXED', '/OPT:REF', '/OPT:ICF', '/MAP:t.map', '/OUT:t.exe', *order, 'stub.obj'], capture_output=True)
    print('== order', *order)
    for l in open('t.map').read().splitlines():
        q = l.split()
        if len(q) >= 4 and re.match(r'000[0-9]:', q[0]): print('  ', q[2], q[1][:44], q[-1])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
