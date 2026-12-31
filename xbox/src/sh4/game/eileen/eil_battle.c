/* sh4/game/eileen/eil_battle.c: what Eileen suffers, and whom she fights: her life, the curse on her, what touches her, and the choice of an enemy
   and of an attack. In every frame in which she is in Henry's scene, Eileen() calls EileenCldCheck, EilBattleHitProcess and EilBattleEnemyAnalize.
   What she then does about it is decided in eileen.c.

   Her life goes from 100 down to 0 (and on to -10, from where she needs longer to get up). An enemy's attack takes from it. So does the curse of a
   ghost, but where that is measured is a matter of chance (the BUG in EilBattleHitProcess). So does being left alone with enemies: 5 or 10 with every
   scene Henry enters, but for room 302 (EileenSceneStart). A hit from Henry costs her no life; she staggers, and if no enemy is near it is counted.
   She gets a little life back in every frame. At 0 she falls and lies there until she has a quarter of it again (EilDown). Below a quarter she limps,
   and below a half, or a quarter with a better weapon, she no longer attacks (AttackOnCheck).

   The curse is three numbers from 0 to 1:
     curse_value           how cursed she is; it is saved with the game
     curse_value_base      where curse_value goes by itself: how she has been treated so far (CalcCurseBaseValue)
     curse_value_current   what shows. It follows curse_value within a second or two. Until film 9 in the subway world has been shown (flag 343),
                           EileenEventCheck sets it back to 0 in every frame

   What makes it rise: she falls (0.2, EilDown); she carries the gun, and more with every shot (EilGunAttack), but not in MC_GAME_ALL_WEAPONS; a
   ghost's curse, with the same BUG. The last fight begins with curse_value_base in its place (EileenLast). What makes it fall: the candles; and while
   she has a fit, the saint medallion too, if Henry wears it near her.

   Where it shows: stains on her skin (EilDrawPre). From 0.25 on she talks madly now and then (InsaneWakeUpCheck). From 0.5 on she is less ready to
   fight and reads the diary in the forest like a child (EileenEventFRReadStyle). From 0.7 on she fights still less, waits in another pose, no longer
   speaks about the place (StageTalkWakeUpCheck), and has fits, which hurt Henry (EilInsane). In the last fight it says how fast she walks to her
   death (EileenLast). */
#define NO_PC_FLOATS            /* see sh4.h, and docs/evidence.md */
#include "game_battle.h"        /* before enemy.h, which has a smaller copy of it */
#include "eileen.h"
#include "player_battle.h"
#include "sys_storage_mc.h"

/* The enemies on the floor that already got their last attacks from her (EilAttackFinish). She leaves them alone for FINISH_FRAMES, or until they get
   up again. */
#define FINISH_TARGETS 4
#define FINISH_FRAMES  300
typedef struct {
    u32 enemy;                                  /* 0 EnemyObjID; 0: the place is free */
    int timer;                                  /* 4 the frames left */
} EilFinishTarget;                              /* 0x8 bytes */
static struct { EilFinishTarget targets[FINISH_TARGETS]; } ft_work;

typedef struct {                                /* an enemy she could fight */
    sgVec4 target_pos;                          /* 00 */
    sgVec4 target_dir;                          /* 10 */
    float to_target;                            /* 20 how far it is; a quarter of it if the enemy holds somebody */
    sfObj *target;                              /* 24 */
} EilBattleTarget;                              /* 0x28 bytes */

/* Enters an enemy in ft_work, in a free place or in that of the oldest. The name is ours, as is the next: in the PC version both are part of their
   callers. */
// XBOX 0x00045a80
static void finish_target_entry(sfObj *enemy)
{
    int i, n = 0, min = FINISH_FRAMES;
    u32 id = EnemyObjID(enemy);

    for (i = 0; i < FINISH_TARGETS; i++) {
        if (ft_work.targets[i].enemy == 0) {
            n = i;
            break;
        }
        if (ft_work.targets[i].timer < min) {
            n = i;
            min = ft_work.targets[i].timer;
        }
    }

    ft_work.targets[n].enemy = id;
    ft_work.targets[n].timer = FINISH_FRAMES;
}

/* Takes an enemy out of ft_work when its time is up, when it is gone, or when it no longer lies on the floor. */
// XBOX 0x00045ad0
static void finish_targets_update(void)
{
    int i;
    sfObj *enemy;

    for (i = 0; i < FINISH_TARGETS; i++) {
        if (ft_work.targets[i].timer-- <= 0) {
            ft_work.targets[i].enemy = 0;
            ft_work.targets[i].timer = 0;
        }
        enemy = EnemyControlSearchObjID(ft_work.targets[i].enemy);
        if (!enemy) ft_work.targets[i].enemy = 0;
        if (enemy && EnemyObjIsExistence(enemy) && EnemyObjCondition(enemy) != ENEMY_CONDITION_DYING) ft_work.targets[i].enemy = 0;
    }
}

