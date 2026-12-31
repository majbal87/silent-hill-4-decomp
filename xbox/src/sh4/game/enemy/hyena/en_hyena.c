/* sh4/game/enemy/hyena/en_hyena.c: the dogs.

   A dog wanders about (WANDER) and stops now and then to smell the ground, to lie down or to stand. A pool of blood within 20 m draws it: it goes
   there and drinks (BLOOD_SIP). It notices Henry when he runs within 7.5 m of it, touches it or hurts it; also when he is weak, but a healthy Henry
   can walk past it. Then it comes for him (APPROACH). No distance makes it lose him: it gives him up 20 seconds after it began to go for him or was
   last hurt (angry_timer; that he runs or touches it does not renew it), or when it runs against something, and does not notice him for 3 to 5
   seconds then. From far away it runs, and if he turns his back to it and his weapon is down it leaps at him (RUN_ATTACK). From near it walks up,
   growls (THREATEN) and bites (WALK_ATTACK); dogs of HYENA_TYPE_HOLD hold on to his leg after that (HOLDING). From the normal level on it can also
   leap back from him when he raises his weapon (BACKSTEP).

   EnemyHyenaHandle is called in every frame and runs one step (EnemyHyenaStep in en_hyena.h, EnemyHyenaControl...). A step does not change to the
   next one itself. It asks for it with EnemyHyenaNextStepIssue, and EnemyHyenaNextStepSet begins it at the end of the frame. Unlike the twins the
   dogs use neither en_eventdrive.c nor en_search.c: they go straight at what they want, and if something is in the way they give up for a while.

   How far each animation carries a dog is in the tables mlm_hyena_... Its spine bends after the way it has gone (EnemyHyenaFootMove), and its head
   turns to what it is after (EnemyHyenaNeckMove). The tongue is in en_hyena_tangue.c.

   No dog ever chooses Eileen, though most of the code allows for it (HYENA_TARGET_EILEEN): EnemyHyenaTargetSearch_sub looks for Henry alone. The
   leap can still hit her if she is in the way. */
#include "en_hyena.h"
#include "en_hit_effect.h"
#include "player_battle.h"
#include "sys_sound.h"
#include <math.h>

/* sounds */
#define SE_HYENA_BARK     0xea61
#define SE_HYENA_FOOT     0xea62
#define SE_HYENA_DAMAGE   0xea63                        /* these three: the harder the weapon hits, see EnemyHyenaDamageSound */
#define SE_HYENA_DAMAGE_M 0xea64
#define SE_HYENA_DAMAGE_L 0xea65
#define SE_HYENA_DIE      0xea68
#define SE_HYENA_SPRAY    0xea6a
#define SE_HYENA_HOLD     0xee48                        /* from here on: sounds that go on until they are stopped */
#define SE_HYENA_GROWL    0xee4f
#define SE_HYENA_SIP      0xee51

/* bones. The spine: root, waist, chest, lower and upper neck, head */
enum { HYENA_BONE_ROOT = 0, HYENA_BONE_WAIST = 8, HYENA_BONE_CHEST = 9, HYENA_BONE_HEAD = 0xb, HYENA_BONE_NOSE = 0x17 };
#define HYENA_BONE_PELVIS       1                       /* hind legs and tail hang on it */
#define HYENA_BONE_THIGH_R      2
#define HYENA_BONE_THIGH_L      5
#define HYENA_BONE_SHOULDER_R   0xc
#define HYENA_BONE_NECK_UPPER   0xe
#define HYENA_BONE_SHOULDER_L   0x11
#define HYENA_BONE_NECK_LOWER   0x13
#define HYENA_BONE_IK_FOOT_L    0x22                    /* these four: where the paws have to stand (IK goals); they have no parent */
#define HYENA_BONE_IK_FOOT_R    0x23
#define HYENA_BONE_IK_HAND_L    0x24
#define HYENA_BONE_IK_HAND_R    0x25

#define HIT_TYPE_BITE           5                       /* for PlayerBattleHitByType: how Henry staggers (dam_tbl in player_battle_hit.c) */

/* The sub steps (EnemyObjSubStep), named after the step they belong to (SIP_...: BLOOD_SIP). Each step begins with ENEMY_SUB_STEP_BEGIN, and most go
   through the others in this order (EnemyObjNextSubStep) */
#define WANDER_WALK             1
#define WANDER_TURN             2
#define WANDER_LAST_ROUND       3                       /* until the animation is over; then what wander_next says */
#define LIE_DOWN_GO_DOWN        1
#define LIE_DOWN_LIE            2
#define LIE_DOWN_GET_UP         3
#define SMELL_GO_ON             1
#define SIP_WAIT                1                       /* BLOOD_SIP: there is no pool yet */
#define SIP_START               2
#define SIP_DRINK               3
#define RUN_ATTACK_LEAP         1                       /* it cannot hurt anybody yet */
#define RUN_ATTACK_HURT         2                       /* its nose hurts whom it touches */
#define RUN_ATTACK_END          3                       /* until the animation is over */
#define THREATEN_READY          1
#define THREATEN_GROWL          2
#define BACKSTEP_LEAP           1
#define BACKSTEP_GROWL          2
#define BACKSTEP_ATTACK_RUN     1
#define WALK_ATTACK_BITE        1
#define HOLDING_HOLD            1
#define HOLDING_REST            2
#define ESCAPE_RUN              1
#define DAMAGE_FLINCH           1
#define DOWN_FALL               1
#define STRUGGLE_GO_ON          1
#define RISE_GET_UP             1
#define DEAD_LIE                1
#define NT_STAND                1

/* `time` frames, up to a quarter more or less */
#define TIME_RANDOM(time) ((int)((sgMathRandF() * 0.51f - 0.25f) * (float)(time)) + (time))

/* 1 if the angle is `limit` or more, to either side */
#define RAD_IS_OVER(rad, limit) ((rad) >= (limit) || (rad) <= -(limit))

/* Tells on which side of the line from a to b the point p lies, seen from above. Called only with p = 0: then it is above 0 if the direction b is to
   the right of the direction a, and below 0 if it is to the left. */
static __inline float side_xz(float *p, float *a, float *b) { return (p[0] - a[0]) * (b[2] - a[2]) - (p[2] - a[2]) * (b[0] - a[0]); }

static void EnemyHyenaControl(sfObj *obj);
static void EnemyHyenaControlInit(sfObj *obj);
static void EnemyHyenaControlWander(sfObj *obj);
static void EnemyHyenaControlDescent(sfObj *obj);
static void EnemyHyenaControlApproach(sfObj *obj);
static void EnemyHyenaControlLieDown(sfObj *obj);
static int EnemyHyenaControlSmell(sfObj *obj);
static void EnemyHyenaControlSmellTerritory(sfObj *obj);
static int EnemyHyenaCheckBloodRangeByNose(sfObj *obj, EnemySenseResult *blood_res);
static void EnemyHyenaControlBloodSip(sfObj *obj);
static int EnemyHyenaAttackEnableCheckIE16(sfObj *obj);
static void EnemyHyenaControlRunAttack(sfObj *obj);
static void EnemyHyenaFrightenDisableSet(sfObj *obj, int timer);
static void EnemyHyenaFrightenDisableUpdate(sfObj *obj);
static int EnemyHyenaFrightenDisableCheck(sfObj *obj);
static int EnemyHyenaFrighten(sfObj *obj, float src_dist);
static void EnemyHyenaControlThreaten(sfObj *obj);
static void EnemyHyenaControlBackstep(sfObj *obj);
static void EnemyHyenaControlBackstepAttack(sfObj *obj);
static void EnemyHyenaControlWalkAttack(sfObj *obj);
static void EnemyHyenaControlHolding(sfObj *obj);
static void EnemyHyenaControlEscape(sfObj *obj);
static void EnemyHyenaControlDamage(sfObj *obj);
static void EnemyHyenaControlDown(sfObj *obj);
static int EnemyHyenaHPRateDownCheck(sfObj *obj);
static void EnemyHyenaControlStruggle(sfObj *obj);
static void EnemyHyenaControlFinish(sfObj *obj);
static void EnemyHyenaControlRise(sfObj *obj);
static void EnemyHyenaSetBloodPool(sfObj *obj);
static void EnemyHyenaSetBloodPoolFast(sfObj *obj);
static void EnemyHyenaConditionDead(void);
static void EnemyHyenaControlDead(sfObj *obj);
static void EnemyHyenaControlDeadAdruptly(sfObj *obj);
static void EnemyHyenaControlDeadDemo(sfObj *obj);
static void EnemyHyenaControlNT(sfObj *obj);
static void EnemyHyenaHitCheck(sfObj *obj);
static int EnemyHyenaDamageDetect(sfObj *obj);
static int EnemyHyenaDamageIsStrikehead(sfObj *obj, EnemyBattleDamage *bd);
static int EnemyHyenaDamageEnableStamp(sfObj *obj);
static void EnemyHyenaDamageAdditional(sfObj *obj);
static int EnemyHyenaDamageSound(sfObj *obj);
static void EnemyHyenaAnimeChangeHook(sfObj *obj);
static void EnemyHyenaAnimeUpdateHook(sfObj *obj);
static float EnemyHyenaAnimeNTInterTime(sfObj *obj);
static void EnemyHyenaAnimeNTInterTimeReset(sfObj *obj);
static void EnemyHyenaAnimeSetWithSpeed(sfObj *obj, EnemyHyenaAnime anime, float speed);
static void EnemyHyenaAnimeSet(sfObj *obj, EnemyHyenaAnime anime);
static int EnemyHyenaAnimeIsEndForwardFrame(sfObj *obj, int frame);
static int EnemyHyenaIsRun(sfObj *obj);
static void EnemyHyenaNextStepIssue(sfObj *obj, int next);
static void EnemyHyenaNextStepSet(sfObj *obj);
static void EnemyHyenaControlUpperLowerHalf(sfObj *obj);
static void EnemyHyenaFootMove(sfObj *obj);
static void EnemyHyenaNeckMove(sfObj *obj);
static void EnemyHyenaSetCharaRot(sfObj *obj);
static _MotionLinkMoveParam *EnemyHyenaMotionLinkDataGet(sfObj *obj);
static _MotionLinkMoveParam *EnemyHyenaMotionLinkDamageDataGet(sfObj *obj);
static void EnemyHyenaMotionLinkMove(sfObj *obj);
static void EnemyHyenaTargetReset(sfObj *obj);
static int EnemyHyenaTargetSearch(sfObj *obj, float *pos);
static int EnemyHyenaTargetSearchPlayerRun(sfObj *obj);
static void EnemyHyenaTargetSetPlayer(sfObj *obj, EnemyHyenaTarget trgtype);
static void EnemyHyenaTargetDummyPlayerInit(sfObj *obj);
static void EnemyHyenaTargetDummyMoveUpdata(sfObj *obj);
static int EnemyHyenaTargetCheckHuman(int target);
static void EnemyHyenaTargetPosUpdate(sfObj *obj);
static void EnemyHyenaTargetRadianSet(sfObj *obj);
static int EnemyHyenaTargetRadianHorming(sfObj *obj, float horming_rad_unit);
static int EnemyHyenaDetectPlayerFront(sfObj *obj, float rad_range);
static float EnemyHyenaDetectSide(sfObj *obj, float *pos);
static int EnemyHyenaDetectPlayerBackside(sfObj *obj);
static void EnemyHyenaOldPlayerStatSet(sfObj *obj);
static PlayerExtStatus EnemyHyenaOldPlayerStat(sfObj *obj);
static void EnemyHyenaAngryTimerset(sfObj *obj, int timer);
static void EnemyHyenaAngryUpdate(sfObj *obj);
static int EnemyHyenaAngryCheck(sfObj *obj);
static void EnemyHyenaAngryCollidePlayer(sfObj *obj);
static void EnemyHyenaIgnoneBloodpoolTimerset(sfObj *obj, int timer);
static void EnemyHyenaIgnoneBloodpoolUpdate(sfObj *obj);
static int EnemyHyenaIgnoneBloodpoolCheck(sfObj *obj);
static void EnemyHyenaIgnoneTerritoryTimerset(sfObj *obj, int timer);
static void EnemyHyenaIgnoneTerritoryUpdate(sfObj *obj);
static int EnemyHyenaIgnoneTerritoryCheck(sfObj *obj);
static void EnemyHyenaIgnonePlayerTimerset(sfObj *obj, int timer);
static void EnemyHyenaIgnonePlayerUpdate(sfObj *obj);
static int EnemyHyenaIgnonePlayerCheck(sfObj *obj);
static void EnemyHyenaInvalidWalkAttackTimerset(sfObj *obj, int timer);
static void EnemyHyenaInvalidWalkAttackUpdate(sfObj *obj);
static int EnemyHyenaInvalidWalkAttackCheck(sfObj *obj);
static void EnemyHyenaSetInvalidWalkAttack(sfObj *obj);
static void EnemyHyenaLoopSoundCall(sfObj *obj, int se);
static void EnemyHyenaLoopSoundStop(sfObj *obj);
static void EnemyHyenaWalkAttackGroupInvalidUpdate(sfObj *obj);
static int EnemyHyenaWalkAttackGroupInvalidCheck(void);
static int EnemyHyenaBackStepGameLevel(void);
static int EnemyHyenaRunCornerCheck(sfObj *obj, int time);

/* shared by all dogs. ORDER. XBOX: the PC has three more here that nothing uses (chest_new_pos, chest_hit_pos, line). The Xbox program has no room
   for them: init_rot is the last at 0xbe783c, and en_jinmen.c's first stands at 0xbe7840. */
static int smell_base_cnt;                  /* how often a dog that begins to smell does it at least; set just before the step SMELL */
static int walk_attack_group_invalid_timer; /* frames in which no dog may bite: after a bite the others wait too */
static float init_rot;                      /* hands the kept direction of a dog from EnemyHyenaDataExtract to EnemyHyenaConstruct */

// XBOX 0x00091840 PC 0x0048e690
void EnemyHyenaConstruct(sfObj *obj)
{
    EnemyManageEntryType etype;
    EnemyHyenaWork *ew;
    GameObjEnemyData *pse;

    pse = GameObjGetWorkEnemy(obj);
    EnemyObjConstruct(obj, ENEMY_KIND_HYENA);
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL ||
        etype == ENEMY_MANAGE_ENTRY_TYPE_FLAG_WAIT) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    EnemyObjCharaConstruct(obj, EnemyObjType(obj), EnemyObjType(obj));
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyHyenaWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_HYENA, EnemyObjType(obj)), EnemyParameterEndurance(ENEMY_KIND_HYENA, EnemyObjType(obj)));
    /* why its middle is higher in these two stages is not known */
    if (gamew.stage == GAME_STAGE_SUBWAY || gamew.stage == GAME_STAGE_BUILDING) {
        EnemyObjSetCenterHeight(obj, METER(0.75f));
    } else {
        EnemyObjSetCenterHeight(obj, METER(0.45f));
    }

    ew->player_check = EnemySenseDataWorkGet();
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_MIDDLE, EN_CL_TYPE_NORMAL, METER(0.35f));
    EnemyClMovePartSetParent(obj, EnemyObjGetCharaBone(obj, HYENA_BONE_CHEST));
    {                                       /* where it can be hurt: a box 40 cm wide, 70 high and 100 long, its middle 40 cm in front of the waist */
        sgOBB obb;
        sgAABB aabb;

        sgVectorClear(aabb.bmin);
        sgVectorClear(aabb.bmax);
        aabb.bmin[0] = aabb.bmin[1] = aabb.bmin[2] = -METER(0.35f);
        aabb.bmax[0] = aabb.bmax[1] = aabb.bmax[2] = METER(0.35f);
        aabb.bmin[0] += METER(0.15f);
        aabb.bmax[0] -= METER(0.15f);
        aabb.bmin[2] -= METER(0.15f);
        aabb.bmax[2] += METER(0.15f);
        sgOBBFromAABB(&obb, &aabb);
        obb.mat[3][2] += METER(0.4f);
        EnemyClPartSetObbFollowBone(obj, 0, HYENA_BONE_WAIST, &obb, EN_CL_TTYPE_ENEMY_TARGET);
    }
    EnemyObjTargetPosIsMovePart(obj, METER(0.2f));

    EnemyAnimeConstruct(obj, EN_HYENA_ANM_NT);
    ew->animechange_hook = EnemyObjHookWorkAllocate(obj);
    ew->animeupdate_hook = EnemyObjHookWorkAllocate(obj);
    EnemyObjEntryAnimeChangeHook(obj, ew->animechange_hook, EnemyHyenaAnimeChangeHook);
    EnemyObjEntryAnimeUpdateHook(obj, ew->animeupdate_hook, EnemyHyenaAnimeUpdateHook);
    if (!ew->player_check) {
        EnemyObjCommitSuicide(obj);
        return;
    }

    EnemyControlEntry(obj);
    EnemyObjSetStep(obj, EN_HYENA_STEP_INIT);
    EnemyObjSetSubStep(obj, ENEMY_SUB_STEP_BEGIN);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) {
        EnemyHyenaDataExtract(obj);
    } else {
        init_rot = pse->rot;
    }
    ew->next_step = EN_HYENA_STEP_NONE;     /* also forgets what EnemyHyenaDataExtract has asked for */
    EnemyHyenaTargetReset(obj);
    EnemyHyenaAnimeNTInterTimeReset(obj);
    sgVectorClear(ew->rot);
    ew->rot[1] = init_rot;
    ew->target_rad = init_rot;
    ew->neck_now_rad = 0.0f;

    {                                       /* the points of the spine: the waist behind epos, the hind legs behind the waist */
        sgVec4 epos;

        EnemyObjGetCharaPos(obj, epos);
        CalcDirvectorXZ_Radian(ew->ffoot, ew->rot[1], METER(0.35f));
        sgVector3Add(ew->ffoot, ew->ffoot, epos);
        /* BUG (original): surely `waist` was meant. So the waist begins at epos, and EnemyHyenaFootMove pushes it to one side: the dog has a bent
           back, by 30 degrees or more, until it has walked for about a second. The two dogs that drink in the subway stay bent until they have
           finished */
        CalcDirvectorXZ_Radian(ew->bfoot, ew->rot[1] + RAD(180.0f), METER(0.25f));
        sgVector3Add(ew->waist, ew->waist, epos);
        CalcDirvectorXZ_Radian(ew->bfoot, ew->rot[1] + RAD(180.0f), METER(0.25f));
        sgVector3Add(ew->bfoot, ew->bfoot, ew->waist);
    }

    ew->tougue_mode = HYENA_TONGUE_HANGS;
    ew->tongue = EnemyHyenaTongueGetWork(obj, HYENA_TONGUE_NUM);
    if (((u32)ew->tongue & 0x4fffffff) == 0) {
        GameObjRemoveExistence(obj);
        return;
    }
    EnemyHyenaTongueInit(obj, ew->tongue, HYENA_TONGUE_NUM, init_rot);
    EnemyObjFlagSet(obj, ENEMY_FLAG_BLOOD_ENABLE);

    switch (EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) {
    case ENEMY_STATUS_DEAD:                 /* a dead dog that lies there from the beginning */
    case ENEMY_STATUS_EVENT_2:              /* the same, by the doors of the subway's toilets */
        EnemyObjSetStep(obj, EN_HYENA_STEP_DEAD_DEMO);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        break;
    default:
        if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) {
            if (EnemyBattleHP(obj) <= 0.0f) {
                EnemyObjSetStep(obj, EN_HYENA_STEP_DEAD_ABRUPTLY);
            } else {
                EnemyObjSetStep(obj, EN_HYENA_STEP_INIT);
            }
        } else if (EnemyObjFirstStatus(obj) == ENEMY_STATUS_EVENT_1) {
            EnemyObjSetStep(obj, EN_HYENA_STEP_BLOOD_SIP);      /* the two beside it, which drink its blood */
        } else {
            EnemyObjSetStep(obj, EN_HYENA_STEP_INIT);
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        break;
    }

    walk_attack_group_invalid_timer = 0;
}

