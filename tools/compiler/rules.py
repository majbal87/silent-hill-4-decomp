"""rules.py: small programs that prove the rules read out of the compiler (docs/how-to-do-a-file.md): which of equal ends is kept, the order of operands and what is
worked out beforehand, when a value is read again. Built with the real compiler; prints each claim with yes or NO, exit status 1 if one fails.
Usage: python3 -I tools/compiler/rules.py [-v]     (-v: the instructions too)"""
import sys, re, subprocess, pathlib, os
R = pathlib.Path(__file__).resolve().parent.parent.parent; D = R / 'work/try'; D.mkdir(parents=True, exist_ok=True)
SRC = '''
int g, h, q[8]; static int st; extern float g1, g2, g3, g4;
void k(int); int w(void); void kk(int, int *); void vv(float *);
typedef __declspec(align(16)) float vec[4];
typedef struct { int obj; } Item; typedef struct { int a; Item *item; int n; } S; extern S *sp; int get(int, float *);

/* equal ends. Two early ways out with the same body, then the rest; only what stands at the very end differs */
#define TWO vec v; if (p[1]) { kk(1, p); h = 5; return; } if (p[2]) { kk(1, p); h = 5; return; } v[0] = p[3]; vv(v);
static void tail(void) { g |= 4; }
void end_plain(int *p) { TWO g |= 4; }
void end_do_while(int *p) { TWO do { g |= 4; } while (0); }
void end_inline(int *p) { TWO tail(); }
void end_short(int a) { if (a == 1) { k(1); g = 0x11111111; goto out; } if (a == 2) { k(2); g = 0x11111111; goto out; } k(0); out: k(9); g = w(); }
void end_long(int a)
{
    if (a == 1) { k(1); g = 0x11111111; h = 0x22222222; q[1] = 0x33333333; goto out; }
    if (a == 2) { k(2); g = 0x11111111; h = 0x22222222; q[1] = 0x33333333; goto out; }
    k(0); out: k(9); g = w();
}

/* operands */
float sum_product(void) { return g1 + g2 * g3; }
float product_sum(void) { return g2 * g3 + g1; }
float sum_abc(void) { return g1 + g2 + g3; }
float sum_cba(void) { return g3 + g2 + g1; }
float numbers(float x) { return 100.0f * x / 200.0f; }
float numbers_bracket(float x) { return (100.0f * x) / 200.0f; }
float numbers_local(float x) { float y = 100.0f * x; return y / 200.0f; }
int numbers_whole(int x) { return (x + 3) * 4 + 5; }

/* reading again */
int read_store(S *p, int *o) { int a = p->n; *o = 1; return a + p->n; }
int read_same_pointer(S *p) { int a = p->n; p->a = 1; return a + p->n; }
int read_static(int *o) { int a = st; *o = 1; return a + st; }
int read_global(int *o) { int a = g; *o = 1; return a + g; }
int read_field(void) { float t[4]; if (!sp->item) return 0; return get(sp->item->obj, t); }
int read_through(void) { float t[4]; Item **i = &sp->item; if (!sp->item) return 0; return get((*i)->obj, t); }
int read_through_param(S *p) { float t[4]; Item **i = &p->item; if (!p->item) return 0; return get((*i)->obj, t); }
'''
def build():
    c = D / f'rules-{os.getpid()}.c'; o = c.with_suffix('.obj'); c.write_text(SRC)
    p = subprocess.run([R / 'toolchain/wibo/wibo', 'toolchain/msvc7.0/Bin/CL.EXE', '/nologo', '/c', '/O2', '/GS', f'/Fo{o.relative_to(R)}', str(c.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
    c.unlink()
    if not o.exists(): raise SystemExit(p.stdout + p.stderr)
    t = subprocess.run(['xcrun', 'llvm-objdump', '-d', '-r', '--x86-asm-syntax=intel', '--no-show-raw-insn', str(o)], capture_output=True, text=True).stdout; o.unlink(); F = {}; cur = None
    for l in t.split('\n'):
        m = re.match(r'[0-9a-f]+ <_(\w+)>:', l)
        if m: cur = F.setdefault(m[1], []); continue
        m = re.search(r'IMAGE_REL_I386_\w+\s+(\S+)', l)
        if m and cur: cur[-1][1] = re.sub(r'\[0x0\]|0x[0-9a-f]+ <.*>', m[1], cur[-1][1], count=1); continue
        m = re.match(r'\s+([0-9a-f]+):\s+(.*)', l)
        if m and cur is not None: cur.append([int(m[1], 16), re.sub(r'\s+', ' ', re.sub(r'[dq]?word ptr |<.*>', '', m[2])).strip()])
    return {k: [x for x in v if x[1] != 'nop'] for k, v in F.items()}
def kept(f):   # which copy of the equal bodies is there: 'first' if the second test jumps back into it
    return 'first' if any(m and int(m[1], 16) < a for a, t in f for m in [re.match(r'j\w+ 0x([0-9a-f]+)$', t)]) else 'last'
if __name__ == '__main__':
    F = build(); T = {k: [t for _, t in v] for k, v in F.items()}; count = lambda f, x: sum(x in t for t in T[f]); bad = 0
    for text, ok in (
        ('of two equal early ways out the last copy is kept', kept(F['end_plain']) == 'last'),
        ('a do { } while (0) at the end of the function turns that round: the first is kept', kept(F['end_do_while']) == 'first'),
        ('so does a function that was put inline at the end', kept(F['end_inline']) == 'first'),
        ('ends that are equal only in part are not joined for 10 bytes', count('end_short', '0x11111111') == 2),
        ('they are for 30', count('end_long', '0x11111111') == 1),
        ('a product comes before a single value, however it is written', T['sum_product'] == T['product_sum'] and 'fmul' in T['sum_product'][1]),
        ('of plain variables the one mentioned last comes first', T['sum_abc'][0] == 'fld _g3' and T['sum_cba'][0] == 'fld _g1'),
        ('numbers in one product are worked out together', count('numbers', 'fmul') == 1),
        ('not across a bracket, nor across a local', count('numbers_bracket', 'fmul') == 2 and count('numbers_local', 'fmul') == 2),
        ('in whole numbers brackets do not matter', T['numbers_whole'][1] == 'lea eax, [4*eax + 0x11]'),
        ('a store through a pointer makes the next read of p->n a new one', count('read_store', '+ 0x8]') == 3),                  # two reads and the parameter
        ('a store to another field of the same p does not', count('read_same_pointer', '+ 0x8]') == 1),
        ('nor does it for a static variable whose address is never taken', count('read_static', '_st') == 1),
        ('but for a global one', count('read_global', '_g') == 2),
        ('p->item tested and used is one read', count('read_field', '+ 0x4]') == 1),
        ('used through `i = &p->item` it is read twice, if p lies in memory (a global, a static)', count('read_through', '+ 0x4]') == 2),
        ('once, if p is a parameter or a local', count('read_through_param', '+ 0x4]') == 2)):                                         # the parameter itself and one read
        print('yes' if ok else 'NO ', text); bad += not ok
    if '-v' in sys.argv:
        for f, t in T.items(): print(f'\n{f}: ' + ' | '.join(t))
    sys.exit(bad > 0)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
