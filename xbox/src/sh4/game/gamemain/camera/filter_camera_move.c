/* sh4/game/gamemain/camera/filter_camera_move.c: how a camera moves and turns smoothly, and the shapes it is kept in. */
#include "game_camera.h"

static float analize_speed_vector_to_target(float *FwdSpd2TgtDLVec, float *YawSpd2TgtDLVec, float *SpdDLVec, float *CamSpd, float *CamPos, float *CamTgtPos);
static float get_limit_speed(float DistCam2Target, float MaxCamSpdConst, float StdAcclVal);
static void move_to_capsule_line_area(float *AdjPos, float *NearestLinePos, float DistFromLine, float CapsuleRadius);

/* the turn that points the z axis along TgtDirVec (of length 1); the place in Mat[3] is left alone */
// XBOX 0x001006d0 PC 0x004fe3f0
void FilterCameraMove_MakeMatrixRotZAxis2Vec(float Mat[4][4], float *TgtDirVec)
{
    float CosAngX;
    float TanAngX;

    Mat[0][3] = Mat[1][3] = Mat[2][3] = 0.0f;
    sgVector3Copy(Mat[2], TgtDirVec);
    CosAngX = sgMathSqrtF(TgtDirVec[2] * TgtDirVec[2] + TgtDirVec[0] * TgtDirVec[0]);
    if (CosAngX == 0.0f) {
        sgVectorCopy(Mat[1], sg_vector_zero);
        if (TgtDirVec[1] > 0.0f) Mat[1][2] = -1.0f;
        else Mat[1][2] = 1.0f;
    } else {
        Mat[1][1] = CosAngX;
        TanAngX = -TgtDirVec[1] / CosAngX;
        Mat[1][0] = TgtDirVec[0] * TanAngX;
        Mat[1][2] = TgtDirVec[2] * TanAngX;
    }
    sgVector3Cross(Mat[0], Mat[1], Mat[2]);
}

/* The speed that keeps the camera (ChkPos) in a ring round its two centers: pulled to CntpetleCenterPos (centripetal) when more than 0.9 of
   CircleRadius away, pushed from CntfugalCenterPos (centrifugal) when nearer than 0.6. Near the player himself (closer than 0.3 of
   CircleRadius to the point StillCenterBackDist behind the second center) and behind that center it goes at half the speed at most, and
   from 80 away on (120 when he is ready to fight) not at all. All this is about the way along the floor; up and down it always follows the
   height of the second center.
   ChkPosSpd and PlayerMovedSpd are not used; PlayerMovedSpd is not in the prototype, its name is taken from the caller. */
