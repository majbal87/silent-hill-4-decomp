/* sh4/game/enemy/killer/en_killer_sub.c: what Walter's two forms share: his weapons, his arms that aim, his head that follows the player, his
   animations, the sounds of hits. All of it works on EnemyKillerSubWork, the first part of the memory of both. */
#include "en_killer.h"
#include "gamemain.h"

/* how he holds his weapons */
static const sgVec4 right_gun_rot = { -0.0002283404f, -0.01745072f, 0.01308176f, 0.9997621f };
static const sgVec4 chain_saw_rot = { -0.318162f, 0.311234f, -0.62712f, 0.639239f };
static const sgVec4 left_gun_rot = { 0.06536251f, -0.0022825189f, 0.9972512f, 0.03482493f };

/* ---------------------------------------------------------------- the animations: how far they carry him (rw_: by the foot that stands, fm_: so far
   in each frame) and the frames in which a foot comes down (fs_) */
static const EnemyFootStepsData fs_walk = { 0, 2, { { 10, 1, KIL_BONE_FOOT_R }, { 28, 1, KIL_BONE_FOOT_L } } };
static const EnemyFmMotion fm_back = { 30, ENEMY_FM_PARAM_Z_ONLY, { -832, -1392, -3023, -4192, -4208, -4975, -4975, -5120, -5120, -5120, -5120,
    -5120, -5120, -5120, -5120, -5120, -5120, -5120, -5120, -5120, -5120, -5120, -1968, -1359, -1376, -992, -519, -519, 400, 0 } };
static const EnemyFootStepsData fs_back = { 0, 2, { { 19, 1, KIL_BONE_FOOT_R }, { 23, 1, KIL_BONE_FOOT_L } } };
static const EnemyFootStepsData fs_run = { 0, 2, { { 8, 1, KIL_BONE_FOOT_R }, { 19, 1, KIL_BONE_FOOT_L } } };
static const EnemyFootStepsData fs_dmh1s = { 0, 1, { { 12, 1, KIL_BONE_FOOT_L } } };
static const EnemyFootStepsData fs_dmh2s = { 0, 4, { { 11, 1, KIL_BONE_FOOT_R }, { 16, 1, KIL_BONE_FOOT_L }, { 33, 1, KIL_BONE_FOOT_R },
    { 47, 1, KIL_BONE_FOOT_L } } };
static const EnemyFootStepsData fs_dms1s = { 0, 1, { { 16, 1, KIL_BONE_FOOT_L } } };
static const EnemyFootStepsData fs_dms2s = { 0, 1, { { 24, 1, KIL_BONE_FOOT_R } } };
/* the sound of his body on the ground. BUG (original): both say 2 and have only one entry, so EnemyAnimeProcess takes what lies behind them for the
   second. Behind fs_xxu that is a frame which never comes; behind fs_xxd it is rw_left, which reads as frame 52: when he falls on his face, the same
   sound comes once too early, 25 frames before he is down. */
static const EnemyFootStepsData fs_xxu = { SE_KILLER_FALL, 2, { { 81, 1, KIL_BONE_CHEST } } };
static const EnemyFootStepsData fs_xxd = { SE_KILLER_FALL, 2, { { 77, 1, KIL_BONE_CHEST } } };
static const EnemyRwMotion rw_left = { KIL_BONE_IK_FOOT_R, KIL_BONE_IK_FOOT_L, 1.2f, { { 0x7fff, EN_RW_LEFT_FOOT } } };
static const EnemyRwMotion rw_upu = { KIL_BONE_IK_FOOT_R, KIL_BONE_IK_FOOT_L, 1.2f, { { 74, EN_RW_LEFT_FOOT }, { 0x7fff, EN_RW_RIGHT_FOOT } } };
static const EnemyRwMotion rw_upd = { KIL_BONE_IK_FOOT_R, KIL_BONE_IK_FOOT_L, 1.2f, { { 100, EN_RW_RIGHT_FOOT }, { 0x7fff, EN_RW_LEFT_FOOT } } };
static const EnemyRwMotion rw_xxg = { KIL_BONE_IK_FOOT_R, KIL_BONE_IK_FOOT_L, 1.2f, { { 25, EN_RW_RIGHT_FOOT }, { 65, EN_RW_LEFT_FOOT },
    { 75, EN_RW_RIGHT_FOOT }, { 100, EN_RW_LEFT_FOOT }, { 0x7fff, EN_RW_RIGHT_FOOT } } };
static const EnemyFootStepsData fs_xxg = { 0, 4, { { 25, 1, KIL_BONE_FOOT_L }, { 65, 1, KIL_BONE_FOOT_R }, { 75, 1, KIL_BONE_FOOT_L },
    { 100, 1, KIL_BONE_FOOT_R } } };

/* how EnemyKillerAnimeSet goes over to the new animation */
#define INTER_USUAL               0         /* EnemyAnimeSet decides how long it takes */
#define INTER_TENTH_SECOND        1
#define INTER_AT_ONCE             2
#define INTER_HALF_SECOND         3
#define INTER_ONE_SECOND          4

static const sgVec4 effect_pos = { 56.0f, 0.0f, 12.0f, 0.0f };        /* the muzzle, from the weapon's bone */

// XBOX 0x000ae1a0 PC 0x004a97f0
int EnemyKillerCheckGun(sfObj *obj)
{
    switch (EnemyObjType(obj)) {
    case KIL_TYPE_GUN:
    case KIL_TYPE_GUN2:
    case KIL_TYPE_GUN3:
        return 1;
    }
    return 0;
}

/* The animation has moved to another skeleton: hangs the weapons on its hands and sets again how far the arms may be stretched and drawn in. */
// XBOX 0x000ae1d0 PC 0x004a9820
static void anime_change_hook(sfObj *obj)
{
    EnemyKillerSubWork *ew;
    sgIKHandle *ikh;

    ew = EnemyObjWork(obj);
    EnemyItemObjSetParentBone(ew->hand[KIL_HAND_R].weapon_obj, EnemyObjGetCharaBone(obj, KIL_BONE_WEAPON_R));
    EnemyItemObjSetParentBone(ew->hand[KIL_HAND_L].weapon_obj, EnemyObjGetCharaBone(obj, KIL_BONE_WEAPON_L));
    ikh = sgAnimeBoneIKHandle(EnemyObjCharaAnime(obj), KIL_BONE_IK_R);
    sgIKHandleSetReachConstraint(ikh, 0.95f);
    sgIKHandleSetCloseConstraint(ikh, 0.3f);
    ikh = sgAnimeBoneIKHandle(EnemyObjCharaAnime(obj), KIL_BONE_IK_L);
    sgIKHandleSetReachConstraint(ikh, 0.95f);
    sgIKHandleSetCloseConstraint(ikh, 0.3f);
}

