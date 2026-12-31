/* sh4/game/enemy/en_common.c: what every enemy has: its common work, its character, its life from birth to removal, drawing.
   The files of the single kinds call these functions; nothing here decides what an enemy does. How an enemy hangs in the game: the top of enemy.h.

   Most functions only read or set one field of EnemyObjCommonWork. Before the others it helps to know:
   - Its common work, its character and its own data lie in its object's memory of 1 KB (sfObj.fwork), which is handed out in order and never given
     back one by one.
   - The place others aim at (EnemyObjTargetPos) follows its middle, a point at a height of its own, or the floor under its move part
     (ENEMY_FLAG_TARGET_IS_...), or stays where EnemyObjSetTargetPos has put it. */
#include "enemy.h"
#include "sg_terender.h"

static void EnemyObjCalcCharaCenterPos(sfObj *obj);
static void EnemyObjCalcCharaTargetPos(sfObj *obj);

/* ---------------------------------------------------------------- construction */

/* Gives a new object its common work. The Construct function of each kind calls it before anything that needs that work */
// XBOX 0x00061470 PC 0x0045ca70
void EnemyObjConstruct(sfObj *obj, EnemyKind kind)
{
    EnemyObjCommonWork *adr = EnemyObjWorkAllocateDirectAlign16(obj, sizeof(EnemyObjCommonWork));

    obj->work_pt0 = (sfWork *)adr;
    sgQzero(adr, sizeof(EnemyObjCommonWork));
    adr->chara_scale = 1.0f;
    EnemyObjSetKind(obj, kind);
    if (EnemyObjFixingID(obj)) EnemyObjSetID(obj, EnemyObjFixingID(obj));       /* an id fixed in the table: that of a ghost, the
                                                   same in all its scenes, or of some enemies in the water prison */
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NOENTRY);
    EnemyObjSetAnimeNum(obj, ANIME_NONE);
    EnemyObjFlagSet(obj, ENEMY_FLAG_TARGET_IS_CENTER);
    EnemyObjFlagReset(obj, ENEMY_FLAG_TARGET_IS_CENTER_V);
    EnemyObjFlagReset(obj, ENEMY_FLAG_TARGET_IS_MOVEPART);
    EnemyObjResetSoundNumber(obj);
    sgVu0SendMicroCode();
}

// XBOX 0x00062a40 PC 0x0045e110
void EnemyObjCharaConstruct(sfObj *obj, int model_type, int tex_type)
{
    sfCharacter *chara;
    EnemyKind kind;
    void *modeldata, *texdata, *shadowdata;

    kind = EnemyObjKind(obj);
    chara = EnemyObjWorkAllocateDirectAlign16(obj, sizeof(sfCharacter));
    EnemyObjSetChara(obj, chara);
    modeldata = EnemyModelDataAddress(kind, model_type);
    texdata = EnemyModelTextureDataAddress(kind, tex_type);
    shadowdata = EnemyModelShadowDataAddress(kind, model_type);
    sfCharacterConstruct(chara, modeldata, texdata);
    EnemyObjSetModelData(obj, modeldata);
    EnemyObjSetTexData(obj, texdata);
    if (EnemyMayShowShadowInScene(kind)) sfCharacterSetShadowModel(chara, shadowdata);
    if (obj->scene_work) {
        EnemyObjCharaSetDefaultPos(obj);
        EnemyObjSetPlayerDistance(obj, EnemyMeasureTargetDist(EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER), EnemyObjCharaPos(obj)));
    }
}

// XBOX 0x00061560 PC 0x0045cb50
void EnemyObjCharaConstructDirect(sfObj *obj, void *modeldata, void *texdata, void *shadowdata)
{
    sfCharacter *chara = EnemyObjWorkAllocateDirectAlign16(obj, sizeof(sfCharacter));

    EnemyObjSetChara(obj, chara);
    sfCharacterConstruct(chara, modeldata, texdata);
    EnemyObjSetModelData(obj, modeldata);
    EnemyObjSetTexData(obj, texdata);
    sfCharacterSetShadowModel(chara, shadowdata);
}

// XBOX 0x00062900 PC 0x0045dfe0
void EnemyObjCharaSetDefaultPos(sfObj *obj)
{
    sfCharacter *chara = EnemyObjChara(obj);
    GameObjEnemyData *pse;
    sgVec4 pos, rot;

    pse = GameObjGetWorkEnemy(obj);
    if (!IS_NULL(pse)) {
        pos[0] = pse->x;
        pos[1] = pse->y;
        pos[2] = pse->z;
        pos[3] = 0.0f;
        if (pos[1] >= 65536.0f) pos[1] = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER)[1];     /* that high means: at the player's height */
        sgQuatFromAxisAngle(rot, sg_vector_unit_y, pse->rot);
        sfCharacterSetTrans(chara, pos);
        sfCharacterSetRot(chara, rot);
        EnemyObjCalcCharaCenterPos(obj);
    }
}

/* gives a living enemy another body */
// XBOX 0x00062150 PC 0x0045d7e0
void EnemyObjCharaChange(sfObj *obj, int model_type, int tex_type, int base_anime)
{
    sfCharacter *chara;
    sgVec4 pos, rot;
    EnemyKind kind;
    void *modeldata, *texdata, *shadowdata;

    kind = EnemyObjKind(obj);
    chara = EnemyObjChara(obj);
    sfCharacterGetTrans(chara, pos);
    sfCharacterGetRot(chara, rot);
    EnemyClBackupBoneNumber(obj);
    EnemyAnimeDestruct(obj);
    sfCharacterDestruct(chara);
    modeldata = EnemyModelDataAddress(kind, model_type);
    texdata = EnemyModelTextureDataAddress(kind, tex_type);
    sfCharacterConstruct(chara, modeldata, texdata);
    EnemyObjSetModelData(obj, modeldata);
    EnemyObjSetTexData(obj, texdata);
    shadowdata = EnemyModelShadowDataAddress(kind, model_type);
    if (EnemyMayShowShadowInScene(kind)) sfCharacterSetShadowModel(chara, shadowdata);
    if (base_anime >= 0) EnemyAnimeConstruct(obj, base_anime);
    EnemyClRestoreBoneNumber(obj);
    sfCharacterSetTrans(chara, pos);
    sfCharacterSetRot(chara, rot);
}

// XBOX 0x00062250 PC 0x0045d8f0
void EnemyObjChangeShadow(sfObj *obj, int model_type)
{
    sfCharacter *chara;
    EnemyKind kind;
    void *shadowdata;

    kind = EnemyObjKind(obj);
    chara = EnemyObjChara(obj);
    shadowdata = EnemyModelShadowDataAddress(kind, model_type);
    if (EnemyMayShowShadowInScene(kind)) sfCharacterSetShadowModel(chara, shadowdata);
}

// XBOX 0x000622b0 PC 0x0045d950
void EnemyObjEraseShadow(sfObj *obj) { sfCharacterSetShadowModel(EnemyObjChara(obj), 0); }

// XBOX 0x000622f0 PC 0x0045d990
void EnemyObjDisplayShadow(sfObj *obj, int model_type)
{
    void *shadowdata = EnemyModelShadowDataAddress(EnemyObjKind(obj), model_type);
    if (EnemyMayShowShadowInScene(EnemyObjKind(obj))) sfCharacterSetShadowModel(EnemyObjChara(obj), shadowdata);
}

// XBOX 0x00060050 PC 0x0045b4a0
void EnemyObjSetThread(sfObj *obj) { sfObjSetThread(obj, GAME_THREAD_ENEMY); }

/* ---------------------------------------------------------------- what the scene says about this enemy */

// XBOX 0x00060060 PC 0x0045b4b0
EnemyFirstStatus EnemyObjFirstStatus(sfObj *obj)
{
    GameObjEnemyData *pse = GameObjGetWorkEnemy(obj);
    if (IS_NULL(pse)) return ENEMY_STATUS_NORMAL;
    return pse->ini;
}

// XBOX 0x00060080 PC 0x0045b4d0
void EnemyObjGetDefaultPos(sfObj *obj, float *pos)
{
    GameObjEnemyData *pse = GameObjGetWorkEnemy(obj);

    if (IS_NULL(pse)) {
        sgVectorClear(pos);
    } else {
        pos[0] = pse->x;
        pos[1] = pse->y;
        pos[2] = pse->z;
        pos[3] = 0.0f;
    }
}

// XBOX 0x000600c0 PC 0x0045b520
int EnemyObjType(sfObj *obj)
{
    GameObjEnemyData *pse = GameObjGetWorkEnemy(obj);
    if (IS_NULL(pse)) return 0;
    return (pse->ini >> 8) & 15;
}

// XBOX 0x000600f0 PC 0x0045b550
int EnemyObjType2(sfObj *obj)
{
    GameObjEnemyData *pse = GameObjGetWorkEnemy(obj);
    if (IS_NULL(pse)) return 0;
    return (pse->ini >> 12) & 15;
}

