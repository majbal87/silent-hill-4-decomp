/* sh4/game/effect/particle/fall_water.c: falling water in the water prison: from the four sluice gates on top of the tower (scene 33), from pipes
   and down into the cellar (scene 32), and the splash when Henry steps on a wet floor.

   Each particle is a flat piece of water between two points, Pos below and AfterPos above. AfterPos begins to fall a quarter of a second later, so
   the piece gets longer. When Pos is below the floor, a round splash is drawn there for 0.4 seconds; then the particle ends. How particles are
   started and kept: support_particle.c. */
#include "game_effect.h"
#include "gamemain.h"
#include "camera_funcs.h"
#include <string.h>

#define SPLASH_TIME 0.4f                        /* seconds */

typedef struct { float FloorY; } FallWaterCmnData;

typedef struct {
    sgVec4 Pos;                                 /* 00 */
    sgVec4 Spd;                                 /* 10 */
    sgVec4 AfterPos;                            /* 20 the upper end */
    sgVec4 AfterSpd;                            /* 30 */
    float Width;                                /* 40 */
    float WidthSpdVal;                          /* 44 how fast it grows wider */
    float Timer;                                /* 48 */
    int RandVal_1;                              /* 4c meant for how high it splashes. BUG (original): rand() has 15 bits, and bits 15 to 21
                                                   are asked for: always 0, so the height is always 0.6 of the radius */
    int RandVal_2;                              /* 50 which picture */
    float SplashTimer;                          /* 54 since it reached the floor */
} FallWaterPtcl;                                /* 0x58 bytes */

