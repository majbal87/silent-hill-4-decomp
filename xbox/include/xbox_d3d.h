/* The Xbox's Direct3D 8, as far as this game uses it. The declarations are ours: nothing here is copied from Microsoft's kit.

   How to use it: include it before pc_d3d.h. It then stands in for the PC's <d3d8.h>, which pc_d3d.h asks for, and the game's drawing code reads as
   on the PC: IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ZFUNC, D3DCMP_ALWAYS).

   What is different on the Xbox, all of it read from the program:
   - There is one device, and the library keeps it itself. So a call takes no device: IDirect3DDevice8_Clear(dev, ...) is D3DDevice_Clear(...), a
     plain function of the library with the callee clearing the stack. The first argument of the PC's form is dropped by the macros below.
   - A state is not handed to the library by number. The library keeps a table of all render states (D3D__RenderState) and one of the texture
     stage states (D3D__TextureState), and the caller writes into them itself. There are three kinds of render state:
       simple: the caller hands the graphics chip's own command and the value to D3DDevice_SetRenderState_Simple, then writes the table;
       deferred: the caller writes the table and sets a bit in D3D__DirtyFlags; the library sends them before the next draw;
       the rest: one function of the library for each state.
     Which state is of which kind, the chip's commands and the bits are those of the library's own tables in the program (0x1fc938: commands of
     the states 0 to 91; 0x1fc888: bits of the states 92 to 135, read as 0x1fc718 + 4 * state; 0x18df18: functions of the states from 136, read as
     0x18dcf8 + 4 * state; 0x1fc830: bits of the texture stage states), which its two "not inline" functions read (0x181b80, 0x1825c0).
   - The values are the chip's too: D3DCMP_ALWAYS is 0x207, not 8.

   Names, and where each comes from:
   - the functions: found by open signature sets and the program's own list of library numbers: likely, not proven. tools/xbox/libnames.txt has
     those that the game's source uses; the whole result, work/xbox/libnames.tsv, is not there after a build: docs/xbox/library-names.md says what
     makes it.
   - the library's variables: libs/xbox/D3D8 defines them, and both sides must use one name, or the linker does not bring them together. D3D__ with two
     underscores is the kit's form: that whole result has D3D__pDevice, D3D__Device and D3D__NullHardware by the program's own list of library
     numbers. (The signature sets write D3D_g_ instead, for D3D__pDevice too.) That list has none of the four used here. D3D__RenderState is what an open
     project quotes from the kit's inline functions (docs/xbox/native-port.md); D3D__IndexData is our name.
   - states, values and structures that the PC's Direct3D 8 has too: the PC's names (the public Windows headers the PC source is built with).
     For the states that gs_state.c, d3d_device.c and screen_tex.c set, that the thing is the same is shown by the place the game's own code
     gives it, compared with the PC source. The others (the stencil states, color write, cull mode, texture factor) are named after the
     library's own functions and by their order among the others, for the files that will need them: likely, not shown here.
   - what only the Xbox has: where docs/xbox/drawing.md records a public source, its name, and the comment says so
     (D3DFMT_LIN_A8R8G8B8, D3DMULTISAMPLE_NONE, D3DPT_QUADLIST, the fields of D3DPIXELSHADERDEF). The states
     D3DRS_BLENDCOLOR and D3DRS_DEPTHCLIPCONTROL have their names from the open signature set's list of states, D3DRS_STENCILCULLENABLE from
     the library's function. Where the names D3DBLEND_CONSTANTALPHA and D3DBLEND_INVCONSTANTALPHA come from is not known. Everything else has
     a plain name of ours and says so: the other ways of sampling, the flag of the device's parameters, the constants' mode, the dirty bits,
     the chip's commands, the gamepad's structures.
   - of a structure only the fields the game touches have a name; the rest is padding with its size.
   - D3DDevice_SetRenderState, _GetRenderState, _SetTextureStageState, _GetTextureStageState, _CreateTexture, _CreateVertexBuffer, _CreateIndexBuffer,
     D3DVertexBuffer_Lock and D3DTexture_GetSurfaceLevel are inline functions of ours, no functions of the program. SetRenderState, CreateTexture,
     CreateVertexBuffer, CreateIndexBuffer, Lock and GetSurfaceLevel are names that the open signature sets have
     (toolchain/downloads/xbsymboldatabase); the other three are formed in the same manner.
   Declared is not called: of Direct3D, D3DX and XGraphics 83 functions of the library are declared here and in xbox_d3d_sg.h, but the game calls
   63 of them. The 20 others are functions for one render state each (D3DDevice_SetRenderState_...), which stand here only because
   D3DDevice_SetRenderState below has a line for every state.
   xbox_d3d_sg.h adds what only sglib's files use.
   */
