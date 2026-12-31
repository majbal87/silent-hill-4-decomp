/* sh4/game/gamemain/game_access.c: in the PC program, for each stage up to the last, its lists of the ways out of its scenes (scene_access.h):
   one table, scene_access_tbl, that nothing reads. The prototype does not have the file.
   XBOX: nothing of this file is in the Xbox program. The table is not there (no ten words in its data point at the four lists
   scene_access_rl, _sb, _ie and _hs, which themselves are there, from 0x2c1288), and between the variables of game_3ldk.c and those of
   game_anotherworld.c the three numbers of sh4.h stand once only (0x2bced0), with the camera tables behind them: that is
   game_another_lost.c. So the table is taken out here, and the file has no numbers of its own.
   Taken out (the PC source has it, src/sh4/game/gamemain/game_access.c): SceneAccess **scene_access_tbl[10]. */
#define NO_PC_FLOATS
#include "sh4.h"
#include "scene_access.h"
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
