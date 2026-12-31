/* sh4/game/gamemain/camera/game_camera_another_chase.c: the camera that follows the player from behind and above, held in a ring round him.

   In every frame GameCameraChase_Main works out where the camera should go (Chase_makeCamTgtPosByControlCircle) and what it should look at
   (Chase_makeWatchTgtPos), and the engine moves it there. The button KEY_SEARCHVIEW puts it straight behind the player; a jump is followed by about a
   second of its movement, calculated at once, so that it has come to rest when it is seen. pArea 0, or an area with radius 0 for the ring, has
   its own meaning: default values, and a camera that stays where it is. */
#include "game_camera.h"
#include "camera_funcs.h"
#include "enemy.h"

typedef struct {
    int CalcOnlySubCounter;                     /* 00 after a jump: frames to calculate at once, so that the camera has come to rest */
    float MaxSpdZeroSubTimer;                   /* 04 seconds until a camera with nothing to do stands still */
    float IdialPlayer2CamY;                     /* 08 the camera's height over the player; the y axis points down */
    float MoveAddCamY;                          /* 0c more of it when he moves; nothing reads it */
    float Player2WatchTgtY;                     /* 10 never set, so 0 */
    float AreaViewAng;                          /* 14 */
    float CamRollAng;                           /* 18 */
} ChaseCamWork;
static ChaseCamWork CcW;

#define CHASE_CALC_FRAMES ((int)(1.1f / sfSysEnvSPF()))         /* 1.1 seconds */
#define CHASE_DEFAULT_VIEW_ANG RAD(63.0f)
#define CHASE_DEFAULT_CAM_Y (-434.0f)           /* 2.17 m over the player */
#define CHASE_MAX_SPEED METER(10.0f)            /* a second */
#define CHASE_WALL_CHECK METER(2.3f)            /* how far a jump looks for walls behind the player and beside him */
#define CHASE_SIDE_WALL 340.0f                  /* 1.7 m: a wall beside him that is nearer than this moves the place of a jump */

static void Chase_SetPlayer2CamY(float IdialPlayer2CamY, unsigned int UseMoveChgFunc);
static void Chase_makeCamTgtPosByControlCircle(float *RenewalCamTgtPos, float *NowCamTgtPos, CamDriveArea *pArea, float *PlayerPos,
    float PlayerAngY, float *PlayerMovedSpd, int FightingPoseFlag);
static void Chase_makeWatchTgtPos(float *RenewalWatchTgtPos, float *NowCamPos, float *PlayerPos, float PlayerAngY, float *PlayerMovedSpdVec,
    sfObj *pAimTgtObj, float Player2WatchTgtY, int LookEnemyFlag);
static int calc_chk_line_hit_len(float *pLen, sgPlane *pPlane, sgLine *pChkLine);
static void Chase_makeCamTgtPos_BehindPlayer_WhenJump(float *NewCamTgtPos, float AddPlayerY, PlayerExtInfo *pPlayerIF);
float view_player2enemy_rate(void);

/* JumpModeFlag 1: at once, 0: the camera moves there */
// XBOX 0x00104df0 PC 0x00503250
static void jump_camera_behind_player(PlayerExtInfo *pPlayerIF, CamDriveArea *pArea, unsigned int JumpModeFlag)
{
    sgVec4 CamPos_InMvArea;
    sgVec4 CamPos;
    sgVec4 WatchPos;

    Chase_makeCamTgtPos_BehindPlayer_WhenJump(CamPos, CcW.IdialPlayer2CamY, pPlayerIF);
    if (!pArea) sgVectorCopy(CamPos_InMvArea, CamPos);
    else {
        CamLineArea *pLArea;
        pLArea = &pArea->CamMvArg.Chase.CamMoveArea;
        FilterCameraMove_CalcAreaNearestPos(CamPos_InMvArea, CamPos, pLArea->Pos0XYZ, pLArea->Pos1XYZ, pLArea->Radius, pLArea->CylinderMode != 0.0f);
    }
    Chase_makeWatchTgtPos(WatchPos, CamPos_InMvArea, pPlayerIF->pos, pPlayerIF->dir, pPlayerIF->moved_speed, PlayerInfoGetTargetEnemyObj(0),
        CcW.Player2WatchTgtY, 0);
    CameraEngine_SetCameraPosition(CamPos_InMvArea, !JumpModeFlag);
    CameraEngine_SetWatchPosition(WatchPos, !JumpModeFlag);
}

