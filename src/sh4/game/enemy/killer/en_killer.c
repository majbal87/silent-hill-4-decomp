/* sh4/game/enemy/killer/en_killer.c: Walter Sullivan, who hunts the player through the second half of the game. EnemyObjType says what he holds:
   0 a pipe and a gun, 1 two guns, 2 the chain saw and a gun; 3 and 4 stand in one place with two guns and shoot at the player as soon as he is in
   sight and within 10 m (step CM). In the scenes 14, 15 and 19 of the forest, and in the water prison if the player comes through door 6, he is not
   there at first, but comes in by the player's door (in scene 14 always by door 17; step WAIT).

   He wanders (WANDER, RUN), attacks other enemies on his way (CATTACK: one that is nearer to him than Henry and Eileen, within
   5 m; he walks up to 2 m and uses pipe or saw, or shoots if he has two guns) and goes to the player when he notices him (APPROACH). Then he aims and
   shoots (READY, SHOOT; with two guns RAPIDFIRE), or runs at him (DASH) and strikes (ATTACK). In between he keeps away: ESCAPE to load his guns,
   INTERVAL, BACKSTEP. When the player is dead he shoots on (FINISH).
   He cannot be killed. Without health he lies on the ground for 30 to 60 seconds and gets up again; if he is hit during that time, he stays down
   until all of his health is back (step DOWN).

   Every frame EnemyKillerHandle runs one step (killer_jump_table, EnemyKillerStep).
   The two objects of the last fight also come here; they are handed on to en_killer_last.c. */
#include "en_killer.h"
#include "gamemain.h"

#define ATTACK_DIST METER(2.0f)             /* so near he strikes */

/* sub steps of DAMAGE and DOWN, because other functions ask for them too */
#define DAMAGE_STAGGER      1
#define DAMAGE_BEFORE_FALL  2               /* staggers, then falls */
#define DAMAGE_FALL         3
#define DOWN_LIE            1
#define DOWN_STRUGGLE       2
#define DOWN_GET_UP         3
#define DOWN_DIE            4               /* hit on the ground, and no health is left */
#define DOWN_DEAD           5               /* lies as if dead until all of it is back */
#define DOWN_WAKE           6

static void EnemyKillerControl(sfObj *obj);
static void EnemyKillerControlInit(sfObj *obj);
static void EnemyKillerControlWander(sfObj *obj);
static void EnemyKillerControlRun(sfObj *obj);
static void EnemyKillerControlCAttack(sfObj *obj);
static void EnemyKillerControlApproach(sfObj *obj);
static void EnemyKillerControlReady(sfObj *obj);
static void EnemyKillerControlShoot(sfObj *obj);
static void EnemyKillerControlRapidFire(sfObj *obj);
static void EnemyKillerControlEscape(sfObj *obj);
static void EnemyKillerControlDash(sfObj *obj);
static void EnemyKillerControlAttack(sfObj *obj);
static void EnemyKillerControlInterval(sfObj *obj);
static void EnemyKillerControlBackStep(sfObj *obj);
static void EnemyKillerControlDamage(sfObj *obj);
static void EnemyKillerControlDown(sfObj *obj);
static void EnemyKillerControlFinish(sfObj *obj);
static void EnemyKillerControlCM(sfObj *obj);
static void EnemyKillerControlWait(sfObj *obj);
static void EnemyKillerControlEvent(sfObj *obj);
static void EnemyKillerControlTest(sfObj *obj);
static void EnemyKillerSoundCall(sfObj *obj, int sound_no);
static void EnemyKillerSoundStop(sfObj *obj);
static void EnemyKillerFindPlayer(sfObj *obj);
static void EnemyKillerSetEventDamageCheck(sfObj *obj);
static int EnemyKillerCheckNarrowPassage(sfObj *obj);
static int EnemyKillerCheckAttackRange(sfObj *obj);
static int EnemyKillerSearchEnemy(sfObj *obj);
static void EnemyKillerRecover(sfObj *obj);
static void EnemyKillerRevival(sfObj *obj);
static void EnemyEDKillerDamage(void *obj);
static void EnemyEDKillerAdditionalDamageDown(void *obj);

/* so many weak hits in a row do not stop him yet, by the game's level */
static float super_armor_endurance[5] = { 1.0f, 1.0f, 2.0f, 2.0f, 2.0f };

/* the two objects of the last fight */
static int check_boss(sfObj *obj) { return (EnemyObjFirstStatus(obj) & 0xf) == ENEMY_STATUS_BOSS; }
static int check_body(sfObj *obj) { return (EnemyObjFirstStatus(obj) & 0xf) == ENEMY_STATUS_EVENT_2; }

static int check_final_stage(void)
{
    int r = 0;

    switch (EnemyNowStage()) {
    case GAME_STAGE_PAST_HOME:
    case GAME_STAGE_LAST:
        r = 1;
        break;
    }
    return r;
}

// PC 0x004a2130
void EnemyKillerConstruct(sfObj *obj)
{
    EnemyKillerWork *ew;
    EnemyManageEntryType etype;
    int type;
    sfObj *tobj;

    if (check_boss(obj)) {
        EnemyKillerLastConstruct(obj);
        return;
    } else if (check_body(obj)) {
        EnemyKillerBodyConstruct(obj);
        return;
    }
    EnemyObjConstruct(obj, ENEMY_KIND_KILLER);
    /* another object of this same enemy is here already */
    tobj = EnemyControlSearchObjID(EnemyObjID(obj));
    if (tobj && EnemyObjCondition(tobj) != ENEMY_CONDITION_ERASE) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL ||
        etype == ENEMY_MANAGE_ENTRY_TYPE_FLAG_WAIT) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    type = EnemyObjType(obj);
    /* Scene 11 of the past home, where he stands at z = 11.75 m: if the player does not come in from beyond him, he is gone for good */
    if (type == KIL_TYPE_GUN2 && EnemyGetPlayerPos(PLAYER)[2] < METER(13.0f)) {
        EnemyManageFlagSet(EnemyNowStage(), EnemyObjSerial(obj));
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    EnemyObjCharaConstruct(obj, 0, 0);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyKillerWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_KILLER, 0), EnemyParameterEndurance(ENEMY_KIND_KILLER, 0));
    EnemyObjSetCenterHeight(obj, METER(0.5f));
    EnemyObjSetTargetHeight(obj, METER(1.5f));
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_HEAVY, EN_CL_TYPE_NORMAL_H, METER(0.4f));
    EnemyKillerSetHit(obj);
    ew->search = EnemySearchDataAllocate(ENEMY_PATH_DETAIL);
    ew->player_check = EnemySenseDataWorkGet();
    if (!EnemyAnimeConstruct(obj, EN_KIL_ANM_NT) || !ew->search || !ew->player_check) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
        EnemyObjCommitSuicide(obj);
        return;
    }
    EnemyKillerSubConstruct(obj);
    EnemyControlEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) {
        EnemyKillerDataExtract(obj);
    } else if ((EnemyObjFirstStatus(obj) & 0xf) == ENEMY_STATUS_EVENT_1) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_EVENT);
        EnemyObjSetStep(obj, KIL_STEP_EVENT);
        goto end;
    }
    /* With ENEMY_PLACE_WAIT he follows the player through the door (WAIT); in the water prison only through door 6, and whoever comes in by another
       way finds him there already. In the subway no scene has him with ENEMY_PLACE_WAIT. */
    if ((EnemyObjFirstStatus(obj) & ENEMY_PLACE_MASK) == ENEMY_PLACE_WAIT) {
        if (EnemyNowStage() == GAME_STAGE_SUBWAY || (EnemyNowStage() == GAME_STAGE_WATER && gamew.start_door != 6)) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        } else {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
            EnemyControlLeave(obj);
            EnemyObjSetStep(obj, KIL_STEP_WAIT);
        }
    } else {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
    }
end:
    ew->super_armor_count = 0;
    ew->super_armor_wait = 0.0f;
    ew->sound_slot = -1;
    EnemyObjFlagSet(obj, ENEMY_FLAG_BLOOD_ENABLE);
}

// PC 0x004a4d60
void EnemyKillerHandle(sfObj *obj)
{
    if (check_boss(obj)) {
        EnemyKillerLastHandle(obj);
        return;
    } else if (check_body(obj)) {
        EnemyKillerBodyHandle(obj);
        return;
    }
    EnemyObjCommonHandle(obj);
    EnemyKillerControl(obj);
    EnemyKillerHeadControl(obj);
    EnemyKillerHandControl(obj);
    EnemyAnimeProcess(obj);
    EnemyKillerSubMove(obj);
    EnemyKillerSetLighting(obj);
    EnemyClFreeFall(obj);
    EnemyClExecMoveCenter(obj);
    EnemySystemPutAway();
    if (EnemyCheckConditionForDraw(obj)) {
        sfCharacterSetDrawOff(EnemyObjChara(obj), EnemyClCheckHitCamera(obj, 0));
        EnemyObjCharaDraw(obj);
        EnemyKillerWeaponDraw(obj);
    } else {
        EnemyObjCharaErase(obj);
        EnemyKillerWeaponHidden(obj);
    }
}

// PC 0x004a0550
void EnemyKillerDraw(sfObj *obj)
{
    if (check_boss(obj)) {
        EnemyKillerLastDraw(obj);
    } else if (check_body(obj)) {
        EnemyKillerBodyDraw(obj);
    } else {
        EnemyObjDrawCommonHandle(obj);
        EnemyKillerSubDraw(obj);
        EnemySystemPutAway();
    }
}

// PC 0x004a23c0
void EnemyKillerDestruct(sfObj *obj)
{
    EnemyKillerWork *ew;

    EnemySystemPrepare();
    if (check_boss(obj)) {
        EnemyKillerLastDestruct(obj);
        return;
    } else if (check_body(obj)) {
        EnemyKillerBodyDestruct(obj);
        return;
    }
    EnemyKillerSubDestruct(obj);
    EnemyKillerSoundStop(obj);
    ew = EnemyObjWork(obj);
    EnemySearchDataDestruct(ew->search);
    EnemySenseDataWorkFree(ew->player_check);
    EnemyKillerDataPreserve(obj);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

// PC 0x004a05a0
void EnemyKillerDataPreserve(sfObj *obj)
{
    EnemyManageDataOne *pe;

    if (check_boss(obj)) {
        EnemyKillerLastDataPreserve(obj);
        return;
    } else if (check_body(obj)) {
        return;
    }
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_ERASE || EnemyObjCondition(obj) == ENEMY_CONDITION_EVENT) return;
    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
    pe->hp = EnemyBattleHP(obj);
}

