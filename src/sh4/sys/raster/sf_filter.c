/* sh4/sys/raster/sf_filter.c: the filters as the game calls them: each limits its strength and passes it on to the file that draws it.
   They are drawn at once, over what is on the screen. Contrast, Illustrate, Grayscale and Sepia do nothing on the PC: the functions they call
   are empty. */
#include "sf_filter.h"
#include "sg_texture.h"         /* ALPHA_... */
#include "sg_math.h"
#include <stdlib.h>

/* how bright sfFilterFlash is, one entry after the other; it jumps about in it */
static char flash_tbl[64] = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8,
    9, 10, 11, 12, 13, 14, 15, 16, 17, 19, 21, 23, 25, 27, 29, 31,
    32, 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 17, 15,
    16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1,
};

// PC 0x00565950
void sfFilterInit(void)
{
    sfFilterNoiseInit();
    sfFilterFocusSetType(GRADATE_NONE);
    sfFilterFocusSetLevel(0);
}

// PC 0x00565970
void sfFilterFadeBlack(int depth)
{
    if (depth > 128) depth = 128;
    sfFilterFadeColor(ALPHA_SUB, SCE_GS_SET_RGBAQ(255, 255, 255, depth, 0));
}

// PC 0x005659a0
void sfFilterFadeWhite(int depth)
{
    if (depth > 128) depth = 128;
    sfFilterFadeColor(ALPHA_ADD, SCE_GS_SET_RGBAQ(255, 255, 255, depth, 0));
}

// PC 0x005659d0
void sfFilterFadeRed(int depth)
{
    depth *= 2;
    if (depth > 128) depth = 128;
    sfFilterFadeColor(ALPHA_MIX, SCE_GS_SET_RGBAQ(255, 0, 0, depth, 0));
}

/* A white flicker. Each call goes on by 1 to 40 entries of the table, at random. */
// PC 0x00565a00
void sfFilterFlash(int depth)
{
    static int frm;
    pcBlend blend;
    int delta, d;

    if (depth >= 128) depth = 128;

    delta = rand() % 40;
    delta++;
    frm = (frm + delta) & 63;
    d = flash_tbl[frm] * depth / 128 * 2;
    if (d > 255) d = 255;                   /* never: d is at most 64 */

    blend.enable = 1;
    blend.op = 1;                           /* D3DBLENDOP_ADD: color * alpha + picture */
    blend.src = 5;                          /* D3DBLEND_SRCALPHA */
    blend.dst = 2;                          /* D3DBLEND_ONE */
    sfFilterFadeColorWithBelt(&blend, (d / 2) << 24 | 0xffffff);
}

// PC 0x00565a90
void sfFilterContrast(int depth)
{
    if (depth > 128) depth = 128;
    sfFilterContrastUp(SCE_GS_SET_RGBAQ(128, 128, 128, depth, 0));
}

// PC 0x00565ac0
void sfFilterBloodEdgeBL(int depth)
{
    depth *= 2;
    if (depth > 255) depth = 255;
    sfFilterEdgeBLLow(SCE_GS_SET_RGBAQ(128, 0, 0, depth, 0));
}

// PC 0x00565af0
void sfFilterColorEdgeBL(int r, int g, int b, int depth)
{
    depth *= 2;
    if (depth > 255) depth = 255;
    sfFilterEdgeBLLow(SCE_GS_SET_RGBAQ(r, g, b, depth, 0));
}

// PC 0x00565b50
void sfFilterIllustrate(int r, int g, int b, int depth)
{
    if (depth > 128) depth = 128;
    sfFilterIllustrateColor(SCE_GS_SET_RGBAQ(r / 2, g / 2, b / 2, 128, 0), depth);
}

// PC 0x00565bb0
void sfFilterBlur(int depth)
{
    if (depth > 128) depth = 128;
    sfFilterBlurPlus(SCE_GS_SET_RGBAQ(128, 128, 128, depth, 0));
}

// PC 0x00565be0
void sfFilterBlurBL(int size, int depth)
{
    if (size < 1) size = 1;
    else if (size > 16) size = 16;
    if (depth > 128) depth = 128;
    sfFilterMosaicPlus(size, SCE_GS_SET_RGBAQ(128, 128, 128, depth, 0), 1);
}

// PC 0x00565c30
void sfFilterSharp(int depth)
{
    if (depth > 128) depth = 128;
    sfFilterSharpLow(SCE_GS_SET_RGBAQ(128, 128, 128, depth, 0));
}

// PC 0x00565c60
void sfFilterGrayscale(int depth)
{
    if (depth > 128) depth = 128;
    sfFilterGrayscaleLow8(sf_filter_grayclut, depth);
}

// PC 0x00565c80
void sfFilterSepia(int depth)
{
    if (depth > 128) depth = 128;
    sfFilterGrayscaleLow8(sf_filter_sepiaclut, depth);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
