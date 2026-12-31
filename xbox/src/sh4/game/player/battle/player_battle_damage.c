/* sh4/game/player/battle/player_battle_damage.c: what Henry does while he suffers from a hit: he staggers, is thrown to the floor, or is held.

   player_battle_hit.c notes the hit and sets _PLAYER_WORK.damage; from then on PlayerBattleMain calls PlayerBattleDamageProc in every frame, in place
   of the fight, until damage is PLAYER_DAMAGE_NONE again. If an enemy holds him (_PLAYER_WORK.hold) that goes through two states: HOLD_HELD until the
   time is over or the enemy lets go, then HOLD_BREAKS while he gets free.
   The rest is about the floor: a man who lies on a slope or a staircase has to be tilted, or he would stick in it. */
#include "player_battle.h"
#include "game_effect.h"

/* The motions of the hits HIT_TYPE_THROWN to HIT_TYPE_THROWN_LAST, in which he is thrown to the floor (dam_tbl in player_battle_hit.c). Times are
   seconds in the motion. */
/* BossStagParam.correct, bits */
#define TILT_ALONG  1                           /* forwards or backwards, along the slope of the floor */
#define TILT_ACROSS 2                           /* to a side too */
typedef struct {
    unsigned int correct;                       /* 00 TILT_...: how he is tilted with the floor */
    float fly;                                  /* 04 until here he flies ... */
    float roll;                                 /* 08 ... rolls on, slower ... */
    float foot;                                 /* 0c ... and lies; then he gets up */
    float stand;                                /* 10 not used */
    float se;                                   /* 14 he hits the floor, and it sounds */
} BossStagParam;                                /* 0x18 bytes */
#define ANIME_BOSS_STAG 0x4f                    /* the first of these motions */
static BossStagParam boss_param[9] = {
    { TILT_ALONG, 0.433f, 0.8f, 1.533f, 2.333f, 0.333f },               /* 4f HIT_TYPE_THROWN, hit from in front */
    { TILT_ALONG, 0.533f, 0.9f, 1.766f, 2.266f, 0.466f },               /* 50 kind 10, from in front */
    { TILT_ALONG | TILT_ACROSS, 0.7f, 0.833f, 2.133f, 2.5f, 0.633f },   /* 51 kind 11, from in front */
    { TILT_ALONG | TILT_ACROSS, 0.7f, 0.9f, 2.433f, 2.866f, 0.633f },   /* 52 kind 12 */
    { TILT_ALONG, 0.466f, 0.833f, 2.0f, 2.566f, 0.4f },                 /* 53 kind 13 */
    { TILT_ALONG, 0.8f, 0.933f, 2.166f, 2.533f, 0.566f },               /* 54 HIT_TYPE_THROWN_LAST */
    { TILT_ALONG, 0.6f, 0.866f, 2.066f, 2.633f, 0.233f },               /* 55 HIT_TYPE_THROWN, from behind */
    { TILT_ALONG, 0.333f, 1.0f, 1.933f, 2.666f, 0.266f },               /* 56 kind 10, from behind */
    { TILT_ALONG, 0.633f, 0.766f, 1.966f, 2.433f, 0.433f },             /* 57 kind 11, from behind */
};
static float stag_current;                      /* how fast he is pushed now: units a frame in stag_proc, units a second when he gets free of a hold */

static void stag_boss(float stag_dist);
static void stag_sb13(float stag_dist);

/* tilts him forwards or backwards toward the angle t_x, by a quarter of what is missing in each frame */
// XBOX 0x00139c60 PC 0x0053b690
static void mov_angle_x(float t_x)
{
    float c_x = playerw[0].rot[0];
    float l_x = 7.5f * sfSysEnvSPF();
    playerw[0].rot[0] = l_x * t_x + c_x * (1.0f - l_x);
}

/* the same to a side, by a tenth */
// XBOX 0x00139cb0 PC 0x0053b6d0
static void mov_angle_z(float t_z)
{
    float c_z = playerw[0].rot[2];
    float l_z = 3.0f * sfSysEnvSPF();
    playerw[0].rot[2] = l_z * t_z + c_z * (1.0f - l_z);
}

