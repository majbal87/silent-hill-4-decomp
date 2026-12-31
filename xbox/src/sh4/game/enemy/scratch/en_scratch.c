/* sh4/game/enemy/scratch/en_scratch.c: SCRATCH, the ghost that jerks forwards and backwards like a scratched record, Richard Braintree, and NURSE
   (players: Patient), who is no ghost but is built from the same code. What all ghosts have in common is told at the top of en_ghost.h.

   It walks about (WANDER) until it notices the player. Then it goes round him (CAUTION) or after him (CHASE) and attacks: hit after hit (PERFORM),
   one hit (ATTACK), or backwards if he stands behind it (BACK_ATTACK). A SCRATCH can also seize him by the heart (SEIZE), and it often fades out and
   comes back behind him (TO_WARP, TO_WARP2).

   EnemyScratchHandle is called in every frame, for both kinds, and runs one step from scratch_jump_table (EnemyScratchStep in en_scratch.h). Noticing
   him and being hit are registered with en_eventdrive.c in each frame and tested before the next one.

   is_scratch() tells the two kinds apart. Only NURSE has the steps TURN and DEAD; she gives him more rest when he is weak (check_player_hp), and her
   Construct, Destruct and the two for remembering her stand at the end of the file. Only SCRATCH has the jerks, the afterimage, the warping, the
   steps SEIZE, IN_WALL, FINISHED and EVENT, the curse, and is hurt by what is holy. (WARP brings back either of them if it has fallen out of the
   scene.) */
// TIE: EnemyScratchControlBackAttack (Xbox: 4 bytes, `ew` and `pos` change places on the stack with the number of declarations in front of the file.
//      With the headers as they are it matches by its own text. docs/xbox/open-functions.md, "Ties", says what a tie is)
#include "en_scratch.h"
#include "en_hit_effect.h"
#include "game_effect.h"

/* sounds */
#define SE_SCR_WARP     0xec86
#define SE_SCR_DAMAGE_L 0xec87
#define SE_SCR_DAMAGE   0xec88
#define SE_SCR_DIE      0xec89
#define SE_SCR_SCRATCH  0xec8a                          /* from here to MOVE5: what its jerks sound like */
#define SE_SCR_SCRATCH2 0xec8b
#define SE_SCR_MOVE3    0xec8c
#define SE_SCR_MOVE4    0xec8d
#define SE_SCR_MOVE1    0xec8e
#define SE_SCR_MOVE6    0xec8f
#define SE_SCR_MOVE2    0xec90
#define SE_SCR_MOVE5    0xec91
#define SE_SCR_SMALL    0xec92
#define SE_NURSE_DAMAGE_L    0xed4f
#define SE_NURSE_DAMAGE      0xed50
#define SE_NURSE_DIE         0xed51
#define SE_NURSE_ATTACK      0xed58
#define SE_NURSE_BACK_ATTACK 0xed59
#define SE_NURSE_SMALL       0xed5a
#define SE_SCR_SEIZE    0xf07b                          /* these three are stopped by the code itself */
#define SE_SCR_PINNED   0xf07c
#define SE_NURSE_SEIZE  0xf143                          /* never heard: she does not seize him */

/* bones */
enum { SCR_BONE_BODY = 8, SCR_BONE_WEAPON = 0x10, SCR_BONE_HAND = 0x22 };
#define SCR_BONE_FOOT_L 32                              /* these two: the feet for rw_... */
#define SCR_BONE_FOOT_R 33

#define CENTER_HEIGHT METER(0.8f)                       /* of its middle above its feet */
#define STAY_TIME_LIMIT 30.0f                           /* seconds: see EnemyScratchWork.stay_time */

/* The sub steps (EnemyObjSubStep), named after the step they belong to. Each step begins with ENEMY_SUB_STEP_BEGIN, if no other is named here for
   that. Those of DOWN also count for EXORCISM_DOWN, which begins with DOWN_LIE or DOWN_STAIRS_RISE if it comes from DOWN; that of TO_WARP also counts
   for TO_WARP2 */
#define WANDER_PICK        1                            /* a new point to go to */
#define WANDER_WALK        2
#define WANDER_STAND_ONCE  3                            /* meant: until the animation is over. It gets here only at a wall that divides the scene, with
                                                           an animation that never ends */
#define WANDER_STAND       4                            /* for 2 to 4 seconds */
#define PERFORM_BEGIN      1
#define PERFORM_GO_ON      2
#define PERFORM_STOPPED    3
#define PERFORM_STEADY     4
#define PERFORM_TO_CHASE   5                            /* these two: the last hit; then CHASE or CAUTION */
#define PERFORM_TO_CAUTION 6
#define CAUTION_TURN       1
#define CAUTION_SIDEWAYS   2
#define CHASE_WALK         1
#define WARP_VANISH        1
#define WARP_APPEAR        2
#define TO_WARP_FADE_OUT   1
#define ATTACK_HIT         1
#define SEIZE_WALK_UP      1
#define SEIZE_REACH_OUT    2
#define SEIZE_HOLD         3
#define SEIZE_LET_GO       4
#define BACK_ATTACK_HIT    1
#define TURN_ROUND         1
#define IN_WALL_WAIT       1
#define DAMAGE_STAND       1                            /* as damage_anime_set chooses them: stays on its feet */
#define DAMAGE_FALL        2
#define DAMAGE_CHAINSAW    3
#define DAMAGE_FALL_STAIRS 4
#define DAMAGE_WARP        5
#define DAMAGE_SPRAY       6                            /* a SCRATCH in the spray ... */
#define DAMAGE_SPRAY_NURSE 7                            /* ... and a NURSE */
#define DOWN_LIE           1
#define DOWN_RISE          2
#define DOWN_GET_UP        3
#define DOWN_STAIRS_FALL   4                            /* these four on stairs: bumps down from stair to stair */
#define DOWN_STAIRS_LIE    5
#define DOWN_STAIRS_RISE   6
#define DOWN_STAIRS_GET_UP 7
#define DOWN_REMEMBERED    98                           /* these two begin the step: it lay here already ... */
#define DOWN_RELEASED      99                           /* ... or the sword has been pulled out */
#define FINISHED_WRITHE    1
#define FINISHED_LIE       2
#define FINISHED_WAIT      3                            /* after FINISHED_NOW, for a second */
#define FINISHED_NOW       99                           /* begins the step: he has just begun to pin it down. With ..._BEGIN it is found like that */
#define SCR_EVENT_FLOAT    1
#define SCR_EVENT_REST     2                            /* plays the rest of the animation */

/* EnemyScratchDamageSoundCall: the cry for a hit, the place in sound_scr and sound_det */
#define SCR_CRY_QUIET 0                                 /* EN_DAMAGE_SOUND_QUIET, also if it has no health left; not twice within a second */
#define SCR_CRY_DIE   1                                 /* it has no health left */
#define SCR_CRY_SHOT  2                                 /* EN_DAMAGE_SOUND_SHOT */
#define SCR_CRY_HIT   3                                 /* any other hit */

static void EnemyScratchControlInit(sfObj *obj);
static void EnemyScratchControlWander(sfObj *obj);
static void EnemyScratchControlPerform(sfObj *obj);
static void EnemyScratchControlCaution(sfObj *obj);
static void EnemyScratchControlChase(sfObj *obj);
static void EnemyScratchControlWarp(sfObj *obj);
static void EnemyScratchControlToWarp(sfObj *obj);
static void EnemyScratchControlToWarp2(sfObj *obj);
static void EnemyScratchControlAttack(sfObj *obj);
static void EnemyScratchControlSeize(sfObj *obj);
static void EnemyScratchControlBackAttack(sfObj *obj);
static void EnemyScratchControlTurn(sfObj *obj);
static void EnemyScratchControlInWall(sfObj *obj);
static void EnemyScratchControlDamage(sfObj *obj);
static void EnemyScratchControlDown(sfObj *obj);
static void EnemyScratchControlExorcismDown(sfObj *obj);
static void EnemyScratchControlFinished(sfObj *obj);
static void EnemyScratchControlEvent(sfObj *obj);
static void EnemyScratchControlDead(sfObj *obj);
static void EnemyScratchMakeWall(sfObj *obj);
static void EnemyScratchDeleteWall(sfObj *obj);
static void EnemyScratchAnimeSet(sfObj *obj, EnemyScratchAnime anime);
static void EnemyScratchAnimeControl(sfObj *obj);
static void EnemyScratchControl(sfObj *obj);
static void EnemyScratchAttackEnd(sfObj *obj);
static void EnemyScratchSetExtentDamage(sfObj *obj);
static int EnemyScratchCheckPlayerFront(sfObj *obj);
static void EnemyScratchSetEventPlayerCheck(sfObj *obj);
static void EnemyScratchSetEventDamageCheck(sfObj *obj);
static void EnemyScratchCheckExorcismDamage(sfObj *obj);
static int EnemyScratchMayAttackPlayer(sfObj *obj);
static void EnemyScratchSetAttackInfo(sfObj *obj);
static int EnemyScratchCheckAttackInfo(sfObj *obj);
static void EnemyScratchDamageSoundCall(sfObj *obj, EnemyBattleDamage *bd);
static void EnemyScratchLeft(sfObj *obj);
static int damage_anime_set(sfObj *obj, EnemyBattleDamage *bd, float *dir, int down);
static void EnemyEDScratchAdditionalDamage(void *obj, int result);
static void EnemyEDScratchAdditionalDamageSA(void *obj, int result);
static void EnemyEDScratchAdditionalDamageDown(void *obj, int result);
static void EnemyEDScratchFinish(void *obj, int result);
static void EnemyEDScratchRevival(void *obj, int result);

static EnemyScratchMovePattern move_pattern_table[16] = {       /* what a SCRATCH does next, chosen at random (EnemyScratchAnimeControl) */
    EN_SCR_MOVE_FORWARD, EN_SCR_MOVE_FORWARD, EN_SCR_MOVE_FORWARD, EN_SCR_MOVE_FORWARD, EN_SCR_MOVE_BACKWARD,
    EN_SCR_MOVE_FORWARD_AND_BACKWARD, EN_SCR_MOVE_FORWARD_AND_BACKWARD, EN_SCR_MOVE_BACKWARD_AND_FORWARD, EN_SCR_MOVE_BACKWARD_AND_FORWARD,
    EN_SCR_MOVE_TRIPLE, EN_SCR_MOVE_SCRATCH, EN_SCR_MOVE_SCRATCH, EN_SCR_MOVE_SCRATCH2, EN_SCR_MOVE_SCRATCH2, EN_SCR_MOVE_SCRATCH2,
    EN_SCR_MOVE_SCRATCH2
};
static const float anime_speed[5] = { 0.7f, 0.8f, 1.0f, 1.2f, 1.5f };       /* by the game's level; only 1 to 3 exist */
static EnemyGhostFloatParameter scratch_float_parameter = {                 /* used only while the story plays: see EnemyScratchControlEvent */
    METER(0.8f), METER(0.8f), 60.0f, 60.0f, 300.0f, 2.0f, 2.0f, 0.1f, 0.95f
};
static const sgVec4 weapon_hit_pos = { 0.0f, -40.0f, 0.0f, 0.0f };          /* from the bone of the hand that strikes */
static const sgVec4 seize_pos = { 0.0f, 0.0f, 30.0f, 0.0f };                /* ... and of the one that seizes */
static const sgVec4 bd03_first_pos = { -1042.2f, 1600.0f, 725.0f, 0.0f };   /* where it stands after its scene in the story */

/* how it walks. rw: which foot stands still from which frame on (en_realwalk.c); fm: how far it goes in each frame; fs: when which foot is heard;
   the last number is its bone: 4 the right one, 7 the left */
static const EnemyRwMotion rw_wlk = { SCR_BONE_FOOT_R, SCR_BONE_FOOT_L, 1.2f,
    { { 8, EN_RW_RIGHT_FOOT }, { 27, EN_RW_LEFT_FOOT }, { 0x7fff, EN_RW_RIGHT_FOOT } } };
static const struct { int max_frame; EnemyFmMotionParameterType param_type; short param[35]; } fm_wlk = {
    35, ENEMY_FM_PARAM_Z_ONLY,
    { 1888, 1920, 1984, 2032, 2112, 2144, 2159, 2127, 1952, 1504, 2191, 2336, 2176, 2048, 2032, 2000, 1888, 1839, 1839, 1840, 2016, 1999, 2016,
      2016, 2016, 2016, 1824, 1792, 2255, 2208, 2112, 2016, 1968, 1935, 1856 }
};
static const EnemyFootStepsData fs_wlk = { 0, 4, { { 10, 1, 7 }, { 29, 1, 4 }, { 27, -1, 7 }, { 8, -1, 4 } } };
static const EnemyRwMotion rw_wlkr = { SCR_BONE_FOOT_R, SCR_BONE_FOOT_L, 1.2f,
    { { 8, EN_RW_RIGHT_FOOT }, { 24, EN_RW_LEFT_FOOT }, { 0x7fff, EN_RW_RIGHT_FOOT } } };
static const EnemyFootStepsData fs_wlkr = { 0, 4, { { 10, 1, 7 }, { 26, 1, 4 }, { 25, -1, 7 }, { 9, -1, 4 } } };
/* not used, and wrong: it would carry it to the other side */
static const EnemyRwMotion rw_wlkl = { SCR_BONE_FOOT_R, SCR_BONE_FOOT_L, 1.2f,
    { { 8, EN_RW_LEFT_FOOT }, { 24, EN_RW_RIGHT_FOOT }, { 0x7fff, EN_RW_LEFT_FOOT } } };
static const EnemyFootStepsData fs_wlkl = { 0, 4, { { 10, 1, 4 }, { 26, 1, 7 }, { 25, -1, 4 }, { 9, -1, 7 } } };
static const EnemyRwMotion rw_wlks = { SCR_BONE_FOOT_R, SCR_BONE_FOOT_L, 1.2f,
    { { 12, EN_RW_RIGHT_FOOT }, { 34, EN_RW_LEFT_FOOT }, { 0x7fff, EN_RW_RIGHT_FOOT } } };
static const EnemyFootStepsData fs_wlks = { 0, 4, { { 12, 1, 7 }, { 34, 1, 4 }, { 32, -1, 7 }, { 10, -1, 4 } } };

static const float hp_rate[5] = { 80.0f, 70.0f, 50.0f, 30.0f, 20.0f };      /* percent: below this he is weak (check_player_hp); by the game's level */

static void (*scratch_jump_table[19])(sfObj *) = {                          /* in the order of EnemyScratchStep */
    EnemyScratchControlInit, EnemyScratchControlWander, EnemyScratchControlPerform, EnemyScratchControlCaution, EnemyScratchControlChase,
    EnemyScratchControlWarp, EnemyScratchControlToWarp, EnemyScratchControlToWarp2, EnemyScratchControlAttack, EnemyScratchControlSeize,
    EnemyScratchControlBackAttack, EnemyScratchControlTurn, EnemyScratchControlInWall, EnemyScratchControlDamage, EnemyScratchControlDown,
    EnemyScratchControlExorcismDown, EnemyScratchControlFinished, EnemyScratchControlEvent, EnemyScratchControlDead
};

// XBOX 0x000bde20 PC 0x004b96b0
static int is_scratch(sfObj *obj)
{
    return EnemyObjKind(obj) == ENEMY_KIND_SCRATCH;
}

/* 80 cm; 30 cm for the NURSE in scene 1 of the hospital. Why is not known. */
// XBOX 0x000bde40 PC 0x004b96d0
static void set_center_height(sfObj *obj)
{
    float h = CENTER_HEIGHT;

    if (!is_scratch(obj) && EnemyNowStage() == GAME_STAGE_HOSPITAL) {
        switch (EnemyNowScene()) {
        case SCENE_HS01_ARRIVAL: h = METER(0.3f); break;
        }
    }
    EnemyObjSetCenterHeight(obj, h);
}

/* Where it can be hit while it stands: a box 60 cm wide and 2 m high (a NURSE's: 1.2 times that). */
// XBOX 0x000bde90 PC 0x004b9710
static void set_hit(sfObj *obj)
{
    sgOBB obb;
    sgAABB aabb;

    sgVectorClear(aabb.bmin);
    sgVectorClear(aabb.bmax);
    aabb.bmin[0] = aabb.bmin[2] = METER(-0.3f);
    aabb.bmax[0] = aabb.bmax[2] = METER(0.3f);
    aabb.bmin[1] = METER(-2.0f);
    aabb.bmax[1] = 0.0f;
    sgOBBFromAABB(&obb, &aabb);
    EnemyClPartSetObbFollowBone(obj, 0, -1, &obb, EN_CL_TTYPE_ENEMY_TARGET);
}

/* The same while it lies: 1.2 m wide (a NURSE's: 1.44 m), 30 cm up and down from its feet. */
// XBOX 0x000bdf20 PC 0x004b9790
static void set_hit_down(sfObj *obj)
{
    sgOBB obb;
    sgAABB aabb;

    sgVectorClear(aabb.bmin);
    sgVectorClear(aabb.bmax);
    aabb.bmin[0] = aabb.bmin[2] = METER(-0.6f);
    aabb.bmax[0] = aabb.bmax[2] = METER(0.6f);
    aabb.bmin[1] = METER(-0.3f);
    aabb.bmax[1] = METER(0.3f);
    sgOBBFromAABB(&obb, &aabb);
    EnemyClPartSetObbFollowBone(obj, 0, -1, &obb, EN_CL_TTYPE_ENEMY_TARGET);
}

