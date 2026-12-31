/* sh4/game/enemy/mm/en_mm.c: MM, the worm. It does not attack; it lies where it is and is in the way, for in every frame its body becomes walls of
   the map (EnemyMmPostincludeWall). It cannot be killed: its health always comes back. The less it has, the slower and quieter it is.

   EnemyObjType2 says how it behaves (en_mm.h). MM_USUAL and MM_BLEEDS are the usual worms, in the subway and in the forest; a hit disturbs them, and
   MM_BLEEDS loses blood (subway, scene 5). The other three lie together in scene 32 of the water prison; there a hit plays no animation of its own,
   but makes MM_COMES_AND_GOES go in. That one comes out of one of six places and goes in again after a while. EnemyObjType tells apart the worms of
   one scene, which have animations of their own (en_modeldata.c). They all wear the same made picture as their skin (texture/en_tex_earthworm.c);
   the one of MM_TYPE_SKIN moves and draws it. */
#include "en_mm.h"
#include "sg_utility.h"
#include "en_hit_effect.h"
#include "en_texture.h"

#define SE_MM_DAMAGE 0xeb30
#define SE_MM_LOOP   0xef14

#define HIT_SIZE METER(0.6f)                /* radius of the spheres that can be hit */

/* sub steps of STAY, after ENEMY_SUB_STEP_BEGIN: the first two for MM_USUAL, MM_BLEEDS and MM_CALM, the next two for MM_CALM_PAUSES, the last four
   for MM_COMES_AND_GOES */
#define STAY_CHOOSE     1
#define STAY_KEEP       2
#define STAY_PLAY       3
#define STAY_PAUSE      4
#define STAY_APPEAR     5
#define STAY_COMING_OUT 6
#define STAY_LIE        7
#define STAY_GOING_IN   8
/* sub steps of DAMAGE, after ENEMY_SUB_STEP_BEGIN */
#define DAMAGE_HURT       1
#define DAMAGE_NO_HEALTH  2                 /* the same, but its health is gone */
#define DAMAGE_WEAK_BEGIN 3
#define DAMAGE_WEAK       4

static const EnemySoundTypeControlData mmz_sound = { EN_SOUND_TYPE_MMZ, 1.5f, 1.5f, { SE_MM_LOOP } };
static const sgVec4 mz32_appear_pos[6] = {              /* where the worm of MM_COMES_AND_GOES comes out */
    { -1100.0f, 0.0f, 800.0f, 0.0f }, { -700.0f, 0.0f, 1800.0f, 0.0f }, { -200.0f, 0.0f, 2300.0f, 0.0f }, { -400.0f, 0.0f, 2300.0f, 0.0f },
    { 700.0f, 0.0f, 2000.0f, 0.0f }, { 700.0f, 0.0f, 1300.0f, 0.0f }
};
/* Boxes that block the way, one for scene 5 of the subway (sb05) and one for scene 3 of the forest (fr03). Never used: block_hit_type gives no
   number but 0. */
static EnemyBlockHit block_hit_sb05 = { { 550.0f, -200.0f, 2800.0f, 0.0f }, 200.0f, 800.0f, 400.0f, 400.0f, 200.0f, 0.0f };
static EnemyBlockHit block_hit_fr03 = { { 2060.0f, 540.0f, -650.0f, 0.0f }, 150.0f, 200.0f, 100.0f, 100.0f, 150.0f, 0.0f };
static EnemyBlockHit *block_hit_list[3] = { 0, &block_hit_sb05, &block_hit_fr03 };

static void EnemyMmControl(sfObj *obj);
static void EnemyMmControlInit(sfObj *obj);
static void EnemyMmControlStay(sfObj *obj);
static void EnemyMmControlDamage(sfObj *obj);
static void EnemyMmAnimeSet(sfObj *obj, int anime);
static void EnemyMmAnimeUpdateHook(sfObj *obj);
static void EnemyMmScaleControl(sfObj *obj);
static void EnemyMmSetEventDamageCheck(sfObj *obj);
static void EnemyMmPostincludeWall(sfObj *obj);
static void EnemyMmSetHitParts(sfObj *obj);
static void EnemyEDMmDamage(void *obj, int result);

/* Which box of block_hit_list this scene needs; always 0, none. */
static int block_hit_type(void)
{
    EnemyNowStage();
    EnemyNowScene();
    return 0;
}

