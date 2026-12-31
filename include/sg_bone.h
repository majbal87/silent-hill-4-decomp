/* sglib/animation/sg_bone.c: the bones of a skeleton. The game also uses single ones for what hangs on something else: a character's root, a weapon in
   a hand, a camera. A whole skeleton with its animation is in sg_anime.h; its bones come from sg_animework.h.
   The fields' names are the developers' (prototype). */
#ifndef SG_BONE_H
#define SG_BONE_H
#include "sg_math.h"

/* A bone has a place relative to its parent ("local") and one in the world ("abs"). Either can be set; `flag` says which
   of them are up to date. The world place is calculated when asked for. The local one only by sgBoneCalcLocalCoordinate: before that,
   sgBoneLocalTrans, sgBoneLocalRot and the two Get functions give the old numbers. */
typedef struct sgBone {
    sgVec4 rot;                  /* 00  local: quaternion */
    sgVec4 trans;                /* 10 */
    sgVec4 scale;                /* 20 */
    sgVec4 abs_rot;              /* 30  world; with abs_trans it is read as one sgQuatTrans */
    sgVec4 abs_trans;            /* 40 */
    struct sgBone *parent;       /* 50 */
    struct sgBone *child_list;   /* 54 */
    struct sgBone *child_sibling;/* 58  the next child of the same parent */
    u16 last;                    /* 5c  bones from this one to the end of the block allocated together; 0: this place is free */
    u16 flag;                    /* 5e */
    float partly_blend_rate;     /* 60  only copied: it counts for bones with SG_BONE_MIXER, and no bone has that */
} sgBone;                        /* 0x70 bytes: the aligned vectors round it up (sgAnimeWorkBoneAllocate counts in 0x70) */
typedef char sgBone_size_check[sizeof(sgBone) == 0x70 ? 1 : -1];

/* sgBone.flag: what is up to date, then how the bone is treated */
#define SG_BONE_LOCAL_ROT     0x0002
#define SG_BONE_LOCAL_TRANS   0x0004
#define SG_BONE_ABS_ROT       0x0008
#define SG_BONE_ABS_TRANS     0x0010
#define SG_BONE_ABS           (SG_BONE_ABS_ROT | SG_BONE_ABS_TRANS)
#define SG_BONE_LOCAL         (SG_BONE_LOCAL_ROT | SG_BONE_LOCAL_TRANS)
#define SG_BONE_LOCAL_SCALE   0x0020
#define SG_BONE_USE_SCALE     0x0100     /* `scale` counts, for the bone and for what hangs on it */
#define SG_BONE_MIXER         0x0200     /* mixed by partly_blend_rate * blend_ratio, not by blend_ratio alone. Never set */
#define SG_BONE_MIXER_ABS     0x0400     /* mixed by its world place, not its local one. Never set */

void sgBoneConstruct(sgBone *bone);
void sgBoneDestruct(sgBone *bone);
/* With sgBoneSetParent a bone that had no parent does not stay, but keeps its local numbers, unless its world place was set last. Who wants it to
   stay sets that place to itself first (en_killer_last.c). */
void sgBoneSetParent(sgBone *bone, sgBone *parent);          /* the bone stays where it is in the world */
void sgBoneReplaceParent(sgBone *bone, sgBone *parent);      /* the bone keeps its place relative to the parent */
sgBone *sgBoneParent(sgBone *bone);

/* a place, a rotation (a quaternion) and a scale; without Get the function gives the bone's own array */
void sgBoneGetLocalTrans(sgBone *bone, float *v);
float *sgBoneLocalTrans(sgBone *bone);
void sgBoneSetLocalTrans(sgBone *bone, float *v);
void sgBoneGetLocalRot(sgBone *bone, float *q);
float *sgBoneLocalRot(sgBone *bone);
void sgBoneSetLocalRot(sgBone *bone, float *q);
void sgBoneGetLocalScale(sgBone *bone, float *sv);
float *sgBoneLocalScale(sgBone *bone);
void sgBoneSetLocalScale(sgBone *bone, float *sv);
void sgBoneClearLocalScale(sgBone *bone);
void sgBoneGetAbsTrans(sgBone *bone, float *v);
float *sgBoneAbsTrans(sgBone *bone);
void sgBoneSetAbsTrans(sgBone *bone, float *v);
void sgBoneGetAbsRot(sgBone *bone, float *q);
float *sgBoneAbsRot(sgBone *bone);
void sgBoneSetAbsRot(sgBone *bone, float *q);
void sgBoneGetAbsMatrix(sgBone *bone, float m[4][4]);

void sgBoneRotTransVector3(float *abs_v, sgBone *bone, float *local_v);      /* a point seen from the bone, in the world */
void sgBoneInverseVector3(float *local_v, sgBone *bone, float *abs_v);       /* the reverse */
void sgBoneCalcAbsoluteCoordinate(sgBone *bone);
void sgBoneCalcLocalCoordinate(sgBone *bone);

/* for sg_animemixer.c */
float sgBoneAnimeMixerRatio(sgBone *bone);
int sgBoneAnimeMixerCheck(sgBone *bone);
int sgBoneAnimeMixerAbsLerp(sgBone *bone);
void sgBoneLocalLerp(sgBone *ab, sgBone *a, sgBone *b, float ratio);
void sgBoneAbsLerp(sgBone *ab, sgBone *a, sgBone *b, float ratio);
void sgBoneCopy(sgBone *dst, sgBone *src);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
