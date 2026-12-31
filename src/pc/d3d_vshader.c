/* pc/d3d_vshader.c: makes the vertex shaders and chooses between them. A vertex shader brings each point of what is drawn to its place on the
   screen and lights it. There are families of them: for flat drawing, for rooms, for models (five kinds) and one shader for shadows. shaderSetVertex
   says how they are numbered.
   The shaders are in the folder shaders, each family with its table, in the order the program has them. */
#include "sh4.h"
#include "pc_d3d.h"
#include "shaders/asm.h"

typedef struct {
    DWORD handle;                   /* 00  what Direct3D calls the shader once it is made; -1 before */
    DWORD *decl;                    /* 04  what a vertex consists of */
    DWORD *code;                    /* 08 */
    int vertex_size;                /* 0c  bytes; 0 for the rooms' shaders with light. Nothing reads it */
} VertexShader;                     /* 0x10 bytes */

/* what a vertex consists of: the register of the shader that gets it, and its form */
static DWORD decl_2d[] = {              /* 5d5654  x, y, z, w; color; place in the texture */
    D3DVSD_STREAM(0), D3DVSD_REG(0, D3DVSDT_FLOAT4), D3DVSD_REG(1, D3DVSDT_D3DCOLOR), D3DVSD_REG(2, D3DVSDT_FLOAT2), D3DVSD_END()
};
static DWORD decl_room_no_light[] = {   /* 5d5668  place, color, place in the texture */
    D3DVSD_STREAM(0), D3DVSD_REG(0, D3DVSDT_FLOAT3), D3DVSD_REG(1, D3DVSDT_D3DCOLOR), D3DVSD_REG(2, D3DVSDT_FLOAT2), D3DVSD_END()
};
static DWORD decl_room[] = {            /* 5d567c  the same, and from the second buffer the normal */
    D3DVSD_STREAM(0), D3DVSD_REG(0, D3DVSDT_FLOAT3), D3DVSD_REG(1, D3DVSDT_D3DCOLOR), D3DVSD_REG(2, D3DVSDT_FLOAT2),
    D3DVSD_STREAM(1), D3DVSD_REG(3, D3DVSDT_FLOAT3), D3DVSD_END()
};
static DWORD decl_skin[] = {            /* 5d5698  place, normal, place in the texture, numbers of the bones' constants, their weights */
    D3DVSD_STREAM(0), D3DVSD_REG(0, D3DVSDT_FLOAT3), D3DVSD_REG(1, D3DVSDT_FLOAT3), D3DVSD_REG(2, D3DVSDT_FLOAT2),
    D3DVSD_REG(3, D3DVSDT_FLOAT4), D3DVSD_REG(4, D3DVSDT_FLOAT4), D3DVSD_END()
};
static DWORD decl_shadow[] = { D3DVSD_STREAM(0), D3DVSD_REG(0, D3DVSDT_FLOAT4), D3DVSD_END() };     /* 5d56b4 */

#include "shaders/vs_2d.h"
#include "shaders/vs_room.h"
#include "shaders/vs_skin0.h"
#include "shaders/vs_skin1.h"
#include "shaders/vs_skin2.h"
#include "shaders/vs_skin3.h"
#include "shaders/vs_skin4.h"
#include "shaders/vs_shadow.h"

static float vs_const0[2][4] = { { 0.0f, 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 1.0f } };          /* 5ff23c  constants c0, c1 */
static int vertex_shaders_made;         /* 6e8e74 */

// PC 0x00404c60
void shaderFreeVertex(void)
{
    int i;

    for (i = 0; i < 4; i++) IDirect3DDevice8_DeleteVertexShader(d3d_device, vs_2d[i].handle);
    for (i = 0; i < 1 + 4 * 5 * 6; i++) IDirect3DDevice8_DeleteVertexShader(d3d_device, vs_room[i].handle);
    for (i = 0; i < 4; i++) IDirect3DDevice8_DeleteVertexShader(d3d_device, vs_skin0[i].handle);
    for (i = 0; i < 4 * 5; i++) IDirect3DDevice8_DeleteVertexShader(d3d_device, vs_skin1[i].handle);
    for (i = 0; i < 4 * 5; i++) IDirect3DDevice8_DeleteVertexShader(d3d_device, vs_skin2[i].handle);
    for (i = 0; i < 4 * 5; i++) IDirect3DDevice8_DeleteVertexShader(d3d_device, vs_skin4[i].handle);
    for (i = 0; i < 4 * 5; i++) IDirect3DDevice8_DeleteVertexShader(d3d_device, vs_skin3[i].handle);
    IDirect3DDevice8_DeleteVertexShader(d3d_device, vs_shadow.handle);
    vertex_shaders_made = 0;
}

/* Gives the vertex shaders the numbers that bring the game's drawing coordinates to Direct3D's -1 to 1:
   c2, c3    from the PS2's 4096 x 4096 drawing area, whose middle 2048, 2048 is the middle of a 512 x 448 screen; depth from 24 bits
   c94, c95  from a 640 x 480 screen, 0, 0 at the top left; depth from 24 bits
   The parameters, the size of the screen, are not used: the picture always fills the whole screen. */
