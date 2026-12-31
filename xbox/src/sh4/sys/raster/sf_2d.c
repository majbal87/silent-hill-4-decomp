/* sh4/sys/raster/sf_2d.c: drawing in screen coordinates: menus, the map, logos, filters, many effects. There are two ways to do it.

   The first half (pcPrim..., pc2d..., names of ours) is not in the PS2 prototype; the Xbox and the PC version share it: points are collected in a
   list and pcPrimDraw draws them all with Direct3D. Most filters (sf_filter_...) and particles work like this.
   The second half comes from the PS2 (sf2d...). A shape, a line, triangle or quad, is a structure that the game keeps: sf2dConstruct makes it,
   the sf2dSet... functions fill it, sf2dDraw draws it. These three draw with Direct3D too. Sets of quads still write the PS2's
   packet, which nothing draws; the game has none.
   Both take the PS2's register values for blending and tests (ALPHA, PRIM, TEST) and its colors, in which 128 is full. */
#include "sf_2d.h"
#include "sys_apps.h"       /* sfOt... */
#include "xbox_d3d.h"       /* the Xbox's Direct3D 8; it must stand in front of pc_d3d.h */
#include "pc_d3d.h"         /* d3d_device, and what stands for the PS2's registers: gsSet..., shaderSet... */
#include "sg_math.h"
#include "sg_packet.h"
#include "sys_env.h"
#include "sys_storage.h"
#include <string.h>

/* ---------------------------------------------------------------- the file's variables
   ORDER: do not rename or move them. */

static int prim_tcc = TCC_ALPHA;                            /* TCC_... (sg_texture.h). On the Xbox it stands
                                                               in front of the shader (0x325294), on the PC behind prim_w */
/* A pixel shader in the Xbox's own form (see xbox_d3d.h), recognized by its size and by the fixed patterns in its last words. What it says: color
   from the points, alpha from the red of the texture. The Xbox program has it at 0x325298; no address of it was found in Ghidra's text of the
   program, so who uses it is not known. The name is ours. */
static D3DPIXELSHADERDEF xbox_pixel_shader = {
    { 0 },                                                  /* alpha inputs */
    0x00000c00, 0x00000d80,                                 /* the end: color = r0, alpha = blue of r1 */
    { 0x00ff0000 },                                         /* constant 0 of each stage: red */
    { 0 },                                                  /* constant 1 of each stage */
    { 0 },                                                  /* alpha outputs */
    { 0xc8c10000, 0xc4200000 },                             /* color inputs: texture and constant 0; the points' color and 1 */
    0, 0, 0,                                                /* compare mode, the end's two constants */
    { 0x000820d0, 0x000000c0 },                             /* color outputs: r1 = their dot product; r0 = their product */
    0x00011102,                                             /* 2 stages */
    0x00000001,                                             /* texture 0 is an ordinary flat one */
    0, 0,                                                   /* dot mapping, input texture */
    0xfffffff0, 0xffffffff, 0x000001ff                      /* which constants the stages use: 0 in the first, else none */
};
static float prim_w = -1.0f;                                /* the next point's w (pcPrimSetW); below 0: none */

/* the points to draw: two lists, each for one kind of shape */
#define PRIM_LISTS 2
#define PRIM_POINTS 5000                /* the PC has 10000 */
typedef struct {
    int kind;                                               /* 0  PC_PRIM_... */
    int used;                                               /* 4 */
    unsigned int num;                                       /* 8  how many points */
} pcPrimList;                                               /* 0xc bytes */
static pcPrimList vertex_info[PRIM_LISTS];
static DWORD stencil_zfail, stencil_func;                   /* these and the seven below: kept by pc2dSaveStencil */
static pcVertex vertex_array[PRIM_LISTS][PRIM_POINTS];
static DWORD stencil_pass, stencil_enable, stencil_ref;
static DWORD stencil_culling;                               /* only the Xbox has this state (D3DRS_STENCILCULLENABLE). ORDER: the name, which is ours */
static DWORD stencil_fail, stencil_writemask, stencil_mask;
u8 pcPrimNoZWrite = 0;                                      /* 1: pcPrimDraw leaves the depth buffer as it is */
static u8 prim_clamp_on = 0;
static int prim_unused = 0;                                 /* nothing reads or writes it */
static int quad_raw_xy = 0;                                 /* sf2dQuadRawXY */
struct { int mode; float u0, u1, v0, v1; } prim_clamp;      /* pcPrimSetClamp. ORDER: not static, unlike the rest */

/* ---------------------------------------------------------------- small helpers */

/* A PS2 color (red in the low byte, 128 = full) as a Direct3D color (blue in the low byte, 255 = full).
   MATCH: `__inline`. The compiler does not put it into its callers, but as an inline function it is one that could be replaced, so the callers do
   not rely on which registers it leaves alone (sf2dLineMakePkt, sf2dTriMakePkt and sf2dQuadMakePkt match only so). */
// XBOX 0x0015f810 PC 0x005637a0
__inline u32 pcGsColor(u32 col)
{
    u32 a = (col >> 24) * 2, r, g, b;

    if (a > 0xff) a = 0xff;
    r = (col & 0xff) * 2;
    if (r > 0xff) r = 0xff;
    g = ((col >> 8) & 0xff) * 2;
    if (g > 0xff) g = 0xff;
    b = ((col >> 16) & 0xff) * 2;
    if (b > 0xff) b = 0xff;
    return ((((a << 8) | (r & 0xff)) << 8 | (g & 0xff)) << 8) | (b & 0xff);
}