/* Makes the ghost, unless it may not be here now, and chooses how it begins: as the game remembers it, or as the scene has placed it. */
// XBOX 0x000c0350 PC 0x004bbaf0
void EnemyScratchConstruct(sfObj *obj)
{
    EnemyScratchWork *ew;
    EnemyManageEntryType etype;
    int sf;                                             /* 1: no memory */
    sfObj *tobj;

    EnemyObjConstruct(obj, ENEMY_KIND_SCRATCH);
    tobj = EnemyControlSearchObjID(EnemyObjID(obj));
    if (tobj && EnemyObjCondition(tobj) != ENEMY_CONDITION_ERASE) {     /* it is here already */
        EnemyObjCommitSuicideDirect(obj);
        return;
    }

    EnemyGhostCommonCheckEnterStage(obj);
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL ||
        etype == ENEMY_MANAGE_ENTRY_TYPE_FLAG_WAIT || etype == ENEMY_MANAGE_ENTRY_TYPE_ANOTHER_SCENE) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }

    EnemyObjCharaConstruct(obj, 0, 0);
    EnemyObjSetParameterType(obj, EN_SCR_PARAM_SCRATCH);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyScratchWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_SCRATCH, EN_SCR_PARAM_SCRATCH),
                     EnemyParameterEndurance(ENEMY_KIND_SCRATCH, EN_SCR_PARAM_SCRATCH));
    EnemyObjSetCenterHeight(obj, CENTER_HEIGHT);
    EnemyObjSetTargetHeight(obj, METER(1.2f));
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_HEAVY, EN_CL_TYPE_NORMAL_H, METER(0.3f));
    EnemyClMovePartSetParent(obj, EnemyObjGetCharaBone(obj, SCR_BONE_BODY));
    set_hit(obj);
    sf = !EnemyAnimeConstruct(obj, EN_SCR_ANM_NT);
    ew->player_check = EnemySenseDataWorkGet();
    ew->rw_work = EnemyRwWorkAllocate(obj);
    ew->fm_work = EnemyFmWorkAllocate(obj);
    EnemyControlEntry(obj);
    sf |= !EnemyGhostCommonWorkConstruct(obj, -1);
    if (sf || !ew->player_check) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
        EnemyObjCommitSuicide(obj);
        return;
    }

    EnemyGhostCommonSetFloatParameter(obj, &scratch_float_parameter);
    ew->aai_obj = EnemyEffectSetActiveAfterimage(obj, 0.1f, 0.8f);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) {
        EnemyScratchDataExtract(obj);
        switch (EnemyObjCondition(obj)) {
        case ENEMY_CONDITION_DEAD:
            EnemyObjSetStep(obj, EN_SCR_STEP_FINISHED);
            break;
        case ENEMY_CONDITION_DYING:
            EnemyObjSetStep(obj, EN_SCR_STEP_DOWN);
            EnemyObjSetSubStep(obj, DOWN_REMEMBERED);
            break;
        default:                            /* it would be within 3 m of him: it is not seen yet, and appears behind him later (IN_WALL) */
            if (EnemyMeasureTargetDistSq(EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER), EnemyObjCharaPos(obj)) < 600.0f * 600.0f) {
                EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
                EnemyClSetType(obj, EN_CL_TYPE_THROUGH_ALL);
                EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
                EnemyObjSetStep(obj, EN_SCR_STEP_IN_WALL);
            }
            break;
        }
    } else if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_1) {      /* the first time in the building world */
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NOMOVE);
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyObjSetStep(obj, EN_SCR_STEP_EVENT);
        EnemyScratchMakeWall(obj);
    }

    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_ANOTHERSCENE) {            /* it has come after him from another scene */
        EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
        EnemyClSetType(obj, EN_CL_TYPE_THROUGH_ALL);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyObjSetStep(obj, EN_SCR_STEP_IN_WALL);
    }

    ew->down_count = 0;
    EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
    ew->move_timer_calc1 = 0.5f;
    ew->move_timer_calc2 = 0.0f;
    ew->anime_speed = anime_speed[EnemyActionLevelNow()];
    ew->anime_speed_add = 0.0f;
    EnemyObjFlagSet(obj, ENEMY_FLAG_BLOOD_ENABLE);
}

/* An invisible wall, 2.5 m wide and 2 m high, for as long as the story plays (EnemyScratchControlEvent). */
// XBOX 0x000bdfb0 PC 0x004b9810
static void EnemyScratchMakeWall(sfObj *obj)
{
    EnemyScratchWork *ew;
    EnemyScratchMapHit *pm;
    sgPolygon *poly;
    float *fp;

    ew = EnemyObjWork(obj);
    ew->maphit = pm = EnemyObjWorkAllocateDirectAlign16(obj, sizeof(EnemyScratchMapHit));
    poly = pm->poly = (sgPolygon *)pm->polywork;
    /* MATCH: each corner's address goes through `fp`; with `memset(poly->vertex[0].node, ...)` and so on 58 bytes differ */
    fp = poly->vertex[0].node; memset(fp, 0, sizeof(sgPolygonVertex));
    fp = poly->vertex[1].node; memset(fp, 0, sizeof(sgPolygonVertex));
    fp = poly->vertex[2].node; memset(fp, 0, sizeof(sgPolygonVertex));
    fp = poly->vertex[3].node; memset(fp, 0, sizeof(sgPolygonVertex));
    poly->vertex[0].data[3].next_offset = 4;
    poly->vertex[3].data[3].flags = 0;
    pm->polywork[0][0] = pm->polywork[3][0] = -800.0f;
    pm->polywork[1][0] = pm->polywork[2][0] = -1300.0f;
    pm->polywork[0][1] = pm->polywork[1][1] = 1200.0f;
    pm->polywork[2][1] = pm->polywork[3][1] = 1600.0f;
    pm->polywork[0][2] = pm->polywork[1][2] = pm->polywork[2][2] = pm->polywork[3][2] = 690.0f;
    pm->maphit_id = sfMaphitMovesEntry(poly, 1);
}

// XBOX 0x000be090 PC 0x004b98d0
static void EnemyScratchDeleteWall(sfObj *obj)
{
    EnemyScratchWork *ew = EnemyObjWork(obj);

    if (ew->maphit) {
        sfMaphitMovesRemove(ew->maphit->maphit_id);
        ew->maphit = 0;
    }
}

/* How much of it is seen: it fades out for half a second before it warps (warp_before) and in after that (warp_after). In the step WARP it vanishes
   for a moment within the animation NT2 instead. */
// XBOX 0x000be0c0 PC 0x004b9900
static void set_transparency(sfObj *obj)
{
    EnemyScratchWork *ew;
    int frame;
    float dt;
    float t;                                            /* 1: solid, 0: not seen */

    frame = EnemyAnimeNowFrame(obj);
    if ((EnemyObjStep(obj) == EN_SCR_STEP_WARP || EnemyObjStep(obj) == EN_SCR_STEP_IN_WALL) && EnemyObjAnimeNum(obj) == EN_SCR_ANM_NT2 &&
        frame > 10 && frame < 22) {                     /* not seen at all in frame 16. In IN_WALL it never has that animation */
        t = sgMathAbsF(itof(frame - 16)) * (1.0f / 6.0f);
    } else {
        t = 1.0f;
    }
    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    if (ew->warp_before > 0.0f) {
        ew->warp_before -= dt;
        if (ew->warp_before <= 0.0f) {
            ew->warp_before = 0.0f;
            t = 0.0f;
        } else {
            t *= ew->warp_before * 2.0f;
        }
    }
    ew->warp_after -= dt;
    if (ew->warp_after <= 0.0f) ew->warp_after = 0.0f;
    else t *= 1.0f - ew->warp_after * 2.0f;
    EnemyGhostCommonSetTransparency(obj, 1.0f - t);
}

// XBOX 0x000c5aa0 PC 0x004c1260
void EnemyScratchHandle(sfObj *obj)
{
    EnemyScratchWork *ew;

    EnemyObjCommonHandle(obj);
    EnemyScratchControl(obj);
    EnemyScratchAnimeControl(obj);
    EnemyAnimeProcess(obj);
    if (EnemySetLightingOffByFloor(obj)) EnemySetLightingOffBySphereHit(obj, 180.0f);
    if (EnemyObjStep(obj) != EN_SCR_STEP_EVENT) {
        if (EnemyObjMode(obj) == EN_SCR_MODE_FALL) EnemyClFreeFall(obj);
        else if (EnemyClStickFloor(obj)) EnemyClFreeFall(obj);
    }
    EnemyClExecMoveCenter(obj);
    EnemyGhostCommonHandle(obj);
    EnemySystemPutAway();
    ew = EnemyObjWork(obj);
    if (EnemyCheckConditionForDraw(obj)) {
        set_transparency(obj);
        EnemyGhostCommonDrawCharacter(obj);
        EnemyEffectActiveAfterimageUpdate(ew->aai_obj, EnemyGhostCommonGetTransparency(obj));
    } else {
        EnemyObjCharaErase(obj);
        EnemyEffectActiveAfterimageUpdate(ew->aai_obj, 1.0f);
    }
}

/* Draws nothing: EnemyGhostCommonDraw is for the threads to a wall, which a SCRATCH does not have. The ghost itself: EnemyScratchHandle. */
// XBOX 0x000be210 PC 0x004ad280
void EnemyScratchDraw(sfObj *obj)
{
    if (EnemyCheckConditionForDraw(obj)) EnemyGhostCommonDraw(obj);
}

// XBOX 0x000c0630 PC 0x004bbdc0
void EnemyScratchDestruct(sfObj *obj)
{
    EnemyScratchWork *ew;

    if (EnemyObjCondition(obj) == ENEMY_CONDITION_ANOTHERSCENE) {
        EnemyGhostCommonAnotherDestruct(obj);
        return;
    }
    EnemySystemPrepare();
    if (EnemyObjStep(obj) != EN_SCR_STEP_EVENT) {
        if (EnemyObjCondition(obj) != ENEMY_CONDITION_DEAD) EnemyObjSetStep(obj, EN_SCR_STEP_LEAVE);
        EnemyScratchDataPreserve(obj);
    }
    ew = EnemyObjWork(obj);
    EnemyDeleteObj(ew->aai_obj);
    EnemyGhostCommonWorkDestruct(obj);
    EnemySenseDataWorkFree(ew->player_check);
    EnemyScratchDeleteWall(obj);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

/* Remembers the ghost, for as long as the player is elsewhere or for a saved game: besides what all enemies keep, its health, when it gets up, and
   how it lies. If he leaves while the story plays it is not remembered (EnemyScratchDestruct): that begins again from the start the next time. */
// XBOX 0x000be230 PC 0x004b9a10
void EnemyScratchDataPreserve(sfObj *obj)
{
    EnemyScratchWork *ew;
    EnemyManageDataOne *pe;
    sfWork td;

    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_ANOTHERSCENE:
        EnemyGhostCommonAnotherDataPreserve(obj);
        break;
    case ENEMY_CONDITION_ERASE:
        break;
    default:
        if (EnemyManageDataAddress(EnemyObjID(obj))) break;
        ew = EnemyObjWork(obj);
        pe = EnemyManageDataEntry();
        EnemyManageDataPreserveCommon(obj, pe);
        pe->hp = EnemyBattleHP(obj);
        if (EnemyObjStep(obj) == EN_SCR_STEP_LEAVE) pe->condition = ENEMY_CONDITION_ANOTHERSCENE;
        td.f = EnemyGhostCommonDownTimer(obj);
        pe->work[0] = td;
        td.si = ew->falling_direction;
        pe->work[1] = td;
        break;
    }
}

/* What EnemyScratchDataPreserve kept. The memory is erased: from now on the object counts. */
// XBOX 0x000be2c0 PC 0x004b9aa0
void EnemyScratchDataExtract(sfObj *obj)
{
    EnemyScratchWork *ew;
    EnemyManageDataOne *pe;
    EnemyScratchAnime anime;
    float t;

    ew = EnemyObjWork(obj);
    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    t = pe->hp;
    EnemyBattleResetHP(obj, t);
    anime = pe->anime;
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) {
        EnemyAnimeSetForce(obj, anime);
        EnemyEffectActiveAfterimageAnimeSetForce(ew->aai_obj, anime);
        EnemyAnimeSetFrame(obj, -1);
        EnemyEffectActiveAfterimageAnimeSetFrame(ew->aai_obj, -1);
        EnemyAnimeProcess(obj);
    } else {
        t = pe->work[0].f;
        if (t > 0.0f) {                     /* it still lay on the floor */
            EnemyAnimeSetForce(obj, anime);
            EnemyEffectActiveAfterimageAnimeSetForce(ew->aai_obj, anime);
            EnemyAnimeSetFrame(obj, -1);
            EnemyEffectActiveAfterimageAnimeSetFrame(ew->aai_obj, -1);
            EnemyAnimeProcess(obj);
            EnemyGhostCommonSetDownTimer(obj, t);
            ew->falling_direction = pe->work[1].si;
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        }
    }
    EnemyManageDataEraseDirect(pe);
    EnemyObjSetStep(obj, EN_SCR_STEP_INIT);
}

/* One step of anime_speed, which changes at random around `target`: a SCRATCH's much, a NURSE's little. */
// XBOX 0x000be3b0 PC 0x004b9b90
static float change_anime_speed(sfObj *obj, float target)
{
    EnemyScratchWork *ew = EnemyObjWork(obj);

    if (is_scratch(obj)) return sgMathNoise1f(&ew->anime_speed, &ew->anime_speed_add, target, 1.0f, 1.0f, 0.2f, 0.5f);
    return sgMathNoise1f(&ew->anime_speed, &ew->anime_speed_add, target, 0.1f, 0.1f, 0.1f, 0.9f);
}

/* Starts an animation, for the afterimage too, with everything that belongs to it: speed, how it moves the body along, sounds of the feet. With
   EN_SCR_ANM_REVERSE added it would be played backwards; no caller does that. */
// XBOX 0x000be420 PC 0x004b9c00
static void EnemyScratchAnimeSet(sfObj *obj, EnemyScratchAnime anime)
{
    EnemyScratchWork *ew;
    EnemyRwMotion *pm;
    EnemyFmMotion *pmf;
    EnemyFootStepsData *pfs;
    int rv;                                             /* 1: backwards */
    int f;
    EnemyScratchAnime old_anime;
    float s;                                            /* the speed */

    ew = EnemyObjWork(obj);
    rv = 0;
    if (anime >= EN_SCR_ANM_REVERSE) {
        rv = 1;
        anime -= EN_SCR_ANM_REVERSE;
    }

    old_anime = EnemyObjAnimeNum(obj);
    switch (anime) {
    case EN_SCR_ANM_ROTU: case EN_SCR_ANM_ROTD:
        if (old_anime >= EN_SCR_ANM_DMH1 && old_anime <= EN_SCR_ANM_DMCB) {
            EnemyAnimeSet(obj, anime);
            EnemyEffectActiveAfterimageAnimeSet(ew->aai_obj, anime);
            break;
        }
        /* fall through */
    case EN_SCR_ANM_NT2:
    case EN_SCR_ANM_DMH1: case EN_SCR_ANM_DMH2: case EN_SCR_ANM_DMP1: case EN_SCR_ANM_DMP2: case EN_SCR_ANM_DMP3: case EN_SCR_ANM_DMS1:
    case EN_SCR_ANM_DMS2:
    case EN_SCR_ANM_XXP1: case EN_SCR_ANM_XXP2: case EN_SCR_ANM_XXP3: case EN_SCR_ANM_XXS1: case EN_SCR_ANM_XXS2: case EN_SCR_ANM_XXG1:
    case EN_SCR_ANM_XXG2: case EN_SCR_ANM_XXC1: case EN_SCR_ANM_XXC2: case EN_SCR_ANM_DMCB:
    case EN_SCR_ANM_ATT3B: case EN_SCR_ANM_ATT3C:
        if (anime == old_anime) rv = -1;                /* so that EnemyFmFrameReset is called below */
        EnemyAnimeSetForce(obj, anime);
        EnemyEffectActiveAfterimageAnimeSetForce(ew->aai_obj, anime);
        break;
    case EN_SCR_ANM_DMCA:
        if (old_anime != EN_SCR_ANM_DMCA) {
            EnemyAnimeSetInterWithTime(obj, EN_SCR_ANM_DMCA, 0.5f);
            EnemyEffectActiveAfterimageAnimeSetInter(ew->aai_obj, EN_SCR_ANM_DMCA, 0.5f);
        }
        break;
    case EN_SCR_ANM_ATT2B: case EN_SCR_ANM_ATT2C:
        EnemyAnimeSet(obj, anime);
        EnemyEffectActiveAfterimageAnimeSet(ew->aai_obj, anime);
        break;
    case EN_SCR_ANM_ATT1: case EN_SCR_ANM_ATT4:
        if (anime == old_anime) {
            EnemyObjSetAnimeNum(obj, ANIME_RESTART);
            EnemyEffectActiveAfterimageAnimeVoid(ew->aai_obj);
        }
        EnemyAnimeSetInterWithTime(obj, anime, 0.5f);
        EnemyEffectActiveAfterimageAnimeSetInter(ew->aai_obj, anime, 0.5f);
        break;
    case EN_SCR_ANM_ST2:
        if (old_anime == EN_SCR_ANM_ST2) {
            EnemyObjSetAnimeNum(obj, ANIME_RESTART);
            EnemyEffectActiveAfterimageAnimeVoid(ew->aai_obj);
            EnemyAnimeSetInterWithTime(obj, anime, 0.2f);
            EnemyEffectActiveAfterimageAnimeSetInter(ew->aai_obj, anime, 0.2f);
            return;
        }
        /* fall through */
    case EN_SCR_ANM_ST1:
        EnemyAnimeSetForce(obj, anime);
        EnemyEffectActiveAfterimageAnimeSetForce(ew->aai_obj, anime);
        return;
    case EN_SCR_ANM_NT:
        if (old_anime == EN_SCR_ANM_ST2) {
            EnemyAnimeSetForce(obj, anime);
            EnemyEffectActiveAfterimageAnimeSetForce(ew->aai_obj, anime);
            return;
        }
        /* fall through */
    default:
        if (anime != old_anime) {
            EnemyAnimeSetInterWithTime(obj, anime, 0.5f);
            EnemyEffectActiveAfterimageAnimeSetInter(ew->aai_obj, anime, 0.5f);
        }
        break;
    }

    s = anime_speed[EnemyActionLevelNow()];
    switch (anime) {
    case EN_SCR_ANM_WLKR: case EN_SCR_ANM_WLKL:
        if (!is_scratch(obj)) {
            s *= 0.5f;
            break;
        }
        /* fall through */
    case EN_SCR_ANM_WLK: case EN_SCR_ANM_WLKB: case EN_SCR_ANM_WLKS:
    case EN_SCR_ANM_ATT1: case EN_SCR_ANM_ATT2A: case EN_SCR_ANM_ATT2B: case EN_SCR_ANM_ATT2C: case EN_SCR_ANM_ATT3A: case EN_SCR_ANM_ATT3B:
    case EN_SCR_ANM_ATT3C: case EN_SCR_ANM_ATT4:
        s = change_anime_speed(obj, s);
        if (s < 0.5f) ew->anime_speed = s = 0.5f;
        else if (s > 2.0f) ew->anime_speed = s = 2.0f;
        break;
    case EN_SCR_ANM_DMH1: case EN_SCR_ANM_DMH2: case EN_SCR_ANM_DMP1: case EN_SCR_ANM_DMP2: case EN_SCR_ANM_DMP3: case EN_SCR_ANM_DMS1:
        ew->anime_speed = s;
        ew->anime_speed_add = 0.0f;
        s = sgMathRandFs() * 0.4f + 1.0f;
        break;
    case EN_SCR_ANM_NT2:
        if (EnemyObjStep(obj) == EN_SCR_STEP_WARP) {
            ew->anime_speed = s;
            ew->anime_speed_add = 0.0f;
            s = sgMathRandFs() * 0.5f + 1.0f;
            break;
        }
        /* fall through */
    default:
        ew->anime_speed = s;
        ew->anime_speed_add = 0.0f;
        s = 1.0f;
        break;
    }

    f = EnemyAnimeNowSpeed(obj) < 0.0f;
    if (rv > 0) s = -s;
    EnemyAnimeSetSpeed(obj, s);
    EnemyEffectActiveAfterimageAnimeSetSpeed(ew->aai_obj, s);
    if (anime != old_anime) {
        pm = 0;
        pmf = 0;
        pfs = 0;
        switch (anime) {                                /* the others do not move it along */
        case EN_SCR_ANM_WLK: case EN_SCR_ANM_ATT2A: case EN_SCR_ANM_ATT2B: case EN_SCR_ANM_ATT2C:
            pmf = (EnemyFmMotion *)&fm_wlk;
            pfs = (EnemyFootStepsData *)&fs_wlk;
            break;
        case EN_SCR_ANM_WLKB:
            pm = (EnemyRwMotion *)&rw_wlk;
            pfs = (EnemyFootStepsData *)&fs_wlk;
            break;
        case EN_SCR_ANM_WLKR:
            pm = (EnemyRwMotion *)&rw_wlkr;
            pfs = (EnemyFootStepsData *)&fs_wlkr;
            break;
        case EN_SCR_ANM_WLKL:
            pm = (EnemyRwMotion *)&rw_wlkr;             /* right: in both the same foot stands in the same frames */
            pfs = (EnemyFootStepsData *)&fs_wlkl;
            break;
        case EN_SCR_ANM_WLKS:
            pm = (EnemyRwMotion *)&rw_wlks;
            pfs = (EnemyFootStepsData *)&fs_wlks;
            break;
        }
        EnemyRwMotionSet(ew->rw_work, pm);
        EnemyFmMotionSet(ew->fm_work, pmf);
        EnemyFmFrameReset(ew->fm_work);
        EnemyAnimeSetFootStepsData(obj, pfs);
    } else if (f != rv) {
        EnemyFmFrameReset(ew->fm_work);
    }

    ew->move_timer = 0.0f;
    ew->move_pattern = EN_SCR_MOVE_FORWARD;
}

