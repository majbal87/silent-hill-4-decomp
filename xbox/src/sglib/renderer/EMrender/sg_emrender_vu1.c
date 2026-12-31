/* sglib/renderer/EMrender/sg_emrender_vu1.c: draws the blocks of a room's model. On the PS2 this file fed vector unit 1 with packets; the Xbox,
   like the PC, keeps the order of the steps and gives the same numbers to Direct3D's vertex shaders. All three groups of a room's blocks come through here,
   the see-through ones too (sg_emrender.c). Few rooms are lit by lights at all: the game turns that on only in the forest, the building and the
   past home, and the room's model must allow it. All others have only the light in the colors of their points.

   The vertex shader's constants set here, each 4 lower than on the PC: 0 fog; 1, 2 light_color_offset and light_add_color; 3 to 6 local to
   screen; 7 to 10 directions of the lights; 11 to 14 their colors, 14 the ambient light; from 15 on three for each point light. */
#include "gamemain.h"           /* gamew, GAME_STAGE_3LDK */
#include "sg_emrender.h"
#include "sg_utility.h"
#include "sg_packet.h"
#include "xbox_d3d_sg.h"
#include "pc_preload.h"
#include "sg_dma.h"

#define VERTEX_SIZE 24                        /* bytes per point: place, color, place in the texture */
#define VERTEX2_SIZE 12                       /* the second set of data for the same points, their normals; used only when lit */

/* how to draw: the PS2's packet, still filled in, then read back for Direct3D. */
typedef struct EMVu1GsEnv {
    u64 dmatag;
    u32 viftag1[2];
    u64 giftag[2];
    u64 prim;
    u64 prim_addr;
    u64 tex0;
    u64 tex0_addr;
    u64 clamp;
    u64 clamp_addr;
    u64 alpha;
    u64 alpha_addr;
    u64 tex1;
    u64 tex1_addr;
} EMVu1GsEnv;                                 /* 0x70 bytes */

static int vu_current_block_matrix;           /* the block matrix the shader has; 0 at first: matrix 0 is the unit matrix in every room's file */
static EMVu1GsEnv vu1_gs_env;
static sgEMBlockLights block_lighting_status; /* the point lights that reach the block in hand */

// XBOX 0x0002adc0 PC 0x00423fd0
static void InitGSEnv(void)
{
    static u64 material_giftag[2] = { 0x5000000000008001, 0xeeeee };
    EMVu1GsEnv *ptr = &vu1_gs_env;

    sgQzero(ptr, sizeof(*ptr));
    ptr->dmatag = 0;
    ptr->dmatag = 0x70000006;
    ptr->viftag1[0] = 0x13000000;
    ptr->viftag1[1] = 0x51000006;
    ptr->giftag[0] = material_giftag[0];
    ptr->giftag[1] = material_giftag[1];
    ptr->prim_addr = GS_PRIM;
    ptr->tex0_addr = GS_TEX0_1;
    ptr->clamp_addr = GS_CLAMP_1;
    ptr->alpha_addr = GS_ALPHA_1;
    ptr->tex1_addr = GS_TEX1_1;
    ptr->prim = 8;
}

/* The constants that are the same for the whole model. Only the Xbox: in the forest the fog's second number is made half again as large. */
// XBOX 0x0002ae80 PC 0x00424090
static void UpdateVUEnv(void)
{
    static sgMat4 mt;                           /* ORDER: the names of the statics in this file's functions */
    static sgVec4 fog;
    sgVec4 add;

    D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)em_render_work.local_screen);
    XSET_VS_CONSTANT4(3, mt);
    D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)em_render_work.normal_light_matrix);
    XSET_VS_CONSTANT4(7, mt);
    XSET_VS_CONSTANT4(11, em_render_work.light_color_matrix);
    XSET_VS_CONSTANT1(1, em_render_work.light_color_offset);
    add[0] = em_render_work.light_add_color[0] * (1.0f / 255.0f);
    add[1] = em_render_work.light_add_color[1] * (1.0f / 255.0f);
    add[2] = em_render_work.light_add_color[2] * (1.0f / 255.0f);
    add[3] = em_render_work.light_add_color[3] * (1.0f / 255.0f);
    XSET_VS_CONSTANT1(2, add);
    fog[0] = em_render_work.fog_a;
    fog[1] = em_render_work.fog_b;
    fog[2] = 0.0f;
    fog[3] = 0.0f;
    if (gamew.stage == GAME_STAGE_FOREST) fog[1] *= 1.5f;
    XSET_VS_CONSTANT1(0, fog);
}

