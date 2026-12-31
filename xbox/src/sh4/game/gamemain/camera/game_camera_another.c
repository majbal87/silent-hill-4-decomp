/* sh4/game/gamemain/camera/game_camera_another.c: the camera that follows the player, everywhere but in Henry's flat and the tunnel.

   Each scene is divided into areas (another_cam_data.h). In every frame CameraAnotherMain chooses the area the player is in; its CamMvType says which
   of the five ways to move is used (CamMvFuncInfoAry; one file each: unknown, chase, lim_angle, circum, cmprx_circum). ChgTypeInitFunc is called when
   the area changes, main_func in every frame; both tell the engine (game_camera_another_engine.c) where the camera should go, and main_func then
   lets it move the camera by one frame.

   At the end SetAnalogPadForwordVector decides which way "forward" on the stick is, while the picture turns or jumps. */
#include "game_camera.h"
#include "another_cam_data/another_cam_data.h"
#include "eileen.h"
#include "en_killer.h"

typedef struct { float EileenZ; int CamDataNo; } EileenChkCamData;
#define CAM_DATA_NO_SPEARS_STUCK 5              /* CamDriveArea.DataNo of the area for the last fight once all spears are in the monster */

static CameraAnotherWork caW;
#define DRIVE_AREA_DEST_MAX 15
CamDriveArea DriveAreaDestWork[DRIVE_AREA_DEST_MAX];     /* Xbox: not static, like the next one: it stands behind all files' variables */
CamSceneData CamSceneRefDestData;               /* the scene written out by make_scene_data_reffer_other_data. ORDER: not static */

static void scene_init_CameraAnotherWork(CameraAnotherWork *pW);
static CamSceneData *get_use_CamSceneData(int NowStageNo, int NowSceneNo);
static void make_scene_data_reffer_other_data(CamSceneData *pDestScn, CamSceneData *pInputScn);
static void matrix_mul_CamLineArea(CamLineArea *pDestLineArea, float Mat[4][4], CamLineArea *pSrcLineArea);
static float angY_trans_by_CamAreaRefInfo(float SrcAngY, CamAreaRefInfo *pRefInfo);
static void LastStage_SetCameraDataNo(void);
static void set_now_CamUseDataNo(int StageNo, int SceneNo);
static void set_camera_another_engine_param(CamDriveArea *pUseArea);
static int UseNewAreaFlag_by_DistanceFromControlPos_and_AreaPrioriry(float NewDist, int NewPriority, float DesidedDist, int DesidedPriority);
static CamDriveArea *get_renewal_use_CamDriveArea(CamDriveArea *pUseArea, float *ControlPos, CamSceneData *pCamScene, int NowAbalableDataNo);
static void make_DistFromControlPos_and_NearestLinePos_of_all_CamDriveArea(float *ControlPos, CamSceneData *pCamScene);
static int set_to_UseCamMvAreaAry(CamDriveArea **pUseCamMvAreaAry, CamDriveArea *pUseArea, CamSceneData *pCamScene);
static void SetAnalogPadForwordVector(float CamMatPtr[4][4], PlayerExtInfo *pPlayerIF, unsigned int ResetKeepValFlag);
static void AnarogPadForwardVector(float *FwdVec, float CamMatPtr[4][4]);
static void renewalPlayerMoveRate(float *pPlayerMoveRate, float PlayerMvSpdVal);

/* The three functions of each kind of camera. Xbox only as a function of its own (the name is ours): the PC has these lines in
   scene_init_CameraAnotherWork. It is the first of this file's functions in the program, before CameraAnotherStageInit. */
// XBOX 0x00103190
void set_CamMvFuncInfoAry(CamMvFuncInfo *pAry)
{
    pAry[CAM_MV_UNKNOWN].SceneInitFunc = GameCameraUnknown_SceneInit;
    pAry[CAM_MV_UNKNOWN].ChgTypeInitFunc = GameCameraUnknown_ChangeTypeInit;
    pAry[CAM_MV_UNKNOWN].main_func = GameCameraUnknown_Main;
    pAry[CAM_MV_CHASE].SceneInitFunc = GameCameraChase_SceneInit;
    pAry[CAM_MV_CHASE].ChgTypeInitFunc = GameCameraChase_ChangeTypeInit;
    pAry[CAM_MV_CHASE].main_func = GameCameraChase_Main;
    pAry[CAM_MV_LIMIT_ANGLE].SceneInitFunc = GameCameraLimAngle_SceneInit;
    pAry[CAM_MV_LIMIT_ANGLE].ChgTypeInitFunc = GameCameraLimAngle_ChangeTypeInit;
    pAry[CAM_MV_LIMIT_ANGLE].main_func = GameCameraLimAngle_Main;
    pAry[CAM_MV_CIRCUM].SceneInitFunc = GameCameraCircum_SceneInit;
    pAry[CAM_MV_CIRCUM].ChgTypeInitFunc = GameCameraCircum_ChangeTypeInit;
    pAry[CAM_MV_CIRCUM].main_func = GameCameraCircum_Main;
    pAry[CAM_MV_CMPRX_CIRCUM].SceneInitFunc = GameCameraCmprxCircum_SceneInit;
    pAry[CAM_MV_CMPRX_CIRCUM].ChgTypeInitFunc = GameCameraCmprxCircum_ChangeTypeInit;
    pAry[CAM_MV_CMPRX_CIRCUM].main_func = GameCameraCmprxCircum_Main;
}

