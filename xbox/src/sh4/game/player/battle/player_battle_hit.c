/* sh4/game/player/battle/player_battle_hit.c: what hits Henry, and who holds him.

   PlayerBattleHitSearchAttack is called in every frame. It looks for attacks of enemies (BattleHit) that touch his collision object; the nearest one
   hurts him, unless he is still suffering from the last one (battle_hit). Health, blood and his cry are dealt with here. The motion, the direction
   and how far he is pushed are only noted; player_battle_damage.c asks for them with the Get functions and carries them out from this frame on.
   Enemies that take hold of him call the Hold functions themselves: a dog holds a leg, a ghost his heart.

   In the arrays, 0 is Henry. 1 would be Eileen, but no enemy ever hits her or takes hold of her through this file: a dog could choose her as its
   target, but never does. */
#include "player_battle.h"
#include "game_effect.h"

typedef struct {                                /* what a kind of hit does to him */
    int front;                                  /* 00 his motion when it comes from in front of him ... */
    int back;                                   /* 04 ... and from behind. Numbers of motions, counted as PLAYER_ANIME_... (player.h), but those of dam_tbl,
                                                   0x41 to 0x57, have no names there: only the first has one, PLAYER_ANIME_HIT */
    float stag_dist;                            /* 08 how far he is pushed, for each second */
    float stag_time;                            /* 0c for how many seconds */
} DamageTable;                                  /* 0x10 bytes */
typedef struct {                                /* a place that hurts him as long as he stands in it; see range_data */
    sgSphere *range;                            /* 00 */
    float damage;                               /* 04 */
    sgSphere sph;         /* 08 */
} RangeData;                                    /* 0x1c bytes */
typedef struct {                                /* the attacks that touch him in this frame */
    int attack_num;                             /* 00 how many; nobody reads it */
    sfCldObject *attack_obj[4];                 /* 04 */
    sgVec4 attack_dir;                          /* 14 of attack_hit; nobody reads this one and the next */
    sgVec4 attack_pos;                          /* 24 */
    BattleHit *attack_hit;                      /* 34 the nearest, or 0 */
    unsigned int last_id;                       /* 38 the attack that hit him last: the same one does not hit twice */
    float nohit_time;                           /* 3c seconds in which nothing hits him */
} HitWork;                                      /* 0x40 bytes */

/* The index of both tables is the kind of hit, HIT_TYPE_... Which attack is of which kind: battle_hit_type in battle_damage_table.c. */
static int damage_type_to_se[17] = {
    0, PLAYER_SE_HURT, PLAYER_SE_HURT_LIGHT, PLAYER_SE_HURT, PLAYER_SE_HURT_LIGHT, PLAYER_SE_HURT, PLAYER_SE_HURT_LIGHT, PLAYER_SE_HURT_SUCKED,
    PLAYER_SE_HURT_HARD, PLAYER_SE_HURT_HARD, PLAYER_SE_HURT_HARD, PLAYER_SE_HURT_HARD, PLAYER_SE_HURT_HARD, PLAYER_SE_HURT_HARD, PLAYER_SE_HURT_HARD,
    PLAYER_SE_HURT, 0
};
static DamageTable dam_tbl[17] = {
    { 0x0, 0x0, 0.0f, 0.0f },                   /* HIT_TYPE_NONE: no attack of an enemy */
    { 0x41, 0x43, METER(0.75f), 0.766f },       /* STAGGER_1: a twin's jump, a shot */
    { 0x42, 0x44, 0.0f, 0.0f },                 /* FLINCH_1: a leech, the dive of a Buzz */
    { 0x45, 0x47, METER(0.75f), 0.766f },       /* STAGGER_2: a twin's hand, Walter's pipe */
    { 0x46, 0x48, 0.0f, 0.0f },                 /* FLINCH_2: a twin's turn */
    { 0x49, 0x4b, METER(0.75f), 0.7f },         /* STAGGER_3: a dog's bite */
    { 0x4a, 0x4c, 0.0f, 0.0f },                 /* FLINCH_3: the headbutt of a ghost (MULTI), Walter's chainsaw */
    { 0x4d, 0x4e, 0.0f, 0.0f },                 /* PECK: a Buzz pecks him or sucks his blood */
    { 0x41, 0x43, METER(1.75f), 0.8f },         /* HIT_TYPE_BLAST: BAK_FAT_BOMB, BAK_GHOSTSTAIN_FLICK */
    { 0x4f, 0x55, METER(2.5f), 1.266f },        /* HIT_TYPE_THROWN: BAK_KABE_STRIKE */
    { 0x50, 0x56, METER(2.25f), 1.7f },         /* 10 BAK_KABE_HEADBUTT */
    { 0x51, 0x57, METER(2.5f), 1.333f },        /* 11 BAK_KABE_SIDEBLOW */
    { 0x52, 0x52, METER(2.5f), 1.1f },          /* 12 BAK_KILLER_BLOWOFF */
    { 0x53, 0x53, METER(2.5f), 1.0f },          /* 13 BAK_WHEEL_DASH */
    { 0x54, 0x54, METER(2.25f), 1.066f },       /* HIT_TYPE_THROWN_LAST: BAK_KABE_BRINGDOWN */
    { 0x41, 0x43, METER(1.25f), 0.8f },         /* HIT_TYPE_15; no attack has this one and the next */
    { 0x41, 0x43, 0.0f, 0.0f },
};
static HitWork lwork;

