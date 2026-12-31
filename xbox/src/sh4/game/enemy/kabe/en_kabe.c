/* sh4/game/enemy/kabe/en_kabe.c: a Wall Man.

   He stays in his wall (HIDDEN while the player is far, then WAIT), puts out his head (LOOK), strikes out of the wall (ATTACK_W), or comes out
   (APPEAR), waits there until somebody is within reach (STAY), strikes (ATTACK_A) and goes back in (DISAPPEAR). When his endurance is used up he
   hangs limp for some seconds (DAMAGE, DOWN). EnemyKabeDrawWall draws the piece of wall that covers the hole.
   Two of them, in scene 10 of the past home, have no wall (KABE_PARAM_ABOVE; the steps with a 2). They hang 8 meters higher until Henry is near,
   and then come down.

   EnemyKabeHandle is called in every frame and runs one step from kabe_jump_table (EnemyKabeStep in en_kabe.h).
   A first status of ENEMY_STATUS_BOSS makes him one of en_kabe_boss.c: the six functions that the game calls (Construct, Handle, Draw, Destruct,
   DataPreserve, DataExtract) hand over to it. */
#include "en_kabe.h"
#include "en_texture.h"

/* the last four bits of the first status: an EnemyFirstStatus */
#define FIRST_STATUS(obj) (EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK)
#define FLOAT_BIG 1.7014118e38f             /* greater than any distance */

#define NEAR_DIST    METER(12.0f)           /* nearer than this he is there, farther than FAR_DIST he hides */
#define FAR_DIST     METER(15.0f)
#define ATTACK_DIST  METER(3.5f)            /* his reach */
#define CLOSE_DIST   METER(1.8f)            /* so near that he comes out */
#define ABOVE_HEIGHT METER(8.0f)            /* so much higher those from above hang */

/* sub steps (EnemyObjSubStep), named after their step. EnemyObjNextSubStep goes to the next number */
#define WAIT_CHOOSE       1
#define WAIT_NOT_HERE     2
#define LOOK_ROUND        1
#define LOOK_THEN_WAIT    2                 /* these three: his head goes in, and then the step WAIT, APPEAR or HIDDEN follows */
#define LOOK_THEN_APPEAR  3
#define LOOK_THEN_HIDE    4
#define ATTACK_STRIKE     1                 /* of ATTACK_W and ATTACK_A: until he has hit somebody */
#define ATTACK_HAS_HIT    2
#define APPEAR_COME_OUT   1
#define STAY_WAIT         1
#define DISAPPEAR_GO_IN   1
#define DAMAGE_STAND      1                 /* these three: the KABE_HIT_... plus 1 */
#define DAMAGE_LIMP       2
#define DAMAGE_CHAINSAW   3
#define DOWN_HANG         1
#define DOWN_RECOVER      2
#define DOWN_KILLED       3
#define DEAD_FADE         1
#define EVENT_PLAY        1
#define WAIT2_HANG        1
#define APPEAR2_COME_DOWN 1
#define APPEAR2_BOUNCE    2
#define DISAPPEAR2_GO_UP  1
#define DEAD2_GO_UP       1

static void EnemyKabeAnimeSet(sfObj *obj, int anime);
static void EnemyKabeControl(sfObj *obj);
static void EnemyKabeControlInit(sfObj *obj);
static void EnemyKabeControlHidden(sfObj *obj);
static void EnemyKabeControlWait(sfObj *obj);
static void EnemyKabeControlLook(sfObj *obj);
static void EnemyKabeControlAttackW(sfObj *obj);
static void EnemyKabeControlAppear(sfObj *obj);
static void EnemyKabeControlStay(sfObj *obj);
static void EnemyKabeControlDisappear(sfObj *obj);
static void EnemyKabeControlAttackA(sfObj *obj);
static void EnemyKabeControlDamage(sfObj *obj);
static void EnemyKabeControlDown(sfObj *obj);
static void EnemyKabeControlDead(sfObj *obj);
static void EnemyKabeControlDeadSinceStart(sfObj *obj);
static void EnemyKabeControlEvent(sfObj *obj);
static void EnemyKabeControlNoMove(sfObj *obj);
static void EnemyKabeControlWait2(sfObj *obj);
static void EnemyKabeControlAppear2(sfObj *obj);
static void EnemyKabeControlDisappear2(sfObj *obj);
static void EnemyKabeControlDead2(sfObj *obj);
static void EnemyKabeControlTest(sfObj *obj);
static int EnemyKabeCheckPlayerInSamePartition(sfObj *obj);
static int EnemyKabeCanAttack(sfObj *obj);
static void EnemyKabeSetAttackWait(sfObj *obj);
static void EnemyKabeSetEventDamageCheck(sfObj *obj);
static void EnemyKabeSetEventAdditionalDamageCheck(sfObj *obj);
static void EnemyEDKabeAdditionalDamage(void *obj, int result);
static void EnemyKabeDrawWall(sfObj *obj);

static const sgAABB damage_size = { { -100.0f, -300.0f, -40.0f, 0.0f }, { 100.0f, -100.0f, 160.0f, 0.0f } };    /* where he can be hurt */

// XBOX 0x000a1c00 PC 0x0049cf30
void EnemyKabeConstruct(sfObj *obj)
{
    EnemyKabeWork *ew;
    EnemyManageEntryType etype;
    int type;
    sgOBB obb;

    if (FIRST_STATUS(obj) == ENEMY_STATUS_BOSS) {
        EnemyKabeBossConstruct(obj);
        return;
    }
    EnemyObjConstruct(obj, ENEMY_KIND_WALLMAN);
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL ||
        etype == ENEMY_MANAGE_ENTRY_TYPE_FLAG_WAIT) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    type = EnemyObjType(obj);
    EnemyObjCharaConstruct(obj, type, type);
    if (EnemyNowStage() == GAME_STAGE_PAST_HOME && type != KABE_TYPE_WALL) type = KABE_PARAM_ABOVE;
    else type = KABE_PARAM_WALL;
    EnemyObjSetParameterType(obj, type);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyKabeWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_WALLMAN, type), EnemyParameterEndurance(ENEMY_KIND_WALLMAN, type));
    EnemyObjSetCenterHeight(obj, METER(1.4f));
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_S_HEAVY, EN_CL_TYPE_THROUGH_WALL, METER(0.4f));
    sgOBBFromAABB(&obb, (sgAABB *)&damage_size);
    EnemyClPartSetObbFollowBone(obj, 0, -1, &obb, EN_CL_TTYPE_ENEMY_TARGET);
    EnemyControlEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) EnemyKabeDataExtract(obj);
    EnemyObjFlagSet(obj, ENEMY_FLAG_BLOOD_ENABLE);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
    ew->transparency = 1.0f;
    if (FIRST_STATUS(obj) == ENEMY_STATUS_DEAD) EnemyObjSetStep(obj, EN_KABE_STEP_DEAD_SINCE_START);
    else if (FIRST_STATUS(obj) == ENEMY_STATUS_EVENT_2) EnemyObjSetStep(obj, EN_KABE_STEP_NOMOVE);
}

/* He has a shadow only while enough of him is outside.
   BUG (original): it is always the shadow of type 0. Those of KABE_TYPE_ABOVE have one of their own (EnemyModelShadowID), and the file with the
   other is not among those of their scenes, 6 and 10 of the past home. So they have none. */
