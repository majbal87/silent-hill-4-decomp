/* sh4/game/effect/particle/game_tex_fog.c: fog made of up to 80 big flat pictures that drift with the wind through a box around the camera; what
   leaves the box on one side comes in again on the other. Which scenes have it: game_tex_fog_scene_init.c.

   There are two fogs, the game's and a demo's. TexFog_SceneInit makes the object of one, TexFog_InitParticle gives it its numbers; before that it does
   nothing. TexFog_ChangeParam lets the numbers go over slowly to another set.

   Before the pictures a "near fog" is drawn, one color over the whole screen, whose strength comes and goes. TexFog_Draw gives the strength as the
   fixed value (FIX) of the register ALPHA, and gsSetAlpha (gs_state.c) blends with it: so by the code it can be seen here. On the PC it cannot: its
   Direct3D 8 has no fixed value, and the color's alpha, which is 0, is taken instead.
   Its red, green and blue come out doubled (pcGsColor); the PS2 does not do that for shapes without a texture (from knowledge of the PS2, not checked
   here). For its start values see TexFog_InitParticle. */
#include "game_effect.h"
#include "game_filter.h"        /* FillAllFrameBufferWithSameSizeSplite */
#include "camera_funcs.h"
#include "pc_d3d.h"
#include <string.h>

#define TEXFOG_PTCL_NUM 80
#define TEX_RADIUS 0.11f                        /* half the width of the part of the texture that one picture shows */

typedef struct {
    sgVec4 NowPos;                              /* 00 the place the limits of the box are measured from */
    sgVec4 PrevPos;                             /* 10 the same in the frame before */
} TexFogOrgData;                                /* 0x20 bytes */

typedef struct {
    sgVec4 Pos;                                 /* 00 measured from TexFogOrgData.NowPos */
    float SpdRate;                              /* 10 how much of the wind it takes, 0.7 to 1 */
    float CenterTexS;                           /* 14 */
    float CenterTexT;                           /* 18 */
    float RollPolyAng;                          /* 1c the picture turns ... */
    float RollPolyRate;                         /* 20 ... with this part of MaxPolyOmega, some one way, some the other */
    float PosAlphaRate;                         /* 24 fainter near the walls of the box */
} PtclData;                                     /* 0x28 bytes */

typedef struct {
    int InitFlag;                               /* 0000 1: TexFog_InitParticle was called */
    int ForDemoFlag;                            /* 0004 */
    TexFogParam FogPrm;                         /* 0008 the numbers as they are now */
    TexFogOrgData OrgDt;                        /* 0064 */
    PtclData PtclAry[TEXFOG_PTCL_NUM];          /* 0084 */
    TexFogParam TgtFogPrm;                      /* 0d04 a change goes to this ... */
    TexFogParam FromFogPrm;                     /* 0d60 ... from this */
    void (*ContFogPrmFunc)(void);               /* 0dbc */
    float WaitSubTimer;                         /* 0dc0 until the change begins */
    float ChgTime;                              /* 0dc4 how long it takes */
    float ChgSubTimer;                          /* 0dc8 what is left of it */
} TexFogWork;                                   /* 0xdcc bytes */

static TexFogWork tfW[2];                       /* 0: the game's fog, 1: a demo's */

static float mk_near_fog_alpha_rate(float PrevVal);
static void OrgData_init(TexFogOrgData *pOrgDt, unsigned int OnCamCoordinateXYZFlag);
static void one_PtclData_init(PtclData *pPtcl, TexFogParam *pFog);
static void TexFog_Calc(sfObj *pObj);
static void chg_fog_param_to_target_param(TexFogWork *pW);
static void TexFog_Draw(sfObj *pObj);
static int draw_one_ptcl(PtclData *pPtcl, TexFogWork *pW, float Wld2ScrMat[4][4], float View2ScrMat[4][4]);