/* Does pcPrimDraw use the alpha of its texture? Off for textures that have none worth using, such as a copy of the screen. */
// XBOX 0x0015f890 PC 0x00563820
void pcPrimTexAlphaOff(void) { prim_tcc = TCC_NO_ALPHA; }
// XBOX 0x0015f8a0 PC 0x00563830
void pcPrimTexAlphaOn(void) { prim_tcc = TCC_ALPHA; }

/* draw without a texture (and, on the Xbox, without a color table) */
// XBOX 0x0015f8b0 PC 0x00563840
void pc2dTexOff(void)
{
    IDirect3DDevice8_SetTexture(d3d_device, 0, NULL);
    D3DDevice_SetPalette(0, NULL);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, D3DTOP_DISABLE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
}

/* draw with the texture that is set: how it combines with the color (tcc, tfx as in the PS2's TEX0), and smooth (filter 1) or not */
// XBOX 0x0015f910 PC 0x005638d0
void pc2dTexOn(int tcc, int tfx, int filter)
{
    gsSetTexFunc2(tcc, tfx);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    if (filter == 0) {
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_MAGFILTER, D3DTEXF_POINT);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_MINFILTER, D3DTEXF_POINT);
    } else {
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    }
}

/* Gives a shape's texture and color table to Direct3D; w and h get the texture's size (untouched if the shape has no texture).
   MATCH: the texture pointer is tested through `base` and used through `p_data`; with `base` alone 66 of 110 bytes differ. */
// XBOX 0x0015f980 PC 0x00563960
void pc2dSetTex(sf2dBase *base, int *w, int *h)
{
    if (!base) return;
    if (base->tex_data.tex) {
        sf2dTexData *p_data = &base->tex_data;
        pcTexGetSize(p_data->tex, w, h);
        pcTexSet(p_data->tex, 0);
        if (base->clut_data.cbp) pcTexSetClut(base->clut_data.cbp, 0, base->clut_data.ofs); else D3DDevice_SetPalette(0, NULL);
        pc2dTexOn(p_data->tcc, p_data->tfx, base->filter);
    } else {
        pc2dTexOff();
    }
}

/* These two keep the state of the three registers while something else draws, and bring it back. */
// XBOX 0x0015fa00 PC 0x005639d0
void pc2dSaveGs(void)
{
    gsSavePrim();
    gsSaveTest();
    gsSaveAlpha();
}

// XBOX 0x0015fa10 PC 0x005639e0
void pc2dRestoreGs(void)
{
    gsRestorePrim();
    gsRestoreTest();
    gsRestoreAlpha();
}

/* The same for the nine states of the stencil buffer; the PC has eight, without the last. */
// XBOX 0x0015fa20 PC 0x005639f0
void pc2dSaveStencil(void)
{
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_STENCILFUNC, &stencil_func);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_STENCILPASS, &stencil_pass);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_STENCILZFAIL, &stencil_zfail);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_STENCILFAIL, &stencil_fail);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_STENCILMASK, &stencil_mask);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_STENCILWRITEMASK, &stencil_writemask);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_STENCILREF, &stencil_ref);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_STENCILENABLE, &stencil_enable);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_STENCILCULLENABLE, &stencil_culling);
}

// XBOX 0x0015fa90 PC 0x00563aa0
void pc2dRestoreStencil(void)
{
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILFUNC, stencil_func);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILPASS, stencil_pass);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILZFAIL, stencil_zfail);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILFAIL, stencil_fail);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILMASK, stencil_mask);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILWRITEMASK, stencil_writemask);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILREF, stencil_ref);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILENABLE, stencil_enable);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILCULLENABLE, stencil_culling);
}

// XBOX 0x0015fb50 PC 0x00563b60
void pc2dStencilOff(void)
{
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILENABLE, FALSE);
}

/* ---------------------------------------------------------------- the list of points to draw (pcPrim...)
   Points are collected by the functions below; pcPrimDraw then draws them all with one state. There are two lists, so two kinds of shapes
   can be collected at once. Nothing stops a third kind (it would be written in front of the lists) or more than PRIM_POINTS points. */
enum {
    PC_PRIM_STRIP,              /* 0: a strip of triangles */
    PC_PRIM_FAN,                /* 1: a fan of triangles */
    PC_PRIM_TRIANGLES,          /* 2: single triangles */
    PC_PRIM_QUADS,              /* 3: single shapes of four corners (on the PC: triangles, two for each) */
    PC_PRIM_LINES               /* 4: single lines */
};

// XBOX 0x0015fb60 PC 0x00563b80
void pcPrimInit(void)
{
    memset(vertex_array, 0, sizeof(vertex_array));
    memset(vertex_info, 0, sizeof(vertex_info));
}

// XBOX 0x0015fb90 PC 0x00563ba0
void pcPrimClear(void)
{
    int i;

    for (i = 0; i < PRIM_LISTS; i++) {
        vertex_info[i].used = 0;
        vertex_info[i].num = 0;
    }
}

/* Returns the number of the list that holds this kind, or else of a free one, or -1 if both hold other kinds. */
// XBOX 0x0015fbb0 PC 0x00563bc0
int pcPrimFindList(int kind)
{
    int i;

    for (i = 0; i < PRIM_LISTS; i++) if (vertex_info[i].used && vertex_info[i].kind == kind) return i;
    for (i = 0; i < PRIM_LISTS; i++) if (!vertex_info[i].used) return i;
    return -1;
}