// XBOX 0x00095ea0 PC 0x00492c00
void EnemyHyenaHandle(sfObj *obj)
{
    EnemyCondition cond;
    EnemyHyenaWork *ew;
    sgVec4 epos;

    EnemyHyenaWalkAttackGroupInvalidUpdate(obj);

    if (!GameObjGetExistence(obj)) return;
    /* the three dogs by the doors of the subway's toilets (scene 2): neither seen nor moving until the demo there is over */
    if (EnemyObjFirstStatus(obj) == ENEMY_STATUS_EVENT_1 || EnemyObjFirstStatus(obj) == ENEMY_STATUS_EVENT_2) {
        if (!EVENT_FLAG_CHECK(EVENT_SB02_DEMO_OVER)) return;
    }

    ew = EnemyObjWork(obj);
    cond = EnemyObjCondition(obj);
    EnemyObjCommonHandle(obj);
    if (cond == ENEMY_CONDITION_DEAD) {
        EnemyHyenaConditionDead();
    } else {
        EnemyHyenaControl(obj);
        EnemyAnimeProcess(obj);
        EnemyHyenaMotionLinkMove(obj);

        if (!ew->bone_ctrl_false) {
            EnemyHyenaFootMove(obj);
            EnemyHyenaControlUpperLowerHalf(obj);
            EnemyHyenaNeckMove(obj);
        }
        switch (ew->tougue_mode) {
        case HYENA_TONGUE_HANGS:
            EnemyHyenaTongueUpdate(obj, ew->tongue, HYENA_TONGUE_NUM);
            EnemyHyenaTongueReflectionRot(obj, ew->tongue, HYENA_TONGUE_NUM);
            break;
        case HYENA_TONGUE_STRAIGHT:         /* 67 degrees down, for drinking */
            EnemyHyenaTongueStraight(obj, ew->tongue, HYENA_TONGUE_NUM, -1.17f, ew->rot[1]);
            EnemyHyenaTongueReflectionRot(obj, ew->tongue, HYENA_TONGUE_NUM);
            break;
        }

        EnemyObjGetCharaPos(obj, epos);
        ew->old_epos_x = epos[0];
        ew->old_epos_z = epos[2];
        EnemyHyenaHitCheck(obj);
    }

    if (EnemyCheckConditionForDraw(obj)) {
        EnemyObjCharaDraw(obj);
    } else {
        EnemyObjCharaErase(obj);
    }
}

void EnemyHyenaDraw(sfObj *obj) {}

// XBOX 0x00090d30 PC 0x0048dac0
void EnemyHyenaDestruct(sfObj *obj)
{
    EnemyHyenaWork *ew;

    EnemySystemPrepare();
    ew = EnemyObjWork(obj);
    EnemyHyenaTongueDeleteWork(ew->tongue);
    EnemySenseDataWorkFree(ew->player_check);
    EnemyHyenaDataPreserve(obj);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
    EnemyHyenaLoopSoundStop(obj);
}

/* Keeps the dog while Henry is in another scene: besides what every enemy keeps its health, its direction, the side it lies on, and whether its pool
   of blood is there. */
// XBOX 0x0008f260 PC 0x0048bdb0
void EnemyHyenaDataPreserve(sfObj *obj)
{
    EnemyHyenaWork *ew;
    EnemyManageDataOne *pe;
    sfWork work;

    ew = EnemyObjWork(obj);
    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);

    pe->hp = EnemyBattleHP(obj);
    work.f = ew->rot[1];
    pe->work[0] = work;
    work.si = ew->down_lr;
    pe->work[1] = work;
    work.si = ew->set_blood;
    pe->work[2] = work;
}

// XBOX 0x00090de0 PC 0x0048db70
void EnemyHyenaDataExtract(sfObj *obj)
{
    EnemyHyenaWork *ew;
    EnemyManageDataOne *pe;
    sfWork work;
    float hp;

    ew = EnemyObjWork(obj);
    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    hp = pe->hp;
    EnemyBattleResetHP(obj, hp);

    work = pe->work[0];
    init_rot = work.f;
    work = pe->work[1];
    ew->down_lr = work.si;
    work = pe->work[2];
    ew->set_blood = work.si;
    EnemyManageDataEraseDirect(pe);
    EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_INIT);
}

/* One frame of its behavior: takes the hits of this frame, runs its step, counts the timers, and begins the next step if one was asked for. */
// XBOX 0x00095bc0 PC 0x00492960
static void EnemyHyenaControl(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    if (ew->rest_timer > 0) ew->rest_timer--;

    if (EnemyHyenaDamageDetect(obj)) {
        EnemyObjWork(obj);
        EnemyHyenaDamageAdditional(obj);
        EnemyHyenaNextStepSet(obj);
    }

    EnemyHyenaTargetPosUpdate(obj);
    switch (EnemyObjStep(obj)) {
    case EN_HYENA_STEP_INIT: EnemyHyenaControlInit(obj); break;
    case EN_HYENA_STEP_NT: EnemyHyenaControlNT(obj); break;
    case EN_HYENA_STEP_WANDER: EnemyHyenaControlWander(obj); break;
    case EN_HYENA_STEP_DESCENT: EnemyHyenaControlDescent(obj); break;
    case EN_HYENA_STEP_APPROACH: EnemyHyenaControlApproach(obj); break;
    case EN_HYENA_STEP_LIE_DOWN: EnemyHyenaControlLieDown(obj); break;
    case EN_HYENA_STEP_SMELL: EnemyHyenaControlSmell(obj); break;
    case EN_HYENA_STEP_RUN_ATTACK: EnemyHyenaControlRunAttack(obj); break;
    case EN_HYENA_STEP_WALK_ATTACK: EnemyHyenaControlWalkAttack(obj); break;
    case EN_HYENA_STEP_HOLDING: EnemyHyenaControlHolding(obj); break;
    case EN_HYENA_STEP_ESCAPE: EnemyHyenaControlEscape(obj); break;
    case EN_HYENA_STEP_DAMAGE: EnemyHyenaControlDamage(obj); break;
    case EN_HYENA_STEP_DOWN: EnemyHyenaControlDown(obj); break;
    case EN_HYENA_STEP_STRUGGLE: EnemyHyenaControlStruggle(obj); break;
    case EN_HYENA_STEP_FINISH: EnemyHyenaControlFinish(obj); break;
    case EN_HYENA_STEP_RISE: EnemyHyenaControlRise(obj); break;
    case EN_HYENA_STEP_THREATEN: EnemyHyenaControlThreaten(obj); break;
    case EN_HYENA_STEP_BACKSTEP: EnemyHyenaControlBackstep(obj); break;
    case EN_HYENA_STEP_BACKSTEP_ATTACK: EnemyHyenaControlBackstepAttack(obj); break;
    case EN_HYENA_STEP_DEAD: EnemyHyenaControlDead(obj); break;
    case EN_HYENA_STEP_DEAD_ABRUPTLY: EnemyHyenaControlDeadAdruptly(obj); break;
    case EN_HYENA_STEP_DEAD_DEMO: EnemyHyenaControlDeadDemo(obj); break;
    case EN_HYENA_STEP_BLOOD_SIP: EnemyHyenaControlBloodSip(obj); break;
    case EN_HYENA_STEP_SMELL_TERRITORY: EnemyHyenaControlSmellTerritory(obj); break;
    }

    ew->step_timer++;
    if (ew->chainsaw_damage_se_timer > 0) ew->chainsaw_damage_se_timer--;
    EnemyHyenaSetCharaRot(obj);
    EnemyHyenaAngryUpdate(obj);
    EnemyHyenaIgnoneBloodpoolUpdate(obj);
    EnemyHyenaIgnoneTerritoryUpdate(obj);
    EnemyHyenaIgnonePlayerUpdate(obj);
    EnemyHyenaInvalidWalkAttackUpdate(obj);
    EnemyHyenaFrightenDisableUpdate(obj);
    EnemyHyenaAngryCollidePlayer(obj);
    EnemyHyenaOldPlayerStatSet(obj);
    if (EnemyObjCondition(obj) != ENEMY_CONDITION_DAMAGE) EnemyBattleAutoRecover(obj);
    EnemyHyenaNextStepSet(obj);
}

// XBOX 0x00090e40 PC 0x0048dbd0
static void EnemyHyenaControlInit(sfObj *obj)
{
    sgVec4 pos;
    sgVec4 rot;

    EnemyObjGetCharaPos(obj, pos);
    EnemyObjGetCharaRot(obj, rot);
    if (EnemyClCheckHitUnder(0, pos, rot, METER(0.1f))) {             /* it stands on something */
        EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_WANDER);
    } else {
        EnemyObjSetMode(obj, 1);            /* here and everywhere below: nobody asks for the mode of a dog */
        EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_DESCENT);
    }
}

/* Walks, turns once or twice, and then smells, lies down or stands (a third of the times each). If it notices something it goes there.

   Where it turns is not quite left to chance. Farther than 7.5 m from Henry every turn is toward his side; nearer than that only the first;
   a second one goes to a side chosen at random. Probably this is meant to bring the dogs to him. */
// XBOX 0x00095270 PC 0x004921b0
static void EnemyHyenaControlWander(sfObj *obj)
{
    EnemyHyenaWork *ew;

    GameObjGetWorkEnemy(obj);
    ew = EnemyObjWork(obj);

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        ew->wander_lr = sgMathRandI() & 1;
        ew->wander_horming = 1;
        /* 1, 2 or 3. In WANDER_TURN a 1 means two turns, for it turns again when wander_cnt becomes 0; a 2 or a 3 means one */
        ew->wander_cnt = sgMathRandI() % 3 + 1;
        ew->rest_timer = TIME_RANDOM(sfSysEnvFPS() * 2);
        EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_WLK, 1.0f);
        EnemyHyenaTargetReset(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjNextSubStep(obj);
        break;
    case WANDER_WALK:                       /* walks straight on for about two seconds, then chooses how far to turn */
        if (ew->rest_timer == 0) {
            float rot;
            float unit[4] = { RAD(45.0f), RAD(60.0f), RAD(75.0f), RAD(90.0f) };
            int i;

            i = sgMathRandI() % 4;
            if (ew->wander_horming) {
                sgVec4 ppos;

                PlayerGetPos(ppos, PlayerGetCurrentType());
                if (EnemyHyenaDetectSide(obj, ppos) > 0.0f) {
                    rot = unit[i];
                } else {
                    rot = -unit[i];
                }

                if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) > METER(7.5f)) {
                    ew->wander_horming = 1;
                } else {
                    ew->wander_horming = 0;
                }
            } else {
                ew->wander_lr ^= 1;
                rot = ew->wander_lr ? unit[i] : -unit[i];
                ew->wander_horming = 1;
            }

            ew->target_rad += rot;
            ew->target_rad = sgMathAngleRegulateF(ew->target_rad);
            EnemyObjNextSubStep(obj);
        }
        break;
    case WANDER_TURN:                       /* turns, a degree a frame, while it walks on */
        if (EnemyHyenaTargetRadianHorming(obj, RAD(1.0f))) {
            int rnd;

            ew->wander_cnt--;
            if (ew->wander_cnt == 0) {
                ew->rest_timer = TIME_RANDOM(sfSysEnvFPS() * 2);
                EnemyObjSetSubStep(obj, WANDER_WALK);
                break;
            }

            rnd = sgMathRandI() % 6;        /* two in six for each. On the PC never 2 or 5 */
            switch (rnd) {
            case 0:
            case 1:
                ew->wander_next = HYENA_WANDER_SMELL;
                break;
            case 2:
            case 3:
                ew->wander_next = HYENA_WANDER_LIE_DOWN;
                break;
            default:
                ew->wander_next = HYENA_WANDER_STAND;
                break;
            }
            ew->wander_cnt = sgMathRandI() % 3 + 1;             /* no use: ENEMY_SUB_STEP_BEGIN sets it again */
            EnemyObjNextSubStep(obj);
        } else {
            break;
        }
        /* fall through */
    case WANDER_LAST_ROUND:                 /* finishes the round of the animation */
        if (EnemyAnimeIsOver(obj)) {
            if (ew->wander_next == HYENA_WANDER_SMELL) {
                smell_base_cnt = 2;
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_SMELL);
            } else if (ew->wander_next == HYENA_WANDER_LIE_DOWN) {
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_LIE_DOWN);
            } else if (ew->wander_next == HYENA_WANDER_STAND) {
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_NT);
            }
        }
        break;
    }

    if (EnemyHyenaTargetSearch(obj, ew->target_pos)) EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_APPROACH);
}

/* Falls at 9.8 m a second (EnemyHyenaHitCheck), gets faster by as much in each second, and moves forward meanwhile. Only for a dog that has no floor
   under it when it begins. */
// XBOX 0x00090eb0 PC 0x0048dc40
static void EnemyHyenaControlDescent(sfObj *obj)
{
    sgVec4 vec;
    sgVec4 rot;
    float dt;
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        ew->pow = 0.0f;
        EnemyObjSetMode(obj, 1);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjNextSubStep(obj);
    }

    if (!EnemyClLanding(obj, METER(0.875f))) {
        EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_WANDER);
        return;
    }

    EnemyObjGetCharaRot(obj, rot);
    EnemyQuatToVectorZ(vec, rot);
    sgVector3Scale(vec, vec, EnemyParameterMoveSpeed(ENEMY_KIND_HYENA, EnemyObjType(obj)));
    ew->pow += 1960.0f * dt;             /* 9.8 m */
    vec[1] += ew->pow;
    sgVector3Scale(vec, vec, dt);
    EnemyClAddMove(obj, vec);
}

/* Goes to its target: Henry, or a pool of blood. It runs if that is far away and straight ahead, otherwise it walks. The last switch decides what it
   does when it is there, and when it gives up.

   If it is after Henry, target_pos is his place or, two times in three, one that swings to and fro beside him (EnemyHyenaTargetPosUpdate), and dist is
   the distance to it; only while it runs is dist measured again, to him, in the middle of the function. */
// XBOX 0x00091cf0 PC 0x0048eb30
static void EnemyHyenaControlApproach(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 epos;
    float dist;
    float horming_rad;
    float target_rad;
    int next_anime;
    float next_anime_speed;
    PlayerExtStatus pst;

    ew = EnemyObjWork(obj);
    next_anime_speed = 1.0f;
    next_anime = -1;
    EnemyObjGetCharaPos(obj, epos);
    dist = EnemyMeasureTargetDist(ew->target_pos, epos);
    target_rad = sgMathAngleRegulateF(CalcRadianXZ_V2V(ew->target_pos, epos) - ew->rot[1]);

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        switch (ew->target) {
        case HYENA_TARGET_HENRY:
        case HYENA_TARGET_EILEEN:
            if (dist >= METER(4.0f) && !RAD_IS_OVER(target_rad, RAD(3.0f))) {
                next_anime_speed = 1.0f;
                next_anime = EN_HYENA_ANM_RUN;
            } else {
                next_anime_speed = 1.0f;
                next_anime = EN_HYENA_ANM_WLK2;
            }
            break;
        case HYENA_TARGET_BLOOD:
        case HYENA_TARGET_TERRITORY:
        default:
            if (dist >= METER(6.0f) && !RAD_IS_OVER(target_rad, RAD(3.0f))) {
                next_anime_speed = 1.0f;
                next_anime = EN_HYENA_ANM_RUN;
            } else {
                next_anime_speed = 1.0f;
                next_anime = EN_HYENA_ANM_WLK;
            }
            break;
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyObjNextSubStep(obj);
        break;
    }

    /* change between running and walking? */
    switch (ew->target) {
    case HYENA_TARGET_HENRY:
    case HYENA_TARGET_EILEEN:
        if (!EnemyHyenaIsRun(obj) && EnemyAnimeIsOver(obj) && dist >= METER(4.0f) && !RAD_IS_OVER(target_rad, RAD(3.0f))) {
            next_anime_speed = 1.0f;
            next_anime = EN_HYENA_ANM_RUN;
        } else if (EnemyHyenaIsRun(obj) && dist < METER(2.0f)) {
            pst = player_ext_info[ew->target_player].status;
            if (ew->run_attack_cnt >= 2) {                      /* two leaps have missed him: it comes walking */
                next_anime_speed = 1.0f;
                next_anime = EN_HYENA_ANM_WLK2;
                ew->run_attack_cnt = 0;
            } else if (pst == PLAYER_STAT_READY || pst == PLAYER_STAT_LOCK || pst == PLAYER_STAT_ATTACK) {        /* his weapon is up */
                next_anime_speed = 1.0f;
                next_anime = EN_HYENA_ANM_WLK2;
            }
        }
        break;
    case HYENA_TARGET_BLOOD:
    case HYENA_TARGET_TERRITORY:
        if (!EnemyHyenaIsRun(obj) && EnemyAnimeIsOver(obj) && dist >= METER(6.0f) && !RAD_IS_OVER(target_rad, RAD(3.0f))) {
            next_anime_speed = 1.0f;
            next_anime = EN_HYENA_ANM_RUN;
        } else if (EnemyHyenaIsRun(obj) && dist < METER(4.0f)) {
            next_anime = EN_HYENA_ANM_WLK;
            next_anime_speed = 1.0f;
        }
        break;
    }
    if (EnemyHyenaRunCornerCheck(obj, sfSysEnvFPS() / 4)) ew->flag[0] = 1;          /* it runs against something */

    if (EnemyHyenaIsRun(obj) && EnemyHyenaAnimeIsEndForwardFrame(obj, 6)) {
        if (RAD_IS_OVER(target_rad, RAD(3.0f))) {
            switch (ew->target) {
            case HYENA_TARGET_HENRY:
            case HYENA_TARGET_EILEEN:
                next_anime = EN_HYENA_ANM_WLK2;
                next_anime_speed = 1.0f;
                break;
            case HYENA_TARGET_BLOOD:
            case HYENA_TARGET_TERRITORY:
                break;
            }
        }
    }

    /* turns to the target, by horming_rad a frame at most. BUG (original): from 1 m to 30 cm the angle was surely meant to grow from 3 to 6 degrees;
       (METER(1.0f) - dist) / 140.0f would do that. As it is, it jumps to 7.3 degrees at 1 m and shrinks to 4.3 */
    if (dist >= METER(1.0f)) {
        horming_rad = RAD(3.0f);
    } else if (dist <= 60.0f) {             /* 30 cm; METER(0.3f) has another last digit */
        horming_rad = RAD(6.0f);
    } else {
        horming_rad = RAD(3.0f) + RAD(3.0f) * (dist / 140.0f);
    }
    if (!(EnemyHyenaTargetCheckHuman(ew->target) && EnemyHyenaIsRun(obj) &&
          (dist = EnemyPlayerDistance(obj, ew->target_player)) < METER(2.75f))) {         /* running, it goes straight on when he is that near */
        EnemyHyenaTargetRadianSet(obj);
        EnemyHyenaTargetRadianHorming(obj, horming_rad);
    }

    if (next_anime != -1) EnemyHyenaAnimeSetWithSpeed(obj, next_anime, next_anime_speed);

    switch (ew->target) {
    case HYENA_TARGET_HENRY:
    case HYENA_TARGET_EILEEN:
        /* it has been after him for 20 seconds: gives up and does not notice him for five. anime_just_set: never
           true */
        if (!EnemyHyenaAngryCheck(obj) && (EnemyAnimeIsOver(obj) || ew->anime_just_set)) {
            EnemyHyenaIgnonePlayerTimerset(obj, sfSysEnvFPS() * 5);
            EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_WANDER);
        } else if (EnemyHyenaIsRun(obj) && ew->flag[0]) {       /* it ran against something */
            EnemyHyenaIgnonePlayerTimerset(obj, sfSysEnvFPS() * 3);
            EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_WANDER);
        } else if (EnemyHyenaIsRun(obj) && dist <= METER(2.25f) && EnemyHyenaDetectPlayerBackside(obj) &&
                   player_ext_info[ew->target_player].status != PLAYER_STAT_READY &&
                   player_ext_info[ew->target_player].status != PLAYER_STAT_LOCK &&
                   player_ext_info[ew->target_player].status != PLAYER_STAT_ATTACK) {
            /* he does not look, and his weapon is down */
            EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_RUN_ATTACK);
        } else if (!EnemyHyenaIsRun(obj) && dist <= METER(1.5f) && EnemyHyenaDetectPlayerFront(obj, RAD(15.0f)) &&
                   !EnemyHyenaInvalidWalkAttackCheck(obj)) {
            EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_THREATEN);
        } else if (!EnemyHyenaIsRun(obj) && dist < METER(3.0f) && EnemyHyenaFrighten(obj, -1.0f) && EnemyHyenaBackStepGameLevel()) {
            EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_STY3, 1.0f);
            EnemyAnimeSetFrame(obj, 0);
            EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_BACKSTEP);
        }
        break;
    case HYENA_TARGET_BLOOD:
        if (EnemyHyenaTargetSearchPlayerRun(obj)) break;        /* it goes on in this step, but after Henry */

        if (ew->step_timer >= sfSysEnvFPS() * 15) {
            EnemyHyenaIgnoneBloodpoolTimerset(obj, sfSysEnvFPS() * 15);
            EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_WANDER);
        } else if (EnemyHyenaIsRun(obj) && ew->flag[0]) {
            EnemyHyenaIgnoneBloodpoolTimerset(obj, sfSysEnvFPS() * 5);
            EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_WANDER);
        } else if (EnemyHyenaCheckBloodRangeByNose(obj, &ew->blood_res) && EnemyAnimeIsOver(obj)) {
            EnemyHyenaAnimeSet(obj, EN_HYENA_ANM_NT);
            EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_BLOOD_SIP);
        }
        break;
    case HYENA_TARGET_TERRITORY:            /* never: see EnemyHyenaTargetSearch_sub */
        if (EnemyHyenaTargetSearchPlayerRun(obj)) break;

        if (ew->step_timer >= sfSysEnvFPS() * 15) {
            EnemyHyenaIgnoneTerritoryTimerset(obj, sfSysEnvFPS() * 15);
            EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_WANDER);
        } else if (EnemyHyenaIsRun(obj) && ew->flag[0]) {
            EnemyHyenaIgnoneTerritoryTimerset(obj, sfSysEnvFPS() * 5);
            EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_WANDER);
        } else if (dist <= METER(0.75f) && EnemyAnimeIsOver(obj)) {
            smell_base_cnt = 8;
            EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_SMELL_TERRITORY);
        }
        break;
    }
}

