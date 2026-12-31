/* sh4/game/effect/stungun.c: the spark between the two poles of the stun gun, with a glow around it. The player's code gives the places of
   the poles in every frame in which there is a spark (Stungun_SparkSet, called by PlayerBattleStungunEffectSet); it is drawn once and then forgotten.
   game_anotherworld.c makes the object that draws it at the beginning of every scene but those of the flat and the tunnel. */
#include "game_effect.h"
#include "gamemain.h"
#include "camera_funcs.h"
#include <string.h>

typedef struct {
    StungunSparkLine SparkLine;                 /* 00 */
    unsigned int SparkDrawFlag;                 /* 20 1: draw it in this frame */
} StungunObjData;                               /* 0x24 bytes; behind the object's work_pt0 */
typedef struct {
    sfObj *pUseObj;
} StungunWork;

static StungunWork sgW[2];                      /* the game's and one for demos; no demo ever makes one */

static void calc_stungun_func(sfObj *pObj);
static void draw_stungun_func(sfObj *pObj);
static int mk_line_packet(StungunObjData *pDt, float BrRate, float Wld2ScrMat[4][4]);
static int mk_glow_packet(StungunObjData *pDt, float BrRate, float Wld2ViewMat[4][4], float View2ScrMat[4][4]);

// XBOX 0x00039bc0 PC 0x004326c0
void Stungun_SceneInit(int DemoFlag)
{
    StungunWork *pW = &sgW[DemoFlag != 0];

    memset(pW, 0, sizeof(StungunWork));
    pW->pUseObj = sfObjAllocate();
    if (pW->pUseObj) {
        sfObjConstruct(pW->pUseObj, calc_stungun_func);
        GameObjConstruct(pW->pUseObj, GAME_OBJ_TYPE_EFFECT);
        GameObjSetRenderFunc(pW->pUseObj, draw_stungun_func);
        if (DemoFlag) sfObjSetThread(pW->pUseObj, GAME_THREAD_DEMO);
        pW->pUseObj->work_pt0 = sfObjWorkAllocateAlign16(pW->pUseObj, sizeof(StungunObjData));
    }
}

/* BUG (original): pUseObj is not asked whether it is 0, as Stungun_SceneInit leaves it if all 300 objects are in use. */
// XBOX 0x000395d0 PC 0x004320d0
void Stungun_SparkSet(int DemoFlag, StungunSparkLine SparkLine)
{
    StungunObjData *pDt = (StungunObjData *)sgW[DemoFlag != 0].pUseObj->work_pt0;

    pDt->SparkDrawFlag = 1;
    sgVectorCopy(pDt->SparkLine.start, SparkLine.start);
    sgVectorCopy(pDt->SparkLine.end, SparkLine.end);
    pDt->SparkLine.start[3] = pDt->SparkLine.end[3] = 1.0f;
}

/* nothing to do */
static void calc_stungun_func(sfObj *pObj)
{
}

