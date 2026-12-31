/* pc/timer.c: a stop watch. The memory card code of the PC version waits with it.
   There is no prototype for this file. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include <windows.h>
#include "pc_misc.h"

static LARGE_INTEGER now;               /* 6e8fb0 */
static LARGE_INTEGER start_count;       /* 6e8fb8  its key puts it between `now` and `per_second`, where the game has it (tools/order.py) */
static LARGE_INTEGER per_second;        /* 6e8fc0 */

// PC 0x00408130
void timerStart(void)
{
    if (QueryPerformanceFrequency(&per_second)) QueryPerformanceCounter(&start_count);
}

// PC 0x00408150
BOOL timerGet(float *seconds)
{
    BOOL works = QueryPerformanceCounter(&now);
    *seconds = (double)(now.QuadPart - start_count.QuadPart) / (double)per_second.QuadPart;
    return works;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
