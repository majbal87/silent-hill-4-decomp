/* sh4/game/player/player_foot.c: Henry's feet: where the floor is higher they are lifted onto it (his legs are bent by inverse kinematics), and
   he stops sliding when he comes to rest or attacks. Also how long he has been walking.

   In a frame: battle_anotherworld asks PlayerFootAboveFloor how far each foot should be lifted; PlayerFootSetPos does it at the end of the
   frame, when his motion has been played, and PlayerFootHeightGetCurrent moves the whole body in the next one. PlayerFootControlSlip and
   PlayerFootControlBattleSlip compare the feet with where PlayerFootSetLastWork saw them, and push him so that they stay in place. */
#include "player.h"
#include "sg_ikhandle.h"
#include "player_battle.h"

static float walk_time;                         /* seconds he has been walking, as his motion counts them: 1.15 in a second at full speed */
static struct {
    sgVec4 target_r, target_l;                  /* 00 how far the feet should be moved from where the motion has them; added up during a frame */
    sgVec4 current_r, current_l;                /* 20 how far they are moved: follows target */
    sgVec4 loc_r, loc_l;                        /* 40 where the ankles were in the last frame */
    float target_h;                             /* 60 how far his whole body should be moved. Below 0, up: nobody asks for more than 0 */
    float current_h;                            /* 64 how far it is: follows target_h */
    float spd_r, spd_l;                         /* 68 how fast the feet go, below 0: backwards. Nobody asks */
    int toe_r, toe_l;                           /* 70 1: the toes stand on level ground, and are lifted with the foot */
} lwork;

// XBOX 0x00130090 PC 0x00530ab0
void PlayerFootInitLWork(void)
{
    sgIKHandle *h_r;
    sgIKHandle *h_l;

    sgVectorCopy(lwork.target_r, sg_vector_zero);
    sgVectorCopy(lwork.target_l, sg_vector_zero);
    sgVectorCopy(lwork.current_r, sg_vector_zero);
    sgVectorCopy(lwork.current_l, sg_vector_zero);
    sgVectorCopy(lwork.loc_r, sg_vector_zero);
    sgVectorCopy(lwork.loc_l, sg_vector_zero);
    lwork.target_h = 0.0f;
    lwork.current_h = 0.0f;
    lwork.toe_r = 0;
    lwork.toe_l = 0;
    walk_time = 0.0f;
    h_r = sgAnimeBoneIKHandle(sfCharacterAnime(playerw[0].obj), PLAYER_BONE_IK_FOOT_R);
    h_l = sgAnimeBoneIKHandle(sfCharacterAnime(playerw[0].obj), PLAYER_BONE_IK_FOOT_L);
    sgIKHandleSetReachConstraint(h_r, 0.99f);
    sgIKHandleSetReachConstraint(h_l, 0.99f);
}

// XBOX 0x00130170 PC 0x00530c40
void PlayerFootHeightSetTarget(float target) { lwork.target_h += target; }

/* The body goes a tenth of the way in each frame, 20 cm at most. Once a frame: it also clears the target. */
// XBOX 0x00130190 PC 0x00530c60
float PlayerFootHeightGetCurrent(void)
{
    if (lwork.target_h > 40.0f) lwork.target_h = 40.0f;
    else if (lwork.target_h < -40.0f) lwork.target_h = -40.0f;
    lwork.current_h = lwork.current_h * 0.9f + lwork.target_h * 0.1f;
    lwork.target_h = 0.0f;
    return lwork.current_h;
}

/* At the end of a frame: notes where his ankles are, for the two functions that keep a foot in place. While an event moves him it notes 0, and they
   do nothing. */
