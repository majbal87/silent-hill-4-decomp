/* sh4/game/effect/particle/spark_smoke.c: sparks that keep appearing on the electric chair (electric_chair.c is the only user). Each is a flat picture
   that grows for a ninth of a second without moving and then turns into a small cloud of smoke, which rises and gets longer.

   How particles are started and kept: support_particle.c, which calls Generate_OnePtcl, SparkSmokePtcl_Calc and SparkSmokePtcl_Draw. */
#include "game_effect.h"
#include "gamemain.h"
#include "camera_funcs.h"
#include <string.h>

/* SparkSmokePtcl.Step */
#define SPARK_STEP_SPARK 0
#define SPARK_STEP_SMOKE 1

typedef struct {
    SparkSmokeWork *pSparkSmokeW;               /* 00 */
    float SparkMainAngle;                       /* 04 */
    float MaxSmokeLifeTime;                     /* 08 */
    float MaxSparkSize;                         /* 0c */
    unsigned char SparkRgba[4];                 /* 10 */
} SparkSmokeCmnData;                            /* 0x14 bytes */

typedef struct {
    sgVec4 Pos;                                 /* 00 */
    sgVec4 Spd;                                 /* 10 */
    sgVec4 AfterPos;                            /* 20 the lower end of the smoke: moves the same way, but slower */
    short Step;                                 /* 30 SPARK_STEP_... */
    float SparkSize;                            /* 34 full size */
    float SizeRate;                             /* 38 how much of it the spark has reached */
    float SmokeTimer;                           /* 3c */
    float SmokeLifeTime;                        /* 40 */
    float RotAng;                               /* 44 */
    int RandVal;                                /* 48 which picture */
} SparkSmokePtcl;                               /* 0x4c bytes */

static void Generate_OnePtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn);
static void SparkSmokePtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static void renewal_GenerateData(PtclOrgData *pOrgDt, SparkSmokeCmnData *pCmnDt);
static void SparkSmokePtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static int Make_Spark_Packet(SparkSmokePtcl *pPtcl, SparkSmokeCmnData *pCmnDt, float Lcl2ScrMat[4][4]);
static int Make_SmokeAfterSpark_Packet(SparkSmokePtcl *pPtcl, SparkSmokeCmnData *pCmnDt, float Wld2ScrMat[4][4], float View2ScrMat[4][4]);

/* Sparks without end, one about every pSparkSmokeW->IntervalTime seconds, but only while fewer than 10 of this effect are alive, smoke included: the
   object's memory holds no more. They start on an ellipse around GenCenterPos with the two radius vectors as its axes, up to 20 degrees beside
   SparkMainAngle. */
// XBOX 0x000422b0 PC 0x0043ad30
void SparkSmokePartircle_Make(SparkSmokeWork *pSparkSmokeW, float *GenCenterPos, float *GenRadiusVec1, float *GenRadiusVec2,
                              unsigned char *SparkRgba, float SparkMainAngle, float MaxSparkSize, float MaxSmokeLifeTime, unsigned int DemoFlag)
{
    PtclOrgData OrgDt;
    SparkSmokeCmnData CmnData;

    sgVectorCopy(OrgDt.GenPos, GenCenterPos);
    OrgDt.GenPos[3] = 1.0f;
    sgVectorCopy(OrgDt.GenPlaneVec1, GenRadiusVec1);
    sgVectorCopy(OrgDt.GenPlaneVec2, GenRadiusVec2);
    OrgDt.GenDirVec[0] = 0.0f;
    OrgDt.GenDirVec[1] = -1.0f;
    OrgDt.GenDirVec[2] = 0.0f;
    OrgDt.GenPtclNum = PTCL_NUM_ENDLESS;
    OrgDt.GenIntervalTime = pSparkSmokeW->IntervalTime;
    OrgDt.SpreadAng = 0.0f;
    OrgDt.MaxGenSpd = 0.0f;
    OrgDt.MinGenSpd = 0.0f;
    OrgDt.TexFileNo = PTCL_TEX_SPARK_FILE;
    OrgDt.TexNo = PTCL_TEX_SPARK_FILE;
    OrgDt.ForDemoFlag = DemoFlag != 0;
    OrgDt.GenWaitSubTimer = 0.0f;

    CmnData.SparkRgba[0] = SparkRgba[0];
    CmnData.SparkRgba[1] = SparkRgba[1];
    CmnData.SparkRgba[2] = SparkRgba[2];
    CmnData.SparkRgba[3] = SparkRgba[3];
    CmnData.SparkMainAngle = SparkMainAngle;
    CmnData.pSparkSmokeW = pSparkSmokeW;
    CmnData.MaxSmokeLifeTime = MaxSmokeLifeTime;
    CmnData.MaxSparkSize = MaxSparkSize;
    pSparkSmokeW->pObj = SupportParticle_sfObjMake(&OrgDt, sizeof(SparkSmokeCmnData), &CmnData, sizeof(SparkSmokePtcl), Generate_OnePtcl, 0,
                                                   SparkSmokePtcl_Calc, SparkSmokePtcl_Draw);
}