// XBOX 0x00103200 PC 0x00501470
void CameraAnotherStageInit(void)
{
    CameraEngine_StageInit();
    another_cam_dummy_func(1);
}

// XBOX 0x00104410 PC 0x005028c0
int CameraAnotherSceneInit(void)
{
    int FuncNo;
    scene_init_CameraAnotherWork(&caW);
    for (FuncNo = 0; FuncNo < 4; FuncNo++) caW.CamMvFuncInfoAry[FuncNo].SceneInitFunc();       /* the fifth, cmprx_circum's, is left out */
    return 1;
}

// XBOX 0x001043b0 PC 0x005027e0
static void scene_init_CameraAnotherWork(CameraAnotherWork *pW)
{
    static int Times = 3;                       /* so long after a scene has begun a change of area is a jump */

    memset(pW, 0, sizeof *pW);
    pW->SceneNo = gamew.scene;
    GameGetMapOffset(pW->SceneOrgWPos);
    pW->SceneOrgWPos[3] = 1.0f;
    pW->FirstCamJumpTimes = Times;
    pW->pCamScene = get_use_CamSceneData(gamew.stage, gamew.scene);
    set_CamMvFuncInfoAry(caW.CamMvFuncInfoAry);
}

/* the areas of a scene; 0: it has none */
// XBOX 0x001041b0 PC 0x00502580
static CamSceneData *get_use_CamSceneData(int NowStageNo, int NowSceneNo)
{
    unsigned int DataNo;

    for (DataNo = 0; DataNo < sizeof AllCamSceneData / sizeof AllCamSceneData[0]; DataNo++) {
        CamSceneData *pData;
        pData = &AllCamSceneData[DataNo];
        if (pData->StageNo == NowStageNo && pData->SceneNo == NowSceneNo) {
            switch (pData->Type) {
            case CSD_NULL:
                return pData;
            case CSD_DIRECT:
                return pData;
            case CSD_REFFER:
                make_scene_data_reffer_other_data(&CamSceneRefDestData, pData);
                return &CamSceneRefDestData;
            }
        }
    }
    return 0;
}

/* A scene whose areas are those of other scenes: writes them out, mirrored if asked for (NegX_Flag, NegZ_Flag), turned by RotAngY round
   SrcRotCenterXYZ, and moved so that this center comes to AfterRotAddXYZ. */