// XBOX 0x00060120 PC 0x0045b580
int EnemyObjAppearLevel(sfObj *obj)
{
    GameObjEnemyData *pse = GameObjGetWorkEnemy(obj);
    if (IS_NULL(pse)) return 0;
    return pse->dif;
}

// XBOX 0x00060140 PC 0x0045b5a0
int EnemyObjFlagCheckData(sfObj *obj)
{
    GameObjEnemyData *pse = GameObjGetWorkEnemy(obj);
    if (IS_NULL(pse)) return 0;
    return pse->flagcheck;
}

// XBOX 0x00060160 PC 0x0045b5c0
int EnemyObjFlagOffCheckData(sfObj *obj)
{
    GameObjEnemyData *pse = GameObjGetWorkEnemy(obj);
    if (IS_NULL(pse)) return 0;
    return pse->flagoffcheck;
}

/* ---------------------------------------------------------------- the enemy's step and the fields of its common work */

// XBOX 0x00060180 PC 0x0045b5e0
int EnemyObjStep(sfObj *obj) { return obj->step; }
// XBOX 0x00060190 PC 0x0045b5f0
void EnemyObjSetStep(sfObj *obj, int step) { obj->step = step; obj->step_s = 0; }
// XBOX 0x000601b0 PC 0x0045b610
int EnemyObjSubStep(sfObj *obj) { return obj->step_s; }
// XBOX 0x000601c0 PC 0x0045b620
void EnemyObjSetSubStep(sfObj *obj, int sub_step) { obj->step_s = sub_step; }
// XBOX 0x000601e0 PC 0x0045b640
void EnemyObjNextSubStep(sfObj *obj) { obj->step_s++; }
// XBOX 0x000601f0 PC 0x0045b650
void EnemyObjPrevSubStep(sfObj *obj) { obj->step_s--; }

// XBOX 0x00060200 PC 0x0045b660
int EnemyObjIsCommonWorkExistence(sfObj *obj)
{
    int kind;
    if (!obj) return 0;
    kind = (short)obj->kind;
    if (kind > ENEMY_KIND_NOTHING && kind < ENEMY_KIND_MAX && obj->work_pt0) return 1;
    return 0;
}

// XBOX 0x00060230 PC 0x0045b690
void *EnemyObjWork(sfObj *obj) { return ENEMY_WORK(obj)->work; }
void EnemyObjSetWork(sfObj *obj, void *pw) { ENEMY_WORK(obj)->work = pw; }
// XBOX 0x00060240 PC 0x0045b6a0
void *EnemyObjGhostCommonWork(sfObj *obj) { return ENEMY_WORK(obj)->ghost_common_work; }
// XBOX 0x00060250 PC 0x0045b6b0
void EnemyObjSetGhostCommonWork(sfObj *obj, void *pw) { ENEMY_WORK(obj)->ghost_common_work = pw; }

// XBOX 0x00060270 PC 0x0045b6d0
u32 EnemyObjID(sfObj *obj)
{
    GameObjEnemyData *pse = GameObjGetWorkEnemy(obj);
    if (IS_NULL(pse)) return 0;
    return pse->id;
}

void EnemyObjSetID(sfObj *obj, u32 eid)
{
    GameObjEnemyData *pse = GameObjGetWorkEnemy(obj);
    if (!IS_NULL(pse)) pse->id = eid;
}

u32 EnemyObjFixingID(sfObj *obj)
{
    GameObjEnemyData *pse = GameObjGetWorkEnemy(obj);
    if (IS_NULL(pse)) return 0;
    return pse->id2;
}

// XBOX 0x00060290 PC 0x0045b6f0
int EnemyObjSerial(sfObj *obj)
{
    GameObjEnemyData *pse = GameObjGetWorkEnemy(obj);
    if (IS_NULL(pse)) return 0;
    return pse->serial;
}

// XBOX 0x000602b0 PC 0x0045b710
EnemyKind EnemyObjKind(sfObj *obj) { return ENEMY_WORK(obj)->kind; }
void EnemyObjSetKind(sfObj *obj, EnemyKind ekind) { ENEMY_WORK(obj)->kind = ekind; obj->kind = ekind; }
// XBOX 0x000602c0 PC 0x0045b720
int EnemyObjParameterType(sfObj *obj) { return ENEMY_WORK(obj)->param_type; }
// XBOX 0x000602d0 PC 0x0045b730
void EnemyObjSetParameterType(sfObj *obj, int type) { ENEMY_WORK(obj)->param_type = type; }

// XBOX 0x000615c0 PC 0x0045cbb0
sfCharacter *EnemyObjChara(sfObj *obj)
{
    int kind = (short)obj->kind;
    if (kind > ENEMY_KIND_NOTHING && kind < ENEMY_KIND_MAX) return ENEMY_WORK(obj)->chara;
    return EnemySubObjCharacter(obj);
}

// XBOX 0x000602f0 PC 0x0045b750
void EnemyObjSetChara(sfObj *obj, sfCharacter *ch) { ENEMY_WORK(obj)->chara = ch; }
// XBOX 0x000615f0 PC 0x0045cbe0
void *EnemyObjCharaModel(sfObj *obj) { return &EnemyObjChara(obj)->model_work; }
// XBOX 0x00061620 PC 0x0045cc10
void *EnemyObjCharaAnime(sfObj *obj) { return sfCharacterAnime(EnemyObjChara(obj)); }
// XBOX 0x00060310 PC 0x0045b770
sfObj *EnemyObjNext(sfObj *obj) { return ENEMY_WORK(obj)->nextobj; }
// XBOX 0x00060320 PC 0x0045b780
void EnemyObjSetNext(sfObj *obj, sfObj *next) { ENEMY_WORK(obj)->nextobj = next; }
// XBOX 0x00060340 PC 0x0045b7a0
void *EnemyObjBattleData(sfObj *obj) { return ENEMY_WORK(obj)->battle; }
// XBOX 0x00060350 PC 0x0045b7b0
void EnemyObjSetBattleData(sfObj *obj, void *pbtl) { ENEMY_WORK(obj)->battle = pbtl; }
// XBOX 0x00060370 PC 0x0045b7d0
void *EnemyObjCollisionData(sfObj *obj) { return ENEMY_WORK(obj)->collision; }
// XBOX 0x00060380 PC 0x0045b7e0
void EnemyObjSetCollisionData(sfObj *obj, void *pcol) { ENEMY_WORK(obj)->collision = pcol; }
// XBOX 0x000603a0 PC 0x0045b800
void *EnemyObjModelData(sfObj *obj) { return ENEMY_WORK(obj)->model_data; }
void EnemyObjSetModelData(sfObj *obj, void *modeldata) { ENEMY_WORK(obj)->model_data = modeldata; }
// XBOX 0x000603c0 PC 0x0045b820
void *EnemyObjTexData(sfObj *obj) { return ENEMY_WORK(obj)->tex_data; }
void EnemyObjSetTexData(sfObj *obj, void *texdata) { ENEMY_WORK(obj)->tex_data = texdata; }
// XBOX 0x000603e0 PC 0x0045b840
EnemyCondition EnemyObjCondition(sfObj *obj) { return ENEMY_WORK(obj)->condition; }
// XBOX 0x000603f0 PC 0x0045b850
void EnemyObjSetCondition(sfObj *obj, EnemyCondition cond) { ENEMY_WORK(obj)->condition = cond; }
// XBOX 0x00060410 PC 0x0045b870
int EnemyObjMode(sfObj *obj) { return ENEMY_WORK(obj)->mode; }
// XBOX 0x00060420 PC 0x0045b880
void EnemyObjSetMode(sfObj *obj, int m) { ENEMY_WORK(obj)->mode = m; }
// XBOX 0x00060440 PC 0x0045b8a0
int EnemyObjAnimeNum(sfObj *obj) { return ENEMY_WORK(obj)->anime; }
// XBOX 0x00060450 PC 0x0045b8b0
void EnemyObjSetAnimeNum(sfObj *obj, int anm) { ENEMY_WORK(obj)->anime = anm; }
// XBOX 0x00060470 PC 0x0045b8d0
void *EnemyObjAnimeWork(sfObj *obj) { return ENEMY_WORK(obj)->anime_work; }
// XBOX 0x00060480 PC 0x0045b8e0
void EnemyObjSetAnimeWork(sfObj *obj, void *aw) { ENEMY_WORK(obj)->anime_work = aw; }
// XBOX 0x000604a0 PC 0x0045b900
int EnemyObjFlagCheck(sfObj *obj, EnemyFlag flag) { return (ENEMY_WORK(obj)->flags & (1 << flag)) != 0; }
// XBOX 0x000604d0 PC 0x0045b930
void EnemyObjFlagSet(sfObj *obj, EnemyFlag flag) { ENEMY_WORK(obj)->flags |= 1 << flag; }
// XBOX 0x000604f0 PC 0x0045b950
void EnemyObjFlagReset(sfObj *obj, EnemyFlag flag) { ENEMY_WORK(obj)->flags &= ~(1 << flag); }

