/* sh4/game/enemy/jinmen/en_jinmen.c: the Gumheads ("jinmen", man face), ape-like enemies with a second head. They live in the building world, and
   in the second half of the game also in the forest and the subway.

   They change between walking upright (steps WANDER to AWAY) and running on all fours (WILD to AWAY4). One that notices the player walks round him
   (CAUTION) or leaps to and fro around him (KABADDI). From there it comes close (APPROACH), hits him (ATTACK) and backs off (AWAY). On all fours it
   also calls the others (GATHER). One attack keeps all within 10 m from planning another for three seconds (EnemyJinmenCanAttack). In the building
   world, one that is far above or below the player and not on the screen comes down again beside him (DESCENT).

   EnemyObjType 0 and 1 (EN_JIN_TYPE_NORMAL, ..._THIEF) are two bodies; type 1 is faster and steals from Henry. With EN_JIN_TYPE_GUARD added, types 2
   and 3, the same bodies stay where they were put (GUARD), and neither steals. EnemyObjType2, if it is one of JIN_CLUB_..., gives it a golf club of
   its own.

   EnemyJinmenHandle is called in every frame and runs one step from jinmen_jump_table (EnemyJinmenStep in en_jinmen.h). What ends a step is mostly
   registered with en_eventdrive.c: "when the animation is nearly over, go to that step". */
// TIE: EnemyJinmenControlWild (Xbox: two loads change places with the number of declarations in front of the file; docs/xbox/open-functions.md, "Ties",
//      says what a tie is. EnemyJinmenControlApproach4 is another: two of its places on the stack change. With the headers as they are
//      both match by their own text; one declaration more or less in a header can change that, and then the judge and the link put some in front of
//      the file)
#include "en_jinmen.h"
#include "en_hit_effect.h"

/* sounds */
#define SE_JIN_ATTACK    0xeac5
#define SE_JIN_DIE       0xeac7
#define SE_JIN_DAMAGE    0xeac8
#define SE_JIN_LAND      0xeac9
#define SE_JIN_FOOT      0xeaca
#define SE_JIN_EXCITE    0xeacb
#define SE_JIN_DAMAGE_S  0xeacc                         /* for damage that has no sound of its own, like the spray's */
#define SE_JIN_VOICE1    0xeeac                         /* these two go on until they are stopped */
#define SE_JIN_VOICE2    0xeeae

/* bones */
enum { JIN_BONE_WAIST = 8, JIN_BONE_CHEST = 9, JIN_BONE_HEAD = 0xb, JIN_BONE_HEAD2 = 0x16, JIN_BONE_HAND = 0x1e, JIN_BONE_FOOT_L = 0x21,
    JIN_BONE_FOOT_R = 0x22 };

/* how high above the floor others aim at it (EnemyObjTargetPosIsMovePart): upright, on all fours, lying. The first is also that of its middle */
#define STAND_HEIGHT  METER(0.8f)
#define FOUR_HEIGHT   120.0f                            /* 60 cm */
#define LIE_HEIGHT    METER(0.2f)
#define BODY_SIZE     60.0f                             /* 30 cm: radius of the ball it bumps into others with ... */
#define BODY_SIZE_RUN 120.0f                            /* ... and while it runs or leaps */

/* event flags: it has dropped this golf club, so it does not get it again */
#define EVENT_CLUB_MID_MASHY      65
#define EVENT_CLUB_MASHY_NIBLICK  66
#define EVENT_CLUB_PITCHER        67
#define EVENT_CLUB_PITCHING_WEDGE 68
#define EVENT_CLUB_SAND_WEDGE     69

/* EnemyObjType2: its own golf club */
#define JIN_CLUB_MID_MASHY      1
#define JIN_CLUB_MASHY_NIBLICK  2
#define JIN_CLUB_PITCHER        3
#define JIN_CLUB_PITCHING_WEDGE 4
#define JIN_CLUB_SAND_WEDGE     5

/* wp_type in ATTACK and ATTACK4: the attack, counted from BAK_JIN_SCRATCH */
#define JIN_ATTACK_SCRATCH   0                          /* with the empty hand */
#define JIN_ATTACK_STRIKE    1                          /* with what is not one of JIN_LONG_WEAPONS. These two have the same animation */
#define JIN_ATTACK_STAB      2                          /* these two: with JIN_LONG_WEAPONS */
#define JIN_ATTACK_BRINGDOWN 3

/* EnemyJinmenCheckDescent: where the player is */
#define JIN_PLAYER_BELOW 1
#define JIN_PLAYER_ABOVE 2

/* The sub steps (EnemyObjSubStep), named after the step they belong to. Each step begins with ENEMY_SUB_STEP_BEGIN; DESCENT can also begin with
   DESCENT_FOLLOW. ..._ON_FOURS: goes down on all fours; ..._GET_UP: gets up from there, or from the ground (DOWN) */
#define DESCENT_WAIT         1                          /* still hidden */
#define DESCENT_FALL         2
#define DESCENT_LANDED       3                          /* these three: until the animation is nearly over; then CAUTION4 ... */
#define DESCENT_LANDED_GUARD 4                          /* ... GUARD ... */
#define DESCENT_LANDED_LEAP  5                          /* ... or LEAP */
#define DESCENT_FOLLOW  99                              /* the player is above it */
#define WANDER_PICK     1                               /* a new place to go to */
#define WANDER_WALK     2
#define WANDER_ON_FOURS 3
#define WANDER_LOOK     4
#define CAUTION_COME_NEAR   1
#define CAUTION_CHOOSE      2
#define CAUTION_ROUND_RIGHT 3
#define CAUTION_ROUND_LEFT  4
#define CAUTION_ON_FOURS    5
#define CAUTION_SEARCH_WAY  6
#define ANGRY_THREATEN  1
#define ANGRY_CHOOSE    2
#define APPROACH_WALK   1
#define ATTACK_GUARD    3                               /* EN_JIN_TYPE_GUARD: goes back to GUARD after it; the others (default) to AWAY */
#define AWAY_WALK       1
#define AWAY_WALK_LONGER 2
#define AWAY_TO_KABADDI 3                               /* these two: goes down on all fours for that step */
#define AWAY_TO_AWAY4   4
#define WILD_PICK       1
#define WILD_RUN        2
#define WILD_GET_UP     3
#define CAUTION4_WAIT      1
#define CAUTION4_LEAP_BACK 2
#define CAUTION4_GET_UP    3
#define KABADDI_LEAP    1
#define KABADDI_CHOOSE  2
#define KABADDI_RUN     3
#define KABADDI_GET_UP  4
#define SEARCH_WAIT     1
#define SEARCH_GET_UP   2
#define SEARCH_CHOOSE   3                               /* looks round, or screams? */
#define SEARCH_LOOK     4                               /* until that animation is over; then WANDER */
#define GATHER_ON_FOURS 1
#define GATHER_START    2
#define GATHER_RUN      3
#define APPROACH4_RUN   1
#define AWAY4_LEAP      1
#define AWAY4_LEAP_LONGER 2                             /* the same; EnemyEDJinmenBackStepEnd has set a new time once */
#define AWAY4_REST_START 3
#define AWAY4_REST      4
#define AWAY4_RUN_ATTACK 5
#define AWAY4_RUN       6
#define AWAY4_GET_UP       7                            /* then CAUTION ... */
#define AWAY4_GET_UP_GUARD 8                            /* ... or GUARD */
#define LEAP_START      1
#define LEAP_ON_FOURS   2
#define LEAP_RUN        3
#define DAMAGE_STAGGER  1
#define DAMAGE_FALL     2
#define DAMAGE_CHAINSAW 3
#define DAMAGE_RECOVER  4                               /* after the chain saw */
#define DAMAGE_STAIRS   5                               /* falls on a staircase */
#define DAMAGE_SPRAY    6
#define DOWN_LIE        1
#define DOWN_STRUGGLE   2
#define DOWN_GET_UP     3
#define DOWN_DIE        4
#define DOWN_SLIDE      5                               /* down a staircase */
#define DOWN_SLID       99                              /* ... and has come to its end: DOWN begins again */
#define GUARD_CHOOSE    1
#define GUARD_LOOK      2                               /* looks round, or gets up from all fours */
#define GUARD_GO_BACK   3
#define GUARD_STAND     4
#define GUARD_TOUCHED   5
#define GUARD_ON_FOURS  6
#define WAIT_HIDDEN     1
#define JUMP_WAIT       1
#define DEAD_DONE       1

/* what is to be done when the player is noticed, or lost: a function for EnemyEventSet, or the number of a step. */
typedef void (*EnemyJinmenNext)(void *, int);
#define NEXT_STEP(step) ((EnemyJinmenNext)(step))
#define NEXT_IS_STEP(func) ((u32)(func) < 0x100)

/* With these it stabs or strikes down (ATT2, ATT3). With anything else it only has ATT1, the hit with the empty hand. */
#define JIN_LONG_WEAPONS \
    case ITEM_IRON_PIPE: case ITEM_CUTTER_KNIFE: case ITEM_DRIVER: case ITEM_DRIVER_BROKEN: case ITEM_SPOON: case ITEM_SPOON_BROKEN: \
    case ITEM_MID_MASHY: case ITEM_MID_MASHY_BROKEN: case ITEM_MASHY_IRON: case ITEM_MASHY_IRON_BROKEN: case ITEM_MASHY: \
    case ITEM_MASHY_BROKEN: case ITEM_SPADE_MASHY: case ITEM_SPADE_MASHY_BROKEN: case ITEM_MASHY_NIBLICK: case ITEM_MASHY_NIBLICK_BROKEN: \
    case ITEM_PITCHER: case ITEM_PITCHER_BROKEN: case ITEM_NIBLICK: case ITEM_NIBLICK_BROKEN: case ITEM_PITCHING_WEDGE: \
    case ITEM_PITCHING_WEDGE_BROKEN: case ITEM_SAND_WEDGE: case ITEM_SAND_WEDGE_BROKEN: case ITEM_PUTTER: case ITEM_WINE_BOTTLE: \
    case ITEM_WINE_BOTTLE_BROKEN:

static void EnemyJinmenControl(sfObj *obj);
static void EnemyJinmenControlInit(sfObj *obj);
static void EnemyJinmenControlDescent(sfObj *obj);
static void EnemyJinmenControlWander(sfObj *obj);
static void EnemyJinmenControlCaution(sfObj *obj);
static void EnemyJinmenControlAngry(sfObj *obj);
static void EnemyJinmenControlApproach(sfObj *obj);
static void EnemyJinmenControlAttack(sfObj *obj);
static void EnemyJinmenControlAway(sfObj *obj);
static void EnemyJinmenControlWild(sfObj *obj);
static void EnemyJinmenControlCaution4(sfObj *obj);
static void EnemyJinmenControlKabaddi(sfObj *obj);
static void EnemyJinmenControlSearch(sfObj *obj);
static void EnemyJinmenControlGather(sfObj *obj);
static void EnemyJinmenControlApproach4(sfObj *obj);
static void EnemyJinmenControlAttack4(sfObj *obj);
static void EnemyJinmenControlAway4(sfObj *obj);
static void EnemyJinmenControlLeap(sfObj *obj);
static void EnemyJinmenControlDamage(sfObj *obj);
static void EnemyJinmenControlDown(sfObj *obj);
static void EnemyJinmenControlGuard(sfObj *obj);
static void EnemyJinmenControlWait(sfObj *obj);
static void EnemyJinmenControlNoMove(sfObj *obj);
static void EnemyJinmenControlJump(sfObj *obj);
static void EnemyJinmenControlFlagWait(sfObj *obj);
static void EnemyJinmenControlDead(sfObj *obj);
static int EnemyJinmenSearchPath(sfObj *obj, float *destination, float *target);
static int EnemyJinmenCheckDescent(sfObj *obj);
static int EnemyJinmenSetDescentPos(sfObj *obj);
static int EnemyJinmenCheckLeap(sfObj *obj);
static int EnemyJinmenCheckNarrowPassage(sfObj *obj);
static void EnemyJinmenHeadInit(sfObj *obj);
static void EnemyJinmenChangeHeadMode(sfObj *obj, int mode);
static void EnemyJinmenChangeHead2Mode(sfObj *obj, int mode);
static void EnemyJinmenChangeViewType(sfObj *obj, EnemyJinmenViewType type);
static void EnemyJinmenPassWeapon(sfObj *obj);
static void EnemyJinmenAnimeChangeHook(sfObj *obj);
static void EnemyJinmenAnimeUpdateHook(sfObj *obj);
static void EnemyJinmenHeadControl(sfObj *obj);
static void EnemyJinmenHead2Control(sfObj *obj);
static void EnemyJinmenHitCheck(sfObj *obj);
static void EnemyJinmenAnimeSet(sfObj *obj, int anime);
static void EnemyJinmenChangeAnimeSpeed(sfObj *obj);
static void EnemyJinmenAttackSet(sfObj *obj);
static int EnemyJinmenCheckGather(sfObj *obj);
static int EnemyJinmenCanAttack(sfObj *obj);
static void EnemyJinmenSetGather(sfObj *obj);
static void EnemyJinmenSetGatherA(sfObj *obj);
static void EnemyJinmenSoundStart(sfObj *obj);
static void EnemyJinmenSoundStop(sfObj *obj);
static void EnemyJinmenLeftItemSet(sfObj *obj);
static void EnemyJinmenFindPlayer(sfObj *obj, EnemyJinmenNext func);
static void EnemyJinmenNoFindPlayer(sfObj *obj, EnemyJinmenNext func);
static void EnemyJinmenFindPlayerAttack(sfObj *obj, EnemyJinmenNext func);
static void EnemyJinmenSetEventDamageCheck(sfObj *obj);
static void EnemyJinmenSetEventGather(sfObj *obj);
static EnemyBattleDamageAnimeNumber damage_anime(BattleDamageType type, float *dir, int down, int mode);
static int EnemyJinmenAddDamage(sfObj *obj, EnemyBattleDamage *bd);
static void EnemyJinmenSetStairsDown(sfObj *obj, float *normal);
static void EnemyEDJinmenAdditionalDamage(void *obj, int result);
static void EnemyEDJinmenAdditionalDamageDown(void *obj, int result);
static void EnemyEDJinmenRevival(void *obj, int result);
static void EnemyEDJinmenBackStepEnd(void *obj, int result);
static int EnemyEDJinmenCheckGather(void *obj);
static void EnemyEDJinmenGather(void *obj, int result);
static void EnemyEDJinmenExciteSoundCall(void *obj, int result);

/* ---------------------------------------------------------------- the animations: how far they carry it (rw_ by its feet, fm_ per frame) and
   when a foot comes down (fs_; the last number is its bone: 4 the right foot, 7 the left) */
static const EnemyRwMotion rw_wlk = { JIN_BONE_FOOT_R, JIN_BONE_FOOT_L, 1.2f, { { 18, EN_RW_LEFT_FOOT }, { 0x7fff, EN_RW_RIGHT_FOOT } } };
static const EnemyRwMotion rw_wlkarm = { JIN_BONE_FOOT_R, JIN_BONE_FOOT_L, 1.2f, { { 7, EN_RW_RIGHT_FOOT }, { 25, EN_RW_LEFT_FOOT },
    { 0x7fff, EN_RW_RIGHT_FOOT } } };
static const EnemyFootStepsData fs_wlk = { SE_JIN_FOOT, 4, { { 0, 1, 7 }, { 18, 1, 4 }, { 16, -1, 7 }, { 33, -1, 4 } } };
static const EnemyFootStepsData fs_wlkarm = { SE_JIN_FOOT, 4, { { 10, 1, 7 }, { 26, 1, 4 }, { 7, -1, 4 }, { 26, -1, 7 } } };
static const EnemyRwMotion rw_wlkb = { JIN_BONE_FOOT_R, JIN_BONE_FOOT_L, 1.2f, { { 14, EN_RW_RIGHT_FOOT }, { 34, EN_RW_LEFT_FOOT },
    { 0x7fff, EN_RW_RIGHT_FOOT } } };
static const EnemyFootStepsData fs_wlkb = { SE_JIN_FOOT, 4, { { 1, 1, 4 }, { 21, 1, 7 }, { 12, -1, 4 }, { 33, -1, 7 } } };
static const EnemyRwMotion rw_wlkr = { JIN_BONE_FOOT_R, JIN_BONE_FOOT_L, 1.2f, { { 20, EN_RW_RIGHT_FOOT }, { 0x7fff, EN_RW_LEFT_FOOT } } };
static const EnemyFootStepsData fs_wlkr = { SE_JIN_FOOT, 4, { { 0, 1, 4 }, { 19, 1, 7 }, { 16, -1, 4 }, { 35, -1, 7 } } };
static const EnemyRwMotion rw_wlkl = { JIN_BONE_FOOT_R, JIN_BONE_FOOT_L, 1.2f, { { 20, EN_RW_LEFT_FOOT }, { 0x7fff, EN_RW_RIGHT_FOOT } } };
static const EnemyFootStepsData fs_wlkl = { SE_JIN_FOOT, 4, { { 1, 1, 7 }, { 20, 1, 4 }, { 17, -1, 7 }, { 39, -1, 4 } } };
static const EnemyFmMotion fm_run = { 16, ENEMY_FM_PARAM_Z_ONLY, {
    3847, 3824, 2631, 5555, 6400, 6400, 6400, 6400, 6400, 6400, 6400, 719, 704, -48, -304, 2272 } };
static const EnemyFootStepsData fs_run = { SE_JIN_FOOT, 2, { { 0, 1, 4 }, { 11, 1, 7 } } };
static const EnemyFmMotion fm_runb = { 30, ENEMY_FM_PARAM_Z_ONLY, {
    -160, 418, 378, 378, 275, 275, 280, -7692, -8452, -9368, -5120, -5120, -5120, -5120, -5120, -5120, -5120, -5120, -4141, 1136, 1135, 741,
    281, 281, -237, -237, -237, -218, -218, -218 } };
static const EnemyFootStepsData fs_runb = { SE_JIN_FOOT, 2, { { 16, 1, 7 }, { 20, 1, 4 } } };
static const EnemyFmMotion fm_runr = { 24, ENEMY_FM_PARAM_X_ONLY, {
    0, 320, 208, -96, -815, -1184, -288, 8049, 10240, 10240, 10240, 10240, 5952, 5456, 7408, 8448, 7520, 496, 80, 263, 263, -384, -608,
    -128 } };
static const EnemyFootStepsData fs_runr = { SE_JIN_FOOT, 2, { { 11, 1, 4 }, { 13, 1, 7 } } };
static const EnemyFmMotion fm_runl = { 24, ENEMY_FM_PARAM_X_ONLY, {
    0, 320, 208, -96, -815, -1184, -288, -3247, -5120, -10240, -10240, -10240, -10240, -10240, -10240, -5120, -5120, 496, 80, 263, 263,
    -384, -608, -128 } };
static const EnemyFootStepsData fs_runl = { SE_JIN_FOOT, 2, { { 16, 1, 7 }, { 17, 1, 4 } } };
static const EnemyFmMotion fm_xxg1 = { 18, ENEMY_FM_PARAM_Z_ONLY, {
    -5120, -5120, -5120, -5120, -5120, -5120, -5120, -5120, -5120, -5120, -2048, -2048, -2048, -2048, -2048, -2048, -2048, -2048 } };
static const EnemyFmMotion fm_xxg2 = { 18, ENEMY_FM_PARAM_Z_ONLY, {
    5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 5120, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048 } };
static const EnemyFootStepsData fs_att2 = { SE_JIN_FOOT, 1, { { 17, 1, 7 } } };
static const EnemyFootStepsData fs_att3 = { SE_JIN_FOOT, 2, { { 24, 1, 7 }, { 34, 1, 4 } } };
static const EnemyFmMotion fm_ratt1 = { 47, ENEMY_FM_PARAM_Z_ONLY, {
    -39, 135, 271, 352, 408, 423, 384, 327, 199, 7751, 7495, 7680, 7680, 7680, 7680, 7680, 7680, 7680, 7680, 7680, 7680, 240, 640, 1152,
    784, 679, 512, 288, 128, 71, 24, -24, -48, -79, -103, -120, -128, -128, -160, -184, -199, -231, -216, -207, -192, -152, -103 } };
static const EnemyFootStepsData fs_ratt1 = { SE_JIN_FOOT, 2, { { 20, 1, 7 }, { 22, 1, 4 } } };
static const EnemyFmMotion fm_ratt3 = { 60, ENEMY_FM_PARAM_Z_ONLY, {
    -39, 39, 128, 192, 239, 272, 304, 312, 295, 288, 240, 207, 160, 135, 152, 135, 111, 96, 48, -32, -96, -175, 7416, 7279, 7680, 7680,
    7680, 7680, 7680, 7680, 7680, 7680, 7680, 7680, -1840, 640, 1152, 783, 679, 512, 288, 128, 71, 24, -24, -48, -79, -103, -120, -128,
    -128, -160, -184, -199, -231, -216, -207, -192, -152, -103 } };
