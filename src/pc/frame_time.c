/* pc/frame_time.c: what is left of a time limit for a frame. It has no effect: nothing sets ticks_per_second and nothing reads frame_limit.
   WinMain (main.c) keeps the 30 frames a second by itself. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "sh4.h"
#include "pc_misc.h"

static __int64 ticks_per_second;        /* ecb1d0  never written, so it is 0, and frame_limit too */
static __int64 unused_1d8;              /* not in the program: the compiler leaves it out */
static __int64 unused_ecb1d8 = 0;       /* STAND-IN: 8 bytes that nothing uses; what stood here is not known (docs/evidence.md) */
static __int64 frame_limit = 0;         /* ecb1e0  never read */

/* Would allow a little less than the time of one or two frames (30 a second); 0 or any other number: no limit. The only call is in WinMain, with 2,
   when a frame of a demo has not been drawn. In the GOG build that does not happen: pcFrameSkip is always 0 there (GamePlay in game.c). */
// PC 0x00413bb0
void frameSetLimit(int frames)
{
    switch (frames) {
    case 0: frame_limit = 0; break;
    case 1: frame_limit = ticks_per_second * 0.03f; break;          /* seconds */
    case 2: frame_limit = ticks_per_second * 0.06f; break;
    default: frame_limit = 0; break;
    }
}

/* STAND-IN: 24 bytes that nothing uses, likely three more times (docs/evidence.md) */
static int unused_ecb1e8[6] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
