/* pc/d3d_vshader.c: makes the vertex shaders and chooses between them. A vertex shader brings each point of what is drawn to its place on the
   screen and lights it. There are families of them: for flat drawing, for rooms, for models (four kinds) and one shader for shadows. shaderSetVertex
   says how they are numbered.

   XBOX: 189 shaders where the PC has 210: three for flat drawing instead of four, and no family for Eileen's special texture. Their code is the
   graphics chip's own (docs/xbox/drawing.md, section 5), not the PC's. The shaders are never freed: shaderFreeVertex is not in
   the Xbox program (from shaderSetPixel at 0x14270 to the gamepad's first function at 0x14710 it has the four functions below and nothing else).
   New here: shaderSetScreen640, and shaderSetVertex remembers what it chose last.
   The shaders themselves are in the folder shaders, one file for each family; the PC's are in src/pc/shaders. */
#include "sh4.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"

typedef struct {
    DWORD handle;                   /* 00  what Direct3D calls the shader once it is made; -1 before */
    DWORD *decl;                    /* 04  what a vertex consists of */
    DWORD *code;                    /* 08 */
    int vertex_size;                /* 0c  bytes; 0 for the rooms' shaders with light. Nothing reads it */
} VertexShader;                     /* 0x10 bytes */

/* What a vertex consists of: the register of the shader that gets it, and its form. The words are built as the PC's Direct3D 8 builds them
   (D3DVSD_STREAM, D3DVSD_REG, D3DVSD_END), but the numbers of the forms are the Xbox's: the low digit 2 a float, the high one how many of
   them; 0x40 a color in four bytes. The sizes that go with them are in the shaders' tables. The macros' names are ours. */
#define XVSD_STREAM(n)       (0x20000000 | (n))
#define XVSD_REG(reg, form)  (0x40000000 | ((form) << 16) | (reg))
#define XVSD_END             0xffffffff
#define XVSDT_FLOAT2 0x22
#define XVSDT_FLOAT3 0x32
#define XVSDT_FLOAT4 0x42
#define XVSDT_COLOR  0x40

static DWORD decl_2d[] = {              /* 2699c4  x, y, z, w; color; place in the texture */
    XVSD_STREAM(0), XVSD_REG(0, XVSDT_FLOAT4), XVSD_REG(1, XVSDT_COLOR), XVSD_REG(2, XVSDT_FLOAT2), XVSD_END
};
static DWORD decl_room_no_light[] = {   /* 2699d8  place, color, place in the texture */
    XVSD_STREAM(0), XVSD_REG(0, XVSDT_FLOAT3), XVSD_REG(1, XVSDT_COLOR), XVSD_REG(2, XVSDT_FLOAT2), XVSD_END
};
static DWORD decl_room[] = {            /* 2699ec  the same, and from the second buffer the normal */
    XVSD_STREAM(0), XVSD_REG(0, XVSDT_FLOAT3), XVSD_REG(1, XVSDT_COLOR), XVSD_REG(2, XVSDT_FLOAT2),
    XVSD_STREAM(1), XVSD_REG(3, XVSDT_FLOAT3), XVSD_END
};
static DWORD decl_skin[] = {            /* 269a08  place, normal, place in the texture, numbers of the bones' constants, their weights */
    XVSD_STREAM(0), XVSD_REG(0, XVSDT_FLOAT3), XVSD_REG(1, XVSDT_FLOAT3), XVSD_REG(2, XVSDT_FLOAT2),
    XVSD_REG(3, XVSDT_FLOAT4), XVSD_REG(4, XVSDT_FLOAT4), XVSD_END
};
static DWORD decl_shadow[] = { XVSD_STREAM(0), XVSD_REG(0, XVSDT_FLOAT4), XVSD_END };       /* 269a24 */

#include "shaders/xvs.h"
#include "shaders/vs_2d.h"
#include "shaders/vs_room.h"
#include "shaders/vs_skin0.h"
#include "shaders/vs_skin1.h"
#include "shaders/vs_skin2.h"
#include "shaders/vs_skin3.h"
#include "shaders/vs_shadow.h"