static const EnemyFootStepsData fs_ratt3 = { SE_JIN_FOOT, 2, { { 33, 1, 7 }, { 35, 1, 4 } } };
static const EnemyFootStepsData fs_stand = { SE_JIN_FOOT, 4, { { 13, 1, 7 }, { 15, 1, 4 }, { 26, 1, 4 }, { 28, 1, 7 } } };
/* its voice: three at most are heard, those that began first (en_sound.c) */
static const EnemySoundTypeControlData jinmen_sound = {
    EN_SOUND_TYPE_JINMEN, 5.0f, 5.0f, { SE_JIN_VOICE1, SE_JIN_VOICE2, SE_JIN_VOICE1 } };
static const float jinmen_head_pos[4] = { 0.0f, -40.0f, 0.0f, 0.0f };     /* from the second head's bone to its middle */

/* for EnemyJinmenControlJump: how many jump by at the moment, like the traffic of a street */
static sfObj *traffic_master;               /* the one that works this out for all */
static int wait_type;                       /* 1: a pause, none jump */
static float wait_timer;                    /* seconds until a pause begins or ends */
static float traffic_fluctuation;           /* how fast traffic_rate changes */
static float traffic_rate;                  /* the larger, the more of them jump; at 0 none */

// XBOX 0x0009dd80 PC 0x0049a3d0
void EnemyJinmenConstruct(sfObj *obj)
{
    EnemyManageEntryType etype;
    EnemyJinmenWork *ew;
    GameItem item;
    int type;
    int f;
    int sf;
    sgOBB obb;
    sgAABB aabb;

    EnemyObjConstruct(obj, ENEMY_KIND_JINMEN);
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    type = EnemyObjType(obj);
    if (type >= EN_JIN_TYPE_GUARD) type -= EN_JIN_TYPE_GUARD;
    sf = 0;
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_1) {
        type = EN_JIN_MODEL_JUMP;           /* those that jump by (EN_JIN_STEP_JUMP) have a model of their own */
        sf = 1;
    }
    EnemyObjCharaConstruct(obj, type, type);
    if (sf) type = 0;
    EnemyObjSetParameterType(obj, type);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyJinmenWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_JINMEN, type), EnemyParameterEndurance(ENEMY_KIND_JINMEN, type));
    EnemyObjSetCenterHeight(obj, STAND_HEIGHT);
    EnemyObjSetTargetHeight(obj, STAND_HEIGHT);
    ew->search = EnemySearchDataAllocate(ENEMY_PATH_DETAIL);
    ew->player_check = EnemySenseDataWorkGet();
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_MIDDLE, EN_CL_TYPE_NORMAL_H, BODY_SIZE);
    EnemyClMovePartSetParent(obj, EnemyObjGetCharaBone(obj, JIN_BONE_CHEST));

    /* what can be hit: a box that hangs on its waist */
    sgVectorClear(aabb.bmin);
    sgVectorClear(aabb.bmax);
    aabb.bmin[0] = aabb.bmin[2] = -60.0f;
    aabb.bmax[0] = aabb.bmax[2] = 60.0f;
    aabb.bmin[1] = -170.0f;
    aabb.bmax[1] = 60.0f;
    sgOBBFromAABB(&obb, &aabb);
    EnemyClPartSetObbFollowBone(obj, 0, JIN_BONE_WAIST, &obb, EN_CL_TTYPE_ENEMY_TARGET);
    if (!sf) f = !EnemyAnimeConstruct(obj, EN_JIN_ANM_NT); else f = !EnemyAnimeConstruct(obj, EN_JIN_ANM_JUMP1);
    ew->animechange_hook = EnemyObjHookWorkAllocate(obj);
    ew->animeupdate_hook = EnemyObjHookWorkAllocate(obj);
    EnemyObjEntryAnimeChangeHook(obj, ew->animechange_hook, EnemyJinmenAnimeChangeHook);
    EnemyObjEntryAnimeUpdateHook(obj, ew->animeupdate_hook, EnemyJinmenAnimeUpdateHook);
    ew->rw_work = EnemyRwWorkAllocate(obj);
    ew->fm_work = EnemyFmWorkAllocate(obj);
    ew->sound_control = EnemySoundTypeControlConstruct(obj, (EnemySoundTypeControlData *)&jinmen_sound);
    if (f || !ew->search || !ew->player_check) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
        EnemyObjCommitSuicide(obj);
        return;
    }
    EnemyControlEntry(obj);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
    ew->first_item = ITEM_EMPTY;
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) {
        EnemyJinmenDataExtract(obj);
    } else {
        switch (EnemyObjType2(obj)) {       /* a golf club, unless it has been dropped already */
        case JIN_CLUB_MID_MASHY: if (!EVENT_FLAG_CHECK(EVENT_CLUB_MID_MASHY)) ew->first_item = ITEM_MID_MASHY; break;
        case JIN_CLUB_MASHY_NIBLICK: if (!EVENT_FLAG_CHECK(EVENT_CLUB_MASHY_NIBLICK)) ew->first_item = ITEM_MASHY_NIBLICK; break;
        case JIN_CLUB_PITCHER: if (!EVENT_FLAG_CHECK(EVENT_CLUB_PITCHER)) ew->first_item = ITEM_PITCHER; break;
        case JIN_CLUB_PITCHING_WEDGE: if (!EVENT_FLAG_CHECK(EVENT_CLUB_PITCHING_WEDGE)) ew->first_item = ITEM_PITCHING_WEDGE; break;
        case JIN_CLUB_SAND_WEDGE: if (!EVENT_FLAG_CHECK(EVENT_CLUB_SAND_WEDGE)) ew->first_item = ITEM_SAND_WEDGE; break;
        }
    }

    /* what it stole when the player was here before (en_item.c remembers that), or its own club */
    item = EnemyMyItem(obj);
    if (item == ITEM_EMPTY && ew->first_item != ITEM_EMPTY) {
        item = ew->first_item;
        EnemyMyItemSet(obj, item);
    }
    if (item != ITEM_EMPTY && EnemyIsItemWithModel(item)) {
        ew->weapon_obj = EnemyItemObjConstruct(item);
        EnemyJinmenPassWeapon(obj);
    }
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_FLAG_WAIT) {
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_FLAGWAIT);
    }
    EnemyObjFlagSet(obj, ENEMY_FLAG_BLOOD_ENABLE);
    traffic_rate = 1.0f;
    traffic_fluctuation = 0.0f;
    wait_timer = 30.0f;
    wait_type = 0;
}

// XBOX 0x000a07f0 PC 0x0049bae0
void EnemyJinmenHandle(sfObj *obj)
{
    EnemyJinmenWork *ew;
    EnemyCondition cond;

    ew = EnemyObjWork(obj);
    cond = EnemyObjCondition(obj);
    EnemyObjCommonHandle(obj);
    if (cond == ENEMY_CONDITION_DEAD) {
        EnemyJinmenControlDead(obj);
        if (!EnemyAnimeIsLoop(obj) && !EnemyAnimeIsEnd(obj)) EnemyAnimeProcess(obj);
    } else if (cond == ENEMY_CONDITION_FLAGWAIT) {
        EnemyJinmenControlFlagWait(obj);
    } else {
        EnemyJinmenControl(obj);
        if (EnemyCheckConditionForDraw(obj)) {
            EnemyJinmenHeadControl(obj);
            EnemyJinmenHead2Control(obj);
            EnemyAnimeProcess(obj);
            if (ew->weapon_obj) sgAnimeBonesUpdateAll(EnemyObjCharaAnime(obj));
            EnemyBattleAttackUpdateAll(obj);
        }
        EnemyJinmenHitCheck(obj);
    }
    EnemySystemPutAway();
    if (EnemyCheckConditionForDraw(obj)) {
        sfCharacterSetDrawOff(EnemyObjChara(obj), EnemyClCheckHitCamera(obj, 0));
        EnemyObjCharaDraw(obj);
        if (ew->weapon_obj) EnemyItemObjDraw(ew->weapon_obj);
    } else {
        EnemyObjCharaErase(obj);
        if (ew->weapon_obj) EnemyItemObjHidden(ew->weapon_obj);
    }
}

void EnemyJinmenDraw(sfObj *obj) {}

// XBOX 0x00099330 PC 0x004965f0
void EnemyJinmenDestruct(sfObj *obj)
{
    EnemyJinmenWork *ew;
    GameItem item;

    EnemySystemPrepare();
    if (obj == traffic_master) traffic_master = 0;
    ew = EnemyObjWork(obj);

    /* What it has stolen stays with it. A stolen thing that it could not be given into its hand is lost; its own club it gets again from
       first_item. */
    item = EnemyMyItem(obj);
    if (item != ITEM_EMPTY) {
        if (ew->weapon_obj) {
            EnemyItemObjDestruct(ew->weapon_obj);
            ew->weapon_obj = 0;
            if (ew->first_item != ITEM_EMPTY) EnemyMyItemVanish(obj);
        } else {
            if (ew->first_item == ITEM_EMPTY) EnemyLostItemSet(item);
            EnemyMyItemVanish(obj);
        }
    }

    /* the player leaves before it is quite dead: he will find it lying there */
    if (EnemyBattleHP(obj) <= 0.0f) {
        if (EnemyObjCondition(obj) != ENEMY_CONDITION_DEAD) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
            EnemyBattleKilledCountUpByLastHitKind(obj);
        }
        switch (EnemyObjAnimeNum(obj)) {
        case EN_JIN_ANM_XXP1: case EN_JIN_ANM_XXP2: case EN_JIN_ANM_XXP3: case EN_JIN_ANM_XXS1: case EN_JIN_ANM_XXS2: case EN_JIN_ANM_XXG1:
        case EN_JIN_ANM_XXG2: case EN_JIN_ANM_XXC1: case EN_JIN_ANM_XXC2: case EN_JIN_ANM_RXXP1: case EN_JIN_ANM_RXXP2: case EN_JIN_ANM_RXXP3:
        case EN_JIN_ANM_RXXS1: case EN_JIN_ANM_RXXS2: case EN_JIN_ANM_RXXG1: case EN_JIN_ANM_RXXG2: case EN_JIN_ANM_RXXC1: case EN_JIN_ANM_RXXC2:
        case EN_JIN_ANM_ROT1: case EN_JIN_ANM_ROT2: case EN_JIN_ANM_XXD1: case EN_JIN_ANM_XXD2:
            break;
        default:
            EnemyObjSetAnimeNum(obj, EN_JIN_ANM_XXD2);
            break;
        }
    }

    EnemySearchDataDestruct(ew->search);
    EnemySenseDataWorkFree(ew->player_check);
    EnemySoundTypeRemoveAll(obj);
    EnemySoundTypeControlDestruct(ew->sound_control);
    EnemyJinmenDataPreserve(obj);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

// XBOX 0x00096ed0 PC 0x00493f30
void EnemyJinmenDataPreserve(sfObj *obj)
{
    EnemyJinmenWork *ew;
    EnemyManageDataOne *pe;
    sfWork iu;

    if (EnemyObjCondition(obj) == ENEMY_CONDITION_ERASE) return;
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_1 || EnemyObjCondition(obj) == ENEMY_CONDITION_FLAGWAIT) return;
    ew = EnemyObjWork(obj);
    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
    pe->hp = EnemyBattleHP(obj);
    iu.si = ew->first_item;
    pe->work[0] = iu;
}

// XBOX 0x00099470 PC 0x00496730
void EnemyJinmenDataExtract(sfObj *obj)
{
    EnemyJinmenWork *ew;
    EnemyManageDataOne *pe;
    float hp;

    ew = EnemyObjWork(obj);
    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    hp = pe->hp;
    EnemyBattleResetHP(obj, hp);
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) {
        EnemyObjSetAnimeNum(obj, ANIME_NONE);
        EnemyJinmenAnimeSet(obj, pe->anime);
        EnemyAnimeSetFrame(obj, -1);
        EnemyAnimeProcess(obj);
        EnemyObjTargetPosIsMovePart(obj, LIE_HEIGHT);
        EnemyClMovePartUpdate(obj);
    }
    ew->first_item = pe->work[0].si;
    EnemyManageDataEraseDirect(pe);
    EnemyObjSetStep(obj, EN_JIN_STEP_INIT);
}

/* in the order of EnemyJinmenStep; DESCENT and FALL are one function */
static void (*jinmen_jump_table[EN_JIN_STEP_MAX])(sfObj *) = {
    EnemyJinmenControlInit, EnemyJinmenControlDescent, EnemyJinmenControlDescent, EnemyJinmenControlWander, EnemyJinmenControlCaution,
    EnemyJinmenControlAngry, EnemyJinmenControlApproach, EnemyJinmenControlAttack, EnemyJinmenControlAway, EnemyJinmenControlWild,
    EnemyJinmenControlCaution4, EnemyJinmenControlKabaddi, EnemyJinmenControlSearch, EnemyJinmenControlGather, EnemyJinmenControlApproach4,
    EnemyJinmenControlAttack4, EnemyJinmenControlAway4, EnemyJinmenControlLeap, EnemyJinmenControlDamage, EnemyJinmenControlDown,
    EnemyJinmenControlGuard, EnemyJinmenControlWait, EnemyJinmenControlNoMove, EnemyJinmenControlJump
};

// XBOX 0x0009e120 PC 0x0049a770
static void EnemyJinmenControl(sfObj *obj)
{
    EnemyJinmenWork *ew;
    int step;
    int mode;
    EnemyMeasureResult mres;

    ew = EnemyObjWork(obj);
    EnemyJinmenSetEventDamageCheck(obj);
    step = EnemyObjStep(obj);
    jinmen_jump_table[step](obj);

    /* the attack is over without a hit, or was interrupted */
    if (ew->attack_kind && step != EN_JIN_STEP_ATTACK && step != EN_JIN_STEP_ATTACK4) {
        EnemyBattleAttackEnd(obj, 0);
        ew->attack_kind = BAK_NOTHING;
    }

    /* where there is no floor for enemies, walls do not stop it either, until there is one below it again */
    mode = EnemyObjMode(obj);
    switch (mode) {
    case EN_JIN_MODE_NOFLOOR:
    case EN_JIN_MODE_NOFLOOR + EN_JIN_MODE_FOUR:
    case EN_JIN_MODE_NOFLOOR + EN_JIN_MODE_LIE:
        if (EnemyMeasureMyFloor(&mres, obj) && EnemyMapPolygonIsExistence(mres.poly)) {
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
            mode -= EN_JIN_MODE_NOFLOOR;
            EnemyObjSetMode(obj, mode);
        } else {
            EnemyClSetType(obj, EN_CL_TYPE_THROUGH_WALL);
        }
        break;
    case EN_JIN_MODE_FLY:
        if (EnemyObjStep(obj) != EN_JIN_STEP_JUMP && EnemyObjCondition(obj) != ENEMY_CONDITION_HIDDEN) {
            if (EnemyMeasureMyFloor(&mres, obj) && EnemyMapPolygonIsExistence(mres.poly)) {
                EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
            } else {
                EnemyClSetType(obj, EN_CL_TYPE_THROUGH_WALL);
            }
        }
        break;
    }

    /* It has fallen out of the scene, and it is not on the screen: it comes down again. What it has stolen is lost. */
    if (EnemyObjCharaCenterPos(obj)[1] > EnemyGetAbyssHeightInScene() + METER(2.0f) && EnemyCheckCharaClip(obj)) {
        if (EnemyJinmenSetDescentPos(obj)) {
            if (ew->first_item == ITEM_EMPTY && EnemyMyItem(obj) != ITEM_EMPTY) {
                if (ew->weapon_obj) {
                    EnemyItemObjDestruct(ew->weapon_obj);
                    ew->weapon_obj = 0;
                }
                EnemyLostItemSet(EnemyMyItem(obj));
                EnemyMyItemVanish(obj);
            }
            EnemyObjSetStep(obj, EN_JIN_STEP_DESCENT);
        }
    }

    switch (mode) {
    case EN_JIN_MODE_LIE:
    case EN_JIN_MODE_STAIRS:
    case EN_JIN_MODE_NOFLOOR + EN_JIN_MODE_LIE:
        break;
    default:
        if (EnemyObjCondition(obj) != ENEMY_CONDITION_DAMAGE) EnemyBattleAutoRecover(obj);
        break;
    }
}

/* Chooses its first step, also if the player comes back to it. */
// XBOX 0x00099500 PC 0x004967d0
static void EnemyJinmenControlInit(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    float *rot;
    int fs;
    sgVec4 tpos;

    ew = EnemyObjWork(obj);
    EnemyJinmenHeadInit(obj);
    EnemySearchPathReset(ew->search);
    ew->anime_speed = 1.0f;
    sgVectorClear(ew->hitback);
    EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
    fs = EnemyObjFirstStatus(obj);
    if ((fs & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_1) {
        EnemyObjSetStep(obj, EN_JIN_STEP_JUMP);
        return;
    }
    if ((fs & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_2) {
        EnemyObjSetStep(obj, EN_JIN_STEP_NOMOVE);
        return;
    }
    if ((fs & ENEMY_PLACE_MASK) == ENEMY_PLACE_WAIT) {     /* it waits, unless it has already left its place */
        EnemyObjGetDefaultPos(obj, tpos);
        if (EnemyMeasureTargetDistSq(tpos, EnemyObjCharaPos(obj)) < 200.0f * 200.0f) {
            EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
            EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
            EnemyObjSetStep(obj, EN_JIN_STEP_WAIT);
            return;
        }
    }
    pos = EnemyObjCharaPos(obj);
    rot = EnemyObjCharaRot(obj);
    if (EnemyClCheckHitUnder(0, pos, rot, 60.0f)) {
        if (EnemyObjType(obj) < EN_JIN_TYPE_GUARD) EnemyObjSetStep(obj, EN_JIN_STEP_WILD);
        else EnemyObjSetStep(obj, EN_JIN_STEP_GUARD);
    } else {
        EnemyObjSetStep(obj, EN_JIN_STEP_FALL);
    }
}

/* It comes down. As a rule EnemyJinmenSetDescentPos has put it high above its place before; the step FALL begins where it is. On the way it keeps 3
   m away from the player, and DESCENT also brings it to within 5 m; for types 2 and 3 neither is so. If it begins with DESCENT_FOLLOW, it waits
   longer and gets a quarter of its health. */
// XBOX 0x00099660 PC 0x00496930
static void EnemyJinmenControlDescent(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    float dt;
    float d;
    int f;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    f = EnemyObjType(obj) >= EN_JIN_TYPE_GUARD;
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
    case DESCENT_FOLLOW:
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_NOTHING);
        EnemyJinmenSoundStop(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
        EnemyObjSetMode(obj, EN_JIN_MODE_FLY);
        EnemyObjTargetPosIsMovePart(obj, STAND_HEIGHT);
        EnemyObjSetCenterHeight(obj, 60.0f);
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyClSetPriority(obj, EN_CL_PRIO_FEATHER);
        EnemyClResetPos(obj);
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_FALL);
        ew->move_speed = sgMathRandF() * 5.0f + 1.0f;
        if (EnemyObjSubStep(obj) == DESCENT_FOLLOW) {
            EnemyBattleAddHP(obj, EnemyBattleMaxHP(obj) * 0.25f);
            ew->timer = (sgMathRandF() + 1.0f) * 3.0f;
        } else if (f || ew->waiting) {
            ew->timer = 0.0f;
            ew->waiting = 0;
        } else {
            ew->timer = sgMathRandF() * 3.0f;
        }
        EnemyObjSetSubStep(obj, DESCENT_WAIT);
    /* fall through */
    case DESCENT_WAIT:                      /* still hidden */
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
            EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
            EnemyObjNextSubStep(obj);
        }
        break;
    case DESCENT_FALL:                      /* falls, at 10 to 60 m a second */
        sgVectorClear(vec);
        vec[1] = dt * ew->move_speed * 1960.0f;
        sgVector3Add(tpos, pos, vec);
        EnemyClCheckRepelWallLine(tpos, pos, EN_CL_POLY_EXISTENCE | EN_CL_POLY_FLOOR);
        sgVector3Sub(vec, tpos, pos);
        EnemyClAddMoveDirect(obj, vec);
        if (!EnemyClLanding(obj, 60.0f)) {
            EnemyClMoveForce(obj);
            EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
            EnemyObjSetCenterHeight(obj, STAND_HEIGHT);
            EnemyObjSetMode(obj, EN_JIN_MODE_FOUR);
            EnemyObjTargetPosIsMovePart(obj, FOUR_HEIGHT);
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_LAND);
            EnemySoundCallT(obj, SE_JIN_LAND);
            if (f) EnemyObjSetSubStep(obj, DESCENT_LANDED_GUARD);
            else if (EnemyJinmenCheckLeap(obj)) EnemyObjSetSubStep(obj, DESCENT_LANDED_LEAP);
            else EnemyObjNextSubStep(obj);
        }
        if (EnemyObjStep(obj) == EN_JIN_STEP_DESCENT) {
            EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, dt * RAD(30));
            EnemyObjSetCharaRot(obj, rot);
        }
        if (!f) {
            sgVector3Sub(vec, pos, ppos);
            vec[1] = 0.0f;
            d = sgSquareSum2(vec[0], vec[2]);
            if (d < 600.0f * 600.0f) {
                sgVector3Scale(vec, vec, sgMathDivSqrtF(dt * METER(5.0f), d));
                EnemyClAddMove(obj, vec);
            } else if (d > 1000.0f * 1000.0f && EnemyObjStep(obj) == EN_JIN_STEP_DESCENT) {
                sgVector3Scale(vec, vec, sgMathDivSqrtF(dt * -METER(5.0f), d));
                EnemyClAddMove(obj, vec);
            }
        }
        break;
    case DESCENT_LANDED:                    /* has landed */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_JIN_STEP_CAUTION4);
        break;
    case DESCENT_LANDED_GUARD:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_JIN_STEP_GUARD);
        break;
    case DESCENT_LANDED_LEAP:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_JIN_STEP_LEAP);
        break;
    }
}

