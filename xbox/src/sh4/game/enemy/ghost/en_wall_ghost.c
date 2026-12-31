/* sh4/game/enemy/ghost/en_wall_ghost.c: a ghost that hangs in a wall with only the upper half of its body outside. It is no enemy with
   EnemyObjCommonWork and cannot be fought: the scene lets it appear and disappear. There is at most one. */
#include "en_ghost.h"
#include "gamemain.h"
#include "sys_sound.h"
#include "sys_storage.h"                    /* sfFileArcGetAddress */

typedef struct {                            /* sfObj.work_pt0, and work_pt1 as the character */
    sfCharacter character;                  /* 000 */
    sgVec4 pos;                             /* 0f0 */
    sgVec4 normal;                          /* 100 of the wall */
    sgAnime animework;                      /* 110 the second animation; the first is in `character` */
    sgAnimeMixer animemixer;                /* 154 */
    int work_switch;                        /* 170 WG_SWITCH_... bits */
    int anime;                              /* 174 a WG_ANIME_...; NONE: it is not shown */
    int sticky_on;                          /* 178 */
    int sound_slot;                         /* 17c -1: silent */
    int sound_no;                           /* 180 */
    float timer;                            /* 184 */
    EnemyGhostStainWork *stain_work;        /* 188 */
    EnemyEffectStickyWork *sticky_work;     /* 18c */
} EnemyWallGhostWork;                       /* 0x190 bytes */

/* all the names here are ours */
#define ARC_WALL_GHOST FILE_ENEMY_WALL_GHOST
enum { WG_STEP_HIDDEN, WG_STEP_APPEAR, WG_STEP_NORMAL, WG_STEP_DAMAGE, WG_STEP_DEAD, WG_STEP_DISAPPEAR };       /* sfObj.step */
enum { WG_ANIME_NONE, WG_ANIME_APPEAR, WG_ANIME_DISAPPEAR, WG_ANIME_NORMAL, WG_ANIME_MOVE1, WG_ANIME_MOVE2, WG_ANIME_DAMAGE, WG_ANIME_DEAD };
/* EnemyWallGhostWork.work_switch */
#define WG_SWITCH_SECOND   1                /* the second of the two animations runs, not the first */
#define WG_SWITCH_BLENDING 0x10             /* one is turning into the other */
/* sfObj.step_s, the sub step */
#define WG_SUB_BEGIN 0                      /* set_step sets it */
#define WG_SUB_RUNS  1                      /* of all steps but HIDDEN and APPEAR */
#define WG_APPEAR_SPOTS    1                /* two seconds without the ghost; in the second one the spots begin to come on the wall */
#define WG_APPEAR_COME_OUT 2
#define WG_OBJ_KIND 0xdead                  /* sfObj.kind. Real enemies have their EnemyKind there; this is none (EnemyObjIsCommonWorkExistence) */
#define WG_SOUND_APPEAR 0xcac0
#define WG_SOUND_DISAPPEAR 0xcac2

