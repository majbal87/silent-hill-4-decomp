/* sh4/game/enemy/killer/en_killer_last.c: the last fight. Two enemies: Walter Sullivan (EnemyKillerLast..., ENEMY_STATUS_BOSS) and his real body, a
   giant at the back of the room (EnemyKillerBody..., ENEMY_STATUS_EVENT_2).
   First (the steps ..._I) nothing hurts Walter. The player has to push the eight spears of the Holy Mother into the body: each one throws Walter down
   (EVENT2). With the eighth (EVENT3) hits begin to hurt him, and from then on he fights in earnest (APPROACH to BACKSTEP).
   Every frame EnemyKillerLastHandle runs one step (killl_jump_table, EnemyKillerLastStep). */
#include "en_killer.h"
#include "gamemain.h"
#include "en_hit_effect.h"
#include "game_effect.h"
#include "game_event.h"

#define EV_LAST_FIGHT 1903                  /* events. Before this one both do nothing */
#define SPEAR_DIST METER(6.0f)              /* so near to the body he watches that the player does not use a spear */

/* what the body does */
enum { KLB_ANM_NORMAL, KLB_ANM_ROAR, KLB_ANM_NORMAL_MAX = 5, KLB_ANM_SPEAR1 = 7, KLB_ANM_SPEAR2, KLB_ANM_DAMAGE };
enum { KLB_STEP_NORMAL, KLB_STEP_DAMAGE };
#define KLB_BONE_CHEST 10

/* Walter's sub steps (EnemyObjSubStep). The names begin with the step's, without its _I: READY_I and READY share theirs. A step begins with
   ENEMY_SUB_STEP_BEGIN; only BACKSTEP, when it has raised the gun, starts READY at READY_SHOOT, and INTERVAL starts DASH at DASH_RUN. DAMAGE begins
   with DAMAGE_STAGGER or DAMAGE_DIE */
#define ROUND_PICK_GOAL           1
#define ROUND_WALK                2
#define ATTACK_STRIKE             1
#define ATTACK_HIT                2         /* he has hit the player */
#define ATTACK_IN_EVENT           3         /* ATTACK_I: an event has begun: this strike no longer hurts, and he strikes again after it */
#define READY_RAISE               1
#define READY_AIM                 2
#define READY_SHOOT               3
#define READY_HURTS               4         /* the shot can still hurt */
#define READY_HIT                 5         /* it has hit something */
#define READY_MISSED              6
/* READY_LOWER...: he lets the gun down, because ... */
#define READY_LOWER               7         /* ... the player has turned his back; READY_I also: he dodges, or it is enough */
#define READY_LOWER_OUT           8         /* ... the player is no longer before him, or more than 15 m away */
#define READY_LOWER_FINISH        9         /* ... the player is dead */
#define READY_UNSEEN              10        /* the player has turned his back during the shot */
#define READY_LOWER_DODGED        11        /* ... the player has dodged and is near; this and the next two only in READY */
#define READY_LOWER_DONE          12        /* ... it is enough */
#define READY_LOWER_THREAT        13        /* ... the player, close to him, charges or makes a strong attack */
#define WARP_BEHIND               1         /* to a place behind the player's back */
#define WARP_BEFORE               2         /* to one on this side of the player */
#define BLOW_TURN                 1
#define BLOW_HIT                  2         /* he has hit the player; BLOW_I does not use it */
#define EVENT1_LIE                1
#define EVENT1_GET_UP             2
#define EVENT2_FALL               1
#define EVENT2_LIE                2
#define EVENT2_GET_UP             3
#define EVENT3_FALL_U             1         /* U: on his back, D: on his face */
#define EVENT3_LIE_U              2
#define EVENT3_GET_UP             3         /* from both */
#define EVENT3_FALL_D             4
#define EVENT3_LIE_D              5
#define APPROACH_WALK             1
#define DASH_RUN                  1
#define DASH_BLOW                 2         /* the turn, as in BLOW */
#define DASH_REST                 3         /* catches his breath */
#define CAUTION_TURN              1
#define INTERVAL_RUN              1
#define INTERVAL_STOP             2         /* stops running: goes over to the walk, turning to the player */
#define INTERVAL_TURN_FIRST       3         /* the first stride: he does not decide yet */
#define INTERVAL_TURN             4
#define BACKSTEP_JUMP             1         /* nothing hits him */
#define BACKSTEP_LAND             2
#define BACKSTEP_RAISE_SHOOT      3         /* raises the gun and shoots at once */
#define BACKSTEP_REST             4
#define BACKSTEP_RAISE_AIM        5         /* raises it, then AIM */
#define BACKSTEP_AIM              6         /* waits until a shot can hit */
#define DAMAGE_STAGGER            0         /* the same number as ENEMY_SUB_STEP_BEGIN */
#define DAMAGE_DIE                1         /* no health is left */
#define DAMAGE_FALL               2
#define DAMAGE_FALLEN             3         /* the sound of the fall has been heard */
#define FINISH_WALK_FIRST         1         /* the first stride: he does not shoot yet */
#define FINISH_WALK               2
#define FINISH_SHOOT              3
#define BODY_NORMAL_MOVE          1         /* the body, step NORMAL: goes on with its movement; the step's beginning picks one */

static void EnemyKillerLastControl(sfObj *obj);
static void EnemyKillerLastControlRoundI(sfObj *obj);
static void EnemyKillerLastControlAttackI(sfObj *obj);
static void EnemyKillerLastControlReadyI(sfObj *obj);
static void EnemyKillerLastControlWarpI(sfObj *obj);
static void EnemyKillerLastControlBlowI(sfObj *obj);
static void EnemyKillerLastControlEvent1(sfObj *obj);
static void EnemyKillerLastControlEvent2(sfObj *obj);
static void EnemyKillerLastControlEvent3(sfObj *obj);
static void EnemyKillerLastControlApproach(sfObj *obj);
static void EnemyKillerLastControlAttack(sfObj *obj);
static void EnemyKillerLastControlReady(sfObj *obj);
static void EnemyKillerLastControlBlow(sfObj *obj);
static void EnemyKillerLastControlDash(sfObj *obj);
static void EnemyKillerLastControlCaution(sfObj *obj);
static void EnemyKillerLastControlInterval(sfObj *obj);
static void EnemyKillerLastControlBackStep(sfObj *obj);
static void EnemyKillerLastControlDamage(sfObj *obj);
static void EnemyKillerLastControlFinish(sfObj *obj);
static void EnemyKillerLastControlDead(sfObj *obj);
static void EnemyKillerLastSetEventDamageCheck(sfObj *obj);
static int EnemyKillerLastCheckWeaponHit(sfObj *obj);
static int EnemyKillerLastCheckBack(sfObj *obj);
static void EnemyEDKillerLastDamage(void *obj);
static void EnemyKillerLastRevival(sfObj *obj);
static void EnemyKillerBodyAnimeSet(sfObj *obj, int anime);
static void EnemyKillerBodyControlNormal(sfObj *obj);
static void EnemyKillerBodyControlDamage(sfObj *obj);
static void EnemyKillerBodyAnimeChangeHook(sfObj *obj);
static void EnemyKillerBodyDamage(void);
static int EnemyKillerLastDamageIsEffective(void);
static void EnemyKillerDead(sfObj *obj);

static const float shoot_wait[5] = { 3.0f, 3.0f, 2.0f, 1.5f, 1.0f };      /* so long he aims, by the game's level */
static const sgVec4 dead_body_pos = { 0.0f, 0.0f, -2600.0f, 0.0f };       /* where the body is */
static const sgVec4 base_pos = { 0.0f, 0.0f, -2000.0f, 0.0f };            /* Walter walks about here, before it */

static sfObj *boss_body;                    /* 0: it is not there */

/* 1: the fight has not begun */
static int check_flag_wait(void) { return !EVENT_FLAG_CHECK(EV_LAST_FIGHT); }

// XBOX 0x000ac1d0 PC 0x004a7720
void EnemyKillerLastConstruct(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    EnemyManageEntryType etype;

    EnemyObjConstruct(obj, ENEMY_KIND_KILLER);
    etype = EnemyManageEntry(obj);
    EnemyObjCharaConstruct(obj, KLL_MODEL, KLL_MODEL);
    EnemyObjSetParameterType(obj, KIL_PARAM_LAST);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyKillerLastWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_KILLER, KIL_PARAM_LAST), EnemyParameterEndurance(ENEMY_KIND_KILLER, KIL_PARAM_LAST));
    EnemyObjSetCenterHeight(obj, METER(1.0f));
    EnemyObjSetTargetHeight(obj, METER(1.5f));
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_HEAVY, EN_CL_TYPE_NORMAL_H, METER(0.5f));
    EnemyKillerSetHit(obj);
    ew->search = EnemySearchDataAllocate(ENEMY_PATH_DETAIL);
    EnemyAnimeConstruct(obj, EN_KIL_ANM_NT);
    EnemyKillerSubConstruct(obj);
    EnemyControlEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) EnemyKillerLastDataExtract(obj);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
    sfCharacterSetLightingOff(EnemyObjChara(obj), 1);
    sfCharacterSetLightingAllOff(EnemyObjChara(obj), 1);
    ew->super_armor_count = 0;
    ew->super_armor_wait = 0.0f;
    ew->revenge = 0;
    EnemyObjSetStep(obj, KLL_STEP_ROUND_I);
}

// XBOX 0x000ae130 PC 0x004a9780
void EnemyKillerLastHandle(sfObj *obj)
{
    if (check_flag_wait()) return;
    EnemyObjCommonHandle(obj);
    EnemyKillerLastControl(obj);
    EnemyAnimeProcess(obj);
    EnemyKillerSubMove(obj);
    EnemyClFreeFall(obj);
    EnemyClExecMoveCenter(obj);
    EnemySystemPutAway();
    if (EnemyCheckConditionForDraw(obj)) {
        EnemyObjCharaDraw(obj);
        EnemyKillerWeaponDraw(obj);
    } else {
        EnemyObjCharaErase(obj);
        EnemyKillerWeaponHidden(obj);
    }
}

// XBOX 0x000a9a90 PC 0x004a4e20
void EnemyKillerLastDraw(sfObj *obj)
{
    EnemyObjDrawCommonHandle(obj);
    EnemyKillerSubDraw(obj);
    EnemySystemPutAway();
}

// XBOX 0x000a9ab0 PC 0x004a4e40
void EnemyKillerLastDestruct(sfObj *obj)
{
    EnemyKillerLastWork *ew;

    EnemyKillerSubDestruct(obj);
    ew = EnemyObjWork(obj);
    EnemySearchDataDestruct(ew->search);
    EnemyObjDestruct(obj);
}

// XBOX 0x00079b40 PC 0x004a4e70
void EnemyKillerLastDataPreserve(sfObj *obj)
{
    EnemyManageDataOne *pe;

    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
    pe->hp = EnemyBattleHP(obj);
}