/* Walks upright from one place to the next. Now and then it stands and looks round (LOOK), rarely it goes down on all fours (WILD). */
// XBOX 0x0009e2e0 PC 0x0049a940
static void EnemyJinmenControlWander(sfObj *obj)
{
    float *pos;
    sgVec4 rot;
    sgVec4 quat;
    float d;
    float dt;
    EnemyJinmenWork *ew;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjTargetPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetMode(obj, EN_JIN_MODE_STAND);
        EnemyObjTargetPosIsMovePart(obj, STAND_HEIGHT);
        EnemyJinmenChangeAnimeSpeed(obj);
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_WLK);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_NOTHING);
        EnemyJinmenSoundStart(obj);
        ew->view_target_obj = 0;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case WANDER_PICK:                       /* picks a new place, 2 m ahead, or to the side if there is a wall */
        /* BUG (original), probably: the limit is not below 0, so the turn has no random sign (sgMathNoise1fSub): always to the same side, by about 3
           degrees on average. The same in WILD */
        sgQuatFromAxisAngle(quat, sg_vector_unit_y, sgMathNoise1fSub(RAD(60), RAD(1)));
        sgQuatMul(quat, rot, quat);
        EnemyClSetTargetEvadeWall(ew->target_pos, pos, quat, METER(2.0f));
        EnemyObjNextSubStep(obj);
        break;
    case WANDER_WALK:                       /* walks there */
        if (EnemyJinmenCheckDescent(obj)) return;
        if (EnemyMeasureTargetDistSq(ew->target_pos, pos) < 200.0f * 200.0f || EnemyClCheckLastCollideChara(obj)) {
            EnemyObjPrevSubStep(obj);
            break;
        }
        d = sgMathRandF();
        if (d < 0.0001f && !EnemyJinmenCheckNarrowPassage(obj)) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_NT_RNT);
            EnemyObjSetSubStep(obj, WANDER_ON_FOURS);
        } else if (d < 0.0005f) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_LOOK);
            EnemyObjSetSubStep(obj, WANDER_LOOK);
        }
        break;
    case WANDER_ON_FOURS:                   /* goes down on all fours */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_JIN_STEP_WILD);
        return;
    case WANDER_LOOK:                       /* looks round */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_JIN_STEP_WANDER);
        break;
    }

    EnemyJinmenSetEventGather(obj);
    EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ew->target_pos, dt * RAD(60));
    EnemyObjSetCharaRot(obj, rot);
    ew->target_player = EnemySearchNearestPlayer(pos);
    EnemyJinmenFindPlayer(obj, NEXT_STEP(EN_JIN_STEP_CAUTION));
    if (EnemyAnimeIsOver(obj) && EnemyJinmenCheckLeap(obj)) EnemyObjSetStep(obj, EN_JIN_STEP_LEAP);
}

/* It has noticed the player: comes up to 3 m, then walks round him and attacks when it may. If he is not fighting, it may also go down on all fours
   (CAUTION4). */
// XBOX 0x00099c40 PC 0x00496ff0
static void EnemyJinmenControlCaution(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    float dt;
    int lr;
    float r;
    EnemySenseResult sres;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjTargetPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(ew->target_player);
    sgVectorCopy(tpos, ppos);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetMode(obj, EN_JIN_MODE_STAND);
        EnemyObjTargetPosIsMovePart(obj, STAND_HEIGHT);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyJinmenChangeAnimeSpeed(obj);
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_WLK);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_PLAYER);
        EnemyJinmenSoundStart(obj);
        ew->timer = 3.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case CAUTION_COME_NEAR:                 /* comes nearer */
        if (EnemyClCheckHitOnlyWallPlus(0, EnemyObjCharaPos(obj), ppos, METER(0.2f)) && EnemyJinmenSearchPath(obj, tpos, ppos)) {
            EnemyObjSetSubStep(obj, CAUTION_SEARCH_WAY);
            break;
        }
        ew->timer -= dt;
        if (!EnemyIsPlayerFighting(ew->target_player, obj) && ew->timer <= 0.0f && sgMathRandF() < 0.01f &&
            !EnemyJinmenCheckNarrowPassage(obj)) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_NT_RNT);
            EnemyObjSetSubStep(obj, CAUTION_ON_FOURS);
            return;
        }
        if (EnemyPlayerDistance(obj, ew->target_player) < METER(3.0f)) EnemyObjNextSubStep(obj);
        break;
    case CAUTION_CHOOSE:                    /* attacks, or chooses a side for the next one to three seconds */
        if (EnemyIsPlayerFighting(ew->target_player, obj) && EnemyIsPlayerCharging(ew->target_player) && sgMathRandF() < 0.1f) {
            EnemyObjSetStep(obj, EN_JIN_STEP_ANGRY);
            return;
        }
        if (EnemyClCheckHitOnlyWallPlus(0, EnemyObjCharaPos(obj), ppos, METER(0.2f)) && EnemyJinmenSearchPath(obj, tpos, ppos)) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_WLK);
            EnemyObjSetSubStep(obj, CAUTION_SEARCH_WAY);
            break;
        }
        /* lr is mostly 0, by a mistake in that function. So the side is chosen at random, and if it may attack, it does so three times out of four */
        lr = EnemyClWhichRoundRightOrLeft(pos, ppos, METER(3.0f));
        r = sgMathRandF();
        if (lr == 0) {
            lr = sgMathRandF() < 0.5f ? 1 : -1;
            r *= 2.0f;
        }
        if (r > 0.5f && EnemyJinmenCanAttack(obj)) {
            EnemyObjSetStep(obj, EN_JIN_STEP_APPROACH);
            return;
        }
        if (lr > 0) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_WLKR);
            EnemyObjSetSubStep(obj, CAUTION_ROUND_RIGHT);
        } else {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_WLKL);
            EnemyObjSetSubStep(obj, CAUTION_ROUND_LEFT);
        }
        ew->timer = sgMathRandF() * 2.0f + 1.0f;
        break;
    case CAUTION_ROUND_RIGHT:               /* walks round him to the right */
        sgVector3Sub(vec, ppos, pos);
        vec[1] = 0.0f;
        sgQuatMulVector(vec, (float *)en_quat_rot_y_330, vec);
        sgVector3Add(tpos, pos, vec);
        break;
    case CAUTION_ROUND_LEFT:                /* ... to the left */
        sgVector3Sub(vec, ppos, pos);
        vec[1] = 0.0f;
        sgQuatMulVector(vec, (float *)en_quat_rot_y_30, vec);
        sgVector3Add(tpos, pos, vec);
        break;
    case CAUTION_ON_FOURS:                  /* goes down on all fours */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_JIN_STEP_CAUTION4);
        return;
    case CAUTION_SEARCH_WAY:                /* a wall is between them: takes the way to him */
        if (!EnemyJinmenSearchPath(obj, tpos, ppos)) EnemyObjSetSubStep(obj, CAUTION_CHOOSE);
        if (!EnemyClCheckHitOnlyWallPlus(0, EnemyObjCharaPos(obj), ppos, METER(0.2f))) {
            EnemyObjSetStep(obj, EN_JIN_STEP_APPROACH);
            return;
        }
        break;
    }

    if (EnemyObjSubStep(obj) >= CAUTION_ROUND_RIGHT) {
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            sgVector3Sub(vec, ppos, pos);
            vec[1] = 0.0f;
            if (EnemyJinmenCanAttack(obj) && EnemyCalcDirDiff(vec, rot) >= COS30) EnemyObjSetStep(obj, EN_JIN_STEP_APPROACH);
            else EnemyObjSetSubStep(obj, CAUTION_CHOOSE);
        }
    }
    EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, dt * RAD(60));
    EnemyObjSetCharaRot(obj, rot);
    EnemyJinmenNoFindPlayer(obj, NEXT_STEP(EN_JIN_STEP_WANDER));
    if (EnemyClCheckLastCollidePlayer(obj)) {
        if (EnemySenseSightOfPlayer(&sres, ew->target_player, pos, rot, METER(1.5f), RAD(75))) EnemyObjSetStep(obj, EN_JIN_STEP_ATTACK);
    } else if (EnemyAnimeIsOver(obj) && EnemyJinmenCheckLeap(obj)) {
        EnemyObjSetStep(obj, EN_JIN_STEP_LEAP);
    }
}

/* Threatens the player (STAND, STAND2) and screams. In one case of five it attacks at once instead, if it may. */
// XBOX 0x0009a150 PC 0x004975a0
static void EnemyJinmenControlAngry(sfObj *obj)
{
    EnemyJinmenWork *ew;
    EnemySenseResult sres;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetMode(obj, EN_JIN_MODE_STAND);
        EnemyObjTargetPosIsMovePart(obj, STAND_HEIGHT);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        if (sgMathRandF() < 0.2f && EnemyJinmenCanAttack(obj)) {
            EnemyObjSetStep(obj, EN_JIN_STEP_ATTACK);
            return;
        }
        EnemyJinmenChangeAnimeSpeed(obj);
        if (sgMathRandF() < 0.5f) EnemyJinmenAnimeSet(obj, EN_JIN_ANM_STAND);
        else EnemyJinmenAnimeSet(obj, EN_JIN_ANM_STAND2);
        EnemySoundCallT(obj, SE_JIN_EXCITE);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_PLAYER);
        EnemyJinmenSoundStart(obj);
        EnemyObjNextSubStep(obj);
        break;
    case ANGRY_THREATEN:
        EnemyEventSetNextSubStep(EnemyEDAnimeIsEnd, obj, obj);
        break;
    case ANGRY_CHOOSE:                      /* three times out of ten the same again, without the scream */
        if (EnemyClCheckLastCollidePlayer(obj) &&
            EnemySenseSightOfPlayer(&sres, ew->target_player, EnemyObjTargetPos(obj), EnemyObjCharaRot(obj), METER(1.5f), RAD(75))) {
            EnemyObjSetStep(obj, EN_JIN_STEP_ATTACK);
            return;
        }
        if (sgMathRandF() < 0.3f) {
            EnemyAnimeSetFrame(obj, 0);
            EnemyObjPrevSubStep(obj);
        } else if (EnemyObjType(obj) >= EN_JIN_TYPE_GUARD) {
            EnemyObjSetStep(obj, EN_JIN_STEP_GUARD);
        } else if (EnemyIsPlayerInAction(ew->target_player) &&
                   (EnemyIsPlayerCharging(ew->target_player) || !EnemyIsPlayerFighting(ew->target_player, obj))) {
            EnemyObjSetStep(obj, EN_JIN_STEP_CAUTION);
        } else {
            EnemyObjSetStep(obj, EN_JIN_STEP_APPROACH);
        }
        break;
    }
}

/* Walks up to the player and attacks from 1.5 m away. Gives up as soon as it may not attack. */
// XBOX 0x0009a490 PC 0x004978e0
static void EnemyJinmenControlApproach(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    float *ppos;
    sgVec4 rot;
    float dt;
    EnemySenseResult sres;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjTargetPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(ew->target_player);
    if (!EnemyJinmenCanAttack(obj)) {
        EnemyObjSetStep(obj, EN_JIN_STEP_CAUTION);
        return;
    }
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetMode(obj, EN_JIN_MODE_STAND);
        EnemyObjTargetPosIsMovePart(obj, STAND_HEIGHT);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyJinmenChangeAnimeSpeed(obj);
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_WLK);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_PLAYER);
        EnemyJinmenSoundStart(obj);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case APPROACH_WALK:
        if (EnemyPlayerDistance(obj, ew->target_player) < METER(1.5f)) EnemyObjSetStep(obj, EN_JIN_STEP_ATTACK);
        break;
    }

    EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, dt * RAD(60));
    EnemyObjSetCharaRot(obj, rot);
    EnemyJinmenNoFindPlayer(obj, NEXT_STEP(EN_JIN_STEP_WANDER));
    if (EnemyClCheckLastCollidePlayer(obj)) {
        if (EnemySenseSightOfPlayer(&sres, ew->target_player, pos, rot, METER(1.5f), RAD(75))) EnemyObjSetStep(obj, EN_JIN_STEP_ATTACK);
    } else if (EnemyAnimeIsOver(obj)) {
        if (EnemyJinmenCheckLeap(obj)) EnemyObjSetStep(obj, EN_JIN_STEP_LEAP);
        else if (EnemyClCheckHitOnlyWallPlus(0, pos, ppos, METER(0.2f))) EnemyObjSetStep(obj, EN_JIN_STEP_CAUTION);
    }
}

/* Hits the player: with ATT2 or ATT3 if it holds one of JIN_LONG_WEAPONS, else with ATT1. The attack hurts from a certain frame on
   (EnemyJinmenAttackSet). From level HARD on it turns with him meanwhile. */
// XBOX 0x0009a690 PC 0x00497af0
static void EnemyJinmenControlAttack(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    float dt;
    int wp_type;
    int wp_kind;
    sgVec4 vec;

    ew = EnemyObjWork(obj);
    pos = EnemyObjTargetPos(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyJinmenSetGatherA(obj);
        EnemyObjSetMode(obj, EN_JIN_MODE_STAND);
        EnemyObjTargetPosIsMovePart(obj, STAND_HEIGHT);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_PLAYER);
        EnemyJinmenChangeAnimeSpeed(obj);
        wp_kind = EnemyMyItem(obj);
        switch (wp_kind) {
        JIN_LONG_WEAPONS
            wp_type = sgMathRandF() < 0.5f ? JIN_ATTACK_STAB : JIN_ATTACK_BRINGDOWN;
            break;
        case ITEM_EMPTY:
            wp_type = JIN_ATTACK_SCRATCH;
            break;
        default:
            wp_type = JIN_ATTACK_STRIKE;
            break;
        }
        ew->attack_kind = wp_type + BAK_JIN_SCRATCH;
        if (wp_type > JIN_ATTACK_SCRATCH) wp_type--;
        EnemyJinmenAnimeSet(obj, wp_type + EN_JIN_ANM_ATT1);
        EnemySoundCallT(obj, SE_JIN_ATTACK);
        if (EnemyObjType(obj) < EN_JIN_TYPE_GUARD) EnemyObjNextSubStep(obj);
        else EnemyObjSetSubStep(obj, ATTACK_GUARD);
        break;
    default:
        EnemyEventSet(EnemyEDAnimeIsEnd, obj, EnemyEDJinmenExciteSoundCall, obj);
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_JIN_STEP_AWAY);
        break;
    case ATTACK_GUARD:                      /* those that guard */
        EnemyEventSet(EnemyEDAnimeIsEnd, obj, EnemyEDJinmenExciteSoundCall, obj);
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_JIN_STEP_GUARD);
        break;
    }

    if (EnemyActionLevelIsOverNormal()) EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ew->target_player, pos, dt * RAD(15));
    EnemyJinmenAttackSet(obj);
    if (EnemyObjAnimeNum(obj) == EN_JIN_ANM_ATT3) {         /* it takes a step forward */
        EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
        sgVector3Scale(vec, vec, dt * METER(0.25f));
        EnemyClAddMove(obj, vec);
    }
}

/* walks backwards for a while */
// XBOX 0x0009e5d0 PC 0x0049ac40
static void EnemyJinmenControlAway(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    float *ppos;
    sgVec4 rot;
    float dt;
    float d;
    EnemySenseResult sres;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjTargetPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(ew->target_player);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetMode(obj, EN_JIN_MODE_STAND);
        EnemyObjTargetPosIsMovePart(obj, STAND_HEIGHT);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_PLAYER);
        EnemyJinmenSoundStart(obj);
        if ((sgMathRandF() < 0.3f || (EnemyMyItem(obj) != ITEM_EMPTY && sgMathRandF() < 0.3f)) && !EnemyJinmenCheckNarrowPassage(obj)) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_NT_RNT);
            EnemyObjSetSubStep(obj, AWAY_TO_AWAY4);
            break;
        }
        EnemyJinmenChangeAnimeSpeed(obj);
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_WLKB);
        ew->timer = sgMathRandF() + 2.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case AWAY_WALK:
    case AWAY_WALK_LONGER:                  /* the time has been made longer once */
        d = EnemyPlayerDistance(obj, ew->target_player);
        if (d < METER(1.0f)) {
            EnemyObjSetStep(obj, EN_JIN_STEP_CAUTION);
            return;
        }
        ew->timer -= dt;
        if (ew->timer < 0.0f) {
            if (d > METER(3.0f)) {
                /* asks for Henry, even if it is after Eileen */
                if (EnemySenseSightOfPlayer(&ew->player_check->result, ENEMY_PLAYER_TYPE_PLAYER, pos, rot, METER(4.0f), RAD(60))) {
                    if (!EnemyIsPlayerCharging(ew->target_player) && sgMathRandF() < 0.5f && !EnemyJinmenCheckNarrowPassage(obj)) {
                        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_NT_RNT);
                        EnemyObjSetSubStep(obj, AWAY_TO_KABADDI);
                    } else {
                        EnemyObjSetStep(obj, EN_JIN_STEP_CAUTION);
                    }
                } else {
                    EnemyObjSetStep(obj, EN_JIN_STEP_WANDER);
                }
            } else if (EnemyObjSubStep(obj) == AWAY_WALK_LONGER) {
                EnemyObjSetStep(obj, EN_JIN_STEP_CAUTION);
            } else {
                ew->timer = sgMathRandF() * 3.0f;
                EnemyObjNextSubStep(obj);
            }
        }
        break;
    case AWAY_TO_KABADDI:                   /* these two: goes down on all fours */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_JIN_STEP_KABADDI);
        return;
    case AWAY_TO_AWAY4:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_JIN_STEP_AWAY4);
        return;
    }

    EnemyJinmenSetEventGather(obj);
    EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, dt * RAD(60));
    EnemyObjSetCharaRot(obj, rot);
    if (EnemyClCheckLastCollidePlayer(obj)) {
        if (EnemySenseSightOfPlayer(&sres, ew->target_player, pos, rot, METER(1.5f), RAD(75))) EnemyObjSetStep(obj, EN_JIN_STEP_ATTACK);
    } else if (EnemyAnimeIsOver(obj) && EnemyJinmenCheckLeap(obj)) {
        EnemyObjSetStep(obj, EN_JIN_STEP_LEAP);
    }
}

/* The same as WANDER, but on all fours. Those that roam begin with it, unless they wait first (ENEMY_PLACE_WAIT) or have no floor under
   them. */
// XBOX 0x0009e940 PC 0x0049af50
static void EnemyJinmenControlWild(sfObj *obj)
{
    float *pos;
    sgVec4 rot;
    sgVec4 quat;
    float d;
    float dt;
    EnemyJinmenWork *ew;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjTargetPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetMode(obj, EN_JIN_MODE_FOUR);
        EnemyObjTargetPosIsMovePart(obj, FOUR_HEIGHT);
        EnemyJinmenChangeAnimeSpeed(obj);
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RUN);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_NOTHING);
        EnemyJinmenSoundStart(obj);
        ew->view_target_obj = 0;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case WILD_PICK:                         /* picks a new place, 3 m ahead */
        sgQuatFromAxisAngle(quat, sg_vector_unit_y, sgMathNoise1fSub(RAD(60), RAD(1)));
        sgQuatMul(quat, rot, quat);
        EnemyClSetTargetEvadeWall(ew->target_pos, pos, quat, METER(3.0f));
        EnemyObjNextSubStep(obj);
        break;
    case WILD_RUN:                          /* runs there */
        if (EnemyJinmenCheckDescent(obj)) return;
        if (EnemyClCheckLastCollidePlayer(obj)) {
            EnemyObjSetStep(obj, EN_JIN_STEP_CAUTION4);
            return;
        }
        if (EnemyMeasureTargetDistSq(ew->target_pos, pos) < 300.0f * 300.0f || EnemyClCheckLastCollideChara(obj)) {
            EnemyObjPrevSubStep(obj);
        } else if (EnemyAnimeIsOver(obj)) {
            d = sgMathRandF();
            if (d < 0.0001f || EnemyJinmenCheckNarrowPassage(obj)) {
                EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RNT_NT);
                EnemyObjSetSubStep(obj, WILD_GET_UP);
            }
        }
        break;
    case WILD_GET_UP:                       /* gets up */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_JIN_STEP_WANDER);
        return;
    }

    if (EnemyClCheckLastCollideMap(obj)) dt *= 3.0f;        /* it has run into a wall: turns faster */
    EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ew->target_pos, dt * RAD(60));
    EnemyObjSetCharaRot(obj, rot);
    ew->target_player = EnemySearchNearestPlayer(pos);
    if (EnemyAnimeIsOver(obj)) {
        EnemyJinmenSetEventGather(obj);
        EnemyJinmenFindPlayer(obj, NEXT_STEP(EN_JIN_STEP_KABADDI));
    }
}