/* stag_current follows the speed that is wanted: quickly when he gets faster, more slowly when he comes to rest */
// XBOX 0x00139d00 PC 0x0053b710
static void stag_target_lert(float target)
{
    if (stag_current < target) stag_current = 0.4f * target + 0.6f * stag_current;
    else stag_current = 0.2f * target + 0.8f * stag_current;
}

/* Is he hit so hard that he cannot do anything until the motion is nearly over? */
static int type_is_stagger(void)
{
    int ret = 0;
    int type = PlayerBattleHitGetType(PLAYER_HENRY);
    if (type >= HIT_TYPE_BLAST && type <= HIT_TYPE_15) ret = 1;
    return ret;
}

/* Is he thrown to the floor? */
static int type_is_boss_stagger(void)
{
    int ret = 0;
    int type = PlayerBattleHitGetType(PLAYER_HENRY);
    if (type >= HIT_TYPE_THROWN && type <= HIT_TYPE_THROWN_LAST) ret = 1;
    return ret;
}

/* Pushes him in the direction of the hit, by stag_dist for each second. Returns 0 when that is over. Each call also uses up a frame of the time for
   it (PlayerBattleHitGetStagTime). */
// XBOX 0x00139d50 PC 0x0053b760
static int stag_proc(float stag_dist)
{
    float stag_time = PlayerBattleHitGetStagTime(PLAYER_HENRY);
    float stag_dir;
    int ret = 0;
    sgVec4 pos_l;
    sgVec4 pos_n;
    sgVec4 pos_r;

    if (stag_time > 0.0f) {
        stag_dir = PlayerBattleHitGetStagDir(PLAYER_HENRY);
        stag_dist *= sfSysEnvSPF();
        stag_target_lert(stag_dist);
        sgVectorCopy(pos_n, playerw[0].pos);
        pos_n[0] += stag_current * sgMathSinF(stag_dir);
        pos_n[2] += stag_current * sgMathCosF(stag_dir);
        sgVectorCopy(pos_l, playerw[0].pos);
        PlayerMaphitSetPos(pos_l, pos_n, pos_r);
        sgVectorCopy(playerw[0].pos, pos_r);
        ret = 1;
    }
    return ret;
}

/* Has his motion run for more than sec seconds? MATCH: forced inline; with plain __inline the compiler calls it, and 148 bytes of
   PlayerBattleDamageProc differ. A macro gives the same bytes */
static __forceinline int anime_over_time(_PLAYER_WORK *p, float sec)
{
    float fps = itof(sfSysEnvFPS());
    return sgAnimeCurrentFloatFrame(p->anim_frame) > sec * fps;
}

