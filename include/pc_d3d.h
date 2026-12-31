/* The PC version's own layer over Direct3D 8: what the drawing code of the game and of sglib calls. There is no prototype for it.
   What the PS2 did by writing to registers of its Graphics Synthesizer ("GS"), the PC version does by reading the same 64-bit register
   values and setting Direct3D's states. So the drawing code of the game still builds PS2 register values.

   The parts, each a file in src/pc: the device, textures to draw into, the PS2's registers, the shaders (0x4025b0 to 0x4052cd), Direct3D's calls as
   functions, and the lists of textures and buffers (0x415e10 to 0x41783e). For drawing flat things there is a layer above this one: pcPrim... in
   sf_2d.h. */
#ifndef PC_D3D_H
#define PC_D3D_H
#include <d3d8.h>
#include "sh4.h"

/* ---------------------------------------------------------------- d3d_device.c: Direct3D's device and the screen */
extern IDirect3DDevice8 *d3d_device;            /* 0x6e7d94 */
extern IDirect3DSurface8 *d3d_screen_target;    /* 0x6e7d98  the screen, as the device's drawing target */
extern IDirect3DSurface8 *d3d_depth;            /* 0x6e7d9c  its depth buffer */
extern IDirect3DSurface8 *d3d_back_buffer;      /* 0x6e7da0 */
extern DWORD d3d_width, d3d_height;             /* 0x5d524c, 0x5d5250  the resolution, in pixels */

extern int d3d_fullscreen;                      /* 0x6e7da4  always 1 from settingsInit (main.c) on */
extern int pcFrameSkipEnable;                   /* 0x6e7dac  always 1 after the start: frames of a demo may be skipped. Today none is:
                                                   GamePlay in game.c */
extern HWND main_window;                        /* 0x6e7d90 */
extern int sys_fps;                             /* 0x5d5248  frames a second, always 30; sf_env.c gives it out */
HRESULT d3dReset(int force);                    /* 0x402cd0  force 0: only if Windows took the device away; 1: in any case, for a new resolution */
void d3dEnd(void);                              /* 0x402e90 */
HRESULT d3dStart(void);                         /* 0x402f20 */

/* short forms of the two calls that are made most, and of Release */
#define SET_RS(state, value) IDirect3DDevice8_SetRenderState(d3d_device, state, value)
#define SET_TSS(stage, state, value) IDirect3DDevice8_SetTextureStageState(d3d_device, stage, state, value)
#define RELEASE(p) if (p) { (p)->lpVtbl->Release(p); p = NULL; }        /* C only; C++ files: SAFE_RELEASE in pc_sound.h */

/* ---------------------------------------------------------------- screen_tex.c: textures the game draws into, and the copy of the screen */
extern IDirect3DTexture8 *screen_copy_tex;      /* 0x13dc3a0  pcScreenCapture puts the picture here */
extern IDirect3DTexture8 *work_tex_4096;        /* 0x6e8df4  the 4096 x 4096 work texture; raster.c draws the still picture from it */
extern IDirect3DTexture8 *work_tex_256;         /* 0x6e8df8  the small one, for sf_filter_sharp.c */
void screenFreeSavedWork(void);                 /* 0x4031f0  frees what screenSaveWork has kept */
void screenSaveWork(void);                      /* 0x403250  keeps the work textures, the picture behind the pause among them, where a reset
                                                   of the device does not reach them */
void screenRestoreWork(void);                   /* 0x403360 */
void screenCreateTargets(int w, int h);         /* 0x403440 */
void screenInit(int w, int h, int again);       /* 0x4034f0  again: always 0 */
void screenGetSize(int unused, float *w, float *h);                     /* 0x403600 */
void screenSetTargetWork4096(void);             /* 0x403620 */
void screenSetTargetWork256(void);              /* 0x403680 */
IDirect3DTexture8 *pcScreenCapture(float *w, float *h);             /* 0x4036e0  copies what is drawn so far; gives the texture and its size */
void screenSetTargetScreen(void);               /* 0x403780  back to the screen */
void screenSetTarget(int no);                   /* 0x4037a0  0 or 1: one of two textures as large as the screen */
IDirect3DTexture8 *screenGetTargetTexture(int no);                      /* 0x403810 */
float screenScaleX(void);                       /* 0x403830  always 1 */
float screenScaleY(void);                       /* 0x403840  always 1 */
float screenUnused2(void);                      /* 0x403850  these two are asked for, but have no effect */
float screenUnused3(void);                      /* 0x403860 */

/* ---------------------------------------------------------------- gs_state.c: the PS2's registers */
/* The register TEX0; the fields are Sony's (GS User's Manual). Passed as a structure: the matching code of gsSetTexFunc2 proves it.
   The other registers are plain numbers here. */