/* Places that hurt whoever stands in them. Nothing in the game puts one into the list: range_data_num is only ever set to 0, so
   PlayerBattleHitRangeProc and PlayerBattleHitRangeGetTotal always return 0. */
static int range_data_num;
static RangeData range_data[32];

/* the last hit, for player_battle_damage.c */
#define HIT_FROM_FRONT  0
#define HIT_FROM_BEHIND 1
static int stag_hit_num;                        /* set to 0 and never read */
static float stag_time[PLAYER_MAX];             /* seconds he is still pushed */
static int dam_type[PLAYER_MAX];                /* HIT_TYPE_... */
static float stag_dir[PLAYER_MAX];              /* the direction he is pushed in, an angle about y; 9999.9: none */
static sgVec4 dam_pos[PLAYER_MAX];              /* where it came from; never read */
static float stag_dist;                         /* how far he is pushed, for each second */
static float total_bak[PLAYER_MAX];             /* what PlayerBattleHitRangeProc returned last */
static int dam_dir[PLAYER_MAX];                 /* HIT_FROM_...: where the hit came from */

/* Returns 1 for the attacks whose direction is counted from where they come from, even if they have one of their own. */
static int dir_from_origin(BattleAttackKind kind)
{
    int ret = 0;
    if (kind == BAK_HIL_WALL || kind == BAK_HIL_FLOOR || kind == BAK_FAT_DASH || kind == BAK_GHOSTSTAIN_FLICK) ret = 1;
    return ret;
}

// XBOX 0x0013c8a0 PC 0x0053e360
void PlayerBattleHitInitLWork(void)
{
    lwork.last_id = 0;
    lwork.attack_num = 0;
    lwork.nohit_time = 0.0f;
    stag_time[0] = 0.0f;
    dam_type[0] = HIT_TYPE_NONE;
}

/* For so many seconds nothing hits him or takes hold of him, except the bite of the dogs. 1.6 times as long at the easy level and below.
   What was left of the time before is lost, even if it was longer. */
// XBOX 0x0013c8d0 PC 0x0053e380
void PlayerBattleHitSetNoHitTime(float time)
{
    if (GameGetGameLevel() <= ACTION_LEVEL_EASY) lwork.nohit_time = 1.6f * time;
    else lwork.nohit_time = time;
}

static __inline int is_no_hit_time(void) { if (lwork.nohit_time > 0.0f) return 1; return 0; }

// XBOX 0x0013c900 PC 0x0053e3b0
void PlayerBattleHitDecreseNoHitTime(void)
{
    lwork.nohit_time -= sfSysEnvSPF();
    if (lwork.nohit_time < 0.0f) lwork.nohit_time = 0.0f;
}

// XBOX 0x0013c930 PC 0x0053e3e0
void PlayerBattleHitRangeClear(void) { range_data_num = 0; }

// XBOX 0x0013c940 PC 0x0053e3f0
void PlayerBattleHitRangeInit(void)
{
    range_data_num = 0;
    total_bak[0] = total_bak[1] = 0.0f;
}

