/* sglib/renderer/SVrender/sg_svrender_vd_vu1.c: makes and draws the shadow volume of one character: the space behind him that his light does not
   reach. sgSVRenderDrawVolumeVU1 (called by sgSVRenderDraw) goes through the meshes of his shadow model and then draws all of them at once.

   SendMeshVU1 makes the volume, a closed body of three parts. It moves a mesh's points to where their bones are, and makes a second set of them,
   pushed away from the light. The triangles that face the light stay where they are: the front. The others are made of the pushed points: the back.
   Along every edge where one of the two triangles faces the light and the other does not, a wall joins front and back: the side.

   DrawVolume counts, in Direct3D's stencil buffer: for each pixel, the volume's faces that lie behind what is already drawn, those wound one way
   up and those wound the other way down. A pixel whose surface lies inside the volume is left with a count, and sf_shadow.c makes it darker.

   On the PS2 the second vector unit ("VU1") did this work, and this file only sent it the meshes. */
#include "sg_renderer.h"
#include "xbox_d3d_sg.h"
#include "gamemain.h"
#include <string.h>

/* ---------------------------------------------------------------- six small functions of the hit shapes that stand here in the program
   (0x2bba0 to 0x2bc30, in front of this file's functions). Five are inline functions of sf_collision.h, which most callers have in place;
   the program's one copy of each is called by functions of sf_cld.c and sf_cldpart.c (built without optimisation), by
   EnemyBattleAttackStart, PlayerWeaponAttack and by functions of the killer's and the twins' files. For those five this file only says where
   the copy stands (`extern __inline` writes it out here), as sg_ik2bsolver.c does for sgMathAbsF. They stand here because the program has them
   here; that they are the header's functions of which the linker kept this file's copy is a guess. */
// XBOX 0x0002bba0
extern __inline void sfCldPartSetType(sfCldPart *part, int type);
// XBOX 0x0002bbc0
extern __inline int sfCldPartType(sfCldPart *part);
// XBOX 0x0002bbe0
extern __inline short sfCldPartKind(sfCldPart *part);
// XBOX 0x0002bc00
extern __inline void sfCldPartSetParent(sfCldPart *part, sgBone *parent);
/* The number of a thing's parts, the sixth of the kind; the header only declares it. sf_cld.c is its only caller. The name is ours. */
// XBOX 0x0002bc20
u32 sfCldObjectNParts(sfCldObject *cld_object) { return cld_object->n_parts; }
// XBOX 0x0002bc30
extern __inline sfCldPart *sfCldObjectPart(sfCldObject *cld_object, u32 idx);

#define VSC_WSM (-90)                         /* the first of VS_SHADOW's four constants for the matrix world to screen: 6 to 9 in vs_shadow.h, which counts from 0 */

/* A mesh of a shadow model. The offsets count from the mesh itself. */
typedef struct sgSVMesh {
    u32 size;                                 /* 00 */
    u32 type;                                 /* 04 */
    u32 bones_offset;                         /* 08  16-bit numbers: one that is not used here, then the bones the mesh hangs on; 0xffff: none */
    u32 pad;                                  /* 0c */
    u32 edges_offset;                         /* 10 */
    u32 n_edges;                              /* 14 */
    u32 polygons_offset;                      /* 18 */
    u32 n_polygons;                           /* 1c */
    u32 vertices_offset;                      /* 20 */
    u32 n_vertices;                           /* 24 */
    u32 normals_offset;                       /* 28  the normals are not used */
    u32 n_normals;                            /* 2c */
} sgSVMesh;
/* what the offsets lead to */
typedef struct sgSVVertex { float pos[3]; short bone4; short pad; } sgSVVertex;       /* bone4: four times the place in the mesh's list of bones */
typedef struct sgSVPolygon { u8 vertex[3]; u8 skip; } sgSVPolygon;                    /* skip: not 0 if it only counts for the sides */
typedef struct sgSVEdge { u8 vertex[2]; u8 polygon[2]; } sgSVEdge;                    /* the two triangles that meet in the edge */