// XBOX 0x00060510 PC 0x0045b970
float EnemyObjCharaScale(sfObj *obj) { return ENEMY_WORK(obj)->chara_scale; }

// XBOX 0x00060520 PC 0x0045b980
void EnemyObjSetCharaScale(sfObj *obj, float scale)
{
    ENEMY_WORK(obj)->chara_scale = scale;
    if (scale != 1.0f) EnemyObjFlagSet(obj, ENEMY_FLAG_SCALE_ENABLE);
    else EnemyObjFlagReset(obj, ENEMY_FLAG_SCALE_ENABLE);
    EnemyAnimeChangeAllScale(obj, scale);
}

// XBOX 0x00060570 PC 0x0045b9d0
float EnemyObjCenterHeight(sfObj *obj) { return ENEMY_WORK(obj)->center_height; }

// XBOX 0x000629c0 PC 0x0045e0a0
void EnemyObjSetCenterHeight(sfObj *obj, float height)
{
    ENEMY_WORK(obj)->center_height = height;
    EnemyObjCalcCharaCenterPos(obj);
    if (EnemyObjFlagCheck(obj, ENEMY_FLAG_TARGET_IS_CENTER) && !EnemyObjFlagCheck(obj, ENEMY_FLAG_TARGET_IS_CENTER_V)) {
        ENEMY_WORK(obj)->target_height = EnemyObjCenterHeight(obj);
    }
}

// XBOX 0x00060580 PC 0x0045b9e0
float EnemyObjTargetHeight(sfObj *obj) { return ENEMY_WORK(obj)->target_height; }

// XBOX 0x00062a00 PC 0x0045e0d0
void EnemyObjSetTargetHeight(sfObj *obj, float height)
{
    ENEMY_WORK(obj)->target_height = height;
    EnemyObjFlagSet(obj, ENEMY_FLAG_TARGET_IS_CENTER);
    EnemyObjFlagSet(obj, ENEMY_FLAG_TARGET_IS_CENTER_V);
    EnemyObjFlagReset(obj, ENEMY_FLAG_TARGET_IS_MOVEPART);
    EnemyObjCalcCharaTargetPos(obj);
}

// XBOX 0x00060590 PC 0x0045b9f0
float EnemyObjFloatHeight(sfObj *obj) { return ENEMY_WORK(obj)->float_height; }
// XBOX 0x000605a0 PC 0x0045ba00
void EnemyObjSetFloatHeight(sfObj *obj, float height) { ENEMY_WORK(obj)->float_height = height; }
// XBOX 0x000605c0 PC 0x0045ba20
float EnemyObjPlayerDistance(sfObj *obj) { return ENEMY_WORK(obj)->p_dist; }
void EnemyObjSetPlayerDistance(sfObj *obj, float dist) { ENEMY_WORK(obj)->p_dist = dist; }

// XBOX 0x000605d0 PC 0x0045ba30
void EnemyObjSetSoundNumber(sfObj *obj, int sd_no, int sd_slot)
{
    ENEMY_WORK(obj)->sound_no = sd_no;
    ENEMY_WORK(obj)->sound_slot = sd_slot;
    ENEMY_WORK(obj)->sound_past_time = 0.0f;
}

void EnemyObjResetSoundNumber(sfObj *obj)
{
    ENEMY_WORK(obj)->sound_no = 0;
    ENEMY_WORK(obj)->sound_slot = -1;
    ENEMY_WORK(obj)->sound_past_time = 0.0f;
}

void EnemyObjSoundTimeProgress(sfObj *obj)
{
    float time;
    time = EnemyObjSoundPastTime(obj);
    time += EnemySecondPerFrame();
    ENEMY_WORK(obj)->sound_past_time = time;
}

// XBOX 0x00060600 PC 0x0045ba60
int EnemyObjSoundNumber(sfObj *obj) { return ENEMY_WORK(obj)->sound_no; }
// XBOX 0x00060610 PC 0x0045ba70
int EnemyObjSoundSlot(sfObj *obj) { return ENEMY_WORK(obj)->sound_slot; }
// XBOX 0x00060620 PC 0x0045ba80
float EnemyObjSoundPastTime(sfObj *obj) { return ENEMY_WORK(obj)->sound_past_time; }
// XBOX 0x00060630 PC 0x0045ba90
void EnemyObjSetLeaveTime(sfObj *obj, float time) { ENEMY_WORK(obj)->leave_time = time; }
// XBOX 0x00060650 PC 0x0045bab0
float EnemyObjLeaveTime(sfObj *obj) { return ENEMY_WORK(obj)->leave_time; }

/* ---------------------------------------------------------------- alive, dying, dead */

// XBOX 0x00060670 PC 0x0045bad0
int EnemyObjIsExistence(sfObj *obj)
{
    int r = 0;

    if (!GameObjGetExistence(obj) || !EnemyObjIsCommonWorkExistence(obj) || obj->func == GameObjDestruct) return 0;
    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_NORMAL:
    case ENEMY_CONDITION_CAUTION:
    case ENEMY_CONDITION_CHASE:
    case ENEMY_CONDITION_ESCAPE:
    case ENEMY_CONDITION_BATTLE:
    case ENEMY_CONDITION_SEIZE:
    case ENEMY_CONDITION_INVINCIBLE:
    case ENEMY_CONDITION_RISE:
    case ENEMY_CONDITION_DAMAGE:
    case ENEMY_CONDITION_DYING:
        r = 1;
    }
    return r;
}

// XBOX 0x000606d0 PC 0x0045bb30
int EnemySubObjIsExistence(sfObj *obj)
{
    if (!GameObjGetExistence(obj) || obj->func == GameObjDestruct) return 0;
    return 1;
}

// XBOX 0x00060700 PC 0x0045bb60
int EnemyIsDying(sfObj *obj)
{
    if (!GameObjGetExistence(obj)) return 0;
    return EnemyObjCondition(obj) == ENEMY_CONDITION_DYING;
}

// XBOX 0x00060730 PC 0x0045bb90
int EnemyIsDead(sfObj *obj)
{
    int r = 0;

    if (!GameObjGetExistence(obj)) return 1;
    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_DYING:
        if (EnemyObjBattleData(obj) && EnemyBattleHP(obj) <= 0.0f) r = 1;
        break;
    case ENEMY_CONDITION_DEAD:
        r = 1;
        break;
    }
    return r;
}

static EnemyObjHook *EnemyObjDestructHookTop(sfObj *obj) { return ENEMY_WORK(obj)->destruct_hook; }
static EnemyObjHook *EnemyObjAnimeChangeHookTop(sfObj *obj) { return ENEMY_WORK(obj)->animechange_hook; }
static void EnemyObjSetAnimeChangeHookTop(sfObj *obj, EnemyObjHook *hook) { ENEMY_WORK(obj)->animechange_hook = hook; }
static EnemyObjHook2 *EnemyObjAnimeChangeHook2Top(sfObj *obj) { return ENEMY_WORK(obj)->animechange_hook2; }
static void EnemyObjSetAnimeChangeHook2Top(sfObj *obj, EnemyObjHook2 *hook) { ENEMY_WORK(obj)->animechange_hook2 = hook; }
static EnemyObjHook *EnemyObjAnimeUpdateHookTop(sfObj *obj) { return ENEMY_WORK(obj)->animeupdate_hook; }
static void EnemyObjSetAnimeUpdateHookTop(sfObj *obj, EnemyObjHook *hook) { ENEMY_WORK(obj)->animeupdate_hook = hook; }

/* For the functions that change the step when something happens (en_eventdrive.c), so that only one of them does in a frame. Returns 1 if the
   step has been changed already; otherwise it notes the change and returns 0. */
// XBOX 0x00060790 PC 0x0045bbf0
int EnemyObjCheckAndSetStepChangeFlag(sfObj *obj)
{
    if (EnemyObjFlagCheck(obj, ENEMY_FLAG_STEP_CHANGE)) return 1;
    EnemyObjFlagSet(obj, ENEMY_FLAG_STEP_CHANGE);
    return 0;
}

/* The part of the removal that all kinds share: skeleton, character, battle data and collision go, and the enemy leaves the list of the scene.
   The Destruct functions of the kinds call it. */
// XBOX 0x00061660 PC 0x0045cc50
void EnemyObjDestruct(sfObj *obj)
{
    EnemyObjHook *hook, *nhook;

    if (!obj || !obj->work_pt0) return;
    hook = EnemyObjDestructHookTop(obj);        /* always 0: nothing ever enters a destruct hook */
    while (hook) {
        nhook = hook->next;
        hook->func(obj);
        hook = nhook;
    }
    EnemyObjSetAnimeChangeHookTop(obj, 0);
    EnemyObjSetAnimeChangeHook2Top(obj, 0);
    EnemyObjSetAnimeUpdateHookTop(obj, 0);
    if (EnemyObjChara(obj)) {
        EnemyAnimeDestruct(obj);
        sfCharacterDestruct(EnemyObjChara(obj));
    }
    if (EnemyObjBattleData(obj)) EnemyBattleDataDestruct(obj);
    if (EnemyObjCollisionData(obj)) EnemyClDestruct(obj);
    EnemyControlLeave(obj);
    EnemyCommunicationAnnulSameObj(obj);
}

