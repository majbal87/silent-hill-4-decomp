/* sglib/renderer/TErender/specularmapping.c: the picture of a highlight, 32 by 32 pixels: a round spot, bright in the middle. The model
   drawing code looks it up with the surface's direction to light shiny parts. */
#include "sg_terender.h"
#include "pc_d3d.h"
#include <math.h>

IDirect3DTexture8 *specular_texture = 0;          /* 0xf8daa0  PC; the PS2 has the pixels themselves, `texture` */

/* The PS2's picture of the highlight, 32 x 32 x 4 bytes there. The PC draws into specular_texture, but the game still has 1,024 bytes in front
   of it (f8d6a0, on a 16-byte line), where the name puts them: a byte for each pixel, most likely. No code uses it. */
static __declspec(align(16)) unsigned char texture[32][32];
static void unused_specularmapping(void) { texture[0][0] = 0; }         /* nobody calls it. A static that is mentioned nowhere gets no place */

// PC 0x0042a8b0
static void SpecularMappingMakeTexture(void)
{
    static int initialized = 0;
    D3DLOCKED_RECT locked;
    DWORD *p;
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
    cacheCreateTexture(d3d_device, 32, 32, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &specular_texture, 1);
    d3dTextureLock(specular_texture, 0, &locked, 0, D3DLOCK_NOSYSLOCK);
    p = locked.pBits;
    for (h = 0; h < 32; h++) {
        dy = 2.0f * (float)h / 32.0f - 1.0f;
        dy2 = dy * dy;
        for (w = 0; w < locked.Pitch / 4; w++) {
            dx = 2.0f * (float)w / 32.0f - 1.0f;
            dz2 = ktClampFloat(1.0f - (dx * dx + dy2), 0.0f, 1.0f);
            dz = sgMathSqrtF(dz2);
            i = (int)((float)pow(dz, 8.0) * 255.0f);
            if (i > 255) i = 255;
            *p++ = D3DCOLOR_ARGB(0xff, i, i, i);
        }
    }
    d3dTextureUnlock(specular_texture, 0);
}

// PC 0x0042aa40
void SpecularMappingInit(void) { SpecularMappingMakeTexture(); }

/* the PS2 gives the texture's place in video memory here */
// PC 0x0042aa50
u64 SpecularMappingTEX0(void) { return 0; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
