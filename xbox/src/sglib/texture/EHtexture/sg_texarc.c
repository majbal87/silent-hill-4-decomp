/* sglib/texture/EHtexture/sg_texarc.c: files of pictures and color tables.
   On the Xbox such a file also brings, for each picture and each color table, the head of a Direct3D resource (xbFileTexture below): a texture
   for a picture, a palette for a color table. Nothing has to be created or copied as on the PC: the head only gets the address of its contents
   written in, and is handed to Direct3D. The functions named pc... stand at the places of the PC's functions of these names, with these
   bodies; the names are ours (the PC source's), kept so that their callers read the same in both trees. Whether the code was first written for
   the PC or for the Xbox the program does not show.
   Without a place of their own: sgTexArcGetTexture, sgTexArcNClut (the linker made them one with identical functions of other files; their
   places here are those of the kept copies) and sgClutDataNPalettes, which nothing calls. Not in the program: sgTexDataLoadImage,
   sgClutDataLoadImage, sgTextureConstructFromTexData, sgTexManageClutDataConfirm. */
#include "sg_texture.h"
#include "xbox_d3d_sg.h"                      /* D3DDevice_SetTexture, D3DDevice_SetPalette, XD3DResource */

/* The head of a Direct3D resource as the data file has it. Only the two fields that this file uses are known. The name is ours. */
typedef struct xbFileTexture {
    XD3DResource head;                        /* 00  the three words Direct3D takes for a texture or a palette; this file writes `contents` */
    u32 unknown_0c[8];                        /* 0c */
    u32 data_offset;                          /* 2c  from the start of this structure to the contents */
} xbFileTexture;                              /* 0x30 bytes */

typedef struct _TextureArc {
    short n_texture;                          /* 00 */
    short n_clut;                             /* 02 */
    int pad[3];                               /* 04 */
    int offsets[1];                           /* 10  from the start of this structure: the pictures, then the color tables */
} _TextureArc;
typedef struct _TextureData {
    unsigned short w;                         /* 00 */
    unsigned short pad_s0;                    /* 02 */
    unsigned short h;                         /* 04 */
    unsigned short pad_s1;                    /* 06 */
    unsigned char image_psm;                  /* 08  the PS2's pixel format, */
    unsigned char load_psm;                   /* 09  and the one it is sent to video memory as */
    unsigned char pad_c0;                     /* 0a */
    unsigned char version;                    /* 0b  0: the picture follows at 10h */
    unsigned int offset_to_data;              /* 0c  from here to an xbFileTexture */
} _TextureData;                               /* 0x10 bytes */
typedef struct _ClutData {
    short psm;                                /* 00 */
    short version;                            /* 02 */
    unsigned int size;                        /* 04  how many heads follow, as pcTexSetClut and pcTexArcClutTexture use it; compared without sign on the Xbox */
    unsigned int pad;                         /* 08 */
    unsigned int offset_to_data;              /* 0c  from here to the xbFileTextures: one for each palette, or, if size is 1, one whose contents hold all palettes */
} _ClutData;                                  /* 0x10 bytes */

/* writes into the head where its contents are, which makes it ready for Direct3D */
static __inline xbFileTexture *xbFileTextureGet(xbFileTexture *t)
{
    t->head.contents = ((u32)t + t->data_offset) & 0x7fffffff;
    return t;
}

// XBOX 0x00031a00
sgTexData *sgTexArcGetTexture(sgTexArc *arc_data, int texture_id)
{
    _TextureArc *texarc = (_TextureArc *)arc_data;
    return (sgTexData *)((char *)texarc + texarc->offsets[texture_id]);
}

// XBOX 0x00031a10 PC 0x0042aac0
void *pcTexDataTexture(sgTexData *tex_data_addr)
{
    _TextureData *tex_data = (_TextureData *)tex_data_addr;
    return xbFileTextureGet((xbFileTexture *)((char *)tex_data + tex_data->offset_to_data));
}

