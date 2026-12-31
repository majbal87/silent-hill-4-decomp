/* sglib/texture/EHtexture: textures and their color tables ("cluts"), as files and as the renderers ask for them.
   On the PS2 this folder managed the video memory of the graphics chip. The Xbox keeps that bookkeeping, as the PC does, but draws with something
   else: each picture and color table brings the head of a Direct3D texture or palette in its file, ready to be used (sg_texarc.c).
   At the end: names for the numbers that the game writes into the PS2's drawing registers ALPHA and TEST.
   Structures and field names are the developers', from the prototype's debug data, unless docs/our-names.tsv lists them. */
#ifndef SG_TEXTURE_H
#define SG_TEXTURE_H
#include "sh4.h"

typedef struct sgTexArc sgTexArc;             /* a file of pictures and color tables; the prototype only knows the name */
typedef struct sgTexData sgTexData;           /* one picture of it */
typedef struct sgClutData sgClutData;         /* one set of color tables of it */

/* a texture as it lies in the PS2's video memory */
typedef struct sgTexture {
    short base;                               /* 00  where it starts, in blocks */
    short buffer_w;                           /* 02  width of the memory it lies in, in pixels */
    u8 psm;                                   /* 04  the pixel format */
    u8 data_psm;                              /* 05  the format it is sent in, which may be another */
    short w;                                  /* 06 */
    short h;                                  /* 08 */
    short buffer_size;                        /* 0a */
    short w2;                                 /* 0c  log2 of the width */
    short h2;                                 /* 0e  log2 of the height */
} sgTexture;                                  /* 0x10 bytes */

/* the PS2's pixel formats (Sony's numbers, their names without the SCE_ prefix) */
#define GS_PSMCT32 0x00
#define GS_PSMCT24 0x01
#define GS_PSMCT16 0x02
#define GS_PSMCT16S 0x0a
#define GS_PSMT8 0x13
#define GS_PSMT4 0x14
#define GS_PSMT8H 0x1b
#define GS_PSMT4HL 0x24
#define GS_PSMT4HH 0x2c
#define GS_PSMZ32 0x30
#define GS_PSMZ24 0x31
#define GS_PSMZ16 0x32
#define GS_PSMZ16S 0x3a

/* ---------------------------------------------------------------- sg_statictexture.c */
void sgStaticTextureInit(void);
void sgStaticClutInit(void);

/* ---------------------------------------------------------------- sg_texarc.c
   The pc... functions are not in the prototype. They hand out Direct3D's textures and palettes. */
sgTexData *sgTexArcGetTexture(sgTexArc *arc, int texture_no);
void *pcTexDataTexture(sgTexData *tex_data);                    /* the Direct3D texture of a picture */
void *pcTexArcTexture(sgTexArc *arc, int texture_no);           /* the same, by number */
void pcTexSet(sgTexData *tex_data, int stage);                  /* sets it for drawing. Gives nothing back on the Xbox (0x31be0 ends with Direct3D's call); the PC's gives the texture */
sgClutData *sgTexArcGetClut(sgTexArc *arc, int clut_no);
int sgTexArcNClut(sgTexArc *arc);
int sgClutDataNPalettes(sgClutData *clut_data);
void *pcTexArcClutTexture(sgTexArc *arc, int clut_no);          /* the Direct3D palette of a color table; palette << 8 | number */
void pcTexSetClut(u32 cbp, int stage, int palette);             /* sets it for drawing. cbp: a sgClutData's address, as sf2dGetCBP gives it */
void pcTexGetSize(sgTexData *tex_data, int *w, int *h);
void *sgTexManageTexDataConfirm(sgTexData *tex_data);           /* gives the manager's entry for the picture, making one if needed */

/* ---------------------------------------------------------------- sg_texmanage.c: which picture lies where in the PS2's video memory
   A picture's number here ("texture_id") is the address of its entry; 0: none. */
void sgTexManageTextureReset(void);
void *sgTextureManageEntry(void *tex_addr, int psm, int w, int h, int data_psm);
void *sgTextureManageSearch(void *tex_addr);
void sgTexManageInit(void);
void sgTexManageSetTextureBuffer(unsigned int start, unsigned int b_size);      /* in blocks of 256 bytes */
void sgTexManageReset(void);                                    /* forgets all pictures and color tables (empty on the PC) */
void sgTexManageSync(void);
void *sgTexManageTextureCreate(void *rawdata, int pixel_depth, int w, int h);
void *sgTexManageTextureCreateVaryPSM(void *rawdata, int pixel_depth, int w, int h, int data_psm);
sgTexture *sgTexManageTexture(void *texture_id);

/* ---------------------------------------------------------------- sg_texture.c
   tcc, tfx: fields of the PS2's register TEX0, how a texture and the color of the points make the color that is drawn (gsSetTexFunc) */
#define TCC_NO_ALPHA 0                          /* the texture's alpha is left out */
#define TCC_ALPHA    1                          /* it counts */
#define TFX_MODULATE 0                          /* texture times color: all the game uses */
#define TFX_DECAL    1                          /* the texture alone */
void sgTextureConstruct(sgTexture *tex, int base, int psm, int w, int h);
u64 sgTextureTEX0(sgTexture *tex, int tcc, int tfx);
u64 sgTextureTEX02(sgTexture *tex, int tcc, int tfx, int cbp, int cpsm, int cld);

