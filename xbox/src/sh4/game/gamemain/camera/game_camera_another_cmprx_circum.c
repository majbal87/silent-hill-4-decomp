/* sh4/game/gamemain/camera/game_camera_another_cmprx_circum.c: a camera that goes round one circle while the player goes round another. Only
   the last fight uses it (scene 2 of the last stage); while Walter aims or shoots, it keeps both men in the picture. "cmprx" is perhaps "complex".

   The angle at which the player stands, seen from MkCharaAngPos, times DiffChara2RailAngRate, gives the camera's angle on its circle round
   RailCenterPos. GameCameraCmprxCircum_ChangeTypeInit does everything, and _Main calls it again in every frame. */
#include "game_camera.h"
#include "camera_funcs.h"
#include "enemy.h"
#include "en_killer.h"

typedef struct { float PrevViewAng; } CmprxCircumCamWork;
static CmprxCircumCamWork cirW;

static void CmprxCircum_makeWatchTgtPos(float *WatchTgtPos, float WatchPlayerY, PlayerExtInfo *pPlayerIF);
static void CmprxCircum_makeCamTgtPos(float *CamTgtPos, float *RailCenterPos, float RailRadius, float *MkCharaAngPos, float OrgCharaAng,
    float OrgRailAng, float DiffChr2RailAngRate, PlayerExtInfo *pPlayerIF);

/* never called: CameraAnotherSceneInit leaves it out */
// XBOX 0x00105820 PC 0x00503e00
void GameCameraCmprxCircum_SceneInit(void) { memset(&cirW, 0, sizeof cirW); }

// XBOX 0x00105830 PC 0x00503ea0
void GameCameraCmprxCircum_ChangeTypeInit(CamDriveArea *pArea, int Chg1FrameMode)
{
    PlayerExtInfo *pPlayerIF;
    sgVec4 CamTgtPos;
    sgVec4 WatchTgtPos;
    sgVec4 EngineCamTgtPos;
    sgVec4 WalterPos;
    CamMvCmprxCircumArg *pCmprxCircumArg;

    pPlayerIF = &player_ext_info[0];
    pCmprxCircumArg = &pArea->CamMvArg.CmprxCircum;
    CameraEngine_GetCameraTargetPosition(EngineCamTgtPos);
    CameraEngine_SetAdjustCamTgtMoveFunc(0);
    CameraEngine_SetCameraMaxSpeed(METER(10.0f));
    CameraEngine_SetCameraAccel(METER(6.0f));
    CameraEngine_SetCameraCeilingKeepDist(METER(-100.0f));      /* so far below 0 that floor and ceiling do not matter */
    CameraEngine_SetCameraFloorKeepDist(METER(-100.0f));
    CameraEngine_SetViewRotBaseMatrix(0.0f, 0.0f);
    CameraEngine_SetViewLimitAngleWidth(CAM_NO_ANGLE_LIMIT, CAM_NO_ANGLE_LIMIT);
    CameraEngine_SetViewLimitAngMoveRate(1.0f, 1.0f);
    CameraEngine_SetCameraHitRadius(pArea->ColideCamRadius);
    {
        sfObj *pWalterObj;
        pWalterObj = EnemyControlSearchObjKind(ENEMY_KIND_KILLER, 0);
        if (pWalterObj) EnemyObjGetCharaPos(pWalterObj, WalterPos);
        else sgVectorCopy(WalterPos, pPlayerIF->pos);
    }
    CmprxCircum_makeCamTgtPos(CamTgtPos, pCmprxCircumArg->RailCenterPos, pCmprxCircumArg->RailRadius, pCmprxCircumArg->MkCharaAngPos,
        pCmprxCircumArg->OrgCharaAng, pCmprxCircumArg->OrgRailAng, pCmprxCircumArg->DiffChara2RailAngRate, pPlayerIF);
    CmprxCircum_makeWatchTgtPos(WatchTgtPos, pCmprxCircumArg->WatchPlayerY, pPlayerIF);

    /* it looks between the two men while Walter aims or shoots; else 1.5 m before the player while his weapon is raised, or at him */
    if (EnemyKillerLastIsReadying()) {
        WatchTgtPos[0] = 0.65f * pPlayerIF->pos[0] + 0.35f * WalterPos[0];
        WatchTgtPos[2] = 0.65f * pPlayerIF->pos[2] + 0.35f * WalterPos[2];
    } else {
        int FightingPoseFlag;
        FightingPoseFlag = GamePadChk(0, KEY_FIGHTING_POSE);
        if (FightingPoseFlag) {
            static float LookFwdDist = 300.0f;
            WatchTgtPos[0] += LookFwdDist * sgMathSinF(pPlayerIF->dir);
            WatchTgtPos[2] += LookFwdDist * sgMathCosF(pPlayerIF->dir);
        }
    }

    /* the view angle: narrower the further away it is, beyond ZoomUpDist */
    {
        float SetViewAng;
        sgVec4 ViewVec;
        float ViewAngMul;
        float Dist;
        float *CamPosPtr;
        if (Chg1FrameMode) CamPosPtr = CamTgtPos;
        else CamPosPtr = EngineCamTgtPos;
        sgVector3Sub(ViewVec, WatchTgtPos, CamPosPtr);
        Dist = sgVector3Length(ViewVec);
        if (Dist > pCmprxCircumArg->ZoomUpDist) ViewAngMul = 1.0f + 0.85f * (pCmprxCircumArg->ZoomUpDist / Dist - 1.0f);
        else ViewAngMul = 1.0f;
        SetViewAng = pArea->CamViewAng * ViewAngMul;
        if (EnemyKillerLastIsReadying()) {      /* wide enough for both, with 6 degrees to spare on each side */
            float ViewAngY;
            float AbsWalterOfsAngY;
            float AbsPlayerOfsAngY;
            float CharaViewAng;
            ViewAngY = sgMathAtan2F(ViewVec[0], ViewVec[2]);
            AbsPlayerOfsAngY = sgMathAtan2F(pPlayerIF->pos[0] - CamPosPtr[0], pPlayerIF->pos[2] - CamPosPtr[2]) - ViewAngY;
            AbsWalterOfsAngY = sgMathAtan2F(WalterPos[0] - CamPosPtr[0], WalterPos[2] - CamPosPtr[2]) - ViewAngY;
            AbsPlayerOfsAngY = sgMathAbsF(sgMathAngleRegulateF(AbsPlayerOfsAngY));
            AbsWalterOfsAngY = sgMathAbsF(sgMathAngleRegulateF(AbsWalterOfsAngY));
            if (AbsPlayerOfsAngY > AbsWalterOfsAngY) CharaViewAng = RAD(12.0f) + 2.0f * AbsPlayerOfsAngY;
            else CharaViewAng = RAD(12.0f) + 2.0f * AbsWalterOfsAngY;
            if (SetViewAng < CharaViewAng) SetViewAng = CharaViewAng;
        }
        if (SetViewAng > RAD(80.0f)) SetViewAng = RAD(80.0f);
        if (Chg1FrameMode) cirW.PrevViewAng = SetViewAng;
        else {                                  /* it changes by 50 degrees a second at most */
            float DiffAng;
            float MvAng;
            DiffAng = SetViewAng - cirW.PrevViewAng;
            MvAng = RAD(50.0f) * sfSysEnvSPF();
            if (DiffAng > MvAng) SetViewAng = cirW.PrevViewAng + MvAng;
            else if (DiffAng < -MvAng) SetViewAng = cirW.PrevViewAng - MvAng;
            cirW.PrevViewAng = SetViewAng;
        }
        CameraEngine_SetViewAngle(SetViewAng);
    }

    {
        float side_ang;
        float up_ang;
        side_ang = RAD(30.0f) * GamePadGetAnalogRX(0);
        up_ang = RAD(8.0f) * -GamePadGetAnalogRY(0);
        FilterCameraMove_SearchView(WatchTgtPos, WatchTgtPos, EngineCamTgtPos, side_ang, up_ang);
    }
    CameraEngine_SetCameraPosition(CamTgtPos, !Chg1FrameMode);
    CameraEngine_SetWatchPosition(WatchTgtPos, !Chg1FrameMode);
}

