/* sh4/game/enemy/pickgirl/en_pickgirl.c: PICKGIRL, the ghost with the long hair, Cynthia Velasquez (EnemyObjType 0), and type 1, another ghost
   without that hair. What all ghosts have in common is told at the top of en_ghost.h.

   Like the ordinary ghost (en_multi.c) she floats about (WANDER), follows the player as soon as she notices him (CHASE), through walls too, and
   seizes him by the heart (ATTACK). What only she does:
   - With her hair she faces him and comes nearer (CONFRONT). Whoever is touched by it is drawn to her and bitten (CAPTURE); if the bite misses and he
     has his back to her, she seizes him by hand (CAPTURE2).
   - On the floor she crawls (CRAWL, CRAWL_CHASE): sometimes of her own accord, and type 0 as a rule after a fall. Close to him she gets up and
     bites (CAPTURE3). Type 0 can also creep along lying (TREPANG).
   - If he stands in her hair while she lies or crawls she gets up and bites him (check_hit_hair).

   EnemyPickgirlHandle is called in every frame and runs one step from pickgirl_jump_table (EnemyPickgirlStep). What can interrupt a step (she
   sees him, is hit, an animation ends) is registered with en_eventdrive.c in each frame and tested before the next one: the functions
   EnemyEDPickgirl...; only candles and the medallion change it directly (EnemyPickgirlCheckExorcismDamage). */
#include "gamemain.h"           /* GAME_STAGE_... */
#include "en_pickgirl.h"
#include "en_hit_effect.h"

/* sounds */
#define SE_PICKGIRL_APPEAR  0xebbe
#define SE_PICKGIRL_HIT     0xebbf
#define SE_PICKGIRL_HIT_S   0xebc4                      /* for damage that has no sound of its own, like the spray's, and when a
                                                           candle or the medallion strikes her down */
#define SE_PICKGIRL_WALL    0xefa8                      /* from here on: sounds that the code stops itself */
#define SE_PICKGIRL_SEIZE   0xefaa
#define SE_PICKGIRL_PINNED  0xefab

/* bones */
enum { PICKGIRL_BONE_BODY = 8, PICKGIRL_BONE_CHEST = 9, PICKGIRL_BONE_HEAD = 0xb, PICKGIRL_BONE_HAND = 0x10 };

#define NORMAL_HEIGHT METER(-1.3f)                      /* her middle floats this high above the floor; y points down */
#define CRAWL_SIZE 80.0f                                /* 40 cm: radius of the ball she bumps into others with while she crawls; also how high her
                                                           middle is then. Else the ball has METER(0.3f) */

/* EnemyObjSubStep of her steps, each named after its step (but THROUGH_WALL, CHASE_IN_WALL and APPEAR_FROM_WALL: the sub steps of
   en_ghost_common_control.c) */
#define WANDER_CHOOSE   1                               /* chooses where to go */
#define WANDER_GO       2
#define WANDER_STAY     3                               /* stays where she is for a while */
#define WANDER_LIE_DOWN 4                               /* then CRAWL */
#define CHASE_GO        1
#define ATTACK_REACH    1                               /* reaches out. ATTACK_...: of CAPTURE2 too, and all but REACH of CAPTURE */
#define ATTACK_HOLD     2                               /* holds him, until he gets free */
#define ATTACK_LET_GO   3
#define ATTACK_MISSED   4
#define CAPTURE_BITE    1                               /* CAPTURE3 goes on with it */
#define CONFRONT_NEAR   1                               /* comes nearer */
#define VACANT_FLOAT    1
#define CRAWL_CHOOSE    1                               /* chooses where to go */
#define CRAWL_GO        2
#define CRAWL_STOP      3                               /* for a while */
#define CRAWL_GET_UP    4                               /* then WANDER */
#define CRAWL_CHASE_GO     1
#define CRAWL_CHASE_GET_UP 2                            /* then CHASE */
#define CAPTURE3_GET_UP 1
#define TREPANG_CHOOSE  1                               /* chooses where to go */
#define TREPANG_GO      2
#define TREPANG_GET_UP  3
#define DAMAGE_STAY     1                               /* stays up */
#define DAMAGE_FALL     2
#define DAMAGE_CHAINSAW 3
#define DAMAGE_SPRAY    4
#define DOWN_LIE        1
#define DOWN_STIR       2
#define DOWN_RISE       3                               /* too late for the sword */
#define DOWN_GET_UP     4
#define DOWN_REMEMBERED 98                              /* these two begin the step: she lay here already ... */
#define DOWN_RELEASED   99                              /* ... or the sword has been pulled out */
#define RISE_GET_UP     1
#define EXORCISM_FALL   1
#define EXORCISM_LIE    2
#define EXORCISM_RISE   3
#define EXORCISM_GET_UP 4
#define CRAWL_DAMAGE_GO_ON  1                           /* these three: after the animation of the hit she crawls on, */
#define CRAWL_DAMAGE_GET_UP 2                           /* ... gets up and bites him, */
#define CRAWL_DAMAGE_DOWN   3                           /* ... or stays down. GET_UP and DOWN begin half a second before its end */
#define FINISHED_WRITHE 1                               /* writhes, or has begun to lie there */
#define FINISHED_LIE    2
#define FINISHED_BEFORE 3                               /* a second after NOW she writhes for the first time */
#define FINISHED_NOW    99                              /* begins the step: he has just begun to pin her down. With ENEMY_SUB_STEP_BEGIN she
                                                           is found like that */
#define WAIT_LOOK       1                               /* until he is near */

static int check_event_flag(void);
static void EnemyPickgirlAnimeChangeHook(sfObj *obj);
static void EnemyPickgirlAnimeUpdateHook(sfObj *obj);
static void EnemyPickgirlAnimeSet(sfObj *obj, int anime);
static void EnemyPickgirlMoveSpeedControl(sfObj *obj);
static void EnemyPickgirlSetHeight(sfObj *obj, float height);
static void EnemyPickgirlHeadControl(sfObj *obj);
static void EnemyPickgirlHeadControlStart(sfObj *obj);
static void EnemyPickgirlHeadControlStop(sfObj *obj);
static void EnemyPickgirlIgnoreHairTarget(sfObj *obj);
static void EnemyPickgirlIgnoreHairTargetSlow(sfObj *obj);
static void EnemyPickgirlRecover(sfObj *obj);
static void EnemyPickgirlControl(sfObj *obj);
static void EnemyPickgirlControlInit(sfObj *obj);
static void EnemyPickgirlControlWander(sfObj *obj);
static void EnemyPickgirlControlChase(sfObj *obj);
static void EnemyPickgirlControlAttack(sfObj *obj);
static int set_confront_target(sfObj *obj);
static void EnemyPickgirlControlConfront(sfObj *obj);
static void EnemyPickgirlControlCapture(sfObj *obj);
static void EnemyPickgirlControlCapture2(sfObj *obj);
static void EnemyPickgirlControlVacant(sfObj *obj);
static int check_hit_hair(sfObj *obj);
static void EnemyPickgirlControlCrawl(sfObj *obj);
static void EnemyPickgirlControlCrawlChase(sfObj *obj);
static void EnemyPickgirlControlCapture3(sfObj *obj);
static void EnemyPickgirlControlTrepang(sfObj *obj);
static void EnemyPickgirlControlThroughWall(sfObj *obj);
static void EnemyPickgirlControlChaseInWall(sfObj *obj);
static void EnemyPickgirlControlAppearFromWall(sfObj *obj);
static int set_damage_anime(sfObj *obj, EnemyBattleDamage *bd, float dir, int down);
static void EnemyPickgirlControlDamage(sfObj *obj);
static void EnemyPickgirlControlDown(sfObj *obj);
static void EnemyPickgirlControlRise(sfObj *obj);
static void EnemyPickgirlControlExorcismDown(sfObj *obj);
static void EnemyPickgirlControlCrawlDamage(sfObj *obj);
static void EnemyPickgirlControlFinished(sfObj *obj);
static void EnemyPickgirlControlEvent(sfObj *obj);
static void EnemyPickgirlControlWait(sfObj *obj);
static void EnemyPickgirlControlFlagWait(sfObj *obj);
static void EnemyPickgirlSetExtentDamage(sfObj *obj);
static void EnemyPickgirlCheckExorcismDamage(sfObj *obj);
static void EnemyPickgirlSetEventPlayerCheck(sfObj *obj);
static void EnemyPickgirlSetEventAttackCheck(sfObj *obj);
static void EnemyPickgirlSetEventDamageCheck(sfObj *obj);
static void EnemyEDPickgirlWanderResetTarget(void *obj, int result);
static void EnemyEDPickgirlCrawlResetTarget(void *obj, int result);
static void EnemyEDPickgirlMissingInChase(void *obj, int result);
static void EnemyEDPickgirlAttackStep1(void *obj, int result);
static void EnemyEDPickgirlAttack2Step1(void *obj, int result);
static void EnemyEDPickgirlAttackEnd(void *obj, int result);
static void EnemyEDPickgirlAttackEnd2(void *obj, int result);
static void EnemyEDPickgirlAttackEnd3(void *obj, int result);
static void EnemyEDPickgirlAdditionalDamage(void *obj, int result);
static void EnemyEDPickgirlAdditionalDamageDown(void *obj, int result);
static void EnemyEDPickgirlFinish(void *obj, int result);
static void EnemyEDPickgirlRevival(void *obj, int result);
static void EnemyPickgirlToCapture(sfObj *obj);
static void EnemyPickgirlRiseFromCrawl(sfObj *obj);

static sgVec4 bite_pos = { 0.0f, -300.0f, 60.0f, 0.0f };                    /* her mouth, from the place she stands at: there she holds his heart */
static EnemyEffectStickyBone pickgirl_sticky_bone[32] = {                   /* two threads from each of sixteen bones */
    { 1, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 1, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT },
    { 2, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 2, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT },
    { 3, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 3, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT },
    { 5, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 5, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT },
    { 6, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 6, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT },
    { 8, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 8, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT },
    { 9, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 9, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT },
    { 0xb, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 0xb, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT },
    { 0xc, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 0xc, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT },
    { 0xd, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 0xd, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT },
    { 0xe, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 0xe, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT },
    { 0x10, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 0x10, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT },
    { 0x11, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 0x11, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT },
    { 0x12, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 0x12, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT },
    { 0x13, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 0x13, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT },
    { 0x15, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }, { 0x15, { 0, 0, 0 }, 0, EN_STRING_UPRIGHT }
};
static EnemyGhostFeetParameter pickgirl_feet = {
    { 0x57, 0x58 }, { 7, 4 }, { 0x24, 0x1e }, 8,
    { 160.0f, 12.0f, 20.0f, PI / 3, PI / 3, PI / 6, PI * 5 / 9, 80.0f, 20.0f, 60.0f, 0.5f, 0.05f, 200.0f }
};
static EnemyGhostStainParameter pickgirl_stain_parameter = { 100.0f, 180.0f, 3.0f, 1.0f, 2.0f, 6.0f, 1.0f };
static EnemyGhostFloatParameter pickgirl_float_parameter = {
    METER(0.6f), METER(0.3f), 100.0f, 100.0f, 200.0f, 2.0f, 1.0f, 0.005f, 0.98f
};
static EnemyGhostWallThroughParameter pickgirl_through_parameter = {        /* in these three move_speed is set when they are used */
    EN_GIRL_ANM_WPS, 0.0f, PI, 400.0f, 300.0f, 300.0f, SE_PICKGIRL_WALL
};
static EnemyGhostInWallParameter pickgirl_in_wall_parameter = { 0.6f, 0.005f, 0.1f, 0.0f, METER(5.0f), METER(2.0f), METER(0.3f) };
static EnemyGhostAppearFromWallParameter pickgirl_appear_parameter = {
    EN_GIRL_ANM_WO1, GHOST_ANIME_IN_PLACE, EN_GIRL_ANM_NT, 1, 0.0f, 100.0f, 100.0f, 400.0f, 300.0f, 0.1f, NORMAL_HEIGHT, 75,
    SE_PICKGIRL_WALL
};
static const EnemyRwMotion rw_wlks = {                                      /* crawling: the foot that stands still carries her forwards */
    0x5a, 0x59, 1.0f, { { 40, EN_RW_RIGHT_FOOT }, { 0x7fff, EN_RW_LEFT_FOOT } }
};
/* in the order of EnemyPickgirlStep */
static void (*pickgirl_jump_table[24])(sfObj *) = {
    EnemyPickgirlControlInit, EnemyPickgirlControlWander, EnemyPickgirlControlChase, EnemyPickgirlControlAttack, EnemyPickgirlControlConfront,
    EnemyPickgirlControlCapture, EnemyPickgirlControlCapture2, EnemyPickgirlControlVacant, EnemyPickgirlControlCrawl,
    EnemyPickgirlControlCrawlChase, EnemyPickgirlControlCapture3, EnemyPickgirlControlTrepang, EnemyPickgirlControlThroughWall,
    EnemyPickgirlControlChaseInWall, EnemyPickgirlControlAppearFromWall, EnemyPickgirlControlDamage, EnemyPickgirlControlDown,
    EnemyPickgirlControlRise, EnemyPickgirlControlExorcismDown, EnemyPickgirlControlCrawlDamage, EnemyPickgirlControlFinished,
    EnemyPickgirlControlEvent, EnemyPickgirlControlWait, EnemyPickgirlControlFlagWait
};

/* Returns 1 if the one with ENEMY_STATUS_EVENT_1 may come. She stands only in scene 20 of the subway, so the building is never asked for. */
// XBOX 0x000b7440 PC 0x004b2cb0
static int check_event_flag(void)
{
    if (EnemyNowStage() == GAME_STAGE_BUILDING) return EVENT_FLAG_CHECK(EVENT_BUILDING_GHOSTS) != 0;
    return EVENT_FLAG_CHECK(EVENT_SB20_DEMO_OVER) != 0;
}

/* For the two scenes of the subway where she waits for the player (14 and 22 of the second half, ENEMY_STATUS_EVENT_2): if the game remembers her
   from anywhere else she is forgotten, so that she waits here again. Not if she is pinned down. */
static void appear_check_sb(sfObj *obj)
{
    EnemyManageDataOne *pe;
    int dscene;

    pe = EnemyManageDataAddress(EnemyObjID(obj));
    if (!pe) return;
    if (pe->condition == ENEMY_CONDITION_DEAD) return;
    dscene = pe->scene;
    if (pe->stage == GAME_STAGE_SUBWAY && (dscene == SCENE_SB14_TRAIN || dscene == SCENE_SB22_TRAIN_MOVED)) return;
    EnemyManageDataEraseDirect(pe);
}

