/* sh4/game/eileen/eil_anime.c: Eileen's animations, Cynthia's too, and what is added to them by calculation: her feet on uneven ground, her head that
   follows what she looks at, and the hand with the gun.

   The actions of eileen.c start an animation with one of the EilAnimeSet... functions. Once a frame, after she has been moved, EileenAnime plays it
   on and then corrects the pose, in this order: the feet (EilFootAdjustToGround), the head (EilTurnFace), the right hand
   (EilMachineGunAimingByIK). While she is out_of_scene there is no correction.

   A foot and the hand are placed by handles ("IK"): the handle's bone is put where the foot shall be, and the leg bends to reach it. */
#include "eileen.h"

/* XBOX: the header's EilGetHenryFace. The program's one copy, which EilEventInsane calls, stands in front of this file's functions; this line only
   says so (`extern __inline` writes the copy out here). */
// XBOX 0x000444f0
extern __inline void EilGetHenryFace(EileenWork *eil, float *v);

/* What a foot does. While she walks it is ON (stands, and stays where it came down) or OFF (in the air), by the frame of the animation; with
   ON_TO_OFF, because the leg is not long enough to stay there, and with every other animation the foot is only kept out of the ground (NORMAL). */
enum LandingStatus { LANDING_NORMAL, LANDING_ON, LANDING_ON_TO_OFF, LANDING_OFF };
#define LANDING_STEP_BEGIN      0               /* EilFootWork.landing_step: `landing` is new */
#define LANDING_STEP_GO         1               /* every frame after that, and the first too */

typedef struct EilFootWork {                    /* a foot */
    float handle_dy;                            /* 00 how far it is moved from where the animation has it; below 0: up */
    float handle_dy_aim;                        /* 04 nobody asks */
    int landing;                                /* 08 LandingStatus */
    int landing_step;                           /* 0c LANDING_STEP_... */
    sgIKHandle *handle;                         /* 10 */
    sgBone *handle_bone;                        /* 14 where the handle is: above the sole */
    sgBone *heel;                               /* 18 the bone that turns the foot */
    float heel_ratio;                           /* 1c how far the sole follows the ground's slope: 0 to 1 */
    sgVec4 foot_point;                          /* 20 where the handle is put */
    sgPlane land_plane;                         /* 30 the ground under it */
    int on_land;                                /* 40 1: it stands on the ground */
    float land_height;                          /* 44 while it is ON: the height foot_point goes to */
    float interp_rate;                          /* 48 0 to 1: how fast foot_point goes to where the foot shall be */
} EilFootWork;                                  /* 0x4c bytes */

#define FOOT_HEIGHT 30.0f                       /* from the ground to the handle of a foot that stands: 15 cm */

static EilFootWork left_footwork;
static EilFootWork right_footwork;

static void EilFootWorkConstruct(EilFootWork *footwork, sgIKHandle *handle, sgBone *heel)
{
    footwork->handle_dy = 0.0f;
    footwork->handle_dy_aim = 0.0f;
    footwork->landing = LANDING_NORMAL;
    footwork->handle = handle;
    footwork->handle_bone = sgIKHandleBone(handle);
    footwork->heel = heel;
    sgBoneGetAbsTrans(footwork->handle_bone, footwork->foot_point);
}

/* These four change `landing`. A foot that is ON_TO_OFF does not go back to ON. */
static void EilFootWorkLandLeave(EilFootWork *footwork)
{
    if (footwork->landing != LANDING_NORMAL) {
        footwork->landing = LANDING_NORMAL;
        footwork->landing_step = LANDING_STEP_BEGIN;
    }
}

static void EilFootWorkLandOn(EilFootWork *footwork)
{
    if (footwork->landing != LANDING_ON && footwork->landing != LANDING_ON_TO_OFF) {
        footwork->landing = LANDING_ON;
        footwork->landing_step = LANDING_STEP_BEGIN;
    }
}

static void EilFootWorkLandOnToOff(EilFootWork *footwork)
{
    if (footwork->landing != LANDING_ON_TO_OFF) {
        footwork->landing = LANDING_ON_TO_OFF;
        footwork->landing_step = LANDING_STEP_BEGIN;
    }
}

