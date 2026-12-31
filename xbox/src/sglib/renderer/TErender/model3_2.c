/* sglib/renderer/TErender/model3_2.c (file and name ours): a file of the game of which only the three numbers of sh4.h are left. Three files
   stood between light.c and model3_env.c; the prototype has only model3.c and model3_cluster.c there.
   XBOX: the three sets stand at 0x2a33c0, 0x2a33cc and 0x2a33dc. The middle one is model3.c's: the number 2 behind it (0x2a33d8) is its
   model3_draw_parts, which the code reads. So the PC source's guess that the number belongs to this file (`unknown`) does not hold here, and
   the variable is taken out. Of the other two sets one is model3_cluster.c's and one this file's; that this file's is the first, in front of
   model3.c, is a guess (tools/xbox/make_blocks.py lays it there): model3_cluster.c's code stands behind model3.c's. */
#include "sh4.h"
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
