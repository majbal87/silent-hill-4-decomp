/* sh4/game/enemy/buzz/en_buzz.c: the Buzzes, winged things that hang on ceilings and walls and fly at the player's head.

   One that sits (the three STAY steps) takes off when somebody comes near or when another Buzz has died close by. Then it comes nearer (CAUTION) and
   circles him (ROUND); while it sees nobody it flies about (WANDER). It sits down on Henry's head and sucks his blood (SUCK_ATTACK), or
   pecks him if he holds his weapon ready (PECK_ATTACK). If he runs it dives at him (DIVE). After an attack it flies away for some seconds
   (ESCAPE). Where a Buzz has died the others gather (GATHER). A hit makes it fall (DAMAGE); then it lies on the floor (DOWN), and dies or gets up.

   EnemyBuzzHandle is called in every frame and runs one step from buzz_jump_table (EnemyBuzzStep in en_buzz.h); each step decides what comes
   next, often through en_eventdrive.c. In flight a step only says where to fly (EnemyBuzzWork.target) and how (EnemyObjMode, an EnemyBuzzMode);
   EnemyBuzzFlyControl, which is called after it, moves and turns the Buzz. On a wall the step itself moves it.

   The tables of the scenes place most of them on walls and ceilings, some in the air, and in scene 4 of the hospital eight on the floor, which lie
   there as if they were dead (ENEMY_STATUS_DYING). Two rooms have a kind of their own: see EnemyBuzzType. */
#include "en_buzz.h"
#include "en_hit_effect.h"

/* sounds */
#define SE_BUZZ_DAMAGE   0xeaf9
#define SE_BUZZ_DIE      0xeafa
#define SE_BUZZ_DAMAGE_L 0xeafb                         /* for damage that has no sound of its own, like the spray's */
#define SE_BUZZ_CRASH    0xeafc

/* sub steps (EnemyObjSubStep) */
#define STAY_LOOK      1                                /* on a ceiling or the floor */
#define STAY_TAKE_OFF  2
#define STAY_GUARD     3
#define WALL_REST      1                                /* on a wall */
#define WALL_LOOK      2
#define WALL_WALK      3
#define WALL_TAKE_OFF  4
#define WALL_GUARD     5
#define DAMAGE_FALL    1
#define DAMAGE_CRASH   2                                /* has hit the floor */
#define DAMAGE_LOST    3                                /* falls out of the world */
#define DAMAGE_CRASH_HIGH 4                             /* has hit the place where check_floor returns 1 */
#define DOWN_STRUGGLE  1
#define DOWN_REST      2

/* Meant to be true when a hit goes through the ball below the Buzz (sub_obj); the Buzz would then flee or take off.
   BUG (original): never true. Only enemies in the list of en_control.c are tested for hits, and nobody puts sub_obj there (EnemyControlEntry). */
#define HIT_CLOSE_BY(ew) (EnemyObjCondition((ew)->sub_obj) == ENEMY_CONDITION_DAMAGE)

static void set_hit_center(sfObj *obj, float *pos);
static void EnemyBuzzSubObjInit(sfObj *obj);
static void EnemyBuzzHandle2(sfObj *obj);
static void check_increase(sfObj *obj);
static void EnemyBuzzFlyControl(sfObj *obj);
static void EnemyBuzzAnimeSet(sfObj *obj, int anime);
static void EnemyBuzzControl(sfObj *obj);
static void EnemyBuzzControlInit(sfObj *obj);
static void EnemyBuzzControlStayOnCeiling(sfObj *obj);
static void EnemyBuzzControlStayOnWall(sfObj *obj);
static void EnemyBuzzControlStayOnFloor(sfObj *obj);
static void EnemyBuzzControlWander(sfObj *obj);
static void EnemyBuzzControlToHold(sfObj *obj);
static void EnemyBuzzControlCaution(sfObj *obj);
static void EnemyBuzzControlRound(sfObj *obj);
static void EnemyBuzzControlDive(sfObj *obj);
static void release_bone(sfObj *obj);
static void EnemyBuzzControlSuckAttack(sfObj *obj);
static void EnemyBuzzControlPeckAttack(sfObj *obj);
static void EnemyBuzzControlEscape(sfObj *obj);
static void EnemyBuzzControlGather(sfObj *obj);
static int check_floor(sfObj *obj);
static void EnemyBuzzControlDamage(sfObj *obj);
static void EnemyBuzzControlDown(sfObj *obj);
static void EnemyBuzzControlDead(sfObj *obj);
static void EnemyBuzzControlWait(sfObj *obj);
static void EnemyBuzzGetWallNormal(sfObj *obj);
static int EnemyBuzzCheckHoldWall(sfObj *obj, float *target);
static void EnemyBuzzSetDie(sfObj *obj);
static int EnemyBuzzCheckDamageInfo(sfObj *obj);
static int EnemyBuzzCheckDeathBlood(sfObj *obj);
static void EnemyBuzzSoundStart(sfObj *obj);
static void EnemyBuzzSoundStop(sfObj *obj);
static void EnemyBuzzSetEventDamageCheck(sfObj *obj);
static void EnemyBuzzSetEventDamageCheckOnWall(sfObj *obj);
static void EnemyEDBuzzAdditionalDamage(void *obj, int result);
static void EnemyEDBuzzAdditionalDamageDown(void *obj, int result);
static void EnemyEDBuzzDamageOnWall(void *obj, int result);
static void EnemyEDBuzz2Damage(void *obj, int result);
static void EnemyEDBuzz2Normal(void *obj, int result);

static float buzz_hit_size[5] = { 60.0f, 40.0f, 30.0f, 20.0f, 20.0f };          /* radius of the ball that can be hit, by difficulty level */
static sgVec4 suck_pos = { 0.0f, -60.0f, -60.0f, 0.0f };        /* where it sits, from Henry's head bone: 30 cm up, 30 cm to the side it came from */
static const EnemySoundTypeControlData buzz_sound = {           /* its buzzing: three are heard, those that began first (en_sound.c) */
    EN_SOUND_TYPE_BUZZ, 5.0f, 5.0f, { 0xf6ae, 0xf6af, 0xf6b0 }
};
/* the box in which those of EN_BUZZ_TYPE_INCREASE are kept */
static const __declspec(align(16)) sgAABB limit_pos = { { -320.0f, 100.0f, -280.0f, 0.0f }, { 410.0f, 500.0f, 210.0f, 0.0f } };

/* in the order of EnemyBuzzStep */
static void (*buzz_jump_table[16])(sfObj *) = {
    EnemyBuzzControlInit, EnemyBuzzControlStayOnCeiling, EnemyBuzzControlStayOnWall, EnemyBuzzControlStayOnFloor, EnemyBuzzControlWander,
    EnemyBuzzControlToHold, EnemyBuzzControlCaution, EnemyBuzzControlRound, EnemyBuzzControlDive, EnemyBuzzControlSuckAttack,
    EnemyBuzzControlPeckAttack, EnemyBuzzControlEscape, EnemyBuzzControlGather, EnemyBuzzControlDamage, EnemyBuzzControlDown, EnemyBuzzControlWait
};

// PC 0x004742f0
void EnemyBuzzConstruct(sfObj *obj)
{
    EnemyBuzzWork *ew;
    EnemyManageEntryType etype;

    EnemyObjConstruct(obj, ENEMY_KIND_BUZZ);
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL || etype == ENEMY_MANAGE_ENTRY_TYPE_FLAG_WAIT) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }

    EnemyObjCharaConstruct(obj, 0, 0);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyBuzzWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_BUZZ, 0), EnemyParameterEndurance(ENEMY_KIND_BUZZ, 0));
    EnemyBattleSetHitSplashSize(obj, 600.0f);
    EnemyObjSetCenterHeight(obj, METER(0.1f));
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_FEATHER, EN_CL_TYPE_NORMAL, METER(0.2f));
    EnemyClPartSetSphereFollowBone(obj, 0, 0, sg_vector_zero, buzz_hit_size[EnemyActionLevelNow()], EN_CL_TTYPE_ENEMY_TARGET);
    if (!EnemyAnimeConstruct(obj, EN_BUZZ_ANM_CEILING)) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
        EnemyObjCommitSuicide(obj);
        return;
    }
    EnemyObjSetAnimeNum(obj, ANIME_NONE);           /* none yet */
    ew->sound_control = EnemySoundTypeControlConstruct(obj, (EnemySoundTypeControlData *)&buzz_sound);
    ew->player_check = EnemySenseDataWorkGet();
    EnemyControlEntry(obj);
    EnemyBuzzSubObjInit(obj);
    EnemyObjFlagSet(obj, ENEMY_FLAG_BLOOD_ENABLE);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);

    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) {
        EnemyBuzzDataExtract(obj);
    } else {
        ew->first_type = EnemyObjType(obj);
        switch (EnemyObjFirstStatus(obj) & 0xf) {
        case ENEMY_STATUS_DYING:            /* lies on the floor with 1 health; EnemyBuzzControlDown lets it get up */
            EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_DOWN + 1);
            EnemyAnimeSetFrame(obj, -1);
            EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj) - 1.0f);
            ew->round_dir = 1;
            ew->first_down = 1;
            EnemyObjSetStep(obj, EN_BUZZ_STEP_DOWN);
            break;
        case ENEMY_STATUS_DEAD:             /* no scene has one */
            EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_DIE + 1);
            EnemyAnimeSetFrame(obj, -1);
            EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
            ew->round_dir = 1;
            EnemyClDestruct(ew->sub_obj);
            EnemySubObjDestruct(ew->sub_obj);
            ew->sub_obj = 0;
            ew->first_down = 1;
            EnemyClDestruct(obj);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
            EnemyObjFlagReset(obj, ENEMY_FLAG_BLOOD_ENABLE);
            EnemyObjSetStep(obj, EN_BUZZ_STEP_DOWN);
            break;
        }
    }
    ew->speed_control = 1.0f;
    ew->speed_control2 = 0.0f;
}

/* Given to EnemyClConstruct2, so that no collision moves the second object (it shares the Buzz's character). */
static void set_hit_center(sfObj *obj, float *pos)
{
}

/* Makes the second object: an invisible ball with a radius of one meter, its middle one meter below the Buzz. Hits on it were to frighten the
   Buzz, but see HIT_CLOSE_BY. */
// PC 0x004732b0
static void EnemyBuzzSubObjInit(sfObj *obj)
{
    EnemyBuzzWork *ew;
    EnemyBuzzWork2 *ew2;
    sfObj *obj2;

    ew = EnemyObjWork(obj);
    obj2 = EnemySubObjAllocateWithFunc(EnemyBuzzHandle2);
    if (!obj2) {
        EnemyObjCommitSuicide(obj);
        return;
    }
    EnemyObjConstruct(obj2, ENEMY_KIND_BUZZ);
    EnemyObjSetThread(obj2);
    ew->sub_obj = obj2;
    EnemyObjSetChara(obj2, EnemyObjChara(obj));
    ew2 = EnemyObjWorkAllocate(obj2, sizeof(EnemyBuzzWork2));
    EnemyClConstruct2(obj2, 0, set_hit_center, METER(1.0f));
    {
        sgVec4 center = { 0.0f, METER(1.0f), 0.0f, 0.0f };
        EnemyClPartTransSphereCenter(obj2, 0, center);
    }
    EnemyBattleDataConstruct(obj2);
    ew2->original = obj;
    EnemyObjSetMode(obj2, -1);
}

// PC 0x00470a80
void EnemyBuzzHandle(sfObj *obj)
{
    EnemyCondition cond;
    EnemyBuzzWork *ew;

    EnemyObjCommonHandle(obj);
    cond = EnemyObjCondition(obj);
    if (cond == ENEMY_CONDITION_DEAD) {
        EnemyBuzzControlDead(obj);
        EnemyAnimeProcess(obj);
    } else {
        EnemyBuzzControl(obj);
        if (EnemySetLightingOffBySphereHit(obj, 120.0f)) EnemySetLightingOffByFloor(obj);
        EnemyAnimeProcess(obj);
        EnemyClExecMoveCenter(obj);
    }
    EnemySystemPutAway();
    if (EnemyCheckConditionForDraw(obj)) {
        if (EnemyObjMode(obj) != EN_BUZZ_MODE_FALL) {
            EnemyObjCharaDrawNoUpdateZBuffer(obj);
        } else {                            /* falls out of the world and fades */
            ew = EnemyObjWork(obj);
            EnemyObjCharaDrawTransparency(obj, ew->timer);
        }
    } else {
        EnemyObjCharaErase(obj);
    }
}