/* One more point; w is 1 unless pcPrimSetW was called just before. */
// XBOX 0x0015fc00 PC 0x00563c10
void pcPrimAdd(int kind, float x, float y, float z, float u, float v, u32 col)
{
    int list = pcPrimFindList(kind);
    int n = vertex_info[list].num;

    if (prim_clamp_on) {
        gsClampCoord(prim_clamp.mode, prim_clamp.u0, prim_clamp.u1, &u);
        gsClampCoord(prim_clamp.mode, prim_clamp.v0, prim_clamp.v1, &v);
    }
    vertex_array[list][n].x = x;
    vertex_array[list][n].y = y;
    vertex_array[list][n].z = z;
    if (prim_w < 0.0f) {
        vertex_array[list][n].w = 1.0f;
    } else {
        vertex_array[list][n].w = prim_w;
        prim_w = -1.0f;
    }
    vertex_array[list][n].u = u;
    vertex_array[list][n].v = v;
    vertex_array[list][n].col = pcGsColor(col);
    vertex_info[list].num++;
    vertex_info[list].used = 1;
    vertex_info[list].kind = kind;
}

/* a rectangle as one shape of four corners (the PC: two triangles); col0 for the upper edge, col1 for the lower */
// XBOX 0x0015fd30 PC 0x00563d20
void pcPrimRect(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, u32 col0, u32 col1)
{
    /* four corners around the rectangle: the Xbox draws this list as rectangles of four points, where the PC needs two triangles */
    pcPrimAdd(PC_PRIM_QUADS, x0, y0, 0.0f, u0, v0, col0);
    pcPrimAdd(PC_PRIM_QUADS, x1, y0, 0.0f, u1, v0, col0);
    pcPrimAdd(PC_PRIM_QUADS, x1, y1, 0.0f, u1, v1, col1);
    pcPrimAdd(PC_PRIM_QUADS, x0, y1, 0.0f, u0, v1, col1);
}

// XBOX 0x0015fdb0 PC 0x00563dd0
void pcPrimPoint(float x, float y, float z, float u, float v, u32 col) { pcPrimAdd(PC_PRIM_STRIP, x, y, z, u, v, col); }
// XBOX 0x0015fde0 PC 0x00563e00
void pcPrimPointFan(float x, float y, float z, float u, float v, u32 col) { pcPrimAdd(PC_PRIM_FAN, x, y, z, u, v, col); }

/* The same with a finished point. Its own w counts only while pcPrimSetW holds a number, which one does not matter; it stays set here.
   The clamping changes the caller's point too. */
// XBOX 0x0015fe10 PC 0x00563e30
void pcPrimAddVertex(int kind, pcVertex *v)
{
    int list = pcPrimFindList(kind);
    int n = vertex_info[list].num;

    if (prim_clamp_on) {
        gsClampCoord(prim_clamp.mode, prim_clamp.u0, prim_clamp.u1, &v->u);
        gsClampCoord(prim_clamp.mode, prim_clamp.v0, prim_clamp.v1, &v->v);
    }
    vertex_array[list][n] = *v;
    if (prim_w < 0.0f) vertex_array[list][n].w = 1.0f; else vertex_array[list][n].w = v->w;
    vertex_array[list][n].col = pcGsColor(v->col);
    vertex_info[list].num++;
    vertex_info[list].used = 1;
    vertex_info[list].kind = kind;
}

// XBOX 0x0015ff00 PC 0x00563f20
void pcPrimLine(pcVertex *v0, pcVertex *v1)
{
    pcPrimAddVertex(PC_PRIM_LINES, v0);
    pcPrimAddVertex(PC_PRIM_LINES, v1);
}

// XBOX 0x0015ff20 PC 0x00563f40
void pcPrimTriangle(pcVertex *v0, pcVertex *v1, pcVertex *v2)
{
    pcPrimAddVertex(PC_PRIM_TRIANGLES, v0);
    pcPrimAddVertex(PC_PRIM_TRIANGLES, v1);
    pcPrimAddVertex(PC_PRIM_TRIANGLES, v2);
}

/* four corners in order around the shape; the Xbox keeps them as they come, the PC makes two triangles of them */
// XBOX 0x0015ff50 PC 0x00563f70
void pcPrimQuad(pcVertex *v0, pcVertex *v1, pcVertex *v2, pcVertex *v3)
{
    pcPrimAddVertex(PC_PRIM_QUADS, v0);
    pcPrimAddVertex(PC_PRIM_QUADS, v1);
    pcPrimAddVertex(PC_PRIM_QUADS, v2);
    pcPrimAddVertex(PC_PRIM_QUADS, v3);
}

/* Texture positions are clamped as points are added, for the kinds of repeating that Direct3D cannot do itself. */
// XBOX 0x0015ff90 PC 0x00563fc0
void pcPrimClampOn(void) { prim_clamp_on = 1; }
// XBOX 0x0015ffa0 PC 0x00563fd0
void pcPrimClampOff(void) { prim_clamp_on = 0; }

// XBOX 0x0015ffb0 PC 0x00563fe0
void pcPrimSetClamp(int mode, float u0, float u1, float v0, float v1)
{
    prim_clamp.mode = mode;
    prim_clamp.u1 = u1;
    prim_clamp.u0 = u0;
    prim_clamp.v1 = v1;
    prim_clamp.v0 = v0;
}

// XBOX 0x00160000 PC 0x00564020
void pcPrimSetW(float w) { prim_w = w; }

/* Last step before drawing: all points get the depth z (unless it is -1 or less), and texture positions, counted in pixels until here, become
   0 to 1.
   XBOX: the positions stay as they are. The PC moves those of PC_SPACE_PS2 and PC_SPACE_PS2_W to the PS2's middle (2048, 2048) here; the Xbox has
   its vertex shader do that (shaderSetScreen640). So `space` is not used. */
// XBOX 0x00160010 PC 0x00564030
void pcPrimFinish(u8 space, float tex_w, float tex_h, float z)
{
    unsigned int list, i;

    for (list = 0; list < PRIM_LISTS; list++) {
        for (i = 0; i < vertex_info[list].num; i++) {
            if (z > -1.0f) vertex_array[list][i].z = z;
            vertex_array[list][i].u *= 1.0f / tex_w;
            vertex_array[list][i].v *= 1.0f / tex_h;
        }
    }
}

