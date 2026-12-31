/* sh4/game/gamemain/camera/game_camera.c: which camera a stage has: the first-person one (Henry's flat and the holes that lead out of it) or
   the one that follows the player. */
#include "game_camera.h"
#include "camera_funcs.h"        /* the two tables */

#define CAMERA_KIND (gamew.stage == GAME_STAGE_3LDK || gamew.stage == GAME_STAGE_TUNNEL ? 0 : 1)

// PC 0x004ff8d0
void CameraInit(void)
{
    camBaseInit();
    camInitFuncs[CAMERA_KIND]();
}

int CameraInitScene(void) { return 1; }

// PC 0x004ff900
void CameraMain(sfObj *obj)
{
    camera_main_funcs[CAMERA_KIND](obj);
}

// PC 0x004ff930
float *CameraGetPos(void) { return gamew.current_camera_mtx[3]; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
