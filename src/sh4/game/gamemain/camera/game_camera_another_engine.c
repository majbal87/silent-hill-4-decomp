/* sh4/game/gamemain/camera/game_camera_another_engine.c: the engine of the camera that follows the player. The other files say where the camera
   should be and what it should look at (CameraEngine_Set...); CameraEngine_CalcCameraMatrix moves it there by one frame, smoothly, keeps
   it out of the walls and returns its matrix.

   There are three places. CamInputTgtPos is where the others want the camera. CamRealTgtPos follows it with a limited speed and goes round the
   walls. CamPos, the camera itself, follows CamRealTgtPos, speeding up and slowing down. The view turns after WatchTgtPos in the same way.

   Keeping out of the walls: adjustMoveVectorByBgObstacle notes the walls that the camera's shape touches (ObstPolygon_AddData), sorts them by the
   direction in which they push, and AdjustMoveVector_EscapeFromObstacles changes the movement so that it leads out. */
#include "game_camera.h"
#include "camera_funcs.h"

/* How far is it to turn from direction b to direction a? From -180 to 180 degrees. STAND-IN: both sides in brackets */
#define ANGLE_DIFF(a, b) sgMathAngleRegulateF((a) - (b))

typedef struct {                                /* a wall near the camera */
    sgPolygon *pPoly;                           /* 00 */
    int Type;                                   /* 04 what of the wall is nearest: see sgPolygonNearestPointAndType; nothing reads it */
    float InvadeDist;                           /* 08 how far the camera is in it */
    float PrsAngY;                              /* 0c the direction it pushes the camera, as an angle */
    sgVec4 PrsXZDir;                            /* 10 and as a vector of length 1 */
} BgObstPolygon;                                /* 0x20 bytes */
#define OBST_POLY_MAX 32

typedef struct {
    int BypassCamUseFlag;                       /* 000 1: for this frame the next two are used instead */
    sgMat4 BypassView2WldMat;                   /* 010 */
    float BypassViewAng;                        /* 050 */
    sgMat4 View2WldMat;                         /* 060 */
    float ViewAng;                              /* 0a0 */
    float RollTgtAng;                           /* 0a4 how far the picture is to lean to one side ... */
    float RollOmega;                            /* 0a8 */
    float RollAng;                              /* 0ac ... and how far it does now */
    float CameraHitRadius;                      /* 0b0 0: walls, floor and ceiling do not matter */
    float CeilingKeepDist;                      /* 0b4 how far it stays from the ceiling and the floor */
    float FloorKeepDist;                        /* 0b8 */
    float CamMaxSpd;                            /* 0bc */
    float CamAccelVal;                          /* 0c0 */
    void (*AdjCamTgtMvVecFunc)(float *, float *, float);        /* 0c4 */
    sgVec4 TgtPosAddMvVec;                      /* 0d0 not used */
    sgVec4 CamInputTgtPos;                      /* 0e0 see the head of the file */
    sgVec4 CamRealTgtPos;                       /* 0f0 */
    sgVec4 CamPos;                              /* 100 */
    sgVec4 CamSpd;                              /* 110 */
    float ControlAngY;                          /* 120 the player's direction; nothing reads it */
    sgVec4 WatchTgtPos;                         /* 130 */
    sgVec4 ViewVec;                             /* 140 where the camera looks, length 1 */
    sgVec4 ViewOmegaVec;                        /* 150 the turning speed FilterCameraMove_ViewSmooth works with ... */
    sgVec4 CamOmegaVec;                         /* 160 ... and the one that came out of it, radians a second */
    sgVec4 ViewDownVec;                         /* 170 */
    float ViewOrgAngX;                          /* 180 the middle of the directions in which it may look ... */
    float ViewOrgAngY;                          /* 184 */
    float ViewLimAngWidthX;                     /* 188 ... and how wide they are */
    float ViewLimAngWidthY;                     /* 18c */
    float ViewLimAngMvRateX;                    /* 190 */
    float ViewLimAngMvRateY;                    /* 194 */
    BgObstPolygon ObstPolyAry[OBST_POLY_MAX];   /* 1a0 */
    int ObstPolyNum;                            /* 5a0 */
} CameraEngineWork;                             /* 0x5b0 bytes */
static CameraEngineWork ceW;

static void CalcOmegaVectorFromTwoVectors(float *OmegaVec, float *RotVec, float *PrevVec);
static int shortMoveVecWhenInBgObstacle(float *MvVec, float *CamTgtPos);
static void adjustMoveVectorByBgObstacle(float *MvVec, int HitCheckWarpedCircleFlag, float MinMvLen, float *CenterPos, float XZHitDist,
    float CeilingKeepDist, float FloorKeepDist, float *WatchTgtPos);
static void get_floor_and_ceiling_y(float *pFloorY, float *pCeilingY, float *ChkPos, float ChkDist);
static void obstacleObstPolygon_Init(void);
static void ObstPolygon_AddData(sgPolygon *pPoly, float BasisCamAreaRadius, float *Center, float *WarpDirVec);
static void construct_BgObstPolygon(BgObstPolygon *pObstPoly, sgPolygon *pPoly, float InvadeDist, float *PrsXZDir, int Type);
static void make_press_angle_order_of_ObstPolyIdx(int *ObstPolyIdxOrderAry, int ObstPolyNum, BgObstPolygon *ObstPolyAry);
static unsigned int AdjustMoveVector_EscapeFromObstacles(float *MvVec, int ObstPolyNum, BgObstPolygon *ObstPolyAry, int *ObstPolyIdxOrderAry,
    float XZHitDist, float MinMvLen);
static void adjust_move_vec_repulsion_from_wall(float *MvVec, float *WallNormal, float MinMvFromWall);
static void make_vector_from_invade_dist_to_two_walls(float *EscMvVec, float L_WallInvadeDist, float R_WallInvadeDist, float *L_AngDir,
    float *R_AngDir, float *L_PrsXZDir);

// PC 0x00505160
void CameraEngine_StageInit(void)
{
    memset(&ceW, 0, sizeof ceW);
    CameraEngine_SetViewRotBaseMatrix(0.0f, 0.0f);
    ceW.ViewVec[0] = ceW.ViewVec[1] = ceW.ViewVec[3] = 0.0f;
    ceW.ViewVec[2] = 1.0f;
    ceW.ViewDownVec[0] = ceW.ViewDownVec[2] = ceW.ViewDownVec[3] = 0.0f;
    ceW.ViewDownVec[1] = 1.0f;
    ceW.ViewAng = RAD(63.0f);
}

