/* sglib/renderer/TErender/model3_sub.c: what is worked out once for a model before its parts are drawn: matrices, lights, and whether
   it is on the screen at all. The prototype's Model3ExecDrawHook is not in the program.
   Model3UpdateEnvelopeMatrices and Model3UpdateLightEnv are handed (model, work) but use less: as in the prototype. */
#include "sg_terender.h"
#include <d3dx8math.h>

typedef struct SkeletonPair { u8 parent_no, child_no; } SkeletonPair;

// XBOX 0x0002e6c0 PC 0x00427df0
void Model3Init(void)
{
    static int initialized;

    if (!initialized) {
        sgVec4 one;

        sgVectorSet(one, 1.0f, 1.0f, 1.0f, 1.0f);
        sgVectorCopy(model3_junk.rgba_max, one);
        sgVectorCopy(model3_junk.global_ambient, one);
        initialized = 1;
    }
    Model3EnvReset();
}

/* every bone's matrix, from the bone to the view. The PC also keeps a transposed copy for its shaders; the Xbox does not. */
// XBOX 0x0002e720 PC 0x00427e60
void Model3UpdateMatrices(Model *model, ModelWork *work, float mwm[4][4])
{
    int n_skeletons = model->n_skeletons;
    sgMat4 *matrices = work->matrices;
    sgMat4 wvm;
    sgMat4 mvm;
    int i;

    sceVu0CopyMatrix(wvm, model3_junk.wvm);
    sceVu0MulMatrix(mvm, wvm, mwm);
    sceVu0MulMatrix(model_common_work->top_skeleton_matrix, mvm, matrices[0]);
    mvm[0][3] = mvm[0][2];
    mvm[1][3] = mvm[1][2];
    mvm[2][3] = mvm[2][2];
    mvm[3][3] = mvm[3][2];
    for (i = 0; i < n_skeletons; i++) {
        sceVu0MulMatrix(model_common_work->skeleton_matrices[i], mvm, matrices[i]);
    }
}

// XBOX 0x0002e7e0 PC 0x00427f50
void Model3UpdateEnvelopeMatrices(Model *model, ModelWork *work)
{
    int n_pairs = model->n_skeleton_pairs;
    sgMat4 *default_pcms = (sgMat4 *)((char *)model + model->default_pcms_offset);
    sgMat4 *skeleton_matrices = model_common_work->skeleton_matrices;
    SkeletonPair *pairs = (SkeletonPair *)((char *)model + model->skeleton_pairs_offset);
    sgMat4 *envelope_matrices = model_common_work->envelope_matrices;
    int i;

    for (i = 0; i < n_pairs; i++) {
        sceVu0MulMatrix(envelope_matrices[i], skeleton_matrices[pairs[i].child_no], default_pcms[i]);
    }
}

/* the lights that reach the model: asked for a ball of 800 around its first bone */
// XBOX 0x0002e840 PC 0x00427fd0
void Model3UpdateLightEnv(Model *model, ModelWork *work)
{
    static float base[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    static float radius = 800.0f;
    float wpos[4];

    sceVu0ApplyMatrix(wpos, model_common_work->top_skeleton_matrix, base);
    sceVu0ApplyMatrix(wpos, model3_junk.vwm, wpos);
    LightUpdateInfoByPos(wpos, radius);
}

// XBOX 0x0002e890 PC 0x00428020
void Model3UpdateGlobalAmbient(void)
{
    *(ktVec *)model3_junk.global_ambient = kt_scene_global_work.current.ambi;
    model3_junk.global_ambient[3] = 1.0f;
}

/* On which sides of the view's pyramid a point lies outside: what the PS2's clip instruction gave. The PC has this as a function of its own
   (0x428060). The Xbox program has none: its instructions stand twice in Model3BoxClip, and between Model3UpdateGlobalAmbient (0x2e890) and
   sgModel3SetTextureDataAddr (0x2eae0) there is no other function. */
static __inline u32 ClipFlags(float *pos)
{
    u32 fc = 0;
    float w = sgMathAbsF(pos[3]);
    float minus_w;

    if (w < pos[0]) fc = CLIP_X_MAX;
    minus_w = -w;
    if (pos[0] < minus_w) fc |= CLIP_X_MIN;
    if (w < pos[1]) fc |= CLIP_Y_MAX;
    if (pos[1] < minus_w) fc |= CLIP_Y_MIN;
    if (w < pos[2]) fc |= CLIP_Z_MAX;
    if (pos[2] < minus_w) fc |= CLIP_Z_MIN;
    return fc;
}

/* Returns 1 if the whole box around the model is outside the view on one side: nothing to draw. As in the PS2 prototype, and unlike the PC, each
   corner is tested twice, against the larger space that the graphics chip can draw into (vcp_gs) and against the view itself (vcp), and all four
   results are kept in model3_junk. */
// XBOX 0x0002e8d0 PC 0x004280e0
int Model3BoxClip(Model *model)
{
    BoxData *box = (BoxData *)((char *)model + model->box_offset);

    float (*lvm)[4];
    float (*vcp)[4];
    float (*vcp_gs)[4];
    u32 fc_and;
    u32 fc_or;
    int i;

    model3_junk.view_clip_and = 0;
    model3_junk.view_clip_or = CLIP_SIDES;
    model3_junk.gs_clip_and = 0;
    model3_junk.gs_clip_or = CLIP_SIDES;
    if (model->box_offset == 0) return 0;
    if (box->pos[0].u32[3] == 0) return 0;
    lvm = model_common_work->skeleton_matrices[0];
    vcp = model_common_work->vcp;
    vcp_gs = model_common_work->vcp_gs;
    fc_and = 0xfff;
    fc_or = 0;
    for (i = 0; i < 8; i++) {
        float *lpos = box->pos[i].fv;
        sgVec4 vpos;
        sgVec4 gpos;
        sgVec4 cpos;
        u32 fc;

        ktVu0ApplyMatrixXYZ1(vpos, lvm, lpos);
        gpos[0] = vcp_gs[0][0] * vpos[0] + vcp_gs[1][0];
        gpos[1] = vcp_gs[0][1] * vpos[1] + vcp_gs[1][1];
        gpos[2] = vcp_gs[0][2] * vpos[2] + vcp_gs[1][2];
        gpos[3] = vcp_gs[0][3] * vpos[3] + vcp_gs[1][3];
        cpos[0] = vcp[0][0] * vpos[0] + vcp[1][0];
        cpos[1] = vcp[0][1] * vpos[1] + vcp[1][1];
        cpos[2] = vcp[0][2] * vpos[2] + vcp[1][2];
        cpos[3] = vcp[0][3] * vpos[3] + vcp[1][3];
        fc = ClipFlags(gpos) << 6 | ClipFlags(cpos);
        fc_and &= fc;
        fc_or |= fc;
    }
    model3_junk.view_clip_and = fc_and & CLIP_SIDES;
    model3_junk.view_clip_or = fc_or & CLIP_SIDES;
    model3_junk.gs_clip_and = (fc_and >> 6) & CLIP_SIDES;
    model3_junk.gs_clip_or = (fc_or >> 6) & CLIP_SIDES;
    if (model3_junk.view_clip_and) return 1;
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