/* turns the neck and the head to these directions in the world; bone: the head */
// XBOX 0x000ae260 PC 0x004a98b0
static void head_rot(sgBone *bone, float *neck_rot, float *head_rot)
{
    sgVec4 trot;
    sgVec4 rrot;
    sgBone *pbone;
    sgBone *gbone;

    pbone = sgBoneParent(bone);
    gbone = sgBoneParent(pbone);
    sgBoneGetAbsRot(gbone, trot);
    sgQuatConjugate(rrot, trot);
    sgQuatMul(trot, rrot, neck_rot);
    sgBoneSetLocalRot(pbone, trot);
    sgQuatConjugate(rrot, neck_rot);
    sgQuatMul(trot, rrot, head_rot);
    sgBoneSetLocalRot(bone, trot);
}

/* turns the whole arm about the shoulder, as seen from his body: rot about y, rot_v about x */
// XBOX 0x000ae2e0 PC 0x004a9940
static void arm_rot(sfObj *obj, int shoulder_bone, int ik_bone, float rot, float rot_v)
{
    sgBone *bone;
    sgIKHandle *ikh;
    float *rpos;
    sgVec4 vec;
    sgVec4 trot;
    sgVec4 trot1;
    sgVec4 trot2;
    sgVec4 brot;
    sgVec4 rrot;

    bone = EnemyObjGetCharaBone(obj, shoulder_bone);
    rpos = sgBoneAbsTrans(bone);
    EnemyObjGetCharaRot(obj, brot);
    sgQuatConjugate(rrot, brot);
    sgQuatFromAxisAngle(trot1, sg_vector_unit_y, rot);
    sgQuatFromAxisAngle(trot2, sg_vector_unit_x, rot_v);
    sgQuatMul(trot, brot, trot1);
    sgQuatMul(trot, trot, trot2);
    sgQuatMul(trot, trot, rrot);
    ikh = sgAnimeBoneIKHandle(EnemyObjCharaAnime(obj), ik_bone);
    sgIKHandleGetGoalPosition(ikh, vec);
    sgVector3Sub(vec, vec, rpos);
    sgQuatMulVector(vec, trot, vec);
    sgVector3Add(vec, rpos, vec);
    sgIKHandleSetGoalPosition(ikh, vec);
    sgQuatMul(trot, trot, sgBoneAbsRot(bone));
    sgQuatConjugate(rrot, sgBoneAbsRot(sgBoneParent(bone)));
    sgQuatMul(trot, rrot, trot);
    sgBoneSetLocalRot(bone, trot);
}

/* The pose of this frame is ready: puts on top of it where he looks, where his arms aim and how he holds his weapons. */
// XBOX 0x000ae440 PC 0x004a9ad0
static void anime_update_hook(sfObj *obj)
{
    EnemyKillerSubWork *ew;
    sgBone *bone;

    ew = EnemyObjWork(obj);
    if (ew->head_mode) {
        bone = EnemyObjGetCharaBone(obj, KIL_BONE_HEAD);
        head_rot(bone, ew->neck_rot, ew->head_rot);
    }
    if (ew->hand[KIL_HAND_R].rot_mode) arm_rot(obj, KIL_BONE_SHOULDER_R, KIL_BONE_IK_R, ew->hand[KIL_HAND_R].arm_rot, ew->hand[KIL_HAND_R].arm_rot_v);
    bone = EnemyObjGetCharaBone(obj, KIL_BONE_WEAPON_R);
    switch (EnemyObjType(obj)) {
    case KIL_TYPE_GUN:
    case KIL_TYPE_GUN2:
    case KIL_TYPE_GUN3:
        sgBoneSetLocalRot(bone, (float *)right_gun_rot);
        break;
    case KIL_TYPE_CHAINSAW:
        sgBoneSetLocalRot(bone, (float *)chain_saw_rot);
        break;
    }
    if (ew->hand[KIL_HAND_L].rot_mode) arm_rot(obj, KIL_BONE_SHOULDER_L, KIL_BONE_IK_L, ew->hand[KIL_HAND_L].arm_rot, ew->hand[KIL_HAND_L].arm_rot_v);
    bone = EnemyObjGetCharaBone(obj, KIL_BONE_WEAPON_L);
    sgBoneSetLocalRot(bone, (float *)left_gun_rot);
}

