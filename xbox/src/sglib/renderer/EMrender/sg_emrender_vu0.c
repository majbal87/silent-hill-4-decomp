/* sglib/renderer/EMrender/sg_emrender_vu0.c: the see-through blocks as the PS2 drew them: vector unit 0 calculated the points, each triangle
   became a packet of its own, and the packets were sorted by depth.

   Here, as on the PC, this is a leftover that cannot work. sgDmaSend is empty, so no vector unit answers. A block's parts are Direct3D's data
   (pcFileRoomPart), with a 0 where sgEMDrawPart has nloop, so there is nothing to draw. And the list for the sorting is never set up
   (sg_emrender_ot.c): sgEMRenderBlockVU0SortDraw would write to address 0 at its first sgSotReset, and the game would crash.

   It does not come to that. Only sgEMRenderDraw calls this file, for a model that has see-through blocks, and in the game's data only the files of
   whole rooms have such blocks (40 of them, and em_test.bin; counted in the Xbox's files, the PC's are the same). The rooms' go
   through sgEMRenderDrawVU0Part, which draws them with sg_emrender_vu1.c. */
#include "sg_emrender.h"
#include "sys_apps.h"       /* sg_sot.h: sgSot */
#include "sg_dma.h"
#include "sg_utility.h"
#include "sg_packet.h"
#include "ps2_sys.h"
#include <stdio.h>

/* a 128-bit word of the PS2 */
typedef union Q128 {
    u64 ul[2];
    int si[4];
    u32 ui[4];
    float f[4];
} Q128;

/* packet: how to draw. Each value is followed by the number of the register it is for. */
typedef struct EMVu0GsEnv {
    u64 dmatag;
    u64 viftag1;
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
} EMVu0GsEnv;                                 /* 0x70 bytes */
/* packet: the matrices, the fog and the colors for the vector unit */
typedef struct EMVu0VuEnv {
    u64 dmatag;
    u64 viftag1;
    sgMat4 local_projection;
    sgMat4 local_screen;
    sgMat4 normal_light_matrix;
    sgMat4 light_color_matrix;
    sgVec4 light_color_offset;
    sgVec4 light_add_color;
    u64 viftag2;
    int pad_A;
    int pad_B;
    float fog_b;
    float fog_a;
    float xyzw1[4];
    u32 viftag3;
    union { int si; float f; } strow[4];
    int pad[3];
} EMVu0VuEnv;                                 /* 0x178 bytes */
/* a point light as the vector unit wants it */
typedef struct EMVuPointLight { sgVec4 light_pos, light_color, params; } EMVuPointLight;
/* a strip of triangles as it lay in the PS2's files */
typedef struct sgEMDrawPart {
    u64 dma_tag;
    int vif_command[2];
    int nloop;
    int eop;
    int size;
    int pad[1];
    int data[1];
} sgEMDrawPart;
/* a calculated point: place in the texture (and 1 / depth), color, place on the screen */
typedef struct EMVuVertex { Q128 stq, rgba, xyzf; } EMVuVertex;
typedef struct TrianglePacket {
    Q128 giftag;
    Q128 tex0;
    Q128 tex1;
    Q128 alpha;
    Q128 clamp;
    Q128 stq0, rgba0, xyzf0;
    Q128 stq1, rgba1, xyzf1;
    Q128 stq2, rgba2, xyzf2;
} TrianglePacket;                             /* 0xe0 bytes */

static int vu_current_block_matrix;           /* the block matrix the vector unit has; 0 at first, so block matrix 0 counts as sent */
static int vu0_current_backclip;
static sgEMBlockLights block_lighting_status; /* the point lights that reach the block in hand */
static EMVu0GsEnv vu0_gs_env;
static EMVu0VuEnv vu0_vu_env;
/* The vector unit's programs on the PS2; nothing is in them here. The numbers that VIF_MSCAL gets below, and those in exec_table, are the places
   in these programs where a step begins. */
char sg_emrender_vu0_load[32] = { 0 };
char sg_emrender_vu0_light_load[32] = { 0 };

/* The PS2's commands: a DMA tag says what to send next (`qwc` words of 16 bytes, from `addr`), a VIF code tells the vector unit's input what
   to do with it. */
