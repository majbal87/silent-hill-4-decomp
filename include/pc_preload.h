/* What the PC version added to the game's data files for Direct3D: textures and buffers as Direct3D wants them, beside the PS2's data.
   Each texture, vertex buffer and index buffer has a head in the file. Its word at 1c is empty there and takes the address of the Direct3D object once
   there is one. Two ways lead to that: preload.c (0x417840 to 0x417dea) makes the objects as soon as a file has been read, and whoever draws makes
   what is still missing: sg_texarc.c the textures, model3_vu1.c and sg_emrender_vu1.c the buffers, with what stands at the end of this header. */
#ifndef PC_PRELOAD_H
#define PC_PRELOAD_H
#include "sh4.h"
#include "pc_d3d.h"

/* ---------------------------------------------------------------- textures and buffers */
typedef struct {
    int head[7];                        /* 00 not used here */
    IDirect3DTexture8 *tex;             /* 1c */
    int w, h;                           /* 20 */
    D3DFORMAT format;                   /* 28 */
    int n_levels;                       /* 2c */
    int level_size[8];                  /* 30 in bytes */
    int level_offset[8];                /* 50 from the start of this structure */
} pcFileTexture;                        /* 0x70 bytes */
typedef struct {
    int head[7];                        /* 00 */
    IDirect3DIndexBuffer8 *ib;          /* 1c */
} pcFileIndexBuffer;                    /* 0x20 bytes */
typedef struct {
    int head[7];                        /* 00 */
    IDirect3DVertexBuffer8 *vb;         /* 1c */
} pcFileVertexBuffer;                   /* 0x20 bytes */

/* A file with textures (DATA_TEXTURES): two lists of offsets, textures first, then color tables. On the PC each color table brings ready-made
   textures of its own. */
typedef struct {
    short n_textures;                   /* 00 */
    short n_cluts;                      /* 02 */
    int zero[3];                        /* 04 */
    int offset[1];                      /* 10 from the start of this structure; as many as there are textures and color tables */
} pcFileTexArc;
typedef struct {
    int unknown_00;                     /* 00 */
    int n_palettes;                     /* 04 color tables only: how many textures, one for each palette */
    int unknown_08;                     /* 08 */
    int textures_offset;                /* 0c from here; 0: none */
} pcFileTexBlock;

/* ---------------------------------------------------------------- models of characters and things (DATA_MODEL)
   One mesh, a piece of a part that is drawn in one go: */
typedef struct {
    pcFileIndexBuffer index;            /* 00 */
    pcFileVertexBuffer vertex;          /* 20 */
    int n_indices;                      /* 40 */
    int n_vertices;                     /* 44 */
    int vertex_size;                    /* 48 0x40 bytes */
    int n_bones;                        /* 4c how many a point hangs on: 1 to 4 */
    int index_offset;                   /* 50 from `index` */
    int vertex_offset;                  /* 54 from `vertex` */
    int bones_offset;                   /* 58 from `index`: PC_FILE_MESH_BONES numbers of the part's matrices; -1: none */
} pcFileMesh;                           /* 0x5c bytes */
#define PC_FILE_MESH_BONES 20
typedef struct {
    int n_meshes;                       /* 0 */
    int unknown_4;                      /* 4 */
    int meshes_offset;                  /* 8 from here */
} pcFileMeshTable;
typedef struct {                        /* a part as Model.vu1_parts_offset and Model.vu0_parts_offset lead to it */
    int size;                           /* 0 to the next one */
    int unknown_4;                      /* 4 */
    int mesh_table_offset;              /* 8 from here */
} pcFilePart;

/* ---------------------------------------------------------------- models of rooms (DATA_ROOM_MODEL)
   One part: */
typedef struct {
    pcFileIndexBuffer index;            /* 00 */
    int n_indices;                      /* 20 */
    int n_vertices;                     /* 24 */
    pcFileVertexBuffer vertex;          /* 28 */
    pcFileVertexBuffer vertex2;         /* 48 the normals of the same points; only blocks with lights use them */
    int vertex_size;                    /* 68 */
    int vertex2_size;                   /* 6c */
    int unknown_70;                     /* 70 */
    int index_offset;                   /* 74 from `index` */
    int vertex_offset;                  /* 78 from `vertex` */
    int vertex2_offset;                 /* 7c from `vertex2`; 0: none */
} pcFileRoomPart;

