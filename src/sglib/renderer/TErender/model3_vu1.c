/* sglib/renderer/TErender/model3_vu1.c: drawing the parts of a model. On the PS2 this file fed the second vector unit ("VU1") with
   packets; the PC version sets up Direct3D's vertex shaders with the same numbers and draws the parts itself. The PC has no
   model3_vu0.c: the parts that file drew (n_vu0_parts) go through this one too, see Model3DrawVu0Parts.

   For each of the two lists DrawParts sets what is the same for all its parts, sorts them by texture and draws them (DrawPart). A part has one kind
   of surface (shading_type), one material and one texture, and consists of meshes: pieces that hang on no more bones than a shader can take.

   The vertex shaders' constants: 4 fog, 10 to 13 view to screen (both from MakeParams, model3.c); 5 to 7 the highlight, 8 and 9 the material; 14 to
   16 the parallel lights' directions, 18 to 20 their colors; from 22 on three for each point light; from 34 on three for each bone. */
#include "sg_terender.h"
#include "pc_d3d.h"
#include "pc_preload.h"
#include "eileen.h"
#include <d3dx8math.h>
#include <string.h>

/* what DrawPart calls `shading`: Part.shading_type less one. Also the family of vertex shaders (SKIN_SHADER) */
#define SHADING_NONE        0                   /* no light: the texture as it is */
#define SHADING_LIT         1
#define SHADING_PHONG       2                   /* lit, with a highlight (phong_param_a and _b: how strong, and what is added everywhere) */
#define SHADING_BLINN       3                   /* lit, with a highlight from specular_texture (blinn_param: how small it is) */
#define SKIN_EILEEN_CURSE   4                   /* only a family of shaders: SHADING_PHONG with a second texture */

/* shader constants: the first one of each group */
#define VSC_PHONG           5
#define VSC_BLINN           6
#define VSC_DIFFUSE         8
#define VSC_AMBIENT         9
#define VSC_LIGHT_DIRS      14
#define VSC_LIGHT_COLOURS   18
#define VSC_POINT_LIGHTS    22                  /* three each: place, color, falloff */
#define VSC_BONES           34                  /* three each */

/* one part of a model, as it lies in the model file */
typedef struct Part {
    u32 size;                                 /* 00  to the next part */
    u32 type;                                 /* 04 */
    u32 packet_offset;                        /* 08  on the PC to a pcFileMeshTable (pc_preload.h) */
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
    u8 shading_type;                          /* 40  1 to 4 */
    u8 specular_pos;                          /* 41 */
    u8 equipment_id;                          /* 42  the bit that hides it: Model3WorkEquipmentFlag */
    u8 hoge[1];                               /* 43 */
    u8 backclip;                              /* 44  without effect on the PC: DrawPart always draws both sides */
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

/* The numbers the PS2's drawing program was given. The PC still fills many of them in (MakeData), but reads only the point lights in elight back. */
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

/* PC only: one point of a mesh, as it lies in the vertex buffer (decl_skin in d3d_vshader.c). Only the place and the texture coordinates are touched
   here. */
typedef struct PartVertex {
    float pos[3];                             /* 00  shader register v0 */
    float normal[3];                          /* 0c  v1 */
    float u, v;                               /* 18  v2 */
    float v3[4];                              /* 20  v3  up to four bones: where each one's matrix stands among the shader's constants */
    float v4[4];                              /* 30  v4  their weights */
} PartVertex;                                 /* 0x40 bytes */
typedef struct ClusterData { u16 src, dst, n; } ClusterData;      /* n cluster nodes from `src` on go to the points from `dst` on */

/* the number of a vertex shader for models: kind SHADING_..., bones per point 1 to 4, point lights 0 to 4 (shaderSetVertex in pc/d3d_vshader.c) */
#define SKIN_SHADER(kind, bones, lights) (((0x300000 | (kind)) << 4 | (bones)) << 4 | (lights))

/* all but the three of all_data are PC only */
static int all_data_page;                     /* which of the two in all_data_db is used: they take turns */
static Part *sorted_parts[32][100] = { 0 };   /* the parts to draw, by the texture position they use */
static AllData all_data_db[2] = { 0 };
static sgMat4 parallel_lcm = { 0 };           /* the first parallel lights' colors */
static sgMat4 parallel_nlm = { 0 };           /* and directions */
static PartVertex crop_vertices[1024] = { 0 };        /* a mesh's points with their texture coordinates moved */
static AllData *all_data = 0;
static sgMat4 part_matrices[50] = { 0 };      /* the part's bone matrices, then its pair matrices */
static sgMat4 parallel_nlm_t = { 0 };         /* the directions, transposed for the shader */
static int n_sorted_parts[32] = { 0 };        /* how many stand in each row of sorted_parts */
static int drawing_vu0_parts = 0;             /* 1 while the model's second list of parts is drawn */
static int eileen_special_part = 0;           /* 1 if the texture now set is one of eileen_special */
static int n_point_lights = 0;
static float reflection_dir[3] = { 0 };       /* the half vector of the highlight */
static float reflection_brightness = 0;

/* does nothing on the PC but remember that it was called */
static void InitData(void)
{
    static int initialized = 0;

    if (!initialized) initialized = 1;
}

/* Fills in the numbers for the PS2's drawing program, for the model in hand. */
// PC 0x00428440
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
    Q c;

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
    LightGetReflectionColor(c.fv);
    sdraw->tex0.u64[0] = tex0;
    sdraw->reflection_color = c;
    bdraw->tex0.u64[0] = tex0;
    bdraw->reflection_color = c;
    bdraw->fogcol.u64[0] = fogcol;
}

