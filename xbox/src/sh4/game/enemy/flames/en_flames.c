/* sh4/game/enemy/flames/en_flames.c: FLAMES, the burning ghost, Jasper Gein (EnemyObjType 0), and type 1 without fire. What all ghosts have in common
   is told at the top of en_ghost.h.

   It floats high up (FLOAT), and comes down as soon as the player is near (DESCENT). As long as he looks at it, it comes closer (APPROACH); if he
   does not, it first tries to get before his eyes (CONFRONT). Close to him it strikes (ATTACK) or, if it has been hurt, bites (BITE). After that it
   stays at him or keeps away for a while (INTERVAL). A hit makes it reel (DAMAGE) or fall (DOWN); something holy keeps it down for longer
   (EXORCISM_DOWN), a sword until it is pulled out (FINISHED). It comes out of a wall if it comes from another scene (IN_WALL, FROM_WALL), but never
   goes into one.

   EnemyFlamesHandle is called in every frame and runs one step from flames_jump_table (EnemyFlamesStep). The step says where to go
   (EnemyFlamesWork.target) and how (EnemyObjMode, an EnemyFlamesMode); EnemyFlamesMoveControl then moves it. What can interrupt a step (it is
   hit, an animation ends) is registered with en_eventdrive.c in each frame and tested before the next one: the functions EnemyEDFlames...; only
   candles and the medallion change it directly (EnemyFlamesCheckExorcismDamage). */
#include "en_flames.h"
#include "en_hit_effect.h"
#include "sys_sound.h"          /* SE_GHOST_... */

/* sounds of the burning one; type 1, without fire, has those of MULTI (SE_GHOST_...). ..._S: for damage that has no sound of its own, like the
   spray's, and when a candle or the medallion strikes it down */
#define SE_FLA_ATT1      0x9c62
#define SE_FLA_ATT2      0x9c63
#define SE_FLA_DAMAGE    0xecea
#define SE_FLA_DAMAGE_S  0xecf0
#define SE_FLA_WALL      0xf0d3
#define SE_FLA_SEIZE     0xf0d5
#define SE_FLA_PINNED    0xf0d6
#define SE_FLA_BURN      0xf8a4

/* bones */
enum { FLA_BONE_BODY = 8, FLA_BONE_HEAD = 0xb, FLA_BONE_HAND = 0x10 };

#define ATTACK_POINT_BITE 1                             /* EnemyParameterAttackPoint: which of its numbers */

/* sub steps (EnemyObjSubStep), named after their step. EnemyObjNextSubStep and ...PrevSubStep go to the number after and before. IN_WALL and FROM_WALL
   have those of en_ghost_common_control.c */
#define FLOAT_WAIT            1
#define DESCENT_COME_DOWN     1
#define APPROACH_COME         1
#define APPROACH_OVER         2
#define ATTACK_STRIKE         1
#define BITE_GO               1
#define BITE_HOLD             2
#define BITE_LET_GO           3
#define BITE_MISSED           4
#define CONFRONT_GO           1
#define INTERVAL_AWAY         1
#define INTERVAL_STAY         2
#define INTERVAL_STAY_CLOSE   3
#define DAMAGE_STAY           1                         /* stays up */
#define DAMAGE_FALL           2
#define DAMAGE_CHAINSAW       3
#define DAMAGE_SPRAY          4
#define DOWN_LIE              1
#define DOWN_RISE             2                         /* too late for the sword */
#define DOWN_GET_UP           3
#define DOWN_REMEMBERED       98                        /* these two begin the step: it lay here already ... */
#define DOWN_RELEASED         99                        /* ... or the sword has been pulled out */
#define EXORCISM_FALL         1
#define EXORCISM_LIE          2
#define EXORCISM_RISE         3                         /* like DOWN_RISE */
#define EXORCISM_GET_UP       4
#define FINISHED_WRITHE       1
#define FINISHED_LIE          2
#define FINISHED_FIRST_SECOND 3                         /* after FINISHED_NOW: a second later it writhes for the first time */
#define FINISHED_NOW          99                        /* begins the step: he has just begun to pin it down. ..._BEGIN: it is found like that */
#define WAIT_BURN             1
#define EVENT_WAIT_HIDDEN     1

static void EnemyFlamesParticleListConstruct(sfObj *obj);
static void EnemyFlamesParticleListDestruct(sfObj *obj);
static void EnemyFlamesParticleListMove(sfObj *obj);
static void EnemyFlamesParticleListDraw(sfObj *obj);
static void EnemyFlamesAnimeChangeHook(sfObj *obj);
static void EnemyFlamesAnimeUpdateHook(sfObj *obj);
static void EnemyFlamesAnimeSet(sfObj *obj, int anime);
static void EnemyFlamesRecover(sfObj *obj);
static void EnemyFlamesMoveControl(sfObj *obj);
static void change_size(sfObj *obj);
static void change_force(sfObj *obj);
static void EnemyFlamesControl(sfObj *obj);
static void EnemyFlamesControlInit(sfObj *obj);
static void EnemyFlamesControlFloat(sfObj *obj);
static void EnemyFlamesControlDescent(sfObj *obj);
static void EnemyFlamesControlApproach(sfObj *obj);
static void EnemyFlamesControlAttack(sfObj *obj);
static void EnemyFlamesControlBite(sfObj *obj);
static void EnemyFlamesControlConfront(sfObj *obj);
static void EnemyFlamesControlInterval(sfObj *obj);
static void EnemyFlamesControlInWall(sfObj *obj);
static void EnemyFlamesControlFromWall(sfObj *obj);
static int set_damage_anime(sfObj *obj, EnemyBattleDamage *bd, float *dir, int down);
static void EnemyFlamesControlDamage(sfObj *obj);
static void EnemyFlamesControlDown(sfObj *obj);
static void EnemyFlamesControlExorcismDown(sfObj *obj);
static void EnemyFlamesControlFinished(sfObj *obj);
static void EnemyFlamesControlWait(sfObj *obj);
static void EnemyFlamesControlEventWait(sfObj *obj);
static void EnemyFlamesControlFlagWait(sfObj *obj);
static void EnemyFlamesControlTest(sfObj *obj);
static int EnemyFlamesCheckCanAttack(sfObj *obj);
static void EnemyFlamesSetExtentDamage(sfObj *obj);
static void EnemyFlamesCheckExorcismDamage(sfObj *obj);
static void EnemyFlamesSetAttackCommand(sfObj *obj, float timer);
static void EnemyFlamesSetEventDamageCheck(sfObj *obj);
static void EnemyFlamesSoundStart(sfObj *obj);
static void EnemyFlamesSoundStop(sfObj *obj);
static void EnemyEDFlamesBiteStep1(void *obj, int result);
static void EnemyEDFlamesBiteEnd(void *obj, int result);
static void EnemyEDFlamesAdditionalDamage(void *obj, int result);
static void EnemyEDFlamesAdditionalDamageDown(void *obj, int result);
static void EnemyEDFlamesFinish(void *obj, int result);
static void EnemyEDFlamesRevivalDamage(void *obj, int result);
static void EnemyEDFlamesRevivalDown(void *obj, int result);
static int do_use_light(sfObj *obj);
static void set_light(sfObj *obj);
static void remove_light(sfObj *obj);
static void move_light(sfObj *obj);

static const sgVec4 bite_pos = { 0.0f, -20.0f, 40.0f, 0.0f };           /* its mouth, from the bone of its head: there it holds his heart */
static EnemyFlamesSkeleton flames_skeleton[EN_FLA_FIRE_MAX] = {         /* the fires on its body, eight flames each */
    { 9, 8, 100, 1, 80.0f, 128.0f, { 0.0f, 30.0f, 20.0f } }, { 9, 8, 100, 1, 80.0f, 128.0f, { 0.0f, 30.0f, 0.0f } },
    { 10, 8, 70, 0, 60.0f, 96.0f, { 0.0f, 0.0f, 0.0f } }, { 11, 8, 80, 0, 60.0f, 96.0f, { 0.0f, 0.0f, 0.0f } },
    { 11, 8, 60, 0, 60.0f, 96.0f, { 0.0f, 0.0f, 0.0f } }, { 12, 8, 60, 0, 60.0f, 96.0f, { 0.0f, 0.0f, 0.0f } },
    { 12, 8, 60, 1, 60.0f, 96.0f, { 12.0f, 3.0f, -2.0f } }, { 13, 8, 60, 0, 60.0f, 96.0f, { 0.0f, 0.0f, 0.0f } },
    { 13, 8, 60, 1, 60.0f, 96.0f, { 28.0f, 0.0f, -1.0f } }, { 14, 8, 60, 0, 60.0f, 96.0f, { 0.0f, 0.0f, 0.0f } },
    { 16, 8, 40, 0, 60.0f, 96.0f, { 0.0f, 0.0f, 0.0f } }, { 17, 8, 60, 0, 60.0f, 96.0f, { 0.0f, 0.0f, 0.0f } },
    { 17, 8, 60, 1, 60.0f, 96.0f, { -12.0f, 3.0f, -2.0f } }, { 18, 8, 60, 0, 60.0f, 96.0f, { 0.0f, 0.0f, 0.0f } },
    { 18, 8, 60, 1, 60.0f, 96.0f, { -28.0f, 0.0f, -1.0f } }, { 19, 8, 60, 0, 60.0f, 96.0f, { 0.0f, 0.0f, 0.0f } },
    { 21, 8, 40, 0, 60.0f, 96.0f, { 0.0f, 0.0f, 0.0f } }
};
static EnemyGhostFeetParameter flames_feet = {
    { 31, 32 }, { 7, 4 }, { 24, 22 }, FLA_BONE_BODY,
    { 160.0f, 12.0f, 20.0f, RAD(60.0f), RAD(60.0f), RAD(30.0f), RAD(100.0f), 80.0f, 20.0f, 60.0f, 0.5f, 0.05f, 200.0f }
};
static EnemyGhostStainParameter flames_stain_parameter = { METER(0.6f), 200.0f, 3.0f, 1.0f, 2.0f, 6.0f, 1.0f };
static EnemyGhostFloatParameter flames_float_parameter = {
    METER(0.6f), METER(0.3f), 40.0f, 40.0f, 200.0f, 2.0f, 1.0f, 0.005f, 0.98f
};
static const EnemyRwMotion rw_both = { 32, 31, 1.2f, { { 0x7fff, EN_RW_BOTH_FEET_Z } } };      /* falling: moves so that its feet stay in place */
static const EnemySoundTypeControlData flames_sound = { EN_SOUND_TYPE_FLAMES, 1.0f, 1.0f, { SE_FLA_BURN } };
/* in these three move_speed is set when they are used */
static EnemyGhostInWallParameter flames_in_wall_parameter = { 0.5f, 0.005f, 0.1f, 0.0f, METER(5.0f), METER(2.0f), METER(0.3f) };
static EnemyGhostAppearFromWallParameter flames_from_wall_parameter = {
    EN_FLA_ANM_FROM_WALL, GHOST_ANIME_IN_PLACE, EN_FLA_ANM_NT3, 1, 0.0f, 24.0f, 100.0f, 400.0f, 200.0f, 0.1f, METER(-1.2f), 200, SE_FLA_WALL
};
static EnemyGhostAppearFromWallParameter oji_from_wall_parameter = {
    EN_FLA_ANM_FROM_WALL, GHOST_ANIME_IN_PLACE, EN_FLA_ANM_NT3, 1, 0.0f, 24.0f, 100.0f, 400.0f, 200.0f, 0.1f, METER(-1.2f), 200, SE_GHOST_WALL
};
/* in the order of EnemyFlamesStep */
static void (*flames_jump_table[EN_FLA_STEP_LEAVE])(sfObj *) = {
    EnemyFlamesControlInit, EnemyFlamesControlFloat, EnemyFlamesControlDescent, EnemyFlamesControlApproach, EnemyFlamesControlAttack,
    EnemyFlamesControlBite, EnemyFlamesControlConfront, EnemyFlamesControlInterval, EnemyFlamesControlInWall, EnemyFlamesControlFromWall,
    EnemyFlamesControlDamage, EnemyFlamesControlDown, EnemyFlamesControlExorcismDown, EnemyFlamesControlFinished, EnemyFlamesControlWait,
    EnemyFlamesControlEventWait, EnemyFlamesControlFlagWait, EnemyFlamesControlTest
};
static int damage_sound[2][4] = {                                       /* by EnemyObjType and EnemyBattleDamageSoundType */
    { SE_FLA_DAMAGE_S, SE_FLA_DAMAGE, SE_FLA_DAMAGE, SE_FLA_DAMAGE }, { SE_GHOST_DAMAGE_S, SE_GHOST_DAMAGE, SE_GHOST_DAMAGE, SE_GHOST_DAMAGE }
};
static sgVec4 light_color = { 1.0f, 0.5f, 0.1f, 1.0f };

