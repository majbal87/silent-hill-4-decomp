/* sh4/game/enemy/en_manage.c: remembers the enemies the player has left behind: up to 64, of all stages, with their place and state, together
   with the pools of blood and a bit for every enemy that is dead for good. This data goes into the saved game.
   When an enemy is about to be made for the scene, EnemyManageEntry says whether it may appear; while the player is elsewhere,
   EnemyManageExecute lets the remembered ones go on (ghosts follow him from scene to scene). */
#include "enemy.h"
#include "gamemain.h"
#include "sg_utility.h"
#include "en_hit_effect.h"
#include "en_mush.h"
#include "en_flames.h"
#include "en_multi.h"
#include "en_pickgirl.h"
#include "player_battle.h"

#define MANAGE_VERSION 7                    /* EnemyManageData.version */
#define MANAGE_SCENE_NOWHERE 99             /* a ghost that waits for the player in no scene */
#define MANAGE_SPROUT_TIME 3000.0f          /* seconds after which something grows out of a dead enemy */
/* EnemyManage.stage, besides a GAME_STAGE_... */
#define MANAGE_STAGE_NONE   (-1)            /* a new game */
#define MANAGE_STAGE_LOADED (-2)            /* from a saved game: no stage_init */
/* EnemyManageReplaceInfo.latter */
#define REPLACE_FIRST_HALF  0
#define REPLACE_LATTER_HALF 1
#define REPLACE_BOTH_HALVES 2
enum { MANAGE_STEP_NONE, MANAGE_STEP_MAIN, MANAGE_STEP_END };                       /* EnemyManage.step */

/* EnemyManageDataEntry: which enemy is forgotten first when all places are taken. MADE: made during the game, so it stands in no scene's table */
enum {
    FORGET_FREE,                            /* 0 a free place */
    FORGET_STAGE_MADE,                      /* 1 in another stage */
    FORGET_STAGE_ALIVE,
    FORGET_SCENE_MADE,                      /* 3 in another scene of this stage */
    FORGET_HERE_MADE,                       /* 4 in this scene */
    FORGET_MM,                              /* 5 this kind in this stage */
    FORGET_STAGE_DEAD,
    FORGET_MUSH,                            /* 7 these two kinds in this stage */
    FORGET_HIL,
    FORGET_SCENE_ALIVE,                     /* 9 all others in this stage */
    FORGET_HERE_ALIVE,
    FORGET_SCENE_DEAD,
    FORGET_HERE_DEAD,
    FORGET_GHOST,                           /* 13 wherever it is */
    FORGET_MAX
};

typedef struct {                            /* enemies that later versions of the game place differently: forget them in an old saved game */
    char stage;                             /* 0 */
    char latter;                            /* 1 REPLACE_...: the half of the game */
    char version;                           /* 2 the first version that has the new places */
} EnemyManageReplaceInfo;

typedef struct {
    sgVec4 scene_move;                      /* 0000 these four: EnemyManageMoveScene, done at the next scene */
    EnemyManageData data;                   /* 0010 */
    float stay_time;                        /* 1b98 seconds since the scene began */
    int stage;                              /* 1b9c */
    int latter;                             /* 1ba0 1: second half of the game */
    int step;                               /* 1ba4 */
    int ms_old_scene;                       /* 1ba8 */
    int ms_new_scene;                       /* 1bac 0: nothing to do */
    int additional_scene;                   /* 1bb0 */
    EnemyManageMoveSceneType ms_type;       /* 1bb4 */
    sfObj *finished_ghost;                  /* 1bb8 the ghost the player is pinning down with a sword */
    sfObj *released_ghost;                  /* 1bbc the one he pulls the sword from */
    int flag_wait_check;                    /* 1bc0 1: EnemyManageMayAppearGhost said no only because of an event; nothing reads it */
} EnemyManage;                              /* 0x1bc4 bytes */

static EnemyManage enemy_manage;

static EnemyManageReplaceInfo replace_info[14] = {
    { GAME_STAGE_SUBWAY, REPLACE_LATTER_HALF, 1 }, { GAME_STAGE_BUILDING, REPLACE_LATTER_HALF, 1 },
    { GAME_STAGE_FOREST, REPLACE_LATTER_HALF, 2 }, { GAME_STAGE_WATER, REPLACE_FIRST_HALF, 3 },
    { GAME_STAGE_WATER, REPLACE_LATTER_HALF, 3 }, { GAME_STAGE_PAST_HOME, REPLACE_BOTH_HALVES, 4 },
    { GAME_STAGE_FOREST, REPLACE_FIRST_HALF, 5 }, { GAME_STAGE_WATER, REPLACE_FIRST_HALF, 5 },
    { GAME_STAGE_BUILDING, REPLACE_FIRST_HALF, 5 }, { GAME_STAGE_HOME, REPLACE_BOTH_HALVES, 5 },
    { GAME_STAGE_HOSPITAL, REPLACE_BOTH_HALVES, 5 }, { GAME_STAGE_SUBWAY, REPLACE_LATTER_HALF, 5 },
    { GAME_STAGE_BUILDING, REPLACE_LATTER_HALF, 6 }, { GAME_STAGE_WATER, REPLACE_LATTER_HALF, 7 }
};

// XBOX 0x00067b10 PC 0x00463950
void EnemyManageDataInit(void)
{
    int i;

    sgQzero(&enemy_manage, sizeof(enemy_manage));
    for (i = 0; i < EN_MANAGE_DATA_MAX; i++) enemy_manage.data.data[i].condition = ENEMY_CONDITION_NOENTRY;
    enemy_manage.stay_time = 0.0f;
    enemy_manage.stage = MANAGE_STAGE_NONE;
    enemy_manage.step = MANAGE_STEP_NONE;
    enemy_manage.data.hil_size = 1.0f;
    enemy_manage.data.version = MANAGE_VERSION;
}

/* 1: the enemy stands in a scene's table; 0: it was made during the game */
// XBOX 0x00068f80 PC 0x00464ef0
int EnemyManageCheckTableID(u32 id)
{
    if (EnemyManageIsGhostID(id)) return 1;
    return GameObjSetTableID_IsValid(id);
}

