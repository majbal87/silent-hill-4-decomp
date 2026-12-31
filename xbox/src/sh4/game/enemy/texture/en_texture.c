/* sh4/game/enemy/texture/en_texture.c: the list of the enemies' effect textures, and which part of one is drawn (EnemyTexParameter).

   en_packet.c, en_effect.c and the worm's skin call EnemyTexLoad with a texture's number before they draw with it; it asks the function in en_tex_data
   for the picture. EnemyTexParameterConstruct and the ...ParameterSet functions of the small files choose the part, and EnemyTexST says where its
   corners lie. */
#include "en_texture.h"
#include "gamemain.h"
#include "sys_storage.h"

typedef struct {
    int w, h;                                   /* 00 */
    float wf, hf;                               /* 08 the same */
    float wfr, hfr;                             /* 10 1 / w, 1 / h */
} EnemyTexSize;                                 /* 0x18 bytes */
typedef struct {
    u32 tex_id[EN_TEX_ID_MAX];                  /* 000 these two are only set, by EnemyTexReset; nobody reads them */
    u32 clut_id[EN_TEX_ID_MAX];                 /* 044 */
    u32 *tex0_adr[EN_TEX_ID_MAX];               /* 088 where EnemyTexLoad would write the PS2's TEX0; nobody sets one */
    EnemyTexSize tex_size[EN_TEX_ID_MAX];       /* 0cc filled when it is first asked for */
    int capture_addr;                           /* 264 these four: not used */
    int capture_size;                           /* 268 */
    int capture_free_check;                     /* 26c */
    u32 capture_tex0;                           /* 270 u64 on the PS2 */
    int allocated;                              /* 274 1: between EnemyTexConstructAll and EnemyTexDestructAll */
    void *pc_texture[EN_TEX_ID_MAX];            /* 278 the Direct3D textures ... */
    void *pc_clut_texture[EN_TEX_ID_MAX];       /* 2bc ... and their palettes; see en_texture.h for the two */
} EnemyTexWork;                                 /* 0x300 bytes */
typedef struct {
    void *(*get_texdata_func)(void);            /* 0 */
    void *(*get_clutdata_func)(void);           /* 4 0: none */
    void (*construct_func)(void);               /* 8 */
    void (*destruct_func)(void);                /* c */
} EnemyTexData;
typedef struct {                                /* the head of a picture */
    u16 w, pad_s0, h, pad_s1;                   /* 0 */
    u8 image_psm, load_psm, pad_co, version;    /* 8 */
    u32 offset_to_data;                         /* c */
} EnemyTexTextureData;

static EnemyTexData en_tex_data[EN_TEX_ID_MAX] = {
    { EnemyTexCoaltarTexData, 0, 0, 0 },
    { EnemyTexGhostStainTexData, 0, 0, 0 },
    { EnemyTexCellTexData, 0, 0, 0 },
    { EnemyTexCell2TexData, 0, 0, 0 },
    { EnemyTexMucusTexData, 0, 0, 0 },
    { EnemyTexCrushHilTexData, 0, 0, 0 },
    { EnemyTexEarthwormTexData, EnemyTexEarthwormClutData, EnemyTexEarthwormConstruct, EnemyTexEarthwormDestruct },
    { EnemyTexEarthworm2TexData, EnemyTexEarthworm2ClutData, 0, 0 },
    { EnemyTexEarthworm3TexData, EnemyTexEarthworm3ClutData, 0, 0 },
    { EnemyTexEarthworm4TexData, EnemyTexEarthworm4ClutData, 0, 0 },
    { EnemyTexBloodPoolTexData, EnemyTexBloodPoolClutData, 0, 0 },
    { EnemyTexFlame1TexData, 0, 0, 0 },
    { EnemyTexFlame2TexData, 0, 0, 0 },
    { EnemyTexToachTexData, 0, 0, 0 },
    { EnemyTexFireTexData, 0, 0, 0 },
    { EnemyTexFireLightTexData, 0, 0, 0 },
    { EnemyTexWallTexData, EnemyTexWallClutData, 0, 0 }
};
/* a packet for the PS2's graphics chip that copies the picture into a texture; nobody uses it, in the prototype either */
static unsigned long tex_cap_dma_data[12] = {
    0x70000005, 0, 0x8004, 0xe,                 /* the heads: 5 lines follow, 4 of them pairs of a value and a register */
    0, 0x50, 0, 0x51, 0, 0x52, 2, 0x53          /* BITBLTBUF, TRXPOS, TRXREG, TRXDIR: within the chip's memory */
};
static EnemyTexWork enemy_tex_work;