/* The player is back in the scene: Walter has got back half of the health he had lost. */
// PC 0x004a0610
void EnemyKillerDataExtract(sfObj *obj)
{
    EnemyManageDataOne *pe;

    if (check_boss(obj)) {
        EnemyKillerLastDataExtract(obj);
        return;
    } else if (check_body(obj)) {
        return;
    }
    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    EnemyBattleResetHP(obj, (pe->hp));
    EnemyBattleAddHP(obj, (EnemyBattleMaxHP(obj) - EnemyBattleHP(obj)) * 0.5f);
    EnemyManageDataEraseDirect(pe);
    EnemyObjSetStep(obj, KIL_STEP_INIT);
}

/* in the order of EnemyKillerStep */
static void (*killer_jump_table[KIL_STEP_MAX])(sfObj *) = {
    EnemyKillerControlInit, EnemyKillerControlWander, EnemyKillerControlRun, EnemyKillerControlCAttack, EnemyKillerControlApproach,
    EnemyKillerControlReady, EnemyKillerControlShoot, EnemyKillerControlRapidFire, EnemyKillerControlEscape, EnemyKillerControlDash,
    EnemyKillerControlAttack, EnemyKillerControlInterval, EnemyKillerControlBackStep, EnemyKillerControlDamage, EnemyKillerControlDown,
    EnemyKillerControlFinish, EnemyKillerControlCM, EnemyKillerControlCM, EnemyKillerControlWait, EnemyKillerControlEvent, EnemyKillerControlTest
};

// PC 0x004a4cd0
static void EnemyKillerControl(sfObj *obj)
{
    EnemyKillerWork *ew;
    int step;
    float dt;

    ew = EnemyObjWork(obj);
    EnemyKillerSetEventDamageCheck(obj);
    dt = EnemySecondPerFrame();
    /* after every 1.6 seconds without a hit one of the counted hits is forgotten */
    if ((ew->super_armor_wait += dt) >= 1.6f) {
        ew->super_armor_wait = 0.0f;
        if (--ew->super_armor_count < 0) ew->super_armor_count = 0;
    }
    if (ew->sound_slot >= 0) EnemySoundCallChangeT(obj, ew->sound_no, ew->sound_slot);
    step = EnemyObjStep(obj);
    killer_jump_table[step](obj);
    EnemyKillerRecover(obj);
}

// PC 0x004a06b0
static void EnemyKillerControlInit(sfObj *obj)
{
    switch (EnemyObjType(obj)) {
    case KIL_TYPE_GUN2:
        EnemyObjSetStep(obj, KIL_STEP_CM);
        break;
    case KIL_TYPE_GUN3:
        EnemyObjSetStep(obj, KIL_STEP_CM2);
        break;
    default:
        EnemyObjSetStep(obj, KIL_STEP_WANDER);
        break;
    }
}

/* Picks a place to walk to. Tries a hundred times for a random one in the same part of the scene and more than 5 m away; if there is none, it
   takes the last one, good or not. */
// PC 0x004a06f0
static void set_target(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *pos;
    sgVec4 tpos;
    EnemyMeasureResult mres;
    int i;
    int p;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    p = EnemyGetPartitionInScene(pos);
    for (i = 0; i < 100; i++) {
        EnemyGetRandomPointInPassage(tpos, METER(0.4f));
        if (!EnemyMeasureFloor(&mres, tpos)) continue;
        tpos[1] = mres.pos[1] - METER(0.2f);
        if (EnemyGetPartitionInScene(tpos) == p && EnemyMeasureTargetDistXZ(pos, tpos) > METER(5.0f)) break;
    }
    sgVectorCopy(ew->target_pos, tpos);
}

/* Gives the next point on the way to target_pos. Returns 0 if there is no way. */
// PC 0x004a07b0
static int search_path(sfObj *obj, float *target)
{
    EnemyKillerWork *ew;
    EnemySearchPoint *esp;
    sgVec4 pos;

    ew = EnemyObjWork(obj);
    EnemyObjGetCharaPos(obj, pos);
    pos[1] -= METER(0.2f);
    esp = EnemySearchPointTmpAllocate();
    if (!EnemySearchPath(ew->search, esp, pos, ew->target_pos)) return 0;
    if (!EnemySearchPathGetTargetPoint(ew->search, esp, pos, METER(0.4f), METER(2.0f))) return 0;
    EnemySearchPointGetPos(esp, target);
    return 1;
}

/* Walks from one random place to the next. At the end of each stride he looks for another enemy to attack, then for the player. */
// PC 0x004a2450
static void EnemyKillerControlWander(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 rot;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyKillerSetTargetObj(obj, 0);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:                                 /* picks a new goal */
        set_target(obj);
        /* if it lies ahead of him, he runs in one of ten cases; RUN then picks a goal of its own */
        sgVector3Sub(tpos, ew->target_pos, pos);
        if (EnemyCalcDirDiff(tpos, rot) > 0.0f && sgMathRandF() < 0.1f) {
            EnemyObjSetStep(obj, KIL_STEP_RUN);
            return;
        }
        EnemySearchPathReset(ew->search);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 2:                                 /* walks there */
        if (!search_path(obj, tpos)) {
            EnemyObjPrevSubStep(obj);
            break;
        }
        d = dt * RAD(90);
        if (EnemyClCheckLastCollideMap(obj)) d *= 4.0f;         /* he has run into a wall: turns faster */
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, d);
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyMeasureTargetDistXZ(pos, ew->target_pos) < METER(2.0f)) EnemyObjPrevSubStep(obj);
        break;
    }
    if (EnemyAnimeFrameRatio(obj) > 0.9f) {
        if (EnemyKillerSearchEnemy(obj)) {
            EnemyObjSetStep(obj, KIL_STEP_CATTACK);
            return;
        }
        EnemyKillerFindPlayer(obj);
    }
}

/* Runs from place to place. When he reaches one after more than five seconds he rests there (the animations BAS0 and BAS1), the longer the
   longer he has run; meanwhile his health comes back (EnemyKillerRecover). */
// PC 0x004a2600
static void EnemyKillerControlRun(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 rot;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        ew->timer = 0.0f;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:
        set_target(obj);
        EnemySearchPathReset(ew->search);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 2:
        ew->timer += dt;
        if (!search_path(obj, tpos)) {
            EnemyObjPrevSubStep(obj);
            break;
        }
        d = dt * RAD(90);
        if (EnemyClCheckLastCollideMap(obj)) d *= 4.0f;
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, d);
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyMeasureTargetDistXZ(pos, ew->target_pos) < METER(2.0f)) {
            if (ew->timer > 10.0f) {
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_BAS1);
                EnemyObjNextSubStep(obj);
            } else if (ew->timer > 5.0f) {
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_BAS0);
                EnemyObjNextSubStep(obj);
            } else {
                EnemyObjPrevSubStep(obj);
            }
        }
        break;
    case 3:                                 /* rests */
        if ((ew->timer -= dt * (1.0f + 5.0f * sgMathRandF())) <= 0.0f) {
            if (EnemyKillerSearchEnemy(obj)) EnemyObjSetStep(obj, KIL_STEP_CATTACK);
            else EnemyObjSetStep(obj, KIL_STEP_WANDER);
        }
        return;
    }
    if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_WALK) {
        if (EnemyAnimeFrameRatio(obj) > 0.2f) EnemyKillerAnimeSet(obj, EN_KIL_ANM_RUN);
    } else {
        if (EnemyAnimeFrameRatio(obj) > 0.9f) EnemyKillerFindPlayer(obj);
    }
}