// XBOX 0x000a9ae0 PC 0x004a4ea0
void EnemyKillerLastDataExtract(sfObj *obj)
{
    EnemyManageDataOne *pe;

    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    EnemyBattleResetHP(obj, (pe->hp));
    EnemyManageDataEraseDirect(pe);
}

/* target: the next point on the way to target_pos, or target_pos itself where there is no way (then 0) */
// XBOX 0x000a9b20 PC 0x004a4ee0
static int search_path(sfObj *obj, float *target)
{
    EnemyKillerLastWork *ew;
    EnemySearchPoint *esp;
    sgVec4 pos;

    ew = EnemyObjWork(obj);
    sgVectorCopy(target, ew->target_pos);
    EnemyObjGetCharaPos(obj, pos);
    pos[1] -= METER(0.2f);
    target[1] = pos[1];
    esp = EnemySearchPointTmpAllocate();
    if (!EnemySearchPath(ew->search, esp, pos, target)) return 0;
    if (!EnemySearchPathGetTargetPoint(ew->search, esp, pos, METER(0.5f), METER(2.0f))) return 0;
    EnemySearchPointGetPos(esp, target);
    return 1;
}

/* 0.8 to 1; an inline function of its own surely stood here */
static __inline float wait_rate(void) { float r = (0.8f + 0.2f * sgMathRandF()); return r; }

// XBOX 0x000a9bc0 PC 0x004a4f90
static void set_shoot_wait(sfObj *obj)
{
    EnemyKillerLastWork *ew;

    ew = EnemyObjWork(obj);
    ew->timer = wait_rate() * shoot_wait[EnemyActionLevelNow()];
}

static void (*killl_jump_table[KLL_STEP_MAX])(sfObj *) = {
    EnemyKillerLastControlRoundI, EnemyKillerLastControlAttackI, EnemyKillerLastControlReadyI, EnemyKillerLastControlWarpI,
    EnemyKillerLastControlBlowI, EnemyKillerLastControlEvent1, EnemyKillerLastControlEvent2, EnemyKillerLastControlEvent3,
    EnemyKillerLastControlApproach, EnemyKillerLastControlAttack, EnemyKillerLastControlReady, EnemyKillerLastControlBlow,
    EnemyKillerLastControlDash, EnemyKillerLastControlCaution, EnemyKillerLastControlInterval, EnemyKillerLastControlBackStep,
    EnemyKillerLastControlDamage, EnemyKillerLastControlFinish, EnemyKillerLastControlDead
};

// XBOX 0x000ae070 PC 0x004a96d0
static void EnemyKillerLastControl(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    EnemyKillerBodyWork *bw;                /* not among the prototype's locals */
    int step;
    float dt;

    ew = EnemyObjWork(obj);
    EnemyKillerLastSetEventDamageCheck(obj);
    dt = EnemySecondPerFrame();
    if ((ew->super_armor_wait += dt) >= 1.6f) {
        ew->super_armor_wait = 0.0f;
        if (--ew->super_armor_count < 0) ew->super_armor_count = 0;
    }
    bw = EnemyObjWork(boss_body);
    if (EVENT_FLAG_CHECK(EVENT_LAST_FIGHT_START) && bw->spear_num < 0) {
        bw->spear_num = 0;
        EnemyObjSetStep(obj, KLL_STEP_EVENT1);
    }
    step = EnemyObjStep(obj);
    killl_jump_table[step](obj);
    EnemyKillerHeadControl(obj);
    EnemyKillerHandControl(obj);
}

/* ---------------------------------------------------------------- before the spears are in the body */

/* walks about before the body */
// XBOX 0x000ac320 PC 0x004a7870
static void EnemyKillerLastControlRoundI(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    sgVec4 trot;
    float dt;
    float d;
    float df;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(PLAYER);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyKillerHeadControlStart(obj);
        EnemyKillerHandControlEnd(obj);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
        EnemySearchPathReset(ew->search);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case ROUND_PICK_GOAL:                   /* to the other side of base_pos */
        sgVectorCopy(tpos, (float *)base_pos);
        tpos[1] -= METER(0.2f);
        sgVector3Sub(vec, tpos, pos);
        vec[1] = 0.0f;
        sgVectorNormalize(vec, vec);
        sgQuatFromAxisAngle(trot, sg_vector_unit_y, RAD(60) * sgMathRandFs());
        sgQuatMulVector(vec, trot, vec);
        sgVector3Scale(vec, vec, METER(3.0f));
        sgVector3Add(ew->target_pos, tpos, vec);
        EnemyClCheckRepelWallLine(ew->target_pos, tpos, EN_CL_POLY_ANY);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case ROUND_WALK:
        search_path(obj, tpos);
        d = dt * RAD(90);
        if (EnemyClCheckLastCollideMap(obj)) d *= 4.0f;
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, d);
        EnemyObjSetCharaRot(obj, rot);
        d = EnemyPlayerDistanceXZ(obj, PLAYER);
        sgVector3Sub(vec, ppos, pos);
        df = EnemyCalcDirDiff(vec, rot);
        if (EnemyIsPlayerInEvent()) {
            if (EnemyKillerCheckShootRange(obj)) EnemyObjSetStep(obj, KLL_STEP_READY_I);
        } else if (d < METER(2.0f) && df >= COS60 && EnemyAnimeFrameRatio(obj) > 0.8f) {
            EnemyObjSetStep(obj, KLL_STEP_ATTACK_I);
        } else if (EnemyMeasureTargetDistXZ((float *)dead_body_pos, ppos) < SPEAR_DIST && EnemyDoPlayerHaveSpear()) {
            if (d < METER(1.0f)) EnemyObjSetStep(obj, KLL_STEP_BLOW_I);
            else EnemyObjSetStep(obj, KLL_STEP_WARP_I);
        } else if (EnemyKillerCheckShootRange(obj) && (EnemyIsPlayerFighting(PLAYER, obj) == EN_FIGHT_THIS ||
                   EnemyMeasureTargetDistXZ((float *)dead_body_pos, ppos) < SPEAR_DIST || EnemyDoPlayerHaveSpear())) {
            EnemyObjSetStep(obj, KLL_STEP_READY_I);
        } else if (EnemyMeasureTargetDistXZ(pos, ew->target_pos) < 120.0f) {
            EnemyObjPrevSubStep(obj);
        }
        break;
    }
    if (EnemyKillerLastCheckWeaponHit(obj)) EnemyObjSetStep(obj, KLL_STEP_WARP_I);
}

/* strikes with the pipe */
// XBOX 0x000ac650 PC 0x004a7c20
static void EnemyKillerLastControlAttackI(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    float *pos;
    float *ppos;
    sgVec4 vec;
    float dt;
    float d;
    float df;
    int sf;                                 /* the pipe hurts from this frame ... */
    int ef;                                 /* ... to this one */
    sfCldPart *pcp;
    sgSphere *psp;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    ppos = EnemyGetPlayerPos(PLAYER);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyKillerHeadControlStart(obj);
        EnemyKillerHandControlEnd(obj);
        sgVector3Sub(vec, ppos, pos);
        d = sgSquareSum2(vec[0], vec[2]);
        df = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
        if (df > 0.0f && sgMathSqrtF(d) < METER(1.6f) && EnemyObjAnimeNum(obj) != EN_KIL_ANM_PIPEA) {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_PIPEA);
            ew->attack_kind = BAK_KILLER_PIPE;
        } else {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_PIPEB);
            ew->attack_kind = BAK_KILLER_PIPE_ST;
        }
        EnemySoundCallFixT(obj, SE_KILLER_VOICE2);
        EnemyObjNextSubStep(obj);
        break;
    case ATTACK_STRIKE:
    case ATTACK_HIT:
        if (EnemyIsPlayerInEvent()) {
            EnemyBattleAttackEnd(obj, 0);
            ew->attack_kind = BAK_NOTHING;
            EnemyObjSetSubStep(obj, ATTACK_IN_EVENT);
        }
        /* fall through */
    case ATTACK_IN_EVENT:
        if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_PIPEA) {
            sf = 30;
            ef = 50;
        } else {
            sf = 78;
            ef = 102;
        }
        if (ew->attack_kind && EnemyAnimeNowFrame(obj) >= sf) {
            switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE)) {
            case EN_ATTACK_START_NEW:
            case EN_ATTACK_START_GOES_ON:
                pcp = EnemyBattleAttackGetCld(obj, 0);
                sfCldPartSetParent(pcp, EnemyObjGetCharaBone(obj, KIL_BONE_WEAPON_R));
                psp = &sfCldPartLocalBody(pcp)->sphere;
                sgVectorClear(psp->center);
                psp->radius = 120.0f;
                psp->center[2] = 120.0f;
                EnemyBattleAttackUpdate(obj, 0);
                if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                    ew->revenge = 0;
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_kind = BAK_NOTHING;
                    EnemyObjSetSubStep(obj, ATTACK_HIT);
                }
                break;
            }
        }
        if (EnemyAnimeNowFrame(obj) > ef) {
            if (EnemyKillerLastCheckWeaponHit(obj)) {
                EnemyObjSetStep(obj, KLL_STEP_WARP_I);
                break;
            }
            if (ew->attack_kind) {
                EnemyBattleAttackEnd(obj, 0);
                ew->attack_kind = BAK_NOTHING;
            }
        }
        if (EnemyAnimeIsEndSoon(obj, 0.5f)) {
            EnemyBattleAttackEnd(obj, 0);
            d = EnemyPlayerDistanceXZ(obj, PLAYER);
            if (EnemyKillerCanFinish(obj)) {
                EnemyObjSetStep(obj, KLL_STEP_FINISH);
            } else if (EnemyObjSubStep(obj) == ATTACK_IN_EVENT) {
                EnemyObjSetSubStep(obj, ENEMY_SUB_STEP_BEGIN);
            } else if (EnemyObjSubStep(obj) == ATTACK_HIT) {
                if (d < METER(1.0f) && EnemyDoPlayerHaveSpear() && EnemyMeasureTargetDistXZ((float *)dead_body_pos, ppos) < SPEAR_DIST) {
                    EnemyObjSetStep(obj, KLL_STEP_BLOW_I);
                } else {
                    EnemyObjSetStep(obj, KLL_STEP_ROUND_I);
                }
            } else {
                if (d < METER(1.0f) && (EnemyDoPlayerHaveSpear() || sgMathRandF() < 0.3f)) EnemyObjSetStep(obj, KLL_STEP_BLOW_I);
                else if (d < METER(2.0f)) EnemyObjSetSubStep(obj, ENEMY_SUB_STEP_BEGIN);
                else EnemyObjSetStep(obj, KLL_STEP_ROUND_I);
            }
        }
        break;
    }
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, PLAYER, pos, dt * RAD(45));
}