/* Blood flies from the middle of his body toward pos, where the hit came from. It begins at the height of pos, but at least 50 cm and at most 1.8 m
   above his feet. */
// XBOX 0x0013c960 PC 0x0053e410
static void hit_blood(_PLAYER_WORK *p, float *pos, float shock)
{
    sgVec4 b_pos;
    sgVec4 b_dir;
    sgVec4 speed;
    float h;
    float rad;

    sgVectorCopy(b_pos, p->pos);
    h = pos[1];
    if (b_pos[1] - h < METER(0.5f)) h = b_pos[1] - METER(0.5f);
    else if (b_pos[1] - h > METER(1.8f)) h = p->pos[1] - METER(1.8f);
    b_pos[1] = h;
    sgVector3Sub(b_dir, pos, b_pos);
    sgVector3Normalize(b_dir, b_dir);

    if (shock < 50.0f) rad = METER(1.5f);
    else rad = METER(1.5f) + 4.0f * (shock - 50.0f);
    sgVectorCopy(speed, sg_vector_zero);
    HitBloodSplash_SetSplash(b_pos, b_dir, speed, rad);
    HitBloodDrop_SetDrop(b_pos, b_dir, speed, METER(1.0f));
}

/* An attack hits him: takes health, draws blood, notes how he staggers, and tells the attacker (GB_HIT_RES_PLAYER_HIT). From here on no hit, hold or
   curse can hurt him (gotmode) until PlayerBattleDamageProc is done with this hit; a Buzz that sucks his blood still does. Returns 1, or 4 if he
   cannot be hit now; nobody asks. */
// XBOX 0x0013ca60 PC 0x0053e550
static int battle_hit(BattleHit *b_hit, int hit_type)
{
    _PLAYER_WORK *p = &playerw[0];
    sgVec4 pos;
    int r;
    float atn;
    sgVec4 bh_dir;
    int from;
    int dir_is;
    float shock;

    if (p->damage || p->gotmode || p->hold) return 4;
    PlayerWeaponRemoveCldEntry(p);              /* his own attack is broken off */
    BattleHitGetOriginPoint(b_hit, pos);
    sgVectorCopy(dam_pos[0], pos);
    dam_type[0] = hit_type;

    /* atn: the direction in which the attack goes. If he looks the other way, it came from in front of him */
    from = dir_from_origin(BattleHitGetKind(b_hit));
    dir_is = BattleHitGetDirection(b_hit, bh_dir);
    if (from || !dir_is) atn = sgMathAtan2F(p->v_pos[0] - pos[0], p->v_pos[2] - pos[2]);
    else atn = sgMathAtan2F(bh_dir[0], bh_dir[2]);
    if (sgMathCosF(p->rot[1] - atn) < 0.0f) dam_dir[0] = HIT_FROM_FRONT;
    else dam_dir[0] = HIT_FROM_BEHIND;
    stag_dir[0] = sgMathAngleRegulateF(atn);
    stag_time[0] = dam_tbl[hit_type].stag_time;
    stag_hit_num = 0;
    shock = BattleHitGetShock(b_hit);
    if (shock > 50.0f) shock /= 50.0f;
    else shock = 1.0f;
    stag_dist = shock * dam_tbl[hit_type].stag_dist;

    r = PlayerDamage(PLAYER_HENRY, BattleHitGetDamage(b_hit));
    if (BattleHitGetKind(b_hit) != BAK_FAT_SING && BattleHitGetKind(b_hit) != BAK_GHOSTSTAIN_FLICK) hit_blood(p, pos, BattleHitGetShock(b_hit));
    if (BattleHitGetKind(b_hit) == BAK_BUZZ_BLOODSUCK) {        /* a Buzz begins to suck; PlayerBattleDamageBuzzBloodsuck goes on with the blood */
        player_battle_work.special_obj = BattleHitGetOrigin(b_hit);
        player_battle_work.special_time = 0.8f;
    }

    p->target = 0;
    p->target_mode = TARGET_MODE_NONE;
    p->damage = PLAYER_DAMAGE_REELING;
    p->gotmode = 1;
    p->hold = HOLD_NONE;
    if (r) p->battle_stat = PB_STAT_DEAD;
    else PlayerSESetBattleGeneral(damage_type_to_se[hit_type], p);
    BattleHitSetResult(b_hit, GB_HIT_RES_PLAYER_HIT);
    return 1;
}