/* Removes the enemy now, without calling the Destruct function of its kind: for a Construct function that gives up before the kind's own data
   exists */
// XBOX 0x00061760 PC 0x0045cd50
void EnemyObjCommitSuicideDirect(sfObj *obj)
{
    GameObjSetDestructor(obj, EnemyObjDestruct);
    GameObjDestruct(obj);
}

/* Removes it when its turn comes next, in the ordinary way */
// XBOX 0x00066760 PC 0x00462510
void EnemyObjCommitSuicide(sfObj *obj) { obj->func = GameObjDestruct; }

/* ---------------------------------------------------------------- hooks: functions that en_anime.c calls. AnimeChange: the character has changed
   to another skeleton, as it does when one animation blends into the next. AnimeUpdate: the pose has been calculated again */

// XBOX 0x00061780 PC 0x0045cd70
EnemyObjHook *EnemyObjHookWorkAllocate(sfObj *obj) { return EnemyObjWorkAllocateDirect(obj, sizeof(EnemyObjHook)); }
// XBOX 0x00061790 PC 0x0045cd80
EnemyObjHook2 *EnemyObjHook2WorkAllocate(sfObj *obj) { return EnemyObjWorkAllocateDirect(obj, sizeof(EnemyObjHook2)); }

// XBOX 0x000607b0 PC 0x0045bc10
void EnemyObjEntryAnimeChangeHook(sfObj *obj, EnemyObjHook *hook, void (*func)(sfObj *))
{
    hook->func = func;
    hook->next = EnemyObjAnimeChangeHookTop(obj);
    EnemyObjSetAnimeChangeHookTop(obj, hook);
}

// XBOX 0x000607e0 PC 0x0045bc40
void EnemyObjLeaveAnimeChangeHook(sfObj *obj, EnemyObjHook *hook)
{
    EnemyObjHook *thook;

    if (!hook) return;
    thook = EnemyObjAnimeChangeHookTop(obj);
    if (!thook) return;
    if (thook == hook) {
        EnemyObjSetAnimeChangeHookTop(obj, hook->next);
        return;
    }
    while (thook->next) {
        if (thook->next == hook) {
            thook->next = hook->next;
            return;
        }
        thook = thook->next;
    }
}

// XBOX 0x00060830 PC 0x0045bc90
void EnemyObjCallAnimeChangeHook(sfObj *obj)
{
    EnemyObjHook *hook, *nhook;

    hook = EnemyObjAnimeChangeHookTop(obj);
    while (hook) {
        nhook = hook->next;
        hook->func(obj);
        hook = nhook;
    }
}

// XBOX 0x00060860 PC 0x0045bcc0
void EnemyObjEntryAnimeChangeHook2(sfObj *obj, EnemyObjHook2 *hook, void (*func)(void *), void *work)
{
    if (!hook || !func) return;
    hook->func = func;
    hook->work = work;
    hook->next = EnemyObjAnimeChangeHook2Top(obj);
    EnemyObjSetAnimeChangeHook2Top(obj, hook);
}

/* for things that hang on the bones: while these hooks run, EnemyAnimeCheckBones gives them the new bone in place of the old one */
// XBOX 0x000608a0 PC 0x0045bd00
void EnemyObjCallAnimeChangeHook2(sfObj *obj, void *old_anime, void *new_anime)
{
    EnemyObjHook2 *hook, *nhook;

    if (new_anime == old_anime) return;
    EnemyAnimeCheckBonesPre(old_anime, new_anime);
    hook = EnemyObjAnimeChangeHook2Top(obj);
    while (hook) {
        nhook = hook->next;
        hook->func(hook->work);
        hook = nhook;
    }
    EnemyAnimeCheckBonesPost();
}

// XBOX 0x000608f0 PC 0x0045bd50
void EnemyObjEntryAnimeUpdateHook(sfObj *obj, EnemyObjHook *hook, void (*func)(sfObj *))
{
    if (!hook || !func) return;
    hook->func = func;
    hook->next = EnemyObjAnimeUpdateHookTop(obj);
    EnemyObjSetAnimeUpdateHookTop(obj, hook);
}

// XBOX 0x00060930 PC 0x0045bd90
void EnemyObjLeaveAnimeUpdateHook(sfObj *obj, EnemyObjHook *hook)
{
    EnemyObjHook *thook;

    if (!hook) return;
    thook = EnemyObjAnimeUpdateHookTop(obj);
    if (!thook) return;
    if (thook == hook) {
        EnemyObjSetAnimeUpdateHookTop(obj, hook->next);
        return;
    }
    while (thook->next) {
        if (thook->next == hook) {
            thook->next = hook->next;
            return;
        }
        thook = thook->next;
    }
}

// XBOX 0x00060980 PC 0x0045bde0
void EnemyObjCallAnimeUpdateHook(sfObj *obj)
{
    EnemyObjHook *hook, *nhook;

    hook = EnemyObjAnimeUpdateHookTop(obj);
    while (hook) {
        nhook = hook->next;
        hook->func(obj);
        hook = nhook;
    }
}

/* ---------------------------------------------------------------- the object's memory */

// XBOX 0x000609b0 PC 0x0045be10
int EnemyObjWorkRestCheck(sfObj *obj, u32 size)
{
    int rest = sfObjWorkRest(obj);
    return rest >= size;
}

// XBOX 0x000609d0 PC 0x0045be30
void *EnemyObjWorkAllocateDirect(sfObj *obj, u32 size) { return sfObjWorkAllocate(obj, size); }
// XBOX 0x000609e0 PC 0x0045be40
void *EnemyObjWorkAllocateDirectAlign16(sfObj *obj, u32 size) { return sfObjWorkAllocateAlign16(obj, size); }

// XBOX 0x000609f0 PC 0x0045be50
void *EnemyObjWorkAllocate(sfObj *obj, u32 size)
{
    void *adr = EnemyObjWorkAllocateDirect(obj, size);
    EnemyObjSetWork(obj, adr);
    return adr;
}

// XBOX 0x00060a10 PC 0x0045be70
void *EnemyObjWorkAllocateAlign16(sfObj *obj, u32 size)
{
    void *adr = EnemyObjWorkAllocateDirectAlign16(obj, size);
    EnemyObjSetWork(obj, adr);
    return adr;
}

/* ---------------------------------------------------------------- helper objects */

// XBOX 0x00060a30 PC 0x0045be90
sfObj *EnemySubObjAllocate(void)
{
    sfObj *obj = sfObjAllocate();
    if (!obj) return 0;
    sfObjConstruct(obj, sfObjFuncDummy);
    return obj;
}

// XBOX 0x00060a50 PC 0x0045beb0
sfObj *EnemySubObjAllocateWithFunc(void (*func)(sfObj *))
{
    sfObj *obj = sfObjAllocate();
    if (!obj) return 0;
    sfObjConstruct(obj, func);
    return obj;
}

// XBOX 0x00060a70 PC 0x0045bed0
void EnemySubObjDestruct(sfObj *obj) { sfObjDestruct(obj); }
// XBOX 0x00060a80 PC 0x0045bee0
void *EnemySubObjWorkAllocate(sfObj *obj, u32 size) { return obj->work_pt0 = EnemyObjWorkAllocateDirect(obj, size); }
// XBOX 0x00060aa0 PC 0x0045bf00
void *EnemySubObjWorkAllocateAlign16(sfObj *obj, u32 size) { return obj->work_pt0 = EnemyObjWorkAllocateDirectAlign16(obj, size); }
// XBOX 0x00060ac0 PC 0x0045bf20
void *EnemySubObjWork2AllocateAlign16(sfObj *obj, u32 size) { return obj->work_pt1 = EnemyObjWorkAllocateDirectAlign16(obj, size); }

// XBOX 0x00060ae0 PC 0x0045bf40
sfCharacter *EnemySubObjCharacterAllocate(sfObj *obj)
{
    sfCharacter *pc = EnemyObjWorkAllocateDirectAlign16(obj, sizeof(sfCharacter));
    obj->work_pt1 = (sfWork *)pc;
    return pc;
}

// XBOX 0x000d0f00 PC 0x0045bf60
sfCharacter *EnemySubObjCharacter(sfObj *obj) { return (sfCharacter *)obj->work_pt1; }

/* EnemySubObjWorkList: the word behind a piece holds the next piece's address; its highest bit says "in use" */
#define WL_USED 0x80000000
#define WL_NEXT(pwl, s) (*(u32 *)((char *)(pwl) + (s)))