/* aims and shoots; stops when the player turns his back on him for a while */
// XBOX 0x000ac9e0 PC 0x004a7fe0
static void EnemyKillerLastControlReadyI(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    float *pos;
    float *ppos;
    sgVec4 rot;
    sgVec4 vec;
    float dt;
    float d;
    float df;
    int f;
    int ns;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    ppos = EnemyGetPlayerPos(PLAYER);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        if (EnemyKillerCanFinish(obj)) {
            EnemyObjSetStep(obj, KLL_STEP_FINISH);
            return;
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyKillerHeadControlStart(obj);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL1);
        EnemyKillerLeftHandControlStart(obj);
        EnemyKillerReload(obj);
        EnemySoundCallFixT(obj, SE_KILLER_VOICE1);
        EnemyObjNextSubStep(obj);
        break;
    case READY_RAISE:
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, dt * RAD(30));
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyAnimeIsEnd(obj)) {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL2);
            EnemySoundCallFixTX(obj, SE_REVOLVER_READY);
            set_shoot_wait(obj);
            ew->timer2 = 0.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case READY_AIM:                         /* in the last tenth of a second he no longer follows the player */
        if (ew->timer >= 0.1f) EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, dt * RAD(5));
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyIsPlayerInEvent()) {
            if (ew->timer < 1.0f) ew->timer = 1.0f;
            EnemyKillerHandControlRestart(obj);
            ew->timer2 = 0.0f;
            break;
        }
        if ((ew->timer -= dt) <= 0.0f || EnemyKillerLastCheckWeaponHit(obj)) {
            EnemyObjNextSubStep(obj);
            break;
        }
        sgVector3Sub(vec, ppos, pos);
        d = sgSquareSum2(vec[0], vec[2]);
        if (d > METER(2.0f) * METER(2.0f) && ew->timer >= 0.1f && ew->timer - dt < 0.1f) EnemyKillerHandControlWait(obj);
        if (d > METER(15.0f) * METER(15.0f)) {
            EnemyKillerHandControlEnd(obj);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
            EnemyObjSetSubStep(obj, READY_LOWER_OUT);
            break;
        }
        df = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
        if (df < COS75) {
            EnemyKillerHandControlEnd(obj);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
            EnemyObjSetSubStep(obj, READY_LOWER_OUT);
            break;
        }
        if (EnemyGetPlayerDirDiff(PLAYER, pos) < -COS30 && EnemyMeasureTargetDistXZ((float *)dead_body_pos, ppos) > SPEAR_DIST) {
            ew->timer2 += dt;
            if (ew->timer2 >= 0.5f + sgMathRandF()) {
                EnemyKillerHandControlEnd(obj);
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
                EnemyObjSetSubStep(obj, READY_LOWER);
                break;
            }
        } else {
            ew->timer2 = 0.0f;
        }
        if (EnemyIsPlayerAvoiding(PLAYER)) {
            EnemyKillerHandControlEnd(obj);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
            EnemyObjSetSubStep(obj, READY_LOWER);
        }
        break;
    case READY_SHOOT:
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL3);
        EnemyKillerShoot(obj, KIL_HAND_L, BAK_KILLER_SHOOT);
        ew->timer = 0.1f;
        ew->timer2 = 0.0f;
        EnemyObjNextSubStep(obj);
        break;
    case READY_HURTS:
        if (EnemyBattleAttackResult(obj, 0)) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjSetSubStep(obj, READY_HIT);
        } else if ((ew->timer -= dt) <= 0.0f) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjSetSubStep(obj, READY_MISSED);
        }
        /* fall through */
    case READY_HIT:
    case READY_MISSED:
    case READY_UNSEEN:
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, PLAYER, pos, dt * RAD(5));
        if (EnemyObjSubStep(obj) == READY_HURTS || EnemyObjSubStep(obj) == READY_MISSED) {
            if (EnemyGetPlayerDirDiff(PLAYER, pos) < -COS30 && EnemyMeasureTargetDistXZ((float *)dead_body_pos, ppos) > SPEAR_DIST) {
                ew->timer2 += dt;
                if (ew->timer2 >= 0.5f + sgMathRandF()) {
                    EnemyObjSetSubStep(obj, READY_UNSEEN);
                    break;
                }
            } else {
                ew->timer2 = 0.0f;
            }
        }
        if (EnemyAnimeIsEnd(obj)) {
            if (EnemyObjSubStep(obj) == READY_UNSEEN) {
                EnemyKillerHandControlEnd(obj);
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
                EnemyObjSetSubStep(obj, READY_LOWER);
                break;
            }
            sgVector3Sub(vec, ppos, pos);
            df = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
            f = 0;
            if (EnemyObjSubStep(obj) == READY_MISSED && EnemyKillerBulletRest(obj, KIL_HAND_L) > sgMathRandI() % 10) f = 1;
            if (EnemyKillerCanFinish(obj)) {
                ns = READY_LOWER_FINISH;
            } else if (f && df >= COS60) {
                EnemyKillerHandControlRestart(obj);
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL2);
                set_shoot_wait(obj);
                ew->timer2 = 0.0f;
                ns = READY_AIM;
            } else if (df < COS60) {
                ns = READY_LOWER_OUT;
            } else {
                ns = READY_LOWER;
            }
            if (ns != READY_AIM) {
                EnemyKillerHandControlEnd(obj);
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
            }
            EnemyObjSetSubStep(obj, ns);
        }
        break;
    case READY_LOWER:
    case READY_LOWER_OUT:
    case READY_LOWER_FINISH:
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, dt * RAD(30));
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyAnimeIsEndSoon(obj, 0.2f)) {
            switch (EnemyObjSubStep(obj)) {
            case READY_LOWER:
                if (EnemyDoPlayerHaveSpear()) EnemyObjSetStep(obj, KLL_STEP_WARP_I);
                else EnemyObjSetStep(obj, KLL_STEP_ROUND_I);
                break;
            case READY_LOWER_OUT:
                d = EnemyPlayerDistanceXZ(obj, PLAYER);
                if (d < METER(1.0f)) EnemyObjSetStep(obj, KLL_STEP_BLOW_I);
                else if (d < METER(2.0f)) EnemyObjSetStep(obj, KLL_STEP_ATTACK_I);
                else if (EnemyDoPlayerHaveSpear()) EnemyObjSetStep(obj, KLL_STEP_WARP_I);
                else EnemyObjSetStep(obj, KLL_STEP_ROUND_I);
                break;
            case READY_LOWER_FINISH:
                EnemyObjSetStep(obj, KLL_STEP_FINISH);
                break;
            }
        }
        break;
    }
    if ((EnemyObjAnimeNum(obj) == EN_KIL_ANM_GUNL1 || EnemyObjAnimeNum(obj) == EN_KIL_ANM_GUNL4) && EnemyKillerLastCheckWeaponHit(obj)) {
        EnemyObjSetStep(obj, KLL_STEP_WARP_I);
    }
}

/* leaves an image of himself behind and glides to the player: if the player is nearer than five meters, to a
   place behind the player's back, otherwise to one on this side of the player */
// XBOX 0x000a9c00 PC 0x004a4fd0
static void EnemyKillerLastControlWarpI(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 vec;
    float dt;
    float d;
    float d2;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    ppos = EnemyGetPlayerPos(PLAYER);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyEffectSetAfterimage(obj, pos, EnemyObjCharaRot(obj), 0.0f, 1.0f);
        EnemySoundCallFixT(obj, SE_KILLER_VOICE2);
        EnemyClSetType(obj, EN_CL_TYPE_THROUGH_CHARA);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_NT);
        EnemyKillerHeadControlEnd(obj);
        EnemyKillerHandControlEnd(obj);
        EnemySearchPathReset(ew->search);
        ew->timer = 0.0f;
        if (EnemyPlayerDistanceXZ(obj, PLAYER) < METER(5.0f)) EnemyObjNextSubStep(obj);
        else EnemyObjSetSubStep(obj, WARP_BEFORE);
        /* fall through */
    case WARP_BEHIND:
    case WARP_BEFORE:
        ew->timer = sgMathMinF(ew->timer + dt * 2.0f, 1.0f);
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, PLAYER, pos, dt * RAD(180));
        if (EnemyObjSubStep(obj) == WARP_BEHIND) EnemyQuatToVectorZ(vec, EnemyGetPlayerRot(PLAYER));
        else EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
        sgVector3Scale(vec, vec, -METER(1.0f));
        sgVectorCopy(tpos, ppos);
        tpos[1] -= METER(1.0f);
        EnemyClCheckRepelWall(tpos, METER(0.5f), vec, EN_CL_POLY_ANY);
        sgVectorCopy(ew->target_pos, tpos);
        search_path(obj, tpos);
        sgVector3Sub(vec, tpos, pos);
        vec[1] = 0.0f;
        d = sgVector3NormalizeLen(vec, vec);
        d2 = dt * ew->timer * METER(20.0f);
        if (d < d2) {
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
            if (EnemyDoPlayerHaveSpear() && EnemyPlayerDistanceXZ(obj, PLAYER) < METER(1.0f)) EnemyObjSetStep(obj, KLL_STEP_BLOW_I);
            else EnemyObjSetStep(obj, KLL_STEP_ATTACK_I);
        } else {
            d = d2;
        }
        sgVector3Scale(vec, vec, d);
        EnemyClAddMove(obj, vec);
        break;
    }
}

/* turns round once; who is within a meter, growing to one and a half, is thrown back */
// XBOX 0x000a9e80 PC 0x004a52a0
static void EnemyKillerLastControlBlowI(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    sgVec4 vec;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyKillerHandControlEndForce(obj);
        EnemyKillerHeadControlEndForce(obj);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_TURN);
        ew->attack_kind = BAK_KILLER_BLOWOFF;
        ew->blow_range = METER(1.0f);
        EnemyObjNextSubStep(obj);
        break;
    case BLOW_TURN:
        if (ew->attack_kind && EnemyAnimeNowFrame(obj) >= 12) {
            ew->blow_range = sgMathMinF(METER(1.5f), ew->blow_range + dt * METER(0.75f));
            switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_NONE)) {
            case EN_ATTACK_START_NEW:
            case EN_ATTACK_START_GOES_ON:
                EnemyBattleAttackChangePos(obj, 0, EnemyObjCharaCenterPos(obj), ew->blow_range);
                if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                    ew->revenge = 0;
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_kind = BAK_NOTHING;
                }
                break;
            }
        }
        if (ew->attack_kind && EnemyAnimeNowFrame(obj) >= 50) {
            EnemyBattleAttackEnd(obj, 0);
            ew->attack_kind = BAK_NOTHING;
        }
        if (EnemyAnimeIsEnd(obj)) {
            sgVector3Sub(vec, EnemyGetPlayerPos(PLAYER), EnemyObjCharaPos(obj));
            d = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
            if (d >= COS60) EnemyObjSetStep(obj, KLL_STEP_READY_I);
            else if (sgSquareSum2(vec[0], vec[2]) < METER(2.0f) * METER(2.0f)) EnemyObjSetStep(obj, KLL_STEP_ATTACK_I);
            else EnemyObjSetStep(obj, KLL_STEP_ROUND_I);
        }
        break;
    }
}

