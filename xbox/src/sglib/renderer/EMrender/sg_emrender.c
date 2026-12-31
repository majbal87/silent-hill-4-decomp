/* sglib/renderer/EMrender/sg_emrender.c: the renderer of the rooms as the game sees it: set the camera, the fog and the lights, then draw
   models.
   A model has three groups of blocks: the normal ones, those drawn over them, and the see-through ones. For the room itself the game asks
   for the first two (sgEMRenderDrawVU1Part) and for the third (sgEMRenderDrawVU0Part) at different times. On the PS2 the third group was
   calculated by the other vector unit and sorted by depth; here it is drawn like the rest. Only sgEMRenderDraw, which draws a whole model at
   once (single things in a room, called from many events, and the extra maps of game_multimap.c), still takes the sorted way for the third
   group. Here that cannot work, but no model that is drawn so has see-through blocks: see sg_emrender_vu0.c. */
#include "gamemain.h"           /* gamew, DemoPlayFlag, GetDemoID */
#include "sg_emrender.h"
#include "sg_utility.h"
#include "xbox_d3d_sg.h"
#include "sg_dma.h"
#include <stdio.h>

sgEMRenderWork em_render_work;
u8 pc_em_block_to_skip = EM_SKIP_NONE;                       /* EM_SKIP_... The Xbox has it like the PC, in spite of the name (ours) */

// XBOX 0x00029350 PC 0x00422420
void sgEMRenderStateSetCamera(sgCamera *camera_) { em_render_work.camera = camera_; }
// XBOX 0x00029360 PC 0x00422430
void sgEMRenderStateSetScreen(sgScreen *screen_) { em_render_work.screen = screen_; }
// XBOX 0x00029370 PC 0x00422440
void sgEMRenderStateSetFogEnable(int use_fog) { em_render_work.fog_enable = use_fog; }

/* near_, far_: distances; near_pow, far_pow: how thick the fog is there, 0 to 255. Kept as fog_a and fog_b: what is left of a point's own
   color at distance z is fog_a + fog_b / z. */
// XBOX 0x00029380 PC 0x00422450
void sgEMRenderStateSetFogParam(float near_, u8 near_pow, float far_, u8 far_pow)
{
    float min;
    float max;

    if (far_ == near_) return;
    min = (float)(255 - near_pow) / 255.0f;
    max = (float)(255 - far_pow) / 255.0f;
    em_render_work.fog_a = max - (max - min) * near_ / (near_ - far_);
    em_render_work.fog_b = (max - min) * near_ * far_ / (near_ - far_);
}

/* red, green, blue */
// XBOX 0x00029400 PC 0x004224d0
void sgEMRenderStateSetFogColor(u8 *fog_color) { em_render_work.fog_col = D3DCOLOR_ARGB(0xff, fog_color[0], fog_color[1], fog_color[2]); }

/* the values are those of the PS2's drawing registers */
// XBOX 0x00029430 PC 0x00422500
void sgEMRenderStateSetGS_ALPHA(u64 alpha)
{
    em_render_work.gs_alpha_alter = 1;
    em_render_work.gs_alpha = alpha;
}

// XBOX 0x00029450 PC 0x00422520
void sgEMRenderStateResetGS_ALPHA(void) { em_render_work.gs_alpha_alter = 0; }

// XBOX 0x00029460 PC 0x00422530
void sgEMRenderStateSetGS_TEST(u64 test)
{
    em_render_work.gs_test_alter = 1;
    em_render_work.gs_test = test;
}

// XBOX 0x00029480 PC 0x00422550
void sgEMRenderStateResetGS_TEST(void) { em_render_work.gs_test_alter = 0; }
// XBOX 0x00029490 PC 0x00422560
void sgEMRenderStateSetLightingMode(sgEMLightingMode val) { em_render_work.light_mode_set = val; }

/* up to 8 lights */
// XBOX 0x000294a0 PC 0x00422570
void sgEMRenderStateAddLight(sgLight *light)
{
    sgEMRenderWork *w = &em_render_work;
    int i;

    for (i = 0; i < 8; i++) {
        if (w->lights[i] == 0) {
            w->lights[i] = light;
            return;
        }
    }
}