/* Where does a line that comes from the front of a plane meet it? Returns 1 and gives in *pDist how far that is from the line's start, or returns 0.
   The line's end does not count. */
// PC 0x005042d0
int IntersectLineAndPlane(float *pDist, sgLine *pLine, sgPlane *pPlane)
{
    sgVec4 LineDir;
    float Start2PlaneDist;
    float DotVal;

    Start2PlaneDist = pPlane->abcd[0] * pLine->start[0] + pPlane->abcd[1] * pLine->start[1] + pPlane->abcd[2] * pLine->start[2] + pPlane->abcd[3];
    sgVector3Sub(LineDir, pLine->end, pLine->start);
    sgVector3Normalize(LineDir, LineDir);
    DotVal = sgVector3Dot(LineDir, pPlane->abcd);
    if (DotVal < 0.0000001f && DotVal > -0.0000001f) {
        if (Start2PlaneDist < 0.0000001f && Start2PlaneDist >= 0.0f) {
            *pDist = 0.0f;
            return 1;
        }
        return 0;
    }
    if (DotVal < 0.0f) {
        *pDist = -Start2PlaneDist / DotVal;
        return 1;
    }
    return 0;
}

/* ---------------------------------------------------------------- a camera used instead for one frame ("bypass") */

// PC 0x005043e0
unsigned int CameraEngine_BypassCameraUseFlag(void) { return ceW.BypassCamUseFlag != 0; }

// PC 0x005043f0
void CameraEngine_SetBypassCamera(float *CamPos, float *WatchPos, float ViewAng)
{
    sgVec4 ViewVec;
    sgVec4 DownVec;
    float CosX;

    ceW.BypassCamUseFlag = 1;
    ceW.BypassViewAng = ViewAng;
    sgVectorSub(ViewVec, WatchPos, CamPos);
    sgVector3Normalize(ViewVec, ViewVec);
    CosX = sgMathSqrtF(ViewVec[0] * ViewVec[0] + ViewVec[2] * ViewVec[2]);
    DownVec[0] = -ViewVec[1] * ViewVec[0] / CosX;
    DownVec[1] = CosX;
    DownVec[2] = -ViewVec[1] * ViewVec[2] / CosX;
    sgVector3Cross(ceW.BypassView2WldMat[0], DownVec, ViewVec);
    sgVectorCopy(ceW.BypassView2WldMat[1], DownVec);
    sgVectorCopy(ceW.BypassView2WldMat[2], ViewVec);
    sgVectorCopy(ceW.BypassView2WldMat[3], CamPos);
    ceW.BypassView2WldMat[0][3] = 0.0f;
    ceW.BypassView2WldMat[1][3] = 0.0f;
    ceW.BypassView2WldMat[2][3] = 0.0f;
    ceW.BypassView2WldMat[3][3] = 1.0f;
}

/* AngX above 0: it looks up */
// PC 0x00504590
void CameraEngine_SetBypassCameraByAngle(float *CamPos, float AngX, float AngY, float ViewAng)
{
    sgVec4 WatchPos;

    WatchPos[0] = sgMathCosF(AngX) * sgMathSinF(AngY);
    WatchPos[1] = -sgMathSinF(AngX);
    WatchPos[2] = sgMathCosF(AngX) * sgMathCosF(AngY);
    WatchPos[3] = 1.0f;
    sgVector3Add(WatchPos, WatchPos, CamPos);
    CameraEngine_SetBypassCamera(CamPos, WatchPos, ViewAng);
}

/* leans the picture; call it after one of the two above */
// PC 0x00504630
void CameraEngine_SetBypassCameraRoll(float RollAng)
{
    sgMat4 RollMat;
    sgMatrixRotZ(RollMat, sg_matrix_unit, RollAng);
    sgMatrixMul(ceW.BypassView2WldMat, ceW.BypassView2WldMat, RollMat);
}

/* ---------------------------------------------------------------- what the camera is told */

// PC 0x00504670
void CameraEngine_SetCameraHitRadius(float CameraHitRadius) { ceW.CameraHitRadius = CameraHitRadius; }
// PC 0x00504680
float CameraEngine_GetCameraHitRadius(void) { return ceW.CameraHitRadius; }

// PC 0x00504690
float CameraEngine_SetCameraCeilingKeepDist(float CeilingKeepDist)
{
    float PrevDist = ceW.CeilingKeepDist;
    ceW.CeilingKeepDist = CeilingKeepDist;
    return PrevDist;
}

// PC 0x005046a0
float CameraEngine_SetCameraFloorKeepDist(float FloorKeepDist)
{
    float PrevDist = ceW.FloorKeepDist;
    ceW.FloorKeepDist = FloorKeepDist;
    return PrevDist;
}

// PC 0x005046c0
void *CameraEngine_SetAdjustCamTgtMoveFunc(void (*AdjCamTgtMvVecFunc)(float *, float *, float))
{
    void *PrevFunc = ceW.AdjCamTgtMvVecFunc;
    ceW.AdjCamTgtMvVecFunc = AdjCamTgtMvVecFunc;
    return PrevFunc;
}

// PC 0x005046d0
void CameraEngine_SetCameraMaxSpeed(float CamMaxSpd) { ceW.CamMaxSpd = CamMaxSpd; }
// PC 0x005046e0
float CameraEngine_GetCameraMaxSpeed(void) { return ceW.CamMaxSpd; }
// PC 0x005046f0
void CameraEngine_SetCameraAccel(float CamAccelVal) { ceW.CamAccelVal = CamAccelVal; }
// PC 0x00504700
void CameraEngine_GetCameraSpeed(float *Vec) { sgVectorCopy(Vec, ceW.CamSpd); }

/* ContinueMvMode 1: the camera moves there, 0: it jumps there. Pos 0: the place it was told before. */
// PC 0x00504730
void CameraEngine_SetCameraPosition(float *Pos, unsigned int ContinueMvMode)
{
    if (Pos) {
        ceW.CamInputTgtPos[0] = Pos[0];
        ceW.CamInputTgtPos[1] = Pos[1];
        ceW.CamInputTgtPos[2] = Pos[2];
        ceW.CamInputTgtPos[3] = 1.0f;
    }
    if (!ContinueMvMode) {
        sgVectorCopy(ceW.CamRealTgtPos, ceW.CamInputTgtPos);
        sgVectorCopy(ceW.CamPos, ceW.CamRealTgtPos);
        sgVectorCopy(ceW.CamSpd, sg_vector_zero);
        sgVectorCopy(ceW.ViewOmegaVec, sg_vector_zero);
        sgVectorCopy(ceW.CamOmegaVec, sg_vector_zero);
    }
}

