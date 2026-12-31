/* sh4/game/enemy/fat/en_fat.c: FAT, the fat ghost that sings, Andrew DeSalvo. What all ghosts have in common is told at the top of en_ghost.h.

   It floats about (FLOAT), at times blown up like a balloon (BALLOON). When it notices the player it goes to him singing (CONFRONT); the song hurts
   him the more, the more they look each other in the face (EnemyFatSetSong). It attacks by rolling itself up into a ball (IDLING) and dashing at him
   (DASH), or by throwing itself at him (HURL). It can go into a wall and come out of another one (INTO_WALL, IN_WALL, FROM_WALL). A hit makes it back
   away (DAMAGE, ESCAPE). When its endurance is used up it falls as a ball (DOWN), without health it lies on the ground (DOWN2), and longer if
   something holy has struck it down (EXORCISM_DOWN).

   EnemyFatHandle is called in every frame and runs one step from fat_jump_table (EnemyFatStep in en_fat.h). What can interrupt a step (it is hit, it
   sees him, its animation is over) is registered with en_eventdrive.c in each frame and tested before the next one.

   At first it is only in scene 40 of the water prison, where it waits for him, singing (WAIT); after the film there it is in other scenes too. */
#include "en_fat.h"
#include "en_hit_effect.h"

#define FAT_HEIGHT METER(1.2f)              /* so high above the floor it floats */

/* sounds */
#define SE_FAT_DAMAGE    0xecb8
#define SE_FAT_MOVE      0xecba
#define SE_FAT_HIT       0xecbd             /* it bumps into him */
#define SE_FAT_DAMAGE_S  0xecbe
#define SE_FAT_TWITCH    0xecbf
#define SE_FAT_WALL      0xf0a1             /* these two are stopped by the code itself */
#define SE_FAT_PINNED    0xf0a4             /* while the sword pins it down */

#define FAT_ATTACK(kind) EnemyBattleAttackStart(obj, 0, kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_NONE) /* damage, shock: the table's */

#define SONG_FAT 0x4e8d                     /* what it sings */

/* EnemyObjSubStep of its steps, each named after its step (but INTO_WALL, IN_WALL and FROM_WALL: the sub steps of en_ghost_common_control.c) */
#define FLOAT_CHOOSE     1                  /* chooses where to go */
#define FLOAT_GO         2
#define FLOAT_SING       3
#define BALLOON_FILL     1                  /* fills itself with air */
#define BALLOON_HANG     2                  /* hangs up there */
#define BALLOON_EMPTY    3                  /* lets the air out */
#define RISE_UP          1
#define RISE_DOWN        2                  /* lets the air out up there, or goes down */
#define CONFRONT_SING    1
#define IDLING_FALL      1                  /* drops to the floor */
#define IDLING_ROLL      2                  /* turns on the spot */
#define IDLING_GIVE_UP   3
#define DASH_ROLL        1                  /* rolls at him */
#define DASH_HIT         2                  /* these three: it brakes: it has struck something, */
#define DASH_PAST        3                  /* ... it is past him, */
#define DASH_STOP        4                  /* ... or it has not dashed at all */
#define DASH_UNROLL      5
#define HURL_DRAW_BACK   1
#define HURL_FLY         2                  /* flies at him */
#define HURL_FLY_ON      3                  /* the same after it has hit him: it hurts no more */
#define HURL_SLOW_DOWN   4
#define CAUTION_WATCH    1
#define CAUTION_SING     2
#define CAUTION_PROVOKED 3                  /* he has held a weapon up while it sang */
#define ESCAPE_FILL      1                  /* fills itself with air */
#define ESCAPE_BALLOON   2
#define ESCAPE_EMPTY     3                  /* lets the air out */
#define CHASE_SEARCH     1                  /* looks for the way, in every frame */
#define CHASE_LOOK       2                  /* can it sing to him from here? Nothing sets this one: SEARCH runs into it */
#define CHASE_SHAFT      3                  /* never: up or down in a round shaft */
#define DAMAGE_FLINCH    1
#define DAMAGE_BALL      2                  /* falls as a ball; then DOWN */
#define DAMAGE_FALL      3                  /* falls to the ground; then DOWN2 */
#define DOWN_LIE         1                  /* a ball on the floor */
#define DOWN_OPEN        2
#define DOWN2_LIE        1
#define DOWN2_RISE       2
#define DOWN2_GET_UP     3
#define DOWN2_REMEMBERED 98                 /* these two begin the step: it lay here already ... */
#define DOWN2_RELEASED   99                 /* ... or the sword has been pulled out */
#define EXORCISM_FALL    1
#define EXORCISM_LIE     2
#define EXORCISM_RISE    3
#define EXORCISM_GET_UP  4
#define EXORCISM_T_FALL  1                  /* these two: of EXORCISM_DOWN_T */
#define EXORCISM_T_LIE   2
#define FINISHED_WRITHE  1
#define FINISHED_LIE     2
#define FINISHED_BEFORE  3                  /* a second after NOW it writhes for the first time */
#define FINISHED_NOW     99                 /* begins the step: he has just begun to pin it down. With ENEMY_SUB_STEP_BEGIN it is found like that */
#define WAIT_SING        1
#define WAIT_NEAR        2                  /* he has come near */

/* EnemyEDFatAdditionalDamage: what follows the hit, if it is not a sub step of DAMAGE */
#define NEXT_NOTHING     0                  /* it goes on with its step */
#define NEXT_DOWN        (-1)               /* the step DOWN */

/* EnemyFatRotateControl: what is left to do after the switch over the mode */
#define TURN_PENDULUM    0                  /* its lower end hangs behind; idling_speed goes down */
#define TURN_ROLL        1                  /* the ball turns: idling_speed goes up */
#define TURN_NOTHING     2                  /* only idling_speed goes down */

static void EnemyFatControlInit(sfObj *obj);
static void EnemyFatControlFloat(sfObj *obj);
static void EnemyFatControlBalloon(sfObj *obj);
static void EnemyFatControlRise(sfObj *obj);
static void EnemyFatControlConfront(sfObj *obj);
static void EnemyFatControlIdling(sfObj *obj);
static void EnemyFatControlDash(sfObj *obj);
static void EnemyFatControlHurl(sfObj *obj);
static void EnemyFatControlCaution(sfObj *obj);
static void EnemyFatControlEscape(sfObj *obj);
static void EnemyFatControlChase(sfObj *obj);
static void EnemyFatControlIntoWall(sfObj *obj);
static void EnemyFatControlInWall(sfObj *obj);
static void EnemyFatControlFromWall(sfObj *obj);
static void EnemyFatControlDamage(sfObj *obj);
static void EnemyFatControlDown(sfObj *obj);
static void EnemyFatControlDown2(sfObj *obj);
static void EnemyFatControlExorcismDown(sfObj *obj);
static void EnemyFatControlExorcismDownT(sfObj *obj);
static void EnemyFatControlFinished(sfObj *obj);
static void EnemyFatControlWait(sfObj *obj);
static void EnemyFatControl(sfObj *obj);
static void EnemyFatRotateControl(sfObj *obj);
static void EnemyFatSetExtentDamage(sfObj *obj);
static void EnemyFatCheckExorcismDamage(sfObj *obj);
static void EnemyFatSetSong(sfObj *obj);
static int EnemyFatCheckSongEnd(sfObj *obj);
static float EnemyFatCalcSongPos(sfObj *obj, float *pos);
static void EnemyFatSetEventPlayerCheck(sfObj *obj);
static void EnemyFatSetEventDamageCheck(sfObj *obj);
static void EnemyEDFatRollUp(void *obj, int result);
static void EnemyEDFatRevival(void *obj, int result);
static void EnemyEDFatAdditionalDamage(void *obj, int result);
static void EnemyEDFatAdditionalDamageDown(void *obj, int result);
static void EnemyEDFatFinish(void *obj, int result);
static void EnemyEDFatMissingInChase(void *obj, int result);

static int song_name[1] = { SONG_FAT };
static EnemyGhostFeetParameter fat_feet = {
    { 41, 42 }, { 7, 4 }, { 25, 27 }, 8,
    { METER(0.7f), METER(0.06f), METER(0.1f), RAD(60.0f), RAD(60.0f), RAD(30.0f), RAD(100.0f), METER(0.4f), METER(0.1f), 60.0f, 0.5f, 0.05f,
      METER(1.0f) }
};
static EnemyGhostStainParameter fat_stain_parameter = { METER(0.6f), METER(1.0f), 3.0f, 1.0f, 2.0f, 6.0f, 1.0f };
static EnemyGhostFloatParameter fat_float_parameter = {
    METER(0.7f), METER(0.4f), METER(0.2f), METER(0.2f), METER(1.5f), 2.0f, 1.0f, 0.005f, 0.98f
};
static EnemyGhostWallThroughParameter fat_into_wall_parameter = {
    EN_FAT_ANM_NT, 0.0f, RAD(180.0f), METER(2.0f), METER(1.0f), METER(1.0f), SE_FAT_WALL
};
static EnemyGhostInWallParameter fat_in_wall_parameter = { 0.5f, 0.005f, 0.1f, 0.0f, METER(5.0f), METER(2.0f), METER(0.7f) };
static EnemyGhostAppearFromWallParameter fat_from_wall_parameter = {
    EN_FAT_ANM_WA, GHOST_ANIME_IN_PLACE, EN_FAT_ANM_NT, 1, 0.0f, 24.0f, METER(0.5f), METER(2.0f), METER(1.0f), 0.1f, -FAT_HEIGHT, 200, SE_FAT_WALL
};
static float fat_idling_speed[5] = { RAD(540.0f), RAD(720.0f), RAD(1080.0f), RAD(1440.0f), RAD(1800.0f) };     /* by the game's level; only 1 to 3 exist */
static void (*fat_jump_table[21])(sfObj *) = {
    EnemyFatControlInit, EnemyFatControlFloat, EnemyFatControlBalloon, EnemyFatControlRise, EnemyFatControlConfront, EnemyFatControlIdling,
    EnemyFatControlDash, EnemyFatControlHurl, EnemyFatControlCaution, EnemyFatControlEscape, EnemyFatControlChase, EnemyFatControlIntoWall,
    EnemyFatControlInWall, EnemyFatControlFromWall, EnemyFatControlDamage, EnemyFatControlDown, EnemyFatControlDown2, EnemyFatControlExorcismDown,
    EnemyFatControlExorcismDownT, EnemyFatControlFinished, EnemyFatControlWait
};

/* Returns 1 if the story is so far that it can lie on the ground. As there is no FAT before that (EnemyFatConstruct), it is always 1 for one that
   exists: what stands under !can_down(), and the step EXORCISM_DOWN_T, is never reached. */
static int can_down(void)
{
    return EVENT_FLAG_CHECK(EVENT_PRISONERS_SHIRT_USED) != 0;
}

/* Makes the ghost, unless it may not be here now, and chooses how it begins: as the game remembers it, or as the scene has placed it. */
// XBOX 0x0007ec90 PC 0x0047b4e0
void EnemyFatConstruct(sfObj *obj)
{
    EnemyFatWork *ew;
    EnemyManageEntryType etype;
    int sf;
    sfObj *tobj;

    EnemyObjConstruct(obj, ENEMY_KIND_FAT);
    tobj = EnemyControlSearchObjID(EnemyObjID(obj));
    if (tobj && EnemyObjCondition(tobj) != ENEMY_CONDITION_ERASE) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }

    /* There is no return after this one, but no harm either: the object is all zeros now, so EnemyManageEntry finds no level at which it may appear,
       gives ..._DIFFERENT_LEVEL, and the function ends below */
    if (!can_down() || (!EVENT_FLAG_CHECK(EVENT_FAT_FILM) && EnemyNowScene() != SCENE_MZ40_FAT)) EnemyObjCommitSuicideDirect(obj);
    EnemyGhostCommonCheckEnterStage(obj);
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL ||
        etype == ENEMY_MANAGE_ENTRY_TYPE_FLAG_WAIT || etype == ENEMY_MANAGE_ENTRY_TYPE_ANOTHER_SCENE) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }

    EnemyObjCharaConstruct(obj, 0, 0);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyFatWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_FAT, 0), EnemyParameterEndurance(ENEMY_KIND_FAT, 0));
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_LIGHT, EN_CL_TYPE_NORMAL, METER(0.7f));
    EnemyClPartSetSphereFollowBone(obj, 0, 0, sg_vector_zero, METER(0.6f), EN_CL_TTYPE_ENEMY_TARGET);
    sf = !EnemyAnimeConstruct(obj, EN_FAT_ANM_NT);
    ew->player_check = EnemySenseDataWorkGet();
    EnemyControlEntry(obj);
    sf |= !EnemyGhostCommonWorkConstruct(obj, -1);
    if (sf || !ew->player_check) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
        EnemyObjCommitSuicide(obj);
        return;
    }

    EnemyGhostCommonFeetInit(obj, &fat_feet);
    EnemyGhostCommonFeetSwingStop(obj);
    EnemyGhostCommonStainSetParameter(obj, &fat_stain_parameter);
    EnemyGhostCommonSetFloatParameter(obj, &fat_float_parameter);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) {
        EnemyFatDataExtract(obj);
        switch (EnemyObjCondition(obj)) {
        case ENEMY_CONDITION_DEAD:
            EnemyObjSetStep(obj, EN_FAT_STEP_FINISHED);
            break;
        case ENEMY_CONDITION_DYING:
            EnemyObjSetStep(obj, EN_FAT_STEP_DOWN2);
            EnemyObjSetSubStep(obj, DOWN2_REMEMBERED);
            break;
        default:                            /* it would be within 3 m of him: it begins inside the wall instead */
            if (EnemyMeasureTargetDistSq(EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER), EnemyObjCharaPos(obj)) < 600.0f * 600.0f) {
                EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
                EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
                EnemyObjSetStep(obj, EN_FAT_STEP_IN_WALL);
            }
            break;
        }
    } else if ((EnemyObjFirstStatus(obj) & ENEMY_PLACE_MASK) == ENEMY_PLACE_WAIT) {     /* in scene 40 of the water prison */
        EnemyObjSetStep(obj, EN_FAT_STEP_WAIT);
    }

    /* it has come after him from another scene, or its place is inside a wall */
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_ANOTHERSCENE || EnemyClCheckInWall(EnemyObjCharaCenterPos(obj))) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyObjSetStep(obj, EN_FAT_STEP_IN_WALL);
    }

    sgVectorCopy(ew->end_point, EnemyObjCharaCenterPos(obj));
    sgVectorClear(ew->end_move);
    ew->rot = EnemyQuatToAngle(EnemyObjCharaRot(obj));
    ew->down_count = 0;
    ew->move_size = METER(0.7f);
    EnemyObjFlagSet(obj, ENEMY_FLAG_BLOOD_ENABLE);
}

