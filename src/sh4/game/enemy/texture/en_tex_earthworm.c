/* sh4/game/enemy/texture/en_tex_earthworm.c: the creeping picture on the skin of the worm (the enemy MM, enemy/mm/en_mm.c). Every frame
   it is drawn again into a texture of the game's own (en_tex_made.c) from three layers: the flesh, the blood vessels ("bv") over it and
   the skin on top. Flesh and skin are eight columns each that drift sideways at speeds of their own; the vessels are a grid of 16 x 16
   points whose transparency flickers. EnemyTexEarthwormMove moves all that, EnemyTexEarthwormLoad draws it. In the PC version the vessels
   cannot be seen, by a mistake in draw_tex.

   A scene can have several worms, but there is only one such picture, which they all wear: the worm of MM_TYPE_SKIN (en_mm.h) moves and draws it.

   On the PS2 the drawing was one packet for its graphics chip, built once and filled in each frame. The PC version draws the same three layers with
   Direct3D vertex and index buffers: Construct, Destruct and draw_tex are the PC's own code. */
#define COBJMACROS
#include "en_texture.h"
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
    u8 packet[17216];                           /* 0000 the PS2's packet; not used on the PC */
    EarthwormTexParameter parameter;            /* 4340 */
    u32 *packet_top;                            /* 4c08 where the packet began (the work, rounded up to 64 bytes); the PC only asks if it is set */
    int packet_size;                            /* 4c0c these four: not used on the PC */
    void *flesh_pk_top;                         /* 4c10 */
    void *bv_pk_top;                            /* 4c14 */
    void *skin_pk_top;                          /* 4c18 */
    void *modeldata;                            /* 4c1c the model of the worm that was drawn last; nobody reads it */
    EarthwormTexDrawData *tmpwork;              /* 4c20 only while Load draws */
    u32 tex0;                                   /* 4c24 u64 on the PS2; nobody reads it on the PC */
} EarthwormTexWork;                             /* 0x4c28 bytes */

/* PC, a point of a layer, as Direct3D gets it */
typedef struct EarthwormTexVertex {
    float x, y, z, rhw;                         /* 00 in pixels of the made texture, 256 x 256 */
    D3DCOLOR color;                             /* 10 */
    float u, v;                                 /* 14 */
} EarthwormTexVertex;                           /* 0x1c bytes */
#define EARTHWORM_TEX_FVF (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1)

/* Not in the PS2 prototype: how many points and indices each layer has. A layer is one strip of triangles. */
static int flesh_vertices = (FLESH_COLUMNS + 2) * 2;
static int flesh_indices = (FLESH_COLUMNS + 2) * 2;
static int bv_vertices = (BV_SIZE + 3) * (BV_SIZE + 1) * 2;     /* 646: 19 rows of 17 pairs */
static int bv_indices = 700;                                    /* the same and 3 more after each row but the last, to turn round */
static int skin_vertices = (SKIN_COLUMNS + 2) * 2;
static int skin_indices = (SKIN_COLUMNS + 2) * 2;

/* All but earthworm_tex_work are the PC's. ORDER: the names decide where they lie; `flesh_vb` would come to another place. */
static IDirect3DIndexBuffer8 *bv_ib;
static IDirect3DVertexBuffer8 *skin_vb;
static IDirect3DVertexBuffer8 *bv_vb;
static IDirect3DIndexBuffer8 *flesh_ib;
static EarthwormTexWork *earthworm_tex_work;
static IDirect3DVertexBuffer8 *flesh_vbuffer;
static IDirect3DIndexBuffer8 *skin_ib;
/* 1 from Construct to Destruct. d3dReset (pc/d3d_device.c) reads it: it calls Destruct before a reset of the Direct3D device and Construct
   after it. The work is a new one then, and nobody calls EnemyTexEarthwormReset for it: the columns go on from what happens to lie in that memory. */
int earthworm_tex_constructed = 0;

