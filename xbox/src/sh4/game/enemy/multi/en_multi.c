/* sh4/game/enemy/multi/en_multi.c: MULTI, the ordinary ghosts. What all ghosts have in common is told at the top of en_ghost.h; this file is the
   pattern for the others.

   One floats about (WANDER) and follows the player as soon as it notices him (CHASE), if need be through walls (THROUGH_WALL, CHASE_IN_WALL,
   APPEAR_FROM_WALL). It comes faster while he looks away. Close to him it seizes him by the heart (ATTACK), or bites him if it is very near
   (ATTACK2). After that it goes round to his back for the next attack (ROUND) or stays away from him for a while (LEAVE). A hit makes it back away
   (DAMAGE, ESCAPE) or fall (DOWN); it always gets up again, unless a sword pins it down (FINISHED). Something holy keeps it down for much longer
   (EXORCISM_DOWN).

   EnemyMultiHandle is called in every frame and runs one step from multi_jump_table (EnemyMultiStep in en_multi.h); each step decides what comes
   next. What can interrupt a step (it is hit, it sees him, its animation is over) is registered with en_eventdrive.c in each frame and tested
   before the next one; the functions EnemyEDMulti... are what happens then. Only candles and the medallion change the step directly
   (EnemyMultiCheckExorcismDamage).

   EnemyObjType, 0 to 3, is the model; type 1 is a little bigger. The tables of the scenes place the same ghost (GHOST_ID) in several scenes: it is
   wherever the game remembers it. None is placed in the water prison, so what is here for that stage is never used. */
#include "gamemain.h"           /* GAME_STAGE_... */
#include "en_multi.h"
#include "en_hit_effect.h"
#include "player.h"
#include "sys_sound.h"          /* SE_GHOST_... */

/* bones */
enum { MULTI_BONE_BODY = 8, MULTI_BONE_CHEST = 9, MULTI_BONE_HEAD = 0xb, MULTI_BONE_HAND = 0x10 };

#define FLOAT_HEIGHT METER(0.9f)                        /* its middle floats this high above the floor, at full size ... */
#define NORMAL_HEIGHT (-FLOAT_HEIGHT)                   /* ... and as EnemyGhostCommonResetHeight wants it: y points down */
#define CHEST_HEIGHT METER(-1.0f)                       /* from Henry's feet: the way to him is tested at this height */
#define BODY_SIZE 80.0f                                 /* 40 cm: radius of the ball it bumps into others with; also the height of its middle when
                                                           it lies */
#define BODY_SIZE_SEIZE 120.0f                          /* the same while it holds him */

/* EnemyParameterAttackPoint: which of its numbers */
#define ATTACK_POINT_SEIZE 1                            /* ATTACK, by the heart */
#define ATTACK_POINT_BITE  2                            /* ATTACK2 */

/* how it moves in this frame: in WANDER ... */
#define WANDER_MOVE_ON   0                              /* toward target */
#define WANDER_MOVE_NONE 1
#define WANDER_MOVE_BACK 2
/* ... and in CHASE */
#define CHASE_MOVE_TURN  0                              /* turns to him and goes forwards */
#define CHASE_MOVE_NONE  1
#define CHASE_MOVE_AHEAD 2                              /* forwards, as it is turned already */
#define CHASE_MOVE_BACK  3

/* sub steps (EnemyObjSubStep), named after their step; those of DAMAGE: EnemyMultiSubStepDamage. EnemyObjNextSubStep and ...PrevSubStep go to the
   number after and before. THROUGH_WALL (but for THROUGH_INSIDE), CHASE_IN_WALL and APPEAR_FROM_WALL have those of en_ghost_common_control.c */
#define INIT_AT_POINT         1                         /* never: begins at a ghost point (EnemyMultiConstruct), but no MULTI is placed so */
#define WANDER_CHOOSE         1
#define WANDER_FORWARDS       2
#define WANDER_STAY           3
#define WANDER_BACKWARDS      4
#define CHASE_STRAIGHT        1
#define CHASE_STAY            2
#define CHASE_BACKWARDS       3
#define CHASE_PATH            4
#define CHASE_ROUND_ROOM      5                         /* never used: only for a round room of the water prison */
#define CHASE_HEIGHT          6
#define CHASE_TO_SHAFT        7                         /* these two: IS_SHAFT_SCENE */
#define CHASE_SHAFT           8
#define RISE_GO               1
#define RISE_WAIT             2
#define ATTACK_REACH          1                         /* these four also of ATTACK2 */
#define ATTACK_HOLD           2
#define ATTACK_LET_GO         3
#define ATTACK_MISSED         4
#define LEAVE_TO_HIS_BACK     1
#define LEAVE_STRAIGHT        2
#define LEAVE_BACKWARDS       3
#define PUSH_FLINCH           1
#define PUSH_END              2
#define ESCAPE_BACKWARDS      1
#define ROUND_GO              1
#define THROUGH_INSIDE        999                       /* it is in the wall */
#define DOWN_LIE              1
#define DOWN_RISE             2                         /* too late for the sword */
#define DOWN_GET_UP           3
#define DOWN_REMEMBERED       98                        /* these two begin the step: it lay here already ... */
#define DOWN_RELEASED         99                        /* ... or the sword has been pulled out */
#define EXORCISM_FALL         1
#define EXORCISM_LIE          2
#define EXORCISM_RISE         3                         /* like DOWN_RISE */
#define EXORCISM_GET_UP       4
#define FINISHED_WRITHE       1
#define FINISHED_LIE          2
#define FINISHED_FIRST_SECOND 3                         /* after FINISHED_NOW: a second later it writhes for the first time */
#define FINISHED_NOW          99                        /* begins the step: he has just begun to pin it down. ..._BEGIN: it is pinned down already */
#define EVENT_HOLD_KEY        1

static void EnemyMultiSwing(sfObj *obj);
static void EnemyMultiAnimeSet(sfObj *obj, int anime);
static void EnemyMultiAnimeSpeedControl(sfObj *obj);
static void EnemyMultiMoveSpeedControl(sfObj *obj);
static void EnemyMultiRecover(sfObj *obj);
static void EnemyMultiMoveSound(sfObj *obj);
static void EnemyMultiControl(sfObj *obj);
static void EnemyMultiControlInit(sfObj *obj);
static void EnemyMultiControlWander(sfObj *obj);
static void EnemyMultiControlChase(sfObj *obj);
static void EnemyMultiControlRise(sfObj *obj);
static void EnemyMultiControlAttack(sfObj *obj);
static void EnemyMultiControlAttack2(sfObj *obj);
static void EnemyMultiControlLeave(sfObj *obj);
static void EnemyMultiControlThroughWall(sfObj *obj);
static void EnemyMultiControlChaseInWall(sfObj *obj);
static void EnemyMultiControlAppearFromWall(sfObj *obj);
static void EnemyMultiControlPush(sfObj *obj);
static void EnemyMultiControlDamage(sfObj *obj);
static void EnemyMultiControlEscape(sfObj *obj);
static void EnemyMultiControlRound(sfObj *obj);
static void EnemyMultiControlDown(sfObj *obj);
static void EnemyMultiControlExorcismDown(sfObj *obj);
static void EnemyMultiControlFinished(sfObj *obj);
static void EnemyMultiControlEvent(sfObj *obj);
static void EnemyMultiSetExtentDamage(sfObj *obj);
static void EnemyMultiCheckExorcismDamage(sfObj *obj);
static void EnemyMultiSetAttackCommand(sfObj *obj, float timer);
static void EnemyMultiSetEventPlayerCheck(sfObj *obj);
static void EnemyMultiSetEventAttackCheck(sfObj *obj);
static void EnemyMultiSetEventDamageCheck(sfObj *obj);
static void EnemyEDMultiWanderResetTarget(void *obj, int result);
static void EnemyEDMultiAttackStep1(void *obj, int result);
static void EnemyEDMultiAttack2Step1(void *obj, int result);
static void EnemyEDMultiAttackEnd(void *obj, int result);
static void EnemyEDMultiPushEnd(void *obj, int result);
static void EnemyEDMultiAdditionalDamage(void *obj, int result);
static void EnemyEDMultiAdditionalDamageDown(void *obj, int result);
static void EnemyEDMultiFinish(void *obj, int result);
static void EnemyEDMultiRevival(void *obj, int result);

static const float multi_scale[4] = { 1.0f, 1.1f, 1.0f, 1.0f };             /* by EnemyObjType */
static const sgVec4 bite_pos = { 0.0f, -20.0f, 40.0f, 0.0f };               /* its mouth, from the bone of its head */
static EnemyEffectStickyBone multi_sticky_bone[32] = {                      /* two threads from each of sixteen bones */
    { 1, { 0, 0, 0 }, 0, 1 }, { 1, { 0, 0, 0 }, 0, 1 }, { 2, { 0, 0, 0 }, 0, 1 }, { 2, { 0, 0, 0 }, 0, 1 },
    { 3, { 0, 0, 0 }, 0, 1 }, { 3, { 0, 0, 0 }, 0, 1 }, { 5, { 0, 0, 0 }, 0, 1 }, { 5, { 0, 0, 0 }, 0, 1 },
    { 6, { 0, 0, 0 }, 0, 1 }, { 6, { 0, 0, 0 }, 0, 1 }, { 8, { 0, 0, 0 }, 0, 1 }, { 8, { 0, 0, 0 }, 0, 1 },
    { 9, { 0, 0, 0 }, 0, 1 }, { 9, { 0, 0, 0 }, 0, 1 }, { 0xb, { 0, 0, 0 }, 0, 1 }, { 0xb, { 0, 0, 0 }, 0, 1 },
    { 0xc, { 0, 0, 0 }, 0, 1 }, { 0xc, { 0, 0, 0 }, 0, 1 }, { 0xd, { 0, 0, 0 }, 0, 1 }, { 0xd, { 0, 0, 0 }, 0, 1 },
    { 0xe, { 0, 0, 0 }, 0, 1 }, { 0xe, { 0, 0, 0 }, 0, 1 }, { 0x10, { 0, 0, 0 }, 0, 1 }, { 0x10, { 0, 0, 0 }, 0, 1 },
    { 0x11, { 0, 0, 0 }, 0, 1 }, { 0x11, { 0, 0, 0 }, 0, 1 }, { 0x12, { 0, 0, 0 }, 0, 1 }, { 0x12, { 0, 0, 0 }, 0, 1 },
    { 0x13, { 0, 0, 0 }, 0, 1 }, { 0x13, { 0, 0, 0 }, 0, 1 }, { 0x15, { 0, 0, 0 }, 0, 1 }, { 0x15, { 0, 0, 0 }, 0, 1 }
};
static EnemyGhostFeetParameter multi_feet = {
    { 0x23, 0x24 }, { 7, 4 }, { 0x16, 0xf }, MULTI_BONE_BODY,
    { 160.0f, 20.0f, 20.0f, PI / 3, PI / 3, PI / 6, PI * 5 / 9, 80.0f, 20.0f, 60.0f, 0.5f, 0.05f, 200.0f }
};
static EnemyGhostStainParameter multi_stain_parameter = { METER(0.6f), 200.0f, 3.0f, 1.0f, 2.0f, 6.0f, 1.0f };
static EnemyGhostFloatParameter multi_float_parameter = {
    METER(0.6f), 80.0f, 100.0f, 100.0f, 200.0f, 2.0f, 1.0f, 0.005f, 0.98f
};
static EnemyGhostWallThroughParameter multi_through_parameter = {           /* in these three move_speed is set when they are used */
    EN_MULTI_ANM_WPS, 0.0f, PI, 400.0f, 200.0f, 200.0f, SE_GHOST_WALL
};
static EnemyGhostInWallParameter multi_in_wall_parameter = { 0.5f, 0.02f, 0.1f, 0.0f, METER(8.0f), METER(2.0f), 80.0f };
static EnemyGhostAppearFromWallParameter multi_appear_parameter = {
    EN_MULTI_ANM_WA, GHOST_ANIME_COMES_OUT, EN_MULTI_ANM_NT, 3, 0.0f, 100.0f, 100.0f, 400.0f, 200.0f, 0.1f, NORMAL_HEIGHT, 260, SE_GHOST_WALL
};

/* in the order of EnemyMultiStep */
static void (*multi_jump_table[MULTI_STEP_END])(sfObj *) = {
    EnemyMultiControlInit, EnemyMultiControlWander, EnemyMultiControlChase, EnemyMultiControlRise, EnemyMultiControlAttack,
    EnemyMultiControlAttack2, EnemyMultiControlLeave, EnemyMultiControlThroughWall, EnemyMultiControlChaseInWall,
    EnemyMultiControlAppearFromWall, EnemyMultiControlPush, EnemyMultiControlDamage, EnemyMultiControlEscape, EnemyMultiControlRound,
    EnemyMultiControlDown, EnemyMultiControlExorcismDown, EnemyMultiControlFinished, EnemyMultiControlEvent
};

/* Makes the ghost, unless it may not be here now, and chooses how it begins: as the game remembers it, or as the scene has placed it. */
// XBOX 0x000b4300 PC 0x004afa90
void EnemyMultiConstruct(sfObj *obj)
{
    EnemyMultiWork *ew;
    EnemyManageEntryType etype;
    int type, sf;
    sfObj *tobj;
    sgVec4 pos;

    EnemyObjConstruct(obj, ENEMY_KIND_MULTI);
    tobj = EnemyControlSearchObjID(EnemyObjID(obj));
    if (tobj && EnemyObjCondition(tobj) != ENEMY_CONDITION_ERASE) {         /* it is here already */
        EnemyObjCommitSuicideDirect(obj);
        return;
    }

    EnemyGhostCommonCheckEnterStage(obj);
    type = EnemyObjType(obj);
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL ||
        etype == ENEMY_MANAGE_ENTRY_TYPE_FLAG_WAIT || etype == ENEMY_MANAGE_ENTRY_TYPE_ANOTHER_SCENE) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    if (EnemyNowStage() == GAME_STAGE_WATER) EventFlagSetFinish(3097);              /* never: event 3097, a ghost comes out of the water */

    EnemyObjCharaConstruct(obj, type, type);
    EnemyObjSetCharaScale(obj, multi_scale[type]);
    EnemyObjSetParameterType(obj, type);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyMultiWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_MULTI, type), EnemyParameterEndurance(ENEMY_KIND_MULTI, type));
    EnemyObjSetCenterHeight(obj, METER(1.0f));
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_MIDDLE, EN_CL_TYPE_NORMAL, BODY_SIZE);
    /* part 0 is where it can be hit; EN_CL_TTYPE_THROUGH switches that off while it is inside a wall */
    EnemyClPartSetSphereFollowBone(obj, 0, MULTI_BONE_CHEST, sg_vector_zero, METER(0.5f), EN_CL_TTYPE_ENEMY_TARGET);
    sf = !EnemyAnimeConstruct(obj, EN_MULTI_ANM_NT);
    ew->player_check = EnemySenseDataWorkGet();
    ew->player_check2 = EnemySenseDataWorkGet();
    EnemyControlEntry(obj);
    sf |= !EnemyGhostCommonWorkConstruct(obj, MULTI_BONE_BODY);
    if (sf || !ew->player_check || !ew->player_check2) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
        EnemyObjCommitSuicide(obj);
        return;
    }
    EnemyGhostCommonStickyInit(obj, multi_sticky_bone, 32);
    EnemyGhostCommonFeetInit(obj, &multi_feet);
    EnemyGhostCommonStainSetParameter(obj, &multi_stain_parameter);
    EnemyGhostCommonSetFloatParameter(obj, &multi_float_parameter);
    EnemyObjFlagSet(obj, ENEMY_FLAG_BLOOD_ENABLE);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);

    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) {
        EnemyMultiDataExtract(obj);
        switch (EnemyObjCondition(obj)) {
        case ENEMY_CONDITION_DEAD:
            EnemyObjSetStep(obj, MULTI_STEP_FINISHED);
            break;
        case ENEMY_CONDITION_DYING:
            EnemyObjSetStep(obj, MULTI_STEP_DOWN);
            EnemyObjSetSubStep(obj, DOWN_REMEMBERED);
            break;
        case ENEMY_CONDITION_EVENT:
            EnemyObjSetStep(obj, MULTI_STEP_EVENT);
            break;
        default:                            /* it would be within 3 m of him: it begins inside the wall instead */
            if (EnemyMeasureTargetDistSq(EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER), EnemyObjCharaPos(obj)) < 600.0f * 600.0f) {
                EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
                EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
                EnemyObjSetStep(obj, MULTI_STEP_CHASE_IN_WALL);
            }
            break;
        }
    } else if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_1) {            /* the one that holds a key */
        EnemyObjSetCondition(obj, ENEMY_CONDITION_EVENT);
        EnemyObjSetStep(obj, MULTI_STEP_EVENT);
    } else if ((EnemyObjFirstStatus(obj) & ENEMY_PLACE_MASK) == ENEMY_PLACE_WAIT) {     /* in the wall. No MULTI is placed so, or as in the next case */
        EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
    } else {
        EnemyObjGetDefaultPos(obj, pos);
        if (pos[1] >= 65536.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
            EnemyObjSetSubStep(obj, INIT_AT_POINT);      /* it would come out at the ghost point with the number EnemyObjType2 */
        }
    }
    /* it has come after him from another scene, or its place is inside a wall */
    if (EnemyObjCondition(obj) != ENEMY_CONDITION_HIDDEN &&
        ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_ANOTHERSCENE || EnemyClCheckInWall(EnemyObjCharaCenterPos(obj)))) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyObjSetStep(obj, MULTI_STEP_CHASE_IN_WALL);
    }

    ew->move_speed = 1.0f;
    ew->move_speed_accel = 0.0f;
    ew->swing_speed = 0.0f;
    ew->attack_success = 0;
    ew->down_count = 0;
    ew->sound_timer = sgMathRandF() * 10.0f;
    sgVectorClear(ew->hitback);
}