// XBOX 0x001301f0 PC 0x00530cc0
void PlayerFootSetLastWork(void)
{
    sgBone *bone_r;
    sgBone *bone_l;
    sgVec4 last_r, last_l;
    sgVec4 sb_r, sb_l;
    float sgn;
    float atn;
    float adf;

    sfCharacterGetTrans(playerw[0].obj, player_battle_work.pos_pl);
    if (PlayerUIMotion() && !PlayerSpearIsActive()) {
        sgVectorCopy(player_battle_work.foot_r, sg_vector_zero);
        sgVectorCopy(player_battle_work.foot_l, sg_vector_zero);
    } else {
        bone_r = sfCharacterBone(playerw[0].obj, PLAYER_BONE_ANKLE_R);
        bone_l = sfCharacterBone(playerw[0].obj, PLAYER_BONE_ANKLE_L);
        sgBoneGetAbsTrans(bone_r, player_battle_work.foot_r);
        sgBoneGetAbsTrans(bone_l, player_battle_work.foot_l);
        sgVector3Sub(player_battle_work.foot_r, player_battle_work.foot_r, player_battle_work.pos_pl);
        sgVector3Sub(player_battle_work.foot_l, player_battle_work.foot_l, player_battle_work.pos_pl);
    }

    /* the speed of the feet; nobody asks for it */
    sgVectorCopy(last_r, lwork.loc_r);
    sgVectorCopy(last_l, lwork.loc_l);
    bone_r = sfCharacterBone(playerw[0].obj, PLAYER_BONE_ANKLE_R);
    bone_l = sfCharacterBone(playerw[0].obj, PLAYER_BONE_ANKLE_L);
    sgBoneGetAbsTrans(bone_r, lwork.loc_r);
    sgBoneGetAbsTrans(bone_l, lwork.loc_l);
    sgVector3Sub(sb_r, lwork.loc_r, last_r);
    sgVector3Sub(sb_l, lwork.loc_l, last_l);
    atn = sgMathAtan2F(sb_r[0], sb_r[2]);
    adf = sgMathAbsF(sgMathAngleRegulateF(atn - playerw[0].v_rot[1]));
    if (adf > PI / 2.0f) sgn = -1.0f;
    else sgn = 1.0f;
    lwork.spd_r = sgn * sgMathSqrtF(sb_r[0] * sb_r[0] + sb_r[2] * sb_r[2]) * itof(sfSysEnvFPS());
    atn = sgMathAtan2F(sb_l[0], sb_l[2]);
    adf = sgMathAbsF(sgMathAngleRegulateF(atn - playerw[0].v_rot[1]));
    if (adf > PI / 2.0f) sgn = -1.0f;
    else sgn = 1.0f;
    lwork.spd_l = sgn * sgMathSqrtF(sb_l[0] * sb_l[0] + sb_l[2] * sb_l[2]) * itof(sfSysEnvFPS());
}

// XBOX 0x001304f0 PC 0x00531030
void PlayerFootAddWalkTime(void)
{
    float mult;

    if (playerw[0].anime_process == PLAYER_ANIME_WALK_START || playerw[0].anime_process == PLAYER_ANIME_WALK) {
        if (playerw[0].anim_speed > 0.0f) mult = PlayerAnimeGetSpeed(playerw[0].anime_process) * playerw[0].anim_speed * sfSysEnvSPF();
        else mult = PlayerAnimeGetSpeed(playerw[0].anime_process) * sfSysEnvSPF();
        walk_time += mult;
    } else {
        walk_time = 0.0f;
    }
}

/* Returns 1 if his first step is over: from now on he walks or runs (start_motion_ok in player_anime_set.c). */
// XBOX 0x00130570 PC 0x005310c0
int PlayerFootIsWalkTimeOver(void)
{
    PlayerUIWork *ui = PlayerUIGet();
    int ret = 0;
    if (walk_time > (ui->run > 0.4f ? 0.666f : 0.8f)) ret = 1;
    return ret;
}

/* He comes to rest: the foot in front should stay where it is. By 70% of the way it has slid in this frame he is pushed, always straight ahead.
   If no foot is clearly in front nothing happens. Returns 1 if he was pushed. */