/* the umbilical cord has been used (EVENT_LAST_FIGHT_START): he lies on the ground and gets up */
// XBOX 0x000aa0c0 PC 0x004a54c0
static void EnemyKillerLastControlEvent1(sfObj *obj)
{
    EnemyKillerLastWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyObjSetAnimeNum(obj, ANIME_NONE);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_DNTD);
        EnemyKillerHandControlEndForce(obj);
        EnemyKillerHeadControlEnd(obj);
        EnemyBattleAttackEndAll(obj);
        ew->timer = 3.0f;
        EnemyObjNextSubStep(obj);
        break;
    case EVENT1_LIE:
        if ((ew->timer -= EnemySecondPerFrame()) <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_UPD);
            EnemyObjNextSubStep(obj);
        }
        break;
    case EVENT1_GET_UP:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, KLL_STEP_ROUND_I);
        break;
    }
}

/* a spear is in his body: he falls and stays down for a while */
// XBOX 0x000aa170 PC 0x004a5580
static void EnemyKillerLastControlEvent2(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    sgVec4 vec;
    float d;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_UPD || EnemyObjAnimeNum(obj) == EN_KIL_ANM_DNTD) {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_DNTD);
            ew->timer += 3.0f * sgMathRandF();
            EnemyObjSetSubStep(obj, EVENT2_LIE);
        } else {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_XXD);
            EnemyKillerHandControlEndForce(obj);
            EnemyKillerHeadControlEnd(obj);
            EnemyBattleAttackEndAll(obj);
            ew->timer = 2.0f * sgMathRandF();
            EnemyObjNextSubStep(obj);
        }
        break;
    case EVENT2_FALL:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_DNTD);
            EnemyObjNextSubStep(obj);
        }
        break;
    case EVENT2_LIE:
        if ((ew->timer -= EnemySecondPerFrame()) <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_UPD);
            EnemyObjNextSubStep(obj);
        }
        break;
    case EVENT2_GET_UP:
        if (EnemyAnimeIsEnd(obj)) {
            d = EnemyPlayerDistanceXZ(obj, PLAYER);
            if (d < METER(1.0f)) {
                EnemyObjSetStep(obj, KLL_STEP_BLOW_I);
                break;
            }
            sgVector3Sub(vec, EnemyGetPlayerPos(PLAYER), EnemyObjCharaPos(obj));
            if (EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj)) >= COS60) EnemyObjSetStep(obj, KLL_STEP_READY_I);
            else EnemyObjSetStep(obj, KLL_STEP_WARP_I);
        }
        break;
    }
}

/* the last spear: he falls, and gets up as somebody who can be hurt; now light falls on him */
// XBOX 0x000ad060 PC 0x004a8690
static void EnemyKillerLastControlEvent3(sfObj *obj)
{
    EnemyKillerLastWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyKillerHandControlEndForce(obj);
        EnemyKillerHeadControlEnd(obj);
        EnemyKillerEraseHit(obj);
        EnemyBattleAttackEndAll(obj);
        ew->timer = 3.0f + 2.0f * sgMathRandF();
        if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_XXD) {
            EnemyObjSetSubStep(obj, EVENT3_FALL_D);
        } else if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_DNTD) {
            EnemyObjSetSubStep(obj, EVENT3_LIE_D);
        } else {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_XXU);
            EnemyObjNextSubStep(obj);
        }
        break;
    case EVENT3_FALL_U:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_DNTU);
            EnemyObjNextSubStep(obj);
        }
        break;
    case EVENT3_LIE_U:
        if ((ew->timer -= EnemySecondPerFrame()) <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_UPU);
            EnemyObjNextSubStep(obj);
        }
        break;
    case EVENT3_GET_UP:
        if (EnemyAnimeIsEnd(obj)) {
            sfCharacterSetLightingOff(EnemyObjChara(obj), 0);
            sfCharacterSetLightingAllOff(EnemyObjChara(obj), 0);
            EnemyKillerLastRevival(obj);
        }
        break;
    case EVENT3_FALL_D:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_DNTD);
            EnemyObjNextSubStep(obj);
        }
        break;
    case EVENT3_LIE_D:
        if ((ew->timer -= EnemySecondPerFrame()) <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_UPD);
            EnemyObjSetSubStep(obj, EVENT3_GET_UP);
        }
        break;
    }
}

/* ---------------------------------------------------------------- when he can be hurt */

/* walks to the player */
// XBOX 0x000aa330 PC 0x004a5750
static void EnemyKillerLastControlApproach(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 rot;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(PLAYER);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyKillerHeadControlStart(obj);
        EnemyKillerHandControlEnd(obj);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
        EnemySearchPathReset(ew->search);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case APPROACH_WALK:
        sgVectorCopy(ew->target_pos, ppos);
        search_path(obj, tpos);
        d = dt * RAD(90);
        if (EnemyClCheckLastCollideMap(obj)) d *= 4.0f;
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, d);
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyAnimeFrameRatio(obj) > 0.8f) {
            if (EnemyPlayerDistanceXZ(obj, PLAYER) < METER(2.0f)) EnemyObjSetStep(obj, KLL_STEP_ATTACK);
            else if (EnemyKillerCheckShootRange(obj) == KIL_SHOOT_RANGE_IN) EnemyObjSetStep(obj, KLL_STEP_READY);
        }
        break;
    }
}

/* strikes with the pipe */
// XBOX 0x000aa480 PC 0x004a58b0
static void EnemyKillerLastControlAttack(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    float *pos;
    float *ppos;
    sgVec4 vec;
    float dt;
    float d;
    float df;
    int sf;
    int ef;
    sfCldPart *pcp;
    sgSphere *psp;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    ppos = EnemyGetPlayerPos(PLAYER);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyKillerHeadControlStart(obj);
        EnemyKillerHandControlEnd(obj);
        sgVector3Sub(vec, ppos, pos);
        d = sgSquareSum2(vec[0], vec[2]);
        df = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
        if (df > 0.0f && sgMathSqrtF(d) < METER(1.6f) && EnemyObjAnimeNum(obj) != EN_KIL_ANM_PIPEA && EnemyObjAnimeNum(obj) != EN_KIL_ANM_RUN) {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_PIPEA);
            ew->attack_kind = BAK_KILLER_PIPE;
        } else {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_PIPEB);
            ew->attack_kind = BAK_KILLER_PIPE_ST;
        }
        EnemySoundCallFixT(obj, SE_KILLER_VOICE2);
        EnemyObjNextSubStep(obj);
        break;
    case ATTACK_STRIKE:
    case ATTACK_HIT:
        if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_PIPEA) {
            sf = 30;
            ef = 50;
        } else {
            sf = 78;
            ef = 102;
        }
        if (ew->attack_kind && EnemyAnimeNowFrame(obj) >= sf) {
            switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE)) {
            case EN_ATTACK_START_NEW:
            case EN_ATTACK_START_GOES_ON:
                pcp = EnemyBattleAttackGetCld(obj, 0);
                sfCldPartSetParent(pcp, EnemyObjGetCharaBone(obj, KIL_BONE_WEAPON_R));
                psp = &sfCldPartLocalBody(pcp)->sphere;
                sgVectorClear(psp->center);
                psp->radius = 120.0f;
                psp->center[2] = 120.0f;
                EnemyBattleAttackUpdate(obj, 0);
                if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                    ew->revenge = 0;
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_kind = BAK_NOTHING;
                    EnemyObjSetSubStep(obj, ATTACK_HIT);
                }
                break;
            }
        }
        if (EnemyAnimeNowFrame(obj) > ef && ew->attack_kind) {
            EnemyBattleAttackEnd(obj, 0);
            ew->attack_kind = BAK_NOTHING;
        }
        if (EnemyAnimeIsEndSoon(obj, 0.5f)) {
            EnemyBattleAttackEnd(obj, 0);
            d = EnemyPlayerDistanceXZ(obj, PLAYER);
            if (EnemyKillerCanFinish(obj)) EnemyObjSetStep(obj, KLL_STEP_FINISH);
            else if (EnemyIsPlayerStrengthAttacking(PLAYER, obj)) EnemyObjSetStep(obj, KLL_STEP_BACKSTEP);
            else if (d < METER(1.0f) && sgMathRandF() < 0.4f) EnemyObjSetStep(obj, KLL_STEP_BLOW);
            else if (d < METER(2.0f)) EnemyObjSetSubStep(obj, ENEMY_SUB_STEP_BEGIN);
            else if (EnemyKillerCheckShootRange(obj) == KIL_SHOOT_RANGE_IN) EnemyObjSetStep(obj, KLL_STEP_READY);
            else if (d > METER(15.0f) || EnemyIsPlayerFighting(PLAYER, obj)) EnemyObjSetStep(obj, KLL_STEP_DASH);
            else EnemyObjSetStep(obj, KLL_STEP_APPROACH);
        }
        break;
    }
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, PLAYER, pos, dt * RAD(45));
}