/* ---------------------------------------------------------------- the curse */

/* Returns the value that her curse goes to by itself, 0 to 0.95: how she has been treated since she came into the game. 0 as long as Henry has not
   yet changed the scene ten times. */
// XBOX 0x00045b40 PC 0x0043e790
static float CalcCurseBaseValue(void)
{
    EileenSaveData *eil_save = EileenSaveDataGet();
    int room_count = eil_save->scene_change_count;
    int with_henry_count = eil_save->scene_change_with_eileen_count;
    int with_enemy_left_value = eil_save->left_with_enemy_count;
    int without_henry_count, n;
    float base, a, bonus, result;

    if (room_count < 10) return 0.0f;

    /* the share of the scenes in which she was neither with Henry nor coming after him. While he has left her with enemies, each scene he leaves
       counts one or two more (EilBattleSceneLeftEnemyCheck) */
    without_henry_count = room_count - with_henry_count;
    a = itof(room_count);
    base = itof(without_henry_count);
    base += itof(with_enemy_left_value);
    base /= a;

    /* up to 0.1 less if she was within 4 m of him for more than half of the time */
    a = itof(eil_save->with_henry_eileen_play_time) / itof(eil_save->eileen_play_time) - 0.5f;
    a = sgMathClampF(a, 0.0f, 1.0f);
    a *= 0.2f;
    base -= a;

    /* how often she fell: the first time costs nothing, and not to have fallen at all counts 0.05 for her; up to 0.45 */
    n = eil_save->down_count;
    n = sgMathClampI(n, 0, 10);
    bonus = itof(n) * 0.05f - 0.05f;
    base += bonus;

    /* the life she has lost: 0.2 from 667 on; and Henry's hits: 0.5 from 25 on */
    a = eil_save->total_damage * 0.0003f;
    a = sgMathClampF(a, 0.0f, 0.2f);
    base += a;
    a = itof(eil_save->henry_atk_count) * 0.02f;
    a = sgMathClampF(a, 0.0f, 0.5f);
    base += a;

    /* the first 0.2 of all this are forgiven */
    result = sgMathClampF(base - 0.2f, 0.0f, 0.8f);
    result = sgMathClampF(result / 0.8f, 0.0f, 0.95f);
    return result;
}

static EilCursedLevel CursedLevel(float cursed_ratio)
{
    if (cursed_ratio >= 0.7f) return EIL_CURSED_SERIOUS;
    if (cursed_ratio >= 0.5f) return EIL_CURSED_MIDDLE;
    if (cursed_ratio >= 0.25f) return EIL_CURSED_SLIGHT;
    return EIL_CURSED_NONE;
}

/* These two return EIL_CURSED_...: the first how cursed she looks, the second for the time when she is not in the scene. */
// XBOX 0x00045d90 PC 0x0043e930
EilCursedLevel EilStatusCursedLevel(EileenWork *eil)
{
    return CursedLevel(eil->curse_value_current);
}

// XBOX 0x00045dd0 PC 0x0043e980
EilCursedLevel EilStatusCursedLevelSaved(void)
{
    return CursedLevel(EileenSaveDataGet()->cursed_ratio);
}

/* More curse, by curse_pow. */
// XBOX 0x00045e10 PC 0x0043e9d0
void EilBattleAdvanceCurse(EileenWork *eil, float curse_pow)
{
    float cv = eil->curse_value;

    cv += curse_pow;
    eil->curse_value = sgMathClampF(cv, 0.0f, 1.0f);
}

/* Less curse, by recover_pow; once it is below the base, only by half of that. */
// PC 0x0043ea10. The Xbox program has it only inside its callers.
static void EilBattleRecoverCurse(EileenWork *eil, float recover_pow)
{
    float cv = eil->curse_value;

    if (cv < eil->curse_value_base) recover_pow *= 0.5f;
    cv -= recover_pow;
    eil->curse_value = sgMathClampF(cv, 0.0f, 1.0f);
}

/* ---------------------------------------------------------------- her life */

/* Returns EIL_DAMAGED_...: how much of her life is left. */
// XBOX 0x00045e70 PC 0x0043ea60
EilDamagedLevel EilStatusDamagedLevel(EileenWork *eil)
{
    float life = *eil->life, life_max = *eil->life_max;
    float rate;

    if (life_max <= 0.0f) return EIL_DAMAGED_SERIOUS;
    rate = life / life_max;
    if (rate >= 0.99f) return EIL_DAMAGED_NONE;
    if (rate >= 0.5f) return EIL_DAMAGED_SLIGHT;
    if (rate >= 0.25f) return EIL_DAMAGED_MIDDLE;
    return EIL_DAMAGED_SERIOUS;
}