/* Is he hit in this frame? Of the attacks that touch him (it looks at four at most) only the one whose origin is nearest counts, even if that one
   has hit him already and another has not. Returns how many collision objects of attacks touch him; nobody asks. */
// XBOX 0x0013ccf0 PC 0x0053e7c0
int PlayerBattleHitSearchAttack(void)
{
    int ret = 0;
    int hit;                                    /* never read */
    int i;
    float near_dist = 999999.9f;
    BattleHit *b_hit;

    hit = sfCldTestObjectByKindAND(&playerw[0].cld_obj, CLD_KIND_ENEMY_ATTACK);
    lwork.attack_num = 0;
    lwork.attack_hit = 0;
    sgVectorCopy(lwork.attack_pos, sg_vector_zero);
    sgVectorCopy(lwork.attack_dir, sg_vector_zero);
    for (i = 0; i < sfCldTestResultNObjects(); i++) {
        if (i >= 4) break;
        lwork.attack_obj[i] = sfCldTestResultObject(i);
        b_hit = BattleHitFromCldObject(lwork.attack_obj[i]);
        if (b_hit) {
            float dist;
            sgVec4 stmp;
            sgVec4 pos_a;
            sgVec4 pos_p;
            BattleHitGetOriginPoint(b_hit, pos_a);
            sgVectorCopy(pos_p, playerw[0].cld_obj.tree_object.bounding_ball.center);
            sgVector3Sub(stmp, pos_a, pos_p);
            dist = sgVector3Length(stmp);
            if (dist < near_dist) {
                lwork.attack_hit = b_hit;
                sgVectorCopy(lwork.attack_pos, pos_a);
                BattleHitGetDirection(b_hit, lwork.attack_dir);
                near_dist = dist;
            }
        }
        lwork.attack_num++;
        ret++;
    }

    if (lwork.attack_hit) {
        unsigned int c_id = BattleHitGetID(lwork.attack_hit);
        if (c_id != lwork.last_id && playerw[0].damage == PLAYER_DAMAGE_NONE && playerw[0].gotmode == 0 && !is_no_hit_time()) {
            battle_hit(lwork.attack_hit, BattleHitTypeGet(BattleHitGetKind(lwork.attack_hit)));
            lwork.last_id = c_id;
        }
    }
    return ret;
}

/* Like battle_hit, for an attack without a BattleHit: only the bite of the dogs (en_hyena.c), who know themselves that they have hit him. The time
   without hits (nohit_time) does not protect him from it, and his weapon can still hit while he staggers. Returns 1 if it hurts him, otherwise 4;
   nobody asks. */
// XBOX 0x0013ce80 PC 0x0053e9f0
int PlayerBattleHitByType(float damage, int hit_type, float *origin)
{
    _PLAYER_WORK *p = &playerw[0];
    int r;
    float atn;

    if (p->damage || p->gotmode) return 4;
    sgVectorCopy(dam_pos[0], origin);
    dam_type[0] = hit_type;

    atn = sgMathAtan2F(p->v_pos[0] - origin[0], p->v_pos[2] - origin[2]);
    if (sgMathCosF(p->rot[1] - atn) < 0.0f) dam_dir[0] = HIT_FROM_FRONT;
    else dam_dir[0] = HIT_FROM_BEHIND;
    stag_dir[0] = sgMathAngleRegulateF(atn);
    stag_time[0] = dam_tbl[hit_type].stag_time;
    stag_hit_num = 0;
    stag_dist = dam_tbl[hit_type].stag_dist;

    r = PlayerDamage(PLAYER_HENRY, damage);
    if (hit_type == HIT_TYPE_STAGGER_1 || hit_type == HIT_TYPE_STAGGER_2 || hit_type == HIT_TYPE_STAGGER_3
        || (hit_type >= HIT_TYPE_BLAST && hit_type <= HIT_TYPE_THROWN_LAST)) {
        hit_blood(p, origin, 100.0f);
    } else if (hit_type <= HIT_TYPE_PECK) {
        hit_blood(p, origin, 50.0f);
    }

    p->target = 0;
    p->target_mode = TARGET_MODE_NONE;
    p->damage = PLAYER_DAMAGE_REELING;
    p->gotmode = 1;
    p->hold = HOLD_NONE;
    if (r) p->battle_stat = PB_STAT_DEAD;
    else PlayerSESetBattleGeneral(damage_type_to_se[hit_type], p);
    return 1;
}

