/* sglib/renderer/TErender/model3_sub.c: what is worked out once for a model before its parts are drawn: matrices, lights, and whether
   it is on the screen at all. The prototype's Model3ExecDrawHook is not in the program.
   Model3UpdateEnvelopeMatrices and Model3UpdateLightEnv are handed (model, work) but use less: as in the prototype. */
#include "sg_terender.h"
#include <d3dx8math.h>

typedef struct SkeletonPair { u8 parent_no, child_no; } SkeletonPair;

// PC 0x00427df0
void Model3Init(void)
{
    static int initialized;

    if (!initialized) {
        model3_junk.rgba_max[0] = 1.0f;
        model3_junk.rgba_max[1] = 1.0f;
        model3_junk.rgba_max[2] = 1.0f;
        model3_junk.rgba_max[3] = 1.0f;
        model3_junk.global_ambient[0] = 1.0f;
        model3_junk.global_ambient[1] = 1.0f;
        model3_junk.global_ambient[2] = 1.0f;
        model3_junk.global_ambient[3] = 1.0f;
        initialized = 1;
    }
    Model3EnvReset();
}

/* every bone's matrix, from the bone to the view; the PC keeps a transposed copy for its shaders */
// PC 0x00427e60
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
        sgMat4 *m = &model_common_work->skeleton_matrices[i];
        sgMat4 *mt = &model_common_work->skeleton_matrices_t[i];
        sceVu0MulMatrix(*m, mvm, matrices[i]);
        D3DXMatrixTranspose((D3DXMATRIX *)*mt, (D3DXMATRIX *)*m);
    }
}

// PC 0x00427f50
void Model3UpdateEnvelopeMatrices(Model *model, ModelWork *work)
{
    int n_pairs = model->n_skeleton_pairs;
    sgMat4 *default_pcms = (sgMat4 *)((char *)model + model->default_pcms_offset);
    sgMat4 *skeleton_matrices = model_common_work->skeleton_matrices;
    SkeletonPair *pairs = (SkeletonPair *)((char *)model + model->skeleton_pairs_offset);
    sgMat4 *envelope_matrices = model_common_work->envelope_matrices;
    sgMat4 *envelope_matrices_t = model_common_work->envelope_matrices_t;
    int i;

    for (i = 0; i < n_pairs; i++) {
        sceVu0MulMatrix(envelope_matrices[i], skeleton_matrices[pairs[i].child_no], default_pcms[i]);
        D3DXMatrixTranspose((D3DXMATRIX *)envelope_matrices_t[i], (D3DXMATRIX *)envelope_matrices[i]);
    }
}

/* the lights that reach the model: asked for a ball of 800 around its first bone */
// PC 0x00427fd0
void Model3UpdateLightEnv(Model *model, ModelWork *work)
{
    static float base[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    static float radius = 800.0f;
    float wpos[4];

    sceVu0ApplyMatrix(wpos, model_common_work->top_skeleton_matrix, base);
    sceVu0ApplyMatrix(wpos, model3_junk.vwm, wpos);
    LightUpdateInfoByPos(wpos, radius);
}

// PC 0x00428020
void Model3UpdateGlobalAmbient(void)
{
    *(ktVec *)model3_junk.global_ambient = kt_scene_global_work.current.ambi;
    model3_junk.global_ambient[3] = 1.0f;
}

/* PC. On which sides of the view's pyramid a point lies outside: what the PS2's clip instruction gave. */
// PC 0x00428060
static u32 ClipFlags(float *pos)
{
    float w = pos[3];
    float minus_w;
    u32 fc = 0;

    w = sgMathAbsF(w);
    if (w < pos[0]) fc = CLIP_X_MAX;
    minus_w = -w;
    if (pos[0] < minus_w) fc |= CLIP_X_MIN;
    if (w < pos[1]) fc |= CLIP_Y_MAX;
    if (pos[1] < minus_w) fc |= CLIP_Y_MIN;
    if (w < pos[2]) fc |= CLIP_Z_MAX;
    if (pos[2] < minus_w) fc |= CLIP_Z_MIN;
    return fc;
}

/* 1 if the whole box around the model is outside the view on one side: nothing to draw */
// PC 0x004280e0
int Model3BoxClip(Model *model)
{
    BoxData *box = (BoxData *)((char *)model + model->box_offset);

    float (*lvm)[4];
    sgVec4 vpos;
    sgVec4 spos;
    u32 fc_and;
    int i;
    u8 view_clip_and;

    if (model->box_offset == 0) return 0;
    if (box->pos[0].u32[3] == 0) return 0;
    lvm = model_common_work->skeleton_matrices[0];
    fc_and = 0xfff;
    for (i = 0; i < 8; i++) {
        float *lpos = box->pos[i].fv;
        u32 fc;
        ktVu0ApplyMatrixXYZ1(vpos, lvm, lpos);
        ktVu0ApplyMatrixXYZ1(spos, model3_junk.vsm, vpos);
        fc = ClipFlags(spos);
        fc_and &= fc;
    }
    view_clip_and = fc_and & CLIP_SIDES;
    if (view_clip_and) return 1;
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