// XBOX 0x000a0950 PC 0x0049bc40
static void check_shadow(sfObj *obj)
{
    int f;
    int frame;

    f = 1;
    frame = EnemyAnimeNowFrame(obj);
    switch (EnemyObjAnimeNum(obj)) {
    case EN_KABE_ANM_ATT1:
    case EN_KABE_ANM_ATT2:
    case EN_KABE_ANM_ATT3:
        if (frame < 3) f = 0;
        break;
    case EN_KABE_ANM_APPEAR:
    case EN_KABE_ANM_DISAPPEAR:
        if (frame < 12) f = 0;
        break;
    case EN_KABE_ANM_PEEP:
    case EN_KABE_ANM_PEEP_END:
        if (frame < 10) f = 0;
        break;
    case EN_KABE_ANM_SINK:
        if (frame > 25) f = 0;
        break;
    case EN_KABE_ANM_HIDDEN:
        f = 0;
        break;
    }
    if (f) EnemyObjDisplayShadow(obj, KABE_TYPE_WALL);
    else EnemyObjEraseShadow(obj);
}

/* The player bumps into him only while he is outside: his radius grows and shrinks by 40 cm a second. */
// XBOX 0x000a09d0 PC 0x0049bcc0
static void change_body_size(sfObj *obj)
{
    EnemyKabeWork *ew;
    float t;

    ew = EnemyObjWork(obj);
    if (ew->transparency >= 1.0f) {
        t = 0.0f;
    } else {
        switch (EnemyObjAnimeNum(obj)) {
        case EN_KABE_ANM_SINK:
        case EN_KABE_ANM_DISAPPEAR:
        case EN_KABE_ANM_PEEP_END:
        case EN_KABE_ANM_HIDDEN:
            t = 0.0f;
            break;
        default:
            t = METER(0.4f);
            break;
        }
    }
    EnemyClMovePartChangeSize(obj, EnemyCloseToTarget(EnemyClMovePartSize(obj), t, EnemySecondPerFrame() * METER(0.4f)));
}

// XBOX 0x000a1d90 PC 0x0049d0c0
void EnemyKabeHandle(sfObj *obj)
{
    EnemyKabeWork *ew;
    sgVec4 pos;

    if (FIRST_STATUS(obj) == ENEMY_STATUS_BOSS) {
        EnemyKabeBossHandle(obj);
        return;
    }
    ew = EnemyObjWork(obj);
    EnemyObjCommonHandle(obj);
    EnemyKabeControl(obj);
    if (EnemyObjAnimeWork(obj)) {
        if (ew->transparency < 1.0f) {
            EnemyAnimeProcess(obj);
            EnemyObjGetCharaBonePos(obj, KABE_BONE_CHEST, pos);
            EnemyObjSetTargetPos(obj, pos);
            check_shadow(obj);
        }
        change_body_size(obj);
        EnemyClExecMove(obj);
    }
    EnemySystemPutAway();
    if (ew->transparency < 1.0f) EnemyObjCharaDrawTransparencyNN(obj, ew->transparency);
    else EnemyObjCharaErase(obj);
}

/* He himself is drawn by the object system; here only his piece of wall. */
// XBOX 0x000a1e60 PC 0x0049d190
void EnemyKabeDraw(sfObj *obj)
{
    EnemyKabeWork *ew;

    if (FIRST_STATUS(obj) == ENEMY_STATUS_BOSS) {
        EnemyKabeBossDraw(obj);
        return;
    }
    ew = EnemyObjWork(obj);
    if (ew->transparency < 1.0f) {
        EnemyObjDrawCommonHandle(obj);
        EnemyKabeDrawWall(obj);
        EnemySystemPutAway();
    }
}

/* A dead one never comes back, any other is remembered. One from above who has been drawn up dead (DEAD2) is remembered too, but with that step:
   when the player comes back he is removed again at once. */
// XBOX 0x000a1eb0 PC 0x0049d1e0
void EnemyKabeDestruct(sfObj *obj)
{
    if (FIRST_STATUS(obj) == ENEMY_STATUS_BOSS) {
        EnemyKabeBossDestruct(obj);
        return;
    }
    EnemySystemPrepare();
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD || EnemyObjStep(obj) == EN_KABE_STEP_DEAD) {
        EnemyManageFlagSet(EnemyNowStage(), EnemyObjSerial(obj));
    } else if (FIRST_STATUS(obj) != ENEMY_STATUS_EVENT_1) {
        EnemyKabeDataPreserve(obj);
    }
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

// XBOX 0x000a0a50 PC 0x0049bd40
void EnemyKabeDataPreserve(sfObj *obj)
{
    EnemyManageDataOne *pe;

    if (FIRST_STATUS(obj) == ENEMY_STATUS_BOSS) {
        EnemyKabeBossDataPreserve(obj);
        return;
    }
    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
    pe->hp = EnemyBattleHP(obj);
}

// XBOX 0x000a0a90 PC 0x0049bd80
void EnemyKabeDataExtract(sfObj *obj)
{
    EnemyManageDataOne *pe;
    float hp;

    if (FIRST_STATUS(obj) == ENEMY_STATUS_BOSS) {
        EnemyKabeBossDataExtract(obj);
        return;
    }
    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    hp = pe->hp;
    EnemyBattleResetHP(obj, hp);
    EnemyManageDataEraseDirect(pe);
}

/* Starts an animation, with its sound. While he is hidden he has no skeleton; then he gets one first. DISAPPEAR and PEEP_END are APPEAR and PEEP
   played backwards, HIDDEN leaves the last animation at its end; a new skeleton gets the first frame of APPEAR. */