static int wall_ghost_anime[8] = {
    0, ARC(ARC_WALL_GHOST, 3), ARC(ARC_WALL_GHOST, 4), ARC(ARC_WALL_GHOST, 5), ARC(ARC_WALL_GHOST, 6), ARC(ARC_WALL_GHOST, 7),
    ARC(ARC_WALL_GHOST, 8), ARC(ARC_WALL_GHOST, 9)
};
static EnemyEffectStickyBone sticky_bone[26] = {
    { 11, { -10.0f, -20.0f, 0.0f }, -16.0f, EN_STRING_ALONG }, { 11, { -5.0f, -20.0f, 0.0f }, -16.0f, EN_STRING_ALONG },
    { 11, { 0.0f, -20.0f, 0.0f }, -16.0f, EN_STRING_ALONG }, { 11, { 5.0f, -20.0f, 0.0f }, -16.0f, EN_STRING_ALONG },
    { 11, { 10.0f, -20.0f, 0.0f }, -16.0f, EN_STRING_ALONG }, { 9, { 30.0f, -25.0f, 20.0f }, 80.0f, EN_STRING_ALONG },
    { 9, { 20.0f, -25.0f, 25.0f }, 80.0f, EN_STRING_ALONG }, { 9, { 10.0f, -25.0f, 30.0f }, 80.0f, EN_STRING_ALONG },
    { 9, { 0.0f, -25.0f, 30.0f }, 80.0f, EN_STRING_ALONG }, { 9, { -10.0f, -25.0f, 30.0f }, 80.0f, EN_STRING_ALONG },
    { 9, { -20.0f, -25.0f, 25.0f }, 80.0f, EN_STRING_ALONG }, { 9, { -30.0f, -25.0f, 20.0f }, 80.0f, EN_STRING_ALONG },
    { 9, { 25.0f, -15.0f, 20.0f }, 80.0f, EN_STRING_ALONG }, { 9, { 15.0f, -15.0f, 25.0f }, 80.0f, EN_STRING_ALONG },
    { 9, { 5.0f, -15.0f, 30.0f }, 80.0f, EN_STRING_ALONG }, { 9, { -5.0f, -15.0f, 30.0f }, 80.0f, EN_STRING_ALONG },
    { 9, { -15.0f, -15.0f, 25.0f }, 80.0f, EN_STRING_ALONG }, { 9, { -25.0f, -15.0f, 20.0f }, 80.0f, EN_STRING_ALONG },
    { 13, { 0.0f, 0.0f, 0.0f }, 0.0f, EN_STRING_UPRIGHT }, { 13, { 0.0f, 0.0f, 0.0f }, 0.0f, EN_STRING_UPRIGHT },
    { 14, { 0.0f, 0.0f, 0.0f }, 0.0f, EN_STRING_UPRIGHT }, { 14, { 0.0f, 0.0f, 0.0f }, 0.0f, EN_STRING_UPRIGHT },
    { 18, { 0.0f, 0.0f, 0.0f }, 0.0f, EN_STRING_UPRIGHT }, { 18, { 0.0f, 0.0f, 0.0f }, 0.0f, EN_STRING_UPRIGHT },
    { 19, { 0.0f, 0.0f, 0.0f }, 0.0f, EN_STRING_UPRIGHT }, { 19, { 0.0f, 0.0f, 0.0f }, 0.0f, EN_STRING_UPRIGHT }
};
static EnemyGhostStainParameter stain_param = { 100.0f, 2.0f, 3.0f, 1.0f, 2.0f, 5.0f, 2.0f };
static int crush_bone[6] = { 2, 3, 4, 5, 6, 7 };        /* the lower half of the body: shrunk to nothing */

static void EnemyWallGhostDestruct(sfObj *obj);
static void EnemyWallGhostHandle(sfObj *obj);
static void EnemyWallGhostDraw(sfObj *obj);
static void EnemyWallGhostAnimeUpdateHook(sfObj *obj);
static void set_step(sfObj *obj, int step);
static void set_substep(sfObj *obj, int substep);
static sfObj *search_obj(void);
static sgAnime *target_anime(EnemyWallGhostWork *ew);
static int anime_is_play_end(EnemyWallGhostWork *ew);
static int anime_can_change(EnemyWallGhostWork *ew);
static void *anime_data(int anime);
static void anime_set(sfObj *obj, int anime);
static void anime_process(sfObj *obj);
static void step_hidden(sfObj *obj);
static void step_appear(sfObj *obj);
static void step_normal(sfObj *obj);
static void step_damage(sfObj *obj);
static void step_dead(sfObj *obj);
static void step_disappear(sfObj *obj);

