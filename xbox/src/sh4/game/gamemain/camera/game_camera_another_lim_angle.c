/* sh4/game/gamemain/camera/game_camera_another_lim_angle.c: a camera that follows the player but always looks from the same side, with its view
   kept between given angles. The most common kind. GameCameraLimAngle_ChangeTypeInit does everything, and _Main calls it again in every frame. */
#include "game_camera.h"
#include "camera_funcs.h"

typedef struct {
    int PrevSearchButtomFlag;                   /* 0 the button was held in the last frame */
    int SearchButtomReleaceFlag;                /* 4 it has just been released */
    int SearchRevCamFalg;                       /* 8 the camera looks from the opposite side; kept from scene to scene */
    float MaxSpdZeroSubTimer;                   /* c seconds until a camera with nothing to do stands still */
} LimAngleCamWork;
LimAngleCamWork lacW;                           /* ORDER: not static */

/* CamMvLimitAngleArg.L2ChgType, a float: what the button KEY_SEARCHVIEW does. No area of another_cam_data.h has the last two, and only one, in
   scene 32 of the hospital, has L2_CHG_SIDE. */
#define L2_CHG_JUMP   0.0f                      /* the camera jumps to its place */
#define L2_CHG_SIDE   1.0f                      /* the same, but to the opposite side */
#define L2_CHG_NARROW 2.0f                      /* while it is held, the view is half as wide */
#define L2_CHG_NEAR   3.0f                      /* while it is held, the camera is at half the distance, and the view a fifth narrower */

static void LimAngle_makeWatchTgtPos(float *WatchTgtPos, float WatchPlayerY, PlayerExtInfo *pPlayerIF);
static void LimAngle_makeCamTgtPos(float *CamTgtPos, float *WatchTgtPos, float *Watch2CamVecXYZ, PlayerExtInfo *pPlayerIF);

// XBOX 0x00107f50 PC 0x00506a10
void GameCameraLimAngle_SceneInit(void)
{
    unsigned int SvSearchRevCamFalg;
    SvSearchRevCamFalg = lacW.SearchRevCamFalg;
    memset(&lacW, 0, sizeof lacW);
    lacW.SearchRevCamFalg = SvSearchRevCamFalg;
}