static void FallWaterParticle_SuimonOpen(float *OrgPos, float *WaterSpd, float WaterWidth, float WaterHeight, float FloorY, int ForDemoFlag);
static void FallWaterParticle_Make(PtclOrgData *pOrgDt, float FloorY);
static void Generate_OneFallWaterPtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn);
static int FallWaterPtcl_KillCheck(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static void FallWaterPtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static void FallWaterPtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static int Make_FallWater_Packet(FallWaterPtcl *pPtcl, float Wld2ViewMat[4][4], float View2ScrMat[4][4]);
static int Make_SplashWaterOnFloor_Packet(FallWaterPtcl *pPtcl, float Wld2ScrMat[4][4], float FloorY);

/* One splash in front of the foot at OrgPos, which stands on the wet floor. The particle starts on the floor and moves down, so its splash begins at
   once. WalkSpd is in units a second. */
// XBOX 0x0003d270 PC 0x00435c60
void FallWaterParticle_WalkSplash(float *OrgPos, float WalkSpd, float ManAngY, float FootLen)
{
    PtclOrgData OrgDt;

    sgVectorCopy(OrgDt.GenPos, OrgPos);
    OrgDt.GenPos[0] += 0.7f * FootLen * sgMathSinF(ManAngY);
    OrgDt.GenPos[2] += 0.7f * FootLen * sgMathCosF(ManAngY);
    OrgDt.GenPlaneVec1[0] = 0.2f * FootLen * sgMathSinF(ManAngY);
    OrgDt.GenPlaneVec1[1] = 0.0f;
    OrgDt.GenPlaneVec1[2] = 0.2f * FootLen * sgMathCosF(ManAngY);
    OrgDt.GenPos[3] = 1.0f;
    sgVectorCopy(OrgDt.GenPlaneVec2, sg_vector_zero);
    OrgDt.GenPtclWidth = 0.85f * FootLen;
    OrgDt.GenDirVec[0] = sgMathSinF(ManAngY);
    OrgDt.GenDirVec[1] = 2.0f;
    OrgDt.GenDirVec[2] = sgMathCosF(ManAngY);
    OrgDt.GenDirVec[3] = 0.0f;
    OrgDt.GenPtclNum = 1;
    OrgDt.GenIntervalTime = 0.05f;
    OrgDt.GenWaitSubTimer = 0.0f;
    OrgDt.SpreadAng = RAD(15.0f);
    OrgDt.MaxGenSpd = 0.65f * WalkSpd;
    OrgDt.MinGenSpd = 0.8f * OrgDt.MaxGenSpd;
    OrgDt.TexFileNo = PTCL_TEX_FILE;
    OrgDt.TexNo = PTCL_TEX_FILE;
    OrgDt.ForDemoFlag = 0;
    FallWaterParticle_Make(&OrgDt, OrgPos[1]);
}

/* The four sluice gates ("suimon") stand in a square; the water of each flows away from the middle. */
static sgVec4 OrgPosAry[4] = {
    { 860.0f, -20.0f, -575.0f, 1.0f }, { -860.0f, -20.0f, -575.0f, 1.0f }, { 860.0f, -20.0f, -2300.0f, 1.0f }, { -860.0f, -20.0f, -2300.0f, 1.0f }
};
static sgVec4 WaterSpdAry[4] = {
    { METER(1.4f), METER(-0.6f), METER(1.4f), 0.0f }, { METER(-1.4f), METER(-0.6f), METER(1.4f), 0.0f },
    { METER(1.4f), METER(-0.6f), METER(-1.4f), 0.0f }, { METER(-1.4f), METER(-0.6f), METER(-1.4f), 0.0f }
};

/* the same water once for the demo and once for the game; the demo's is spread over a greater height */
// XBOX 0x0003d830 PC 0x004361b0
void FallWaterParticle_SuimonOpen4_Demo(void)
{
    int No;
    for (No = 0; No < 4; No++) FallWaterParticle_SuimonOpen(OrgPosAry[No], WaterSpdAry[No], METER(0.6f), METER(0.2f), METER(0.3f), 1);
}

// XBOX 0x0003d880 PC 0x00436200
void FallWaterParticle_SuimonOpen4(void)
{
    int No;
    for (No = 0; No < 4; No++) FallWaterParticle_SuimonOpen(OrgPosAry[No], WaterSpdAry[No], METER(0.6f), METER(0.12f), METER(0.3f), 0);
}

/* Water without end from an upright rectangle with its middle at OrgPos, across the direction of WaterSpd. */
// XBOX 0x0003d470 PC 0x00435e10
static void FallWaterParticle_SuimonOpen(float *OrgPos, float *WaterSpd, float WaterWidth, float WaterHeight, float FloorY, int ForDemoFlag)
{
    PtclOrgData OrgDt;
    sgVec4 WidthVec;

    WidthVec[0] = WaterSpd[2];
    WidthVec[1] = 0.0f;
    WidthVec[2] = -WaterSpd[0];
    sgVector3Normalize(WidthVec, WidthVec);
    sgVector3Scale(OrgDt.GenPlaneVec1, WidthVec, WaterWidth);
    sgVector3Scale(OrgDt.GenPlaneVec2, sg_vector_unit_y, WaterHeight);
    OrgDt.GenPos[0] = OrgPos[0] - 0.5f * OrgDt.GenPlaneVec1[0];
    OrgDt.GenPos[1] = OrgPos[1] - 0.5f * WaterHeight;
    OrgDt.GenPos[2] = OrgPos[2] - 0.5f * OrgDt.GenPlaneVec1[2];
    OrgDt.GenPos[3] = 1.0f;
    OrgDt.GenPtclWidth = 0.8f * WaterWidth;
    sgVectorCopy(OrgDt.GenDirVec, WaterSpd);
    OrgDt.GenPtclNum = PTCL_NUM_ENDLESS;
    OrgDt.GenIntervalTime = 0.1f;
    OrgDt.GenWaitSubTimer = 0.0f;
    OrgDt.SpreadAng = RAD(15.0f);
    OrgDt.MaxGenSpd = sgVector3Length(WaterSpd);
    OrgDt.MinGenSpd = 0.8f * OrgDt.MaxGenSpd;
    OrgDt.TexFileNo = PTCL_TEX_FILE;
    OrgDt.TexNo = PTCL_TEX_FILE;
    OrgDt.ForDemoFlag = ForDemoFlag;
    FallWaterParticle_Make(&OrgDt, FloorY);
}

/* A pipe that opens downwards: four effects of the same kind. They have been running for 4 seconds when they are first seen. */
// XBOX 0x0003d610 PC 0x00435fa0
void FallWaterParticle_PipeOpen(float *OrgPos, float Diameter, float FloorY)
{
    PtclOrgData OrgDt;
    float RandomWidth;

    RandomWidth = 0.2f * Diameter;
    OrgDt.GenPos[0] = OrgPos[0] - 0.5f * RandomWidth;
    OrgDt.GenPos[1] = OrgPos[1];
    OrgDt.GenPos[2] = OrgPos[2] - 0.5f * RandomWidth;
    OrgDt.GenPos[3] = 1.0f;
    sgVectorScale(OrgDt.GenPlaneVec1, sg_vector_unit_x, RandomWidth);
    sgVectorScale(OrgDt.GenPlaneVec2, sg_vector_unit_z, RandomWidth);
    OrgDt.GenPtclWidth = 0.8f * Diameter;
    OrgDt.GenDirVec[0] = 0.0f;
    OrgDt.GenDirVec[1] = 1.0f;
    OrgDt.GenDirVec[2] = 0.0f;
    OrgDt.GenDirVec[3] = 0.0f;
    OrgDt.GenPtclNum = PTCL_NUM_ENDLESS;
    OrgDt.GenIntervalTime = 0.25f;
    OrgDt.GenWaitSubTimer = -4.0f;
    OrgDt.SpreadAng = RAD(15.0f);
    OrgDt.MaxGenSpd = METER(1.9f);
    OrgDt.MinGenSpd = METER(1.6f);
    OrgDt.TexFileNo = PTCL_TEX_FILE;
    OrgDt.TexNo = PTCL_TEX_FILE;
    OrgDt.ForDemoFlag = 0;
    FallWaterParticle_Make(&OrgDt, FloorY);
    FallWaterParticle_Make(&OrgDt, FloorY);
    FallWaterParticle_Make(&OrgDt, FloorY);
    FallWaterParticle_Make(&OrgDt, FloorY);
}

static void FallWaterParticle_Make(PtclOrgData *pOrgDt, float FloorY)
{
    FallWaterCmnData CmnData;

    CmnData.FloorY = FloorY;
    /* XBOX: an effect like the others; the PC has it drawn with the fog, last of all (particle_fog_order) */
    SupportParticle_sfObjMake(pOrgDt, sizeof(FallWaterCmnData), &CmnData, sizeof(FallWaterPtcl), Generate_OneFallWaterPtcl, FallWaterPtcl_KillCheck,
                              FallWaterPtcl_Calc, FallWaterPtcl_Draw);
}

// XBOX 0x0003c770 PC 0x00435100
static void Generate_OneFallWaterPtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    FallWaterPtcl *pPtcl = PtclAdr;
    float Vec1Rate;
    float Vec2Rate;
    sgVec4 Vec;
    float SpreadTan;

    Vec1Rate = DeflectRandom(0.5f, 0.8f);
    Vec2Rate = DeflectRandom(0.5f, 0.8f);
    memset(pPtcl, 0, sizeof(FallWaterPtcl));
    SupportParticle_MkGenerateSpd(pPtcl->Spd, pOrgDt);
    sgVectorCopy(pPtcl->AfterSpd, pPtcl->Spd);

    /* the upper end starts where the lower one would have been a quarter of a second before */
    SupportParticle_MkGeneratePos(pPtcl->Pos, pOrgDt, Vec1Rate, Vec2Rate);
    sgVector3Scale(Vec, pPtcl->Spd, -0.25f);
    sgVector3Add(pPtcl->AfterPos, pPtcl->Pos, Vec);

    pPtcl->Width = pOrgDt->GenPtclWidth;
    SpreadTan = sgMathSinF(pOrgDt->SpreadAng) / sgMathCosF(pOrgDt->SpreadAng);
    pPtcl->WidthSpdVal = SpreadTan * sgVectorLength(pPtcl->Spd);

    pPtcl->Timer = 0.0f;
    pPtcl->RandVal_1 = rand();
    pPtcl->RandVal_2 = rand();
    pPtcl->SplashTimer = 0.0f;
}

