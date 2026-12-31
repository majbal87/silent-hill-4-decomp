/* sh4/game/effect/particle/smoke_rising.c: smoke that rises, spreads as its pressure falls and flattens out under a ceiling. Three places have it: a
   door in the forest world, the burnt house there, and Richard on the electric chair. The first functions start it there; the rest moves and draws
   it, called by support_particle.c. */
#include "game_effect.h"
#include "gamemain.h"
#include "camera_funcs.h"

typedef struct {
    float CeilingY;                             /* 00 */
    float CeilingAffectDist;                    /* 04 this near to the ceiling the smoke goes more and more sideways */
    unsigned char RGBA[4];                      /* 08 */
    float AccelY;                               /* 0c */
    float AverageXZDiameter;                    /* 10 */
    float AverageHeight;                        /* 14 */
    float PressRate;                            /* 18 the pressure it starts with, about */
    float DiffPressAdjRate;                     /* 1c how fast that falls: this part of what is above 1, in a second */
    float MaxLifeTime;                          /* 20 */
    AirData *pAirData;                          /* 24 0: still air */
    sgVec4 AirOfsVec;                           /* 28 where the places of pAirData are measured from */
} SmokeRisingCmnData;                           /* 0x38 bytes */

typedef struct {
    sgVec4 Pos;                                 /* 00 */
    sgVec4 Spd;                                 /* 10 */
    short Step;                                 /* 20 not used */
    float Timer;                                /* 24 */
    float XZDiameter;                           /* 28 */
    float Height;                               /* 2c */
    float LifeTime;                             /* 30 */
    float RotAng;                               /* 34 */
    float PressRate;                            /* 38 the pressure inside: goes to 1, and the smoke grows as it falls */
    int RandVal;                                /* 3c which picture, and how it turns */
} SmokeRisingPtcl;                              /* 0x40 bytes */

typedef struct {
    float Pos[4];                               /* 00 the height is not used */
    float SmokeWidth;                           /* 10 */
    float GenDirAngY;                           /* 14 */
    int LifeTime;                               /* 18 seconds */
    float IntervalTime;                         /* 1c */
} BurntHouse_SmokePosData;                      /* 0x20 bytes */

static void SmokeRisingParticle_Make(PtclOrgData *pOrgDt, SmokeRisingCmnData *pCmnDt);
static void Generate_OnePtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn);
static void SmokeRisingPtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static void SmokeRisingPtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static int Make_SmokeRising_Packet(SmokeRisingPtcl *pPtcl, SmokeRisingCmnData *pCmnDt, float Lcl2ScrMat[4][4]);

/* not used: SmokeRising_FromSpaceDoor gives its smoke no air */
static AirAttractArea SmokeFromSpaceDoor_AttractAry[2] = {
    { { METER(0.2f), METER(-1.5f), 0.0f }, METER(0.4f), METER(-2.0f), 0.0f },
    { { METER(-0.1f), METER(-3.0f), METER(0.1f) }, METER(0.3f), METER(-1.5f), 0.0f }
};
static AirFlowArea SmokeFromSpaceDoor_FlowAry[1] = {
    { { 0.0f, METER(2.5f), 0.0f }, METER(0.4f), { 1960.0f * 0.5f, 1960.0f * 3.0f, 1960.0f * 0.2f }, 0.0f }
};
static AirData SmokeFromSpaceDoor_AirData = { SmokeFromSpaceDoor_AttractAry, 2, SmokeFromSpaceDoor_FlowAry, 1 };

/* The smoke at door 19 of scene 20 in the forest, once Jasper is gone (ev_forest0_fr20_098_exec): five effects from the same place, each leaning
   more to +z than the one before. It starts on a strip 0.2 m wide that goes from GenLinePos1 up to the height of GenLinePos2; the only caller gives
   the same place twice. */