static void draw_tex(void);
static void make_static_packet(void);

/* BUG (original), without harm as far as we know: the index buffers get 28 bytes for each index, the size of a point, where 2 would do, and are locked
   with the number of indices where Direct3D expects bytes, so for half of what is written. */
// PC 0x004c4b80
void EnemyTexEarthwormConstruct(void)
{
    WORD *index;
    int n, i, bx, by;

    earthworm_tex_constructed = 1;
    earthworm_tex_work = sfMemorySmallAlloc(sizeof(EarthwormTexWork));
    if (earthworm_tex_work) {
        earthworm_tex_work->packet_top = (u32 *)(((u32)earthworm_tex_work + 0x3f) & ~0x3f);
        make_static_packet();
        EnemyTexMadeConstruct(EN_TEX_MADE_PAGE_EARTHWORM, 256, 256, GS_PSMCT16);
        cacheCreateVertexBuffer(d3d_device, flesh_vertices * sizeof(EarthwormTexVertex), 0, 0, D3DPOOL_MANAGED, &flesh_vbuffer, 1);
        cacheCreateVertexBuffer(d3d_device, bv_vertices * sizeof(EarthwormTexVertex), 0, 0, D3DPOOL_MANAGED, &bv_vb, 1);
        cacheCreateVertexBuffer(d3d_device, skin_vertices * sizeof(EarthwormTexVertex), 0, 0, D3DPOOL_MANAGED, &skin_vb, 1);
        cacheCreateIndexBuffer(d3d_device, flesh_indices * sizeof(EarthwormTexVertex), 0, D3DFMT_INDEX16, D3DPOOL_MANAGED, &flesh_ib, 1);
        cacheCreateIndexBuffer(d3d_device, bv_indices * sizeof(EarthwormTexVertex), 0, D3DFMT_INDEX16, D3DPOOL_MANAGED, &bv_ib, 1);
        cacheCreateIndexBuffer(d3d_device, skin_indices * sizeof(EarthwormTexVertex), 0, D3DFMT_INDEX16, D3DPOOL_MANAGED, &skin_ib, 1);
        d3dBufferLock((IDirect3DVertexBuffer8 *)flesh_ib, 0, flesh_indices, (BYTE **)&index, 0);
        index[0] = 0; index[1] = 1; index[2] = 2; index[3] = 3; index[4] = 4;
        index[5] = 5; index[6] = 6; index[7] = 7; index[8] = 8; index[9] = 9;
        index[10] = 10; index[11] = 11; index[12] = 12; index[13] = 13; index[14] = 14;
        index[15] = 15; index[16] = 16; index[17] = 17; index[18] = 18; index[19] = 19;
        d3dBufferUnlock((IDirect3DVertexBuffer8 *)flesh_ib);
        d3dBufferLock((IDirect3DVertexBuffer8 *)skin_ib, 0, skin_indices, (BYTE **)&index, 0);
        index[0] = 0; index[1] = 1; index[2] = 2; index[3] = 3; index[4] = 4;
        index[5] = 5; index[6] = 6; index[7] = 7; index[8] = 8; index[9] = 9;
        index[10] = 10; index[11] = 11; index[12] = 12; index[13] = 13; index[14] = 14;
        index[15] = 15; index[16] = 16; index[17] = 17; index[18] = 18; index[19] = 19;
        d3dBufferUnlock((IDirect3DVertexBuffer8 *)skin_ib);
        d3dBufferLock((IDirect3DVertexBuffer8 *)bv_ib, 0, bv_indices, (BYTE **)&index, 0);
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
        d3dBufferUnlock((IDirect3DVertexBuffer8 *)bv_ib);
    }
}

