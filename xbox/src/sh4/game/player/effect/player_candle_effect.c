/* sh4/game/player/effect/player_candle_effect.c: the flame of a candle and the glow around it: two flat pictures that turn to the camera.
   The flame has 24 pictures, shown one after the other, forward and back again, with a jump now and then. Candles that belong to a scene are objects
   (PlayerCandleEffectObj...); Henry's holy candle calls PlayerCandleEffectDraw itself. player_gun_effect.c uses the same file of pictures. */
#include "player.h"
#include "sf_2d.h"
#include "sg_texture.h"
#include "eileen.h"
#include "sys_storage.h"

typedef struct { int u0, v0, u1, v1; } CandleUV;                        /* a part of the texture, in pixels */
typedef struct {
    float pos[4];                               /* 00 */
    int glow_count;                             /* 10 frames; the glow has three pictures */
    int flame_count;                            /* 14 the picture of the flame, 0 to 47 */
    float scale_f;                              /* 18 how large the flame is; 0: 1 */
    float scale_g;                              /* 1c and the glow */
    int flag;                                   /* 20 it is drawn once this event has happened; 0: always */
    int flagoff;                                /* 24 and until this one has */
} CandleWork;                                   /* 0x28 bytes; the PC version has 8 more, unused, which make it a multiple of 16 */

/* from 24 on the same pictures backwards */
static CandleUV flame_uv[48] = {
    { 0, 0, 32, 64 }, { 32, 0, 64, 64 }, { 64, 0, 96, 64 }, { 96, 0, 128, 64 }, { 128, 0, 160, 64 }, { 160, 0, 192, 64 },
    { 0, 64, 32, 128 }, { 32, 64, 64, 128 }, { 64, 64, 96, 128 }, { 96, 64, 128, 128 }, { 128, 64, 160, 128 }, { 160, 64, 192, 128 },
    { 0, 128, 32, 192 }, { 32, 128, 64, 192 }, { 64, 128, 96, 192 }, { 96, 128, 128, 192 }, { 128, 128, 160, 192 }, { 160, 128, 192, 192 },
    { 0, 192, 32, 256 }, { 32, 192, 64, 256 }, { 64, 192, 96, 256 }, { 96, 192, 128, 256 }, { 128, 192, 160, 256 }, { 160, 192, 192, 256 },
    { 160, 192, 192, 256 }, { 128, 192, 160, 256 }, { 96, 192, 128, 256 }, { 64, 192, 96, 256 }, { 32, 192, 64, 256 }, { 0, 192, 32, 256 },
    { 160, 128, 192, 192 }, { 128, 128, 160, 192 }, { 96, 128, 128, 192 }, { 64, 128, 96, 192 }, { 32, 128, 64, 192 }, { 0, 128, 32, 192 },
    { 160, 64, 192, 128 }, { 128, 64, 160, 128 }, { 96, 64, 128, 128 }, { 64, 64, 96, 128 }, { 32, 64, 64, 128 }, { 0, 64, 32, 128 },
    { 160, 0, 192, 64 }, { 128, 0, 160, 64 }, { 96, 0, 128, 64 }, { 64, 0, 96, 64 }, { 32, 0, 64, 64 }, { 0, 0, 32, 64 }
};
/* the fourth is not used: the flashes of the guns are there */
static CandleUV glow_uv[4] = { { 192, 0, 256, 64 }, { 192, 64, 256, 128 }, { 192, 128, 256, 192 }, { 192, 192, 256, 256 } };

// XBOX 0x00143bb0 PC 0x00545990
void PlayerCandleEffectObjConstruct(sfObj *obj)
{
    CandleWork *w;
    GameObjFigureData *d = GameObjGetWorkFigure(obj);

    obj->work_pt0 = sfObjWorkAllocate(obj, sizeof(CandleWork));
    w = (CandleWork *)obj->work_pt0;
    w->pos[0] = d->x;
    w->pos[1] = d->y;
    w->pos[2] = d->z;
    w->pos[3] = 0.0f;
    w->glow_count = sgMathRandI() % 3;
    w->flame_count = sgMathRandI() % 24;
    if (d->rot > 0.0f) {                        /* the size stands where others have their direction */
        w->scale_f = d->rot;
        w->scale_g = d->rot;
    } else {
        w->scale_f = 1.0f;
        w->scale_g = 1.0f;
    }
    w->flag = d->dmy[OBJ_DMY_FLAG_CHECK].si;
    w->flagoff = d->dmy[OBJ_DMY_FLAG_OFF_CHECK].si;
}

// XBOX 0x00144440 PC 0x005461d0
void PlayerCandleEffectObjFunc(sfObj *obj)
{
    CandleWork *w = (CandleWork *)obj->work_pt0;
    w->glow_count++;
    w->flame_count++;
    w->flame_count = PlayerCandleEffectNextNum(w->flame_count);
}