// XBOX 0x001007b0 PC 0x004fe510
void FilterCameraMove_MakeCamSpeedByControleCircle(float *ControlSpd, float *ChkPos, float *ChkPosSpd, float MaxSpdVal, float *CntpetleCenterPos,
    float *CntfugalCenterPos, float StillCenterBackDist, float *PlayerMovedSpd, float CircleRadius, float ControlAngY, int FightingPoseFlag)
{
    static float DotValBound = -0.2f;
    static float coff = 1.0f;
    sgVec4 CntfugalXZDir;
    float CntfugalCenterXZDist;
    float CntfugalRadiusXZRate;
    float ChkPosSpdVal;
    sgVec4 Vec;

    ChkPosSpdVal = sgVector3Length(ChkPosSpd);
    sgVectorCopy(ControlSpd, sg_vector_zero);
    if (CircleRadius <= 0.0f) return;
    sgVector3Sub(Vec, ChkPos, CntfugalCenterPos);
    Vec[1] = 0.0f;
    CntfugalCenterXZDist = sgVector3Length(Vec);
    sgVector3Normalize(CntfugalXZDir, Vec);
    CntfugalRadiusXZRate = CntfugalCenterXZDist / CircleRadius;
    {
        sgVec4 CntpetleXZDir;
        float CntpetleCenterXZDist;
        float CntpetleRadiusXZRate;
        sgVector3Sub(Vec, CntpetleCenterPos, ChkPos);
        Vec[1] = 0.0f;
        CntpetleCenterXZDist = sgVector3Length(Vec);
        sgVector3Normalize(CntpetleXZDir, Vec);
        CntpetleRadiusXZRate = CntpetleCenterXZDist / CircleRadius;
        if (CntpetleRadiusXZRate > 0.9f) {
            sgVector3Scale(Vec, CntpetleXZDir, MaxSpdVal * 2.0f * (CntpetleRadiusXZRate - 0.9f) / (1.0f - 0.9f));
            sgVector3Add(ControlSpd, ControlSpd, Vec);
        }
    }
    if (CntfugalRadiusXZRate < 0.6f) {
        sgVector3Scale(Vec, CntfugalXZDir, MaxSpdVal * (0.6f - CntfugalRadiusXZRate) / 0.6f);
        sgVector3Add(ControlSpd, ControlSpd, Vec);
    }
    {
        float StillRadiusXZDist;
        sgVec4 StillCenterPos;
        StillCenterPos[0] = CntfugalCenterPos[0] - StillCenterBackDist * sgMathSinF(ControlAngY);
        StillCenterPos[1] = CntfugalCenterPos[1];
        StillCenterPos[2] = CntfugalCenterPos[2] - StillCenterBackDist * sgMathCosF(ControlAngY);
        sgVector3Sub(Vec, ChkPos, StillCenterPos);
        Vec[1] = 0.0f;
        StillRadiusXZDist = sgVector3Length(Vec);
        if (StillRadiusXZDist < 0.5f * 0.6f * CircleRadius) {
            sgVec4 AngDir;
            float DotVal;
            float StartRadius;
            float SpdRate;
            if (FightingPoseFlag) StartRadius = 120.00001f;
            else StartRadius = 80.0f;
            AngDir[0] = sgMathSinF(ControlAngY);
            AngDir[1] = 0.0f;
            AngDir[2] = sgMathCosF(ControlAngY);
            DotVal = sgVector3Dot(AngDir, CntfugalXZDir);
            if (DotVal < DotValBound) {
                SpdRate = (StartRadius - StillRadiusXZDist) / (0.5f * 0.6f * CircleRadius);
                if (SpdRate < 0.0f) SpdRate = 0.0f;
                else if (SpdRate > 0.5f) SpdRate = 0.5f;
                sgVector3Scale(ControlSpd, ControlSpd, SpdRate);
            }
        }
    }
    {
        float Diff2CntrY;
        float SpdY;
        float Rate;
        float SpdVal;
        Diff2CntrY = CntfugalCenterPos[1] - ChkPos[1];
        SpdY = Diff2CntrY / sfSysEnvSPF();
        Rate = sgMathAbsF(SpdY) / MaxSpdVal - 0.1f;
        if (Rate < 0.0f) Rate = 0.0f;
        SpdY *= coff * Rate;
        if (SpdY < -MaxSpdVal) SpdY = -MaxSpdVal;
        if (SpdY > MaxSpdVal) SpdY = MaxSpdVal;
        ControlSpd[1] += SpdY;
        SpdVal = sgVector3Length(ControlSpd);
        if (SpdVal > MaxSpdVal) sgVector3Scale(ControlSpd, ControlSpd, MaxSpdVal / SpdVal);
    }
}