static float vs_const0[2][4] = { { 0.0f, 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 1.0f } };          /* 291384  constants 0 and 1 */

static DWORD vertex_shader_now = 0;     /* 331134  the number shaderSetVertex chose last; -1: not known any more */

/* Gives the vertex shaders the two constants that bring the PS2's drawing coordinates to the Xbox's screen, in pixels: constant 3 the factors,
   constant 4 what is added. The PS2 draws into an area of 4096 x 4096 whose middle 2048, 2048 is the middle of its 512 x 448 screen; so its left
   upper corner is 1792, 1824. w, h: the size of the Xbox's frame, 640 x 480. screenOffsetX and screenOffsetY (screen_tex.c) give the shift,
   0.53125 of a pixel, of all that is drawn through a shader that uses the two constants: 188 of the 189 do, vs_2d_1 does not.
   XBOX: on the PC the parameters are not used, the results run from -1 to 1, and the constants are 2, 3, 94 and 95. */
// XBOX 0x000142b0 PC 0x00404d80
void shaderSetScreen(float w, float h)
{
    float scale[4], offset[4];
    float sx = screenScaleX();
    float sy = screenScaleY();
    float ox = screenOffsetX();
    float oy = screenOffsetY();

    scale[0] = sx * (w * (1.0f / 512.0f));
    scale[1] = sy * (h * (1.0f / 448.0f));
    scale[2] = 1.0f;
    scale[3] = 1.0f;
    offset[0] = ox - scale[0] * 1792.0f;
    offset[1] = oy - scale[1] * 1824.0f;
    offset[2] = 0.0f;
    offset[3] = 0.0f;
    D3DDevice_SetVertexShaderConstant1(3, scale);
    D3DDevice_SetVertexShaderConstant1(4, offset);
}

/* The same for coordinates that are pixels of a 512 x 448 screen with 0, 0 at the top left: times 1.25 and 15 / 14, which is 640 x 480.
   Xbox only (name ours). */
// XBOX 0x00014380
void shaderSetScreen640(void)
{
    float scale[4], offset[4];
    float sx = screenScaleX();
    float sy = screenScaleY();
    float ox = screenOffsetX();
    float oy = screenOffsetY();

    scale[0] = sx * 1.25f;
    scale[1] = sy * (480.0f / 448.0f);
    scale[2] = 1.0f;
    scale[3] = 1.0f;
    offset[0] = ox;
    offset[1] = oy;
    offset[2] = 0.0f;
    offset[3] = 0.0f;
    D3DDevice_SetVertexShaderConstant1(3, scale);
    D3DDevice_SetVertexShaderConstant1(4, offset);
}

/* Chooses a vertex shader by its number, VS_... or SKIN_SHADER in pc_d3d.h. Its digits in hexadecimal:
   1000000n  flat drawing: vs_2d[n], n 0 to 2
   20000abc  rooms: a lights with a direction (0 to 3), b point lights (0 to 4), c how light and color are mixed (0 to 5)
   20001000  rooms without light: the first of vs_room
   30000kbn  models: vs_skin0 to 3 by k; b bones (1 to 4) that move a point; n point lights (0 to 4), not used for vs_skin0
             k: 0 without light, 1 lit, 2 with a highlight, 3 with a highlight from a texture
   4.......  shadows: vs_shadow
   -1        forget the last choice: the next call sets its shader in any case
   Anything else changes nothing. But a, b and c of a room, b and n of a model are not checked: too large a one chooses another shader or reads
   behind the table.
   Returns 0 for -1 and when the number is the one chosen last, which then is not set again; else 1.
   XBOX: the PC sets the shader every time and always returns 1. */