// PC 0x00504850
void CameraEngine_GetCameraTargetPosition(float *RealTgtPos) { sgVectorCopy(RealTgtPos, ceW.CamRealTgtPos); }
// PC 0x00504880
void CameraEngine_GetCameraPosition(float *Pos) { sgVectorCopy(Pos, ceW.CamPos); }

// PC 0x005048b0
float CameraEngine_SetControlAngY(float ControlAngY)
{
    float PrevAng = ceW.ControlAngY;
    ceW.ControlAngY = ControlAngY;
    return PrevAng;
}

// PC 0x005048d0
void CameraEngine_SetViewRotBaseMatrix(float ViewOrgAngX, float ViewOrgAngY) { ceW.ViewOrgAngX = ViewOrgAngX; ceW.ViewOrgAngY = ViewOrgAngY; }

// PC 0x005048f0
void CameraEngine_SetViewLimitAngleWidth(float LimAngWidthX, float LimAngWidthY)
{
    ceW.ViewLimAngWidthX = LimAngWidthX;
    ceW.ViewLimAngWidthY = LimAngWidthY;
}

// PC 0x00504910
void CameraEngine_SetViewLimitAngMoveRate(float ViewLimAngMvRateX, float ViewLimAngMvRateY)
{
    ceW.ViewLimAngMvRateX = ViewLimAngMvRateX;
    ceW.ViewLimAngMvRateY = ViewLimAngMvRateY;
}

/* the same for what it looks at; here Pos must not be 0 when it jumps */
// PC 0x00504930
void CameraEngine_SetWatchPosition(float *Pos, unsigned int ContinueMvMode)
{
    if (Pos) {
        ceW.WatchTgtPos[0] = Pos[0];
        ceW.WatchTgtPos[1] = Pos[1];
        ceW.WatchTgtPos[2] = Pos[2];
        ceW.WatchTgtPos[3] = 1.0f;
    }
    if (!ContinueMvMode) {
        sgVectorSub(ceW.ViewVec, Pos, ceW.CamPos);
        sgVector3Normalize(ceW.ViewVec, ceW.ViewVec);
        sgVectorCopy(ceW.ViewOmegaVec, sg_vector_zero);
        sgVectorCopy(ceW.CamOmegaVec, sg_vector_zero);
    }
}

// PC 0x00504a20
void CameraEngine_GetViewVector(float *Vec) { sgVectorCopy(Vec, ceW.ViewVec); }
// PC 0x00504a50
void CameraEngine_GetCameraOmegaVector(float *OmegaVec) { sgVectorCopy(OmegaVec, ceW.CamOmegaVec); }

/* TargetMode 1: the picture turns there, 0: at once */
// PC 0x00504a80
void CameraEngine_SetRollAngle(float Ang, unsigned int TargetMode)
{
    ceW.RollTgtAng = Ang;
    if (!TargetMode) {
        ceW.RollOmega = 0.0f;
        ceW.RollAng = Ang;
    }
}

// PC 0x00504ab0
void CameraEngine_SetViewAngle(float Ang) { ceW.ViewAng = Ang; }
// PC 0x00504ac0
float CameraEngine_GetViewAngle(void) { return ceW.ViewAng; }

/* ---------------------------------------------------------------- one frame of the camera */