/* Gives the place of his body that an enemy goes for. pos_kind: HOLD_AT_... */
// XBOX 0x0013d010 PC 0x0053eb80
void PlayerBattleGetHitPos(float *pos, int player_type, int pos_kind)
{
    _PLAYER_WORK *p = &playerw[player_type];
    sgBone *bone;

    switch (pos_kind) {
    default:
        sgVectorCopy(pos, sg_vector_zero);
        break;
    case HOLD_AT_HEART: {                       /* halfway between chest and left shoulder */
        sgVec4 chst;
        sgVec4 sldr;
        bone = sfCharacterBone(p->obj, PLAYER_BONE_CHEST);
        sgBoneGetAbsTrans(bone, chst);
        bone = sfCharacterBone(p->obj, PLAYER_BONE_SHOULDER_L);
        sgBoneGetAbsTrans(bone, sldr);
        sgVectorAdd(pos, chst, sldr);
        sgVectorScale(pos, pos, 0.5f);
        break;
    }
    case HOLD_AT_FOOT_L:
        bone = sfCharacterBone(p->obj, PLAYER_BONE_ANKLE_L);
        sgBoneGetAbsTrans(bone, pos);
        break;
    case HOLD_AT_FOOT_R:
        bone = sfCharacterBone(p->obj, PLAYER_BONE_ANKLE_R);
        sgBoneGetAbsTrans(bone, pos);
        break;
    case HOLD_AT_HEAD:
        bone = sfCharacterBone(p->obj, PLAYER_BONE_HEAD);
        sgBoneGetAbsTrans(bone, pos);
        break;
    case HOLD_AT_NECK:
        bone = sfCharacterBone(p->obj, PLAYER_BONE_NECK);
        sgBoneGetAbsTrans(bone, pos);
        break;
    }
}

/* The same as PlayerGetFloorHeight, but for any place: the height of the floor between s_upper above pos and s_lower below it, or -10000000 if there
   is none. */
// XBOX 0x0013d110 PC 0x0053eca0
static float get_floor_height(float *pos, float s_upper, float s_lower)
{
    sgLine line;
    sgPlane plane;
    int hit;
    sgVec4 tmp;
    int res;

    line.start[0] = pos[0];
    line.start[1] = pos[1] - s_upper;
    line.start[2] = pos[2];
    line.end[0] = pos[0];
    line.end[1] = pos[1] + s_lower;
    line.end[2] = pos[2];
    hit = sfMaphitHybTestLineFrontHitPlane(&line, &plane);
    if (hit) res = sgLineIntersectPlane(&line, &plane, tmp);
    else return -10000000.0f;
    return res ? tmp[1] : -10000000.0f;
}

/* An enemy takes hold of him at pos_kind (HOLD_AT_...) for hold_time seconds; damage is what the grip itself costs him. Returns 0 if it cannot: he is
   hurt or dead, or nothing can hurt him now. The dogs ask for a foot, the ghosts for his heart; no enemy asks for head or neck. */
