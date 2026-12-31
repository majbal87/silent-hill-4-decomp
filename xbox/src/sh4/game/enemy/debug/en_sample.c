/* sh4/game/enemy/debug/en_sample.c: a sample enemy of the developers (ENEMY_KIND_SAMPLE): it only comes after the player until it is 7.5 meters
   away. The rest of what is here was for trying out the search for ways and the functions that keep a sphere out of walls. */
#include "player.h"
#include "enemy.h"

typedef enum { EN_SAMPLE_STEP_INIT, EN_SAMPLE_STEP_CHASE } EnemySampleStep;
typedef struct {                                        /* EnemyObjCommonWork.work */
    EnemySearchData *search;                            /* 0 */
} EnemySampleWork;

/* use_new_collision */
#define COLLISION_OWN                0                  /* the enemies' own way (en_collision.c) */
#define COLLISION_SLIP_OFF           1                  /* these are the functions of sf_collision.h with such names */
#define COLLISION_SLIP_OFF2          2
#define COLLISION_SLIP_OFF3          3
#define COLLISION_STOP_FROM_LAST     4
#define COLLISION_SLIP_OFF_FROM_LAST 5

static void EnemySampleControl(sfObj *obj);
static void EnemySampleControlChase(sfObj *obj);
static void EnemySampleControlDead(sfObj *obj);
static void EnemySampleHitCheck(sfObj *obj);

static int use_new_collision;                           /* 0xbe781c: which COLLISION_... to try; nothing sets it: COLLISION_OWN */

// XBOX 0x00079da0 PC 0x00476590
void EnemySampleConstruct(sfObj *obj)
{
    EnemySampleWork *ew;
    EnemyManageEntryType etype;

    EnemyObjConstruct(obj, ENEMY_KIND_SAMPLE);
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    EnemyObjCharaConstruct(obj, 0, 0);
    ew = EnemyObjWorkAllocate(obj, sizeof(EnemySampleWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_SAMPLE, 0), EnemyParameterEndurance(ENEMY_KIND_SAMPLE, 0));
    EnemyObjSetCenterHeight(obj, 0.0f);
    EnemyObjSetFloatHeight(obj, 100.0f);
    ew->search = EnemySearchDataAllocate(ENEMY_PATH_DETAIL);
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_MIDDLE, EN_CL_TYPE_NORMAL, 100.0f);
    EnemyControlEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) EnemySampleDataExtract(obj);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
}

// XBOX 0x00079ec0 PC 0x004766b0
void EnemySampleHandle(sfObj *obj)
{
    EnemyCondition cond;

    EnemyObjCommonHandle(obj);
    cond = EnemyObjCondition(obj);
    if (cond == ENEMY_CONDITION_DEAD) {
        EnemySampleControlDead(obj);
    } else {
        EnemySampleControl(obj);
        EnemySampleHitCheck(obj);
    }
    EnemySystemPutAway();
}

// XBOX 0x00079b10 PC 0x00476270
void EnemySampleDraw(sfObj *obj)
{
    if (EnemyCheckConditionForDraw(obj)) EnemyObjCharaDraw(obj);
    else EnemyObjCharaErase(obj);
}

// XBOX 0x00079e70 PC 0x00476660
void EnemySampleDestruct(sfObj *obj)
{
    EnemySampleWork *ew;

    EnemySystemPrepare();
    ew = EnemyObjWork(obj);
    EnemySearchDataDestruct(ew->search);
    EnemyClDestruct(obj);
    EnemyControlLeave(obj);
    EnemySampleDataPreserve(obj);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

/* at 0x79b40, between this file's functions. EnemyKillerLastDataPreserve has the same text, and the linker kept only this one */
void EnemySampleDataPreserve(sfObj *obj)
{
    EnemyManageDataOne *pe;
    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
    pe->hp = EnemyBattleHP(obj);
}

// XBOX 0x000af970 PC 0x004762a0
void EnemySampleDataExtract(sfObj *obj)
{
    EnemyManageDataOne *pe;
    float hp;                                           /* not in the prototype's listing */

    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    hp = pe->hp;
    EnemyBattleResetHP(obj, hp);
    EnemyManageDataEraseDirect(pe);
    EnemyObjSetStep(obj, EN_SAMPLE_STEP_INIT);
}

static void EnemySampleControl(sfObj *obj)
{
    switch (EnemyObjStep(obj)) {
    case EN_SAMPLE_STEP_INIT:
        EnemyObjSetStep(obj, EN_SAMPLE_STEP_CHASE);
    /* fall through */
    case EN_SAMPLE_STEP_CHASE:
        EnemySampleControlChase(obj);
        break;
    }
}

// XBOX 0x00079b70 PC 0x004762e0
static void EnemySampleControlChase(sfObj *obj)
{
    sgVec4 tpos;
    sgVec4 pos;
    sgVec4 vec;
    sgVec4 vec2;
    sgVec4 rot;
    EnemySampleWork *ew;
    EnemySearchPoint *esp;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    esp = EnemySearchPointTmpAllocate();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemySearchPathReset(ew->search);
        EnemyObjNextSubStep(obj);
        break;
    }
    EnemyObjGetCharaPos(obj, pos);
    sgVectorCopy(tpos, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER));
    tpos[1] = EnemyGetPlayerFloorHeight(ENEMY_PLAYER_TYPE_PLAYER) - 100.0f;
    if (EnemySearchPath(ew->search, esp, pos, tpos)) EnemySearchPointGetPos(esp, tpos);
    sgVector3Sub(vec, tpos, pos);
    sgVector3Normalize(vec, vec);
    if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) > 1500.0f) {
        sgVector3Scale(vec2, vec, dt * EnemyParameterMoveSpeed(ENEMY_KIND_SAMPLE, 0));
        EnemyClAddMove(obj, vec2);
    }
    EnemyCalcRotFrontVector(rot, vec);
    EnemyObjSetCharaRot(obj, rot);
}

static void EnemySampleControlDead(sfObj *obj) {}

// XBOX 0x00079ca0 PC 0x00476450
static void EnemySampleHitCheck(sfObj *obj)
{
    float *pos;
    sgVec4 move;
    sgSphere sphere;

    EnemyClStickFloor(obj);
    if (use_new_collision != COLLISION_OWN) {
        pos = EnemyObjCharaCenterPos(obj);
        EnemyClGetMove(obj, move);
        sgVector3Add(sphere.center, pos, move);
        sphere.radius = EnemyClMovePartSize(obj);
        switch (use_new_collision) {
        case COLLISION_SLIP_OFF:
            sfMaphitSphereSlipOff(&sphere);
            break;
        case COLLISION_SLIP_OFF2:
            sfMaphitSphereSlipOff2(&sphere);
            break;
        case COLLISION_SLIP_OFF3:
            sfMaphitSphereSlipOff3(&sphere);
            break;
        case COLLISION_STOP_FROM_LAST:
            sfMaphitSphereStopFromLastPosition(&sphere, pos);
            break;
        case COLLISION_SLIP_OFF_FROM_LAST:
            sfMaphitSphereSlipOffFromLastPosition(&sphere, pos);
            break;
        }
        sgVector3Sub(move, sphere.center, pos);
        EnemyClAddMove(obj, move);
        EnemyClSetType(obj, EN_CL_TYPE_THROUGH_ALL);
    } else {
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL);
    }
    EnemyClExecMoveCenter(obj);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