/* Instead of the function that would move the worm when something pushes it: nothing may */
static void dummy_set_func(sfObj *obj, float *pos)
{
}

// XBOX 0x000aff10 PC 0x004ab680
void EnemyMmConstruct(sfObj *obj)
{
    EnemyManageEntryType etype;
    EnemyMmWork *ew;
    int i;

    EnemyObjConstruct(obj, ENEMY_KIND_MM);
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    EnemyObjCharaConstruct(obj, 0, 0);
    EnemyObjSetParameterType(obj, EnemyObjType(obj));
    ew = EnemyObjWorkAllocate(obj, sizeof(EnemyMmWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_MM, 0), EnemyParameterEndurance(ENEMY_KIND_MM, 0));
    EnemyClConstruct(obj, 0, dummy_set_func, EN_CL_PRIO_S_HEAVY, EN_CL_TYPE_THROUGH_WALL, 120.0f);
    EnemyClMovePartSetParent(obj, 0);
    for (i = 0; i < EN_MM_PART_NUM; i++) {
        if (i == 0) ew->part_num[i] = 0;
        else ew->part_num[i] = EnemyClPartAdd(obj);
        EnemyClPartSetSphere(obj, ew->part_num[i], sg_vector_zero, HIT_SIZE, EN_CL_TTYPE_ENEMY_TARGET);
    }
    if (!EnemyAnimeConstruct(obj, EN_MM_ANM_NT1)) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
        EnemyObjCommitSuicide(obj);
        return;
    }
    EnemyObjSetAnimeNum(obj, ANIME_NONE);
    ew->animeupdate_hook = EnemyObjHookWorkAllocate(obj);
    EnemyObjEntryAnimeUpdateHook(obj, ew->animeupdate_hook, EnemyMmAnimeUpdateHook);
    ew->sound_control = EnemySoundTypeControlConstruct(obj, (EnemySoundTypeControlData *)&mmz_sound);
    EnemyTexEarthwormReset();
    EnemyMaphitMovesConstruct(&ew->maphit);
    EnemyControlEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) EnemyMmDataExtract(obj);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
    EnemySoundTypeEntry(obj, EN_SOUND_TYPE_MMZ);
    if (EnemyObjType2(obj) == MM_COMES_AND_GOES) EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
    i = block_hit_type();
    if (i) ew->block_hit = EnemyBlockHitMake(block_hit_list[i], MH_MATERIAL_NIKU);
}

// XBOX 0x000b0880 PC 0x004abf80
void EnemyMmHandle(sfObj *obj)
{
    EnemyObjCommonHandle(obj);
    EnemyMmControl(obj);
    EnemyAnimeProcess(obj);
    EnemyMmPostincludeWall(obj);
    EnemyMmSetHitParts(obj);
    EnemyClExecMove(obj);
    if (EnemyObjType(obj) == MM_TYPE_SKIN) EnemyTexEarthwormMove();
    EnemySystemPutAway();
}

// XBOX 0x000af8d0 PC 0x004ab060
void EnemyMmDraw(sfObj *obj)
{
    if (EnemyCheckConditionForDraw(obj)) {
        EnemyObjDrawCommonHandle(obj);
        EnemyTexEarthwormSetModelData(EnemyObjCharaModel(obj));
        if (EnemyObjType(obj) == MM_TYPE_SKIN) EnemyTexEarthwormLoad();
        EnemySystemPutAway();
        EnemyCharaDrawDirectNN(EnemyObjChara(obj));
    } else {
        EnemyObjCharaErase(obj);
    }
}

// XBOX 0x000b00d0 PC 0x004ab820
void EnemyMmDestruct(sfObj *obj)
{
    EnemyMmWork *ew;

    EnemySystemPrepare();
    ew = EnemyObjWork(obj);
    if (ew->block_hit) EnemyBlockHitDelete(ew->block_hit);
    EnemySoundTypeRemoveAll(obj);
    EnemySoundTypeControlDestruct(ew->sound_control);
    EnemyMaphitMovesDestruct(&ew->maphit);
    EnemyMmDataPreserve(obj);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

// XBOX 0x000af930 PC 0x004ab0c0
void EnemyMmDataPreserve(sfObj *obj)
{
    EnemyManageDataOne *pe;
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_ERASE) return;
    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
    pe->hp = EnemyBattleHP(obj);
}