static void CmprxCircum_makeWatchTgtPos(float *WatchTgtPos, float WatchPlayerY, PlayerExtInfo *pPlayerIF)
{
    sgVectorCopy(WatchTgtPos, pPlayerIF->pos);
    WatchTgtPos[1] += WatchPlayerY;
    WatchTgtPos[3] = 1.0f;
}

/* (No copy of its own in the Xbox program; the PC has it at 0x503e10. No beginning of this file's range is unclaimed, so its user holds its
   instructions.) */
static void CmprxCircum_makeCamTgtPos(float *CamTgtPos, float *RailCenterPos, float RailRadius, float *MkCharaAngPos, float OrgCharaAng,
    float OrgRailAng, float DiffChr2RailAngRate, PlayerExtInfo *pPlayerIF)
{
    float CharaAng;
    float RailCamTgtAng;
    float DiffRailAng;

    CharaAng = sgMathAtan2F(pPlayerIF->pos[0] - MkCharaAngPos[0], pPlayerIF->pos[2] - MkCharaAngPos[2]);
    DiffRailAng = DiffChr2RailAngRate * sgMathAngleRegulateF(CharaAng - OrgCharaAng);
    RailCamTgtAng = OrgRailAng + DiffRailAng;
    CamTgtPos[0] = RailCenterPos[0] + RailRadius * sgMathSinF(RailCamTgtAng);
    CamTgtPos[1] = RailCenterPos[1];
    CamTgtPos[2] = RailCenterPos[2] + RailRadius * sgMathCosF(RailCamTgtAng);
    CamTgtPos[3] = 1.0f;
}

// XBOX 0x00105d90 PC 0x005042b0
void GameCameraCmprxCircum_Main(CamDriveArea *pArea)
{
    GameCameraCmprxCircum_ChangeTypeInit(pArea, 0);
    GameCameraMatrixSet(CameraEngine_CalcCameraMatrix(0));
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
