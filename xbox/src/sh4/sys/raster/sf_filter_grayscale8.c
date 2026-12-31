/* sh4/sys/raster/sf_filter_grayscale8.c: the picture without its colors, by a color table (sfFilterGrayscale and sfFilterSepia in sf_filter.c).
   XBOX: on the PC the function is empty. */
#include "sf_filter.h"
#include "sf_2d.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"

/* Every pixel of the picture becomes the table's color for its brightness; the processor does that, pixel by pixel.
   clut: 256 colors; depth: how much of the result is seen, 0..128
   BUG (original): the tables have red in the lowest byte, as the PS2 has, but the texture has blue there. No difference for gray; the brown of
   sf_filter_sepiaclut must come out blue, as the code reads. It was not looked at in the running game.
   MATCH: two pointers to the same pixels, set in the loop's first part. The order of the sum depends on how many variables stand before iml. The
   names iml and ims are the prototype's. */
// XBOX 0x00162f50
void sfFilterGrayscaleLow8(u32 *clut, int depth)
{
    static D3DLOCKED_RECT locked;
    float w, h;
    IDirect3DTexture8 *tex;
    u32 *ims;
    u8 *iml;
    int i;

    screenGetSize(0, &w, &h);
    sfFilterNormalize();
    tex = screenGetTargetTexture(0);
    D3DTexture_LockRect(tex, 0, &locked, NULL, 0);
    for (i = 0, ims = locked.pBits, iml = locked.pBits; i < w * h; iml += 4, ims++, i++) {
        *ims = clut[(u8)(iml[2] + iml[1] + iml[0])];
    }
    sfFilterTexTrans8(depth);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
