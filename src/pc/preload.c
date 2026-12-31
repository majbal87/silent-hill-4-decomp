/* pc/preload.c: makes the Direct3D textures and buffers of a stage or a scene as soon as its files have been read, not only when something is drawn
   for the first time.

   pcGameFilePreloadStage and pcGameFilePreloadScene (game_fileread.c) call preloadFile for each file. It goes through the parts of the file and does
   three kinds: textures, models of rooms, and models of characters and things. The data stand in the file as Direct3D wants them; the address of
   what is made is written into the file's data in memory (pc_preload.h), and whoever draws finds it there or makes it himself. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "sg_renderer.h"
#include "pc_preload.h"
#include "sys_storage.h"
#include "sg_emrender.h"           /* SG_EM_MODEL_TYPE_ID */
#include "sg_animedata.h"          /* SG_ANM_... */
#include "sf_collision.h"          /* SF_MAPHIT_ID */

/* Tells by its first words what a part of a file is. A file with textures has no such mark: it is known by the numbers of its textures and of its
   color tables, which are equal (or there is no table), and the three empty words behind them. */
// PC 0x00417840
pcFileKind preloadKind(void *data)
{
    u32 *id = data;
    u16 *half = data;
    char *text = data;

    if (*id == SG_ANM_DATA) return DATA_ANIME;
    if (*id == SG_ANM_BONE_CONNECTS) return DATA_BONE_CONNECTS;
    if (*id == SG_ANM_KEY_FRAMES) return DATA_KEY_FRAMES;
    if (half[0] == SF_MAPHIT_ID) return DATA_MAPHIT;
    if (*id == SG_EM_MODEL_TYPE_ID) return DATA_ROOM_MODEL;
    if (*id == SG_TE_MODEL_ID) return DATA_MODEL;
    if (*id == SG_SV_MODEL_TYPE_ID) return DATA_SHADOW_MODEL;
    if (text[0] == 'S' && text[1] == 'L' && text[2] == 'G' && text[3] == 'T') return DATA_LIGHTS;
    if (id[1] == 0 && id[2] == 0 && id[3] == 0 && half[0] != 0 && (half[0] == half[1] || half[1] == 0)) return DATA_TEXTURES;
    return DATA_UNKNOWN;
}

/* the same as pcFileTextureGet in sg_texarc.c */
static __forceinline void makeTexture(pcFileTexture *t)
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
}

/* The textures of a file, and for each color table those that were made ready with its palettes.

   BUG (original): the offsets of the color tables stand behind those of the textures, so n_cluts + i should be n_textures + i. Without effect:
   preloadKind only lets files through in which the two numbers are equal or there is no color table. */
// PC 0x00417900
int preloadTextures(pcFileTexArc *arc)
{
    u32 i;
    u32 n_textures = arc->n_textures;
    u32 n_cluts = arc->n_cluts;

    for (i = 0; i < n_textures; i++) {
        pcFileTexBlock *block = (pcFileTexBlock *)((char *)arc + arc->offset[i]);
        if (block->textures_offset) makeTexture((pcFileTexture *)((char *)block + block->textures_offset));
    }
    for (i = 0; i < n_cluts; i++) {
        pcFileTexBlock *block = (pcFileTexBlock *)((char *)arc + arc->offset[n_cluts + i]);

        if (block->textures_offset) {
            u32 k;
            for (k = 0; k < block->n_palettes; k++)
                makeTexture((pcFileTexture *)((char *)block + block->textures_offset) + k);
        }
    }
    return 0;
}

// PC 0x00424410
static void pcFileRoomPartGetBuffers(pcFileRoomPart *part, IDirect3DVertexBuffer8 **vb, IDirect3DVertexBuffer8 **vb2, IDirect3DIndexBuffer8 **ib,
    int *n_vertices, int *n_indices);
#include "pc_room_part.h"

