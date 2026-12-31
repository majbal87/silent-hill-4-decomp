/* sglib/animation/sg_bone.c: the bones of a skeleton (see sg_bone.h). */
#include "sg_bone.h"

/* what functions that return a vector give for a missing bone */
static sgVec4 dummy_vector = { 0.0f, 0.0f, 0.0f, 1.0f };

static sgBone *sgBoneChildTop(sgBone *bone) { return bone->child_list; }
static sgBone *sgBoneNextSibling(sgBone *bone) { return bone->child_sibling; }

static int sgBoneNChild(sgBone *bone)
{
    int n = 0;
    sgBone *bp;
    for (bp = sgBoneChildTop(bone); bp; bp = sgBoneNextSibling(bp)) n++;
    return n;
}

static sgBone *sgBoneChild(sgBone *bone, int no)
{
    int n;
    sgBone *bp = sgBoneChildTop(bone);
    for (n = 0; n < no; n++) bp = sgBoneNextSibling(bp);
    return bp;
}

static void sgBoneAddChild(sgBone *bone, sgBone *child)
{
    child->child_sibling = bone->child_list;
    bone->child_list = child;
}

// XBOX 0x00021630 PC 0x00419c20
static void sgBoneRemoveChild(sgBone *bone, sgBone *child)
{
    sgBone *bp;
    sgBone *next_child;

    if (bone->child_list == child) {
        bone->child_list = child->child_sibling;
        child->child_sibling = 0;
    } else {
        for (bp = bone->child_list; bp; bp = next_child) {
            next_child = bp->child_sibling;
            if (next_child == child) {
                bp->child_sibling = child->child_sibling;
                child->child_sibling = 0;
                break;
            }
        }
    }
}

/* the bone stays where it is in the world */
static void sgBoneCutParent(sgBone *bone)
{
    sgBone *parent;

    if (!bone) return;
    sgBoneCalcAbsoluteCoordinate(bone);
    parent = sgBoneParent(bone);
    if (parent) {
        sgBoneRemoveChild(parent, bone);
        bone->parent = 0;
        bone->flag &= ~SG_BONE_LOCAL;
    }
}

/* The bone has moved: the world places of everything below it are out of date, wherever they can be calculated again. */
// XBOX 0x00021670 PC 0x00419c60
static void ClearChildAbsTransFlag_Rev(sgBone *bone)
{
    sgBone *child;

    for (child = sgBoneChildTop(bone); child; child = sgBoneNextSibling(child)) {
        if ((child->flag & SG_BONE_ABS_TRANS) && (child->flag & SG_BONE_LOCAL_TRANS)) {
            child->flag &= ~SG_BONE_ABS_TRANS;
            ClearChildAbsTransFlag_Rev(child);
        }
    }
}

/* the bone has turned: the same for places and rotations */
// XBOX 0x000216b0 PC 0x00419ca0
static void ClearChildAbsRotTransFlag_Rev(sgBone *bone)
{
    sgBone *child;
    int delete_flag;

    for (child = sgBoneChildTop(bone); child; child = sgBoneNextSibling(child)) {
        delete_flag = 0;
        if (child->flag & SG_BONE_LOCAL_TRANS) delete_flag |= SG_BONE_ABS_TRANS;
        if (child->flag & SG_BONE_LOCAL_ROT) delete_flag |= SG_BONE_ABS_ROT;
        if (delete_flag) {
            child->flag &= ~delete_flag;
            ClearChildAbsRotTransFlag_Rev(child);
        }
    }
}

// XBOX 0x00021700 PC 0x00419cf0
void sgBoneConstruct(sgBone *bone)
{
    sgVectorCopy(bone->rot, sg_vector_unit_w);
    sgVectorCopy(bone->trans, sg_vector_unit_w);
    sgVectorCopy(bone->abs_rot, sg_vector_unit_w);
    sgVectorCopy(bone->abs_trans, sg_vector_unit_w);
    bone->parent = 0;
    bone->child_list = 0;
    bone->child_sibling = 0;
    bone->last = 1;
    bone->flag = SG_BONE_LOCAL | SG_BONE_ABS;
}