/* One frame of being hurt or held. Always returns 0. A hit in room 302 or in the tunnel would last until the scene changes: there nothing is done. */
// XBOX 0x0013a7f0 PC 0x0053c250
int PlayerBattleDamageProc(void)
{
    static float lx_bak = 0.0f;                 /* where the stick was in the last frame */
    static float ly_bak = 0.0f;
    _PLAYER_WORK *p = &playerw[0];
    PlayerUIWork *ui_work = PlayerUIGet();

    if (p->holy_stat) {                         /* he was just putting a candle down: that is broken off */
        p->holy_stat = HOLY_STAT_NONE;
        p->holy_kind = ITEM_EMPTY;
        PlayerBattleHolyItemCharacterDestruct();
    }
    p->autolock = 0;

    if (p->hold == HOLD_NONE) {
        if (gameInAnotherWorld() == 1) {
            PlayerAnimeSetNext(p, PlayerBattleHitGetMotion(PLAYER_HENRY));
            if (p->damage == PLAYER_DAMAGE_REELING) {
                float stag_dist;
                float over_ratio;
                if (p->battle_stat) p->battle_stat = PB_STAT_NONE;
                stag_dist = PlayerBattleHitGetStagDist(PLAYER_HENRY);
                if (stag_dist > 0.0f) {
                    if (gamew.stage == GAME_STAGE_SUBWAY && gamew.scene == SCENE_SB13_ESCALATOR) {
                        stag_sb13(stag_dist);
                    } else if (type_is_boss_stagger()) {
                        stag_boss(stag_dist);
                    } else {
                        if (PlayerBattleHitGetType(PLAYER_HENRY) == HIT_TYPE_BLAST) p->anim_speed = 1.6f;
                        else if (PlayerBattleHitGetType(PLAYER_HENRY) == HIT_TYPE_15) p->anim_speed = 2.0f;
                        stag_proc(stag_dist);
                    }
                }

                /* From the middle of the motion on the player can cut it short, by walking or raising the weapon; after a hard hit only near the end.
                   For that he gets more time in which nothing hits him. The two branches are the same in the original too. */
                if (type_is_stagger()) over_ratio = 0.9f;
                else over_ratio = 0.5f;
                if (PlayerAnimeOverByRatio(p, over_ratio)) {
                    if (ui_work->move != 0.0f) {
                        p->damage = PLAYER_DAMAGE_OVER;
                        p->rot[0] = 0.0f;
                        p->rot[2] = 0.0f;
                        PlayerBattleHitSetNoHitTime(0.6f);
                    } else if (ui_work->battle) {
                        p->damage = PLAYER_DAMAGE_OVER;
                        p->rot[0] = 0.0f;
                        p->rot[2] = 0.0f;
                        PlayerBattleHitSetNoHitTime(0.6f);
                    }
                }

                if (sgAnimeCurrentFrame(p->anim_frame) >= sgAnimeEndFrame(p->anim_frame)) {
                    p->damage = PLAYER_DAMAGE_OVER;
                    stag_current = 0.0f;
                    p->rot[0] = 0.0f;
                    p->rot[2] = 0.0f;
                    PlayerBattleHitSetNoHitTime(0.15f);
                }
            } else {                            /* PLAYER_DAMAGE_OVER */
                p->damage = PLAYER_DAMAGE_NONE;
                p->gotmode = 0;
                stag_current = 0.0f;
            }
        }

    } else if (p->hold == HOLD_HELD) {
        sgBone *bone;
        sgVec4 b_pos;
        sgVec4 b_dir;
        float dis;                              /* the square of the way the stick has gone since the last frame */

        /* nothing may hurt him any more, as when an event begins: he is free at once, and stands on the floor again if the enemy had lifted him */
        if (p->gotmode || p->invincible) {
            float h;
            p->hold_time = 0.0f;
            stag_current = 0.0f;
            p->hold = HOLD_NONE;
            PlayerSEStopDamageLoop();
            p->damage = PLAYER_DAMAGE_NONE;
            h = PlayerGetFloorHeight(METER(0.25f), METER(2.0f));
            if (h > -100000.0f) p->pos[1] = h;  /* otherwise there is no floor below him */
            return 0;
        }

        /* his motion, and b_pos: the place where he bleeds */
        switch (p->hold_kind) {
        case HOLD_AT_HEART:
        default: {
            sgVec4 chst;
            sgVec4 sldr;
            PlayerAnimeSetNext(p, PLAYER_ANIME_HELD_HEART);
            bone = sfCharacterBone(p->obj, PLAYER_BONE_CHEST);
            sgBoneGetAbsTrans(bone, chst);
            bone = sfCharacterBone(p->obj, PLAYER_BONE_SHOULDER_L);
            sgBoneGetAbsTrans(bone, sldr);
            sgVectorAdd(b_pos, chst, sldr);
            sgVector3Scale(b_pos, b_pos, 0.5f);
            break;
        }
        case HOLD_AT_FOOT_L:
            PlayerAnimeSetNext(p, PLAYER_ANIME_HELD_FOOT_L);
            bone = sfCharacterBone(p->obj, PLAYER_BONE_ANKLE_L);
            sgBoneGetAbsTrans(bone, b_pos);
            break;
        case HOLD_AT_FOOT_R:
            PlayerAnimeSetNext(p, PLAYER_ANIME_HELD_FOOT_R);
            bone = sfCharacterBone(p->obj, PLAYER_BONE_ANKLE_R);
            sgBoneGetAbsTrans(bone, b_pos);
            break;
        case HOLD_AT_NECK:
            PlayerAnimeSetNext(p, PLAYER_ANIME_HELD_NECK);
            bone = sfCharacterBone(p->obj, PLAYER_BONE_NECK);
            sgBoneGetAbsTrans(bone, b_pos);
            break;
        }
        p->hold_time -= sfSysEnvSPF();

        /* he bleeds forwards, a splash in every fourth frame and a drop in every 32nd */
        if ((step_counter & 3) == 0) {
            float d = p->v_rot[1];
            sgVec4 bd;
            float siz;
            bd[0] = sgMathSinF(d);
            bd[1] = 0.0f;
            bd[2] = sgMathCosF(d);
            bd[3] = 1.0f;
            b_dir[0] = bd[0] + 0.4f * sgMathRandFs();
            b_dir[1] = bd[1] + 0.4f * sgMathRandFs();
            b_dir[2] = bd[2] + 0.4f * sgMathRandFs();
            b_dir[3] = bd[3];
            sgVector3Scale(bd, bd, METER(0.2f));
            sgVector3Add(b_pos, b_pos, bd);
            siz = METER(1.0f) + METER(1.5f) * sgMathRandF();
            HitBloodSplash_SetSplash(b_pos, b_dir, sg_vector_zero, siz);
            if ((step_counter & 31) == 0) HitBloodDrop_SetDrop(b_pos, b_dir, sg_vector_zero, METER(1.0f));
        }
        sgVectorCopy(p->v_pos, p->pos);

        /* Shaking the left stick sets him free sooner: each frame takes off half the squared distance that the stick has moved since the last one,
           times a frame's time. From the middle to the edge within one frame is 1/60 of a second, from side to side 1/15; a slow movement counts for
           almost nothing. */
        dis = (GamePadGetAnalogLX(0) - lx_bak) * (GamePadGetAnalogLX(0) - lx_bak) + (GamePadGetAnalogLY(0) - ly_bak) * (GamePadGetAnalogLY(0) - ly_bak);
        lx_bak = GamePadGetAnalogLX(0);
        ly_bak = GamePadGetAnalogLY(0);
        p->hold_time -= 0.5f * dis * sfSysEnvSPF();
        if (p->hold_time < 0.0f) {
            p->hold_time = 0.0f;
            stag_current = 0.0f;
            p->hold = HOLD_BREAKS;
        }
        if (p->battle_stat >= PB_STAT_DEAD) {   /* never true: PlayerBattleMain does not call this function for a dead man */
            p->hold_time = 0.0f;
            p->hold = HOLD_BREAKS;
        }

    } else {                                    /* HOLD_BREAKS */
        float ftime;
        switch (p->hold_kind) {
        case HOLD_AT_HEART:
        default:
            PlayerAnimeSetNext(p, PLAYER_ANIME_FREE_HEART);
            break;
        case HOLD_AT_FOOT_L:
            PlayerAnimeSetNext(p, PLAYER_ANIME_FREE_FOOT_L);
            break;
        case HOLD_AT_FOOT_R:
            PlayerAnimeSetNext(p, PLAYER_ANIME_FREE_FOOT_R);
            break;
        }
        PlayerSEStopDamageLoop();

        /* the first moment he is pushed away from the enemy, with up to 5 m a second; not if it held him by a foot (then the direction is 9999.9) */
        ftime = sgAnimeCurrentFloatFrame(p->anim_frame) * sfSysEnvSPF();
        if (ftime < 0.2f && PlayerBattleHitGetStagDir(PLAYER_HENRY) < 1000.0f) {
            sgVec4 pos_l;
            sgVec4 pos_n;
            sgVec4 pos_r;
            sgVectorCopy(pos_n, p->pos);
            if (ftime < 0.1f) stag_target_lert(METER(5.0f));
            else stag_target_lert(0.0f);
            pos_n[0] += sgMathSinF(PlayerBattleHitGetStagDir(PLAYER_HENRY)) * (stag_current * sfSysEnvSPF());
            pos_n[2] += sgMathCosF(PlayerBattleHitGetStagDir(PLAYER_HENRY)) * (stag_current * sfSysEnvSPF());
            sgVectorCopy(pos_l, p->pos);
            PlayerMaphitSetPos(pos_l, pos_n, pos_r);
            p->pos[0] = pos_r[0];
            p->pos[1] = pos_r[1];
            p->pos[2] = pos_r[2];
        }

        if (PlayerAnimeGetEnd(p) || (anime_over_time(p, 0.7f) && ui_work->move != 0.0f)) {      /* over; the player can cut it short by walking */
            float h;
            p->hold = HOLD_NONE;
            p->damage = PLAYER_DAMAGE_NONE;
            p->gotmode = 0;
            stag_current = 0.0f;
            PlayerBattleHitSetNoHitTime(0.6f);
            h = PlayerGetFloorHeight(METER(0.25f), METER(2.0f));
            if (h > -100000.0f) p->pos[1] = h;
        }
    }
    return 0;
}