/* Before the film has been shown it is there but does nothing and is not seen. */
// XBOX 0x00081340 PC 0x0047dba0
void EnemyFatHandle(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_FAT_FILM)) {
        EnemyObjCommonHandle(obj);
        EnemyFatControl(obj);
        EnemyFatRotateControl(obj);
        EnemyGhostCommonHeightControl(obj);
        if (EnemyObjAnimeNum(obj) == EN_FAT_ANM_ATT1) EnemyGhostCommonHeightControl(obj);    /* twice as fast while it sings */
        EnemyAnimeProcess(obj);
        if (EnemySetLightingOffBySphereHit(obj, METER(2.1f))) EnemySetLightingOffByFloor(obj);
        EnemyClExecMoveCenter(obj);
        EnemyGhostCommonHandle(obj);
        EnemySystemPutAway();
        if (EnemyCheckConditionForDraw(obj)) {
            EnemyGhostCommonDrawCharacter(obj);
        } else {
            EnemyObjCharaErase(obj);
        }
    }
}

/* Draws only the threads to a wall: see EnemyGhostCommonDraw. A FAT has none, so nothing. */
// XBOX 0x000be210 PC 0x004ad280
void EnemyFatDraw(sfObj *obj)
{
    if (EnemyCheckConditionForDraw(obj)) EnemyGhostCommonDraw(obj);
}

// XBOX 0x0007ef50 PC 0x0047b7a0
void EnemyFatDestruct(sfObj *obj)
{
    EnemyFatWork *ew;

    if (EnemyObjCondition(obj) == ENEMY_CONDITION_ANOTHERSCENE) {
        EnemyGhostCommonAnotherDestruct(obj);
        return;
    }
    EnemySystemPrepare();
    ew = EnemyObjWork(obj);
    if (EnemyObjStep(obj) != EN_FAT_STEP_WAIT) {
        if (EnemyObjCondition(obj) != ENEMY_CONDITION_DEAD) EnemyObjSetStep(obj, EN_FAT_STEP_GONE);
        EnemyFatDataPreserve(obj);
    }
    if (ew->singing_song) EnemySoundADXStop(ew->singing_song);
    EnemyGhostCommonWorkDestruct(obj);
    EnemySenseDataWorkFree(ew->player_check);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

/* Remembers the ghost, for as long as the player is elsewhere or for a saved game: besides what all enemies keep, its health, when it gets up, and
   how it lies. One that still waits for him (WAIT) is not remembered when he leaves (EnemyFatDestruct): it waits there again the next time. */
// XBOX 0x0007bf00 PC 0x00478670
void EnemyFatDataPreserve(sfObj *obj)
{
    EnemyFatWork *ew;
    EnemyManageDataOne *pe;
    sfWork td;

    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_ERASE:
        break;
    case ENEMY_CONDITION_ANOTHERSCENE:
        EnemyGhostCommonAnotherDataPreserve(obj);
        break;
    default:
        if (EnemyManageDataAddress(EnemyObjID(obj))) break;
        ew = EnemyObjWork(obj);
        pe = EnemyManageDataEntry();
        EnemyManageDataPreserveCommon(obj, pe);
        pe->hp = EnemyBattleHP(obj);
        if (EnemyObjStep(obj) == EN_FAT_STEP_GONE) pe->condition = ENEMY_CONDITION_ANOTHERSCENE;
        td.f = EnemyGhostCommonDownTimer(obj);
        pe->work[0] = td;
        td.si = ew->falling_direction;
        pe->work[1] = td;
        break;
    }
}

/* What EnemyFatDataPreserve kept. The memory is erased: from now on the object counts. */
// XBOX 0x0007bf90 PC 0x00478700
void EnemyFatDataExtract(sfObj *obj)
{
    EnemyManageDataOne *pe;
    int anime;
    float t;
    EnemyFatWork *ew;

    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    t = pe->hp;
    EnemyBattleResetHP(obj, t);
    anime = pe->anime;
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) {
        EnemyAnimeSetForce(obj, anime);
        EnemyAnimeSetFrame(obj, -1);
        EnemyAnimeProcess(obj);
    } else if (can_down()) {
        t = pe->work[0].f;
        if (t > 0.0f) {                     /* it still lay on the ground */
            ew = EnemyObjWork(obj);
            EnemyAnimeSetForce(obj, anime);
            EnemyAnimeSetFrame(obj, -1);
            EnemyAnimeProcess(obj);
            EnemyGhostCommonSetDownTimer(obj, t);
            ew->falling_direction = pe->work[1].si;
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        }
    }
    EnemyManageDataEraseDirect(pe);
    EnemyObjSetStep(obj, EN_FAT_STEP_INIT);
}

// XBOX 0x0007c060 PC 0x004787d0
static void set_rot_to_player(sfObj *obj)
{
    EnemyFatWork *ew;
    sgVec4 rot;

    ew = EnemyObjWork(obj);
    ew->rot = EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER);
    sgQuatFromAxisAngle(rot, sg_vector_unit_y, ew->rot);
    EnemyObjSetCharaRot(obj, rot);
    EnemyObjGetCharaCenterPos(obj, ew->end_point);
    sgVectorClear(ew->end_move);
}

/* Starts an animation and chooses how long it takes to blend in: hits quickly. Bursting out of the ball it turns to the player at once. */
// XBOX 0x0007c0c0 PC 0x00478840
static void EnemyFatAnimeSet(sfObj *obj, int anime)
{
    switch (anime) {
    case EN_FAT_ANM_UPS:
        set_rot_to_player(obj);
        EnemyAnimeSetForce(obj, anime);
        break;
    case EN_FAT_ANM_DMH1:
    case EN_FAT_ANM_DMH2:
    case EN_FAT_ANM_DMP1:
    case EN_FAT_ANM_DMP2:
    case EN_FAT_ANM_DMP3:
    case EN_FAT_ANM_ROTU:
    case EN_FAT_ANM_ROTD:
        if (EnemyObjAnimeNum(obj) == anime) {           /* from its beginning again, if it has really begun */
            if (EnemyAnimeMixerRatio(obj) < 0.2f) return;
            EnemyObjSetAnimeNum(obj, ANIME_RESTART);
        }
        EnemyAnimeSetInterWithTime(obj, anime, 0.1f);
        break;
    case EN_FAT_ANM_XXPS:
    case EN_FAT_ANM_XXPU:
    case EN_FAT_ANM_XXPD:
        if (EnemyObjAnimeNum(obj) == EN_FAT_ANM_SPH || EnemyObjAnimeNum(obj) == EN_FAT_ANM_ROTS) {
            EnemyAnimeSetInterWithTime(obj, anime, 0.5f);
            break;
        }
    /* fall through */
    case EN_FAT_ANM_UPU:
    case EN_FAT_ANM_UPD:
        if (EnemyObjAnimeNum(obj) != anime) EnemyAnimeSetInterWithTime(obj, anime, 0.1f);
        break;
    case EN_FAT_ANM_ATT1:
    case EN_FAT_ANM_BRS1:
    case EN_FAT_ANM_DNTU:
    case EN_FAT_ANM_DNTD:
        EnemyAnimeSetInterWithTime(obj, anime, 0.5f);
        break;
    default:
        EnemyAnimeSet(obj, anime);
        break;
    }
}

/* Turns the body, by EnemyObjMode: its lower end (end_point) hangs behind when it moves, like a pendulum; as a ball it rolls. */
// XBOX 0x0007c1c0 PC 0x00478940
static void EnemyFatRotateControl(sfObj *obj)
{
    EnemyFatWork *ew;
    float *pos;
    sgVec4 move;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    sgVec4 trot;
    sgVec4 frot;
    sgVec4 frotr;
    float d;
    float dt;
    float dtr;
    int m;                                  /* a TURN_... */
    EnemyMeasureResult mres;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    dtr = EnemyReverseDT();
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    EnemyClGetMove(obj, move);
    sgQuatFromAxisAngle(frot, sg_vector_unit_y, ew->rot);
    sgQuatConjugate(frotr, frot);
    m = TURN_PENDULUM;
    switch (EnemyObjMode(obj)) {
    case EN_FAT_MODE_FLOAT:
    case EN_FAT_MODE_BALLOON:
    case EN_FAT_MODE_SING:                  /* swings slowly, and gets a little push about once a second */
        if (sgMathRandF() < dt) {
            sgVu0SinCos(vec, PI * sgMathRandFs());
            sgVector3Scale(vec, vec, METER(0.5f) * sgMathRandF());
            sgVector3Add(move, move, vec);
        }
        d = sgMathNoise1fSub(-RAD(45.0f), RAD(45.0f));
        sgQuatFromAxisAngle(trot, sg_vector_unit_y, d);
        sgQuatMulVector(move, trot, move);
        sgVector3Add(move, ew->end_move, move);
        d = sgMathMinF(3.0f * dt, 1.0f);
        sgVector3Sub(vec, pos, ew->end_point);
        sgVector3Scale(vec, vec, d);
        sgVector3Add(move, move, vec);
        sgVector3Scale(ew->end_move, move, dtr);
        break;
    case EN_FAT_MODE_UNROLL:                /* in these two the lower end follows faster */
        d = sgMathMinF(5.0f * dt, 1.0f);
        sgVector3Sub(vec, pos, ew->end_point);
        sgVector3Scale(vec, vec, d);
        sgVector3Add(move, ew->end_move, vec);
        sgVector3Scale(ew->end_move, move, dtr * dtr);
        break;
    case EN_FAT_MODE_DAMAGE:
        d = sgMathMinF(10.0f * dt, 1.0f);
        sgVector3Sub(vec, pos, ew->end_point);
        sgVector3Scale(vec, vec, d);
        sgVector3Add(move, ew->end_move, vec);
        d = dtr * dtr;
        sgVector3Scale(ew->end_move, move, d * d);
        break;
    case EN_FAT_MODE_LIE:                   /* lies flat on the floor, also on a slope */
        if (EnemyMeasureMyFloor(&mres, obj)) {
            sgVectorCopy(vec, mres.normal);
        } else {
            sgVectorCopy(vec, (float *)en_vector_unit_y_minus);
        }
        sgVu0QuatAdjustToNormal(trot, rot, vec);
        EnemyQuatLerpLimitAngle(rot, rot, trot, RAD(120.0f) * dt);
        m = TURN_NOTHING;
        break;
    case EN_FAT_MODE_DASH:                  /* rolls the way it moves, and besides turns like the next two */
        EnemyCalcTrackBallMove(trot, move, METER(0.4f), (float *)en_vector_unit_y_minus);
        sgQuatMul(rot, trot, rot);
    /* fall through */
    case EN_FAT_MODE_ROLL:
    case EN_FAT_MODE_BRAKE:                 /* the ball turns forwards at idling_speed */
        EnemyQuatToAngleZYX(vec, rot);
        d = ew->idling_speed * dt;
        vec[0] = sgMathAngleRegulateF(vec[0] - d);
        vec[1] = EnemyCloseToTargetAngle(vec[1], ew->rot, RAD(90.0f) * dt);
        vec[2] = EnemyCloseToTargetAngle(vec[2], 0.0f, RAD(90.0f) * dt);
        sgQuatFromEulerZXY(rot, vec);
        sgVectorCopy(ew->end_point, pos);
        sgVectorClear(ew->end_move);
        if (EnemyObjMode(obj) == EN_FAT_MODE_BRAKE) {
            m = TURN_NOTHING;
        } else {
            m = TURN_ROLL;
        }
        break;
    case EN_FAT_MODE_WALL:                  /* en_ghost_common_control.c turns it */
        ew->idling_speed = 0.0f;
        sgVectorCopy(ew->end_point, EnemyObjCharaCenterPos(obj));
        sgVectorClear(ew->end_move);
        ew->rot = EnemyQuatToAngle(EnemyObjCharaRot(obj));
        return;
    }

    if (m == TURN_PENDULUM) {
        sgVector3Scale(vec, ew->end_move, dt);
        sgVector3Add(tpos, ew->end_point, vec);
        sgVector3Sub(vec, tpos, pos);
        vec[1] = METER(0.7f);
        sgVector3Add(ew->end_point, pos, vec);
        sgQuatMulVector(vec, frotr, vec);
        EnemyCalcRotLowerVector(trot, vec);
        sgQuatMul(trot, frot, trot);
        EnemyQuatLerpLimitAngle(rot, rot, trot, RAD(120.0f) * dt);
    }

    /* the ball turns faster and faster, or slows down */
    if (m != TURN_ROLL) {
        ew->idling_speed = sgMathMaxF(ew->idling_speed - RAD(720.0f) * dt, 0.0f);
    } else {
        d = fat_idling_speed[EnemyActionLevelNow()];
        ew->idling_speed = sgMathMinF(ew->idling_speed + 2.0f * d * dt, d);
    }

    EnemyObjSetCharaRot(obj, rot);
}

/* Its endurance comes back; when that is full, its health too, half as fast, but only while down_count is not 0. Nothing while it is hurt, lies or
   gets up. */
// XBOX 0x0007c7a0 PC 0x00478f90
static void EnemyFatRecover(sfObj *obj)
{
    EnemyFatWork *ew;
    float heal;
    float dt;

    ew = EnemyObjWork(obj);
    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_DAMAGE:
    case ENEMY_CONDITION_DYING:
    case ENEMY_CONDITION_DEAD:
    case ENEMY_CONDITION_RISE:
        break;
    default:
        dt = EnemySecondPerFrame();
        heal = dt * EnemyParameterAutoRecover(ENEMY_KIND_FAT, 0);
        if (EnemyBattleIsEnduranceFull(obj) && ew->down_count) {
            EnemyBattleAddHP(obj, 0.5f * heal);
        } else {
            EnemyBattleAddEndurance(obj, heal);
        }
        break;
    }
}