/* The second object. Its condition was to be DAMAGE for one frame after a hit, but it always stays NORMAL (HIT_CLOSE_BY). */
// PC 0x00470b20
static void EnemyBuzzHandle2(sfObj *obj)
{
    EnemyObjCommonHandle(obj);
    EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDBuzz2Damage, obj);
    EnemyEventSet(0, obj, EnemyEDBuzz2Normal, obj);
    EnemyClExecMove(obj);
    EnemySystemPutAway();
}

/* Does nothing: EnemyBuzzHandle has drawn it already. */
// PC 0x004700d0
void EnemyBuzzDraw(sfObj *obj)
{
    EnemyCheckConditionForDraw(obj);
}

// PC 0x00470b60
void EnemyBuzzDestruct(sfObj *obj)
{
    EnemyBuzzWork *ew;

    EnemySystemPrepare();
    ew = EnemyObjWork(obj);
    if (ew->sub_obj) {
        EnemyEventAnnul(EnemyEDBattleDamageCheck, ew->sub_obj);
        EnemyEventAnnul(0, ew->sub_obj);
        EnemyClDestruct(ew->sub_obj);
        EnemySubObjDestruct(ew->sub_obj);
    }
    EnemySenseDataWorkFree(ew->player_check);
    EnemyBuzzSoundStop(obj);
    EnemySoundTypeRemoveAll(obj);
    EnemySoundTypeControlDestruct(ew->sound_control);
    if (EnemyBattleHP(obj) <= 0.0f && EnemyObjCondition(obj) != ENEMY_CONDITION_DEAD &&
        (EnemyObjAnimeNum(obj) == EN_BUZZ_ANM_DIE || EnemyObjAnimeNum(obj) == EN_BUZZ_ANM_DIE + 1)) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
        EnemyBattleKilledCountUpByLastHitKind(obj);
    }
    /* Not remembered are those that check_increase made, and those that fell out of the world (HIDDEN): such a one is back, as at the
       beginning, when the player comes again. */
    if (EnemyManageCheckTableID(EnemyObjID(obj)) && EnemyObjCondition(obj) != ENEMY_CONDITION_HIDDEN) EnemyBuzzDataPreserve(obj);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

// PC 0x004700e0
void EnemyBuzzDataPreserve(sfObj *obj)
{
    EnemyBuzzWork *ew;
    EnemyManageDataOne *pe;
    int step;
    int substep;

    step = EnemyObjStep(obj);
    substep = EnemyObjSubStep(obj);
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_ERASE) return;
    /* one that has not moved yet is not remembered, so it begins again */
    if ((step == EN_BUZZ_STEP_STAY_ON_CEILING && substep == STAY_GUARD) || (step == EN_BUZZ_STEP_STAY_ON_WALL && substep == WALL_GUARD) ||
        (step == EN_BUZZ_STEP_STAY_ON_FLOOR && substep == STAY_GUARD) || step == EN_BUZZ_STEP_WAIT) return;
    ew = EnemyObjWork(obj);
    if (ew->first_down) return;

    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
    pe->hp = EnemyBattleHP(obj);
    pe->type = ew->first_type;
    /* on its way into the air */
    if ((step == EN_BUZZ_STEP_STAY_ON_CEILING && substep == STAY_TAKE_OFF) || (step == EN_BUZZ_STEP_STAY_ON_WALL && substep == WALL_TAKE_OFF) ||
        (step == EN_BUZZ_STEP_STAY_ON_FLOOR && substep == STAY_TAKE_OFF)) pe->step = EN_BUZZ_STEP_WANDER;
}

/* One that sat goes on sitting; any other that is alive flies about, even if it lay on the floor when the player left. */
// PC 0x00470190
void EnemyBuzzDataExtract(sfObj *obj)
{
    EnemyBuzzWork *ew;
    EnemyManageDataOne *pe;

    ew = EnemyObjWork(obj);
    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    EnemyBattleResetHP(obj, (pe->hp));      /* MATCH: the brackets */
    ew->first_type = pe->type;
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) {
        EnemyBuzzWork *ew = EnemyObjWork(obj);
        EnemyAnimeSetForce(obj, pe->anime);
        EnemyAnimeSetFrame(obj, -1);
        EnemyClDestruct(ew->sub_obj);
        EnemySubObjDestruct(ew->sub_obj);
        ew->sub_obj = 0;
        EnemyClDestruct(obj);
    }
    EnemyManageDataEraseDirect(pe);
    if (EnemyObjStep(obj) > EN_BUZZ_STEP_WANDER) EnemyObjSetStep(obj, EN_BUZZ_STEP_WANDER);
}

/* Called while a Buzz of EN_BUZZ_TYPE_INCREASE is in the lowest half meter of its box: makes one more at that place. With the four that the scene
   places there may be a fifth after 4 seconds, a sixth after 8 and so on, a tenth after 24. The count is of all enemies in the scene, the dead
   ones too: killing them does not bring more. */
// PC 0x004745a0
static void check_increase(sfObj *obj)
{
    int n;
    sfObj *tobj;

    n = EnemyControlNumber();
    if (n < 10 && n - 4 < ftoi(EnemyManageStayTime()) / 4) {
        tobj = EnemyMakeNewObj(0, 0, EnemyObjCharaPos(obj), 0.0f, EN_BUZZ_TYPE_INCREASE << 8, EnemyBuzzHandle, EnemyBuzzConstruct,
                               EnemyBuzzDestruct, EnemyBuzzDraw);
        if (tobj) EnemyObjSetCharaRot(tobj, EnemyObjCharaRot(obj));
    }
}

/* Moves and turns it by one frame, as EnemyObjMode says. The steps set that mode and ew->target, now and then also its speed.
   First it looks for the way: vec leads to target, or past a wall that is in between. The farther that is, the more speed it gains (move_bk), so it
   swings about its target like something on a spring; most modes brake it, and each has a top speed. Then it turns, at a speed that depends on the
   mode too. At the end stand two limits for single rooms. */
// PC 0x00474630
static void EnemyBuzzFlyControl(sfObj *obj)
{
    EnemyBuzzWork *ew;
    float *pos;
    float *ppos;
    sgVec4 vec;
    sgVec4 vec2;
    float *orot;
    sgVec4 rot;
    sgVec4 rot2;
    float dt;
    float d;
    float ds;
    float t;
    int mode;

    ew = EnemyObjWork(obj);
    mode = EnemyObjMode(obj);
    dt = EnemySecondPerFrame();
    switch (mode) {
    case EN_BUZZ_MODE_HOLD:
        sgVectorClear(ew->move_bk);
        return;
    case EN_BUZZ_MODE_SUCK:                 /* the player's head carries it */
        return;
    case EN_BUZZ_MODE_FALL:
        sgVector3Scale(vec, ew->move_bk, dt);
        EnemyClAddMove(obj, vec);
        return;
    }

    pos = EnemyObjCharaCenterPos(obj);
    orot = EnemyObjCharaRot(obj);
    if (ew->target_player != ENEMY_PLAYER_TYPE_NOTHING) ppos = EnemyGetPlayerPos(ew->target_player);
    else ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    d = ppos[1] - METER(4.0f);
    if (ew->target[1] < d) ew->target[1] = d;           /* never higher than 4 m above his feet */
    sgVector3Sub(vec, ew->target, pos);
    if (mode != EN_BUZZ_MODE_TAKE_OFF_FREE && EnemyClCheckHitOnlyWall(0, pos, ew->target)) {        /* a wall: past it, 2 m at most */
        d = sgMathMinF(sgVector3Length(vec), METER(2.0f));
        sgQuatConjugate(rot2, orot);
        sgQuatMulVector(vec2, rot2, vec);
        EnemyCalcRotFrontVector(rot, vec2);
        sgQuatMul(rot, orot, rot);
        EnemyClSetTargetEvadeWall(vec, pos, rot, d);
        sgVector3Sub(vec, vec, pos);
    }
    sgMathNoise1f(&ew->speed_control, &ew->speed_control2, 1.0f, 0.1f, 0.01f, 0.1f, 0.9f);      /* its top speed wavers a little */

    /* vec: where to; d: how much it brakes. Without brakes (WANDER, DIVE, ESCAPE) it swings the widest */
    d = 0.0f;
    switch (mode) {
    case EN_BUZZ_MODE_GATHER:               /* 40 cm before target and 20 cm above it */
        sgVector3Normalize(vec2, vec);
        sgVector3Scale(vec2, vec2, METER(0.4f));
        sgVector3Sub(vec, ew->target, vec2);
        vec[1] -= METER(0.2f);
        sgVector3Sub(vec, vec, pos);
        /* fall through */
    case EN_BUZZ_MODE_HOVER:
    case EN_BUZZ_MODE_ATTACK:
    case EN_BUZZ_MODE_ROUND:
        d = 2.0f;
        break;
    case EN_BUZZ_MODE_TO_WALL:              /* 60 cm in front of the wall */
        sgVector3Scale(vec, ew->wall_normal, 120.0f);
        sgVector3Add(vec, ew->target, vec);
        sgVector3Sub(vec, vec, pos);
        /* fall through */
    case EN_BUZZ_MODE_FLY:
    case EN_BUZZ_MODE_TAKE_OFF:
    case EN_BUZZ_MODE_TAKE_OFF_FREE:
        d = 1.0f;
        break;
    case EN_BUZZ_MODE_LANDING:
        sgVector3Scale(vec, ew->wall_normal, METER(0.1f));
        sgVector3Add(vec, ew->target, vec);
        sgVector3Sub(vec, vec, pos);
        break;
    case EN_BUZZ_MODE_ESCAPE:               /* away from target */
        sgVector3Normalize(vec, vec);
        sgVector3Scale(vec, vec, -METER(2.0f));
        break;
    }

    /* its new speed, move_bk, and from it vec: the move of this frame */
    switch (mode) {
    case EN_BUZZ_MODE_STOP:
        sgVectorClear(ew->move_bk);
        break;
    case EN_BUZZ_MODE_LANDING:              /* straight there, and not beyond */
        sgVector3Scale(vec2, vec, dt);
        sgVector3Scale(ew->move_bk, ew->move_bk, 1.0f / (1.0f + dt));
        sgVector3Add(ew->move_bk, ew->move_bk, vec2);
        d = sgVector3Length(vec);
        ds = sgVector3Length(ew->move_bk) * dt;
        if (d > ds) sgVector3Scale(vec, vec, ds / d);
        break;
    case EN_BUZZ_MODE_DAMAGE:               /* only the push of the hit, which fades; EnemyBuzzControlDamage adds the fall */
        d = sgMathSqrtF(ew->move_bk[0] * ew->move_bk[0] + ew->move_bk[2] * ew->move_bk[2]);
        if (sgMathIsZeroF(d)) t = 0.0f;
        else t = sgMathMaxF(d - METER(8.0f) * dt, 0.0f) / d;
        ew->move_bk[0] *= t;
        ew->move_bk[2] *= t;
        sgVector3Scale(vec, ew->move_bk, dt);
        break;
    default:
        sgVector3Scale(vec, vec, sgMathMinF(5.0f * dt, 1.0f));
        if (d != 0.0f) sgVector3Scale(ew->move_bk, ew->move_bk, 1.0f / (1.0f + d * dt));
        sgVector3Add(ew->move_bk, ew->move_bk, vec);
        d = sgVector3Length(ew->move_bk);
        switch (mode) {
        case EN_BUZZ_MODE_DIVE:             /* ds: the top speed */
            if (EnemyGetPlayerDirDiffXZ(ew->target_player, pos) < 0.0f) {       /* he looks the other way */
                ds = METER(10.0f);
                break;
            }
            /* fall through */
        case EN_BUZZ_MODE_ATTACK:
        case EN_BUZZ_MODE_ROUND:
        case EN_BUZZ_MODE_GATHER:
            ds = EnemyParameterMoveSpeed2(ENEMY_KIND_BUZZ, 0);
            break;
        default:
            ds = EnemyParameterMoveSpeed(ENEMY_KIND_BUZZ, 0);
            break;
        }
        ds *= ew->speed_control;
        if (d > ds) sgVector3Scale(ew->move_bk, ew->move_bk, ds / d);
        sgVector3Scale(vec, ew->move_bk, dt);
        break;
    }
    EnemyClAddMove(obj, vec);

    /* rot: how it wants to stand in the air; d: how fast it turns there, 0: not at all */
    d = 0.0f;
    switch (mode) {
    case EN_BUZZ_MODE_WANDER:               /* where it flies to, but with its head less far up or down */
    case EN_BUZZ_MODE_FLY:
        if (sgVector3Length(ew->move_bk) < 1.0f) break;
        EnemyCalcRotFrontVector(rot, ew->move_bk);
        EnemyQuatCompensateByRotZ(rot, rot);
        EnemyCalcRotFrontHorizontalVector(rot2, vec);
        sgQuatSlerp(rot, rot2, rot, 0.7f);
        d = RAD(270.0f);
        break;
    case EN_BUZZ_MODE_DIVE:
        if (sgVector3Length(ew->move_bk) < 1.0f) break;
        EnemyCalcRotFrontVector(rot, ew->move_bk);
        EnemyQuatCompensateByRotZ(rot, rot);
        EnemyCalcRotFrontHorizontalVector(rot2, vec);
        sgQuatSlerp(rot, rot2, rot, 0.5f);
        d = RAD(360.0f);
        break;
    case EN_BUZZ_MODE_ATTACK:
    case EN_BUZZ_MODE_STOP:
    case EN_BUZZ_MODE_ROUND:
    case EN_BUZZ_MODE_ESCAPE:               /* at the player */
        sgVector3Sub(vec, ppos, pos);
        EnemyCalcRotFrontHorizontalVector(rot, vec);
        d = RAD(180.0f);
        break;
    case EN_BUZZ_MODE_TO_WALL:              /* its feet to the wall */
    case EN_BUZZ_MODE_LANDING:
        if (ew->wall_normal[1] > -COS30) {  /* not a floor */
            sgVu0QuatAdjustToNormal(rot, orot, ew->wall_normal);
            if (ew->wall_normal[1] > COS30) sgQuatMul(rot, rot, (float *)en_quat_rot_x_300);       /* a ceiling */
            d = RAD(60.0f);
            break;
        }
        /* fall through */
    case EN_BUZZ_MODE_HOVER:                /* upright */
    case EN_BUZZ_MODE_TAKE_OFF:
    case EN_BUZZ_MODE_TAKE_OFF_FREE:
        sgVu0QuatAdjustToNormal(rot, orot, (float *)en_vector_unit_y_minus);
        d = RAD(120.0f);
        break;
    case EN_BUZZ_MODE_GATHER:
        sgVector3Sub(vec, ew->target, pos);
        EnemyCalcRotFrontHorizontalVector(rot, vec);
        d = RAD(120.0f);
        break;
    }
    if (d != 0.0f) {
        EnemyQuatLerpLimitAngle(rot, orot, rot, d * dt);
        EnemyObjSetCharaRot(obj, rot);
    }

    if (EnemyObjType(obj) == EN_BUZZ_TYPE_INCREASE) {
        EnemyClLimitMove(obj, pos, (sgAABB *)&limit_pos);
        if (pos[1] > 400.0f) check_increase(obj);
    } else if (EnemyNowStage() == GAME_STAGE_WATER && EnemyNowScene() == 31) {      /* there it cannot fly higher than y = -3200 */
        EnemyClGetMove(obj, vec);
        sgVector3Add(vec2, pos, vec);
        if (vec2[1] < -METER(16.0f)) {
            sgVectorClear(vec);
            vec[1] = -METER(16.0f) - vec2[1];
            EnemyClAddMoveDirect(obj, vec);
            if (ew->move_bk[1] < 0.0f) ew->move_bk[1] = 0.0f;
        }
    }
}