/* Makes the ghost, unless it may not be here now, and chooses how it begins: as the game remembers it, or as the scene has placed it. */
// XBOX 0x00083400 PC 0x0047fb50
void EnemyFlamesConstruct(sfObj *obj)
{
    EnemyFlamesWork *ew;
    EnemyManageEntryType etype;
    int type;
    sfObj *tobj;
    EnemyManageDataOne *pe;

    EnemyObjConstruct(obj, ENEMY_KIND_FLAMES);
    tobj = EnemyControlSearchObjID(EnemyObjID(obj));
    if (tobj && EnemyObjCondition(tobj) != ENEMY_CONDITION_ERASE) {     /* it is here already */
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    EnemyGhostCommonCheckEnterStage(obj);
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL ||
        etype == ENEMY_MANAGE_ENTRY_TYPE_ANOTHER_SCENE) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }

    type = EnemyObjType(obj);
    EnemyObjCharaConstruct(obj, type, type);
    EnemyObjSetParameterType(obj, type);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyFlamesWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_FLAMES, type), EnemyParameterEndurance(ENEMY_KIND_FLAMES, type));
    EnemyObjSetCenterHeight(obj, METER(1.0f));
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_MIDDLE, EN_CL_TYPE_NORMAL, METER(0.3f));
    /* part 0 is where it can be hit; EN_CL_TTYPE_THROUGH switches that off while it is inside a wall or not there yet */
    EnemyClPartSetSphereFollowBone(obj, 0, 0, sg_vector_zero, METER(0.5f), EN_CL_TTYPE_ENEMY_TARGET);
    EnemyAnimeConstruct(obj, EN_FLA_ANM_NT);
    ew->animechange_hook = EnemyObjHookWorkAllocate(obj);
    ew->animeupdate_hook = EnemyObjHookWorkAllocate(obj);
    EnemyObjEntryAnimeChangeHook(obj, ew->animechange_hook, EnemyFlamesAnimeChangeHook);
    EnemyObjEntryAnimeUpdateHook(obj, ew->animeupdate_hook, EnemyFlamesAnimeUpdateHook);
    ew->rw_work = EnemyRwWorkAllocate(obj);
    ew->fm_work = EnemyFmWorkAllocate(obj);
    if (type == EN_FLA_TYPE_FIRE) EnemyFlamesParticleListConstruct(obj);
    if (!EnemyGhostCommonWorkConstruct(obj, FLA_BONE_BODY)) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
        EnemyObjCommitSuicide(obj);
        return;
    }
    ew->sound_control = EnemySoundTypeControlConstruct(obj, (EnemySoundTypeControlData *)&flames_sound);
    EnemyGhostCommonFeetInit(obj, &flames_feet);
    EnemyGhostCommonStainSetParameter(obj, &flames_stain_parameter);
    EnemyGhostCommonSetFloatParameter(obj, &flames_float_parameter);
    EnemyObjFlagSet(obj, ENEMY_FLAG_BLOOD_ENABLE);
    EnemyControlEntry(obj);
    set_light(obj);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);

    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) {
        EnemyFlamesDataExtract(obj);
        switch (EnemyObjCondition(obj)) {
        case ENEMY_CONDITION_DEAD:
            EnemyObjSetStep(obj, EN_FLA_STEP_FINISHED);
            break;
        case ENEMY_CONDITION_DYING:
            EnemyObjSetStep(obj, EN_FLA_STEP_DOWN);
            EnemyObjSetSubStep(obj, DOWN_REMEMBERED);
            break;
        default:                            /* it would be within 3 m of him: it begins inside the wall instead */
            if (EnemyMeasureTargetDistSq(EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER), EnemyObjCharaPos(obj)) < 600.0f * 600.0f) {
                EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
                EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
                EnemyObjSetStep(obj, EN_FLA_STEP_IN_WALL);
            }
            break;
        }
    } else if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_2) {    /* these two: never, no scene places it so */
        EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
        EnemyObjSetStep(obj, EN_FLA_STEP_EVENT_WAIT);
    } else if ((EnemyObjFirstStatus(obj) & ENEMY_PLACE_MASK) == ENEMY_PLACE_WAIT) {
        EnemyObjSetStep(obj, EN_FLA_STEP_WAIT);
    }
    /* it has come after him from another scene, or its place is inside a wall */
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_ANOTHERSCENE || EnemyClCheckInWall(EnemyObjCharaCenterPos(obj))) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyObjSetStep(obj, EN_FLA_STEP_IN_WALL);
    }
    ew->flame_force = 0.0f;
    ew->flame_force_rise = 0.0f;
    ew->flame_rise_mode = EN_FLA_FIRE_FALL;

    /* it may not be here yet (EnemyManageEntry): waits unseen. One that is pinned down is taken away instead */
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_FLAG_WAIT) {
        pe = EnemyManageDataAddress(EnemyObjID(obj));
        if (pe) {
            if (pe->condition == ENEMY_CONDITION_DEAD) {
                EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
                EnemyObjCommitSuicide(obj);
            } else {
                EnemyFlamesDataExtract(obj);
                EnemyObjSetCondition(obj, ENEMY_CONDITION_FLAGWAIT);
            }
        } else {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_FLAGWAIT);
        }
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyObjSetStep(obj, EN_FLA_STEP_FLAG_WAIT);
    } else if (type == EN_FLA_TYPE_OJI) {
        EVENT_FLAG_ON(EVENT_FLAMES_WITHOUT_FIRE_MET);
    }
}

/* Lights the fires on its bones. A fire that is not at the bone itself gets a bone of its own there. Type 0 only: particle_obj stays 0 for type 1. */
// XBOX 0x000813e0 PC 0x0047dc40
static void EnemyFlamesParticleListConstruct(sfObj *obj)
{
    EnemyFlamesWork *ew;
    EnemyFlamesParticleWork *ep;
    EnemyFlamesSkeleton *fs;
    EnemyParticleList *ppl;
    EnemyParticle *pp;
    sgBone *bone;
    sgBone *pbone;
    sgVec4 trans;
    int i;
    int j;
    float d;

    ew = EnemyObjWork(obj);
    ew->particle_obj = EnemySubObjAllocate();
    if (!ew->particle_obj) return;
    ep = EnemySubObjWorkAllocate(ew->particle_obj, sizeof(EnemyFlamesParticleWork));
    sfAllocateListConstruct(&ep->local_bones, sizeof(sgBone));
    fs = flames_skeleton;
    ppl = ep->plist;
    for (i = 0; i < sizeof(flames_skeleton) / sizeof(flames_skeleton[0]); i++, ppl++, fs++) {
        pbone = EnemyObjGetCharaBone(obj, fs->bone_name);
        if (fs->local_flag) {
            bone = sfAllocateListAllocate(&ep->local_bones);
            sgBoneConstruct(bone);
            sgBoneSetParent(bone, pbone);
            sgVector3CopyW0(trans, fs->pos);
            sgBoneSetLocalTrans(bone, trans);
            sgBoneSetLocalRot(bone, sg_vector_unit_w);
        } else {
            bone = pbone;
        }
        EnemyParticleListConstruct(ppl, bone);
        d = 1.0f / itof(fs->particle_num);
        for (j = 0; j < fs->particle_num; j++) {
            pp = EnemyParticleAllocate(ppl);
            /* BUG (original), probably: i for j in the last argument, how long the flame has been burning. So the eight flames of a fire, which live
               for a second each, all rise and fade together instead of one after the other */
            if (pp) EnemyParticleFlameConstruct(pp, fs->width, fs->height, d, itof(fs->tex_rate) * 0.01f, 0.6f, 0.1f, 0.3f, itof(i) * d);
        }
        EnemyParticleFlameChangeForce(ppl, 0.0f);
    }
}

// XBOX 0x000815c0 PC 0x0047dde0
static void EnemyFlamesParticleListDestruct(sfObj *obj)
{
    EnemyFlamesWork *ew;
    EnemyFlamesParticleWork *ep;
    sgBone *bone;
    sgBone *nbone;
    int i;

    ew = EnemyObjWork(obj);
    if (!ew->particle_obj) return;
    ep = (EnemyFlamesParticleWork *)ew->particle_obj->work_pt0;
    for (i = 0; i < EN_FLA_FIRE_MAX; i++) EnemyParticleListDestruct(&ep->plist[i]);
    bone = sfAllocateListTop(&ep->local_bones);
    while (bone) {
        nbone = sfAllocateListNext(&ep->local_bones, bone);
        sgBoneDestruct(bone);
        sfAllocateListFree(&ep->local_bones, bone);
        bone = nbone;
    }
    EnemySubObjDestruct(ew->particle_obj);
    ew->particle_obj = 0;
}

// XBOX 0x00081650 PC 0x0047de70
static void EnemyFlamesParticleListMove(sfObj *obj)
{
    EnemyFlamesWork *ew;
    EnemyFlamesParticleWork *ep;
    int i;

    ew = EnemyObjWork(obj);
    if (!ew->particle_obj) return;
    ep = (EnemyFlamesParticleWork *)ew->particle_obj->work_pt0;
    for (i = 0; i < EN_FLA_FIRE_MAX; i++) {
        EnemyParticleFlameChangeForce(&ep->plist[i], ew->flame_force);
        EnemyParticleListMoveAll(&ep->plist[i]);
    }
}

// XBOX 0x00081690 PC 0x0047dec0
static void EnemyFlamesParticleListDraw(sfObj *obj)
{
    EnemyFlamesWork *ew;
    EnemyFlamesParticleWork *ep;
    int i;

    ew = EnemyObjWork(obj);
    if (!ew->particle_obj) return;
    ep = (EnemyFlamesParticleWork *)ew->particle_obj->work_pt0;
    for (i = 0; i < EN_FLA_FIRE_MAX; i++) EnemyParticleListDrawAll(&ep->plist[i]);
}

/* Another animation can bring another skeleton: the fires move over to its bones. */
// XBOX 0x000816d0 PC 0x0047df00
static void EnemyFlamesAnimeChangeHook(sfObj *obj)
{
    EnemyFlamesWork *ew;
    EnemyFlamesParticleWork *ep;
    EnemyFlamesSkeleton *fs;
    sgBone *bone;
    sgBone *pbone;
    int i;

    ew = EnemyObjWork(obj);
    if (!ew->particle_obj) return;
    ep = (EnemyFlamesParticleWork *)ew->particle_obj->work_pt0;
    fs = flames_skeleton;
    bone = 0;
    for (i = 0; i < EN_FLA_FIRE_MAX; i++, fs++) {
        pbone = EnemyObjGetCharaBone(obj, fs->bone_name);
        if (!fs->local_flag) {
            EnemyParticleListChangeParent(&ep->plist[i], pbone);
        } else {
            bone = sfAllocateListNext(&ep->local_bones, bone);
            sgBoneReplaceParent(bone, pbone);
        }
    }
}

static void EnemyFlamesAnimeUpdateHook(sfObj *obj)
{
}

// XBOX 0x00085bf0 PC 0x00482320
void EnemyFlamesHandle(sfObj *obj)
{
    EnemyFlamesWork *ew;

    ew = EnemyObjWork(obj);
    EnemyObjCommonHandle(obj);
    EnemyFlamesControl(obj);
    EnemyGhostCommonHeightControl(obj);
    EnemyRwMove(obj, ew->rw_work);
    EnemyFmMove(obj, ew->fm_work);
    EnemyAnimeProcess(obj);
    EnemyFlamesParticleListMove(obj);
    EnemyClExecMoveCenter(obj);
    EnemyGhostCommonHandle(obj);
    move_light(obj);
    EnemySystemPutAway();
    if (EnemyCheckConditionForDraw(obj)) EnemyGhostCommonDrawCharacter(obj);
    else EnemyObjCharaErase(obj);
}

/* Draws the fires; FLAMES has no threads to the wall (EnemyGhostCommonDraw). */
// XBOX 0x00081770 PC 0x0047dfa0
void EnemyFlamesDraw(sfObj *obj)
{
    if (EnemyCheckConditionForDraw(obj)) {
        EnemyGhostCommonDraw(obj);
        EnemyObjDrawCommonHandle(obj);
        EnemyFlamesParticleListDraw(obj);
        EnemySystemPutAway();
    }
}