/* Never ends an effect: the water of gates and pipes runs until the scene ends, the demo's until the demo ends; the splash of a foot ends with its one
   particle. */
static int FallWaterPtcl_KillCheck(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    return 0;
}

// XBOX 0x0003c870 PC 0x00435230
static void FallWaterPtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    FallWaterPtcl *PtclAry = pHeadPtcl;
    int PtclNo;
    FallWaterCmnData *pCmnData = pHeadCmn;

    for (PtclNo = 0; PtclNo < PtclNum; PtclNo++) {
        FallWaterPtcl *pPtcl = &PtclAry[PtclNo];
        sgVec4 MvVec;
        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;
        pPtcl->Timer += sfSysEnvSPF();
        if (pPtcl->Timer < 0.0f) continue;      /* never: it starts at 0 */

        pPtcl->WidthSpdVal *= 1.0f - 0.05f * sfSysEnvSPF();
        pPtcl->Width += pPtcl->WidthSpdVal * sfSysEnvSPF();

        pPtcl->Spd[1] += 1960.0f * sfSysEnvSPF();             /* 9.8 m a second squared */
        sgVector3Scale(pPtcl->Spd, pPtcl->Spd, 1.0f - 0.1f * sfSysEnvSPF());
        sgVector3Scale(MvVec, pPtcl->Spd, sfSysEnvSPF());
        sgVector3Add(pPtcl->Pos, pPtcl->Pos, MvVec);

        if (pPtcl->Timer > 0.25f) {             /* until then the upper end does not get faster */
            pPtcl->AfterSpd[1] += 1960.0f * sfSysEnvSPF();
            sgVector3Scale(pPtcl->AfterSpd, pPtcl->AfterSpd, 1.0f - 0.1f * sfSysEnvSPF());
        }
        sgVector3Scale(MvVec, pPtcl->AfterSpd, sfSysEnvSPF());
        sgVector3Add(pPtcl->AfterPos, pPtcl->AfterPos, MvVec);

        if (pPtcl->Pos[1] > pCmnData->FloorY) pPtcl->SplashTimer += sfSysEnvSPF();
        if (pPtcl->SplashTimer > SPLASH_TIME) SupportParticle_OneParticleEnd(pOrgDt, PtclNo);
    }
}

