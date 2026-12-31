/* sh4/game/effect/particle/splay.c: the mist from the spray can (ITEM_SPRAY) when Henry attacks with it: small clouds, drawn out along the way they
   fly.

   PlayerSplay_SceneInit makes two effects at the start of every scene but those of the flat and the tunnel (game_anotherworld.c), one for the player
   and one for demos, and both stand still. While the attack can hit, player_battle.c gives the player's effect the place and direction of the can in
   every frame and starts it; afterwards it stops it. The one for demos is never started. How particles are started and kept: support_particle.c. */
#include "game_effect.h"
#include "gamemain.h"
#include "camera_funcs.h"
#include <string.h>

typedef struct { sfObj *pUseObj; } SplayWork;

typedef struct {
    float PolyLen;                              /* 00 five times the width a cloud starts with */
    float PolyAreaAddSpd;                       /* 04 how much the square of a cloud's width grows in a second */
    float PtclLifeTime;                         /* 08 */
    unsigned char Rgba[4];                      /* 0c */
    float UseDragRate;                          /* 10 how strongly the air brakes them */
} SplayCmnData;                                 /* 0x14 bytes */

typedef struct {
    sgVec4 Pos;                                 /* 00 */
    sgVec4 Spd;                                 /* 10 */
    float PolyWidth;                            /* 20 */
    float Timer;                                /* 24 */
    float RollAng;                              /* 28 not used */
    unsigned int RandVal;                       /* 2c which picture */
} SplayPtcl;                                    /* 0x30 bytes */

#define SPLAY_STOP_TIME (365.0f * 24.0f * 60.0f * 60.0f)        /* a year: no new particle until SplayParticle_Start sets the timers to 0 */

static SplayWork PlayerSplayW[2];               /* 0: the player's, 1: for demos */

static sfObj *SplayParticle_sfObjMake(float UseDragRate, float PolyAreaAddSpd, float PtclLifeTime, unsigned char *Rgba, int DemoFlag);
static void SplayParticle_Start(sfObj *pObj);
static void SplayParticle_Stop(sfObj *pObj);
static void SplayParticle_GeneratePosSpdSet(sfObj *pObj, float *GenPos, float *GenSpd);
static void Generate_OnePtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn);
static void SplayPtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static void SplayPtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static int Make_Splay_Packet(SplayPtcl *pPtcl, SplayCmnData *pCmnDt, float Wld2ScrMat[4][4], float Wld2ViewMat[4][4], float View2ScrMat[4][4],
                             float PolyAngY);
static int calc_poly_longate_param_by_move(float *pLongateRate, float *pLongateAngZ, float *PtclPos, float *SpdVec, float PolyWidth,
                                           float Wld2ViewMat[4][4]);

/* The clouds live for 0.57 seconds and grow to a width of about 0.7 m. */
// XBOX 0x00042e00 PC 0x0043b8e0
void PlayerSplay_SceneInit(void)
{
    int No;
    static unsigned char Rgba[4] = { 0x78, 0x78, 0x78, 0x1e };

    for (No = 0; No < 2; No++) PlayerSplayW[No != 0].pUseObj = SplayParticle_sfObjMake(0.5f, 0.9f * 0.9f * 200.0f * 200.0f, 0.57f, Rgba, No);
}

// XBOX 0x00042770 PC 0x0043b230
void PlayerSplay_PosAndSpeedSet(float *GenPos, float *GenSpd, int DemoFlag)
{
    SplayParticle_GeneratePosSpdSet(PlayerSplayW[DemoFlag != 0].pUseObj, GenPos, GenSpd);
}

// XBOX 0x000427a0 PC 0x0043b260
void PlayerSplay_Start(int DemoFlag)
{
    SplayParticle_Start(PlayerSplayW[DemoFlag != 0].pUseObj);
}

// XBOX 0x000427d0 PC 0x0043b290
void PlayerSplay_Stop(int DemoFlag)
{
    SplayParticle_Stop(PlayerSplayW[DemoFlag != 0].pUseObj);
}