// XBOX 0x0007fdf0 PC 0x0047c5f0
static void EnemyFatControl(sfObj *obj)
{
    EnemyFatWork *ew;
    float dt;
    int step;
    float s;
    sgVec4 spos;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    EnemyFatSetEventDamageCheck(obj);
    EnemyFatSetExtentDamage(obj);
    EnemyFatCheckExorcismDamage(obj);

    /* the ball it bumps into others with: shrinks at once, grows 1 m a second */
    s = EnemyClMovePartSize(obj);
    if (s > ew->move_size) {
        EnemyClMovePartChangeSize(obj, ew->move_size);
    } else if (s < ew->move_size) {
        s = sgMathMinF(s + METER(1.0f) * dt, ew->move_size);
        EnemyClMovePartChangeSize(obj, s);
    }

    step = EnemyObjStep(obj);

    /* the attack of the ball that bursts open lasts only so many frames (on_attack) */
    if (ew->on_attack && step != EN_FAT_STEP_IDLING && step != EN_FAT_STEP_DASH && step != EN_FAT_STEP_HURL) {
        if (--ew->on_attack == 0) EnemyBattleAttackEnd(obj, 0);
    }

    /* the song is to stop: it fades out and plays on unheard. (FAT_SING_STOP is the only value below 0) */
    if (ew->on_sing && ew->on_sing < 0) {
        ew->on_sing = FAT_SING_OFF;
        if (ew->singing_song) {
            if (EnemyFatCheckSongEnd(obj)) {
                EnemySoundADXStopSudden(ew->singing_song);
                ew->singing_song = 0;
                ew->song_pause = FAT_SONG_HEARD;
            } else {
                ew->song_pause = FAT_SONG_FADING;
            }
        }
    }

    if (ew->song_pause == FAT_SONG_FADING) {
        ew->song_volume -= 10.0f * dt;
        if (ew->song_volume <= 0.0f) {
            EnemySoundADXPause(ew->singing_song);
            ew->song_pause = FAT_SONG_SILENT;
        } else {
            EnemyFatCalcSongPos(obj, spos);
            EnemySoundADXChange(ew->singing_song, ew->song_volume, spos);
        }
    }

    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_DAMAGE:
    case ENEMY_CONDITION_DYING:
    case ENEMY_CONDITION_DEAD:
    case ENEMY_CONDITION_HIDDEN:
        break;
    default:
        ew->movesound_timer -= dt;
        if (ew->movesound_timer <= 0.0f) {
            EnemySoundCallT(obj, SE_FAT_MOVE);
            ew->movesound_timer = 5.0f + 5.0f * sgMathRandF();
        }
        break;
    }

    fat_jump_table[step](obj);
    EnemyFatRecover(obj);
}

/* Goes on at once: in the wall if it is inside one, else floating, or as a balloon if it is more than 2.2 m above the floor. */
// XBOX 0x0007c820 PC 0x00479010
static void EnemyFatControlInit(sfObj *obj)
{
    float *pos;
    EnemyMeasureResult mres;

    EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
    if (EnemyClCheckInWall(pos)) {
        EnemyObjSetStep(obj, EN_FAT_STEP_IN_WALL);
    } else if (EnemyMeasureMyFloor(&mres, obj) && mres.pos[1] - pos[1] < 440.0f) {
        EnemyGhostCommonResetHeight(obj, -FAT_HEIGHT);
        EnemyObjSetStep(obj, EN_FAT_STEP_FLOAT);
    } else {
        EnemyGhostCommonResetHeightTarget(obj, pos[1]);
        EnemyObjSetMode(obj, EN_FAT_MODE_BALLOON);
        EnemyObjSetStep(obj, EN_FAT_STEP_BALLOON);
    }
}

/* Returns 1 if there is a floor below it that really exists and lies no deeper than 1 m below the scene's lowest floor. */
// XBOX 0x0007c8d0 PC 0x004790c0
static int check_floor(sfObj *obj)
{
    EnemyMeasureResult mres;

    if (!EnemyMeasureMyFloor(&mres, obj) || !EnemyMapPolygonIsExistence(mres.poly) || mres.pos[1] > EnemyGetBottomHeightInScene() + METER(1.0f)) {
        return 0;
    }
    return 1;
}

/* Floats about, from one place it has chosen at random to the next. If the way there would lead back, it may instead rise (BALLOON), stay and sing
   for a while (FLOAT_SING), or go into a wall. If the player is more than 3 m higher or lower and the way is free, it goes to his height (RISE). */
// XBOX 0x0007ffe0 PC 0x0047c7e0
static void EnemyFatControlFloat(sfObj *obj)
{
    EnemyFatWork *ew;
    float *pos;
    float *ppos;
    float *target;
    sgVec4 tpos;
    sgVec4 vec;
    float a;
    float d;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    target = EnemyGhostCommonTargetPos(obj);
    dt = EnemySecondPerFrame();

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyFatAnimeSet(obj, EN_FAT_ANM_NT);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL);
        EnemyObjSetMode(obj, EN_FAT_MODE_FLOAT);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeight(obj, -FAT_HEIGHT);
        ew->move_size = METER(0.7f);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case FLOAT_CHOOSE:
        if (!EnemyCheckPlayerInSamePartition(ENEMY_PLAYER_TYPE_PLAYER, pos)) {      /* never: no scene where it can be is divided by walls */
            EnemyObjSetStep(obj, EN_FAT_STEP_INTO_WALL);
            break;
        }
        if (sgMathAbsF(ppos[1] - pos[1]) > METER(3.0f)) {
            sgVectorCopy(tpos, pos);
            tpos[1] = ppos[1];
            if (!EnemyClCheckHitOnlyWall(0, pos, tpos) && !EnemyClCheckHitOnlyWall(0, tpos, ppos)) {
                EnemyObjSetStep(obj, EN_FAT_STEP_RISE);
                break;
            }
        }
        do {
            EnemyGetRandomPointInPassage(target, METER(0.7f));
        } while (EnemyGetPartitionInScene(pos) != EnemyGetPartitionInScene(target));
        EnemyClSetTargetHeight(target, target, FAT_HEIGHT);
        EnemyGhostCommonResetPath(obj);
        EnemyGhostCommonSearchPath(obj, tpos, target, pos, METER(0.7f), METER(2.0f));
        sgVector3Sub(vec, tpos, pos);
        vec[1] = 0.0f;
        if (EnemyCalcDirDiff(vec, EnemyObjCharaRot(obj)) <= 0.0f) {      /* it lies behind it */
            if (EnemyMayBalloon(pos, 0) && sgMathRandF() < 0.5f) {
                EnemyObjSetStep(obj, EN_FAT_STEP_BALLOON);
                break;
            }
            if (sgMathRandF() < 0.2f) {
                EnemyFatAnimeSet(obj, EN_FAT_ANM_ATT1);
                EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
                EnemyObjSetMode(obj, EN_FAT_MODE_SING);
                ew->timer = 5.0f + 10.0f * sgMathRandF();
                EnemyObjSetSubStep(obj, FLOAT_SING);
                break;
            }
            if (sgMathRandF() < 0.2f) {
                EnemyObjSetStep(obj, EN_FAT_STEP_INTO_WALL);
                break;
            }
        }
        ew->timer = 5.0f + 10.0f * sgMathRandF();
        sgVectorClear(ew->tmp_move);
        EnemyObjNextSubStep(obj);
        break;
    case FLOAT_GO:
        EnemyGhostCommonSearchPath(obj, tpos, target, pos, METER(0.7f), METER(2.0f));
        sgVector3Sub(vec, tpos, pos);
        a = sgVu0Atan(vec);
        ew->rot = EnemyCloseToTargetAngle(ew->rot, a, RAD(90.0f) * dt);
        sgVu0SinCos(vec, ew->rot);
        sgVector3Scale(ew->tmp_move, ew->tmp_move, 0.5f);
        sgVector3Add(ew->tmp_move, ew->tmp_move, vec);
        d = EnemyParameterMoveSpeed(ENEMY_KIND_FAT, 0);
        d *= 1.0f - 0.5f * ew->slowly;
        sgVector3Scale(vec, ew->tmp_move, d * dt);
        EnemyClAddMove(obj, vec);
        ew->timer -= dt;
        if (ew->timer <= 0.0f || EnemyMeasureTargetDistXZSq(target, pos) < METER(0.5f) * METER(0.5f)) EnemyObjPrevSubStep(obj);
        break;
    case FLOAT_SING:                        /* turning to the player */
        sgVector3Sub(vec, EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER), pos);
        a = sgVu0Atan(vec);
        ew->rot = EnemyCloseToTargetAngle(ew->rot, a, RAD(45.0f) * dt);
        EnemyFatSetSong(obj);
        ew->timer -= dt;
        if (ew->timer <= 0.0f || EnemyFatCheckSongEnd(obj)) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_NT);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
            EnemyObjSetMode(obj, EN_FAT_MODE_FLOAT);
            EnemyObjSetSubStep(obj, FLOAT_CHOOSE);
            ew->on_sing = FAT_SING_STOP;
        }
        break;
    }

    EnemyFatSetEventPlayerCheck(obj);
    if (!check_floor(obj)) {
        EnemyGhostCommonSetHeightTarget(obj, ppos[1] - FAT_HEIGHT);
    } else {
        EnemyGhostCommonSetHeight(obj, -FAT_HEIGHT);
    }
}

/* 1: there is a floor for it to drop to as a ball. BUG (original): 2 m were meant, but `dist` is not the depth (EnemyMeasureFloor): it drops from up
   to 3 m, and also where the floor is 11 to 13 m down. */
#define FAT_FLOOR_IS_NEAR() (EnemyMeasureMyFloor(&mres, obj) && EnemyMapPolygonIsExistence(mres.poly) && mres.dist < METER(2.0f))

/* Fills itself with air and rises as high as it can; lets the air out when its time is over, sooner when the player is near, and at once when he is
   within 5 m. If he is within 2 m then, seen from above, it attacks or sings to him. */
// XBOX 0x0007c920 PC 0x00479120
static void EnemyFatControlBalloon(sfObj *obj)
{
    EnemyFatWork *ew;
    float *pos;
    float *target;
    float d;
    float dt;
    EnemyMeasureResult mres;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    target = EnemyGhostCommonTargetPos(obj);
    dt = EnemySecondPerFrame();

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        ew->timer = 5.0f + 20.0f * sgMathRandF();
        if (EnemyObjMode(obj) == EN_FAT_MODE_BALLOON) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_ANT);
            EnemyObjSetSubStep(obj, BALLOON_HANG);     /* it is one already */
            break;
        }
        sgVectorCopy(target, pos);
        if (!EnemyMayBalloon(pos, &target[1])) {
            EnemyObjSetStep(obj, EN_FAT_STEP_FLOAT);
            break;
        }
        EnemyFatAnimeSet(obj, EN_FAT_ANM_BRS1);
        EnemyGhostCommonResetHeightTarget(obj, target[1]);
        EnemyObjSetMode(obj, EN_FAT_MODE_BALLOON);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case BALLOON_FILL:
        if (!EnemyMayBalloon(pos, &target[1])) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_BRS2);
            EnemyObjSetSubStep(obj, BALLOON_EMPTY);
            break;
        }
        EnemyGhostCommonSetHeightTarget(obj, target[1]);
        if (EnemyAnimeIsEnd(obj)) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_ANT);
            EnemyObjNextSubStep(obj);
        }
        break;
    case BALLOON_HANG:
        ew->timer -= dt;
        if (ew->timer <= 0.0f || !EnemyMayBalloon(pos, &target[1])) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_BRS2);
            EnemyObjSetSubStep(obj, BALLOON_EMPTY);
            break;
        }
        EnemyGhostCommonSetHeightTarget(obj, target[1]);
        d = EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER);
        if (d < METER(15.0f)) {
            ew->rot = EnemyCloseToTargetAngle(ew->rot, EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER), RAD(15.0f) * dt);
            if (d < METER(10.0f)) {
                ew->timer -= dt;
                if (d < METER(5.0f)) ew->timer *= 0.5f;
            }
        }
        break;
    case BALLOON_EMPTY:
        if (EnemyAnimeIsEnd(obj)) {
            if (EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER) > METER(2.0f)) {
                EnemyObjSetStep(obj, EN_FAT_STEP_FLOAT);
            } else if (EnemyPlayerDistanceY(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(1.5f)) {
                if (sgMathRandF() < 0.5f && FAT_FLOOR_IS_NEAR()) {
                    EnemyObjSetStep(obj, EN_FAT_STEP_IDLING);
                } else {
                    EnemyObjSetStep(obj, EN_FAT_STEP_HURL);
                }
            } else {
                EnemyObjSetStep(obj, EN_FAT_STEP_CONFRONT);
            }
        }
        break;
    }
}

/* Goes straight up or down to the floor on which he is, to 2.2 m above his feet; then CHASE. */
// XBOX 0x0007cc20 PC 0x00479430
static void EnemyFatControlRise(sfObj *obj)
{
    EnemyFatWork *ew;
    float *pos;
    float *ppos;
    float dt;
    float theight;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();
    theight = ppos[1] - FAT_HEIGHT - METER(1.0f);

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL_IW);
        if (ppos[1] > pos[1]) {             /* down */
            if (EnemyObjMode(obj) == EN_FAT_MODE_BALLOON) {
                EnemyFatAnimeSet(obj, EN_FAT_ANM_BRS2);
            } else {
                EnemyFatAnimeSet(obj, EN_FAT_ANM_NT);
            }
            EnemyObjSetSubStep(obj, RISE_DOWN);
            break;
        }
        /* BUG (original): never true, as !EnemyObjMode(obj) is 0 or 1 and EN_FAT_MODE_BALLOON 2; != was meant. So it is not seen to fill itself with
           air: its body changes into that of a balloon */
        if (!EnemyObjMode(obj) == EN_FAT_MODE_BALLOON) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_BRS1);
        } else {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_ANT);
        }
        ew->timer = 1.0f;
        EnemyObjNextSubStep(obj);
        break;
    case RISE_UP:
        if (EnemyObjAnimeNum(obj) == EN_FAT_ANM_BRS1) {
            if (EnemyAnimeIsEnd(obj)) EnemyFatAnimeSet(obj, EN_FAT_ANM_ANT);
        } else {
            ew->timer -= dt;
            if (ew->timer <= 0.0f && sgMathAbsF(pos[1] - theight) < METER(1.0f)) {
                EnemyFatAnimeSet(obj, EN_FAT_ANM_BRS2);
                EnemyObjNextSubStep(obj);
            }
        }
        break;
    case RISE_DOWN:
        if (EnemyObjAnimeNum(obj) == EN_FAT_ANM_BRS2) {
            if (EnemyAnimeIsEnd(obj)) EnemyFatAnimeSet(obj, EN_FAT_ANM_NT);
        } else if (sgMathAbsF(pos[1] - theight) < METER(1.0f)) {
            EnemyObjSetStep(obj, EN_FAT_STEP_CHASE);
        }
        break;
    }

    EnemyGhostCommonSetHeightTarget(obj, theight);
    ew->rot = EnemyCloseToTargetAngle(ew->rot, EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER), RAD(90.0f) * dt);
}