/* Stands on all fours for half a second or more, then attacks or leaps around the player. It gets up if he touches it or draws back for a stronger
   hit. */
// XBOX 0x0009a900 PC 0x00497d70
static void EnemyJinmenControlCaution4(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    sgVec4 vec;
    sgVec4 rot;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjTargetPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_PLAYER);
        EnemyObjSetMode(obj, EN_JIN_MODE_FOUR);
        EnemyObjTargetPosIsMovePart(obj, FOUR_HEIGHT);
        EnemyJinmenChangeAnimeSpeed(obj);
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RNT);
        EnemyJinmenSoundStart(obj);
        ew->timer = sgMathRandF() + 0.5f;
        if (EnemyJinmenCheckLeap(obj)) EnemyObjSetStep(obj, EN_JIN_STEP_LEAP);
        else EnemyObjNextSubStep(obj);
        break;
    case CAUTION4_WAIT:                     /* waits */
        if (EnemyClCheckLastCollidePlayer(obj) || EnemyIsPlayerCharging(ew->target_player) || EnemyJinmenCheckNarrowPassage(obj)) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RNT_NT);
            EnemyObjSetSubStep(obj, CAUTION4_GET_UP);
            break;
        }
        ew->timer -= dt;
        if (ew->timer <= 0.0f && EnemyJinmenCanAttack(obj)) {
            if (!EnemyIsPlayerInAction(ew->target_player) || sgMathRandF() < 0.4f) EnemyObjSetStep(obj, EN_JIN_STEP_APPROACH4);
            else EnemyObjSetStep(obj, EN_JIN_STEP_KABADDI);
            break;
        }
        if (EnemyIsPlayerAttacking(ew->target_player, obj) == EN_FIGHT_THIS) {
            sgVector3Sub(vec, EnemyGetPlayerPos(ew->target_player), pos);
            if (EnemyCalcDirDiff(vec, rot) > 0.0f) {
                EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RUNB);
                EnemyObjNextSubStep(obj);
            }
        }
        break;
    case CAUTION4_LEAP_BACK:                /* he attacked from in front: it has leapt back */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_JIN_STEP_SEARCH);
        break;
    case CAUTION4_GET_UP:                   /* gets up */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_JIN_STEP_CAUTION);
        break;
    }
}

/* Leaps to and fro around the player, until it attacks, loses him or gets up. Calls the others first, unless a call or an attack is
   heard already. */
// XBOX 0x0009f050 PC 0x0049b190
static void EnemyJinmenControlKabaddi(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    float dt;
    float pd;
    int lr;

    ew = EnemyObjWork(obj);
    pos = EnemyObjTargetPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(ew->target_player);
    pd = EnemyPlayerDistance(obj, ew->target_player);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        if (!EnemyJinmenCheckGather(obj)) EnemyJinmenSetGather(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_PLAYER);
        EnemyObjSetMode(obj, EN_JIN_MODE_FOUR);
        EnemyObjTargetPosIsMovePart(obj, FOUR_HEIGHT);
        EnemyJinmenChangeAnimeSpeed(obj);
        lr = EnemyClWhichRoundRightOrLeft(pos, ppos, METER(3.0f));
        if (lr == 0) {                      /* mostly, see CAUTION: away from the side on which he is */
            sgVector3Sub(vec, ppos, pos);
            lr = -EnemyWhichRightOrLeft(vec, rot);
        }
        if (lr < 0) EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RUNL);
        else EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RUNR);
        EnemyJinmenSoundStart(obj);
        EnemyObjNextSubStep(obj);
        break;
    case KABADDI_LEAP:                      /* one leap */
        EnemyEventSetNextSubStep(EnemyEDAnimeIsEnd, obj, obj);
        break;
    case KABADDI_CHOOSE:                    /* what next? */
        if (EnemyJinmenCheckDescent(obj)) return;
        if ((EnemyIsPlayerFighting(ew->target_player, obj) && sgMathRandF() < 0.25f) || EnemyJinmenCheckNarrowPassage(obj)) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RNT_NT);
            EnemyObjSetSubStep(obj, KABADDI_GET_UP);
            break;
        }
        if (EnemyJinmenCanAttack(obj)) {
            if (sgMathRandF() < 0.5f && pd < METER(3.0f)) {
                EnemyObjSetStep(obj, EN_JIN_STEP_ATTACK4);
                return;
            }
            if (EnemyGetPlayerDirDiffXZ(ew->target_player, pos) < -0.5f || sgMathRandF() < 0.1f) {
                EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RUN);
                ew->timer = 2.0f;
                EnemyObjNextSubStep(obj);
                return;
            }
        }
        if (!EnemySenseSightOfPlayer(&ew->player_check->result, ew->target_player, pos, rot, METER(3.0f), RAD(90))) {
            EnemyObjSetStep(obj, EN_JIN_STEP_SEARCH);
            return;
        }
        if (EnemyClCheckHitOnlyWallPlus(0, pos, ppos, METER(0.2f)) && EnemyJinmenSearchPath(obj, tpos, ppos)) {
            sgVector3Sub(vec, tpos, pos);
            lr = EnemyWhichRightOrLeft(vec, rot);
        } else {
            lr = EnemyClWhichRoundRightOrLeft(pos, ppos, METER(3.0f));
            if (lr == 0) {
                sgVector3Sub(vec, ppos, pos);
                lr = -EnemyWhichRightOrLeft(vec, rot);
            }
        }
        if (lr < 0) EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RUNL);
        else EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RUNR);
        EnemyObjPrevSubStep(obj);
        break;
    case KABADDI_RUN:                       /* he looks away, or by chance: runs at him for up to two seconds */
        if (EnemyJinmenCheckDescent(obj)) return;
        ew->timer -= dt;
        if (ew->timer <= 0.0f || !EnemyJinmenCanAttack(obj)) {
            EnemyObjPrevSubStep(obj);
            break;
        }
        if (EnemyClCheckLastCollideMap(obj)) dt *= 3.0f;
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ew->target_player, pos, dt * RAD(60));
        if (pd < METER(3.0f)) EnemyEventSetChangeStep(EnemyEDAnimeIsOver, obj, obj, EN_JIN_STEP_ATTACK4);
        return;
    case KABADDI_GET_UP:                    /* gets up */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_JIN_STEP_CAUTION);
        return;
    }

    sgVector3Sub(vec, ppos, pos);
    vec[1] = 0.0f;

    /* Turns so that it leaps round him. BUG (original): with a weapon in its hand the animation is RUNRARM (EnemyJinmenAnimeSet), so it turns to the
       wrong side when it leaps to the right, and gets farther from him */
    if (EnemyObjAnimeNum(obj) == EN_JIN_ANM_RUNR) sgQuatMulVector(vec, (float *)en_quat_rot_y_330, vec);
    else sgQuatMulVector(vec, (float *)en_quat_rot_y_30, vec);
    sgVector3Add(tpos, pos, vec);
    EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, dt * RAD(60));
    EnemyObjSetCharaRot(obj, rot);
    EnemyQuatToVectorZ(vec, rot);
    sgVector3Scale(vec, vec, dt * METER(0.2f));
    EnemyClAddMove(obj, vec);
}

/* It has lost the player, or has leapt back from him: waits for him on all fours if he is within 3 m, else gets up and looks round. */
// XBOX 0x0009ab80 PC 0x00497fa0
static void EnemyJinmenControlSearch(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    float dt;
    EnemySenseResult sres;

    ew = EnemyObjWork(obj);
    pos = EnemyObjTargetPos(obj);
    ew->target_player = EnemySearchNearestPlayerWithHit(pos);
    if (ew->target_player == ENEMY_PLAYER_TYPE_NOTHING) ew->target_player = EnemySearchNearestPlayer(pos);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_PLAYER);
        EnemyObjSetMode(obj, EN_JIN_MODE_FOUR);
        EnemyObjTargetPosIsMovePart(obj, FOUR_HEIGHT);
        EnemyJinmenChangeAnimeSpeed(obj);
        EnemyJinmenSoundStart(obj);
        if (EnemyPlayerDistance(obj, ew->target_player) > METER(3.0f) || EnemyJinmenCheckNarrowPassage(obj)) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RNT_NT);
            EnemyObjSetSubStep(obj, SEARCH_GET_UP);
        } else {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RNT);
            ew->timer = sgMathRandF() * 3.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case SEARCH_WAIT:                       /* waits for up to three seconds */
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            if (sgMathRandF() < 0.5f) {
                EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RNT_NT);
                EnemyObjSetSubStep(obj, SEARCH_GET_UP);
            } else {
                EnemyObjSetStep(obj, EN_JIN_STEP_WILD);
            }
        } else if (EnemyJinmenCanAttack(obj)) {
            EnemyJinmenFindPlayerAttack(obj, NEXT_STEP(EN_JIN_STEP_APPROACH4));
        }
        break;
    case SEARCH_GET_UP:                     /* gets up */
        EnemyEventSetNextSubStep(EnemyEDAnimeIsEndSoon, obj, obj);
        break;
    case SEARCH_CHOOSE:                     /* looks round; the weaker it is, the more often it screams instead */
        EnemyObjSetMode(obj, EN_JIN_MODE_STAND);
        EnemyObjTargetPosIsMovePart(obj, STAND_HEIGHT);
        if (EnemyBattleDiceHP(obj, 0.0f, 100.0f)) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_LOOK);
        } else if (sgMathRandF() < 0.5f) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_STAND);
            EnemySoundCallT(obj, SE_JIN_EXCITE);
        } else {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_STAND2);
            EnemySoundCallT(obj, SE_JIN_EXCITE);
        }
        EnemyObjNextSubStep(obj);
        break;
    case SEARCH_LOOK:                       /* then wanders on */
        if (EnemyClCheckLastCollidePlayer(obj) &&
            EnemySenseSightOfPlayer(&sres, ew->target_player, pos, EnemyObjCharaRot(obj), METER(1.5f), RAD(75))) {
            EnemyObjSetStep(obj, EN_JIN_STEP_ATTACK);
            break;
        }
        if (EnemyAnimeIsEnd(obj) || EnemyAnimeIsOver(obj)) EnemyObjSetStep(obj, EN_JIN_STEP_WANDER);
        else if (EnemyJinmenCanAttack(obj)) EnemyJinmenFindPlayerAttack(obj, NEXT_STEP(EN_JIN_STEP_APPROACH));
        break;
    }
}

/* Runs to the one whose message it has heard (EnemyJinmenCheckGather), for 5 to 10 seconds at most. */
// XBOX 0x0009f9e0 PC 0x0049b650
static void EnemyJinmenControlGather(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    float *ppos;
    float *target;
    sgVec4 rot;
    sgVec4 tpos;
    sgVec4 vec;
    float dt;
    int id;

    ew = EnemyObjWork(obj);
    pos = EnemyObjTargetPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    if (ew->target_player == ENEMY_PLAYER_TYPE_NOTHING) ew->target_player = EnemySearchNearestPlayer(pos);
    ppos = EnemyGetPlayerPos(ew->target_player);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        id = EnemyJinmenCheckGather(obj);
        if (!id) {
            EnemyObjSetStep(obj, EN_JIN_STEP_WILD);
            return;
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_ENEMY);
        EnemyJinmenSoundStart(obj);
        ew->view_target_obj = EnemyCommunicationGetObj(id);
        if (EnemyObjMode(obj) == EN_JIN_MODE_FOUR) {
            EnemyObjSetSubStep(obj, GATHER_START);
            break;
        }
        if (EnemyPlayerDistance(obj, ew->target_player) < METER(5.0f)) {
            sgVector3Sub(vec, ppos, pos);
            if (EnemyCalcDirDiff(vec, rot) > COS30) {
                EnemyObjSetStep(obj, EN_JIN_STEP_CAUTION);
                return;
            }
        }
        EnemyJinmenChangeAnimeSpeed(obj);
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_NT_RNT);
        EnemyObjNextSubStep(obj);
        return;
    case GATHER_ON_FOURS:                   /* goes down on all fours */
        EnemyEventSetNextSubStep(EnemyEDAnimeIsEndSoon, obj, obj);
        return;
    case GATHER_START:
        EnemyObjSetMode(obj, EN_JIN_MODE_FOUR);
        EnemyObjTargetPosIsMovePart(obj, FOUR_HEIGHT);
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RUN);
        EnemySearchPathReset(ew->search);
        ew->timer = (sgMathRandF() + 1.0f) * 5.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case GATHER_RUN:                        /* runs there */
        if (EnemyJinmenCheckDescent(obj)) return;
        target = EnemyObjTargetPos(ew->view_target_obj);
        if (EnemyMeasureTargetDistXZSq(target, pos) < 600.0f * 600.0f && EnemyPlayerDistance(obj, ew->target_player) < METER(3.0f)) {
            EnemyObjSetStep(obj, EN_JIN_STEP_KABADDI);
            return;
        }
        if (!EnemyJinmenSearchPath(obj, tpos, target)) {
            EnemyObjSetStep(obj, EN_JIN_STEP_WILD);
            return;
        }
        ew->timer -= dt;
        if (ew->timer <= 0.0f) EnemyObjSetStep(obj, EN_JIN_STEP_WILD);
        break;
    }

    /* BUG (original): if it was on all fours already, tpos has no value in the first frame. It turns by 2 degrees at most then, or 6 at a wall,
       toward whatever place the stack holds */
    if (EnemyClCheckLastCollideMap(obj)) dt *= 3.0f;
    EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, dt * RAD(60));
    EnemyObjSetCharaRot(obj, rot);
    if (EnemyAnimeIsOver(obj)) EnemyJinmenFindPlayer(obj, NEXT_STEP(EN_JIN_STEP_KABADDI));
}

/* The same as APPROACH on all fours; attacks from 3 m away. */
// XBOX 0x0009b010 PC 0x004983e0
static void EnemyJinmenControlApproach4(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 rot;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjTargetPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    ppos = EnemyGetPlayerPos(ew->target_player);
    if (!EnemyJinmenCanAttack(obj)) {
        EnemyObjSetStep(obj, EN_JIN_STEP_KABADDI);
        return;
    }
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetMode(obj, EN_JIN_MODE_FOUR);
        EnemyObjTargetPosIsMovePart(obj, FOUR_HEIGHT);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyJinmenChangeAnimeSpeed(obj);
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RUN);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_PLAYER);
        EnemyJinmenSoundStart(obj);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case APPROACH4_RUN:
        if (EnemyAnimeIsOver(obj) && EnemyPlayerDistance(obj, ew->target_player) < METER(3.0f)) {
            EnemyObjSetStep(obj, EN_JIN_STEP_ATTACK4);
            return;
        }
        break;
    }

    if (!EnemyJinmenSearchPath(obj, tpos, ppos) || EnemyJinmenCheckNarrowPassage(obj)) {
        sgVectorCopy(tpos, ppos);
        EnemyJinmenNoFindPlayer(obj, NEXT_STEP(EN_JIN_STEP_WILD));
    }
    if (EnemyClCheckLastCollideMap(obj)) dt *= 3.0f;
    EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, dt * RAD(60));
    EnemyObjSetCharaRot(obj, rot);
}

/* The same as ATTACK on all fours, RATT1 to RATT3. With RATT1 and RATT3 it leaps at him. */
// XBOX 0x0009b6d0 PC 0x004985d0
static void EnemyJinmenControlAttack4(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    float dt;
    int wp_type;
    int wp_kind;

    ew = EnemyObjWork(obj);
    pos = EnemyObjTargetPos(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyJinmenSetGatherA(obj);
        EnemyObjSetMode(obj, EN_JIN_MODE_FOUR);
        EnemyObjTargetPosIsMovePart(obj, FOUR_HEIGHT);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_PLAYER);
        EnemyJinmenChangeAnimeSpeed(obj);
        wp_kind = EnemyMyItem(obj);
        switch (wp_kind) {
        JIN_LONG_WEAPONS
            wp_type = sgMathRandF() < 0.5f ? JIN_ATTACK_STAB : JIN_ATTACK_BRINGDOWN;
            break;
        case ITEM_EMPTY:
            wp_type = JIN_ATTACK_SCRATCH;
            break;
        default:
            wp_type = JIN_ATTACK_STRIKE;
            break;
        }
        ew->attack_kind = wp_type + BAK_JIN_SCRATCH;
        if (wp_type > JIN_ATTACK_SCRATCH) wp_type--;
        EnemyJinmenAnimeSet(obj, wp_type + EN_JIN_ANM_RATT1);
        EnemySoundCallT(obj, SE_JIN_ATTACK);
        EnemyObjNextSubStep(obj);
        break;
    default:
        EnemyEventSet(EnemyEDAnimeIsEnd, obj, EnemyEDJinmenExciteSoundCall, obj);
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_JIN_STEP_AWAY4);
        break;
    }

    if (EnemyActionLevelIsOverNormal()) EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ew->target_player, pos, dt * RAD(15));
    EnemyJinmenAttackSet(obj);
}

/* Leaps back a few times (EnemyEDJinmenBackStepEnd). One time in ten it runs away at once instead; types 2 and 3 never do. */
// XBOX 0x0009b8b0 PC 0x004987b0
static void EnemyJinmenControlAway4(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    sgVec4 rot;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjTargetPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetMode(obj, EN_JIN_MODE_FOUR);
        EnemyObjTargetPosIsMovePart(obj, FOUR_HEIGHT);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_PLAYER);
        if (EnemyObjType(obj) < EN_JIN_TYPE_GUARD && sgMathRandF() < 0.1f) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RUN);
            ew->timer = (sgMathRandF() + 1.0f) * 3.0f;
            EnemyObjSetSubStep(obj, AWAY4_RUN);
            break;
        }
        EnemyJinmenChangeAnimeSpeed(obj);
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RUNB);
        EnemyJinmenSoundStart(obj);
        ew->timer = 1.0f;
        ew->b_count = 0;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case AWAY4_LEAP:                        /* leaps back */
    case AWAY4_LEAP_LONGER:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) ew->timer = 0.0f;
        EnemyEventSet(EnemyEDAnimeIsEnd, obj, EnemyEDJinmenBackStepEnd, obj);
        break;
    case AWAY4_REST_START:                  /* rests for one to two seconds, then runs on */
        if (EnemyJinmenCheckNarrowPassage(obj)) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RNT_NT);
            EnemyObjSetSubStep(obj, AWAY4_GET_UP);
            break;
        }
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RNT);
        ew->timer = sgMathRandF() + 1.0f;
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_NOTHING);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case AWAY4_REST:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RUN);
            ew->timer = sgMathRandF() * 7.0f + 3.0f;
            sgVectorCopy(ew->target_pos, pos);
            EnemyObjNextSubStep(obj);
        }
        break;
    case AWAY4_RUN_ATTACK:                  /* runs, and attacks if he is in front of it */
        if (!EnemyIsPlayerCharging(ew->target_player) && EnemyJinmenCanAttack(obj)) {
            EnemyJinmenFindPlayerAttack(obj, NEXT_STEP(EN_JIN_STEP_ATTACK4));
        }
    /* fall through */
    case AWAY4_RUN:                         /* runs. Begun at once (from ENEMY_SUB_STEP_BEGIN), it first heads for the last place it was going to */
        ew->timer -= dt;
        if (ew->timer <= 0.0f || EnemyPlayerDistance(obj, ew->target_player) > METER(10.0f)) {
            EnemyObjSetStep(obj, EN_JIN_STEP_WILD);
            break;
        }
        if (EnemyMeasureTargetDistXZSq(pos, ew->target_pos) < 300.0f * 300.0f)
            EnemyClSetTargetEvadeWall(ew->target_pos, pos, rot, METER(3.0f));
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ew->target_pos, dt * RAD(60));
        EnemyObjSetCharaRot(obj, rot);
        break;
    case AWAY4_GET_UP:                      /* these two: gets up */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_JIN_STEP_CAUTION);
        break;
    case AWAY4_GET_UP_GUARD:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_JIN_STEP_GUARD);
        break;
    }
}

/* The player is far below it: runs toward him, surely so that it falls down to him, until it notices him. BUG (original): one that stood upright
   runs here on all fours, but its mode stays STAND. If it is hit now, it reacts as if it stood. */
