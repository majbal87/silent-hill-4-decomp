/* sh4/sys/raster/sf_filter_grayclut.c: the colors of the gray and the sepia picture. The PS2 version has 256 colors in each table; the PC
   version keeps only the place, one word of 0 each. Both are this file's, as in the prototype: the game has them at 0x137fa20 and
   0x137fa24, behind the variables of sf_filter_focus.c and in front of those of sf_filter_noise.c, not with sf_filter.c's. */
#include "sf_filter.h"

u32 sf_filter_grayclut[1] = { 0 };
u32 sf_filter_sepiaclut[1] = { 0 };
/* 137fa28: 8 bytes that nothing in the program uses, between this file's variables and those of sf_filter_noise.c, with three more files between the two. Whose they are and what stood there is not known;
   the name is a placeholder of ours. */
static int unused_137fa28[2] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
