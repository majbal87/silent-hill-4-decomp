/* sh4/game/gamemain/camera/game_camera_another_circum.c: a camera that goes along a circle, always the same way ahead of or behind the
   player, and looks at him. Scenes of the water prison and the spiral stairs have it. In CamMvCircumArg: Cam2PlayerArcDist: how far along
   the circle; CamYMode: CAM_Y_... */
#include "game_camera.h"
#include "camera_funcs.h"

typedef struct {
    sgVec4 WatchTgtPos;                         /* 00 */
    sgVec4 CamTgtPos;                           /* 10 */
    int FirstSceneFlag;                         /* 20 */
    int RevCamFlag;                             /* 24 the player's button puts the camera on his other side */
    int CalcOnlySubCounter;                     /* 28 frames to calculate at once after a jump */
} CircumCamWork;                                /* 0x2c bytes */
static CircumCamWork cirW;

/* CamMvCircumArg.CamYMode: from where CamY is counted */
#define CAM_Y_FROM_PLAYER 0
#define CAM_Y_FROM_WORLD  1

static void Circum_makeWatchTgtPos(float *WatchTgtPos, float WatchPlayerY, float *CircumCenterXZ, float WatchOfs2CenterDist, PlayerExtInfo *pPlayerIF);
static void Circum_makeCamTgtPos(float *CamTgtPos, int Chg1FrameMode, float *CircumCenterXZ, float CircumRadius, float P2CArcDist, float CamYMode,
    float CamY, PlayerExtInfo *pPlayerIF);

// XBOX 0x00105470 PC 0x00503a30
void GameCameraCircum_SceneInit(void)
{
    memset(&cirW, 0, sizeof cirW);
    cirW.FirstSceneFlag = 1;
}

// XBOX 0x001055c0 PC 0x00503bf0
void GameCameraCircum_ChangeTypeInit(CamDriveArea *pArea, int Chg1FrameMode)
{
    PlayerExtInfo *pPlayerIF;
    CamMvCircumArg *pCirArg;

    pPlayerIF = &player_ext_info[0];
    pCirArg = &pArea->CamMvArg.Circum;
    if (Chg1FrameMode) {
        if (cirW.FirstSceneFlag) cirW.CalcOnlySubCounter = (int)(0.75f * (1.0f / sfSysEnvSPF()));
        else cirW.CalcOnlySubCounter = (int)(1.0f / sfSysEnvSPF());
    }
    CameraEngine_SetAdjustCamTgtMoveFunc(0);
    CameraEngine_SetCameraMaxSpeed(2000.0f);
    CameraEngine_SetCameraAccel(1200.0f);
    CameraEngine_SetCameraCeilingKeepDist(-20000.0f);
    CameraEngine_SetCameraFloorKeepDist(-20000.0f);
    CameraEngine_SetViewLimitAngleWidth(CAM_NO_ANGLE_LIMIT, CAM_NO_ANGLE_LIMIT);
    CameraEngine_SetViewLimitAngMoveRate(1.0f, 1.0f);
    CameraEngine_SetViewAngle(pArea->CamViewAng);
    CameraEngine_SetCameraHitRadius(pArea->ColideCamRadius);
    Circum_makeWatchTgtPos(cirW.WatchTgtPos, pCirArg->WatchPlayerY, pCirArg->CenterPosXZ, pCirArg->WatchOfs2CenterDist, pPlayerIF);
    Circum_makeCamTgtPos(cirW.CamTgtPos, Chg1FrameMode, pCirArg->CenterPosXZ, pCirArg->Radius, pCirArg->Cam2PlayerArcDist, pCirArg->CamYMode,
        pCirArg->CamY, pPlayerIF);
    {
        float Vec[4];
        sgVector3Sub(Vec, cirW.WatchTgtPos, cirW.CamTgtPos);
        CameraEngine_SetViewRotBaseMatrix(pCirArg->ViewOrgAngX, sgMathAtan2F(Vec[0], Vec[2]));
    }
    CameraEngine_SetCameraPosition(cirW.CamTgtPos, !Chg1FrameMode);
    CameraEngine_SetWatchPosition(cirW.WatchTgtPos, !Chg1FrameMode);
}

