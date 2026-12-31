/* Microsoft's Direct3D library of the Xbox, as far as sglib's files use it. Nothing here is copied from Microsoft's kit: every declaration is
   ours.

   On the Xbox there is one device and the library is linked into the program, so a call has no device in front, and much of what is a call on the
   PC is a few instructions in the caller: the library keeps its states in tables that the program writes directly.
   The game's source surely had Direct3D's own calls here, which Microsoft's header turned into what the program shows. The macros below stand for
   that header: XSET_RS(D3DRS_FOGENABLE, TRUE) is written with the PC's name of the state and becomes the Xbox's instructions for it.

   The library's functions, tables and types that the rest of the game uses too are declared in xbox_d3d.h, which this header reads. It takes the place of the
   PC's <d3d8.h>, so a file includes this header before anything that reads pc_d3d.h. Below stands only what sglib's files alone use, and
   their own way of setting states.

   Where the names come from:
   - Functions: work/xbox/libnames.tsv, which tools/xbox/libnames.py makes from open signature sets (likely, not proven); it is
     not there after a build (docs/xbox/library-names.md), but tools/xbox/libnames.txt has the names that the game's source uses. The order and the
     names of the parameters follow that list's last column, or the PC's method of the same name. What the game hands over is said at each function; what a
     parameter means that the game always leaves 0 cannot be read from the program.
   - States: the PC's names, with the Xbox's numbers, each read from an instruction of the program.
   - Everything else is ours and says so: the macros and small functions (XSET_..., xd3d...), the values with an X in front, XD3DResource.
   - The library's variables (D3D__RenderState and the like): xbox_d3d.h says it. */
#ifndef XBOX_D3D_SG_H
#define XBOX_D3D_SG_H
#include "xbox_d3d.h"
#include "pc_d3d.h"

/* ---------------------------------------------------------------- render states */

/* XSET_RS(state, value) sets a render state. The states and the setter are xbox_d3d.h's: the Xbox has three kinds of state, and what the caller does for each is written there. */
#define XSET_RS(state, value) D3DDevice_SetRenderState(state, value)

/* Values that are other numbers than on the PC (the PC's names with an X in front), each read from a call of the program at the place where
   the PC source has the name. */
#define XD3DCULL_NONE 0
#define XD3DCULL_CCW 0x901
#define XD3DPT_TRIANGLESTRIP 6
#define XD3DSHADE_GOURAUD 0x1d01
#define XD3DBLEND_SRCALPHA 0x302
#define XD3DBLEND_INVSRCALPHA 0x303
#define XD3DCMP_GREATER 0x204
#define XD3DCMP_GREATEREQUAL 0x206
#define XD3DCMP_ALWAYS 0x207
/* D3DRS_COLORWRITEENABLE: the program passes 0x1010101 where the PC source names all four colors and 0x10101 where it names red, green and
   blue (Model3SetTestStates, model3_env.c). So alpha is the highest byte. Which of the three lower bytes is which color the program does not
   show, and they are only ever passed together: one name for the three. */
#define XD3DCOLORWRITEENABLE_RGB 0x10101
#define XD3DCOLORWRITEENABLE_ALPHA 0x1000000

/* ---------------------------------------------------------------- texture stage states
   All that this folder sets are of the deferred kind: the value into the table, and a bit into D3D__DirtyFlags. Which bit depends on the state:
   how a texture is laid on (ADDRESSU to MINFILTER) sets the stage's own bit, 1 << stage, seen for stages 0 and 1; how colors are combined
   (COLOROP to ALPHAARG2) sets 0x800 whatever the stage. */

/* MATCH: macros. With a small function for each, as it stood here before, the variables of DrawPartBlinn (model3_vu1.c) get other numbers, and all_data->elight[i]
   is added up the other way round (3 bytes). */
#define xd3dSetTextureDeferred(stage, state, value) (D3D__DirtyFlags |= 1 << (stage), D3D__TextureState[stage][state] = (value))
#define xd3dSetTextureCombiner(stage, state, value) (D3D__DirtyFlags |= 0x800, D3D__TextureState[stage][state] = (value))

/* XSET_TSS(stage, state, value): `state` is the PC's name, the number its place in the stage's row of D3D__TextureState. The values for the
   operations and arguments (D3DTOP_..., D3DTA_...) are the PC's. */