#define DMA_CNT 0x10000000
#define DMA_REF 0x30000000
#define DMA_CALL 0x50000000
#define DMA_END 0x70000000
#define DMA_TAG(id, qwc, addr) (((u64)((u32)(addr) & 0x8fffffff) << 32) | (u64)((id) | (qwc)))
#define VIF_STCYCL 0x01000101
#define VIF_UNPACK(addr, n) (0x6c000000 | ((n) << 16) | (addr))       /* put n vectors into the unit's memory */
#define VIF_MSCAL(addr) (0x14000000 | (addr))                 /* start the program at addr */
#define VIF_ITOP(n) (0x04000000 | (n))
#define PACKET_ADD4(a, b, c, d) { u32 *p = (u32 *)sg_packet_cur; sg_packet_cur += 2; *p++ = (a); *p++ = (b); *p++ = (c); *p = (d); }

/* Called by nobody. That it stood here shows its table, which is in the program (docs/evidence.md). */
static void InitGSEnv(void)
{
    static u64 material_giftag[2] = { 0x5000000000008001, 0xeeeee };
    EMVu0GsEnv *ptr = &vu0_gs_env;

    sgQzero(ptr, sizeof(*ptr));
    ptr->dmatag = DMA_END | 6;
    ptr->viftag1 = ((u64)VIF_UNPACK(0, 6) << 32) | VIF_STCYCL;
    ptr->giftag[0] = material_giftag[0];
    ptr->giftag[1] = material_giftag[1];
    ptr->prim_addr = GS_PRIM;
    ptr->tex0_addr = GS_TEX0_1;
    ptr->clamp_addr = GS_CLAMP_1;
    ptr->alpha_addr = GS_ALPHA_1;
    ptr->tex1_addr = GS_TEX1_1;
    ptr->prim = 8;
}

/* the start of a triangle's packet: how to draw it. The points follow. */
// XBOX 0x0002a300 PC 0x00423480
static void TrianglePacketConstruct(TrianglePacket *pk)
{
    pk->giftag.ul[0] = (u64)1 | ((u64)1 << 15) | ((u64)1 << 46) | ((u64)(int)vu0_gs_env.prim << 47) | ((u64)0 << 58) | ((u64)13 << 60);
    pk->giftag.ul[1] = ((u64)0x41241 << 32) | 0x2412eeee;
    pk->tex0.ul[1] = GS_TEX0_1;
    pk->tex0.ul[0] = vu0_gs_env.tex0;
    pk->tex1.ul[1] = GS_TEX1_1;
    pk->tex1.ul[0] = vu0_gs_env.tex1;
    pk->clamp.ul[1] = GS_CLAMP_1;
    pk->clamp.ul[0] = vu0_gs_env.clamp;
    pk->alpha.ul[1] = GS_ALPHA_1;
    pk->alpha.ul[0] = vu0_gs_env.alpha;
}

// XBOX 0x0002a3a0 PC 0x00423520
static void LoadMicroProgram(void)
{
    void *pk = sgDmaBufferGet(SG_DMA_VIF0);

    sgVu0VoidMicroCode();
    sgPacketStart(pk);
    sgPacketDmaTagOpen(DMA_TAG(DMA_CALL, 0, sg_emrender_vu0_load));
    sgPacketDmaTagOpen(DMA_TAG(DMA_END, 0, 0));
    sgPacketDmaTagSetVifCode(VIF_ITOP(0), VIF_MSCAL(2));
    VU0_MemAccessWait();
    sgDmaSend(SG_DMA_VIF0, pk);
    sgDmaBufferFix(SG_DMA_VIF0, pk, sgPacketSize() << 4);
    VU0_MemAccessWait();
}

// XBOX 0x0002a410 PC 0x00423590
static void UpdateVUEnv(void)
{
    EMVu0VuEnv *ptr = &vu0_vu_env;

    sgMatrixCopy(ptr->local_projection, em_render_work.local_projection);
    sgMatrixCopy(ptr->local_screen, em_render_work.local_screen);
    sgMatrixCopy(ptr->normal_light_matrix, em_render_work.normal_light_matrix);
    sgMatrixCopy(ptr->light_color_matrix, em_render_work.light_color_matrix);
    sgVectorCopy(ptr->light_color_offset, em_render_work.light_color_offset);
    sgVectorCopy(ptr->light_add_color, em_render_work.light_add_color);
    ptr->fog_a = em_render_work.fog_a;
    ptr->fog_b = em_render_work.fog_b;
    if (em_render_work.data_version < 3) {
        ptr->strow[0].f = 1.0f;
        ptr->strow[1].f = 1.0f;
        ptr->strow[2].f = 1.0f;
        ptr->strow[3].f = 1.0f;
    } else {
        ptr->strow[0].si = 0x1000;
        ptr->strow[1].si = 0x1000;
        ptr->strow[2].si = 0x1000;
        ptr->strow[3].si = 0x1000;
    }
    sgDmaSend(SG_DMA_VIF0, &vu0_vu_env);
}

