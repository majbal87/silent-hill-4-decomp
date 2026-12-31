/* sh4/sys/sound/sd_debug.c: the prototype has only one small function here, _shSet1V. It is not in the program: only the tables that every file with
   camera_funcs.h has (0x328510) and the three numbers of sh4.h (0x328524) are left of the file. */
#define PC_FLOATS_LATER                 /* XBOX: the camera tables stand in front of the three numbers of sh4.h here: the set before
                                           them (0x328504) is adx_main.c's */
#include "sys_sound.h"
#include "camera_funcs.h"
PC_FLOATS_HERE
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
