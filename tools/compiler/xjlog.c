/* xjlog.c: the branch optimiser (FUN_1075632d / FUN_10755fcc), see hooks.py and xj.py */
#include "tuples.h"
#define VERBOSE (*(int *)0x109ac404)
#define curfunc (*(int **)0x109ac408)
void logger(int tag, int *r)
{
    int *st = (int *)(r[3] + 4);
    switch (tag) {
    case 1: curfunc = (int *)r[6]; if (r[7] == 1) dump(1, curfunc); else if (VERBOSE) dump(0, curfunc); break;   /* entry of FUN_1075632d: eax = cross-jump flag, ecx = func */
    case 2: dump(2, (int *)r[1]); curfunc = 0; break;                    /* after it, in FUN_10756ee4: esi = func */
    case 3: if (curfunc) { out("@X pair jmpA %05x jmpB %05x pass %d\n", st[1] & 0xfffff, st[2] & 0xfffff, st[3], 0, 0, 0); flush(); } break;
    case 4: if (curfunc) { out("@X round\n", 0, 0, 0, 0, 0, 0); flush(); } break;
    default:
        if (curfunc && tag >= 0x100) {
            const char *nm[] = { "label:pairs(107522a1)", "label:10752342", "jmp:fallthrough(1075353a)", "jmp:10753a67", "br:10716309", "ret:10716309",
                "br:10716408", "br:107566a8", "jcc:107564da", "jcc:10716506", "jcc:1075679e", "jcc:10752869", "jcc:1075269c", "jcc:10752758", "label:thread(107165d1)",
                "label:merge(107793c8)", "label:merge2(107793c8)", "label:107563b0", "call:10759731" };
            if (r[7] || tag == 0x10e || tag == 0x10f || tag == 0x110) { out("@X %s at %05x -> %x\n", (int)nm[tag - 0x100], r[4] & 0xfffff, r[7], 0, 0, 0); flush(); if (VERBOSE) dump(tag, curfunc); }
        }
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
