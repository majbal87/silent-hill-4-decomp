/* sh4/game/effect/last_pool_surface.c: the pool of blood of the last fight, under the great wheel of thorns (ev_last0_etc.c), which makes it.
   It is a flat ring from 1.25 m to 7.2 m around the middle, 16 lines of 14 points each. The points swing up and down, and the texture shows it.
   It is drawn twice: the blood, and over it the reflection of two lights.

   There are two pools, one of the game and one of the demos (DemoFlag). LastPoolSurface_Init makes the object that moves and draws one of them;
   the demos stop it and start it again (demo_event_ep.c). What the wheel hands over in LastPoolSurface_PoolParam has no effect. */
#include "game_effect.h"
#include "gamemain.h"

#define DIR_NUM 16                              /* lines out from the middle */
#define RING_NUM 14                             /* points on each */
#define LIGHT_NUM 2
#define POOL_TEX_FILE FILE_LAST_BOSS_BG_EFF

typedef struct {
    sgVec4 Pos;                                 /* 00 */
    float RDist;                                /* 10 distance from the middle */
    float BasicWaveAng;                         /* 14 where it is in the wave that runs through the whole pool ... */
    float RingWaveAng;                          /* 18 ... and in one of its own, as fast and high as its ring has it */
    float RingWaveOfsSpdY;                      /* 1c not used */
    float RgbRate;                              /* 20 how bright */
    float RefRate;                              /* 24 how much of the lights it reflects */
    float blood_vs, blood_vt;                   /* 28 place in the texture of the blood ... */
    float ref_vs, ref_vt;                       /* 30 ... and of the reflection */
    float mul_q;                                /* 38 stretches the texture around this point */
} PoolVert;                                     /* 0x3c bytes */
typedef struct {
    PoolVert VertAry[RING_NUM];                 /* 000 */
    float AngY;                                 /* 348 its direction */
} PoolRadialLine;                               /* 0x34c bytes */
typedef struct {
    sgVec4 CenterPos;                           /* 0000 */
    int BloodSpreadFlag;                        /* 0010 set and cleared, but nobody asks for it */
    int CalcDrawOnFlag;                         /* 0014 0: it stands still and is not drawn */
    PoolRadialLine DirLineAry[DIR_NUM];         /* 0018 */
} PoolSurfaceWork;                              /* 0x34d8 bytes */

typedef struct {
    LastPoolSurface_PoolParam PoolPrm;          /* 00 only for BloodSpreadFlag */
    PoolSurfaceWork *pUseW;                     /* 10 */
} ObjData;                                      /* behind the object's work_pt0 */

typedef struct {
    float Radius;                               /* 0 */
    float TexT;                                 /* 4 place in the texture, from the middle outwards */
    float RingWaveHalfAmp;                      /* 8 how high the ring's own wave is ... */
    float RingWaveOmega;                        /* c ... and how fast: radians a second */
} PoolRadialData;
typedef struct {
    sgVec4 RevYPos;                             /* 00 where the light would be if the pool were a mirror */
    float LightPow;                             /* 10 how bright it is */
} LightInfo;                                    /* 0x14 bytes */

/* a place in the texture: n sixths of the way through its upper half */
#define TEX_T(n) ((0.5f + 127.0f * (n) / 6.0f) / 256.0f)
#define HERTZ(n) (2.0f * 3.14159265f * (n))             /* waves a second */

