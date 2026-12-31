/* sglib/renderer/TErender/model3.c: drawing one skinned model (a character, a weapon, a thing), from the top. sgTERenderDraw calls Model3DrawPre,
   Model3Draw and Model3DrawPost for each.

   Model3Draw goes step by step: what is the same for the whole model (camera, matrices, fog), the bones' matrices, then whether it is on the screen
   at all; then the textures, the lights, and the points that the clusters move; and last the two lists of parts (model3_vu1.c). How the parts are
   blended and tested is what the game has set before (model3_env.c). */
#include "sg_terender.h"
#include "xbox_d3d_sg.h"

/* The scene's fog color as one number, as Direct3D wants it: red, green, blue from the top. ktSetFogColor keeps blue in x and red in z. */
// XBOX 0x0002d810 PC 0x00426d80
static unsigned int UIntFogcol(void)
{
    sgVec4 f;
    int i[4];

    *(ktVec *)f = kt_scene_global_work.current.fog_col;
    sceVu0FTOI0Vector(i, f);
    return i[0] + (i[1] << 8) + (i[2] << 16);
}

/* "skeletons" are bones, here and in all names of this renderer */
int Model3NSkeletons(Model *model) { return model->n_skeletons; }

/* The bones' parents, one byte per bone. In the file each number is doubled; the first call halves them, once (bit 0 of flag). */
// XBOX 0x0002d860 PC 0x00426de0
u8 *Model3SkeletonStructure(Model *model)
{
    u8 *structure = (u8 *)model + model->skeleton_structure_offset;
    int i;
    u8 d;

    if (!(model->flag & 1)) {
        for (i = 0; (u32)i < model->n_skeletons; i++) {
            d = structure[i];
            if (d < 0xfe) d >>= 1;
            structure[i] = d;
        }
        model->flag |= 1;
    }
    return structure;
}

/* Before and after a model: on the PC these two set Direct3D's states up and take the shaders away again. On the Xbox both are empty:
   sgTERenderDraw calls the one empty function that all empty functions of the Xbox program share. */
// XBOX 0x00172250 PC 0x00426e20
void Model3DrawPre(void) {}
// XBOX 0x00172250 PC 0x00427220
void Model3DrawPost(void) {}

/* Which of the model's two lists of parts Model3Draw draws: 2 both, 1 only the first, 0 only the second. Two functions of the game change it
   for the time of a call and set it back to 2: the one at 0xf2580 (game.c) makes it 0, GamePlayObjsRender (0xf2740) makes it 1. Only the Xbox
   has it; the name is ours. */
int model3_draw_parts = MODEL3_DRAW_ALL_PARTS;

/* What holds for all parts of the model. As in the PS2 prototype, and unlike the PC, it first works out the numbers of the PS2's drawing program:
   vsp, from the view to the screen with the fog; vcp, from the view to the space in which a point is tested against the picture's edges (the
   picture is 512 by 448); vcp_gs, the same for the larger space the PS2's graphics chip could draw into (4080 wide and high). Model3BoxClip
   reads the last two. Then the shader's constants: -84 to -81 from the camera's view to the screen, -90 the fog. */