/* What SendMeshVU1 gathers of one model for DrawVolume; not on the PS2. Nothing checks whether a model fits; the most that one in the Xbox's data
   files brings are 1678 points (both sets), 896 triangles and 975 edges. */
typedef struct SVVolume {
    sgVec4 vertices[2048];                    /* 00000  each mesh's points, then the same points pushed away from the light */
    u16 front_indices[0x2000];                /* 08000  the triangles that face the light */
    u16 back_indices[0x2000];                 /* 0c000  the others, made of the pushed points */
    u16 side_indices[0x1000];                 /* 10000  the walls between them: four corners each, where the others have three */
    u16 n_vertices;                           /* 12000 */
    u16 n_front_indices;                      /* 12002 */
    u16 n_back_indices;                       /* 12004 */
    u16 n_side_indices;                       /* 12006 */
    char facing[256];                         /* 12008  for each triangle of the mesh in hand: 1 if it faces the light */
    sgVec4 light_dirs[256];                   /* 12108  for each point of that mesh: the direction from a point light to it */
} SVVolume;                                   /* 0x13108 bytes */

/* Three colors that let one see through, green, blue and brown. Nothing reads them (tools/xbox/refs.py 0x2a307c). Most likely the volume's front, back
   and sides had them when it was made visible for testing. */
static D3DCOLOR volume_colors[3] = { 0x7880f000, 0x784078e0, 0x80402000 };
SVVolume shadow_volume;                       /* Xbox: not static, unlike the PC's: it stands behind all files' variables (0xfa0460) */

/* STAND-IN: four bytes (0xb66838) that nothing uses, and a function that nobody calls, which only mentions them (docs/stand-ins.md) */
static u32 xitop;
static void unused_xitop(void) { xitop = 0; }

static int sv_buffer_page = 0;                /* the buffers are kept twice and used in turn: 0 or 1 */
static IDirect3DVertexBuffer8 *sv_vb[2] = { 0 };
static IDirect3DIndexBuffer8 *sv_front_ib[2] = { 0 };
static IDirect3DIndexBuffer8 *sv_back_ib[2] = { 0 };
static IDirect3DIndexBuffer8 *sv_side_ib[2] = { 0 };

/* On the PS2 these two set up vector unit 1 and load its program. Empty here; sgSVRenderInit and sfShadowSetDrawEnv still call them. */
// XBOX 0x00172250 PC 0x00401000
void sgSVRenderInitVUEnv(void) {}
// XBOX 0x00172250 PC 0x00401000
void sgSVRenderLoadVU1MicroProgram(void) {}

/* Adds one mesh to shadow_volume. n_vertices, n_front_indices and so on count what the meshes before it have put in.
   XBOX, against the PC: a light with a direction pushes the points as far as a point light does, not twice as far, and the side is made of shapes with
   four corners. */