// XBOX 0x00104aa0 PC 0x00502f20
void GameCameraChase_SceneInit(void)
{
    memset(&CcW, 0, sizeof CcW);
    CcW.AreaViewAng = CHASE_DEFAULT_VIEW_ANG;
    CameraEngine_SetViewAngle(CcW.AreaViewAng);
    CameraEngine_SetCameraHitRadius(METER(1.0f));
    CameraEngine_SetCameraCeilingKeepDist(METER(0.6f));
    CameraEngine_SetCameraFloorKeepDist(METER(1.0f));
    Chase_SetPlayer2CamY(CHASE_DEFAULT_CAM_Y, 1);
}

// XBOX 0x00104ec0 PC 0x00503330
void GameCameraChase_ChangeTypeInit(CamDriveArea *pArea, int Chg1FrameMode)
{
    if (!pArea) {
        CcW.AreaViewAng = CHASE_DEFAULT_VIEW_ANG;
        Chase_SetPlayer2CamY(CHASE_DEFAULT_CAM_Y, 1);
    } else {
        CcW.AreaViewAng = pArea->CamViewAng;
        CameraEngine_SetCameraHitRadius(pArea->ColideCamRadius);
        Chase_SetPlayer2CamY(pArea->CamMvArg.Chase.Player2CamY, 1);
    }
    if (Chg1FrameMode == 1) {
        CcW.CalcOnlySubCounter = CHASE_CALC_FRAMES;
        jump_camera_behind_player(&player_ext_info[0], pArea, Chg1FrameMode);
    }
}

static void Chase_SetPlayer2CamY(float IdialPlayer2CamY, unsigned int UseMoveChgFunc)
{
    CcW.IdialPlayer2CamY = IdialPlayer2CamY;
    if (UseMoveChgFunc) CcW.MoveAddCamY = 0.05263158f * IdialPlayer2CamY;
    else CcW.MoveAddCamY = 0.0f;
}

/* The engine calls this before it moves the camera: keeps the movement in the areas the camera may move in. lim_angle uses it too. */
// XBOX 0x00104440 PC 0x005028f0
void ChaseAdjustCamTgtMoveFunc(float *CamTgtMvVec, float *PreMvCamTgtPos, float MaxMvLen)
{
    sgVec4 MovedPos;
    sgVec4 AdjMvVec;

    sgVector3Add(MovedPos, PreMvCamTgtPos, CamTgtMvVec);
    if (CameraAnotherAdjustCameraInLineArea(AdjMvVec, MovedPos)) {
        float len;
        sgVector3Add(CamTgtMvVec, CamTgtMvVec, AdjMvVec);
        len = sgVectorLength(CamTgtMvVec);
        if (len > MaxMvLen) sgVector3Scale(CamTgtMvVec, CamTgtMvVec, MaxMvLen / len);
    }
}

