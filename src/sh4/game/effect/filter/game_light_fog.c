/* sh4/game/effect/filter/game_light_fog.c: the glow around lights, as if the air were full of haze. GameExecPostdrawOt (game.c) calls
   GameFilterLightFogDraw after the scene is drawn, but not in the scenes that set gamew.fog_effect_off.

   A net of 17 columns of 12 points lies over the picture. For every point it is worked out how near it is to each glowing light, as seen from the
   camera: once for a wide glow ("Backwd") and once for a narrow one ("Forwd"). Then the net is drawn twice: the wide glow is mixed with the picture,
   the narrow one is added to it.

   Which lights glow, and how strongly, stands in the scene's light file (glow_value, game_dataset.c); in demos see DemoGetLightEffectPow.
   Nothing hides a glow: that of a light behind a wall is drawn too. The code that would have seen to that is left at the end, switched off. */
#include "game_filter.h"
#include "game_effect.h"
#include "gamemain.h"
#include "camera_funcs.h"
#include "ps2_sys.h"

/* LffTypeNo: the two glows, drawn one after the other */
#define LFF_TYPE_WIDE   0
#define LFF_TYPE_NARROW 1
#define LFF_TYPE_NUM    2
#define LFF_COLUMN_NUM 17
#define LFF_VERT_NUM 12
#define LFF_SCREEN_W 512
#define LFF_SCREEN_H 512                        /* the picture itself has 448 lines */
#define LFF_COLUMN_STEP 32                      /* pixels between two columns */
#define LFF_CENTER 2048                         /* the middle of the PS2's screen */
#define GLOW_LEVEL_NORMAL 4                     /* the glow value that leaves a light's color as it is */

/* prim of pcPrimDraw: without a texture */
#define LFF_PRIM (PRIM_UV | PRIM_BLEND | PRIM_GOURAUD | PRIM_TRIANGLE_STRIP)
#define LFF_FILL_PRIM (PRIM_UV | PRIM_BLEND | PRIM_SPRITE)

typedef struct {
    sgVec4 DirVec;                              /* 00 from the camera to the point, length 1 */
    int DispX, DispY;                           /* 10 place on the PS2's screen (LFF_CENTER) */
    int iRandVal;                               /* 18 set, never read */
} LightFogVert;                                 /* 0x20 bytes */
typedef struct {
    LightFogVert VertAry[LFF_VERT_NUM];
} LightFogColumn;
typedef struct {
    LightFogColumn ColumnAry[LFF_COLUMN_NUM];   /* 0000 */
    int ScnFrameNum;                            /* 1980 set to 0, never read */
} LightFogFilter;

typedef struct {
    sgVec4 ForwdPow;                            /* 00 the light at this point: the narrow glow ... */
    sgVec4 BackwdPow;                           /* 10 ... and the wide one */
    unsigned char ForwdCol[4];                  /* 20 the same as colors, 128: full */
    unsigned char BackwdCol[4];                 /* 24 */
} LightFogVertSPRAM;                            /* 0x30 bytes */
typedef struct {
    LightFogVertSPRAM VtWorkAry2[LFF_COLUMN_NUM][LFF_VERT_NUM];
} LightFogFilterSCPAD;

/* Not used: fog banks at fixed places, by the names each made of several smaller balls of fog. Nothing reads the two tables below. */
typedef struct {
    float RateVecXYZ[3];                        /* 00 */
    float RateRadius;                           /* 0c */
    unsigned int MkShapeRandVal;                /* 10 */
} FogChildData;                                 /* 0x14 bytes */
typedef struct {
    sgVec4 Pos;                                 /* 00 */
    float Radius;                               /* 10 */
    float ChildRotAngY;                         /* 14 */
    float ChildRotAngX;                         /* 18 */
    float FadeDist;                             /* 1c */
    float ThickRate;                            /* 20 */
} FogData;                                      /* 0x30 bytes */