// XBOX 0x000a0170 PC 0x0049b920
static void EnemyJinmenControlLeap(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjTargetPos(obj);
    ew->target_player = EnemySearchNearestPlayerWithHit(pos);
    if (ew->target_player == ENEMY_PLAYER_TYPE_NOTHING) ew->target_player = EnemySearchNearestPlayer(pos);
    if (ew->target_player != ENEMY_PLAYER_TYPE_NOTHING) EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_PLAYER);
    else EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_NOTHING);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyJinmenChangeAnimeSpeed(obj);
        EnemyJinmenSoundStart(obj);
        if (EnemyObjMode(obj) == EN_JIN_MODE_STAND) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_NT_RNT);
            EnemyObjSetSubStep(obj, LEAP_ON_FOURS);
            break;
        }
        EnemyObjTargetPosIsMovePart(obj, FOUR_HEIGHT);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case LEAP_START:
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RUN);
        EnemyObjSetSubStep(obj, LEAP_RUN);
        break;
    case LEAP_ON_FOURS:                     /* goes down on all fours */
        EnemyEventSetPrevSubStep(EnemyEDAnimeIsEndSoon, obj, obj);
        break;
    case LEAP_RUN:                          /* runs */
        if (EnemyJinmenCheckDescent(obj)) return;
        if (EnemyAnimeIsOver(obj)) EnemyJinmenFindPlayer(obj, NEXT_STEP(EN_JIN_STEP_KABADDI));
        break;
    }

    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ew->target_player, pos, dt * RAD(60));
}

/* It has been hit. EnemyJinmenAddDamage starts the animation and says which sub step follows. */
// XBOX 0x0009c530 PC 0x00498ac0
static void EnemyJinmenControlDamage(sfObj *obj)
{
    EnemyJinmenWork *ew;
    sgVec4 vec;
    float dt;
    int nextstep;
    EnemyBattleDamage bd;
    int s;

    dt = EnemySecondPerFrame();
    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_DAMAGE);
        EnemyJinmenSoundStop(obj);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyBattleDamageSynthesize(&bd, obj);
        EnemyBattleReduceHP(obj, bd.damage);
        nextstep = EnemyJinmenAddDamage(obj, &bd);
        s = EnemyClCheckStairs(EnemyObjTargetPos(obj), vec);
        /* on stairs it may lose its hold on all fours */
        if (nextstep == DAMAGE_STAGGER && s && EnemyObjMode(obj) == EN_JIN_MODE_FOUR && sgMathRandF() < 0.3f) {
            ew->falling_direction = 1;
            nextstep = DAMAGE_FALL;
        }
        if (nextstep == DAMAGE_FALL) {
            EnemyObjTargetPosIsMovePart(obj, LIE_HEIGHT);
            EnemyObjSetMode(obj, EN_JIN_MODE_LIE);
            if (s) nextstep = DAMAGE_STAIRS;
        }
        if (EnemyBattleDamageSoundType(bd.kind) == EN_DAMAGE_SOUND_QUIET) EnemySoundCallTR(obj, SE_JIN_DAMAGE_S, 1.0f);
        else if (EnemyBattleHP(obj) > 0.0f) EnemySoundCallT(obj, SE_JIN_DAMAGE);
        else EnemySoundCallFinishT(obj, SE_JIN_DIE);
        EnemyObjSetSubStep(obj, nextstep);
        break;
    case DAMAGE_STAGGER:
    case DAMAGE_RECOVER:
        if (EnemyObjType(obj) >= EN_JIN_TYPE_GUARD) {
            nextstep = EN_JIN_STEP_GUARD;
        } else if (EnemyObjMode(obj) == EN_JIN_MODE_STAND) {
            if (EnemyBattleDiceHP(obj, 0.0f, 100.0f)) {
                if (sgMathRandF() < 0.5f) nextstep = EN_JIN_STEP_ANGRY;
                else nextstep = EN_JIN_STEP_CAUTION;
            } else {
                nextstep = EN_JIN_STEP_AWAY;
            }
        } else if (EnemyBattleDiceHP(obj, 0.0f, 100.0f)) {
            nextstep = EN_JIN_STEP_KABADDI;
        } else {
            nextstep = EN_JIN_STEP_WILD;
        }
        if (EnemyObjSubStep(obj) == DAMAGE_RECOVER) EnemyObjSetStep(obj, nextstep);
        else EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, nextstep);
        break;
    case DAMAGE_FALL:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_JIN_STEP_DOWN);
        break;
    case DAMAGE_CHAINSAW:                   /* shakes until half a second after the last hit, then falls if its endurance is used up */
        ew->timer += dt;
        if (ew->timer >= 0.5f) {
            if (EnemyBattleEndurance(obj) <= 0.0f) {
                if (EnemyObjMode(obj) == EN_JIN_MODE_STAND) EnemyJinmenAnimeSet(obj, EN_JIN_ANM_XXC1);
                else EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RXXC1);
                EnemyObjSetSubStep(obj, DAMAGE_FALL);
            } else {
                EnemyObjSetSubStep(obj, DAMAGE_RECOVER);
            }
        }
        break;
    case DAMAGE_STAIRS:
        if (EnemyAnimeFrameRatio(obj) > 0.5f) EnemyObjSetStep(obj, EN_JIN_STEP_DOWN);
        break;
    case DAMAGE_SPRAY:
        if (EnemyAnimeIsEndSoon(obj, 0.2f)) {
            if (EnemyObjMode(obj) == EN_JIN_MODE_STAND) EnemyObjSetStep(obj, EN_JIN_STEP_AWAY);
            else EnemyObjSetStep(obj, EN_JIN_STEP_AWAY4);
        }
        break;
    }
}

/* It lies on the ground. With health left it gets up after a while, though never while the player is attacking it; without, it bleeds and dies. On a
   staircase it slides down first, whatever it was doing, unless it is getting up. */
// XBOX 0x0009c990 PC 0x00498f20
static void EnemyJinmenControlDown(sfObj *obj)
{
    EnemyJinmenWork *ew;
    sgVec4 vec;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    if (EnemyClCheckStairs(EnemyObjTargetPos(obj), vec)) {
        if (EnemyObjSubStep(obj) != DOWN_GET_UP && EnemyObjSubStep(obj) != DOWN_SLIDE) {
            EnemyClSetType(obj, EN_CL_TYPE_THROUGH_CHARA);
            EnemyJinmenAnimeSet(obj, ew->falling_direction + EN_JIN_ANM_XXD1);
            EnemyJinmenSetStairsDown(obj, vec);
            ew->timer = 0.0f;
            EnemyObjSetSubStep(obj, DOWN_SLIDE);
        }
    } else if (EnemyObjSubStep(obj) == DOWN_SLIDE) {        /* it has come to the end of the stairs: down to the floor */
        EnemyObjSetCenterHeight(obj, STAND_HEIGHT);
        if (EnemyClStickFloor(obj)) {
            sgVec4 tpos;
            EnemyObjGetTargetPos(obj, tpos);
            sgVector3Scale(vec, sg_vector_unit_y, dt * 1960.0f);         /* 9.8 m a second: gravity, taken as a speed */
            EnemyClCheckRepelWall(tpos, METER(0.8f), vec, EN_CL_POLY_ANY);
            sgVector3Sub(vec, tpos, EnemyObjTargetPos(obj));
            EnemyClAddMoveDirect(obj, vec);
            if (sgVector3Length(vec) < 1.0f) {
                EnemyObjGetCharaPos(obj, tpos);
                tpos[1] -= METER(0.8f);
                sgVector3Scale(vec, sg_vector_unit_y, dt * 1960.0f + METER(0.8f));
                EnemyClCheckRepelWall(tpos, 60.0f, vec, EN_CL_POLY_ANY);
                sgVector3Sub(vec, tpos, EnemyObjTargetPos(obj));
                vec[0] = vec[1] = 0.0f;                 /* BUG (original), it seems: vec[2] must have been meant, for only the height matters
                                                   here. Reached only after a fall by the chain saw; EnemyClLanding puts the height right */
                EnemyClAddMoveDirect(obj, vec);
            }
            if (!EnemyClLanding(obj, METER(0.8f))) {
                sgPlane plane;
                sgVec4 rot;
                EnemyClGetLastHitPlane(&plane);
                if (plane.abcd[1] < -COS45) {
                    sgVu0QuatAdjustToNormal(rot, EnemyObjCharaRot(obj), plane.abcd);
                    EnemyObjSetCharaRot(obj, rot);
                }
            }
        }
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyObjSetSubStep(obj, DOWN_SLID);
    }

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
    case DOWN_SLID:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_DAMAGE);
        EnemyObjSetMode(obj, EN_JIN_MODE_LIE);
        EnemyClMovePartChangeSize(obj, BODY_SIZE);
        EnemyObjTargetPosIsMovePart(obj, LIE_HEIGHT);
        /* the less endurance it has left, the more likely it loses what it holds; with none it always does */
        if (EnemyBattleEndurance(obj) < EnemyBattleMaxEndurance(obj) * sgMathRandF()) {
            if (ew->weapon_obj) {
                EnemyItemObjDestruct(ew->weapon_obj);
                ew->weapon_obj = 0;
            }
            EnemyJinmenLeftItemSet(obj);
        }
        if (EnemyBattleHP(obj) <= 0.0f) {
            sgVec4 pos;
            EnemyObjGetCharaBonePos(obj, JIN_BONE_WAIST, pos);
            EnemyEffectSetBloodPool(pos, METER(0.8f));
            ew->timer = (sgMathRandF() + 1.0f) * 5.0f;
            EnemyClSetType(obj, EN_CL_TYPE_THROUGH_CHARA);
            EnemyObjSetSubStep(obj, DOWN_DIE);
            break;
        }
        /* how long it lies; struggling sets a new time */
        if (EnemyBattleLastHitKind(obj) == BAK_PLAYER_STUNGUN) ew->timer = sgMathRandF() * 7.0f + 3.0f;
        else if (EnemyBattleEndurance(obj) > 0.0f) ew->timer = sgMathRandF();
        else ew->timer = (sgMathRandF() + 1.0f) * 3.0f;
        EnemyObjSetSubStep(obj, DOWN_LIE);
        break;
    case DOWN_LIE:
        ew->timer -= dt;
        if (ew->timer <= 0.0f && EnemyIsPlayerAttacking(ew->target_player, obj) != EN_FIGHT_THIS) {
            EnemyObjSetMode(obj, EN_JIN_MODE_STAND);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            EnemyJinmenAnimeSet(obj, ew->falling_direction + EN_JIN_ANM_UP1);
            EnemyObjSetSubStep(obj, DOWN_GET_UP);
        } else if (sgMathRandF() < 0.01f) {
            ew->timer = sgMathRandF() * 5.0f + 1.0f;
            EnemyJinmenAnimeSet(obj, ew->falling_direction + EN_JIN_ANM_ROT1);
            EnemyObjSetSubStep(obj, DOWN_STRUGGLE);
        }
        break;
    case DOWN_STRUGGLE:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            if (sgMathRandF() < 0.9f && EnemyIsPlayerAttacking(ew->target_player, obj) != EN_FIGHT_THIS) {
                EnemyObjSetMode(obj, EN_JIN_MODE_STAND);
                EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
                EnemyJinmenAnimeSet(obj, ew->falling_direction + EN_JIN_ANM_UP1);
                EnemyObjSetSubStep(obj, DOWN_GET_UP);
            } else {
                ew->timer = sgMathRandF() * 5.0f + 1.0f;
                EnemyAnimeStop(obj);
                EnemyObjSetSubStep(obj, DOWN_LIE);
            }
        }
        break;
    case DOWN_GET_UP:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDJinmenRevival, obj);
        break;
    case DOWN_DIE:                          /* when its time is over, or at the second finishing attack */
        ew->timer -= dt;
        if (ew->timer <= 0.0f || ew->finish_count >= 2) {
            EnemyObjFlagReset(obj, ENEMY_FLAG_BLOOD_ENABLE);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
            EnemyObjSetSubStep(obj, ENEMY_SUB_STEP_BEGIN);
            EnemyBattleKilledCountUpByLastHitKind(obj);
        }
        break;
    case DOWN_SLIDE:                        /* loses 10 health every half second and gets a push down the slope (vec, from EnemyClCheckStairs) */
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemySoundCallT(obj, SE_JIN_DAMAGE);
            EnemyBattleReduceHP(obj, 10.0f);
            EnemyAnimeSetFrame(obj, 0);
            if (vec[1] < 0.0f) vec[1] = 0.0f;
            sgVectorNormalize(vec, vec);
            sgVector3Scale(vec, vec, METER(0.8f));
            sgVector3Add(ew->hitback, ew->hitback, vec);
            if (ew->hitback[1] < vec[1]) ew->hitback[1] = vec[1];
            ew->timer = 0.5f;
        }
        break;
    }
}

/* Types 2 and 3: stands at the place the scene gave it and turns to the nearest one in sight, however far. Attacks within 1.8 m, and leaps at
   somebody within 3 m and nearly straight in front. If it has been pushed away by more than 20 cm, it walks back. */
// XBOX 0x0009d030 PC 0x00499630
static void EnemyJinmenControlGuard(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    float *ppos;
    float *rot;
    sgVec4 tpos;
    sgVec4 vec;
    EnemySenseResult sres;
    float dt;
    float d;
    float dir;

    ew = EnemyObjWork(obj);
    pos = EnemyObjTargetPos(obj);
    rot = EnemyObjCharaRot(obj);
    ew->target_player = EnemySearchNearestPlayerWithHit(pos);
    if (ew->target_player != ENEMY_PLAYER_TYPE_NOTHING) {
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_PLAYER);
        ppos = EnemyGetPlayerPos(ew->target_player);           /* not used */
    } else {
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_NOTHING);
    }
    EnemyObjGetDefaultPos(obj, tpos);       /* its place */
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyClSetPriority(obj, EN_CL_PRIO_HEAVY);
        EnemyJinmenChangeAnimeSpeed(obj);
        EnemyJinmenSoundStart(obj);
        if (EnemyObjMode(obj) == EN_JIN_MODE_FOUR) {
            EnemyObjTargetPosIsMovePart(obj, FOUR_HEIGHT);
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RNT_NT);
            EnemyObjSetSubStep(obj, GUARD_LOOK);
            break;
        }
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_NT);
        EnemyObjSetMode(obj, EN_JIN_MODE_STAND);
        EnemyObjTargetPosIsMovePart(obj, STAND_HEIGHT);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case GUARD_CHOOSE:                      /* what next? The weaker it is, the more often it threatens him (ANGRY) */
        if (EnemyClCheckLastCollidePlayer(obj)) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_NT);
            EnemyObjSetSubStep(obj, GUARD_TOUCHED);
        } else if (EnemyMeasureTargetDistXZSq(tpos, pos) > 40.0f * 40.0f) {
            EnemyObjSetSubStep(obj, GUARD_GO_BACK);
        } else if (!EnemyBattleDiceHP(obj, -100.0f, 100.0f)) {
            EnemyObjSetStep(obj, EN_JIN_STEP_ANGRY);
        } else if (sgMathRandF() < 0.3f) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_LOOK);
            EnemyObjSetSubStep(obj, GUARD_LOOK);
        } else {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_NT);
            ew->timer = sgMathRandF();
            EnemyObjSetSubStep(obj, GUARD_STAND);
        }
        break;
    case GUARD_LOOK:                        /* looks round, or gets up from all fours */
        if ((EnemyClCheckLastCollidePlayer(obj) || EnemyJinmenCanAttack(obj)) &&
            EnemySenseSightOfPlayer(&sres, ew->target_player, pos, rot, METER(1.8f), RAD(60))) {
            EnemyObjSetStep(obj, EN_JIN_STEP_ATTACK);
            break;
        }
        if (EnemyAnimeIsEnd(obj) || EnemyAnimeIsOver(obj)) {
            /* BUG (original): with a weapon in its hand the animation is another one (see KABADDI), so it can leap at once after getting up */
            if (EnemyObjAnimeNum(obj) != EN_JIN_ANM_RNT_NT && EnemyJinmenCanAttack(obj) &&
                EnemySenseSightOfPlayer(&sres, ew->target_player, pos, rot, METER(3.0f), RAD(30))) {
                EnemyJinmenAnimeSet(obj, EN_JIN_ANM_NT_RNT);
                EnemyObjSetSubStep(obj, GUARD_ON_FOURS);
            } else {
                EnemyJinmenAnimeSet(obj, EN_JIN_ANM_NT);
                EnemyObjSetMode(obj, EN_JIN_MODE_STAND);
                EnemyObjTargetPosIsMovePart(obj, STAND_HEIGHT);
                EnemyObjSetSubStep(obj, GUARD_CHOOSE);
            }
        }
        break;
    case GUARD_GO_BACK:                     /* back to its place, whichever way that is: forwards, backwards or sideways */
        if (EnemyClCheckLastCollidePlayer(obj)) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_NT);
            EnemyObjSetSubStep(obj, GUARD_TOUCHED);
        } else if (EnemyMeasureTargetDistXZSq(tpos, pos) < 800.0f) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_NT);
            EnemyObjSetSubStep(obj, GUARD_CHOOSE);
        } else if (EnemyObjAnimeNum(obj) < EN_JIN_ANM_WLK || EnemyObjAnimeNum(obj) > EN_JIN_ANM_WLKLARM || (ew->timer -= dt) <= 0.0f) {
            dir = EnemyQuatToAngle(rot);
            sgVector3Sub(vec, tpos, pos);
            d = sgMathAngleRegulateF(sgVu0Atan(vec) - dir);
            EnemyJinmenChangeAnimeSpeed(obj);
            if (sgMathAbsF(d) < RAD(60)) EnemyJinmenAnimeSet(obj, EN_JIN_ANM_WLK);
            else if (sgMathAbsF(d) > RAD(150)) EnemyJinmenAnimeSet(obj, EN_JIN_ANM_WLKB);
            else if (d < 0.0f) EnemyJinmenAnimeSet(obj, EN_JIN_ANM_WLKL);
            else EnemyJinmenAnimeSet(obj, EN_JIN_ANM_WLKR);
            ew->timer = 0.8f;
        } else if (EnemyJinmenCanAttack(obj) && EnemySenseSightOfPlayer(&sres, ew->target_player, pos, rot, METER(1.8f), RAD(60))) {
            EnemyObjSetStep(obj, EN_JIN_STEP_ATTACK);
        }
        break;
    case GUARD_STAND:                       /* stands for up to a second. Here it attacks without EnemyJinmenCanAttack */
        if (EnemyClCheckLastCollidePlayer(obj)) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_NT);
            EnemyObjSetSubStep(obj, GUARD_TOUCHED);
        } else {
            ew->timer -= dt;
            if (ew->timer <= 0.0f) {
                EnemyObjSetSubStep(obj, GUARD_CHOOSE);
            } else if (EnemySenseSightOfPlayer(&sres, ew->target_player, pos, rot, METER(1.8f), RAD(60))) {
                EnemyObjSetStep(obj, EN_JIN_STEP_ATTACK);
            }
        }
        break;
    case GUARD_TOUCHED:                     /* he has touched it */
        if (!EnemyIsPlayerExistence(ew->target_player)) {
            EnemyObjSetSubStep(obj, GUARD_CHOOSE);
            break;
        }
        if ((EnemyClCheckLastCollidePlayer(obj) || EnemyJinmenCanAttack(obj)) &&
            EnemySenseSightOfPlayer(&sres, ew->target_player, pos, rot, METER(1.8f), RAD(60))) {
            EnemyObjSetStep(obj, EN_JIN_STEP_ATTACK);
        } else if (EnemyMeasureTargetDistXZSq(tpos, pos) > 40.0f * 40.0f) {
            EnemyObjSetSubStep(obj, GUARD_GO_BACK);
        }
        break;
    case GUARD_ON_FOURS:                    /* goes down on all fours to leap */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_JIN_STEP_ATTACK4);
        break;
    }

    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ew->target_player, pos, dt * RAD(90));
}

/* Hidden until Henry comes within 5 m; then it comes down at its place. */
// XBOX 0x0009d640 PC 0x00499c90
static void EnemyJinmenControlWait(sfObj *obj)
{
    EnemyJinmenWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_NOTHING);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
        EnemyObjSetMode(obj, EN_JIN_MODE_NONE);
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyJinmenSoundStop(obj);
        ew->waiting = 1;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case WAIT_HIDDEN:
        if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(5.0f) && EnemyJinmenSetDescentPos(obj)) {
            EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
            EnemyObjSetStep(obj, EN_JIN_STEP_DESCENT);
        }
        break;
    }
}

/* Only stands there and looks at the player. For ENEMY_STATUS_EVENT_2, which no scene gives to a JINMEN: never used. */
// XBOX 0x0009d700 PC 0x00499d50
static void EnemyJinmenControlNoMove(sfObj *obj)
{
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyJinmenSoundStart(obj);
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_NT);
        EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_PLAYER);
        EnemyObjSetMode(obj, EN_JIN_MODE_STAND);
        EnemyObjFlagReset(obj, ENEMY_FLAG_BLOOD_ENABLE);
        EnemyJinmenSoundStart(obj);
        EnemyClDestruct(obj);
        EnemyObjNextSubStep(obj);
        break;
    }
}