/* The bone's children go to its parent. (Without a bone this reads address 0x54 and crashes, as in the game.) */
// XBOX 0x000222a0 PC 0x0041aa80
void sgBoneDestruct(sgBone *bone)
{
    sgBone *parent = sgBoneParent(bone);
    sgBone *child, *sibling;

    sgBoneCutParent(bone);
    child = sgBoneChildTop(bone);
    while (child) {                          /* MATCH: written as a `for`, the compiler inlines less (106 of 145 bytes differ) */
        sibling = sgBoneNextSibling(child);
        sgBoneSetParent(child, parent);
        child = sibling;
    }
}

// XBOX 0x00021ec0 PC 0x0041a610
void sgBoneSetParent(sgBone *bone, sgBone *parent)
{
    if (!bone) return;
    sgBoneCutParent(bone);
    bone->parent = parent;
    if (parent) {
        sgBoneCalcAbsoluteCoordinate(parent);
        sgBoneAddChild(parent, bone);
    }
    sgBoneCalcLocalCoordinate(bone);
}

// XBOX 0x00021f20 PC 0x0041a670
void sgBoneReplaceParent(sgBone *bone, sgBone *parent)
{
    sgBone *old_parent;

    if (!bone) return;
    sgBoneCalcLocalCoordinate(bone);
    old_parent = bone->parent;
    if (old_parent) sgBoneRemoveChild(old_parent, bone);
    bone->flag &= ~SG_BONE_ABS;
    ClearChildAbsRotTransFlag_Rev(bone);
    bone->parent = parent;
    if (parent) sgBoneAddChild(parent, bone);
}

// XBOX 0x00021760 PC 0x00419da0
sgBone *sgBoneParent(sgBone *bone) { if (!bone) return 0; return bone->parent; }

// XBOX 0x00021770 PC 0x00419db0
void sgBoneGetLocalTrans(sgBone *bone, float *v) { if (bone) sgVectorCopy(v, bone->trans); }
// XBOX 0x00021790 PC 0x00419de0
float *sgBoneLocalTrans(sgBone *bone) { if (!bone) return dummy_vector; return bone->trans; }

// XBOX 0x000217b0 PC 0x00419e00
void sgBoneSetLocalTrans(sgBone *bone, float *v)
{
    if (!bone) return;
    sgVectorCopy(bone->trans, v);
    bone->flag = (bone->flag & ~SG_BONE_ABS_TRANS) | SG_BONE_LOCAL_TRANS;
    ClearChildAbsTransFlag_Rev(bone);
}

// XBOX 0x000217f0 PC 0x00419e40
void sgBoneGetLocalRot(sgBone *bone, float *q) { if (bone) sgQuatCopy(q, bone->rot); }
// XBOX 0x00021810 PC 0x00419e60
float *sgBoneLocalRot(sgBone *bone) { if (!bone) return dummy_vector; return bone->rot; }

// XBOX 0x00021820 PC 0x00419e80
void sgBoneSetLocalRot(sgBone *bone, float *q)
{
    if (!bone) return;
    sgQuatCopy(bone->rot, q);
    bone->flag = (bone->flag & ~SG_BONE_ABS_ROT) | SG_BONE_LOCAL_ROT;
    ClearChildAbsRotTransFlag_Rev(bone);
}

// XBOX 0x00021860 PC 0x00419ec0
void sgBoneGetLocalScale(sgBone *bone, float *sv) { if (bone) sgVectorCopy(sv, bone->scale); }
// XBOX 0x00021880 PC 0x00419ef0
float *sgBoneLocalScale(sgBone *bone) { if (!bone) return dummy_vector; return bone->scale; }

// XBOX 0x000218a0 PC 0x00419f10
void sgBoneSetLocalScale(sgBone *bone, float *sv)
{
    if (!bone) return;
    sgVectorCopy(bone->scale, sv);
    bone->flag |= SG_BONE_LOCAL_SCALE | SG_BONE_USE_SCALE;
    ClearChildAbsTransFlag_Rev(bone);
}

// XBOX 0x000218d0 PC 0x00419f50
void sgBoneClearLocalScale(sgBone *bone)
{
    if (!bone) return;
    bone->flag &= ~(SG_BONE_LOCAL_SCALE | SG_BONE_USE_SCALE);
    ClearChildAbsTransFlag_Rev(bone);
}