/* 0: no memory */
// XBOX 0x0008bec0 PC 0x00488720
sfObj *EnemyWallGhostConstruct(void)
{
    sfObj *obj;
    EnemyWallGhostWork *ew;
    void *modeldata;
    void *texdata;
    void *shadowdata;

    obj = search_obj();
    if (obj) GameObjDestruct(obj);
    obj = sfObjAllocate();
    if (!obj) return 0;
    sfObjConstruct(obj, EnemyWallGhostHandle);
    if (!GameObjConstruct(obj, GAME_OBJ_TYPE_ENEMY)) {
        sfObjDestruct(obj);
        return 0;
    }
    GameObjSetDestructor(obj, EnemyWallGhostDestruct);
    GameObjSetRenderFunc(obj, EnemyWallGhostDraw);
    ew = (EnemyWallGhostWork *)sfObjWorkAllocateAlign16(obj, sizeof(EnemyWallGhostWork));
    obj->work_pt0 = ew;
    obj->work_pt1 = ew;
    modeldata = sfFileArcGetAddress(ARC(ARC_WALL_GHOST, 1));
    texdata = sfFileArcGetAddress(ARC(ARC_WALL_GHOST, 0));
    shadowdata = sfFileArcGetAddress(ARC(ARC_WALL_GHOST, 2));
    sfCharacterConstruct(&ew->character, modeldata, texdata);
    sfCharacterSetShadowModel(&ew->character, shadowdata);
    ew->anime = WG_ANIME_NONE;
    sgAnimeBuildBonesRelation(&ew->character.anime_work, anime_data(WG_ANIME_APPEAR));
    sfCharacterAnimeConstruct(&ew->character, &ew->animework);
    sgAnimeBuildBonesRelation(&ew->animework, anime_data(WG_ANIME_APPEAR));
    sgAnimeMixerConstruct(&ew->animemixer);
    ew->sticky_work = EnemyEffectStickyConstruct(obj, sticky_bone, 26);
    set_step(obj, WG_STEP_HIDDEN);
    obj->kind = WG_OBJ_KIND;
    ew->sound_slot = -1;
    return obj;
}

// XBOX 0x0008b440 PC 0x00487c60
static void EnemyWallGhostDestruct(sfObj *obj)
{
    EnemyWallGhostWork *ew = obj->work_pt0;

    if (ew->stain_work) EnemyGhostStainDisappear(ew->stain_work);
    if (ew->sticky_work) EnemyEffectStickyDestruct(ew->sticky_work);
    if (ew->sound_slot >= 0) {
        sfSeStop(ew->sound_no, ew->sound_slot);
        ew->sound_slot = -1;
    }
    sgAnimeDestruct(&ew->animework);
    sfCharacterDestruct(&ew->character);
}

// XBOX 0x0008bd00 PC 0x00488540
static void EnemyWallGhostHandle(sfObj *obj)
{
    EnemyWallGhostWork *ew;

    EnemySystemPrepare();
    ew = obj->work_pt0;
    switch (obj->step) {
    case WG_STEP_HIDDEN:
        step_hidden(obj);
        break;
    case WG_STEP_APPEAR:
        step_appear(obj);
        break;
    case WG_STEP_NORMAL:
        step_normal(obj);
        break;
    case WG_STEP_DAMAGE:
        step_damage(obj);
        break;
    case WG_STEP_DEAD:
        step_dead(obj);
        break;
    case WG_STEP_DISAPPEAR:
        step_disappear(obj);
        break;
    }
    if (ew->sound_slot >= 0) sfSePosChangeEx(ew->sound_no, 1.0f, ew->pos, 0, SE_DISTANCE_CAMERA, SE_RANGE, ew->sound_slot);
    if (ew->sticky_on) {
        EnemyEffectStickyControl(ew->sticky_work);
        if (EnemyEffectStickyCheckDisappear(ew->sticky_work)) {
            EnemyEffectStickyDestruct(ew->sticky_work);
            ew->sticky_on = 0;
        }
    }
    anime_process(obj);
    EnemySetShadowOffBySphereHitDirect(&ew->character, ew->pos, 20.0f);
    EnemySystemPutAway();
    if (!ew->anime) GameObjEntryCharacter(obj, 0);
    else GameObjEntryCharacter(obj, &ew->character);
}