// XBOX 0x0002d8a0 PC 0x00427250
static void MakeParams(void)
{
    float (*vsm)[4] = model3_junk.vsm;
    float nearz = (float)kt_scene_global_work.current.near_clip;
    float farz = (float)kt_scene_global_work.current.far_clip;
    D3DXMATRIX vsm_t;
    float fog[4];

    {
        float (*vsp)[4] = model_common_work->vsp;

        vsp[0][0] = vsm[0][0];
        vsp[0][1] = vsm[1][1];
        vsp[0][2] = vsm[3][2];
        vsp[0][3] = kt_scene_global_work.current.fog_b;
        vsp[1][0] = vsm[2][0];
        vsp[1][1] = vsm[2][1];
        vsp[1][2] = vsm[2][2];
        vsp[1][3] = kt_scene_global_work.current.fog_a;
    }
    {
        float (*p)[4] = model_common_work->vcp;

        p[0][0] = vsm[0][0] * (1.0f / 256.0f);
        p[0][1] = vsm[1][1] * (1.0f / 224.0f);
        p[0][2] = (farz + nearz) / (farz - nearz);
        p[0][3] = 1.0f;
        p[1][0] = 0.0f;
        p[1][1] = 0.0f;
        p[1][2] = farz * nearz * -2.0f / (farz - nearz);
        p[1][3] = 0.0f;
    }
    {
        float (*p)[4] = model_common_work->vcp_gs;

        p[0][0] = vsm[0][0] * (1.0f / 2040.0f);
        p[0][1] = vsm[1][1] * (1.0f / 2040.0f);
        p[0][2] = (farz + nearz) / (farz - nearz);
        p[0][3] = 1.0f;
        p[1][0] = 0.0f;
        p[1][1] = 0.0f;
        p[1][2] = farz * nearz * -2.0f / (farz - nearz);
        p[1][3] = 0.0f;
    }
    D3DXMatrixTranspose(&vsm_t, (D3DXMATRIX *)model3_junk.vsm);
    XSET_VS_CONSTANT4(-84, &vsm_t);
    fog[0] = kt_scene_global_work.current.fog_a;
    fog[1] = kt_scene_global_work.current.fog_b;
    fog[2] = 0.0f;
    fog[3] = 0.0f;
    XSET_VS_CONSTANT1(-90, fog);
    XSET_RS(D3DRS_FOGENABLE, TRUE);
    XSET_RS(D3DRS_FOGCOLOR, model3_junk.fogcol);
}

/* mwm: moves the whole model (the game gives the unit matrix); wsm: from the world to the screen. func_data is not used.
   The camera's position is always 0, 0, 0 (sg_terender.c). At the end the test for depth and alpha is back to the usual one: the game's choice
   counts for one model only. But a model that is not on the screen leaves it as it is. */
// XBOX 0x0002da90 PC 0x004272e0
void Model3Draw(void *model_, void *work_, float mwm[4][4], float wsm[4][4], void *func_data)
{
    Model *model = model_;
    ModelWork *work = work_;

    if (model->id != SG_TE_MODEL_ID) return;

    sgVectorCopy(model3_junk.camera, sgTERenderCameraPosition());
    sgMatrixCopy(model3_junk.wvm, *sgTERenderWorldViewMatrix());
    sgMatrixCopy(model3_junk.vsm, *sgTERenderViewScreenMatrix());
    sceVu0CopyMatrix(model3_junk.wsm, wsm);
    sceVu0InversMatrix(model3_junk.vwm, model3_junk.wvm);
    model3_junk.fogcol = UIntFogcol();
    ModelCommonWorkFlip();
    MakeParams();
    Model3UpdateMatrices(model, work, mwm);
    if (Model3BoxClip(model)) {                 /* not on the screen */
        ModelCommonWorkFlip();
        return;
    }

    Model3UpdateTextures(model, work);
    Model3UpdateEnvelopeMatrices(model, work);
    Model3UpdateLightEnv(model, work);
    Model3UpdateGlobalAmbient();
    Model3UpdateClusters(model, work);
    sgTexManageSync();

    switch (model3_draw_parts) {
    case MODEL3_DRAW_ALL_PARTS:
        Model3DrawVu1Parts(model, work);
        Model3DrawVu0Parts(model, work);
        break;
    case MODEL3_DRAW_VU1_PARTS:
        Model3DrawVu1Parts(model, work);
        break;
    case MODEL3_DRAW_VU0_PARTS:
        Model3DrawVu0Parts(model, work);
        break;
    }

    Model3EnvResetTEST();
    Model3EnvApplyTEST(model3_env.test);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