/* One frame. After a jump the loop runs CHASE_CALC_FRAMES times more; else once. */
// XBOX 0x00104f60 PC 0x005033c0
void GameCameraChase_Main(CamDriveArea *pArea)
{
    PlayerExtInfo *pPlayerIF;
    float dt;                                   /* never read */
    sgVec4 NowCamPos;
    sgVec4 NowCamTgtPos;
    sgVec4 SetCamTgtPos;
    sgVec4 SetWatchTgtPos;
    sgMatrixPtr CamMatPtr;
    float Player2WatchTgtY;
    sgVec4 Vec;
    int JumpCameraTrigger;
    int TrampleEnemyFlag;

    pPlayerIF = &player_ext_info[0];
    dt = sfSysEnvSPF();
    JumpCameraTrigger = 0;

    /* an attack without the button that raises the weapon: then the camera also looks at the enemy */
    if (!GamePadChk(0, KEY_FIGHTING_POSE) && pPlayerIF->status == PLAYER_STAT_ATTACK) TrampleEnemyFlag = 1;
    else TrampleEnemyFlag = 0;

    if (!pArea) {
        Player2WatchTgtY = METER(-0.9f);
        CameraEngine_SetViewRotBaseMatrix(0.0f, 0.0f);
        CameraEngine_SetViewLimitAngleWidth(CAM_NO_ANGLE_LIMIT, CAM_NO_ANGLE_LIMIT);
        CameraEngine_SetViewLimitAngMoveRate(1.0f, 1.0f);
        CameraEngine_SetAdjustCamTgtMoveFunc(0);
    } else {
        CamMakeView *pMkView;
        pMkView = &pArea->CamMvArg.Chase.MakeView;
        Player2WatchTgtY = pMkView->WatchPlayerY;
        CameraEngine_SetViewRotBaseMatrix(pMkView->ViewOrgAngXY[0], pMkView->ViewOrgAngXY[1]);
        CameraEngine_SetViewLimitAngleWidth(CAM_NO_ANGLE_LIMIT, CAM_NO_ANGLE_LIMIT);
        CameraEngine_SetViewLimitAngMoveRate(1.0f, 1.0f);
        CameraEngine_SetAdjustCamTgtMoveFunc(ChaseAdjustCamTgtMoveFunc);
    }

    if (GamePadChkTrg(0, KEY_SEARCHVIEW) && !CameraEngine_BypassCameraUseFlag()) {
        JumpCameraTrigger = 1;
        CcW.CalcOnlySubCounter = CHASE_CALC_FRAMES;
    }

    for (;;) {
        int FightingPoseFlag;

        /* where the camera is now, or where it jumps to */
        if (!JumpCameraTrigger) {
            CameraEngine_GetCameraTargetPosition(NowCamTgtPos);
            CameraEngine_GetCameraPosition(NowCamPos);
        } else {
            Chase_makeCamTgtPos_BehindPlayer_WhenJump(NowCamTgtPos, CcW.IdialPlayer2CamY, pPlayerIF);
            if (pArea) {
                CamLineArea *pLArea;
                pLArea = &pArea->CamMvArg.Chase.CamMoveArea;
                FilterCameraMove_CalcAreaNearestPos(NowCamTgtPos, NowCamTgtPos, pLArea->Pos0XYZ, pLArea->Pos1XYZ, pLArea->Radius,
                    pLArea->CylinderMode != 0.0f);
            }
            sgVectorCopy(NowCamPos, NowCamTgtPos);
            CameraEngine_SetCameraPosition(NowCamTgtPos, 0);
        }
        {
            float FloorKeepDist;
            float ViewAngRate;
            FloorKeepDist = METER(1.5f);
            CameraEngine_SetCameraFloorKeepDist(FloorKeepDist);
            ViewAngRate = CameraAnotherByPlayerMoveRate_AdjViewAngRate(pArea);
            CameraEngine_SetViewAngle(CcW.AreaViewAng * ViewAngRate);
        }

        /* where it should go, what it should look at, and what the right stick adds to that */
        FightingPoseFlag = GamePadChk(0, KEY_FIGHTING_POSE);
        if (!JumpCameraTrigger) Chase_makeCamTgtPosByControlCircle(SetCamTgtPos, NowCamTgtPos, pArea, pPlayerIF->pos, pPlayerIF->dir,
            pPlayerIF->moved_speed, FightingPoseFlag);
        else sgVectorCopy(SetCamTgtPos, NowCamTgtPos);
        Chase_makeWatchTgtPos(SetWatchTgtPos, NowCamPos, pPlayerIF->pos, pPlayerIF->dir, pPlayerIF->moved_speed, PlayerInfoGetTargetEnemyObj(0),
            Player2WatchTgtY, FightingPoseFlag || TrampleEnemyFlag);
        {
            float side_ang;
            float up_ang;
            side_ang = RAD(16.0f) * GamePadGetAnalogRX(0);
            up_ang = RAD(15.0f) * -GamePadGetAnalogRY(0);
            FilterCameraMove_SearchView(SetWatchTgtPos, SetWatchTgtPos, NowCamPos, side_ang, up_ang);
        }
        CcW.CamRollAng = 0.0f;
        CameraEngine_SetRollAngle(CcW.CamRollAng, 1);
        CameraEngine_SetControlAngY(pPlayerIF->dir);
        CameraEngine_SetCameraPosition(SetCamTgtPos, 1);
        CameraEngine_SetWatchPosition(SetWatchTgtPos, !JumpCameraTrigger);

        /* The camera stands still when for 0.6 seconds the player has not moved and it has little to do itself: it is slow, and it is not
           backing away from a player who is too near. */
        {
            float CamSpdVal;
            float ToPlayerDist;
            float ToPlayerSpdDot;
            sgVec4 CamSpd;
            CameraEngine_GetCameraSpeed(CamSpd);
            CamSpdVal = sgVector3Length(CamSpd);
            sgVector3Sub(Vec, pPlayerIF->pos, SetCamTgtPos);
            ToPlayerDist = sgVector3Length(Vec);
            ToPlayerSpdDot = sgVector3Dot(CamSpd, Vec);
            if (pPlayerIF->moved_speed[0] != 0.0f || pPlayerIF->moved_speed[2] != 0.0f || CcW.CalcOnlySubCounter > 0 || CamSpdVal > METER(1.3f)
                || (ToPlayerSpdDot < -0.2f && ToPlayerDist < METER(1.8f))) CcW.MaxSpdZeroSubTimer = 0.6f;
            else {
                CcW.MaxSpdZeroSubTimer -= sfSysEnvSPF();
                if (CcW.MaxSpdZeroSubTimer < 0.0f) CcW.MaxSpdZeroSubTimer = 0.0f;
            }
            if (CcW.MaxSpdZeroSubTimer == 0.0f) CameraEngine_SetCameraMaxSpeed(0.0f);
            else CameraEngine_SetCameraMaxSpeed(CHASE_MAX_SPEED);
        }

        {
            float NearPlayerFwdMul;             /* faster when the camera is before the player, so that he does not walk into it */
            float Dist;
            float DotVal;
            sgVector3Sub(Vec, SetCamTgtPos, pPlayerIF->pos);
            Dist = sgVector3Length(Vec);
            sgVectorScale(Vec, Vec, 1.0f / Dist);
            DotVal = sgMathSinF(pPlayerIF->dir) * Vec[0] + sgMathCosF(pPlayerIF->dir) * Vec[2];
            DotVal = 0.5f + 0.5f * DotVal;
            NearPlayerFwdMul = 1.0f + (METER(10.0f) - Dist) * DotVal * DotVal * 2.0f / METER(10.0f);
            if (NearPlayerFwdMul < 1.0f) NearPlayerFwdMul = 1.0f;
            CameraEngine_SetCameraAccel(METER(6.0f) * NearPlayerFwdMul);
        }

        CamMatPtr = CameraEngine_CalcCameraMatrix(1);
        if (CcW.CalcOnlySubCounter <= 0) break;
        JumpCameraTrigger = 0;
        CcW.CalcOnlySubCounter--;
    }
    GameCameraMatrixSet(CamMatPtr);
}