/* Starts an animation; one that plays already goes on. The animations up to EN_BUZZ_ANM_DIE + 1 belong to the model that sits, the others to the
   one that flies, so the model is changed too where that is needed. */
// PC 0x00470240
static void EnemyBuzzAnimeSet(sfObj *obj, int anime)
{
    int oa;

    oa = EnemyObjAnimeNum(obj);
    if (anime == oa) {
        EnemyAnimeStart(obj);
        return;
    }
    if ((anime == EN_BUZZ_ANM_WALL || anime == EN_BUZZ_ANM_WALK) && oa < EN_BUZZ_ANM_FLY) {
        if (EnemyObjAnimeNum(obj) >= 0) EnemyAnimeSetInterWithTime(obj, anime, 0.5f);
        else EnemyAnimeSetForce(obj, anime);
        return;
    }
    if (anime == EN_BUZZ_ANM_TO_CEILING) {
        if (oa >= EN_BUZZ_ANM_FLY) EnemyObjCharaChange(obj, 0, 0, EN_BUZZ_ANM_CEILING);
    } else if (oa < EN_BUZZ_ANM_FLY && anime >= EN_BUZZ_ANM_FLY) {
        EnemyObjCharaChange(obj, 1, 1, EN_BUZZ_ANM_FLY);
    } else if (oa >= EN_BUZZ_ANM_FLY && anime < EN_BUZZ_ANM_FLY) {
        EnemyObjCharaChange(obj, 0, 0, EN_BUZZ_ANM_CEILING);
    }
    EnemyAnimeSetForce(obj, anime);
}

// PC 0x00474f30
static void EnemyBuzzControl(sfObj *obj)
{
    int step;
    EnemyBuzzWork *ew;

    step = EnemyObjStep(obj);
    ew = EnemyObjWork(obj);
    if (ew->attack_step && step != ew->attack_step) {   /* it was interrupted in the middle of an attack */
        EnemyBattleAttackEnd(obj, 0);
        ew->attack_step = 0;
    }

    buzz_jump_table[step](obj);
    EnemyBuzzFlyControl(obj);

    if (EnemyObjCondition(obj) != ENEMY_CONDITION_DYING && EnemyObjCondition(obj) != ENEMY_CONDITION_DEAD) {        /* it recovers, also while it falls */
        EnemyBattleAddHP(obj, EnemyParameterAutoRecover(ENEMY_KIND_BUZZ, 0) * EnemySecondPerFrame());
    }
}

// PC 0x00470c60
static void EnemyBuzzControlInit(sfObj *obj)
{
    EnemyBuzzWork *ew;
    int fs;

    ew = EnemyObjWork(obj);
    EnemyObjCharaCenterPos(obj);
    EnemyObjSetMode(obj, EN_BUZZ_MODE_HOLD);
    if (ew->first_type == EN_BUZZ_TYPE_WAIT) {
        EnemyObjSetStep(obj, EN_BUZZ_STEP_WAIT);
        return;
    }
    fs = EnemyObjFirstStatus(obj) & ENEMY_PLACE_MASK;   /* where the scene has placed it */
    switch (fs) {
    case ENEMY_PLACE_FLOOR:                 /* on the floor. All that are placed there are of EN_BUZZ_TYPE_WAIT, so never */
        EnemyObjSetStep(obj, EN_BUZZ_STEP_STAY_ON_FLOOR);
        break;
    case ENEMY_PLACE_WALL_0:                /* on one of the four walls */
    case ENEMY_PLACE_WALL_90:
    case ENEMY_PLACE_WALL_180:
    case ENEMY_PLACE_WALL_270:
        EnemyObjRotateWithStatus(obj, fs);
        EnemyObjSetStep(obj, EN_BUZZ_STEP_STAY_ON_WALL);
        break;
    case ENEMY_PLACE_CEILING:               /* it is not turned: the animation hangs it there */
        EnemyObjSetStep(obj, EN_BUZZ_STEP_STAY_ON_CEILING);
        break;
    default:                                /* in the air */
        EnemyBuzzSoundStart(obj);
        EnemyObjSetStep(obj, EN_BUZZ_STEP_WANDER);
        break;
    }
}

/* ---------------------------------------------------------------- it sits */

/* Hangs on a ceiling. It wants to take off (f) when somebody has been within 4 m for a moment; farther, if he holds his weapon ready or if a Buzz
   near this one has been hit in the last three seconds; or when a Buzz has died close by. For a GUARD it is 2 m, or 5 m after such a hit. Then up to
   a second passes, timer2, before it lets go. The distances leave out the height. */
// PC 0x00473370
static void EnemyBuzzControlStayOnCeiling(sfObj *obj)
{
    EnemyBuzzWork *ew;
    float *pos;
    float d;
    float dt;
    int f;                                              /* 1: wants to take off */

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ew->target_player = EnemySearchNearestPlayer(pos);
    f = 0;
    EnemyBuzzSetEventDamageCheckOnWall(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyClMovePartChangeSize(obj, METER(0.1f));
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_CEILING);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjSetMode(obj, EN_BUZZ_MODE_HOLD);
        EnemyBuzzGetWallNormal(obj);
        ew->timer2 = sgMathRandF();
        if (ew->first_type == EN_BUZZ_TYPE_GUARD) {
            EnemyObjSetSubStep(obj, STAY_GUARD);
        } else {
            ew->timer = 10.0f * sgMathRandF();
            EnemyObjNextSubStep(obj);
        }
        break;
    case STAY_LOOK:
        d = METER(4.0f);
        if (EnemyIsPlayerFighting(ew->target_player, obj)) d *= 1.5f;
        if (EnemyBuzzCheckDamageInfo(obj)) d *= 2.0f;
        if (HIT_CLOSE_BY(ew)) {
            ew->timer2 = 0.0f;
            f = 1;
        } else if (EnemyPlayerDistanceXZ(obj, ew->target_player) < d) {
            if ((ew->timer -= sgMathRandF()) <= 0.0f) f = 1;
        } else if (EnemyBuzzCheckDeathBlood(obj)) {
            f = 1;
        }
        break;
    case STAY_TAKE_OFF:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_BUZZ_STEP_CAUTION);
        return;
    case STAY_GUARD:
        d = METER(2.0f);
        if (EnemyBuzzCheckDamageInfo(obj)) d *= 2.5f;
        if (EnemyPlayerDistanceXZ(obj, ew->target_player) < d || EnemyBuzzCheckDeathBlood(obj)) f = 1;
        break;
    }

    if (f && (ew->timer2 -= dt) <= 0.0f) {              /* lets itself drop, to 80 cm above the floor */
        sgVec4 vec;
        EnemyMeasureResult mres;
        ew->first_type = EN_BUZZ_TYPE_NORMAL;
        EnemyQuatToVectorY(vec, EnemyObjCharaRot(obj));             /* down: on a ceiling it is not turned */
        sgVector3Scale(ew->move_bk, vec, METER(1.0f));
        if (EnemyMeasureMyFloor(&mres, obj)) {
            sgVectorCopy(ew->target, mres.pos);
            ew->target[1] -= METER(0.8f);
        } else {
            sgVector3Scale(vec, vec, 2.0f);
            sgVector3Add(ew->target, pos, vec);
        }
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_OFF_CEILING);
        EnemyClSetPriority(obj, EN_CL_PRIO_FEATHER);
        EnemyObjSetMode(obj, EN_BUZZ_MODE_TAKE_OFF);
        EnemyBuzzSoundStart(obj);
        EnemyObjSetSubStep(obj, STAY_TAKE_OFF);
    }
}

/* Sits on a wall and crawls about there. This is also the step of one that gets up from the floor (EnemyBuzzControlDown).
   It rests, looks whether somebody is near (the distances are those of EnemyBuzzControlStayOnCeiling) and if not, crawls on for some seconds. A Buzz
   that has died close by makes it take off at any time. A GUARD does not crawl, and stays if a floor lies between its height and
   the player's. */
