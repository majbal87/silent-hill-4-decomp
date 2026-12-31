/* sglib/texture/EHtexture/sg_texture.c: a texture's place and size in the PS2's video memory, and the register values made from them.
   TexLog2 is inside sgTextureConstruct. Not in the program: sgTextureFRAME. */
#include "sg_texture.h"
#include <stdio.h>


/* The TEX0 register, after Sony's macro SCE_GS_SET_TEX0. The fields CSM and CSA, between CPSM and CLD, are left at 0. */
#define SET_TEX0(tbp, tbw, psm, tw, th, tcc, tfx, cbp, cpsm, cld) \
    ((u64)(tbp) | ((u64)(tbw) << 14) | ((u64)(psm) << 20) | ((u64)(tw) << 26) | ((u64)(th) << 30) | ((u64)(tcc) << 34) | \
     ((u64)(tfx) << 35) | ((u64)(cbp) << 37) | ((u64)(cpsm) << 51) | ((u64)(cld) << 61))

/* in half bytes */
// XBOX 0x00032150 PC 0x0042b2b0
static int GetPixelSize(int psm)
{
    switch (psm) {
    case GS_PSMCT32: case GS_PSMZ32: case GS_PSMT4HH: case GS_PSMT4HL: case GS_PSMT8H: return 8;
    case GS_PSMCT24: case GS_PSMZ24: return 8;
    case GS_PSMCT16: case GS_PSMCT16S: case GS_PSMZ16: case GS_PSMZ16S: return 4;
    case GS_PSMT8: return 2;
    case GS_PSMT4: return 1;
    default: printf("GetPixelSize: unknown pixel format .. %d\n", psm);
    }
    return 0;
}

/* the smallest x with 2^x >= n; n up to 1024 */
static int TexLog2(unsigned int n)
{
    int x;

    if (n > 1024 || n == 0) {
        printf("TexLog2: illigal number .. %x\n", n);
        return 10;
    }
    for (x = 10; !(n & 0x400); n <<= 1) x--;
    if (n & 0x3ff) x++;
    return x;
}

// XBOX 0x000321e0 PC 0x0042b340
void sgTextureConstruct(sgTexture *tex, int base, int psm, int w, int h)
{
    int dh;
    int dv;

    tex->base = base;
    tex->psm = psm;
    tex->data_psm = psm;
    tex->w2 = TexLog2(w);
    tex->w = 1 << tex->w2;
    if (tex->w < 64) tex->buffer_w = 64;
    else tex->buffer_w = tex->w;
    if (psm == GS_PSMT8 || psm == GS_PSMT4) {
        if (tex->buffer_w / 64 & 1) tex->buffer_w += 64;
    }
    tex->h2 = TexLog2(h);
    tex->h = h;
    dv = 64;
    if (psm == GS_PSMT4) dv = 128;
    dh = h % dv;
    if (dh) h += dv - dh;
    tex->buffer_size = (GetPixelSize(psm) * tex->buffer_w * h + 511) / 512;
}

/* only how texture and color combine; the PS2's version also takes the place and size from tex */
// XBOX 0x00032320 PC 0x0042b480
unsigned __int64 sgTextureTEX0(sgTexture *tex, int tcc, int tfx)
{
    return SET_TEX0(0, 0, 0, 0, 0, tcc, tfx, 0, 0, 0);
}

// XBOX 0x00032340 PC 0x0042b4a0
unsigned __int64 sgTextureTEX02(sgTexture *tex, int tcc, int tfx, int cbp, int cpsm, int cld)
{
    return SET_TEX0(tex->base, tex->buffer_w / 64, tex->psm, tex->w2, tex->h2, tcc, tfx, cbp, cpsm, cld);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