// XBOX 0x000a0ae0 PC 0x0049bdd0
static void EnemyKabeAnimeSet(sfObj *obj, int anime)
{
    int r;                                  /* 1: backwards */
    int old_anime;
    int set_anime;

    r = 0;
    old_anime = EnemyObjAnimeNum(obj);
    set_anime = anime;
    switch (anime) {
    case EN_KABE_ANM_DISAPPEAR:
        set_anime = EN_KABE_ANM_APPEAR;
        r = 1;
        break;
    case EN_KABE_ANM_PEEP_END:
        set_anime = EN_KABE_ANM_PEEP;
        r = 1;
        break;
    case EN_KABE_ANM_HIDDEN:
        if (!EnemyObjAnimeWork(obj)) {
            EnemyAnimeConstruct(obj, EN_KABE_ANM_NT);
            EnemyAnimeSetForce(obj, EN_KABE_ANM_APPEAR);
            EnemyAnimeSetSpeed(obj, -1.0f);
        }
        EnemyObjSetAnimeNum(obj, anime);
        return;
    case EN_KABE_ANM_DIE:
        if (!EnemyObjAnimeWork(obj)) EnemyAnimeConstruct(obj, EN_KABE_ANM_NT);
        EnemyAnimeSetForce(obj, anime);
        return;
    }
    if (!EnemyObjAnimeWork(obj)) {
        EnemyAnimeConstruct(obj, EN_KABE_ANM_NT);
        old_anime = EN_KABE_ANM_HIDDEN;
    }

    /* how long the last animation blends into it: not at all if he was in the wall, very briefly for a hit */
    if (old_anime == EN_KABE_ANM_HIDDEN) {
        EnemyAnimeSetForce(obj, set_anime);
    } else {
        switch (set_anime) {
        case EN_KABE_ANM_APPEAR:
        case EN_KABE_ANM_PEEP:
            if ((old_anime >= EN_KABE_ANM_ATT1 && old_anime <= EN_KABE_ANM_ATT3) || old_anime == EN_KABE_ANM_PEEP_END ||
                old_anime == EN_KABE_ANM_DISAPPEAR) {
                EnemyAnimeSetInterWithTime(obj, set_anime, 0.5f);
                break;
            }
        /* fall through */
        case EN_KABE_ANM_ATT1: case EN_KABE_ANM_ATT2: case EN_KABE_ANM_ATT3: case EN_KABE_ANM_ATT4: case EN_KABE_ANM_ATT5:
            if (set_anime == old_anime) EnemyObjSetAnimeNum(obj, ANIME_RESTART);
            EnemyAnimeSetInterWithTime(obj, set_anime, 0.2f);
            break;
        case EN_KABE_ANM_DMH1: case EN_KABE_ANM_DMP1: case EN_KABE_ANM_DMP2: case EN_KABE_ANM_DMP3: case EN_KABE_ANM_DMS1: case EN_KABE_ANM_DMS2:
        case EN_KABE_ANM_XXP1: case EN_KABE_ANM_XXP2: case EN_KABE_ANM_XXS1: case EN_KABE_ANM_XXG1: case EN_KABE_ANM_XXG2: case EN_KABE_ANM_XXC1:
        case EN_KABE_ANM_XXC2: case EN_KABE_ANM_ROD: case EN_KABE_ANM_DDM: case EN_KABE_ANM_DIE:
            if (set_anime == old_anime) EnemyObjSetAnimeNum(obj, ANIME_RESTART);
            EnemyAnimeSetInterWithTime(obj, set_anime, 0.1f);
            break;
        default:
            EnemyAnimeSet(obj, set_anime);
            break;
        }
    }

    if (r) {                                /* from the end, or from where it is if it plays forwards now */
        if (old_anime != anime && old_anime != set_anime) EnemyAnimeSetFrame(obj, -1);
        EnemyAnimeSetSpeed(obj, -1.0f);
        EnemyObjSetAnimeNum(obj, anime);
    }

    switch (anime) {                        /* he is outside already: without the first frames, in which he comes out */
    case EN_KABE_ANM_ATT1:
    case EN_KABE_ANM_ATT2:
    case EN_KABE_ANM_ATT3:
        if (old_anime == EN_KABE_ANM_NT) EnemyAnimeSetFrame(obj, 8);
        break;
    }

    switch (anime) {
    case EN_KABE_ANM_APPEAR:
    case EN_KABE_ANM_PEEP:
        EnemySoundCallT(obj, SE_KABE_APPEAR);
        break;
    case EN_KABE_ANM_DISAPPEAR:
    case EN_KABE_ANM_PEEP_END:
    case EN_KABE_ANM_SINK:
        EnemySoundCallT(obj, SE_KABE_DISAPPEAR);
        break;
    case EN_KABE_ANM_ATT1: case EN_KABE_ANM_ATT2: case EN_KABE_ANM_ATT3: case EN_KABE_ANM_ATT4: case EN_KABE_ANM_ATT5:
        EnemySoundCallT(obj, SE_KABE_ATTACK);
        break;
    }
}

/* in the order of EnemyKabeStep */
static void (*kabe_jump_table[EN_KABE_STEP_MAX])(sfObj *) = {
    EnemyKabeControlInit, EnemyKabeControlHidden, EnemyKabeControlWait, EnemyKabeControlLook, EnemyKabeControlAttackW, EnemyKabeControlAppear,
    EnemyKabeControlStay, EnemyKabeControlDisappear, EnemyKabeControlAttackA, EnemyKabeControlDamage, EnemyKabeControlDown,
    EnemyKabeControlDead, EnemyKabeControlDeadSinceStart, EnemyKabeControlEvent, EnemyKabeControlNoMove, EnemyKabeControlWait2,
    EnemyKabeControlAppear2, EnemyKabeControlDisappear2, EnemyKabeControlDead2, EnemyKabeControlTest
};

// XBOX 0x000a0d40 PC 0x0049c030
static void EnemyKabeControl(sfObj *obj)
{
    EnemyKabeWork *ew;
    int step;
    float dt;

    ew = EnemyObjWork(obj);
    step = EnemyObjStep(obj);

    /* interrupted in the middle of an attack */
    if (ew->on_attack && step != EN_KABE_STEP_ATTACK_W && step != EN_KABE_STEP_ATTACK_A) {
        EnemyBattleAttackEnd(obj, 0);
        ew->on_attack = 0;
    }
    kabe_jump_table[step](obj);

    /* appears and disappears within a second */
    dt = EnemySecondPerFrame();
    if (EnemyObjCondition(obj) != ENEMY_CONDITION_HIDDEN) {
        ew->transparency = sgMathMaxF(ew->transparency - dt, 0.0f);
    } else {
        ew->transparency = sgMathMinF(ew->transparency + dt, 1.0f);
    }
    EnemyBattleAutoRecover(obj);
}

// XBOX 0x000a0e30 PC 0x0049c0f0
static void EnemyKabeControlInit(sfObj *obj)
{
    EnemyKabeWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 rot;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    ew->target_player = EnemySearchNearestPlayer(pos);
    if (EnemyObjParameterType(obj) == KABE_PARAM_ABOVE) {
        EnemyObjGetDefaultPos(obj, tpos);
        tpos[1] -= ABOVE_HEIGHT;
        EnemyObjSetCharaPos(obj, tpos);
        EnemyClResetPos(obj);
        ew->transparency = 0.0f;
        EnemyObjSetStep(obj, EN_KABE_STEP_WAIT2);
        return;
    }
    if (FIRST_STATUS(obj) == ENEMY_STATUS_EVENT_1) {        /* seen through the peephole: see EnemyKabeControlEvent */
        ew->transparency = 0.0f;
        EnemyObjSetStep(obj, EN_KABE_STEP_EVENT);
        if (pos[2] > -800.0f) {
            sgVectorSet(tpos, -800.0f, -200.0f, -1190.0f, 0.0f);
            EnemyObjSetCharaPos(obj, tpos);
            sgQuatFromAxisAngle(rot, sg_vector_unit_y, 0.55f);
            EnemyObjSetCharaRot(obj, rot);
            EnemyClResetPos(obj);
        }
        return;
    }
    if (EnemyPlayerDistance(obj, ew->target_player) > NEAR_DIST) {
        ew->transparency = 1.0f;
        EnemyObjSetStep(obj, EN_KABE_STEP_HIDDEN);
    } else {
        ew->transparency = 0.0f;
        EnemyObjSetStep(obj, EN_KABE_STEP_WAIT);
    }
}

/* Neither the player nor the camera is near: he is not drawn, cannot be hurt, and gives his skeleton back. */
// XBOX 0x000a0f90 PC 0x0049c250
static void EnemyKabeControlHidden(sfObj *obj)
{
    EnemyKabeWork *ew;
    float *pos;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyObjNextSubStep(obj);
    }
    ew->target_player = EnemySearchNearestPlayer(pos);
    if (EnemyPlayerDistanceXZ(obj, ew->target_player) < NEAR_DIST || EnemyCameraDistance(pos) < NEAR_DIST) {
        EnemyObjSetStep(obj, EN_KABE_STEP_WAIT);
    }
    if (ew->transparency >= 1.0f && EnemyObjAnimeWork(obj)) EnemyAnimeDestruct(obj);
}