/* Nobody uses this table. The places in the texture come from PoolRadialDataAry, and they are others. */
static float PoolVtNo2TexT_Data[RING_NUM] = { TEX_T(1), TEX_T(3), TEX_T(4), TEX_T(3), TEX_T(4), TEX_T(4), TEX_T(4), TEX_T(5) };
static PoolRadialData PoolRadialDataAry[RING_NUM] = {
    { 250.0f, TEX_T(0), METER(0.3f), HERTZ(1.0f) },
    { 340.0f, TEX_T(1), 80.0f, HERTZ(1.6f) },
    { 360.0f, TEX_T(0), METER(0.3f), HERTZ(1.2f) },
    { 380.0f, TEX_T(1), 34.0f, HERTZ(2.0f) },
    { 440.0f, TEX_T(2), 80.0f, HERTZ(1.3f) },
    { 480.0f, TEX_T(1), METER(0.15f), HERTZ(1.8f) },
    { 520.0f, TEX_T(0), 90.0f, HERTZ(1.2f) },
    { 560.0f, TEX_T(2), 40.0f, HERTZ(1.7f) },
    { 700.0f, TEX_T(0), 32.0f, HERTZ(1.0f) },
    { 760.0f, TEX_T(2), 12.0f, HERTZ(1.6f) },
    { 940.0f, TEX_T(3), 26.0f, HERTZ(1.6f) },
    { 1120.0f, TEX_T(4), 12.0f, HERTZ(1.6f) },
    { 1280.0f, TEX_T(3), 26.0f, HERTZ(1.1f) },
    { 1440.0f, TEX_T(4), 10.0f, HERTZ(1.1f) }
};
static LightInfo LightInfoAry[LIGHT_NUM] = {
    { { 0.0f, 1384.0f, -2218.0f, 1.0f }, 1.0f },
    { { 0.0f, 844.0f, 1400.0f, 1.0f }, 0.7f }
};
static PoolSurfaceWork psW[2];                  /* by DemoFlag: the game's and the demos' */

static float make_refrect_rate(float *VtPos, float *CamPos);
static void set_all_surface_work_member(PoolSurfaceWork *pW, LastPoolSurface_PoolParam *pPoolPrm, float *CenterPos, unsigned int ClearWaveFlag);
static void LastPoolSurface_Calc(sfObj *pObj);
static void LastPoolSurface_Draw(sfObj *pObj);
static int make_last_pool_surface_packet(int RefModeFlag, int EOP_Flag, PoolSurfaceWork *pW, float Wld2ScrMat[4][4], u64 AlphaReg, sgTexData *pTex);

/* Returns how much of the two lights this point reflects to the camera, 0 to 1. For each light three things are multiplied: how flat the
   camera looks at it (from steeply above there is no reflection), how near the point is to the place where the light would be seen in a
   mirror (within 20 degrees), and how near that place is (within 80 m). */
// XBOX 0x000383b0 PC 0x00430e90
static float make_refrect_rate(float *VtPos, float *CamPos)
{
    int LtNo;
    float TotalPow;
    sgVec4 C2VertDir;
    sgVec4 C2LightDir;
    LightInfo *pInfo;
    float dist;
    float ref_rate;
    float ang_rate;
    float dist_rate;
    float dot_val;
    float th_cos_val;

    sgVector3Sub(C2VertDir, VtPos, CamPos);
    sgVector3Normalize(C2VertDir, C2VertDir);

    TotalPow = 0.0f;
    for (LtNo = 0; LtNo < LIGHT_NUM; LtNo++) {
        pInfo = &LightInfoAry[LtNo];
        C2LightDir[0] = pInfo->RevYPos[0] - CamPos[0];
        C2LightDir[1] = pInfo->RevYPos[1] * 0.75f - CamPos[1];
        C2LightDir[2] = pInfo->RevYPos[2] - CamPos[2];

        dist = sgVector3Length(C2LightDir);
        sgVector3Scale(C2LightDir, C2LightDir, 1.0f / dist);

        ref_rate = (1.0f - C2LightDir[1] * C2LightDir[1] - 0.2f) / 0.8f;
        if (ref_rate <= 0.0f) continue;

        th_cos_val = sgMathCosF(RAD(20.0f));
        dot_val = sgVector3Dot(C2VertDir, C2LightDir);
        ang_rate = (dot_val - th_cos_val) / (1.0f - th_cos_val);
        if (ang_rate <= 0.0f) continue;

        dist_rate = 1.0f - dist * (1.0f / 16000.0f);
        if (dist_rate < 0.0f) continue;

        TotalPow += dist_rate * pInfo->LightPow * ang_rate * ref_rate;
    }

    if (TotalPow > 1.0f) TotalPow = 1.0f;
    return TotalPow;
}

/* Makes a pool around CenterPos. Returns its object, or 0 if there is none left.
   BUG (original): the object asks for memory of the size of LastPoolSurface_PoolParam, 4 bytes too few for ObjData. It does no harm: it asks for no
   more later, so what lies behind stays free. */