/* Goes to him singing. If he is in front of it and nothing is in the way, it may attack in each frame, by chance. While he looks away: in every
   second frame within 2 m; beyond that the chance grows with the distance, at 5 m one frame in 80. While he looks at it and holds a weapon up: at 5 m
   one in 40, less when he is nearer. While he only looks at it: never. Within 3 m it throws itself at him (HURL), else it rolls (IDLING). When the
   song is at its end it backs away (ESCAPE). */
// XBOX 0x000804b0 PC 0x0047cd20
static void EnemyFatControlConfront(sfObj *obj)
{
    EnemyFatWork *ew;
    float *pos;
    float *ppos;
    sgVec4 vec;
    float a;
    float d;
    float dp;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyFatAnimeSet(obj, EN_FAT_ANM_ATT1);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyObjSetMode(obj, EN_FAT_MODE_SING);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeightTarget(obj, ppos[1] - FAT_HEIGHT);
        ew->timer = 0.0f;
        ew->timer2 = 0.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case CONFRONT_SING:
        sgVectorCopy(vec, pos);
        vec[1] += METER(0.7f);
        if (EnemyMayBalloon(pos, 0) && EnemyClCheckHitOnlyWallPlus(0, vec, ppos, 10.0f)) {
            if (!EnemyClCheckHitOnlyWallPlus(0, vec, ppos, 440.0f)) ew->timer2 = 1.0f;     /* something low in the way: over it */
        }
        ew->timer2 -= dt;
        if (ew->timer2 <= 0.0f) {
            EnemyGhostCommonSetHeightTarget(obj, ppos[1] - FAT_HEIGHT);
            ew->timer2 = 0.0f;
        } else {
            EnemyMeasureResult mres;
            sgVec4 tpos;
            if (EnemyMeasureMyFloor(&mres, obj)) {
                sgVectorCopy(tpos, mres.pos);
            } else {
                sgVectorCopy(tpos, ppos);
            }
            EnemyGhostCommonSetHeightTarget(obj, tpos[1] - FAT_HEIGHT - METER(1.0f));
        }
        ew->timer -= dt;                    /* nothing asks for this timer */
        if (ew->timer <= 0.0f) ew->timer = 2.0f + 3.0f * sgMathRandF();
        a = EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER);
        ew->rot = EnemyCloseToTargetAngle(ew->rot, a, RAD(45.0f) * dt);
        sgVu0SinCos(vec, ew->rot);
        if (ew->timer2 > 0.0f) {
            d = EnemyParameterMoveSpeed2(ENEMY_KIND_FAT, 0);
        } else {
            d = EnemyParameterMoveSpeed(ENEMY_KIND_FAT, 0);
            if (!check_floor(obj)) d *= 2.0f;
        }
        d *= 1.0f - 0.5f * ew->slowly;
        sgVector3Scale(vec, vec, d * dt);
        EnemyClAddMove(obj, vec);
        EnemyFatSetSong(obj);

        /* attack? d * random < dp * random */
        dp = EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER);
        if (EnemyGetPlayerDirDiffXZ(ENEMY_PLAYER_TYPE_PLAYER, pos) < 0.0f) {
            if (dp > METER(2.0f)) {
                d = METER(200.0f);
            } else {
                d = dp;
            }
        } else if (EnemyIsPlayerFighting(ENEMY_PLAYER_TYPE_PLAYER, obj)) {
            d = METER(100.0f);
        } else {
            dp = 0.0f;
        }
        if (EnemyFatCheckSongEnd(obj)) {
            EnemyObjSetStep(obj, EN_FAT_STEP_ESCAPE);
            ew->on_sing = FAT_SING_STOP;
            return;
        }
        if (sgMathAbsF(sgMathAngleRegulateF(a - ew->rot)) < RAD(30.0f) && d * sgMathRandF() < dp * sgMathRandF() && !EnemyClCheckHitOnlyWallPlus(0, pos, ppos, 10.0f)) {
            EnemyMeasureResult mres;
            if (EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(3.0f)) {
                EnemyObjSetStep(obj, EN_FAT_STEP_HURL);
                ew->on_sing = FAT_SING_STOP;
            } else if (EnemyMeasureMyFloor(&mres, obj) && EnemyMapPolygonIsExistence(mres.poly) && sgMathAbsF(ppos[1] - mres.pos[1]) < METER(1.0f)) {
                EnemyObjSetStep(obj, EN_FAT_STEP_IDLING);
                ew->on_sing = FAT_SING_STOP;
                return;
            }
        }
        break;
    }

    if (ew->timer2 <= 0.0f) EnemyFatSetEventPlayerCheck(obj);
}

/* Drops to the floor, rolls itself up and turns on the spot, faster and faster, up to five seconds; then DASH. Touching it hurts already. If he gets
   behind it or something comes in between, or if it has hit something, it gives up (DASH_STOP). */
// XBOX 0x0007efe0 PC 0x0047b830
static void EnemyFatControlIdling(sfObj *obj)
{
    EnemyFatWork *ew;
    float *pos;
    float *ppos;
    float a;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        if (EnemyObjAnimeNum(obj) != EN_FAT_ANM_SPH) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_NTSP);
            EnemyAnimeSetSpeed(obj, 2.0f);
        }
        EnemyObjSetMode(obj, EN_FAT_MODE_ROLL);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        ew->move_size = METER(0.4f);
        EnemyClPartChangeRadius(obj, 0, METER(1.0f));
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        ew->timer = 5.0f * sgMathRandF();
        EnemyObjNextSubStep(obj);
        break;
    case IDLING_FALL:
        if (EnemyGhostCommonCheckLanding(obj)) EnemyObjNextSubStep(obj);
        break;
    case IDLING_ROLL:
        switch (FAT_ATTACK(BAK_FAT_DASH)) {
        case EN_ATTACK_START_NEW:
            ew->on_attack = 1;
        /* fall through */
        case EN_ATTACK_START_GOES_ON:
            if (EnemyBattleAttackResult(obj, 0)) {
                EnemyObjSetSubStep(obj, IDLING_GIVE_UP);
                return;
            }
            EnemyBattleAttackChangePos(obj, 0, pos, METER(0.8f));
            break;
        }
        a = EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER);
        ew->rot = EnemyCloseToTargetAngle(ew->rot, a, RAD(60.0f) * dt);
        a = sgMathAbsF(sgMathAngleRegulateF(a - ew->rot));
        if (a < RAD(30.0f)) {
            ew->timer -= dt;
            if (ew->timer <= 0.0f && ew->idling_speed >= RAD(180.0f) && EnemyObjAnimeNum(obj) != EN_FAT_ANM_NTSP) {
                EnemyObjSetStep(obj, EN_FAT_STEP_DASH);
                return;
            }
        }
        if (a < RAD(150.0f) && !EnemyClCheckHitOnlyWallPlus(0, pos, ppos, 10.0f)) break;
    /* fall through */
    case IDLING_GIVE_UP:
        EnemyBattleAttackEnd(obj, 0);
        ew->on_attack = 0;
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY);
        EnemyGhostCommonResetHeight(obj, -FAT_HEIGHT);
        EnemyObjSetMode(obj, EN_FAT_MODE_BRAKE);
        EnemyObjSetStep(obj, EN_FAT_STEP_DASH);
        EnemyObjSetSubStep(obj, DASH_STOP);
        return;
    }

    if (EnemyObjAnimeNum(obj) == EN_FAT_ANM_NTSP) EnemyEventSet(EnemyEDAnimeIsEnd, obj, EnemyEDFatRollUp, obj);
}

/* Rolls at him very fast, turning by at most 15 degrees a second, until it hits something, is 2 m past him, or there is a wall between them. Then it
   rises and brakes, still turning, and comes out of the ball; then CAUTION. */
// XBOX 0x0007ce50 PC 0x00479650
static void EnemyFatControlDash(sfObj *obj)
{
    EnemyFatWork *ew;
    float *pos;
    float *ppos;
    sgVec4 vec;
    sgVec4 vec2;
    float a;
    float d;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyFatAnimeSet(obj, EN_FAT_ANM_SPH);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyObjSetMode(obj, EN_FAT_MODE_DASH);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        ew->move_size = METER(0.4f);
        EnemyClPartChangeRadius(obj, 0, METER(1.0f));
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyObjNextSubStep(obj);
        break;
    case DASH_ROLL:
        a = EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER);
        a = EnemyCloseToTargetAngle(ew->rot, a, RAD(15.0f) * dt);
        ew->rot = a;
        sgVu0SinCos(vec, a);
        sgVector3Sub(vec2, ppos, pos);
        vec2[1] = 0.0f;
        if (sgVector3Dot(vec, vec2) < -METER(2.0f)) {
            EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY);
            EnemyGhostCommonResetHeight(obj, -FAT_HEIGHT);
            EnemyObjSetMode(obj, EN_FAT_MODE_BRAKE);
            EnemyObjSetSubStep(obj, DASH_PAST);
            break;
        }
        d = 50.0f * EnemyParameterMoveSpeed(ENEMY_KIND_FAT, 0);
        d *= 1.0f - 0.8f * ew->slowly;
        sgVector3Scale(vec, vec, d * dt);
        EnemyClAddMove(obj, vec);
        switch (FAT_ATTACK(BAK_FAT_DASH)) {
        case EN_ATTACK_START_NEW:
            ew->on_attack = 1;
        /* fall through */
        case EN_ATTACK_START_GOES_ON:
            if (EnemyBattleAttackResult(obj, 0)) {
                EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY);
                EnemyGhostCommonResetHeight(obj, -FAT_HEIGHT);
                EnemySoundCallT(obj, SE_FAT_HIT);
                EnemyObjSetMode(obj, EN_FAT_MODE_BRAKE);
                EnemyObjSetSubStep(obj, DASH_HIT);
                return;
            }
            EnemyBattleAttackChangePos(obj, 0, pos, METER(0.8f));
            break;
        }
        if (EnemyClCheckHitOnlyWallPlus(0, pos, ppos, 10.0f)) {
            EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY);
            EnemyGhostCommonResetHeight(obj, -FAT_HEIGHT);
            EnemyObjSetMode(obj, EN_FAT_MODE_BRAKE);
            EnemyObjSetSubStep(obj, DASH_HIT);
        }
        break;
    case DASH_HIT:
    case DASH_PAST:
    case DASH_STOP:
        EnemyBattleAttackEnd(obj, 0);
        ew->on_attack = 0;
        sgVu0SinCos(vec, ew->rot);
        switch (EnemyObjSubStep(obj)) {
        case DASH_HIT:
            d = -10.0f;
            break;
        case DASH_PAST:
            d = 10.0f;
            break;
        default:
            d = -1.0f;
            break;
        }
        d *= EnemyParameterMoveSpeed(ENEMY_KIND_FAT, 0);
        d *= 1.0f - 0.8f * ew->slowly;
        sgVector3Scale(vec, vec, d * dt);
        EnemyClAddMove(obj, vec);
        if (ew->idling_speed < RAD(180.0f)) {
            EnemyObjSetMode(obj, EN_FAT_MODE_UNROLL);
            ew->move_size = METER(0.7f);
            EnemyClPartChangeRadius(obj, 0, METER(0.6f));
            EnemyFatAnimeSet(obj, EN_FAT_ANM_NTSP);
            EnemyAnimeSetFrame(obj, -1);
            EnemyAnimeSetSpeed(obj, -1.0f);
            EnemyObjSetSubStep(obj, DASH_UNROLL);
        }
        break;
    case DASH_UNROLL:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_FAT_STEP_CAUTION);
        break;
    }
}

/* Draws back and throws itself at him; then CONFRONT. While it draws back a hit only costs it health. */
// XBOX 0x0007d1d0 PC 0x004799d0
static void EnemyFatControlHurl(sfObj *obj)
{
    EnemyFatWork *ew;
    sgVec4 vec;
    float d;
    float pdir;
    float dt;

    ew = EnemyObjWork(obj);
    EnemyObjCharaCenterPos(obj);
    EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    pdir = EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyFatAnimeSet(obj, EN_FAT_ANM_NTSP);
        EnemyAnimeSetSpeed(obj, 1.0f + sgMathRandF());
        EnemyObjSetMode(obj, EN_FAT_MODE_FLOAT);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CIRCLELIMIT);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_INVINCIBLE);
        ew->move_size = METER(0.7f);
        EnemyClPartChangeRadius(obj, 0, METER(1.0f));
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeight(obj, -FAT_HEIGHT);
        ew->timer = 0.5f + sgMathRandF();
        EnemyObjNextSubStep(obj);
        break;
    case HURL_DRAW_BACK:
        ew->rot = EnemyCloseToTargetAngle(ew->rot, pdir, RAD(30.0f) * dt);
        sgVu0SinCos(vec, ew->rot);
        d = -EnemyParameterMoveSpeed2(ENEMY_KIND_FAT, 0);
        d *= 1.0f - 0.4f * ew->slowly;
        sgVector3Scale(vec, vec, d * dt);
        EnemyClAddMove(obj, vec);
        ew->timer -= dt;
        if (ew->timer <= 0.0f && EnemyAnimeIsEnd(obj)) {
            ew->dash_speed = 0.0f;
            ew->timer = 2.0f + 3.0f * sgMathRandF();
            EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
            EnemyFatAnimeSet(obj, EN_FAT_ANM_BRS1);
            EnemyObjNextSubStep(obj);
        }
        break;
    case HURL_FLY:                          /* for 2 to 5 seconds, or until it has hit him */
        if (FAT_ATTACK(BAK_FAT_DASH)) {
            ew->on_attack = 1;
            EnemyBattleAttackChangePos(obj, 0, EnemyObjCharaCenterPos(obj), METER(1.0f));
            if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                EnemyBattleAttackEnd(obj, 0);
                ew->timer = 0.0f;
                EnemySoundCallT(obj, SE_FAT_HIT);
                EnemyFatAnimeSet(obj, EN_FAT_ANM_BRS2);
                EnemyObjNextSubStep(obj);
            }
        }
    /* fall through */
    case HURL_FLY_ON:
        EnemyGhostCommonSetHeight(obj, -METER(0.8f));
        ew->dash_speed = sgMathMinF(ew->dash_speed + dt, 1.0f);
        ew->rot = EnemyCloseToTargetAngle(ew->rot, pdir, RAD(5.0f) * dt);
        sgVu0SinCos(vec, ew->rot);
        d = 1.0f - 0.4f * ew->slowly;
        sgVector3Scale(vec, vec, METER(3.0f) * d * ew->dash_speed * dt);
        EnemyClAddMove(obj, vec);
        ew->timer -= dt;
        if (ew->timer <= 0.0f && EnemyAnimeIsEnd(obj)) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyFatAnimeSet(obj, EN_FAT_ANM_BRS2);
            EnemyObjSetSubStep(obj, HURL_SLOW_DOWN);
        }
        break;
    case HURL_SLOW_DOWN:
        EnemyGhostCommonSetHeight(obj, -FAT_HEIGHT);
        ew->dash_speed = sgMathMaxF(ew->dash_speed - dt, 0.0f);
        sgVu0SinCos(vec, ew->rot);
        d = ew->dash_speed * EnemyParameterMoveSpeed2(ENEMY_KIND_FAT, 0);
        d *= 1.0f - 0.4f * ew->slowly;
        sgVector3Scale(vec, vec, d * dt);
        EnemyClAddMove(obj, vec);
        if (EnemyAnimeIsEnd(obj)) EnemyObjSetStep(obj, EN_FAT_STEP_CONFRONT);
        break;
    }
}

