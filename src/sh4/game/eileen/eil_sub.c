/* sh4/game/eileen/eil_sub.c: the picture of the curse on Eileen's skin, and three small functions: two about angles, one for how visible the
   subtitles of her words are.

   The more Eileen is cursed, the darker the stains on her. EilMakeCursedTexture paints them into a small texture each time she is drawn, so they
   move; model3_vu1.c then takes the colors of this texture away from those of her own (EilDrawPre in eileen.c says on which parts). What is bright
   in this file's picture is therefore dark on her.

   effectMakeTextures and effectFreeTextures make and release that texture. Their names say more than they do: it is the only one. */
#define COBJMACROS
#include <d3d8.h>
#include "eileen.h"
#include "sf_2d.h"
#include "sf_filter.h"
#include "sys_env.h"
#include "sg_texture.h"
#include "pc_d3d.h"

/* Returns how far to turn about the y axis from one direction to the other, -PI to PI. The height does not count. */
// PC 0x00442f80
float AngleZXFromVertices(float *from, float *to)
{
    sgVec4 v0, v1, v;
    float sint, angle;

    sgVectorCopy(v0, from);
    sgVectorCopy(v1, to);
    v0[1] = v1[1] = 0.0f;
    sgVector3Normalize(v0, v0);
    sgVector3Normalize(v1, v1);
    sgVector3Cross(v, v0, v1);
    sint = sgVector3Length(v);
    angle = sgMathAsinF(sint);
    if (sgVector3Dot(v0, v1) < 0.0f) angle = PI - angle;
    if (v[1] < 0.0f) angle = -angle;
    return angle;
}

/* Gives the axis and returns the angle that turn src into dst. Both must have length 1. */
// PC 0x004430e0
float AxisAngleFromVertices(float *axis, float *src, float *dst)
{
    float cost, len;
    sgVec4 v2;

    cost = sgVector3Dot(src, dst);
    if (cost > 0.99999f || cost < -0.99999f) {
        /* the same or the opposite direction: any axis at a right angle to it will do. The first try fails when src lies on the x axis */
        v2[0] = 0.0f;
        v2[1] = src[2];
        v2[2] = -src[1];
        len = sgVector3Length(v2);
        if (len < 0.00001f) {
            v2[0] = -src[2];
            v2[1] = 0.0f;
            v2[2] = src[0];
        }
        sgVector3Normalize(axis, v2);
        if (cost > 0.99999f) return 0.0f;
        return PI;
    }
    sgVector3Cross(v2, src, dst);
    sgVector3Normalize(axis, v2);
    return sgMathAcosF(cost);
}

/* Returns how visible the words of somebody at target_pos are: 1 up to the distance near_ from the player, 0 from far_ on, and in between less with
   the distance. */
// PC 0x00443220
float SubTitleMessageAlphaFromPos(float near_, float far_, float *target_pos)
{
    sgVec4 pos, base_pos;
    float length, alpha;

    PlayerGetPos(base_pos, PlayerGetCurrentType());
    sgVector3Sub(pos, target_pos, base_pos);
    length = sgVector3Length(pos);
    if (length < near_) alpha = 1.0f;
    else if (length > far_) alpha = 0.0f;
    else alpha = 1.0f - (length - near_) / (far_ - near_);
    return sgMathClampF(alpha, 0.0f, 1.0f);
}

/* ---------------------------------------------------------------- the texture of the curse
   64 x 32 pixels: the same picture of 32 x 32 twice, side by side. In it are clouds that drift, up to four spots that come and go, and at the end all
   of it is made as bright as the curse is strong. */

/* EilCursePoint.stat */
#define SPOT_NONE               0
#define SPOT_COMES              1               /* it gets stronger */
#define SPOT_GOES               2               /* it fades */
typedef struct {                                /* a spot, 16 x 16 */
    short x0, y0;                               /* 00 its upper left corner, 0 to 15 */
    float r;                                    /* 04 how strong it is: 0 to 1 */
    float add;                                  /* 08 added to r in every frame */
    short stat;                                 /* 0c SPOT_... */
    short type;                                 /* 0e which picture of point_uv. Never 2: see "Chances" at EilMakeCursedTexture */
    int pad;                                    /* 10 PC only, not used */
} EilCursePoint;                                /* 0x14 bytes */

