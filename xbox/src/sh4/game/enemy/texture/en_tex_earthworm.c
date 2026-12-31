/* sh4/game/enemy/texture/en_tex_earthworm.c: the creeping picture on the skin of the worm (the enemy MM, enemy/mm/en_mm.c). Every frame
   it is drawn again into a texture of the game's own (en_tex_made.c) from three layers: the flesh, the blood vessels ("bv") over it and
   the skin on top. Flesh and skin are eight columns each that drift sideways at speeds of their own; the vessels are a grid of 16 x 16
   points whose transparency flickers. EnemyTexEarthwormMove moves all that, EnemyTexEarthwormLoad draws it. By a
   mistake in draw_tex the vessels cannot be seen.

   A scene can have several worms, but there is only one such picture, which they all wear: the worm of MM_TYPE_SKIN (en_mm.h) moves and draws it.

   On the PS2 the drawing was one packet for its graphics chip, built once and filled in each frame. The Xbox version draws the same three layers with
   Direct3D vertex and index buffers, as the PC version does (Construct, Destruct, draw_tex). Its picture is 512 x 512 pixels, the PC's 256 x 256. */
#include "en_texture.h"
#include "xbox_d3d.h"           /* the Xbox's Direct3D, in place of the PC's <d3d8.h> */
#include "pc_d3d.h"
#include "sg_utility.h"
#include "sg_terender.h"        /* Model3TextPosParam */
#include <string.h>

#define FLESH_COLUMNS 8
#define SKIN_COLUMNS 8
#define BV_SIZE 16                              /* the vessels' grid */
#define FLESH_SPEED 0.3f                        /* the speeds the columns keep to, in pixels of their picture per 1/60 second */
#define SKIN_SPEED 0.15f
#define WORM_TEX_FILE ARC(FILE_ENEMY_MM, 1)     /* with these pictures: */
#define WORM_PICTURE_SKIN    0
#define WORM_PICTURE_VESSELS 1
#define WORM_PICTURE_FLESH   2
#define WORM_PICTURE_MOUTH   3                  /* not a layer: the model wears it as it is */
/* the numbers of the textures in the worm's model */
#define MODEL_TEX_MADE  0
#define MODEL_TEX_MOUTH 1

typedef struct EarthwormTexParameter {
    float flesh_speed[FLESH_COLUMNS];           /* 000 these two trembling at random, see sgMathNoise1f */
    float flesh_accel[FLESH_COLUMNS];           /* 020 */
    float flesh_u[FLESH_COLUMNS];               /* 040 where each column's left edge is, 0 to 1 */
    int flesh_base_u;                           /* 060 which column of the picture stands first */
    float skin_speed[SKIN_COLUMNS];             /* 064 */
    float skin_accel[SKIN_COLUMNS];             /* 084 */
    float skin_u[SKIN_COLUMNS];                 /* 0a4 */
    int skin_base_u;                            /* 0c4 */
    float bv_alpha[BV_SIZE][BV_SIZE];           /* 0c8 [v][u], 0 to 1. v goes along the columns' x, two rows for each column of the flesh */
    float bv_alpha_accel[BV_SIZE][BV_SIZE];     /* 4c8 */
} EarthwormTexParameter;                        /* 0x8c8 bytes */

/* what one frame's picture is drawn from: made by calc_tex_pos, given up after drawing */
typedef struct EarthwormTexDrawData {
    short flesh_x[FLESH_COLUMNS + 2];           /* 00 the columns' edges in pixels; one more on each side */
    short skin_x[SKIN_COLUMNS + 2];             /* 14 */
    short bv_x[BV_SIZE + 4];                    /* 28 the rows of the vessels, two more on each side */
    u8 bv_alpha[BV_SIZE + 4][BV_SIZE + 1];      /* 50 0 to 128 */
} EarthwormTexDrawData;                         /* 0x1a4 bytes */

typedef struct EarthwormTexWork {
    u8 packet[17216];                           /* 0000 the PS2's packet; not used here */
    EarthwormTexParameter parameter;            /* 4340 */
    u32 *packet_top;                            /* 4c08 where the packet began (the work, rounded up to 64 bytes); here Load only asks if it is set */
    int packet_size;                            /* 4c0c these four: not used here */
    void *flesh_pk_top;                         /* 4c10 */
    void *bv_pk_top;                            /* 4c14 */
    void *skin_pk_top;                          /* 4c18 */
    void *modeldata;                            /* 4c1c the model of the worm that was drawn last; nobody reads it */
    EarthwormTexDrawData *tmpwork;              /* 4c20 only while Load draws */
    u32 tex0;                                   /* 4c24 u64 on the PS2; nobody reads it here */
} EarthwormTexWork;                             /* 0x4c28 bytes */

