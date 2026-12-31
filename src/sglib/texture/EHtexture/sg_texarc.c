/* sglib/texture/EHtexture/sg_texarc.c: files of pictures and color tables.
   On the PC such a file also brings each picture, and each color table together with the picture it belongs to, as a ready-made Direct3D
   texture (pcFileTexture, pc_preload.h). The functions named pc... are the PC's own and hand those out.
   Without an address of their own on the PC: sgTexArcGetTexture, sgTexArcNClut and sgClutDataNPalettes (the linker made them one with
   identical functions of other files). Not in the PC program: sgTexDataLoadImage, sgClutDataLoadImage, sgTextureConstructFromTexData,
   sgTexManageClutDataConfirm. */
#include "sg_texture.h"
#include "pc_preload.h"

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
    unsigned int offset_to_data;              /* 0c  from here; on the PC to a pcFileTexture, 0: none */
} _TextureData;                               /* 0x10 bytes */
typedef struct _ClutData {
    short psm;                                /* 00 */
    short version;                            /* 02 */
    int size;                                 /* 04  the number of color tables ("palettes") */
    unsigned int pad;                         /* 08 */
    unsigned int offset_to_data;              /* 0c  from here; on the PC to a pcFileTexture for each, 0: none */
} _ClutData;                                  /* 0x10 bytes */

/* makes the Direct3D texture if it is not there yet. preload.c has the same, but gives nothing back. */
static __forceinline IDirect3DTexture8 *pcFileTextureGet(pcFileTexture *t)
{
    if (!d3dExists(t->tex)) {
        int i;
        int n = t->n_levels;
        cacheCreateTexture(d3d_device, t->w, t->h, n, 0, t->format, D3DPOOL_MANAGED, &t->tex, 0);
        for (i = 0; i < n; i++) {
            D3DLOCKED_RECT locked;
            d3dTextureLock(t->tex, i, &locked, NULL, D3DLOCK_NOSYSLOCK);
            memCopyFast(locked.pBits, (char *)t + t->level_offset[i], t->level_size[i]);
            d3dTextureUnlock(t->tex, i);
        }
    }
    return t->tex;
}

sgTexData *sgTexArcGetTexture(sgTexArc *arc_data, int texture_id)
{
    _TextureArc *texarc = (_TextureArc *)arc_data;
    return (sgTexData *)((char *)texarc + texarc->offsets[texture_id]);
}

// PC 0x0042aac0
void *pcTexDataTexture(sgTexData *tex_data_addr)
{
    _TextureData *tex_data = (_TextureData *)tex_data_addr;
    if (tex_data->offset_to_data) return pcFileTextureGet((pcFileTexture *)((char *)tex_data + tex_data->offset_to_data));
    return 0;
}

// PC 0x0042ab80
void *pcTexArcTexture(sgTexArc *arc_data, int texture_id)
{
    sgTexData *tex_data = sgTexArcGetTexture(arc_data, texture_id);
    return pcTexDataTexture(tex_data);
}

/* gives the picture to Direct3D; 0 if the file has none */
// PC 0x0042aba0
void *pcTexSet(sgTexData *tex_data, int stage)
{
    IDirect3DTexture8 *tex = pcTexDataTexture(tex_data);
    if (tex) d3dSetTexture(d3d_device, stage, tex);
    return tex;
}

/* only the low byte of clut_id counts here; pcTexArcClutTexture takes the palette from the bits above */
// PC 0x0042abd0
sgClutData *sgTexArcGetClut(sgTexArc *arc_data, int clut_id)
{
    _TextureArc *texarc = (_TextureArc *)arc_data;
    return (sgClutData *)((char *)texarc + texarc->offsets[(clut_id & 0xff) + texarc->n_texture]);
}

int sgTexArcNClut(sgTexArc *arc_data) { return ((_TextureArc *)arc_data)->n_clut; }
int sgClutDataNPalettes(sgClutData *clut_data_) { return ((_ClutData *)clut_data_)->size; }

static __forceinline IDirect3DTexture8 *pcClutDataTexture(sgClutData *clut_data_, int palette)
{
    _ClutData *clut_data = (_ClutData *)clut_data_;
    if (palette >= clut_data->size) palette = 0;
    if (clut_data->offset_to_data) return pcFileTextureGet((pcFileTexture *)((char *)clut_data + clut_data->offset_to_data) + palette);
    return 0;
}

// PC 0x0042abf0
void *pcTexArcClutTexture(sgTexArc *arc_data, int clut_id) { return pcClutDataTexture(sgTexArcGetClut(arc_data, clut_id), clut_id >> 8); }

/* gives Direct3D the texture made with this palette (in place of the one pcTexSet has set) */
// PC 0x0042acd0
void pcTexSetClut(u32 cbp, int stage, int palette)
{
    _ClutData *clut_data = (_ClutData *)cbp;
    if (palette >= clut_data->size) palette = 0;
    if (clut_data->offset_to_data == 0) return;
    d3dSetTexture(d3d_device, stage, pcFileTextureGet((pcFileTexture *)((char *)clut_data + clut_data->offset_to_data) + palette));
}

/* the manager's entry for the picture; a new one if it has none. It still lays out the PS2's video memory, which the PC never fills. */
// PC 0x0042adb0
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

// PC 0x0042ae20
void pcTexGetSize(sgTexData *tex_data_addr, int *w, int *h)
{
    _TextureData *tex_data = (_TextureData *)tex_data_addr;
    *w = tex_data->w;
    *h = tex_data->h;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