// XBOX 0x000218f0 PC 0x00419f70
void sgBoneGetAbsTrans(sgBone *bone, float *v)
{
    if (!bone) return;
    if ((bone->flag & SG_BONE_ABS) != SG_BONE_ABS) sgBoneCalcAbsoluteCoordinate(bone);
    sgVectorCopy(v, bone->abs_trans);
}

// XBOX 0x00021f70 PC 0x0041a6c0
float *sgBoneAbsTrans(sgBone *bone)
{
    if (!bone) return dummy_vector;
    if ((bone->flag & SG_BONE_ABS) != SG_BONE_ABS) sgBoneCalcAbsoluteCoordinate(bone);
    return bone->abs_trans;
}

// XBOX 0x00021920 PC 0x00419fb0
void sgBoneSetAbsTrans(sgBone *bone, float *v)
{
    if (!bone) return;
    sgVectorCopy(bone->abs_trans, v);
    bone->flag = (bone->flag & ~SG_BONE_LOCAL_TRANS) | SG_BONE_ABS_TRANS;
    ClearChildAbsTransFlag_Rev(bone);
}

// XBOX 0x00021960 PC 0x00419ff0
void sgBoneGetAbsRot(sgBone *bone, float *q)
{
    if (!bone) return;
    if (!(bone->flag & SG_BONE_ABS_ROT)) sgBoneCalcAbsoluteCoordinate(bone);
    sgQuatCopy(q, bone->abs_rot);
}

// XBOX 0x00021fa0 PC 0x0041a6f0
float *sgBoneAbsRot(sgBone *bone)
{
    if (!bone) return dummy_vector;
    if (!(bone->flag & SG_BONE_ABS_ROT)) sgBoneCalcAbsoluteCoordinate(bone);
    return bone->abs_rot;
}

// XBOX 0x00021990 PC 0x0041a020
void sgBoneSetAbsRot(sgBone *bone, float *q)
{
    if (!bone) return;
    sgQuatCopy(bone->abs_rot, q);
    bone->flag = (bone->flag & ~SG_BONE_LOCAL_ROT) | SG_BONE_ABS_ROT;
    ClearChildAbsRotTransFlag_Rev(bone);
}

/* the matrix that takes a point of the bone into the world */
// XBOX 0x000219d0 PC 0x0041a060
void sgBoneGetAbsMatrix(sgBone *bone, float m[4][4])
{
    sgVec4 q;
    sgVec4 t;

    sgBoneGetAbsRot(bone, q);
    sgBoneGetAbsTrans(bone, t);
    sgMatrixFromQuat(m, q);
    sgVectorCopy(m[3], t);
    m[3][3] = 1.0f;
    if (bone->flag & SG_BONE_USE_SCALE) {
        sgMat4 m_scale;
        sgVec4 s;
        sgVectorCopy(s, bone->scale);
        sgMatrixScale3(m_scale, sg_matrix_unit, s);
        sgMatrixMul(m, m, m_scale);
    }
}

/* from the bone's coordinates to the world's */
// XBOX 0x00021fd0 PC 0x0041a720
void sgBoneRotTransVector3(float *abs_v, sgBone *bone, float *local_v)
{
    sgVec4 v;

    if (!bone) {
        sgVectorCopy(abs_v, local_v);
        return;
    }
    if ((bone->flag & SG_BONE_ABS) != SG_BONE_ABS) sgBoneCalcAbsoluteCoordinate(bone);
    sgVectorCopy(v, local_v);
    if (bone->flag & SG_BONE_USE_SCALE) {
        sgMat4 m;
        sgBoneGetAbsMatrix(bone, m);
        sgMatrixRotTransVector3(abs_v, m, v);
    } else {
        sgQuatTransRotTransVector3(abs_v, (sgQuatTrans *)bone->abs_rot, v);
    }
}

/* from the world's coordinates to the bone's */
// XBOX 0x00022070 PC 0x0041a7d0
void sgBoneInverseVector3(float *local_v, sgBone *bone, float *abs_v)
{
    sgVec4 v;

    if (!bone) {
        sgVectorCopy(local_v, abs_v);
        return;
    }
    if ((bone->flag & SG_BONE_ABS) != SG_BONE_ABS) sgBoneCalcAbsoluteCoordinate(bone);
    if (bone->flag & SG_BONE_USE_SCALE) {
        sgMat4 m;
        sgBoneGetAbsMatrix(bone, m);
        sgMatrixInverse(m, m);
        sgVectorCopy(v, abs_v);
        sgMatrixRotTransVector3(local_v, m, v);
    } else {
        sgVec4 q;
        sgVector3Sub(v, abs_v, bone->abs_trans);
        v[3] = 0.0f;
        sgQuatConjugate(q, bone->abs_rot);
        sgQuatMulVector(local_v, q, v);
    }
}