/* a point of a layer, as Direct3D gets it */
typedef struct EarthwormTexVertex {
    float x, y, z, rhw;                         /* 00 in pixels of the made texture, 512 x 512 */
    D3DCOLOR color;                             /* 10 */
    float u, v;                                 /* 14 */
} EarthwormTexVertex;                           /* 0x1c bytes */

/* how many points and indices each layer has. A layer is one strip of triangles. */
static int flesh_vertices = (FLESH_COLUMNS + 2) * 2;
static int flesh_indices = (FLESH_COLUMNS + 2) * 2;
static int bv_vertices = (BV_SIZE + 3) * (BV_SIZE + 1) * 2;     /* 646: 19 rows of 17 pairs */
static int bv_indices = 700;                                    /* the same and 3 more after each row but the last, to turn round */
static int skin_vertices = (SKIN_COLUMNS + 2) * 2;
static int skin_indices = (SKIN_COLUMNS + 2) * 2;

/* The buffers; the PS2 prototype has only earthworm_tex_work. ORDER: the names decide where they lie, and the Xbox program has them in the PC's
   order; `flesh_vb` would come to another place. */
static IDirect3DIndexBuffer8 *bv_ib;
static IDirect3DVertexBuffer8 *skin_vb;
static IDirect3DVertexBuffer8 *bv_vb;
static IDirect3DIndexBuffer8 *flesh_ib;
static EarthwormTexWork *earthworm_tex_work;
static IDirect3DVertexBuffer8 *flesh_vbuffer;
static IDirect3DIndexBuffer8 *skin_ib;

static void draw_tex(void);
static void make_static_packet(void);

/* XBOX: the picture is 512 x 512 pixels here, 256 x 256 in the PC version. The buffers come straight from the library. The PC's flag
   earthworm_tex_constructed, for the reset of its Direct3D device, is absent: neither this function nor Destruct sets one, and between the
   variables of this file and their neighbors no place is left for it.
   BUG (original), without harm as far as we know: the index buffers get 28 bytes for each index, the size of a point, where 2 would do. */
// XBOX 0x000c7cf0 PC 0x004c4b80
void EnemyTexEarthwormConstruct(void)
{
    WORD *index;
    int n, i, bx, by;

    earthworm_tex_work = sfMemorySmallAlloc(sizeof(EarthwormTexWork));
    if (earthworm_tex_work) {
        earthworm_tex_work->packet_top = (u32 *)(((u32)earthworm_tex_work + 0x3f) & ~0x3f);
        make_static_packet();
        EnemyTexMadeConstruct(EN_TEX_MADE_PAGE_EARTHWORM, 512, 512, GS_PSMCT16);
        D3DDevice_CreateVertexBuffer(flesh_vertices * sizeof(EarthwormTexVertex), &flesh_vbuffer);
        D3DDevice_CreateVertexBuffer(bv_vertices * sizeof(EarthwormTexVertex), &bv_vb);
        D3DDevice_CreateVertexBuffer(skin_vertices * sizeof(EarthwormTexVertex), &skin_vb);
        D3DDevice_CreateIndexBuffer(flesh_indices * sizeof(EarthwormTexVertex), &flesh_ib);
        D3DDevice_CreateIndexBuffer(bv_indices * sizeof(EarthwormTexVertex), &bv_ib);
        D3DDevice_CreateIndexBuffer(skin_indices * sizeof(EarthwormTexVertex), &skin_ib);
        /* flesh and skin: every point once, in their order */
        index = XB_INDEX_DATA(flesh_ib);
        n = 0;
        i = 0;
        for (bx = -1; bx <= FLESH_COLUMNS; bx++) {
            index[n++] = i++;
            index[n++] = i++;
        }
        index = XB_INDEX_DATA(skin_ib);
        n = 0;
        i = 0;
        for (bx = -1; bx <= SKIN_COLUMNS; bx++) {
            index[n++] = i++;
            index[n++] = i++;
        }
        index = XB_INDEX_DATA(bv_ib);
        /* the vessels: row after row; three indices more join a row's end to the next row's start without a visible triangle */
        n = 0;
        i = 0;
        for (by = -2; by <= BV_SIZE; by++) {
            for (bx = 0; bx <= BV_SIZE; bx++) {
                index[n++] = i++;
                index[n++] = i++;
                if (bx == BV_SIZE && by < BV_SIZE) {
                    index[n++] = i - 1;
                    index[n++] = i - 1;
                    index[n++] = i;
                }
            }
        }
    }
}