// XBOX 0x0013d1b0 PC 0x0053ed20
int PlayerBattleHitHoldSet(int player_type, int pos_kind, float hold_time, float damage)
{
    _PLAYER_WORK *p = &playerw[player_type];
    int r;

    if (p->damage || p->battle_stat >= PB_STAT_DEAD || p->gotmode || is_no_hit_time()) return 0;
    if (pos_kind <= 0 || pos_kind >= HOLD_AT_NECK + 1) return 0;        /* MATCH: with "> HOLD_AT_NECK" 2 bytes differ */

    /* stag_dir: where he is pushed when he gets free. Away from the nearest enemy that can fight, which should be the one that holds him; if there is
       none, backwards. Held by a foot he is not pushed at all */
    if (pos_kind == HOLD_AT_HEART || pos_kind == HOLD_AT_NECK) {
        sfObj *o = PlayerBattleSearchBattleEnemyNear();
        if (o) {
            sgVec4 pos_e;
            float vx;
            float vz;
            float atn;
            EnemyObjGetTargetPos(o, pos_e);
            vz = p->pos[2] - pos_e[2];
            vx = p->pos[0] - pos_e[0];
            atn = sgMathAtan2F(vx, vz);
            stag_dir[player_type] = sgMathAngleRegulateF(atn);
        } else {
            stag_dir[player_type] = sgMathAngleRegulateF(p->rot[1] + RAD(180.0f));
        }
    } else {
        stag_dir[player_type] = 9999.9f;
    }

    r = PlayerDamage(player_type, damage);
    p->damage = PLAYER_DAMAGE_REELING;
    p->hold = HOLD_HELD;
    p->hold_kind = pos_kind;
    p->hold_time = hold_time;
    p->battle_stat = PB_STAT_NONE;
    if (pos_kind == HOLD_AT_HEART) {
        if (PlayerBattleSearchPickgirlAttack()) PlayerSESetBattleGeneral(PLAYER_SE_HELD_PICKGIRL, p);
        else PlayerSESetBattleGeneral(PLAYER_SE_HELD_HEART, p);
    } else {
        PlayerSESetBattleGeneral(PLAYER_SE_HELD, p);
    }

    {                                           /* blood, from 10 cm beside the place: away from the enemy, or forwards if it holds a foot */
        sgVec4 b_pos;
        sgVec4 b_dir;
        sgBone *bone;
        switch (pos_kind) {
        case HOLD_AT_HEART:
        default: {
            sgVec4 chst;
            sgVec4 sldr;
            bone = sfCharacterBone(p->obj, PLAYER_BONE_CHEST);
            sgBoneGetAbsTrans(bone, chst);
            bone = sfCharacterBone(p->obj, PLAYER_BONE_SHOULDER_L);
            sgBoneGetAbsTrans(bone, sldr);
            sgVectorAdd(b_pos, chst, sldr);
            sgVector3Scale(b_pos, b_pos, 0.5f);
            break;
        }
        case HOLD_AT_FOOT_L:
            bone = sfCharacterBone(p->obj, PLAYER_BONE_ANKLE_L);
            sgBoneGetAbsTrans(bone, b_pos);
            break;
        case HOLD_AT_FOOT_R:
            bone = sfCharacterBone(p->obj, PLAYER_BONE_ANKLE_R);
            sgBoneGetAbsTrans(bone, b_pos);
            break;
        case HOLD_AT_HEAD:
            bone = sfCharacterBone(p->obj, PLAYER_BONE_HEAD);
            sgBoneGetAbsTrans(bone, b_pos);
            break;
        case HOLD_AT_NECK:
            bone = sfCharacterBone(p->obj, PLAYER_BONE_NECK);
            sgBoneGetAbsTrans(bone, b_pos);
            break;
        }
        {
            float d;
            sgVec4 pls;
            if (stag_dir[player_type] > 9999.0f) d = p->rot[1];
            else d = stag_dir[player_type];
            b_dir[0] = sgMathSinF(d);
            b_dir[1] = 0.0f;
            b_dir[2] = sgMathCosF(d);
            b_dir[3] = 1.0f;
            sgVector3Scale(pls, b_dir, METER(0.1f));
            sgVector3Add(b_pos, b_pos, pls);
            HitBloodSplash_SetSplash(b_pos, b_dir, sg_vector_zero, METER(2.0f));
            HitBloodDrop_SetDrop(b_pos, b_dir, sg_vector_zero, METER(1.0f));
        }
    }
    PlayerWeaponRemoveCldEntry(p);
    if (r) p->battle_stat = PB_STAT_DEAD;
    return 1;
}

/* Moves him so that the place he is held by is at pos. A ghost keeps him in its grip with this (EnemyGhostCommonPlayerBattleHitSetHeartPos, the only
   caller). Returns 0 if he is not held, or if there is a wall, an edge or too long a way between; then he gets free. */