/* ORDER: these two stand behind InitData */
static int eileen_special = 0;                /* one bit per texture position that gets the second texture: the marks of the curse on Eileen */
static int n_crop_vertices = 0;               /* PC only: how many points stand in crop_vertices; 0: draw from the buffer */

/* On the PS2 it builds the packet for Eileen's special texture from the parameters. Empty on the PC:
   sgTERenderStateSetMultiMapParams still calls it. */
// PC 0x00401000
void EileenSpMakePacket(void *mparams) {}
// PC 0x00428720
void EileenSpTexBit(int texbit) { eileen_special = texbit; }

static int texture_now = -1;                  /* PC only: the texture position whose texture is set in Direct3D; -1: none */

/* PC only: the next part must set its texture again. */
// PC 0x00428730
void Model3Vu1ResetTexture(void) { texture_now = -1; }

static void SetPartTexture(Part *part);

/* PC only: draws one part, mesh by mesh. Its shading decides which vertex shaders draw it and what they are given (SHADING_... above). With
   SHADING_PHONG, a part whose texture position is marked in eileen_special gets Eileen's second texture and a pixel shader for it.
   PIXEL_SHADER_EILEEN takes the second texture away from the first. The two of pcSetFadeColor, which makes the whole model see-through, are left alone
   where they are in use. */
