/* sh4/game/enemy/mush/en_mush.c: MUSH, the mushroom. It grows, opens and stands; whoever touches it bursts it and is hurt. Later another one
   grows in its place. EnemyObjFirstStatus gives the ones that belong to the story: EVENT_1 is seen through a peephole and stands there until
   ENEMY_EVENT_PEEP_END happens (EnemyMushControlEvent), EVENT_2 waits for the flag EVENT_MUSH_GROW (EnemyMushControlEventWait). */
// TIE: EnemyMushControlDead (9 bytes change with the number of names in front of it; docs/xbox/open-functions.md, "Ties")
#include "en_mush.h"
#include "game_effect.h"
#include "player.h"

/* sounds */
#define SE_MUSH_BURST 0xeb2e
#define SE_MUSH_LOOP  0xef17

/* sub steps, after ENEMY_SUB_STEP_BEGIN: of GROW and STAND, */
#define GROW_GOES_ON  1
#define STAND_GOES_ON 1
/* DEAD, */
#define DEAD_SINK     1                                 /* spurts and sinks to the ground */
#define DEAD_FADE     2
#define DEAD_GONE     3                                 /* for 1 to 4 minutes; then WAIT */
/* WAIT and EVENT_WAIT */
#define WAIT_TIME     1
#define EVENT_WAIT_FLAG 1                               /* until EVENT_MUSH_GROW is on, and then up to 3 seconds more */

static const int mush_skeleton[7] = { 0, 1, 2, 3, 4, 5, 6 };        /* the bones of the points in EnemyMushWork.pos; only the first four are moved */
/* ORDER: nothing uses it, but it stands here in the game's data */
sgVec4 bone_control_pos = { 0.0f, -30.0f, 0.0f, 0.0f };
static const EnemySoundTypeControlData mush_sound = { EN_SOUND_TYPE_MUSH, 0.5f, 0.5f, { SE_MUSH_LOOP } };

static void EnemyMushSkeletonInit(sfObj *obj);
static void EnemyMushControl(sfObj *obj);
static void EnemyMushControlInit(sfObj *obj);
static void check_hit(sfObj *obj);
static void EnemyMushControlGrow(sfObj *obj);
static void EnemyMushControlStand(sfObj *obj);
static void EnemyMushControlDead(sfObj *obj);
static void EnemyMushControlWait(sfObj *obj);
static void EnemyMushControlEvent(sfObj *obj);
static void EnemyMushControlEventWait(sfObj *obj);
static void EnemyMushSkeletonControl(sfObj *obj);
static void EnemyMushSetHitPart(sfObj *obj);
static void EnemyMushHitCheck(sfObj *obj);

static void (*mush_jump_table[7])(sfObj *) = {      /* in the order of EnemyMushStep */
    EnemyMushControlInit, EnemyMushControlGrow, EnemyMushControlStand, EnemyMushControlDead, EnemyMushControlWait, EnemyMushControlEvent,
    EnemyMushControlEventWait
};

static int event_flag_check(void)
{
    return EVENT_FLAG_CHECK(EVENT_MUSH_GROW) != 0;
}

// XBOX 0x000b1760 PC 0x004acef0
void EnemyMushConstruct(sfObj *obj)
{
    EnemyMushWork *ew;
    EnemyManageEntryType etype;

    EnemyObjConstruct(obj, ENEMY_KIND_MUSH);
    etype = EnemyManageEntry(obj);
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) != ENEMY_STATUS_EVENT_1 &&
        (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL)) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    EnemyObjCharaConstruct(obj, 0, 0);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyMushWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_MUSH, 0), EnemyParameterEndurance(ENEMY_KIND_MUSH, 0));
    EnemyObjSetCenterHeight(obj, METER(0.3f));
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_LIGHT, EN_CL_TYPE_NOMOVE, 50.0f);
    if (!EnemyAnimeConstruct(obj, EN_MUSH_ANM_CLOSED)) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
        EnemyObjCommitSuicide(obj);
        return;
    }
    ew->clip_part_num = EnemyClPartAdd(obj);
    if (ew->clip_part_num < 0) ew->clip_part_num = 0;
    ew->sound_control = EnemySoundTypeControlConstruct(obj, (EnemySoundTypeControlData *)&mush_sound);
    EnemyControlEntry(obj);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) {
        EnemyMushDataExtract(obj);
    } else if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_2 && !event_flag_check()) {
        EnemyObjSetStep(obj, EN_MUSH_STEP_EVENT_WAIT);
    }
}