/* Moves the camera by one frame and returns its matrix, or the bypass camera's. HitCheckWarpedCircleFlag: see ObstPolygon_AddData. */
// PC 0x00506270
sgMatrixPtr CameraEngine_CalcCameraMatrix(int HitCheckWarpedCircleFlag)
{
    float dt;                                   /* never read */
    sgMat4 ViewRotBaseMat;

    dt = sfSysEnvSPF();
    if (ceW.BypassCamUseFlag) GameCameraViewAngleSet(ceW.BypassViewAng);
    else GameCameraViewAngleSet(ceW.ViewAng);

    /* The middle of the directions in which it may look. Up and down it is not ViewOrgAngX itself: it is 0 while the thing looked at lies less than a
       quarter of that angle up or down, or on the other side, and grows to it from there. */
    {
        float SetOrgAngX;
        sgVec4 Vec;
        float WatchAngX;
        float MaxLimAngX;
        float MinLimAngX;
        sgVector3Sub(Vec, ceW.WatchTgtPos, ceW.CamPos);
        WatchAngX = sgMathAtan2F(-Vec[1], sgMathSqrtF(Vec[0] * Vec[0] + Vec[2] * Vec[2]));
        if (WatchAngX * ceW.ViewOrgAngX < 0.0f) SetOrgAngX = 0.0f;
        else if (sgMathAbsF(WatchAngX) < sgMathAbsF(0.25f * ceW.ViewOrgAngX)) SetOrgAngX = 0.0f;
        else if (sgMathAbsF(WatchAngX) > sgMathAbsF(ceW.ViewOrgAngX)) SetOrgAngX = ceW.ViewOrgAngX;
        else SetOrgAngX = (WatchAngX - 0.25f * ceW.ViewOrgAngX) / 0.75f;
        MaxLimAngX = ceW.ViewOrgAngX + 0.5f * ceW.ViewLimAngWidthX;
        MinLimAngX = ceW.ViewOrgAngX - 0.5f * ceW.ViewLimAngWidthX;
        if (SetOrgAngX > MaxLimAngX) SetOrgAngX = MaxLimAngX;
        if (SetOrgAngX < MinLimAngX) SetOrgAngX = MinLimAngX;
        FilterCameraMove_MakeViewRotBaseMatrix(ViewRotBaseMat, SetOrgAngX, ceW.ViewOrgAngY);
    }

    /* CamRealTgtPos: toward CamInputTgtPos, kept in the areas and out of the walls */
    {
        sgVec4 RealTgtMvVec;
        {
            sgVec4 DiffVec;
            float DiffLen;
            float RealTgtMaxSpd;
            RealTgtMaxSpd = 0.9f * ceW.CamMaxSpd;
            sgVector3Sub(DiffVec, ceW.CamInputTgtPos, ceW.CamRealTgtPos);
            DiffLen = sgVector3Length(DiffVec);
            if (DiffLen == 0.0f) sgVectorCopy(RealTgtMvVec, sg_vector_zero);
            else if (DiffLen < RealTgtMaxSpd * sfSysEnvSPF()) sgVectorCopy(RealTgtMvVec, DiffVec);
            else sgVectorScale(RealTgtMvVec, DiffVec, RealTgtMaxSpd / DiffLen * sfSysEnvSPF());
        }
        if (ceW.AdjCamTgtMvVecFunc) ceW.AdjCamTgtMvVecFunc(RealTgtMvVec, ceW.CamRealTgtPos, ceW.CamMaxSpd * sfSysEnvSPF());
        if (ceW.CameraHitRadius > 0.0f) {
            shortMoveVecWhenInBgObstacle(RealTgtMvVec, ceW.CamRealTgtPos);
            adjustMoveVectorByBgObstacle(RealTgtMvVec, HitCheckWarpedCircleFlag, METER(2.0f) * sfSysEnvSPF(), ceW.CamRealTgtPos, ceW.CameraHitRadius,
                ceW.CeilingKeepDist, ceW.FloorKeepDist, ceW.WatchTgtPos);
            shortMoveVecWhenInBgObstacle(RealTgtMvVec, ceW.CamRealTgtPos);
            sgVector3Add(ceW.CamRealTgtPos, ceW.CamRealTgtPos, RealTgtMvVec);
            sgVector3Copy(RealTgtMvVec, sg_vector_zero);
            ceW.CamRealTgtPos[3] = 1.0f;
        } else sgVector3Add(ceW.CamRealTgtPos, ceW.CamRealTgtPos, RealTgtMvVec);
    }

    /* the camera after it */
    FilterCameraMove_CameraSmooth(ceW.CamSpd, ceW.CamPos, ceW.CamRealTgtPos, ceW.CamMaxSpd, ceW.CamAccelVal, 1.6f * ceW.CamAccelVal, 15.0f);
    ceW.CamPos[3] = 1.0f;

    /* the direction of the view */
    {
        static float arg[3] = { RAD(540.0f), RAD(500.0f), 0.5f };                   /* greatest turning speed, its growth, drag */
        sgVec4 PrevViewVec;
        sgVectorCopy(PrevViewVec, ceW.ViewVec);
        FilterCameraMove_ViewSmooth(ceW.ViewVec, ceW.ViewOmegaVec, ceW.WatchTgtPos, ceW.CamPos, arg[0], arg[1], arg[2]);
        FilterCameraMove_LimitViewAngleXY(ceW.ViewVec, -0.5f * ceW.ViewLimAngWidthX, 0.5f * ceW.ViewLimAngWidthX, -0.5f * ceW.ViewLimAngWidthY,
            0.5f * ceW.ViewLimAngWidthY, ceW.ViewLimAngMvRateX, ceW.ViewLimAngMvRateY, ViewRotBaseMat);
        CalcOmegaVectorFromTwoVectors(ceW.CamOmegaVec, ceW.ViewVec, PrevViewVec);
    }

    /* the lean to one side: 60 degrees a second at most, less when it is nearer than 30 degrees */
    {
        float Diff2TgtAng;
        float LimOmega;
        Diff2TgtAng = ceW.RollTgtAng - ceW.RollAng;
        Diff2TgtAng = sgMathAngleRegulateF(Diff2TgtAng);
        LimOmega = RAD(60.0f) / RAD(30.0f) * Diff2TgtAng;
        if (LimOmega > RAD(60.0f)) LimOmega = RAD(60.0f);
        else if (LimOmega < -RAD(60.0f)) LimOmega = -RAD(60.0f);
        if (Diff2TgtAng >= 0.0f) {
            ceW.RollOmega += RAD(80.0f) * sfSysEnvSPF();
            if (ceW.RollOmega > LimOmega) ceW.RollOmega = LimOmega;
        } else {
            ceW.RollOmega -= RAD(80.0f) * sfSysEnvSPF();
            if (ceW.RollOmega < LimOmega) ceW.RollOmega = LimOmega;
        }
        ceW.RollAng += ceW.RollOmega * sfSysEnvSPF();
    }

    /* the matrix */
    {
        sgVec4 EXV;
        sgMat4 RollEffectMat;
        sgVector3Cross(EXV, ViewRotBaseMat[1], ceW.ViewVec);
        sgVector3Normalize(EXV, EXV);
        sgVector3Cross(ceW.ViewDownVec, ceW.ViewVec, EXV);
        sgMatrixRotZ(RollEffectMat, sg_matrix_unit, ceW.RollAng);
        sgVector3Cross(ceW.View2WldMat[0], ceW.ViewDownVec, ceW.ViewVec);
        ceW.View2WldMat[0][3] = 0.0f;
        sgVectorCopy(ceW.View2WldMat[1], ceW.ViewDownVec);
        sgVectorCopy(ceW.View2WldMat[2], ceW.ViewVec);
        sgVectorCopy(ceW.View2WldMat[3], ceW.CamPos);
        sgMatrixMul(ceW.View2WldMat, ceW.View2WldMat, RollEffectMat);
    }

    if (ceW.BypassCamUseFlag) {
        ceW.BypassCamUseFlag = 0;
        return ceW.BypassView2WldMat;
    }
    return ceW.View2WldMat;
}

/* the turning speed that turned PrevVec into RotVec in this frame */
// PC 0x00504ad0
static void CalcOmegaVectorFromTwoVectors(float *OmegaVec, float *RotVec, float *PrevVec)
{
    sgVec4 CrsVec;
    float SinVal;
    float CosVal;

    sgVector3Cross(CrsVec, RotVec, PrevVec);
    SinVal = sgVector3Length(CrsVec);
    CosVal = sgVectorDot(RotVec, PrevVec);
    if (SinVal == 0.0f && CosVal > 0.0f) sgVectorCopy(OmegaVec, sg_vector_zero);
    else {
        float RotRad;
        RotRad = sgMathAtan2F(SinVal, CosVal);
        sgVector3Scale(OmegaVec, CrsVec, RotRad / (SinVal * sfSysEnvSPF()));
    }
}

/* ---------------------------------------------------------------- keeping out of the walls */

/* Shortens a movement that would go through a wall. Returns 0 if CamTgtPos is inside something solid already; nobody asks for that. */
// PC 0x00504bf0
static int shortMoveVecWhenInBgObstacle(float *MvVec, float *CamTgtPos)
{
    __declspec(align(16)) sgLine ChkLine;
    __declspec(align(16)) sgPlane Plane;
    int HitFlag;
    float MvLen;
    float Dist;

    if (sfMaphitBSPTestPoint(CamTgtPos) == 1) return 0;
    MvLen = sgVector3Length(MvVec);
    if (MvLen == 0.0f) return 1;
    sgVectorCopy(ChkLine.start, CamTgtPos);
    sgVector3Add(ChkLine.end, CamTgtPos, MvVec);
    HitFlag = sfMaphitHybTestLineFrontHitPlane(&ChkLine, &Plane);
    if (HitFlag && IntersectLineAndPlane(&Dist, &ChkLine, &Plane) == 1) sgVector3Scale(MvVec, MvVec, 0.9f * (Dist / MvLen));
    return 1;
}