// XBOX 0x000b73c0 PC 0x004b2c30
void EnemyMultiHandle(sfObj *obj)
{
    EnemyObjCommonHandle(obj);
    EnemyMultiControl(obj);
    EnemyGhostCommonHeightControl(obj);
    EnemyMultiAnimeSpeedControl(obj);
    EnemyAnimeProcess(obj);
    if (EnemySetLightingOffByFloor(obj)) EnemySetLightingOffBySphereHit(obj, 240.0f);
    EnemyClExecMoveCenter(obj);
    EnemyGhostCommonHandle(obj);
    EnemySystemPutAway();
    if (EnemyCheckConditionForDraw(obj)) {
        EnemyGhostCommonDrawCharacter(obj);
    } else {
        EnemyObjCharaErase(obj);
    }
}

/* Draws only the threads to the wall: see EnemyGhostCommonDraw. */
// XBOX 0x000be210 PC 0x004ad280
void EnemyMultiDraw(sfObj *obj)
{
    if (EnemyCheckConditionForDraw(obj)) EnemyGhostCommonDraw(obj);
}

// XBOX 0x000b4680 PC 0x004afe00
void EnemyMultiDestruct(sfObj *obj)
{
    EnemyMultiWork *ew;

    if (EnemyObjCondition(obj) == ENEMY_CONDITION_ANOTHERSCENE) {
        EnemyGhostCommonAnotherDestruct(obj);
        return;
    }
    EnemySystemPrepare();
    ew = EnemyObjWork(obj);
    if (EnemyObjCondition(obj) != ENEMY_CONDITION_DEAD) {
        EnemyObjSetStep(obj, MULTI_STEP_END);           /* tells EnemyMultiDataPreserve that the player leaves the scene */
    } else if (EnemyObjAnimeNum(obj) == EN_MULTI_ANM_KNT) {             /* next time the one without its key just lies there */
        EnemyObjSetAnimeNum(obj, EN_MULTI_ANM_DNT1);
    }
    EnemyMultiDataPreserve(obj);
    EnemyGhostCommonWorkDestruct(obj);
    EnemySenseDataWorkFree(ew->player_check);
    EnemySenseDataWorkFree(ew->player_check2);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

/* Remembers the ghost, for as long as the player is elsewhere or for a saved game: besides what all enemies keep, its health, when it gets up, and
   how it lies. The one with the key is not remembered: until the key is taken the scene places it again each time. */
// XBOX 0x000b1ae0 PC 0x004ad2a0
void EnemyMultiDataPreserve(sfObj *obj)
{
    EnemyMultiWork *ew;
    EnemyManageDataOne *pe;
    sfWork td;

    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_ANOTHERSCENE:
        EnemyGhostCommonAnotherDataPreserve(obj);
        return;
    case ENEMY_CONDITION_ERASE:
    case ENEMY_CONDITION_EVENT:
        return;
    }
    pe = EnemyManageDataAddress(EnemyObjID(obj));
    if (pe) return;
    ew = EnemyObjWork(obj);
    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
    pe->hp = EnemyBattleHP(obj);
    if (EnemyObjStep(obj) == MULTI_STEP_END) pe->condition = ENEMY_CONDITION_ANOTHERSCENE;
    td.f = EnemyGhostCommonDownTimer(obj);
    pe->work[0] = td;
    td.si = ew->falling_direction;
    pe->work[1] = td;
}

/* What EnemyMultiDataPreserve kept. The memory is erased: from now on the object counts. */
// XBOX 0x000b1b70 PC 0x004ad330
void EnemyMultiDataExtract(sfObj *obj)
{
    EnemyManageDataOne *pe;
    int anime;
    float t;

    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    t = pe->hp;
    EnemyBattleResetHP(obj, t);
    anime = pe->anime;
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) {
        EnemyAnimeSetForce(obj, anime);
        EnemyAnimeSetFrame(obj, -1);
        EnemyAnimeProcess(obj);
    } else {
        t = pe->work[0].f;
        if (t > 0.0f) {                     /* it still lay on the floor */
            EnemyMultiWork *ew = EnemyObjWork(obj);
            EnemyAnimeSetForce(obj, anime);
            EnemyAnimeSetFrame(obj, -1);
            EnemyAnimeProcess(obj);
            EnemyGhostCommonSetDownTimer(obj, t);
            ew->falling_direction = pe->work[1].si;
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        }
    }
    EnemyManageDataEraseDirect(pe);
    EnemyObjSetStep(obj, MULTI_STEP_INIT);
}

/* While it floats freely it leans at random to one side and the other, up to 30 degrees. Otherwise it straightens up; only while it comes out of a
   wall (MULTI_MODE_APPEAR) it is left as it is. */
// XBOX 0x000b1c30 PC 0x004ad3f0
static void EnemyMultiSwing(sfObj *obj)
{
    EnemyMultiWork *ew;
    sgVec4 rot, trot, vec;
    float d, dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    EnemyObjGetCharaRot(obj, rot);
    switch (EnemyObjMode(obj)) {
    case MULTI_MODE_NORMAL:
        EnemyQuatToAngleZXY(vec, rot);
        if (sgMathAbsF(vec[0]) > 3.1101768f) vec[2] = -vec[2];              /* it is upside down: left and right change places */
        d = vec[2];
        sgMathNoise1f(&vec[2], &ew->swing_speed, 0.0f, PI / 180, PI / 180, 0.01f, 0.98f);
        d = sgMathClampF(vec[2], -PI / 6, PI / 6) - d;
        sgQuatFromAxisAngle(trot, sg_vector_unit_z, d);
        sgQuatMul(rot, rot, trot);
        d = sgMathClampF(vec[0], dt * (-PI / 6), dt * (PI / 6));
        sgQuatFromAxisAngle(trot, sg_vector_unit_x, -d);
        sgQuatMul(rot, rot, trot);
        break;
    default:
        sgVu0QuatAdjustToNormal(trot, rot, (float *)en_vector_unit_y_minus);
        EnemyQuatLerpLimitAngle(rot, rot, trot, dt * (PI / 6));
    /* fall through */
    case MULTI_MODE_APPEAR:
        ew->swing_speed = 0.0f;
        break;
    }
    EnemyObjSetCharaRot(obj, rot);
}

/* Starts an animation and chooses how long it takes to blend in: hits quickly, walking backwards slowly. The animation of a hit begins again if it is
   running already, but not while it is still blending in. */
// XBOX 0x000b1e40 PC 0x004ad5e0
static void EnemyMultiAnimeSet(sfObj *obj, int anime)
{
    EnemyMultiWork *ew;
    int last_anime, cf;
    float t;

    ew = EnemyObjWork(obj);
    ew->anime_speed = 1.0f;
    ew->anime_speed_add = 0.0f;
    last_anime = EnemyObjAnimeNum(obj);
    cf = anime != last_anime;
    switch (anime) {
    case EN_MULTI_ANM_WA:
    case EN_MULTI_ANM_KEY:
        EnemyAnimeSetForce(obj, anime);
        return;
    case EN_MULTI_ANM_WLK:
    case EN_MULTI_ANM_WLKB:
        if (!cf) return;
        break;
    case EN_MULTI_ANM_TDMU:
    case EN_MULTI_ANM_TDMD:
    case EN_MULTI_ANM_KNT:
        if (last_anime <= 0) {              /* the ghost has just been made */
            EnemyAnimeSetForce(obj, anime);
            return;
        }
        break;
    }

    t = -1.0f;                              /* seconds to blend; below 0: as EnemyAnimeSet does it */
    if (last_anime >= 0) {
        switch (anime) {
        case EN_MULTI_ANM_DMH1:
        case EN_MULTI_ANM_DMH2:
        case EN_MULTI_ANM_DMP1:
        case EN_MULTI_ANM_DMP2:
        case EN_MULTI_ANM_DMP3:
        case EN_MULTI_ANM_DMS1:
        case EN_MULTI_ANM_DMS2:
        case EN_MULTI_ANM_DMCA:
        case EN_MULTI_ANM_ROTU:
        case EN_MULTI_ANM_ROTD:
            if (!cf) {
                if (EnemyAnimeMixerRatio(obj) < 0.2f) return;
                EnemyObjSetAnimeNum(obj, ANIME_RESTART);
            }
        /* fall through */
        case EN_MULTI_ANM_XXP1:
        case EN_MULTI_ANM_XXP2:
        case EN_MULTI_ANM_XXP3:
        case EN_MULTI_ANM_XXS1:
        case EN_MULTI_ANM_XXS2:
        case EN_MULTI_ANM_XXG1:
        case EN_MULTI_ANM_XXG2:
        case EN_MULTI_ANM_XXC1:
        case EN_MULTI_ANM_XXC2:
            t = 0.1f;
            break;
        case EN_MULTI_ANM_DMCB:
            if (cf) t = 0.1f;
            break;
        case EN_MULTI_ANM_DNT1:
        case EN_MULTI_ANM_DNT2:
        case EN_MULTI_ANM_ATT1A:
        case EN_MULTI_ANM_ATT2A:
        case EN_MULTI_ANM_KNT:
            t = 0.5f;
            break;
        default:
            if (last_anime != EN_MULTI_ANM_WLKB) break;
        /* fall through */
        case EN_MULTI_ANM_WLKB:
            t = 3.0f;
            break;
        }
    }
    if (t > 0.0f) {
        EnemyAnimeSetInterWithTime(obj, anime, t);
    } else {
        EnemyAnimeSet(obj, anime);
    }
}

/* The floating forwards and backwards runs at a speed that changes at random. */
// XBOX 0x000b1fb0 PC 0x004ad770
static void EnemyMultiAnimeSpeedControl(sfObj *obj)
{
    EnemyMultiWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjAnimeNum(obj)) {
    case EN_MULTI_ANM_WLK:
    case EN_MULTI_ANM_WLKB:
        sgMathNoise1f(&ew->anime_speed, &ew->anime_speed_add, 1.0f, 0.05f, 0.01f, 0.001f, 0.98f);
        if (ew->anime_speed > 1.0f) {
            ew->anime_speed = 1.0f;
            ew->anime_speed_add = 0.0f;
        }
        if (ew->anime_speed < 0.2f) {
            ew->anime_speed = 0.2f;
            ew->anime_speed_add = 0.0f;
        }
        EnemyAnimeSetSpeed(obj, ew->anime_speed);
        break;
    }
}

/* move_speed, by which its speed is multiplied, changes at random around 1, and around 2 while it hunts him or gets away from him (LEAVE). What is
   holy slows it down to a tenth. */
// XBOX 0x000b2040 PC 0x004ad800
static void EnemyMultiMoveSpeedControl(sfObj *obj)
{
    EnemyMultiWork *ew;
    float d;

    ew = EnemyObjWork(obj);
    d = 1.0f;
    switch (EnemyObjStep(obj)) {
    case MULTI_STEP_CHASE:
    case MULTI_STEP_LEAVE:
    case MULTI_STEP_CHASE_IN_WALL:
        d = 2.0f;
        break;
    }
    d *= 1.0f - ew->slowly * 0.9f;
    sgMathNoise1f(&ew->move_speed, &ew->move_speed_accel, d, 0.05f, 0.1f, 0.02f, 0.95f);
    ew->move_speed = sgMathClampF(ew->move_speed, 0.0f, d + 1.0f);
    if (ew->move_speed <= 0.0f) ew->move_speed_accel = 0.0f;
}

/* Its endurance comes back; when that is full, its health too, half as fast, but only while down_count is not 0: it has got up with health left.
   Nothing while it is hurt, lies or gets up. */
// XBOX 0x000b2130 PC 0x004ad8d0
static void EnemyMultiRecover(sfObj *obj)
{
    EnemyMultiWork *ew;
    float heal, dt;

    ew = EnemyObjWork(obj);
    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_RISE:
    case ENEMY_CONDITION_DAMAGE:
    case ENEMY_CONDITION_DYING:
    case ENEMY_CONDITION_DEAD:
        return;
    }
    dt = EnemySecondPerFrame();
    heal = EnemyParameterAutoRecover(ENEMY_KIND_MULTI, EnemyObjParameterType(obj)) * dt;
    if (EnemyBattleIsEnduranceFull(obj) && ew->down_count) {
        EnemyBattleAddHP(obj, heal * 0.5f);
    } else {
        EnemyBattleAddEndurance(obj, heal);
    }
}

// XBOX 0x000b21c0 PC 0x004ad950
static void EnemyMultiMoveSound(sfObj *obj)
{
    EnemyMultiWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_NORMAL:
    case ENEMY_CONDITION_CAUTION:
    case ENEMY_CONDITION_CHASE:
    case ENEMY_CONDITION_ESCAPE:
        ew->sound_timer -= EnemySecondPerFrame();
        if (ew->sound_timer <= 0.0f && sgMathRandF() < 0.01f) {
            EnemySoundCallT(obj, SE_GHOST_VOICE);
            ew->sound_timer = sgMathRandF() * 5.0f + 3.0f;
        }
        break;
    }
}

