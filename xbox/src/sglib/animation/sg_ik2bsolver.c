/* sglib/animation/sg_ik2bsolver.c: inverse kinematics for a chain of two bones: a leg (hip, knee, foot) or an arm. The comments speak of a leg. */
#include "sg_ikhandle.h"

/* XBOX: sg_math.h's sgMathAbsF as a function of its own, for the callers that the compiler did not put it into: fourteen functions of the game
   (enemies, events, the player). The program has one copy for all files.
   It stands between sg_bone.c's functions and this file's. Whether it is this file's copy is not known: the program's variables show one more
   file between sg_bone.c and sg_ikhandle.c (sg_bone_lost.c), and it can be that file's. */
// XBOX 0x00022360
extern __inline float sgMathAbsF(float f);

/* Finds how the first bone (start_delta) and the second (middle_delta) must turn, in the world, to bring the effector to the goal:
   first the knee's angle is set by the law of cosines, then the whole chain is swung toward the goal. On entry start_delta holds the first
   bone's rotation in the world.
   The Xbox function is nearer to the prototype than the PC's: `ve` and `dd` are the developers', and it calls the vector functions.
   MATCH: v2n is declared with h in the outer block, v1n in a block inside it. Certain: in the Xbox program v2n lies 16 bytes above v1n on the
   stack (0x224a4, 0x224bd). With both in one block, in either order of declaration, or both in the inner block, ours puts them the other
   way round (4 bytes differ); with v1n outside and v2n inside as well. The prototype's list of locals has v1n and v2n twice, once with h and
   dd and once with the five angles: two blocks, one inside the other, that each declared both. The same bytes come when the outer block
   declares v1n as well (then hidden by the inner one and unused); with the inner block declaring both, as the prototype's list has it, they
   do not. Not known: what the developers' text looked like. */
// XBOX 0x00022380 PC 0x0041acc0
static sgIKSolveResult SolveByPosition(float *start_delta, float *middle_delta, float *start_pos, float *mid_pos, float *effector, float *goal, float reach_constrain, float close_constrain)
{
    sgVec4 v1;                   /* start to middle */
    sgVec4 v2;                   /* middle to end */
    sgVec4 ve;                   /* start to end */
    sgVec4 vh;                   /* start to goal */
    float len1, len2, lenh, lenh2;
    sgVec4 qm;
    sgVec4 qeh;
    sgIKSolveResult result;

    sgVector3Sub(v1, mid_pos, start_pos);
    sgVector3Sub(v2, effector, mid_pos);
    sgVector3Sub(ve, effector, start_pos);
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
        sgVec4 v2n;
        float dd;

        sgVector3Cross(h, v1, v2);
        dd = sgVector3Dot(h, h);
        if (dd > 0.001f) sgVector3Normalize(h, h);
        else sgVector3Normalize(h, start_delta);        /* a straight leg: around the axis of the first bone's rotation */

        lenh2 = lenh * lenh;
        {
            sgVec4 v1n;
            float angle_v12, d, cos_theta, theta, delta;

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
    }
    {
        sgVec4 ven, vhn;

        sgQuatMulVector(v2, qm, v2);
        sgVectorAdd(ve, v1, v2);         /* start to end again, with the knee at its new angle */
        sgVector3Normalize(ven, ve);
        sgVector3Normalize(vhn, vh);
        sgQuatFromVertices(qeh, ven, vhn);
    }
    sgQuatCopy(start_delta, qeh);
    sgQuatCopy(middle_delta, qm);
    return result;
}

// XBOX 0x000226e0 PC 0x0041b0c0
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

/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