/* Makes her, unless she may not be here now, and chooses how she begins: as the game remembers her, or as the scene has placed her. */
// XBOX 0x000b9ff0 PC 0x004b58c0
void EnemyPickgirlConstruct(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    EnemyManageEntryType etype;
    int type, sf;
    sfObj *tobj;
    EnemyManageDataOne *pe;

    EnemyObjConstruct(obj, ENEMY_KIND_PICKGIRL);
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_2) appear_check_sb(obj);
    /* not if he comes in at that end of the scene (EnemyManageMayAppearGhost has the same rule) */
    if (EnemyNowStage() == GAME_STAGE_SUBWAY && EnemyNowScene() == SCENE_SB03_TOILETS && EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER)[2] < 150.0f) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    EnemyGhostCommonCheckEnterStage(obj);
    tobj = EnemyControlSearchObjID(EnemyObjID(obj));
    if (tobj && EnemyObjCondition(tobj) != ENEMY_CONDITION_ERASE) {         /* she is here already */
        EnemyObjCommitSuicideDirect(obj);
        return;
    }

    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL ||
        etype == ENEMY_MANAGE_ENTRY_TYPE_ANOTHER_SCENE) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    type = EnemyObjType(obj);
    if (type == PICKGIRL_TYPE_CYNTHIA && !EVENT_FLAG_CHECK(EVENT_SB20_DEMO_OVER) && EnemyNowScene() != SCENE_SB20_TURNSTILES_LATE) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }

    EnemyObjCharaConstruct(obj, type, type);
    EnemyObjSetParameterType(obj, type);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyPickgirlWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_PICKGIRL, type), EnemyParameterEndurance(ENEMY_KIND_PICKGIRL, type));
    EnemyObjSetCenterHeight(obj, METER(1.0f));
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_MIDDLE, EN_CL_TYPE_NORMAL, METER(0.3f));
    /* part 0 is where she can be hit; EN_CL_TTYPE_THROUGH switches that off while she is inside a wall or not there yet */
    EnemyClPartSetSphereFollowBone(obj, 0, PICKGIRL_BONE_CHEST, sg_vector_zero, METER(0.5f), EN_CL_TTYPE_ENEMY_TARGET);
    sf = !EnemyAnimeConstruct(obj, EN_GIRL_ANM_NT);
    ew->player_check = EnemySenseDataWorkGet();
    ew->player_check2 = EnemySenseDataWorkGet();
    ew->rw_work = EnemyRwWorkAllocate(obj);
    EnemyControlEntry(obj);
    sf |= !EnemyGhostCommonWorkConstruct(obj, PICKGIRL_BONE_BODY);
    if (sf || !ew->player_check || !ew->player_check2) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
        EnemyObjCommitSuicide(obj);
        return;
    }
    if (type == PICKGIRL_TYPE_CYNTHIA) {    /* type 1 has no hair: its hair_work stays 0, and the functions of the hair do nothing */
        ew->hair_work = EnemyPickgirlHairMakeWork(obj);
        if (!ew->hair_work) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
            EnemyObjCommitSuicide(obj);
            return;
        }
    }
    EnemyGhostCommonStickyInit(obj, pickgirl_sticky_bone, 32);
    EnemyGhostCommonFeetInit(obj, &pickgirl_feet);
    EnemyGhostCommonStainSetParameter(obj, &pickgirl_stain_parameter);
    EnemyGhostCommonSetFloatParameter(obj, &pickgirl_float_parameter);
    ew->animechange_hook = EnemyObjHookWorkAllocate(obj);
    ew->animeupdate_hook = EnemyObjHookWorkAllocate(obj);
    EnemyObjEntryAnimeChangeHook(obj, ew->animechange_hook, EnemyPickgirlAnimeChangeHook);
    EnemyObjEntryAnimeUpdateHook(obj, ew->animeupdate_hook, EnemyPickgirlAnimeUpdateHook);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);

    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) {
        EnemyPickgirlDataExtract(obj);
        switch (EnemyObjCondition(obj)) {
        case ENEMY_CONDITION_DEAD:
            EnemyObjSetStep(obj, PICKGIRL_STEP_FINISHED);
            goto end;
        case ENEMY_CONDITION_DYING:
            EnemyObjSetStep(obj, PICKGIRL_STEP_DOWN);
            EnemyObjSetSubStep(obj, DOWN_REMEMBERED);
            goto end;
        }
        /* she would be within 3 m of him: she begins inside the wall instead */
        if (EnemyMeasureTargetDistSq(EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER), EnemyObjCharaPos(obj)) < 600.0f * 600.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
            EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
            EnemyObjSetStep(obj, PICKGIRL_STEP_CHASE_IN_WALL);
            goto end;
        }
    } else if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_2) {
        EnemyObjSetStep(obj, PICKGIRL_STEP_WAIT);
        goto end;
    }
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_1 && !check_event_flag()) {      /* not there yet */
        EnemyObjSetCondition(obj, ENEMY_CONDITION_EVENT);
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyControlLeave(obj);
        EnemyObjSetStep(obj, PICKGIRL_STEP_EVENT);
    } else if ((EnemyObjFirstStatus(obj) & ENEMY_PLACE_MASK) == ENEMY_PLACE_WAIT) {       /* never: no scene places her so */
        EnemyObjSetStep(obj, PICKGIRL_STEP_WAIT);
    } else if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_ANOTHERSCENE || EnemyClCheckInWall(EnemyObjCharaCenterPos(obj))) {
        /* she has come after him from another scene, or her place is inside a wall */
        EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyObjSetStep(obj, PICKGIRL_STEP_CHASE_IN_WALL);
    }
end:
    ew->swing_speed = 0.0f;
    ew->attack_success = 0;
    ew->down_count = 0;
    ew->sound_timer = sgMathRandF() * 10.0f;
    EnemyPickgirlHairReset(ew->hair_work);
    EnemyObjFlagSet(obj, ENEMY_FLAG_BLOOD_ENABLE);

    /* she may not be here yet (EnemyManageEntry): waits unseen. One that is pinned down is taken away instead */
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_FLAG_WAIT) {
        pe = EnemyManageDataAddress(EnemyObjID(obj));
        if (pe) {
            if (pe->condition == ENEMY_CONDITION_DEAD) {
                EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
                EnemyObjCommitSuicide(obj);
            } else {
                EnemyPickgirlDataExtract(obj);
                EnemyObjSetCondition(obj, ENEMY_CONDITION_FLAGWAIT);
            }
        } else {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_FLAGWAIT);
        }
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyObjSetStep(obj, PICKGIRL_STEP_FLAG_WAIT);
    }
}

// XBOX 0x000bcf50 PC 0x004b8700
void EnemyPickgirlHandle(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float *pos;

    EnemyObjCommonHandle(obj);
    EnemyPickgirlControl(obj);
    EnemyGhostCommonHeightControl(obj);
    EnemyPickgirlHeadControl(obj);
    EnemyAnimeProcess(obj);
    if (EnemySetLightingOffByFloor(obj)) EnemySetLightingOffBySphereHit(obj, METER(0.9f));
    if (EnemyNowStage() == GAME_STAGE_SUBWAY && EnemyNowScene() == SCENE_SB03_TOILETS) {     /* at one end of this scene she gets no light */
        pos = EnemyObjCharaPos(obj);
        if (pos[2] < 500.0f) sfCharacterSetLightingOff(EnemyObjChara(obj), 1);
    }
    EnemyClExecMoveCenter(obj);
    EnemyGhostCommonHandle(obj);
    ew = EnemyObjWork(obj);
    EnemyPickgirlHairMove(ew->hair_work);
    EnemySystemPutAway();
    /* EVENT: she waits for the demo and is not there yet */
    if (EnemyCheckConditionForDraw(obj) && EnemyObjCondition(obj) != ENEMY_CONDITION_EVENT) {
        EnemyGhostCommonDrawCharacter(obj);
        EnemyPickgirlHairDraw(ew->hair_work);
    } else {
        EnemyObjCharaErase(obj);
        EnemyPickgirlHairHidden(ew->hair_work);
    }
}

/* Draws only the threads to the wall: see EnemyGhostCommonDraw. */
// XBOX 0x000b7470 PC 0x004b2ce0
void EnemyPickgirlDraw(sfObj *obj)
{
    if (EnemyCheckConditionForDraw(obj) && EnemyObjCondition(obj) != ENEMY_CONDITION_EVENT) EnemyGhostCommonDraw(obj);
}

// XBOX 0x000ba480 PC 0x004b5d60
void EnemyPickgirlDestruct(sfObj *obj)
{
    EnemyPickgirlWork *ew;

    if (EnemyObjCondition(obj) == ENEMY_CONDITION_ANOTHERSCENE) {
        EnemyGhostCommonAnotherDestruct(obj);
        return;
    }
    EnemySystemPrepare();
    if (EnemyObjStep(obj) != PICKGIRL_STEP_EVENT) {
        if (EnemyObjCondition(obj) != ENEMY_CONDITION_DEAD) EnemyObjSetStep(obj, PICKGIRL_STEP_LEAVE);      /* for EnemyPickgirlDataPreserve */
        EnemyPickgirlDataPreserve(obj);
    }
    ew = EnemyObjWork(obj);
    EnemyPickgirlHairDeleteWork(ew->hair_work);
    EnemyGhostCommonWorkDestruct(obj);
    EnemySenseDataWorkFree(ew->player_check);
    EnemySenseDataWorkFree(ew->player_check2);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

/* Remembers her, for as long as the player is elsewhere or for a saved game: besides what all enemies keep, her health and when she gets up. */
// XBOX 0x000b74a0 PC 0x004b2d10
void EnemyPickgirlDataPreserve(sfObj *obj)
{
    EnemyManageDataOne *pe;
    sfWork td;

    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_ANOTHERSCENE:
        EnemyGhostCommonAnotherDataPreserve(obj);
        return;
    case ENEMY_CONDITION_ERASE:
        return;
    }
    pe = EnemyManageDataAddress(EnemyObjID(obj));
    if (pe) return;
    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
    pe->hp = EnemyBattleHP(obj);
    if (EnemyObjStep(obj) == PICKGIRL_STEP_LEAVE) pe->condition = ENEMY_CONDITION_ANOTHERSCENE;
    td.f = EnemyGhostCommonDownTimer(obj);
    pe->work[0] = td;
}

/* What EnemyPickgirlDataPreserve kept. The memory is erased: from now on the object counts. */
// XBOX 0x000b7520 PC 0x004b2d90
void EnemyPickgirlDataExtract(sfObj *obj)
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
        if (t > 0.0f) {                     /* she still lay on the floor */
            EnemyAnimeSetForce(obj, anime);
            EnemyAnimeSetFrame(obj, -1);
            EnemyAnimeProcess(obj);
            EnemyGhostCommonSetDownTimer(obj, t);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        }
    }
    EnemyManageDataEraseDirect(pe);
    EnemyObjSetStep(obj, PICKGIRL_STEP_INIT);
}

// XBOX 0x000b75d0 PC 0x004b2e40
static void EnemyPickgirlAnimeChangeHook(sfObj *obj)
{
    EnemyPickgirlWork *ew = EnemyObjWork(obj);
    EnemyPickgirlHairAnimeChange(ew->hair_work);
}

/* Called whenever the animation has put the bones in place: the hair goes back to where EnemyPickgirlHairMove had it, and the head looks along
   head_rot. */
// XBOX 0x000b75f0 PC 0x004b2e60
static void EnemyPickgirlAnimeUpdateHook(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    sgVec4 trot;
    sgBone *bone;

    ew = EnemyObjWork(obj);
    EnemyPickgirlHairRestore(ew->hair_work);
    if (ew->head_mode) {
        bone = EnemyObjGetCharaBone(obj, PICKGIRL_BONE_HEAD);
        sgBoneGetAbsRot(sgBoneParent(bone), trot);
        sgQuatConjugate(trot, trot);
        sgQuatMul(trot, trot, ew->head_rot);
        sgBoneSetLocalRot(bone, trot);
    }
}

/* Starts an animation and chooses how long it takes to blend in: hits 0.2 seconds, crawling and lying half a second, the others as EnemyAnimeSet does
   it. The animation of a hit begins again if it is running already, on the floor always, else not in the first fifth of its blending in, and the
   chainsaw's never. Attacks run slower while something holy slows her down. */
// XBOX 0x000b7670 PC 0x004b2ef0
static void EnemyPickgirlAnimeSet(sfObj *obj, int anime)
{
    EnemyPickgirlWork *ew;
    EnemyRwMotion *pm;
    int old_anime;
    float s;

    ew = EnemyObjWork(obj);
    old_anime = EnemyObjAnimeNum(obj);
    switch (anime) {
    case EN_GIRL_ANM_ROTD:
    case EN_GIRL_ANM_WKD1:
    case EN_GIRL_ANM_WKD2:
        if (anime == old_anime) {
            EnemyAnimeSetForce(obj, anime);
            break;
        }
    /* fall through */
    case EN_GIRL_ANM_DMH1:
    case EN_GIRL_ANM_DMH2:
    case EN_GIRL_ANM_DMP1:
    case EN_GIRL_ANM_DMP2:
    case EN_GIRL_ANM_DMP3:
    case EN_GIRL_ANM_DMC1:
    case EN_GIRL_ANM_DMC2:
    case EN_GIRL_ANM_XXP1:
    case EN_GIRL_ANM_XXP2:
    case EN_GIRL_ANM_XXP3:
    case EN_GIRL_ANM_XXS1:
    case EN_GIRL_ANM_XXS2:
    case EN_GIRL_ANM_XXG1:
    case EN_GIRL_ANM_XXG2:
    case EN_GIRL_ANM_XXC1:
    case EN_GIRL_ANM_TDM:
        if (anime == old_anime) {
            if (anime == EN_GIRL_ANM_DMC1 || anime == EN_GIRL_ANM_DMC2 || EnemyAnimeMixerRatio(obj) < 0.2f) break;
            EnemyObjSetAnimeNum(obj, ANIME_RESTART);   /* so that it starts again */
        }
        EnemyAnimeSetInterWithTime(obj, anime, 0.2f);
        break;
    case EN_GIRL_ANM_WLKN:
    case EN_GIRL_ANM_WLKS:
    case EN_GIRL_ANM_DNT:
    case EN_GIRL_ANM_DM:
        EnemyAnimeSetInterWithTime(obj, anime, 0.5f);
        break;
    default:
        EnemyAnimeSet(obj, anime);
        break;
    }
    pm = 0;
    switch (anime) {
    case EN_GIRL_ANM_WLKS:
        pm = (EnemyRwMotion *)&rw_wlks;
        break;
    }
    EnemyRwMotionSet(ew->rw_work, pm);
    s = 1.0f - ew->slowly * 0.8f;
    switch (anime) {
    case EN_GIRL_ANM_ATT1A:
    case EN_GIRL_ANM_ATT1B:
    case EN_GIRL_ANM_ATT1C:
    case EN_GIRL_ANM_ATT2A:
    case EN_GIRL_ANM_ATT2B:
    case EN_GIRL_ANM_ATT2C:
        EnemyAnimeSetSpeed(obj, s);
        break;
    }
}

/* move_speed, by which her speed is multiplied, changes at random around 1. What is holy slows her down (slowly), to about a tenth. */
// XBOX 0x000b7790 PC 0x004b3000
static void EnemyPickgirlMoveSpeedControl(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float d;

    ew = EnemyObjWork(obj);
    d = 1.0f - ew->slowly * 0.9f;
    sgMathNoise1f(&ew->move_speed, &ew->move_speed_accel, d, 0.05f, 0.1f, 0.02f, 0.95f);
    ew->move_speed = sgMathClampF(ew->move_speed, 0.0f, d + 1.0f);
    if (ew->move_speed <= 0.0f) ew->move_speed_accel = 0.0f;
}

