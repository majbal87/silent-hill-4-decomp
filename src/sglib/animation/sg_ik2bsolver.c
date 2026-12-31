/* sglib/animation/sg_ik2bsolver.c: inverse kinematics for a chain of two bones: a leg (hip, knee, foot) or an arm. The comments speak of a leg. */
#include "sg_ikhandle.h"

/* Finds how the first bone (start_delta) and the second (middle_delta) must turn, in the world, to bring the effector to the goal:
   first the knee's angle is set by the law of cosines, then the whole chain is swung toward the goal. On entry start_delta holds the first
   bone's rotation in the world. */
// PC 0x0041acc0
static sgIKSolveResult SolveByPosition(float *start_delta, float *middle_delta, float *start_pos, float *mid_pos, float *effector, float *goal, float reach_constrain, float close_constrain)
{
    sgVec4 v1;                   /* start to middle */
    sgVec4 v2;                   /* middle to end */
    sgVec4 vh;                   /* start to goal */
    float len1, len2, lenh, lenh2;
    sgVec4 qm;
    sgVec4 qeh;
    sgIKSolveResult result;

    sgVector3Sub(v1, mid_pos, start_pos);
    sgVector3Sub(v2, effector, mid_pos);
    sgVector3Sub(vh, goal, start_pos);
    len1 = sgVector3Length(v1);
    len2 = sgVector3Length(v2);
    lenh = sgVector3Length(vh);

    if (lenh > reach_constrain * (len1 + len2)) {
        lenh = reach_constrain * (len1 + len2);
        result = SG_IK_RESULT_BEYOND;
    } else {
        result = SG_IK_RESULT_OK;
    }
    if (lenh < close_constrain * (len1 + len2)) lenh = close_constrain * (len1 + len2);

    {
        sgVec4 h;                /* the axis the knee bends around */
        sgVec4 v1n, v2n;
        float angle_v12, d, cos_theta, theta, delta;

        sgVector3Cross(h, v1, v2);
        if (h[0] * h[0] + h[1] * h[1] + h[2] * h[2] > 0.001f) sgVector3Normalize(h, h);
        else sgVector3Normalize(h, start_delta);        /* a straight leg: around the axis of the first bone's rotation */

        lenh2 = lenh * lenh;
        sgVector3Normalize(v1n, v1);
        sgVector3Normalize(v2n, v2);
        d = sgVector3Dot(v1n, v2n);
        angle_v12 = sgMathAcosF(d);
        if (sgMathAbsF(angle_v12) < 0.0001f) angle_v12 = 0.0001f;

        cos_theta = (lenh2 - len1 * len1 - len2 * len2) / (2.0f * len1 * len2);
        if (cos_theta > 1.0f) cos_theta = 1.0f;
        else if (cos_theta < -1.0f) cos_theta = -1.0f;
        theta = sgMathAcosF(cos_theta);
        if (sgMathAbsF(theta) < 0.0001f) theta = 0.0001f;
        delta = theta - angle_v12;
        sgQuatFromAxisAngle(qm, h, delta);
    }
    {
        sgVec4 ve;               /* start to end, with the knee at its new angle */
        sgVec4 ven, vhn;

        sgQuatMulVector(v2, qm, v2);
        sgVectorAdd(ve, v1, v2);
        sgVector3Normalize(ven, ve);
        sgVector3Normalize(vhn, vh);
        sgQuatFromVertices(qeh, ven, vhn);
    }
    sgQuatCopy(start_delta, qeh);
    sgQuatCopy(middle_delta, qm);
    return result;
}

// PC 0x0041b0c0
sgIKSolveResult sgIK2BSolver(sgIKHandle *handle)
{
    sgBone *start, *middle, *end;
    sgVec4 goal;
    sgVec4 delta_start, delta_middle;
    sgVec4 start_pos, middle_pos, end_pos;
    sgIKSolveResult result;
    sgVec4 qs, qm;

    start = sgIKHandleStart(handle);
    end = sgIKHandleEnd(handle);
    middle = sgBoneParent(end);
    sgIKHandleGetGoalPosition(handle, goal);
    sgBoneGetAbsTrans(start, start_pos);
    sgBoneGetAbsTrans(middle, middle_pos);
    sgBoneGetAbsTrans(end, end_pos);
    sgBoneGetAbsRot(start, delta_start);
    result = SolveByPosition(delta_start, delta_middle, start_pos, middle_pos, end_pos, goal, handle->reach_constrain, handle->close_constrain);

    sgQuatMul(delta_middle, delta_start, delta_middle);
    sgBoneGetAbsRot(start, qs);
    sgBoneGetAbsRot(middle, qm);
    sgQuatMul(qs, delta_start, qs);
    sgQuatNormalize(qs, qs);
    sgBoneSetAbsRot(start, qs);
    sgQuatMul(qm, delta_middle, qm);
    sgQuatNormalize(qm, qm);
    sgBoneSetAbsRot(middle, qm);
    sgBoneCalcLocalCoordinate(start);
    sgBoneCalcLocalCoordinate(middle);
    return result;
}

/* copies of inline functions of sg_math.h, made here because this file is the first to need them */
// PC 0x0041ab40
void sgVectorAdd(float *dst, float *a, float *b);

// PC 0x0041ab70
void sgVector3Cross(float *dst, float *a, float *b);

// PC 0x0041abc0
float sgVector3Dot(float *a, float *b);

// PC 0x0041abe0
float sgVector3Length(float *v);

// PC 0x0041ac30
void sgVector3Normalize(float *dst, float *src);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