/* BUG (original): all splashes of one effect go into one triangle strip. When two are seen at once, thin triangles join the end of one to the
   beginning of the next. */
// XBOX 0x0003d020 PC 0x004359c0
static void FallWaterPtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    FallWaterPtcl *PtclAry = pHeadPtcl;
    FallWaterCmnData *pCmnData = pHeadCmn;
    int PtclNo;
    sgMat4 Wld2ScrMat;
    sgMat4 Wld2ViewMat;
    sgMat4 View2ScrMat;
    sgTexData *pTex;
    unsigned int cbp;
    int drawn;

    drawn = 0;
    sfCameraGetWorldScreenMatrix(Wld2ScrMat);
    sfCameraGetWorldViewMatrix(Wld2ViewMat);
    sfCameraGetViewScreenMatrix(View2ScrMat);
    pcPrimClear();
    for (PtclNo = 0; PtclNo < PtclNum; PtclNo++) {
        FallWaterPtcl *pPtcl = &PtclAry[PtclNo];
        sgVec4 ScrPos;
        sgVec4 AfterScrPos;
        float inv_w;
        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;
        if (pPtcl->Timer < 0.0f) continue;      /* never */

        sgMatrixMulVector(ScrPos, Wld2ScrMat, pPtcl->Pos);
        sgMatrixMulVector(AfterScrPos, Wld2ScrMat, pPtcl->AfterPos);
        if (ScrPos[3] < SCR_NEAR || AfterScrPos[3] < SCR_NEAR) continue;
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        inv_w = 1.0f / AfterScrPos[3];
        sgVector3Scale(AfterScrPos, AfterScrPos, inv_w);
        if (SCR_OUT(ScrPos) || SCR_OUT(AfterScrPos)) continue;

        drawn |= Make_FallWater_Packet(pPtcl, Wld2ViewMat, View2ScrMat);
        if (pPtcl->SplashTimer > 0.0f) drawn |= Make_SplashWaterOnFloor_Packet(pPtcl, Wld2ScrMat, pCmnData->FloorY);
    }
    if (drawn) {
        pTex = sf2dGetTex(pOrgDt->TexNo, 0);
        cbp = sf2dGetCBP(pOrgDt->TexNo, 0);
        pcTexSet(pTex, 0);
        pcTexSetClut(cbp, 0, 0);
        pcPrimNoZWrite = 1;
        pcPrimDraw(ALPHA_MIX_80, PRIM_STRIP_TEX, TEST_NEAR_ALPHA, 1, pTex, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
        pcPrimNoZWrite = 0;
    }
}