/* MATCH: a small function of ours, as in en_twins.c. The push fades by the eighth power of EnemyReverseDT(). With `r *= r` three times, as the PC
   source and en_twins.c have it, the factor gets another place on the stack than in the Xbox program; nine other
   forms were tried. That it was this function is not certain: `t2 = t * t, t4 = t2 * t2` and t4 * t4 gives the same bytes. */
static __inline float square(float f) { return f * f; }

// XBOX 0x000b7200 PC 0x004b2a60
static void EnemyMultiControl(sfObj *obj)
{
    EnemyMultiWork *ew;
    int step;
    float dt, r, t;

    ew = EnemyObjWork(obj);
    step = EnemyObjStep(obj);
    dt = EnemySecondPerFrame();

    if (step == MULTI_STEP_DAMAGE) {
        ew->timer += dt;
    } else {
        ew->timer -= dt;
        if (ew->timer < 0.0f) ew->timer = 0.0f;
    }
    ew->timer2 -= dt;
    if (ew->timer2 < 0.0f) ew->timer2 = 0.0f;

    /* the ball it bumps into others with grows back to its size, 40 cm in a second */
    r = EnemyClMovePartSize(obj);
    if (EnemyObjMode(obj) == MULTI_MODE_SEIZE) {
        t = BODY_SIZE_SEIZE;
    } else if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) {
        t = 0.0f;
    } else {
        t = BODY_SIZE;
    }
    if (r < t) {
        r = sgMathMinF(r + dt * 80.0f, t);
        EnemyClMovePartChangeSize(obj, r);
    }

    /* what a hit will do is registered first, so it comes before anything the step registers */
    EnemyMultiSetEventDamageCheck(obj);
    EnemyMultiSetExtentDamage(obj);
    EnemyMultiCheckExorcismDamage(obj);
    step = EnemyObjStep(obj);
    multi_jump_table[step](obj);
    EnemyMultiSwing(obj);
    EnemyMultiMoveSpeedControl(obj);

    {                                       /* the push of the hits, which fades quickly */
        sgVec4 vec;
        r = square(square(square(EnemyReverseDT())));
        sgVector3Scale(vec, ew->hitback, dt * 15.0f);
        EnemyClAddMove(obj, vec);
        sgVector3Scale(ew->hitback, ew->hitback, r);
        if (ew->hitback[1] > 0.0f) EnemyClLanding(obj, METER(1.0f));
    }

    EnemyMultiRecover(obj);
    EnemyMultiMoveSound(obj);
}

/* Goes on at once: in the wall if it is inside one, else floating about. The first branch is never reached, as no MULTI is placed hidden: such a one
   would wait until the player is within 3 m. */
// XBOX 0x000b2230 PC 0x004ad9c0
static void EnemyMultiControlInit(sfObj *obj)
{
    EnemyMultiWork *ew;                     /* never read */
    float *pos, *ppos;
    EnemySearchPoint *esp;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyGhostCommonResetHeight(obj, EnemyObjCharaScale(obj) * NORMAL_HEIGHT);
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_HIDDEN) {
        sgVec4 tpos, vec;
        ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
        if (EnemyObjSubStep(obj) != ENEMY_SUB_STEP_BEGIN) { /* never, nor below: only for a ghost point of its own (EnemyMultiConstruct) */
            esp = EnemySearchPointTmpAllocate();
            EnemySearchAppearPointGet(esp, EnemyObjType2(obj));
            EnemySearchPointGetPos(esp, tpos);
        } else {
            sgVectorCopy(tpos, pos);
        }
        if (EnemyMeasureTargetDistXZSq(ppos, tpos) < 600.0f * 600.0f && sgMathAbsF(ppos[1] - tpos[1]) < METER(1.6f)) {
            if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
                EnemyObjSetStep(obj, MULTI_STEP_CHASE_IN_WALL);
            } else if (EnemyGhostCommonSetEnterPointByNum(obj, EnemyObjType2(obj))) {
                EnemyGhostCommonGetEnterPos(obj, tpos);
                EnemyGhostCommonGetWallNormal(obj, vec);
                sgVector3Scale(vec, vec, METER(-2.0f));
                sgVector3Add(tpos, tpos, vec);
                EnemyObjSetCharaCenterPos(obj, tpos);
                EnemyClResetPos(obj);
                EnemyObjSetStep(obj, MULTI_STEP_APPEAR_FROM_WALL);
            } else {
                EnemyObjSetStep(obj, MULTI_STEP_CHASE_IN_WALL);
            }
        }
    } else if (EnemyClCheckInWall(pos)) {
        EnemyObjSetStep(obj, MULTI_STEP_CHASE_IN_WALL);
    } else {
        EnemyObjSetStep(obj, MULTI_STEP_WANDER);
    }
}

/* Floats about: forwards to a place 2.5 m away, then to the next; now and then it stops for some seconds, or goes backwards. If the player is far
   away it goes into a wall instead, when there is a ghost point near. Everywhere here it looks out for him (EnemyMultiSetEventPlayerCheck). */
// XBOX 0x000b4710 PC 0x004afe90
static void EnemyMultiControlWander(sfObj *obj)
{
    EnemyMultiWork *ew;
    float *pos, *target;
    sgVec4 vec, vec2, rot, trot;
    float dt, r;
    int nomove;                             /* a WANDER_MOVE_... */

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    target = EnemyGhostCommonTargetPos(obj);
    dt = EnemySecondPerFrame();
    nomove = WANDER_MOVE_ON;
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyGhostCommonStainDisappear(obj);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonFeetSwingStart(obj);
        EnemyMultiAnimeSet(obj, EN_MULTI_ANM_WLK);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyObjSetMode(obj, MULTI_MODE_NORMAL);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeight(obj, EnemyObjCharaScale(obj) * NORMAL_HEIGHT);
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case WANDER_CHOOSE:                     /* where to go: a turn of up to 60 degrees, mostly a small one */
        if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) > METER(20.0f) && EnemyGhostCommonCheckNearGhostPoint(pos, METER(5.0f))) {
            EnemyObjSetStep(obj, MULTI_STEP_THROUGH_WALL);
            return;
        }
        r = sgMathNoise1fSub(-PI / 3, PI / 18);
        sgQuatFromAxisAngle(trot, sg_vector_unit_y, r);
        sgQuatMul(trot, trot, rot);
        EnemyClSetTargetEvadeWall(target, pos, trot, METER(2.5f));
        ew->timer = sgMathRandFs() * 3.0f + 5.0f;
        ew->timer2 = 0.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case WANDER_FORWARDS:                   /* after some seconds something else may follow, at random in each frame */
        if (ew->timer <= 0.0f) {
            r = sgMathRandF();
            if (r > 0.99f || EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) > METER(10.0f)) {    /* r is never above 0.99: sgMathRandF */
                if (EnemyCheckCharaClip(obj) && EnemyGhostCommonCheckNearGhostPoint(pos, METER(5.0f))) {
                    EnemyObjSetStep(obj, MULTI_STEP_THROUGH_WALL);
                    return;
                }
            } else if (r < 0.001f) {
                EnemyMultiAnimeSet(obj, EN_MULTI_ANM_NT);
                ew->timer = sgMathRandFs() * 2.0f + 4.0f;
                EnemyObjSetSubStep(obj, WANDER_STAY);
                nomove = WANDER_MOVE_NONE;
            } else if (r < 0.0015f) {
                EnemyMultiAnimeSet(obj, EN_MULTI_ANM_NT2);
                ew->timer = sgMathRandFs() * 3.0f + 5.0f;
                EnemyObjSetSubStep(obj, WANDER_STAY);
                nomove = WANDER_MOVE_NONE;
            } else if (r < 0.002f) {
                EnemyMultiAnimeSet(obj, EN_MULTI_ANM_NT3);
                ew->timer = sgMathRandFs() * 3.0f + 5.0f;
                EnemyObjSetSubStep(obj, WANDER_STAY);
                nomove = WANDER_MOVE_NONE;
            } else if (r < 0.003f) {
                EnemyMultiAnimeSet(obj, EN_MULTI_ANM_WLKB);
                EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CIRCLELIMIT);
                ew->timer = sgMathRandFs() * 5.0f + 10.0f;
                ew->timer2 = sgMathRandFs() * 3.0f + 5.0f;
                EnemyObjSetSubStep(obj, WANDER_BACKWARDS);
                nomove = WANDER_MOVE_BACK;
            }
        }
        break;
    case WANDER_STAY:
        nomove = WANDER_MOVE_NONE;
        if (ew->timer <= 0.0f) {
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_WLK);
            ew->timer = sgMathRandFs() * 3.0f + 5.0f;
            EnemyObjSetSubStep(obj, WANDER_FORWARDS);
        } else if (sgMathRandF() < 0.001f) {
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_WLKB);
            ew->timer = sgMathRandFs() * 5.0f + 10.0f;
            ew->timer2 = sgMathRandFs() * 3.0f + 5.0f;
            EnemyObjSetSubStep(obj, WANDER_BACKWARDS);
        }
        break;
    case WANDER_BACKWARDS:                  /* until the time is over or, after a few seconds, there is a wall behind it */
        nomove = WANDER_MOVE_BACK;
        if (ew->timer <= 0.0f) nomove = WANDER_MOVE_ON;
        EnemyQuatToVectorZ(vec, rot);
        sgVector3Scale(vec, vec, BODY_SIZE);
        sgVector3Sub(vec2, pos, vec);
        if (ew->timer2 <= 0.0f && EnemyClCheckHitOnlyWall(0, pos, vec2)) nomove = WANDER_MOVE_ON;
        if (nomove == WANDER_MOVE_ON) {
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_WLK);
            EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
            ew->timer = sgMathRandFs() * 3.0f + 5.0f;
            EnemyObjSetSubStep(obj, WANDER_FORWARDS);
        }
        break;
    }

    if (nomove == WANDER_MOVE_ON) {         /* within 1 m of the place: chooses the next one */
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, target, dt * (PI / 3));
        EnemyObjSetCharaRot(obj, rot);
        EnemyGhostCommonSetEventMeasureTargetNearXZ(obj, target, pos, METER(1.0f), EnemyEDMultiWanderResetTarget);
    }
    EnemyMultiSetEventPlayerCheck(obj);

    r = EnemyParameterMoveSpeed(ENEMY_KIND_MULTI, EnemyObjParameterType(obj)) * ew->move_speed * dt;
    switch (nomove) {
    case WANDER_MOVE_NONE:
        r = 0.0f;
        break;
    case WANDER_MOVE_BACK:
        r = -r;
        break;
    }
    EnemyQuatToVectorZ(vec, rot);
    sgVector3Scale(vec, vec, r);
    EnemyClAddMove(obj, vec);
}

/* scenes of the building world where it goes up and down in a shaft (CHASE_TO_SHAFT, CHASE_SHAFT). No MULTI is ever in scene 27 */
#define IS_SHAFT_SCENE() (EnemyNowStage() == GAME_STAGE_BUILDING && (EnemyNowScene() == 16 || EnemyNowScene() == 27))

/* Follows the player: straight toward him (CHASE_STRAIGHT), or, if there is a wall in between, by the way through the room (CHASE_PATH). If he is more
   than 3 m higher or lower it first has to get to his height (CHASE_ROUND_ROOM to CHASE_SHAFT). Near him it attacks (EnemyMultiSetEventAttackCheck). */