/* Attacks another enemy (EnemyKillerSearchEnemy has found it): walks up to it, and once it is within ATTACK_DIST uses what he holds. */
// PC 0x004a2830
static void EnemyKillerControlCAttack(sfObj *obj)
{
    EnemyKillerWork *ew;
    sfObj *tobj;
    float *pos;
    sgVec4 tpos;
    sgVec4 rot;
    float dt;
    float d;
    float rt;                               /* how far he turns in a second */

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    tobj = EnemyKillerTargetObj(obj);
    if (EnemyObjIsExistence(tobj)) EnemyObjGetTargetPos(tobj, tpos);
    else sgVectorCopy(tpos, pos);
    dt = EnemySecondPerFrame();
    rt = 0.0f;
    switch (EnemyObjSubStep(obj)) {
    case 0:                                 /* walks up to it */
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemySearchPathReset(ew->search);
        EnemyKillerHeadControlStart(obj);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:
        if (!EnemyObjIsExistence(tobj)) {
            EnemyKillerSetTargetObj(obj, 0);
            EnemyKillerHeadControlEnd(obj);
            EnemyObjSetStep(obj, KIL_STEP_WANDER);
            return;
        }
        sgVectorCopy(ew->target_pos, tpos);
        if (!search_path(obj, tpos)) {
            EnemyKillerSetTargetObj(obj, 0);
            EnemyKillerHeadControlEnd(obj);
            EnemyObjSetStep(obj, KIL_STEP_WANDER);
            break;
        }
        if (EnemyClCheckLastCollideMap(obj)) rt = RAD(360);
        else rt = RAD(90);
        if (EnemyAnimeFrameRatio(obj) > 0.8f && EnemyKillerCheckAttackRange(obj)) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
            switch (EnemyObjType(obj)) {
            case KIL_TYPE_PIPE:             /* no PIPE2: that is only in the last fight, which does not come here */
                if (sgMathRandF() < 0.5f) {
                    EnemyKillerAnimeSet(obj, EN_KIL_ANM_PIPEA);
                    ew->attack_kind = BAK_KILLER_PIPE;
                } else {
                    EnemyKillerAnimeSet(obj, EN_KIL_ANM_PIPEB);
                    ew->attack_kind = BAK_KILLER_PIPE_ST;
                }
                EnemySoundCallT(obj, SE_KILLER_VOICE2);
                EnemyObjSetSubStep(obj, 2);
                break;
            case KIL_TYPE_GUN:
            case KIL_TYPE_GUN2:
            case KIL_TYPE_GUN3:
                if (EnemyKillerBulletRest(obj, 0) >= EnemyKillerBulletRest(obj, 1)) {
                    if (EnemyKillerBulletRest(obj, 0) <= 0) {
                        EnemyKillerSetTargetObj(obj, 0);
                        EnemyKillerHeadControlEnd(obj);
                        EnemyObjSetStep(obj, KIL_STEP_ESCAPE);
                        return;
                    }
                    EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNR1);
                    EnemyKillerRightHandControlStart(obj);
                    ew->attack_hand = 0;
                } else {
                    EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL1);
                    EnemyKillerLeftHandControlStart(obj);
                    ew->attack_hand = 1;
                }
                EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
                EnemyKillerHeadControlStart(obj);
                EnemySoundCallT(obj, SE_KILLER_VOICE1);
                EnemyObjSetSubStep(obj, 6);
                break;
            case KIL_TYPE_CHAINSAW:         /* he stabs only if its target point is less than 60 cm below his own */
                d = EnemyObjTargetPos(tobj)[1] - 120.0f;
                if (d < EnemyObjTargetPos(obj)[1] && sgMathRandF() < 0.5f) {
                    EnemyKillerAnimeSet(obj, EN_KIL_ANM_CHA1);
                    EnemyKillerRightHandControlStart(obj);
                    ew->attack_kind = BAK_KILLER_CHAINSAW_STAB;
                    EnemyObjSetSubStep(obj, 3);
                } else {
                    EnemyKillerAnimeSet(obj, EN_KIL_ANM_CHB1);
                    EnemyKillerSoundCall(obj, SE_CHAINSAW_IDLE);
                    ew->attack_kind = BAK_KILLER_CHAINSAW_SHAKE;
                    EnemyObjSetSubStep(obj, 4);
                }
                EnemySoundCallT(obj, SE_KILLER_VOICE2);
                break;
            }
        }
        break;
    case 2:                                 /* the pipe */
        rt = RAD(45);
        if (ew->attack_kind && EnemyAnimeFrameRatio(obj) > 0.2f && !EnemyAnimeIsSynthesizing(obj)) {
            sfCldPart *pcp;
            sgSphere *psp;
            switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, 0)) {
            case 1:
                pcp = EnemyBattleAttackGetCld(obj, 0);
                sfCldPartSetParent(pcp, EnemyObjGetCharaBone(obj, KIL_BONE_WEAPON_R));
                psp = &sfCldPartLocalBody(pcp)->sphere;
                sgVectorClear(psp->center);
                psp->radius = 120.0f;       /* a ball of 60 cm around a point 60 cm along the pipe */
                psp->center[2] = 120.0f;
                /* fall through */
            case 2:
                EnemyBattleAttackUpdate(obj, 0);
                if (EnemyBattleAttackResult(obj, 0)) {
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_kind = BAK_NOTHING;
                }
                break;
            }
        }
        if (EnemyAnimeIsEndSoon(obj, 0.5f)) {
            EnemyBattleAttackEnd(obj, 0);
            if (EnemyObjIsExistence(tobj) && EnemyBattleEndurance(tobj) > 0.0f && EnemyKillerCheckAttackRange(obj)) {
                if (sgMathRandF() < 0.5f) {
                    EnemyKillerAnimeSet(obj, EN_KIL_ANM_PIPEA);
                    ew->attack_kind = BAK_KILLER_PIPE;
                } else {
                    EnemyKillerAnimeSet(obj, EN_KIL_ANM_PIPEB);
                    ew->attack_kind = BAK_KILLER_PIPE_ST;
                }
                EnemyObjSetSubStep(obj, 2);
            } else {
                EnemyKillerSetTargetObj(obj, 0);
                EnemyKillerHeadControlEnd(obj);
                EnemyObjSetStep(obj, KIL_STEP_WANDER);
            }
        }
        break;
    case 3:                                 /* the chain saw: stabs ... */
        rt = RAD(45);
        if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_CHA1) {
            if (EnemyAnimeIsEnd(obj)) EnemyKillerAnimeSet(obj, EN_KIL_ANM_CHA2);
            if (EnemyAnimeFrameRatio(obj) < 0.5f) break;
        }
        if (ew->attack_timer > 0.0f) {
            ew->attack_timer -= dt;
        } else {
            sgVec4 wpos;
            sgVec4 vec;
            sgVec4 wrot;
            switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, 0)) {
            case 1:
            case 2:
                EnemyObjGetCharaBonePosAndRot(obj, KIL_BONE_WEAPON_R, wpos, wrot);
                EnemyQuatToVectorZ(vec, wrot);
                sgVector3Scale(vec, vec, METER(0.7f));
                sgVector3Add(wpos, wpos, vec);
                EnemyBattleAttackChangePos(obj, 0, wpos, 30.0f);
                if (EnemyBattleAttackResult(obj, 0)) {      /* it has hit: again in half a second */
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_timer = 0.5f;
                }
                break;
            }
        }
        if (!EnemyObjIsExistence(tobj) || EnemyBattleEndurance(tobj) <= 0.0f ||
            EnemyMeasureTargetDistXZ(EnemyObjTargetPos(tobj), pos) > ATTACK_DIST) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_CHA3);
            EnemyKillerHandControlEnd(obj);
            EnemyObjSetSubStep(obj, 5);
        }
        break;
    case 4:                                 /* ... or swings it */
        rt = RAD(45);
        if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_CHB1) {
            if (EnemyAnimeIsEnd(obj)) {
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_CHB2);
                EnemyKillerSoundCall(obj, SE_CHAINSAW_ATTACK);
            }
            if (EnemyAnimeFrameRatio(obj) < 0.5f) break;
        }
        if (ew->attack_timer > 0.0f) {
            ew->attack_timer -= dt;
        } else {
            sgVec4 wpos;
            sgVec4 vec;
            sgVec4 wrot;
            switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, 0)) {
            case 1:
            case 2:
                EnemyObjGetCharaBonePosAndRot(obj, KIL_BONE_WEAPON_R, wpos, wrot);
                EnemyQuatToVectorZ(vec, wrot);
                sgVector3Scale(vec, vec, METER(0.7f));
                sgVector3Add(wpos, wpos, vec);
                EnemyBattleAttackChangePos(obj, 0, wpos, 30.0f);
                if (EnemyBattleAttackResult(obj, 0)) {
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_timer = 0.5f;
                }
                break;
            }
        }
        if (!EnemyObjIsExistence(tobj) || EnemyBattleEndurance(tobj) <= 0.0f ||
            EnemyMeasureTargetDistXZ(EnemyObjTargetPos(tobj), pos) > ATTACK_DIST) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_CHB3);
            EnemyKillerSoundStop(obj);
            EnemySoundCallTX(obj, SE_CHAINSAW_STOP);
            EnemyObjSetSubStep(obj, 5);
        }
        break;
    case 5:                                 /* lets the saw down */
        rt = RAD(45);
        if (EnemyAnimeIsEndSoon(obj, 0.5f)) {
            if (EnemyObjIsExistence(tobj) && EnemyBattleEndurance(tobj) > 0.0f) {
                EnemyObjSetSubStep(obj, 0);
            } else {
                EnemyKillerSetTargetObj(obj, 0);
                EnemyKillerHeadControlEnd(obj);
                EnemyObjSetStep(obj, KIL_STEP_WANDER);
            }
        }
        break;
    case 6:                                 /* shoots */
        rt = RAD(30);
        if (EnemyAnimeIsEnd(obj)) {
            if (ew->attack_hand == 0) EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNR3);
            else EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL3);
            EnemyKillerShoot(obj, ew->attack_hand, BAK_KILLER_SHOOT);
            ew->timer = 0.1f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case 7:                                 /* shoots on; with four bullets or fewer left he may stop after any shot */
        rt = RAD(5);
        if (EnemyBattleAttackResult(obj, 0) || (ew->timer -= dt) <= 0.0f) EnemyBattleAttackEnd(obj, 0);
        if (EnemyAnimeIsEnd(obj)) {
            sgVec4 vec;
            sgVector3Sub(vec, tpos, pos);
            vec[1] = 0.0f;
            d = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
            if (d < COS75 || EnemyClCheckHitOnlyWall(0, pos, tpos)) {
                EnemyKillerHandControlEnd(obj);
                if (ew->attack_hand == 0) EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNR4);
                else EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
                EnemyObjSetSubStep(obj, 8);
            } else if (EnemyKillerBulletRest(obj, ew->attack_hand) > sgMathRandI() % 5) {
                if (ew->attack_hand == 0) EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNR3);
                else EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL3);
                EnemyKillerShoot(obj, ew->attack_hand, BAK_KILLER_SHOOT);
                ew->timer = 0.1f;
            } else {
                EnemyKillerHandControlEnd(obj);
                if (ew->attack_hand == 0) EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNR4);
                else EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
                EnemyObjSetSubStep(obj, 9);
            }
        }
        break;
    case 8:                                 /* these two: lets the gun down. 8: and goes for the same enemy again ... */
    case 9:                                 /* ... 9: and gets away to load */
        rt = RAD(30);
        if (EnemyAnimeIsEndSoon(obj, 0.2f)) {
            EnemyBattleAttackEnd(obj, 0);
            if (EnemyObjSubStep(obj) == 8) {
                EnemyObjSetSubStep(obj, 0);
            } else {
                EnemyKillerSetTargetObj(obj, 0);
                EnemyKillerHeadControlEnd(obj);
                EnemyObjSetStep(obj, KIL_STEP_ESCAPE);
            }
        }
        break;
    }
    EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, rt * dt);
    EnemyObjSetCharaRot(obj, rot);
}

/* Walks to the player until he can shoot or strike. He begins to shoot only while he is on the screen himself; with two guns, within
   ATTACK_DIST, also off it. */
// PC 0x004a3310
static void EnemyKillerControlApproach(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 rot;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemySearchPathReset(ew->search);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:
        sgVectorCopy(ew->target_pos, EnemyGetPlayerEyePos(PLAYER));
        if (!search_path(obj, tpos)) {
            EnemyObjSetStep(obj, KIL_STEP_WANDER);
            break;
        }
        d = dt * RAD(90);
        if (EnemyClCheckLastCollideMap(obj)) d *= 4.0f;
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, d);
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyKillerCanUseGun(obj) && EnemyKillerCheckShootRange(obj) && !EnemyCheckCharaClip(obj)) {
            if (EnemyKillerCheckGun(obj)) EnemyObjSetStep(obj, KIL_STEP_RAPIDFIRE);
            else EnemyObjSetStep(obj, KIL_STEP_READY);
        } else if (EnemyKillerCheckAttackRange(obj)) {
            if (EnemyKillerCheckGun(obj)) EnemyObjSetStep(obj, KIL_STEP_RAPIDFIRE);
            else EnemyObjSetStep(obj, KIL_STEP_ATTACK);
        }
        break;
    }
}

/* Aims with one gun and waits for the moment to shoot. If the player is not before him or a wall is in between, he runs at him instead (DASH).
   It is always the left gun here: the types with a gun in the right hand too come here only from EVENT, where the left one is up already. */