// XBOX 0x00042cb0 PC 0x0043b750
static sfObj *SplayParticle_sfObjMake(float UseDragRate, float PolyAreaAddSpd, float PtclLifeTime, unsigned char *Rgba, int DemoFlag)
{
    PtclOrgData OrgDt;
    SplayCmnData CmnDt;
    sfObj *pUseObj;

    sgVectorCopy(OrgDt.GenPos, sg_vector_unit_w);
    sgVectorCopy(OrgDt.GenPlaneVec1, sg_vector_zero);
    sgVectorCopy(OrgDt.GenPlaneVec2, sg_vector_zero);
    sgVectorCopy(OrgDt.GenDirVec, sg_vector_unit_z);
    OrgDt.GenPtclNum = PTCL_NUM_ENDLESS;
    OrgDt.GenIntervalTime = 0.01f;
    OrgDt.GenWaitSubTimer = SPLAY_STOP_TIME;
    OrgDt.SpreadAng = RAD(5.0f);
    OrgDt.MaxGenSpd = METER(10.0f);
    OrgDt.MinGenSpd = OrgDt.MaxGenSpd * 0.9f;
    OrgDt.TexFileNo = PTCL_TEX_FILE;
    OrgDt.TexNo = PTCL_TEX_FILE;
    OrgDt.ForDemoFlag = DemoFlag != 0;
    CmnDt.PolyLen = METER(0.2f);
    CmnDt.PolyAreaAddSpd = PolyAreaAddSpd;
    CmnDt.PtclLifeTime = PtclLifeTime;
    memcpy(CmnDt.Rgba, Rgba, 4);
    CmnDt.UseDragRate = UseDragRate;
    particle_fog_order = 1;
    pUseObj = SupportParticle_sfObjMake(&OrgDt, sizeof(SplayCmnData), &CmnDt, sizeof(SplayPtcl), Generate_OnePtcl, 0, SplayPtcl_Calc, SplayPtcl_Draw);
    particle_fog_order = 0;
    return pUseObj;
}

static void SplayParticle_Start(sfObj *pObj)
{
    PtclOrgData *pOrgDt = SupportParticle_OrgData(pObj);

    pOrgDt->GenWaitSubTimer = 0.0f;
    pOrgDt->IntervalSubTimer = 0.0f;
}

/* The clouds that are already in the air fly on. */
static void SplayParticle_Stop(sfObj *pObj)
{
    PtclOrgData *pOrgDt = SupportParticle_OrgData(pObj);

    pOrgDt->IntervalSubTimer = SPLAY_STOP_TIME;
}

/* From now on clouds start at GenPos and fly with GenSpd, or up to a fifth slower. */
// XBOX 0x00042410 PC 0x0043aea0
static void SplayParticle_GeneratePosSpdSet(sfObj *pObj, float *GenPos, float *GenSpd)
{
    PtclOrgData *pOrgDt = SupportParticle_OrgData(pObj);
    SplayCmnData *pCmnDt = SupportParticle_CmnData(pObj);

    sgVectorCopy(pOrgDt->GenPos, GenPos);
    sgVectorCopy(pOrgDt->GenDirVec, GenSpd);
    pOrgDt->MaxGenSpd = sgVector3Length(GenSpd);
    pOrgDt->MinGenSpd = pOrgDt->MaxGenSpd * 0.8f;
    pCmnDt->PolyLen = pOrgDt->MaxGenSpd * 1.7f * sfSysEnvSPF();
}

// XBOX 0x00042470 PC 0x0043af10
static void Generate_OnePtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    SplayPtcl *pPtcl = PtclAdr;
    SplayCmnData *pCmnDt = pHeadCmn;

    SupportParticle_MkGeneratePos(pPtcl->Pos, pOrgDt, 0.0f, 0.0f);
    pPtcl->Pos[3] = 1.0f;
    SupportParticle_MkGenerateSpd(pPtcl->Spd, pOrgDt);
    pPtcl->PolyWidth = pCmnDt->PolyLen * 0.2f;
    pPtcl->Timer = 0.0f;
    pPtcl->RollAng = sgMathRandF() * RAD(360.0f);
    pPtcl->RandVal = rand();
}