/* In the wall; he cannot be hurt. WAIT_CHOOSE chooses at random what he does, but the last lines have the last word: if somebody is within reach and
   he may attack, he strikes out of the wall. So what is chosen for somebody so near counts only while he may not attack. */
// XBOX 0x000a1f40 PC 0x0049d270
static void EnemyKabeControlWait(sfObj *obj)
{
    EnemyKabeWork *ew;
    float *pos;
    float dist;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ew->target_player = EnemySearchNearestPlayerWithHit(pos);
    dist = ew->target_player == ENEMY_PLAYER_TYPE_NOTHING ? FLOAT_BIG : EnemyPlayerDistanceXZ(obj, ew->target_player);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyKabeAnimeSet(obj, EN_KABE_ANM_HIDDEN);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case WAIT_CHOOSE:
        if (!EnemyKabeCheckPlayerInSamePartition(obj)) {
            EnemyObjSetSubStep(obj, WAIT_NOT_HERE);
        } else if (EnemyIsPlayerFighting(ew->target_player, obj) == EN_FIGHT_THIS || dist < CLOSE_DIST) {
            EnemyObjSetStep(obj, EN_KABE_STEP_APPEAR);
        } else if (dist < ATTACK_DIST && sgMathRandF() < 0.1f) {
            if (EnemyKabeCanAttack(obj)) EnemyObjSetStep(obj, EN_KABE_STEP_ATTACK_W);
            else EnemyObjSetStep(obj, EN_KABE_STEP_APPEAR);
        } else if (sgMathRandF() < 0.003f) {
            if (sgMathRandF() < 0.5f) EnemyObjSetStep(obj, EN_KABE_STEP_LOOK);
            else EnemyObjSetStep(obj, EN_KABE_STEP_APPEAR);
        }
        break;
    case WAIT_NOT_HERE:                     /* the player is in another part of the scene: only his head comes out */
        if (EnemyKabeCheckPlayerInSamePartition(obj)) EnemyObjSetSubStep(obj, WAIT_CHOOSE);
        else if (sgMathRandF() < 0.01f) EnemyObjSetStep(obj, EN_KABE_STEP_LOOK);
        break;
    }

    if (dist > FAR_DIST && EnemyCameraDistance(pos) > FAR_DIST) {
        EnemyObjSetStep(obj, EN_KABE_STEP_HIDDEN);
    } else if (EnemyKabeCheckPlayerInSamePartition(obj) && dist < ATTACK_DIST && EnemyKabeCanAttack(obj)) {
        EnemyObjSetStep(obj, EN_KABE_STEP_ATTACK_W);
    }
}

/* Only his head is outside. If the player raises his weapon against him, or runs into him, he goes in and comes out whole. */
// XBOX 0x000a2190 PC 0x0049d4c0
static void EnemyKabeControlLook(sfObj *obj)
{
    EnemyKabeWork *ew;
    float *pos;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ew->target_player = EnemySearchNearestPlayerWithHit(pos);
    if (ew->target_player == ENEMY_PLAYER_TYPE_NOTHING) ew->target_player = EnemySearchNearestPlayer(pos);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyKabeAnimeSet(obj, EN_KABE_ANM_PEEP);
        ew->timer = 0.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case LOOK_ROUND:                        /* again and again */
        if (EnemyAnimeIsEnd(obj) && (ew->timer -= dt) <= 0.0f) {
            if (sgMathRandF() < 0.2f) {
                EnemyKabeAnimeSet(obj, EN_KABE_ANM_PEEP_END);
                EnemyObjSetSubStep(obj, LOOK_THEN_WAIT);
            } else {
                EnemyKabeAnimeSet(obj, EN_KABE_ANM_LOOK);
                ew->timer = sgMathRandF();
            }
        } else if (EnemyIsPlayerFighting(ew->target_player, obj) == EN_FIGHT_THIS || EnemyClCheckLastCollidePlayer(obj)) {
            EnemyKabeAnimeSet(obj, EN_KABE_ANM_PEEP_END);
            EnemyObjSetSubStep(obj, LOOK_THEN_APPEAR);
        } else if (EnemyPlayerDistanceXZ(obj, ew->target_player) < CLOSE_DIST && EnemyKabeCanAttack(obj)) {
            EnemyObjSetStep(obj, EN_KABE_STEP_ATTACK_W);
        }
        break;
    case LOOK_THEN_WAIT:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_KABE_STEP_WAIT);
        return;
    case LOOK_THEN_APPEAR:                  /* comes out whole */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_KABE_STEP_APPEAR);
        return;
    case LOOK_THEN_HIDE:                    /* everybody is far away */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_KABE_STEP_HIDDEN);
        return;
    }

    if (ew->target_player != ENEMY_PLAYER_TYPE_NOTHING && EnemyPlayerDistanceXZ(obj, ew->target_player) > FAR_DIST &&
        EnemyCameraDistance(pos) > FAR_DIST) {
        EnemyKabeAnimeSet(obj, EN_KABE_ANM_PEEP_END);
        EnemyObjSetSubStep(obj, LOOK_THEN_HIDE);
    } else {
        EnemyKabeSetEventDamageCheck(obj);
    }
}

/* W, probably for "wall": he strikes out of the wall and goes back into it or, if he has hit nobody and Henry is close when the strike is nearly
   over, comes out whole. What hurts is a ball of 60 cm around his head or one hand, in frames 13 to 29 of the animation, and once at most. */
// XBOX 0x000a2670 PC 0x0049d9a0
static void EnemyKabeControlAttackW(sfObj *obj)
{
    EnemyKabeWork *ew;
    sgVec4 bpos;
    float r;
    float d;
    BattleAttackKind ak;
    int bn;                                 /* the bone that hits */

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:              /* d: where the player is; 0: straight ahead, above 0: to his right */
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        r = EnemyPlayerDirection(obj, ew->target_player);
        d = EnemyQuatToAngle(EnemyObjCharaRot(obj));
        d = sgMathAngleRegulateF(r - d);
        if (sgMathAbsF(d) < sgMathRandF() * RAD(30) + RAD(5)) EnemyKabeAnimeSet(obj, EN_KABE_ANM_ATT3);
        else if ((d < 0.0f && sgMathRandF() < 0.5f) || (d > 0.0f && sgMathRandF() < 0.9f)) EnemyKabeAnimeSet(obj, EN_KABE_ANM_ATT1);
        else EnemyKabeAnimeSet(obj, EN_KABE_ANM_ATT2);
        EnemyAnimeSetSpeed(obj, sgMathRandF() * 0.5f + 0.5f);
        EnemyObjNextSubStep(obj);
        break;
    case ATTACK_STRIKE:
        if (EnemyAnimeFrameRatio(obj) > 0.7f && EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER) < CLOSE_DIST) {
            EnemyObjSetStep(obj, EN_KABE_STEP_APPEAR);
            return;
        }
    /* fall through */
    case ATTACK_HAS_HIT:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_KABE_STEP_WAIT);
        break;
    }
    EnemyKabeSetEventDamageCheck(obj);

    if (EnemyObjSubStep(obj) <= ATTACK_STRIKE) {
        switch (EnemyObjAnimeNum(obj)) {
        default:
            bn = KABE_BONE_HEAD;
            ak = BAK_KABE_HEADBUTT;
            break;
        case EN_KABE_ANM_ATT1:
            bn = KABE_BONE_HAND1;
            ak = BAK_KABE_SIDEBLOW;
            break;
        case EN_KABE_ANM_ATT2:
            bn = KABE_BONE_HAND2;
            ak = BAK_KABE_BRINGDOWN;
            break;
        }

        if (EnemyAnimeNowFrame(obj) >= 13) {
            if (EnemyAnimeNowFrame(obj) >= 30) {
                if (ew->on_attack) {
                    EnemyBattleAttackEnd(obj, 0);
                    ew->on_attack = 0;
                }
            } else {
                switch (EnemyBattleAttackStart(obj, 0, ak, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE)) {
                case EN_ATTACK_START_NEW:
                    ew->on_attack = 1;
                /* fall through */
                case EN_ATTACK_START_GOES_ON:
                    if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                        EnemyKabeSetAttackWait(obj);
                        EnemyBattleAttackEnd(obj, 0);
                        ew->on_attack = 0;
                        EnemyObjNextSubStep(obj);
                    } else {
                        EnemyObjGetCharaBonePos(obj, bn, bpos);
                        EnemyBattleAttackChangePos(obj, 0, bpos, 120.0f);
                    }
                    break;
                }
            }
        }
    }
}