int EnemyManageIsGhostID(u32 id) { return (id & 0xffff0000) == 0xffff0000; }

/* where a stage's bits begin in destroy_flag. The other stages share the first ones */
// XBOX 0x00067b80 PC 0x004639c0
static int get_serial_base(int stage)
{
    int num = 0;

    switch (stage) {
    case GAME_STAGE_SUBWAY: num = 0x80; break;
    case GAME_STAGE_FOREST: num = 0x100; break;
    case GAME_STAGE_WATER: num = 0x180; break;
    case GAME_STAGE_BUILDING: num = 0x300; break;
    case GAME_STAGE_HOSPITAL: num = 0x3c0; break;
    case GAME_STAGE_HOME: num = 0x20; break;
    case GAME_STAGE_PAST_HOME: num = 0x2c0; break;
    }
    return num;
}

/* the enemy with this number (SERIAL in the scenes' tables, from 1; 0: it has none) is dead for good: it never appears again, not even as a body */
// XBOX 0x00067be0 PC 0x00463a20
void EnemyManageFlagSet(int stage, int serial)
{
    int n;
    if (serial <= 0) return;
    n = get_serial_base(stage) + serial;
    enemy_manage.data.destroy_flag[n / 32] |= 1 << (n & 31);
}

// XBOX 0x00067c20 PC 0x00463a60
int EnemyManageFlagCheck(int stage, int serial)
{
    int n;
    if (serial <= 0) return 0;
    n = get_serial_base(stage) + serial;
    return (enemy_manage.data.destroy_flag[n / 32] & (1 << (n & 31))) != 0;
}

/* an id for an enemy that is in no table */
// XBOX 0x00067c60 PC 0x00463aa0
u32 EnemyManageGetNewID(void)
{
    EnemyManageDataOne *pe;
    int i;
    u32 id;
    u32 nid;
    sfObj *obj;

    nid = 1;
    pe = enemy_manage.data.data;
    for (i = 0; i < EN_MANAGE_DATA_MAX; i++, pe++) {
        if (pe->condition != ENEMY_CONDITION_NOENTRY) {
            id = pe->id;
            if (!GameObjSetTableID_GetStage(id) && id >= nid) nid = id + 1;
        }
    }
    for (obj = EnemyControlSearchObj(0); obj; obj = EnemyControlSearchObj(obj)) {
        id = EnemyObjID(obj);
        if (!GameObjSetTableID_GetStage(id) && id >= nid) nid = id + 1;
    }
    return nid;
}

static void stage_init(void) {}

/* The enemies of one scene go to another: for the subway train, which scene 22 shows elsewhere than scene 14. Those in the train are moved with it.
   Worms stay behind. */
// XBOX 0x00067ce0 PC 0x00463b30
static void move_scene_exec(void)
{
    sgVec4 pos;
    int stage = enemy_manage.stage;
    int old_scene = enemy_manage.ms_old_scene;
    int new_scene = enemy_manage.ms_new_scene;
    EnemyManageMoveSceneType type = enemy_manage.ms_type;
    float *move = enemy_manage.scene_move;
    EnemyManageDataOne *pe = enemy_manage.data.data;
    int i;
    int f;

    for (i = 0; i < EN_MANAGE_DATA_MAX; i++, pe++) {
        if (pe->condition != ENEMY_CONDITION_NOENTRY && pe->stage == stage && pe->scene == old_scene && pe->kind != ENEMY_KIND_MM) {
            EnemyTransToLocalPos(pos, pe->pos);
            f = 1;
            switch (type) {
            case EN_MOVESCENE_IN_SB14_TRAIN:    /* those outside the train change the scene, but not their place */
                if (pos[2] > -600.0f || pos[0] < 3000.0f) f = 0;
                break;
            }
            pe->scene = new_scene;
            if (f) {
                sgVector3Add(pos, pe->pos, move);
                sgVectorCopy(pe->pos, pos);
            }
        }
    }
}

// XBOX 0x00067db0 PC 0x00463c40
void EnemyManageSceneInit(void)
{
    int stage = EnemyNowStage();

    if (enemy_manage.stage != stage) {
        if (enemy_manage.stage != MANAGE_STAGE_LOADED) stage_init();
        enemy_manage.stage = stage;
        enemy_manage.latter = StageInfoIsLatterHalf();
    }
    enemy_manage.step = MANAGE_STEP_MAIN;
    enemy_manage.stay_time = 0.0f;

    /* enemies attack only when stay_time has reached 5 seconds (EnemyMayAttackPlayer): in these scenes sooner */
    if (stage == GAME_STAGE_HOSPITAL) {
        switch (EnemyNowScene()) {
        case SCENE_HS32_CORRIDOR:           /* with WHEELs and NURSEs */
            enemy_manage.stay_time = 3.0f;
            break;
        case 3:                             /* in each of these three a NURSE or two */
        case 23:
        case 33:
            enemy_manage.stay_time = 2.0f;
            break;
        }
    }

    enemy_manage.finished_ghost = 0;
    enemy_manage.released_ghost = 0;
    if (enemy_manage.ms_new_scene) {
        move_scene_exec();
        enemy_manage.ms_new_scene = 0;
        enemy_manage.ms_old_scene = 0;
        enemy_manage.ms_type = EN_MOVESCENE_ALL;
        sgVectorClear(enemy_manage.scene_move);
    }
    enemy_manage.additional_scene = 0;
}