/* Changes the movement MvVec from CenterPos so that the camera's shape comes out of the walls near it, and stays off floor and ceiling. MinMvLen: how
   far it is pushed away from a wall at most, in this frame, when it moves along that wall. */
// PC 0x00506030
static void adjustMoveVectorByBgObstacle(float *MvVec, int HitCheckWarpedCircleFlag, float MinMvLen, float *CenterPos, float XZHitDist,
    float CeilingKeepDist, float FloorKeepDist, float *WatchTgtPos)
{
    {
        __declspec(align(16)) sgSphere ObstChkBall;
        int ChkPolyNum;
        int PolyNo;
        float MvLen;
        MvLen = sgVector3Length(MvVec);
        sgVector3Set(ObstChkBall.center, CenterPos[0], CenterPos[1], CenterPos[2]);
        ObstChkBall.center[3] = 1.0f;
        ObstChkBall.radius = 1.5f * XZHitDist + (MvLen > MinMvLen ? MvLen : MinMvLen);
        ChkPolyNum = sfMaphitTestSphere(&ObstChkBall);
        obstacleObstPolygon_Init();
        for (PolyNo = 0; PolyNo < ChkPolyNum; PolyNo++) {
            sgPolygon *pPoly;
            __declspec(align(16)) sgPlane Plane;
            float DotVal;
            pPoly = sfMaphitTestResultPolygon(PolyNo);
            sgPolygonGetPlane(pPoly, &Plane);
            if (sgPlaneDistance(&Plane, CenterPos) < 0.0f) continue;       /* its back */
            DotVal = sgVector3Dot(Plane.abcd, sg_vector_unit_y);
            if (sgMathAbsF(DotVal) < 0.3f) {                                                /* a wall, not a floor */
                sgVec4 WatchTgtDirVec;
                float *WarpDirVecPtr;
                if (HitCheckWarpedCircleFlag) {
                    sgVector3Sub(WatchTgtDirVec, WatchTgtPos, CenterPos);
                    WatchTgtDirVec[3] = 0.0f;
                    sgVector3Normalize(WatchTgtDirVec, WatchTgtDirVec);
                    WarpDirVecPtr = WatchTgtDirVec;
                } else WarpDirVecPtr = 0;
                ObstPolygon_AddData(pPoly, XZHitDist, CenterPos, WarpDirVecPtr);
            }
        }
    }

    if (ceW.ObstPolyNum > 0) {
        int ObstPolyIdxOrderAry[OBST_POLY_MAX];
        make_press_angle_order_of_ObstPolyIdx(ObstPolyIdxOrderAry, ceW.ObstPolyNum, ceW.ObstPolyAry);
        AdjustMoveVector_EscapeFromObstacles(MvVec, ceW.ObstPolyNum, ceW.ObstPolyAry, ObstPolyIdxOrderAry, XZHitDist, MinMvLen);
    }

    {
        sgVec4 ChkPos;
        float FloorY;
        float CeilingY;
        sgVectorAdd(ChkPos, CenterPos, MvVec);
        get_floor_and_ceiling_y(&FloorY, &CeilingY, ChkPos, METER(20.0f));
        if (ChkPos[1] < CeilingY + CeilingKeepDist) MvVec[1] = CeilingY + CeilingKeepDist - CenterPos[1];
        if (ChkPos[1] > FloorY - FloorKeepDist) MvVec[1] = FloorY - FloorKeepDist - CenterPos[1];
    }
}

/* The heights of the floor and the ceiling at ChkPos, ChkDist away if there is none. The y axis points down. */
// PC 0x00504cc0
static void get_floor_and_ceiling_y(float *pFloorY, float *pCeilingY, float *ChkPos, float ChkDist)
{
    __declspec(align(16)) sgLine ChkLine;
    __declspec(align(16)) sgPlane Plane;
    int HitFlag;
    float Dist;

    sgVectorCopy(ChkLine.start, ChkPos);
    sgVectorCopy(ChkLine.end, ChkPos);
    ChkLine.end[1] = ChkPos[1] + ChkDist;
    HitFlag = sfMaphitHybTestLineFrontHitPlane(&ChkLine, &Plane);
    if (HitFlag && IntersectLineAndPlane(&Dist, &ChkLine, &Plane) == 1) *pFloorY = ChkLine.start[1] + Dist;
    else *pFloorY = ChkLine.start[1] + ChkDist;
    ChkLine.end[1] = ChkPos[1] - ChkDist;
    HitFlag = sfMaphitHybTestLineFrontHitPlane(&ChkLine, &Plane);
    if (HitFlag && IntersectLineAndPlane(&Dist, &ChkLine, &Plane) == 1) *pCeilingY = ChkLine.start[1] - Dist;
    else *pCeilingY = ChkLine.start[1] - ChkDist;
}

static void obstacleObstPolygon_Init(void) { ceW.ObstPolyNum = 0; }

/* Notes a wall if the camera's shape at Center goes into it. Seen from above, the shape is a circle of BasisCamAreaRadius, or with WarpDirVec one that
   reaches further in that direction: a slice of a circle with the radius CoreArcR, ArcHalfAng to each side, and a border of ArcEdgeDist round it. If
   the direction is level it reaches 1.23 times the radius forward, once the radius sideways and 0.23 times backward.
   With 32 walls noted, a new one takes the place of the least deep, if it is deeper. */