// XBOX 0x000ae510 PC 0x004a9bb0
void EnemyKillerSubConstruct(sfObj *obj)
{
    EnemyKillerSubWork *ew;
    sgBone *bone;

    ew = EnemyObjWork(obj);
    ew->animechange_hook = EnemyObjHookWorkAllocate(obj);
    EnemyObjEntryAnimeChangeHook(obj, ew->animechange_hook, anime_change_hook);
    ew->animeupdate_hook = EnemyObjHookWorkAllocate(obj);
    EnemyObjEntryAnimeUpdateHook(obj, ew->animeupdate_hook, anime_update_hook);
    switch (EnemyObjType(obj)) {
    case KIL_TYPE_PIPE:
    case KIL_TYPE_PIPE2:
        if (EnemyNowStage() == GAME_STAGE_SUBWAY) {     /* here he has the same pipe and pistol as Henry */
            ew->hand[KIL_HAND_R].weapon_obj = EnemyItemObjConstruct(ITEM_IRON_PIPE);
            ew->hand[KIL_HAND_L].weapon_obj = EnemyItemObjConstruct(ITEM_HANDGUN);
        } else {
            ew->hand[KIL_HAND_R].weapon_obj = EnemyItemObjConstruct(ITEM_KILLER_PIPE);
            ew->hand[KIL_HAND_L].weapon_obj = EnemyItemObjConstruct(ITEM_KILLER_GUN1);
        }
        break;
    case KIL_TYPE_GUN:
    case KIL_TYPE_GUN2:
    case KIL_TYPE_GUN3:
        ew->hand[KIL_HAND_R].weapon_obj = EnemyItemObjConstruct(ITEM_KILLER_GUN2);
        ew->hand[KIL_HAND_L].weapon_obj = EnemyItemObjConstruct(ITEM_KILLER_GUN2);
        break;
    case KIL_TYPE_CHAINSAW:
        ew->hand[KIL_HAND_R].weapon_obj = EnemyItemObjConstruct(ITEM_CHAIN_SAW);
        ew->hand[KIL_HAND_L].weapon_obj = EnemyItemObjConstruct(ITEM_KILLER_GUN1);
        break;
    }
    EnemyItemObjSetParentBone(ew->hand[KIL_HAND_R].weapon_obj, EnemyObjGetCharaBone(obj, KIL_BONE_WEAPON_R));
    EnemyItemObjSetParentBone(ew->hand[KIL_HAND_L].weapon_obj, EnemyObjGetCharaBone(obj, KIL_BONE_WEAPON_L));
    switch (EnemyObjType(obj)) {            /* ten bullets in each gun */
    case KIL_TYPE_GUN:
    case KIL_TYPE_GUN2:
    case KIL_TYPE_GUN3:
        ew->hand[KIL_HAND_R].bullet = 10;
        break;
    default:
        ew->hand[KIL_HAND_R].bullet = 0;
        break;
    }
    ew->hand[KIL_HAND_L].bullet = 10;
    ew->hand[KIL_HAND_R].fire_count = -1;
    ew->hand[KIL_HAND_L].fire_count = -1;
    bone = EnemyObjGetCharaBone(obj, KIL_BONE_HEAD);
    sgBoneGetAbsRot(bone, ew->head_rot);
    bone = sgBoneParent(bone);
    sgBoneGetAbsRot(bone, ew->neck_rot);
    ew->rw_work = EnemyRwWorkAllocate(obj);
    ew->fm_work = EnemyFmWorkAllocate(obj);
}

// XBOX 0x000ae650 PC 0x004a9cf0
void EnemyKillerSubDestruct(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    if (ew->hand[KIL_HAND_R].weapon_obj) EnemyItemObjDestruct(ew->hand[KIL_HAND_R].weapon_obj);
    if (ew->hand[KIL_HAND_L].weapon_obj) EnemyItemObjDestruct(ew->hand[KIL_HAND_L].weapon_obj);
}

// XBOX 0x000ae690 PC 0x004a9d30
void EnemyKillerWeaponDraw(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    if (ew->hand[KIL_HAND_R].weapon_obj) EnemyItemObjDraw(ew->hand[KIL_HAND_R].weapon_obj);
    if (ew->hand[KIL_HAND_L].weapon_obj) EnemyItemObjDraw(ew->hand[KIL_HAND_L].weapon_obj);
}

// XBOX 0x000ae6d0 PC 0x004a9d70
void EnemyKillerWeaponHidden(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    if (ew->hand[KIL_HAND_R].weapon_obj) EnemyItemObjHidden(ew->hand[KIL_HAND_R].weapon_obj);
    if (ew->hand[KIL_HAND_L].weapon_obj) EnemyItemObjHidden(ew->hand[KIL_HAND_L].weapon_obj);
}

/* where he can be hit: a box around him, standing ... */
// XBOX 0x000ae710 PC 0x004a9db0
void EnemyKillerSetHit(sfObj *obj)
{
    EnemyKillerSubWork *ew;                 /* never read */
    sgOBB obb;
    sgAABB aabb;

    ew = EnemyObjWork(obj);
    sgVectorClear(aabb.bmin);
    sgVectorClear(aabb.bmax);
    aabb.bmin[0] = aabb.bmin[2] = METER(-0.3f);
    aabb.bmax[0] = aabb.bmax[2] = METER(0.3f);
    aabb.bmin[1] = METER(-1.8f);
    sgOBBFromAABB(&obb, &aabb);
    EnemyClPartSetObbFollowBone(obj, 0, -1, &obb, EN_CL_TTYPE_ENEMY_TARGET);
}

/* ... or on the ground */
// XBOX 0x000ae790 PC 0x004a9e30
void EnemyKillerSetLieHit(sfObj *obj)
{
    EnemyKillerSubWork *ew;                 /* never read */
    sgOBB obb;
    sgAABB aabb;

    ew = EnemyObjWork(obj);
    sgVectorClear(aabb.bmin);
    sgVectorClear(aabb.bmax);
    aabb.bmin[0] = aabb.bmin[2] = METER(-0.3f);
    aabb.bmax[0] = aabb.bmax[2] = METER(0.3f);
    aabb.bmin[1] = METER(-0.6f);
    sgOBBFromAABB(&obb, &aabb);
    EnemyClPartSetObbFollowBone(obj, 0, -1, &obb, EN_CL_TTYPE_ENEMY_TARGET);
}

// XBOX 0x000ae810 PC 0x004a9eb0
void EnemyKillerEraseHit(sfObj *obj) { EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH); }

// XBOX 0x000ae830 PC 0x004a9ed0
void EnemyKillerSetLighting(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    if (EnemySetLightingOffByFloor(obj)) EnemySetLightingOffBySphereHit(obj, METER(2.0f));
    EnemySetLightingAndShadowByObj(ew->hand[KIL_HAND_R].weapon_obj, obj);
    EnemySetLightingAndShadowByObj(ew->hand[KIL_HAND_L].weapon_obj, obj);
}

// XBOX 0x000ae880 PC 0x004a9f20
void EnemyKillerSetTargetObj(sfObj *obj, sfObj *target)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    ew->target_obj = target;
}

// XBOX 0x000ae8a0 PC 0x004a9f40
sfObj *EnemyKillerTargetObj(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    return ew->target_obj;
}

/* ---------------------------------------------------------------- the head: looks at the player, or at the target. Start and End do not turn it at
   once: it follows by 180 degrees a second, and the neck goes three tenths of the way */