// PC 0x004736c0
static void EnemyBuzzControlStayOnWall(sfObj *obj)
{
    EnemyBuzzWork *ew;
    float *pos;
    sgVec4 vec;
    sgVec4 tpos;
    sgVec4 tpos2;
    sgVec4 rot;
    sgVec4 quat;
    int f;                                              /* 1: wants to take off */
    int rf;                                             /* what lies ahead: 0 more of the wall, 1 another wall, 2 the end of this one */
    float d;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ew->target_player = EnemySearchNearestPlayer(pos);
    dt = EnemySecondPerFrame();
    f = 0;
    EnemyBuzzSetEventDamageCheckOnWall(obj);
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyClMovePartChangeSize(obj, METER(0.1f));
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_WALL);
        EnemyObjSetMode(obj, EN_BUZZ_MODE_HOLD);
        EnemyBuzzGetWallNormal(obj);
        /* on the floor it counts as DYING: a finishing attack can kill it there, and it does not recover */
        if (ew->wall_normal[1] < -COS45) EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        else EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        sgVu0QuatAdjustToNormal(rot, rot, ew->wall_normal);
        EnemyObjSetCharaRot(obj, rot);
        ew->timer2 = sgMathRandF();
        if (ew->first_type == EN_BUZZ_TYPE_GUARD) {
            EnemyObjSetSubStep(obj, WALL_GUARD);
        } else {
            ew->timer = 1.0f + 3.0f * sgMathRandF();
            EnemyObjNextSubStep(obj);
        }
        break;
    case WALL_REST:
        if (EnemyAnimeIsSynthesizing(obj)) return;
        if ((ew->timer -= dt) <= 0.0f) EnemyObjNextSubStep(obj);
        break;
    case WALL_LOOK:
        d = METER(4.0f);
        if (EnemyIsPlayerFighting(ew->target_player, obj)) d *= 1.5f;
        if (EnemyBuzzCheckDamageInfo(obj)) d *= 2.0f;
        if (EnemyPlayerDistanceXZ(obj, ew->target_player) < d) {
            f = 1;
            break;
        }
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_WALK);
        ew->rotate = sgMathNoise1fSub(RAD(-90.0f), RAD(1.0f)) * dt;
        ew->timer = 1.0f + 3.0f * sgMathRandF();
        EnemyObjNextSubStep(obj);
        /* fall through */
    case WALL_WALK:
        EnemyClStickFloor(obj);
        if ((ew->timer -= dt) < 0.0f) {
            if (sgMathRandF() < 0.3f) EnemyObjSetSubStep(obj, 0);
            else EnemyObjSetSubStep(obj, WALL_LOOK);
            break;
        }

        /* From 30 cm above the wall it looks 60 cm ahead, and from there down: is the wall still there? */
        sgVector3Scale(vec, ew->wall_normal, METER(0.2f));
        sgVector3Add(tpos, pos, vec);
        EnemyQuatToVectorZ(vec, rot);
        sgVector3Scale(vec, vec, 120.0f);
        sgVector3Add(tpos2, tpos, vec);
        rf = 0;
        if (EnemyClCheckHitOnlyWall(0, tpos, tpos2)) {
            rf = 1;
        } else {
            EnemyQuatToVectorY(vec, rot);
            sgVector3Scale(vec, vec, 120.0f);
            sgVector3Add(tpos, tpos2, vec);
            if (!EnemyClCheckHitOnlyWall(0, tpos2, tpos)) rf = 2;
        }

        if (rf) {                           /* it cannot go on there: it turns, from the second frame on at 90 degrees a second */
            if (ew->rotate < 0.0f) ew->rotate = sgMathMaxF(ew->rotate - RAD(60.0f) * dt, RAD(-90.0f) * dt);
            else ew->rotate = sgMathMinF(ew->rotate + RAD(60.0f) * dt, RAD(90.0f) * dt);
        }
        sgQuatFromAxisAngle(quat, sg_vector_unit_y, ew->rotate);
        sgQuatMul(rot, rot, quat);
        EnemyObjSetCharaRot(obj, rot);
        if (rf < 2) {                       /* 30 cm a second; at the end of the wall it only turns */
            EnemyQuatToVectorZ(vec, rot);
            sgVector3Scale(vec, vec, 60.0f * dt);
            EnemyClAddMove(obj, vec);
        }
        break;
    case WALL_TAKE_OFF:                     /* turns upright */
        sgVu0QuatAdjustToNormal(quat, rot, (float *)en_vector_unit_y_minus);
        EnemyQuatLerpLimitAngle(rot, rot, quat, RAD(120.0f) * dt);
        EnemyObjSetCharaRot(obj, rot);
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_BUZZ_STEP_CAUTION);
        return;
    case WALL_GUARD:
        if (EnemyAnimeIsSynthesizing(obj)) return;
        d = METER(2.0f);
        if (EnemyBuzzCheckDamageInfo(obj)) d *= 2.5f;
        if (EnemyPlayerDistanceXZ(obj, ew->target_player) < d) {    /* and no floor between its own height and his */
            sgVectorCopy(tpos, EnemyGetPlayerPos(ew->target_player));
            sgVectorCopy(tpos2, tpos);
            tpos[1] -= METER(0.5f);
            tpos2[1] = pos[1];
            if (!EnemyClCheckHitOnlyWall(0, tpos2, tpos)) f = 1;
        }
        break;
    }

    if (HIT_CLOSE_BY(ew)) {
        ew->timer2 = 0.0f;
        f = 1;
    } else if (EnemyBuzzCheckDeathBlood(obj)) {
        f = 1;
    }

    if (f && (ew->timer2 -= dt) <= 0.0f) {              /* takes off, to 1.2 m away from the wall */
        ew->first_type = EN_BUZZ_TYPE_NORMAL;
        EnemyQuatToVectorY(vec, rot);
        sgVector3Scale(vec, vec, METER(-1.2f));
        sgVector3Add(ew->target, pos, vec);
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_OFF_WALL);
        EnemyClSetPriority(obj, EN_CL_PRIO_FEATHER);
        EnemyObjSetMode(obj, EN_BUZZ_MODE_TAKE_OFF);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyBuzzSoundStart(obj);
        EnemyObjSetSubStep(obj, WALL_TAKE_OFF);
    }
}

/* Sits on the floor, after it has landed there (EnemyBuzzControlToHold); no scene begins with one. The same as on a ceiling, but it takes off
   upwards. */
// PC 0x00473e10
static void EnemyBuzzControlStayOnFloor(sfObj *obj)
{
    EnemyBuzzWork *ew;
    float *pos;
    int f;                                              /* 1: wants to take off */
    float d;
    float dt;
    sgVec4 vec;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ew->target_player = EnemySearchNearestPlayer(pos);
    f = 0;
    EnemyBuzzSetEventDamageCheckOnWall(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyClMovePartChangeSize(obj, METER(0.1f));
        EnemyClLanding(obj, METER(0.2f));
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_FLOOR);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjSetMode(obj, EN_BUZZ_MODE_HOLD);
        EnemyBuzzGetWallNormal(obj);
        ew->timer2 = sgMathRandF();
        if (ew->first_type == EN_BUZZ_TYPE_GUARD) {
            EnemyObjSetSubStep(obj, STAY_GUARD);
        } else {
            ew->timer = 10.0f * sgMathRandF();
            EnemyObjNextSubStep(obj);
        }
        break;
    case STAY_LOOK:
        d = METER(4.0f);
        if (EnemyIsPlayerFighting(ew->target_player, obj)) d *= 1.5f;
        if (EnemyBuzzCheckDamageInfo(obj)) d *= 2.0f;
        if (HIT_CLOSE_BY(ew)) {
            ew->timer2 = 0.0f;
            f = 1;
        } else if (EnemyPlayerDistanceXZ(obj, ew->target_player) < d) {
            if ((ew->timer -= sgMathRandF()) <= 0.0f) f = 1;
        } else if (EnemyBuzzCheckDeathBlood(obj)) {
            f = 1;
        }
        break;
    case STAY_TAKE_OFF:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_BUZZ_STEP_CAUTION);
        return;
    case STAY_GUARD:                        /* never: no scene places a GUARD on the floor */
        d = METER(4.0f);
        if (EnemyBuzzCheckDamageInfo(obj)) d *= 2.5f;
        if (EnemyPlayerDistanceXZ(obj, ew->target_player) < d || EnemyBuzzCheckDeathBlood(obj)) f = 1;
        break;
    }

    if (f && (ew->timer2 -= dt) <= 0.0f) {
        ew->first_type = EN_BUZZ_TYPE_NORMAL;
        EnemyQuatToVectorY(vec, EnemyObjCharaRot(obj));
        sgVector3Scale(vec, vec, METER(-1.2f));
        sgVector3Add(ew->target, pos, vec);
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_OFF_FLOOR);
        EnemyClSetPriority(obj, EN_CL_PRIO_FEATHER);
        EnemyObjSetMode(obj, EN_BUZZ_MODE_TAKE_OFF);
        EnemyBuzzSoundStart(obj);
        EnemyObjSetSubStep(obj, STAY_TAKE_OFF);
    }
}

/* ---------------------------------------------------------------- it flies */

/* Flies about: every few seconds to another point 2 m away, about 1.2 m above the floor. Now and then it hovers on one spot, or it finds a wall and
   sits down there. It looks out for the player only while can_attack is set. That is decided at random for each new point, and in every frame while
   it hovers: seldom while he is healthy (one time in eleven at full health), often when he is weak. */
// PC 0x00470d70
static void EnemyBuzzControlWander(sfObj *obj)
{
    EnemyBuzzWork *ew;
    EnemySenseData *es;
    float *pos;
    float *rot;
    sgVec4 rot2;
    sgVec4 tpos;
    float d;
    float dt;
    EnemyMeasureResult mres;
    float bh;

    ew = EnemyObjWork(obj);
    if (HIT_CLOSE_BY(ew)) {
        EnemyObjSetStep(obj, EN_BUZZ_STEP_ESCAPE);
        return;
    }
    if (EnemyBuzzCheckDeathBlood(obj)) {
        EnemyObjSetStep(obj, EN_BUZZ_STEP_GATHER);
        return;
    }
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    rot = EnemyObjCharaRot(obj);
    ew->target_player = EnemySearchNearestPlayer(pos);
    EnemyBuzzSetEventDamageCheck(obj);
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyClMovePartChangeSize(obj, METER(0.2f));
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_FLY);
        EnemyClSetPriority(obj, EN_CL_PRIO_FEATHER);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjSetMode(obj, EN_BUZZ_MODE_WANDER);
        ew->vertical_accel = ew->move_bk[1] * 0.5f;
        EnemyBuzzSoundStart(obj);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:                                 /* picks a new point: to one side, mostly only a little */
        d = sgMathNoise1fSub(RAD(-90.0f), RAD(5.0f));
        sgQuatFromAxisAngle(rot2, sg_vector_unit_y, d);
        sgQuatMul(rot2, rot2, rot);
        EnemyClSetTargetEvadeWall(tpos, pos, rot2, METER(2.0f));
        if (EnemyMeasureMyFloor(&mres, obj)) {
            bh = sgMathMinF(mres.pos[1], EnemyGetBottomHeightInScene());
            sgMathNoise1f(&tpos[1], &ew->vertical_accel, bh - METER(1.2f), 40.0f, 2.0f, 0.1f, 0.9f);
            bh -= METER(0.8f);
            if (tpos[1] > bh) {
                tpos[1] = bh;
                ew->vertical_accel = 0.0f;
            }
        } else {                            /* no floor below. If Henry is far away it dives at him, and so comes back */
            ew->vertical_accel = 0.0f;
            if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) > METER(10.0f)) {
                EnemyObjSetStep(obj, EN_BUZZ_STEP_DIVE);
                return;
            }
        }
        ew->can_attack = sgMathRandF() * 110.0f > EnemyGetPlayerHPRate(ew->target_player) ? 1 : 0;
        sgVectorCopy(ew->target, tpos);
        ew->timer = 1.0f + 2.0f * sgMathRandF();
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 2:                                 /* flies there */
        if ((ew->timer -= dt) <= 0.0f || EnemyMeasureTargetDist(ew->target, pos) < METER(0.5f)) {
            if (sgMathRandF() < 0.01f) {
                EnemyObjSetMode(obj, EN_BUZZ_MODE_HOVER);
                EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_HOVER);
                ew->timer = 3.0f + 9.0f * sgMathRandF();
                EnemyObjNextSubStep(obj);
            } else {
                if (sgMathRandF() < 0.3f && EnemyPlayerDistanceXZ(obj, ew->target_player) > METER(4.0f)) {
                    sgVector3Add(tpos, pos, ew->move_bk);           /* where it would be in one second */
                    if (EnemyBuzzCheckHoldWall(obj, tpos)) {
                        EnemyObjSetStep(obj, EN_BUZZ_STEP_TO_HOLD);
                        return;
                    }
                }
                EnemyObjPrevSubStep(obj);
            }
        }
        break;
    case 3:                                 /* hovers */
        ew->can_attack = sgMathRandF() * 110.0f > EnemyGetPlayerHPRate(ew->target_player) ? 1 : 0;
        if ((ew->timer -= dt) <= 0.0f) {
            EnemyObjSetMode(obj, EN_BUZZ_MODE_WANDER);
            EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_FLY);
            EnemyObjSetSubStep(obj, 1);
        }
        break;
    }

    if (ew->can_attack) {
        es = ew->player_check;
        es->pos = pos;
        es->rot = rot;
        if (EnemyIsPlayerFighting(ew->target_player, obj)) {
            es->dist_limit = METER(20.0f);
            es->dist_limit2 = METER(10.0f);
        } else {
            es->dist_limit = METER(10.0f);
            es->dist_limit2 = METER(5.0f);
        }
        es->angle_limit = RAD(60.0f);
        es->check_height = METER(1.2f);
        es->type = EN_SENSE_TYPE_SIGHT_OF_PLAYER;
        es->player = ew->target_player;
        EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, EN_BUZZ_STEP_CAUTION);
    }
}