/* puts back what was in the scene: the blood, the MUSH; and lets new MUSH grow out of enemies that have been dead for long */
// XBOX 0x00067e90 PC 0x00463d40
void EnemyManageSceneSet(void)
{
    EnemyManageBloodPoolData *pbp;
    EnemyManageDataOne *pe;
    sfObj *obj;
    int i;
    int n;
    int stage;
    int scene;
    float t;
    sgVec4 pos;

    stage = EnemyNowStage();
    scene = EnemyNowScene();
    pos[3] = 0.0f;

    pbp = enemy_manage.data.bloodpool;
    for (i = 0; i < EN_MANAGE_BLOODPOOL_MAX; i++, pbp++) {
        if (pbp->stage == stage && pbp->scene == scene && pbp->size > 0.0f) {
            pos[0] = pbp->pos[0];
            pos[1] = pbp->pos[1];
            pos[2] = pbp->pos[2];
            EnemyEffectSetBloodPoolFast(pos, pbp->size);
            pbp->lru_point = 0;
        } else if (pbp->stage) {
            if (pbp->lru_point != 0xffff) pbp->lru_point++;
        }
    }

    if (EnemyCanSproutInScene()) {
        /* those that were made during the game stand in no table, so nobody else makes them again */
        pe = enemy_manage.data.data;
        n = 0;
        for (i = 0; i < EN_MANAGE_DATA_MAX; i++, pe++) {
            if (pe->condition != ENEMY_CONDITION_NOENTRY && pe->kind == ENEMY_KIND_MUSH && pe->stage == stage && pe->scene == scene) {
                EnemyMakeNewObj(pe->id, 0, pe->pos, 0.0f, 0, EnemyMushHandle, EnemyMushConstruct, EnemyMushDestruct, EnemyMushDraw);
                n++;
            }
        }

        /* new ones: one for every 50 minutes that a body has lain, until there are ten that stand in no table.
           BUG (original): the test for a dead enemy reads pe, which stands behind the last kept enemy after the loop above, and not the
           enemy's own condition. What it reads there is bloodpool[1].lru_point: new MUSH grow only while that count of the second
           remembered pool of blood is exactly 11 as the player comes in. So on the Xbox hardly any MUSH grows out of a dead enemy that is
           still there. The PC version keeps a list of the dead for this test (enemy_manage_dead_id). */
        for (obj = EnemyControlSearchObj(0); obj; obj = EnemyControlSearchObj(obj)) {
            if (pe->condition == ENEMY_CONDITION_DEAD && EnemyCanSprout(EnemyObjKind(obj))) {
                t = EnemyObjLeaveTime(obj);
                while ((t -= MANAGE_SPROUT_TIME) >= 0.0f && n < 10) {
                    if (!EnemyMushSprout(EnemyObjTargetPos(obj), t)) break;
                    n++;
                    EnemyObjSetLeaveTime(obj, t);
                }
            }
        }
    }
}

// XBOX 0x00068060 PC 0x00463f30
void EnemyManageSceneEnd(void) { enemy_manage.step = MANAGE_STEP_END; }
// XBOX 0x00068070 PC 0x00463f40
int EnemyManageInMainStep(void) { return enemy_manage.step == MANAGE_STEP_MAIN; }

// XBOX 0x00068080 PC 0x00463f50
int EnemyManageInPause(void)
{
    if (GamePauseIsPausing()) return EN_PAUSE_NOW;
    return GamePauseShiftNextLoop() ? EN_PAUSE_NEXT : EN_PAUSE_NO;
}

// XBOX 0x000680a0 PC 0x00463f70
float EnemyManageStayTime(void) { return enemy_manage.stay_time; }

/* How big the leeches (HIL) are, 1 to 2. They grow with each one that is forgotten here, and shrink twice as much with each that dies. */
// XBOX 0x000680b0 PC 0x00463f80
float EnemyManageHilSize(void) { return enemy_manage.data.hil_size; }

void EnemyManageHilExpand(void)
{
    enemy_manage.data.hil_size += 0.005f;
    if (enemy_manage.data.hil_size > 2.0f) enemy_manage.data.hil_size = 2.0f;
}

// XBOX 0x000680c0 PC 0x00463f90
void EnemyManageHilDeflate(void)
{
    enemy_manage.data.hil_size -= 0.01f;
    if (enemy_manage.data.hil_size < 1.0f) enemy_manage.data.hil_size = 1.0f;
}

/* the part of the data that en_item.c looks after */
// XBOX 0x000680f0 PC 0x00463fc0
void *EnemyManageItemData(void) { return enemy_manage.data.item_data; }

/* the other scene whose enemies GameObjSetSceneOnlyEnemy has made beside those of this one; 0: none */
// XBOX 0x00068100 PC 0x00463fd0
void EnemyManageSetAdditionalSceneNumber(int scene) { enemy_manage.additional_scene = scene; }
// XBOX 0x00068110 PC 0x00463fe0
int EnemyManageAdditionalSceneNumber(void) { return enemy_manage.additional_scene; }

/* May this enemy appear? The Construct function of each kind asks, and if not it removes the object again or lets it wait. APPEAR: it is new;
   ALREADY: it is remembered here, and goes on from there (EnemyManageDataExtractCommon). */
// XBOX 0x00068fb0 PC 0x00464f20
EnemyManageEntryType EnemyManageEntry(sfObj *obj)
{
    int i;
    int n;
    EnemyManageDataOne *pe;
    u32 id = EnemyObjID(obj);

    if (EnemyManageFlagCheck(EnemyNowStage(), EnemyObjSerial(obj))) return ENEMY_MANAGE_ENTRY_TYPE_ERASED;
    if (!(EnemyObjAppearLevel(obj) & EnemyActionLevelNowShift())) return ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL;

    pe = enemy_manage.data.data;
    n = -1;
    for (i = 0; i < EN_MANAGE_DATA_MAX; i++, pe++) {
        if (pe->condition != ENEMY_CONDITION_NOENTRY) {
            pe->lru_point++;
            if (pe->id == id) n = i;
        }
    }

    if (n != -1) {
        pe = &enemy_manage.data.data[n];
        /* BUG (original), in the prototype too: the object is asked where the entry pe must be meant. What is read is a part of the pointer
           EnemyObjCommonWork.work, which is still 0 here, so this branch is never reached. A dead enemy too is asked about its event below, and a
           pinned ghost whether it may be here; if the answer is no, the body that should lie there is missing. */
        if (((EnemyManageDataOne *)obj)->condition == ENEMY_CONDITION_DEAD) {
            if (pe->stage == EnemyNowStage() && pe->scene == EnemyNowScene()) {
                pe->lru_point = 0;
                return ENEMY_MANAGE_ENTRY_TYPE_ALREADY;
            }
            return ENEMY_MANAGE_ENTRY_TYPE_ANOTHER_SCENE;
        } else {
            if (!EnemyManageCheckEventFlag(obj) || (EnemyIsGhost(pe->kind) && !EnemyManageMayAppearGhost(pe, pe->scene))) {
                return ENEMY_MANAGE_ENTRY_TYPE_FLAG_WAIT;
            }
            if (pe->stage == EnemyNowStage() && pe->scene == EnemyNowScene()) {
                pe->lru_point = 0;
                return ENEMY_MANAGE_ENTRY_TYPE_ALREADY;
            }
            return ENEMY_MANAGE_ENTRY_TYPE_ANOTHER_SCENE;
        }
    } else {
        return !EnemyManageCheckEventFlag(obj);     /* ENEMY_MANAGE_ENTRY_TYPE_APPEAR (0) or ..._FLAG_WAIT (1) */
    }
}