/* turns the view (ViewVec, ViewOmegaVec: its turning speed as a vector) toward WatchTgtPos, never faster than MaxOmega */
// XBOX 0x00100b40 PC 0x004fe890
void FilterCameraMove_ViewSmooth(float *ViewVec, float *ViewOmegaVec, float *WatchTgtPos, float *CamPos, float MaxOmega, float RotAcclVal,
    float DragCoffForYaw)
{
    float dt;
    float LimitOmega;
    float ViewVecW;
    float ViewOmegaVecW;
    sgVec4 Cam2WatchTgtDir;
    sgVec4 V2TOmegaDir;
    float V2TOmegaVal;
    sgVec4 YawOmegaDir;
    float YawOmegaVal;
    sgVec4 Vec;

    dt = sfSysEnvSPF();
    ViewVecW = ViewVec[3];
    ViewOmegaVecW = ViewOmegaVec[3];
    sgVector3Sub(Cam2WatchTgtDir, WatchTgtPos, CamPos);
    sgVector3Normalize(Cam2WatchTgtDir, Cam2WatchTgtDir);
    sgVector3Cross(V2TOmegaDir, ViewVec, Cam2WatchTgtDir);
    sgVector3Normalize(V2TOmegaDir, V2TOmegaDir);
    V2TOmegaVal = sgVectorDot(V2TOmegaDir, ViewOmegaVec);   /* XBOX: a call (0x27f50, see sg_math.h); the PC has it in place */
    sgVector3Cross(Vec, ViewOmegaVec, V2TOmegaDir);
    sgVector3Cross(YawOmegaDir, V2TOmegaDir, Vec);
    YawOmegaVal = sgVector3Length(YawOmegaDir);
    sgVector3Normalize(YawOmegaDir, YawOmegaDir);
    LimitOmega = MaxOmega;
    if (sgVector3Dot(Cam2WatchTgtDir, ViewVec) > 0.0f) {
        float SinVal;
        float LimitBySin;
        sgVector3Cross(Vec, Cam2WatchTgtDir, ViewVec);
        SinVal = sgVector3Length(Vec);
        LimitBySin = MaxOmega * SinVal;
        if (LimitBySin < LimitOmega) LimitOmega = LimitBySin;
    }
    {
        float NewOmegaVal;
        float AddOmegaVal;
        float MvYawOmegaRate;
        float MvV2TOmegaRate;
        AddOmegaVal = RotAcclVal * dt;
        YawOmegaVal -= YawOmegaVal * dt * DragCoffForYaw;
        MvYawOmegaRate = YawOmegaVal / AddOmegaVal;
        if (MvYawOmegaRate > 0.70710677f) {
            MvYawOmegaRate = 0.70710677f;
            YawOmegaVal -= 0.70710677f * AddOmegaVal;
        } else YawOmegaVal = 0.0f;
        MvV2TOmegaRate = sgMathSqrtF(1.0f - MvYawOmegaRate * MvYawOmegaRate);
        V2TOmegaVal += MvV2TOmegaRate * AddOmegaVal;
        sgVector3Scale(ViewOmegaVec, YawOmegaDir, YawOmegaVal);
        sgVector3Scale(Vec, V2TOmegaDir, V2TOmegaVal);
        sgVector3Add(ViewOmegaVec, ViewOmegaVec, Vec);
        NewOmegaVal = sgVector3Length(ViewOmegaVec);
        if (NewOmegaVal > LimitOmega) sgVectorScale(ViewOmegaVec, ViewOmegaVec, LimitOmega / NewOmegaVal);
    }
    {
        sgVec4 AddViewVec;
        sgVector3Cross(AddViewVec, ViewOmegaVec, ViewVec);
        sgVector3Scale(AddViewVec, AddViewVec, dt);
        sgVector3Add(ViewVec, ViewVec, AddViewVec);
        sgVector3Normalize(ViewVec, ViewVec);
    }
    ViewVec[3] = ViewVecW;
    ViewOmegaVec[3] = ViewOmegaVecW;
}

/* moves the camera (CamPos, CamSpd) toward CamTgtPos, never faster than MaxCamSpdConst */
// XBOX 0x001012e0 PC 0x004ff310
void FilterCameraMove_CameraSmooth(float *CamSpd, float *CamPos, float *CamTgtPos, float MaxCamSpdConst, float StdAcclVal, float MaxAcclVal,
    float DragCoffForYaw)
{
    float dt;
    float Dist2Tgt;
    sgVec4 FwdSpd2TgtDLVec;
    sgVec4 YawSpd2TgtDLVec;
    sgVec4 SpdDLVec;

    dt = sfSysEnvSPF();
    if (MaxCamSpdConst < 0.0f) MaxCamSpdConst = 2000.0f;
    if (MaxAcclVal <= 0.0f) MaxAcclVal = StdAcclVal = 20.0f;
    if (dt == 0.0f) return;
    if (MaxAcclVal < StdAcclVal) MaxAcclVal = StdAcclVal;
    if (MaxCamSpdConst <= 0.0f) {
        CamSpd[0] = CamSpd[1] = CamSpd[2] = CamSpd[3] = 0.0f;
        return;
    }
    Dist2Tgt = analize_speed_vector_to_target(FwdSpd2TgtDLVec, YawSpd2TgtDLVec, SpdDLVec, CamSpd, CamPos, CamTgtPos);
    if (Dist2Tgt < 6.0f && SpdDLVec[3] < 2.0f) {
        CamSpd[0] = CamSpd[1] = CamSpd[2] = CamSpd[3] = 0.0f;
        return;
    }
    {
        float FwdAddSpdVal;
        float YawAddSpdVal;
        float AddChgSpdVal;
        float NewSpdVal;
        float LimitSpdVal;
        sgVec4 Vec;
        LimitSpdVal = get_limit_speed(Dist2Tgt, MaxCamSpdConst, StdAcclVal);
        FwdAddSpdVal = StdAcclVal * dt;
        YawAddSpdVal = -YawSpd2TgtDLVec[3] * DragCoffForYaw * dt;
        if (FwdSpd2TgtDLVec[3] > 0.0f) {
            float FwdSpd;
            float YawSpd;
            FwdSpd = FwdSpd2TgtDLVec[3] + FwdAddSpdVal;
            YawSpd = YawSpd2TgtDLVec[3] + YawAddSpdVal;
            NewSpdVal = sgLength2(FwdSpd, YawSpd);
            if (NewSpdVal > LimitSpdVal) FwdAddSpdVal = LimitSpdVal - NewSpdVal;
        }
        AddChgSpdVal = sgLength2(FwdAddSpdVal, YawAddSpdVal);
        if (AddChgSpdVal > MaxAcclVal * dt) {
            float Rate;
            Rate = MaxAcclVal * dt / AddChgSpdVal;
            FwdAddSpdVal *= Rate;
            YawAddSpdVal *= Rate;
        }
        sgVector3Scale(Vec, FwdSpd2TgtDLVec, FwdAddSpdVal);
        sgVector3Add(CamSpd, CamSpd, Vec);
        sgVector3Scale(Vec, YawSpd2TgtDLVec, YawAddSpdVal);
        sgVector3Add(CamSpd, CamSpd, Vec);
    }
    {
        sgVec4 AddPos;
        sgVector3Scale(AddPos, CamSpd, dt);
        sgVector3Add(CamPos, CamPos, AddPos);
    }
}

