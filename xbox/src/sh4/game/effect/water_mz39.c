/* sh4/game/effect/water_mz39.c: the water in cell 39 of the water prison, in its cellar: a net of 16 x 16 points that move up and down like a
   cloth. It is drawn twice, with the two halves of one texture: the ground under the water, and 1.4 m above that, half transparent, the surface with
   weeds along the walls and a big red stain. Both move with the same waves.

   game_water.c makes it when scene 39 begins, demo_event_mz.c for demo 33, which is played there. */
#include "game_effect.h"

#define VERT_NUM 16
#define VERT_DIST (2077.3f / VERT_NUM)          /* 65 cm */
#define MAX_OFS_Y 7.0f                          /* 3.5 cm: the highest wave is always this high */
#define WATER_TEX_FILE FILE_MZ39_WATER_FLOOR

#define WATER_TEST 0x50003                      /* does the same as TEST_NEAR */

/* UseTexMode: the half of the texture */
#define WATER_TEX_GROUND  0                     /* the left one */
#define WATER_TEX_SURFACE 1

typedef struct {
    sgVec4 Pos;                                 /* 00 at rest; its height is not used */
    float vs;                                   /* 10 place in the texture */
    float vt;                                   /* 14 */
    float OfsY;                                 /* 18 how far it is from its place at rest; above 0: lower */
    float OfsSpdY;                              /* 1c a second */
    float WaveGenMaxAccelY;                     /* 20 not 0: this point is shaken, to make waves. It is 0 for all */
    float WaveGenAng;                           /* 24 where it is in that shaking */
    float NextOfsY;                             /* 28 OfsY of this frame, before all are scaled */
} FloorVert;                                    /* 0x2c bytes */
typedef struct {
    FloorVert VertAry2[VERT_NUM][VERT_NUM];     /* [ZNo][XNo] */
} Mz39WaterFloorWork;

static sgVec4 B1Tower_Center = { -155.0f, 0.0f, 1400.0f, 1.0f };    /* not the center: the corner where the net begins */
static Mz39WaterFloorWork wfW;

static void mz39_WaterFloor_Calc(sfObj *pObj);
static void mz39_WaterFloor_Draw(sfObj *pObj);
static int make_water_floor_packet(float Wld2ScrMat[4][4], int UseTexMode, float PolyY, int PolyBrightRGB, int PolyAlpha, sgTexData *pTex);