// XBOX 0x00041780 PC 0x0043a210
static void Generate_OnePtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    SparkSmokePtcl *pPtcl = PtclAdr;
    SparkSmokeCmnData *pCmnDt = pHeadCmn;
    float Ang;
    float RadiusRate;
    float SparkSizeRate;

    Ang = pCmnDt->SparkMainAngle + RAD(40.0f) * (0.5f - sgMathRandF());
    RadiusRate = 0.95f + 0.05f * sgMathRandF();
    SparkSizeRate = (0.5f + 0.5f * sgMathRandF());     /* MATCH: the outer brackets; without them 15 bytes differ */

    memset(pPtcl, 0, sizeof(SparkSmokePtcl));
    SupportParticle_MkGeneratePos_Circuler(pPtcl->Pos, pOrgDt, Ang, RadiusRate);
    sgVectorCopy(pPtcl->AfterPos, pPtcl->Pos);
    SupportParticle_MkGenerateSpd(pPtcl->Spd, pOrgDt);
    pPtcl->SparkSize = SparkSizeRate * pCmnDt->MaxSparkSize;
    pPtcl->SmokeTimer = 0.0f;
    pPtcl->SmokeLifeTime = pCmnDt->MaxSmokeLifeTime * (0.6f + 0.4f * SparkSizeRate);
    pPtcl->RotAng = sgMathRandF() * RAD(360.0f);
    pPtcl->RandVal = rand();
}

// XBOX 0x00041e70 PC 0x0043a8b0
static void SparkSmokePtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    SparkSmokePtcl *PtclAry = pHeadPtcl;
    int PtclNo;
    SparkSmokeCmnData *pCmnDt = pHeadCmn;
    SparkSmokePtcl *pPtcl;
    sgVec4 MvVec;
    sgVec4 AfterMvVec;

    renewal_GenerateData(pOrgDt, pCmnDt);
    for (PtclNo = 0; PtclNo < PtclNum; PtclNo++) {
        pPtcl = &PtclAry[PtclNo];
        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;
        switch (pPtcl->Step) {
        case SPARK_STEP_SPARK:
            pPtcl->SizeRate += 9.0f * sfSysEnvSPF();
            if (pPtcl->SizeRate >= 1.0f) {
                pPtcl->SizeRate = 1.0f;
                pPtcl->Step++;
            }
            break;
        case SPARK_STEP_SMOKE:
            pPtcl->SmokeTimer += sfSysEnvSPF();
            pPtcl->Spd[1] += METER(-0.5f) * sfSysEnvSPF();
            sgVector3Scale(pPtcl->Spd, pPtcl->Spd, 1.0f - 4.0f * sfSysEnvSPF());
            sgVector3Scale(MvVec, pPtcl->Spd, sfSysEnvSPF());
            sgVector3Add(pPtcl->Pos, pPtcl->Pos, MvVec);
            sgVector3Scale(AfterMvVec, MvVec, 0.3f);
            sgVector3Add(pPtcl->AfterPos, pPtcl->AfterPos, AfterMvVec);
            if (pPtcl->SmokeTimer > pPtcl->SmokeLifeTime) SupportParticle_OneParticleEnd(pOrgDt, PtclNo);
            break;
        }
    }
}

/* The owner of the work may change the interval at any time; electric_chair.c does not. */
static void renewal_GenerateData(PtclOrgData *pOrgDt, SparkSmokeCmnData *pCmnDt)
{
    pOrgDt->GenIntervalTime = pCmnDt->pSparkSmokeW->IntervalTime;
}