/* She is to float at `height`, a height in the world, but not lower than 1.3 m above the floor. */
// XBOX 0x000b7840 PC 0x004b30a0
static void EnemyPickgirlSetHeight(sfObj *obj, float height)
{
    EnemyMeasureResult mres;

    if (EnemyMeasureMyFloor(&mres, obj)) EnemyGhostCommonSetHeight(obj, -sgMathMaxF(mres.pos[1] - height, METER(1.3f)));
}

/* Turns her head to the player's eyes, by half a turn in a second at most, and at most 80 degrees away from her neck, 20 up and down; or back to
   where the animation has it. BUG (original): on the way back start and target are swapped, so it is back at the neck at once. */
// XBOX 0x000b78b0 PC 0x004b30f0
static void EnemyPickgirlHeadControl(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float *hpos, *nrot;
    sgVec4 vec, trot;
    sgBone *bone;
    float dt;

    ew = EnemyObjWork(obj);
    bone = EnemyObjGetCharaBone(obj, PICKGIRL_BONE_HEAD);
    hpos = sgBoneAbsTrans(bone);
    nrot = sgBoneAbsRot(sgBoneParent(bone));
    dt = EnemySecondPerFrame();
    switch (ew->head_mode) {
    case PICKGIRL_HEAD_LOOK:
        sgVector3Sub(vec, EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER), hpos);
        EnemyCalcRotFrontVector(trot, vec);
        EnemyQuatLerpLimitAngle(trot, nrot, trot, PI * 4 / 9);
        EnemyQuatLerpLimitAngleV(trot, nrot, trot, PI / 9);
        EnemyQuatLerpLimitAngle(ew->head_rot, ew->head_rot, trot, PI * dt);
        break;
    case PICKGIRL_HEAD_BACK:
        if (!EnemyQuatLerpLimitAngle(trot, nrot, ew->head_rot, PI * dt)) ew->head_mode = PICKGIRL_HEAD_ANIME;
        sgQuatCopy(ew->head_rot, trot);
        break;
    }
}

// XBOX 0x000b79c0 PC 0x004b3210
static void EnemyPickgirlHeadControlStart(sfObj *obj)
{
    EnemyPickgirlWork *ew = EnemyObjWork(obj);
    if (ew->head_mode == PICKGIRL_HEAD_ANIME) sgQuatCopy(ew->head_rot, EnemyObjCharaRot(obj));
    ew->head_mode = PICKGIRL_HEAD_LOOK;
}

static void EnemyPickgirlHeadControlStop(sfObj *obj)
{
    EnemyPickgirlWork *ew = EnemyObjWork(obj);
    if (ew->head_mode == PICKGIRL_HEAD_LOOK) ew->head_mode = PICKGIRL_HEAD_BACK;
}

// XBOX 0x000b7a00 PC 0x004b3250
static void EnemyPickgirlIgnoreHairTarget(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    int i;

    ew = EnemyObjWork(obj);
    for (i = 0; i < PICKGIRL_HAIR_LINES; i++) EnemyPickgirlHairIgnoreTarget(ew->hair_work, i);
}

// XBOX 0x000b7a30 PC 0x004b3280
static void EnemyPickgirlIgnoreHairTargetSlow(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    int i;

    ew = EnemyObjWork(obj);
    for (i = 0; i < PICKGIRL_HAIR_LINES; i++) EnemyPickgirlHairIgnoreTargetSlow(ew->hair_work, i);
}

/* Her endurance comes back; when that is full, her health too, half as fast, but only while down_count is not 0: she has got up with health left.
   Nothing while she is hurt, lies or gets up. */
// XBOX 0x000b7a60 PC 0x004b32b0
static void EnemyPickgirlRecover(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float heal, dt;

    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_RISE:
    case ENEMY_CONDITION_DAMAGE:
    case ENEMY_CONDITION_DYING:
    case ENEMY_CONDITION_DEAD:
        return;
    }
    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    heal = EnemyParameterAutoRecover(ENEMY_KIND_PICKGIRL, EnemyObjParameterType(obj)) * dt;
    if (EnemyBattleIsEnduranceFull(obj) && ew->down_count) {
        EnemyBattleAddHP(obj, heal * 0.5f);
    } else {
        EnemyBattleAddEndurance(obj, heal);
    }
}

/* MATCH: a small function of ours, as in en_twins.c. The push fades by the eighth power of EnemyReverseDT(). With `r *= r` three times, as the PC
   source and en_twins.c have it, the factor gets another place on the stack than in the Xbox program; nine other
   forms were tried. That it was this function is not certain: `t2 = t * t, t4 = t2 * t2` and t4 * t4 gives the same bytes. */
static __inline float square(float f) { return f * f; }

// XBOX 0x000bc190 PC 0x004b7960
static void EnemyPickgirlControl(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    int step;
    float dt, r, t;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();

    /* how much room she takes: grows in a second, shrinks at once; stays as it is while she attacks */
    if (EnemyObjCondition(obj) != ENEMY_CONDITION_BATTLE) {
        t = METER(0.3f);
        if (EnemyObjMode(obj) == PICKGIRL_MODE_CRAWL || EnemyObjMode(obj) == PICKGIRL_MODE_CRAWL_END) {
            t = CRAWL_SIZE;
        } else if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) {
            t = 0.0f;
        }
        r = EnemyClMovePartSize(obj);
        if (r < t) {
            r = sgMathMinF(r + t * dt, t);
            EnemyClMovePartChangeSize(obj, r);
        } else if (r > t) {
            EnemyClMovePartChangeSize(obj, t);
        }
    }

    /* what a hit will do is registered first, so it comes before anything the step registers */
    EnemyPickgirlSetEventDamageCheck(obj);
    EnemyPickgirlSetExtentDamage(obj);
    EnemyPickgirlCheckExorcismDamage(obj);
    step = EnemyObjStep(obj);
    pickgirl_jump_table[step](obj);
    EnemyRwMove(obj, ew->rw_work);

    {                                       /* the push of the hits, which fades quickly */
        sgVec4 vec;
        r = square(square(square(EnemyReverseDT())));
        sgVector3Scale(vec, ew->hitback, dt * 15.0f);
        EnemyClAddMove(obj, vec);
        sgVector3Scale(ew->hitback, ew->hitback, r);
        if (ew->hitback[1] > 0.0f) EnemyClLanding(obj, METER(1.0f));
    }

    EnemyPickgirlRecover(obj);
}

// XBOX 0x000b7af0 PC 0x004b3340
static void EnemyPickgirlControlInit(sfObj *obj)
{
    EnemyGhostCommonResetHeight(obj, NORMAL_HEIGHT);
    EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
    EnemyObjSetStep(obj, PICKGIRL_STEP_WANDER);
}

/* Floats about: to a place anywhere in the scene, then to the next. If the next one lies behind her she stops for 1 to 5 seconds, or, with the player
   near and she herself on the screen, faces him (CONFRONT), or, with him more than 5 m away, sometimes lies down and crawls. */
// XBOX 0x000bc330 PC 0x004b7af0
static void EnemyPickgirlControlWander(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float *pos, *target;
    sgVec4 rot, tpos, vec;
    float dt, r, d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    target = EnemyGhostCommonTargetPos(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_WLK);
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonResetHeight(obj, NORMAL_HEIGHT);
        EnemyObjSetCenterHeight(obj, METER(1.0f));
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyObjSetMode(obj, PICKGIRL_MODE_NORMAL);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyPickgirlHeadControlStop(obj);
        ew->move_speed = 1.0f;
        ew->move_speed_accel = 0.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case WANDER_CHOOSE:
        EnemyGetRandomPointInPassage(target, METER(0.3f));
        EnemyClSetTargetHeight(target, target, METER(1.3f));
        EnemyGhostCommonResetPath(obj);
        EnemyGhostCommonSearchPath(obj, tpos, target, pos, METER(0.3f), METER(2.0f));
        sgVector3Sub(vec, tpos, pos);
        vec[1] = 0.0f;
        r = EnemyCalcDirDiff(vec, rot);
        if (r <= 0.0f) {                    /* it is behind her */
            d = EnemyObjPlayerDistance(obj);
            if (!EnemyCheckCharaClip(obj) && d < sgMathRandF() * METER(5.0f)) {
                EnemyObjSetStep(obj, PICKGIRL_STEP_CONFRONT);
                break;
            }
            if (d > METER(5.0f) && sgMathRandF() < 0.1f) {
                EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
                EnemyObjSetCenterHeight(obj, CRAWL_SIZE);
                EnemyClMovePartChangeSize(obj, CRAWL_SIZE);
                EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_WLKC);
                EnemyObjSetMode(obj, PICKGIRL_MODE_CRAWL);
                EnemyAnimeSetFrame(obj, -1);        /* backwards: she lies down */
                EnemyAnimeSetSpeed(obj, -1.0f);
                EnemyObjSetSubStep(obj, WANDER_LIE_DOWN);
                return;
            }
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_NT);
            ew->timer = sgMathRandFs() * 2.0f + 3.0f;
            EnemyObjSetSubStep(obj, WANDER_STAY);
            break;
        }
        EnemyObjNextSubStep(obj);
    /* fall through */
    case WANDER_GO:                         /* the way may lead through a wall that divides the scene (EnemyGhostCommonSearchPath) */
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyPickgirlMoveSpeedControl(obj);
        switch (EnemyGhostCommonSearchPath(obj, tpos, target, pos, METER(0.3f), METER(2.0f))) {
        case GHOST_PATH_WALL_NEAR:
            EnemyObjSetStep(obj, PICKGIRL_STEP_THROUGH_WALL);
            return;
        case GHOST_PATH_WALL_FAR:
            if (EnemyObjPlayerDistance(obj) > METER(5.0f)) EnemyClSetType(obj, EN_CL_TYPE_THROUGH_WALL_H);
            break;
        }
        EnemyPickgirlSetHeight(obj, tpos[1]);
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, dt * (PI / 2));
        EnemyObjSetCharaRot(obj, rot);
        EnemyQuatToVectorZ(vec, rot);
        sgVector3Scale(vec, vec, EnemyParameterMoveSpeed(ENEMY_KIND_PICKGIRL, EnemyObjParameterType(obj)) * ew->move_speed * dt);
        EnemyClAddMove(obj, vec);
        EnemyGhostCommonSetEventMeasureTargetNearXZ(obj, target, pos, METER(1.0f), EnemyEDPickgirlWanderResetTarget);
        break;
    case WANDER_STAY:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_WLK);
            ew->move_speed = 0.0f;
            ew->move_speed_accel = 0.0f;
            EnemyObjPrevSubStep(obj);
        }
        break;
    case WANDER_LIE_DOWN:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, PICKGIRL_STEP_CRAWL);
        return;
    }
    EnemyPickgirlSetEventPlayerCheck(obj);
}

/* Follows the player, through walls too, and seizes him when she is near (EnemyPickgirlSetEventAttackCheck). She is faster while he looks away. She
   never gives up: if she loses him this step only begins again (EnemyEDPickgirlMissingInChase). */
// XBOX 0x000bc780 PC 0x004b7f60
static void EnemyPickgirlControlChase(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float *pos, *target;
    sgVec4 rot, tpos, vec;
    float dt, r;
    int f;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    target = EnemyGhostCommonTargetPos(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_WLK);
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_SLOW);
        EnemyGhostCommonResetPath(obj);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeight(obj, NORMAL_HEIGHT);
        EnemyObjSetCenterHeight(obj, METER(1.0f));
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyObjSetMode(obj, PICKGIRL_MODE_NORMAL);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyPickgirlHeadControlStart(obj);
        ew->move_speed = 1.0f;
        ew->move_speed_accel = 0.0f;
        ew->timer = 0.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case CHASE_GO:
        sgVectorCopy(target, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER));
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyPickgirlMoveSpeedControl(obj);
        f = 0;
        switch (EnemyGhostCommonSearchPath(obj, tpos, target, pos, METER(0.3f), METER(2.0f))) {
        case GHOST_PATH_NONE:               /* after two seconds off the screen she goes on inside the walls. Not if she has lost him: then
                                               this step, and the time, begins again in each frame */
            if (EnemyCheckCharaClip(obj)) {
                f = 1;
                ew->timer += dt;
                if (ew->timer >= 2.0f) {
                    EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
                    EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
                    EnemyObjSetStep(obj, PICKGIRL_STEP_CHASE_IN_WALL);
                    return;
                }
            }
            break;
        case GHOST_PATH_WALL_NEAR:
            EnemyObjSetStep(obj, PICKGIRL_STEP_THROUGH_WALL);
            return;
        case GHOST_PATH_WALL_FAR:
            if (EnemyObjPlayerDistance(obj) > METER(5.0f)) EnemyClSetType(obj, EN_CL_TYPE_THROUGH_WALL_H);
            break;
        }
        if (!f) ew->timer = 0.0f;
        EnemyPickgirlSetHeight(obj, tpos[1]);
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, dt * (PI / 2));
        EnemyObjSetCharaRot(obj, rot);
        EnemyQuatToVectorZ(vec, rot);
        switch (EnemyGhostCommonMoveMode(obj)) {
        case GHOST_MOVE_FAST:
            r = EnemyParameterMoveSpeed2(ENEMY_KIND_PICKGIRL, EnemyObjParameterType(obj));
            break;
        default:
            r = EnemyParameterMoveSpeed(ENEMY_KIND_PICKGIRL, EnemyObjParameterType(obj));
            break;
        }
        r *= ew->move_speed;
        sgVector3Scale(vec, vec, r * dt);
        EnemyClAddMove(obj, vec);
        break;
    }
    EnemyPickgirlSetEventPlayerCheck(obj);
    EnemyPickgirlSetEventAttackCheck(obj);
}

/* Seizes him by the heart: reaches out, and if she gets hold of him (EnemyEDPickgirlAttackStep1), holds him for up to 4 seconds. A hit makes her let
   go at any time. */
// XBOX 0x000ba520 PC 0x004b5e00
static void EnemyPickgirlControlAttack(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float *pos, *ppos;
    sgVec4 tpos, vec;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyGhostCommonStainDisappear(obj);
        EnemyGhostCommonStickyCut(obj);
        EnemyGhostCommonSoundStop(obj);
        ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
        EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_ATT1A);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY);
        EnemyGhostCommonSetHeightTarget(obj, ppos[1] - 220.0f);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyObjSetMode(obj, PICKGIRL_MODE_ATTACK);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyPickgirlIgnoreHairTarget(obj);
        EnemyPickgirlHeadControlStop(obj);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case ATTACK_REACH:
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, dt * (PI / 2));
        EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
        sgVector3Scale(vec, vec, EnemyParameterMoveSpeed(ENEMY_KIND_PICKGIRL, EnemyObjParameterType(obj)) * dt);
        EnemyClAddMove(obj, vec);
        EnemyEventSet(EnemyEDAnimeIsEnd, obj, EnemyEDPickgirlAttackStep1, obj);
        break;
    case ATTACK_HOLD:
        sgQuatMulVector(tpos, EnemyObjCharaRot(obj), ew->attack_pos);
        sgVector3Add(tpos, EnemyObjCharaPos(obj), tpos);
        if (!EnemyGhostCommonPlayerBattleHitSetHeartPos(tpos)) {
            EnemyGhostCommonSoundStop(obj);
            ew->attack_success++;
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_ATT1C);
            EnemyObjNextSubStep(obj);
        }
        break;
    case ATTACK_LET_GO:
    case ATTACK_MISSED:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDPickgirlAttackEnd, obj);
        break;
    }
}