// XBOX 0x00083780 PC 0x0047fee0
void EnemyFlamesDestruct(sfObj *obj)
{
    EnemyFlamesWork *ew;

    EnemySystemPrepare();
    if (EnemyObjCondition(obj) != ENEMY_CONDITION_DEAD && EnemyObjStep(obj) != EN_FLA_STEP_WAIT && EnemyObjStep(obj) != EN_FLA_STEP_EVENT_WAIT) {
        EnemyObjSetStep(obj, EN_FLA_STEP_LEAVE);        /* for EnemyFlamesDataPreserve */
    }
    EnemyFlamesDataPreserve(obj);
    EnemyGhostCommonWorkDestruct(obj);
    EnemySoundTypeRemoveAll(obj);
    remove_light(obj);
    ew = EnemyObjWork(obj);
    EnemySoundTypeControlDestruct(ew->sound_control);
    EnemyFlamesParticleListDestruct(obj);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

/* Remembers it, for as long as the player is elsewhere or for a saved game, but only once he has met it: besides what all enemies keep, its health,
   when it gets up, and how it lies. */
// XBOX 0x000817a0 PC 0x0047dfd0
void EnemyFlamesDataPreserve(sfObj *obj)
{
    EnemyFlamesWork *ew;
    EnemyManageDataOne *pe;
    sfWork td;

    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_ANOTHERSCENE:
        EnemyGhostCommonAnotherDataPreserve(obj);
        break;
    case ENEMY_CONDITION_ERASE:
        break;
    default:
        if (EnemyObjStep(obj) == EN_FLA_STEP_WAIT || EnemyObjStep(obj) == EN_FLA_STEP_EVENT_WAIT) break;
        if (EnemyManageDataAddress(EnemyObjID(obj))) break;
        if (EnemyObjType(obj) == EN_FLA_TYPE_FIRE) {
            if (!EVENT_FLAG_CHECK(EVENT_FR06_FILM_OVER)) break;
        } else {
            if (!EVENT_FLAG_CHECK(EVENT_FLAMES_WITHOUT_FIRE_MET)) break;
        }
        ew = EnemyObjWork(obj);
        pe = EnemyManageDataEntry();
        EnemyManageDataPreserveCommon(obj, pe);
        pe->hp = EnemyBattleHP(obj);
        td.f = EnemyGhostCommonDownTimer(obj);
        pe->work[0] = td;
        td.si = ew->falling_direction;
        pe->work[1] = td;
        if (EnemyObjStep(obj) == EN_FLA_STEP_LEAVE) pe->condition = ENEMY_CONDITION_ANOTHERSCENE;
        break;
    }
}

/* What EnemyFlamesDataPreserve kept. The memory is erased: from now on the object counts. */
// XBOX 0x00081880 PC 0x0047e0b0
void EnemyFlamesDataExtract(sfObj *obj)
{
    EnemyManageDataOne *pe;
    int anime;
    float t;

    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    EnemyBattleResetHP(obj, (pe->hp));
    anime = pe->anime;
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) {
        EnemyAnimeSetForce(obj, anime);
        EnemyAnimeSetFrame(obj, -1);
        EnemyAnimeProcess(obj);
    } else {
        t = pe->work[0].f;
        if (t > 0.0f) {                                 /* it still lay on the floor */
            EnemyFlamesWork *ew;
            ew = EnemyObjWork(obj);
            EnemyAnimeSetForce(obj, anime);
            EnemyAnimeSetFrame(obj, -1);
            EnemyAnimeProcess(obj);
            EnemyGhostCommonSetDownTimer(obj, t);
            ew->falling_direction = pe->work[1].si;
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        }
    }
    EnemyManageDataEraseDirect(pe);
    EnemyObjSetStep(obj, EN_FLA_STEP_INIT);
}

// XBOX 0x00081940 PC 0x0047e170
static void EnemyFlamesAnimeSet(sfObj *obj, int anime)
{
    EnemyFlamesWork *ew;
    EnemyRwMotion *prw;
    float s;                                            /* seconds it takes to blend in */
    int old_anime;

    ew = EnemyObjWork(obj);
    old_anime = EnemyObjAnimeNum(obj);
    s = 0.3f;
    if (anime == EN_FLA_ANM_BACK || old_anime == EN_FLA_ANM_BACK) s = 1.0f;
    else if (old_anime == EN_FLA_ANM_TDM || old_anime == EN_FLA_ANM_TDM + 1) s = 0.5f;
    if (anime == old_anime) {
        if (EnemyAnimeMixerRatio(obj) < 0.2f) return;
        switch (anime) {                                /* hits begin again; the others just go on */
        case EN_FLA_ANM_DM: case EN_FLA_ANM_DM + 1: case EN_FLA_ANM_DM + 2: case EN_FLA_ANM_DM + 3: case EN_FLA_ANM_DM + 4:
        case EN_FLA_ANM_DM + 5: case EN_FLA_ANM_DM + 6: case EN_FLA_ANM_DDM: case EN_FLA_ANM_DDM + 1:
            EnemyObjSetAnimeNum(obj, ANIME_RESTART);
            break;
        default:
            return;
        }
    }
    EnemyAnimeSetInterWithTime(obj, anime, s);
    prw = 0;
    switch (anime) {
    case EN_FLA_ANM_XX: case EN_FLA_ANM_XX + 1: case EN_FLA_ANM_XX + 2: case EN_FLA_ANM_XX + 3: case EN_FLA_ANM_XX + 4:
    case EN_FLA_ANM_XX + 5: case EN_FLA_ANM_XX + 6: case EN_FLA_ANM_XXC: case EN_FLA_ANM_XXC + 1:
        prw = (EnemyRwMotion *)&rw_both;
        break;
    }
    EnemyRwMotionSet(ew->rw_work, prw);
    EnemyFmMotionSet(ew->fm_work, 0);
    switch (anime) {
    case EN_FLA_ANM_ATT1: case EN_FLA_ANM_ATT2: case EN_FLA_ANM_BITE1: case EN_FLA_ANM_BITE2: case EN_FLA_ANM_BITE3:
        EnemyAnimeSetSpeed(obj, 1.0f - 0.5f * ew->slowly);
        break;
    }
}

/* Its endurance comes back; when that is full, its health too, half as fast, but only while down_count is not 0: it has got up with health left.
   Nothing while it is hurt, lies or gets up. */
// XBOX 0x00081a70 PC 0x0047e280
static void EnemyFlamesRecover(sfObj *obj)
{
    EnemyFlamesWork *ew;
    float heal;
    float dt;

    ew = EnemyObjWork(obj);
    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_RISE: case ENEMY_CONDITION_DAMAGE: case ENEMY_CONDITION_DYING: case ENEMY_CONDITION_DEAD:
        break;
    default:
        dt = EnemySecondPerFrame();
        heal = EnemyParameterAutoRecover(ENEMY_KIND_FLAMES, EnemyObjParameterType(obj)) * dt;
        if (EnemyBattleIsEnduranceFull(obj) && ew->down_count) EnemyBattleAddHP(obj, heal * 0.5f);
        else EnemyBattleAddEndurance(obj, heal);
        break;
    }
}

/* Moves it by `moves`, its speed, and changes that: toward `target` (MOVE, BITE), with a top speed that is higher while the player looks away; it
   slows down by itself in all modes but BITE. */
// XBOX 0x00081b00 PC 0x0047e310
static void EnemyFlamesMoveControl(sfObj *obj)
{
    EnemyFlamesWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 vec;
    float d;
    float d2;
    float dt;
    float dr;                                           /* how much of its speed is left after this frame */
    int m;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    dt = EnemySecondPerFrame();
    dr = EnemyReverseDT();
    m = EnemyGhostCommonMoveMode(obj);
    switch (EnemyObjMode(obj)) {
    case EN_FLA_MODE_MOVE:
        d2 = METER(1.0f) * dt;                          /* how much faster it can get in this frame */
        break;
    case EN_FLA_MODE_BITE:
        d2 = METER(4.0f) * dt;
        dr = 1.0f;
        break;
    case EN_FLA_MODE_DAMAGE:
        dr = (dr * dr) * (dr * dr);     /* MATCH: the second pair of brackets; without it 206 bytes differ */
        dr = dr * dr;
    /* fall through */
    case EN_FLA_MODE_FLOAT:
        m = GHOST_MOVE_ANY;
        break;
    case EN_FLA_MODE_SEIZE:
    case EN_FLA_MODE_FINISHED:
    case EN_FLA_MODE_WALL:
        sgVectorClear(ew->moves);
        return;
    }
    if (m != GHOST_MOVE_ANY) {
        EnemyGhostCommonSearchPathDirect(obj, tpos, ew->target, pos, METER(0.3f), METER(2.0f));
        sgVector3Sub(vec, tpos, pos);
        vec[1] = 0.0f;
        /* BUG (original): the length of `moves` is taken, not that of `vec`, which is to be limited. So as long as it hardly moves it is not limited
           at all, and it has its full speed at once instead of gaining it little by little */
        d = sgMathSqrtF(sgSquareSum2(ew->moves[0], ew->moves[2]));
        if (d > d2) sgVector3Scale(vec, vec, d2 / d);
        sgVector3Add(ew->moves, ew->moves, vec);
        d = ew->moves[0] * ew->moves[0] + ew->moves[2] * ew->moves[2];
        if (m == GHOST_MOVE_SLOW) d2 = EnemyParameterMoveSpeed(ENEMY_KIND_FLAMES, EnemyObjParameterType(obj));
        else d2 = EnemyParameterMoveSpeed2(ENEMY_KIND_FLAMES, EnemyObjParameterType(obj));
        d2 *= 1.0f - 0.8f * ew->slowly;
        if (d > d2 * d2) {
            d = sgMathDivSqrtF(d2, d);
            ew->moves[0] *= d;
            ew->moves[2] *= d;
        }
    }
    sgVector3Scale(vec, ew->moves, dt);
    EnemyClAddMove(obj, vec);
    sgVector3Scale(ew->moves, ew->moves, dr);
}

/* How much room it takes: grows back to its size, 30 cm in a second, or to half as much more while it holds him. It never shrinks here. */
// XBOX 0x00081d60 PC 0x0047e5f0
static void change_size(sfObj *obj)
{
    float r;
    float t;

    if (EnemyObjMode(obj) == EN_FLA_MODE_BITE) return;
    r = EnemyClMovePartSize(obj);
    t = METER(0.3f);
    if (EnemyObjMode(obj) == EN_FLA_MODE_SEIZE) t *= 1.5f;
    else if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) t = 0.0f;
    if (r < t) {
        r = sgMathMinF(r + METER(0.3f) * EnemySecondPerFrame(), t);
        EnemyClMovePartChangeSize(obj, r);
    }
}

/* How much it burns (EnemyFlamesFireMode). Rising and falling take a second. */
// XBOX 0x00081e10 PC 0x0047e6a0
static void change_force(sfObj *obj)
{
    EnemyFlamesWork *ew;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    if (EnemyObjType(obj) == EN_FLA_TYPE_OJI) {
        ew->flame_force = 1.0f;
        return;
    }
    dt = EnemySecondPerFrame();
    switch (ew->flame_rise_mode) {
    case EN_FLA_FIRE_RISE:
        ew->flame_force += dt;
        if (ew->flame_force >= 1.0f) ew->flame_rise_mode = EN_FLA_FIRE_BURN;
        ew->flame_force_rise = 0.0f;
        break;
    case EN_FLA_FIRE_FALL:
        ew->flame_force = sgMathMaxF(ew->flame_force - dt, 0.0f);
        ew->flame_force_rise = 0.0f;
        break;
    case EN_FLA_FIRE_BURN:
        sgMathNoise1f(&ew->flame_force, &ew->flame_force_rise, 1.0f, 0.02f, 1.0f, 0.005f, 0.9f);
        ew->flame_force = sgMathClampF(ew->flame_force, 0.0f, 1.0f);
        break;
    case EN_FLA_FIRE_HP:
        d = 0.2f + 0.003f * EnemyBattleHPRate(obj);
        sgMathNoise1f(&ew->flame_force, &ew->flame_force_rise, d, 0.02f, 1.0f, 0.005f, 0.9f);
        ew->flame_force = sgMathClampF(ew->flame_force, 0.0f, 1.0f);
        break;
    case EN_FLA_FIRE_FULL:
        ew->flame_force = sgMathMinF(ew->flame_force + dt, 1.0f);
        ew->flame_force_rise = 0.0f;
        break;
    }
}