/* Where the camera should go: held in a ring round the player (FilterCameraMove_MakeCamSpeedByControleCircle). Its inner edge is counted from a point
   fwd_ofs before him, its outer edge from one that moves forward the more he turns toward the camera, up to the same fwd_ofs. */
// XBOX 0x001044c0 PC 0x00502990
static void Chase_makeCamTgtPosByControlCircle(float *RenewalCamTgtPos, float *NowCamTgtPos, CamDriveArea *pArea, float *PlayerPos,
    float PlayerAngY, float *PlayerMovedSpd, int FightingPoseFlag)
{
    sgVec4 ControlSpd;
    float radius;
    float fwd_ofs;

    if (pArea) {
        radius = pArea->CamMvArg.Chase.ControlCamCircleRadius;
        fwd_ofs = pArea->CamMvArg.Chase.ControlCamCircleFwdOffset;
    } else {
        radius = METER(5.0f);
        fwd_ofs = METER(1.0f);
    }
    if (radius <= 0.0f) {                       /* a camera that stays where it is */
        sgVectorCopy(RenewalCamTgtPos, NowCamTgtPos);
        return;
    }
    {
        float CamMaxSpd;                        /* never read */
        sgVec4 NowCamSpd;
        sgVec4 MvVec;
        sgVec4 CntpetleCirclePos;
        sgVec4 CntfugalCirclePos;
        float CTgt2PAng;
        float CntpetleOfsAng;
        float DistRate;
        CamMaxSpd = CameraEngine_GetCameraMaxSpeed();
        CameraEngine_GetCameraSpeed(NowCamSpd);
        sgVectorCopy(CntpetleCirclePos, PlayerPos);
        CTgt2PAng = sgMathAtan2F(PlayerPos[0] - NowCamTgtPos[0], PlayerPos[2] - NowCamTgtPos[2]);
        CntpetleOfsAng = sgMathAngleRegulateF(PlayerAngY - CTgt2PAng);
        DistRate = 0.5f * (1.0f - sgMathCosF(CntpetleOfsAng));
        CntpetleCirclePos[0] += DistRate * sgMathSinF(PlayerAngY) * fwd_ofs;
        CntpetleCirclePos[1] += CcW.IdialPlayer2CamY;
        CntpetleCirclePos[2] += DistRate * sgMathCosF(PlayerAngY) * fwd_ofs;
        sgVectorCopy(CntfugalCirclePos, PlayerPos);
        CntfugalCirclePos[0] += fwd_ofs * sgMathSinF(PlayerAngY);
        CntfugalCirclePos[1] += CcW.IdialPlayer2CamY;
        CntfugalCirclePos[2] += fwd_ofs * sgMathCosF(PlayerAngY);
        FilterCameraMove_MakeCamSpeedByControleCircle(ControlSpd, NowCamTgtPos, NowCamSpd, CHASE_MAX_SPEED, CntpetleCirclePos, CntfugalCirclePos,
            fwd_ofs, PlayerMovedSpd, radius, PlayerAngY, FightingPoseFlag);
        sgVector3Scale(MvVec, ControlSpd, sfSysEnvSPF());
        sgVector3Add(RenewalCamTgtPos, NowCamTgtPos, MvVec);
    }
}