// XBOX 0x00041fb0 PC 0x0043aa20
static void SparkSmokePtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    SparkSmokePtcl *PtclAry = pHeadPtcl;
    int PtclNo;
    SparkSmokeCmnData *pCmnDt = pHeadCmn;
    sgMat4 Wld2ScrMat;
    sgMat4 View2ScrMat;
    sgMat4 RotZ2CamZMat;                        /* turns a flat picture to the camera, up and down only by 3/4 of the angle */
    sgTexData *pTex;
    unsigned int cbp;
    int drawn;

    drawn = 0;
    sfCameraGetWorldScreenMatrix(Wld2ScrMat);
    sfCameraGetViewScreenMatrix(View2ScrMat);
    {
        sgMat4 View2WldMat;
        float CamAngY;
        float CamAngX;
        sfCameraGetViewWorldMatrix(View2WldMat);
        CamAngY = sgMathAtan2F(View2WldMat[2][0], View2WldMat[2][2]);
        CamAngX = sgMathAtan2F(-View2WldMat[2][1], sgMathSqrtF(View2WldMat[2][0] * View2WldMat[2][0] + View2WldMat[2][2] * View2WldMat[2][2]));
        sgMatrixRotX(RotZ2CamZMat, sg_matrix_unit, CamAngX * 0.75f);
        sgMatrixRotY(RotZ2CamZMat, RotZ2CamZMat, CamAngY);
    }
    pcPrimClear();
    for (PtclNo = 0; PtclNo < PtclNum; PtclNo++) {
        SparkSmokePtcl *pPtcl = &PtclAry[PtclNo];
        sgVec4 ScrPos;
        sgMat4 Lcl2ScrMat;
        float inv_w;
        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;
        sgMatrixMulVector(ScrPos, Wld2ScrMat, pPtcl->Pos);
        if (ScrPos[3] < SCR_NEAR) continue;
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) continue;

        switch (pPtcl->Step) {
        case SPARK_STEP_SPARK: {
            sgMat4 Lcl2WldMat;
            float PolyW = pPtcl->SparkSize * pPtcl->SizeRate;

            sgMatrixRotZ(Lcl2WldMat, sg_matrix_unit, pPtcl->RotAng);
            sgVectorScale(Lcl2WldMat[0], Lcl2WldMat[0], PolyW);
            sgVectorScale(Lcl2WldMat[1], Lcl2WldMat[1], PolyW);
            sgMatrixMul(Lcl2WldMat, RotZ2CamZMat, Lcl2WldMat);
            sgVectorCopy(Lcl2WldMat[3], pPtcl->Pos);
            sgMatrixMul(Lcl2ScrMat, Wld2ScrMat, Lcl2WldMat);
            drawn |= Make_Spark_Packet(pPtcl, pCmnDt, Lcl2ScrMat);
            break;
        }
        case SPARK_STEP_SMOKE:
            drawn |= Make_SmokeAfterSpark_Packet(pPtcl, pCmnDt, Wld2ScrMat, View2ScrMat);
            break;
        }
    }
    if (drawn) {
        pTex = sf2dGetTex(pOrgDt->TexNo, 0);
        cbp = sf2dGetCBP(pOrgDt->TexNo, 0);
        pcTexSet(pTex, 0);
        pcTexSetClut(cbp, 0, 0);
        pcPrimNoZWrite = 1;
        pcPrimDraw(ALPHA_ADD_80, PRIM_STRIP_TEX, TEST_NEAR_ALPHA, 1, pTex, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
        pcPrimNoZWrite = 0;
    }
}

/* The spark, one of the four pictures 3 to 6; the first of them comes half as often as each of the others. Returns 1 if there is something to draw. */
// XBOX 0x00041850 PC 0x0043a300
static int Make_Spark_Packet(SparkSmokePtcl *pPtcl, SparkSmokeCmnData *pCmnDt, float Lcl2ScrMat[4][4])
{
    float inv_w;
    int VtNo;
    float s0;
    float t0;
    sgVec4 Center2LclPosVec[4] = {
        { -0.5f, -0.5f, 0.0f, 1.0f }, { 0.5f, -0.5f, 0.0f, 1.0f }, { -0.5f, 0.5f, 0.0f, 1.0f }, { 0.5f, 0.5f, 0.0f, 1.0f }
    };
    sgVec4 ScrPos;
    pcVertex v[4];

    {                                           /* ORDER: No stands in a block of its own */
        static int No;

        switch (pPtcl->RandVal % 7) {           /* any of seven cases, which share the four pictures */
        case 0: No = 3; break;
        case 1: No = 4; break;
        case 2: No = 5; break;
        case 3: No = 6; break;
        case 4: No = 4; break;
        case 5: No = 5; break;
        case 6: No = 6; break;
        }
        s0 = (0.5f + 64.0f * No) / 512.0f;
    }
    t0 = 0.5f / 256.0f;

    for (VtNo = 0; VtNo < 4; VtNo++) {
        sgMatrixMulVector(ScrPos, Lcl2ScrMat, Center2LclPosVec[VtNo]);
        if (ScrPos[3] < SCR_NEAR) return 0;
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) return 0;

        v[VtNo].u = s0;
        if (VtNo & 1) v[VtNo].u = s0 + 63.0f / 512.0f;
        else v[VtNo].u = s0;
        if (VtNo & 2) v[VtNo].v = t0 + 63.0f / 256.0f;
        else v[VtNo].v = t0;
        v[VtNo].col = PTCL_RGBA(pCmnDt->SparkRgba[0], pCmnDt->SparkRgba[1], pCmnDt->SparkRgba[2], pCmnDt->SparkRgba[3]);
        v[VtNo].x = SCR_X(ScrPos[0]);
        v[VtNo].y = SCR_Y(ScrPos[1]);
        v[VtNo].z = ScrPos[2];
    }
    pcPrimQuad(&v[0], &v[2], &v[3], &v[1]);
    return 1;
}