static __inline void UpdateTexture(sgEMDrawBlock *block) { vu0_gs_env.tex0 = sgEMRenderTextureSetup(block); }

/* the registers for one block. prim: PRIM_... (sf_2d.h) */
// XBOX 0x0002a500 PC 0x004236b0
static void UpdateGSEnv(sgEMDrawBlock *block)
{
    EMVu0GsEnv *ptr = &vu0_gs_env;
    sgEMDrawBlockParams *params = (sgEMDrawBlockParams *)((char *)block + block->params_offset);
    u32 prim = PRIM_GOURAUD;

    prim |= PRIM_BLEND;
    if (em_render_work.fog_enable) prim |= PRIM_FGE;
    ptr->prim = params->prim | prim;
    ptr->clamp = params->clamp;
    if (em_render_work.gs_alpha_alter == 0) ptr->alpha = params->alpha;
    else ptr->alpha = em_render_work.gs_alpha;
    ptr->tex1 = params->tex1;
}

/* the lights for one block, turned into its own space */
// XBOX 0x0002a590 PC 0x00423740
static void UpdateLightVU(sgEMDrawBlock *block)
{
    sgEMRenderWork *work = &em_render_work;
    sgEMBlockLights *block_stat = &block_lighting_status;
    int matrix_index = block->matrix_index;

    float (*block_mat)[4] = em_render_work.matrices[matrix_index];
    sgMat4 block_local;
    float (*mat)[4];
    EMVuPointLight *vu_pdata;
    sgEMPointLight *pdata;
    int qwc;
    int i;

    sgPacketDmaTagOpen(DMA_TAG(DMA_CNT, 0, 0));
    if (matrix_index != vu_current_block_matrix) {
        sgPacketDmaTagSetVifCode(VIF_STCYCL, VIF_UNPACK(0xe6, 10));
        mat = sgPacketGetCurrent();
        sgMatrixMul(mat, work->normal_light_matrix, block_mat);
        mat += 4;
        sgMatrixCopy(mat, work->light_color_matrix);
        mat += 4;
        sgVectorCopy(*mat, work->light_color_offset);
        mat++;
        sgVectorCopy(*mat, work->light_add_color);
        mat++;
        sgPacketSetCurrent(mat);
    }
    if (block_stat->n_valid_points) {
        sgMatrixInverse(block_local, block_mat);
        qwc = block_stat->n_valid_points * 3;
        PACKET_ADD4(0, 0, VIF_STCYCL, VIF_UNPACK(0xf0, qwc))
        vu_pdata = sgPacketGetCurrent();
        for (i = 0; i < block_stat->n_valid_points; i++) {
            pdata = block_stat->valid_points[i];
            sgVectorCopy(vu_pdata->light_color, pdata->light_color);
            sgVectorCopy(vu_pdata->params, pdata->params);
            sgMatrixRotTransVector3(vu_pdata->light_pos, block_local, pdata->light_pos);
            vu_pdata++;
        }
        sgPacketSetCurrent(vu_pdata);
    }
    sgPacketDmaTagClose();
}