/* The water: a strip from Pos to AfterPos that faces the camera, with one of four pictures. Returns 1 if there is something to draw. */
// XBOX 0x0003c9f0 PC 0x004353f0
static int Make_FallWater_Packet(FallWaterPtcl *pPtcl, float Wld2ViewMat[4][4], float View2ScrMat[4][4])
{
    sgVec4 ViewPos;
    sgVec4 AfterViewPos;
    sgVec4 SideViewVec;
    float inv_w;
    int VtNo;
    int STNo;
    float Alpha;
    sgVec4 Vec;
    sgVec4 ScrPos;
    pcVertex v[4];
    static sgVec4 STQVec[4] = {
        { 0.5f / 256.0f, 0.5f / 256.0f, 1.0f, 0.0f },
        { 64.5f / 256.0f, 0.5f / 256.0f, 1.0f, 0.0f },
        { 128.5f / 256.0f, 0.5f / 256.0f, 1.0f, 0.0f },
        { 192.5f / 256.0f, 0.5f / 256.0f, 1.0f, 0.0f }
    };
    static int rgba[4] = { 0x3c, 0x3c, 0x3e, 0 };

    sgMatrixMulVector(ViewPos, Wld2ViewMat, pPtcl->Pos);
    sgMatrixMulVector(AfterViewPos, Wld2ViewMat, pPtcl->AfterPos);

    /* at right angles to the strip, as the camera sees it */
    SideViewVec[0] = ViewPos[1] - AfterViewPos[1];
    SideViewVec[1] = -(ViewPos[0] - AfterViewPos[0]);
    SideViewVec[2] = 0.0f;
    sgVector3Normalize(SideViewVec, SideViewVec);
    sgVector3Scale(SideViewVec, SideViewVec, pPtcl->Width);

    STNo = pPtcl->RandVal_2 & 3;
    Alpha = 5.0f + 60.0f / (1.0f + pPtcl->Timer);

    for (VtNo = 0; VtNo < 4; VtNo++) {          /* bit 0: left or right, bit 1: lower or upper end */
        float SideVecMul;
        float *ViewPosPtr;

        v[VtNo].u = STQVec[STNo][0];
        if (VtNo & 1) v[VtNo].u += 63.0f / 256.0f;
        v[VtNo].v = STQVec[STNo][1];
        if (VtNo & 2) v[VtNo].v += 63.0f / 256.0f;
        v[VtNo].col = PTCL_RGBA(rgba[0], rgba[1], rgba[2], Alpha);

        if (VtNo & 2) {
            ViewPosPtr = AfterViewPos;
            SideVecMul = 0.5f;
            if (VtNo & 1) SideVecMul = -SideVecMul;
        } else {
            ViewPosPtr = ViewPos;
            SideVecMul = 0.5f;
            if (VtNo & 1) SideVecMul = -SideVecMul;
        }

        sgVector3Scale(Vec, SideViewVec, SideVecMul);
        sgVector3Add(Vec, ViewPosPtr, Vec);
        sgMatrixMulVector(ScrPos, View2ScrMat, Vec);
        if (ScrPos[3] < SCR_NEAR) return 0;
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) return 0;

        v[VtNo].x = SCR_X(ScrPos[0]);
        v[VtNo].y = SCR_Y(ScrPos[1]);
        v[VtNo].z = ScrPos[2];
    }
    pcPrimQuad(&v[0], &v[1], &v[3], &v[2]);
    return 1;
}