/* Lies down for 10 to 13 seconds and gets up again, unless it notices something. */
// XBOX 0x00095640 PC 0x00492590
static void EnemyHyenaControlLieDown(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        ew->target_find = 0;
        EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_STY5, 1.0f);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjNextSubStep(obj);
        break;
    case LIE_DOWN_GO_DOWN:                  /* lies down */
        if (EnemyAnimeIsEnd(obj)) {
            ew->play_anime_times = sgMathRandI() % 5 + 15;
            EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_STY4, 1.0f);
            EnemyObjNextSubStep(obj);
        }
        break;
    case LIE_DOWN_LIE:                      /* lies. play_anime_times: rounds of 20 frames */
        if (EnemyAnimeIsOver(obj)) {
            if (ew->target_find) {
                ew->target_find = 0;
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_APPROACH);
            } else if (--ew->play_anime_times <= 0) {
                EnemyAnimeSet(obj, EN_HYENA_ANM_STY5);      /* gets up: the same animation backwards */
                EnemyAnimeSetFrame(obj, -1);
                EnemyAnimeSetSpeed(obj, -1.0f);
                EnemyObjNextSubStep(obj);
            } else {
                EnemyObjSetSubStep(obj, LIE_DOWN_LIE);      /* it is that already */
            }
        }
        break;
    case LIE_DOWN_GET_UP:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_NT, 1.0f);
            EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_WANDER);
        }
        break;
    }

    if (!ew->target_find && EnemyHyenaTargetSearch(obj, ew->target_pos)) ew->target_find = 1;
}

/* Smells the ground, smell_base_cnt times or once more. Returns 1 when it has finished; nobody asks. Only a running Henry, or his touch,
   takes it away; blood does not. */
// XBOX 0x00092670 PC 0x0048f4f0
static int EnemyHyenaControlSmell(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        ew->target_find = 0;
        ew->play_anime_times = smell_base_cnt + (sgMathRandI() & 1);
        EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_STY1, 1.0f);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjNextSubStep(obj);
        break;
    case SMELL_GO_ON:
        if (EnemyAnimeIsOver(obj)) {
            if (ew->target_find) {
                ew->target_find = 0;
                EnemyHyenaIgnoneTerritoryTimerset(obj, sfSysEnvFPS() * 15);
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_APPROACH);
                EnemyObjNextSubStep(obj);
                return 1;
            }

            if (--ew->play_anime_times <= 0) {
                EnemyHyenaIgnoneTerritoryTimerset(obj, sfSysEnvFPS() * 15);
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_WANDER);
                EnemyObjNextSubStep(obj);
                return 1;
            }
            EnemyObjSetSubStep(obj, SMELL_GO_ON);     /* it is that already */
        }
        break;
    }

    if (EnemyHyenaTargetSearchPlayerRun(obj)) ew->target_find = 1;
    return 0;
}

/* never: EnemyHyenaTargetSearch_sub never finds a territory */
static void EnemyHyenaControlSmellTerritory(sfObj *obj)
{
    EnemyObjWork(obj);
    EnemyHyenaControlSmell(obj);
}

/* Returns 1 if its nose is over the pool blood_res. */
// XBOX 0x0008f2b0 PC 0x0048be00
static int EnemyHyenaCheckBloodRangeByNose(sfObj *obj, EnemySenseResult *blood_res)
{
    sgVec4 nose;

    EnemyObjWork(obj);
    EnemyObjGetCharaBonePos(obj, HYENA_BONE_NOSE, nose);
    return EnemyMeasureTargetDist(blood_res->pos, nose) <= EnemySenseGetBloodRange(blood_res);
}

/* Drinks from a pool of blood, 3 or 4 times two seconds, then takes no notice of blood for 15 seconds. It drinks only for the look of it: neither its
   health nor the pool changes. A running Henry takes it away, but only at the end of a round; his touch at once. */
// XBOX 0x00092820 PC 0x0048f690
static void EnemyHyenaControlBloodSip(sfObj *obj)
{
    EnemyHyenaWork *ew;
    int bloodsip_end;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        ew->target_find = 0;
        if (ew->blood_res.obj) {            /* it has come here for a pool */
            EnemyObjSetSubStep(obj, SIP_START);
        } else {
            EnemyHyenaAnimeSet(obj, EN_HYENA_ANM_NT);
            EnemyObjSetSubStep(obj, SIP_WAIT);
        }
        break;
    case SIP_WAIT:                          /* a dog that begins with this step (ENEMY_STATUS_EVENT_1): waits for a pool to appear */
        if (EnemySenseSmellOfBlood(&ew->blood_res, obj, METER(20.0f))) {
            ew->target = HYENA_TARGET_BLOOD;
            sgVectorCopy(ew->target_pos, ew->blood_res.pos);
            EnemyObjSetSubStep(obj, SIP_START);
        }
        break;
    case SIP_START:                         /* begins to drink */
        ew->play_anime_times = sgMathRandI() % 2 + 3;
        EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_STY2, 1.0f);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case SIP_DRINK:                         /* drinks. flag[0]: the sound has begun; flag[1]: the first round is over */
        if (!ew->flag[0] && EnemyAnimeNowFrame(obj) > 8) {
            EnemyHyenaLoopSoundCall(obj, SE_HYENA_SIP);
            ew->flag[0] = 1;
        }

        bloodsip_end = 0;
        if (ew->flag[0] && ew->flag[1]) {
            if (!EnemyHyenaCheckBloodRangeByNose(obj, &ew->blood_res)) bloodsip_end = 1;
        }
        if (EnemyAnimeIsOver(obj)) {
            ew->flag[1] = 1;
            if (--ew->play_anime_times <= 0) bloodsip_end = 1;
            if (ew->target_find) {
                EnemyHyenaIgnoneBloodpoolTimerset(obj, sfSysEnvFPS() * 15);
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_APPROACH);
                break;
            }
        }

        if (bloodsip_end) {
            EnemyHyenaIgnoneBloodpoolTimerset(obj, sfSysEnvFPS() * 15);
            EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_NT, 1.0f);
            EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_WANDER);
        }
        break;
    }

    if (EnemyHyenaTargetSearchPlayerRun(obj)) ew->target_find = 1;
}

/* Returns 0 if a wall is between the dog and Henry, so that it cannot bite through it. It looks only in scene 16 of the home world (ie16); everywhere
   else it returns 1. */
// XBOX 0x0008f300 PC 0x0048be50
static int EnemyHyenaAttackEnableCheckIE16(sfObj *obj)
{
    sgVec4 epos;
    sgVec4 ppos;
    sgLine line;
    int hit_num;
    int ret;

    EnemyObjWork(obj);
    if (gamew.stage != GAME_STAGE_HOME || gamew.scene != 16) return 1;

    EnemyObjGetCharaPos(obj, epos);
    epos[1] -= METER(0.45f);
    PlayerGetPos(ppos, PlayerGetCurrentType());
    ppos[1] -= METER(0.45f);
    sgVectorCopy(line.start, epos);
    sgVectorCopy(line.end, ppos);

    hit_num = sfMaphitTestLine(&line);
    ret = hit_num == 0;
    return ret;
}

/* ---------------------------------------------------------------- the attacks, and what goes before and after them */

/* Leaps at Henry out of the run. From frame 6 to 15 of the animation a ball of 30 cm around its nose hurts him, or Eileen. If it hits, the dog stays
   with him, otherwise it runs on past him (ESCAPE). */
// XBOX 0x00092cb0 PC 0x0048fb20
static void EnemyHyenaControlRunAttack(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        ew->run_attack_cnt++;
        EnemySoundCallTX(obj, SE_HYENA_BARK);
        EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_ATT1, 1.0f);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyObjNextSubStep(obj);
        break;
    case RUN_ATTACK_LEAP:
        if (EnemyAnimeNowFrame(obj) >= 5) {
            /* BUG (original): EnemyParameterAttackPoint wants the number of the attack, 1 to 3, not EN_PARAM_... So here and in WALK_ATTACK it gives
               the value for the first attack. For the dogs all three are the same, so nothing comes of it */
            if (EnemyBattleAttackStart(obj, 0, BAK_HYENA_DASH,
                                       EnemyParameterAttackPoint(ENEMY_KIND_HYENA, EnemyObjType(obj), EN_PARAM_ATTACK_POINT),
                                       EnemyParameterAttackPoint(ENEMY_KIND_HYENA, EnemyObjType(obj), EN_PARAM_ATTACK_POINT) * 3.0f,
                                       SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE)) {
                EnemyObjNextSubStep(obj);
            }
        }
        break;
    case RUN_ATTACK_HURT:
        if (EnemyAnimeNowFrame(obj) >= 5 && EnemyAnimeNowFrame(obj) <= 15) {
            if (EnemyHyenaAttackEnableCheckIE16(obj)) {
                EnemyBattleAttackChangePos(obj, 0, sgBoneAbsTrans(EnemyObjGetCharaBone(obj, HYENA_BONE_NOSE)), 60.0f);
                if (EnemyBattleAttackResult(obj, 0)) {          /* somebody is hit */
                    ew->flag[0] = 1;
                    EnemyBattleAttackEnd(obj, 0);
                    EnemyObjNextSubStep(obj);
                }
            }
        } else {
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjNextSubStep(obj);
        }
        break;
    case RUN_ATTACK_END:
        if (EnemyAnimeIsEnd(obj)) {
            if (ew->flag[0]) {
                ew->run_attack_cnt = 0;
                EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_NT, 1.0f);
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_APPROACH);
            } else {
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_ESCAPE);
            }
        }
        break;
    }
}

static void EnemyHyenaFrightenDisableSet(sfObj *obj, int timer)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    ew->frighten_disable_timer = timer;
}

static void EnemyHyenaFrightenDisableUpdate(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    if (ew->frighten_disable_timer > 0) ew->frighten_disable_timer--;
}

static int EnemyHyenaFrightenDisableCheck(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    return ew->frighten_disable_timer > 0;
}

/* Returns 1 if Henry frightens it, and then 0 for the next three seconds. He must look the other way than the dog does, within 30 degrees: that is,
   he mostly looks at it. Then, in each frame, the chance is: 10% if he attacks; about 9% if his weapon is up without a target, 2% with one; and 2%
   more if he is nearer than 1 m, and 2% more if nearer than src_dist (below 0: that does not count). */
// XBOX 0x00090fa0 PC 0x0048dd40
static int EnemyHyenaFrighten(sfObj *obj, float src_dist)
{
    EnemyHyenaWork *ew;
    float dist;
    int frighten;
    float dot;

    ew = EnemyObjWork(obj);
    if (EnemyHyenaFrightenDisableCheck(obj)) return 0;
    if (!EnemyHyenaTargetCheckHuman(ew->target)) return 0;

    {
        sgVec4 evec;
        sgVectorClear(evec);

        CalcDirvectorUnitXZ_Radian(evec, ew->rot[1]);
        {
            sgVec4 pvec;
            sgVectorClear(pvec);

            CalcDirvectorUnitXZ_Radian(pvec, playerw[ew->target_player].rot[1]);
            dot = sgVector3Dot(evec, pvec);
        }
    }
    if (!(dot <= -0.86)) return 0;

    frighten = 0;
    if (player_ext_info[ew->target_player].status == PLAYER_STAT_ATTACK && sgMathRandI() % 10 == 0) {
        frighten = 1;
    } else if (player_ext_info[ew->target_player].status == PLAYER_STAT_READY &&
               /* BUG (original): with || in place of && one of the three is always true. Surely this chance was meant only for the moment
                  in which he raises his weapon; as it is, it comes in every frame, on top of the 2% below */
               (EnemyHyenaOldPlayerStat(obj) != PLAYER_STAT_READY || EnemyHyenaOldPlayerStat(obj) != PLAYER_STAT_LOCK ||
                EnemyHyenaOldPlayerStat(obj) != PLAYER_STAT_ATTACK) && sgMathRandI() % 15 == 0) {
        frighten = 1;
    } else if ((player_ext_info[ew->target_player].status == PLAYER_STAT_READY ||
                player_ext_info[ew->target_player].status == PLAYER_STAT_LOCK) && sgMathRandI() % 45 == 0) {
        frighten = 1;
    } else {
        dist = EnemyPlayerDistance(obj, ew->target_player);
        if (dist < METER(1.0f) && sgMathRandI() % (int)(1.6f * sfSysEnvFPS()) == 0) {
            frighten = 1;
        } else if (src_dist >= 0.0f) {
            if (dist < src_dist && sgMathRandI() % (int)(1.6f * sfSysEnvFPS()) == 0) frighten = 1;
        }
    }

    if (frighten) {
        EnemyHyenaFrightenDisableSet(obj, sfSysEnvFPS() * 3);
        return 1;
    }
    return 0;
}

/* Stands before Henry and growls for about seven seconds. It bites (WALK_ATTACK) when he moves 1.5 m away from where he was, at random while he is
   within 1.5 m (1 of 30 frames), or when the time is over and he is in front of it. If a dog has bitten just before, it walks up to him again instead
   (APPROACH). It leaps back if he frightens it. It turns after him only until about five seconds are left. */
// XBOX 0x00092ef0 PC 0x0048fd60
static void EnemyHyenaControlThreaten(sfObj *obj)
{
    EnemyHyenaWork *ew;
    int next;
    sgVec4 ppos;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        PlayerGetPos(ppos, PlayerGetCurrentType());
        sgVectorCopy(ew->ppos, ppos);
        ew->flag[0] = 1;
        EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_STY6, 2.0f);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyObjNextSubStep(obj);
        break;
    case THREATEN_READY:                    /* gets ready. The speed 2 has no effect: see EnemyHyenaAnimeSetWithSpeed */
        if (EnemyAnimeIsEnd(obj)) {
            ew->rest_timer = TIME_RANDOM(sfSysEnvFPS() * 7);
            EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_STY3, 1.0f);
            EnemyHyenaLoopSoundCall(obj, SE_HYENA_GROWL);
            ew->src_threaten_dist = EnemyPlayerDistance(obj, ew->target_player);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
            EnemyObjNextSubStep(obj);
        }
        break;
    case THREATEN_GROWL:                    /* growls. Of the reasons below the last one that is true counts */
        if (ew->rest_timer <= sfSysEnvFPS() * 7 * 3 / 4) ew->flag[0] = 0;
        next = -1;

        PlayerGetPos(ppos, PlayerGetCurrentType());
        if (EnemyMeasureTargetDist(ew->ppos, ppos) >= METER(1.5f)) {
            if (!EnemyHyenaWalkAttackGroupInvalidCheck()) {
                next = EN_HYENA_STEP_WALK_ATTACK;
            } else {
                next = EN_HYENA_STEP_APPROACH;
            }
        }

        if (EnemyPlayerDistance(obj, ew->target_player) <= METER(1.5f) && sgMathRandI() % 30 == 0) {
            if (!EnemyHyenaWalkAttackGroupInvalidCheck()) {
                next = EN_HYENA_STEP_WALK_ATTACK;
            } else {
                next = EN_HYENA_STEP_APPROACH;
            }
        } else if (ew->rest_timer == 0) {
            if (EnemyHyenaDetectPlayerFront(obj, RAD(45.0f))) {
                if (!EnemyHyenaWalkAttackGroupInvalidCheck()) {
                    next = EN_HYENA_STEP_WALK_ATTACK;
                } else {
                    next = EN_HYENA_STEP_APPROACH;
                }
            } else {
                next = EN_HYENA_STEP_APPROACH;
            }
        } else if (EnemyHyenaFrighten(obj, ew->src_threaten_dist) && ew->old_step != EN_HYENA_STEP_BACKSTEP && EnemyHyenaBackStepGameLevel()) {
            next = EN_HYENA_STEP_BACKSTEP;                      /* but not if it has come from there just now */
        } else if (ew->rest_timer > sfSysEnvFPS() * 7 / 2) {
            if (EnemyPlayerDistance(obj, ew->target_player) >= METER(4.0f)) next = EN_HYENA_STEP_APPROACH;
        }

        if (next != -1) EnemyHyenaNextStepIssue(obj, next);
        break;
    }

    if (ew->flag[0]) {
        EnemyHyenaTargetRadianSet(obj);
        EnemyHyenaTargetRadianHorming(obj, RAD(3.0f));
    }
}