// XBOX 0x001037d0 PC 0x00501bf0
static void make_scene_data_reffer_other_data(CamSceneData *pDestScn, CamSceneData *pInputScn)
{
    int DtNo;

    pDestScn->StageNo = pInputScn->StageNo;
    pDestScn->SceneNo = pInputScn->SceneNo;
    pDestScn->u.DriveAreaAry = DriveAreaDestWork;
    if ((unsigned int)pInputScn->DriveAreaNum > DRIVE_AREA_DEST_MAX) pInputScn->DriveAreaNum = DRIVE_AREA_DEST_MAX;
    pDestScn->DriveAreaNum = pInputScn->DriveAreaNum;
    pDestScn->Type = CSD_DIRECT;
    memset(DriveAreaDestWork, 0, sizeof DriveAreaDestWork);
    for (DtNo = 0; DtNo < pInputScn->DriveAreaNum; DtNo++) {
        CamAreaRefInfo *pRefInfo;
        CamDriveArea *pSrc;
        CamDriveArea *pDest;
        sgMat4 Mat;
        sgVec4 Vec;
        pRefInfo = &pInputScn->u.AreaRefInfoAry[DtNo];
        pSrc = pRefInfo->pSrcArea;
        pDest = &pDestScn->u.DriveAreaAry[DtNo];
        memcpy(pDest, pSrc, sizeof *pDest);

        Vec[0] = -pRefInfo->SrcRotCenterXYZ[0];
        Vec[1] = -pRefInfo->SrcRotCenterXYZ[1];
        Vec[2] = -pRefInfo->SrcRotCenterXYZ[2];
        sgMatrixRotY(Mat, sg_matrix_unit, pRefInfo->RotAngY);
        if (pRefInfo->NegX_Flag) sgVector3Scale(Mat[0], Mat[0], -1.0f);
        if (pRefInfo->NegZ_Flag) sgVector3Scale(Mat[2], Mat[2], -1.0f);
        Mat[3][0] = pRefInfo->AfterRotAddXYZ[0];
        Mat[3][1] = pRefInfo->AfterRotAddXYZ[1];
        Mat[3][2] = pRefInfo->AfterRotAddXYZ[2];
        sgMatrixRotVector3(Vec, Mat, Vec);
        sgVector3Add(Mat[3], Mat[3], Vec);

        matrix_mul_CamLineArea(&pDest->u.DriveArea, Mat, &pSrc->u.DriveArea);
        switch (pSrc->CamMvType) {
        case CAM_MV_CHASE: {
            CamMvChaseArg *pSrcChase = &pSrc->CamMvArg.Chase;
            CamMvChaseArg *pDestChase = &pDest->CamMvArg.Chase;
            matrix_mul_CamLineArea(&pDestChase->CamMoveArea, Mat, &pSrcChase->CamMoveArea);
            pDestChase->MakeView.ViewOrgAngXY[1] = angY_trans_by_CamAreaRefInfo(pSrcChase->MakeView.ViewOrgAngXY[1], pRefInfo);
            break;
        }
        case CAM_MV_LIMIT_ANGLE: {
            CamMvLimitAngleArg *pSrcLimAng = &pSrc->CamMvArg.LimAngle;
            CamMvLimitAngleArg *pDestLimAng = &pDest->CamMvArg.LimAngle;
            matrix_mul_CamLineArea(&pDestLimAng->CamMoveArea, Mat, &pSrcLimAng->CamMoveArea);
            Vec[0] = pSrcLimAng->Watch2CamVecXYZ[0];
            Vec[1] = 0.0f;
            Vec[2] = pSrcLimAng->Watch2CamVecXYZ[2];
            Vec[3] = 0.0f;
            sgMatrixMulVector(Vec, Mat, Vec);
            pDestLimAng->Watch2CamVecXYZ[0] = Vec[0];
            pDestLimAng->Watch2CamVecXYZ[2] = Vec[2];
            pDestLimAng->MakeView.ViewOrgAngXY[1] = angY_trans_by_CamAreaRefInfo(pSrcLimAng->MakeView.ViewOrgAngXY[1], pRefInfo);
            break;
        }
        case CAM_MV_CIRCUM: {
            CamMvCircumArg *pSrcCircum = &pSrc->CamMvArg.Circum;
            CamMvCircumArg *pDestCircum = &pDest->CamMvArg.Circum;
            Vec[0] = pSrcCircum->CenterPosXZ[0];
            Vec[1] = 0.0f;
            Vec[2] = pSrcCircum->CenterPosXZ[1];
            Vec[3] = 0.0f;                      /* so the center is turned but not moved */
            sgMatrixMulVector(Vec, Mat, Vec);
            pDestCircum->CenterPosXZ[0] = Vec[0];
            pDestCircum->CenterPosXZ[1] = Vec[2];
            break;
        }
        case CAM_MV_CMPRX_CIRCUM: {
            CamMvCmprxCircumArg *pSrcCmprx = &pSrc->CamMvArg.CmprxCircum;
            CamMvCmprxCircumArg *pDestCmprx = &pDest->CamMvArg.CmprxCircum;
            memcpy(pDestCmprx, pSrcCmprx, sizeof *pDestCmprx);
            break;
        }
        default:
            return;
        }
    }
}

// XBOX 0x00103210 PC 0x00501480
static void matrix_mul_CamLineArea(CamLineArea *pDestLineArea, float Mat[4][4], CamLineArea *pSrcLineArea)
{
    sgVec4 Vec;

    Vec[0] = pSrcLineArea->Pos0XYZ[0];
    Vec[1] = pSrcLineArea->Pos0XYZ[1];
    Vec[2] = pSrcLineArea->Pos0XYZ[2];
    Vec[3] = 1.0f;
    sgMatrixMulVector(Vec, Mat, Vec);
    pDestLineArea->Pos0XYZ[0] = Vec[0];
    pDestLineArea->Pos0XYZ[1] = Vec[1];
    pDestLineArea->Pos0XYZ[2] = Vec[2];
    Vec[0] = pSrcLineArea->Pos1XYZ[0];
    Vec[1] = pSrcLineArea->Pos1XYZ[1];
    Vec[2] = pSrcLineArea->Pos1XYZ[2];
    Vec[3] = 1.0f;
    sgMatrixMulVector(Vec, Mat, Vec);
    pDestLineArea->Pos1XYZ[0] = Vec[0];
    pDestLineArea->Pos1XYZ[1] = Vec[1];
    pDestLineArea->Pos1XYZ[2] = Vec[2];
}