static void EilFootWorkLandOff(EilFootWork *footwork)
{
    if (footwork->landing != LANDING_OFF) {
        footwork->landing = LANDING_OFF;
        footwork->landing_step = LANDING_STEP_BEGIN;
    }
}

static void EilFootWorkSetDefault(EilFootWork *footwork)
{
    footwork->handle_dy = 0.0f;
    footwork->handle_dy_aim = 0.0f;
    footwork->landing = LANDING_NORMAL;
    sgBoneGetAbsTrans(footwork->handle_bone, footwork->foot_point);
}

/* Returns the next height on the way from now to goal, at most 2 cm further. */
static __inline float foot_towards(float now, float goal)
{
    if (sgMathAbsF(now - goal) <= 4.0f) return goal;
    if (now > goal) return now - 4.0f;
    return now + 4.0f;
}

/* Could the leg reach the goal the last time? */
static __inline sgIKSolveResult foot_handle_result(sgIKHandle *handle) { if (!handle) return SG_IK_RESULT_NONE; return handle->solve_result; }

/* The foot is in the air. It is moved by the difference between the ground half a meter before her and the ground she stands on: up as far as that is
   higher, down only a little; but it is always kept above the ground below it. If there is no ground below it at all, it rises by 2 cm in every
   frame. */
// XBOX 0x00044520 PC 0x0043d120
static void EilFootWorkWhenOff(EilFootWork *footwork, EileenWork *eil)
{
    sgVec4 goal_pos;
    float dy;
    float h;

    switch (footwork->landing_step) {
    case LANDING_STEP_BEGIN:
        footwork->interp_rate = 0.0f;
        footwork->landing_step++;
        /* fall through */
    case LANDING_STEP_GO:
        footwork->on_land = 0;
        footwork->interp_rate += 0.3f;
        if (footwork->interp_rate > 1.0f) footwork->interp_rate = 1.0f;

        dy = eil->front_height - eil->local_pos[1];
        if (sgMathAbsF(dy) > METER(0.5f)) {
            dy = 0.0f;
        } else if (dy > 8.0f) {                 /* more than 4 cm down */
            dy = 4.0f;
        }
        sgBoneGetAbsTrans(footwork->handle_bone, goal_pos);
        h = CheckPointHeight(goal_pos);
        h -= FOOT_HEIGHT + 4.0f;
        h -= goal_pos[1];
        if (h < dy) dy = h;

        footwork->handle_dy_aim = dy;
        footwork->handle_dy = foot_towards(footwork->handle_dy, dy);
        goal_pos[1] += footwork->handle_dy;
        sgVector3Lerp(footwork->foot_point, footwork->foot_point, goal_pos, footwork->interp_rate);
        sgBoneSetAbsTrans(footwork->handle_bone, footwork->foot_point);
    }
}

/* The foot stands: it stays where it came down, while she goes on over it. When the leg cannot reach it any more it is let go (ON_TO_OFF). */
// XBOX 0x00044680 PC 0x0043d290
static void EilFootWorkWhenOn(EilFootWork *footwork, EileenWork *eil)
{
    sgVec4 goal_pos;
    float h;

    switch (footwork->landing_step) {
    case LANDING_STEP_BEGIN:                    /* it comes down: where to? */
        sgBoneGetAbsTrans(footwork->handle_bone, goal_pos);
        goal_pos[1] += footwork->handle_dy;
        h = CheckPointSlope(goal_pos, &footwork->land_plane);
        h -= FOOT_HEIGHT;
        if (sgMathAbsF(h - goal_pos[1]) > METER(0.5f)) h = eil->local_pos[1] - FOOT_HEIGHT;
        sgVectorCopy(footwork->foot_point, goal_pos);
        footwork->land_height = h;
        footwork->landing_step++;
        /* fall through */
    case LANDING_STEP_GO:
        if (foot_handle_result(footwork->handle) == SG_IK_RESULT_BEYOND) {
            sgBoneSetAbsTrans(footwork->handle_bone, footwork->foot_point);
            EilFootWorkLandOnToOff(footwork);
        } else {
            footwork->on_land = 1;
            footwork->foot_point[1] = foot_towards(footwork->foot_point[1], footwork->land_height);
            sgBoneSetAbsTrans(footwork->handle_bone, footwork->foot_point);
        }
    }
}

