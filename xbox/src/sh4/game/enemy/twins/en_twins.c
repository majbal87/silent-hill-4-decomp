/* sh4/game/enemy/twins/en_twins.c: the Twin Victims, two heads on one body that walks on its hands.

   At first one just stands there and points (first_pose), until the player comes near, or another twin or a Buzz is hurt close by. Then it
   hunts: it wanders about (WANDER), runs at the player as soon as it notices him (DASH), and hits him (ATTACK, JUMP_ATTACK, BACK_ATTACK).
   After that it decides what to do next (CAUTION); sometimes it gets away from him (INTERVAL) and points at him again (POSE). When it is
   weak, or he aims a gun at it, it often runs off to hide (ESCAPE) and comes back with a little more health.

   EnemyTwinsHandle is called in every frame and runs one step from twins_jump_table (EnemyTwinsStep in en_twins.h); each step decides what
   comes next. Often it only registers the change with en_eventdrive.c: "go to that step when the animation is nearly over".
   EnemyObjType 0 and 1 are the two models, 2 and 3 the same at three quarters of the size. */
// TIE: EnemyTwinsControlEscape (docs/xbox/open-functions.md, "Ties")
#include "en_twins.h"
#include "en_hit_effect.h"

/* sounds */
#define SE_TWN_DAMAGE   0xec55
#define SE_TWN_FOOT     0xec56
#define SE_TWN_POINT    0xec57
#define SE_TWN_DIE      0xec58
#define SE_TWN_ATTACK   0xec59
#define SE_TWN_VOICE    0xec5b
#define SE_TWN_DAMAGE_S 0xec5c                          /* for damage that has no sound of its own, like the spray's */
#define SE_TWN_FALL     0xec5d
#define SE_TWN_STRUGGLE 0xf042                          /* a loop: EnemyTwinsSoundStop ends it */

/* bones */
enum { TWN_BONE_CHEST = 9, TWN_BONE_HAND = 0x10, TWN_BONE_HAND2 = 0x15 };

#define ATTACK_DIST METER(2.8f)                         /* its reach, at full size */
#define ATTACK_RADIUS 120.0f                            /* 60 cm around its hand or its middle; METER(0.6f) has another last digit. */
#define COS165 (-0.9659258f)

/* sub steps (EnemyObjSubStep), named after their step. EnemyObjNextSubStep and ...PrevSubStep go to the number after and before */
#define WANDER_PICK_PLACE 1
#define WANDER_WALK       2
#define POSE_POINT        1
#define POSE_THEN_RUN     2                             /* stops pointing, then DASH */
#define POSE_LOOK         3
#define POSE_TURN         4
#define POSE_THEN_FLEE    5                             /* stops pointing, then ESCAPE */
#define POSE_FIRST        6                             /* a new one (first_pose): points until it notices somebody */
#define DASH_RUN          1
#define DASH_WAIT         2
#define DASH_SPIN         3
#define CAUTION_TURN      1
#define CAUTION_WAIT      2
#define INTERVAL_RUN      1
#define INTERVAL_TURN     2
#define INTERVAL_STAND    3
#define APPROACH_WALK     1
#define ATTACK_STRIKE     1                             /* of all three attacks: the animation plays */
#define ESCAPE_PICK_PLACE 1
#define ESCAPE_RUN        2
#define ESCAPE_LOOK       3
#define DEAD_LIE          1                             /* its collision has been taken away; nothing more happens */
#define EVENT_STAND       1
#define DAMAGE_STAGGER    1
#define DAMAGE_FALL       2
#define DAMAGE_CHAINSAW   3
#define DAMAGE_SPRAY      4
#define DAMAGE_STAIRS     5                             /* falls on a staircase */
#define DOWN_LIE          1
#define DOWN_STRUGGLE     2
#define DOWN_GET_UP       3
#define DOWN_DIE          4
#define DOWN_SLIDE        5                             /* down a staircase */
#define DOWN_LOST         6

static __inline float square(float f) { return f * f; }

static void EnemyTwinsControl(sfObj *obj);
static void EnemyTwinsControlInit(sfObj *obj);
static void EnemyTwinsControlWander(sfObj *obj);
static void EnemyTwinsControlPose(sfObj *obj);
static void EnemyTwinsControlDash(sfObj *obj);
static void EnemyTwinsControlCaution(sfObj *obj);
static void EnemyTwinsControlInterval(sfObj *obj);
static void EnemyTwinsControlApproach(sfObj *obj);
static void EnemyTwinsControlAttack(sfObj *obj);
static void EnemyTwinsControlJumpAttack(sfObj *obj);
static void EnemyTwinsControlBackAttack(sfObj *obj);
static void EnemyTwinsControlEscape(sfObj *obj);
static void EnemyTwinsControlDamage(sfObj *obj);
static void EnemyTwinsControlDown(sfObj *obj);
static void EnemyTwinsControlDead(sfObj *obj);
static void EnemyTwinsControlEvent(sfObj *obj);
static void EnemyTwinsControlTest(sfObj *obj);
static int EnemyTwinsCanAttack(sfObj *obj);
static void EnemyTwinsSetAttackWait(sfObj *obj);
static void EnemyTwinsSetDamageCommand(sfObj *obj);
static void EnemyTwinsHitCheck(sfObj *obj);
static void EnemyTwinsAnimeSet(sfObj *obj, EnemyTwinsAnime anime);
static void EnemyTwinsDamageSoundCall(sfObj *obj, EnemyBattleDamage *bd);
static void EnemyTwinsSoundStop(sfObj *obj);
static void EnemyTwinsSetFindPlayer(sfObj *obj);
static void EnemyTwinsSetEventDamageCheck(sfObj *obj);
static void EnemyEDTwinsAdditionalDamage(void *obj, int result);
static void EnemyEDTwinsAdditionalDamageDown(void *obj, int result);
static void EnemyEDTwinsRevival(void *obj, int result);

static float attack_wait[5] = { 4.0f, 3.0f, 2.5f, 0.0f, 0.0f };     /* seconds it waits after a strike or a jump, by difficulty level */

/* the frames in which a hand touches the ground, walking and running */
static const EnemyFootStepsData fs_wlk = { SE_TWN_FOOT, 2, { { 11, 1, TWN_BONE_HAND }, { 41, 1, TWN_BONE_HAND2 } } };
static const EnemyFootStepsData fs_run = { SE_TWN_FOOT, 2, { { 6, 1, TWN_BONE_HAND }, { 16, 1, TWN_BONE_HAND2 } } };

// XBOX 0x000ccb00 PC 0x004c9610
void EnemyTwinsConstruct(sfObj *obj)
{
    EnemyManageEntryType etype;
    EnemyTwinsWork *ew;
    int type;
    int sf;
    EnemyManageDataOne *pe;

    EnemyObjConstruct(obj, ENEMY_KIND_TWINS);
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL ||
        etype == ENEMY_MANAGE_ENTRY_TYPE_FLAG_WAIT) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    type = EnemyObjType(obj) & EN_TWN_TYPE_STRONG;
    EnemyObjCharaConstruct(obj, type, type);
    EnemyObjSetParameterType(obj, type);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyTwinsWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_TWINS, type), EnemyParameterEndurance(ENEMY_KIND_TWINS, type));
    EnemyObjSetCenterHeight(obj, METER(0.8f));
    EnemyObjSetTargetHeight(obj, METER(1.0f));
    ew->search = EnemySearchDataAllocate(ENEMY_PATH_DETAIL);
    ew->player_check = EnemySenseDataWorkGet();
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_MIDDLE, EN_CL_TYPE_NORMAL_H, METER(0.5f));
    EnemyClMovePartSetParent(obj, EnemyObjGetCharaBone(obj, TWN_BONE_CHEST));
    sf = !EnemyAnimeConstruct(obj, EN_TWN_ANM_NT);
    if (sf || !ew->search || !ew->player_check) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
        EnemyObjCommitSuicide(obj);
        return;
    }
    if (EnemyObjType(obj) >= EN_TWN_TYPE_SMALL) {
        EnemyObjSetCharaScale(obj, 0.75f);
        EnemyClMovePartChangeSize(obj, METER(0.5f));
    }
    EnemyControlEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) {
        EnemyTwinsDataExtract(obj);
    } else {
        ew->first_pose = 1;
        if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_1) {
            pe = EnemyManageDataAddress(EnemyObjID(obj));
            if (pe && pe->condition == ENEMY_CONDITION_DEAD) {
                EnemyManageDataExtractCommon(obj, pe);
                EnemyTwinsAnimeSet(obj, pe->anime);
                EnemyAnimeSetFrame(obj, -1);
                EnemyAnimeProcess(obj);
                EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
                EnemyClMovePartUpdate(obj);
                ew->first_pose = 0;
                EnemyObjSetStep(obj, EN_TWN_STEP_DEAD);
            }
        }
    }
    EnemyObjFlagSet(obj, ENEMY_FLAG_BLOOD_ENABLE);
}

// XBOX 0x000cce80 PC 0x004c9950
void EnemyTwinsHandle(sfObj *obj)
{
    EnemyObjWork(obj);
    EnemyObjCommonHandle(obj);
    EnemyTwinsControl(obj);
    EnemyAnimeProcess(obj);
    EnemyBattleAttackUpdateAll(obj);
    EnemyTwinsHitCheck(obj);
    EnemySystemPutAway();
    if (EnemyCheckConditionForDraw(obj)) {
        sfCharacterSetDrawOff(EnemyObjChara(obj), EnemyClCheckHitCamera(obj, 0));
        EnemyObjCharaDraw(obj);
    } else {
        EnemyObjCharaErase(obj);
    }
}

void EnemyTwinsDraw(sfObj *obj) {}