// XBOX 0x001032d0 PC 0x00501520
static float angY_trans_by_CamAreaRefInfo(float SrcAngY, CamAreaRefInfo *pRefInfo)
{
    SrcAngY = sgMathAngleRegulateF(SrcAngY);
    if (pRefInfo->NegX_Flag) SrcAngY = -SrcAngY;
    if (pRefInfo->NegZ_Flag) {
        SrcAngY = -sgMathAngleRegulateF(SrcAngY - RAD(90.0f));
        SrcAngY = sgMathAngleRegulateF(SrcAngY + RAD(90.0f));
    }
    SrcAngY = sgMathAngleRegulateF(SrcAngY + pRefInfo->RotAngY);
    return SrcAngY;
}

/* where the player is, for finding his area */
static void CameraAnotherControlPos_Set(float *ControlPos) { sgVectorCopy(caW.ControlPos, ControlPos); }

/* the factor for the view angle: 1, down to 8/9 while the player runs, so that he is seen a little larger. pUseArea is not used */
// XBOX 0x00103350 PC 0x00501570
float CameraAnotherByPlayerMoveRate_AdjViewAngRate(CamDriveArea *pUseArea) { return 1.0f - caW.PlayerMoveRate * 0.11111111f; }

/* The last fight, scene 2 of the last stage: each time Eileen, on her way toward lower z, passes one of 21 places, the camera uses an area made for
   her ("ls02_Eileen2" to 4) for 0.43 seconds. Otherwise it uses the ordinary areas, or once all spears are in the monster another one. */
// XBOX 0x00103370 PC 0x00501590
static void LastStage_SetCameraDataNo(void)
{
    static float PrevElnZ = -10000.0f;
    static EileenChkCamData EileenChkAry[21] = {
        { 2630.0f, 2 }, { 2530.0f, 2 }, { 2430.0f, 2 }, { 2330.0f, 2 }, { 2230.0f, 2 }, { 2130.0f, 2 }, { 2030.0f, 2 }, { 1930.0f, 2 },
        { 1830.0f, 3 }, { 1730.0f, 3 }, { 1630.0f, 3 }, { 1530.0f, 3 }, { 1430.0f, 3 }, { 1330.0f, 3 }, { 1230.0f, 3 },
        { 1150.0f, 4 }, { 1070.0f, 4 }, { 1020.0f, 4 }, { 970.0f, 4 }, { 920.0f, 4 }, { 820.0f, 4 }
    };
    int ChkNo;
    sgVec4 ElnPos;
    EileenChkCamData *pChk;

    caW.EileenLookSubTimer -= sfSysEnvSPF();
    EileenGetPos(ElnPos);
    for (ChkNo = 0, pChk = EileenChkAry; ChkNo < 21; ChkNo++, pChk++) {
        float ChkZ;
        ChkZ = pChk->EileenZ;
        if (ElnPos[2] < ChkZ && PrevElnZ > ChkZ) {
            caW.EileenLookSubTimer = 0.43f;
            caW.CamUseDataNo = pChk->CamDataNo;
        }
    }
    PrevElnZ = ElnPos[2];
    if (caW.EileenLookSubTimer <= 0.0f) {
        caW.EileenLookSubTimer = 0.0f;
        if (EnemyCheckStuckAllSpears()) caW.CamUseDataNo = CAM_DATA_NO_SPEARS_STUCK;
        else caW.CamUseDataNo = 0;
    }
}

static void set_now_CamUseDataNo(int StageNo, int SceneNo)
{
    if (StageNo == GAME_STAGE_LAST && SceneNo == SCENE_LS02_CHAMBER) LastStage_SetCameraDataNo();
    else caW.CamUseDataNo = 0;
}