static const int hair_bone_name[8] = { 0x50, 0x4f, 0x56, 0x55, 0x26, 0x25, 0x28, 0x27 };  /* each line's end, then its third bone */

/* One frame of her hair reaching out: each line sways a little around a point 1 m from her head, where head_rot looks (in the three CAPTUREs that is
   where her neck pointed when she stopped looking at him, however she has turned since). If it touches the player (its end or its
   third bone) he is drawn toward her, 2.2 m in a second, and turned to face her if they bump into each other. Returns 1 if it touches him and he is
   within 80 cm of her. */
// XBOX 0x000b7b20 PC 0x004b3370
static int set_confront_target(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float *hpos;
    sgVec4 tpos, vec, fvec, trot, srot;
    EnemyClHitResult *cres;
    int i, r;
    float dt;

    ew = EnemyObjWork(obj);
    hpos = sgBoneAbsTrans(EnemyObjGetCharaBone(obj, PICKGIRL_BONE_HEAD));
    dt = EnemySecondPerFrame();
    cres = EnemyClHitResultTmpNew();
    EnemyQuatToVectorZ(fvec, ew->head_rot);
    sgVector3Scale(fvec, fvec, METER(1.0f));
    r = 0;
    for (i = 0; i < PICKGIRL_HAIR_LINES; i++) {
        sgMathNoise1f(&ew->hair_swing[i][0], &ew->hair_swing[i][1], 0.0f, PI / 180, PI / 180, 0.01f, 0.98f);
        sgMathNoise1f(&ew->hair_swing[i][2], &ew->hair_swing[i][3], 0.0f, PI / 900, PI / 1800, 0.01f, 0.98f);
        sgQuatFromAxisAngle(trot, sg_vector_unit_y, ew->hair_swing[i][0]);
        sgQuatFromAxisAngle(srot, sg_vector_unit_x, ew->hair_swing[i][2]);
        sgQuatMul(trot, trot, srot);
        sgQuatMulVector(vec, trot, fvec);
        sgVector3Add(tpos, hpos, vec);
        EnemyPickgirlHairSetTarget(ew->hair_work, i, tpos);
        if (!r) {
            EnemyObjGetCharaBonePos(obj, hair_bone_name[i], tpos);
            if (EnemyClCheckHitSphereOnlyPlayer(cres, tpos, METER(0.1f)) &&
                EnemyCheckPlayerCollideObj(EnemyClHitResultObject(cres)) == ENEMY_PLAYER_TYPE_PLAYER) {
                r = 1;
            } else {
                EnemyObjGetCharaBonePos(obj, hair_bone_name[i + PICKGIRL_HAIR_LINES], tpos);
                if (EnemyClCheckHitSphereOnlyPlayer(cres, tpos, METER(0.1f)) &&
                    EnemyCheckPlayerCollideObj(EnemyClHitResultObject(cres)) == ENEMY_PLAYER_TYPE_PLAYER) {
                    r = 1;
                }
            }
        }
    }
    if (r) {
        sgVector3Sub(vec, hpos, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER));
        vec[1] = 0.0f;
        sgVectorNormalize(vec, vec);
        sgQuatFromVertices(trot, sg_vector_unit_z, vec);
        EnemyQuatLerpLimitAngle(trot, EnemyGetPlayerRot(ENEMY_PLAYER_TYPE_PLAYER), trot, dt * (PI * 2));
        if (EnemyClCheckLastCollidePlayer(obj)) EnemyPlayerTurn(ENEMY_PLAYER_TYPE_PLAYER, trot);
        sgVector3Scale(vec, vec, dt * 440.0f);
        EnemyPlayerPush(ENEMY_PLAYER_TYPE_PLAYER, vec);
        if (EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER) > METER(0.8f)) r = 0;
    }
    EnemyClHitResultTmpDelete(cres);
    return r;
}

/* Faces him and comes slowly nearer, her hair stretched out, until it has drawn him close enough for the bite (CAPTURE). If she has been off the
   screen for two seconds and he is more than 8 m away, she follows him again. */
// XBOX 0x000b7e00 PC 0x004b36b0
static void EnemyPickgirlControlConfront(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float *pos;
    sgVec4 vec;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        if (EnemyObjType(obj) > PICKGIRL_TYPE_CYNTHIA) {        /* type 1 has no hair for it */
            EnemyObjSetStep(obj, PICKGIRL_STEP_CHASE);
            return;
        }
        EnemyGhostCommonStainDisappear(obj);
        EnemyGhostCommonStickyCut(obj);
        EnemyGhostCommonSoundStop(obj);
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_NT);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonSetHeight(obj, NORMAL_HEIGHT);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CIRCLELIMIT);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
        EnemyObjSetMode(obj, PICKGIRL_MODE_NORMAL);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyPickgirlHeadControlStart(obj);
        ew->timer = 0.0f;
        ew->timer2 = 0.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case CONFRONT_NEAR:
        if (EnemyIsPlayerFighting(ENEMY_PLAYER_TYPE_PLAYER, obj) != EN_FIGHT_THIS && EnemyGetPlayerDirDiffXZ(ENEMY_PLAYER_TYPE_PLAYER, pos) > 0.0f) {
            /* nothing happens here; the prototype has the empty question too */
        }
        EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
        sgVector3Scale(vec, vec, EnemyParameterMoveSpeed(ENEMY_KIND_PICKGIRL, EnemyObjParameterType(obj)) * dt);
        EnemyClAddMove(obj, vec);
        if (set_confront_target(obj)) EnemyObjSetStep(obj, PICKGIRL_STEP_CAPTURE);
        break;
    }
    EnemyGhostCommonSetHeight(obj, NORMAL_HEIGHT);
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, dt * (PI / 3));
    if (EnemyCheckCharaClip(obj)) {
        ew->timer2 += dt;
        if (ew->timer2 > 2.0f && EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) > METER(8.0f)) {
            EnemyPickgirlIgnoreHairTarget(obj);
            EnemyPickgirlHeadControlStop(obj);
            EnemyObjSetStep(obj, PICKGIRL_STEP_CHASE);
        }
    } else {
        ew->timer2 = 0.0f;
    }
}

/* Bites him; her hair goes on drawing him to her until she has him (EnemyEDPickgirlAttack2Step1). The bite costs him ATTACK_POINT 2 and gives her 50
   health. `timer`: until the bite has missed; while she holds him, how long a hit cannot free him (EnemyPickgirlSetEventDamageCheck). */
// XBOX 0x000ba7d0 PC 0x004b60a0
static void EnemyPickgirlControlCapture(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float *pos, *ppos;
    sgVec4 tpos;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY);
        EnemyGhostCommonSetHeightTarget(obj, ppos[1] - 160.0f);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
        EnemyObjSetMode(obj, PICKGIRL_MODE_NORMAL);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyPickgirlHeadControlStop(obj);
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_ATT2A);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case CAPTURE_BITE:
        set_confront_target(obj);
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, dt * (PI / 3));
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDPickgirlAttack2Step1, obj);
        break;
    case ATTACK_HOLD:
        ew->timer -= dt;
        sgQuatMulVector(tpos, EnemyObjCharaRot(obj), bite_pos);
        sgVector3Add(tpos, EnemyObjCharaPos(obj), tpos);
        if (!EnemyGhostCommonPlayerBattleHitSetHeartPos(tpos)) {
            EnemyGhostCommonSoundStop(obj);
            ew->attack_success++;
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_ATT2C);
            EnemyGhostCommonSetHeight(obj, NORMAL_HEIGHT);
            EnemyPickgirlIgnoreHairTarget(obj);
            EnemyObjNextSubStep(obj);
        }
        break;
    case ATTACK_LET_GO:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDPickgirlAttackEnd2, obj);
        break;
    case ATTACK_MISSED:
        set_confront_target(obj);
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, dt * (PI / 3));
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDPickgirlAttackEnd3, obj);
        break;
    }
}

/* The bite has missed and he has his back to her: seizes him by hand as in ATTACK, but with the help of her hair, and in the first half second of the
   grip a hit does not free him. */
// XBOX 0x000baa50 PC 0x004b6300
static void EnemyPickgirlControlCapture2(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float *pos, *ppos;
    sgVec4 tpos, vec;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
        EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));     /* vec is never read */
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_ATT1A);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY);
        EnemyGhostCommonSetHeightTarget(obj, ppos[1] - 220.0f);
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyObjSetMode(obj, PICKGIRL_MODE_ATTACK);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyPickgirlHeadControlStop(obj);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case ATTACK_REACH:
        set_confront_target(obj);
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, dt * (PI / 3));
        EnemyEventSet(EnemyEDAnimeIsEnd, obj, EnemyEDPickgirlAttackStep1, obj);
        break;
    case ATTACK_HOLD:
        ew->timer -= dt;
        sgQuatMulVector(tpos, EnemyObjCharaRot(obj), ew->attack_pos);
        sgVector3Add(tpos, EnemyObjCharaPos(obj), tpos);
        if (!EnemyGhostCommonPlayerBattleHitSetHeartPos(tpos)) {
            EnemyGhostCommonSoundStop(obj);
            ew->attack_success++;
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_ATT1C);
            EnemyObjNextSubStep(obj);
        }
        break;
    case ATTACK_LET_GO:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDPickgirlAttackEnd, obj);
        break;
    case ATTACK_MISSED:
        set_confront_target(obj);
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, dt * (PI / 3));
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDPickgirlAttackEnd3, obj);
        break;
    }
}

/* After an attack: floats on the spot for 3 to 6 seconds. If he bumps into her, with his face or his back to her, she seizes him; if he stays within
   3 m for 1.5 seconds, she faces him again (CONFRONT). */
// XBOX 0x000b8010 PC 0x004b38c0
static void EnemyPickgirlControlVacant(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float *pos;                             /* set, but never read */
    sgVec4 vec;
    float dt, d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_NT);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonResetHeight(obj, NORMAL_HEIGHT);
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyObjSetMode(obj, PICKGIRL_MODE_NORMAL);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyPickgirlHeadControlStop(obj);
        ew->timer = sgMathRandF() * 3.0f + 3.0f;
        ew->timer2 = 0.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case VACANT_FLOAT:
        if (EnemyClCheckLastCollidePlayer(obj)) {
            EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
            d = EnemyGetPlayerDirDiff2XZ(ENEMY_PLAYER_TYPE_PLAYER, vec);
            if (!EnemyIsPlayerInDamage(ENEMY_PLAYER_TYPE_PLAYER) && (d <= -COS45 || d >= COS45)) {
                EnemyObjSetStep(obj, PICKGIRL_STEP_ATTACK);
                return;
            }
        }
        ew->timer -= dt;
        if (ew->timer <= 0.0f) EnemyObjSetStep(obj, PICKGIRL_STEP_WANDER);
        break;
    }
    if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(3.0f)) {
        ew->timer2 += dt;
        if (ew->timer2 >= 1.5f) EnemyObjSetStep(obj, PICKGIRL_STEP_CONFRONT);
    } else {
        ew->timer2 = 0.0f;
    }
}

/* Returns 1 if the player stands in her hair: a ball of 10 cm around the third bone of a line touches him. */
// XBOX 0x000b81d0 PC 0x004b3a80
static int check_hit_hair(sfObj *obj)
{
    EnemyPickgirlWork *ew;                  /* set, but never read */
    sgVec4 tpos;
    EnemyClHitResult *cres;
    int i, r;

    if (EnemyObjType(obj) > PICKGIRL_TYPE_CYNTHIA) return 0;
    ew = EnemyObjWork(obj);
    cres = EnemyClHitResultTmpNew();
    r = 0;
    for (i = 0; i < PICKGIRL_HAIR_LINES; i++) {
        EnemyObjGetCharaBonePos(obj, hair_bone_name[i + PICKGIRL_HAIR_LINES], tpos);
        if (EnemyClCheckHitSphereOnlyPlayer(cres, tpos, METER(0.1f)) &&
            EnemyCheckPlayerCollideObj(EnemyClHitResultObject(cres)) == ENEMY_PLAYER_TYPE_PLAYER) {
            r = 1;
            break;
        }
    }
    EnemyClHitResultTmpDelete(cres);
    return r;
}

/* Crawls about, from place to place; now and then she stops for 1 to 5 seconds. Where there is no way she gets up (WANDER). If he stands in her hair
   for a second, she gets up and bites him. Type 1 begins to crawl only out of WANDER. */
// XBOX 0x000bca50 PC 0x004b8240
static void EnemyPickgirlControlCrawl(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float *pos, *target;
    sgVec4 rot, tpos, vec;
    float dt, r;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    target = EnemyGhostCommonTargetPos(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_WLKS);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyObjSetCenterHeight(obj, CRAWL_SIZE);
        EnemyClMovePartChangeSize(obj, CRAWL_SIZE);
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyObjSetMode(obj, PICKGIRL_MODE_CRAWL);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyGhostCommonResetPath(obj);
        ew->move_speed = 1.0f;
        ew->move_speed_accel = 0.0f;
        ew->timer2 = 0.0f;
        ew->continuity_count = 0;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case CRAWL_CHOOSE:
        EnemyGetRandomPointInPassage(target, METER(0.3f));
        EnemyClSetTargetHeight(target, target, METER(0.3f));
        if (EnemyGhostCommonSearchPathDirect(obj, tpos, target, pos, METER(0.3f), METER(2.0f))) {
            EnemyPickgirlRiseFromCrawl(obj);
            EnemyObjSetSubStep(obj, CRAWL_GET_UP);
            return;
        }
        sgVector3Sub(vec, tpos, pos);
        vec[1] = 0.0f;
        r = EnemyCalcDirDiff(vec, rot);
        if (r > 0.0f && sgMathRandF() < 0.1f) {
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_WLKN);
            ew->timer = sgMathRandFs() * 2.0f + 3.0f;
            EnemyObjSetSubStep(obj, CRAWL_STOP);
            break;
        }
        EnemyObjNextSubStep(obj);
    /* fall through */
    case CRAWL_GO:
        if (EnemyGhostCommonSearchPathDirect(obj, tpos, target, pos, METER(0.3f), METER(2.0f))) {
            EnemyPickgirlRiseFromCrawl(obj);
            EnemyObjSetSubStep(obj, CRAWL_GET_UP);
            return;
        }
        r = dt * (PI / 9);
        if (EnemyClCheckLastCollideMap(obj)) r *= 4.0f;         /* quicker along a wall */
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, r);
        EnemyObjSetCharaRot(obj, rot);
        EnemyPickgirlMoveSpeedControl(obj);
        EnemyAnimeSetSpeed(obj, ew->move_speed * 0.5f + 0.75f);
        EnemyGhostCommonSetEventMeasureTargetNearXZ(obj, target, pos, METER(1.0f), EnemyEDPickgirlCrawlResetTarget);
        break;
    case CRAWL_STOP:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_WLKS);
            EnemyObjPrevSubStep(obj);
        }
        break;
    case CRAWL_GET_UP:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, PICKGIRL_STEP_WANDER);
        return;
    }
    if (check_hit_hair(obj)) {
        ew->timer2 += dt;
        if (ew->timer2 > 1.0f) {
            EnemyPickgirlToCapture(obj);
            return;
        }
    } else {
        ew->timer2 = sgMathMaxF(ew->timer2 - dt, 0.0f);
    }
    EnemyPickgirlSetEventPlayerCheck(obj);
}

