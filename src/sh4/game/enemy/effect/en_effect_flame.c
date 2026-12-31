/* sh4/game/enemy/effect/en_effect_flame.c: a small fire of eight flames (en_particle.c), which nothing in the game makes, and the
   torch that Henry carries (player_stick_effect.c). Both flicker */
#include "en_hit_effect.h"

typedef struct {
    sgBone local_bone;                          /* 00 the flames hang on it */
    sgVec4 local_pos;                           /* 70 from the torch's bone */
    EnemyParticleList plist;                    /* 80 */
    float target_force;                         /* 88 0 to 1 */
    float now_force;                            /* 8c */
    float force_rise;                           /* 90 belongs to sgMathNoise1f */
} EnemyEffectFlameData;                         /* 0xa0 bytes */

#define FLAME_MAX 8
static float flame_width = 30.0f;               /* 615948 for the next one; EnemyEffectSetToach changes it for a moment */
static float flame_height = 48.0f;              /* 61594c */

/* sgMathClampF written as one expression, which gives other code */
static __inline float flame_clamp(float f, float min, float max) { return f < min ? min : f > max ? max : f; }

static void set_target_pos(sfObj *obj)
{
    EnemyEffectFlameData *pd = (EnemyEffectFlameData *)obj->work_pt0;

    sgBoneSetLocalTrans(&pd->local_bone, pd->local_pos);
    sgBoneSetLocalRot(&pd->local_bone, sg_vector_unit_w);
    EnemyEffectObjSetPos(obj, sgBoneAbsTrans(&pd->local_bone));
}

// PC 0x00477b00
void EnemyEffectFlameConstruct(sfObj *obj)
{
    EnemyEffectFlameData *pd;
    EnemyParticle *pp;
    int i;

    EnemyEffectObjEntry(obj, ENEMY_EFFECT_FLAME, 0);
    pd = (EnemyEffectFlameData *)EnemySubObjWorkAllocate(obj, sizeof(EnemyEffectFlameData));
    sgBoneConstruct(&pd->local_bone);
    EnemyEffectObjGetFirstPos(obj, pd->local_pos);
    sgBoneSetAbsTrans(&pd->local_bone, pd->local_pos);
    sgBoneSetAbsRot(&pd->local_bone, sg_vector_unit_w);
    EnemyParticleListConstruct(&pd->plist, &pd->local_bone);
    for (i = 0; i < FLAME_MAX; i++) {
        pp = EnemyParticleAllocate(&pd->plist);
        if (pp) EnemyParticleFlameConstruct(pp, flame_width, flame_height, 1.0f / FLAME_MAX, 1.0f, 0.3f, 0.6f, 0.1f, (float)i * (1.0f / FLAME_MAX));
    }
    EnemyParticleFlameChangeForce(&pd->plist, 1.0f);
    pd->target_force = 1.0f;
    pd->now_force = 1.0f;
    pd->force_rise = 0.0f;
}

// PC 0x00477be0
void EnemyEffectFlameDestruct(sfObj *obj)
{
    if (!obj) return;
    EnemyParticleListDestruct(&((EnemyEffectFlameData *)obj->work_pt0)->plist);
    EnemyEffectObjRemove(obj);
}

// PC 0x00477c10
void EnemyEffectFlameHandle(sfObj *obj)
{
    EnemyEffectFlameData *pd;

    if (!obj) return;
    EnemySystemPrepare();
    pd = (EnemyEffectFlameData *)obj->work_pt0;
    sgMathNoise1f(&pd->now_force, &pd->force_rise, pd->target_force, 0.1f, 0.1f, 0.1f, 0.95f);
    pd->now_force = flame_clamp(pd->now_force, 0.2f, 1.0f);
    EnemyParticleFlameChangeForce(&pd->plist, pd->now_force);
    EnemyParticleListMoveAll(&pd->plist);
    EnemySystemPutAway();
}

// PC 0x00477cc0
void EnemyEffectFlameDraw(sfObj *obj)
{
    if (!obj) return;
    EnemySystemPrepare();
    EnemyParticleListDrawAll(&((EnemyEffectFlameData *)obj->work_pt0)->plist);
    EnemySystemPutAway();
}