// XBOX 0x000c9860 PC 0x004c6210
void EnemyTwinsDestruct(sfObj *obj)
{
    EnemyTwinsWork *ew;

    EnemySystemPrepare();
    ew = EnemyObjWork(obj);
    EnemySearchDataDestruct(ew->search);
    EnemySenseDataWorkFree(ew->player_check);
    EnemyTwinsSoundStop(obj);
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) != ENEMY_STATUS_EVENT_1) {
        if (EnemyBattleHP(obj) <= 0.0f) {
            if (EnemyObjCondition(obj) != ENEMY_CONDITION_DEAD) {
                EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
                EnemyBattleKilledCountUpByLastHitKind(obj);
            }
            switch (EnemyObjAnimeNum(obj)) {
            case EN_TWN_ANM_XXP1: case EN_TWN_ANM_XXP2: case EN_TWN_ANM_XXS1: case EN_TWN_ANM_XXS2: case EN_TWN_ANM_DNT: case EN_TWN_ANM_ROT:
                break;
            default:
                EnemyObjSetAnimeNum(obj, EN_TWN_ANM_ROT);
                break;
            }
        }
        EnemyTwinsDataPreserve(obj);
    } else if (ew->tmp_obj) {
        EnemyDeleteObj(ew->tmp_obj);
    }
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

// XBOX 0x000c8f20 PC 0x004c58a0
void EnemyTwinsDataPreserve(sfObj *obj)
{
    EnemyTwinsWork *ew;
    EnemyManageDataOne *pe;
    sfWork iu;

    if (EnemyObjCondition(obj) == ENEMY_CONDITION_ERASE) return;
    if (EnemyManageFlagCheck(EnemyNowStage(), EnemyObjSerial(obj))) return;
    ew = EnemyObjWork(obj);
    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
    pe->hp = EnemyBattleHP(obj);
    iu.si = ew->first_pose;
    pe->work[0] = iu;
}

// XBOX 0x000c9960 PC 0x004c6310
void EnemyTwinsDataExtract(sfObj *obj)
{
    EnemyManageDataOne *pe;
    EnemyTwinsWork *ew;
    sfWork iu;
    float hp;

    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    hp = pe->hp;
    EnemyBattleResetHP(obj, hp);
    EnemyObjSetStep(obj, EN_TWN_STEP_INIT);
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) {
        EnemyTwinsAnimeSet(obj, pe->anime);
        EnemyAnimeSetFrame(obj, -1);
        EnemyAnimeProcess(obj);
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        EnemyClMovePartUpdate(obj);
        EnemyObjSetStep(obj, EN_TWN_STEP_DEAD);
    } else {
        ew = EnemyObjWork(obj);
        iu = pe->work[0];
        ew->first_pose = iu.si;
        EnemyObjSetStep(obj, EN_TWN_STEP_INIT);
    }
    EnemyManageDataEraseDirect(pe);
}

/* in the order of EnemyTwinsStep */
static void (*twins_jump_table[EN_TWN_STEP_MAX])(sfObj *) = {
    EnemyTwinsControlInit, EnemyTwinsControlWander, EnemyTwinsControlPose, EnemyTwinsControlDash, EnemyTwinsControlCaution,
    EnemyTwinsControlInterval, EnemyTwinsControlApproach, EnemyTwinsControlAttack, EnemyTwinsControlJumpAttack, EnemyTwinsControlBackAttack,
    EnemyTwinsControlEscape, EnemyTwinsControlDamage, EnemyTwinsControlDown, EnemyTwinsControlDead, EnemyTwinsControlEvent,
    EnemyTwinsControlTest
};

/* It hunts whoever is nearest with no wall in between, or if there is a wall everywhere, simply the nearest. */
static void target_player(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float *pos;

    ew = EnemyObjWork(obj);
    pos = EnemyObjTargetPos(obj);
    ew->target_player = EnemySearchNearestPlayerWithHit(pos);
    if (ew->target_player == ENEMY_PLAYER_TYPE_NOTHING) ew->target_player = EnemySearchNearestPlayer(pos);
}

// XBOX 0x000ccd60 PC 0x004c9870
static void EnemyTwinsControl(sfObj *obj)
{
    EnemyTwinsWork *ew;
    int step;
    float dt;

    ew = EnemyObjWork(obj);
    EnemyTwinsSetEventDamageCheck(obj);
    target_player(obj);
    step = EnemyObjStep(obj);
    twins_jump_table[step](obj);

    /* interrupted in the middle of an attack */
    if (ew->attack_kind && EnemyObjCondition(obj) != ENEMY_CONDITION_BATTLE) {
        EnemyBattleAttackEnd(obj, 0);
        ew->attack_kind = BAK_NOTHING;
    }

    dt = EnemySecondPerFrame();
    ew->move_speed = sgMathMinF(ew->move_speed + dt * 2.0f, 1.0f);
    ew->attack_timer = sgMathMaxF(ew->attack_timer - dt, 0.0f);
    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_DAMAGE:
    case ENEMY_CONDITION_DYING:
    case ENEMY_CONDITION_DEAD:
        break;
    default:
        EnemyBattleAutoRecover(obj);
        break;
    }
}

// XBOX 0x000c8f80 PC 0x004c5900
static void EnemyTwinsControlInit(sfObj *obj)
{
    EnemyTwinsWork *ew;
    ew = EnemyObjWork(obj);
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_1) EnemyObjSetStep(obj, EN_TWN_STEP_EVENT);
    else if (ew->first_pose) EnemyObjSetStep(obj, EN_TWN_STEP_POSE);
    else EnemyObjSetStep(obj, EN_TWN_STEP_WANDER);
}

/* Picks a place to walk to. Tries a hundred times for a random one in the same part of the scene and more than 5 m away; if there is none, it
   takes the last one, good or not. */
// XBOX 0x000c8fd0 PC 0x004c5950
static void set_target(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float *pos;
    sgVec4 tpos;
    EnemyMeasureResult mres;
    int i;
    int p;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    p = EnemyGetPartitionInScene(pos);
    for (i = 0; i < 100; i++) {
        EnemyGetRandomPointInPassage(tpos, METER(0.5f));
        if (!EnemyMeasureFloor(&mres, tpos)) continue;
        tpos[1] = mres.pos[1] - METER(0.2f);
        if (EnemyGetPartitionInScene(tpos) == p && EnemyMeasureTargetDistXZ(pos, tpos) > METER(5.0f)) break;
    }
    sgVectorCopy(ew->target_pos, tpos);
}

/* Gives the next point on the way to target_pos. Returns 0 if there is no way. */
// XBOX 0x000c9080 PC 0x004c5a10
static int search_path(sfObj *obj, float *target)
{
    EnemyTwinsWork *ew;
    EnemySearchPoint *esp;
    sgVec4 pos;

    ew = EnemyObjWork(obj);
    EnemyObjGetCharaPos(obj, pos);
    pos[1] -= METER(0.2f);
    esp = EnemySearchPointTmpAllocate();
    if (!EnemySearchPath(ew->search, esp, pos, ew->target_pos)) return 0;
    if (!EnemySearchPathGetTargetPoint(ew->search, esp, pos, METER(0.5f), METER(2.0f))) return 0;
    EnemySearchPointGetPos(esp, target);
    return 1;
}

/* Walks from one random place to the next. If the player is within reach it stops (CAUTION); otherwise it looks out for him, but only while it
   is on the screen itself. */
// XBOX 0x000c9a00 PC 0x004c63c0
static void EnemyTwinsControlWander(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    float dt;
    float d;
    float f;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyTwinsAnimeSet(obj, EN_TWN_ANM_WLK);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case WANDER_PICK_PLACE:
        set_target(obj);
        EnemySearchPathReset(ew->search);
        if (sgMathRandF() < 0.01f) EnemySoundCallT(obj, SE_TWN_VOICE);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case WANDER_WALK:
        if (!search_path(obj, tpos)) {
            EnemyObjPrevSubStep(obj);
            break;
        }
        d = dt * RAD(90);
        if (EnemyClCheckLastCollideMap(obj)) d *= 4.0f;          /* it has run into a wall: turns faster */
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, d);
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyMeasureTargetDistXZ(pos, ew->target_pos) < METER(2.0f)) EnemyObjPrevSubStep(obj);
        break;
    }

    EnemyQuatToVectorZ(vec, rot);
    sgVector3Scale(vec, vec, dt * ew->move_speed * METER(1.0f));
    EnemyClAddMove(obj, vec);

    f = EnemyAnimeFrameRatio(obj);          /* it can stop only at two moments of each stride */
    if ((f > 0.3f && f < 0.5f) || f > 0.8f) {
        if (EnemyPlayerDistanceXZ(obj, ew->target_player) < EnemyObjCharaScale(obj) * ATTACK_DIST) EnemyObjSetStep(obj, EN_TWN_STEP_CAUTION);
        else if (!EnemyCheckCharaClip(obj)) EnemyTwinsSetFindPlayer(obj);
    }
}

/* Points at the player, then runs at him. A new one (first_pose) starts in POSE_FIRST and goes on pointing until it notices somebody. If the
   player is behind it, it looks round and turns first; if he already aims a gun at it, it mostly flees instead. */