/* The smoke: two four-sided pieces that share an edge, made of three pairs of points: just above Pos, below it, and just below AfterPos. One of four
   series of pictures; three of them have 15 pictures, the last only one. Always returns 1: there is something to draw. */
// XBOX 0x00041af0 PC 0x0043a5b0
static int Make_SmokeAfterSpark_Packet(SparkSmokePtcl *pPtcl, SparkSmokeCmnData *pCmnDt, float Wld2ScrMat[4][4], float View2ScrMat[4][4])
{
    sgVec4 ScrPos;
    float inv_w;
    float s0;
    float t0;
    float ScrSparkWidthX;
    float ScrSparkWidthY;
    float ScrPos2AfterDiffX;
    float ScrPos2AfterDiffY;
    float TimerRate;
    int TexNo;
    int VtNo;
    pcVertex v[6];

    sgMatrixMulVector(ScrPos, Wld2ScrMat, pPtcl->Pos);
    inv_w = 1.0f / ScrPos[3];
    sgVector3Scale(ScrPos, ScrPos, inv_w);

    ScrSparkWidthX = 2.0f * pPtcl->SparkSize * View2ScrMat[0][0] * inv_w;
    ScrSparkWidthY = pPtcl->SparkSize * View2ScrMat[1][1] * inv_w;
    TimerRate = pPtcl->SmokeTimer / pPtcl->SmokeLifeTime;

    {                                           /* from Pos to AfterPos on the screen */
        sgVec4 ScrAfterPos;
        float inv_after_w;

        sgMatrixMulVector(ScrAfterPos, Wld2ScrMat, pPtcl->AfterPos);
        inv_after_w = 1.0f / ScrAfterPos[3];
        sgVector3Scale(ScrAfterPos, ScrAfterPos, inv_after_w);
        ScrPos2AfterDiffX = ScrAfterPos[0] - ScrPos[0];
        ScrPos2AfterDiffY = ScrAfterPos[1] - ScrPos[1];
    }

    TexNo = pPtcl->RandVal >> 8 & 3;
    t0 = (128.5f + 32.0f * TexNo) / 256.0f;
    if (TexNo < 3) {
        int AnimNo = 15.0f * TimerRate;
        s0 = (0.5f + 32.0f * AnimNo) / 512.0f;
    } else {
        s0 = 0.5f / 512.0f;
    }

    for (VtNo = 0; VtNo < 6; VtNo++) {
        float AddScrX;
        float AddScrY;
        float vs;
        float vt;
        float AlphaRate;

        if ((VtNo & 1) == 0) {
            vs = s0;
            AddScrX = -0.5f * ScrSparkWidthX;
        } else {
            AddScrX = 0.5f * ScrSparkWidthX;
            vs = s0 + 31.0f / 512.0f;
        }

        switch (VtNo >> 1) {
        default:
            ;                                   /* never reached: VtNo is 0 to 5. MATCH: a label of its own; without it 584 bytes differ */
        /* fall through */
        case 0:                                 /* just above Pos */
            vt = t0;
            AddScrY = -0.5f * ScrSparkWidthY;
            AlphaRate = 1.3f * (1.0f - TimerRate);
            break;
        case 1:                                 /* below it */
            vt = t0 + 31.0f / 256.0f * (0.9f - 0.8 * TimerRate);
            AddScrY = 1.5f * ScrSparkWidthY;
            AlphaRate = 1.1f * (1.0f - TimerRate);
            break;
        case 2:                                 /* just below AfterPos */
            vt = t0 + 31.0f / 256.0f;
            AddScrX += ScrPos2AfterDiffX;
            AddScrY = 0.5f * ScrSparkWidthY + ScrPos2AfterDiffY;
            AlphaRate = 0.7f * (1.0f - TimerRate);
            break;
        }
        if (AlphaRate > 1.0f) AlphaRate = 1.0f;
        else if (AlphaRate < 0.0f) AlphaRate = 0.0f;

        v[VtNo].u = vs;
        v[VtNo].v = vt;
        v[VtNo].col = PTCL_RGBA(0x57, 0x4b, 0x69, 20.0f * AlphaRate);
        v[VtNo].x = SCR_X(ScrPos[0] + AddScrX);
        v[VtNo].y = SCR_Y(ScrPos[1] + AddScrY);
        v[VtNo].z = ScrPos[2];
    }
    pcPrimQuad(&v[0], &v[1], &v[3], &v[2]);
    pcPrimQuad(&v[2], &v[3], &v[5], &v[4]);
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