/* A Buzz sucks his blood: a splash every 0.8 seconds, from 1.8 m above his feet, on the side where the Buzz is. It takes no health here. */
// XBOX 0x00139e80 PC 0x0053b880
void PlayerBattleDamageBuzzBloodsuck(void)
{
    sgVec4 pos;
    sgVec4 pos_e;
    sgVec4 dir;
    sgVec4 dir_xz;

    if (player_battle_work.special_time > 0.0f) {
        player_battle_work.special_time -= sfSysEnvSPF();
        if (player_battle_work.special_time < 0.0f) player_battle_work.special_time = 0.0f;
    } else {
        sgVectorCopy(pos, playerw[0].v_pos);
        pos[1] -= METER(1.8f);
        EnemyObjGetTargetPos(player_battle_work.special_obj, pos_e);
        sgVector3Sub(dir, pos_e, pos);
        sgVectorCopy(dir_xz, dir);
        dir_xz[1] = 0.0f;
        sgVector3Normalize(dir, dir);
        sgVector3Normalize(dir_xz, dir_xz);
        sgVector3Scale(dir_xz, dir_xz, 30.0f);
        sgVector3Add(pos, pos, dir_xz);
        HitBloodSplash_SetSplash(pos, dir, sg_vector_zero, METER(1.0f));
        player_battle_work.special_time = 0.8f;
    }
}