// XBOX 0x000b08d0 PC 0x004abfd0
static void EnemyMushSkeletonInit(sfObj *obj)
{
    EnemyMushWork *ew;
    sgVec4 pos;
    int i;
    float d;

    ew = EnemyObjWork(obj);
    EnemyObjGetCharaPos(obj, pos);
    d = ew->growth * ew->growth_scale * (1.0f / 6.0f);
    for (i = 0; i < EN_MUSH_POINT_NUM; i++) {
        pos[1] -= d;
        sgVectorCopy(ew->pos[i], pos);
    }
    ew->swing_h = 0.0f;
    ew->swing_h_add = 0.0f;
    ew->swing_v = 0.0f;
    ew->swing_v_add = 0.0f;
    ew->swing_r = 0.0f;
    ew->swing_r_add = 0.0f;
    ew->swing_rot = 0.0f;
}

// XBOX 0x000b18a0 PC 0x004ad030
void EnemyMushHandle(sfObj *obj)
{
    EnemyMushWork *ew;

    EnemyObjCommonHandle(obj);
    EnemyMushControl(obj);
    if (EnemyObjMode(obj) < EN_MUSH_MODE_OPEN) EnemyAnimeProcess(obj);
    EnemyMushSkeletonControl(obj);
    EnemyMushSetHitPart(obj);
    EnemyMushHitCheck(obj);
    EnemySystemPutAway();
    ew = EnemyObjWork(obj);
    if (EnemyCheckConditionForDraw(obj)) {
        sfCharacterSetDrawOff(EnemyObjChara(obj), EnemyClCheckHitCamera(obj, ew->clip_part_num));
        EnemyObjCharaDrawTransparency(obj, ew->transparency);
    } else {
        EnemyObjCharaErase(obj);
    }
}

void EnemyMushDraw(sfObj *obj)
{
}

// XBOX 0x000b1940 PC 0x004ad0d0
void EnemyMushDestruct(sfObj *obj)
{
    EnemyMushWork *ew;

    EnemySystemPrepare();
    ew = EnemyObjWork(obj);
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) != ENEMY_STATUS_EVENT_1 && EnemyObjStep(obj) != EN_MUSH_STEP_EVENT_WAIT) {
        EnemyMushDataPreserve(obj);
    }
    EnemyBattleAttackEndAll(obj);
    EnemySoundTypeRemoveAll(obj);
    EnemySoundTypeControlDestruct(ew->sound_control);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

// XBOX 0x000b0980 PC 0x004ac110
void EnemyMushDataPreserve(sfObj *obj)
{
    EnemyMushWork *ew;
    EnemyManageDataOne *pe;
    sfWork iu;

    if (EnemyObjCondition(obj) == ENEMY_CONDITION_ERASE) return;
    ew = EnemyObjWork(obj);
    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
    pe->hp = EnemyBattleHP(obj);
    iu.f = ew->growth;
    pe->work[0] = iu;
    iu.f = ew->max_growth;
    pe->work[1] = iu;
    iu.f = ew->growth_speed;
    pe->work[2] = iu;
}

// XBOX 0x000b0a00 PC 0x004ac180
void EnemyMushDataExtract(sfObj *obj)
{
    EnemyMushWork *ew;
    EnemyManageDataOne *pe;
    float hp;

    ew = EnemyObjWork(obj);
    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    hp = pe->hp;
    EnemyBattleResetHP(obj, hp);
    ew->growth = pe->work[0].f;
    ew->max_growth = pe->work[1].f;
    ew->growth_speed = pe->work[2].f;
    ew->reset_flag = MUSH_GROWTH_SET;
    EnemyManageDataEraseDirect(pe);
    EnemyObjSetStep(obj, EN_MUSH_STEP_INIT);
}

static void EnemyMushControl(sfObj *obj)
{
    int step = EnemyObjStep(obj);
    mush_jump_table[step](obj);
}