#ifndef XBOX_D3D_H
#define XBOX_D3D_H
#define _D3D8_H_                        /* the guard of the PC's <d3d8.h>: this header takes its place */
#include <windows.h>
#ifdef __cplusplus
extern "C" {
#endif

/* ---------------------------------------------------------------- what the library hands out
   Only pointers to these are used; what is known of their contents is said where a function reads them. */
typedef struct IDirect3DDevice8 IDirect3DDevice8;
typedef struct IDirect3D8 IDirect3D8;
typedef struct IDirect3DSurface8 IDirect3DSurface8;
typedef struct IDirect3DTexture8 IDirect3DTexture8;         /* the tag is the name, as in the PC's header: other headers write `struct IDirect3DTexture8 *` */
typedef struct IDirect3DVertexBuffer8 IDirect3DVertexBuffer8;
typedef struct IDirect3DIndexBuffer8 IDirect3DIndexBuffer8;
typedef struct IDirect3DPalette8 IDirect3DPalette8;
typedef DWORD D3DCOLOR;
typedef int D3DFORMAT;
typedef int D3DPOOL;
typedef int D3DMULTISAMPLE_TYPE;
typedef struct D3DLOCKED_RECT { INT Pitch; void *pBits; } D3DLOCKED_RECT;
/* What D3DTexture_GetLevelDesc fills in. Only the two fields sf_message.c reads have a name (0x156f18, 0x156f1e: handed on as width and
   height); the size is not shown beyond that: the game's one such variable has 0x20 bytes of room (0xf29440 to 0xf29460). */
typedef struct D3DSURFACE_DESC { DWORD unused_00[5]; UINT Width, Height; } D3DSURFACE_DESC;

/* the shapes a draw call takes; the numbers are those gsSetPrim stores (0x13449 and on). 3 and 8 to 10 are shapes the PC does not have */
typedef enum D3DPRIMITIVETYPE {
    D3DPT_POINTLIST = 1,
    D3DPT_LINELIST = 2,
    D3DPT_LINESTRIP = 4,
    D3DPT_TRIANGLELIST = 5,
    D3DPT_TRIANGLESTRIP = 6,
    D3DPT_TRIANGLEFAN = 7,
    D3DPT_QUADLIST = 8,                 /* Xbox only: four corners each. The name: X_D3DPT_QUADLIST in Cxbx-Reloaded
                                           (docs/xbox/drawing.md, section 2) */
    D3DPT_FORCE_DWORD = 0x7fffffff
} D3DPRIMITIVETYPE;

#define D3D_OK 0
#define D3DCOLOR_ARGB(a, r, g, b) ((D3DCOLOR)((((a) & 0xff) << 24) | (((r) & 0xff) << 16) | (((g) & 0xff) << 8) | ((b) & 0xff)))

/* ---------------------------------------------------------------- render states
   The number is the state's place in D3D__RenderState (0x18ff30): the game writes D3DRS_ZFUNC's value to 0x190014, which is place 57. */
typedef enum D3DRENDERSTATETYPE {
    /* simple: places 0 to 91 */
    D3DRS_ZFUNC = 57,
    D3DRS_ALPHAFUNC = 58,
    D3DRS_ALPHABLENDENABLE = 59,
    D3DRS_ALPHATESTENABLE = 60,
    D3DRS_ALPHAREF = 61,
    D3DRS_SRCBLEND = 62,
    D3DRS_DESTBLEND = 63,
    D3DRS_ZWRITEENABLE = 64,
    D3DRS_DITHERENABLE = 65,
    D3DRS_SHADEMODE = 66,
    D3DRS_COLORWRITEENABLE = 67,
    D3DRS_STENCILZFAIL = 68,
    D3DRS_STENCILPASS = 69,
    D3DRS_STENCILFUNC = 70,
    D3DRS_STENCILREF = 71,
    D3DRS_STENCILMASK = 72,
    D3DRS_STENCILWRITEMASK = 73,
    D3DRS_BLENDOP = 74,
    D3DRS_BLENDCOLOR = 75,              /* Xbox only: the fixed color and alpha that D3DBLEND_CONSTANTALPHA and its like blend with. The name:
                                           the same list as for the next one, where it is written D3DRS_BlendColor */
    D3DRS_DEPTHCLIPCONTROL = 82,        /* Xbox only. The name: the open signature set's list of states (toolchain/downloads/xbsymboldatabase,
                                           manual_d3d8__ltcg.h). What it does the program does not show: the game only keeps it and puts it
                                           back (DrawVolume), and the library sends it again with every D3DRS_ZENABLE (0x182dd7) */
    D3DRS_SIMPLE_MAX = 92,
    /* deferred: places 92 to 135 */
    D3DRS_FOGENABLE = 92,
    D3DRS_FOGTABLEMODE = 93,
    D3DRS_RANGEFOGENABLE = 97,
    D3DRS_LIGHTING = 102,
    D3DRS_SPECULARENABLE = 103,
    D3DRS_LOCALVIEWER = 104,
    D3DRS_AMBIENT = 115,
    D3DRS_DEFERRED_MAX = 136,
    /* the rest: a function each */
    D3DRS_VERTEXBLEND = 137,
    D3DRS_FOGCOLOR = 138,
    D3DRS_FILLMODE = 139,
    D3DRS_ZENABLE = 143,
    D3DRS_STENCILENABLE = 144,
    D3DRS_STENCILFAIL = 145,
    D3DRS_CULLMODE = 147,
    D3DRS_TEXTUREFACTOR = 148,
    D3DRS_MULTISAMPLEANTIALIAS = 152,
    D3DRS_STENCILCULLENABLE = 162       /* Xbox only. Its function writes place 162 (0x182fe0) */
} D3DRENDERSTATETYPE;

/* the chip's command for a simple state, as the library's table at 0x1fc938 has it: 0x40000 says that one value follows */
#define NV_COMMAND(method) (0x40000 + (method))
#define NV_ZFUNC            NV_COMMAND(0x354)
#define NV_ALPHAFUNC        NV_COMMAND(0x33c)
#define NV_ALPHABLENDENABLE NV_COMMAND(0x304)
#define NV_ALPHATESTENABLE  NV_COMMAND(0x300)
#define NV_ALPHAREF         NV_COMMAND(0x340)
#define NV_SRCBLEND         NV_COMMAND(0x344)
#define NV_DESTBLEND        NV_COMMAND(0x348)
#define NV_ZWRITEENABLE     NV_COMMAND(0x35c)
#define NV_DITHERENABLE     NV_COMMAND(0x310)
#define NV_SHADEMODE        NV_COMMAND(0x37c)
#define NV_COLORWRITEENABLE NV_COMMAND(0x358)
#define NV_STENCILZFAIL     NV_COMMAND(0x374)
#define NV_STENCILPASS      NV_COMMAND(0x378)
#define NV_STENCILFUNC      NV_COMMAND(0x364)
#define NV_STENCILREF       NV_COMMAND(0x368)
#define NV_STENCILMASK      NV_COMMAND(0x36c)
#define NV_STENCILWRITEMASK NV_COMMAND(0x360)
#define NV_BLENDOP          NV_COMMAND(0x350)
#define NV_BLENDCOLOR       NV_COMMAND(0x34c)
#define NV_DEPTHCLIPCONTROL NV_COMMAND(0x1d78)

/* bits of D3D__DirtyFlags: what the library has to send again before the next draw. The names are ours, after the states that set them. */
#define D3DDIRTY_TEXTURE_STAGE(stage) (1 << (stage))    /* texture stage states 0 to 11 of that stage (addressing, filters) */
#define D3DDIRTY_TEXTURE_STAGES 0xf     /* the same of all four stages */
#define D3DDIRTY_TRANSFORM   0x200      /* a guess, by what else sets it in the table: only D3DRS_LIGHTING is seen here */
#define D3DDIRTY_COMBINERS   0x800      /* texture stage states 12 to 20: how texture and color are mixed */
#define D3DDIRTY_LIGHTS      0x1000
#define D3DDIRTY_FOG         0x2000

/* values */
#define D3DCMP_NEVER        0x200
#define D3DCMP_LESS         0x201
#define D3DCMP_EQUAL        0x202
#define D3DCMP_LESSEQUAL    0x203
#define D3DCMP_GREATER      0x204
#define D3DCMP_NOTEQUAL     0x205
#define D3DCMP_GREATEREQUAL 0x206
#define D3DCMP_ALWAYS       0x207
#define D3DBLEND_ZERO             0
#define D3DBLEND_ONE              1
#define D3DBLEND_SRCALPHA         0x302
#define D3DBLEND_INVSRCALPHA      0x303
#define D3DBLEND_DESTALPHA        0x304
#define D3DBLEND_INVDESTALPHA     0x305
#define D3DBLEND_CONSTANTALPHA    0x8003            /* Xbox only: the alpha of D3DRS_BLENDCOLOR. Origin of this name and the next: not known */
#define D3DBLEND_INVCONSTANTALPHA 0x8004
#define D3DBLENDOP_ADD            0x8006
#define D3DBLENDOP_SUBTRACT       0x800a
#define D3DBLENDOP_REVSUBTRACT    0x800b
#define D3DSHADE_FLAT       0x1d00
#define D3DSHADE_GOURAUD    0x1d01
#define D3DFILL_SOLID       0x1b02
#define D3DCULL_NONE        0
#define D3DCULL_CW          0x900
#define D3DCULL_CCW         0x901
#define D3DFOG_NONE         0
#define D3DZB_FALSE         0
#define D3DZB_TRUE          1
#define D3DVBF_DISABLE      0
/* what is done with a pixel's stencil value: the chip's numbers, as StencilCount (0x3569f, 0x356b8) and DrawVolume (DECR: 0x2c6b8) pass them. The names are the PC's for
   the same three actions (erode_crack_3ldk.c and DrawVolume set them where the PC source does) */
#define D3DSTENCILOP_KEEP   0x1e00
#define D3DSTENCILOP_INCR   0x8507
#define D3DSTENCILOP_DECR   0x8508

extern DWORD D3D__RenderState[];       /* 0x18ff30 */
extern DWORD D3D__DirtyFlags;          /* 0x18fd28 */
void __fastcall D3DDevice_SetRenderState_Simple(DWORD command, DWORD value);        /* 0x181b50 */
/* the functions of the states from 136 on, in the order of the library's table (0x18df18) */
void __stdcall D3DDevice_SetRenderState_PSTextureModes(DWORD value);               /* 136: 0x181b20 */
void __stdcall D3DDevice_SetRenderState_VertexBlend(DWORD value);                  /* 137: 0x182370 */
void __stdcall D3DDevice_SetRenderState_FogColor(DWORD value);                     /* 138: 0x181ed0 */
void __stdcall D3DDevice_SetRenderState_FillMode(DWORD value);                     /* 139: 0x182240 */
void __stdcall D3DDevice_SetRenderState_BackFillMode(DWORD value);                 /* 140: 0x182290 */
void __stdcall D3DDevice_SetRenderState_TwoSidedLighting(DWORD value);             /* 141: 0x1822f0 */
void __stdcall D3DDevice_SetRenderState_NormalizeNormals(DWORD value);             /* 142: 0x181fd0 */
void __stdcall D3DDevice_SetRenderState_ZEnable(DWORD value);                      /* 143: 0x182da0 */
void __stdcall D3DDevice_SetRenderState_StencilEnable(DWORD value);                /* 144: 0x182e30 */
void __stdcall D3DDevice_SetRenderState_StencilFail(DWORD value);                  /* 145: 0x182ed0 */
void __stdcall D3DDevice_SetRenderState_FrontFace(DWORD value);                    /* 146: 0x181f90 */
void __stdcall D3DDevice_SetRenderState_CullMode(DWORD value);                     /* 147: 0x181f20 */
void __stdcall D3DDevice_SetRenderState_TextureFactor(DWORD value);                /* 148: 0x182010 */
void __stdcall D3DDevice_SetRenderState_ZBias(DWORD value);                        /* 149: 0x182160 */
void __stdcall D3DDevice_SetRenderState_LogicOp(DWORD value);                      /* 150: 0x1821e0 */
void __stdcall D3DDevice_SetRenderState_EdgeAntiAlias(DWORD value);                /* 151: 0x181e50 */
void __stdcall D3DDevice_SetRenderState_MultiSampleAntiAlias(DWORD value);         /* 152: 0x183110 */
void __stdcall D3DDevice_SetRenderState_MultiSampleMask(DWORD value);              /* 153: 0x183190 */
void __stdcall D3DDevice_SetRenderState_MultiSampleMode(DWORD value);              /* 154: 0x1830b0 */
void __stdcall D3DDevice_SetRenderState_MultiSampleRenderTargetMode(DWORD value);  /* 155: 0x1830e0 */
void __stdcall D3DDevice_SetRenderState_ShadowFunc(DWORD value);                   /* 156: 0x181e90 */
void __stdcall D3DDevice_SetRenderState_LineWidth(DWORD value);                    /* 157: 0x182070 */
void __stdcall D3DDevice_SetRenderState_SampleAlpha(DWORD value);                  /* 158: 0x1831e0 */
void __stdcall D3DDevice_SetRenderState_Dxt1NoiseEnable(DWORD value);              /* 159: 0x1820e0 */
void __stdcall D3DDevice_SetRenderState_YuvEnable(DWORD value);                    /* 160: 0x182f40 */
void __stdcall D3DDevice_SetRenderState_OcclusionCullEnable(DWORD value);          /* 161: 0x182f70 */
void __stdcall D3DDevice_SetRenderState_StencilCullEnable(DWORD value);            /* 162: 0x182fe0 */
void __stdcall D3DDevice_SetRenderState_RopZCmpAlwaysRead(DWORD value);            /* 163: 0x183050 */
void __stdcall D3DDevice_SetRenderState_RopZRead(DWORD value);                     /* 164: 0x183070 */
void __stdcall D3DDevice_SetRenderState_DoNotCullUncompressed(DWORD value);        /* 165: 0x183090 */

/* The chip's command for a simple state: all 84 that the library's table has (0x1fc938). From 84 on it repeats one command, that of state 54. A state
   that has no name here is set nowhere in the game's source. */
static __forceinline DWORD d3dSimpleCommand(D3DRENDERSTATETYPE state)
{
    switch (state) {
    case 0: return NV_COMMAND(0x260);
    case 1: return NV_COMMAND(0x264);
    case 2: return NV_COMMAND(0x268);
    case 3: return NV_COMMAND(0x26c);
    case 4: return NV_COMMAND(0x270);
    case 5: return NV_COMMAND(0x274);
    case 6: return NV_COMMAND(0x278);
    case 7: return NV_COMMAND(0x27c);
    case 8: return NV_COMMAND(0x288);
    case 9: return NV_COMMAND(0x28c);
    case 10: return NV_COMMAND(0xa60);
    case 11: return NV_COMMAND(0xa64);
    case 12: return NV_COMMAND(0xa68);
    case 13: return NV_COMMAND(0xa6c);
    case 14: return NV_COMMAND(0xa70);
    case 15: return NV_COMMAND(0xa74);
    case 16: return NV_COMMAND(0xa78);
    case 17: return NV_COMMAND(0xa7c);
    case 18: return NV_COMMAND(0xa80);
    case 19: return NV_COMMAND(0xa84);
    case 20: return NV_COMMAND(0xa88);
    case 21: return NV_COMMAND(0xa8c);
    case 22: return NV_COMMAND(0xa90);
    case 23: return NV_COMMAND(0xa94);
    case 24: return NV_COMMAND(0xa98);
    case 25: return NV_COMMAND(0xa9c);
    case 26: return NV_COMMAND(0xaa0);
    case 27: return NV_COMMAND(0xaa4);
    case 28: return NV_COMMAND(0xaa8);
    case 29: return NV_COMMAND(0xaac);
    case 30: return NV_COMMAND(0xab0);
    case 31: return NV_COMMAND(0xab4);
    case 32: return NV_COMMAND(0xab8);
    case 33: return NV_COMMAND(0xabc);
    case 34: return NV_COMMAND(0xac0);
    case 35: return NV_COMMAND(0xac4);
    case 36: return NV_COMMAND(0xac8);
    case 37: return NV_COMMAND(0xacc);
    case 38: return NV_COMMAND(0xad0);
    case 39: return NV_COMMAND(0xad4);
    case 40: return NV_COMMAND(0xad8);
    case 41: return NV_COMMAND(0xadc);
    case 42: return NV_COMMAND(0x17f8);
    case 43: return NV_COMMAND(0x1e20);
    case 44: return NV_COMMAND(0x1e24);
    case 45: return NV_COMMAND(0x1e40);
    case 46: return NV_COMMAND(0x1e44);
    case 47: return NV_COMMAND(0x1e48);
    case 48: return NV_COMMAND(0x1e4c);
    case 49: return NV_COMMAND(0x1e50);
    case 50: return NV_COMMAND(0x1e54);
    case 51: return NV_COMMAND(0x1e58);
    case 52: return NV_COMMAND(0x1e5c);
    case 53: return NV_COMMAND(0x1e60);
    case 54: return NV_COMMAND(0x1d90);
    case 55: return NV_COMMAND(0x1e74);
    case 56: return NV_COMMAND(0x1e78);
    case D3DRS_ZFUNC: return NV_ZFUNC;
    case D3DRS_ALPHAFUNC: return NV_ALPHAFUNC;
    case D3DRS_ALPHABLENDENABLE: return NV_ALPHABLENDENABLE;
    case D3DRS_ALPHATESTENABLE: return NV_ALPHATESTENABLE;
    case D3DRS_ALPHAREF: return NV_ALPHAREF;
    case D3DRS_SRCBLEND: return NV_SRCBLEND;
    case D3DRS_DESTBLEND: return NV_DESTBLEND;
    case D3DRS_ZWRITEENABLE: return NV_ZWRITEENABLE;
    case D3DRS_DITHERENABLE: return NV_DITHERENABLE;
    case D3DRS_SHADEMODE: return NV_SHADEMODE;
    case D3DRS_COLORWRITEENABLE: return NV_COLORWRITEENABLE;
    case D3DRS_STENCILZFAIL: return NV_STENCILZFAIL;
    case D3DRS_STENCILPASS: return NV_STENCILPASS;
    case D3DRS_STENCILFUNC: return NV_STENCILFUNC;
    case D3DRS_STENCILREF: return NV_STENCILREF;
    case D3DRS_STENCILMASK: return NV_STENCILMASK;
    case D3DRS_STENCILWRITEMASK: return NV_STENCILWRITEMASK;
    case D3DRS_BLENDOP: return NV_BLENDOP;
    case D3DRS_BLENDCOLOR: return NV_BLENDCOLOR;
    case 76: return NV_COMMAND(0x9f8);
    case 77: return NV_COMMAND(0x384);
    case 78: return NV_COMMAND(0x388);
    case 79: return NV_COMMAND(0x330);
    case 80: return NV_COMMAND(0x334);
    case 81: return NV_COMMAND(0x338);
    case D3DRS_DEPTHCLIPCONTROL: return NV_DEPTHCLIPCONTROL;
    case 83: return NV_COMMAND(0x147c);
    default: return NV_COMMAND(0x1d90);
    }
}

/* The bits a deferred state sets, as the library's table has them (0x1fc888 on, for the states 92 to 135; the last twelve set no bit).
   MATCH: a constant expression, not a function with a `switch` like d3dSimpleCommand. The program joins the bits of two states that are
   set one after the other into one instruction (d3dStart, 0x1268a: `or edx, 0x3000` for SPECULARENABLE and LOCALVIEWER), and this form
   gives that; with a `switch` 159 bytes of d3dStart differ. */
#define D3DRS_DIRTY(state) \
    ((state) == D3DRS_FOGENABLE || (state) == D3DRS_FOGTABLEMODE || (state) == 94 || (state) == 95 || (state) == 96 || \
     (state) == D3DRS_RANGEFOGENABLE ? D3DDIRTY_FOG : \
     (state) == 98 || (state) == 99 || (state) == 100 || (state) == 101 ? D3DDIRTY_TEXTURE_STAGES : \
     (state) == D3DRS_LIGHTING ? D3DDIRTY_LIGHTS | D3DDIRTY_TRANSFORM : \
     (state) == D3DRS_SPECULARENABLE ? D3DDIRTY_LIGHTS | D3DDIRTY_FOG : \
     (state) == 118 ? 0x900 : \
     (state) == 116 || (state) == 117 || (state) == 119 || (state) == 120 || (state) == 121 || (state) == 122 || (state) == 123 ? 0x100 : \
     (state) < 124 ? D3DDIRTY_LIGHTS : 0)

/* Sets a render state. The library's own function for a state that is not known in advance (0x181b80) has the same three kinds; it finds the command, the bits and, from
   136 on, the function to call in tables.
   MATCH: every state the library knows is here, not only those the game sets (20 of the functions named here are for states that it never sets). The compiler numbers the variables and expressions of a function, those of its inline functions too, and
   the order of a few sums and products in DrawPartNoLight, DrawPartPhong and DrawPartBlinn (model3_vu1.c) hangs on these numbers. With only the states the game sets, as it stood here
   before, or a `switch` for the last kind, or ranges in D3DRS_DIRTY, one to three of the three do not match. Which form Microsoft's header had is not shown by that: other complete
   forms give DrawPartNoLight's bytes too. */
static __forceinline void D3DDevice_SetRenderState(D3DRENDERSTATETYPE state, DWORD value)
{
    if (state < D3DRS_SIMPLE_MAX) {
        D3DDevice_SetRenderState_Simple(d3dSimpleCommand(state), value);
        D3D__RenderState[state] = value;
    } else if (state < D3DRS_DEFERRED_MAX) {
        D3D__DirtyFlags |= D3DRS_DIRTY(state);
        D3D__RenderState[state] = value;
    } else {
        if (state == 136) D3DDevice_SetRenderState_PSTextureModes(value);
        else if (state == D3DRS_VERTEXBLEND) D3DDevice_SetRenderState_VertexBlend(value);
        else if (state == D3DRS_FOGCOLOR) D3DDevice_SetRenderState_FogColor(value);
        else if (state == D3DRS_FILLMODE) D3DDevice_SetRenderState_FillMode(value);
        else if (state == 140) D3DDevice_SetRenderState_BackFillMode(value);
        else if (state == 141) D3DDevice_SetRenderState_TwoSidedLighting(value);
        else if (state == 142) D3DDevice_SetRenderState_NormalizeNormals(value);
        else if (state == D3DRS_ZENABLE) D3DDevice_SetRenderState_ZEnable(value);
        else if (state == D3DRS_STENCILENABLE) D3DDevice_SetRenderState_StencilEnable(value);
        else if (state == D3DRS_STENCILFAIL) D3DDevice_SetRenderState_StencilFail(value);
        else if (state == 146) D3DDevice_SetRenderState_FrontFace(value);
        else if (state == D3DRS_CULLMODE) D3DDevice_SetRenderState_CullMode(value);
        else if (state == D3DRS_TEXTUREFACTOR) D3DDevice_SetRenderState_TextureFactor(value);
        else if (state == 149) D3DDevice_SetRenderState_ZBias(value);
        else if (state == 150) D3DDevice_SetRenderState_LogicOp(value);
        else if (state == 151) D3DDevice_SetRenderState_EdgeAntiAlias(value);
        else if (state == D3DRS_MULTISAMPLEANTIALIAS) D3DDevice_SetRenderState_MultiSampleAntiAlias(value);
        else if (state == 153) D3DDevice_SetRenderState_MultiSampleMask(value);
        else if (state == 154) D3DDevice_SetRenderState_MultiSampleMode(value);
        else if (state == 155) D3DDevice_SetRenderState_MultiSampleRenderTargetMode(value);
        else if (state == 156) D3DDevice_SetRenderState_ShadowFunc(value);
        else if (state == 157) D3DDevice_SetRenderState_LineWidth(value);
        else if (state == 158) D3DDevice_SetRenderState_SampleAlpha(value);
        else if (state == 159) D3DDevice_SetRenderState_Dxt1NoiseEnable(value);
        else if (state == 160) D3DDevice_SetRenderState_YuvEnable(value);
        else if (state == 161) D3DDevice_SetRenderState_OcclusionCullEnable(value);
        else if (state == D3DRS_STENCILCULLENABLE) D3DDevice_SetRenderState_StencilCullEnable(value);
        else if (state == 163) D3DDevice_SetRenderState_RopZCmpAlwaysRead(value);
        else if (state == 164) D3DDevice_SetRenderState_RopZRead(value);
        else if (state == 165) D3DDevice_SetRenderState_DoNotCullUncompressed(value);
    }
}

static __forceinline void D3DDevice_GetRenderState(D3DRENDERSTATETYPE state, DWORD *value) { *value = D3D__RenderState[state]; }

#define IDirect3DDevice8_SetRenderState(dev, state, value) D3DDevice_SetRenderState(state, value)
#define IDirect3DDevice8_GetRenderState(dev, state, value) D3DDevice_GetRenderState(state, value)

/* ---------------------------------------------------------------- texture stage states
   The number is the state's place in its stage's 32 of D3D__TextureState (0x18fd30): stage 0's D3DTSS_COLOROP is at 0x18fd60. */
typedef enum D3DTEXTURESTAGESTATETYPE {
    D3DTSS_ADDRESSU = 0,
    D3DTSS_ADDRESSV = 1,
    D3DTSS_ADDRESSW = 2,
    D3DTSS_MAGFILTER = 3,
    D3DTSS_MINFILTER = 4,
    D3DTSS_COLOROP = 12,
    D3DTSS_COLORARG1 = 14,
    D3DTSS_COLORARG2 = 15,
    D3DTSS_ALPHAOP = 16,
    D3DTSS_ALPHAARG1 = 18,
    D3DTSS_ALPHAARG2 = 19
} D3DTEXTURESTAGESTATETYPE;

#define D3DTADDRESS_WRAP    1
#define D3DTADDRESS_CLAMP   3
#define D3DTEXF_POINT       1
#define D3DTEXF_LINEAR      2
#define D3DTOP_DISABLE      1
#define D3DTOP_SELECTARG1   2
#define D3DTOP_SELECTARG2   3
#define D3DTOP_MODULATE     4
#define D3DTOP_ADD          7
#define D3DTOP_MODULATECOLOR_ADDALPHA 0x13
#define D3DTA_DIFFUSE       0
#define D3DTA_CURRENT       1
#define D3DTA_TEXTURE       2
#define D3DTA_TFACTOR       3

extern DWORD D3D__TextureState[4][32];     /* 0x18fd30 */

/* All texture stage states the game sets are deferred. (The library's own function knows more kinds, and sets more bits for D3DTSS_COLOROP
   with a value from 0x19 on: 0x1825c0.) */
static __forceinline void D3DDevice_SetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE state, DWORD value)
{
    if (state < D3DTSS_COLOROP) D3D__DirtyFlags |= D3DDIRTY_TEXTURE_STAGE(stage);
    else D3D__DirtyFlags |= D3DDIRTY_COMBINERS;
    D3D__TextureState[stage][state] = value;
}