// XBOX 0x000ae8c0 PC 0x004a9f60
void EnemyKillerHeadControlStart(sfObj *obj)
{
    EnemyKillerSubWork *ew;
    sgBone *bone;

    ew = EnemyObjWork(obj);
    if (!ew->head_mode) {
        bone = EnemyObjGetCharaBone(obj, KIL_BONE_HEAD);
        sgBoneGetAbsRot(bone, ew->head_rot);
        bone = sgBoneParent(bone);
        sgBoneGetAbsRot(bone, ew->neck_rot);
    }
    ew->head_mode = KIL_CONTROL_AIM;
}

// XBOX 0x000ae910 PC 0x004a9fb0
void EnemyKillerHeadControlEnd(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    if (ew->head_mode == KIL_CONTROL_AIM) ew->head_mode = KIL_CONTROL_END;
}

// XBOX 0x000ae930 PC 0x004a9fd0
void EnemyKillerHeadControlEndForce(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    ew->head_mode = KIL_CONTROL_NONE;
}

// XBOX 0x000ae950 PC 0x004a9ff0
void EnemyKillerHeadControl(sfObj *obj)
{
    EnemyKillerSubWork *ew;
    sgVec4 pos;
    sgVec4 ppos;
    sgVec4 vec;
    sgVec4 rot;
    sgVec4 trot;
    sgVec4 rrot;
    float dt;

    ew = EnemyObjWork(obj);
    EnemyObjGetCharaPos(obj, pos);
    pos[1] -= METER(1.6f);
    EnemyObjGetCharaBoneRot(obj, KIL_BONE_CHEST, rot);
    dt = RAD(180.0f) * EnemySecondPerFrame();
    switch (ew->head_mode) {
    case KIL_CONTROL_NONE:
        return;
    case KIL_CONTROL_AIM:
        if (ew->target_obj) {
            if (EnemyObjIsExistence(ew->target_obj)) {
                EnemyObjGetTargetPos(ew->target_obj, ppos);
            } else {
                ew->target_obj = 0;
                ew->head_mode = KIL_CONTROL_END;
                break;
            }
        } else {
            sgVectorCopy(ppos, EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER));
        }
        sgVector3Sub(vec, ppos, pos);
        /* toward him, but at most 75 degrees away from where the chest looks */
        sgQuatConjugate(rrot, rot);
        sgQuatMulVector(vec, rrot, vec);
        if (vec[2] < 0.0f) vec[1] = 0.0f;
        EnemyCalcRotFrontVector(trot, vec);
        EnemyQuatLimitAngle(trot, trot, RAD(75.0f));
        sgQuatMul(trot, rot, trot);
        EnemyQuatLerpLimitAngle(trot, ew->head_rot, trot, dt);
        EnemyQuatLerpLimitAngle(ew->head_rot, rot, trot, RAD(75.0f));
        break;
    case KIL_CONTROL_END:
        if (!EnemyQuatLerpLimitAngle(ew->head_rot, ew->head_rot, rot, dt)) ew->head_mode = KIL_CONTROL_NONE;
        break;
    }
    sgQuatSlerp(ew->neck_rot, rot, ew->head_rot, 0.3f);
}

/* ---------------------------------------------------------------- the arms: aim, by 45 degrees a second. End lets them sink back at the same speed;
   with Wait they stay as they are until Restart (only in the last fight) */
// XBOX 0x000aeaf0 PC 0x004aa1d0
void EnemyKillerRightHandControlStart(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);

    if (!ew->hand[KIL_HAND_R].rot_mode) {
        ew->hand[KIL_HAND_R].arm_rot = 0.0f;
        ew->hand[KIL_HAND_R].arm_rot_v = 0.0f;
    }
    ew->hand[KIL_HAND_R].rot_mode = KIL_CONTROL_AIM;
}

// XBOX 0x000aeb20 PC 0x004aa200
void EnemyKillerLeftHandControlStart(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);

    if (!ew->hand[KIL_HAND_L].rot_mode) {
        ew->hand[KIL_HAND_L].arm_rot = 0.0f;
        ew->hand[KIL_HAND_L].arm_rot_v = 0.0f;
    }
    ew->hand[KIL_HAND_L].rot_mode = KIL_CONTROL_AIM;
}

// XBOX 0x000aeb50 PC 0x004aa230
void EnemyKillerHandControlWait(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    if (ew->hand[KIL_HAND_R].rot_mode == KIL_CONTROL_AIM) ew->hand[KIL_HAND_R].rot_mode = KIL_CONTROL_WAIT;
    if (ew->hand[KIL_HAND_L].rot_mode == KIL_CONTROL_AIM) ew->hand[KIL_HAND_L].rot_mode = KIL_CONTROL_WAIT;
}

// XBOX 0x000aeb80 PC 0x004aa260
void EnemyKillerHandControlRestart(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    if (ew->hand[KIL_HAND_R].rot_mode == KIL_CONTROL_WAIT) ew->hand[KIL_HAND_R].rot_mode = KIL_CONTROL_AIM;
    if (ew->hand[KIL_HAND_L].rot_mode == KIL_CONTROL_WAIT) ew->hand[KIL_HAND_L].rot_mode = KIL_CONTROL_AIM;
}

// XBOX 0x000aebb0 PC 0x004aa290
void EnemyKillerHandControlEnd(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    if (ew->hand[KIL_HAND_R].rot_mode == KIL_CONTROL_AIM || ew->hand[KIL_HAND_R].rot_mode == KIL_CONTROL_WAIT) {
        ew->hand[KIL_HAND_R].rot_mode = KIL_CONTROL_END;
    }
    if (ew->hand[KIL_HAND_L].rot_mode == KIL_CONTROL_AIM || ew->hand[KIL_HAND_L].rot_mode == KIL_CONTROL_WAIT) {
        ew->hand[KIL_HAND_L].rot_mode = KIL_CONTROL_END;
    }
}

// XBOX 0x000aebf0 PC 0x004aa2d0
void EnemyKillerHandControlEndForce(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    ew->hand[KIL_HAND_R].rot_mode = KIL_CONTROL_NONE;
    ew->hand[KIL_HAND_L].rot_mode = KIL_CONTROL_NONE;
}