/* What the camera looks at: a point 1 m beyond the player, as the camera sees him; when it is nearer to him than 1.8 m and he is slow, up to 1 m
   more, toward where he looks. With LookEnemyFlag a point between him and the enemy he aims at, or 1.2 m before him if there is none. */
// XBOX 0x00104b30 PC 0x00502f80
static void Chase_makeWatchTgtPos(float *RenewalWatchTgtPos, float *NowCamPos, float *PlayerPos, float PlayerAngY, float *PlayerMovedSpdVec,
    sfObj *pAimTgtObj, float Player2WatchTgtY, int LookEnemyFlag)
{
    if (LookEnemyFlag) {
        if (!pAimTgtObj) {
            float LookFwdDist;
            LookFwdDist = METER(1.2f);
            RenewalWatchTgtPos[0] = PlayerPos[0] + LookFwdDist * sgMathSinF(PlayerAngY);
            RenewalWatchTgtPos[1] = PlayerPos[1] + Player2WatchTgtY;
            RenewalWatchTgtPos[2] = PlayerPos[2] + LookFwdDist * sgMathCosF(PlayerAngY);
        } else {
            sgVec4 PlayerWatchPos;
            sgVec4 TgtEnPos;
            sgVec4 P2TgtEnVec;
            float TgtEnDist;                    /* never read */
            sgVec4 Vec;
            float P2ERate;
            sgVectorCopy(PlayerWatchPos, PlayerPos);
            PlayerWatchPos[1] += Player2WatchTgtY;
            EnemyObjGetTargetPos(pAimTgtObj, TgtEnPos);
            TgtEnPos[1] += METER(-0.3f);
            sgVectorSub(P2TgtEnVec, TgtEnPos, PlayerWatchPos);
            TgtEnDist = sgVector3Length(P2TgtEnVec);
            P2ERate = view_player2enemy_rate();
            sgVector3Scale(Vec, P2TgtEnVec, P2ERate);
            sgVector3Add(RenewalWatchTgtPos, PlayerWatchPos, Vec);
        }
        return;
    }

    {
        float Cam2PlayerXZDist;
        float PlayerSpdVal;
        sgVec4 Cam2PlayerVec;
        PlayerSpdVal = sgVector3Length(PlayerMovedSpdVec);
        sgVector3Sub(Cam2PlayerVec, PlayerPos, NowCamPos);
        Cam2PlayerVec[1] = 0.0f;
        Cam2PlayerXZDist = sgVector3Length(Cam2PlayerVec);
        RenewalWatchTgtPos[1] = PlayerPos[1] + Player2WatchTgtY;
        RenewalWatchTgtPos[3] = 1.0f;
        if (Cam2PlayerXZDist == 0.0f) {
            RenewalWatchTgtPos[0] = PlayerPos[0] + METER(1.0f) * sgMathSinF(PlayerAngY);
            RenewalWatchTgtPos[2] = PlayerPos[2] + METER(1.0f) * sgMathCosF(PlayerAngY);
        } else {
            float TooNearRate;
            float LookFwdAngY;
            float LookFwdDist;
            float Cam2PlayerAngY;
            float DiffAngY;
            Cam2PlayerAngY = sgMathAtan2F(Cam2PlayerVec[0], Cam2PlayerVec[2]);
            DiffAngY = sgMathAngleRegulateF(sgMathAngleRegulateF(PlayerAngY) - sgMathAngleRegulateF(Cam2PlayerAngY));
            TooNearRate = (METER(1.8f) - Cam2PlayerXZDist) / METER(1.8f);
            if (TooNearRate < 0.0f) TooNearRate = 0.0f;
            if (PlayerSpdVal > 500.0f) TooNearRate = 0.0f;
            else if (PlayerSpdVal > 200.0f) TooNearRate *= (500.0f - PlayerSpdVal) / 300.0f;
            LookFwdAngY = Cam2PlayerAngY + TooNearRate * DiffAngY;
            LookFwdDist = METER(1.0f) * TooNearRate;
            RenewalWatchTgtPos[0] = PlayerPos[0] + LookFwdDist * sgMathSinF(LookFwdAngY);
            RenewalWatchTgtPos[2] = PlayerPos[2] + LookFwdDist * sgMathCosF(LookFwdAngY);
            RenewalWatchTgtPos[0] += METER(1.0f) * sgMathSinF(Cam2PlayerAngY);
            RenewalWatchTgtPos[2] += METER(1.0f) * sgMathCosF(Cam2PlayerAngY);
        }
    }
}

