/* sh4/game/effect/particle/fire.c: a fire: flames that rise from one point, blue at first and then yellow. The candlesticks (candlestick_fire.c) and
   the burning Jasper (jasper_fire.c) are made of such fires; how flames are started and kept: support_particle.c.

   The owner keeps a FireWork. The flames look into it in every frame, so he can move the fire (FIRE_MOVE) and change its colors while it burns. */
#include "game_effect.h"
#include "gamemain.h"
#include "camera_funcs.h"
#include <string.h>

typedef struct {
    FireWork *pFireW;                           /* 0 */
    float AboutFireHeight;                      /* 4 */
    float LifeTime;                             /* 8 */
} FireCmnData;                                  /* 0xc bytes */

typedef struct {
    sgVec4 Pos;                                 /* 00 */
    sgVec4 Spd;                                 /* 10 */
    float Timer;                                /* 20 */
    float LifeTime;                             /* 24 */
    float XZDiameter;                           /* 28 */
    float Height;                               /* 2c */
    float PolyWidthRate;                        /* 30 not used */
    float RotAng;                               /* 34 does not change: a flame does not turn */
    int RandVal;                                /* 38 which picture */
} FirePtcl;                                     /* 0x3c bytes */

static void FirePartircle_Make(FireWork *pFireW, float GenIntervalTime, float LifeTime, float AboutFireHeight, unsigned int DemoFlag);
static void Generate_OnePtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn);
static void FirePtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static void renewal_GenerateData(PtclOrgData *pOrgDt, FireCmnData *pCmnDt);
static void FirePtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static int Make_Fire_Packet(FirePtcl *pPtcl, FireCmnData *pCmnDt, float Lcl2ScrMat[4][4]);

/* Lights a fire. It is three effects with different intervals; pW->pObj is only the last one. The work is set back, so BrightRate, MaxPolyWidth and
   the times of the colors have to be set after this call. */
// XBOX 0x0003e310 PC 0x00436ca0
void Fire_GenerateInit(FireWork *pW, float AboutFireHeight, unsigned int DemoFlag)
{
    int No;

    memset(pW, 0, sizeof(FireWork));
    pW->BrightRate = 1.0f;
    pW->MaxPolyWidth = METER(0.3f);
    pW->ChgColStartTime = 0.0f;
    pW->ChgColTime = 0.1f;
    for (No = 0; No < 3; No++) FirePartircle_Make(pW, 0.03f + 0.08f * No, 0.9f, AboutFireHeight, DemoFlag);
}

// XBOX 0x0003e1f0 PC 0x00436b70
static void FirePartircle_Make(FireWork *pFireW, float GenIntervalTime, float LifeTime, float AboutFireHeight, unsigned int DemoFlag)
{
    PtclOrgData OrgDt;
    FireCmnData CmnData;

    sgVectorCopy(OrgDt.GenPos, pFireW->GenPos);
    sgVectorCopy(OrgDt.GenPlaneVec1, sg_vector_zero);
    sgVectorCopy(OrgDt.GenPlaneVec2, sg_vector_zero);
    OrgDt.GenDirVec[0] = 0.0f;
    OrgDt.GenDirVec[1] = -1.0f;
    OrgDt.GenDirVec[2] = 0.0f;
    OrgDt.GenPtclNum = PTCL_NUM_ENDLESS;
    OrgDt.GenIntervalTime = GenIntervalTime;
    OrgDt.GenWaitSubTimer = 0.1f;
    OrgDt.SpreadAng = 0.0f;
    OrgDt.MaxGenSpd = AboutFireHeight / LifeTime;
    OrgDt.MinGenSpd = OrgDt.MaxGenSpd * 0.6f;
    OrgDt.TexFileNo = PTCL_TEX_FIRE_FILE;
    OrgDt.TexNo = PTCL_TEX_FIRE_FILE;
    OrgDt.ForDemoFlag = DemoFlag != 0;
    CmnData.pFireW = pFireW;
    CmnData.AboutFireHeight = AboutFireHeight;
    CmnData.LifeTime = LifeTime;
    pFireW->pObj = SupportParticle_sfObjMake(&OrgDt, sizeof(FireCmnData), &CmnData, sizeof(FirePtcl), Generate_OnePtcl, 0, FirePtcl_Calc,
                                             FirePtcl_Draw);
}