/* Splits the camera's speed into the part toward its target and the part across. Each vector gets a direction (x, y, z) and a speed (w).
   Gives the distance to the target. */
// XBOX 0x00100e00 PC 0x004fec50
static float analize_speed_vector_to_target(float *FwdSpd2TgtDLVec, float *YawSpd2TgtDLVec, float *SpdDLVec, float *CamSpd, float *CamPos, float *CamTgtPos)
{
    float Cam2Dist2Tgt;
    sgVec4 Vec;

    sgVector3Normalize(SpdDLVec, CamSpd);
    SpdDLVec[3] = sgVector3Length(CamSpd);
    sgVector3Sub(Vec, CamTgtPos, CamPos);
    Cam2Dist2Tgt = sgVector3Length(Vec);
    sgVector3Normalize(FwdSpd2TgtDLVec, Vec);
    FwdSpd2TgtDLVec[3] = sgVector3Dot(FwdSpd2TgtDLVec, CamSpd);
    sgVector3Cross(Vec, FwdSpd2TgtDLVec, CamSpd);
    sgVector3Cross(Vec, Vec, FwdSpd2TgtDLVec);
    sgVector3Normalize(YawSpd2TgtDLVec, Vec);
    YawSpd2TgtDLVec[3] = sgVector3Length(Vec);
    return Cam2Dist2Tgt;
}

/* the speed from which the camera can still stop at its target */
/* The Xbox program has no copy of its own (PC 0x4fed70): its only user, FilterCameraMove_CameraSmooth, holds its instructions. */
static float get_limit_speed(float DistCam2Target, float MaxCamSpdConst, float StdAcclVal)
{
    float lim_spd;
    lim_spd = sgMathSqrtF(2.0f * DistCam2Target * StdAcclVal);
    if (lim_spd > MaxCamSpdConst) lim_spd = MaxCamSpdConst;
    return lim_spd;
}

/* the point the camera looks at when it is turned by these angles away from OrgWatchPos */
// XBOX 0x00100e90 PC 0x004fedc0
void FilterCameraMove_SearchView(float *NewWatchPos, float *OrgWatchPos, float *CamPos, float SideAddAng, float UpAddAng)
{
    sgVec4 WatchVec;
    float WatchVecLen;
    sgMat4 SearchMat;

    sgVector3Sub(WatchVec, OrgWatchPos, CamPos);
    WatchVec[3] = 0.0f;
    WatchVecLen = sgVector3Length(WatchVec);
    sgMatrixRotX(SearchMat, sg_matrix_unit, UpAddAng);
    sgMatrixRotY(SearchMat, SearchMat, SideAddAng);
    {
        sgMat4 MkOrgVecMat;
        sgVec4 DirVec;
        sgVector3Normalize(DirVec, WatchVec);
        FilterCameraMove_MakeMatrixRotZAxis2Vec(MkOrgVecMat, DirVec);
        sgVectorCopy(MkOrgVecMat[3], sg_vector_unit_w);
        sgMatrixMul(SearchMat, MkOrgVecMat, SearchMat);
    }
    sgMatrixRotVector3(WatchVec, SearchMat, sg_vector_unit_z);
    sgVector3Scale(WatchVec, WatchVec, WatchVecLen);
    sgVector3AddXYZ(NewWatchPos, WatchVec, CamPos);
}

