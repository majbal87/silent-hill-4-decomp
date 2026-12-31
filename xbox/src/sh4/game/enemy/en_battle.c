/* sh4/game/enemy/en_battle.c: how enemies are hurt, their health, and their own attacks.
   An attack (BattleHit) hangs on a collision object. Once per frame, after the enemies have run, EnemyBattleExecute looks which attacks touch an
   enemy and writes each down as an EnemyBattleDamageData. Nothing is taken from the health here: in the next frame the enemy's own code asks
   (EnemyBattleDamageCheck, EnemyBattleDamageSynthesize), calls EnemyBattleReduceHP and decides how it staggers or falls.
   What the enemies' attacks do to Henry is in player_battle_hit.c, what they do to Eileen in eil_battle.c. */
#include "enemy.h"
#include "game_effect.h"
#include "player_battle.h"

static EnemyBattleWork en_battle_work;

// XBOX 0x00055100 PC 0x0044f380
void EnemyBattleWorkInit(void)
{
    sfAllocateListConstruct(&en_battle_work.damage_data, sizeof(EnemyBattleDamageData));
    sfAllocateListConstruct(&en_battle_work.damage_data_ex, sizeof(EnemyBattleDamageData));
    sfAllocateListConstruct(&en_battle_work.attack_cld, sizeof(EnemyBattleAttack));
}

// XBOX 0x00055130 PC 0x0044f3b0
void EnemyBattleWorkAllDestruct(void)
{
    EnemyBattleAttack *pba;

    sfAllocateListAllDestruct(&en_battle_work.damage_data);
    sfAllocateListAllDestruct(&en_battle_work.damage_data_ex);
    pba = sfAllocateListTop(&en_battle_work.attack_cld);
    while (pba) {
        sfCldObjectDestruct(&pba->cld_obj);
        pba = sfAllocateListNext(&en_battle_work.attack_cld, pba);
    }
    sfAllocateListAllDestruct(&en_battle_work.attack_cld);
}

/* ---------------------------------------------------------------- who has been hit */

/* Writes down the attacks that the last collision test found on obj, each once per frame, and lets obj bleed. An attack does nothing if
   - this enemy cannot be hurt by its kind (EnemyBattleCheckWeakPoint),
   - it is the one that hurt the enemy last: one strike hurts once, unless it is of a kind that goes on (BattleAttackIsContinuiously),
   - it is a finishing attack and the enemy is not DYING,
   - it comes from another enemy, except Walter (KILLER), whose attacks do twice their damage to enemies. */