/* A random time around half a second, 0.25 to 2: how long the next move pattern lasts. */
// XBOX 0x000be8a0 PC 0x004ba070
static float calc_timer(EnemyScratchWork *ew)
{
    float t = sgMathNoise1f(&ew->move_timer_calc1, &ew->move_timer_calc2, 0.5f, 0.125f, 0.05f, 0.1f, 0.9f);

    t = sgMathClampF(t, 0.25f, 2.0f);
    ew->move_timer_calc1 = t;
    return t;
}

/* What makes a SCRATCH jerk: it plays its animation, and takes its steps with it, in odd ways, by EnemyObjMode.
   SKIP (CHASE): every now and then it jumps 0.5 to 4 seconds ahead in its walk.
   SCRATCH (PERFORM): forwards, backwards, or on one spot like a record that hangs, in the patterns of EnemyScratchMovePattern.
   A NURSE only goes forwards; just her speed changes. */
// XBOX 0x000be920 PC 0x004ba0d0
static void EnemyScratchAnimeControl(sfObj *obj)
{
    EnemyScratchWork *ew;
    float dt;
    float d;
    int sd;
    int fr;
    int ef;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    if (EnemyObjMode(obj) == EN_SCR_MODE_SKIP) {
        d = anime_speed[EnemyActionLevelNow()];         /* back to its normal speed */
        if (ew->anime_speed < d - dt) ew->anime_speed += dt;
        else if (ew->anime_speed > d + dt) ew->anime_speed -= dt;
        else ew->anime_speed = d;
        ew->move_timer -= dt;
        if (ew->move_timer <= 0.0f) {
            if (is_scratch(obj)) {
                d = calc_timer(ew) * 2.0f;
                EnemyAnimeSkip(obj, d);
                EnemyEffectActiveAfterimageAnimeSkip(ew->aai_obj, d);
            }
            ew->move_timer = calc_timer(ew);
        }
        ew->move_pattern = EN_SCR_MOVE_FORWARD;
    }

    if (ew->move_pattern == EN_SCR_MOVE_FORWARD && EnemyObjAnimeNum(obj) == EN_SCR_ANM_ATT2B &&
        (EnemyAnimeIsOverFrame(obj, 2) || EnemyAnimeIsOverFrame(obj, 19)) && EnemyObjMode(obj) == EN_SCR_MODE_SCRATCH && !is_scratch(obj)) {
        EnemySoundCallTX(obj, SE_NURSE_ATTACK);         /* twice in each round of it */
    }

    if (EnemyObjMode(obj) == EN_SCR_MODE_SCRATCH) {
        ew->move_timer -= dt;
        if (ew->move_timer <= 0.0f) {                   /* the next pattern, or the next part of one */
            switch (ew->move_pattern) {
            case EN_SCR_MOVE_FORWARD_AND_BACKWARD:
                ew->move_pattern = EN_SCR_MOVE_BACKWARD;
                break;
            case EN_SCR_MOVE_BACKWARD_AND_FORWARD:
                ew->move_pattern = EN_SCR_MOVE_FORWARD;
                break;
            case EN_SCR_MOVE_TRIPLE:
                ew->move_pattern = EN_SCR_MOVE_BACKWARD_AND_FORWARD;
                break;
            default:
                if (!is_scratch(obj)) ew->move_pattern = EN_SCR_MOVE_FORWARD;
                else ew->move_pattern = move_pattern_table[sgMathRandI() & 15];
                change_anime_speed(obj, anime_speed[EnemyActionLevelNow()]);
                ew->anime_speed = sgMathClampF(ew->anime_speed, 0.5f, 2.0f);
                break;
            }
            ew->move_timer = calc_timer(ew);
            switch (ew->move_pattern) {
            default:
                d = ew->anime_speed;
                break;
            case EN_SCR_MOVE_BACKWARD: case EN_SCR_MOVE_BACKWARD_AND_FORWARD:
                d = -ew->anime_speed;
                break;
            case EN_SCR_MOVE_SCRATCH:
                ew->scratch_start_frame = EnemyAnimeNowFrame(obj);
                ew->scratch_timer = 0.0f;
                ew->scratch_count = 0;
                d = ew->anime_speed;
                break;
            case EN_SCR_MOVE_SCRATCH2:
                ew->scratch_start_frame = EnemyAnimeNowFrame(obj);
                ew->scratch_timer = 0.0f;
                ew->scratch_count = 0;
                d = -ew->anime_speed;
                break;
            }
            EnemyAnimeSetSpeed(obj, d);
            EnemyEffectActiveAfterimageAnimeSetSpeed(ew->aai_obj, d);
            if (ew->move_pattern >= EN_SCR_MOVE_FORWARD_AND_BACKWARD) ew->move_timer *= 0.5f;
            if (is_scratch(obj)) {
                d = ew->move_timer * 2.0f;              /* always above 0, so MOVE4 to MOVE6 are never chosen here */
                if (d > 1.2f) sd = SE_SCR_MOVE1;
                else if (d > 0.8f) sd = SE_SCR_MOVE2;
                else if (d > 0.0f) sd = SE_SCR_MOVE3;
                else if (d > -0.8f) sd = SE_SCR_MOVE4;
                else if (d > -1.2f) sd = SE_SCR_MOVE5;
                else sd = SE_SCR_MOVE6;
                switch (ew->move_pattern) {
                case EN_SCR_MOVE_SCRATCH: sd = SE_SCR_SCRATCH; break;
                case EN_SCR_MOVE_SCRATCH2: sd = SE_SCR_SCRATCH2; break;
                }
                EnemySoundCallTX(obj, sd);
            }
        } else if (ew->move_pattern == EN_SCR_MOVE_SCRATCH || ew->move_pattern == EN_SCR_MOVE_SCRATCH2) {
            /* in each frame it jumps to and fro between two moments, two frames apart; after ten times it plays on for
               0.3 seconds, then jumps to the animation's beginning, every 0.3 seconds */
            ew->scratch_timer -= dt;
            if (ew->scratch_timer <= 0.0f) {
                fr = ew->scratch_start_frame;
                ef = EnemyAnimeEndFrame(obj);
                if (ew->scratch_count & 1) {
                    fr += 2;
                    if (fr >= ef) fr -= ef;
                }
                ew->scratch_count++;
                ew->scratch_timer = 0.0f;
                EnemyAnimeSetFrame(obj, fr);
                EnemyEffectActiveAfterimageAnimeSetFrame(ew->aai_obj, fr);
                EnemyFmFrameReset(ew->fm_work);
                if (ew->move_pattern == EN_SCR_MOVE_SCRATCH) {
                    if (ew->scratch_count >= 10) {
                        ew->scratch_timer = 0.3f;
                        ew->scratch_start_frame = ef;
                        EnemySoundCallTX(obj, SE_SCR_MOVE4);
                    } else {
                        EnemySoundCallTX(obj, SE_SCR_SCRATCH);
                    }
                } else {
                    if (ew->scratch_count >= 10) {
                        ew->scratch_timer = 0.3f;
                        ew->scratch_start_frame = ef;
                        EnemySoundCallTX(obj, SE_SCR_MOVE3);
                    } else {
                        EnemySoundCallTX(obj, SE_SCR_SCRATCH2);
                    }
                }
            }
        }
    }
}

/* Its endurance comes back; when that is full, the health of a SCRATCH too, a quarter as fast. Nothing while it is hurt, lies or gets up. */
// XBOX 0x000bed90 PC 0x004ba4f0
static void EnemyScratchRecover(sfObj *obj)
{
    float heal;
    float dt;

    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_RISE: case ENEMY_CONDITION_DEAD: case ENEMY_CONDITION_DYING: case ENEMY_CONDITION_DAMAGE:
        break;
    default:
        EnemyObjWork(obj);
        dt = EnemySecondPerFrame();
        heal = EnemyParameterAutoRecover(ENEMY_KIND_SCRATCH, EnemyObjParameterType(obj)) * dt;
        if (EnemyBattleIsEnduranceFull(obj)) {
            if (is_scratch(obj)) EnemyBattleAddHP(obj, heal * 0.25f);
        } else {
            EnemyBattleAddEndurance(obj, heal);
        }
        break;
    }
}

// XBOX 0x000bee20 PC 0x004ba580
static void EnemyScratchGetWeaponPos(sfObj *obj, float *pos)
{
    sgVec4 vec;
    sgVec4 rot;

    EnemyObjGetCharaBonePosAndRot(obj, SCR_BONE_WEAPON, pos, rot);
    sgQuatMulVector(vec, rot, (float *)weapon_hit_pos);
    sgVector3Add(pos, pos, vec);
}

/* Returns 1 if this is a NURSE and the player is weak: then she stops hitting once she has hit him (PERFORM), and from CAUTION goes over to ATTACK
   (one hit) instead of PERFORM half of the time. */
// XBOX 0x000bee60 PC 0x004ba5d0
static int check_player_hp(sfObj *obj)
{
    if (!is_scratch(obj) && EnemyGetPlayerHPRate(ENEMY_PLAYER_TYPE_PLAYER) < hp_rate[EnemyActionLevelNow()]) return 1;
    return 0;
}

/* It has fallen out of the scene and is not on the screen: back to the player. */
// XBOX 0x000beea0 PC 0x004ba610
static void check_abyss(sfObj *obj)
{
    if (EnemyObjStep(obj) != EN_SCR_STEP_WARP && EnemyObjCharaCenterPos(obj)[1] > EnemyGetAbyssHeightInScene() && EnemyCheckCharaClip(obj) &&
        EnemyObjCondition(obj) != ENEMY_CONDITION_DAMAGE && EnemyObjCondition(obj) != ENEMY_CONDITION_DYING) {
        EnemyObjSetStep(obj, EN_SCR_STEP_WARP);
    }
}

/* MATCH: a small function of ours, as in en_twins.c. The push fades by the eighth power of EnemyReverseDT(). With `rdt *= rdt` three times, as the PC
   source and en_twins.c have it, the factor gets another place on the stack than in the Xbox program; nine other
   forms were tried. That it was this function is not certain: `t2 = t * t, t4 = t2 * t2` and t4 * t4 gives the same bytes. */
static __inline float square(float f) { return f * f; }

// XBOX 0x000c4570 PC 0x004bfcb0
static void EnemyScratchControl(sfObj *obj)
{
    EnemyScratchWork *ew;
    int step;

    ew = EnemyObjWork(obj);
    if (EnemyObjCondition(obj) != ENEMY_CONDITION_DEAD) {               /* the part that bumps into walls and others grows back, 30 cm a second */
        float dt = EnemySecondPerFrame();
        float r = EnemyClMovePartSize(obj);
        if (r < METER(0.3f)) {
            r = sgMathMinF(r + METER(0.3f) * dt, METER(0.3f));
            EnemyClMovePartChangeSize(obj, r);
        }
    }
    EnemyScratchSetEventDamageCheck(obj);
    EnemyScratchCheckExorcismDamage(obj);
    step = EnemyObjStep(obj);
    scratch_jump_table[step](obj);
    if (EnemyNowStage() == GAME_STAGE_BUILDING && EnemyNowScene() == SCENE_BD03_SCRATCH && step != EN_SCR_STEP_EVENT &&
        !EVENT_FLAG_CHECK(EVENT_SCR_MAY_STAY)) {
        ew->stay_time += EnemySecondPerFrame();
    }
    if (EnemyObjCollisionData(obj)) {
        float dt;
        float rdt;
        sgVec4 vec;
        check_abyss(obj);
        EnemyRwMove(obj, ew->rw_work);
        EnemyFmMove(obj, ew->fm_work);
        EnemyScratchSetExtentDamage(obj);
        EnemyScratchRecover(obj);
        dt = EnemySecondPerFrame();
        rdt = square(square(square(EnemyReverseDT())));         /* the push of the hits, which fades quickly */
        sgVector3Scale(vec, ew->hitback, 15.0f * dt);
        EnemyClAddMove(obj, vec);
        sgVector3Scale(ew->hitback, ew->hitback, rdt);
        if (ew->hitback[1] > 1.0f) EnemyClLanding(obj, CENTER_HEIGHT);
    }
}

/* Goes on at once. The float modes that the steps set have no effect, except while the story plays: only EnemyScratchControlEvent calls
   EnemyGhostCommonHeightControl. */
// XBOX 0x000bef00 PC 0x004ba670
static void EnemyScratchControlInit(sfObj *obj)
{
    float *pos = EnemyObjCharaCenterPos(obj);

    if (EnemyClCheckInWall(pos)) {
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY_IW);
        EnemyGhostCommonSetHeightTarget(obj, pos[1]);
        EnemyObjSetStep(obj, EN_SCR_STEP_IN_WALL);
    } else {
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyObjSetStep(obj, EN_SCR_STEP_WANDER);
    }
}

/* Walks from one point of the room to the next, for some seconds each, and now and then stands about. This is the only step in which it looks out for
   the player (EnemyScratchSetEventPlayerCheck). A SCRATCH often warps behind him instead of turning round. */
