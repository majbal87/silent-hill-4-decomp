/* pc/place_mark_lost.c (file and name ours): a file of the game between place_mark.c and d3d_device.c of which no function is in the program,
   only the three numbers of sh4.h (0x269760 in the Xbox program; whether this beginning or the one at 0x2694b0 is place_mark.c's is said
   there) and perhaps this memory. Its functions were not needed and the linker left them out, or it never had any. The files of this part
   have no prototype, so more is not known. */
#include "sh4.h"
#include "ps2_sys.h"

/* What stands in for the PS2's scratchpad everywhere but in the enemies' files. The place, 0xfb52c0, is proven by the code that uses it.
   XBOX: 0x4000 bytes, the PS2's size, where the PC has 0x40000: d3d_device.c's d3d_param follows at 0xfb92c0. It has no starting value here
   (the PC source gives it one to keep it in its place): the Xbox program has it among the variables without one, between screen_tex.c's
   screen_copy_tex and d3d_param, so its place does not show which file it is in. That it is this file's is carried over from the PC source,
   where that is called likely. */
char pc_scratchpad2[0x4000];
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