static FogChildData ChildData[4] = {
    { { 0.0f, 0.0f, 0.0f }, 0.4f, 0xd38f1087 },
    { { 0.3f, 0.1f, 0.8f }, 0.4f, 0x29c57f75 },
    { { -0.7f, -0.3f, 0.2f }, 0.4f, 0xa26d169b },
    { { -0.3f, -0.2f, -0.5f }, 0.4f, 0x5077f649 }
};
static FogData FarFogData[9] = {
    { { METER(15.5f), METER(3.2f), METER(20.0f), 1.0f }, METER(12.0f), RAD(30.0f), RAD(50.0f), METER(20.0f), 0.6f },
    { { METER(20.0f), METER(1.2f), METER(10.0f), 1.0f }, METER(15.0f), RAD(90.0f), RAD(-40.0f), METER(20.0f), 0.7f },
    { { METER(15.5f), METER(0.2f), METER(20.0f), 1.0f }, METER(12.0f), RAD(90.0f), RAD(10.0f), METER(20.0f), 0.6f },
    { { METER(20.5f), METER(1.2f), METER(-60.0f), 1.0f }, METER(15.0f), RAD(130.0f), 0.0f, METER(20.0f), 0.6f },
    { { METER(35.0f), METER(1.2f), METER(50.0f), 1.0f }, METER(15.0f), RAD(30.0f), RAD(30.0f), METER(20.0f), 0.7f },
    { { METER(20.0f), METER(1.2f), METER(-20.0f), 1.0f }, METER(15.0f), RAD(30.0f), RAD(-70.0f), METER(20.0f), 0.6f },
    { { METER(5.5f), METER(-3.2f), METER(-1.0f), 1.0f }, METER(15.0f), 0.0f, 0.0f, METER(30.0f), 0.5f },
    { { METER(-14.0f), METER(-1.2f), METER(-10.0f), 1.0f }, METER(15.0f), RAD(60.0f), RAD(-50.0f), METER(30.0f), 0.6f },
    { { METER(-7.5f), METER(-0.2f), METER(20.0f), 1.0f }, METER(13.0f), RAD(30.0f), RAD(-30.0f), METER(30.0f), 0.7f }
};

static LightFogFilterSCPAD *pSprW = (LightFogFilterSCPAD *)pc_scratchpad2;
static LightFogFilter LffW;

static void Lff_SetVertNormalVec(void);
static void Lff_ClearPowAndColOfVertex(void);
static void Lff_AddAllSceneLight(int LightNum);
static void chg_color_by_glow_level(float *ChgCol, float *InCol, int DiffGlowLevel, float ChgColUnitVal);
static void Lff_AddLight(float *LtScnPos, float LtPow, float *unused, float rr, float gg, float bb);
static float MakeLightFogRate(LightFogVert *pVt, float *LtPosDirVec, float DistFromCam, float LtPow, int ForwdGlowFlag);
static void Lff_MkLightColFromPow(void);
static unsigned char MakePsColFromLightPow(float LtPow);
static void Lff_Draw(void);
static void make_framebuf_alpha_constant_back_of_a_pos(float *LtViewPos);
int LightFog_WorldPosToAlpha(unsigned int *pAlpha, unsigned int *piZBuf, float *ViewPos);

/* When a game begins or is loaded: where the points lie on the screen. The net is a little higher than the picture. Every second column is moved up by
   half a step, so that the triangles between them are even. */
// PC 0x00433220
void GameFilterLightFogInit(void)
{
    LightFogFilter *pLff = &LffW;
    int ClmnNo;
    int VtNo;
    float ClmnYH;
    LightFogColumn *pClmn;

    for (ClmnNo = 0; ClmnNo < LFF_COLUMN_NUM; ClmnNo++) {
        ClmnYH = LFF_SCREEN_H * 12.5f / 12.0f;
        pClmn = &pLff->ColumnAry[ClmnNo];
        for (VtNo = 0; VtNo < LFF_VERT_NUM; VtNo++) {
            pClmn->VertAry[VtNo].DispX = LFF_CENTER - LFF_SCREEN_W / 2 + ClmnNo * LFF_COLUMN_STEP;
            pClmn->VertAry[VtNo].DispY = (float)LFF_CENTER - ClmnYH * 0.5f + ClmnYH * (VtNo + (ClmnNo & 1 ? -0.25f : 0.25f)) / 11.0f;
        }
    }
}

// PC 0x004332c0
void GameFilterLightFogInitScene(void)
{
    LightFogFilter *pLff = &LffW;
    int ClmnNo;
    int VtNo;

    pLff->ScnFrameNum = 0;
    for (ClmnNo = 0; ClmnNo < LFF_COLUMN_NUM; ClmnNo++) {
        for (VtNo = 0; VtNo < LFF_VERT_NUM; VtNo++) pLff->ColumnAry[ClmnNo].VertAry[VtNo].iRandVal = sgMathRandI();
    }
}