/* Prepares the textures that this scene can need (EnemyCheckUseTexInStage). Only the worm's has something to prepare; the others need nothing before
   EnemyTexLoad, whatever that function says about them. */
// XBOX 0x000c8a10 PC 0x004c5440
void EnemyTexConstructAll(void)
{
    int i;
    EnemyTexData *pt = en_tex_data;

    if (enemy_tex_work.allocated) return;
    enemy_tex_work.allocated = 1;
    for (i = 0; i < EN_TEX_ID_MAX; i++, pt++) {
        enemy_tex_work.pc_texture[i] = 0;
        enemy_tex_work.pc_clut_texture[i] = 0;
        if (EnemyCheckUseTexInStage(i)) {
            if (pt->construct_func) pt->construct_func();
        }
    }
}

// XBOX 0x000c8a60 PC 0x004c5490
void EnemyTexDestructAll(void)
{
    int i;

    if (!enemy_tex_work.allocated) return;
    enemy_tex_work.allocated = 0;
    for (i = 0; i < EN_TEX_ID_MAX; i++)
        if (EnemyCheckUseTexInStage(i) && en_tex_data[i].destruct_func) en_tex_data[i].destruct_func();
}

// XBOX 0x000c8ab0 PC 0x004c54e0
void EnemyTexReset(void)
{
    int i;

    for (i = 0; i < EN_TEX_ID_MAX; i++) {
        enemy_tex_work.tex_id[i] = 0xffff0000;
        enemy_tex_work.clut_id[i] = 0xffff0000;
    }
}

// XBOX 0x000c8ad0 PC 0x004c5500
void *EnemyTexDataAddress(int dataid, int index)
{
    void *adr = sfFileArcGetAddress(dataid);

    if (!adr) return 0;
    return sgTexArcGetTexture(adr, index);
}

// XBOX 0x000c8af0 PC 0x004c5520
void *EnemyTexClutDataAddress(int dataid, int index)
{
    void *adr = sfFileArcGetAddress(dataid);

    if (!adr) return 0;
    return pcTexArcClutTexture(adr, index);
}

// XBOX 0x000c8b10 PC 0x004c5540
void *EnemyTexPcTexture(EnemyTexIdentity id)
{
    return enemy_tex_work.pc_texture[id];
}

// XBOX 0x000c8b20 PC 0x004c5550
void *EnemyTexPcClutTexture(EnemyTexIdentity id)
{
    return enemy_tex_work.pc_clut_texture[id];
}

// XBOX 0x000c8ed0 PC 0x004c5850
void EnemyTexLoad(EnemyTexIdentity id)
{
    EnemyTexData *pt = &en_tex_data[id];

    enemy_tex_work.pc_texture[id] = pcTexDataTexture(pt->get_texdata_func());
    if (pt->get_clutdata_func) enemy_tex_work.pc_clut_texture[id] = pt->get_clutdata_func();
    if (enemy_tex_work.tex0_adr[id]) *enemy_tex_work.tex0_adr[id] = EnemyTexTEX0(id);
}

u32 EnemyTexTEX0(EnemyTexIdentity id) { return 0; }

// XBOX 0x000c8b30 PC 0x004c5560
void EnemyTexWait(void)
{
    sgTexManageSync();
}

// XBOX 0x000c8b40 PC 0x004c5570
static void get_tex_size(EnemyTexIdentity id)
{
    EnemyTexSize *p = &enemy_tex_work.tex_size[id];
    EnemyTexData *pt = &en_tex_data[id];
    EnemyTexTextureData *td = (EnemyTexTextureData *)pt->get_texdata_func();

    p->w = td->w;
    p->h = td->h;
    p->wf = itof(td->w);
    p->hf = itof(td->h);
    p->wfr = 1.0f / p->wf;
    p->hfr = 1.0f / p->hf;
}

static __inline EnemyTexSize *tex_size(EnemyTexIdentity id)
{
    EnemyTexSize *p = &enemy_tex_work.tex_size[id];

    if (p->h == 0) get_tex_size(id);
    return p;
}

// XBOX 0x000c8bd0 PC 0x004c55d0
float EnemyTexWidthFr(EnemyTexIdentity id)
{
    return tex_size(id)->wfr;
}

static float EnemyTexHeightFr(EnemyTexIdentity id)
{
    return tex_size(id)->hfr;
}