// PC 0x004a3490
static void EnemyKillerControlReady(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *pos;
    float *ppos;
    sgVec4 rot;
    sgVec4 vec;
    float dt;
    float d;
    int f;
    int ca;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerEyePos(PLAYER);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        if (EnemyKillerCanFinish(obj)) {
            EnemyObjSetStep(obj, KIL_STEP_FINISH);
            break;
        }
        sgVector3Sub(vec, ppos, pos);
        vec[1] = 0.0f;
        d = EnemyCalcDirDiff(vec, rot);
        if (d < COS75 || EnemyClCheckHitOnlyWall(0, pos, ppos)) {
            EnemyObjSetStep(obj, KIL_STEP_DASH);
            break;
        }
        if (EnemyKillerBulletRest(obj, 0) >= EnemyKillerBulletRest(obj, 1)) {
            if (EnemyKillerBulletRest(obj, 0) <= 0) {
                EnemyObjSetStep(obj, KIL_STEP_ESCAPE);
                break;
            }
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNR1);
            EnemyKillerRightHandControlStart(obj);
            ew->attack_hand = 0;
        } else {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL1);
            EnemyKillerLeftHandControlStart(obj);
            ew->attack_hand = 1;
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyKillerHeadControlStart(obj);
        EnemyObjNextSubStep(obj);
        break;
    case 1:                                 /* raises the gun */
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, dt * RAD(30));
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyAnimeIsEnd(obj)) {
            if (ew->attack_hand == 0) EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNR2);
            else EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL2);
            if (EnemyManageStayTime() > 0.1f) EnemySoundCallFixTX(obj, SE_REVOLVER_READY);
            ew->timer = 5.0f;
            ew->attack_timer = 0.0f;
            ew->distance = 0.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case 2:                                 /* he shoots when the player aims at him or comes nearer for half a second; in the past home at once */
        ca = EnemyKillerCanAttack(obj);
        f = 0;
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, dt * RAD(5));
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyIsPlayerFighting(PLAYER, obj) == 1) {
            if (ca && (ew->super_armor_count > 0 || (ew->attack_timer += dt) > 0.5f)) f = 1;
        }
        if (ca && check_final_stage()) f = 1;
        d = EnemyPlayerDistanceXZ(obj, PLAYER);
        if (d < ew->distance) {
            if ((ew->attack_timer += dt) > 0.5f && ca) f = 1;
        }
        ew->distance = d;
        if (f) {
            EnemySoundCallFixT(obj, SE_KILLER_VOICE1);
            EnemyObjSetStep(obj, KIL_STEP_SHOOT);
            break;
        }
        sgVector3Sub(vec, ppos, pos);
        vec[1] = 0.0f;
        d = EnemyCalcDirDiff(vec, rot);
        if ((ew->timer -= dt) <= 0.0f || d < COS60 || EnemyClCheckHitOnlyWall(0, pos, ppos) || EnemyIsPlayerAvoiding(PLAYER)) {
            EnemyKillerHandControlEnd(obj);
            if (ew->attack_hand == 0) EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNR4);
            else EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
            EnemyObjNextSubStep(obj);
        }
        break;
    case 3:                                 /* lets the gun down again */
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, dt * RAD(30));
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyAnimeIsEndSoon(obj, 0.2f)) {
            if (EnemyKillerSearchEnemy(obj)) EnemyObjSetStep(obj, KIL_STEP_CATTACK);
            else EnemyObjSetStep(obj, KIL_STEP_DASH);
        }
        break;
    }
}

/* Shoots with one gun, again and again, as long as he has the player before him. With four of its ten bullets or fewer left he may stop after any
   shot; the weaker the player, the more likely he stops before that. */
// PC 0x004a38c0
static void EnemyKillerControlShoot(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *pos;
    float *ppos;
    sgVec4 vec;
    float dt;
    float d;
    int n;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerEyePos(PLAYER);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        if (ew->attack_hand == 0) EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNR3);
        else EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL3);
        EnemyKillerShoot(obj, ew->attack_hand, BAK_KILLER_SHOOT);
        ew->timer = 0.1f;
        EnemyObjNextSubStep(obj);
        break;
    case 1:
    case 2:                                 /* 2: this shot can no longer hurt */
        if (EnemyBattleAttackResult(obj, 0) || (ew->timer -= dt) <= 0.0f) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjSetSubStep(obj, 2);
        }
        if (EnemyAnimeIsEnd(obj)) {
            sgVector3Sub(vec, ppos, pos);
            vec[1] = 0.0f;
            d = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
            if (d < COS75) {
                EnemyKillerHandControlEnd(obj);
                if (ew->attack_hand == 0) EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNR4);
                else EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
                EnemyObjSetSubStep(obj, 4);
                break;
            }
            if (EnemyClCheckHitOnlyWall(0, pos, ppos)) {
                EnemyKillerHandControlEnd(obj);
                if (ew->attack_hand == 0) EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNR4);
                else EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
                EnemyObjSetSubStep(obj, 5);
                break;
            }
            /* n: he goes on while he has more bullets than that. In a narrow passage he can use them all. 999: he stops, the more likely the weaker
               the player is */
            if (EnemyKillerCheckNarrowPassage(obj)) n = 0;
            else n = sgMathRandI() % 5;
            if (EnemyObjSubStep(obj) == 2 && EnemyGetPlayerHPRate(PLAYER) < 100.0f * sgMathRandF() * sgMathRandF()) n = 999;
            if (EnemyKillerBulletRest(obj, ew->attack_hand) > n) {
                EnemyObjSetSubStep(obj, 0);
            } else {
                EnemyKillerHandControlEnd(obj);
                if (ew->attack_hand == 0) EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNR4);
                else EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL4);
                EnemyObjSetSubStep(obj, 3);
            }
        }
        break;
    case 3:                                 /* these three: lets the gun down. 3: he has had enough, 4: the player is no longer before him, */
    case 4:
    case 5:                                 /* 5: a wall is in between */
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, PLAYER, pos, dt * RAD(15));
        if (EnemyAnimeIsEndSoon(obj, 0.2f)) {
            EnemyBattleAttackEnd(obj, 0);
            if (EnemyKillerCanFinish(obj)) {
                EnemyObjSetStep(obj, KIL_STEP_FINISH);
                break;
            }
            switch (EnemyObjSubStep(obj)) {
            case 3:
                EnemyObjSetStep(obj, KIL_STEP_ESCAPE);
                break;
            case 4:
                EnemyObjSetStep(obj, KIL_STEP_INTERVAL);
                break;
            case 5:
                EnemyObjSetStep(obj, KIL_STEP_WANDER);
                break;
            }
        }
        break;
    }
}

/* Aims with both guns and shoots with one after the other, again and again. The weaker the player, the sooner he stops. */
// PC 0x004a0850
static void EnemyKillerControlRapidFire(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *pos;
    float *ppos;
    sgVec4 vec;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerEyePos(PLAYER);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        if (!EnemyKillerBulletRest(obj, 0) || !EnemyKillerBulletRest(obj, 1)) {
            EnemyObjSetStep(obj, KIL_STEP_ESCAPE);
            break;
        }
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNB1);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyKillerHeadControlStart(obj);
        EnemyKillerRightHandControlStart(obj);
        EnemyKillerLeftHandControlStart(obj);
        EnemyObjNextSubStep(obj);
        break;
    case 1:                                 /* raises them */
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, PLAYER, pos, dt * RAD(30));
        if (EnemyAnimeIsEnd(obj)) {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNB2);
            ew->timer = 10.0f;
            ew->attack_timer = 0.0f;
            ew->distance = 0.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case 2:                                 /* waits until the player aims at him or comes nearer for half a second, or hurts him */
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, PLAYER, pos, dt * RAD(5));
        if (EnemyIsPlayerFighting(PLAYER, obj) == 1) {
            if ((!EnemyBattleIsEnduranceFull(obj) || (ew->attack_timer += dt) > 0.5f) && EnemyKillerCanAttack(obj)) {
                EnemyObjNextSubStep(obj);
                break;
            }
        }
        d = EnemyPlayerDistanceXZ(obj, PLAYER);
        if (d < ew->distance) {
            if ((ew->attack_timer += dt) > 0.5f && EnemyKillerCanAttack(obj)) {
                EnemySoundCallFixT(obj, SE_KILLER_VOICE1);
                EnemyObjNextSubStep(obj);
                break;
            }
        }
        ew->distance = d;
        sgVector3Sub(vec, ppos, pos);
        vec[1] = 0.0f;
        d = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
        if (d < COS60 || (ew->timer -= dt) <= 0.0f || EnemyClCheckHitOnlyWall(0, pos, ppos)) {
            EnemyKillerHandControlEnd(obj);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNB4);
            EnemyObjSetSubStep(obj, 8);
        }
        break;
    case 3:                                 /* the right one */
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNB3);
        EnemyKillerShoot(obj, 0, BAK_KILLER_RAPIDFIRE);
        ew->timer = 0.1f;
        EnemyObjNextSubStep(obj);
        break;
    case 4:
        if (EnemyBattleAttackResult(obj, 0) || (ew->timer -= dt) <= 0.0f) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjNextSubStep(obj);
        }
        /* fall through */
    case 5:                                 /* the left one */
        if (EnemyAnimeNowFrame(obj) >= 7) {
            EnemyKillerShoot(obj, 1, BAK_KILLER_RAPIDFIRE);
            ew->timer = 0.1f;
            EnemyObjSetSubStep(obj, 6);
        }
        break;
    case 6:
        if (EnemyBattleAttackResult(obj, 0) || (ew->timer -= dt) <= 0.0f) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjNextSubStep(obj);
        }
        /* fall through */
    case 7:
        if (EnemyAnimeIsEnd(obj)) {
            if (EnemyKillerBulletRest(obj, 0) > 0 && EnemyKillerBulletRest(obj, 1) > 0) {
                sgVector3Sub(vec, ppos, pos);
                vec[1] = 0.0f;
                d = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
                if (d > COS75 && EnemyGetPlayerHPRate(PLAYER) > 100.0f * sgMathRandF() * sgMathRandF()) {
                    EnemyObjSetSubStep(obj, 3);
                    break;
                }
            }
            EnemyKillerHandControlEnd(obj);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNB4);
            EnemyObjSetSubStep(obj, 8);
        }
        break;
    case 8:                                 /* lets them down */
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, PLAYER, pos, dt * RAD(15));
        if (EnemyAnimeIsEnd(obj)) {
            if (EnemyKillerCanFinish(obj)) EnemyObjSetStep(obj, KIL_STEP_FINISH);
            else if (!EnemyKillerBulletRest(obj, 0) || !EnemyKillerBulletRest(obj, 1)) EnemyObjSetStep(obj, KIL_STEP_ESCAPE);
            else if (EnemyClCheckHitOnlyWall(0, pos, ppos)) EnemyObjSetStep(obj, KIL_STEP_WANDER);
            else EnemyObjSetStep(obj, KIL_STEP_INTERVAL);
        }
        break;
    }
}