/* Leaps back 1.4 m and growls for a moment. If he is in front of it then (within 24 degrees to a side), it runs at him (BACKSTEP_ATTACK) in one of
   three cases at the normal level and in half of them at the hard level; otherwise it goes on growling (THREATEN), at the easy level always. */
// XBOX 0x00093350 PC 0x004901c0
static void EnemyHyenaControlBackstep(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 epos;
    float target_rad;
    int next;

    ew = EnemyObjWork(obj);
    EnemyObjGetCharaPos(obj, epos);
    target_rad = sgMathAngleRegulateF(CalcRadianXZ_V2V(ew->target_pos, epos) - ew->rot[1]);

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_WLKB, 1.0f);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyObjNextSubStep(obj);
        break;
    case BACKSTEP_LEAP:
        if (EnemyHyenaAnimeIsEndForwardFrame(obj, 4)) {
            EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_STY3, 1.0f);
            EnemyObjNextSubStep(obj);
        }
        break;
    case BACKSTEP_GROWL:
        if (EnemyAnimeIsOver(obj)) {
            switch (gamew.level) {
            case ACTION_LEVEL_BEGINNER:
            case ACTION_LEVEL_EASY:
                next = EN_HYENA_STEP_THREATEN;
                break;
            case ACTION_LEVEL_NORMAL:
                if (sgMathRandI() % 3 == 0 &&   /* one time in three */
                    target_rad < RAD(24.0f) && target_rad > -RAD(24.0f)) {
                    next = EN_HYENA_STEP_BACKSTEP_ATTACK;
                } else {
                    next = EN_HYENA_STEP_THREATEN;
                }
                break;
            case ACTION_LEVEL_HARD:         /* ACTION_LEVEL_BEGINNER and ..._MANIA never come: GameSetGameLevel */
                if (sgMathRandI() % 2 == 0 && target_rad < RAD(24.0f) && target_rad > -RAD(24.0f)) {
                    next = EN_HYENA_STEP_BACKSTEP_ATTACK;
                } else {
                    next = EN_HYENA_STEP_THREATEN;
                }
                break;
            }
            EnemyHyenaNextStepIssue(obj, next);
        }
        break;
    }
}

/* Runs straight on, without turning, and leaps when Henry is within 2.25 m.
   BUG (original): nothing else ends this step. If he is not near its path the dog runs on, along walls, until it is stuck, and runs there on
   the spot until he comes near or hurts it. */
// XBOX 0x00093610 PC 0x004904a0
static void EnemyHyenaControlBackstepAttack(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 epos;
    float dist;

    ew = EnemyObjWork(obj);
    EnemyObjGetCharaPos(obj, epos);
    dist = EnemyMeasureTargetDist(ew->target_pos, epos);

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_RUN, 1.0f);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyObjNextSubStep(obj);
        break;
    case BACKSTEP_ATTACK_RUN:
        if (EnemyHyenaIsRun(obj) && dist <= METER(2.25f)) EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_RUN_ATTACK);
        break;
    }
}

/* Bites. It hits if from frame 3 to 10 of the animation its nose comes within 55 cm of one of his ankles. After that no dog bites for a while: 5.5
   seconds at the easy level, 3.5 at the normal, 1 at the hard level, and 1.5 more after a dog of HYENA_TYPE_HOLD. */
// XBOX 0x00093760 PC 0x004905e0
static void EnemyHyenaControlWalkAttack(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 epos;
    sgLine eline;
    float distl;
    float distr;
    sgVec4 ppos;
    sgVec4 near_p;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemySoundCallTX(obj, SE_HYENA_BARK);
        EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_ATT2, 1.0f);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyObjNextSubStep(obj);
        break;
    case WALK_ATTACK_BITE:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_NT, 1.0f);
            EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_APPROACH);
            break;
        }
        if (EnemyAnimeNowFrame(obj) >= 3 && EnemyAnimeNowFrame(obj) <= 10) {
            if (!EnemyHyenaAttackEnableCheckIE16(obj)) break;

            EnemyObjGetCharaBonePos(obj, HYENA_BONE_NOSE, epos);
            PlayerBattleGetHitPos(ppos, ew->target_player, HOLD_AT_FOOT_L);
            if (EnemyMeasureTargetDist(epos, ppos) > 110.0f) {
                PlayerBattleGetHitPos(ppos, ew->target_player, HOLD_AT_FOOT_R);
                if (EnemyMeasureTargetDist(epos, ppos) > 110.0f) break;
            }

            switch (gamew.level) {
            case ACTION_LEVEL_BEGINNER:
            case ACTION_LEVEL_EASY:
                walk_attack_group_invalid_timer = 5.5f * sfSysEnvFPS();
                break;
            case ACTION_LEVEL_HARD:
                walk_attack_group_invalid_timer = 1.0f * sfSysEnvFPS();
                break;
            case ACTION_LEVEL_NORMAL:
                walk_attack_group_invalid_timer = 3.5f * sfSysEnvFPS();
                break;
            }

            /* takes hold of the leg that is nearer to the line from its place through its nose, for two seconds */
            if (EnemyObjType(obj) == HYENA_TYPE_HOLD) {
                walk_attack_group_invalid_timer += (int)(1.5f * sfSysEnvFPS());
                EnemyObjGetCharaPos(obj, eline.start);
                EnemyObjGetCharaBonePos(obj, HYENA_BONE_NOSE, eline.end);
                PlayerBattleGetHitPos(ppos, ew->target_player, HOLD_AT_FOOT_L);
                distl = sgPointToInfiniteLineNearestPoint(ppos, &eline, near_p);
                PlayerBattleGetHitPos(ppos, ew->target_player, HOLD_AT_FOOT_R);
                distr = sgPointToInfiniteLineNearestPoint(ppos, &eline, near_p);
                if (distl <= distr) {
                    ew->target_bodypart = HOLD_AT_FOOT_L;
                } else {
                    ew->target_bodypart = HOLD_AT_FOOT_R;
                }

                if (PlayerBattleHitHoldSet(ew->target_player, ew->target_bodypart, 2.0f,
                                           EnemyParameterAttackPoint(ENEMY_KIND_HYENA, EnemyObjType(obj), EN_PARAM_ATTACK_POINT2))) {
                    EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_HOLDING);
                }
            } else {
                PlayerBattleHitByType(EnemyParameterAttackPoint(ENEMY_KIND_HYENA, EnemyObjType(obj), EN_PARAM_ATTACK_POINT2),
                                      HIT_TYPE_BITE, epos);
                EnemyHyenaSetInvalidWalkAttack(obj);
                EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_NT, 1.0f);
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_APPROACH);
            }
        }
        break;
    }
}

/* Holds his leg with its teeth, until he gets free (after two seconds, or sooner: player_battle_damage.c), has been dead for half a second, or the
   dog is pushed away: its nose is 25 cm farther from where the leg was than at first. Then it stands for a second and goes on.

   BUG (original): if Eileen or Walter hurts the dog meanwhile, EnemyHyenaDamageDetect frees Henry, but nobody calls EnemyClExistPlayerMove. From then
   on the two do not stop each other any more, they can walk through each other, until the dog has held him once more. */
// XBOX 0x00093c00 PC 0x00490a60
static void EnemyHyenaControlHolding(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 epos;
    sgVec4 new_epos;
    sgVec4 ppos;
    sgVec4 dir;
    sgVec4 move;
    sgBone *bone;
    sgVec4 nose;
    static float dist = METER(0.7f);             /* how far from his leg it stands */

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        /* stands so that it looks at that leg. 6 and 3: the bones above the ankles */
        EnemyObjGetCharaPos(obj, epos);
        if (ew->target_bodypart == HOLD_AT_FOOT_L) {
            bone = sfCharacterBone(playerw[ew->target_player].obj, 6);
            sgBoneGetAbsTrans(bone, ppos);
        } else {
            bone = sfCharacterBone(playerw[ew->target_player].obj, 3);
            sgBoneGetAbsTrans(bone, ppos);
        }
        sgVectorCopy(ew->holding_pos, ppos);
        sgVector3Sub(dir, ppos, epos);
        dir[1] = 0.0f;
        sgVector3Normalize(dir, dir);
        ew->rot[1] = CalcRadianXZ_V2V(dir, sg_vector_zero);
        sgVector3Neg(dir, dir);
        sgVector3Scale(dir, dir, dist);
        sgVector3Add(new_epos, ppos, dir);
        sgVector3Sub(move, new_epos, epos);
        move[1] = move[3] = 0.0f;
        EnemyClIgnorePlayerMove(obj);       /* he is no obstacle for it now */
        EnemyClAddMove(obj, move);

        EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_ATT3, 1.0f);
        EnemyHyenaLoopSoundCall(obj, SE_HYENA_HOLD);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_SEIZE);
        EnemyObjNextSubStep(obj);
        EnemyObjGetCharaBonePos(obj, HYENA_BONE_NOSE, nose);
        ew->holding_dist = EnemyMeasureTargetDist(ew->holding_pos, nose);
        /* fall through */
    case HOLDING_HOLD: {                    /* holds. wk[0]: frames since he died */
        char holding_end;

        if (player_ext_info[ew->target_player].status == PLAYER_STAT_DEAD) ew->wk[0].si++;
        holding_end = 0;
        if (PlayerBattleHitGetHoldStatus(ew->target_player) != HOLD_HELD) {
            holding_end = 1;
        } else if (ew->wk[0].si > sfSysEnvFPS() / 2) {
            holding_end = 1;
        } else {
            float now_holding_dist;

            EnemyObjGetCharaBonePos(obj, HYENA_BONE_NOSE, nose);
            now_holding_dist = EnemyMeasureTargetDist(ew->holding_pos, nose);
            if (now_holding_dist > ew->holding_dist + METER(0.25f)) {
                PlayerBattleHitHoldRelease(ew->target_player);
                holding_end = 1;
            }
        }

        if (holding_end) {
            ew->rest_timer = sfSysEnvFPS();
            EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_NT, 1.0f);
            EnemyClExistPlayerMove(obj);
            EnemyObjNextSubStep(obj);
        }
        break;
    }
    case HOLDING_REST:
        if (ew->rest_timer == 0) {
            EnemyHyenaSetInvalidWalkAttack(obj);
            EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_APPROACH);
        }
        break;
    }
}

/* After a leap that missed: runs straight on for up to two seconds, or until it is 5 m away from Henry or runs against something. Then it comes
   back. */
// XBOX 0x00094010 PC 0x00490ea0
static void EnemyHyenaControlEscape(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        ew->play_anime_times = (sgMathRandI() & 1) + 3;
        EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_RUN, 1.0f);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        EnemyObjNextSubStep(obj);
        break;
    case ESCAPE_RUN:
        if (EnemyHyenaRunCornerCheck(obj, sfSysEnvFPS() / 8)) ew->flag[0] = 1;
        if (EnemyPlayerDistance(obj, ew->target_player) >= METER(5.0f)) ew->flag[0] = 1;

        /* each round of the run takes 15 frames; it stops 6 frames before the end of one */
        if (ew->play_anime_times == 1 || ew->flag[0]) {
            if (EnemyHyenaAnimeIsEndForwardFrame(obj, 6)) ew->play_anime_times = 0;
        } else {
            if (EnemyAnimeIsOver(obj)) ew->play_anime_times--;
        }

        if (ew->play_anime_times <= 0) {
            if (ew->old_step == EN_HYENA_STEP_RUN_ATTACK) {
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_APPROACH);
            } else {                        /* never: only RUN_ATTACK leads here */
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_WANDER);
            }
        }
        break;
    }
}

/* ---------------------------------------------------------------- hurt, down, dead */

/* It has been hurt but stays on its feet; EnemyHyenaDamageAdditional has started the animation. After that it goes for Henry, and from the normal
   level on it first leaps back if he is not behind it. */
// XBOX 0x000941c0 PC 0x00491050
static void EnemyHyenaControlDamage(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 epos;
    sgVec4 ppos;
    float target_rad;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyObjNextSubStep(obj);
        break;
    case DAMAGE_FLINCH:
        if (EnemyAnimeIsEnd(obj)) {
            if (EnemyBattleHP(obj) == 0.0f) {
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_DEAD);
                break;
            }

            EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_NT, 1.0f);
            ew->target = HYENA_TARGET_PLAYER;
            EnemyHyenaTargetSetPlayer(obj, ew->target);
            EnemyHyenaAngryTimerset(obj, sfSysEnvFPS() * 20);

            EnemyObjGetCharaPos(obj, epos);
            PlayerGetPos(ppos, PlayerGetCurrentType());
            target_rad = sgMathAngleRegulateF(CalcRadianXZ_V2V(ppos, epos) - ew->rot[1]);
            if (!RAD_IS_OVER(target_rad, RAD(120.0f)) && EnemyHyenaBackStepGameLevel()) {
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_BACKSTEP);
            } else {
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_APPROACH);
            }
        }
        break;
    }
}

/* It falls. EnemyHyenaDamageAdditional has started that animation too. */
// XBOX 0x00091180 PC 0x0048dfc0
static void EnemyHyenaControlDown(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyHyenaTongueBendlimitSetSoft(obj, ew->tongue, HYENA_TONGUE_NUM);        /* no effect: the limits are the same as the usual ones */
        EnemyObjSetMode(obj, 1);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyObjNextSubStep(obj);
        break;
    case DOWN_FALL:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyObjSetMode(obj, 0);
            if (EnemyBattleHP(obj) <= 0.0f) {
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_DEAD);
            } else {
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_STRUGGLE);
            }
        }
        break;
    }
}

/* Returns 1 if it has 35% of its health left or less. */
static int EnemyHyenaHPRateDownCheck(sfObj *obj)
{
    return EnemyBattleHPRate(obj) <= 35.0f;
}

/* Lies on the ground and struggles, for so many seconds (each round of the animation takes one): 7 to 9 at the easy level, 5 to 7 at the normal, 3 to
   5 at the hard level; but only one after the stun gun, if it is not weak. Then it gets up, or dies if it has no health left. A finishing attack
   kills it meanwhile. */
// XBOX 0x00094420 PC 0x004912a0
static void EnemyHyenaControlStruggle(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        if (ew->bd_type == BDT_STUNGUN && !EnemyHyenaHPRateDownCheck(obj)) {
            ew->play_anime_times = 1;
        } else {
            ew->play_anime_times = sgMathRandI() % 3 + 2;               /* 2, 3 or 4 */
            switch (gamew.level) {
            case ACTION_LEVEL_BEGINNER:
            case ACTION_LEVEL_EASY:
                ew->play_anime_times += 5;
                break;
            case ACTION_LEVEL_HARD:
                ew->play_anime_times += 1;
                break;
            case ACTION_LEVEL_NORMAL:
            default:
                ew->play_anime_times += 3;
                break;
            }
        }

        /* it lies on the side to which it has fallen */
        if (EnemyObjAnimeNum(obj) == EN_HYENA_ANM_XXP1 || EnemyObjAnimeNum(obj) == EN_HYENA_ANM_XXS1 ||
            EnemyObjAnimeNum(obj) == EN_HYENA_ANM_XXC || EnemyObjAnimeNum(obj) == EN_HYENA_ANM_XXG1) {
            EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_ROTL, 1.0f);
        } else {
            EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_ROTR, 1.0f);
        }

        EnemyHyenaLoopSoundCall(obj, SE_HYENA_STRUGGLE);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        EnemyObjNextSubStep(obj);
        break;
    case STRUGGLE_GO_ON:
        if (EnemyAnimeIsOver(obj)) {
            if (--ew->play_anime_times <= 0) {
                if (EnemyBattleHP(obj) == 0.0f) {
                    EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_DEAD);
                } else {
                    EnemyHyenaTongueBendlimitSetDefault(obj, ew->tongue, HYENA_TONGUE_NUM);
                    EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_RISE);
                }
            } else {
                EnemyObjSetSubStep(obj, STRUGGLE_GO_ON);    /* it is that already */
            }
        }
        break;
    }
}

/* not used: nothing asks for EN_HYENA_STEP_FINISH */
static void EnemyHyenaControlFinish(sfObj *obj) {}

/* Gets up, with all its endurance, and goes for Henry. Unlike after EnemyHyenaControlDamage it leaps back first at every level, also the easy one. */
// XBOX 0x00094630 PC 0x004914c0
static void EnemyHyenaControlRise(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 epos;
    sgVec4 ppos;
    float target_rad;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        if (EnemyObjAnimeNum(obj) == EN_HYENA_ANM_ROTL) {
            EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_UPL, 1.0f);
        } else {
            EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_UPR, 1.0f);
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjNextSubStep(obj);
        break;
    case RISE_GET_UP:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyBattleAddEndurance(obj, EnemyBattleMaxEndurance(obj));
            EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_NT, 1.0f);
            ew->target = HYENA_TARGET_PLAYER;
            EnemyHyenaTargetSetPlayer(obj, ew->target);
            EnemyHyenaAngryTimerset(obj, sfSysEnvFPS() * 20);

            EnemyObjGetCharaPos(obj, epos);
            PlayerGetPos(ppos, PlayerGetCurrentType());
            target_rad = sgMathAngleRegulateF(CalcRadianXZ_V2V(ppos, epos) - ew->rot[1]);
            if (!RAD_IS_OVER(target_rad, RAD(120.0f))) {
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_BACKSTEP);
            } else {
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_APPROACH);
            }
        }
        break;
    }
}

/* Lets a pool of blood grow under it, once. */
// XBOX 0x0008f3a0 PC 0x0048bf10
static void EnemyHyenaSetBloodPool(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 epos;

    ew = EnemyObjWork(obj);
    if (!ew->set_blood) {
        sgBoneGetAbsTrans(EnemyObjGetCharaBone(obj, HYENA_BONE_CHEST), epos);
        EnemyEffectSetBloodPool(epos, METER(1.0f));
        ew->set_blood = 1;
    }
}

/* The same, but the pool is there at once in its full size. Unlike EnemyEffectSetBloodPool the function for that does not keep the pool for later
   visits of the scene, so that is done here. */
// XBOX 0x0008f3f0 PC 0x0048bf60
static void EnemyHyenaSetBloodPoolFast(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 epos;

    ew = EnemyObjWork(obj);
    if (!ew->set_blood) {
        sgBoneGetAbsTrans(EnemyObjGetCharaBone(obj, HYENA_BONE_CHEST), epos);
        EnemyEffectSetBloodPoolFast(epos, METER(1.0f));
        EnemyManageDataSetBloodPool(epos, METER(1.0f));
        ew->set_blood = 1;
    }
}

/* called in every frame when it is dead */
static void EnemyHyenaConditionDead(void) {}

/* It has no health left and lies dying for 5 to 10 seconds ("oiuti" is an attack on somebody who is down already). It takes two finishing
   attacks at most, the one that brought it here included: at each it cries and twitches (stamp_dead), and this step begins again. Other attacks only
   make it yelp. When the time is over the pool of blood appears and it is dead for good.

   The kill is counted here. So it does not count if Henry leaves the scene while the dog still falls or struggles; for the twins EnemyTwinsDestruct
   does that. */