/* Watches him. If he does not hold a weapon up, it sings to him, and in the end comes nearer (CONFRONT) or goes into a wall, the more likely the less
   health it has. If he does, it attacks: after 5 to 15 seconds, or at once if it was singing; mostly HURL. */
// XBOX 0x00080940 PC 0x0047d170
static void EnemyFatControlCaution(sfObj *obj)
{
    EnemyFatWork *ew;
    float *pos;
    float a;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    dt = EnemySecondPerFrame();

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        if (EnemyMayBalloon(pos, 0) && sgMathRandF() < 0.1f) {
            if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) > METER(5.0f)) {
                EnemyObjSetStep(obj, EN_FAT_STEP_BALLOON);
            } else {
                EnemyObjSetStep(obj, EN_FAT_STEP_ESCAPE);
            }
            break;
        }
        EnemyFatAnimeSet(obj, EN_FAT_ANM_NT);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyObjSetMode(obj, EN_FAT_MODE_FLOAT);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeight(obj, -FAT_HEIGHT);
        ew->timer = 5.0f + 10.0f * sgMathRandF();
        EnemyObjNextSubStep(obj);
        break;
    case CAUTION_WATCH:
        a = EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER);
        ew->rot = EnemyCloseToTargetAngle(ew->rot, a, RAD(15.0f) * dt);
        if (!EnemyIsPlayerFighting(ENEMY_PLAYER_TYPE_PLAYER, obj)) {
            if (sgMathAbsF(sgMathAngleRegulateF(a - ew->rot)) < RAD(60.0f)) {
                EnemyFatAnimeSet(obj, EN_FAT_ANM_ATT1);
                EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
                EnemyObjSetMode(obj, EN_FAT_MODE_SING);
                ew->timer = 5.0f + 5.0f * sgMathRandF();
                EnemyObjSetSubStep(obj, CAUTION_SING);
            }
        } else {
            ew->timer -= dt;
            if (ew->timer <= 0.0f) {
                EnemyMeasureResult mres;
                if (sgMathRandF() < 0.2f && FAT_FLOOR_IS_NEAR()) {
                    EnemyObjSetStep(obj, EN_FAT_STEP_IDLING);
                } else {
                    EnemyObjSetStep(obj, EN_FAT_STEP_HURL);
                }
            }
        }
        break;
    case CAUTION_SING:
    case CAUTION_PROVOKED:                  /* if he holds the weapon up in the next frame or later, it attacks, without waiting for the timer */
        ew->timer -= dt;
        a = EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER);
        ew->rot = EnemyCloseToTargetAngle(ew->rot, a, RAD(45.0f) * dt);
        EnemyFatSetSong(obj);
        if (EnemyIsPlayerFighting(ENEMY_PLAYER_TYPE_PLAYER, obj)) {
            if (EnemyObjSubStep(obj) == CAUTION_SING) {
                ew->timer = 1.0f + 3.0f * sgMathRandF();
                EnemyObjNextSubStep(obj);
            } else {
                EnemyMeasureResult mres;
                if (sgMathRandF() < 0.2f && FAT_FLOOR_IS_NEAR()) {
                    EnemyObjSetStep(obj, EN_FAT_STEP_IDLING);
                } else {
                    EnemyObjSetStep(obj, EN_FAT_STEP_HURL);
                }
            }
            ew->on_sing = FAT_SING_STOP;
        } else if (ew->timer < 0.0f || EnemyFatCheckSongEnd(obj)) {
            if (sgMathRandF() < 0.5f) {
                ew->timer = 2.0f + 3.0f * sgMathRandF();
            } else {
                if (!EnemyBattleDiceHP(obj, 0.0f, 100.0f)) {
                    EnemyObjSetStep(obj, EN_FAT_STEP_INTO_WALL);
                } else {
                    EnemyObjSetStep(obj, EN_FAT_STEP_CONFRONT);
                }
                ew->on_sing = FAT_SING_STOP;
            }
        }
        break;
    }
}

/* Backs away from him for some seconds, 3 m above the floor and blown up like a balloon. If he is within 3 m it may attack instead, the more likely
   the healthier it is. */
// XBOX 0x0007d5f0 PC 0x00479db0
static void EnemyFatControlEscape(sfObj *obj)
{
    EnemyFatWork *ew;
    float *pos;
    float *target;
    sgVec4 vec;
    float dt;
    float pdir;
    float d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    target = EnemyGhostCommonTargetPos(obj);
    pdir = EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(3.0f) && EnemyMayAttackPlayer(ENEMY_PLAYER_TYPE_PLAYER) &&
            EnemyBattleDiceHP(obj, 0.0f, 100.0f)) {
            if (sgMathRandF() < 0.8f) {
                EnemyObjSetStep(obj, EN_FAT_STEP_HURL);
            } else {
                EnemyObjSetStep(obj, EN_FAT_STEP_CONFRONT);
            }
            return;
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeight(obj, -METER(3.0f));
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CIRCLELIMIT);
        ew->timer = 1.0f + 3.0f * sgMathRandF();
        ew->move_size = METER(0.5f);
        if (EnemyObjMode(obj) == EN_FAT_MODE_BALLOON) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_ANT);
            EnemyObjSetSubStep(obj, ESCAPE_BALLOON);     /* it is one already */
            break;
        }
        sgVectorCopy(target, pos);
        EnemyFatAnimeSet(obj, EN_FAT_ANM_BRS1);
        EnemyObjSetMode(obj, EN_FAT_MODE_BALLOON);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case ESCAPE_FILL:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_ANT);
            EnemyObjNextSubStep(obj);
        }
        break;
    case ESCAPE_BALLOON:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_BRS2);
            EnemyObjSetSubStep(obj, ESCAPE_EMPTY);
        }
        break;
    case ESCAPE_EMPTY:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyMeasureResult mres;
            if (EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER) > METER(2.0f)) {
                EnemyObjSetStep(obj, EN_FAT_STEP_FLOAT);
            } else if (sgMathRandF() < 0.2f && FAT_FLOOR_IS_NEAR()) {
                EnemyObjSetStep(obj, EN_FAT_STEP_IDLING);
            } else {
                EnemyObjSetStep(obj, EN_FAT_STEP_CONFRONT);
            }
        }
        break;
    }

    ew->rot = EnemyCloseToTargetAngle(ew->rot, pdir, RAD(15.0f) * dt);
    sgVu0SinCos(vec, pdir);
    d = -EnemyParameterMoveSpeed2(ENEMY_KIND_FAT, 0);
    d *= 1.0f - 0.5f * ew->slowly;
    sgVector3Scale(vec, vec, d * dt);
    EnemyClAddMove(obj, vec);
    if (!check_floor(obj)) {
        EnemyGhostCommonSetHeightTarget(obj, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER)[1] - METER(3.0f));
    } else {
        EnemyGhostCommonSetHeight(obj, -METER(3.0f));
    }
}

/* Goes after him, by the way through the room, faster while he cannot see it. When it stands before him and they look at each other, or it is within
   1.5 m, it sings to him (CONFRONT). If there is no way it gives up (FLOAT). */
// XBOX 0x00080cf0 PC 0x0047d500
static void EnemyFatControlChase(sfObj *obj)
{
    EnemyFatWork *ew;
    float *pos;
    float *ppos;
    float *target;
    sgVec4 tpos;
    sgVec4 vec;
    float r;
    float d;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    target = EnemyGhostCommonTargetPos(obj);
    dt = EnemySecondPerFrame();

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyFatAnimeSet(obj, EN_FAT_ANM_NT);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyObjSetMode(obj, EN_FAT_MODE_FLOAT);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeightTarget(obj, ppos[1] - FAT_HEIGHT);
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_SLOW);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case CHASE_SEARCH:
        /* never: a round shaft of the water prison. That is GHOST_FLOOR_ANY only in the first half of the game, when there is no FAT */
        if (sgMathAbsF(ppos[1] - pos[1]) > METER(3.0f) && EnemyGetFloorNumber(EnemyNowScene()) == GHOST_FLOOR_ANY && EnemyGetCylinderCenterPos(vec)) {
            EnemyGhostCommonResetHeight(obj, -440.0f);
            EnemyObjSetSubStep(obj, CHASE_SHAFT);
            return;
        }
        sgVectorCopy(tpos, pos);
        tpos[1] += METER(0.7f);
        if (EnemyMayBalloon(pos, 0) && EnemyClCheckHitOnlyWallPlus(0, tpos, ppos, 10.0f) &&
            !EnemyClCheckHitOnlyWallPlus(0, tpos, ppos, 440.0f)) {
            EnemyObjSetStep(obj, EN_FAT_STEP_CONFRONT);     /* something low is in the way: it goes over it there */
            return;
        }
        switch (EnemyGhostCommonSearchPath(obj, target, ppos, tpos, METER(0.7f), METER(2.0f))) {
        case GHOST_PATH_NONE:
            EnemyObjSetStep(obj, EN_FAT_STEP_FLOAT);
            return;
        case GHOST_PATH_WALL_NEAR:          /* this and the next only in a scene that is divided by walls: never */
            EnemyObjSetStep(obj, EN_FAT_STEP_INTO_WALL);
            return;
        case GHOST_PATH_WALL_FAR:
            if (EnemyObjPlayerDistance(obj) > METER(5.0f)) {
                EnemyClSetType(obj, EN_CL_TYPE_THROUGH_WALL_H);
            } else {
                EnemyClSetType(obj, EN_CL_TYPE_NORMAL);
            }
            break;
        }
    /* fall through */
    case CHASE_LOOK:
        if ((EnemyFatCalcSongPos(obj, vec) >= COS30 || EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(1.5f)) &&
            !EnemyClCheckHitEyeOnlyWall(0, tpos, EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER))) {
            EnemyObjSetStep(obj, EN_FAT_STEP_CONFRONT);
            return;
        }
        EnemyFatSetEventPlayerCheck(obj);
        break;
    case CHASE_SHAFT:                       /* never: to the shaft's wall, then up or down (RISE) */
        EnemyGetCylinderCenterPos(tpos);
        tpos[1] = pos[1];
        sgVector3Sub(vec, pos, tpos);
        d = sgVector3NormalizeLen(vec, vec);
        sgVector3Scale(vec, vec, METER(14.7f));
        sgVector3Add(target, tpos, vec);
        if (sgMathAbsF(ppos[1] - pos[1]) < METER(2.5f)) {
            EnemyGhostCommonResetHeightTarget(obj, ppos[1] - FAT_HEIGHT);
            EnemyObjSetSubStep(obj, CHASE_SEARCH);
        } else if (d > METER(14.0f)) {
            sgVectorCopy(tpos, pos);
            tpos[1] = ppos[1];
            if (!EnemyClCheckHitOnlyWall(0, pos, tpos) && !EnemyClCheckHitOnlyWall(0, tpos, ppos)) EnemyObjSetStep(obj, EN_FAT_STEP_RISE);
        }
        break;
    }

    r = EnemyMeasureTargetDir(target, pos);
    ew->rot = EnemyCloseToTargetAngle(ew->rot, r, RAD(90.0f) * dt);
    sgVu0SinCos(vec, ew->rot);
    switch (EnemyGhostCommonMoveMode(obj)) {
    case GHOST_MOVE_SLOW:
    default:
        if (!EnemyCheckCharaClip(obj) && EnemyObjSubStep(obj) != CHASE_SHAFT &&
            !EnemyClCheckHitEyeOnlyWall(0, pos, EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER))) {
            d = EnemyParameterMoveSpeed(ENEMY_KIND_FAT, 0);
            break;
        }
    /* fall through */
    case GHOST_MOVE_FAST:
        d = EnemyParameterMoveSpeed2(ENEMY_KIND_FAT, 0);            /* faster while he cannot see it */
        break;
    }

    d *= 1.0f - 0.5f * ew->slowly;
    sgVector3Scale(vec, vec, d * dt);
    EnemyClAddMove(obj, vec);
}

/* Into a wall, or through a thin one (EnemyGhostCommonThroughWall). */
// XBOX 0x0007d910 PC 0x0047a0c0
static void EnemyFatControlIntoWall(sfObj *obj)
{
    int r;

    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemyFatAnimeSet(obj, EN_FAT_ANM_ANT);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyObjSetMode(obj, EN_FAT_MODE_WALL);
    }
    fat_into_wall_parameter.move_speed = EnemyParameterMoveSpeed2(ENEMY_KIND_FAT, 0);
    r = EnemyGhostCommonThroughWall(obj, &fat_into_wall_parameter);
    switch (r) {
    case GHOST_THROUGH_NO_WAY:
        EnemyObjSetStep(obj, EN_FAT_STEP_FLOAT);
        break;
    case GHOST_THROUGH_INSIDE:
        EnemyObjSetStep(obj, EN_FAT_STEP_IN_WALL);
        break;
    case GHOST_THROUGH_BEHIND:
        EnemyObjSetStep(obj, EN_FAT_STEP_CHASE);
        break;
    }
}

/* Moves about inside the wall, to where it can come out in front of the player: 1.25 times its faster speed outside (MoveSpeed2)
   until it has found a place, then five times. Nothing can hit it meanwhile. */
