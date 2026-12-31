/* sglib/animation/sg_ikhandle.c: handles for inverse kinematics (see sg_ikhandle.h). */
#include "sg_ikhandle.h"

static sgIKSolveResult (*solver_func_table[SG_IK_SOLVER_MAX])(sgIKHandle *handle) = { 0, sgIK2BSolver };

/* The chain's rotations before and after solving. Not used: nothing ever sets damping_ratio, it is always 0, so SaveDamps and ApplyDamps are never
   called. */
static struct {
    float pre_rots[2][4];        /* 00 */
    float current_rots[2][4];    /* 20 */
    sgBone *bones[2];            /* 40 */
    int n_bones;                 /* 48 */
} damp_work;

// XBOX 0x00022820 PC 0x0041b210
void sgIKHandleConstruct(sgIKHandle *handle, sgBone *h_bone)
{
    if (!handle) return;
    handle->start = 0;
    handle->end = 0;
    handle->solver = 0;
    handle->bone = h_bone;
    handle->solve_result = SG_IK_RESULT_NONE;
    handle->close_constrain = 0.0f;
    handle->reach_constrain = 1.0f;
}

/* only the solver is copied */
// XBOX 0x00022860 PC 0x0041b240
void sgIKHandleCopy(sgIKHandle *dst, sgIKHandle *src) { if (dst && src) dst->solver = src->solver; }
// XBOX 0x00022880 PC 0x0041b260
sgBone *sgIKHandleBone(sgIKHandle *handle) { if (!handle) return 0; return handle->bone; }
// XBOX 0x00022890 PC 0x0041b270
void sgIKHandleSetStart(sgIKHandle *handle, sgBone *start) { if (handle) handle->start = start; }
// XBOX 0x000228a0 PC 0x0041b280
sgBone *sgIKHandleStart(sgIKHandle *handle) { if (!handle) return 0; return handle->start; }
// XBOX 0x000228b0 PC 0x0041b290
void sgIKHandleSetEnd(sgIKHandle *handle, sgBone *end) { if (handle) handle->end = end; }
// XBOX 0x000228c0 PC 0x0041b2a0
sgBone *sgIKHandleEnd(sgIKHandle *handle) { if (!handle) return 0; return handle->end; }
// XBOX 0x000228d0 PC 0x0041b2b0
void sgIKHandleSetSolver(sgIKHandle *handle, sgIKHandleSolverType solver_type) { if (handle) handle->solver = solver_func_table[solver_type]; }
// XBOX 0x000228f0 PC 0x0041b2d0
void sgIKHandleSetGoalPosition(sgIKHandle *handle, float *goal) { if (handle) sgBoneSetAbsTrans(handle->bone, goal); }
// XBOX 0x00022910 PC 0x0041b2f0
void sgIKHandleGetGoalPosition(sgIKHandle *handle, float *goal) { if (handle) sgBoneGetAbsTrans(handle->bone, goal); }
// XBOX 0x00022930 PC 0x0041b310
void sgIKHandleSetReachConstraint(sgIKHandle *handle, float r) { if (handle) handle->reach_constrain = r; }
// XBOX 0x00022950 PC 0x0041b320
void sgIKHandleSetCloseConstraint(sgIKHandle *handle, float r) { if (handle) handle->close_constrain = r; }

/* Remembers the chain's rotations. The loop never goes on to the parent bone, so both entries are the same bone; the prototype does it too. */
// XBOX 0x00022970 PC 0x0041b330
static void SaveDamps(sgIKHandle *handle)
{
    int i;
    sgBone *bone;
    sgBone *start;

    bone = sgIKHandleEnd(handle);
    start = sgIKHandleStart(handle);
    bone = sgBoneParent(bone);
    for (i = 0; i < 1 && bone != start && bone; i++) {
        sgBoneGetLocalRot(bone, damp_work.pre_rots[i]);
        damp_work.bones[i] = bone;
    }
    if (bone) {
        sgBoneGetLocalRot(bone, damp_work.pre_rots[i]);
        damp_work.bones[i] = bone;
        i++;
    }
    damp_work.n_bones = i;
}

/* Softens what the solver did: each bone in damp_work turns by a mix of this step's turn and the last one's. */
// XBOX 0x000229f0 PC 0x0041b3c0
static void ApplyDamps(sgIKHandle *handle)
{
    int i;
    sgBone *bone;
    sgVec4 q;
    float damp_ratio;

    bone = sgBoneParent(sgIKHandleEnd(handle));
    for (i = 0; i < damp_work.n_bones; i++) sgBoneGetLocalRot(damp_work.bones[i], damp_work.current_rots[i]);
    damp_ratio = handle->damping_ratio;
    for (i = 0; i < damp_work.n_bones; i++) {
        bone = damp_work.bones[i];
        sgQuatConjugate(q, damp_work.pre_rots[i]);
        sgQuatMul(q, damp_work.current_rots[i], q);
        sgQuatSlerp(q, handle->acceleration[i], q, damp_ratio);
        sgVectorCopy(handle->acceleration[i], q);
        sgQuatMul(q, q, damp_work.pre_rots[i]);
        sgBoneSetLocalRot(bone, q);
    }
}

// XBOX 0x00022af0 PC 0x0041b4e0
void sgIKHandleSolve(sgIKHandle *handle)
{
    if (!handle) return;
    if (handle->damping_ratio != 0.0f) SaveDamps(handle);
    if (handle->solver) handle->solve_result = handle->solver(handle);
    if (handle->damping_ratio != 0.0f) ApplyDamps(handle);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