/* aims and shoots. The more hits he has taken, the sooner */
// XBOX 0x000ad210 PC 0x004a8850
static void EnemyKillerLastControlReady(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    float *pos;
    float *ppos;
    sgVec4 rot;
    sgVec4 vec;
    float dt;
    float d;
    float df;
    int f;
    int ns;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    ppos = EnemyGetPlayerPos(PLAYER);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        if (EnemyKillerCanFinish(obj)) {
            EnemyObjSetStep(obj, KLL_STEP_FINISH);
            break;
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyKillerHeadControlStart(obj);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL1);
        EnemyKillerLeftHandControlStart(obj);
        EnemyKillerReload(obj);
        EnemySoundCallFixT(obj, SE_KILLER_VOICE1);
        ew->avoid_check = KLL_AVOID_NONE;
        EnemyObjNextSubStep(obj);
        break;
    case READY_RAISE:
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, dt * RAD(30));
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyAnimeIsEnd(obj)) {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL2);
            EnemySoundCallFixTX(obj, SE_REVOLVER_READY);
            set_shoot_wait(obj);
            if ((EnemyIsPlayerFighting(PLAYER, obj) && EnemyIsPlayerWeaponGun(PLAYER)) ||
                ew->revenge > ftoi(sgMathRandF() * itof((5 - EnemyActionLevelNow()) * 2))) {
                ew->timer = 0.2f;
            }
            ew->timer2 = 0.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case READY_AIM:
        if (ew->timer >= 0.1f) {
            EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, dt * RAD(5));
            if (ew->timer >= 0.5f && EnemyActionLevelNow() >= ACTION_LEVEL_NORMAL && EnemyPlayerDistanceXZ(obj, PLAYER) < METER(2.0f) &&
                (EnemyIsPlayerStrengthAttacking(PLAYER, obj) || EnemyIsPlayerCharging(PLAYER))) {
                EnemyKillerHandControlEnd(obj);
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
                EnemyObjSetSubStep(obj, READY_LOWER_THREAT);
                break;
            }
        }
        EnemyObjSetCharaRot(obj, rot);
        if (ew->avoid_check != KLL_AVOID_NOW && EnemyIsPlayerAvoiding(PLAYER)) {
            ew->avoid_check = KLL_AVOID_NOW;
            ew->timer -= 1.0f;
        }
        if ((ew->timer -= dt) <= 0.0f) {
            EnemyObjNextSubStep(obj);
            break;
        }
        sgVector3Sub(vec, ppos, pos);
        d = sgSquareSum2(vec[0], vec[2]);
        if (d > METER(2.0f) * METER(2.0f) && !EnemyIsPlayerFighting(PLAYER, obj) && ew->timer >= 0.1f && ew->timer - dt < 0.1f) {
            EnemyKillerHandControlWait(obj);
        }
        if (d > METER(15.0f) * METER(15.0f)) {
            EnemyKillerHandControlEnd(obj);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
            EnemyObjSetSubStep(obj, READY_LOWER_OUT);
            break;
        }
        df = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
        if (df < COS75) {
            EnemyKillerHandControlEnd(obj);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
            EnemyObjSetSubStep(obj, READY_LOWER_OUT);
            break;
        }
        if (EnemyGetPlayerDirDiff(PLAYER, pos) < -COS30) {
            ew->timer2 += dt;
            if (ew->timer2 >= 0.5f + sgMathRandF()) {
                EnemyKillerHandControlEnd(obj);
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
                EnemyObjSetSubStep(obj, READY_LOWER);
            }
        } else {
            ew->timer2 = 0.0f;
        }
        break;
    case READY_SHOOT:
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL3);
        EnemyKillerShoot(obj, KIL_HAND_L, BAK_KILLER_SHOOT);
        ew->timer = 0.1f;
        ew->timer2 = 0.0f;
        EnemyObjNextSubStep(obj);
        break;
    case READY_HURTS:
        if (EnemyBattleAttackResult(obj, 0)) {
            if (ew->revenge > 0) ew->revenge--;
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjSetSubStep(obj, READY_HIT);
        } else if ((ew->timer -= dt) <= 0.0f) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjSetSubStep(obj, READY_MISSED);
        }
        /* fall through */
    case READY_HIT:
    case READY_MISSED:
    case READY_UNSEEN:
        if (ew->avoid_check == KLL_AVOID_NOW && !EnemyIsPlayerAvoiding(PLAYER)) ew->avoid_check = KLL_AVOID_OVER;
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, PLAYER, pos, dt * RAD(5));
        if (EnemyObjSubStep(obj) != READY_UNSEEN) {
            if (EnemyGetPlayerDirDiff(PLAYER, pos) < -COS30) {
                ew->timer2 += dt;
                if (ew->timer2 >= 0.5f + sgMathRandF()) {
                    EnemyObjSetSubStep(obj, READY_UNSEEN);
                    break;
                }
            } else {
                ew->timer2 = 0.0f;
            }
        }
        if (EnemyAnimeIsEnd(obj)) {
            if (EnemyObjSubStep(obj) == READY_UNSEEN) {
                EnemyKillerHandControlEnd(obj);
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
                EnemyObjSetSubStep(obj, READY_LOWER);
                break;
            }
            sgVector3Sub(vec, ppos, pos);
            df = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
            f = 0;
            if ((EnemyObjSubStep(obj) == READY_MISSED || (EnemyObjSubStep(obj) == READY_HIT && EnemyGetPlayerHPRate(PLAYER) >= 50.0f)) &&
                EnemyKillerBulletRest(obj, KIL_HAND_L) > sgMathRandI() % 10) {
                f = 1;
            }
            if (EnemyKillerCanFinish(obj)) {
                ns = READY_LOWER_FINISH;
            } else if (ew->avoid_check && sgMathRandF() < 0.8f && EnemyPlayerDistanceXZ(obj, PLAYER) < METER(5.0f)) {
                ns = READY_LOWER_DODGED;
            } else if (f && df >= COS60) {
                EnemyKillerHandControlRestart(obj);
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL2);
                set_shoot_wait(obj);
                ew->timer2 = 0.0f;
                ns = READY_AIM;
            } else if (df < COS60) {
                ns = READY_LOWER_OUT;
            } else {
                ns = READY_LOWER_DONE;
            }
            if (ns != READY_AIM) {
                EnemyKillerHandControlEnd(obj);
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
            }
            EnemyObjSetSubStep(obj, ns);
        }
        break;
    case READY_LOWER:
    case READY_LOWER_FINISH:
    case READY_LOWER_DODGED:
    case READY_LOWER_DONE:
    case READY_LOWER_THREAT:
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, dt * RAD(30));
        EnemyObjSetCharaRot(obj, rot);
        /* fall through */
    case READY_LOWER_OUT:
        if (EnemyAnimeIsEndSoon(obj, 0.2f)) {
            switch (EnemyObjSubStep(obj)) {
            case READY_LOWER:
                EnemyObjSetStep(obj, KLL_STEP_DASH);
                break;
            case READY_LOWER_OUT:
                d = EnemyPlayerDistanceXZ(obj, PLAYER);
                if (d < METER(1.0f)) {
                    if (EnemyIsPlayerInvincible(PLAYER) && EnemyKillerLastCheckBack(obj)) EnemyObjSetStep(obj, KLL_STEP_BACKSTEP);
                    else EnemyObjSetStep(obj, KLL_STEP_BLOW);
                } else {
                    EnemyObjSetStep(obj, KLL_STEP_INTERVAL);
                }
                break;
            case READY_LOWER_FINISH:
                EnemyObjSetStep(obj, KLL_STEP_FINISH);
                break;
            case READY_LOWER_DODGED:
                EnemyObjSetStep(obj, KLL_STEP_APPROACH);
                break;
            case READY_LOWER_DONE:
                sgVector3Sub(vec, ppos, pos);
                df = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
                if (df < 0.0f) EnemyObjSetStep(obj, KLL_STEP_INTERVAL);
                else if (EnemyKillerLastCheckBack(obj)) EnemyObjSetStep(obj, KLL_STEP_BACKSTEP);
                else EnemyObjSetStep(obj, KLL_STEP_DASH);
                break;
            case READY_LOWER_THREAT:
                d = EnemyPlayerDistanceXZ(obj, PLAYER);
                if (d < METER(1.0f)) {
                    if (EnemyIsPlayerInvincible(PLAYER)) EnemyObjSetStep(obj, KLL_STEP_BACKSTEP);
                    else EnemyObjSetStep(obj, KLL_STEP_BLOW);
                } else if (EnemyKillerLastCheckBack(obj)) {
                    EnemyObjSetStep(obj, KLL_STEP_BACKSTEP);
                } else {
                    EnemyObjSetStep(obj, KLL_STEP_INTERVAL);
                }
                break;
            }
        }
        break;
    }
}

/* turns round once; who is within a meter, growing to one and a half, is thrown back */
// XBOX 0x000aa800 PC 0x004a5c60
static void EnemyKillerLastControlBlow(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyKillerHandControlEndForce(obj);
        EnemyKillerHeadControlEndForce(obj);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_TURN);
        ew->attack_kind = BAK_KILLER_BLOWOFF;
        ew->blow_range = METER(1.0f);
        EnemyObjNextSubStep(obj);
        break;
    case BLOW_TURN:
    case BLOW_HIT:
        if (ew->attack_kind && EnemyAnimeNowFrame(obj) >= 12) {
            ew->blow_range = sgMathMinF(METER(1.5f), ew->blow_range + dt * METER(0.75f));
            switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_NONE)) {
            case EN_ATTACK_START_NEW:
            case EN_ATTACK_START_GOES_ON:
                EnemyBattleAttackChangePos(obj, 0, EnemyObjCharaCenterPos(obj), ew->blow_range);
                if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_kind = BAK_NOTHING;
                    EnemyObjSetSubStep(obj, BLOW_HIT);
                    if (ew->revenge > 2) ew->revenge -= 2;
                    else ew->revenge = 0;
                }
                break;
            }
        }
        if (ew->attack_kind && EnemyAnimeNowFrame(obj) >= 50) {
            EnemyBattleAttackEnd(obj, 0);
            ew->attack_kind = BAK_NOTHING;
        }
        if (EnemyAnimeIsEnd(obj)) {
            if (EnemyObjSubStep(obj) == BLOW_HIT) EnemyObjSetStep(obj, KLL_STEP_CAUTION);
            else if (ew->revenge > ftoi(sgMathRandF() * itof((5 - EnemyActionLevelNow()) * 2))) EnemyObjSetStep(obj, KLL_STEP_DASH);
            else EnemyObjSetStep(obj, KLL_STEP_APPROACH);
        }
        break;
    }
}