// XBOX 0x0007d990 PC 0x0047a140
static void EnemyFatControlInWall(sfObj *obj)
{
    int r;

    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemyObjSetMode(obj, EN_FAT_MODE_WALL);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
    }
    fat_in_wall_parameter.move_speed = 5.0f * EnemyParameterMoveSpeed2(ENEMY_KIND_FAT, 0);
    r = EnemyGhostCommonInWall(obj, &fat_in_wall_parameter);
    switch (r) {
    case GHOST_IN_WALL_READY:
        EnemyObjSetStep(obj, EN_FAT_STEP_FROM_WALL);
        break;
    case GHOST_IN_WALL_THIN:
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyObjSetStep(obj, EN_FAT_STEP_INTO_WALL);
        break;
    case GHOST_IN_WALL_ROOM:                /* never: for points in the room, and no scene has any */
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyObjSetStep(obj, EN_FAT_STEP_CHASE);
        break;
    }
}

/* Comes out of the wall. It can be hit only when it is out. */
// XBOX 0x0007da20 PC 0x0047a1d0
static void EnemyFatControlFromWall(sfObj *obj)
{
    int r;

    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemyObjWork(obj);
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
        EnemyObjSetMode(obj, EN_FAT_MODE_WALL);
    }
    fat_from_wall_parameter.move_speed = EnemyParameterMoveSpeed2(ENEMY_KIND_FAT, 0);
    r = EnemyGhostCommonAppearFromWall(obj, &fat_from_wall_parameter);
    switch (r) {
    case GHOST_APPEAR_COMING:
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        break;
    case GHOST_APPEAR_OUT:
        break;
    case GHOST_APPEAR_FINISHED:
        EnemyClSetPriority(obj, EN_CL_PRIO_LIGHT);
        if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(5.0f)) {
            EnemyObjSetStep(obj, EN_FAT_STEP_CONFRONT);
        } else {
            EnemyObjSetStep(obj, EN_FAT_STEP_CHASE);
        }
        break;
    }
}

/* It has been hit. First it takes the damage and chooses how it goes on: without health it falls to the ground; as a ball if its endurance is used
   up, or in the spray; else it only flinches, and then backs away (ESCAPE). */
// XBOX 0x0007dac0 PC 0x0047a270
static void EnemyFatControlDamage(sfObj *obj)
{
    EnemyFatWork *ew;
    sgVec4 vec;
    float dt;
    float rdt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    rdt = EnemyReverseDT();

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN: {
        EnemyBattleDamage bd;
        sgVec4 dir;
        sgVec4 rrot;
        int motion;
        int d;
        int nextstep;
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonSetHeight(obj, -FAT_HEIGHT);
        EnemyObjSetMode(obj, EN_FAT_MODE_DAMAGE);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL);
        EnemyClSetPriority(obj, EN_CL_PRIO_LIGHT);
        ew->on_sing = FAT_SING_STOP;
        EnemyBattleDamageSynthesize(&bd, obj);
        if (EnemyBattleDamageSoundType(bd.kind)) {
            EnemySoundCallT(obj, SE_FAT_DAMAGE);
        } else {
            EnemySoundCallTR(obj, SE_FAT_DAMAGE_S, 1.0f);
        }
        sgQuatConjugate(rrot, EnemyObjCharaRot(obj));
        sgQuatMulVector(dir, rrot, bd.dir);
        sgVector3Scale(ew->hitback, bd.dir, bd.shock);
        if (BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT) bd.damage = EnemyBattleMaxHP(obj);      /* a silver bullet */
        d = EnemyBattleReduceHP(obj, bd.damage) <= 0.0f;
        if (d) {
            if (EnemyBattleHP(obj) <= 0.0f && can_down()) {
                ew->falling_direction = dir[2] > 0.0f;
                if (BattleAttackStrength(bd.kind)) {
                    motion = EN_FAT_ANM_XXSU + ew->falling_direction;
                } else {
                    motion = EN_FAT_ANM_XXPU + ew->falling_direction;
                }
                EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
                EnemyObjSetCenterHeight(obj, METER(0.2f));
                EnemyObjSetFloatHeight(obj, METER(0.2f));
                EnemyObjTargetPosIsMovePart(obj, 0.0f);
                ew->move_size = METER(0.4f);
                EnemyClPartChangeRadius(obj, 0, METER(0.6f));
                nextstep = DAMAGE_FALL;
            } else {
                motion = EN_FAT_ANM_XXPS;
                EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
                ew->move_size = METER(0.4f);
                EnemyClPartChangeRadius(obj, 0, METER(0.5f));
                nextstep = DAMAGE_BALL;
            }
        } else if (bd.kind == BAK_PLAYER_SPRAY) {
            motion = EN_FAT_ANM_XXPS;
            EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
            ew->move_size = METER(0.4f);
            EnemyClPartChangeRadius(obj, 0, METER(0.5f));
            nextstep = DAMAGE_BALL;
        } else {
            nextstep = DAMAGE_FLINCH;
            switch (BattleAttackStrength(bd.kind)) {
            case BATTLE_STRENGTH_NORMAL:
                if (dir[2] <= 0.0f) {
                    motion = EN_FAT_ANM_DMH1;
                } else {
                    motion = EN_FAT_ANM_DMH2;
                }
                break;
            default:
                if (dir[2] <= 0.0f) {
                    motion = EN_FAT_ANM_DMP1;
                } else {
                    motion = EN_FAT_ANM_DMP2;
                }
                break;
            }
        }
        if (nextstep != DAMAGE_FLINCH) {
            EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        } else {
            EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CIRCLELIMIT);
        }
        EnemyFatAnimeSet(obj, motion);
        EnemyObjSetSubStep(obj, nextstep);
        break;
    }
    case DAMAGE_FLINCH:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_FAT_STEP_ESCAPE);
        break;
    case DAMAGE_BALL:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_FAT_STEP_DOWN);
        break;
    case DAMAGE_FALL:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_FAT_STEP_DOWN2);
        break;
    }

    sgVector3Scale(vec, ew->hitback, 20.0f * dt);
    EnemyClAddMove(obj, vec);
    rdt = rdt * rdt;
    sgVector3Scale(ew->hitback, ew->hitback, rdt * rdt);
}

/* A ball on the floor, for up to four seconds, or longer without endurance. If the player bumps into it, it may burst open and throw him down
   (BAK_FAT_BOMB, within 2 m); else it opens gently. */
// XBOX 0x0007f280 PC 0x0047bab0
static void EnemyFatControlDown(sfObj *obj)
{
    EnemyFatWork *ew;
    sgVec4 vec;
    float dt;
    float rdt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    rdt = EnemyReverseDT();

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyObjSetCenterHeight(obj, 0.0f);
        EnemyObjSetFloatHeight(obj, METER(0.4f));
        ew->move_size = METER(0.4f);
        EnemyClPartChangeRadius(obj, 0, METER(0.5f));
        ew->timer = 4.0f * sgMathRandF();
        EnemyObjNextSubStep(obj);
    /* fall through */
    case DOWN_LIE:
        if (EnemyObjAnimeNum(obj) == EN_FAT_ANM_SPH) {
            if (EnemyClCheckLastCollidePlayer(obj) && sgMathRandF() < 0.05f) {
                EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
                EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
                ew->move_size = METER(0.7f);
                EnemyClPartChangeRadius(obj, 0, METER(0.6f));
                EnemyFatAnimeSet(obj, EN_FAT_ANM_UPS);
                if (FAT_ATTACK(BAK_FAT_BOMB)) {
                    ew->on_attack = 2;
                    EnemyBattleAttackChangePos(obj, 0, EnemyObjCharaCenterPos(obj), METER(2.0f));
                    EnemySoundCallT(obj, SE_FAT_HIT);
                }
                EnemyObjNextSubStep(obj);
                return;
            }
            ew->timer -= dt;
            if (ew->timer <= 0.0f) {
                if (EnemyBattleEndurance(obj) <= 0.0f && sgMathRandF() < 0.5f) {
                    EnemyFatAnimeSet(obj, EN_FAT_ANM_ROTS);
                    ew->timer = 5.0f * sgMathRandF();
                } else {
                    EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
                    EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
                    ew->move_size = METER(0.7f);
                    EnemyClPartChangeRadius(obj, 0, METER(0.6f));
                    EnemyFatAnimeSet(obj, EN_FAT_ANM_NTSP);
                    EnemyAnimeSetFrame(obj, -1);
                    EnemyAnimeSetSpeed(obj, -1.0f);
                    EnemyObjNextSubStep(obj);
                    return;
                }
            }
        }
        break;
    case DOWN_OPEN:
        EnemyEventSet(EnemyEDAnimeIsEnd, obj, EnemyEDFatRevival, obj);
        return;
    }

    if (EnemyObjAnimeNum(obj) != EN_FAT_ANM_SPH) EnemyEventSet(EnemyEDAnimeIsEnd, obj, EnemyEDFatRollUp, obj);
    sgVector3Scale(vec, ew->hitback, 20.0f * dt);
    EnemyClAddMove(obj, vec);
    rdt = rdt * rdt;
    sgVector3Scale(ew->hitback, ew->hitback, rdt * rdt);
}

/* It lies on the ground. Without health for one to two minutes, in which the player can pin it down with a sword (EnemyEDFatFinish). Only without
   health does it get here; the times for one that still has some are never used. */
// XBOX 0x0007f520 PC 0x0047bd60
static void EnemyFatControlDown2(sfObj *obj)
{
    EnemyFatWork *ew;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
    case DOWN2_REMEMBERED:
    case DOWN2_RELEASED:
        EnemyClSetPriority(obj, EN_CL_PRIO_HEAVY);
        EnemyObjSetCenterHeight(obj, METER(0.2f));
        EnemyObjSetFloatHeight(obj, METER(0.2f));
        EnemyObjTargetPosIsMovePart(obj, 0.0f);
        ew->move_size = METER(0.4f);
        EnemyClPartChangeRadius(obj, 0, METER(0.6f));
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyObjSetMode(obj, EN_FAT_MODE_LIE);
        if (EnemyObjSubStep(obj) == DOWN2_RELEASED) {
            EnemyGhostCommonSetDownTimer(obj, 2.0f + 3.0f * sgMathRandF());
        } else if (EnemyObjSubStep(obj) != DOWN2_REMEMBERED) {
            if (EnemyBattleHP(obj) <= 0.0f) {
                EnemyGhostCommonSetDownTimer(obj, 60.0f + 60.0f * sgMathRandF());
            } else if (EnemyBattleEndurance(obj) > 0.0f || EnemyBattleDiceHP(obj, 0.0f, 50.0f)) {
                EnemyGhostCommonSetDownTimer(obj, 0.0f);
            } else {
                EnemyGhostCommonSetDownTimer(obj, 3.0f + 3.0f * sgMathRandF());
            }
        }
        if (EnemyGhostCommonDownTimer(obj) > 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        } else {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        }
        EnemyObjSetSubStep(obj, DOWN2_LIE);
        break;
    case DOWN2_LIE:
        if (EnemyGhostCommonDownTimer(obj) <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            ew->timer = 0.1f;
            EnemyObjSetSubStep(obj, DOWN2_RISE);
        } else if (sgMathRandF() < 0.001f) {
            /* it stirs. In the other ghosts this lengthens the time it lies; this timer hardly matters: see EXORCISM_RISE */
            ew->timer += 1.0f + 5.0f * sgMathRandF();
            EnemyFatAnimeSet(obj, EN_FAT_ANM_ROTU + ew->falling_direction);
        } else if (EnemyObjAnimeNum(obj) != EN_FAT_ANM_DNTU && EnemyObjAnimeNum(obj) != EN_FAT_ANM_DNTD && EnemyAnimeIsEnd(obj)) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_DNTU + ew->falling_direction);
        }
        break;
    case DOWN2_RISE:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_UPU + ew->falling_direction);
            EnemyObjNextSubStep(obj);
        }
        break;
    case DOWN2_GET_UP:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDFatRevival, obj);
        break;
    }
}

/* Something holy has struck it down: a candle or the medallion (EnemyFatCheckExorcismDamage), or a silver bullet while it lay in DOWN2. It lies for
   10 to 20 minutes. */
// XBOX 0x0007f800 PC 0x0047c030
static void EnemyFatControlExorcismDown(sfObj *obj)
{
    EnemyFatWork *ew;

    ew = EnemyObjWork(obj);
    EnemyEventAnnul(EnemyEDClCheckLastCollidePlayer, obj);

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyClExistPlayerMove(obj);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyGhostCommonSetTransparency(obj, 0.0f);
        EnemyGhostCommonStainDisappear(obj);
        EnemyGhostCommonStickyCut(obj);
        EnemyGhostCommonSoundStop(obj);
        EnemyClSetPriority(obj, EN_CL_PRIO_HEAVY);
        EnemySoundCallTR(obj, SE_FAT_DAMAGE_S, 1.0f);
        ew->down_count = 0;
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_DYING) {      /* never: one that lies already begins with another sub step */
            EnemyFatAnimeSet(obj, EN_FAT_ANM_DNTU + ew->falling_direction);
            EnemyGhostCommonSetDownTimer(obj, 600.0f + 600.0f * sgMathRandF());
            EnemyObjSetSubStep(obj, EXORCISM_LIE);
            break;
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        ew->falling_direction = sgMathRandF() < 0.5f;
        EnemyFatAnimeSet(obj, EN_FAT_ANM_XXPU + ew->falling_direction);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyGhostCommonEnterPointUnlock(obj);
        EnemyObjSetCenterHeight(obj, METER(0.2f));
        EnemyObjSetFloatHeight(obj, METER(0.2f));
        EnemyObjTargetPosIsMovePart(obj, 0.0f);
        ew->move_size = METER(0.4f);
        EnemyClPartChangeRadius(obj, 0, METER(0.6f));
        EnemyObjSetMode(obj, EN_FAT_MODE_LIE);
        ew->on_sing = FAT_SING_STOP;
        EnemyObjNextSubStep(obj);
        break;
    case EXORCISM_FALL:
        if (EnemyAnimeIsEnd(obj) || EnemyAnimeIsLoop(obj)) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
            EnemyFatAnimeSet(obj, EN_FAT_ANM_DNTU + ew->falling_direction);
            if (EnemyBattleHP(obj) <= 0.0f) {
                EnemyGhostCommonSetDownTimer(obj, 600.0f + 600.0f * sgMathRandF());
            } else {                        /* never: only one without health gets here */
                EnemyGhostCommonSetDownTimer(obj, 3.0f * sgMathRandF());
            }
            EnemyObjNextSubStep(obj);
        }
        break;
    case EXORCISM_LIE:
        if (EnemyGhostCommonDownTimer(obj) <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            EnemyObjSetSubStep(obj, EXORCISM_RISE);
        }
        break;
    case EXORCISM_RISE:                     /* timer is not set here: what is left of it from before still has to pass */
        ew->timer -= EnemySecondPerFrame();
        if (ew->timer <= 0.0f) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_UPU + ew->falling_direction);
            EnemyObjNextSubStep(obj);
        }
        break;
    case EXORCISM_GET_UP:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDFatRevival, obj);
        break;
    }
}