/* Returns how much higher than pos the floor is there, below 0 if it is lower. Also 0 if there is no floor within 50 cm. */
// XBOX 0x00139fa0 PC 0x0053b9e0
static float floor_height_check(float *pos)
{
    int hit;
    sgPlane plane;
    sgLine line;
    sgVec4 tmp;
    float ret;
    int res;

    sgVectorCopy(line.start, pos);
    sgVectorCopy(line.end, pos);
    line.start[1] -= METER(0.5f);
    line.end[1] += METER(0.5f);
    hit = sfMaphitHybTestLineFrontHitPlane(&line, &plane);
    if (hit) {
        res = sgLineIntersectPlane(&line, &plane, tmp);
        if (res) ret = pos[1] - tmp[1];
        else ret = 0.0f;
    } else {
        ret = 0.0f;
    }
    return ret;
}

/* Tilts him along the slope of the floor, at most 45 degrees. It is measured 75 cm in front of and behind him; if the floor is nowhere there more
   than 5 cm higher than he is, he stays as he is. His body is also lifted a little, so that it does not stick in the floor (below 0 is up).
   MATCH: pos_b is declared before pos_f; in the order of the prototype's list (pos_f first) the two change places in the frame (8 bytes). */
// XBOX 0x0013a030 PC 0x0053ba70
static float set_angle_x(void)
{
    sgVec4 pos_b;
    sgVec4 pos_f;
    float s_f;
    float c_f;
    float height_f;
    float height_b;
    float angle;
    float hdiff;

    s_f = sgMathSinF(playerw[0].v_rot[1]);
    c_f = sgMathCosF(playerw[0].v_rot[1]);
    pos_f[0] = playerw[0].v_pos[0] + METER(0.75f) * s_f;
    pos_f[1] = playerw[0].v_pos[1];
    pos_f[2] = playerw[0].v_pos[2] + METER(0.75f) * c_f;
    pos_b[0] = playerw[0].v_pos[0] - METER(0.75f) * s_f;
    pos_b[1] = playerw[0].v_pos[1];
    pos_b[2] = playerw[0].v_pos[2] - METER(0.75f) * c_f;
    height_f = floor_height_check(pos_f);
    height_b = floor_height_check(pos_b);
    if (height_f < METER(0.05f) && height_b < METER(0.05f)) return 0.0f;

    hdiff = height_f - height_b;
    angle = sgMathAsinF(hdiff / METER(1.5f));
    if (angle > RAD(45.0f)) angle = RAD(45.0f);
    else if (angle < RAD(-45.0f)) angle = RAD(-45.0f);
    mov_angle_x(angle);

    if (height_f > METER(0.05f) && height_b > METER(0.05f)) {
        float dif;
        float f_a = sgMathAbsF(height_f);
        float f_b = sgMathAbsF(height_b);
        if (f_a > f_b) dif = f_b;
        else dif = f_a;
        if (dif > 30.0f) dif = 30.0f;
        PlayerFootHeightSetTarget(-dif);
    } else {
        PlayerFootHeightSetTarget(-METER(0.1f));
    }
    return angle;
}