static void EnemyFlamesControl(sfObj *obj)
{
    EnemyObjWork(obj);
    EnemyFlamesSetExtentDamage(obj);
    EnemyFlamesCheckExorcismDamage(obj);
    EnemyFlamesSetEventDamageCheck(obj);
    change_size(obj);
    change_force(obj);
    flames_jump_table[EnemyObjStep(obj)](obj);
    EnemyFlamesMoveControl(obj);
    EnemyFlamesRecover(obj);
}

// XBOX 0x00082040 PC 0x0047e850
static void EnemyFlamesControlInit(sfObj *obj)
{
    EnemyObjSetStep(obj, EN_FLA_STEP_FLOAT);
}

/* Floats 2 m up, until he comes near: within 10 m if it is on the screen, else 2.5 m; or until it has been off the screen or in a wall for five
   seconds in all. */
// XBOX 0x00083820 PC 0x0047ff80
static void EnemyFlamesControlFloat(sfObj *obj)
{
    EnemyFlamesWork *ew;
    float *pos;
    float dt;
    float dist;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyFlamesAnimeSet(obj, EN_FLA_ANM_NT);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjSetMode(obj, EN_FLA_MODE_FLOAT);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeight(obj, METER(-2.0f));
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
        EnemyFlamesSoundStart(obj);
        ew->timer = 5.0f;
        ew->flame_rise_mode = EN_FLA_FIRE_HP;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case FLOAT_WAIT:
        if ((EnemyClCheckInWall(pos) || EnemyCheckCharaClip(obj)) && (ew->timer -= dt) <= 0.0f) {
            EnemyObjSetStep(obj, EN_FLA_STEP_DESCENT);
            break;
        }
        dist = EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER);
        if ((dist < METER(10.0f) && !EnemyCheckCharaClip(obj)) || dist < METER(2.5f)) EnemyObjSetStep(obj, EN_FLA_STEP_DESCENT);
        break;
    }
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, RAD(30.0f) * dt);
}

/* Flares up, comes down to 1.2 m and heads for him, until it is within 2.5 m. */
// XBOX 0x00083a10 PC 0x00480150
static void EnemyFlamesControlDescent(sfObj *obj)
{
    EnemyFlamesWork *ew;
    float *pos;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyFlamesAnimeSet(obj, EN_FLA_ANM_MOVE);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjSetMode(obj, EN_FLA_MODE_MOVE);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_SLOW);
        EnemyGhostCommonResetHeight(obj, METER(-1.2f));
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_SLOW);
        EnemyFlamesSoundStart(obj);
        ew->flame_rise_mode = EN_FLA_FIRE_RISE;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case DESCENT_COME_DOWN:
        if (EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(2.5f)) EnemyObjSetStep(obj, EN_FLA_STEP_APPROACH);
        break;
    }
    sgVectorCopy(ew->target, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER));
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, RAD(45.0f) * dt);
}

/* Comes closer while he looks at it, and attacks within 1.2 m. If he does not look at it: CONFRONT. If something is in the way it floats over that
   (APPROACH_OVER), or gives up (FLOAT) when he is more than 5 m away. */
// XBOX 0x00083ba0 PC 0x004802e0
static void EnemyFlamesControlApproach(sfObj *obj)
{
    EnemyFlamesWork *ew;
    sgVec4 pos;
    sgVec4 ppos;
    sgVec4 dir;
    float dt;
    float dist;
    sgVec4 p1;
    sgVec4 p2;

    ew = EnemyObjWork(obj);
    EnemyObjGetCharaPos(obj, pos);
    sgVectorCopy(ppos, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER));
    sgVectorCopy(ew->target, ppos);
    pos[1] -= METER(0.2f);
    ppos[1] -= METER(0.2f);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyFlamesAnimeSet(obj, EN_FLA_ANM_MOVE);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyObjSetMode(obj, EN_FLA_MODE_MOVE);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeight(obj, METER(-1.0f));
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_SLOW);
        EnemyFlamesSoundStart(obj);
        ew->flame_rise_mode = EN_FLA_FIRE_RISE;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case APPROACH_COME:
        EnemyQuatToVectorZ(dir, EnemyObjCharaRot(obj));
        if (EnemyGetPlayerDirDiff2XZ(ENEMY_PLAYER_TYPE_PLAYER, dir) > -COS75) {        /* he does not look at it: more than 75 degrees aside */
            EnemyObjSetStep(obj, EN_FLA_STEP_CONFRONT);
            break;
        }
        dist = EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER);
        if (EnemyClCheckHitOnlyWall(0, pos, ppos)) {
            if (dist > METER(5.0f)) {
                EnemyObjSetStep(obj, EN_FLA_STEP_FLOAT);
                break;
            }
            /* is the way free 2 m higher up? BUG (original): both points are its own place (p2 should be his, ppos), so it never finds a wall. It
               rises before a whole wall too, for nothing, and floats there without attacking until nothing is between them any more */
            sgVectorCopy(p1, pos);
            sgVectorCopy(p2, pos);
            p1[1] -= METER(2.0f);
            p2[1] -= METER(2.0f);
            if (!EnemyClCheckHitOnlyWall(0, p1, p2)) {
                EnemyGhostCommonSetHeight(obj, METER(-2.0f));
                EnemyObjNextSubStep(obj);
                break;
            }
        }
        if (dist < METER(1.2f) && EnemyFlamesCheckCanAttack(obj)) EnemyObjSetStep(obj, EN_FLA_STEP_ATTACK);
        break;
    case APPROACH_OVER:                                 /* over what is in the way */
        if (!EnemyClCheckHitOnlyWall(0, pos, ppos)) {
            EnemyGhostCommonResetHeight(obj, METER(-1.0f));
            EnemyObjPrevSubStep(obj);
        } else if (EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER) > METER(5.0f)) {
            EnemyObjSetStep(obj, EN_FLA_STEP_FLOAT);
        }
        break;
    }
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, RAD(45.0f) * dt);
}

/* Strikes with its hand, in one of two ways, going on toward him; then CONFRONT. If it has lost health and he looks at it, it bites instead. */
// XBOX 0x00083eb0 PC 0x004805d0
static void EnemyFlamesControlAttack(sfObj *obj)
{
    EnemyFlamesWork *ew;
    float *pos;
    sgVec4 tpos;
    int sf;                                             /* from this frame of the animation on its hand hurts */
    int sd;                                             /* the sound of its strike */
    BattleAttackKind bk;
    float dt;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        if (EnemyBattleHPRate(obj) < 100.0f && EnemyFlamesCheckCanAttack(obj)) {
            sgVec4 dir;
            EnemyQuatToVectorZ(dir, EnemyObjCharaRot(obj));
            if (EnemyGetPlayerDirDiff2XZ(ENEMY_PLAYER_TYPE_PLAYER, dir) < -COS45) {
                EnemyObjSetStep(obj, EN_FLA_STEP_BITE);
                return;
            }
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        if (sgMathRandF() < 0.6f) EnemyFlamesAnimeSet(obj, EN_FLA_ANM_ATT1);
        else EnemyFlamesAnimeSet(obj, EN_FLA_ANM_ATT2);
        EnemyClSetPriority(obj, EN_CL_PRIO_FEATHER);
        EnemyObjSetMode(obj, EN_FLA_MODE_MOVE);
        EnemyFlamesSetAttackCommand(obj, 1.0f);
        ew->flame_rise_mode = EN_FLA_FIRE_RISE;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case ATTACK_STRIKE:
        if (EnemyAnimeIsEndSoon(obj, 0.5f)) {
            EnemyBattleAttackEnd(obj, 0);
            EnemyObjSetStep(obj, EN_FLA_STEP_CONFRONT);
            return;
        }
        break;
    }
    sgVectorCopy(ew->target, EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER));
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, RAD(90.0f) * dt);
    if (EnemyObjAnimeNum(obj) == EN_FLA_ANM_ATT1) {
        sf = 9;
        bk = BAK_FLAMES_ATT1;
        sd = SE_FLA_ATT1;
        if (EnemyAnimeIsOverFrame(obj, sf)) EnemySoundCallTX(obj, sd);
    } else {
        sf = 20;
        bk = BAK_FLAMES_ATT2;
        sd = SE_FLA_ATT2;
        if (EnemyAnimeIsOverFrame(obj, sf)) EnemySoundCallTX(obj, sd);
    }
    if (EnemyAnimeIsOverFrame(obj, sf)) EnemySoundCallTX(obj, sd);      /* once more: the sound starts twice in the same frame */
    if (EnemyAnimeNowFrame(obj) >= sf && EnemyBattleAttackStart(obj, 0, bk, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE)) {
        EnemyObjGetCharaBonePos(obj, FLA_BONE_HAND, tpos);
        EnemyBattleAttackChangePos(obj, 0, tpos, 80.0f);
    }
}

/* Bites him: goes for him, and if it gets hold of his heart (EnemyEDFlamesBiteStep1), holds him for up to 4 seconds. If it strikes back (counter), it
   turns to him four times as fast, and a hit on the way only costs health. */
// XBOX 0x00084200 PC 0x00480910
static void EnemyFlamesControlBite(sfObj *obj)
{
    EnemyFlamesWork *ew;
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 vec2;
    float dt;
    float d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyFlamesAnimeSet(obj, EN_FLA_ANM_BITE1);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY);
        EnemyGhostCommonSetHeightTarget(obj, ppos[1] - METER(1.0f));
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyClSetPriority(obj, EN_CL_PRIO_FEATHER);
        if (ew->counter) EnemyObjSetCondition(obj, ENEMY_CONDITION_INVINCIBLE);
        else EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyObjSetMode(obj, EN_FLA_MODE_BITE);
        EnemyClMovePartChangeSize(obj, METER(0.15f));
        EnemyFlamesSetAttackCommand(obj, 2.0f);
        ew->flame_rise_mode = EN_FLA_FIRE_RISE;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case BITE_GO:
        sgVectorCopy(ew->target, ppos);
        d = RAD(90.0f) * dt;
        if (ew->counter) d *= 4.0f;
        EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, d);
        d = EnemyParameterMoveSpeed(ENEMY_KIND_FLAMES, EnemyObjParameterType(obj)) * dt;
        EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
        sgVector3Sub(vec2, ppos, pos);
        vec2[1] = 0.0f;
        sgVector3Normalize(vec2, vec2);
        d *= sgVector3Dot(vec, vec2);
        sgVector3Scale(vec, vec, d);
        EnemyClAddMove(obj, vec);
        EnemyEventSet(EnemyEDAnimeIsEnd, obj, EnemyEDFlamesBiteStep1, obj);
        break;
    case BITE_HOLD:                                     /* until he gets free */
        ew->timer -= dt;
        sgQuatMulVector(tpos, EnemyObjCharaRot(obj), ew->attack_pos);
        sgVector3Add(tpos, EnemyObjCharaPos(obj), tpos);
        if (!EnemyGhostCommonPlayerBattleHitSetHeartPos(tpos)) {
            EnemyGhostCommonSoundStop(obj);
            EnemyFlamesAnimeSet(obj, EN_FLA_ANM_BITE3);
            EnemyObjNextSubStep(obj);
        }
        break;
    case BITE_LET_GO:
    case BITE_MISSED:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDFlamesBiteEnd, obj);
        break;
    }
}

/* Tries to get before the player's eyes: to a place 2.5 m from him, a little to the side he looks to. When they face each other: APPROACH. After two
   seconds, or if he bumps into it, it attacks if he is within 1.2 m. */
