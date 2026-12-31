/* sh4/game/gamemain/game_access.c: for each stage up to the last, its lists of the ways out of its scenes (scene_access.h). Only this table
   and the three numbers of sh4.h are left of the file, and nothing reads them: the doors of game_scenelink.c took their place. The prototype
   does not have it. */
#include "sh4.h"
#include "scene_access.h"

SceneAccess **scene_access_tbl[10] = {          /* GAME_STAGE_... */
    0, scene_access_rl, scene_access_sb, 0, 0, 0, scene_access_ie, scene_access_hs, 0, 0
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