/* Gives in *pLen how far it is along the line to the first wall. Returns 0 if there is none; *pLen is then CHASE_WALL_CHECK. */
static int calc_chk_line_hit_len(float *pLen, sgPlane *pPlane, sgLine *pChkLine)
{
    int HitFlag;

    HitFlag = sfMaphitHybTestLineFrontHitPlane(pChkLine, pPlane);
    if (!HitFlag) *pLen = CHASE_WALL_CHECK;
    else {
        int OkFlag;
        OkFlag = IntersectLineAndPlane(pLen, pChkLine, pPlane);
        if (!OkFlag) *pLen = METER(0.2f);
    }
    return HitFlag;
}

/* The place for a jump: AddPlayerY over the player and nearly 40 cm behind him. If there is a wall within 1.7 m beside him, up to 1 m further back, and
   to the side, toward the middle between the walls; never through a wall. What it measures straight behind him is not used. */
// MATCH: AdjBackVec and AdjBackLen in one block of their own, which reaches to the function's end: their places in the stack and the end of the function show it.
// XBOX 0x001046d0 PC 0x00502b90
static void Chase_makeCamTgtPos_BehindPlayer_WhenJump(float *NewCamTgtPos, float AddPlayerY, PlayerExtInfo *pPlayerIF)
{
    sgLine ChkLine;
    float ForwdSinVal;
    float ForwdCosVal;
    int BackHitFlag;
    float BackHitLen;
    float RightHitLen;
    float LeftHitLen;
    sgPlane BackHitPlane;
    sgPlane DummyPlane;
    float BackDistFromPlayer;
    float RightDistFromPlayer;

    ForwdSinVal = sgMathSinF(pPlayerIF->dir);
    ForwdCosVal = sgMathCosF(pPlayerIF->dir);
    sgVectorCopy(ChkLine.start, pPlayerIF->pos);
    ChkLine.start[1] += AddPlayerY;
    ChkLine.start[3] = 0.0f;
    ChkLine.end[0] = ChkLine.start[0] - CHASE_WALL_CHECK * ForwdSinVal;
    ChkLine.end[1] = ChkLine.start[1];
    ChkLine.end[2] = ChkLine.start[2] - CHASE_WALL_CHECK * ForwdCosVal;
    BackHitFlag = calc_chk_line_hit_len(&BackHitLen, &BackHitPlane, &ChkLine);

    ChkLine.end[0] = ChkLine.start[0] + CHASE_WALL_CHECK * ForwdCosVal;
    ChkLine.end[1] = ChkLine.start[1];
    ChkLine.end[2] = ChkLine.start[2] - CHASE_WALL_CHECK * ForwdSinVal;
    calc_chk_line_hit_len(&RightHitLen, &DummyPlane, &ChkLine);
    ChkLine.end[0] = ChkLine.start[0] - CHASE_WALL_CHECK * ForwdCosVal;
    ChkLine.end[1] = ChkLine.start[1];
    ChkLine.end[2] = ChkLine.start[2] + CHASE_WALL_CHECK * ForwdSinVal;
    calc_chk_line_hit_len(&LeftHitLen, &DummyPlane, &ChkLine);
    if (RightHitLen < CHASE_SIDE_WALL || LeftHitLen < CHASE_SIDE_WALL) {
        float AddDist;
        float MinSideLen;
        MinSideLen = RightHitLen < LeftHitLen ? RightHitLen : LeftHitLen;
        AddDist = METER(1.0f) * (CHASE_SIDE_WALL - MinSideLen) / CHASE_SIDE_WALL;
        if (AddDist < 0.0f) AddDist = 0.0f;
        BackDistFromPlayer = METER(0.4f) + AddDist;
        RightDistFromPlayer = 0.5f * (RightHitLen - LeftHitLen);
    } else {
        BackDistFromPlayer = METER(0.4f);
        RightDistFromPlayer = 0.0f;
    }

    {
        sgVec4 AdjBackVec;
        float AdjBackLen;
        int AdjBackHitFlag;
        float Rate;

        AdjBackVec[0] = -ForwdSinVal * BackDistFromPlayer + ForwdCosVal * RightDistFromPlayer;
        AdjBackVec[1] = 0.0f;
        AdjBackVec[2] = -ForwdCosVal * BackDistFromPlayer - ForwdSinVal * RightDistFromPlayer;
        sgVector3Add(ChkLine.end, ChkLine.start, AdjBackVec);
        AdjBackHitFlag = calc_chk_line_hit_len(&AdjBackLen, &DummyPlane, &ChkLine);
        if (AdjBackHitFlag) {
            Rate = AdjBackLen / sgVector3Length(AdjBackVec);
            BackDistFromPlayer *= Rate;
            RightDistFromPlayer *= Rate;
        } else Rate = 1.0f;
        Rate *= 0.93f;
        sgVector3Scale(AdjBackVec, AdjBackVec, Rate);
        sgVectorCopy(NewCamTgtPos, ChkLine.start);
        sgVector3Add(NewCamTgtPos, NewCamTgtPos, AdjBackVec);
    }
}