/* The same across him: 75 cm to each side. pos_r is the point at rot - 90 degrees, which is on his left.
   MATCH: which of the two points is called pos_r. The names are the prototype's; with the two exchanged they change places in the frame (8 bytes
   differ). The names of local vectors can decide their order on the stack (docs/how-to-do-a-file.md). */
// XBOX 0x0013a250 PC 0x0053bcb0
static float set_angle_z(void)
{
    sgVec4 pos_l;
    sgVec4 pos_r;
    float height_l;
    float height_r;
    float angle;
    float s_f;
    float c_f;
    float hdiff;

    s_f = sgMathSinF(playerw[0].v_rot[1] - RAD(90.0f));
    c_f = sgMathCosF(playerw[0].v_rot[1] - RAD(90.0f));
    pos_r[0] = playerw[0].v_pos[0] + METER(0.75f) * s_f;
    pos_r[1] = playerw[0].v_pos[1];
    pos_r[2] = playerw[0].v_pos[2] + METER(0.75f) * c_f;
    pos_l[0] = playerw[0].v_pos[0] - METER(0.75f) * s_f;
    pos_l[1] = playerw[0].v_pos[1];
    pos_l[2] = playerw[0].v_pos[2] - METER(0.75f) * c_f;
    height_r = floor_height_check(pos_r);
    height_l = floor_height_check(pos_l);
    if (height_r < METER(0.05f) && height_l < METER(0.05f)) return 0.0f;

    hdiff = height_r - height_l;
    angle = sgMathAsinF(hdiff / METER(1.5f));
    if (angle > RAD(45.0f)) angle = RAD(45.0f);
    else if (angle < RAD(-45.0f)) angle = RAD(-45.0f);
    mov_angle_z(angle);

    if (height_r > METER(0.05f) && height_l > METER(0.05f)) {
        float dif;
        float f_a = sgMathAbsF(height_r);
        float f_b = sgMathAbsF(height_l);
        if (f_a > f_b) dif = f_b;
        else dif = f_a;
        if (dif > 30.0f) dif = 30.0f;
        PlayerFootHeightSetTarget(-dif);
    } else {
        PlayerFootHeightSetTarget(-METER(0.05f));
    }
    return angle;
}

/* Tilts his dead body along the slope, but not across, once it lies on the floor (PB_STAT_DEAD). */
// XBOX 0x0013a4a0 PC 0x0053bf10
void PlayerBattleDamageSetAngleForDeath(void) { set_angle_x(); }