/* Every other pose: the foot is moved only up, out of the ground, never down to it. */
// XBOX 0x000447d0 PC 0x0043d3e0
static void EilFootWorkNormal(EilFootWork *footwork, EileenWork *eil)
{
    sgVec4 goal_pos;
    float dy;

    switch (footwork->landing_step) {
    case LANDING_STEP_BEGIN:
        footwork->handle_dy = 0.0f;
        footwork->interp_rate = 0.0f;
        footwork->landing_step++;
        /* fall through */
    case LANDING_STEP_GO:
        footwork->interp_rate += 0.2f;
        if (footwork->interp_rate > 1.0f) footwork->interp_rate = 1.0f;
        sgBoneGetAbsTrans(footwork->handle_bone, goal_pos);
        dy = CheckPointSlope(goal_pos, &footwork->land_plane);
        dy -= FOOT_HEIGHT;
        dy -= goal_pos[1];
        if (sgMathAbsF(dy) > METER(0.5f)) dy = 0.0f;
        if (dy < 1.0f) footwork->on_land = 1;
        else footwork->on_land = 0;
        if (dy > 0.0f) dy = 0.0f;
        footwork->handle_dy = foot_towards(footwork->handle_dy, dy);
        goal_pos[1] += footwork->handle_dy;
        sgVector3Lerp(footwork->foot_point, footwork->foot_point, goal_pos, footwork->interp_rate);
        sgBoneSetAbsTrans(footwork->handle_bone, footwork->foot_point);
        sgBoneCalcLocalCoordinate(footwork->handle_bone);
    }
}

/* Turns the foot so that its sole lies on the ground, within about 14 frames. In the air the turn is gone at once. */
// XBOX 0x00044910 PC 0x0043d560
static void EilFootWorkSolveToe(EilFootWork *footwork)
{
    sgBone *heel;
    sgVec4 dquat, heel_rot;
    sgMat4 heel_mat;
    float angle, ratio;

    heel = footwork->heel;
    if (heel) {
        sgBoneGetAbsRot(heel, heel_rot);
        if (!footwork->on_land) {
            sgVectorCopy(dquat, sg_vector_unit_w);
            ratio = -0.07f;
        } else {
            sgMatrixFromQuat(heel_mat, heel_rot);
            angle = sgMathAcosF(sgVector3Dot(footwork->land_plane.abcd, heel_mat[2])) - RAD(90.0f);
            sgQuatFromAxisAngle(dquat, heel_mat[0], angle);
            ratio = 0.07f;
        }
        ratio = sgMathClampF(ratio + footwork->heel_ratio, 0.0f, 1.0f);
        footwork->heel_ratio = ratio;
        sgQuatSlerp(dquat, sg_vector_unit_w, dquat, ratio);
        sgQuatMul(heel_rot, dquat, heel_rot);
        sgBoneSetAbsRot(heel, heel_rot);
        sgBoneCalcLocalCoordinate(heel);
    }
}

/* One foot in this frame. Returns how far it was moved from where the animation has it, down if above 0. */
// XBOX 0x00044a90 PC 0x0043d6e0
static float EilFootWorkProcess(EilFootWork *footwork, EileenWork *eil)
{
    float pre_y;
    sgVec4 goal_pos;

    sgBoneGetAbsTrans(footwork->handle_bone, goal_pos);
    pre_y = goal_pos[1];
    if (footwork->landing == LANDING_ON) {
        EilFootWorkWhenOn(footwork, eil);
    } else if (footwork->landing == LANDING_OFF) {
        EilFootWorkWhenOff(footwork, eil);
    } else {
        EilFootWorkNormal(footwork, eil);
    }
    EilFootWorkSolveToe(footwork);
    return footwork->foot_point[1] - pre_y;
}

/* Both feet. Only the two walks have known frames in which a foot stands: the right from 6 to 16, the left from 19 to 4. Cynthia's walk is another
   file, so her feet are always NORMAL. When she stands still her body goes with the feet, 3 cm a frame at most: down, if one foot was moved down,
   and up, if both were moved up. */