// XBOX 0x00094960 PC 0x004917e0
static void EnemyHyenaControlDead(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    if (ew->oiuti_timer) ew->oiuti_timer--;

    if (ew->oiuti && ew->oiuti_timer <= 0) {
        /* the time is over; the last twitch may end first */
        if (EnemyObjAnimeNum(obj) == EN_HYENA_ANM_DIEL || EnemyObjAnimeNum(obj) == EN_HYENA_ANM_DIER) {
            if (EnemyAnimeIsEnd(obj)) {
                EnemyHyenaSetBloodPool(obj);
                EnemyObjFlagReset(obj, ENEMY_FLAG_BLOOD_ENABLE);
                EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
                EnemyClDestruct(obj);
                EnemyHyenaLoopSoundStop(obj);
                return;
            }
        } else {
            EnemyHyenaSetBloodPool(obj);
            EnemyObjFlagReset(obj, ENEMY_FLAG_BLOOD_ENABLE);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
            EnemyClDestruct(obj);
            EnemyHyenaLoopSoundStop(obj);
            return;
        }
    }

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        if (ew->oiuti && ew->oiuti_timer < 0) {             /* never: the timer stops at 0 */
            EnemyObjNextSubStep(obj);
            break;
        }
        if (!ew->kill_counted) {
            EnemyBattleKilledCountUpByLastHitKind(obj);
            ew->kill_counted = 1;
        }
        if (ew->stamp_dead) {
            EnemySoundCallFinishT(obj, SE_HYENA_DIE);
            if (ew->down_lr == HYENA_SIDE_LEFT) {
                EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_DIEL, 1.0f);
            } else {
                EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_DIER, 1.0f);
            }
            EnemyAnimeSetFrame(obj, 0);
            ew->stamp_dead = 0;
        }

        if (EnemyHyenaDamageEnableStamp(obj)) {             /* only an enemy that is DYING can be finished off */
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        } else {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        }
        EnemyObjNextSubStep(obj);

        if (!ew->oiuti) {                                   /* the first time. 5 to 10 whole seconds */
            ew->oiuti = 1;
            ew->oiuti_timer = (sgMathRandI() % 6 + 5) * sfSysEnvFPS();
        }
        break;
    case DEAD_LIE:
        break;
    }
}

/* It was killed on an earlier visit of the scene: lies there dead at once. */
// XBOX 0x0008f450 PC 0x0048bfc0
static void EnemyHyenaControlDeadAdruptly(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    ew->bone_ctrl_false = 1;

    /* 45 and 60 are the last frames, but EnemyAnimeSetFrame goes round there and takes frame 0. It does not matter: both animations end as they
       begin */
    if (ew->down_lr == HYENA_SIDE_LEFT) {
        EnemyAnimeSetForce(obj, EN_HYENA_ANM_DIEL);
        EnemyAnimeSetFrame(obj, 45);
    } else {
        EnemyAnimeSetForce(obj, EN_HYENA_ANM_DIER);
        EnemyAnimeSetFrame(obj, 60);
    }

    EnemyObjFlagReset(obj, ENEMY_FLAG_BLOOD_ENABLE);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
    EnemyClDestruct(obj);
}

/* It is dead from the beginning, by the table of the scene: lies in a pool of blood in a pose of its own. */
// XBOX 0x0008f4a0 PC 0x0048c010
static void EnemyHyenaControlDeadDemo(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    ew->bone_ctrl_false = 1;
    EnemyAnimeSetForce(obj, EN_HYENA_ANM_DED);
    EnemyHyenaSetBloodPoolFast(obj);
    EnemyObjFlagReset(obj, ENEMY_FLAG_BLOOD_ENABLE);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
    EnemyClDestruct(obj);
}

/* Stands for 2 or 3 seconds, unless it notices something. */
// XBOX 0x000959e0 PC 0x00492780
static void EnemyHyenaControlNT(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        ew->target_find = 0;
        ew->play_anime_times = (sgMathRandI() & 1) + 2;
        EnemyHyenaAnimeSetWithSpeed(obj, EN_HYENA_ANM_NT, 1.0f);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjNextSubStep(obj);
        break;
    case NT_STAND:
        if (EnemyAnimeIsOver(obj)) {
            if (ew->target_find) {
                ew->target_find = 0;
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_APPROACH);
            } else if (--ew->play_anime_times <= 0) {
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_WANDER);
            } else {
                EnemyObjSetSubStep(obj, NT_STAND);          /* it is that already */
            }
        }
        break;
    }

    if (!ew->target_find && EnemyHyenaTargetSearch(obj, ew->target_pos)) ew->target_find = 1;
}

/* Lighting, the floor, and gravity; then its move of this frame is handed over to en_collision.c. */
// XBOX 0x0008f4e0 PC 0x0048c050
static void EnemyHyenaHitCheck(sfObj *obj)
{
    int ret;

    if (EnemySetLightingOffByFloor(obj)) EnemySetLightingOffBySphereHit(obj, METER(1.0f));
    ret = EnemyClLanding(obj, METER(0.875f));
    if (ret) EnemyClFreeFall(obj);
    EnemyClExecMoveCenter(obj);
}

/* Returns 1 if it has been hurt in this frame. That ends its own attack, and it lets go of his leg. */
// XBOX 0x0008f520 PC 0x0048c090
static int EnemyHyenaDamageDetect(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    if (EnemyBattleDamageCheck(obj)) {
        EnemyBattleAttackEnd(obj, 0);
        if (EnemyObjStep(obj) == EN_HYENA_STEP_HOLDING) {
            if (PlayerBattleHitGetHoldStatus(ew->target_player) == HOLD_HELD) PlayerBattleHitHoldRelease(ew->target_player);
        }
        return 1;
    }
    return 0;
}

/* Returns 1 if the hit came from in front and struck within 25 cm of its head. */
// XBOX 0x0008f580 PC 0x0048c0f0
static int EnemyHyenaDamageIsStrikehead(sfObj *obj, EnemyBattleDamage *bd)
{
    EnemyHyenaWork *ew;
    sgVec4 dir;
    sgVec4 bd_dir;
    sgVec4 pos;
    float dot;

    ew = EnemyObjWork(obj);
    CalcDirvectorXZ_Radian(dir, ew->rot[1], 1.0f);
    bd_dir[0] = bd->dir[0];
    bd_dir[1] = 0.0f;
    bd_dir[2] = bd->dir[2];
    dot = sgVectorDot(dir, bd_dir);         /* all four products; bd_dir[3] has no value, and dir[3] is 0 (CalcDirvectorXZ_Radian) */
    if (dot > -0.3f) return 0;

    sgBoneGetAbsTrans(EnemyObjGetCharaBone(obj, HYENA_BONE_HEAD), pos);
    if (EnemyMeasureTargetDist(bd->pos, pos) > METER(0.25f)) return 0;
    return 1;
}

/* Returns 1 if it can still take a finishing attack: two at most. */
static int EnemyHyenaDamageEnableStamp(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    return ew->stamp_cnt < 2;
}

/* Takes the hits of this frame: health, sound, and the animation with which it falls or flinches; asks for the step that goes with it, DOWN or
   DAMAGE. While it falls, struggles or lies dying it goes on with that. A finishing attack takes all the health it has left (DEAD).

   It falls if its endurance is used up, and always from the revolver, the stun gun, the pick, and the strong attacks of spade and hatchet. Most
   animations come in pairs, 1 for a fall to the left and 2 to the right; lr, HYENA_SIDE_LEFT (0) or ..._RIGHT (1), is added.

   BUG (original): lr is taken from the direction of the hit in the world, not as the dog sees it (set_damage_anime in en_twins.c turns the direction
   first; and there z means front or behind, not left or right). So on level ground the side to which a dog falls depends on how the scene lies, not
   on where it was hit from. */
// XBOX 0x00094ba0 PC 0x00491a20
static void EnemyHyenaDamageAdditional(sfObj *obj)
{
    EnemyHyenaWork *ew;
    EnemyBattleDamage bd;
    int lr;
    int down;
    EnemyHyenaAnime anm;
    float old_hp;
    int sd;
    sgLine line;
    sgPolygon *poly;
    sgVec4 epos;

    ew = EnemyObjWork(obj);
    old_hp = EnemyBattleHP(obj);
    EnemyBattleDamageSynthesize(&bd, obj);

    if (BattleAttackIsFinish(bd.kind)) {
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_DYING) {
            if (EnemyHyenaDamageEnableStamp(obj)) {
                EnemyBattleAddHP(obj, -EnemyBattleHP(obj));
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_DEAD);
                ew->stamp_cnt++;
                ew->stamp_dead = 1;
            }
        }
        return;
    }

    if (EnemyObjStep(obj) == EN_HYENA_STEP_DEAD) {
        EnemySoundCallTX(obj, SE_HYENA_DAMAGE);
        return;
    }

    EnemyBattleReduceHP(obj, bd.damage);
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    ew->bd_type = bd.type;
    ew->bd_shock = bd.shock;
    ew->bd_kind = bd.kind;
    sgVectorCopy(ew->bd_dir, bd.dir);

    if (old_hp > 0.0f && EnemyBattleHP(obj) <= 0.0f) {
        EnemySoundCallTX(obj, SE_HYENA_DIE);
    } else {
        sd = EnemyHyenaDamageSound(obj);
        if (sd) EnemySoundCallTX(obj, sd);
    }
    if (EnemyObjStep(obj) == EN_HYENA_STEP_STRUGGLE) return;
    if (EnemyObjStep(obj) == EN_HYENA_STEP_DOWN) return;

    if (bd.dir[2] <= 0.0f) {
        lr = HYENA_SIDE_LEFT;
    } else {
        lr = HYENA_SIDE_RIGHT;
    }

    down = 0;
    if (EnemyBattleEnduranceRate(obj) == 0.0f || ew->bd_type == BDT_REVOLVER || ew->bd_type == BDT_SCOOP_ST || ew->bd_type == BDT_HATCHET_ST ||
        ew->bd_type == BDT_PICK || ew->bd_type == BDT_PICK_ST || ew->bd_type == BDT_STUNGUN) {
        down = 1;
    }

    if (down) {                             /* on ground steeper than 11 degrees it falls to the lower side */
        EnemyObjGetCharaPos(obj, epos);
        sgVector3Copy(line.start, epos);
        sgVector3Copy(line.end, epos);
        line.end[1] += METER(0.1f);
        poly = sfMaphitHybTestLineFrontHit(&line);
        if (poly) {
            sgPlane plane;
            sgVec4 nv;
            sgVec4 unit_y;
            float dot;

            sgPolygonGetPlane(poly, &plane);
            sgVector3Copy(nv, plane.abcd);
            sgVector3Normalize(nv, nv);
            unit_y[0] = unit_y[2] = 0.0f;
            unit_y[1] = -1.0f;
            dot = sgVector3Dot(nv, unit_y);
            if (dot < 0.98f) {
                sgVec4 v0;
                sgVec4 v1;
                sgVec4 cross;

                sgVectorCopy(v0, nv);
                v0[1] = 0.0f;
                CalcDirvectorUnitXZ_Radian(v1, ew->rot[1]);
                sgVector3Cross(cross, v0, v1);
                if (cross[1] >= 0.0f) {
                    lr = HYENA_SIDE_LEFT;
                } else {
                    lr = HYENA_SIDE_RIGHT;
                }
            }
        }
    }

    anm = -1;
    if (EnemyHyenaIsRun(obj) && EnemyHyenaDamageIsStrikehead(obj, &bd) && !BattleAttackIsShoot(bd.kind)) {
        anm = down ? EN_HYENA_ANM_XXP4 : EN_HYENA_ANM_DMP4;         /* struck on the head while it was running */
    } else {
        switch (ew->bd_type) {
        case BDT_REVOLVER:
        case BDT_SCOOP_ST:
            anm = EN_HYENA_ANM_XXC;
            break;
        case BDT_PICK:
            anm = EN_HYENA_ANM_XXG3;
            break;
        case BDT_HATCHET_ST:
        case BDT_PICK_ST:
            anm = EN_HYENA_ANM_XXG1 + lr;
            break;
        case BDT_CHAINSAW:
        case BDT_CHAINSAW_ST:
            if (!down) {
                if (sgMathRandI() % 10 < 3) {
                    anm = EN_HYENA_ANM_DMP4;
                } else {
                    anm = EN_HYENA_ANM_DMP1 + lr;
                }
            } else {
                anm = EN_HYENA_ANM_XXC;
            }
            break;
        case BDT_GUN:
            if (!down) {
                if (sgMathRandI() % 10 < 3) {
                    anm = EN_HYENA_ANM_DMP3;
                } else {
                    anm = EN_HYENA_ANM_DMP1 + lr;
                }
            } else {
                if (sgMathRandI() % 10 < 3) {
                    anm = EN_HYENA_ANM_XXP4;
                } else {
                    anm = EN_HYENA_ANM_XXP1 + lr;
                }
            }
            break;
        case BDT_PIPE:
        case BDT_OTHER:
            if (!down) {
                if (sgMathRandI() % 10 < 3) {
                    anm = EN_HYENA_ANM_DMP3;
                } else {
                    anm = EN_HYENA_ANM_DMH1 + lr;
                }
            } else {
                anm = EN_HYENA_ANM_XXP1 + lr;
            }
            break;
        case BDT_PIPE_ST:
        case BDT_BOTTLE:
        case BDT_STUNGUN:
            anm = (down ? EN_HYENA_ANM_XXP1 : EN_HYENA_ANM_DMP1) + lr;
            break;
        case BDT_BAT:
        case BDT_CLUB:
            if (!down) {
                if (sgMathRandI() % 10 < 3) {
                    anm = EN_HYENA_ANM_DMP4;
                } else {
                    anm = EN_HYENA_ANM_DMP3;
                }
            } else if (PlayerBattleGeneralDownBlow()) {
                anm = EN_HYENA_ANM_XXG3;
            } else if (sgMathRandI() % 10 < 3) {
                anm = EN_HYENA_ANM_XXP4;
            } else {
                anm = EN_HYENA_ANM_XXP3;
            }
            break;
        case BDT_SCOOP:
            if (!down) {
                if (sgMathRandI() % 10 < 3) {
                    anm = EN_HYENA_ANM_DMP4;
                } else {
                    anm = EN_HYENA_ANM_DMP3;
                }
            } else if (sgMathRandI() % 10 < 3) {
                anm = EN_HYENA_ANM_XXP4;
            } else if (sgMathRandI() % 10 < 2) {
                anm = EN_HYENA_ANM_XXG3;
            } else {
                anm = EN_HYENA_ANM_XXP3;
            }
            break;
        case BDT_BAT_ST:
        case BDT_CLUB_ST:
            anm = down ? EN_HYENA_ANM_XXS1 : EN_HYENA_ANM_DMS1;
            break;
        case BDT_CUTTER:
        case BDT_SMALL:
            if (!down) {
                if (sgMathRandI() % 10 < 2) {
                    anm = EN_HYENA_ANM_DMP3;
                } else {
                    anm = EN_HYENA_ANM_DMH1 + lr;
                }
            } else {
                anm = EN_HYENA_ANM_XXP1 + lr;
            }
            break;
        case BDT_CUTTER_ST:
            if (!down) {
                if (sgMathRandI() % 10 < 3) {
                    anm = EN_HYENA_ANM_DMP3;
                } else {
                    anm = EN_HYENA_ANM_DMP1 + lr;
                }
            } else {
                if (sgMathRandI() % 10 < 3) {
                    anm = EN_HYENA_ANM_XXP4;
                } else {
                    anm = EN_HYENA_ANM_XXP1 + lr;
                }
            }
            break;
        case BDT_BOTTLE_ST:
            if (!down) {
                if (sgMathRandI() % 10 < 3) {
                    anm = EN_HYENA_ANM_DMP4;
                } else {
                    anm = EN_HYENA_ANM_DMS1 + lr;
                }
            } else {
                anm = EN_HYENA_ANM_XXS1 + lr;
            }
            break;
        case BDT_HATCHET:
            if (!down) {
                if (sgMathRandI() % 10 < 3) {
                    anm = EN_HYENA_ANM_DMP3;
                } else {
                    anm = EN_HYENA_ANM_DMP1 + lr;
                }
            } else {
                if (sgMathRandI() % 10 < 5) {
                    anm = EN_HYENA_ANM_XXP4;
                } else {
                    anm = EN_HYENA_ANM_XXP1 + lr;
                }
            }
            break;
        }
    }

    if (anm == -1) {                        /* never: every BattleDamageType has its case above */
        anm = EN_HYENA_ANM_XXP4;
        down = 1;
    }
    if (anm == EN_HYENA_ANM_DMP4) {
        EnemyHyenaAnimeSetWithSpeed(obj, anm, 2.0f);                /* the 2 has no effect, see there */
    } else {
        EnemyHyenaAnimeSetWithSpeed(obj, anm, 1.0f);
    }

    EnemyHyenaNextStepIssue(obj, down ? EN_HYENA_STEP_DOWN : EN_HYENA_STEP_DAMAGE);
}

/* Returns the sound for the last hit, by how hard the weapon is; 0: none. Under the chainsaw it cries every half second. */
// XBOX 0x0008f620 PC 0x0048c190
static int EnemyHyenaDamageSound(sfObj *obj)
{
    EnemyHyenaWork *ew;
    int se;

    ew = EnemyObjWork(obj);
    se = 0;
    if (ew->bd_kind == BAK_PLAYER_SPRAY) {
        se = SE_HYENA_SPRAY;
    } else {
        switch (ew->bd_type) {
        case BDT_PIPE: case BDT_CUTTER:
        default:
            se = SE_HYENA_DAMAGE;
            break;
        case BDT_GUN: case BDT_BAT: case BDT_CLUB: case BDT_CUTTER_ST: case BDT_BOTTLE: case BDT_SCOOP: case BDT_HATCHET: case BDT_STUNGUN:
            se = SE_HYENA_DAMAGE_M;
            break;
        case BDT_REVOLVER: case BDT_PIPE_ST: case BDT_BAT_ST: case BDT_CLUB_ST: case BDT_BOTTLE_ST: case BDT_SCOOP_ST: case BDT_HATCHET_ST:
        case BDT_PICK: case BDT_PICK_ST:
            se = SE_HYENA_DAMAGE_L;
            break;
        case BDT_CHAINSAW: case BDT_CHAINSAW_ST:
            if (ew->chainsaw_damage_se_timer <= 0) {
                se = SE_HYENA_DAMAGE_L;
                ew->chainsaw_damage_se_timer = sfSysEnvFPS() / 2;
            }
            break;
        }
    }
    return se;
}

/* ---------------------------------------------------------------- animations and steps */

/* called when an animation begins. Nobody asks for either of the two */
// XBOX 0x0008f6c0 PC 0x0048c230
static void EnemyHyenaAnimeChangeHook(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    ew->anime_chg = 1;
    ew->anime_play_timer = 0;
}

/* Called after each frame of an animation, when one begins, and by EnemyAnimeSetFrame. Makes the sound of its steps; the numbers are the frames in
   which one is heard. */
