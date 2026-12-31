/* sh4/game/enemy/ghost/en_ghost_common.c: what ghosts can do; each uses what it needs: float, let their feet hang, come out of a stain on a wall with
   threads sticking to them, find their way through walls, reach into the player's heart. What a ghost is in the game stands at the top of en_ghost.h.

   Each ghost makes an EnemyGhostCommonWork (EnemyGhostCommonWorkConstruct; it lies in a helper object) and hands over its own tables for feet,
   floating and stain (SCRATCH, which walks, only the one for floating). In every frame its own code only says how it wants to float (SetFloatMode,
   SetHeight...), what its feet do (FeetSetMode) and so on; then EnemyGhostCommonHeightControl moves it up or down, and after the collision
   EnemyGhostCommonHandle does the rest. The ways into walls and out of them, frame by frame, are in en_ghost_common_control.c. */
#include "en_ghost.h"
#include "gamemain.h"
#include "sg_utility.h"
#include "player_battle.h"

#define SORT_LAST 0x7fff0000                /* EnemyGhostCommonSearchAppearPoint: the distance of a point that cannot be taken: behind all others */

static void EnemyGhostCommonAnimeChangeHook(sfObj *obj);
static void EnemyGhostCommonAnimeUpdateHook(sfObj *obj);

static int appear_point_is_nearest;                /* 1: what EnemyGhostCommonSearchAppearPoint found last is the nearest one. Never read */

static void EnemyEDGhostCommonSetHighSpeedMode(void *obj);
static void EnemyEDGhostCommonSetLowSpeedMode(void *obj);
static void EnemyGhostCommonFeetControl(sfObj *obj);
static void EnemyGhostCommonBlockHitControl(sfObj *obj);

/* Returns 0 if there is no memory. center_bone_name is kept, but nothing uses it. */
// XBOX 0x00087cf0 PC 0x00484350
int EnemyGhostCommonWorkConstruct(sfObj *obj, int center_bone_name)
{
    sfObj *obj2;
    EnemyGhostCommonWork *gcw;
    EnemyPlayerDirectionDifferentData *pd;

    obj2 = EnemySubObjAllocate();
    if (!obj2) return 0;
    gcw = EnemySubObjWorkAllocateAlign16(obj2, sizeof(EnemyGhostCommonWork));
    gcw->parent = obj;
    gcw->myobj = obj2;
    gcw->center_bone = center_bone_name;
    gcw->sticky_work = 0;
    gcw->search_d = EnemySearchDataAllocate(ENEMY_PATH_DETAIL);
    gcw->animechange_hook = EnemyObjHookWorkAllocate(obj2);
    gcw->animeupdate_hook = EnemyObjHookWorkAllocate(obj2);
    EnemyObjEntryAnimeChangeHook(obj, gcw->animechange_hook, EnemyGhostCommonAnimeChangeHook);
    EnemyObjEntryAnimeUpdateHook(obj, gcw->animeupdate_hook, EnemyGhostCommonAnimeUpdateHook);
    gcw->sticky_mode = GHOST_STICKY_NONE;
    gcw->float_parameter = 0;
    gcw->move_mode = GHOST_MOVE_ANY;
    gcw->transparency = 0.0f;
    gcw->hide_time = 0.0f;
    gcw->down_timer = 0.0f;
    EnemySearchPointDataReset((sfWork *)&gcw->enter_pos[3]);
    gcw->sound_type = GHOST_SOUND_NONE;
    gcw->sound_no = 0;
    gcw->sound_slot = -1;
    pd = &gcw->player_dirdiff;
    pd->angle = RAD(90.0f);
    pd->type = ENEMY_PLAYER_TYPE_PLAYER;
    EnemyObjSetGhostCommonWork(obj, gcw);
    return gcw->search_d != 0;
}

// XBOX 0x00085cb0 PC 0x004823e0
void EnemyGhostCommonWorkDestruct(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);

    if (!gcw) return;
    if (gcw->sticky_work) EnemyEffectStickyDestruct(gcw->sticky_work);
    if (gcw->search_d) EnemySearchDataDestruct(gcw->search_d);
    if (gcw->block_hit_work) EnemyBlockHitDelete(gcw->block_hit_work);
    if (gcw->sound_no) EnemySoundStop(gcw->sound_no, gcw->sound_slot);
    EnemyObjLeaveAnimeChangeHook(gcw->parent, gcw->animechange_hook);
    EnemyObjLeaveAnimeUpdateHook(gcw->parent, gcw->animeupdate_hook);
    EnemySubObjDestruct(gcw->myobj);
    EnemyObjSetGhostCommonWork(obj, 0);
}

// XBOX 0x00085d50 PC 0x00482480
void EnemyGhostCommonStickyInit(sfObj *obj, EnemyEffectStickyBone *psb, int data_max)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    gcw->sticky_work = EnemyEffectStickyConstruct(gcw->parent, psb, data_max);
}

// XBOX 0x00085d80 PC 0x004824b0
void EnemyGhostCommonFeetInit(sfObj *obj, EnemyGhostFeetParameter *pfp)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    int i;

    for (i = 0; i < 2; i++) {
        gcw->feet_IKHandle[i] = EnemyIKHandleWorkAllocate(gcw->myobj);
        EnemyIKHandleConstruct(gcw->feet_IKHandle[i], obj, pfp->bone_name[i]);
    }
    gcw->feet = EnemyFeetWorkAllocate(gcw->myobj);
    EnemyFeetConstruct(gcw->feet, &pfp->fparam);
    gcw->feet_parameter = pfp;
}

// XBOX 0x00085df0 PC 0x00482520
void EnemyGhostCommonStainSetParameter(sfObj *obj, EnemyGhostStainParameter *psp)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    gcw->gs_parameter = psp;
}

/* Called whenever an animation starts (EnemyObjEntryAnimeChangeHook): the legs belong to the new skeleton now. */
// XBOX 0x00085e10 PC 0x00482540
static void EnemyGhostCommonAnimeChangeHook(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    int i;

    if (!gcw->feet_parameter) return;
    for (i = 0; i < 2; i++) EnemyIKHandleReconstruct(gcw->feet_IKHandle[i], gcw->parent, gcw->feet_parameter->bone_name[i]);
}

/* A ghost's constructor calls it first, before EnemyManageEntry. The player has entered a scene in whose table this ghost stands, and the game may
   still remember it from before.
   Pinned down by a sword (DEAD): nothing changes.
   Remembered in another stage: an ordinary ghost (ENEMY_STATUS_NORMAL) is forgotten, so it starts from the beginning here; one of the story is put
   where this scene's table places it.
   Remembered in this stage: nothing changes, except that an ordinary one that is not lying down is forgotten half of the time. */