// XBOX 0x00055190 PC 0x0044f410
static void regist_damage(sfObj *obj)
{
    EnemyBattleDamageData *pbd;
    EnemyBattleData *tbd;
    sfAllocateList *blist = &en_battle_work.damage_data;
    sfCldObject *po, *cld;
    BattleHit *bh;
    BattleAttackKind kind;
    BattleDamageType dtype;
    EnemyKind ekind;
    sgVec4 tpos, dir, hpos;
    int i, n, id;
    float d, damage;

    po = EnemyClGetCldObj(obj);
    tbd = EnemyObjBattleData(obj);
    if (!po || !tbd) return;
    n = sfCldTestResultNObjects();
    for (i = 0; i < n; i++) {
        cld = sfCldTestResultObject(i);
        bh = BattleHitFromCldObject(cld);
        if (bh && BattleHitGetOrigin(bh) != obj) {
            pbd = sfAllocateListTop(blist);         /* written down already, for another part of obj? */
            while (pbd) {
                if (pbd->damage_obj == obj && pbd->battle_hit == bh) {
                    bh = 0;
                    break;
                }
                pbd = sfAllocateListNext(blist, pbd);
            }
            if (bh) {
                ekind = EnemyObjKind(obj);
                kind = BattleHitGetKind(bh);
                dtype = BattleDamageTypeGet(kind);
                damage = BattleHitGetDamage(bh);
                d = EnemyBattleCheckWeakPoint(ekind, BattleAttackAttributeGet(kind));
                damage *= d;
                /* at random: 83 to 100% of it for a weak point, otherwise 85 to 115% */
                if (d > 1.0f) damage *= 0.8333333f + 0.16666666f * sgMathRandF();
                else if (d > 0.0f) damage *= 0.85f + 0.3f * sgMathRandF();
                else damage = 0.0f;

                id = BattleHitGetID(bh);
                if (id == tbd->last_damage_id && !BattleAttackIsContinuiously(kind)) {
                    damage = 0.0f;
                } else if (BattleAttackIsFinish(kind) && !EnemyIsDying(obj)) {
                    damage = 0.0f;
                } else {
                    switch (kind) {                 /* enemies do not hurt each other; Walter does */
                    case BAK_MUSH_DEATH: case BAK_BUZZ_BLOODSUCK: case BAK_BUZZ_PECK: case BAK_BUZZ_DIVE: case BAK_KABE_STRIKE:
                    case BAK_KABE_BRINGDOWN: case BAK_KABE_SIDEBLOW: case BAK_KABE_HEADBUTT: case BAK_WHEEL_DASH: case BAK_JIN_SCRATCH:
                    case BAK_JIN_STRIKE: case BAK_JIN_STAB: case BAK_JIN_BRINGDOWN: case BAK_TWN_STRIKE: case BAK_TWN_JUMP:
                    case BAK_TWN_TURN: case BAK_HIL_WALL: case BAK_HIL_FLOOR: case BAK_HYENA_DASH: case BAK_MULTI_HEADBUTT:
                    case BAK_FLAMES_ATT1: case BAK_FLAMES_ATT2: case BAK_FAT_SING: case BAK_FAT_DASH: case BAK_FAT_DASH2:
                    case BAK_FAT_BOMB: case BAK_SCR_ATT1: case BAK_SCR_ATT2: case BAK_SCR_ATT4: case BAK_GHOSTSTAIN_FLICK:
                        damage = 0.0f;
                        break;
                    case BAK_KILLER_SHOOT: case BAK_KILLER_RAPIDFIRE: case BAK_KILLER_PIPE: case BAK_KILLER_PIPE_ST:
                    case BAK_KILLER_CHAINSAW_STAB: case BAK_KILLER_CHAINSAW_SHAKE: case BAK_KILLER_BLOWOFF:
                        damage *= 2.0f;
                        break;
                    case BAK_PLAYER_SPRAY:
                        if (ekind == ENEMY_KIND_WHEEL) damage = 0.0f;
                        break;
                    }
                }

                if (damage > 0.0f) {
                    BattleHitSetResult(bh, GB_HIT_RES_ENEMY_HIT);
                    pbd = sfAllocateListAllocate(blist);
                    if (pbd) {
                        pbd->battle_hit = bh;
                        pbd->damage_data.damage = damage;
                        pbd->damage_data.shock = BattleHitGetShock(bh);
                        pbd->damage_data.id = BattleHitGetID(bh);
                        pbd->damage_data.kind = kind;
                        pbd->damage_data.type = dtype;

                        /* where, and in which direction: that of the attack, or from its place to where one aims at the enemy */
                        BattleHitGetOriginPoint(bh, hpos);
                        if (!BattleHitGetDirection(bh, dir)) {
                            EnemyObjGetTargetPos(obj, tpos);
                            sgVector3Sub(dir, tpos, hpos);
                        }
                        sgVector3Normalize(dir, dir);
                        sgVectorCopy(pbd->damage_data.dir, dir);
                        d = cld->tree_object.bounding_ball.radius;
                        if (EnemyClGetHitPos(po, tpos, hpos, dir, d)) {
                            sgVectorCopy(pbd->damage_data.pos, tpos);
                        } else {
                            EnemyObjGetTargetPos(obj, tpos);
                            sgVector3Sub(dir, tpos, hpos);
                            sgVector3Normalize(dir, dir);
                            d = po->tree_object.bounding_ball.radius;
                            sgVector3Scale(dir, dir, d);
                            sgVector3Add(pbd->damage_data.pos, tpos, dir);
                        }
                        pbd->damage_obj = obj;
                        tbd->last_damage_id = id;
                        tbd->last_damage_kind = kind;

                        /* the blood: the harder the attack pushes, the more of it */
                        if (EnemyObjFlagCheck(obj, ENEMY_FLAG_BLOOD_ENABLE)) {
                            sgVectorCopy(hpos, pbd->damage_data.pos);
                            sgQuatConjugate(dir, pbd->damage_data.dir);     /* -x, -y, -z: back toward the attacker */
                            d = pbd->damage_data.shock * tbd->splash_size;
                            switch (dtype) {
                            case BDT_REVOLVER:
                            case BDT_PIPE_ST:
                            case BDT_CLUB_ST:
                            case BDT_HATCHET_ST:
                            case BDT_PICK_ST:
                                d *= 0.5f;
                                break;
                            case BDT_BAT_ST:
                            case BDT_STUNGUN:
                                d *= 0.4f;
                                break;
                            case BDT_CHAINSAW:
                            case BDT_CHAINSAW_ST:
                                d += 80.0f * tbd->splash_size;
                                break;
                            default:
                                if (kind == BAK_PLAYER_SPRAY) d = 0.0f;
                                break;
                            }
                            if (d > 0.0f) {
                                HitBloodSplash_SetSplash(hpos, dir, sg_vector_zero, d);
                                if (ekind != ENEMY_KIND_BUZZ) {
                                    d = d * 0.1f + EnemyClMovePartSize(obj);
                                    HitBloodDrop_SetDrop(hpos, dir, sg_vector_zero, d);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

/* Once per frame: who has been hit? The answer, damage_data, holds until the next call. */
// XBOX 0x00055650 PC 0x0044f900
void EnemyBattleExecute(void)
{
    sfObj *obj;
    int i, n;
    sfCldObject *po;
    EnemyBattleDamageData *pbd, *npbd;
    sfAllocateList *blist, *blist2;

    sfAllocateListAllDestruct(&en_battle_work.damage_data);
    obj = EnemyControlSearchObj(0);
    while (obj) {
        po = EnemyClGetCldObj(obj);
        if (po) {
            n = po->n_parts;
            for (i = 0; i < n; i++) {
                if (sfCldPartKind(sfCldObjectPart(po, i)) & CLD_KIND_ENEMY_TARGET) {
                    if (sfCldTestObjectPartByKindAND(po, i, CLD_KIND_PLAYER_WEAPON | CLD_KIND_ENEMY_ATTACK | CLD_KIND_EILEEN_WEAPON)) {
                        regist_damage(obj);
                    }
                }
            }
        }
        obj = EnemyControlSearchObj(obj);
    }

    /* and what was put aside for this frame: always nothing, for no function puts anything into damage_data_ex */
    blist = &en_battle_work.damage_data;
    blist2 = &en_battle_work.damage_data_ex;
    pbd = sfAllocateListTop(blist2);
    while (pbd) {
        npbd = sfAllocateListNext(blist2, pbd);
        sfAllocateListMoveToLast(blist, blist2, pbd);
        pbd = npbd;
    }
    sfAllocateListAllDestruct(blist2);
}

// XBOX 0x00055750 PC 0x0044fa00
void EnemyBattleDataConstruct(sfObj *obj)
{
    EnemyBattleData *pbd = EnemyObjWorkAllocateDirect(obj, sizeof(EnemyBattleData));

    if (!pbd) return;
    sgQzero(pbd, sizeof(EnemyBattleData));
    pbd->splash_size = 12.0f;
    pbd->last_damage_id = -1;
    pbd->last_damage_kind = BAK_NOTHING;
    EnemyObjSetBattleData(obj, pbd);
}

// XBOX 0x000557a0 PC 0x0044fa50
void EnemyBattleDataDestruct(sfObj *obj)
{
    EnemyBattleData *pbd;
    int i;

    if (!obj) return;
    pbd = EnemyObjBattleData(obj);
    if (!pbd) return;
    for (i = 0; i < EN_BATTLE_ATTACK_MAX; i++) {
        if (pbd->attack_cld[i]) {
            sfCldObjectDestruct(&pbd->attack_cld[i]->cld_obj);
            sfAllocateListFree(&en_battle_work.attack_cld, pbd->attack_cld[i]);
        }
    }
    EnemyObjSetBattleData(obj, 0);
}

/* ---------------------------------------------------------------- what the enemy asks: have I been hit? */

// XBOX 0x00056c20 PC 0x00450f30
int EnemyBattleDamageCheck(sfObj *obj)
{
    EnemyBattleDamage *pbd = 0;
    while ((pbd = EnemyBattleDamageCheckObj(obj, pbd)) != 0) {
        if (pbd->damage > 0.0f) return 1;
    }
    return 0;
}

/* ED: for en_eventdrive.c */
// XBOX 0x00056c80 PC 0x00450f90
int EnemyEDBattleDamageCheck(void *obj) { return EnemyBattleDamageCheck(obj); }

/* the next hit on obj after start (0: the first). Returns 0 if there is none */
// XBOX 0x00055800 PC 0x0044fab0
EnemyBattleDamage *EnemyBattleDamageCheckObj(sfObj *obj, EnemyBattleDamage *start)
{
    EnemyBattleDamageData *pbd = sfAllocateListNext(&en_battle_work.damage_data, start);

    while (pbd) {
        if (pbd->damage_obj == obj) return &pbd->damage_data;
        pbd = sfAllocateListNext(&en_battle_work.damage_data, pbd);
    }
    return 0;
}

/* All hits on obj in this frame as one: the damage added up; kind, type, id and place from the one with the most damage; push and direction from all
   that have its id. Returns 0 if there was none. */
// XBOX 0x00055840 PC 0x0044faf0
int EnemyBattleDamageSynthesize(EnemyBattleDamage *pbd, sfObj *obj)
{
    EnemyBattleDamage *tpbd;
    sgVec4 dir, vec;
    float max_damage;
    int r;

    pbd->damage = 0.0f;
    max_damage = 0.0f;
    r = 0;
    tpbd = 0;
    while ((tpbd = EnemyBattleDamageCheckObj(obj, tpbd)) != 0) {
        pbd->damage += tpbd->damage;
        if (tpbd->damage >= max_damage) {
            max_damage = tpbd->damage;
            pbd->kind = tpbd->kind;
            pbd->type = tpbd->type;
            pbd->id = tpbd->id;
            sgVectorCopy(pbd->pos, tpbd->pos);
            r = 1;
        }
    }
    if (!r) return 0;
    sgVectorClear(dir);
    tpbd = 0;
    while ((tpbd = EnemyBattleDamageCheckObj(obj, tpbd)) != 0) {
        if (tpbd->id == pbd->id) {
            sgVector3Scale(vec, tpbd->dir, tpbd->shock);
            sgVector3Add(dir, dir, vec);
        }
    }
    pbd->shock = sgVector3Length(dir);
    if (sgMathIsZeroF(pbd->shock)) sgVectorClear(pbd->dir);
    else sgVector3Scale(pbd->dir, dir, 1.0f / pbd->shock);
    return 1;
}

// XBOX 0x00056c90 PC 0x00450fa0
void EnemyEDBattleDamageReduceHP(void *obj)
{
    EnemyBattleDamage bd;

    EnemyBattleDamageSynthesize(&bd, obj);
    EnemyBattleReduceHP(obj, bd.damage);
    EnemyBattleHitSoundCall(obj, bd.kind);
}

/* the hit is heard, but takes no health ("refrect": reflect) */
// XBOX 0x00056d60 PC 0x00451020
void EnemyEDBattleDamageRefrect(void *obj, int param)
{
    EnemyBattleDamage bd;

    EnemyBattleDamageSynthesize(&bd, obj);
    EnemyBattleHitSoundCall(obj, bd.kind);
}

/* ---------------------------------------------------------------- hit points and endurance (how much it takes to knock it down) */

// XBOX 0x000559d0 PC 0x0044fca0
void EnemyBattleSetHP(sfObj *obj, float hp, float endurance)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    pbd->hp = pbd->hp_max = hp;
    pbd->hp_rate = 100.0f;
    pbd->endurance = pbd->endurance_max = endurance;
}

// XBOX 0x00055a10 PC 0x0044fcd0
void EnemyBattleResetHP(sfObj *obj, float hp)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    hp = sgMathMinF(hp, pbd->hp_max);
    pbd->hp = hp;
    pbd->hp_rate = hp / pbd->hp_max * 100.0f;
    pbd->endurance = sgMathMinF(pbd->endurance_max, hp);
}

// XBOX 0x00055aa0 PC 0x0044fd30
float EnemyBattleHP(sfObj *obj)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    return pbd->hp;
}

// XBOX 0x00055ab0 PC 0x0044fd40
float EnemyBattleHPRate(sfObj *obj)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    return pbd->hp_rate;
}

// XBOX 0x00055ad0 PC 0x0044fd60
float EnemyBattleMaxHP(sfObj *obj)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    return pbd->hp_max;
}

/* At random: 1 is the more likely the more health is left. Always 1 above border_u percent, never below border_l */
// XBOX 0x00055af0 PC 0x0044fd80
int EnemyBattleDiceHP(sfObj *obj, float border_l, float border_u)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    float hp = pbd->hp_rate;
    if (border_l + (border_u - border_l) * sgMathRandF() < hp) return 1;
    return 0;
}

// XBOX 0x00055b30 PC 0x0044fdc0
float EnemyBattleEndurance(sfObj *obj)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    return pbd->endurance;
}

// XBOX 0x00055b50 PC 0x0044fde0
float EnemyBattleEnduranceRate(sfObj *obj)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    return pbd->endurance / pbd->endurance_max * 100.0f;
}

// XBOX 0x00055b70 PC 0x0044fe00
float EnemyBattleMaxEndurance(sfObj *obj)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    return pbd->endurance_max;
}