/* One frame of one arm; also counts the frames of its flash. */
// XBOX 0x000aec10 PC 0x004aa2f0
static void hand_control(sfObj *obj, EnemyKillerHand *pkh)
{
    EnemyKillerSubWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rrot;
    sgVec4 quat;
    float r;
    float tr;
    float dt;
    int f;

    if (pkh->fire_count >= 0) {
        pkh->fire_count++;
        if (pkh->fire_count > 3) pkh->fire_count = -1;
    }
    if (pkh->rot_mode == KIL_CONTROL_NONE || pkh->rot_mode == KIL_CONTROL_WAIT) return;
    ew = EnemyObjWork(obj);
    dt = RAD(45.0f) * EnemySecondPerFrame();
    r = pkh->arm_rot;
    if (pkh->rot_mode == KIL_CONTROL_AIM) {
        pos = EnemyObjTargetPos(obj);
        if (ew->target_obj) {
            sgVectorCopy(tpos, EnemyObjTargetPos(ew->target_obj));
        } else if (!EnemyIsPlayerDead(ENEMY_PLAYER_TYPE_PLAYER)) {
            sgVectorCopy(tpos, EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER));
            tpos[1] += 60.0f;               /* 30 cm below his eyes */
        } else {
            sgVectorCopy(tpos, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER));
            tpos[1] -= METER(0.7f);         /* 70 cm above his feet */
        }
        /* sideways: measured from the chest, then as seen from his body, for that is how arm_rot is used. What the 5% more are for is not known */
        sgVector3Sub(vec, tpos, pos);
        sgQuatConjugate(rrot, sgBoneAbsRot(EnemyObjGetCharaBone(obj, KIL_BONE_CHEST)));
        sgQuatMulVector(vec, rrot, vec);
        tr = sgVu0Atan(vec);
        tr = sgMathClampF(tr, RAD(-80.0f), RAD(80.0f));
        sgQuatMul(quat, rrot, EnemyObjCharaRot(obj));
        tr -= 1.05f * EnemyQuatToAngle(quat);
        r = EnemyCloseToTargetAngle(r, tr, dt);
        pkh->arm_rot = r;
        /* up and down, once it is turned sideways */
        sgQuatFromAxisAngle(quat, sg_vector_unit_y, -r);
        sgQuatMulVector(vec, quat, vec);
        tr = sgMathAtan2F(-vec[1], vec[2]);
        tr = sgMathClampF(tr, RAD(-80.0f), RAD(80.0f));
        pkh->arm_rot_v = EnemyCloseToTargetAngle(pkh->arm_rot_v, tr, dt);
    } else {
        f = 0;
        if (r > dt) {
            r -= dt;
        } else if (r < -dt) {
            r += dt;
        } else {
            r = 0.0f;
            f = 1;
        }
        pkh->arm_rot = r;
        r = pkh->arm_rot_v;
        if (r > dt) {
            r -= dt;
        } else if (r < -dt) {
            r += dt;
        } else {
            r = 0.0f;
            if (f) pkh->rot_mode = KIL_CONTROL_NONE;
        }
        pkh->arm_rot_v = r;
    }
}

// XBOX 0x000aeee0 PC 0x004aa5e0
void EnemyKillerHandControl(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    hand_control(obj, &ew->hand[KIL_HAND_R]);
    hand_control(obj, &ew->hand[KIL_HAND_L]);
}

/* ---------------------------------------------------------------- fighting */
// XBOX 0x000aef10 PC 0x004aa610
int EnemyKillerCanAttack(sfObj *obj) { return EnemyMayAttackPlayer(ENEMY_PLAYER_TYPE_PLAYER) != 0; }
// XBOX 0x000aef30 PC 0x004aa630
int EnemyKillerCanFinish(sfObj *obj) { return EnemyIsPlayerDead(ENEMY_PLAYER_TYPE_PLAYER) != 0; }

// XBOX 0x000aef50 PC 0x004aa650
int EnemyKillerCheckShootRange(sfObj *obj)
{
    float *pos;
    float *ppos;
    sgVec4 vec;
    float d;

    pos = EnemyObjTargetPos(obj);
    ppos = EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER);
    sgVector3Sub(vec, ppos, pos);
    d = sgVector3NormalizeLen(vec, vec);
    if (d > METER(15.0f)) return KIL_SHOOT_RANGE_OUT;
    vec[1] = 0.0f;
    if (EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj)) < COS45) return KIL_SHOOT_RANGE_OUT;
    if (EnemyGetPlayerDirDiff(ENEMY_PLAYER_TYPE_PLAYER, pos) < -COS45) return KIL_SHOOT_RANGE_BACK;
    return EnemyClCheckHitOnlyWall(0, pos, ppos) == EN_CL_RESULT_NOTHING;
}

// XBOX 0x000af010 PC 0x004aa720
void EnemyKillerReload(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    if (EnemyKillerCheckGun(obj)) ew->hand[KIL_HAND_R].bullet = 10;
    ew->hand[KIL_HAND_L].bullet = 10;
}

// XBOX 0x000af050 PC 0x004aa760
int EnemyKillerBulletRest(sfObj *obj, int lr)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    return ew->hand[lr].bullet;
}

// XBOX 0x000af070 PC 0x004aa780
int EnemyKillerCanUseWeapon(sfObj *obj)
{
    if (!EnemyKillerCheckGun(obj) || EnemyKillerBulletRest(obj, KIL_HAND_R) > 0 || EnemyKillerBulletRest(obj, KIL_HAND_L) > 0) return 1;
    return 0;
}

// XBOX 0x000af0c0 PC 0x004aa7d0
int EnemyKillerCanUseGun(sfObj *obj)
{
    if (EnemyKillerBulletRest(obj, KIL_HAND_R) > 0 || EnemyKillerBulletRest(obj, KIL_HAND_L) > 0) return 1;
    return 0;
}

/* One shot. It goes 15 m where the gun points; but if the player stands nearer than two meters before him it goes at the player, also when he aims at
   another enemy. In both cases it rises or falls only half as much as that direction does. */