// XBOX 0x00085e60 PC 0x00482590
void EnemyGhostCommonCheckEnterStage(sfObj *obj)
{
    EnemyManageDataOne *pe;
    sgVec4 dpos;

    pe = EnemyManageDataAddress(EnemyObjID(obj));
    if (!pe) return;
    if (pe->condition == ENEMY_CONDITION_DEAD) return;
    if (pe->stage == EnemyNowStage()) {
        if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) != ENEMY_STATUS_NORMAL || sgMathRandF() < 0.5f) return;
        if (pe->work[0].f > 0.0f) return;   /* the seconds until it gets up */
    }
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_NORMAL) {
        EnemyManageDataEraseDirect(pe);
        return;
    }
    EnemyObjGetDefaultPos(obj, dpos);
    pe->stage = EnemyNowStage();
    pe->scene = EnemyNowScene();
    EnemyTransToGlobalPos(dpos, dpos);
    sgVectorCopy(pe->pos, dpos);
}

// XBOX 0x00085f20 PC 0x00482670
float *EnemyGhostCommonTargetPos(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    return gcw->target_pos;
}

// XBOX 0x00085f30 PC 0x00482680
void *EnemyGhostCommonSearchWork(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    return gcw->search_d;
}

/* Called whenever the animation has put the bones in place (EnemyObjEntryAnimeUpdateHook). It puts the feet back where they hang; without that they
   would follow the animation. In ENEMY_FEET_MODE_CLOSE the places from the animation become the ones the feet go to. */
// XBOX 0x00085f50 PC 0x004826a0
static void EnemyGhostCommonAnimeUpdateHook(sfObj *obj)
{
    EnemyGhostCommonWork *gcw;
    EnemyGhostFeetParameter *pfp;
    EnemyIKHandle *ikh;
    sgBone *bone;
    float fpos[2][4];
    float gpos[2][4];
    float frot[2][4];
    int i;
    int n;
    int mode;

    gcw = EnemyObjGhostCommonWork(obj);
    if (!gcw || !gcw->feet) return;
    mode = EnemyFeetGetMode(gcw->feet);
    if (mode == ENEMY_FEET_MODE_FIX) return;
    pfp = gcw->feet_parameter;
    if (!pfp) return;
    EnemyFeetGetPosAndRot(gcw->feet, fpos, frot);
    for (i = 0; i < 2; i++) {
        ikh = gcw->feet_IKHandle[i];
        n = pfp->bone_name[i];
        bone = EnemyObjGetCharaBone(obj, n);
        if (mode >= ENEMY_FEET_MODE_CLOSE) EnemyIKHandleGetPos(ikh, gpos[i]);
        EnemyIKHandleRestore(ikh, bone);
        EnemyIKHandleCoordinate(ikh, RAD(15.0f));
        n = pfp->heel_bone_name[i];
        bone = EnemyObjGetCharaBone(obj, n);
        sgBoneSetAbsRot(bone, frot[i]);
        n = pfp->toe_bone_name[i];
        bone = EnemyObjGetCharaBone(obj, n);
        sgBoneSetAbsRot(bone, frot[i]);
    }
    if (mode >= ENEMY_FEET_MODE_CLOSE) {
        EnemyFeetSetTarget(gcw->feet, gpos);
        EnemyFeetSetMode(gcw->feet, ENEMY_FEET_MODE_CLOSE);
    }
}

/* After CLOSE or FIX the feet start hanging from where they are now. Once they belong to the animation (FIX), CLOSE changes
   nothing. */
// XBOX 0x00086080 PC 0x004827e0
void EnemyGhostCommonFeetSetMode(sfObj *obj, EnemyFeetMode mode)
{
    EnemyGhostCommonWork *gcw;
    EnemyFeetMode omode;
    float pos[2][4];
    float rot[2][4];
    int i;

    gcw = EnemyObjGhostCommonWork(obj);
    omode = EnemyFeetGetMode(gcw->feet);
    if (mode == omode) return;
    if (mode == ENEMY_FEET_MODE_CLOSE && omode == ENEMY_FEET_MODE_FIX) return;
    EnemyFeetSetMode(gcw->feet, mode);
    if (omode >= ENEMY_FEET_MODE_CLOSE) {
        for (i = 0; i < 2; i++) {
            EnemyObjGetCharaBonePosAndRot(obj, gcw->feet_parameter->heel_bone_name[i], pos[i], rot[i]);
            EnemyIKHandleUse(gcw->feet_IKHandle[i]);
        }
        EnemyFeetResetPos(gcw->feet, pos, rot);
    }
}

// XBOX 0x00086130 PC 0x00482890
void EnemyGhostCommonFeetSwingStart(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    EnemyFeetSetSwingMode(gcw->feet, 1);
}

// XBOX 0x00086150 PC 0x004828b0
void EnemyGhostCommonFeetSwingStop(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    EnemyFeetSetSwingMode(gcw->feet, 0);
}

/* A sound at the ghost, which goes along with it (EnemyGhostCommonHandle). A ghost has only one sound of this kind, here or at the wall: the last one
   stops. The same one again goes on. */
// XBOX 0x00086170 PC 0x004828d0
void EnemyGhostCommonSoundCall(sfObj *obj, int sound)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);

    if (gcw && gcw->sound_no != sound) {
        if (gcw->sound_no) EnemySoundStop(gcw->sound_no, gcw->sound_slot);
        gcw->sound_slot = EnemySoundCallTX(obj, sound);
        gcw->sound_no = sound;
        gcw->sound_type = GHOST_SOUND_AT_GHOST;
    }
}

/* The same at the wall, at enter_pos. While a sound at the wall is playing, no other one starts there. */
// XBOX 0x000861d0 PC 0x00482930
void EnemyGhostCommonWallSoundCall(sfObj *obj, int sound)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);

    if (gcw && gcw->sound_type != GHOST_SOUND_AT_WALL) {
        if (gcw->sound_no) EnemySoundStop(gcw->sound_no, gcw->sound_slot);
        gcw->sound_slot = EnemySoundCall(sound, 1.0f, gcw->enter_pos);
        gcw->sound_no = sound;
        gcw->sound_type = GHOST_SOUND_AT_WALL;
    }
}

// XBOX 0x00086240 PC 0x004829a0
void EnemyGhostCommonSoundStop(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);

    if (gcw && gcw->sound_no) {
        EnemySoundStop(gcw->sound_no, gcw->sound_slot);
        gcw->sound_slot = -1;
        gcw->sound_no = 0;
        gcw->sound_type = GHOST_SOUND_NONE;
    }
}

/* One frame of the hanging feet (en_pendulum.c): they get the hips and the calves, and give back where heels and toes are. While the feet belong to
   the animation (FIX) it only lets go of the legs. */