// XBOX 0x00055b90 PC 0x0044fe20
int EnemyBattleIsEnduranceFull(sfObj *obj)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    if (pbd->endurance >= pbd->endurance_max || pbd->endurance >= pbd->hp) return 1;
    return 0;
}

/* Takes the damage from health and endurance. Returns the endurance left; 0: it is used up, or the enemy has no health left */
// XBOX 0x00055bc0 PC 0x0044fe60
float EnemyBattleReduceHP(sfObj *obj, float damage)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);

    pbd->hp -= damage;
    if (pbd->hp <= 0.0f) {
        pbd->endurance = pbd->hp = pbd->hp_rate = 0.0f;
        return 0.0f;
    } else {
        pbd->hp_rate = pbd->hp / pbd->hp_max * 100.0f;
        pbd->endurance -= damage;
        if (pbd->endurance <= 0.0f) pbd->endurance = 0.0f;
    }
    return pbd->endurance;
}

/* Takes it from the health alone; the endurance only never stays above the health. Returns the health left */
// XBOX 0x00055c30 PC 0x0044fed0
float EnemyBattleReduceHPOnly(sfObj *obj, float damage)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);

    pbd->hp -= damage;
    if (pbd->hp <= 0.0f) {
        pbd->endurance = pbd->hp = pbd->hp_rate = 0.0f;
        return 0.0f;
    } else {
        pbd->hp_rate = pbd->hp / pbd->hp_max * 100.0f;
        if (pbd->hp < pbd->endurance) pbd->endurance = pbd->hp;
    }
    return pbd->hp;
}

