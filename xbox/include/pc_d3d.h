/* The game's own layer over Direct3D 8: what the drawing code of the game and of sglib calls. There is no prototype for it.
   What the PS2 did by writing to registers of its Graphics Synthesizer ("GS"), this layer does by reading the same 64-bit register
   values and setting Direct3D's states. So the drawing code of the game still builds PS2 register values.

   The parts, each a file in xbox/src/pc: the device, textures to draw into, the PS2's registers, the shaders (0x12390 to 0x14610). For drawing flat things
   there is a layer above this one: pcPrim... in sf_2d.h.
   XBOX: the PC has two parts more, Direct3D's calls as functions (d3d_wrap.c) and the lists of textures and buffers (resource_cache.cpp), and in
   the parts above functions for the window, the reset of the device and the work textures. None of that is in the Xbox program (the files say how that
   is known), so their declarations are gone from here.
   The addresses in the comments below are the Xbox program's; the PC's stand beside them above each function in its file. */
#ifndef PC_D3D_H
#define PC_D3D_H
#include <d3d8.h>
#include "sh4.h"

/* ---------------------------------------------------------------- d3d_device.c: Direct3D's device and the screen */
extern IDirect3DDevice8 *d3d_device;            /* 0x3310a4 */
extern IDirect3DSurface8 *d3d_screen_target;    /* 0x3310a8  the screen, as the device's drawing target */
extern IDirect3DSurface8 *d3d_depth;            /* 0x3310ac  its depth buffer */
extern IDirect3DSurface8 *d3d_back_buffer;      /* 0x3310b0 */
extern DWORD d3d_width, d3d_height;             /* 0x269780, 0x269784  the resolution, in pixels */

extern int d3d_fullscreen;                      /* 0x3310b4  set by d3dStart, never read */
extern HWND main_window;                        /* 0x3310a0  always 0: an Xbox has no windows */
extern int tv_60hz;                             /* 0x269788  always 1; see d3d_device.c */
extern int sys_fps;                             /* 0x269778  frames a second, always 30; sf_env.c gives it out */
HRESULT d3dSetRefresh(int every_refresh);       /* 0x12390  a new frame at every refresh of the television, or (0) at every second one */
HRESULT d3dStart(void);                         /* 0x123b0 */

/* short forms of the two calls that are made most */
#define SET_RS(state, value) IDirect3DDevice8_SetRenderState(d3d_device, state, value)
#define SET_TSS(stage, state, value) IDirect3DDevice8_SetTextureStageState(d3d_device, stage, state, value)

/* ---------------------------------------------------------------- screen_tex.c: textures the game draws into, and the copy of the screen */
extern IDirect3DTexture8 *screen_copy_tex;      /* 0xfb52ac  pcScreenCapture puts the picture here */
extern IDirect3DTexture8 *target_tex[3];        /* 0xfb52a0  0 and 1 are 640 x 480, 2 is 320 x 240. The film player (movie_graph.cpp) uses number 1 */
void screenInit(int w, int h, int type);        /* 0x129b0  type: how each pixel is sampled */
void screenGetSize(int no, float *w, float *h);     /* 0x12900  the size of target_tex[no]; on the PC the first parameter is not used */
IDirect3DTexture8 *pcScreenCapture(float *w, float *h);             /* 0x12ad0  copies what is drawn so far; gives the texture and its size */
void screenSetTargetScreen(void);               /* 0xc8820  back to the screen */
void screenSetTarget(int no);                   /* 0x12b60  0 or 1: as large as the screen; 2: half as wide and high */
IDirect3DTexture8 *screenGetTargetTexture(int no);                      /* 0x12950 */
float screenScaleX(void);                       /* 0x12970  these four give what screenSetScale has set: how many times */
float screenScaleY(void);                       /* 0x12980  wider and higher the back buffer is than the picture (1), */
float screenOffsetX(void);                      /* 0x12990  and the shift in pixels to the right and down (0.53125). */
float screenOffsetY(void);                      /* 0x129a0  In the PC source: screenUnused2 and screenUnused3, which do nothing there */

/* ---------------------------------------------------------------- gs_state.c: the PS2's registers */
/* The register TEX0; the fields are Sony's (GS User's Manual). Passed as a structure: the matching code of gsSetTexFunc2 proves it.
   The other registers are plain numbers here. */