typedef union {
    struct { u64 TBP0 : 14, TBW : 6, PSM : 6, TW : 4, TH : 4, TCC : 1, TFX : 2, CBP : 14, CPSM : 4, CSM : 1, CSA : 5, CLD : 3; } bits;
    u64 reg;
} gsTex0;
extern D3DPRIMITIVETYPE gs_primitive;           /* 0x5d5280  what gsSetPrim last chose; nothing reads it */
void gsSetPrim(u64 prim);                       /* 0x403870 */
void gsSetAlpha(u64 alpha);                     /* 0x403990  reads only the lowest byte, but every caller hands over the whole register */
void gsSetTest(u64 test);                       /* 0x404070 */
void gsSetTexFunc(gsTex0 tex0);                 /* 0x4042c0 */
void gsSetTexFunc2(int tcc, int tfx);           /* 0x404550 */
void gsSetClamp(u64 clamp);                     /* 0x4045a0 */
void gsSetTexFilter(u64 tex1);                  /* 0x404630 */
void gsRepeatCoord(float min, float max, float *f);             /* 0x4046d0 */
void gsClampCoord(int mode, float min, float max, float *f);    /* 0x404740 */
void gsSavePrim(void);                          /* 0x404810 */
void gsRestorePrim(void);                       /* 0x404870 */
void gsSaveAlpha(void);                         /* 0x4048d0 */
void gsRestoreAlpha(void);                      /* 0x404920 */
void gsSaveTest(void);                          /* 0x404970  only the three states of the depth test, not the alpha test */
void gsRestoreTest(void);                       /* 0x4049b0 */

/* ---------------------------------------------------------------- d3d_pshader.c, d3d_vshader.c: the shaders
   Pixel shaders. What each calculates: head of d3d_pshader.c. Those for vertices are explained at shaderSetVertex. */
#define PIXEL_SHADER_BRIGHTNESS   0             /* the whole frame's brightness and contrast (raster.c) */
#define PIXEL_SHADER_SHARP        1             /* sf_filter_sharp.c */
#define PIXEL_SHADER_AVERAGE      2             /* of four textures; nothing uses it */
#define PIXEL_SHADER_EILEEN       3             /* the special texture on her body (model3_vu1.c) */
#define PIXEL_SHADER_FADE         4             /* for pcSetFadeColor: one alpha for all that is drawn */
#define PIXEL_SHADER_FADE_TEXTURE 5             /* the same, times the texture's alpha */
#define PIXEL_SHADER_ADD_ALPHA    6             /* nothing uses it */
#define PIXEL_SHADER_NONE         8             /* the usual state: whoever has chosen another goes back to this */
extern int pixel_shader_now;                    /* 0x5d5640  PIXEL_SHADER_... */
void shaderInitPixel(void);                     /* 0x404ac0 */
void shaderSetPixel(int no);                    /* 0x404b80  PIXEL_SHADER_... */
void shaderFreeVertex(void);                    /* 0x404c60 */
void shaderSetScreen(float w, float h);         /* 0x404d80 */
int shaderSetVertex(DWORD id);                  /* 0x404ea0  VS_... or SKIN_SHADER */
void shaderInitVertex(void);                    /* 0x4050d0 */
/* The numbers of the vertex shaders; the highest digit is the family. Flat drawing, in the order of PC_SPACE_... in sf_2d.h: */
#define VS_2D            0x10000000             /* the PS2's coordinates */
#define VS_2D_RAW        0x10000001             /* pixels of the 640 x 480 screen */
#define VS_2D_W          0x10000002             /* the PS2's coordinates, texture in perspective */
#define VS_2D_CONST      0x10000003             /* x, y, z times constant 40, plus constant 41 */
#define VS_ROOM          0x20000000             /* rooms with light; the lower digits say how (sg_emrender_vu1.c) */
#define VS_ROOM_NO_LIGHT 0x20001000
#define VS_SKIN          0x30000000             /* models, made by SKIN_SHADER */
#define VS_SHADOW        0x40000000             /* the volume of a shadow (sg_svrender_vd_vu1.c) */
/* The number of a vertex shader for models. kind: SHADING_... or SKIN_EILEEN_CURSE, bones per point 1 to 4, point lights 0 to 4 */
#define SKIN_SHADER(kind, bones, lights) (((0x300000 | (kind)) << 4 | (bones)) << 4 | (lights))
/* what kind of surface a part of a model has, Part.shading_type less one (model3_vu1.c) */
#define SHADING_NONE        0                   /* no light: the texture as it is */
#define SHADING_LIT         1
#define SHADING_PHONG       2                   /* lit, with a highlight (phong_param_a and _b: how strong, and what is added everywhere) */
#define SHADING_BLINN       3                   /* lit, with a highlight from specular_texture (blinn_param: how small it is) */
#define SKIN_EILEEN_CURSE   4                   /* only a family of shaders: SHADING_PHONG with a second texture */