// XBOX 0x000c9c40 PC 0x004c6600
static void EnemyTwinsControlPose(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float *pos;
    sgVec4 vec;
    float dt;
    float d;
    sgVec4 rot;
    sgVec4 trot;
    int id;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        ew->timer = sgMathRandF() + 1.0f;
        if (ew->first_pose) {
            EnemyTwinsAnimeSet(obj, EN_TWN_ANM_POINT);
            EnemyObjSetSubStep(obj, POSE_FIRST);
            break;
        }
        sgVector3Sub(vec, EnemyGetPlayerPos(ew->target_player), pos);
        d = EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj));
        if (d < 0.0f || (sgMathRandF() < 0.5f && EnemyGetPlayerDirDiff(ew->target_player, pos) < 0.0f)) {
            EnemyTwinsAnimeSet(obj, EN_TWN_ANM_LOOK);
            EnemySoundCallT(obj, SE_TWN_POINT);
            EnemyObjSetSubStep(obj, POSE_LOOK);
        } else if (d > COS30 && EnemyTwinsCanAttack(obj) && EnemyPlayerDistanceXZ(obj, ew->target_player) < METER(5.0f) && sgMathRandF() < 0.2f) {
            EnemyObjSetStep(obj, EN_TWN_STEP_JUMP_ATTACK);
        } else if (EnemyIsPlayerFighting(ew->target_player, obj) == EN_FIGHT_THIS && EnemyIsPlayerWeaponGun(ew->target_player)) {
            EnemyObjSetStep(obj, EN_TWN_STEP_ESCAPE);
        } else {
            EnemyTwinsAnimeSet(obj, EN_TWN_ANM_POINT);
            EnemyObjNextSubStep(obj);
        }
        break;
    case POSE_POINT:                        /* points until it can be seen on the screen, or for a second or two longer */
        if (EnemyAnimeIsOverFrame(obj, 50)) EnemySoundCallT(obj, SE_TWN_POINT);
        if (EnemyAnimeIsEnd(obj)) {
            if (EnemyIsPlayerFighting(ew->target_player, obj) == EN_FIGHT_THIS && EnemyIsPlayerWeaponGun(ew->target_player) && sgMathRandF() < 0.1f) {
                EnemyTwinsAnimeSet(obj, EN_TWN_ANM_PEND);
                EnemyObjSetSubStep(obj, POSE_THEN_FLEE);
            } else if (!EnemyCheckCharaClip(obj) || (ew->timer -= dt) <= 0.0f) {
                EnemyTwinsAnimeSet(obj, EN_TWN_ANM_PEND);
                EnemyObjNextSubStep(obj);
            }
        }
        break;
    case POSE_THEN_RUN:                     /* stops pointing, then runs */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_TWN_STEP_DASH);
        break;
    case POSE_LOOK:                         /* looks round: is he behind it? */
        if (EnemyAnimeIsEnd(obj)) {
            sgVector3Sub(vec, EnemyGetPlayerPos(ew->target_player), pos);
            if (EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj)) < 0.0f) {
                EnemyTwinsAnimeSet(obj, EN_TWN_ANM_TURN);
                EnemyObjNextSubStep(obj);
            } else {
                EnemyTwinsAnimeSet(obj, EN_TWN_ANM_POINT);
                EnemyObjSetSubStep(obj, POSE_POINT);
            }
        }
        return;
    case POSE_TURN:                         /* turns round */
        if (EnemyAnimeIsEnd(obj)) {
            EnemyTwinsAnimeSet(obj, EN_TWN_ANM_POINT);
            EnemyObjSetSubStep(obj, POSE_POINT);
        }
        EnemyObjGetCharaRot(obj, rot);
        sgQuatFromAxisAngle(trot, sg_vector_unit_y, dt * RAD(-90));
        sgQuatMul(rot, rot, trot);
        EnemyObjSetCharaRot(obj, rot);
        return;
    case POSE_THEN_FLEE:                    /* stops pointing, then flees */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_TWN_STEP_ESCAPE);
        return;
    case POSE_FIRST:                        /* a new one. In the forest, and in scene 42 of the water prison, it notices him from twice as far */
        d = EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER);
        if (EnemyNowStage() == GAME_STAGE_FOREST || (EnemyNowStage() == GAME_STAGE_WATER && EnemyNowScene() == SCENE_MZ42_DYNAMO)) d *= 0.5f;
        if (d < METER(7.0f) && (d < ATTACK_DIST || (!EnemyCheckCharaClip(obj) && (ew->timer -= dt) <= 0.0f))) {
            ew->first_pose = 0;
            EnemyTwinsAnimeSet(obj, EN_TWN_ANM_PEND);
            EnemyObjSetSubStep(obj, POSE_THEN_RUN);
        } else {                            /* another twin or a Buzz has been hurt, with no wall in between */
            id = EnemyCommunicationSearch(ENEMY_KIND_ALL, ENEMY_COM_DAMAGE, pos);
            if (id) {
                EnemyCommunicationGetPos(id, vec);
                if (!EnemyClCheckHitOnlyWall(0, pos, vec)) {
                    ew->first_pose = 0;
                    EnemyTwinsAnimeSet(obj, EN_TWN_ANM_PEND);
                    EnemyObjSetSubStep(obj, POSE_THEN_RUN);
                }
            }
        }
        break;
    }

    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ew->target_player, pos, dt * RAD(60));
}

/* Runs at the player. Within reach it attacks. If he is ready to fight it, it reacts from 5 m away: it jumps at him if he has a gun, stops if he
   is attacking already, and otherwise hits him while it spins round, so that it can run away at once. */
// XBOX 0x000ca260 PC 0x004c6c30
static void EnemyTwinsControlDash(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    sgVec4 trot;
    float dt;
    float d;
    float r;
    float f;
    int frame;
    sfCldPart *pcp;
    sgSphere *psp;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(ew->target_player);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyTwinsAnimeSet(obj, EN_TWN_ANM_RUN);
        EnemySearchPathReset(ew->search);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case DASH_RUN:
        sgVectorCopy(ew->target_pos, ppos);
        if (!search_path(obj, tpos)) {
            EnemyObjSetStep(obj, EN_TWN_STEP_WANDER);
            break;
        }
        r = dt * RAD(90);
        if (EnemyClCheckLastCollideMap(obj)) r *= 4.0f;
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, r);
        EnemyObjSetCharaRot(obj, rot);

        f = EnemyAnimeFrameRatio(obj);
        if ((f > 0.4f && f < 0.5f) || f > 0.9f) {
            sgVector3Sub(vec, ppos, pos);
            d = EnemyCalcDirDiff(vec, rot);
            r = sgSquareSum2(vec[0], vec[2]);
            if (EnemyIsPlayerFighting(ew->target_player, obj) == EN_FIGHT_THIS && r < square(METER(5.0f))) {
                if (EnemyIsPlayerWeaponGun(ew->target_player)) {
                    EnemyObjSetStep(obj, EN_TWN_STEP_JUMP_ATTACK);
                } else if (EnemyIsPlayerAttacking(ew->target_player, obj)) {
                    EnemyTwinsAnimeSet(obj, EN_TWN_ANM_NT);
                    EnemyObjSetSubStep(obj, DASH_WAIT);
                } else {
                    EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
                    EnemyTwinsAnimeSet(obj, EN_TWN_ANM_ATT3);
                    ew->attack_kind = BAK_TWN_TURN;
                    EnemyObjSetSubStep(obj, DASH_SPIN);
                }
            } else if (r < square(EnemyObjCharaScale(obj) * ATTACK_DIST) && EnemyTwinsCanAttack(obj)) {
                EnemyObjSetStep(obj, EN_TWN_STEP_ATTACK);
                /* he runs away from it: jump after him */
                if (EnemyIsPlayerRunning(ew->target_player) && EnemyGetPlayerDirDiffXZ(ew->target_player, pos) < COS165) {
                    EnemyObjSetStep(obj, EN_TWN_STEP_JUMP_ATTACK);
                }
            }
        }

        EnemyQuatToVectorZ(vec, rot);
        sgVector3Scale(vec, vec, dt * ew->move_speed * METER(5.0f));
        EnemyClAddMove(obj, vec);
        break;
    case DASH_WAIT:                         /* waits until his attack is over */
        if (EnemyIsPlayerAttacking(ew->target_player, obj) != EN_FIGHT_THIS) EnemyObjSetStep(obj, EN_TWN_STEP_APPROACH);
        break;
    case DASH_SPIN:                         /* hits him while spinning round; the hand can hurt from frame 12 to 28 */
        if (EnemyAnimeIsOverFrame(obj, 16)) EnemySoundCallT(obj, SE_TWN_ATTACK);
        frame = EnemyAnimeNowFrame(obj);
        if (ew->attack_kind && frame >= 12) {
            switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE)) {
            case EN_ATTACK_START_NEW:       /* the attack has just begun: a ball around the hand */
                pcp = EnemyBattleAttackGetCld(obj, 0);
                sfCldPartSetParent(pcp, EnemyObjGetCharaBone(obj, TWN_BONE_HAND2));
                psp = &sfCldPartLocalBody(pcp)->sphere;
                sgVectorClear(psp->center);
                psp->radius = EnemyObjCharaScale(obj) * ATTACK_RADIUS;
                /* fall through */
            case EN_ATTACK_START_GOES_ON:
                if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_kind = BAK_NOTHING;
                }
                break;
            }
        }
        if (ew->attack_kind && frame >= 29) {
            EnemyBattleAttackEnd(obj, 0);
            ew->attack_kind = BAK_NOTHING;
        }
        if (EnemyAnimeIsEndSoon(obj, 0.5f)) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjSetStep(obj, EN_TWN_STEP_INTERVAL);
        }

        /* turns until its back is to him: first fast, then slower up to the exact angle */
        d = sgMathAngleRegulateF(EnemyPlayerDirection(obj, ew->target_player) + RAD(180) - EnemyQuatToAngle(rot));
        if (frame < 2) {
            r = 0.0f;
        } else if (frame < 22) {
            r = dt * RAD(270);
        } else {
            r = dt * RAD(180);
            r = sgMathClampF(d, -r, r);
        }
        sgQuatFromAxisAngle(trot, sg_vector_unit_y, r);
        sgQuatMul(rot, rot, trot);
        EnemyObjSetCharaRot(obj, rot);
        break;
    }
}