/* Flies to a wall, a floor or a ceiling and sits down there. Wander has already found the place: ew->target and ew->wall_normal. After five seconds
   without success, or when it runs into somebody, it gives up. */
// PC 0x00471240
static void EnemyBuzzControlToHold(sfObj *obj)
{
    EnemyBuzzWork *ew;
    float *pos;
    sgVec4 rot;
    sgVec4 tpos;
    sgVec4 vec;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    EnemyBuzzSetEventDamageCheck(obj);
    switch (EnemyObjSubStep(obj)) {
    case 0:
        /* BUG (original): tpos has no value yet; below, where it gets one, nothing uses it. So whether the Buzz sits down, and where, depends on
           what lies on the stack: if there is no wall on the way to that point the Buzz gives up, if there is one it flies to that wall and not to
           the one that Wander found. After it has given up, the test at the end still changes WANDER to CAUTION if ew->timer is used up, and Wander
           has been counting that down. */
        if (!EnemyBuzzCheckHoldWall(obj, tpos) || EnemyObjType(obj) == EN_BUZZ_TYPE_INCREASE) {
            EnemyObjSetStep(obj, EN_BUZZ_STEP_WANDER);
            break;
        }
        EnemyClMovePartChangeSize(obj, METER(0.2f));
        EnemyQuatToVectorZ(vec, rot);
        sgVector3Scale(vec, vec, METER(2.0f));
        sgVector3Add(tpos, pos, vec);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjSetMode(obj, EN_BUZZ_MODE_TO_WALL);
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_HOVER);
        ew->timer = 5.0f;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:                                 /* flies to a point before the wall */
        sgVector3Scale(vec, ew->wall_normal, METER(0.5f));
        sgVector3Add(tpos, ew->target, vec);
        if (EnemyMeasureTargetDistSq(tpos, pos) < 40.0f * 40.0f) {
            EnemyClMovePartChangeSize(obj, METER(0.1f));
            EnemyObjSetMode(obj, EN_BUZZ_MODE_LANDING);
            EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_HOVER);
            EnemyObjNextSubStep(obj);
        }
        break;
    case 2:                                 /* and then onto it */
        sgVector3Scale(vec, ew->wall_normal, METER(0.1f));
        sgVector3Add(tpos, ew->target, vec);
        if (EnemyMeasureTargetDistSq(tpos, pos) < 6.0f * 6.0f) {
            EnemyBuzzSoundStop(obj);
            EnemyObjSetCharaPos(obj, ew->target);
            if (ew->wall_normal[1] < -COS30) {              /* a floor */
                EnemyObjSetStep(obj, EN_BUZZ_STEP_STAY_ON_FLOOR);
            } else if (ew->wall_normal[1] > COS30) {        /* a ceiling: it stands upright, the animation hangs it there */
                EnemyObjSetMode(obj, EN_BUZZ_MODE_HOLD);
                EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_TO_CEILING);
                sgVector3Sub(vec, sg_vector_zero, ew->wall_normal);
                sgVu0QuatAdjustToNormal(rot, rot, vec);
                EnemyObjSetCharaRot(obj, rot);
                EnemyObjNextSubStep(obj);
            } else {
                EnemyObjSetStep(obj, EN_BUZZ_STEP_STAY_ON_WALL);
            }
        }
        break;
    case 3:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_BUZZ_STEP_STAY_ON_CEILING);
        break;
    }

    if (EnemyObjSubStep(obj) < 2 && ((ew->timer -= dt) <= 0.0f || EnemyClCheckLastCollidePlayer(obj))) {
        EnemyObjSetStep(obj, EN_BUZZ_STEP_CAUTION);
    }
}

/* Has noticed the player, or has just taken off: comes to about a meter before him, hovers there for one to three seconds and begins to circle him.
   If he runs it dives at him at once; if he stands before it and has no weapon ready, one time in four as well. The kind INCREASE never circles: it
   flies away again and comes back. */
// PC 0x004715f0
static void EnemyBuzzControlCaution(sfObj *obj)
{
    EnemyBuzzWork *ew;
    EnemySenseData *es;
    float *pos;
    float *ppos;
    float *rot;
    sgVec4 dir;
    sgVec4 vec;
    sgVec4 tpos;
    float dt;
    float d;
    float d2;

    ew = EnemyObjWork(obj);
    if (HIT_CLOSE_BY(ew)) {
        EnemyObjSetStep(obj, EN_BUZZ_STEP_ESCAPE);
        return;
    }
    pos = EnemyObjCharaCenterPos(obj);
    rot = EnemyObjCharaRot(obj);
    ppos = EnemyGetPlayerPos(ew->target_player);
    dt = EnemySecondPerFrame();
    sgVector3Sub(dir, ppos, pos);
    dir[1] = 0.0f;
    d = sgVector3Length(dir);
    EnemyBuzzSetEventDamageCheck(obj);
    if (EnemyIsPlayerRunning(ew->target_player)) {
        EnemyObjSetStep(obj, EN_BUZZ_STEP_DIVE);
        return;
    }
    switch (EnemyObjSubStep(obj)) {
    case 0:
        if (sgMathRandF() < 0.25f && !EnemyIsPlayerFighting(ew->target_player, obj)) {
            EnemyQuatToVectorZ(vec, rot);
            if (sgVector3DotLocal(vec, dir) / d > COS60) {
                EnemyObjSetStep(obj, EN_BUZZ_STEP_DIVE);
                return;
            }
        }
        EnemyClMovePartChangeSize(obj, METER(0.2f));
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_FLY);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyObjSetMode(obj, EN_BUZZ_MODE_FLY);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:                                 /* flies to him ... */
    case 2:                                 /* ... and hovers when it is within 2 m, until he is more than 3 m away */
        /* the point: 1 m before him, about 1.2 m above his feet and never lower than 80 cm */
        sgVector3Scale(vec, dir, METER(1.0f) / d);
        sgVector3Sub(tpos, ppos, vec);
        tpos[1] = pos[1];
        sgMathNoise1f(&tpos[1], &ew->vertical_accel, ppos[1] - METER(1.2f), 40.0f, 2.0f, 0.1f, 0.9f);
        d2 = ppos[1] - METER(0.8f);
        if (tpos[1] > d2) {
            tpos[1] = d2;
            ew->vertical_accel = 0.0f;
        }
        sgVectorCopy(ew->target, tpos);

        if (EnemyObjSubStep(obj) == 1) {
            if (d <= METER(2.0f)) {
                EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_HOVER);
                EnemyObjSetMode(obj, EN_BUZZ_MODE_HOVER);
                ew->timer = 1.0f + 2.0f * sgMathRandF();
                EnemyObjNextSubStep(obj);
            }
        } else {
            if (d > 600.0f) {
                EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_FLY);
                EnemyObjSetMode(obj, EN_BUZZ_MODE_FLY);
                EnemyObjPrevSubStep(obj);
            }
            if ((ew->timer -= dt) <= 0.0f) {
                if (EnemyObjType(obj) != EN_BUZZ_TYPE_INCREASE) EnemyObjSetStep(obj, EN_BUZZ_STEP_ROUND);
                else EnemyObjSetStep(obj, EN_BUZZ_STEP_ESCAPE);
            }
        }
        break;
    }

    /* has it lost sight of him? */
    es = ew->player_check;
    es->pos = pos;
    es->rot = rot;
    if (EnemyIsPlayerRunning(ew->target_player)) {          /* never: the step has been left above in that case */
        es->dist_limit = METER(20.0f);
        es->dist_limit2 = METER(10.0f);
    } else {
        es->dist_limit = METER(10.0f);
        es->dist_limit2 = METER(5.0f);
    }
    es->angle_limit = RAD(60.0f);
    es->check_height = METER(1.2f);
    es->type = EN_SENSE_TYPE_NOSIGHT_OF_PLAYER;
    es->player = ew->target_player;
    EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, EN_BUZZ_STEP_WANDER);
}

/* Circles the player at one meter until it is in front of his face, then attacks: it pecks if he has his weapon ready, else it sits down on his head
   and sucks. If he has no weapon ready it does not circle longer than three to six seconds, and then pecks if it is not in front of him yet. */
// PC 0x004719f0
static void EnemyBuzzControlRound(sfObj *obj)
{
    EnemyBuzzWork *ew;
    EnemySenseData *es;
    float *pos;
    float *ppos;
    float *rot;
    float *prot;
    sgVec4 vec;
    sgVec4 tpos;
    float dt;
    float rotr;
    float protr;
    float r;
    float d;

    ew = EnemyObjWork(obj);
    if (HIT_CLOSE_BY(ew)) {
        EnemyObjSetStep(obj, EN_BUZZ_STEP_ESCAPE);
        return;
    }
    pos = EnemyObjCharaCenterPos(obj);
    rot = EnemyObjCharaRot(obj);
    ppos = EnemyGetPlayerPos(ew->target_player);
    prot = EnemyGetPlayerRot(ew->target_player);
    dt = EnemySecondPerFrame();
    EnemyBuzzSetEventDamageCheck(obj);
    if (EnemyIsPlayerRunning(ew->target_player)) {
        EnemyObjSetStep(obj, EN_BUZZ_STEP_DIVE);
        return;
    }
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyClMovePartChangeSize(obj, METER(0.2f));
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_HOVER);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyObjSetMode(obj, EN_BUZZ_MODE_ROUND);
        ew->timer2 = 3.0f + 3.0f * sgMathRandF();
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:                                 /* flies round him ... */
    case 2:                                 /* ... and is in front of him: attacks within one and a half seconds */
        /* r: how far round him it still has to go; at most 60 degrees at a time */
        sgVector3Sub(vec, ppos, pos);
        rotr = EnemyVectorToAngle(vec);
        protr = EnemyQuatToAngle(prot);
        r = sgMathAngleRegulateF(protr - rotr + RAD(180.0f));
        d = sgMathAbsF(r);
        if (d < RAD(5.0f)) {
            if (EnemyObjSubStep(obj) == 1) {
                ew->timer = 1.5f * sgMathRandF();
                EnemyObjNextSubStep(obj);
            } else if ((ew->timer -= dt) <= 0.0f) {
                if (EnemyIsPlayerFighting(ew->target_player, obj)) EnemyObjSetStep(obj, EN_BUZZ_STEP_PECK_ATTACK);
                else EnemyObjSetStep(obj, EN_BUZZ_STEP_SUCK_ATTACK);
                return;
            }
        } else if (d > RAD(60.0f)) {
            r = r < 0.0f ? RAD(-60.0f) : RAD(60.0f);
        }
        if ((ew->timer2 -= dt) <= 0.0f && !EnemyIsPlayerFighting(ew->target_player, obj)) {
            if (d < RAD(5.0f)) EnemyObjSetStep(obj, EN_BUZZ_STEP_SUCK_ATTACK);
            else EnemyObjSetStep(obj, EN_BUZZ_STEP_PECK_ATTACK);
            return;
        }

        EnemyAngleToVector(vec, rotr + r);
        sgVector3Scale(vec, vec, METER(1.0f));
        vec[1] = METER(1.2f);
        sgVector3Sub(tpos, ppos, vec);
        sgMathNoise1f(&tpos[1], &ew->vertical_accel, ppos[1] - METER(1.2f), 40.0f, 2.0f, 0.1f, 0.9f);
        d = ppos[1] - METER(0.8f);
        if (tpos[1] > d) {
            tpos[1] = d;
            ew->vertical_accel = 0.0f;
        }
        sgVectorCopy(ew->target, tpos);
        break;
    }

    /* has it lost sight of him? */
    es = ew->player_check;
    es->pos = pos;
    es->rot = rot;
    if (EnemyIsPlayerRunning(ew->target_player)) {          /* never: the step has been left above in that case */
        es->dist_limit = METER(20.0f);
        es->dist_limit2 = METER(10.0f);
    } else {
        es->dist_limit = METER(10.0f);
        es->dist_limit2 = METER(5.0f);
    }
    es->angle_limit = RAD(60.0f);
    es->check_height = METER(1.2f);
    es->type = EN_SENSE_TYPE_NOSIGHT_OF_PLAYER;
    es->player = ew->target_player;
    EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, EN_BUZZ_STEP_WANDER);
}