// PC 0x00433f00
void GameFilterLightFogDraw(void)
{
    int GlowLightNum;

    if (GamePauseIsPausing()) return;
    GlowLightNum = sfLightGetGlowOriginNum();
    if (GlowLightNum) {
        Lff_SetVertNormalVec();
        Lff_ClearPowAndColOfVertex();
        Lff_AddAllSceneLight(GlowLightNum);
        Lff_MkLightColFromPow();
        Lff_Draw();
    }
}

/* for each point of the net the direction in which the camera sees it */
// PC 0x00433300
static void Lff_SetVertNormalVec(void)
{
    LightFogFilter *pLff = &LffW;
    int ClmnNo;
    int VtNo;
    sgMat4 ViewScrMat;
    LightFogColumn *pClmn;
    LightFogVert *pVt;

    sfCameraGetViewScreenMatrix(ViewScrMat);
    for (ClmnNo = 0; ClmnNo < LFF_COLUMN_NUM; ClmnNo++) {
        pClmn = &pLff->ColumnAry[ClmnNo];
        for (VtNo = 0; VtNo < LFF_VERT_NUM; VtNo++) {
            pVt = &pClmn->VertAry[VtNo];
            pVt->DirVec[0] = (float)(pVt->DispX - LFF_CENTER) / ViewScrMat[0][0];
            pVt->DirVec[1] = (float)(pVt->DispY - LFF_CENTER) / ViewScrMat[1][1];
            pVt->DirVec[2] = 1.0f;
            pVt->DirVec[3] = 0.0f;
            sgVector3Normalize(pVt->DirVec, pVt->DirVec);
        }
    }
}

// PC 0x00433390
static void Lff_ClearPowAndColOfVertex(void)
{
    int ClmnNo;
    int VtNo;
    LightFogVertSPRAM *pVtW;

    for (ClmnNo = 0; ClmnNo < LFF_COLUMN_NUM; ClmnNo++) {
        for (VtNo = 0; VtNo < LFF_VERT_NUM; VtNo++) {
            pVtW = &pSprW->VtWorkAry2[ClmnNo][VtNo];
            sgVectorCopy(pVtW->ForwdPow, sg_vector_zero);
            sgVectorCopy(pVtW->BackwdPow, sg_vector_zero);
        }
    }
}

/* Adds up all glowing point lights. One whose color, changed by its glow value, is below a quarter in red, green and blue is left out. */
// PC 0x00433b70
static void Lff_AddAllSceneLight(int LightNum)
{
    int LtNo;
    sgLight *pLt;
    sgVec4 pos;
    sgVec4 col;
    int GlowLevel;

    for (LtNo = 0; LtNo < LightNum; LtNo++) {
        pLt = sfLightGetNthGlowOrigin(LtNo);
        if (!pLt) continue;
        if (sgLightGetType(pLt) != SG_LIGHT_POINT) continue;
        GlowLevel = sfLightGetNthGlowValue(LtNo);
        if (!GlowLevel) continue;

        sgLightGetColor(pLt, col);
        chg_color_by_glow_level(col, col, GlowLevel - GLOW_LEVEL_NORMAL, 0.25f);
        if (col[0] < 0.25f && col[1] < 0.25f && col[2] < 0.25f) continue;

        sgLightGetPosition(pLt, pos);
        pos[3] = 1.0f;
        Lff_AddLight(pos, 1.0f, sg_vector_zero, col[0], col[1], col[2]);
    }
}

/* the greater of each pair; the fourth number is taken from a */
static __inline void sgVector3Max(float *dst, float *a, float *b)
{
    dst[0] = a[0] > b[0] ? a[0] : b[0];
    dst[1] = a[1] > b[1] ? a[1] : b[1];
    dst[2] = a[2] > b[2] ? a[2] : b[2];
    dst[3] = a[3];
}

/* Makes a color brighter by DiffGlowLevel steps, or darker if that is below 0. A step is the same color, scaled so that its strongest part is
   ChgColUnitVal. Black gets brighter as gray. */
// PC 0x00433410
static void chg_color_by_glow_level(float *ChgCol, float *InCol, int DiffGlowLevel, float ChgColUnitVal)
{
    sgVec4 Col;
    sgVec4 ChgUnitCol;
    int CNo;
    float MaxColVal;

    if (DiffGlowLevel == 0) {
        sgVectorCopy(ChgCol, InCol);
    } else {
        sgVectorCopy(Col, InCol);
        MaxColVal = Col[0];
        for (CNo = 1; CNo < 3; CNo++) {
            if (Col[CNo] > MaxColVal) MaxColVal = Col[CNo];
        }
        if (MaxColVal != 0.0f) {
            sgVector3Scale(ChgUnitCol, Col, ChgColUnitVal / MaxColVal);
        } else {
            ChgUnitCol[0] = ChgUnitCol[1] = ChgUnitCol[2] = ChgColUnitVal;
        }
        sgVector3Scale(ChgUnitCol, ChgUnitCol, (float)DiffGlowLevel);
        sgVector3Add(Col, Col, ChgUnitCol);
        sgVector3Max(ChgCol, Col, sg_vector_zero);
    }
}