// XBOX 0x000a2910 PC 0x0049dc50
static void EnemyKabeControlAppear(sfObj *obj)
{
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyKabeAnimeSet(obj, EN_KABE_ANM_APPEAR);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case APPEAR_COME_OUT:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_KABE_STEP_STAY);
        break;
    }
    EnemyKabeSetEventDamageCheck(obj);
}

/* Outside: waits until somebody is within 3.5 m, and strikes. With nobody so near he goes back into the wall after 5 to 15 seconds, or as soon as the
   player looks away from him with his weapon down. One from above goes back up when the player is more than 6 m away. */
// XBOX 0x000a2a10 PC 0x0049dd50
static void EnemyKabeControlStay(sfObj *obj)
{
    EnemyKabeWork *ew;
    float *pos;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ew->target_player = EnemySearchNearestPlayerWithHit(pos);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyKabeAnimeSet(obj, EN_KABE_ANM_NT);
        ew->timer = sgMathRandF() * 10.0f + 5.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case STAY_WAIT:
        if (ew->target_player == ENEMY_PLAYER_TYPE_NOTHING) {
            if (EnemyObjParameterType(obj) == KABE_PARAM_WALL) EnemyObjSetStep(obj, EN_KABE_STEP_DISAPPEAR);
            ew->target_player = EnemySearchNearestPlayer(pos);
        }
        if (!EnemyKabeCheckPlayerInSamePartition(obj)) {
            if (EnemyObjParameterType(obj) == KABE_PARAM_WALL) EnemyObjSetStep(obj, EN_KABE_STEP_DISAPPEAR);
            else EnemyObjSetStep(obj, EN_KABE_STEP_DISAPPEAR2);
        } else if (EnemyPlayerDistanceXZ(obj, ew->target_player) < ATTACK_DIST) {
            if (EnemyKabeCanAttack(obj)) EnemyObjSetStep(obj, EN_KABE_STEP_ATTACK_A);
        } else if (EnemyObjParameterType(obj) == KABE_PARAM_WALL) {
            if ((!EnemyIsPlayerFighting(ew->target_player, obj) && EnemyGetPlayerDirDiffXZ(ew->target_player, pos) < 0.0f) ||
                (ew->timer -= dt) <= 0.0f) {
                EnemyObjSetStep(obj, EN_KABE_STEP_DISAPPEAR);
            }
        } else if (EnemyPlayerDistanceXZ(obj, ew->target_player) > METER(6.0f)) {
            EnemyObjSetStep(obj, EN_KABE_STEP_DISAPPEAR2);
        }
        break;
    }
    EnemyKabeSetEventDamageCheck(obj);
}

// XBOX 0x000a2bf0 PC 0x0049df30
static void EnemyKabeControlDisappear(sfObj *obj)
{
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyKabeAnimeSet(obj, EN_KABE_ANM_DISAPPEAR);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case DISAPPEAR_GO_IN:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_KABE_STEP_WAIT);
        break;
    }
    EnemyKabeSetEventDamageCheck(obj);
}

/* A, probably for "appear": he strikes while he is outside, with his head, his right or his left hand, mostly by where the player is. For what hurts
   see EnemyKabeControlAttackW. */
// XBOX 0x000a2d10 PC 0x0049e050
static void EnemyKabeControlAttackA(sfObj *obj)
{
    EnemyKabeWork *ew;
    sgVec4 bpos;
    float r;
    float d;
    BattleAttackKind ak;
    int bn;
    int anime;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        r = EnemyPlayerDirection(obj, ew->target_player);
        d = EnemyQuatToAngle(EnemyObjCharaRot(obj));
        d = sgMathAngleRegulateF(r - d);
        r = sgMathRandF();                  /* from here on r is a chance, and d as in EnemyKabeControlAttackW */
        if (sgMathAbsF(d) < RAD(15)) {
            if (r < 0.5f) anime = EN_KABE_ANM_ATT3;
            else if (r < 0.8f) anime = EN_KABE_ANM_ATT4;
            else if (r < 0.9f) anime = EN_KABE_ANM_ATT1;
            else anime = EN_KABE_ANM_ATT2;
        } else if (d < 0.0f) {
            if (r < 0.8f) anime = EN_KABE_ANM_ATT1;
            else anime = EN_KABE_ANM_ATT4;
        } else {
            if (r < 0.7f) anime = EN_KABE_ANM_ATT5;
            else if (r < 0.9f) anime = EN_KABE_ANM_ATT2;
            else anime = EN_KABE_ANM_ATT1;
        }
        EnemyKabeAnimeSet(obj, anime);
        EnemyObjNextSubStep(obj);
        break;
    case ATTACK_STRIKE:
    case ATTACK_HAS_HIT:
        switch (EnemyObjAnimeNum(obj)) {
        case EN_KABE_ANM_ATT1:
        case EN_KABE_ANM_ATT2:
        case EN_KABE_ANM_ATT3:
            EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_KABE_STEP_STAY);
            break;
        default:
            EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_KABE_STEP_STAY);
            break;
        }
        break;
    }
    EnemyKabeSetEventDamageCheck(obj);

    if (EnemyObjSubStep(obj) <= ATTACK_STRIKE) {
        switch (EnemyObjAnimeNum(obj)) {
        case EN_KABE_ANM_ATT1:
            bn = KABE_BONE_HAND1;
            ak = BAK_KABE_SIDEBLOW;
            break;
        case EN_KABE_ANM_ATT2:
            bn = KABE_BONE_HAND2;
            ak = BAK_KABE_BRINGDOWN;
            break;
        case EN_KABE_ANM_ATT3:
            bn = KABE_BONE_HEAD;
            ak = BAK_KABE_HEADBUTT;
            break;
        case EN_KABE_ANM_ATT4:
            bn = KABE_BONE_HAND1;
            ak = BAK_KABE_BRINGDOWN;
            break;
        case EN_KABE_ANM_ATT5:
            bn = KABE_BONE_HAND2;
            ak = BAK_KABE_STRIKE;
            break;
        }

        if (EnemyAnimeNowFrame(obj) >= 13) {
            if (EnemyAnimeNowFrame(obj) >= 30) {
                if (ew->on_attack) {        /* he has missed */
                    if (sgMathRandF() < 0.3f) EnemyKabeSetAttackWait(obj);
                    EnemyBattleAttackEnd(obj, 0);
                    ew->on_attack = 0;
                }
            } else {
                switch (EnemyBattleAttackStart(obj, 0, ak, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE)) {
                case EN_ATTACK_START_NEW:
                    ew->on_attack = 1;
                /* fall through */
                case EN_ATTACK_START_GOES_ON:
                    if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                        EnemyKabeSetAttackWait(obj);
                        EnemyBattleAttackEnd(obj, 0);
                        ew->on_attack = 0;
                        EnemyObjNextSubStep(obj);
                    } else {
                        EnemyObjGetCharaBonePos(obj, bn, bpos);
                        EnemyBattleAttackChangePos(obj, 0, bpos, 120.0f);
                    }
                    break;
                }
            }
        }
    }
}