/* He is thrown to the floor: flies, rolls, lies there tilted like the floor, and is straightened while he gets up. See BossStagParam. */
// XBOX 0x0013a4b0 PC 0x0053bf20
static void stag_boss(float stag_dist)
{
    float ftime = sgAnimeCurrentFloatFrame(playerw[0].anim_frame) * sfSysEnvSPF();
    int num = playerw[0].anime_process - ANIME_BOSS_STAG;
    BossStagParam *param;

    if (num < 0) return;
    param = &boss_param[num];
    if (ftime > param->se) PlayerSESetBattleGeneral(PLAYER_SE_FALL, &playerw[0]);
    if (ftime < param->fly) {
        if (param->correct & TILT_ALONG) set_angle_x();
        if (param->correct & TILT_ACROSS) set_angle_z();
        stag_proc(stag_dist);
    } else if (ftime < param->roll) {
        if (param->correct & TILT_ALONG) set_angle_x();
        if (param->correct & TILT_ACROSS) set_angle_z();
        stag_proc(0.4f * stag_dist);
    } else if (ftime < param->foot) {
        if (param->correct & TILT_ALONG) set_angle_x();
        if (param->correct & TILT_ACROSS) set_angle_z();
    } else {
        mov_angle_x(0.0f);
        mov_angle_z(0.0f);
    }
}

/* The same on the long escalator (subway, scene 13), which runs along x with a slope of 23.4 degrees. He is turned to lie exactly along it, head up
   or down, and pushed to one of its two sides, 80 cm to 1.05 m from the middle (z). Every hit that pushes him comes here, but only the throws have a
   row in boss_param: after any other hit (num below 0) he is not pushed at all here. */
// XBOX 0x0013a5b0 PC 0x0053c030
static void stag_sb13(float stag_dist)
{
    float ftime = sgAnimeCurrentFloatFrame(playerw[0].anim_frame) * sfSysEnvSPF();
    float t_x;
    BossStagParam *param;
    int num;
    float t_z;

    num = playerw[0].anime_process - ANIME_BOSS_STAG;
    if (num < 0) return;
    param = &boss_param[num];
    if (playerw[0].rot[1] > 0.0f) {
        playerw[0].rot[1] = RAD(90.0f);
        t_x = -RAD(23.4f);
    } else {
        playerw[0].rot[1] = RAD(-90.0f);
        t_x = RAD(23.4f);
    }

    if (ftime > param->se) PlayerSESetBattleGeneral(PLAYER_SE_FALL, &playerw[0]);
    if (ftime < param->fly) {
        stag_proc(stag_dist);
        mov_angle_x(t_x);
        PlayerFootHeightSetTarget(-METER(0.05f));
    }
    /* BUG (original): no else here, unlike in stag_boss. While he flies he is also moved as if he rolled, and the time for the push runs down twice
       as fast. He is mostly thrown farther, by up to half. */
    if (ftime < param->roll) {
        stag_proc(0.4f * stag_dist);
        mov_angle_x(t_x);
        PlayerFootHeightSetTarget(-METER(0.05f));
    } else if (ftime < param->foot) {
        playerw[0].rot[0] = t_x;
        PlayerFootHeightSetTarget(-METER(0.05f));
    } else if (ftime < 3.0f) {
        mov_angle_x(0.0f);
    } else {
        playerw[0].rot[0] = 0.0f;
    }

    /* t_z: where he should be; 0: he is there already */
    if (playerw[0].pos[2] > 0.0f) {
        if (playerw[0].pos[2] > METER(1.05f)) t_z = METER(1.05f);
        else if (playerw[0].pos[2] < METER(0.8f)) t_z = METER(0.8f);
        else t_z = 0.0f;
    } else {
        if (playerw[0].pos[2] < -METER(1.05f)) t_z = -METER(1.05f);
        else if (playerw[0].pos[2] > -METER(0.8f)) t_z = -METER(0.8f);
        else t_z = 0.0f;
    }
    if (t_z != 0.0f) playerw[0].pos[2] = 0.5f * t_z + 0.5f * playerw[0].pos[2];
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