static __inline void UpdateTexture(sgEMDrawBlock *block) { vu1_gs_env.tex0 = sgEMRenderTextureSetup(block); }

/* The registers for one block. prim: PRIM_... (sf_2d.h). The Xbox still builds the PS2's packet in the buffer
   of vector unit 1 (sgDmaSend is empty) and sets Direct3D's states from that copy; the PC writes into vu1_gs_env itself. */
// XBOX 0x0002afa0 PC 0x004241b0
static void UpdateGSEnv(sgEMDrawBlock *block)
{
    EMVu1GsEnv *ptr;
    sgEMDrawBlockParams *params = (sgEMDrawBlockParams *)((char *)block + block->params_offset);
    u32 prim = PRIM_GOURAUD;

    if (em_render_work.fog_enable) prim |= PRIM_FGE;
    if (em_render_work.gs_alpha_alter) prim |= PRIM_BLEND;
    ptr = (EMVu1GsEnv *)sgDmaBufferGet(SG_DMA_VIF1);
    *ptr = vu1_gs_env;
    ptr->prim = params->prim | prim;
    ptr->clamp = params->clamp;
    if (em_render_work.gs_alpha_alter == 0) ptr->alpha = params->alpha;
    else ptr->alpha = em_render_work.gs_alpha;
    ptr->tex1 = params->tex1;
    sgDmaSend(SG_DMA_VIF1, ptr);
    sgDmaBufferFix(SG_DMA_VIF1, ptr, sizeof(*ptr));
    gsSetPrim(ptr->prim);
    gsSetAlpha(ptr->alpha);
    gsSetTexFunc(*(gsTex0 *)&ptr->tex0);
    gsSetClamp(ptr->clamp);
    gsSetTexFilter(ptr->tex1);
}

/* The lights for one block.
   BUG (original): its first way is never taken. UpdateBlockVU, called just before, has already made vu_current_block_matrix the block's own. So
   lights with a direction are not turned into the space of a block that has a matrix, and would shine on it from a wrong side. The second way, which
   the PS2's program did not have, sets the ambient light to 0. Hardly any of it can be seen: the lights that the game gives to rooms are point
   lights, and those are right (in demo 17 it is the demo's shadow light, whose kind stands in the demo's file). */
// XBOX 0x0002b0a0 PC 0x004242b0
static void UpdateLightVU(sgEMDrawBlock *block)
{
    sgEMRenderWork *work = &em_render_work;
    sgEMBlockLights *block_stat = &block_lighting_status;
    int matrix_index = block->matrix_index;

    float (*block_mat)[4] = em_render_work.matrices[matrix_index];
    sgMat4 block_local;
    sgMat4 mt;
    sgMat4 m;
    struct { sgVec4 light_pos, light_color, params; } light;    /* MATCH: only the Xbox: color and fading of a point light are copied here (two
                                                 calls of the copy function) and never read; the place is not even written. That the three are one
                                                 structure, as in sgEMPointLight, is a guess: the stack has 16 unused bytes before the two */
    sgVec4 v;
    sgEMPointLight *pdata;
    int i;
    /* STAND-IN: 64 bytes that no code uses. That they were a matrix of this function is a guess; the second line only mentions it */
    static sgMat4 light_mat;
    (void)light_mat;

    if (matrix_index != vu_current_block_matrix) {
        sgMatrixMul(m, work->normal_light_matrix, block_mat);
        D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)m);
        XSET_VS_CONSTANT4(7, mt);
        XSET_VS_CONSTANT4(11, work->light_color_matrix);
    } else {
        v[0] = 0.0f; v[1] = 0.0f; v[2] = 0.0f; v[3] = 0.0f;
        XSET_VS_CONSTANT1(14, v);
    }
    if (block_stat->n_valid_points) {
        sgMatrixInverse(block_local, block_mat);
        for (i = 0; i < block_stat->n_valid_points; i++) {
            pdata = block_stat->valid_points[i];
            sgVectorCopy(light.light_color, pdata->light_color);
            XSET_VS_CONSTANT1(16 + i * 3, pdata->light_color);
            sgVectorCopy(light.params, pdata->params);
            XSET_VS_CONSTANT1(17 + i * 3, pdata->params);
            sgMatrixRotTransVector3(v, block_local, pdata->light_pos);
            XSET_VS_CONSTANT1(15 + i * 3, v);
        }
    }
}