/* These two change her life from outside, when a scene begins (EileenSceneStart): less if Henry left her with enemies, else a little more. They leave
   her at least half a point; but below 1 a scene with her begins with her on the floor (EileenConstruct). */
// XBOX 0x00045ec0 PC 0x0043ead0
void EileenBattleSetDamageForce(float attack_pow)
{
    float eil_life = playerw[1].life;

    eil_life -= attack_pow;
    playerw[1].life = sgMathClampF(eil_life, 0.5f, playerw[1].life_max);
}

// XBOX 0x00045f20 PC 0x0043eb20
void EileenBattleSetRecoverForce(float recover_pow)
{
    float eil_life = playerw[1].life;

    eil_life += recover_pow;
    playerw[1].life = sgMathClampF(eil_life, 0.5f, playerw[1].life_max);
}

/* Her life can fall to a tenth of life_max below 0; then she lies on the floor for longer. */
// XBOX 0x00045f80 PC 0x0043eb70
static void EilBattleInflictDamage(EileenWork *eil, float attack_pow)
{
    float eil_life = *eil->life - attack_pow;

    *eil->life = sgMathClampF(eil_life, -*eil->life_max * 0.1f, *eil->life_max);
    eil->total_damage += attack_pow;
}

// XBOX 0x00045ff0 PC 0x0043ebd0
void EilBattleRecoverLife(EileenWork *eil, float recover_pow)
{
    float eil_life = *eil->life;

    eil_life += recover_pow;
    *eil->life = sgMathClampF(eil_life, -*eil->life_max * 0.1f, *eil->life_max);
}

/* She is put into a scene. The base is calculated only here. */
// XBOX 0x00046050 PC 0x0043ec20
void EileenBattleInit(EileenWork *eil)
{
    eil->curse_value_base = CalcCurseBaseValue();
    eil->curse_value_current = eil->curse_value;
}

/* ---------------------------------------------------------------- what touches and hurts her */

/* Looks at everything that touches her in this frame. hit_status becomes the one with the highest EIL_HIT_... number: so Henry's body goes before an
   enemy's attack. The attack still hurts her then (recieve_attack), but she moves as if only pushed. camera_overlap: the camera is inside her. */
// XBOX 0x00046070 PC 0x0043ec40
void EileenCldCheck(EileenWork *eil)
{
    sfCldObject *cld_object;
    sfCldPart *hit_part;
    int n_hits, i, hit_kind, status;
    sfObj *hit_enemy;
    PlayerExtInfo *henry = &player_ext_info[0];

    eil->hit_status = EIL_HIT_NONE;
    eil->recieve_attack = 0;
    eil->camera_overlap = 0;
    if (eil->body_hit_timer > 0) eil->body_hit_timer--;
    else eil->body_hit_enemy = 0;

    cld_object = eil->cld_object;
    sfCldObjectUpdate(cld_object);
    if (!sfCldTestObject(cld_object)) return;

    status = EIL_HIT_NONE;
    n_hits = sfCldTestResultNParts();
    for (i = 0; i < n_hits; i++) {
        hit_part = sfCldTestResultPart(i);
        if (!hit_part) break;
        hit_kind = sfCldPartKind(hit_part);
        if (hit_kind == CLD_KIND_CAMERA) eil->camera_overlap = 1;
        if (henry->status == PLAYER_STAT_DEAD) continue;

        /* An enemy's body does not count if the enemy lies on the floor, if it is a CELL, or if the same one touched her less than three seconds
           ago. */
        if (hit_kind == CLD_KIND_ENEMY_BODY) {
            sfCldObject *hit_target = sfCldObjectFromPart(hit_part);
            sfObj *enemy;

            if (!hit_target) continue;
            enemy = EnemyClGetObj(hit_target);
            if (!enemy) continue;
            if (EnemyObjCondition(enemy) == ENEMY_CONDITION_DYING) continue;
            if (eil->body_hit_enemy == enemy) continue;
            if (EnemyObjKind(enemy) == ENEMY_KIND_CELL) continue;
            hit_enemy = enemy;
        }

        if (hit_kind == CLD_KIND_PLAYER_BODY) {
            status = EIL_HIT_HENRY_BODY;
        } else if (hit_kind == CLD_KIND_PLAYER_WEAPON) {
            status = EIL_HIT_HENRY_ATTACK;
        } else if (hit_kind & CLD_KIND_ENEMY_BODY) {
            status = EIL_HIT_ENEMY_BODY;
        } else if (hit_kind & CLD_KIND_ENEMY_ATTACK) {
            eil->recieve_attack = BattleHitFromCldPart(hit_part);
            status = EIL_HIT_ENEMY_ATTACK;
        }
        if (eil->hit_status < status) {
            eil->hit_status = status;
            sfCldPartGetCenter(hit_part, eil->hit_origin);
        }
    }

    /* status is now that of the last thing in the list, not the one in hit_status: if anything else that counts comes after the enemy's body, the
       enemy is not remembered, and may touch her again in the next frame */
    if (status == EIL_HIT_ENEMY_BODY) {
        eil->body_hit_enemy = hit_enemy;
        eil->body_hit_timer = 90;
    }
}