// XBOX 0x00039aa0 PC 0x004325a0
static void draw_stungun_func(sfObj *pObj)
{
    StungunObjData *pDt = (StungunObjData *)pObj->work_pt0;
    float BrRate = 0.3f + 0.7f * sgMathRandF();
    sgMat4 Wld2ScrMat;
    sgMat4 Wld2ViewMat;
    sgMat4 View2ScrMat;
    sgTexData *pTex;
    unsigned int cbp;
    int drawn;

    if (pDt->SparkDrawFlag) {
        pDt->SparkDrawFlag = 0;
        sfCameraGetWorldScreenMatrix(Wld2ScrMat);
        sfCameraGetWorldViewMatrix(Wld2ViewMat);
        sfCameraGetViewScreenMatrix(View2ScrMat);

        pcPrimClear();
        drawn = mk_line_packet(pDt, BrRate, Wld2ScrMat);
        if (drawn) drawn |= mk_glow_packet(pDt, BrRate, Wld2ViewMat, View2ScrMat);
        if (drawn) {
            pTex = sf2dGetTex(PTCL_TEX_FILE, 0);
            cbp = sf2dGetCBP(PTCL_TEX_FILE, 0);
            pcTexSet(pTex, 0);
            pcTexSetClut(cbp, 0, 0);
            pcPrimNoZWrite = 1;
            pcPrimDraw(ALPHA_ADD_80, PRIM_FAN_TEX, TEST_NEAR_ALPHA, 1, pTex, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
            pcPrimNoZWrite = 0;
        }
    }
}

/* The spark: a line from pole to pole. Its texture is a small picture of noise (128, 224 in the texture, 32 x 32), and the line crosses that at a
   random slant, so it is broken up differently in every frame. Returns 1 if there is something to draw. */
// XBOX 0x00039620 PC 0x00432130
static int mk_line_packet(StungunObjData *pDt, float BrRate, float Wld2ScrMat[4][4])
{
    int VtNo;
    float RandVal = sgMathRandF();
    sgVec4 ScrPos;
    float inv_w;
    pcVertex v[2];

    for (VtNo = 0; VtNo < 2; VtNo++) {
        if (VtNo == 0) sgMatrixMulVector(ScrPos, Wld2ScrMat, pDt->SparkLine.start);
        else sgMatrixMulVector(ScrPos, Wld2ScrMat, pDt->SparkLine.end);
        if (ScrPos[3] < SCR_NEAR) return 0;
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) return 0;

        switch (VtNo) {
        default:
            ;                                   /* never reached. MATCH: a label of its own; without it 162 bytes differ */
        /* fall through */
        case 0:                                 /* at the one pole */
            v[VtNo].u = 128.5f / 256.0f;
            v[VtNo].v = 223.5f / 256.0f;
            break;
        case 1:                                 /* at the other */
            v[VtNo].u = 159.5f / 256.0f;
            v[VtNo].v = 223.5f / 256.0f + 31.0f / 256.0f * (0.1f + 0.8f * RandVal);
            break;
        }

        v[VtNo].col = PTCL_RGBA(0x5a, 0x64, 0x80, 170.0f * (0.2f + BrRate));
        v[VtNo].x = SCR_X(ScrPos[0]);
        v[VtNo].y = SCR_Y(ScrPos[1]);
        v[VtNo].z = ScrPos[2];
    }

    pcPrimLine(&v[0], &v[1]);
    return 1;
}

/* The glow: a square around the middle of the spark, facing the camera and turned at random. Returns 1 if there is something to draw. */
// XBOX 0x000397f0 PC 0x00432300
static int mk_glow_packet(StungunObjData *pDt, float BrRate, float Wld2ViewMat[4][4], float View2ScrMat[4][4])
{
    int VtNo;
    sgVec4 CenterViewPos;
    sgVec4 Pos;
    float inv_w;
    float Radius = METER(0.05f) + METER(0.03f) * BrRate;
    float Ang = 2.0f * PI * sgMathRandF();
    sgVec4 ScrPos;
    float TexS, TexT;
    float x, y;
    sgVec4 Vec;

    sgVector3Scale(Pos, pDt->SparkLine.start, 0.5f);
    sgVector3Scale(Vec, pDt->SparkLine.end, 0.5f);
    sgVector3Add(Pos, Pos, Vec);
    Pos[3] = 1.0f;
    sgMatrixMulVector(CenterViewPos, Wld2ViewMat, Pos);
    if (CenterViewPos[2] < SCR_NEAR) return 0;
    inv_w = 1.0f / CenterViewPos[2];

    for (VtNo = 0; VtNo < 4; VtNo++) {
        sgVec4 ViewPos;
        float CosVal;
        float SinVal;

        CosVal = sgMathCosF(Ang);
        SinVal = sgMathSinF(Ang);
        ViewPos[0] = CenterViewPos[0] + CosVal * Radius;
        ViewPos[1] = CenterViewPos[1] + SinVal * Radius;
        ViewPos[2] = CenterViewPos[2];
        ViewPos[3] = 1.0f;
        sgMatrixMulVector(ScrPos, View2ScrMat, ViewPos);
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) return 0;

        switch (VtNo) {                         /* the picture of the glow: 32 x 32 at 128, 192 */
        default:
            ;                                   /* never reached. MATCH: a label of its own; without it 26 bytes differ */
        /* fall through */
        case 0:                                 /* the left upper corner of that picture */
            TexS = 128.5f / 256.0f;
            TexT = 192.5f / 256.0f;
            break;
        case 1:                                 /* right upper */
            TexS = 159.5f / 256.0f;
            TexT = 192.5f / 256.0f;
            break;
        case 2:                                 /* right lower */
            TexS = 159.5f / 256.0f;
            TexT = 223.5f / 256.0f;
            break;
        case 3:                                 /* left lower */
            TexS = 128.5f / 256.0f;
            TexT = 223.5f / 256.0f;
            break;
        }

        x = SCR_X(ScrPos[0]);
        y = SCR_Y(ScrPos[1]);
        pcPrimPointFan(x, y, ScrPos[2], TexS, TexT, PTCL_RGBA(0x50, 0x5f, 0x78, 30.0f * (0.2f + BrRate)));
        Ang += RAD(90.0f);
    }
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