/* A buffer of a room's part as the Xbox's library wants it: the three words at the buffer's head in the file, which the caller then points at the data
   that follow in the file. `field` is the pointer in the head, `Header` the library's function for this kind of buffer. Done once for each buffer; the
   second branch can only be taken if the pointer was set to something else, which nothing does. Gives the address of the pointer.
   MATCH: three ways out that each give the address. Only when it is set in each branch does the compiler keep it in a register, as the program does
   (xbox/README.md, "Registers"). A variable that is set in each branch and given back at the end does the same; a single `return` behind the
   branches does not. The PC too has a small function for each of the three buffers (pc_room_part.h). Macro and functions are named by us. */
#define XBOX_FILE_BUFFER(buffer, field, type, Header) \
    if (buffer.field == NULL) { \
        buffer.field = (type *)&buffer; \
        memset(&buffer, 0, sizeof(XD3DResource)); \
        Header(0, 0, 0, 0, buffer.field, 0); \
        return &buffer.field; \
    } \
    if (buffer.field != (type *)&buffer) { \
        buffer.field = (type *)&buffer; \
        return &buffer.field; \
    } \
    return &buffer.field;

static __inline IDirect3DIndexBuffer8 **pcFileRoomPartIndex(pcFileRoomPart *part)
{
    XBOX_FILE_BUFFER(part->index, ib, IDirect3DIndexBuffer8, XGSetIndexBufferHeader)
}

static __inline IDirect3DVertexBuffer8 **pcFileRoomPartVertex(pcFileRoomPart *part)
{
    XBOX_FILE_BUFFER(part->vertex, vb, IDirect3DVertexBuffer8, XGSetVertexBufferHeader)
}

static __inline IDirect3DVertexBuffer8 **pcFileRoomPartVertex2(pcFileRoomPart *part)
{
    XBOX_FILE_BUFFER(part->vertex2, vb, IDirect3DVertexBuffer8, XGSetVertexBufferHeader)
}

/* Makes a part's buffers ready for the library and gives them out. The PC's function of this name (pc_room_part.h) creates Direct3D buffers and
   copies the file's data into them; here the buffers are the file's own heads. */
// XBOX 0x0002b1f0 PC 0x00424410
static void pcFileRoomPartGetBuffers(pcFileRoomPart *part, IDirect3DVertexBuffer8 **vb, IDirect3DVertexBuffer8 **vb2, IDirect3DIndexBuffer8 **ib,
    int *n_vertices, int *n_indices)
{
    IDirect3DIndexBuffer8 **index;
    IDirect3DVertexBuffer8 **vertex;

    index = pcFileRoomPartIndex(part);
    XD3D_RESOURCE(*index)->contents = (DWORD)((char *)&part->index + part->index_offset);
    *n_vertices = part->n_vertices;
    vertex = pcFileRoomPartVertex(part);
    XD3D_RESOURCE(*vertex)->contents = (DWORD)((char *)&part->vertex + part->vertex_offset);
    XD3D_RESOURCE(*vertex)->contents &= 0x7fffffff;
    if (part->vertex2_offset) {
        vertex = pcFileRoomPartVertex2(part);
        XD3D_RESOURCE(*vertex)->contents = (DWORD)((char *)&part->vertex2 + part->vertex2_offset);
        XD3D_RESOURCE(*vertex)->contents &= 0x7fffffff;
        *vb2 = (IDirect3DVertexBuffer8 *)&part->vertex2;
    } else {
        *vb2 = NULL;
    }
    *ib = (IDirect3DIndexBuffer8 *)&part->index;
    *n_indices = part->n_indices;
    *vb = (IDirect3DVertexBuffer8 *)&part->vertex;
}