// XBOX 0x00060b00 PC 0x0045bf70
void EnemySubObjWorkListConstruct(EnemySubObjWorkList *psl, u32 size)
{
    psl->work_top = 0;
    psl->obj_top = 0;
    psl->size = (size + 3) & ~3;
}

/* Returns 0 if there is no object left. The piece is not cleared */
// XBOX 0x00060b20 PC 0x0045bf90
void *EnemySubObjWorkListAllocate(EnemySubObjWorkList *psl)
{
    char *pwl, *pwl_last;
    sfObj *obj, *obj_last;
    int i, n;
    u32 *pnext;
    u32 tsize;
    u32 s = psl->size;

    /* a piece that is free again */
    pwl_last = 0;
    pwl = psl->work_top;
    while (pwl) {
        pnext = (u32 *)(pwl + s);
        if (!(*pnext & WL_USED)) {
            *pnext |= WL_USED;
            return pwl;
        }
        pwl_last = pwl;
        pwl = (char *)(*pnext & ~WL_USED);
    }

    /* none: one more object, behind the last one */
    obj_last = 0;
    obj = psl->obj_top;
    while (obj) {
        obj_last = obj;
        obj = (sfObj *)obj->work_pt1;
    }
    obj = EnemySubObjAllocate();
    if (!obj) return 0;
    if (obj_last) obj_last->work_pt1 = (sfWork *)obj;
    else psl->obj_top = obj;
    obj->work_pt1 = 0;

    /* cut all of its memory into pieces, and give out the first */
    tsize = s + 4;
    n = sfObjWorkRest(obj) / tsize;
    pwl = EnemyObjWorkAllocateDirect(obj, n * tsize);
    if (!pwl) return 0;
    if (pwl_last) pnext = (u32 *)(pwl_last + s);
    else pnext = (u32 *)&psl->work_top;
    pwl_last = pwl;
    *pnext |= (u32)pwl;
    for (i = 0; i < n; i++) {
        pnext = (u32 *)(pwl + s);
        pwl += tsize;
        *pnext = (u32)pwl;
    }
    *pnext = 0;
    WL_NEXT(pwl_last, s) |= WL_USED;
    return pwl_last;
}

/* the same, with every piece at a multiple of 16 */
// XBOX 0x00060c20 PC 0x0045c090
void *EnemySubObjWorkListAllocateAlign16(EnemySubObjWorkList *psl)
{
    char *pwl, *pwl_last;
    sfObj *obj, *obj_last;
    int i, n;
    u32 *pnext;
    u32 tsize;
    u32 s = psl->size;

    /* a piece that is free again */
    pwl_last = 0;
    pwl = psl->work_top;
    while (pwl) {
        pnext = (u32 *)(pwl + s);
        if (!(*pnext & WL_USED)) {
            *pnext |= WL_USED;
            return pwl;
        }
        pwl_last = pwl;
        pwl = (char *)(*pnext & ~WL_USED);
    }

    /* none: one more object, behind the last one */
    obj_last = 0;
    obj = psl->obj_top;
    while (obj) {
        obj_last = obj;
        obj = (sfObj *)obj->work_pt1;
    }
    obj = EnemySubObjAllocate();
    if (!obj) return 0;
    if (obj_last) obj_last->work_pt1 = (sfWork *)obj;
    else psl->obj_top = obj;
    obj->work_pt1 = 0;

    /* cut all of its memory into pieces, and give out the first */
    tsize = (s + 4 + 15) & ~15;
    n = sfObjWorkRest(obj) / tsize;
    pwl = EnemyObjWorkAllocateDirectAlign16(obj, n * tsize);
    if (!pwl) return 0;
    if (pwl_last) pnext = (u32 *)(pwl_last + s);
    else pnext = (u32 *)&psl->work_top;
    pwl_last = pwl;
    *pnext |= (u32)pwl;
    for (i = 0; i < n; i++) {
        pnext = (u32 *)(pwl + s);
        pwl += tsize;
        *pnext = (u32)pwl;
    }
    *pnext = 0;
    WL_NEXT(pwl_last, s) |= WL_USED;
    return pwl_last;
}

// XBOX 0x00060d20 PC 0x0045c190
void *EnemySubObjWorkListTop(EnemySubObjWorkList *psl)
{
    char *pwl;
    u32 pnext;
    u32 s;

    pwl = psl->work_top;
    if (!pwl) return 0;
    s = psl->size;
    pnext = WL_NEXT(pwl, s);
    while (!(pnext & WL_USED)) {
        pwl = (char *)pnext;
        if (!pwl) return 0;
        pnext = WL_NEXT(pwl, s);
    }
    return pwl;
}

// XBOX 0x00060d50 PC 0x0045c1c0
void *EnemySubObjWorkListNext(EnemySubObjWorkList *psl, void *pwl)
{
    u32 pnext;
    u32 s;

    if (!pwl) return EnemySubObjWorkListTop(psl);
    s = psl->size;
    pwl = (void *)(WL_NEXT(pwl, s) & ~WL_USED);
    if (!pwl) return 0;
    pnext = WL_NEXT(pwl, s);
    while (!(pnext & WL_USED)) {
        pwl = (void *)pnext;
        if (!pwl) return 0;
        pnext = WL_NEXT(pwl, s);
    }
    return pwl;
}

// XBOX 0x00060db0 PC 0x0045c220
void EnemySubObjWorkListFree(EnemySubObjWorkList *psl, void *pwl)
{
    if (pwl) {
        u32 *pnext = &WL_NEXT(pwl, psl->size);
        *pnext &= ~WL_USED;
    }
}

// XBOX 0x00060dd0 PC 0x0045c240
void EnemySubObjWorkListAllDestruct(EnemySubObjWorkList *psl)
{
    sfObj *obj, *nobj;

    obj = psl->obj_top;
    while (obj) {
        nobj = (sfObj *)obj->work_pt1;
        EnemySubObjDestruct(obj);
        obj = nobj;
    }
    psl->work_top = 0;
    psl->obj_top = 0;
}

/* ---------------------------------------------------------------- making and removing an enemy that is not in the scene's list */

/* Makes an enemy, an effect or a helper object during the game. The parameters are what a scene's table says about an enemy (GameObjEnemyData), and
   the four functions of its kind. Returns 0 if there is no room, or if the constructor has given up. */
// XBOX 0x00060e10 PC 0x0045c280
sfObj *EnemyMakeNewObj(u32 id, int serial, float *pos, float rot, int ini, void (*exec_func)(sfObj *), void (*cnst_func)(sfObj *),
                       void (*dest_func)(sfObj *), void (*rend_func)(sfObj *))
{
    sfObj *obj;
    GameObjEnemyData *swork;

    obj = sfObjAllocate();
    if (!obj) return 0;
    if (!exec_func) exec_func = sfObjFuncDummy;
    sfObjConstruct(obj, exec_func);
    if (!GameObjConstruct(obj, GAME_OBJ_TYPE_ENEMY)) {
        sfObjDestruct(obj);
        return 0;
    }
    GameObjSetConstructor(obj, cnst_func);
    GameObjSetDestructor(obj, dest_func);
    GameObjSetRenderFunc(obj, rend_func);
    swork = GameObjGetWorkEnemy(obj);
    if (IS_NULL(swork)) {
        sfObjDestruct(obj);
        return 0;
    }
    if (!id) id = EnemyManageGetNewID();
    swork->id = id;
    swork->x = pos[0];
    swork->y = pos[1];
    swork->z = pos[2];
    swork->rot = rot;
    swork->ini = ini;
    swork->dif = 0x1f;                          /* at every level of the game */
    GameObjExecuteConstructor(obj);
    if (!GameObjGetExistence(obj) || obj->func == GameObjDestruct) return 0;
    return obj;
}

// XBOX 0x00060ef0 PC 0x0045c360
void EnemyDeleteObj(sfObj *obj) { if (obj) GameObjDestruct(obj); }

/* ---------------------------------------------------------------- places and directions */

// XBOX 0x00062360 PC 0x0045da00
static void EnemyObjCalcCharaCenterPos(sfObj *obj)
{
    sgMat4 mat;
    sgVec4 vec;

    sgVectorClear(vec);
    vec[1] = -EnemyObjCenterHeight(obj);
    sgBoneGetAbsMatrix(EnemyObjGetCharaRoot(obj), mat);
    sgMatrixRotTransVector3(ENEMY_WORK(obj)->center, mat, vec);
    if (EnemyObjFlagCheck(obj, ENEMY_FLAG_TARGET_IS_CENTER_V)) {
        vec[1] = -EnemyObjTargetHeight(obj);
        sgMatrixRotTransVector3(ENEMY_WORK(obj)->target, mat, vec);
    } else if (EnemyObjFlagCheck(obj, ENEMY_FLAG_TARGET_IS_CENTER)) {
        sgVectorCopy(ENEMY_WORK(obj)->target, ENEMY_WORK(obj)->center);
    }
}