// PC 0x005051c0
static void ObstPolygon_AddData(sgPolygon *pPoly, float BasisCamAreaRadius, float *Center, float *WarpDirVec)
{
    static float ArcHalfAng = RAD(50.0f);
    float InvadeDist;
    sgVec4 PrsXZDir;
    int Type;

    if (!WarpDirVec || (WarpDirVec[0] == 0.0f && WarpDirVec[2] == 0.0f)) {
        sgVec4 NearPos;
        float RevCosVal;
        float NearestDist3D;
        sgPolygonNearestPointAndType(pPoly, Center, NearPos, &Type);
        sgVector3Sub(PrsXZDir, Center, NearPos);
        NearestDist3D = sgVector3Length(PrsXZDir);
        sgVector3Normalize(PrsXZDir, PrsXZDir);
        PrsXZDir[1] = 0.0f;
        RevCosVal = 1.0f / sgVector3Length(PrsXZDir);
        InvadeDist = BasisCamAreaRadius - NearestDist3D * RevCosVal;
        sgVector3Scale(PrsXZDir, PrsXZDir, RevCosVal);
    } else {
        float DirRate;
        float DirAng;
        float CoreArcR;
        float ArcEdgeDist;
        sgVec4 CenterNearPos;
        int CenterType;
        float Near3DDist;
        sgVec4 NearPosXZDir;
        float InvCosVal;
        float DiffAng;
        DirRate = sgMathSqrtF(WarpDirVec[0] * WarpDirVec[0] + WarpDirVec[2] * WarpDirVec[2]);
        DirAng = sgMathAngleRegulateF(sgMathAtan2F(WarpDirVec[0], WarpDirVec[2]));
        CoreArcR = DirRate * BasisCamAreaRadius;
        ArcEdgeDist = BasisCamAreaRadius - CoreArcR * sgMathSinF(ArcHalfAng);

        Near3DDist = sgPolygonNearestPointAndType(pPoly, Center, CenterNearPos, &CenterType);
        {
            sgVec4 ToNearVec;
            float NearXZDist;
            float AbsCosVal;
            sgVector3Sub(ToNearVec, CenterNearPos, Center);
            ToNearVec[1] = 0.0f;
            NearXZDist = sgVector3Length(ToNearVec);
            AbsCosVal = NearXZDist / Near3DDist;
            if (sgMathAbsF(NearXZDist) < 0.00001f) return;
            if (sgMathAbsF(Near3DDist) < 0.00001f) return;
            if (1.0f - AbsCosVal * AbsCosVal > 0.090000004f) return;        /* its nearest point is more than 17 degrees higher or lower */
            InvCosVal = 1.0f / AbsCosVal;
            sgVector3Normalize(NearPosXZDir, ToNearVec);
        }

        /* how deep it is, by the side of the slice on which the wall lies: behind its tip, before its arc, to the left, to the right */
        DiffAng = ANGLE_DIFF(sgMathAtan2F(NearPosXZDir[0], NearPosXZDir[2]), DirAng);
        if (sgMathAbsF(DiffAng) >= ArcHalfAng + RAD(90.0f)) {
            InvadeDist = ArcEdgeDist - InvCosVal * Near3DDist;
            sgVector3Scale(PrsXZDir, NearPosXZDir, -1.0f);
            Type = CenterType;
        } else if (sgMathAbsF(DiffAng) <= ArcHalfAng) {
            InvadeDist = ArcEdgeDist + CoreArcR - InvCosVal * Near3DDist;
            sgVector3Scale(PrsXZDir, NearPosXZDir, -1.0f);
            Type = CenterType;
        } else if (DiffAng < -ArcHalfAng) {
            sgVec4 LCornerPos;
            sgVec4 LCNearPos;
            sgVec4 LCVec;
            float LCDiffAng;
            LCornerPos[0] = Center[0] + CoreArcR * sgMathSinF(DirAng - ArcHalfAng);
            LCornerPos[1] = Center[1];
            LCornerPos[2] = Center[2] + CoreArcR * sgMathCosF(DirAng - ArcHalfAng);
            LCornerPos[3] = 1.0f;
            sgPolygonNearestPointAndType(pPoly, LCornerPos, LCNearPos, &Type);
            sgVector3Sub(LCVec, LCNearPos, LCornerPos);
            LCVec[1] = 0.0f;
            LCDiffAng = ANGLE_DIFF(sgMathAtan2F(LCVec[0], LCVec[2]), DirAng);
            if (LCDiffAng < -ArcHalfAng && LCDiffAng > -ArcHalfAng - RAD(90.0f)) {
                float LCVecLen;
                LCVecLen = sgVector3Length(LCVec);
                InvadeDist = ArcEdgeDist - InvCosVal * LCVecLen;
                sgVector3Scale(PrsXZDir, LCVec, -1.0f / LCVecLen);
            } else {
                float LeftLC_SinVal;
                float LeftLC_CosVal;
                LeftLC_SinVal = sgMathSinF(DirAng - ArcHalfAng - RAD(90.0f));
                LeftLC_CosVal = sgMathCosF(DirAng - ArcHalfAng - RAD(90.0f));
                InvadeDist = ArcEdgeDist - InvCosVal * (LeftLC_SinVal * LCVec[0] + LeftLC_CosVal * LCVec[2]);
                PrsXZDir[0] = -LeftLC_SinVal;
                PrsXZDir[1] = 0.0f;
                PrsXZDir[2] = -LeftLC_CosVal;
            }
        } else {
            sgVec4 RCornerPos;
            sgVec4 RCNearPos;
            sgVec4 RCVec;
            float RCDiffAng;
            RCornerPos[0] = Center[0] + CoreArcR * sgMathSinF(ArcHalfAng + DirAng);
            RCornerPos[1] = Center[1];
            RCornerPos[2] = Center[2] + CoreArcR * sgMathCosF(ArcHalfAng + DirAng);
            RCornerPos[3] = 1.0f;
            sgPolygonNearestPointAndType(pPoly, RCornerPos, RCNearPos, &Type);
            sgVector3Sub(RCVec, RCNearPos, RCornerPos);
            RCVec[1] = 0.0f;
            RCDiffAng = ANGLE_DIFF(sgMathAtan2F(RCVec[0], RCVec[2]), DirAng);
            if (RCDiffAng > ArcHalfAng && RCDiffAng < ArcHalfAng + RAD(90.0f)) {
                float RCVecLen;
                RCVecLen = sgVector3Length(RCVec);
                InvadeDist = ArcEdgeDist - InvCosVal * RCVecLen;
                RCVec[1] = 0.0f;
                sgVector3Scale(PrsXZDir, RCVec, -1.0f / RCVecLen);
            } else {
                float RightRC_SinVal;
                float RightRC_CosVal;
                RightRC_SinVal = sgMathSinF(DirAng + ArcHalfAng + RAD(90.0f));
                RightRC_CosVal = sgMathCosF(DirAng + ArcHalfAng + RAD(90.0f));
                InvadeDist = ArcEdgeDist - InvCosVal * (RightRC_SinVal * RCVec[0] + RightRC_CosVal * RCVec[2]);
                PrsXZDir[0] = -RightRC_SinVal;
                PrsXZDir[1] = 0.0f;
                PrsXZDir[2] = -RightRC_CosVal;
            }
        }
    }

    if (InvadeDist < 0.0f) return;
    if (ceW.ObstPolyNum < OBST_POLY_MAX) {
        construct_BgObstPolygon(&ceW.ObstPolyAry[ceW.ObstPolyNum], pPoly, InvadeDist, PrsXZDir, Type);
        ceW.ObstPolyNum++;
    } else {
        BgObstPolygon *pFarest;
        int No;
        for (No = 1, pFarest = &ceW.ObstPolyAry[0]; No < OBST_POLY_MAX; No++) {
            BgObstPolygon *pObstPoly;
            pObstPoly = &ceW.ObstPolyAry[No];
            if (pObstPoly->InvadeDist < pFarest->InvadeDist) pFarest = pObstPoly;
        }
        if (InvadeDist > pFarest->InvadeDist) construct_BgObstPolygon(pFarest, pPoly, InvadeDist, PrsXZDir, Type);
    }
}