/* Scene 18 of the building: five of them leap by, over and over, more and fewer in waves. Every 15 to 45 seconds this stops, or begins again. */
// XBOX 0x0009d7b0 PC 0x00499e00
static void EnemyJinmenControlJump(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *rot;
    sgVec4 vec;
    sgVec4 trot;
    float r;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();

    /* the first of them does this for all */
    if (!traffic_master) traffic_master = obj;
    if (traffic_master == obj) {
        wait_timer -= dt;
        if (wait_timer <= 0.0f) {
            wait_type ^= 1;
            wait_timer = sgMathNoise1fSub(-15.0f, 1.0f) + 30.0f;
        }
        if (wait_type) {
            traffic_fluctuation = 0.0f;
            traffic_rate = 0.0f;
        } else {
            sgMathNoise1f(&traffic_rate, &traffic_fluctuation, 0.0f, -0.05f, 0.005f, 0.003f, 0.98f);
        }
    }
    rot = EnemyObjCharaRot(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_JUMP1);
        EnemyObjSetMode(obj, EN_JIN_MODE_FLY);
        EnemyClSetType(obj, EN_CL_TYPE_THROUGH_ALL);
        EnemyAnimeStop(obj);
        ew->timer = sgMathRandF();
        EnemyObjNextSubStep(obj);
    /* fall through */
    case JUMP_WAIT:                         /* waits for its turn */
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            if (sgMathRandF() > traffic_rate) {
                ew->timer = sgMathRandF() * (1.0f - traffic_rate) * 0.25f;
                return;
            }
            EnemyObjSetCondition(obj, ENEMY_CONDITION_SPECIAL);
            {
                int n = ftoi(sgMathRandF() * 3.0f);
                if (n == 3) n = 2;          /* never: sgMathRandF ends at 0.99 */
                EnemyJinmenAnimeSet(obj, n + EN_JIN_ANM_JUMP1);
            }
            ew->anime_speed = ew->move_speed = sgMathClampF(sgMathRandF() * traffic_rate + 1.0f, 0.5f, 1.5f);
            if (EnemyObjType(obj)) {        /* these begin up to 3 m to the side, and go up to 45 degrees askew */
                EnemyQuatToVectorX(vec, rot);
                sgVector3Scale(vec, vec, sgMathRandF() * METER(3.0f));
                EnemyClAddMove(obj, vec);
                r = sgMathNoise1fSub(RAD(-45), RAD(45));
                sgQuatFromAxisAngle(trot, sg_vector_unit_y, r);
                sgQuatMul(trot, rot, trot);
                EnemyObjSetCharaRot(obj, trot);
                ew->anime_speed /= sgMathCosF(r);
            }
            EnemyAnimeSetSpeed(obj, ew->anime_speed);
            EnemyObjNextSubStep(obj);
        }
        break;
    default:                                /* leaps */
        if (EnemyAnimeIsEnd(obj)) {
            EnemyObjCharaSetDefaultPos(obj);
            EnemyClResetPos(obj);
            EnemyJinmenHeadInit(obj);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
            ew->timer = sgMathRandF() * 1.5f;
            EnemyObjSetSubStep(obj, JUMP_WAIT);
        }
        EnemyQuatToVectorZ(vec, rot);
        sgVector3Scale(vec, vec, dt * ew->move_speed * METER(8.0f));
        EnemyClAddMove(obj, vec);
        break;
    }
}

/* The event it waits for has come: from the next frame on it runs its steps, beginning with INIT. */
static void EnemyJinmenControlFlagWait(sfObj *obj)
{
    if (EnemyManageCheckEventFlag(obj)) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
    }
}

static void EnemyJinmenControlDead(sfObj *obj)
{
    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemyClDestruct(obj);
        EnemyObjSetSubStep(obj, DEAD_DONE);
    }
}

/* Gives in `destination` the next point on the way to `target`. Returns 0 if there is no way. */
// XBOX 0x00096f40 PC 0x00493fa0
static int EnemyJinmenSearchPath(sfObj *obj, float *destination, float *target)
{
    EnemyJinmenWork *ew;
    EnemySearchPoint *esp;
    float *pos;
    sgVec4 tpos;

    ew = EnemyObjWork(obj);
    esp = EnemySearchPointTmpAllocate();
    pos = EnemyObjTargetPos(obj);
    sgVectorCopy(tpos, target);
    tpos[1] -= METER(0.5f);
    if (!EnemySearchPath(ew->search, esp, pos, tpos)) return 0;
    if (!EnemySearchPathGetTargetPoint(ew->search, esp, pos, 60.0f, METER(1.5f))) return 0;
    EnemySearchPointGetPos(esp, destination);
    return 1;
}

/* Only in the building world, and only if it is not on the screen: if the player is more than 2 m below or 3 m above, it leaves its place and comes
   down again near him (DESCENT). Returns 1 then. One that still has its own golf club does not follow him up. */
// XBOX 0x0009dbd0 PC 0x0049a220
static int EnemyJinmenCheckDescent(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *pos;
    float *ppos;
    int f;                                  /* JIN_PLAYER_BELOW, or JIN_PLAYER_ABOVE: then it loses what it has stolen */

    if (EnemyNowStage() != GAME_STAGE_BUILDING) return 0;
    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    ppos = EnemyGetPlayerPos(ew->target_player);
    if (ppos[1] > pos[1] + METER(2.0f)) {
        f = JIN_PLAYER_BELOW;
    } else if (ppos[1] < pos[1] - METER(3.0f)) {
        if (ew->first_item != ITEM_EMPTY) return 0;
        f = JIN_PLAYER_ABOVE;
    } else {
        return 0;
    }
    if (f && EnemyCheckCharaClip(obj) && EnemyJinmenSetDescentPos(obj)) {
        if (f == JIN_PLAYER_ABOVE && ew->weapon_obj) {
            EnemyItemObjDestruct(ew->weapon_obj);
            ew->weapon_obj = 0;
            EnemyLostItemSet(EnemyMyItem(obj));
            EnemyMyItemVanish(obj);
        }
        EnemyObjSetStep(obj, EN_JIN_STEP_DESCENT);
        if (f == JIN_PLAYER_ABOVE) EnemyObjSetSubStep(obj, DESCENT_FOLLOW);
        return 1;
    }
    return 0;
}

/* Puts it, hidden, high above the place where it is to come down: about 3 m from the player, or for types 2 and 3 and one that waited, its own
   place. Returns 0 if that cannot be done: the place would be on the screen, or its floor is not about as high as his. */
// XBOX 0x00096fe0 PC 0x00494050
static int EnemyJinmenSetDescentPos(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *ppos;
    sgVec4 pos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    EnemyClHitResult *cres;
    EnemyMeasureResult mres;
    sgSphere sphere;
    int r;

    ew = EnemyObjWork(obj);
    ppos = EnemyGetPlayerPos(ew->target_player);
    if (EnemyCheckDoNotEnterAreaInScene(ppos)) return 0;
    sgVectorCopy(pos, ppos);
    pos[1] -= METER(0.8f);
    if (EnemyObjType(obj) < EN_JIN_TYPE_GUARD && EnemyObjStep(obj) != EN_JIN_STEP_WAIT) {
        /* the way the camera looks, turned by up to 90 degrees */
        EnemyGetCameraDir(vec);
        sgQuatFromAxisAngle(rot, sg_vector_unit_y, sgMathNoise1fSub(RAD(-90), RAD(5)));
        sgQuatMulVector(vec, rot, vec);
        sgVector3Scale(vec, vec, METER(3.0f));
        sgVector3Add(tpos, pos, vec);
    } else {
        EnemyObjGetDefaultPos(obj, tpos);
    }

    /* 8 to 15 m higher, or just under the ceiling */
    tpos[1] -= sgMathRandF() * METER(7.0f) + METER(8.0f);
    cres = EnemyClHitResultTmpNew();
    if (EnemyClCheckHitOnlyWall(cres, pos, tpos)) {
        EnemyClHitResultGetPos(cres, tpos);
        tpos[1] += 60.0f;
    }

    r = EnemyCheckCharaClipPos(obj, tpos);
    if (r) {
        if (EnemyMeasureFloor(&mres, tpos) && EnemyMapPolygonIsExistence(mres.poly) && sgMathAbsF(mres.pos[1] - ppos[1]) < METER(2.0f)) {
            if (EnemyObjType(obj) < EN_JIN_TYPE_GUARD) {    /* away from the walls, and the floor must be flat */
                sgVectorCopy(sphere.center, tpos);
                sphere.center[1] = pos[1];
                sphere.radius = 60.0f;
                sfMaphitSphereSlipOffFromLastPosition(&sphere, pos);
                sgVectorCopy(pos, sphere.center);
                pos[1] = mres.pos[1];
                if (EnemyClCheckTargetSpace(pos, mres.normal, 60.0f, 1.0f) > EN_CL_SPACE_NOT_FLAT) {
                    tpos[0] = sphere.center[0];
                    tpos[2] = sphere.center[2];
                } else {
                    r = 0;
                }
            }
            if (r) {
                EnemyObjSetCharaCenterPos(obj, tpos);
                EnemyClResetPos(obj);
                sgVector3Sub(vec, ppos, tpos);
                sgQuatFromAxisAngle(rot, sg_vector_unit_y, sgVu0Atan(vec));
                EnemyObjSetCharaRot(obj, rot);
                EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
            }
        } else {
            r = 0;
        }
    }
    EnemyClHitResultTmpDelete(cres);
    return r;
}

/* Returns 1 if the player is more than 2.4 m below `target` and it is not on stairs. A flat floor under it was perhaps to give 0 as well; but
   EnemyClCheckTargetSpace is asked from 60 or 80 cm above the floor and looks only 10 cm deep. */
// XBOX 0x000972b0 PC 0x00494360
static int EnemyJinmenCheckLeap(sfObj *obj)
{
    EnemyJinmenWork *ew;
    EnemyMeasureResult mres;
    float *pos;

    ew = EnemyObjWork(obj);
    pos = EnemyObjTargetPos(obj);
    if (ew->target_player == ENEMY_PLAYER_TYPE_NOTHING || EnemyGetPlayerPos(ew->target_player)[1] < pos[1] + 480.0f) return 0;
    if (!EnemyMeasureMyFloor(&mres, obj)) return 0;
    if (EnemyClCheckTargetSpace(pos, mres.normal, 20.0f, 1.0f) == EN_CL_SPACE_CAN_CATCH) return 0;
    return !EnemyClCheckStairs(pos, 0);
}

/* Returns 1 if there is a wall within 1 m on both sides. There it mostly does not go down on all fours (GATHER, LEAP and
   GUARD do not ask), and gets up if it is. */
// XBOX 0x00097340 PC 0x00494400
static int EnemyJinmenCheckNarrowPassage(sfObj *obj)
{
    sgVec4 pos;
    EnemyObjGetCharaPos(obj, pos);
    pos[1] -= METER(0.2f);
    return EnemyClCheckNarrowPassage(pos, METER(1.0f));
}

static void EnemyJinmenHeadInit(sfObj *obj)
{
    EnemyJinmenWork *ew = EnemyObjWork(obj);
    ew->head_mode = JIN_HEAD_ANIME;
    ew->head2_mode = JIN_HEAD2_ANIME;
    ew->view_type = EN_JIN_VIEW_NOTHING;
}

static void EnemyJinmenChangeHeadMode(sfObj *obj, int mode)
{
    EnemyJinmenWork *ew;
    sgBone *bone;

    ew = EnemyObjWork(obj);
    if (ew->head_mode == mode) return;
    switch (mode) {
    case JIN_HEAD_LOOK:
        bone = EnemyObjGetCharaBone(obj, JIN_BONE_HEAD);
        sgBoneGetAbsRot(bone, ew->head_rot);
        break;
    }
    ew->head_mode = mode;
}

static void EnemyJinmenChangeHead2Mode(sfObj *obj, int mode)
{
    EnemyJinmenWork *ew;
    sgBone *bone;

    ew = EnemyObjWork(obj);
    if (ew->head2_mode == mode) return;
    switch (mode) {
    case JIN_HEAD2_ANIME:
        if (ew->head2_mode != JIN_HEAD2_ANIME) mode = JIN_HEAD2_RETURN;
        break;
    case JIN_HEAD2_SWING:
        if (ew->head2_mode == JIN_HEAD2_ANIME) {
            bone = EnemyObjGetCharaBone(obj, JIN_BONE_HEAD2);
            sgBoneCalcLocalCoordinate(bone);
            sgBoneGetLocalRot(bone, ew->head2_rot);
            sgBoneGetAbsTrans(bone, ew->head_old);
            sgVectorClear(ew->head_move);
        }
        break;
    }
    ew->head2_mode = mode;
}

// XBOX 0x00097380 PC 0x00494440
static void EnemyJinmenChangeViewType(sfObj *obj, EnemyJinmenViewType type)
{
    EnemyJinmenWork *ew;
    EnemyJinmenViewType otype;

    ew = EnemyObjWork(obj);
    otype = ew->view_type;
    if (type == otype) return;
    switch (type) {
    case EN_JIN_VIEW_PLAYER:
    case EN_JIN_VIEW_OBJ:
    case EN_JIN_VIEW_ENEMY:
    case EN_JIN_VIEW_TARGET:
        EnemyJinmenChangeHeadMode(obj, JIN_HEAD_LOOK);
        break;
    case EN_JIN_VIEW_DAMAGE:
        EnemyJinmenChangeHeadMode(obj, JIN_HEAD_ANIME);
        break;
    }
    ew->view_type = type;
}

// XBOX 0x00097420 PC 0x004944e0
static void EnemyJinmenPassWeapon(sfObj *obj)
{
    EnemyJinmenWork *ew;
    sgBone *bone;
    sfObj *wobj;

    ew = EnemyObjWork(obj);
    wobj = ew->weapon_obj;
    if (wobj) {
        bone = EnemyObjGetCharaBone(obj, JIN_BONE_HAND);
        EnemyItemObjSetParentBone(wobj, bone);
    }
}

// XBOX 0x00097450 PC 0x00494510
static void EnemyJinmenAnimeChangeHook(sfObj *obj)
{
    EnemyJinmenPassWeapon(obj);
}

/* After each frame of an animation: the two heads get their own rotation, and what hurts in an attack is put on the hand again. */
// XBOX 0x00097480 PC 0x00494540
static void EnemyJinmenAnimeUpdateHook(sfObj *obj)
{
    EnemyJinmenWork *ew;
    sgBone *bone;
    sgBone *pbone;
    float *prot;
    sgVec4 trot;
    sgVec4 rrot;
    sfCldPart *pcp;

    ew = EnemyObjWork(obj);
    if (ew->head_mode != JIN_HEAD_ANIME) {
        bone = EnemyObjGetCharaBone(obj, JIN_BONE_HEAD);
        pbone = sgBoneParent(bone);
        prot = sgBoneAbsRot(pbone);
        sgQuatConjugate(rrot, prot);
        sgQuatMul(trot, rrot, ew->head_rot);
        sgBoneSetLocalRot(bone, trot);
    }
    if (ew->head2_mode != JIN_HEAD2_ANIME) {
        bone = EnemyObjGetCharaBone(obj, JIN_BONE_HEAD2);
        sgBoneSetLocalRot(bone, ew->head2_rot);
    }
    pcp = EnemyBattleAttackGetCld(obj, 0);
    if (pcp) sfCldPartSetParent(pcp, EnemyObjGetCharaBone(obj, JIN_BONE_HAND));
}

/* Turns the first head to what it looks at: at most 60 degrees from where its body looks, and by 90 degrees a second. */
// XBOX 0x00097530 PC 0x004945f0
static void EnemyJinmenHeadControl(sfObj *obj)
{
    EnemyJinmenWork *ew;
    sgBone *bone;
    float *bpos;
    float *rot;
    sgVec4 vec;
    sgVec4 tpos;
    sgVec4 nrot;
    int r;

    ew = EnemyObjWork(obj);
    switch (ew->view_type) {
    case EN_JIN_VIEW_PLAYER:
        if (ew->target_player == ENEMY_PLAYER_TYPE_NOTHING) EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_NOTHING);
        break;
    case EN_JIN_VIEW_OBJ:
    case EN_JIN_VIEW_ENEMY:
        if (!ew->view_target_obj || !GameObjGetExistence(ew->view_target_obj)) {
            ew->view_target_obj = 0;
            EnemyJinmenChangeViewType(obj, EN_JIN_VIEW_NOTHING);
        }
        break;
    }

    if (ew->head_mode == JIN_HEAD_ANIME) return;
    rot = EnemyObjCharaRot(obj);
    bone = EnemyObjGetTargetCharaBone(obj, JIN_BONE_HEAD);
    bpos = sgBoneAbsTrans(bone);
    switch (ew->view_type) {
    case EN_JIN_VIEW_PLAYER:
        sgVectorCopy(tpos, EnemyGetPlayerEyePos(ew->target_player));
        break;
    case EN_JIN_VIEW_NOTHING:
        EnemyQuatToVectorZ(vec, rot);
        sgVector3Add(tpos, bpos, vec);
        break;
    case EN_JIN_VIEW_OBJ:
        EnemyAllPurposeObjGetPos(ew->view_target_obj, tpos);
        break;
    case EN_JIN_VIEW_ENEMY:
        sgVectorCopy(tpos, EnemyObjTargetPos(ew->view_target_obj));
        break;
    case EN_JIN_VIEW_TARGET:
        sgVectorCopy(tpos, ew->view_target);
        break;
    }

    sgVectorCopy(ew->view_target, tpos);
    sgVector3Sub(vec, tpos, bpos);
    EnemyCalcRotFrontVector(nrot, vec);
    EnemyQuatLerpLimitAngle(nrot, rot, nrot, RAD(60));
    r = EnemyQuatLerpLimitAngle(ew->head_rot, ew->head_rot, nrot, EnemySecondPerFrame() * RAD(90));
    if (!r && ew->view_type == EN_JIN_VIEW_NOTHING) EnemyJinmenChangeHead2Mode(obj, JIN_HEAD2_ANIME);
}

/* The second head stands on its bone, lags behind when that moves, and swings as if on a spring. The farther it leans to a side, 20 cm at most, the
   lower it is. */
// XBOX 0x00097720 PC 0x00494820
static void EnemyJinmenHead2Control(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float *ppos;
    float *prot;
    sgVec4 hpos;
    sgVec4 vec;
    sgVec4 vec2;
    sgVec4 rrot;
    sgBone *bone;
    sgBone *pbone;
    float d;
    float d2;
    float dt;

    dt = EnemySecondPerFrame();
    ew = EnemyObjWork(obj);
    bone = EnemyObjGetTargetCharaBone(obj, JIN_BONE_HEAD2);
    pbone = sgBoneParent(bone);
    switch (ew->head2_mode) {
    case JIN_HEAD2_ANIME:
        return;
    case JIN_HEAD2_RETURN:
        if (!EnemyQuatLerpLimitAngle(ew->head2_rot, ew->head2_rot, sg_vector_unit_w, dt * RAD(90))) ew->head2_mode = JIN_HEAD2_ANIME;
        return;
    }

    /* hpos: where the head would be without swinging, and a little beyond that; from there comes its speed (head_move) */
    ppos = sgBoneAbsTrans(bone);
    prot = sgBoneAbsRot(pbone);
    sgQuatMulVector(vec, prot, (float *)jinmen_head_pos);
    sgVector3Add(hpos, ppos, vec);
    sgQuatMulVector(vec, ew->head2_rot, (float *)jinmen_head_pos);
    sgVector3Add(vec, ppos, vec);
    sgVector3Sub(vec, hpos, vec);
    sgVector3Scale(vec, vec, 0.2f);
    sgVector3Add(hpos, hpos, vec);
    sgVector3Sub(vec, hpos, ew->head_old);
    sgVector3Scale(vec, vec, dt * 2.0f);
    sgVector3Add(ew->head_move, ew->head_move, vec);
    sgVector3Scale(ew->head_move, ew->head_move, 1.0f / (dt * 2.0f + 1.0f));
    sgVector3Scale(vec, ew->head_move, dt);
    sgVector3Add(hpos, ew->head_old, vec);

    /* vec: from the head to its bone, in the axes of what the bone hangs on. No farther to the side than 20 cm */
    sgVector3Sub(vec, ppos, hpos);
    sgQuatConjugate(rrot, prot);
    sgQuatMulVector(vec, rrot, vec);
    d = sgMathSqrtF(sgSquareSum2(vec[0], vec[2]));
    if (d > 40.0f) {
        d2 = 40.0f / d;
        vec[0] *= d2;
        vec[2] *= d2;
        d = 40.0f;
    }
    d2 = (40.0f - d) / 40.0f * 50.0f;
    vec[1] = sgMathClampF(vec[1], 50.0f, d2);               /* always d2: the larger limit stands first. Whether that was meant is not known */
    sgVectorCopy(vec2, vec);
    vec2[1] += 20.0f;
    EnemyCalcRotLowerVector(ew->head2_rot, vec2);
    sgQuatMulVector(vec, prot, vec);
    sgVector3Sub(ew->head_old, ppos, vec);
}

