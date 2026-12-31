/* sh4/sys/raster/sf_filter_auto.c: a fade to black that goes on by itself. 0: the picture is clear, FADE_MAX: black. */
#include "sf_filter.h"

#define ABS(x) ((x) >= 0 ? (x) : -(x))

static int af_target;
static int af_depth;
static int af_speed;                        /* a frame */

// XBOX 0x00161a30 PC 0x00565ca0
void sfFilterAutoFadeSetCurrent(int depth)
{
    af_depth = depth;
    af_target = depth;
}

// XBOX 0x00161a40 PC 0x00565cb0
void sfFilterAutoFadeSetTarget(int target, int speed)
{
    af_target = target;
    af_speed = speed;
}

// XBOX 0x00161a60 PC 0x00565cd0
void sfFilterAutoFade(void)
{
    if (ABS(af_target - af_depth) <= af_speed) af_depth = af_target;
    else if (af_target - af_depth > 0) af_depth += af_speed;
    else af_depth -= af_speed;
    if (af_depth) sfFilterFadeBlack(af_depth);
}

// XBOX 0x00161ab0 PC 0x00565d20
int sfFilterAutoFadeCheckEnd(void) { return af_depth == af_target; }
// XBOX 0x00161ad0 PC 0x00565d40
int sfFilterAutoFadeCheckFadeNone(void) { return af_depth == 0; }
// XBOX 0x00161ae0 PC 0x00565d50
int sfFilterAutoFadeCheckFadeMax(void) { return af_depth == FADE_MAX; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
