/* pc/place_mark_lost.c (file and name ours): a file of the game between place_mark.c and d3d_device.c of which no function is in the program, only
   the three numbers of sh4.h (0x5d5230) and most likely this memory. Its functions were not needed and the linker left them out, or it never
   had any. The files of this part have no prototype, so more is not known. */
#include "sh4.h"
#include "ps2_sys.h"

/* What stands in for the PS2's scratchpad everywhere but in the enemies' files. The place, 0x6a7d90, is proven by the code that uses it. The size
   is the room up to d3d_device.c's first variable, 0x40000 bytes; no code points at anything in it beyond the first 0x4000, so the last 0x3c000
   could be something else that nobody uses. That it is this file's is likely: place_mark.c or d3d_device.c could have it too. */
__declspec(align(16)) char pc_scratchpad2[0x40000] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