/* Chooses the vertex shader for pcPrimDraw. XBOX: it is no function by itself in the program but stands in pcPrimDraw, and there is no
   PC_SPACE_64X32: that number is drawn like PC_SPACE_PS2.
   MATCH: `case PC_SPACE_PS2:` has the same two lines as `default:`. The program has the case by itself; folded into the default, 194 bytes
   of pcPrimDraw differ. */
static __inline void pcPrimSetShader(u8 space)
{
    switch (space) {
    case PC_SPACE_PS2:
        shaderSetScreen640();
        shaderSetVertex(VS_2D);
        break;
    case PC_SPACE_640:
        shaderSetVertex(VS_2D_RAW);
        break;
    case PC_SPACE_PS2_W:
        shaderSetScreen640();
        shaderSetVertex(VS_2D_W);
        break;
    default:
        shaderSetScreen640();
        shaderSetVertex(VS_2D);
        break;
    }
}

/* Draws what was collected. Returns 0 if there was nothing, otherwise 1. The lists stay as they are (their points already
   moved): pcPrimClear is the caller's work.
   alpha, prim, test: the PS2's registers.   filter: 0 sharp, 1 smooth.   z: see pcPrimFinish.   space: PC_SPACE_...
   no_tex_set 0: `tex` is a Direct3D texture or NULL and is set here, and with it `palette`, its color table, or NULL.
      XBOX: on the PC this parameter is a second texture, which takes the place of `tex`.
   no_tex_set 1: the caller has set the texture (pcTexSet); `tex` is the game's texture, and only its size is taken from it.
   tex_w, tex_h: the size that texture positions are counted in; if one of them is not above 0, the size of `tex`. */
// XBOX 0x001600a0 PC 0x00564210
int pcPrimDraw(u64 alpha, u64 prim, u64 test, u8 no_tex_set, void *tex, float tex_w, float tex_h, void *palette, float z, u8 filter, u8 space)
{
    int i, iw, ih;
    float w, h;
    unsigned int num = 0;

    for (i = 0; i < PRIM_LISTS; i++) num += vertex_info[i].num;
    if (num == 0) return 0;

    gsSetPrim(prim);
    gsSetAlpha(alpha);
    gsSetTest(test);
    gsSetClamp(GS_CLAMP_BOTH);
    if (pcPrimNoZWrite == 1) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ZWRITEENABLE, FALSE);

    if (!no_tex_set) {
        if (tex) IDirect3DDevice8_SetTexture(d3d_device, 0, tex); else IDirect3DDevice8_SetTexture(d3d_device, 0, NULL);
        /* MATCH: two calls, as the program has them; `D3DDevice_SetPalette(0, palette)` alone gives 608 bytes for 616 */
        if (palette) D3DDevice_SetPalette(0, palette); else D3DDevice_SetPalette(0, NULL);
    }
    if (tex) {
        if (tex_w > 0.0f && tex_h > 0.0f) {
            w = tex_w;
            h = tex_h;
        } else {
            pcTexGetSize(tex, &iw, &ih);
            w = (float)iw;
            h = (float)ih;
        }
        pc2dTexOn(prim_tcc, TFX_MODULATE, filter);
    } else {
        w = 1.0f;
        h = 1.0f;
        pc2dTexOff();
    }

    pcPrimFinish(space, w, h, z);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_FOGENABLE, FALSE);
    pcPrimSetShader(space);
    for (i = 0; i < PRIM_LISTS; i++) {
        pcPrimList *list = &vertex_info[i];
        if (list->num > 0 && list->used) {
            switch (list->kind) {
            case PC_PRIM_TRIANGLES:
                if (list->num >= 3)
                    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_TRIANGLELIST, list->num / 3, vertex_array[i], sizeof(pcVertex));
                break;
            case PC_PRIM_STRIP:
                if (list->num >= 3)
                    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_TRIANGLESTRIP, list->num - 2, vertex_array[i], sizeof(pcVertex));
                break;
            case PC_PRIM_FAN:
                if (list->num >= 3)
                    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_TRIANGLEFAN, list->num - 2, vertex_array[i], sizeof(pcVertex));
                break;
            case PC_PRIM_QUADS:
                if (list->num >= 4)
                    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_QUADLIST, list->num / 4, vertex_array[i], sizeof(pcVertex));
                break;
            case PC_PRIM_LINES:
                if (list->num >= 2)
                    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_LINELIST, list->num / 2, vertex_array[i], sizeof(pcVertex));
                break;
            }
        }
    }
    if (space == PC_SPACE_PS2 || space == PC_SPACE_PS2_W) shaderSetScreen(640.0f, 480.0f);
    return 1;
}

/* ---------------------------------------------------------------- the shapes (sf2d...) */

/* XBOX: filter is 0, the texture is not smoothed, and nothing sets it later; a new shape of the PC has 1. */
static __inline void sf2dBaseInit(sf2dBase *base, u64 prim) { base->reg_prim = prim; base->z = 0xf000; base->filter = 0; }

/* the common part of a shape; the four kinds all begin with it */
static __inline sf2dBase *sf2dGetBase(void *buf, sf2dType type)
{
    sf2dBase *base = 0;

    switch (type) {
    case SF_2D_LINE:    base = &((sf2dLine *)buf)->base; break;
    case SF_2D_TRI:     base = &((sf2dTri *)buf)->base; break;
    case SF_2D_QUAD:    base = &((sf2dQuad *)buf)->base; break;
    case SF_2D_QUADSET: base = &((sf2dQuadSet *)buf)->base; break;
    }
    return base;
}