// XBOX 0x000af0f0 PC 0x004aa800
void EnemyKillerShoot(sfObj *obj, int hand, BattleAttackKind kind)
{
    EnemyKillerSubWork *ew;
    sgBone *bone;
    float *wpos;
    float *ppos;
    sgVec4 vec;
    float d;

    ew = EnemyObjWork(obj);
    ew->hand[hand].bullet--;
    ew->hand[hand].fire_count = 0;
    EnemyBattleAttackStart(obj, 0, kind, -1.0f, -1.0f, SF_CLD_TYPE_LINE, EN_ATTACK_DIR_MOVE);
    bone = EnemyObjGetCharaBone(obj, hand == KIL_HAND_R ? KIL_BONE_WEAPON_R : KIL_BONE_WEAPON_L);
    wpos = sgBoneAbsTrans(bone);
    ppos = EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER);
    sgVector3Sub(vec, ppos, wpos);
    d = sgVector3NormalizeLen(vec, vec);
    if (d < METER(2.0f) && (vec[1] = 0.0f, EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj)) > COS60)) sgVector3Sub(vec, ppos, wpos);
    else EnemyQuatToVectorX(vec, sgBoneAbsRot(bone));
    sgVector3Scale(vec, vec, METER(15.0f));
    vec[1] *= 0.5f;
    sgVector3Add(vec, wpos, vec);
    EnemyBattleAttackSetLine(obj, 0, wpos, vec);
    EnemySoundCallFixTX(obj, SE_REVOLVER);
}

/* ---------------------------------------------------------------- moving. He walks at 2 m a second and runs at 4; how the other animations carry
   him stands in the tables above */
// XBOX 0x000af230 PC 0x004aa990
void EnemyKillerSubMove(sfObj *obj)
{
    EnemyKillerSubWork *ew;
    float d;
    sgVec4 vec;

    ew = EnemyObjWork(obj);
    EnemyRwMove(obj, ew->rw_work);
    EnemyFmMove(obj, ew->fm_work);
    d = 0.0f;
    switch (EnemyObjAnimeNum(obj)) {
    case EN_KIL_ANM_WALK:
        d = METER(2.0f) * EnemyAnimeMixerRatio(obj);
        break;
    case EN_KIL_ANM_RUN:
        d = METER(2.0f) + METER(2.0f) * EnemyAnimeMixerRatio(obj);
        break;
    }
    if (d > 0.0f) {
        EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
        sgVector3Scale(vec, vec, d * EnemySecondPerFrame());
        EnemyClAddMove(obj, vec);
    }
}