/* Returns 1 if she has given this enemy its last attacks (ft_work). */
static __inline int finish_target_is(u32 id)
{
    int i;

    for (i = 0; i < FINISH_TARGETS; i++) {
        if (ft_work.targets[i].enemy == id) return 1;
    }
    return 0;
}

/* What the curse does by itself, in a second (30 frames): above its base - 0.0015; when she is badly hurt - 0.0003 instead, also below the
   base (there half of that); with the gun in her hand + 0.006, unless the game is played with all weapons (MC_GAME_ALL_WEAPONS); below the
   base up to + 0.0045. curse_value_current follows curse_value by at most 0.025 a frame.
   The name is ours: in the PC version this is part of EilBattleHitProcess. */
// XBOX 0x00046da0
static void curse_proceed(EileenWork *eil)
{
    if (EilStatusDamagedLevel(eil) >= EIL_DAMAGED_SERIOUS) EilBattleRecoverCurse(eil, 0.00001f);
    else if (eil->curse_value > eil->curse_value_base) EilBattleRecoverCurse(eil, 0.00005f);
    if (eil->weapon_type == EIL_ARMS_GUN) {
        if (McGetGameMode() != MC_GAME_ALL_WEAPONS) EilBattleAdvanceCurse(eil, 0.0002f);
    }
    eil->curse_value += sgMathClampF(eil->curse_value_base - eil->curse_value, 0.0f, 0.00015f);
    eil->curse_value_current += sgMathClampF(eil->curse_value - eil->curse_value_current, -0.025f, 0.025f);
}

/* One frame of her life and her curse, and the damage of the attack that EileenCldCheck found. */
// XBOX 0x00046fa0 PC 0x0043fab0
void EilBattleHitProcess(EileenWork *eil)
{
    BattleHit *b_hit;
    float c_damage, recover;
    int hit_id;
    BattleAttackKind at_kind;
    sgVec4 center;

    /* by itself + 0.075 in a second */
    EilBattleRecoverLife(eil, 0.0025f);
    curse_proceed(eil);

    /* The curse of ghosts and other spots (player_battle_curse.c) hurts her as it hurts Henry, unless she has a fit herself.
       BUG (original): center has no value yet, EilGetPos fills it in only below. So the curse is measured at whatever place the stack happens to
       hold, not where she stands. */
    eil->curse_suffer = 0;
    if (!eil->curse_on_henry) {
        c_damage = PlayerCurseGetDamageByPos(center);
        if (c_damage != 0.0f) {
            EilBattleInflictDamage(eil, c_damage);
            EilBattleAdvanceCurse(eil, c_damage * 0.01f);
            eil->curse_suffer = 1;
        }
    }

    /* In a fit (EilInsane sets curse_on_henry in every frame of it) she is such a spot for Henry: within 4 m, up to 2.5 life in a second. A spot is
       damaged by candles and by the medallion, and that takes the curse from her. Without a fit only the candles do it. */
    EilGetPos(eil, center);
    center[1] -= METER(0.5f);
    if (eil->curse_value_current != 0.0f) {
        if (eil->curse_on_henry) {
            recover = PlayerCurseSetDamageSpot(center, METER(4.0f), eil->curse_value_current * 2.5f);
            eil->curse_on_henry = 0;
        } else {
            recover = PlayerCurseGetHolyByPos(center);
        }
        EilBattleRecoverCurse(eil, recover * 0.01f);
    }
    finish_targets_update();

    /* An attack: it hurts her once (each has its number), and for 15 frames after it no other attack does. Not while she is invincible: when she lies
       on the floor and when Henry is dead. */
    if (eil->attack_hit_timer > 0) {
        eil->attack_hit_timer--;
        eil->recieve_attack = 0;
        return;
    }
    if (eil->invincible) return;
    b_hit = eil->recieve_attack;
    if (!b_hit) return;
    hit_id = BattleHitGetID(b_hit);
    if (eil->recieve_attack_id == hit_id) {
        eil->recieve_attack = 0;
        return;
    }

    BattleHitSetResult(b_hit, GB_HIT_RES_EILEEN_HIT);
    eil->recieve_attack = b_hit;
    eil->recieve_attack_id = hit_id;
    eil->attack_hit_timer = 15;
    if (*eil->life <= 0.0f) return;

    c_damage = BattleHitGetDamage(b_hit);
    EilBattleInflictDamage(eil, c_damage);
    at_kind = BattleHitGetKind(b_hit);
    if (BattleAttackStrength(at_kind) == BATTLE_STRENGTH_CHARGED) eil->damage_is_large = 1;
    else eil->damage_is_large = 0;
}