static __forceinline void D3DDevice_GetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE state, DWORD *value)
{
    *value = D3D__TextureState[stage][state];
}

#define IDirect3DDevice8_SetTextureStageState(dev, stage, state, value) D3DDevice_SetTextureStageState(stage, state, value)
#define IDirect3DDevice8_GetTextureStageState(dev, stage, state, value) D3DDevice_GetTextureStageState(stage, state, value)

/* ---------------------------------------------------------------- the library's functions
   Each is at one address in the program, which stands behind it (the names: see the top of this file); the parameters are those the game's calls
   show, named after the PC's method of the same name where there is one. */
/* what D3DDevice_Clear clears. The colors are four bits on the Xbox, one for each channel */
#define D3DCLEAR_ZBUFFER 0x01
#define D3DCLEAR_STENCIL 0x02
#define D3DCLEAR_TARGET  0xf0
/* texture formats: the numbers the game passes. D3DFMT_LIN_A8R8G8B8 is the public name of 0x12 (docs/xbox/drawing.md:
   Cxbx); the others have the PC's names for the format that the game's use shows (the back buffer and depth buffer d3dStart asks for, the
   16-bit texture of the disc error picture) */
#define D3DFMT_R5G6B5       5
#define D3DFMT_A8R8G8B8     6
#define D3DFMT_LIN_A8R8G8B8 0x12        /* "linear": not swizzled, any size; a texture that is drawn into must be so */
#define D3DFMT_P8           0xb         /* a byte for each pixel, which chooses a color of the palette (sfMessagePcInit, 0x1571b7): the PC's name */
#define D3DFMT_D24S8        0x2a
#define D3DPOOL_MANAGED     1
#define D3DUSAGE_RENDERTARGET 1