// XBOX 0x0002a6e0 PC 0x004238e0
static void UpdateBlockVU(sgEMDrawBlock *block)
{
    void *pk;
    sgEMDrawBlockParams *params = (sgEMDrawBlockParams *)((char *)block + block->params_offset);
    sgEMRenderWork *work = &em_render_work;
    int itop = 0;
    int matrix_index = block->matrix_index;

    float (*block_mat)[4];
    float (*mat)[4];

    pk = sgDmaBufferGet(SG_DMA_VIF0);
    sgPacketStart(pk);
    sgPacketDmaTagOpen(DMA_TAG(DMA_REF, 1, params->part_giftag));
    sgPacketDmaTagSetVifCode(VIF_STCYCL, VIF_UNPACK(0xd8, 1));
    if (matrix_index != vu_current_block_matrix) {
        sgPacketDmaTagOpen(DMA_TAG(DMA_CNT, 0, 0));
        sgPacketDmaTagSetVifCode(VIF_STCYCL, VIF_UNPACK(0xde, 8));
        mat = sgPacketGetCurrent();
        block_mat = em_render_work.matrices[matrix_index];
        sgMatrixMul(mat, work->local_projection, block_mat);
        mat += 4;
        sgMatrixMul(mat, work->local_screen, block_mat);
        mat += 4;
        sgPacketSetCurrent(mat);
        sgPacketDmaTagClose();
    }
    if (em_render_work.light_mode != SG_EM_LIGHTING_OFF) UpdateLightVU(block);
    sgPacketDmaTagOpen(DMA_TAG(DMA_END, 0, 0));
    sgPacketDmaTagSetVifCode(VIF_ITOP(itop), VIF_MSCAL(4));
    sgDmaSend(SG_DMA_VIF0, pk);
    sgDmaBufferFix(SG_DMA_VIF0, pk, sgPacketSize() << 4);
    vu0_current_backclip = block->backclip;
    vu_current_block_matrix = matrix_index;
}

static __inline void SendPartVU0(sgEMDrawPart *part)
{
    sgPacketDmaTagOpen(DMA_TAG(DMA_REF, (part->size - 17) / 16, &part->nloop));
    sgPacketDmaTagSetVifCode(VIF_STCYCL, VIF_UNPACK(0, 1));
}

/* Runs the programs that light a part, one after the other: the lights with a direction, each point light, and the one that puts the result
   together. The PC calls it with a parameter it does not have, the Xbox without. */
// XBOX 0x0002a7f0 PC 0x00423a00
static void ExecShaderRender()
{
    u32 *exec_table;
    int light_finish_mpg;
    int draw_mpg;
    int i;

    sgVu0VoidMicroCode();
    sgPacketDmaTagOpen(DMA_TAG(DMA_CALL, 0, sg_emrender_vu0_light_load));
    sgPacketDmaTagOpen(DMA_TAG(DMA_CNT, 0, 0));
    sgPacketDmaTagSetVifCode(VIF_STCYCL, VIF_UNPACK(0xfc, 2));
    exec_table = sgPacketGetCurrent();
    PACKET_ADD4(0, 0, 0, 0)
    PACKET_ADD4(0, 0, 0, 0)
    if (em_render_work.light_matrix_enable) *exec_table++ = 6;
    else *exec_table++ = 4;
    for (i = 0; i < block_lighting_status.n_valid_points; i++) *exec_table++ = 8 + i * 2;
    light_finish_mpg = 16;
    light_finish_mpg += (em_render_work.light_mode - 1) * 4;
    if (em_render_work.light_alpha_enable) light_finish_mpg += 2;
    *exec_table = light_finish_mpg;
    PACKET_ADD4(VIF_MSCAL(2), 0, 0, 0x10000000)
    sgPacketDmaTagClose();
    sgPacketDmaTagOpen(DMA_TAG(DMA_CALL, 0, sg_emrender_vu0_load));
    sgPacketDmaTagOpen(DMA_TAG(DMA_END, 0, 0));
    if (vu0_current_backclip) draw_mpg = 10;
    else draw_mpg = 6;
    sgPacketDmaTagSetVifCode(VIF_MSCAL(4), VIF_MSCAL(draw_mpg));
    sgPacketDmaTagClose();
}

/* the same without lights */
static __inline void ExecRender(void)
{
    int draw_mpg;

    if (vu0_current_backclip) draw_mpg = 10;
    else draw_mpg = 6;
    if (em_render_work.data_version < 3) draw_mpg += 2;
    sgPacketDmaTagOpen(DMA_TAG(DMA_END, 0, 0));
    sgPacketDmaTagSetVifCode(VIF_ITOP(0), VIF_MSCAL(draw_mpg));
    sgPacketDmaTagClose();
}

/* Triangle by triangle: copies the three calculated points behind the head made above and hangs the packet into the sorted list, by the depth
   of its last point. */