/* ---------------------------------------------------------------- attacks */

/* Flies straight at the player's head and hurts him when it hits him; then it flies away. It keeps that up for seven seconds, and looks whether it
   can still see him only after the first two. If he gets his weapon ready it breaks off. */
// PC 0x00471de0
static void EnemyBuzzControlDive(sfObj *obj)
{
    EnemyBuzzWork *ew;
    EnemySenseData *es;
    float *pos;
    float *ppos;
    float dt;

    ew = EnemyObjWork(obj);
    if (HIT_CLOSE_BY(ew)) {
        EnemyObjSetStep(obj, EN_BUZZ_STEP_ESCAPE);
        return;
    }
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ew->target_player);
    dt = EnemySecondPerFrame();
    EnemyBuzzSetEventDamageCheck(obj);
    if (EnemyIsPlayerFighting(ew->target_player, obj)) {
        EnemyObjSetStep(obj, EN_BUZZ_STEP_CAUTION);
        return;
    }
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyClMovePartChangeSize(obj, METER(0.2f));
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_FLY);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyObjSetMode(obj, EN_BUZZ_MODE_DIVE);
        ew->timer = 7.0f;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:
        if ((ew->timer -= dt) <= 0.0f) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjSetStep(obj, EN_BUZZ_STEP_WANDER);
            return;
        }

        sgVectorCopy(ew->target, ppos);
        ew->target[1] -= METER(1.8f);
        switch (EnemyBattleAttackStart(obj, 0, BAK_BUZZ_DIVE, EnemyParameterAttackPoint(ENEMY_KIND_BUZZ, 0, 3), -1.0f, SF_CLD_TYPE_SPHERE, 0)) {
        case 1:
            ew->attack_step = EN_BUZZ_STEP_DIVE;
            break;
        case 2:
            if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                EnemyBattleAttackEnd(obj, 0);
                ew->attack_step = 0;
                EnemyObjSetStep(obj, EN_BUZZ_STEP_ESCAPE);
                return;
            }
            EnemyBattleAttackChangePos(obj, 0, pos, 60.0f);
            break;
        }
        break;
    }

    if (ew->timer > 5.0f) return;
    es = ew->player_check;
    es->pos = pos;
    es->rot = EnemyObjCharaRot(obj);
    if (EnemyIsPlayerFighting(ew->target_player, obj)) {    /* never: the step has been left above in that case */
        es->dist_limit = METER(20.0f);
        es->dist_limit2 = METER(10.0f);
    } else {
        es->dist_limit = METER(10.0f);
        es->dist_limit2 = METER(5.0f);
    }
    es->angle_limit = RAD(60.0f);
    es->check_height = METER(1.2f);
    es->type = EN_SENSE_TYPE_NOSIGHT_OF_PLAYER;
    es->player = ew->target_player;
    EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, EN_BUZZ_STEP_WANDER);
}

/* Lets go of the player's head, if it sits there. */
// PC 0x004702e0
static void release_bone(sfObj *obj)
{
    sgBone *bone;
    bone = EnemyObjGetCharaRoot(obj);
    sgBoneSetParent(bone, 0);
    EnemyClSetPriority(obj, EN_CL_PRIO_FEATHER);
    EnemyClSetType(obj, EN_CL_TYPE_NORMAL);
}

/* Sits down on Henry's head and sucks: that costs him some health at once and more as long as the animation lasts. He gets rid of it by getting his
   weapon ready. Eileen is never sucked, but pecked. */
// PC 0x00472020
static void EnemyBuzzControlSuckAttack(sfObj *obj)
{
    EnemyBuzzWork *ew;
    float *pos;
    float *ppos;
    sgVec4 vec;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ew->target_player);
    dt = EnemySecondPerFrame();
    EnemyBuzzSetEventDamageCheck(obj);
    switch (EnemyObjSubStep(obj)) {
    case 0:
        if (ew->target_player != ENEMY_PLAYER_TYPE_PLAYER) {
            EnemyObjSetStep(obj, EN_BUZZ_STEP_PECK_ATTACK);
            return;
        }
        EnemyClMovePartChangeSize(obj, METER(0.2f));
        EnemyObjSetMode(obj, EN_BUZZ_MODE_ATTACK);
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_HOVER);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        ew->timer2 = 7.0f;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:                                 /* flies to his head: seven seconds to get there */
        if ((ew->timer2 -= dt) <= 0.0f || HIT_CLOSE_BY(ew)) {
            EnemyObjSetStep(obj, EN_BUZZ_STEP_ESCAPE);
            return;
        }
        if (EnemyIsPlayerInDamage(ew->target_player)) {
            EnemyObjSetStep(obj, EN_BUZZ_STEP_PECK_ATTACK);
            return;
        }
        sgVectorCopy(ew->target, ppos);
        ew->target[1] -= METER(1.8f);

        if (EnemyClCheckLastCollidePlayer(obj) || EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER) < 60.0f) {   /* it is there */
            sgBone *bone;
            sgBone *hbone;
            sgVec4 rot;
            EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
            EnemyClIgnorePlayerMove(obj);
            EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
            EnemyObjSetMode(obj, EN_BUZZ_MODE_SUCK);
            EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_SUCK);
            bone = EnemyObjGetCharaRoot(obj);
            hbone = sfCharacterBone(EnemyGetPlayerCharacter(ew->target_player), PLAYER_BONE_HEAD);
            ppos = sgBoneAbsTrans(hbone);
            pos = sgBoneAbsTrans(bone);
            sgVector3Sub(vec, ppos, pos);
            sgQuatConjugate(rot, EnemyGetPlayerRot(ew->target_player));
            sgQuatMulVector(vec, rot, vec);
            ew->rotate = sgVu0Atan(vec);
            sgQuatFromAxisAngle(rot, sg_vector_unit_y, ew->rotate);
            sgQuatMulVector(vec, rot, suck_pos);
            sgBoneSetParent(bone, hbone);
            sgBoneSetLocalTrans(bone, vec);
            sgBoneSetLocalRot(bone, rot);

            if (EnemyBattleAttackStart(obj, 0, BAK_BUZZ_BLOODSUCK, EnemyParameterAttackPoint(ENEMY_KIND_BUZZ, 0, 1), 0.0f, SF_CLD_TYPE_SPHERE, 1)) {
                EnemyBattleAttackChangePos(obj, 0, pos, METER(0.4f));
            }
            ew->attack_step = EN_BUZZ_STEP_SUCK_ATTACK;
            EnemyObjNextSubStep(obj);
        }
        break;
    case 2:                                 /* did that first bite hit him? */
        if (EnemyBattleAttackResult(obj, 0) == GB_HIT_RES_NONE) {
            EnemyBattleAttackEnd(obj, 0);
            ew->attack_step = 0;
            EnemyObjSetStep(obj, EN_BUZZ_STEP_ESCAPE);
            return;
        }
        EnemyBattleAttackEnd(obj, 0);
        ew->attack_step = 0;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 3:                                 /* sucks. PlayerBattleDamageBuzzBloodsuck lets the blood splash */
        if (HIT_CLOSE_BY(ew)) {
            EnemyObjSetStep(obj, EN_BUZZ_STEP_ESCAPE);
            return;
        }
        if (EnemyIsPlayerFighting(ew->target_player, obj)) {
            /* BUG (original): EnemyClExistPlayerMove is missing. Until the Buzz has fled or has been hit once, it does not collide with him,
               and PECK_ATTACK, which waits for that, only flies through him for three seconds. */
            release_bone(obj);
            EnemyObjSetStep(obj, EN_BUZZ_STEP_CAUTION);
            return;
        }
        EnemyBattleAttackSetDamageDirect(EnemyParameterAttackPoint(ENEMY_KIND_BUZZ, 0, 2) * dt);
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_BUZZ_STEP_ESCAPE);
        break;
    }
}

/* Flies at the player's head and pecks once when it touches him. After three seconds without touching him it gives up. */
// PC 0x004723c0
static void EnemyBuzzControlPeckAttack(sfObj *obj)
{
    EnemyBuzzWork *ew;
    float *pos;
    float *ppos;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ew->target_player);
    dt = EnemySecondPerFrame();
    EnemyBuzzSetEventDamageCheck(obj);
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyClMovePartChangeSize(obj, METER(0.2f));
        EnemyObjSetMode(obj, EN_BUZZ_MODE_ATTACK);
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_HOVER);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        ew->timer2 = 3.0f;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:
        if ((ew->timer2 -= dt) <= 0.0f || HIT_CLOSE_BY(ew)) {
            EnemyObjSetStep(obj, EN_BUZZ_STEP_ESCAPE);
            return;
        }
        sgVectorCopy(ew->target, ppos);
        ew->target[1] -= METER(1.8f);
        if (EnemyClCheckLastCollidePlayer(obj)) {       /* from now on it goes through him; EnemyBuzzControlEscape ends that */
            EnemyClIgnorePlayerMove(obj);
            EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_PECK);
            EnemyObjNextSubStep(obj);
        }
        break;
    case 2:                                 /* pecks; it can hurt from frame 5 of the animation on */
        sgVectorCopy(ew->target, ppos);
        ew->target[1] -= METER(1.8f);
        if (EnemyAnimeNowFrame(obj) >= 5) {
            switch (EnemyBattleAttackStart(obj, 0, BAK_BUZZ_PECK, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, 0)) {
            case 1:
                ew->attack_step = EN_BUZZ_STEP_PECK_ATTACK;
                break;
            case 2:
                if (EnemyBattleAttackResult(obj, 0)) {
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_step = 0;
                    EnemyObjSetStep(obj, EN_BUZZ_STEP_ESCAPE);
                    return;
                }
                EnemyBattleAttackChangePos(obj, 0, pos, METER(0.4f));
                break;
            }
        }
        if (EnemyAnimeIsEnd(obj)) {
            EnemyBattleAttackEnd(obj, 0);
            ew->attack_step = 0;
            EnemyObjSetStep(obj, EN_BUZZ_STEP_ESCAPE);
        }
        break;
    }
}

/* ---------------------------------------------------------------- flight, and where one has died */

/* Flies away from the nearest player, backwards. When a wall comes in its way it turns and flies along it for two meters. After five to ten seconds
   at the latest it wanders again. */
// PC 0x00472600
static void EnemyBuzzControlEscape(sfObj *obj)
{
    EnemyBuzzWork *ew;
    float *pos;
    float *rot;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 trot;
    float dt;
    int lr;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    rot = EnemyObjCharaRot(obj);
    dt = EnemySecondPerFrame();
    EnemyBuzzSetEventDamageCheck(obj);
    if (EnemyBuzzCheckDeathBlood(obj)) {
        EnemyObjSetStep(obj, EN_BUZZ_STEP_GATHER);
        return;
    }
    switch (EnemyObjSubStep(obj)) {
    case 0:
        release_bone(obj);
        EnemyClExistPlayerMove(obj);
        EnemyClMovePartChangeSize(obj, METER(0.2f));
        EnemyObjSetMode(obj, EN_BUZZ_MODE_ESCAPE);
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_ESCAPE);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        ew->target_player = EnemySearchNearestPlayer(pos);
        ew->timer = 5.0f + 5.0f * sgMathRandF();
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:
        sgVectorCopy(ew->target, EnemyGetPlayerEyePos(ew->target_player));
        sgVector3Scale(vec, ew->move_bk, 0.5f);
        sgVector3Add(tpos, pos, vec);
        if (EnemyClCheckHitOnlyWall(0, pos, tpos)) {    /* in half a second it would be at a wall */
            lr = EnemyClWhichRoundRightOrLeft(pos, ew->target, METER(1.5f));
            if (lr < 0) sgQuatMul(trot, (float *)en_quat_rot_y_90, rot);
            else sgQuatMul(trot, (float *)en_quat_rot_y_270, rot);
            EnemyClSetTargetEvadeWall(ew->target, pos, trot, METER(2.0f));
            EnemyObjSetMode(obj, EN_BUZZ_MODE_FLY);
            EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_FLY);
            EnemyObjNextSubStep(obj);
        }
        break;
    case 2:
        if (EnemyMeasureTargetDistSq(ew->target, pos) < 100.0f * 100.0f) EnemyObjSetStep(obj, EN_BUZZ_STEP_WANDER);
        break;
    }
    if ((ew->timer -= dt) <= 0.0f) EnemyObjSetStep(obj, EN_BUZZ_STEP_WANDER);
}