// PC 0x004c1fd0
void EnemyTexEarthwormDestruct(void)
{
    if (earthworm_tex_work) {
        sfMemorySmallFree(earthworm_tex_work);
        earthworm_tex_work = 0;
        EnemyTexMadeDestruct(EN_TEX_MADE_PAGE_EARTHWORM);
    }
    cacheReleaseVertexBuffer(flesh_vbuffer);
    cacheReleaseVertexBuffer(bv_vb);
    cacheReleaseVertexBuffer(skin_vb);
    cacheReleaseIndexBuffer(flesh_ib);
    cacheReleaseIndexBuffer(bv_ib);
    cacheReleaseIndexBuffer(skin_ib);
    flesh_vbuffer = 0;
    bv_vb = 0;
    skin_vb = 0;
    flesh_ib = 0;
    bv_ib = 0;
    skin_ib = 0;
    earthworm_tex_constructed = 0;
}

// PC 0x004c2070
void *EnemyTexEarthwormTexData(void) { return EnemyTexDataAddress(WORM_TEX_FILE, WORM_PICTURE_FLESH); }
// PC 0x004c2080
void *EnemyTexEarthwormClutData(void) { return EnemyTexClutDataAddress(WORM_TEX_FILE, WORM_PICTURE_FLESH); }
// PC 0x004c2090
void *EnemyTexEarthworm2TexData(void) { return EnemyTexDataAddress(WORM_TEX_FILE, WORM_PICTURE_SKIN); }
// PC 0x004c20a0
void *EnemyTexEarthworm2ClutData(void) { return EnemyTexClutDataAddress(WORM_TEX_FILE, WORM_PICTURE_SKIN); }
// PC 0x004c20b0
void *EnemyTexEarthworm3TexData(void) { return EnemyTexDataAddress(WORM_TEX_FILE, WORM_PICTURE_VESSELS); }
// PC 0x004c20c0
void *EnemyTexEarthworm3ClutData(void) { return EnemyTexClutDataAddress(WORM_TEX_FILE, WORM_PICTURE_VESSELS); }
// PC 0x004c20d0
void *EnemyTexEarthworm4TexData(void) { return EnemyTexDataAddress(WORM_TEX_FILE, WORM_PICTURE_MOUTH); }
// PC 0x004c20e0
void *EnemyTexEarthworm4ClutData(void) { return EnemyTexClutDataAddress(WORM_TEX_FILE, WORM_PICTURE_MOUTH); }

/* The worm's model asks for its textures here. */
// PC 0x004c20f0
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

// PC 0x004c2170
void EnemyTexEarthwormSetModelData(void *model)
{
    if (earthworm_tex_work) {
        earthworm_tex_work->modeldata = model;
        sgTEModelSetTextureLoadFunction(model, texture_load);
    }
}

/* The PS2 moved the numbers into its fast memory (the "scratchpad") and back. The PC only copies. */
static void send_from_spr(void *sadr, void *madr, unsigned int size) { memcpy(madr, sadr, size); }