/* a turn by ViewOrgAngX about x and then ViewOrgAngY about y: the direction the angles of a view are measured from */
// XBOX 0x00100f80 PC 0x004feef0
void FilterCameraMove_MakeViewRotBaseMatrix(float ViewRotBaseMat[4][4], float ViewOrgAngX, float ViewOrgAngY)
{
    float SinX;
    float CosX;
    float SinY;
    float CosY;
    sgVec4 Vec;

    SinX = sgMathSinF(ViewOrgAngX); CosX = sgMathCosF(ViewOrgAngX);
    SinY = sgMathSinF(ViewOrgAngY); CosY = sgMathCosF(ViewOrgAngY);
    sgVectorCopy(ViewRotBaseMat[3], sg_vector_unit_w);
    ViewRotBaseMat[2][0] = CosX * SinY;
    ViewRotBaseMat[2][1] = -SinX;
    ViewRotBaseMat[2][2] = CosX * CosY;
    ViewRotBaseMat[2][3] = 0.0f;
    sgVector3Cross(Vec, sg_vector_unit_y, ViewRotBaseMat[2]);
    sgVector3Normalize(ViewRotBaseMat[0], Vec);
    ViewRotBaseMat[0][3] = 0.0f;
    sgVector3Cross(ViewRotBaseMat[1], ViewRotBaseMat[2], ViewRotBaseMat[0]);
    ViewRotBaseMat[1][3] = 0.0f;
}

/* Turns ViewVec back into the given angles from ViewRotBaseMat, after multiplying its angles by the rates. AngRateX counts as 1 at most.
   1: it was changed */
// XBOX 0x00101040 PC 0x004ff020
int FilterCameraMove_LimitViewAngleXY(float *ViewVec, float MinAngX, float MaxAngX, float MinAngY, float MaxAngY, float AngRateX, float AngRateY,
    float ViewRotBaseMat[4][4])
{
    float VAngX;
    float VAngY;
    sgMat4 InvBaseMat;
    sgVec4 VecOnBase;
    int RetBool;

    RetBool = 0;
    if (AngRateX > 1.0f) AngRateX = 1.0f;
    if (AngRateX > 1.0f) AngRateY = 1.0f;        /* BUG (original): never true; AngRateY was meant. No effect: no area has a rate above 1 */
    sgMatrixTranspose(InvBaseMat, ViewRotBaseMat);
    sgMatrixRotVector3(VecOnBase, InvBaseMat, ViewVec);
    {
        float XZLen;
        XZLen = sgMathSqrtF(VecOnBase[0] * VecOnBase[0] + VecOnBase[2] * VecOnBase[2]);
        VAngX = sgMathAtan2F(-VecOnBase[1], XZLen);
        if (VAngX > PI / 2.0f) VAngX = PI / 2.0f;
        else if (VAngX < -(PI / 2.0f)) VAngX = -(PI / 2.0f);
        if (XZLen == 0.0f) {
            if (VecOnBase[1] > 0.0f) VAngX = -(PI / 2.0f);
            else VAngX = PI / 2.0f;
            VAngY = 0.0f;
        } else VAngY = sgMathAtan2F(VecOnBase[0], VecOnBase[2]);
    }
    if (AngRateX != 1.0f) {
        VAngX = AngRateX * sgMathAngleRegulateF(VAngX);
        RetBool = 1;
    }
    if (AngRateY != 1.0f) {
        VAngY = AngRateY * sgMathAngleRegulateF(VAngY);
        RetBool = 1;
    }
    if (VAngX < MinAngX) {
        VAngX = MinAngX;
        RetBool = 1;
    } else if (VAngX > MaxAngX) {
        VAngX = MaxAngX;
        RetBool = 1;
    }
    if (VAngY < MinAngY) {
        VAngY = MinAngY;
        RetBool = 1;
    } else if (VAngY > MaxAngY) {
        VAngY = MaxAngY;
        RetBool = 1;
    }
    if (!RetBool) return 0;
    {
        float CosX;
        float KeepW;
        CosX = sgMathCosF(VAngX);
        KeepW = ViewVec[3];
        VecOnBase[0] = CosX * sgMathSinF(VAngY);
        VecOnBase[1] = -sgMathSinF(VAngX);
        VecOnBase[2] = CosX * sgMathCosF(VAngY);
        sgMatrixRotVector3(ViewVec, ViewRotBaseMat, VecOnBase);
        ViewVec[3] = KeepW;
    }
    return RetBool;
}