/* XBOX: the six buffers are released whether they exist or not, and their pointers stay as they are. */
// XBOX 0x000c7f00 PC 0x004c1fd0
void EnemyTexEarthwormDestruct(void)
{
    if (earthworm_tex_work) {
        sfMemorySmallFree(earthworm_tex_work);
        earthworm_tex_work = 0;
        EnemyTexMadeDestruct(EN_TEX_MADE_PAGE_EARTHWORM);
    }
    D3DResource_Release(flesh_vbuffer);
    D3DResource_Release(bv_vb);
    D3DResource_Release(skin_vb);
    D3DResource_Release(flesh_ib);
    D3DResource_Release(bv_ib);
    D3DResource_Release(skin_ib);
}

// XBOX 0x000c6910 PC 0x004c2070
void *EnemyTexEarthwormTexData(void) { return EnemyTexDataAddress(WORM_TEX_FILE, WORM_PICTURE_FLESH); }
// XBOX 0x000c6920 PC 0x004c2080
void *EnemyTexEarthwormClutData(void) { return EnemyTexClutDataAddress(WORM_TEX_FILE, WORM_PICTURE_FLESH); }
// XBOX 0x000c6930 PC 0x004c2090
void *EnemyTexEarthworm2TexData(void) { return EnemyTexDataAddress(WORM_TEX_FILE, WORM_PICTURE_SKIN); }
// XBOX 0x000c6940 PC 0x004c20a0
void *EnemyTexEarthworm2ClutData(void) { return EnemyTexClutDataAddress(WORM_TEX_FILE, WORM_PICTURE_SKIN); }
// XBOX 0x000c6950 PC 0x004c20b0
void *EnemyTexEarthworm3TexData(void) { return EnemyTexDataAddress(WORM_TEX_FILE, WORM_PICTURE_VESSELS); }
// XBOX 0x000c6960 PC 0x004c20c0
void *EnemyTexEarthworm3ClutData(void) { return EnemyTexClutDataAddress(WORM_TEX_FILE, WORM_PICTURE_VESSELS); }
// XBOX 0x000c6970 PC 0x004c20d0
void *EnemyTexEarthworm4TexData(void) { return EnemyTexDataAddress(WORM_TEX_FILE, WORM_PICTURE_MOUTH); }
// XBOX 0x000c6980 PC 0x004c20e0
void *EnemyTexEarthworm4ClutData(void) { return EnemyTexClutDataAddress(WORM_TEX_FILE, WORM_PICTURE_MOUTH); }

/* The worm's model asks for its textures here. */
// XBOX 0x000c6990 PC 0x004c20f0
static void texture_load(sgTEModelTexReg *param_, int texture_no, int clut_no, float *crop)
{
    Model3TextPosParam *param = (Model3TextPosParam *)param_;

    switch (texture_no) {
    case MODEL_TEX_MADE:
        param->tex0 = EnemyTexMadeTEX0(EN_TEX_MADE_PAGE_EARTHWORM);
        param->clamp = 0;
        param->clut = 0;
        param->texture = EnemyTexMadePcTexture(EN_TEX_MADE_PAGE_EARTHWORM);
        break;
    case MODEL_TEX_MOUTH:
        EnemyTexLoad(EN_TEX_ID_EARTHWORM4);
        param->tex0 = EnemyTexTEX0(EN_TEX_ID_EARTHWORM4);
        param->clamp = 5;
        param->clut = EnemyTexPcClutTexture(EN_TEX_ID_EARTHWORM4);
        param->texture = EnemyTexPcTexture(EN_TEX_ID_EARTHWORM4);
        break;
    }
}

// XBOX 0x000c6a10 PC 0x004c2170
void EnemyTexEarthwormSetModelData(void *model)
{
    if (earthworm_tex_work) {
        earthworm_tex_work->modeldata = model;
        sgTEModelSetTextureLoadFunction(model, texture_load);
    }
}

/* The PS2 moved the numbers into its fast memory (the "scratchpad") and back. Here they are only copied. */
static void send_from_spr(void *sadr, void *madr, unsigned int size) { memcpy(madr, sadr, size); }

// XBOX 0x000c6a40 PC 0x004c21a0
void EnemyTexEarthwormReset(void)
{
    EarthwormTexParameter *pp;
    int u, v;

    if (!earthworm_tex_work) return;
    pp = &earthworm_tex_work->parameter;
    SyncDCache(pp, (char *)pp + sizeof(EarthwormTexParameter) - 1);
    for (u = 0; u < FLESH_COLUMNS; u++) {
        pp->flesh_u[u] = 0.125f * itof(u);
        pp->flesh_speed[u] = FLESH_SPEED;
        pp->flesh_accel[u] = 0.0f;
    }
    pp->flesh_base_u = 0;
    for (u = 0; u < SKIN_COLUMNS; u++) {
        pp->skin_u[u] = 0.125f * itof(u);
        pp->skin_speed[u] = SKIN_SPEED;
        pp->skin_accel[u] = 0.0f;
    }
    pp->skin_base_u = 0;
    for (v = 0; v < BV_SIZE; v++) {
        for (u = 0; u < BV_SIZE; u++) {
            pp->bv_alpha[v][u] = 1.0f;
            pp->bv_alpha_accel[v][u] = 0.0f;
        }
    }
}