// XBOX 0x000af970 PC 0x004762a0
void EnemyMmDataExtract(sfObj *obj)
{
    EnemyManageDataOne *pe;
    float hp;

    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    hp = pe->hp;
    EnemyBattleResetHP(obj, hp);
    EnemyManageDataEraseDirect(pe);
    EnemyObjSetStep(obj, EN_MM_STEP_INIT);
}

// XBOX 0x000b0740 PC 0x004abe80
static void EnemyMmControl(sfObj *obj)
{
    float d;
    EnemyMmWork *ew;

    switch (EnemyObjStep(obj)) {
    case EN_MM_STEP_INIT: EnemyMmControlInit(obj); break;
    case EN_MM_STEP_STAY: EnemyMmControlStay(obj); break;
    case EN_MM_STEP_DAMAGE: EnemyMmControlDamage(obj); break;
    }
    if (EnemyObjType2(obj) >= MM_CALM) EnemyMmScaleControl(obj);
    if (EnemyObjCondition(obj) != ENEMY_CONDITION_DAMAGE) {
        EnemyBattleAddHPDT(obj, EnemyParameterAutoRecover(ENEMY_KIND_MM, 0));
        d = sgMathMaxF(EnemyBattleHPRate(obj) * 0.01f, 0.1f);           /* the weaker, the slower and quieter */
        EnemyAnimeSetSpeed(obj, d);
        EnemySoundTypeChangeVolume(obj, EN_SOUND_TYPE_MMZ, d);
    }
    ew = EnemyObjWork(obj);
    if (EnemyClCheckLastCollidePlayer(obj)) ew->hit_timer += EnemySecondPerFrame();
    else ew->hit_timer = 0.0f;
}

static void EnemyMmControlInit(sfObj *obj)
{
    EnemyMmWork *ew;
    int i;

    ew = EnemyObjWork(obj);
    for (i = 0; i < EN_MM_BONE_NUM; i++) ew->scale[i] = 1.0f;
    EnemyObjFlagSet(obj, ENEMY_FLAG_BLOOD_ENABLE);
    EnemyObjSetStep(obj, EN_MM_STEP_STAY);
}