// XBOX 0x00055ca0 PC 0x0044ff30
float EnemyBattleAddHP(sfObj *obj, float heal)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    pbd->hp = sgMathMinF(pbd->hp + heal, pbd->hp_max);
    pbd->hp_rate = pbd->hp / pbd->hp_max * 100.0f;
    pbd->endurance = sgMathMinF(pbd->endurance_max, pbd->hp);
    return pbd->hp;
}

/* heal: per second */
// XBOX 0x00055d40 PC 0x0044ff90
float EnemyBattleAddHPDT(sfObj *obj, float heal) { return EnemyBattleAddHP(obj, heal * EnemySecondPerFrame()); }

// XBOX 0x00055d60 PC 0x0044ffb0
float EnemyBattleAddEndurance(sfObj *obj, float heal)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    pbd->endurance = sgMathMinF(sgMathMinF(pbd->endurance + heal, pbd->endurance_max), pbd->hp);
    return pbd->endurance;
}

// XBOX 0x00055de0 PC 0x00450000
float EnemyBattleAutoRecover(sfObj *obj)
{
    return EnemyBattleAddEndurance(obj, EnemyParameterAutoRecover(EnemyObjKind(obj), EnemyObjParameterType(obj)) * EnemySecondPerFrame());
}

/* ---------------------------------------------------------------- the enemy's own attacks: up to three at a time, attack_id 0 to 2.
   EnemyBattleAttackStart makes one, but it hurts only once it has a place. EnemyBattleAttackChangePos (a ball), ...SetLine (a line) or, if the shape
   hangs on a bone, ...Update give it that and are called again in each frame while it moves, until EnemyBattleAttackEnd. */

/* Returns an EN_ATTACK_START_...; with GOES_ON the attack has only been changed. damage, shock below 0: those of attack_kind
   (battle_weapon_table.c), or unchanged. dir_type: an EN_ATTACK_DIR_... A line always has the direction of the line, except in ...Update with
   EN_ATTACK_DIR_NONE. */
// XBOX 0x00055e20 PC 0x00450080
int EnemyBattleAttackStart(sfObj *obj, int attack_id, BattleAttackKind attack_kind, float damage, float shock, sfCldType type, int dir_type)
{
    EnemyBattleData *pbd;
    EnemyBattleAttack *pba;
    BattleHit *pbh;
    sfCldPart *pcp;

    if (attack_id < 0 || attack_id >= EN_BATTLE_ATTACK_MAX) return EN_ATTACK_START_FAILED;
    if (!obj) return EN_ATTACK_START_FAILED;
    pbd = EnemyObjBattleData(obj);
    if (!pbd) return EN_ATTACK_START_FAILED;
    pba = pbd->attack_cld[attack_id];
    if (pba) {
        pbh = &pba->battle_hit;
        if (BattleHitGetKind(pbh) == attack_kind) {
            if (damage >= 0.0f) BattleHitSetDamage(pbh, damage);
            if (shock >= 0.0f) BattleHitSetShock(pbh, shock);
            pcp = sfCldObjectPart(&pba->cld_obj, 0);
            if (pcp) sfCldPartSetType(pcp, type);
            return EN_ATTACK_START_GOES_ON;
        }
        BattleHitDestruct(pbh);
        sfCldObjectDestruct(&pba->cld_obj);
        sfAllocateListFree(&en_battle_work.attack_cld, pba);
        pbd->attack_cld[attack_id] = 0;
    }
    pba = sfAllocateListAllocate(&en_battle_work.attack_cld);
    if (!pba) return EN_ATTACK_START_FAILED;
    sfCldObjectConstruct(&pba->cld_obj);
    sfCldObjectSetNParts(&pba->cld_obj, 1);
    if (pba->cld_obj.n_parts < 1 || !(pcp = sfCldObjectPart(&pba->cld_obj, 0))) {
        sfCldObjectDestruct(&pba->cld_obj);
        sfAllocateListFree(&en_battle_work.attack_cld, pba);
        return EN_ATTACK_START_FAILED;
    }
    pbd->attack_cld[attack_id] = pba;
    pbh = &pba->battle_hit;
    BattleHitConstruct(pbh, &pba->cld_obj, attack_kind);
    BattleHitSetOrigin(pbh, obj);
    if (damage >= 0.0f) BattleHitSetDamage(pbh, damage);
    if (shock >= 0.0f) BattleHitSetShock(pbh, shock);
    sfCldPartSetType(pcp, type);
    pcp->hit_kind = CLD_KIND_ENEMY_ATTACK;
    pba->reset = dir_type + 1;
    return EN_ATTACK_START_NEW;
}