// XBOX 0x000845f0 PC 0x00480cf0
static void EnemyFlamesControlConfront(sfObj *obj)
{
    EnemyFlamesWork *ew;
    float *pos;
    float *ppos;
    sgVec4 dir;
    sgVec4 vec;
    sgVec4 trot;
    float dt;
    float dist;
    float d;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyFlamesAnimeSet(obj, EN_FLA_ANM_NT);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyObjSetMode(obj, EN_FLA_MODE_MOVE);
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_SLOW);
        EnemyGhostCommonResetHeight(obj, METER(-1.0f));
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_SLOW);
        EnemyFlamesSoundStart(obj);
        ew->flame_rise_mode = EN_FLA_FIRE_RISE;
        ew->timer = 0.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case CONFRONT_GO:
        sgVector3Sub(vec, pos, ppos);
        vec[1] = 0.0f;
        EnemyCalcRotFrontVector(trot, vec);
        sgQuatSlerp(trot, trot, EnemyGetPlayerRot(ENEMY_PLAYER_TYPE_PLAYER), 0.4f);
        EnemyQuatToVectorZ(vec, trot);
        sgVector3Scale(vec, vec, METER(2.5f));
        sgVector3Add(ew->target, ppos, vec);
        EnemyQuatToVectorZ(dir, EnemyObjCharaRot(obj));
        d = EnemyGetPlayerDirDiff2XZ(ENEMY_PLAYER_TYPE_PLAYER, dir);
        dist = EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER);
        if (((ew->timer += dt) >= 2.0f || EnemyClCheckLastCollidePlayer(obj)) && dist < METER(1.2f) && EnemyFlamesCheckCanAttack(obj)) {
            EnemyObjSetStep(obj, EN_FLA_STEP_ATTACK);
        } else if (dist > METER(5.0f)) {
            if (EnemyClCheckHitOnlyWall(0, pos, ppos)) EnemyObjSetStep(obj, EN_FLA_STEP_FLOAT);
        } else if (d < -COS15) {
            EnemyObjSetStep(obj, EN_FLA_STEP_APPROACH);
        }
        break;
    }
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, RAD(60.0f) * dt);
}

/* Keeps away from the player: floats backwards until it is 7 m from him, for five seconds at most. If he is within 1.2 m
   then, it attacks if it may; otherwise it stays there a while. */
// XBOX 0x000848d0 PC 0x00481000
static void EnemyFlamesControlInterval(sfObj *obj)
{
    EnemyFlamesWork *ew;
    float *pos;
    sgVec4 vec;
    float *rot;                                         /* never read */
    sgVec4 trot;
    float dt;
    float dist;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    rot = EnemyObjCharaRot(obj);
    dt = EnemySecondPerFrame();
    dist = EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyFlamesAnimeSet(obj, EN_FLA_ANM_BACK);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        EnemyObjSetMode(obj, EN_FLA_MODE_MOVE);
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CIRCLELIMIT);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonResetHeight(obj, METER(-1.2f));
        EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_SLOW);
        EnemyFlamesSoundStart(obj);
        ew->flame_rise_mode = EN_FLA_FIRE_BURN;
        ew->timer = 5.0f;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case INTERVAL_AWAY:
        sgVector3Sub(vec, pos, EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER));
        vec[1] = 0.0f;
        EnemyCalcRotFrontVector(trot, vec);
        EnemyClSetTargetEvadeWall(ew->target, pos, trot, METER(2.5f));
        if (dist > METER(7.0f) || (ew->timer -= dt) <= 0.0f) {
            if (dist < METER(1.2f)) {
                if (EnemyFlamesCheckCanAttack(obj)) {
                    EnemyObjSetStep(obj, EN_FLA_STEP_ATTACK);
                } else {
                    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
                    if (EnemyObjType(obj) == EN_FLA_TYPE_OJI) EnemySoundCallT(obj, SE_GHOST_VOICE);
                    EnemyFlamesAnimeSet(obj, EN_FLA_ANM_NT3);
                    ew->timer = 1.0f + 5.0f * sgMathRandF();
                    EnemyObjSetSubStep(obj, INTERVAL_STAY_CLOSE);
                }
            } else {
                EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
                EnemyFlamesAnimeSet(obj, EN_FLA_ANM_NT2);
                ew->flame_rise_mode = EN_FLA_FIRE_FULL;
                EnemyObjSetSubStep(obj, INTERVAL_STAY);
            }
        }
        break;
    case INTERVAL_STAY:
        sgVectorCopy(ew->target, pos);
        if (dist < METER(1.2f) && EnemyAnimeFrameRatio(obj) > 0.5f) {
            EnemyObjSetStep(obj, EN_FLA_STEP_APPROACH);
        } else if (EnemyAnimeIsEnd(obj)) {
            if (dist > METER(7.0f)) EnemyObjSetStep(obj, EN_FLA_STEP_FLOAT);
            else if (dist < METER(2.5f)) EnemyObjSetStep(obj, EN_FLA_STEP_CONFRONT);
            else if (sgMathRandF() < 0.5f) EnemyAnimeSetFrame(obj, 0);
            else EnemyObjSetStep(obj, EN_FLA_STEP_APPROACH);
        }
        break;
    case INTERVAL_STAY_CLOSE:                           /* close to him, when it could not attack */
        sgVectorCopy(ew->target, pos);
        if (dist < METER(1.2f) && EnemyAnimeFrameRatio(obj) > 0.5f) {
            EnemyObjSetStep(obj, EN_FLA_STEP_APPROACH);
        } else if ((ew->timer -= dt) <= 0.0f) {
            if (dist > METER(7.0f)) EnemyObjSetStep(obj, EN_FLA_STEP_FLOAT);
            else if (dist < METER(2.5f)) EnemyObjSetStep(obj, EN_FLA_STEP_CONFRONT);
            else EnemyObjSetStep(obj, EN_FLA_STEP_DESCENT);
        }
        break;
    }
    EnemyObjTurnToPlayerHorizontalLimitAngle(obj, ENEMY_PLAYER_TYPE_PLAYER, pos, RAD(30.0f) * dt);
}

/* Moves about inside the wall, its fire out, to where it can come out in front of the player. Nothing can hit it meanwhile. */
// XBOX 0x00082050 PC 0x0047e860
static void EnemyFlamesControlInWall(sfObj *obj)
{
    EnemyFlamesWork *ew;

    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        ew = EnemyObjWork(obj);
        ew->flame_rise_mode = EN_FLA_FIRE_FALL;
        EnemyObjSetMode(obj, EN_FLA_MODE_WALL);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
    }
    flames_in_wall_parameter.move_speed = EnemyParameterMoveSpeed2(ENEMY_KIND_FLAMES, EnemyObjParameterType(obj));
    if (!EnemyCheckConditionForDraw(obj) || EnemyCheckCharaClip(obj)) flames_in_wall_parameter.move_speed *= 10.0f;      /* where nobody sees it */
    switch (EnemyGhostCommonInWall(obj, &flames_in_wall_parameter)) {
    case GHOST_IN_WALL_READY:
    case GHOST_IN_WALL_THIN:
        EnemyObjSetStep(obj, EN_FLA_STEP_FROM_WALL);
        break;
    case GHOST_IN_WALL_ROOM:                            /* never: for points in the room, and no scene has any */
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyObjSetStep(obj, EN_FLA_STEP_APPROACH);
        break;
    }
}

/* Comes out of the wall (EnemyGhostCommonAppearFromWall); still inside, it is five times as fast while off the screen. A hit does nothing to it
   before it has done so. */
// XBOX 0x00082110 PC 0x0047e920
static void EnemyFlamesControlFromWall(sfObj *obj)
{
    EnemyFlamesWork *ew;
    int r;
    float s;

    ew = EnemyObjWork(obj);
    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        ew->flame_rise_mode = EN_FLA_FIRE_FALL;
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
        EnemyObjSetMode(obj, EN_FLA_MODE_WALL);
    }
    s = EnemyCheckCharaClip(obj) ? 5.0f : 1.0f;
    if (EnemyObjType(obj) == EN_FLA_TYPE_FIRE) {
        flames_from_wall_parameter.move_speed = EnemyParameterMoveSpeed2(ENEMY_KIND_FLAMES, EN_FLA_TYPE_FIRE) * s;
        r = EnemyGhostCommonAppearFromWall(obj, &flames_from_wall_parameter);
    } else {
        oji_from_wall_parameter.move_speed = EnemyParameterMoveSpeed2(ENEMY_KIND_FLAMES, EN_FLA_TYPE_OJI) * s;
        r = EnemyGhostCommonAppearFromWall(obj, &oji_from_wall_parameter);
    }
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
    switch (r) {
    case GHOST_APPEAR_COMING:
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        break;
    case GHOST_APPEAR_OUT:
        EnemyObjSetMode(obj, EN_FLA_MODE_FLOAT);
        ew->flame_rise_mode = EN_FLA_FIRE_BURN;
        break;
    case GHOST_APPEAR_FINISHED:
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(5.0f)) EnemyObjSetStep(obj, EN_FLA_STEP_CONFRONT);
        else EnemyObjSetStep(obj, EN_FLA_STEP_APPROACH);
        break;
    }
}

/* Starts the animation for a hit and returns the sub step of EnemyFlamesControlDamage that goes with it (DAMAGE_...). dir: the hit as the ghost sees
   it; down: 1: its endurance is used up, it falls (the spray never makes it fall). After some hits of the same kind it may strike back
   (counter), from the second difficulty level on. */
// XBOX 0x00082240 PC 0x0047ea40
static int set_damage_anime(sfObj *obj, EnemyBattleDamage *bd, float *dir, int down)
{
    EnemyFlamesWork *ew;
    int nextstep;
    int motion;
    float s;

    ew = EnemyObjWork(obj);
    motion = EnemyBattleDamageAnime(bd->type, dir, down);
    if (BattleAttackAttributeGet(bd->kind) == BAA_EXORCISM_SHOOT) {          /* a silver bullet takes all its health */
        EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
        motion = (dir[2] > 0.0f ? 1 : 0) + EN_BDANM_XXG1;
    }
    switch (motion) {
    case EN_BDANM_DMH1: case EN_BDANM_DMP1: case EN_BDANM_DMS1: case EN_BDANM_DMC: case EN_BDANM_XXP1: case EN_BDANM_XXS1: case EN_BDANM_XXG1:
    case EN_BDANM_XXC1:
        ew->falling_direction = 0;
        break;
    default:
        ew->falling_direction = 1;
        break;
    }
    s = 1.0f;                                           /* the speed of the animation */
    nextstep = DAMAGE_STAY;
    if (motion != EN_BDANM_EXTRA) {
        if (motion == EN_BDANM_DMC) {
            nextstep = DAMAGE_CHAINSAW;
            ew->timer = 0.0f;
        } else if (EnemyBattleAnimeIsDown(motion)) {
            EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
            EnemyObjSetCenterHeight(obj, METER(0.3f));
            EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
            nextstep = DAMAGE_FALL;
            s += 0.2f * sgMathRandF();
        } else {
            s += sgMathRandF();
            if (bd->kind == BAK_PLAYER_WOOD_STICK) s *= 2.0f;
            if (EnemyObjAnimeNum(obj) == motion + EN_FLA_ANM_DM) {
                if (++ew->same_attack >= 3) {
                    int level = EnemyActionLevelNow();
                    if (itof(level) * sgMathRandF() > 1.0f) ew->counter = 1;
                }
            } else {
                ew->same_attack = 0;
            }
        }
        motion += EN_FLA_ANM_DM;
    } else {
        switch (bd->kind) {
        case BAK_PLAYER_SPRAY:
            motion = EN_FLA_ANM_NT;
            ew->timer = 0.0f;
            nextstep = DAMAGE_SPRAY;
            break;
        default:
            motion = EN_FLA_ANM_DM + down;
            nextstep = DAMAGE_STAY;
            break;
        }
    }
    EnemyFlamesAnimeSet(obj, motion);
    EnemyAnimeSetSpeed(obj, s);
    return nextstep;
}

/* It has been hit: lets go of the player, and shows it by an animation (set_damage_anime). If it stays up, EnemyEDFlamesRevivalDamage decides what
   comes next, else it lies (DOWN). Further hits: EnemyEDFlamesAdditionalDamage. */