/* Adds one light to the glow of every point. LtScnPos: its place in the scene. LtPow is always 1. */
// PC 0x004337d0
static void Lff_AddLight(float *LtScnPos, float LtPow, float *unused, float rr, float gg, float bb)
{
    LightFogFilter *pLff = &LffW;
    int ClmnNo;
    int VtNo;
    sgMat4 WldViewMat;
    sgVec4 LtPos;
    sgVec4 LtPosDirVec;
    sgVec4 Col = { 0.0f, 0.0f, 0.0f, 1.0f };
    float LtDist;
    float ForwdLtRate;
    LightFogColumn *pClmn;
    LightFogVert *pVt;
    LightFogVertSPRAM *pVtW;
    sgVec4 Pow;
    float BackwdLtRate;

    Col[0] = rr;
    Col[1] = gg;
    Col[2] = bb;

    sfCameraGetWorldViewMatrix(WldViewMat);
    sgMatrixMulVector(LtPos, WldViewMat, LtScnPos);
    sgVector3Normalize(LtPosDirVec, LtPos);
    LtDist = sgVector3Length(LtPos);

    for (ClmnNo = 0; ClmnNo < LFF_COLUMN_NUM; ClmnNo++) {
        pClmn = &pLff->ColumnAry[ClmnNo];
        for (VtNo = 0; VtNo < LFF_VERT_NUM; VtNo++) {
            pVt = &pClmn->VertAry[VtNo];
            pVtW = &pSprW->VtWorkAry2[ClmnNo][VtNo];

            BackwdLtRate = MakeLightFogRate(pVt, LtPosDirVec, LtDist, LtPow, 0);
            sgVectorScale(Pow, Col, BackwdLtRate);
            sgVectorAdd(pVtW->BackwdPow, pVtW->BackwdPow, Pow);

            ForwdLtRate = MakeLightFogRate(pVt, LtPosDirVec, LtDist, LtPow, 1);
            sgVector3Scale(Pow, Col, ForwdLtRate);
            sgVectorAdd(pVtW->ForwdPow, pVtW->ForwdPow, Pow);
        }
    }
}

/* Returns how much of a light arrives at a point of the net, 0 to 1. LtPosDirVec: the direction of the light from the camera. Both glows get
   weaker the farther away the light is: the narrow one (ForwdGlowFlag 1) from 6 m on until it is gone at 15.5 m, the wide one from 20 m on,
   but never to less than a third. They also get smaller: near the camera a glow reaches 42 degrees to each side, at these 6 and 20 m about 20
   degrees. */
// PC 0x00433550
static float MakeLightFogRate(LightFogVert *pVt, float *LtPosDirVec, float DistFromCam, float LtPow, int ForwdGlowFlag)
{
    float RetRate;
    float DirRate;
    float LtPowRate;
    float DistanceRate;
    float AboutHalfRadiusDist;
    sgVec4 CrsVec;
    float CrsVal;
    float AdjByDistCoff;

    if (ForwdGlowFlag) AboutHalfRadiusDist = METER(6.0f);
    else AboutHalfRadiusDist = METER(20.0f);

    /* the distance */
    if (DistFromCam > AboutHalfRadiusDist) DistanceRate = AboutHalfRadiusDist / DistFromCam;
    else DistanceRate = 1.0f;

    if (ForwdGlowFlag) {
        if (DistanceRate > 1.0f) DistanceRate = 1.0f;
        DistanceRate = DistanceRate * DistanceRate;
        DistanceRate -= 0.15f;
        if (DistanceRate < 0.0f) return 0.0f;
    } else {
        DistanceRate += 0.5f;
    }

    LtPowRate = sgMathSqrtF(LtPow);

    /* the angle between the light and the point: CrsVal is its sine */
    DirRate = sgVector3Dot(LtPosDirVec, pVt->DirVec);
    if (DirRate > 0.0f) {
        sgVector3Cross(CrsVec, LtPosDirVec, pVt->DirVec);
        CrsVal = sgVector3Length(CrsVec);
        AdjByDistCoff = 1.5f + 1.5f * DistFromCam / AboutHalfRadiusDist;
        DirRate = 1.0f - AdjByDistCoff * CrsVal;
        if (DirRate <= 0.0f) return 0.0f;
        DirRate = DirRate * DirRate;
    } else {
        return 0.0f;
    }

    RetRate = LtPowRate * DirRate;
    RetRate *= DistanceRate;
    if (RetRate > 1.0f) RetRate = 1.0f;
    if (RetRate < 0.0f) RetRate = 0.0f;
    return RetRate;
}

