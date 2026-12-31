/* sh4/sys/raster/sf_2d.c: drawing in screen coordinates: menus, the map, texts, filters, particles. There are two ways:
   - The shapes (sf2d...): a line, triangle or quad is a structure that the game keeps. sf2dConstruct makes it, the sf2dSet... functions fill it,
     sf2dDraw draws it.
   - The list of points (pcPrim...), the PC's own way: pcPrimClear, then points or whole shapes, then pcPrimDraw.
   Both take the PS2's numbers for how to draw: PRIM_... stand below, ALPHA_... and TEST_... in sg_texture.h. Colors are the PS2's too: 0xaabbggrr,
   and 0x80 is full. The ready-made filters over the whole picture are in sf_filter.h.
   Field names are the developers', from the prototype's debug data; the names sf2dTexData and sf2dClutData are ours. */
#ifndef SF_2D_H
#define SF_2D_H
#include "sh4.h"
#include "sg_texture.h"       /* sgTexData, ALPHA_..., TEST_... */

/* ---------------------------------------------------------------- the shapes */

typedef enum { SF_2D_LINE, SF_2D_TRI, SF_2D_QUAD, SF_2D_QUADSET } sf2dType;

/* On the PS2 a shape's texture is a sgTexture, a place in the video memory, and cbp the place of its color table there. The PC hands over the
   picture and the color table of the file themselves (sgTexArcGetTexture, sgTexArcGetClut); cbp is the table's address. */

typedef struct { sgTexData *tex; u8 tcc, tfx, pad[2]; } sf2dTexData;
typedef struct { u32 cbp, ofs; } sf2dClutData;

typedef struct {
    u64 reg_alpha;                                              /* 00 ALPHA_... */
    u64 reg_prim;                                               /* 08 PRIM_... */
    u64 reg_test;                                               /* 10 TEST_...; a new shape has 0, which is like TEST_NONE */
    sf2dTexData tex_data;                                       /* 18 */
    sf2dClutData clut_data;                                     /* 20 */
    u16 ot;                                                     /* 28 place in the drawing order table, for sf2dAddOT */
    u16 z;                                                      /* 2a depth; a new shape has 0xf000 */
    u8 filter;                                                  /* 2c not in the PS2 prototype: 1, as in a new shape: the texture is smoothed */
} sf2dBase;                                                     /* 0x30 bytes */

typedef struct { float x, y; int u, v; u32 col; } sf2dVertex;

typedef struct { sf2dBase base; sf2dVertex v[2]; } sf2dLine;
typedef struct { sf2dBase base; sf2dVertex v[3]; float rot, scale; int ofs_x, ofs_y; } sf2dTri;
typedef struct {
    sf2dBase base;
    float x, y, w, h;                                           /* 30 */
    int u0, v0, u1, v1;                                         /* 40 */
    u32 col[4];                                                 /* 50 */
    float rot, scale_x, scale_y;                                /* 60 */
    int ofs_x, ofs_y;                                           /* 6c the point it is turned and scaled around; it lies at (x, y) */
    u8 sprite_flag;                                             /* 74 set by sf2dQuadUseSprite; nobody reads it */
} sf2dQuad;
typedef struct { float x, y, w, h; int u0, v0, u1, v1; } sf2dParts;
typedef struct {                                                /* quads with one turn, scale, color and texture. The game never draws one */
    sf2dBase base;
    float rot, base_x, base_y, scale_x, scale_y;                /* 30 */
    int ofs_x, ofs_y;                                           /* 44 */
    u32 col;                                                    /* 4c */
    int parts_num;                                              /* 50 */
    sf2dParts *parts;                                           /* 54 */
} sf2dQuadSet;

