/* sh4/game/enemy/texture/en_tex_made.c: a texture that the game draws itself: the skin of the "earthworm" (en_tex_earthworm.c) */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "en_texture.h"
#include "xbox_d3d.h"           /* the Xbox's Direct3D: the calls below go to its library without a device */
#include "pc_d3d.h"
#include "sg_utility.h"

typedef struct {
    int bp;                                     /* 00 where it is in the PS2's video memory */
    int w, h;                                   /* 04 */
    int psm;                                    /* 0c */
    int size;                                   /* 10 */
    int tex_manage_id;                          /* 14 */
} EnemyTexMade;                                 /* 0x18 bytes */
typedef struct {
    EnemyTexMade tmade[EN_TEX_MADE_PAGE_MAX];   /* 00 */
    int base_x, base_y;                         /* 18 not used */
} EnemyTexMadeWork;                             /* 0x20 bytes */
static EnemyTexMadeWork enemy_tex_made_work;    /* 0xbe78d8 */
static IDirect3DTexture8 *pc_made_textures[EN_TEX_MADE_PAGE_MAX];               /* 0xbe78f8 */

// XBOX 0x000c8790 PC 0x004c51a0
void *EnemyTexMadePcTexture(EnemyTexMadePage page)
{
    return pc_made_textures[page];
}

// XBOX 0x000c87a0 PC 0x004c51b0
void EnemyTexMadeConstruct(EnemyTexMadePage page, int w, int h, int psm)
{
    EnemyTexMade *ptm = &enemy_tex_made_work.tmade[page];
    int size;

    switch (psm) {
    case GS_PSMCT32: size = w * h / 64; break;
    case GS_PSMCT16: size = w * h / 64 / 2; break;
    default: size = 0; break;
    }
    ptm->bp = 0;
    ptm->w = w;
    ptm->h = h;
    ptm->psm = psm;
    ptm->size = size;
    IDirect3DDevice8_CreateTexture(d3d_device, w, h, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, 0, &pc_made_textures[page]);    /* the Xbox has no pools */
}

// XBOX 0x000c8870 PC 0x004c5240
void EnemyTexMadeDestruct(EnemyTexMadePage page)
{
    sgQzero(&enemy_tex_made_work.tmade[page], sizeof(EnemyTexMade));
    if (pc_made_textures[page]) D3DResource_Release(pc_made_textures[page]);
}

/* From here on drawing goes into the page. XBOX: without the PC version's call of an empty function at the end, here and in Finish. */
// XBOX 0x000c88a0 PC 0x004c5270
void EnemyTexMadePrepare(EnemyTexMadePage page)
{
    IDirect3DSurface8 *surface;

    IDirect3DTexture8_GetSurfaceLevel(pc_made_textures[page], 0, &surface);
    IDirect3DDevice8_SetRenderTarget(d3d_device, surface, NULL);
    IDirect3DSurface8_Release(surface);
}

// XBOX 0x000c8820 PC 0x004c52b0
void EnemyTexMadeFinish(EnemyTexMadePage page)
{
    IDirect3DDevice8_SetRenderTarget(d3d_device, d3d_screen_target, d3d_depth);
}

// XBOX 0x000c8840 PC 0x004c52d0
u32 EnemyTexMadeTEX0(EnemyTexMadePage page)
{
    sgTexture *tex = sgTexManageTexture((void *)enemy_tex_made_work.tmade[page].tex_manage_id);

    if (!tex) return 0;
    return (u32)sgTextureTEX0(tex, TCC_ALPHA, TFX_MODULATE);     /* u64 on the PS2 */
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