// XBOX 0x001305b0 PC 0x00531100
int PlayerFootControlSlip(void)
{
    sgBone *bone_r;
    sgBone *bone_l;
    sgVec4 pos_r, pos_l;
    sgVec4 pos_dr, pos_dl;
    sgVec4 dif_r, dif_l;
    float foot_r;
    float foot_l;
    int lr;

    if (sgVector3Length(player_battle_work.foot_r) < 0.001f) return 0;
    bone_r = sfCharacterBone(playerw[0].obj, PLAYER_BONE_ANKLE_R);
    bone_l = sfCharacterBone(playerw[0].obj, PLAYER_BONE_ANKLE_L);
    sgBoneGetAbsTrans(bone_r, pos_r);
    sgBoneGetAbsTrans(bone_l, pos_l);
    {
        sgVec4 pos_pl;
        sfCharacterGetTrans(playerw[0].obj, pos_pl);
        sgVector3Sub(pos_dr, pos_r, pos_pl);
        sgVector3Sub(pos_dl, pos_l, pos_pl);
    }
    sgVector3Sub(dif_r, pos_dr, player_battle_work.foot_r);
    sgVector3Add(dif_r, dif_r, player_battle_work.pos_ui);
    sgVector3Sub(dif_l, pos_dl, player_battle_work.foot_l);
    sgVector3Add(dif_l, dif_l, player_battle_work.pos_ui);
    {
        sgVec4 loc_r, loc_l;
        float lr_dif;
        sgVector3Sub(loc_r, pos_r, playerw[0].v_pos);
        sgVector3Sub(loc_l, pos_l, playerw[0].v_pos);
        foot_r = -sgMathAngleRegulateF(sgMathAtan2F(loc_r[0], loc_r[2]) - playerw[0].v_rot[1] - (PI / 2.0f));
        foot_l = sgMathAngleRegulateF(sgMathAtan2F(loc_l[0], loc_l[2]) - playerw[0].v_rot[1] + PI / 2.0f);

        /* which foot is in front: how far each is turned forward from his side. lr: SLIP_FOOT_... */
        lr_dif = foot_r - foot_l;
        if (sgMathAbsF(lr_dif) < 0.3f) lr = SLIP_FOOT_NONE;
        else if (lr_dif > 0.0f) lr = SLIP_FOOT_RIGHT;
        else lr = SLIP_FOOT_LEFT;
    }
    {
        sgVec4 push_vec;
        if (lr == SLIP_FOOT_RIGHT) {
            float len_p;
            push_vec[0] = -dif_r[0];
            push_vec[1] = 0.0f;
            push_vec[2] = -dif_r[2];
            push_vec[3] = 0.0f;
            len_p = 0.7f * sgVector3Length(push_vec);
            push_vec[0] = len_p * sgMathSinF(playerw[0].v_rot[1]);
            push_vec[2] = len_p * sgMathCosF(playerw[0].v_rot[1]);
            if (sgVector3Length(push_vec) > 1.0f) {
                PlayerUISetPushTarget(push_vec);
                return 1;
            }
        } else if (lr == SLIP_FOOT_LEFT) {
            float len_p;
            push_vec[0] = -dif_l[0];
            push_vec[1] = 0.0f;
            push_vec[2] = -dif_l[2];
            push_vec[3] = 0.0f;
            len_p = 0.7f * sgVector3Length(push_vec);
            push_vec[0] = len_p * sgMathSinF(playerw[0].v_rot[1]);
            push_vec[2] = len_p * sgMathCosF(playerw[0].v_rot[1]);
            if (sgVector3Length(push_vec) > 1.0f) {
                PlayerUISetPushTarget(push_vec);
                return 1;
            }
        }
    }
    return 0;
}

