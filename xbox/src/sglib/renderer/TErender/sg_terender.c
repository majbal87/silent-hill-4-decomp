/* sglib/renderer/TErender/sg_terender.c: the TE renderer as the game sees it: set the camera, the screen and the drawing states, then
   draw models.
   render_state.cam and render_state.view_world are cleared by sgTERenderInit and never written again: every instruction of the program
   that names an address in render_state is in this file (checked by a scan for those addresses), and Model3Draw, the only caller of
   sgTERenderCameraPosition, only reads. So the camera position the model code gets is always 0, 0, 0, 0. */
#include "sg_terender.h"
#include "xbox_d3d_sg.h"
#include <string.h>

/* 0x358 bytes on the Xbox, whose sgScreen (0x60 bytes) and sgCamera (0x1f8) lack the PC's fields for Direct3D. */
typedef struct sgTERenderState {
    sgScreen scr;                             /* 000 */
    sgCamera cam;                             /* 060  not used: see the top of the file */
    sgMat4 view_screen;                       /* 258 */
    sgMat4 view_world;                        /* 298  only its last row is read, by sgTERenderCameraPosition: see the top of the file */
    sgMat4 world_view;                        /* 2d8 */
    sgMat4 world_screen;                      /* 318 */
} sgTERenderState;                            /* 0x358 bytes */

static sgTERenderState render_state;
/* The PC's te_alpha_is_set (1: the game has chosen a blending formula) is not here: on the Xbox sgTERenderStateSetGS_ALPHA turns Direct3D's
   blending on at once, and no function of this folder reads or sets such a variable. */

// XBOX 0x00031070 PC 0x0042a0d0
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

// XBOX 0x00030d50 PC 0x00429dc0
void sgTERenderStateSetGlobalTexture(sgTexArc *tex_data) { sgModel3SetGlobalTextureDataAddr(tex_data); }
// XBOX 0x00030d60 PC 0x00429dd0
void sgTERenderStateSetScreen(sgScreen *scr) { render_state.scr = *scr; }

// XBOX 0x00030d80 PC 0x00429df0
void sgTERenderStateSetCamera(sgCamera *cam)
{
    sgMat4 vsm;
    sgScreen *scr = &render_state.scr;

    sgCameraGetWorldViewMatrix(cam, render_state.world_view);
    sgMatrixMul(vsm, sgScreenProjectionScreenMatrix(scr), sgCameraViewProjectionMatrix(cam));
    sgMatrixCopy(render_state.view_screen, vsm);
    sgMatrixMul(render_state.world_screen, render_state.view_screen, render_state.world_view);
    ktSetNearClip((int)sgCameraNearZ(cam));
    ktSetFarClip((int)sgCameraFarZ(cam));
    ktSetWorldViewMatrix(render_state.world_view);
    ktSetCrtSize(sgScreenWidth(scr), sgScreenHeight(scr));
    ktSetZBuffMinMax(sgScreenZMin(scr), sgScreenZMax(scr));
    LightUpdateInfoByScene();
}

// XBOX 0x00030e60 PC 0x00429ed0
void sgTERenderStateSetGS_ALPHA(u64 alpha)
{
    Model3EnvSetALPHA(alpha);
    XSET_RS(D3DRS_ALPHABLENDENABLE, TRUE);
}

// XBOX 0x00030e90 PC 0x00429ef0
void sgTERenderStateResetGS_ALPHA(void) { Model3EnvResetALPHA(); }
// XBOX 0x00030ea0 PC 0x00429f00
void sgTERenderStateSetGS_TEST(u64 test) { Model3EnvSetTEST(test); }
// XBOX 0x00030ec0 PC 0x00429f20
void sgTERenderStateResetGS_TEST(void) { Model3EnvResetTEST(); }
// XBOX 0x00030ed0 PC 0x00429f30
void sgTERenderStateSetGS_FBA(u64 fba) { Model3EnvSetFBA(fba); }
// XBOX 0x00030ef0 PC 0x00429f50
void sgTERenderStateResetGS_FBA(void) { Model3EnvResetFBA(); }
// XBOX 0x00030f00 PC 0x00429f60
void sgTERenderStateSetNormalNormalize(int val) { Model3EnvSetNormalizeNormal(val); }
// XBOX 0x00030f10 PC 0x00429f70
void sgTERenderStateResetNormalNormalize(void) { Model3EnvSetNormalizeNormal(0); }
// XBOX 0x00030f20 PC 0x00429f80
void sgTERenderStateSetMultiMap(u32 maptexture_bit) { EileenSpTexBit(maptexture_bit); }
// XBOX 0x00030f30 PC 0x00429f90
void sgTERenderStateSetMultiMapParams(void *mparams) { EileenSpMakePacket(mparams); }

// XBOX 0x00030f40 PC 0x00429fa0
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

// XBOX 0x00031040 PC 0x0042a0a0
sgMat4 *sgTERenderWorldViewMatrix(void) { return &render_state.world_view; }
// XBOX 0x00031050 PC 0x0042a0b0
sgMat4 *sgTERenderViewScreenMatrix(void) { return &render_state.view_screen; }
// XBOX 0x00031060 PC 0x0042a0c0
float *sgTERenderCameraPosition(void) { return render_state.view_world[3]; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
