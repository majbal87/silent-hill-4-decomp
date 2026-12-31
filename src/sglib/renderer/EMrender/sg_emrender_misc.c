/* sglib/renderer/EMrender/sg_emrender_misc.c: on the PS2, waiting until vector unit 0 has finished. Empty on the PC, one of the many empty
   functions the linker made one, at 0x401000. */
#include "sg_emrender.h"

void VU0_MemAccessWait(void) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