/* A block without lights. Unlike the PC it is always drawn from both sides, whatever the block's backclip says. */
// XBOX 0x0002b2f0 PC 0x00424580
static void SendPartsVU1_Default(sgEMDrawBlock *block)
{
    pcFileRoomPart *part = (pcFileRoomPart *)((char *)block + block->parts_offset);
    IDirect3DIndexBuffer8 *ib = 0;
    IDirect3DVertexBuffer8 *vb = 0;
    IDirect3DVertexBuffer8 *vb2;
    int n_vertices;
    int n_indices;

    pcFileRoomPartGetBuffers(part, &vb, &vb2, &ib, &n_vertices, &n_indices);
    XSET_TSS(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    XSET_TSS(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    XSET_RS(D3DRS_CULLMODE, XD3DCULL_NONE);
    D3DDevice_SetStreamSource(0, vb, VERTEX_SIZE);
    D3DDevice_SetIndices(ib, 0);
    shaderSetVertex(VS_ROOM_NO_LIGHT);
    D3DDevice_DrawIndexedVertices(XD3DPT_TRIANGLESTRIP, n_indices, D3D__IndexData);
}

/* a block with lights: the shader is chosen by the kinds and number of lights and by the lighting mode (vs_room.h) */
// XBOX 0x0002b390 PC 0x004246d0
static void SendPartsVU1_Arrange(sgEMDrawBlock *block)
{
    pcFileRoomPart *part = (pcFileRoomPart *)((char *)block + block->parts_offset);
    IDirect3DVertexBuffer8 *vb;
    IDirect3DVertexBuffer8 *vb2;
    IDirect3DIndexBuffer8 *ib;
    int n_vertices;
    int n_indices;
    int parallels;                            /* 3 if there is an ambient light or one with a direction, else 0 */
    int n_points;
    int mode;                                 /* 0 to 5: sgEMLightingMode from SG_EM_LIGHTING_MUL on, each without and with
                                                 light_alpha_enable, which nobody ever sets */

    UpdateLightVU(block);
    parallels = em_render_work.light_matrix_enable ? 3 : 0;
    n_points = block_lighting_status.n_valid_points;
    if (em_render_work.light_alpha_enable) mode = em_render_work.light_mode * 2 - 1;
    else mode = em_render_work.light_mode * 2 - 2;
    if (block->backclip) XSET_RS(D3DRS_CULLMODE, XD3DCULL_CCW);
    else XSET_RS(D3DRS_CULLMODE, XD3DCULL_NONE);
    pcFileRoomPartGetBuffers(part, &vb, &vb2, &ib, &n_vertices, &n_indices);
    D3DDevice_SetStreamSource(0, vb, VERTEX_SIZE);
    D3DDevice_SetStreamSource(1, vb2, VERTEX2_SIZE);
    D3DDevice_SetIndices(ib, 0);
    shaderSetVertex(VS_ROOM | parallels << 8 | n_points << 4 | mode);
    D3DDevice_DrawIndexedVertices(XD3DPT_TRIANGLESTRIP, n_indices, D3D__IndexData);
    if (block->backclip) XSET_RS(D3DRS_CULLMODE, XD3DCULL_NONE);
}

/* the block's place in the model */
static __inline void UpdateBlockVU(sgEMDrawBlock *block)
{
    static sgMat4 block_local_screen;
    static sgMat4 mt;
    int matrix_index = block->matrix_index;

    if (matrix_index != vu_current_block_matrix) {
        sgMatrixMul(block_local_screen, em_render_work.local_screen, em_render_work.matrices[matrix_index]);
        D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)block_local_screen);
        XSET_VS_CONSTANT4(3, mt);
    }
    vu_current_block_matrix = matrix_index;
}

// XBOX 0x0002b480 PC 0x00424810
void sgEMRenderInitVU1Part(void) { InitGSEnv(); }

// XBOX 0x0002b490 PC 0x00424820
void sgEMRenderPreVU1Draw(void)
{
    UpdateVUEnv();
    vu_current_block_matrix = 0;
}

/* The block and all that hang on it. For n and pc_em_block_to_skip see sgEMRenderDrawVU1Part. A block without a box around it is always
   drawn, and with the point lights of the block before it. */
// XBOX 0x0002b4a0 PC 0x00424830
void sgEMRenderBlockVU1Draw(sgEMDrawBlock *block_)
{
    sgEMDrawBlock *block = block_;
    sgEMDrawBlockBBox *bbox;
    int n = 0;

    while (block) {
        n++;
        if ((n == 4 && pc_em_block_to_skip == EM_SKIP_4TH) || (n == 17 && pc_em_block_to_skip == EM_SKIP_17TH)) goto next;
        if (block->bounding_box_offset) {
            bbox = (sgEMDrawBlockBBox *)((char *)block + block->bounding_box_offset);
            if (sgEMRenderViewClipAABB(bbox->bmin, bbox->bmax)) goto next;
            sgEMRenderCheckValidPointLight(&block_lighting_status, bbox);
        }

        UpdateTexture(block);
        UpdateGSEnv(block);
        UpdateBlockVU(block);
        if (em_render_work.light_mode == SG_EM_LIGHTING_OFF) SendPartsVU1_Default(block);
        else SendPartsVU1_Arrange(block);

next:
        if (block->next_block_offset == 0) break;
        block = (sgEMDrawBlock *)((char *)block + block->next_block_offset);
    }
}

/* ORDER: 32 bytes that nothing uses; what stood here is not known (docs/evidence.md). The name is their address on the PC; here it is 0xb667d0 */
static int unused_f28f50[8] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