// XBOX 0x0003f550 PC 0x00437f10
void TexFog_SceneInit(int ForDemoFlag, void (*ContFogPrmFunc)(void))
{
    sfObj *pObj;
    TexFogWork *pW;

    pW = &tfW[ForDemoFlag == 1];
    pObj = sfObjAllocate();
    if (pObj == 0) return;
    sfObjConstruct(pObj, TexFog_Calc);
    GameObjConstruct(pObj, GAME_OBJ_TYPE_FOG);
    GameObjSetRenderFunc(pObj, TexFog_Draw);
    if (ForDemoFlag) sfObjSetThread(pObj, GAME_THREAD_DEMO);

    pObj->work_pt0 = (void *)pW;
    memset(pW, 0, sizeof(TexFogWork));
    pW->ForDemoFlag = ForDemoFlag != 0;
    pW->ContFogPrmFunc = ContFogPrmFunc;
}

/* The next strength the near fog goes to: 0.4 of the one before and at random 0.09 to 0.72, more often high. */
// XBOX 0x0003e3a0 PC 0x00436d20
static float mk_near_fog_alpha_rate(float PrevVal)
{
    float RandVal;
    RandVal = sgMathRandF();
    RandVal = 0.15f + (1.2f - 0.15f) * (1.0f - RandVal * RandVal);
    return 0.6f * RandVal + 0.4f * PrevVal;
}

/* Gives the fog its numbers. With the first call after TexFog_SceneInit the pictures are spread out and the fog begins.
   BUG (original): the two start values of the near fog are written into the caller's numbers, after these were copied. So the near fog starts with what
   the caller had there: 0, what an earlier call left, or, in the forest's second half, whatever lay on the stack. */
// XBOX 0x0003eea0 PC 0x004377d0
void TexFog_InitParticle(int ForDemoFlag, TexFogParam *pFog)
{
    TexFogWork *pW;
    int PtclNo;

    pW = &tfW[ForDemoFlag == 1];
    memcpy(&pW->FogPrm, pFog, sizeof(TexFogParam));
    memcpy(&pW->TgtFogPrm, pFog, sizeof(TexFogParam));
    memcpy(&pW->FromFogPrm, pFog, sizeof(TexFogParam));
    if (pW->InitFlag == 0) {
        pW->InitFlag = 1;
        pFog->TgtNearFogAlphaRate = mk_near_fog_alpha_rate(0.75f);
        pFog->NearFogAlphaRate = mk_near_fog_alpha_rate(0.75f);
        OrgData_init(&pW->OrgDt, pFog->OnCamCoordinateXYZFlag);
        for (PtclNo = 0; PtclNo < TEXFOG_PTCL_NUM; PtclNo++) one_PtclData_init(&pW->PtclAry[PtclNo], &pW->FogPrm);
    }
}

/* The place the box is measured from: on each axis the camera's or 0. */
// XBOX 0x0003e3d0 PC 0x00436d50
static void OrgData_init(TexFogOrgData *pOrgDt, unsigned int OnCamCoordinateXYZFlag)
{
    sgMat4 View2WldMat;

    sfCameraGetViewWorldMatrix(View2WldMat);
    sgVectorCopy(pOrgDt->NowPos, sg_vector_unit_w);
    if (OnCamCoordinateXYZFlag & TEXFOG_ON_CAM_X) pOrgDt->NowPos[0] = View2WldMat[3][0];
    if (OnCamCoordinateXYZFlag & TEXFOG_ON_CAM_Y) pOrgDt->NowPos[1] = View2WldMat[3][1];
    if (OnCamCoordinateXYZFlag & TEXFOG_ON_CAM_Z) pOrgDt->NowPos[2] = View2WldMat[3][2];
    sgVectorCopy(pOrgDt->PrevPos, pOrgDt->NowPos);
}

/* One picture somewhere in the box, or up to one box width below its lower limits; TexFog_Calc then brings it in. It shows a part of the texture and
   turns at random. */