typedef struct {
    sfFrame fr_buffer;                          /* 000 the PS2 drew into this frame; not used on the PC, but it keeps its place */
    sgTexture tex;                              /* 1f0 not used on the PC */
    float base_u, base_v;                       /* 200 the drift of the clouds, as angles from 0 to PI */
    u64 tex0;                                   /* 208 not used on the PC */
    EilCursePoint points[4];                    /* 210 */
} EilCurseWork;                                 /* 0x260 bytes */
static EilCurseWork ce_work;
IDirect3DTexture8 *eileen_special_texture = 0;  /* the finished picture; not in the PS2 prototype. Not static: model3_vu1.c draws with it */

/* Where the pictures lie in the texture file. It has eight places of 32 x 32: the clouds are in the second, the three spots of 16 x 16 in the sixth;
   the others are not used. */
static int mm_type_uv[8][2] = { { 0, 0 }, { 32, 0 }, { 64, 0 }, { 96, 0 }, { 0, 32 }, { 32, 32 }, { 64, 32 }, { 96, 32 } };
static int point_uv[3][2] = { { 32, 32 }, { 32, 48 }, { 48, 48 } };

// PC 0x004432f0
void effectFreeTextures(void)
{
    if (eileen_special_texture) {
        cacheReleaseTexture(eileen_special_texture);
        eileen_special_texture = 0;
    }
}

/* values of the PS2's registers for pcPrimDraw, beside those of sf_filter.h */
#define CURSE_TEST         0x31000              /* drawn everywhere, whatever the depth */
#define CLOUD_COLOR 0x80708078                  /* pcGsColor: alpha, blue, green, red; 0x80: unchanged */

/* Draws the piece of w x h pixels that begins at u, v in the texture file to x0, y0, and once more in the picture beside it. */
static __forceinline void curse_piece(float x0, float y0, float w, float h, float u, float v, u32 col)
{
    int i;

    for (i = 0; i < 2; i++)
        pcPrimRect((float)(i * 32) + x0, y0, (float)(i * 32) + x0 + w, y0 + h, u + 0.5f, v + 0.5f, u + w - 0.5f, v + h - 0.5f, col, col);
}

/* Paints eileen_special_texture. po: how cursed she is, 0 to 1. The return value is always 0 (on the PS2 it was the texture's address), and
   nothing on the PC uses it.

   Chances: sgMathRandI() % 3 is only 0 or 1 on the PC, half and half, so the third spot never appears. */