// XBOX 0x000424e0 PC 0x0043af80
static void SplayPtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    SplayPtcl *PtclAry = pHeadPtcl;
    int PtclNo;
    SplayCmnData *pCmnDt = pHeadCmn;
    float DragCoff;
    SplayPtcl *pPtcl;
    sgVec4 MvVec;
    float AreaSize;

    DragCoff = 5.0f * pCmnDt->UseDragRate;
    for (PtclNo = 0; PtclNo < PtclNum; PtclNo++) {
        pPtcl = &PtclAry[PtclNo];
        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;

        AreaSize = pPtcl->PolyWidth * pPtcl->PolyWidth + pCmnDt->PolyAreaAddSpd * sfSysEnvSPF();
        pPtcl->PolyWidth = sgMathSqrtF(AreaSize);

        sgVector3Scale(pPtcl->Spd, pPtcl->Spd, 1.0f - DragCoff * sfSysEnvSPF());
        sgVector3Scale(MvVec, pPtcl->Spd, sfSysEnvSPF());
        sgVector3Add(pPtcl->Pos, pPtcl->Pos, MvVec);

        pPtcl->Timer += sfSysEnvSPF();
        if (pPtcl->Timer > pCmnDt->PtclLifeTime) SupportParticle_OneParticleEnd(pOrgDt, PtclNo);
    }
}