/* Decides what to do next, when the player is close or an attack is over. If he aims a gun at it, it flees; if he is right behind it, it hits
   backwards. A healthy one walks up to him, a weak one turns its back on him and waits for a chance to hit him from there. */
// XBOX 0x000ca7e0 PC 0x004c71d0
static void EnemyTwinsControlCaution(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float *pos;
    float *ppos;
    sgVec4 vec;
    sgVec4 rot;
    sgVec4 trot;
    float dt;
    float d;
    float r;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(ew->target_player);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        if (EnemyIsPlayerFighting(ew->target_player, obj) == EN_FIGHT_THIS && EnemyIsPlayerWeaponGun(ew->target_player)) {
            EnemyObjSetStep(obj, EN_TWN_STEP_ESCAPE);
            break;
        }
        sgVector3Sub(vec, ppos, pos);
        d = EnemyCalcDirDiff(vec, rot);
        if (d < -COS45 && EnemyPlayerDistanceXZ(obj, ew->target_player) < EnemyObjCharaScale(obj) * METER(2.0f)) {
            EnemyObjSetStep(obj, EN_TWN_STEP_BACK_ATTACK);
            break;
        }
        if (EnemyBattleDiceHP(obj, 0.0f, 100.0f)) {         /* the more health it has, the more likely */
            EnemyObjSetStep(obj, EN_TWN_STEP_APPROACH);
            break;
        }
        EnemyTwinsAnimeSet(obj, EN_TWN_ANM_TURN);
        EnemyObjNextSubStep(obj);
        break;
    case CAUTION_TURN:                      /* turns its back on him */
        r = dt * (EnemyAnimeNowSpeed(obj) * RAD(90));
        if (EnemyAnimeFrameRatio(obj) < 0.5f) {
            r = -r;
        } else {
            sgVector3Sub(vec, pos, ppos);
            d = sgMathAngleRegulateF(sgVu0Atan(vec) - EnemyQuatToAngle(rot));
            r = sgMathClampF(d, -r, r);
        }
        sgQuatFromAxisAngle(trot, sg_vector_unit_y, r);
        sgQuatMul(rot, rot, trot);
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyAnimeIsEnd(obj)) {
            ew->timer = sgMathRandF() * 2.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case CAUTION_WAIT:                      /* waits for up to two seconds */
        sgVector3Sub(vec, ppos, pos);
        d = EnemyCalcDirDiff(vec, rot);
        if ((EnemyIsPlayerAttacking(ew->target_player, obj) == EN_FIGHT_THIS || d > -COS45) && EnemyTwinsCanAttack(obj)) {
            EnemyObjSetStep(obj, EN_TWN_STEP_BACK_ATTACK);
            break;
        }
        if ((ew->timer -= dt) <= 0.0f) {
            if (EnemyIsPlayerFighting(ew->target_player, obj) == EN_FIGHT_THIS || sgMathRandF() < 0.5f) EnemyObjSetStep(obj, EN_TWN_STEP_BACK_ATTACK);
            else EnemyObjSetStep(obj, EN_TWN_STEP_INTERVAL);
        }
        break;
    }
}

/* Runs until it is 5 m away from the player, then turns to face him and chooses how to go on. If the run takes more than five seconds, or it
   is weak and he is after it, it hides instead (ESCAPE). */
// XBOX 0x000cab10 PC 0x004c7540
static void EnemyTwinsControlInterval(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    sgVec4 trot;
    float dt;
    float d;
    float r;
    float f;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerEyePos(ew->target_player);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        EnemyTwinsAnimeSet(obj, EN_TWN_ANM_RUN);
        ew->timer = 5.0f;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case INTERVAL_RUN:                      /* runs away and keeps clear of the walls */
        sgVector3Sub(vec, pos, ppos);
        vec[1] = 0.0f;
        EnemyCalcRotFrontVector(trot, vec);
        EnemyClSetTargetEvadeWall(tpos, ppos, trot, METER(5.0f));
        r = dt * RAD(90);
        if (EnemyClCheckLastCollideMap(obj)) r *= 4.0f;
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, r);
        EnemyObjSetCharaRot(obj, rot);
        EnemyQuatToVectorZ(vec, rot);
        sgVector3Scale(vec, vec, dt * ew->move_speed * METER(5.0f));
        EnemyClAddMove(obj, vec);

        if ((ew->timer -= dt) <= 0.0f) {
            EnemyObjSetStep(obj, EN_TWN_STEP_ESCAPE);
            break;
        }
        f = EnemyAnimeFrameRatio(obj);
        if ((f > 0.4f && f < 0.5f) || f > 0.9f) {
            if (EnemyIsPlayerFighting(ew->target_player, obj) == EN_FIGHT_THIS && !EnemyBattleDiceHP(obj, 0.0f, 100.0f)) {
                EnemyObjSetStep(obj, EN_TWN_STEP_ESCAPE);
            } else if (EnemyPlayerDistanceXZ(obj, ew->target_player) > METER(5.0f)) {
                sgVector3Sub(vec, ppos, pos);
                if (EnemyCalcDirDiff(vec, rot) < 0.0f) {
                    if (EnemyTwinsCanAttack(obj) && sgMathRandF() < 0.2f) {
                        EnemyObjSetStep(obj, EN_TWN_STEP_BACK_ATTACK);
                    } else {
                        EnemyTwinsAnimeSet(obj, EN_TWN_ANM_TURN);
                        EnemyObjNextSubStep(obj);
                    }
                } else {
                    EnemyObjSetStep(obj, EN_TWN_STEP_POSE);
                }
            }
        }
        break;
    case INTERVAL_TURN:                     /* turns to face him */
        r = dt * (EnemyAnimeNowSpeed(obj) * RAD(90));
        if (EnemyAnimeFrameRatio(obj) < 0.5f) {
            r = -r;
        } else {
            sgVector3Sub(vec, ppos, pos);
            d = sgMathAngleRegulateF(sgVu0Atan(vec) - EnemyQuatToAngle(rot));
            r = sgMathClampF(d, -r, r);
        }
        sgQuatFromAxisAngle(trot, sg_vector_unit_y, r);
        sgQuatMul(rot, rot, trot);
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyAnimeIsEnd(obj)) {
            if (EnemyPlayerDistanceXZ(obj, ew->target_player) < METER(5.0f) && EnemyTwinsCanAttack(obj) && sgMathRandF() < 0.3f) {
                sgVector3Sub(vec, ppos, pos);
                if (EnemyCalcDirDiff(vec, rot) > COS30) {
                    EnemyObjSetStep(obj, EN_TWN_STEP_JUMP_ATTACK);
                    break;
                }
            }
            ew->timer = sgMathRandF();
            EnemyTwinsAnimeSet(obj, EN_TWN_ANM_NT);
            EnemyObjNextSubStep(obj);
        }
        break;
    case INTERVAL_STAND:                    /* stands for up to a second */
        if (EnemyPlayerDistanceXZ(obj, ew->target_player) < EnemyObjCharaScale(obj) * ATTACK_DIST && EnemyTwinsCanAttack(obj)) {
            sgVector3Sub(vec, ppos, pos);
            if (EnemyCalcDirDiff(vec, rot) < 0.0f) EnemyObjSetStep(obj, EN_TWN_STEP_BACK_ATTACK);
            else EnemyObjSetStep(obj, EN_TWN_STEP_ATTACK);
        } else if ((ew->timer -= dt) <= 0.0f) {
            sgVector3Sub(vec, ppos, pos);
            if (EnemyCalcDirDiff(vec, rot) < 0.0f) EnemyObjSetStep(obj, EN_TWN_STEP_POSE);
            else EnemyObjSetStep(obj, EN_TWN_STEP_APPROACH);
        }
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ew->target_player, pos, dt * RAD(30));
        break;
    }
}

/* Walks up to the player and attacks as soon as he is within reach. If he looks away and is more than 5 m off, it goes back to pointing. */
// XBOX 0x000cb0d0 PC 0x004c7b00
static void EnemyTwinsControlApproach(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    float dt;
    float f;
    float d;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        if (EnemyPlayerDistanceXZ(obj, ew->target_player) < EnemyObjCharaScale(obj) * ATTACK_DIST && EnemyTwinsCanAttack(obj)) {
            EnemyObjSetStep(obj, EN_TWN_STEP_ATTACK);
            return;
        }
        EnemySearchPathReset(ew->search);
        EnemyTwinsAnimeSet(obj, EN_TWN_ANM_WLK);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case APPROACH_WALK:
        sgVectorCopy(ew->target_pos, EnemyGetPlayerPos(ew->target_player));
        if (!search_path(obj, tpos)) {
            EnemyObjSetStep(obj, EN_TWN_STEP_WANDER);
            break;
        }
        d = dt * RAD(90);
        if (EnemyClCheckLastCollideMap(obj)) d *= 2.0f;
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, d);
        EnemyObjSetCharaRot(obj, rot);
        break;
    }

    EnemyQuatToVectorZ(vec, rot);
    sgVector3Scale(vec, vec, dt * ew->move_speed * METER(1.0f));
    EnemyClAddMove(obj, vec);

    f = EnemyAnimeFrameRatio(obj);
    if ((f > 0.3f && f < 0.5f) || f > 0.8f) {
        d = EnemyPlayerDistanceXZ(obj, ew->target_player);
        if (d < EnemyObjCharaScale(obj) * ATTACK_DIST && EnemyTwinsCanAttack(obj)) EnemyObjSetStep(obj, EN_TWN_STEP_ATTACK);
        else if (EnemyGetPlayerDirDiffXZ(ew->target_player, pos) < 0.0f && d > METER(5.0f)) EnemyObjSetStep(obj, EN_TWN_STEP_POSE);
    }
}