#define XSET_TSS(stage, state, value) XSET_##state(stage, value)
#define XSET_D3DTSS_ADDRESSU(stage, v) xd3dSetTextureDeferred(stage, 0, v)
#define XSET_D3DTSS_ADDRESSV(stage, v) xd3dSetTextureDeferred(stage, 1, v)
#define XSET_D3DTSS_MAGFILTER(stage, v) xd3dSetTextureDeferred(stage, 3, v)
#define XSET_D3DTSS_MINFILTER(stage, v) xd3dSetTextureDeferred(stage, 4, v)
#define XSET_D3DTSS_COLOROP(stage, v) xd3dSetTextureCombiner(stage, 12, v)
#define XSET_D3DTSS_COLORARG0(stage, v) xd3dSetTextureCombiner(stage, 13, v)
#define XSET_D3DTSS_COLORARG1(stage, v) xd3dSetTextureCombiner(stage, 14, v)
#define XSET_D3DTSS_COLORARG2(stage, v) xd3dSetTextureCombiner(stage, 15, v)
#define XSET_D3DTSS_ALPHAOP(stage, v) xd3dSetTextureCombiner(stage, 16, v)
#define XSET_D3DTSS_ALPHAARG1(stage, v) xd3dSetTextureCombiner(stage, 18, v)
#define XSET_D3DTSS_ALPHAARG2(stage, v) xd3dSetTextureCombiner(stage, 19, v)

#define XD3DTOP_MULTIPLYADD 0x17                /* argument 0 + argument 1 * argument 2; the PC's number is 25 */

/* ---------------------------------------------------------------- drawing */
/* the same with the points handed over, not taken from a stream */
void __stdcall D3DDevice_DrawIndexedVerticesUP(DWORD type, UINT n_indices, const void *indices, const void *vertices, UINT stride);  /* 0x1849a0 */

/* ---------------------------------------------------------------- the vertex shader's constants
   The library's three functions take the number as the program passes it (0 to 191). sglib's files write the number 96 lower and these macros
   of ours add it again, so that the room renderer's numbers stand beside the PC's (each is 4 lower than there: the PC's 7 is 3 here and goes in
   as 0x63) and the model renderer's count from below 0 (bones from -60). That the developers' source had the lower numbers is not shown by the
   program; public descriptions of the library say that its callers count from -96 (xbox_d3d.h). */
#define XD3D_VS_CONSTANT_BASE 96
#define XSET_VS_CONSTANT1(reg, data) D3DDevice_SetVertexShaderConstant1((reg) + XD3D_VS_CONSTANT_BASE, (const float *)(data))
#define XSET_VS_CONSTANT4(reg, data) D3DDevice_SetVertexShaderConstant4((reg) + XD3D_VS_CONSTANT_BASE, (const float *)(data))
/* `count` constants from `reg` on: in model3_vu1.c the three constants of a bone go in as 12 numbers */
#define XSET_VS_CONSTANTS(reg, data, count) D3DDevice_SetVertexShaderConstantNotInline((reg) + XD3D_VS_CONSTANT_BASE, (const float *)(data), (count) * 4)

/* ---------------------------------------------------------------- Microsoft's helper library D3DX (section D3DX)
   sglib calls one function of it. A matrix there is 16 floats, row by row. */
typedef struct D3DXMATRIX { float m[4][4]; } D3DXMATRIX;
D3DXMATRIX *__stdcall D3DXMatrixTranspose(D3DXMATRIX *out, const D3DXMATRIX *m);                    /* 0x1933de  rows become columns; gives `out` */

/* ---------------------------------------------------------------- buffers and textures that lie in the game's files
   What stands for a buffer or a texture is three words in the program's own memory, and a pointer to them is the buffer. The data files of the
   Xbox bring room for these words (for rooms the first 12 bytes of pcFileIndexBuffer and pcFileVertexBuffer in pc_preload.h, for models those in
   XboxFileMesh in model3_vu1.c, for textures and palettes those in xbFileTexture in sg_texarc.c), so nothing is created or copied as on the
   PC: the words are filled in and pointed at the file's own data.
   The structure and its names are ours. The game's own code clears all three words (pcFileRoomPartGetBuffers, 0x2b200 to 0x2b206) and then
   hands them to the library's functions, which fill them in. */
typedef struct XD3DResource {
    DWORD unknown_00;                           /* 0 */
    DWORD contents;                             /* 4 where the contents are. For a vertex buffer, a texture and a palette the game writes the
                                                     address without the highest bit that the program's own addresses have */
    DWORD unknown_08;                           /* 8 */
} XD3DResource;
#define XD3D_RESOURCE(p) ((XD3DResource *)(p))
/* Microsoft's Xbox graphics library (section XGRPH): these two fill in the three words. The game hands over 0 for all but the buffer. */
void __stdcall XGSetIndexBufferHeader(UINT length, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DIndexBuffer8 *buffer, UINT data);    /* 0x1aed62 */
void __stdcall XGSetVertexBufferHeader(UINT length, DWORD usage, DWORD fvf, D3DPOOL pool, IDirect3DVertexBuffer8 *buffer, UINT data);        /* 0x1aed4a */

#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