// XBOX 0x0008b4b0 PC 0x00487cd0
static void EnemyWallGhostDraw(sfObj *obj)
{
    EnemyWallGhostWork *ew = obj->work_pt0;
    EnemySystemPrepare();
    if (ew->sticky_on) EnemyEffectStickyDraw(ew->sticky_work);
    EnemySystemPutAway();
}

// XBOX 0x0008b4e0 PC 0x00487d00
static void EnemyWallGhostAnimeUpdateHook(sfObj *obj)
{
    sfCharacter *chara;
    sgBone *bone;
    int i;

    chara = obj->work_pt1;
    for (i = 0; i < sizeof(crush_bone) / sizeof(crush_bone[0]); i++) {
        bone = sfCharacterBone(chara, crush_bone[i]);
        sgBoneSetLocalScale(bone, sg_vector_zero);
    }
}

static void set_step(sfObj *obj, int step)
{
    obj->step = step;
    obj->step_s = WG_SUB_BEGIN;
}

static void set_substep(sfObj *obj, int substep) { obj->step_s = substep; }
static sfObj *search_obj(void) { return sfObjSearchFunc(EnemyWallGhostHandle); }

/* ---------------------------------------------------------------- animations: a small copy of what en_anime.c does */
static sgAnime *target_anime(EnemyWallGhostWork *ew)
{
    if (ew->work_switch & WG_SWITCH_SECOND) return &ew->animework;
    return &ew->character.anime_work;
}

// XBOX 0x0008b520 PC 0x00487d40
static int anime_is_play_end(EnemyWallGhostWork *ew)
{
    if (!ew->anime) return 1;
    return sgAnimeIsPlayEnd(target_anime(ew));
}

/* 1: the animation is at a place where another one can begin */
// XBOX 0x0008b560 PC 0x00487d80
static int anime_can_change(EnemyWallGhostWork *ew)
{
    int frame;
    int r;

    if (ew->work_switch & WG_SWITCH_BLENDING) return 0;
    frame = sgAnimeCurrentFrame(target_anime(ew));
    r = 1;
    switch (ew->anime) {
    case WG_ANIME_APPEAR:
        if (frame < 185) r = 0;
        break;
    case WG_ANIME_DISAPPEAR:
    case WG_ANIME_DEAD:
        r = anime_is_play_end(ew);
        break;
    case WG_ANIME_MOVE1:
        if (frame < 50 || (frame > 65 && frame < 100) || (frame > 110 && frame < 140)) r = 0;
        break;
    case WG_ANIME_MOVE2:
        if (frame < 90) r = 0;
        break;
    case WG_ANIME_DAMAGE:
        if (frame < 15 || (frame > 25 && frame < 42)) r = 0;
        break;
    }
    return r;
}

static void *anime_data(int anime)
{
    int id = wall_ghost_anime[anime];
    if (!id) return 0;
    return sfFileArcGetAddress(id);
}

// XBOX 0x0008b600 PC 0x00487e20
static void anime_set(sfObj *obj, int anime)
{
    EnemyWallGhostWork *ew;
    sgAnime *panime;
    sgAnime *tanime;
    sgAnimeMixer *pmixer;
    void *animedata;

    ew = obj->work_pt0;
    animedata = anime_data(anime);
    panime = target_anime(ew);
    if (animedata) {
        if (anime_is_play_end(ew)) {
            ew->work_switch &= WG_SWITCH_SECOND;
            sgAnimeSetPlayData(panime, animedata);
            sgAnimeSetPlaySpeedRatio(panime, 0.5f);
        } else {
            ew->work_switch ^= WG_SWITCH_SECOND;
            ew->work_switch |= WG_SWITCH_BLENDING;
            tanime = target_anime(ew);
            sgAnimeSetPlayData(tanime, animedata);
            sgAnimeSetPlaySpeedRatio(tanime, 0.5f);
            pmixer = &ew->animemixer;
            sgAnimeMixerSetBase(pmixer, panime);
            sgAnimeMixerSetTarget(pmixer, tanime);
            sgAnimeMixerSetOutput(pmixer, panime);
            sgAnimeMixerSetProcessTime(pmixer, 1.0f);
            sfCharacterSetAnime(&ew->character, panime);
        }
    } else {
        ew->work_switch &= WG_SWITCH_SECOND;
        sgAnimeSetPlayData(panime, anime_data(WG_ANIME_APPEAR));
    }
    ew->anime = anime;
}

