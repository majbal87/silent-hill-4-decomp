/* sh4/game/effect/hit_blood_splash.c: the splash of blood in the air where a hit lands. It lives a third of a second, grows, flies off and
   falls, and is drawn as a flat picture, a fan of four triangles, that always faces the camera.

   HitBloodSplash_SetSplash starts one; there is room for ten. game_anotherworld.c calls HitBloodSplash_AllocObjAndInit and makes the object that
   calls _CalcAll and _DrawAll in every frame. The spots on the floor are another effect (hit_blood_drop.c). */
#include "game_effect.h"
#include "game_misc.h"
#include "camera_funcs.h"
#include <string.h>

#define SPLASH_NUM 10
#define SPLASH_TIME 0.33f
#define SPLASH_FADE_TIME (SPLASH_TIME * 0.4f)   /* from here on it fades */
#define SPLASH_ALPHA_MAX 85                     /* 128 would be opaque */

/* HBSplash.Step */
#define SPLASH_FREE   0
#define SPLASH_IN_USE 1
typedef struct {
    unsigned char Step;                         /* 00 SPLASH_FREE or SPLASH_IN_USE */
    unsigned char Kind;                         /* 01 always 0 */
    unsigned char VtAlpha;                      /* 02 */
    float BsPosXYZ[3];                          /* 04 its middle */
    float BsSpdXYZ[3];                          /* 10 */
    float DirVecXYZ[3];                         /* 1c the direction the blood flies in, length 1 */
    float Timer;                                /* 28 its age in seconds */
    float MaxRadius;                            /* 2c */
    float RadiusRate;                           /* 30 how much of MaxRadius it has reached: 0.15 to 1 */
} HBSplash;                                     /* 0x34 bytes */

typedef struct {
    char start_chk_str[8];                      /* 00 never read */
    sfObj *pUseObj;                             /* 08 */
    HBSplash *DataAry;                          /* 0c */
    unsigned __int64 Tex0;                      /* 10 not used */
} HBSplashWork;                                 /* 0x18 bytes */

static HBSplashWork SplashW;

static HBSplash *get_most_needless_HBSplash(HBSplashWork *pW);
static void init_HBSplash(HBSplash *pSplash, float *SplashPos, float *SplashVec, float *CharaSpd, float size);
static int move_blood_splash(HBSplash *pSplash);
static int disp_blood_splash(HBSplash *pSplash, float Wld2ScrMat[4][4], float View2ScrMat[4][4]);
static int make_vert_paket_of_BLOOD(HBSplash *pSplash, float Wld2ScrMat[4][4], float *ScrBsPos, float *ScrRadiusLen);
static void make_edge_vertex_add_disp_xy(float *pAddScrX, float *pAddScrY, float ScrBsPosW, HBSplash *pSplash, float Wld2ScrMat[4][4]);

// XBOX 0x00037b80 PC 0x004306d0
void HitBloodSplash_AllocObjAndInit(void)
{
    HBSplashWork *pW = &SplashW;
    int DataNo;

    memset(pW, 0, sizeof(HBSplashWork));
    strcpy(pW->start_chk_str, "SysRun");

    pW->pUseObj = sfObjAllocate();
    sfObjConstruct(pW->pUseObj, sfObjFuncDummy);
    GameObjConstruct(pW->pUseObj, GAME_OBJ_TYPE_EFFECT);

    pW->DataAry = (HBSplash *)sfObjWorkAllocate(pW->pUseObj, sizeof(HBSplash) * SPLASH_NUM);
    for (DataNo = 0; DataNo < SPLASH_NUM; DataNo++) pW->DataAry[DataNo].Step = SPLASH_FREE;
}

/* Vec: the direction the blood flies in. ChrSpd: the speed of the one who bleeds; all who call this hand over 0, or next to it (en_mush.c).
   Unlike HitBloodDrop_SetDrop it does not ask whether the effect has ever been set up. */
// XBOX 0x00037e90 PC 0x00430a40
void HitBloodSplash_SetSplash(float *Pos, float *Vec, float *ChrSpd, float size)
{
    HBSplash *pSplash = get_most_needless_HBSplash(&SplashW);

    init_HBSplash(pSplash, Pos, Vec, ChrSpd, size);
}