/* The same before the story lets it lie: as a ball. Never reached (can_down). */
// XBOX 0x0007ddc0 PC 0x0047a5c0
static void EnemyFatControlExorcismDownT(sfObj *obj)
{
    EnemyFatWork *ew;

    ew = EnemyObjWork(obj);
    EnemyEventAnnul(EnemyEDClCheckLastCollidePlayer, obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyClExistPlayerMove(obj);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyGhostCommonSetTransparency(obj, 0.0f);
        EnemyGhostCommonStainDisappear(obj);
        EnemyGhostCommonStickyCut(obj);
        EnemyGhostCommonSoundStop(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyClSetPriority(obj, EN_CL_PRIO_LIGHT);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyGhostCommonEnterPointUnlock(obj);
        ew->move_size = METER(0.4f);
        EnemyClPartChangeRadius(obj, 0, METER(0.5f));
        EnemySoundCallT(obj, SE_FAT_DAMAGE);
        ew->on_sing = FAT_SING_STOP;
        if (EnemyObjAnimeNum(obj) == EN_FAT_ANM_SPH) {
            EnemyGhostCommonSetDownTimer(obj, 600.0f + 600.0f * sgMathRandF());
            EnemyObjSetSubStep(obj, EXORCISM_T_LIE);
        } else {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_XXPS);
            EnemyObjNextSubStep(obj);
        }
        break;
    case EXORCISM_T_FALL:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_SPH);
            EnemyGhostCommonSetDownTimer(obj, 600.0f + 600.0f * sgMathRandF());
            EnemyObjNextSubStep(obj);
        }
        break;
    case EXORCISM_T_LIE:
        if (EnemyGhostCommonDownTimer(obj) <= 0.0f) EnemyObjSetStep(obj, EN_FAT_STEP_DOWN);
        break;
    }
}

/* A sword pins it to the ground (player_sword.c), and now and then it writhes. When the player pulls the sword out it soon gets up. */
// XBOX 0x0007df60 PC 0x0047a760
static void EnemyFatControlFinished(sfObj *obj)
{
    EnemyFatWork *ew;

    ew = EnemyObjWork(obj);

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyGhostCommonSoundCall(obj, SE_FAT_PINNED);
    /* fall through */
    case FINISHED_NOW:
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyClMovePartChangeSize(obj, 0.0f);
        ew->move_size = 0.0f;
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
        if (EnemyObjSubStep(obj) == FINISHED_NOW) {
            ew->timer = 1.0f;
            EnemyObjSetSubStep(obj, FINISHED_BEFORE);
            break;
        }
        switch (EnemyObjAnimeNum(obj)) {
        default:
            ew->falling_direction = FAT_ON_BACK;
            break;
        case EN_FAT_ANM_ROTD:
        case EN_FAT_ANM_DNTD:
        case EN_FAT_ANM_TDMD:
            ew->falling_direction = FAT_ON_FACE;
            break;
        }
        EnemyObjNextSubStep(obj);
        break;
    case FINISHED_WRITHE:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyGhostCommonSoundCall(obj, SE_FAT_PINNED);
            EnemyFatAnimeSet(obj, EN_FAT_ANM_DNTU + ew->falling_direction);
            EnemyObjNextSubStep(obj);
        }
    /* fall through */
    case FINISHED_LIE:
        if (EnemyGhostCheckRemoveSword(obj)) {
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL);
            EnemyFatAnimeSet(obj, EN_FAT_ANM_ROTU + ew->falling_direction);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
            ew->down_count = 0;
            EnemyGhostCommonSoundStop(obj);
            EnemyObjSetStep(obj, EN_FAT_STEP_DOWN2);
            EnemyObjSetSubStep(obj, DOWN2_RELEASED);
        } else if (EnemyObjAnimeNum(obj) < EN_FAT_ANM_TDMU && sgMathRandF() < 0.001f) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_TDMU + ew->falling_direction);
            EnemyObjSetSubStep(obj, FINISHED_WRITHE);
        }
        break;
    case FINISHED_BEFORE:
        ew->timer -= EnemySecondPerFrame();
        if (ew->timer <= 0.0f) {
            EnemyFatAnimeSet(obj, EN_FAT_ANM_TDMU + ew->falling_direction);
            EnemySoundCallT(obj, SE_FAT_TWITCH);
            EnemyObjSetSubStep(obj, FINISHED_WRITHE);
        }
        break;
    }
}

/* Waits for him in the air, singing (placed with ENEMY_PLACE_WAIT). When he is within 5 m and no wall is in between, it comes down to him and goes on
   singing; only when he is more than 7 m away again does it go after him (CHASE). If he gets more than 2 m below the floor it is over, it goes into a
   wall. */
// XBOX 0x00081140 PC 0x0047d9a0
static void EnemyFatControlWait(sfObj *obj)
{
    EnemyFatWork *ew;
    float *pos;
    float *ppos;
    float a;
    float dt;
    float dist;
    EnemyMeasureResult mres;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER);
    dist = EnemyMeasureTargetDistXZ(ppos, pos);
    dt = EnemySecondPerFrame();

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyFatAnimeSet(obj, EN_FAT_ANM_ATT1);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyObjSetMode(obj, EN_FAT_MODE_SING);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeightTarget(obj, pos[1]);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case WAIT_SING:
        if (dist < METER(5.0f) && !EnemyClCheckHitOnlyWall(0, pos, ppos)) {
            EnemyGhostCommonSetHeight(obj, -FAT_HEIGHT);
            EnemyObjNextSubStep(obj);
            break;
        }
        if (EnemyMeasureMyFloor(&mres, obj)) {
            if (ppos[1] > mres.pos[1] + METER(2.0f)) {
                ew->on_sing = FAT_SING_STOP;
                EnemyObjSetStep(obj, EN_FAT_STEP_INTO_WALL);
                return;
            }
            if (ppos[1] > mres.pos[1]) {
                a = EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER);
                ew->rot = EnemyCloseToTargetAngle(ew->rot, a, RAD(45.0f) * dt);
            }
        }
        break;
    case WAIT_NEAR:
        a = EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER);
        ew->rot = EnemyCloseToTargetAngle(ew->rot, a, RAD(45.0f) * dt);
        if (dist > METER(7.0f)) {
            EnemyObjSetStep(obj, EN_FAT_STEP_CHASE);
            ew->on_sing = FAT_SING_STOP;
            return;
        }
        break;
    }

    EnemyFatSetSong(obj);
    if (EnemyFatCheckSongEnd(obj)) {        /* from the beginning again */
        EnemySoundADXStopSudden(ew->singing_song);
        ew->singing_song = 0;
        ew->on_sing = FAT_SING_OFF;
    }
}

/* ---------------------------------------------------------------- what the steps share */

/* Its curse: hurts the player when he is near (player_battle_curse.c), also from inside a wall; but not while it falls, is a ball that lies there,
   lies itself or is pinned down. */
// XBOX 0x0007e1a0 PC 0x0047a9a0
static void EnemyFatSetExtentDamage(sfObj *obj)
{
    EnemyFatAnime anime;

    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_DAMAGE:
        anime = EnemyObjAnimeNum(obj);
        if ((anime >= EN_FAT_ANM_XXPS && anime <= EN_FAT_ANM_ROTD) || (anime >= EN_FAT_ANM_DNTU && anime <= EN_FAT_ANM_DNTD) ||
            anime == EN_FAT_ANM_SPH) {
            break;
        }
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
        EnemyBattleAttackSetDamageExtent(obj, 0, 1.0f, 1.0f);
        break;
    }
}

/* What candles and the medallion do to it (exorcism_damage): it loses health, ten times that number, and is slowed down. Without health it falls
   (EXORCISM_DOWN), except inside a wall or while it is just coming out of one. Near one that lies there nothing happens (EnemyFatSetExtentDamage);
   one that is getting up lies down again, for five minutes or longer (not if it is in EXORCISM_GET_UP already). */
// XBOX 0x0007e220 PC 0x0047aa20
static void EnemyFatCheckExorcismDamage(sfObj *obj)
{
    EnemyFatWork *ew;
    float d;

    ew = EnemyObjWork(obj);
    d = EnemyBattleGetExorcismDamage(obj);
    if (d > 0.0f) {
        d *= 10.0f;
        if (EnemyBattleReduceHPOnly(obj, d) <= 0.0f) {
            if (EnemyObjCondition(obj) == ENEMY_CONDITION_HIDDEN) return;
            switch (EnemyObjStep(obj)) {
            case EN_FAT_STEP_EXORCISM_DOWN:
                EnemyBattleResetExorcismDamage(obj);
                if (EnemyGhostCommonDownTimer(obj) < 300.0f) EnemyGhostCommonSetDownTimer(obj, 300.0f);
                if (EnemyObjSubStep(obj) == EXORCISM_RISE) {
                    EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
                    EnemyObjSetSubStep(obj, EXORCISM_LIE);
                }
                break;
            case EN_FAT_STEP_DOWN2:
                if (EnemyObjSubStep(obj) != DOWN2_GET_UP) {
                    EnemyObjSetStep(obj, EN_FAT_STEP_EXORCISM_DOWN);
                    EnemyObjSetSubStep(obj, EXORCISM_FALL);
                } else {
                    EnemyObjSetStep(obj, EN_FAT_STEP_EXORCISM_DOWN);
                }
                break;
            case EN_FAT_STEP_DOWN:
                if (can_down()) {
                    EnemyObjSetStep(obj, EN_FAT_STEP_EXORCISM_DOWN);
                } else {
                    EnemyObjSetSubStep(obj, ENEMY_SUB_STEP_BEGIN);
                }
                break;
            case EN_FAT_STEP_FROM_WALL:
                if (!EnemyGhostCommonCheckAppearFinish(obj)) break;
            /* fall through */
            default:
                if (can_down()) {
                    EnemyObjSetStep(obj, EN_FAT_STEP_EXORCISM_DOWN);
                } else {
                    EnemyObjSetStep(obj, EN_FAT_STEP_EXORCISM_DOWN_T);
                }
                break;
            case EN_FAT_STEP_EXORCISM_DOWN_T:
            case EN_FAT_STEP_FINISHED:
                break;
            }
        } else {
            EnemyBattleResetExorcismDamage(obj);
        }
        ew->slowly = sgMathMinF(ew->slowly + EnemySecondPerFrame(), 1.0f);
    } else {
        ew->slowly = sgMathMaxF(ew->slowly - EnemySecondPerFrame(), 0.0f);
    }
}

/* One frame of singing: begins the song, or makes it heard again, and sets its volume: the more they look at each other the louder, quiet behind a
   wall. It hurts like a curse, within 1 m of the place where the song seems to come from (EnemyFatCalcSongPos), if they look at each other well
   enough. */
// XBOX 0x0007fa70 PC 0x0047c2a0
static void EnemyFatSetSong(sfObj *obj)
{
    EnemyFatWork *ew;
    float *pos;
    float *ppos;
    sgVec4 spos;
    float d;
    float dt;
    int song_no;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    ppos = EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER);
    pos = EnemyObjCharaCenterPos(obj);
    song_no = ew->singing_song;
    if (song_no == 0) {
        song_no = song_name[0];
        ew->singing_song = song_no;
        ew->song_volume = 1.0f;
        EnemySoundADXStart(song_no, 1.0f);
    } else if (ew->song_pause) {
        if (ew->song_pause == FAT_SONG_SILENT) {
            EnemySoundADXRestart(song_no);
            ew->song_volume = 0.0f;
        }
        ew->song_pause = FAT_SONG_HEARD;
    }
    d = EnemyFatCalcSongPos(obj, spos);
    if (EnemyClCheckHitEyeOnlyWall(0, pos, ppos)) d = -1.0f;
    ew->song_volume = EnemyCloseToTarget(ew->song_volume, sgMathMaxF(d, 0.2f), 2.0f * dt);
    EnemySoundADXChange(song_no, ew->song_volume, spos);
    if (d >= COS75) EnemyBattleAttackSetCurse(spos, METER(1.0f), EnemyParameterAttackPoint(ENEMY_KIND_FAT, 0, 1));
    ew->on_sing = FAT_SING_ON;
}

/* Returns 1 if the song is over, or there is none. */
// XBOX 0x0007e400 PC 0x0047abd0
static int EnemyFatCheckSongEnd(sfObj *obj)
{
    EnemyFatWork *ew;

    ew = EnemyObjWork(obj);
    if (ew->singing_song == 0) return 1;
    return EnemySoundADXCheckPlayNow(ew->singing_song) == 0;
}

/* pos: where the song seems to come from: from the ghost itself up to where he stands, the nearer to him the better he hears it. Returns how well: 1
   if they look each other in the face, 0 if one of them looks away. */
// XBOX 0x0007e430 PC 0x0047ac00
static float EnemyFatCalcSongPos(sfObj *obj, float *pos)
{
    float *cpos;
    float *ppos;
    sgVec4 pdir;
    sgVec4 dir;
    sgVec4 wdir;
    sgVec4 vec;
    float d;

    ppos = EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER);
    sgVectorCopy(pdir, EnemyGetPlayerEyeDir(ENEMY_PLAYER_TYPE_PLAYER));
    cpos = EnemyObjCharaCenterPos(obj);
    EnemyQuatToVectorZ(dir, EnemyObjCharaRot(obj));
    pdir[1] = 0.0f;
    dir[1] = 0.0f;
    sgVector3Sub(vec, ppos, cpos);
    vec[1] = 0.0f;
    sgVector3Normalize(pdir, pdir);
    sgVector3Normalize(dir, dir);
    sgVector3Normalize(wdir, vec);
    d = sgMathMaxF(sgVector3Dot(dir, wdir), 0.0f);
    d *= sgMathMaxF(-sgVector3Dot(pdir, wdir), 0.0f);
    sgVector3Scale(vec, vec, d);
    sgVector3Add(pos, cpos, vec);
    return d;
}

/* Goes to him (CONFRONT) as soon as it notices him: it sees him within 10 m and 67 degrees to either side, and within 3 m it need not see him. While
   it sings to him or goes after him, it is registered what happens when it loses him. */