/* runs at the player; after a second of that he attacks with a turn (DASH_BLOW) while he still slides on, then rests */
// XBOX 0x000aaa50 PC 0x004a5e70
static void EnemyKillerLastControlDash(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(PLAYER);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        d = EnemyPlayerDistanceXZ(obj, PLAYER);
        if (!EnemyIsPlayerFighting(PLAYER, obj) && d < METER(2.0f)) {
            if (d < METER(1.0f)) EnemyObjSetStep(obj, KLL_STEP_BLOW);
            else EnemyObjSetStep(obj, KLL_STEP_ATTACK);
            return;
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyKillerHeadControlStart(obj);
        EnemyKillerHandControlEnd(obj);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
        EnemySearchPathReset(ew->search);
        ew->timer = 0.0f;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case DASH_RUN:
        sgVectorCopy(ew->target_pos, ppos);
        search_path(obj, tpos);
        d = dt * RAD(180);
        if (EnemyClCheckLastCollideMap(obj)) d *= 4.0f;
        ew->timer += dt;
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, d);
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyPlayerDistanceXZ(obj, PLAYER) < METER(2.0f)) {
            sgVector3Sub(vec, ppos, pos);
            if (EnemyCalcDirDiff(vec, rot) >= COS60) {
                if (ew->timer >= 1.0f) {
                    EnemyKillerHeadControlEndForce(obj);
                    EnemyKillerAnimeSet(obj, EN_KIL_ANM_TURN);
                    ew->attack_kind = BAK_KILLER_BLOWOFF;
                    ew->blow_range = METER(1.0f);
                    EnemyObjNextSubStep(obj);
                } else if (!EnemyIsPlayerFighting(PLAYER, obj)) {
                    EnemyObjSetStep(obj, KLL_STEP_ATTACK);
                }
                return;
            }
        }
        break;
    case DASH_BLOW:
        d = 1.0f - 2.0f * EnemyAnimeFrameRatio(obj);
        if (d > 0.0f) {
            EnemyQuatToVectorZ(vec, rot);
            sgVector3Scale(vec, vec, d * dt * METER(4.0f));
            EnemyClAddMove(obj, vec);
        }
        if (ew->attack_kind && EnemyAnimeNowFrame(obj) >= 12) {
            ew->blow_range = sgMathMinF(METER(1.5f), ew->blow_range + dt * METER(0.75f));
            switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_NONE)) {
            case EN_ATTACK_START_NEW:
            case EN_ATTACK_START_GOES_ON:
                EnemyBattleAttackChangePos(obj, 0, EnemyObjCharaCenterPos(obj), ew->blow_range);
                if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_kind = BAK_NOTHING;
                    if (ew->revenge > 2) ew->revenge -= 2;
                    else ew->revenge = 0;
                }
                break;
            }
        }
        if (ew->attack_kind && EnemyAnimeNowFrame(obj) >= 50) {
            EnemyBattleAttackEnd(obj, 0);
            ew->attack_kind = BAK_NOTHING;
        }
        if (EnemyAnimeIsEnd(obj)) {
            if (ew->timer >= 1.0f) {
                if (ew->timer < 5.0f) EnemyKillerAnimeSet(obj, EN_KIL_ANM_BAS0);
                else EnemyKillerAnimeSet(obj, EN_KIL_ANM_BAS1);
            } else {
                ew->timer = 0.0f;
            }
            EnemyObjNextSubStep(obj);
        }
        break;
    case DASH_REST:
        if ((ew->timer -= dt * (1.0f + 2.0f * sgMathRandF())) <= 0.0f) {
            sgVector3Sub(vec, ppos, pos);
            d = EnemyCalcDirDiff(vec, rot);
            if (sgSquareSum2(vec[0], vec[2]) > 1000.0f * 1000.0f && EnemyKillerCheckShootRange(obj) == KIL_SHOOT_RANGE_IN) {
                EnemyObjSetStep(obj, KLL_STEP_READY);
            } else if (d < 0.0f) {
                EnemyObjSetStep(obj, KLL_STEP_CAUTION);
            } else {
                EnemyObjSetStep(obj, KLL_STEP_APPROACH);
            }
        }
        return;
    }
    if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_WALK && EnemyAnimeFrameRatio(obj) > 0.2f) EnemyKillerAnimeSet(obj, EN_KIL_ANM_RUN);
}

/* turns to the player, walking, until he has him before him */
// XBOX 0x000aaf40 PC 0x004a6360
static void EnemyKillerLastControlCaution(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    float dt;
    float d;
    float df;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(PLAYER);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyKillerHeadControlStart(obj);
        if (EnemyKillerCheckShootRange(obj) == KIL_SHOOT_RANGE_IN) {
            EnemyObjSetStep(obj, KLL_STEP_READY);
            break;
        }
        EnemyKillerHandControlEnd(obj);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
        EnemySearchPathReset(ew->search);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case CAUTION_TURN:
        sgVectorCopy(ew->target_pos, ppos);
        search_path(obj, tpos);
        d = dt * RAD(180);
        if (EnemyClCheckLastCollideMap(obj)) d *= 2.0f;
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, d);
        EnemyObjSetCharaRot(obj, rot);
        sgVector3Sub(vec, ppos, pos);
        df = EnemyCalcDirDiff(vec, rot);
        d = sgSquareSum2(vec[0], vec[2]);
        if (d < METER(1.0f) * METER(1.0f)) {
            EnemyObjSetStep(obj, KLL_STEP_BLOW);
        } else if (df > 0.9914449f) {       /* 7.5 degrees */
            if (d < METER(2.0f) * METER(2.0f)) EnemyObjSetStep(obj, KLL_STEP_ATTACK);
            else if (EnemyKillerCheckShootRange(obj) == KIL_SHOOT_RANGE_IN) EnemyObjSetStep(obj, KLL_STEP_READY);
            else EnemyObjSetStep(obj, KLL_STEP_APPROACH);
        }
        break;
    }
}

/* target_pos: away from the player; along the wall if there is one */
// XBOX 0x000ab100 PC 0x004a6540
static void set_interval_target(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 vec2;
    sgVec4 nom;
    EnemyClHitResult *cres;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    ppos = EnemyGetPlayerPos(PLAYER);
    sgVector3Sub(vec, pos, ppos);
    vec[1] = 0.0f;
    sgVector3NormalizeLen(vec2, vec);
    sgVector3Scale(vec, vec2, METER(5.0f));
    sgVector3Add(tpos, pos, vec);
    cres = EnemyClHitResultTmpNew();
    if (EnemyClCheckHitOnlyWallPlus(cres, pos, tpos, METER(0.2f))) {
        EnemyClHitResultGetNormal(cres, nom);
        sgVector3Scale(vec, nom, METER(3.0f));
        EnemyClHitResultGetPos(cres, tpos);
        sgVector3Add(tpos, tpos, vec);
        if (EnemyClCheckHitOnlyWallPlus(cres, pos, tpos, METER(0.2f))) {
            EnemyClSetTargetEvadeWall(tpos, pos, EnemyGetPlayerRot(PLAYER), METER(3.0f));
        }
    }
    sgVectorCopy(ew->target_pos, tpos);
    EnemyClHitResultTmpDelete(cres);
}

/* runs away from the player */
// XBOX 0x000ab220 PC 0x004a66d0
static void EnemyKillerLastControlInterval(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        EnemyKillerHeadControlStart(obj);
        EnemyKillerHandControlEnd(obj);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
        EnemySearchPathReset(ew->search);
        ew->timer = 0.0f;
        ew->timer2 = 0.0f;
        set_interval_target(obj);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case INTERVAL_RUN:
        search_path(obj, tpos);
        d = dt * RAD(180);
        if (EnemyClCheckLastCollideMap(obj)) d *= 4.0f;
        ew->timer += dt;
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, d);
        EnemyObjSetCharaRot(obj, rot);
        d = EnemyPlayerDistanceXZ(obj, PLAYER);
        if (d > METER(5.0f)) {
            EnemyObjSetStep(obj, KLL_STEP_CAUTION);
            break;
        }
        if (d < METER(2.0f)) {              /* cannot shake him off */
            if ((ew->timer2 += dt) >= 2.0f) {
                EnemyObjSetSubStep(obj, INTERVAL_STOP);
                break;
            }
            if (ew->timer >= 2.0f) {
                sgVector3Sub(vec, EnemyGetPlayerPos(PLAYER), pos);
                if (EnemyCalcDirDiff(vec, rot) >= COS60) {
                    EnemyObjSetStep(obj, KLL_STEP_DASH);
                    EnemyObjSetSubStep(obj, DASH_RUN);
                    break;
                }
            }
        }
        if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_WALK && EnemyAnimeFrameRatio(obj) > 0.2f) EnemyKillerAnimeSet(obj, EN_KIL_ANM_RUN);
        if (EnemyMeasureTargetDistXZSq(ew->target_pos, pos) < 120.0f * 120.0f) set_interval_target(obj);
        break;
    case INTERVAL_STOP:
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, PLAYER, pos, dt * RAD(45));
        d = EnemyAnimeFrameRatio(obj);
        if (d > 0.2f && d < 0.5f) {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
            EnemyObjNextSubStep(obj);
        }
        break;
    case INTERVAL_TURN_FIRST:
    case INTERVAL_TURN:
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, PLAYER, pos, dt * RAD(45));
        if (EnemyObjSubStep(obj) == INTERVAL_TURN_FIRST) {
            if (EnemyAnimeIsOver(obj)) EnemyObjNextSubStep(obj);
        } else if (EnemyAnimeFrameRatio(obj) > 0.8f) {
            d = EnemyPlayerDistanceXZ(obj, PLAYER);
            if (d < METER(1.0f)) EnemyObjSetStep(obj, KLL_STEP_BLOW);
            else if (d < METER(2.0f)) EnemyObjSetStep(obj, KLL_STEP_ATTACK);
            else if (EnemyKillerCheckShootRange(obj)) EnemyObjSetStep(obj, KLL_STEP_READY);
            else EnemyObjSetStep(obj, KLL_STEP_APPROACH);
        }
        break;
    }
}

/* a jump back; in its first half nothing hits him */
// XBOX 0x000ab5b0 PC 0x004a6a50
static void EnemyKillerLastControlBackStep(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_INVINCIBLE);
        EnemyKillerEraseHit(obj);
        EnemyKillerHeadControlEnd(obj);
        EnemyKillerHandControlEndForce(obj);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_BACK);
        EnemyObjNextSubStep(obj);
        break;
    case BACKSTEP_JUMP:
        if (EnemyAnimeFrameRatio(obj) > 0.5f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
            EnemyKillerSetHit(obj);
            EnemyObjNextSubStep(obj);
        }
        /* fall through */
    case BACKSTEP_LAND:
        if (EnemyAnimeIsEndSoon(obj, 0.2f)) {
            EnemyKillerSetHit(obj);
            if (EnemyIsPlayerInvincible(PLAYER) || (EnemyIsPlayerStrengthAttacking(PLAYER, obj) && EnemyKillerCheckShootRange(obj))) {
                EnemyKillerHeadControlStart(obj);
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL1);
                EnemyKillerLeftHandControlStart(obj);
                EnemyKillerReload(obj);
                EnemyObjSetSubStep(obj, BACKSTEP_RAISE_AIM);
                break;
            }
            d = EnemyPlayerDistanceXZ(obj, PLAYER);
            if (EnemyIsPlayerFighting(PLAYER, obj) || EnemyIsPlayerAvoiding(PLAYER)) {
                if (EnemyIsPlayerCharging(PLAYER) || EnemyIsPlayerWeaponGun(PLAYER)) {
                    EnemyKillerHeadControlStart(obj);
                    EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL1);
                    EnemyKillerLeftHandControlStart(obj);
                    EnemyKillerReload(obj);
                    EnemyObjSetSubStep(obj, BACKSTEP_RAISE_SHOOT);
                    break;
                }
            } else if (d < METER(1.0f)) {
                EnemyObjSetStep(obj, KLL_STEP_BLOW);
                break;
            } else if (EnemyGetPlayerDirDiff(PLAYER, EnemyObjCharaPos(obj)) > -COS45) {
                if (EnemyIsPlayerStrengthAttacking(PLAYER, obj)) EnemyObjSetStep(obj, KLL_STEP_READY);
                else EnemyObjSetStep(obj, KLL_STEP_APPROACH);
                break;
            }
            d = EnemyBattleHPRate(obj);
            if (EnemyKillerCheckShootRange(obj)) {
                EnemyObjSetStep(obj, KLL_STEP_READY);
            } else if (d >= 80.0f) {
                EnemyObjSetStep(obj, KLL_STEP_DASH);
            } else {
                if (d >= 40.0f) {
                    EnemyKillerAnimeSet(obj, EN_KIL_ANM_BAS0);
                    ew->timer = 1.0f + sgMathRandF();
                } else {
                    EnemyKillerAnimeSet(obj, EN_KIL_ANM_BAS1);
                    ew->timer = 1.0f + 2.0f * sgMathRandF();
                }
                EnemyObjSetSubStep(obj, BACKSTEP_REST);
            }
        }
        break;
    case BACKSTEP_RAISE_SHOOT:
        if (EnemyAnimeIsOverFrame(obj, 40)) EnemySoundCallFixTX(obj, SE_REVOLVER_READY);
        /* fall through */
    case BACKSTEP_RAISE_AIM:
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, PLAYER, EnemyObjCharaPos(obj), dt * RAD(30));
        if (EnemyAnimeIsEnd(obj)) {
            if (EnemyObjSubStep(obj) == BACKSTEP_RAISE_AIM) {
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL2);
                EnemySoundCallFixTX(obj, SE_REVOLVER_READY);
                EnemyObjSetSubStep(obj, BACKSTEP_AIM);
                ew->timer = 0.1f + 0.2f * sgMathRandF();
            } else {
                EnemyObjSetStep(obj, KLL_STEP_READY);
                EnemyObjSetSubStep(obj, READY_SHOOT);
            }
        }
        break;
    case BACKSTEP_REST:
        if ((ew->timer -= dt) <= 0.0f) {
            if (EnemyKillerCheckShootRange(obj)) EnemyObjSetStep(obj, KLL_STEP_READY);
            else EnemyObjSetStep(obj, KLL_STEP_APPROACH);
        }
        break;
    case BACKSTEP_AIM:
        if (!EnemyIsPlayerInvincible(PLAYER) && !EnemyIsPlayerAvoiding(PLAYER) && (ew->timer -= dt) <= 0.0f) {
            EnemyObjSetStep(obj, KLL_STEP_READY);
            EnemyObjSetSubStep(obj, READY_SHOOT);
        }
        break;
    }
}