/* Crawls after him. When he has been within 1 m for a second, or she has touched him for 0.2 seconds, she gets up and bites him (CAPTURE3). If there
   is no way, or he is more than 10 m away, she gets up and follows him floating. */
// XBOX 0x000bacf0 PC 0x004b6580
static void EnemyPickgirlControlCrawlChase(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float *pos, *target;
    sgVec4 rot, tpos;
    float dt, r;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    target = EnemyGhostCommonTargetPos(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_WLKS);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyObjSetCenterHeight(obj, CRAWL_SIZE);
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyGhostCommonResetPath(obj);
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyObjSetMode(obj, PICKGIRL_MODE_CRAWL);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        ew->timer = 0.0f;
        ew->timer2 = 0.0f;
        ew->continuity_count = 0;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case CRAWL_CHASE_GO:
        sgVectorCopy(target, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER));
        if (EnemyGhostCommonSearchPathDirect(obj, tpos, target, pos, METER(0.3f), METER(2.0f))) {
            EnemyPickgirlRiseFromCrawl(obj);
            EnemyObjSetSubStep(obj, CRAWL_CHASE_GET_UP);
            return;
        }
        if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) > METER(10.0f)) {
            EnemyPickgirlRiseFromCrawl(obj);
            EnemyObjSetSubStep(obj, CRAWL_CHASE_GET_UP);
            return;
        }
        r = dt * (PI / 9);
        if (EnemyClCheckLastCollideMap(obj)) r *= 4.0f;         /* quicker along a wall */
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, r);
        EnemyObjSetCharaRot(obj, rot);
        EnemyPickgirlMoveSpeedControl(obj);
        EnemyAnimeSetSpeed(obj, (ew->move_speed + 1.0f) * 0.75f);
        break;
    case CRAWL_CHASE_GET_UP:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, PICKGIRL_STEP_CHASE);
        return;
    }
    if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(1.0f)) {
        ew->timer += dt;
    } else {
        ew->timer = sgMathMaxF(ew->timer - dt, 0.0f);
    }
    if (EnemyClCheckLastCollidePlayer(obj)) {
        ew->timer2 += dt;
    } else {
        ew->timer2 = sgMathMaxF(ew->timer2 - dt, 0.0f);
    }
    if (ew->timer >= 1.0f || ew->timer2 >= 0.2f) EnemyPickgirlToCapture(obj);
}

/* Gets up from the floor, her hair stretched out, and bites him at once, wherever he stands: goes on in CAPTURE, where she tries for a second
   (timer). */
// XBOX 0x000b8270 PC 0x004b3b40
static void EnemyPickgirlControlCapture3(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float *pos, *ppos;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
        EnemyObjSetMode(obj, PICKGIRL_MODE_NORMAL);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
        EnemyPickgirlHeadControlStop(obj);
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_WLKC);
        ew->timer = 1.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case CAPTURE3_GET_UP:
        set_confront_target(obj);
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, dt * (PI / 12));
        if (EnemyAnimeIsEnd(obj)) {
            EnemyGhostCommonSoundStop(obj);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
            EnemyObjSetCenterHeight(obj, METER(1.0f));
            EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
            EnemyGhostCommonSetHeightTarget(obj, ppos[1] - 160.0f);
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_ATT2A);
            EnemyObjSetStep(obj, PICKGIRL_STEP_CAPTURE);
            EnemyObjSetSubStep(obj, CAPTURE_BITE);
        }
        break;
    }
}

/* Creeps along the floor lying, 5 to 20 seconds long, then gets up ("trepang": the sea animal). Only type 0, from DOWN. If he touches her after the
   first three seconds she gets up at once; if he is behind her, she bites him. */
// XBOX 0x000bafc0 PC 0x004b6810
static void EnemyPickgirlControlTrepang(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float *pos, *target;
    sgVec4 rot, tpos, vec;
    float dt, r;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    target = EnemyGhostCommonTargetPos(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_DM);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyObjSetCenterHeight(obj, CRAWL_SIZE);
        EnemyClMovePartChangeSize(obj, CRAWL_SIZE);
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyClSetPriority(obj, EN_CL_PRIO_LIGHT);
        EnemyObjSetMode(obj, PICKGIRL_MODE_CRAWL);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyGhostCommonResetPath(obj);
        ew->timer = sgMathRandF() * 15.0f + 5.0f;
        ew->timer2 = 0.0f;
        ew->move_speed = 1.0f;
        ew->move_speed_accel = 0.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case TREPANG_CHOOSE:
        EnemyGetRandomPointInPassage(target, METER(0.3f));
        EnemyClSetTargetHeight(target, target, METER(0.3f));
        EnemyObjNextSubStep(obj);
    /* fall through */
    case TREPANG_GO:
        ew->timer2 += dt;
        if (ew->timer2 >= 3.0f && EnemyClCheckLastCollidePlayer(obj)) {
            sgVector3Sub(vec, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER), pos);
            vec[1] = 0.0f;
            if (EnemyCalcDirDiff(vec, rot) < 0.0f) {
                EnemyPickgirlToCapture(obj);
                break;
            }
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_UPD);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            EnemyObjSetSubStep(obj, TREPANG_GET_UP);
            break;
        }
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_UPD);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            EnemyObjSetSubStep(obj, TREPANG_GET_UP);
            break;
        }
        if (EnemyGhostCommonSearchPathDirect(obj, tpos, target, pos, METER(0.3f), METER(2.0f))) {
            EnemyGhostCommonSetDownTimer(obj, sgMathRandF() * 4.0f + 1.0f);     /* no effect: DOWN begins with a time of its own */
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_DNT);
            EnemyObjSetStep(obj, PICKGIRL_STEP_DOWN);
            break;
        }
        r = dt * (PI / 6);
        if (EnemyClCheckLastCollideMap(obj)) r *= 4.0f;         /* quicker along a wall */
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, r);
        EnemyObjSetCharaRot(obj, rot);
        EnemyPickgirlMoveSpeedControl(obj);
        EnemyAnimeSetSpeed(obj, ew->move_speed * 0.5f + 0.75f);
        EnemyGhostCommonSetEventMeasureTargetNearXZ(obj, target, pos, METER(1.0f), EnemyEDPickgirlCrawlResetTarget);
        EnemyQuatToVectorZ(vec, rot);
        sgVector3Scale(vec, vec, (ew->move_speed * 0.5f + 0.75f) * dt * 600.0f);
        EnemyClAddMove(obj, vec);
        break;
    case TREPANG_GET_UP:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDPickgirlRevival, obj);
        break;
    }
}

/* Into a wall, or through a thin one (EnemyGhostCommonThroughWall). If she has not reached it after 5 seconds, she looks out for the player on the
   way. */
// XBOX 0x000bce10 PC 0x004b85c0
static void EnemyPickgirlControlThroughWall(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    int r;

    ew = EnemyObjWork(obj);
    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonResetHeight(obj, NORMAL_HEIGHT);
        EnemyPickgirlHeadControlStop(obj);
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_WLK);
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyObjSetMode(obj, PICKGIRL_MODE_NORMAL);
        ew->timer = 5.0f;
    }
    ew->timer -= EnemySecondPerFrame();
    pickgirl_through_parameter.move_speed = EnemyParameterMoveSpeed(ENEMY_KIND_PICKGIRL, EnemyObjParameterType(obj)) * 2.0f;
    r = EnemyGhostCommonThroughWall(obj, &pickgirl_through_parameter);
    switch (r) {
    case GHOST_THROUGH_NO_WAY:
        EnemyObjSetStep(obj, PICKGIRL_STEP_WANDER);
        break;
    case GHOST_THROUGH_ON_WAY:
        if (ew->timer <= 0.0f) EnemyPickgirlSetEventPlayerCheck(obj);
        break;
    case GHOST_THROUGH_INSIDE:
        EnemyObjSetStep(obj, PICKGIRL_STEP_CHASE_IN_WALL);
        break;
    case GHOST_THROUGH_BEHIND:
        EnemyObjSetStep(obj, PICKGIRL_STEP_CHASE);
        break;
    }
}

/* Moves about inside the wall: 2.5 times her usual speed outside (MoveSpeed) until she has found a place to come out in front of the player, then
   ten times. Nothing can hit her meanwhile. */
// XBOX 0x000b8420 PC 0x004b3cd0
static void EnemyPickgirlControlChaseInWall(sfObj *obj)
{
    int r;

    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemyObjSetMode(obj, PICKGIRL_MODE_IN_WALL);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
    }
    pickgirl_in_wall_parameter.move_speed = EnemyParameterMoveSpeed(ENEMY_KIND_PICKGIRL, EnemyObjParameterType(obj)) * 10.0f;
    r = EnemyGhostCommonInWall(obj, &pickgirl_in_wall_parameter);
    switch (r) {
    case GHOST_IN_WALL_READY:
        EnemyObjSetStep(obj, PICKGIRL_STEP_APPEAR_FROM_WALL);
        break;
    case GHOST_IN_WALL_THIN:
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyObjSetStep(obj, PICKGIRL_STEP_THROUGH_WALL);
        break;
    case GHOST_IN_WALL_ROOM:                /* never: for points in the room, and no scene has any */
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyObjSetStep(obj, PICKGIRL_STEP_CHASE);
        break;
    }
}

/* Comes out of the wall (EnemyGhostCommonAppearFromWall), and follows him. Her curse is twice as strong meanwhile (EnemyPickgirlSetExtentDamage). */
// XBOX 0x000b84c0 PC 0x004b3d70
static void EnemyPickgirlControlAppearFromWall(sfObj *obj)
{
    int r;

    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
        EnemyObjSetMode(obj, PICKGIRL_MODE_APPEAR);
    }
    pickgirl_appear_parameter.move_speed = EnemyParameterMoveSpeed(ENEMY_KIND_PICKGIRL, EnemyObjParameterType(obj));
    r = EnemyGhostCommonAppearFromWall(obj, &pickgirl_appear_parameter);
    switch (r) {
    case GHOST_APPEAR_COMING:
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        if (EnemyObjSoundNumber(obj) != SE_PICKGIRL_APPEAR) EnemySoundCallT(obj, SE_PICKGIRL_APPEAR);
        break;
    case GHOST_APPEAR_FINISHED:
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyObjSetStep(obj, PICKGIRL_STEP_CHASE);
        break;
    }
}

/* Starts the animation for a hit and returns the sub step of EnemyPickgirlControlDamage that goes with it (DAMAGE_...). dir: above 0: the hit comes
   from behind. down: 1: her endurance is used up, so she falls (the spray never makes her fall). Silver bullets, revolver, pickaxe and some charged
   attacks make her fall in any case. */
// XBOX 0x000b8550 PC 0x004b3e00
static int set_damage_anime(sfObj *obj, EnemyBattleDamage *bd, float dir, int down)
{
    EnemyPickgirlWork *ew;
    int anime, nextstep, d;
    float s;

    ew = EnemyObjWork(obj);
    anime = EN_GIRL_ANM_DMH1;
    nextstep = DAMAGE_STAY;
    if (dir <= 0.0f) d = 0;
    else d = 1;
    switch (bd->type) {
    case BDT_GUN:
        if (BattleAttackAttributeGet(bd->kind) == BAA_EXORCISM_SHOOT) {      /* a silver bullet takes all her health */
            EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
        } else if (!down) {
            anime = EN_GIRL_ANM_DMP1 + d;
            break;
        }
    /* fall through */
    case BDT_REVOLVER:
    case BDT_SCOOP_ST:
    case BDT_HATCHET_ST:
    case BDT_PICK_ST:
        anime = EN_GIRL_ANM_XXG1 + d;
        nextstep = DAMAGE_FALL;
        break;
    case BDT_PIPE:
    case BDT_CUTTER:
    case BDT_SMALL:
        if (!down) {
            anime = EN_GIRL_ANM_DMH1 + d;
            break;
        }
        anime = EN_GIRL_ANM_XXP1 + d;
        nextstep = DAMAGE_FALL;
        break;
    case BDT_PIPE_ST:
    case BDT_CUTTER_ST:
    case BDT_BOTTLE:
    case BDT_HATCHET:
        if (!down) {
            anime = EN_GIRL_ANM_DMP1 + d;
            break;
        }
        anime = EN_GIRL_ANM_XXP1 + d;
        nextstep = DAMAGE_FALL;
        break;
    case BDT_BAT:
    case BDT_CLUB:
    case BDT_BOTTLE_ST:
    case BDT_SCOOP:
        if (!down) {
            anime = EN_GIRL_ANM_DMP3;
            break;
        }
    /* fall through */
    case BDT_PICK:
        anime = EN_GIRL_ANM_XXP3;
        nextstep = DAMAGE_FALL;
        break;
    case BDT_BAT_ST:
    case BDT_CLUB_ST:
        if (!down) {
            anime = EN_GIRL_ANM_DMP1 + d;
            break;
        }
        anime = EN_GIRL_ANM_XXS1 + d;
        nextstep = DAMAGE_FALL;
        break;
    case BDT_STUNGUN:
        if (!down) {
            anime = EN_GIRL_ANM_DMP1 + d;
            break;
        }
        anime = EN_GIRL_ANM_XXC1;
        nextstep = DAMAGE_FALL;
        break;
    case BDT_CHAINSAW:
    case BDT_CHAINSAW_ST:
        if (!down) {
            anime = EN_GIRL_ANM_DMC1 + d;
            nextstep = DAMAGE_CHAINSAW;
            break;
        }
        anime = EN_GIRL_ANM_XXC1;
        nextstep = DAMAGE_FALL;
        break;
    default:
        if (bd->kind == BAK_PLAYER_SPRAY) {
            anime = EN_GIRL_ANM_DMH1 + d;
            nextstep = DAMAGE_SPRAY;
        }
    }
    EnemyPickgirlAnimeSet(obj, anime);
    s = 1.0f;                               /* the speed of the animation */
    switch (nextstep) {
    case DAMAGE_STAY:
        s = sgMathRandF() * 0.5f + 1.0f;
        break;
    case DAMAGE_FALL:
        s = sgMathRandFs() * 0.3f + 1.0f;
        break;
    }
    EnemyAnimeSetSpeed(obj, s);
    ew->timer = 0.0f;
    return nextstep;
}