/* Picks a place to hide at: in the same part of the scene, more than 5 m from the player, with a wall in between. If a hundred random ones do not
   fit, it takes the last. */
// PC 0x004a0d20
static void set_escape_point(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *ppos;
    sgVec4 tpos;
    EnemyMeasureResult mres;
    int i;
    int p;

    ew = EnemyObjWork(obj);
    ppos = EnemyGetPlayerEyePos(PLAYER);
    p = EnemyGetPartitionInScene(EnemyObjCharaCenterPos(obj));
    for (i = 0; i < 100; i++) {
        EnemyGetRandomPointInPassage(tpos, METER(0.4f));
        if (!EnemyMeasureFloor(&mres, tpos)) continue;
        tpos[1] = mres.pos[1] - METER(0.2f);
        if (EnemyGetPartitionInScene(tpos) == p && EnemyMeasureTargetDistXZ(ppos, tpos) > METER(5.0f) &&
            EnemyClCheckHitOnlyWall(0, ppos, tpos)) break;
    }
    sgVectorCopy(ew->target_pos, tpos);
}

/* Runs away to load his guns. He loads them only where the player cannot watch: off the screen, or more than 10 m from him. If the player stays close
   to him for a second, he turns on him (4). */
// PC 0x004a3c00
static void EnemyKillerControlEscape(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerEyePos(PLAYER);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        if (EnemyKillerCheckNarrowPassage(obj) && EnemyKillerCanUseWeapon(obj)) {
            EnemyObjSetStep(obj, KIL_STEP_APPROACH);
            return;
        }
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        EnemyKillerHeadControlEnd(obj);
        ew->timer = 0.0f;
        ew->attack_timer = 0.0f;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:
        set_escape_point(obj);
        EnemySearchPathReset(ew->search);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 2:
        ew->timer += dt;
        if (EnemyMeasureTargetDistXZ(ppos, ew->target_pos) < METER(3.0f) || !search_path(obj, tpos)) {
            EnemyObjPrevSubStep(obj);
            break;
        }
        if (EnemyMeasureTargetDistXZ(pos, ppos) < METER(2.0f)) {
            if ((ew->attack_timer += dt) >= 1.0f) {
                if (EnemyKillerCanUseWeapon(obj)) {
                    EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
                    EnemyObjSetSubStep(obj, 4);
                } else {
                    EnemyObjPrevSubStep(obj);
                }
            }
        } else {
            ew->attack_timer = 0.0f;
        }
        d = dt * RAD(90);
        if (EnemyClCheckLastCollideMap(obj)) d *= 4.0f;
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, d);
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyMeasureTargetDistXZ(pos, ew->target_pos) < METER(2.0f)) {
            if (EnemyCheckCharaClip(obj) || EnemyPlayerDistanceXZ(obj, PLAYER) > METER(10.0f)) {
                EnemyKillerReload(obj);
                if (ew->timer > 10.0f) EnemyKillerAnimeSet(obj, EN_KIL_ANM_BAS1);
                else EnemyKillerAnimeSet(obj, EN_KIL_ANM_BAS0);
                EnemyObjNextSubStep(obj);
            } else if (ew->timer > 10.0f) {
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_BAS1);
                EnemyObjNextSubStep(obj);
            } else {
                EnemyObjPrevSubStep(obj);
            }
        }
        break;
    case 3:                                 /* rests, as in RUN */
        if ((ew->timer -= dt * (1.0f + 5.0f * sgMathRandF())) <= 0.0f) EnemyObjSetStep(obj, KIL_STEP_WANDER);
        return;
    case 4:                                 /* turns to the player and attacks */
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, dt * RAD(360));
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyAnimeFrameRatio(obj) > 0.8f) {
            sgVector3Sub(vec, ppos, pos);
            vec[1] = 0.0f;
            d = EnemyCalcDirDiff(vec, rot);
            if (d >= COS60) {
                if (EnemyKillerCheckGun(obj)) EnemyObjSetStep(obj, KIL_STEP_RAPIDFIRE);
                else EnemyObjSetStep(obj, KIL_STEP_ATTACK);
            }
        }
        return;
    }
    if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_WALK && EnemyAnimeFrameRatio(obj) > 0.2f) EnemyKillerAnimeSet(obj, EN_KIL_ANM_RUN);
}

/* Runs at the player to strike. In a narrow passage he walks (APPROACH); with two guns he gets away instead. */
// PC 0x004a3fc0
static void EnemyKillerControlDash(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 rot;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        if (EnemyKillerCheckNarrowPassage(obj)) {
            EnemyObjSetStep(obj, KIL_STEP_APPROACH);
            return;
        }
        if (EnemyKillerCheckGun(obj)) {
            EnemyObjSetStep(obj, KIL_STEP_ESCAPE);
            return;
        }
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemySearchPathReset(ew->search);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:
        sgVectorCopy(ew->target_pos, EnemyGetPlayerEyePos(PLAYER));
        if (!search_path(obj, tpos)) {
            EnemyObjSetStep(obj, KIL_STEP_WANDER);
            break;
        }
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, dt * RAD(360));
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyAnimeFrameRatio(obj) > 0.8f && EnemyKillerCheckAttackRange(obj) && EnemyKillerCanAttack(obj)) {
            EnemyObjSetStep(obj, KIL_STEP_ATTACK);
        }
        break;
    }
    if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_WALK && EnemyAnimeFrameRatio(obj) > 0.2f) EnemyKillerAnimeSet(obj, EN_KIL_ANM_RUN);
}

/* Strikes at the player with the pipe or the chain saw. The pipe hurts once, the saw every half second as long as the player is within reach. */
// PC 0x004a4150
static void EnemyKillerControlAttack(sfObj *obj)
{
    EnemyKillerWork *ew;
    float dt;
    int fr;
    int sf;                                 /* the pipe hurts from this frame ... */
    int ef;                                 /* ... to this one */

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyKillerHeadControlStart(obj);
        EnemyKillerHandControlEnd(obj);
        switch (EnemyObjType(obj)) {
        default: ;                          /* MATCH: a label of its own. Nothing comes here */
        /* fall through */
        case KIL_TYPE_PIPE:
            if (sgMathRandF() < 0.5f && EnemyObjAnimeNum(obj) != EN_KIL_ANM_RUN) {
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_PIPEA);
                ew->attack_kind = BAK_KILLER_PIPE;
            } else {
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_PIPEB);
                ew->attack_kind = BAK_KILLER_PIPE_ST;
            }
            EnemySoundCallT(obj, SE_KILLER_VOICE2);
            EnemyObjNextSubStep(obj);
            break;
        case KIL_TYPE_CHAINSAW:
            if (sgMathRandF() < 0.5f) {
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_CHA1);
                EnemyKillerRightHandControlStart(obj);
                ew->attack_kind = BAK_KILLER_CHAINSAW_STAB;
                EnemyObjSetSubStep(obj, 2);
            } else {
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_CHB1);
                ew->attack_kind = BAK_KILLER_CHAINSAW_SHAKE;
                EnemyObjSetSubStep(obj, 3);
            }
            EnemySoundCallT(obj, SE_KILLER_VOICE2);
            EnemyKillerSoundCall(obj, SE_CHAINSAW_IDLE);
            ew->attack_timer = 0.0f;
            break;
        }
        break;
    case 1:                                 /* the pipe */
        if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_PIPEA) {
            sf = 30;
            ef = 50;
        } else {
            sf = 78;
            ef = 102;
        }
        fr = EnemyAnimeNowFrame(obj);
        if (ew->attack_kind && fr >= sf && !EnemyAnimeIsSynthesizing(obj)) {
            sfCldPart *pcp;
            sgSphere *psp;
            switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, 0)) {
            case 1:
                pcp = EnemyBattleAttackGetCld(obj, 0);
                sfCldPartSetParent(pcp, EnemyObjGetCharaBone(obj, KIL_BONE_WEAPON_R));
                psp = &sfCldPartLocalBody(pcp)->sphere;
                sgVectorClear(psp->center);
                psp->radius = 120.0f;
                psp->center[2] = 120.0f;
                /* fall through */
            case 2:
                EnemyBattleAttackUpdate(obj, 0);
                if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_kind = BAK_NOTHING;
                }
                break;
            }
        }
        if (fr >= ef && ew->attack_kind) {
            EnemyBattleAttackEnd(obj, 0);
            ew->attack_kind = BAK_NOTHING;
        }
        if (EnemyAnimeIsEndSoon(obj, 0.5f)) {
            EnemyBattleAttackEnd(obj, 0);
            if (EnemyKillerCanFinish(obj)) {
                EnemyObjSetStep(obj, KIL_STEP_FINISH);
            } else if (ew->attack_kind) {   /* never reached: attack_kind is always 0 by now, for ef lies before this moment */
                sgVec4 vec;
                float d;
                ew->attack_kind = BAK_NOTHING;
                sgVector3Sub(vec, EnemyGetPlayerEyePos(PLAYER), EnemyObjCharaCenterPos(obj));
                vec[1] = 0.0f;
                d = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
                if (d < COS60) EnemyObjSetStep(obj, KIL_STEP_APPROACH);
                else EnemyObjSetStep(obj, KIL_STEP_READY);
            } else {
                EnemyObjSetStep(obj, KIL_STEP_READY);
            }
        }
        break;
    case 2:                                 /* the chain saw: stabs ... */
        if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_CHA1) {
            if (EnemyAnimeIsEnd(obj)) {
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_CHA2);
                EnemyKillerSoundCall(obj, SE_CHAINSAW_ATTACK);
            }
            if (EnemyAnimeFrameRatio(obj) < 0.5f) break;
        }
        if (ew->attack_timer > 0.0f) {
            ew->attack_timer -= dt;
        } else {
            sgVec4 wpos;
            sgVec4 vec;
            sgVec4 wrot;
            switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, 0)) {
            case 1:
            case 2:
                EnemyObjGetCharaBonePosAndRot(obj, KIL_BONE_WEAPON_R, wpos, wrot);
                EnemyQuatToVectorZ(vec, wrot);
                sgVector3Scale(vec, vec, METER(0.7f));
                sgVector3Add(wpos, wpos, vec);
                EnemyBattleAttackChangePos(obj, 0, wpos, 30.0f);
                if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_timer = 0.5f;
                }
                break;
            }
        }
        if (EnemyPlayerDistanceXZ(obj, PLAYER) > ATTACK_DIST) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_CHA3);
            EnemyKillerHandControlEnd(obj);
            EnemyKillerSoundStop(obj);
            EnemySoundCallTX(obj, SE_CHAINSAW_STOP);
            EnemyObjSetSubStep(obj, 4);
        }
        break;
    case 3:                                 /* ... or swings it */
        if (EnemyObjAnimeNum(obj) == EN_KIL_ANM_CHB1) {
            if (EnemyAnimeIsEnd(obj)) EnemyKillerAnimeSet(obj, EN_KIL_ANM_CHB2);
            if (EnemyAnimeFrameRatio(obj) < 0.5f) break;
            EnemyKillerSoundCall(obj, SE_CHAINSAW_ATTACK);
        }
        if (ew->attack_timer > 0.0f) {
            ew->attack_timer -= dt;
        } else {
            sgVec4 wpos;
            sgVec4 vec;
            sgVec4 wrot;
            switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, 0)) {
            case 1:
            case 2:
                EnemyObjGetCharaBonePosAndRot(obj, KIL_BONE_WEAPON_R, wpos, wrot);
                EnemyQuatToVectorZ(vec, wrot);
                sgVector3Scale(vec, vec, METER(0.7f));
                sgVector3Add(wpos, wpos, vec);
                EnemyBattleAttackChangePos(obj, 0, wpos, 30.0f);
                if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_timer = 0.5f;
                }
                break;
            }
        }
        if (EnemyPlayerDistanceXZ(obj, PLAYER) > ATTACK_DIST) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_CHB3);
            EnemyKillerSoundStop(obj);
            EnemySoundCallTX(obj, SE_CHAINSAW_STOP);
            EnemyObjSetSubStep(obj, 4);
        }
        break;
    case 4:                                 /* lets the saw down */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, KIL_STEP_READY);
        break;
    }
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, PLAYER, EnemyObjCharaPos(obj), dt * RAD(45));
}