/* Starts the animation and the sound for a hit, and returns what it does to him, a KABE_HIT_... He goes limp when his endurance is used up; pickaxe,
   and shovel or hatchet with full force, always do it. */
// XBOX 0x000a1040 PC 0x0049c300
static int set_damage_anime(sfObj *obj, EnemyBattleDamage *bd)
{
    int anime;
    int d;                                  /* the result */

    d = EnemyBattleEndurance(obj) <= 0.0f;
    switch (bd->type) {
    default:
        anime = d ? EN_KABE_ANM_XXP1 : EnemyBattleDamageStrength(bd->type) ? EN_KABE_ANM_DMP2 : EN_KABE_ANM_DMH1;
        break;
    case BDT_GUN:
        anime = d ? EN_KABE_ANM_XXG1 : EN_KABE_ANM_DMP1;
        break;
    case BDT_BAT:
    case BDT_CLUB:
        anime = d ? EN_KABE_ANM_XXP2 : EN_KABE_ANM_DMP3;
        break;
    case BDT_BAT_ST:
    case BDT_CLUB_ST:
        anime = d ? EN_KABE_ANM_XXS1 : EN_KABE_ANM_DMS1;
        break;
    case BDT_BOTTLE:
        anime = d ? EN_KABE_ANM_XXP1 : EN_KABE_ANM_DMP2;
        break;
    case BDT_BOTTLE_ST:
        anime = d ? EN_KABE_ANM_XXS1 : EN_KABE_ANM_DMS2;
        break;
    case BDT_SCOOP:
    case BDT_HATCHET:
        anime = d ? EN_KABE_ANM_XXP2 : EN_KABE_ANM_DMP3;
        break;
    case BDT_PICK:
        d = KABE_HIT_LIMP;
        anime = EN_KABE_ANM_XXG2;
        break;
    case BDT_SCOOP_ST:
    case BDT_HATCHET_ST:
    case BDT_PICK_ST:
        d = KABE_HIT_LIMP;
        anime = EN_KABE_ANM_XXG1;
        break;
    case BDT_STUNGUN:
        anime = d ? EN_KABE_ANM_XXP1 : EN_KABE_ANM_DMS2;
        break;
    case BDT_CHAINSAW:
    case BDT_CHAINSAW_ST:
        d = KABE_HIT_CHAINSAW;
        anime = EN_KABE_ANM_XXC1;
        break;
    }
    EnemyKabeAnimeSet(obj, anime);
    if (EnemyBattleDamageSoundType(bd->kind)) EnemySoundCallT(obj, SE_KABE_DAMAGE);
    else EnemySoundCallTR(obj, SE_KABE_DAMAGE_S, 1.0f);
    return d;
}

/* He has been hit.
   BUG (original): the step is remembered when the player leaves the scene. If he left during this one, it begins again when he comes back, without a
   hit: bd's kind and type have no value then, and the Wall Man staggers once more. */
// XBOX 0x000a32a0 PC 0x0049e610
static void EnemyKabeControlDamage(sfObj *obj)
{
    EnemyKabeWork *ew;
    float dt;
    EnemyBattleDamage bd;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyBattleDamageSynthesize(&bd, obj);
        EnemyBattleReduceHP(obj, bd.damage);
        EnemyObjSetSubStep(obj, set_damage_anime(obj, &bd) + DAMAGE_STAND);
        ew->timer = 0.0f;
        break;
    case DAMAGE_STAND:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_KABE_STEP_STAY);
        EnemyKabeSetEventDamageCheck(obj);
        break;
    case DAMAGE_LIMP:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_KABE_STEP_DOWN);
        EnemyKabeSetEventAdditionalDamageCheck(obj);
        break;
    case DAMAGE_CHAINSAW:                   /* shaken by the chainsaw, for half a second; the next hit ends it (EnemyEDKabeAdditionalDamage) */
        ew->timer += dt;
        if (ew->timer >= 0.5f) {
            EnemyKabeAnimeSet(obj, EN_KABE_ANM_XXC2);
            EnemyObjSetSubStep(obj, DAMAGE_LIMP);
        }
        EnemyKabeSetEventAdditionalDamageCheck(obj);
        break;
    }
}

/* Hangs limp until he recovers or dies. After 3 to 10 seconds he recovers and gets a quarter of his full health; a hit meanwhile adds up to 3
   seconds, or shortens the time. */
// XBOX 0x000a3410 PC 0x0049e780
static void EnemyKabeControlDown(sfObj *obj)
{
    EnemyKabeWork *ew;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        if (EnemyBattleHP(obj) <= 0.0f) {   /* killed by the hit that made him go limp */
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
            EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
            EnemyBattleKilledCountUpByLastHitKind(obj);
            if (EnemyObjParameterType(obj) == KABE_PARAM_WALL) {
                EnemyKabeAnimeSet(obj, EN_KABE_ANM_SINK);
                EnemyObjSetStep(obj, EN_KABE_STEP_DEAD);
            } else {
                EnemyObjSetStep(obj, EN_KABE_STEP_DEAD2);
            }
            break;
        }
        ew->timer = sgMathRandF() * 7.0f + 3.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case DOWN_HANG:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            EnemyBattleAddHP(obj, EnemyBattleMaxHP(obj) * 0.25f);
            EnemyKabeAnimeSet(obj, EN_KABE_ANM_UPU);
            EnemyObjNextSubStep(obj);
            break;
        }
        if (EnemyObjAnimeNum(obj) == EN_KABE_ANM_DDM && EnemyAnimeIsEnd(obj)) EnemyAnimeSet(obj, EN_KABE_ANM_ROD);
        EnemyKabeSetEventAdditionalDamageCheck(obj);
        break;
    case DOWN_RECOVER:                      /* now he cannot be hurt */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_KABE_STEP_STAY);
        break;
    case DOWN_KILLED:                       /* killed while he hung limp (EnemyEDKabeAdditionalDamage) */
        if (EnemyAnimeIsEnd(obj)) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
            EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
            EnemyBattleKilledCountUpByLastHitKind(obj);
            if (EnemyObjParameterType(obj) == KABE_PARAM_WALL) {
                EnemyKabeAnimeSet(obj, EN_KABE_ANM_SINK);
                EnemyObjSetStep(obj, EN_KABE_STEP_DEAD);
            } else {
                EnemyObjSetStep(obj, EN_KABE_STEP_DEAD2);
            }
        }
        break;
    }
}