// PC 0x004287f0
void DrawPart(Part *part)
{
    sgMat4 *matrices = model_common_work->skeleton_matrices_t;
    sgMat4 *envelope_matrices = model_common_work->envelope_matrices_t;
    u16 *skeletons = (u16 *)((char *)part + part->skeletons_offset);
    u16 *pairs = (u16 *)((char *)part + part->skeleton_pairs_offset);
    int shading;
    pcFileMeshTable *table;
    int n_meshes;
    pcFileMesh *meshes;
    int n_lights;
    u32 i;
    int m;
    sgVec4 diffuse;
    sgVec4 specular;
    sgVec4 ambient;
    sgMat4 nhm;

    switch (part->shading_type) {
    case 1: shading = SHADING_NONE; break;
    case 2: shading = SHADING_LIT; break;
    case 3: shading = SHADING_PHONG; break;
    case 4: shading = SHADING_BLINN; break;
    }

    table = (pcFileMeshTable *)((char *)part + part->packet_offset);      /* on the PC the part's "packet" is its list of meshes */
    n_meshes = table->n_meshes;
    meshes = (pcFileMesh *)((char *)table + table->meshes_offset);

    /* the part's matrices, the bones' first and then the pairs': the meshes' bone numbers count through this table */
    for (i = 0; i < part->n_skeletons; i++) memcpy(part_matrices[i], matrices[skeletons[i]], sizeof(sgMat4));
    for (i = 0; i < part->n_skeleton_pairs; i++)
        memcpy(part_matrices[part->n_skeletons + i], envelope_matrices[pairs[i]], sizeof(sgMat4));

    /* the material, for the vertex shaders. In the file 128 stands for 1 */
    if (shading) {
        n_lights = n_point_lights;
        diffuse[0] = part->diffuse[0] * (1.0f / 128.0f);
        diffuse[1] = part->diffuse[1] * (1.0f / 128.0f);
        diffuse[2] = part->diffuse[2] * (1.0f / 128.0f);
        diffuse[3] = 1.0f;
        ambient[0] = model3_junk.global_ambient[0] * part->ambient[0] * (1.0f / 128.0f);
        ambient[1] = model3_junk.global_ambient[1] * part->ambient[1] * (1.0f / 128.0f);
        ambient[2] = model3_junk.global_ambient[2] * part->ambient[2] * (1.0f / 128.0f);
        ambient[3] = model3_junk.global_ambient[3];
        IDirect3DDevice8_SetVertexShaderConstant(d3d_device, VSC_DIFFUSE, diffuse, 1);
        IDirect3DDevice8_SetVertexShaderConstant(d3d_device, VSC_AMBIENT, ambient, 1);
        if (shading == SHADING_PHONG) {
            specular[0] = reflection_dir[0] * part->phong_param_a * reflection_brightness * (1.0f / 255.0f);
            specular[1] = reflection_dir[1] * part->phong_param_a * reflection_brightness * (1.0f / 255.0f);
            specular[2] = reflection_dir[2] * part->phong_param_a * reflection_brightness * (1.0f / 255.0f);
            specular[3] = reflection_brightness * part->phong_param_b * (1.0f / 255.0f);
            IDirect3DDevice8_SetVertexShaderConstant(d3d_device, VSC_PHONG, specular, 1);
        }
    } else {
        n_lights = 0;
    }

    /* the texture, and how it is mixed with the light and the highlight */
    SetPartTexture(part);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
    if (te_alpha_is_set) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ALPHABLENDENABLE, TRUE);
    if (shading == SHADING_NONE) {
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    }
    if (shading == SHADING_LIT) {
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    }
    if (shading == SHADING_PHONG) {
        if (eileen_special && eileen_special_part) {
            d3dSetTexture(d3d_device, 1, eileen_special_texture);
            shaderSetPixel(PIXEL_SHADER_EILEEN);
            IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ALPHATESTENABLE, FALSE);
        } else {
            d3dSetTexture(d3d_device, 1, NULL);
            if (pixel_shader_now != PIXEL_SHADER_FADE && pixel_shader_now != PIXEL_SHADER_FADE_TEXTURE) shaderSetPixel(PIXEL_SHADER_NONE);
            IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, D3DTOP_MODULATECOLOR_ADDALPHA);
            IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLORARG1, D3DTA_CURRENT);
            IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
            IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        }
    }
    if (shading == SHADING_BLINN) {
        D3DCOLOR color = D3DCOLOR_ARGB((int)part->specular[3], (int)part->specular[0], (int)part->specular[1], (int)part->specular[2]);

        LightGetNthViewNHM(nhm, 0);
        D3DXMatrixTranspose((D3DXMATRIX *)nhm, (D3DXMATRIX *)nhm);
        nhm[0][0] *= part->blinn_param;
        nhm[0][1] *= part->blinn_param;
        nhm[0][2] *= part->blinn_param;
        nhm[1][0] *= part->blinn_param;
        nhm[1][1] *= part->blinn_param;
        nhm[1][2] *= part->blinn_param;
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, color);
        IDirect3DDevice8_SetVertexShaderConstant(d3d_device, VSC_BLINN, nhm, 2);
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        IDirect3DDevice8_SetTexture(d3d_device, 1, (IDirect3DBaseTexture8 *)specular_texture);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 1, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 1, D3DTSS_COLOROP, D3DTOP_MULTIPLYADD);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 1, D3DTSS_COLORARG0, D3DTA_CURRENT);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 1, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    }

    /* the parts of the second list are see-through */
    if (drawing_vu0_parts) {
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ALPHABLENDENABLE, TRUE);
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    }
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);

    for (m = 0; m < n_meshes; m++) {
        pcFileMesh *mesh = &meshes[m];
        IDirect3DIndexBuffer8 **ib;           /* both point into the mesh: the buffers' addresses are kept in the model's data */
        IDirect3DVertexBuffer8 **vb;
        int n_bones = mesh->n_bones;
        DWORD id;

        if (shading == SHADING_PHONG) {
            if (eileen_special && eileen_special_part) id = SKIN_SHADER(SKIN_EILEEN_CURSE, n_bones, n_lights);
            else id = SKIN_SHADER(SHADING_PHONG, n_bones, n_lights);
        } else {
            id = SKIN_SHADER(shading, n_bones, n_lights);
        }
        shaderSetVertex(id);

        /* the matrices of the bones that this mesh hangs on */
        {
            int *bone = (int *)((char *)mesh + mesh->bones_offset);
            int k;

            for (k = 0; k < PC_FILE_MESH_BONES; k++) {
                if (bone[k] != -1) IDirect3DDevice8_SetVertexShaderConstant(d3d_device, VSC_BONES + k * 3, part_matrices[bone[k]], 3);
            }
        }

        /* Makes the two buffers if they are not there yet (see pc_preload.h). MATCH: each call ends by writing the buffer's address to where it has
           just read it from. */
        ib = &mesh->index.ib;
        pcFileMeshGetIndexBuffer(mesh, ib);
        vb = &mesh->vertex.vb;
        pcFileMeshGetVertexBuffer(mesh, vb);

        {
            /* the points the clusters have moved (Model3UpdateClusters) go into the vertex buffer */
            int n_cluster_data = part->n_cluster_data;

            if (n_cluster_data) {
                ClusterData *cluster_data_top = (ClusterData *)((char *)part + part->cluster_data_offset);
                float (*cluster_nodes)[4] = model3_junk.cluster_nodes;
                BYTE *to;
                int k;

                d3dBufferLock(*vb, 0, 0, &to, 0);
                for (k = 0; k < n_cluster_data; k++) {
                    u32 src = cluster_data_top[k].src;
                    u32 dst = cluster_data_top[k].dst;
                    u32 n = cluster_data_top[k].n;
                    u32 j;

                    for (j = 0; j < n; j++) memCopyFast(to + (dst + j) * sizeof(PartVertex), cluster_nodes[src + j], 12);
                }
                d3dBufferUnlock(*vb);
            }
        }

        {
            /* An animated texture shows one part of its picture (see sgModelDefaultTextureLoad). The mesh's texture coordinates are
               then moved to where that part begins, in a copy of its points, and the mesh is drawn from the copy. Coordinates
               that span about a quarter of the picture are first brought to exactly a quarter. */
            int text_pos = *(u16 *)((char *)part + part->text_pos_indices_offset);
            Model3TextPosParam *param = &model_common_work->text_pos_params[text_pos];

            if (param->has_crop) {
                sgVec4 crop;                  /* only the first two numbers are ever put in: where the part begins */
                float max_u, max_v, min_u, min_v;
                PartVertex *v;
                int k;

                crop[0] = param->crop[0];
                crop[1] = param->crop[1];
                max_u = max_v = 0.0f;
                min_u = min_v = 2.0f;
                d3dBufferLock(*vb, 0, 0, (BYTE **)&v, 0);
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

                    memCopyFast(&crop_vertices[k], v, sizeof(PartVertex));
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
                d3dBufferUnlock(*vb);
            }
        }

        if (mesh->n_indices > 2) {
            if (n_crop_vertices) {
                BYTE *indices;

                d3dBufferLock((IDirect3DVertexBuffer8 *)*ib, 0, mesh->n_indices, &indices, 0);
                d3dBufferUnlock((IDirect3DVertexBuffer8 *)*ib);       /* BUG (original): the address is used after it. No harm is known */
                IDirect3DDevice8_DrawIndexedPrimitiveUP(d3d_device, D3DPT_TRIANGLESTRIP, 0, n_crop_vertices, mesh->n_indices - 2, indices,
                    D3DFMT_INDEX16, crop_vertices, sizeof(PartVertex));
            } else {
                d3dSetStreamSource(d3d_device, 0, *vb, sizeof(PartVertex));
                d3dSetIndices(d3d_device, *ib, 0);
                IDirect3DDevice8_DrawIndexedPrimitive(d3d_device, D3DPT_TRIANGLESTRIP, 0, mesh->n_vertices, 0, mesh->n_indices - 2);
            }
        }
        n_crop_vertices = 0;
    }

    if (part->backclip) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);     /* it is so already */

    /* put the texture stages back */
    if (shading == SHADING_NONE) {
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, D3DTOP_DISABLE);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    }
    if (shading == SHADING_LIT) {
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, D3DTOP_DISABLE);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    }
    if (shading == SHADING_PHONG) {
        if (eileen_special_part && eileen_special) {
            d3dSetTexture(d3d_device, 1, NULL);
            shaderSetPixel(PIXEL_SHADER_NONE);
        } else {
            if (pixel_shader_now != PIXEL_SHADER_FADE && pixel_shader_now != PIXEL_SHADER_FADE_TEXTURE) shaderSetPixel(PIXEL_SHADER_NONE);
            IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, D3DTOP_DISABLE);
            IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
            IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLORARG2, D3DTA_CURRENT);
            IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        }
    }
    if (shading == SHADING_BLINN) {
        d3dSetTexture(d3d_device, 1, NULL);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, D3DTOP_DISABLE);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 1, D3DTSS_COLORARG2, D3DTA_CURRENT);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 1, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        IDirect3DDevice8_SetTextureStageState(d3d_device, 1, D3DTSS_ALPHAARG2, D3DTA_CURRENT);
    }
}

