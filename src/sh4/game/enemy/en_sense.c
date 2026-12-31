/* sh4/game/enemy/en_sense.c: seeing, feeling and smelling: whether an enemy notices the player, blood, or another's territory. The answer is in
   an EnemySenseResult. EnemyEDSenseTest is for EnemyEventSet. */
#include "enemy.h"
#include "sg_utility.h"
#include "en_hit_effect.h"

typedef struct { sfAllocateList2 sense_data; } EnemySenseWork;      /* EnemySenseData; the field's name is ours */
static EnemySenseWork en_sense;             /* 0xfd0e50 */

/* 1 / the root of f; 0 for less than 0 (and for 0 it is infinite). the PS2 has an instruction for it */
static __forceinline float sgMathRSqrtF(float f)
{
    if (f >= 0.0f) {
        float s = sgMathSqrtF(f);
        if (s >= 0.0f) return 1.0f / s;
    }
    return 0.0f;
}

/* v becomes 1 long, d being the square of its length; the fourth number stays as it is. */
static __forceinline void vector_unit(float *v, float d)
{
    float q = sgMathRSqrtF(d);
    v[0] *= q;
    v[1] *= q;
    v[2] *= q;
}

// PC 0x0046de80
void EnemySenseWorkInit(void)
{
    sgQzero(&en_sense, sizeof(en_sense));
    sfAllocateList2Construct(&en_sense.sense_data, sizeof(EnemySenseData));
}

void EnemySenseTimePasses(void) {}

/* 1: a wall is in the way */
// PC 0x0046dea0
static int check_hit_eye(EnemyClHitResult *res, float *pos, float *tpos)
{
    return EnemyClCheckHitEyeOnlyWall(res, pos, tpos) && EnemyClHitResultCheckEffective(res, 4.0f);
}

/* he must be nearer than dist, less than `angle` away from where rot looks, and his eyes or his feet must be visible.
   res->level becomes the square of the distance */
// PC 0x0046ded0
EnemySenseResultType EnemySenseSightOfPlayer(EnemySenseResult *res, EnemyPlayerType player, float *pos, float *rot, float dist, float angle)
{
    float *ppos;
    sgVec4 vec;
    sgVec4 dir;
    EnemyClHitResult *cres;
    float d;
    float c;
    float ct;

    res->type = EN_SENSE_RES_NOTHING;
    res->obj = 0;
    if (!EnemyIsPlayerExistence(player)) return EN_SENSE_RES_NOTHING;
    cres = EnemyClHitResultTmpNew();
    ppos = EnemyGetPlayerEyePos(player);
    sgVector3Sub(vec, ppos, pos);
    d = sgVector3Dot(vec, vec);
    if (d > dist * dist) goto end;
    vector_unit(vec, d);
    EnemyQuatToVectorZ(dir, rot);
    c = sgVector3Dot(vec, dir);
    ct = EnemyCosEasy(angle);
    if (c < ct) goto end;
    if (check_hit_eye(cres, pos, ppos)) {
        ppos = EnemyGetPlayerPos(player);
        if (check_hit_eye(cres, pos, ppos)) goto end;
    }
    sgVectorCopy(res->pos, ppos);
    res->level = d;
    res->type = EN_SENSE_RES_FOUND;
end:
    EnemyClHitResultTmpDelete(cres);
    return res->type;
}

