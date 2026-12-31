/* sh4/game/gamemain/camera/game_camera_another_unknown.c: the camera of an area whose data gives no way to move: it stays where it is told. */
#include "game_camera.h"
#include "camera_funcs.h"

void GameCameraUnknown_SceneInit(void) {}

// XBOX 0x00108410 PC 0x00506e50
void GameCameraUnknown_ChangeTypeInit(CamDriveArea *pArea, int JumpFlag)
{
    if (!pArea->CamMvArg.Unknown.UseViewLimitFlag) {
        CameraEngine_SetViewLimitAngleWidth(CAM_NO_ANGLE_LIMIT, CAM_NO_ANGLE_LIMIT);
        CameraEngine_SetViewLimitAngMoveRate(1.0f, 1.0f);
        CameraEngine_SetAdjustCamTgtMoveFunc(0);
    }
    CameraEngine_SetCameraCeilingKeepDist(-20000.0f);
    CameraEngine_SetCameraFloorKeepDist(-20000.0f);
}

// XBOX 0x00108460 PC 0x00506ea0
void GameCameraUnknown_Main(CamDriveArea *pArea) { GameCameraMatrixSet(CameraEngine_CalcCameraMatrix(0)); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
