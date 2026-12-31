/* ordlog.c: the sort of the operands of commutative operators (FUN_1071115b with the comparator at 0x10711241), see hooks.py and operands.py */
#include "tuples.h"

static void keys(int *o)
{
    for (; o; o = (int *)o[0]) {
        int k = B(o, 8);
        out(" [k%d key %08x", k, o[4], 0, 0, 0, 0);
        if ((k == 1 || k == 2 || k == 3) && okptr(o[6])) { int *s = (int *)o[6]; out(" id %x def %x ", s[7], s[5], 0, 0, 0, 0); if (okstr((char *)s[1])) out("%s", s[1], 0, 0, 0, 0, 0); }
        if (k == 5 || k == 6) { int *bs = (int *)o[13]; out(" +%d", o[12], 0, 0, 0, 0, 0);
            if (bs && okptr((unsigned)bs)) { out(" base k%d key %08x", B(bs, 8), bs[4], 0, 0, 0, 0); if (okptr(bs[6])) out(" id %x symkind %d", I(bs[6], 0x1c), B(bs[6], 4), 0, 0, 0, 0); } }
        if (k == 7) out(" #%d", o[6], 0, 0, 0, 0, 0);
        out("]", 0, 0, 0, 0, 0, 0);
    }
}
void logger(int tag, int *r)
{
    int *node = (int *)r[2];
    if (tag == 3) { int *f = (int *)r[1]; heapref = (unsigned)f; out("@F %s\n", okstr((char *)I(I(f, 0), 4)) ? I(I(f, 0), 4) : (int)"?", 0, 0, 0, 0, 0); flush(); return; }
    if (tag == 4 || tag == 5) { node = (int *)r[1]; tag -= 3; }
    if (tag == 6 || tag == 7) { node = (int *)r[4]; tag -= 5; }
    if (tag == 1) { out("@S op%x n%05x before:", node[1], (int)node & 0xfffff, 0, 0, 0, 0); keys((int *)r[7]); out("\n", 0, 0, 0, 0, 0, 0); }
    else { out("@S op%x n%05x  after:", node[1], (int)node & 0xfffff, 0, 0, 0, 0); keys((int *)r[7]); out("\n", 0, 0, 0, 0, 0, 0); }
    flush();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