/* It lies there and moves; the three sorts of worms each in their own way, see STAY_... */
// XBOX 0x000b0150 PC 0x004ab8a0
static void EnemyMmControlStay(sfObj *obj)
{
    EnemyMmWork *ew;
    int n;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    EnemyMmSetEventDamageCheck(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        switch (EnemyObjType2(obj)) {
        case MM_CALM_PAUSES:
            EnemyObjSetSubStep(obj, STAY_PLAY);
            return;
        case MM_COMES_AND_GOES:
            EnemyObjSetSubStep(obj, STAY_APPEAR);
            return;
        }
        EnemyObjNextSubStep(obj);
        /* fall through */
    case STAY_CHOOSE:                       /* an animation, EN_MM_ANM_NT1 to NT3; a new one begins somewhere in the middle */
        if (EnemyObjType2(obj) < MM_CALM) n = ftoi(sgMathRandF() * 3.0f);
        else n = sgMathRandF() < 0.2f ? EN_MM_ANM_NT2 : EN_MM_ANM_NT1;
        if (EnemyObjAnimeNum(obj) != n) {
            EnemyMmAnimeSet(obj, n);
            n = EnemyAnimeEndFrame(obj);
            EnemyAnimeSetFrame(obj, ftoi(sgMathRandF() * itof(n)));
            ew->timer = 5.0f;
        }
        EnemyObjNextSubStep(obj);
        break;
    case STAY_KEEP:                         /* keeps it for five seconds or more */
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            ew->timer = 0.0f;
            if (sgMathRandF() < 0.01f) EnemyObjPrevSubStep(obj);
        }
        break;
    case STAY_PLAY:                         /* plays one from its beginning */
        n = sgMathRandF() < 0.1f ? EN_MM_ANM_NT2 : EN_MM_ANM_NT1;
        EnemyMmAnimeSet(obj, n);
        ew->timer = sgMathRandF() * 5.0f + 1.0f;
        EnemyObjNextSubStep(obj);
        break;
    case STAY_PAUSE:                        /* to its end, then waits 1 to 6 seconds */
        if (EnemyAnimeIsEnd(obj) && (ew->timer -= dt) <= 0.0f) EnemyObjPrevSubStep(obj);
        break;
    case STAY_APPEAR:                       /* comes out at one of the places, with full health */
        EnemyBattleAddHP(obj, EnemyBattleMaxHP(obj));
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyMmAnimeSet(obj, EN_MM_ANM_NT3);
        EnemyObjSetCharaPos(obj, (float *)mz32_appear_pos[ftoi(sgMathRandF() * 6.0f)]);
        EnemyClResetPos(obj);
        EnemyObjNextSubStep(obj);
        break;
    case STAY_COMING_OUT:
        if (EnemyAnimeIsEnd(obj)) {
            EnemyMmAnimeSet(obj, EN_MM_ANM_NT1);
            ew->timer = sgMathRandF() * 20.0f + 10.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case STAY_LIE:                          /* lies there for 10 to 30 seconds, or until it is hit; then goes in */
        if ((ew->timer -= dt) <= 0.0f || EnemyBattleHPRate(obj) < 100.0f) {
            EnemyMmAnimeSet(obj, EN_MM_ANM_NT2);
            ew->timer = sgMathRandF() * 5.0f + 1.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case STAY_GOING_IN:                     /* when it has gone in, stays away for 1 to 6 seconds */
        if (EnemyAnimeIsEnd(obj) && (ew->timer -= dt) <= 0.0f) EnemyObjSetSubStep(obj, STAY_APPEAR);
        break;
    }
}

/* It has been hit (MM_USUAL and MM_BLEEDS only). Without health it goes from DAMAGE_NO_HEALTH to DAMAGE_WEAK; it only gets health again after that. */
// XBOX 0x000b04b0 PC 0x004abbe0
static void EnemyMmControlDamage(sfObj *obj)
{
    EnemyMmWork *ew;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    EnemyMmSetEventDamageCheck(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN: {
        EnemyBattleDamage bd;
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyBattleDamageSynthesize(&bd, obj);
        if (EnemyBattleDamageSoundType(bd.kind)) EnemySoundCallT(obj, SE_MM_DAMAGE);
        EnemyBattleReduceHP(obj, bd.damage);
        if (BattleAttackIsShoot(bd.kind)) EnemyMmAnimeSet(obj, EN_MM_ANM_DAMAGE_SHOT);
        else EnemyMmAnimeSet(obj, EN_MM_ANM_DAMAGE);
        ew->timer = (100.0f - EnemyBattleHPRate(obj)) * 0.03f + 2.0f;
        if (EnemyBattleHP(obj) > 0.0f) EnemyObjNextSubStep(obj);
        else EnemyObjSetSubStep(obj, DAMAGE_NO_HEALTH);
        break;
    }
    case DAMAGE_HURT:                       /* for 2 to 5 seconds, the longer the weaker it is, or as long as the animation lasts */
        if (EnemyAnimeIsLoop(obj)) {
            ew->timer -= dt;
            if (ew->timer <= 0.0f) EnemyObjSetStep(obj, EN_MM_STEP_STAY);
        } else {
            EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_MM_STEP_STAY);
        }
        break;
    case DAMAGE_NO_HEALTH:
        if (EnemyAnimeIsLoop(obj)) {
            ew->timer -= dt;
            if (ew->timer <= 0.0f) EnemyObjNextSubStep(obj);
        } else {
            EnemyEventSetNextSubStep(EnemyEDAnimeIsEnd, obj, obj);
        }
        break;
    case DAMAGE_WEAK_BEGIN:                 /* then it hardly moves, for 5 to 20 seconds (DAMAGE_WEAK) */
        ew->timer = sgMathRandF() * 15.0f + 5.0f;
        if (EnemyObjType2(obj) == MM_BLEEDS && ew->bloodpool < 3) {
            float *pos;
            sgVec4 vec;
            EnemyMeasureResult mres;
            pos = EnemyObjTargetPos(obj);
            sgVector3Sub(vec, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER), pos);
            EnemyLimitVector(vec, 100.0f);
            sgVector3Add(vec, pos, vec);
            if (EnemyMeasureFloor(&mres, vec) && EnemyMapPolygonIsExistence(EnemyClGetLastHitPolygon())) EnemyEffectSetBloodPool(mres.pos, 100.0f);
            ew->bloodpool++;
        }
        EnemyMmAnimeSet(obj, ftoi(sgMathRandF() * 3.0f));
        EnemyObjNextSubStep(obj);
        /* fall through */
    case DAMAGE_WEAK:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) EnemyObjSetStep(obj, EN_MM_STEP_STAY);
        break;
    }
}