// XBOX 0x000c06e0 PC 0x004bbe70
static void EnemyScratchControlWander(sfObj *obj)
{
    EnemyScratchWork *ew;
    float *pos;
    float *target;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    float r;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    target = EnemyGhostCommonTargetPos(obj);

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyScratchAttackEnd(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyScratchAnimeSet(obj, EN_SCR_ANM_WLK);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        /* fall through */
    case WANDER_PICK:                                   /* where to? */
        EnemyGetRandomPointInPassage(target, METER(0.3f));
        target[1] = pos[1];
        EnemyGhostCommonResetPath(obj);
        EnemyGhostCommonSearchPathDirect(obj, tpos, target, pos, METER(0.3f), METER(1.5f));
        sgVector3Sub(vec, tpos, pos);
        vec[1] = 0.0f;
        if (EnemyCalcDirDiff(vec, rot) <= 0.0f) {       /* it would have to turn round */
            if (sgMathRandF() < 0.3f && EnemyObjSubStep(obj) && is_scratch(obj)) {
                EnemyObjSetStep(obj, EN_SCR_STEP_TO_WARP);
                break;
            }
            if (sgMathRandF() < 0.01f) {
                /* BUG (original): it was to stand still for once, but WANDER_WALK is set below. So it does not walk but turns on the spot, until it
                   notices the player, warps, is hit, or gets to WANDER_STAND */
                EnemyScratchAnimeSet(obj, EN_SCR_ANM_NT2);
                EnemyObjSetSubStep(obj, WANDER_STAND_ONCE);
            } else if (sgMathRandF() < 0.01f) {
                EnemyScratchAnimeSet(obj, EN_SCR_ANM_NT3);
                ew->timer = (sgMathRandF() + 1.0f) * 2.0f;
                EnemyObjSetSubStep(obj, WANDER_STAND);
                break;
            }
        }
        ew->timer = sgMathRandF() * 5.0f + 3.0f;
        EnemyObjSetSubStep(obj, WANDER_WALK);
        /* fall through */
    case WANDER_WALK:                                   /* walks there */
        switch (EnemyGhostCommonSearchPath(obj, tpos, target, pos, METER(0.3f), METER(1.5f))) {
        case GHOST_PATH_WALL_NEAR: case GHOST_PATH_WALL_FAR:       /* a wall divides the scene: only for a SCRATCH, in the building's scene 3 */
            if (sgMathRandF() < 0.5f && is_scratch(obj)) {
                EnemyObjSetStep(obj, EN_SCR_STEP_TO_WARP);
            } else {
                EnemyScratchAnimeSet(obj, EN_SCR_ANM_NT3);
                ew->timer = (sgMathRandF() + 1.0f) * 2.0f;
                EnemyObjSetSubStep(obj, WANDER_STAND_ONCE);
            }
            return;
        }
        ew->timer -= dt;
        if (ew->timer <= 0.0f || EnemyMeasureTargetDistXZSq(target, pos) < 300.0f * 300.0f) {
            if (!EnemyCheckPlayerInSamePartition(ENEMY_PLAYER_TYPE_PLAYER, pos)) {      /* likewise */
                EnemyObjSetStep(obj, EN_SCR_STEP_TO_WARP);
                return;
            }
            EnemyObjPrevSubStep(obj);
        }
        r = RAD(90.0f) * dt * (1.0f - 0.5f * ew->slowly);
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, r);
        EnemyObjSetCharaRot(obj, rot);
        break;
    case WANDER_STAND_ONCE:                             /* stands at that wall */
        /* BUG (original): it only gets here with NT3, which repeats and so never ends (NT2 would). It stands there and takes no notice of the player
           until he hits it or something holy strikes it down. The rest of this case is never reached */
        if (!EnemyAnimeIsEnd(obj)) return;
        r = sgMathAngleRegulateF(EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER) - EnemyQuatToAngle(rot));
        if (sgMathAbsF(r) > RAD(165.0f) && EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(2.0f)) {
            EnemyObjSetStep(obj, EN_SCR_STEP_BACK_ATTACK);
        } else if (sgMathRandF() < 0.5f) {
            if (sgMathRandF() < 0.25f) {
                EnemyObjSetStep(obj, EN_SCR_STEP_TO_WARP);
            } else {
                EnemyAnimeSetFrame(obj, 0);
                EnemyEffectActiveAfterimageAnimeSetFrame(ew->aai_obj, 0);
            }
        } else if (sgMathRandF() < 0.1f) {
            EnemyScratchAnimeSet(obj, EN_SCR_ANM_NT3);
            ew->timer = (sgMathRandF() + 1.0f) * 2.0f;
            EnemyObjSetSubStep(obj, WANDER_STAND);
        } else {
            EnemyObjSetSubStep(obj, ENEMY_SUB_STEP_BEGIN);
        }
        break;
    case WANDER_STAND:                                  /* stands for 2 to 4 seconds */
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyScratchAnimeSet(obj, EN_SCR_ANM_WLK);
            EnemyObjSetSubStep(obj, WANDER_PICK);
        }
        break;
    }

    EnemyScratchSetEventPlayerCheck(obj);
    if (ew->stay_time >= STAY_TIME_LIMIT) EnemyObjSetStep(obj, EN_SCR_STEP_TO_WARP);
}

/* Hit after hit, a SCRATCH's forwards and backwards (EN_SCR_MODE_SCRATCH). After three seconds at most, each time, it decides whether to go on. If
   the player before it holds his weapon at it, it stops jerking and goes on steadily. It can hurt only while the animation runs forwards, and once a
   second at most. */
// XBOX 0x000c0ff0 PC 0x004bc7a0
static void EnemyScratchControlPerform(sfObj *obj)
{
    EnemyScratchWork *ew;
    sgVec4 wpos;
    sgVec4 rot;
    float dt;
    float r;
    float d;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    EnemyObjGetCharaRot(obj, rot);
    d = EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER);
    r = EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER);
    r = sgMathAbsF(sgMathAngleRegulateF(r - EnemyQuatToAngle(rot)));

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyScratchAttackEnd(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyScratchAnimeSet(obj, EN_SCR_ANM_ATT2A);
        EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
        ew->attack_success = 0;
        EnemyObjNextSubStep(obj);
        break;
    case PERFORM_BEGIN:                                 /* begins */
        if (EnemyAnimeIsEnd(obj)) {
            EnemyScratchAnimeSet(obj, EN_SCR_ANM_ATT2B);
            EnemyObjSetMode(obj, EN_SCR_MODE_SCRATCH);
            ew->timer = sgMathRandF() * 3.0f;
            ew->attack_wait = 0.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case PERFORM_GO_ON:
        if (r > RAD(165.0f) && d < METER(2.0f)) {
            EnemyObjSetStep(obj, EN_SCR_STEP_BACK_ATTACK);
            break;
        }
        if (ew->stay_time >= STAY_TIME_LIMIT) {
            EnemyScratchAnimeSet(obj, EN_SCR_ANM_ATT2C);
            EnemyObjSetSubStep(obj, PERFORM_TO_CAUTION);
            break;
        }
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {                        /* go on? */
            if (!EnemyCheckPlayerArrival(ENEMY_PLAYER_TYPE_PLAYER, EnemyObjCharaCenterPos(obj), METER(-0.2f))) {
                EnemyObjSetStep(obj, EN_SCR_STEP_CHASE);
                return;
            }
            if (EnemyIsPlayerFighting(ENEMY_PLAYER_TYPE_PLAYER, obj) == EN_FIGHT_THIS) {
                if (EnemyScratchCheckPlayerFront(obj)) {
                    d = sgMathAbsF(EnemyAnimeNowSpeed(obj));
                    EnemyAnimeSetSpeed(obj, d);
                    EnemyEffectActiveAfterimageAnimeSetSpeed(ew->aai_obj, d);
                    EnemyObjSetSubStep(obj, PERFORM_STEADY);
                } else {
                    EnemyScratchAnimeSet(obj, EN_SCR_ANM_ATT2C);
                    EnemyObjSetSubStep(obj, PERFORM_TO_CAUTION);
                }
                EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
                break;
            }
            if (r > RAD(135.0f)) {                      /* he is behind it */
                EnemyScratchAnimeSet(obj, EN_SCR_ANM_ATT2C);
                EnemyObjSetSubStep(obj, PERFORM_TO_CAUTION);
                break;
            }
            /* the second half is never true: see EnemyScratchMayAttackPlayer */
            if ((check_player_hp(obj) && ew->attack_success) || (!is_scratch(obj) && EnemyScratchCheckAttackInfo(obj))) {
                EnemyScratchAnimeSet(obj, EN_SCR_ANM_ATT2C);
                EnemyObjSetSubStep(obj, PERFORM_TO_CAUTION);
                break;
            }
            if (!is_scratch(obj)) {
                sgVec4 p1;
                sgVec4 p2;
                EnemyObjGetCharaPos(obj, p1);
                sgVectorCopy(p2, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER));
                if (EnemyClCheckHitOnlyWall(0, p1, p2)) {
                    EnemyScratchAnimeSet(obj, EN_SCR_ANM_ATT2C);
                    EnemyObjSetSubStep(obj, PERFORM_TO_CHASE);
                    break;
                }
            } else if (sgMathRandF() < 0.2f) {          /* a SCRATCH stops in the middle of it, for up to 3 seconds */
                EnemyAnimeStop(obj);
                EnemyEffectActiveAfterimageAnimeStop(ew->aai_obj);
                EnemyObjSetMode(obj, EN_SCR_MODE_STOP);
                EnemyObjSetSubStep(obj, PERFORM_STOPPED);
                ew->anime_speed = sgMathRandFs() * 0.5f + 1.0f;
                ew->anime_speed_add = 0.0f;
                ew->timer = sgMathRandF() * 2.5f + 0.5f;
                break;
            }
            if (d > METER(6.0f)) {
                EnemyScratchAnimeSet(obj, EN_SCR_ANM_ATT2C);
                EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
                EnemyObjSetSubStep(obj, PERFORM_TO_CHASE);
                break;
            }
            ew->timer = sgMathRandF() * 2.0f;
        }
        break;
    case PERFORM_STOPPED:                               /* until he bumps into it, gets to its side, or the time is over */
        if (EnemyClCheckLastCollidePlayer(obj)) {
            d = sgMathAbsF(EnemyAnimeNowSpeed(obj));
            EnemyAnimeSetSpeed(obj, d);
            EnemyEffectActiveAfterimageAnimeSetSpeed(ew->aai_obj, d);
            EnemyAnimeStart(obj);
            EnemyEffectActiveAfterimageAnimeRestart(ew->aai_obj);
            EnemyObjSetSubStep(obj, PERFORM_STEADY);
        } else if (r > RAD(90.0f) || (ew->timer -= dt) <= 0.0f) {
            EnemyAnimeStart(obj);
            EnemyEffectActiveAfterimageAnimeRestart(ew->aai_obj);
            EnemyObjSetMode(obj, EN_SCR_MODE_SCRATCH);
            ew->timer = sgMathRandF() * 2.5f + 0.5f;
            EnemyObjSetSubStep(obj, PERFORM_GO_ON);
        }
        return;
    case PERFORM_STEADY:
        if (!EnemyIsPlayerFighting(ENEMY_PLAYER_TYPE_PLAYER, obj) || r > RAD(90.0f)) {
            EnemyObjSetMode(obj, EN_SCR_MODE_SCRATCH);
            EnemyObjSetSubStep(obj, PERFORM_GO_ON);
        } else if (d > METER(5.0f)) {
            EnemyScratchAnimeSet(obj, EN_SCR_ANM_ATT2C);
            EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
            EnemyObjSetSubStep(obj, PERFORM_TO_CHASE);
        }
        break;
    case PERFORM_TO_CHASE:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_SCR_STEP_CHASE);
        break;
    case PERFORM_TO_CAUTION:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_SCR_STEP_CAUTION);
        break;
    }

    /* turns to him, faster along a wall */
    d = RAD(30.0f) * dt;
    if (EnemyClCheckLastCollideMap(obj)) d *= 6.0f;
    d *= 1.0f - 0.5f * ew->slowly;
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, EnemyObjCharaCenterPos(obj), d);

    /* what hurts: a ball around its weapon */
    ew->attack_wait -= dt;
    if (EnemyObjAnimeNum(obj) == EN_SCR_ANM_ATT2B && !EnemyAnimeIsStop(obj) && EnemyAnimeNowSpeed(obj) > 0.0f && ew->attack_wait <= 0.0f) {
        if (EnemyBattleAttackStart(obj, 0, BAK_SCR_ATT2, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE)) {
            ew->on_attack = 1;
            EnemyScratchGetWeaponPos(obj, wpos);
            EnemyBattleAttackChangePos(obj, 0, wpos, METER(0.5f));
            if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                ew->attack_success++;
                EnemyScratchAttackEnd(obj);
                ew->attack_wait = 1.0f;
            } else if (EnemyIsPlayerInDamage(ENEMY_PLAYER_TYPE_PLAYER)) {
                EnemyScratchAttackEnd(obj);
                ew->attack_wait = 1.0f;
            }
        }
    } else {
        EnemyScratchAttackEnd(obj);
    }
}

/* Goes round the player, and in the last fifth of each round of the walking animation decides where to go on: sideways between 1.5 and 4 m from him,
   or if he is more than 60 degrees to its side; forwards beyond 4 m, backwards if it is too near; CHASE beyond 6 m. When that changes it may attack,
   the more likely the nearer he is; or so it was meant (see the BUG below). */
// XBOX 0x000c4710 PC 0x004bfe50
static void EnemyScratchControlCaution(sfObj *obj)
{
    EnemyScratchWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    sgVec4 trot;
    float dt;
    float r;
    float ra;
    float d;
    float d2;
    int f;                                              /* 1: time to decide */
    EnemyScratchAnime new_anime;
    EnemyScratchAnime old_anime;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    d = EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER);
    r = EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER);
    r = sgMathAngleRegulateF(r - EnemyQuatToAngle(rot));
    ra = sgMathAbsF(r);
    f = 0;

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyScratchAttackEnd(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
        f = 1;
        EnemyObjNextSubStep(obj);
        break;
    case CAUTION_TURN:                                  /* turns to him */
        if (EnemyAnimeFrameRatio(obj) > 0.8f) f = 1;
        d2 = RAD(120.0f) * dt * (1.0f - 0.5f * ew->slowly);
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, d2);
        EnemyObjSetCharaRot(obj, rot);
        break;
    case CAUTION_SIDEWAYS:                              /* walks sideways: turns half as far again, past him */
        if (EnemyAnimeFrameRatio(obj) > 0.8f) f = 1;
        sgVector3Sub(vec, ppos, pos);
        sgQuatFromAxisAngle(trot, sg_vector_unit_y, r * 0.5f);
        sgQuatMulVector(vec, trot, vec);
        sgVector3Add(tpos, pos, vec);
        d2 = RAD(120.0f) * dt * (1.0f - 0.5f * ew->slowly);
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, d2);
        EnemyObjSetCharaRot(obj, rot);
        break;
    }

    if (ra > RAD(165.0f) && d < METER(2.0f)) {
        EnemyObjSetStep(obj, EN_SCR_STEP_BACK_ATTACK);
        return;
    }

    if (f) {
        if (ra < RAD(5.0f) && d < METER(1.5f) && is_scratch(obj) && EnemyScratchMayAttackPlayer(obj)) {
            EnemyObjSetStep(obj, EN_SCR_STEP_SEIZE);
            return;
        }
        if (d > METER(1.5f) && d < METER(4.0f)) {
            if (r < 0.0f) new_anime = EN_SCR_ANM_WLKL;
            else new_anime = EN_SCR_ANM_WLKR;
        } else if (r > RAD(60.0f)) {
            new_anime = EN_SCR_ANM_WLKR;
        } else if (r < RAD(-60.0f)) {
            new_anime = EN_SCR_ANM_WLKL;
        } else if (d > METER(6.0f)) {
            EnemyObjSetStep(obj, EN_SCR_STEP_CHASE);
            return;
        } else if (d > METER(4.0f)) {
            new_anime = EN_SCR_ANM_WLK;
        } else {
            new_anime = EN_SCR_ANM_WLKB;
        }
        if (new_anime == EN_SCR_ANM_WLKR || new_anime == EN_SCR_ANM_WLKL) {     /* is there room? */
            EnemyQuatToVectorZ(vec, rot);
            /* BUG (original): d held the distance, and the tests against sgMathRandF() * METER(4.0f) below still take it for that. So if it goes
               sideways, or wanted to but had no room, it is as if he stood right before it: as soon as it changes sides it attacks (PERFORM or
               ATTACK) if he can be attacked, however far away he is, and it practically never seizes him from there */
            if (new_anime == EN_SCR_ANM_WLKR) d = RAD(60.0f);
            else d = RAD(-60.0f);
            sgQuatFromAxisAngle(trot, sg_vector_unit_y, d);
            sgQuatMulVector(vec, trot, vec);
            sgVector3Scale(vec, vec, METER(1.2f));
            sgVector3Add(tpos, pos, vec);
            if (EnemyClCheckHitOnlyWall(0, pos, tpos)) {                            /* no: on the other side? */
                sgQuatFromAxisAngle(trot, sg_vector_unit_y, d * -2.0f);
                sgQuatMulVector(vec, trot, vec);
                sgVector3Add(tpos, pos, vec);
                if (EnemyClCheckHitOnlyWall(0, pos, tpos)) {
                    if (!EnemyCheckPlayerArrival(ENEMY_PLAYER_TYPE_PLAYER, pos, METER(-0.2f))) {
                        EnemyObjSetStep(obj, EN_SCR_STEP_CHASE);
                        return;
                    }
                    new_anime = EN_SCR_ANM_WLK;
                } else if (new_anime == EN_SCR_ANM_WLKR) {
                    new_anime = EN_SCR_ANM_WLKL;
                } else {
                    new_anime = EN_SCR_ANM_WLKR;
                }
            }
        }
        if ((new_anime == EN_SCR_ANM_WLKL || new_anime == EN_SCR_ANM_WLKR) && EnemyClCheckLastCollideChara(obj)) new_anime = EN_SCR_ANM_WLK;
        old_anime = EnemyObjAnimeNum(obj);
        if (old_anime != new_anime) {
            switch (new_anime) {
            case EN_SCR_ANM_WLKR: case EN_SCR_ANM_WLKL:
                if ((old_anime == EN_SCR_ANM_WLKR || old_anime == EN_SCR_ANM_WLKL) && EnemyScratchMayAttackPlayer(obj)) {
                    if (d < sgMathRandF() * METER(4.0f)) {
                        if (check_player_hp(obj) && sgMathRandF() < 0.5f) EnemyObjSetStep(obj, EN_SCR_STEP_ATTACK);
                        else EnemyObjSetStep(obj, EN_SCR_STEP_PERFORM);
                        return;
                    }
                    if (d < sgMathRandF() * METER(4.0f) && is_scratch(obj)) {
                        EnemyObjSetStep(obj, EN_SCR_STEP_SEIZE);
                        return;
                    }
                }
                EnemyObjSetSubStep(obj, CAUTION_SIDEWAYS);
                break;
            default:
                if (d < sgMathRandF() * METER(4.0f) && EnemyIsPlayerFighting(ENEMY_PLAYER_TYPE_PLAYER, obj) != EN_FIGHT_THIS &&
                    EnemyScratchMayAttackPlayer(obj)) {
                    if (check_player_hp(obj) && sgMathRandF() < 0.5f) EnemyObjSetStep(obj, EN_SCR_STEP_ATTACK);
                    else EnemyObjSetStep(obj, EN_SCR_STEP_PERFORM);
                    return;
                }
                EnemyObjSetSubStep(obj, CAUTION_TURN);
                break;
            }
            EnemyScratchAnimeSet(obj, new_anime);
        }
    }

    if (ew->stay_time >= STAY_TIME_LIMIT) EnemyObjSetStep(obj, EN_SCR_STEP_TO_WARP);
}