/* Returns a free one, or else one that is in use.
   BUG (original): that was to be the oldest, but MaxTimer holds whole seconds and none lives that long. So it stays 0, and the last one in the array
   whose age is above 0 is taken. */
/* XBOX: no place of its own (PC 0x004307b0): it stands inside HitBloodSplash_SetSplash, which matches with it; between 0x37b80 and 0x383b0 every
   function is another one. */
static HBSplash *get_most_needless_HBSplash(HBSplashWork *pW)
{
    int DataNo = 0;
    HBSplash *pMaxTimerData = pW->DataAry;
    int MaxTimer = pMaxTimerData->Timer;
    HBSplash *pData = pMaxTimerData;

    for (; DataNo < SPLASH_NUM; DataNo++, pData++) {
        if (pData->Step == SPLASH_FREE) return pData;
        if (MaxTimer < pData->Timer) {
            pMaxTimerData = pData;
            MaxTimer = pData->Timer;
        }
    }
    return pMaxTimerData;
}

/* Its speed is 1 m a second along SplashVec, in two halves.
   BUG (original): the second half takes DirVec[0] for all three parts, so the splash drifts a little to a wrong side; 21 cm at most. */
// XBOX 0x00037c70 PC 0x00430800
static void init_HBSplash(HBSplash *pSplash, float *SplashPos, float *SplashVec, float *CharaSpd, float size)
{
    sgVec4 DirVec;
    sgVec4 Spd;

    memset(pSplash, 0, sizeof(HBSplash));

    DirVec[0] = SplashVec[0];
    DirVec[1] = SplashVec[1];
    DirVec[2] = SplashVec[2];
    DirVec[3] = 0.0f;
    sgVector3Normalize(DirVec, DirVec);
    sgVector3Scale(Spd, DirVec, METER(0.5f));

    pSplash->Step = SPLASH_IN_USE;
    pSplash->Kind = 0;
    pSplash->VtAlpha = 0x80;

    pSplash->BsPosXYZ[0] = SplashPos[0];
    pSplash->BsPosXYZ[1] = SplashPos[1];
    pSplash->BsPosXYZ[2] = SplashPos[2];

    pSplash->BsSpdXYZ[0] = CharaSpd[0] + Spd[0] + METER(0.5f) * DirVec[0];
    pSplash->BsSpdXYZ[1] = CharaSpd[1] + Spd[1] + METER(0.5f) * DirVec[0];
    pSplash->BsSpdXYZ[2] = CharaSpd[2] + Spd[2] + METER(0.5f) * DirVec[0];

    pSplash->DirVecXYZ[0] = DirVec[0];
    pSplash->DirVecXYZ[1] = DirVec[1];
    pSplash->DirVecXYZ[2] = DirVec[2];

    pSplash->MaxRadius = 0.5f * size;
    pSplash->RadiusRate = 0.15f;
    pSplash->Timer = 0.0f;
}

// XBOX 0x00037ef0 PC 0x00430a70
void HitBloodSplash_CalcAll(sfObj *obj)
{
    int SplashNo;
    HBSplashWork *pW = &SplashW;
    HBSplash *pSplash;
    int end_flag;

    for (SplashNo = 0; SplashNo < SPLASH_NUM; SplashNo++) {
        pSplash = &pW->DataAry[SplashNo];
        switch (pSplash->Step) {
        case SPLASH_IN_USE:
            end_flag = move_blood_splash(pSplash);
            if (end_flag) pSplash->Step = SPLASH_FREE;
            break;
        }
    }
}

