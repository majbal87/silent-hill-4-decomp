/* sglib/renderer/EMrender/sg_emrender_misc.c: on the PS2, waiting until vector unit 0 has finished. Empty here, one of the many empty
   functions the linker made one, at 0x172250. */
#define NO_PC_FLOATS                    /* XBOX: of the files sg_vu0_micro.c, sg_emmodel.c, options.c, sg_emrender.c, sg_emrender_misc.c the Xbox
                                           program has the three numbers of sh4.h for 4 only. Which ones cannot be told from the program;
                                           that sg_vu0_micro.c, sg_emmodel.c, options.c and sg_emrender.c have them is a guess */
#include "sg_emrender.h"

void VU0_MemAccessWait(void) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