/* chance decides how high it gets, how fast, and how much of that it has grown already */
// XBOX 0x000b0a60 PC 0x004ac1f0
static void EnemyMushControlInit(sfObj *obj)
{
    EnemyMushWork *ew = EnemyObjWork(obj);

    switch (EnemyObjType(obj)) {
    default:
        if (ew->reset_flag == MUSH_GROWTH_NEW) {
            ew->growth_speed = (sgMathRandF() + 1.0f) * 5.0f;
            ew->max_growth = sgMathRandF() * 80.0f + 60.0f;
            ew->growth = sgMathRandF() * ew->max_growth * 0.8f;
            ew->reset_flag = MUSH_GROWTH_SET;
        } else if (ew->reset_flag == MUSH_GROWTH_AGAIN) {
            ew->growth_speed = (sgMathRandF() + 1.0f) * 5.0f;
            ew->max_growth = sgMathRandF() * 80.0f + 60.0f;
            ew->growth = 0.0f;
            ew->reset_flag = MUSH_GROWTH_SET;
        }
        ew->growth_scale = 6.0f;
        break;
    case MUSH_TYPE_SMALL:
        ew->growth_speed = (sgMathRandF() + 1.0f) * 5.0f;
        ew->max_growth = sgMathRandF() * 100.0f + 30.0f;
        ew->growth = (sgMathRandF() * 0.1f + 0.9f) * ew->max_growth;
        ew->growth_scale = 3.0f;
        EnemyObjSetMode(obj, EN_MUSH_MODE_OPENING);
        EnemyObjSetCharaScale(obj, sgMathRandF() * 0.2f + 0.6f);
        break;
    }
    if (gamew.stage == GAME_STAGE_HOSPITAL && gamew.scene == 11 && ew->growth < 80.0f) ew->growth = 80.0f;      /* not in the prototype */
    ew->wither = 1.0f;
    ew->transparency = 0.0f;
    switch (EnemyObjMode(obj)) {
    default:
        EnemyAnimeSetForce(obj, EN_MUSH_ANM_CLOSED);
        EnemyAnimeSetFrame(obj, -1);
        EnemyObjSetMode(obj, EN_MUSH_MODE_CLOSED);
        break;
    case EN_MUSH_MODE_OPENING: case EN_MUSH_MODE_OPEN:
        EnemyAnimeSetForce(obj, EN_MUSH_ANM_CLOSED);
        EnemyAnimeSetFrame(obj, -1);
        EnemyAnimeSetForce(obj, EN_MUSH_ANM_OPEN);
        EnemyAnimeSetFrame(obj, -1);
        break;
    }
    EnemyAnimeUpdate(obj);
    EnemyMushSkeletonInit(obj);
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_1) {
        ew->growth = ew->max_growth;
        EnemyObjSetStep(obj, EN_MUSH_STEP_EVENT);
    } else if (EnemyObjCondition(obj) != ENEMY_CONDITION_DEAD && (EnemyObjFirstStatus(obj) & ENEMY_PLACE_MASK) != ENEMY_PLACE_WAIT) {
        if (EnemyObjMode(obj) == EN_MUSH_MODE_CLOSED) EnemyObjSetStep(obj, EN_MUSH_STEP_GROW);
        else EnemyObjSetStep(obj, EN_MUSH_STEP_STAND);
    } else {                                            /* it had burst (DEAD), or EnemyMushSprout lets it wait first (ENEMY_PLACE_WAIT) */
        ew->growth = 0.0f;
        ew->wither = 0.0f;
        EnemyObjSetStep(obj, EN_MUSH_STEP_WAIT);
    }
    ew->swing_v = -ew->growth * ew->growth_scale;
    EnemySetLightingOffByFloor(obj);
}

/* one touch or one hit and it bursts */
// XBOX 0x000b0cb0 PC 0x004ac420
static void check_hit(sfObj *obj)
{
    BattleAttackKind bak;

    switch (EnemyBattleAttackResult(obj, 0)) {
    case GB_HIT_RES_PLAYER_HIT:
        bak = BAK_PLAYER_FINISH;
        break;
    case GB_HIT_RES_EILEEN_HIT:
        bak = BAK_PLAYER_EIL_HANDBAG_FINISH;
        break;
    default:
        bak = BAK_NOTHING;
        break;
    }
    if (bak != BAK_NOTHING) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
        EnemyBattleSetLastHitKind(obj, bak);
        EnemyObjSetStep(obj, EN_MUSH_STEP_DEAD);
    } else {
        EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_MUSH_STEP_DEAD);
    }
}

