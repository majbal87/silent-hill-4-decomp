/* illog.c: the tuples of a function at the stage borders in FUN_107bb222, FUN_107686ba and FUN_1073c99f, see hooks.py and stages.py */
#include "tuples.h"
#define curfunc (*(int **)0x109ac408)
void logger(int tag, int *r)
{
    if (tag < 0x10) { curfunc = (int *)r[1]; dump(tag, curfunc); }
    else if (curfunc) dump(tag, curfunc);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