// XBOX 0x0002a980 PC 0x00423b90
static void MakeSortPacket(sgEMDrawPart *part, void *result_pk)
{
    int i;
    int nloop;
    EMVuVertex *result;
    sgSot *sot;
    TrianglePacket *pk;
    float w;
    float q;
    void *ot_pk;

    sot = sgEMRenderSot();
    pk = (TrianglePacket *)(pc_scratchpad2 + 0x2000);       /* pc_scratchpad2 stands for the PS2's 16 KB of fast memory */
    TrianglePacketConstruct(pk);
    result = (EMVuVertex *)((char *)result_pk + 16);
    nloop = part->nloop;
    for (i = 0; i < nloop - 2; i++, result++) {
        if (result[2].xyzf.ui[3] & 0x8000) continue;        /* not to be drawn */
        ot_pk = sgEMRenderOtPacketBufferGet();
        if (ot_pk == 0) {
            sgEMRenderOtPacketBufferFix(0);
            printf("sgEMRender:OT packet buffer OVER\n");
            return;
        }
        pk->stq0 = result[0].stq;
        pk->rgba0 = result[0].rgba;
        pk->xyzf0 = result[0].xyzf;
        pk->stq1 = result[1].stq;
        pk->rgba1 = result[1].rgba;
        pk->xyzf1 = result[1].xyzf;
        pk->stq2 = result[2].stq;
        pk->rgba2 = result[2].rgba;
        pk->xyzf2 = result[2].xyzf;
        sgDmaSendNFromSPR(ot_pk, pk, 14);
        sgEMRenderOtPacketBufferFix(14 * 16);
        q = result[2].stq.f[2];
        w = 1.0f / q;
        sgSotSetGiftag(sot, ot_pk, ftoi4(w), 14);
    }
}

/* On the PS2 it loads vector unit 0's program. Empty on the PC and the Xbox: sgEMRenderInit still calls it, at the one empty function that all
   empty functions of the Xbox program share. */
// XBOX 0x00172250 PC 0x00401000
void sgEMRenderInitVU0Part(void) {}

// XBOX 0x0002abb0 PC 0x00423db0
void sgEMRenderPreVU0Draw(void)
{
    LoadMicroProgram();
    UpdateVUEnv();
}

/* the block and all that hang on it */
// XBOX 0x0002abc0 PC 0x00423dc0
void sgEMRenderBlockVU0SortDraw(sgEMDrawBlock *block_)
{
    sgEMDrawBlock *block;
    int i;
    sgEMDrawPart *part;
    sgEMDrawBlockParams *params;
    sgEMDrawBlockBBox *bbox;
    void *pk;
    void *adr;

    if (block_ == 0) return;
    vu_current_block_matrix = 0;
    sgSotReset(sgEMRenderSot());
    sgEMRenderOtPacketBufferReset();
    block = block_;
    while (block) {
        params = (sgEMDrawBlockParams *)((char *)block + block->params_offset);
        if (block->bounding_box_offset) {
            bbox = (sgEMDrawBlockBBox *)((char *)block + block->bounding_box_offset);
            if (sgEMRenderViewClipAABB(bbox->bmin, bbox->bmax)) goto next;
            sgEMRenderCheckValidPointLight(&block_lighting_status, bbox);
        }
        UpdateTexture(block);
        UpdateBlockVU(block);
        UpdateGSEnv(block);

        part = (sgEMDrawPart *)((char *)block + block->parts_offset);
        for (i = 0; i < params->nb_parts; i++) {
            if (part->nloop == 0) break;
            pk = sgDmaBufferGet(SG_DMA_VIF0);
            sgPacketStart(pk);
            SendPartVU0(part);
            if (em_render_work.light_mode != SG_EM_LIGHTING_OFF) ExecShaderRender();
            else ExecRender();
            sgDmaSend(SG_DMA_VIF0, pk);
            sgDmaBufferFix(SG_DMA_VIF0, pk, sgPacketSize() << 4);
            sgDmaWait(SG_DMA_VIF0);
            VU0_MemAccessWait();
            sgDmaSendNToSPR(0, (void *)0x11004000, 0x100);      /* the results, from the unit's memory */
            sgDmaWait(SG_DMA_TO_SPR);
            MakeSortPacket(part, pc_scratchpad2);
            part = (sgEMDrawPart *)((char *)part + part->size);
        }

next:
        if (block->next_block_offset == 0) break;
        block = (sgEMDrawBlock *)((char *)block + block->next_block_offset);
    }

    /* the sorted list as one chain, and off to be drawn */
    adr = sgSotLink(sgEMRenderSot(), sgEMRenderSotEnv());
    sgDmaWait(SG_DMA_FROM_SPR);
    sgDmaDrawPathWait();
    sgDmaSend(SG_DMA_VIF1, adr);
    sgDmaDrawPathWait();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