/* ---------------------------------------------------------------- which enemy, and how */

/* Returns 1 if she can fight this enemy: it is alive, can be seen, and is not in ft_work. A ghost or Walter (KILLER) that lies on the floor is left
   alone. */
// XBOX 0x00046220 PC 0x0043edf0
static int TargetIsValid(sfObj *enemy)
{
    EnemyCondition target_condition;
    EnemyKind enemy_kind;

    if (!enemy) return 0;
    if (!EnemyObjIsExistence(enemy)) return 0;
    if (EnemyIsDead(enemy)) return 0;
    if (finish_target_is(EnemyObjID(enemy))) return 0;
    target_condition = EnemyObjCondition(enemy);
    if (target_condition == ENEMY_CONDITION_DEAD || target_condition == ENEMY_CONDITION_NOENTRY || target_condition == ENEMY_CONDITION_HIDDEN
        || target_condition == ENEMY_CONDITION_ERASE || target_condition == ENEMY_CONDITION_SPECIAL) return 0;
    enemy_kind = EnemyObjKind(enemy);
    if (EnemyIsGhost(enemy_kind) || enemy_kind == ENEMY_KIND_KILLER) {
        if (target_condition == ENEMY_CONDITION_DYING) return 0;
    }
    return 1;
}

/* Returns 1 for the kinds she takes no notice of. */
static int CheckIgnore(sfObj *enemy)
{
    EnemyKind enemy_kind = EnemyObjKind(enemy);

    if (enemy_kind == ENEMY_KIND_CELL) return 1;
    if (enemy_kind == ENEMY_KIND_MM) return 1;
    if (enemy_kind == ENEMY_KIND_HIL) return 1;
    return 0;
}

/* Finds the nearest enemy within 6 m that no wall hides from her and describes it in bw. One that holds somebody counts as four times as near.
   Returns 0 if there is none; then bw must not be used. */
// XBOX 0x000462c0 PC 0x0043ee90
static sfObj *EilCheckNearEnemy(EileenWork *eil, EilBattleTarget *bw)
{
    sfCldObject cld_obj;
    sfCldPart *cld_part;
    sgSphere *ball;
    sgVec4 v, target_center;
    int n_hits, i;
    float to_target, r;
    sfObj *target_candidate = 0;
    sfCldObject *hit_target;
    sfObj *enemy;

    sfCldObjectConstruct(&cld_obj);
    sfCldObjectSetNParts(&cld_obj, 1);
    cld_part = sfCldObjectPart(&cld_obj, 0);
    if (!cld_part) return 0;

    sfCldPartSetType(cld_part, SF_CLD_TYPE_SPHERE);
    ball = sfCldPartSphere(cld_part);
    sgVectorCopy(ball->center, eil->local_pos);
    ball->center[1] -= METER(1.0f);
    ball->radius = METER(6.0f);
    sfCldObjectUpdate(&cld_obj);
    sfCldTestObjectByKindAND(&cld_obj, CLD_KIND_ENEMY_BODY);
    n_hits = sfCldTestResultNObjects();
    if (n_hits == 0) {
        sfCldObjectDestruct(&cld_obj);
        return 0;
    }

    to_target = METER(9.0f);
    for (i = 0; i < n_hits; i++) {
        /* its middle at most half a meter below her feet and 2.5 m above them */
        hit_target = sfCldTestResultObject(i);
        sgVectorCopy(target_center, hit_target->tree_object.bounding_ball.center);
        if (target_center[1] > eil->local_pos[1] + METER(0.5f)) continue;
        if (target_center[1] < eil->local_pos[1] - METER(2.5f)) continue;

        enemy = EnemyClGetObj(hit_target);
        if (!enemy) continue;
        if (CheckIgnore(enemy)) continue;
        if (!TargetIsValid(enemy)) continue;

        /* is there a wall between her and a point 0.2 m before its middle? In the spiral world walls do not count */
        if (eil->stage_no != GAME_STAGE_SPIRAL) {
            sgVector3Sub(v, target_center, ball->center);
            sgVector3Normalize(v, v);
            sgVector3Scale(v, v, METER(0.2f));
            sgVector3Sub(v, target_center, v);
            if (EilCheckHurdle(eil, v)) continue;
        }

        sgVector3Sub(v, target_center, ball->center);
        r = sgVector3Length(v);
        if (EnemyObjCondition(enemy) == ENEMY_CONDITION_SEIZE) r *= 0.25f;
        if (r < to_target) {
            target_candidate = enemy;
            sgVectorCopy(bw->target_pos, target_center);
            sgVector3Normalize(bw->target_dir, v);
            to_target = r;
        }
    }

    sfCldObjectDestruct(&cld_obj);
    bw->target = target_candidate;
    bw->to_target = to_target;
    return target_candidate;
}