/* one frame */
// XBOX 0x00104200 PC 0x005025d0
void CameraAnotherMain(sfObj *obj)
{
    PlayerExtInfo *pPlayerIF;

    pPlayerIF = &player_ext_info[0];
    CameraAnotherControlPos_Set(pPlayerIF->pos);
    renewalPlayerMoveRate(&caW.PlayerMoveRate, pPlayerIF->move_speed);
    if (caW.pCamScene) {
        CamDriveArea *pKeepOldArea;
        int chg_cam_mode;
        int one_frame_mode;
        float PlayerPosMvLen;
        sgVec4 Vec;
        pKeepOldArea = caW.pUseArea;
        chg_cam_mode = 0;
        one_frame_mode = 0;
        sgVector3Sub(Vec, caW.PrevPlayerPos, pPlayerIF->pos);
        PlayerPosMvLen = sgVector3Length(Vec);
        if (PlayerPosMvLen > METER(1.4f)) {     /* he has been put somewhere else */
            chg_cam_mode = 1;
            one_frame_mode = 1;
        }

        set_now_CamUseDataNo(gamew.stage, gamew.scene);
        caW.pUseArea = get_renewal_use_CamDriveArea(caW.pUseArea, caW.ControlPos, caW.pCamScene, caW.CamUseDataNo);
        if (caW.FirstCamJumpTimes > 0) one_frame_mode = 1;
        if (caW.pUseArea != pKeepOldArea) {
            set_camera_another_engine_param(caW.pUseArea);
            chg_cam_mode = 1;
            if (!pKeepOldArea) one_frame_mode = 1;
            else if (pKeepOldArea->JumpCamMvAreaBit & caW.pUseArea->AreaBit) one_frame_mode = 1;
        }

        if (chg_cam_mode == 1) {
            CamDriveArea *pArea;
            pArea = caW.pUseArea;
            caW.CamMvFuncInfoAry[pArea->CamMvType].ChgTypeInitFunc(pArea, one_frame_mode);
        }
    } else caW.pUseArea = Dflt_OutDoorChase;

    caW.UseCamMvAreaNum = set_to_UseCamMvAreaAry(caW.pUseCamMvAreaAry, caW.pUseArea, caW.pCamScene);
    if (!caW.pUseArea) GameCameraChase_Main(0);
    else {
        CamDriveArea *pArea;
        pArea = caW.pUseArea;
        caW.CamMvFuncInfoAry[pArea->CamMvType].main_func(pArea);
    }

    SetAnalogPadForwordVector(gamew.current_camera_mtx, pPlayerIF, caW.FirstCamJumpTimes);
    sgVectorCopy(caW.PrevPlayerPos, pPlayerIF->pos);
    if (caW.FirstCamJumpTimes > 0) caW.FirstCamJumpTimes--;
}

static void set_camera_another_engine_param(CamDriveArea *pUseArea)
{
    if (!pUseArea) return;
    CameraEngine_SetCameraHitRadius(pUseArea->ColideCamRadius);
}

/* the nearer area wins, unless the other one has a higher priority and the player is inside it */
/* (No copy of its own in the Xbox program; the PC has it at 0x5017a0. Every beginning of this file's range, 0x103190 to 0x104440, is another
   function's, so its user holds its instructions.) */
static int UseNewAreaFlag_by_DistanceFromControlPos_and_AreaPrioriry(float NewDist, int NewPriority, float DesidedDist, int DesidedPriority)
{
    if (NewDist < DesidedDist) {
        if (NewPriority >= DesidedPriority || DesidedDist > 0.0f) return 1;
    } else {
        if (NewPriority > DesidedPriority && NewDist <= 0.0f) return 1;
    }
    return 0;
}

/* The area to use now: of those of the set NowAbalableDataNo whose own question (UseThisCheckFunc) says yes, the one that suits best. The area in use
   is not asked again, and keeps an advantage of 40 cm over areas the camera cannot also move in. */
// XBOX 0x00103b50 PC 0x00501ed0
static CamDriveArea *get_renewal_use_CamDriveArea(CamDriveArea *pUseArea, float *ControlPos, CamSceneData *pCamScene, int NowAbalableDataNo)
{
    int AreaNo;
    CamDriveArea *pOtherArea;

    if (!pCamScene) return 0;
    make_DistFromControlPos_and_NearestLinePos_of_all_CamDriveArea(ControlPos, caW.pCamScene);
    if (pUseArea && pUseArea->DataNo != NowAbalableDataNo) pUseArea = 0;

    pOtherArea = 0;                             /* the best of all areas but the one in use */
    for (AreaNo = 0; AreaNo < pCamScene->DriveAreaNum; AreaNo++) {
        CamDriveArea *pArea;
        pArea = &pCamScene->u.DriveAreaAry[AreaNo];
        if (pArea == pUseArea) continue;
        if (pArea->DataNo != NowAbalableDataNo) continue;
        if (pArea->UseThisCheckFunc && !pArea->UseThisCheckFunc()) continue;
        if (!pUseArea && !pOtherArea) {
            pOtherArea = pArea;
            continue;
        }
        if (pUseArea && (pUseArea->InhibitChgAreaBit & pArea->AreaBit)) continue;
        if (!pOtherArea) {
            pOtherArea = pArea;
            continue;
        }
        if (UseNewAreaFlag_by_DistanceFromControlPos_and_AreaPrioriry(pArea->DistFromControlPos, pArea->AreaPriority,
                pOtherArea->DistFromControlPos, pOtherArea->AreaPriority)) pOtherArea = pArea;
    }

    if (!pUseArea) return pOtherArea;
    if (!pOtherArea) return pUseArea;
    {
        float NowUseAreaDist;
        NowUseAreaDist = pUseArea->DistFromControlPos;
        if (!(pUseArea->ConvineCamMvAreaBit & pOtherArea->AreaBit)) NowUseAreaDist -= METER(0.4f);
        if (UseNewAreaFlag_by_DistanceFromControlPos_and_AreaPrioriry(pOtherArea->DistFromControlPos, pOtherArea->AreaPriority, NowUseAreaDist,
                pUseArea->AreaPriority)) return pOtherArea;
    }
    return pUseArea;
}