// XBOX 0x00045750 PC 0x0043e450
static void EilFootAdjustToGround(EileenWork *eil)
{
    sfCharacter *chara = eil->chara;
    sgAnime *anm, *anime;                       /* anm is never read */
    float h;
    sgVec4 v;
    int frame_no;

    anm = sfCharacterAnime(chara);
    anime = EilGetAnime(eil);
    if (sgAnimePlayData(anime) == EilDataAnime(EIL_ANIME_WALK) || sgAnimePlayData(anime) == EilDataAnime(EIL_ANIME_LIMP)) {
        frame_no = sgAnimeCurrentFrame(anime);
        if (frame_no >= 6 && frame_no <= 16) EilFootWorkLandOn(&right_footwork);
        else EilFootWorkLandOff(&right_footwork);
        if (frame_no >= 19 || frame_no <= 4) EilFootWorkLandOn(&left_footwork);
        else EilFootWorkLandOff(&left_footwork);
    } else {
        EilFootWorkLandLeave(&left_footwork);
        EilFootWorkLandLeave(&right_footwork);
    }

    eil->left_foot_hosei = EilFootWorkProcess(&left_footwork, eil);
    eil->left_foot_on = left_footwork.on_land;
    eil->right_foot_hosei = EilFootWorkProcess(&right_footwork, eil);
    eil->right_foot_on = right_footwork.on_land;

    if (eil->speed == 0.0f) {
        h = eil->left_foot_hosei > eil->right_foot_hosei ? eil->left_foot_hosei : eil->right_foot_hosei;
        sfCharacterGetTrans(chara, v);
        v[1] += sgMathClampF(h, -6.0f, 6.0f);
        sfCharacterSetTrans(chara, v);
    }
}

// XBOX 0x00044b00 PC 0x0043d760
static void EilFootAdjustToGroundOff(EileenWork *eil)
{
    EilFootWorkSetDefault(&left_footwork);
    eil->left_foot_hosei = 0.0f;
    EilFootWorkSetDefault(&right_footwork);
    eil->right_foot_hosei = 0.0f;
}

/* ---------------------------------------------------------------- the head */

#define FACE_ANGLE_MAX RAD(78.75f)              /* how far she can turn her head to a side */

/* Limits a direction (relative to her neck) to what her head can do, and writes it to result: FACE_ANGLE_MAX to a side; up and down 45 degrees are
   allowed, but as the level part keeps its full length, about 35 are left of them. The further to a side, the less up and down; at the limit not
   at all. */
// XBOX 0x00044b80 PC 0x0043d7d0
static void EilTurnFaceClampTargetDirection(float *result, float *dir)
{
    sgVec4 local_target_dir;
    float rl_angle, ud_angle, r;
    int over_shoulder = 0;

    sgVectorCopy(local_target_dir, dir);
    rl_angle = AngleZXFromVertices(sg_vector_unit_z, local_target_dir);
    if (rl_angle < -FACE_ANGLE_MAX) {
        rl_angle = -FACE_ANGLE_MAX;
        over_shoulder = 1;
    }
    if (rl_angle > FACE_ANGLE_MAX) {
        rl_angle = FACE_ANGLE_MAX;
        over_shoulder = 1;
    }
    local_target_dir[2] = sgMathCosF(rl_angle);
    local_target_dir[0] = sgMathSinF(rl_angle);
    ud_angle = sgMathAsinF(local_target_dir[1]);
    if (ud_angle > RAD(45.0f)) ud_angle = RAD(45.0f);
    if (ud_angle < -RAD(45.0f)) ud_angle = -RAD(45.0f);
    if (!over_shoulder) {
        r = (FACE_ANGLE_MAX - sgMathAbsF(rl_angle)) / FACE_ANGLE_MAX;
        ud_angle *= r;
    } else {
        ud_angle = 0.0f;
    }
    local_target_dir[1] = sgMathSinF(ud_angle);
    sgVector3Normalize(result, local_target_dir);
}

/* Her bones; most are numbered as Henry's (PLAYER_BONE_... in player.h). The IK ones are the handles; Cynthia's for the feet have other numbers. */
enum {
    EIL_BONE_FOOT_R = 4, EIL_BONE_FOOT_L = 7, EIL_BONE_NECK = 10, EIL_BONE_HEAD = 11, EIL_BONE_UPPERARM_R = 14, EIL_BONE_HAND_R = 16,
    EIL_BONE_IK_HAND_R = 29
};
#define EIL_BONE_IK_FOOT_L 26
#define EIL_BONE_IK_FOOT_R 27
#define CYN_BONE_IK_FOOT_L 25
#define CYN_BONE_IK_FOOT_R 26