/* ---------------------------------------------------------------- the three attacks. An attack can hurt only in some frames of its animation,
   and only once */

/* Hits the player with one hand; frames 28 to 34. If he is behind it or too far away, one of the other two attacks takes over. */
// XBOX 0x000cb340 PC 0x004c7d80
static void EnemyTwinsControlAttack(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float *pos;
    float dt;
    int frame;
    sgVec4 vec;
    sfCldPart *pcp;
    sgSphere *psp;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        sgVector3Sub(vec, EnemyGetPlayerPos(ew->target_player), pos);
        if (EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj)) < 0.0f) {
            EnemyObjSetStep(obj, EN_TWN_STEP_BACK_ATTACK);
            return;
        }
        if (EnemyPlayerDistance(obj, ew->target_player) > EnemyObjCharaScale(obj) * ATTACK_DIST) {
            EnemyObjSetStep(obj, EN_TWN_STEP_JUMP_ATTACK);
            break;
        }
        EnemyTwinsAnimeSet(obj, EN_TWN_ANM_ATT1);
        EnemyTwinsSetAttackWait(obj);
        ew->attack_kind = BAK_TWN_STRIKE;
        EnemyObjNextSubStep(obj);
        break;
    case ATTACK_STRIKE:
        if (EnemyAnimeIsOverFrame(obj, 34)) EnemySoundCallT(obj, SE_TWN_ATTACK);
        frame = EnemyAnimeNowFrame(obj);
        if (ew->attack_kind && frame >= 28) {
            switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE)) {
            case EN_ATTACK_START_NEW:
            case EN_ATTACK_START_GOES_ON:
                pcp = EnemyBattleAttackGetCld(obj, 0);
                sfCldPartSetParent(pcp, EnemyObjGetCharaBone(obj, TWN_BONE_HAND));
                psp = &sfCldPartLocalBody(pcp)->sphere;
                sgVectorClear(psp->center);
                psp->radius = EnemyObjCharaScale(obj) * ATTACK_RADIUS;
                if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_kind = BAK_NOTHING;
                }
                break;
            }
        }
        if (ew->attack_kind && frame >= 35) {
            EnemyBattleAttackEnd(obj, 0);
            ew->attack_kind = BAK_NOTHING;
        }
        if (EnemyAnimeIsEndSoon(obj, 0.5f)) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjSetStep(obj, EN_TWN_STEP_CAUTION);
        }
        break;
    }
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ew->target_player, pos, dt * RAD(30));
}

/* Jumps at him, 7.5 m a second for 16 frames. What can hurt is a ball around its middle, in frames 11 to 26. */
// XBOX 0x000cb5d0 PC 0x004c8030
static void EnemyTwinsControlJumpAttack(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float *pos;
    float dt;
    int frame;
    sgVec4 vec;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyTwinsAnimeSet(obj, EN_TWN_ANM_ATT2);
        EnemyTwinsSetAttackWait(obj);
        EnemySoundCallT(obj, SE_TWN_ATTACK);
        ew->attack_kind = BAK_TWN_JUMP;
        EnemyObjNextSubStep(obj);
        break;
    case ATTACK_STRIKE:
        frame = EnemyAnimeNowFrame(obj);
        if (ew->attack_kind && frame >= 11) {
            switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE)) {
            case EN_ATTACK_START_NEW:
            case EN_ATTACK_START_GOES_ON:
                EnemyBattleAttackChangePos(obj, 0, pos, EnemyObjCharaScale(obj) * ATTACK_RADIUS);
                if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_kind = BAK_NOTHING;
                }
                break;
            }
        }
        if (ew->attack_kind && frame >= 27) {
            EnemyBattleAttackEnd(obj, 0);
            ew->attack_kind = BAK_NOTHING;
        }
        if (EnemyAnimeIsEndSoon(obj, 0.5f)) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjSetStep(obj, EN_TWN_STEP_CAUTION);
        }
        break;
    }
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ew->target_player, pos, dt * RAD(15));

    frame = EnemyAnimeNowFrame(obj);
    if (frame >= 10 && frame < 26) {
        EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
        sgVector3Scale(vec, vec, dt * METER(7.5f));
        EnemyClAddMove(obj, vec);
    }
}

/* Spins round and hits him with the other hand, in frames 12 to 28; at the end it faces him. */
// XBOX 0x000cb7d0 PC 0x004c8230
static void EnemyTwinsControlBackAttack(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float *pos;                             /* never read */
    sgVec4 trot;
    sgVec4 rot;
    float dt;
    float d;
    float r;
    int frame;
    sfCldPart *pcp;
    sgSphere *psp;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyTwinsAnimeSet(obj, EN_TWN_ANM_ATT3);
        ew->attack_kind = BAK_TWN_TURN;
        EnemyObjNextSubStep(obj);
        break;
    case ATTACK_STRIKE:
        if (EnemyAnimeIsOverFrame(obj, 16)) EnemySoundCallT(obj, SE_TWN_ATTACK);
        frame = EnemyAnimeNowFrame(obj);
        if (ew->attack_kind && frame >= 12) {
            switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE)) {
            case EN_ATTACK_START_NEW:
            case EN_ATTACK_START_GOES_ON:
                pcp = EnemyBattleAttackGetCld(obj, 0);
                sfCldPartSetParent(pcp, EnemyObjGetCharaBone(obj, TWN_BONE_HAND2));
                psp = &sfCldPartLocalBody(pcp)->sphere;
                sgVectorClear(psp->center);
                psp->radius = EnemyObjCharaScale(obj) * ATTACK_RADIUS;
                if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                    EnemyBattleAttackEnd(obj, 0);
                    ew->attack_kind = BAK_NOTHING;
                }
                break;
            }
        }
        if (ew->attack_kind && frame >= 29) {
            EnemyBattleAttackEnd(obj, 0);
            ew->attack_kind = BAK_NOTHING;
        }
        if (EnemyAnimeIsEndSoon(obj, 0.5f)) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjSetStep(obj, EN_TWN_STEP_CAUTION);
        }
        break;
    }

    frame = EnemyAnimeNowFrame(obj);
    d = sgMathAngleRegulateF(EnemyPlayerDirection(obj, ew->target_player) - EnemyQuatToAngle(rot));
    if (frame < 2) {
        r = 0.0f;
    } else if (frame < 22) {
        r = dt * RAD(270);
    } else {
        r = dt * RAD(180);
        r = sgMathClampF(d, -r, r);
    }
    sgQuatFromAxisAngle(trot, sg_vector_unit_y, r);
    sgQuatMul(rot, rot, trot);
    EnemyObjSetCharaRot(obj, rot);
}

/* ---------------------------------------------------------------- flight */

/* Picks a hiding place: more than 5 m from the player, with a wall between him and it. After 100 tries it takes the last one, good or not. */
// XBOX 0x000c9110 PC 0x004c5aa0
static void set_escape_point(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float *ppos;
    sgVec4 tpos;
    EnemyMeasureResult mres;
    int i;
    int p;

    ew = EnemyObjWork(obj);
    ppos = EnemyGetPlayerEyePos(ew->target_player);
    p = EnemyGetPartitionInScene(EnemyObjCharaCenterPos(obj));
    for (i = 0; i < 100; i++) {
        EnemyGetRandomPointInPassage(tpos, METER(0.5f));
        if (!EnemyMeasureFloor(&mres, tpos)) continue;
        tpos[1] = mres.pos[1] - METER(0.2f);
        if (EnemyGetPartitionInScene(tpos) == p && EnemyMeasureTargetDistXZ(ppos, tpos) > METER(5.0f) &&
            EnemyClCheckHitOnlyWall(0, ppos, tpos)) break;
    }
    sgVectorCopy(ew->target_pos, tpos);
}

/* Runs to a hiding place and gets 10 health there. On the way it still attacks the player if he is within reach in front of it, or within 2 m
   behind it. It gives up a place that it has not reached after ten seconds.
   MATCH: whether 4 bytes of this function come out right depends on how many declarations stand before it
   (docs/xbox/open-functions.md, "Ties"). */
// XBOX 0x000cba60 PC 0x004c84d0
static void EnemyTwinsControlEscape(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    float dt;
    float d;
    float r;
    float f;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerEyePos(ew->target_player);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        EnemyTwinsAnimeSet(obj, EN_TWN_ANM_RUN);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case ESCAPE_PICK_PLACE:
        set_escape_point(obj);
        EnemySearchPathReset(ew->search);
        ew->timer = 10.0f;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case ESCAPE_RUN:
        if (!search_path(obj, tpos)) {
            EnemyObjSetStep(obj, EN_TWN_STEP_WANDER);
            break;
        }
        r = dt * RAD(90);
        if (EnemyClCheckLastCollideMap(obj)) r *= 4.0f;
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, r);
        EnemyObjSetCharaRot(obj, rot);
        ew->timer -= dt;

        f = EnemyAnimeFrameRatio(obj);
        if ((f > 0.4f && f < 0.5f) || f > 0.9f) {
            sgVector3Sub(vec, ppos, pos);
            vec[1] = 0.0f;
            d = EnemyCalcDirDiff(vec, rot);
            r = sgSquareSum2(vec[0], vec[2]);
            if (r < square(EnemyObjCharaScale(obj) * ATTACK_DIST) && d > COS45 && EnemyTwinsCanAttack(obj)) {
                EnemyObjSetStep(obj, EN_TWN_STEP_ATTACK);
            } else if (r < square(EnemyObjCharaScale(obj) * METER(2.0f)) && d < 0.0f && EnemyTwinsCanAttack(obj)) {
                EnemyObjSetStep(obj, EN_TWN_STEP_BACK_ATTACK);
            } else if (EnemyMeasureTargetDistXZ(ew->target_pos, pos) < 120.0f) {                 /* it is there: 60 cm */
                if (r > square(METER(10.0f)) || EnemyClCheckHitOnlyWall(0, ppos, pos)) {
                    EnemyTwinsAnimeSet(obj, EN_TWN_ANM_LOOK);
                    EnemySoundCallT(obj, SE_TWN_POINT);
                    EnemyBattleAddHP(obj, 10.0f);
                    EnemyObjNextSubStep(obj);
                } else {                    /* he can see it here: look for another place */
                    EnemyObjPrevSubStep(obj);
                }
            } else if (ew->timer <= 0.0f) {
                EnemyObjSetStep(obj, EN_TWN_STEP_CAUTION);
            }
        }

        EnemyQuatToVectorZ(vec, rot);
        sgVector3Scale(vec, vec, dt * ew->move_speed * METER(5.0f));
        EnemyClAddMove(obj, vec);
        break;
    case ESCAPE_LOOK:                       /* looks round, then wanders again */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_TWN_STEP_WANDER);
        break;
    }
}