/* 1: the event flag it waits for is on, and the one that ends its time is not (IF_FLAG, IF_NOT_FLAG in the scenes' tables) */
// XBOX 0x00068120 PC 0x00463ff0
int EnemyManageCheckEventFlag(sfObj *obj)
{
    int flag = EnemyObjFlagCheckData(obj);
    if (flag && !EVENT_FLAG_CHECK(flag)) return 0;
    flag = EnemyObjFlagOffCheckData(obj);
    if (flag && EVENT_FLAG_CHECK(flag)) return 0;
    return 1;
}

/* A place for one more enemy, cleared but for stage and scene. If all are taken, the least important enemy is forgotten: the one with the lowest
   FORGET_..., and among those the one the player has not met for the longest time (lru_point). */
// XBOX 0x00068190 PC 0x00464060
EnemyManageDataOne *EnemyManageDataEntry(void)
{
    int i;
    int p;
    int n[FORGET_MAX];                      /* for each FORGET_... the enemy that would go first; -1: there is none */
    int m[FORGET_MAX];                      /* and its lru_point */
    EnemyManageDataOne *pe;
    EnemyKind kind;
    EnemyCondition cond;
    int stage;
    int scene;
    int point;

    stage = EnemyNowStage();
    scene = EnemyNowScene();
    for (i = 0; i < FORGET_MAX; i++) {
        n[i] = -1;
        m[i] = 0;
    }
    pe = enemy_manage.data.data;
    for (i = 0; i < EN_MANAGE_DATA_MAX; i++, pe++) {
        cond = pe->condition;
        kind = pe->kind;
        if (cond == ENEMY_CONDITION_NOENTRY) {
            if (n[FORGET_FREE] == -1) n[FORGET_FREE] = i;
        } else {
            p = pe->lru_point;
            pe->lru_point++;
            if (EnemyIsGhost(kind)) {
                point = FORGET_GHOST;
            } else if (pe->stage != stage) {
                if (!GameObjSetTableID_IsValid(pe->id)) point = FORGET_STAGE_MADE;
                else if (cond != ENEMY_CONDITION_DEAD) point = FORGET_STAGE_ALIVE;
                else point = FORGET_STAGE_DEAD;
            } else if (pe->scene != scene) {
                if (!GameObjSetTableID_IsValid(pe->id)) point = FORGET_SCENE_MADE;
                else if (kind == ENEMY_KIND_MM) point = FORGET_MM;
                else if (kind == ENEMY_KIND_MUSH) point = FORGET_MUSH;
                else if (kind == ENEMY_KIND_HIL) point = FORGET_HIL;
                else if (cond == ENEMY_CONDITION_DEAD) point = FORGET_SCENE_DEAD;
                else point = FORGET_SCENE_ALIVE;
            } else {
                if (!GameObjSetTableID_IsValid(pe->id)) point = FORGET_HERE_MADE;
                else if (kind == ENEMY_KIND_MM) point = FORGET_MM;
                else if (kind == ENEMY_KIND_MUSH) point = FORGET_MUSH;
                else if (kind == ENEMY_KIND_HIL) point = FORGET_HIL;
                else if (cond == ENEMY_CONDITION_DEAD) point = FORGET_HERE_DEAD;
                else point = FORGET_HERE_ALIVE;
            }
            if (p > m[point]) {
                m[point] = p;
                n[point] = i;
            }
        }
    }

    i = 0;
    while (n[i] == -1) i++;
    pe = &enemy_manage.data.data[n[i]];

    /* a dead enemy that is forgotten must not be alive again when the player comes back; a living one starts over. (The Wall Men of the spiral are
       left out, very likely because the true one must be made again after the fight: he makes the two bodies, EnemyKabeBossControlEvent.) */
    if (i == FORGET_STAGE_DEAD || i == FORGET_SCENE_DEAD || i == FORGET_HERE_DEAD) {
        if (enemy_manage.data.data[n[i]].kind != ENEMY_KIND_WALLMAN || enemy_manage.data.data[n[i]].stage != GAME_STAGE_SPIRAL) {
            EnemyManageFlagSet(pe->stage, pe->serial);
        }
    } else if (i == FORGET_HIL) {
        if (pe->condition == ENEMY_CONDITION_DEAD) EnemyManageFlagSet(pe->stage, pe->serial);
        else EnemyManageHilExpand();
    }

    sgQzero(pe, sizeof(EnemyManageDataOne));
    pe->stage = stage;
    pe->scene = scene;
    pe->lru_point = 0;
    return pe;
}

/* what is remembered of the enemy with this id; 0: nothing */
// XBOX 0x000684e0 PC 0x00464350
EnemyManageDataOne *EnemyManageDataAddress(u32 id)
{
    int i;
    EnemyManageDataOne *pe = enemy_manage.data.data;

    for (i = 0; i < EN_MANAGE_DATA_MAX; i++, pe++) {
        if (pe->condition != ENEMY_CONDITION_NOENTRY && pe->id == id) return pe;
    }
    return 0;
}

// XBOX 0x00069170 PC 0x00465170
void EnemyManageDataErase(u32 id)
{
    EnemyManageDataOne *pe;
    while ((pe = EnemyManageDataAddress(id))) EnemyManageDataEraseDirect(pe);
}

// XBOX 0x00068510 PC 0x00464380
void EnemyManageDataEraseDirect(EnemyManageDataOne *pe)
{
    if (pe) {
        sgQzero(pe, sizeof(EnemyManageDataOne));
        pe->condition = ENEMY_CONDITION_NOENTRY;
    }
}

