/* sh4/game/eileen/eil_sub.c: the picture of the curse on Eileen's skin, and three small functions: two about angles, one for how visible the
   subtitles of her words are.

   The more Eileen is cursed, the darker the stains on her. EilMakeCursedTexture paints them into a small texture each time she is drawn, so they
   move; model3_vu1.c then takes the colors of this texture away from those of her own (EilDrawPre in eileen.c says on which parts). What is bright
   in this file's picture is therefore dark on her.

   effectMakeTextures makes that texture. Its name says more than it does: it is the only one. */
#include "xbox_d3d.h"
#include "eileen.h"
#include "sf_2d.h"
#include "sys_env.h"
#include "sg_texture.h"
#include "pc_d3d.h"

/* Returns how far to turn about the y axis from one direction to the other, -PI to PI. The height does not count. */
// XBOX 0x00049ac0 PC 0x00442f80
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
// XBOX 0x00049be0 PC 0x004430e0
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
// XBOX 0x00049d30 PC 0x00443220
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
    short x0, y0;                               /* 00 its upper left corner, 0 to 15: where the last one ended, 0 at the beginning */
    float r;                                    /* 04 how strong it is: 0 to 1 */
    float add;                                  /* 08 added to r in every frame */
    short stat;                                 /* 0c SPOT_... */
    short type;                                 /* 0e which picture of point_uv. */
    short to_x, to_y;                           /* 10 where it creeps to, a pixel in a frame, right and down only (not on the PC) */
} EilCursePoint;                                /* 0x14 bytes */

typedef struct {
    sfFrame fr_buffer;                          /* 000 the PS2 drew into this frame; not used any more, but it keeps its place */
    sgTexture tex;                              /* 1f0 not used */
    float base_u, base_v;                       /* 200 the drift of the clouds, as angles from 0 to PI */
    u64 tex0;                                   /* 208 not used */
    EilCursePoint points[4];                    /* 210 */
} EilCurseWork;                                 /* 0x260 bytes */
static EilCurseWork ce_work;
IDirect3DTexture8 *eileen_special_texture = 0;  /* the finished picture. Not static: model3_vu1.c draws with it */

/* Where the pictures lie in the texture file. It has eight places of 32 x 32: the clouds are in the second, the three spots of 16 x 16 in the sixth;
   the others are not used. */
static int mm_type_uv[8][2] = { { 0, 0 }, { 32, 0 }, { 64, 0 }, { 96, 0 }, { 0, 32 }, { 32, 32 }, { 64, 32 }, { 96, 32 } };
static int point_uv[3][2] = { { 32, 32 }, { 32, 48 }, { 48, 48 } };

/* Not on the Xbox: effectFreeTextures. effectMakeTextures makes the texture only once and keeps it; nothing gives it back. */

/* values of the PS2's registers for pcPrimDraw, beside those of sg_texture.h and sf_2d.h */
#define CURSE_TEST         0x31000              /* drawn everywhere, whatever the depth */
#define CLOUD_COLOR 0x80708078                  /* pcGsColor: alpha, blue, green, red; 0x80: unchanged */

/* Where the picture that is painted begins. On the PS2 it lies in the middle of the drawing plane, at 2048 - 32, 2048 - 16. The prototype adds that to the
   x and y of the spots (lines 346, 347). Its clouds are one picture and not four pieces, with fixed corners that have it in them (lines 328, 330). The
   names are ours. */
#define PICTURE_X 0.0f
#define PICTURE_Y 0.0f

/* Draws the piece of W x H pixels that begins at U, V in the texture file to X, Y, and once more in the picture beside it. MATCH: a macro, and `ofs`
   in a variable; see the note at EilMakeCursedTexture */
#define CURSE_DRAW(X, Y, W, H, U, V, COL) { \
    int j; \
    for (j = 0; j < 2; j++) { \
        int ofs = j * 32; \
        pcPrimRect((float)ofs + (X), (Y), (float)ofs + (X) + (W), (Y) + (H), (U), (V), (U) + (W), (V) + (H), (COL), (COL)); \
    } \
}
/* A piece of the clouds. MATCH: the six numbers go into variables, which are the function's (as in DRAW_POINT, en_effect.c), and the places are given from
   PICTURE_X and PICTURE_Y on. The sum with 0.0f in the brackets of the macro leaves a copy of w1 and h1 in px and py that the compiler does not see
   through; both programs have it, the PC's too. The zero and the brackets are both needed: without either 992 bytes differ here, and without the zero
   949 there. pu and pv must be set before pw and ph (204 bytes). */