// XBOX 0x00042b40 PC 0x0043b5f0
static void SplayPtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    SplayPtcl *PtclAry = pHeadPtcl;
    int PtclNo;
    SplayCmnData *pCmnDt = pHeadCmn;
    sgMat4 Wld2ScrMat;
    sgMat4 Wld2ViewMat;
    sgMat4 View2ScrMat;
    float PolyAngY;                             /* calculated, but Make_Splay_Packet does not use it */
    sgMat4 v2wMat;
    sgTexData *pTex;
    unsigned int cbp;
    int drawn;

    drawn = 0;
    sfCameraGetWorldScreenMatrix(Wld2ScrMat);
    sfCameraGetWorldViewMatrix(Wld2ViewMat);
    sfCameraGetViewScreenMatrix(View2ScrMat);
    sfCameraGetViewWorldMatrix(v2wMat);
    if (v2wMat[2][0] == 0.0f && v2wMat[2][2] == 0.0f) PolyAngY = 0.0f;
    else PolyAngY = sgMathAtan2F(v2wMat[2][0], v2wMat[2][2]);

    pcPrimClear();
    for (PtclNo = 0; PtclNo < PtclNum; PtclNo++) {
        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;
        drawn |= Make_Splay_Packet(&PtclAry[PtclNo], pCmnDt, Wld2ScrMat, Wld2ViewMat, View2ScrMat, PolyAngY);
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

/* The cloud: a square that faces the camera, with one of four pictures, drawn out the way it moves on the screen. Returns 1 if there is
   something to draw. */
// XBOX 0x00042800 PC 0x0043b2c0
static int Make_Splay_Packet(SplayPtcl *pPtcl, SplayCmnData *pCmnDt, float Wld2ScrMat[4][4], float Wld2ViewMat[4][4], float View2ScrMat[4][4],
                             float PolyAngY)
{
    int VtNo;
    sgMat4 Lcl2ScrMat;
    sgVec4 ScrPos;
    float inv_w;
    float fs;
    float ft;
    float AlphaRate;
    float LongateRate;
    float LongateAngZ;
    sgMat4 Lcl2ViewMat;
    int OkFlag;
    pcVertex v[4];
    static sgVec4 LclPolyPosAry[4] = {
        { -0.5f, -0.5f, 0.0f, 1.0f }, { 0.5f, -0.5f, 0.0f, 1.0f }, { -0.5f, 0.5f, 0.0f, 1.0f }, { 0.5f, 0.5f, 0.0f, 1.0f }
    };

    sgMatrixMulVector(ScrPos, Wld2ScrMat, pPtcl->Pos);
    if (ScrPos[3] < SCR_NEAR) return 0;
    inv_w = 1.0f / ScrPos[3];
    sgVector3Scale(ScrPos, ScrPos, inv_w);

    /* 1 until it fades in the last 0.4 of its life; the first line takes away at most 3% more, at the very end */
    AlphaRate = 0.4f + 0.6f * pCmnDt->PtclLifeTime / (pPtcl->Timer + 0.03f);
    if (AlphaRate > 1.0f) AlphaRate = 1.0f;
    if (pPtcl->Timer > 0.6f * pCmnDt->PtclLifeTime) AlphaRate *= (pCmnDt->PtclLifeTime - pPtcl->Timer) / ((1.0f - 0.6f) * pCmnDt->PtclLifeTime);

    OkFlag = calc_poly_longate_param_by_move(&LongateRate, &LongateAngZ, pPtcl->Pos, pPtcl->Spd, pPtcl->PolyWidth, Wld2ViewMat);
    if (!OkFlag) return 0;

    sgMatrixCopy(Lcl2ViewMat, sg_matrix_unit);
    Lcl2ViewMat[0][0] = pPtcl->PolyWidth * LongateRate;
    Lcl2ViewMat[1][1] = pPtcl->PolyWidth;
    sgMatrixRotZ(Lcl2ViewMat, Lcl2ViewMat, LongateAngZ);
    sgMatrixMulVector(Lcl2ViewMat[3], Wld2ViewMat, pPtcl->Pos);
    sgMatrixMul(Lcl2ScrMat, View2ScrMat, Lcl2ViewMat);

    for (VtNo = 0; VtNo < 4; VtNo++) {
        if ((VtNo & 1) == 0) fs = 0.5f / 256.0f + 63.0f / 256.0f * (pPtcl->RandVal & 3);
        else fs = 0.5f / 256.0f + 63.0f / 256.0f * ((pPtcl->RandVal & 3) + 1);
        if ((VtNo & 2) == 0) ft = 128.5f / 256.0f;
        else ft = 191.5f / 256.0f;

        sgMatrixMulVector(ScrPos, Lcl2ScrMat, LclPolyPosAry[VtNo]);
        sgVector3Scale(ScrPos, ScrPos, inv_w);  /* the middle's: all corners are equally far away */
        if (SCR_OUT(ScrPos)) return 0;

        v[VtNo].u = fs;
        v[VtNo].v = ft;
        v[VtNo].col = PTCL_RGBA(pCmnDt->Rgba[0], pCmnDt->Rgba[1], pCmnDt->Rgba[2], pCmnDt->Rgba[3] * AlphaRate);
        v[VtNo].x = SCR_X(ScrPos[0]);
        v[VtNo].y = SCR_Y(ScrPos[1]);
        v[VtNo].z = ScrPos[2];
    }
    pcPrimQuad(&v[0], &v[2], &v[3], &v[1]);
    return 1;
}

/* How a particle moves on the screen in one frame: gives the angle, and how much longer its square is to be (1: not at all). Returns 0 if it is
   nearer to the camera than SCR_NEAR. */
// XBOX 0x000425f0 PC 0x0043b0a0
static int calc_poly_longate_param_by_move(float *pLongateRate, float *pLongateAngZ, float *PtclPos, float *SpdVec, float PolyWidth,
                                           float Wld2ViewMat[4][4])
{
    sgVec4 ViewPos;
    sgVec4 ViewPos_perZ;
    float ViewInvZ;
    sgVec4 NextViewPos;
    sgVec4 NextViewPos_perZ;
    float NextViewInvZ;
    sgVec4 NextWldPos;                          /* ORDER: the name */
    sgVec4 MvVec;
    float MvVX;
    float MvVY;

    sgMatrixMulVector(ViewPos, Wld2ViewMat, PtclPos);
    if (ViewPos[2] < SCR_NEAR) return 0;
    ViewInvZ = 1.0f / ViewPos[2];
    sgVector3Scale(ViewPos_perZ, ViewPos, ViewInvZ);

    sgVector3Scale(MvVec, SpdVec, sfSysEnvSPF());
    sgVector3Add(NextWldPos, PtclPos, MvVec);
    sgMatrixMulVector(NextViewPos, Wld2ViewMat, NextWldPos);
    if (NextViewPos[2] < SCR_NEAR) return 0;
    NextViewInvZ = 1.0f / NextViewPos[2];
    sgVector3Scale(NextViewPos_perZ, NextViewPos, NextViewInvZ);

    MvVX = NextViewPos_perZ[0] - ViewPos_perZ[0];
    MvVY = NextViewPos_perZ[1] - ViewPos_perZ[1];
    if (MvVX == 0.0f && MvVY == 0.0f) *pLongateAngZ = 0.0f;
    else *pLongateAngZ = sgMathAtan2F(MvVY, MvVX);
    *pLongateRate = 1.0f + 2.5f * sgMathSqrtF(MvVX * MvVX + MvVY * MvVY) * ViewPos[2] / PolyWidth;
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