typedef union {
    struct { u64 TBP0 : 14, TBW : 6, PSM : 6, TW : 4, TH : 4, TCC : 1, TFX : 2, CBP : 14, CPSM : 4, CSM : 1, CSA : 5, CLD : 3; } bits;
    u64 reg;
} gsTex0;
extern D3DPRIMITIVETYPE gs_primitive;           /* 0x2697b8  what gsSetPrim last chose; nothing reads it */
void gsSetPrim(u64 prim);                       /* 0x13420 */
void gsSetAlpha(u64 alpha);                     /* 0x13550  reads the lowest byte and the fifth, FIX (the PC: only the lowest) */
void gsSetTest(u64 test);                       /* 0x12bc0 */
void gsSetTexFunc(gsTex0 tex0);                 /* 0x12e90 */
void gsSetTexFunc2(int tcc, int tfx);           /* 0x13010 */
void gsSetClamp(u64 clamp);                     /* 0x13060 */
void gsSetTexFilter(u64 tex1);                  /* 0x130d0 */
void gsRepeatCoord(float min, float max, float *f);             /* 0x13160 */
void gsClampCoord(int mode, float min, float max, float *f);    /* 0x131d0 */
void gsSavePrim(void);                          /* 0x132a0 */
void gsRestorePrim(void);                       /* 0x132d0 */
void gsSaveAlpha(void);                         /* 0x13330 */
void gsRestoreAlpha(void);                      /* 0x13360 */
void gsSaveTest(void);                          /* 0x133b0  only the three states of the depth test, not the alpha test */
void gsRestoreTest(void);                       /* 0x133e0 */

/* ---------------------------------------------------------------- d3d_pshader.c, d3d_vshader.c: the shaders
   Pixel shaders. XBOX: there are two, where the PC has seven, and other numbers for them (names ours); what they do: head of d3d_pshader.c. */
#define XB_PIXEL_SHADER_0      0                /* nothing uses it */
#define XB_PIXEL_SHADER_EILEEN 1                /* a part's texture and the one of the curse on her body (model3_vu1.c) */
#define XB_PIXEL_SHADER_NONE   3                /* the usual state: whoever has chosen another goes back to this */
void shaderInitPixel(void);                     /* 0x14230 */
void shaderSetPixel(int no);                    /* 0x14270  XB_PIXEL_SHADER_... */
void shaderSetScreen(float w, float h);         /* 0x142b0 */
void shaderSetScreen640(void);                  /* 0x14380  Xbox only (d3d_vshader.c) */
int shaderSetVertex(DWORD id);                  /* 0x14410  VS_... or SKIN_SHADER */
void shaderInitVertex(void);                    /* 0x145a0 */
/* The numbers of the vertex shaders; the highest digit is the family. Flat drawing, in the order of PC_SPACE_... in sf_2d.h: */
#define VS_2D            0x10000000             /* the PS2's coordinates */
#define VS_2D_RAW        0x10000001             /* pixels of the 640 x 480 screen */
#define VS_2D_W          0x10000002             /* the PS2's coordinates, texture in perspective */
#define VS_ROOM          0x20000000             /* rooms with light; the lower digits say how (sg_emrender_vu1.c) */
#define VS_ROOM_NO_LIGHT 0x20001000
#define VS_SKIN          0x30000000             /* models, made by SKIN_SHADER */
#define VS_SHADOW        0x40000000             /* the volume of a shadow (sg_svrender_vd_vu1.c) */
/* The number of a vertex shader for models. kind: SHADING_..., bones per point 1 to 4, point lights 0 to 4 */
#define SKIN_SHADER(kind, bones, lights) (((0x300000 | (kind)) << 4 | (bones)) << 4 | (lights))
/* what kind of surface a part of a model has, Part.shading_type less one (model3_vu1.c) */
#define SHADING_NONE        0                   /* no light: the texture as it is */
#define SHADING_LIT         1
#define SHADING_PHONG       2                   /* lit, with a highlight (phong_param_a and _b: how strong, and what is added everywhere) */
#define SHADING_BLINN       3                   /* lit, with a highlight from specular_texture (blinn_param: how small it is) */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
