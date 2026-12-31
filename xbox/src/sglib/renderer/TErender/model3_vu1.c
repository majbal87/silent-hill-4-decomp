/* sglib/renderer/TErender/model3_vu1.c: drawing the parts of a model. On the PS2 this file fed the second vector unit ("VU1") with
   packets; the Xbox version sets up Direct3D's vertex shaders and draws the parts itself. There is no model3_vu0.c: the parts that file drew
   (n_vu0_parts) go through this one too, see Model3DrawVu0Parts.

   The Xbox's file is built like the PS2's, not like the PC's: DrawParts goes through a list and draws each part that is not hidden at once
   (DrawPart), and there is one function for each of the four kinds of part (shading_type). A part has one kind of surface, one material and one
   texture; on the Xbox it has one mesh (XboxFileMesh).

   The vertex shaders' constants are not the PC's numbers. The bones' matrices stand from -60 on, three constants each (the Xbox counts its
   constants from -96 to 95). */
#include "sg_terender.h"
#include "xbox_d3d_sg.h"
#include "eileen.h"
#include <string.h>

/* the vertex shaders' constants (VSC), after the PC's names in the same order */
#define VSC_PHONG           (-89)               /* the highlight of SHADING_PHONG: where it points and how bright it is */
#define VSC_BLINN           (-88)               /* two rows of a matrix: from a normal to a place in specular_texture */
#define VSC_DIFFUSE         (-86)
#define VSC_AMBIENT         (-85)
#define VSC_LIGHT_DIRS      (-80)               /* the first four parallel lights: directions, transposed */
#define VSC_LIGHT_COLORS    (-76)
#define VSC_POINT_LIGHTS    (-72)               /* three for each: place, color, reach */
#define VSC_BONES           (-60)               /* the first of the bones' matrices, three constants each */

/* one part of a model, as it lies in the model file */
typedef struct Part {
    u32 size;                                 /* 00  to the next part */
    u32 type;                                 /* 04 */
    u32 packet_offset;                        /* 08  to an XboxFileMesh, see below */
    u32 packet_qwc;                           /* 0c */
    u32 xtop;                                 /* 10 */
    u32 n_cluster_data;                       /* 14 */
    u32 cluster_data_offset;                  /* 18 */
    u32 n_skeletons;                          /* 1c */
    u32 skeletons_offset;                     /* 20 */
    u32 n_skeleton_pairs;                     /* 24 */
    u32 skeleton_pairs_offset;                /* 28 */
    u32 data_skeletons_offset;                /* 2c */
    u32 data_skeleton_pairs_offset;           /* 30 */
    u32 n_textures;                           /* 34 */
    u32 text_pos_indices_offset;              /* 38  to 16-bit numbers: which texture positions of the model the part uses */
    u32 texture_params_offset;                /* 3c */
    u8 shading_type;                          /* 40  SHADING_... + 1 (pc_d3d.h) */
    u8 specular_pos;                          /* 41 */
    u8 equipment_id;                          /* 42  the bit that hides it: Model3WorkEquipmentFlag */
    u8 hoge[1];                               /* 43 */
    u8 backclip;                              /* 44  1: surfaces seen from behind are left out. Only DrawPartNoLight heeds it */
    u8 envmap_param;                          /* 45 */
    u8 reserved[2];                           /* 46 */
    float phong_param_a;                      /* 48 */
    float phong_param_b;                      /* 4c */
    float blinn_param;                        /* 50 */
    u32 padding[3];                           /* 54 */
    float diffuse[4];                         /* 60 */
    float ambient[4];                         /* 70 */
    float specular[4];                        /* 80 */
} Part;

/* The numbers the PS2's drawing program was given. Many of them are still filled in (MakeData), but only the point lights in elight are read
   back. */
typedef struct PLightData { sgMat4 nlm, lcm; } PLightData;                    /* parallel lights: directions and colors */
typedef struct ELightData { sgVec4 pos, dir, col, param; } ELightData;        /* a point or spot light */
typedef struct LambertData { sgMat4 nlm, lcm; sgVec4 rgba_max, global_ambient; } LambertData;
typedef struct EMapData { sgMat4 vwm; sgVec4 mag, offset; } EMapData;
typedef struct SMapData { sgMat4 nhm; } SMapData;
typedef struct DSetupData { float vsp[2][4]; float vcp[2][4]; Q xyz_mul, xyz_add, rgba_max, waittag; } DSetupData;
typedef struct EDrawData { Q giftag, waittag, envtag, tex0, tex1, clamp, alpha, fogcol; } EDrawData;
typedef struct SDrawData { Q giftag, waittag, envtag, tex0, tex1, clamp, alpha, fogcol, reflection_color; } SDrawData;
typedef struct AllData {
    PLightData plight[4];                     /* 000 */
    ELightData elight[8];                     /* 200 */
    LambertData lambert;                      /* 400 */
    EMapData emap;                            /* 4a0 */
    SMapData smap;                            /* 500 */
    DSetupData dsetup;                        /* 540 */
    EDrawData edraw;                          /* 5c0 */
    SDrawData sdraw;                          /* 640 */
    SDrawData bdraw;                          /* 6d0 */
} AllData;                                    /* 0x760 bytes */

/* One point of a mesh, as it lies in the vertex buffer. Only the place and the texture coordinates are touched here. */
typedef struct PartVertex {
    float pos[3];                             /* 00  shader register v0 */
    float normal[3];                          /* 0c  v1 */
    float u, v;                               /* 18  v2 */
    float v3[4];                              /* 20  v3  up to four bones: where each one's matrix stands among the shader's constants */
    float v4[4];                              /* 30  v4  their weights */
} PartVertex;                                 /* 0x40 bytes */
typedef struct ClusterData { u16 src, dst, n; } ClusterData;      /* n cluster nodes from `src` on go to the points from `dst` on */