/* Brings the bone's world place up to date, its parents' first. What changed becomes out of date in its children. */
// XBOX 0x00021a90 PC 0x0041a150
void sgBoneCalcAbsoluteCoordinate(sgBone *bone)
{
    sgBone *parent;
    int rot_renew = 0;
    int pos_renew = 0;
    sgBone *child;
    int n;

    if (!bone) return;
    parent = bone->parent;
    if (parent) {
        if ((parent->flag & SG_BONE_ABS) != SG_BONE_ABS) sgBoneCalcAbsoluteCoordinate(parent);
        if (!(bone->flag & SG_BONE_ABS_ROT) && (bone->flag & SG_BONE_LOCAL_ROT)) {
            sgQuatMul(bone->abs_rot, parent->abs_rot, bone->rot);
            rot_renew = 1;
        }
        if (!(bone->flag & SG_BONE_ABS_TRANS) && (bone->flag & SG_BONE_LOCAL_TRANS)) {
            if (parent->flag & SG_BONE_USE_SCALE) {
                sgMat4 m;
                sgBoneGetAbsMatrix(parent, m);
                sgMatrixRotTransVector3(bone->abs_trans, m, bone->trans);
            } else {
                sgQuatTransRotTransVector3(bone->abs_trans, (sgQuatTrans *)parent->abs_rot, bone->trans);
            }
            pos_renew = 1;
        }
    } else {
        if (!(bone->flag & SG_BONE_ABS_ROT)) {
            sgQuatCopy(bone->abs_rot, bone->rot);
            rot_renew = 1;
        }
        if (!(bone->flag & SG_BONE_ABS_TRANS)) {
            sgVectorCopy(bone->abs_trans, bone->trans);
            pos_renew = 1;
        }
    }
    bone->flag |= SG_BONE_ABS;
    for (n = 0; n < sgBoneNChild(bone); n++) {
        child = sgBoneChild(bone, n);
        if (rot_renew) {
            if (child->flag & SG_BONE_LOCAL_ROT) child->flag &= ~SG_BONE_ABS_ROT;
            if (child->flag & SG_BONE_LOCAL_TRANS) child->flag &= ~SG_BONE_ABS_TRANS;
        } else if (pos_renew) {
            if (child->flag & SG_BONE_LOCAL_TRANS) child->flag &= ~SG_BONE_ABS_TRANS;
        }
    }
}

/* the reverse: brings the place relative to the parent up to date, from the world place */
// XBOX 0x00021bd0 PC 0x0041a2b0
void sgBoneCalcLocalCoordinate(sgBone *bone)
{
    sgBone *parent;

    if (!bone) return;
    if ((bone->flag & SG_BONE_LOCAL) == SG_BONE_LOCAL) return;
    parent = bone->parent;
    if (parent && (parent->flag & SG_BONE_ABS) != SG_BONE_ABS) sgBoneCalcAbsoluteCoordinate(parent);
    if (!parent) {
        if ((bone->flag & SG_BONE_ABS_ROT) && !(bone->flag & SG_BONE_LOCAL_ROT)) {
            sgQuatCopy(bone->rot, bone->abs_rot);
            bone->flag |= SG_BONE_LOCAL_ROT;
        }
        if ((bone->flag & SG_BONE_ABS_TRANS) && !(bone->flag & SG_BONE_LOCAL_TRANS)) {
            sgVectorCopy(bone->trans, bone->abs_trans);
            bone->flag |= SG_BONE_LOCAL_TRANS;
        }
    } else {
        sgQuatTrans qt;
        sgQuatTransInverse(&qt, (sgQuatTrans *)parent->abs_rot);
        sgQuatTransMul(&qt, &qt, (sgQuatTrans *)bone->abs_rot);
        if ((bone->flag & SG_BONE_ABS_ROT) && !(bone->flag & SG_BONE_LOCAL_ROT)) {
            sgQuatCopy(bone->rot, qt.q);
            bone->flag |= SG_BONE_LOCAL_ROT;
        }
        if ((bone->flag & SG_BONE_ABS_TRANS) && !(bone->flag & SG_BONE_LOCAL_TRANS)) {
            sgVectorCopy(bone->trans, qt.t);
            if (parent->flag & SG_BONE_USE_SCALE) {
                sgMat4 m_scale;
                sgVec4 s;
                sgBoneGetLocalScale(parent, s);
                s[0] = 1.0f / s[0];
                s[1] = 1.0f / s[1];
                s[2] = 1.0f / s[2];
                sgMatrixScale3(m_scale, sg_matrix_unit, s);
                sgMatrixMulVector(bone->trans, m_scale, bone->trans);
            }
            bone->flag |= SG_BONE_LOCAL_TRANS;
        }
    }
}