// XBOX 0x00086290 PC 0x004829f0
static void EnemyGhostCommonFeetControl(sfObj *obj)
{
    EnemyGhostCommonWork *gcw;
    EnemyGhostFeetParameter *pfp;
    float cpos[2][4];
    float fpos[2][4];
    float frot[2][4];
    float *wrot;
    sgBone *bone;
    int i;

    gcw = EnemyObjGhostCommonWork(obj);
    if (!gcw->feet) return;
    pfp = gcw->feet_parameter;
    if (EnemyFeetGetMode(gcw->feet) == ENEMY_FEET_MODE_FIX) {
        for (i = 0; i < 2; i++) EnemyIKHandleRelease(gcw->feet_IKHandle[i]);
        return;
    }
    bone = EnemyObjGetCharaBone(obj, pfp->waist_bone_name);
    wrot = sgBoneAbsRot(bone);
    for (i = 0; i < 2; i++) {
        bone = EnemyObjGetCharaBone(obj, pfp->heel_bone_name[i]);
        bone = sgBoneParent(bone);
        sgBoneGetAbsRot(bone, frot[i]);
        bone = sgBoneParent(bone);
        sgBoneGetAbsTrans(bone, cpos[i]);
    }
    EnemyFeetSetScale(gcw->feet, EnemyObjCharaScale(obj));
    EnemyFeetMove(gcw->feet, cpos, wrot, frot);
    EnemyFeetGetPosAndRot(gcw->feet, fpos, frot);
    for (i = 0; i < 2; i++) {
        EnemyIKHandleSetPos(gcw->feet_IKHandle[i], fpos[i]);
        bone = EnemyObjGetCharaBone(obj, pfp->heel_bone_name[i]);
        sgBoneSetAbsRot(bone, frot[i]);
        bone = EnemyObjGetCharaBone(obj, pfp->toe_bone_name[i]);
        sgBoneSetAbsRot(bone, frot[i]);
    }
}

/* Makes the stain at enter_pos, where the ghost goes into the wall or comes out. splash is its EnemyGhostStainWork.spot_type. In three places the
   stain is moved a little, probably because the wall that is seen is not where the point lies. */
// XBOX 0x000863f0 PC 0x00482b70
void EnemyGhostCommonStainAppear(sfObj *obj, int splash)
{
    EnemyGhostCommonWork *gcw;
    sgVec4 pos;

    gcw = EnemyObjGhostCommonWork(obj);
    if (gcw->stain_work) EnemyGhostStainDisappear(gcw->stain_work);
    sgVectorCopy(pos, gcw->enter_pos);
    if ((EnemyNowStage() == GAME_STAGE_HOME || EnemyNowStage() == GAME_STAGE_PAST_HOME) && pos[2] > -2033.0f && pos[2] < -1970.0f)
        pos[2] = -2047.0f;
    if (EnemyNowStage() == GAME_STAGE_SUBWAY && EnemyNowScene() == SCENE_SB07_ESCALATOR_TOP && pos[0] > 470.0f && pos[0] < 488.0f) pos[0] = 488.0f;
    if (EnemyNowStage() == GAME_STAGE_WATER && EnemyNowScene() == SCENE_MZ32_WATER_WHEEL && pos[2] < -940.0f) pos[2] = -940.0f;
    gcw->stain_work = EnemyGhostStainConstruct(pos, gcw->wall_normal, splash, gcw->wall_thickness, gcw->gs_parameter);
}

// XBOX 0x000864f0 PC 0x00482c90
void EnemyGhostCommonStainDisappear(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    if (gcw->stain_work) {
        EnemyGhostStainDisappear(gcw->stain_work);
        gcw->stain_work = 0;
    }
}

// XBOX 0x00086520 PC 0x00482cc0
void EnemyGhostCommonStickyAppear(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    EnemyEffectStickyStart(gcw->sticky_work, gcw->enter_pos, gcw->wall_normal);
    gcw->sticky_mode = GHOST_STICKY_HOLD;
}

// XBOX 0x00086550 PC 0x00482cf0
void EnemyGhostCommonStickyCut(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    if (gcw->sticky_mode) {
        EnemyEffectStickyCut(gcw->sticky_work);
        gcw->sticky_mode = GHOST_STICKY_CUT;
    }
}

// XBOX 0x00086580 PC 0x00482d20
void EnemyGhostCommonSetTransparency(sfObj *obj, float transparency)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    gcw->transparency = transparency;
}

// XBOX 0x000865a0 PC 0x00482d40
float EnemyGhostCommonGetTransparency(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    return gcw->transparency;
}

/* Once per frame, after the ghost has moved: feet, threads, sound, and the times that run. */
// XBOX 0x00087de0 PC 0x00484430
void EnemyGhostCommonHandle(sfObj *obj)
{
    EnemyGhostCommonWork *gcw;
    EnemyPlayerDirectionDifferentData *pd;

    gcw = EnemyObjGhostCommonWork(obj);
    sgAnimeBonesUpdateAll(EnemyObjCharaAnime(obj));
    EnemyGhostCommonFeetControl(obj);
    if (gcw->block_hit_work) EnemyGhostCommonBlockHitControl(obj);         /* never: see set_block_hit */

    switch (gcw->sticky_mode) {
    case GHOST_STICKY_HOLD:
        EnemyEffectStickyControl(gcw->sticky_work);
        break;
    case GHOST_STICKY_CUT:
        EnemyEffectStickyControl(gcw->sticky_work);
        if (EnemyEffectStickyCheckDisappear(gcw->sticky_work)) {
            EnemyEffectStickyDestruct(gcw->sticky_work);
            gcw->sticky_mode = GHOST_STICKY_NONE;
        }
        break;
    }

    /* it is slow while the player looks this way, and fast while it is behind him */
    pd = &gcw->player_dirdiff;
    pd->pos = EnemyObjCharaCenterPos(obj);
    switch (gcw->move_mode) {
    case GHOST_MOVE_SLOW:
        EnemyEventSet(EnemyEDPlayerDirOtherSide, pd, (void (*)(void *, int))EnemyEDGhostCommonSetHighSpeedMode, obj);
        break;
    case GHOST_MOVE_FAST:
        EnemyEventSet(EnemyEDPlayerDirThisSide, pd, (void (*)(void *, int))EnemyEDGhostCommonSetLowSpeedMode, obj);
        break;
    }

    if (EnemyCheckCharaClip(obj)) gcw->hide_time += EnemySecondPerFrame();
    else gcw->hide_time = 0.0f;
    if (gcw->down_timer > 0.0f) {
        gcw->down_timer -= EnemySecondPerFrame();
        if (gcw->down_timer < 0.0f) gcw->down_timer = 0.0f;
    }

    switch (gcw->sound_type) {
    case GHOST_SOUND_AT_GHOST:
        EnemySoundCallChangeT(obj, gcw->sound_no, gcw->sound_slot);
        break;
    case GHOST_SOUND_AT_WALL:
        EnemySoundCallChange(gcw->sound_no, gcw->sound_slot, 1.0f, gcw->enter_pos);
        break;
    }
    EnemySetShadowOffBySphereHit(obj, EnemyClMovePartSize(obj) * 2.0f);
}

/* Draws only the threads. The ghost itself is drawn as the object's character: EnemyGhostCommonDrawCharacter. */
// XBOX 0x000865c0 PC 0x00482d60
void EnemyGhostCommonDraw(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    EnemyObjDrawCommonHandle(obj);
    if (gcw->sticky_mode) EnemyEffectStickyDraw(gcw->sticky_work);
    EnemySystemPutAway();
}