/* The end of a stage's first half: its enemies and its blood are forgotten. A ghost stays where it is if the second half allows it there; if not, it
   waits in no scene, and a pinned one's sword goes with it. GAME_STAGE_HOME has no second half: there all ghosts wait, but for MULTI_TYPE_COMMON,
   which is forgotten too. (latter is 1 only for the rules in EnemyManageMayAppearGhost; EnemyGetFloorNumber still answers for the half the game is
   in.) */
// XBOX 0x000691c0 PC 0x004651c0
void EnemyManageStageEnemyDestroy(int stage)
{
    int i;
    EnemyManageDataOne *pe;
    EnemyManageBloodPoolData *pb;
    int scene;

    enemy_manage.stage = stage;
    enemy_manage.latter = 1;
    pe = enemy_manage.data.data;
    for (i = 0; i < EN_MANAGE_DATA_MAX; i++, pe++) {
        if (pe->condition != ENEMY_CONDITION_NOENTRY && pe->stage == stage) {
            if (EnemyIsGhost(pe->kind)) {
                scene = pe->scene;
                if (stage == GAME_STAGE_HOME) {
                    if (pe->condition == ENEMY_CONDITION_DEAD) PlayerSwordMoveScene(scene, MANAGE_SCENE_NOWHERE, EN_MOVESCENE_ALL, sg_vector_zero);
                    pe->scene = MANAGE_SCENE_NOWHERE;
                    if (pe->kind == ENEMY_KIND_MULTI && pe->type == MULTI_TYPE_COMMON) EnemyManageDataEraseDirect(pe);
                } else if (!EnemyManageMayAppearGhost(pe, scene)) {
                    if (pe->condition == ENEMY_CONDITION_DEAD) PlayerSwordMoveScene(scene, MANAGE_SCENE_NOWHERE, EN_MOVESCENE_ALL, sg_vector_zero);
                    pe->scene = MANAGE_SCENE_NOWHERE;
                }
            } else {
                if (pe->kind == ENEMY_KIND_HIL) EnemyManageHilExpand();
                EnemyManageDataEraseDirect(pe);
            }
        }
    }

    enemy_manage.stage = EnemyNowStage();
    enemy_manage.latter = StageInfoIsLatterHalf();
    pb = enemy_manage.data.bloodpool;
    for (i = 0; i < EN_MANAGE_BLOODPOOL_MAX; i++, pb++) {
        if (pb->stage == stage) sgQzero(pb, sizeof(EnemyManageBloodPoolData));
    }
}

/* forgets the ghosts of a stage, pinned ones too, and Walter; the other enemies stay */
// XBOX 0x00068530 PC 0x004643a0
void EnemyManageStageGhostDestroy(int stage)
{
    int i;
    EnemyManageDataOne *pe = enemy_manage.data.data;

    for (i = 0; i < EN_MANAGE_DATA_MAX; i++, pe++) {
        if (pe->condition != ENEMY_CONDITION_NOENTRY && pe->stage == stage) {
            if (EnemyIsGhost(pe->kind)) {
                PlayerSwordMoveScene(pe->scene, MANAGE_SCENE_NOWHERE, EN_MOVESCENE_ALL, sg_vector_zero);
                EnemyManageDataEraseDirect(pe);
            } else if (pe->kind == ENEMY_KIND_KILLER) {
                EnemyManageDataEraseDirect(pe);
            }
        }
    }
}

/* done when the next scene begins: see move_scene_exec */
// XBOX 0x000685b0 PC 0x00464420
void EnemyManageMoveScene(int old_scene, int new_scene, EnemyManageMoveSceneType type, float *move)
{
    enemy_manage.ms_old_scene = old_scene;
    enemy_manage.ms_new_scene = new_scene;
    enemy_manage.ms_type = type;
    sgVectorCopy(enemy_manage.scene_move, move);
}

/* What is remembered of every enemy; its kind adds hp and what else it needs. pe comes from EnemyManageDataEntry; an older entry of the same enemy
   goes. Places are kept as they are in the whole stage, not in the scene. */
// XBOX 0x00069320 PC 0x00465320
void EnemyManageDataPreserveCommon(sfObj *obj, EnemyManageDataOne *pe)
{
    sgVec4 pos;

    pe->condition = ENEMY_CONDITION_NOENTRY;
    if (EnemyManageDataAddress(EnemyObjID(obj))) EnemyManageDataErase(EnemyObjID(obj));
    pe->kind = EnemyObjKind(obj);
    pe->id = EnemyObjID(obj);
    pe->serial = EnemyObjSerial(obj);
    EnemyTransToGlobalPos(pos, EnemyObjCharaPos(obj));
    sgVectorCopy(pe->pos, pos);
    sgQuatCopy(pe->rot, EnemyObjCharaRot(obj));
    pe->condition = EnemyObjCondition(obj);
    pe->anime = EnemyObjAnimeNum(obj);
    pe->step = EnemyObjStep(obj);
    pe->type = EnemyObjType(obj);
    pe->mode = EnemyObjMode(obj);
    pe->leave_time = EnemyObjLeaveTime(obj);
}

/* and how it gets it back */
// XBOX 0x000685e0 PC 0x00464470
void EnemyManageDataExtractCommon(sfObj *obj, EnemyManageDataOne *pe)
{
    sgVec4 pos;

    if (pe) {
        float leave_time;
        EnemyTransToLocalPos(pos, pe->pos);
        EnemyObjSetCharaPos(obj, pos);
        EnemyObjSetCharaRot(obj, pe->rot);
        EnemyObjSetCondition(obj, pe->condition);
        EnemyObjSetStep(obj, pe->step);
        EnemyObjSetMode(obj, pe->mode);
        leave_time = pe->leave_time;
        EnemyObjSetLeaveTime(obj, leave_time);
        EnemyClResetPos(obj);
        EnemyClMovePartUpdate(obj);
    }
}