/* Turns her head to face_target, slowly: turn_ratio takes 20 frames from 0 to 1 and back, and in each frame the head goes a fifth of the way that is
   left. */
// XBOX 0x00044ce0 PC 0x0043d950
static void EilTurnFace(EileenWork *eil)
{
    sgAnime *anime;
    sfCharacter *chara;
    sgBone *head, *neck;
    sgVec4 neck_abs_rot, neck_inv_rot, head_abs_pos, face_target, head_abs_rot, to_target_rot, target_dir, local_target_dir, head_drot, v, q;

    if (eil->turn_ratio == 0.0f && !eil->turn_face) return;
    if (eil->turn_face) eil->turn_ratio += 0.05f;
    else eil->turn_ratio -= 0.05f;
    eil->turn_ratio = sgMathClampF(eil->turn_ratio, 0.0f, 1.0f);
    sgVectorCopy(face_target, eil->face_target);
    chara = eil->chara;
    anime = sfCharacterAnime(chara);
    head = sgAnimeBone(anime, EIL_BONE_HEAD);
    neck = sgAnimeBone(anime, EIL_BONE_NECK);
    sgBoneGetAbsRot(neck, neck_abs_rot);
    sgBoneGetAbsTrans(head, head_abs_pos);
    sgVector3Sub(v, face_target, head_abs_pos);
    sgVector3Normalize(target_dir, v);
    sgQuatConjugate(neck_inv_rot, neck_abs_rot);

    /* where she looked before, as far as her body, which may have turned since, allows */
    sgQuatMulVector(v, eil->turned_face_rot, sg_vector_unit_z);
    sgQuatMulVector(v, neck_inv_rot, v);
    EilTurnFaceClampTargetDirection(v, v);
    sgQuatFromVertices(q, sg_vector_unit_z, v);
    sgQuatMul(eil->turned_face_rot, neck_abs_rot, q);

    /* where she is to look */
    sgQuatMulVector(local_target_dir, neck_inv_rot, target_dir);
    EilTurnFaceClampTargetDirection(local_target_dir, local_target_dir);
    sgQuatFromVertices(q, sg_vector_unit_z, local_target_dir);
    sgQuatMul(to_target_rot, neck_abs_rot, q);

    /* from the pose of the animation toward that, and only a part of the way in this frame */
    sgBoneGetAbsRot(head, head_abs_rot);
    sgQuatConjugate(q, head_abs_rot);
    sgQuatMul(head_drot, to_target_rot, q);
    sgQuatSlerp(head_drot, sg_vector_unit_w, head_drot, eil->turn_ratio);
    sgQuatMul(head_abs_rot, head_drot, head_abs_rot);
    sgQuatSlerp(head_abs_rot, eil->turned_face_rot, head_abs_rot, 0.2f);
    sgBoneSetAbsRot(head, head_abs_rot);
    sgVectorCopy(eil->turned_face_rot, head_abs_rot);
}

/* ---------------------------------------------------------------- the hand with the gun */

/* While gun_aiming is 1 her right hand is held toward aim_target_position, 30 cm or a little more from the shoulder, and a little higher than the
   target. It reaches from 30 degrees to her left to 60 to her right; up and down about 35, see EilTurnFaceClampTargetDirection. */