/* Has the ghost drawn in this frame, by its transparency; not at all while the camera is inside it. */
// XBOX 0x00086600 PC 0x00482da0
void EnemyGhostCommonDrawCharacter(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    sfCharacterSetDrawOff(EnemyObjChara(obj), EnemyClCheckHitCamera(obj, 0));
    EnemyObjCharaDrawTransparencyNN(obj, gcw->transparency);
}

/* Returns 1 if the nearest free point where ghosts go through the wall is within `range` of pos. */
// XBOX 0x00086640 PC 0x00482de0
int EnemyGhostCommonCheckNearGhostPoint(float *pos, float range)
{
    EnemySearchPoint *esp;
    sgVec4 tpos;

    esp = EnemySearchPointTmpAllocate();
    if (EnemySearchNearestGhostPoint(esp, pos, 0)) {
        EnemySearchPointGetPos(esp, tpos);
        if (EnemyMeasureTargetDistXZSq(tpos, pos) < range * range) return 1;
    }
    return 0;
}

// XBOX 0x000866a0 PC 0x00482e40
void EnemyGhostCommonResetPath(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    EnemySearchPathReset(gcw->search_d);
    gcw->search_mode = 0;
}

/* Returns 1 if there is a way through the room from pos to target. */
// XBOX 0x000866c0 PC 0x00482e60
int EnemyGhostCommonCheckPath(sfObj *obj, float *target, float *pos)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    EnemySearchPathReset(gcw->search_d);
    return EnemySearchPath(gcw->search_d, 0, pos, target);
}

/* Looks for a way from pos to target, also through a wall if one divides the scene (EnemyGetPartitionInScene). dst gets the place to go to next.
   Returns a GHOST_PATH_...: a wall to go through counts as near within broad_range.
   hit_range is how much room the ghost needs to each side. */
// XBOX 0x000866f0 PC 0x00482e90
int EnemyGhostCommonSearchPath(sfObj *obj, float *dst, float *target, float *pos, float hit_range, float broad_range)
{
    EnemyGhostCommonWork *gcw;
    EnemySearchPoint *esp;
    sgVec4 tpos;

    gcw = EnemyObjGhostCommonWork(obj);
    sgVectorCopy(dst, target);
    if (!gcw->search_d) return GHOST_PATH_NONE;
    esp = EnemySearchPointTmpAllocate();
    if (!gcw->search_mode) {                /* a wall in between: go to a ghost point near the way */
        if (!EnemySearchPath(gcw->search_d, esp, pos, target)) return GHOST_PATH_NONE;
        if (EnemyGetPartitionInScene(pos) != EnemyGetPartitionInScene(target)) {
            EnemySearchPathGetLastPos(gcw->search_d, tpos);
            if (EnemySearchAppearPointNearLine(esp, tpos, pos, broad_range)) {
                gcw->search_mode = 1;
                EnemySearchPointGetPos(esp, gcw->enter_pos);
                EnemySearchPath(gcw->search_d, esp, pos, gcw->enter_pos);
            }
        }
    } else {                                /* on its way to that point, as long as the wall is still in between */
        if (!EnemySearchPath(gcw->search_d, esp, pos, gcw->enter_pos)) return GHOST_PATH_NONE;
        if (EnemyGetPartitionInScene(pos) == EnemyGetPartitionInScene(target)) gcw->search_mode = 0;
    }
    if (!EnemySearchPathGetTargetPoint(gcw->search_d, esp, pos, hit_range, broad_range)) return GHOST_PATH_NONE;
    EnemySearchPointGetPos(esp, dst);
    if (gcw->search_mode && EnemySearchPointIsGoal(esp)) {
        if (EnemyMeasureTargetDistSq(dst, pos) < broad_range * broad_range) return GHOST_PATH_WALL_NEAR;
        return GHOST_PATH_WALL_FAR;
    }
    return GHOST_PATH_GO;
}

/* The same, but never through a wall. Returns GHOST_PATH_GO or GHOST_PATH_NONE. */
// XBOX 0x00086860 PC 0x00483020
int EnemyGhostCommonSearchPathDirect(sfObj *obj, float *dst, float *target, float *pos, float hit_range, float broad_range)
{
    EnemyGhostCommonWork *gcw;
    EnemySearchPoint *esp;

    gcw = EnemyObjGhostCommonWork(obj);
    sgVectorCopy(dst, target);
    if (!gcw->search_d) return GHOST_PATH_NONE;
    esp = EnemySearchPointTmpAllocate();
    if (!EnemySearchPath(gcw->search_d, esp, pos, target)) return GHOST_PATH_NONE;
    if (!EnemySearchPathGetTargetPoint(gcw->search_d, esp, pos, hit_range, broad_range)) return GHOST_PATH_NONE;
    EnemySearchPointGetPos(esp, dst);
    return GHOST_PATH_GO;
}

/* Chooses at random, but rather near pos, a free point where a ghost can appear, and copies it to dst. Points in walls count only if they are more
   than 2 m from ignore_pos (may be 0). warp_prob, 0 to 1, is how much points in the room are preferred to points in walls. Returns a
   GHOST_POINT_....

   Points in the room ("warp points") are supported everywhere, but no scene has any: the last column of the tables in game_dataset.c is always 0. So
   wn is always 0, warp_prob becomes 0, and the result is never GHOST_POINT_IN_ROOM. */