// XBOX 0x00062420 PC 0x0045dad0
static void EnemyObjCalcCharaTargetPos(sfObj *obj)
{
    sgMat4 mat;
    sgVec4 vec;

    if (EnemyObjFlagCheck(obj, ENEMY_FLAG_TARGET_IS_CENTER)) {
        sgVectorClear(vec);
        vec[1] = -EnemyObjTargetHeight(obj);
        sgBoneGetAbsMatrix(EnemyObjGetCharaRoot(obj), mat);
        sgMatrixRotTransVector3(ENEMY_WORK(obj)->target, mat, vec);
    }
}

// XBOX 0x000617a0 PC 0x0045cd90
float *EnemyObjCharaPos(sfObj *obj) { return sfCharacterTrans(EnemyObjChara(obj)); }
// XBOX 0x000617e0 PC 0x0045cdd0
void EnemyObjGetCharaPos(sfObj *obj, float *pos) { sfCharacterGetTrans(EnemyObjChara(obj), pos); }
// XBOX 0x00042e40 PC 0x0045c380
float *EnemyObjCharaCenterPos(sfObj *obj) { return ENEMY_WORK(obj)->center; }
// XBOX 0x00060f10 PC 0x0045c390
void EnemyObjGetCharaCenterPos(sfObj *obj, float *pos) { sgVectorCopy(pos, EnemyObjCharaCenterPos(obj)); }
// XBOX 0x00061820 PC 0x0045ce10
float *EnemyObjCharaRot(sfObj *obj) { return sfCharacterRot(EnemyObjChara(obj)); }
// XBOX 0x00061860 PC 0x0045ce50
void EnemyObjGetCharaRot(sfObj *obj, float *rot) { sfCharacterGetRot(EnemyObjChara(obj), rot); }
// XBOX 0x000618a0 PC 0x0045ce90
float EnemyObjCharaAngle(sfObj *obj) { return EnemyQuatToAngle(EnemyObjCharaRot(obj)); }
// XBOX 0x000618f0 PC 0x0045cee0
void EnemyObjSetCharaPos(sfObj *obj, float *pos) { sfCharacterSetTrans(EnemyObjChara(obj), pos); }

// XBOX 0x00061930 PC 0x0045cf20
void EnemyObjSetCharaCenterPos(sfObj *obj, float *pos)
{
    float *rot;
    sgVec4 vec;

    sgVectorCopy(ENEMY_WORK(obj)->center, pos);
    rot = EnemyObjCharaRot(obj);
    EnemyQuatToVectorY(vec, rot);
    sgVector3Scale(vec, vec, EnemyObjCenterHeight(obj));
    sgVector3Add(vec, pos, vec);
    EnemyObjSetCharaPos(obj, vec);
}

// XBOX 0x000624a0 PC 0x0045db60
void EnemyObjSetCharaRot(sfObj *obj, float *rot)
{
    sgVec4 nrot;

    sgQuatNormalize(nrot, rot);
    sfCharacterSetRot(EnemyObjChara(obj), nrot);
    EnemyObjCalcCharaCenterPos(obj);
}

// XBOX 0x000619f0 PC 0x0045d010
void EnemyObjSetCharaRotByCenter(sfObj *obj, float *rot)
{
    sgVec4 center, nrot;

    EnemyObjGetCharaCenterPos(obj, center);
    sgQuatNormalize(nrot, rot);
    sfCharacterSetRot(EnemyObjChara(obj), nrot);
    EnemyObjSetCharaCenterPos(obj, center);
}

// XBOX 0x00060f30 PC 0x0045c3c0
float *EnemyObjTargetPos(sfObj *obj) { return ENEMY_WORK(obj)->target; }
// XBOX 0x00060f40 PC 0x0045c3d0
void EnemyObjGetTargetPos(sfObj *obj, float *pos) { sgVectorCopy(pos, ENEMY_WORK(obj)->target); }

// XBOX 0x00060f60 PC 0x0045c400
void EnemyObjSetTargetPos(sfObj *obj, float *pos)
{
    sgVectorCopy(ENEMY_WORK(obj)->target, pos);
    EnemyObjFlagReset(obj, ENEMY_FLAG_TARGET_IS_CENTER);
    EnemyObjFlagReset(obj, ENEMY_FLAG_TARGET_IS_CENTER_V);
    EnemyObjFlagReset(obj, ENEMY_FLAG_TARGET_IS_MOVEPART);
}

// XBOX 0x00060fb0 PC 0x0045c450
void EnemyObjTargetPosIsCenter(sfObj *obj)
{
    sgVectorCopy(ENEMY_WORK(obj)->target, ENEMY_WORK(obj)->center);
    EnemyObjFlagSet(obj, ENEMY_FLAG_TARGET_IS_CENTER);
    EnemyObjFlagReset(obj, ENEMY_FLAG_TARGET_IS_CENTER_V);
    EnemyObjFlagReset(obj, ENEMY_FLAG_TARGET_IS_MOVEPART);
    ENEMY_WORK(obj)->target_height = EnemyObjCenterHeight(obj);
}

// XBOX 0x00061000 PC 0x0045c4a0
void EnemyObjTargetPosIsMovePart(sfObj *obj, float height)
{
    ENEMY_WORK(obj)->target_height = height;
    EnemyObjFlagReset(obj, ENEMY_FLAG_TARGET_IS_CENTER);
    EnemyObjFlagReset(obj, ENEMY_FLAG_TARGET_IS_CENTER_V);
    EnemyObjFlagSet(obj, ENEMY_FLAG_TARGET_IS_MOVEPART);
}

/* Turns the character so that its back points away from the wall or ceiling where the scene has placed it. status: the enemy's first status. For
   the other places it stays as it is. */
// XBOX 0x00062500 PC 0x0045dbc0
void EnemyObjRotateWithStatus(sfObj *obj, int status)
{
    sgVec4 rot;

    EnemyObjGetCharaRot(obj, rot);
    switch (status & ENEMY_PLACE_MASK) {
    case ENEMY_PLACE_WALL_0:
        sgQuatMul(rot, (float *)en_quat_rot_x_90, rot);
        break;
    case ENEMY_PLACE_WALL_90:
        sgQuatMul(rot, (float *)en_quat_rot_x_90, rot);
        sgQuatMul(rot, (float *)en_quat_rot_y_90, rot);
        break;
    case ENEMY_PLACE_WALL_180:
        sgQuatMul(rot, (float *)en_quat_rot_x_90, rot);
        sgQuatMul(rot, sg_vector_unit_y, rot);              /* as a quaternion: half a turn about y */
        break;
    case ENEMY_PLACE_WALL_270:
        sgQuatMul(rot, (float *)en_quat_rot_x_90, rot);
        sgQuatMul(rot, (float *)en_quat_rot_y_270, rot);
        break;
    case ENEMY_PLACE_CEILING:
        sgQuatMul(rot, sg_vector_unit_z, rot);              /* half a turn about z */
        break;
    }
    EnemyObjSetCharaRot(obj, rot);
}

/* ---------------------------------------------------------------- the character's bones */

// XBOX 0x00061a60 PC 0x0045d090
sgBone *EnemyObjGetCharaRoot(sfObj *obj) { return &EnemyObjChara(obj)->root; }

// XBOX 0x00061a90 PC 0x0045d0c0
int EnemyObjCharaNBones(sfObj *obj)
{
    sfCharacter *chara = EnemyObjChara(obj);
    return sgTEModelNBones(&chara->model_work);
}

// XBOX 0x00061ad0 PC 0x0045d100
sgBone *EnemyObjGetCharaBone(sfObj *obj, int bone_num)
{
    sfCharacter *chara = EnemyObjChara(obj);
    if (bone_num < 0) return &chara->root;
    return sfCharacterBone(chara, bone_num);
}

// XBOX 0x00061b10 PC 0x0045d140
void EnemyObjGetCharaBonePos(sfObj *obj, int bone_num, float *pos)
{
    sgBone *bone = EnemyObjGetCharaBone(obj, bone_num);
    sgBoneGetAbsTrans(bone, pos);
}

// XBOX 0x00061b60 PC 0x0045d190
void EnemyObjGetCharaBoneRot(sfObj *obj, int bone_num, float *rot)
{
    sgBone *bone = EnemyObjGetCharaBone(obj, bone_num);
    sgBoneGetAbsRot(bone, rot);
}

// XBOX 0x00061bb0 PC 0x0045d1e0
void EnemyObjGetCharaBonePosAndRot(sfObj *obj, int bone_num, float *pos, float *rot)
{
    sgBone *bone = EnemyObjGetCharaBone(obj, bone_num);
    sgBoneGetAbsTrans(bone, pos);
    sgBoneGetAbsRot(bone, rot);
}

/* the bone as the animation being blended in has it */
// XBOX 0x00061c10 PC 0x0045d240
sgBone *EnemyObjGetTargetCharaBone(sfObj *obj, int bone_num)
{
    if (bone_num < 0) return EnemyObjGetCharaRoot(obj);
    return sgAnimeBone(EnemyAnimeTarget(obj), bone_num);
}