/* Runs on, the way he looks, until the player is three meters away or for three seconds; then turns to him again. */
// PC 0x004a0e00
static void EnemyKillerControlInterval(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 rot;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_RUN);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemySearchPathReset(ew->search);
        ew->timer = 0.0f;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:
        EnemyClSetTargetEvadeWall(tpos, pos, rot, METER(2.0f));
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, dt * RAD(90));
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyPlayerDistance(obj, PLAYER) > METER(3.0f) || (ew->timer += dt) > 3.0f) {
            if (EnemyAnimeFrameRatio(obj) > 0.9f) {
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
                EnemyObjNextSubStep(obj);
            }
        }
        break;
    case 2:
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, EnemyGetPlayerEyePos(PLAYER), dt * RAD(360));
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyAnimeFrameRatio(obj) > 0.8f) {
            if (EnemyKillerCheckGun(obj)) EnemyObjSetStep(obj, KIL_STEP_RAPIDFIRE);
            else EnemyObjSetStep(obj, KIL_STEP_READY);
        }
        break;
    }
}

/* Jumps back 2 m, then aims again. If the player is behind him he runs away instead. Only EnemyKillerRevival sends him here, and only with two loaded
   guns: so the way to READY is never taken. */
// PC 0x004a0fa0
static void EnemyKillerControlBackStep(sfObj *obj)
{
    float *pos;
    float *ppos;
    sgVec4 vec;
    float d;

    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        pos = EnemyObjCharaCenterPos(obj);
        ppos = EnemyGetPlayerEyePos(PLAYER);
        sgVector3Sub(vec, ppos, pos);
        vec[1] = 0.0f;
        d = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
        if (d < 0.0f) {
            EnemyObjSetStep(obj, KIL_STEP_ESCAPE);
            break;
        }
        EnemyKillerHeadControlStart(obj);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_BACK);
        EnemyObjNextSubStep(obj);
        break;
    case 1:
        if (EnemyAnimeIsEndSoon(obj, 0.2f)) {
            if (EnemyKillerCheckGun(obj)) EnemyObjSetStep(obj, KIL_STEP_RAPIDFIRE);
            else EnemyObjSetStep(obj, KIL_STEP_READY);
        }
        break;
    }
}

/* A hit has stopped him (EnemyEDKillerDamage): he staggers, or falls if his endurance is used up.
   The damage is taken a second time here, and in full: EnemyEDKillerDamage has taken it already in this same frame, from guns only half of it.
   Whether that was meant is not known; the last fight takes it once. */
// PC 0x004a47a0
static void EnemyKillerControlDamage(sfObj *obj)
{
    EnemyKillerWork *ew;
    EnemyBattleDamage bd;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyKillerHandControlEndForce(obj);
        EnemyKillerHeadControlEnd(obj);
        EnemyKillerSetTargetObj(obj, 0);
        EnemyBattleAttackEndAll(obj);
        EnemyKillerSoundStop(obj);
        EnemyBattleDamageSynthesize(&bd, obj);
        EnemyBattleReduceHP(obj, bd.damage);
        if (EnemyBattleHP(obj) <= 0.0f && EnemyBattleDamageStrength(bd.type) == 1) {
            ew->subwork.falling_direction = 0;
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_XXG);       /* staggers and falls in one */
            EnemyObjSetSubStep(obj, DAMAGE_FALL);
            break;
        }
        EnemyKillerSetDamageMotion(obj, &bd);
        ew->super_armor_count = 0;
        if (EnemyBattleEndurance(obj) <= 0.0f) EnemyObjSetSubStep(obj, DAMAGE_BEFORE_FALL);
        else EnemyObjNextSubStep(obj);
        break;
    case DAMAGE_STAGGER:
        if (EnemyAnimeFrameRatio(obj) >= 0.8f) EnemyKillerRevival(obj);
        break;
    case DAMAGE_BEFORE_FALL:
        if (EnemyAnimeFrameRatio(obj) >= 0.5f) {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_XXU + ew->subwork.falling_direction);
            EnemyObjNextSubStep(obj);
        }
        break;
    case DAMAGE_FALL:
        if (EnemyAnimeIsEnd(obj)) EnemyObjSetStep(obj, KIL_STEP_DOWN);
        break;
    }
}

/* He lies on the ground, for 5 to 10 seconds, or without health for 30 to 60. If the player is just attacking anybody when the time is over, he does
   not get up yet but struggles, which gives him 10 health each time.
   BUG (original): in DOWN_STRUGGLE he may lie down again, but the sub step stays, and it waits for the end of the animation. The one for lying on his
   back (DNTU) repeats and never ends: then he does not get up any more, until a hit takes the last of his health or the player comes back into the
   scene. On his face (DNTD) it ends, and he goes on. */
// PC 0x004a4930
static void EnemyKillerControlDown(sfObj *obj)
{
    EnemyKillerWork *ew;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        EnemyKillerHandControlEndForce(obj);
        EnemyKillerHeadControlEnd(obj);
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        EnemyKillerSetLieHit(obj);
        if (EnemyBattleEndurance(obj) > 0.0f) ew->timer = sgMathRandF();        /* never: he only falls when it is used up */
        else if (EnemyBattleHP(obj) > 0.0f) ew->timer = 5.0f * (1.0f + sgMathRandF());
        else ew->timer = 30.0f * (1.0f + sgMathRandF());
        EnemyObjNextSubStep(obj);
        break;
    case DOWN_LIE:
        if ((ew->timer -= dt) <= 0.0f) {
            if (!EnemyIsPlayerAttacking(PLAYER, obj)) {
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_UPU + ew->subwork.falling_direction);
                EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
                EnemyObjSetSubStep(obj, DOWN_GET_UP);
            } else {
                EnemyBattleAddHP(obj, 10.0f);
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_ROTU + ew->subwork.falling_direction);
                EnemyObjSetSubStep(obj, DOWN_STRUGGLE);
            }
        }
        if (EnemyAnimeIsEnd(obj)) EnemyKillerAnimeSet(obj, EN_KIL_ANM_DNTU + ew->subwork.falling_direction);
        break;
    case DOWN_STRUGGLE:
        if (EnemyAnimeIsEnd(obj)) {
            if (!EnemyIsPlayerAttacking(PLAYER, obj)) {
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_UPU + ew->subwork.falling_direction);
                EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
                EnemyObjSetSubStep(obj, DOWN_GET_UP);
            } else if (sgMathRandF() < 0.5f) {
                EnemyBattleAddHP(obj, 10.0f);
                EnemyAnimeSetFrame(obj, 0);
            } else {
                ew->timer = 1.0f + 2.0f * sgMathRandF();        /* DOWN_LIE would ask for it, but see above */
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_DNTU + ew->subwork.falling_direction);
            }
        }
        break;
    case DOWN_GET_UP:
        if (EnemyAnimeIsEndSoon(obj, 0.5f)) {
            EnemyBattleAddHP(obj, 10.0f);
            EnemyObjSetCenterHeight(obj, METER(0.5f));
            EnemyObjSetTargetHeight(obj, METER(1.5f));
            EnemyKillerRevival(obj);
        }
        break;
    case DOWN_DIE:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
            EnemyObjNextSubStep(obj);
        }
        break;
    case DOWN_DEAD:
        if (EnemyBattleHPRate(obj) >= 100.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_ROTU + ew->subwork.falling_direction);
            EnemyObjNextSubStep(obj);
        }
        break;
    case DOWN_WAKE:                         /* struggles, then gets up */
        if (EnemyAnimeIsEnd(obj)) {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_UPU + ew->subwork.falling_direction);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            EnemyObjSetSubStep(obj, DOWN_GET_UP);
        }
        break;
    }
}