// XBOX 0x000868f0 PC 0x004830c0
int EnemyGhostCommonSearchAppearPoint(float *dst, float *pos, float warp_prob, float *ignore_pos)
{
    int i;
    int n;
    int an;
    int wn;
    int mn;
    float d;
    float md;
    sgQsortEasyData *qs_base;
    float *ppos;
    float *tpos;
    float *ptpos;
    EnemySearchPoint *esp;

    an = EnemySearchAppearPointNumber();
    wn = EnemySearchWarpPointNumber();
    if (an + wn == 0) return GHOST_POINT_NONE;
    if (an == 0) warp_prob = 1.0f;
    if (wn == 0) warp_prob = 0.0f;

    /* qs_base: distance and number of each point, to be sorted. tpos: their places, with the chance to be taken in [3]; behind them a copy of pos */
    qs_base = sgMalloc(0, (an + wn) * sizeof(sgQsortEasyData));
    tpos = sgMalloc(0, (an + wn + 1) * sizeof(sgVec4));
    ppos = tpos + (an + wn) * 4;
    esp = EnemySearchPointTmpAllocate();
    sgVectorCopy(ppos, pos);
    ptpos = tpos;
    md = 1.7014118e38f;                     /* the nearest that can be taken: its distance and number */
    mn = -1;

    /* the points in walls, 0 to an - 1. One that cannot be taken is sorted behind all others. BUG (original): there it counts as point 0 once more,
       as its data is 0; that hardly ever matters */
    for (i = 0; i < an; i++, ptpos += 4) {
        if (EnemySearchPointIsLockG(i)) {
            qs_base[i].value = SORT_LAST;
            qs_base[i].data = 0;
            ptpos[3] = 0.0f;
            continue;
        }
        EnemySearchAppearPointGet(esp, i);
        EnemySearchPointGetPos(esp, ptpos);
        if (ignore_pos && EnemyMeasureTargetDistSq(ignore_pos, ptpos) < METER(2.0f) * METER(2.0f)) {
            qs_base[i].value = SORT_LAST;
            qs_base[i].data = 0;
            ptpos[3] = 0.0f;
            continue;
        }
        d = EnemyMeasureTargetDist(ppos, ptpos);
        if (warp_prob < 1.0f && d < md) {
            md = d;
            mn = i;
        }
        qs_base[i].value = ftoi4(d);
        qs_base[i].data = (void *)i;
        ptpos[3] = 1.0f - warp_prob;
    }

    /* the points in the room, from an on: never any. BUG (original): behind a locked one ptpos is not moved on, so all places after it would be one
       too far to the front */
    for (i = 0; i < wn; i++) {
        n = i + an;
        if (EnemySearchPointIsLockW(i)) {
            qs_base[n].value = SORT_LAST;
            qs_base[n].data = 0;
            ptpos[3] = 0.0f;
            continue;
        }
        EnemySearchWarpPointGet(esp, i);
        EnemySearchPointGetPos(esp, ptpos);
        d = EnemyMeasureTargetDistXZ(ppos, ptpos);
        if (warp_prob > 0.0f && d < md) {
            md = d;
            mn = n;
        }
        qs_base[n].value = ftoi4(d);
        qs_base[n].data = (void *)n;
        ptpos[3] = warp_prob;
        ptpos += 4;
    }
    if (mn < 0) {
        sgFree(0, tpos);
        sgFree(0, qs_base);
        return GHOST_POINT_NONE;
    }

    /* from the nearest to the farthest: each is taken with half its chance; then once more, each with its full chance; if none is, the nearest */
    sgQsortEasy(qs_base, an + wn);
    for (i = 0; i < an + wn; i++) {
        n = (int)qs_base[i].data;
        d = tpos[n * 4 + 3];
        if (d * sgMathRandF() > sgMathRandF()) break;
    }
    if (i == an + wn) {
        for (i = 0; i < an + wn; i++) {
            n = (int)qs_base[i].data;
            d = tpos[n * 4 + 3];
            if (sgMathRandF() < d) break;
        }
        if (i == an + wn) n = mn;
    }

    appear_point_is_nearest = n == mn;
    sgVectorCopy(dst, tpos + n * 4);
    sgFree(0, tpos);
    sgFree(0, qs_base);
    return n >= an ? GHOST_POINT_IN_ROOM : GHOST_POINT_IN_WALL;
}

/* Takes the wall at the free ghost point nearest to pos; dst gets the place. Returns what EnemyGhostCommonSetEnterPoint returns. For a thin wall
   wall_normal then points the way the ghost goes, away from pos; otherwise it points out of the wall. */
// XBOX 0x00087f50 PC 0x004845b0
int EnemyGhostCommonSearchEnterPoint(sfObj *obj, float *dst, float *pos)
{
    EnemyGhostCommonWork *gcw;
    EnemySearchPoint *esp;
    sgVec4 vec;
    int r;

    gcw = EnemyObjGhostCommonWork(obj);
    esp = EnemySearchPointTmpAllocate();
    if (!EnemySearchNearestGhostPoint(esp, pos, 0)) return GHOST_WALL_NONE;
    EnemySearchPointGetPos(esp, dst);
    r = EnemyGhostCommonSetEnterPoint(obj, dst);
    switch (r) {
    case GHOST_WALL_THIN:
        sgVector3Sub(vec, gcw->enter_pos, pos);
        if (sgVector3Dot(vec, gcw->wall_normal) < 0.0f) sgVectorNeg(gcw->wall_normal, gcw->wall_normal);
        /* fall through */
    case GHOST_WALL_THICK:
        sgVectorCopy(dst, gcw->enter_pos);
        break;
    }
    return r;
}

/* Takes the wall at pos, a ghost point, as the one to go into or come out of: sets enter_pos, wall_normal and wall_thickness, and locks the point.
   enter_pos is moved a little at random, so that the ghost does not always use the same spot. Returns a GHOST_WALL_.... */
// XBOX 0x00086ca0 PC 0x00483430
int EnemyGhostCommonSetEnterPoint(sfObj *obj, float *pos)
{
    EnemyGhostCommonWork *gcw;
    EnemySearchPoint *esp;
    EnemyMeasureResult mres;
    sgVec4 tpos;
    sgVec4 wpos;
    sgVec4 vec;
    int r;

    gcw = EnemyObjGhostCommonWork(obj);
    esp = EnemySearchPointTmpAllocate();
    if (!EnemyClGetWallNormal(gcw->wall_normal, pos, METER(0.5f))) return GHOST_WALL_NONE;
    sgVectorCopy(gcw->enter_pos, pos);
    gcw->wall_thickness = 0.0f;
    r = GHOST_WALL_THICK;
    if (EnemySearchNearestGhostPoint(esp, pos, 0)) {
        EnemySearchPointGetPos(esp, tpos);
        if (EnemyMeasureTargetDistSq(tpos, pos) < METER(0.5f) * METER(0.5f)) {
            if (EnemySearchPointIsThinWall(esp)) {
                gcw->wall_thickness = EnemyGetWallThickness(tpos);
                r = GHOST_WALL_THIN;
            }
            /* the height: 1 to 1.6 m above the floor in front of the wall; a point higher than 1.6 m moves up or down by up to 80 cm.
               It counts only if the step along the wall succeeds, too */
            sgVector3Scale(vec, gcw->wall_normal, METER(0.5f));
            sgVector3Add(vec, tpos, vec);
            if (EnemyMeasureFloor(&mres, vec)) {
                if (mres.pos[1] + 10.0f > tpos[1] && tpos[1] >= mres.pos[1] - METER(1.6f)) {
                    tpos[1] = mres.pos[1] - (sgMathRandF() * 120.0f + METER(1.0f));
                } else {
                    tpos[1] += sgMathRandFs() * METER(0.8f);
                }
                /* and along the wall, up to 80 cm, if the wall is flat there; in the water prison in any case */
                if (EnemyClGetWallPos(wpos, tpos, gcw->wall_normal, METER(0.5f))) {
                    sgVectorClear(vec);
                    vec[0] = -gcw->wall_normal[2];
                    vec[2] = gcw->wall_normal[0];
                    sgVector3Scale(vec, vec, sgMathRandFs() * METER(0.8f));
                    sgVector3Add(wpos, wpos, vec);
                    if (EnemyClCheckTargetSpace(wpos, gcw->wall_normal, METER(0.5f), METER(0.5f)) > 0 || EnemyNowStage() == GAME_STAGE_WATER) {
                        sgVector3Add(tpos, tpos, vec);
                        sgVectorCopy(gcw->enter_pos, tpos);
                    }
                }
            }
        }
    }
    EnemySearchPointLock(esp);
    EnemySearchPointDataWrite((sfWork *)&gcw->enter_pos[3], esp);
    return r;
}