// XBOX 0x0003e440 PC 0x00436dd0
static void one_PtclData_init(PtclData *pPtcl, TexFogParam *pFog)
{
    pPtcl->Pos[0] = pFog->MinLclXYZ[0] + 2.0f * (pFog->MaxLclXYZ[0] - pFog->MinLclXYZ[0]) * (sgMathRandF() - 0.5f);
    pPtcl->Pos[1] = pFog->MinLclXYZ[1] + 2.0f * (pFog->MaxLclXYZ[1] - pFog->MinLclXYZ[1]) * (sgMathRandF() - 0.5f);
    pPtcl->Pos[2] = pFog->MinLclXYZ[2] + 2.0f * (pFog->MaxLclXYZ[2] - pFog->MinLclXYZ[2]) * (sgMathRandF() - 0.5f);
    pPtcl->Pos[3] = 1.0f;
    pPtcl->SpdRate = 1.0f - 0.3f * sgMathRandF();
    pPtcl->CenterTexS = 0.5f - sgMathRandF();
    pPtcl->CenterTexT = 0.5f - sgMathRandF();
    pPtcl->RollPolyAng = sgMathAngleRegulateF(RAD(360.0f) * sgMathRandF());
    pPtcl->RollPolyRate = 0.3f + 0.7f * sgMathRandF();
    if (rand() & 0x100) pPtcl->RollPolyRate = -pPtcl->RollPolyRate;      /* XBOX: bit 8; the PC asks bit 9 */
}

/* In WaitTime seconds the fog begins to go over to the numbers of pFog, which takes ChgTime seconds. */
// XBOX 0x0003e520 PC 0x00436ea0
void TexFog_ChangeParam(int ForDemoFlag, TexFogParam *pFog, float WaitTime, float ChgTime)
{
    TexFogWork *pW;

    pW = &tfW[ForDemoFlag == 1];
    pW->WaitSubTimer = WaitTime;
    pW->ChgTime = pW->ChgSubTimer = ChgTime;
    memcpy(&pW->TgtFogPrm, pFog, sizeof(TexFogParam));
    memcpy(&pW->FromFogPrm, &pW->FogPrm, sizeof(TexFogParam));
}

// XBOX 0x0003e590 PC 0x00436f00
void TexFog_GetFogParam(TexFogParam *pDestFog, int ForDemoFlag)
{
    TexFogWork *pW = &tfW[ForDemoFlag == 1];
    memcpy(pDestFog, &pW->FogPrm, sizeof(TexFogParam));
}

