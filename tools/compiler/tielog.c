/* tielog.c: the register allocator's 64 lists of constants and addresses (FUN_10721e55) and the numbers the variables get after them (FUN_107180f0,
   called at 0x10721dcc); see hooks.py and ties.py */
#include "tuples.h"
static int nm(int *b) { return b && okstr((char *)b[1]) ? b[1] : (int)"-"; }
void logger(int tag, int *r)
{
    if (tag == 1) {
        int b, **tab = (int **)0x1086fc4c, *c, *fn = *(int **)0x1086f5bc;
        heapref = (unsigned)fn; out("@T %s\n", nm(fn), 0, 0, 0, 0, 0);
        for (b = 0; b < 64; b++)
            for (c = tab[b]; c; c = (int *)c[12]) {
                int *aux = (int *)c[13], *op = (int *)c[10], *lt = (int *)aux[3], kind = B(op, 8), v = op[6];
                if (kind == 7) out("@C %d %d number %x id %d free %d", b, aux[0], v, lt ? lt[7] : -1, aux[5] < 1, 0);
                else { int *s = kind == 3 ? (int *)I(I(v, 8), 0) : (int *)v; out("@C %d %d name %x id %d free %d", b, aux[0], s[10], lt ? lt[7] : -1, aux[5] < 1, 0); out(" %s", nm(s), 0, 0, 0, 0, 0); }
                out("\n", 0, 0, 0, 0, 0, 0);
            }
    } else if (r[12] == 0x10721dd1) {
        int *lt = (int *)r[1], *s = (int *)lt[0];
        out("@V %d %s\n", lt[7], s[0] ? nm((int *)s[0]) : (int)"-", 0, 0, 0, 0);
    }
    flush();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