/* the same without regard to height */
// PC 0x0046e0b0
EnemySenseResultType EnemySenseSightOfPlayerXZ(EnemySenseResult *res, EnemyPlayerType player, float *pos, float *rot, float dist, float angle)
{
    float *ppos;
    sgVec4 vec;
    sgVec4 dir;
    EnemyClHitResult *cres;
    float d;
    float c;
    float ct;

    res->type = EN_SENSE_RES_NOTHING;
    res->obj = 0;
    if (!EnemyIsPlayerExistence(player)) return EN_SENSE_RES_NOTHING;
    cres = EnemyClHitResultTmpNew();
    ppos = EnemyGetPlayerEyePos(player);
    sgVector3Sub(vec, ppos, pos);
    vec[1] = 0.0f;
    d = vec[2] * vec[2] + vec[0] * vec[0];
    if (d > dist * dist) goto end;
    vector_unit(vec, d);
    EnemyQuatToVectorZ(dir, rot);
    dir[1] = 0.0f;
    if (sgMathIsNearZeroF(dir[0]) && sgMathIsNearZeroF(dir[2])) goto end;
    sgVector3Normalize(dir, dir);
    c = sgVector3Dot(vec, dir);
    ct = EnemyCosEasy(angle);
    if (c < ct) goto end;
    if (check_hit_eye(cres, pos, ppos)) {
        ppos = EnemyGetPlayerPos(player);
        if (check_hit_eye(cres, pos, ppos)) goto end;
    }
    sgVectorCopy(res->pos, ppos);
    res->level = d;
    res->type = EN_SENSE_RES_FOUND;
end:
    EnemyClHitResultTmpDelete(cres);
    return res->type;
}

/* he is nearer than dist, seen or not */
// PC 0x0046e2b0
EnemySenseResultType EnemySenseFeelPlayer(EnemySenseResult *res, EnemyPlayerType player, float *pos, float dist)
{
    float *ppos;

    res->type = EN_SENSE_RES_NOTHING;
    res->obj = 0;
    if (!EnemyIsPlayerExistence(player)) return EN_SENSE_RES_NOTHING;
    ppos = EnemyGetPlayerPos(player);
    if (EnemyMeasureTargetDistSq(ppos, pos) < dist * dist) {
        res->type = EN_SENSE_RES_FOUND;
        sgVectorCopy(res->pos, ppos);
    }
    return res->type;
}

// PC 0x0046e320
EnemySenseResultType EnemySenseFeelPlayerXZ(EnemySenseResult *res, EnemyPlayerType player, float *pos, float dist)
{
    float *ppos;

    res->type = EN_SENSE_RES_NOTHING;
    res->obj = 0;
    if (!EnemyIsPlayerExistence(player)) return EN_SENSE_RES_NOTHING;
    ppos = EnemyGetPlayerPos(player);
    if (EnemyMeasureTargetDistXZSq(ppos, pos) < dist * dist) {
        res->type = EN_SENSE_RES_FOUND;
        sgVectorCopy(res->pos, ppos);
    }
    return res->type;
}

/* the nearest pool of blood that is nearer than dist. Here res->level is the distance itself */
// PC 0x0046e390
EnemySenseResultType EnemySenseSmellOfBlood(EnemySenseResult *res, sfObj *obj, float dist)
{
    sfObj *tobj;
    sgVec4 pos;
    float *tpos;
    float d;

    EnemyObjGetCharaPos(obj, pos);
    res->type = EN_SENSE_RES_NOTHING;
    for (tobj = EnemyEffectObjSearchAttribute(ENEMY_EFAT_BLOOD, 0); tobj; tobj = EnemyEffectObjSearchAttribute(ENEMY_EFAT_BLOOD, tobj)) {
        tpos = EnemyEffectObjPos(tobj);
        d = EnemyMeasureTargetDist(tpos, pos);
        if (d < dist) {
            dist = d;
            res->type = EN_SENSE_RES_FOUND;
            sgVectorCopy(res->pos, tpos);
            res->level = d;
            res->obj = tobj;
        }
    }
    return res->type;
}