#define CLOUD_PIECE(X, Y, W, H, U, V) { \
    px = (X); py = (Y); pu = (U); pv = (V); pw = (W); ph = (H); \
    CURSE_DRAW(px, py, pw, ph, pu, pv, col); \
}

/* Paints eileen_special_texture. po: how cursed she is, 0 to 1. The return value is always 0 (on the PS2 it was the texture's address), and
   nothing comes of it.

   XBOX: a spot creeps while it is there; the corner is never set back, so after some spots it hardly moves any more. The third picture of a spot comes
   too, and the strength of each color goes to the drawing as the FIX of its ALPHA, not as the alpha of the corners. */
// MATCH: written so, the function needs 27 to 29 variables before the clouds, px and those behind it not counted: the compiler numbers them in blocks of 32,
//   and the order of the sum w + ofs + x in the second and the fourth piece hangs on px lying in the first block and pw not
//   (tools/xbox/compiler/operands.py). 18 must be here. The other nine are more than the code needs to work: the bytes need their number, not these. Every
//   set of nine ordinary ones gave the bytes (80 of 80 tried; the trial scripts were not kept). tex0 and cbp are the prototype's. du, dv, u1, v1, prim, test and
//   col are our choice, and seven that nobody reads (`k1 = 0;` to `k7 = 0;`) do as well; without any in their place 212 bytes differ. A `point` for each
//   loop is the prototype's too; one for both loops gives the same bytes. The PC's program draws the clouds by the same two macros, with its half pixels
//   in u and v; the rest of its function differs, and it does not need the nine variables.
// XBOX 0x00049e30 PC 0x00443310
u64 EilMakeCursedTexture(float po)
{
    IDirect3DSurface8 *surface;
    void *data;
    sgTexData *tex;
    sgClutData *clut;
    EilCurseWork *work = &ce_work;
    int a, i;
    float u0, v0, base_u, base_v, u, v, x, y;
    float du, dv;                               /* how far the cloud picture has moved */
    float u1, v1;                               /* where it ends in the texture file */
    float w1, h1;
    float px, py, pw, ph, pu, pv;               /* the piece being drawn: CLOUD_PIECE */
    u64 alpha, prim, test, tex0;
    u32 cbp, col;

    if (pcNoEffects) return 0;

    /* from here on everything is drawn into the texture */
    pc2dSaveGs();
    shaderSetScreen(64.0f, 32.0f);
    IDirect3DTexture8_GetSurfaceLevel(eileen_special_texture, 0, &surface);
    if (D3DResource_IsBusy(surface)) D3DResource_BlockUntilNotBusy(surface);
    IDirect3DDevice8_SetRenderTarget(d3d_device, surface, d3d_depth);
    if (surface) IDirect3DSurface8_Release(surface);
    IDirect3DDevice8_Clear(d3d_device, 0, NULL, D3DCLEAR_TARGET, 0, 0.0f, 0);

    /* The spots. The more cursed she is, the more of the four may come: one for each quarter of the full curse. One that is there goes through its
       life in any case: it gets stronger for 20 to 34 frames, and as long it fades. */
    a = ftoi(4.0f * po);
    for (i = 0; i < 4; i++) {
        EilCursePoint *point = &work->points[i];

        if (point->stat == SPOT_COMES) {
            point->r += point->add;
            if (point->r > 1.0f) {
                point->stat = SPOT_GOES;
                point->r = 1.0f;
            }
        } else if (point->stat == SPOT_GOES) {
            point->r -= point->add;
            if (point->r < 0.0f) {
                point->stat = SPOT_NONE;
                point->r = 0.0f;
            }
        }
        if (i < a) {
            if (point->stat == SPOT_NONE) {
                point->to_x = sgMathRandI() & 0xf;
                point->to_y = sgMathRandI() & 0xf;
                point->r = 0.0f;
                point->add = 0.03f + 0.02f * sgMathRandF();
                point->type = sgMathRandI() % 3;
                point->stat = SPOT_COMES;
            } else {
                if (point->x0 < point->to_x) point->x0++;
                if (point->y0 < point->to_y) point->y0++;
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
        cbp = (u32)clut;
        pcTexSetClut(cbp, 0, 0);
    }
    pcPrimNoZWrite = 1;
    pcPrimClear();
    alpha = (u64)0x80 << 32 | ALPHA_ONLY_FIX;
    prim = PRIM_UV | PRIM_TEXTURE | PRIM_SPRITE;
    test = CURSE_TEST;
    col = CLOUD_COLOR;
    tex0 = 0;                                   /* on the PS2 the address of the texture that is painted */

    /* Where the drift leaves the edge of the cloud picture, it has to begin again at the other edge. So there are four pieces, which meet at w1, h1. */
    du = 32.0f * base_u;
    dv = 32.0f * base_v;
    u = du + u0;
    v = dv + v0;
    u1 = u0 + 32.0f;
    v1 = v0 + 32.0f;
    w1 = u1 - u;
    h1 = v1 - v;

    /* upper left */
    CLOUD_PIECE(PICTURE_X, PICTURE_Y, w1, h1, u, v);
    /* upper right: from the left edge of the cloud picture on */
    CLOUD_PIECE(PICTURE_X + w1, PICTURE_Y, 32.0f - w1, h1, u0, v);
    /* lower left: from its upper edge on */
    CLOUD_PIECE(PICTURE_X, PICTURE_Y + h1, w1, 32.0f - h1, u, v0);
    /* lower right: from its upper left corner on */
    CLOUD_PIECE(PICTURE_X + w1, PICTURE_Y + h1, 32.0f - w1, 32.0f - h1, u0, v0);
    pcPrimDraw(alpha, prim, test, 1, tex, -1.0f, -1.0f, 0, 0.0f, 1, PC_SPACE_640);

    /* The spots, added to the clouds. All of them are one drawing, and `alpha` is that of the last one: so all are as strong as the last one that
       is there, and not each by its own r (on the PC each has its own strength). */
    pcPrimClear();
    prim = PRIM_RECT_TEX_GOURAUD;
    for (i = 0; i < 4; i++) {
        EilCursePoint *point = &work->points[i];

        if (!point->stat) continue;
        a = ftoi(128.0f * point->r);
        alpha = (u64)a << 32 | ALPHA_ADD_FIX;
        u0 = (float)point_uv[point->type][0];
        v0 = (float)point_uv[point->type][1];
        x = PICTURE_X + point->x0;
        y = PICTURE_Y + point->y0;
        CURSE_DRAW(x, y, 16.0f, 16.0f, u0, v0, col);
    }
    pcPrimDraw(alpha, prim, test, 1, tex, -1.0f, -1.0f, 0, 0.0f, 1, PC_SPACE_640);

    /* Everything so far times the curse: at 1 it nearly keeps its brightness (120 of 128), at 0 it is black. */
    pcPrimClear();
    a = ftoi(120.0f * po);
    pcPrimRect(0.0f, 0.0f, 64.0f, 32.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080, 0x80808080);
    /* MATCH: a taken as u32; without it 53 bytes differ */
    pcPrimDraw((u64)(u32)a << 32 | ALPHA_DARKEN_FIX, prim, test, 0, 0, -1.0f, -1.0f, 0, 0.0f, 1, PC_SPACE_640);
    pcPrimNoZWrite = 0;

    screenSetTargetScreen();
    shaderSetScreen(640.0f, 480.0f);
    pc2dRestoreGs();
    return tex0;
}

/* When a stage begins: lets the spots begin again, and makes the texture if there is none yet. */
// XBOX 0x00049de0 PC 0x00443a50
void effectMakeTextures(void)
{
    int i;

    if (!eileen_special_texture)
        eileen_special_texture = D3DDevice_CreateTexture2(64, 32, 1, 1, 0, D3DFMT_X8R8G8B8, D3DRTYPE_TEXTURE);
    for (i = 0; i < 4; i++) {
        ce_work.points[i].stat = SPOT_NONE;
        ce_work.points[i].r = 0.0f;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
