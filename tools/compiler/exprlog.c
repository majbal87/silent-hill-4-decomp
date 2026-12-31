/* exprlog.c: every distinct expression that the compiler's search for repeated calculations enters in its table (FUN_10706dfe), numbered in the
   order it meets them; see hooks.py and exprs.py */
#include "tuples.h"
#define base (*(int *)0x109ac410)
static void opd(int *o)
{
    int k = B(o, 8);
    if (k >= 1 && k <= 4) {
        int *s = (int *)o[6], sk = B(s, 4);
        if (sk == 15 || (sk == 3 && base >= 0 && s[7] >= base)) { out(" e%d", s[7] - base, 0, 0, 0, 0, 0); return; }
        out(k == 3 || k == 4 ? " &" : " ", 0, 0, 0, 0, 0, 0);
        if (okptr(s[0]) && okstr((char *)I(s[0], 4))) out("%s", I(s[0], 4), 0, 0, 0, 0, 0); else out("t", 0, 0, 0, 0, 0, 0);
        out("{%d}", s[7], 0, 0, 0, 0, 0);
    } else if (k == 7) out(" #%x", o[6], 0, 0, 0, 0, 0);
    else if (k == 5 || k == 6) {
        out(" [", 0, 0, 0, 0, 0, 0); if (o[13]) opd((int *)o[13]);
        if (o[14]) { out(" i", 0, 0, 0, 0, 0, 0); opd((int *)o[14]); }
        out(" +%d]", o[12], 0, 0, 0, 0, 0);
    } else if (k == 9) out(" 0.0/const", 0, 0, 0, 0, 0, 0);
    else out(" k%d", k, 0, 0, 0, 0, 0);
}
void logger(int tag, int *r)
{
    int *rec, **a;
    if (tag == 3) { int *f = (int *)r[1]; heapref = (unsigned)f; base = -1; out("@F %s\n", okstr((char *)I(I(f, 0), 4)) ? I(I(f, 0), 4) : (int)"?", 0, 0, 0, 0, 0); flush(); return; }
    rec = (int *)r[7]; if (base < 0) base = rec[7];
    out("@E %d op%x ty%x", rec[7] - base, r[2], H(rec, 16), 0, 0, 0);
    for (a = (int **)0x1086fd8c; *a; a++) opd(*a);
    out("\n", 0, 0, 0, 0, 0, 0); flush();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