// XBOX 0x0008b740 PC 0x00487f60
static void anime_process(sfObj *obj)
{
    EnemyWallGhostWork *ew = obj->work_pt0;

    if (!ew->anime) return;
    if (ew->work_switch & WG_SWITCH_BLENDING) {
        sgAnimeMixerProcess(&ew->animemixer);
        if (sgAnimeMixerIsOver(&ew->animemixer)) {
            sfCharacterSetAnime(&ew->character, target_anime(ew));
            ew->work_switch &= WG_SWITCH_SECOND;
        }
    } else {
        sgAnimeProcess(target_anime(ew));
    }
    EnemyWallGhostAnimeUpdateHook(obj);
}

/* ---------------------------------------------------------------- what it does */
// XBOX 0x0008b7e0 PC 0x00488000
static void step_hidden(sfObj *obj)
{
    EnemyWallGhostWork *ew = obj->work_pt0;

    if (ew->stain_work) {
        anime_set(obj, WG_ANIME_NONE);
        EnemyGhostStainDisappear(ew->stain_work);
        ew->stain_work = 0;
    }
    if (ew->sticky_on) {
        ew->sticky_on = 0;
        if (ew->sticky_work) EnemyEffectStickyDestruct(ew->sticky_work);
    }
    if (ew->sound_slot >= 0) {
        sfSeStop(ew->sound_no, ew->sound_slot);
        ew->sound_slot = -1;
    }
}

// XBOX 0x0008b860 PC 0x00488080
static void step_appear(sfObj *obj)
{
    EnemyWallGhostWork *ew;
    float dt;

    ew = obj->work_pt0;
    dt = EnemySecondPerFrame();
    switch (obj->step_s) {
    case WG_SUB_BEGIN: {
        sgVec4 pos;
        sgVec4 rot;

        anime_set(obj, WG_ANIME_NONE);
        ew->timer = 0.0f;
        ew->stain_work = EnemyGhostStainConstruct(ew->pos, ew->normal, EN_STAIN_TYPE_ONLY_SPOTS, 0.0f, &stain_param);
        sgVector3Scale(pos, ew->normal, METER(-0.6f));
        pos[1] += 220.0f;
        sgVector3Add(pos, ew->pos, pos);
        sfCharacterSetTrans(&ew->character, pos);
        EnemyCalcRotFrontVector(rot, ew->normal);
        sfCharacterSetRot(&ew->character, rot);
        if (ew->sound_slot >= 0) sfSeStop(ew->sound_no, ew->sound_slot);
        ew->sound_slot = sfSePosCallEx(WG_SOUND_APPEAR, 1.0f, ew->pos, 0, SE_DISTANCE_CAMERA, SE_RANGE, 1);
        ew->sound_no = WG_SOUND_APPEAR;
        set_substep(obj, WG_APPEAR_SPOTS);
        break;
    }
    case WG_APPEAR_SPOTS:
        ew->timer += dt;
        if (ew->timer >= 2.0f) {
            anime_set(obj, WG_ANIME_NORMAL);
            sgAnimeUpdateAnimation(target_anime(ew));
            if (ew->sticky_work) {
                ew->sticky_on = 1;
                EnemyEffectStickyStart(ew->sticky_work, ew->pos, ew->normal);
            }
            anime_set(obj, WG_ANIME_NONE);
            anime_set(obj, WG_ANIME_APPEAR);
            set_substep(obj, WG_APPEAR_COME_OUT);
        }
        break;
    case WG_APPEAR_COME_OUT:
        if (anime_can_change(ew)) set_step(obj, WG_STEP_NORMAL);
        break;
    }
}