// XBOX 0x000c8c00 PC 0x004c5600
void EnemyTexParameterConstruct(EnemyTexParameter *tex, EnemyTexIdentity id)
{
    tex->texid = id;
    tex->st[0].S = 0.0f;
    tex->st[0].T = 0.0f;
    tex->st[1].S = 1.0f;
    tex->st[1].T = 1.0f;
    tex->clamp = 5;                             /* outside of the picture its edge goes on. Nobody reads clamp */
    tex->rotate = 0;
}

// XBOX 0x000c8c40 PC 0x004c5630
void EnemyTexParameterRotate(EnemyTexParameter *tex, EnemyTexRotate rot)
{
    tex->rotate = tex->rotate & 0xc | rot;
}

/* the part from u0, v0 to u1, v1, in pixels. If u1 is less than u0 it is drawn the other way round */
// XBOX 0x000c8c60 PC 0x004c5650
void EnemyTexParameterSetSTAndRegionClampByUV(EnemyTexParameter *tex, int u0, int v0, int u1, int v1)
{
    float rw, rh;
    int t;

    rw = EnemyTexWidthFr(tex->texid);
    rh = EnemyTexHeightFr(tex->texid);
    tex->st[0].S = itof(u0) * rw;
    tex->st[0].T = itof(v0) * rh;
    tex->st[1].S = itof(u1) * rw;
    tex->st[1].T = itof(v1) * rh;
    if (u0 > u1) {
        t = u0;
        u0 = u1;
        u1 = t;
    }
    if (v0 > v1) {
        t = v0;
        v0 = v1;
        v1 = t;
    }
    /* the PS2's CLAMP register: outside of the part its edge goes on. The upper half is lost here */
    tex->clamp = (u32)((u64)2 | (u64)2 << 2 | (u64)u0 << 4 | (u64)(u1 - 1) << 14 | (u64)v0 << 24 | (u64)(v1 - 1) << 34);
}

// XBOX 0x000c8d70 PC 0x004c5710
void EnemyTexParameterSetSTAndRegionClampByRect(EnemyTexParameter *tex, EnemyTexRectangle *rect)
{
    EnemyTexParameterSetSTAndRegionClampByUV(tex, rect->u, rect->v, rect->u + rect->w, rect->v + rect->h);
}

/* The corners are counted around the part, from the left upper one: 0, 1 right above, 2 right below, 3 left below. num begins as such a count, turned
   by the lowest two bits of rotate; then it becomes one bit for "right" (1) and one for "below" (2), and the next two bits of rotate (EnemyTexReverse)
   swap sides. */
// XBOX 0x000c8da0 PC 0x004c5740
void EnemyTexST(EnemyTexParameter *tex, int num, float q, float *s, float *t)
{
    if (num < 0) {
        *s = (tex->st[0].S + tex->st[1].S) * 0.5f;
        *t = (tex->st[0].T + tex->st[1].T) * 0.5f;
        return;
    }
    num += tex->rotate & 3;
    if (num & 2) num ^= 1;
    num ^= tex->rotate >> 2;
    *s = num & 1 ? tex->st[1].S : tex->st[0].S;
    *t = num & 2 ? tex->st[1].T : tex->st[0].T;
}

/* The same for any point: *s and *t come as 0 to 1 within the part.
   BUG (original), without effect: right only for EN_TEX_ROT_NORMAL, LEFT90 and RIGHT90. REVERSE and the kinds of EnemyTexReverse turn by 90
   degrees too. Nobody uses those: en_tex_cell.c is the only one that turns a picture, with RIGHT90. */
// XBOX 0x000c8e40 PC 0x004c57c0
void EnemyTexSTMiddle(EnemyTexParameter *tex, float *s, float *t, float q)
{
    int num;
    float s0, t0, s1, t1;
    float ss, tt;

    num = tex->rotate & 3;
    if (num & 2) num ^= 1;
    num ^= tex->rotate >> 2;
    ss = *s;
    tt = *t;
    if (num & 2) {
        ss = *t;
        tt = 1.0f - *s;
    }
    if (num & 1) {
        tt = *s;
        ss = 1.0f - *t;
    }
    s0 = tex->st[0].S;
    t0 = tex->st[0].T;
    s1 = tex->st[1].S;
    t1 = tex->st[1].T;
    *s = s0 + (s1 - s0) * ss;
    *t = t0 + (t1 - t0) * tt;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