/* The same during attacks and jumps, where the caller knows on which foot he stands, and against the whole way it slid. mode: SLIP_FOOT_... */
// XBOX 0x00130890 PC 0x005313e0
int PlayerFootControlBattleSlip(int mode)
{
    sgBone *bone;
    sgVec4 pos;
    sgVec4 dif;
    sgVec4 push_vec;
    sgVec4 pos_pl;

    if (sgVector3Length(player_battle_work.foot_r) < 0.001f) return 0;
    if (mode == SLIP_FOOT_NONE) return 0;
    sfCharacterGetTrans(playerw[0].obj, pos_pl);
    if (mode == SLIP_FOOT_RIGHT) {
        bone = sfCharacterBone(playerw[0].obj, PLAYER_BONE_ANKLE_R);
        sgBoneGetAbsTrans(bone, pos);
        sgVector3Sub(pos, pos, pos_pl);
        sgVector3Sub(dif, pos, player_battle_work.foot_r);
    } else {
        bone = sfCharacterBone(playerw[0].obj, PLAYER_BONE_ANKLE_L);
        sgBoneGetAbsTrans(bone, pos);
        sgVector3Sub(pos, pos, pos_pl);
        sgVector3Sub(dif, pos, player_battle_work.foot_l);
    }
    push_vec[0] = -dif[0];
    push_vec[1] = 0.0f;
    push_vec[2] = -dif[2];
    push_vec[3] = 0.0f;
    if (sgVector3Length(push_vec) > 1.0f) {
        PlayerUISetPushTarget(push_vec);
        return 1;
    }
    return 0;
}

// PC 0x00531530. The Xbox program has it only inside PlayerFootAboveFloor, its one caller.
void PlayerFootSetTarget(float *right, float *left)
{
    sgVector3Add(lwork.target_r, lwork.target_r, right);
    sgVector3Add(lwork.target_l, lwork.target_l, left);
}

/* Moves the feet as asked, by 15 cm at most, up faster than down, and bends the legs to fit (sgIKHandleSolve). */
// XBOX 0x001309c0 PC 0x005315a0
void PlayerFootSetPos(void)
{
    {
        sgVec4 nom;
        float len;
        len = sgVector3NormalizeLen(nom, lwork.target_r);
        if (len > 30.0f) sgVector3Scale(lwork.target_r, nom, 30.0f);
        len = sgVector3NormalizeLen(nom, lwork.target_l);
        if (len > 30.0f) sgVector3Scale(lwork.target_l, nom, 30.0f);
    }
    if (lwork.current_r[1] - lwork.target_r[1] < 0.0f) sgVectorLerp(lwork.current_r, lwork.current_r, lwork.target_r, 0.05f);
    else sgVectorLerp(lwork.current_r, lwork.current_r, lwork.target_r, 0.2f);
    if (lwork.current_l[1] - lwork.target_l[1] < 0.0f) sgVectorLerp(lwork.current_l, lwork.current_l, lwork.target_l, 0.05f);
    else sgVectorLerp(lwork.current_l, lwork.current_l, lwork.target_l, 0.2f);
    if (sgVector3Length(lwork.current_l) > 0.1f || sgVector3Length(lwork.current_r) > 0.1f) {
        sgIKHandle *h_r = sgAnimeBoneIKHandle(sfCharacterAnime(playerw[0].obj), PLAYER_BONE_IK_FOOT_R);
        sgIKHandle *h_l = sgAnimeBoneIKHandle(sfCharacterAnime(playerw[0].obj), PLAYER_BONE_IK_FOOT_L);
        sgBone *b_r = sfCharacterBone(playerw[0].obj, PLAYER_BONE_IK_FOOT_R);
        sgBone *b_l = sfCharacterBone(playerw[0].obj, PLAYER_BONE_IK_FOOT_L);
        sgVec4 pos_r, pos_l;
        sgBoneGetAbsTrans(b_r, pos_r);
        sgBoneGetAbsTrans(b_l, pos_l);
        sgVector3Add(pos_r, pos_r, lwork.current_r);
        sgVector3Add(pos_l, pos_l, lwork.current_l);
        sgIKHandleSetGoalPosition(h_r, pos_r);
        sgIKHandleSetGoalPosition(h_l, pos_l);
        sgIKHandleSolve(h_r);
        sgIKHandleSolve(h_l);
    } else {
        sgVectorCopy(lwork.target_r, sg_vector_zero);
        sgVectorCopy(lwork.target_l, sg_vector_zero);
        return;
    }
    sgVectorCopy(lwork.target_r, sg_vector_zero);
    sgVectorCopy(lwork.target_l, sg_vector_zero);

    /* the toes on level ground: they go half of the way with the foot */
    if (lwork.toe_r) {
        sgBone *bone = sfCharacterBone(playerw[0].obj, PLAYER_BONE_TOE_R);
        sgVec4 pos;
        sgBoneGetAbsTrans(bone, pos);
        pos[1] += lwork.current_r[1] * 0.5f;
        sgBoneSetAbsTrans(bone, pos);
    }
    if (lwork.toe_l) {
        sgBone *bone = sfCharacterBone(playerw[0].obj, PLAYER_BONE_TOE_L);
        sgVec4 pos;
        sgBoneGetAbsTrans(bone, pos);
        pos[1] += lwork.current_l[1] * 0.5f;
        sgBoneSetAbsTrans(bone, pos);
    }
}