/* ---------------------------------------------------------------- hurt, down, dead */

/* Starts the animation for a hit and adds its push to hitback. Some weapons knock it down at once, most of them only when its endurance is
   used up, and the spray never. Returns the sub step that goes with the animation, DAMAGE_... */
// XBOX 0x000cbe10 PC 0x004c8880
static int set_damage_anime(sfObj *obj, EnemyBattleDamage *bd)
{
    EnemyTwinsWork *ew;
    EnemyTwinsAnime anime;
    sgVec4 dir;
    sgVec4 rrot;
    int down;
    int d;
    int nextstep;

    ew = EnemyObjWork(obj);
    sgVector3Scale(dir, bd->dir, bd->shock);
    sgVector3Add(ew->hitback, ew->hitback, dir);
    sgQuatConjugate(rrot, EnemyObjCharaRot(obj));
    sgQuatMulVector(dir, rrot, bd->dir);
    down = EnemyBattleEndurance(obj) <= 0.0f;
    d = dir[2] <= 0.0f ? 0 : 1;             /* 0: hit from the front, 1: from behind. The animations come in such pairs */
    anime = d + EN_TWN_ANM_DMP1;
    nextstep = DAMAGE_STAGGER;
    switch (bd->type) {
    case BDT_GUN: case BDT_PIPE: case BDT_BAT: case BDT_CLUB: case BDT_CUTTER: case BDT_CUTTER_ST: case BDT_BOTTLE: case BDT_BOTTLE_ST:
    case BDT_SMALL:
        if (!down) break;
        anime = d + EN_TWN_ANM_XXP1;
        nextstep = DAMAGE_FALL;
        break;
    case BDT_PIPE_ST: case BDT_BAT_ST: case BDT_CLUB_ST: case BDT_SCOOP: case BDT_HATCHET:
        if (!down) {
            anime = d + EN_TWN_ANM_DMS1;
            break;
        }
        anime = d + EN_TWN_ANM_XXS1;
        nextstep = DAMAGE_FALL;
        break;
    case BDT_PICK: case BDT_STUNGUN:
        anime = d + EN_TWN_ANM_XXP1;
        nextstep = DAMAGE_FALL;
        break;
    case BDT_REVOLVER: case BDT_SCOOP_ST: case BDT_HATCHET_ST: case BDT_PICK_ST:
        anime = d + EN_TWN_ANM_XXS1;
        nextstep = DAMAGE_FALL;
        break;
    case BDT_CHAINSAW: case BDT_CHAINSAW_ST:
        nextstep = DAMAGE_CHAINSAW;
        break;
    default:
        if (bd->kind == BAK_PLAYER_SPRAY) {
            anime = d + EN_TWN_ANM_DMP1;
            nextstep = DAMAGE_SPRAY;
        }
        break;
    }
    EnemyTwinsAnimeSet(obj, anime);
    switch (nextstep) {
    case DAMAGE_STAGGER:
        EnemyAnimeSetSpeed(obj, sgMathRandFs() * 0.3f + 1.0f);
        break;
    case DAMAGE_FALL:
        EnemyAnimeSetSpeed(obj, sgMathRandFs() * 0.2f + 1.0f);
        break;
    }
    return nextstep;
}

/* It has been hit: staggers, or falls. */
// XBOX 0x000cbf60 PC 0x004c8a20
static void EnemyTwinsControlDamage(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float dt;
    int fr;
    EnemyBattleDamage bd;
    int nextstep;

    dt = EnemySecondPerFrame();
    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyTwinsSetDamageCommand(obj);
        ew->first_pose = 0;
        EnemyBattleDamageSynthesize(&bd, obj);
        EnemyBattleReduceHP(obj, bd.damage);
        EnemyTwinsDamageSoundCall(obj, &bd);
        nextstep = set_damage_anime(obj, &bd);
        if (nextstep == DAMAGE_FALL && EnemyClCheckStairs(EnemyObjTargetPos(obj), 0)) nextstep = DAMAGE_STAIRS;
        EnemyObjSetSubStep(obj, nextstep);
        break;
    case DAMAGE_STAGGER:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_TWN_STEP_WANDER);
        break;
    case DAMAGE_FALL:                       /* fr: the frame in which it hits the ground */
        fr = 0;
        switch (EnemyObjAnimeNum(obj)) {
        case EN_TWN_ANM_XXP1: case EN_TWN_ANM_XXS1: fr = 43; break;
        case EN_TWN_ANM_XXP2: case EN_TWN_ANM_XXS2: fr = 46; break;
        }
        if (fr && EnemyAnimeIsOverFrame(obj, fr)) EnemySoundCallTX(obj, SE_TWN_FALL);
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_TWN_STEP_DOWN);
        break;
    case DAMAGE_CHAINSAW:                   /* shakes until its endurance is used up or timer reaches half a second.
                                               BUG (original): timer is not set to 0 first, so it starts from what the last step left in it */
        if (EnemyBattleEndurance(obj) <= 0.0f) {
            EnemyTwinsAnime anime = EnemyObjAnimeNum(obj);
            if (anime >= EN_TWN_ANM_DMP1 && anime <= EN_TWN_ANM_DMS2) EnemyTwinsAnimeSet(obj, anime + EN_TWN_ANM_XXP1 - EN_TWN_ANM_DMP1);
            EnemyObjSetSubStep(obj, DAMAGE_FALL);
        } else if ((ew->timer += dt) >= 0.5f) {
            EnemyObjSetSubStep(obj, DAMAGE_STAGGER);
        } else if (EnemyObjAnimeNum(obj) != EN_TWN_ANM_DMP1 || EnemyObjAnimeNum(obj) != EN_TWN_ANM_DMP2 || EnemyAnimeFrameRatio(obj) > 0.5f) {
            /* BUG (original): with || in place of && one of the first two is always true, so the animation starts again in every frame */
            sgVec4 vec;
            sgVector3Sub(vec, EnemyGetPlayerPos(ew->target_player), EnemyObjCharaPos(obj));
            vec[1] = 0.0f;
            EnemyTwinsAnimeSet(obj, (EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj)) < 0.0f ? 1 : 0) + EN_TWN_ANM_DMP1);
        }
        break;
    case DAMAGE_SPRAY:
        if (EnemyAnimeIsOverFrame(obj, 26)) EnemyBattleIgnoreLastDamageID(obj);
        if (EnemyAnimeIsEndSoon(obj, 0.2f)) EnemyObjSetStep(obj, EN_TWN_STEP_ESCAPE);
        break;
    case DAMAGE_STAIRS:
        if (EnemyAnimeFrameRatio(obj) > 0.5f) EnemyObjSetStep(obj, EN_TWN_STEP_DOWN);
        break;
    }

    {                                       /* the hit moves it: by sp in all, spread over the frames sf to ef */
        int sf;
        int ef;
        int f;
        float sp;
        sgVec4 vec;
        ef = 0;
        f = EnemyAnimeNowFrame(obj);
        switch (EnemyObjAnimeNum(obj)) {
        case EN_TWN_ANM_XXS1:
            if (f > 20) {
                sf = 30;
                ef = 40;
                sp = METER(1.0f);
                break;
            }
            /* fall through */
        case EN_TWN_ANM_DMS1:
            sf = 0;
            ef = 10;
            sp = -METER(1.0f);
            break;
        case EN_TWN_ANM_DMS2:
            sf = 0;
            ef = 10;
            sp = METER(1.0f);
            break;
        case EN_TWN_ANM_XXS2:
            if (f < 20) {
                sf = 0;
                ef = 10;
                sp = METER(1.0f);
                break;
            }
            /* fall through */
        case EN_TWN_ANM_XXP1:
        case EN_TWN_ANM_XXP2:
            sf = 30;
            ef = 40;
            sp = METER(1.0f);
            break;
        }
        if (ef && f >= sf && f < ef) {
            EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
            sgVector3Scale(vec, vec, sp * dt * 30.0f / itof(ef - sf));
            EnemyClAddMove(obj, vec);
        }
    }
}

/* It lies on the ground. With health left it gets up after a while, though never while the player is attacking it; without, it bleeds and dies.
   If it fell on a staircase it slides down instead and loses health, and at the bottom it simply walks on, even if it has none left. */