/* Moves the columns and lets the vessels flicker, once a frame. It works on a copy, as the PS2 did. */
// XBOX 0x000c6b60 PC 0x004c2260
void EnemyTexEarthwormMove(void)
{
    EarthwormTexParameter *pp;
    void *tmp_buff;
    int u, v, ut;
    float dt, s, t, a, r;
    float ab[2], acb[2];
    float *tmp_buff2, *bu, *bu_p, *bu_n;
    int v0, v1;
    float d;

    if (!earthworm_tex_work) return;
    dt = EnemySecondPerFrame() * 60.0f;
    tmp_buff = sgMalloc(0, sizeof(EarthwormTexParameter));
    pp = &earthworm_tex_work->parameter;
    SyncDCache(pp, (char *)pp + sizeof(EarthwormTexParameter) - 1);
    /* STAND-IN, as in the PC source (docs/stand-ins.md): the prototype has send_to_spr(pp, tmp_buff, ...) here, the twin of send_from_spr below. With
       that this function comes out 11 bytes shorter than in the Xbox program too */
    memcpy(tmp_buff, pp, sizeof(EarthwormTexParameter));
    pp = tmp_buff;

    /* the flesh: every column at its own, changing speed, but never nearer than 1/16 to its neighbors */
    r = EnemyTexWidthFr(EN_TEX_ID_EARTHWORM);
    for (u = 0; u < FLESH_COLUMNS; u++) {
        sgMathNoise1f(&pp->flesh_speed[u], &pp->flesh_accel[u], FLESH_SPEED, 0.2f, 0.1f, 0.05f, 0.95f);
        if (pp->flesh_speed[u] < FLESH_SPEED - 0.5f) {
            pp->flesh_speed[u] = FLESH_SPEED - 0.5f;
            pp->flesh_accel[u] = 0.0f;
        } else if (pp->flesh_speed[u] > FLESH_SPEED + 0.5f) {
            pp->flesh_speed[u] = FLESH_SPEED + 0.5f;
            pp->flesh_accel[u] = 0.0f;
        }
        s = r * pp->flesh_speed[u] * dt;
        pp->flesh_u[u] += s;
        ut = (u + FLESH_COLUMNS - 1) % FLESH_COLUMNS;
        s = pp->flesh_u[ut] + 0.0625f;
        if (u == 0) s -= 1.0f;
        if (s > pp->flesh_u[u]) pp->flesh_u[u] = s;
        ut = (u + 1) % FLESH_COLUMNS;
        s = pp->flesh_u[ut] - 0.0625f;
        if (u == FLESH_COLUMNS - 1) s += 1.0f;
        if (s < pp->flesh_u[u]) pp->flesh_u[u] = s;
    }
    if (pp->flesh_u[0] < 0.0f) {
        /* the first column left the picture on the left: it becomes the last, and the vessels move along by two rows */
        t = pp->flesh_u[0];
        s = pp->flesh_speed[0];
        a = pp->flesh_accel[0];
        for (u = 0; u < FLESH_COLUMNS - 1; u++) {
            pp->flesh_u[u] = pp->flesh_u[u + 1];
            pp->flesh_speed[u] = pp->flesh_speed[u + 1];
            pp->flesh_accel[u] = pp->flesh_accel[u + 1];
        }
        pp->flesh_u[FLESH_COLUMNS - 1] = t + 1.0f;
        pp->flesh_speed[FLESH_COLUMNS - 1] = s;
        pp->flesh_accel[FLESH_COLUMNS - 1] = a;
        pp->flesh_base_u = (pp->flesh_base_u + 1) % FLESH_COLUMNS;
        for (u = 0; u < BV_SIZE; u++) {
            for (v = 0; v < 2; v++) {
                ab[v] = pp->bv_alpha[v][u];
                acb[v] = pp->bv_alpha_accel[v][u];
            }
            for (v = 0; v < BV_SIZE - 2; v++) {
                pp->bv_alpha[v][u] = pp->bv_alpha[v + 2][u];
                pp->bv_alpha_accel[v][u] = pp->bv_alpha_accel[v + 2][u];
            }
            for (v = 0; v < 2; v++) {
                pp->bv_alpha[BV_SIZE - 2 + v][u] = ab[v];
                pp->bv_alpha_accel[BV_SIZE - 2 + v][u] = acb[v];
            }
        }
    } else if (pp->flesh_u[FLESH_COLUMNS - 1] >= 1.0f) {
        /* the last one left it on the right */
        t = pp->flesh_u[FLESH_COLUMNS - 1];
        s = pp->flesh_speed[FLESH_COLUMNS - 1];
        a = pp->flesh_accel[FLESH_COLUMNS - 1];
        for (u = FLESH_COLUMNS - 1; u > 0; u--) {
            pp->flesh_u[u] = pp->flesh_u[u - 1];
            pp->flesh_speed[u] = pp->flesh_speed[u - 1];
            pp->flesh_accel[u] = pp->flesh_accel[u - 1];
        }
        pp->flesh_u[0] = t - 1.0f;
        pp->flesh_speed[0] = s;
        pp->flesh_accel[0] = a;
        pp->flesh_base_u = (pp->flesh_base_u + FLESH_COLUMNS - 1) % FLESH_COLUMNS;
        for (u = 0; u < BV_SIZE; u++) {
            for (v = 0; v < 2; v++) {
                ab[v] = pp->bv_alpha[BV_SIZE - 2 + v][u];
                acb[v] = pp->bv_alpha_accel[BV_SIZE - 2 + v][u];
            }
            for (v = BV_SIZE - 1; v >= 2; v--) {
                pp->bv_alpha[v][u] = pp->bv_alpha[v - 2][u];
                pp->bv_alpha_accel[v][u] = pp->bv_alpha_accel[v - 2][u];
            }
            for (v = 0; v < 2; v++) {
                pp->bv_alpha[v][u] = ab[v];
                pp->bv_alpha_accel[v][u] = acb[v];
            }
        }
    }

    /* The skin: the same without the vessels. Its picture is half as wide as the flesh's, so on average the two drift equally fast. */
    r = EnemyTexWidthFr(EN_TEX_ID_EARTHWORM2);
    for (u = 0; u < SKIN_COLUMNS; u++) {
        sgMathNoise1f(&pp->skin_speed[u], &pp->skin_accel[u], SKIN_SPEED, 0.1f, 0.1f, 0.05f, 0.95f);
        if (pp->skin_speed[u] < SKIN_SPEED - 0.2f) {
            pp->skin_speed[u] = SKIN_SPEED - 0.2f;
            pp->skin_accel[u] = 0.0f;
        } else if (pp->skin_speed[u] > SKIN_SPEED + 0.2f) {
            pp->skin_speed[u] = SKIN_SPEED + 0.2f;
            pp->skin_accel[u] = 0.0f;
        }
        s = pp->skin_speed[u] * r * dt;
        pp->skin_u[u] += s;
        ut = (u + SKIN_COLUMNS - 1) % SKIN_COLUMNS;
        s = pp->skin_u[ut] + 0.0625f;
        if (u == 0) s -= 1.0f;
        if (s > pp->skin_u[u]) pp->skin_u[u] = s;
        ut = (u + 1) % SKIN_COLUMNS;
        s = pp->skin_u[ut] - 0.0625f;
        if (u == SKIN_COLUMNS - 1) s += 1.0f;
        if (s < pp->skin_u[u]) pp->skin_u[u] = s;
    }
    if (pp->skin_u[0] < 0.0f) {
        t = pp->skin_u[0];
        s = pp->skin_speed[0];
        a = pp->skin_accel[0];
        for (u = 0; u < SKIN_COLUMNS - 1; u++) {
            pp->skin_u[u] = pp->skin_u[u + 1];
            pp->skin_speed[u] = pp->skin_speed[u + 1];
            pp->skin_accel[u] = pp->skin_accel[u + 1];
        }
        pp->skin_u[SKIN_COLUMNS - 1] = t + 1.0f;
        pp->skin_speed[SKIN_COLUMNS - 1] = s;
        pp->skin_accel[SKIN_COLUMNS - 1] = a;
        pp->skin_base_u = (pp->skin_base_u + 1) % SKIN_COLUMNS;
    } else if (pp->skin_u[SKIN_COLUMNS - 1] >= 1.0f) {
        t = pp->skin_u[SKIN_COLUMNS - 1];
        s = pp->skin_speed[SKIN_COLUMNS - 1];
        a = pp->skin_accel[SKIN_COLUMNS - 1];
        for (u = SKIN_COLUMNS - 1; u > 0; u--) {
            pp->skin_u[u] = pp->skin_u[u - 1];
            pp->skin_speed[u] = pp->skin_speed[u - 1];
            pp->skin_accel[u] = pp->skin_accel[u - 1];
        }
        pp->skin_u[0] = t - 1.0f;
        pp->skin_speed[0] = s;
        pp->skin_accel[0] = a;
        pp->skin_base_u = (pp->skin_base_u + SKIN_COLUMNS - 1) % SKIN_COLUMNS;
    }

    /* the vessels: each point's transparency flickers by itself ... */
    for (v = 0; v < BV_SIZE; v++) {
        for (u = 0; u < BV_SIZE; u++) {
            sgMathNoise1f(&pp->bv_alpha[v][u], &pp->bv_alpha_accel[v][u], 0.0f, 0.3f, 0.01f, 0.001f, 0.99f);
            if (pp->bv_alpha_accel[v][u] > 0.0f) pp->bv_alpha[v][u] += pp->bv_alpha_accel[v][u];
            if (pp->bv_alpha[v][u] < 0.0f) {
                pp->bv_alpha[v][u] = 0.0f;
            } else if (pp->bv_alpha[v][u] > 1.0f) {
                pp->bv_alpha[v][u] = 1.0f;
                if (pp->bv_alpha_accel[v][u] > 0.0f) pp->bv_alpha_accel[v][u] *= 0.5f;
            }
        }
    }
    /* ... and is then evened out with its four neighbors; the grid is closed in both directions */
    tmp_buff2 = sgMalloc(0, sizeof(float) * BV_SIZE * BV_SIZE * 2);
    sgQcopy(tmp_buff2, pp->bv_alpha, sizeof(float) * BV_SIZE * BV_SIZE * 2);
    bu = tmp_buff2 + BV_SIZE * (BV_SIZE - 1);
    bu_n = tmp_buff2;
    for (v = 0; v < BV_SIZE; v++) {
        bu_p = bu;
        bu = bu_n;
        bu_n = tmp_buff2 + (v + 1) % BV_SIZE * BV_SIZE;
        for (u = 0; u < BV_SIZE; u++) {
            v0 = (u + BV_SIZE - 1) % BV_SIZE;
            v1 = (u + 1) % BV_SIZE;
            d = 4.0f * bu[u];
            d += bu_p[u];
            d += bu_n[u];
            d += bu[v0];
            d += bu[v1];
            pp->bv_alpha[v][u] = 0.125f * d;
            d = 4.0f * bu[u + BV_SIZE * BV_SIZE];
            d += bu_p[u + BV_SIZE * BV_SIZE];
            d += bu_n[u + BV_SIZE * BV_SIZE];
            d += bu[v0 + BV_SIZE * BV_SIZE];
            d += bu[v1 + BV_SIZE * BV_SIZE];
            pp->bv_alpha_accel[v][u] = 0.125f * d;
        }
    }
    sgFree(0, tmp_buff2);
    send_from_spr(pp, &earthworm_tex_work->parameter, sizeof(EarthwormTexParameter));
    sgFree(0, tmp_buff);
}