// PC 0x0046e430
EnemySenseResultType EnemySenseSmellOfTerritory(EnemySenseResult *res, sfObj *obj, float dist)
{
    sfObj *tobj;
    sgVec4 pos;
    float *tpos;
    float d;

    EnemyObjGetCharaPos(obj, pos);
    res->type = EN_SENSE_RES_NOTHING;
    for (tobj = EnemyEffectObjSearchAttribute(ENEMY_EFAT_TERRITORY, 0); tobj; tobj = EnemyEffectObjSearchAttribute(ENEMY_EFAT_TERRITORY, tobj)) {
        if (EnemySubObjIsExistence(obj)) {
            tpos = EnemyEffectObjPos(tobj);
            d = EnemyMeasureTargetDist(tpos, pos);
            if (d < dist) {
                dist = d;
                res->type = EN_SENSE_RES_FOUND;
                sgVectorCopy(res->pos, tpos);
                res->level = d;
                res->obj = tobj;
            }
        }
    }
    return res->type;
}

/* how big the pool is that EnemySenseSmellOfBlood found */
// PC 0x0046e4e0
float EnemySenseGetBloodRange(EnemySenseResult *res)
{
    float r = 0.0f;

    if (res && res->type != EN_SENSE_RES_NOTHING && EnemySubObjIsExistence(res->obj)) {
        switch (EnemyEffectObjKind(res->obj)) {
        case ENEMY_EFFECT_BLOODPOOL: r = EnemyEffectBloodPoolGetRange(res->obj); break;
        }
    }
    return r;
}

/* sense_data: an EnemySenseData. It looks from pos, raised to the player's eyes by check_height; what is nearer than dist_limit2 is felt */
// PC 0x0046e540
int EnemyEDSenseTest(void *sense_data)
{
    EnemySenseData *ps = sense_data;
    int result;
    sgVec4 pos;

    sgVectorCopy(pos, ps->pos);
    result = 0;
    switch (ps->type) {
    case EN_SENSE_TYPE_SIGHT_OF_PLAYER:
        pos[1] += EnemyGetPlayerEyeHeight(ps->player) + ps->check_height;
        result = EnemySenseSightOfPlayer(&ps->result, ps->player, pos, ps->rot, ps->dist_limit, ps->angle_limit);
        if (!result) result = EnemySenseFeelPlayer(&ps->result, ps->player, pos, ps->dist_limit2);
        break;
    case EN_SENSE_TYPE_SIGHT_OF_PLAYER_XZ:
        pos[1] += EnemyGetPlayerEyeHeight(ps->player) + ps->check_height;
        result = EnemySenseSightOfPlayerXZ(&ps->result, ps->player, pos, ps->rot, ps->dist_limit, ps->angle_limit);
        if (!result) result = EnemySenseFeelPlayerXZ(&ps->result, ps->player, pos, ps->dist_limit2);
        break;
    case EN_SENSE_TYPE_NOSIGHT_OF_PLAYER:
        pos[1] += EnemyGetPlayerEyeHeight(ps->player) + ps->check_height;
        result = !EnemySenseSightOfPlayer(&ps->result, ps->player, pos, ps->rot, ps->dist_limit, ps->angle_limit);
        if (result) result = !EnemySenseFeelPlayer(&ps->result, ps->player, pos, ps->dist_limit2);
        break;
    case EN_SENSE_TYPE_NOSIGHT_OF_PLAYER_XZ:
        pos[1] += EnemyGetPlayerEyeHeight(ps->player) + ps->check_height;
        result = !EnemySenseSightOfPlayerXZ(&ps->result, ps->player, pos, ps->rot, ps->dist_limit, ps->angle_limit);
        if (result) result = !EnemySenseFeelPlayerXZ(&ps->result, ps->player, pos, ps->dist_limit2);
        break;
    }
    return result;
}

// PC 0x0046e6f0
EnemySenseData *EnemySenseDataWorkGet(void) { return sfAllocateList2Allocate(&en_sense.sense_data); }
// PC 0x0046e700
void EnemySenseDataWorkFree(EnemySenseData *pwork) { sfAllocateList2Free(&en_sense.sense_data, pwork); }
// PC 0x0046e720
void EnemySenseDataWorkAllDestruct(void) { sfAllocateList2AllDestruct(&en_sense.sense_data); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