/* What Part.packet_offset leads to on the Xbox: the part's one mesh. The two buffers are the three words each that the Xbox's library takes
   for a buffer (XD3DResource); the data follow in the file. Read from DrawPartNoLight (0x2f180); the names are ours. The PC's files have another
   layout (pcFileMesh in its include/pc_preload.h). What stands at 20 is not known. */
typedef struct XboxFileMesh {
    XD3DResource vertex;                      /* 00 */
    int n_vertices;                           /* 0c */
    XD3DResource index;                       /* 10 */
    int n_indices;                            /* 1c */
    int unknown_20;                           /* 20 */
    int n_bones;                              /* 24  how many bones a point hangs on, less one */
    int index_offset;                         /* 28  from `index` */
    int vertex_offset;                        /* 2c  from here */
} XboxFileMesh;

/* ORDER: the variables stand in the program in this order. The three functions for lit parts each have their own set of numbers for the vertex shader
   (material, directions and colors of the lights), all kept between calls though nothing needs that; three places of 16 bytes among them are
   not used by anything. That the developers had them inside the functions is likely: then their names would decide the order (tools/order.py).
   Written out here with `= 0`, which keeps the order of the text. The names are ours. */
static sgMat4 lit_nlm = { 0 };                /* the first four parallel lights: directions */
static sgVec4 unused_b774f8 = { 0 };
static int all_data_page = 0;                 /* which of the two in all_data_db is used: they take turns */
static sgVec4 phong_ambient = { 0 };
static sgVec4 unused_b7751c = { 0 };
static sgMat4 phong_lcm = { 0 };              /* colors */
static sgMat4 phong_nlm_t = { 0 };            /* the directions, transposed for the shader */
static sgVec4 blinn_ambient = { 0 };
static sgVec4 unused_b775c0 = { 0 };
static sgVec4 lit_diffuse = { 0 };
static sgMat4 blinn_nlm_t = { 0 };
static sgMat4 blinn_lcm = { 0 };
static sgMat4 blinn_nlm = { 0 };
static sgVec4 phong_diffuse = { 0 };
static sgVec4 blinn_diffuse = { 0 };
static sgMat4 lit_lcm = { 0 };
static AllData all_data_db[2] = { 0 };
static sgMat4 phong_nlm = { 0 };
static sgVec4 phong_specular = { 0 };
static PartVertex crop_vertices[1024] = { 0 };        /* a mesh's points with their texture coordinates moved */
static AllData *all_data = 0;
static sgVec4 lit_ambient = { 0 };
static sgMat4 lit_nlm_t = { 0 };
static float phong_brightness = 0;
int model3_drawing_item = 0;                  /* XBOX only: 1 while an item draws itself: GameObjRender (game_obj.c) sets it. DrawPartLit and DrawPartPhong
                                                 read it and take another divisor for a brightness. The name is ours */
static int drawing_vu0_parts = 0;             /* 1 while the model's second list of parts is drawn */
static int eileen_special_part = 0;           /* 1 if the part in hand has the curse's texture in the second stage */

/* does nothing but remember that it was called */
static void InitData(void)
{
    static int initialized = 0;

    if (!initialized) initialized = 1;
}

/* Fills in the numbers for the PS2's drawing program, for the model in hand. */
// XBOX 0x0002edb0 PC 0x00428440
static void MakeData(void)
{
    static sgVec4 mag = { 0.125f, 0.125f, 0.125f, 0.125f };
    static sgVec4 offset = { 0.0f, 0.5f, 0.25f, 0.75f };
    u32 fogcol = model3_junk.fogcol;
    int n_parallels;
    int n_extras;
    EDrawData *edraw;
    SDrawData *sdraw;
    SDrawData *bdraw;
    u64 tex0;

    InitData();
    all_data_page ^= 1;
    all_data = &all_data_db[all_data_page];
    n_parallels = LightNValidParallelMatrices();
    {
        int i;
        for (i = 0; i < n_parallels; i++) {
            PLightData *data = &all_data->plight[i];
            LightGetNthViewNLM(data->nlm, i);
            LightGetNthLCM(data->lcm, i);
        }
    }
    n_extras = LightNValidExtras();
    {
        int i;
        for (i = 0; i < n_extras; i++) {
            Light *light = LightNthValidExtra(i);
            ELightData *data = &all_data->elight[i];
            sceVu0CopyVector(data->pos, light->vpos);
            sceVu0CopyVector(data->dir, light->vdir);
            sceVu0CopyVector(data->col, light->color);
            data->param[0] = light->f_ra;
            data->param[1] = light->f_rb;
            data->param[2] = light->s_a;
            data->param[3] = light->s_b;
        }
    }
    {
        LambertData *data = &all_data->lambert;
        LightGetNthViewNLM(data->nlm, 0);
        LightGetNthLCM(data->lcm, 0);
        sceVu0CopyVector(data->global_ambient, model3_junk.global_ambient);
    }
    {
        EMapData *data = &all_data->emap;
        sceVu0CopyMatrix(data->vwm, model3_junk.vwm);
        sceVu0CopyVector(data->mag, mag);
        sceVu0CopyVector(data->offset, offset);
    }
    LightGetNthViewNHM(all_data->smap.nhm, 0);
    {
        DSetupData *data = &all_data->dsetup;
        sceVu0CopyVector(data->vsp[0], model_common_work->vsp[0]);
        sceVu0CopyVector(data->vsp[1], model_common_work->vsp[1]);
        sceVu0CopyVector(data->vcp[0], model_common_work->vcp_gs[0]);
        sceVu0CopyVector(data->vcp[1], model_common_work->vcp_gs[1]);
    }
    edraw = &all_data->edraw;
    edraw->tex0.u64[0] = model_common_work->latitude_mapping_tex0;
    edraw->fogcol.u64[0] = fogcol;
    sdraw = &all_data->sdraw;
    bdraw = &all_data->bdraw;
    tex0 = model_common_work->specular_mapping_tex0;
    {
        Q c;                            /* MATCH: in a block of its own; at the function's top the compiler reads it from memory for each copy */
        LightGetReflectionColor(c.fv);
        sdraw->tex0.u64[0] = tex0;
        sdraw->reflection_color = c;
        bdraw->tex0.u64[0] = tex0;
        bdraw->reflection_color = c;
    }
    bdraw->fogcol.u64[0] = fogcol;
}