/* PC only: draws the parts that DrawParts has sorted, and with that the game's choice of blending is used up. */
// PC 0x00429530
static void DrawSortedParts(void)
{
    int i;
    int j;

    for (i = 0; i < 32; i++) {
        if (n_sorted_parts[i]) {
            int n = n_sorted_parts[i];

            for (j = 0; j < n; j++) DrawPart(sorted_parts[i][j]);
        }
    }
    te_alpha_is_set = 0;
}

/* Sets what is the same for all the parts of one list (blending and pixel test, the lights as numbers for the vertex shaders), sorts
   the parts that are not hidden by the texture position they use, and draws them. On the PS2 each part was drawn at once.
   Spot lights are left out. If there were one among the lights, the point lights behind it would get the wrong constants, for i counts it and
   n_point_lights does not; but the game never gives this renderer a spot light (sf_light.c). */
// PC 0x00429590
static void DrawParts(Model *model, ModelWork *work)
{
    Part *parts_top;
    Part *part;
    int n_parts;
    int n_extras;
    int i;

    if (drawing_vu0_parts) {
        parts_top = (Part *)((char *)model + model->vu0_parts_offset);
        n_parts = model->n_vu0_parts;
        if (n_parts <= 0) return;
    } else {
        parts_top = (Part *)((char *)model + model->vu1_parts_offset);
        n_parts = model->n_vu1_parts;
    }
    MakeData();

    if (drawing_vu0_parts) {
        gsSetAlpha(model3_env.vu0_alpha);
        Model3EnvApplyTEST(model3_env.test);
    } else {
        gsSetAlpha(model3_env.vu1_alpha);
        Model3EnvApplyTEST(model3_env.test);
    }

    /* the lights */
    reflection_brightness = LightReflectionBrightness();
    n_extras = LightNValidExtras();
    n_point_lights = 0;
    for (i = 0; i < n_extras; i++) {
        switch (LightNthValidExtra(i)->kind) {
        case LIGHT_POINT:
            n_point_lights++;
            IDirect3DDevice8_SetVertexShaderConstant(d3d_device, VSC_POINT_LIGHTS + i * 3, all_data->elight[i].pos, 1);
            IDirect3DDevice8_SetVertexShaderConstant(d3d_device, VSC_POINT_LIGHTS + 1 + i * 3, all_data->elight[i].col, 1);
            IDirect3DDevice8_SetVertexShaderConstant(d3d_device, VSC_POINT_LIGHTS + 2 + i * 3, all_data->elight[i].param, 1);
            break;
        }
    }

    memset(parallel_nlm, 0, sizeof(parallel_nlm));
    memset(parallel_lcm, 0, sizeof(parallel_lcm));
    LightGetNthViewNLM(parallel_nlm, 0);
    LightGetNthLCM(parallel_lcm, 0);
    D3DXMatrixTranspose((D3DXMATRIX *)parallel_nlm_t, (D3DXMATRIX *)parallel_nlm);
    IDirect3DDevice8_SetVertexShaderConstant(d3d_device, VSC_LIGHT_DIRS, parallel_nlm_t, 3);
    IDirect3DDevice8_SetVertexShaderConstant(d3d_device, VSC_LIGHT_COLOURS, parallel_lcm, 3);
    /* the fourth column is the half vector (UpdateReflections, light.c) */
    reflection_dir[0] = parallel_nlm[0][3];
    reflection_dir[1] = parallel_nlm[1][3];
    reflection_dir[2] = parallel_nlm[2][3];

    memset(n_sorted_parts, 0, sizeof(n_sorted_parts));
    for (i = 0, part = parts_top; i < n_parts; i++) {
        if (Model3WorkEquipmentFlag(work, part->equipment_id)) {
            int text_pos = *(u16 *)((char *)part + part->text_pos_indices_offset);
            sorted_parts[text_pos][n_sorted_parts[text_pos]++] = part;
        }
        part = (Part *)((char *)part + part->size);
    }
    DrawSortedParts();
}