/* Returns 1 if somebody stands right before her: in a box from 0.25 to 0.65 m before her and 0.4 m wide. With EIL_BOX_LARGE as
   w_size it is 1.2 m wide, as z_size it goes up to 1.25 m before her. check_target: EIL_CHECK_..., never BOTH. z_size is always EIL_BOX_SMALL. */
// XBOX 0x00046530 PC 0x0043f160
int EilBattleNearFrontCheck(EileenWork *eil, int check_target, int w_size, int z_size)
{
    sfCldObject cld_obj;
    sfCldPart *cld_part;
    int kind, n_hits, i;
    sgOBB *obb;
    float w, z, z_offset;
    sfCldObject *hit_target;
    sfObj *enemy;

    sfCldObjectConstruct(&cld_obj);
    sfCldObjectSetNParts(&cld_obj, 1);
    cld_part = sfCldObjectPart(&cld_obj, 0);
    if (!cld_part) {
        sfCldObjectDestruct(&cld_obj);
        return 0;
    }
    sfCldPartSetType(cld_part, SF_CLD_TYPE_OBB);
    obb = &cld_part->local_hit.obb;
    sgMatrixCopy(obb->mat, sg_matrix_unit);
    if (w_size == EIL_BOX_SMALL) w = METER(0.2f);
    else w = METER(0.6f);
    if (z_size == EIL_BOX_SMALL) {
        z = METER(0.2f);
        z_offset = z + METER(0.25f);
    } else {
        z = METER(0.5f);
        z_offset = z + METER(0.25f);
    }
    obb->mat[3][1] = -METER(1.0f);
    obb->mat[3][2] = z_offset;
    obb->half_w[0] = w;
    obb->half_w[1] = METER(0.5f);
    obb->half_w[2] = z;
    cld_part->parent = &eil->chara->root;
    sfCldObjectUpdate(&cld_obj);

    if (check_target == EIL_CHECK_ENEMY) kind = CLD_KIND_ENEMY_BODY;
    else if (check_target == EIL_CHECK_HENRY) kind = CLD_KIND_PLAYER_BODY;
    else kind = CLD_KIND_ENEMY_BODY | CLD_KIND_PLAYER_BODY;
    sfCldTestObjectByKindAND(&cld_obj, kind);
    sfCldObjectDestruct(&cld_obj);
    n_hits = sfCldTestResultNObjects();
    if (n_hits == 0) return 0;

    for (i = 0; i < n_hits; i++) {
        hit_target = sfCldTestResultObject(i);
        if (sfCldPartKind(sfCldObjectPart(hit_target, 0)) == CLD_KIND_PLAYER_BODY) return 1;
        enemy = EnemyClGetObj(hit_target);
        if (!enemy) continue;
        if (CheckIgnore(enemy)) continue;
        return 1;
    }
    return 0;
}

/* The same along a line, half a meter above the floor: 4 m, or 10 m with EIL_BOX_LARGE. Called only before she shoots, for Henry and 10 m: he must not
   stand in the line of fire. */
// XBOX 0x000466c0 PC 0x0043f310
int EilBattleStraightFrontCheck(EileenWork *eil, int check_target, int z_size)
{
    sfCldObject cld_obj;
    sfCldPart *cld_part;
    sgVec4 v;
    int kind, n_hits, i;
    sgLine *line;
    float z;
    sfCldObject *hit_target;
    sfObj *enemy;

    sfCldObjectConstruct(&cld_obj);
    sfCldObjectSetNParts(&cld_obj, 1);
    cld_part = sfCldObjectPart(&cld_obj, 0);
    if (!cld_part) {
        sfCldObjectDestruct(&cld_obj);
        return 0;
    }
    sfCldPartSetType(cld_part, SF_CLD_TYPE_LINE);
    line = &cld_part->world_hit.line;
    sgVectorCopy(line->start, eil->local_pos);
    line->start[1] -= METER(0.5f);
    sgVectorCopy(v, eil->body_dir);
    v[1] = 0.0f;
    sgVector3Normalize(v, v);
    if (z_size == EIL_BOX_SMALL) z = METER(4.0f);
    else z = METER(10.0f);
    sgVector3Scale(v, v, z);
    sgVector3Add(line->end, line->start, v);
    sfCldObjectUpdate(&cld_obj);

    if (check_target == EIL_CHECK_ENEMY) kind = CLD_KIND_ENEMY_BODY;
    else if (check_target == EIL_CHECK_HENRY) kind = CLD_KIND_PLAYER_BODY;
    else kind = CLD_KIND_ENEMY_BODY | CLD_KIND_PLAYER_BODY;
    sfCldTestObjectByKindAND(&cld_obj, kind);
    sfCldObjectDestruct(&cld_obj);
    n_hits = sfCldTestResultNObjects();
    if (n_hits == 0) return 0;

    for (i = 0; i < n_hits; i++) {
        hit_target = sfCldTestResultObject(i);
        if (sfCldPartKind(sfCldObjectPart(hit_target, 0)) == CLD_KIND_PLAYER_BODY) return 1;
        enemy = EnemyClGetObj(hit_target);
        if (!enemy) continue;
        if (CheckIgnore(enemy)) continue;
        return 1;
    }
    return 0;
}

