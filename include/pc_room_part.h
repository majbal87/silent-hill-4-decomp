/* pcFileRoomPartGetBuffers (0x424410): makes a part's Direct3D buffers if they are not there yet and gives them out.
   Two files have this function, preload.c and sg_emrender_vu1.c: both call it in the same special way (`part` in a register), as the compiler
   does only for a function it sees; the linker merged the two copies and kept the second.
   Included in the middle of those files, not at the top: in the game the function stands between UpdateLightVU and SendPartsVU1_Default.
   Whether the developers did the same or had the text twice cannot be seen. */
#ifndef PC_ROOM_PART_H
#define PC_ROOM_PART_H
#include "pc_preload.h"

static __forceinline void pcFileRoomPartGetIndexBuffer(pcFileRoomPart *part, IDirect3DIndexBuffer8 **ib, int *n_indices)
{
    PC_FILE_MAKE_INDEX_BUFFER(*ib, &part->index, part->n_indices, part->index_offset)
    *n_indices = part->n_indices;
}

static __forceinline void pcFileRoomPartGetVertexBuffer(pcFileRoomPart *part, IDirect3DVertexBuffer8 **vb, int *n_vertices)
{
    PC_FILE_MAKE_VERTEX_BUFFER(*vb, &part->vertex, part->vertex_size, part->n_vertices, part->vertex_offset)
    *n_vertices = part->n_vertices;
}

static __forceinline void pcFileRoomPartGetVertexBuffer2(pcFileRoomPart *part, IDirect3DVertexBuffer8 **vb2)
{
    if (part->vertex2_offset) {
        PC_FILE_MAKE_VERTEX_BUFFER(*vb2, &part->vertex2, part->vertex2_size, part->n_vertices, part->vertex2_offset)
    } else {
        *vb2 = NULL;
    }
}
static void pcFileRoomPartGetBuffers(pcFileRoomPart *part, IDirect3DVertexBuffer8 **vb, IDirect3DVertexBuffer8 **vb2, IDirect3DIndexBuffer8 **ib,
    int *n_vertices, int *n_indices)
{
    pcFileRoomPartGetIndexBuffer(part, ib, n_indices);
    pcFileRoomPartGetVertexBuffer(part, vb, n_vertices);
    pcFileRoomPartGetVertexBuffer2(part, vb2);
}
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