/* how far ControlPos is from each area (0 or less: inside) */
// XBOX 0x001034d0 PC 0x005017f0
static void make_DistFromControlPos_and_NearestLinePos_of_all_CamDriveArea(float *ControlPos, CamSceneData *pCamScene)
{
    int AreaNo;

    if (!pCamScene) return;
    for (AreaNo = 0; AreaNo < pCamScene->DriveAreaNum; AreaNo++) {
        CamDriveArea *pArea;
        sgVec4 NearestAreaPos;
        pArea = &pCamScene->u.DriveAreaAry[AreaNo];
        if (pArea->UseThisCheckFunc && !pArea->UseThisCheckFunc()) continue;
        pArea->DistFromControlPos = FilterCameraMove_CalcAreaNearestPos(NearestAreaPos, ControlPos, pArea->u.DriveArea.Pos0XYZ,
            pArea->u.DriveArea.Pos1XYZ, pArea->u.DriveArea.Radius, pArea->u.DriveArea.CylinderMode != 0.0f);
        pArea->NearestLinePosXYZ[0] = NearestAreaPos[0];
        pArea->NearestLinePosXYZ[1] = NearestAreaPos[1];
        pArea->NearestLinePosXYZ[2] = NearestAreaPos[2];
    }
}

/* the areas the camera may move in: the player's own and those that go with it. Gives their number. */
// XBOX 0x00103590 PC 0x005018b0
static int set_to_UseCamMvAreaAry(CamDriveArea **pUseCamMvAreaAry, CamDriveArea *pUseArea, CamSceneData *pCamScene)
{
    int AreaNo;
    int SetAreaNum;

    if (!pCamScene || !pUseArea) return 0;
    for (AreaNo = 0, SetAreaNum = 0; AreaNo < pCamScene->DriveAreaNum; AreaNo++) {
        CamDriveArea *pArea;
        pArea = &pCamScene->u.DriveAreaAry[AreaNo];
        if (pArea == pUseArea || (pArea->AreaBit & pUseArea->ConvineCamMvAreaBit)) {
            pUseCamMvAreaAry[SetAreaNum] = pArea;
            SetAreaNum++;
        }
    }
    return SetAreaNum;
}

/* Which way the player walks when the stick is pushed forward. Normally away from the camera; but when the camera jumps or turns quickly, the
   old direction stays for a while (KeepFwdVecDownTimer, seconds) as long as the stick is held as it was, and during the last second it changes slowly
   to the new one. So he does not turn round only because the picture did. */