// XBOX 0x0002bc50 PC 0x00424f60
static void SendMeshVU1(sgSVMesh *mesh)
{
    sgSVVertex *vertices = (sgSVVertex *)((char *)mesh + mesh->vertices_offset);
    sgSVEdge *edges = (sgSVEdge *)((char *)mesh + mesh->edges_offset);
    u16 *bones = (u16 *)((char *)mesh + mesh->bones_offset);
    sgSVPolygon *polygons = (sgSVPolygon *)((char *)mesh + mesh->polygons_offset);
    u16 n_new_vertices;
    u16 n_front;
    u16 n_back;
    u16 n_side;
    u32 i;
    int saved_polygon[6];
    int saved_edge[4];
    int saved_skip[2];
    sgVec4 v;                                 /* how far the points are pushed */

    /* three demos without shadows. The PC has only DEMO_PROLOGUE_GHOST here */
    if (DemoPlayFlag() && (GetDemoID() == DEMO_MZ33_GATE || GetDemoID() == DEMO_PROLOGUE_GHOST || GetDemoID() == DEMO_IE24_ARRIVAL)) return;

    /* the points where the bones are, and behind them the same points pushed away from the light: from a point light each in its own direction */
    n_new_vertices = mesh->n_vertices * 2;
    if (sv_work.current_light->type == SG_LIGHT_POINT) {
        for (i = 0; i < mesh->n_vertices; i++) {
            u16 bone = bones[1 + vertices[i].bone4 / 4];

            if (bone != 0xffff) {
                sgMatrixRotTransVector3(shadow_volume.vertices[shadow_volume.n_vertices + i], sv_work.matrices[bone], vertices[i].pos);
                shadow_volume.vertices[shadow_volume.n_vertices + i][3] = 1.0f;
                sgVector3Sub(shadow_volume.light_dirs[i], shadow_volume.vertices[shadow_volume.n_vertices + i], sv_work.current_light->position);
                sgVector3Normalize(shadow_volume.light_dirs[i], shadow_volume.light_dirs[i]);
                sgVector3Scale(v, shadow_volume.light_dirs[i], sv_work.volume_length);
                sgVector3Add(shadow_volume.vertices[mesh->n_vertices + shadow_volume.n_vertices + i],
                             shadow_volume.vertices[shadow_volume.n_vertices + i], v);
            }
        }
    } else {
        sgVector3Scale(v, sv_work.current_light->direction, sv_work.volume_length);
        for (i = 0; i < mesh->n_vertices; i++) {
            u16 bone = bones[1 + vertices[i].bone4 / 4];

            if (bone != 0xffff) {
                sgMatrixRotTransVector3(shadow_volume.vertices[shadow_volume.n_vertices + i], sv_work.matrices[bone], vertices[i].pos);
                shadow_volume.vertices[shadow_volume.n_vertices + i][3] = 1.0f;
                sgVector3Add(shadow_volume.vertices[mesh->n_vertices + shadow_volume.n_vertices + i],
                             shadow_volume.vertices[shadow_volume.n_vertices + i], v);
            }
        }
    }

    n_front = 0;
    n_back = 0;
    if (mesh->n_polygons == 2) {
        /* A mesh of two triangles is taken for the triangles 0, 1, 2 and 0, 3, 1, which meet in the edge 0 to 1, whatever the file says, and only its
           side is drawn. Only one mesh in the game's data has two, in eil.bin, and there the numbers of the corners are wrong. All of it is put back
           at the end. */
        saved_polygon[0] = polygons[0].vertex[0];
        saved_polygon[1] = polygons[0].vertex[1];
        saved_polygon[2] = polygons[0].vertex[2];
        saved_polygon[3] = polygons[1].vertex[0];
        saved_polygon[4] = polygons[1].vertex[1];
        saved_polygon[5] = polygons[1].vertex[2];
        saved_edge[0] = edges[0].vertex[0];
        saved_edge[1] = edges[0].vertex[1];
        saved_edge[2] = edges[0].polygon[0];
        saved_edge[3] = edges[0].polygon[1];
        saved_skip[0] = polygons[0].skip;
        saved_skip[1] = polygons[1].skip;
        polygons[0].vertex[0] = 0;
        polygons[0].vertex[1] = 1;
        polygons[0].vertex[2] = 2;
        polygons[1].vertex[0] = 0;
        polygons[1].vertex[1] = 3;
        polygons[1].vertex[2] = 1;
        edges[0].vertex[0] = 0;
        edges[0].vertex[1] = 1;
        edges[0].polygon[0] = 0;
        edges[0].polygon[1] = 1;
        polygons[0].skip = 1;
        polygons[1].skip = 1;
    }

    /* front and back: a triangle faces the light if the light goes against its normal n */
    for (i = 0; i < mesh->n_polygons; i++) {
        sgVec4 a, b, n;
        float d;

        sgVector3Sub(a, shadow_volume.vertices[polygons[i].vertex[1] + shadow_volume.n_vertices],
                     shadow_volume.vertices[polygons[i].vertex[0] + shadow_volume.n_vertices]);
        sgVector3Sub(b, shadow_volume.vertices[polygons[i].vertex[2] + shadow_volume.n_vertices],
                     shadow_volume.vertices[polygons[i].vertex[0] + shadow_volume.n_vertices]);
        sgVector3Cross(n, a, b);
        if (sv_work.current_light->type == SG_LIGHT_POINT) d = sgVector3Dot(n, shadow_volume.light_dirs[polygons[i].vertex[0]]);
        else d = sgVector3Dot(n, sv_work.current_light->direction);
        shadow_volume.facing[i] = d <= 0.0f ? 1 : 0;
        if (!polygons[i].skip) {
            if (shadow_volume.facing[i] == 1) {
                shadow_volume.front_indices[shadow_volume.n_front_indices + n_front + 0] = polygons[i].vertex[0] + shadow_volume.n_vertices;
                shadow_volume.front_indices[shadow_volume.n_front_indices + n_front + 1] = polygons[i].vertex[1] + shadow_volume.n_vertices;
                shadow_volume.front_indices[shadow_volume.n_front_indices + n_front + 2] = polygons[i].vertex[2] + shadow_volume.n_vertices;
                n_front += 3;
            } else {
                shadow_volume.back_indices[shadow_volume.n_back_indices + n_back + 0] =
                    polygons[i].vertex[0] + shadow_volume.n_vertices + mesh->n_vertices;
                shadow_volume.back_indices[shadow_volume.n_back_indices + n_back + 1] =
                    polygons[i].vertex[1] + shadow_volume.n_vertices + mesh->n_vertices;
                shadow_volume.back_indices[shadow_volume.n_back_indices + n_back + 2] =
                    polygons[i].vertex[2] + shadow_volume.n_vertices + mesh->n_vertices;
                n_back += 3;
            }
        }
    }

    /* the side: four corners for each edge at which the facing changes, wound one way or the other by which of the two triangles faces the light */
    n_side = 0;
    for (i = 0; i < mesh->n_edges; i++) {
        int facing0 = shadow_volume.facing[edges[i].polygon[0]];
        int facing1 = shadow_volume.facing[edges[i].polygon[1]];

        if (facing0 != facing1) {
            if (facing0 < facing1) {
                shadow_volume.side_indices[shadow_volume.n_side_indices + n_side + 0] = edges[i].vertex[0] + shadow_volume.n_vertices;
                shadow_volume.side_indices[shadow_volume.n_side_indices + n_side + 1] = edges[i].vertex[1] + shadow_volume.n_vertices;
                shadow_volume.side_indices[shadow_volume.n_side_indices + n_side + 2] =
                    edges[i].vertex[1] + shadow_volume.n_vertices + mesh->n_vertices;
                shadow_volume.side_indices[shadow_volume.n_side_indices + n_side + 3] =
                    edges[i].vertex[0] + shadow_volume.n_vertices + mesh->n_vertices;
            } else {
                shadow_volume.side_indices[shadow_volume.n_side_indices + n_side + 0] = edges[i].vertex[1] + shadow_volume.n_vertices;
                shadow_volume.side_indices[shadow_volume.n_side_indices + n_side + 1] = edges[i].vertex[0] + shadow_volume.n_vertices;
                shadow_volume.side_indices[shadow_volume.n_side_indices + n_side + 2] =
                    edges[i].vertex[0] + shadow_volume.n_vertices + mesh->n_vertices;
                shadow_volume.side_indices[shadow_volume.n_side_indices + n_side + 3] =
                    edges[i].vertex[1] + shadow_volume.n_vertices + mesh->n_vertices;
            }
            n_side += 4;
        }
    }

    if (mesh->n_polygons == 2) {
        polygons[0].vertex[0] = saved_polygon[0];
        polygons[0].vertex[1] = saved_polygon[1];
        polygons[0].vertex[2] = saved_polygon[2];
        polygons[1].vertex[0] = saved_polygon[3];
        polygons[1].vertex[1] = saved_polygon[4];
        polygons[1].vertex[2] = saved_polygon[5];
        polygons[0].skip = saved_skip[0];
        polygons[1].skip = saved_skip[1];
        edges[0].vertex[0] = saved_edge[0];
        edges[0].vertex[1] = saved_edge[1];
        edges[0].polygon[0] = saved_edge[2];
        edges[0].polygon[1] = saved_edge[3];
    }

    shadow_volume.n_vertices += n_new_vertices;
    shadow_volume.n_front_indices += n_front;
    shadow_volume.n_back_indices += n_back;
    shadow_volume.n_side_indices += n_side;
}