// XBOX 0x000294d0 PC 0x004225a0
void sgEMRenderStateRemoveLight(sgLight *light)
{
    sgEMRenderWork *w = &em_render_work;
    int i;

    for (i = 0; i < 8; i++) {
        if (w->lights[i] == light) {
            w->lights[i] = 0;
            return;
        }
    }
}

// XBOX 0x00029500 PC 0x004225d0
void sgEMRenderStateRemoveLightAll(void)
{
    sgEMRenderWork *w = &em_render_work;
    memset(w->lights, 0, sizeof(w->lights));
}

// XBOX 0x00029530 PC 0x004225f0
void sgEMRenderStateSetZValueOffset(int d)
{
    sgEMRenderWork *w = &em_render_work;
    w->z_buffer_offset = d;
}

// XBOX 0x00029540 PC 0x00422600
static void SetNormalGSEnv(void)
{
    gsSetTest(em_render_work.gs_test_alter == 0 ? TEST_NEAR_ALPHA : em_render_work.gs_test);
    XSET_RS(D3DRS_FOGENABLE, TRUE);
    XSET_RS(D3DRS_FOGCOLOR, em_render_work.fog_col);
}

// XBOX 0x00029590 PC 0x00422660
static void SetOverDrawGSEnv(void)
{
    gsSetTest(em_render_work.gs_test_alter == 0 ? TEST_NEAR_ALPHA : em_render_work.gs_test);
    XSET_RS(D3DRS_ZWRITEENABLE, FALSE);
}

// XBOX 0x000295d0 PC 0x004226a0
static void SetSortDrawGSEnv(void)
{
    gsSetTest(em_render_work.gs_test_alter == 0 ? TEST_NEAR_NO_Z : em_render_work.gs_test);
}

// XBOX 0x00029610 PC 0x004226e0
void sgEMRenderInit(void)
{
    sgVec4 add_color;

    sgQzero(&em_render_work, sizeof(em_render_work));
    sgVectorSet(add_color, 255.0f, 255.0f, 255.0f, 255.0f);
    sgVectorCopy(em_render_work.light_add_color, add_color);
    sgEMRenderInitVU0Part();
    sgEMRenderInitVU1Part();
}

/* How a point light fades: fully bright at `start`, dark at `end`. Kept in two forms: distance * linear_a + linear_b, which nothing reads, and for
   the drawing programs params[0] / distance + params[1]. */
// XBOX 0x00029660 PC 0x00422730
static void PointLightDataCreate(sgEMPointLight *pdata, sgLight *light)
{
    float a;
    float b;
    float start;
    float end;

    sgVectorCopy(pdata->light_pos, sgLightPosition(light));
    sgVectorCopy(pdata->light_color, sgLightColor(light));
    start = light->start;
    end = light->end;
    a = 1.0f / (start - end);
    pdata->linear_a = a;
    pdata->linear_b = -(a * end);
    b = start / (start - end);
    pdata->params[0] = -(b * end);
    pdata->params[1] = b;
    pdata->radius = end;
    pdata->valid = 0;
}

/* Sorts the game's lights: one ambient, up to 3 with a direction, the rest points. The test for room in point_lights is one too weak (it lets
   a ninth in), but there are only 8 lights. Declared without parameters. The PC calls it with one all the same, the Xbox with none. */