/* pc2dSetFilter (PC 0x564470), which chooses whether a shape's texture is smoothed, is not in the Xbox program: sf2dConstruct (0x160310) follows
   pcPrimDraw at once, and misc_logo.c, its caller on the PC, does not call it. */

// XBOX 0x00160310 PC 0x005644b0
void sf2dConstruct(void *buf, sf2dType type)
{
    if (!buf) return;
    switch (type) {
    case SF_2D_LINE:
        memset(buf, 0, sizeof(sf2dLine));
        sf2dBaseInit(&((sf2dLine *)buf)->base, PRIM_UV | PRIM_LINE_STRIP);
        break;
    case SF_2D_TRI:
        memset(buf, 0, sizeof(sf2dTri));
        ((sf2dTri *)buf)->scale = 1.0f;
        sf2dBaseInit(&((sf2dTri *)buf)->base, PRIM_UV | PRIM_TRIANGLE);
        break;
    case SF_2D_QUAD:
        memset(buf, 0, sizeof(sf2dQuad));
        ((sf2dQuad *)buf)->scale_x = 1.0f;
        ((sf2dQuad *)buf)->scale_y = 1.0f;
        sf2dBaseInit(&((sf2dQuad *)buf)->base, PRIM_UV | PRIM_TRIANGLE_STRIP);
        break;
    case SF_2D_QUADSET:
        memset(buf, 0, sizeof(sf2dQuadSet));
        ((sf2dQuadSet *)buf)->scale_x = 1.0f;
        ((sf2dQuadSet *)buf)->scale_y = 1.0f;
        sf2dBaseInit(&((sf2dQuadSet *)buf)->base, PRIM_UV | PRIM_SPRITE);
        break;
    }
}

/* On the PS2 the quad was then drawn as a sprite, by two corners. With Direct3D it looks the same as before, but the PRIM flags set until now are
   lost, so this comes before sf2dSetPrim. */
// XBOX 0x00160400 PC 0x00564590
void sf2dQuadUseSprite(void *buf)
{
    sf2dQuad *quad = buf;
    u8 *flag;

    if (!quad) return;
    flag = &quad->sprite_flag;
    quad->base.reg_prim = PRIM_UV | PRIM_SPRITE;
    *flag |= 1;                             /* nobody reads it */
}

/* A texture and a color table (for sf2dSetClutData) out of a file that is loaded. Both return 0 if the file is not loaded. */
// XBOX 0x00160420 PC 0x005645b0
sgTexData *sf2dGetTex(int arc_id, int t_id)
{
    void *tex_arc = sfFileArcGetAddress(arc_id);
    if (tex_arc) return sgTexArcGetTexture(tex_arc, t_id);
    return 0;
}

// XBOX 0x00160440 PC 0x005645d0
u32 sf2dGetCBP(int arc_id, int c_id)
{
    u32 clut;
    void *tex_arc = sfFileArcGetAddress(arc_id);

    if (tex_arc) {
        clut = (u32)sgTexArcGetClut(tex_arc, c_id);
        if (clut) return clut;
    }
    return 0;
}

// XBOX 0x00160470 PC 0x00564600
void sf2dSetTexData(void *buf, sf2dType type, sgTexData *tex, u8 tcc, u8 tfx)
{
    sf2dBase *base;

    if (!buf) return;
    base = sf2dGetBase(buf, type);
    if (!tex) return;
    base->tex_data.tex = tex;
    base->tex_data.tcc = tcc;
    base->tex_data.tfx = tfx;
}

// XBOX 0x001604c0 PC 0x00564650
void sf2dSetClutData(void *buf, sf2dType type, u32 cbp, u32 ofs)
{
    sf2dBase *base;

    if (!buf) return;
    base = sf2dGetBase(buf, type);
    base->clut_data.cbp = cbp;
    base->clut_data.ofs = ofs;
}

/* What the setters set: ot is the place in the drawing order table (sf2dAddOT). sf2dSetPrim adds flags, sf2dPrimRegOff takes them away; the
   other two registers are replaced. */
// XBOX 0x00160500 PC 0x00564690
void sf2dSetOT(void *buf, sf2dType type, u16 ot) { if (buf) sf2dGetBase(buf, type)->ot = ot; }
// XBOX 0x00160540 PC 0x005646d0
void sf2dSetZ(void *buf, sf2dType type, u16 z) { if (buf) sf2dGetBase(buf, type)->z = z; }
// XBOX 0x00160580 PC 0x00564710
void sf2dSetAlpha(void *buf, sf2dType type, u64 val) { if (buf) sf2dGetBase(buf, type)->reg_alpha = val; }
// XBOX 0x001605c0 PC 0x00564750
void sf2dSetPrim(void *buf, sf2dType type, u64 val) { if (buf) sf2dGetBase(buf, type)->reg_prim |= val; }
// XBOX 0x00160610 PC 0x005647a0
void sf2dPrimRegOff(void *buf, sf2dType type, u64 val) { if (buf) sf2dGetBase(buf, type)->reg_prim &= ~val; }
// XBOX 0x00160660 PC 0x005647f0
void sf2dSetTest(void *buf, sf2dType type, u64 val) { if (buf) sf2dGetBase(buf, type)->reg_test = val; }
// XBOX 0x001606a0 PC 0x00564830
void sf2dQuadSetUV(sf2dQuad *buf, int u0, int v0, int u1, int v1) { if (buf) { buf->u0 = u0; buf->v0 = v0; buf->u1 = u1; buf->v1 = v1; } }
// XBOX 0x001606d0 PC 0x00564860
void sf2dQuadSetScaleX(sf2dQuad *buf, float scale) { if (buf) buf->scale_x = scale; }
// XBOX 0x001606f0 PC 0x00564870
void sf2dQuadSetScaleY(sf2dQuad *buf, float scale) { if (buf) buf->scale_y = scale; }
// XBOX 0x00160710 PC 0x00564880
void sf2dQuadSetRot(sf2dQuad *buf, float rot) { if (buf) buf->rot = rot; }