/* ---------------------------------------------------------------- sg_textureload.c: sends a picture to the PS2's video memory. Without effect here */
void sgTextureLoadImageVif1(sgTexture *tex, int x0, int y0, int w, int h, void *image_data);
void sgTextureLoadImageVif1Wait(void);

/* ---------------------------------------------------------------- the PS2's drawing registers ALPHA and TEST
   How something is drawn the game still says in these numbers: to sf_2d.h (pcPrimDraw, sf2dSetAlpha, sf2dSetTest; the shapes and flags of PRIM are
   there), and to the renderers of characters and rooms (sgTERenderStateSetGS_..., sgEMRenderStateSetGS_...). gsSetAlpha and gsSetTest
   (pc/gs_state.c) turn them into Direct3D's states; for characters Model3EnvSetTEST (model3_env.c) does it with TEST. */

/* ALPHA, how the new color (s) is mixed with the picture that is there (d) */
#define ALPHA_SUB     0x42                      /* d - s * s.alpha */
#define ALPHA_MIX     0x44                      /* (s - d) * s.alpha + d: the usual way for see-through things */
#define ALPHA_ADD     0x48                      /* s * s.alpha + d */
#define ALPHA_DIFF    0x81                      /* (d - s) * s.alpha */
#define ALPHA_ONLY    0x88                      /* s * s.alpha: nothing of the picture stays */
#define ALPHA_DARKEN  0x89                      /* d * s.alpha: only the picture stays, darker */
/* ALPHA_MIX and ALPHA_ADD as many effects write them, with a FIX that they do not use */
#define ALPHA_MIX_80  0x8000000044
#define ALPHA_ADD_80  0x8000000048
/* With a fixed number in place of s.alpha: FIX, in the upper 32 bits, 128: all of it. XBOX: gsSetAlpha reads it (0x13550) and the picture is mixed
   by it; the PC's does not read it and takes s.alpha here too. Who writes them: ALPHA_SUB_FIX | ALPHA_FIX(0x80). The names are ours. */
#define ALPHA_FIX(n)     ((u64)(n) << 32)
#define ALPHA_MIX_FIX    0x64                   /* (s - d) * FIX + d */
#define ALPHA_ADD_FIX    0x68                   /* s * FIX + d */
#define ALPHA_ONLY_FIX   0xa8                   /* s * FIX: nothing of the picture stays */
#define ALPHA_COPY_FIX   0xa8                   /* the same */
#define ALPHA_COPY_80    0x80000000a8           /* the same with FIX 0x80: the shape covers the picture (draw_grad, 0x1229e0) */
#define ALPHA_DARKEN_FIX 0xa9                   /* d * FIX */
#define ALPHA_SUB_FIX    0x62                   /* d - s * FIX */
#define ALPHA_DIFF_FIX   0xa1                   /* (d - s) * FIX */
#define ALPHA_INVERT_FIX 0x26                   /* s - d * FIX: the picture taken away from the color */

/* TEST, which pixels are drawn and what they write. ALL: whatever the depth; NEAR: only what is not behind something drawn before.
   These nine are all that the renderer of characters knows. NO_Z, RGB and Z_ONLY work only there: gsSetTest lets every pixel through and writes
   color and depth. Who does not want the depth to be written in sf_2d.h sets pcPrimNoZWrite. */
#define TEST_ALL          0x30002
#define TEST_ALL_NO_Z     0x31001               /* the depth is not written */
#define TEST_ALL_RGB      0x33001               /* only the color is written, not its alpha and not the depth */
#define TEST_ALL_ALPHA    0x3000d               /* only pixels whose alpha is above 0; bits 4 to 11 can hold another limit */
#define TEST_NEAR         0x50002
#define TEST_NEAR_NO_Z    0x51001
#define TEST_NEAR_RGB     0x53001
#define TEST_NEAR_Z_ONLY  0x52001               /* only the depth is written: nothing is seen */
#define TEST_NEAR_ALPHA   0x5000d               /* the renderers' usual one */
/* Not for characters. PASS: the alpha test is on but lets every pixel through, so they do the same as TEST_NONE, TEST_ALL and TEST_NEAR.
   The two of NEAR differ only in what a pixel that fails would still write, and none fails. */
#define TEST_NONE         0x21000               /* whatever the depth, and the depth is not written */
#define TEST_NONE_PASS    0x21003
#define TEST_ALL_PASS     0x31003
#define TEST_ALL_NO_ATE   0x31000               /* Xbox: whatever the depth, the alpha test off; the name is ours */
#define TEST_NEAR_PASS    0x51003
#define TEST_NEAR_PASS2   0x53003

/* CLAMP, what lies beside a texture, one mode across and one down: gsSetClamp, pcPrimSetClamp */
#define CLAMP_REPEAT        0                   /* the texture again */
#define CLAMP_EDGE          1                   /* its last column or row */
#define CLAMP_REGION_EDGE   2                   /* the same two for a part of the texture */
#define CLAMP_REGION_REPEAT 3

#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