/* Walks after the player, a SCRATCH with jumps in time (EN_SCR_MODE_SKIP), and attacks him within 2.5 m: a SCRATCH behind his back seizes him. If
   there is no way to him, it goes over to CAUTION when he is near; else a SCRATCH warps, while a NURSE walks on straight ahead. */
// XBOX 0x000c4c90 PC 0x004c0430
static void EnemyScratchControlChase(sfObj *obj)
{
    EnemyScratchWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 rot;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyScratchAttackEnd(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyGhostCommonResetPath(obj);
        EnemyScratchAnimeSet(obj, EN_SCR_ANM_WLK);
        EnemyObjSetMode(obj, EN_SCR_MODE_SKIP);
        ew->move_timer = 0.5f;
        EnemyObjNextSubStep(obj);
        break;
    case CHASE_WALK:
        d = EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER);
        ppos = EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER);
        if (!EnemyCheckPlayerInSamePartition(ENEMY_PLAYER_TYPE_PLAYER, pos) && is_scratch(obj)) {
            EnemyObjSetStep(obj, EN_SCR_STEP_TO_WARP);
            return;
        }
        if (EnemyGhostCommonSearchPathDirect(obj, tpos, ppos, pos, METER(0.3f), METER(1.5f))) {      /* there is no way */
            if (d < METER(6.0f)) EnemyObjSetStep(obj, EN_SCR_STEP_CAUTION);
            else if (is_scratch(obj)) EnemyObjSetStep(obj, EN_SCR_STEP_TO_WARP);
            return;
        }
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, RAD(90.0f) * dt * (1.0f - 0.5f * ew->slowly));
        EnemyObjSetCharaRot(obj, rot);
        if (d < METER(2.5f) && EnemyAnimeFrameRatio(obj) > 0.8f &&
            EnemyCheckPlayerArrival(ENEMY_PLAYER_TYPE_PLAYER, EnemyObjCharaCenterPos(obj), METER(-0.2f))) {
            sgVec4 dir;
            EnemyQuatToVectorZ(dir, rot);
            d = EnemyGetPlayerDirDiff2XZ(ENEMY_PLAYER_TYPE_PLAYER, dir);
            if (EnemyScratchMayAttackPlayer(obj) && d >= COS45 && is_scratch(obj)) {      /* he turns his back */
                EnemyObjSetStep(obj, EN_SCR_STEP_SEIZE);
            } else {
                EnemyObjSetStep(obj, EN_SCR_STEP_PERFORM);
            }
        }
        break;
    }

    if (ew->stay_time >= STAY_TIME_LIMIT) EnemyObjSetStep(obj, EN_SCR_STEP_TO_WARP);
}

/* Puts it down behind the player, looking at him: nine times in ten 1.5 m behind him, or, if there is a wall, more to one side; else anywhere in his
   part of the scene. */
// XBOX 0x000bef60 PC 0x004ba6d0
static void set_pos_behind_player(sfObj *obj)
{
    float *ppos;
    float *prot;
    sgVec4 tpos;
    sgVec4 tppos;
    sgVec4 trot;
    EnemyMeasureResult mres;

    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    prot = EnemyGetPlayerRot(ENEMY_PLAYER_TYPE_PLAYER);
    if (sgMathRandF() < 0.9f) {
        sgVectorCopy(tppos, ppos);
        tppos[1] -= CENTER_HEIGHT;
        if (EnemyClCheckNarrowPassage(tppos, METER(1.0f))) {         /* walls on both sides: straight behind him, or as far as the wall there */
            sgVec4 vec;
            EnemyQuatToVectorZ(vec, prot);
            sgVector3Scale(vec, vec, METER(-1.5f));
            sgVector3Add(tpos, tppos, vec);
            EnemyClCheckRepelWallLine(tpos, tppos, EN_CL_POLY_ANY);
            sgVectorCopy(tppos, tpos);
            tppos[1] -= CENTER_HEIGHT;
            if (EnemyMeasureFloor(&mres, tppos)) tpos[1] = mres.pos[1] - CENTER_HEIGHT;
        } else {
            sgQuatMul(trot, sg_vector_unit_y, prot);    /* half a turn */
            EnemyClSetTargetEvadeWall(tpos, tppos, trot, METER(1.5f));
        }
    } else {
        int n;
        for (n = 0; n < 20; n++) {
            EnemyGetRandomPointInPassage(tpos, METER(0.3f));
            if (EnemyMeasureFloor(&mres, tpos) && EnemyMapPolygonIsExistence(mres.poly)) {
                tpos[1] = mres.pos[1] - CENTER_HEIGHT;
                if (EnemyCheckPlayerInSamePartition(ENEMY_PLAYER_TYPE_PLAYER, tpos)) break;
            }
        }
    }
    EnemyObjSetCharaCenterPos(obj, tpos);
    EnemyClResetPos(obj);
    sgVector3Sub(tppos, ppos, tpos);
    sgQuatFromAxisAngle(trot, sg_vector_unit_y, sgVu0Atan(tppos));
    EnemyObjSetCharaRot(obj, trot);
}

/* It has just appeared: what does it do now? If he is before it, it attacks: the healthier a SCRATCH is, the more likely it seizes him. */
// XBOX 0x000c1f90 PC 0x004bd7c0
static void after_warp(sfObj *obj)
{
    int ns;

    EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
    EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
    if (EnemyScratchCheckPlayerFront(obj)) {
        if (EnemyBattleDiceHP(obj, 0.0f, 100.0f) && is_scratch(obj)) ns = EN_SCR_STEP_SEIZE;
        else if (sgMathRandF() < 0.3f) ns = EN_SCR_STEP_PERFORM;
        else ns = EN_SCR_STEP_ATTACK;
    } else {
        if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(4.0f)) ns = EN_SCR_STEP_CAUTION;
        else if (EnemyCheckCharaClip(obj)) ns = EN_SCR_STEP_WANDER;
        else ns = EN_SCR_STEP_CHASE;
    }
    EnemyObjSetStep(obj, ns);
}

/* Only for one that has fallen out of the scene (check_abyss): it is put down behind the player at the moment when it cannot be seen. */
// XBOX 0x000c2090 PC 0x004bd8d0
static void EnemyScratchControlWarp(sfObj *obj)
{
    EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyScratchAttackEnd(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_INVINCIBLE);
        EnemyScratchAnimeSet(obj, EN_SCR_ANM_NT2);
        EnemySoundCallTX(obj, SE_SCR_WARP);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case WARP_VANISH:
        if (EnemyAnimeNowFrame(obj) >= 16) {
            set_pos_behind_player(obj);
            EnemyObjNextSubStep(obj);
        }
        break;
    case WARP_APPEAR:
        if (EnemyAnimeIsEndSoon(obj, 0.5f)) after_warp(obj);
        break;
    }
}

/* Walks on while it fades out in half a second, and comes back behind the player. In the building's scene 3 it goes away instead when its time is
   over (stay_time). Only a SCRATCH, as the next one. */
// XBOX 0x000c2280 PC 0x004bd980
static void EnemyScratchControlToWarp(sfObj *obj)
{
    EnemyScratchWork *ew = EnemyObjWork(obj);

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyScratchAttackEnd(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_INVINCIBLE);
        EnemyScratchAnimeSet(obj, EN_SCR_ANM_WLK);
        EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
        EnemySoundCallTX(obj, SE_SCR_WARP);
        ew->warp_before = 0.5f;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case TO_WARP_FADE_OUT:
        if (ew->warp_before <= 0.0f) {
            ew->warp_after = 0.5f;
            if (ew->stay_time >= STAY_TIME_LIMIT) {
                EnemyScratchLeft(obj);
            } else {
                set_pos_behind_player(obj);
                after_warp(obj);
            }
        }
        break;
    }
}

/* The same, but it goes on with the animation it has: after a hit. */
// XBOX 0x000c2490 PC 0x004bdb90
static void EnemyScratchControlToWarp2(sfObj *obj)
{
    EnemyScratchWork *ew = EnemyObjWork(obj);

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyScratchAttackEnd(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_INVINCIBLE);
        EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
        ew->warp_before = 0.5f;
        EnemySoundCallTX(obj, SE_SCR_WARP);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case TO_WARP_FADE_OUT:
        if (ew->warp_before <= 0.0f) {
            ew->warp_after = 0.5f;
            if (ew->stay_time >= STAY_TIME_LIMIT) {
                EnemyScratchLeft(obj);
            } else {
                set_pos_behind_player(obj);
                after_warp(obj);
            }
        }
        break;
    }
}

/* A single hit; then CAUTION. */
// XBOX 0x000c2560 PC 0x004bdc60
static void EnemyScratchControlAttack(sfObj *obj)
{
    EnemyScratchWork *ew;
    sgVec4 wpos;
    float dt;
    float r;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyScratchAttackEnd(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyScratchAnimeSet(obj, EN_SCR_ANM_ATT1);
        EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
        if (is_scratch(obj)) EnemySoundCallTX(obj, SE_SCR_MOVE2);
        else EnemySoundCallTX(obj, SE_NURSE_ATTACK);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case ATTACK_HIT:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_SCR_STEP_CAUTION);
        break;
    }
    r = RAD(60.0f) * dt * (1.0f - 0.5f * ew->slowly);
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, EnemyObjCharaCenterPos(obj), r);
    if (EnemyAnimeNowFrame(obj) >= 27) {
        EnemyScratchAttackEnd(obj);
    } else if (EnemyAnimeNowFrame(obj) >= 10) {
        if (EnemyBattleAttackStart(obj, 0, BAK_SCR_ATT1, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE)) {
            ew->on_attack = 1;
            EnemyScratchGetWeaponPos(obj, wpos);
            EnemyBattleAttackChangePos(obj, 0, wpos, METER(0.5f));
        }
    }
}

/* Walks up to the player for up to two seconds, reaches out, and if it gets hold of his heart, holds him for up to 4 seconds. Only a SCRATCH comes
   here: what is for a NURSE is never reached. */
// XBOX 0x000c5020 PC 0x004c07a0
static void EnemyScratchControlSeize(sfObj *obj)
{
    EnemyScratchWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 ppos;
    sgVec4 dir;
    sgVec4 vec;
    sgVec4 rot;
    sgVec4 trot;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaPos(obj);
    EnemyObjGetCharaRot(obj, rot);

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        if (!EnemyScratchMayAttackPlayer(obj) || EnemyScratchCheckAttackInfo(obj)) {        /* it reached for him less than five seconds ago */
            EnemyObjSetStep(obj, EN_SCR_STEP_ATTACK);
            break;
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyScratchAnimeSet(obj, EN_SCR_ANM_WLKS);
        EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
        EnemyGhostCommonResetPath(obj);
        ew->timer = sgMathRandF() * 2.0f;
        EnemyObjNextSubStep(obj);
        break;
    case SEIZE_WALK_UP:                                 /* walks up to him */
        ew->timer -= dt;
        sgVectorCopy(ppos, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER));
        if (EnemyGhostCommonSearchPathDirect(obj, tpos, ppos, pos, METER(0.3f), METER(1.5f))) {
            sgVectorCopy(tpos, ppos);
            if (ew->timer <= 0.0f) {
                if (is_scratch(obj)) EnemyObjSetStep(obj, EN_SCR_STEP_TO_WARP);
                else EnemyObjSetStep(obj, EN_SCR_STEP_CHASE);
                break;
            }
        }
        d = RAD(60.0f) * dt * (1.0f - 0.5f * ew->slowly);
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, d);
        EnemyObjSetCharaRot(obj, rot);
        if (ew->timer <= 0.0f) {
            if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) > METER(2.5f)) {
                EnemyObjSetStep(obj, EN_SCR_STEP_CHASE);
            } else {
                EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
                EnemyScratchAnimeSet(obj, EN_SCR_ANM_ATT3A);
                EnemyScratchSetAttackInfo(obj);
                EnemyObjNextSubStep(obj);
            }
        }
        break;
    case SEIZE_REACH_OUT:                               /* reaches out */
        d = RAD(60.0f) * dt * (1.0f - 0.5f * ew->slowly);
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, d);
        if (EnemyAnimeIsEnd(obj)) {
            EnemyQuatToVectorZ(dir, rot);
            d = EnemyGetPlayerDirDiff2XZ(ENEMY_PLAYER_TYPE_PLAYER, dir);
            if (EnemyMayAttackPlayer(ENEMY_PLAYER_TYPE_PLAYER) && EnemyGhostCommonCheckPlayerArrival(obj, METER(-0.8f)) &&
                (d <= -COS45 || d >= COS45)) {                                  /* from the front or from behind */
                EnemyObjGetCharaBonePosAndRot(obj, SCR_BONE_HAND, tpos, trot);
                sgQuatMulVector(vec, trot, (float *)seize_pos);
                sgVector3Add(tpos, tpos, vec);
                EnemyGhostCommonPlayerBattleHitGetHeartPos(ppos);
                sgVector3Sub(vec, ppos, tpos);
                d = sgVector3Dot(vec, dir);             /* its hand must be past his heart or within 70 cm of it */
                if (d <= 0.0f || vec[2] * vec[2] + vec[0] * vec[0] <= 140.0f * 140.0f) {
                    if (EnemyGhostCommonPlayerBattleHitHoldSetHeart(4.0f, EnemyParameterAttackPoint(ENEMY_KIND_SCRATCH, EnemyObjParameterType(obj), 1))) {
                        EnemyEventAnnul(EnemyEDBattleDamageCheck, obj);
                        EnemyObjSetCondition(obj, ENEMY_CONDITION_SEIZE);
                        EnemyGhostCommonPlayerBattleHitSetHeartPos(tpos);
                        if (is_scratch(obj)) EnemyGhostCommonSoundCall(obj, SE_SCR_SEIZE);
                        else EnemyGhostCommonSoundCall(obj, SE_NURSE_SEIZE);
                        EnemyClIgnorePlayerMove(obj);
                        EnemyScratchAnimeSet(obj, EN_SCR_ANM_ATT3B);
                        ew->timer = 0.5f;               /* so long nothing can hit it: EnemyScratchSetEventDamageCheck */
                        EnemyObjNextSubStep(obj);
                        break;
                    }
                }
            }
            EnemyScratchAnimeSet(obj, EN_SCR_ANM_ATT3C);
            EnemyObjSetSubStep(obj, SEIZE_LET_GO);
        }
        break;
    case SEIZE_HOLD:                                    /* holds him, until he gets free */
        ew->timer -= dt;
        EnemyObjGetCharaBonePosAndRot(obj, SCR_BONE_HAND, tpos, trot);
        sgQuatMulVector(vec, trot, (float *)seize_pos);
        sgVector3Add(tpos, tpos, vec);
        if (!EnemyGhostCommonPlayerBattleHitSetHeartPos(tpos)) {
            EnemyGhostCommonSoundStop(obj);
            EnemyScratchAnimeSet(obj, EN_SCR_ANM_ATT3C);
            EnemyObjNextSubStep(obj);
        }
        break;
    case SEIZE_LET_GO:                                  /* lets go */
        if (EnemyAnimeIsEndSoon(obj, 0.5f)) {
            EnemyClExistPlayerMove(obj);
            EnemyObjSetStep(obj, EN_SCR_STEP_CAUTION);
        }
        break;
    }
}

/* Hits the player behind it, turning its back to him all the while. */
// XBOX 0x000c2800 PC 0x004bdf00
static void EnemyScratchControlBackAttack(sfObj *obj)
{
    EnemyScratchWork *ew;
    float *pos;
    sgVec4 wpos;
    sgVec4 dir;
    sgVec4 tpos;
    sgVec4 rot;
    float d;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyScratchAttackEnd(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyScratchAnimeSet(obj, EN_SCR_ANM_ATT4);
        EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
        if (is_scratch(obj)) EnemySoundCallTX(obj, SE_SCR_MOVE5);
        else EnemySoundCallTX(obj, SE_NURSE_BACK_ATTACK);
        EnemyObjNextSubStep(obj);
        /* fall through */
    case BACK_ATTACK_HIT:
        if (is_scratch(obj)) EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_SCR_STEP_PERFORM);
        else EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_SCR_STEP_TURN);
        break;
    }

    sgVector3Sub(dir, pos, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER));
    sgVector3Add(tpos, pos, dir);
    d = RAD(60.0f) * dt * (1.0f - 0.5f * ew->slowly);
    EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, d);
    EnemyObjSetCharaRot(obj, rot);
    if (EnemyAnimeNowFrame(obj) >= 21) {
        EnemyScratchAttackEnd(obj);
    } else if (EnemyAnimeNowFrame(obj) >= 7) {
        if (EnemyBattleAttackStart(obj, 0, BAK_SCR_ATT4, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE)) {
            ew->on_attack = 1;
            EnemyScratchGetWeaponPos(obj, wpos);
            EnemyBattleAttackChangePos(obj, 0, wpos, METER(0.7f));
        }
    }
}