// XBOX 0x0008ba40 PC 0x00488270
static void step_normal(sfObj *obj)
{
    EnemyWallGhostWork *ew = obj->work_pt0;

    switch (obj->step_s) {
    case WG_SUB_BEGIN:
        anime_set(obj, WG_ANIME_MOVE1 + (sgMathRandI() & 1));
        set_substep(obj, WG_SUB_RUNS);
        break;
    case WG_SUB_RUNS:
        if (anime_is_play_end(ew)) {
            anime_set(obj, WG_ANIME_NORMAL);
        } else if (anime_can_change(ew)) {
            if (sgMathRandF() < 0.01f) anime_set(obj, WG_ANIME_MOVE1);
            else if (sgMathRandF() < 0.01f) anime_set(obj, WG_ANIME_MOVE2);
        }
        break;
    }
}

/* nothing in this file leads to this step or to the next */
// XBOX 0x0008bb00 PC 0x00488340
static void step_damage(sfObj *obj)
{
    EnemyWallGhostWork *ew = obj->work_pt0;

    switch (obj->step_s) {
    case WG_SUB_BEGIN:
        anime_set(obj, WG_ANIME_DAMAGE);
        set_substep(obj, WG_SUB_RUNS);
        break;
    case WG_SUB_RUNS:
        ew->timer -= EnemySecondPerFrame();
        if (ew->timer <= 0.0f && anime_can_change(ew)) set_step(obj, WG_STEP_NORMAL);
        break;
    }
}

// XBOX 0x0008bb70 PC 0x004883b0
static void step_dead(sfObj *obj)
{
    EnemyWallGhostWork *ew = obj->work_pt0;

    switch (obj->step_s) {
    case WG_SUB_BEGIN:
        anime_set(obj, WG_ANIME_DEAD);
        if (ew->sound_slot >= 0) sfSeStop(ew->sound_no, ew->sound_slot);
        ew->sound_slot = sfSePosCallEx(WG_SOUND_DISAPPEAR, 1.0f, ew->pos, 0, SE_DISTANCE_CAMERA, SE_RANGE, 1);
        ew->sound_no = WG_SOUND_DISAPPEAR;
        set_substep(obj, WG_SUB_RUNS);
        break;
    case WG_SUB_RUNS:
        if (anime_is_play_end(ew)) set_step(obj, WG_STEP_HIDDEN);
        break;
    }
}

// XBOX 0x0008bc30 PC 0x00488470
static void step_disappear(sfObj *obj)
{
    EnemyWallGhostWork *ew = obj->work_pt0;

    switch (obj->step_s) {
    case WG_SUB_BEGIN:
        if (anime_can_change(ew)) {
            anime_set(obj, WG_ANIME_DISAPPEAR);
            if (ew->sound_slot >= 0) sfSeStop(ew->sound_no, ew->sound_slot);
            ew->sound_slot = sfSePosCallEx(WG_SOUND_DISAPPEAR, 1.0f, ew->pos, 0, SE_DISTANCE_CAMERA, SE_RANGE, 1);
            ew->sound_no = WG_SOUND_DISAPPEAR;
            set_substep(obj, WG_SUB_RUNS);
        }
        break;
    case WG_SUB_RUNS:
        if (anime_is_play_end(ew)) set_step(obj, WG_STEP_HIDDEN);
        break;
    }
}

// XBOX 0x0008be20 PC 0x00488660
void EnemyWallGhostAppear(float *pos, float *normal)
{
    sfObj *obj;
    EnemyWallGhostWork *ew;

    obj = search_obj();
    if (!obj) return;
    ew = obj->work_pt0;
    sgVectorCopy(ew->pos, pos);
    sgVectorCopy(ew->normal, normal);
    set_step(obj, WG_STEP_APPEAR);
}

// XBOX 0x0008be80 PC 0x004886e0
void EnemyWallGhostDisappear(void)
{
    sfObj *obj = search_obj();
    if (!obj) return;
    if (obj->step != WG_STEP_DISAPPEAR && obj->step != WG_STEP_DEAD) set_step(obj, WG_STEP_DISAPPEAR);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