// XBOX 0x0008f6e0 PC 0x0048c250
static void EnemyHyenaAnimeUpdateHook(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgAnime *panime;

    ew = EnemyObjWork(obj);
    panime = EnemyAnimeTarget(obj);
    if (sgAnmDataIsLoop(sgAnimePlayData(panime))) {
        if (EnemyAnimeIsOver(obj)) ew->anime_chg = 0;
    } else {
        if (EnemyAnimeIsEnd(obj)) ew->anime_chg = 0;
    }

    if (EnemyObjAnimeNum(obj) == EN_HYENA_ANM_WLK || EnemyObjAnimeNum(obj) == EN_HYENA_ANM_WLK2) {
        switch (EnemyAnimeNowFrame(obj)) {
        case 1:
        case 11:
        case 17:
        case 27:
            EnemySoundCallTX(obj, SE_HYENA_FOOT);
            break;
        }
    } else if (EnemyObjAnimeNum(obj) == EN_HYENA_ANM_ATT2) {
        switch (EnemyAnimeNowFrame(obj)) {
        case 10:
        case 15:
            EnemySoundCallTX(obj, SE_HYENA_FOOT);
            break;
        }
    } else if (EnemyObjAnimeNum(obj) == EN_HYENA_ANM_WLKB) {
        switch (EnemyAnimeNowFrame(obj)) {
        case 12:
        case 15:
            EnemySoundCallTX(obj, SE_HYENA_FOOT);
            break;
        }
    } else if (EnemyObjAnimeNum(obj) == EN_HYENA_ANM_RUN) {
        switch (EnemyAnimeNowFrame(obj)) {
        case 5:
        case 10:
            EnemySoundCallTX(obj, SE_HYENA_FOOT);
            break;
        }
    } else if (EnemyObjAnimeNum(obj) == EN_HYENA_ANM_ATT1) {
        switch (EnemyAnimeNowFrame(obj)) {
        case 16:
        case 21:
            EnemySoundCallTX(obj, SE_HYENA_FOOT);
            break;
        }
    }

    ew->anime_just_set = 0;
    ew->anime_play_timer++;
}

/* In how many seconds the next animation "stands" takes over; below 0: the usual time. Nothing ever sets one: only ...Reset writes nt_inter_time. */
static float EnemyHyenaAnimeNTInterTime(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    return ew->nt_inter_time;
}

static void EnemyHyenaAnimeNTInterTimeReset(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    ew->nt_inter_time = -1.0f;
}

/* EnemyHyenaAnimeSet with a speed. BUG (original): anime_speed is set only after EnemyHyenaAnimeSet has used it, so the animation plays at speed 1
   all the same. The speed only multiplies how far EnemyHyenaMotionLinkMove carries the dog, and the two animations that are started with 2 (STY6,
   DMP4) do not carry it at all. */
// XBOX 0x00091c30 PC 0x0048ea70
static void EnemyHyenaAnimeSetWithSpeed(sfObj *obj, EnemyHyenaAnime anime, float speed)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    EnemyHyenaAnimeSet(obj, anime);
    ew->anime_speed = speed;
}

/* Starts an animation with all that goes with it: how fast it takes over, whether the dog runs, on which side it lies, what the tongue does, and who
   gives way to whom. Ends a long sound. Does nothing if this animation plays already. */
// XBOX 0x00091210 PC 0x0048e050
static void EnemyHyenaAnimeSet(sfObj *obj, EnemyHyenaAnime anime)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    if (anime == EnemyObjAnimeNum(obj)) return;

    ew->anime_just_set = 1;
    ew->anime_speed = 1.0f;
    ew->old_anime = EnemyObjAnimeNum(obj);

    /* EnemyAnimeSet goes over to it softly, EnemyAnimeSetForce starts it at once */
    switch (anime) {
    case EN_HYENA_ANM_NT:
        if (EnemyHyenaAnimeNTInterTime(obj) != -1.0f) {         /* never */
            EnemyAnimeSetInterWithTime(obj, anime, EnemyHyenaAnimeNTInterTime(obj));
            EnemyHyenaAnimeNTInterTimeReset(obj);
        } else if (EnemyObjStep(obj) == EN_HYENA_STEP_DAMAGE) {
            EnemyAnimeSetForce(obj, anime);
        } else if (EnemyObjStep(obj) == EN_HYENA_STEP_RISE) {
            EnemyAnimeSetForce(obj, anime);
        } else {
            EnemyAnimeSet(obj, anime);
        }
        break;
    case EN_HYENA_ANM_ATT1: case EN_HYENA_ANM_ATT3: case EN_HYENA_ANM_STY1: case EN_HYENA_ANM_STY2: case EN_HYENA_ANM_STY4:
    case EN_HYENA_ANM_STY5: case EN_HYENA_ANM_STY6: case EN_HYENA_ANM_UPL: case EN_HYENA_ANM_UPR: case EN_HYENA_ANM_WLK:
    case EN_HYENA_ANM_WLK2:
        EnemyAnimeSet(obj, anime);
        break;
    case EN_HYENA_ANM_STY3:
        if (ew->old_anime == EN_HYENA_ANM_WLKB) {
            EnemyAnimeSetInterWithTime(obj, anime, 0.2f);
        } else {
            EnemyAnimeSet(obj, anime);
        }
        break;
    case EN_HYENA_ANM_ATT2: case EN_HYENA_ANM_DIEL: case EN_HYENA_ANM_DIER: case EN_HYENA_ANM_DMH1: case EN_HYENA_ANM_DMH2:
    case EN_HYENA_ANM_DMP1: case EN_HYENA_ANM_DMP2: case EN_HYENA_ANM_DMP3: case EN_HYENA_ANM_DMP4: case EN_HYENA_ANM_ROTL:
    case EN_HYENA_ANM_ROTR: case EN_HYENA_ANM_RUN: case EN_HYENA_ANM_WLKB: case EN_HYENA_ANM_XXC: case EN_HYENA_ANM_XXG1:
    case EN_HYENA_ANM_XXG2: case EN_HYENA_ANM_XXG3: case EN_HYENA_ANM_XXP1: case EN_HYENA_ANM_XXP2: case EN_HYENA_ANM_XXP3:
    case EN_HYENA_ANM_XXP4: case EN_HYENA_ANM_XXS1: case EN_HYENA_ANM_XXS2:
        EnemyAnimeSetForce(obj, anime);
        break;
    default:                                /* DMS1 and DMS2 too: they are missing in the list above */
        EnemyAnimeSet(obj, anime);
        break;
    }
    EnemyAnimeSetSpeed(obj, ew->anime_speed);

    switch (anime) {
    case EN_HYENA_ANM_ATT1: case EN_HYENA_ANM_RUN:
        ew->run = 1;
        break;
    default:
        ew->run = 0;
        break;
    }

    switch (anime) {                        /* the side it lies on */
    case EN_HYENA_ANM_XXP1: case EN_HYENA_ANM_XXS1: case EN_HYENA_ANM_XXC: case EN_HYENA_ANM_XXG1: case EN_HYENA_ANM_ROTL:
    case EN_HYENA_ANM_DIEL:
        ew->down_lr = HYENA_SIDE_LEFT;
        break;
    case EN_HYENA_ANM_XXP2: case EN_HYENA_ANM_XXP3: case EN_HYENA_ANM_XXP4: case EN_HYENA_ANM_XXS2: case EN_HYENA_ANM_XXG2:
    case EN_HYENA_ANM_XXG3: case EN_HYENA_ANM_ROTR: case EN_HYENA_ANM_DIER:
        ew->down_lr = HYENA_SIDE_RIGHT;
        break;
    default:
        ew->down_lr = HYENA_SIDE_LEFT;
        break;
    }

    switch (anime) {
    case EN_HYENA_ANM_ATT3: case EN_HYENA_ANM_DIEL: case EN_HYENA_ANM_DIER: case EN_HYENA_ANM_DMH1: case EN_HYENA_ANM_DMH2:
    case EN_HYENA_ANM_DMP1: case EN_HYENA_ANM_DMP2: case EN_HYENA_ANM_DMP3: case EN_HYENA_ANM_DMP4: case EN_HYENA_ANM_DMS1:
    case EN_HYENA_ANM_DMS2: case EN_HYENA_ANM_NT: case EN_HYENA_ANM_ROTL: case EN_HYENA_ANM_ROTR: case EN_HYENA_ANM_STY1:
    case EN_HYENA_ANM_STY2: case EN_HYENA_ANM_STY3: case EN_HYENA_ANM_STY4: case EN_HYENA_ANM_STY5: case EN_HYENA_ANM_STY6:
    case EN_HYENA_ANM_UPL: case EN_HYENA_ANM_UPR: case EN_HYENA_ANM_XXC: case EN_HYENA_ANM_XXG1: case EN_HYENA_ANM_XXG2:
    case EN_HYENA_ANM_XXG3: case EN_HYENA_ANM_XXP1: case EN_HYENA_ANM_XXP2: case EN_HYENA_ANM_XXP3: case EN_HYENA_ANM_XXP4:
    case EN_HYENA_ANM_XXS1: case EN_HYENA_ANM_XXS2: case EN_HYENA_ANM_DED:
        EnemyObjSetMode(obj, 1);
        break;
    case EN_HYENA_ANM_ATT1: case EN_HYENA_ANM_ATT2: case EN_HYENA_ANM_RUN: case EN_HYENA_ANM_WLK: case EN_HYENA_ANM_WLK2:
    case EN_HYENA_ANM_WLKB:
    default:
        EnemyObjSetMode(obj, 0);
        break;
    }

    switch (anime) {
    case EN_HYENA_ANM_STY2:
        ew->tougue_mode = HYENA_TONGUE_STRAIGHT;
        break;
    case EN_HYENA_ANM_DED:                  /* never: EnemyHyenaControlDeadDemo starts this one without this function */
        ew->tougue_mode = HYENA_TONGUE_AS_IT_IS;
        break;
    default:
        ew->tougue_mode = HYENA_TONGUE_HANGS;
        break;
    }

    switch (anime) {                        /* while it drinks or holds a leg others give way to it */
    case EN_HYENA_ANM_STY2: case EN_HYENA_ANM_ATT3:
        EnemyClSetPriority(obj, EN_CL_PRIO_HEAVY);
        break;
    default:
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        break;
    }

    EnemyHyenaLoopSoundStop(obj);
}

/* Returns 1 in the one frame that is `frame` frames before the end of the animation. */
static int EnemyHyenaAnimeIsEndForwardFrame(sfObj *obj, int frame)
{
    return EnemyAnimeNowFrame(obj) == EnemyAnimeEndFrame(obj) - frame;
}

static int EnemyHyenaIsRun(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    return ew->run;
}

/* Asks for a step. The last one that was asked for in a frame counts. */
// XBOX 0x0008f830 PC 0x0048c3a0
static void EnemyHyenaNextStepIssue(sfObj *obj, int next)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    ew->next_step = next;
}

/* Begins the step that was asked for, with all that belongs to a single step set back to 0. If the dog is in that step already, it goes on as it is;
   only DEAD can begin again (a finishing attack). */
// XBOX 0x0008f850 PC 0x0048c3c0
static void EnemyHyenaNextStepSet(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    if (ew->next_step != EN_HYENA_STEP_NONE) {
        if ((u16)EnemyObjStep(obj) != ew->next_step || ew->next_step == EN_HYENA_STEP_DEAD) {
            ew->flag[0] = 0;
            ew->flag[1] = 0;
            ew->wk[0].si = 0;
            ew->wk[1].si = 0;
            ew->rest_timer = 0;
            ew->step_timer = 0;
            if (ew->next_step != EN_HYENA_STEP_RUN_ATTACK && ew->next_step != EN_HYENA_STEP_APPROACH && ew->next_step != EN_HYENA_STEP_ESCAPE) {
                ew->run_attack_cnt = 0;
            }

            ew->old_step = EnemyObjStep(obj);
            EnemyObjSetStep(obj, ew->next_step);
            ew->next_step = EN_HYENA_STEP_NONE;
        }
    }
}

/* ---------------------------------------------------------------- how its body moves */

/* Bends the spine after the points that EnemyHyenaFootMove has set: the chest keeps its direction, waist and hind part are turned to where these
   points are. The places where the paws have to stand (IK) hang on no bone; meanwhile they are hung on shoulders and hips, so that the legs go
   along. */
// XBOX 0x0008f8e0 PC 0x0048c460
static void EnemyHyenaControlUpperLowerHalf(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    int bonenum[8] = { HYENA_BONE_ROOT, HYENA_BONE_CHEST, HYENA_BONE_WAIST, HYENA_BONE_PELVIS,        /* the pelvis is not used below */
                       HYENA_BONE_IK_HAND_L, HYENA_BONE_IK_HAND_R, HYENA_BONE_IK_FOOT_L, HYENA_BONE_IK_FOOT_R };
    sgBone *bone[8];
    sgVec4 bonequat[8];
    sgBone *handparent[2];
    sgBone *footparent[2];
    sgVec4 quat;
    sgVec4 epos;
    int i;
    sgVec4 chest_rot;
    sgVec4 waist_rot;
    sgVec4 root_rot;

    EnemyObjGetCharaPos(obj, epos);
    for (i = 0; i < 8; i++) {
        bone[i] = EnemyObjGetCharaBone(obj, bonenum[i]);
        sgBoneGetAbsRot(bone[i], bonequat[i]);
    }

    handparent[0] = sgBoneParent(bone[4]);
    handparent[1] = sgBoneParent(bone[5]);
    sgBoneSetParent(bone[4], EnemyObjGetCharaBone(obj, HYENA_BONE_SHOULDER_L));
    sgBoneSetParent(bone[5], EnemyObjGetCharaBone(obj, HYENA_BONE_SHOULDER_R));
    footparent[0] = sgBoneParent(bone[6]);
    footparent[1] = sgBoneParent(bone[7]);
    sgBoneSetParent(bone[6], EnemyObjGetCharaBone(obj, HYENA_BONE_THIGH_L));
    sgBoneSetParent(bone[7], EnemyObjGetCharaBone(obj, HYENA_BONE_THIGH_R));

    /* how far waist and hind legs are from straight behind. MATCH: the inner brackets; without those of either line 11 bytes differ */
    sgVectorClear(waist_rot);
    waist_rot[1] = CalcRadianXZ_V2V(ew->bfoot, ew->waist);
    waist_rot[1] = sgMathAngleRegulateF(-((waist_rot[1] - ew->rot[1]) - RAD(180.0f)));
    sgVectorClear(chest_rot);
    chest_rot[1] = CalcRadianXZ_V2V(ew->waist, epos);
    chest_rot[1] = sgMathAngleRegulateF(-((chest_rot[1] - ew->rot[1]) - RAD(180.0f)));
    sgVectorClear(root_rot);
    root_rot[1] = sgMathAngleRegulateF((-waist_rot[1]) + (-chest_rot[1]));      /* MATCH: both pairs; without either some 200 bytes differ */

    /* the root first; what is turned back at the waist and at the chest makes up for it */
    sgQuatFromEulerZYX(quat, root_rot);
    sgQuatMul(quat, quat, bonequat[0]);
    sgBoneSetAbsRot(bone[0], quat);
    sgBoneGetAbsRot(bone[2], bonequat[2]);
    sgQuatFromEulerZYX(quat, waist_rot);
    sgQuatMul(quat, quat, bonequat[2]);
    sgBoneSetAbsRot(bone[2], quat);
    sgBoneGetAbsRot(bone[1], bonequat[1]);
    sgQuatFromEulerZYX(quat, chest_rot);
    sgQuatMul(quat, quat, bonequat[1]);
    sgBoneSetAbsRot(bone[1], quat);

    sgBoneSetParent(bone[4], handparent[0]);
    sgBoneSetParent(bone[5], handparent[1]);
    sgBoneSetParent(bone[6], footparent[0]);
    sgBoneSetParent(bone[7], footparent[1]);
}

/* Pulls the point `now` after the point `par` like a trailer, always 25 cm behind it (dist is that too, in all calls). base_rad: the direction in
   which the part before it lies. `now` gets no farther than range_rad away from straight behind. */
// XBOX 0x0008fbb0 PC 0x0048c7c0
static void EnemyHyenaFootMove_sub(float *now, float *par, float base_rad, float range_rad, float dist)
{
    sgVec4 sub;
    float rad;
    float limit;

    now[1] = par[1];
    sgVectorSub(sub, now, par);
    sgVector3Normalize(sub, sub);
    sgVector3Scale(now, sub, METER(0.25f));
    sgVector3Add(now, now, par);

    rad = sgMathAngleRegulateF(CalcRadianXZ_V2V(now, par) - base_rad);
    limit = RAD(180.0f) - range_rad;
    if (limit >= rad && -limit <= rad) {
        if (rad >= 0.0f) {
            rad = limit + base_rad;
        } else {
            rad = -limit + base_rad;
        }
        CalcDirvectorXZ_Radian(now, sgMathAngleRegulateF(rad), dist);
        sgVector3Add(now, now, par);
    }
}

/* Moves the two points of the spine that follow the dog's own place: `waist`, and behind it `bfoot`, the hind legs, each up to 30 degrees to the
   side. */
// XBOX 0x0008fc80 PC 0x0048c8f0
static void EnemyHyenaFootMove(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 epos;
    float base_rad;

    ew = EnemyObjWork(obj);
    EnemyObjGetCharaPos(obj, epos);
    ew->ffoot[1] = epos[1];                 /* no use: ffoot is set again below */
    EnemyObjGetCharaPos(obj, epos);
    CalcDirvectorXZ_Radian(ew->ffoot, ew->rot[1], METER(0.35f));
    sgVector3Add(ew->ffoot, ew->ffoot, epos);

    base_rad = CalcRadianXZ_V2V(ew->ffoot, epos);
    EnemyHyenaFootMove_sub(ew->waist, epos, base_rad, RAD(30.0f), METER(0.25f));
    base_rad = CalcRadianXZ_V2V(epos, ew->waist);
    EnemyHyenaFootMove_sub(ew->bfoot, ew->waist, base_rad, RAD(30.0f), METER(0.25f));
}

/* Turns the head, up to 60 degrees to the side and at most 4 degrees in a frame. While it hunts it looks at its target. If it stands about, or lies,
   it looks at Henry wherever he is, even though it has not noticed him. */