// XBOX 0x00160730 PC 0x00564890
void sf2dLineSetXY(sf2dLine *buf, float x0, float y0, float x1, float y1)
{
    if (!buf) return;
    buf->v[0].x = x0; buf->v[0].y = y0;
    buf->v[1].x = x1; buf->v[1].y = y1;
}

// XBOX 0x00160770 PC 0x005648c0
void sf2dTriSetXY(sf2dTri *buf, float x0, float y0, float x1, float y1, float x2, float y2)
{
    if (!buf) return;
    buf->v[0].x = x0; buf->v[0].y = y0;
    buf->v[1].x = x1; buf->v[1].y = y1;
    buf->v[2].x = x2; buf->v[2].y = y2;
}

// XBOX 0x001607c0 PC 0x00564900
void sf2dQuadSetXYWH(sf2dQuad *buf, float x, float y, float w, float h) { if (buf) { buf->x = x; buf->y = y; buf->w = w; buf->h = h; } }
// XBOX 0x00160800 PC 0x00564930
void sf2dQuadSetXY(sf2dQuad *buf, float x, float y) { if (buf) { buf->x = x; buf->y = y; } }
// XBOX 0x00160820 PC 0x00564950
void sf2dTriSetOffsetXY(sf2dTri *buf, int cx, int cy) { if (buf) { buf->ofs_x = cx; buf->ofs_y = cy; } }
// XBOX 0x00160840 PC 0x00564970
void sf2dQuadSetOffsetXY(sf2dQuad *buf, int ofsx, int ofsy) { if (buf) { buf->ofs_x = ofsx; buf->ofs_y = ofsy; } }
// XBOX 0x00160860 PC 0x00564990
void sf2dLineSetColor(sf2dLine *buf, u32 col0, u32 col1) { if (buf) { buf->v[0].col = col0; buf->v[1].col = col1; } }
// XBOX 0x00160880 PC 0x005649b0
void sf2dTriSetColor(sf2dTri *buf, u32 col0, u32 col1, u32 col2) { if (buf) { buf->v[0].col = col0; buf->v[1].col = col1; buf->v[2].col = col2; } }

// XBOX 0x001608a0 PC 0x005649d0
void sf2dQuadSetColor(sf2dQuad *buf, u32 col0, u32 col1, u32 col2, u32 col3)
{
    if (!buf) return;
    buf->col[0] = col0; buf->col[1] = col1; buf->col[2] = col2; buf->col[3] = col3;
}

/* ---------------------------------------------------------------- drawing
   On the PS2 the four MakePkt functions wrote a packet for the graphics chip. Here the line, the triangle and the quad draw at once with
   Direct3D; the quad set was never rewritten and still writes its packet, which nothing uses. */

/* BUG (original, not on the PC): the last line has 48 where the triangle and the quad have 480. Whoever draws next in the PS2's coordinates and
   does not set the screen first gets a tenth of the height. The functions of this file set it; others were not looked at. */
// XBOX 0x001608d0 PC 0x00564a00
static void sf2dLineMakePkt(void *tmp)
{
    sf2dLine *buf = tmp;
    int i;
    sf2dVertex *vertex;
    int w, h;
    pcVertex v[2];
    u64 alpha, prim, test;

    if (!buf) return;
    vertex = buf->v;
    prim = buf->base.reg_prim;
    alpha = buf->base.reg_alpha;
    test = buf->base.reg_test;
    gsSetPrim(prim);
    gsSetAlpha(alpha);
    gsSetTest(test);
    pc2dSetTex(&buf->base, &w, &h);
    for (i = 0; i < 2; i++) {
        v[i].x = vertex->x;
        v[i].y = vertex->y;
        v[i].z = (float)buf->base.z;
        v[i].w = 1.0f;
        v[i].u = (float)vertex->u / (float)w;
        v[i].v = (float)vertex->v / (float)h;
        v[i].col = pcGsColor(vertex->col);
        vertex++;
    }
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_FOGENABLE, FALSE);
    shaderSetVertex(VS_2D);
    shaderSetScreen640();
    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_LINELIST, 1, v, sizeof(pcVertex));
    shaderSetScreen(640.0f, 48.0f);
}

/* The three points are turned and scaled around (ofs_x, ofs_y).
   BUG (original): all three get the first point's color and texture position, because `vertex` is not moved on in the loop. Nobody sees it: the
   game's triangles have one color and no texture. */