/* A NURSE turns round to him after that; then PERFORM. */
// XBOX 0x000c2b00 PC 0x004be220
static void EnemyScratchControlTurn(sfObj *obj)
{
    EnemyScratchWork *ew;
    float *pos;
    float *ppos;
    sgVec4 vec;
    sgVec4 rot;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyScratchAttackEnd(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyScratchAnimeSet(obj, EN_SCR_ANM_WLK);
        EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
        EnemyObjNextSubStep(obj);
        break;
    case TURN_ROUND:
        ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
        d = RAD(180.0f) * dt * (1.0f - 0.5f * ew->slowly);
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, d);
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyAnimeFrameRatio(obj) > 0.8f) {
            sgVector3Sub(vec, ppos, pos);
            vec[1] = 0.0f;
            if (EnemyCalcDirDiff(vec, rot) >= 0.5f) EnemyObjSetStep(obj, EN_SCR_STEP_PERFORM);
        }
        break;
    }
}

/* Named like the step of the other ghosts, though a SCRATCH does not go into walls. It is in the scene but not seen: it has just come from another
   scene, it stood in a wall, or it was too near when the player came in. After 3 to 5 seconds or some more it appears behind him. */
// XBOX 0x000c2d70 PC 0x004be4a0
static void EnemyScratchControlInWall(sfObj *obj)
{
    EnemyScratchWork *ew;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyScratchAttackEnd(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
        EnemyScratchAnimeSet(obj, EN_SCR_ANM_NT3);
        ew->timer = sgMathRandF() * 2.0f + 3.0f;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case IN_WALL_WAIT:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            if (sgMathRandF() < 0.2f) {
                EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
                EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
                set_pos_behind_player(obj);
                EnemySoundCallTX(obj, SE_SCR_WARP);
                after_warp(obj);
                ew->warp_after = 0.5f;
            } else {
                ew->timer += sgMathRandF();
            }
        }
        break;
    }
}

/* It has been hit. ENEMY_SUB_STEP_BEGIN takes the damage and lets damage_anime_set choose how it goes on. */
// XBOX 0x000c2f50 PC 0x004be670
static void EnemyScratchControlDamage(sfObj *obj)
{
    EnemyScratchWork *ew;
    float d;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN: {
        EnemyBattleDamage bd;
        sgVec4 dir;
        sgVec4 rrot;
        int d;
        EnemyGhostCommonPlayerRelease();
        EnemyScratchAttackEnd(obj);
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_SEIZE) EnemyGhostCommonPlayerRelease();
        EnemyGhostCommonSoundStop(obj);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyClExistPlayerMove(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
        EnemyBattleDamageSynthesize(&bd, obj);
        sgQuatConjugate(rrot, EnemyObjCharaRot(obj));
        sgQuatMulVector(dir, rrot, bd.dir);
        if (is_scratch(obj) && BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT) bd.damage = EnemyBattleMaxHP(obj);     /* a silver bullet */
        d = EnemyBattleReduceHP(obj, bd.damage) <= 0.0f;            /* 1: endurance or health are used up: it falls (not from the spray) */
        EnemyScratchDamageSoundCall(obj, &bd);
        EnemyObjSetSubStep(obj, damage_anime_set(obj, &bd, dir, d));
        sgVector3Scale(dir, bd.dir, bd.shock);
        sgVector3Add(ew->hitback, ew->hitback, dir);
        if (EnemyObjSubStep(obj) == DAMAGE_FALL && EnemyClCheckStairs(EnemyObjTargetPos(obj), 0)) EnemyObjSetSubStep(obj, DAMAGE_FALL_STAIRS);
        break;
    }
    case DAMAGE_STAND:                                  /* a SCRATCH may warp then, the more likely the healthier it is */
        if (EnemyBattleDiceHP(obj, 0.0f, 100.0f) && is_scratch(obj)) {
            EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_SCR_STEP_TO_WARP2);
        } else {
            EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_SCR_STEP_PERFORM);
        }
        break;
    case DAMAGE_FALL:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_SCR_STEP_DOWN);
        break;
    case DAMAGE_CHAINSAW:                               /* shakes until the chainsaw has not hit it for a second */
        ew->timer += dt;
        if (ew->timer >= 1.0f) {
            if (EnemyBattleEndurance(obj) <= 0.0f) {
                EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_XXC1);
                ew->falling_direction ^= 1;
                EnemyObjSetSubStep(obj, DAMAGE_FALL);
            } else {
                EnemyScratchAnimeSet(obj, EN_SCR_ANM_DMCB);
                EnemyObjSetSubStep(obj, DAMAGE_STAND);
            }
        }
        break;
    case DAMAGE_FALL_STAIRS:                            /* does not play the fall to its end: DOWN lets it bump down the stairs */
        d = 0.3f;
        switch (EnemyObjAnimeNum(obj)) {
        case EN_SCR_ANM_XXS1: case EN_SCR_ANM_XXC2:
            d = 0.5f;
            break;
        case EN_SCR_ANM_XXP1: case EN_SCR_ANM_XXS2: case EN_SCR_ANM_XXC1:
            d = 0.6f;
            break;
        case EN_SCR_ANM_XXP2:
            d = 0.8f;
            break;
        }
        if (EnemyAnimeFrameRatio(obj) > d) EnemyObjSetStep(obj, EN_SCR_STEP_DOWN);
        break;
    case DAMAGE_WARP:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_SCR_STEP_TO_WARP2);
        break;
    case DAMAGE_SPRAY:                                  /* stands still for 4, 3 or 2 seconds on easy, normal, hard */
        ew->timer += dt;
        if (ew->timer >= 5.0f - itof(EnemyActionLevelNow())) {
            ew->anime_speed = 0.5f;
            EnemyAnimeStart(obj);
            EnemyEffectActiveAfterimageAnimeRestart(ew->aai_obj);
            EnemyObjSetStep(obj, EN_SCR_STEP_PERFORM);
        }
        break;
    case DAMAGE_SPRAY_NURSE:                            /* from the 30th frame on the same spray can hurt her again */
        if (EnemyAnimeIsOverFrame(obj, 30)) EnemyBattleIgnoreLastDamageID(obj);
        if (EnemyAnimeIsEndSoon(obj, 0.2f)) EnemyObjSetStep(obj, EN_SCR_STEP_CAUTION);
        break;
    }
}

/* Turns it upright by 15 degrees a second. Returns 1 when it is. */
// XBOX 0x000bf150 PC 0x004ba910
static int rot_normalize(sfObj *obj)
{
    float *orot;
    sgVec4 rot;
    int r;

    r = 0;
    orot = EnemyObjCharaRot(obj);
    sgVu0QuatAdjustToNormal(rot, orot, (float *)en_vector_unit_y_minus);
    if (!EnemyQuatLerpLimitAngle(rot, orot, rot, RAD(15.0f) * EnemySecondPerFrame())) r = 1;
    EnemyObjSetCharaRot(obj, rot);
    return r;
}

/* It lies on the ground. A SCRATCH without health lies for one to two minutes, in which the player can pin it down with a sword
   (EnemyEDScratchFinish). A NURSE without health dies after 5 to 10 seconds, as soon as he is not attacking her. Otherwise it gets up after some
   seconds, a SCRATCH after two at most. On stairs it bumps down first; once it is off them, all begins again from ENEMY_SUB_STEP_BEGIN. BUG
   (original): if a candle burns within 2 m a NURSE too goes over to EXORCISM_DOWN, where there is no dying: without health she gets up again, with
   half of it. */
// XBOX 0x000c3420 PC 0x004beb20
static void EnemyScratchControlDown(sfObj *obj)
{
    EnemyScratchWork *ew;
    float *pos;
    sgVec4 vec;
    sgVec4 rot;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjTargetPos(obj);
    dt = EnemySecondPerFrame();
    if (EnemyObjSubStep(obj) >= DOWN_STAIRS_FALL && EnemyObjSubStep(obj) < DOWN_REMEMBERED && !EnemyClCheckStairs(pos, vec)) {      /* off the stairs */
        set_center_height(obj);
        if (EnemyClStickFloor(obj)) {                   /* there is no floor to stand on: down to the next one */
            sgVec4 tpos;
            EnemyMeasureResult mres;
            sgVectorCopy(tpos, pos);
            sgVector3Scale(vec, sg_vector_unit_y, 1960.0f * dt);
            EnemyClCheckRepelWall(tpos, METER(1.2f), vec, EN_CL_POLY_ANY);
            sgVector3Sub(vec, tpos, pos);
            EnemyClAddMoveDirect(obj, vec);
            if (EnemyMeasureFloor(&mres, tpos)) {
                sgVu0QuatAdjustToNormal(rot, EnemyObjCharaRot(obj), mres.normal);
                EnemyObjSetCharaRotByCenter(obj, rot);
            }
        }
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyObjSetSubStep(obj, ENEMY_SUB_STEP_BEGIN);
    }

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN: case DOWN_REMEMBERED: case DOWN_RELEASED:   /* how long? */
        EnemyScratchAttackEnd(obj);
        if (EnemyObjSubStep(obj) == DOWN_RELEASED) {
            EnemyGhostCommonSetDownTimer(obj, sgMathRandF() * 3.0f + 1.0f);
        } else if (EnemyObjSubStep(obj) != DOWN_REMEMBERED) {
            if (EnemyBattleHP(obj) <= 0.0f) {
                if (!is_scratch(obj)) EnemyGhostCommonSetDownTimer(obj, (sgMathRandF() + 1.0f) * 5.0f);
                else EnemyGhostCommonSetDownTimer(obj, (sgMathRandF() + 1.0f) * 60.0f);
            } else if (is_scratch(obj)) {
                if (EnemyBattleDiceHP(obj, 0.0f, 50.0f)) EnemyGhostCommonSetDownTimer(obj, 0.0f);
                else EnemyGhostCommonSetDownTimer(obj, sgMathRandF() * 2.0f);
            } else if (EnemyBattleLastHitKind(obj) == BAK_PLAYER_STUNGUN) {
                EnemyGhostCommonSetDownTimer(obj, sgMathRandF() * 7.0f + 3.0f);
            } else if (EnemyBattleEndurance(obj) > 0.0f) {
                EnemyGhostCommonSetDownTimer(obj, sgMathRandF() * 3.0f + 2.0f);
            } else {
                EnemyGhostCommonSetDownTimer(obj, (sgMathRandF() + 1.0f) * 5.0f);
            }
        }
        if (EnemyGhostCommonDownTimer(obj) > 0.0f) EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        else EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyObjTargetPosIsMovePart(obj, 0.0f);
        EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
        set_hit_down(obj);
        EnemyObjSetSubStep(obj, DOWN_LIE);
        break;
    case DOWN_LIE:
        if (EnemyClCheckStairs(pos, vec)) {
            EnemyClSetType(obj, EN_CL_TYPE_THROUGH_CHARA);
            EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_ROTU);
            ew->timer = 0.0f;
            sgVu0QuatAdjustToNormal(rot, EnemyObjCharaRot(obj), vec);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
            EnemyObjSetCharaRotByCenter(obj, rot);
            EnemyObjSetCenterHeight(obj, METER(0.36f));
            EnemyObjSetMode(obj, EN_SCR_MODE_FALL);
            ew->fall_count = 0;
            EnemyObjSetSubStep(obj, DOWN_STAIRS_FALL);
            break;
        }
        if (EnemyGhostCommonDownTimer(obj) <= 0.0f && (is_scratch(obj) || EnemyIsPlayerAttacking(ENEMY_PLAYER_TYPE_PLAYER, obj) != EN_FIGHT_THIS)) {
            if (!is_scratch(obj) && EnemyBattleHP(obj) <= 0.0f) {       /* a NURSE dies */
                if (EnemyAnimeIsLoop(obj)) EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_ROTU);
                EnemyObjSetStep(obj, EN_SCR_STEP_DEAD);
                EnemyEffectSetBloodPool(pos, EnemyObjCharaScale(obj) * METER(0.7f));
                EnemyBattleKilledCountUpByLastHitKind(obj);
            } else {
                EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
                ew->timer = 0.1f;
                EnemyObjNextSubStep(obj);
            }
        } else if (sgMathRandF() < 0.001f) {            /* stirs, and lies a little longer */
            EnemyGhostCommonAddDownTimer(obj, sgMathRandF() * 3.0f + 1.0f);
            EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_ROTU);
        } else if (EnemyObjAnimeNum(obj) != EN_SCR_ANM_DNT1 && EnemyObjAnimeNum(obj) != EN_SCR_ANM_DNT2 && EnemyAnimeIsEnd(obj)) {
            EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_DNT1);
        } else if (EnemyBattleCheckExorcismDamage(obj, 0, 1.0f) != 0.0f) {
            EnemyObjSetStep(obj, EN_SCR_STEP_EXORCISM_DOWN);                    /* a candle burns near it */
            EnemyObjSetSubStep(obj, DOWN_LIE);
        }
        break;
    case DOWN_RISE:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_UPU);
            EnemyObjNextSubStep(obj);
        }
        break;
    case DOWN_GET_UP: case DOWN_STAIRS_GET_UP:
        if (rot_normalize(obj)) EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDScratchRevival, obj);
        break;
    case DOWN_STAIRS_FALL:                              /* bumps down every half second; each time costs 10 health */
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            if (++ew->fall_count > ftoi(sgMathRandF() * 3.0f) + 4) {
                EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
                EnemyObjSetSubStep(obj, DOWN_STAIRS_LIE);
                break;
            }
            if (is_scratch(obj)) EnemySoundCallT(obj, SE_SCR_DAMAGE_L);
            else EnemySoundCallT(obj, SE_NURSE_DAMAGE_L);
            EnemyBattleReduceHP(obj, 10.0f);
            EnemyAnimeSetFrame(obj, 0);
            EnemyEffectActiveAfterimageAnimeSetFrame(ew->aai_obj, 0);
            if (vec[1] < 0.0f) vec[1] = 0.0f;
            sgVectorNormalize(vec, vec);
            sgVector3Scale(ew->hitback, vec, 200.0f);
            ew->timer = 0.5f;
        }
        break;
    case DOWN_STAIRS_LIE:                               /* as DOWN_LIE */
        if (EnemyGhostCommonDownTimer(obj) <= 0.0f) {
            if (!is_scratch(obj) && EnemyBattleHP(obj) <= 0.0f) {
                if (EnemyAnimeIsLoop(obj)) EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_ROTU);
                EnemyObjSetStep(obj, EN_SCR_STEP_DEAD);
                EnemyBattleKilledCountUpByLastHitKind(obj);
            } else {
                EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
                EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
                EnemyObjNextSubStep(obj);
            }
        } else if (EnemyObjAnimeNum(obj) != EN_SCR_ANM_DNT1 && EnemyObjAnimeNum(obj) != EN_SCR_ANM_DNT2 && EnemyAnimeIsEnd(obj)) {
            EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_DNT1);
        } else if (EnemyBattleCheckExorcismDamage(obj, 0, 1.0f) != 0.0f) {
            EnemyObjSetStep(obj, EN_SCR_STEP_EXORCISM_DOWN);
            EnemyObjSetSubStep(obj, DOWN_STAIRS_RISE);  /* so it gets up at once. On a floor it lies on: probably ..._LIE was meant */
        }
        break;
    case DOWN_STAIRS_RISE:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_UPU);
            EnemyObjNextSubStep(obj);
        }
        break;
    }
}

/* Something holy has struck it down: a candle or the medallion (EnemyScratchCheckExorcismDamage). Like DOWN, but without health it lies for 10 to 20
   minutes. One that lay there already when a candle came near begins with DOWN_LIE; a SCRATCH without health then lies for five minutes at
   least. */