// XBOX 0x0008fd40 PC 0x0048c9d0
static void EnemyHyenaNeckMove(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 chest;
    float all_rad;
    float rad;
    float rad1;
    float rad2;
    float rad3;
    sgVec4 quat;
    sgVec4 add_quat;
    sgVec4 v;
    float neck_trg_rad;
    sgVec4 trg;

    ew = EnemyObjWork(obj);
    sgBoneGetAbsTrans(EnemyObjGetCharaBone(obj, HYENA_BONE_CHEST), chest);
    neck_trg_rad = 0.0f;
    switch (EnemyObjAnimeNum(obj)) {
    case EN_HYENA_ANM_NT:
        if (ew->target != HYENA_TARGET_NONE) break;
        /* fall through */
    case EN_HYENA_ANM_STY4:
        PlayerGetPos(trg, PlayerGetCurrentType());
        neck_trg_rad = CalcRadianXZ_V2V(trg, chest);
        neck_trg_rad = sgMathAngleRegulateF(neck_trg_rad - ew->rot[1]);
        break;
    case EN_HYENA_ANM_RUN:
        if (EnemyObjStep(obj) == EN_HYENA_STEP_ESCAPE) break;
        /* fall through */
    case EN_HYENA_ANM_WLK2:
    case EN_HYENA_ANM_WLKB:
    case EN_HYENA_ANM_STY3:
    case EN_HYENA_ANM_ATT1:
    case EN_HYENA_ANM_ATT2:
        sgVectorCopy(trg, ew->target_pos);
        neck_trg_rad = CalcRadianXZ_V2V(trg, chest);
        neck_trg_rad = sgMathAngleRegulateF(neck_trg_rad - ew->rot[1]);
        break;
    }

    if (neck_trg_rad > RAD(60.0f)) {
        neck_trg_rad = RAD(60.0f);
    } else if (neck_trg_rad < -RAD(60.0f)) {
        neck_trg_rad = -RAD(60.0f);
    }

    if (neck_trg_rad != ew->neck_now_rad) {
        rad = neck_trg_rad - ew->neck_now_rad;
        if (neck_trg_rad > ew->neck_now_rad) {
            if (rad < RAD(4.0f)) {
                all_rad = neck_trg_rad;
            } else {
                all_rad = ew->neck_now_rad + RAD(4.0f);
            }
        } else {
            if (rad > -RAD(4.0f)) {
                all_rad = neck_trg_rad;
            } else {
                all_rad = ew->neck_now_rad - RAD(4.0f);
            }
        }
    } else {
        all_rad = neck_trg_rad;
    }
    ew->neck_now_rad = all_rad;

    /* the lower and the upper part of the neck and the head share it */
    rad1 = all_rad * 0.15f;
    rad2 = all_rad * 0.25f;
    rad3 = all_rad * 0.6f;

    sgBoneGetAbsRot(EnemyObjGetCharaBone(obj, HYENA_BONE_NECK_LOWER), quat);
    sgVectorClear(v);
    v[1] = rad1;
    sgQuatFromEulerZYX(add_quat, v);
    sgQuatMul(quat, quat, add_quat);
    sgBoneSetAbsRot(EnemyObjGetCharaBone(obj, HYENA_BONE_NECK_LOWER), quat);

    sgBoneGetAbsRot(EnemyObjGetCharaBone(obj, HYENA_BONE_NECK_UPPER), quat);
    sgVectorClear(v);
    v[1] = rad2;
    sgQuatFromEulerZYX(add_quat, v);
    sgQuatMul(quat, quat, add_quat);
    sgBoneSetAbsRot(EnemyObjGetCharaBone(obj, HYENA_BONE_NECK_UPPER), quat);

    sgBoneGetAbsRot(EnemyObjGetCharaBone(obj, HYENA_BONE_HEAD), quat);
    sgVectorClear(v);
    v[1] = rad3;
    sgQuatFromEulerZYX(add_quat, v);
    sgQuatMul(quat, quat, add_quat);
    sgBoneSetAbsRot(EnemyObjGetCharaBone(obj, HYENA_BONE_HEAD), quat);
}

/* Turns the character to where rot[1] says. The Xbox program has it only inside EnemyHyenaControl, where the compiler put it; on the PC it stands
   at 0x0048cce0 too. */
static void EnemyHyenaSetCharaRot(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 vec;
    sgVec4 quat;

    ew = EnemyObjWork(obj);
    CalcDirvectorXZ_Radian(vec, ew->rot[1], 1.0f);
    sgQuatFromVertices(quat, sg_vector_unit_z, vec);
    EnemyObjSetCharaRot(obj, quat);
}

/* How far the animations carry it: from frame .. to frame .., and the way it goes in these frames altogether, in units of 5 mm. z is forward, x
   to the left. Where two lines hold the same frame, the first counts. It walks 95 cm in 32 frames (0.9 m a second) and runs 5.5 m in 15 (11 m a
   second). */
static _MotionLinkMoveParam mlm_hyena_wlk_param[] = {
    { 0, 2, { 0.0f, 0.0f, 15.0f, 0.0f } },
    { 3, 6, { 0.0f, 0.0f, 22.5f, 0.0f } },
    { 7, 26, { 0.0f, 0.0f, 125.0f, 0.0f } },
    { 27, 31, { 0.0f, 0.0f, 28.125f, 0.0f } },
    { -1 },
};
static _MotionLinkMoveParam mlm_hyena_wlkb_param[] = {
    { 0, 0, { 0.0f, 0.0f, 0.0f * -140.0f, 0.0f } },             /* MATCH: this gives the minus zero that the game has; `-0.0f` gives a plain 0 */
    { 1, 2, { 0.0f, 0.0f, -28.0f, 0.0f } },
    { 2, 5, { 0.0f, 0.0f, -72.0f, 0.0f } },
    { 6, 12, { 0.0f, 0.0f, -140.0f, 0.0f } },
    { 13, 16, { 0.0f, 0.0f, -56.0f, 0.0f } },
    { 17, 19, { 0.0f, 0.0f, 0.0f * -140.0f, 0.0f } },
    { -1 },
};
static _MotionLinkMoveParam mlm_hyena_run_param[] = {
    { 0, 1, { 0.0f, 0.0f, 144.0f, 0.0f } },
    { 2, 7, { 0.0f, 0.0f, 480.0f, 0.0f } },
    { 8, 9, { 0.0f, 0.0f, 144.0f, 0.0f } },
    { 10, 13, { 0.0f, 0.0f, 256.0f, 0.0f } },
    { 14, 14, { 0.0f, 0.0f, 72.0f, 0.0f } },
    { -1 },
};
static _MotionLinkMoveParam mlm_hyena_att1_param[] = {
    { 0, 15, { 0.0f, 0.0f, 600.0f, 0.0f } },
    { 15, 32, { 0.0f, 0.0f, 400.0f, 0.0f } },                   /* the animation ends with frame 25, so it goes only 1.1 of these 2 m */
    { -1 },
};
static _MotionLinkMoveParam mlm_hyena_att2_param[] = { { 2, 12, { 0.0f, 0.0f, 400.0f, 0.0f } }, { -1 } };
static _MotionLinkMoveParam mlm_hyena_xxp1_param[] = { { 22, 33, { 60.0f, 0.0f, 0.0f, 0.0f } }, { -1 } };
static _MotionLinkMoveParam mlm_hyena_xxp2_param[] = { { 20, 33, { -60.0f, 0.0f, 0.0f, 0.0f } }, { -1 } };
static _MotionLinkMoveParam mlm_hyena_xxp3_param[] = { { 20, 33, { -60.0f, 0.0f, 0.0f, 0.0f } }, { -1 } };
static _MotionLinkMoveParam mlm_hyena_xxp4_param[] = { { 21, 30, { -40.0f, 0.0f, 0.0f, 0.0f } }, { -1 } };
static _MotionLinkMoveParam mlm_hyena_xxs1_param[] = {
    { 0, 5, { 100.0f, 0.0f, 0.0f, 0.0f } },
    { 5, 23, { 100.0f, 0.0f, 0.0f, 0.0f } },
    { -1 },
};
static _MotionLinkMoveParam mlm_hyena_xxs2_param[] = {
    { 0, 6, { -100.0f, 0.0f, 0.0f, 0.0f } },
    { 18, 29, { -60.0f, 0.0f, 0.0f, 0.0f } },
    { -1 },
};
static _MotionLinkMoveParam mlm_hyena_xxc_param[] = {
    { 0, 13, { 0.0f, 0.0f, -200.0f, 0.0f } },
    { 13, 21, { 0.0f, 0.0f, -100.0f, 0.0f } },
    { -1 },
};

/* Returns the table for the animation that plays, or 0. */
// XBOX 0x00090000 PC 0x0048cd30
static _MotionLinkMoveParam *EnemyHyenaMotionLinkDataGet(sfObj *obj)
{
    _MotionLinkMoveParam *param;

    EnemyObjWork(obj);
    param = 0;
    switch (EnemyObjAnimeNum(obj)) {
    case EN_HYENA_ANM_WLK:
    case EN_HYENA_ANM_WLK2: param = mlm_hyena_wlk_param; break;
    case EN_HYENA_ANM_WLKB: param = mlm_hyena_wlkb_param; break;
    case EN_HYENA_ANM_RUN: param = mlm_hyena_run_param; break;
    case EN_HYENA_ANM_ATT1: param = mlm_hyena_att1_param; break;
    case EN_HYENA_ANM_ATT2: param = mlm_hyena_att2_param; break;
    case EN_HYENA_ANM_XXP1: param = mlm_hyena_xxp1_param; break;
    case EN_HYENA_ANM_XXP2: param = mlm_hyena_xxp2_param; break;
    case EN_HYENA_ANM_XXP3: param = mlm_hyena_xxp3_param; break;
    case EN_HYENA_ANM_XXP4: param = mlm_hyena_xxp4_param; break;
    case EN_HYENA_ANM_XXS1: param = mlm_hyena_xxs1_param; break;
    case EN_HYENA_ANM_XXS2: param = mlm_hyena_xxs2_param; break;
    case EN_HYENA_ANM_XXC: param = mlm_hyena_xxc_param; break;
    }
    return param;
}

/* How far a hit pushes it: the same tables, but the numbers are multiplied with the shock of the hit, and z is the way the hit went. s, m, l, vl:
   small to very large, by the weapon. The shock of the strong attacks is larger, so their numbers are smaller. */
static _MotionLinkMoveParam mlm_hyena_s_front[] = { { 0, 10, { 0.0f, 0.0f, 3.2f, 0.0f } }, { -1 } };
static _MotionLinkMoveParam mlm_hyena_m_front[] = { { 0, 10, { 0.0f, 0.0f, 3.2f, 0.0f } }, { -1 } };
static _MotionLinkMoveParam mlm_hyena_l_front[] = { { 0, 10, { 0.0f, 0.0f, 1.6f, 0.0f } }, { -1 } };
static _MotionLinkMoveParam mlm_hyena_vl_front[] = { { 0, 10, { 0.0f, 0.0f, 1.6f, 0.0f } }, { -1 } };
static _MotionLinkMoveParam mlm_hyena_vl_front_xxg[] = {
    { 0, 11, { 0.0f, 0.0f, 1.6f, 0.0f } },
    { 12, 20, { 0.0f, 0.0f, 0.32f, 0.0f } },
    { -1 },
};
static _MotionLinkMoveParam mlm_hyena_m_swing[] = { { 0, 10, { 0.0f, 0.0f, 3.2f, 0.0f } }, { -1 } };
static _MotionLinkMoveParam mlm_hyena_vl_swing[] = { { 0, 10, { 0.0f, 0.0f, 1.6f, 0.0f } }, { -1 } };
static _MotionLinkMoveParam mlm_hyena_chainsaw[] = { { 0, 10, { 0.0f, 0.0f, 0.8f, 0.0f } }, { -1 } };
static _MotionLinkMoveParam mlm_hyena_gun[] = { { 0, 10, { 0.0f, 0.0f, 1.6f, 0.0f } }, { -1 } };

/* Returns the table for the last hit while the dog flinches or falls, otherwise 0. */
// XBOX 0x000900f0 PC 0x0048ce20
static _MotionLinkMoveParam *EnemyHyenaMotionLinkDamageDataGet(sfObj *obj)
{
    EnemyHyenaWork *ew;
    _MotionLinkMoveParam *param;

    ew = EnemyObjWork(obj);
    param = 0;
    switch (EnemyObjAnimeNum(obj)) {
    case EN_HYENA_ANM_DMH1:
    case EN_HYENA_ANM_DMH2:
    case EN_HYENA_ANM_DMP1:
    case EN_HYENA_ANM_DMP2:
    case EN_HYENA_ANM_DMP3:
    case EN_HYENA_ANM_DMP4:
    case EN_HYENA_ANM_DMS1:
    case EN_HYENA_ANM_DMS2:
    case EN_HYENA_ANM_XXP1:
    case EN_HYENA_ANM_XXP2:
    case EN_HYENA_ANM_XXP3:
    case EN_HYENA_ANM_XXP4:
    case EN_HYENA_ANM_XXS1:
    case EN_HYENA_ANM_XXS2:
    case EN_HYENA_ANM_XXC:
    case EN_HYENA_ANM_XXG1:
    case EN_HYENA_ANM_XXG2:
    case EN_HYENA_ANM_XXG3:
        break;
    default:
        return 0;
    }
    switch (ew->bd_type) {
    case BDT_PIPE:
    case BDT_CUTTER: param = mlm_hyena_s_front; break;
    case BDT_CUTTER_ST:
    case BDT_BOTTLE:
    case BDT_HATCHET:
    case BDT_STUNGUN: param = mlm_hyena_m_front; break;
    case BDT_PIPE_ST:
    case BDT_BAT_ST:
    case BDT_CLUB_ST:
    case BDT_BOTTLE_ST: param = mlm_hyena_l_front; break;
    case BDT_SCOOP_ST: param = mlm_hyena_vl_front; break;
    case BDT_HATCHET_ST:
    case BDT_PICK_ST: param = mlm_hyena_vl_front_xxg; break;
    case BDT_BAT:
    case BDT_CLUB:
    case BDT_SCOOP: param = mlm_hyena_m_swing; break;
    case BDT_PICK: param = mlm_hyena_vl_swing; break;
    case BDT_CHAINSAW:
    case BDT_CHAINSAW_ST: param = mlm_hyena_chainsaw; break;
    case BDT_GUN:
    case BDT_REVOLVER: param = mlm_hyena_gun; break;
    }
    return param;
}

/* Moves the dog in this frame: as far as its animation carries it, less on a slope unless it runs, and as far as the last hit pushes it. A hit
   without shock, except for the chainsaw, leaves it where it is: then its animation does not carry it either. */
// XBOX 0x00090200 PC 0x0048cf30
static void EnemyHyenaMotionLinkMove(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 move;
    sgVec4 quat;
    _MotionLinkMoveParam *param;
    int span;
    sgVec4 mot_move;
    sgVec4 dmg_move;
    sgVec4 dir;
    sgVec4 epos;
    sgLine line;
    sgPolygon *poly;
    sgPlane plane;
    sgVec4 nv;
    sgVec4 unit_y;
    float dot;

    ew = EnemyObjWork(obj);
    sgVectorClear(mot_move);
    param = EnemyHyenaMotionLinkDataGet(obj);
    if (param) {
        while (param->staf != -1) {
            if (EnemyAnimeNowFrame(obj) >= param->staf && EnemyAnimeNowFrame(obj) <= param->endf) {
                span = param->endf - param->staf + 1;
                mot_move[0] = -1.0f * (param->move[0] / span);
                mot_move[1] = -1.0f * (param->move[1] / span);
                mot_move[2] = param->move[2] / span;
                mot_move[0] *= ew->anime_speed;
                mot_move[2] *= ew->anime_speed;
                if (!EnemyHyenaIsRun(obj)) {
                    EnemyObjGetCharaPos(obj, epos);
                    sgVector3Copy(line.start, epos);
                    sgVector3Copy(line.end, epos);
                    line.end[1] += METER(0.1f);
                    poly = sfMaphitHybTestLineFrontHit(&line);
                    if (poly) {
                        sgPolygonGetPlane(poly, &plane);
                        sgVector3Copy(nv, plane.abcd);
                        sgVector3Normalize(nv, nv);
                        unit_y[0] = unit_y[2] = 0.0f;
                        unit_y[1] = -1.0f;
                        dot = sgVector3Dot(nv, unit_y);
                        if (dot > 0.0f) {
                            mot_move[0] *= dot * dot;
                            mot_move[2] *= dot * dot;
                        }
                    }
                }
                sgQuatFromEulerZYX(quat, ew->rot);
                sgQuatMulVector(mot_move, quat, mot_move);
                break;
            }
            param++;
        }
    }

    sgVectorClear(dmg_move);
    param = EnemyHyenaMotionLinkDamageDataGet(obj);
    if (param) {
        if (ew->bd_shock == 0.0f && (ew->bd_type == BDT_CHAINSAW || ew->bd_type == BDT_CHAINSAW_ST)) ew->bd_shock = 1.0f;
        if (ew->bd_shock == 0.0f) {
            sgVectorClear(move);
            EnemyClAddMove(obj, move);
            return;
        }
        while (param->staf != -1) {
            if (EnemyAnimeNowFrame(obj) >= param->staf && EnemyAnimeNowFrame(obj) <= param->endf) {
                span = param->endf - param->staf + 1;
                dmg_move[0] = -1.0f * (param->move[0] / span);
                dmg_move[1] = -1.0f * (param->move[1] / span);
                dmg_move[2] = param->move[2] / span;
                dmg_move[0] *= ew->bd_shock;
                dmg_move[1] *= ew->bd_shock;
                dmg_move[2] *= ew->bd_shock;
                sgVectorClear(dir);
                dir[0] = ew->bd_dir[0];
                dir[2] = ew->bd_dir[2];
                sgQuatFromVertices(quat, sg_vector_unit_z, dir);
                sgQuatMulVector(dmg_move, quat, dmg_move);
                break;
            }
            param++;
        }
    }

    sgVector3Add(move, mot_move, dmg_move);
    EnemyClAddMove(obj, move);
}

/* ---------------------------------------------------------------- what it is after */
// XBOX 0x000905e0 PC 0x0048d320
static void EnemyHyenaTargetReset(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    ew->target = HYENA_TARGET_NONE;
    ew->target_player = -1;
    ew->target_bodypart = 0;
    ew->target_dummy_enable = 0;
}

/* Next to nothing: the smallest number of a float with full precision. For blood and territory it means "nothing found". For Henry it is the least:
   the distance from which he is noticed has to be greater, and with full health it is 0. */
#define SEARCH_FAR 1.1754944e-38f

/* The building world has floors above each other: there EnemyHyenaTargetSearch_sub leaves out what is more than 3 m
   higher or lower; a running Henry is noticed all the same. */
static __inline float floor_distance(float height, float other) { return sgMathAbsF(height - other); }
#define IS_SAME_FLOOR(height, other) (!(gamew.stage == GAME_STAGE_BUILDING && floor_distance(height, other) > 600.0))

/* Looks for something to go to, gives its place in pos, and returns what it is. A pool of blood within 20 m comes before Henry.

   Henry is noticed by his wounds: from as much of 7.5 m as he has lost of his health, so from 3.75 m if half of it is gone. With full health he is
   not noticed at all here, only if he runs (EnemyHyenaTargetSearchPlayerRun) or touches the dog (EnemyHyenaAngryCollidePlayer).

   Two things never come: Eileen, because only playerw[0] is looked at, so player_find is -1 or 0; the second places in the arrays would be hers. And
   a territory, because nothing in the game makes one (ENEMY_EFFECT_TERRITORY); it would be a mark that dogs can smell. */