/* remembers a pool of blood in this scene, if need be in place of the one the player has not seen for the longest time */
// XBOX 0x00068660 PC 0x00464530
void EnemyManageDataSetBloodPool(float *pos, float size)
{
    int i;
    u32 point_max;
    EnemyManageBloodPoolData *pbp;
    EnemyManageBloodPoolData *tpbp;

    tpbp = 0;
    point_max = 0;
    pbp = enemy_manage.data.bloodpool;
    for (i = 0; i < EN_MANAGE_BLOODPOOL_MAX; i++, pbp++) {
        if (pbp->stage == GAME_STAGE_DUMMY) {
            if (point_max < 0x10000) {      /* a free place counts more than the highest lru_point */
                tpbp = pbp;
                point_max = 0x10000;
            }
        } else {
            pbp->lru_point++;
            if (point_max < pbp->lru_point) {
                tpbp = pbp;
                point_max = pbp->lru_point;
            }
        }
    }
    tpbp->pos[0] = pos[0];
    tpbp->pos[1] = pos[1];
    tpbp->pos[2] = pos[2];
    tpbp->size = size;
    tpbp->stage = EnemyNowStage();
    tpbp->scene = EnemyNowScene();
    tpbp->lru_point = 0;
}

/* for the saved game. The enemies that are in the scene go in too, for as long as the copy takes */
// XBOX 0x00069400 PC 0x00465410
void EnemyManageDataSave(EnemyManageData *adr)
{
    sfObj *obj;
    int n = 0;
    int tmp_save[64];

    for (obj = EnemyControlSearchObj(0); obj; obj = EnemyControlSearchObj(obj)) {
        EnemyKindDataPreserve(obj, EnemyObjKind(obj));
        tmp_save[n++] = EnemyObjID(obj);
    }
    sgQcopy(adr, &enemy_manage.data, sizeof(EnemyManageData));
    for (n--; n >= 0; n--) EnemyManageDataErase(tmp_save[n]);
}

/* forgets all enemies of a stage, whatever they are; swords that pin ghosts there go to no scene */
// XBOX 0x00068760 PC 0x004646d0
static void erase_stage_enemy(int stage)
{
    int i;
    EnemyManageDataOne *pe = enemy_manage.data.data;

    for (i = 0; i < EN_MANAGE_DATA_MAX; i++, pe++) {
        if (pe->condition != ENEMY_CONDITION_NOENTRY && pe->stage == stage) {
            if (pe->condition == ENEMY_CONDITION_DEAD && EnemyIsGhost(pe->kind)) {
                PlayerSwordMoveScene(pe->scene, MANAGE_SCENE_NOWHERE, EN_MOVESCENE_ALL, sg_vector_zero);
            }
            sgQzero(pe, sizeof(EnemyManageDataOne));
        }
    }
}

/* From a saved game. If a version of the program with other places for the enemies has saved it, those stages start over. */
// XBOX 0x000687d0 PC 0x00464740
void EnemyManageDataLoad(EnemyManageData *adr)
{
    u32 ver;
    int i;
    int latter;
    EnemyManageReplaceInfo *pri;

    sgQcopy(&enemy_manage.data, adr, sizeof(EnemyManageData));
    enemy_manage.stage = MANAGE_STAGE_LOADED;
    ver = enemy_manage.data.version;
    if (ver != MANAGE_VERSION) {
        if (ver > MANAGE_VERSION) ver = 0;      /* no such version: take it for the oldest */
        if (ver < 5) sgQzero(enemy_manage.data.destroy_flag, sizeof(enemy_manage.data.destroy_flag));
        latter = StageInfoIsLatterHalf();
        pri = replace_info;
        for (i = 0; i < 14; i++, pri++) {
            if (pri->version > ver && (pri->latter == latter || pri->latter == REPLACE_BOTH_HALVES)) erase_stage_enemy(pri->stage);
        }
        enemy_manage.data.version = MANAGE_VERSION;
    }
}

/* one frame of the enemies that are not in the scene */
// XBOX 0x00068870 PC 0x004647f0
void EnemyManageExecute(void)
{
    int i;
    EnemyManageDataOne *pe;

    if (!EnemyManageInMainStep() || EnemyIsGameOver()) return;
    enemy_manage.stay_time += EnemySecondPerFrame();
    pe = enemy_manage.data.data;
    for (i = 0; i < EN_MANAGE_DATA_MAX; i++, pe++) {
        if (pe->condition != ENEMY_CONDITION_NOENTRY) EnemyKindExecuteWaiting(pe, pe->kind);
    }
}

/* a body lies on while the player is elsewhere: for the MUSH */
// XBOX 0x000688c0 PC 0x00464840
void EnemyManageLeaveExec(EnemyManageDataOne *pe)
{
    float t;
    if (pe->condition == ENEMY_CONDITION_DEAD && EnemyCanSprout(pe->kind)) {
        t = pe->leave_time;
        pe->leave_time = EnemySecondPerFrame() + t;
    }
}

/* May the ghost pe go to that scene of this stage, or, if it is its own scene, be there? Returns 1 if it may. In general a ghost stays on its floor:
   f1 is the floor of the scene it is in, f2 that of the scene it would go to. Most stages then change f2 by rules of their own (not WATER and
   HOSPITAL, and FOREST only in the second half), by which ghost it is (kind and type) and how far the story has gone: GHOST_FLOOR_ANY lets it in,
   GHOST_FLOOR_NONE keeps it out. Only from a scene that is GHOST_FLOOR_ANY itself can it go everywhere. A pinned ghost (DEAD) goes nowhere. Not asked
   for: event flags of the ghost's own (EnemyManageCheckEventFlag). */