/* The sums become colors. Green and blue are weakened, so the glow is a little yellow. */
// PC 0x00433910
static void Lff_MkLightColFromPow(void)
{
    int ClmnNo;
    int VtNo;
    LightFogVertSPRAM *pVtW;

    for (ClmnNo = 0; ClmnNo < LFF_COLUMN_NUM; ClmnNo++) {
        for (VtNo = 0; VtNo < LFF_VERT_NUM; VtNo++) {
            pVtW = &pSprW->VtWorkAry2[ClmnNo][VtNo];

            pVtW->BackwdCol[0] = MakePsColFromLightPow(pVtW->BackwdPow[0]);
            pVtW->BackwdCol[1] = MakePsColFromLightPow(pVtW->BackwdPow[1]) * 0.9f;
            pVtW->BackwdCol[2] = MakePsColFromLightPow(pVtW->BackwdPow[2]) * 0.77f;

            pVtW->ForwdCol[0] = MakePsColFromLightPow(pVtW->ForwdPow[0]);
            pVtW->ForwdCol[1] = MakePsColFromLightPow(pVtW->ForwdPow[1]) * 0.9f;
            pVtW->ForwdCol[2] = MakePsColFromLightPow(pVtW->ForwdPow[2]) * 0.77f;
        }
    }
}

/* the root makes weak light stronger */
static unsigned char MakePsColFromLightPow(float LtPow)
{
    float val = sgMathSqrtF(LtPow) * 80.0f;

    if (val > 230.0f) val = 230.0f;
    return val;
}