// XBOX 0x000b4ce0 PC 0x004b04d0
static void EnemyMultiControlChase(sfObj *obj)
{
    EnemyMultiWork *ew;
    float *pos, *ppos, *target;
    sgVec4 vec, tpos, pposf, rot;
    int movemode, pt;                       /* movemode: a CHASE_MOVE_... */
    float r, dt, dh;                        /* dh: how much higher or lower he is */

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    sgVectorCopy(pposf, ppos);
    pposf[1] -= 60.0f;
    target = EnemyGhostCommonTargetPos(obj);
    dt = EnemySecondPerFrame();
    dh = sgMathAbsF(EnemyObjCharaPos(obj)[1] - ppos[1]);
    pt = EnemyObjParameterType(obj);
    movemode = CHASE_MOVE_TURN;

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyMultiAnimeSet(obj, EN_MULTI_ANM_WLK);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyObjSetMode(obj, MULTI_MODE_NORMAL);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonFeetSwingStart(obj);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeight(obj, EnemyObjCharaScale(obj) * NORMAL_HEIGHT);
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_SLOW);
        if (dh > METER(3.0f)) {
            if (IS_SHAFT_SCENE() && EnemyClCheckHitOnlyWall(0, pos, pposf)) {
                EnemyGhostCommonResetHeightTarget(obj, pos[1]);
                EnemyObjSetSubStep(obj, CHASE_TO_SHAFT);
                movemode = CHASE_MOVE_AHEAD;
                break;
            }
            if (EnemyGetFloorNumber(EnemyNowScene()) == GHOST_FLOOR_ANY && EnemyGetCylinderCenterPos(tpos)) {
                /* never: a round room of the water prison */
                EnemyGhostCommonResetHeight(obj, METER(-2.0f));
                EnemyObjSetSubStep(obj, CHASE_ROUND_ROOM);
                movemode = CHASE_MOVE_AHEAD;
                break;
            }
            sgVectorCopy(tpos, pos);
            tpos[1] = pposf[1];
            if (!EnemyClCheckHitOnlyWall(0, pos, tpos) && !EnemyClCheckHitOnlyWall(0, tpos, pposf)) {
                EnemyGhostCommonResetHeightTarget(obj, ppos[1] - FLOAT_HEIGHT);
                EnemyObjSetSubStep(obj, CHASE_HEIGHT);
                movemode = CHASE_MOVE_AHEAD;
                break;
            }
        }
        ew->timer = 3.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case CHASE_STRAIGHT:                    /* after three seconds it looks whether the way is free */
        if (ew->timer <= 0.0f) {
            if (dh > METER(3.0f) || !EnemyCheckPlayerArrival(ENEMY_PLAYER_TYPE_PLAYER, pos, CHEST_HEIGHT)) {
                if (IS_SHAFT_SCENE()) {
                    EnemyGhostCommonResetHeightTarget(obj, pos[1]);
                    EnemyObjSetSubStep(obj, CHASE_TO_SHAFT);
                    movemode = CHASE_MOVE_AHEAD;
                    break;
                }
                if (EnemyGetFloorNumber(EnemyNowScene()) == GHOST_FLOOR_ANY && EnemyGetCylinderCenterPos(tpos)) { /* never */
                    EnemyGhostCommonResetHeight(obj, METER(-2.0f));
                    EnemyObjSetSubStep(obj, CHASE_ROUND_ROOM);
                    movemode = CHASE_MOVE_AHEAD;
                    break;
                }
                if (dh > METER(3.0f)) {
                    sgVectorCopy(tpos, pos);
                    tpos[1] = pposf[1];
                    if (!EnemyClCheckHitOnlyWall(0, pos, tpos) && !EnemyClCheckHitOnlyWall(0, tpos, pposf)) {
                        EnemyGhostCommonResetHeightTarget(obj, ppos[1] - FLOAT_HEIGHT);
                        EnemyObjSetSubStep(obj, CHASE_HEIGHT);
                        movemode = CHASE_MOVE_AHEAD;
                        break;
                    }
                }
            }
            sgVectorCopy(tpos, ppos);
            tpos[1] -= METER(1.0f);
            if (EnemyClCheckHitOnlyWall(0, tpos, pos)) {
                if (IS_SHAFT_SCENE()) {
                    EnemyGhostCommonResetHeightTarget(obj, pos[1]);
                    EnemyObjSetSubStep(obj, CHASE_TO_SHAFT);
                    movemode = CHASE_MOVE_AHEAD;
                    break;
                }
                EnemyObjSetSubStep(obj, CHASE_PATH);
                break;
            }

            /* now and then it hesitates: stops, or goes backwards if he looks this way */
            r = sgMathRandF();
            if (r < 0.001f) {
                EnemyMultiAnimeSet(obj, EN_MULTI_ANM_NT);
                ew->timer = sgMathRandFs() * 2.0f + 3.0f;
                EnemyObjNextSubStep(obj);
                movemode = CHASE_MOVE_NONE;
                break;
            }
            if (r < 0.0015f) {
                EnemyMultiAnimeSet(obj, EN_MULTI_ANM_NT2);
                ew->timer = sgMathRandFs() * 2.0f + 3.0f;
                EnemyObjNextSubStep(obj);
                movemode = CHASE_MOVE_NONE;
                break;
            }
            if (r < 0.002f) {
                EnemyMultiAnimeSet(obj, EN_MULTI_ANM_NT3);
                ew->timer = sgMathRandFs() * 2.0f + 3.0f;
                EnemyObjNextSubStep(obj);
                movemode = CHASE_MOVE_NONE;
                break;
            }
            if (r < 0.005f && EnemyGhostCommonMoveMode(obj) != GHOST_MOVE_FAST) {
                EnemyMultiAnimeSet(obj, EN_MULTI_ANM_WLKB);
                EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CIRCLELIMIT);
                ew->timer = sgMathRandFs() * 3.0f + 7.0f;
                ew->timer2 = sgMathRandFs() * 2.0f + 5.0f;
                EnemyObjSetSubStep(obj, CHASE_BACKWARDS);
                movemode = CHASE_MOVE_BACK;
                break;
            }
        }
        EnemyGhostCommonSetHeightTarget(obj, ppos[1] - FLOAT_HEIGHT);
        EnemyMultiSetEventAttackCheck(obj);
        break;
    case CHASE_STAY:
        movemode = CHASE_MOVE_NONE;
        if (ew->timer <= 0.0f) {
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_WLK);
            ew->timer = 3.0f;
            EnemyObjPrevSubStep(obj);
        } else if (sgMathRandF() < 0.001f) {
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_WLKB);
            ew->timer = sgMathRandFs() * 3.0f + 7.0f;
            ew->timer2 = sgMathRandFs() * 2.0f + 5.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case CHASE_BACKWARDS:
        movemode = CHASE_MOVE_BACK;
        if (ew->timer <= 0.0f) movemode = CHASE_MOVE_TURN;
        EnemyQuatToVectorZ(vec, rot);
        sgVector3Scale(vec, vec, BODY_SIZE);
        sgVector3Sub(tpos, pos, vec);
        if (ew->timer2 <= 0.0f && EnemyClCheckHitOnlyWall(0, pos, tpos)) movemode = CHASE_MOVE_TURN;
        if (movemode == CHASE_MOVE_TURN) {
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_WLK);
            EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
            ew->timer = 3.0f;
            EnemyObjSetSubStep(obj, CHASE_STRAIGHT);
        }
        break;
    case CHASE_PATH: {                      /* by the way through the room; through a wall if there is none, or if the way leads through one */
        EnemyMeasureResult mres;
        switch (EnemyGhostCommonSearchPath(obj, target, ppos, pos, BODY_SIZE, METER(2.0f))) {
        case GHOST_PATH_NONE:
        case GHOST_PATH_WALL_NEAR:
            EnemyObjSetStep(obj, MULTI_STEP_THROUGH_WALL);
            return;
        case GHOST_PATH_WALL_FAR:
            if (EnemyObjPlayerDistance(obj) > METER(5.0f)) EnemyClSetType(obj, EN_CL_TYPE_THROUGH_WALL_H);
            break;
        }

        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, target, dt * (PI / 2));
        EnemyObjSetCharaRot(obj, rot);
        EnemyQuatToVectorZ(vec, rot);
        r = EnemyParameterMoveSpeed2(ENEMY_KIND_MULTI, pt);
        sgVector3Scale(vec, vec, r * ew->move_speed * dt);
        EnemyClAddMove(obj, vec);
        if (EnemyMeasureFloor(&mres, target)) {
            EnemyGhostCommonSetHeightTarget(obj, mres.pos[1] - FLOAT_HEIGHT);
        } else {
            EnemyGhostCommonSetHeightTarget(obj, ppos[1] - FLOAT_HEIGHT);
        }
        EnemyMultiSetEventAttackCheck(obj);
        if (dh > METER(3.0f)) {
            sgVectorCopy(tpos, pos);
            tpos[1] = ppos[1];
            if (!EnemyClCheckHitOnlyWall(0, pos, tpos) && !EnemyClCheckHitOnlyWall(0, tpos, pposf)) EnemyObjSetSubStep(obj, CHASE_HEIGHT);
        }
        return;
    }
    case CHASE_ROUND_ROOM:                  /* never. In a round room: away from the axis, until nothing is above or below it any more; then RISE */
        EnemyGetCylinderCenterPos(tpos);
        tpos[1] = pos[1];
        sgVector3Sub(vec, pos, tpos);
        r = sgVector3NormalizeLen(vec, vec);
        sgVector3Scale(vec, vec, 2880.0f);
        sgVector3Add(target, tpos, vec);
        if (dh < METER(2.5f)) {
            EnemyObjSetSubStep(obj, CHASE_STRAIGHT);
            return;
        }
        if (r > 2800.0f) {
            sgVectorCopy(tpos, pos);
            tpos[1] = ppos[1];
            if (!EnemyClCheckHitOnlyWall(0, pos, tpos) && !EnemyClCheckHitOnlyWall(0, tpos, ppos)) {
                EnemyObjSetStep(obj, MULTI_STEP_RISE);
                return;
            }
        }
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, target, dt * (PI / 2));
        EnemyObjSetCharaRot(obj, rot);
        movemode = CHASE_MOVE_AHEAD;
        break;
    case CHASE_HEIGHT:                      /* up or down to his height, and on toward him */
        if (dh < METER(2.0f)) {
            EnemyObjSetSubStep(obj, CHASE_STRAIGHT);
            return;
        }
        if (EnemyClCheckHitOnlyWall(0, pos, pposf)) EnemyObjSetSubStep(obj, CHASE_PATH);
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, dt * (PI / 2));
        EnemyObjSetCharaRot(obj, rot);
        movemode = CHASE_MOVE_AHEAD;
        break;
    case CHASE_TO_SHAFT:
        sgVectorCopy(target, pos);
        target[0] = 880.0f;
        target[2] = -880.0f;
        if (EnemyClCheckHitOnlyWall(0, target, pos)) EnemyGhostCommonSetHeightTarget(obj, pos[1] - METER(1.0f));
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, target, dt * (PI / 2));
        EnemyObjSetCharaRot(obj, rot);
        movemode = CHASE_MOVE_AHEAD;
        if (pos[0] > 380.0f && pos[0] < 1380.0f && pos[2] > -1380.0f && pos[2] < -380.0f) EnemyObjNextSubStep(obj);
        break;
    case CHASE_SHAFT: {                     /* up or down in the shaft. This height does not count: it is set again below */
        EnemyMeasureResult mres;
        EnemyGhostCommonSetHeightTarget(obj, ppos[1] - METER(1.5f));
        if (EnemyCheckPlayerArrival(ENEMY_PLAYER_TYPE_PLAYER, pos, CHEST_HEIGHT) && dh < METER(2.0f) && EnemyMeasureMyFloor(&mres, obj) &&
            mres.dist < METER(2.0f)) {
            ew->timer = 1.0f;
            EnemyObjSetSubStep(obj, CHASE_STRAIGHT);
        }
        break;
    }
    }

    if (movemode != CHASE_MOVE_AHEAD) EnemyGhostCommonSetHeightTarget(obj, ppos[1] - EnemyObjCharaScale(obj) * FLOAT_HEIGHT);
    switch (movemode) {
    case CHASE_MOVE_TURN:                   /* faster while he looks away */
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, dt * (PI / 3));
        switch (EnemyGhostCommonMoveMode(obj)) {
        case GHOST_MOVE_FAST:
            r = EnemyParameterMoveSpeed2(ENEMY_KIND_MULTI, pt);
            break;
        default:
            r = EnemyParameterMoveSpeed(ENEMY_KIND_MULTI, pt);
            break;
        }
        EnemyQuatToVectorZ(vec, rot);
        sgVector3Scale(vec, vec, r * ew->move_speed * dt);
        EnemyClAddMove(obj, vec);
        break;
    case CHASE_MOVE_AHEAD:
    case CHASE_MOVE_BACK:
        if (movemode == CHASE_MOVE_AHEAD) {
            r = EnemyParameterMoveSpeed2(ENEMY_KIND_MULTI, pt);
        } else {
            r = -EnemyParameterMoveSpeed(ENEMY_KIND_MULTI, pt);
        }
        EnemyQuatToVectorZ(vec, rot);
        sgVector3Scale(vec, vec, r * ew->move_speed * dt);
        EnemyClAddMove(obj, vec);
        break;
    }
}

/* Straight up or down in a round room, to 2 m above the player's feet. Never used: no MULTI is placed in the water prison (EnemyMultiControlChase,
   CHASE_ROUND_ROOM). */
// XBOX 0x000b23c0 PC 0x004adb60
static void EnemyMultiControlRise(sfObj *obj)
{
    EnemyMultiWork *ew;
    float *pos, *ppos;
    sgVec4 rot;
    float dt, theight;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();
    theight = ppos[1] - METER(2.0f);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL_IW);
        ew->timer = sgMathRandF() * 2.0f;
        EnemyObjNextSubStep(obj);
        break;
    case RISE_GO:
        if (sgMathAbsF(pos[1] - theight) < METER(1.0f)) EnemyObjNextSubStep(obj);
        break;
    case RISE_WAIT:
        ew->timer -= dt;                    /* a second time: EnemyMultiControl does it too */
        if (ew->timer <= 0.0f) EnemyObjSetStep(obj, MULTI_STEP_CHASE);
        break;
    }
    EnemyGhostCommonSetHeightTarget(obj, theight);
    EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, dt * (PI / 2));
    EnemyObjSetCharaRot(obj, rot);
}

/* Seizes him by the heart: reaches out, and if it gets hold of him (EnemyEDMultiAttackStep1), holds him for up to 4 seconds. Very near, if it
   is not behind him, it may bite instead (ATTACK2). With `counter` it strikes back at once: then a hit cannot interrupt it, and it turns faster. */
// XBOX 0x000b5a30 PC 0x004b11c0
static void EnemyMultiControlAttack(sfObj *obj)
{
    EnemyMultiWork *ew;
    float *pos, *ppos;
    sgVec4 tpos, vec, vec2;
    float d, dt;
    int id;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();
    EnemyEventAnnul((int (*)(void *))EnemyClCheckLastCollidePlayer, obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyGhostCommonStainDisappear(obj);
        EnemyGhostCommonStickyCut(obj);
        EnemyGhostCommonSoundStop(obj);
        id = EnemyCommunicationSearch(ENEMY_KIND_ALL, ENEMY_COM_ATTACK, EnemyObjCharaPos(obj));
        if (id && EnemyCommunicationGetObj(id) != obj) {                    /* another one is at it: wait */
            EnemyObjSetStep(obj, MULTI_STEP_LEAVE);
            ew->counter = 0;
            return;
        }

        /* d: 1: he looks the same way as the ghost, which is behind him then; -1: at it */
        EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
        d = EnemyGetPlayerDirDiff2XZ(ENEMY_PLAYER_TYPE_PLAYER, vec);
        if (((d > -COS60 && d < COS60) || (d < -COS60 && sgMathRandF() < 0.5f)) &&
            EnemyMeasureTargetDistXZSq(ppos, pos) < METER(1.0f) * METER(1.0f) && ew->counter == 0 &&
            EnemyCheckPlayerArrival(ENEMY_PLAYER_TYPE_PLAYER, pos, CHEST_HEIGHT)) {
            EnemyObjSetStep(obj, MULTI_STEP_ATTACK2);
            return;
        }

        EnemyMultiAnimeSet(obj, EN_MULTI_ANM_ATT1A);
        EnemySoundCallT(obj, SE_GHOST_VOICE);
        EnemyObjSetMode(obj, MULTI_MODE_ATTACK);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY);
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonFeetSwingStop(obj);
        if (ew->counter) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_INVINCIBLE);
        } else {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        }
        EnemyMultiSetAttackCommand(obj, 2.0f);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case ATTACK_REACH:                      /* goes on toward him */
        EnemyGhostCommonSetHeightTarget(obj, ppos[1] - METER(1.0f));
        d = dt * (PI / 2);
        if (ew->counter) d *= 4.0f;
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, d);
        EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
        d = EnemyParameterMoveSpeed2(ENEMY_KIND_MULTI, EnemyObjParameterType(obj)) * ew->move_speed * dt;
        sgVector3Sub(vec2, ppos, pos);
        vec2[1] = 0.0f;
        sgVector3Normalize(vec2, vec2);
        d *= sgVector3Dot(vec, vec2);
        sgVector3Scale(vec, vec, d);
        EnemyClAddMove(obj, vec);
        EnemyEventSet(EnemyEDAnimeIsEnd, obj, EnemyEDMultiAttackStep1, obj);
        break;
    case ATTACK_HOLD:                       /* until he gets free */
        sgQuatMulVector(tpos, EnemyObjCharaRot(obj), ew->attack_pos);
        sgVector3Add(tpos, EnemyObjCharaPos(obj), tpos);
        if (!EnemyGhostCommonPlayerBattleHitSetHeartPos(tpos)) {
            EnemyGhostCommonSoundStop(obj);
            ew->attack_success++;
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_ATT1C);
            EnemyObjNextSubStep(obj);
        }
        break;
    case ATTACK_LET_GO:
    case ATTACK_MISSED:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDMultiAttackEnd, obj);
        break;
    }
}

/* The bite, built like EnemyMultiControlAttack. It gives the ghost 50 health (EnemyEDMultiAttack2Step1); if it misses, it butts him with its head. */
// XBOX 0x000b5e00 PC 0x004b15b0
static void EnemyMultiControlAttack2(sfObj *obj)
{
    EnemyMultiWork *ew;
    float *pos, *ppos;
    sgVec4 tpos, vec, vec2;
    int id;
    float d, dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();
    EnemyEventAnnul((int (*)(void *))EnemyClCheckLastCollidePlayer, obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        id = EnemyCommunicationSearch(ENEMY_KIND_ALL, ENEMY_COM_ATTACK, EnemyObjCharaPos(obj));
        if (id && EnemyCommunicationGetObj(id) != obj) {
            EnemyObjSetStep(obj, MULTI_STEP_LEAVE);
            return;
        }
        EnemyMultiAnimeSet(obj, EN_MULTI_ANM_ATT2A);
        EnemyObjSetMode(obj, MULTI_MODE_ATTACK);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY);
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyMultiSetAttackCommand(obj, 2.0f);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case ATTACK_REACH:                      /* goes for him */
        EnemyGhostCommonSetHeightTarget(obj, ppos[1] - METER(1.0f));
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, dt * (PI / 2));
        EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
        sgVector3Scale(vec, vec, EnemyParameterMoveSpeed2(ENEMY_KIND_MULTI, EnemyObjParameterType(obj)) * ew->move_speed * dt);
        sgVector3Sub(vec2, ppos, pos);
        vec2[1] = 0.0f;
        d = sgVector3Dot(vec, vec2);
        if (d < 0.0f) {                     /* he is behind it */
            sgVector3Scale(vec, vec, sgMathDivSqrtF(d, sgVector3Dot(vec, vec)));
        }
        EnemyClAddMove(obj, vec);
        EnemyEventSet(EnemyEDAnimeIsEnd, obj, EnemyEDMultiAttack2Step1, obj);
        break;
    case ATTACK_HOLD:                       /* until he gets free */
        sgQuatMulVector(tpos, EnemyObjCharaRot(obj), ew->attack_pos);
        sgVector3Add(tpos, EnemyObjCharaPos(obj), tpos);
        if (!EnemyGhostCommonPlayerBattleHitSetHeartPos(tpos)) {
            EnemyGhostCommonSoundStop(obj);
            ew->attack_success++;
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_ATT2C);
            EnemyObjNextSubStep(obj);
        }
        break;
    case ATTACK_MISSED:                     /* BUG (original): what hurts is a ball of 50 cm around its middle (pos), not around its head (tpos) */
        EnemyObjGetCharaBonePos(obj, MULTI_BONE_HEAD, tpos);
        EnemyBattleAttackChangePos(obj, 0, pos, METER(0.5f));
    /* fall through */
    case ATTACK_LET_GO:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDMultiAttackEnd, obj);
        break;
    }
}

