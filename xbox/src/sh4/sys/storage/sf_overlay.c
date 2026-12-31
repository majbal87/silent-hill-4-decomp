/* sh4/sys/storage/sf_overlay.c: reading a stage's part of the program into memory. On the PS2 the code of each stage up to the last was a file of
   its own (an "overlay", see game_overlay.c). This program holds all the code, so these three only give game_overlay.c the answers it waits for.
   STAND-IN: their names, and that they stood in a file of this name, are known only from the prototype (docs/stand-ins.md). They have no address
   lines, and must get none: the linker made each one with other functions of the same bytes. */
#define NO_PC_FLOATS
#include "sys_storage.h"

/* Returns 1: the loading has begun. */
int sfOverlayLoadStart(char *name, void *addr) { return 1; }

/* Returns 1: the loading is done. */
int sfOverlayLoadWait(void) { return 1; }

/* where in memory the code is to go: nowhere */
void *sfOverlayGetGroupAddress(unsigned int index) { return 0; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