// XBOX 0x000410d0 PC 0x00439b80
void SmokeRising_FromSpaceDoor(float *GenLinePos1, float *GenLinePos2, float CeilingY)
{
    PtclOrgData OrgDt;
    SmokeRisingCmnData CmnDt;
    int LoopNo;
    static sgVec4 VecA = { METER(0.5f), 0.0f, 0.0f, 0.0f };                 /* not used */
    static sgVec4 VecB = { 0.0f, METER(-0.2f), METER(0.5f), 0.0f };         /* not used */
    static sgVec4 Vec1 = { METER(0.2f), 0.0f, 0.0f, 0.0f };

    sgVectorCopy(OrgDt.GenPos, GenLinePos1);
    OrgDt.GenPos[3] = 1.0f;
    sgVectorCopy(OrgDt.GenPlaneVec1, Vec1);
    sgVectorCopy(OrgDt.GenPlaneVec2, sg_vector_zero);
    OrgDt.GenPlaneVec2[1] = GenLinePos2[1] - GenLinePos1[1];
    OrgDt.GenDirVec[0] = 0.0f;
    OrgDt.GenDirVec[1] = -1.0f;
    OrgDt.GenDirVec[2] = 0.3f;                  /* replaced below */
    OrgDt.GenPtclNum = PTCL_NUM_ENDLESS;
    OrgDt.GenIntervalTime = 0.6f;
    OrgDt.GenWaitSubTimer = -3.0f;
    OrgDt.SpreadAng = RAD(15.0f);
    OrgDt.MaxGenSpd = METER(1.1);
    OrgDt.MinGenSpd = METER(0.8f);
    OrgDt.TexFileNo = PTCL_TEX_FILE;
    OrgDt.TexNo = PTCL_TEX_FILE;
    OrgDt.ForDemoFlag = 0;
    CmnDt.CeilingY = CeilingY;
    CmnDt.CeilingAffectDist = METER(0.6f);
    CmnDt.RGBA[0] = 0x2b;
    CmnDt.RGBA[1] = 0x2d;
    CmnDt.RGBA[2] = 0x32;
    CmnDt.RGBA[3] = 0x28;
    CmnDt.AccelY = METER(-2.0f);
    CmnDt.AverageXZDiameter = METER(0.3f);
    CmnDt.AverageHeight = CmnDt.AverageXZDiameter * 2.3f;
    CmnDt.PressRate = 5.0f;
    CmnDt.DiffPressAdjRate = 0.16f;
    CmnDt.MaxLifeTime = 5.0f;
    CmnDt.pAirData = 0;
    sgVectorCopy(CmnDt.AirOfsVec, GenLinePos1);
    CmnDt.AirOfsVec[1] = CeilingY;

    for (LoopNo = 0; LoopNo < 4; LoopNo++) {
        OrgDt.GenDirVec[2] = LoopNo / 7.5f;
        SmokeRisingParticle_Make(&OrgDt, &CmnDt);
    }
    OrgDt.GenDirVec[2] = 0.65f;
    SmokeRisingParticle_Make(&OrgDt, &CmnDt);
}