/* a point of the player's body, WatchPlayerY over his feet (0.9 to 1.7 m), moved toward the center, or away from it if WatchOfs2CenterDist is
   below 0 */
/* (No copy of its own in the Xbox program; the PC has it at 0x503a50. No beginning of this file's range is unclaimed, so its user holds its
   instructions.) */
static void Circum_makeWatchTgtPos(float *WatchTgtPos, float WatchPlayerY, float *CircumCenterXZ, float WatchOfs2CenterDist, PlayerExtInfo *pPlayerIF)
{
    sgVec4 Vec;

    sgVectorCopy(WatchTgtPos, pPlayerIF->pos);
    Vec[0] = CircumCenterXZ[0] - pPlayerIF->pos[0];
    Vec[1] = 0.0f;
    Vec[2] = CircumCenterXZ[1] - pPlayerIF->pos[2];
    sgVector3Normalize(Vec, Vec);
    sgVector3Scale(Vec, Vec, WatchOfs2CenterDist);
    sgVector3Add(WatchTgtPos, pPlayerIF->pos, Vec);
    WatchTgtPos[1] += WatchPlayerY;
}

/* P2CArcDist: the way along the circle from the player to the camera. A jump goes to 10 at most; the rest of the way belongs to the
   frames that are calculated at once (CalcOnlySubCounter), so it is not seen */
// XBOX 0x00105490 PC 0x00503ae0
static void Circum_makeCamTgtPos(float *CamTgtPos, int Chg1FrameMode, float *CircumCenterXZ, float CircumRadius, float P2CArcDist, float CamYMode,
    float CamY, PlayerExtInfo *pPlayerIF)
{
    float Cntr2PlayerDir;
    float P2CDiffAng;
    float Cntr2CamDir;

    Cntr2CamDir = sgMathAtan2F(CamTgtPos[0] - CircumCenterXZ[0], CamTgtPos[2] - CircumCenterXZ[1]);
    Cntr2PlayerDir = sgMathAtan2F(pPlayerIF->pos[0] - CircumCenterXZ[0], pPlayerIF->pos[2] - CircumCenterXZ[1]);
    if (!Chg1FrameMode) P2CDiffAng = P2CArcDist / CircumRadius;
    else {
        float StartDist;
        StartDist = P2CArcDist;
        if (P2CArcDist > 0.0f) {
            if (P2CArcDist > 10.0f) StartDist = 10.0f;
        } else if (P2CArcDist < -10.0f) StartDist = -10.0f;
        P2CDiffAng = StartDist / CircumRadius;
    }
    if (!cirW.RevCamFlag) Cntr2CamDir = Cntr2PlayerDir - P2CDiffAng;
    else Cntr2CamDir = Cntr2PlayerDir + P2CDiffAng;
    CamTgtPos[0] = CircumCenterXZ[0] + CircumRadius * sgMathSinF(Cntr2CamDir);
    CamTgtPos[2] = CircumCenterXZ[1] + CircumRadius * sgMathCosF(Cntr2CamDir);
    {
        int YMode;
        YMode = (int)CamYMode;
        if (YMode == CAM_Y_FROM_PLAYER) CamTgtPos[1] = pPlayerIF->pos[1] + CamY;
        else if (YMode == CAM_Y_FROM_WORLD) CamTgtPos[1] = CamY;
    }
}

// XBOX 0x00105780 PC 0x00503d60
void GameCameraCircum_Main(CamDriveArea *pArea)
{
    sgMatrixPtr CamMatPtr;
    int Chg1FrameMode;

    Chg1FrameMode = 0;
    if (GamePadChkTrg(0, KEY_SEARCHVIEW) && !CameraEngine_BypassCameraUseFlag()) {
        Chg1FrameMode = 1;
        cirW.RevCamFlag ^= 1;
    }
    for (;;) {
        GameCameraCircum_ChangeTypeInit(pArea, Chg1FrameMode);
        CamMatPtr = CameraEngine_CalcCameraMatrix(0);
        cirW.FirstSceneFlag = 0;
        if (cirW.CalcOnlySubCounter <= 0) break;
        Chg1FrameMode = 0;
        cirW.CalcOnlySubCounter--;
    }
    GameCameraMatrixSet(CamMatPtr);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