// XBOX 0x00084d40 PC 0x004814a0
static void EnemyFlamesControlDamage(sfObj *obj)
{
    EnemyFlamesWork *ew;
    float dt;
    float limit;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN: {
        EnemyBattleDamage bd;
        sgVec4 dir;
        sgVec4 rrot;
        int d;
        int nextstep;
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyObjSetMode(obj, EN_FLA_MODE_DAMAGE);
        EnemyGhostCommonSoundStop(obj);
        EnemyGhostCommonPlayerRelease();
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CIRCLELIMIT);
        EnemyBattleAttackEndAll(obj);
        EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
        EnemyClExistPlayerMove(obj);
        EnemyFlamesSoundStop(obj);
        ew->flame_rise_mode = EN_FLA_FIRE_HP;
        ew->counter = 0;
        ew->same_attack = 0;
        EnemyBattleDamageSynthesize(&bd, obj);
        if (EnemyObjType(obj) == EN_FLA_TYPE_FIRE) {
            if (EnemyBattleDamageSoundType(bd.kind)) EnemySoundCallT(obj, SE_FLA_DAMAGE);
            else EnemySoundCallTR(obj, SE_FLA_DAMAGE_S, 1.0f);
        } else {
            if (EnemyBattleDamageSoundType(bd.kind)) EnemySoundCallT(obj, SE_GHOST_DAMAGE);
            else EnemySoundCallTR(obj, SE_GHOST_DAMAGE_S, 1.0f);
        }
        sgVector3Scale(dir, bd.dir, 16.0f * bd.shock);
        sgVector3Add(ew->moves, ew->moves, dir);
        sgQuatConjugate(rrot, EnemyObjCharaRot(obj));
        sgQuatMulVector(dir, rrot, bd.dir);
        if (BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT) bd.damage = EnemyBattleMaxHP(obj);
        else if (bd.kind == BAK_PLAYER_WOOD_STICK) bd.damage *= 0.25f;          /* the club; not so in EnemyEDFlamesAdditionalDamage */
        d = EnemyBattleReduceHP(obj, bd.damage) <= 0.0f ? 1 : 0;
        nextstep = set_damage_anime(obj, &bd, dir, d);
        if (nextstep == DAMAGE_FALL && EnemyBattleDamageIsExorcism(bd.kind)) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
            EnemyObjSetStep(obj, EN_FLA_STEP_EXORCISM_DOWN);
            EnemyObjSetSubStep(obj, EXORCISM_FALL);
        } else {
            EnemyObjSetSubStep(obj, nextstep);
        }
        break;
    }
    case DAMAGE_STAY:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDFlamesRevivalDamage, obj);
        break;
    case DAMAGE_FALL:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_FLA_STEP_DOWN);
        break;
    case DAMAGE_CHAINSAW:                               /* until the saw has not touched it for half a second */
        if ((ew->timer += dt) >= 0.5f) {
            if (EnemyBattleHP(obj) <= 0.0f) {
                EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
                EnemyObjSetCenterHeight(obj, METER(0.3f));
                EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
                EnemyFlamesAnimeSet(obj, EN_FLA_ANM_XXC + ew->falling_direction);
                EnemyObjSetSubStep(obj, DAMAGE_FALL);
            } else {
                EnemyFlamesAnimeSet(obj, EN_FLA_ANM_DMC_END);
                EnemyObjSetSubStep(obj, DAMAGE_STAY);
            }
        }
        break;
    case DAMAGE_SPRAY:                                  /* the spray holds it for 7, 5 or 3 seconds, by the difficulty level */
        limit = 9.0f - 2.0f * itof(EnemyActionLevelNow());
        if ((ew->timer += dt) >= limit) EnemyEDFlamesRevivalDamage(obj, 0);
        break;
    }
}

/* It lies on the floor, its fire out. Without health it stays there for one to two minutes; a hit halves what is left, but leaves
   half a minute at least; with some left it gets up at once if
   it still has endurance or, by chance, if it has much health (above half always), otherwise after 3 to 10 seconds. As long as it lies (DYING) the
   player can pin it down with a sword (EnemyEDFlamesFinish). */
// XBOX 0x00085120 PC 0x00481870
static void EnemyFlamesControlDown(sfObj *obj)
{
    EnemyFlamesWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
    case DOWN_REMEMBERED:
    case DOWN_RELEASED:
        if (EnemyObjSubStep(obj) == DOWN_RELEASED) {
            EnemyGhostCommonSetDownTimer(obj, 2.0f + 3.0f * sgMathRandF());
        } else if (EnemyObjSubStep(obj) != DOWN_REMEMBERED) {
            if (EnemyBattleHP(obj) <= 0.0f) EnemyGhostCommonSetDownTimer(obj, 60.0f + 60.0f * sgMathRandF());
            else if (EnemyBattleEndurance(obj) > 0.0f || EnemyBattleDiceHP(obj, 0.0f, 50.0f)) EnemyGhostCommonSetDownTimer(obj, 0.0f);
            else EnemyGhostCommonSetDownTimer(obj, 3.0f + 7.0f * sgMathRandF());
        }
        EnemyClSetPriority(obj, EN_CL_PRIO_HEAVY);
        EnemyObjSetCenterHeight(obj, METER(0.3f));
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        if (EnemyGhostCommonDownTimer(obj) > 0.0f) EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        else EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyObjSetMode(obj, EN_FLA_MODE_DAMAGE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyFlamesSoundStop(obj);
        ew->flame_rise_mode = EN_FLA_FIRE_FALL;
        EnemyObjSetSubStep(obj, DOWN_LIE);
        break;
    case DOWN_LIE:
        if (EnemyGhostCommonDownTimer(obj) <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            ew->flame_rise_mode = EN_FLA_FIRE_BURN;
            ew->timer = 0.1f;
            EnemyObjSetSubStep(obj, DOWN_RISE);
        } else if (sgMathRandF() < 0.001f) {            /* stirs, and then lies a little longer */
            EnemyGhostCommonAddDownTimer(obj, 1.0f + 5.0f * sgMathRandF());
            EnemyFlamesAnimeSet(obj, EN_FLA_ANM_DDM + ew->falling_direction);
        } else if (EnemyObjAnimeNum(obj) != EN_FLA_ANM_DNT && EnemyObjAnimeNum(obj) != EN_FLA_ANM_DNT + 1 && EnemyAnimeIsEnd(obj)) {
            EnemyFlamesAnimeSet(obj, EN_FLA_ANM_DNT + ew->falling_direction);
        }
        break;
    case DOWN_RISE:
        if ((ew->timer -= EnemySecondPerFrame()) <= 0.0f) {
            EnemyFlamesAnimeSet(obj, EN_FLA_ANM_UP + ew->falling_direction);
            EnemyObjSetSubStep(obj, DOWN_GET_UP);
        }
        break;
    case DOWN_GET_UP:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDFlamesRevivalDown, obj);
        break;
    }
}

/* Something holy has struck it down: a candle or the medallion (EnemyFlamesCheckExorcismDamage), or a silver bullet. Like DOWN, but it lies for 10 to
   20 minutes. It can happen while it comes out of a wall, so that is ended first. */
// XBOX 0x00085400 PC 0x00481b50
static void EnemyFlamesControlExorcismDown(sfObj *obj)
{
    EnemyFlamesWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyClExistPlayerMove(obj);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        EnemyGhostCommonSetTransparency(obj, 0.0f);
        EnemyGhostCommonStainDisappear(obj);
        EnemyGhostCommonStickyCut(obj);
        EnemyClSetPriority(obj, EN_CL_PRIO_HEAVY);
        EnemyBattleAttackEndAll(obj);
        EnemyObjSetMode(obj, EN_FLA_MODE_DAMAGE);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyGhostCommonSoundStop(obj);
        EnemyGhostCommonPlayerRelease();
        EnemyObjSetCenterHeight(obj, METER(0.3f));
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        EnemyGhostCommonEnterPointUnlock(obj);
        if (EnemyObjType(obj) == EN_FLA_TYPE_FIRE) EnemySoundCallT(obj, SE_FLA_DAMAGE_S);
        else EnemySoundCallT(obj, SE_GHOST_DAMAGE_S);
        EnemyFlamesSoundStop(obj);
        ew->flame_rise_mode = EN_FLA_FIRE_FALL;
        ew->down_count = 0;
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_DYING) {          /* it lies already; never reached */
            EnemyFlamesAnimeSet(obj, EN_FLA_ANM_DNT + ew->falling_direction);
            EnemyGhostCommonSetDownTimer(obj, 600.0f + 600.0f * sgMathRandF());
            EnemyObjSetSubStep(obj, EXORCISM_LIE);
            break;
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        ew->falling_direction = sgMathRandF() < 0.5f ? 1 : 0;
        EnemyFlamesAnimeSet(obj, EN_FLA_ANM_XXC + ew->falling_direction);
        EnemyObjNextSubStep(obj);
        break;
    case EXORCISM_FALL:
        if (EnemyAnimeIsEnd(obj) || EnemyAnimeIsLoop(obj)) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
            EnemyFlamesAnimeSet(obj, EN_FLA_ANM_DNT + ew->falling_direction);
            EnemyGhostCommonSetDownTimer(obj, 600.0f + 600.0f * sgMathRandF());
            EnemyObjNextSubStep(obj);
        }
        break;
    case EXORCISM_LIE:
        if (EnemyGhostCommonDownTimer(obj) <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_RISE);
            ew->flame_rise_mode = EN_FLA_FIRE_BURN;
            ew->timer = 0.1f;
            EnemyObjSetSubStep(obj, EXORCISM_RISE);
        }
        break;
    case EXORCISM_RISE:
        if ((ew->timer -= EnemySecondPerFrame()) <= 0.0f) {
            EnemyFlamesAnimeSet(obj, EN_FLA_ANM_UP + ew->falling_direction);
            EnemyObjSetSubStep(obj, EXORCISM_GET_UP);
        }
        break;
    case EXORCISM_GET_UP:
        EnemyEventSet(EnemyEDAnimeIsEndSoon, obj, EnemyEDFlamesRevivalDown, obj);
        break;
    }
}

/* A sword pins it to the floor (player_sword.c). It moans, and now and then it writhes. When the player pulls the sword out it soon gets up. */
// XBOX 0x00085670 PC 0x00481db0
static void EnemyFlamesControlFinished(sfObj *obj)
{
    EnemyFlamesWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        if (EnemyObjType(obj) == EN_FLA_TYPE_FIRE) EnemyGhostCommonSoundCall(obj, SE_FLA_PINNED);
        else EnemyGhostCommonSoundCall(obj, SE_GHOST_PINNED);
    /* fall through */
    case FINISHED_NOW:
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyObjTargetPosIsMovePart(obj, METER(0.2f));
        EnemyClMovePartChangeSize(obj, 0.0f);
        EnemyClMovePartUpdateByCenter(obj);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_FALL);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
        EnemyObjSetMode(obj, EN_FLA_MODE_FINISHED);
        EnemyFlamesSoundStop(obj);
        ew->flame_rise_mode = EN_FLA_FIRE_FALL;
        if (EnemyObjSubStep(obj) == FINISHED_NOW) {
            ew->timer = 1.0f;
            EnemyObjSetSubStep(obj, FINISHED_FIRST_SECOND);
            break;
        }
        switch (EnemyObjAnimeNum(obj)) {                /* it is found like that: how it lies is known from its animation */
        case EN_FLA_ANM_DNT + 1:
        case EN_FLA_ANM_DDM + 1:
        case EN_FLA_ANM_TDM + 1:
            ew->falling_direction = 1;
            break;
        default:
            ew->falling_direction = 0;
            break;
        }
        EnemyObjNextSubStep(obj);
        break;
    case FINISHED_WRITHE:                               /* writhes, or has begun to lie there */
        if (EnemyAnimeIsEnd(obj)) {
            if (EnemyObjType(obj) == EN_FLA_TYPE_FIRE) EnemyGhostCommonSoundCall(obj, SE_FLA_PINNED);
            else EnemyGhostCommonSoundCall(obj, SE_GHOST_PINNED);
            EnemyFlamesAnimeSet(obj, EN_FLA_ANM_DNT + ew->falling_direction);
            EnemyObjNextSubStep(obj);
        }
    /* fall through */
    case FINISHED_LIE:
        if (EnemyGhostCheckRemoveSword(obj)) {
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL);
            EnemyFlamesAnimeSet(obj, EN_FLA_ANM_DDM + ew->falling_direction);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
            ew->down_count = 0;
            EnemyGhostCommonSoundStop(obj);
            EnemyObjSetStep(obj, EN_FLA_STEP_DOWN);
            EnemyObjSetSubStep(obj, DOWN_RELEASED);
        } else if (EnemyObjAnimeNum(obj) < EN_FLA_ANM_TDM && sgMathRandF() < 0.001f) {
            EnemyFlamesAnimeSet(obj, EN_FLA_ANM_TDM + ew->falling_direction);
            EnemyObjSetSubStep(obj, FINISHED_WRITHE);
        }
        break;
    case FINISHED_FIRST_SECOND:
        if ((ew->timer -= EnemySecondPerFrame()) <= 0.0f) {
            EnemyFlamesAnimeSet(obj, EN_FLA_ANM_TDM + ew->falling_direction);
            if (EnemyObjType(obj) == EN_FLA_TYPE_FIRE) EnemySoundCallT(obj, SE_FLA_DAMAGE);
            else EnemySoundCallT(obj, SE_GHOST_DAMAGE);
            EnemyObjSetSubStep(obj, FINISHED_WRITHE);
        }
        break;
    }
}

