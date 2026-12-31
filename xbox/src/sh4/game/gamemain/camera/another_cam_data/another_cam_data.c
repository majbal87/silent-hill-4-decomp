/* sh4/game/gamemain/camera/another_cam_data/another_cam_data.c: only a function that does nothing of use. The data of the same name is in
   another_cam_data.h, which game_camera_another.c includes. */
#include "sh4.h"
#include "camera_funcs.h"

// XBOX 0x00108590 PC 0x00506fc0
int another_cam_dummy_func(int No) { return No + 1; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