// MATCH: the block of the three stick vectors, which their places in the stack show, and the two zeros written behind the other two numbers.
// XBOX 0x00103cc0 PC 0x00502040
static void SetAnalogPadForwordVector(float CamMatPtr[4][4], PlayerExtInfo *pPlayerIF, unsigned int ResetKeepValFlag)
{
    sgVec4 SetAnalogPadFwdVec;

    caW.KeepFwdVecDownTimer -= sfSysEnvSPF();
    if (caW.KeepFwdVecDownTimer < 0.0f) caW.KeepFwdVecDownTimer = 0.0f;

    /* The scene has just begun: forward is what lets him go on in the direction he faces, with the stick as it is held now. */
    if (ResetKeepValFlag) {
        float AnlgX;
        float AnlgY;
        float AnlgLen;
        float AnlgRollAng;
        caW.KeepFwdVecDownTimer = 1.6f;
        sgVectorCopy(caW.KeepCamMat[0], CamMatPtr[0]);
        sgVectorCopy(caW.KeepCamMat[1], CamMatPtr[1]);
        sgVectorCopy(caW.KeepCamMat[2], CamMatPtr[2]);
        AnlgX = PlayerUIGetAnalogLX(0);
        AnlgY = PlayerUIGetAnalogLY(0);
        AnlgLen = sgMathSqrtF(AnlgX * AnlgX + AnlgY * AnlgY);                  /* not used */
        AnlgRollAng = sgMathAtan2F(AnlgX, -AnlgY);
        caW.KeepAnalogPadLX = PlayerUIGetAnalogLX(0);
        caW.KeepAnalogPadLY = PlayerUIGetAnalogLY(0);
        caW.KeepPadFwdVec[0] = sgMathSinF(pPlayerIF->dir - AnlgRollAng);
        caW.KeepPadFwdVec[1] = 0.0f;
        caW.KeepPadFwdVec[2] = sgMathCosF(pPlayerIF->dir - AnlgRollAng);
    /* Has the camera turned by more than 45 degrees since the last frame (it jumped), or does it turn quickly? Then the old direction is kept. */
    } else {
        float AxisDotVal[3];
        AxisDotVal[0] = sgVector3Dot(CamMatPtr[0], caW.KeepCamMat[0]);
        AxisDotVal[1] = sgVector3Dot(CamMatPtr[1], caW.KeepCamMat[1]);
        AxisDotVal[2] = sgVector3Dot(CamMatPtr[2], caW.KeepCamMat[2]);
        if (AxisDotVal[0] < 0.71f || AxisDotVal[1] < 0.71f || AxisDotVal[2] < 0.71f) caW.KeepFwdVecDownTimer = 1.8f;
        else {
            sgVec4 OmegaVec;
            float Omega;
            float Timer;
            CameraEngine_GetCameraOmegaVector(OmegaVec);
            Omega = sgVector3Length(OmegaVec);
            Timer = (Omega - RAD(90.0f)) / (RAD(170.0f) - RAD(90.0f));         /* 0 at 90 degrees a second, 1 at 170 */
            if (Timer < 0.0f) Timer = 0.0f;
            else if (Timer > 1.8f) Timer = 1.8f;
            if (Timer > caW.KeepFwdVecDownTimer) caW.KeepFwdVecDownTimer = Timer;
        }
    }

    if (caW.KeepFwdVecDownTimer == 0.0f) {      /* away from the camera */
        sgVec4 Vec;
        sgVector3Scale(caW.KeepPadFwdVec, CamMatPtr[2], 1.0f - CamMatPtr[2][1] * CamMatPtr[2][1]);
        sgVector3Scale(Vec, CamMatPtr[1], -CamMatPtr[2][1]);
        sgVector3Add(caW.KeepPadFwdVec, caW.KeepPadFwdVec, Vec);
        caW.KeepPadFwdVec[1] = caW.KeepPadFwdVec[3] = 0.0f;
        sgVector3Normalize(caW.KeepPadFwdVec, caW.KeepPadFwdVec);
        PlayerUISetCameraZ(caW.KeepPadFwdVec);
    } else {                                    /* the old direction, unless the stick has been moved */
        float AdjLen;
        {
            sgVec4 NowPadVec;
            sgVec4 OldPadVec;
            sgVec4 DiffPadVec;
            float DiffPadLen;
            NowPadVec[0] = PlayerUIGetAnalogLX(0);
            NowPadVec[2] = -PlayerUIGetAnalogLY(0);
            NowPadVec[1] = 0.0f;
            OldPadVec[0] = caW.KeepAnalogPadLX;
            OldPadVec[2] = -caW.KeepAnalogPadLY;
            OldPadVec[1] = 0.0f;
            sgVectorSub(DiffPadVec, NowPadVec, OldPadVec);
            DiffPadLen = sgVector3Length(DiffPadVec);
            if (DiffPadLen > 0.7f) caW.KeepFwdVecDownTimer = 0.0f;
        }

        if (caW.KeepFwdVecDownTimer <= 0.0f) {
            caW.KeepFwdVecDownTimer = 0.0f;
            AnarogPadForwardVector(SetAnalogPadFwdVec, CamMatPtr);
        } else if (caW.KeepFwdVecDownTimer < 1.0f) {
            sgVec4 CorrectFwdVec;
            float CorrectRate;
            CorrectRate = 1.0f - caW.KeepFwdVecDownTimer;
            AnarogPadForwardVector(CorrectFwdVec, CamMatPtr);
            sgVector3Scale(CorrectFwdVec, CorrectFwdVec, CorrectRate);
            sgVector3Scale(SetAnalogPadFwdVec, caW.KeepPadFwdVec, 1.0f - CorrectRate);
            sgVector3Add(SetAnalogPadFwdVec, SetAnalogPadFwdVec, CorrectFwdVec);
        } else sgVectorCopy(SetAnalogPadFwdVec, caW.KeepPadFwdVec);
        /* BUG (original): the root of the length, so the vector is shorter than 1 while two directions are mixed. PlayerUISetCameraZ takes that for a
           camera that looks down on him: he walks more slowly then, the more so the more the two differ. */
        AdjLen = sgMathSqrtF(sgVector3Length(SetAnalogPadFwdVec)) + 0.00001f;
        sgVector3Scale(SetAnalogPadFwdVec, SetAnalogPadFwdVec, 1.0f / AdjLen);
        PlayerUISetCameraZ(SetAnalogPadFwdVec);
    }
    if (caW.KeepFwdVecDownTimer == 0.0f) {
        caW.KeepAnalogPadLX = PlayerUIGetAnalogLX(0);
        caW.KeepAnalogPadLY = PlayerUIGetAnalogLY(0);
    }
    sgMatrixCopy(caW.KeepCamMat, CamMatPtr);
}