// XBOX 0x00044f60 PC 0x0043dc20
static void EilMachineGunAimingByIK(EileenWork *eil)
{
    sgAnime *anime;
    sfCharacter *chara;
    sgBone *upperarm, *hand;
    sgVec4 upperarm_pos, gun_target, target_dir, local_target_dir, ik_position, v, body_rot, q;
    float r;
    sgIKHandle *handle;

    if (!eil->gun_aiming) return;
    chara = eil->chara;
    anime = sfCharacterAnime(chara);
    upperarm = sgAnimeBone(anime, EIL_BONE_UPPERARM_R);
    sgBoneGetAbsTrans(upperarm, upperarm_pos);
    sgVectorCopy(gun_target, eil->aim_target_position);
    sgVector3Sub(v, gun_target, upperarm_pos);
    sgVector3Normalize(target_dir, v);

    /* the direction, limited, relative to her body */
    sgBoneGetAbsRot(&chara->root, body_rot);
    sgQuatConjugate(q, body_rot);
    sgQuatMulVector(local_target_dir, q, target_dir);
    r = AngleZXFromVertices(sg_vector_unit_z, local_target_dir);
    r = sgMathClampF(r, RAD(-30.0f), RAD(60.0f));
    local_target_dir[2] = sgMathCosF(r);
    local_target_dir[0] = sgMathSinF(r);
    r = sgMathAsinF(local_target_dir[1]) - RAD(5.0f);
    r = sgMathClampF(r, -RAD(45.0f), RAD(45.0f));
    local_target_dir[1] = sgMathSinF(r);
    sgVector3Normalize(local_target_dir, local_target_dir);
    sgQuatMulVector(target_dir, body_rot, local_target_dir);

    /* the arm is stretched further when it points up or down */
    r = METER(0.3f) + METER(0.2f) * sgMathAbsF(target_dir[1]);
    sgVector3Scale(v, target_dir, r);
    sgVector3Add(ik_position, upperarm_pos, v);

    /* the hand gets there in 5 frames */
    eil->moving_ratio += 0.2f;
    if (eil->moving_ratio > 1.0f) eil->moving_ratio = 1.0f;
    sgVector3Lerp(ik_position, eil->current_hand_position, ik_position, eil->moving_ratio);

    handle = sgAnimeBoneIKHandle(anime, EIL_BONE_IK_HAND_R);
    sgIKHandleSetGoalPosition(handle, ik_position);
    sgIKHandleSolve(handle);
    hand = sgAnimeBone(anime, EIL_BONE_HAND_R);
    sgBoneGetAbsTrans(hand, eil->current_hand_position);
}

/* ---------------------------------------------------------------- for eileen.c and cynthia.c */

/* type: whose skeleton it is, EIL_SKELETON_EILEEN (with both of her models) or EIL_SKELETON_CYNTHIA. */
// XBOX 0x00045260 PC 0x0043df30
void EilAnimeInit(EileenWork *eil, void *defailt_anime, int type)
{
    sfCharacter *chara;
    sgAnime *anime;
    sgIKHandle *handle;
    int handle_no, foot_no;

    eil->anm_ctrl = sfAnimeControlAllocate(eil->chara, defailt_anime);
    sfAnimeControlSetMaxStep(eil->anm_ctrl, 3);

    chara = eil->chara;
    sfCharacterAnime(chara);
    anime = sfCharacterAnime(chara);
    sgAnimeSetPlayData(anime, defailt_anime);
    sgAnimeUpdateAnimation(anime);

    if (type == EIL_SKELETON_EILEEN) {
        handle_no = EIL_BONE_IK_FOOT_L;
        foot_no = EIL_BONE_FOOT_L;
    } else {
        handle_no = CYN_BONE_IK_FOOT_L;
        foot_no = EIL_BONE_FOOT_L;
    }
    handle = sgAnimeBoneIKHandle(anime, handle_no);
    EilFootWorkConstruct(&left_footwork, handle, sgAnimeBone(anime, foot_no));
    sgIKHandleSetReachConstraint(handle, 0.98f);

    if (type == EIL_SKELETON_EILEEN) {
        handle_no = EIL_BONE_IK_FOOT_R;
        foot_no = EIL_BONE_FOOT_R;
    } else {
        handle_no = CYN_BONE_IK_FOOT_R;
        foot_no = EIL_BONE_FOOT_R;
    }
    handle = sgAnimeBoneIKHandle(anime, handle_no);
    EilFootWorkConstruct(&right_footwork, handle, sgAnimeBone(anime, foot_no));
    sgIKHandleSetReachConstraint(handle, 0.98f);
}

// XBOX 0x00045380 PC 0x0043e050
void EilAnimeQuit(EileenWork *eil)
{
    sfAnimeControlDestruct(eil->anm_ctrl);
}

// XBOX 0x000453a0 PC 0x0043e070
void EilAnimeSetTurnFace(EileenWork *eil, int turn_on)
{
    sgAnime *anime;
    sgBone *head;

    if (!eil->turn_face && turn_on) {
        anime = sfCharacterAnime(eil->chara);
        head = sgAnimeBone(anime, EIL_BONE_HEAD);
        sgBoneGetAbsRot(head, eil->turned_face_rot);
    }
    eil->turn_face = turn_on;
}