// PC 0x004c21a0
void EnemyTexEarthwormReset(void)
{
    EarthwormTexParameter *pp;
    int u, v;

    if (!earthworm_tex_work) return;
    pp = &earthworm_tex_work->parameter;
    SyncDCache(pp, (char *)pp + sizeof(EarthwormTexParameter) - 1);
    for (u = 0; u < FLESH_COLUMNS; u++) {
        pp->flesh_u[u] = 0.125f * u;
        pp->flesh_speed[u] = FLESH_SPEED;
        pp->flesh_accel[u] = 0.0f;
    }
    pp->flesh_base_u = 0;
    for (u = 0; u < SKIN_COLUMNS; u++) {
        pp->skin_u[u] = 0.125f * u;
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
// PC 0x004c2260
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
    memcpy(tmp_buff, pp, sizeof(EarthwormTexParameter));      /* STAND-IN */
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
// PC 0x004c2ea0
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
        pd->flesh_x[u] = ftoi(pp->flesh_u[ut] * 256.0f);
    }
    pd->flesh_x[0] -= 256;
    pd->flesh_x[FLESH_COLUMNS + 1] += 256;
    for (u = 0; u < SKIN_COLUMNS + 2; u++) {
        ut = (u + SKIN_COLUMNS - 1) % SKIN_COLUMNS;
        pd->skin_x[u] = ftoi(pp->skin_u[ut] * 256.0f);
    }
    pd->skin_x[0] -= 256;
    pd->skin_x[SKIN_COLUMNS + 1] += 256;
    for (v = 0; v < BV_SIZE + 4; v++) {
        ut = (v + BV_SIZE - 2) % BV_SIZE;
        for (u = 0; u < BV_SIZE; u++) {
            a = ftoi(pp->bv_alpha[ut][u] * 128.0f);
            pd->bv_alpha[v][u] = a < 0 ? 0 : a > 255 ? 255 : a;
        }
        pd->bv_alpha[v][BV_SIZE] = pd->bv_alpha[v][0];
        /* every second row of the vessels lies on the edge of a column of the flesh, the one after it halfway to the next */
        utf = (v - 2) * 0.5f;
        ut = ftoi(utf);
        utf -= ut;
        x = pp->flesh_u[(ut + FLESH_COLUMNS) % FLESH_COLUMNS];
        if (ut < 0) x -= 1.0f;
        else if (ut >= FLESH_COLUMNS) x += 1.0f;
        utn = x * (1.0f - utf);
        ut++;
        x = pp->flesh_u[(ut + FLESH_COLUMNS) % FLESH_COLUMNS];
        if (ut < 0) x -= 1.0f;
        else if (ut >= FLESH_COLUMNS) x += 1.0f;
        utn += x * utf;
        pd->bv_x[v] = ftoi(utn * 256.0f);
    }
}

static void post_draw(void)
{
    sgFree(0, earthworm_tex_work->tmpwork);
    earthworm_tex_work->tmpwork = 0;
}

/* draws this frame's picture into the made texture */
// PC 0x004c4f00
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

/* Built the PS2's packet; empty on the PC. MATCH: that Construct calls it decides where Construct lies. */
static void make_static_packet(void)
{
}

/* The three layers, each a strip of triangles over the made texture (256 x 256 pixels), drawn one over the other.
   Flesh and skin: a pair of points, top and bottom, at each column's edge; the picture's column `base_u` stands first.
   Vessels: 19 rows of 17 pairs; every point has its own transparency. */