/* EnemyEDKillerLastDamage has started the animation, and has set DAMAGE_DIE if that was the end */
// XBOX 0x000ada80 PC 0x004a90d0
static void EnemyKillerLastControlDamage(sfObj *obj)
{
    EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case DAMAGE_STAGGER:
        if (EnemyAnimeFrameRatio(obj) >= 0.8f) EnemyKillerLastRevival(obj);
        break;
    case DAMAGE_DIE:
        if (EnemyAnimeFrameRatio(obj) >= 0.8f) {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_XXG);
            EnemyObjNextSubStep(obj);
        }
        break;
    case DAMAGE_FALL:
        if (EnemyAnimeNowFrame(obj) >= 198) {
            EnemySoundCallFixT(obj, SE_KILLER_FALL);
            EnemyObjNextSubStep(obj);
        }
        /* fall through */
    case DAMAGE_FALLEN:
        if (EnemyAnimeIsEnd(obj)) EnemyObjSetStep(obj, KLL_STEP_DEAD);
        break;
    }
}

/* The player is dead: once he has him before him he shoots without end. BUG (original): nothing sets target_pos here, as en_killer.c does, so he does
   not walk up to him but to where he last wanted to go. */
// XBOX 0x000ab940 PC 0x004a6df0
static void EnemyKillerLastControlFinish(sfObj *obj)
{
    EnemyKillerLastWork *ew;
    float *pos;
    sgVec4 rot;
    sgVec4 tpos;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyKillerHeadControlStart(obj);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
        EnemySoundCallFixT(obj, SE_KILLER_VOICE1);
        EnemySearchPathReset(ew->search);
        ew->timer = 2.0f;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case FINISH_WALK_FIRST:
    case FINISH_WALK:
        search_path(obj, tpos);
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, dt * RAD(180));
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyAnimeIsOver(obj)) EnemyObjSetSubStep(obj, FINISH_WALK);
        if (EnemyObjSubStep(obj) == FINISH_WALK && EnemyKillerCheckShootRange(obj)) {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL1);
            EnemyKillerLeftHandControlStart(obj);
            EnemyObjSetSubStep(obj, FINISH_SHOOT);
        }
        break;
    case FINISH_SHOOT:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyKillerReload(obj);
            EnemyBattleAttackEnd(obj, 0);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL3);
            EnemyKillerShoot(obj, KIL_HAND_L, BAK_KILLER_SHOOT);
        }
        break;
    }
    if (EnemyObjSubStep(obj) >= FINISH_SHOOT) {
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, PLAYER, pos, dt * RAD(15));
        EnemyObjSetCharaRot(obj, rot);
    }
    if ((ew->timer -= dt) <= 0.0f) {
        EnemySoundCallFixT(obj, sgMathRandF() < 0.5f ? SE_KILLER_VOICE1 : SE_KILLER_VOICE2);
        ew->timer = 2.0f + sgMathRandF();
    }
}

// XBOX 0x000adb40 PC 0x004a9190
static void EnemyKillerLastControlDead(sfObj *obj)
{
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyKillerDead(obj);
        EnemyObjNextSubStep(obj);
        break;
    }
}

/* hits count only when all spears are in the body, and not while he falls dead */
// XBOX 0x000ae010 PC 0x004a9670
static void EnemyKillerLastSetEventDamageCheck(sfObj *obj)
{
    if (!EnemyKillerLastDamageIsEffective()) return;
    EnemyObjWork(obj);
    switch (EnemyObjStep(obj)) {
    case KLL_STEP_DAMAGE:
        if (EnemyObjSubStep(obj) >= DAMAGE_DIE) break;
        /* fall through */
    case KLL_STEP_APPROACH:
    case KLL_STEP_ATTACK:
    case KLL_STEP_READY:
    case KLL_STEP_BLOW:
    case KLL_STEP_DASH:
    case KLL_STEP_CAUTION:
    case KLL_STEP_INTERVAL:
    case KLL_STEP_BACKSTEP:
        EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDKillerLastDamage, obj);
        break;
    }
}

/* 1: the player's weapon touches him */
// XBOX 0x000abb20 PC 0x004a6fe0
static int EnemyKillerLastCheckWeaponHit(sfObj *obj)
{
    sfCldObject *po;

    po = EnemyClGetCldObj(obj);
    if (po) {
        if (sfCldTestObjectPartByKindAND(po, 0, CLD_KIND_PLAYER_WEAPON)) return 1;
    }
    return 0;
}

/* 1: there is room for a jump back */
// XBOX 0x000abb50 PC 0x004a7010
static int EnemyKillerLastCheckBack(sfObj *obj)
{
    sgVec4 pos;
    sgVec4 vec;

    EnemyObjGetCharaPos(obj, pos);
    pos[1] -= METER(0.2f);
    EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
    sgVector3Scale(vec, vec, -METER(1.0f));
    sgVector3Add(vec, pos, vec);
    return !EnemyClCheckHitOnlyWall(0, pos, vec);
}

/* A hit; if it stops him, the body feels it too. BUG (original), as in EnemyEDKillerDamage: the silver bullet was to stop him at once and to do five
   times its damage. The test is never true, so it counts as an ordinary shot and does a third of it. */
// XBOX 0x000adb70 PC 0x004a91c0
static void EnemyEDKillerLastDamage(void *obj)
{
    EnemyKillerLastWork *ew;
    EnemyBattleDamage bd;
    int d;                                  /* 1: it stops him */

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    if (bd.type == BDT_CHAINSAW) {
        ew->super_armor_count = 0;
    } else if (bd.type == BAK_PLAYER_SILVER_BULLET) {   /* never true, see EnemyEDKillerDamage */
        ew->super_armor_count = 3;
        bd.damage *= 5.0f;
    } else if (bd.kind == BAK_PLAYER_WOOD_STICK) {
        ew->super_armor_count = 0;
    } else {
        ew->revenge++;
        ew->super_armor_count++;
        if (bd.type == BDT_GUN || bd.type == BDT_REVOLVER) bd.damage /= 3.0f;
        else if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_TURN && EnemyAnimeNowFrame(obj) >= 12) ew->super_armor_count = 3;
    }
    ew->super_armor_wait = 0.0f;
    d = EnemyBattleReduceHP(obj, bd.damage) <= 0.0f;
    if (ew->super_armor_count > 2) {
        d = 1;
    } else {
        switch (bd.type) {
        case BDT_PICK:
            d = 1;
            break;
        case BDT_REVOLVER:
        case BDT_CUTTER_ST:
        case BDT_BOTTLE_ST:
            break;
        default:
            d = d || EnemyBattleDamageStrength(bd.type) == BATTLE_STRENGTH_CHARGED;
            break;
        }
    }
    if (EnemyBattleHP(obj) <= 0.0f) {
        EnemySoundCallFixT(obj, SE_KILLER_DIE);
    } else if (EnemyBattleDamageSoundType(bd.kind)) {
        if (d) EnemyKillerDamageSoundCall(obj, &bd);
        else EnemyKillerReflectSoundCall(obj, &bd);
    }
    EnemyKillerSetHit(obj);
    if (!EnemyObjCheckAndSetStepChangeFlag(obj)) {
        if (d) {
            EnemyObjSetStep(obj, KLL_STEP_DAMAGE);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
            EnemyKillerHandControlEndForce(obj);
            EnemyKillerHeadControlEndForce(obj);
            EnemyBattleAttackEndAll(obj);
            ew->super_armor_count = 0;
            EnemyKillerSetDamageMotion(obj, &bd);
            EnemyKillerBodyDamage();
            if (EnemyBattleHP(obj) <= 0.0f) {
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_XXG);
                EnemyObjSetSubStep(obj, DAMAGE_DIE);
            }
        }
    }
}

/* on his feet again: what now */
// XBOX 0x000abbd0 PC 0x004a70b0
static void EnemyKillerLastRevival(sfObj *obj)
{
    sgVec4 vec;
    float d;
    float df;

    EnemyKillerSetHit(obj);
    d = EnemyPlayerDistanceXZ(obj, PLAYER);
    sgVector3Sub(vec, EnemyGetPlayerPos(PLAYER), EnemyObjCharaPos(obj));
    df = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
    if (d < METER(1.0f)) {
        if (!EnemyIsPlayerInvincible(PLAYER)) EnemyObjSetStep(obj, KLL_STEP_BLOW);
        else if (df > 0.0f && EnemyKillerLastCheckBack(obj)) EnemyObjSetStep(obj, KLL_STEP_BACKSTEP);
        else EnemyObjSetStep(obj, KLL_STEP_INTERVAL);
    } else if (EnemyIsPlayerFighting(PLAYER, obj) && df > 0.0f && EnemyKillerLastCheckBack(obj)) {
        EnemyObjSetStep(obj, KLL_STEP_BACKSTEP);
    } else if (d < METER(2.0f)) {
        EnemyObjSetStep(obj, KLL_STEP_ATTACK);
    } else if (EnemyKillerCheckShootRange(obj) == KIL_SHOOT_RANGE_IN) {
        EnemyObjSetStep(obj, KLL_STEP_READY);
    } else {
        EnemyObjSetStep(obj, KLL_STEP_CAUTION);
    }
}