// PC 0x00504da0
static void construct_BgObstPolygon(BgObstPolygon *pObstPoly, sgPolygon *pPoly, float InvadeDist, float *PrsXZDir, int Type)
{
    pObstPoly->pPoly = pPoly;
    pObstPoly->InvadeDist = InvadeDist;
    sgVectorCopy(pObstPoly->PrsXZDir, PrsXZDir);
    pObstPoly->PrsXZDir[3] = 0.0f;
    pObstPoly->PrsAngY = sgMathAngleRegulateF(sgMathAtan2F(PrsXZDir[0], PrsXZDir[2]));
    pObstPoly->Type = Type;
}

/* sorts the walls' numbers by the direction in which they push */
// PC 0x00504e00
static void make_press_angle_order_of_ObstPolyIdx(int *ObstPolyIdxOrderAry, int ObstPolyNum, BgObstPolygon *ObstPolyAry)
{
    int SetOrderIdx;

    if (ObstPolyNum > OBST_POLY_MAX) ObstPolyNum = OBST_POLY_MAX;
    {
        int LoopNo;
        for (LoopNo = 0; LoopNo < ObstPolyNum; LoopNo++) ObstPolyIdxOrderAry[LoopNo] = LoopNo;
    }
    for (SetOrderIdx = 0; SetOrderIdx < ObstPolyNum; SetOrderIdx++) {
        int LoopNo;
        float MinAngY;
        int MinAngYPolyIdx;
        int SaveLoopNo;
        for (LoopNo = SetOrderIdx; LoopNo < ObstPolyNum; LoopNo++) {
            int ChkPolyIdx;
            BgObstPolygon *pChkPoly;
            ChkPolyIdx = ObstPolyIdxOrderAry[LoopNo];
            pChkPoly = &ObstPolyAry[ChkPolyIdx];
            if (LoopNo == SetOrderIdx || pChkPoly->PrsAngY < MinAngY) {
                MinAngY = pChkPoly->PrsAngY;
                MinAngYPolyIdx = ChkPolyIdx;
                SaveLoopNo = LoopNo;
            }
        }
        ObstPolyIdxOrderAry[SaveLoopNo] = ObstPolyIdxOrderAry[SetOrderIdx];
        ObstPolyIdxOrderAry[SetOrderIdx] = MinAngYPolyIdx;
    }
}

/* Changes the movement so that it leads out of the walls. Only the two outermost matter: seen in the direction the walls push, the leftmost
   and the rightmost. Returns 0 if the camera is shut in; the movement is then 0. Nobody asks for the answer, and XZHitDist is not used. */