/* One frame: the change to other numbers, the strength of the near fog, the place of the box, and then every picture. */
// XBOX 0x0003ef90 PC 0x004378c0
static void TexFog_Calc(sfObj *pObj)
{
    TexFogWork *pW = (TexFogWork *)pObj->work_pt0;
    TexFogParam *pFog;
    TexFogOrgData *pOrgDt;
    int PtclNo;
    PtclData *pPtcl;
    sgVec4 OrgMvVec;
    float LclXW;
    float LclYW;
    float LclZW;
    sgMat4 View2WldMat;

    if (pW->InitFlag == 0) return;
    pFog = &pW->FogPrm;
    pOrgDt = &pW->OrgDt;
    if (pW->ContFogPrmFunc) pW->ContFogPrmFunc();

    if (pW->WaitSubTimer <= 0.0f && pW->ChgSubTimer >= 0.0f) {
        float SvChgSubTimer = pW->ChgSubTimer;
        chg_fog_param_to_target_param(pW);
        pW->ChgSubTimer -= sfSysEnvSPF();
        if (SvChgSubTimer > 0.0f && pW->ChgSubTimer < 0.0f) pW->ChgSubTimer = 0.0f;     /* so that the last step reaches the goal */
    }
    pW->WaitSubTimer -= sfSysEnvSPF();

    /* The near fog goes to a random strength, then to the next. When the camera looks along with the wind it should grow faster than it fades, against
       the wind the other way round. BUG (original): the view's direction is View2WldMat[2], not Wld2ViewMat[2]. While the camera looks level the z of
       the two is the same, but x has the wrong sign: for a wind along x it is reversed. */
    {
        float SpdDotVal;
        sgMat4 Wld2ViewMat;
        sgVec4 SpdDir;
        float AlphaAddSpd;
        float AlphaSubSpd;

        sfCameraGetWorldViewMatrix(Wld2ViewMat);
        sgVector3Normalize(SpdDir, pFog->PtclWldSpd);
        SpdDotVal = sgVector3Dot(Wld2ViewMat[2], SpdDir);
        AlphaAddSpd = 0.2f + 0.5f * 0.5f * (1.0f + SpdDotVal);
        AlphaSubSpd = 0.2f + 0.5f * 0.5f * (1.0f - SpdDotVal);

        if (pFog->NearFogAlphaRate < pFog->TgtNearFogAlphaRate) {
            pFog->NearFogAlphaRate += AlphaAddSpd * sfSysEnvSPF();
            if (pFog->NearFogAlphaRate > pFog->TgtNearFogAlphaRate) {
                pFog->NearFogAlphaRate = pFog->TgtNearFogAlphaRate;
                pFog->TgtNearFogAlphaRate = mk_near_fog_alpha_rate(pFog->TgtNearFogAlphaRate);
            }
        } else {
            pFog->NearFogAlphaRate -= AlphaSubSpd * sfSysEnvSPF();
            if (pFog->NearFogAlphaRate < pFog->TgtNearFogAlphaRate) {
                pFog->NearFogAlphaRate = pFog->TgtNearFogAlphaRate;
                pFog->TgtNearFogAlphaRate = mk_near_fog_alpha_rate(pFog->TgtNearFogAlphaRate);
            }
        }
    }

    LclXW = pFog->MaxLclXYZ[0] - pFog->MinLclXYZ[0];
    LclYW = pFog->MaxLclXYZ[1] - pFog->MinLclXYZ[1];
    LclZW = pFog->MaxLclXYZ[2] - pFog->MinLclXYZ[2];

    sfCameraGetViewWorldMatrix(View2WldMat);
    sgVectorCopy(pOrgDt->PrevPos, pOrgDt->NowPos);
    sgVectorCopy(pOrgDt->NowPos, sg_vector_unit_w);
    if (pFog->OnCamCoordinateXYZFlag & TEXFOG_ON_CAM_X) pOrgDt->NowPos[0] = View2WldMat[3][0];
    if (pFog->OnCamCoordinateXYZFlag & TEXFOG_ON_CAM_Y) pOrgDt->NowPos[1] = View2WldMat[3][1];
    if (pFog->OnCamCoordinateXYZFlag & TEXFOG_ON_CAM_Z) pOrgDt->NowPos[2] = View2WldMat[3][2];
    sgVector3Sub(OrgMvVec, pOrgDt->NowPos, pOrgDt->PrevPos);

    if (pFog->PtclAlphaVal == 0.0f) return;
    for (PtclNo = 0, pPtcl = pW->PtclAry; PtclNo < TEXFOG_PTCL_NUM; PtclNo++, pPtcl++) {
        sgVec4 PtclMvVec;
        float AlphaRate;
        float MinAlphaRate;

        pPtcl->CenterTexS += 0.04f * pFog->TexS_SpdRate * sfSysEnvSPF();
        if (pPtcl->CenterTexS > 1.0f) pPtcl->CenterTexS -= 1.0f;
        pPtcl->RollPolyAng = sgMathAngleRegulateF(pPtcl->RollPolyAng + pPtcl->RollPolyRate * pFog->MaxPolyOmega * sfSysEnvSPF());
        sgVector3Scale(PtclMvVec, pFog->PtclWldSpd, pPtcl->SpdRate * sfSysEnvSPF());
        sgVector3Add(pPtcl->Pos, pPtcl->Pos, PtclMvVec);
        sgVector3Sub(pPtcl->Pos, pPtcl->Pos, OrgMvVec);         /* the box has moved, the fog has not */

        /* On each axis: in again on the other side, and fainter near the walls: full strength from 1/15 of the box's width on. The weakest of the three
           counts. */
        if (pPtcl->Pos[0] > pFog->MaxLclXYZ[0]) pPtcl->Pos[0] -= LclXW;
        if (pPtcl->Pos[0] < pFog->MinLclXYZ[0]) pPtcl->Pos[0] += LclXW;
        MinAlphaRate = 16.0f * (pPtcl->Pos[0] - pFog->MinLclXYZ[0]) * (pFog->MaxLclXYZ[0] - pPtcl->Pos[0]) / (LclXW * LclXW);
        if (pPtcl->Pos[1] > pFog->MaxLclXYZ[1]) pPtcl->Pos[1] -= LclYW;
        if (pPtcl->Pos[1] < pFog->MinLclXYZ[1]) pPtcl->Pos[1] += LclYW;
        /* BUG (original): x again, where y must have been meant. Near the top and bottom draw_one_ptcl still makes them fainter. */
        AlphaRate = 16.0f * (pPtcl->Pos[0] - pFog->MinLclXYZ[0]) * (pFog->MaxLclXYZ[0] - pPtcl->Pos[0]) / (LclYW * LclYW);
        if (AlphaRate < MinAlphaRate) MinAlphaRate = AlphaRate;
        if (pPtcl->Pos[2] > pFog->MaxLclXYZ[2]) pPtcl->Pos[2] -= LclZW;
        if (pPtcl->Pos[2] < pFog->MinLclXYZ[2]) pPtcl->Pos[2] += LclZW;
        AlphaRate = 16.0f * (pPtcl->Pos[2] - pFog->MinLclXYZ[2]) * (pFog->MaxLclXYZ[2] - pPtcl->Pos[2]) / (LclZW * LclZW);
        if (AlphaRate < MinAlphaRate) MinAlphaRate = AlphaRate;
        if (MinAlphaRate > 1.0f) MinAlphaRate = 1.0f;
        pPtcl->PosAlphaRate = MinAlphaRate;
    }
}

