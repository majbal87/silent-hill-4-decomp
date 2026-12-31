/* The heads of the buffers in the files of the rooms' models. Each vertex buffer and index buffer has a head of eight words in the file; the points
   and the indices themselves follow in the file.
   The Xbox makes no buffers. The head is the buffer: its first three words are what Direct3D takes for one (XD3DResource in xbox_d3d_sg.h), and the
   word at 1c, empty in the file, takes the address of the head itself (pcFileRoomPartGetBuffers in sg_emrender_vu1.c does both). On the PC the
   first seven words are not used, and the word at 1c takes the address of a buffer that is made when the file has been read; the structures'
   names, ours, are from there.
   Taken out, because no Xbox code uses them: the functions of preload.c and the kinds of files they know (preload.c says how that is known), and
   the PC's structures pcFileTexture, pcFileTexArc, pcFileTexBlock, pcFileMesh, pcFileMeshTable, pcFilePart, pcFileDrawBlock, pcFileDrawList and
   pcFileRoomModel. What the Xbox's files have in their place: textures xbFileTexture in sg_texarc.c, models XboxFileMesh in model3_vu1.c, rooms
   sgEMRenderModelTop, sgEMDrawGroup and sgEMDrawBlock in sg_emrender.h. */
#ifndef PC_PRELOAD_H
#define PC_PRELOAD_H
#include "sh4.h"
#include "pc_d3d.h"

typedef struct {
    int head[7];                        /* 00 0 to 2: the library's three words; the others are not used */
    IDirect3DIndexBuffer8 *ib;          /* 1c */
} pcFileIndexBuffer;                    /* 0x20 bytes */
typedef struct {
    int head[7];                        /* 00 the same */
    IDirect3DVertexBuffer8 *vb;         /* 1c */
} pcFileVertexBuffer;                   /* 0x20 bytes */

/* one part of a room's model: what sgEMDrawBlock.parts_offset leads to */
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
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
