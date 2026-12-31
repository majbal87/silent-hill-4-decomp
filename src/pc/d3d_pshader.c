/* pc/d3d_pshader.c: makes the seven pixel shaders and chooses between them. A pixel shader calculates the color and alpha of each pixel that is
   drawn. Most of the game does without one: then Direct3D's texture stages do it, set by gs_state.c and others. The code is in shaders/ps.h.

   shaderSetPixel takes these numbers, PIXEL_SHADER_... in pc_d3d.h ("color" is the vertex's; c0 to c2 are the shader's constants, which the caller sets):
   0  brightness and contrast of the whole frame (raster.c):  a = texture + c0,  b = a * c1,  result = b * c2 + a * (1 - c2)
   1  the sharper picture (sf_filter_sharp.c):  (2 * texture 0 - texture 1) * color
   2  the average of four textures. Nothing uses it.
   3  the special texture on Eileen's body (model3_vu1.c):  (texture 0 - texture 1) * color + the color's alpha;  alpha from texture 0
   4  something that fades in or out, pcSetFadeColor in pc_d3d.h:  texture * color;  alpha is c0's alone
   5  the same, but alpha is the texture's times c0's
   6  texture * color + the color's alpha;  alpha from the texture. Nothing uses it.
   8  no pixel shader. Whoever has chosen one goes back to this when he is done. */
#include "sh4.h"
#include "pc_d3d.h"
#include "shaders/asm.h"
#include "shaders/ps.h"

int pixel_shader_now = PIXEL_SHADER_NONE;       /* 5d5640  model3.c and model3_vu1.c read it: they leave 4 and 5 on, their callers' choice */
static DWORD ps_handle0 = 0;            /* 6e8e38 */
static DWORD ps_handle1 = 0;            /* 6e8e3c */
static DWORD ps_handle2 = 0;            /* 6e8e40 */
static DWORD ps_handle3 = 0;            /* 6e8e44 */
static DWORD ps_handle4 = 0;            /* 6e8e48 */
static DWORD ps_handle5 = 0;            /* 6e8e4c */
static DWORD ps_handle6 = 0;            /* 6e8e50 */
static int pixel_shaders_made = 0;      /* 6e8e54 */

/* Called after the start and after every reset of the device, but makes the shaders only the first time; the vertex shaders are made again. */
// PC 0x00404ac0
void shaderInitPixel(void)
{
    if (!pixel_shaders_made) {
        pixel_shaders_made = 1;
        IDirect3DDevice8_CreatePixelShader(d3d_device, ps_code0, &ps_handle0);
        IDirect3DDevice8_CreatePixelShader(d3d_device, ps_code3, &ps_handle3);
        IDirect3DDevice8_CreatePixelShader(d3d_device, ps_code1, &ps_handle1);
        IDirect3DDevice8_CreatePixelShader(d3d_device, ps_code2, &ps_handle2);
        IDirect3DDevice8_CreatePixelShader(d3d_device, ps_code4, &ps_handle4);
        IDirect3DDevice8_CreatePixelShader(d3d_device, ps_code5, &ps_handle5);
        IDirect3DDevice8_CreatePixelShader(d3d_device, ps_code6, &ps_handle6);
    }
}

/* no: see the head of the file; any other number only changes pixel_shader_now */
// PC 0x00404b80
void shaderSetPixel(int no)
{
    pixel_shader_now = no;
    if (no == PIXEL_SHADER_NONE) IDirect3DDevice8_SetPixelShader(d3d_device, 0);
    else if (no == PIXEL_SHADER_BRIGHTNESS) IDirect3DDevice8_SetPixelShader(d3d_device, ps_handle0);
    else if (no == PIXEL_SHADER_EILEEN) IDirect3DDevice8_SetPixelShader(d3d_device, ps_handle3);
    else if (no == PIXEL_SHADER_SHARP) IDirect3DDevice8_SetPixelShader(d3d_device, ps_handle1);
    else if (no == PIXEL_SHADER_AVERAGE) IDirect3DDevice8_SetPixelShader(d3d_device, ps_handle2);
    else if (no == PIXEL_SHADER_FADE) IDirect3DDevice8_SetPixelShader(d3d_device, ps_handle4);
    else if (no == PIXEL_SHADER_FADE_TEXTURE) IDirect3DDevice8_SetPixelShader(d3d_device, ps_handle5);
    else if (no == PIXEL_SHADER_ADD_ALPHA) IDirect3DDevice8_SetPixelShader(d3d_device, ps_handle6);
}

/* STAND-IN: 28 bytes that nothing uses; what stood here is not known (docs/evidence.md) */
static int unused_6e8e58[7] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