/* The numbers between the old set and the new one, by how much of the time has passed. How many pictures there are and whether the box follows the
   camera does not change. */
// XBOX 0x0003e5c0 PC 0x00436f30
static void chg_fog_param_to_target_param(TexFogWork *pW)
{
    float TgtRate;
    TexFogParam *pDest = &pW->FogPrm;
    TexFogParam *pFrom = &pW->FromFogPrm;
    TexFogParam *pTgt = &pW->TgtFogPrm;

    if (pW->WaitSubTimer > 0.0f) return;
    if (pW->ChgTime == 0.0f) TgtRate = 1.0f;
    else TgtRate = (pW->ChgTime - pW->ChgSubTimer) / pW->ChgTime;

#define MIX(member) pDest->member = pFrom->member * (1.0f - TgtRate) + pTgt->member * TgtRate
    MIX(PtclAlphaVal);
    MIX(AroundRGB[0]);
    MIX(AroundRGB[1]);
    MIX(AroundRGB[2]);
    MIX(NearFogRGBA[0]);
    MIX(NearFogRGBA[1]);
    MIX(NearFogRGBA[2]);
    MIX(NearFogRGBA[3]);
    MIX(PtclWldSpd[0]);
    MIX(PtclWldSpd[1]);
    MIX(PtclWldSpd[2]);
    MIX(MinLclXYZ[0]);
    MIX(MinLclXYZ[1]);
    MIX(MinLclXYZ[2]);
    MIX(MaxLclXYZ[0]);
    MIX(MaxLclXYZ[1]);
    MIX(MaxLclXYZ[2]);
    MIX(PtclRadius);
    MIX(PtclHeightRate);
    MIX(MaxPolyOmega);
    MIX(TexS_SpdRate);
#undef MIX
}