// XBOX 0x00091480 PC 0x0048e2c0
static EnemyHyenaTarget EnemyHyenaTargetSearch_sub(sfObj *obj, float *pos)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    EnemySenseResult terri_res;
    float blood_dist;
    float terri_dist;
    _PLAYER_WORK *pw;
    float player_dist[2];
    float life_rate[2];
    EnemyHyenaTarget trg_pid[2] = { HYENA_TARGET_HENRY, HYENA_TARGET_EILEEN };
    float player_find_dist_max;
    int player_find;
    sgVec4 epos;

    EnemyObjGetCharaPos(obj, epos);

    player_find = -1;
    if (!EnemyHyenaIgnonePlayerCheck(obj)) {
        pw = &playerw[PLAYER_HENRY];
        player_dist[0] = SEARCH_FAR;
        if (pw->obj) {
            life_rate[0] = pw->life / pw->life_max;
            if (life_rate[0] <= 1.0f) {
                player_dist[0] = METER(7.5f) * (1.0f - life_rate[0]);
                player_find_dist_max = SEARCH_FAR;
                if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) <= player_dist[0]) {
                    if (player_dist[0] > player_find_dist_max) player_find = PLAYER_HENRY;
                }
            }
        }
    }

    blood_dist = SEARCH_FAR;
    if (!EnemyHyenaIgnoneBloodpoolCheck(obj)) {
        if (EnemySenseSmellOfBlood(&ew->blood_res, obj, METER(20.0f)) == EN_SENSE_RES_FOUND) {
            blood_dist = EnemyMeasureTargetDist(EnemyObjCharaPos(obj), ew->blood_res.pos);
        }
    }

    terri_dist = SEARCH_FAR;
    if (!EnemyHyenaIgnoneTerritoryCheck(obj)) {
        if (EnemySenseSmellOfTerritory(&terri_res, obj, METER(7.5f)) == EN_SENSE_RES_FOUND) {
            terri_dist = EnemyMeasureTargetDist(EnemyObjCharaPos(obj), terri_res.pos);
        }
    }

    if (blood_dist != SEARCH_FAR) {
        if (IS_SAME_FLOOR(epos[1], ew->blood_res.pos[1])) {
            sgVectorCopy(pos, ew->blood_res.pos);
            return HYENA_TARGET_BLOOD;
        }
    }
    if (player_find != -1) {
        if (IS_SAME_FLOOR(epos[1], playerw[player_find].pos[1])) {
            sgVectorCopy(pos, playerw[player_find].pos);
            return trg_pid[player_find];
        }
    }
    if (terri_dist != SEARCH_FAR) {
        if (IS_SAME_FLOOR(epos[1], terri_res.pos[1])) {
            sgVectorCopy(pos, terri_res.pos);
            return HYENA_TARGET_TERRITORY;
        }
    }
    return HYENA_TARGET_NONE;
}

/* Looks for a target and makes it its own. Returns 1 if it has one now. If Henry runs near it, he comes before all others. */
// XBOX 0x00095190 PC 0x004920d0
static int EnemyHyenaTargetSearch(sfObj *obj, float *pos)
{
    EnemyHyenaWork *ew;
    EnemyHyenaTarget target;
    int set_blood;
    int set_player;
    int set_territory;

    ew = EnemyObjWork(obj);
    set_blood = 0;
    set_player = 0;
    set_territory = 0;
    if (EnemyHyenaTargetSearchPlayerRun(obj)) return 1;

    target = EnemyHyenaTargetSearch_sub(obj, pos);
    if (target == HYENA_TARGET_BLOOD) {
        set_blood = 1;
    } else if (EnemyHyenaTargetCheckHuman(target)) {
        set_player = 1;
    } else if (target == HYENA_TARGET_TERRITORY) {
        set_territory = 1;
    }

    if (set_blood) {
        EnemyHyenaTargetReset(obj);
        ew->target = target;
        return 1;
    }
    if (set_player) {
        EnemyHyenaTargetReset(obj);
        ew->target = target;
        EnemyHyenaTargetSetPlayer(obj, ew->target);
        EnemyHyenaAngryTimerset(obj, sfSysEnvFPS() * 20);
        return 1;
    }
    if (set_territory) {
        EnemyHyenaTargetReset(obj);
        ew->target = target;
        return 1;
    }
    EnemyHyenaTargetReset(obj);
    return 0;
}

/* If Henry runs within 7.5 m of it, it goes after him: returns 1. */
// XBOX 0x00091c60 PC 0x0048eaa0
static int EnemyHyenaTargetSearchPlayerRun(sfObj *obj)
{
    EnemyHyenaWork *ew;
    int ret;
    float dist;

    ew = EnemyObjWork(obj);
    if (EnemyHyenaIgnonePlayerCheck(obj)) return 0;
    ret = 0;
    dist = EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER);
    if (dist <= METER(7.5f) && PlayerInfoIsHenryRun() == 1) {
        EnemyHyenaTargetReset(obj);
        ew->target = HYENA_TARGET_HENRY;
        EnemyHyenaTargetSetPlayer(obj, ew->target);
        EnemyHyenaAngryTimerset(obj, sfSysEnvFPS() * 20);
        ret = 1;
    }
    return ret;
}

/* Henry, or Eileen, is the one it is after. */
// XBOX 0x00091710 PC 0x0048e560
static void EnemyHyenaTargetSetPlayer(sfObj *obj, EnemyHyenaTarget trgtype)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    ew->target_player = -1;
    if (trgtype == HYENA_TARGET_HENRY) {
        ew->target_player = PLAYER_HENRY;
    } else if (trgtype == HYENA_TARGET_EILEEN) {
        ew->target_player = 1;              /* Eileen */
    }
    EnemyHyenaTargetDummyPlayerInit(obj);
}

/* Chance decides whether it goes straight at him or, two times in three, at a place that swings to and fro beside him; and to which side that place
   moves first. */
// XBOX 0x00090600 PC 0x0048d340
static void EnemyHyenaTargetDummyPlayerInit(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    if (sgMathRandI() % 3 != 2) ew->target_dummy_enable = 1;    /* two times in three. On the PC always: its random number % 3 is never 2 */
    if (ew->target_dummy_enable) {
        /* nobody asks for this one */
        ew->target_dummy_rot = (sgMathRandI() & 1 ? 1.0f : -1.0f) * (RAD(180.0f) * sgMathRandF());
        sgVectorClear(ew->target_dummy_move);
        ew->target_dummy_lr = sgMathRandI() & 1;
    }
}

/* Moves that place on, one frame: up to 1.5 m to each side while the dog runs, 1.25 m and five times slower while it walks. */
// XBOX 0x00090680 PC 0x0048d3e0
static void EnemyHyenaTargetDummyMoveUpdata(sfObj *obj)
{
    EnemyHyenaWork *ew;
    float limit;
    float unit;

    ew = EnemyObjWork(obj);
    if (EnemyHyenaIsRun(obj)) {
        unit = 20.0f;
        limit = METER(1.5f);
    } else {
        unit = 4.0f;
        limit = METER(1.25f);
    }

    if (ew->target_dummy_lr) {
        ew->target_dummy_move[0] += unit;
        if (ew->target_dummy_move[0] >= limit) ew->target_dummy_lr = 1 - ew->target_dummy_lr;
    } else {
        ew->target_dummy_move[0] -= unit;
        if (ew->target_dummy_move[0] <= -limit) ew->target_dummy_lr = 1 - ew->target_dummy_lr;
    }
}

/* Returns 1 if it is after Henry or Eileen. */
static int EnemyHyenaTargetCheckHuman(int target)
{
    return target >= HYENA_TARGET_PLAYER && target <= HYENA_TARGET_PLAYER_MAX;
}

/* Once a frame: target_pos follows him. A pool of blood stays where it was found. */
// XBOX 0x00090710 PC 0x0048d470
static void EnemyHyenaTargetPosUpdate(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 ppos;
    sgVec4 epos;
    sgVec4 pos;
    sgMat4 mat;
    float rad;

    ew = EnemyObjWork(obj);
    switch (ew->target) {
    case HYENA_TARGET_HENRY:
    case HYENA_TARGET_EILEEN:
        PlayerGetPos(ppos, ew->target_player);
        EnemyObjGetCharaPos(obj, epos);
        sgVector3Copy(ew->target_pos, ppos);
        if (ew->target_dummy_enable && (EnemyObjStep(obj) == EN_HYENA_STEP_APPROACH || EnemyObjStep(obj) == EN_HYENA_STEP_RUN_ATTACK)) {
            EnemyHyenaTargetDummyMoveUpdata(obj);           /* beside him, seen from the dog */
            rad = CalcRadianXZ_V2V(ppos, epos);
            sgMatrixRotY(mat, sg_matrix_unit, rad);
            sgMatrixMulVector(pos, mat, ew->target_dummy_move);
            sgVector3Add(ew->target_pos, ew->target_pos, pos);
        }
        break;
    }
}

/* target_rad: the direction to its target */
static void EnemyHyenaTargetRadianSet(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 epos;

    ew = EnemyObjWork(obj);
    EnemyObjGetCharaPos(obj, epos);
    ew->target_rad = CalcRadianXZ_V2V(ew->target_pos, epos);
}

/* Turns it toward target_rad ("horming": homing), by horming_rad_unit at most. Returns 1 if it looks there now. */
// XBOX 0x000907e0 PC 0x0048d560
static int EnemyHyenaTargetRadianHorming(sfObj *obj, float horming_rad_unit)
{
    EnemyHyenaWork *ew;
    float area;
    sgVec4 dir0;
    sgVec4 dir1;

    ew = EnemyObjWork(obj);
    CalcDirvectorXZ_Radian(dir0, ew->rot[1], 1.0f);
    CalcDirvectorXZ_Radian(dir1, ew->target_rad, 1.0f);
    area = side_xz(sg_vector_zero, dir0, dir1);
    if (area == 0.0f) return 1;

    if (area < 0.0f) {
        ew->rot[1] -= horming_rad_unit;
        ew->rot[1] = sgMathAngleRegulateF(ew->rot[1]);
        CalcDirvectorXZ_Radian(dir0, ew->rot[1], 1.0f);
        area = side_xz(sg_vector_zero, dir0, dir1);
        if (area > 0.0f) {                  /* that was too far */
            ew->rot[1] = ew->target_rad;
            ew->rot[1] = sgMathAngleRegulateF(ew->rot[1]);
            return 1;
        }
    } else if (area > 0.0f) {
        ew->rot[1] += horming_rad_unit;
        ew->rot[1] = sgMathAngleRegulateF(ew->rot[1]);
        CalcDirvectorXZ_Radian(dir0, ew->rot[1], 1.0f);
        area = side_xz(sg_vector_zero, dir0, dir1);
        if (area < 0.0f) {
            ew->rot[1] = ew->target_rad;
            ew->rot[1] = sgMathAngleRegulateF(ew->rot[1]);
            return 1;
        }
    }
    return 0;
}

/* Returns 1 if Henry is no more than rad_range away from where it looks. */
// XBOX 0x000909e0 PC 0x0048d720
static int EnemyHyenaDetectPlayerFront(sfObj *obj, float rad_range)
{
    EnemyHyenaWork *ew;
    sgVec4 ppos;
    sgVec4 sub;
    float rad;
    sgVec4 epos;

    ew = EnemyObjWork(obj);
    EnemyObjGetCharaPos(obj, epos);
    PlayerGetPos(ppos, PlayerGetCurrentType());
    sgVectorSub(sub, ppos, epos);
    sgVector3Normalize(sub, sub);

    rad = sgMathAngleRegulateF(atan2(sub[0], sub[2]) - ew->rot[1]);
    if (rad_range >= rad && -rad_range <= rad) return 1;
    return 0;
}

/* Returns a number above 0 if pos is on its right, below 0 if it is on its left. */
// XBOX 0x00090a80 PC 0x0048d7f0
static float EnemyHyenaDetectSide(sfObj *obj, float *pos)
{
    EnemyHyenaWork *ew;
    sgVec4 epos;
    sgVec4 dir0;
    sgVec4 dir1;
    float rad;

    ew = EnemyObjWork(obj);
    EnemyObjGetCharaPos(obj, epos);
    rad = CalcRadianXZ_V2V(pos, epos);
    CalcDirvectorXZ_Radian(dir0, ew->rot[1], 1.0f);
    CalcDirvectorXZ_Radian(dir1, rad, 1.0f);
    return side_xz(sg_vector_zero, dir0, dir1);
}

/* Returns 1 if he looks away from it: the same way as the dog, give or take 63 degrees. */
// XBOX 0x00090b20 PC 0x0048d880
static int EnemyHyenaDetectPlayerBackside(sfObj *obj)
{
    EnemyHyenaWork *ew;
    sgVec4 dir0;
    sgVec4 dir1;
    float dot;

    ew = EnemyObjWork(obj);
    CalcDirvectorXZ_Radian(dir0, ew->rot[1], 1.0f);
    CalcDirvectorXZ_Radian(dir1, playerw[ew->target_player].rot[1], 1.0f);
    dot = sgVector3Dot(dir0, dir1);
    return dot > 0.45f ? 1 : 0;
}

/* what he did in this frame, for EnemyHyenaFrighten in the next one */
static void EnemyHyenaOldPlayerStatSet(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);

    if (EnemyHyenaTargetCheckHuman(ew->target)) {
        ew->old_playerstat = player_ext_info[ew->target_player].status;
    } else {
        ew->old_playerstat = PLAYER_STAT_ABSENT;
    }
}

static PlayerExtStatus EnemyHyenaOldPlayerStat(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    return ew->old_playerstat;
}

/* ---------------------------------------------------------------- timers, all in frames: each is set, counted down once a frame, and asked for. What
   they are for stands in en_hyena.h */
static void EnemyHyenaAngryTimerset(sfObj *obj, int timer)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    ew->angry_timer = timer;
}

static void EnemyHyenaAngryUpdate(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    if (ew->angry_timer > 0) ew->angry_timer--;
}

static int EnemyHyenaAngryCheck(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    return ew->angry_timer > 0;
}

/* If Henry has touched it while it was after nothing, or after blood, it goes for him. */
// XBOX 0x00091740 PC 0x0048e590
static void EnemyHyenaAngryCollidePlayer(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    if (!EnemyHyenaTargetCheckHuman(ew->target)) {
        switch (EnemyObjStep(obj)) {
        case EN_HYENA_STEP_NT:
        case EN_HYENA_STEP_WANDER:
        case EN_HYENA_STEP_APPROACH:
        case EN_HYENA_STEP_LIE_DOWN:
        case EN_HYENA_STEP_SMELL:
        case EN_HYENA_STEP_BLOOD_SIP:
        case EN_HYENA_STEP_SMELL_TERRITORY:
            if (EnemyClCheckLastCollidePlayer(obj)) {
                ew->target = HYENA_TARGET_PLAYER;
                EnemyHyenaTargetSetPlayer(obj, ew->target);
                EnemyHyenaAngryTimerset(obj, sfSysEnvFPS() * 20);
                EnemyHyenaNextStepIssue(obj, EN_HYENA_STEP_APPROACH);
            }
            break;
        }
    }
}

static void EnemyHyenaIgnoneBloodpoolTimerset(sfObj *obj, int timer)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    ew->ignore_blood_timer = timer;
}

static void EnemyHyenaIgnoneBloodpoolUpdate(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    if (ew->ignore_blood_timer > 0) ew->ignore_blood_timer--;
}

static int EnemyHyenaIgnoneBloodpoolCheck(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    return ew->ignore_blood_timer > 0;
}

static void EnemyHyenaIgnoneTerritoryTimerset(sfObj *obj, int timer)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    ew->ignore_terri_timer = timer;
}

static void EnemyHyenaIgnoneTerritoryUpdate(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    if (ew->ignore_terri_timer > 0) ew->ignore_terri_timer--;
}

static int EnemyHyenaIgnoneTerritoryCheck(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    return ew->ignore_terri_timer > 0;
}

static void EnemyHyenaIgnonePlayerTimerset(sfObj *obj, int timer)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    ew->ignore_play_timer = timer;
}

static void EnemyHyenaIgnonePlayerUpdate(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    if (ew->ignore_play_timer > 0) ew->ignore_play_timer--;
}

static int EnemyHyenaIgnonePlayerCheck(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    return ew->ignore_play_timer > 0;
}

static void EnemyHyenaInvalidWalkAttackTimerset(sfObj *obj, int timer)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    ew->invalid_walkattack_timer = timer;
}

static void EnemyHyenaInvalidWalkAttackUpdate(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    if (ew->invalid_walkattack_timer > 0) ew->invalid_walkattack_timer--;
}

static int EnemyHyenaInvalidWalkAttackCheck(sfObj *obj)
{
    EnemyHyenaWork *ew = EnemyObjWork(obj);
    return ew->invalid_walkattack_timer > 0;
}

/* After a bite it does not begin to growl out of APPROACH for 6 seconds at the easy level, for 3 at the normal; at the hard level only the pause for
   all dogs counts (walk_attack_group_invalid_timer). */
// XBOX 0x00090b90 PC 0x0048d910
static void EnemyHyenaSetInvalidWalkAttack(sfObj *obj)
{
    switch (gamew.level) {
    case ACTION_LEVEL_BEGINNER:
    case ACTION_LEVEL_EASY:
        EnemyHyenaInvalidWalkAttackTimerset(obj, sfSysEnvFPS() * 6);
        break;
    case ACTION_LEVEL_NORMAL:
        EnemyHyenaInvalidWalkAttackTimerset(obj, sfSysEnvFPS() * 3);
        break;
    case ACTION_LEVEL_HARD:
        break;
    }
}

/* Begins a long sound; it goes on until ...Stop, at the latest until the next animation. */
// XBOX 0x000917e0 PC 0x0048e630
static void EnemyHyenaLoopSoundCall(sfObj *obj, int se)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    EnemyHyenaLoopSoundStop(obj);
    ew->loop_se = se;
    ew->loop_se_slot = EnemySoundCallTX(obj, se);
}

// XBOX 0x00090be0 PC 0x0048d960
static void EnemyHyenaLoopSoundStop(sfObj *obj)
{
    EnemyHyenaWork *ew;

    ew = EnemyObjWork(obj);
    if (ew->loop_se) {
        EnemySoundStop(ew->loop_se, ew->loop_se_slot);
        ew->loop_se = 0;
        ew->loop_se_slot = 0;
    }
}

/* The time belongs to all dogs: only the first one in the scene counts it down. */
static void EnemyHyenaWalkAttackGroupInvalidUpdate(sfObj *obj)
{
    sfObj *search_obj;

    search_obj = EnemyControlSearchObjKind(ENEMY_KIND_HYENA, 0);
    if (search_obj == obj) {
        if (walk_attack_group_invalid_timer > 0) walk_attack_group_invalid_timer--;
    }
}

static int EnemyHyenaWalkAttackGroupInvalidCheck(void)
{
    return walk_attack_group_invalid_timer != 0;
}

/* Returns 1 if the dogs leap back at this level: from the normal one on. Only EnemyHyenaControlRise does not ask. */
// XBOX 0x00090c20 PC 0x0048d9a0
static int EnemyHyenaBackStepGameLevel(void)
{
    int ret;

    switch (gamew.level) {
    case ACTION_LEVEL_BEGINNER:
    case ACTION_LEVEL_EASY:
        ret = 0;
        break;
    case ACTION_LEVEL_NORMAL:
    case ACTION_LEVEL_HARD:
        ret = 1;
        break;
    }
    return ret;
}

/* Returns 1 if it runs but has moved less than 10 cm a frame for `time` frames: it has run against something. */
// XBOX 0x00090c60 PC 0x0048d9c0
static int EnemyHyenaRunCornerCheck(sfObj *obj, int time)
{
    EnemyHyenaWork *ew;
    sgVec4 epos;
    sgVec4 old_epos;
    int ret;

    ew = EnemyObjWork(obj);
    if (!EnemyHyenaIsRun(obj)) return 0;
    sgVectorClear(epos);
    EnemyObjGetCharaPos(obj, epos);
    epos[1] = 0.0f;
    sgVectorClear(old_epos);
    old_epos[0] = ew->old_epos_x;
    old_epos[1] = 0.0f;
    old_epos[2] = ew->old_epos_z;

    ret = 0;
    if (EnemyMeasureTargetDist(old_epos, epos) < 20.0) {
        ew->wk[0].si++;
        if (ew->wk[0].si >= time) ret = 1;
    } else {
        ew->wk[0].si = 0;
    }
    return ret;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