// XBOX 0x00144470 PC 0x00546200
void PlayerCandleEffectObjRender(sfObj *obj)
{
    CandleWork *w = (CandleWork *)obj->work_pt0;
    float scale_f;
    float scale_g;

    if (w->flag && !EVENT_FLAG_CHECK(w->flag)) return;
    if (w->flagoff && EVENT_FLAG_CHECK(w->flagoff)) return;
    if (w->scale_f > 0.0f) scale_f = w->scale_f;
    else scale_f = 1.0f;
    if (w->scale_g > 0.0f) scale_g = w->scale_g;
    else scale_g = 1.0f;
    PlayerCandleEffectDraw(w->pos, w->flame_count, w->glow_count, 0x80, scale_f, scale_g);
}

void PlayerCandleEffectObjDestruct(sfObj *obj) {}

/* Returns the flame's picture for this number. At four places it may be another one: at 12 and 36 the order is reversed from there on
   in one of three cases, at 24 and 0 it goes to the other end of the pictures in two of three (on the PC each in half of the cases, because its
   random number % 3 is never 2). */
// XBOX 0x00143c60 PC 0x00545a50
int PlayerCandleEffectNextNum(int num)
{
    int ret = num % 48;
    int ri = sgMathRandI() % 3;

    if (ret == 12) {
        if (ri == 0) ret = 37;
    } else if (ret == 24) {
        if (ri == 0) ret = 25;
        else ret = 0;
    } else if (ret == 36) {
        if (ri == 0) ret = 13;
    } else if (ret == 0 || ret >= 48) {
        if (ri == 0) ret = 0;
        else ret = 24;
    }
    return ret;
}

/* When a stage begins. effectMakeTextures (eil_sub.c) makes a texture for Eileen; in the prototype the pictures were loaded here. */
// XBOX 0x00143cd0 PC 0x00545ad0
void PlayerCandleEffectInit(void)
{
    if (gamew.stage != GAME_STAGE_TUNNEL) effectMakeTextures();
}