// XBOX 0x00160a20 PC 0x00564bc0
static void sf2dTriMakePkt(void *tmp)
{
    sf2dTri *buf = tmp;
    sf2dVertex *vertex;
    sgMat4 src, dst, scale;
    sgVec4 rot_q;
    sgMat4 mat;
    int i;
    int w, h;
    pcVertex v[3];
    u64 alpha, prim, test;

    if (!buf) return;
    vertex = buf->v;
    prim = buf->base.reg_prim;
    alpha = buf->base.reg_alpha;
    test = buf->base.reg_test;

    src[0][0] = buf->v[0].x - (float)buf->ofs_x;
    src[0][1] = buf->v[0].y - (float)buf->ofs_y;
    src[1][0] = buf->v[1].x - (float)buf->ofs_x;
    src[1][1] = buf->v[1].y - (float)buf->ofs_y;
    src[2][0] = buf->v[2].x - (float)buf->ofs_x;
    src[2][1] = buf->v[2].y - (float)buf->ofs_y;
    src[3][0] = 0.0f;
    src[3][1] = 0.0f;
    for (i = 0; i < 4; i++) { src[i][2] = 0.0f; src[i][3] = 1.0f; }
    sgMatrixCopy(scale, sg_matrix_unit);
    scale[0][0] *= buf->scale;
    scale[1][1] *= buf->scale;
    sgQuatFromAxisAngle(rot_q, sg_vector_unit_z, buf->rot);
    sgQuatMulMatrix(mat, rot_q, scale);
    mat[3][0] = (float)buf->ofs_x;
    mat[3][1] = (float)buf->ofs_y;
    sgMatrixMul(dst, mat, src);

    gsSetPrim(prim);
    gsSetAlpha(alpha);
    gsSetTest(test);
    pc2dSetTex(&buf->base, &w, &h);
    for (i = 0; i < 3; i++) {
        v[i].x = dst[i][0];
        v[i].y = dst[i][1];
        v[i].z = (float)buf->base.z;
        v[i].w = 1.0f;
        v[i].u = (float)vertex->u / (float)w;
        v[i].v = (float)vertex->v / (float)h;
        v[i].col = pcGsColor(vertex->col);
    }
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_FOGENABLE, FALSE);
    shaderSetVertex(VS_2D);
    shaderSetScreen640();
    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_TRIANGLELIST, 1, v, sizeof(pcVertex));
    shaderSetScreen(640.0f, 480.0f);
}

/* While on, a quad's points are pixels of the 640 x 480 screen, not of the PS2's 512 x 448 picture.
   misc_logo.c, misc_title.c, ev_3ldk0_etc.c and sf_message.c turn it on around an sf2dDraw. */
// XBOX 0x00160ce0 PC 0x00564ef0
void sf2dQuadRawXY(int on) { quad_raw_xy = on; }

/* A rectangle, turned and scaled around (ofs_x, ofs_y) and then put at (x, y). Drawn as a strip of two triangles: corner i is
   right if i is odd, low if i is 2 or 3.
   XBOX: the PC puts the texture positions half a pixel inside the rectangle. */
// XBOX 0x00160cf0 PC 0x00564f00
static void sf2dQuadMakePkt(void *tmp)
{
    sf2dQuad *buf = tmp;
    sgMat4 src, dst, scale;
    sgVec4 rot_q;
    sgMat4 mat;
    int i;
    int w, h;
    pcVertex v[4];
    u64 alpha, prim, test;
    float fu, fv;

    if (!buf) return;
    w = 1;
    h = 1;
    prim = buf->base.reg_prim;
    alpha = buf->base.reg_alpha;
    test = buf->base.reg_test;

    src[0][0] = itof(-buf->ofs_x);
    src[0][1] = itof(-buf->ofs_y);
    src[1][0] = src[0][0] + buf->w;
    src[1][1] = src[0][1];
    src[2][0] = src[0][0];
    src[2][1] = src[0][1] + buf->h;
    src[3][0] = src[0][0] + buf->w;
    src[3][1] = src[0][1] + buf->h;
    for (i = 0; i < 4; i++) { src[i][2] = 0.0f; src[i][3] = 1.0f; }
    sgMatrixCopy(scale, sg_matrix_unit);
    scale[0][0] *= buf->scale_x;
    scale[1][1] *= buf->scale_y;
    sgQuatFromAxisAngle(rot_q, sg_vector_unit_z, buf->rot);
    sgQuatMulMatrix(mat, rot_q, scale);
    mat[3][0] = buf->x;
    mat[3][1] = buf->y;
    sgMatrixMul(dst, mat, src);

    gsSetPrim(prim);
    gsSetAlpha(alpha);
    gsSetTest(test);
    pc2dSetTex(&buf->base, &w, &h);
    for (i = 0; i < 4; i++) {
        v[i].x = dst[i][0];
        v[i].y = dst[i][1];
        v[i].z = (float)buf->base.z;
        v[i].w = 1.0f;
        if (i % 2 == 0) fu = (float)buf->u0; else fu = (float)buf->u1;
        if (i / 2 == 0) fv = (float)buf->v0; else fv = (float)buf->v1;
        v[i].u = fu * (1.0f / (float)w);
        v[i].v = fv * (1.0f / (float)h);
        v[i].col = pcGsColor(buf->col[i]);
    }
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_FOGENABLE, FALSE);
    if (!quad_raw_xy) {
        shaderSetVertex(VS_2D);
        shaderSetScreen640();
    } else {
        shaderSetVertex(VS_2D_RAW);
    }
    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_TRIANGLESTRIP, 2, v, sizeof(pcVertex));
    if (!quad_raw_xy) shaderSetScreen(640.0f, 480.0f);
}

/* A set of quads that share turn, scale, color and texture. Still the PS2's code: it writes the registers into the packet at
   sg_packet_cur, two corners to a quad (a "sprite"). The game never draws a set. */