/* Puts what SendMeshVU1 has gathered into Direct3D buffers and draws it into the stencil buffer. Nothing of it shows on the screen. The
   prototype has no such function.
   XBOX: the depth test is taken as it stands; the PC sets it here (on, D3DCMP_GREATEREQUAL). D3DRS_DEPTHCLIPCONTROL is kept and put back although
   nothing here changes it. */
// XBOX 0x0002c320 PC 0x00425700
static void DrawVolume(void)
{
    BYTE *to;
    DWORD z_write, stencil, depth_clip, color_write, alpha_blend, alpha_test, cull;
    D3DXMATRIX wsm;

    /* into the buffers, which are made when they are first needed */
    sv_buffer_page ^= 1;
    if (!sv_vb[sv_buffer_page]) D3DDevice_CreateVertexBuffer(0x10000, &sv_vb[sv_buffer_page]);
    D3DVertexBuffer_Lock(sv_vb[sv_buffer_page], 0, 0, &to, 0);
    memcpy(to, shadow_volume.vertices, shadow_volume.n_vertices * sizeof(sgVec4));
    if (shadow_volume.n_front_indices) {
        if (!sv_front_ib[sv_buffer_page]) D3DDevice_CreateIndexBuffer(0x2000, &sv_front_ib[sv_buffer_page]);
        memcpy(XB_INDEX_DATA(sv_front_ib[sv_buffer_page]), shadow_volume.front_indices, shadow_volume.n_front_indices * sizeof(u16));
    }
    if (shadow_volume.n_back_indices) {
        if (!sv_back_ib[sv_buffer_page]) D3DDevice_CreateIndexBuffer(0x2000, &sv_back_ib[sv_buffer_page]);
        memcpy(XB_INDEX_DATA(sv_back_ib[sv_buffer_page]), shadow_volume.back_indices, shadow_volume.n_back_indices * sizeof(u16));
    }
    if (shadow_volume.n_side_indices) {
        if (!sv_side_ib[sv_buffer_page]) D3DDevice_CreateIndexBuffer(0x2000, &sv_side_ib[sv_buffer_page]);
        memcpy(XB_INDEX_DATA(sv_side_ib[sv_buffer_page]), shadow_volume.side_indices, shadow_volume.n_side_indices * sizeof(u16));
    }

    /* keep the states */
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_ZWRITEENABLE, &z_write);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_STENCILENABLE, &stencil);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_DEPTHCLIPCONTROL, &depth_clip);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_COLORWRITEENABLE, &color_write);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_ALPHABLENDENABLE, &alpha_blend);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_ALPHATESTENABLE, &alpha_test);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_CULLMODE, &cull);

    /* the points, and the shader for them, which needs only the matrix */
    IDirect3DDevice8_SetStreamSource(d3d_device, 0, sv_vb[sv_buffer_page], sizeof(sgVec4));
    D3DXMatrixTranspose(&wsm, (D3DXMATRIX *)sv_work.wsm);
    XSET_VS_CONSTANT4(VSC_WSM, &wsm);
    shaderSetVertex(VS_SHADOW);

    /* change neither the picture nor the depth, only the count */
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ZWRITEENABLE, FALSE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILENABLE, TRUE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_COLORWRITEENABLE, 0);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ALPHABLENDENABLE, FALSE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ALPHATESTENABLE, FALSE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILZFAIL, D3DSTENCILOP_KEEP);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILFAIL, D3DSTENCILOP_KEEP);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILMASK, 0xffffffff);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILWRITEMASK, 0xffffffff);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILREF, 0);

    /* one more for each face wound one way that lies behind what is drawn (ZFAIL) ... */
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_CW);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILZFAIL, D3DSTENCILOP_INCR);
    if (shadow_volume.n_side_indices) {
        IDirect3DDevice8_SetIndices(d3d_device, sv_side_ib[sv_buffer_page], 0);
        IDirect3DDevice8_DrawIndexedPrimitive(d3d_device, D3DPT_QUADLIST, 0, shadow_volume.n_vertices, 0, shadow_volume.n_side_indices / 4);
    }
    if (shadow_volume.n_front_indices) {
        IDirect3DDevice8_SetIndices(d3d_device, sv_front_ib[sv_buffer_page], 0);
        IDirect3DDevice8_DrawIndexedPrimitive(d3d_device, D3DPT_TRIANGLELIST, 0, shadow_volume.n_vertices, 0, shadow_volume.n_front_indices / 3);
    }
    if (shadow_volume.n_back_indices) {
        IDirect3DDevice8_SetIndices(d3d_device, sv_back_ib[sv_buffer_page], 0);
        IDirect3DDevice8_DrawIndexedPrimitive(d3d_device, D3DPT_TRIANGLELIST, 0, shadow_volume.n_vertices, 0, shadow_volume.n_back_indices / 3);
    }

    /* ... and one less for each that is wound the other way */
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_CCW);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILZFAIL, D3DSTENCILOP_DECR);
    if (shadow_volume.n_side_indices) {
        IDirect3DDevice8_SetIndices(d3d_device, sv_side_ib[sv_buffer_page], 0);
        IDirect3DDevice8_DrawIndexedPrimitive(d3d_device, D3DPT_QUADLIST, 0, shadow_volume.n_vertices, 0, shadow_volume.n_side_indices / 4);
    }
    if (shadow_volume.n_front_indices) {
        IDirect3DDevice8_SetIndices(d3d_device, sv_front_ib[sv_buffer_page], 0);
        IDirect3DDevice8_DrawIndexedPrimitive(d3d_device, D3DPT_TRIANGLELIST, 0, shadow_volume.n_vertices, 0, shadow_volume.n_front_indices / 3);
    }
    if (shadow_volume.n_back_indices) {
        IDirect3DDevice8_SetIndices(d3d_device, sv_back_ib[sv_buffer_page], 0);
        IDirect3DDevice8_DrawIndexedPrimitive(d3d_device, D3DPT_TRIANGLELIST, 0, shadow_volume.n_vertices, 0, shadow_volume.n_back_indices / 3);
    }

    /* put the states back */
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ZWRITEENABLE, z_write);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILENABLE, stencil);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_DEPTHCLIPCONTROL, depth_clip);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_COLORWRITEENABLE, color_write);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ALPHABLENDENABLE, alpha_blend);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ALPHATESTENABLE, alpha_test);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, cull);

    shadow_volume.n_vertices = 0;
    shadow_volume.n_front_indices = 0;
    shadow_volume.n_back_indices = 0;
    shadow_volume.n_side_indices = 0;
}

/* Makes and draws the volume of one model. Does nothing while the game draws what comes after the shadows (pcAfterShadowRender): they are on the
   screen by then. */
// XBOX 0x0002c830 PC 0x00425e70
void sgSVRenderDrawVolumeVU1(sgSVModelDataTop *model)
{
    int i;

    if (model->n_meshes == 0) return;
    if (pcAfterShadowRender) return;

    shadow_volume.n_vertices = 0;
    shadow_volume.n_front_indices = 0;
    shadow_volume.n_back_indices = 0;
    shadow_volume.n_side_indices = 0;
    for (i = 0; i < model->n_meshes; i++) {
        if (!pcAfterShadowRender) {
            u32 *mesh_table = (u32 *)((char *)model + model->mesh_table_offset);

            SendMeshVU1((sgSVMesh *)((char *)model + mesh_table[i]));
        }
    }
    DrawVolume();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