// XBOX 0x000b0d00 PC 0x004ac470
static void EnemyMushControlGrow(sfObj *obj)
{
    EnemyMushWork *ew;
    float growth;

    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemySoundTypeEntry(obj, EN_SOUND_TYPE_MUSH);
        EnemyObjSetSubStep(obj, GROW_GOES_ON);
    }
    ew = EnemyObjWork(obj);
    growth = ew->growth + ew->growth_speed * EnemySecondPerFrame();
    if (EnemyObjMode(obj) == EN_MUSH_MODE_CLOSED) {
        if (growth > (sgMathRandF() * 0.3f + 0.7f) * ew->max_growth) {          /* opens */
            EnemyObjSetMode(obj, EN_MUSH_MODE_OPENING);
            EnemyAnimeSetForce(obj, EN_MUSH_ANM_OPEN);
        }
    } else if (EnemyAnimeIsEnd(obj)) {
        EnemyObjSetStep(obj, EN_MUSH_STEP_STAND);
    }
    ew->growth = sgMathMinF(growth, ew->max_growth);
    check_hit(obj);
}

// XBOX 0x000b0de0 PC 0x004ac530
static void EnemyMushControlStand(sfObj *obj)
{
    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemySoundTypeEntry(obj, EN_SOUND_TYPE_MUSH);
        EnemyObjSetMode(obj, EN_MUSH_MODE_OPEN);
        EnemyObjSetSubStep(obj, STAND_GOES_ON);
    }
    check_hit(obj);
}

/* spurts, sinks to the ground, fades, and is gone for a while */
// XBOX 0x000b0e20 PC 0x004ac570
static void EnemyMushControlDead(sfObj *obj)
{
    EnemyMushWork *ew;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
        EnemySoundTypeRemove(obj, EN_SOUND_TYPE_MUSH);
        EnemySoundCallT(obj, SE_MUSH_BURST);
        EnemyBattleKilledCountUpByLastHitKind(obj);
        ew->timer = 0.0f;
        EnemyObjNextSubStep(obj);
        /* fall through */
    case DEAD_SINK:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            sgVec4 vec;
            sgVector3Scale(vec, sg_vector_unit_y, ew->growth * ew->growth_scale * 0.01f);
            HitBloodSplash_SetSplash(ew->pos[4], (float *)en_vector_unit_y_minus, vec, ew->growth_scale * 75.0f);
            ew->timer = 0.1f;
        }
        ew->wither -= dt * 4.0f;
        if (ew->wither <= 0.0f) {
            ew->wither = 0.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case DEAD_FADE:
        ew->transparency += dt * 2.0f;
        if (ew->transparency >= 1.0f) {
            ew->transparency = 1.0f;
            ew->timer = sgMathRandF() * 180.0f + 60.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case DEAD_GONE:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) EnemyObjSetStep(obj, EN_MUSH_STEP_WAIT);
        break;
    }
}

/* nothing to see; after 10 to 190 seconds it grows again */
// XBOX 0x000b0fe0 PC 0x004ac720
static void EnemyMushControlWait(sfObj *obj)
{
    EnemyMushWork *ew;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        ew->transparency = 1.0f;
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
        EnemyObjSetMode(obj, EN_MUSH_MODE_CLOSED);
        EnemyAnimeSetForce(obj, EN_MUSH_ANM_CLOSED);
        EnemyAnimeSetFrame(obj, -1);
        ew->timer = sgMathRandF() * 180.0f + 10.0f;
        EnemyObjNextSubStep(obj);
        break;
    case WAIT_TIME:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
            EnemyBattleAddHP(obj, EnemyBattleMaxHP(obj));
            ew->reset_flag = MUSH_GROWTH_AGAIN;
            EnemyObjSetStep(obj, EN_MUSH_STEP_INIT);
        }
        break;
    }
}