void __stdcall D3DDevice_Clear(DWORD count, const void *rects, DWORD flags, D3DCOLOR color, float z, DWORD stencil);               /* 0x17fd70 */
DWORD __stdcall D3DDevice_Swap(DWORD flags);                                                                                       /* 0x17fbc0  gives the library's count of swaps; the game ignores it */
void __stdcall D3DDevice_SetTexture(DWORD stage, IDirect3DTexture8 *texture);                                                      /* 0x180ee0 */
void __stdcall D3DDevice_SetPalette(DWORD stage, void *palette);                                                                   /* 0x181090  the color table of a texture that has one */
#define IDirect3DDevice8_Clear(dev, count, rects, flags, color, z, stencil) D3DDevice_Clear(count, rects, flags, color, z, stencil)
#define IDirect3DDevice8_Present(dev, a, b, c, d) D3DDevice_Swap(0)
#define IDirect3DDevice8_SetTexture(dev, stage, texture) D3DDevice_SetTexture(stage, texture)

/* ---- making the device. The structures have the PC's fields; sizes and the places of the fields that the game uses are the program's
   (d3dStart, 0x123b0). */
typedef struct D3DDISPLAYMODE { DWORD unused[5]; } D3DDISPLAYMODE;                    /* 0x14 bytes; the game reads none of it */
typedef struct D3DADAPTER_IDENTIFIER8 { DWORD unused[0x10b]; } D3DADAPTER_IDENTIFIER8;  /* 0x42c bytes; copied, never read */
typedef struct D3DCAPS8 {               /* 0xd4 bytes, as on the PC; the five fields d3dStart reads have the PC's names */
    DWORD unused_00[3];
    DWORD Caps2;                        /* 0c */
    DWORD unused_10[11];
    DWORD TextureCaps;                  /* 3c */
    DWORD unused_40[6];
    DWORD MaxTextureWidth, MaxTextureHeight;    /* 58, 5c */
    DWORD unused_60[2];
    DWORD MaxTextureAspectRatio;        /* 68 */
    DWORD unused_6c[26];
} D3DCAPS8;
typedef struct D3DPRESENT_PARAMETERS {  /* 0x44 bytes: d3dStart clears that many. The fields the game sets have the PC's names and lie where
                                           the PC has them */
    UINT BackBufferWidth, BackBufferHeight;     /* 00, 04 */
    D3DFORMAT BackBufferFormat;                 /* 08 */
    UINT BackBufferCount;                       /* 0c */
    D3DMULTISAMPLE_TYPE MultiSampleType;        /* 10 */
    DWORD SwapEffect;                           /* 14 */
    DWORD unused_18[2];                         /* 18 on the PC the window and whether the game runs in one */
    BOOL EnableAutoDepthStencil;                /* 20 */
    D3DFORMAT AutoDepthStencilFormat;           /* 24 */
    DWORD Flags;                                /* 28 */
    DWORD unused_2c;                            /* 2c on the PC the refresh rate */
    UINT FullScreen_PresentationInterval;       /* 30 */
    DWORD unused_34[4];                         /* 34 the PC's structure ends at 0x34; the game leaves these 0 */
} D3DPRESENT_PARAMETERS;
#define D3D_SDK_VERSION 0
#define D3DDEVTYPE_HAL 1
#define D3DENUM_NO_WHQL_LEVEL 2
#define D3DRTYPE_TEXTURE 3
#define D3DCAPS2_CANRENDERWINDOWED 0x80000
#define D3DPTEXTURECAPS_SQUAREONLY 0x20
#define D3DCREATE_HARDWARE_VERTEXPROCESSING 0x40
#define D3DSWAPEFFECT_DISCARD 1
#define D3DPRESENT_INTERVAL_ONE 1               /* a new frame at every refresh of the screen */
#define D3DPRESENT_INTERVAL_TWO 2               /* at every second one */
#define XB_PRESENT_FLAG_100 0x100               /* d3dStart sets this bit in Flags. What it does was not followed into the library; the name
                                                   is ours */