// XBOX 0x000453f0 PC 0x0043e0c0
void EilAnimeSetTurnFaceTarget(EileenWork *eil, float *pos)
{
    sgVectorCopy(eil->face_target, pos);
}

// XBOX 0x00045410 PC 0x0043e0f0
void EilAnimeGunAimOff(EileenWork *eil)
{
    eil->gun_aiming = 0;
}

// XBOX 0x00045420 PC 0x0043e100
void EilAnimeSetGunAimTarget(EileenWork *eil, float *pos)
{
    sgAnime *anime;
    sgBone *hand;
    sfCharacter *chara;

    sgVectorCopy(eil->aim_target_position, pos);
    eil->gun_aiming = 1;
    eil->moving_ratio = 0.0f;
    chara = eil->chara;                         /* MATCH: a local for it; with eil->chara in the call 2 bytes differ. The prototype's list
                                                   of locals has only anime and hand */
    anime = sfCharacterAnime(chara);
    hand = sgAnimeBone(anime, EIL_BONE_HAND_R);
    sgBoneGetAbsTrans(hand, eil->current_hand_position);
}

/* Her feet hardly follow the slope of the ground in this frame. Those who need it call it in every frame. */
// XBOX 0x00045470 PC 0x0043e170
void EilAnimeSetToeControlOff(EileenWork *eil)
{
    left_footwork.heel_ratio = 0.0f;
    right_footwork.heel_ratio = 0.0f;
}

/* The next four start an animation. A number without a file plays EIL_ANIME_WAIT instead (not in the last one). This one starts at once. EilAnimeSet
   and EilAnimeSetLink go over to the new one in half a second, from the pose she has at this moment; EilAnimeSetDelay goes over in sec seconds, and
   the old one plays on meanwhile. */
// XBOX 0x00045490 PC 0x0043e190
void EilAnimeSetImmediate(EileenWork *eil, int anime_no)
{
    sfAnimeControl *anm_ctrl = eil->anm_ctrl;
    void *anm_data = EilDataAnime(anime_no);

    if (!anm_data) anm_data = EilDataAnime(EIL_ANIME_WAIT);
    eil->anm_slot = sfAnimeControlNormal(anm_ctrl, anm_data);
    eil->anime_mixer_using = 0;
    eil->anime_end = 0;
}

// XBOX 0x000454e0 PC 0x0043e1e0
void EilAnimeSet(EileenWork *eil, int anime_no)
{
    sfAnimeControl *anm_ctrl = eil->anm_ctrl;
    void *anm_data = EilDataAnime(anime_no);

    if (!anm_data) anm_data = EilDataAnime(EIL_ANIME_WAIT);
    sfAnimeControlLastPose(anm_ctrl);
    eil->anm_slot = sfAnimeControlDelay(anm_ctrl, anm_data, 0.5f);
    eil->anime_mixer_using = 0;
    eil->anime_end = 0;
}

// XBOX 0x00045540 PC 0x0043e240
void EilAnimeSetDelay(EileenWork *eil, int anime_no, float sec)
{
    sfAnimeControl *anm_ctrl = eil->anm_ctrl;
    void *anm_data = EilDataAnime(anime_no);

    if (!anm_data) anm_data = EilDataAnime(EIL_ANIME_WAIT);
    eil->anm_slot = sfAnimeControlDelay(anm_ctrl, anm_data, sec);
    eil->anime_mixer_using = 0;
    eil->anime_end = 0;
}

// XBOX 0x00045590 PC 0x0043e290
void EilAnimeSetLink(EileenWork *eil, int anime_no0, int anime_no1)
{
    sfAnimeControl *anm_ctrl = eil->anm_ctrl;
    void *anm_data0 = EilDataAnime(anime_no0);
    void *anm_data1 = EilDataAnime(anime_no1);

    sfAnimeControlLastPose(anm_ctrl);
    eil->anm_slot = sfAnimeControlLinkMix(anm_ctrl, anm_data0, anm_data1);
    sfAnimeControlSetDelay(anm_ctrl, 0.5f);
    eil->anime_mixer_using = 1;
    eil->anime_end = 0;
}