/* Never used: no scene places it so (EnemyFlamesConstruct). It would burn 4 m up until the player is within 10 m. */
// XBOX 0x00085940 PC 0x00482080
static void EnemyFlamesControlWait(sfObj *obj)
{
    EnemyFlamesWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyFlamesAnimeSet(obj, EN_FLA_ANM_NT);
        EnemyClSetPriority(obj, EN_CL_PRIO_HEAVY);
        EnemyObjSetCenterHeight(obj, METER(1.0f));
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjSetMode(obj, EN_FLA_MODE_DAMAGE);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyGhostCommonResetHeight(obj, METER(-4.0f));
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyFlamesSoundStart(obj);
        ew->flame_force = 1.0f;
        ew->flame_force_rise = 0.0f;
        ew->flame_rise_mode = EN_FLA_FIRE_BURN;
        EnemyObjNextSubStep(obj);
        break;
    case WAIT_BURN:
        if (EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER) < METER(10.0f)) EnemyObjSetStep(obj, EN_FLA_STEP_CONFRONT);
        break;
    }
}

/* Never used either. It would wait unseen 2 m under the floor until EVENT_BUILDING_GHOSTS; scene 4 of the building does that with IF_FLAG, so with
   FLAG_WAIT. */
// XBOX 0x00082460 PC 0x0047ec40
static void EnemyFlamesControlEventWait(sfObj *obj)
{
    EnemyFlamesWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
        EnemyClSetType(obj, EN_CL_TYPE_NOMOVE);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_THROUGH);
        EnemyObjSetMode(obj, EN_FLA_MODE_DAMAGE);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        EnemyGhostCommonResetHeight(obj, METER(2.0f));
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonFeetSwingStop(obj);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY);
        ew->flame_force = 0.0f;
        ew->flame_force_rise = 0.0f;
        ew->flame_rise_mode = EN_FLA_FIRE_FALL;
        EnemyObjNextSubStep(obj);
        break;
    case EVENT_WAIT_HIDDEN:
        if (EVENT_FLAG_CHECK(EVENT_BUILDING_GHOSTS)) {
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL);
            EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
            EnemyObjSetStep(obj, EN_FLA_STEP_DESCENT);
        }
        break;
    }
}

/* Not there until its event flag allows it (IF_FLAG in the tables of the scenes). */
// XBOX 0x00082530 PC 0x0047ed10
static void EnemyFlamesControlFlagWait(sfObj *obj)
{
    EnemyFlamesWork *ew;

    ew = EnemyObjWork(obj);
    if (EnemyManageCheckEventFlag(obj)) {
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL);
        EnemyClPartChangeType(obj, 0, EN_CL_TTYPE_ENEMY_TARGET);
        ew->flame_force = 0.0f;
        ew->flame_force_rise = 0.0f;
        ew->flame_rise_mode = EN_FLA_FIRE_FALL;
        EnemyObjSetStep(obj, EN_FLA_STEP_FLOAT);
    }
}

/* never used */
static void EnemyFlamesControlTest(sfObj *obj)
{
}

/* Returns 1 if it may attack the player now: he can be attacked (EnemyMayAttackPlayer), and no other enemy near it has said that it attacks
   (PICKGIRL and FAT never say so). */
// XBOX 0x00082590 PC 0x0047ed70
static int EnemyFlamesCheckCanAttack(sfObj *obj)
{
    int id;
    id = EnemyCommunicationSearch(ENEMY_KIND_ALL, ENEMY_COM_ATTACK, EnemyObjCharaPos(obj));
    if (id && EnemyCommunicationGetObj(id) != obj) return 0;
    return EnemyMayAttackPlayer(ENEMY_PLAYER_TYPE_PLAYER);
}

/* Its curse: hurts the player when he is near (player_battle_curse.c), the more it burns the more, and the farther it reaches. From inside a wall
   too, but not while it falls, lies or holds him. */
// XBOX 0x000825d0 PC 0x0047edb0
static void EnemyFlamesSetExtentDamage(sfObj *obj)
{
    EnemyFlamesWork *ew;
    int ptype;
    float f1;
    float f2;

    ew = EnemyObjWork(obj);
    ptype = EnemyObjParameterType(obj);
    f1 = 0.5f + 0.5f * ew->flame_force;
    f2 = 0.1f + 0.9f * ew->flame_force;
    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_HIDDEN:
        if (EnemyObjStep(obj) == EN_FLA_STEP_EVENT_WAIT) break;
    /* fall through */
    case ENEMY_CONDITION_NORMAL:
    case ENEMY_CONDITION_CAUTION:
    case ENEMY_CONDITION_CHASE:
    case ENEMY_CONDITION_ESCAPE:
    case ENEMY_CONDITION_BATTLE:
    case ENEMY_CONDITION_INVINCIBLE:
    case ENEMY_CONDITION_RISE:
    case ENEMY_CONDITION_SPECIAL:
        EnemyBattleAttackSetDamageExtent(obj, ptype, f1, f2);
        break;
    case ENEMY_CONDITION_DAMAGE:
        switch (EnemyObjAnimeNum(obj)) {
        case EN_FLA_ANM_XX: case EN_FLA_ANM_XX + 1: case EN_FLA_ANM_XX + 2: case EN_FLA_ANM_XX + 3: case EN_FLA_ANM_XX + 4:
        case EN_FLA_ANM_XX + 5: case EN_FLA_ANM_XX + 6: case EN_FLA_ANM_XXC: case EN_FLA_ANM_XXC + 1:
        case EN_FLA_ANM_DNT: case EN_FLA_ANM_DNT + 1: case EN_FLA_ANM_DDM: case EN_FLA_ANM_DDM + 1:
            break;
        default:
            EnemyBattleAttackSetDamageExtent(obj, ptype, f1, f2);
            break;
        }
        break;
    }
}

/* What candles and the medallion do to it (exorcism_damage): it loses health, twice that number, type 1 twenty times, and is slowed down. Without
   health it falls (EXORCISM_DOWN), but not inside a wall or pinned down. */
// XBOX 0x000826c0 PC 0x0047ee90
static void EnemyFlamesCheckExorcismDamage(sfObj *obj)
{
    EnemyFlamesWork *ew;
    float d;

    ew = EnemyObjWork(obj);
    d = EnemyBattleGetExorcismDamage(obj);
    if (d > 0.0f) {
        if (EnemyObjType(obj) == EN_FLA_TYPE_FIRE) d *= 2.0f;
        else d *= 20.0f;
        if (EnemyBattleReduceHPOnly(obj, d) <= 0.0f) {
            if (EnemyObjCondition(obj) == ENEMY_CONDITION_HIDDEN) return;
            switch (EnemyObjStep(obj)) {
            case EN_FLA_STEP_EXORCISM_DOWN:
                EnemyBattleResetExorcismDamage(obj);
                if (EnemyGhostCommonDownTimer(obj) < 300.0f) EnemyGhostCommonSetDownTimer(obj, 300.0f);
                if (EnemyObjSubStep(obj) == EXORCISM_RISE) {
                    EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
                    ew->flame_rise_mode = EN_FLA_FIRE_FALL;
                    EnemyObjSetSubStep(obj, EXORCISM_LIE);
                }
                break;
            case EN_FLA_STEP_DOWN:
                if (EnemyObjSubStep(obj) != DOWN_GET_UP) {
                    EnemyObjSetStep(obj, EN_FLA_STEP_EXORCISM_DOWN);
                    EnemyObjSetSubStep(obj, EXORCISM_FALL);
                    ew->flame_rise_mode = EN_FLA_FIRE_FALL;
                }
                break;
            case EN_FLA_STEP_FINISHED:
                break;
            default:
                EnemyObjSetStep(obj, EN_FLA_STEP_EXORCISM_DOWN);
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

/* Tells all enemies within 5 m that this one attacks, for `timer` seconds: MULTI and FLAMES then do not attack, and a MULTI that hunts him
   goes away (LEAVE). */
// XBOX 0x00082890 PC 0x0047f010
static void EnemyFlamesSetAttackCommand(sfObj *obj, float timer)
{
    EnemyCommunicationSet(obj, ENEMY_KIND_FLAMES, ENEMY_COM_ATTACK, EnemyObjCharaPos(obj), METER(5.0f), timer);
}

/* Registers what a hit will do to it in this frame. As a rule that is the step DAMAGE. While it strikes back or gets up a hit only costs health; in
   the wall, coming out of it, pinned down and in the first half second of its grip it does nothing. */
// XBOX 0x00085ac0 PC 0x004821f0
static void EnemyFlamesSetEventDamageCheck(sfObj *obj)
{
    EnemyFlamesWork *ew;

    ew = EnemyObjWork(obj);
    switch (EnemyObjStep(obj)) {
    case EN_FLA_STEP_BITE:
        if (EnemyObjAnimeNum(obj) == EN_FLA_ANM_BITE2 && ew->timer > 0.0f) break;
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_INVINCIBLE) {
            EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDBattleDamageReduceHP, obj);
            break;
        }
    /* fall through */
    case EN_FLA_STEP_FLOAT:
    case EN_FLA_STEP_DESCENT:
    case EN_FLA_STEP_APPROACH:
    case EN_FLA_STEP_ATTACK:
    case EN_FLA_STEP_CONFRONT:
    case EN_FLA_STEP_INTERVAL:
        EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_FLA_STEP_DAMAGE);
        break;
    case EN_FLA_STEP_DAMAGE:
        EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDFlamesAdditionalDamage, obj);
        break;
    case EN_FLA_STEP_DOWN:
        EnemyEventSet(EnemyEDGhostCheckFinish, obj, EnemyEDFlamesFinish, obj);
        if (EnemyObjSubStep(obj) < DOWN_RISE) EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDFlamesAdditionalDamageDown, obj);
        else EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDBattleDamageReduceHP, obj);
        break;
    case EN_FLA_STEP_EXORCISM_DOWN:
        EnemyEventSet(EnemyEDGhostCheckFinish, obj, EnemyEDFlamesFinish, obj);
        if (EnemyObjSubStep(obj) == EXORCISM_LIE) EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDFlamesAdditionalDamageDown, obj);
        else EnemyEventSet(EnemyEDBattleDamageCheck, obj, (void (*)(void *, int))EnemyEDBattleDamageReduceHP, obj);
        break;
    }
}

static void EnemyFlamesSoundStart(sfObj *obj)
{
    if (EnemyObjType(obj) == EN_FLA_TYPE_FIRE) EnemySoundTypeEntry(obj, EN_SOUND_TYPE_FLAMES);
}

static void EnemyFlamesSoundStop(sfObj *obj)
{
    EnemySoundTypeRemove(obj, EN_SOUND_TYPE_FLAMES);
}

/* ---------------------------------------------------------------- what registered events do. EnemyObjCheckAndSetStepChangeFlag returns 1 if
   something else has changed the step in this frame already */

/* It has gone for him: does it get hold of him? His heart must be within 50 cm of its mouth, and he must have his face to it. The bite costs him
   ATTACK_POINT_BITE and gives the ghost 50 health. */
// XBOX 0x000828c0 PC 0x0047f040
static void EnemyEDFlamesBiteStep1(void *obj, int result)
{
    EnemyFlamesWork *ew;
    sgVec4 tpos;
    sgVec4 ppos;
    sgVec4 dir;
    sgVec4 rot;

    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    ew = EnemyObjWork(obj);
    ew->counter = 0;
    EnemyObjGetCharaBonePosAndRot(obj, FLA_BONE_HEAD, tpos, rot);
    sgQuatMulVector(dir, rot, (float *)bite_pos);
    sgVector3Add(tpos, tpos, dir);
    EnemyQuatToVectorZ(dir, rot);
    EnemyGhostCommonPlayerBattleHitGetHeartPos(ppos);
    if (!EnemyIsPlayerInDamage(ENEMY_PLAYER_TYPE_PLAYER) && EnemyGhostCommonCheckPlayerArrival(obj, METER(-1.0f)) &&
        EnemyMeasureTargetDistSq(ppos, tpos) <= 100.0f * 100.0f && EnemyGetPlayerDirDiff2XZ(ENEMY_PLAYER_TYPE_PLAYER, dir) <= -COS45 &&
        EnemyGhostCommonPlayerBattleHitHoldSetHeart(4.0f,
                                                     EnemyParameterAttackPoint(ENEMY_KIND_FLAMES, EnemyObjParameterType(obj), ATTACK_POINT_BITE))) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_SEIZE);
        EnemyPlayerTurnAngle(ENEMY_PLAYER_TYPE_PLAYER, sgMathAngleRegulateF(EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER) + RAD(180.0f)));
        EnemyGhostCommonPlayerBattleHitSetHeartPos(tpos);
        if (EnemyObjType(obj) == EN_FLA_TYPE_FIRE) EnemyGhostCommonSoundCall(obj, SE_FLA_SEIZE);
        else EnemyGhostCommonSoundCall(obj, SE_GHOST_SEIZE);
        EnemyClIgnorePlayerMove(obj);
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
        EnemyObjSetMode(obj, EN_FLA_MODE_SEIZE);
        EnemyFlamesSetAttackCommand(obj, 8.0f);
        /* attack_pos: where his heart is, from the ghost */
        sgVector3Sub(tpos, tpos, EnemyObjCharaPos(obj));
        sgQuatConjugate(rot, EnemyObjCharaRot(obj));
        sgQuatMulVector(ew->attack_pos, rot, tpos);
        EnemyFlamesAnimeSet(obj, EN_FLA_ANM_BITE2);
        EnemyBattleAddHP(obj, 50.0f);
        ew->timer = 0.5f;                               /* so long a hit does nothing to it (EnemyFlamesSetEventDamageCheck) */
        EnemyObjNextSubStep(obj);
    } else {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        EnemyFlamesAnimeSet(obj, EN_FLA_ANM_BITE3);
        EnemyFlamesSetAttackCommand(obj, 3.0f);
        EnemyObjSetMode(obj, EN_FLA_MODE_MOVE);
        EnemyObjSetSubStep(obj, BITE_MISSED);
    }
}