#define D3DFMT_X8R8G8B8     7
#define D3DFMT_DXT1         0xc
#define D3DFMT_DXT3         0xe
#define D3DFMT_DXT5         0xf
/* How each pixel is sampled (antialiasing). Only D3DMULTISAMPLE_NONE is ever passed; its name and number are public
   (docs/xbox/drawing.md: Cxbx). The other ten numbers are those screenSetScale and screenInit know (0x127e0, 0x129b0), and
   their names are ours, made from what those two functions do with each: the last two digits are how many times wider and higher the copy
   of the back buffer is made; with 0x1000 the scale that screenScaleX and Y give stays 1 (1.5 for 3 x 3) and the shift is 0.03125
   ("multi"), with 0x2000 the scale is the buffer's and the shift 0.53125 ("super"). What the digit in between means the game does not
   show (_B, _C). */
#define D3DMULTISAMPLE_NONE     0x0011
#define XB_SAMPLE_MULTI_2X1     0x1021
#define XB_SAMPLE_MULTI_2X1_B   0x1121
#define XB_SAMPLE_SUPER_2X1     0x2021
#define XB_SAMPLE_SUPER_1X2     0x2012
#define XB_SAMPLE_MULTI_2X2     0x1022
#define XB_SAMPLE_MULTI_2X2_C   0x1222
#define XB_SAMPLE_SUPER_2X2     0x2022
#define XB_SAMPLE_SUPER_2X2_C   0x2222
#define XB_SAMPLE_MULTI_3X3_C   0x1233
#define XB_SAMPLE_SUPER_3X3_C   0x2233