/* how far to look toward the enemy, from 0 (at the player) to 1, by the weapon in his hand */
// XBOX 0x00104a20 PC 0x00502ea0
float view_player2enemy_rate(void)
{
    switch (player_ext_info[0].weapon_kind) {
    case ITEM_EMPTY:
        return 0.0f;
    default:
        return 0.0f;
    case ITEM_HANDGUN: case ITEM_REVOLVER:
        return 0.75f;
    case ITEM_IRON_PIPE: case ITEM_CUTTER_KNIFE: case ITEM_METAL_BAT: case ITEM_DRIVER: case ITEM_DRIVER_BROKEN: case ITEM_SPOON:
    case ITEM_SPOON_BROKEN: case ITEM_MID_MASHY: case ITEM_MID_MASHY_BROKEN: case ITEM_MASHY_IRON: case ITEM_MASHY_IRON_BROKEN: case ITEM_MASHY:
    case ITEM_MASHY_BROKEN: case ITEM_SPADE_MASHY: case ITEM_SPADE_MASHY_BROKEN: case ITEM_MASHY_NIBLICK: case ITEM_MASHY_NIBLICK_BROKEN:
    case ITEM_PITCHER: case ITEM_PITCHER_BROKEN: case ITEM_NIBLICK: case ITEM_NIBLICK_BROKEN: case ITEM_PITCHING_WEDGE:
    case ITEM_PITCHING_WEDGE_BROKEN: case ITEM_SAND_WEDGE: case ITEM_SAND_WEDGE_BROKEN: case ITEM_PUTTER: case ITEM_PUTTER_BROKEN:
    case ITEM_WINE_BOTTLE: case ITEM_WINE_BOTTLE_BROKEN: case ITEM_SCOOP: case ITEM_RUSTY_HATCHET: case ITEM_PICK_OF_DESPAIR: case ITEM_STUN_GUN:
    case ITEM_SPRAY: case ITEM_CLUB: case ITEM_CHAIN_SAW:
        return 0.6f;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