// XBOX 0x000cc2f0 PC 0x004c8db0
static void EnemyTwinsControlDown(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    float dt;
    EnemyMeasureResult mres;

    ew = EnemyObjWork(obj);
    pos = EnemyObjTargetPos(obj);
    dt = EnemySecondPerFrame();

    if (EnemyObjSubStep(obj) == DOWN_SLIDE && !EnemyClCheckStairs(EnemyObjTargetPos(obj), vec)) {        /* it has slid to the end of the stairs */
        EnemyObjSetCenterHeight(obj, METER(0.8f));
        if (EnemyClStickFloor(obj)) {
            sgVectorCopy(tpos, pos);
            sgVector3Scale(vec, sg_vector_unit_y, dt * 1960.0f);          /* 9.8 m a second: gravity, taken as a speed */
            EnemyClCheckRepelWall(tpos, METER(1.0f), vec, EN_CL_POLY_ANY);
            sgVector3Sub(vec, tpos, pos);
            EnemyClAddMoveDirect(obj, vec);
        } else {                            /* BUG (original): tpos gets no value here, but it is used below */
            EnemyObjSetCenterHeight(obj, METER(0.6f));
        }
        if (EnemyMeasureFloor(&mres, tpos)) {
            sgVu0QuatAdjustToNormal(rot, EnemyObjCharaRot(obj), mres.normal);
            EnemyObjSetCharaRotByCenter(obj, rot);
        }
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyObjSetStep(obj, EN_TWN_STEP_INIT);
        EnemyObjSetSubStep(obj, ENEMY_SUB_STEP_BEGIN);
        return;
    }

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        EnemyClMovePartChangeSize(obj, METER(0.5f));
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        if (EnemyClCheckStairs(pos, vec)) goto stairs;
        if (EnemyBattleHP(obj) <= 0.0f) {
            EnemyObjGetCharaBonePos(obj, TWN_BONE_CHEST, tpos);
            EnemyEffectSetBloodPool(tpos, METER(1.0f));
            ew->timer = (sgMathRandF() + 1.0f) * 5.0f;
            EnemyObjSetSubStep(obj, DOWN_DIE);
            break;
        }
        /* how long it lies before it gets up; struggling sets a new time */
        if (EnemyBattleLastHitKind(obj) == BAK_PLAYER_STUNGUN) ew->timer = sgMathRandF() * 7.0f + 3.0f;
        else if (EnemyBattleEndurance(obj) > 0.0f) ew->timer = sgMathRandF();
        else ew->timer = (sgMathRandF() + 1.0f) * 3.0f;
        EnemyTwinsAnimeSet(obj, EN_TWN_ANM_DNT);
        EnemyObjSetSubStep(obj, DOWN_LIE);
        break;
    case DOWN_LIE:
        if (EnemyClCheckStairs(pos, vec)) {
stairs:
            EnemyTwinsSoundStop(obj);
            EnemyClSetType(obj, EN_CL_TYPE_THROUGH_CHARA);
            EnemyTwinsAnimeSet(obj, EN_TWN_ANM_ROT);
            ew->timer = 0.0f;
            sgVu0QuatAdjustToNormal(rot, EnemyObjCharaRot(obj), vec);
            EnemyObjSetCharaRotByCenter(obj, rot);
            EnemyObjSetCenterHeight(obj, METER(0.6f));
            EnemyObjSetSubStep(obj, DOWN_SLIDE);
        } else if ((ew->timer -= dt) <= 0.0f && EnemyIsPlayerAttacking(ew->target_player, obj) != EN_FIGHT_THIS) {
            EnemyTwinsSoundStop(obj);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            EnemyTwinsAnimeSet(obj, EN_TWN_ANM_UP);
            EnemyObjSetSubStep(obj, DOWN_GET_UP);
        } else if (sgMathRandF() < 0.01f) {
            EnemyTwinsAnimeSet(obj, EN_TWN_ANM_ROT);
            if (EnemyObjSoundNumber(obj) != SE_TWN_STRUGGLE) EnemySoundCallT(obj, SE_TWN_STRUGGLE);
            EnemyObjSetSubStep(obj, DOWN_STRUGGLE);
        }
        break;
    case DOWN_STRUGGLE:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyTwinsAnimeSet(obj, EN_TWN_ANM_DNT);
            ew->timer = sgMathRandF() * 5.0f + 1.0f;
            EnemyObjSetSubStep(obj, DOWN_LIE);
        }
        break;
    case DOWN_GET_UP:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDTwinsRevival, obj);
        break;
    case DOWN_DIE:                          /* when its time is over, or at the second finishing attack */
        if ((ew->timer -= dt) <= 0.0f || ew->finish_count >= 2) {
            EnemyObjFlagReset(obj, ENEMY_FLAG_BLOOD_ENABLE);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
            EnemyBattleKilledCountUpByLastHitKind(obj);
            EnemyObjSetStep(obj, EN_TWN_STEP_DEAD);
        }
        break;
    case DOWN_SLIDE:                        /* loses 10 health every half second. vec: the slope, from EnemyClCheckStairs above */
        if ((ew->timer -= dt) <= 0.0f) {
            /* one place in the past world: it loses all its health. Never happens, as EnemyClCheckStairs always returns 0 in that scene */
            if (EnemyNowStage() == GAME_STAGE_PAST_HOME && EnemyNowScene() == SCENE_CM12_CORRIDOR && pos[1] > 0.0f && pos[2] < METER(22.5f)) {
                EnemyBattleReduceHP(obj, EnemyBattleHP(obj));
                ew->timer = 0.5f;
                EnemyObjNextSubStep(obj);
            } else {
                EnemySoundCallT(obj, SE_TWN_DAMAGE);
                EnemyBattleReduceHP(obj, 10.0f);
                EnemyAnimeSetFrame(obj, 0);
                if (vec[1] < 0.0f) vec[1] = 0.0f;
                sgVectorNormalize(vec, vec);
                sgVector3Scale(ew->hitback, vec, METER(1.0f));
                ew->timer = 0.5f;
            }
        }
        break;
    case DOWN_LOST:                         /* dead for good (EnemyManageFlagSet); only the lines above lead here, so never */
        if ((ew->timer -= dt) <= 0.0f) {
            EnemySoundCallT(obj, SE_TWN_DIE);
            EnemyObjFlagReset(obj, ENEMY_FLAG_BLOOD_ENABLE);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
            EnemyBattleKilledCountUpByLastHitKind(obj);
            EnemyManageFlagSet(EnemyNowStage(), EnemyObjSerial(obj));
            EnemyObjSetStep(obj, EN_TWN_STEP_DEAD);
        }
        break;
    }
}

// XBOX 0x000c91e0 PC 0x004c5b80
static void EnemyTwinsControlDead(sfObj *obj)
{
    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemyClDestruct(obj);
        EnemyObjSetSubStep(obj, DEAD_LIE);
    }
}

/* The twin in a prison cell while Henry looks in through the peephole (see GameObjSetSceneOnlyEnemy). It only stands there, and disappears when
   he stops looking. */
// XBOX 0x000cc9e0 PC 0x004c94f0
static void EnemyTwinsControlEvent(sfObj *obj)
{
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_EVENT);
        EnemyTwinsAnimeSet(obj, EN_TWN_ANM_NT);
        EnemyClDestruct(obj);
        EnemyObjNextSubStep(obj);
        break;
    case EVENT_STAND:
        break;
    }
    if (EnemyCheckEventHappen(ENEMY_EVENT_PEEP_END)) EnemyObjCommitSuicide(obj);
}

static void EnemyTwinsControlTest(sfObj *obj) {}

/* ---------------------------------------------------------------- what the steps share */

/* Returns 1 if it may attack now: its own pause is over, there is no wall in between, the player can be attacked at all, and no twin nearby has
   struck or jumped within the last second. Not every attack asks this first. */
// XBOX 0x000c9210 PC 0x004c5bb0
static int EnemyTwinsCanAttack(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float *pos;
    float *ppos;

    ew = EnemyObjWork(obj);
    if (ew->attack_timer > 0.0f) return 0;
    pos = EnemyObjTargetPos(obj);
    ppos = EnemyGetPlayerEyePos(ew->target_player);
    if (EnemyClCheckHitOnlyWall(0, pos, ppos) || !EnemyMayAttackPlayer(ew->target_player)) return 0;
    return !EnemyCommunicationSearch(ENEMY_KIND_TWINS, ENEMY_COM_ATTACK, pos);
}

/* After a strike or a jump: no twin within 10 m may attack for a second, itself included, and this one not for attack_wait. */
// XBOX 0x000c9280 PC 0x004c5c20
static void EnemyTwinsSetAttackWait(sfObj *obj)
{
    EnemyTwinsWork *ew;
    EnemyCommunicationSet(obj, ENEMY_KIND_TWINS, ENEMY_COM_ATTACK, EnemyObjTargetPos(obj), METER(10.0f), 1.0f);
    ew = EnemyObjWork(obj);
    ew->attack_timer = attack_wait[EnemyActionLevelNow()];
}

/* Tells everybody within 20 m, for a second, that it has been hurt. Only twins listen. */
static void EnemyTwinsSetDamageCommand(sfObj *obj)
{
    EnemyCommunicationSet(obj, ENEMY_KIND_TWINS, ENEMY_COM_DAMAGE, EnemyObjTargetPos(obj), METER(20.0f), 1.0f);
}