// XBOX 0x00014410 PC 0x00404ea0
int shaderSetVertex(DWORD id)
{
    DWORD b, n;

    if (id == -1) {
        vertex_shader_now = id;
        return 0;
    }
    if (vertex_shader_now == id) return 0;
    vertex_shader_now = id;
    switch (id >> 28) {
    case VS_2D >> 28:
        if (id == VS_2D) IDirect3DDevice8_SetVertexShader(d3d_device, vs_2d[0].handle);
        else if (id == VS_2D_RAW) IDirect3DDevice8_SetVertexShader(d3d_device, vs_2d[1].handle);
        else if (id == VS_2D_W) IDirect3DDevice8_SetVertexShader(d3d_device, vs_2d[2].handle);
        break;
    case VS_ROOM >> 28:
        if (id & 0xf000) IDirect3DDevice8_SetVertexShader(d3d_device, vs_room[0].handle);
        else IDirect3DDevice8_SetVertexShader(d3d_device, vs_room[1 + (((id >> 8) & 0xf) * 5 + ((id >> 4) & 0xf)) * 6 + (id & 0xf)].handle);
        break;
    case VS_SKIN >> 28:
        b = (id >> 4) & 0xf;
        n = id & 0xf;
        switch ((id >> 8) & 0xf) {
        case SHADING_NONE: IDirect3DDevice8_SetVertexShader(d3d_device, vs_skin0[b - 1].handle); break;
        case SHADING_LIT: IDirect3DDevice8_SetVertexShader(d3d_device, vs_skin1[(b - 1) * 5 + n].handle); break;
        case SHADING_PHONG: IDirect3DDevice8_SetVertexShader(d3d_device, vs_skin2[(b - 1) * 5 + n].handle); break;
        case SHADING_BLINN: IDirect3DDevice8_SetVertexShader(d3d_device, vs_skin3[(b - 1) * 5 + n].handle); break;
        }
        break;
    case VS_SHADOW >> 28:
        IDirect3DDevice8_SetVertexShader(d3d_device, vs_shadow.handle);
        break;
    }
    return 1;
}

/* Makes all vertex shaders and sets the constants that stay the same. Called once, by d3dStart. */
// XBOX 0x000145a0 PC 0x004050d0
void shaderInitVertex(void)
{
    int i;

    D3DDevice_SetShaderConstantMode(XB_SHADER_CONSTANT_MODE);
    for (i = 0; i < 3; i++) IDirect3DDevice8_CreateVertexShader(d3d_device, vs_2d[i].decl, vs_2d[i].code, &vs_2d[i].handle, 0);
    for (i = 0; i < 1 + 4 * 5 * 6; i++) IDirect3DDevice8_CreateVertexShader(d3d_device, vs_room[i].decl, vs_room[i].code, &vs_room[i].handle, 0);
    for (i = 0; i < 4; i++) IDirect3DDevice8_CreateVertexShader(d3d_device, vs_skin0[i].decl, vs_skin0[i].code, &vs_skin0[i].handle, 0);
    for (i = 0; i < 4 * 5; i++) IDirect3DDevice8_CreateVertexShader(d3d_device, vs_skin1[i].decl, vs_skin1[i].code, &vs_skin1[i].handle, 0);
    for (i = 0; i < 4 * 5; i++) IDirect3DDevice8_CreateVertexShader(d3d_device, vs_skin2[i].decl, vs_skin2[i].code, &vs_skin2[i].handle, 0);
    for (i = 0; i < 4 * 5; i++) IDirect3DDevice8_CreateVertexShader(d3d_device, vs_skin3[i].decl, vs_skin3[i].code, &vs_skin3[i].handle, 0);
    IDirect3DDevice8_CreateVertexShader(d3d_device, vs_shadow.decl, vs_shadow.code, &vs_shadow.handle, 0);
    D3DDevice_SetVertexShaderConstantNotInline(0, vs_const0[0], 2 * 4);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_FILLMODE, D3DFILL_SOLID);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_FOGENABLE, FALSE);
    D3DDevice_KickPushBuffer();
    shaderSetScreen((float)d3d_width, (float)d3d_height);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