// XBOX 0x0013d4d0 PC 0x0053f000
int PlayerBattleHitSetPos(int player_type, int pos_kind, float *pos)
{
    _PLAYER_WORK *p = &playerw[player_type];
    sgVec4 trans;
    sgVec4 tmp1;
    sgVec4 tmp2;
    sgBone *bone;

    if (p->hold != HOLD_HELD || p->damage == PLAYER_DAMAGE_NONE || p->battle_stat >= PB_STAT_DEAD) return 0;

    /* trans: where that place of his body is now */
    switch (pos_kind) {
    case HOLD_AT_HEART:
    default:
        bone = sfCharacterBone(p->obj, PLAYER_BONE_CHEST);
        sgBoneGetAbsTrans(bone, tmp1);
        bone = sfCharacterBone(p->obj, PLAYER_BONE_SHOULDER_L);
        sgBoneGetAbsTrans(bone, tmp2);
        sgVectorAdd(trans, tmp1, tmp2);
        sgVectorScale(trans, trans, 0.5f);
        break;
    case HOLD_AT_FOOT_L:
        bone = sfCharacterBone(p->obj, PLAYER_BONE_ANKLE_L);
        sgBoneGetAbsTrans(bone, trans);
        break;
    case HOLD_AT_FOOT_R:
        bone = sfCharacterBone(p->obj, PLAYER_BONE_ANKLE_R);
        sgBoneGetAbsTrans(bone, trans);
        break;
    case HOLD_AT_NECK:
        bone = sfCharacterBone(p->obj, PLAYER_BONE_NECK);
        sgBoneGetAbsTrans(bone, trans);
        break;
    }

    {
        sgVec4 pos_n;                           /* where his feet would go */
        sgLine line;
        int hit;
        float h_pre;
        float h_nex;
        float p_len;

        sgVector4Sub(tmp1, pos, trans);
        sgVectorAdd(tmp2, p->pos, tmp1);
        sgVectorCopy(pos_n, tmp2);

        /* a wall on the way there, or up to 35 cm behind it? Looks along a level line 50 cm above his feet */
        sgVectorCopy(line.start, p->pos);
        line.start[1] -= METER(0.5f);
        sgVectorCopy(line.end, pos_n);
        line.end[1] = line.start[1];
        sgVector4Sub(tmp1, line.end, line.start);
        p_len = sgVector3NormalizeLen(tmp1, tmp1);
        p_len += METER(0.35f);
        sgVector3Scale(tmp2, tmp1, p_len);
        sgVectorAdd(line.end, line.start, tmp2);
        hit = sfMaphitTestLine(&line);
        if (hit) {
            p->hold = HOLD_BREAKS;
            p->hold_time = 0.0f;
            return 0;
        }

        /* the same along the straight line to the new place, up or down */
        sgVectorCopy(line.start, p->pos);
        line.start[1] -= 99.0f;
        sgVectorCopy(line.end, pos_n);
        line.end[1] -= 99.0f;
        hit = sfMaphitTestLine(&line);
        if (hit) {
            p->hold = HOLD_BREAKS;
            p->hold_time = 0.0f;
            return 0;
        }

        /* no floor there, or one more than 50 cm higher or lower than here? */
        sgVectorCopy(line.start, pos_n);
        sgVectorCopy(line.end, pos_n);
        line.start[1] -= 99.0f;
        line.end[1] += 99.0f;
        hit = sfMaphitTestLine(&line);
        if (!hit) {
            p->hold = HOLD_BREAKS;
            p->hold_time = 0.0f;
            return 0;
        }
        h_pre = PlayerGetFloorHeight(METER(0.75f), METER(0.75f));
        h_nex = get_floor_height(pos_n, METER(0.75f), METER(0.75f));
        if (sgMathAbsF(h_nex - h_pre) > METER(0.5f) || h_pre < -9999990.0f || h_nex < -9999990.0f) {
            p->hold = HOLD_BREAKS;
            p->hold_time = 0.0f;
            return 0;
        }

        /* more than 75 cm away? At the very beginning that is allowed */
        if (PlayerAnimeOverByRatio(p, 0.05f)) {
            sgVec4 sb;
            float dist;
            sgVector3Sub(sb, pos_n, p->pos);
            dist = sgVector3Length(sb);
            if (dist > METER(0.75f)) {
                p->hold = HOLD_BREAKS;
                p->hold_time = 0.0f;
                return 0;
            }
        }
    }

    /* the way is free: walls still hold him back sideways, but his height is just what the enemy wants */
    sgVector4Sub(tmp1, pos, trans);
    sgVectorAdd(tmp2, p->pos, tmp1);
    {
        sgVec4 pos_l;
        sgVec4 pos_n;
        sgVec4 pos_r;
        sgVectorCopy(pos_n, tmp2);
        pos_n[1] = p->pos[1];
        sgVectorCopy(pos_l, p->pos);
        PlayerMaphitSetPos(pos_l, pos_n, pos_r);
        p->pos[0] = pos_r[0];
        p->pos[1] = tmp2[1];
        p->pos[2] = pos_r[2];
        sgVectorCopy(p->v_pos, p->pos);
    }
    return 1;
}