/* Lighting, then everything that moves it: the push of the hits, which fades quickly, the floor, and gravity. */
// XBOX 0x000c92c0 PC 0x004c5c60
static void EnemyTwinsHitCheck(sfObj *obj)
{
    EnemyTwinsWork *ew;
    float dt;
    float rdt;
    sgVec4 vec;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    if (EnemySetLightingOffByFloor(obj)) EnemySetLightingOffBySphereHit(obj, METER(1.5f));

    if (EnemyObjCollisionData(obj)) {       /* none if it is dead or behind the peephole */
        /* The push. At 30 frames a second hitback moves the twin by half of its length in each frame, and then loses about a quarter: EnemyReverseDT
           is 30/31, and rdt its eighth power. If nothing stops the twin, that makes about 2.2 times the push in all */
        rdt = EnemyReverseDT(); rdt *= rdt; rdt *= rdt; rdt *= rdt;
        sgVector3Scale(vec, ew->hitback, dt * 15.0f);
        EnemyClAddMove(obj, vec);
        sgVector3Scale(ew->hitback, ew->hitback, rdt);
        if (EnemyObjStep(obj) == EN_TWN_STEP_DOWN && EnemyObjSubStep(obj) >= DOWN_SLIDE) EnemyClFreeFall(obj);
        else if (EnemyClStickFloor(obj)) EnemyClFreeFall(obj);
        EnemyClExecMoveCenter(obj);
    }
}

/* Starts an animation with the blending, the sounds of its hands and the speed that go with it. */
// XBOX 0x000c93b0 PC 0x004c5d60
static void EnemyTwinsAnimeSet(sfObj *obj, EnemyTwinsAnime anime)
{
    EnemyTwinsWork *ew;
    EnemyFootStepsData *pfs;
    int old_anime;
    int cf;
    float s;

    ew = EnemyObjWork(obj);
    old_anime = EnemyObjAnimeNum(obj);
    cf = anime != old_anime;
    switch (anime) {
    case EN_TWN_ANM_ATT1:
        if (cf) {
            EnemyAnimeSetInterWithTime(obj, anime, 0.8f);
            break;
        }
        /* fall through */
    case EN_TWN_ANM_ATT2:
    case EN_TWN_ANM_ATT3:
        if (!cf) EnemyObjSetAnimeNum(obj, ANIME_RESTART);          /* a number no animation has: the same one starts again */
        EnemyAnimeSetInterWithTime(obj, anime, 0.1f);
        break;
    case EN_TWN_ANM_DMP1: case EN_TWN_ANM_DMP2: case EN_TWN_ANM_DMS1: case EN_TWN_ANM_DMS2:
    case EN_TWN_ANM_XXP1: case EN_TWN_ANM_XXP2: case EN_TWN_ANM_XXS1: case EN_TWN_ANM_XXS2:
        EnemyAnimeSetForce(obj, anime);
        break;
    case EN_TWN_ANM_ROT:
        if (old_anime >= EN_TWN_ANM_DMP1 && old_anime <= EN_TWN_ANM_XXS2) {
            EnemyAnimeSet(obj, anime);
            break;
        }
        if (!cf) EnemyObjSetAnimeNum(obj, ANIME_RESTART);
        EnemyAnimeSetInterWithTime(obj, anime, 0.1f);
        break;
    default:
        EnemyAnimeSet(obj, anime);
        break;
    }

    if (cf) {
        pfs = 0;
        switch (anime) {
        case EN_TWN_ANM_WLK: pfs = (EnemyFootStepsData *)&fs_wlk; break;
        case EN_TWN_ANM_RUN: pfs = (EnemyFootStepsData *)&fs_run; break;
        }
        EnemyAnimeSetFootStepsData(obj, pfs);
    }

    s = 1.0f;
    switch (anime) {
    case EN_TWN_ANM_DMP1: case EN_TWN_ANM_DMP2: case EN_TWN_ANM_DMS1: case EN_TWN_ANM_DMS2:
    case EN_TWN_ANM_XXP1: case EN_TWN_ANM_XXP2: case EN_TWN_ANM_XXS1: case EN_TWN_ANM_XXS2: case EN_TWN_ANM_ROT:
        s += sgMathRandFs() * 0.2f;
        break;
    case EN_TWN_ANM_TURN: case EN_TWN_ANM_ATT1:
        s += sgMathRandF() * 0.5f;
        break;
    case EN_TWN_ANM_WLK: case EN_TWN_ANM_RUN:
        if (cf) ew->move_speed = 0.0f;
        break;
    }
    EnemyAnimeSetSpeed(obj, s);
}

// XBOX 0x000c9530 PC 0x004c5ee0
static void EnemyTwinsDamageSoundCall(sfObj *obj, EnemyBattleDamage *bd)
{
    if (!EnemyBattleDamageSoundType(bd->kind)) EnemySoundCallTR(obj, SE_TWN_DAMAGE_S, 1.0f);
    else if (EnemyBattleHP(obj) > 0.0f) EnemySoundCallT(obj, SE_TWN_DAMAGE);
    else EnemySoundCallFinishT(obj, SE_TWN_DIE);
}

// XBOX 0x000c9590 PC 0x004c5f40
static void EnemyTwinsSoundStop(sfObj *obj)
{
    if (EnemyObjSoundNumber(obj) == SE_TWN_STRUGGLE) {
        EnemySoundStop(EnemyObjSoundNumber(obj), EnemyObjSoundSlot(obj));
        EnemyObjSetSoundNumber(obj, 0, -1);
    }
}

/* Runs at the player (DASH) as soon as it notices him. It sees him within 15 m and 60 degrees to either side. Without seeing him it
   notices him within 5 m, 7.5 m if he runs, and 10 m if a twin or a Buzz near it has just been hurt. */
// XBOX 0x000c95d0 PC 0x004c5f80
static void EnemyTwinsSetFindPlayer(sfObj *obj)
{
    EnemyTwinsWork *ew;
    EnemySenseData *es;
    float *pos;

    ew = EnemyObjWork(obj);
    es = ew->player_check;
    es->pos = pos = EnemyObjCharaCenterPos(obj);
    es->rot = EnemyObjCharaRot(obj);
    es->dist_limit = METER(15.0f);
    if (EnemyCommunicationSearch(ENEMY_KIND_ALL, ENEMY_COM_DAMAGE, pos)) es->dist_limit2 = METER(10.0f);
    else if (EnemyIsPlayerRunning(ew->target_player)) es->dist_limit2 = METER(7.5f);
    else es->dist_limit2 = METER(5.0f);
    es->angle_limit = RAD(60);
    es->check_height = METER(0.8f);
    es->type = EN_SENSE_TYPE_SIGHT_OF_PLAYER;
    es->player = ew->target_player;
    EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, EN_TWN_STEP_DASH);
}

/* Registers what a hit will do to it in this frame. As a rule that is the step DAMAGE. While it gets up a hit only makes a sound, and while it
   is hurt already or lies on the ground one of the two functions below takes it. */
// XBOX 0x000cccf0 PC 0x004c9800
static void EnemyTwinsSetEventDamageCheck(sfObj *obj)
{
    switch (EnemyObjStep(obj)) {
    case EN_TWN_STEP_DAMAGE:
        EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDTwinsAdditionalDamage, obj);
        break;
    case EN_TWN_STEP_DOWN:
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_RISE) {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDBattleDamageRefrect, obj);
        } else {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDTwinsAdditionalDamageDown, obj);
        }
        break;
    default:
        EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_TWN_STEP_DAMAGE);
        break;
    }
}

/* Hit again while it still reacts to the last hit. If it is falling, it only loses health. */
// XBOX 0x000cca60 PC 0x004c9570
static void EnemyEDTwinsAdditionalDamage(void *obj, int result)
{
    EnemyBattleDamage bd;
    int nextstep;

    EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    EnemyBattleReduceHP(obj, bd.damage);
    if (EnemyObjSubStep(obj) == DAMAGE_FALL || EnemyObjSubStep(obj) == DAMAGE_STAIRS) return;
    EnemyTwinsSoundStop(obj);
    EnemyTwinsDamageSoundCall(obj, &bd);
    nextstep = set_damage_anime(obj, &bd);
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    if (nextstep == DAMAGE_FALL && EnemyClCheckStairs(EnemyObjTargetPos(obj), 0)) nextstep = DAMAGE_STAIRS;
    EnemyObjSetSubStep(obj, nextstep);
}

/* Hit while it lies on the ground. A finishing attack takes all the health it has left. */
// XBOX 0x000c9680 PC 0x004c6020
static void EnemyEDTwinsAdditionalDamageDown(void *obj, int result)
{
    EnemyTwinsWork *ew;
    EnemyBattleDamage bd;
    sgVec4 pos;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    if (BattleAttackIsFinish(bd.kind)) {
        bd.damage = EnemyBattleHP(obj);
        ew->finish_count++;
    }
    EnemyBattleReduceHP(obj, bd.damage);
    EnemyTwinsSoundStop(obj);
    EnemyTwinsDamageSoundCall(obj, &bd);
    EnemyTwinsAnimeSet(obj, EN_TWN_ANM_ROT);
    if (EnemyObjSubStep(obj) == DOWN_DIE) { /* that takes a little longer now */
        ew->timer += sgMathRandF() * sgMathRandF() * 3.0f;
    } else if (EnemyBattleHP(obj) <= 0.0f) {
        EnemyObjGetCharaBonePos(obj, TWN_BONE_CHEST, pos);
        EnemyEffectSetBloodPool(pos, METER(1.0f));
        ew->timer = sgMathRandF() * 3.0f + 1.0f;
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyObjSetSubStep(obj, DOWN_DIE);
    }
}

/* It has got up: 10 health, and off it goes. */
// XBOX 0x000c9820 PC 0x004c61d0
static void EnemyEDTwinsRevival(void *obj, int result)
{
    EnemyBattleAddHP(obj, 10.0f);
    EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
    EnemyObjSetCenterHeight(obj, METER(0.8f));
    EnemyObjSetTargetHeight(obj, METER(1.0f));
    EnemyObjSetStep(obj, EN_TWN_STEP_WANDER);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