/* The buffers of a list of blocks, the pieces of a room's model. Makes them; the answers are not used. */
// PC 0x00417b20
void preloadDrawBlocks(pcFileDrawBlock *block)
{
    IDirect3DVertexBuffer8 *vb, *vb2;
    IDirect3DIndexBuffer8 *ib;
    int n_vertices, n_indices;

    while (block) {
        pcFileRoomPartGetBuffers((pcFileRoomPart *)((char *)block + block->parts_offset), &vb, &vb2, &ib, &n_vertices, &n_indices);
        if (!block->next_block_offset) break;
        block = (pcFileDrawBlock *)((char *)block + block->next_block_offset);
    }
}

static __inline void preloadDrawList(pcFileRoomModel *model, int offset)
{
    if (offset) {
        pcFileDrawList *list = (pcFileDrawList *)((char *)model + offset);
        if (list->n_blocks) preloadDrawBlocks((pcFileDrawBlock *)((char *)list + list->blocks_offset));
    }
}

/* Returns -1 if it is no such model, else nothing: the return is missing, and the only caller does not ask. */
// PC 0x00417b70
static int preloadRoomModel(pcFileRoomModel *model)
{
    if (model) {
        if (model->id != SG_EM_MODEL_TYPE_ID) return -1;
        preloadDrawList(model, model->list_offset[0]);
        preloadDrawList(model, model->list_offset[1]);
        preloadDrawList(model, model->list_offset[2]);
    }
}

/* a part of a character's or a thing's model */
// PC 0x00417be0
static void preloadPart(pcFilePart *part)
{
    pcFileMeshTable *table = (pcFileMeshTable *)((char *)part + part->mesh_table_offset);
    int n = table->n_meshes;
    pcFileMesh *meshes = (pcFileMesh *)((char *)table + table->meshes_offset);
    int i;

    for (i = 0; i < n; i++) {
        pcFileMeshGetIndexBuffer(&meshes[i], &meshes[i].index.ib);
        pcFileMeshGetVertexBuffer(&meshes[i], &meshes[i].vertex.vb);
    }
}

// PC 0x00417cf0
static void preloadModel(Model *model)
{
    pcFilePart *part1 = (pcFilePart *)((char *)model + model->vu1_parts_offset);
    pcFilePart *part0 = (pcFilePart *)((char *)model + model->vu0_parts_offset);
    int n_part1 = model->n_vu1_parts;
    int n_part0 = model->n_vu0_parts;
    int i;
    pcFilePart *part = part0;

    for (i = 0; i < n_part0; i++) {
        preloadPart(part);
        part = (pcFilePart *)((char *)part + part->size);
    }
    part = part1;
    for (i = 0; i < n_part1; i++) {
        preloadPart(part);
        part = (pcFilePart *)((char *)part + part->size);
    }
}

/* Does all this for the parts of a file. Such a file begins with the number of its parts and their offsets (there is room for 512; the
   most in the game's files are 173). The file's number: 0xf000f000 is in each, and bits 16 to 26, the place of a part inside the file, are taken out.
   Returns 1, or -1 if the number is none of a file or the file is not in memory. */
// PC 0x00417d40
int preloadFile(u32 id)
{
    u32 *file;
    u32 i, n;
    int offset[512];

    if ((id & 0xf000f000) == 0xf000f000) {
        file = GetBucketValue(id & 0xf800ffff);
        if (file) {
            n = file[0];
            for (i = 0; i < n; i++) offset[i] = file[1 + i];

            for (i = 0; i < n; i++) {
                void *data = (char *)file + offset[i];

                switch (preloadKind(data)) {
                case DATA_TEXTURES: preloadTextures(data); break;
                case DATA_ROOM_MODEL: preloadRoomModel(data); break;
                case DATA_MODEL: if (*(u32 *)data == SG_TE_MODEL_ID) preloadModel(data); break;
                }
            }
            return 1;
        }
    }
    return -1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