// XBOX 0x00068900 PC 0x00464880
int EnemyManageMayAppearGhost(EnemyManageDataOne *pe, int scene)
{
    int stage;
    int prev_scene;
    int latter;
    int f1;
    int f2;
    int type;
    EnemyKind kind;

    enemy_manage.flag_wait_check = 0;
    if (!pe || !EnemyIsGhost(kind = pe->kind)) return 0;
    stage = EnemyNowStage();
    if (pe->stage != stage) return 0;
    prev_scene = pe->scene;
    if (prev_scene != scene && pe->condition == ENEMY_CONDITION_DEAD) return 0;
    latter = enemy_manage.latter;
    type = pe->type;
    f1 = EnemyGetFloorNumber(prev_scene);   /* NOWHERE in the subway: read from behind the end of its table, but harmless (68) */
    f2 = EnemyGetFloorNumber(scene);

    switch (stage) {
    case GAME_STAGE_SUBWAY:
        if (!latter) {
            f2 = GHOST_FLOOR_NONE;
            switch (scene) {
            case SCENE_SB07_ESCALATOR_TOP:
                if (kind == ENEMY_KIND_MULTI && (type == MULTI_TYPE_COMMON || type == MULTI_TYPE_SUBWAY)) {
                    if (EVENT_FLAG_CHECK(EVENT_SB13_REACHED)) enemy_manage.flag_wait_check = 1;    /* event 86, in scene 13, is over */
                    else f2 = GHOST_FLOOR_ANY;
                }
                break;
            case 8:
            case 9:
            case SCENE_SB21_TRAIN_OPEN:
                if (EVENT_FLAG_CHECK(EVENT_SB15_BUTTON_PRESSED)) f2 = GHOST_FLOOR_ANY;                    /* event 85, in scene 15, is over */
                else enemy_manage.flag_wait_check = 1;
                break;
            case SCENE_SB11_LADDER:
            case 16:
            case 18:
                if (kind == ENEMY_KIND_PICKGIRL) f2 = GHOST_FLOOR_ANY;
                break;
            case SCENE_SB12_UNDER_LADDERS:
                if ((kind == ENEMY_KIND_MULTI && type == MULTI_TYPE_SUBWAY) || kind == ENEMY_KIND_PICKGIRL) f2 = GHOST_FLOOR_ANY;
                break;
            }
        } else {
            switch (scene) {
            case SCENE_SB03_TOILETS:        /* no ghost while the player is in the part with the leeches */
                if (EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER)[2] < 150.0f) f2 = GHOST_FLOOR_NONE;
                break;
            case SCENE_SB07_ESCALATOR_TOP:
                f2 = GHOST_FLOOR_NONE;
                break;
            case 8:
            case 9:
            case SCENE_SB11_LADDER:
            case 16:
            case 17:
            case SCENE_SB21_TRAIN_OPEN:
                if (!(kind == ENEMY_KIND_PICKGIRL && type == PICKGIRL_TYPE_CYNTHIA && f2 == 1)) f2 = GHOST_FLOOR_NONE;
                break;
            case SCENE_SB14_TRAIN:
            case SCENE_SB22_TRAIN_MOVED:
                if (kind == ENEMY_KIND_PICKGIRL && type == PICKGIRL_TYPE_CYNTHIA) {
                    f2 = GHOST_FLOOR_ANY;
                    break;
                }
            /* fall through */
            case SCENE_SB12_UNDER_LADDERS:
                if ((kind == ENEMY_KIND_MULTI && type == MULTI_TYPE_SUBWAY) || (kind == ENEMY_KIND_PICKGIRL && type == PICKGIRL_TYPE_NO_HAIR)) {
                    f2 = GHOST_FLOOR_ANY;
                } else {
                    f2 = GHOST_FLOOR_NONE;
                }
                break;
            }
        }
        break;
    case GAME_STAGE_FOREST:
        if (latter) {
            if (scene == 11 && !EVENT_FLAG_CHECK(EVENT_FR16_DEMO_OVER)) {
                f2 = GHOST_FLOOR_NONE;
            } else if (kind == ENEMY_KIND_FLAMES && type == EN_FLA_TYPE_OJI) {
                if (scene == 3 || scene == 4 || scene == 11) f2 = GHOST_FLOOR_ANY;
                else f2 = GHOST_FLOOR_NONE;
            } else if (kind == ENEMY_KIND_MULTI && (type == MULTI_TYPE_KEY || type == MULTI_TYPE_SUBWAY)) {
                if (scene == 11) f2 = GHOST_FLOOR_ANY;
                else f2 = GHOST_FLOOR_NONE;
            } else if (kind == ENEMY_KIND_MULTI && type == MULTI_TYPE_COMMON) {
                if (scene == 3 || scene == 4) f2 = GHOST_FLOOR_ANY;
                else f2 = GHOST_FLOOR_NONE;
            }
        }
        break;
    case GAME_STAGE_BUILDING:
        f2 = GHOST_FLOOR_NONE;
        if (!latter) {
            if (kind == ENEMY_KIND_MULTI) {
                if (type == MULTI_TYPE_KEY) {
                    if (scene == SCENE_BD07_PINNED_GHOST || scene == 10 || scene == 13 || scene == 16 || scene == 26) f2 = GHOST_FLOOR_ANY;
                } else if (type == MULTI_TYPE_BIG) {
                    if (scene == 13 || scene == 16 || scene == 20) f2 = GHOST_FLOOR_ANY;
                }
            }
        } else {
            switch (kind) {
            case ENEMY_KIND_MULTI:
                switch (type) {
                case MULTI_TYPE_BIG:
                    if (scene == 10 || scene == 21 || scene == 23 || scene == 28) f2 = GHOST_FLOOR_ANY;
                    break;
                case MULTI_TYPE_KEY:
                    if (scene == SCENE_BD07_PINNED_GHOST || scene == 10 || scene == 23 || scene == 28) f2 = GHOST_FLOOR_ANY;
                    break;
                }
                break;
            case ENEMY_KIND_PICKGIRL:
                if (type == PICKGIRL_TYPE_CYNTHIA) {
                    if (scene == 21 || scene == 23 || scene == 28) {
                        f2 = GHOST_FLOOR_ANY;
                    } else if (scene == 4) {
                        if (EVENT_FLAG_CHECK(EVENT_BUILDING_GHOSTS)) f2 = GHOST_FLOOR_ANY;
                        else enemy_manage.flag_wait_check = 1;
                    }
                }
                break;
            case ENEMY_KIND_FLAMES:
                if (type == EN_FLA_TYPE_FIRE) {
                    if (scene == 16 || scene == 21) f2 = GHOST_FLOOR_ANY;
                } else if (scene == 4) {
                    if (EVENT_FLAG_CHECK(EVENT_BUILDING_GHOSTS)) f2 = GHOST_FLOOR_ANY;
                    else enemy_manage.flag_wait_check = 1;
                }
                break;
            case ENEMY_KIND_SCRATCH:
                if (scene == SCENE_BD03_SCRATCH) {
                    if (!EVENT_FLAG_CHECK(EVENT_SCR_LEFT) || EVENT_FLAG_CHECK(EVENT_SCR_MAY_STAY) || pe->condition == ENEMY_CONDITION_DEAD) {
                        f2 = GHOST_FLOOR_ANY;
                    } else {
                        enemy_manage.flag_wait_check = 1;
                    }
                } else if (scene == 8 || scene == 16 || scene == 22) {
                    f2 = GHOST_FLOOR_ANY;
                }
                break;
            }
        }
        break;
    case GAME_STAGE_HOME:
        switch (kind) {
        case ENEMY_KIND_MULTI:
            if (type == MULTI_TYPE_COMMON && (scene == 11 || scene == 13 || scene == 18)) f2 = GHOST_FLOOR_ANY;
            else f2 = GHOST_FLOOR_NONE;
            break;
        case ENEMY_KIND_PICKGIRL:
            if (type == PICKGIRL_TYPE_NO_HAIR && (scene == 11 || scene == 15 || scene == 22)) f2 = GHOST_FLOOR_ANY;
            else f2 = GHOST_FLOOR_NONE;
            break;
        case ENEMY_KIND_FLAMES:
            if (type == EN_FLA_TYPE_OJI && f2 == 1) f2 = GHOST_FLOOR_ANY;
            else f2 = GHOST_FLOOR_NONE;
            break;
        default:
            f2 = GHOST_FLOOR_NONE;
        }
        break;
    case GAME_STAGE_PAST_HOME:
        f2 = GHOST_FLOOR_NONE;
        if (!EVENT_FLAG_CHECK(EVENT_CM_CORD_TAKEN)) {          /* before the demo that ends their time (event 58) */
            switch (kind) {
            case ENEMY_KIND_MULTI:
                if (type == MULTI_TYPE_COMMON && scene == 5) f2 = GHOST_FLOOR_ANY;
                break;
            case ENEMY_KIND_PICKGIRL:
                if (type == PICKGIRL_TYPE_CYNTHIA && scene == 13) f2 = GHOST_FLOOR_ANY;
                break;
            case ENEMY_KIND_FAT:
                if (scene == 8) f2 = GHOST_FLOOR_ANY;
                break;
            case ENEMY_KIND_SCRATCH:
                if (scene == 17) f2 = GHOST_FLOOR_ANY;
                break;
            }
        }
        break;
    }

    if (f1 == GHOST_FLOOR_ANY || f2 == GHOST_FLOOR_ANY || (f1 == f2 && f2 != GHOST_FLOOR_NONE)) return 1;
    else return 0;
}