static BurntHouse_SmokePosData SmokePosData_fr23[24] = {
    { { 3374.0f, -100.0f, 1442.0f, 1.0f }, 100.0f, RAD(20.0f), 13, 0.4f },
    { { 3980.0f, -150.0f, 1680.0f, 1.0f }, 160.0f, RAD(80.0f), 13, 0.6f },
    { { 4100.0f, -150.0f, 1380.0f, 1.0f }, 200.0f, RAD(80.0f), 20, 0.6f },
    { { 3900.0f, -150.0f, 1330.0f, 1.0f }, 240.0f, RAD(80.0f), 30, 1.0f },
    { { 3700.0f, -150.0f, 1580.0f, 1.0f }, 140.0f, RAD(80.0f), 15, 0.6f },
    { { 3694.0f, -150.0f, 2000.0f, 1.0f }, 50.0f, RAD(20.0f), 6, 0.4f },
    { { 4000.0f, -150.0f, 2300.0f, 1.0f }, 180.0f, RAD(80.0f), 10, 0.5f },
    { { 3928.0f, -100.0f, 2564.0f, 1.0f }, 140.0f, RAD(60.0f), 10, 0.4f },
    { { 3828.0f, -100.0f, 2764.0f, 1.0f }, 180.0f, RAD(40.0f), 18, 0.8f },
    { { 3788.0f, -100.0f, 2664.0f, 1.0f }, 100.0f, RAD(20.0f), 15, 0.6f },
    { { 4077.0f, -150.0f, 2610.0f, 1.0f }, 60.0f, RAD(30.0f), 7, 0.4f },
    { { 3906.0f, -150.0f, 2625.0f, 1.0f }, 20.0f, RAD(35.0f), 5, 0.4f },
    { { 3286.0f, 0.0f, 2696.0f, 1.0f }, 60.0f, RAD(20.0f), 8, 0.5f },
    { { 2985.0f, 0.0f, 1980.0f, 1.0f }, 40.0f, RAD(180.0f), 5, 0.4f },
    { { 3072.0f, 0.0f, 2219.0f, 1.0f }, 80.0f, RAD(10.0f), 6, 0.4f },
    { { 2800.0f, 0.0f, 1586.0f, 1.0f }, 40.0f, RAD(30.0f), 4, 0.4f },
    { { 2522.0f, 0.0f, 1684.0f, 1.0f }, 80.0f, RAD(-10.0f), 7, 0.5f },
    { { 2196.0f, 0.0f, 1532.0f, 1.0f }, 40.0f, RAD(30.0f), 4, 0.4f },
    { { 2920.0f, 0.0f, 2647.0f, 1.0f }, 60.0f, RAD(20.0f), 5, 0.4f },
    { { 2650.0f, 0.0f, 1211.0f, 1.0f }, 60.0f, RAD(20.0f), 5, 0.4f },
    { { 3265.0f, -150.0f, 789.0f, 1.0f }, 100.0f, RAD(60.0f), 8, 0.4f },
    { { 3265.0f, -150.0f, 789.0f, 1.0f }, 60.0f, RAD(60.0f), 5, 0.4f },
    { { 3160.0f, 0.0f, 550.0f, 1.0f }, 60.0f, RAD(-10.0f), 4, 0.4f },
    { { 3622.0f, 0.0f, 1100.0f, 1.0f }, 80.0f, RAD(-10.0f), 5, 0.4f }
};
static AirAttractArea AirAttractData_fr23[1] = { { { 3482.0f, -2000.0f, 2310.0f }, 1800.0f, 400.0f, 0.0f } };
static AirFlowArea AirFlowData_fr23[1] = { { { 3508.0f, -2200.0f, 2125.0f }, 3000.0f, { -200.0f, 34.0f, 100.0f }, 0.0f } };
static AirData AirData_fr23 = { AirAttractData_fr23, 1, AirFlowData_fr23, 1 };

/* The burnt house in the forest, scene 23: smoke from 24 places, with a wind. It has been rising for 8 seconds when it is first seen.
   BUG (original): the height of the places is not taken over, so all of it starts at height 0; for 14 of them that is 0.5 or 0.75 m too low. */
// XBOX 0x00041310 PC 0x00439d90
void SmokeRising_FromBurntHouse_fr23(void)
{
    PtclOrgData OrgDt;
    SmokeRisingCmnData CmnDt;
    int DtNo;
    BurntHouse_SmokePosData *pDt;
    float GenVecLen;

    sgVectorCopy(OrgDt.GenPos, sg_vector_zero);
    sgVectorCopy(OrgDt.GenPlaneVec1, sg_vector_zero);
    sgVectorCopy(OrgDt.GenPlaneVec2, sg_vector_zero);
    sgVectorCopy(OrgDt.GenDirVec, sg_vector_zero);
    OrgDt.GenDirVec[1] = -1.0f;
    OrgDt.GenPtclNum = PTCL_NUM_ENDLESS;
    OrgDt.GenIntervalTime = 0.5f;
    OrgDt.GenWaitSubTimer = -8.0f;
    OrgDt.SpreadAng = RAD(10.0f);
    OrgDt.MaxGenSpd = METER(1.1);
    OrgDt.MinGenSpd = METER(0.8f);
    OrgDt.TexFileNo = PTCL_TEX_FILE;
    OrgDt.TexNo = PTCL_TEX_FILE;
    OrgDt.ForDemoFlag = 0;
    CmnDt.CeilingY = METER(-100.0f);
    CmnDt.CeilingAffectDist = METER(1.0f);
    CmnDt.RGBA[0] = 0x2b;
    CmnDt.RGBA[1] = 0x2d;
    CmnDt.RGBA[2] = 0x32;
    CmnDt.RGBA[3] = 0x28;
    CmnDt.AccelY = METER(-2.0f);
    CmnDt.AverageXZDiameter = METER(0.5f);
    CmnDt.AverageHeight = CmnDt.AverageXZDiameter * 2.3f;
    CmnDt.PressRate = 2.0f;
    CmnDt.DiffPressAdjRate = 0.1f;
    CmnDt.MaxLifeTime = 10.0f;
    CmnDt.pAirData = &AirData_fr23;
    sgVectorCopy(CmnDt.AirOfsVec, sg_vector_zero);

    for (DtNo = 0; DtNo < sizeof(SmokePosData_fr23) / sizeof(SmokePosData_fr23[0]); DtNo++) {
        pDt = &SmokePosData_fr23[DtNo];
        GenVecLen = pDt->SmokeWidth * 0.25f;

        OrgDt.GenPos[0] = pDt->Pos[0] - GenVecLen;
        OrgDt.GenPos[2] = pDt->Pos[2] - GenVecLen;
        OrgDt.GenPlaneVec1[0] = GenVecLen;
        OrgDt.GenPlaneVec1[2] = GenVecLen;
        OrgDt.GenDirVec[0] = 0.7f * sgMathSinF(pDt->GenDirAngY);
        OrgDt.GenDirVec[2] = 0.7f * sgMathCosF(pDt->GenDirAngY);

        CmnDt.AverageXZDiameter = pDt->SmokeWidth;
        CmnDt.AverageHeight = CmnDt.AverageXZDiameter * 2.3f;
        CmnDt.MaxLifeTime = pDt->LifeTime;
        OrgDt.GenIntervalTime = pDt->IntervalTime;
        SmokeRisingParticle_Make(&OrgDt, &CmnDt);
    }
}