// XBOX 0x0003dd30 PC 0x00436690
static void Generate_OnePtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    FirePtcl *pPtcl = PtclAdr;
    FireCmnData *pCmnDt = pHeadCmn;
    float Vec1Rate = sgMathRandF();
    float Vec2Rate = sgMathRandF();

    renewal_GenerateData(pOrgDt, pCmnDt);
    pPtcl->LifeTime = pCmnDt->LifeTime * pCmnDt->pFireW->GenLifeRate;
    SupportParticle_MkGeneratePos(pPtcl->Pos, pOrgDt, Vec1Rate, Vec2Rate);
    SupportParticle_MkGenerateSpd(pPtcl->Spd, pOrgDt);
    pPtcl->XZDiameter = pCmnDt->pFireW->MaxPolyWidth * (0.3f + 0.7f * sgMathRandF());
    pPtcl->Height = pPtcl->XZDiameter * (0.8f + 0.8f * sgMathRandF());
    pPtcl->PolyWidthRate = 1.0f;
    pPtcl->Timer = 0.0f;
    pPtcl->RotAng = sgMathRandF() * RAD(360.0f);
    pPtcl->RandVal = rand();
}

// XBOX 0x0003ddf0 PC 0x00436750
static void FirePtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    FirePtcl *PtclAry = pHeadPtcl;
    int PtclNo;
    FireCmnData *pCmnDt = pHeadCmn;

    renewal_GenerateData(pOrgDt, pCmnDt);

    for (PtclNo = 0; PtclNo < PtclNum; PtclNo++) {
        FirePtcl *pPtcl = &PtclAry[PtclNo];
        sgVec4 MvVec;
        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;

        pPtcl->Spd[1] += METER(-0.5f) * sfSysEnvSPF();
        sgVector3Scale(pPtcl->Spd, pPtcl->Spd, 1.0f - 0.5f * sfSysEnvSPF());
        sgVector3Scale(MvVec, pPtcl->Spd, sfSysEnvSPF());
        sgVector3Add(pPtcl->Pos, pPtcl->Pos, MvVec);

        pPtcl->Timer += sfSysEnvSPF();
        if (pPtcl->Timer > pPtcl->LifeTime * 0.6f) pPtcl->XZDiameter *= 0.985f;
        if (pPtcl->Timer > pPtcl->LifeTime) SupportParticle_OneParticleEnd(pOrgDt, PtclNo);
    }
}

/* Takes over the fire's place for new flames. The faster the fire moves the shorter they live, down to 0.3 of their time. */
// XBOX 0x0003d8d0 PC 0x00436250
static void renewal_GenerateData(PtclOrgData *pOrgDt, FireCmnData *pCmnDt)
{
    sgVec4 Vec;
    float SpdVal;

    sgVectorCopy(pOrgDt->GenPos, pCmnDt->pFireW->GenPos);
    pOrgDt->GenPos[3] = 1.0f;
    sgVector3Sub(Vec, pCmnDt->pFireW->GenPos, pCmnDt->pFireW->PrevGenPos);
    SpdVal = sgVectorLength(Vec) / sfSysEnvSPF();
    pCmnDt->pFireW->GenLifeRate = 1.0f - 0.3f * (SpdVal * (pCmnDt->LifeTime / pCmnDt->AboutFireHeight));
    if (pCmnDt->pFireW->GenLifeRate < 0.3f) pCmnDt->pFireW->GenLifeRate = 0.3f;
}

// MATCH: the second pair of brackets in the line of CamAngX. Without them the four products with XZDiameter and Height have their factors the other way
// round. The order hangs on the last two bits of a running number, the place of an address in the compiler's table of expressions
// (docs/how-to-do-a-file.md, "Floats"); one entry more anywhere in front does the same, so the bytes do not say which it was.
// XBOX 0x0003def0 PC 0x00436860
static void FirePtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    FirePtcl *PtclAry = pHeadPtcl;
    int PtclNo;
    FireCmnData *pCmnDt = pHeadCmn;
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
        CamAngX = sgMathAtan2F(-View2WldMat[2][1], sgMathSqrtF((View2WldMat[2][0] * View2WldMat[2][0] + View2WldMat[2][2] * View2WldMat[2][2])));
        sgMatrixRotX(RotZ2CamZMat, sg_matrix_unit, CamAngX * 0.75f);
        sgMatrixRotY(RotZ2CamZMat, RotZ2CamZMat, CamAngY);
    }
    pcPrimClear();
    for (PtclNo = 0; PtclNo < PtclNum; PtclNo++) {
        FirePtcl *pPtcl = &PtclAry[PtclNo];
        sgVec4 ScrPos;
        sgMat4 Lcl2ScrMat;
        float inv_w;
        sgMat4 Lcl2WldMat;
        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;
        if (pPtcl->Timer < 0.0f) continue;      /* never: it starts at 0 */

        sgMatrixMulVector(ScrPos, Wld2ScrMat, pPtcl->Pos);
        if (ScrPos[3] < SCR_NEAR) continue;
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) continue;

        sgMatrixRotZ(Lcl2WldMat, sg_matrix_unit, pPtcl->RotAng);
        Lcl2WldMat[0][0] *= pPtcl->XZDiameter;
        Lcl2WldMat[1][0] *= pPtcl->XZDiameter;
        Lcl2WldMat[0][1] *= pPtcl->Height;
        Lcl2WldMat[1][1] *= pPtcl->Height;
        sgMatrixMul(Lcl2WldMat, RotZ2CamZMat, Lcl2WldMat);
        sgVectorCopy(Lcl2WldMat[3], pPtcl->Pos);
        sgMatrixMul(Lcl2ScrMat, Wld2ScrMat, Lcl2WldMat);
        drawn |= Make_Fire_Packet(pPtcl, pCmnDt, Lcl2ScrMat);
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