/* Returns HOLD_... */
// XBOX 0x0013d900 PC 0x0053f470
int PlayerBattleHitGetHoldStatus(int player_type)
{
    int ret;

    switch (playerw[player_type].hold) {
    case HOLD_NONE:
    default:
        ret = HOLD_NONE;
        break;
    case HOLD_HELD:
        ret = HOLD_HELD;
        break;
    case HOLD_BREAKS:
        ret = HOLD_BREAKS;
        break;
    }
    return ret;
}

/* The enemy lets go of him. Returns 0 if nobody holds him. */
// XBOX 0x0013d930 PC 0x0053f4a0
int PlayerBattleHitHoldRelease(int player_type)
{
    _PLAYER_WORK *p = &playerw[player_type];
    if (p->hold != HOLD_HELD || p->damage == PLAYER_DAMAGE_NONE) return 0;
    p->hold = HOLD_BREAKS;
    return 1;
}

/* Adds up the damage of all the places in range_data that he stands in. There never is one, so it always returns 0. */
// XBOX 0x0013d970 PC 0x0053f4e0
float PlayerBattleHitRangeProc(int player_type)
{
    int i;
    float total;
    _PLAYER_WORK *p = &playerw[player_type];

    if (range_data_num == 0) return 0.0f;
    total = 0.0f;
    for (i = 0; i < range_data_num; i++) {
        float xx = p->pos[0] - range_data[i].range->center[0];
        float yy = p->pos[1] - range_data[i].range->center[1];
        float zz = p->pos[2] - range_data[i].range->center[2];
        float r = range_data[i].range->radius;
        if (xx * xx + yy * yy + zz * zz < r * r) total += range_data[i].damage;
    }
    total_bak[player_type] = total;
    return total;
}

// XBOX 0x0013dbd0 PC 0x0053f6b0
float PlayerBattleHitRangeGetTotal(int player_type) { return total_bak[player_type]; }
// XBOX 0x0013dbe0 PC 0x0053f6c0
float PlayerBattleHitGetStagDir(int player_type) { return stag_dir[player_type]; }
// XBOX 0x0013dbf0 PC 0x0053f6d0
float PlayerBattleHitGetStagDist(int player_type) { return stag_dist; }

/* Returns the seconds he is still pushed, 0 when that is over. It counts them down itself, by one frame of his motion for each call. */
// XBOX 0x0013dc00 PC 0x0053f6e0
float PlayerBattleHitGetStagTime(int player_type)
{
    float mult;

    if (stag_time[player_type] == 0.0f) return 0.0f;
    mult = playerw[0].anim_speed > 0.0f ? playerw[0].anim_speed : 1.0f;
    stag_time[player_type] -= mult * sfSysEnvSPF();
    if (stag_time[player_type] < 0.0f) stag_time[player_type] = 0.0f;
    return stag_time[player_type];
}

// XBOX 0x0013dc80 PC 0x0053f760
int PlayerBattleHitGetType(int player_type) { return dam_type[player_type]; }

/* his motion for the last hit */
// XBOX 0x0013dc90 PC 0x0053f770
int PlayerBattleHitGetMotion(int player_type)
{
    if (dam_dir[player_type] != HIT_FROM_FRONT) return dam_tbl[dam_type[player_type]].back;
    else return dam_tbl[dam_type[player_type]].front;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