/* Has sunk back into the wall. Fades away when the camera is more than 12 m away, and is removed. */
// XBOX 0x000a11a0 PC 0x0049c470
static void EnemyKabeControlDead(sfObj *obj)
{
    EnemyKabeWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        if (EnemyCameraDistance(EnemyObjCharaCenterPos(obj)) > METER(12.0f) && EnemyAnimeIsEnd(obj)) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
            EnemyObjNextSubStep(obj);
        }
        break;
    case DEAD_FADE:
        if (ew->transparency >= 1.0f) EnemyObjCommitSuicide(obj);
        break;
    }
}

/* Lies there dead from the beginning (ENEMY_STATUS_DEAD). No scene has such a Wall Man. */
// XBOX 0x000a1220 PC 0x0049c4f0
static void EnemyKabeControlDeadSinceStart(sfObj *obj)
{
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyClIgnorePlayerMove(obj);
        EnemyKabeAnimeSet(obj, EN_KABE_ANM_DIE);
        EnemyAnimeSetFrame(obj, -1);
        EnemyObjNextSubStep(obj);
        break;
    }
}

/* One of the two in cell 26 of the water prison while Henry looks in through the peephole of scene 23 (ENEMY_STATUS_EVENT_1, see
   GameObjSetSceneOnlyEnemy): plays one animation again and again, at random forwards or backwards, until ENEMY_EVENT_PEEP_END. */
// XBOX 0x000a1290 PC 0x0049c560
static void EnemyKabeControlEvent(sfObj *obj)
{
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_EVENT);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyKabeAnimeSet(obj, EN_KABE_ANM_EVENT);
        {
            int end = EnemyAnimeEndFrame(obj);
            EnemyAnimeSetFrame(obj, ftoi(sgMathRandF() * itof(end)));
        }
        EnemyObjNextSubStep(obj);
        break;
    case EVENT_PLAY:
        if (EnemyAnimeIsEnd(obj)) {
            if (sgMathRandF() < 0.5f) {
                EnemyAnimeSetFrame(obj, 0);
                EnemyAnimeSetSpeed(obj, sgMathRandFs() * 0.1f + 1.0f);
            } else {
                EnemyAnimeSetFrame(obj, -1);
                EnemyAnimeSetSpeed(obj, -1.0f - sgMathRandFs() * 0.1f);
            }
        }
        break;
    }
    if (EnemyCheckEventHappen(ENEMY_EVENT_PEEP_END)) EnemyObjCommitSuicide(obj);
}

/* Hangs there stiff, and one can walk through him (ENEMY_STATUS_EVENT_2): the one in scene 6 of the past home. */
// XBOX 0x000a13f0 PC 0x0049c6b0
static void EnemyKabeControlNoMove(sfObj *obj)
{
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyKabeAnimeSet(obj, EN_KABE_ANM_NT);
        EnemyAnimeStop(obj);
        EnemyClDestruct(obj);
        EnemyObjNextSubStep(obj);
        break;
    }
}

/* ---------------------------------------------------------------- those from above */

/* Hangs 8 m above his place until Henry is within 5 m of it, seen from above. */
// XBOX 0x000a1470 PC 0x0049c730
static void EnemyKabeControlWait2(sfObj *obj)
{
    sgVec4 tpos;

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        EnemyObjGetDefaultPos(obj, tpos);
        tpos[1] -= ABOVE_HEIGHT;
        EnemyObjSetCharaPos(obj, tpos);
        EnemyClResetPos(obj);
        EnemyKabeAnimeSet(obj, EN_KABE_ANM_NT);
        EnemyObjNextSubStep(obj);
        break;
    case WAIT2_HANG:
        if (EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(5.0f)) EnemyObjSetStep(obj, EN_KABE_STEP_APPEAR2);
        break;
    }
}

/* Comes down, 5 m a second. At the end he bounces up by 10 cm for one frame. */
// XBOX 0x000a3010 PC 0x0049e360
static void EnemyKabeControlAppear2(sfObj *obj)
{
    float *pos;
    sgVec4 tpos;
    sgVec4 vec;
    float dt;

    pos = EnemyObjCharaPos(obj);
    EnemyObjGetDefaultPos(obj, tpos);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyKabeAnimeSet(obj, EN_KABE_ANM_NT);
        EnemyObjNextSubStep(obj);
        break;
    case APPEAR2_COME_DOWN:
    case APPEAR2_BOUNCE:
        sgVectorClear(vec);
        if (pos[1] < tpos[1]) {
            vec[1] = dt * METER(5.0f);
        } else if (EnemyObjSubStep(obj) == APPEAR2_COME_DOWN) {
            EnemySoundCallTX(obj, SE_KABE_STOP);
            vec[1] = -METER(0.1f);
            EnemyObjNextSubStep(obj);
        } else {
            vec[1] = tpos[1] - pos[1];
            EnemyObjSetStep(obj, EN_KABE_STEP_STAY);
        }
        EnemyClAddMove(obj, vec);
        break;
    }
    EnemyKabeSetEventDamageCheck(obj);
}

/* Goes up again, and comes down at once if Henry is near. */
// XBOX 0x000a3170 PC 0x0049e4d0
static void EnemyKabeControlDisappear2(sfObj *obj)
{
    float *pos;
    sgVec4 tpos;
    sgVec4 vec;
    float dt;

    pos = EnemyObjCharaPos(obj);
    EnemyObjGetDefaultPos(obj, tpos);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        EnemyKabeAnimeSet(obj, EN_KABE_ANM_NT);
        EnemyObjNextSubStep(obj);
        break;
    case DISAPPEAR2_GO_UP:
        sgVectorClear(vec);
        if (pos[1] > tpos[1] - ABOVE_HEIGHT) vec[1] = dt * -METER(5.0f);
        else EnemyObjSetStep(obj, EN_KABE_STEP_WAIT2);
        EnemyClAddMove(obj, vec);
        break;
    }
    if (EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(5.0f)) EnemyObjSetStep(obj, EN_KABE_STEP_APPEAR2);
    EnemyKabeSetEventDamageCheck(obj);
}

/* Is drawn up dead and removed at the top. The condition is no longer DEAD: see EnemyKabeDestruct. */
// XBOX 0x000a1570 PC 0x0049c830
static void EnemyKabeControlDead2(sfObj *obj)
{
    float *pos;
    sgVec4 tpos;
    sgVec4 vec;
    float dt;

    pos = EnemyObjCharaPos(obj);
    EnemyObjGetDefaultPos(obj, tpos);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        EnemyKabeAnimeSet(obj, EN_KABE_ANM_NT);
        EnemyObjNextSubStep(obj);
        break;
    case DEAD2_GO_UP:
        sgVectorClear(vec);
        if (pos[1] > tpos[1] - ABOVE_HEIGHT) vec[1] = dt * -METER(5.0f);
        else EnemyObjCommitSuicide(obj);
        EnemyClAddMove(obj, vec);
        break;
    }
}

/* never reached: nothing sets EN_KABE_STEP_TEST */
static void EnemyKabeControlTest(sfObj *obj) {}

/* ---------------------------------------------------------------- what the steps share */