/* Starts an animation, with how it is to begin, how fast it plays, how far it carries him and when his steps are heard. */
// XBOX 0x000af2e0 PC 0x004aaa50
void EnemyKillerAnimeSet(sfObj *obj, EnemyKillerAnime anime)
{
    EnemyKillerSubWork *ew;
    EnemyKillerAnime old_anime;
    int f;                                  /* 1: the arms do not aim during this animation */
    int eh;                                 /* INTER_... */
    EnemyRwMotion *prw;
    EnemyFmMotion *pfm;
    EnemyFootStepsData *pfs;

    ew = EnemyObjWork(obj);
    old_anime = EnemyObjAnimeNum(obj);
    eh = INTER_USUAL;
    f = 0;
    switch (anime) {
    case EN_KIL_ANM_ROTU:
    case EN_KIL_ANM_ROTD:
        if (old_anime == EN_KIL_ANM_DEADU || old_anime == EN_KIL_ANM_DEADD) {
            eh = INTER_HALF_SECOND;
            break;
        }
        /* fall through */
    case EN_KIL_ANM_DMH1:
    case EN_KIL_ANM_DMH2:
    case EN_KIL_ANM_DMH1S:
    case EN_KIL_ANM_DMH2S:
    case EN_KIL_ANM_DMP1:
    case EN_KIL_ANM_DMP2:
    case EN_KIL_ANM_DMP1S:
    case EN_KIL_ANM_DMP2S:
    case EN_KIL_ANM_DMS1:
    case EN_KIL_ANM_DMS2:
    case EN_KIL_ANM_DMS1S:
    case EN_KIL_ANM_DMS2S:
    case EN_KIL_ANM_UPU:
    case EN_KIL_ANM_UPD:
        f = 1;
        /* fall through */
    case EN_KIL_ANM_GUNR2:
    case EN_KIL_ANM_GUNL2:
    case EN_KIL_ANM_GUNB2:
        eh = INTER_TENTH_SECOND;
        break;
    case EN_KIL_ANM_DNTU:
    case EN_KIL_ANM_DNTD:
        if (old_anime == EN_KIL_ANM_UPU || old_anime == EN_KIL_ANM_UPD) eh = INTER_ONE_SECOND;
        else eh = INTER_TENTH_SECOND;
        f = 1;
        break;
    case EN_KIL_ANM_GUNR3:
    case EN_KIL_ANM_GUNL3:
    case EN_KIL_ANM_GUNB3:
    case EN_KIL_ANM_GUNR4:
    case EN_KIL_ANM_GUNL4:
    case EN_KIL_ANM_GUNB4:
        eh = INTER_AT_ONCE;
        break;
    case EN_KIL_ANM_XXU:
    case EN_KIL_ANM_XXD:
    case EN_KIL_ANM_XXG:
    case EN_KIL_ANM_TURN:
        f = 1;
        /* fall through */
    case EN_KIL_ANM_CHA1:
    case EN_KIL_ANM_CHB1:
    case EN_KIL_ANM_CHA3:
    case EN_KIL_ANM_CHB3:
        eh = INTER_HALF_SECOND;
        break;
    case EN_KIL_ANM_PIPEA:
    case EN_KIL_ANM_PIPEB:
        eh = INTER_ONE_SECOND;
        /* fall through */
    case EN_KIL_ANM_NT:
    case EN_KIL_ANM_WALK:
    case EN_KIL_ANM_RUN:
        f = 1;
        break;
    case EN_KIL_ANM_BAS0:
    case EN_KIL_ANM_BAS1:
        EnemyKillerHeadControlEndForce(obj);
        f = 1;
        eh = INTER_ONE_SECOND;
        break;
    }
    if (f) EnemyKillerHandControlEndForce(obj);

    switch (eh) {
    case INTER_ONE_SECOND:
        EnemyObjSetAnimeNum(obj, ANIME_RESTART);
        EnemyAnimeSetInterWithTime(obj, anime, 1.0f);
        break;
    case INTER_HALF_SECOND:
        EnemyAnimeSetInterWithTime(obj, anime, 0.5f);
        break;
    case INTER_AT_ONCE:
        EnemyAnimeSetForce(obj, anime);
        break;
    case INTER_TENTH_SECOND:
        EnemyObjSetAnimeNum(obj, ANIME_RESTART);
        EnemyAnimeSetInterWithTime(obj, anime, 0.1f);
        break;
    default:
        EnemyAnimeSet(obj, anime);
        break;
    }

    switch (anime) {                        /* some at a speed of their own, at random each time */
    case EN_KIL_ANM_GUNR1:
    case EN_KIL_ANM_GUNL1:
    case EN_KIL_ANM_GUNR4:
    case EN_KIL_ANM_GUNL4:
        EnemyAnimeSetSpeed(obj, 1.0f + sgMathRandF());
        break;
    case EN_KIL_ANM_PIPEA:
    case EN_KIL_ANM_PIPEB:
        EnemyAnimeSetSpeed(obj, 1.0f + 0.5f * sgMathRandF());
        break;
    case EN_KIL_ANM_DMH1:
    case EN_KIL_ANM_DMH2:
    case EN_KIL_ANM_DMH1S:
    case EN_KIL_ANM_DMH2S:
    case EN_KIL_ANM_DMP1:
    case EN_KIL_ANM_DMP2:
    case EN_KIL_ANM_DMP1S:
    case EN_KIL_ANM_DMP2S:
    case EN_KIL_ANM_DMS1:
    case EN_KIL_ANM_DMS2:
    case EN_KIL_ANM_DMS1S:
    case EN_KIL_ANM_DMS2S:
        EnemyAnimeSetSpeed(obj, 0.8f + 0.2f * sgMathRandF());
        break;
    }

    prw = 0;
    pfm = 0;
    pfs = 0;
    switch (anime) {
    case EN_KIL_ANM_WALK:
        pfs = (EnemyFootStepsData *)&fs_walk;
        break;
    case EN_KIL_ANM_BACK:
        pfm = (EnemyFmMotion *)&fm_back;
        pfs = (EnemyFootStepsData *)&fs_back;
        break;
    case EN_KIL_ANM_RUN:
        pfs = (EnemyFootStepsData *)&fs_run;
        break;
    case EN_KIL_ANM_DMH1S:
        pfs = (EnemyFootStepsData *)&fs_dmh1s;
        break;
    case EN_KIL_ANM_DMH2S:
        pfs = (EnemyFootStepsData *)&fs_dmh2s;
        break;
    case EN_KIL_ANM_DMS1S:
        pfs = (EnemyFootStepsData *)&fs_dms1s;
        break;
    case EN_KIL_ANM_DMS2S:
        pfs = (EnemyFootStepsData *)&fs_dms2s;
        break;
    case EN_KIL_ANM_XXU:
        prw = (EnemyRwMotion *)&rw_left;
        pfs = (EnemyFootStepsData *)&fs_xxu;
        break;
    case EN_KIL_ANM_XXD:
        prw = (EnemyRwMotion *)&rw_left;
        pfs = (EnemyFootStepsData *)&fs_xxd;
        break;
    case EN_KIL_ANM_UPU:
        prw = (EnemyRwMotion *)&rw_upu;
        break;
    case EN_KIL_ANM_UPD:
        prw = (EnemyRwMotion *)&rw_upd;
        break;
    case EN_KIL_ANM_XXG:
        prw = (EnemyRwMotion *)&rw_xxg;
        pfs = (EnemyFootStepsData *)&fs_xxg;
        break;
    }
    EnemyRwMotionSet(ew->rw_work, prw);
    EnemyFmMotionSet(ew->fm_work, pfm);
    EnemyAnimeSetFootStepsData(obj, pfs);
}

/* Starts the animation that fits a hit. In the last stage it is always the stronger one of the two (S). */
// XBOX 0x000af5e0 PC 0x004aad50
void EnemyKillerSetDamageMotion(sfObj *obj, EnemyBattleDamage *bd)
{
    EnemyKillerSubWork *ew;
    sgVec4 dir;
    sgVec4 rrot;
    int motion;
    int back;                               /* 1: hit from behind */

    ew = EnemyObjWork(obj);
    sgQuatConjugate(rrot, EnemyObjCharaRot(obj));
    sgQuatMulVector(dir, rrot, bd->dir);
    if (dir[2] <= 0.0f) back = 0;
    else back = 1;
    switch (bd->type) {
    default:
        motion = EN_KIL_ANM_DMH1 + back;
        break;
    case BDT_REVOLVER:
        motion = EN_KIL_ANM_DMH1S + back;
        break;
    case BDT_PIPE:
    case BDT_BAT:
    case BDT_CLUB:
    case BDT_BOTTLE:
        motion = EN_KIL_ANM_DMP1 + back;
        break;
    case BDT_PIPE_ST:
    case BDT_BAT_ST:
    case BDT_CLUB_ST:
    case BDT_SCOOP:
    case BDT_HATCHET:
    case BDT_HATCHET_ST:
    case BDT_PICK:
    case BDT_PICK_ST:
        motion = EN_KIL_ANM_DMP1S + back;
        break;
    case BDT_CUTTER:
    case BDT_BOTTLE_ST:
    case BDT_CHAINSAW:
    case BDT_CHAINSAW_ST:
        motion = EN_KIL_ANM_DMS1 + back;
        break;
    case BDT_CUTTER_ST:
    case BDT_SCOOP_ST:
    case BDT_STUNGUN:
        motion = EN_KIL_ANM_DMS1S + back;
        break;
    }
    if (EnemyNowStage() == GAME_STAGE_LAST) {
        switch (motion) {
        case EN_KIL_ANM_DMH1: motion = EN_KIL_ANM_DMH1S; break;
        case EN_KIL_ANM_DMH2: motion = EN_KIL_ANM_DMH2S; break;
        case EN_KIL_ANM_DMP1: motion = EN_KIL_ANM_DMP1S; break;
        case EN_KIL_ANM_DMP2: motion = EN_KIL_ANM_DMP2S; break;
        case EN_KIL_ANM_DMS1: motion = EN_KIL_ANM_DMS1S; break;
        case EN_KIL_ANM_DMS2: motion = EN_KIL_ANM_DMS2S; break;
        }
    }
    EnemyKillerAnimeSet(obj, motion);
    ew->falling_direction = back;
}