/* 1: the FAT is in this scene, or can come here. Eileen starts no talk then (eileen_event.c) */
// XBOX 0x00068e20 PC 0x00464d80
int EnemyCheckAppearFat(void)
{
    EnemyManageDataOne *pe;
    EnemyCondition cond;
    int scene;
    int i;

    if (EnemyControlSearchObjKind(ENEMY_KIND_FAT, 0)) return 1;
    scene = EnemyNowScene();
    pe = enemy_manage.data.data;
    for (i = 0; i < EN_MANAGE_DATA_MAX; i++, pe++) {
        cond = pe->condition;
        if (cond != ENEMY_CONDITION_NOENTRY && pe->kind == ENEMY_KIND_FAT) {
            if (cond == ENEMY_CONDITION_DEAD) {
                if (pe->scene == scene) return 1;
            } else {
                if (EnemyManageMayAppearGhost(pe, scene)) return 1;
            }
            return 0;
        }
    }
    if (EnemyNowStage() == GAME_STAGE_WATER && scene == SCENE_MZ40_FAT) return 1;       /* there it waits for him the first time */
    return 0;
}

/* Henry wants to pin this ghost to the ground with a sword. YES: it will be done (the ghost asks with CheckFinish), LATE: it is getting up already.
   LATE is never given: PlayerSwordCheckGhostFinish picks only ghosts that are DYING. */
// XBOX 0x00068ea0 PC 0x00464e00
int EnemyGhostFinish(sfObj *obj)
{
    if (!EnemyIsGhost(EnemyObjKind(obj))) return EN_GHOST_FINISH_NO;
    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_DYING:
        enemy_manage.finished_ghost = obj;
        if (enemy_manage.released_ghost == obj) enemy_manage.released_ghost = 0;
        return EN_GHOST_FINISH_YES;
    case ENEMY_CONDITION_RISE:
        return EN_GHOST_FINISH_LATE;
    }
    return EN_GHOST_FINISH_NO;
}

/* he has pulled the sword out again. There is room for one ghost only: a second call before the first one has asked overwrites it */
// XBOX 0x00068f00 PC 0x00464e60
void EnemyGhostRemoveSword(sfObj *obj) { enemy_manage.released_ghost = obj; }

/* the ghost asks these two; a yes is given once */
// XBOX 0x00068f10 PC 0x00464e70
int EnemyGhostCheckFinish(sfObj *obj)
{
    if (enemy_manage.finished_ghost == obj) {
        enemy_manage.finished_ghost = 0;
        return 1;
    }
    return 0;
}

// XBOX 0x00068f30 PC 0x00464ea0
int EnemyGhostCheckRemoveSword(sfObj *obj)
{
    if (enemy_manage.released_ghost == obj) {
        enemy_manage.released_ghost = 0;
        return 1;
    }
    return 0;
}

int EnemyEDGhostCheckFinish(void *obj) { return EnemyGhostCheckFinish(obj); }

/* for a ghost that has got up again: what was asked for while it lay no longer counts */
// XBOX 0x00068f50 PC 0x00464ec0
void EnemyGhostIgnoreFinishAndRemove(sfObj *obj)
{
    if (enemy_manage.finished_ghost == obj) enemy_manage.finished_ghost = 0;
    if (enemy_manage.released_ghost == obj) enemy_manage.released_ghost = 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