/* Flies to where another one has died, and stays there for 10 to 30 seconds. When it sees somebody it goes for him (CAUTION): can_attack is drawn in
   every frame here, so that does not take long even while he is healthy. */
// PC 0x00472880
static void EnemyBuzzControlGather(sfObj *obj)
{
    EnemyBuzzWork *ew;
    EnemySenseData *es;
    float *pos;
    float dt;
    int id;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    dt = EnemySecondPerFrame();
    if (HIT_CLOSE_BY(ew)) {
        EnemyObjSetStep(obj, EN_BUZZ_STEP_ESCAPE);
        return;
    }
    EnemyBuzzSetEventDamageCheck(obj);
    switch (EnemyObjSubStep(obj)) {
    case 0:
        id = EnemyBuzzCheckDeathBlood(obj);
        if (!id) {
            EnemyObjSetStep(obj, EN_BUZZ_STEP_WANDER);
            return;
        }
        EnemyCommunicationGetPos(id, ew->target);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_FLY);
        EnemyObjSetMode(obj, EN_BUZZ_MODE_GATHER);
        ew->timer = 10.0f + 20.0f * sgMathRandF();
        EnemyObjNextSubStep(obj);
        break;
    case 1:                                 /* flies there; the time counts already */
        if (EnemyMeasureTargetDistXZSq(ew->target, pos) <= 80.0f * 80.0f) {
            EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_HOVER);
            EnemyObjNextSubStep(obj);
        }
        /* fall through */
    case 2:                                 /* hovers */
        if ((ew->timer -= dt) <= 0.0f) {
            ew->target[1] -= METER(1.2f);
            EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_FLY);
            EnemyObjSetMode(obj, EN_BUZZ_MODE_TAKE_OFF);
            ew->timer = 2.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case 3:                                 /* rises for two seconds */
        if ((ew->timer -= dt) <= 0.0f) {
            EnemyObjSetStep(obj, EN_BUZZ_STEP_WANDER);
            return;
        }
        break;
    }

    ew->target_player = EnemySearchNearestPlayer(pos);
    ew->can_attack = sgMathRandF() * 110.0f > EnemyGetPlayerHPRate(ew->target_player) ? 1 : 0;
    if (ew->can_attack) {
        es = ew->player_check;
        es->pos = pos;
        es->rot = EnemyObjCharaRot(obj);
        if (EnemyIsPlayerFighting(ew->target_player, obj)) {
            es->dist_limit = METER(20.0f);
            es->dist_limit2 = METER(10.0f);
        } else {
            es->dist_limit = METER(10.0f);
            es->dist_limit2 = METER(5.0f);
        }
        es->angle_limit = RAD(60.0f);
        es->check_height = METER(1.2f);
        es->type = EN_SENSE_TYPE_SIGHT_OF_PLAYER;
        es->player = ew->target_player;
        EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, EN_BUZZ_STEP_CAUTION);
    }
}

/* ---------------------------------------------------------------- hurt, down, dead */

/* Three places where a Buzz must not lie on the floor of the map. Returns 0 if it is at none of them, or at the one where it is only pushed aside;
   1 if it is kept at a height of its own; 2 if it has to fall through. */
// PC 0x00470310
static int check_floor(sfObj *obj)
{
    float *pos = EnemyObjCharaPos(obj);
    sgVec4 move;

    if (EnemyNowStage() == GAME_STAGE_WATER && EnemyNowScene() == 32) {
        if (pos[1] >= -200.0f && pos[1] < -150.0f && pos[0] < 1500.0f && pos[2] > 100.0f) {
            EnemyClSetType(obj, EN_CL_TYPE_THROUGH_WALL);
            sgVectorClear(move);
            move[1] = -170.0f - pos[1];
            EnemyClAddMoveDirect(obj, move);
            return 1;
        }
    }
    if (EnemyNowStage() == GAME_STAGE_BUILDING && EnemyNowScene() == 27) {
        if (pos[1] >= 6100.0f && pos[1] <= 6180.0f && pos[2] < -1450.0f) return 2;
        if (pos[1] >= 350.0f && pos[1] <= 420.0f && pos[2] < 1500.0f) {
            sgVectorClear(move);            /* half a meter in every frame, until it is out of there */
            move[2] = 100.0f;
            EnemyClAddMoveDirect(obj, move);
        }
    }
    return 0;
}

/* It has been hit: the push throws it back, it falls, crashes onto the floor and lies there (DOWN). A wall stops it. If there is no floor, or one
   that cannot hold it (EnemyMapPolygonCanCatch), it falls out of the world.
   round_dir is chosen here; with 1 it can get up again. The more health it has left the likelier that is, and never less than one time in three. */
// PC 0x00472b40
static void EnemyBuzzControlDamage(sfObj *obj)
{
    EnemyBuzzWork *ew;
    float *pos;
    sgVec4 vec;
    sgVec4 nom;
    sgVec4 rot;
    sgVec4 trot;
    EnemyMeasureResult mres;
    EnemyClHitResult *cres = NULL;
    float dt;
    float d;
    int rv;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0: {
        EnemyBattleDamage bd;
        release_bone(obj);
        EnemyClExistPlayerMove(obj);
        EnemyClMovePartChangeSize(obj, METER(0.1f));
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyObjSetMode(obj, EN_BUZZ_MODE_DAMAGE);
        ew->first_type = EN_BUZZ_TYPE_NORMAL;
        EnemyBuzzSoundStop(obj);
        EnemyCommunicationSet(obj, ENEMY_KIND_BUZZ, ENEMY_COM_DAMAGE, pos, METER(10.0f), 3.0f);
        EnemyBattleDamageSynthesize(&bd, obj);
        if (EnemyBattleDamageSoundType(bd.kind) == 0) EnemySoundCallT(obj, SE_BUZZ_DAMAGE_L);
        else EnemySoundCallT(obj, SE_BUZZ_DAMAGE);

        /* the push, sideways ten times as strong as up or down; ew->target is a rotation in this step: it looks where the hit went */
        sgVector3Scale(ew->move_bk, bd.dir, 2.0f * bd.shock);
        ew->move_bk[0] += bd.dir[0] * bd.shock * 18.0f;
        ew->move_bk[2] += bd.dir[2] * bd.shock * 18.0f;
        EnemyCalcRotFrontVector(ew->target, bd.dir);

        EnemyBattleReduceHP(obj, bd.damage);
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_DAMAGE);
        if (sgMathRandF() * 150.0f < 50.0f + EnemyBattleHPRate(obj)) ew->round_dir = 1;
        else ew->round_dir = 0;
        EnemyObjNextSubStep(obj);
        return;
    }
    case DAMAGE_FALL:
    case DAMAGE_CRASH:
        if (pos[1] > METER(1.0f) + EnemyGetAbyssHeightInScene()) {
            EnemyClSetType(obj, EN_CL_TYPE_THROUGH_ALL);
            EnemyObjSetMode(obj, EN_BUZZ_MODE_FALL);
            EnemyObjSetSubStep(obj, DAMAGE_LOST);
            ew->timer = 0.0f;
            goto end;
        }
        ew->move_bk[1] += 1568.0f * dt;     /* gravity: 7.84 m a second faster every second */
        /* fall through */
    case DAMAGE_CRASH_HIGH:
        if (EnemyMeasureMyFloor(&mres, obj)) {          /* turns level with the floor below */
            sgVu0QuatAdjustToNormal(trot, ew->target, mres.normal);
            EnemyQuatLerpLimitAngle(rot, rot, trot, RAD(90.0f) * dt);
            EnemyObjSetCharaRot(obj, rot);
        }

        /* what will it hit in this frame? */
        sgVector3Scale(vec, ew->move_bk, dt);
        d = sgVector3NormalizeLen(vec, vec);
        sgVector3Scale(vec, vec, d + METER(0.1f));
        sgVector3Add(vec, pos, vec);
        cres = EnemyClHitResultTmpNew();
        if (EnemyClCheckHitOnlyWall(cres, pos, vec)) {
            EnemyClHitResultGetNormal(cres, nom);
            if (nom[1] < -COS45) {          /* the floor */
                rv = check_floor(obj);
                if (rv) {
                    if (EnemyObjSubStep(obj) == DAMAGE_FALL) {
                        if (rv == 2) {
                            EnemyClSetType(obj, EN_CL_TYPE_THROUGH_ALL);
                            EnemyObjSetMode(obj, EN_BUZZ_MODE_FALL);
                            EnemyObjSetSubStep(obj, DAMAGE_LOST);
                            ew->timer = 0.0f;
                            goto end;
                        }
                        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_CRASH + ew->round_dir);
                        EnemySoundCallTX(obj, SE_BUZZ_CRASH);
                        EnemyObjSetSubStep(obj, DAMAGE_CRASH_HIGH);
                    } else if (EnemyAnimeIsEnd(obj)) {
                        EnemyObjSetStep(obj, EN_BUZZ_STEP_DOWN);
                    }
                } else if (EnemyObjSubStep(obj) == DAMAGE_FALL) {
                    if (EnemyMapPolygonCanCatch(EnemyClHitResultPolygon(cres))) {
                        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_CRASH + ew->round_dir);
                        EnemySoundCallTX(obj, SE_BUZZ_CRASH);
                        EnemyObjNextSubStep(obj);
                    } else {
                        EnemyClSetType(obj, EN_CL_TYPE_THROUGH_ALL);
                        EnemyObjSetMode(obj, EN_BUZZ_MODE_FALL);
                        EnemyObjSetSubStep(obj, DAMAGE_LOST);
                        ew->timer = 0.0f;
                        goto end;
                    }
                } else if (EnemyAnimeIsEnd(obj)) {
                    if (mres.exist && EnemyMapPolygonCanCatch(mres.poly)) {
                        EnemyObjSetStep(obj, EN_BUZZ_STEP_DOWN);
                    } else {
                        EnemyClSetType(obj, EN_CL_TYPE_THROUGH_ALL);
                        EnemyObjSetMode(obj, EN_BUZZ_MODE_FALL);
                        EnemyObjSetSubStep(obj, DAMAGE_LOST);
                        ew->timer = 0.0f;
                    }
                    goto end;
                }
            }
            sgVectorClear(ew->move_bk);
        }
end:
        if (cres) EnemyClHitResultTmpDelete(cres);
        break;
    case DAMAGE_LOST:                       /* timer: how far it has faded; after half a second it is gone */
        if ((ew->timer += 2.0f * dt) >= 1.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
            EnemyObjCommitSuicide(obj);
        } else {
            ew->move_bk[1] += 1568.0f * dt;
        }
        break;
    }
    EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDBuzzAdditionalDamage, obj);
}

/* It lies on the floor, struggles and rests by turns. Each time one of the two is over, it may die or get up. Without health it dies; but one shot
   down in the air has always regained a little while it fell (EnemyBuzzControl). With health, one that can get up (round_dir) does so four times out
   of five and crawls away over the floor; one that cannot dies one time in ten. */
// PC 0x00473030
static void EnemyBuzzControlDown(sfObj *obj)
{
    EnemyBuzzWork *ew;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0: {
        EnemyMeasureResult mres;
        EnemyClMovePartChangeSize(obj, METER(0.1f));
        EnemyObjSetMode(obj, EN_BUZZ_MODE_DAMAGE);
        if (EnemyMeasureMyFloor(&mres, obj)) sgVectorCopy(ew->wall_normal, mres.normal);
        else sgVectorCopy(ew->wall_normal, (float *)en_vector_unit_y_minus);
        ew->move_bk[1] = 0.0f;
        EnemyClSetPriority(obj, EN_CL_PRIO_LIGHT);
        ew->timer = 3.0f + 7.0f * sgMathRandF();
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) ew->timer = 0.0f;       /* never: EnemyBuzzHandle runs no steps for a dead one */
        else EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        if (EnemyBattleHP(obj) <= 0.0f) EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_DIE + ew->round_dir);
        else EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_DOWN + ew->round_dir);
        EnemyObjNextSubStep(obj);
        break;
    }
    case DOWN_STRUGGLE:
    case DOWN_REST:
        if ((ew->timer -= dt) <= 0.0f || ew->finish_count >= 2) {
            if (EnemyBattleHP(obj) <= 0.0f || (!ew->round_dir && sgMathRandF() < 0.1f)) {
                ew->first_down = 0;
                EnemyBuzzSetDie(obj);
                return;
            }
            if (ew->round_dir && sgMathRandF() < 0.8f) {
                ew->first_down = 0;
                EnemyClSetType(obj, EN_CL_TYPE_NORMAL);
                EnemyObjSetStep(obj, EN_BUZZ_STEP_STAY_ON_WALL);
                return;
            }
            ew->timer = 1.0f + 3.0f * sgMathRandF();
            if (EnemyObjSubStep(obj) == DOWN_STRUGGLE) {
                EnemyAnimeStop(obj);
                EnemyObjNextSubStep(obj);
            } else {
                EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_DOWN + ew->round_dir);
                EnemyObjPrevSubStep(obj);
            }
        }
        break;
    }

    switch (check_floor(obj)) {
    case 1:
        break;
    default:
        if (EnemyClStickFloor(obj)) EnemyClFreeFall(obj);
        break;
    }
    EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDBuzzAdditionalDamageDown, obj);
}