// XBOX 0x000296e0 PC 0x004227b0
static void UpdateLightStatus()
{
    sgLight *light;
    sgLight *directionals[3];
    int n_directionals = 0;
    sgLight *ambient = 0;
    sgEMRenderWork *w = &em_render_work;
    int i;
    sgEMPointLight *pdata;

    w->light_matrix_enable = 0;
    w->n_point_lights = 0;
    if (em_render_work.light_mode == SG_EM_LIGHTING_OFF) return;
    for (i = 0; i < 8; i++) {
        light = w->lights[i];
        if (light == 0) continue;
        if (sgLightGetType(light) == SG_LIGHT_AMBIENT) ambient = light;
        if (sgLightGetType(light) == SG_LIGHT_DIRECTIONAL) {
            if (n_directionals < 3) directionals[n_directionals++] = light;
        }
        if (sgLightGetType(light) == SG_LIGHT_POINT) {
            if (w->n_point_lights <= 8) {
                pdata = &w->point_lights[w->n_point_lights];
                PointLightDataCreate(pdata, light);
                w->n_point_lights++;
            }
        }
    }
    sgMatrixCopy(w->normal_light_matrix, sg_matrix_zero);
    sgMatrixCopy(w->light_color_matrix, sg_matrix_zero);
    if (n_directionals || ambient) w->light_matrix_enable = 1;
    for (i = 0; i < n_directionals; i++) {
        light = directionals[i];
        w->normal_light_matrix[0][i] = -sgLightDirection(light)[0];
        w->normal_light_matrix[1][i] = -sgLightDirection(light)[1];
        w->normal_light_matrix[2][i] = -sgLightDirection(light)[2];
        sgVectorCopy(w->light_color_matrix[i], sgLightColor(light));
    }
    if (ambient) sgVectorCopy(w->light_color_matrix[3], sgLightColor(ambient));
}

/* Everything the drawing files need to know, from the camera, the screen and the model. "local" is the model's own space, "aabb" is for
   the test whether a block is in the picture at all; the clip ratio 7 lets triangles reach far over the picture's edge.
   Unlike the PC: z_buffer_offset is added whole (the PC takes a hundredth of it), and a model stays at its bone in every demo. */
// XBOX 0x00029850 PC 0x00422940
static void UpdateRenderWork(sgEMModel *em_model)
{
    sgEMRenderModelTop *model_top = em_model->model_data;
    sgMat4 wvm;
    sgMat4 vpm;
    sgMat4 wpm;
    sgMat4 aabb_wpm;
    sgMat4 psm;
    sgBone *parent;

    em_render_work.data_version = model_top->version;
    em_render_work.light_mode = em_render_work.light_mode_set;
    if (!(model_top->additional_data & 1)) em_render_work.light_mode = SG_EM_LIGHTING_OFF;
    UpdateLightStatus();
    sgCameraGetWorldProjectionMatrix(em_render_work.camera, aabb_wpm);
    sgCameraGetWorldViewMatrix(em_render_work.camera, wvm);
    sgCameraGetViewProjectionMatrix_XYClipRatio(em_render_work.camera, vpm, 7.0f);
    sgScreenGetProjectionScreenMatrixZoom(em_render_work.screen, psm, 7.0f);
    psm[3][2] += em_render_work.z_buffer_offset;
    sgMatrixMul(wpm, vpm, wvm);
    parent = em_model->parent_bone;
    em_render_work.parent = parent;
    if (parent) {
        sgBoneGetAbsMatrix(parent, em_render_work.local_world);
        sgMatrixMul(wpm, wpm, em_render_work.local_world);
        sgMatrixMul(aabb_wpm, aabb_wpm, em_render_work.local_world);
        em_render_work.local_world[3][3] = 0.0f;
        sgMatrixMul(em_render_work.normal_light_matrix, em_render_work.normal_light_matrix, em_render_work.local_world);
        if (em_render_work.n_point_lights) {
            int i;
            sgMat4 wlm;
            sgEMPointLight *pdata;
            sgMatrixInverse(wlm, em_render_work.local_world);
            for (i = 0; i < em_render_work.n_point_lights; i++) {
                pdata = &em_render_work.point_lights[i];
                sgMatrixRotTransVector3(pdata->light_pos, wlm, pdata->light_pos);
            }
        }
    }
    sgMatrixCopy(em_render_work.aabb_clip_local_projection, aabb_wpm);
    sgMatrixCopy(em_render_work.local_projection, wpm);
    sgMatrixCopy(em_render_work.projection_screen, psm);
    sgMatrixMul(em_render_work.local_screen, psm, wpm);
    em_render_work.matrices = (sgMat4 *)((char *)model_top + model_top->matrices_offset);
    em_render_work.texture_addr[0] = em_model->texture_normal;
    if (em_model->texture_global) em_render_work.texture_addr[1] = em_model->texture_global;
}

