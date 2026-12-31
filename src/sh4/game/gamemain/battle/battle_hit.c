/* sh4/game/gamemain/battle/battle_hit.c: an attack (BattleHit): who strikes, with what, how hard. It belongs to the collision object of the
   weapon; whoever is touched by that object finds the attack with BattleHitFromCldObject. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "game_battle.h"
#include "sg_math.h"

// PC 0x004fe100
void BattleHitConstruct(BattleHit *b_hit, sfCldObject *cld_obj, BattleAttackKind kind)
{
    static u32 id_const;

    b_hit->attack_kind = kind;
    b_hit->cld_object = cld_obj;
    b_hit->origin = 0;
    b_hit->result = GB_HIT_RES_NONE;
    b_hit->damage = BattleGetDamage(kind);
    b_hit->shock = BattleGetShock(kind);
    b_hit->id = (id_const & 0xffff) | BATTLE_HIT_ID;
    id_const++;
    cld_obj->data = b_hit;
}

// PC 0x004fe390
void BattleHitDestruct(BattleHit *b_hit)
{
    sfCldObject *cld_obj;

    if (!b_hit) return;
    cld_obj = b_hit->cld_object;
    if (cld_obj) {
        sfCldRemoveObject(cld_obj);
        if (b_hit == BattleHitFromCldObject(cld_obj)) cld_obj->data = 0;
    }
    b_hit->cld_object = 0;
    b_hit->attack_kind = BAK_UNDEFINED;
    b_hit->shock = 0;
    b_hit->damage = 0;
}

// PC 0x004fe160
BattleAttackKind BattleHitGetKind(BattleHit *b_hit) { return b_hit->attack_kind; }

// PC 0x004fe170
void BattleHitSetDamage(BattleHit *b_hit, float damage) { b_hit->damage = damage; }

// PC 0x004fe180
float BattleHitGetDamage(BattleHit *b_hit) { return b_hit->damage; }

// PC 0x004fe190
void BattleHitSetShock(BattleHit *b_hit, float shock) { b_hit->shock = shock; }

// PC 0x004fe1a0
float BattleHitGetShock(BattleHit *b_hit) { return b_hit->shock; }

// PC 0x004fe1b0
void BattleHitSetOn(BattleHit *b_hit) { sfCldEntryObject(b_hit->cld_object); }

// PC 0x004fe1c0
void BattleHitSetOriginPoint(BattleHit *b_hit, float *pos)
{
    sgVectorCopy(b_hit->origin_position, pos);
    b_hit->flags |= BATTLE_HIT_HAS_ORIGIN;
}

/* the middle of the collision object, when no place was given */
// PC 0x004fe1f0
void BattleHitGetOriginPoint(BattleHit *b_hit, float *pos)
{
    if (b_hit->flags & BATTLE_HIT_HAS_ORIGIN) {
        sgVectorCopy(pos, b_hit->origin_position);
        return;
    }
    if (!b_hit->cld_object) sgVectorCopy(pos, sg_vector_unit_w);        /* BUG (original), no effect: a return is missing, the next line
                                                                           reads through 0. Every caller's hit has its object */
    sgVectorCopy(pos, b_hit->cld_object->tree_object.bounding_ball.center);
}

// PC 0x004fe260
void BattleHitSetDirection(BattleHit *b_hit, float *dir)
{
    sgVectorCopy(b_hit->attack_direction, dir);
    b_hit->flags |= BATTLE_HIT_HAS_DIRECTION;
}

/* 0: no direction was given */
// PC 0x004fe290
int BattleHitGetDirection(BattleHit *b_hit, float *pos)
{
    if (!(b_hit->flags & BATTLE_HIT_HAS_DIRECTION)) return 0;
    sgVectorCopy(pos, b_hit->attack_direction);
    return 1;
}

// PC 0x004fe2c0
void BattleHitSetOrigin(BattleHit *b_hit, void *origin) { b_hit->origin = origin; }

// PC 0x004fe2d0
void *BattleHitGetOrigin(BattleHit *b_hit) { return b_hit->origin; }

/* Returns 0 if the object is no attack. */
// PC 0x004fe320
BattleHit *BattleHitFromCldObject(sfCldObject *cld_object)
{
    BattleHit *b_hit;
    u32 id;

    if (!cld_object) return 0;
    b_hit = cld_object->data;
    if (!b_hit) return 0;
    id = BattleHitGetID(b_hit);
    if ((id & BATTLE_HIT_ID) != BATTLE_HIT_ID) return 0;
    return b_hit;
}

// PC 0x004fe350
BattleHit *BattleHitFromCldPart(sfCldPart *cld_part)
{
    sfCldObject *cld_obj = sfCldObjectFromPart(cld_part);
    return BattleHitFromCldObject(cld_obj);
}

// PC 0x004fe2e0
u32 BattleHitGetID(BattleHit *b_hit) { return b_hit->id; }

// PC 0x004fe2f0
void BattleHitSetResult(BattleHit *b_hit, BattleHitResult result) { b_hit->result = result; }

// PC 0x004fe300
BattleHitResult BattleHitGetResult(BattleHit *b_hit) { return b_hit->result; }

// PC 0x004fe310
void BattleHitClearResult(BattleHit *b_hit) { b_hit->result = GB_HIT_RES_NONE; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