/* first the wide glow, mixed with the picture, then the narrow one, added to it */
// PC 0x00433c70
static void Lff_Draw(void)
{
    LightFogFilter *pLff = &LffW;
    int LffTypeNo;
    int ClmnNo;
    int VtNo;
    u64 GsReg_Alpha;
    LightFogColumn *pClmn0, *pClmn1;
    LightFogVertSPRAM *pClmnVtAryW0;
    LightFogVertSPRAM *pClmnVtAryW1;
    LightFogVert *pVtUp;
    LightFogVert *pVtLow;
    LightFogVertSPRAM *pVtWUp;
    LightFogVertSPRAM *pVtWLow;
    unsigned char *ColWUp;
    unsigned char *ColWLow;
    unsigned char alpha;
    unsigned int col;
    float x, y;
    sgVec4 LtViewPos = { 0.0f, 0.0f, 0.0f, 1.0f };      /* not used */

    /* STAND-IN: here the glow behind things was to be hidden. How the PC version switched it off is not known (docs/stand-ins.md). */
    if (0) make_framebuf_alpha_constant_back_of_a_pos(sg_vector_unit_w);

    for (LffTypeNo = 0; LffTypeNo < LFF_TYPE_NUM; LffTypeNo++) {
        switch (LffTypeNo) {
        default:
            ;
            /* fall through */
        case LFF_TYPE_WIDE:
            GsReg_Alpha = ALPHA_MIX;
            alpha = 0x10;
            break;
        case LFF_TYPE_NARROW:
            GsReg_Alpha = ALPHA_ADD;
            alpha = 0x36;
            break;
        }

        for (ClmnNo = 0; ClmnNo < LFF_COLUMN_NUM - 1; ClmnNo++) {
            pClmn0 = &pLff->ColumnAry[ClmnNo];
            pClmn1 = &pLff->ColumnAry[ClmnNo + 1];
            pClmnVtAryW0 = pSprW->VtWorkAry2[ClmnNo];
            pClmnVtAryW1 = pSprW->VtWorkAry2[ClmnNo + 1];

            pcPrimClear();
            for (VtNo = 0; VtNo < LFF_VERT_NUM; VtNo++) {
                /* a strip between two columns; it begins with the one that lies higher */
                if (ClmnNo & 1) {
                    pVtUp = &pClmn0->VertAry[VtNo];
                    pVtLow = &pClmn1->VertAry[VtNo];
                    pVtWUp = &pClmnVtAryW0[VtNo];
                    pVtWLow = &pClmnVtAryW1[VtNo];
                } else {
                    pVtUp = &pClmn1->VertAry[VtNo];
                    pVtLow = &pClmn0->VertAry[VtNo];
                    pVtWUp = &pClmnVtAryW1[VtNo];
                    pVtWLow = &pClmnVtAryW0[VtNo];
                }

                switch (LffTypeNo) {
                default:
                    ;
                    /* fall through */
                case LFF_TYPE_WIDE:
                    ColWUp = pVtWUp->BackwdCol;
                    ColWLow = pVtWLow->BackwdCol;
                    break;
                case LFF_TYPE_NARROW:
                    ColWUp = pVtWUp->ForwdCol;
                    ColWLow = pVtWLow->ForwdCol;
                    break;
                }

                col = PTCL_RGBA(ColWUp[0], ColWUp[1], ColWUp[2], alpha);
                x = pVtUp->DispX - LFF_CENTER + sfSysEnvDrawBufferWidth() / 2;
                y = pVtUp->DispY - LFF_CENTER + sfSysEnvDrawBufferHeight() / 2;
                pcPrimPoint(x, y, 10000.0f, 1.0f, 1.0f, col);

                col = PTCL_RGBA(ColWLow[0], ColWLow[1], ColWLow[2], alpha);
                x = pVtLow->DispX - LFF_CENTER + sfSysEnvDrawBufferWidth() / 2;
                y = pVtLow->DispY - LFF_CENTER + sfSysEnvDrawBufferHeight() / 2;
                pcPrimPoint(x, y, 10000.0f, 1.0f, 1.0f, col);
            }
            pcPrimDraw(GsReg_Alpha, LFF_PRIM, TEST_ALL_ALPHA, 1, 0, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
        }
    }
}

/* ---------------------------------------------------------------- what is left of hiding a glow behind things. Never called

   It would fill the picture's alpha at the depth of a light. */
static void make_framebuf_alpha_constant_back_of_a_pos(float *LtViewPos)
{
    unsigned int ZBuf;
    unsigned int Alpha;

    if (LightFog_WorldPosToAlpha(&Alpha, &ZBuf, LtViewPos)) FillAllFrameBufferWithSameSizeSplite(0, 0, 0, Alpha, ZBuf, ALPHA_ADD, 0);
}

/* Gives a depth some way behind a place in the scene, in the PS2's numbers, and an alpha that goes with it. Always returns 1. */
int LightFog_WorldPosToAlpha(unsigned int *pAlpha, unsigned int *piZBuf, float *ViewPos)
{
    sgMat4 ViewScrMat;
    sgVec4 DispPos;

    sfCameraGetWorldScreenMatrix(ViewScrMat);
    sgMatrixMulVector(DispPos, ViewScrMat, ViewPos);

    DispPos[3] = DispPos[3] + METER(7.0f);
    if (DispPos[3] < METER(4.0f)) DispPos[3] = METER(4.0f);

    *piZBuf = DispPos[2] / DispPos[3];
    if (*piZBuf >= 0x2000) {
        *piZBuf = 0xffff;
        *pAlpha = 0;
    } else {
        *pAlpha = (0xffff - *piZBuf) >> 7;
        *pAlpha &= 0x3f;
    }
    return 1;
}

/* ---------------------------------------------------------------- used by the textured fog (game_tex_fog.c) */

/* Lays one color over the whole picture, at the depth ZbufVal. Always returns 1. */
// PC 0x004336f0
int FillAllFrameBufferWithSameSizeSplite(unsigned char r, unsigned char g, unsigned char b, unsigned char a, unsigned int ZbufVal, u64 alpha_reg,
                                         u64 test_reg)
{
    int x;
    unsigned int col;
    float z;

    pcPrimClear();
    col = PTCL_RGBA(r, g, b, a);
    z = (float)ZbufVal;

    for (x = 0; x <= LFF_SCREEN_W; x += LFF_COLUMN_STEP) {
        pcPrimPoint((float)x, (float)LFF_SCREEN_H, z, 1.0f, 1.0f, col);
        pcPrimPoint((float)x, 0.0f, z, 1.0f, 1.0f, col);
    }
    pcPrimDraw(alpha_reg, LFF_FILL_PRIM, test_reg, 1, 0, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