/* Returns how far below pos the floor is; below 0: it is above pos. 0 also if there is none from half a meter above to a meter below. */
// XBOX 0x00130c80 PC 0x00531ab0
static float height_check(float *pos)
{
    int hit;
    sgPlane plane;
    sgLine line;
    sgVec4 tmp;
    float ret;
    int res;

    sgVectorCopy(line.start, pos);
    sgVectorCopy(line.end, pos);
    line.start[1] -= 100.0f;
    line.end[1] += 200.0f;
    hit = sfMaphitHybTestLineFrontHitPlane(&line, &plane);
    if (hit) {
        res = sgLineIntersectPlane(&line, &plane, tmp);
        if (res) ret = tmp[1] - pos[1];
        else ret = 0.0f;
    } else {
        ret = 0.0f;
    }
    return ret;
}

/* Returns 1 if the floor there is level, to within 18 degrees. */
// XBOX 0x00130d10 PC 0x00531b40
static int plane_check(float *pos)
{
    int hit;
    sgPlane plane;
    sgLine line;
    float ret = 0.0f;
    sgVec4 tmp;

    sgVectorCopy(line.start, pos);
    sgVectorCopy(line.end, pos);
    line.start[1] -= 100.0f;
    line.end[1] += 200.0f;
    hit = sfMaphitHybTestLineFrontHitPlane(&line, &plane);
    if (hit) {
        sgVector3Normalize(tmp, plane.abcd);
        if (tmp[1] < -0.95f) ret = 1.0f;
    }
    return ret;
}

/* Looks for the floor under toes and heels and asks for each foot to be lifted out of it, as high above it as the motion has the lower foot above his
   own height (sub_chk). Feet are never asked to go down to a floor that is lower: this is for steps and slopes that go up. */