// XBOX 0x00161040 PC 0x005652d0
static void sf2dQSetMakePkt(void *tmp)
{
    sf2dQuadSet *buf = tmp;
    sf2dParts *parts;
    sgMat4 src, dst, scale;
    sgVec4 rot_q;
    sgMat4 mat;
    int i, j;

    if (!buf) return;
    sgMatrixCopy(scale, sg_matrix_unit);
    scale[0][0] *= buf->scale_x;
    scale[1][1] *= buf->scale_y;
    sgQuatFromAxisAngle(rot_q, sg_vector_unit_z, buf->rot);
    SG_PACKET_AD(buf->base.reg_prim, GS_PRIM);
    SG_PACKET_AD(GS_CLAMP_BOTH, GS_CLAMP_1);
    if (buf->base.tex_data.tex || buf->base.clut_data.cbp) SG_PACKET_AD(0, GS_TEXFLUSH);
    if (buf->base.tex_data.tex) {
        sf2dTexData *p_data = &buf->base.tex_data;
        u64 tex0 = sgTextureTEX0((sgTexture *)p_data->tex, p_data->tcc, p_data->tfx);
        if (buf->base.clut_data.ofs && ((sgTexture *)p_data->tex)->psm == GS_PSMT4) {
            sf2dClutData *cl = &buf->base.clut_data;        /* a 16-color texture: `ofs` picks its 16 out of the table */
            SG_PACKET_AD(GS_TEX0_LOAD_CLUT(cl->cbp), GS_TEX0_1);
            SG_PACKET_AD(tex0 | ((u64)cl->ofs << 56), GS_TEX0_1);
        } else {
            sf2dClutData *cl = &buf->base.clut_data;
            SG_PACKET_AD(GS_TEX0_LOAD_CLUT(cl->cbp), GS_TEX0_1);
            SG_PACKET_AD(tex0, GS_TEX0_1);
        }
        SG_PACKET_AD(0, GS_TEX1_1);
    }
    if (buf->base.reg_alpha) SG_PACKET_AD(buf->base.reg_alpha, GS_ALPHA_1);
    if (buf->base.reg_test) { SG_PACKET_AD(buf->base.reg_test, GS_TEST_1); } else { SG_PACKET_AD(TEST_ALL, GS_TEST_1); }

    for (i = 0, parts = buf->parts; i < buf->parts_num; i++, parts++) {
        int z, x, y;

        src[0][0] = parts->x + itof(-buf->ofs_x);
        src[0][1] = parts->y + itof(-buf->ofs_y);
        src[1][0] = src[0][0] + parts->w;
        src[1][1] = src[0][1];
        src[2][0] = src[0][0];
        src[2][1] = src[0][1] + parts->h;
        src[3][0] = src[0][0] + parts->w;
        src[3][1] = src[0][1] + parts->h;
        for (j = 0; j < 4; j++) { src[j][2] = 0.0f; src[j][3] = 1.0f; }
        sgQuatMulMatrix(mat, rot_q, scale);
        mat[3][0] = buf->base_x;
        mat[3][1] = buf->base_y;
        sgMatrixMul(dst, mat, src);
        z = buf->base.z;
        SG_PACKET_AD(GS_SET_UV(parts->u0 << 4, parts->v0 << 4), GS_UV);
        SG_PACKET_AD(GS_SET_RGBAQ(buf->col, 0x3f800000), GS_RGBAQ);
        x = ftoi(dst[0][0]);
        y = ftoi(dst[0][1]);
        SG_PACKET_AD(GS_SET_XYZ(x - sfSysEnvDrawBufferWidth() / 2 + 0x800, y - sfSysEnvDrawBufferHeight() / 2 + 0x800, z), GS_XYZ2);
        SG_PACKET_AD(GS_SET_UV(parts->u1 << 4, parts->v1 << 4), GS_UV);
        SG_PACKET_AD(GS_SET_RGBAQ(buf->col, 0x3f800000), GS_RGBAQ);
        x = ftoi(dst[3][0]);
        y = ftoi(dst[3][1]);
        SG_PACKET_AD(GS_SET_XYZ(x - sfSysEnvDrawBufferWidth() / 2 + 0x800, y - sfSysEnvDrawBufferHeight() / 2 + 0x800, z), GS_XYZ2);
    }
}

/* Draws the shape now. */
// XBOX 0x001615f0 PC 0x00565840
void sf2dDraw(void *buf, sf2dType type)
{
    switch (type) {
    case SF_2D_LINE:    sf2dLineMakePkt(buf); break;
    case SF_2D_TRI:     sf2dTriMakePkt(buf); break;
    case SF_2D_QUAD:    sf2dQuadMakePkt(buf); break;
    case SF_2D_QUADSET: sf2dQSetMakePkt(buf); break;
    }
}

/* On the PS2: builds the packet and puts it into the drawing order table at the shape's `ot`. With Direct3D the three rewritten shapes are
   drawn by this at once, and the packet entered in the table is empty for them. Only misc_iexplanation.c uses it.
   0x4fffffff is probably what is left of a PS2 macro that turned a pointer into its uncached address. */
// XBOX 0x00161640 PC 0x00565890
void sf2dAddOT(void *buf, sf2dType type)
{
    void *pkt;
    sgSot *ot;
    sf2dBase *base = 0;

    ot = sfOtSotWork();
    if (!buf || !ot) return;
    pkt = sfOtPacketBufferGet();
    if (((u32)pkt & 0x4fffffff) == 0) return;

    sgPacketStart(pkt);
    sgPacketGifTagOpenPacked();
    sgPacketGifTagSetRegs(0xe, 1);         /* one register for each entry: 0xe, "address + data" */
    switch (type) {
    case SF_2D_LINE:    sf2dLineMakePkt(buf); base = &((sf2dLine *)buf)->base; break;
    case SF_2D_TRI:     sf2dTriMakePkt(buf); base = &((sf2dTri *)buf)->base; break;
    case SF_2D_QUAD:    sf2dQuadMakePkt(buf); base = &((sf2dQuad *)buf)->base; break;
    case SF_2D_QUADSET: sf2dQSetMakePkt(buf); base = &((sf2dQuadSet *)buf)->base; break;
    }
    sgPacketGifTagClose();
    sgSotSetGiftag(ot, pkt, base->ot, sgPacketSize());
    sfOtPacketBufferFix(sgPacketSize() << 4);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