/* where this frame's columns and rows lie in the made texture, and how transparent the vessels' points are */
// XBOX 0x000c7a80 PC 0x004c2ea0
static void calc_tex_pos(void)
{
    EarthwormTexParameter *pp;
    EarthwormTexDrawData *pd;
    int u, v, ut, a;
    float utf, utn, x;

    pp = &earthworm_tex_work->parameter;
    pd = sgMalloc(0, sizeof(EarthwormTexDrawData));
    earthworm_tex_work->tmpwork = pd;
    for (u = 0; u < FLESH_COLUMNS + 2; u++) {
        ut = (u + FLESH_COLUMNS - 1) % FLESH_COLUMNS;
        pd->flesh_x[u] = ftoi(pp->flesh_u[ut] * 512.0f);
    }
    pd->flesh_x[0] -= 512;
    pd->flesh_x[FLESH_COLUMNS + 1] += 512;
    for (u = 0; u < SKIN_COLUMNS + 2; u++) {
        ut = (u + SKIN_COLUMNS - 1) % SKIN_COLUMNS;
        pd->skin_x[u] = ftoi(pp->skin_u[ut] * 512.0f);
    }
    pd->skin_x[0] -= 512;
    pd->skin_x[SKIN_COLUMNS + 1] += 512;
    for (v = 0; v < BV_SIZE + 4; v++) {
        ut = (v + BV_SIZE - 2) % BV_SIZE;
        for (u = 0; u < BV_SIZE; u++) {
            a = ftoi(pp->bv_alpha[ut][u] * 128.0f);
            pd->bv_alpha[v][u] = a < 0 ? 0 : a > 255 ? 255 : a;
        }
        pd->bv_alpha[v][BV_SIZE] = pd->bv_alpha[v][0];
        /* every second row of the vessels lies on the edge of a column of the flesh, the one after it halfway to the next */
        utf = itof(v - 2) * 0.5f;
        ut = ftoi(utf);
        utf -= itof(ut);
        x = pp->flesh_u[(ut + FLESH_COLUMNS) % FLESH_COLUMNS];
        if (ut < 0) x -= 1.0f;
        else if (ut >= FLESH_COLUMNS) x += 1.0f;
        utn = x * (1.0f - utf);
        ut++;
        x = pp->flesh_u[(ut + FLESH_COLUMNS) % FLESH_COLUMNS];
        if (ut < 0) x -= 1.0f;
        else if (ut >= FLESH_COLUMNS) x += 1.0f;
        utn += x * utf;
        pd->bv_x[v] = ftoi(utn * 512.0f);
    }
}