/* The same for the ghost point with that number, if it is free; only its height is moved. The one caller, EnemyMultiControlInit, never gets that
   far. */
// XBOX 0x00086ed0 PC 0x004836d0
int EnemyGhostCommonSetEnterPointByNum(sfObj *obj, int num)
{
    EnemyGhostCommonWork *gcw;
    EnemySearchPoint *esp;
    sgVec4 pos;
    sgVec4 vec;
    EnemyMeasureResult mres;
    int r;

    gcw = EnemyObjGhostCommonWork(obj);
    if (EnemySearchPointIsLockG(num)) return GHOST_WALL_NONE;
    esp = EnemySearchPointTmpAllocate();
    if (!EnemySearchAppearPointGet(esp, num)) return GHOST_WALL_NONE;
    EnemySearchPointGetPos(esp, pos);
    if (!EnemyClGetWallNormal(gcw->wall_normal, pos, METER(0.5f))) return GHOST_WALL_NONE;
    sgVectorCopy(gcw->enter_pos, pos);
    gcw->wall_thickness = 0.0f;
    r = GHOST_WALL_THICK;
    if (EnemySearchPointIsThinWall(esp)) {
        gcw->wall_thickness = EnemyGetWallThickness(pos);
        r = GHOST_WALL_THIN;
    }
    sgVector3Scale(vec, gcw->wall_normal, METER(0.5f));
    sgVector3Add(vec, pos, vec);
    if (EnemyMeasureFloor(&mres, vec)) {
        if (mres.pos[1] + 10.0f > pos[1] && pos[1] >= mres.pos[1] - METER(1.6f)) pos[1] = mres.pos[1] - (sgMathRandF() * 120.0f + METER(1.0f));
        sgVectorCopy(gcw->enter_pos, pos);
    }
    EnemySearchPointLock(esp);
    EnemySearchPointDataWrite((sfWork *)&gcw->enter_pos[3], esp);
    return r;
}

/* Locks the point in the room at pos. Never reached: there are no such points (EnemyGhostCommonSearchAppearPoint). */
// XBOX 0x00087030 PC 0x00483870
void EnemyGhostCommonWarpPointLock(sfObj *obj, float *pos)
{
    EnemyGhostCommonWork *gcw;
    EnemySearchPoint *esp;

    esp = EnemySearchPointTmpAllocate();
    if (!EnemySearchNearestWarpPoint(esp, pos)) return;
    gcw = EnemyObjGhostCommonWork(obj);
    EnemySearchPointLock(esp);
    EnemySearchPointDataWrite((sfWork *)&gcw->enter_pos[3], esp);
}

/* The ghost has done with its point: others may take it. */
// XBOX 0x00087070 PC 0x004838b0
void EnemyGhostCommonEnterPointUnlock(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    EnemySearchPointUnlockD((sfWork *)&gcw->enter_pos[3]);
    EnemySearchPointDataReset((sfWork *)&gcw->enter_pos[3]);
}

/* for the other side of the wall */
// XBOX 0x00087090 PC 0x004838d0
void EnemyGhostCommonReverseWallNormal(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    sgVectorNeg(gcw->wall_normal, gcw->wall_normal);
}

// XBOX 0x000870b0 PC 0x00483900
void EnemyGhostCommonGetEnterPos(sfObj *obj, float *pos)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    sgVectorCopy(pos, gcw->enter_pos);
}

// XBOX 0x000870d0 PC 0x00483930
void EnemyGhostCommonGetWallNormal(sfObj *obj, float *normal)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    sgVectorCopy(normal, gcw->wall_normal);
}

// XBOX 0x000870f0 PC 0x00483960
float EnemyGhostCommonGetWallThickness(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    return gcw->wall_thickness;
}

/* Registers what happens when pos and target are nearer than dist. exec_func is a function, or, if it is below 0x10000, the step to go to. */
static void EnemyGhostCommonSetEventMeasure(sfObj *obj, float *target, float *pos, float dist, void (*exec_func)(void *, int),
                                            int (*test_func)(void *))
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    EnemyMeasureTargetData *pm = &gcw->measure_target;

    pm->pos = pos;
    pm->target = target;
    pm->dist = dist;
    if ((int)exec_func < 0x10000) EnemyEventSetChangeStep(test_func, pm, obj, (int)exec_func);
    else EnemyEventSet(test_func, pm, exec_func, obj);
}

// XBOX 0x00087110 PC 0x00483980
void EnemyGhostCommonSetEventMeasureTargetNearXZ(sfObj *obj, float *target, float *pos, float dist, void (*exec_func)(void *, int))
{
    EnemyGhostCommonSetEventMeasure(obj, target, pos, dist, exec_func, EnemyEDMeasureTargetNearXZ);
}

// XBOX 0x00087170 PC 0x004839e0
void EnemyGhostCommonSetFloatParameter(sfObj *obj, EnemyGhostFloatParameter *pfp)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    gcw->float_parameter = pfp;
}

/* ---------------------------------------------------------------- floating. standard_height is where the ghost wants to be, `height` where it is,
   both as heights of its middle in the world. SetHeight... only sets a new goal; ResetHeight... also begins from where the ghost is now, without
   speed */

// XBOX 0x00087190 PC 0x00483a00
void EnemyGhostCommonResetHeight(sfObj *obj, float standard_height)
{
    EnemyGhostCommonWork *gcw;
    EnemyMeasureResult mres;
    float *pos;

    gcw = EnemyObjGhostCommonWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    if (EnemyMeasureMyFloor(&mres, obj)) gcw->standard_height = mres.pos[1] + standard_height;
    else gcw->standard_height = pos[1];
    gcw->height = pos[1];
    gcw->height_accel = 0.0f;
}

// XBOX 0x000871f0 PC 0x00483a70
void EnemyGhostCommonSetHeight(sfObj *obj, float standard_height)
{
    EnemyGhostCommonWork *gcw;
    EnemyMeasureResult mres;

    gcw = EnemyObjGhostCommonWork(obj);
    if (EnemyMeasureMyFloor(&mres, obj)) gcw->standard_height = mres.pos[1] + standard_height;
}

// XBOX 0x00087230 PC 0x00483ab0
void EnemyGhostCommonResetHeightTarget(sfObj *obj, float standard_height)
{
    EnemyGhostCommonWork *gcw;
    float *pos;

    gcw = EnemyObjGhostCommonWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    gcw->standard_height = standard_height;
    gcw->height = pos[1];
    gcw->height_accel = 0.0f;
}

// XBOX 0x00087270 PC 0x00483ae0
void EnemyGhostCommonSetHeightTarget(sfObj *obj, float standard_height)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    gcw->standard_height = standard_height;
}