/* Starts an animation, blended in as that worm needs it. While the last one has hardly begun to blend in, the usual worms do not change to or from
   a hit's. */
// XBOX 0x000af9b0 PC 0x004ab100
static void EnemyMmAnimeSet(sfObj *obj, int anime)
{
    int old_anime;
    int type;
    float d;

    old_anime = EnemyObjAnimeNum(obj);
    type = EnemyObjType2(obj);
    if (type == MM_COMES_AND_GOES && anime == EN_MM_ANM_NT2) EnemyAnimeSetInterWithTime(obj, anime, 0.5f);
    else if (type == MM_CALM_PAUSES || type == MM_COMES_AND_GOES) EnemyAnimeSetForce(obj, anime);
    else if (anime < EN_MM_ANM_DAMAGE && old_anime < EN_MM_ANM_DAMAGE) EnemyAnimeSetInterWithTime(obj, anime, 2.0f);
    else if (EnemyAnimeMixerRatio(obj) >= 0.1f) EnemyAnimeSetInterWithTime(obj, anime, 0.5f);
    d = sgMathMaxF(EnemyBattleHPRate(obj) * 0.01f, 0.1f);
    EnemyAnimeSetSpeed(obj, d);
    EnemySoundTypeChangeVolume(obj, EN_SOUND_TYPE_MMZ, d);
}

/* Gives its parts their thickness, which is always 1 (EnemyMmControlInit), from MM_CALM on. */
// XBOX 0x000afa90 PC 0x004ab1d0
static void EnemyMmAnimeUpdateHook(sfObj *obj)
{
    EnemyMmWork *ew;
    sgBone *bone;
    sgVec4 scale;
    int i;
    float f;

    switch (EnemyObjType2(obj)) {
    case MM_USUAL: case MM_BLEEDS:
        return;
    case MM_COMES_AND_GOES:
        f = EnemyAnimeNowFrameF(obj);
        if (EnemyObjAnimeNum(obj) == EN_MM_ANM_NT2 && f > 71.0f && f < 72.0f) {     /* never shown between these two frames */
            EnemyAnimeSetFrame(obj, 72);
            EnemyAnimeUpdate(obj);
        }
        break;
    }
    ew = EnemyObjWork(obj);
    sgVectorClear(scale);
    scale[2] = 1.0f;
    for (i = 1; i < EN_MM_BONE_NUM; i++) {
        bone = EnemyObjGetCharaBone(obj, i);
        scale[0] = scale[1] = ew->scale[i];
        sgBoneSetLocalScale(bone, scale);
    }
}

/* Does nothing. By its name it was to change the thickness (EnemyMmWork.scale). */
static void EnemyMmScaleControl(sfObj *obj)
{
    EnemyObjType2(obj);
}

static void EnemyMmSetEventDamageCheck(sfObj *obj)
{
    if (EnemyObjType2(obj) < MM_CALM) EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_MM_STEP_DAMAGE);
    else EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDMmDamage, obj);
}

/* Makes upright walls of the outline of its body, seen from above. If the player has touched it for a second, it has none until he no longer does,
   for half a second at most: so he gets out if he is stuck. */