// PC 0x00404d80
void shaderSetScreen(float w, float h)
{
    float scale[4], offset[4], scale_640[4], offset_640[4];
    float sx = screenScaleX();
    float sy = screenScaleY();

    screenUnused2();
    screenUnused3();
    scale[0] = sx * (1.0f / 256.0f);
    scale[1] = sy * (-1.0f / 224.0f);
    scale[2] = 1.0f / 16777216.0f;
    scale[3] = 1.0f;
    offset[0] = scale[0] * -2048.0f;
    offset[1] = scale[1] * -2048.0f;
    offset[2] = 0.0f;
    offset[3] = 0.0f;
    scale_640[0] = 1.0f / 320.0f;
    scale_640[1] = -1.0f / 240.0f;
    scale_640[2] = 1.0f / 16777216.0f;
    scale_640[3] = 1.0f;
    offset_640[0] = -1.0f;
    offset_640[1] = 1.0f;
    offset_640[2] = 0.0f;
    offset_640[3] = 0.0f;
    IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 94, scale_640, 1);
    IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 95, offset_640, 1);
    IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 2, scale, 1);
    IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 3, offset, 1);
}

/* Chooses a vertex shader by its number, VS_... or SKIN_SHADER in pc_d3d.h. Its digits in hexadecimal:
   1000000n  flat drawing: vs_2d[n], n 0 to 3, the same as PC_SPACE_... in sf_2d.h
   20000abc  rooms: a lights with a direction (0 to 3), b point lights (0 to 4), c how light and color are mixed (0 to 5, see shaders/vs_room.h)
   20001000  rooms without light: the first of vs_room
   30000kbn  models: vs_skin0 to 4 by k; b bones (1 to 4) that move a point; n point lights (0 to 4), not used for vs_skin0
             k: 0 without light, 1 lit, 2 with a highlight, 3 with a highlight from a texture, 4 like 2, but with Eileen's special texture
   4.......  shadows: vs_shadow
   Anything else changes nothing; the callers use -1 when they are done. But a, b and c of a room, b and n of a model are not checked: too large a one
   chooses another shader or reads behind the table.
   Always returns 1. */
// PC 0x00404ea0
int shaderSetVertex(DWORD id)
{
    DWORD b, n;

    switch (id >> 28) {
    case VS_2D >> 28:
        if (id == VS_2D) IDirect3DDevice8_SetVertexShader(d3d_device, vs_2d[0].handle);
        else if (id == VS_2D_RAW) IDirect3DDevice8_SetVertexShader(d3d_device, vs_2d[1].handle);
        else if (id == VS_2D_W) IDirect3DDevice8_SetVertexShader(d3d_device, vs_2d[2].handle);
        else if (id == VS_2D_CONST) IDirect3DDevice8_SetVertexShader(d3d_device, vs_2d[3].handle);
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
        case SKIN_EILEEN_CURSE: IDirect3DDevice8_SetVertexShader(d3d_device, vs_skin4[(b - 1) * 5 + n].handle); break;
        }
        break;
    case VS_SHADOW >> 28:
        IDirect3DDevice8_SetVertexShader(d3d_device, vs_shadow.handle);
        break;
    }
    return 1;
}

/* Makes all vertex shaders and sets the constants that stay the same. Called after the start and again after every reset of the device. */
// PC 0x004050d0
void shaderInitVertex(void)
{
    int i;

    if (vertex_shaders_made) shaderFreeVertex();
    for (i = 0; i < 4; i++) IDirect3DDevice8_CreateVertexShader(d3d_device, vs_2d[i].decl, vs_2d[i].code, &vs_2d[i].handle, 0);
    for (i = 0; i < 1 + 4 * 5 * 6; i++) IDirect3DDevice8_CreateVertexShader(d3d_device, vs_room[i].decl, vs_room[i].code, &vs_room[i].handle, 0);
    for (i = 0; i < 4; i++) IDirect3DDevice8_CreateVertexShader(d3d_device, vs_skin0[i].decl, vs_skin0[i].code, &vs_skin0[i].handle, 0);
    for (i = 0; i < 4 * 5; i++) IDirect3DDevice8_CreateVertexShader(d3d_device, vs_skin1[i].decl, vs_skin1[i].code, &vs_skin1[i].handle, 0);
    for (i = 0; i < 4 * 5; i++) IDirect3DDevice8_CreateVertexShader(d3d_device, vs_skin2[i].decl, vs_skin2[i].code, &vs_skin2[i].handle, 0);
    for (i = 0; i < 4 * 5; i++) IDirect3DDevice8_CreateVertexShader(d3d_device, vs_skin4[i].decl, vs_skin4[i].code, &vs_skin4[i].handle, 0);
    for (i = 0; i < 4 * 5; i++) IDirect3DDevice8_CreateVertexShader(d3d_device, vs_skin3[i].decl, vs_skin3[i].code, &vs_skin3[i].handle, 0);
    IDirect3DDevice8_CreateVertexShader(d3d_device, vs_shadow.decl, vs_shadow.code, &vs_shadow.handle, 0);
    IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 0, vs_const0, 2);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_FILLMODE, D3DFILL_SOLID);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_FOGENABLE, FALSE);
    shaderSetScreen((float)d3d_width, (float)d3d_height);
    vertex_shaders_made = 1;
}

/* STAND-IN: 16 bytes that nothing uses; what stood here is not known (docs/evidence.md) */
static int unused_6e8e78[4] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