// XBOX 0x000b10c0 PC 0x004ac7f0
static void EnemyMushControlEvent(sfObj *obj)
{
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_EVENT);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemySoundTypeEntry(obj, EN_SOUND_TYPE_MUSH);
        EnemyAnimeSetForce(obj, EN_MUSH_ANM_OPEN);
        EnemyAnimeSetFrame(obj, -1);
        EnemyObjNextSubStep(obj);
        break;
    }
    if (EnemyCheckEventHappen(ENEMY_EVENT_PEEP_END)) EnemyObjCommitSuicide(obj);
}

// XBOX 0x000b1120 PC 0x004ac850
static void EnemyMushControlEventWait(sfObj *obj)
{
    EnemyMushWork *ew;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        ew->transparency = 1.0f;
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
        EnemyObjSetMode(obj, EN_MUSH_MODE_CLOSED);
        EnemyAnimeSetForce(obj, EN_MUSH_ANM_CLOSED);
        EnemyAnimeSetFrame(obj, -1);
        ew->timer = sgMathRandF() * 3.0f;
        EnemyObjNextSubStep(obj);
        break;
    case EVENT_WAIT_FLAG:
        if (event_flag_check() && (ew->timer -= dt) <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
            EnemyBattleAddHP(obj, EnemyBattleMaxHP(obj));
            ew->reset_flag = MUSH_GROWTH_AGAIN;
            EnemyObjSetStep(obj, EN_MUSH_STEP_INIT);
        }
        break;
    }
}

/* it sways: the top circles slowly (swing_...), the points below follow it */
// XBOX 0x000b1200 PC 0x004ac930
static void EnemyMushSkeletonControl(sfObj *obj)
{
    EnemyMushWork *ew;
    sgVec4 rpos;
    sgVec4 pos;
    sgVec4 vec;
    sgVec4 vec2;
    float *crot;
    sgVec4 rot;
    sgVec4 rrot;
    sgBone *bone;
    int i;
    int nd;                                             /* 1: not dead */
    float tall;
    EnemyClHitResult *cres;

    ew = EnemyObjWork(obj);
    EnemyObjGetCharaPos(obj, rpos);
    crot = EnemyObjCharaRot(obj);
    sgQuatConjugate(rrot, crot);
    tall = ew->growth * ew->growth_scale;
    EnemyObjSetTargetHeight(obj, tall * 0.7f);
    nd = EnemyObjCondition(obj) != ENEMY_CONDITION_DEAD;
    if (ew->wither == 0.0f) {
        tall = 0.0f;
    } else if (nd) {
        sgMathNoise1f(&ew->swing_h, &ew->swing_h_add, 0.0f, tall * 0.01f, tall * 0.005f, 0.05f, 0.98f);
        sgMathNoise1f(&ew->swing_r, &ew->swing_r_add, 0.0f, RAD(0.5f), RAD(0.01f), 0.1f, 0.9f);
    }
    /* while Henry is farther away than 2 m it hardly sways */
    if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) > 400.0f && EnemyObjCondition(obj) != ENEMY_CONDITION_EVENT) ew->swing_h *= 0.95f;
    sgMathNoise1f(&ew->swing_v, &ew->swing_v_add, -tall, tall * 0.005f, tall * 0.001f, 0.05f, 0.98f);
    ew->swing_rot = EnemyAddAngle(ew->swing_rot, ew->swing_r);
    if (EnemyCheckCharaClip(obj)) return;
    sgVu0SinCos(vec, ew->swing_rot);
    tall = ew->swing_v * ew->wither;
    cres = EnemyClHitResultTmpNew();                    /* it does not lean into a wall */
    sgVector3Scale(vec2, vec, ew->swing_h + 40.0f);
    sgVectorCopy(pos, rpos);
    pos[1] += tall;
    sgVector3Add(vec2, pos, vec2);
    if (EnemyClCheckHitOnlyWall(cres, pos, vec2)) {
        ew->swing_h = EnemyClHitResultGetDistance(cres) - 40.0f;
        ew->swing_h_add = 0.0f;
    }
    EnemyClHitResultTmpDelete(cres);
    sgVector3Scale(vec, vec, ew->swing_h * ew->wither);
    vec[1] = tall;
    sgVector3Add(ew->pos[5], rpos, vec);
    for (i = 4; i >= 0; i--) {
        sgVector3Lerp(pos, rpos, ew->pos[i + 1], itof(i) / itof(i + 1));
        sgVector3Lerp(ew->pos[i], ew->pos[i], pos, 0.2f);
        if (i < 4) {
            bone = EnemyObjGetTargetCharaBone(obj, mush_skeleton[i]);
            sgBoneSetAbsTrans(bone, ew->pos[i]);
            if (nd) {
                sgVector3Sub(vec, ew->pos[i + 1], ew->pos[i]);
                sgQuatMulVector(vec, rrot, vec);
                if (vec[1] > -1.0f) vec[1] = -1.0f;
                EnemyCalcRotUpperVector(rot, vec);
                sgQuatMul(rot, crot, rot);
                sgBoneSetAbsRot(bone, rot);
            }
        }
    }
}