// XBOX 0x00087290 PC 0x00483b00
void EnemyGhostCommonSetHeightAccel(sfObj *obj, float accel)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    gcw->height_accel = accel;
}

// XBOX 0x000872b0 PC 0x00483b20
void EnemyGhostCommonSetFloatMode(sfObj *obj, EnemyGhostFloatMode mode)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);

    if (gcw->float_mode != mode) {
        gcw->float_mode = mode;
        gcw->height = EnemyObjCharaCenterPos(obj)[1];
        gcw->height_accel = 0.0f;
    }
}

/* One frame of floating: moves the ghost up or down as float_mode says. y points down, so a larger height is lower. BUG (original): in two places it
   is taken as if y pointed up. The floating at random (NORMAL, SLOW, THROUGH) is limited by descent_speed on the way up and by rise_speed on the way
   down; nobody notices, for each ghost has the same number for both. And INTOCEILING moves the ghost down, away from the ceiling; whether a ghost
   ever goes into a ceiling is not known. */
// XBOX 0x000872f0 PC 0x00483b60
void EnemyGhostCommonHeightControl(sfObj *obj)
{
    EnemyGhostCommonWork *gcw;
    EnemyGhostFloatParameter *pfp;
    EnemyMeasureResult mres;
    float *pos;
    float *rot;                             /* set, but never read */
    sgVec4 tpos;
    sgVec4 move;
    float d;
    float d2;
    float dt;
    float s;
    float floor_height;
    int f;

    gcw = EnemyObjGhostCommonWork(obj);
    pfp = gcw->float_parameter;
    if (!pfp || gcw->float_mode == ENEMY_GHOST_FLOAT_NOMOVE) return;
    s = EnemyObjCharaScale(obj);
    pos = EnemyObjCharaCenterPos(obj);
    rot = EnemyObjCharaRot(obj);

    /* something else has moved it: go on from there */
    if (sgMathAbsF(gcw->height - pos[1]) > 2.0f) {
        gcw->height = pos[1];
        if (gcw->height_accel > 0.0f && EnemyClCheckLastCollideFloor(obj)) gcw->height_accel = 0.0f;
    }
    EnemyClGetMove(obj, move);
    sgVector3Add(tpos, pos, move);

    /* what counts as the floor; in a wall the bottom of the scene */
    switch (gcw->float_mode) {
    case ENEMY_GHOST_FLOAT_NORMAL_IW:
    case ENEMY_GHOST_FLOAT_SLOW_IW:
    case ENEMY_GHOST_FLOAT_STAY_IW:
    case ENEMY_GHOST_FLOAT_THROUGH:
    case ENEMY_GHOST_FLOAT_THROUGH_STAY:
        floor_height = EnemyGetAbyssHeightInScene();
        break;
    default:
        if (EnemyMeasureMyFloor(&mres, obj)) floor_height = mres.pos[1];
        else floor_height = EnemyGetAbyssHeightInScene();
        break;
    }

    d = gcw->standard_height;
    dt = EnemySecondPerFrame();
    switch (gcw->float_mode) {
    case ENEMY_GHOST_FLOAT_NORMAL:
    case ENEMY_GHOST_FLOAT_NORMAL_IW:
        d = sgMathMinF(d, floor_height - pfp->lower_limit * s);
        /* fall through */
    case ENEMY_GHOST_FLOAT_THROUGH:
        sgMathNoise1f(&gcw->height, &gcw->height_accel, d, pfp->noise_limit, pfp->noise_rate, pfp->noise_t_rate, pfp->noise_a_rate);
        gcw->height_accel = sgMathClampF(gcw->height_accel, -pfp->descent_speed * dt, pfp->rise_speed * dt);
        break;
    case ENEMY_GHOST_FLOAT_SLOW:
    case ENEMY_GHOST_FLOAT_SLOW_IW:
        d = sgMathMinF(d, floor_height - pfp->lower_limit * s);
        sgMathNoise1f(&gcw->height, &gcw->height_accel, d, pfp->noise_limit * 0.2f, pfp->noise_rate * 0.2f, pfp->noise_t_rate * 0.2f, pfp->noise_a_rate);
        gcw->height_accel = sgMathClampF(gcw->height_accel, -pfp->descent_speed * dt, pfp->rise_speed * dt);
        break;
    case ENEMY_GHOST_FLOAT_STAY:
    case ENEMY_GHOST_FLOAT_STAY_IW:
        d = sgMathMinF(d, floor_height - pfp->lower_limit * s);
        /* fall through */
    case ENEMY_GHOST_FLOAT_THROUGH_STAY:
        if (gcw->height > d) d2 = pfp->rise_speed * dt;
        else d2 = pfp->descent_speed * dt;
        gcw->height = EnemyCloseToTarget(gcw->height, d, d2);
        gcw->height_accel *= pfp->noise_a_rate;
        break;
    case ENEMY_GHOST_FLOAT_INTOFLOOR:
        gcw->height += pfp->descent_speed * dt;
        gcw->height_accel *= pfp->noise_a_rate;
        break;
    case ENEMY_GHOST_FLOAT_INTOCEILING:
        gcw->height += pfp->rise_speed * dt;
        gcw->height_accel *= pfp->noise_a_rate;
        break;
    case ENEMY_GHOST_FLOAT_FALL:
        gcw->height += pfp->fall_speed * dt;
        gcw->height_accel *= pfp->noise_a_rate;
        break;
    }

    /* not nearer to the floor than allowed. f: it has fallen that far */
    f = 0;
    switch (gcw->float_mode) {
    case ENEMY_GHOST_FLOAT_INTOFLOOR:
    case ENEMY_GHOST_FLOAT_THROUGH:
    case ENEMY_GHOST_FLOAT_THROUGH_STAY:
        break;
    default:
        if (gcw->float_mode == ENEMY_GHOST_FLOAT_FALL) d = floor_height - pfp->fall_limit * s;
        else d = floor_height - pfp->lower_limit * s;
        if (gcw->height > d) {
            gcw->height = sgMathMaxF(gcw->height - pfp->rise_speed * dt, d);
            if (gcw->float_mode == ENEMY_GHOST_FLOAT_FALL) f = 1;
        }
        break;
    }

    sgVectorClear(move);
    move[1] = gcw->height - tpos[1];
    gcw->landing = f;
    if (f) EnemyClLanding(obj, pfp->fall_limit);
    else EnemyClAddMoveDirect(obj, move);
}

/* Returns 1 if it has fallen to the floor (ENEMY_GHOST_FLOAT_FALL). */
// XBOX 0x000877a0 PC 0x00483ec0
int EnemyGhostCommonCheckLanding(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    return gcw->landing;
}

// XBOX 0x000877c0 PC 0x00483ee0
void EnemyGhostCommonResetHideTime(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    gcw->hide_time = 0.0f;
}

// XBOX 0x000877e0 PC 0x00483f00
float EnemyGhostCommonHideTime(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    return gcw->hide_time;
}