/* She stays with the enemy of the last frame, unless the new one is more than 1 m nearer. The old one must be within 5.4 m and not behind a wall. */
// XBOX 0x00046860 PC 0x0043f500
static void SelectTarget(EileenWork *eil, sfObj *last_target, EilBattleTarget *bw)
{
    float to_last;
    sgVec4 eil_pos, target_center, v;

    if (!last_target) return;
    if (!TargetIsValid(last_target)) return;
    if (bw->target == last_target) return;
    EilGetPos(eil, eil_pos);
    eil_pos[1] -= METER(1.0f);
    EnemyObjGetCharaCenterPos(last_target, target_center);
    sgVector3Sub(v, target_center, eil_pos);
    to_last = sgVector3Length(v);
    if (to_last > METER(5.4f)) return;
    if (EilCheckHurdle(eil, target_center)) return;
    if (to_last - METER(1.0f) > bw->to_target) return;

    bw->target = last_target;
    sgVectorCopy(bw->target_pos, target_center);
    sgVector3Normalize(bw->target_dir, v);
    bw->to_target = to_last;
}

/* Returns 1 if she may use the special attack, three in a row: she is not badly hurt nor much cursed, the enemy stands right before her, and even
   then only one time in eight. */
// XBOX 0x00046940 PC 0x0043f600
static int SpecialOK(EileenWork *eil)
{
    float angle;

    if (EilStatusDamagedLevel(eil) >= EIL_DAMAGED_SERIOUS) return 0;
    if (EilStatusCursedLevel(eil) >= EIL_CURSED_MIDDLE) return 0;
    angle = sgMathAbsF(eil->battle_target_angle_y);
    if (angle > RAD(5.0f)) return 0;
    if ((sgMathRandI() >> 8 & 7) == 0) return 1;
    return 0;
}

/* how high the enemy is; with 1 more it is EIL_ATTACK_NORMAL, ..._MIDDLE or ..._LOWER */
#define LEVEL_HIGH              0               /* above 1.25 m */
#define LEVEL_MIDDLE            1
#define LEVEL_LOW               2               /* below half a meter */

/* Returns which attack suits this enemy, EIL_ATTACK_...: by its kind and by how high its middle is. The gun makes no difference between them.
   An enemy on the floor gets the last attacks, but not with the club: with it she then has no attack at all. */
// XBOX 0x000469c0 PC 0x0043f660
static int TakeAttackMethod(EileenWork *eil, sfObj *enemy, float *target_pos)
{
    EnemyKind enemy_kind;
    EnemyCondition target_condition;
    float h;
    int level = LEVEL_MIDDLE, atk_method;

    if (!enemy) return EIL_ATTACK_NONE;
    enemy_kind = EnemyObjKind(enemy);
    if (enemy_kind == ENEMY_KIND_TWINS || enemy_kind == ENEMY_KIND_NURSE) eil->target_is_large = 1;
    else eil->target_is_large = 0;
    target_condition = EnemyObjCondition(enemy);
    if (target_condition == ENEMY_CONDITION_DYING) return eil->weapon_type == EIL_ARMS_CLUB ? EIL_ATTACK_NONE : EIL_ATTACK_FINISH;

    h = target_pos[1] - (eil->local_pos[1] - METER(1.0f));
    if (h < -METER(0.25f)) level = LEVEL_HIGH;
    if (h > METER(0.5f)) level = LEVEL_LOW;

    switch (enemy_kind) {
    case ENEMY_KIND_BUZZ:
        if (level <= LEVEL_HIGH) atk_method = EIL_ATTACK_NORMAL;
        else atk_method = EIL_ATTACK_MIDDLE;
        break;
    case ENEMY_KIND_WALLMAN:
        if (level <= LEVEL_MIDDLE) atk_method = EIL_ATTACK_NORMAL;
        else atk_method = EIL_ATTACK_MIDDLE;
        break;
    case ENEMY_KIND_WHEEL:
        atk_method = EIL_ATTACK_MIDDLE;
        break;
    case ENEMY_KIND_JINMEN:
        atk_method = level + 1;
        if (level == LEVEL_MIDDLE) {
            if (SpecialOK(eil)) atk_method = EIL_ATTACK_SPECIAL;
        }
        break;
    case ENEMY_KIND_TWINS:
        if (level <= LEVEL_MIDDLE) atk_method = EIL_ATTACK_NORMAL;
        else atk_method = EIL_ATTACK_MIDDLE;
        if (level == LEVEL_MIDDLE) {
            if (SpecialOK(eil)) atk_method = EIL_ATTACK_SPECIAL;
        }
        break;
    case ENEMY_KIND_HYENA:
        if (level <= LEVEL_HIGH) atk_method = EIL_ATTACK_MIDDLE;
        else atk_method = EIL_ATTACK_LOWER;
        break;
    default:
        atk_method = level + 1;
        if (level == LEVEL_MIDDLE) {
            if (SpecialOK(eil)) atk_method = EIL_ATTACK_SPECIAL;
        }
        break;
    }
    return atk_method;
}