static void post_draw(void)
{
    sgFree(0, earthworm_tex_work->tmpwork);
    earthworm_tex_work->tmpwork = 0;
}

/* draws this frame's picture into the made texture */
// XBOX 0x000c84f0 PC 0x004c4f00
void EnemyTexEarthwormLoad(void)
{
    if (!earthworm_tex_work || !earthworm_tex_work->packet_top) return;
    EnemyTexMadePrepare(EN_TEX_MADE_PAGE_EARTHWORM);
    EnemyTexLoad(EN_TEX_ID_EARTHWORM);
    EnemyTexLoad(EN_TEX_ID_EARTHWORM2);
    EnemyTexLoad(EN_TEX_ID_EARTHWORM3);
    calc_tex_pos();
    EnemyTexWait();
    draw_tex();
    post_draw();
    EnemyTexMadeFinish(EN_TEX_MADE_PAGE_EARTHWORM);
    earthworm_tex_work->tex0 = EnemyTexMadeTEX0(EN_TEX_MADE_PAGE_EARTHWORM);
}

/* Built the PS2's packet; empty here, as on the PC. MATCH: that Construct calls it decides where Construct lies. */
static void make_static_packet(void)
{
}

/* The three layers, each a strip of triangles over the made texture (512 x 512 pixels), drawn one over the other.
   Flesh and skin: a pair of points, top and bottom, at each column's edge; the picture's column `base_u` stands first.
   Vessels: 19 rows of 17 pairs; every point has its own transparency. */