/* Draws the glow and the flame at pos. id_flame and id_glow: which pictures; alpha: 0x80 is full. Always returns 1. */
// XBOX 0x00143ce0 PC 0x00545ae0
int PlayerCandleEffectDraw(float *pos, int id_flame, int id_glow, int alpha, float scale_f, float scale_g)
{
    sgMat4 m;
    CandleUV *fuv;
    CandleUV *guv;
    sgVec4 camera_Z;
    sgVec4 tmp;
    sgVec4 f_vec[2];                            /* the flame's corners, left above and right below; g_vec the glow's */
    sgTexData *tex;
    sgClutData *clut;
    u32 col;
    u32 i;                                      /* MATCH: unsigned; with int the sum in tmp[1] of the lower corner has its two sides the other way
                                                   round. The colour written out in one pcPrimRect does the same, so the bytes do not say which it was */
    float angle_y;
    float snf;
    float csf;
    sgVec4 center;
    float c_w;
    float cent_x;
    float cent_y;
    float wid_x;
    float wid_y;
    sgVec4 g_vec[2];

    if (pcNoEffects) return 1;
    fuv = &flame_uv[id_flame % 48];
    guv = &glow_uv[id_glow % 3];

    sfCameraGetWorldScreenMatrix(m);
    sfCameraGetDirZ(camera_Z);
    if (gamew.stage != GAME_STAGE_TUNNEL) {
        tex = sgTexArcGetTexture(sfFileArcGetAddress(PLAYER_CANDLE_FILE), 0);
        clut = sgTexArcGetClut(sfFileArcGetAddress(PLAYER_CANDLE_FILE), 0);
        pcTexSet(tex, 0);
        pcTexSetClut((u32)clut, 0, 0);
    }

    /* the flame turns to the camera only about y: it stays upright */
    angle_y = sgMathAtan2F(camera_Z[0], camera_Z[2]);
    angle_y = sgMathAngleRegulateF(angle_y + RAD(270.0f));
    snf = sgMathSinF(angle_y);
    csf = sgMathCosF(angle_y);
    sgMatrixRotTransPers(center, m, pos);
    c_w = 1.0f / center[3];

    /* the glow: a square that faces the camera, smaller the farther away */
    {
        sgMat4 vsm;
        float sw;
        float sh;
        sfCameraGetViewScreenMatrix(vsm);
        sw = vsm[0][0] * c_w * scale_g * 60.0f;
        sh = vsm[1][1] * c_w * scale_g * 60.0f;
        sgVectorCopy(g_vec[0], center);
        sgVectorCopy(g_vec[1], center);
        g_vec[0][0] -= sw;
        g_vec[0][1] -= sh;
        g_vec[1][0] += sw;
        g_vec[1][1] += sh;
    }

    /* the flame: 10 cm wide and 20 cm high */
    tmp[0] = pos[0] - 10.0f * snf * scale_f;
    tmp[1] = pos[1] - 20.0f * scale_f;
    tmp[2] = pos[2] - 10.0f * csf * scale_f;
    tmp[3] = 1.0f;
    sgMatrixRotTransPers(f_vec[0], m, tmp);
    tmp[0] = pos[0] + 10.0f * snf * scale_f;
    tmp[1] = 20.0f * scale_f + pos[1];
    tmp[2] = pos[2] + 10.0f * csf * scale_f;
    tmp[3] = 1.0f;
    sgMatrixRotTransPers(f_vec[1], m, tmp);
    cent_x = 0.5f * (f_vec[0][0] + f_vec[1][0]);
    cent_y = 0.5f * (f_vec[0][1] + f_vec[1][1]);
    wid_x = 0.5f * sgMathAbsF(f_vec[1][0] - f_vec[0][0]);
    wid_y = 0.5f * sgMathAbsF(f_vec[1][1] - f_vec[0][1]);

    /* seen from above it would become flat: its height stays at least a quarter of its width. The limit for the width counts only then */
    {
        sgMat4 vsm;
        float sw;
        sfCameraGetViewScreenMatrix(vsm);
        sw = 10.0f * (vsm[0][0] * c_w * scale_f);
        if (wid_x / sw < 0.25f) wid_x = 0.25f * sw;
    }
    if (wid_y / wid_x < 0.25f) {
        wid_y = 0.25f * wid_x;
        f_vec[0][0] = cent_x - wid_x;
        f_vec[0][1] = cent_y - wid_y;
        f_vec[1][0] = cent_x + wid_x;
        f_vec[1][1] = cent_y + wid_y;
    }

    /* too near, too far, or far outside the screen, whose middle is at 2048 */
    if (g_vec[0][2] < 64.0f || g_vec[1][2] < 64.0f || f_vec[0][2] < 64.0f || f_vec[1][2] < 64.0f) return 1;
    if (g_vec[0][2] > 16777216.0f || g_vec[1][2] > 16777216.0f || f_vec[0][2] > 16777216.0f || f_vec[1][2] > 16777216.0f) return 1;
    if (g_vec[0][0] > 2500.0f || f_vec[0][0] > 2500.0f || g_vec[0][1] > 2500.0f || f_vec[0][1] > 2500.0f) return 1;
    /* BUG (original): each of these stands twice, and the glow's y and the flame's x are not tested. Nobody sees it: what lies outside is not drawn
       anyway */
    if (g_vec[0][0] < 500.0f || g_vec[0][0] < 500.0f || f_vec[0][1] < 500.0f || f_vec[0][1] < 500.0f) return 1;

    g_vec[0][2] += 400.0f;
    if (g_vec[0][2] > 16777216.0f) g_vec[0][2] = 16777216.0f;
    g_vec[1][2] += 400.0f;
    if (g_vec[1][2] > 16777216.0f) g_vec[1][2] = 16777216.0f;
    for (i = 0; i < 2; i++) {
        f_vec[i][0] = SCR_X(f_vec[i][0]);
        f_vec[i][1] = SCR_Y(f_vec[i][1]);
    }
    col = alpha << 24 | 0x808080;

    if (gamew.stage != GAME_STAGE_PAST_HOME || (gamew.scene != SCENE_CM21_OLD_ROOM_302 && gamew.scene != 25)) {     /* two scenes have no glow */
        for (i = 0; i < 2; i++) {
            g_vec[i][0] = SCR_X(g_vec[i][0]);
            g_vec[i][1] = SCR_Y(g_vec[i][1]);
        }
        pcPrimNoZWrite = 1;
        pcPrimClear();
        pcPrimRect(g_vec[0][0], g_vec[0][1], g_vec[1][0], g_vec[1][1], guv->u0, guv->v0, guv->u1, guv->v1, col, col);
        pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX, TEST_NEAR_ALPHA, 1, tex, -1.0f, -1.0f, 0, g_vec[0][2], 1, PC_SPACE_PS2);
        pcPrimNoZWrite = 0;
    }

    pcPrimClear();
    pcPrimNoZWrite = 1;
    pcPrimRect(f_vec[0][0], f_vec[0][1], f_vec[1][0], f_vec[1][1], fuv->u0, fuv->v0, fuv->u1, fuv->v1, col, col);
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX, TEST_NEAR, 1, tex, -1.0f, -1.0f, 0, f_vec[0][2], 1, PC_SPACE_PS2);
    pcPrimNoZWrite = 0;
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