/* The body on the electric chair: smoke from a line along z with the length OrgZWidth and its middle at OrgPos (electric_chair.c). */
// XBOX 0x00041590 PC 0x00439fe0
void SmokeRising_FromRichard_bd15(float *OrgPos, float OrgZWidth, float SmokeWidth, int AlphaVal, unsigned int DemoFlag)
{
    PtclOrgData OrgDt;
    SmokeRisingCmnData CmnDt;
    sgVec4 Vec;

    Vec[0] = OrgPos[0];
    Vec[1] = OrgPos[1];
    Vec[2] = OrgPos[2] - OrgZWidth * 0.5;
    Vec[3] = 1.0f;
    sgVectorCopy(OrgDt.GenPos, Vec);
    sgVector3Scale(Vec, sg_vector_unit_z, OrgZWidth);
    sgVectorCopy(OrgDt.GenPlaneVec1, Vec);
    sgVectorCopy(OrgDt.GenPlaneVec2, sg_vector_zero);
    sgVector3Scale(OrgDt.GenDirVec, sg_vector_unit_y, -1.0f);
    OrgDt.GenPtclNum = PTCL_NUM_ENDLESS;
    OrgDt.GenIntervalTime = 0.3f;
    OrgDt.GenWaitSubTimer = 0.0f;
    OrgDt.SpreadAng = RAD(10.0f);
    OrgDt.MaxGenSpd = METER(0.2f);
    OrgDt.MinGenSpd = METER(0.0f);
    OrgDt.TexFileNo = PTCL_TEX_FILE;
    OrgDt.TexNo = PTCL_TEX_FILE;
    OrgDt.ForDemoFlag = DemoFlag != 0;
    CmnDt.CeilingY = METER(-100.0f);
    CmnDt.CeilingAffectDist = METER(1.0f);
    CmnDt.RGBA[0] = 0x37;
    CmnDt.RGBA[1] = 0x3c;
    CmnDt.RGBA[2] = 0x46;
    CmnDt.RGBA[3] = AlphaVal;
    CmnDt.AccelY = METER(-1.6f);
    CmnDt.AverageXZDiameter = SmokeWidth * 0.5f;
    CmnDt.AverageHeight = CmnDt.AverageXZDiameter * 4.0f;
    CmnDt.PressRate = 2.0f;
    CmnDt.DiffPressAdjRate = 0.3f;
    CmnDt.MaxLifeTime = 5.0f;
    CmnDt.pAirData = 0;
    sgVectorCopy(CmnDt.AirOfsVec, sg_vector_zero);
    SmokeRisingParticle_Make(&OrgDt, &CmnDt);
}

static void SmokeRisingParticle_Make(PtclOrgData *pOrgDt, SmokeRisingCmnData *pCmnDt)
{
    SupportParticle_sfObjMake(pOrgDt, sizeof(SmokeRisingCmnData), pCmnDt, sizeof(SmokeRisingPtcl), Generate_OnePtcl, 0, SmokeRisingPtcl_Calc,
                              SmokeRisingPtcl_Draw);
}