/* Lighting, then everything that moves it: the floor, gravity, its animation, and the push of the hits, which fades quickly. */
// XBOX 0x00097a10 PC 0x00494bc0
static void EnemyJinmenHitCheck(sfObj *obj)
{
    EnemyJinmenWork *ew;
    float dt;
    float r;
    float rdt;
    sgVec4 vec;
    EnemyMeasureResult mres;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    if (EnemySetLightingOffByFloor(obj)) EnemySetLightingOffBySphereHit(obj, METER(0.9f));
    if (ew->weapon_obj) EnemySetLightingAndShadowByObj(ew->weapon_obj, obj);
    switch (EnemyObjMode(obj)) {
    case EN_JIN_MODE_STAND:
    case EN_JIN_MODE_FOUR:
    case EN_JIN_MODE_LIE:
        if (EnemyClStickFloor(obj)) {
            if (EnemyMeasureMyFloor(&mres, obj) && !EnemyMapPolygonIsExistence(mres.poly)) {
                EnemyObjSetMode(obj, EnemyObjMode(obj) + EN_JIN_MODE_NOFLOOR);
            }
            EnemyClFreeFall(obj);
        }
        break;
    case EN_JIN_MODE_STAIRS:
        sgVector3Scale(vec, sg_vector_unit_y, dt * 1960.0f);
        EnemyClAddMove(obj, vec);
        break;
    case EN_JIN_MODE_NOFLOOR:
    case EN_JIN_MODE_NOFLOOR + EN_JIN_MODE_FOUR:
    case EN_JIN_MODE_NOFLOOR + EN_JIN_MODE_LIE:
        EnemyClFreeFall(obj);
        break;
    }

    if (EnemyObjCollisionData(obj)) {
        EnemyRwMove(obj, ew->rw_work);
        EnemyFmMove(obj, ew->fm_work);

        r = EnemyReverseDT();
        rdt = r * r;
        rdt *= rdt;
        rdt *= rdt;                         /* the 8th power */
        sgVector3Scale(vec, ew->hitback, dt * 15.0f);
        EnemyClAddMove(obj, vec);
        sgVector3Scale(ew->hitback, ew->hitback, rdt);
        if (ew->hitback[1] > 1.0f) EnemyClLanding(obj, 160.0f);
    }
    EnemyClExecMoveCenter(obj);
}

/* Starts an animation with the blending, the speed, the way it goes, the sounds of its feet and the size that belong to it. If it holds a weapon it
   takes the ...ARM one, if there is one: EnemyObjAnimeNum is then higher by EN_JIN_ANM_ARM than what was asked for. */
// XBOX 0x00097bd0 PC 0x00494da0
static void EnemyJinmenAnimeSet(sfObj *obj, int anime)
{
    EnemyJinmenWork *ew;
    EnemyRwMotion *pm;
    EnemyFmMotion *pfm;
    EnemyFootStepsData *pfs;
    int old_anime;
    int cf;

    ew = EnemyObjWork(obj);
    old_anime = EnemyObjAnimeNum(obj);
    if (ew->weapon_obj && anime < EN_JIN_ANM_DMH1) anime += EN_JIN_ANM_ARM;
    if (old_anime == ANIME_NONE) {
        EnemyAnimeSetForce(obj, anime);
        cf = 1;
    } else {
        cf = anime != old_anime;

        /* in these the animation moves the second head, in all others it swings by itself (until the first head looks straight ahead again, see
           EnemyJinmenHeadControl) */
        switch (anime) {
        case EN_JIN_ANM_DMH1: case EN_JIN_ANM_DMH2: case EN_JIN_ANM_DMP1: case EN_JIN_ANM_DMP2: case EN_JIN_ANM_DMP3: case EN_JIN_ANM_DMS1:
        case EN_JIN_ANM_DMS2: case EN_JIN_ANM_DMC: case EN_JIN_ANM_XXP1: case EN_JIN_ANM_XXP2: case EN_JIN_ANM_XXP3: case EN_JIN_ANM_XXS1:
        case EN_JIN_ANM_XXS2: case EN_JIN_ANM_XXG1: case EN_JIN_ANM_XXG2: case EN_JIN_ANM_XXC1: case EN_JIN_ANM_XXC2: case EN_JIN_ANM_DMC_2:
        case EN_JIN_ANM_RDMH1: case EN_JIN_ANM_RDMH2: case EN_JIN_ANM_RDMP1: case EN_JIN_ANM_RDMP2: case EN_JIN_ANM_RDMP3: case EN_JIN_ANM_RDMS1:
        case EN_JIN_ANM_RDMS2: case EN_JIN_ANM_RDMC: case EN_JIN_ANM_RXXP1: case EN_JIN_ANM_RXXP2: case EN_JIN_ANM_RXXP3: case EN_JIN_ANM_RXXS1:
        case EN_JIN_ANM_RXXS2: case EN_JIN_ANM_RXXG1: case EN_JIN_ANM_RXXG2: case EN_JIN_ANM_RXXC1: case EN_JIN_ANM_RXXC2: case EN_JIN_ANM_RDMC_2:
        case EN_JIN_ANM_STAND: case EN_JIN_ANM_STAND2: case EN_JIN_ANM_LOOK: case EN_JIN_ANM_FALL: case EN_JIN_ANM_LAND:
        case EN_JIN_ANM_JUMP1: case EN_JIN_ANM_JUMP2: case EN_JIN_ANM_JUMP3:
            EnemyJinmenChangeHead2Mode(obj, JIN_HEAD2_ANIME);
            break;
        default:
            EnemyJinmenChangeHead2Mode(obj, JIN_HEAD2_SWING);
            break;
        }

        switch (anime) {
        case EN_JIN_ANM_RUNB: case EN_JIN_ANM_RUNR: case EN_JIN_ANM_RUNL: case EN_JIN_ANM_RUNBARM: case EN_JIN_ANM_RUNRARM:
        case EN_JIN_ANM_RUNLARM: case EN_JIN_ANM_STAND: case EN_JIN_ANM_STAND2:
            if (!cf) {                      /* it plays already: from the start again */
                EnemyAnimeSetFrame(obj, 0);
                cf = 1;
                break;
            }
        /* fall through */
        default:
            EnemyAnimeSet(obj, anime);
            break;
        case EN_JIN_ANM_WLK:
            if (!cf) return;
            if (old_anime >= EN_JIN_ANM_WLK && old_anime <= EN_JIN_ANM_WLKLARM) EnemyAnimeSetInterWithTime(obj, anime, 0.5f);
            else EnemyAnimeSet(obj, anime);
            break;
        case EN_JIN_ANM_WLKB: case EN_JIN_ANM_WLKBARM: case EN_JIN_ANM_WLKR: case EN_JIN_ANM_WLKRARM: case EN_JIN_ANM_WLKL:
        case EN_JIN_ANM_WLKLARM:
            if (!cf) return;
            EnemyAnimeSetInterWithTime(obj, anime, 0.5f);
            break;
        case EN_JIN_ANM_XXD1: case EN_JIN_ANM_XXD2:
            if (old_anime < EN_JIN_ANM_UP1 || old_anime > EN_JIN_ANM_XXD2) {
                EnemyAnimeSetInterWithTime(obj, anime, 1.0f);
                break;
            }
        /* fall through */
        case EN_JIN_ANM_DMH1: case EN_JIN_ANM_DMH2: case EN_JIN_ANM_DMP1: case EN_JIN_ANM_DMP2: case EN_JIN_ANM_DMP3: case EN_JIN_ANM_DMS1:
        case EN_JIN_ANM_DMS2: case EN_JIN_ANM_DMC: case EN_JIN_ANM_DMC_2: case EN_JIN_ANM_RDMH1: case EN_JIN_ANM_RDMH2: case EN_JIN_ANM_RDMP1:
        case EN_JIN_ANM_RDMP2: case EN_JIN_ANM_RDMP3: case EN_JIN_ANM_RDMS1: case EN_JIN_ANM_RDMS2: case EN_JIN_ANM_RDMC: case EN_JIN_ANM_RDMC_2:
            if (!cf) {
                if (!EnemyAnimeIsLoop(obj)) {
                    EnemyAnimeSetFrame(obj, 0);
                    cf = 1;
                }
            } else {
                EnemyAnimeSetForce(obj, anime);
            }
            ew->anime_speed = sgMathRandFs() * 0.4f + 1.0f;
            break;
        case EN_JIN_ANM_XXP1: case EN_JIN_ANM_XXP2: case EN_JIN_ANM_XXP3: case EN_JIN_ANM_XXS1: case EN_JIN_ANM_XXS2: case EN_JIN_ANM_XXG1:
        case EN_JIN_ANM_XXG2: case EN_JIN_ANM_XXC1: case EN_JIN_ANM_XXC2: case EN_JIN_ANM_RXXP1: case EN_JIN_ANM_RXXP2: case EN_JIN_ANM_RXXP3:
        case EN_JIN_ANM_RXXS1: case EN_JIN_ANM_RXXS2: case EN_JIN_ANM_RXXG1: case EN_JIN_ANM_RXXG2: case EN_JIN_ANM_RXXC1: case EN_JIN_ANM_RXXC2:
            if (!cf) return;
            EnemyAnimeSet(obj, anime);
            ew->anime_speed = sgMathRandF() * 0.2f + 1.0f;
            break;
        case EN_JIN_ANM_FALL:
            if (!cf) return;
            EnemyAnimeSetForce(obj, anime);
            ew->anime_speed = 1.0f;
            break;
        case EN_JIN_ANM_LAND:
            ew->anime_speed = sgMathRandF() * 1.5f + 0.5f;
            ew->anime_speed *= ew->anime_speed;
            EnemyAnimeSetForce(obj, anime);
            break;
        case EN_JIN_ANM_JUMP1: case EN_JIN_ANM_JUMP2: case EN_JIN_ANM_JUMP3:
            EnemyAnimeSetForce(obj, anime);
            break;
        }
    }

    if (cf) {                               /* cf: it is a new one, or begins again */
        pm = 0;
        pfm = 0;
        pfs = 0;
        switch (anime) {
        case EN_JIN_ANM_WLK: pm = (EnemyRwMotion *)&rw_wlk; pfs = (EnemyFootStepsData *)&fs_wlk; break;
        case EN_JIN_ANM_WLKARM: pm = (EnemyRwMotion *)&rw_wlkarm; pfs = (EnemyFootStepsData *)&fs_wlkarm; break;
        case EN_JIN_ANM_WLKB: case EN_JIN_ANM_WLKBARM: pm = (EnemyRwMotion *)&rw_wlkb; pfs = (EnemyFootStepsData *)&fs_wlkb; break;
        case EN_JIN_ANM_WLKR: case EN_JIN_ANM_WLKRARM: pm = (EnemyRwMotion *)&rw_wlkr; pfs = (EnemyFootStepsData *)&fs_wlkr; break;
        case EN_JIN_ANM_WLKL: case EN_JIN_ANM_WLKLARM: pm = (EnemyRwMotion *)&rw_wlkl; pfs = (EnemyFootStepsData *)&fs_wlkl; break;
        case EN_JIN_ANM_RUN: case EN_JIN_ANM_RUNARM: pfm = (EnemyFmMotion *)&fm_run; pfs = (EnemyFootStepsData *)&fs_run; break;
        case EN_JIN_ANM_RUNB: case EN_JIN_ANM_RUNBARM: pfm = (EnemyFmMotion *)&fm_runb; pfs = (EnemyFootStepsData *)&fs_runb; break;
        case EN_JIN_ANM_RUNR: case EN_JIN_ANM_RUNRARM: pfm = (EnemyFmMotion *)&fm_runr; pfs = (EnemyFootStepsData *)&fs_runr; break;
        case EN_JIN_ANM_RUNL: case EN_JIN_ANM_RUNLARM: pfm = (EnemyFmMotion *)&fm_runl; pfs = (EnemyFootStepsData *)&fs_runl; break;
        case EN_JIN_ANM_XXG1: case EN_JIN_ANM_RXXG1: pfm = (EnemyFmMotion *)&fm_xxg1; break;
        case EN_JIN_ANM_XXG2: case EN_JIN_ANM_RXXG2: pfm = (EnemyFmMotion *)&fm_xxg2; break;
        case EN_JIN_ANM_ATT2: pfs = (EnemyFootStepsData *)&fs_att2; break;
        case EN_JIN_ANM_ATT3: pfs = (EnemyFootStepsData *)&fs_att3; break;
        case EN_JIN_ANM_RATT1: pfm = (EnemyFmMotion *)&fm_ratt1; pfs = (EnemyFootStepsData *)&fs_ratt1; break;
        case EN_JIN_ANM_RATT3: pfm = (EnemyFmMotion *)&fm_ratt3; pfs = (EnemyFootStepsData *)&fs_ratt3; break;
        case EN_JIN_ANM_STAND: pfs = (EnemyFootStepsData *)&fs_stand; break;
        }
        EnemyRwMotionSet(ew->rw_work, pm);
        EnemyFmMotionSet(ew->fm_work, pfm);
        EnemyAnimeSetFootStepsData(obj, pfs);
    }
    EnemyAnimeSetSpeed(obj, ew->anime_speed);
    if (anime >= EN_JIN_ANM_RUN && anime <= EN_JIN_ANM_RUNLARM) EnemyClMovePartChangeSize(obj, BODY_SIZE_RUN);
    else EnemyClMovePartChangeSize(obj, BODY_SIZE);
}

/* A speed for its animations: mostly near 1, at the most 0.3 more or less. Types 1 and 3 are a fifth faster. */
// XBOX 0x000980b0 PC 0x00495280
static void EnemyJinmenChangeAnimeSpeed(sfObj *obj)
{
    EnemyJinmenWork *ew;
    ew = EnemyObjWork(obj);
    ew->anime_speed = sgMathNoise1fSub(-0.3f, 0.01f) + 1.0f;
    if (EnemyObjParameterType(obj)) ew->anime_speed *= 1.2f;
    EnemyAnimeSetSpeed(obj, ew->anime_speed);
}

/* From a certain frame on its hand, or what it holds, hurts, until it has hit somebody or the step ends. The empty hand of type 1 steals from Henry
   (EnemyRobItem: not the weapon in his hand), and it holds what it took from now on, even a candle. */
// XBOX 0x00098110 PC 0x004952e0
static void EnemyJinmenAttackSet(sfObj *obj)
{
    EnemyJinmenWork *ew;
    int fr;
    sfCldPart *pcp;
    sgSphere *psp;
    GameItem item;

    ew = EnemyObjWork(obj);
    switch (EnemyObjAnimeNum(obj)) {
    case EN_JIN_ANM_RATT1: fr = 12; break;
    case EN_JIN_ANM_RATT3: fr = 25; break;
    default: fr = 21; break;
    }

    if (EnemyAnimeNowFrame(obj) >= fr && ew->attack_kind) {
        switch (EnemyBattleAttackStart(obj, 0, ew->attack_kind, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE)) {
        case EN_ATTACK_START_NEW:
        case EN_ATTACK_START_GOES_ON:
            pcp = EnemyBattleAttackGetCld(obj, 0);
            sfCldPartSetParent(pcp, EnemyObjGetCharaBone(obj, JIN_BONE_HAND));
            psp = &sfCldPartLocalBody(pcp)->sphere;
            sgVectorClear(psp->center);
            psp->radius = EnemyObjCharaScale(obj) * 60.0f;

            /* longer weapons reach farther */
            switch (EnemyMyItem(obj)) {
            case ITEM_IRON_PIPE:
                psp->center[2] = 120.0f;
                psp->radius += 60.0f;
                break;
            case ITEM_DRIVER: case ITEM_SPOON: case ITEM_MID_MASHY: case ITEM_MASHY_IRON: case ITEM_MASHY: case ITEM_SPADE_MASHY:
            case ITEM_MASHY_NIBLICK: case ITEM_PITCHER: case ITEM_NIBLICK: case ITEM_PITCHING_WEDGE: case ITEM_SAND_WEDGE: case ITEM_PUTTER:
                psp->center[2] = 140.0f;
                psp->radius += 80.0f;
                break;
            }

            switch (EnemyBattleAttackResult(obj, 0)) {
            case GB_HIT_RES_PLAYER_HIT:
                if (ew->target_player == ENEMY_PLAYER_TYPE_PLAYER && EnemyMyItem(obj) == ITEM_EMPTY && EnemyObjType(obj) == EN_JIN_TYPE_THIEF) {
                    item = EnemyRobItem(obj);
                    if (item != ITEM_EMPTY && EnemyIsItemWithModel(item)) {
                        ew->weapon_obj = EnemyItemObjConstruct(item);
                        EnemyJinmenPassWeapon(obj);
                    }
                }
            /* fall through */
            case GB_HIT_RES_EILEEN_HIT:
                EnemyBattleAttackEnd(obj, 0);
                ew->attack_kind = BAK_NOTHING;
                break;
            }
            break;
        }
    }
}

/* Returns the number of the nearest message within reach from one that calls or, if there is none, from one that attacks (en_communication.c), or 0.
   It may be its own. */
// XBOX 0x000982d0 PC 0x00495490
static int EnemyJinmenCheckGather(sfObj *obj)
{
    int id;
    id = EnemyCommunicationSearch(ENEMY_KIND_JINMEN, ENEMY_COM_GATHER, EnemyObjTargetPos(obj));
    if (!id) id = EnemyCommunicationSearch(ENEMY_KIND_JINMEN, ENEMY_COM_ATTACK, EnemyObjTargetPos(obj));
    return id;
}

/* Returns 1 if the player is there and is not hurt just now, and no Gumhead within 10 m, itself included, has begun an attack in the last three
   seconds (EnemyJinmenSetGatherA). One that bumps into him attacks without asking. */
// XBOX 0x00098300 PC 0x004954c0
static int EnemyJinmenCanAttack(sfObj *obj)
{
    EnemyJinmenWork *ew;
    ew = EnemyObjWork(obj);
    if (!EnemyIsPlayerExistence(ew->target_player) || EnemyIsPlayerInDamage(ew->target_player)) return 0;
    return !EnemyCommunicationSearch(ENEMY_KIND_JINMEN, ENEMY_COM_ATTACK, EnemyObjTargetPos(obj));
}

/* these two tell all within 10 m: "come here", for ten seconds; "I attack", for three */
static void EnemyJinmenSetGather(sfObj *obj)
{
    EnemyCommunicationSet(obj, ENEMY_KIND_JINMEN, ENEMY_COM_GATHER, EnemyObjTargetPos(obj), METER(10.0f), 10.0f);
}

static void EnemyJinmenSetGatherA(sfObj *obj)
{
    EnemyCommunicationSet(obj, ENEMY_KIND_JINMEN, ENEMY_COM_ATTACK, EnemyObjTargetPos(obj), METER(10.0f), 3.0f);
}

static void EnemyJinmenSoundStart(sfObj *obj) { EnemySoundTypeEntry(obj, EN_SOUND_TYPE_JINMEN); }
static void EnemyJinmenSoundStop(sfObj *obj) { EnemySoundTypeRemove(obj, EN_SOUND_TYPE_JINMEN); }

/* Lays what it held on the floor half a meter beside it, on the other side if there is no room, else under it. If that fails too the thing is lost,
   and turns up elsewhere later (EnemyLostItemReplace). */
// XBOX 0x00098350 PC 0x00495510
static void EnemyJinmenLeftItemSet(sfObj *obj)
{
    EnemyJinmenWork *ew;
    GameItem item;
    EnemyMeasureResult mres;
    sgBone *bone;
    float *bpos;
    float *brot;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 trot;
    sgVec4 trot2;

    ew = EnemyObjWork(obj);
    item = EnemyMyItem(obj);
    if (item == ITEM_EMPTY) return;
    switch (ew->first_item) {
    case ITEM_MID_MASHY: EVENT_FLAG_ON(EVENT_CLUB_MID_MASHY); break;
    case ITEM_MASHY_NIBLICK: EVENT_FLAG_ON(EVENT_CLUB_MASHY_NIBLICK); break;
    case ITEM_PITCHER: EVENT_FLAG_ON(EVENT_CLUB_PITCHER); break;
    case ITEM_PITCHING_WEDGE: EVENT_FLAG_ON(EVENT_CLUB_PITCHING_WEDGE); break;
    case ITEM_SAND_WEDGE: EVENT_FLAG_ON(EVENT_CLUB_SAND_WEDGE); break;
    }

    ew->first_item = ITEM_EMPTY;
    EnemyMyItemVanish(obj);

    bone = EnemyObjGetCharaBone(obj, JIN_BONE_WAIST);
    bpos = sgBoneAbsTrans(bone);
    brot = sgBoneAbsRot(bone);
    sgVectorClear(vec);
    vec[0] = EnemyObjCharaScale(obj) * METER(0.5f);
    sgQuatMulVector(vec, brot, vec);
    sgVector3Add(tpos, bpos, vec);
    sgVectorCopy(vec, tpos);
    vec[1] -= 60.0f;
    if (EnemyMeasureFloor(&mres, vec)) {
        if (mres.pos[1] < bpos[1] + METER(2.0f)) sgVectorCopy(tpos, mres.pos);
    } else {
        sgVectorCopy(mres.normal, (float *)en_vector_unit_y_minus);
    }
    sgVector3Sub(vec, bpos, tpos);
    sgQuatFromAxisAngle(trot, sg_vector_unit_y, sgVu0Atan(vec));
    sgVu0QuatAdjustToNormal(trot, trot, mres.normal);
    switch (item) {
    case ITEM_WINE_BOTTLE:                  /* it lies on its side */
        sgQuatFromAxisAngle(trot2, sg_vector_unit_x, RAD(-90));
        sgQuatMul(trot, trot, trot2);
        tpos[1] -= METER(0.26f);
        break;
    }

    if (!EnemyLeftItemSet(item, tpos, trot)) {
        sgQuatFromAxisAngle(trot2, mres.normal, RAD(180));
        sgVector3Sub(vec, tpos, bpos);
        sgQuatMulVector(vec, trot2, vec);
        sgVector3Add(tpos, bpos, vec);
        sgQuatMul(trot, trot2, trot);
        if (!EnemyLeftItemSet(item, tpos, trot) && !EnemyLeftItemSetForce(item, bpos, trot)) EnemyLostItemSet(item);
    }
}