/* ---------------------------------------------------------------- the flash at the muzzle */
/* count: the frame of the flash, 0 to 2 */
// XBOX 0x000af710 PC 0x004aae90
static void set_gun_effect(sgBone *bone, int count)
{
    sgVec4 tpos;

    if (!bone) return;
    sgQuatMulVector(tpos, sgBoneAbsRot(bone), (float *)effect_pos);
    sgVector3Add(tpos, sgBoneAbsTrans(bone), tpos);
    PlayerGunEffectDraw(tpos, count, 48);
}

// XBOX 0x000af770 PC 0x004aaf00
void EnemyKillerSubDraw(sfObj *obj)
{
    EnemyKillerSubWork *ew = EnemyObjWork(obj);
    if (ew->hand[KIL_HAND_R].fire_count >= 0) set_gun_effect(EnemyObjGetCharaBone(obj, KIL_BONE_WEAPON_R), ew->hand[KIL_HAND_R].fire_count - 1);
    if (ew->hand[KIL_HAND_L].fire_count >= 0) set_gun_effect(EnemyObjGetCharaBone(obj, KIL_BONE_WEAPON_L), ew->hand[KIL_HAND_L].fire_count - 1);
}

/* ---------------------------------------------------------------- the sounds of hits: of one that stops him or strikes him on the ground, and of one
   that does not stop him */
// XBOX 0x000af7d0 PC 0x004aaf60
void EnemyKillerDamageSoundCall(sfObj *obj, EnemyBattleDamage *bd)
{
    switch (EnemyBattleDamageSoundType(bd->kind)) {
    case EN_DAMAGE_SOUND_QUIET:
        break;
    case EN_DAMAGE_SOUND_FINISH:
        EnemySoundCallFinishFixT(obj, SE_KILLER_DAMAGE_HEAVY);
        break;
    default:
        switch (bd->kind) {
        case BAK_PLAYER_PIPE: case BAK_PLAYER_PIPE_ST:
        case BAK_PLAYER_BAT: case BAK_PLAYER_BAT_ST:
        case BAK_PLAYER_DRIVER: case BAK_PLAYER_DRIVER_ST: case BAK_PLAYER_SPOON: case BAK_PLAYER_SPOON_ST:
        case BAK_PLAYER_MID_MASHY: case BAK_PLAYER_MID_MASHY_ST: case BAK_PLAYER_MASHY_IRON: case BAK_PLAYER_MASHY_IRON_ST:
        case BAK_PLAYER_MASHY: case BAK_PLAYER_MASHY_ST: case BAK_PLAYER_SPADE_MASHY: case BAK_PLAYER_SPADE_MASHY_ST:
        case BAK_PLAYER_MASHY_NIBLICK: case BAK_PLAYER_MASHY_NIBLICK_ST: case BAK_PLAYER_PITCHER: case BAK_PLAYER_PITCHER_ST:
        case BAK_PLAYER_NIBLICK: case BAK_PLAYER_NIBLICK_ST: case BAK_PLAYER_PITCHING_WEDGE: case BAK_PLAYER_PITCHING_WEDGE_ST:
        case BAK_PLAYER_SAND_WEDGE: case BAK_PLAYER_SAND_WEDGE_ST: case BAK_PLAYER_PUTTER: case BAK_PLAYER_PUTTER_ST:
        case BAK_PLAYER_SCOOP: case BAK_PLAYER_SCOOP_ST: case BAK_PLAYER_HATCHET: case BAK_PLAYER_HATCHET_ST:
        case BAK_PLAYER_PICK: case BAK_PLAYER_PICK_ST:
        case BAK_PLAYER_EIL_HANDBAG_N: case BAK_PLAYER_EIL_HANDBAG_3_1: case BAK_PLAYER_EIL_HANDBAG_3_2: case BAK_PLAYER_EIL_HANDBAG_3_3:
        case BAK_PLAYER_EIL_HANDBAG_FINISH:
        case BAK_PLAYER_EIL_CLUB_N: case BAK_PLAYER_EIL_CLUB_3_1: case BAK_PLAYER_EIL_CLUB_3_2: case BAK_PLAYER_EIL_CLUB_3_3:
        case BAK_PLAYER_EIL_CLUB_FINISH:
        case BAK_PLAYER_EIL_ROD_N: case BAK_PLAYER_EIL_ROD_3_1: case BAK_PLAYER_EIL_ROD_3_2: case BAK_PLAYER_EIL_ROD_3_3:
        case BAK_PLAYER_EIL_ROD_FINISH:
        case BAK_PLAYER_EIL_CHAIN_N: case BAK_PLAYER_EIL_CHAIN_3_1: case BAK_PLAYER_EIL_CHAIN_3_2: case BAK_PLAYER_EIL_CHAIN_3_3:
        case BAK_PLAYER_EIL_CHAIN_FINISH:
            EnemySoundCallFixT(obj, SE_KILLER_DAMAGE_HEAVY);
            break;
        default:
            EnemySoundCallFixT(obj, SE_KILLER_DAMAGE);
            break;
        }
        break;
    }
}

// XBOX 0x000af880 PC 0x004ab010
void EnemyKillerReflectSoundCall(sfObj *obj, EnemyBattleDamage *bd)
{
    switch (EnemyBattleAttackSoundType(bd->kind)) {
    case EN_FLESH_SOUND_STRIKE:
        EnemySoundCallFixTX(obj, SE_FLESH_PIPE);
        break;
    case EN_FLESH_SOUND_CUTTER:
        EnemySoundCallFixTX(obj, SE_FLESH_KNIFE);
        break;
    case EN_FLESH_SOUND_PICK:
        EnemySoundCallFixTX(obj, SE_FLESH_PICK);
        break;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