// PC 0x004c30c0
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

    d3dBufferLock(flesh_vbuffer, 0, 0, (BYTE **)&dadr, 0);
    bu = pp->flesh_base_u;
    n = 0;
    for (bx = -1; bx < FLESH_COLUMNS + 1; bx++) {
        x = pd->flesh_x[bx + 1];
        s = (bx + bu) * 0.125f;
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
        dadr[n].y = 256.0f;
        dadr[n].z = 0.0f;
        dadr[n].rhw = 1.0f;
        n++;
    }
    d3dBufferUnlock(flesh_vbuffer);

    /* BUG (original), in the Xbox version too, not in the PS2 prototype: s and t count whole pictures already, and here they are divided by 256 once
       more. So the layer shows nothing but the left upper corner of the picture, two pixels wide, and that is transparent: the vessels cannot be
       seen. */
    d3dBufferLock(bv_vb, 0, 0, (BYTE **)&dadr, 0);
    fbu = 2.0f * pp->flesh_base_u;
    n = 0;
    for (by = -2; by <= BV_SIZE; by++) {
        for (bx = 0; bx <= BV_SIZE; bx++) {
            x = pd->bv_x[by + 2];
            y = bx * 256 / 16;
            t = 0.0625f * bx;
            s = 0.0625f * (fbu + by);
            dadr[n].color = pd->bv_alpha[by + 2][bx] << 24 | 0xffffff;
            dadr[n].u = s / 256.0f;
            dadr[n].v = t / 256.0f;
            dadr[n].x = (float)x;
            dadr[n].y = (float)y;
            dadr[n].z = 0.0f;
            dadr[n].rhw = 1.0f;
            n++;
            x = pd->bv_x[by + 3];
            s = 0.0625f * (fbu + (by + 1));
            dadr[n].color = pd->bv_alpha[by + 3][bx] << 24 | 0xffffff;
            dadr[n].u = s / 256.0f;
            dadr[n].v = t / 256.0f;
            dadr[n].x = (float)x;
            dadr[n].y = (float)y;
            dadr[n].z = 0.0f;
            dadr[n].rhw = 1.0f;
            n++;
        }
    }
    d3dBufferUnlock(bv_vb);

    /* the skin's picture is upside down */
    d3dBufferLock(skin_vb, 0, 0, (BYTE **)&dadr, 0);
    bu = pp->skin_base_u;
    n = 0;
    for (bx = -1; bx < SKIN_COLUMNS + 1; bx++) {
        x = pd->skin_x[bx + 1];
        s = (bx + bu) * 0.125f;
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
        dadr[n].y = 256.0f;
        dadr[n].z = 0.0f;
        dadr[n].rhw = 1.0f;
        n++;
    }
    d3dBufferUnlock(skin_vb);

    /* the flesh; the settings stay for the other two: the picture repeats and is mixed in by its transparency times the point's */
    texture = EnemyTexPcTexture(EN_TEX_ID_EARTHWORM);
    clut = EnemyTexPcClutTexture(EN_TEX_ID_EARTHWORM);
    if (texture) d3dSetTexture(d3d_device, 0, texture);
    if (clut) d3dSetTexture(d3d_device, 0, clut);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ALPHABLENDENABLE, TRUE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_BLENDOP, D3DBLENDOP_ADD);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    shaderSetPixel(PIXEL_SHADER_NONE);
    IDirect3DDevice8_SetVertexShader(d3d_device, EARTHWORM_TEX_FVF);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_FOGENABLE, FALSE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ZENABLE, FALSE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ZWRITEENABLE, FALSE);
    d3dSetStreamSource(d3d_device, 0, flesh_vbuffer, sizeof(EarthwormTexVertex));
    d3dSetIndices(d3d_device, flesh_ib, 0);
    IDirect3DDevice8_DrawIndexedPrimitive(d3d_device, D3DPT_TRIANGLESTRIP, 0, flesh_vertices, 0, flesh_indices - 2);

    /* the vessels */
    texture = EnemyTexPcTexture(EN_TEX_ID_EARTHWORM3);
    clut = EnemyTexPcClutTexture(EN_TEX_ID_EARTHWORM3);
    if (texture) d3dSetTexture(d3d_device, 0, texture);
    if (clut) d3dSetTexture(d3d_device, 0, clut);
    d3dSetStreamSource(d3d_device, 0, bv_vb, sizeof(EarthwormTexVertex));
    d3dSetIndices(d3d_device, bv_ib, 0);
    IDirect3DDevice8_DrawIndexedPrimitive(d3d_device, D3DPT_TRIANGLESTRIP, 0, bv_vertices, 0, bv_indices - 2);

    /* the skin */
    texture = EnemyTexPcTexture(EN_TEX_ID_EARTHWORM2);
    clut = EnemyTexPcClutTexture(EN_TEX_ID_EARTHWORM2);
    if (texture) d3dSetTexture(d3d_device, 0, texture);
    if (clut) d3dSetTexture(d3d_device, 0, clut);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    d3dSetStreamSource(d3d_device, 0, skin_vb, sizeof(EarthwormTexVertex));
    d3dSetIndices(d3d_device, skin_ib, 0);
    IDirect3DDevice8_DrawIndexedPrimitive(d3d_device, D3DPT_TRIANGLESTRIP, 0, skin_vertices, 0, skin_indices - 2);
    shaderSetVertex(0xffffffff);                /* changes nothing: no vertex shader has this number */
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