/* Gets away from him for 5 to 10 seconds: to a place 2 m from him, behind him to one side; once he looks away from it, straight on; and if it comes
   too near him, backwards. After 5 seconds it may attack again. At the end it floats about, or, if it cannot be seen, it may go into a wall, more
   likely the less health it has. */
// XBOX 0x000b6140 PC 0x004b1950
static void EnemyMultiControlLeave(sfObj *obj)
{
    EnemyMultiWork *ew;
    float *pos, *ppos, *prot;
    sgVec4 rot, vec, tpos;
    float dt, d;
    int lr;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    prot = EnemyGetPlayerRot(ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        EnemyMultiAnimeSet(obj, EN_MULTI_ANM_WLK);
        EnemyObjSetMode(obj, MULTI_MODE_NORMAL);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeight(obj, EnemyObjCharaScale(obj) * NORMAL_HEIGHT);
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CIRCLELIMIT);
        EnemyGhostCommonFeetSwingStart(obj);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        ew->timer = (sgMathRandF() + 1.0f) * 5.0f;
        ew->timer2 = 5.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case LEAVE_TO_HIS_BACK:                 /* mostly on the side where the ghost is: measuring the room there fails
                                                   (EnemyClWhichRoundRightOrLeft) */
        sgVector3Sub(vec, ppos, pos);
        vec[1] = 0.0f;
        d = EnemyCalcDirDiff(vec, prot);
        if (d > 0.0f) EnemyObjNextSubStep(obj);
        lr = EnemyClWhichRoundRightOrLeft(pos, ppos, METER(1.0f));
        if (lr == 0) lr = EnemyWhichRightOrLeft(vec, prot);
        EnemyQuatToVectorZ(vec, prot);
        sgVector3Scale(vec, vec, METER(-2.0f));
        if (lr >= 0) {
            sgQuatMulVector(vec, (float *)en_quat_rot_y_60, vec);
        } else {
            sgQuatMulVector(vec, (float *)en_quat_rot_y_300, vec);
        }
        sgVector3Add(tpos, ppos, vec);
        break;
    case LEAVE_STRAIGHT:
        EnemyClSetTargetEvadeWall(tpos, pos, rot, METER(2.0f));
        break;
    case LEAVE_BACKWARDS:
        if (EnemyClCheckLastCollidePlayer(obj)) ew->timer2 -= EnemySecondPerFrame() * 2.0f;
        if (ew->timer <= 0.0f) {
            if (EnemyBattleDiceHP(obj, 0.0f, 100.0f) || !EnemyCheckCharaClip(obj)) {
                EnemyObjSetStep(obj, MULTI_STEP_WANDER);
            } else {
                EnemyObjSetStep(obj, MULTI_STEP_THROUGH_WALL);
            }
        } else if (ew->timer2 <= 0.0f) {
            EnemyMultiSetEventAttackCheck(obj);
        }
        EnemyQuatToVectorZ(vec, rot);
        sgVector3Scale(vec, vec, -EnemyParameterMoveSpeed(ENEMY_KIND_MULTI, EnemyObjParameterType(obj)) * dt);
        EnemyClAddMove(obj, vec);
        return;
    }

    if (ew->timer <= 0.0f) {
        if (EnemyBattleDiceHP(obj, 0.0f, 100.0f) || !EnemyCheckCharaClip(obj)) {
            EnemyObjSetStep(obj, MULTI_STEP_WANDER);
        } else {
            EnemyObjSetStep(obj, MULTI_STEP_THROUGH_WALL);
        }
    } else if (EnemyMeasureTargetDistXZSq(ppos, pos) < BODY_SIZE * BODY_SIZE) {
        ew->timer = (sgMathRandF() + 1.0f) * 5.0f;
        EnemyMultiAnimeSet(obj, EN_MULTI_ANM_WLKB);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CIRCLELIMIT);
        EnemyObjSetSubStep(obj, LEAVE_BACKWARDS);
    } else if (ew->timer2 <= 0.0f) {
        EnemyMultiSetEventAttackCheck(obj);
    }

    EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, dt * (PI / 3));
    EnemyObjSetCharaRot(obj, rot);
    EnemyQuatToVectorZ(vec, rot);
    sgVector3Scale(vec, vec, EnemyParameterMoveSpeed(ENEMY_KIND_MULTI, EnemyObjParameterType(obj)) * ew->move_speed * dt);
    EnemyClAddMove(obj, vec);
}

/* Into a wall, or through a thin one (EnemyGhostCommonThroughWall). On the way there it still looks out for the player, unless it has seized him
   since it last came out of a wall. In the wall it waits for 1 to 3 seconds, then it looks for a way out near him. */
// XBOX 0x000b6540 PC 0x004b1dd0
static void EnemyMultiControlThroughWall(sfObj *obj)
{
    EnemyMultiWork *ew;
    int r;

    ew = EnemyObjWork(obj);
    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemyMultiAnimeSet(obj, EN_MULTI_ANM_WLK);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyObjSetMode(obj, MULTI_MODE_NORMAL);
    } else if (EnemyObjSubStep(obj) == THROUGH_INSIDE) {
        if (ew->timer <= 0.0f) EnemyObjSetStep(obj, MULTI_STEP_CHASE_IN_WALL);
        return;
    }
    multi_through_parameter.move_speed = EnemyParameterMoveSpeed2(ENEMY_KIND_MULTI, EnemyObjParameterType(obj));
    r = EnemyGhostCommonThroughWall(obj, &multi_through_parameter);
    switch (r) {
    case GHOST_THROUGH_NO_WAY:
        EnemyObjSetStep(obj, MULTI_STEP_WANDER);
        break;
    case GHOST_THROUGH_ON_WAY:
        if (ew->attack_success == 0) EnemyMultiSetEventPlayerCheck(obj);
        break;
    case GHOST_THROUGH_INSIDE:
        ew->timer = sgMathRandF() * 2.0f + 1.0f;
        EnemyObjSetSubStep(obj, THROUGH_INSIDE);
        break;
    case GHOST_THROUGH_BEHIND:
        EnemyObjSetStep(obj, MULTI_STEP_CHASE);
        break;
    }
}

/* Moves about inside the wall: 2.5 times its faster speed outside (MoveSpeed2) until it has found a place to come out in front of the player, then
   ten times. Outside, that speed is multiplied by move_speed too, which is around 2 while it hunts him; in here it is not. Nothing can hit it
   meanwhile. */
// XBOX 0x000b24e0 PC 0x004adc80
static void EnemyMultiControlChaseInWall(sfObj *obj)
{
    int r;

    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemyObjSetMode(obj, MULTI_MODE_IN_WALL);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
    }
    multi_in_wall_parameter.move_speed = EnemyParameterMoveSpeed2(ENEMY_KIND_MULTI, EnemyObjParameterType(obj)) * 10.0f;
    r = EnemyGhostCommonInWall(obj, &multi_in_wall_parameter);
    switch (r) {
    case GHOST_IN_WALL_READY:
        EnemyObjSetStep(obj, MULTI_STEP_APPEAR_FROM_WALL);
        break;
    case GHOST_IN_WALL_THIN:
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyObjSetStep(obj, MULTI_STEP_THROUGH_WALL);
        break;
    case GHOST_IN_WALL_ROOM:                /* never: for points in the room, and no scene has any */
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyObjSetStep(obj, MULTI_STEP_CHASE);
        break;
    }
}

/* Comes out of the wall (EnemyGhostCommonAppearFromWall), and hunts him. Its curse is twice as strong meanwhile (EnemyMultiSetExtentDamage). */
// XBOX 0x000b2580 PC 0x004add20
static void EnemyMultiControlAppearFromWall(sfObj *obj)
{
    EnemyMultiWork *ew;
    int r;

    ew = EnemyObjWork(obj);
    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemyObjSetMode(obj, MULTI_MODE_APPEAR);
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
    }
    multi_appear_parameter.move_speed = EnemyParameterMoveSpeed2(ENEMY_KIND_MULTI, EnemyObjParameterType(obj));
    r = EnemyGhostCommonAppearFromWall(obj, &multi_appear_parameter);
    switch (r) {
    case GHOST_APPEAR_COMING:
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        break;
    case GHOST_APPEAR_OUT:
        EnemyObjSetMode(obj, MULTI_MODE_NORMAL);
        break;
    case GHOST_APPEAR_FINISHED:
        ew->attack_success = 0;
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyObjSetStep(obj, MULTI_STEP_CHASE);
        break;
    }
}

/* The player has bumped into it, which counts only at the easy level. If he is in front of it, it mostly attacks at once; otherwise it
   flinches and turns to him. */
// XBOX 0x000b6680 PC 0x004b1ed0
static void EnemyMultiControlPush(sfObj *obj)
{
    float *pos, *ppos, *rot;
    sgVec4 vec, rrot;

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyGhostCommonStainDisappear(obj);
        pos = EnemyObjCharaCenterPos(obj);
        rot = EnemyObjCharaRot(obj);
        ppos = EnemyGetPlayerPos(EnemySearchNearestPlayer(pos));
        sgVector3Sub(vec, ppos, pos);
        sgQuatConjugate(rrot, rot);
        sgQuatMulVector(vec, rrot, vec);
        if (vec[2] > 0.0f) {
            if (sgMathRandF() < 0.8f && EnemyMayAttackPlayer(ENEMY_PLAYER_TYPE_PLAYER)) {
                EnemyObjSetStep(obj, MULTI_STEP_ATTACK);
                return;
            }
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_DMH1);
        } else {
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_DMH2);
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyObjSetMode(obj, MULTI_MODE_NORMAL);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeight(obj, EnemyObjCharaScale(obj) * NORMAL_HEIGHT);
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CIRCLELIMIT);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyObjNextSubStep(obj);
        break;
    case PUSH_FLINCH:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDMultiPushEnd, obj);
        break;
    case PUSH_END:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, MULTI_STEP_CHASE);
        break;
    }
    if (EnemyObjAnimeNum(obj) == EN_MULTI_ANM_DMH1 || EnemyObjAnimeNum(obj) == EN_MULTI_ANM_DMH2) {
        /* nothing happens here; the prototype has the empty question too */
    }
    if (EnemyClCheckLastCollidePlayer(obj)) {
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, EnemyObjCharaCenterPos(obj), EnemySecondPerFrame() * PI);
    }
}

/* It has been hit. From the kind of hit and its direction follows the animation, and from that whether it stays up (NORMAL), falls (DOWN), is held
   by the chainsaw or stunned by the spray. It lets go of the player and of its point in the wall. Further hits: EnemyEDMultiAdditionalDamage. */
// XBOX 0x000b2620 PC 0x004addc0
static void EnemyMultiControlDamage(sfObj *obj)
{
    EnemyMultiWork *ew;
    float tlimit, dt;                       /* dt: never read */
    EnemyBattleDamage bd;
    sgVec4 dir, rrot;
    int motion, d;
    float s;
    EnemyMultiSubStepDamage nextstep;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    EnemyEventAnnul((int (*)(void *))EnemyClCheckLastCollidePlayer, obj);
    switch (EnemyObjSubStep(obj)) {
    case EN_MULTI_SS_DAMAGE_INIT:
        EnemyGhostCommonPlayerRelease();
        EnemyClExistPlayerMove(obj);
        EnemyGhostCommonStainDisappear(obj);
        EnemyGhostCommonStickyCut(obj);
        EnemyGhostCommonSoundStop(obj);
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
        EnemyGhostCommonEnterPointUnlock(obj);
        EnemyBattleAttackEndAll(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CIRCLELIMIT);
        EnemyGhostCommonFeetSwingStop(obj);

        EnemyBattleDamageSynthesize(&bd, obj);
        if (EnemyBattleDamageSoundType(bd.kind)) {
            EnemySoundCallT(obj, SE_GHOST_DAMAGE);
        } else {
            EnemySoundCallTR(obj, SE_GHOST_DAMAGE_S, 1.0f);
        }

        /* dir: the hit as the ghost sees it; d: 1: its endurance is used up, it falls */
        sgQuatConjugate(rrot, EnemyObjCharaRot(obj));
        sgQuatMulVector(dir, rrot, bd.dir);
        if (EnemyBattleReduceHP(obj, bd.damage) <= 0.0f) d = 1;
        else d = 0;
        motion = EnemyBattleDamageAnime(bd.type, dir, d);
        if (BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT) {      /* a silver bullet takes all its health */
            EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
            if (dir[2] > 0.0f) d = 1;
            else d = 0;
            motion = EN_BDANM_XXG1 + d;
        }
        switch (motion) {
        case EN_BDANM_XXP1:
        case EN_BDANM_XXS1:
        case EN_BDANM_XXG1:
        case EN_BDANM_XXC1:
            ew->falling_direction = MULTI_ON_BACK;
            break;
        default:
            ew->falling_direction = MULTI_ON_FACE;
            break;
        }

        s = 1.0f;                           /* the speed of the animation */
        ew->counter = 0;
        ew->same_attack = 0;
        if (motion != EN_BDANM_EXTRA) {
            if (motion == EN_BDANM_DMC) {
                nextstep = EN_MULTI_SS_DAMAGE_CHAINSAW;
                ew->timer = 0.0f;
            } else if (EnemyBattleAnimeIsDown(motion)) {
                nextstep = EN_MULTI_SS_DAMAGE_DOWN;
                s = sgMathRandF() * 0.5f + 1.0f;
            } else {
                nextstep = EN_MULTI_SS_DAMAGE_NORMAL;
                s = sgMathRandFs() * 0.4f + 1.0f;
            }
            motion += EN_MULTI_ANM_DMH1;
        } else {
            switch (bd.kind) {
            case BAK_PLAYER_SPRAY:
                motion = EN_MULTI_ANM_NT3;
                ew->timer = 0.0f;
                nextstep = EN_MULTI_SS_DAMAGE_SPRAY;
                break;
            default:
                motion = EN_MULTI_ANM_DMH1;
                nextstep = EN_MULTI_SS_DAMAGE_NORMAL;
                break;
            }
        }

        sgVector3Scale(dir, bd.dir, bd.shock);
        sgVector3Add(ew->hitback, ew->hitback, dir);
        EnemyMultiAnimeSet(obj, motion);
        EnemyAnimeSetSpeed(obj, s);
        EnemyObjSetMode(obj, MULTI_MODE_DAMAGE);
        if (nextstep == EN_MULTI_SS_DAMAGE_DOWN) {
            EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
            EnemyObjSetCenterHeight(obj, BODY_SIZE);
            EnemyClMovePartChangeSize(obj, BODY_SIZE);
            EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        } else {
            EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY);
            EnemyGhostCommonSetHeight(obj, EnemyObjCharaScale(obj) * METER(-1.0f));
        }
        if (nextstep == EN_MULTI_SS_DAMAGE_DOWN && EnemyBattleDamageIsExorcism(bd.kind)) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
            EnemyObjSetStep(obj, MULTI_STEP_EXORCISM_DOWN);
            EnemyObjSetSubStep(obj, EXORCISM_FALL);
        } else {
            EnemyObjSetSubStep(obj, nextstep);
        }
        break;
    case EN_MULTI_SS_DAMAGE_NORMAL:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, MULTI_STEP_ESCAPE);
        break;
    case EN_MULTI_SS_DAMAGE_DOWN:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, MULTI_STEP_DOWN);
        break;
    case EN_MULTI_SS_DAMAGE_CHAINSAW:       /* until the saw has not touched it for 0.8 seconds */
        if (ew->timer >= 0.8f) {
            if (EnemyBattleHP(obj) <= 0.0f) {
                EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
                EnemyObjSetCenterHeight(obj, BODY_SIZE);
                EnemyClMovePartChangeSize(obj, BODY_SIZE);
                EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
                EnemyMultiAnimeSet(obj, EN_MULTI_ANM_XXC1 + ew->falling_direction);
                EnemyObjSetSubStep(obj, EN_MULTI_SS_DAMAGE_DOWN);
            } else {
                EnemyMultiAnimeSet(obj, EN_MULTI_ANM_DMCB);
                EnemyObjSetSubStep(obj, EN_MULTI_SS_DAMAGE_NORMAL);
            }
        }
        break;
    case EN_MULTI_SS_DAMAGE_SPRAY:          /* the spray holds it for 7, 5 or 3 seconds, by the difficulty level */
        tlimit = 9.0f - itof(EnemyActionLevelNow()) * 2.0f;
        if (ew->timer >= tlimit) EnemyObjSetStep(obj, MULTI_STEP_CHASE);
        break;
    case EN_MULTI_SS_DAMAGE_COUNTER:        /* it strikes back a second before the animation ends */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon1, obj, obj, MULTI_STEP_ATTACK);
        break;
    }
}