/* The bite is over. If it missed, it attacks again at once (ATTACK: another bite if he still looks at it, else a strike); else it stays at him, or
   keeps away for a while if its health is full. */
// XBOX 0x00082c70 PC 0x0047f3c0
static void EnemyEDFlamesBiteEnd(void *obj, int result)
{
    EnemyObjWork(obj);
    if (EnemyClMovePartSize(obj) > METER(0.3f)) EnemyClMovePartChangeSize(obj, METER(0.15f));
    EnemyBattleAttackEnd(obj, 0);
    EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
    EnemyClExistPlayerMove(obj);
    EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    if (EnemyObjSubStep(obj) != BITE_MISSED) {
        if (EnemyBattleHPRate(obj) < 100.0f) EnemyObjSetStep(obj, EN_FLA_STEP_CONFRONT);
        else EnemyObjSetStep(obj, EN_FLA_STEP_INTERVAL);
    } else {
        EnemyObjSetStep(obj, EN_FLA_STEP_ATTACK);
    }
}

/* Hit again while it still reacts to the last hit (compare EnemyFlamesControlDamage). While it is falling that only costs health and pushes it. If
   the saw touches it again right after it has let go, it may strike back, from the second difficulty level on. */
// XBOX 0x00082d20 PC 0x0047f470
static void EnemyEDFlamesAdditionalDamage(void *obj, int result)
{
    EnemyFlamesWork *ew;
    EnemyBattleDamage bd;
    sgVec4 dir;
    int d;
    sgVec4 rrot;
    int nextstep;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    if (BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT) bd.damage = EnemyBattleMaxHP(obj);
    d = EnemyBattleReduceHP(obj, bd.damage) <= 0.0f ? 1 : 0;
    sgVector3Scale(dir, bd.dir, 16.0f * bd.shock);
    sgVector3Add(ew->moves, ew->moves, dir);
    if (EnemyObjType(obj) == EN_FLA_TYPE_FIRE) {
        if (EnemyBattleDamageSoundType(bd.kind)) EnemySoundCallT(obj, SE_FLA_DAMAGE);
        else EnemySoundCallTR(obj, SE_FLA_DAMAGE_S, 1.0f);
    } else {
        if (EnemyBattleDamageSoundType(bd.kind)) EnemySoundCallT(obj, SE_GHOST_DAMAGE);
        else EnemySoundCallTR(obj, SE_GHOST_DAMAGE_S, 1.0f);
    }
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    if ((EnemyObjSubStep(obj) == DAMAGE_CHAINSAW && (bd.type == BDT_CHAINSAW || bd.type == BDT_CHAINSAW_ST)) ||
        (EnemyObjSubStep(obj) == DAMAGE_SPRAY && bd.kind == BAK_PLAYER_SPRAY)) {
        ew->timer = 0.0f;                               /* it is held for longer */
        return;
    }
    if (EnemyObjSubStep(obj) == DAMAGE_FALL || EnemyObjSubStep(obj) == 5) return;       /* there is no 5; MULTI has one (..._COUNTER) */
    if (EnemyObjAnimeNum(obj) == EN_FLA_ANM_DMC_END && (bd.type == BDT_CHAINSAW || bd.type == BDT_CHAINSAW_ST)) {
        int level = EnemyActionLevelNow();
        if (itof(level) * sgMathRandF() > 1.0f) {
            ew->counter = 1;
            return;
        }
    }
    sgQuatConjugate(rrot, EnemyObjCharaRot(obj));
    sgQuatMulVector(dir, rrot, bd.dir);
    nextstep = set_damage_anime(obj, &bd, dir, d);
    if (nextstep == DAMAGE_FALL && EnemyBattleDamageIsExorcism(bd.kind)) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        EnemyObjSetStep(obj, EN_FLA_STEP_EXORCISM_DOWN);
        EnemyObjSetSubStep(obj, EXORCISM_FALL);
    } else {
        EnemyObjSetSubStep(obj, nextstep);
    }
}

/* Hit while it lies. A finishing attack or a silver bullet takes all its health. An ordinary hit in DOWN halves the time it still lies, and up to 2
   seconds are added; without health at least half a minute is left then. Something holy gives it 10 to 20 minutes. */
// XBOX 0x00082f80 PC 0x0047f6e0
static void EnemyEDFlamesAdditionalDamageDown(void *obj, int result)
{
    EnemyFlamesWork *ew;
    EnemyBattleDamage bd;
    int stype;
    int sno;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    if (BattleAttackAttributeGet(bd.kind) == BAA_EXORCISM_SHOOT || BattleAttackIsFinish(bd.kind)) EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
    EnemyBattleReduceHP(obj, bd.damage);
    stype = EnemyBattleDamageSoundType(bd.kind);
    sno = damage_sound[EnemyObjType(obj)][stype];
    switch (stype) {
    case EN_DAMAGE_SOUND_QUIET:
        EnemySoundCallTR(obj, sno, 1.0f);
        break;
    case EN_DAMAGE_SOUND_FINISH:
        EnemySoundCallFinishT(obj, sno);
        break;
    default:
        EnemySoundCallT(obj, sno);
        break;
    }
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    EnemyFlamesAnimeSet(obj, EN_FLA_ANM_DDM + ew->falling_direction);
    if (EnemyObjStep(obj) != EN_FLA_STEP_EXORCISM_DOWN) {
        if (!BattleAttackIsExorcism(bd.kind)) {
            EnemyGhostCommonSetDownTimer(obj, 0.5f * EnemyGhostCommonDownTimer(obj));
        } else {
            EnemyGhostCommonSetDownTimer(obj, 600.0f + 600.0f * sgMathRandF());
            EnemyObjSetStep(obj, EN_FLA_STEP_EXORCISM_DOWN);
            EnemyObjSetSubStep(obj, EXORCISM_LIE);
        }
    }
    if (EnemyBattleHP(obj) <= 0.0f) {
        if (EnemyGhostCommonDownTimer(obj) < 27.0f) EnemyGhostCommonSetDownTimer(obj, 30.0f);
        else EnemyGhostCommonAddDownTimer(obj, 3.0f);
    }
    EnemyGhostCommonAddDownTimer(obj, 2.0f * sgMathRandF());
}

/* The player has begun to pin it down; the sword goes in later (PlayerSwordStatMain). */
// XBOX 0x00083120 PC 0x0047f880
static void EnemyEDFlamesFinish(void *obj, int result)
{
    EnemyObjWork(obj);
    EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
    EnemyEffectSetBloodPool(EnemyObjTargetPos(obj), METER(0.3f));
    EnemyObjCheckAndSetStepChangeFlag(obj);
    EnemyObjSetStep(obj, EN_FLA_STEP_FINISHED);
    EnemyObjSetSubStep(obj, FINISHED_NOW);
}

/* It is done with the hit: strikes back with a bite (counter), or comes closer if he looks straight at it; otherwise it goes before his eyes, the
   likelier the more health it has, or keeps away. */
// XBOX 0x00083180 PC 0x0047f8e0
static void EnemyEDFlamesRevivalDamage(void *obj, int result)
{
    EnemyFlamesWork *ew;
    sgVec4 dir;

    EnemyObjCheckAndSetStepChangeFlag(obj);
    ew = EnemyObjWork(obj);
    if (ew->counter) {
        EnemyObjSetStep(obj, EN_FLA_STEP_BITE);
        return;
    }
    EnemyQuatToVectorZ(dir, EnemyObjCharaRot(obj));
    if (EnemyGetPlayerDirDiff2XZ(ENEMY_PLAYER_TYPE_PLAYER, dir) < -COS15) EnemyObjSetStep(obj, EN_FLA_STEP_APPROACH);
    else if (EnemyBattleDiceHP(obj, 0.0f, 100.0f)) EnemyObjSetStep(obj, EN_FLA_STEP_CONFRONT);
    else EnemyObjSetStep(obj, EN_FLA_STEP_INTERVAL);
}

/* It has got up. If it had no health left it gets half of it back; else a part of it, a quarter at most, the less the higher down_count is. Nothing
   if it gets up from DOWN without health while a candle or the medallion hurts it: then it falls again at once. */
// XBOX 0x00083230 PC 0x0047f990
static void EnemyEDFlamesRevivalDown(void *obj, int result)
{
    EnemyFlamesWork *ew;

    ew = EnemyObjWork(obj);
    ew->down_count++;
    if (EnemyBattleGetExorcismDamage(obj) <= 0.0f) {
        if (EnemyBattleHP(obj) <= 0.0f) {
            ew->down_count /= 2;
            EnemyBattleAddHP(obj, EnemyBattleMaxHP(obj) * 0.5f);
        } else {
            EnemyBattleAddHP(obj, EnemyBattleMaxHP(obj) * (1.0f / (3.0f + ew->down_count)));
        }
    }
    EnemyObjSetCenterHeight(obj, METER(1.0f));
    EnemyObjTargetPosIsCenter(obj);
    EnemyClSetPriority(obj, EN_CL_PRIO_MIDDLE);
    EnemyGhostIgnoreFinishAndRemove(obj);
    EnemyObjCheckAndSetStepChangeFlag(obj);
    EnemyObjSetStep(obj, EN_FLA_STEP_CONFRONT);
}

static int do_use_light(sfObj *obj)
{
    return EnemyObjType(obj) == EN_FLA_TYPE_FIRE;
}

/* Its fire lights up what is around it: a lamp that moves with it (move_light). */
// XBOX 0x000832f0 PC 0x0047fa50
static void set_light(sfObj *obj)
{
    EnemyFlamesWork *ew;
    sgLight *light;

    if (do_use_light(obj)) {
        ew = EnemyObjWork(obj);
        light = &ew->light;
        sgLightConstruct(light);
        sgLightSetType(light, SG_LIGHT_POINT);
        sgLightSetColor(light, light_color);
        sgLightSetPosition(light, EnemyObjTargetPos(obj));
        sgLightSetFalloff(light, METER(2.0f), METER(3.0f));
        sgEMRenderStateAddLight(light);
    }
}

static void remove_light(sfObj *obj)
{
    EnemyFlamesWork *ew;
    if (do_use_light(obj)) {
        ew = EnemyObjWork(obj);
        sgEMRenderStateRemoveLight(&ew->light);
    }
}

/* The light reaches 2 to 3 m, less the less it burns: a fifth of that when the fire is out. */
// XBOX 0x00083350 PC 0x0047fab0
static void move_light(sfObj *obj)
{
    EnemyFlamesWork *ew;
    sgLight *light;
    sgVec4 pos;
    float d;

    if (do_use_light(obj)) {
        ew = EnemyObjWork(obj);
        light = &ew->light;
        EnemyObjGetTargetPos(obj, pos);
        if (!EnemyCheckConditionForDraw(obj)) pos[1] -= METER(50.0f);   /* far away while it cannot be seen */
        sgLightSetPosition(light, pos);
        d = 1.0f - ew->flame_force;
        d = 1.0f - 0.8f * (d * d);
        sgLightSetFalloff(light, METER(2.0f) * d, METER(3.0f) * d);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