// XBOX 0x000c3ba0 PC 0x004bf2e0
static void EnemyScratchControlExorcismDown(sfObj *obj)
{
    EnemyScratchWork *ew;
    sgVec4 vec;
    sgVec4 rot;

    ew = EnemyObjWork(obj);
    if ((EnemyObjSubStep(obj) == DOWN_STAIRS_FALL || EnemyObjSubStep(obj) == DOWN_STAIRS_LIE) && !EnemyClCheckStairs(EnemyObjTargetPos(obj), vec)) {
        set_center_height(obj);
        if (EnemyClStickFloor(obj)) {
            sgVec4 tpos;
            EnemyMeasureResult mres;
            EnemyObjGetTargetPos(obj, tpos);
            sgVector3Scale(vec, sg_vector_unit_y, 1960.0f * EnemySecondPerFrame());
            EnemyClCheckRepelWall(tpos, METER(1.2f), vec, EN_CL_POLY_ANY);
            sgVector3Sub(vec, tpos, EnemyObjTargetPos(obj));
            EnemyClAddMoveDirect(obj, vec);
            if (EnemyMeasureFloor(&mres, tpos)) {
                sgVu0QuatAdjustToNormal(rot, EnemyObjCharaRot(obj), mres.normal);
                EnemyObjSetCharaRotByCenter(obj, rot);
            }
        }
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyObjSetSubStep(obj, ENEMY_SUB_STEP_BEGIN);
    }

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyScratchAttackEnd(obj);
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_SEIZE) EnemyGhostCommonPlayerRelease();
        EnemyGhostCommonSoundStop(obj);
        EnemyGhostCommonPlayerRelease();
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyGhostCommonSetTransparency(obj, 0.0f);
        ew->falling_direction = sgMathRandF() < 0.5f;
        EnemyScratchAnimeSet(obj, EN_SCR_ANM_XXC2 - ew->falling_direction);
        set_hit_down(obj);
        EnemyObjTargetPosIsMovePart(obj, 0.0f);
        EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
        ew->down_count = 0;
        if (EnemyBattleHP(obj) <= 0.0f) EnemyGhostCommonSetDownTimer(obj, (sgMathRandF() + 1.0f) * 600.0f);
        else EnemyGhostCommonSetDownTimer(obj, sgMathRandF() * 3.0f);
        EnemyObjNextSubStep(obj);
        break;
    case DOWN_LIE:
        if (EnemyClCheckStairs(EnemyObjTargetPos(obj), vec)) {
            EnemyClSetType(obj, EN_CL_TYPE_THROUGH_CHARA);
            EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_ROTU);
            ew->timer = 0.0f;
            sgVu0QuatAdjustToNormal(rot, EnemyObjCharaRot(obj), vec);
            EnemyObjSetCharaRotByCenter(obj, rot);
            EnemyObjSetCenterHeight(obj, METER(0.36f));
            EnemyObjSetMode(obj, EN_SCR_MODE_FALL);
            ew->fall_count = 0;
            EnemyObjSetSubStep(obj, DOWN_STAIRS_FALL);
            break;
        }
        if (EnemyGhostCommonDownTimer(obj) <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            EnemyBattleResetExorcismDamage(obj);
            ew->timer = 0.1f;
            EnemyObjNextSubStep(obj);
        } else if (EnemyObjAnimeNum(obj) != EN_SCR_ANM_DNT1 && EnemyObjAnimeNum(obj) != EN_SCR_ANM_DNT2 && EnemyAnimeIsEnd(obj)) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
            EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_DNT1);
        }
        break;
    case DOWN_RISE:
        ew->timer -= EnemySecondPerFrame();
        if (ew->timer <= 0.0f) {
            EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_UPU);
            EnemyObjNextSubStep(obj);
        }
        break;
    case DOWN_GET_UP: case DOWN_STAIRS_GET_UP:
        if (rot_normalize(obj)) EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDScratchRevival, obj);
        break;
    case DOWN_STAIRS_FALL:
        ew->timer -= EnemySecondPerFrame();
        if (ew->timer <= 0.0f) {
            if (++ew->fall_count > ftoi(sgMathRandF() * 3.0f) + 4) {
                EnemyObjSetSubStep(obj, DOWN_STAIRS_LIE);
                break;
            }
            if (is_scratch(obj)) EnemySoundCallT(obj, SE_SCR_DAMAGE_L);
            else EnemySoundCallT(obj, SE_NURSE_DAMAGE_L);
            EnemyBattleReduceHP(obj, 10.0f);
            EnemyAnimeSetFrame(obj, 0);
            EnemyEffectActiveAfterimageAnimeSetFrame(ew->aai_obj, 0);
            if (vec[1] < 0.0f) vec[1] = 0.0f;
            sgVectorNormalize(vec, vec);
            sgVector3Scale(ew->hitback, vec, 200.0f);
            ew->timer = 0.5f;
        }
        break;
    case DOWN_STAIRS_LIE:
        if (EnemyGhostCommonDownTimer(obj) <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            ew->timer = 0.1f;
            EnemyObjNextSubStep(obj);
        } else if (EnemyObjAnimeNum(obj) != EN_SCR_ANM_DNT1 && EnemyObjAnimeNum(obj) != EN_SCR_ANM_DNT2 && EnemyAnimeIsEnd(obj)) {
            EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_DNT1);
        }
        break;
    case DOWN_STAIRS_RISE:
        ew->timer -= EnemySecondPerFrame();
        if (ew->timer <= 0.0f) {
            set_center_height(obj);
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
            EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_UPU);
            EnemyObjNextSubStep(obj);
        }
        break;
    }
}

/* A sword pins it to the floor (player_sword.c), and now and then it writhes. When the player pulls the sword out it soon gets up. */
// XBOX 0x000bf1b0 PC 0x004ba980
static void EnemyScratchControlFinished(sfObj *obj)
{
    EnemyScratchWork *ew = EnemyObjWork(obj);

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyGhostCommonSoundCall(obj, SE_SCR_PINNED);
        /* fall through */
    case FINISHED_NOW:
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyObjTargetPosIsMovePart(obj, 0.0f);
        EnemyClMovePartChangeSize(obj, 0.0f);
        EnemyClMovePartUpdateByCenter(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
        if (EnemyObjSubStep(obj) == FINISHED_NOW) {
            ew->timer = 1.0f;
            EnemyObjSetSubStep(obj, FINISHED_WAIT);
        } else {
            switch (EnemyObjAnimeNum(obj)) {
            case EN_SCR_ANM_DNT2: case EN_SCR_ANM_ROTD: case EN_SCR_ANM_TDMD:
                ew->falling_direction = SCR_LIES_ON_FACE;
                break;
            default:
                ew->falling_direction = SCR_LIES_ON_BACK;
                break;
            }
            EnemyObjNextSubStep(obj);
        }
        break;
    case FINISHED_WRITHE:                               /* writhes */
        if (EnemyAnimeIsEnd(obj)) {
            EnemyGhostCommonSoundCall(obj, SE_SCR_PINNED);
            EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_DNT1);
            EnemyObjNextSubStep(obj);
        }
        /* fall through */
    case FINISHED_LIE:                                  /* lies */
        if (EnemyGhostCheckRemoveSword(obj)) {
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
            EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_ROTU);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
            ew->down_count = 0;
            EnemyGhostCommonSoundStop(obj);
            EnemyObjSetStep(obj, EN_SCR_STEP_DOWN);
            EnemyObjSetSubStep(obj, DOWN_RELEASED);
        } else if (EnemyObjAnimeNum(obj) < EN_SCR_ANM_TDMU && sgMathRandF() < 0.001f) {
            EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_TDMU);
            EnemyObjSetSubStep(obj, FINISHED_WRITHE);
        }
        break;
    case FINISHED_WAIT:                                 /* a second later it writhes for the first time */
        ew->timer -= EnemySecondPerFrame();
        if (ew->timer <= 0.0f) {
            EnemySoundCallT(obj, SE_SCR_DIE);
            EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_TDMU);
            EnemyObjSetSubStep(obj, FINISHED_WRITHE);
        }
        break;
    }
}

/* The story plays, in the building's scene 3: it floats and plays the first half second of ST2 again and again. After ten seconds, or when the player
   comes within 5 m of bd03_first_pos, it plays the rest, is put there, and attacks (PERFORM). */
// XBOX 0x000bf3f0 PC 0x004babc0
static void EnemyScratchControlEvent(sfObj *obj)
{
    EnemyScratchWork *ew;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_EVENT);
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
        EnemyClSetType(obj, EN_CL_TYPE_THROUGH_WALL);
        EnemyScratchAnimeSet(obj, EN_SCR_ANM_ST2);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_THROUGH);
        EnemyGhostCommonResetHeightTarget(obj, -160.0f);
        EnemyGhostCommonSetHeightAccel(obj, 30.0f);
        ew->timer = 10.0f;
        EnemyObjNextSubStep(obj);
        break;
    case SCR_EVENT_FLOAT:
        ew->timer -= dt;
        if (ew->timer <= 0.0f || EnemyMeasureTargetDistXZ((float *)bd03_first_pos, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER)) < METER(5.0f)) {
            EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_THROUGH_STAY);
            EnemyObjNextSubStep(obj);
        } else if (EnemyAnimeNowFrame(obj) >= 14) {
            EnemyScratchAnimeSet(obj, EN_SCR_ANM_ST2);
        }
        break;
    case SCR_EVENT_REST:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyObjSetCharaPos(obj, (float *)bd03_first_pos);
            EnemyClResetPos(obj);
            EnemyScratchAnimeSet(obj, EN_SCR_ANM_NT);
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
            EnemyClSetPriority(obj, EN_CL_PRIO_HEAVY);
            EnemyObjSetStep(obj, EN_SCR_STEP_PERFORM);
            EnemyScratchDeleteWall(obj);
            return;
        }
        break;
    }
    EnemyGhostCommonHeightControl(obj);
}

/* Only a NURSE. Her body stays, without collision. */
// XBOX 0x000bf720 PC 0x004baef0
static void EnemyScratchControlDead(sfObj *obj)
{
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
        EnemyObjFlagReset(obj, ENEMY_FLAG_BLOOD_ENABLE);
        EnemyClDestruct(obj);
        EnemyObjNextSubStep(obj);
        break;
    }
}

/* ---------------------------------------------------------------- what the steps share */

// XBOX 0x000bf760 PC 0x004baf30
static void EnemyScratchAttackEnd(sfObj *obj)
{
    EnemyScratchWork *ew = EnemyObjWork(obj);

    if (ew->on_attack) {
        ew->on_attack = 0;
        EnemyBattleAttackEnd(obj, 0);
    }
}

/* The curse of a SCRATCH: hurts the player when he is near (player_battle_curse.c), but not while it falls, lies, is pinned down or hidden, or the
   story plays. */
// XBOX 0x000bf790 PC 0x004baf60
static void EnemyScratchSetExtentDamage(sfObj *obj)
{
    EnemyScratchAnime anime;

    if (!is_scratch(obj)) return;
    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_DAMAGE:
        anime = EnemyObjAnimeNum(obj);
        if (anime >= EN_SCR_ANM_XXP1 && anime <= EN_SCR_ANM_XXC2) break;
        if (anime >= EN_SCR_ANM_DNT1 && anime <= EN_SCR_ANM_ROTD) break;
        /* fall through */
    case ENEMY_CONDITION_NORMAL: case ENEMY_CONDITION_CAUTION: case ENEMY_CONDITION_CHASE: case ENEMY_CONDITION_ESCAPE:
    case ENEMY_CONDITION_BATTLE: case ENEMY_CONDITION_SEIZE: case ENEMY_CONDITION_INVINCIBLE: case ENEMY_CONDITION_RISE:
    case ENEMY_CONDITION_SPECIAL:
        EnemyBattleAttackSetDamageExtent(obj, 0, 1.0f, 1.0f);
        break;
    }
}

/* Returns 1 if he is within 4 m and 45 degrees in front of it, on the plan, with no wall in between. */
// XBOX 0x000bf810 PC 0x004bafe0
static int EnemyScratchCheckPlayerFront(sfObj *obj)
{
    EnemySenseResult sres;

    EnemyObjWork(obj);
    return EnemySenseSightOfPlayerXZ(&sres, ENEMY_PLAYER_TYPE_PLAYER, EnemyObjCharaCenterPos(obj), EnemyObjCharaRot(obj), METER(4.0f), RAD(45.0f));
}

/* CAUTION as soon as it notices him: it sees him within 10 m and 60 degrees to either side, and within 4 m it need not see him. */
// XBOX 0x000bf850 PC 0x004bb030
static void EnemyScratchSetEventPlayerCheck(sfObj *obj)
{
    EnemyScratchWork *ew;
    EnemySenseData *es;
    float *pos;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    es = ew->player_check;
    es->pos = pos;
    es->rot = EnemyObjCharaRot(obj);
    es->dist_limit = METER(10.0f);
    es->dist_limit2 = METER(4.0f);
    es->angle_limit = RAD(60.0f);
    es->check_height = METER(0.8f);
    es->type = EN_SENSE_TYPE_SIGHT_OF_PLAYER;
    es->player = ENEMY_PLAYER_TYPE_PLAYER;
    EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, EN_SCR_STEP_CAUTION);
}

/* Registers what a hit will do to it in this frame. As a rule that is the step DAMAGE. While it warps or fades, it is hurt but goes on with what it
   does (...SA, probably "super armor"). While it falls or gets up, a hit only costs health. In the first half second of its grip, and in the steps
   that are not named here, it does nothing. */
// XBOX 0x000c4110 PC 0x004bf850
static void EnemyScratchSetEventDamageCheck(sfObj *obj)
{
    EnemyScratchWork *ew = EnemyObjWork(obj);

    switch (EnemyObjStep(obj)) {
    case EN_SCR_STEP_SEIZE:
        if (EnemyObjAnimeNum(obj) == EN_SCR_ANM_ATT3B && ew->timer > 0.0f) break;
        /* fall through */
    case EN_SCR_STEP_WANDER: case EN_SCR_STEP_PERFORM: case EN_SCR_STEP_CAUTION: case EN_SCR_STEP_CHASE: case EN_SCR_STEP_WARP:
    case EN_SCR_STEP_TO_WARP: case EN_SCR_STEP_TO_WARP2: case EN_SCR_STEP_ATTACK: case EN_SCR_STEP_BACK_ATTACK: case EN_SCR_STEP_TURN:
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_INVINCIBLE || ew->warp_before > 0.0f || ew->warp_after > 0.0f) {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDScratchAdditionalDamageSA, obj);
        } else {
            EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_SCR_STEP_DAMAGE);
        }
        break;
    case EN_SCR_STEP_DAMAGE:
        if (EnemyObjSubStep(obj) != DAMAGE_FALL && EnemyObjSubStep(obj) != DAMAGE_FALL_STAIRS) {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDScratchAdditionalDamage, obj);
        } else {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDBattleDamageReduceHP, obj);
        }
        break;
    case EN_SCR_STEP_DOWN: case EN_SCR_STEP_EXORCISM_DOWN:
        EnemyEventSet(EnemyEDGhostCheckFinish, obj, EnemyEDScratchFinish, obj);
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_INVINCIBLE) {     /* never in these two steps */
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDScratchAdditionalDamageSA, obj);
        } else if (EnemyObjCondition(obj) == ENEMY_CONDITION_RISE) {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDBattleDamageReduceHP, obj);
        } else {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDScratchAdditionalDamageDown, obj);
        }
        break;
    }
}

/* What candles and the medallion do to a SCRATCH (exorcism_damage): it loses health, five times that number, and is slowed down, within a second
   to half its speed. Without health it falls (EXORCISM_DOWN); if it is about to get up, it lies down again, for at least five minutes (not once
   its animation of getting up has begun, and not on stairs if it is in EXORCISM_DOWN already). One that lies there already only a candle reaches,
   and only in DOWN: it goes over to EXORCISM_DOWN (EnemyScratchControlDown). */
// XBOX 0x000bf8c0 PC 0x004bb090
static void EnemyScratchCheckExorcismDamage(sfObj *obj)
{
    EnemyScratchWork *ew;
    float d;
    float s;

    if (!is_scratch(obj) || EnemyObjStep(obj) == EN_SCR_STEP_EVENT) return;
    ew = EnemyObjWork(obj);
    d = EnemyBattleGetExorcismDamage(obj);
    if (d > 0.0f) {
        d *= 5.0f;
        if (EnemyBattleReduceHPOnly(obj, d) <= 0.0f) {
            if (EnemyObjCondition(obj) == ENEMY_CONDITION_HIDDEN) return;
            switch (EnemyObjStep(obj)) {
            case EN_SCR_STEP_EXORCISM_DOWN:
                EnemyBattleResetExorcismDamage(obj);
                if (EnemyGhostCommonDownTimer(obj) < 300.0f) EnemyGhostCommonSetDownTimer(obj, 300.0f);
                if (EnemyObjSubStep(obj) == DOWN_RISE) {        /* it was about to get up */
                    EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
                    EnemyObjSetSubStep(obj, DOWN_LIE);
                } else if (EnemyObjSubStep(obj) == DOWN_STAIRS_LIE) {
                    EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
                    EnemyObjSetSubStep(obj, DOWN_STAIRS_FALL);
                }
                break;
            case EN_SCR_STEP_FINISHED:
                break;
            case EN_SCR_STEP_DOWN:
                if (EnemyObjSubStep(obj) != DOWN_GET_UP && EnemyObjSubStep(obj) != DOWN_STAIRS_GET_UP) {
                    EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
                    EnemyObjSetStep(obj, EN_SCR_STEP_EXORCISM_DOWN);
                    EnemyObjSetSubStep(obj, DOWN_LIE);
                }
                break;
            default:
                EnemyObjSetStep(obj, EN_SCR_STEP_EXORCISM_DOWN);
                break;
            }
        } else {
            EnemyBattleResetExorcismDamage(obj);
        }
        ew->slowly = sgMathMinF(ew->slowly + EnemySecondPerFrame(), 1.0f);
    } else {
        ew->slowly = sgMathMaxF(ew->slowly - EnemySecondPerFrame(), 0.0f);
    }

    /* its animation is slower too, unless it is hurt, lies or gets up */
    s = ew->slowly;
    switch (EnemyObjAnimeNum(obj)) {
    case EN_SCR_ANM_DMH1: case EN_SCR_ANM_DMH2: case EN_SCR_ANM_DMP1: case EN_SCR_ANM_DMP2: case EN_SCR_ANM_DMP3: case EN_SCR_ANM_DMS1:
    case EN_SCR_ANM_DMS2: case EN_SCR_ANM_DMCA: case EN_SCR_ANM_XXP1: case EN_SCR_ANM_XXP2: case EN_SCR_ANM_XXP3: case EN_SCR_ANM_XXS1:
    case EN_SCR_ANM_XXS2: case EN_SCR_ANM_XXG1: case EN_SCR_ANM_XXG2: case EN_SCR_ANM_XXC1: case EN_SCR_ANM_XXC2: case EN_SCR_ANM_DMCB:
    case EN_SCR_ANM_UPU: case EN_SCR_ANM_UPD: case EN_SCR_ANM_DNT1: case EN_SCR_ANM_DNT2: case EN_SCR_ANM_ROTU: case EN_SCR_ANM_ROTD:
        return;
    case EN_SCR_ANM_NT2:
        s *= 0.5f;
        break;
    }

    if (EnemyAnimeNowSpeed(obj) < 0.0f) s = ew->anime_speed * (-1.0f + 0.5f * s);
    else s = ew->anime_speed * (1.0f - 0.5f * s);
    EnemyAnimeSetSpeed(obj, s);
    EnemyEffectActiveAfterimageAnimeSetSpeed(ew->aai_obj, s);
}