// XBOX 0x0003f390 PC 0x00437d40
static void TexFog_Draw(sfObj *pObj)
{
    TexFogWork *pW = (TexFogWork *)pObj->work_pt0;
    sgMat4 Wld2ScrMat;
    sgMat4 View2ScrMat;
    TexFogParam *pFog = &pW->FogPrm;
    sgTexData *pTex;
    unsigned int cbp;
    int PtclNo;
    PtclData *pPtcl;

    if (pW->InitFlag == 0) return;
    if (pFog->PtclAlphaVal == 0.0f) return;
    sfCameraGetWorldScreenMatrix(Wld2ScrMat);
    sfCameraGetViewScreenMatrix(View2ScrMat);
    pcPrimNoZWrite = 1;

    if (pFog->NearFogRGBA[3] > 0) {             /* the near fog (see the top of the file) */
        int AVal;
        float Z;                                /* the depth of a place 0.2 m in front of the camera */
        if (pFog->NearFogAlphaRate > 1.0f) AVal = pFog->NearFogRGBA[3];
        else if (pFog->NearFogAlphaRate < 0.15f) AVal = pFog->NearFogRGBA[3] * 0.15f;
        else AVal = pFog->NearFogRGBA[3] * pFog->NearFogAlphaRate;
        Z = View2ScrMat[2][2] + View2ScrMat[3][2] * 0.025f;
        if (Z > 16777215.0f) Z = 16777215.0f;
        FillAllFrameBufferWithSameSizeSplite(pFog->NearFogRGBA[0], pFog->NearFogRGBA[1], pFog->NearFogRGBA[2], 0, Z,
                                             (u64)(AVal / 2) << 32 | ALPHA_MIX_FIX, TEST_NEAR_PASS2);
    }

    pTex = sf2dGetTex(PTCL_TEX_FILE, 0);
    cbp = sf2dGetCBP(PTCL_TEX_FILE, 0);
    pcTexSet(pTex, 0);
    pcTexSetClut(cbp, 0, 0);
    for (PtclNo = 0, pPtcl = pW->PtclAry; PtclNo < pFog->UsePtclNum; PtclNo++, pPtcl++) {
        pcPrimClear();
        if (draw_one_ptcl(pPtcl, pW, Wld2ScrMat, View2ScrMat)) {
            pcPrimDraw(ALPHA_MIX_80, PRIM_FAN_TEX, TEST_NEAR_PASS2, 1, pTex, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
        }
    }
    pcPrimClampOff();
    pcPrimNoZWrite = 0;
}

/* One picture: a fan of five corners around the middle. The middle has the scene's fog color, the corners are fully clear. It is as strong as
   PtclAlphaVal says, but fainter near the camera (gone at a distance of 0.1625 PtclRadius) and near the walls of the box. Returns 1 if there
   is something to draw. */
// XBOX 0x0003e950 PC 0x004371e0
static int draw_one_ptcl(PtclData *pPtcl, TexFogWork *pW, float Wld2ScrMat[4][4], float View2ScrMat[4][4])
{
    sgVec4 CenterPos;
    sgVec4 CenterScrPos;
    unsigned char FogCol[4];
    float inv_w;
    float Ang;
    int VtNo;
    float DistAlphaRate;
    float EdgeAlphaRate;
    TexFogParam *pFog = &pW->FogPrm;
    float ScrPosX;
    float ScrPosY;
    float s, t;
    float x, y;                                 /* on the picture */
    float x1, y1, z1, s1, t1;                   /* the first corner: the fan ends with it too */
    unsigned int col1;

    sgVector3Add(CenterPos, pPtcl->Pos, pW->OrgDt.NowPos);
    sgMatrixMulVector(CenterScrPos, Wld2ScrMat, CenterPos);
    if (CenterScrPos[3] < SCR_NEAR) return 0;
    inv_w = 1.0f / CenterScrPos[3];
    sgVector3Scale(CenterScrPos, CenterScrPos, inv_w);
    if (SCR_OUT(CenterScrPos)) return 0;

    {                                           /* fainter near the camera */
        float ptcl_full_alpha_dist = pFog->PtclRadius * 0.3125f;
        float ptcl_disappear_dist = pFog->PtclRadius * 0.1625f;
        if (CenterScrPos[3] > ptcl_full_alpha_dist) DistAlphaRate = 1.0f;
        else if (CenterScrPos[3] > ptcl_disappear_dist)
            DistAlphaRate = (CenterScrPos[3] - ptcl_disappear_dist) * (1.0f / (ptcl_full_alpha_dist - ptcl_disappear_dist));
        else return 0;
        if (DistAlphaRate > 1.0f) DistAlphaRate = 1.0f;
    }

    {                                           /* fainter within 1.3 m of the sides of the box and 0.7 m of its top and bottom */
        float MinDistXZ = 20000.0f;             /* 20000: not near any */
        float MinDistY = 20000.0f;
        float Dist;
        float Axz;
        float Ay;

        if ((Dist = pFog->MaxLclXYZ[0] - pPtcl->Pos[0]) < METER(1.3f)) {
            if (MinDistXZ > Dist) MinDistXZ = Dist;
        } else if ((Dist = pPtcl->Pos[0] - pFog->MinLclXYZ[0]) < METER(1.3f)) {
            if (MinDistXZ > Dist) MinDistXZ = Dist;
        }
        if ((Dist = pFog->MaxLclXYZ[2] - pPtcl->Pos[2]) < METER(1.3f)) {
            if (MinDistXZ > Dist) MinDistXZ = Dist;
        } else if ((Dist = pPtcl->Pos[2] - pFog->MinLclXYZ[2]) < METER(1.3f)) {
            if (MinDistXZ > Dist) MinDistXZ = Dist;
        }
        if ((Dist = pFog->MaxLclXYZ[1] - pPtcl->Pos[1]) < METER(0.7f)) {
            if (MinDistY > Dist) MinDistY = Dist;
        } else if ((Dist = pPtcl->Pos[1] - pFog->MinLclXYZ[1]) < METER(0.7f)) {
            if (MinDistY > Dist) MinDistY = Dist;
        }

        if (MinDistXZ == 20000.0f) Axz = 1.0f;
        else Axz = MinDistXZ * (1.0f / (1.3f * 200.0f));       /* MATCH: not METER(1.3f), whose last digit differs */
        if (MinDistY == 20000.0f) Ay = 1.0f;
        else Ay = MinDistY * (1.0f / (0.7f * 200.0f));
        EdgeAlphaRate = Axz < Ay ? Axz : Ay;
    }

    sfSceneGetFogColor(FogCol);
    /* the fog's part of the texture: the picture moves over it and begins again at the other end */
    gsRepeatCoord(0.0f + TEX_RADIUS, 127.0f / 256.0f - TEX_RADIUS, &pPtcl->CenterTexS);
    gsRepeatCoord(0.75f + TEX_RADIUS, 255.0f / 256.0f - TEX_RADIUS, &pPtcl->CenterTexT);

    {                                           /* the middle */
        float r, g, b;
        float Alpha;

        s = pPtcl->CenterTexS;
        t = pPtcl->CenterTexT;
        r = FogCol[0];
        g = FogCol[1];
        b = FogCol[2];
        /* MATCH: the brackets in the first of the two; without them 7 bytes differ */
        if (pPtcl->PosAlphaRate < DistAlphaRate) Alpha = (pFog->PtclAlphaVal * pPtcl->PosAlphaRate) * EdgeAlphaRate;
        else Alpha = pFog->PtclAlphaVal * DistAlphaRate * EdgeAlphaRate;
        x = SCR_X(CenterScrPos[0]);
        y = SCR_Y(CenterScrPos[1]);
        pcPrimPointFan(x, y, CenterScrPos[2], s, t, PTCL_RGBA((int)r, (int)g, (int)b, Alpha));
    }
    for (VtNo = 0, Ang = RAD(360.0f); VtNo < 5; VtNo++, Ang -= RAD(72.0f)) {
        float PolyCosVal = sgMathCosF(Ang + pPtcl->RollPolyAng);
        float PolySinVal = sgMathSinF(Ang + pPtcl->RollPolyAng);
        float TexCosVal = sgMathCosF(Ang);
        float TexSinVal = sgMathSinF(Ang);
        float ScrPosZ;
        unsigned int col;
        float Val = pW->FogPrm.PtclRadius * inv_w;     /* MATCH: not pFog->; that turns the two sides round */

        ScrPosX = CenterScrPos[0] + View2ScrMat[0][0] * (PolyCosVal * Val);
        ScrPosY = CenterScrPos[1] + ((View2ScrMat[1][1] * PolySinVal) * Val) * pFog->PtclHeightRate;
        if (ScrPosX < 256.0f || ScrPosX > 3840.0f || ScrPosY < 256.0f || ScrPosY > 3840.0f) return 0;

        s = pPtcl->CenterTexS + TEX_RADIUS * TexCosVal;
        t = pPtcl->CenterTexT + TEX_RADIUS * TexSinVal;
        col = PTCL_RGBA(pFog->AroundRGB[0], pFog->AroundRGB[1], pFog->AroundRGB[2], 0);
        x = SCR_X(ScrPosX);
        y = SCR_Y(ScrPosY);
        ScrPosZ = CenterScrPos[2];
        pcPrimPointFan(x, y, ScrPosZ, s, t, col);
        if (VtNo == 0) {
            x1 = x;
            y1 = y;
            z1 = ScrPosZ;
            s1 = s;
            t1 = t;
            col1 = col;
        }
    }
    pcPrimPointFan(x1, y1, z1, s1, t1, col1);
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