/* ORDER: these two stand behind InitData */
static int eileen_special = 0;                /* one bit per texture position that gets the second texture: the marks of the curse on Eileen */
static int n_crop_vertices = 0;               /* how many points stand in crop_vertices; 0: draw from the buffer */

/* On the PS2 it builds the packet for Eileen's special texture from the parameters. Empty on the PC and the Xbox:
   sgTERenderStateSetMultiMapParams still calls it. */
// XBOX 0x00172250 PC 0x00401000
void EileenSpMakePacket(void *mparams) {}
// XBOX 0x0002f040 PC 0x00428720
void EileenSpTexBit(int texbit) { eileen_special = texbit; }

/* Makes the one-time preparations, of which nothing is left but the note that they were made. sgTERenderInit calls it. */
// XBOX 0x0002f050 PC 0x004287d0
void Model3Vu1InitialzeData(void) { InitData(); }

/* Sets the texture, its color table and the repeat mode of the part's (first) texture position. If the position is marked in eileen_special, the
   curse's texture goes into the second stage, and DrawPart tidies up after the part. Unlike the PC, nothing remembers which texture is set. */
// XBOX 0x0002f070 PC 0x00428740
static void SetPartTexture(Part *part)
{
    int text_pos = *(u16 *)((char *)part + part->text_pos_indices_offset);
    Model3TextPosParam *param = &model_common_work->text_pos_params[text_pos];

    if (param->texture) D3DDevice_SetTexture(0, (IDirect3DTexture8 *)param->texture);
    if (param->clut) D3DDevice_SetPalette(0, param->clut);
    gsSetClamp(param->clamp);
    if (eileen_special) {
        if (1 << text_pos & eileen_special) {
            eileen_special_part = 1;
            D3DDevice_SetTexture(1, (IDirect3DTexture8 *)eileen_special_texture);
        }
    }
}

/* The points the clusters have moved (Model3UpdateClusters) go into the part's vertex buffer. The name is ours; on the PC these lines stand in
   DrawPart. */
// XBOX 0x0002f0f0
static void UpdateClusterVertices(Part *part, IDirect3DVertexBuffer8 *vb)
{
    int n_cluster_data = part->n_cluster_data;

    if (n_cluster_data) {
        ClusterData *cluster_data_top = (ClusterData *)((char *)part + part->cluster_data_offset);
        float (*cluster_nodes)[4] = model3_junk.cluster_nodes;
        BYTE *to = D3DVertexBuffer_Lock2(vb, 0);
        int k;

        for (k = 0; k < n_cluster_data; k++) {
            u32 src = cluster_data_top[k].src;
            u32 dst = cluster_data_top[k].dst;
            u32 n = cluster_data_top[k].n;
            u32 j;

            for (j = 0; j < n; j++) memcpy(to + (dst + j) * sizeof(PartVertex), cluster_nodes[src + j], 12);
        }
    }
}

/* MATCH: memcpy through a small function, for DrawPartLit and DrawPartNoLight: with memcpy written there directly one instruction stands elsewhere. The PC
   calls a copying function of its own there (memCopyFast), which the Xbox lacks. The name is ours. */
static __inline void CopyBytes(void *to, const void *from, int n) { memcpy(to, from, n); }

/* What is the same for every kind of part: the mesh's two buffers are pointed at their data in the file, which follows the mesh (the index
   buffer's 16 bytes behind the offset, a vertex buffer's as an address in the machine's memory: see XD3DResource). */
#define MESH_BUFFERS(mesh) \
    XD3D_RESOURCE(&(mesh)->index)->contents = (DWORD)((char *)&(mesh)->index + (mesh)->index_offset); \
    XD3D_RESOURCE(&(mesh)->vertex)->contents = (DWORD)((char *)(mesh) + (mesh)->vertex_offset) & 0x7fffffff

/* A part without light (SHADING_NONE): the texture's color times the point's. The four functions for the four kinds of part are the Xbox's
   own (the PS2 prototype has a function for each kind too, the PC one DrawPart for all); their names are ours.
   An animated texture shows one part of its picture (see sgModelDefaultTextureLoad): the mesh's texture coordinates are then brought into that
   part, in a copy of its points, and the mesh is drawn from the copy. */