// XBOX 0x00038ec0 PC 0x004319c0
sfObj *LastPoolSurface_Init(LastPoolSurface_PoolParam *pInputPoolPrm, float *CenterPos, unsigned int DemoFlag)
{
    sfObj *pObj;
    ObjData *pObjDt;

    pObj = sfObjAllocate();
    if (!pObj) return pObj;

    sfObjConstruct(pObj, LastPoolSurface_Calc);
    GameObjConstruct(pObj, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(pObj, LastPoolSurface_Draw);

    if (DemoFlag) sfObjSetThread(pObj, GAME_THREAD_DEMO);

    pObj->work_pt0 = sfObjWorkAllocateAlign16(pObj, sizeof(LastPoolSurface_PoolParam));
    pObjDt = (ObjData *)pObj->work_pt0;
    pObjDt->PoolPrm = *pInputPoolPrm;
    pObjDt->pUseW = &psW[DemoFlag != 0];
    set_all_surface_work_member(pObjDt->pUseW, &pObjDt->PoolPrm, CenterPos, 1);
    return pObj;
}

/* Puts all points in their places. ClearWaveFlag is always 1. pPoolPrm is not used. */
// XBOX 0x00038540 PC 0x00431060
static void set_all_surface_work_member(PoolSurfaceWork *pW, LastPoolSurface_PoolParam *pPoolPrm, float *CenterPos, unsigned int ClearWaveFlag)
{
    int DirLNo;
    int VtNo;
    float tex_s, tex_t;
    PoolRadialLine *pLine;
    PoolVert *pVt;
    float DirSin, DirCos;

    sgVectorCopy(pW->CenterPos, CenterPos);
    CenterPos[3] = 1.0f;
    pW->CalcDrawOnFlag = 1;

    for (DirLNo = 0; DirLNo < DIR_NUM; DirLNo++) {
        pLine = &pW->DirLineAry[DirLNo];
        pLine->AngY = DirLNo * (2.0f * PI / DIR_NUM);
        DirSin = sgMathSinF(pLine->AngY);
        DirCos = sgMathCosF(pLine->AngY);
        tex_s = DirLNo * (255.0f / 256.0f / DIR_NUM) + 0.5f / 256.0f;

        for (VtNo = 0; VtNo < RING_NUM; VtNo++) {
            pVt = &pLine->VertAry[VtNo];
            pVt->RDist = PoolRadialDataAry[VtNo].Radius;
            tex_t = PoolRadialDataAry[VtNo].TexT;

            pVt->Pos[0] = pVt->RDist * DirSin + pW->CenterPos[0];
            pVt->Pos[1] = pW->CenterPos[1];
            pVt->Pos[2] = pVt->RDist * DirCos + pW->CenterPos[2];
            pVt->Pos[3] = 1.0f;

            pVt->blood_vs = tex_s;
            pVt->blood_vt = tex_t;

            if (ClearWaveFlag) {
                pVt->BasicWaveAng = sgMathAngleRegulateF(pVt->RDist * (2.0f * PI / METER(1.2f)));
                pVt->RingWaveAng = 2.0f * PI * sgMathRandF();
                pVt->mul_q = 1.0f;
            }
        }
    }
}

/* The pool cannot be seen until LastPoolSurface_Start. */
// XBOX 0x000386b0 PC 0x00431190
void LastPoolSurface_Stop(unsigned int DemoFlag)
{
    psW[DemoFlag != 0].CalcDrawOnFlag = 0;
}

// XBOX 0x000386d0 PC 0x004311b0
void LastPoolSurface_Start(unsigned int DemoFlag)
{
    psW[DemoFlag != 0].CalcDrawOnFlag = 1;
}

/* New parameters. They change nothing that can be seen. */
// XBOX 0x000386f0 PC 0x004311d0
void LastPoolSurface_Renewal(sfObj *pObj, LastPoolSurface_PoolParam *pInputPoolPrm)
{
    ObjData *pObjDt;

    if (pObj) {
        pObjDt = (ObjData *)pObj->work_pt0;
        if (pObjDt->PoolPrm.BloodSpreadRate == pInputPoolPrm->BloodSpreadRate) pObjDt->pUseW->BloodSpreadFlag = 0;
        else pObjDt->pUseW->BloodSpreadFlag = 1;
        pObjDt->PoolPrm = *pInputPoolPrm;
    }
}

/* one frame: moves the points and works out how bright they are */
// XBOX 0x00038740 PC 0x00431220
static void LastPoolSurface_Calc(sfObj *pObj)
{
    int DirLNo;
    int VtNo;
    ObjData *pObjDt;
    PoolSurfaceWork *pW;
    sgMat4 v2wMat;
    sgMat4 w2vMat;
    PoolRadialLine *pLine;
    float DirSin, DirCos;
    PoolVert *pVt;
    float rate;

    sfCameraGetViewWorldMatrix(v2wMat);
    sfCameraGetWorldViewMatrix(w2vMat);
    pObjDt = (ObjData *)pObj->work_pt0;
    pW = pObjDt->pUseW;

    if (!pW->CalcDrawOnFlag) return;

    for (DirLNo = 0; DirLNo < DIR_NUM; DirLNo++) {
        pLine = &pW->DirLineAry[DirLNo];
        pLine->AngY = DirLNo * (2.0f * PI / DIR_NUM);
        DirSin = sgMathSinF(pLine->AngY);
        DirCos = sgMathCosF(pLine->AngY);

        for (VtNo = 0; VtNo < RING_NUM; VtNo++) {
            pVt = &pLine->VertAry[VtNo];

            /* up and down: by 5 cm once a second, in a wave that runs through the pool, and by the point's own wave */
            pVt->BasicWaveAng = sgMathAngleRegulateF(pVt->BasicWaveAng + 2.0f * PI * sfSysEnvSPF());
            pVt->RingWaveAng = sgMathAngleRegulateF(pVt->RingWaveAng + PoolRadialDataAry[VtNo].RingWaveOmega * sfSysEnvSPF());
            pVt->Pos[1] = pW->CenterPos[1] + METER(0.05f) * sgMathSinF(pVt->BasicWaveAng)
                          + PoolRadialDataAry[VtNo].RingWaveHalfAmp * sgMathSinF(pVt->RingWaveAng);

            /* the blood: brighter where Cam2VtDirVec and VtVec, which points down and outwards, agree; the innermost ring is dark */
            {
                sgVec4 Cam2VtDirVec;                /* MATCH: the two vectors in a block of their own, as Normal below; their places in the stack show it */
                sgVec4 VtVec;

                sgVector3Sub(Cam2VtDirVec, pVt->Pos, v2wMat[3]);
                sgVector3Normalize(Cam2VtDirVec, Cam2VtDirVec);
                rate = pVt->RDist;
                rate *= 1.0f / 1480.0f;

                VtVec[0] = DirSin * rate;
                VtVec[1] = 0.8f;
                VtVec[2] = DirCos * rate;
                sgVector3Normalize(VtVec, VtVec);
                rate = 0.7f + 0.3f * sgVector3Dot(Cam2VtDirVec, VtVec);
            }

            if (rate > 0.0f) {
                if (VtNo == 0) rate *= 0.4f;
                pVt->RgbRate = rate;
            } else {
                pVt->RgbRate = 0.0f;
            }

            pVt->RefRate = make_refrect_rate(pVt->Pos, v2wMat[3]);

            pVt->mul_q = 1.2f + 0.7f * sgMathCosF(pVt->RingWaveAng);
            {
                sgVec4 Normal;

                /* how the surface leans there, as the camera sees it: this chooses the place in the picture of the reflection */
                Normal[0] = DirSin * sgMathSinF(pVt->BasicWaveAng)
                            + (DirSin * sgMathSinF(pVt->RingWaveAng) + DirCos * sgMathCosF(pVt->RingWaveAng));
                Normal[2] = DirCos * sgMathSinF(pVt->BasicWaveAng)
                            + (DirCos * sgMathSinF(pVt->RingWaveAng) - DirSin * sgMathCosF(pVt->RingWaveAng));
                Normal[1] = -2.0f;
                sgVector3Normalize(Normal, Normal);
                sgMatrixRotVector3(Normal, w2vMat, Normal);
                pVt->ref_vs = 159.0f / 256.0f + 0.118125f * Normal[0];
                pVt->ref_vt = 32.0f / 256.0f + 0.118125f * Normal[1];
            }
        }
    }
    pW->BloodSpreadFlag = 0;
}

// XBOX 0x00038e10 PC 0x00431900
static void LastPoolSurface_Draw(sfObj *pObj)
{
    PoolSurfaceWork *pW = ((ObjData *)pObj->work_pt0)->pUseW;
    sgMat4 Wld2ScrMat;
    sgTexData *pTex;
    unsigned int cbp;

    if (!pW->CalcDrawOnFlag) return;
    sfCameraGetWorldScreenMatrix(Wld2ScrMat);

    pTex = sf2dGetTex(POOL_TEX_FILE, 0);
    cbp = sf2dGetCBP(POOL_TEX_FILE, 0);
    pcTexSet(pTex, 0);
    pcTexSetClut(cbp, 0, 0);

    /* The blood's picture is a quarter of the texture and goes around twice.
       BUG (original): the PS2 brings each pixel back into the quarter, here it is done for the points only. So in two of the 16 sectors,
       where the picture begins again, all of it is squeezed in backwards. */
    pcPrimClampOn();
    pcPrimSetClamp(CLAMP_REGION_REPEAT, 0.0f, 127.0f / 256.0f, 0.0f, 127.0f / 256.0f);
    make_last_pool_surface_packet(0, 0, pW, Wld2ScrMat, ALPHA_MIX, pTex);
    pcPrimClampOff();
    make_last_pool_surface_packet(1, 1, pW, Wld2ScrMat, ALPHA_ADD, pTex);
}

/* Draws the pool: a strip of triangles between each line and the next. RefModeFlag 0: the blood, 1: the reflection. EOP_Flag is not used.
   Always returns 1. */
// XBOX 0x00038b10 PC 0x004315d0
static int make_last_pool_surface_packet(int RefModeFlag, int EOP_Flag, PoolSurfaceWork *pW, float Wld2ScrMat[4][4], u64 AlphaReg, sgTexData *pTex)
{
    int DirLNo;
    int VtNo;
    PoolRadialLine *pBaseLine;
    int OfsDirLNo;
    PoolRadialLine *pLine;
    PoolVert *pVt;
    sgVec4 ScrPos;
    float inv_w;
    float tex_s, tex_t;
    unsigned int ColVal;
    unsigned int col;
    float x, y, z;

    for (DirLNo = 0; DirLNo < DIR_NUM; DirLNo++) {
        pBaseLine = &pW->DirLineAry[DirLNo];

        pcPrimClear();

        for (VtNo = 0; VtNo < RING_NUM; VtNo++) {
            for (OfsDirLNo = 0; OfsDirLNo < 2; OfsDirLNo++) {
                if (OfsDirLNo == 0) pLine = pBaseLine;
                else if (DirLNo + OfsDirLNo == DIR_NUM) pLine = &pW->DirLineAry[0];
                else pLine = pBaseLine + 1;

                pVt = &pLine->VertAry[VtNo];

                sgMatrixMulVector(ScrPos, Wld2ScrMat, pVt->Pos);

                if (ScrPos[3] < SCR_NEAR) continue;
                inv_w = 1.0f / ScrPos[3];
                sgVector3Scale(ScrPos, ScrPos, inv_w);
                if (SCR_OUT(ScrPos)) continue;

                if (RefModeFlag) {
                    tex_s = pVt->ref_vs;
                    tex_t = pVt->ref_vt;
                } else {
                    tex_t = pVt->blood_vt;
                    if (DirLNo + OfsDirLNo == DIR_NUM) tex_s = 255.5f / 256.0f;
                    else tex_s = pVt->blood_vs;
                }

                if (RefModeFlag) {
                    ColVal = 50.0f * ((0.8f + 0.2f * sgMathSinF(pVt->RingWaveAng)) * pVt->RefRate);
                    col = PTCL_RGBA(0x80, 0x80, 0x80, ColVal);
                } else {
                    float BasicSin = sgMathSinF(pVt->BasicWaveAng);
                    float RingSin = sgMathSinF(pVt->RingWaveAng);

                    ColVal = pVt->RgbRate * 13.0f;
                    col = PTCL_RGBA((unsigned int)((42.0f + 2.3f * (0.5f * BasicSin + RingSin)) * pVt->RgbRate), ColVal, ColVal, 0x80);
                }

                x = SCR_X(ScrPos[0]);
                y = SCR_Y(ScrPos[1]);
                z = ScrPos[2];
                pcPrimSetW(1.0f / (inv_w * pVt->mul_q));
                pcPrimPoint(x, y, z, tex_s, tex_t, col);
            }
        }

        pcPrimNoZWrite = 1;
        pcPrimDraw(AlphaReg, PRIM_STRIP_TEX, TEST_NEAR_PASS, 1, pTex, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2_W);
        pcPrimNoZWrite = 0;
    }
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