/* After a hit that did not make it fall: the more health it has, the more likely it goes round to his back at once (ROUND); otherwise it backs away
   for 3 to 8 seconds, and attacks if he follows it. */
// XBOX 0x000b68e0 PC 0x004b2150
static void EnemyMultiControlEscape(sfObj *obj)
{
    EnemyMultiWork *ew;
    float *pos;
    sgVec4 rot, trot, vec, tpos;
    float dt, d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        if (EnemyBattleDiceHP(obj, 0.0f, 100.0f)) {
            EnemyObjSetStep(obj, MULTI_STEP_ROUND);
            return;
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        EnemyMultiAnimeSet(obj, EN_MULTI_ANM_WLKB);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CIRCLELIMIT);
        EnemyGhostCommonFeetSwingStart(obj);
        EnemyObjSetMode(obj, MULTI_MODE_NORMAL);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeight(obj, EnemyObjCharaScale(obj) * NORMAL_HEIGHT);
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        ew->timer = sgMathRandF() * 5.0f + 3.0f;
        ew->timer2 = 1.5f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case ESCAPE_BACKWARDS:
        if (ew->timer2 <= 0.0f && EnemyClCheckLastCollidePlayer(obj)) {
            EnemyObjSetStep(obj, MULTI_STEP_CHASE);
            return;
        }
        sgQuatMul(trot, sg_vector_unit_y, rot);         /* half a turn: the way behind it */
        EnemyClSetTargetEvadeWall(tpos, pos, trot, METER(2.0f));
        break;
    }

    if (ew->timer <= 0.0f) {
        if (EnemyBattleDiceHP(obj, 0.0f, 100.0f) || !EnemyCheckCharaClip(obj)) {
            EnemyObjSetStep(obj, MULTI_STEP_WANDER);
        } else {
            EnemyObjSetStep(obj, MULTI_STEP_THROUGH_WALL);
        }
    } else if (ew->timer2 <= 0.0f) {
        EnemyMultiSetEventAttackCheck(obj);
    }

    EnemyTurnToTargetHorizontalLimitAngle(trot, pos, tpos, dt * (PI / 3));
    sgQuatMul(rot, sg_vector_unit_y, trot);
    EnemyObjSetCharaRot(obj, rot);
    EnemyQuatToVectorZ(vec, rot);
    d = -EnemyParameterMoveSpeed2(ENEMY_KIND_MULTI, EnemyObjParameterType(obj));
    sgVector3Scale(vec, vec, d * ew->move_speed * dt);
    EnemyClAddMove(obj, vec);
}

/* Goes round him in a circle of 2 m, for two seconds at most, until it is behind him; then it hunts him again (CHASE). */
// XBOX 0x000b2ad0 PC 0x004ae280
static void EnemyMultiControlRound(sfObj *obj)
{
    EnemyMultiWork *ew;
    float *pos, *ppos;
    sgVec4 tpos, vec;
    float r1, r2, d, df, dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyGhostCommonStainDisappear(obj);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CIRCLELIMIT);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyMultiAnimeSet(obj, EN_MULTI_ANM_NT);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyObjSetMode(obj, MULTI_MODE_NORMAL);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetPath(obj);
        ew->timer = 2.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case ROUND_GO:                          /* r1: where it is, from the way he looks: 0 in front of him. The next place is 60 degrees further on */
        sgVector3Sub(vec, pos, ppos);
        r1 = sgVu0Atan(vec);
        r2 = EnemyQuatToAngle(EnemyGetPlayerRot(ENEMY_PLAYER_TYPE_PLAYER));
        r1 = sgMathAngleRegulateF(r1 - r2);
        if (r1 < -PI * 2 / 3 || r1 > PI * 2 / 3) {
            d = PI;
        } else if (r1 < 0.0f) {
            d = r1 - PI / 3;
        } else {
            d = r1 + PI / 3;
        }
        sgVu0SinCos(vec, d + r2);
        sgVector3Scale(vec, vec, METER(2.0f));
        sgVector3Add(tpos, ppos, vec);
        EnemyClCheckRepelWallLine(tpos, ppos, EN_CL_POLY_ANY);
        if (EnemyClCheckHitSphereEnemyTarget(0, tpos, BODY_SIZE, obj)) {          /* somebody else is there */
            EnemyObjSetStep(obj, MULTI_STEP_CHASE);
            break;
        }
        EnemyGhostCommonSearchPath(obj, tpos, tpos, pos, BODY_SIZE, METER(2.0f));
        sgVector3Sub(vec, tpos, pos);
        vec[1] = 0.0f;
        sgVector3Normalize(vec, vec);
        /* BUG (original): the speed of type 0, whatever type it is, so the others are slower here than they should be */
        sgVector3Scale(vec, vec, EnemyParameterMoveSpeed2(ENEMY_KIND_MULTI, MULTI_TYPE_COMMON) * dt);
        EnemyClAddMove(obj, vec);
        EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
        df = EnemyGetPlayerDirDiff2XZ(ENEMY_PLAYER_TYPE_PLAYER, vec);
        d = EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER);
        if (df >= COS30 || ew->timer <= 0.0f || d > METER(5.0f)) EnemyObjSetStep(obj, MULTI_STEP_CHASE);
        EnemyGhostCommonSetHeightTarget(obj, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER)[1] - FLOAT_HEIGHT);
        break;
    }
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, dt * PI);
}

/* It lies on the floor. Without health it stays there for one to two minutes; with some left it gets up at once if it still has endurance or, by
   chance, if it has much health (above half always), otherwise after 3 to 10 seconds. As long as it lies (DYING) the player can pin it down with a
   sword (EnemyEDMultiFinish). */
// XBOX 0x000b6b50 PC 0x004b23a0
static void EnemyMultiControlDown(sfObj *obj)
{
    EnemyMultiWork *ew;

    ew = EnemyObjWork(obj);
    EnemyEventAnnul((int (*)(void *))EnemyClCheckLastCollidePlayer, obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
    case DOWN_REMEMBERED:
    case DOWN_RELEASED:
        if (EnemyObjSubStep(obj) == DOWN_RELEASED) {
            EnemyGhostCommonSetDownTimer(obj, sgMathRandF() * 3.0f + 2.0f);
        } else if (EnemyObjSubStep(obj) != DOWN_REMEMBERED) {
            if (EnemyBattleHP(obj) <= 0.0f) {
                EnemyGhostCommonSetDownTimer(obj, (sgMathRandF() + 1.0f) * 60.0f);
            } else if (EnemyBattleEndurance(obj) > 0.0f || EnemyBattleDiceHP(obj, 0.0f, 50.0f)) {
                EnemyGhostCommonSetDownTimer(obj, 0.0f);
            } else {
                EnemyGhostCommonSetDownTimer(obj, sgMathRandF() * 7.0f + 3.0f);
            }
        }
        EnemyObjSetCenterHeight(obj, BODY_SIZE);
        EnemyClMovePartChangeSize(obj, BODY_SIZE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyClSetPriority(obj, EN_CL_PRIO_HEAVY);
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        if (EnemyGhostCommonDownTimer(obj) > 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        } else {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        }
        EnemyObjSetSubStep(obj, DOWN_LIE);
        break;
    case DOWN_LIE:                          /* now and then it stirs, and then lies a little longer */
        if (EnemyGhostCommonDownTimer(obj) <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            ew->timer = 0.1f;
            EnemyObjSetSubStep(obj, DOWN_RISE);
        } else if (sgMathRandF() < 0.001f) {
            EnemyGhostCommonAddDownTimer(obj, sgMathRandF() * 5.0f + 1.0f);
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_ROTU + ew->falling_direction);
        } else if (EnemyObjAnimeNum(obj) != EN_MULTI_ANM_DNT1 && EnemyObjAnimeNum(obj) != EN_MULTI_ANM_DNT2 && EnemyAnimeIsEnd(obj)) {
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_DNT1 + ew->falling_direction);
        }
        break;
    case DOWN_RISE:
        if (ew->timer <= 0.0f) {
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_UPU + ew->falling_direction);
            EnemyObjNextSubStep(obj);
        }
        break;
    case DOWN_GET_UP:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDMultiRevival, obj);
        break;
    }
}

/* Something holy has struck it down: a candle or the medallion (EnemyMultiCheckExorcismDamage), or a silver bullet. Like DOWN, but
   without health it lies for 10 to 20 minutes. */
// XBOX 0x000b6e10 PC 0x004b2660
static void EnemyMultiControlExorcismDown(sfObj *obj)
{
    EnemyMultiWork *ew;

    ew = EnemyObjWork(obj);
    EnemyEventAnnul((int (*)(void *))EnemyClCheckLastCollidePlayer, obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyClExistPlayerMove(obj);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyGhostCommonSetTransparency(obj, 0.0f);
        EnemyGhostCommonStainDisappear(obj);
        EnemyGhostCommonStickyCut(obj);
        EnemyGhostCommonSoundStop(obj);
        EnemyGhostCommonPlayerRelease();
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
        EnemyBattleAttackEndAll(obj);
        EnemyClSetPriority(obj, EN_CL_PRIO_HEAVY);
        EnemySoundCallT(obj, SE_GHOST_DAMAGE_S);
        ew->down_count = 0;
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_DYING) {              /* it lies already */
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_DNT1 + ew->falling_direction);
            EnemyGhostCommonSetDownTimer(obj, (sgMathRandF() + 1.0f) * 600.0f);
            EnemyObjSetSubStep(obj, EXORCISM_LIE);
            break;
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyGhostCommonFeetSwingStop(obj);
        ew->falling_direction = sgMathRandF() < 0.5f ? MULTI_ON_FACE : MULTI_ON_BACK;
        EnemyMultiAnimeSet(obj, EN_MULTI_ANM_XXC1 + ew->falling_direction);
        EnemyObjSetCenterHeight(obj, BODY_SIZE);
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        EnemyClMovePartChangeSize(obj, BODY_SIZE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyGhostCommonEnterPointUnlock(obj);
        EnemyObjSetMode(obj, MULTI_MODE_DAMAGE);
        EnemyObjNextSubStep(obj);
        break;
    case EXORCISM_FALL:
        if (EnemyAnimeIsEnd(obj) || EnemyAnimeIsLoop(obj)) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_DNT1 + ew->falling_direction);
            if (EnemyBattleHP(obj) <= 0.0f) {
                EnemyGhostCommonSetDownTimer(obj, (sgMathRandF() + 1.0f) * 600.0f);
            } else {
                EnemyGhostCommonSetDownTimer(obj, sgMathRandF() * 3.0f);
            }
            EnemyObjNextSubStep(obj);
        }
        break;
    case EXORCISM_LIE:
        if (EnemyGhostCommonDownTimer(obj) <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            ew->timer = 0.1f;
            EnemyObjSetSubStep(obj, EXORCISM_RISE);
        }
        break;
    case EXORCISM_RISE:
        if (ew->timer <= 0.0f) {
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_UPU + ew->falling_direction);
            EnemyObjNextSubStep(obj);
        }
        break;
    case EXORCISM_GET_UP:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDMultiRevival, obj);
        break;
    }
}

/* A sword pins it to the floor (player_sword.c). It moans, and now and then it writhes. When the player pulls the sword out it soon gets up. */
// XBOX 0x000b2dc0 PC 0x004ae5e0
static void EnemyMultiControlFinished(sfObj *obj)
{
    EnemyMultiWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyGhostCommonSoundCall(obj, SE_GHOST_PINNED);
    /* fall through */
    case FINISHED_NOW:
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        EnemyClMovePartChangeSize(obj, 0.0f);
        EnemyClMovePartUpdateByCenter(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyGhostCommonFeetSwingStop(obj);
        if (EnemyObjSubStep(obj) == FINISHED_NOW) {
            ew->timer = 1.0f;
            EnemyObjSetSubStep(obj, FINISHED_FIRST_SECOND);
            break;
        }
        switch (EnemyObjAnimeNum(obj)) {
        case EN_MULTI_ANM_DNT2:
        case EN_MULTI_ANM_ROTD:
        case EN_MULTI_ANM_TDMD:
            ew->falling_direction = MULTI_ON_FACE;
            break;
        default:
            ew->falling_direction = MULTI_ON_BACK;
            break;
        }
        EnemyObjNextSubStep(obj);
        break;
    case FINISHED_WRITHE:                   /* writhes, or has begun to lie there */
        if (EnemyAnimeIsEnd(obj)) {
            EnemyGhostCommonSoundCall(obj, SE_GHOST_PINNED);
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_DNT1 + ew->falling_direction);
            EnemyObjNextSubStep(obj);
        }
    /* fall through */
    case FINISHED_LIE:
        if (EnemyGhostCheckRemoveSword(obj)) {
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_ROTU + ew->falling_direction);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
            ew->down_count = 0;
            EnemyGhostCommonDeleteBlockHit(obj);
            EnemyGhostCommonSoundStop(obj);
            EnemyObjSetStep(obj, MULTI_STEP_DOWN);
            EnemyObjSetSubStep(obj, DOWN_RELEASED);
            break;
        }
        if (EnemyObjAnimeNum(obj) < EN_MULTI_ANM_TDMU && sgMathRandF() < 0.001f) {
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_TDMU + ew->falling_direction);
            EnemyObjSetSubStep(obj, FINISHED_WRITHE);
        }
        break;
    case FINISHED_FIRST_SECOND:
        if (ew->timer <= 0.0f) {
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_TDMU + ew->falling_direction);
            EnemySoundCallT(obj, SE_GHOST_DAMAGE);
            EnemyObjSetSubStep(obj, FINISHED_WRITHE);
        }
        break;
    }
}