static int EnemyKabeCheckPlayerInSamePartition(sfObj *obj)
{
    EnemyKabeWork *ew;
    ew = EnemyObjWork(obj);
    if (ew->target_player != ENEMY_PLAYER_TYPE_NOTHING && EnemyCheckPlayerInSamePartition(ew->target_player, EnemyObjCharaPos(obj))) return 1;
    return 0;
}

/* Returns 1 if he may attack: the one he hunts can be attacked at all (EnemyMayAttackPlayer), and no Wall Man near him has called for a pause. */
// XBOX 0x000a1690 PC 0x0049c960
static int EnemyKabeCanAttack(sfObj *obj)
{
    EnemyKabeWork *ew;
    ew = EnemyObjWork(obj);
    if (!EnemyIsPlayerExistence(ew->target_player) || !EnemyMayAttackPlayer(ew->target_player)) return 0;
    return !EnemyCommunicationSearch(ENEMY_KIND_WALLMAN, ENEMY_COM_ATTACK, EnemyObjTargetPos(obj));
}

/* Calls for a pause: he and all others within 5 m of him do not begin an attack for two seconds. Called when he has hit somebody, and sometimes
   when he has missed. */
// XBOX 0x000a16e0 PC 0x0049c9b0
static void EnemyKabeSetAttackWait(sfObj *obj)
{
    EnemyCommunicationSet(obj, ENEMY_KIND_WALLMAN, ENEMY_COM_ATTACK, EnemyObjTargetPos(obj), METER(5.0f), 2.0f);
}

static void EnemyKabeSetEventDamageCheck(sfObj *obj) { EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_KABE_STEP_DAMAGE); }

static void EnemyKabeSetEventAdditionalDamageCheck(sfObj *obj)
{
    EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDKabeAdditionalDamage, obj);
}

/* Hit while he goes limp, hangs limp, or is held by the chainsaw. From DAMAGE he goes on to hanging limp at once. */
// XBOX 0x000a1710 PC 0x0049c9e0
static void EnemyEDKabeAdditionalDamage(void *obj, int result)
{
    EnemyKabeWork *ew;
    EnemyBattleDamage bd;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    EnemyBattleReduceHP(obj, bd.damage);
    if (EnemyBattleDamageSoundType(bd.kind)) EnemySoundCallT(obj, SE_KABE_DAMAGE);
    else EnemySoundCallTR(obj, SE_KABE_DAMAGE_S, 1.0f);
    if (EnemyObjStep(obj) == EN_KABE_STEP_DAMAGE) {
        ew->timer = sgMathRandF() * 4.0f + 3.0f;
        EnemyObjSetStep(obj, EN_KABE_STEP_DOWN);
        EnemyObjSetSubStep(obj, DOWN_HANG);
    }
    if (EnemyObjStep(obj) == EN_KABE_STEP_DOWN && EnemyObjSubStep(obj) == DOWN_HANG) {
        if (EnemyBattleHP(obj) <= 0.0f) {
            EnemyKabeAnimeSet(obj, EN_KABE_ANM_DIE);
            EnemyObjSetSubStep(obj, DOWN_KILLED);
        } else {
            EnemyKabeAnimeSet(obj, EN_KABE_ANM_DDM);
            ew->timer = sgMathMinF(ew->timer + sgMathRandF() * 3.0f, sgMathRandF() * 7.0f + 3.0f);
        }
    }
}

/* The piece of wall before the hole he comes out of; it fades in and out with him. On the escalator (types 1 and 2) it has slanting edges, and
   those from above have none. The light on it is calculated here, and then corrected by hand for some scenes. */
// XBOX 0x000a18a0 PC 0x0049cb70
static void EnemyKabeDrawWall(sfObj *obj)
{
    EnemyKabeWork *ew;
    EnemyTexParameter tex;
    sgVec4 pos;
    sgVec4 vec;
    sgVec4 light;
    sgVec4 rot;
    float left_gap;
    float right_gap;
    float wx;
    float wy;
    float wm;
    u32 color;
    u32 color2;
    int light_on;

    if (EnemyObjType(obj) == KABE_TYPE_ABOVE) return;
    ew = EnemyObjWork(obj);

    /* 2 cm before the wall, turned to lie flat on it, and its middle 85 cm above his feet */
    EnemyObjGetCharaPos(obj, pos);
    EnemyObjGetCharaRot(obj, rot);
    EnemyQuatToVectorZ(vec, rot);
    EnemyCalcLightColor(light, pos, vec);
    sgVector3Scale(vec, vec, 4.0f);
    sgVector3Add(pos, pos, vec);
    sgQuatMul(rot, rot, (float *)en_quat_rot_x_270);
    sgQuatMul(rot, rot, sg_vector_unit_y);
    EnemyQuatToVectorZ(vec, rot);
    sgVector3Scale(vec, vec, 170.0f);
    sgVector3Add(pos, pos, vec);
    EnemyTexWallParameterSet(&tex);

    /* its shape */
    left_gap = 0.0f;
    right_gap = 0.0f;
    switch (EnemyObjType(obj)) {
    case KABE_TYPE_SLANT1:
        left_gap = 0.19048f;
        break;
    case KABE_TYPE_SLANT2:
        right_gap = 0.19048f;
        break;
    }
    wx = 200.00002f;
    wy = 425.00003f;
    wm = 0.3f;                              /* the width of the soft edge */

    /* the light */
    switch (EnemyObjType(obj)) {
    case KABE_TYPE_WALL:
        switch (EnemyNowStage()) {
        case GAME_STAGE_WATER:
            light_on = GameWaterIsWaterTurbineOk();
            switch (EnemyNowScene()) {
            case SCENE_MZ23_MIDDLE_3F:      /* those of cell 26, seen through the peephole, have no piece of wall */
                return;
            case 26:                        /* a prison cell: a smaller piece */
                wy *= 0.5f;
                wm = 0.15f;
                if (pos[2] > -800.0f) wx *= 0.5f;
                if (!light_on) {
                    light[0] += 0.125f;
                    light[1] += 0.125f;
                    light[2] += 0.125f;
                } else {
                    light[0] += 0.375f;
                    light[1] += 0.375f;
                    light[2] += 0.375f;
                }
                break;
            case SCENE_MZ40_FAT:
                sgVector3Scale(light, light, 0.4f);
                break;
            }
            break;
        case GAME_STAGE_PAST_HOME:
            switch (EnemyNowScene()) {
            case 17:
                light[0] = 0.15f;
                light[1] = 0.15f;
                light[2] = 0.125f;
                break;
            case 23:
                light[0] = 0.125f;
                light[1] = 0.125f;
                light[2] = 0.125f;
                break;
            }
            break;
        }
        break;
    case KABE_TYPE_SLANT1:
    case KABE_TYPE_SLANT2:
        light[0] += 0.1875f;
        light[1] += 0.1875f;
        light[2] += 0.1875f;
        break;
    }

    light[3] = 1.0f - ew->transparency;
    color = EnemyCalcColor(light, 0x80808080);
    if (EnemyNowStage() == GAME_STAGE_PAST_HOME && EnemyNowScene() == 23) color2 = (color & 0xff000000) | 0x404040;
    else color2 = color;
    if (left_gap + right_gap > 0.0f) EnemyEffectDrawParallelogramThinEdge(pos, rot, wx, wy, left_gap, right_gap, wm, &tex, color);
    else EnemyEffectDrawBoardThinEdge2(pos, rot, wx, wy, wm, &tex, color, color2);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