/* ---------------------------------------------------------------- the body */
// XBOX 0x000adda0 PC 0x004a93e0
void EnemyKillerBodyConstruct(sfObj *obj)
{
    EnemyKillerBodyWork *ew;
    int i;

    EnemyObjConstruct(obj, ENEMY_KIND_KILLER);
    EnemyManageEntry(obj);
    EnemyObjCharaConstruct(obj, KLB_MODEL, KLB_MODEL);
    EnemyObjSetParameterType(obj, KIL_PARAM_BODY);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyKillerBodyWork));
    if (!EnemyAnimeConstruct(obj, KLB_ANM_NORMAL)) {
        EnemyObjCommitSuicide(obj);
        return;
    }
    ew->animechange_hook = EnemyObjHookWorkAllocate(obj);
    EnemyObjEntryAnimeChangeHook(obj, ew->animechange_hook, EnemyKillerBodyAnimeChangeHook);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
    for (i = 0; i < KLL_SPEAR_MAX; i++) ew->spear_bone[i] = 0;
    boss_body = obj;
    ew->spear_num = -1;
    ew->sound_slot = -1;
}

// XBOX 0x000ade40 PC 0x004a9470
void EnemyKillerBodyHandle(sfObj *obj)
{
    EnemyKillerBodyWork *ew;
    int frame;
    sgBone *bone;
    sgVec4 spos;
    sgVec4 vec;
    sgVec4 vec2;
    sgVec4 srot;
    int n;

    if (check_flag_wait()) return;
    switch (EnemyObjStep(obj)) {
    case KLB_STEP_NORMAL:
        EnemyKillerBodyControlNormal(obj);
        break;
    case KLB_STEP_DAMAGE:
        EnemyKillerBodyControlDamage(obj);
        break;
    }
    EnemyAnimeProcess(obj);
    ew = EnemyObjWork(obj);
    if (ew->sound_slot < 0) ew->sound_slot = EnemySoundCall(SE_KILLER_BODY, 1.0f, (float *)dead_body_pos);
    else EnemySoundCallChange(SE_KILLER_BODY, ew->sound_slot, 1.0f, (float *)dead_body_pos);
    if (EnemyObjAnimeNum(obj) == KLB_ANM_ROAR) {
        frame = EnemyAnimeNowFrame(obj);
        if (frame < 4) {
            ew->roar_on = 0;
        } else if (!ew->roar_on) {
            ew->roar_on = 1;
            EnemySoundCall(SE_KILLER_BODY_ROAR, 1.0f, (float *)dead_body_pos);
        }
    }
    if (ew->blood_count) {
        if ((ew->blood_wait -= EnemySecondPerFrame()) <= 0.0f) {
            if (ew->additional_damage) n = sgMathRandI() % ew->spear_num;
            else n = ew->spear_num - 1;
            bone = ew->spear_bone[n];
            if (bone) {
                sgBoneGetAbsTrans(bone, spos);
                sgBoneGetAbsRot(bone, srot);
                EnemyQuatToVectorZ(vec, srot);
                sgVector3Scale(vec2, vec, -METER(1.0f));
                sgVector3Add(spos, spos, vec2);
                HitBloodSplash_SetSplash(spos, vec, sg_vector_zero, 500.0f);
                HitBloodDrop_SetDrop(spos, vec, sg_vector_zero, 500.0f);
            }
            ew->blood_wait = 0.2f;
            ew->blood_count--;
        }
    }
    EnemyObjCharaDraw(obj);
}

static void EnemyKillerBodyAnimeSet(sfObj *obj, int anime)
{
    EnemyKillerBodyWork *ew;

    if (EnemyObjAnimeNum(obj) != anime) {
        EnemyObjSetAnimeNum(obj, ANIME_RESTART);
        EnemyAnimeSetInterWithTime(obj, anime, 1.0f);
    }
    ew = EnemyObjWork(obj);
    ew->roar_on = 0;
}

/* one of five movements, for five to ten seconds */
// XBOX 0x000abd00 PC 0x004a7200
static void EnemyKillerBodyControlNormal(sfObj *obj)
{
    EnemyKillerBodyWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyKillerBodyAnimeSet(obj, rand_int(KLB_ANM_NORMAL_MAX));
        ew->timer = 5.0f * (1.0f + sgMathRandF());
        EnemyObjNextSubStep(obj);
        break;
    case BODY_NORMAL_MOVE:
        if ((ew->timer -= EnemySecondPerFrame()) <= 0.0f) EnemyObjPrevSubStep(obj);
        break;
    }
}

static void EnemyKillerBodyControlDamage(sfObj *obj)
{
    if (EnemyAnimeIsEnd(obj)) EnemyObjSetStep(obj, KLB_STEP_NORMAL);
}

void EnemyKillerBodyDraw(sfObj *obj) {}

// XBOX 0x000abdc0 PC 0x004a72c0
void EnemyKillerBodyDestruct(sfObj *obj)
{
    EnemyKillerBodyWork *ew;

    EnemySystemPrepare();
    ew = EnemyObjWork(obj);
    if (ew->sound_slot >= 0) EnemySoundStop(SE_KILLER_BODY, ew->sound_slot);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
    boss_body = 0;
}

/* the new skeleton takes over the spears */
// XBOX 0x000abe10 PC 0x004a7310
static void EnemyKillerBodyAnimeChangeHook(sfObj *obj)
{
    EnemyKillerBodyWork *ew;
    int i;
    sgBone *parent;

    ew = EnemyObjWork(obj);
    parent = EnemyObjGetCharaBone(obj, KLB_BONE_CHEST);
    for (i = 0; i < ew->spear_num; i++) sgBoneReplaceParent(ew->spear_bone[i], parent);
}

// XBOX 0x000abe60 PC 0x004a7360
void EnemyKillerBodyStabSpear(sgBone *bone)
{
    EnemyKillerBodyWork *ew;
    sgBone *parent;
    sfObj *obj;
    float d;
    sgVec4 vec;
    sgVec4 vec2;

    ew = EnemyObjWork(boss_body);
    ew->spear_bone[ew->spear_num] = bone;
    ew->spear_num++;
    parent = EnemyObjGetCharaBone(boss_body, KLB_BONE_CHEST);
    sgBoneSetAbsTrans(bone, sgBoneAbsTrans(bone));
    sgBoneSetAbsRot(bone, sgBoneAbsRot(bone));
    sgBoneSetParent(bone, parent);
    d = sgVector3Length(sgBoneLocalTrans(bone));
    if (d > METER(3.0f)) {                  /* it would hang in the air: pushes it in, the way it points */
        EnemyQuatToVectorZ(vec, sgBoneAbsRot(bone));
        sgVector3Sub(vec2, sgBoneAbsTrans(bone), sgBoneAbsTrans(parent));
        sgVector3Scale(vec2, vec2, (d - METER(3.0f)) / d);
        d = sgVector3Dot(vec, vec2);
        sgVector3Scale(vec, vec, d);
        sgVector3Sub(vec, sgBoneAbsTrans(bone), vec);
        sgBoneSetAbsTrans(bone, vec);
        sgBoneCalcLocalCoordinate(bone);
    }
    EnemyObjSetStep(boss_body, KLB_STEP_DAMAGE);
    if (ew->spear_num <= 4) {
        EnemyKillerBodyAnimeSet(boss_body, KLB_ANM_SPEAR1);
        EnemySoundCall(SE_KILLER_BODY_DAMAGE, 1.0f, (float *)dead_body_pos);
    } else if (ew->spear_num < KLL_SPEAR_MAX) {
        EnemyKillerBodyAnimeSet(boss_body, KLB_ANM_SPEAR2);
        EnemySoundCall(SE_KILLER_BODY_DAMAGE, 1.0f, (float *)dead_body_pos);
    } else {
        EnemyKillerBodyAnimeSet(boss_body, KLB_ANM_DAMAGE);
        ew->damage_is_effective = 1;
        EnemySoundCall(SE_KILLER_BODY_LAST_SPEAR, -1.0f, (float *)dead_body_pos);
    }
    ew->blood_count = ew->spear_num * 2;
    ew->blood_wait = 0.0f;
    obj = EnemyControlSearchObjKind(ENEMY_KIND_KILLER, 0);
    EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
    if (obj) {
        if (ew->damage_is_effective) {
            EnemyObjFlagSet(obj, ENEMY_FLAG_BLOOD_ENABLE);
            EnemyObjSetStep(obj, KLL_STEP_EVENT3);
        } else {
            EnemyObjSetStep(obj, KLL_STEP_EVENT2);
        }
    }
}

/* Walter has been hurt */
// XBOX 0x000ac0c0 PC 0x004a7610
static void EnemyKillerBodyDamage(void)
{
    EnemyKillerBodyWork *ew;

    ew = EnemyObjWork(boss_body);
    ew->additional_damage = 1;
    ew->blood_count += rand_int(5);
    EnemyKillerBodyAnimeSet(boss_body, KLB_ANM_DAMAGE);
    EnemySoundCall(SE_KILLER_BODY_DAMAGE, 1.0f, (float *)dead_body_pos);
}

/* The prototype has another static function here, EnemyKillerLastCheckUsedNavelString. No function in this file's range is left for
   it: probably nobody calls it any more and the compiler left it out */
static int EnemyKillerLastDamageIsEffective(void)
{
    EnemyKillerBodyWork *ew;

    ew = EnemyObjWork(boss_body);
    return ew->damage_is_effective;
}

// XBOX 0x000ac160 PC 0x004a76b0
int EnemyCheckStuckAllSpears(void)
{
    if (!boss_body) return 0;
    return EnemyKillerLastDamageIsEffective();
}

static void EnemyKillerDead(sfObj *obj)
{
    EventEpilogueSet();
    EventWalterKnockdownSetState();
    EnemyBattleKilledCountUpByLastHitKind(obj);
}

// XBOX 0x000ac180 PC 0x004a76d0
int EnemyKillerLastIsReadying(void)
{
    sfObj *obj;
    int r;

    obj = EnemyControlSearchObjKind(ENEMY_KIND_KILLER, 0);
    if (!obj) return 0;
    r = 0;
    switch (EnemyObjAnimeNum(obj)) {
    case EN_KIL_ANM_GUNR2:
    case EN_KIL_ANM_GUNR3:
    case EN_KIL_ANM_GUNR4:
    case EN_KIL_ANM_GUNL2:
    case EN_KIL_ANM_GUNL3:
    case EN_KIL_ANM_GUNL4:
    case EN_KIL_ANM_GUNB2:
    case EN_KIL_ANM_GUNB3:
    case EN_KIL_ANM_GUNB4:
        r = 1;
        break;
    }
    return r;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