// XBOX 0x00055ff0 PC 0x00450250
void EnemyBattleAttackEnd(sfObj *obj, int attack_id)
{
    EnemyBattleData *pbd;
    EnemyBattleAttack *pba;

    if (attack_id < 0 || attack_id >= EN_BATTLE_ATTACK_MAX) return;
    if (!obj) return;
    pbd = EnemyObjBattleData(obj);
    if (!pbd) return;
    pba = pbd->attack_cld[attack_id];
    if (!pba) return;
    BattleHitDestruct(&pba->battle_hit);
    sfCldObjectDestruct(&pba->cld_obj);
    sfAllocateListFree(&en_battle_work.attack_cld, pba);
    pbd->attack_cld[attack_id] = 0;
}

// XBOX 0x00056050 PC 0x004502b0
void EnemyBattleAttackEndAll(sfObj *obj)
{
    int i;
    for (i = 0; i < EN_BATTLE_ATTACK_MAX; i++) EnemyBattleAttackEnd(obj, i);
}

/* the attack is now a ball there; with EN_ATTACK_DIR_MOVE its direction is the way it has come since the last call */
// XBOX 0x000560c0 PC 0x00450320
void EnemyBattleAttackChangePos(sfObj *obj, int attack_id, float *pos, float radius)
{
    EnemyBattleData *pbd;
    EnemyBattleAttack *pba;
    BattleHit *pbh;
    sfCldPart *pcp;
    sgSphere *psp;
    sgVec4 vec;

    if (!obj) return;
    pbd = EnemyObjBattleData(obj);
    if (!pbd) return;
    pba = pbd->attack_cld[attack_id];
    if (!pba) return;
    pcp = sfCldObjectPart(&pba->cld_obj, 0);
    if (!pcp) return;
    if (sfCldPartType(pcp) != SF_CLD_TYPE_SPHERE) sfCldPartSetType(pcp, SF_CLD_TYPE_SPHERE);
    psp = sfCldPartSphere(pcp);
    sgVectorCopy(psp->center, pos);
    psp->radius = radius;
    sfCldObjectUpdate(&pba->cld_obj);
    pbh = &pba->battle_hit;
    switch (pba->reset) {
    case EN_ATTACK_RESET_NO:
        BattleHitGetOriginPoint(pbh, vec);
        sgVector3Sub(vec, pos, vec);
        sgVectorNormalize(vec, vec);
        BattleHitSetDirection(pbh, vec);
        break;
    case EN_ATTACK_RESET_FIRST:
        pba->reset = EN_ATTACK_RESET_NO;
        break;
    }
    BattleHitSetOriginPoint(pbh, pos);
    BattleHitSetOn(pbh);
}

/* the attack is now a line from pos to target, or to the first wall that stops a shot (nets and iron do not). Bodies do not stop it: it hits
   everybody on the line. */
// XBOX 0x000561b0 PC 0x00450420
void EnemyBattleAttackSetLine(sfObj *obj, int attack_id, float *pos, float *target)
{
    EnemyBattleData *pbd;
    EnemyBattleAttack *pba;
    BattleHit *pbh;
    sfCldPart *pcp;
    sgLine *pline;
    sgVec4 vec, ttarget;
    EnemyClHitResult *cres;

    if (!obj) return;
    pbd = EnemyObjBattleData(obj);
    if (!pbd) return;
    pba = pbd->attack_cld[attack_id];
    if (!pba) return;
    cres = EnemyClHitResultTmpNew();
    if (EnemyClCheckHitEyeOnlyWall(cres, pos, target)) EnemyClHitResultGetPos(cres, ttarget);
    else sgVectorCopy(ttarget, target);
    EnemyClHitResultTmpDelete(cres);
    pcp = sfCldObjectPart(&pba->cld_obj, 0);
    sfCldPartSetType(pcp, SF_CLD_TYPE_LINE);
    pline = sfCldPartLine(pcp);
    sgVectorCopy(pline->start, pos);
    sgVectorCopy(pline->end, ttarget);
    sfCldObjectUpdate(&pba->cld_obj);
    pbh = &pba->battle_hit;
    pba->reset = EN_ATTACK_RESET_NO;
    sgVector3Sub(vec, ttarget, pos);
    sgVectorNormalize(vec, vec);
    BattleHitSetDirection(pbh, vec);
    BattleHitSetOriginPoint(pbh, pos);
    BattleHitSetOn(pbh);
}

// XBOX 0x000562b0 PC 0x00450570
sfCldPart *EnemyBattleAttackGetCld(sfObj *obj, int attack_id)
{
    EnemyBattleData *pbd;
    EnemyBattleAttack *pba;

    if (!obj) return 0;
    pbd = EnemyObjBattleData(obj);
    if (!pbd) return 0;
    pba = pbd->attack_cld[attack_id];
    if (!pba) return 0;
    return sfCldObjectPart(&pba->cld_obj, 0);
}

/* once per frame while the attack hangs on a bone */
// XBOX 0x000562e0 PC 0x004505a0
void EnemyBattleAttackUpdate(sfObj *obj, int attack_id)
{
    EnemyBattleData *pbd;
    EnemyBattleAttack *pba;
    BattleHit *pbh;
    sfCldPart *pcp;
    sgVec4 pos, vec;
    sgLine *line;

    if (!obj) return;
    pbd = EnemyObjBattleData(obj);
    if (!pbd) return;
    pba = pbd->attack_cld[attack_id];
    if (!pba) return;
    sfCldObjectUpdate(&pba->cld_obj);
    pbh = &pba->battle_hit;
    pcp = sfCldObjectPart(&pba->cld_obj, 0);
    if (!pcp) return;
    switch (sfCldPartType(pcp)) {
    case SF_CLD_TYPE_LINE:
        line = &pcp->world_hit.line;
        sgVector3Sub(vec, line->end, line->start);
        sgVectorNormalize(vec, vec);
        BattleHitSetOriginPoint(pbh, line->start);
        switch (pba->reset) {
        case EN_ATTACK_RESET_FIRST:
            pba->reset = EN_ATTACK_RESET_NO;
        /* fall through */
        case EN_ATTACK_RESET_NO:
            BattleHitSetDirection(pbh, vec);
            break;
        }
        break;
    default:
        sfCldPartGetCenter(pcp, pos);
        switch (pba->reset) {
        case EN_ATTACK_RESET_NO:
            BattleHitGetOriginPoint(pbh, vec);
            sgVector3Sub(vec, pos, vec);
            sgVectorNormalize(vec, vec);
            BattleHitSetDirection(pbh, vec);
            break;
        case EN_ATTACK_RESET_FIRST:
            pba->reset = EN_ATTACK_RESET_NO;
            break;
        }
        BattleHitSetOriginPoint(pbh, pos);
        break;
    }
    BattleHitSetOn(pbh);
}