// MATCH: by the state setter of xbox_d3d.h, which knows every state of the library and stands in for Microsoft's, whose form is not known. The loop is written
// as DrawPartLit's. The text is plain but for two things: CopyBytes (above; with memcpy 196 bytes differ), and the two reciprocals, which are set inside the loop
// although they do not change (in front of it 43 bytes differ).
// Whether v->u or the reciprocal goes first in the line for whole_u hangs on how many expressions the compiler has numbered before it, those of the setters
// put in place included (tools/xbox/compiler/operands.py, exprs.py). With a setter that knows only the states the game sets 197 bytes differ here.
// Of 3,056 complete setters made at random (how it finds the command, the bits and the function) this text matched with 1,694. Two others that match with
// the incomplete setter matched with none: the reciprocals in front of a `while` under `if (mesh->n_vertices > 0)`, and both in an array. Of 81 random setters
// with which DrawPartLit, DrawPartPhong and DrawPartBlinn match, this text matched with 3: so few give all four. The trial scripts were not kept.
// XBOX 0x0002f180
static void DrawPartNoLight(Part *part)
{
    sgMat4 *matrices = model_common_work->skeleton_matrices;
    sgMat4 *envelope_matrices = model_common_work->envelope_matrices;
    XboxFileMesh *mesh = (XboxFileMesh *)((char *)part + part->packet_offset);
    u16 *pairs = (u16 *)((char *)part + part->skeleton_pairs_offset);
    int n_bones = mesh->n_bones;
    u16 *skeletons = (u16 *)((char *)part + part->skeletons_offset);
    int n_lights = 0;
    u32 i;
    sgMat4 mt;

    MESH_BUFFERS(mesh);
    n_bones++;                                /* the file has one less */
    SetPartTexture(part);
    shaderSetVertex(SKIN_SHADER(SHADING_NONE, n_bones, n_lights));
    XSET_RS(D3DRS_SHADEMODE, XD3DSHADE_GOURAUD);
    XSET_TSS(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    XSET_TSS(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    XSET_TSS(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    XSET_TSS(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    XSET_TSS(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    XSET_TSS(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    /* the parts of the second list are see-through */
    if (drawing_vu0_parts) {
        XSET_RS(D3DRS_ALPHABLENDENABLE, TRUE);
        XSET_RS(D3DRS_SRCBLEND, XD3DBLEND_SRCALPHA);
        XSET_RS(D3DRS_DESTBLEND, XD3DBLEND_INVSRCALPHA);
    }
    if (part->backclip) XSET_RS(D3DRS_CULLMODE, XD3DCULL_CCW);

    /* the part's matrices, the bones' first and then the pairs', transposed for the shader: the mesh's bone numbers count through them */
    for (i = 0; i < part->n_skeletons; i++) {
        D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)matrices[skeletons[i]]);
        XSET_VS_CONSTANTS(VSC_BONES + i * 3, mt, 3);
    }
    for (i = 0; i < part->n_skeleton_pairs; i++) {
        D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)envelope_matrices[pairs[i]]);
        XSET_VS_CONSTANTS(VSC_BONES + (part->n_skeletons + i) * 3, mt, 3);
    }
    UpdateClusterVertices(part, (IDirect3DVertexBuffer8 *)&mesh->vertex);

    {
        int text_pos = *(u16 *)((char *)part + part->text_pos_indices_offset);
        Model3TextPosParam *param = &model_common_work->text_pos_params[text_pos];

        if (param->has_crop) {
            sgVec4 crop;                      /* where the part of the picture begins, and its size */
            PartVertex *v;
            int k;

            crop[0] = param->crop[0];
            crop[1] = param->crop[1];
            crop[2] = param->crop[2];
            crop[3] = param->crop[3];
            v = (PartVertex *)D3DVertexBuffer_Lock2((IDirect3DVertexBuffer8 *)&mesh->vertex, 0);
            for (k = 0; k < mesh->n_vertices; k++) {
                float per_u = 1.0f / crop[2];
                float per_v = 1.0f / crop[3];
                int whole_u = (int)(v->u * per_u);
                int whole_v = (int)(v->v * per_v);

                CopyBytes(&crop_vertices[k], v, sizeof(PartVertex));
                crop_vertices[k].u = v->u - whole_u * crop[2] + crop[0];
                crop_vertices[k].v = v->v - whole_v * crop[3] + crop[1];
                v++;
            }
            n_crop_vertices = mesh->n_vertices;
        }
    }

    if (mesh->n_indices > 2) {
        if (n_crop_vertices) {
            D3DDevice_DrawIndexedVerticesUP(XD3DPT_TRIANGLESTRIP, mesh->n_indices, (void *)XD3D_RESOURCE(&mesh->index)->contents, crop_vertices,
                sizeof(PartVertex));
        } else {
            D3DDevice_SetStreamSource(0, (IDirect3DVertexBuffer8 *)&mesh->vertex, sizeof(PartVertex));
            D3DDevice_SetIndices((IDirect3DIndexBuffer8 *)&mesh->index, 0);
            D3DDevice_DrawIndexedVertices(XD3DPT_TRIANGLESTRIP, mesh->n_indices, D3D__IndexData);
        }
    }
    n_crop_vertices = 0;
    if (part->backclip) XSET_RS(D3DRS_CULLMODE, XD3DCULL_NONE);
}

/* A lit part (SHADING_LIT): the light of the first four parallel lights and of the point lights, times the material's color, times the texture.
   The material's numbers are divided by 120, for the things of the room (GAME_OBJ_TYPE_ITEM) by 64, so these are brighter; DrawPartBlinn divides by
   120 always, the PC by 128. LightNValidParallelMatrices is called and its answer not used, in all three. */
// XBOX 0x0002f4d0
static void DrawPartLit(Part *part)
{
    sgMat4 *matrices = model_common_work->skeleton_matrices;
    u16 *skeletons = (u16 *)((char *)part + part->skeletons_offset);
    sgMat4 *envelope_matrices = model_common_work->envelope_matrices;
    u16 *pairs = (u16 *)((char *)part + part->skeleton_pairs_offset);
    XboxFileMesh *mesh = (XboxFileMesh *)((char *)part + part->packet_offset);
    int n_bones = mesh->n_bones;
    int n_lights = 0;
    int n_extras;
    int i;
    u32 j;
    float per;
    sgMat4 mt;

    MESH_BUFFERS(mesh);
    n_bones++;
    LightNValidParallelMatrices();
    n_extras = LightNValidExtras();
    for (i = 0; i < n_extras; i++) {
        Light *light = LightNthValidExtra(i);

        switch (light->kind) {
        case LIGHT_POINT:
            n_lights++;
            XSET_VS_CONSTANT1(VSC_POINT_LIGHTS + i * 3, all_data->elight[i].pos);
            XSET_VS_CONSTANT1(VSC_POINT_LIGHTS + i * 3 + 1, all_data->elight[i].col);
            XSET_VS_CONSTANT1(VSC_POINT_LIGHTS + i * 3 + 2, all_data->elight[i].param);
            break;
        }
    }

    per = 1.0f / (model3_drawing_item ? 64.0f : 120.0f);
    lit_diffuse[0] = part->diffuse[0] * per;
    lit_diffuse[1] = part->diffuse[1] * per;
    lit_diffuse[2] = part->diffuse[2] * per;
    lit_diffuse[3] = 1.0f;
    lit_ambient[0] = model3_junk.global_ambient[0] * (part->ambient[0] * per);
    lit_ambient[1] = model3_junk.global_ambient[1] * (part->ambient[1] * per);
    lit_ambient[2] = model3_junk.global_ambient[2] * (part->ambient[2] * per);
    lit_ambient[3] = model3_junk.global_ambient[3];
    XSET_VS_CONSTANT1(VSC_DIFFUSE, lit_diffuse);
    XSET_VS_CONSTANT1(VSC_AMBIENT, lit_ambient);
    memset(lit_nlm, 0, sizeof(lit_nlm));
    memset(lit_lcm, 0, sizeof(lit_lcm));
    LightGetNthViewNLM(lit_nlm, 0);
    LightGetNthLCM(lit_lcm, 0);
    D3DXMatrixTranspose((D3DXMATRIX *)lit_nlm_t, (D3DXMATRIX *)lit_nlm);
    XSET_VS_CONSTANTS(VSC_LIGHT_DIRS, lit_nlm_t, 3);
    XSET_VS_CONSTANTS(VSC_LIGHT_COLORS, lit_lcm, 3);
    SetPartTexture(part);
    shaderSetVertex(SKIN_SHADER(SHADING_LIT, n_bones, n_lights));
    XSET_TSS(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    XSET_TSS(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    XSET_TSS(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    XSET_TSS(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    XSET_TSS(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    XSET_TSS(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    XSET_RS(D3DRS_SHADEMODE, XD3DSHADE_GOURAUD);
    if (drawing_vu0_parts) {
        XSET_RS(D3DRS_ALPHABLENDENABLE, TRUE);
        XSET_RS(D3DRS_SRCBLEND, XD3DBLEND_SRCALPHA);
        XSET_RS(D3DRS_DESTBLEND, XD3DBLEND_INVSRCALPHA);
    }
    XSET_RS(D3DRS_CULLMODE, XD3DCULL_NONE);

    for (j = 0; j < part->n_skeletons; j++) {
        D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)matrices[skeletons[j]]);
        XSET_VS_CONSTANTS(VSC_BONES + j * 3, mt, 3);
    }
    for (j = 0; j < part->n_skeleton_pairs; j++) {
        D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)envelope_matrices[pairs[j]]);
        XSET_VS_CONSTANTS(VSC_BONES + (part->n_skeletons + j) * 3, mt, 3);
    }
    UpdateClusterVertices(part, (IDirect3DVertexBuffer8 *)&mesh->vertex);

    {
        /* As in DrawPartNoLight, but as the PC does it: only where the part of the picture begins is taken from it. Coordinates that span about a
           quarter of the picture are brought to exactly a quarter. */
        int text_pos = *(u16 *)((char *)part + part->text_pos_indices_offset);
        Model3TextPosParam *param = &model_common_work->text_pos_params[text_pos];

        if (param->has_crop) {
            sgVec4 crop;                      /* only the first two numbers are ever put in: where the part begins */
            float max_u, max_v, min_u, min_v;
            PartVertex *v;
            int k;

            crop[0] = param->crop[0];
            crop[1] = param->crop[1];
            max_u = max_v = 0.0f;
            min_u = min_v = 2.0f;
            v = (PartVertex *)D3DVertexBuffer_Lock2((IDirect3DVertexBuffer8 *)&mesh->vertex, 0);
            for (k = 0; k < mesh->n_vertices; k++) {
                if (v->u > max_u) max_u = v->u;
                if (v->v > max_v) max_v = v->v;
                if (v->u < min_u) min_u = v->u;
                if (v->v < min_v) min_v = v->v;
                v++;
            }
            v -= mesh->n_vertices;
            for (k = 0; k < mesh->n_vertices; k++) {
                float du = max_u - min_u;
                float dv = max_v - min_v;

                CopyBytes(&crop_vertices[k], v, sizeof(PartVertex));
                /* MATCH: the outer brackets in the next line, and in the line of v below: 4 bytes each */
                if (du > 0.24f && du < 0.26f) {
                    crop_vertices[k].u = ((v->u - min_u) * 0.25f) / du + crop[0];
                } else if (du > 0.26f) {
                    float u = v->u - min_u;

                    if (!(u < 0.26f)) u -= 0.25f;
                    crop_vertices[k].u = u + crop[0];
                } else {
                    crop_vertices[k].u = v->u - min_u + crop[0];
                }
                if (dv > 0.24f && dv < 0.26f) {
                    crop_vertices[k].v = ((v->v - min_v) * 0.25f) / dv + crop[1];
                } else if (dv > 0.26f) {
                    float t = v->v - min_v;

                    if (!(t < 0.26f)) t -= 0.25f;
                    crop_vertices[k].v = t + crop[1];
                } else if (max_v == 0.25) {
                    crop_vertices[k].v = crop[1] + v->v;
                } else {
                    crop_vertices[k].v = v->v - min_v + crop[1];
                }
                v++;
            }
            n_crop_vertices = mesh->n_vertices;
        }
    }

    if (mesh->n_indices > 2) {
        if (n_crop_vertices) {
            D3DDevice_DrawIndexedVerticesUP(XD3DPT_TRIANGLESTRIP, mesh->n_indices, (void *)XD3D_RESOURCE(&mesh->index)->contents, crop_vertices,
                sizeof(PartVertex));
        } else {
            D3DDevice_SetStreamSource(0, (IDirect3DVertexBuffer8 *)&mesh->vertex, sizeof(PartVertex));
            D3DDevice_SetIndices((IDirect3DIndexBuffer8 *)&mesh->index, 0);
            D3DDevice_DrawIndexedVertices(XD3DPT_TRIANGLESTRIP, mesh->n_indices, D3D__IndexData);
        }
    }
    n_crop_vertices = 0;
    if (part->backclip) XSET_RS(D3DRS_CULLMODE, XD3DCULL_NONE);              /* it is so already */
}

/* A lit part with a highlight (SHADING_PHONG), which the vertex shader calculates. The texture is multiplied by the light's color and the
   highlight is added. A part with the curse's texture is mixed by a pixel shader instead, and blended only in the second list. No animated
   textures. */
// XBOX 0x0002fb20
static void DrawPartPhong(Part *part)
{
    sgMat4 *matrices = model_common_work->skeleton_matrices;
    u16 *skeletons = (u16 *)((char *)part + part->skeletons_offset);
    sgMat4 *envelope_matrices = model_common_work->envelope_matrices;
    u16 *pairs = (u16 *)((char *)part + part->skeleton_pairs_offset);
    XboxFileMesh *mesh = (XboxFileMesh *)((char *)part + part->packet_offset);
    int n_bones = mesh->n_bones;
    int n_lights = 0;
    int n_extras;
    int i;
    u32 j;
    float per;
    sgMat4 mt;

    MESH_BUFFERS(mesh);
    n_bones++;
    LightNValidParallelMatrices();
    n_extras = LightNValidExtras();
    for (i = 0; i < n_extras; i++) {
        Light *light = LightNthValidExtra(i);

        switch (light->kind) {
        case LIGHT_POINT:
            n_lights++;
            XSET_VS_CONSTANT1(VSC_POINT_LIGHTS + i * 3, all_data->elight[i].pos);
            XSET_VS_CONSTANT1(VSC_POINT_LIGHTS + i * 3 + 1, all_data->elight[i].col);
            XSET_VS_CONSTANT1(VSC_POINT_LIGHTS + i * 3 + 2, all_data->elight[i].param);
            break;
        }
    }

    per = 1.0f / (model3_drawing_item ? 64.0f : 120.0f);
    phong_diffuse[0] = part->diffuse[0] * per;
    phong_diffuse[1] = part->diffuse[1] * per;
    phong_diffuse[2] = part->diffuse[2] * per;
    phong_diffuse[3] = 1.0f;
    phong_ambient[0] = model3_junk.global_ambient[0] * (part->ambient[0] * per);
    phong_ambient[1] = model3_junk.global_ambient[1] * (part->ambient[1] * per);
    phong_ambient[2] = model3_junk.global_ambient[2] * (part->ambient[2] * per);
    phong_ambient[3] = model3_junk.global_ambient[3];
    XSET_VS_CONSTANT1(VSC_DIFFUSE, phong_diffuse);
    XSET_VS_CONSTANT1(VSC_AMBIENT, phong_ambient);
    memset(phong_nlm, 0, sizeof(phong_nlm));
    memset(phong_lcm, 0, sizeof(phong_lcm));
    LightGetNthViewNLM(phong_nlm, 0);
    LightGetNthLCM(phong_lcm, 0);
    D3DXMatrixTranspose((D3DXMATRIX *)phong_nlm_t, (D3DXMATRIX *)phong_nlm);
    XSET_VS_CONSTANTS(VSC_LIGHT_DIRS, phong_nlm_t, 3);
    XSET_VS_CONSTANTS(VSC_LIGHT_COLORS, phong_lcm, 3);
    phong_brightness = LightReflectionBrightness();
    phong_specular[0] = phong_nlm[0][3] * phong_brightness * part->phong_param_a * (1.0f / 255.0f);
    phong_specular[1] = phong_nlm[1][3] * phong_brightness * part->phong_param_a * (1.0f / 255.0f);
    phong_specular[2] = phong_nlm[2][3] * phong_brightness * part->phong_param_a * (1.0f / 255.0f);
    phong_specular[3] = phong_brightness * part->phong_param_b * (1.0f / 255.0f);
    XSET_VS_CONSTANT1(VSC_PHONG, phong_specular);
    XSET_RS(D3DRS_SHADEMODE, XD3DSHADE_GOURAUD);
    SetPartTexture(part);
    shaderSetVertex(SKIN_SHADER(SHADING_PHONG, n_bones, n_lights));
    if (eileen_special_part) {
        XSET_RS(D3DRS_ALPHABLENDENABLE, FALSE);
        XSET_RS(D3DRS_ALPHATESTENABLE, FALSE);
        XSET_TSS(1, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
        XSET_TSS(1, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
        XSET_TSS(1, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
        XSET_TSS(1, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
        shaderSetPixel(XB_PIXEL_SHADER_EILEEN);
    } else {
        XSET_TSS(0, D3DTSS_COLOROP, D3DTOP_MODULATECOLOR_ADDALPHA);
        XSET_TSS(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        XSET_TSS(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
        XSET_TSS(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
        XSET_TSS(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        XSET_TSS(0, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
    }
    if (drawing_vu0_parts) {
        XSET_RS(D3DRS_ALPHABLENDENABLE, TRUE);
        XSET_RS(D3DRS_SRCBLEND, XD3DBLEND_SRCALPHA);
        XSET_RS(D3DRS_DESTBLEND, XD3DBLEND_INVSRCALPHA);
    }
    XSET_RS(D3DRS_CULLMODE, XD3DCULL_NONE);

    for (j = 0; j < part->n_skeletons; j++) {
        D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)matrices[skeletons[j]]);
        XSET_VS_CONSTANTS(VSC_BONES + j * 3, mt, 3);
    }
    for (j = 0; j < part->n_skeleton_pairs; j++) {
        D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)envelope_matrices[pairs[j]]);
        XSET_VS_CONSTANTS(VSC_BONES + (part->n_skeletons + j) * 3, mt, 3);
    }
    UpdateClusterVertices(part, (IDirect3DVertexBuffer8 *)&mesh->vertex);

    if (mesh->n_indices > 2) {
        D3DDevice_SetStreamSource(0, (IDirect3DVertexBuffer8 *)&mesh->vertex, sizeof(PartVertex));
        D3DDevice_SetIndices((IDirect3DIndexBuffer8 *)&mesh->index, 0);
        D3DDevice_DrawIndexedVertices(XD3DPT_TRIANGLESTRIP, mesh->n_indices, D3D__IndexData);
    }
    if (part->backclip) XSET_RS(D3DRS_CULLMODE, XD3DCULL_NONE);              /* it is so already */
    XSET_TSS(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    XSET_TSS(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    XSET_TSS(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    XSET_TSS(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    XSET_TSS(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    XSET_TSS(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
}

/* A lit part with a highlight from specular_texture (SHADING_BLINN), the second texture stage: its color is the material's `specular`. */
// XBOX 0x00030020
static void DrawPartBlinn(Part *part)
{
    sgMat4 *matrices = model_common_work->skeleton_matrices;
    u16 *skeletons = (u16 *)((char *)part + part->skeletons_offset);
    sgMat4 *envelope_matrices = model_common_work->envelope_matrices;
    u16 *pairs = (u16 *)((char *)part + part->skeleton_pairs_offset);
    XboxFileMesh *mesh = (XboxFileMesh *)((char *)part + part->packet_offset);
    int n_bones = mesh->n_bones;
    int n_lights = 0;
    int n_extras;
    int i;
    u32 j;
    D3DCOLOR color;
    sgMat4 mt;

    MESH_BUFFERS(mesh);
    n_bones++;
    LightNValidParallelMatrices();
    n_extras = LightNValidExtras();
    for (i = 0; i < n_extras; i++) {
        Light *light = LightNthValidExtra(i);

        switch (light->kind) {
        case LIGHT_POINT:
            n_lights++;
            XSET_VS_CONSTANT1(VSC_POINT_LIGHTS + i * 3, all_data->elight[i].pos);
            XSET_VS_CONSTANT1(VSC_POINT_LIGHTS + i * 3 + 1, all_data->elight[i].col);
            XSET_VS_CONSTANT1(VSC_POINT_LIGHTS + i * 3 + 2, all_data->elight[i].param);
            break;
        }
    }

    blinn_diffuse[0] = part->diffuse[0] * (1.0f / 120.0f);
    blinn_diffuse[1] = part->diffuse[1] * (1.0f / 120.0f);
    blinn_diffuse[2] = part->diffuse[2] * (1.0f / 120.0f);
    blinn_diffuse[3] = 1.0f;
    blinn_ambient[0] = part->ambient[0] * model3_junk.global_ambient[0] * (1.0f / 120.0f);
    blinn_ambient[1] = part->ambient[1] * model3_junk.global_ambient[1] * (1.0f / 120.0f);
    blinn_ambient[2] = part->ambient[2] * model3_junk.global_ambient[2] * (1.0f / 120.0f);
    blinn_ambient[3] = model3_junk.global_ambient[3];
    XSET_VS_CONSTANT1(VSC_DIFFUSE, blinn_diffuse);
    XSET_VS_CONSTANT1(VSC_AMBIENT, blinn_ambient);
    memset(blinn_nlm, 0, sizeof(blinn_nlm));
    memset(blinn_lcm, 0, sizeof(blinn_lcm));
    LightGetNthViewNLM(blinn_nlm, 0);
    LightGetNthLCM(blinn_lcm, 0);
    D3DXMatrixTranspose((D3DXMATRIX *)blinn_nlm_t, (D3DXMATRIX *)blinn_nlm);
    XSET_VS_CONSTANTS(VSC_LIGHT_DIRS, blinn_nlm_t, 3);
    XSET_VS_CONSTANTS(VSC_LIGHT_COLORS, blinn_lcm, 3);
    SetPartTexture(part);
    shaderSetVertex(SKIN_SHADER(SHADING_BLINN, n_bones, n_lights));
    color = D3DCOLOR_ARGB((int)part->specular[3], (int)part->specular[0], (int)part->specular[1], (int)part->specular[2]);
    LightGetNthViewNHM(mt, 0);
    D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)mt);
    mt[0][0] *= part->blinn_param;
    mt[0][1] *= part->blinn_param;
    mt[0][2] *= part->blinn_param;
    mt[1][0] *= part->blinn_param;
    mt[1][1] *= part->blinn_param;
    mt[1][2] *= part->blinn_param;
    XSET_RS(D3DRS_TEXTUREFACTOR, color);
    XSET_VS_CONSTANTS(VSC_BLINN, mt, 2);
    XSET_RS(D3DRS_SHADEMODE, XD3DSHADE_GOURAUD);
    XSET_TSS(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    XSET_TSS(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    XSET_TSS(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    XSET_TSS(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    XSET_TSS(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    XSET_TSS(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    D3DDevice_SetTexture(1, specular_texture);
    XSET_TSS(1, D3DTSS_COLOROP, XD3DTOP_MULTIPLYADD);
    XSET_TSS(1, D3DTSS_COLORARG0, D3DTA_CURRENT);
    XSET_TSS(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    XSET_TSS(1, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    XSET_TSS(2, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);           /* stage 2, not 1: that is what the program sets */
    XSET_TSS(2, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
    XSET_TSS(1, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    XSET_TSS(1, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    XSET_TSS(1, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    XSET_TSS(1, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    if (drawing_vu0_parts) {
        XSET_RS(D3DRS_ALPHABLENDENABLE, TRUE);
        XSET_RS(D3DRS_SRCBLEND, XD3DBLEND_SRCALPHA);
        XSET_RS(D3DRS_DESTBLEND, XD3DBLEND_INVSRCALPHA);
    }
    XSET_RS(D3DRS_CULLMODE, XD3DCULL_NONE);

    for (j = 0; j < part->n_skeletons; j++) {
        D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)matrices[skeletons[j]]);
        XSET_VS_CONSTANTS(VSC_BONES + j * 3, mt, 3);
    }
    for (j = 0; j < part->n_skeleton_pairs; j++) {
        D3DXMatrixTranspose((D3DXMATRIX *)mt, (D3DXMATRIX *)envelope_matrices[pairs[j]]);
        XSET_VS_CONSTANTS(VSC_BONES + (part->n_skeletons + j) * 3, mt, 3);
    }
    UpdateClusterVertices(part, (IDirect3DVertexBuffer8 *)&mesh->vertex);

    if (mesh->n_indices > 2) {
        D3DDevice_SetStreamSource(0, (IDirect3DVertexBuffer8 *)&mesh->vertex, sizeof(PartVertex));
        D3DDevice_SetIndices((IDirect3DIndexBuffer8 *)&mesh->index, 0);
        D3DDevice_DrawIndexedVertices(XD3DPT_TRIANGLESTRIP, mesh->n_indices, D3D__IndexData);
    }
    if (part->backclip) XSET_RS(D3DRS_CULLMODE, XD3DCULL_NONE);              /* it is so already */
    XSET_TSS(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
}

/* Draws one part by its kind. A part with the curse's texture (SetPartTexture) is followed by taking that away again: no pixel shader, and
   nothing from the second and third texture stage. */
// XBOX 0x00030550
static void DrawPart(Part *part)
{
    switch (part->shading_type) {
    case SHADING_NONE + 1: DrawPartNoLight(part); break;
    case SHADING_LIT + 1: DrawPartLit(part); break;
    case SHADING_PHONG + 1: DrawPartPhong(part); break;
    case SHADING_BLINN + 1: DrawPartBlinn(part); break;
    }
    if (eileen_special_part) {
        eileen_special_part = 0;
        shaderSetPixel(XB_PIXEL_SHADER_NONE);
        XSET_TSS(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        XSET_TSS(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        XSET_TSS(2, D3DTSS_COLOROP, D3DTOP_DISABLE);
        XSET_TSS(2, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    }
}

/* Draws the parts of the model's first list that are not hidden, one after the other as on the PS2 (the PC sorts them by texture first).
   The first loop is what is left of a first pass for the depth alone (update_z_first, which is always 0: model3_env.c): it asks for each part and does
   nothing with the answer. */
// XBOX 0x000305e0 PC 0x00429590
static void DrawParts(Model *model, ModelWork *work)
{
    Part *parts_top = (Part *)((char *)model + model->vu1_parts_offset);
    int n_parts = model->n_vu1_parts;
    Part *part;
    int i;

    MakeData();
    if (model3_env.update_z_first) {
        for (i = 0, part = parts_top; i < n_parts; i++) {
            if (Model3WorkEquipmentFlag(work, part->equipment_id)) {
            }
            part = (Part *)((char *)part + part->size);
        }
    }
    gsSetAlpha(model3_env.vu1_alpha);
    Model3EnvApplyTEST(model3_env.test);
    for (i = 0, part = parts_top; i < n_parts; i++) {
        if (Model3WorkEquipmentFlag(work, part->equipment_id)) DrawPart(part);
        part = (Part *)((char *)part + part->size);
    }
}

/* The same for the second list, the see-through parts. Only the Xbox has it as a function of its own (the name is ours); in the prototype it is
   the DrawParts of model3_vu0.c. */
// XBOX 0x00030670
static void DrawPartsVu0(Model *model, ModelWork *work)
{
    Part *parts_top = (Part *)((char *)model + model->vu0_parts_offset);
    int n_parts = model->n_vu0_parts;
    Part *part;
    int i;

    if (n_parts <= 0) return;
    MakeData();
    if (model3_env.update_z_first) {
        for (i = 0, part = parts_top; i < n_parts; i++) {
            if (Model3WorkEquipmentFlag(work, part->equipment_id)) {
            }
            part = (Part *)((char *)part + part->size);
        }
    }
    gsSetAlpha(model3_env.vu0_alpha);
    Model3EnvApplyTEST(model3_env.test);
    for (i = 0, part = parts_top; i < n_parts; i++) {
        if (Model3WorkEquipmentFlag(work, part->equipment_id)) DrawPart(part);
        part = (Part *)((char *)part + part->size);
    }
}

// XBOX 0x00030700 PC 0x004297c0
void Model3DrawVu1Parts(Model *model, ModelWork *work) { DrawParts(model, work); }

/* The model's second list. In model3_vu0.c on the PS2; here the same drawing code is run over it. */
// XBOX 0x00030710 PC 0x004297d0
void Model3DrawVu0Parts(Model *model, ModelWork *work)
{
    drawing_vu0_parts = 1;
    DrawPartsVu0(model, work);
    drawing_vu0_parts = 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