/* away from the camera, on the floor */
/* (No copy of its own in the Xbox program; the PC has it at 0x501910. As above: SetAnalogPadForwordVector holds its instructions.) */
static void AnarogPadForwardVector(float *FwdVec, float CamMatPtr[4][4])
{
    sgVector3Cross(FwdVec, CamMatPtr[0], sg_vector_unit_y);
    FwdVec[1] = 0.0f;
    FwdVec[3] = 0.0f;
    sgVector3Normalize(FwdVec, FwdVec);
}

/* Gives in AdjCamMvVec a movement that brings the camera back toward the areas it may move in, by 3/10 of the way. Returns 0 if it is in one, or if
   there is none. Only chase and lim_angle ask this, so there is always at least their own area. */
// XBOX 0x001035e0 PC 0x00501960
int CameraAnotherAdjustCameraInLineArea(float *AdjCamMvVec, float *CamPos)
{
    int AreaNo;
    float MinDist;
    sgVec4 MinDistLinePos;

    MinDist = 20000000.0f;
    sgVectorCopy(AdjCamMvVec, sg_vector_zero);
    if (!caW.UseCamMvAreaNum) return 0;
    for (AreaNo = 0; AreaNo < caW.UseCamMvAreaNum; AreaNo++) {
        CamLineArea *pCamMvLArea;
        float Dist;
        sgVec4 RetPos;
        switch (caW.pUseCamMvAreaAry[AreaNo]->CamMvType) {
        case CAM_MV_CHASE:
            pCamMvLArea = &caW.pUseCamMvAreaAry[AreaNo]->CamMvArg.Chase.CamMoveArea;
            break;
        case CAM_MV_LIMIT_ANGLE:
            pCamMvLArea = &caW.pUseCamMvAreaAry[AreaNo]->CamMvArg.LimAngle.CamMoveArea;
            break;
        default:
            continue;
        }
        Dist = FilterCameraMove_CalcAreaNearestPos(RetPos, CamPos, pCamMvLArea->Pos0XYZ, pCamMvLArea->Pos1XYZ, pCamMvLArea->Radius,
            pCamMvLArea->CylinderMode != 0.0f);
        if (Dist < MinDist) {
            MinDist = Dist;
            sgVectorCopy(MinDistLinePos, RetPos);
        }
        if (Dist < 0.0f) {
            sgVectorCopy(AdjCamMvVec, sg_vector_zero);
            return 0;
        }
    }

    if (MinDist == 20000000.0f) sgVectorCopy(AdjCamMvVec, sg_vector_zero);              /* never, see above; a return is missing here */
    if (MinDist < 0.0f) {
        sgVectorCopy(AdjCamMvVec, sg_vector_zero);
        return 0;
    }
    {
        sgVec4 Pos2LineDir;
        sgVector3Sub(Pos2LineDir, MinDistLinePos, CamPos);
        sgVector3Normalize(Pos2LineDir, Pos2LineDir);
        sgVector3Scale(AdjCamMvVec, Pos2LineDir, 0.3f * MinDist);
    }
    return 1;
}

/* goes to 1 while the player runs (faster than 3.5 m a second, the weapon not raised), and back to 0 about three times as fast */
// XBOX 0x00103740 PC 0x00501b50
static void renewalPlayerMoveRate(float *pPlayerMoveRate, float PlayerMvSpdVal)
{
    float add_rate;

    if (PlayerMvSpdVal >= METER(3.5f) && !GamePadChk(0, KEY_FIGHTING_POSE)) {
        add_rate = 0.6f * sfSysEnvSPF();
        add_rate *= 0.3f + 0.7f * (1.0f - *pPlayerMoveRate);
    } else {
        add_rate = -3.0f * sfSysEnvSPF();
        add_rate *= 0.1f + 0.9f * *pPlayerMoveRate;
    }
    *pPlayerMoveRate += add_rate;
    if (*pPlayerMoveRate > 1.0f) *pPlayerMoveRate = 1.0f;
    else if (*pPlayerMoveRate < 0.0f) *pPlayerMoveRate = 0.0f;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