// XBOX 0x00056440 PC 0x00450710
void EnemyBattleAttackUpdateAll(sfObj *obj)
{
    int i;
    for (i = 0; i < EN_BATTLE_ATTACK_MAX; i++) EnemyBattleAttackUpdate(obj, i);
}

/* whom has it hit? */
// XBOX 0x00056460 PC 0x00450730
BattleHitResult EnemyBattleAttackResult(sfObj *obj, int attack_id)
{
    EnemyBattleData *pbd;
    EnemyBattleAttack *pba;

    if (!obj) return GB_HIT_RES_NONE;
    pbd = EnemyObjBattleData(obj);
    if (!pbd) return GB_HIT_RES_NONE;
    pba = pbd->attack_cld[attack_id];
    if (!pba) return GB_HIT_RES_NONE;
    return BattleHitGetResult(&pba->battle_hit);
}

// XBOX 0x000564a0 PC 0x00450770
int EnemyBattleAttackResultIsPlayerHit(sfObj *obj, int attack_id)
{
    int r = 0;

    switch (EnemyBattleAttackResult(obj, attack_id)) {
    case GB_HIT_RES_PLAYER_HIT:
    case GB_HIT_RES_EILEEN_HIT:
        r = 1;
        break;
    }
    return r;
}

/* ---------------------------------------------------------------- Direct: attacks beside those three; the caller keeps the pointer */

// XBOX 0x000564f0 PC 0x004507c0
EnemyBattleAttack *EnemyBattleAttackStartDirect(sfObj *obj, BattleAttackKind attack_kind, float damage, float shock, sfCldType type,
                                                int dir_type)
{
    EnemyBattleAttack *pba;
    BattleHit *pbh;
    sfCldPart *pcp;

    pba = sfAllocateListAllocate(&en_battle_work.attack_cld);
    if (!pba) return 0;
    sfCldObjectConstruct(&pba->cld_obj);
    sfCldObjectSetNParts(&pba->cld_obj, 1);
    if (pba->cld_obj.n_parts < 1) {
        sfCldObjectDestruct(&pba->cld_obj);
        sfAllocateListFree(&en_battle_work.attack_cld, pba);
        return 0;
    }
    pbh = &pba->battle_hit;
    BattleHitConstruct(pbh, &pba->cld_obj, attack_kind);
    BattleHitSetOrigin(pbh, obj);
    if (damage >= 0.0f) BattleHitSetDamage(pbh, damage);
    if (shock >= 0.0f) BattleHitSetShock(pbh, shock);
    pcp = sfCldObjectPart(&pba->cld_obj, 0);
    sfCldPartSetType(pcp, type);
    sfCldPartSetKind(pcp, CLD_KIND_ENEMY_ATTACK);
    pba->reset = dir_type + 1;
    return pba;
}

// XBOX 0x000565c0 PC 0x004508a0
void EnemyBattleAttackEndDirect(EnemyBattleAttack *pba)
{
    if (!pba) return;
    BattleHitDestruct(&pba->battle_hit);
    sfCldObjectDestruct(&pba->cld_obj);
    sfAllocateListFree(&en_battle_work.attack_cld, pba);
}

// XBOX 0x000565f0 PC 0x004508d0
void EnemyBattleAttackChangePosDirect(EnemyBattleAttack *pba, float *pos, float radius)
{
    BattleHit *pbh;
    sfCldPart *pcp;
    sgSphere *psp;
    sgVec4 vec;

    if (!pba) return;
    pcp = sfCldObjectPart(&pba->cld_obj, 0);
    if (sfCldPartType(pcp) != SF_CLD_TYPE_SPHERE) sfCldPartSetType(pcp, SF_CLD_TYPE_SPHERE);
    psp = sfCldPartSphere(pcp);
    sgVectorCopy(psp->center, pos);
    psp->radius = radius;
    sfCldObjectUpdate(&pba->cld_obj);
    pbh = &pba->battle_hit;
    switch (pba->reset) {
    case EN_ATTACK_RESET_NO:
        BattleHitGetOriginPoint(pbh, vec);
        sgVector3Sub(vec, pos, vec);
        sgVectorNormalize(vec, vec);
        BattleHitSetDirection(pbh, vec);
        break;
    case EN_ATTACK_RESET_FIRST:
        pba->reset = EN_ATTACK_RESET_NO;
        break;
    }
    BattleHitSetOriginPoint(pbh, pos);
    BattleHitSetOn(pbh);
}

// XBOX 0x000566b0 PC 0x004509c0
BattleHitResult EnemyBattleAttackResultDirect(EnemyBattleAttack *pba)
{
    if (!pba) return GB_HIT_RES_NONE;
    return BattleHitGetResult(&pba->battle_hit);
}

/* ---------------------------------------------------------------- damage by being near (the "curse", player_battle_curse.c): the enemy hurts Henry
   up to a certain distance, in every frame. In return his candles or his medallion hurt the enemy: that is added to its exorcism_damage */