IDirect3D8 *__stdcall Direct3DCreate8(UINT sdk_version);                                                                           /* 0x1818a0  returns 1. Not in libnames.tsv:
                                                                                                                                      the PC's name for the call d3dStart makes here */
void __stdcall Direct3D_SetPushBufferSize(DWORD size, DWORD kick_off_size);                                                        /* 0x181a50 */
HRESULT __stdcall Direct3D_GetAdapterIdentifier(UINT adapter, DWORD flags, D3DADAPTER_IDENTIFIER8 *id);                            /* 0x1818b0 */
HRESULT __stdcall Direct3D_GetDeviceCaps(UINT adapter, DWORD type, D3DCAPS8 *caps);                                                /* 0x1818e0 */
HRESULT __stdcall Direct3D_CheckDeviceFormat(UINT adapter, DWORD type, D3DFORMAT adapter_format, DWORD usage, DWORD rtype, D3DFORMAT format);  /* 0x1819d0 */
HRESULT __stdcall Direct3D_GetAdapterDisplayMode(UINT adapter, D3DDISPLAYMODE *mode);                                              /* 0x181910 */
HRESULT __stdcall Direct3D_CreateDevice(UINT adapter, DWORD type, HWND window, DWORD flags, D3DPRESENT_PARAMETERS *param, IDirect3DDevice8 **dev);  /* 0x181a70 */
#define IDirect3D8_GetAdapterCount(d3d) 1       /* the caller's loop is still in the program, with the 1 written into it */
#define IDirect3D8_GetAdapterIdentifier(d3d, adapter, flags, id) Direct3D_GetAdapterIdentifier(adapter, flags, id)
#define IDirect3D8_GetDeviceCaps(d3d, adapter, type, caps) Direct3D_GetDeviceCaps(adapter, type, caps)
#define IDirect3D8_CheckDeviceFormat(d3d, adapter, type, adapter_format, usage, rtype, format) Direct3D_CheckDeviceFormat(adapter, type, adapter_format, usage, rtype, format)
#define IDirect3D8_GetAdapterDisplayMode(d3d, adapter, mode) Direct3D_GetAdapterDisplayMode(adapter, mode)
#define IDirect3D8_CreateDevice(d3d, adapter, type, window, flags, param, dev) Direct3D_CreateDevice(adapter, type, window, flags, param, dev)

HRESULT __stdcall D3DDevice_Reset(D3DPRESENT_PARAMETERS *param);                                                                   /* 0x1805c0 */
IDirect3DSurface8 *__stdcall D3DDevice_GetBackBuffer2(int no);                                                                     /* 0x1808f0 */
IDirect3DSurface8 *__stdcall D3DDevice_GetRenderTarget2(void);                                                                     /* 0x180c70 */
IDirect3DSurface8 *__stdcall D3DDevice_GetDepthStencilSurface2(void);                                                              /* 0x180c90 */
void __stdcall D3DDevice_SetSoftDisplayFilter(BOOL on);                                                                            /* 0x180350 */
void __stdcall D3DDevice_SetFlickerFilter(DWORD level);                                                                            /* 0x180300 */
void __stdcall D3DDevice_KickPushBuffer(void);                                                                                     /* 0x1802c0 */
void __stdcall D3DDevice_EnableOverlay(BOOL on);                                                                                   /* 0x184730  the film player's close() could switch it off */
#define IDirect3DDevice8_Reset(dev, param) D3DDevice_Reset(param)
void __stdcall D3DDevice_SetStreamSource(UINT stream, IDirect3DVertexBuffer8 *vb, UINT stride);                                    /* 0x1841e0 */
void __stdcall D3DDevice_SetIndices(IDirect3DIndexBuffer8 *ib, UINT base);                                                         /* 0x181120 */
#define IDirect3DDevice8_SetStreamSource(dev, stream, vb, stride) D3DDevice_SetStreamSource(stream, vb, stride)
#define IDirect3DDevice8_SetIndices(dev, ib, base) D3DDevice_SetIndices(ib, base)

/* ---- buffers of points and of indices (en_tex_earthworm.c)
   The library makes one and returns it. A buffer is three words; the second says where the data is, and an index buffer's data is taken from there
   without a call. The names with Xb and XB_ in them are ours. */
typedef struct XbResource { DWORD unknown_00; void *data; DWORD unknown_08; } XbResource;
#define XB_INDEX_DATA(ib) ((WORD *)((XbResource *)(ib))->data)
IDirect3DVertexBuffer8 *__stdcall D3DDevice_CreateVertexBuffer2(UINT length);                                                      /* 0x184e50 */
IDirect3DIndexBuffer8 *__stdcall D3DDevice_CreateIndexBuffer2(UINT length);                                                        /* 0x184e10 */
BYTE *__stdcall D3DVertexBuffer_Lock2(IDirect3DVertexBuffer8 *vb, DWORD flags);                                                    /* 0x184ea0  gives the buffer's data */
/* the PC's forms: these too put the new thing where the last parameter points, and are functions for the order in which the compiler then loads and
   stores (EnemyTexEarthwormConstruct). The library asks for the size only. */
