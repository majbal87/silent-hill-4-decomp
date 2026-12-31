/* sglib/renderer/TErender/specularmapping.c: the picture of a highlight, 32 by 32 pixels: a round spot, bright in the middle. The model
   drawing code looks it up with the surface's direction to light shiny parts. */
#include "sg_terender.h"
#include "xbox_d3d_sg.h"
#include <math.h>

IDirect3DTexture8 *specular_texture = 0;          /* the PS2 has the pixels themselves, `texture` */

/* The picture of the highlight: a byte of brightness for each pixel. The Xbox, like the PS2, works it out here and then has it copied into
   specular_texture (the PC writes four bytes a pixel straight into its texture and leaves these 1,024 bytes unused). */
static unsigned char texture[32][32];

// XBOX 0x00031820 PC 0x0042a8b0
static void SpecularMappingMakeTexture(void)
{
    static int initialized = 0;
    D3DLOCKED_RECT locked;
    unsigned char *p;
    int w;
    int h;
    float dy;
    float dy2;
    float dx;
    float dz2;
    float dz;
    int i;

    if (initialized) return;
    initialized = 1;
    specular_texture = D3DDevice_CreateTexture2(32, 32, 1, 1, 0x200, 0, 3);
    D3DTexture_LockRect(specular_texture, 0, &locked, NULL, 0);
    p = texture[0];
    for (h = 0; h < 32; h++) {
        dy = (float)h / 16.0f - 1.0f;
        dy2 = dy * dy;
        for (w = 0; w < locked.Pitch; w++) {
            dx = (float)w / 16.0f - 1.0f;
            dz2 = ktClampFloat(1.0f - (dx * dx + dy2), 0.0f, 1.0f);
            dz = sgMathSqrtF(dz2);
            i = (int)((float)pow(dz, 8.0) * 255.0f);
            if (i > 255) i = 255;
            *p++ = i;
        }
    }
    XGSwizzleRect(texture, 0, NULL, locked.pBits, 32, 32, NULL, 1);
}

// XBOX 0x00031990 PC 0x0042aa40
void SpecularMappingInit(void) { SpecularMappingMakeTexture(); }

/* the PS2 gives the texture's place in video memory here; the PC and the Xbox give 0 */
// XBOX 0x00031810 PC 0x0042aa50
u64 SpecularMappingTEX0(void) { return 0; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