/* The player is dead: he walks up to him and shoots without end. */
// PC 0x004a10a0
static void EnemyKillerControlFinish(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 rot;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemySearchPathReset(ew->search);
        EnemyKillerHeadControlStart(obj);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_WALK);
        EnemySoundCallFixT(obj, SE_KILLER_VOICE1);
        ew->timer = 2.0f;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case 1:
    case 2:
        sgVectorCopy(ew->target_pos, EnemyGetPlayerEyePos(PLAYER));
        if (search_path(obj, tpos)) {
            d = dt * RAD(90);
            if (EnemyClCheckLastCollideMap(obj)) d *= 4.0f;
            EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, d);
            EnemyObjSetCharaRot(obj, rot);
            if (EnemyAnimeIsOver(obj)) EnemyObjSetSubStep(obj, 2);
            if (EnemyObjSubStep(obj) == 2 && EnemyKillerCheckShootRange(obj)) {
                if (EnemyKillerCheckGun(obj)) {
                    EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNB1);
                    EnemyKillerRightHandControlStart(obj);
                    EnemyKillerLeftHandControlStart(obj);
                    EnemyObjSetSubStep(obj, 4);
                } else {
                    EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL1);
                    EnemyKillerLeftHandControlStart(obj);
                    ew->attack_hand = 1;
                    EnemyObjSetSubStep(obj, 3);
                }
            }
        }
        break;
    case 3:                                 /* shoots with one gun */
        if (EnemyAnimeIsEnd(obj)) {
            EnemyKillerReload(obj);
            EnemyBattleAttackEnd(obj, 0);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL3);
            EnemyKillerShoot(obj, 1, BAK_KILLER_SHOOT);
        }
        break;
    case 4:                                 /* these two: with both, 4 the right one, 5 the left */
        if (EnemyAnimeIsEnd(obj)) {
            EnemyKillerReload(obj);
            EnemyBattleAttackEnd(obj, 0);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNB3);
            EnemyKillerShoot(obj, 0, BAK_KILLER_RAPIDFIRE);
            EnemyObjNextSubStep(obj);
        }
        break;
    case 5:
        if (EnemyAnimeNowFrame(obj) >= 7) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyKillerShoot(obj, 1, BAK_KILLER_RAPIDFIRE);
            EnemyObjPrevSubStep(obj);
        }
        break;
    }
    /* BUG (original): the turn is undone at once, for rot is still the old one. His arms still follow the player, so it is hardly noticed */
    if (EnemyObjSubStep(obj) >= 3) {
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, PLAYER, pos, dt * RAD(15));
        EnemyObjSetCharaRot(obj, rot);
    }
    if ((ew->timer -= dt) <= 0.0f) {
        EnemySoundCallFixT(obj, sgMathRandF() < 0.5f ? SE_KILLER_VOICE1 : SE_KILLER_VOICE2);
        ew->timer = 2.0f + sgMathRandF();
    }
}

/* Stands in one place and shoots at the player with both guns while he is within 10 m and no wall is in between. Nothing hurts him here
   (EnemyKillerSetEventDamageCheck). */
// PC 0x004a1380
static void EnemyKillerControlCM(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *pos;
    float *ppos;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjTargetPos(obj);
    ppos = EnemyGetPlayerEyePos(PLAYER);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_NT);
        EnemyKillerHeadControlStart(obj);
        EnemyObjNextSubStep(obj);
        break;
    case 1:
        if (EnemyMeasureTargetDistXZ(ppos, pos) < METER(10.0f) && !EnemyClCheckHitEyeOnlyWall(0, pos, ppos)) {
            EnemySoundCallFixT(obj, SE_KILLER_VOICE2);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNB1);
            EnemyKillerLeftHandControlStart(obj);
            EnemyKillerRightHandControlStart(obj);
            EnemyObjNextSubStep(obj);
        }
        break;
    case 2:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNB2);
            EnemySoundCallFixTX(obj, SE_REVOLVER_READY);
            if (EnemyNowScene() == 11) ew->attack_timer = 1.0f + sgMathRandF();
            else ew->attack_timer = 0.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case 3:                                 /* aims; if the player jumps aside or back, two to three seconds longer */
        if ((ew->attack_timer -= dt) <= 0.0f && EnemyKillerCanAttack(obj)) {
            ew->attack_count = 0;
            EnemyObjNextSubStep(obj);
        } else if (EnemyClCheckHitEyeOnlyWall(0, pos, ppos) || EnemyMeasureTargetDistXZ(ppos, pos) > METER(10.0f)) {
            EnemyObjSetSubStep(obj, 9);
        } else if (EnemyIsPlayerAvoiding(PLAYER)) {
            ew->attack_timer = 2.0f + sgMathRandF();
        }
        break;
    case 4:                                 /* shoots, as in RAPIDFIRE */
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNB3);
        EnemyKillerShoot(obj, 0, BAK_KILLER_RAPIDFIRE);
        ew->timer = 0.1f;
        EnemyObjNextSubStep(obj);
        break;
    case 5:
        if (EnemyBattleAttackResult(obj, 0) || (ew->timer -= dt) <= 0.0f) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjNextSubStep(obj);
        }
        /* fall through */
    case 6:
        if (EnemyAnimeNowFrame(obj) >= 7) {
            EnemyKillerShoot(obj, 1, BAK_KILLER_RAPIDFIRE);
            ew->timer = 0.1f;
            EnemyObjSetSubStep(obj, 7);
        }
        break;
    case 7:
        if (EnemyBattleAttackResult(obj, 0) || (ew->timer -= dt) <= 0.0f) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjNextSubStep(obj);
        }
        /* fall through */
    case 8:
        if (EnemyAnimeIsEnd(obj)) {
            if (EnemyKillerCanFinish(obj)) {
                EnemySoundCallFixT(obj, SE_KILLER_VOICE2);
                ew->timer = 2.0f;
                EnemyObjSetSubStep(obj, 11);
            } else if (EnemyClCheckHitEyeOnlyWall(0, pos, ppos)) {
                EnemyObjSetSubStep(obj, 9);
            } else if (++ew->attack_count < rand_int(4) + 2) {      /* two to five times, then he aims again */
                EnemyObjSetSubStep(obj, 4);
            } else {
                EnemySoundCallFixT(obj, SE_KILLER_VOICE1);
                EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
                EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNB2);
                EnemyKillerReload(obj);
                ew->attack_timer = 2.0f + sgMathRandF();
                EnemyObjSetSubStep(obj, 3);
            }
        }
        break;
    case 9:                                 /* lets his guns down */
        EnemyKillerHandControlEnd(obj);
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNB4);
        EnemyObjNextSubStep(obj);
        break;
    case 10:
        if (EnemyAnimeIsEnd(obj)) EnemyObjSetSubStep(obj, 0);
        break;
    case 11:                                /* the player is dead: after two seconds he shoots on */
        if ((ew->timer -= dt) <= 0.0f) {
            EnemyObjSetStep(obj, KIL_STEP_FINISH);
            EnemyObjSetSubStep(obj, 4);
        }
        break;
    }
}

/* the sound of the door he comes through; type 0: opens, 1: closes. The two below are for a door that has none */
static int door_sound(int type)
{
    int se_no = EnemyGetPlayerAppearDoorSound(type);

    if (!se_no) {
        switch (type) {
        case 0:
            se_no = SE_STEEL_DOOR_OPEN;
            break;
        case 1:
            se_no = SE_STEEL_DOOR_CLOSE;
            break;
        }
    }
    return se_no;
}

/* Waits outside, and comes in by the player's door (in scene 14 always by door 17) once the player is more than 5 m from it and it is not on the
   screen.
   He does not come before Henry has the torch; if Henry takes it in this scene, he waits five seconds more. */
// PC 0x004a17f0
static void EnemyKillerControlWait(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *ppos;
    float d;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    ppos = EnemyGetPlayerPos(PLAYER);
    switch (EnemyObjSubStep(obj)) {
    case 0:
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
        ew->target_pos[3] = EnemyGetPlayerAppearDoorPosAndRot(ew->target_pos);
        if (EVENT_FLAG_CHECK(EVENT_TORCH_TAKEN)) EnemyObjSetSubStep(obj, 3);
        else EnemyObjNextSubStep(obj);
        break;
    case 1:
        if (EVENT_FLAG_CHECK(EVENT_TORCH_TAKEN)) {
            ew->timer = 5.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case 2:
        if ((ew->timer -= dt) <= 0.0f) EnemyObjNextSubStep(obj);
        break;
    case 3:                                 /* the door opens; he is put there, but is not seen for another second (HIDDEN until
                                                   APPROACH) */
        d = EnemyMeasureTargetDistXZ(ppos, ew->target_pos);
        if (d > METER(5.0f) && EnemyCheckCharaClipPos(obj, ew->target_pos)) {
            sgVec4 rot;
            EnemyControlEntry(obj);
            EnemyObjSetCharaPos(obj, ew->target_pos);
            sgQuatFromAxisAngle(rot, sg_vector_unit_y, ew->target_pos[3]);
            EnemyObjSetCharaRot(obj, rot);
            EnemyClResetPos(obj);
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
            EnemySoundCallTX(obj, door_sound(0));
            ew->timer = 1.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case 4:
        if ((ew->timer -= dt) <= 0.0f) {
            EnemySoundCallDelayT(obj, door_sound(1), 1.0f);
            EnemyObjSetStep(obj, KIL_STEP_APPROACH);
        }
        break;
    }
}

/* Begins in READY, his left gun already up (subway scene 23, and scene 33 of the water prison when Henry meets him there for the first time). */
// PC 0x004a19d0
static void EnemyKillerControlEvent(sfObj *obj)
{
    EnemyKillerWork *ew;

    ew = EnemyObjWork(obj);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
    EnemyKillerHeadControlStart(obj);
    EnemyKillerLeftHandControlStart(obj);
    ew->attack_hand = 1;
    EnemyKillerAnimeSet(obj, EN_KIL_ANM_GUNL1);
    EnemyAnimeSetFrame(obj, -1);
    EnemyObjSetStep(obj, KIL_STEP_READY);
    EnemyObjSetSubStep(obj, 1);
}

static void EnemyKillerControlTest(sfObj *obj) {}

/* Starts a sound of the chain saw in place of the one before. If it is the same, that goes on. */
// PC 0x004a1a30
static void EnemyKillerSoundCall(sfObj *obj, int sound_no)
{
    EnemyKillerWork *ew;

    ew = EnemyObjWork(obj);
    if (ew->sound_slot >= 0) {
        if (ew->sound_no == sound_no) return;
        EnemySoundStop(ew->sound_no, ew->sound_slot);
    }
    ew->sound_slot = EnemySoundCallT(obj, sound_no);
    ew->sound_no = sound_no;
}

// PC 0x004a1a80
static void EnemyKillerSoundStop(sfObj *obj)
{
    EnemyKillerWork *ew;

    ew = EnemyObjWork(obj);
    if (ew->sound_slot >= 0) EnemySoundStop(ew->sound_no, ew->sound_slot);
    ew->sound_slot = -1;
    ew->sound_no = 0;
}

/* If he sees the player within 10 m, or the player is within 3 m of him, he goes to him in the next frame. */
// PC 0x004a1ac0
static void EnemyKillerFindPlayer(sfObj *obj)
{
    EnemyKillerWork *ew;
    EnemySenseData *es;

    ew = EnemyObjWork(obj);
    es = ew->player_check;
    es->pos = EnemyObjCharaCenterPos(obj);
    es->rot = EnemyObjCharaRot(obj);
    es->dist_limit = METER(10.0f);
    es->dist_limit2 = METER(3.0f);
    es->angle_limit = RAD(60);
    es->check_height = METER(0.5f);
    es->type = EN_SENSE_TYPE_SIGHT_OF_PLAYER;
    es->player = PLAYER;
    EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, KIL_STEP_APPROACH);
}

/* Registers what a hit will do to him in this frame. While he falls, gets up or lies as if dead it only makes a sound. In the steps that are not
   named here, CM and FINISH above all, it does nothing: he cannot be hurt then. */
// PC 0x004a4c10
static void EnemyKillerSetEventDamageCheck(sfObj *obj)
{
    EnemyObjWork(obj);
    switch (EnemyObjStep(obj)) {
    case KIL_STEP_INIT:
    case KIL_STEP_WANDER:
    case KIL_STEP_RUN:
    case KIL_STEP_CATTACK:
    case KIL_STEP_APPROACH:
    case KIL_STEP_READY:
    case KIL_STEP_SHOOT:
    case KIL_STEP_RAPIDFIRE:
    case KIL_STEP_ESCAPE:
    case KIL_STEP_DASH:
    case KIL_STEP_ATTACK:
    case KIL_STEP_INTERVAL:
    case KIL_STEP_BACKSTEP:
        EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDKillerDamage, obj);
        break;
    case KIL_STEP_DAMAGE:
        if (EnemyObjSubStep(obj) < DAMAGE_BEFORE_FALL) EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDKillerDamage, obj);
        else EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDBattleDamageRefrect, obj);
        break;
    case KIL_STEP_DOWN:
        if (EnemyObjSubStep(obj) < DOWN_GET_UP || EnemyObjSubStep(obj) == DOWN_WAKE) {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDKillerAdditionalDamageDown, obj);
        } else {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDBattleDamageRefrect, obj);
        }
        break;
    }
}