/* The one that lies pinned down from the beginning, in scene 7 of the building world, and holds a key; its sword is there from the start of the game
   (PlayerSwordInitAtGameStart). When the player has taken the key it is a pinned ghost like any other. */
// XBOX 0x000b3000 PC 0x004ae830
static void EnemyMultiControlEvent(sfObj *obj)
{
    EnemyMultiWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_EVENT);
        EnemyMultiAnimeSet(obj, EN_MULTI_ANM_KEY);
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyClMovePartChangeSize(obj, 120.0f);
        EnemyObjSetCenterHeight(obj, 120.0f);
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        EnemyObjSetMode(obj, MULTI_MODE_DAMAGE);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyClMovePartUpdateByCenter(obj);
        EnemyGhostCommonSoundCall(obj, SE_GHOST_PINNED);
        ew->falling_direction = MULTI_ON_BACK;
        EnemyGhostCommonSetBlockHit(obj, METER(1.0f), METER(0.5f));             /* no effect: see set_block_hit in en_ghost_common.c */
        EnemyObjNextSubStep(obj);
        break;
    case EVENT_HOLD_KEY:
        if (EnemyCheckEventHappen(ENEMY_EVENT_GET_GHOSTS_KEY)) {
            EnemyEventClear(ENEMY_EVENT_GET_GHOSTS_KEY);
            EnemyClMovePartChangeSize(obj, BODY_SIZE);
            EnemyObjSetCenterHeight(obj, BODY_SIZE);
            EnemyGhostCommonDeleteBlockHit(obj);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_KNT);
            EnemyObjSetStep(obj, MULTI_STEP_FINISHED);
        }
        break;
    }
}

/* ---------------------------------------------------------------- what the steps share */

/* Its curse: hurts the player when he is near (player_battle_curse.c), twice as much while it comes out of a wall, three times when he has bumped
   into it. From inside a wall too; but not while it holds him, falls, lies, or is pinned down. */
// XBOX 0x000b3180 PC 0x004ae9a0
static void EnemyMultiSetExtentDamage(sfObj *obj)
{
    int anime;
    float d;

    d = 1.0f;
    switch (EnemyObjStep(obj)) {
    case MULTI_STEP_APPEAR_FROM_WALL:
        d = 2.0f;
        break;
    case MULTI_STEP_PUSH:
        d = 3.0f;
        break;
    }
    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_DAMAGE:
        anime = EnemyObjAnimeNum(obj);
        if ((anime >= EN_MULTI_ANM_XXP1 && anime <= EN_MULTI_ANM_XXC2) || (anime >= EN_MULTI_ANM_DNT1 && anime <= EN_MULTI_ANM_ROTD)) break;
    /* fall through */
    case ENEMY_CONDITION_NORMAL:
    case ENEMY_CONDITION_CAUTION:
    case ENEMY_CONDITION_CHASE:
    case ENEMY_CONDITION_ESCAPE:
    case ENEMY_CONDITION_BATTLE:
    case ENEMY_CONDITION_INVINCIBLE:
    case ENEMY_CONDITION_RISE:
    case ENEMY_CONDITION_SPECIAL:
    case ENEMY_CONDITION_HIDDEN:
        EnemyBattleAttackSetDamageExtent(obj, EnemyObjParameterType(obj), 1.0f, d);
        break;
    }
}

/* What candles and the medallion do to it (exorcism_damage): it loses health, thirty times that number, and is slowed down. Without health it falls
   (EXORCISM_DOWN), except inside a wall or while it is just coming out of one. Near one that lies there nothing happens (EnemyMultiSetExtentDamage);
   one that is about to get up lies down again, for five minutes or longer (not if something holy had struck it down before and its get-up animation
   has begun: EXORCISM_GET_UP). BUG (original): the slower animation at the end does not last for the floating forwards and backwards:
   EnemyMultiAnimeSpeedControl, which comes later in the frame, sets their speed again. */
// XBOX 0x000b3230 PC 0x004aea50
static void EnemyMultiCheckExorcismDamage(sfObj *obj)
{
    EnemyMultiWork *ew;
    float d;

    ew = EnemyObjWork(obj);
    d = EnemyBattleGetExorcismDamage(obj);
    if (d > 0.0f) {
        if (EnemyBattleReduceHPOnly(obj, d * 30.0f) <= 0.0f) {
            if (EnemyObjCondition(obj) == ENEMY_CONDITION_HIDDEN) return;
            switch (EnemyObjStep(obj)) {
            case MULTI_STEP_EXORCISM_DOWN:
                EnemyBattleResetExorcismDamage(obj);
                if (EnemyGhostCommonDownTimer(obj) < 300.0f) EnemyGhostCommonSetDownTimer(obj, 300.0f);
                if (EnemyObjSubStep(obj) == EXORCISM_RISE) {
                    EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
                    EnemyObjSetSubStep(obj, EXORCISM_LIE);
                }
                break;
            case MULTI_STEP_FINISHED:
            case MULTI_STEP_EVENT:
                break;
            case MULTI_STEP_DOWN:
                if (EnemyObjSubStep(obj) != DOWN_GET_UP) {
                    EnemyObjSetStep(obj, MULTI_STEP_EXORCISM_DOWN);
                    EnemyObjSetSubStep(obj, EXORCISM_FALL);
                } else {
                    EnemyObjSetStep(obj, MULTI_STEP_EXORCISM_DOWN);
                }
                break;
            case MULTI_STEP_APPEAR_FROM_WALL:
                if (!EnemyGhostCommonCheckAppearFinish(obj)) break;
            /* fall through */
            default:
                EnemyObjSetStep(obj, MULTI_STEP_EXORCISM_DOWN);
                break;
            }
        } else {
            EnemyBattleResetExorcismDamage(obj);
        }
        ew->slowly = sgMathMinF(ew->slowly + EnemySecondPerFrame(), 1.0f);
    } else {
        ew->slowly = sgMathMaxF(ew->slowly - EnemySecondPerFrame(), 0.0f);
    }

    switch (EnemyObjAnimeNum(obj)) {
    case EN_MULTI_ANM_DMH1:
    case EN_MULTI_ANM_DMH2:
    case EN_MULTI_ANM_DMP1:
    case EN_MULTI_ANM_DMP2:
    case EN_MULTI_ANM_DMP3:
    case EN_MULTI_ANM_DMS1:
    case EN_MULTI_ANM_DMS2:
    case EN_MULTI_ANM_DMCA:
    case EN_MULTI_ANM_XXP1:
    case EN_MULTI_ANM_XXP2:
    case EN_MULTI_ANM_XXP3:
    case EN_MULTI_ANM_XXS1:
    case EN_MULTI_ANM_XXS2:
    case EN_MULTI_ANM_XXG1:
    case EN_MULTI_ANM_XXG2:
    case EN_MULTI_ANM_XXC1:
    case EN_MULTI_ANM_XXC2:
    case EN_MULTI_ANM_DMCB:
    case EN_MULTI_ANM_UPU:
    case EN_MULTI_ANM_UPD:
    case EN_MULTI_ANM_DNT1:
    case EN_MULTI_ANM_DNT2:
    case EN_MULTI_ANM_ROTU:
    case EN_MULTI_ANM_ROTD:
    case EN_MULTI_ANM_WA:
    case EN_MULTI_ANM_WPS:
        break;
    default:
        EnemyAnimeSetSpeed(obj, ew->anime_speed * (1.0f - ew->slowly * 0.5f));
        break;
    }
}

/* Tells all enemies within 5 m that this one attacks, for `timer` seconds: MULTI and FLAMES then do not attack, and a MULTI that hunts
   him goes away (LEAVE). */
// XBOX 0x000b3460 PC 0x004aec30
static void EnemyMultiSetAttackCommand(sfObj *obj, float timer)
{
    EnemyCommunicationSet(obj, ENEMY_KIND_MULTI, ENEMY_COM_ATTACK, EnemyObjCharaPos(obj), METER(5.0f), timer);
}

/* Hunts the player (CHASE) as soon as it notices him: it sees him within 10 m and 67 degrees to either side, and within 5 m it need not see him. On
   its way to a wall: 5 m and 45 degrees, and 1 m. (The same would hold while he sneaks, but he never does: PLAYER_STAT_SILENT.) */
// XBOX 0x000b3490 PC 0x004aec60
static void EnemyMultiSetEventPlayerCheck(sfObj *obj)
{
    EnemyMultiWork *ew;
    EnemySenseData *es;

    ew = EnemyObjWork(obj);
    es = ew->player_check;
    es->pos = EnemyObjCharaCenterPos(obj);
    es->rot = EnemyObjCharaRot(obj);
    es->check_height = METER(1.0f);
    es->player = ENEMY_PLAYER_TYPE_PLAYER;
    if (EnemyIsPlayerStealthily(ENEMY_PLAYER_TYPE_PLAYER) || EnemyObjStep(obj) == MULTI_STEP_THROUGH_WALL) {
        es->dist_limit = METER(5.0f);
        es->dist_limit2 = METER(1.0f);
        es->angle_limit = PI / 4;
    } else {
        es->dist_limit = METER(10.0f);
        es->dist_limit2 = METER(5.0f);
        es->angle_limit = PI * 3 / 8;
    }
    es->type = EN_SENSE_TYPE_SIGHT_OF_PLAYER;
    EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, MULTI_STEP_CHASE);
}

/* Attacks as soon as he is within 1.2 m and 45 degrees in front of it, if he can be attacked now and no wall is in between. If another enemy near it
   is attacking, it does not; while it hunts him it then goes away (LEAVE). */
// XBOX 0x000b3550 PC 0x004aecf0
static void EnemyMultiSetEventAttackCheck(sfObj *obj)
{
    EnemyMultiWork *ew;
    EnemySenseData *es;
    int id;

    ew = EnemyObjWork(obj);
    if (!EnemyMayAttackPlayer(ENEMY_PLAYER_TYPE_PLAYER)) return;
    id = EnemyCommunicationSearch(ENEMY_KIND_ALL, ENEMY_COM_ATTACK, EnemyObjCharaPos(obj));
    if (id) {
        if (EnemyCommunicationGetObj(id) != obj && EnemyObjStep(obj) == MULTI_STEP_CHASE) EnemyObjSetStep(obj, MULTI_STEP_LEAVE);
        return;
    }
    if (!EnemyCheckPlayerArrival(ENEMY_PLAYER_TYPE_PLAYER, EnemyObjCharaPos(obj), CHEST_HEIGHT)) return;
    es = ew->player_check2;
    es->pos = EnemyObjCharaCenterPos(obj);
    es->rot = EnemyObjCharaRot(obj);
    es->dist_limit = METER(1.2f);
    es->dist_limit2 = 80.0f;                /* 40 cm */
    es->angle_limit = PI / 4;
    es->check_height = METER(1.0f);
    es->type = EN_SENSE_TYPE_SIGHT_OF_PLAYER;
    es->player = ENEMY_PLAYER_TYPE_PLAYER;
    EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, MULTI_STEP_ATTACK);
}

/* Registers what a hit will do to it in this frame, and the player's bumping into it. As a rule that is the step DAMAGE. While it strikes back or
   gets up a hit only costs health; in the wall, coming out of it, pinned down and in the first half second of its grip it does nothing. */
// XBOX 0x000b7060 PC 0x004b28c0
static void EnemyMultiSetEventDamageCheck(sfObj *obj)
{
    EnemyMultiWork *ew;

    switch (EnemyObjStep(obj)) {
    case MULTI_STEP_THROUGH_WALL:
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_INVINCIBLE) break;
    /* fall through */
    case MULTI_STEP_WANDER:
    case MULTI_STEP_CHASE:
    case MULTI_STEP_LEAVE:
    case MULTI_STEP_ESCAPE:
    case MULTI_STEP_ROUND:
        EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, MULTI_STEP_DAMAGE);
        if (EnemyActionLevelNow() < GAME_LEVEL_NORMAL)
            EnemyEventSetChangeStep((int (*)(void *))EnemyClCheckLastCollidePlayer, obj, obj, MULTI_STEP_PUSH);
        break;
    case MULTI_STEP_ATTACK:
    case MULTI_STEP_ATTACK2:
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_INVINCIBLE) {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDBattleDamageReduceHP, obj);
            break;
        }
        if (EnemyObjAnimeNum(obj) == EN_MULTI_ANM_ATT1B || EnemyObjAnimeNum(obj) == EN_MULTI_ANM_ATT2B) {
            ew = EnemyObjWork(obj);
            if (ew->timer > 0.0f) break;
        }
    /* fall through */
    case MULTI_STEP_PUSH:
        EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, MULTI_STEP_DAMAGE);
        break;
    case MULTI_STEP_APPEAR_FROM_WALL:
        if (EnemyGhostCommonCheckAppearFinish(obj)) EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, MULTI_STEP_DAMAGE);
        break;
    case MULTI_STEP_DAMAGE:
        EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDMultiAdditionalDamage, obj);
        break;
    case MULTI_STEP_DOWN:
        EnemyEventSet(EnemyEDGhostCheckFinish, obj, EnemyEDMultiFinish, obj);
        if (EnemyObjSubStep(obj) < DOWN_RISE) {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDMultiAdditionalDamageDown, obj);
        } else {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDBattleDamageReduceHP, obj);
        }
        break;
    case MULTI_STEP_EXORCISM_DOWN:
        EnemyEventSet(EnemyEDGhostCheckFinish, obj, EnemyEDMultiFinish, obj);
        if (EnemyObjSubStep(obj) == EXORCISM_LIE) {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDMultiAdditionalDamageDown, obj);
        } else {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDBattleDamageReduceHP, obj);
        }
        break;
    }
}

/* ---------------------------------------------------------------- what registered events do. EnemyObjCheckAndSetStepChangeFlag returns 1 if
   something else has changed the step in this frame already: then they leave it alone */

/* It has arrived: a new place to go to. */
static void EnemyEDMultiWanderResetTarget(void *obj, int result) { if (!EnemyObjCheckAndSetStepChangeFlag(obj)) EnemyObjPrevSubStep(obj); }
/* It has reached out: does it get hold of him? Its hand must be past his heart or within 70 cm of it, and he must have his face or his back to it.
   He is turned that way exactly. The grip lasts 4 seconds at most and costs him ATTACK_POINT_SEIZE. */