// XBOX 0x00040540 PC 0x00439010
static void Generate_OnePtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    SmokeRisingPtcl *pPtcl = PtclAdr;
    SmokeRisingCmnData *pCmnDt = pHeadCmn;
    float Vec1Rate = sgMathRandF();
    float Vec2Rate = sgMathRandF();

    SupportParticle_MkGeneratePos(pPtcl->Pos, pOrgDt, Vec1Rate, Vec2Rate);
    SupportParticle_MkGenerateSpd(pPtcl->Spd, pOrgDt);
    pPtcl->Step = 0;
    pPtcl->Timer = 0.0f;
    pPtcl->XZDiameter = pCmnDt->AverageXZDiameter * (1.0f + 0.25f * sgMathRandF());
    pPtcl->Height = pCmnDt->AverageHeight;
    pPtcl->LifeTime = pCmnDt->MaxLifeTime * (0.8f + 0.2f * sgMathRandF());
    pPtcl->PressRate = pCmnDt->PressRate * (0.5f + sgMathRandF());
    pPtcl->RotAng = RAD(360.0f) * (sgMathRandF() - 0.5f);
    pPtcl->RandVal = rand();
}

// MATCH: the blocks of AccelVec and MvVec are certain as far as they go: a vector counts more for its place in the stack for every sine, cosine or root in its
// block (tools/xbox/compiler/frame.py), and the program's places need these. The second pair of brackets in RotSpd's first line is one form of many:
// without one entry more in the compiler's table of expressions the three sums of Timer and AddRotTime have their sides the other way round.
// XBOX 0x00040600 PC 0x004390d0
static void SmokeRisingPtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    SmokeRisingPtcl *PtclAry = pHeadPtcl;
    int PtclNo;
    SmokeRisingCmnData *pCmnDt = pHeadCmn;

    for (PtclNo = 0; PtclNo < PtclNum; PtclNo++) {
        SmokeRisingPtcl *pPtcl = &PtclAry[PtclNo];
        float RotSpd;
        float ExpandLenRate;
        float NextPressRate;

        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;
        pPtcl->Timer += sfSysEnvSPF();
        if (pPtcl->Timer < 0.0f) continue;      /* never: it starts at 0 */

        /* each turns with its own speed, one way or the other, up to 18 degrees a second */
        RotSpd = RAD(100.0f) * (0.5f - ((pPtcl->RandVal >> 6 & 0x1ff) / 511.0f));
        if (RotSpd > RAD(10.0f)) RotSpd = RAD(10.0f) + 0.2f * (RotSpd - RAD(10.0f));
        else if (RotSpd < RAD(-10.0f)) RotSpd = RAD(-10.0f) + 0.2f * (RotSpd + RAD(10.0f));
        pPtcl->RotAng += RotSpd * sfSysEnvSPF();
        pPtcl->RotAng = sgMathAngleRegulateF(pPtcl->RotAng);

        /* it rises, and the air moves it: the places of the wind go round in a circle of up to 0.4 m, once in three seconds */
        {
            sgVec4 AccelVec;
            sgVec4 AddSpdVec;

            sgVectorCopy(AccelVec, sg_vector_zero);
            AccelVec[1] = pCmnDt->AccelY;
            if (pCmnDt->pAirData) {
                sgVec4 AirAccelVec;
                sgVec4 OfsVec;
                float FreqAmp;
                float CosVal;
                float SinVal;
                float AddRotTime;
                float PulsAffRate;

                /* each was to be up to 2 seconds ahead. BUG (original): rand() has only 15 bits, so bits 10 to 17 give 31 at most, and that is a
                   quarter of a second: all go round nearly together */
                AddRotTime = 2.0f * ((pPtcl->RandVal >> 10 & 0xff) / 255.0f);
                /* BUG (original): the wind was probably to swell and fade slowly. But IntervalSubTimer is the time until the next smoke, at most 1.6 seconds,
                   so FreqAmp is always between 0.76 and 0.8. */
                FreqAmp = -0.2f + 0.6f * sgMathCosF(0.2f * pOrgDt->IntervalSubTimer) + 0.4f * sgMathCosF(0.13f * pOrgDt->IntervalSubTimer);
                PulsAffRate = 0.7f + 0.3 * sgMathCosF(RAD(180.0f) * (pPtcl->Timer + AddRotTime));
                CosVal = sgMathCosF(RAD(120.0f) * (pPtcl->Timer + AddRotTime));
                SinVal = sgMathSinF(RAD(120.0f) * (pPtcl->Timer + AddRotTime));

                OfsVec[0] = pCmnDt->AirOfsVec[0] + SinVal * PulsAffRate * METER(0.4f);
                OfsVec[1] = pCmnDt->AirOfsVec[1];
                OfsVec[2] = pCmnDt->AirOfsVec[2] + CosVal * PulsAffRate * METER(0.4f);
                SupportParticle_MkAirAccelVector(AirAccelVec, pPtcl->Pos, pCmnDt->pAirData, OfsVec, FreqAmp);
                sgVector3Add(AccelVec, AccelVec, AirAccelVec);
            }
            sgVector3Scale(AddSpdVec, AccelVec, sfSysEnvSPF());
            sgVector3Add(pPtcl->Spd, pPtcl->Spd, AddSpdVec);
        }
        pPtcl->Spd[1] *= 1.0f - 4.0f * sfSysEnvSPF();
        pPtcl->Spd[0] *= 1.0 - 2.0f * sfSysEnvSPF();
        pPtcl->Spd[2] *= 1.0 - 2.0f * sfSysEnvSPF();

        {
            sgVec4 MvVec;

            sgVector3Scale(MvVec, pPtcl->Spd, sfSysEnvSPF());
            if (pPtcl->Pos[1] < pCmnDt->CeilingY + pCmnDt->CeilingAffectDist) {
                float AffectRate = 1.0f - (pPtcl->Pos[1] - pCmnDt->CeilingY) / pCmnDt->CeilingAffectDist;
                MvVec[1] *= 1.0f - AffectRate;
                MvVec[0] *= 1.0f + AffectRate;
                MvVec[2] *= 1.0f + AffectRate;
            }
            sgVector3Add(pPtcl->Pos, pPtcl->Pos, MvVec);
        }

        /* the pressure falls, and the smoke grows: more in width than in height */
        NextPressRate = pPtcl->PressRate - (pPtcl->PressRate - 1.0f) * pCmnDt->DiffPressAdjRate * sfSysEnvSPF();
        ExpandLenRate = sgMathSqrtF(pPtcl->PressRate / NextPressRate);
        pPtcl->PressRate = NextPressRate;
        pPtcl->XZDiameter *= 1.0f + 1.4f * (ExpandLenRate - 1.0f);
        pPtcl->Height *= 1.0 + 0.5 * (ExpandLenRate - 1.0f);

        if (pPtcl->Timer > pPtcl->LifeTime) SupportParticle_OneParticleEnd(pOrgDt, PtclNo);
    }
}

