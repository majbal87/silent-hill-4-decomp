/* sglib/renderer/EMrender/sg_emrender_vu1.c: draws the blocks of a room's model. On the PS2 this file fed vector unit 1 with packets; the PC
   keeps the order of the steps and gives the same numbers to Direct3D's vertex shaders. All three groups of a room's blocks come through here,
   the see-through ones too (sg_emrender.c). Few rooms are lit by lights at all: the game turns that on only in the forest, the building and the
   past home, and the room's model must allow it. All others have only the light in the colors of their points.

   The vertex shader's constants set here: 4 fog; 5, 6 light_color_offset and light_add_color; 7 to 10 local to screen; 11 to 14 directions of
   the lights; 15 to 18 their colors, 18 the ambient light; from 19 on three for each point light. */
#include "gamemain.h"           /* gamew, GAME_STAGE_3LDK */
#include "sg_emrender.h"
#include "sg_utility.h"
#include "sg_packet.h"
#include "pc_preload.h"
#include <d3dx8math.h>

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

// PC 0x00423fd0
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

/* the constants that are the same for the whole model */
// PC 0x00424090
static void UpdateVUEnv(void)
{
    static sgMat4 mt;                           /* ORDER: the names of the statics in this file's functions */
    static sgVec4 fog;
    sgVec4 add;

    D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)em_render_work.local_screen);
    IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 7, mt, 4);
    D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)em_render_work.normal_light_matrix);
    IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 11, mt, 4);
    IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 15, em_render_work.light_color_matrix, 4);
    IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 5, em_render_work.light_color_offset, 1);
    add[0] = em_render_work.light_add_color[0] / 255.0f;
    add[1] = em_render_work.light_add_color[1] / 255.0f;
    add[2] = em_render_work.light_add_color[2] / 255.0f;
    add[3] = em_render_work.light_add_color[3] / 255.0f;
    IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 6, add, 1);
    fog[0] = em_render_work.fog_a;
    fog[1] = em_render_work.fog_b;
    fog[2] = 0.0f;
    fog[3] = 0.0f;
    IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 4, fog, 1);
}

static __inline void UpdateTexture(sgEMDrawBlock *block) { vu1_gs_env.tex0 = sgEMRenderTextureSetup(block); }

/* The registers for one block. prim: PRIM_... (sf_2d.h). */
// PC 0x004241b0
static void UpdateGSEnv(sgEMDrawBlock *block)
{
    EMVu1GsEnv *ptr = &vu1_gs_env;
    sgEMDrawBlockParams *params = (sgEMDrawBlockParams *)((char *)block + block->params_offset);
    u32 prim = PRIM_GOURAUD;

    if (em_render_work.fog_enable) prim |= PRIM_FGE;
    if (em_render_work.gs_alpha_alter) prim |= PRIM_BLEND;
    ptr->prim = params->prim | prim;
    ptr->clamp = params->clamp;
    if (em_render_work.gs_alpha_alter == 0) ptr->alpha = params->alpha;
    else ptr->alpha = em_render_work.gs_alpha;
    ptr->tex1 = params->tex1;
    gsSetPrim(ptr->prim);
    gsSetAlpha(ptr->alpha);
    gsSetTexFunc(*(gsTex0 *)&ptr->tex0);
    gsSetClamp(ptr->clamp);
    gsSetTexFilter(ptr->tex1);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_MIPFILTER, D3DTEXF_POINT);
}

/* The lights for one block.
   BUG (original): its first way is never taken. UpdateBlockVU, called just before, has already made vu_current_block_matrix the block's own. So
   lights with a direction are not turned into the space of a block that has a matrix, and would shine on it from a wrong side. The second way, which
   the PS2's program did not have, sets the ambient light to 0. Hardly any of it can be seen: the lights that the game gives to rooms are point
   lights, and those are right (in demo 17 it is the demo's shadow light, whose kind stands in the demo's file). */