// PC 0x00477f60
sfObj *EnemyEffectSetToach(sgBone *parent, float *local_pos, float width, float height)
{
    sfObj *obj;

    flame_width = width;
    flame_height = height;
    obj = EnemyEffectObjSet(ENEMY_EFFECT_TOACH, sg_vector_zero, 0.0f, 0);
    flame_width = 30.0f;
    flame_height = 48.0f;
    if (!obj) return 0;
    EnemyEffectToachChangeParent(obj, parent);
    EnemyEffectToachChangePos(obj, local_pos);
    return obj;
}

// PC 0x00477cf0
void EnemyEffectToachChangeParent(sfObj *obj, sgBone *parent)
{
    if (!obj) return;
    sgBoneReplaceParent(&((EnemyEffectFlameData *)obj->work_pt0)->local_bone, parent);
    set_target_pos(obj);
}

// PC 0x00477d40
void EnemyEffectToachChangePos(sfObj *obj, float *local_pos)
{
    EnemyEffectFlameData *pd;

    if (!obj) return;
    pd = (EnemyEffectFlameData *)obj->work_pt0;
    sgVectorCopy(pd->local_pos, local_pos);
    set_target_pos(obj);
}

// PC 0x00477da0
void EnemyEffectToachChangeForce(sfObj *obj, float force)
{
    if (!obj) return;
    ((EnemyEffectFlameData *)obj->work_pt0)->target_force = force;
}

// PC 0x00477dc0
void EnemyEffectToachConstruct(sfObj *obj)
{
    EnemyEffectFlameData *pd;
    EnemyParticle *pp;
    int i;

    EnemyEffectObjEntry(obj, ENEMY_EFFECT_TOACH, 0);
    pd = (EnemyEffectFlameData *)EnemySubObjWorkAllocate(obj, sizeof(EnemyEffectFlameData));
    sgBoneConstruct(&pd->local_bone);
    EnemyEffectObjGetFirstPos(obj, pd->local_pos);
    sgBoneSetAbsTrans(&pd->local_bone, pd->local_pos);
    sgBoneSetAbsRot(&pd->local_bone, sg_vector_unit_w);
    EnemyParticleListConstruct(&pd->plist, &pd->local_bone);
    for (i = 0; i < FLAME_MAX; i++) {
        pp = EnemyParticleAllocate(&pd->plist);
        if (pp) EnemyParticleToachConstruct(pp, flame_width, flame_height, 0.5f, 0.3f, 0.6f, 0.1f, (float)i * (1.0f / FLAME_MAX));
    }
    EnemyParticleFlameChangeForce(&pd->plist, 1.0f);    /* does nothing: it only looks at particles of type FLAME, and these are TOACH */
    pd->target_force = 1.0f;
    pd->now_force = 1.0f;
    pd->force_rise = 0.0f;
    GameObjSetRenderOrder(obj, 2);
}

/* the linker made this one with EnemyEffectFlameDestruct, and EnemyEffectToachDraw with EnemyEffectFlameDraw */
// PC 0x00477be0
void EnemyEffectToachDestruct(sfObj *obj)
{
    if (!obj) return;
    EnemyParticleListDestruct(&((EnemyEffectFlameData *)obj->work_pt0)->plist);
    EnemyEffectObjRemove(obj);
}

// PC 0x00477eb0
void EnemyEffectToachHandle(sfObj *obj)
{
    EnemyEffectFlameData *pd;

    if (!obj) return;
    EnemySystemPrepare();
    pd = (EnemyEffectFlameData *)obj->work_pt0;
    sgMathNoise1f(&pd->now_force, &pd->force_rise, pd->target_force, 0.1f, 0.1f, 0.1f, 0.95f);
    pd->now_force = flame_clamp(pd->now_force, 0.2f, 1.0f);
    EnemyParticleToachChangeForce(&pd->plist, pd->now_force);
    EnemyParticleListMoveAll(&pd->plist);
    EnemySystemPutAway();
}

// PC 0x00477cc0
void EnemyEffectToachDraw(sfObj *obj)
{
    if (!obj) return;
    EnemySystemPrepare();
    EnemyParticleListDrawAll(&((EnemyEffectFlameData *)obj->work_pt0)->plist);
    EnemySystemPutAway();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