// XBOX 0x000afb60 PC 0x004ab2b0
static void EnemyMmPostincludeWall(sfObj *obj)
{
    EnemyMmWork *ew;
    int i;
    int m;
    EnemyExtendedPolygon ext_polygon;
    EnemyPrism prism;
    sgBone *bone;
    float *bscale;
    float d;
    float d2;

    /* in the subway the walls stay as they are while a new animation blends in */
    if (EnemyNowStage() == GAME_STAGE_SUBWAY && EnemyAnimeIsSynthesizing(obj)) return;

    ew = EnemyObjWork(obj);
    if (ew->hit_timer > 1.0f) {
        EnemyMaphitMovesDestruct(&ew->maphit);
        if (ew->hit_timer > 1.5f) {
            EnemyMaphitMovesConstruct(&ew->maphit);
            ew->hit_timer = 0.0f;
        } else {
            return;
        }
    }

    /* a thick line from each bone to the next, unless both ends are more than 2.5 m above height 0 */
    m = EnemyObjCharaNBones(obj);
    EnemyExtendedPolygonConstruct(&ext_polygon, m * 4);
    for (i = 0; i < m; i++) {
        bone = EnemyObjGetCharaBone(obj, i);
        sgBoneGetAbsTrans(bone, prism.end);
        if (bone->flag & SG_BONE_USE_SCALE) {
            bscale = sgBoneLocalScale(bone);
            d = sgMathMaxF(bscale[0], bscale[1]) * 100.0f;
        } else {
            d = 100.0f;
        }
        if (i > 0 && (prism.top[1] > -500.0f || prism.end[1] > -500.0f)) {
            prism.width = sgMathMaxF(d, d2);
            EnemyExtendedPolygonAddPrism(&ext_polygon, &prism);
        }
        d2 = d;
        sgVectorCopy(prism.top, prism.end);
    }

    EnemyMaphitMovesSetExtendedPolygon(&ew->maphit, &ext_polygon, MH_MATERIAL_NIKU);
    EnemyExtendedPolygonDestruct(&ext_polygon);
}

/* It is long, but has only three spheres that can be hit: they go to the three places of its body that are nearest to Henry's weapon. The place
   nearest to his eyes is where others aim at it. */
// XBOX 0x000afd20 PC 0x004ab460
static void EnemyMmSetHitParts(sfObj *obj)
{
    EnemyMmWork *ew;
    sgQsortEasyData *qs_base;
    float (*pos_base)[4];
    float *ppos;
    sgVec4 ipos;
    int i;
    int m;
    float d;
    float dm;

    ew = EnemyObjWork(obj);
    m = EnemyObjCharaNBones(obj);
    pos_base = sgMalloc(0, m * 16);
    qs_base = sgMalloc(0, (m - 1) * sizeof(sgQsortEasyData));

    /* the place nearest to his eyes */
    dm = 1.7014118e+38f;                                /* 2 to the 127th */
    ppos = EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER);
    for (i = 0; i < m; i++) {
        EnemyObjGetCharaBonePos(obj, i, pos_base[i]);
        if (i > 0) {
            d = EnemyCalcIntersectionLineAndPerpendicular(ipos, pos_base[i - 1], pos_base[i], ppos);
            if (d < dm) {
                dm = d;
                EnemyObjSetTargetPos(obj, ipos);
            }
        }
    }

    /* There is also the ball he bumps into. If that place lies between 50 cm below his eyes and 2 m above them, the ball is lowered to 50 cm
       below them. */
    EnemyObjGetTargetPos(obj, ipos);
    if (ipos[1] < ppos[1] + 100.0f && ppos[1] - ipos[1] < 400.0f) ipos[1] = ppos[1] + 100.0f;
    EnemyClMovePartSetLocalPos(obj, ipos);

    /* pos_base: for each part from one bone to the next, the place nearest to his weapon; then the parts in the order of their distance */
    ppos = EnemyGetPlayersWeaponPos(ENEMY_PLAYER_TYPE_PLAYER);
    for (i = 0; i < m - 1; i++) {
        qs_base[i].fvalue = EnemyCalcIntersectionLineAndPerpendicular(ipos, pos_base[i], pos_base[i + 1], ppos);
        qs_base[i].data = (void *)i;
        sgVectorCopy(pos_base[i], ipos);
    }
    sgQsortEasy(qs_base, m - 1);
    for (i = 0; i < EN_MM_PART_NUM; i++) EnemyClPartTransSphereCenter(obj, ew->part_num[i], pos_base[(int)qs_base[i].data]);
    sgFree(0, qs_base);
    sgFree(0, pos_base);
}

/* A hit that only takes health; MM_COMES_AND_GOES goes in because of it (EnemyMmControlStay). */
// XBOX 0x000afee0 PC 0x004ab650
static void EnemyEDMmDamage(void *obj, int result)
{
    EnemyBattleDamage bd;
    EnemyBattleDamageSynthesize(&bd, obj);
    EnemyBattleReduceHP(obj, bd.damage);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