static void EnemyBuzzControlDead(sfObj *obj)
{
}

/* EN_BUZZ_TYPE_WAIT: waits on the floor until somebody is within 3.2 m, and takes off upwards through whatever is above it. */
// PC 0x00474110
static void EnemyBuzzControlWait(sfObj *obj)
{
    EnemyBuzzWork *ew;
    float *pos;
    sgVec4 vec;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ew->target_player = EnemySearchNearestPlayer(pos);
    EnemyBuzzSetEventDamageCheckOnWall(obj);
    EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyClMovePartChangeSize(obj, METER(0.1f));
        EnemyClLanding(obj, METER(0.2f));
        EnemyClSetType(obj, EN_CL_TYPE_THROUGH_ALL);
        EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_FLOOR);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjSetMode(obj, EN_BUZZ_MODE_HOLD);
        EnemyBuzzGetWallNormal(obj);
        EnemyObjNextSubStep(obj);
        break;
    case 1:
        if (EnemyPlayerDistanceXZ(obj, ew->target_player) < METER(3.2f)) {
            ew->first_type = EN_BUZZ_TYPE_NORMAL;
            EnemyQuatToVectorY(vec, EnemyObjCharaRot(obj));
            sgVector3Scale(vec, vec, METER(-1.2f));
            sgVector3Add(ew->target, pos, vec);
            EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_OFF_FLOOR);
            EnemyClSetPriority(obj, EN_CL_PRIO_FEATHER);
            EnemyObjSetMode(obj, EN_BUZZ_MODE_TAKE_OFF_FREE);
            EnemyBuzzSoundStart(obj);
            EnemyObjNextSubStep(obj);
        }
        break;
    case 2:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL);
            EnemyObjSetStep(obj, EN_BUZZ_STEP_CAUTION);
        }
        break;
    }
}

/* ---------------------------------------------------------------- what the steps share */

/* Finds the wall, floor or ceiling it sits on: looks farther and farther away until there is one. */
// PC 0x00470490
static void EnemyBuzzGetWallNormal(sfObj *obj)
{
    EnemyBuzzWork *ew;
    float *pos;
    float d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    d = 4.0f;
    while (!EnemyClGetWallNormal(ew->wall_normal, pos, d)) d += METER(0.1f);
}

/* Returns 1 if there is a wall on the way to `target` where it can sit down: flat for 20 cm around, and of a material that
   holds it. Then ew->target and ew->wall_normal are set to that place. */
// PC 0x00470500
static int EnemyBuzzCheckHoldWall(sfObj *obj, float *target)
{
    EnemyBuzzWork *ew;
    EnemyClHitResult *cres;
    float *pos;
    sgVec4 tpos;
    sgVec4 nom;
    int r;

    r = 0;
    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    cres = EnemyClHitResultTmpNew();
    if (EnemyClCheckHitOnlyWall(cres, pos, target)) {
        EnemyClHitResultGetPos(cres, tpos);
        EnemyClHitResultGetNormal(cres, nom);
        if (EnemyClCheckTargetSpace(tpos, nom, METER(0.2f), 1.0f) >= 2) {
            sgVectorCopy(ew->target, tpos);
            sgVectorCopy(ew->wall_normal, nom);
            r = 1;
        }
    }
    EnemyClHitResultTmpDelete(cres);
    return r;
}

/* It dies. For ten seconds this makes the Buzzes within 7 m take off or, if they wander or flee, come to the place (EnemyBuzzCheckDeathBlood). */
// PC 0x004705e0
static void EnemyBuzzSetDie(sfObj *obj)
{
    EnemyBuzzWork *ew;
    float *pos;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyCommunicationSet(obj, ENEMY_KIND_BUZZ, ENEMY_COM_DEAD, pos, METER(7.0f), 10.0f);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
    EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_DIE + ew->round_dir);
    if (!check_floor(obj)) EnemyEffectSetBloodPool(pos, METER(0.5f));
    EnemyObjFlagReset(obj, ENEMY_FLAG_BLOOD_ENABLE);
    if (ew->sub_obj) {
        EnemyEventAnnul(EnemyEDBattleDamageCheck, ew->sub_obj);
        EnemyEventAnnul(0, ew->sub_obj);
        EnemyClDestruct(ew->sub_obj);
        EnemySubObjDestruct(ew->sub_obj);
    }
    ew->sub_obj = 0;
    EnemyClDestruct(obj);
    EnemyBattleKilledCountUpByLastHitKind(obj);
    ew->first_down = 0;
}

/* Not 0 if a Buzz within 10 m has been hit in the last three seconds. */
// PC 0x00470690
static int EnemyBuzzCheckDamageInfo(sfObj *obj)
{
    return EnemyCommunicationSearch(ENEMY_KIND_BUZZ, ENEMY_COM_DAMAGE, EnemyObjCharaCenterPos(obj));
}

/* Not 0 if a Buzz within 7 m has died in the last ten seconds; the number is for EnemyCommunicationGetPos. */
// PC 0x004706b0
static int EnemyBuzzCheckDeathBlood(sfObj *obj)
{
    return EnemyCommunicationSearch(ENEMY_KIND_BUZZ, ENEMY_COM_DEAD, EnemyObjCharaCenterPos(obj));
}

static void EnemyBuzzSoundStart(sfObj *obj)
{
    EnemySoundTypeEntry(obj, EN_SOUND_TYPE_BUZZ);
}

static void EnemyBuzzSoundStop(sfObj *obj)
{
    EnemySoundTypeRemove(obj, EN_SOUND_TYPE_BUZZ);
}

static void EnemyBuzzSetEventDamageCheck(sfObj *obj)
{
    EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_BUZZ_STEP_DAMAGE);
}

/* For the steps in which it sits. As a rule a hit makes it fall (DAMAGE), but one that sits on the floor lies down at once. */
// PC 0x00473260
static void EnemyBuzzSetEventDamageCheckOnWall(sfObj *obj)
{
    EnemyBuzzWork *ew;

    ew = EnemyObjWork(obj);
    if (ew->wall_normal[1] < -COS45 && EnemyObjMode(obj) != EN_BUZZ_MODE_TAKE_OFF) {
        EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDBuzzDamageOnWall, obj);
    } else {
        EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_BUZZ_STEP_DAMAGE);
    }
}

/* Hit again while it falls. Until it has touched the floor, round_dir is chosen again. */
// PC 0x004706d0
static void EnemyEDBuzzAdditionalDamage(void *obj, int result)
{
    EnemyBuzzWork *ew;
    EnemyBattleDamage bd;
    sgVec4 vec;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    if (BattleAttackIsFinish(bd.kind)) {    /* never: a finishing attack only counts on one that is DYING (regist_damage in en_battle.c) */
        bd.damage = EnemyBattleHP(obj);
        EnemySoundCallFinishT(obj, SE_BUZZ_DIE);
    } else if (EnemyBattleDamageSoundType(bd.kind) == 0) {
        EnemySoundCallTR(obj, SE_BUZZ_DAMAGE_L, 0.5f);
    } else {
        EnemySoundCallT(obj, SE_BUZZ_DAMAGE);
    }
    EnemyBattleReduceHP(obj, bd.damage);
    sgVector3Scale(vec, bd.dir, 2.0f * bd.shock);
    vec[1] = 0.0f;
    sgVector3Add(ew->move_bk, ew->move_bk, vec);
    if (EnemyObjSubStep(obj) < DAMAGE_CRASH) {
        if (sgMathRandF() * 150.0f < 50.0f + EnemyBattleHPRate(obj)) ew->round_dir = 1;
        else ew->round_dir = 0;
    }
}

/* Hit while it lies on the floor. A finishing attack kills it at once; any other makes it lie longer, and the second one that it takes without having
   any health left kills it as well (finish_count). */
// PC 0x004707f0
static void EnemyEDBuzzAdditionalDamageDown(void *obj, int result)
{
    EnemyBuzzWork *ew;
    EnemyBattleDamage bd;
    sgVec4 vec;

    ew = EnemyObjWork(obj);
    ew->timer += 2.0f + 5.0f * sgMathRandF();
    EnemyBattleDamageSynthesize(&bd, obj);
    if (BattleAttackIsFinish(bd.kind)) {
        EnemyBuzzSetDie(obj);
        bd.damage = EnemyBattleHP(obj);
        EnemySoundCallFinishT(obj, SE_BUZZ_DIE);
    } else {
        sgVector3Scale(vec, bd.dir, 2.0f * bd.shock);
        vec[1] = 0.0f;
        sgVector3Add(ew->move_bk, ew->move_bk, vec);
        if (EnemyBattleDamageSoundType(bd.kind) == 0) EnemySoundCallTR(obj, SE_BUZZ_DAMAGE_L, 0.5f);
        else EnemySoundCallT(obj, SE_BUZZ_DAMAGE);
    }
    if (EnemyBattleHP(obj) <= 0.0f) {
        ew->first_down = 0;
        ew->finish_count++;
    }
    EnemyBattleReduceHP(obj, bd.damage);
    if (!EnemyObjCheckAndSetStepChangeFlag(obj) && !BattleAttackIsFinish(bd.kind)) {
        if (EnemyBattleHP(obj) <= 0.0f) {
            EnemyBuzzAnimeSet(obj, EN_BUZZ_ANM_DIE + ew->round_dir);
            EnemyClSetType(obj, EN_CL_TYPE_THROUGH_CHARA);
        }
        EnemyClMovePartChangeSize(obj, METER(0.1f));
        EnemyObjSetMode(obj, EN_BUZZ_MODE_DAMAGE);
        EnemyObjSetStep(obj, EN_BUZZ_STEP_DOWN);
        EnemyObjSetSubStep(obj, DOWN_STRUGGLE);
    }
}

/* Hit while it sits on the floor: it lies down, and can get up again if it has health left; a finishing attack kills it. */
// PC 0x00470970
static void EnemyEDBuzzDamageOnWall(void *obj, int result)
{
    EnemyBuzzWork *ew;
    EnemyBattleDamage bd;
    sgVec4 vec;

    ew = EnemyObjWork(obj);
    ew->round_dir = 1;
    EnemyBattleDamageSynthesize(&bd, obj);
    if (BattleAttackIsFinish(bd.kind)) {
        EnemyBuzzSetDie(obj);
        bd.damage = EnemyBattleHP(obj);
        EnemySoundCallFinishT(obj, SE_BUZZ_DIE);
    } else {
        sgVector3Scale(vec, bd.dir, 2.0f * bd.shock);
        vec[1] = 0.0f;
        sgVector3Add(ew->move_bk, ew->move_bk, vec);
        EnemySoundCallT(obj, SE_BUZZ_DAMAGE);
    }
    EnemyBattleReduceHP(obj, bd.damage);
    if (!EnemyObjCheckAndSetStepChangeFlag(obj)) EnemyObjSetStep(obj, EN_BUZZ_STEP_DOWN);
}

/* These two are for the second object. The first to come sets the step change flag, so Normal does nothing after Damage. */
// PC 0x00470a40
static void EnemyEDBuzz2Damage(void *obj, int result)
{
    if (!EnemyObjCheckAndSetStepChangeFlag(obj)) EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
}

// PC 0x00470a60
static void EnemyEDBuzz2Normal(void *obj, int result)
{
    if (!EnemyObjCheckAndSetStepChangeFlag(obj)) EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
}