// PC 0x004297c0
void Model3DrawVu1Parts(Model *model, ModelWork *work) { DrawParts(model, work); }

/* The model's second list, the see-through parts. In model3_vu0.c on the PS2; here the same drawing code is run over it. */
// PC 0x004297d0
void Model3DrawVu0Parts(Model *model, ModelWork *work)
{
    drawing_vu0_parts = 1;
    DrawParts(model, work);
    drawing_vu0_parts = 0;
}

/* PC only: sets the texture and the repeat mode of the part's (first) texture position. A texture that was made with a color table goes before the
   bare picture. */
// PC 0x00428740
static void SetPartTexture(Part *part)
{
    int text_pos = *(u16 *)((char *)part + part->text_pos_indices_offset);
    Model3TextPosParam *param = &model_common_work->text_pos_params[text_pos];

    if (texture_now != text_pos) {
        texture_now = text_pos;
        if (param->texture) d3dSetTexture(d3d_device, 0, param->texture);
        if (param->clut) d3dSetTexture(d3d_device, 0, param->clut);
        gsSetClamp(param->clamp);
    }
    if (eileen_special) eileen_special_part = (1 << text_pos & eileen_special) != 0;
}

// PC 0x004287d0
void Model3Vu1InitialzeData(void) { InitData(); }