/* the steps of EilAnimeTest (sfObj.step_s), after EIL_STEP_BEGIN: each waits for the button, or begins what the next one shows */
#define TEST_WAIT               1
#define TEST_BEGIN_WALK         2
#define TEST_WALK               3
#define TEST_BEGIN_LIMP         4
#define TEST_LIMP               5

/* The developers' test: a button goes on from one animation to the next. Never runs: nothing asks for EIL_ACTION_ANIME_TEST. */
// XBOX 0x000455f0 PC 0x0043e2f0
void EilAnimeTest(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sfAnimeControl *anm_ctrl = eil->anm_ctrl;

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        EilAnimeSet(eil, EIL_ANIME_WAIT);
        /* fall through */
    case TEST_WAIT:
        if (sfPadGetTrigger(0) & SF_PAD_DECIDE) obj->step_s++;
        break;
    case TEST_BEGIN_WALK:
        eil->anm_slot = sfAnimeControlLinkMix(anm_ctrl, EilDataAnime(EIL_ANIME_WALK), EilDataAnime(EIL_ANIME_RUN));
        obj->step_s++;
        /* fall through */
    case TEST_WALK:
        if (sfPadGetTrigger(0) & SF_PAD_DECIDE) obj->step_s++;
        break;
    case TEST_BEGIN_LIMP:
        eil->anm_slot = sfAnimeControlLinkMix(anm_ctrl, EilDataAnime(EIL_ANIME_LIMP), EilDataAnime(EIL_ANIME_LIMP_RUN));
        obj->step_s++;
        /* fall through */
    case TEST_LIMP:
        if (sfPadGetTrigger(0) & SF_PAD_DECIDE) obj->step_s++;
        break;
    }
}

// XBOX 0x00045690 PC 0x0043e390
sgAnime *EilGetAnime(EileenWork *eil)
{
    sfAnimeControl *anm_ctrl = eil->anm_ctrl;

    if (eil->anime_mixer_using) return sgAnimeMixerBaseAnime(sfAnimeControlGetMixer(anm_ctrl, eil->anm_slot));
    return sfAnimeControlGetAnime(anm_ctrl, eil->anm_slot);
}

// XBOX 0x000456d0 PC 0x0043e3d0
sgAnime *EilGetTargetAnime(EileenWork *eil)
{
    sfAnimeControl *anm_ctrl = eil->anm_ctrl;

    if (!eil->anime_mixer_using) return 0;
    return sgAnimeMixerTargetAnime(sfAnimeControlGetMixer(anm_ctrl, eil->anm_slot));
}

// XBOX 0x00045700 PC 0x0043e400
void EilAnimeSetSpeed(EileenWork *eil, float sp)
{
    sgAnime *anime = EilGetAnime(eil);

    sgAnimeSetPlaySpeedRatio(anime, sp);
}

/* One frame: plays the animation on, then corrects the pose. */
// XBOX 0x00045960 PC 0x0043e670
void EileenAnime(EileenWork *eil)
{
    sfAnimeControl *anm_ctrl = eil->anm_ctrl;
    sgAnimeMixer *mixer;
    sgAnime *anime;

    if (eil->anime_mixer_using) {
        mixer = sfAnimeControlGetMixer(anm_ctrl, eil->anm_slot);
        if (mixer) sgAnimeMixerSetRatio(mixer, eil->anm_ratio);
        anime = sgAnimeMixerBaseAnime(mixer);
    } else {
        anime = sfAnimeControlGetAnime(anm_ctrl, eil->anm_slot);
    }
    sfAnimeControlUpdate(anm_ctrl);
    if (anime && sgAnimeIsPlayEnd(anime)) eil->anime_end = 1;

    if (!eil->out_of_scene) {
        EilFootAdjustToGround(eil);
        EilTurnFace(eil);
        EilMachineGunAimingByIK(eil);
    } else {
        EilFootAdjustToGroundOff(eil);
    }

    /* her mouth is a second animation, on top of the one that plays; reals[0] belongs to it and is set back when she is silent */
    anime = EilGetAnime(eil);
    if (eil->speaking) {
        sgAnimeSetSubPlayData(anime, EilDataAnime(EIL_ANIME_MOUTH), 3);
    } else {
        sgAnimeSetSubPlayData(anime, 0, 3);
        if (anime->n_reals) anime->reals[0] = 0.0f;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