/* The nearest point to ChkPos in an area round the line LPos0XYZ to LPos1XYZ: all within LRadius of it (a capsule), or with CylinderMode
   the cylinder without the round ends. Gives the distance to it; below 0: ChkPos is inside. */
// XBOX 0x00101560 PC 0x004ff5a0
float FilterCameraMove_CalcAreaNearestPos(float *AreaNearestPos, float *ChkPos, float *LPos0XYZ, float *LPos1XYZ, float LRadius,
    unsigned int CylinderMode)
{
    sgLine line;
    sgVec4 NearestLinePos;
    sgVec4 LineDir;
    float Dist;
    int Type;

    line.start[0] = LPos0XYZ[0];
    line.start[1] = LPos0XYZ[1];
    line.start[2] = LPos0XYZ[2];
    line.start[3] = 1.0f;
    line.end[0] = LPos1XYZ[0];
    line.end[1] = LPos1XYZ[1];
    line.end[2] = LPos1XYZ[2];
    line.end[3] = 1.0f;
    Dist = sgPointToLineNearestPointAndType(ChkPos, &line, NearestLinePos, &Type);
    sgVector3Sub(LineDir, line.end, line.start);
    sgVector3Normalize(LineDir, LineDir);
    if (CylinderMode && Type != SG_LINE_NEAR_BETWEEN) {
        sgVec4 Line2PosVec;
        float Line2PosLen;
        if (sgVector3Length(LineDir) <= 0.0f) LineDir[1] = 1.0f;
        if (LRadius <= 0.0f) LRadius = 0.2f;
        sgVector3Sub(Line2PosVec, ChkPos, NearestLinePos);
        {
            /* MATCH: these two in a block of their own. With all four locals of this branch declared at its top, in the order of the
               prototype's list, the function is 830 bytes where the program has 839. Not known: what stood here in the developers'
               text (a block, a macro, a small function); the prototype's list of locals does not show blocks. */
            float Circle2PosVal;
            sgVec4 Pos2CircleVec;
            Circle2PosVal = sgVector3Dot(LineDir, Line2PosVec);
            sgVector3Scale(Pos2CircleVec, LineDir, -Circle2PosVal);
            sgVector3Add(Line2PosVec, Line2PosVec, Pos2CircleVec);
        }
        Line2PosLen = sgVector3Length(Line2PosVec);
        if (Line2PosLen > LRadius) sgVector3Scale(Line2PosVec, Line2PosVec, LRadius / Line2PosLen);
        sgVectorAdd(AreaNearestPos, NearestLinePos, Line2PosVec);
        AreaNearestPos[3] = 1.0f;
        {
            sgVec4 Vec;
            sgVector3Sub(Vec, ChkPos, AreaNearestPos);
            return sgVector3Length(Vec);
        }
    } else {
        float SideDist;
        sgVectorCopy(AreaNearestPos, ChkPos);
        if (Dist > LRadius) move_to_capsule_line_area(AreaNearestPos, NearestLinePos, Dist, LRadius);
        AreaNearestPos[3] = 1.0f;
        SideDist = Dist - LRadius;
        if (!CylinderMode || SideDist >= 0.0f) return SideDist;
        {
            float CircleStaDist;
            float CircleEndDist;
            float CircleDist;
            sgVec4 Vec;
            sgVector3Sub(Vec, ChkPos, line.start);
            CircleStaDist = sgVector3Dot(Vec, LineDir);
            sgVector3Sub(Vec, line.end, ChkPos);
            CircleEndDist = sgVector3Dot(Vec, LineDir);
            CircleDist = CircleStaDist < CircleEndDist ? CircleStaDist : CircleEndDist;
            return -SideDist < CircleDist ? SideDist : -CircleDist;
        }
    }
}

/* The Xbox program has no copy of its own (PC 0x4ff290): its user, FilterCameraMove_CalcAreaNearestPos, holds its instructions. */
static void move_to_capsule_line_area(float *AdjPos, float *NearestLinePos, float DistFromLine, float CapsuleRadius)
{
    sgVec4 Pos2LineVec;
    sgVector3Sub(Pos2LineVec, NearestLinePos, AdjPos);
    sgVector3Normalize(Pos2LineVec, Pos2LineVec);
    sgVector3Scale(Pos2LineVec, Pos2LineVec, DistFromLine - CapsuleRadius);
    sgVector3Add(AdjPos, AdjPos, Pos2LineVec);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