// XBOX 0x000b15e0 PC 0x004acd50
static void EnemyMushSetHitPart(sfObj *obj)
{
    EnemyMushWork *ew;
    sgOBB obb;
    sgAABB aabb;
    sfCldPart *pp;

    if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD || EnemyObjCondition(obj) == ENEMY_CONDITION_EVENT) {
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyBattleAttackEnd(obj, 0);
        return;
    }
    ew = EnemyObjWork(obj);
    sgVectorClear(aabb.bmin);
    sgVectorClear(aabb.bmax);
    aabb.bmin[1] = -ew->growth * ew->growth_scale;
    aabb.bmin[0] = aabb.bmin[2] = -24.0f;
    aabb.bmax[0] = aabb.bmax[2] = 24.0f;
    sgOBBFromAABB(&obb, &aabb);
    EnemyClPartSetObbFollowBone(obj, 0, -1, &obb, EN_CL_TTYPE_ENEMY_TARGET);
    if (ew->clip_part_num) {
        obb.half_w[0] *= 2.0f;
        obb.half_w[2] *= 2.0f;
        EnemyClPartSetObbFollowBone(obj, ew->clip_part_num, -1, &obb, EN_CL_TTYPE_THROUGH);
    }
    if (EnemyBattleAttackStart(obj, 0, BAK_MUSH_DEATH, EnemyParameterAttackPoint(ENEMY_KIND_MUSH, 0, 1), -1.0f, SF_CLD_TYPE_OBB,
                               EN_ATTACK_DIR_MOVE)) {
        pp = EnemyBattleAttackGetCld(obj, 0);
        if (pp) {
            pp->local_hit.obb = obb;
            pp->parent = EnemyObjGetCharaRoot(obj);
        }
        EnemyBattleAttackUpdate(obj, 0);
    }
}

static void EnemyMushHitCheck(sfObj *obj)
{
    EnemyClExecMove(obj);
}

/* Makes a new one within 30 cm or so of pos, where a dead enemy lies; it could have begun to grow `time` seconds ago. Returns 0 if it could not be
   made. */
// XBOX 0x000b19b0 PC 0x004ad140
sfObj *EnemyMushSprout(float *pos, float time)
{
    sfObj *obj;
    sgVec4 tpos;
    EnemyMeasureResult mres;
    u32 id;
    u32 s;
    int n;

    for (n = 0; n < 10; n++) {
        sgVectorCopy(tpos, pos);
        tpos[1] -= 100.0f;
        tpos[0] += sgMathRandFs() * 60.0f;
        tpos[2] += sgMathRandFs() * 60.0f;
        if (EnemyMeasureFloor(&mres, tpos) && EnemyMapPolygonIsExistence(mres.poly)) {
            sgVectorCopy(tpos, mres.pos);
            break;
        }
    }
    if (n >= 10) sgVectorCopy(tpos, pos);
    id = EnemyManageGetNewID();
    s = 0;
    if (sgMathRandF() * 600.0f > time) s |= ENEMY_PLACE_WAIT;  /* the shorter that is ago, the likelier it has to wait first (EnemyMushControlInit) */
    obj = EnemyMakeNewObj(id, 0, tpos, sgMathRandFs() * RAD(180.0f), s, EnemyMushHandle, EnemyMushConstruct, EnemyMushDestruct, EnemyMushDraw);
    if (!obj || !EnemyObjIsExistence(obj)) return 0;
    return obj;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