// PC 0x005058e0
static unsigned int AdjustMoveVector_EscapeFromObstacles(float *MvVec, int ObstPolyNum, BgObstPolygon *ObstPolyAry, int *ObstPolyIdxOrderAry,
    float XZHitDist, float MinMvLen)
{
    int Count;
    int OrderIdxNo;
    float DiffAng;
    BgObstPolygon *pObst;
    BgObstPolygon *pObstSeed;
    int SeedObstIdxNo;
    BgObstPolygon *pObstRight;
    BgObstPolygon *pObstLeft;
    float LR_DiffAng;

    /* Finds the two. The walls are sorted by the direction in which they push; from any one of them it goes on to the next until there is a gap of
       more than 180 degrees. The walls before and after the gap are the two. No gap: walls push from all sides. */
    {
        pObstSeed = 0;
        SeedObstIdxNo = 0;
        for (Count = 0; Count < ObstPolyNum; Count++) {
            pObst = &ObstPolyAry[ObstPolyIdxOrderAry[Count]];
            if (pObst->InvadeDist > 0.0f) {
                pObstSeed = pObst;
                SeedObstIdxNo = Count;
                break;
            }
        }
        if (!pObstSeed) return 1;

        for (Count = 1, pObstLeft = pObstSeed, pObstRight = 0; Count <= ObstPolyNum; Count++) {
            if (Count == ObstPolyNum) OrderIdxNo = SeedObstIdxNo;
            else OrderIdxNo = SeedObstIdxNo + Count;
            if (OrderIdxNo >= ObstPolyNum) OrderIdxNo -= ObstPolyNum;
            pObst = &ObstPolyAry[ObstPolyIdxOrderAry[OrderIdxNo]];
            if (pObst->InvadeDist <= 0.0f) continue;
            DiffAng = ANGLE_DIFF(pObst->PrsAngY, pObstLeft->PrsAngY);
            if (DiffAng < 0.0f) {
                pObstRight = pObst;
                break;
            }
            pObstLeft = pObst;
        }
        if (!pObstRight) {
            if (pObstLeft == pObstSeed) pObstRight = pObstSeed;
            else {
                sgVectorCopy(MvVec, sg_vector_zero);
                return 0;
            }
        }
    }

    /* The two stand opposite each other, within half a degree. The camera is moved away from the deeper one by the difference of the two depths (half
       of that would be the middle), and along them if another wall pushes that way. If walls push it both ways along them, it is shut in. */
    {
        LR_DiffAng = ANGLE_DIFF(pObstLeft->PrsAngY, pObstRight->PrsAngY);
        if (pObstLeft != pObstRight && (LR_DiffAng < -RAD(179.5f) || LR_DiffAng > RAD(179.5f))) {
            sgVec4 MvAdjVec;
            sgVec4 LineDir;
            float MaxPrsLineDist;
            float MinPrsLineDist;
            sgVec4 LineAdjVec;
            int No;
            float LeftPrsDist;
            MaxPrsLineDist = 0.0f;
            MinPrsLineDist = 0.0f;
            LeftPrsDist = pObstLeft->InvadeDist - pObstRight->InvadeDist;
            sgVector3Scale(MvAdjVec, pObstLeft->PrsXZDir, LeftPrsDist);
            LineDir[0] = pObstLeft->PrsXZDir[2];
            LineDir[1] = 0.0f;
            LineDir[2] = -pObstLeft->PrsXZDir[0];
            for (No = 0, pObst = ObstPolyAry; No < ObstPolyNum; No++, pObst++) {
                float DotVal;
                float PrsDist;
                if (pObst->InvadeDist <= 0.0f || pObst == pObstLeft || pObst == pObstRight) continue;
                DotVal = sgVector3Dot(LineDir, pObst->PrsXZDir);
                if (sgMathAbsF(DotVal) < 0.3f) continue;
                PrsDist = pObst->InvadeDist / DotVal;
                if (PrsDist > MaxPrsLineDist) MaxPrsLineDist = PrsDist;
                if (PrsDist < MinPrsLineDist) MinPrsLineDist = PrsDist;
            }
            if (MaxPrsLineDist != 0.0f && MinPrsLineDist != 0.0f) {
                sgVectorCopy(MvVec, sg_vector_zero);
                return 0;
            }
            if (MaxPrsLineDist > -MinPrsLineDist) sgVector3Scale(LineAdjVec, LineDir, MaxPrsLineDist);
            else sgVector3Scale(LineAdjVec, LineDir, MinPrsLineDist);
            sgVector3Add(MvAdjVec, MvAdjVec, LineAdjVec);
            sgVector3Add(MvVec, MvVec, MvAdjVec);
            return 1;
        }
    }

    /* A corner, or a single wall (then both are the same). L_AngDir and R_AngDir run along the two walls, away from the corner. If the movement leads
       along one of them, it is only pushed away from that wall; else EscMvVec, the way out of both, is added. */
    {
        sgVec4 L_AngDir;
        sgVec4 R_AngDir;
        sgVec4 EscMvVec;
        float L_DirDotVal;
        float R_DirDotVal;
        float L_PrsDotVal;
        float R_PrsDotVal;
        float L_MinMvLen;
        float R_MinMvLen;
        if (pObstLeft->InvadeDist > MinMvLen) L_MinMvLen = MinMvLen;
        else L_MinMvLen = pObstLeft->InvadeDist;
        if (pObstRight->InvadeDist > MinMvLen) R_MinMvLen = MinMvLen;
        else R_MinMvLen = pObstRight->InvadeDist;
        L_AngDir[0] = -pObstLeft->PrsXZDir[2];
        L_AngDir[1] = 0.0f;
        L_AngDir[2] = pObstLeft->PrsXZDir[0];
        R_AngDir[0] = pObstRight->PrsXZDir[2];
        R_AngDir[1] = 0.0f;
        R_AngDir[2] = -pObstRight->PrsXZDir[0];
        make_vector_from_invade_dist_to_two_walls(EscMvVec, pObstLeft->InvadeDist, pObstRight->InvadeDist, L_AngDir, R_AngDir, pObstLeft->PrsXZDir);
        sgVector3Scale(EscMvVec, EscMvVec, 0.999f);
        L_DirDotVal = sgVector3Dot(L_AngDir, MvVec);
        R_DirDotVal = sgVector3Dot(R_AngDir, MvVec);
        L_PrsDotVal = sgVector3Dot(pObstLeft->PrsXZDir, MvVec);
        R_PrsDotVal = sgVector3Dot(pObstRight->PrsXZDir, MvVec);
        if (sgVector3Dot(R_AngDir, L_AngDir) > 0.0f) {
            if (L_PrsDotVal > 0.0f) {
                if (R_PrsDotVal > 0.0f) return 1;
                if (R_DirDotVal > 0.0f) adjust_move_vec_repulsion_from_wall(MvVec, pObstRight->PrsXZDir, R_MinMvLen);
                else sgVector3Add(MvVec, MvVec, EscMvVec);
            } else if (R_PrsDotVal > 0.0f) {
                if (L_DirDotVal > 0.0f) adjust_move_vec_repulsion_from_wall(MvVec, pObstLeft->PrsXZDir, L_MinMvLen);
                else sgVector3Add(MvVec, MvVec, EscMvVec);
            } else sgVector3Add(MvVec, MvVec, EscMvVec);
        } else if (L_DirDotVal > 0.0f) {
            if (L_PrsDotVal > L_MinMvLen) return 1;
            adjust_move_vec_repulsion_from_wall(MvVec, pObstLeft->PrsXZDir, L_MinMvLen);
        } else if (R_DirDotVal > 0.0f) {
            if (R_PrsDotVal > R_MinMvLen) return 1;
            adjust_move_vec_repulsion_from_wall(MvVec, pObstRight->PrsXZDir, R_MinMvLen);
        } else sgVector3Add(MvVec, MvVec, EscMvVec);
    }
    return 1;
}

/* makes the movement lead away from a wall by at least (nearly) MinMvFromWall */
// PC 0x00504fb0
static void adjust_move_vec_repulsion_from_wall(float *MvVec, float *WallNormal, float MinMvFromWall)
{
    float MvFromWall;

    MvFromWall = sgVector3Dot(WallNormal, MvVec);
    if (MvFromWall < MinMvFromWall) {
        sgVec4 AdjVec;
        sgVector3Scale(AdjVec, WallNormal, 0.98f * (MinMvFromWall - MvFromWall));
        sgVector3Add(MvVec, MvVec, AdjVec);
    }
}

/* The movement that leads out of both walls at once: 0 if they push against each other, the way out of the left one if both push the same way */
// PC 0x00505020
static void make_vector_from_invade_dist_to_two_walls(float *EscMvVec, float L_WallInvadeDist, float R_WallInvadeDist, float *L_AngDir,
    float *R_AngDir, float *L_PrsXZDir)
{
    float TransCoff;
    sgVec4 Vec;

    /* BUG (original): the second was meant to be R_WallInvadeDist, and a return is missing. No effect: both are above 0 when this is called. */
    if (L_WallInvadeDist <= 0.0f && L_WallInvadeDist <= 0.0f) sgVectorCopy(EscMvVec, sg_vector_zero);
    TransCoff = sgVector3Dot(L_AngDir, R_AngDir);
    if (TransCoff >= 0.999f) {
        sgVectorCopy(EscMvVec, sg_vector_zero);
        return;
    }
    TransCoff = sgVector3Dot(R_AngDir, L_PrsXZDir);
    TransCoff = sgMathAbsF(TransCoff);
    if (TransCoff <= 0.01f) {
        sgVector3Scale(EscMvVec, L_PrsXZDir, L_WallInvadeDist);
        return;
    }
    TransCoff = 1.0f / sgMathAbsF(TransCoff);
    sgVector3Scale(EscMvVec, R_AngDir, L_WallInvadeDist * TransCoff);
    sgVector3Scale(Vec, L_AngDir, R_WallInvadeDist * TransCoff);
    sgVector3Add(EscMvVec, EscMvVec, Vec);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