// PC 0x004242b0
static void UpdateLightVU(sgEMDrawBlock *block)
{
    sgEMRenderWork *work = &em_render_work;
    sgEMBlockLights *block_stat = &block_lighting_status;
    int matrix_index = block->matrix_index;

    float (*block_mat)[4] = em_render_work.matrices[matrix_index];
    sgMat4 block_local;
    sgMat4 mt;
    sgMat4 m;
    sgVec4 v;
    sgEMPointLight *pdata;
    int i;
    /* STAND-IN: 64 bytes that no code uses. That they were a matrix of this function is a guess; the second line only mentions it */
    static sgMat4 light_mat;
    (void)light_mat;

    if (matrix_index != vu_current_block_matrix) {
        sgMatrixMul(m, work->normal_light_matrix, block_mat);
        D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)m);
        IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 11, mt, 4);
        IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 15, work->light_color_matrix, 4);
    } else {
        v[0] = 0.0f; v[1] = 0.0f; v[2] = 0.0f; v[3] = 0.0f;
        IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 18, v, 1);
    }
    if (block_stat->n_valid_points) {
        sgMatrixInverse(block_local, block_mat);
        for (i = 0; i < block_stat->n_valid_points; i++) {
            pdata = block_stat->valid_points[i];
            IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 20 + i * 3, pdata->light_color, 1);
            IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 21 + i * 3, pdata->params, 1);
            sgMatrixRotTransVector3(v, block_local, pdata->light_pos);
            IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 19 + i * 3, v, 1);
        }
    }
}

// PC 0x00424410
static void pcFileRoomPartGetBuffers(pcFileRoomPart *part, IDirect3DVertexBuffer8 **vb, IDirect3DVertexBuffer8 **vb2, IDirect3DIndexBuffer8 **ib,
    int *n_vertices, int *n_indices);
#include "pc_room_part.h"

/* a block without lights */
// PC 0x00424580
static void SendPartsVU1_Default(sgEMDrawBlock *block)
{
    pcFileRoomPart *part = (pcFileRoomPart *)((char *)block + block->parts_offset);
    IDirect3DIndexBuffer8 *ib = 0;
    IDirect3DVertexBuffer8 *vb = 0;
    IDirect3DVertexBuffer8 *vb2;
    int n_vertices;
    int n_indices;
    int stage;
    int scene;

    pcFileRoomPartGetBuffers(part, &vb, &vb2, &ib, &n_vertices, &n_indices);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_MIPFILTER, D3DTEXF_NONE);
    if (block->backclip) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_CCW);
    else IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);
    /* PC only: in two rooms of the flat surfaces are drawn from both sides, whatever the block says */
    stage = gamew.stage;
    scene = gamew.scene;
    if (stage == GAME_STAGE_3LDK && (scene == SCENE_RL00_LIVING_ROOM || scene == SCENE_RL01_BEDROOM))
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);
    d3dSetStreamSource(d3d_device, 0, vb, VERTEX_SIZE);
    d3dSetIndices(d3d_device, ib, 0);
    shaderSetVertex(VS_ROOM_NO_LIGHT);
    IDirect3DDevice8_DrawIndexedPrimitive(d3d_device, D3DPT_TRIANGLESTRIP, 0, n_vertices, 0, n_indices - 2);
    if (block->backclip) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);
}

/* a block with lights: the shader is chosen by the kinds and number of lights and by the lighting mode (vs_room.h) */
// PC 0x004246d0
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
    if (block->backclip) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_CCW);
    else IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_MIPFILTER, D3DTEXF_NONE);
    pcFileRoomPartGetBuffers(part, &vb, &vb2, &ib, &n_vertices, &n_indices);
    d3dSetStreamSource(d3d_device, 0, vb, VERTEX_SIZE);
    d3dSetStreamSource(d3d_device, 1, vb2, VERTEX2_SIZE);
    d3dSetIndices(d3d_device, ib, 0);
    shaderSetVertex(VS_ROOM | parallels << 8 | n_points << 4 | mode);
    IDirect3DDevice8_DrawIndexedPrimitive(d3d_device, D3DPT_TRIANGLESTRIP, 0, n_vertices, 0, n_indices - 2);
    if (block->backclip) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);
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
        IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 7, mt, 4);
    }
    vu_current_block_matrix = matrix_index;
}

// PC 0x00424810
void sgEMRenderInitVU1Part(void) { InitGSEnv(); }

// PC 0x00424820
void sgEMRenderPreVU1Draw(void)
{
    UpdateVUEnv();
    vu_current_block_matrix = 0;
}

/* The block and all that hang on it. n and pc_em_block_to_skip are the PC's: see sgEMRenderDrawVU1Part. A block without a box around it is always
   drawn, and with the point lights of the block before it. */
// PC 0x00424830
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

/* ORDER: 32 bytes that nothing uses; what stood here is not known (docs/evidence.md) */
static int unused_f28f50[8] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