/* One frame: tells the engine where the camera should be and what it should look at. Chg1FrameMode 1: it jumps there. */
// XBOX 0x00107f80 PC 0x00506a40
void GameCameraLimAngle_ChangeTypeInit(CamDriveArea *pArea, int Chg1FrameMode)
{
    PlayerExtInfo *pPlayerIF;
    sgVec4 CamTgtPos_InMvArea;
    sgVec4 CamTgtPos;
    sgVec4 WatchTgtPos;
    sgVec4 Vec;
    unsigned int Chg1FrameBySearchViewFlag;
    CamMvLimitAngleArg *pLimArg;

    pPlayerIF = &player_ext_info[0];
    pLimArg = &pArea->CamMvArg.LimAngle;

    if (GamePadChk(0, KEY_SEARCHVIEW)) lacW.PrevSearchButtomFlag = 1;
    else {
        if (lacW.PrevSearchButtomFlag) lacW.SearchButtomReleaceFlag = 1;
        else lacW.SearchButtomReleaceFlag = 0;
        lacW.PrevSearchButtomFlag = 0;
    }

    CameraEngine_SetAdjustCamTgtMoveFunc(ChaseAdjustCamTgtMoveFunc);
    CameraEngine_SetCameraAccel(960.0f);
    CameraEngine_SetCameraCeilingKeepDist(METER(-100.0f));      /* so far below 0 that floor and ceiling do not matter */
    CameraEngine_SetCameraFloorKeepDist(METER(-100.0f));
    CameraEngine_SetCameraHitRadius(pArea->ColideCamRadius);

    LimAngle_makeWatchTgtPos(WatchTgtPos, pLimArg->MakeView.WatchPlayerY, pPlayerIF);
    {
        float CamViewAng;
        float ViewOrgAngY;
        float Watch2CamVecXYZ[3];
        ViewOrgAngY = pLimArg->MakeView.ViewOrgAngXY[1];
        Watch2CamVecXYZ[0] = pLimArg->Watch2CamVecXYZ[0];
        Watch2CamVecXYZ[1] = pLimArg->Watch2CamVecXYZ[1];
        Watch2CamVecXYZ[2] = pLimArg->Watch2CamVecXYZ[2];
        CamViewAng = pArea->CamViewAng;
        Chg1FrameBySearchViewFlag = 0;
        if (pLimArg->L2ChgType == L2_CHG_JUMP) {
            if (GamePadChkTrg(0, KEY_SEARCHVIEW)) Chg1FrameBySearchViewFlag = 1;
        } else if (pLimArg->L2ChgType == L2_CHG_SIDE) {
            if (GamePadChkTrg(0, KEY_SEARCHVIEW)) {
                if (!lacW.SearchRevCamFalg) lacW.SearchRevCamFalg = 1;
                else lacW.SearchRevCamFalg = 0;
            }
            if (lacW.SearchRevCamFalg) {
                ViewOrgAngY = sgMathAngleRegulateF(pLimArg->MakeView.ViewOrgAngXY[1] + RAD(180.0f));
                Watch2CamVecXYZ[0] = -pLimArg->Watch2CamVecXYZ[0];
                Watch2CamVecXYZ[2] = -pLimArg->Watch2CamVecXYZ[2];
            }
            if (GamePadChkTrg(0, KEY_SEARCHVIEW)) Chg1FrameBySearchViewFlag = 1;
        } else if (pLimArg->L2ChgType == L2_CHG_NARROW) {
            if (GamePadChk(0, KEY_SEARCHVIEW)) CamViewAng = 0.5f * pArea->CamViewAng;
            if (GamePadChkTrg(0, KEY_SEARCHVIEW) || lacW.SearchButtomReleaceFlag) Chg1FrameBySearchViewFlag = 1;
        } else if (pLimArg->L2ChgType == L2_CHG_NEAR) {
            if (GamePadChk(0, KEY_SEARCHVIEW)) {
                CamViewAng = 0.8f * pArea->CamViewAng;
                Watch2CamVecXYZ[0] = 0.5f * pLimArg->Watch2CamVecXYZ[0];
                Watch2CamVecXYZ[2] = 0.5f * pLimArg->Watch2CamVecXYZ[2];
            }
            if (GamePadChkTrg(0, KEY_SEARCHVIEW) || lacW.SearchButtomReleaceFlag) Chg1FrameBySearchViewFlag = 1;
        }

        CameraEngine_SetViewRotBaseMatrix(pLimArg->MakeView.ViewOrgAngXY[0], ViewOrgAngY);
        LimAngle_makeCamTgtPos(CamTgtPos, WatchTgtPos, Watch2CamVecXYZ, pPlayerIF);
        {
            float ViewRate;
            ViewRate = CameraAnotherByPlayerMoveRate_AdjViewAngRate(pArea);
            CameraEngine_SetViewAngle(CamViewAng * ViewRate);
        }
    }

    CameraEngine_SetViewLimitAngleWidth(pLimArg->LimView.LimOfsAngWidthXY[0], pLimArg->LimView.LimOfsAngWidthXY[1]);
    CameraEngine_SetViewLimitAngMoveRate(pLimArg->LimView.LimAngMvRateXY[0], pLimArg->LimView.LimAngMvRateXY[1]);
    FilterCameraMove_CalcAreaNearestPos(CamTgtPos_InMvArea, CamTgtPos, pLimArg->CamMoveArea.Pos0XYZ, pLimArg->CamMoveArea.Pos1XYZ,
        pLimArg->CamMoveArea.Radius, pLimArg->CamMoveArea.CylinderMode != 0.0f);

    /* when the camera stands still: the same rule as in GameCameraChase_Main */
    {
        float CamSpdVal;
        float ToPlayerDist;
        float ToPlayerSpdDot;
        sgVec4 CamSpd;
        CameraEngine_GetCameraSpeed(CamSpd);
        CamSpdVal = sgVector3Length(CamSpd);
        sgVector3Sub(Vec, pPlayerIF->pos, CamTgtPos);
        ToPlayerDist = sgVector3Length(Vec);
        ToPlayerSpdDot = sgVector3Dot(CamSpd, Vec);
        if (pPlayerIF->moved_speed[0] != 0.0f || pPlayerIF->moved_speed[2] != 0.0f || CamSpdVal > METER(1.3f)
            || (ToPlayerSpdDot < -0.2f && ToPlayerDist < METER(1.8f))) lacW.MaxSpdZeroSubTimer = 0.6f;
        else {
            lacW.MaxSpdZeroSubTimer -= sfSysEnvSPF();
            if (lacW.MaxSpdZeroSubTimer < 0.0f) lacW.MaxSpdZeroSubTimer = 0.0f;
        }
        if (lacW.MaxSpdZeroSubTimer == 0.0f) CameraEngine_SetCameraMaxSpeed(0.0f);
        else CameraEngine_SetCameraMaxSpeed(METER(10.0f));
    }

    CameraEngine_SetCameraPosition(CamTgtPos_InMvArea, !(Chg1FrameMode | Chg1FrameBySearchViewFlag));
    CameraEngine_SetWatchPosition(WatchTgtPos, !(Chg1FrameMode | Chg1FrameBySearchViewFlag));
}

// XBOX 0x001083f0 PC 0x00506e30
void GameCameraLimAngle_Main(CamDriveArea *pArea)
{
    GameCameraLimAngle_ChangeTypeInit(pArea, 0);
    GameCameraMatrixSet(CameraEngine_CalcCameraMatrix(0));
}

static void LimAngle_makeWatchTgtPos(float *WatchTgtPos, float WatchPlayerY, PlayerExtInfo *pPlayerIF)
{
    sgVectorCopy(WatchTgtPos, pPlayerIF->pos);
    WatchTgtPos[1] += WatchPlayerY;
    WatchTgtPos[3] = 1.0f;
}

/* MATCH: pPlayerIF, though nothing reads it; without it 11 bytes of ..._ChangeTypeInit differ */
static void LimAngle_makeCamTgtPos(float *CamTgtPos, float *WatchTgtPos, float *Watch2CamVecXYZ, PlayerExtInfo *pPlayerIF)
{
    sgVec4 W2CVec;

    W2CVec[0] = Watch2CamVecXYZ[0];
    W2CVec[1] = Watch2CamVecXYZ[1];
    W2CVec[2] = Watch2CamVecXYZ[2];
    sgVector3Add(CamTgtPos, WatchTgtPos, W2CVec);
    CamTgtPos[3] = 1.0f;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