// XBOX 0x0007fbe0 PC 0x0047c400
static void EnemyFatSetEventPlayerCheck(sfObj *obj)
{
    EnemyFatWork *ew;
    EnemySenseData *es;

    ew = EnemyObjWork(obj);
    es = ew->player_check;
    es->pos = EnemyObjCharaCenterPos(obj);
    es->rot = EnemyObjCharaRot(obj);
    es->check_height = FAT_HEIGHT;
    es->player = ENEMY_PLAYER_TYPE_PLAYER;
    if (EnemyIsPlayerStealthily(ENEMY_PLAYER_TYPE_PLAYER)) {        /* never: nothing sets PlayerUIWork.silent */
        es->dist_limit = METER(5.0f);
        es->dist_limit2 = METER(1.0f);
        es->angle_limit = RAD(45.0f);
    } else {
        es->dist_limit = METER(10.0f);
        es->dist_limit2 = METER(3.0f);
        es->angle_limit = RAD(67.5f);
    }
    es->type = EN_SENSE_TYPE_SIGHT_OF_PLAYER;
    switch (EnemyObjStep(obj)) {
    case EN_FAT_STEP_CONFRONT:
        es->type = EN_SENSE_TYPE_NOSIGHT_OF_PLAYER;
        EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, EN_FAT_STEP_CHASE);
        break;
    case EN_FAT_STEP_CHASE:
        es->type = EN_SENSE_TYPE_NOSIGHT_OF_PLAYER;
        EnemyEventSet(EnemyEDSenseTest, es, EnemyEDFatMissingInChase, obj);
        break;
    default:
        EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, EN_FAT_STEP_CONFRONT);
        break;
    }
}

/* Registers what a hit will do to it in this frame. As a rule that is the step DAMAGE; as a ball, or while it still reacts to the last hit,
   EnemyEDFatAdditionalDamage. While it draws back (HURL) or gets up, a hit only costs health. In a wall, coming out of it and pinned down it does
   nothing. */
// XBOX 0x0007fcd0 PC 0x0047c4d0
static void EnemyFatSetEventDamageCheck(sfObj *obj)
{
    EnemyObjWork(obj);
    switch (EnemyObjStep(obj)) {
    case EN_FAT_STEP_FLOAT:
    case EN_FAT_STEP_BALLOON:
    case EN_FAT_STEP_RISE:
    case EN_FAT_STEP_CONFRONT:
    case EN_FAT_STEP_IDLING:
    case EN_FAT_STEP_DASH:
    case EN_FAT_STEP_HURL:
    case EN_FAT_STEP_CAUTION:
    case EN_FAT_STEP_ESCAPE:
    case EN_FAT_STEP_CHASE:
    case EN_FAT_STEP_INTO_WALL:
    case EN_FAT_STEP_WAIT:
        switch (EnemyObjMode(obj)) {
        default:
            if (EnemyObjCondition(obj) != ENEMY_CONDITION_INVINCIBLE) {
                EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_FAT_STEP_DAMAGE);
            } else {
                EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDBattleDamageReduceHP, obj);
            }
            return;
        case EN_FAT_MODE_ROLL:
        case EN_FAT_MODE_DASH:
        case EN_FAT_MODE_BRAKE:
            break;
        }
    /* fall through */
    case EN_FAT_STEP_DAMAGE:
    case EN_FAT_STEP_DOWN:
    case EN_FAT_STEP_EXORCISM_DOWN_T:
        if (EnemyObjCondition(obj) != ENEMY_CONDITION_RISE) {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDFatAdditionalDamage, obj);
        } else {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDBattleDamageReduceHP, obj);
        }
        break;
    case EN_FAT_STEP_FROM_WALL:
        if (EnemyGhostCommonCheckAppearFinish(obj)) EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_FAT_STEP_DAMAGE);
        break;
    case EN_FAT_STEP_DOWN2:
    case EN_FAT_STEP_EXORCISM_DOWN:
        EnemyEventSet(EnemyEDGhostCheckFinish, obj, EnemyEDFatFinish, obj);
        if (EnemyObjCondition(obj) != ENEMY_CONDITION_RISE) {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDFatAdditionalDamageDown, obj);
        } else {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDBattleDamageReduceHP, obj);
        }
        break;
    }
}

// XBOX 0x0007e570 PC 0x0047ad60
static void EnemyEDFatRollUp(void *obj, int result)
{
    EnemyFatAnimeSet(obj, EN_FAT_ANM_SPH);
}

/* ---------------------------------------------------------------- what registered events do. EnemyObjCheckAndSetStepChangeFlag returns 1 if
   something else has changed the step in this frame already: then they leave it alone */

/* It has got up, or out of the ball. If it had no health left it gets 40% of it back; else a part, a quarter at most, the less the higher
   down_count is. The test for exorcism_damage is always true here: EnemyFatCheckExorcismDamage has set it back. */
// XBOX 0x0007e580 PC 0x0047ad70
static void EnemyEDFatRevival(void *obj, int result)
{
    EnemyFatWork *ew;
    float dist;

    ew = EnemyObjWork(obj);
    EnemyClSetPriority(obj, EN_CL_PRIO_LIGHT);
    EnemyObjSetCenterHeight(obj, 0.0f);
    EnemyObjSetFloatHeight(obj, 0.0f);
    EnemyObjTargetPosIsCenter(obj);
    ew->down_count++;
    if (EnemyBattleGetExorcismDamage(obj) <= 0.0f) {
        if (EnemyBattleHP(obj) <= 0.0f) {
            ew->down_count /= 2;
            EnemyBattleAddHP(obj, 0.4f * EnemyBattleMaxHP(obj));
        } else {
            EnemyBattleAddHP(obj, EnemyBattleMaxHP(obj) * (1.0f / (3.0f + ew->down_count)));
        }
    }
    EnemyGhostIgnoreFinishAndRemove(obj);
    dist = EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER);
    if (dist < METER(2.0f) && sgMathRandF() < 0.5f) {
        EnemyObjSetStep(obj, EN_FAT_STEP_CONFRONT);
    } else if (dist < METER(3.0f) && sgMathRandF() < 0.3f) {
        EnemyObjSetStep(obj, EN_FAT_STEP_CAUTION);
    } else {
        EnemyObjSetStep(obj, EN_FAT_STEP_CHASE);
    }
}

/* Hit again while it still reacts to the last hit, or hit as a ball. One that rolls becomes a ball that lies there (DOWN), even without health. A
   ball that lies there already falls to the ground if it has no health left; else it bursts open one time in five. One that flinches goes on as in
   EnemyFatControlDamage. */
// XBOX 0x0007e6a0 PC 0x0047aea0
static void EnemyEDFatAdditionalDamage(void *obj, int result)
{
    EnemyFatWork *ew;
    EnemyBattleDamage bd;
    sgVec4 vec;
    sgVec4 rrot;
    int d;
    int motion;
    int nextstep;

    ew = EnemyObjWork(obj);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
    EnemyObjSetMode(obj, EN_FAT_MODE_DAMAGE);
    EnemyBattleDamageSynthesize(&bd, obj);
    if (BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT) bd.damage = EnemyBattleMaxHP(obj);
    d = EnemyBattleReduceHP(obj, bd.damage) <= 0.0f;
    sgVector3Scale(vec, bd.dir, bd.shock);
    sgVector3Add(ew->hitback, ew->hitback, vec);
    ew->timer = ew->timer * 0.5f + 10.0f * sgMathRandF();
    if (EnemyBattleDamageSoundType(bd.kind)) {
        EnemySoundCallT(obj, SE_FAT_DAMAGE);
    } else {
        EnemySoundCallTR(obj, SE_FAT_DAMAGE_S, 1.0f);
    }

    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    if (EnemyObjStep(obj) == EN_FAT_STEP_DOWN && EnemyObjSubStep(obj) == DOWN_LIE) {
        if (EnemyBattleHP(obj) <= 0.0f && can_down()) {
            EnemyObjSetAnimeNum(obj, ANIME_RESTART);        /* so that the switch below takes the default: it falls to the ground */
        } else if (sgMathRandF() < 0.2f) {
            EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
            ew->move_size = METER(0.7f);
            EnemyClPartChangeRadius(obj, 0, METER(0.6f));
            EnemyFatAnimeSet(obj, EN_FAT_ANM_UPS);
            if (FAT_ATTACK(BAK_FAT_BOMB)) {
                ew->on_attack = 2;
                EnemyBattleAttackChangePos(obj, 0, EnemyObjCharaCenterPos(obj), METER(2.0f));
                EnemySoundCallT(obj, SE_FAT_HIT);
            }
            EnemyObjNextSubStep(obj);
            return;
        }
    }

    nextstep = NEXT_NOTHING;                /* or a sub step of DAMAGE, or NEXT_DOWN */
    switch (EnemyObjAnimeNum(obj)) {
    case EN_FAT_ANM_NTSP:
    case EN_FAT_ANM_SPH:
    case EN_FAT_ANM_DMP3:
    case EN_FAT_ANM_UPS:
    case EN_FAT_ANM_ROTU:                   /* never here: it does not lie on its back. A ball that struggles (ROTS) gets the default */
    case EN_FAT_ANM_XXPS:
        motion = EN_FAT_ANM_DMP3;
        nextstep = NEXT_DOWN;
        break;
    default:
        sgQuatConjugate(rrot, EnemyObjCharaRot(obj));
        sgQuatMulVector(vec, rrot, bd.dir);
        if (d) {
            if (EnemyBattleHP(obj) <= 0.0f && can_down()) {
                ew->falling_direction = vec[2] > 0.0f;
                if (BattleAttackStrength(bd.kind)) {
                    motion = EN_FAT_ANM_XXSU + ew->falling_direction;
                } else {
                    motion = EN_FAT_ANM_XXPU + ew->falling_direction;
                }
                EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
                EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
                EnemyObjSetCenterHeight(obj, METER(0.2f));
                EnemyObjSetFloatHeight(obj, METER(0.2f));
                EnemyObjTargetPosIsMovePart(obj, 0.0f);
                ew->move_size = METER(0.4f);
                EnemyClPartChangeRadius(obj, 0, METER(0.6f));
                nextstep = DAMAGE_FALL;
            } else {
                motion = EN_FAT_ANM_XXPS;
                EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
                EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
                ew->move_size = METER(0.4f);
                EnemyClPartChangeRadius(obj, 0, METER(0.5f));
                nextstep = DAMAGE_BALL;
            }
        } else if (bd.kind == BAK_PLAYER_SPRAY) {
            motion = EN_FAT_ANM_XXPS;
            EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
            EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
            ew->move_size = METER(0.4f);
            EnemyClPartChangeRadius(obj, 0, METER(0.5f));
            nextstep = DAMAGE_BALL;
        } else {
            switch (BattleAttackStrength(bd.kind)) {
            case BATTLE_STRENGTH_NORMAL:
                if (vec[2] <= 0.0f) {
                    motion = EN_FAT_ANM_DMH1;
                } else {
                    motion = EN_FAT_ANM_DMH2;
                }
                break;
            default:
                if (vec[2] <= 0.0f) {
                    motion = EN_FAT_ANM_DMP1;
                } else {
                    motion = EN_FAT_ANM_DMP2;
                }
                break;
            }
        }
        break;
    }

    EnemyFatAnimeSet(obj, motion);
    if (nextstep) {
        if (nextstep > 0) {
            EnemyObjSetStep(obj, EN_FAT_STEP_DAMAGE);
            EnemyObjSetSubStep(obj, nextstep);
        } else {
            EnemyObjSetStep(obj, EN_FAT_STEP_DOWN);
        }
    }
}

/* Hit while it lies. It has no health left. In DOWN2 an ordinary hit first halves the time it is still to lie; a silver bullet makes it 10 to 20
   minutes (EXORCISM_DOWN). Then less than 25 seconds become 30, more get 5 seconds longer, and up to five are added. So if something holy has struck
   it down, a hit always makes it longer. */
// XBOX 0x0007ea50 PC 0x0047b290
static void EnemyEDFatAdditionalDamageDown(void *obj, int result)
{
    EnemyFatWork *ew;
    EnemyBattleDamage bd;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    EnemyBattleReduceHP(obj, bd.damage);
    if (BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT || BattleAttackIsFinish(bd.kind)) EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
    switch (EnemyBattleDamageSoundType(bd.kind)) {
    case EN_DAMAGE_SOUND_QUIET:
        EnemySoundCallTR(obj, SE_FAT_DAMAGE_S, 1.0f);
        break;
    case EN_DAMAGE_SOUND_FINISH:
        EnemySoundCallFinishT(obj, SE_FAT_DAMAGE);
        break;
    default:
        EnemySoundCallT(obj, SE_FAT_DAMAGE);
        break;
    }
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    EnemyFatAnimeSet(obj, EN_FAT_ANM_ROTU + ew->falling_direction);
    if (EnemyObjStep(obj) != EN_FAT_STEP_EXORCISM_DOWN) {
        if (!BattleAttackIsExorcism(bd.kind)) {
            EnemyGhostCommonSetDownTimer(obj, 0.5f * EnemyGhostCommonDownTimer(obj));
        } else {
            EnemyGhostCommonSetDownTimer(obj, 600.0f + 600.0f * sgMathRandF());
            EnemyObjSetStep(obj, EN_FAT_STEP_EXORCISM_DOWN);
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
    EnemyGhostCommonAddDownTimer(obj, 5.0f * sgMathRandF());
}

/* The player has begun to pin it down; the sword goes in later (PlayerSwordStatMain). */
// XBOX 0x0007ebe0 PC 0x0047b430
static void EnemyEDFatFinish(void *obj, int result)
{
    EnemyObjWork(obj);
    EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
    EnemyEffectSetBloodPool(EnemyObjTargetPos(obj), METER(0.7f));
    EnemyObjCheckAndSetStepChangeFlag(obj);
    EnemyObjSetStep(obj, EN_FAT_STEP_FINISHED);
    EnemyObjSetSubStep(obj, FINISHED_NOW);
}

/* It no longer notices him while it goes after him: it gives up only if there is no way to him. */
// XBOX 0x0007ec40 PC 0x0047b490
static void EnemyEDFatMissingInChase(void *obj, int result)
{
    float *pos;
    float *ppos;

    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    if (!EnemyGhostCommonCheckPath(obj, ppos, pos)) {
        EnemyObjSetStep(obj, EN_FAT_STEP_FLOAT);
    } else {
        EnemyObjSetSubStep(obj, CHASE_SEARCH);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