// XBOX 0x000c7f70 PC 0x004c30c0
static void draw_tex(void)
{
    EarthwormTexParameter *pp;
    EarthwormTexDrawData *pd;
    EarthwormTexVertex *dadr;
    int bx, by, bu, x, y, n;
    float s, t, fbu;
    void *texture, *clut;

    pp = &earthworm_tex_work->parameter;
    pd = earthworm_tex_work->tmpwork;

    dadr = (EarthwormTexVertex *)D3DVertexBuffer_Lock2(flesh_vbuffer, 0);
    bu = pp->flesh_base_u;
    n = 0;
    for (bx = -1; bx <= FLESH_COLUMNS; bx++) {
        x = pd->flesh_x[bx + 1];
        s = itof(bx + bu) * 0.125f;
        dadr[n].color = 0xffffffff;
        dadr[n].u = s;
        dadr[n].v = 0.0f;
        dadr[n].x = (float)x;
        dadr[n].y = 0.0f;
        dadr[n].z = 0.0f;
        dadr[n].rhw = 1.0f;
        n++;
        dadr[n].color = 0xffffffff;
        dadr[n].u = s;
        dadr[n].v = 1.0f;
        dadr[n].x = (float)x;
        dadr[n].y = 512.0f;
        dadr[n].z = 0.0f;
        dadr[n].rhw = 1.0f;
        n++;
    }

    /* BUG (original), as in the PC version, which divides by its 256: s and t count whole pictures already, as for the flesh and the skin, and here
       they are divided by 512 once more. So the layer shows only the picture's left upper corner, not even a pixel of its 256 x 256. That corner is
       transparent, as in the PC's file (enemy_mm.bin), and the vessels cannot be seen. */
    dadr = (EarthwormTexVertex *)D3DVertexBuffer_Lock2(bv_vb, 0);
    fbu = itof(pp->flesh_base_u) * 2.0f;
    n = 0;
    for (by = -2; by <= BV_SIZE; by++) {
        for (bx = 0; bx <= BV_SIZE; bx++) {
            x = pd->bv_x[by + 2];
            y = bx * 512 / 16;
            s = 0.0625f * (fbu + itof(by));
            t = 0.0625f * itof(bx);
            dadr[n].color = pd->bv_alpha[by + 2][bx] << 24 | 0xffffff;
            dadr[n].u = s / 512.0f;
            dadr[n].v = t / 512.0f;
            dadr[n].x = (float)x;
            dadr[n].y = (float)y;
            dadr[n].z = 0.0f;
            dadr[n].rhw = 1.0f;
            n++;
            x = pd->bv_x[by + 3];
            s = 0.0625f * (fbu + itof(by + 1));
            dadr[n].color = pd->bv_alpha[by + 3][bx] << 24 | 0xffffff;
            dadr[n].u = s / 512.0f;
            dadr[n].v = t / 512.0f;
            dadr[n].x = (float)x;
            dadr[n].y = (float)y;
            dadr[n].z = 0.0f;
            dadr[n].rhw = 1.0f;
            n++;
        }
    }

    /* the skin's picture is upside down */
    dadr = (EarthwormTexVertex *)D3DVertexBuffer_Lock2(skin_vb, 0);
    bu = pp->skin_base_u;
    n = 0;
    for (bx = -1; bx <= SKIN_COLUMNS; bx++) {
        x = pd->skin_x[bx + 1];
        s = itof(bx + bu) * 0.125f;
        dadr[n].color = 0xffffffff;
        dadr[n].u = s;
        dadr[n].v = 1.0f;
        dadr[n].x = (float)x;
        dadr[n].y = 0.0f;
        dadr[n].z = 0.0f;
        dadr[n].rhw = 1.0f;
        n++;
        dadr[n].color = 0xffffffff;
        dadr[n].u = s;
        dadr[n].v = 0.0f;
        dadr[n].x = (float)x;
        dadr[n].y = 512.0f;
        dadr[n].z = 0.0f;
        dadr[n].rhw = 1.0f;
        n++;
    }

    /* the flesh; the settings stay for the other two: the picture repeats and is mixed in by its transparency times the point's */
    texture = EnemyTexPcTexture(EN_TEX_ID_EARTHWORM);
    clut = EnemyTexPcClutTexture(EN_TEX_ID_EARTHWORM);
    if (texture) D3DDevice_SetTexture(0, texture);
    if (clut) D3DDevice_SetPalette(0, clut);
    SET_TSS(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    SET_TSS(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    SET_TSS(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    SET_TSS(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    SET_RS(D3DRS_ALPHABLENDENABLE, TRUE);
    SET_RS(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    SET_RS(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    SET_RS(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    SET_TSS(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    SET_TSS(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    SET_TSS(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    SET_TSS(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    SET_TSS(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    SET_TSS(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    SET_RS(D3DRS_CULLMODE, D3DCULL_NONE);
    SET_RS(D3DRS_FOGENABLE, FALSE);
    SET_RS(D3DRS_ZENABLE, FALSE);
    SET_RS(D3DRS_ZWRITEENABLE, FALSE);
    shaderSetVertex(VS_2D_RAW);
    D3DDevice_SetStreamSource(0, flesh_vbuffer, sizeof(EarthwormTexVertex));
    D3DDevice_SetIndices(flesh_ib, 0);
    D3DDevice_DrawIndexedVertices(D3DPT_TRIANGLESTRIP, flesh_indices, D3D__IndexData);

    /* the vessels */
    texture = EnemyTexPcTexture(EN_TEX_ID_EARTHWORM3);
    clut = EnemyTexPcClutTexture(EN_TEX_ID_EARTHWORM3);
    if (texture) D3DDevice_SetTexture(0, texture);
    if (clut) D3DDevice_SetPalette(0, clut);
    D3DDevice_SetStreamSource(0, bv_vb, sizeof(EarthwormTexVertex));
    D3DDevice_SetIndices(bv_ib, 0);
    D3DDevice_DrawIndexedVertices(D3DPT_TRIANGLESTRIP, bv_indices, D3D__IndexData);

    /* the skin */
    texture = EnemyTexPcTexture(EN_TEX_ID_EARTHWORM2);
    clut = EnemyTexPcClutTexture(EN_TEX_ID_EARTHWORM2);
    if (texture) D3DDevice_SetTexture(0, texture);
    if (clut) D3DDevice_SetPalette(0, clut);
    SET_TSS(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    SET_TSS(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    SET_TSS(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    SET_TSS(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    SET_TSS(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    SET_TSS(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    D3DDevice_SetStreamSource(0, skin_vb, sizeof(EarthwormTexVertex));
    D3DDevice_SetIndices(skin_ib, 0);
    D3DDevice_DrawIndexedVertices(D3DPT_TRIANGLESTRIP, skin_indices, D3D__IndexData);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