// XBOX 0x0003a1a0 PC 0x00432bf0
sfObj *WaterFloor_SceneInit_mz39(unsigned int DemoFlag)
{
    int ZNo;
    int XNo;
    sfObj *pObj;
    FloorVert *pVt;

    pObj = sfObjAllocate();
    if (!pObj) return 0;

    sfObjConstruct(pObj, mz39_WaterFloor_Calc);
    GameObjConstruct(pObj, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(pObj, mz39_WaterFloor_Draw);
    if (DemoFlag) sfObjSetThread(pObj, GAME_THREAD_DEMO);

    /* The points are up to a tenth of their distance off the regular net, and start at random heights. */
    for (ZNo = 0; ZNo < VERT_NUM; ZNo++) {
        for (XNo = 0; XNo < VERT_NUM; XNo++) {
            pVt = &wfW.VertAry2[ZNo][XNo];
            sgVectorCopy(pVt->Pos, B1Tower_Center);
            pVt->Pos[0] += (XNo + 0.2f * (0.5f - sgMathRandF())) * VERT_DIST;
            pVt->Pos[2] -= (ZNo + 0.2f * (0.5f - sgMathRandF())) * VERT_DIST;
            pVt->Pos[1] = 0.0f;
            pVt->vs = XNo * (1.0f / 30.0f);
            pVt->vt = ZNo * (1.0f / 15.0f);
            pVt->OfsSpdY = 0.0f;
            pVt->OfsY = (2.0f * sgMathRandF() - 1.0f) * MAX_OFS_Y;
            pVt->WaveGenMaxAccelY = 0.0f;
            pVt->WaveGenAng = sgMathAngleRegulateF(sgMathRandF() * 2.0f * PI);
        }
    }
    return pObj;
}

/* Each point is pulled toward the mean height of its four neighbors and of the still water. Then all heights are scaled so that the biggest,
   up or down, is MAX_OFS_Y: the water never comes to rest. */
// XBOX 0x00039c40 PC 0x00432740
static void mz39_WaterFloor_Calc(sfObj *pObj)
{
    static float SpringCoff = 50.0f;
    static float DragCoff = 0.05f;
    static float Omega = 2.0f * PI;
    int ZNo;
    int XNo;
    float MaxAbsOfsY = 0.7f;

    for (ZNo = 0; ZNo < VERT_NUM; ZNo++) {
        for (XNo = 0; XNo < VERT_NUM; XNo++) {
            FloorVert *pVt = &wfW.VertAry2[ZNo][XNo];
            float OfsY_xp1, OfsY_xm1, OfsY_zp1, OfsY_zm1;
            float AccelY;
            float AbsOfsY;

            OfsY_xp1 = OfsY_xm1 = OfsY_zp1 = OfsY_zm1 = 0.0f;
            if (XNo != 0) OfsY_xm1 = pVt[-1].OfsY;
            if (XNo != VERT_NUM - 1) OfsY_xp1 = pVt[1].OfsY;
            if (ZNo != 0) OfsY_zm1 = pVt[-VERT_NUM].OfsY;
            if (ZNo != VERT_NUM - 1) OfsY_zp1 = pVt[VERT_NUM].OfsY;
            AccelY = (OfsY_zm1 + OfsY_zp1 + OfsY_xm1 + OfsY_xp1 - 5.0f * pVt->OfsY) * SpringCoff * 0.2f;
            if (pVt->WaveGenMaxAccelY != 0.0f) {                    /* never reached: it is 0 for every point */
                pVt->WaveGenAng = sgMathAngleRegulateF(pVt->WaveGenAng + Omega * sfSysEnvSPF());
                AccelY += pVt->WaveGenMaxAccelY * sgMathSinF(pVt->WaveGenAng);
            }
            pVt->OfsSpdY += AccelY * sfSysEnvSPF();
            pVt->OfsSpdY *= 1.0f - DragCoff * sfSysEnvSPF();
            pVt->NextOfsY = pVt->OfsY + pVt->OfsSpdY * sfSysEnvSPF();
            AbsOfsY = sgMathAbsF(pVt->NextOfsY);
            if (MaxAbsOfsY < AbsOfsY) MaxAbsOfsY = AbsOfsY;
        }
    }
    {
        float AdjRate = MAX_OFS_Y / MaxAbsOfsY;

        for (ZNo = 0; ZNo < VERT_NUM; ZNo++) {
            for (XNo = 0; XNo < VERT_NUM; XNo++) {
                FloorVert *pVt = &wfW.VertAry2[ZNo][XNo];
                pVt->OfsY = AdjRate * pVt->NextOfsY;
            }
        }
    }
}

// XBOX 0x0003a110 PC 0x00432b60
static void mz39_WaterFloor_Draw(sfObj *pObj)
{
    static int Rgb = 0x3c;
    static int Alpha = 0x3c;
    sgMat4 Wld2ScrMat;
    sgTexData *pTex;
    unsigned int cbp;

    sfCameraGetWorldScreenMatrix(Wld2ScrMat);
    pTex = sf2dGetTex(WATER_TEX_FILE, 0);
    cbp = sf2dGetCBP(WATER_TEX_FILE, 0);
    pcTexSet(pTex, 0);
    pcTexSetClut(cbp, 0, 0);

    make_water_floor_packet(Wld2ScrMat, WATER_TEX_GROUND, 493.0f, 0x50, 0x80, pTex);
    make_water_floor_packet(Wld2ScrMat, WATER_TEX_SURFACE, 209.99998f, Rgb, Alpha, pTex);
}

/* Draws the net once, at the height PolyY, as 15 strips of triangles. A point that is too near or far outside the picture is left out of its strip.
   UseTexMode: WATER_TEX_... Always returns 1, and nobody asks. */
// XBOX 0x00039e80 PC 0x004328e0
static int make_water_floor_packet(float Wld2ScrMat[4][4], int UseTexMode, float PolyY, int PolyBrightRGB, int PolyAlpha, sgTexData *pTex)
{
    int XNo;
    int ZNo;
    FloorVert *pBaseVt;
    int AddZNo;
    FloorVert *pVt;
    sgVec4 Pos;
    sgVec4 ScrPos;
    float inv_w;
    float WaveRate;
    float AddS;
    int Rgb;
    float x, y, z;
    float TexS, TexT;

    pBaseVt = wfW.VertAry2[0];
    for (ZNo = 0; ZNo < VERT_NUM - 1; ZNo++) {
        pcPrimClear();
        for (XNo = 0; XNo < VERT_NUM; XNo++, pBaseVt++) {
            for (AddZNo = 0; AddZNo < 2; AddZNo++) {
                pVt = pBaseVt;
                if (AddZNo) pVt = pBaseVt + VERT_NUM;
                Pos[0] = pVt->Pos[0];
                Pos[1] = PolyY + pVt->OfsY;
                Pos[2] = pVt->Pos[2];
                Pos[3] = 1.0f;
                sgMatrixMulVector(ScrPos, Wld2ScrMat, Pos);
                if (ScrPos[3] < SCR_NEAR) continue;
                inv_w = 1.0f / ScrPos[3];
                sgVector3Scale(ScrPos, ScrPos, inv_w);
                if (SCR_OUT(ScrPos)) continue;

                /* The waves change the brightness a little, lower is brighter, and also w: that distorts the texture, so it seems to swim. */
                WaveRate = (pVt->OfsY + MAX_OFS_Y) * (1.0f / MAX_OFS_Y);            /* 0 to 2 */
                if (UseTexMode == WATER_TEX_GROUND) AddS = 0.0f;
                else AddS = 0.5f;
                TexS = AddS + pVt->vs;
                TexT = pVt->vt;
                Rgb = PolyBrightRGB * (0.85f + 0.15f * WaveRate);
                x = SCR_X(ScrPos[0]);
                y = SCR_Y(ScrPos[1]);
                z = ScrPos[2];
                pcPrimSetW(1.0f / ((0.8f + 0.2f * WaveRate) * inv_w));
                pcPrimPoint(x, y, z, TexS, TexT, PTCL_RGBA(Rgb, Rgb, Rgb, PolyAlpha));
            }
        }

        pcPrimNoZWrite = 1;
        pcPrimDraw(ALPHA_MIX_80, PRIM_STRIP_TEX, WATER_TEST, 1, pTex, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2_W);
        pcPrimNoZWrite = 0;
    }
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