/* Registers: as soon as it notices the player, func happens (or the step begins). It sees him within 15 m and 60 degrees to either side, and notices
   him within 3 m in any case. */
// XBOX 0x000985f0 PC 0x00495860
static void EnemyJinmenFindPlayer(sfObj *obj, EnemyJinmenNext func)
{
    EnemyJinmenWork *ew;
    EnemySenseData *es;

    ew = EnemyObjWork(obj);
    es = ew->player_check;
    es->pos = EnemyObjTargetPos(obj);
    es->rot = EnemyObjCharaRot(obj);
    if (EnemyIsPlayerStealthily(ew->target_player)) {       /* never: nothing sets PlayerUIWork.silent. The same in the next function */
        es->dist_limit = METER(5.0f);
        es->dist_limit2 = METER(1.0f);
        es->angle_limit = RAD(30);
    } else {
        es->dist_limit = METER(15.0f);
        es->dist_limit2 = METER(3.0f);
        es->angle_limit = RAD(60);
    }
    es->check_height = METER(0.8f);
    es->type = EN_SENSE_TYPE_SIGHT_OF_PLAYER;
    es->player = ew->target_player;
    if (NEXT_IS_STEP(func)) EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, (int)func);
    else EnemyEventSet(EnemyEDSenseTest, es, func, obj);
}

/* The opposite: as soon as he is neither seen within 20 m and 90 degrees to either side nor within 5 m. */
// XBOX 0x000986c0 PC 0x00495910
static void EnemyJinmenNoFindPlayer(sfObj *obj, EnemyJinmenNext func)
{
    EnemyJinmenWork *ew;
    EnemySenseData *es;

    ew = EnemyObjWork(obj);
    es = ew->player_check;
    es->pos = EnemyObjTargetPos(obj);
    es->rot = EnemyObjCharaRot(obj);
    if (EnemyIsPlayerStealthily(ew->target_player)) {
        es->dist_limit = METER(7.0f);
        es->dist_limit2 = METER(2.0f);
        es->angle_limit = RAD(45);
    } else {
        es->dist_limit = METER(20.0f);
        es->dist_limit2 = METER(5.0f);
        es->angle_limit = RAD(90);
    }
    es->check_height = METER(0.8f);
    es->type = EN_SENSE_TYPE_NOSIGHT_OF_PLAYER;
    es->player = ew->target_player;
    if (NEXT_IS_STEP(func)) EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, (int)func);
    else EnemyEventSet(EnemyEDSenseTest, es, func, obj);
}

/* As EnemyJinmenFindPlayer, but for an attack: only 30 degrees to either side and 3 m, or 1.5 m upright, and only if he may be attacked now. */
// XBOX 0x00098790 PC 0x004959c0
static void EnemyJinmenFindPlayerAttack(sfObj *obj, EnemyJinmenNext func)
{
    EnemyJinmenWork *ew;
    EnemySenseData *es;

    ew = EnemyObjWork(obj);
    es = ew->player_check;
    if (EnemyMayAttackPlayer(ew->target_player)) {
        es->pos = EnemyObjTargetPos(obj);
        es->rot = EnemyObjCharaRot(obj);
        if (EnemyObjMode(obj) == EN_JIN_MODE_STAND) es->dist_limit = METER(1.5f);
        else es->dist_limit = METER(3.0f);
        es->dist_limit2 = METER(0.5f);
        es->angle_limit = RAD(30);
        es->check_height = METER(0.8f);
        es->type = EN_SENSE_TYPE_SIGHT_OF_PLAYER;
        es->player = ew->target_player;
        if (NEXT_IS_STEP(func)) EnemyEventSetChangeStep(EnemyEDSenseTest, es, obj, (int)func);
        else EnemyEventSet(EnemyEDSenseTest, es, func, obj);
    }
}

/* Registers what a hit will do to it in this frame. As a rule that is the step DAMAGE. While it gets up or is still hidden a hit only makes a sound.
   Those that leap by cannot be hit. */
// XBOX 0x0009dcc0 PC 0x0049a310
static void EnemyJinmenSetEventDamageCheck(sfObj *obj)
{
    switch (EnemyObjStep(obj)) {
    case EN_JIN_STEP_DAMAGE:
        EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDJinmenAdditionalDamage, obj);
        break;
    case EN_JIN_STEP_DOWN:
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_RISE) EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDBattleDamageRefrect, obj);
        else EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDJinmenAdditionalDamageDown, obj);
        break;
    case EN_JIN_STEP_JUMP:
    case EN_JIN_STEP_NOMOVE:
        break;
    case EN_JIN_STEP_DESCENT:
        if (EnemyObjSubStep(obj) < DESCENT_FALL) {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDBattleDamageRefrect, obj);
            break;
        }
    /* fall through */
    default:
        EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_JIN_STEP_DAMAGE);
        break;
    }
}

static void EnemyJinmenSetEventGather(sfObj *obj)
{
    EnemyEventSet(EnemyEDJinmenCheckGather, obj, EnemyEDJinmenGather, obj);
}

/* Like EnemyBattleDamageAnime, with chances of its own. dir: the direction of the hit as the enemy sees it; down: 1: it falls; mode: 1: it is on all
   fours. */
// XBOX 0x00098860 PC 0x00495a70
static EnemyBattleDamageAnimeNumber damage_anime(BattleDamageType type, float *dir, int down, int mode)
{
    EnemyBattleDamageAnimeNumber m;
    float r;
    int b = dir[2] <= 0.0f ? 0 : 1;         /* 1: from behind */

    m = EN_BDANM_EXTRA;
    r = sgMathRandF();
    switch (type) {
    case BDT_GUN:
        if (!down) {
            if (!b && !mode && r < 0.2f) m = EN_BDANM_DMP3; else m = EN_BDANM_DMP1 + b;
        } else {
            if (!b && !mode && r < 0.2f) m = EN_BDANM_XXP3; else m = EN_BDANM_XXP1 + b;
        }
        break;
    case BDT_REVOLVER:
    case BDT_SCOOP_ST:
    case BDT_HATCHET_ST:
    case BDT_PICK_ST:
        m = EN_BDANM_XXG1 + b;
        break;
    case BDT_PIPE:
    case BDT_SMALL:
        if (!down) {
            if (r < 0.15f) m = EN_BDANM_DMP3; else m = EN_BDANM_DMH1 + b;
        } else {
            if ((!b && !mode && r < 0.3f) || (mode && r < 0.15f)) m = EN_BDANM_XXP3; else m = EN_BDANM_XXP1 + b;
        }
        break;
    case BDT_PIPE_ST:
    case BDT_BOTTLE:
        if (!down) m = EN_BDANM_DMP1 + b;
        else m = EN_BDANM_XXP1 + b;
        break;
    case BDT_BAT:
    case BDT_CLUB:
        if (!down) {
            if (r < 0.7f) m = EN_BDANM_DMP3; else m = EN_BDANM_DMP1 + b;
        } else {
            /* hit from the front, both are the same. Perhaps XXP3 was meant */
            if ((!b || mode) && r < 0.7f) m = EN_BDANM_XXP1; else m = EN_BDANM_XXP1 + b;
        }
        break;
    case BDT_BAT_ST:
    case BDT_CLUB_ST:
        if (!down) m = EN_BDANM_DMS1 + b;
        else m = EN_BDANM_XXS1 + b;
        break;
    case BDT_CUTTER:
        if (!down) m = EN_BDANM_DMH1 + b;
        else m = EN_BDANM_XXP1 + b;
        break;
    case BDT_CUTTER_ST:
        if (!down) {
            if (!b && !mode && r < 0.5f) m = EN_BDANM_DMP3; else m = EN_BDANM_DMP1 + b;
        } else {
            if (!b && !mode && r < 0.5f) m = EN_BDANM_XXP3; else m = EN_BDANM_XXP1 + b;
        }
        break;
    case BDT_BOTTLE_ST:
        if (!down) {
            if (!b && !mode && r < 0.5f) m = EN_BDANM_DMP3; else m = EN_BDANM_DMS1 + b;
        } else {
            if (!b && !mode && r < 0.5f) m = EN_BDANM_XXP3; else m = EN_BDANM_XXS1 + b;
        }
        break;
    case BDT_SCOOP:
        if (!down) {
            if (!mode || r < 0.7f) m = EN_BDANM_DMP3; else m = EN_BDANM_DMP1 + b;
        } else {
            if (!mode || r < 0.7f) m = EN_BDANM_XXP3; else m = EN_BDANM_XXP1 + b;
        }
        break;
    case BDT_HATCHET:
        if (!down) {
            if ((!b && !mode && r < 0.7f) || (mode && r < 0.5f)) m = EN_BDANM_DMP3; else m = EN_BDANM_DMP1 + b;
        } else {
            if ((!b && !mode && r < 0.7f) || (mode && r < 0.5f)) m = EN_BDANM_XXP3; else m = EN_BDANM_XXP1 + b;
        }
        break;
    case BDT_PICK:
        m = EN_BDANM_XXP3;
        break;
    case BDT_STUNGUN:
        if (mode && r < 0.8f) m = EN_BDANM_XXP3; else m = EN_BDANM_XXP1 + b;
        break;
    case BDT_CHAINSAW:
    case BDT_CHAINSAW_ST:
        m = EN_BDANM_DMC;
        break;
    }

    return m;
}

/* Starts the animation for a hit and adds its push to hitback. Returns the next sub step of DAMAGE. */
// XBOX 0x00098b60 PC 0x00495d90
static int EnemyJinmenAddDamage(sfObj *obj, EnemyBattleDamage *bd)
{
    EnemyJinmenWork *ew;
    sgVec4 dir;
    sgVec4 rrot;
    int motion;
    int d;
    int nextstep;
    float s;

    ew = EnemyObjWork(obj);
    sgQuatConjugate(rrot, EnemyObjCharaRot(obj));
    sgQuatMulVector(dir, rrot, bd->dir);
    d = EnemyBattleEndurance(obj) <= 0.0f;
    motion = damage_anime(bd->type, dir, d, EnemyObjMode(obj) == EN_JIN_MODE_FOUR);
    s = 1.0f;
    if (motion != EN_BDANM_EXTRA) {
        if (motion == EN_BDANM_DMC) {
            nextstep = DAMAGE_CHAINSAW;
            ew->timer = 0.0f;
        } else if (EnemyBattleAnimeIsDown(motion)) {
            nextstep = DAMAGE_FALL;
            s = sgMathRandFs() * 0.2f + 1.0f;
        } else {
            nextstep = DAMAGE_STAGGER;
            s = sgMathRandFs() * 0.4f + 1.0f;
        }
        motion += EN_JIN_ANM_DMH1;
    } else if (bd->kind == BAK_PLAYER_SPRAY) {
        motion = d + EN_JIN_ANM_DMP1;       /* DMP2 if its endurance is used up, wherever the spray comes from */
        nextstep = DAMAGE_SPRAY;
    } else {
        motion = EN_JIN_ANM_DMP1;
        nextstep = DAMAGE_STAGGER;
    }

    sgVector3Scale(dir, bd->dir, bd->shock);
    sgVector3Add(ew->hitback, ew->hitback, dir);
    if (EnemyObjMode(obj)) motion += EN_JIN_ANM_RDMH1 - EN_JIN_ANM_DMH1;

    switch (motion) {
    case EN_JIN_ANM_XXP1: case EN_JIN_ANM_XXP3: case EN_JIN_ANM_XXS1: case EN_JIN_ANM_XXG1: case EN_JIN_ANM_DMC: case EN_JIN_ANM_XXC1:
    case EN_JIN_ANM_XXC2: case EN_JIN_ANM_RXXG1:
        ew->falling_direction = 0;
        break;
    default:
        ew->falling_direction = 1;
        break;
    }

    EnemyJinmenAnimeSet(obj, motion);
    EnemyAnimeSetSpeed(obj, s);
    return nextstep;
}

// XBOX 0x00098d20 PC 0x00495f90
static void EnemyJinmenSetStairsDown(sfObj *obj, float *normal)
{
    sgVec4 rot;

    sgVu0QuatAdjustToNormal(rot, EnemyObjCharaRot(obj), normal);
    EnemyObjSetCharaRotByCenter(obj, rot);
    EnemyClMovePartChangeSize(obj, METER(0.2f));
    EnemyObjSetCenterHeight(obj, LIE_HEIGHT);
    EnemyObjSetMode(obj, EN_JIN_MODE_STAIRS);
}

/* Hit again while it still reacts to the last hit. If it is falling, it only loses health. */
// XBOX 0x00098d70 PC 0x00495fe0
static void EnemyEDJinmenAdditionalDamage(void *obj, int result)
{
    EnemyJinmenWork *ew;
    EnemyBattleDamage bd;
    sgVec4 vec;
    int s;
    int nextstep;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    EnemyBattleReduceHP(obj, bd.damage);
    if (!BattleAttackIsContinuiously(bd.kind)) {
        if (EnemyBattleDamageSoundType(bd.kind) == EN_DAMAGE_SOUND_QUIET) EnemySoundCallTR(obj, SE_JIN_DAMAGE_S, 1.0f);
        else if (EnemyBattleHP(obj) > 0.0f) EnemySoundCallT(obj, SE_JIN_DAMAGE);
        else EnemySoundCallFinishT(obj, SE_JIN_DIE);
    } else {
        EnemySoundCallTR(obj, SE_JIN_DAMAGE_S, 1.0f);
        if (EnemyBattleHP(obj) > 0.0f) ew->timer = 0.0f;
    }

    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    if (EnemyObjSubStep(obj) == DAMAGE_FALL || EnemyObjSubStep(obj) == DAMAGE_STAIRS) return;
    nextstep = EnemyJinmenAddDamage(obj, &bd);
    s = EnemyClCheckStairs(EnemyObjTargetPos(obj), vec);
    if (nextstep == DAMAGE_STAGGER && s && EnemyObjMode(obj) == EN_JIN_MODE_FOUR && sgMathRandF() < 0.3f) {
        ew->falling_direction = 1;
        nextstep = DAMAGE_FALL;
    }
    if (nextstep == DAMAGE_FALL) {
        EnemyObjTargetPosIsMovePart(obj, LIE_HEIGHT);
        if (s) {
            EnemyJinmenSetStairsDown(obj, vec);
            nextstep = DAMAGE_STAIRS;
        } else {
            EnemyObjSetMode(obj, EN_JIN_MODE_LIE);
        }
    }
    EnemyObjSetSubStep(obj, nextstep);
}

/* Hit while it lies on the ground. A finishing attack takes all the health it has left. */
// XBOX 0x00098f30 PC 0x004961a0
static void EnemyEDJinmenAdditionalDamageDown(void *obj, int result)
{
    EnemyJinmenWork *ew;
    EnemyBattleDamage bd;
    sgVec4 pos;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    if (BattleAttackIsFinish(bd.kind)) {
        bd.damage = EnemyBattleHP(obj);
        EnemySoundCallFinishT(obj, SE_JIN_DIE);
        ew->finish_count++;
    } else {
        EnemySoundCallT(obj, SE_JIN_DAMAGE);
    }
    EnemyBattleReduceHP(obj, bd.damage);
    EnemyJinmenAnimeSet(obj, ew->falling_direction + EN_JIN_ANM_XXD1);
    if (EnemyObjSubStep(obj) == DOWN_DIE) { /* that takes a little longer now */
        ew->timer += sgMathRandF() * sgMathRandF() * 3.0f;
    } else if (EnemyBattleHP(obj) <= 0.0f) {
        if (ew->weapon_obj) {
            EnemyItemObjDestruct(ew->weapon_obj);
            ew->weapon_obj = 0;
        }
        EnemyJinmenLeftItemSet(obj);
        EnemyObjGetCharaBonePos(obj, JIN_BONE_WAIST, pos);
        EnemyEffectSetBloodPool(pos, METER(0.8f));
        ew->timer = sgMathRandF() * 3.0f + 1.0f;
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyObjSetSubStep(obj, DOWN_DIE);
    }
}

/* It has got up, with 10 more health. */
// XBOX 0x00099070 PC 0x004962f0
static void EnemyEDJinmenRevival(void *obj, int result)
{
    EnemyBattleAddHP(obj, 10.0f);
    EnemyObjSetCenterHeight(obj, STAND_HEIGHT);
    EnemyObjTargetPosIsMovePart(obj, STAND_HEIGHT);
    if (EnemyObjType(obj) < EN_JIN_TYPE_GUARD) EnemyObjSetStep(obj, EN_JIN_STEP_CAUTION);
    else EnemyObjSetStep(obj, EN_JIN_STEP_GUARD);
}

/* After each leap back: once more, or something else. At most three in a row, and no further one if there is a wall within 1 m behind it; types 2 and
   3 leap only once. */
// XBOX 0x000990c0 PC 0x00496340
static void EnemyEDJinmenBackStepEnd(void *obj, int result)
{
    EnemyJinmenWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 vec;

    ew = EnemyObjWork(obj);
    pos = EnemyObjTargetPos(obj);
    if (EnemyJinmenCheckLeap(obj)) {
        EnemyObjSetStep(obj, EN_JIN_STEP_LEAP);
        return;
    }
    if (EnemyObjType(obj) >= EN_JIN_TYPE_GUARD) {
        EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RNT_NT);
        EnemyObjSetSubStep(obj, AWAY4_GET_UP_GUARD);
        return;
    }
    if (++ew->b_count >= 3) {
        if (EnemyPlayerDistance(obj, ew->target_player) < METER(3.0f)) {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RNT_NT);
            EnemyObjSetSubStep(obj, AWAY4_GET_UP);
        } else {
            EnemyObjSetStep(obj, EN_JIN_STEP_KABADDI);
        }
        return;
    }
    if (ew->timer <= 0.0f && EnemyPlayerDistance(obj, ew->target_player) > METER(3.0f)) {
        if (EnemySearchNearestEnemyByKind(obj, pos, ENEMY_KIND_JINMEN, METER(10.0f), tpos)) {
            EnemyObjSetStep(obj, EN_JIN_STEP_KABADDI);
        } else if (sgMathRandF() < 0.5f) {
            ew->timer = sgMathRandF() * 3.0f;
            EnemyObjNextSubStep(obj);
        } else {
            EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RNT_NT);
            EnemyObjSetSubStep(obj, AWAY4_GET_UP);
        }
        return;
    }
    EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
    sgVector3Scale(vec, vec, METER(1.0f));
    sgVector3Sub(tpos, pos, vec);
    if (EnemyClCheckHitOnlyWall(0, pos, tpos)) {
        EnemyObjSetSubStep(obj, AWAY4_REST_START);
        return;
    }
    EnemyJinmenAnimeSet(obj, EN_JIN_ANM_RUNB);
}

// XBOX 0x00099270 PC 0x00496530
static int EnemyEDJinmenCheckGather(void *obj) { return EnemyJinmenCheckGather(obj); }

/* It has heard a message: goes there, if the player is more than 5 m away. */
// XBOX 0x000992b0 PC 0x00496570
static void EnemyEDJinmenGather(void *obj, int result)
{
    EnemyJinmenWork *ew;
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    ew = EnemyObjWork(obj);
    if (EnemyPlayerDistance(obj, ew->target_player) < METER(5.0f)) return;
    EnemyObjSetStep(obj, EN_JIN_STEP_GATHER);
}

/* After an attack: screams, unless that was ATT1. */
// XBOX 0x00099300 PC 0x004965c0
static void EnemyEDJinmenExciteSoundCall(void *obj, int result)
{
    if (EnemyObjAnimeNum(obj) != EN_JIN_ANM_ATT1) EnemySoundCallT(obj, SE_JIN_EXCITE);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
