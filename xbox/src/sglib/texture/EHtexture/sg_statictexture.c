/* sglib/texture/EHtexture/sg_statictexture.c: pictures and color tables that stay in video memory for good, 20 and 32 places. The
   program only prepares the lists at the start and never uses them: the prototype's other nine functions are not in it. */
#include "sg_texture.h"

/* unnamed in the prototype; the names of the types are ours */
typedef struct { sgTexture texpage; u8 dirty; } StaticTexture;                  /* 0x12 bytes; dirty: nothing has been loaded there */
typedef struct { unsigned short cbp; u8 dirty; } StaticClut;                    /* 4 bytes */
static struct {
    StaticTexture textures[20];               /* 000 */
    StaticClut cluts[32];                     /* 168 */
    unsigned short texture_start;             /* 1e8 */
    unsigned short clut_start;                /* 1ea */
    unsigned short texture_limit;             /* 1ec */
} static_vram_work;                           /* ba6928 */

static __inline void STextureClearDirty(int tno)
{
    int i;
    int base;

    static_vram_work.textures[tno].dirty = 0;
    base = static_vram_work.textures[tno].texpage.base;
    for (i = tno + 1; i < 20; i++) {
        static_vram_work.textures[i].texpage.base = base;
        static_vram_work.textures[i].dirty = 1;
    }
}

static __inline void sgStaticTextureReset(void)
{
    static_vram_work.textures[0].texpage.base = static_vram_work.texture_start;
    STextureClearDirty(0);
    static_vram_work.textures[0].dirty = 1;
}

// XBOX 0x000319a0 PC 0x0042aa60
void sgStaticTextureInit(void)
{
    static_vram_work.texture_start = 0;
    static_vram_work.texture_limit = 0;
    sgStaticTextureReset();
}

static __inline void sgStaticClutReset(void)
{
    int i;
    for (i = 0; i < 32; i++) static_vram_work.cluts[i].dirty = 1;
}

// XBOX 0x000319e0 PC 0x0042aaa0
void sgStaticClutInit(void)
{
    static_vram_work.clut_start = 0;
    sgStaticClutReset();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
