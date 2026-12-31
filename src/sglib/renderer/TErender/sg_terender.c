/* sglib/renderer/TErender/sg_terender.c: the TE renderer as the game sees it: set the camera, the screen and the drawing states, then
   draw models.
   render_state.cam and render_state.view_world are cleared by sgTERenderInit and never written again: every instruction of the program
   that names an address in render_state is in this file (checked by a scan for those addresses), and Model3Draw, the only caller of
   sgTERenderCameraPosition, only reads. So the camera position the model code gets is always 0, 0, 0, 0. */
#include "sg_terender.h"
#include <string.h>

typedef struct sgTERenderState {
    sgScreen scr;                             /* 000 */
    sgCamera cam;                             /* 0a0  not used: see the top of the file */
    sgMat4 view_screen;                       /* 330 */
    sgMat4 view_world;                        /* 370  only its last row is read, by sgTERenderCameraPosition: see the top of the file */
    sgMat4 world_view;                        /* 3b0 */
    sgMat4 world_screen;                      /* 3f0 */
} sgTERenderState;                            /* 0x430 bytes */

static sgTERenderState render_state;
int te_alpha_is_set = 0;                          /* 0xf8d610  PC, 1: the game has chosen a blending formula. model3_vu1.c reads it
                                                     and sets it back to 0 after each list of parts */

// PC 0x0042a0d0
void sgTERenderInit(void)
{
    sgCamera cam;
    sgScreen scr;

    ktInitScene();
    ModelCommonWorkInit();
    SpecularMappingInit();
    Model3Init();
    memset(&render_state, 0, sizeof(render_state));
    sgTERenderLightInit();
    sgCameraConstruct(&cam);
    sgScreenConstruct(&scr);
    sgTERenderStateSetScreen(&scr);
    sgTERenderStateSetCamera(&cam);
    Model3Vu1InitialzeData();
    Model3EnvReset();
    ktSetFogColor(0.0f, 0.0f, 0.0f);
    ktSetFogNearFar(65000, 65001);
}

// PC 0x00429dc0
void sgTERenderStateSetGlobalTexture(sgTexArc *tex_data) { sgModel3SetGlobalTextureDataAddr(tex_data); }
// PC 0x00429dd0
void sgTERenderStateSetScreen(sgScreen *scr) { render_state.scr = *scr; }

// PC 0x00429df0
void sgTERenderStateSetCamera(sgCamera *cam)
{
    sgMat4 vsm;
    sgScreen *scr = &render_state.scr;

    sgCameraGetWorldViewMatrix(cam, render_state.world_view);
    sgMatrixMul(vsm, sgScreenProjectionScreenMatrixD3D(scr), sgCameraViewProjectionMatrix(cam));
    sgMatrixCopy(render_state.view_screen, vsm);
    sgMatrixMul(render_state.world_screen, render_state.view_screen, render_state.world_view);
    ktSetNearClip((int)sgCameraNearZ(cam));
    ktSetFarClip((int)sgCameraFarZ(cam));
    ktSetWorldViewMatrix(render_state.world_view);
    ktSetCrtSize(sgScreenWidth(scr), sgScreenHeight(scr));
    ktSetZBuffMinMax(sgScreenZMin(scr), sgScreenZMax(scr));
    LightUpdateInfoByScene();
}

// PC 0x00429ed0
void sgTERenderStateSetGS_ALPHA(u64 alpha)
{
    Model3EnvSetALPHA(alpha);
    te_alpha_is_set = 1;
}

// PC 0x00429ef0
void sgTERenderStateResetGS_ALPHA(void) { Model3EnvResetALPHA(); }
// PC 0x00429f00
void sgTERenderStateSetGS_TEST(u64 test) { Model3EnvSetTEST(test); }
// PC 0x00429f20
void sgTERenderStateResetGS_TEST(void) { Model3EnvResetTEST(); }
// PC 0x00429f30
void sgTERenderStateSetGS_FBA(u64 fba) { Model3EnvSetFBA(fba); }
// PC 0x00429f50
void sgTERenderStateResetGS_FBA(void) { Model3EnvResetFBA(); }
// PC 0x00429f60
void sgTERenderStateSetNormalNormalize(int val) { Model3EnvSetNormalizeNormal(val); }
// PC 0x00429f70
void sgTERenderStateResetNormalNormalize(void) { Model3EnvSetNormalizeNormal(0); }
// PC 0x00429f80
void sgTERenderStateSetMultiMap(u32 maptexture_bit) { EileenSpTexBit(maptexture_bit); }
// PC 0x00429f90
void sgTERenderStateSetMultiMapParams(void *mparams) { EileenSpMakePacket(mparams); }

// PC 0x00429fa0
void sgTERenderDraw(sgTEModel *model)
{
    static __int64 mask[2] = { -1, -1 };
    ModelWork work;
    u64 flag[2];

    if (model == 0) return;
    if (model->model == 0) return;
    if (model->texture == 0) return;
    if (model->matrices == 0) return;
    memset(&work, 0, sizeof(work));
    work.id = 0xfffe0003;
    work.matrices = model->matrices;
    work.cluster_weights = model->weights;
    work.crops = model->tex_crops;
    work.texture_load_func = model->texture_load_func;
    if (model->equip_flag) {
        flag[0] = model->equip_flag;
        flag[1] = 0;
        Model3WorkSetEquipmentFlagMulti(&work, *(u_long128 *)mask, *(u_long128 *)flag);
    }
    sgModel3SetTextureDataAddr(model->texture);
    if (model->texture_global) sgModel3SetGlobalTextureDataAddr(model->texture_global);
    sgTERenderLightUpdateByPos(model);
    Model3DrawPre();
    Model3Draw(model->model, &work, sg_matrix_unit, render_state.world_screen, 0);
    Model3DrawPost();
}

// PC 0x0042a0a0
sgMat4 *sgTERenderWorldViewMatrix(void) { return &render_state.world_view; }
// PC 0x0042a0b0
sgMat4 *sgTERenderViewScreenMatrix(void) { return &render_state.view_screen; }
// PC 0x0042a0c0
float *sgTERenderCameraPosition(void) { return render_state.view_world[3]; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