/* the blocks of a group hang on the first one, so only that is handed on */
static __inline void DrawNormalGroupBlocks(sgEMDrawGroup *group)
{
    if (group->n_blocks) sgEMRenderBlockVU1Draw((sgEMDrawBlock *)((char *)group + group->block_offsets[0]));
}

static __inline void DrawSortGroupBlocks(sgEMDrawGroup *group)
{
    if (group->n_blocks) sgEMRenderBlockVU0SortDraw((sgEMDrawBlock *)((char *)group + group->block_offsets[0]));
}

// XBOX 0x00029a40 PC 0x00422ba0
void sgEMRenderDraw(sgEMModel *em_model)
{
    sgEMRenderModelTop *model_top = em_model->model_data;
    sgEMDrawGroup *group;

    if (model_top == 0) return;
    if (model_top->type_id != SG_EM_MODEL_TYPE_ID) return;
    UpdateRenderWork(em_model);
    SetNormalGSEnv();
    sgEMRenderPreVU1Draw();
    if (model_top->normal_group_offset) {
        group = (sgEMDrawGroup *)((char *)model_top + model_top->normal_group_offset);
        DrawNormalGroupBlocks(group);
    }
    if (model_top->overdraw_group_offset) {
        SetOverDrawGSEnv();
        group = (sgEMDrawGroup *)((char *)model_top + model_top->overdraw_group_offset);
        DrawNormalGroupBlocks(group);
    }
    if (model_top->transparency_group_offset) {
        sgEMRenderPreVU0Draw();
        SetSortDrawGSEnv();
        group = (sgEMDrawGroup *)((char *)model_top + model_top->transparency_group_offset);
        sgDmaDrawPathWait();
        DrawSortGroupBlocks(group);
    }
}

/* In two scenes of the building one block of the second group is left out (block 4 in scene 23, block 17 in scene 28). The Xbox does this
   like the PC. */
// XBOX 0x00029af0 PC 0x00422c50
void sgEMRenderDrawVU1Part(sgEMModel *em_model)
{
    sgEMRenderModelTop *model_top = em_model->model_data;
    sgEMDrawGroup *group;
    int stage;
    int scene;

    if (model_top == 0) return;
    if (model_top->type_id != SG_EM_MODEL_TYPE_ID) {
        printf("sgEMRender: illigal data\n");
        return;
    }
    UpdateRenderWork(em_model);
    SetNormalGSEnv();
    sgEMRenderPreVU1Draw();
    if (model_top->normal_group_offset) {
        group = (sgEMDrawGroup *)((char *)model_top + model_top->normal_group_offset);
        DrawNormalGroupBlocks(group);
    }
    stage = gamew.stage;
    scene = gamew.scene;
    if (model_top->overdraw_group_offset) {
        SetOverDrawGSEnv();
        group = (sgEMDrawGroup *)((char *)model_top + model_top->overdraw_group_offset);
        if (stage == GAME_STAGE_BUILDING) {
            if (scene == 23) pc_em_block_to_skip = EM_SKIP_4TH;
            else if (scene == 28) pc_em_block_to_skip = EM_SKIP_17TH;
        }
        DrawNormalGroupBlocks(group);
        pc_em_block_to_skip = EM_SKIP_NONE;
    }
}

/* On the PS2 it waits until vector unit 1 has drawn. Empty here. */
// XBOX 0x00172250 PC 0x00401000
void sgEMRenderDrawVU1PartWait(void) {}

/* the see-through blocks, drawn with the code of vector unit 1 (on the PS2: sgEMRenderPreVU0Draw, SetSortDrawGSEnv, DrawSortGroupBlocks) */
// XBOX 0x00029ba0 PC 0x00422d10
void sgEMRenderDrawVU0Part(sgEMModel *em_model)
{
    sgEMRenderModelTop *model_top = em_model->model_data;

    if (model_top == 0) return;
    if (model_top->type_id != SG_EM_MODEL_TYPE_ID) {
        printf("sgEMRender: illigal data\n");
        return;
    }
    UpdateRenderWork(em_model);
    SetNormalGSEnv();
    sgEMRenderPreVU1Draw();
    if (model_top->transparency_group_offset)
        DrawNormalGroupBlocks((sgEMDrawGroup *)((char *)model_top + model_top->transparency_group_offset));
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