/* type: that of EnemyObjParameterType. EnemyParameterDamageRange is in meters, 200 units each. */
// XBOX 0x000566d0 PC 0x004509e0
void EnemyBattleAttackSetDamageExtent(sfObj *obj, int type, float range_rate, float damage_rate)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    EnemyKind kind = EnemyObjKind(obj);
    float *pos;
    float range;

    if (EnemyIsPlayerInEvent()) return;
    pos = EnemyObjCharaCenterPos(obj);
    range = EnemyParameterDamageRange(kind, type) * range_rate * 200.0f;
    pbd->exorcism_damage += PlayerCurseSetDamageSpot(pos, range, EnemyParameterExtentDamage(kind, type) * damage_rate);
}

// XBOX 0x00056750 PC 0x00450a60
float EnemyBattleAttackSetCurse(float *pos, float range, float damage) { return PlayerCurseSetDamageSpot(pos, range, damage); }
// XBOX 0x00056760 PC 0x00450a70
void EnemyBattleAttackSetDamageDirect(float damage) { PlayerDamage(0, damage); }

/* the enemy does no damage, but a candle that is near still hurts it. Returns what this frame has added */
// XBOX 0x00056770 PC 0x00450a80
float EnemyBattleCheckExorcismDamage(sfObj *obj, int type, float range_rate)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    EnemyKind kind = EnemyObjKind(obj);
    float *pos;
    float range, d;

    if (EnemyIsPlayerInEvent()) return 0.0f;
    pos = EnemyObjCharaCenterPos(obj);
    range = EnemyParameterDamageRange(kind, type) * range_rate * 200.0f;
    d = PlayerCurseSetDamageSpot(pos, range, 0.0f);
    pbd->exorcism_damage += d;
    return d;
}

// XBOX 0x000567e0 PC 0x00450af0
float EnemyBattleGetExorcismDamage(sfObj *obj)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    return pbd->exorcism_damage;
}

// XBOX 0x00056800 PC 0x00450b10
void EnemyBattleResetExorcismDamage(sfObj *obj)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    pbd->exorcism_damage = 0.0f;
}

/* ---------------------------------------------------------------- how it looks and sounds */

/* The animation for a hit. dir: the direction of the attack, turned into the enemy's own axes; down: 1: it falls; after a
   revolver, a pickaxe or the strong attack of shovel and hatchet it always does. Returns EN_BDANM_EXTRA for
   BDT_OTHER: the enemy has to choose for itself */
// XBOX 0x00056820 PC 0x00450b30
EnemyBattleDamageAnimeNumber EnemyBattleDamageAnime(BattleDamageType type, float *dir, int down)
{
    EnemyBattleDamageAnimeNumber m;
    int back;                                           /* 1: hit from behind */

    if (dir[2] <= 0.0f) back = 0;
    else back = 1;
    m = EN_BDANM_EXTRA;
    switch (type) {
    case BDT_PIPE:
    case BDT_CUTTER:
    case BDT_SMALL:
        if (down) m = EN_BDANM_XXP1 + back;
        else m = EN_BDANM_DMH1 + back;
        break;
    case BDT_BAT:
    case BDT_CLUB:
    case BDT_SCOOP:
        if (down) m = EN_BDANM_XXP3;
        else m = EN_BDANM_DMP3;
        break;
    case BDT_BAT_ST:
    case BDT_CLUB_ST:
    case BDT_BOTTLE_ST:
        if (down) m = EN_BDANM_XXS1 + back;
        else m = EN_BDANM_DMS1 + back;
        break;
    case BDT_GUN:
    case BDT_PIPE_ST:
    case BDT_CUTTER_ST:
    case BDT_BOTTLE:
        if (down) m = EN_BDANM_XXP1 + back;
        else m = EN_BDANM_DMP1 + back;
        break;
    case BDT_REVOLVER:
    case BDT_SCOOP_ST:
    case BDT_HATCHET_ST:
    case BDT_PICK_ST:
        m = EN_BDANM_XXG1 + back;
        break;
    case BDT_HATCHET:
    case BDT_STUNGUN:
        if (down) m = EN_BDANM_XXP3;
        else m = EN_BDANM_DMP1 + back;
        break;
    case BDT_PICK:
        m = EN_BDANM_XXP3;
        break;
    case BDT_CHAINSAW:
    case BDT_CHAINSAW_ST:
        if (down) m = EN_BDANM_XXC1 + back;
        else m = EN_BDANM_DMC;
        break;
    }
    return m;
}

// XBOX 0x000568f0 PC 0x00450c00
int EnemyBattleAnimeIsDown(EnemyBattleDamageAnimeNumber anime)
{
    if (anime >= EN_BDANM_XXP1 && anime <= EN_BDANM_XXC2) return 1;
    return 0;
}

/* Returns a BATTLE_STRENGTH_... */
// XBOX 0x00056910 PC 0x00450c20
int EnemyBattleDamageStrength(BattleDamageType type)
{
    int r = BATTLE_STRENGTH_OTHER;

    switch (type) {
    case BDT_GUN:
    case BDT_PIPE:
    case BDT_BAT:
    case BDT_CLUB:
    case BDT_CUTTER:
    case BDT_BOTTLE:
    case BDT_SCOOP:
    case BDT_HATCHET:
    case BDT_PICK:
    case BDT_CHAINSAW:
    case BDT_SMALL:
        r = BATTLE_STRENGTH_NORMAL;
        break;
    case BDT_REVOLVER:
    case BDT_PIPE_ST:
    case BDT_BAT_ST:
    case BDT_CLUB_ST:
    case BDT_CUTTER_ST:
    case BDT_BOTTLE_ST:
    case BDT_SCOOP_ST:
    case BDT_HATCHET_ST:
    case BDT_PICK_ST:
    case BDT_CHAINSAW_ST:
        r = BATTLE_STRENGTH_CHARGED;
        break;
    }
    return r;
}

// XBOX 0x00056960 PC 0x00450c70
int EnemyBattleDamageIsExorcism(BattleAttackKind kind)
{
    int r = 0;
    if (kind == BAK_PLAYER_SILVER_BULLET) r = 1;
    return r;
}