/* She has been hit: lets go of the player and of her point in the wall, and shows it by an animation (set_damage_anime). If she stays up she follows
   him again (CHASE), else she lies (DOWN). Further hits: EnemyEDPickgirlAdditionalDamage. */
// XBOX 0x000b8700 PC 0x004b3fb0
static void EnemyPickgirlControlDamage(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float dt, tlimit;
    int d, nextstep;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN: {
        EnemyBattleDamage bd;
        sgVec4 dir, rrot;
        EnemyGhostCommonPlayerRelease();
        EnemyClExistPlayerMove(obj);
        EnemyGhostCommonStainDisappear(obj);
        EnemyGhostCommonStickyCut(obj);
        EnemyGhostCommonSoundStop(obj);
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
        EnemyGhostCommonEnterPointUnlock(obj);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CIRCLELIMIT);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyObjSetMode(obj, PICKGIRL_MODE_DAMAGE);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyPickgirlIgnoreHairTarget(obj);
        EnemyPickgirlHeadControlStop(obj);
        EnemyBattleAttackEndAll(obj);
        EnemyBattleDamageSynthesize(&bd, obj);
        if (EnemyBattleDamageSoundType(bd.kind)) {
            EnemySoundCallT(obj, SE_PICKGIRL_HIT);
        } else {
            EnemySoundCallTR(obj, SE_PICKGIRL_HIT_S, 1.0f);
        }
        sgVector3Scale(dir, bd.dir, bd.shock);
        sgVector3Add(ew->hitback, ew->hitback, dir);
        /* dir: the hit as she sees it; d: 1: her endurance is used up */
        sgQuatConjugate(rrot, EnemyObjCharaRot(obj));
        sgQuatMulVector(dir, rrot, bd.dir);
        if (BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT) EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
        if (EnemyBattleReduceHP(obj, bd.damage) <= 0.0f) d = 1;
        else d = 0;
        nextstep = set_damage_anime(obj, &bd, dir[2], d);
        EnemyGhostCommonSetHeight(obj, METER(-1.0f));
        if (nextstep == DAMAGE_FALL) {
            EnemyObjSetCenterHeight(obj, METER(0.3f));
            EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
            EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        } else {
            EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY);
            EnemyGhostCommonSetHeight(obj, EnemyObjCharaScale(obj) * METER(-1.0f));
        }
        if (nextstep == DAMAGE_FALL && EnemyBattleDamageIsExorcism(bd.kind)) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
            EnemyObjSetStep(obj, PICKGIRL_STEP_EXORCISM_DOWN);
            EnemyObjSetSubStep(obj, EXORCISM_FALL);
        } else {
            EnemyObjSetSubStep(obj, nextstep);
        }
        ew->timer = 0.0f;
        break;
    }
    case DAMAGE_STAY:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, PICKGIRL_STEP_CHASE);
        break;
    case DAMAGE_FALL:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, PICKGIRL_STEP_DOWN);
        break;
    case DAMAGE_CHAINSAW:                   /* until the saw has not touched her for half a second */
        ew->timer += dt;
        if (ew->timer >= 0.5f) {
            if (EnemyBattleHP(obj) <= 0.0f) {
                EnemyObjSetCenterHeight(obj, METER(0.3f));
                EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
                EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
                EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_XXC1);
                EnemyObjSetSubStep(obj, DAMAGE_FALL);
            } else {
                EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_DMC2);
                EnemyObjSetSubStep(obj, DAMAGE_STAY);
            }
        }
        break;
    case DAMAGE_SPRAY:                      /* the spray holds her for 4, 3 or 2 seconds, by the difficulty level */
        tlimit = 5.0f - itof(EnemyActionLevelNow());
        ew->timer += dt;
        if (ew->timer >= tlimit) EnemyObjSetStep(obj, PICKGIRL_STEP_CHASE);
        break;
    }
}

/* She lies on the floor. Without health she gets one to two minutes, but only until she stirs, which soon comes: then 1 to 5 seconds are left
   (DOWN_LIE). With some health she gets up at once if she still has endurance or, by chance, if she has much health (above half always), otherwise
   after 1 to 5 seconds. Type 0 may creep away instead (TREPANG). As long as she lies (DYING) the player can pin her down with a sword
   (EnemyEDPickgirlFinish); type 0 seizes him if he stands in her hair for 1.5 seconds meanwhile. */
// XBOX 0x000bb370 PC 0x004b6bc0
static void EnemyPickgirlControlDown(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float dt, t;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
    case DOWN_REMEMBERED:
    case DOWN_RELEASED:
        if (EnemyObjSubStep(obj) == DOWN_RELEASED) {
            EnemyGhostCommonSetDownTimer(obj, sgMathRandF() * 3.0f + 2.0f);
        } else if (EnemyObjSubStep(obj) != DOWN_REMEMBERED) {
            if (EnemyBattleHP(obj) <= 0.0f) {
                EnemyGhostCommonSetDownTimer(obj, sgMathRandF() * 60.0f + 60.0f);
            } else if (EnemyBattleEndurance(obj) > 0.0f || EnemyBattleDiceHP(obj, 0.0f, 50.0f)) {
                EnemyGhostCommonSetDownTimer(obj, 0.0f);
            } else {
                EnemyGhostCommonSetDownTimer(obj, sgMathRandF() * 4.0f + 1.0f);
            }
        }
        EnemyObjSetCenterHeight(obj, METER(0.3f));
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyClSetPriority(obj, EN_CL_PRIO_HEAVY);
        EnemyObjSetMode(obj, PICKGIRL_MODE_DAMAGE);
        if (EnemyGhostCommonDownTimer(obj) > 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        } else {
            if (EnemyBattleEndurance(obj) > 0.0f && EnemyBattleDiceHP(obj, 0.0f, 100.0f) && EnemyObjType(obj) < PICKGIRL_TYPE_NO_HAIR) {
                EnemyObjSetStep(obj, PICKGIRL_STEP_TREPANG);
                return;
            }
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        }
        ew->timer2 = 0.0f;
        EnemyObjSetSubStep(obj, DOWN_LIE);
        break;
    case DOWN_LIE:
        if (EnemyGhostCommonDownTimer(obj) <= 0.0f) {
            if (EnemyBattleDiceHP(obj, 0.0f, 100.0f) && sgMathRandF() < 0.2f && EnemyObjType(obj) < PICKGIRL_TYPE_NO_HAIR) {
                EnemyObjSetStep(obj, PICKGIRL_STEP_TREPANG);
                break;
            }
            /* INVINCIBLE: she has had enough (EnemyEDPickgirlAdditionalDamageDown) */
            if (!EnemyIsPlayerAttacking(ENEMY_PLAYER_TYPE_PLAYER, obj) || EnemyObjCondition(obj) == ENEMY_CONDITION_INVINCIBLE) {
                EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
                ew->timer = 0.1f;
                EnemyObjSetSubStep(obj, DOWN_RISE);
            }
        } else if (sgMathRandF() < 0.01f) {
            if (EnemyBattleDiceHP(obj, 0.0f, 100.0f) && sgMathRandF() < 0.5f && EnemyObjType(obj) < PICKGIRL_TYPE_NO_HAIR) {
                EnemyObjSetStep(obj, PICKGIRL_STEP_TREPANG);
                break;
            }
            /* BUG (original), probably: the time is set, not added to as MULTI and FLAMES do it when they stir. So without health, too, she gets up a
               few seconds after her fall and not after one to two minutes: she stirs after about three seconds on average */
            EnemyGhostCommonSetDownTimer(obj, sgMathRandF() * 4.0f + 1.0f);
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_ROTD);
            EnemyObjSetSubStep(obj, DOWN_STIR);
        }
        break;
    case DOWN_STIR:
        if (EnemyGhostCommonDownTimer(obj) <= 0.0f) {
            if (sgMathRandF() < 0.9f && !EnemyIsPlayerAttacking(ENEMY_PLAYER_TYPE_PLAYER, obj)) {
                EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
                ew->timer = 0.1f;
                EnemyObjSetSubStep(obj, DOWN_RISE);
            } else {
                EnemyGhostCommonSetDownTimer(obj, sgMathRandF() * 4.0f + 1.0f);
                EnemyObjSetSubStep(obj, DOWN_LIE);
            }
        } else if (EnemyAnimeIsEnd(obj) && EnemyObjAnimeNum(obj) != EN_GIRL_ANM_DNT) {
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_DNT);
        }
        break;
    case DOWN_RISE:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_UPD);
            EnemyObjNextSubStep(obj);
        }
        return;
    case DOWN_GET_UP:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDPickgirlRevival, obj);
        return;
    }

    if (check_hit_hair(obj)) {
        t = 1.5f;
        if (EnemyBattleHP(obj) < 0.0f) t = 10.0f;           /* never: health is not below 0. Probably meant for her without health */
        ew->timer2 += dt;
        if (ew->timer2 > t) EnemyPickgirlToCapture(obj);
    } else {
        ew->timer2 = 0.0f;
    }
}

/* Gets up from the floor: type 1 after a fall, type 0 after creeping (EnemyEDPickgirlRevival). Then she follows him. */
// XBOX 0x000b8ae0 PC 0x004b43a0
static void EnemyPickgirlControlRise(sfObj *obj)
{
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_WLKC);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyObjSetCenterHeight(obj, CRAWL_SIZE);
        EnemyClMovePartChangeSize(obj, CRAWL_SIZE);
        EnemyObjTargetPosIsCenter(obj);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyObjSetMode(obj, PICKGIRL_MODE_CRAWL_END);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
        EnemyObjNextSubStep(obj);
        break;
    case RISE_GET_UP:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, PICKGIRL_STEP_CHASE);
        break;
    }
}

/* Something holy has struck her down: a candle or the medallion (EnemyPickgirlCheckExorcismDamage), or a silver bullet. Like DOWN, but she lies for
   10 to 20 minutes, does not stir, and he has to stand in her hair for 20 seconds until she seizes him. */
// XBOX 0x000bb880 PC 0x004b70c0
static void EnemyPickgirlControlExorcismDown(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyClExistPlayerMove(obj);
        EnemyGhostCommonStainDisappear(obj);
        EnemyGhostCommonStickyCut(obj);
        EnemyGhostCommonSoundStop(obj);
        EnemyGhostCommonPlayerRelease();
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyGhostCommonSetTransparency(obj, 0.0f);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_XXC1);
        EnemyClSetPriority(obj, EN_CL_PRIO_HEAVY);
        EnemyObjSetCenterHeight(obj, METER(0.3f));
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyGhostCommonEnterPointUnlock(obj);
        EnemyObjSetMode(obj, PICKGIRL_MODE_DAMAGE);
        EnemyPickgirlIgnoreHairTarget(obj);
        EnemyPickgirlHeadControlStop(obj);
        EnemyBattleAttackEndAll(obj);
        EnemyBattleResetExorcismDamage(obj);
        EnemySoundCallT(obj, SE_PICKGIRL_HIT_S);
        ew->timer2 = 0.0f;
        ew->down_count = 0;
        EnemyObjNextSubStep(obj);
        break;
    case EXORCISM_FALL:
        if (EnemyAnimeIsEnd(obj) || EnemyAnimeIsLoop(obj)) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_DNT);
            if (EnemyBattleHP(obj) <= 0.0f) {
                EnemyGhostCommonSetDownTimer(obj, (sgMathRandF() + 1.0f) * 600.0f);
            } else {                        /* never: whatever brings her here has taken all her health */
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
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_UPD);
            EnemyObjNextSubStep(obj);
        }
        break;
    case EXORCISM_GET_UP:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDPickgirlRevival, obj);
        return;
    }

    if (EnemyBattleCheckExorcismDamage(obj, 0, 1.0f) > 0.0f) {              /* a candle is still near: her time grows, up to 5 minutes */
        EnemyBattleResetExorcismDamage(obj);
        if (EnemyGhostCommonDownTimer(obj) < 300.0f) EnemyGhostCommonAddDownTimer(obj, sgMathRandF());
        ew->timer2 = 0.0f;
        if (EnemyObjSubStep(obj) == EXORCISM_RISE) EnemyObjSetSubStep(obj, EXORCISM_LIE);
    }
    if (check_hit_hair(obj)) {
        ew->timer2 += dt;
        if (ew->timer2 > 20.0f) EnemyPickgirlToCapture(obj);
    } else {
        ew->timer2 = 0.0f;
    }
}

/* She has been hit while she crawled or crept. Without endurance she lies then (DOWN); otherwise, the likelier the more health she has, she gets up
   and bites him, or else goes on crawling. From the fifth to eighth hit on without crawling on in between (continuity_count) further hits do not stop
   her getting up. An uncharged
   attack with the pickaxe always takes all her endurance. */
// XBOX 0x000bbbf0 PC 0x004b7410
static void EnemyPickgirlControlCrawlDamage(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    EnemyBattleDamage bd;
    int d;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetMode(obj, PICKGIRL_MODE_CRAWL_END);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyBattleDamageSynthesize(&bd, obj);
        if (bd.kind == BAK_PLAYER_PICK) bd.damage += EnemyBattleMaxEndurance(obj);
        if (EnemyBattleDamageSoundType(bd.kind)) {
            EnemySoundCallT(obj, SE_PICKGIRL_HIT);
        } else {
            EnemySoundCallTR(obj, SE_PICKGIRL_HIT_S, 1.0f);
        }
        if (EnemyBattleReduceHP(obj, bd.damage) <= 0.0f) d = 1;
        else d = 0;
        if (BattleAttackStrength(bd.kind) == BATTLE_STRENGTH_CHARGED) {
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_WKD2);
        } else {
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_WKD1);
        }
        ew->continuity_count++;
        if (d) {
            EnemyObjSetSubStep(obj, CRAWL_DAMAGE_DOWN);
        } else if (EnemyBattleEndurance(obj) > 0.0f && EnemyBattleDiceHP(obj, 0.0f, 100.0f)) {
            if (ew->continuity_count >= (sgMathRandI() & 3) + 5) EnemyObjSetCondition(obj, ENEMY_CONDITION_INVINCIBLE);
            EnemyObjSetSubStep(obj, CRAWL_DAMAGE_GET_UP);
        } else {
            EnemyObjNextSubStep(obj);
        }
        break;
    case CRAWL_DAMAGE_GO_ON:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, PICKGIRL_STEP_CRAWL);
        break;
    case CRAWL_DAMAGE_GET_UP:
        if (EnemyAnimeIsEndSoon(obj, 0.5f)) EnemyPickgirlToCapture(obj);
        break;
    case CRAWL_DAMAGE_DOWN:
        if (EnemyAnimeIsEndSoon(obj, 0.5f)) {
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_ROTD);
            EnemyObjSetStep(obj, PICKGIRL_STEP_DOWN);
        }
        break;
    }
}