/* ---------------------------------------------------------------- d3d_wrap.c: Direct3D's calls as functions */
HRESULT d3dSetIndices(IDirect3DDevice8 *dev, IDirect3DIndexBuffer8 *ib, UINT base);                             /* 0x415e10 */
HRESULT d3dSetStreamSource(IDirect3DDevice8 *dev, UINT stream, IDirect3DVertexBuffer8 *vb, UINT stride);        /* 0x415e30 */
HRESULT d3dSetTexture(IDirect3DDevice8 *dev, DWORD stage, IDirect3DTexture8 *tex);                              /* 0x415e50 */
HRESULT d3dTextureLock(IDirect3DTexture8 *tex, UINT level, D3DLOCKED_RECT *locked, const RECT *rect, DWORD flags);  /* 0x415e70 */
HRESULT d3dTextureUnlock(IDirect3DTexture8 *tex, UINT level);                                                   /* 0x415e90 */
HRESULT d3dTextureGetSurface(IDirect3DTexture8 *tex, UINT level, IDirect3DSurface8 **surface);                  /* 0x415ea0 */
HRESULT d3dTextureGetDesc(IDirect3DTexture8 *tex, UINT level, D3DSURFACE_DESC *desc);                           /* 0x415ec0 */
HRESULT d3dBufferUnlock(IDirect3DVertexBuffer8 *vb);                                                            /* 0x415ee0  index buffers too */
HRESULT d3dBufferLock(IDirect3DVertexBuffer8 *vb, UINT offset, UINT size, BYTE **data, DWORD flags);            /* 0x415ef0  index buffers too */
int d3dExists(void *resource);                                                                                  /* 0x415f10  1: the pointer is not NULL */

/* ---------------------------------------------------------------- fading
   What is drawn next becomes see-through, if blending is on: its alpha is a / 128 (PIXEL_SHADER_FADE), or that times the texture's alpha
   (PIXEL_SHADER_FADE_TEXTURE). The colors do not change. shaderSetPixel(PIXEL_SHADER_NONE) ends it. PC only */
static __forceinline void pcSetFadeColor(int a, int shader)
{
    float col[4];
    col[0] = col[1] = col[2] = col[3] = a / 128.0f;
    shaderSetPixel(shader);
    IDirect3DDevice8_SetPixelShaderConstant(d3d_device, 0, col, 1);
}

/* ---------------------------------------------------------------- resource_cache.cpp (0x415f20 to 0x41783e, C++ on std::map)
   Makes and remembers textures, vertex buffers and index buffers, each with the place of the game's pointer to it.
   keep: 1 for the game's own, 0 for those that belong to the loaded files (their pointers stand inside the files' data). */
HRESULT cacheCreateIndexBuffer(IDirect3DDevice8 *dev, UINT size, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DIndexBuffer8 **ib, int keep);    /* 0x417410 */
HRESULT cacheCreateTexture(IDirect3DDevice8 *dev, UINT w, UINT h, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DTexture8 **tex, int keep);  /* 0x417480 */
HRESULT cacheCreateVertexBuffer(IDirect3DDevice8 *dev, UINT size, DWORD usage, DWORD fvf, D3DPOOL pool, IDirect3DVertexBuffer8 **vb, int keep);         /* 0x4174f0 */
int cacheReleaseTexture(IDirect3DTexture8 *tex);                /* 0x417560  these three: only for keep = 1; what Release() returned, 0 if not known */
int cacheReleaseIndexBuffer(IDirect3DIndexBuffer8 *ib);         /* 0x4175c0 */
int cacheReleaseVertexBuffer(IDirect3DVertexBuffer8 *vb);       /* 0x417620 */
void cacheReleaseAll(void);                                     /* 0x417680  before a reset: everything in D3DPOOL_DEFAULT, of both keeps */
void cacheEnd(void);                                            /* 0x416740  the end of the program: also frees the game's memory and Direct3D */
/* for the file reader (sf_fileread.c), which moves and gives up the memory the files' pointers stand in */
void pcTextureMoved(void *to, void *from, unsigned int size);   /* 0x416540  size bytes were copied from `from` to `to` */
void pcTextureDelete(void *from, void *to);                     /* 0x4176c0  this memory is given up: its resources are released */
void pcTextureFlush(void *from);                                /* 0x417700  the same, from `from` to the end */
void pcTextureMove(void *from, void *to, int move_offset);      /* 0x417730  this memory moved by move_offset */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