// XBOX 0x000b3660 PC 0x004aedc0
static void EnemyEDMultiAttackStep1(void *obj, int result)
{
    EnemyMultiWork *ew;
    sgVec4 tpos, ppos, dir, vec, rot;
    float d, d2;

    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    ew = EnemyObjWork(obj);
    ew->counter = 0;
    EnemyObjGetCharaBonePos(obj, MULTI_BONE_HAND, tpos);
    EnemyQuatToVectorZ(dir, EnemyObjCharaRot(obj));
    d = EnemyGetPlayerDirDiff2XZ(ENEMY_PLAYER_TYPE_PLAYER, dir);
    if (!EnemyIsPlayerInDamage(ENEMY_PLAYER_TYPE_PLAYER) && EnemyGhostCommonCheckPlayerArrival(obj, CHEST_HEIGHT) &&
        (d <= -COS45 || d >= COS45)) {
        EnemyGhostCommonPlayerBattleHitGetHeartPos(ppos);
        sgVector3Sub(vec, ppos, tpos);
        d2 = sgVector3Dot(vec, dir);
        if ((d2 <= 0.0f || EnemyMeasureTargetDistXZSq(ppos, tpos) <= METER(0.7f) * METER(0.7f)) &&
            EnemyGhostCommonPlayerBattleHitHoldSetHeart(4.0f,
                                                         EnemyParameterAttackPoint(ENEMY_KIND_MULTI, EnemyObjParameterType(obj), ATTACK_POINT_SEIZE))) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_SEIZE);
            if (d < 0.0f) d = PI;
            else d = 0.0f;
            EnemyPlayerTurnAngle(ENEMY_PLAYER_TYPE_PLAYER, sgMathAngleRegulateF(EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER) + d));
            EnemyGhostCommonPlayerBattleHitSetHeartPos(tpos);
            EnemyGhostCommonSoundCall(obj, SE_GHOST_SEIZE);
            EnemyClIgnorePlayerMove(obj);
            EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
            EnemyObjSetMode(obj, MULTI_MODE_SEIZE);
            EnemyMultiSetAttackCommand(obj, 8.0f);

            /* attack_pos: where his heart is, from the ghost */
            sgVector3Sub(tpos, tpos, EnemyObjCharaPos(obj));
            sgQuatConjugate(rot, EnemyObjCharaRot(obj));
            sgQuatMulVector(ew->attack_pos, rot, tpos);
            EnemyMultiAnimeSet(obj, EN_MULTI_ANM_ATT1B);
            EnemyObjNextSubStep(obj);
            ew->timer = 0.5f;
            return;
        }
    }
    EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
    EnemyMultiAnimeSet(obj, EN_MULTI_ANM_ATT1C);
    EnemyObjSetSubStep(obj, ATTACK_MISSED);
}

/* The same for the bite: his heart must be within 50 cm of its mouth, and he must have his face to it. It costs him ATTACK_POINT_BITE and gives
   the ghost 50 health. If it misses, the attack with its head begins (BAK_MULTI_HEADBUTT). */
// XBOX 0x000b3920 PC 0x004af090
static void EnemyEDMultiAttack2Step1(void *obj, int result)
{
    EnemyMultiWork *ew;
    sgVec4 tpos, ppos, dir, rot;

    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    ew = EnemyObjWork(obj);
    EnemyObjGetCharaBonePosAndRot(obj, MULTI_BONE_HEAD, tpos, rot);
    sgQuatMulVector(dir, rot, (float *)bite_pos);
    sgVector3Add(tpos, tpos, dir);
    EnemyQuatToVectorZ(dir, rot);
    EnemyGhostCommonPlayerBattleHitGetHeartPos(ppos);
    if (!EnemyIsPlayerInDamage(ENEMY_PLAYER_TYPE_PLAYER) && EnemyGhostCommonCheckPlayerArrival(obj, CHEST_HEIGHT) &&
        EnemyMeasureTargetDistSq(ppos, tpos) <= METER(0.5f) * METER(0.5f) && EnemyGetPlayerDirDiff2XZ(ENEMY_PLAYER_TYPE_PLAYER, dir) <= -COS45 &&
        EnemyGhostCommonPlayerBattleHitHoldSetHeart(4.0f,
                                                     EnemyParameterAttackPoint(ENEMY_KIND_MULTI, EnemyObjParameterType(obj), ATTACK_POINT_BITE))) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_SEIZE);
        EnemyPlayerTurnAngle(ENEMY_PLAYER_TYPE_PLAYER, sgMathAngleRegulateF(EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER) + PI));
        EnemyGhostCommonPlayerBattleHitSetHeartPos(tpos);
        EnemyGhostCommonSoundCall(obj, SE_GHOST_SEIZE);
        EnemyClIgnorePlayerMove(obj);
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
        EnemyObjSetMode(obj, MULTI_MODE_SEIZE);
        EnemyMultiSetAttackCommand(obj, 8.0f);
        sgVector3Sub(tpos, tpos, EnemyObjCharaPos(obj));
        sgQuatConjugate(rot, EnemyObjCharaRot(obj));
        sgQuatMulVector(ew->attack_pos, rot, tpos);
        EnemyMultiAnimeSet(obj, EN_MULTI_ANM_ATT2B);
        EnemyBattleAddHP(obj, 50.0f);
        ew->timer = 0.5f;
        EnemyObjNextSubStep(obj);
        return;
    }
    EnemyBattleAttackStart(obj, 0, BAK_MULTI_HEADBUTT, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE);
    EnemyMultiAnimeSet(obj, EN_MULTI_ANM_ATT2C);
    EnemyMultiSetAttackCommand(obj, 3.0f);
    EnemyObjSetSubStep(obj, ATTACK_MISSED);
}

/* The attack is over. It goes round to his back; or, after a grip, it may leave him alone for a while, more likely the less health it has. */
// XBOX 0x000b3bd0 PC 0x004af350
static void EnemyEDMultiAttackEnd(void *obj, int result)
{
    EnemyMultiWork *ew;

    ew = EnemyObjWork(obj);
    if (EnemyClMovePartSize(obj) > BODY_SIZE) EnemyClMovePartChangeSize(obj, 40.0f);        /* it grows again: EnemyMultiControl */
    EnemyBattleAttackEnd(obj, 0);
    EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
    EnemyClExistPlayerMove(obj);
    EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    if (ew->attack_success && EnemyObjSubStep(obj) != ATTACK_MISSED && !EnemyBattleDiceHP(obj, 0.0f, 100.0f)) {
        EnemyObjSetStep(obj, MULTI_STEP_LEAVE);
    } else {
        EnemyObjSetStep(obj, MULTI_STEP_ROUND);
    }
}

/* Both ways lead to the same: it was in PUSH_FLINCH. */
// XBOX 0x000b3c80 PC 0x004af400
static void EnemyEDMultiPushEnd(void *obj, int result)
{
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    if (EnemyClCheckLastCollidePlayer(obj)) {
        EnemyObjNextSubStep(obj);
    } else {
        EnemyObjSetSubStep(obj, PUSH_END);
    }
}

/* Hit again while it still reacts to the last hit (compare EnemyMultiControlDamage). From the second difficulty level on it may strike back: from the
   fourth hit in a row with the same animation on, or when the chainsaw gets it once more. If it is falling, it only loses health. */
// XBOX 0x000b3cc0 PC 0x004af440
static void EnemyEDMultiAdditionalDamage(void *obj, int result)
{
    EnemyMultiWork *ew;
    EnemyBattleDamage bd;
    sgVec4 dir;
    int d;
    sgVec4 rrot;
    int motion;
    float s;
    EnemyMultiSubStepDamage nextstep;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    if (EnemyBattleReduceHP(obj, bd.damage) <= 0.0f) d = 1;
    else d = 0;
    sgVector3Scale(dir, bd.dir, bd.shock);
    sgVector3Add(ew->hitback, ew->hitback, dir);
    if (EnemyBattleDamageSoundType(bd.kind)) {
        EnemySoundCallT(obj, SE_GHOST_DAMAGE);
    } else {
        EnemySoundCallTR(obj, SE_GHOST_DAMAGE_S, 1.0f);
    }
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    if ((EnemyObjSubStep(obj) == EN_MULTI_SS_DAMAGE_CHAINSAW && (bd.type == BDT_CHAINSAW || bd.type == BDT_CHAINSAW_ST)) ||
        (EnemyObjSubStep(obj) == EN_MULTI_SS_DAMAGE_SPRAY && bd.kind == BAK_PLAYER_SPRAY)) {
        ew->timer = 0.0f;                   /* it is held for longer */
        return;
    }
    if (EnemyObjSubStep(obj) == EN_MULTI_SS_DAMAGE_DOWN || EnemyObjSubStep(obj) == EN_MULTI_SS_DAMAGE_COUNTER) return;

    sgQuatConjugate(rrot, EnemyObjCharaRot(obj));
    sgQuatMulVector(dir, rrot, bd.dir);
    motion = EnemyBattleDamageAnime(bd.type, dir, d);
    if (BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT) {
        EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
        if (dir[2] > 0.0f) d = 1;
        else d = 0;
        motion = EN_BDANM_XXG1 + d;
    }
    switch (motion) {
    case EN_BDANM_XXP1:
    case EN_BDANM_XXS1:
    case EN_BDANM_XXG1:
    case EN_BDANM_XXC1:
        ew->falling_direction = MULTI_ON_BACK;
        break;
    default:
        ew->falling_direction = MULTI_ON_FACE;
        break;
    }

    s = 1.0f;
    if (motion != EN_BDANM_EXTRA) {
        if (motion == EN_BDANM_DMC) {
            int level;
            if (EnemyObjAnimeNum(obj) == EN_MULTI_ANM_DMCB && itof(level = EnemyActionLevelNow()) * sgMathRandF() > 1.0f) {
                ew->counter = 1;
                nextstep = EN_MULTI_SS_DAMAGE_COUNTER;
                motion = EN_MULTI_ANM_DMCB - EN_MULTI_ANM_DMH1;         /* the second is added below */
            } else {
                nextstep = EN_MULTI_SS_DAMAGE_CHAINSAW;
                ew->timer = 0.0f;
            }
        } else if (EnemyBattleAnimeIsDown(motion)) {
            nextstep = EN_MULTI_SS_DAMAGE_DOWN;
            s = sgMathRandF() * 0.5f + 1.0f;
        } else {
            nextstep = EN_MULTI_SS_DAMAGE_NORMAL;
            s = sgMathRandFs() * 0.4f + 1.0f;
            if (EnemyObjAnimeNum(obj) == motion + EN_MULTI_ANM_DMH1) {
                ew->same_attack++;
                if (ew->same_attack >= 3) {
                    int level = EnemyActionLevelNow();
                    if (itof(level) * sgMathRandF() > 1.0f) {
                        ew->counter = 1;
                        nextstep = EN_MULTI_SS_DAMAGE_COUNTER;
                    }
                }
            } else {
                ew->same_attack = 0;
            }
        }
        motion += EN_MULTI_ANM_DMH1;
    } else {
        switch (bd.kind) {
        case BAK_PLAYER_SPRAY:
            motion = EN_MULTI_ANM_NT3;
            ew->timer = 0.0f;
            nextstep = EN_MULTI_SS_DAMAGE_SPRAY;
            break;
        default:
            motion = EN_MULTI_ANM_DMH1;
            nextstep = EN_MULTI_SS_DAMAGE_NORMAL;
            break;
        }
    }

    EnemyMultiAnimeSet(obj, motion);
    EnemyAnimeSetSpeed(obj, s);
    if (nextstep == EN_MULTI_SS_DAMAGE_DOWN) {
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyObjSetCenterHeight(obj, BODY_SIZE);
        EnemyClMovePartChangeSize(obj, BODY_SIZE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
    }
    if (nextstep == EN_MULTI_SS_DAMAGE_DOWN && EnemyBattleDamageIsExorcism(bd.kind)) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        EnemyObjSetStep(obj, MULTI_STEP_EXORCISM_DOWN);
        EnemyObjSetSubStep(obj, EXORCISM_FALL);
    } else {
        EnemyObjSetSubStep(obj, nextstep);
    }
}

/* Hit while it lies on the floor. A finishing attack or a silver bullet takes all its health. An ordinary hit about halves the time it still
   lies, but without health at least half a minute is left; if something holy has struck it down, a hit only makes it longer. */
// XBOX 0x000b4060 PC 0x004af7f0
static void EnemyEDMultiAdditionalDamageDown(void *obj, int result)
{
    EnemyMultiWork *ew;
    EnemyBattleDamage bd;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    EnemyBattleReduceHP(obj, bd.damage);
    if (BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT || BattleAttackIsFinish(bd.kind)) {
        EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
    }
    switch (EnemyBattleDamageSoundType(bd.kind)) {
    case EN_DAMAGE_SOUND_QUIET:
        EnemySoundCallTR(obj, SE_GHOST_DAMAGE_S, 1.0f);
        break;
    case EN_DAMAGE_SOUND_FINISH:
        EnemySoundCallFinishT(obj, SE_GHOST_DAMAGE);
        break;
    default:
        EnemySoundCallT(obj, SE_GHOST_DAMAGE);
        break;
    }
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    EnemyMultiAnimeSet(obj, EN_MULTI_ANM_ROTU + ew->falling_direction);
    if (EnemyObjStep(obj) != MULTI_STEP_EXORCISM_DOWN) {
        if (!BattleAttackIsExorcism(bd.kind)) {
            EnemyGhostCommonSetDownTimer(obj, EnemyGhostCommonDownTimer(obj) * 0.5f);
        } else {
            EnemyGhostCommonSetDownTimer(obj, (sgMathRandF() + 1.0f) * 600.0f);
            EnemyObjSetStep(obj, MULTI_STEP_EXORCISM_DOWN);
            EnemyObjSetSubStep(obj, EXORCISM_LIE);
        }
    }
    if (EnemyBattleHP(obj) <= 0.0f) {
        if (EnemyGhostCommonDownTimer(obj) < 25.0f) {
            EnemyGhostCommonSetDownTimer(obj, 30.0f);
        } else {
            EnemyGhostCommonAddDownTimer(obj, 5.0f);
        }
    }
    EnemyGhostCommonAddDownTimer(obj, sgMathRandF() * 3.0f);
}

/* The player has begun to pin it down; the sword goes in later (PlayerSwordStatMain). */
// XBOX 0x000b41f0 PC 0x004af980
static void EnemyEDMultiFinish(void *obj, int result)
{
    EnemyMultiWork *ew;                     /* never read */

    ew = EnemyObjWork(obj);
    EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
    EnemyEffectSetBloodPool(EnemyObjTargetPos(obj), METER(0.4f));
    EnemyObjCheckAndSetStepChangeFlag(obj);
    EnemyObjSetStep(obj, MULTI_STEP_FINISHED);
    EnemyObjSetSubStep(obj, FINISHED_NOW);
}

/* It has got up. If it had no health left it gets half of it back; else a part that gets smaller each time, a quarter at first. The test for
   exorcism_damage is always true here: EnemyMultiCheckExorcismDamage, which runs before this is registered, has set it back to 0, or has sent a
   ghost without health to EXORCISM_DOWN instead. */
// XBOX 0x000b4250 PC 0x004af9e0
static void EnemyEDMultiRevival(void *obj, int result)
{
    EnemyMultiWork *ew;

    ew = EnemyObjWork(obj);
    ew->down_count++;
    if (EnemyBattleGetExorcismDamage(obj) <= 0.0f) {
        if (EnemyBattleHP(obj) <= 0.0f) {
            ew->down_count /= 2;
            EnemyBattleAddHP(obj, EnemyBattleMaxHP(obj) * 0.5f);
        } else {
            EnemyBattleAddHP(obj, EnemyBattleMaxHP(obj) * (1.0f / ((float)ew->down_count + 3.0f)));
        }
    }
    EnemyObjSetCenterHeight(obj, METER(1.0f));
    EnemyObjTargetPosIsCenter(obj);
    EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
    EnemyGhostIgnoreFinishAndRemove(obj);
    EnemyObjSetStep(obj, MULTI_STEP_CHASE);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