/* The splash: an eight-sided bowl without a floor. Its lower edge lies on the ground and is nearly clear, the upper one is wider. It opens in 0.4
   seconds, trembling three times a second, sinks back in the last 0.24 and fades in the last 0.16. Returns 1 if there is something to draw, but 0 as
   soon as a corner is too near or too far beside the picture. */
// XBOX 0x0003ccb0 PC 0x004356a0
static int Make_SplashWaterOnFloor_Packet(FallWaterPtcl *pPtcl, float Wld2ScrMat[4][4], float FloorY)
{
    float RRate;
    sgVec4 CenterPos;
    float SplashRadius;
    int AngNo;
    float SplashTopY;
    float AlphaRate;
    float TopYRate;

    RRate = 2.5f * pPtcl->SplashTimer;
    if (RRate > 1.0f) RRate = 1.0f;
    RRate *= 0.85f + 0.15f * sgMathCosF(RAD(180.0f) * 2.0f * 3.0f * pPtcl->SplashTimer);

    /* wider for wide water, and by 6% for each meter a second it falls */
    SplashRadius = RRate * (0.5f * (1.65f * pPtcl->Width) * (1.0f + 0.06f * 0.005f * sgMathAbsF(pPtcl->Spd[1])));

    TopYRate = 1.0f / (SPLASH_TIME * 0.6f) * (SPLASH_TIME - pPtcl->SplashTimer);
    if (TopYRate > 1.0f) TopYRate = 1.0f;
    SplashTopY = FloorY - TopYRate * SplashRadius * (0.6f + 0.4f * ((pPtcl->RandVal_1 >> 15 & 0x7f) / 127.0f));
    AlphaRate = 6.25f * (SPLASH_TIME - pPtcl->SplashTimer);
    if (AlphaRate > 1.0f) AlphaRate = 1.0f;

    sgVectorCopy(CenterPos, pPtcl->Pos);
    CenterPos[1] = FloorY;                      /* XBOX: these two lines; nothing reads either number */
    CenterPos[3] = 1.0f;
    for (AngNo = 0; AngNo <= 8; AngNo++) {      /* the ninth corner is the first again */
        float Ang;
        float SinVal;
        float CosVal;
        int RNo;

        Ang = RAD(45.0f) * AngNo;
        SinVal = sgMathSinF(Ang);
        CosVal = sgMathCosF(Ang);
        for (RNo = 0; RNo < 2; RNo++) {         /* 0: the upper edge, 1: the lower one */
            float inv_w;
            float PosRadius;
            float PosY;
            float STRadius;
            float Alpha;
            sgVec4 Pos;
            sgVec4 ScrPos;
            float x, y;

            if (RNo == 0) {
                PosRadius = SplashRadius;
                STRadius = 31.5f / 256.0f;
                Alpha = 80.0f * AlphaRate;
                PosY = SplashTopY;
            } else {
                PosRadius = 0.3f * SplashRadius;
                STRadius = 3.15f / 256.0f;
                Alpha = 20.0f * AlphaRate;
                PosY = FloorY;
            }

            Pos[0] = CenterPos[0] + PosRadius * SinVal;
            Pos[1] = PosY;
            Pos[2] = CenterPos[2] + PosRadius * CosVal;
            Pos[3] = 1.0f;

            sgMatrixMulVector(ScrPos, Wld2ScrMat, Pos);
            if (ScrPos[3] < SCR_NEAR) return 0;
            inv_w = 1.0f / ScrPos[3];
            sgVector3Scale(ScrPos, ScrPos, inv_w);
            if (SCR_OUT(ScrPos)) return 0;

            x = SCR_X(ScrPos[0]);
            y = SCR_Y(ScrPos[1]);
            pcPrimPoint(x, y, ScrPos[2], 0.125f + STRadius * SinVal, 0.125f + STRadius * CosVal, PTCL_RGBA(0x3c, 0x3c, 0x3c, Alpha));
        }
    }
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