// XBOX 0x00031a30 PC 0x0042ab80
void *pcTexArcTexture(sgTexArc *arc_data, int texture_id)
{
    sgTexData *tex_data = sgTexArcGetTexture(arc_data, texture_id);
    return pcTexDataTexture(tex_data);
}

/* gives the picture to Direct3D */
// XBOX 0x00031be0 PC 0x0042aba0
void pcTexSet(sgTexData *tex_data, int stage)
{
    D3DDevice_SetTexture(stage, pcTexDataTexture(tex_data));
}

/* only the low byte of clut_id counts here; pcTexArcClutTexture takes the palette from the bits above */
// XBOX 0x00031a60 PC 0x0042abd0
sgClutData *sgTexArcGetClut(sgTexArc *arc_data, int clut_id)
{
    _TextureArc *texarc = (_TextureArc *)arc_data;
    return (sgClutData *)((char *)texarc + texarc->offsets[(clut_id & 0xff) + texarc->n_texture]);
}

// XBOX 0x00031b40
int sgTexArcNClut(sgTexArc *arc_data) { return ((_TextureArc *)arc_data)->n_clut; }
int sgClutDataNPalettes(sgClutData *clut_data_) { return ((_ClutData *)clut_data_)->size; }

static __inline xbFileTexture *pcClutDataTexture(sgClutData *clut_data_, int palette)
{
    _ClutData *clut_data = (_ClutData *)clut_data_;
    if (palette >= clut_data->size) palette = 0;
    return xbFileTextureGet((xbFileTexture *)((char *)clut_data + clut_data->offset_to_data) + palette);
}

// XBOX 0x00031a80 PC 0x0042abf0
void *pcTexArcClutTexture(sgTexArc *arc_data, int clut_id) { return pcClutDataTexture(sgTexArcGetClut(arc_data, clut_id), clut_id >> 8); }

/* Gives Direct3D the palette for the picture that pcTexSet has set. A color table with one head keeps all its palettes in that head's contents,
   64 bytes each. */
// XBOX 0x00031ad0 PC 0x0042acd0
void pcTexSetClut(u32 cbp, int stage, int palette)
{
    _ClutData *clut_data = (_ClutData *)cbp;
    xbFileTexture *t;

    if (clut_data->size == 1) {
        t = (xbFileTexture *)((char *)clut_data + clut_data->offset_to_data);
        t->head.contents = (u32)t + t->data_offset;
        if (palette) t->head.contents += palette << 6;
    } else {
        if (palette >= clut_data->size) palette = 0;
        t = (xbFileTexture *)((char *)clut_data + clut_data->offset_to_data) + palette;
        t->head.contents = (u32)t + t->data_offset;
    }
    t->head.contents &= 0x7fffffff;
    D3DDevice_SetPalette(stage, t);
}

/* the manager's entry for the picture; a new one if it has none. It still lays out the PS2's video memory, which nothing fills here. */
// XBOX 0x00031b50 PC 0x0042adb0
void *sgTexManageTexDataConfirm(sgTexData *tex_data_addr)
{
    _TextureData *tex_data = (_TextureData *)tex_data_addr;
    void *tex_id;
    void *raw_data;

    if (tex_data == 0) return 0;
    if (tex_data->version > 0) raw_data = (char *)tex_data + tex_data->offset_to_data;
    else raw_data = tex_data + 1;
    tex_id = sgTextureManageSearch(raw_data);
    if (tex_id) return tex_id;
    if (tex_data->version > 0)
        return sgTexManageTextureCreateVaryPSM(raw_data, tex_data->image_psm, tex_data->w, tex_data->h, tex_data->load_psm);
    return sgTexManageTextureCreate(raw_data, tex_data->image_psm, tex_data->w, tex_data->h);
}

// XBOX 0x00031bc0 PC 0x0042ae20
void pcTexGetSize(sgTexData *tex_data_addr, int *w, int *h)
{
    _TextureData *tex_data = (_TextureData *)tex_data_addr;
    *w = tex_data->w;
    *h = tex_data->h;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