// XBOX 0x00040d40 PC 0x00439800
static void SmokeRisingPtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    SmokeRisingPtcl *PtclAry = pHeadPtcl;
    int PtclNo;
    SmokeRisingCmnData *pCmnDt = pHeadCmn;
    sgMat4 Wld2ScrMat;
    sgMat4 View2ScrMat;                         /* not used */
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
        SmokeRisingPtcl *pPtcl = &PtclAry[PtclNo];
        sgVec4 ScrPos;
        sgMat4 Lcl2ScrMat;
        float inv_w;
        sgMat4 Lcl2WldMat;
        float PolyXZRate;
        float PolyYRate;

        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;
        if (pPtcl->Timer < 0.0f) continue;      /* never */

        sgMatrixMulVector(ScrPos, Wld2ScrMat, pPtcl->Pos);
        if (ScrPos[3] < SCR_NEAR) continue;
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) continue;

        /* under the ceiling up to five times as wide, and flatter */
        if (pPtcl->Pos[1] < pCmnDt->CeilingY + pCmnDt->CeilingAffectDist) {
            float AffectRate = 1.0f - (pPtcl->Pos[1] - pCmnDt->CeilingY) / pCmnDt->CeilingAffectDist;
            PolyXZRate = 1.0f + 4.0f * AffectRate;
            PolyYRate = 1.0 - 0.7 * AffectRate;
        } else {
            PolyXZRate = PolyYRate = 1.0f;
        }

        sgMatrixRotZ(Lcl2WldMat, sg_matrix_unit, pPtcl->RotAng);
        Lcl2WldMat[0][0] = Lcl2WldMat[0][0] * pPtcl->XZDiameter * PolyXZRate;
        Lcl2WldMat[1][0] = Lcl2WldMat[1][0] * pPtcl->XZDiameter * PolyXZRate;
        Lcl2WldMat[0][1] = Lcl2WldMat[0][1] * pPtcl->Height * PolyYRate;
        Lcl2WldMat[1][1] = Lcl2WldMat[1][1] * pPtcl->Height * PolyYRate;
        sgMatrixMul(Lcl2WldMat, RotZ2CamZMat, Lcl2WldMat);
        sgVectorCopy(Lcl2WldMat[3], pPtcl->Pos);
        sgMatrixMul(Lcl2ScrMat, Wld2ScrMat, Lcl2WldMat);
        drawn |= Make_SmokeRising_Packet(pPtcl, pCmnDt, Lcl2ScrMat);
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