/* A sword pins her to the floor (player_sword.c). She moans, and now and then she writhes. When the player pulls the sword out she soon gets up. */
// XBOX 0x000b8b90 PC 0x004b4450
static void EnemyPickgirlControlFinished(sfObj *obj)
{
    EnemyPickgirlWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyGhostCommonSoundCall(obj, SE_PICKGIRL_PINNED);
    /* fall through */
    case FINISHED_NOW:
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        EnemyClMovePartChangeSize(obj, 0.0f);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
        if (EnemyObjSubStep(obj) == FINISHED_NOW) {
            ew->timer = 1.0f;
            EnemyObjSetSubStep(obj, FINISHED_BEFORE);
            break;
        }
        EnemyObjNextSubStep(obj);
    /* fall through */
    case FINISHED_WRITHE:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyGhostCommonSoundCall(obj, SE_PICKGIRL_PINNED);
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_DNT);
            EnemyObjNextSubStep(obj);
        }
    /* fall through */
    case FINISHED_LIE:
        if (EnemyGhostCheckRemoveSword(obj)) {
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_ROTD);
            ew->down_count = 0;
            EnemyGhostCommonSoundStop(obj);
            EnemyObjSetStep(obj, PICKGIRL_STEP_DOWN);
            EnemyObjSetSubStep(obj, DOWN_RELEASED);
            break;
        }
        if (EnemyObjAnimeNum(obj) != EN_GIRL_ANM_TDM && sgMathRandF() < 0.001f) {
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_TDM + ew->falling_direction);
            EnemyObjSetSubStep(obj, FINISHED_WRITHE);
        }
        break;
    case FINISHED_BEFORE:
        ew->timer -= EnemySecondPerFrame();
        if (ew->timer <= 0.0f) {
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_TDM);
            EnemySoundCallT(obj, SE_PICKGIRL_HIT);
            EnemyObjSetSubStep(obj, FINISHED_WRITHE);
        }
        break;
    }
}

/* In scene 20 of the subway she is not there until the demo there is over (check_event_flag); then she floats about like the others. */
// XBOX 0x000b8e30 PC 0x004b46f0
static void EnemyPickgirlControlEvent(sfObj *obj)
{
    if (check_event_flag()) {
        EnemyControlEntry(obj);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyObjSetStep(obj, PICKGIRL_STEP_INIT);
    }
}

/* Floats on the spot and looks at the player, until he is within 5 m and no wall is in between; then she follows him. For the two scenes of the
   subway (appear_check_sb), and after FLAG_WAIT. */
// XBOX 0x000b8e90 PC 0x004b4750
static void EnemyPickgirlControlWait(sfObj *obj)
{
    float *pos, *ppos;

    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_NT);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonSetHeight(obj, NORMAL_HEIGHT);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
        EnemyObjSetMode(obj, PICKGIRL_MODE_NORMAL);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyPickgirlHeadControlStart(obj);
        EnemyObjNextSubStep(obj);
        break;
    case WAIT_LOOK:
        if (EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(5.0f) && !EnemyClCheckHitOnlyWall(0, pos, ppos)) {
            EnemyObjSetStep(obj, PICKGIRL_STEP_CHASE);
        }
        break;
    }
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, EnemySecondPerFrame() * (PI / 2));
}

/* Not there until its event flag allows it (IF_FLAG, IF_NOT_FLAG in the tables of the scenes). */
// XBOX 0x000b8fc0 PC 0x004b4880
static void EnemyPickgirlControlFlagWait(sfObj *obj)
{
    if (EnemyManageCheckEventFlag(obj)) {
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyObjSetStep(obj, PICKGIRL_STEP_WAIT);
    }
}

/* Her curse: hurts the player when he is near (player_battle_curse.c), twice as much while she comes out of a wall. It works from inside
   a wall too; not while she falls, lies or holds him. */
// XBOX 0x000b9000 PC 0x004b48c0
static void EnemyPickgirlSetExtentDamage(sfObj *obj)
{
    int anime;
    float d;

    d = 1.0f;
    switch (EnemyObjStep(obj)) {
    case PICKGIRL_STEP_APPEAR_FROM_WALL:
        d = 2.0f;
        break;
    }
    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_DAMAGE:
        anime = EnemyObjAnimeNum(obj);
        if ((anime >= EN_GIRL_ANM_XXP1 && anime <= EN_GIRL_ANM_XXC1) || anime == EN_GIRL_ANM_DNT || anime == EN_GIRL_ANM_ROTD) break;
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

/* What candles and the medallion do to her (exorcism_damage): she loses health, ten times that number, and is slowed down. Without health she falls
   (EXORCISM_DOWN), also if she was just getting up; but not inside a wall, half out of it, or pinned down. */
// XBOX 0x000b90a0 PC 0x004b4960
static void EnemyPickgirlCheckExorcismDamage(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    float d;

    ew = EnemyObjWork(obj);
    d = EnemyBattleGetExorcismDamage(obj);
    if (d > 0.0f) {
        if (EnemyBattleReduceHPOnly(obj, d * 10.0f) <= 0.0f) {
            if (EnemyObjCondition(obj) == ENEMY_CONDITION_HIDDEN) return;
            switch (EnemyObjStep(obj)) {
            case PICKGIRL_STEP_EXORCISM_DOWN:
                EnemyBattleResetExorcismDamage(obj);
                if (EnemyGhostCommonDownTimer(obj) < 300.0f) EnemyGhostCommonSetDownTimer(obj, 300.0f);
                if (EnemyObjSubStep(obj) == EXORCISM_RISE) {
                    EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
                    EnemyObjSetSubStep(obj, EXORCISM_LIE);
                }
                break;
            case PICKGIRL_STEP_FINISHED:
                break;
            case PICKGIRL_STEP_DOWN:
                if (EnemyObjSubStep(obj) != DOWN_GET_UP) {
                    EnemyObjSetStep(obj, PICKGIRL_STEP_EXORCISM_DOWN);
                    EnemyObjSetSubStep(obj, EXORCISM_FALL);
                } else {
                    EnemyObjSetStep(obj, PICKGIRL_STEP_EXORCISM_DOWN);
                }
                break;
            case PICKGIRL_STEP_APPEAR_FROM_WALL:
                if (!EnemyGhostCommonCheckAppearFinish(obj)) break;
            /* fall through */
            default:
                EnemyObjSetStep(obj, PICKGIRL_STEP_EXORCISM_DOWN);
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

/* Does she notice the player (then she hunts him), or, if she hunts him, has she lost him? dist_limit and angle_limit: so far she sees him, and so
   far to either side; dist_limit2: so near she need not see him. (EnemyIsPlayerStealthily never says yes: nothing sets PlayerUIWork.silent. So the
   shorter distances for a player who sneaks never count.) */
// XBOX 0x000bbe80 PC 0x004b76b0
static void EnemyPickgirlSetEventPlayerCheck(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    EnemySenseData *es;

    ew = EnemyObjWork(obj);
    es = ew->player_check;
    es->pos = EnemyObjCharaCenterPos(obj);
    es->rot = EnemyObjCharaRot(obj);
    es->check_height = METER(1.0f);
    es->player = ENEMY_PLAYER_TYPE_PLAYER;
    switch (EnemyObjStep(obj)) {
    default:
        if (EnemyIsPlayerStealthily(ENEMY_PLAYER_TYPE_PLAYER)) {
            es->dist_limit = METER(5.0f);
            es->dist_limit2 = METER(1.0f);
            es->angle_limit = PI / 4;
        } else {
            es->dist_limit = METER(5.0f);
            es->dist_limit2 = METER(3.0f);
            es->angle_limit = PI * 3 / 8;
        }
        es->type = EN_SENSE_TYPE_SIGHT_OF_PLAYER;
        EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, PICKGIRL_STEP_CHASE);
        break;
    case PICKGIRL_STEP_CHASE:
        es->dist_limit = METER(10.0f);
        es->dist_limit2 = METER(5.0f);
        es->angle_limit = PI / 2;
        if (EnemyObjSubStep(obj) < 4) es->type = EN_SENSE_TYPE_NOSIGHT_OF_PLAYER;       /* always: CHASE has no sub step above CHASE_GO */
        else es->type = EN_SENSE_TYPE_SIGHT_OF_PLAYER;
        EnemyEventSet(EnemyEDSenseTest, es, EnemyEDPickgirlMissingInChase, obj);
        break;
    case PICKGIRL_STEP_CRAWL:
        if (EnemyIsPlayerStealthily(ENEMY_PLAYER_TYPE_PLAYER)) {
            es->dist_limit = METER(2.0f);
            es->dist_limit2 = METER(1.0f);
            es->angle_limit = PI / 4;
        } else {
            es->dist_limit = METER(3.0f);
            es->dist_limit2 = METER(1.5f);
            es->angle_limit = PI / 2;
        }
        es->type = EN_SENSE_TYPE_SIGHT_OF_PLAYER;
        EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, PICKGIRL_STEP_CRAWL_CHASE);
        break;
    case PICKGIRL_STEP_CRAWL_CHASE:         /* never reached: that step does not call this; it gives up at 10 m by itself */
        es->dist_limit = METER(10.0f);
        es->dist_limit2 = METER(3.0f);
        es->angle_limit = PI / 2;
        es->type = EN_SENSE_TYPE_NOSIGHT_OF_PLAYER;
        EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, PICKGIRL_STEP_CRAWL);
        break;
    }
}

/* Seizes him (ATTACK) as soon as she sees him within 1.2 m and 45 degrees to either side. Unlike MULTI she does not ask whether he can be attacked
   now, nor whether another enemy is at him. (dist_limit2 hardly counts: it is measured to his feet, from about 1.8 m above the floor.) */
// XBOX 0x000b9260 PC 0x004b4ae0
static void EnemyPickgirlSetEventAttackCheck(sfObj *obj)
{
    EnemyPickgirlWork *ew;
    EnemySenseData *es;

    ew = EnemyObjWork(obj);
    es = ew->player_check2;
    es->pos = EnemyObjCharaCenterPos(obj);
    es->rot = EnemyObjCharaRot(obj);
    es->dist_limit = METER(1.2f);
    es->dist_limit2 = METER(0.3f);
    es->angle_limit = PI / 4;
    es->check_height = METER(1.0f);
    es->type = EN_SENSE_TYPE_SIGHT_OF_PLAYER;
    es->player = ENEMY_PLAYER_TYPE_PLAYER;
    EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, PICKGIRL_STEP_ATTACK);
}

/* Registers what a hit will do to her in this frame. As a rule that is the step DAMAGE, while she crawls or creeps CRAWL_DAMAGE. While she gets up or
   is INVINCIBLE, and in the first half second of the bite or of CAPTURE2's grip, it only costs health; in the wall, half out of it and pinned down it
   does nothing. */
// XBOX 0x000bc040 PC 0x004b7810
static void EnemyPickgirlSetEventDamageCheck(sfObj *obj)
{
    EnemyPickgirlWork *ew;

    if (EnemyObjCondition(obj) == ENEMY_CONDITION_INVINCIBLE || EnemyObjCondition(obj) == ENEMY_CONDITION_RISE) {
        EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDBattleDamageReduceHP, obj);
        return;
    }
    ew = EnemyObjWork(obj);
    switch (EnemyObjStep(obj)) {
    case PICKGIRL_STEP_APPEAR_FROM_WALL:
        if (!EnemyGhostCommonCheckAppearFinish(obj)) break;
    /* fall through */
    case PICKGIRL_STEP_WANDER:
    case PICKGIRL_STEP_CHASE:
    case PICKGIRL_STEP_ATTACK:
    case PICKGIRL_STEP_CONFRONT:
    case PICKGIRL_STEP_VACANT:
    case PICKGIRL_STEP_THROUGH_WALL:
    case PICKGIRL_STEP_WAIT:
        EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, PICKGIRL_STEP_DAMAGE);
        break;
    case PICKGIRL_STEP_CAPTURE:
    case PICKGIRL_STEP_CAPTURE2:
    case PICKGIRL_STEP_CAPTURE3:
        if ((EnemyObjAnimeNum(obj) == EN_GIRL_ANM_ATT1B || EnemyObjAnimeNum(obj) == EN_GIRL_ANM_ATT2B) && ew->timer > 0.0f) {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDBattleDamageReduceHP, obj);
        } else {
            EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, PICKGIRL_STEP_DAMAGE);
        }
        break;
    case PICKGIRL_STEP_DAMAGE:
        EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDPickgirlAdditionalDamage, obj);
        break;
    case PICKGIRL_STEP_DOWN:
    case PICKGIRL_STEP_EXORCISM_DOWN:
        EnemyEventSet(EnemyEDGhostCheckFinish, obj, EnemyEDPickgirlFinish, obj);
        EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDPickgirlAdditionalDamageDown, obj);
        break;
    case PICKGIRL_STEP_CRAWL:
    case PICKGIRL_STEP_CRAWL_CHASE:
    case PICKGIRL_STEP_TREPANG:
    case PICKGIRL_STEP_CRAWL_DAMAGE:
        EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, PICKGIRL_STEP_CRAWL_DAMAGE);
        break;
    }
}

/* ---------------------------------------------------------------- what registered events do. EnemyObjCheckAndSetStepChangeFlag returns 1 if
   something else has changed the step in this frame already */

/* These two: she has arrived, a new place to go to. XBOX: both are folded with EnemyEDMultiWanderResetTarget of en_multi.c and
   EnemyEDPrevSubStep of en_eventdrive.c, which have the same text: the three callers register 0xb3640, a place among en_multi.c's functions. */
// XBOX 0x000b3640 PC 0x004b4b40
static void EnemyEDPickgirlWanderResetTarget(void *obj, int result) { if (!EnemyObjCheckAndSetStepChangeFlag(obj)) EnemyObjPrevSubStep(obj); }
static void EnemyEDPickgirlCrawlResetTarget(void *obj, int result) { if (!EnemyObjCheckAndSetStepChangeFlag(obj)) EnemyObjPrevSubStep(obj); }

/* She has lost him: not seen within 10 m, nor within 5 m of her. She goes on in the wall if she is inside one; otherwise the hunt begins again. As
   that happens in every frame until she finds him, she stays slow meanwhile. */
// XBOX 0x000b92d0 PC 0x004b4b60
static void EnemyEDPickgirlMissingInChase(void *obj, int result)
{
    float *pos;

    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    pos = EnemyObjCharaCenterPos(obj);
    if (EnemyClCheckInWall(pos)) {
        EnemyObjSetStep(obj, PICKGIRL_STEP_CHASE_IN_WALL);
    } else {
        EnemyObjSetSubStep(obj, ENEMY_SUB_STEP_BEGIN);
    }
}

/* She has reached out: does she get hold of him? Her hand must be past his heart or within 40 cm of it, and he must have his face or his back to her.
   Then he is turned exactly so, and held for 4 seconds at most. */