/* `buf` is one of the four shapes, and `type` says which. */
void sf2dConstruct(void *buf, sf2dType type);
void sf2dQuadUseSprite(void *buf);              /* changes nothing on the PC, but takes the PRIM_... flags away that were set before */
sgTexData *sf2dGetTex(int arc_id, int t_id);    /* picture t_id of a file that is loaded; 0: it is not. The next: the same for a color table */
u32 sf2dGetCBP(int arc_id, int c_id);
void sf2dSetTexData(void *buf, sf2dType type, sgTexData *tex, u8 tcc, u8 tfx);     /* every caller says 1, 0: TCC_ALPHA, TFX_MODULATE */
void sf2dSetClutData(void *buf, sf2dType type, u32 cbp, u32 ofs);                  /* ofs: which of the tables that lie at cbp */
void sf2dSetOT(void *buf, sf2dType type, u16 ot);
void sf2dSetZ(void *buf, sf2dType type, u16 z);
void sf2dSetAlpha(void *buf, sf2dType type, u64 val);
void sf2dSetPrim(void *buf, sf2dType type, u64 val);        /* adds flags to those that are set; the next takes them away */
void sf2dPrimRegOff(void *buf, sf2dType type, u64 val);
void sf2dSetTest(void *buf, sf2dType type, u64 val);
void sf2dQuadSetUV(sf2dQuad *buf, int u0, int v0, int u1, int v1);
void sf2dQuadSetScaleX(sf2dQuad *buf, float scale);
void sf2dQuadSetScaleY(sf2dQuad *buf, float scale);
void sf2dQuadSetRot(sf2dQuad *buf, float rot);
void sf2dLineSetXY(sf2dLine *buf, float x0, float y0, float x1, float y1);
void sf2dTriSetXY(sf2dTri *buf, float x0, float y0, float x1, float y1, float x2, float y2);
void sf2dQuadSetXYWH(sf2dQuad *buf, float x, float y, float w, float h);
void sf2dQuadSetXY(sf2dQuad *buf, float x, float y);
void sf2dTriSetOffsetXY(sf2dTri *buf, int cx, int cy);
void sf2dQuadSetOffsetXY(sf2dQuad *buf, int ofsx, int ofsy);
void sf2dLineSetColor(sf2dLine *buf, u32 col0, u32 col1);
void sf2dTriSetColor(sf2dTri *buf, u32 col0, u32 col1, u32 col2);
void sf2dQuadSetColor(sf2dQuad *buf, u32 col0, u32 col1, u32 col2, u32 col3);
void sf2dDraw(void *buf, sf2dType type);        /* draws now */
void sf2dAddOT(void *buf, sf2dType type);       /* on the PS2: enters it in the drawing order table. On the PC it is drawn at once here too */

/* ---------------------------------------------------------------- the PC's own functions */

void sf2dQuadRawXY(int on);                     /* while on, a quad's points are not moved to the screen's middle */
u32 pcGsColor(u32 col);                         /* a PS2 color as a Direct3D color */
void pc2dTexOff(void);                          /* draw without a texture */
void pc2dTexOn(int tcc, int tfx, int filter);   /* draw with the one that is set */
void pc2dSetTex(sf2dBase *base, int *w, int *h);    /* sets the shape's texture and gives its size */
void pc2dSetFilter(void *buf, sf2dType type, u8 filter);    /* 1: the texture is smoothed (sf2dBase.filter) */
void pc2dSaveGs(void);                          /* keeps how PRIM, ALPHA and the depth test are set; the next brings it back */
void pc2dRestoreGs(void);
void pc2dSaveStencil(void);                     /* the same for the stencil buffer */
void pc2dRestoreStencil(void);
void pc2dStencilOff(void);

/* ---------------------------------------------------------------- the list of points
   Most filters and particles are drawn so. pcPrimDraw does not empty the list. */

/* 0x1c bytes; w is 1 except for PC_SPACE_PS2_W; u and v: see tex_w of pcPrimDraw */
typedef struct { float x, y, z, w; u32 col; float u, v; } pcVertex;

/* what the points' x and y mean: the last parameter of pcPrimDraw. The number also chooses the vertex shader (src/pc/d3d_vshader.c). */
enum {
    PC_SPACE_PS2,                               /* 0: pixels of the PS2's 512 x 448 picture */
    PC_SPACE_640,                               /* 1: pixels of the PC's 640 x 480 screen */
    PC_SPACE_PS2_W,                             /* 2: as 0, but the points have a w of their own, which lays the texture on in perspective */
    PC_SPACE_64X32                              /* 3: pixels of a small picture of 64 x 32 */
};