int EnemyCheckBoneIsLocal(sgBone *bone) { return (bone->flag & SG_BONE_ABS) == 0; }
// XBOX 0x00061040 PC 0x0045c4d0
int EnemyCheckBoneIsGlobal(sgBone *bone) { return (bone->flag & SG_BONE_LOCAL) == 0; }

// XBOX 0x00061c60 PC 0x0045d290
void EnemyObjCharaBoneRelease(sfObj *obj, int bone_num)
{
    sgBone *bone = EnemyObjGetTargetCharaBone(obj, bone_num);
    EnemyCharaBoneRelease(bone);
}

/* a bone that was held at a place in the world is given back to its parent, without a jump */
// XBOX 0x00061050 PC 0x0045c4e0
void EnemyCharaBoneRelease(sgBone *bone)
{
    sgBone *pbone;
    sgVec4 ppos, pos, vec, prot, rot;

    if (!bone || EnemyCheckBoneIsLocal(bone)) return;
    pbone = sgBoneParent(bone);
    if (!pbone) return;
    sgBoneGetAbsTrans(pbone, ppos);
    sgBoneGetAbsTrans(bone, pos);
    sgBoneGetAbsRot(pbone, prot);
    sgBoneGetAbsRot(bone, rot);
    sgVector3Sub(vec, pos, ppos);
    sgQuatConjugate(prot, prot);
    sgQuatMul(rot, prot, rot);
    sgBoneSetLocalRot(bone, rot);
    sgQuatMulVector(vec, prot, vec);
    sgBoneSetLocalTrans(bone, vec);
}

/* ---------------------------------------------------------------- the camera */

// XBOX 0x00061120 PC 0x0045c5d0
void EnemyGetCameraPos(float *pos) { sgVectorCopy(pos, EnemyCameraPos()); }
// XBOX 0x00061140 PC 0x0045c5f0
void EnemyGetCameraDir(float *dir) { EnemyQuatToVectorZ(dir, EnemyCameraRot()); }
// XBOX 0x00061160 PC 0x0045c610
float EnemyCameraDistance(float *pos) { return EnemyMeasureTargetDist(pos, EnemyCameraPos()); }

/* below 0: dir points toward the camera */
// XBOX 0x00061180 PC 0x0045c630
float EnemyDotVectorWithCameraDir(float *pos, float *dir)
{
    sgVec4 vec;

    sgVector3Sub(vec, pos, EnemyCameraPos());
    return sgVector3Dot(vec, dir);
}

/* ---------------------------------------------------------------- once per frame */

/* Working space for the enemies, in place of the PS2's 16 KB of very fast memory ("scratchpad"). EnemyScratchAllocate (enemy.h) hands it out from
   the start on; from 0x410 on stands what en_packet.c knows about camera and screen (EnemyDrawEnv). */
char pc_scratchpad[0x4000];                             /* ORDER: defined in this file, or in one linked near it (docs/evidence.md) */
int en_scratchpad_used = 0;                             /* units of 16 bytes that are handed out now */

/* Makes the working space ready. The Handle and Destruct functions of the kinds call it first, also the Draw functions that draw something of
   their own, and those of en_external.c. The call of sgMallocInit does nothing, for that is empty. (Its size is wrong too: measured to the end
   of another array, pc_scratchpad2.) */
// XBOX 0x000611b0 PC 0x0045c670
void EnemySystemPrepare(void)
{
    u128 *tadr;

    sgVu0SendMicroCode();
    tadr = (u128 *)(pc_scratchpad + 0x410);
    EnemyDrawEnvSet(tadr);
    tadr += (EnemyDrawEnvSize() + 15) / 16;
    sgMallocInit(0, tadr, pc_scratchpad2 + 0x4000 - (char *)tadr);
    en_scratchpad_used = 0;
}

/* empty in the prototype too */
// XBOX 0x00172250 PC 0x00401000
void EnemySystemPutAway(void) {}

/* What the Handle functions of all kinds call at the beginning of each frame: the distance to Henry, the enemy's middle, the time its sound has
   played, and for a dead enemy out of which a MUSH can grow the time since its death */
// XBOX 0x000626a0 PC 0x0045dd80
void EnemyObjCommonHandle(sfObj *obj)
{
    float *pos, *ppos;
    float t;

    EnemySystemPrepare();
    pos = EnemyObjCharaPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    EnemyObjSetPlayerDistance(obj, EnemyMeasureTargetDist(ppos, pos));
    EnemyClExistPlayer();
    EnemyObjCalcCharaCenterPos(obj);
    EnemyObjFlagReset(obj, ENEMY_FLAG_STEP_CHANGE);
    EnemyObjSoundTimeProgress(obj);
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD && EnemyCanSprout(EnemyObjKind(obj))) {
        t = EnemyObjLeaveTime(obj);
        t += EnemySecondPerFrame();
        EnemyObjSetLeaveTime(obj, t);
    }
}

/* what the Draw functions of the kinds call first; obj is not used */
// XBOX 0x000611b0 PC 0x0045c670
void EnemyObjDrawCommonHandle(sfObj *obj) { EnemySystemPrepare(); }

/* ---------------------------------------------------------------- drawing. The character is handed to the object system, with functions that
   change the drawing state before it and put it back after it. ("Direct": draws it at once.) transparency: 0 solid, 1 invisible. */

/* The state is given as TEST_... and ALPHA_... of sg_texture.h. ALPHA_MIX_FIX mixes the whole character with the picture by one share, 0 to 128,
   which stands in the upper 32 bits. TEST_NEAR_RGB leaves the depth as it was: what is drawn later behind the character is not hidden by it. */

// XBOX 0x00061cc0 PC 0x0045d2f0
void EnemyObjCharaDraw(sfObj *obj)
{
    GameObjEntryCharacter(obj, EnemyObjChara(obj));
    GameObjSetPreRenderFunc(obj, 0);
    GameObjSetPostRenderFunc(obj, 0);
}

// XBOX 0x000611f0 PC 0x0045c6b0
static void normal_normalize(sfObj *obj) { sgTERenderStateSetNormalNormalize(1); }

// XBOX 0x00061d10 PC 0x0045d340
void EnemyObjCharaDrawNormalNormalize(sfObj *obj)
{
    GameObjEntryCharacter(obj, EnemyObjChara(obj));
    GameObjSetPreRenderFunc(obj, normal_normalize);
    GameObjSetPostRenderFunc(obj, 0);
}

// XBOX 0x00061200 PC 0x0045c6c0
static void no_update_zbuffer_pre(sfObj *obj) { sgTERenderStateSetGS_TEST(TEST_NEAR_RGB); }
// XBOX 0x00061210 PC 0x0045c6d0
static void no_update_zbuffer_post(sfObj *obj) { sgTERenderStateResetGS_TEST(); }

// XBOX 0x00061d60 PC 0x0045d390
void EnemyObjCharaDrawNoUpdateZBuffer(sfObj *obj)
{
    GameObjEntryCharacter(obj, EnemyObjChara(obj));
    GameObjSetPreRenderFunc(obj, no_update_zbuffer_pre);
    GameObjSetPostRenderFunc(obj, no_update_zbuffer_post);
}

// XBOX 0x00061220 PC 0x0045c6e0
void EnemyObjCharaErase(sfObj *obj)
{
    GameObjEntryCharacter(obj, 0);
    GameObjSetPreRenderFunc(obj, 0);
    GameObjSetPostRenderFunc(obj, 0);
}

// XBOX 0x00061250 PC 0x0045c710
static void set_transparency(sfObj *obj)
{
    float t = ENEMY_WORK(obj)->draw_transparency;
    int a = ftoi(128.0f * (1.0f - t));
    sgTERenderStateSetGS_ALPHA(((u64)a << 32) | ALPHA_MIX_FIX);
    sgTERenderStateSetGS_TEST(TEST_NEAR_RGB);
}

/* NN ("normal normalize"): the same with normals brought to length 1. Nothing reads that setting, so it makes no difference */
// XBOX 0x000612b0 PC 0x0045c7a0
static void set_transparency_nn(sfObj *obj)
{
    float t = ENEMY_WORK(obj)->draw_transparency;
    int a = ftoi(128.0f * (1.0f - t));

    sgTERenderStateSetGS_ALPHA(((u64)a << 32) | ALPHA_MIX_FIX);
    sgTERenderStateSetGS_TEST(TEST_NEAR_RGB);
    sgTERenderStateSetNormalNormalize(1);
}

/* the character's colors are taken off the picture behind it (the hair of PICKGIRL) */
// XBOX 0x0010aa30 PC 0x0045c840 (here the linker kept only the copy of another file, demo_event_sb.c's)
static void set_reverse(sfObj *obj)
{
    sgTERenderStateSetGS_ALPHA(ALPHA_SUB);
    sgTERenderStateSetGS_TEST(TEST_NEAR_RGB);
}

// XBOX 0x00061320 PC 0x0045c860
static void set_zbuffer(sfObj *obj) { sgTERenderStateSetGS_TEST(TEST_NEAR_Z_ONLY); }