// XBOX 0x000b9310 PC 0x004b4ba0
static void EnemyEDPickgirlAttackStep1(void *obj, int result)
{
    EnemyPickgirlWork *ew;
    sgVec4 tpos, ppos, dir, vec, rot;
    float d, d2;

    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    ew = EnemyObjWork(obj);
    EnemyObjGetCharaBonePos(obj, PICKGIRL_BONE_HAND, tpos);
    EnemyQuatToVectorZ(dir, EnemyObjCharaRot(obj));
    d = EnemyGetPlayerDirDiff2XZ(ENEMY_PLAYER_TYPE_PLAYER, dir);
    if (!EnemyIsPlayerInDamage(ENEMY_PLAYER_TYPE_PLAYER) && EnemyGhostCommonCheckPlayerArrival(obj, METER(-1.0f)) &&
        (d <= -COS45 || d >= COS45)) {
        EnemyGhostCommonPlayerBattleHitGetHeartPos(ppos);
        sgVector3Sub(vec, ppos, tpos);
        d2 = sgVector3Dot(vec, dir);
        if ((d2 <= 0.0f || EnemyMeasureTargetDistXZSq(ppos, tpos) <= 80.0f * 80.0f) &&
            EnemyGhostCommonPlayerBattleHitHoldSetHeart(4.0f, EnemyParameterAttackPoint(ENEMY_KIND_PICKGIRL, EnemyObjParameterType(obj), 1))) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_SEIZE);
            EnemyObjTurnToPlayerHorizontal(obj, ENEMY_PLAYER_TYPE_PLAYER, EnemyObjCharaPos(obj), 1.0f);
            if (d < 0.0f) d = PI;
            else d = 0.0f;
            EnemyPlayerTurnAngle(ENEMY_PLAYER_TYPE_PLAYER, sgMathAngleRegulateF(EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER) + d));
            EnemyObjGetCharaBonePos(obj, PICKGIRL_BONE_HAND, tpos);
            EnemyGhostCommonPlayerBattleHitSetHeartPos(tpos);
            EnemyGhostCommonSoundCall(obj, SE_PICKGIRL_SEIZE);
            EnemyClIgnorePlayerMove(obj);
            EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
            EnemyObjSetMode(obj, PICKGIRL_MODE_SEIZE);
            /* attack_pos: where his heart is, from her */
            sgVector3Sub(tpos, tpos, EnemyObjCharaPos(obj));
            sgQuatConjugate(rot, EnemyObjCharaRot(obj));
            sgQuatMulVector(ew->attack_pos, rot, tpos);
            EnemyPickgirlIgnoreHairTargetSlow(obj);
            EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_ATT1B);
            ew->timer = 0.5f;
            EnemyObjNextSubStep(obj);
            return;
        }
    }
    EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_ATT1C);
    EnemyObjSetSubStep(obj, ATTACK_MISSED);
}

/* The same for the bite: his heart must be within 80 cm of her mouth, and he must have his face to her. If not, she goes on trying until `timer` has
   run out: a second after CAPTURE3, otherwise only this once. */
// XBOX 0x000b95e0 PC 0x004b4e80
static void EnemyEDPickgirlAttack2Step1(void *obj, int result)
{
    EnemyPickgirlWork *ew;
    sgVec4 tpos, ppos, dir, rot;

    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    ew = EnemyObjWork(obj);
    EnemyObjGetCharaRot(obj, rot);
    sgQuatMulVector(dir, rot, bite_pos);
    sgVector3Add(tpos, EnemyObjCharaPos(obj), dir);
    EnemyQuatToVectorZ(dir, rot);
    EnemyGhostCommonPlayerBattleHitGetHeartPos(ppos);
    if (!EnemyIsPlayerInDamage(ENEMY_PLAYER_TYPE_PLAYER) && EnemyGhostCommonCheckPlayerArrival(obj, METER(-1.0f)) &&
        EnemyMeasureTargetDistSq(ppos, tpos) <= 160.0f * 160.0f && EnemyGetPlayerDirDiff2XZ(ENEMY_PLAYER_TYPE_PLAYER, dir) <= -COS45 &&
        EnemyGhostCommonPlayerBattleHitHoldSetHeart(4.0f, EnemyParameterAttackPoint(ENEMY_KIND_PICKGIRL, EnemyObjParameterType(obj), 2))) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_SEIZE);
        EnemyPlayerTurnAngle(ENEMY_PLAYER_TYPE_PLAYER, sgMathAngleRegulateF(EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER) + PI));
        EnemyGhostCommonPlayerBattleHitSetHeartPos(tpos);
        EnemyGhostCommonSoundCall(obj, SE_PICKGIRL_SEIZE);
        EnemyClIgnorePlayerMove(obj);
        EnemyObjSetMode(obj, PICKGIRL_MODE_SEIZE);
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_ATT2B);
        EnemyPickgirlIgnoreHairTargetSlow(obj);
        EnemyBattleAddHP(obj, 50.0f);
        ew->timer = 0.5f;
        EnemyObjNextSubStep(obj);
        return;
    }
    ew->timer -= EnemySecondPerFrame();
    if (ew->timer <= 0.0f) {
        EnemyGhostCommonSetHeight(obj, NORMAL_HEIGHT);
        EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_ATT2C);
        EnemyObjSetSubStep(obj, ATTACK_MISSED);
    }
}

/* The attack by hand is over. As long as she has never held him, she goes on at him; later she mostly leaves him alone for a while (VACANT); else she
   goes into a wall, the likelier the less health she has, or at him again. */
// XBOX 0x000b9840 PC 0x004b50e0
static void EnemyEDPickgirlAttackEnd(void *obj, int result)
{
    EnemyPickgirlWork *ew;

    ew = EnemyObjWork(obj);
    EnemyPickgirlIgnoreHairTarget(obj);
    EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
    EnemyClExistPlayerMove(obj);
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    if (!ew->attack_success) {
        if (sgMathRandF() < 0.3f) {
            EnemyObjSetStep(obj, PICKGIRL_STEP_CHASE);
        } else {
            EnemyObjSetStep(obj, PICKGIRL_STEP_CONFRONT);
        }
    } else if (EnemyObjSubStep(obj) == ATTACK_MISSED || sgMathRandF() < 0.7f) {
        EnemyObjSetStep(obj, PICKGIRL_STEP_VACANT);
    } else if (!EnemyBattleDiceHP(obj, 0.0f, 100.0f)) {
        EnemyObjSetStep(obj, PICKGIRL_STEP_THROUGH_WALL);
    } else {
        EnemyObjSetStep(obj, PICKGIRL_STEP_CONFRONT);
    }
}

/* She has bitten him: into a wall, the likelier the less health she has, or at him again. */
// XBOX 0x000b9930 PC 0x004b51d0
static void EnemyEDPickgirlAttackEnd2(void *obj, int result)
{
    EnemyPickgirlWork *ew;                  /* set, but never read */

    ew = EnemyObjWork(obj);
    EnemyPickgirlIgnoreHairTarget(obj);
    EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
    EnemyClExistPlayerMove(obj);
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    if (!EnemyBattleDiceHP(obj, 0.0f, 100.0f)) {
        EnemyObjSetStep(obj, PICKGIRL_STEP_THROUGH_WALL);
    } else {
        EnemyObjSetStep(obj, PICKGIRL_STEP_CONFRONT);
    }
}

/* She has missed him, with her hair out. If he has his back to her she tries it by hand (CAPTURE2), otherwise she faces him again. */
// XBOX 0x000b99c0 PC 0x004b5260
static void EnemyEDPickgirlAttackEnd3(void *obj, int result)
{
    EnemyPickgirlWork *ew;                  /* set, but never read */
    sgVec4 dir;
    float d;

    ew = EnemyObjWork(obj);
    EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
    EnemyClExistPlayerMove(obj);
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    EnemyQuatToVectorZ(dir, EnemyObjCharaRot(obj));
    d = EnemyGetPlayerDirDiff2XZ(ENEMY_PLAYER_TYPE_PLAYER, dir);
    if (d < COS45) {
        EnemyObjSetStep(obj, PICKGIRL_STEP_CONFRONT);
    } else {
        EnemyObjSetStep(obj, PICKGIRL_STEP_CAPTURE2);
    }
}

/* Hit again while she still reacts to the last hit (compare EnemyPickgirlControlDamage). While she is falling it only costs health and pushes her. */
// XBOX 0x000b9a40 PC 0x004b52e0
static void EnemyEDPickgirlAdditionalDamage(void *obj, int result)
{
    EnemyPickgirlWork *ew;
    EnemyBattleDamage bd;
    sgVec4 dir, rrot;
    int d, nextstep;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    if (BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT) EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
    if (EnemyBattleReduceHP(obj, bd.damage) <= 0.0f) d = 1;
    else d = 0;
    sgVector3Scale(dir, bd.dir, bd.shock);
    sgVector3Add(ew->hitback, ew->hitback, dir);
    if (EnemyBattleDamageSoundType(bd.kind)) {
        EnemySoundCallT(obj, SE_PICKGIRL_HIT);
    } else {
        EnemySoundCallTR(obj, SE_PICKGIRL_HIT_S, 1.0f);
    }
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    if (EnemyObjStep(obj) != PICKGIRL_STEP_DAMAGE) EnemyObjSetStep(obj, PICKGIRL_STEP_DAMAGE);
    if (EnemyObjSubStep(obj) != DAMAGE_FALL) {
        sgQuatConjugate(rrot, EnemyObjCharaRot(obj));
        sgQuatMulVector(dir, rrot, bd.dir);
        nextstep = set_damage_anime(obj, &bd, dir[2], d);
        if (nextstep == DAMAGE_FALL) {
            EnemyObjSetCenterHeight(obj, METER(0.3f));
            EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
            EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        }
        if (nextstep == DAMAGE_FALL && EnemyBattleDamageIsExorcism(bd.kind)) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
            EnemyObjSetStep(obj, PICKGIRL_STEP_EXORCISM_DOWN);
            EnemyObjSetSubStep(obj, EXORCISM_FALL);
        } else {
            EnemyObjSetSubStep(obj, nextstep);
        }
        ew->timer = 0.0f;
    }
}

/* Hit while she lies. A finishing attack or a silver bullet takes all her health. An ordinary hit in DOWN halves the time she still lies, and up to 2
   seconds are added. Without health at least half a minute is left then, until she stirs (DOWN_LIE); with health left the fifth to eighth hit
   (continuity_count) makes her get up, whatever he does: within two seconds, or up to seven if she has stirred. A silver bullet gives her 10 to 20
   minutes. */
// XBOX 0x000b9bf0 PC 0x004b54c0
static void EnemyEDPickgirlAdditionalDamageDown(void *obj, int result)
{
    EnemyPickgirlWork *ew;
    EnemyBattleDamage bd;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    EnemyBattleReduceHP(obj, bd.damage);
    if (BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT || BattleAttackIsFinish(bd.kind)) {
        EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
    }
    switch (EnemyBattleDamageSoundType(bd.kind)) {
    case EN_DAMAGE_SOUND_QUIET:
        EnemySoundCallTR(obj, SE_PICKGIRL_HIT_S, 1.0f);
        break;
    case EN_DAMAGE_SOUND_FINISH:
        EnemySoundCallFinishT(obj, SE_PICKGIRL_HIT);
        break;
    default:
        EnemySoundCallT(obj, SE_PICKGIRL_HIT);
        break;
    }
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_ROTD);
    if (EnemyObjStep(obj) != PICKGIRL_STEP_EXORCISM_DOWN) {
        if (!BattleAttackIsExorcism(bd.kind)) {
            EnemyGhostCommonSetDownTimer(obj, EnemyGhostCommonDownTimer(obj) * 0.5f);
        } else {
            EnemyGhostCommonSetDownTimer(obj, (sgMathRandF() + 1.0f) * 600.0f);
            EnemyObjSetStep(obj, PICKGIRL_STEP_EXORCISM_DOWN);
            EnemyObjSetSubStep(obj, EXORCISM_LIE);
        }
    }
    ew->continuity_count++;
    if (EnemyBattleHP(obj) <= 0.0f) {
        if (EnemyGhostCommonDownTimer(obj) < 27.0f) {
            EnemyGhostCommonSetDownTimer(obj, 30.0f);
        } else {
            EnemyGhostCommonAddDownTimer(obj, 3.0f);
        }
    } else if (ew->continuity_count >= (sgMathRandI() & 3) + 5) {             /* enough of it: now she gets up */
        EnemyObjSetCondition(obj, ENEMY_CONDITION_INVINCIBLE);
        EnemyGhostCommonSetDownTimer(obj, 0.0f);
    }
    EnemyGhostCommonAddDownTimer(obj, sgMathRandF() * 2.0f);
}

/* The player has begun to pin her down; the sword goes in later (PlayerSwordStatMain). */
// XBOX 0x000b9df0 PC 0x004b56c0
static void EnemyEDPickgirlFinish(void *obj, int result)
{
    EnemyPickgirlWork *ew;                  /* set, but never read */

    ew = EnemyObjWork(obj);
    EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
    EnemyEffectSetBloodPool(EnemyObjTargetPos(obj), METER(0.3f));
    EnemyObjCheckAndSetStepChangeFlag(obj);
    EnemyObjSetStep(obj, PICKGIRL_STEP_FINISHED);
    EnemyObjSetSubStep(obj, FINISHED_NOW);
}

/* She has got up. If she had no health left she gets half of it back; else a part of it, a quarter at most, the less the higher down_count is.
   Nothing while a candle or the medallion hurts her; but that never happens here, EnemyPickgirlCheckExorcismDamage comes first. Type 0 crawls first,
   unless she has crept already. */
// XBOX 0x000b9e50 PC 0x004b5720
static void EnemyEDPickgirlRevival(void *obj, int result)
{
    EnemyPickgirlWork *ew;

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
    EnemyGhostIgnoreFinishAndRemove(obj);
    if (EnemyObjStep(obj) != PICKGIRL_STEP_TREPANG && EnemyObjType(obj) < PICKGIRL_TYPE_NO_HAIR) {
        EnemyObjSetStep(obj, PICKGIRL_STEP_CRAWL);
    } else {
        EnemyObjSetStep(obj, PICKGIRL_STEP_RISE);
    }
}

/* He is close, or has hit her as she crawled: she gets up from the floor to bite him (CAPTURE3), with some health and all her endurance back. */
// XBOX 0x000b9f30 PC 0x004b5800
static void EnemyPickgirlToCapture(sfObj *obj)
{
    EnemyBattleResetExorcismDamage(obj);
    EnemyObjSetCenterHeight(obj, METER(0.3f));
    EnemyObjTargetPosIsCenter(obj);
    EnemyClMovePartChangeSize(obj, METER(0.3f));
    EnemyBattleAddHP(obj, EnemyBattleMaxEndurance(obj));
    EnemyObjSetStep(obj, PICKGIRL_STEP_CAPTURE3);
}

/* She gets up from crawling, with some health and all her endurance back; the caller waits for the end of the animation. */
// XBOX 0x000b9f80 PC 0x004b5850
static void EnemyPickgirlRiseFromCrawl(sfObj *obj)
{
    EnemyObjSetCenterHeight(obj, METER(0.3f));
    EnemyObjTargetPosIsCenter(obj);
    EnemyClMovePartChangeSize(obj, METER(0.3f));
    EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
    EnemyPickgirlAnimeSet(obj, EN_GIRL_ANM_WLKC);
    EnemyBattleAddHP(obj, EnemyBattleMaxEndurance(obj));
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