// PC 0x004a1b20
static int EnemyKillerCheckNarrowPassage(sfObj *obj) { return EnemyClCheckNarrowPassage(EnemyObjTargetPos(obj), METER(1.2f)); }

/* Returns 1 if his target, or without one the player, is within ATTACK_DIST and before him, with no wall in between. */
// PC 0x004a1b40
static int EnemyKillerCheckAttackRange(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *pos;
    float *ppos;
    sgVec4 vec;
    float d;
    sfObj *tobj;

    ew = EnemyObjWork(obj);
    pos = EnemyObjTargetPos(obj);
    tobj = EnemyKillerTargetObj(obj);
    if (EnemyObjIsExistence(tobj)) ppos = EnemyObjTargetPos(tobj);
    else ppos = EnemyGetPlayerEyePos(PLAYER);
    sgVector3Sub(vec, ppos, pos);
    d = sgVector3NormalizeLen(vec, vec);
    if (d > ATTACK_DIST) return 0;
    vec[1] = 0.0f;
    if (EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj)) < COS45) return 0;
    return !EnemyClCheckHitOnlyWall(0, pos, ppos);
}

/* Looks for another enemy to attack. Returns 1 if there is one; it is his target now. Of all bodies within 5 m, Henry's and Eileen's too, only the
   nearest counts. Ghosts, and what lies on the ground, he leaves alone. */
// PC 0x004a1c20
static int EnemyKillerSearchEnemy(sfObj *obj)
{
    EnemyClHitResult *cres;
    float *pos;
    int r;
    sfCldObject *cld;
    sfObj *tobj;
    EnemyCondition cond;

    r = 0;
    pos = EnemyObjCharaPos(obj);
    cres = EnemyClHitResultTmpNew();
    if (EnemyClCheckHitSphereOnlyChara(cres, pos, METER(5.0f), obj)) {
        cld = EnemyClHitResultObject(cres);
        tobj = EnemyClGetControlObj(cld);
        if (EnemyObjIsExistence(tobj) && EnemyBattleEndurance(tobj) > 0.0f && !EnemyIsGhost(EnemyObjKind(tobj))) {
            cond = EnemyObjCondition(tobj);
            if (cond != ENEMY_CONDITION_DYING && cond != ENEMY_CONDITION_DEAD) {
                EnemyObjWork(obj);
                EnemyKillerSetTargetObj(obj, tobj);
                r = 1;
            }
        }
    }
    EnemyClHitResultTmpDelete(cres);
    return r;
}

/* By 4 to 6 a second, depending on the game's level: his endurance comes back except while he is hurt or on the ground, his health only while he
   rests (BAS0, BAS1) with full endurance, or lies as if dead (DOWN_DEAD). */
// PC 0x004a1cd0
static void EnemyKillerRecover(sfObj *obj)
{
    float heal;
    float dt;
    EnemyCondition cond;

    EnemyObjWork(obj);
    cond = EnemyObjCondition(obj);
    if (cond == ENEMY_CONDITION_DAMAGE || cond == ENEMY_CONDITION_DYING) return;
    dt = EnemySecondPerFrame();
    heal = dt * EnemyParameterAutoRecover(ENEMY_KIND_KILLER, 0);
    if (cond != ENEMY_CONDITION_DEAD) {
        if (EnemyBattleIsEnduranceFull(obj) && (EnemyObjAnimeNum(obj) == EN_KIL_ANM_BAS0 || EnemyObjAnimeNum(obj) == EN_KIL_ANM_BAS1)) {
            EnemyBattleAddHP(obj, heal);
        } else {
            EnemyBattleAddEndurance(obj, heal);
        }
    } else {
        EnemyBattleAddHP(obj, heal);
    }
}

/* On his feet again: decides what comes next.
   BUG (original): with a pipe or the chain saw in the right hand there never is a bullet in it, so the first test always sends him away
   (ESCAPE). What stands below it works only for the Walter with two guns, though it thinks of the others too. */
// PC 0x004a1d80
static void EnemyKillerRevival(sfObj *obj)
{
    EnemyKillerWork *ew;
    float *pos;
    float *ppos;
    sgVec4 vec;
    float d;
    int nextstep;

    ew = EnemyObjWork(obj);
    EnemyKillerSetHit(obj);
    if (!EnemyKillerBulletRest(obj, 0) || !EnemyKillerBulletRest(obj, 1)) {
        EnemyObjSetStep(obj, KIL_STEP_ESCAPE);
        return;
    }
    pos = EnemyObjTargetPos(obj);
    ppos = EnemyGetPlayerEyePos(PLAYER);
    sgVector3Sub(vec, ppos, pos);
    d = sgVector3NormalizeLen(vec, vec);
    vec[1] = 0.0f;
    if (EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj)) < 0.0f) {
        nextstep = KIL_STEP_INTERVAL;
    } else if (EnemyIsPlayerWeaponGun(PLAYER)) {
        if (EnemyKillerCheckGun(obj)) nextstep = KIL_STEP_RAPIDFIRE;
        else nextstep = KIL_STEP_READY;     /* never reached */
    } else if (d < METER(2.0f)) {
        nextstep = KIL_STEP_BACKSTEP;
    } else {
        nextstep = KIL_STEP_DASH;
    }
    EnemyObjSetStep(obj, nextstep);
}

/* A hit while he is on his feet. A weak one does not stop him, unless it is the pickaxe's, the second or third in a row (super_armor_endurance),
   or his endurance is used up. A stab with the cutter or the broken bottle stops him only from behind. Guns do half their damage.

   BUG (original): the test for the silver bullet compares a type with a BattleAttackKind and is never true: its type is BDT_GUN. It was meant to
   take all his endurance at once, 200 to 380 by the level, and so to throw him to the ground (about half his health). As it is, it counts as an
   ordinary shot; and because battle_weapon_table.c gives it 10 damage where an ordinary bullet of the pistol has 19, it hurts him about half as
   much as that. */
// PC 0x004a1eb0
static void EnemyEDKillerDamage(void *obj)
{
    EnemyKillerWork *ew;
    EnemyBattleDamage bd;
    int d;                                  /* 1: it stops him */
    sgVec4 dir;
    sgVec4 rrot;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    if (bd.type == BDT_CHAINSAW) {
        ew->super_armor_count = 0;
    } else if (bd.type == BAK_PLAYER_SILVER_BULLET) {   /* never true, see above */
        ew->super_armor_count = 10;
        bd.damage = EnemyBattleMaxEndurance(obj);
    } else if (bd.kind == BAK_PLAYER_WOOD_STICK) {
        ew->super_armor_count = 0;
        if (PlayerStickCheckFire()) bd.damage *= 3.0f;          /* the torch, while it burns */
    } else {
        ew->super_armor_count++;
        if (bd.type == BDT_GUN || bd.type == BDT_REVOLVER) bd.damage *= 0.5f;
    }
    ew->super_armor_wait = 0.0f;
    d = EnemyBattleReduceHP(obj, bd.damage) <= 0.0f;
    if (ew->super_armor_count > super_armor_endurance[EnemyActionLevelNow()]) {
        d = 1;
    } else {
        switch (bd.type) {
        case BDT_PICK:
            d = 1;
            break;
        case BDT_CUTTER_ST:
        case BDT_BOTTLE_ST:
            sgQuatConjugate(rrot, EnemyObjCharaRot(obj));
            sgQuatMulVector(dir, rrot, bd.dir);
            if (dir[2] >= 0.5f) d = 1;
            break;
        default:
            d = d || EnemyBattleDamageStrength(bd.type) == 1;
            break;
        }
    }
    if (!EnemyObjCheckAndSetStepChangeFlag(obj)) {
        if (d) {
            EnemyObjSetStep(obj, KIL_STEP_DAMAGE);
            EnemyKillerDamageSoundCall(obj, &bd);
        } else {
            EnemyKillerReflectSoundCall(obj, &bd);
        }
    }
}

/* A hit while he lies on the ground. A finishing attack takes all his health. With none left he lies as if dead (DOWN_DIE), else a
   little longer. */
// PC 0x004a2040
static void EnemyEDKillerAdditionalDamageDown(void *obj)
{
    EnemyKillerWork *ew;
    EnemyBattleDamage bd;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    if (BattleAttackIsFinish(bd.kind)) EnemyBattleReduceHP(obj, EnemyBattleHP(obj));
    else EnemyBattleReduceHP(obj, bd.damage);
    EnemyKillerDamageSoundCall(obj, &bd);
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    if (EnemyBattleHP(obj) <= 0.0f) {
        EnemyKillerAnimeSet(obj, EN_KIL_ANM_DEADU + ew->subwork.falling_direction);
        EnemyObjSetSubStep(obj, DOWN_DIE);
    } else if (EnemyObjSubStep(obj) != DOWN_WAKE) {
        ew->timer += 3.0f * sgMathRandF();
    } else {
        ew->timer = 2.0f + 3.0f * sgMathRandF();
        EnemyObjSetSubStep(obj, DOWN_LIE);
    }
}
