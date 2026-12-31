/* pc/place_mark.c (folder, file and function names ours): notes where the player is: at the title, or in which stage. Nothing in the program
   reads the number: perhaps the developers did, with a debugger. There is no prototype for this file. */
#include "sh4.h"
#include "pc_misc.h"
#include "stage_picture.h"

static int unused_6a7d80[2] = { 0 };       /* nothing uses the program's first 8 bytes without a value; what stood there, and whether in this file, is not known. The name is a placeholder of ours */
int place_mark = 0;                         /* 6a7d88  PLACE_MARK_TITLE, or a stage's number + 2 */

// PC 0x00402590
void placeMarkSet(int place) { place_mark = place; }
// PC 0x004025a0
void placeMarkSetStage(int stage) { place_mark = stage + 2; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
