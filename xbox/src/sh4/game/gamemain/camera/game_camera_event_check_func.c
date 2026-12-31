/* sh4/game/gamemain/camera/game_camera_event_check_func.c: questions a camera area asks before it is used (CamDriveArea.UseThisCheckFunc). */
#include "game_camera.h"

/* 1: the room of the water prison is lit */
// XBOX 0x00108570 PC 0x00506fa0
int MzRoomBrightChkFunc(void)
{
    if (GameWaterIsBright(gamew.scene)) return 1;
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