/* Chooses the enemy for this frame and fills in battle_target and what belongs to it. battle_target 0: there is none; the other fields then keep
   their old values. */
// XBOX 0x00046b00 PC 0x0043f790
void EilBattleEnemyAnalize(EileenWork *eil)
{
    sfObj *enemy, *last_target;
    EilBattleTarget battle_work;
    EilBattleTarget *bw = &battle_work;
    sgVec4 v;

    last_target = eil->battle_target;
    eil->battle_target = 0;
    enemy = EilCheckNearEnemy(eil, bw);
    if (!enemy) return;
    SelectTarget(eil, last_target, bw);
    enemy = bw->target;
    if (!enemy) return;

    eil->battle_target = enemy;
    sgVectorCopy(eil->battle_target_position, bw->target_pos);
    sgVectorCopy(eil->battle_target_direction, bw->target_dir);
    sgVectorCopy(eil->battle_target_center, bw->target_pos);
    sgVector3Sub(v, bw->target_pos, eil->local_pos);
    v[1] = 0.0f;
    eil->to_battle_target = sgVector3Length(v);
    eil->battle_target_angle_y = AngleZXFromVertices(eil->body_dir, bw->target_dir);
    if (EnemyObjCondition(enemy) == ENEMY_CONDITION_SEIZE) eil->battle_target_is_seizing = 1;
    else eil->battle_target_is_seizing = 0;
    eil->attack_method_suggest = TakeAttackMethod(eil, enemy, bw->target_pos);
}

/* Returns how dangerous the enemies in the scene are: EIL_DANGER_NONE if there are none that count (MUSH do not), ..._GREAT from one full point on,
   else ..._SOME. A full point takes, for example, two TWINS, nurses, JINMEN or ghosts, three dogs (HYENA), five BUZZ, ten WHEELs or twenty Wall Men.
   When Henry leaves her there, she pays for it in life (EileenSceneStart) and in curse (CalcCurseBaseValue). Other callers only ask whether there is
   an enemy at all. eil is not used. */
// XBOX 0x00046c00 PC 0x0043f8e0
int EilBattleSceneLeftEnemyCheck(EileenWork *eil)
{
    float point = 0.0f;
    sfObj *enemy;
    EnemyKind enemy_kind;

    for (enemy = EnemyControlSearchObj(0); enemy; enemy = EnemyControlSearchObj(enemy)) {
        if (CheckIgnore(enemy)) continue;
        if (!TargetIsValid(enemy)) continue;
        enemy_kind = EnemyObjKind(enemy);
        if (EnemyIsGhost(enemy_kind)) enemy_kind = ENEMY_KIND_MULTI;
        switch (enemy_kind) {
        case ENEMY_KIND_BUZZ:    point += 0.201f; break;
        case ENEMY_KIND_WALLMAN: point += 0.0501f; break;
        case ENEMY_KIND_WHEEL:   point += 0.101f; break;
        case ENEMY_KIND_JINMEN:  point += 0.501f; break;
        case ENEMY_KIND_TWINS:   point += 0.501f; break;
        case ENEMY_KIND_HYENA:   point += 0.334f; break;
        case ENEMY_KIND_MULTI:   point += 0.501f; break;        /* any ghost */
        case ENEMY_KIND_NURSE:   point += 0.501f; break;
        case ENEMY_KIND_KILLER:  point += 0.801f; break;
        }
    }

    if (point == 0.0f) return EIL_DANGER_NONE;
    if (point < 1.0f) return EIL_DANGER_SOME;
    return EIL_DANGER_GREAT;
}

/* the distance to the enemy that suits the weapon in her hand (attack_ranges in eil_weapon.c) */
// XBOX 0x00046d70 PC 0x0043fa30
float EilBattleAttackRange(EileenWork *eil)
{
    return EilArmsRange(eil->weapon_type);
}

/* She begins the last attacks on an enemy that lies on the floor. */
// XBOX 0x00046d90 PC 0x0043fa50
void EilBattleFinishReport(EileenWork *eil) { finish_target_entry(eil->battle_target); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