// XBOX 0x00087800 PC 0x00483f20
void EnemyGhostCommonSetDownTimer(sfObj *obj, float time)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    gcw->down_timer = time;
}

// XBOX 0x00087820 PC 0x00483f40
void EnemyGhostCommonAddDownTimer(sfObj *obj, float time)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    gcw->down_timer += time;
}

// XBOX 0x00087850 PC 0x00483f60
float EnemyGhostCommonDownTimer(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    return gcw->down_timer;
}

/* ---------------------------------------------------------------- a block that was to keep others away from the ghost: a box that counts as a wall
   of the map. There never is one: nothing here calls EnemyBlockHitMake, so block_hit_work stays 0 */

/* Works out the box, writes fixed numbers over most of it, and does nothing with it. */
// XBOX 0x00087870 PC 0x00483f80
static void set_block_hit(sfObj *obj)
{
    EnemyGhostCommonWork *gcw;
    EnemyBlockHit block_hit;
    EnemyMeasureResult mres;
    float rate;
    float size;
    float fh;
    float ch;

    gcw = EnemyObjGhostCommonWork(obj);
    rate = gcw->block_hit_ratio;
    block_hit.front = gcw->block_hit_front * rate;
    block_hit.rear = gcw->block_hit_rear * rate;
    EnemyClMovePartGetPos(obj, block_hit.center);
    size = EnemyClMovePartSize(obj) * rate;
    block_hit.width = size;
    if (EnemyMeasureMyFloor(&mres, obj)) {
        fh = mres.pos[1];
        ch = block_hit.center[1];
        block_hit.lower = sgMathMaxF(size, fh - ch + 10.0f);
        block_hit.upper = sgMathMaxF(size, ch - (fh - 200.0f));
    } else {
        block_hit.lower = size;
        block_hit.upper = size;
    }
    block_hit.rotate = EnemyQuatToAngle(EnemyObjCharaRot(obj));
    block_hit.rotate = -2.2f;
    block_hit.front = 500.0f;
    block_hit.rear = 150.0f;
    block_hit.width = 120.0f;
    if (gcw->block_hit_work) EnemyBlockHitDelete(gcw->block_hit_work);
}

// XBOX 0x000879e0 PC 0x004840a0
void EnemyGhostCommonSetBlockHit(sfObj *obj, float front, float rear)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);

    gcw->block_hit_front = front;
    gcw->block_hit_rear = rear;
    if (!gcw->block_hit_work) {
        gcw->block_hit_ratio = 0.0f;
        set_block_hit(obj);
    }
}

/* Never called. The box was to grow to its full size within a second. */
// XBOX 0x00087a30 PC 0x004840e0
static void EnemyGhostCommonBlockHitControl(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    if (gcw->block_hit_ratio >= 1.0f) return;
    gcw->block_hit_ratio = sgMathMinF(gcw->block_hit_ratio + EnemySecondPerFrame(), 1.0f);
    set_block_hit(obj);
}

// XBOX 0x00087aa0 PC 0x00484130
void EnemyGhostCommonDeleteBlockHit(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);

    if (gcw->block_hit_work) {
        EnemyBlockHitDelete(gcw->block_hit_work);
        gcw->block_hit_work = 0;
    }
    gcw->block_hit_ratio = 0.0f;
}

// XBOX 0x00087ae0 PC 0x00484170
void EnemyGhostCommonResetMoveMode(sfObj *obj, int move_mode)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    gcw->move_mode = move_mode;
}

/* Returns a GHOST_MOVE_.... EnemyGhostCommonHandle changes it. */
// XBOX 0x00087b00 PC 0x00484190
int EnemyGhostCommonMoveMode(sfObj *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    return gcw->move_mode;
}

// XBOX 0x00087b20 PC 0x004841b0
static void EnemyEDGhostCommonSetHighSpeedMode(void *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    gcw->move_mode = GHOST_MOVE_FAST;
}

// XBOX 0x00087b40 PC 0x004841d0
static void EnemyEDGhostCommonSetLowSpeedMode(void *obj)
{
    EnemyGhostCommonWork *gcw = EnemyObjGhostCommonWork(obj);
    gcw->move_mode = GHOST_MOVE_SLOW;
}

/* Can it get at the player? Returns a GHOST_ARRIVAL_.... HEIGHT: check_height above his feet (below 0: y points down) is less than 50 cm from the
   ghost's own height. The callers take that as a yes, too. */
// XBOX 0x00087b60 PC 0x004841f0
int EnemyGhostCommonCheckPlayerArrival(sfObj *obj, float check_height)
{
    if (EnemyCheckPlayerArrival(ENEMY_PLAYER_TYPE_PLAYER, EnemyObjTargetPos(obj), check_height)) return GHOST_ARRIVAL_FREE;
    if (sgMathAbsF(EnemyObjTargetPos(obj)[1] - EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER)[1] - check_height) < METER(0.5f))
        return GHOST_ARRIVAL_HEIGHT;
    return GHOST_ARRIVAL_NO;
}

/* ---------------------------------------------------------------- the ghost holds the player's heart: what happens to him is in
   player_battle_hit.c (PlayerBattleHitHoldSet, PlayerBattleHitSetPos, PlayerBattleHitHoldRelease) */

/* Returns 0 if he cannot be seized now. */
// XBOX 0x00087be0 PC 0x00484260
int EnemyGhostCommonPlayerBattleHitHoldSetHeart(float time, float damage)
{
    return PlayerBattleHitHoldSet(ENEMY_PLAYER_TYPE_PLAYER, HOLD_AT_HEART, time, damage);
}

/* Moves him so that his heart is at pos; its height changes by 30 cm at most, and pos counts as at least 1.25 m above the floor. Returns 0 if he is
   free: the time is over, or something is in the way. */
// XBOX 0x00087c00 PC 0x00484280
int EnemyGhostCommonPlayerBattleHitSetHeartPos(float *pos)
{
    sgVec4 tpos;
    sgVec4 hpos;
    float d;

    PlayerBattleGetHitPos(hpos, ENEMY_PLAYER_TYPE_PLAYER, HOLD_AT_HEART);
    EnemyClRaiseTargetHeight(tpos, pos, METER(1.25f));
    tpos[0] = pos[0];
    tpos[2] = pos[2];
    d = tpos[1] - hpos[1];
    tpos[1] = hpos[1] + sgMathClampF(d, -60.0f, 60.0f);
    return PlayerBattleHitSetPos(ENEMY_PLAYER_TYPE_PLAYER, HOLD_AT_HEART, tpos) != 0;
}

// XBOX 0x00087cc0 PC 0x00484320
void EnemyGhostCommonPlayerBattleHitGetHeartPos(float *pos)
{
    PlayerBattleGetHitPos(pos, ENEMY_PLAYER_TYPE_PLAYER, HOLD_AT_HEART);
}

// XBOX 0x00087ce0 PC 0x00484340
void EnemyGhostCommonPlayerRelease(void)
{
    PlayerBattleHitHoldRelease(ENEMY_PLAYER_TYPE_PLAYER);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
