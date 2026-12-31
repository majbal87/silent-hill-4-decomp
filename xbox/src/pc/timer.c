/* pc/timer.c: a stop watch. The save screen (save_main.c) waits with it, so that each of its messages stays a while.
   There is no prototype for this file. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "xbox_xapi.h"
#include "pc_misc.h"

static LARGE_INTEGER now;
static LARGE_INTEGER start_count;
static LARGE_INTEGER per_second;

// XBOX 0x000152f0 PC 0x00408130
void timerStart(void)
{
    if (QueryPerformanceFrequency(&per_second)) QueryPerformanceCounter(&start_count);
}

// XBOX 0x00015310 PC 0x00408150
BOOL timerGet(float *seconds)
{
    BOOL works = QueryPerformanceCounter(&now);
    *seconds = (double)(now.QuadPart - start_count.QuadPart) / (double)per_second.QuadPart;
    return works;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