/* The whole model: three lists of blocks. sg_emrender.h has the same structures in full: sgEMDrawBlock, sgEMDrawGroup, sgEMRenderModelTop. */
typedef struct {
    int next_block_offset;              /* 0 from here; 0: the last one */
    int params_offset;                  /* 4 */
    int parts_offset;                   /* 8 */
} pcFileDrawBlock;
typedef struct {
    int n_blocks;                       /* 0 only asked whether it is 0 */
    int blocks_offset;                  /* 4 to the first block, from here */
} pcFileDrawList;
typedef struct {
    u32 id;                             /* 00 SG_EM_MODEL_TYPE_ID */
    int unknown_04;                     /* 04 */
    int list_offset[3];                 /* 08 */
} pcFileRoomModel;

/* ---------------------------------------------------------------- preload.c */
typedef enum {                          /* what a part of a data file is */
    DATA_UNKNOWN, DATA_TEXTURES, DATA_ANIME, DATA_BONE_CONNECTS, DATA_KEY_FRAMES, DATA_MAPHIT, DATA_ROOM_MODEL, DATA_MODEL, DATA_SHADOW_MODEL,
    DATA_LIGHTS
} pcFileKind;

pcFileKind preloadKind(void *data);     /* 0x417840 */
int preloadFile(u32 id);                /* 0x417d40 1: done, also if there was nothing to do; -1: id is no file's number, or the file is not in memory */

void memCopyFast(void *to, void *from, int n_bytes);    /* 0x404a00, mem_copy.c */

/* ---------------------------------------------------------------- for those who draw
   Make the Direct3D object if it is not there yet, and give it to `out`. Macros, not functions: the matching code reads the sizes only when
   they are needed. */
#define PC_FILE_MAKE_INDEX_BUFFER(out, b, n_indices, offset) \
    if (!d3dExists((b)->ib)) { \
        BYTE *to; \
        cacheCreateIndexBuffer(d3d_device, (n_indices) * 2, 0, D3DFMT_INDEX16, D3DPOOL_MANAGED, &(b)->ib, 0); \
        d3dBufferLock((IDirect3DVertexBuffer8 *)(b)->ib, 0, 0, &to, D3DLOCK_NOSYSLOCK); \
        memCopyFast(to, (char *)(b) + (offset), (n_indices) * 2); \
        d3dBufferUnlock((IDirect3DVertexBuffer8 *)(b)->ib); \
    } \
    out = (b)->ib;
#define PC_FILE_MAKE_VERTEX_BUFFER(out, b, vertex_size, n_vertices, offset) \
    if (!d3dExists((b)->vb)) \
        pcFileFillVertexBuffer(&(b)->vb, (vertex_size) * (n_vertices), (char *)(b) + (offset)); \
    out = (b)->vb;

static __forceinline void pcFileFillVertexBuffer(IDirect3DVertexBuffer8 **vb, int size, void *data)
{
    BYTE *to;
    cacheCreateVertexBuffer(d3d_device, size, 0, 0, D3DPOOL_MANAGED, vb, 0);
    d3dBufferLock(*vb, 0, 0, &to, D3DLOCK_NOSYSLOCK);
    memCopyFast(to, data, size);
    d3dBufferUnlock(*vb);
}

static __forceinline void pcFileMeshGetIndexBuffer(pcFileMesh *mesh, IDirect3DIndexBuffer8 **ib)
{
    PC_FILE_MAKE_INDEX_BUFFER(*ib, &mesh->index, mesh->n_indices, mesh->index_offset)
}

static __forceinline void pcFileMeshGetVertexBuffer(pcFileMesh *mesh, IDirect3DVertexBuffer8 **vb)
{
    PC_FILE_MAKE_VERTEX_BUFFER(*vb, &mesh->vertex, mesh->n_vertices, mesh->vertex_size, mesh->vertex_offset)
}
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