// XBOX 0x00108c80 PC 0x00507240 (the linker kept only the copy of another file: here demo_event_ep.c's, on the PC demo_event_bd.c's)
static void reset_transparency(sfObj *obj)
{
    sgTERenderStateResetGS_ALPHA();
    sgTERenderStateResetGS_TEST();
}

// XBOX 0x00061db0 PC 0x0045d3e0
void EnemyObjCharaDrawTransparency(sfObj *obj, float transparency)
{
    if (transparency >= 1.0f) GameObjEntryCharacter(obj, 0);
    else GameObjEntryCharacter(obj, EnemyObjChara(obj));
    if (transparency <= 0.0f || transparency >= 1.0f) {
        GameObjSetPreRenderFunc(obj, 0);
        GameObjSetPostRenderFunc(obj, 0);
    } else {
        ENEMY_WORK(obj)->draw_transparency = transparency;
        GameObjSetPreRenderFunc(obj, set_transparency);
        GameObjSetPostRenderFunc(obj, reset_transparency);
    }
}

// XBOX 0x00061e50 PC 0x0045d490
void EnemyObjCharaDrawTransparencyNN(sfObj *obj, float transparency)
{
    if (transparency >= 1.0f) GameObjEntryCharacter(obj, 0);
    else GameObjEntryCharacter(obj, EnemyObjChara(obj));
    if (transparency <= 0.0f || transparency >= 1.0f) {
        GameObjSetPreRenderFunc(obj, normal_normalize);
        GameObjSetPostRenderFunc(obj, 0);
    } else {
        ENEMY_WORK(obj)->draw_transparency = transparency;
        GameObjSetPreRenderFunc(obj, set_transparency_nn);
        GameObjSetPostRenderFunc(obj, reset_transparency);
    }
}

// XBOX 0x00061ef0 PC 0x0045d540
void EnemyObjCharaDrawReverse(sfObj *obj)
{
    GameObjEntryCharacter(obj, EnemyObjChara(obj));
    GameObjSetPreRenderFunc(obj, set_reverse);
    GameObjSetPostRenderFunc(obj, reset_transparency);
}

// XBOX 0x00061f40 PC 0x0045d590
void EnemyObjCharaDrawZBufferOnly(sfObj *obj)
{
    GameObjEntryCharacter(obj, EnemyObjChara(obj));
    GameObjSetPreRenderFunc(obj, set_zbuffer);
    GameObjSetPostRenderFunc(obj, reset_transparency);
}

void EnemyCharaDrawDirect(sfCharacter *chara) { sfCharacterDraw(chara); }

// XBOX 0x00061330 PC 0x0045c870
void EnemyCharaDrawDirectNN(sfCharacter *chara)
{
    sgTERenderStateSetNormalNormalize(1);
    sfCharacterDraw(chara);
}

// XBOX 0x00061340 PC 0x0045c880
void EnemyCharaDrawDirectTransparency(sfCharacter *chara, float transparency)
{
    int a;

    if (transparency <= 0.0f) {
        sfCharacterDraw(chara);
    } else if (transparency < 1.0f) {
        a = ftoi(128.0f * (1.0f - transparency));
        sgTERenderStateSetGS_ALPHA(((u64)a << 32) | ALPHA_MIX_FIX);
        sgTERenderStateSetGS_TEST(TEST_NEAR_RGB);
        EnemyCharaDrawDirect(chara);
        sgTERenderStateResetGS_ALPHA();
        sgTERenderStateResetGS_TEST();
    }
}

/* the same, but it writes the depth too ("WZ"): what is drawn later behind it stays hidden */
// XBOX 0x000613c0 PC 0x0045c960
void EnemyCharaDrawDirectTransparencyWZ(sfCharacter *chara, float transparency)
{
    int a;

    if (transparency <= 0.0f) {
        sfCharacterDraw(chara);
    } else if (transparency < 1.0f) {
        a = ftoi(128.0f * (1.0f - transparency));
        sgTERenderStateSetGS_ALPHA(((u64)a << 32) | ALPHA_MIX_FIX);
        sgTERenderStateSetGS_TEST(TEST_NEAR);
        EnemyCharaDrawDirect(chara);
        sgTERenderStateResetGS_ALPHA();
        sgTERenderStateResetGS_TEST();
    }
}

/* 1: there is something to draw. Not while it is hidden, in another scene, waiting for its event, or about to be removed */
// XBOX 0x00061440 PC 0x0045ca40
int EnemyCheckConditionForDraw(sfObj *obj)
{
    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_NORMAL:
    case ENEMY_CONDITION_CAUTION:
    case ENEMY_CONDITION_CHASE:
    case ENEMY_CONDITION_ESCAPE:
    case ENEMY_CONDITION_BATTLE:
    case ENEMY_CONDITION_SEIZE:
    case ENEMY_CONDITION_INVINCIBLE:
    case ENEMY_CONDITION_RISE:
    case ENEMY_CONDITION_DAMAGE:
    case ENEMY_CONDITION_DYING:
    case ENEMY_CONDITION_DEAD:
    case ENEMY_CONDITION_SPECIAL:
    case ENEMY_CONDITION_EVENT:
        return 1;
    }
    return 0;
}

/* ---------------------------------------------------------------- odds and ends */

/* These two turn it toward a player, seen from pos: by a share of the way (rate, 0 to 1), or by at most an angle */
// XBOX 0x000627b0 PC 0x0045de80
void EnemyObjTurnToPlayerHorizontal(sfObj *obj, int player, float *pos, float rate)
{
    float *ppos;
    sgVec4 rot;

    if (EnemyIsPlayerExistence(player)) {
        ppos = EnemyGetPlayerEyePos(player);
        EnemyObjGetCharaRot(obj, rot);
        EnemyTurnToTargetHorizontal(rot, pos, ppos, rate);
        EnemyObjSetCharaRot(obj, rot);
    }
}

// XBOX 0x00062830 PC 0x0045df00
void EnemyObjTurnToPlayerHorizontalLimitAngle(sfObj *obj, int player, float *pos, float angle)
{
    float *ppos;
    sgVec4 rot;

    if (EnemyIsPlayerExistence(player)) {
        ppos = EnemyGetPlayerEyePos(player);
        EnemyObjGetCharaRot(obj, rot);
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ppos, angle);
        EnemyObjSetCharaRot(obj, rot);
    }
}

/* where an object is: a player, an enemy in the list, an enemy effect, a figure or an item. Returns 0 for any other */
// XBOX 0x00061f90 PC 0x0045d5e0
int EnemyAllPurposeObjGetPos(sfObj *obj, float *pos)
{
    int r = 0;
    int n;

    switch (GameObjGetType(obj)) {
    case GAME_OBJ_TYPE_PLAYER:
        n = EnemyCheckPlayerObj(obj);
        if (n != -1) {
            sgVectorCopy(pos, EnemyGetPlayerPos(n));
            r = 1;
        }
        break;
    case GAME_OBJ_TYPE_ENEMY:
        if (EnemyObjInControl(obj)) {
            EnemyObjGetCharaPos(obj, pos);
            r = 1;
        } else if (EnemyObjIsEffect(obj)) {
            sgVectorCopy(pos, EnemyEffectObjPos(obj));
            r = 1;
        }
        break;
    case GAME_OBJ_TYPE_FIGURE:
    case GAME_OBJ_TYPE_ITEM:
        if (GameObjGetPos(obj, pos)) r = 1;
        break;
    }
    return r;
}

/* 1: no corner of the character's box is on the screen (also when it fills the view); 0: one is, or one lies to the left of it or above it (see
   check_clip in en_packet.c), or the model has no box */
// XBOX 0x000628b0 PC 0x0045df80
int EnemyCheckCharaClip(sfObj *obj)
{
    sgVec4 pos;

    EnemyObjGetCharaBonePos(obj, 0, pos);
    return EnemyCheckCharaClipPos(obj, pos);
}

/* the same if it stood at `target` */
// XBOX 0x00062060 PC 0x0045d6c0
int EnemyCheckCharaClipPos(sfObj *obj, float *target)
{
    Model *model;
    BoxData *box;
    float *rot;
    sgVec4 pos, vec;
    int i;
    float s;

    model = ((sgTEModel *)EnemyObjCharaModel(obj))->model;
    box = (BoxData *)((char *)model + model->box_offset);
    if (!model->box_offset || !box->pos[0].iv[3]) return 0;                 /* the model has no box */
    rot = EnemyObjCharaRot(obj);
    EnemyPacketClipReset();
    s = EnemyObjCharaScale(obj);
    for (i = 0; i < 8; i++) {
        sgQuatMulVector(vec, rot, box->pos[i].fv);
        sgVector3Scale(vec, vec, s);
        sgVector3Add(pos, target, vec);
        EnemyPacketRotTransPersAndClip(vec, pos);
    }
    return EnemyPacketClipCheck();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