// XBOX 0x00021d30 PC 0x0041a420
float sgBoneAnimeMixerRatio(sgBone *bone) { return bone->partly_blend_rate; }
// XBOX 0x00021d40 PC 0x0041a430
int sgBoneAnimeMixerCheck(sgBone *bone) { return bone->flag & SG_BONE_MIXER; }
// XBOX 0x00021d50 PC 0x0041a440
int sgBoneAnimeMixerAbsLerp(sgBone *bone) { return bone->flag & SG_BONE_MIXER_ABS; }

/* ab = between a (ratio 0) and b (ratio 1), relative to the parent */
// XBOX 0x00021d60 PC 0x0041a450
void sgBoneLocalLerp(sgBone *ab, sgBone *a, sgBone *b, float ratio)
{
    sgVec4 q;
    sgVec4 t;

    sgQuatSlerp(q, a->rot, b->rot, ratio);
    sgVector3Lerp(t, a->trans, b->trans, ratio);
    sgBoneSetLocalRot(ab, q);
    sgBoneSetLocalTrans(ab, t);
    if ((a->flag & SG_BONE_USE_SCALE) && (b->flag & SG_BONE_USE_SCALE)) {
        sgVector3Lerp(t, a->scale, b->scale, ratio);
        sgBoneSetLocalScale(ab, t);
    }
}

/* The same in the world. Never reached: no bone has SG_BONE_MIXER_ABS. */
// XBOX 0x00022140 PC 0x0041a8c0
void sgBoneAbsLerp(sgBone *ab, sgBone *a, sgBone *b, float ratio)
{
    sgVec4 q;
    sgVec4 t;

    sgQuatSlerp(q, sgBoneAbsRot(a), sgBoneAbsRot(b), ratio);
    sgVector3Lerp(t, sgBoneAbsTrans(a), sgBoneAbsTrans(b), ratio);
    sgBoneSetAbsRot(ab, q);
    sgBoneSetAbsTrans(ab, t);
    if ((a->flag & SG_BONE_USE_SCALE) && (b->flag & SG_BONE_USE_SCALE)) {
        sgVector3Lerp(t, a->scale, b->scale, ratio);
        sgBoneSetLocalScale(ab, t);
    }
}

// XBOX 0x00021e40 PC 0x0041a590
void sgBoneCopy(sgBone *dst, sgBone *src)
{
    if (!dst) return;
    if (!src) return;
    if (src->flag & SG_BONE_LOCAL_ROT) sgBoneSetLocalRot(dst, src->rot);
    else if (src->flag & SG_BONE_ABS_ROT) sgBoneSetAbsRot(dst, src->abs_rot);
    if (src->flag & SG_BONE_LOCAL_TRANS) sgBoneSetLocalTrans(dst, src->trans);
    else if (src->flag & SG_BONE_ABS_TRANS) sgBoneSetAbsTrans(dst, src->abs_trans);
    if ((src->flag & SG_BONE_USE_SCALE) && (src->flag & SG_BONE_LOCAL_SCALE)) sgBoneSetLocalScale(dst, src->scale);
    dst->partly_blend_rate = src->partly_blend_rate;
}

/* The PC program has copies of the inline functions sgVector3Sub and sgVector3Lerp behind this file's functions. The Xbox program has none here:
   they are functions of sg_vector.c (0x28710, 0x28c40). */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