/* One piece of smoke: a flat picture, one of three; the last stands in the table twice and so comes twice as often. It is fainter in its first 0.3
   seconds, in the last 0.6 of its life, and nearer than 1.1 m. Returns 1 if there is something to draw. */
// XBOX 0x00040a60 PC 0x004394e0
static int Make_SmokeRising_Packet(SmokeRisingPtcl *pPtcl, SmokeRisingCmnData *pCmnDt, float Lcl2ScrMat[4][4])
{
    float inv_w;
    int VtNo;
    int STNo;
    float TimeAlphaRate;
    float SmokeAlphaRate;
    sgVec4 Center2LclPosVec[4] = {
        { -0.5f, -0.5f, 0.0f, 1.0f }, { 0.5f, -0.5f, 0.0f, 1.0f }, { -0.5f, 0.5f, 0.0f, 1.0f }, { 0.5f, 0.5f, 0.0f, 1.0f }
    };
    sgVec4 ScrPos;
    static sgVec4 STQVec[4] = {
        { 192.5f / 256.0f, 0.5f / 256.0f, 1.0f, 0.0f },
        { 64.5f / 256.0f, 0.5f / 256.0f, 1.0f, 0.0f },
        { 128.5f / 256.0f, 0.5f / 256.0f, 1.0f, 0.0f },
        { 192.5f / 256.0f, 0.5f / 256.0f, 1.0f, 0.0f }
    };
    pcVertex v[4];

    if (pPtcl->Timer < 0.3f) TimeAlphaRate = pPtcl->Timer * 3.3343332f;
    else if (pPtcl->Timer > pPtcl->LifeTime * 0.4f) TimeAlphaRate = (pPtcl->LifeTime - pPtcl->Timer) / (pPtcl->LifeTime * 0.6f);
    else TimeAlphaRate = 1.0f;
    STNo = pPtcl->RandVal & 3;

    for (VtNo = 0; VtNo < 4; VtNo++) {
        sgMatrixMulVector(ScrPos, Lcl2ScrMat, Center2LclPosVec[VtNo]);
        if (ScrPos[3] < SCR_NEAR) return 0;
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) return 0;

        if (VtNo == 0) {
            float NearAlphaRate = (ScrPos[3] - SCR_NEAR) / METER(0.8f);
            if (NearAlphaRate > 1.0f) NearAlphaRate = 1.0f;
            if (NearAlphaRate < 0.0f) NearAlphaRate = 0.0f;
            SmokeAlphaRate = TimeAlphaRate * NearAlphaRate;
        }

        v[VtNo].u = STQVec[STNo][0];
        if (VtNo & 1) v[VtNo].u += 63.0f / 256.0f;
        v[VtNo].v = STQVec[STNo][1];
        if (VtNo & 2) v[VtNo].v += 63.0f / 256.0f;
        v[VtNo].x = SCR_X(ScrPos[0]);
        v[VtNo].y = SCR_Y(ScrPos[1]);
        v[VtNo].z = ScrPos[2];
        v[VtNo].col = PTCL_RGBA(pCmnDt->RGBA[0], pCmnDt->RGBA[1], pCmnDt->RGBA[2], pCmnDt->RGBA[3] * SmokeAlphaRate);
    }
    pcPrimQuad(&v[0], &v[2], &v[3], &v[1]);
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