// XBOX 0x00130db0 PC 0x00531bf0
void PlayerFootAboveFloor(void)
{
    sgVec4 pos_r, pos_l;                        /* the toes */
    sgVec4 foot_r, foot_l;                      /* the ankles' place at the toes' height: about the heels */
    float height_r;
    float height_l;
    float sub_chk;                              /* how far above the floor a foot should be, 3 cm at most */
    sgVec4 sub_pos;

    {
        sgBone *b_r = sfCharacterBone(playerw[0].obj, PLAYER_BONE_TOE_R);
        sgBone *b_l = sfCharacterBone(playerw[0].obj, PLAYER_BONE_TOE_L);
        sgBoneGetAbsTrans(b_r, pos_r);
        sgBoneGetAbsTrans(b_l, pos_l);
        b_r = sfCharacterBone(playerw[0].obj, PLAYER_BONE_ANKLE_R);
        b_l = sfCharacterBone(playerw[0].obj, PLAYER_BONE_ANKLE_L);
        sgBoneGetAbsTrans(b_r, foot_r);
        sgBoneGetAbsTrans(b_l, foot_l);
    }
    foot_r[1] = pos_r[1];
    foot_l[1] = pos_l[1];
    if (PlayerUIGet()->move > 0.2f) {       /* the floor a step ahead; nothing uses it */
        sgVec4 drc;
        float h_p, h_s;                         /* never read */
        drc[0] = 100.0f * sgMathSinF(playerw[0].v_rot[1]);
        drc[1] = 0.0f;
        drc[2] = 100.0f * sgMathCosF(playerw[0].v_rot[1]);
        drc[3] = 0.0f;
        sgVector3Add(sub_pos, playerw[0].v_pos, drc);
        h_p = height_check(playerw[0].v_pos);
        h_s = height_check(sub_pos);
    }
    {
        sgVec4 trs;
        sfCharacterGetTrans(playerw[0].obj, trs);
        if (foot_r[1] > foot_l[1]) sub_chk = trs[1] - pos_r[1];
        else sub_chk = trs[1] - pos_l[1];
        if (sub_chk > 6.0f) sub_chk = 6.0f;
    }
    {
        float toe_tp, foot_tp;
        toe_tp = height_check(pos_r);
        foot_tp = height_check(foot_r);
        if (toe_tp < foot_tp) {
            height_r = toe_tp;
            if (plane_check(pos_r)) lwork.toe_r = 1;
        } else {
            height_r = foot_tp;
            if (plane_check(foot_r)) lwork.toe_r = 1;
        }
        toe_tp = height_check(pos_l);
        foot_tp = height_check(foot_l);
        if (toe_tp < foot_tp) {
            height_l = toe_tp;
            if (plane_check(pos_l)) lwork.toe_l = 1;
        } else {
            height_l = foot_tp;
            if (plane_check(foot_l)) lwork.toe_l = 1;
        }
    }
    {
        sgVec4 target_r, target_l;
        sgVectorCopy(target_r, sg_vector_zero);
        sgVectorCopy(target_l, sg_vector_zero);
        if (height_r < sub_chk) {
            target_r[1] = height_r - sub_chk;
            if (sgMathAbsF(target_r[1]) < 1.0f) target_r[1] = 0.0f;
        } else {
            lwork.toe_r = 0;
        }
        if (height_l < sub_chk) {
            target_l[1] = height_l - sub_chk;
            if (sgMathAbsF(target_l[1]) < 1.0f) target_l[1] = 0.0f;
            /* Both feet: the body goes up by the smaller of the two, and only the other foot by the rest. BUG (original): the rest is below 0, and
               the test for less than 1 at the end makes it 1 too. In such a frame the higher foot is not lifted, so on uneven ground it can stand in
               the floor. */
            if (target_r[1] < 0.0f) {
                if (target_r[1] < target_l[1]) {
                    PlayerFootHeightSetTarget(target_l[1]);
                    target_l[1] = 1.0f;
                    target_r[1] = target_r[1] - (target_l[1] - 1.0f);
                    if (target_r[1] < 1.0f) target_r[1] = 1.0f;
                } else {
                    PlayerFootHeightSetTarget(target_r[1]);
                    target_r[1] = 1.0f;
                    target_l[1] = target_l[1] - (target_r[1] - 1.0f);
                    if (target_l[1] < 1.0f) target_l[1] = 1.0f;
                }
            }
        } else {
            lwork.toe_l = 0;
        }
        if (target_r[1] < -30.0f) target_r[1] = -30.0f;
        if (target_l[1] < -30.0f) target_l[1] = -30.0f;
        if (target_r[1] > -1.0f) lwork.toe_r = 0;
        if (target_l[1] > -1.0f) lwork.toe_l = 0;
        PlayerFootSetTarget(target_r, target_l);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