/* Returns 1 if the player can be attacked now (EnemyMayAttackPlayer). NURSEs were to take turns, too, but none of them ever says that she attacks:
   EnemyScratchSetAttackInfo is called only in SEIZE, which is for a SCRATCH. */
// XBOX 0x000c4260 PC 0x004bf9b0
static int EnemyScratchMayAttackPlayer(sfObj *obj)
{
    if (!is_scratch(obj) && EnemyScratchCheckAttackInfo(obj)) return 0;
    return EnemyMayAttackPlayer(ENEMY_PLAYER_TYPE_PLAYER);
}

/* Tells all within 6 m that it reaches for him, for five seconds. A SCRATCH is alone, so only it hears that itself, and does not seize him again so
   soon. */
static void EnemyScratchSetAttackInfo(sfObj *obj)
{
    EnemyCommunicationSet(obj, ENEMY_KIND_SCRATCH, ENEMY_COM_ATTACK, EnemyObjTargetPos(obj), METER(6.0f), 5.0f);
}

// XBOX 0x000bfb50 PC 0x004bb2b0
static int EnemyScratchCheckAttackInfo(sfObj *obj)
{
    return EnemyCommunicationSearch(ENEMY_KIND_SCRATCH, ENEMY_COM_ATTACK, EnemyObjTargetPos(obj)) != 0;
}

static int sound_scr[4] = { SE_SCR_SMALL, SE_SCR_DIE, SE_SCR_DAMAGE, SE_SCR_DAMAGE_L };                 /* by `type` below */
static int sound_det[4] = { SE_NURSE_SMALL, SE_NURSE_DIE, SE_NURSE_DAMAGE, SE_NURSE_DAMAGE_L };

/* The cry for a hit. type is an EN_DAMAGE_SOUND_... first and then becomes an SCR_CRY_...; QUIET and SHOT are the same in both. */
// XBOX 0x000bfb70 PC 0x004bb2d0
static void EnemyScratchDamageSoundCall(sfObj *obj, EnemyBattleDamage *bd)
{
    int sd;
    int type;

    type = EnemyBattleDamageSoundType(bd->kind);
    if (type != EN_DAMAGE_SOUND_QUIET) {
        if (EnemyBattleHP(obj) <= 0.0f) type = SCR_CRY_DIE;
        else if (type != EN_DAMAGE_SOUND_SHOT) type = SCR_CRY_HIT;
    }
    sd = is_scratch(obj) ? sound_scr[type] : sound_det[type];
    switch (type) {
    case SCR_CRY_QUIET: EnemySoundCallTR(obj, sd, 1.0f); break;
    case SCR_CRY_HIT: EnemySoundCallFinishT(obj, sd); break;
    default: EnemySoundCallT(obj, sd); break;
    }
}

/* It leaves the building's scene 3. It is not gone: it can come after the player in scenes 8, 16 and 22, and here again once EVENT_SCR_MAY_STAY is
   set (EnemyManageMayAppearGhost). */
static void EnemyScratchLeft(sfObj *obj)
{
    EVENT_FLAG_ON(EVENT_SCR_LEFT);
    EnemyObjCommitSuicide(obj);
}

/* Starts the animation for a hit and returns the sub step of EnemyScratchControlDamage that goes with it. dir: the direction of the hit in the
   enemy's own axes; z above 0: from behind. down: 1: it falls (not from the spray). */
// XBOX 0x000bfc00 PC 0x004bb360
static int damage_anime_set(sfObj *obj, EnemyBattleDamage *bd, float *dir, int down)
{
    EnemyScratchWork *ew;
    int motion;
    int nextstep;

    ew = EnemyObjWork(obj);
    if (bd->type == BDT_STUNGUN && !is_scratch(obj)) motion = dir[2] <= 0.0f ? EN_BDANM_XXC1 : EN_BDANM_XXC2;
    else motion = EnemyBattleDamageAnime(bd->type, dir, down);
    switch (motion) {
    case EN_BDANM_XXP1: case EN_BDANM_XXS1: case EN_BDANM_XXG1: case EN_BDANM_XXC2:
        ew->falling_direction = SCR_LIES_ON_BACK;
        break;
    case EN_BDANM_XXP2: case EN_BDANM_XXP3: case EN_BDANM_XXS2: case EN_BDANM_XXG2: case EN_BDANM_XXC1:
        ew->falling_direction = SCR_LIES_ON_FACE;
        break;
    default:
        ew->falling_direction = dir[2] >= 0.0f ? SCR_LIES_ON_FACE : SCR_LIES_ON_BACK;
        break;
    }

    if (motion != EN_BDANM_EXTRA) {
        if (motion == EN_BDANM_DMC) {
            nextstep = DAMAGE_CHAINSAW;
            ew->timer = 0.0f;
        } else if (EnemyBattleAnimeIsDown(motion)) {
            nextstep = DAMAGE_FALL;
        } else {
            nextstep = DAMAGE_STAND;
        }
        motion += EN_SCR_ANM_DMH1;
    } else if (bd->kind == BAK_PLAYER_SPRAY) {
        if (is_scratch(obj)) {
            ew->timer = 0.0f;
            EnemyAnimeStop(obj);
            EnemyEffectActiveAfterimageAnimeStop(ew->aai_obj);
            return DAMAGE_SPRAY;
        }
        motion = dir[2] <= 0.0f ? EN_SCR_ANM_DMH1 : EN_SCR_ANM_DMH2;
        nextstep = DAMAGE_SPRAY_NURSE;
    } else {
        motion = dir[2] <= 0.0f ? EN_SCR_ANM_DMH1 : EN_SCR_ANM_DMH2;
        nextstep = DAMAGE_STAND;
    }

    EnemyScratchAnimeSet(obj, motion);
    return nextstep;
}

/* ---------------------------------------------------------------- what registered events do. EnemyObjCheckAndSetStepChangeFlag returns 1 if
   something else has changed the step in this frame already: then they leave it alone */

/* Hit again while it still reacts to the last hit (compare EnemyScratchControlDamage). When the chainsaw gets a SCRATCH once more just after it has
   stopped shaking, it may warp away: never on easy, half of the time on normal, more often on hard. One that stands still in the spray only loses
   health. */
// XBOX 0x000bfd90 PC 0x004bb510
static void EnemyEDScratchAdditionalDamage(void *obj, int result)
{
    EnemyScratchWork *ew;
    EnemyBattleDamage bd;
    sgVec4 dir;
    int d;
    int level;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    if (is_scratch(obj) && BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT) bd.damage = EnemyBattleMaxHP(obj);
    d = EnemyBattleReduceHP(obj, bd.damage) <= 0.0f;
    EnemyScratchDamageSoundCall(obj, &bd);
    sgVector3Scale(dir, bd.dir, bd.shock);
    sgVector3Add(ew->hitback, ew->hitback, dir);
    if (!EnemyObjCheckAndSetStepChangeFlag(obj) && EnemyObjStep(obj) == EN_SCR_STEP_DAMAGE && EnemyObjSubStep(obj) != DAMAGE_SPRAY) {
        if (EnemyObjSubStep(obj) == DAMAGE_CHAINSAW) {
            ew->timer = 0.0f;
        } else if (is_scratch(obj) && EnemyObjAnimeNum(obj) == EN_SCR_ANM_DMCB && (bd.type == BDT_CHAINSAW || bd.type == BDT_CHAINSAW_ST) &&
                   itof(level = EnemyActionLevelNow()) * sgMathRandF() > 1.0f) {
            EnemyObjSetSubStep(obj, DAMAGE_WARP);
        } else {
            sgVec4 rrot;
            sgQuatConjugate(rrot, EnemyObjCharaRot(obj));
            sgQuatMulVector(dir, rrot, bd.dir);
            EnemyObjSetSubStep(obj, damage_anime_set(obj, &bd, dir, d));
            if (EnemyObjSubStep(obj) == DAMAGE_FALL && EnemyClCheckStairs(EnemyObjTargetPos(obj), 0)) EnemyObjSetSubStep(obj, DAMAGE_FALL_STAIRS);
        }
    }
}

/* Hit while it warps or fades: it loses health and is pushed half as hard. */
// XBOX 0x000bff60 PC 0x004bb700
static void EnemyEDScratchAdditionalDamageSA(void *obj, int result)
{
    EnemyScratchWork *ew;
    EnemyBattleDamage bd;
    sgVec4 dir;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    if (is_scratch(obj) && BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT) bd.damage = EnemyBattleMaxHP(obj);
    EnemyBattleReduceHP(obj, bd.damage);
    EnemyBattleHitSoundCall(obj, bd.kind);
    sgVector3Scale(dir, bd.dir, bd.shock * 0.5f);
    sgVector3Add(ew->hitback, ew->hitback, dir);
}

/* Hit while it lies. A finishing attack, or a silver bullet at a SCRATCH, takes all its health. With some health left, the time it is still to lie is
   halved, and up to ten seconds are added. Without: less than 25 seconds become 30, for a NURSE too; from there on a SCRATCH lies for 5 seconds
   longer, and for a NURSE it becomes 2 to 5. A NURSE is finished off by the second finishing attack. */
// XBOX 0x000c0000 PC 0x004bb7b0
static void EnemyEDScratchAdditionalDamageDown(void *obj, int result)
{
    EnemyScratchWork *ew;
    EnemyBattleDamage bd;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    if ((is_scratch(obj) && BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT) || BattleAttackIsFinish(bd.kind)) {
        ew->finish_count++;
        bd.damage = EnemyBattleMaxHP(obj);
    }
    EnemyBattleReduceHP(obj, bd.damage);
    EnemyScratchDamageSoundCall(obj, &bd);
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    EnemyScratchAnimeSet(obj, ew->falling_direction + EN_SCR_ANM_ROTU);
    if (EnemyBattleHP(obj) <= 0.0f) {
        if (EnemyGhostCommonDownTimer(obj) < 25.0f) EnemyGhostCommonSetDownTimer(obj, 30.0f);
        else if (is_scratch(obj)) EnemyGhostCommonAddDownTimer(obj, 5.0f);
        else EnemyGhostCommonSetDownTimer(obj, sgMathRandF() * 3.0f + 2.0f);
    } else {
        EnemyGhostCommonSetDownTimer(obj, EnemyGhostCommonDownTimer(obj) * 0.5f + sgMathRandF() * 10.0f);
    }
    if (!is_scratch(obj) && ew->finish_count >= 2) EnemyGhostCommonSetDownTimer(obj, 0.0f);
}

/* The player has begun to pin it down; the sword goes in later (PlayerSwordStatMain). Never a NURSE: EnemyGhostFinish takes only ghosts. */
// XBOX 0x000c0150 PC 0x004bb900
static void EnemyEDScratchFinish(void *obj, int result)
{
    EnemyObjWork(obj);
    EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
    EnemyEffectSetBloodPool(EnemyObjCharaPos(obj), EnemyObjCharaScale(obj) * METER(0.7f));
    EnemyObjCheckAndSetStepChangeFlag(obj);
    EnemyObjSetStep(obj, EN_SCR_STEP_FINISHED);
    EnemyObjSetSubStep(obj, FINISHED_NOW);
}

/* It has got up. If it had no health left it gets half of it back; else a part, a quarter at most, the less the higher down_count is. Nothing
   while something holy is still working on it. */
// XBOX 0x000c01b0 PC 0x004bb960
static void EnemyEDScratchRevival(void *obj, int result)
{
    EnemyScratchWork *ew = EnemyObjWork(obj);

    ew->down_count++;
    if (EnemyBattleGetExorcismDamage(obj) <= 0.0f) {
        if (EnemyBattleHP(obj) <= 0.0f) {
            ew->down_count /= 2;
            EnemyBattleAddHP(obj, EnemyBattleMaxHP(obj) * 0.5f);
        } else {
            EnemyBattleAddHP(obj, EnemyBattleMaxHP(obj) * (1.0f / ((float)ew->down_count + 3.0f)));
        }
    }
    set_center_height(obj);
    set_hit(obj);
    EnemyObjSetTargetHeight(obj, METER(1.2f));
    EnemyGhostIgnoreFinishAndRemove(obj);
    EnemyObjSetStep(obj, EN_SCR_STEP_CHASE);
}

/* ---------------------------------------------------------------- NURSE */

/* As EnemyScratchConstruct. She has no afterimage; the functions for it do nothing with aai_obj 0. */
// XBOX 0x000c42a0 PC 0x004bf9f0
void EnemyNurseConstruct(sfObj *obj)
{
    EnemyScratchWork *ew;
    EnemyManageEntryType etype;
    int sf;                                             /* 1: no memory */
    sfObj *tobj;

    EnemyObjConstruct(obj, ENEMY_KIND_NURSE);
    tobj = EnemyControlSearchObjID(EnemyObjID(obj));
    if (tobj && EnemyObjCondition(tobj) != ENEMY_CONDITION_ERASE) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }

    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL ||
        etype == ENEMY_MANAGE_ENTRY_TYPE_FLAG_WAIT || etype == ENEMY_MANAGE_ENTRY_TYPE_ANOTHER_SCENE) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }

    EnemyObjSetCharaScale(obj, 1.2f);
    EnemyObjCharaConstruct(obj, 0, 0);
    EnemyObjSetParameterType(obj, EN_SCR_PARAM_NURSE);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyScratchWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_NURSE, 0), EnemyParameterEndurance(ENEMY_KIND_NURSE, 0));
    set_center_height(obj);
    EnemyObjSetTargetHeight(obj, METER(1.2f));
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_HEAVY, EN_CL_TYPE_NORMAL_H, METER(0.3f));
    EnemyClMovePartSetParent(obj, EnemyObjGetCharaBone(obj, SCR_BONE_BODY));
    set_hit(obj);
    sf = !EnemyAnimeConstruct(obj, EN_SCR_ANM_NT);
    ew->player_check = EnemySenseDataWorkGet();
    ew->rw_work = EnemyRwWorkAllocate(obj);
    ew->fm_work = EnemyFmWorkAllocate(obj);
    EnemyControlEntry(obj);
    sf |= !EnemyGhostCommonWorkConstruct(obj, -1);
    if (sf || !ew->player_check) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
        EnemyObjCommitSuicide(obj);
        return;
    }

    EnemyGhostCommonSetFloatParameter(obj, &scratch_float_parameter);
    ew->aai_obj = 0;
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) {
        EnemyNurseDataExtract(obj);
        switch (EnemyObjCondition(obj)) {
        case ENEMY_CONDITION_DEAD:
            EnemyObjSetStep(obj, EN_SCR_STEP_DEAD);
            break;
        default:
            if (EnemyMeasureTargetDistSq(EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER), EnemyObjCharaPos(obj)) < 600.0f * 600.0f) {
                EnemyObjCharaSetDefaultPos(obj);        /* within 3 m of him: back to where the scene has placed her */
            }
            break;
        }
    }

    ew->down_count = 0;
    EnemyObjSetMode(obj, EN_SCR_MODE_NORMAL);
    ew->move_timer_calc1 = 0.5f;
    ew->move_timer_calc2 = 0.0f;
    ew->anime_speed = anime_speed[EnemyActionLevelNow()];
    ew->anime_speed_add = 0.0f;
    EnemyObjFlagSet(obj, ENEMY_FLAG_BLOOD_ENABLE);
}

// XBOX 0x000c5b80 PC 0x004c1340
void EnemyNurseHandle(sfObj *obj)
{
    EnemyScratchHandle(obj);
}

/* Draws nothing: see EnemyScratchDraw. */
// XBOX 0x000be210 PC 0x004ad280
void EnemyNurseDraw(sfObj *obj)
{
    if (EnemyCheckConditionForDraw(obj)) EnemyGhostCommonDraw(obj);
}

/* If the player leaves while she lies there without health, she is dead when he comes back. BUG (original): such a kill does not count in the result;
   only EnemyScratchControlDown counts it. */
// XBOX 0x000c44d0 PC 0x004bfc10
void EnemyNurseDestruct(sfObj *obj)
{
    EnemyScratchWork *ew;

    EnemySystemPrepare();
    ew = EnemyObjWork(obj);
    if (EnemyBattleHP(obj) <= 0.0f) {
        if (EnemyAnimeIsLoop(obj)) EnemyObjSetAnimeNum(obj, ew->falling_direction + EN_SCR_ANM_ROTU);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
    }
    EnemyNurseDataPreserve(obj);
    EnemyGhostCommonWorkDestruct(obj);
    EnemySenseDataWorkFree(ew->player_check);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

/* Remembers her: besides what all enemies keep, only her health. */
// XBOX 0x000c02a0 PC 0x004bba40
void EnemyNurseDataPreserve(sfObj *obj)
{
    EnemyManageDataOne *pe;

    if (EnemyObjCondition(obj) == ENEMY_CONDITION_ERASE) return;
    EnemyObjWork(obj);
    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
    pe->hp = EnemyBattleHP(obj);
}

// XBOX 0x000c02e0 PC 0x004bba80
void EnemyNurseDataExtract(sfObj *obj)
{
    EnemyManageDataOne *pe;
    EnemyScratchAnime anime;
    float t;

    EnemyObjWork(obj);
    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    t = pe->hp;
    EnemyBattleResetHP(obj, t);
    anime = pe->anime;
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) {
        EnemyAnimeSetForce(obj, anime);
        EnemyAnimeSetFrame(obj, -1);
        EnemyAnimeProcess(obj);
    }
    EnemyManageDataEraseDirect(pe);
    EnemyObjSetStep(obj, EN_SCR_STEP_INIT);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