/* One flame: it runs through one of four series of eight pictures, all but the last. Returns 1 if there is something to draw. */
// XBOX 0x0003d950 PC 0x004362f0
static int Make_Fire_Packet(FirePtcl *pPtcl, FireCmnData *pCmnDt, float Lcl2ScrMat[4][4])
{
    float inv_w;
    int AnimTexNo;
    int VtNo;
    int STNo;
    float RedGreen;
    float Blue;
    float Alpha;
    sgVec4 Center2LclPosVec[4] = {
        { -0.5f, -0.5f, 0.0f, 1.0f }, { 0.5f, -0.5f, 0.0f, 1.0f }, { -0.5f, 0.5f, 0.0f, 1.0f }, { 0.5f, 0.5f, 0.0f, 1.0f }
    };
    float TimeAlphaRate;
    float StartTime;
    float Time;
    unsigned int col;
    sgVec4 ScrPos;
    pcVertex v[4];
    static sgVec4 STQVec[4] = {
        { 0.5f / 256.0f, 0.5f / 256.0f, 1.0f, 0.0f },
        { 0.5f / 256.0f, 32.5f / 256.0f, 1.0f, 0.0f },
        { 0.5f / 256.0f, 64.5f / 256.0f, 1.0f, 0.0f },
        { 0.5f / 256.0f, 96.5f / 256.0f, 1.0f, 0.0f }
    };

    /* the first picture for a third of its life, then six more for a ninth each; the flame ends before the eighth */
    AnimTexNo = pPtcl->Timer / pPtcl->LifeTime * 9.0f - 2.0f;
    if (AnimTexNo < 0) AnimTexNo = 0;
    else if (AnimTexNo > 7) AnimTexNo = 7;

    if (pPtcl->Timer < 0.01f) TimeAlphaRate = pPtcl->Timer * 100.001f;
    else if (pPtcl->Timer > pPtcl->LifeTime * 0.4f) TimeAlphaRate = (pPtcl->LifeTime - pPtcl->Timer) / (pPtcl->LifeTime * 0.6f);
    else TimeAlphaRate = 1.0f;
    Alpha = 30.0f * TimeAlphaRate * pCmnDt->pFireW->BrightRate;

    /* the color: blue until StartTime, which is always 0, then yellow within Time */
    StartTime = pCmnDt->pFireW->ChgColStartTime;
    Time = pCmnDt->pFireW->ChgColTime;
    if (pPtcl->Timer < StartTime) {
        RedGreen = 18.0f;
        Blue = 50.0f;
    } else if (pPtcl->Timer < StartTime + Time && Time != 0.0f) {
        RedGreen = 18.0f + 62.0f * (pPtcl->Timer - StartTime) / Time;
        Blue = 50.0f - 35.0f * (pPtcl->Timer - StartTime) / Time;
    } else {
        RedGreen = 80.0f;
        Blue = 15.0f;
    }
    col = PTCL_RGBA((int)RedGreen, (int)(0.7f * RedGreen), (int)Blue, Alpha);

    STNo = pPtcl->RandVal & 3;
    for (VtNo = 0; VtNo < 4; VtNo++) {
        sgMatrixMulVector(ScrPos, Lcl2ScrMat, Center2LclPosVec[VtNo]);
        if (ScrPos[3] < SCR_NEAR) return 0;
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) return 0;

        v[VtNo].x = SCR_X(ScrPos[0]);
        v[VtNo].y = SCR_Y(ScrPos[1]);
        v[VtNo].z = ScrPos[2];
        v[VtNo].u = STQVec[STNo][0] + (0.5f + 32.0f * AnimTexNo) / 256.0f;
        if (VtNo & 1) v[VtNo].u += 31.0f / 256.0f;
        v[VtNo].v = STQVec[STNo][1];
        if (VtNo & 2) v[VtNo].v += 31.0f / 256.0f;
        v[VtNo].col = col;
    }
    pcPrimQuad(&v[0], &v[2], &v[3], &v[1]);
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
