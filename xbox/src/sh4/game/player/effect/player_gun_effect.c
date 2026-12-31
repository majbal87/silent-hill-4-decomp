/* sh4/game/player/effect/player_gun_effect.c: the flash of a gun: a flat picture that turns to the camera. The pictures are the candles'. */
#include "player.h"
#include "sf_2d.h"
#include "sg_texture.h"
#include "sys_storage.h"

#define FLASH_TEST (3 << 4 | TEST_NEAR_ALPHA)   /* only what has an alpha above 3 */

typedef struct { int u0, v0, u1, v1; } GunUV;                           /* A part of the picture, in pixels */

static GunUV fire_uv[3] = { { 193, 193, 223, 223 }, { 225, 193, 255, 223 }, { 193, 225, 223, 255 } };

/* 1: it was drawn. alpha: 0x80 is full */
// XBOX 0x00144540 PC 0x005462d0
int PlayerGunEffectDraw(float *pos, int id, int alpha)
{
    sgMat4 m;
    GunUV *fuv = &fire_uv[id % 3];
    sgVec4 camera_Z;
    sgVec4 tmp;
    sgVec4 f_vec[2];                            /* the corners, left above and right below */
    sgTexData *tex;
    sgClutData *clut;
    u32 col;
    int i;
    float angle_y;
    float snf;
    float csf;

    sfCameraGetWorldScreenMatrix(m);
    sfCameraGetDirZ(camera_Z);
    if (gamew.stage != GAME_STAGE_TUNNEL) {
        tex = sgTexArcGetTexture(sfFileArcGetAddress(PLAYER_CANDLE_FILE), 0);
        clut = sgTexArcGetClut(sfFileArcGetAddress(PLAYER_CANDLE_FILE), 0);
        pcTexSet(tex, 0);
        pcTexSetClut((u32)clut, 0, 0);
    }
    angle_y = sgMathAtan2F(camera_Z[0], camera_Z[2]);
    angle_y += sgMathAngleRegulateF(RAD(270.0f));
    snf = sgMathSinF(angle_y);
    csf = sgMathCosF(angle_y);
    tmp[0] = pos[0] - 20.0f * snf;
    tmp[1] = pos[1] - 20.0f;
    tmp[2] = pos[2] - 20.0f * csf;
    sgMatrixRotTransPers(f_vec[0], m, tmp);
    tmp[0] = pos[0] + 20.0f * snf;
    tmp[1] = pos[1] + 20.0f;
    tmp[2] = pos[2] + 20.0f * csf;
    sgMatrixRotTransPers(f_vec[1], m, tmp);
    if (f_vec[0][2] < 20.0f || f_vec[1][2] < 20.0f) return 0;
    if (f_vec[0][2] > 16777216.0f || f_vec[1][2] > 16777216.0f) return 0;
    if (f_vec[0][0] > 2500.0 || f_vec[0][1] > 2500.0f) return 0;
    if (f_vec[0][1] < 500.0f || f_vec[0][1] < 500.0f) return 0;     /* as they wrote it */
    for (i = 0; i < 2; i++) {
        f_vec[i][0] = SCR_X(f_vec[i][0]);
        f_vec[i][1] = SCR_Y(f_vec[i][1]);
    }
    col = alpha << 24 | 0x808080;
    pcPrimNoZWrite = 1;
    pcPrimClear();
    pcPrimRect(f_vec[0][0], f_vec[0][1], f_vec[1][0], f_vec[1][1], fuv->u0, fuv->v0, fuv->u1, fuv->v1, col, col);
    pcPrimDraw((u64)alpha << 32 | ALPHA_ADD_FIX, PRIM_RECT_TEX, FLASH_TEST, 1, tex, -1.0f, -1.0f, 0, f_vec[0][2], 1, PC_SPACE_PS2);
    pcPrimNoZWrite = 0;
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