// XBOX 0x000382e0 PC 0x00430db0
void HitBloodSplash_DrawAll(sfObj *obj)
{
    HBSplashWork *pW = &SplashW;
    sgMat4 Wld2ScrMat;
    sgMat4 View2ScrMat;
    int SplashNo;
    sgTexData *pTex;
    unsigned int cbp;
    HBSplash *pSplash;

    sfCameraGetWorldScreenMatrix(Wld2ScrMat);
    sfCameraGetViewScreenMatrix(View2ScrMat);

    pTex = sf2dGetTex(PTCL_TEX_BLOOD_FILE, 0);
    cbp = sf2dGetCBP(PTCL_TEX_BLOOD_FILE, 0);
    pcTexSet(pTex, 0);
    pcTexSetClut(cbp, 0, 0);

    for (SplashNo = 0; SplashNo < SPLASH_NUM; SplashNo++) {
        pSplash = &pW->DataAry[SplashNo];
        switch (pSplash->Step) {
        case SPLASH_IN_USE:
            pcPrimClear();
            if (disp_blood_splash(pSplash, Wld2ScrMat, View2ScrMat)) {
                pcPrimNoZWrite = 1;
                pcPrimDraw(ALPHA_MIX_80, PRIM_FAN_TEX, TEST_NEAR_ALPHA, 1, pTex, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
                pcPrimNoZWrite = 0;
            }
            break;
        }
    }
}

/* Returns 1 when its time is over. */
// XBOX 0x00037d90 PC 0x004308e0
static int move_blood_splash(HBSplash *pSplash)
{
    int Alpha;

    pSplash->Timer += sfSysEnvSPF();
    if (pSplash->Timer > SPLASH_TIME) return 1;

    if (pSplash->Timer < SPLASH_FADE_TIME) {
        pSplash->VtAlpha = SPLASH_ALPHA_MAX;
    } else {
        Alpha = (float)SPLASH_ALPHA_MAX * (SPLASH_TIME - pSplash->Timer) * (1.0f / (SPLASH_TIME - SPLASH_FADE_TIME));
        if (Alpha < 0) Alpha = 0;
        pSplash->VtAlpha = Alpha;
    }

    pSplash->RadiusRate = 0.15f + 0.85f * pSplash->Timer * (1.0f / SPLASH_TIME);

    pSplash->BsPosXYZ[0] += pSplash->BsSpdXYZ[0] * sfSysEnvSPF();
    pSplash->BsPosXYZ[1] += 0.3f * pSplash->BsSpdXYZ[1] * sfSysEnvSPF();        /* up and down only a third as fast */
    pSplash->BsPosXYZ[2] += pSplash->BsSpdXYZ[2] * sfSysEnvSPF();
    pSplash->BsSpdXYZ[1] += 1960.0f * sfSysEnvSPF();                    /* gravity: 9.8 m/s2 */
    pSplash->BsSpdXYZ[0] *= 1.0f + 0.0f * sfSysEnvSPF();                /* times 1: nothing slows it down */
    pSplash->BsSpdXYZ[1] *= 1.0f + 0.0f * sfSysEnvSPF();
    pSplash->BsSpdXYZ[2] *= 1.0f + 0.0f * sfSysEnvSPF();
    return 0;
}

/* Returns 1 if there is something to draw. It is left out as soon as its middle is too near the camera or far beside the screen. */
// XBOX 0x000381c0 PC 0x00430c80
static int disp_blood_splash(HBSplash *pSplash, float Wld2ScrMat[4][4], float View2ScrMat[4][4])
{
    sgVec4 ScrBsPos;
    float inv_ScrBsW;

    {
        sgVec4 Pos;

        Pos[0] = pSplash->BsPosXYZ[0];
        Pos[1] = pSplash->BsPosXYZ[1];
        Pos[2] = pSplash->BsPosXYZ[2];
        Pos[3] = 1.0f;
        sgMatrixMulVector(ScrBsPos, Wld2ScrMat, Pos);
    }

    if (ScrBsPos[3] < SCR_NEAR) return 0;
    inv_ScrBsW = 1.0f / ScrBsPos[3];
    sgVector3Scale(ScrBsPos, ScrBsPos, inv_ScrBsW);
    if (SCR_OUT(ScrBsPos)) return 0;

    {
        sgVec4 ScrRadiusLen;

        ScrRadiusLen[0] = View2ScrMat[0][0] * (pSplash->MaxRadius * pSplash->RadiusRate) * inv_ScrBsW;
        ScrRadiusLen[1] = View2ScrMat[1][1] * (pSplash->MaxRadius * pSplash->RadiusRate) * inv_ScrBsW;
        ScrRadiusLen[2] = 0.0f;
        ScrRadiusLen[3] = 0.0f;
        make_vert_paket_of_BLOOD(pSplash, Wld2ScrMat, ScrBsPos, ScrRadiusLen);
    }
    return 1;
}

/* The points of the fan: the middle, the four corners (above, right, below, left) and the first corner again. The corners are moved a little in the
   direction the blood flies in, the middle is not. */
// XBOX 0x00037f20 PC 0x00430aa0
static int make_vert_paket_of_BLOOD(HBSplash *pSplash, float Wld2ScrMat[4][4], float *ScrBsPos, float *ScrRadiusLen)
{
    int VtNo;
    float EdgeAddScrX;
    float EdgeAddScrY;
    int Red, Green, Blue;
    float TexS, TexT;
    float sx, sy;
    unsigned int col;
    float x, y;

    make_edge_vertex_add_disp_xy(&EdgeAddScrX, &EdgeAddScrY, ScrBsPos[3], pSplash, Wld2ScrMat);

    switch (miscOptionGetPtr()->blood_col) {
    case BLOOD_COLOR_NORMAL:
        Red = 25; Green = 4; Blue = 4;
        break;
    case BLOOD_COLOR_GREEN:
        Red = 0; Green = 25; Blue = 0;
        break;
    case BLOOD_COLOR_VIOLET:
        Red = 16; Green = 0; Blue = 22;
        break;
    }
    col = PTCL_RGBA(Red, Green, Blue, pSplash->VtAlpha);

    for (VtNo = 0; VtNo < 6; VtNo++) {
        switch (VtNo) {
        case 0:                                 /* the middle */
            TexS = 160.0f / 256.0f;
            TexT = 64.0f / 256.0f;
            sx = ScrBsPos[0];
            sy = ScrBsPos[1];
            break;
        case 1:                                 /* above */
        case 5:                                 /* the first corner again: the fan is closed */
            TexS = 129.0f / 256.0f;
            TexT = 2.0f / 256.0f;
            sx = ScrBsPos[0] + EdgeAddScrX;
            sy = ScrBsPos[1] + EdgeAddScrY - ScrRadiusLen[1];
            break;
        case 2:                                 /* right */
            TexS = 191.0f / 256.0f;
            TexT = 2.0f / 256.0f;
            sx = ScrBsPos[0] + EdgeAddScrX + ScrRadiusLen[0];
            sy = ScrBsPos[1] + EdgeAddScrY;
            break;
        case 3:                                 /* below */
            TexS = 191.0f / 256.0f;
            TexT = 126.0f / 256.0f;
            sx = ScrBsPos[0] + EdgeAddScrX;
            sy = ScrBsPos[1] + EdgeAddScrY + ScrRadiusLen[1];
            break;
        case 4:                                 /* left */
            TexS = 129.0f / 256.0f;
            TexT = 126.0f / 256.0f;
            sx = ScrBsPos[0] + EdgeAddScrX - ScrRadiusLen[0];
            sy = ScrBsPos[1] + EdgeAddScrY;
            break;
        }
        x = SCR_X(sx);
        y = SCR_Y(sy);
        pcPrimPointFan(x, y, ScrBsPos[2] * 1.1f, TexS, TexT, col);      /* a little nearer, so that the body does not hide it */
    }
    return 1;
}

/* How far the corners are moved on the screen: DirVec, up to 1 cm long, seen from the camera.
   BUG (original): the matrix also adds the middle of the PS2's screen (2048, 2048) times the part of DirVec that points away from the camera, and
   nobody takes that off. So blood that flies away from the camera moves the corners to the lower right, blood that flies toward it to the
   upper left, by up to 10 pixels at a distance of 2 m. */
/* XBOX: no place of its own (PC 0x004309d0): it stands inside make_vert_paket_of_BLOOD, which matches with it. */
static void make_edge_vertex_add_disp_xy(float *pAddScrX, float *pAddScrY, float ScrBsPosW, HBSplash *pSplash, float Wld2ScrMat[4][4])
{
    sgVec4 ScrDirVec;
    sgVec4 Vec;
    float VecMul;

    Vec[0] = pSplash->DirVecXYZ[0];
    Vec[1] = pSplash->DirVecXYZ[1];
    Vec[2] = pSplash->DirVecXYZ[2];
    Vec[3] = 0.0f;

    sgMatrixMulVector(ScrDirVec, Wld2ScrMat, Vec);
    VecMul = 2.0f * pSplash->RadiusRate / ScrBsPosW;
    sgVectorScale(ScrDirVec, ScrDirVec, VecMul);

    *pAddScrX = ScrDirVec[0];
    *pAddScrY = ScrDirVec[1];
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