static __forceinline HRESULT D3DDevice_CreateVertexBuffer(UINT length, IDirect3DVertexBuffer8 **vb)
{
    *vb = D3DDevice_CreateVertexBuffer2(length);
    return *vb ? S_OK : E_OUTOFMEMORY;
}
static __forceinline HRESULT D3DDevice_CreateIndexBuffer(UINT length, IDirect3DIndexBuffer8 **ib)
{
    *ib = D3DDevice_CreateIndexBuffer2(length);
    return *ib ? S_OK : E_OUTOFMEMORY;
}
static __forceinline HRESULT D3DVertexBuffer_Lock(IDirect3DVertexBuffer8 *vb, UINT offset, UINT size, BYTE **data, DWORD flags)
{
    *data = D3DVertexBuffer_Lock2(vb, flags) + offset;
    return S_OK;
}
extern WORD *D3D__IndexData;                                                                                                      /* 0x18fd24  the data of the buffer that D3DDevice_SetIndices chose last. Our name */
void __stdcall D3DDevice_DrawIndexedVertices(D3DPRIMITIVETYPE type, UINT n_indices, const WORD *indices);                          /* 0x184ae0 */

/* ---- drawing points that lie in memory
   The library's function takes the number of points; the PC's method takes the number of shapes. That the game's source gave shapes is seen in
   pcPrimDraw: it divides the number of points by 2, 3 or 4 and multiplies the result again (0x160262, 0x160297, 0x1602aa). */
void __stdcall D3DDevice_DrawVerticesUP(D3DPRIMITIVETYPE type, UINT n_points, const void *points, UINT stride);                    /* 0x184830 */
#define D3D_POINT_COUNT(type, n_shapes) /* the kinds the game draws so: lines, triangles, quads; else a strip or a fan of triangles */ \
    ((type) == D3DPT_LINELIST ? (n_shapes) * 2 : (type) == D3DPT_TRIANGLELIST ? (n_shapes) * 3 : (type) == D3DPT_QUADLIST ? (n_shapes) * 4 : (n_shapes) + 2)
#define IDirect3DDevice8_DrawPrimitiveUP(dev, type, n_shapes, points, stride) D3DDevice_DrawVerticesUP(type, D3D_POINT_COUNT(type, n_shapes), points, stride)
/* The same with the points in a buffer (D3DDevice_SetStreamSource) and their numbers in the one D3DDevice_SetIndices chose; the PC's third and fourth
   parameter, which points are used, go nowhere. DrawVolume divides its number of indices by 3 or 4 and multiplies the result again (0x2c60c, 0x2c652). */
#define IDirect3DDevice8_DrawIndexedPrimitive(dev, type, min_index, n_points, first_index, n_shapes) \
    D3DDevice_DrawIndexedVertices(type, D3D_POINT_COUNT(type, n_shapes), D3D__IndexData + (first_index))

/* ---- surfaces and textures */
/* The first makes a texture; `type` is D3DRTYPE_TEXTURE. specularmapping.c hands over 32, 32, 1, 1, 0x200 and 0: that format 0 is one byte of
   brightness for a pixel is seen there, the game fills in one byte each. What 0x200 means the program does not show. */
IDirect3DTexture8 *__stdcall D3DDevice_CreateTexture2(UINT width, UINT height, UINT depth, UINT levels, DWORD usage, D3DFORMAT format, DWORD type);  /* 0x183230 */
IDirect3DSurface8 *__stdcall D3DTexture_GetSurfaceLevel2(IDirect3DTexture8 *texture, UINT level);                                  /* 0x183300 */
void __stdcall D3DTexture_LockRect(IDirect3DTexture8 *texture, UINT level, D3DLOCKED_RECT *locked, const RECT *rect, DWORD flags);    /* 0x183350 */
void __stdcall D3DDevice_CopyRects(IDirect3DSurface8 *from, const RECT *rects, UINT count, IDirect3DSurface8 *to, const POINT *points);  /* 0x180940 */
void __stdcall D3DDevice_SetRenderTarget(IDirect3DSurface8 *target, IDirect3DSurface8 *depth);                                     /* 0x180670 */
ULONG __stdcall D3DResource_Release(void *resource);                                                                               /* 0x183530 */
BOOL __stdcall D3DResource_IsBusy(void *resource);                                                                                 /* 0x183610  the chip still draws with it */
void __stdcall D3DResource_BlockUntilNotBusy(void *resource);                                                                      /* 0x1836a0 */
/* These two put the new thing where the last parameter points, as the PC's methods do. They are functions, not macros: the compiler then
   treats their constant arguments as the Xbox program shows (screenInit keeps no register for the zeros). */
static __forceinline HRESULT D3DDevice_CreateTexture(UINT width, UINT height, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DTexture8 **texture)
{
    *texture = D3DDevice_CreateTexture2(width, height, 1, levels, usage, format, D3DRTYPE_TEXTURE);
    return *texture ? S_OK : E_OUTOFMEMORY;
}
static __forceinline HRESULT D3DTexture_GetSurfaceLevel(IDirect3DTexture8 *texture, UINT level, IDirect3DSurface8 **surface)
{
    *surface = D3DTexture_GetSurfaceLevel2(texture, level);
    return *surface ? S_OK : E_FAIL;
}
#define IDirect3DDevice8_CreateTexture(dev, width, height, levels, usage, format, pool, texture) D3DDevice_CreateTexture(width, height, levels, usage, format, pool, texture)
/* ---- what sf_message.c needs for its font texture, which has a palette. Names: see the top of this file; the parameters are those its calls
   show (0x156ef0 to 0x157160), named after the last column of work/xbox/libnames.tsv. */
void __stdcall D3DTexture_GetLevelDesc(IDirect3DTexture8 *texture, UINT level, D3DSURFACE_DESC *desc);                             /* 0x1832f0 */
IDirect3DPalette8 *__stdcall D3DDevice_CreatePalette2(DWORD size);                                                                 /* 0x184ef0  size: one of the library's
                                                                                                                                      numbers for a size, not a count */
D3DCOLOR *__stdcall D3DPalette_Lock2(IDirect3DPalette8 *palette, DWORD flags);                                                     /* 0x184f50  returns where its colors are */
/* Microsoft's Xbox graphics library (section XGRPH): a texture keeps its pixels in an order of its own, not row by row. The first brings
   rows into that order, the second back. */
void __stdcall XGSwizzleRect(const void *source, int pitch, const RECT *rect, void *dest, DWORD width, DWORD height, const POINT *point, DWORD bytes_per_pixel);    /* 0x1afd58 */
void __stdcall XGUnswizzleRect(const void *source, DWORD width, DWORD height, const RECT *rect, void *dest, int pitch, const POINT *point, DWORD bytes_per_pixel);  /* 0x1b04a9 */
#define IDirect3DTexture8_GetSurfaceLevel(tex, level, surface) D3DTexture_GetSurfaceLevel(tex, level, surface)
#define IDirect3DDevice8_CopyRects(dev, from, rects, count, to, points) D3DDevice_CopyRects(from, rects, count, to, points)
#define IDirect3DDevice8_SetRenderTarget(dev, target, depth) D3DDevice_SetRenderTarget(target, depth)
#define IDirect3DSurface8_Release(surface) D3DResource_Release(surface)

/* ---- shaders
   A pixel shader is no program on the Xbox but a block of settings for the chip's color combiners, 60 words. The fields' names and order are
   public: docs/xbox/drawing.md, section 5, gives them from Cxbx's XbPixelShader.h, with xemu's separate file confirming the
   values. The game's code touches no single field (it only writes the two blocks out as data, d3d_pshader.c); the program shows the size:
   D3DDevice_SetPixelShader copies 57 words of it into the first render states. */