// PC 0x00443310
u64 EilMakeCursedTexture(float po)
{
    IDirect3DSurface8 *surface;
    void *data;
    sgTexData *tex;
    sgClutData *clut;
    EilCurseWork *work = &ce_work;
    int a, i;
    float u0, v0, base_u, base_v, u, v, x, y, w1, h1;
    float px, py, pw, ph, pu, pv;               /* the piece being drawn */
    EilCursePoint *point;
    u32 col;
    u64 alpha;

    if (pcNoEffects) return 0;

    /* from here on everything is drawn into the texture */
    pc2dSaveGs();
    d3dTextureGetSurface(eileen_special_texture, 0, &surface);
    IDirect3DDevice8_SetRenderTarget(d3d_device, surface, d3d_depth);
    if (surface) IDirect3DSurface8_Release(surface);
    IDirect3DDevice8_Clear(d3d_device, 0, NULL, D3DCLEAR_TARGET, 0, 0.0f, 0);

    /* The spots. The more cursed she is, the more of the four may come: one for each quarter of the full curse. One that is there goes through its
       life in any case: it gets stronger for 20 to 34 frames, and as long it fades. */
    a = ftoi(4.0f * po);
    for (i = 0; i < 4; i++) {
        point = &work->points[i];
        if (i < a && point->stat == SPOT_NONE) {
            point->x0 = sgMathRandI() & 0xf;
            point->y0 = sgMathRandI() & 0xf;
            point->r = 0.0f;
            point->add = 0.03f + 0.02f * sgMathRandF();
            point->type = sgMathRandI() % 3;
            point->stat = SPOT_COMES;
        }
        if (point->stat == SPOT_COMES) {
            point->r += point->add;
            if (point->r > 1.0f) {
                point->r = 1.0f;
                point->stat = SPOT_GOES;
            }
        }
        if (point->stat == SPOT_GOES) {
            point->r -= point->add;
            if (point->r < 0.0f) {
                point->r = 0.0f;
                point->stat = SPOT_NONE;
            }
        }
    }

    /* The clouds: the cloud picture moves sideways and up and down by up to its own size, there and back in 65 and in 104 seconds. */
    u0 = (float)mm_type_uv[1][0];
    v0 = (float)mm_type_uv[1][1];
    work->base_u += 0.00161f;
    if (work->base_u >= PI) work->base_u -= PI;
    work->base_v += 0.00101f;
    if (work->base_v >= PI) work->base_v -= PI;
    base_u = sgMathAbsF(sgMathSinF(work->base_u));
    base_v = sgMathAbsF(sgMathCosF(work->base_v));

    data = EilDataMisc(EIL_MISC_CURSE);
    if (data) {
        tex = sgTexArcGetTexture(data, 0);
        clut = sgTexArcGetClut(data, 0);
        pcTexSet(tex, 0);
        pcTexSetClut((u32)clut, 0, 0);
    }
    pcPrimNoZWrite = 1;
    pcPrimClear();
    alpha = ALPHA_ONLY;

    /* Where the drift leaves the edge of the cloud picture, it has to begin again at the other edge. So there are four pieces, which meet at w1, h1.
       STAND-IN: each is put into variables of its own first; the bytes need that (docs/stand-ins.md) */
    u = 32.0f * base_u + u0;
    v = 32.0f * base_v + v0;
    w1 = u0 + 32.0f - u;
    h1 = v0 + 32.0f - v;

    /* upper left */
    x = 0.0f; y = 0.0f;
    px = x;            py = y;
    pw = w1;           ph = h1;
    pu = u;            pv = v;
    curse_piece(px, py, pw, ph, pu, pv, CLOUD_COLOR);

    /* upper right: from the left edge of the cloud picture on */
    x = w1; y = 0.0f;
    px = x;            py = y;
    pw = 32.0f - w1;   ph = h1;
    pu = u0;           pv = v;
    curse_piece(px, py, pw, ph, pu, pv, CLOUD_COLOR);

    /* lower left: from its upper edge on */
    x = 0.0f; y = h1;
    px = x;            py = y;
    pw = w1;           ph = 32.0f - h1;
    pu = u;            pv = v0;
    curse_piece(px, py, pw, ph, pu, pv, CLOUD_COLOR);

    /* lower right: from its upper left corner on */
    x = w1; y = h1;
    px = x;            py = y;
    pw = 32.0f - w1;   ph = 32.0f - h1;
    pu = u0;           pv = v0;
    curse_piece(px, py, pw, ph, pu, pv, CLOUD_COLOR);
    pcPrimDraw(ALPHA_ONLY, PRIM_UV | PRIM_TEXTURE | PRIM_SPRITE, CURSE_TEST, 1, tex, -1.0f, -1.0f, 0, 0.0f, 1, PC_SPACE_64X32);

    /* the spots, added to the clouds */
    pcPrimClear();
    for (i = 0; i < 4; i++) {
        point = &work->points[i];
        if (!point->stat) continue;
        a = ftoi(128.0f * point->r);
        u0 = (float)point_uv[point->type][0];
        v0 = (float)point_uv[point->type][1];
        col = a << 24 | 0x708078;
        alpha = ALPHA_ADD;
        x = (float)point->x0;
        y = (float)point->y0;
        curse_piece(x, y, 16.0f, 16.0f, u0, v0, col);
    }
    pcPrimDraw(alpha, PRIM_RECT_TEX_GOURAUD, CURSE_TEST, 1, tex, -1.0f, -1.0f, 0, 0.0f, 1, PC_SPACE_64X32);

    /* Everything so far times the curse: at 1 it nearly keeps its brightness (120 of 128), at 0 it is black. */
    pcPrimClear();
    a = ftoi(120.0f * po);
    col = a << 24 | 0x808080;
    pcPrimRect(0.0f, 0.0f, 64.0f, 32.0f, 0.0f, 0.0f, 1.0f, 1.0f, col, col);
    pcPrimDraw(ALPHA_DARKEN, PRIM_RECT_TEX_GOURAUD, CURSE_TEST, 0, 0, -1.0f, -1.0f, 0, 0.0f, 1, PC_SPACE_64X32);
    pcPrimNoZWrite = 0;

    screenSetTargetScreen();
    pc2dRestoreGs();
    return 0;
}

/* Makes the texture new, still empty, and lets the spots begin again. */
// PC 0x00443a50
void effectMakeTextures(void)
{
    int i;

    effectFreeTextures();
    cacheCreateTexture(d3d_device, 64, 32, 1, D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &eileen_special_texture, 1);
    for (i = 0; i < 4; i++) {
        ce_work.points[i].stat = SPOT_NONE;
        ce_work.points[i].r = 0.0f;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