/* For the sound an enemy makes when it is hurt: returns an EN_DAMAGE_SOUND_... */
// XBOX 0x00056980 PC 0x00450c90
int EnemyBattleDamageSoundType(BattleAttackKind kind)
{
    int r = EN_DAMAGE_SOUND_STRIKE;

    switch (kind) {
    case BAK_PLAYER_HAND_GUN:
    case BAK_PLAYER_REVOLVER:
    case BAK_PLAYER_SILVER_BULLET:
    case BAK_PLAYER_EIL_GUN_N:
    case BAK_KILLER_SHOOT:
    case BAK_KILLER_RAPIDFIRE:
        r = EN_DAMAGE_SOUND_SHOT;
        break;
    case BAK_PLAYER_STUNGUN:
    case BAK_PLAYER_SPRAY:
    case BAK_PLAYER_CHAINSAW:
    case BAK_PLAYER_CHAINSAW_ST:
    case BAK_MUSH_DEATH:
    case BAK_BUZZ_PECK:
    case BAK_BUZZ_DIVE:
    case BAK_FAT_SING:
    case BAK_KILLER_CHAINSAW_STAB:
    case BAK_KILLER_CHAINSAW_SHAKE:
    case BAK_GHOSTSTAIN_FLICK:
        r = EN_DAMAGE_SOUND_QUIET;
        break;
    case BAK_PLAYER_FINISH:
        r = EN_DAMAGE_SOUND_FINISH;
        break;
    }
    return r;
}

/* how much it bleeds; 1200 is what EnemyBattleDataConstruct gives */
// XBOX 0x00056a30 PC 0x00450d40
void EnemyBattleSetHitSplashSize(sfObj *obj, float size)
{
    EnemyBattleData *pbd;

    size *= 0.01f;
    pbd = EnemyObjBattleData(obj);
    pbd->splash_size = size;
}

// XBOX 0x00056a60 PC 0x00450d70
BattleAttackKind EnemyBattleLastHitKind(sfObj *obj)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    if (!pbd) return BAK_NOTHING;
    return pbd->last_damage_kind;
}

// XBOX 0x00056a80 PC 0x00450d90
void EnemyBattleSetLastHitKind(sfObj *obj, BattleAttackKind kind)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    if (!pbd) return;
    pbd->last_damage_kind = kind;
}

/* For the result at the end of the game. Only Henry's weapons count, not Eileen's.
   BUG (original): the finishing attacks with shovel, pickaxe and chain saw (BAK_PLAYER_SCOOP_FINISH to ...CHAINSAW_FINISH) stand behind
   BAK_PLAYER_FINISH and do not count either. */
// XBOX 0x00056aa0 PC 0x00450db0
void EnemyBattleKilledCountUpByLastHitKind(sfObj *obj)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    if (!pbd) return;
    if (pbd->last_damage_kind >= BAK_PLAYER_TABLE_START && pbd->last_damage_kind <= BAK_PLAYER_FINISH) GameKilledEnemyCountUp();
}

/* the attack that hurt it last may hurt it once more */
// XBOX 0x00056ad0 PC 0x00450de0
void EnemyBattleIgnoreLastDamageID(sfObj *obj)
{
    EnemyBattleData *pbd = EnemyObjBattleData(obj);
    if (!pbd) return;
    pbd->last_damage_id = -1;
}

/* How the weapon sounds in flesh: returns an EN_FLESH_SOUND_... */
// XBOX 0x00056af0 PC 0x00450e00
int EnemyBattleAttackSoundType(BattleAttackKind kind)
{
    int r = EN_FLESH_SOUND_STRIKE;

    switch (kind) {
    case BAK_PLAYER_CUTTER:
    case BAK_PLAYER_CUTTER_ST:
        r = EN_FLESH_SOUND_CUTTER;
        break;
    case BAK_PLAYER_PICK:
    case BAK_PLAYER_PICK_ST:
        r = EN_FLESH_SOUND_PICK;
        break;
    case BAK_PLAYER_STUNGUN:
    case BAK_PLAYER_SPRAY:
    case BAK_PLAYER_CHAINSAW:
    case BAK_PLAYER_CHAINSAW_ST:
    case BAK_MUSH_DEATH:
    case BAK_BUZZ_PECK:
    case BAK_BUZZ_DIVE:
    case BAK_FAT_SING:
    case BAK_KILLER_CHAINSAW_STAB:
    case BAK_KILLER_CHAINSAW_SHAKE:
    case BAK_GHOSTSTAIN_FLICK:
        r = EN_FLESH_SOUND_NONE;
        break;
    }
    return r;
}

// XBOX 0x00056ba0 PC 0x00450eb0
void EnemyBattleHitSoundCall(sfObj *obj, BattleAttackKind kind)
{
    switch (EnemyBattleAttackSoundType(kind)) {
    case EN_FLESH_SOUND_STRIKE: EnemySoundCallTX(obj, SE_FLESH_PIPE); break;
    case EN_FLESH_SOUND_CUTTER: EnemySoundCallTX(obj, SE_FLESH_KNIFE); break;
    case EN_FLESH_SOUND_PICK: EnemySoundCallTX(obj, SE_FLESH_PICK); break;
    }
}

/* EnemySoundCallFinishT lets the sound of a finishing attack be heard again after so many seconds; 0: only once */
// XBOX 0x00056be0 PC 0x00450ef0
float EnemyBattleGetFinishSoundDelay(sfObj *obj)
{
    float delay = 0.0f;
    EnemyBattleData *pbd = EnemyObjBattleData(obj);

    if (!pbd) return 0.0f;
    switch (pbd->last_damage_kind) {
    case BAK_PLAYER_SCOOP_FINISH:
        delay = 0.6f;
        break;
    }
    return delay;
}

/* XBOX: the PC program has its real copies of sgVectorNormalize, sgMathMinF and sgMathIsZeroF with this file's functions (PC 0x44f2a0,
   0x44f340, 0x44f360). On the Xbox sgVectorNormalize is a function of sg_vector.c and has its place there. The other two have no real copy
   in the Xbox program: none of its 177 minss instructions stands in a small function of its own, and no function of the game's code
   begins with the instructions of sgMathIsZeroF (searched by bytes). */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
