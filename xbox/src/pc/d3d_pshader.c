/* pc/d3d_pshader.c: makes the two pixel shaders and chooses between them. A pixel shader calculates the color and alpha of each pixel that is
   drawn. Most of the game does without one: then Direct3D's texture stages do it, set by gs_state.c and others.

   XBOX: the PC has seven, and other numbers for them (XB_PIXEL_SHADER_... in pc_d3d.h). Only the drawing of models chooses one, the second,
   for the curse on Eileen's body, and goes back to none (0x2fb20 and 0x30550, model3_vu1.c); nothing chooses the first. On the Xbox a pixel
   shader is a block of settings for the chip, not a program (D3DPIXELSHADERDEF in xbox_d3d.h). What exactly the two calculate was not worked
   out: the first uses five stages and one texture, the second three stages and two textures. pixel_shader_now is not here: shaderSetPixel does
   not note its number. */
#include "sh4.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"

static D3DPIXELSHADERDEF ps_def0 = {            /* 2697d8 */
    { 0xd830d130, 0xd8d11010, 0xdd311010, 0xd0d11010, 0xdd30d030, 0, 0, 0 },
    0x00000c00,
    0x00001c80,
    { 0, 0xffffffff, 0xffffffff, 0xffffffff, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x00000d00, 0, 0x000000d0, 0, 0x00000c00, 0, 0, 0 },
    { 0xc820c120, 0xc8c10000, 0xcd210000, 0xc0c10000, 0xcd20c020, 0, 0, 0 },
    0,
    0,
    0,
    { 0x00000d00, 0, 0x000000d0, 0, 0x00000c00, 0, 0, 0 },
    0x00011105,
    0x00000001,
    0,
    0,
    0xffff2210,
    0xffffffff,
    0x000001ff
};
static D3DPIXELSHADERDEF ps_def1 = {            /* 2698c8 */
    { 0xd8301010, 0, 0, 0, 0, 0, 0, 0 },
    0,
    0,
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x000000c0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0xc820e920, 0xccc420d4, 0, 0, 0, 0, 0 },
    0,
    0,
    0,
    { 0, 0x00000c00, 0x00000c00, 0, 0, 0, 0, 0 },
    0x00011103,
    0x00000021,
    0,
    0,
    0xffffffff,
    0xffffffff,
    0x000001ff
};

static DWORD ps_handle0 = 0;            /* 331128 */
static DWORD ps_handle1 = 0;            /* 33112c */
static int pixel_shaders_made = 0;      /* 331130 */

/* Called once, by d3dStart. */
// XBOX 0x00014230 PC 0x00404ac0
void shaderInitPixel(void)
{
    if (!pixel_shaders_made) {
        pixel_shaders_made = 1;
        IDirect3DDevice8_CreatePixelShader(d3d_device, &ps_def0, &ps_handle0);
        IDirect3DDevice8_CreatePixelShader(d3d_device, &ps_def1, &ps_handle1);
    }
}

/* no: XB_PIXEL_SHADER_...; any other number changes nothing */
// XBOX 0x00014270 PC 0x00404b80
void shaderSetPixel(int no)
{
    if (no == XB_PIXEL_SHADER_NONE) IDirect3DDevice8_SetPixelShader(d3d_device, 0);
    else if (no == XB_PIXEL_SHADER_0) IDirect3DDevice8_SetPixelShader(d3d_device, ps_handle0);
    else if (no == XB_PIXEL_SHADER_EILEEN) IDirect3DDevice8_SetPixelShader(d3d_device, ps_handle1);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