typedef struct D3DPIXELSHADERDEF {
    DWORD PSAlphaInputs[8];             /* for each of up to 8 stages: the four inputs A, B, C, D of the alpha part, a byte each */
    DWORD PSFinalCombinerInputsABCD;
    DWORD PSFinalCombinerInputsEFG;
    DWORD PSConstant0[8];
    DWORD PSConstant1[8];
    DWORD PSAlphaOutputs[8];
    DWORD PSRGBInputs[8];
    DWORD PSCompareMode;
    DWORD PSFinalCombinerConstant0;
    DWORD PSFinalCombinerConstant1;
    DWORD PSRGBOutputs[8];
    DWORD PSCombinerCount;              /* low 4 bits: how many stages are used */
    DWORD PSTextureModes;               /* 5 bits for each of the four textures */
    DWORD PSDotMapping;
    DWORD PSInputTexture;
    DWORD PSC0Mapping;
    DWORD PSC1Mapping;
    DWORD PSFinalCombinerConstants;
} D3DPIXELSHADERDEF;
HRESULT __stdcall D3DDevice_CreatePixelShader(const D3DPIXELSHADERDEF *def, DWORD *handle);                                        /* 0x183720  0, or E_OUTOFMEMORY (0x8007000e); the game ignores it */
void __stdcall D3DDevice_SetPixelShader(DWORD handle);                                                                             /* 0x183770  0: none */
/* The constants of the vertex shaders, four numbers each. `no` is the number as the game passes it, which is also the number the shaders' own
   code names (0 to 191). In public descriptions the library's caller counts from -96; if Microsoft's header added 96 in between, the source
   had numbers 96 lower: the program cannot show that. */
void __fastcall D3DDevice_SetVertexShaderConstant1(int no, const float *value);                                                    /* 0x183fb0  one constant */
void __fastcall D3DDevice_SetVertexShaderConstant4(int no, const float *value);                                                    /* 0x184010  four constants */
void __fastcall D3DDevice_SetVertexShaderConstantNotInline(int no, const float *value, DWORD n_numbers);                           /* 0x1841a0  n_numbers: 4 for each
                                                                                                                                      constant (the function copies that many words) */
#define XB_SHADER_CONSTANT_MODE 0x11            /* what shaderInitVertex passes; the name is ours. With it the constants are numbered 0 to 191,
                                                   as the calls above show */
void __stdcall D3DDevice_SetShaderConstantMode(DWORD mode);                                                                        /* 0x184370 */
HRESULT __stdcall D3DDevice_CreateVertexShader(const DWORD *decl, const DWORD *code, DWORD *handle, DWORD usage);                  /* 0x183e70  the same */
void __stdcall D3DDevice_SetVertexShader(DWORD handle);                                                                            /* 0x1845c0 */
#define IDirect3DDevice8_CreatePixelShader(dev, def, handle) D3DDevice_CreatePixelShader(def, handle)
#define IDirect3DDevice8_SetPixelShader(dev, handle) D3DDevice_SetPixelShader(handle)
#define IDirect3DDevice8_CreateVertexShader(dev, decl, code, handle, usage) D3DDevice_CreateVertexShader(decl, code, handle, usage)
#define IDirect3DDevice8_SetVertexShader(dev, handle) D3DDevice_SetVertexShader(handle)

/* ---------------------------------------------------------------- the helper library D3DX */
#define D3DX_DEFAULT 0xffffffff
/* makes a texture from a picture file that lies in memory */
HRESULT __stdcall D3DXCreateTextureFromFileInMemoryEx(IDirect3DDevice8 *dev, const void *data, UINT size, UINT width, UINT height, UINT levels,
    DWORD usage, D3DFORMAT format, D3DPOOL pool, DWORD filter, DWORD mip_filter, D3DCOLOR color_key, void *info, void *palette,
    IDirect3DTexture8 **texture);                                                                                                   /* 0x193042 */

/* ---------------------------------------------------------------- the Xbox's own system calls that the drawing files use */
/* the language set in the Xbox's dashboard. The names are ours, the same as in xbox_xapi.h (which the drawing files do not include); the game
   shows only that it tests for 1, 2 and 7 and shows the Korean picture for 7 (disc_error.c) */
#ifndef CONSOLE_ENGLISH
#define CONSOLE_ENGLISH  1
#define CONSOLE_JAPANESE 2
#define CONSOLE_KOREAN   7
#endif
DWORD __stdcall XGetLanguage(void);                                                                                                /* 0x172251 */

/* ---- gamepads. The functions' names are those of libnames.tsv. The structures and their fields have names of ours: no public source for
   them is recorded in this project. Their sizes and the places of the fields are the program's (input.cpp); a part the game does not touch
   is padding. They are packed: the rumble's two numbers lie at 0x42 of the 0x46 bytes. */
#pragma pack(push, 1)
typedef struct XbGamepad {
    WORD buttons;                       /* 00 the cross, START, BACK and the two sticks pressed down, a bit each; the game takes the low 8 */
    BYTE analog[8];                     /* 02 how hard each analog button is pressed, 0 to 255: A, B, X, Y, black, white, L, R. analog[n] is bit
                                           8 + n of the buttons (Pad::read); how that is known: SF_PAD_... in sys_apps.h */
    SHORT stick_lx, stick_ly, stick_rx, stick_ry;       /* 0a */
} XbGamepad;                            /* 0x12 bytes */
typedef struct XbPadState { DWORD packet; XbGamepad pad; } XbPadState;          /* `packet` is not read */
typedef struct XbPadFeedback {
    DWORD status;                       /* 00 ERROR_IO_PENDING while the last XInputSetState is still on its way */
    BYTE unused_04[0x3e];
    WORD left_motor, right_motor;       /* 42 0 to 65535 */
} XbPadFeedback;                        /* 0x46 bytes */
typedef struct XbPadCaps { BYTE unused[0x19]; } XbPadCaps;                      /* asked for and never read */
#pragma pack(pop)
typedef struct XbDeviceCount { void *type; DWORD count; } XbDeviceCount;        /* for XInitDevices: how many devices of a kind to make room for */
extern char XDEVICE_TYPE_GAMEPAD_TABLE[];                                                                                          /* 0x1f63e8  the library's own record of the kind "gamepad" */
#define XDEVICE_TYPE_GAMEPAD ((void *)XDEVICE_TYPE_GAMEPAD_TABLE)
void __stdcall XInitDevices(DWORD n_types, XbDeviceCount *types);                                                          /* 0x1f7506 */
DWORD __stdcall XGetDevices(void *type);                                                                                           /* 0x1f750b  a bit for each socket with such a device */
BOOL __stdcall XGetDeviceChanges(void *type, DWORD *inserted, DWORD *removed);                                                     /* 0x1f752d */
HANDLE __stdcall XInputOpen(void *type, DWORD port, DWORD slot, void *polling);                                                    /* 0x1f71a2 */
void __stdcall XInputClose(HANDLE device);                                                                                         /* 0x1f71f8 */
DWORD __stdcall XInputGetCapabilities(HANDLE device, XbPadCaps *caps);                                                   /* 0x1f7204 */
DWORD __stdcall XInputGetState(HANDLE device, XbPadState *state);                                                                /* 0x1f73dc  0: read */
DWORD __stdcall XInputSetState(HANDLE device, XbPadFeedback *feedback);                                                          /* 0x1f744f */
#ifdef __cplusplus
}
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