/* The PS2's register PRIM: a shape and flags. Only PRIM_GOURAUD, PRIM_FGE and PRIM_BLEND have an effect (gsSetPrim). In pcPrimDraw the shape follows
   from the functions that gave the points, and whether there is a texture from pcPrimDraw's `tex` or the shape's own. */
#define PRIM_POINT          0
#define PRIM_LINE           1
#define PRIM_LINE_STRIP     2
#define PRIM_TRIANGLE       3
#define PRIM_TRIANGLE_STRIP 4
#define PRIM_TRIANGLE_FAN   5
#define PRIM_SPRITE         6                   /* a rectangle, by two corners */
#define PRIM_GOURAUD        8                   /* the colors run smoothly from corner to corner; without it a triangle has one color */
#define PRIM_TEXTURE        0x10
#define PRIM_FGE            0x20                /* fog; Sony's name for it */
#define PRIM_BLEND          0x40                /* mixed with the picture as ALPHA says. Without it alpha counts only for the alpha test */
#define PRIM_UV             0x100               /* positions in the texture are counted in pixels */
/* what many effects use: with a texture, and mixed with the picture */
#define PRIM_STRIP_TEX        (PRIM_TRIANGLE_STRIP | PRIM_GOURAUD | PRIM_TEXTURE | PRIM_BLEND)
#define PRIM_FAN_TEX          (PRIM_TRIANGLE_FAN | PRIM_GOURAUD | PRIM_TEXTURE | PRIM_BLEND)
#define PRIM_RECT_TEX         (PRIM_SPRITE | PRIM_TEXTURE | PRIM_BLEND | PRIM_UV)
#define PRIM_RECT_TEX_GOURAUD (PRIM_RECT_TEX | PRIM_GOURAUD)

/* z of pcPrimDraw */
#define PC_Z_OF_POINTS (-1.0f)                  /* each point keeps its own depth */
#define PC_Z_SHAPES 61440.0f                    /* the depth that a new shape has too (0xf000) */

void pcPrimInit(void);                          /* once, at the start */
void pcPrimClear(void);
void pcPrimPoint(float x, float y, float z, float u, float v, u32 col);     /* one more point of a strip of triangles */
void pcPrimPointFan(float x, float y, float z, float u, float v, u32 col);  /* one more point of a fan */
void pcPrimRect(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, u32 col0, u32 col1);      /* col0: the upper edge */
void pcPrimLine(pcVertex *v0, pcVertex *v1);
void pcPrimTriangle(pcVertex *v0, pcVertex *v1, pcVertex *v2);
void pcPrimQuad(pcVertex *v0, pcVertex *v1, pcVertex *v2, pcVertex *v3);    /* the corners in order around it */
void pcPrimSetW(float w);                       /* w of the next pcPrimPoint or pcPrimPointFan; without it 1. Lines, triangles and quads: from 0 up
                                                   it makes their points' own w count, until -1 is set */
void pcPrimClampOn(void);                       /* bring texture positions into the area of pcPrimSetClamp as points are added */
void pcPrimClampOff(void);
void pcPrimSetClamp(int mode, float u0, float u1, float v0, float v1);      /* mode: CLAMP_... (sg_texture.h) */
void pcPrimTexAlphaOff(void);                   /* pcPrimDraw then leaves the alpha of its texture out */
void pcPrimTexAlphaOn(void);                    /* the usual */
extern u8 pcPrimNoZWrite;                       /* 1: pcPrimDraw leaves the depth buffer as it is */
/* Draws the points that were collected. Returns 0 if there were none, else 1.
   no_tex_set 0: tex is a Direct3D texture or 0 and is set here; tex2, if it is not 0, takes its place. 1: the caller has set the texture (pcTexSet);
   tex is the game's sgTexData, for the size alone. tex_w, tex_h: the size that u and v are counted in; not above 0: that of tex.
   z: one depth for all points, or PC_Z_OF_POINTS. filter 1: the texture is smoothed. space: PC_SPACE_... */
int pcPrimDraw(u64 alpha, u64 prim, u64 test, u8 no_tex_set, void *tex, float tex_w, float tex_h, void *tex2, float z, u8 filter, u8 space);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
