/* sh4/game/eileen/eileen.c: how Eileen thinks and acts, and what the rest of the game can ask of her.

   Eileen() is the function of her object. In every frame EileenFirst and EileenAnalize look at the world, and EileenThink writes the action she
   should take into next_action. If the action that runs can be interrupted (action_mask is 0), StepChange goes over to the new one. Then the
   action's own function runs (EilWait and the ones after it), a small state machine that counts in sfObj.step_s. At the end she is moved,
   animated and heard, and UpdatePlayerInfo tells the enemies about her.

   What she wants, the later overruling the earlier: orders of the events (EileenThink_ToCommand); if there are none, Henry (EileenThink_ToHenry),
   then an enemy (EileenThink_ToEnemy); then what hits or pushes her, what stands in her way, that her life is used up, that Henry is dead.

   After the actions come her part in the last fight (EileenLast), then what the rest of the game may ask and order, and the two functions that
   decide where she is when the scene changes (EileenSceneStart, EileenSceneEnd). */
#include "eileen.h"
#include "sg_terender.h"
#include "en_kabe.h"
#include "sys_storage_mc.h"

/* what the "think" functions leave behind. Two statements: in an if without brackets only the first would belong to it */
#define NEXT_ACTION(eil, act, target) (eil)->next_action = (act); (eil)->next_action_target = (target)
#define FOLLOW_FAR 20000.0f                     /* for follow_to_target: do not slow down */
#define WITH_HENRY_DISTANCE METER(4.0f)         /* so near she counts as with him */

/* How ready she is to fight. attack_attitude comes from her weapon; what else changes it, and the full rules: AttackOnCheck */
#define ATTITUDE_NEVER          0               /* no weapon */
#define ATTITUDE_AFTER_HENRY_NEAR 1             /* handbag: only right after Henry, and only an enemy that is near */
#define ATTITUDE_AFTER_HENRY    2               /* rod: only after him */
#define ATTITUDE_READY          3               /* chain: also by herself, if the enemy is near */
#define ATTITUDE_ALWAYS         4               /* club and gun */

/* the steps of EileenThink_HurdleAvoid (EileenWork.hurdle_avoid), and what begins them (hurdle_avoid_enter) */
#define EIL_AVOID_NONE          0
#define EIL_AVOID_SIDESTEP      1               /* she steps aside */
#define EIL_AVOID_FIND_POINT    2               /* looks for the nearest point of the map's paths ... */
#define EIL_AVOID_TURN          3               /* ... turns to it ... */
#define EIL_AVOID_GO_START      4               /* ... and goes there: the first frame */
#define EIL_AVOID_GO            5               /* and all others */
#define EIL_AVOID_ENTER_NONE    0
#define EIL_AVOID_ENTER_SIDESTEP 1              /* she is stuck, or there is no path to Henry */
#define EIL_AVOID_ENTER_POINT   2               /* and stepping aside has not helped three times */

/* The steps inside an action (sfObj.step_s), named after the action. Each begins with EIL_STEP_BEGIN (StepChange) and goes on to the next number
   with step_s++, so the order counts. ..._END: over, back to waiting (ActionEndByWait); GUN_END and FIT_END first wait for the end of an animation */
#define WAIT_STAND              1               /* EilWait */
#define FOLLOW_ANIME            1               /* EilFollow: takes the walk or the limp; here again when that changes on the way */
#define FOLLOW_GO               2
#define RUN_STOP_SLOW_DOWN      1               /* EilRunStop */
#define RUN_STOP_END            2
#define TURN_GO                 1               /* EilTurn */
#define TURN_END                2
#define TARGETING_GO            1               /* EilTargetingMove */
#define SLIDE_GO                1               /* EilSlideMove */
#define DAMAGE_REEL             1               /* EilDamage */
#define DAMAGE_END              2
#define PUSHED_FRONT_START      1               /* EilPushed: Henry walks into her from the front; she goes backwards */
#define PUSHED_FRONT            2
#define PUSHED_FRONT_HARD_START 3               /* he runs into her */
#define PUSHED_FRONT_HARD       4
#define PUSHED_BEHIND_START     5               /* the same from behind; she goes forwards */
#define PUSHED_BEHIND           6
#define PUSHED_BEHIND_HARD_START 7
#define PUSHED_BEHIND_HARD      8
#define STAND_BY_PLAY           1               /* EilStandBy */
#define STAND_BY_END            2
#define BREATH_PANT             1               /* EilBreath */
#define BREATH_END              2
#define EQUIP_CHANGE            1               /* EilEquip: waits for the frame in which the weapon changes */
#define EQUIP_FINISH            2               /* the rest of the animation */
#define EQUIP_END               3
#define ATTACK_SWING            1               /* EilAttack, EilMiddleAttack, EilLowerAttack: until the weapon can hit */
#define ATTACK_HIT              2               /* until it cannot any more */
#define ATTACK_RECOVER          3               /* until the animation ends; from some frame on she can be interrupted */
#define ATTACK_END              4
#define SPECIAL_SWING_1         1               /* EilAttackSpecial: the same for three strikes */
#define SPECIAL_HIT_1           2
#define SPECIAL_SWING_2         3
#define SPECIAL_HIT_2           4
#define SPECIAL_SWING_3         5
#define SPECIAL_HIT_3           6
#define SPECIAL_RECOVER         7
#define SPECIAL_END             8
#define FINISH_SWING_1          1               /* EilAttackFinish: for two */
#define FINISH_HIT_1            2
#define FINISH_SWING_2          3
#define FINISH_HIT_2            4               /* and until the animation ends */
#define FINISH_END              5
#define GUN_RAISE               1               /* EilGunAttack: until the gun is up, then: how many bursts? */
#define GUN_BURST               2               /* begins a burst */
#define GUN_FIRE                3               /* one shot */
#define GUN_NEXT                4               /* waits for the next shot or burst */
#define GUN_LOWER               5
#define GUN_END                 6               /* until it is down */
#define TALK_PAUSE              1               /* EilTalk: up to two seconds */
#define TALK_MOTION             2               /* the animation plays */
#define TALK_STAND              3               /* until the order ends */
#define TALK_END                4
#define FIT_START               1               /* EilInsane: the animation in which the fit begins; of the third kind the only one */
#define FIT_RUN                 2               /* until the order ends */
#define FIT_END                 3               /* the last animation */
#define DOWN_FALL               1               /* EilDown */
#define DOWN_LIE_START          2               /* with down_at_first she comes here without falling */
#define DOWN_LIE                3               /* until enough of her life is back */
#define DOWN_GET_UP             4
#define FOLLOW_LAST_ANIME       1               /* EilFollow_LAST */
#define FOLLOW_LAST_WALK        2
#define FOLLOW_LAST_REST        3

/* EileenWork.breath_type */
#define BREATH_TYPE_SLOW        0               /* the animation plays at half speed */
#define BREATH_TYPE_NORMAL      1
#define BREATH_TYPE_HARD        2               /* she pants hard */

static sfObj *eileen_obj = 0;

void Eileen(sfObj *obj);
static void ActionEndByWait(sfObj *obj);

static _PLAYER_WORK *EileenPlayerWork(void)
{
    return &playerw[1];
}

static void EilPlayerWorkSyncFirst(EileenWork *eil)
{
    _PLAYER_WORK *pl_work = EileenPlayerWork();

    eil->local_pos = pl_work->v_pos;
    eil->cld_object = &pl_work->cld_obj;
    eil->chara = &pl_work->chara;
    eil->life = &pl_work->life;
    eil->life_max = &pl_work->life_max;
}

/* Writes player_ext_info[1]: what the enemies, and Eileen herself in the next frame, ask about her. DEAD also means that she lies on the floor. */
// XBOX 0x0004c050 PC 0x00445a00
static void UpdatePlayerInfo(EileenWork *eil)
{
    PlayerExtInfo *info = &player_ext_info[1];
    PlayerExtStatus stat;
    sfCharacter *chara;

    sgVectorCopy(info->pos, eil->local_pos);
    chara = eil->chara;                         /* MATCH: a local for it; with eil->chara in the call 100 bytes differ. The prototype's
                                                   list of locals has only info and stat */
    sgVectorCopy(info->rot, sfCharacterRot(chara));
    sgVectorCopy(info->target_pos, eil->face_target);
    info->target_obj = eil->battle_target;
    info->move_speed = eil->speed;
    switch (eil->action) {
    case EIL_ACTION_WAIT: stat = PLAYER_STAT_ABSENT; break;
    case EIL_ACTION_FOLLOW: stat = PLAYER_STAT_MOVE; break;
    case EIL_ACTION_TARGETING_MOVE: stat = PLAYER_STAT_LOCK; break;
    case EIL_ACTION_SLIDE_MOVE: stat = PLAYER_STAT_MOVE; break;
    case EIL_ACTION_TURN: stat = PLAYER_STAT_ABSENT; break;
    case EIL_ACTION_RUN_STOP: stat = PLAYER_STAT_ABSENT; break;
    case EIL_ACTION_DAMAGE: stat = PLAYER_STAT_DAMAGE; break;
    case EIL_ACTION_DOWN: stat = PLAYER_STAT_DEAD; break;
    case EIL_ACTION_PUSHED: stat = PLAYER_STAT_MOVE; break;
    case EIL_ACTION_BREATH: stat = PLAYER_STAT_ABSENT; break;
    case EIL_ACTION_STAND_BY: stat = PLAYER_STAT_ABSENT; break;
    case EIL_ACTION_ATTACK:
    case EIL_ACTION_MIDDLE_ATTACK:
    case EIL_ACTION_LOWER_ATTACK:
    case EIL_ACTION_ATTACK_SPECIAL:
    case EIL_ACTION_ATTACK_FINISH:
    case EIL_ACTION_GUN_ATTACK: stat = PLAYER_STAT_ATTACK; break;
    case EIL_ACTION_HENRY_DEAD: stat = PLAYER_STAT_DEAD; break;
    case EIL_ACTION_TALK: stat = PLAYER_STAT_ABSENT; break;
    case EIL_ACTION_INSANE: stat = PLAYER_STAT_ABSENT; break;
    default: stat = PLAYER_STAT_ABSENT; break;
    }
    info->status = stat;
    if (*eil->life_max > 0.0f) info->hp_rate = 100.0f * (*eil->life / *eil->life_max);
    else info->hp_rate = 0.0f;
}

/* Returns 1 if Henry is at a door that leads to another scene. A locked door counts too: LockDoorCheckThrough always returns 1. */
// XBOX 0x0004c160 PC 0x00445b60
static int CheckHurryToHenry(void)
{
    int *door;
    int door_no = gamew.player_touch_door_no;
    int next_scene, scene;

    if (door_no == 0) {
        return 0;
    } else {
        door = GameSceneLinkGetDoor(gamew.scene, door_no);
        if (!door) return 0;
        scene = gamew.scene;
        next_scene = GameSceneLinkDoorNextSceneNo(door);
        if (next_scene == 0) return 0;
        if (next_scene == scene) return 0;
        return LockDoorCheckThrough(door_no) > 0;
    }
}

// XBOX 0x0004c1c0 PC 0x00445bc0
void EileenGameInit(void)
{
    eileen_obj = 0;
}

/* Makes her: model, collision and weapon, with what EileenSaveData kept. If she comes with Henry she stands behind him
   (EilMoveInit). */
// XBOX 0x0004c1d0 PC 0x00445bd0
static void EileenInit(EileenWork *eil)
{
    sfCharacter *chara;
    int model_type = EIL_MODEL_OWN_DRESS, with_henry = 0;

    if (McGetEileenDress()) model_type = EIL_MODEL_OTHER_DRESS;
    EilPlayerWorkSyncFirst(eil);
    EilDataInit();
    chara = eil->chara;
    sfCharacterConstruct(chara, EilDataModel(model_type), EilDataTexture(model_type));
    sfCharacterSetShadowModel(chara, EilDataShadowModel(model_type));
    EileenSaveDataToWork(eil);
    eil->stage_no = gamew.stage;
    if (gamew.eileen_status == EILEEN_STATUS_WITH_HENRY) {
        eil->scene_no = gamew.scene;
        with_henry = 1;
    }
    EilMoveInit(eil, with_henry);
    EilAnimeInit(eil, EilDataAnime(EIL_ANIME_WAIT), EIL_SKELETON_EILEEN);
    EilPathSearchInit(eil);
    EileenBattleInit(eil);
    EileenEventInit(eil);
    EileenWeaponInit();

    /* her model has two parts that change with it */
    if (eil->weapon_type == EIL_ARMS_NONE) {
        sgTEModelSetPartUnHide(&chara->model_work, EIL_PART_NO_WEAPON);
        sgTEModelSetPartHide(&chara->model_work, EIL_PART_WEAPON);
    } else {
        sgTEModelSetPartHide(&chara->model_work, EIL_PART_NO_WEAPON);
        sgTEModelSetPartUnHide(&chara->model_work, EIL_PART_WEAPON);
        EileenWeaponCreate(eil, eil->weapon_type);
    }

    sfCldObjectConstruct(eil->cld_object);
    sfCharacterCldObjectCreate(chara, eil->cld_object);
    sfCldObjectUpdate(eil->cld_object);
    sfCldEntryObject(eil->cld_object);
    if (McGetEileenDress()) EileenBustMoveSet(eil->chara, EILEEN_BUST_EOL);
}

/* Before she is drawn, also in the demos: not at all if the camera is inside her; with the marks of the curse on her skin, if there are any. The
   marks are painted by EilMakeCursedTexture (eil_sub.c); it returns 0, and mparams go to a function that is empty. */
// XBOX 0x00050610 PC 0x0044a3c0
void EilDrawPre(sfObj *obj)
{
    sfObj *eil_obj = EileenObj();
    EileenWork *eil = 0;
    sfCharacter *chara = GameObjCharacter(obj);

    struct { u64 tex0, tex1, clamp, alpha; } mparams;
    u64 tex0;
    u32 mapbit;
    float ratio;
    int a, eil_side, henry_side;

    if (eil_obj) eil = EIL_WORK(eil_obj);
    if (eil) ratio = eil->curse_value_current;
    else ratio = EileenSaveDataGet()->cursed_ratio;
    if (eil && eil->chara == chara && eil->camera_overlap) {
        sfCharacterSetDrawOff(chara, 1);
        return;
    }

    /* the toilets of the subway: while Henry is on one side of the scene and she on the other, she gets no light. Why is not known */
    if (eil) {
        if (eil->stage_no == GAME_STAGE_SUBWAY && eil->scene_no == SCENE_SB03_TOILETS) {
            eil_side = 0;
            henry_side = 0;
            if (eil->local_pos[2] > 150.0f) eil_side = 1;
            if (eil->pl_pos[2] > 150.0f) henry_side = 1;
            if (eil_side != henry_side) sfCharacterSetLightingOff(chara, 1);
        }
    }

    sfCharacterSetDrawOff(chara, 0);
    if (ratio != 0.0f) {
        /* the textures of her model that get the marks, one bit each; the other dress has others */
        if (!McGetEileenDress()) mapbit = 0x403f;
        else mapbit = 0x63f;
        sgTERenderStateSetMultiMap(mapbit);
        a = ftoi(120.0f * ratio);
        tex0 = EilMakeCursedTexture(ratio);
        mparams.tex0 = tex0;
        mparams.tex1 = 0x60;
        mparams.clamp = 0x1f0001ff;
        mparams.alpha = (u64)a << 32 | 0x62;
        sgTERenderStateSetMultiMapParams(&mparams);
    }
}

// XBOX 0x0004c330 PC 0x00445d40
void EilDrawPost(sfObj *obj)
{
    sgTERenderStateSetMultiMap(0);
    sgTexManageReset();
}

/* The first thing in every frame: keeps the values of the last frame, and clears what has to be set again. */
// XBOX 0x0004c340 PC 0x00445d50
static void EileenFirst(EileenWork *eil)
{
    sfCharacter *chara = eil->chara;
    sgVec4 offset;

    sgVectorCopy(eil->last_pos, sfCharacterTrans(chara));
    sgVectorCopy(eil->last_move_dir, eil->move_dir);
    eil->last_speed = eil->speed;
    sgVectorCopy(eil->ball_last, eil->ball.center);
    sgVectorCopy(eil->local_pos, sfCharacterTrans(chara));
    GameGetSceneOffset(offset, gamew.stage, gamew.scene);
    sgVector3Add(eil->global_pos, eil->local_pos, offset);

    eil->tired_param -= 10;
    eil->tired_param = sgMathClampI(eil->tired_param, 0, 10240);
    eil->next_action = EIL_ACTION_NONE;
    eil->attacking_on = 0;
    eil->speed = 0.0f;
    eil->eileen_play_time++;
}

static int EilAttackAttitude(EileenWork *eil)
{
    int attitude;

    switch (eil->weapon_type) {
    case EIL_ARMS_HANDBAG: attitude = ATTITUDE_AFTER_HENRY_NEAR; break;
    case EIL_ARMS_ROD: attitude = ATTITUDE_AFTER_HENRY; break;
    case EIL_ARMS_CHAIN: attitude = ATTITUDE_READY; break;
    case EIL_ARMS_GUN:
    case EIL_ARMS_CLUB: attitude = ATTITUDE_ALWAYS; break;
    default: attitude = ATTITUDE_NEVER; break;
    }
    return attitude;
}

/* Where is Henry, what does he do, and how is she? */
// XBOX 0x00050780 PC 0x0044a520
static void EileenAnalize(EileenWork *eil)
{
    sgVec4 eil_pos, eil_rot, to_pl;
    float r;
    int stat;

    sgVectorCopy(eil->pl_pos, player_ext_info[0].pos);
    sgVectorCopy(eil->pl_rot, player_ext_info[0].rot);
    EilGetPos(eil, eil_pos);
    EilGetRot(eil, eil_rot);
    sgVector3Sub(to_pl, eil->pl_pos, eil->local_pos);
    r = sgVector3NormalizeLen(eil->pl_dir, to_pl);
    eil->distance_to_henry_last = eil->distance_to_henry;
    eil->distance_to_henry = r;
    if (r < WITH_HENRY_DISTANCE) eil->with_henry_eileen_play_time++;
    eil->to_henry_angle_y = AngleZXFromVertices(eil->body_dir, eil->pl_dir);

    stat = player_ext_info[0].status;
    if (stat == PLAYER_STAT_READY || stat == PLAYER_STAT_LOCK || stat == PLAYER_STAT_ATTACK) eil->henry_is_attacking = 1;
    else eil->henry_is_attacking = 0;
    if (CheckHurryToHenry()) eil->henry_door_touch_timer = 60;
    if (eil->henry_door_touch_timer > 0) {
        eil->henry_door_touch_timer--;
        eil->hurry_to_henry = 1;
    } else {
        eil->hurry_to_henry = 0;
    }

    if (!eil->limping) {
        if (EilStatusDamagedLevel(eil) >= EIL_DAMAGED_SERIOUS) eil->limping = 1;
    } else {
        if (EilStatusDamagedLevel(eil) <= EIL_DAMAGED_MIDDLE) eil->limping = 0;
    }
    eil->attack_attitude = EilAttackAttitude(eil);
}

static void EilCommand(EileenWork *eil, int command)
{
    eil->command_status[command] = EIL_COMMAND_STATUS_ON;
}

static void EilCommandQuit(EileenWork *eil, int command)
{
    eil->command_status[command] = EIL_COMMAND_STATUS_END;
}

static int EilCommandStatus(EileenWork *eil, int command)
{
    if (!eil) return EIL_COMMAND_STATUS_NONE;
    return eil->command_status[command];
}

/* Where she looks in this frame. An order (EileenCommandTurnFace) goes before all others, but only until EilFaceMovement has run: EilWait and
   EilFollow say in every frame where she looks, most others only when they begin. */
// XBOX 0x0004c420 PC 0x00445eb0
static void FaceToNone(EileenWork *eil)
{
    if (eil->face_move_step != EIL_FACE_COMMAND) eil->face_move_step = EIL_FACE_NONE;
}

static void FaceToCommand(EileenWork *eil)
{
    if (eil->face_move_step != EIL_FACE_COMMAND) eil->face_move_step = EIL_FACE_COMMAND;
}

static void FaceToHenry(EileenWork *eil)
{
    if (eil->face_move_step != EIL_FACE_COMMAND) eil->face_move_step = EIL_FACE_HENRY;
}

// XBOX 0x0004c440 PC 0x00445ed0
static void FaceToEnemy(EileenWork *eil)
{
    if (eil->face_move_step != EIL_FACE_COMMAND) eil->face_move_step = EIL_FACE_ENEMY;
}

static void FaceToHit(EileenWork *eil)
{
    if (eil->face_move_step != EIL_FACE_COMMAND) eil->face_move_step = EIL_FACE_HIT;
}

/* Gives the target to EilTurnFace (eil_anime.c), which turns her head. Henry is followed; an enemy, or what hit her, is looked at where it was at
   that moment, unless the action says so again. */
// XBOX 0x0004c460 PC 0x00445ef0
static void EilFaceMovement(EileenWork *eil)
{
    sgVec4 v;

    switch (eil->face_move_step) {
    case EIL_FACE_NONE:
        EilAnimeSetTurnFace(eil, 0);
        break;
    case EIL_FACE_HENRY:
        EilGetHenryFace(eil, v);
        EilAnimeSetTurnFace(eil, 1);
        EilAnimeSetTurnFaceTarget(eil, v);
        break;
    case EIL_FACE_ENEMY:
        EilAnimeSetTurnFace(eil, 1);
        EilAnimeSetTurnFaceTarget(eil, eil->battle_target_center);
        eil->face_move_step = EIL_FACE_KEEP;
        break;
    case EIL_FACE_HIT:
        EilAnimeSetTurnFace(eil, 1);
        EilAnimeSetTurnFaceTarget(eil, eil->hit_origin);
        eil->face_move_step = EIL_FACE_KEEP;
        break;
    case EIL_FACE_COMMAND:                      /* EileenThink_ToCommand has set the target already */
        eil->face_move_step = EIL_FACE_KEEP;
        break;
    }
}

/* She was left in another scene and comes after Henry. She goes along the paths of the stage to where he was when this scene began; as soon as she
   reaches a point that belongs to this scene she is in it and thinks as usual. If there is no way she waits. */
// XBOX 0x00050930 PC 0x0044a710
static void EileenThink_OutofScene(EileenWork *eil)
{
    sgVec4 gl_pos, dest, v;
    int result;

    if (!eil->out_of_scene) return;
    if (eil->global_path_search_failed) {
        NEXT_ACTION(eil, EIL_ACTION_WAIT, EIL_TARGET_NONE);
        return;
    }
    result = EilPathSearchGlobal(eil, eil->global_target, dest);
    if (result < 0) {
        NEXT_ACTION(eil, EIL_ACTION_WAIT, EIL_TARGET_NONE);
        eil->global_path_search_failed = 1;
        return;
    }
    EilGetGlobalPos(eil, gl_pos);
    sgVector3Sub(v, dest, gl_pos);
    sgVector3Normalize(v, v);
    sgVectorCopy(eil->target_dir, v);
    eil->follow_to_target = FOLLOW_FAR;
    NEXT_ACTION(eil, EIL_ACTION_FOLLOW, EIL_TARGET_NONE);
    if (result != 0) {                          /* she is there */
        eil->out_of_scene = 0;
        eil->scene_no = gamew.scene;
    }
}

/* She follows Henry if he is more than 2.5 m away, and stops within 1 m of him (EilFollow). If a wall stands between them she goes along the paths of
   the map, at any distance. If he, or the next point of the path, is behind her she turns first. */
// XBOX 0x0004c520 PC 0x00445fc0
static void EileenThink_ToHenry(EileenWork *eil)
{
    sgVec4 move_dir, move_target;
    float angle;
    int ret;

    sgVectorCopy(move_target, eil->pl_pos);
    sgVectorCopy(move_dir, eil->pl_dir);
    angle = eil->to_henry_angle_y;

    if (EilCheckHurdle(eil, eil->pl_pos)) {
        if (!eil->path_search_status) eil->path_search_status = EIL_PATH_SEARCH;
    } else {
        eil->path_search_status = EIL_PATH_NONE;
    }
    if (eil->path_search_status) {
        ret = EilPathSearch(eil, eil->pl_pos, move_target);
        if (ret < 0) {                          /* no path: she waits, and EileenThink_HurdleAvoid makes her step aside */
            NEXT_ACTION(eil, EIL_ACTION_WAIT, EIL_TARGET_NONE);
            eil->hurdle_avoid_enter = EIL_AVOID_ENTER_SIDESTEP;
            return;
        }
        if (ret == 0) {
            sgVector3Sub(move_dir, move_target, eil->local_pos);
            sgVector3Normalize(move_dir, move_dir);
            angle = AngleZXFromVertices(eil->body_dir, move_dir);
        }
    }

    sgVectorCopy(eil->target_dir, move_dir);
    if (eil->distance_to_henry > METER(2.5f)) {
        NEXT_ACTION(eil, EIL_ACTION_FOLLOW, EIL_TARGET_HENRY);
        eil->follow_to_target = 0.0f;
    }
    if (eil->path_search_status) {
        NEXT_ACTION(eil, EIL_ACTION_FOLLOW, EIL_TARGET_NONE);
        eil->follow_to_target = FOLLOW_FAR;
    } else {
        eil->next_action_target = EIL_TARGET_HENRY;
    }
    /* EilTurn then aims at Henry, even if it is a point of the path that is behind her */
    if (sgMathAbsF(angle) > RAD(90.0f)) {
        NEXT_ACTION(eil, EIL_ACTION_TURN, EIL_TARGET_HENRY);
    }
}

/* Does she fight the enemy she has in view? Returns 1 if she attacks it, 0 if she keeps away from it (EilEscapeThink).

   Her weapon says how ready she is (EilAttackAttitude). An enemy that holds somebody makes her as ready as can be, whatever the weapon; then the
   curse takes 1 or 2 away. In the spiral only the true one of the Wall Men on their poles counts. "After Henry" means while henry_attack_check_timer
   runs: EileenThink_ToEnemy sets it whenever he has his weapon raised. */
// XBOX 0x0004c680 PC 0x00446180
static int AttackOnCheck(EileenWork *eil)
{
    int attitude;

    if (eil->weapon_type == EIL_ARMS_NONE) return 0;
    attitude = eil->attack_attitude;
    if (eil->battle_target_is_seizing) attitude = ATTITUDE_ALWAYS;
    if (EilStatusCursedLevel(eil) == EIL_CURSED_MIDDLE) attitude -= 1;
    if (EilStatusCursedLevel(eil) == EIL_CURSED_SERIOUS) attitude -= 2;
    if (attitude < ATTITUDE_NEVER) attitude = ATTITUDE_NEVER;
    if (eil->stage_no == GAME_STAGE_SPIRAL) {
        if (!EnemyKabeBossIsTrue(eil->battle_target)) return 0;
    }

    switch (attitude) {
    case ATTITUDE_NEVER:
        return 0;
    case ATTITUDE_AFTER_HENRY_NEAR:                 /* after Henry, an enemy within 2.5 m, and at least half of her life left */
        if (!eil->henry_attack_check_timer) return 0;
        if (eil->to_battle_target > METER(2.5f)) return 0;
        if (EilStatusDamagedLevel(eil) >= EIL_DAMAGED_MIDDLE) return 0;
        break;
    case ATTITUDE_AFTER_HENRY:                  /* the same at any distance */
        if (!eil->henry_attack_check_timer) return 0;
        if (EilStatusDamagedLevel(eil) >= EIL_DAMAGED_MIDDLE) return 0;
        break;
    case ATTITUDE_READY:                        /* by herself within 3 m, farther away after Henry; at least a quarter of her life */
        if (eil->to_battle_target > METER(3.0f)) {
            if (!eil->henry_attack_check_timer) return 0;
        }
        if (EilStatusDamagedLevel(eil) >= EIL_DAMAGED_SERIOUS) return 0;
        break;
    case ATTITUDE_ALWAYS:                       /* only this: at least a quarter of her life */
        if (EilStatusDamagedLevel(eil) >= EIL_DAMAGED_SERIOUS) return 0;
        break;
    }
    return 1;
}

/* She does not fight, but keeps her distance. The nearer the enemy is on the floor, the more she does about it:
     over 4.5 m     she stands and looks at it
     over 3.5 m     the same, but a step back that has begun goes on
     over 2.5 m     she steps back, her eyes on it; if there is room on one side only, she steps to that side. If she walks already she goes on
                    walking, to Henry
     nearer         she runs away
   If the enemy, or in the last case her way, is behind her, she first turns to it. */
// XBOX 0x0004c790 PC 0x00446290
static void EilEscapeThink(EileenWork *eil)
{
    sgVec4 target_pos, v;
    float r, angle;
    int back;

    /* she is about to go to Henry anyway, and that leads away from the enemy: fine */
    if (eil->next_action == EIL_ACTION_FOLLOW || eil->next_action == EIL_ACTION_TURN) {
        if (sgVector3Dot(eil->battle_target_direction, eil->target_dir) <= 0.0f) return;
    }

    if (eil->to_battle_target > METER(4.5f)) {
        NEXT_ACTION(eil, EIL_ACTION_WAIT, EIL_TARGET_ENEMY);
        angle = sgMathAbsF(eil->battle_target_angle_y);
        if (angle > RAD(90.0f)) {
            sgVectorCopy(eil->target_dir, eil->battle_target_direction);
            NEXT_ACTION(eil, EIL_ACTION_TURN, EIL_TARGET_ENEMY);
        }
        return;
    }

    if (eil->to_battle_target > METER(3.5f)) {
        if (eil->action != EIL_ACTION_TARGETING_MOVE) {
            NEXT_ACTION(eil, EIL_ACTION_WAIT, EIL_TARGET_ENEMY);
        }
        angle = sgMathAbsF(eil->battle_target_angle_y);
        if (angle > RAD(90.0f)) {
            sgVectorCopy(eil->target_dir, eil->battle_target_direction);
            NEXT_ACTION(eil, EIL_ACTION_TURN, EIL_TARGET_ENEMY);
        }
        return;
    }

    if (eil->to_battle_target > METER(2.5f)) {
        if (eil->action != EIL_ACTION_FOLLOW) {
            back = EilCheckBackSide(eil);       /* on which sides is there room behind her? */
            if (back == EIL_SIDE_NONE) {
                eil->next_action = EIL_ACTION_WAIT;
                eil->next_action_target = EIL_TARGET_ENEMY;
            } else if (back == EIL_SIDE_BOTH) {
                sgVectorCopy(eil->target_dir, eil->battle_target_direction);
                sgVector3Scale(eil->move_dir, eil->target_dir, -1.0f);
                eil->next_action = EIL_ACTION_TARGETING_MOVE;
                eil->next_action_target = EIL_TARGET_ENEMY;
            } else {
                eil->action_mask = 0;
                NEXT_ACTION(eil, EIL_ACTION_SLIDE_MOVE, EIL_TARGET_NONE);
                eil->slide_side_in = back;
            }
        }
        angle = sgMathAbsF(eil->battle_target_angle_y);
        if (angle > RAD(90.0f)) {
            sgVectorCopy(eil->target_dir, eil->battle_target_direction);
            NEXT_ACTION(eil, EIL_ACTION_TURN, EIL_TARGET_ENEMY);
        }
        return;
    }

    /* She runs to a point of the map's paths that is 3 m or more from the enemy and lies as far away from its direction as can be. Without such a
       point, to a place 2 m before it on her side. (That place is about 1 m above the floor, so r is hardly ever below 0.5 m.) */
    if (!EilPathEscapePoint(eil, eil->battle_target_position, target_pos)) {
        sgVector3Scale(v, eil->battle_target_direction, -METER(2.0f));
        sgVector3Add(target_pos, eil->battle_target_position, v);
    }
    sgVector3Sub(v, target_pos, eil->local_pos);
    r = sgVector3Length(v);
    if (r < METER(0.5f)) {
        NEXT_ACTION(eil, EIL_ACTION_WAIT, EIL_TARGET_ENEMY);
        angle = sgMathAbsF(eil->battle_target_angle_y);
        if (angle > RAD(90.0f)) {
            sgVectorCopy(eil->target_dir, eil->battle_target_direction);
            NEXT_ACTION(eil, EIL_ACTION_TURN, EIL_TARGET_ENEMY);
        }
        return;
    }
    sgVector3Normalize(eil->target_dir, v);
    NEXT_ACTION(eil, EIL_ACTION_FOLLOW, EIL_TARGET_ENEMY);
    eil->follow_to_target = FOLLOW_FAR;
    if (EilBattleNearFrontCheck(eil, EIL_CHECK_HENRY, EIL_BOX_SMALL, EIL_BOX_SMALL)) {          /* Henry stands in the way */
        NEXT_ACTION(eil, EIL_ACTION_SLIDE_MOVE, EIL_TARGET_ENEMY);
        eil->slide_side_in = EIL_SIDE_ROOMIER;
    }
    angle = AngleZXFromVertices(eil->body_dir, eil->target_dir);
    if (sgMathAbsF(angle) > RAD(90.0f)) {
        eil->next_action = EIL_ACTION_TURN;
        eil->next_action_target = EIL_TARGET_ENEMY;
    }
}

/* She attacks: turns to the enemy, steps aside if Henry is in the way, goes to where her weapon reaches it, and strikes. The gun wants more exact
   aim (22.5 degrees instead of 45), no Henry within 10 m straight ahead, and a distance between its attack range (0.8 m) and 3.5 m. With the other
   weapons she has to stand within 20 cm of the range. */
// XBOX 0x0004caf0 PC 0x004465f0
static void EilAttackThink(EileenWork *eil)
{
    float to_enemy_l, at_range, r;
    int attack_kind;

    sgVectorCopy(eil->target_dir, eil->battle_target_direction);
    r = sgMathAbsF(eil->battle_target_angle_y);
    if (eil->weapon_type == EIL_ARMS_GUN) r *= 2.0f;
    if (r > RAD(45.0f)) {
        NEXT_ACTION(eil, EIL_ACTION_TURN, EIL_TARGET_ENEMY);
        return;
    }

    /* Henry stands before her: she steps to the side */
    if (eil->weapon_type == EIL_ARMS_GUN) {
        if (EilBattleStraightFrontCheck(eil, EIL_CHECK_HENRY, EIL_BOX_LARGE)) {
            NEXT_ACTION(eil, EIL_ACTION_SLIDE_MOVE, EIL_TARGET_ENEMY);
            eil->slide_side_in = EIL_SIDE_ROOMIER;
            return;
        }
    } else {
        if (EilBattleNearFrontCheck(eil, EIL_CHECK_HENRY, EIL_BOX_SMALL, EIL_BOX_SMALL)) {
            NEXT_ACTION(eil, EIL_ACTION_SLIDE_MOVE, EIL_TARGET_ENEMY);
            eil->slide_side_in = EIL_SIDE_ROOMIER;
            return;
        }
    }

    at_range = EilBattleAttackRange(eil);
    to_enemy_l = eil->to_battle_target;
    if (eil->weapon_type == EIL_ARMS_GUN) {
        if (to_enemy_l < at_range) {
            sgVector3Scale(eil->move_dir, eil->target_dir, -1.0f);
            NEXT_ACTION(eil, EIL_ACTION_TARGETING_MOVE, EIL_TARGET_ENEMY);
            return;
        }
        if (to_enemy_l > METER(3.5f)) {
            sgVector3Normalize(eil->target_dir, eil->battle_target_direction);
            eil->follow_to_target = to_enemy_l;
            NEXT_ACTION(eil, EIL_ACTION_FOLLOW, EIL_TARGET_ENEMY);
            return;
        }
        NEXT_ACTION(eil, EIL_ACTION_GUN_ATTACK, EIL_TARGET_ENEMY);
        return;
    }

    attack_kind = eil->attack_method_suggest;
    if (attack_kind == EIL_ATTACK_FINISH) {
        if (eil->target_is_large) at_range = METER(0.8f);
        else at_range = METER(0.5f);
    }
    if (sgMathAbsF(at_range - to_enemy_l) < METER(0.2f)) {
        switch (attack_kind) {
        case EIL_ATTACK_NORMAL:
            NEXT_ACTION(eil, EIL_ACTION_ATTACK, EIL_TARGET_ENEMY);
            break;
        case EIL_ATTACK_MIDDLE:
            NEXT_ACTION(eil, EIL_ACTION_MIDDLE_ATTACK, EIL_TARGET_ENEMY);
            break;
        case EIL_ATTACK_LOWER:
            NEXT_ACTION(eil, EIL_ACTION_LOWER_ATTACK, EIL_TARGET_ENEMY);
            break;
        case EIL_ATTACK_SPECIAL:
            NEXT_ACTION(eil, EIL_ACTION_ATTACK_SPECIAL, EIL_TARGET_ENEMY);
            break;
        case EIL_ATTACK_FINISH:
            NEXT_ACTION(eil, EIL_ACTION_ATTACK_FINISH, EIL_TARGET_ENEMY);
            break;
        }
        return;
    }

    /* not there yet: from far she walks, near it she takes small steps, forward or back */
    if (to_enemy_l > METER(1.8f)) {
        sgVector3Normalize(eil->target_dir, eil->battle_target_direction);
        eil->follow_to_target = to_enemy_l;
        NEXT_ACTION(eil, EIL_ACTION_FOLLOW, EIL_TARGET_ENEMY);
        return;
    }
    if (to_enemy_l > at_range) sgVectorCopy(eil->move_dir, eil->target_dir);
    else sgVector3Scale(eil->move_dir, eil->target_dir, -1.0f);
    NEXT_ACTION(eil, EIL_ACTION_TARGETING_MOVE, EIL_TARGET_ENEMY);
}

/* She attacks the enemy in view or keeps away from it, unless Henry is too far away or about to leave: then she follows him. */
// XBOX 0x0004cd60 PC 0x004468c0
static void EileenThink_ToEnemy(EileenWork *eil)
{
    int attack_on, ignore_enemy = 0;
    float r;

    /* for so long it counts that Henry has had his weapon raised (AttackOnCheck) */
    if (eil->henry_is_attacking) {
        if (eil->attack_attitude == ATTITUDE_AFTER_HENRY_NEAR) eil->henry_attack_check_timer = 30;
        else if (eil->attack_attitude == ATTITUDE_AFTER_HENRY) eil->henry_attack_check_timer = 90;
        else eil->henry_attack_check_timer = 150;
    }
    eil->henry_attack_check_timer--;
    if (eil->henry_attack_check_timer < 0) eil->henry_attack_check_timer = 0;

    if (!eil->battle_target) {
        if (eil->action == EIL_ACTION_TARGETING_MOVE || eil->action == EIL_ACTION_ATTACK_SPECIAL || eil->action == EIL_ACTION_GUN_ATTACK) {
            NEXT_ACTION(eil, EIL_ACTION_WAIT, EIL_TARGET_NONE);
        }
        return;
    }

    /* with Henry farther away than r she goes after him; not in scene 7 of the spiral, where the bosses in the wall are */
    if (eil->hurry_to_henry) ignore_enemy = 1;
    r = METER(5.5f);
    switch (eil->attack_attitude) {
    case ATTITUDE_NEVER: r = METER(4.0f); break;
    case ATTITUDE_AFTER_HENRY_NEAR: r = METER(4.5f); break;
    case ATTITUDE_AFTER_HENRY: r = METER(5.0f); break;
    case ATTITUDE_READY: r = METER(5.5f); break;
    case ATTITUDE_ALWAYS: r = METER(6.5f); break;
    }
    if (eil->distance_to_henry > r) ignore_enemy = 1;
    if (eil->stage_no == GAME_STAGE_SPIRAL && eil->scene_no == SCENE_ST07_WALL_MEN) ignore_enemy = 0;
    if (ignore_enemy) {
        if (eil->next_action == EIL_ACTION_FOLLOW) {
            if (EilBattleNearFrontCheck(eil, EIL_CHECK_ENEMY, EIL_BOX_SMALL, EIL_BOX_SMALL)) {
                NEXT_ACTION(eil, EIL_ACTION_SLIDE_MOVE, EIL_TARGET_ENEMY);
                eil->slide_side_in = EIL_SIDE_ROOMIER;
            }
        }
        return;
    }

    attack_on = AttackOnCheck(eil);
    if (!attack_on) EilEscapeThink(eil);
    else EilAttackThink(eil);
}

/* The orders (EileenCommand...) of the events and, for a weapon, of the item menu. If there are several the last in this list wins. */
// XBOX 0x0004ceb0 PC 0x00446a20
static void EileenThink_ToCommand(EileenWork *eil)
{
    int i, rt;
    sgVec4 v;
    float r;

    for (i = 0; i < EIL_COMMAND_MAX; i++) {
        if (eil->command_status[i] != EIL_COMMAND_STATUS_ON) continue;
        switch (i) {
        case EIL_COMMAND_EQUIP:
            if (eil->weapon_type == eil->weapon_to_equip) {
                eil->command_status[i] = EIL_COMMAND_STATUS_END;
                break;
            }
            NEXT_ACTION(eil, EIL_ACTION_EQUIP, EIL_TARGET_NONE);
            break;
        case EIL_COMMAND_INSANE:
            NEXT_ACTION(eil, EIL_ACTION_INSANE, EIL_TARGET_NONE);
            break;
        case EIL_COMMAND_GO:
            sgVector3Sub(v, eil->go_target, eil->local_pos);
            r = sgVector3Length(v);
            if (r < METER(0.8f)) {
                eil->command_status[i] = EIL_COMMAND_STATUS_END;
                break;
            }
            eil->follow_to_target = r;
            r = AngleZXFromVertices(eil->body_dir, v);
            r = sgMathAbsF(r);
            if (r > RAD(22.5f)) {
                eil->go_slide_flag = 0;
                sgVectorCopy(eil->target_dir, v);
                NEXT_ACTION(eil, EIL_ACTION_TURN, EIL_TARGET_NONE);
                break;
            }
            /* Henry stands in the way: she steps aside. Once she has begun she needs more room to go on (the wider box) */
            if (!eil->go_slide_flag) rt = EilBattleNearFrontCheck(eil, EIL_CHECK_HENRY, EIL_BOX_SMALL, EIL_BOX_SMALL);
            else rt = EilBattleNearFrontCheck(eil, EIL_CHECK_HENRY, EIL_BOX_LARGE, EIL_BOX_SMALL);
            if (rt) {
                eil->go_slide_flag = 1;
                NEXT_ACTION(eil, EIL_ACTION_SLIDE_MOVE, EIL_TARGET_NONE);
                eil->slide_side_in = EIL_SIDE_ROOMIER;
                break;
            }
            eil->go_slide_flag = 0;
            sgVector3Normalize(v, v);
            sgVectorCopy(eil->target_dir, v);
            NEXT_ACTION(eil, EIL_ACTION_FOLLOW, EIL_TARGET_NONE);
            break;
        case EIL_COMMAND_TURN:
            sgVector3Sub(v, eil->turn_target, eil->local_pos);
            r = AngleZXFromVertices(eil->body_dir, v);
            r = sgMathAbsF(r);
            if (r < RAD(22.5f)) {
                eil->command_status[i] = EIL_COMMAND_STATUS_END;
                break;
            }
            sgVector3Normalize(v, v);
            sgVectorCopy(eil->target_dir, v);
            NEXT_ACTION(eil, EIL_ACTION_TURN, EIL_TARGET_NONE);
            break;
        case EIL_COMMAND_TALK:
            NEXT_ACTION(eil, EIL_ACTION_TALK, EIL_TARGET_NONE);
            break;
        case EIL_COMMAND_TURN_FACE:
            FaceToCommand(eil);
            EilAnimeSetTurnFace(eil, 1);
            EilAnimeSetTurnFaceTarget(eil, eil->watch_target);
            eil->command_status[i] = EIL_COMMAND_STATUS_END;
            break;
        }
    }
}

/* What hits or pushes her. Only an enemy's attack interrupts everything; the others are lost while the action cannot be interrupted. How much life it
   costs is not decided here but in EilBattleHitProcess (eil_battle.c). */
// XBOX 0x0004d130 PC 0x00446cb0
static void EileenThink_Collision(EileenWork *eil)
{
    if (eil->hit_status == EIL_HIT_NONE) return;
    if (eil->invincible) return;
    switch (eil->hit_status) {
    case EIL_HIT_NONE:                          /* never reached, see above */
        break;
    case EIL_HIT_ENEMY_ATTACK:
        eil->action_mask = 0;
        NEXT_ACTION(eil, EIL_ACTION_DAMAGE, EIL_TARGET_HIT);
        break;
    case EIL_HIT_ENEMY_BODY:
        NEXT_ACTION(eil, EIL_ACTION_DAMAGE, EIL_TARGET_HIT);
        break;
    case EIL_HIT_HENRY_ATTACK:
        NEXT_ACTION(eil, EIL_ACTION_DAMAGE, EIL_TARGET_HENRY);
        break;
    case EIL_HIT_HENRY_BODY:
        if (gamew.stage == GAME_STAGE_HOSPITAL) {
            if (gamew.scene == SCENE_HS12_FLESH_FLOOR) break;           /* he cannot push her there */
        }
        NEXT_ACTION(eil, EIL_ACTION_PUSHED, EIL_TARGET_HENRY);
        break;
    }
}

/* Something stands in her way. She steps aside, for a little less than a second. If that has not helped three times, she goes to the nearest point of
   the map's paths and begins again from there. The first frame in which nothing stops her sets the count back: so it gets to
   three only without a path, or if the side steps are blocked too. */
// XBOX 0x0004d1b0 PC 0x00446d30
static void EileenThink_HurdleAvoid(EileenWork *eil)
{
    int res;
    sgVec4 v;
    float r;

    if (eil->hurdle_avoid_retry_timer) eil->hurdle_avoid_retry_timer--;         /* nobody asks for it */
    switch (eil->hurdle_avoid) {
    case EIL_AVOID_NONE:
        if (!eil->hurdle_status && !eil->hurdle_avoid_enter) {
            eil->hurdle_avoid_tried_check = 0;
            return;
        }

        /* Henry has pushed her against something: to the side with more room */
        if (eil->action == EIL_ACTION_PUSHED) {
            eil->action_mask = 0;
            NEXT_ACTION(eil, EIL_ACTION_SLIDE_MOVE, EIL_TARGET_HENRY);
            eil->slide_side_in = EIL_SIDE_ROOMIER;
            eil->hurdle_avoid_timer = 30;
            eil->hurdle_avoid = EIL_AVOID_SIDESTEP;
            break;
        }

        /* She walks and hardly moves, or there is no path (EileenThink_ToHenry has set hurdle_avoid_enter). */
        if (eil->action == EIL_ACTION_FOLLOW && eil->hurdle_status == EIL_HURDLE_STOPPED) eil->hurdle_avoid_enter = EIL_AVOID_ENTER_SIDESTEP;
        if (eil->hurdle_avoid_enter == EIL_AVOID_ENTER_SIDESTEP) {
            if (eil->hurdle_avoid_tried_check > 2) eil->hurdle_avoid_enter = EIL_AVOID_ENTER_POINT;
        }
        if (eil->hurdle_avoid_enter == EIL_AVOID_ENTER_SIDESTEP) {
            /* to the side where the way ahead is free; if that is both or none, to the one with more room */
            res = EilCheckFrontSide(eil);
            if (res >= EIL_SIDE_BOTH) res = EIL_SIDE_ROOMIER;
            eil->action_mask = 0;
            NEXT_ACTION(eil, EIL_ACTION_SLIDE_MOVE, EIL_TARGET_NONE);
            eil->slide_side_in = res;
            eil->hurdle_avoid = EIL_AVOID_SIDESTEP;
            eil->hurdle_avoid_timer = 25;
            break;
        }
        if (eil->hurdle_avoid_enter == EIL_AVOID_ENTER_POINT) {
            eil->hurdle_avoid = EIL_AVOID_FIND_POINT;
            break;
        }
        break;
    case EIL_AVOID_SIDESTEP:
        if (eil->action != EIL_ACTION_SLIDE_MOVE) {             /* over, or something else has come first */
            eil->hurdle_avoid = EIL_AVOID_NONE;
            break;
        }
        if (eil->hurdle_avoid_timer-- <= 0) {
            NEXT_ACTION(eil, EIL_ACTION_WAIT, EIL_TARGET_NONE);
            eil->hurdle_avoid_tried_check++;
        } else {
            NEXT_ACTION(eil, EIL_ACTION_SLIDE_MOVE, EIL_TARGET_HENRY);
            eil->slide_side_in = EIL_SIDE_ROOMIER;            /* without effect: she keeps to the side she has begun with */
        }
        eil->hurdle_avoid_retry_timer = 60;
        break;
    case EIL_AVOID_FIND_POINT:
        if (!EilPathNearestPoint(eil, v)) {
            NEXT_ACTION(eil, EIL_ACTION_WAIT, EIL_TARGET_NONE);
            eil->hurdle_avoid = EIL_AVOID_NONE;
            break;
        }
        sgVectorCopy(eil->first_global_target, v);
        eil->hurdle_avoid = EIL_AVOID_TURN;
        /* fall through */
    case EIL_AVOID_TURN:
        sgVector3Sub(v, eil->first_global_target, eil->local_pos);
        sgVector3Normalize(v, v);
        r = AngleZXFromVertices(eil->body_dir, v);
        r = sgMathAbsF(r);
        if (r < RAD(22.5f)) {
            eil->hurdle_avoid_timer = 60;
            eil->hurdle_avoid = EIL_AVOID_GO_START;
            break;
        }
        sgVectorCopy(eil->target_dir, v);
        NEXT_ACTION(eil, EIL_ACTION_TURN, EIL_TARGET_NONE);
        break;
    /* EIL_AVOID_GO stands before EIL_AVOID_GO_START because it goes on into it: only in the first frame she cannot be walking yet */
    case EIL_AVOID_GO:
        if (eil->action != EIL_ACTION_FOLLOW) {
            eil->hurdle_avoid = EIL_AVOID_NONE;
            break;
        }
        /* fall through */
    case EIL_AVOID_GO_START:
        if (eil->hurdle_avoid_timer-- <= 0) {
            NEXT_ACTION(eil, EIL_ACTION_WAIT, EIL_TARGET_NONE);
            break;
        }
        sgVector3Sub(v, eil->first_global_target, eil->local_pos);
        r = sgVector3Length(v);
        eil->follow_to_target = r;
        if (r > 60.0f) {                        /* 30 cm */
            sgVector3Normalize(eil->target_dir, v);
            NEXT_ACTION(eil, EIL_ACTION_FOLLOW, EIL_TARGET_NONE);
        } else {
            NEXT_ACTION(eil, EIL_ACTION_WAIT, EIL_TARGET_NONE);
        }
        eil->hurdle_avoid = EIL_AVOID_GO;
        break;
    }
    eil->hurdle_avoid_enter = EIL_AVOID_ENTER_NONE;
}

/* What does she want to do? The answer is left in next_action and next_action_target; later calls overrule earlier ones. While she lies on the floor
   (EilDown), and once she has begun to mourn Henry (EilHenryDead), she does not think at all: UpdatePlayerInfo has set PLAYER_STAT_DEAD. */
// XBOX 0x00050a10 PC 0x0044a820
static void EileenThink(EileenWork *eil)
{
    eil->next_action = EIL_ACTION_NONE;
    EileenThink_OutofScene(eil);
    if (eil->out_of_scene) return;
    if (player_ext_info[1].status == PLAYER_STAT_DEAD) return;

    if (!eil->action_mask) {
        EileenThink_ToCommand(eil);
        if (!eil->next_action) {
            EileenThink_ToHenry(eil);
            EileenThink_ToEnemy(eil);
        }
    }
    /* she has walked: she gets her breath back first (EilBreath goes on to WAIT at once if she is not tired) */
    if (eil->action == EIL_ACTION_FOLLOW && eil->next_action == EIL_ACTION_WAIT) {
        NEXT_ACTION(eil, EIL_ACTION_BREATH, EIL_TARGET_NONE);
    }
    EileenThink_Collision(eil);
    EileenThink_HurdleAvoid(eil);

    if (*eil->life <= 0.0f) {
        NEXT_ACTION(eil, EIL_ACTION_DOWN, EIL_TARGET_NONE);
    }
    if (player_ext_info[0].status == PLAYER_STAT_DEAD) {        /* she turns to him, then EilHenryDead */
        eil->invincible = 1;
        if (sgMathAbsF(eil->to_henry_angle_y) > RAD(22.5f)) {
            sgVectorCopy(eil->target_dir, eil->pl_dir);
            NEXT_ACTION(eil, EIL_ACTION_TURN, EIL_TARGET_HENRY);
        } else {
            NEXT_ACTION(eil, EIL_ACTION_HENRY_DEAD, EIL_TARGET_HENRY);
        }
    }
}

/* Goes over to another action, but not in the first 5 frames of the one that runs. The new one cannot be interrupted until it says so itself. */
// XBOX 0x0004d520 PC 0x004470d0
static void StepChange(sfObj *obj, int new_step)
{
    EileenWork *eil = EIL_WORK(obj);

    if (eil->step_counter > 0) return;
    if (obj->step != new_step) {
        obj->step = new_step;
        obj->step_s = EIL_STEP_BEGIN;
        eil->step_counter = 5;
        eil->action_mask = 1;
        EilSeFrameReset(eil);
        EilAnimeGunAimOff(eil);
    }
}

/* Turns her to target_dir by at most 0.05 radians a frame, 86 degrees a second. */
// XBOX 0x0004d570 PC 0x00447120
static void TurnToTarget(EileenWork *eil)
{
    float turn_angle;
    sgVec4 q;

    turn_angle = AngleZXFromVertices(eil->body_dir, eil->target_dir);
    if (sgMathAbsF(turn_angle) > 0.05f) {
        turn_angle = sgMathClampF(turn_angle, -0.05f, 0.05f);
        sgQuatFromAxisAngle(q, sg_vector_unit_y, turn_angle);
        sgQuatMulVector(eil->body_dir, q, eil->body_dir);
        sgVector3Normalize(eil->body_dir, eil->body_dir);
    }
}

/* The action is over: she waits. */
// XBOX 0x0004d620 PC 0x004471d0
static void ActionEndByWait(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);

    StepChange(obj, EIL_ACTION_WAIT);
    eil->action_mask = 0;
    eil->next_action_target = EIL_TARGET_HENRY;
}

/* Returns how much of the curse shows while she waits: 1 if a curse hurts her now, 1 more if she is badly cursed. */
static __inline int eil_wait_type(EileenWork *eil)
{
    int cursed = 0, suffer = 0;

    if (eil->curse_suffer) suffer = 1;
    if (EilStatusCursedLevel(eil) > EIL_CURSED_MIDDLE) cursed = 1;
    return suffer + cursed;
}

/* She stands and looks at Henry or at the enemy. After up to 10 seconds in which nothing happens she does something (EilStandBy), unless the curse
   shows. */
// XBOX 0x0004d690 PC 0x00447240
static void EilWait(sfObj *obj)
{
    static int wait_anime[3] = { EIL_ANIME_WAIT, EIL_ANIME_WAIT_CURSED, EIL_ANIME_WAIT_CURSED_MORE };
    EileenWork *eil = EIL_WORK(obj);
    int i;

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->action_mask = 0;
        i = eil_wait_type(eil);
        eil->wait_type = i;
        EilAnimeSetDelay(eil, wait_anime[i], 0.5f);
        eil->action_frames = 5.0f + 300.0f * sgMathRandF();
        obj->step_s++;
        /* fall through */
    case WAIT_STAND:
        eil->action_target = eil->next_action_target;
        if (eil->action_target == EIL_TARGET_ENEMY) FaceToEnemy(eil);
        else FaceToHenry(eil);
        eil->speed = eil->last_speed * 0.7f;
        if (eil->wait_type != eil_wait_type(eil)) {
            obj->step_s = EIL_STEP_BEGIN;
            break;
        }
        if (eil->wait_type == 0 && eil->action_target == EIL_TARGET_HENRY) {
            eil->action_frames -= 1.0f;
            if (eil->action_frames < 0.0f) StepChange(obj, EIL_ACTION_STAND_BY);
        }
        break;
    }
}

/* what she walks after: it decides how fast she goes */
#define FOLLOW_TYPE_HENRY       0
#define FOLLOW_TYPE_TARGET      1               /* any other place she can go to straight: from an order, an enemy, away from an enemy */
#define FOLLOW_TYPE_PATH        2               /* the same speed as TARGET */
#define FOLLOW_TYPE_OUT_OF_SCENE 3              /* she comes from another scene: as fast as she can, and she need not turn slowly */

/* She walks or runs to where target_dir points: to Henry, along a path, to an enemy or away from it. speed_ratio (0 to 1.2) is how fast: up to 0.2
   the walk is only played faster, from there on running is mixed in. She walks with 1.35 m a second and runs with up to 2.85, limping with 1.05 and
   2.25. Not much more is possible: EileenMove does not take a step of more than 11 cm, 3.3 m a second. Within 1 m of Henry she stops. */
// XBOX 0x0004d7f0 PC 0x004473a0
static void EilFollow(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgVec4 v, q;
    sgAnime *anm;
    float r, sp, angle, walk_sp, run_add_sp;
    int follow_type, frame;

    eil->action_target = eil->next_action_target;
    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->action_mask = 0;
        eil->speed = 0.0f;
        eil->speed_ratio = 0.05f;
        sgVectorCopy(eil->move_dir, eil->body_dir);
        obj->step_s++;
        /* fall through */
    case FOLLOW_ANIME:
        if (eil->limping) {                     /* here again when that changes on the way */
            EilAnimeSetLink(eil, EIL_ANIME_LIMP, EIL_ANIME_LIMP_RUN);
            eil->limping_move = 1;
        } else {
            EilAnimeSetLink(eil, EIL_ANIME_WALK, EIL_ANIME_RUN);
            eil->limping_move = 0;
        }
        obj->step_s++;
        /* fall through */
    case FOLLOW_GO:
        follow_type = FOLLOW_TYPE_TARGET;
        if (eil->path_search_status) follow_type = FOLLOW_TYPE_PATH;
        if (eil->out_of_scene) follow_type = FOLLOW_TYPE_OUT_OF_SCENE;
        if (eil->action_target == EIL_TARGET_HENRY) follow_type = FOLLOW_TYPE_HENRY;
        if (EilCommandStatus(eil, EIL_COMMAND_GO) == EIL_COMMAND_STATUS_ON) follow_type = FOLLOW_TYPE_TARGET;

        /* the direction: she turns by at most 0.08 radians a frame, 137 degrees a second */
        sgVectorCopy(v, eil->target_dir);
        if (follow_type != FOLLOW_TYPE_OUT_OF_SCENE) {
            angle = AngleZXFromVertices(eil->body_dir, v);
            if (sgMathAbsF(angle) > 0.001f) {
                angle = sgMathClampF(angle, -0.08f, 0.08f);
                sgQuatFromAxisAngle(q, sg_vector_unit_y, angle);
                sgQuatMulVector(v, q, eil->body_dir);
            }
        }
        sgVector3Normalize(eil->move_dir, v);
        sgVectorCopy(eil->body_dir, eil->move_dir);

        /* how fast */
        sp = eil->speed_ratio;
        switch (follow_type) {
        case FOLLOW_TYPE_HENRY:                 /* within 4 m she slows down to a walk while the distance shrinks */
            if (eil->distance_to_henry > METER(4.0f)) {
                sp += 0.05f;
            } else if (eil->distance_to_henry < eil->distance_to_henry_last) {
                if (sp > 0.15f) sp -= 0.05f;
                else sp += 0.01f;
            } else {
                sp += 0.05f;
            }
            if (eil->hurry_to_henry && eil->distance_to_henry > METER(3.0f)) sp += 0.1f;
            break;
        case FOLLOW_TYPE_OUT_OF_SCENE:
            sp += 0.1f;
            break;
        case FOLLOW_TYPE_TARGET:                /* within 4 m of the target always to a walk */
        case FOLLOW_TYPE_PATH:
        default:
            sp += 0.05f;
            r = eil->follow_to_target;
            if (r < METER(4.0f)) {
                if (sp > 0.15f) sp -= 0.1f;
                if (sp < 0.15f) sp = 0.15f;
            }
            break;
        }
        if (gamew.stage == GAME_STAGE_HOSPITAL && gamew.scene == SCENE_HS12_FLESH_FLOOR) {
            /* the floor of flesh: she nearly stops when a foot comes down */
            frame = sgAnimeCurrentFrame(EilGetAnime(eil));
            if (frame >= 7 && frame <= 8) sp = 0.02f;
            if (frame >= 19 && frame <= 20) sp = 0.02f;
        }
        sp = sgMathClampF(sp, 0.0f, 1.2f);
        eil->speed_ratio = sp;

        /* the speed and the animation that belong to it */
        walk_sp = 9.0f;
        run_add_sp = 10.0f;
        if (eil->limping_move) {
            walk_sp = 7.0f;
            run_add_sp = 8.0f;
        }
        r = eil->speed_ratio - 0.2f;
        anm = EilGetAnime(eil);
        if (r > 0.0f) {
            sp = walk_sp + run_add_sp * r;
            eil->speed = sp;
            eil->anm_ratio = r;
            sgAnimeSetPlaySpeedRatio(anm, 1.0f);
        } else {
            r = 5.0f * eil->speed_ratio;
            sp = walk_sp * r;
            eil->speed = sp;
            eil->anm_ratio = 0.0f;
            sgAnimeSetPlaySpeedRatio(anm, r);
        }

        eil->tired_param += (int)(20.0f * eil->speed_ratio);    /* EileenFirst takes 10 off in every frame: only above 0.5 it makes her tired */
        if (eil->limping_move != eil->limping) obj->step_s--;   /* begins again with the other pair of animations */
        if (follow_type == FOLLOW_TYPE_HENRY) {
            if (eil->distance_to_henry < METER(1.0f)) StepChange(obj, EIL_ACTION_BREATH);
        }
        if (eil->action_target == EIL_TARGET_HENRY) FaceToHenry(eil);
        else if (eil->action_target == EIL_TARGET_ENEMY) FaceToEnemy(eil);
        else FaceToNone(eil);
        break;
    }
}

/* She comes to a stop after running. Never begins: nothing asks for EIL_ACTION_RUN_STOP. */
// XBOX 0x0004dc80 PC 0x00447860
static void EilRunStop(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        FaceToNone(eil);
        eil->action_mask = 0;
        EilAnimeSet(eil, EIL_ANIME_RUN_STOP);
        obj->step_s++;
        /* fall through */
    case RUN_STOP_SLOW_DOWN:
        eil->speed = eil->last_speed * 0.8f;
        if (eil->anime_end) obj->step_s = RUN_STOP_END;
        break;
    case RUN_STOP_END:
        ActionEndByWait(obj);
        break;
    }
}

/* She turns on the spot to target_dir, in 25 or, by more than 135 degrees, 30 frames. If it is Henry she turns to, she follows him while he moves. */
// XBOX 0x0004dd00 PC 0x004478e0
void EilTurn(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgAnime *anm;
    sfCharacter *chara = eil->chara;
    sgVec4 q;
    float turn_angle, max_angle_sp;
    int animation, n_fr;

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->speed = 0.0f;
        eil->action_mask = 1;
        eil->action_target = eil->next_action_target;
        if (eil->action_target == EIL_TARGET_HENRY) FaceToHenry(eil);
        else if (eil->action_target == EIL_TARGET_ENEMY) FaceToEnemy(eil);
        else FaceToNone(eil);
        turn_angle = AngleZXFromVertices(eil->body_dir, eil->target_dir);
        if (turn_angle >= 0.0f) animation = EIL_ANIME_TURN_1;
        else animation = EIL_ANIME_TURN_0;
        if (sgMathAbsF(turn_angle) > RAD(135.0f)) {
            animation++;                        /* the ..._LARGE one */
            eil->turn_large = 1;
            eil->action_frames = 30.0f;
        } else {
            eil->turn_large = 0;
            eil->action_frames = 25.0f;
        }
        EilAnimeSet(eil, animation);
        eil->angle_speed = turn_angle / eil->action_frames;
        obj->step_s++;
        /* fall through */
    case TURN_GO:
        anm = EilGetAnime(eil);
        if (eil->turn_large) n_fr = 20;
        else n_fr = 15;
        if (sgAnimeCurrentFrame(anm) >= n_fr) eil->action_mask = 0;
        if (eil->anime_end) {
            obj->step_s++;
            break;
        }
        if (eil->action_frames <= 0.0f) break;
        if (eil->action_target == EIL_TARGET_HENRY) sgVectorCopy(eil->target_dir, eil->pl_dir);

        /* angle_speed follows what is needed to get there in the frames that are left */
        turn_angle = AngleZXFromVertices(eil->body_dir, eil->target_dir);
        turn_angle /= eil->action_frames;
        if (eil->turn_large) max_angle_sp = 0.15f;
        else max_angle_sp = 0.1f;
        if (eil->angle_speed < turn_angle) eil->angle_speed += 0.005f;
        if (eil->angle_speed > turn_angle) eil->angle_speed -= 0.005f;
        if (eil->angle_speed >= 0.0f) eil->angle_speed = sgMathClampF(eil->angle_speed, 0.0f, max_angle_sp);
        if (eil->angle_speed < 0.0f) eil->angle_speed = sgMathClampF(eil->angle_speed, -max_angle_sp, 0.0f);
        sgQuatFromAxisAngle(q, sg_vector_unit_y, eil->angle_speed);
        sgQuatMul(q, sfCharacterRot(chara), q);
        sgQuatMulVector(eil->body_dir, q, sg_vector_unit_z);
        sgVectorCopy(eil->move_dir, eil->body_dir);
        eil->action_frames -= 1.0f;
        break;
    case TURN_END:
        ActionEndByWait(obj);
        break;
    }
}

/* Returns the next value on the way from now to goal, one step at a time. */
static __inline float eil_towards(float now, float goal, float step)
{
    if (now > goal + step) return now - step;
    if (now < goal - step) return now + step;
    return goal;
}

/* Small steps to and from the enemy, with her eyes on it: move_dir says where to. speed_ratio goes from -1 (back) to 1 (forward), and with it the
   mix of the two animations. It has no end of its own: it goes on until EileenThink wants something else. */
// XBOX 0x0004e040 PC 0x00447bf0
static void EilTargetingMove(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    float d, anm_r, sp_r;
    int frame;
    sgAnime *anm;

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->action_mask = 0;
        eil->speed = 0.0f;
        eil->action_target = eil->next_action_target;
        if (eil->action_target == EIL_TARGET_ENEMY) FaceToEnemy(eil);
        else FaceToNone(eil);
        EilAnimeSetLink(eil, EIL_ANIME_STEP_BACK, EIL_ANIME_STEP_FORWARD);
        eil->anm_ratio = 0.5f;
        EilAnimeSetSpeed(eil, 1.5f);
        eil->speed_ratio = 0.0f;
        obj->step_s++;
        /* fall through */
    case TARGETING_GO:
        d = sgVector3Dot(eil->body_dir, eil->move_dir);
        sp_r = eil_towards(eil->speed_ratio, d, 0.2f);
        sp_r = sgMathClampF(sp_r, -1.0f, 1.0f);
        eil->speed_ratio = sp_r;
        anm_r = 0.5f * (1.0f + sp_r);
        anm_r = sgMathClampF(anm_r, 0.0f, 1.0f);
        eil->anm_ratio = anm_r;
        sp_r = sgMathAbsF(sp_r);
        anm = EilGetAnime(eil);
        frame = sgAnimeCurrentFrame(anm);
        if (frame < 4 || frame > 41) sp_r *= 0.5f;              /* slower where one step ends and the next begins */
        eil->speed = 6.0f * sp_r;
        break;
    }
    TurnToTarget(eil);
}

/* She steps aside, for 5 seconds at most, or until EileenThink wants something else. If there is hardly any room on both sides she waits. */
// XBOX 0x0004e230 PC 0x00447dd0
static void EilSlideMove(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgVec4 v;
    float d, anm_r, sp_r;
    int side;
    float *body_dir;

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->action_mask = 0;
        eil->speed = 0.0f;
        eil->action_target = eil->next_action_target;
        if (eil->action_target == EIL_TARGET_ENEMY) FaceToEnemy(eil);
        else FaceToNone(eil);
        if (eil->slide_side_in < 0) {           /* where is more room? */
            side = EilCheckSide(eil);
            if (side < 0) {
                ActionEndByWait(obj);
                break;
            }
            eil->slide_side = side;
        } else {
            eil->slide_side = eil->slide_side_in;
        }
        if (eil->slide_side == EIL_SIDE_RIGHT) sgVector3Cross(v, sg_vector_unit_y, eil->body_dir);
        else sgVector3Cross(v, eil->body_dir, sg_vector_unit_y);
        sgVector3Normalize(eil->move_dir, v);
        EilAnimeSetLink(eil, EIL_ANIME_SLIDE_0, EIL_ANIME_SLIDE_1);
        eil->anm_ratio = 0.5f;                  /* the middle: she stands */
        eil->timer = 150;
        eil->speed_ratio = 0.0f;
        obj->step_s++;
        /* fall through */
    case SLIDE_GO:
        if (eil->slide_side == EIL_SIDE_RIGHT) sgVector3Cross(v, sg_vector_unit_y, eil->body_dir);
        else sgVector3Cross(v, eil->body_dir, sg_vector_unit_y);
        sgVector3Normalize(eil->move_dir, v);
        /* d: 1 to the right, -1 to the left */
        body_dir = eil->body_dir;
        sgVector3Cross(v, body_dir, eil->move_dir);
        d = sgVector3Dot(v, sg_vector_unit_y);
        sp_r = eil_towards(eil->speed_ratio, d, 0.1f);
        sp_r = sgMathClampF(sp_r, -1.0f, 1.0f);
        eil->speed_ratio = sp_r;
        anm_r = 0.5f * (sp_r + 1.0f);
        anm_r = sgMathClampF(anm_r, 0.0f, 1.0f);
        eil->anm_ratio = anm_r;
        sp_r = sgMathAbsF(sp_r);
        sp_r *= 4.6f;
        eil->speed = sp_r;
        if (eil->timer-- < 0) ActionEndByWait(obj);
        if (eil->action_target == EIL_TARGET_ENEMY && !eil->battle_target) ActionEndByWait(obj);
        break;
    }
    if (eil->action_target != EIL_TARGET_NONE) TurnToTarget(eil);
}

/* She is hurt: by an enemy, or by Henry. The life it costs has already been taken (EilBattleHitProcess); here she only reels. From the middle of the
   animation on she can do something else. BUG (original): the push and the turn worked out here come to almost nothing. The speed of 40 is
   overwritten in the same frame by half the speed she had before (Cynthia's CynDamage sets last_speed too): she goes at most 10 cm away from the hit,
   and stays where she is if she stood still. angle_speed is never used here. */
// XBOX 0x00050b10 PC 0x0044a940
static void EilDamage(sfObj *obj)
{
    static int damage_se[4] = { EIL_SE_CRY_0, EIL_SE_CRY_1, EIL_SE_CRY_2, EIL_SE_DAMAGE };
    sgVec4 v;
    float r;
    EileenWork *eil = EIL_WORK(obj);
    sgVec4 eil_pos;
    int hit_front, damage_large, anime_type, se_no;
    float turn_angle;
    sgAnime *anm;

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->action_mask = 1;
        eil->action_target = eil->next_action_target;
        if (eil->action_target == EIL_TARGET_HIT) FaceToHit(eil);
        else if (eil->action_target == EIL_TARGET_HENRY) FaceToHenry(eil);
        else FaceToNone(eil);
        if (eil->hit_status == EIL_HIT_HENRY_ATTACK && !eil->battle_target) eil->henry_atk_count++;

        /* from the front or from behind */
        EilGetPos(eil, eil_pos);
        sgVector3Sub(v, eil->hit_origin, eil_pos);
        v[1] = 0.0f;
        r = sgVector3Dot(v, eil->body_dir);
        if (r >= 0.0f) hit_front = 1;
        else hit_front = 0;

        if (eil->damage_is_large) {
            damage_large = 1;
            EilSe(eil, EIL_SE_DAMAGE_LARGE);
        } else {
            se_no = EIL_SE_DAMAGE;
            damage_large = 0;
            if ((sgMathRandI() >> 5 & 3) == 0) se_no = damage_se[sgMathRandI() >> 5 & 3];
            EilSe(eil, se_no);
        }
        if (hit_front) anime_type = EIL_ANIME_DAMAGE_FRONT;
        else anime_type = EIL_ANIME_DAMAGE_BACK;
        if (damage_large) anime_type++;         /* the ..._LARGE one */
        EilAnimeSet(eil, anime_type);

        sgVector3Scale(eil->move_dir, v, -1.0f);
        sgVector3Normalize(eil->move_dir, eil->move_dir);
        eil->speed = 40.0f;
        turn_angle = AngleZXFromVertices(eil->body_dir, eil->hit_origin);
        if (!hit_front) turn_angle = 0.0f;
        eil->angle_speed = turn_angle / 10.0f;
        obj->step_s++;
        /* fall through */
    case DAMAGE_REEL:
        anm = EilGetAnime(eil);
        if (sgAnimeCurrentFrame(anm) > sgAnimeEndFrame(anm) / 2) eil->action_mask = 0;
        eil->angle_speed *= 0.5f;
        eil->speed = eil->last_speed * 0.5f;
        if (eil->anime_end) {
            eil->action_mask = 0;
            obj->step_s++;
        }
        break;
    case DAMAGE_END:
        ActionEndByWait(obj);
        break;
    }
}

/* Henry walks or runs into her. If he walks, she goes along with him, backwards or forwards, until he has let go of her for half a second. If he
   runs, she staggers and comes to a stop (the ..._HARD steps). */
// XBOX 0x0004e4d0 PC 0x00448150
static void EilPushed(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgVec4 v;
    int hit_front;
    float r, sp;
    _PLAYER_WORK *plw;

    sgVector3Sub(v, eil->local_pos, eil->pl_pos);
    v[1] = 0.0f;
    sgVector3Normalize(v, v);
    if (sgVector3Dot(v, eil->body_dir) < 0.0f) hit_front = 1;
    else hit_front = 0;
    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->action_mask = 1;
        FaceToHenry(eil);
        plw = &playerw[PLAYER_HENRY];           /* how fast does he move? 15 in a frame are 2.25 m a second */
        sgVector3Sub(v, plw->v_pos, plw->prev_pos);
        r = sgVector3Length(v);
        if (hit_front) {
            if (r > 15.0f) obj->step_s = PUSHED_FRONT_HARD_START;
            else obj->step_s = PUSHED_FRONT_START;
        } else {
            if (r > 15.0f) obj->step_s = PUSHED_BEHIND_HARD_START;
            else obj->step_s = PUSHED_BEHIND_START;
        }
        eil->timer = 15;
        EilPushed(obj);
        break;
    case PUSHED_FRONT_START:
        EilAnimeSet(eil, EIL_ANIME_PUSHED_BACK);
        sgVector3Scale(eil->move_dir, eil->body_dir, -1.0f);
        eil->accel = 0.5f;
        eil->speed = 1.0f;
        obj->step_s++;
        break;
    case PUSHED_FRONT:
        sp = eil->last_speed + eil->accel;
        if (sp > 8.0f) sp = 8.0f;
        eil->speed = sp;
        if (!hit_front) obj->step_s = EIL_STEP_BEGIN;        /* she has him behind her now: begin again */
        if (eil->hit_status != EIL_HIT_HENRY_BODY) {
            eil->action_mask = 0;
            if (eil->timer-- < 0) ActionEndByWait(obj);
            break;
        }
        eil->action_mask = 1;
        eil->timer = 15;
        break;
    case PUSHED_FRONT_HARD_START:
        EilAnimeSetImmediate(eil, EIL_ANIME_PUSHED_FRONT_HARD);
        sgVector3Scale(eil->move_dir, eil->body_dir, -1.0f);
        eil->accel = -0.25f;
        eil->speed = 15.0f;
        if ((sgMathRandI() >> 8 & 1) == 0) EilSe(eil, EIL_SE_PUSHED);
        obj->step_s++;
        break;
    case PUSHED_FRONT_HARD:
        sp = eil->last_speed + eil->accel;
        if (sp < 0.0f) sp = 0.0f;
        eil->speed = sp;
        eil->accel -= 0.1f;
        if (eil->anime_end) ActionEndByWait(obj);
        break;
    case PUSHED_BEHIND_START:
        EilAnimeSet(eil, EIL_ANIME_WALK);
        sgVector3Scale(eil->move_dir, eil->body_dir, 1.0f);
        eil->accel = 1.0f;
        eil->speed = 1.0f;
        obj->step_s++;
        break;
    case PUSHED_BEHIND:
        sp = eil->last_speed + eil->accel;
        if (sp > 10.0f) sp = 10.0f;
        eil->speed = sp;
        if (hit_front) obj->step_s = EIL_STEP_BEGIN;
        if (eil->hit_status != EIL_HIT_HENRY_BODY) {
            eil->action_mask = 0;
            if (eil->timer-- < 0) ActionEndByWait(obj);
            break;
        }
        eil->action_mask = 1;
        eil->timer = 15;
        break;
    case PUSHED_BEHIND_HARD_START:
        sgVector3Scale(eil->move_dir, eil->body_dir, 1.0f);
        eil->speed = 10.0f;
        eil->accel = -0.15f;
        EilAnimeSetImmediate(eil, EIL_ANIME_PUSHED_BACK_HARD);
        if ((sgMathRandI() >> 8 & 1) == 0) EilSe(eil, EIL_SE_PUSHED);
        obj->step_s++;
        break;
    case PUSHED_BEHIND_HARD:
        sp = eil->last_speed + eil->accel;
        if (sp < 0.0f) sp = 0.0f;
        eil->speed = sp;
        eil->accel -= 0.005f;
        if (eil->anime_end) ActionEndByWait(obj);
        break;
    }
}

typedef struct {                                /* something she does while nothing happens */
    short motion_type;                          /* 0 EIL_ANIME_... */
    short reverse_enable;                       /* 2 1: it can be played backwards too; 0 in all of them */
    short cancel_enable;                        /* 4 1: it can end anywhere in its second half */
    short appearance_weight;                    /* 6 how often it is chosen, compared with the others */
    float play_speed;                           /* 8 */
} EilStandByAction;

/* She does something while nothing happens: one of six, at random. */
// XBOX 0x0004e8b0 PC 0x00448540
static void EilStandBy(sfObj *obj)
{
    static EilStandByAction actions[6] = {
        { EIL_ANIME_STAND_BY_0, 0, 0, 128, 0.8f }, { EIL_ANIME_STAND_BY_1, 0, 1, 16, 1.0f }, { EIL_ANIME_STAND_BY_2, 0, 0, 256, 0.5f },
        { EIL_ANIME_STAND_BY_3, 0, 0, 384, 0.4f }, { EIL_ANIME_STAND_BY_4, 0, 0, 80, 0.7f }, { EIL_ANIME_STAND_BY_5, 0, 0, 512, 0.4f }
    };
    EileenWork *eil = EIL_WORK(obj);
    int i, w, tw;
    float r, sp;
    sgAnime *anm;

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->speed = 0.0f;
        eil->action_mask = 1;
        FaceToNone(eil);

        /* choose one by its weight */
        tw = 0;
        for (i = 0; i < 6; i++) tw += actions[i].appearance_weight;
        w = (int)(sgMathRandF() * (float)tw);
        tw = 0;
        for (i = 0; i < 5; i++) {
            tw += actions[i].appearance_weight;
            if (tw > w) break;
        }

        EilAnimeSet(eil, actions[i].motion_type);
        anm = EilGetAnime(eil);
        sp = actions[i].play_speed;
        if (actions[i].reverse_enable) {
            if (sgMathRandI() >> 16 & 1) sp *= -1.0f;
        }
        sgAnimeSetPlaySpeedRatio(anm, sp);
        if (actions[i].cancel_enable) {
            eil->action_frames = (float)sgAnimeEndFrame(anm) / actions[i].play_speed;
            r = 0.5f * (1.0f + sgMathRandF());
            eil->action_frames *= r;
        } else {
            eil->action_frames = 0.0f;
        }
        if (i == 1) EilSeFrameSet(eil, EIL_SE_STAND_BY_1, 18);
        obj->step_s++;
        /* fall through */
    case STAND_BY_PLAY:
        anm = EilGetAnime(eil);
        if (sgAnimeCurrentFrame(anm) > 4) eil->action_mask = 0;
        if (eil->action_frames != 0.0f) {
            if (sgAnimeCurrentFrame(anm) >= (int)eil->action_frames) obj->step_s = STAND_BY_END;
        }
        if (eil->anime_end) obj->step_s = STAND_BY_END;
        break;
    case STAND_BY_END:
        ActionEndByWait(obj);
        break;
    }
}

/* She has walked or run and gets her breath back, until tired_param is low enough; below 0x400 she does not need to. From 0x1200 on she pants hard
   (BREATH_TYPE_HARD), and goes on to the lighter kind when she is below that. */
// XBOX 0x0004eab0 PC 0x00448740
static void EilBreath(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgAnime *anm;
    int breath_type, action_type;

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->speed = 0.0f;
        eil->action_mask = 1;
        FaceToNone(eil);
        breath_type = BREATH_TYPE_SLOW;
        action_type = EIL_ANIME_BREATH;
        if (eil->tired_param < 0x400) {
            ActionEndByWait(obj);
            break;
        }
        if (eil->tired_param > 0xc00) breath_type = BREATH_TYPE_NORMAL;
        if (eil->tired_param > 0x1200) {
            action_type = EIL_ANIME_BREATH_HARD;
            breath_type = BREATH_TYPE_HARD;
        }
        eil->breath_type = breath_type;
        EilAnimeSet(eil, action_type);
        anm = EilGetAnime(eil);
        eil->action_frames = (float)sgAnimeEndFrame(anm);
        if (breath_type == BREATH_TYPE_SLOW) {
            sgAnimeSetPlaySpeedRatio(anm, 0.5f);
            eil->action_frames *= 2.0f;
        }
        obj->step_s++;
        /* fall through */
    case BREATH_PANT:
        eil->action_mask = 0;
        if (eil->breath_type == BREATH_TYPE_HARD) EilSeFrame(eil, EIL_SE_BREATH, 16);
        else EilSeFrame(eil, EIL_SE_BREATH, 20);
        if (eil->tired_param < 0xc00) {
            eil->action_frames -= 1.0f;
            if (eil->action_frames < 0.0f) obj->step_s++;
        }
        if (eil->breath_type == BREATH_TYPE_HARD) {
            if (eil->tired_param < 0x1200) obj->step_s = EIL_STEP_BEGIN;     /* begin again with the lighter kind */
        }
        break;
    case BREATH_END:
        ActionEndByWait(obj);
        break;
    }
}

/* Henry is dead. She stays in this action: Eileen() lets no other begin. */
// XBOX 0x0004ec10 PC 0x004488a0
static void EilHenryDead(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);

    EilAnimeSetToeControlOff(eil);
    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->speed = 0.0f;
        eil->action_mask = 1;
        FaceToHenry(eil);
        EilAnimeSet(eil, EIL_ANIME_HENRY_DEAD);
        obj->step_s++;
        break;
    }
}

/* She puts her weapon away and takes weapon_to_equip, at frame 12 of the animation. */
// XBOX 0x0004ec60 PC 0x004488f0
static void EilEquip(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgAnime *anm;
    sfCharacter *chara;

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->speed = 0.0f;
        eil->action_mask = 1;
        FaceToNone(eil);
        EilAnimeSet(eil, EIL_ANIME_EQUIP);
        obj->step_s++;
        break;
    case EQUIP_CHANGE:
        anm = EilGetAnime(eil);
        if (sgAnimeCurrentFrame(anm) < 12) break;
        EileenWeaponDelete();
        EileenWeaponCreate(eil, eil->weapon_to_equip);
        eil->weapon_type = eil->weapon_to_equip;
        chara = eil->chara;
        if (eil->weapon_type != EIL_ARMS_NONE) {
            sgTEModelSetPartHide(&chara->model_work, EIL_PART_NO_WEAPON);
            sgTEModelSetPartUnHide(&chara->model_work, EIL_PART_WEAPON);
        } else {
            sgTEModelSetPartUnHide(&chara->model_work, EIL_PART_NO_WEAPON);
            sgTEModelSetPartHide(&chara->model_work, EIL_PART_WEAPON);
        }
        eil->action_mask = 0;
        obj->step_s++;
        /* fall through */
    case EQUIP_FINISH:
        if (eil->anime_end) obj->step_s = EQUIP_END;
        break;
    case EQUIP_END:
        ActionEndByWait(obj);
        break;
    }
}

/* The attacks. These three have the same steps (ATTACK_...); the frames differ. The steps from ATTACK_SWING to ATTACK_RECOVER run into each other:
   each only asks whether its frame has been reached. Until the strike is over the club and the rod are held straight in
   her hand (EilWeaponRotHoseiSet, for one frame). */
// XBOX 0x0004ed60 PC 0x004489f0
static void EilAttack(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgAnime *anm = EilGetAnime(eil);

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->speed = 0.0f;
        eil->action_mask = 1;
        eil->action_target = eil->next_action_target;
        if (eil->action_target == EIL_TARGET_ENEMY) FaceToEnemy(eil);
        else FaceToNone(eil);
        if (eil->weapon_type == EIL_ARMS_HANDBAG) EilAnimeSet(eil, EIL_ANIME_HANDBAG_ATTACK);
        else EilAnimeSet(eil, EIL_ANIME_ATTACK);
        anm = EilGetAnime(eil);
        obj->step_s++;
        /* fall through */
    case ATTACK_SWING:
        if (sgAnimeCurrentFrame(anm) > 9) {
            EilSeArmsAttack(eil, eil->weapon_type);
            EileenWeaponHitSet(EIL_AK_NORMAL);
            obj->step_s++;
        }
        /* fall through */
    case ATTACK_HIT:
        if (sgAnimeCurrentFrame(anm) > 30) {
            EileenWeaponHitDelete();
            obj->step_s++;
        }
        /* fall through */
    case ATTACK_RECOVER:
        if (sgAnimeCurrentFrame(anm) > 42) eil->action_mask = 0;
        if (eil->anime_end) obj->step_s = ATTACK_END;
        break;
    case ATTACK_END:
        ActionEndByWait(obj);
        return;
    }
    eil->attacking_on = 1;
    TurnToTarget(eil);
    if (obj->step_s < ATTACK_RECOVER) EilWeaponRotHoseiSet(0);
}

// XBOX 0x0004eeb0 PC 0x00448b40
static void EilMiddleAttack(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgAnime *anm = EilGetAnime(eil);

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->speed = 0.0f;
        eil->action_mask = 1;
        eil->action_target = eil->next_action_target;
        if (eil->action_target == EIL_TARGET_ENEMY) FaceToEnemy(eil);
        else FaceToNone(eil);
        EilAnimeSet(eil, EIL_ANIME_MIDDLE_ATTACK);
        anm = EilGetAnime(eil);
        obj->step_s++;
        /* fall through */
    case ATTACK_SWING:
        if (sgAnimeCurrentFrame(anm) > 17) {
            EilSeArmsAttack(eil, eil->weapon_type);
            EileenWeaponHitSet(EIL_AK_NORMAL);
            obj->step_s++;
        }
        /* fall through */
    case ATTACK_HIT:
        if (sgAnimeCurrentFrame(anm) > 29) {
            EileenWeaponHitDelete();
            obj->step_s++;
        }
        /* fall through */
    case ATTACK_RECOVER:
        if (sgAnimeCurrentFrame(anm) > 45) eil->action_mask = 0;
        if (eil->anime_end) obj->step_s = ATTACK_END;
        break;
    case ATTACK_END:
        ActionEndByWait(obj);
        return;
    }
    eil->attacking_on = 1;
    TurnToTarget(eil);
    if (obj->step_s < ATTACK_RECOVER) EilWeaponRotHoseiSet(0);
}

// XBOX 0x0004eff0 PC 0x00448c80
static void EilLowerAttack(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgAnime *anm = EilGetAnime(eil);

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->speed = 0.0f;
        eil->action_mask = 1;
        eil->action_target = eil->next_action_target;
        if (eil->action_target == EIL_TARGET_ENEMY) FaceToEnemy(eil);
        else FaceToNone(eil);
        EilAnimeSet(eil, EIL_ANIME_LOWER_ATTACK);
        anm = EilGetAnime(eil);
        obj->step_s++;
        /* fall through */
    case ATTACK_SWING:
        if (sgAnimeCurrentFrame(anm) > 19) {
            EilSeArmsAttack(eil, eil->weapon_type);
            EileenWeaponHitSet(EIL_AK_NORMAL);
            obj->step_s++;
        }
        /* fall through */
    case ATTACK_HIT:
        if (sgAnimeCurrentFrame(anm) > 34) {
            EileenWeaponHitDelete();
            obj->step_s++;
        }
        /* fall through */
    case ATTACK_RECOVER:
        if (sgAnimeCurrentFrame(anm) > 52) eil->action_mask = 0;
        if (eil->anime_end) obj->step_s = ATTACK_END;
        break;
    case ATTACK_END:
        ActionEndByWait(obj);
        return;
    }
    eil->attacking_on = 1;
    TurnToTarget(eil);
    if (obj->step_s < ATTACK_RECOVER) EilWeaponRotHoseiSet(0);
}

/* Three strikes in a row. TakeAttackMethod (eil_battle.c) chooses it now and then when she is well.
   BUG (original): all three strikes are EIL_AK_3_1. There are values for a second and a third (battle_weapon_table.c), with a third that is stronger
   than the first with every weapon, but nothing uses them. */
// XBOX 0x0004f130 PC 0x00448dc0
static void EilAttackSpecial(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgAnime *anm = EilGetAnime(eil);

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->speed = 0.0f;
        eil->action_mask = 1;
        eil->action_target = eil->next_action_target;
        if (eil->action_target == EIL_TARGET_ENEMY) FaceToEnemy(eil);
        else FaceToNone(eil);
        if (eil->weapon_type == EIL_ARMS_HANDBAG) EilAnimeSet(eil, EIL_ANIME_HANDBAG_SPECIAL);
        else EilAnimeSet(eil, EIL_ANIME_ATTACK_SPECIAL);
        anm = EilGetAnime(eil);
        obj->step_s++;
        break;
    case SPECIAL_SWING_1:
        if (sgAnimeCurrentFrame(anm) > 15) {
            EilSeArmsAttack(eil, eil->weapon_type);
            EileenWeaponHitSet(EIL_AK_3_1);
            obj->step_s++;
        }
        /* fall through */
    case SPECIAL_HIT_1:
        if (sgAnimeCurrentFrame(anm) > 30) {
            EileenWeaponHitDelete();
            obj->step_s++;
        }
        /* fall through */
    case SPECIAL_SWING_2:
        if (sgAnimeCurrentFrame(anm) > 50) {
            EilSeArmsAttack(eil, eil->weapon_type);
            EileenWeaponHitSet(EIL_AK_3_1);
            obj->step_s++;
        }
        /* fall through */
    case SPECIAL_HIT_2:
        if (sgAnimeCurrentFrame(anm) > 67) {
            EileenWeaponHitDelete();
            obj->step_s++;
        }
        /* fall through */
    case SPECIAL_SWING_3:
        if (sgAnimeCurrentFrame(anm) > 85) {
            EilSeArmsAttack(eil, eil->weapon_type);
            EileenWeaponHitSet(EIL_AK_3_1);
            obj->step_s++;
        }
        /* fall through */
    case SPECIAL_HIT_3:
        if (sgAnimeCurrentFrame(anm) > 105) {
            EileenWeaponHitDelete();
            obj->step_s++;
        }
        /* fall through */
    case SPECIAL_RECOVER:
        if (sgAnimeCurrentFrame(anm) > 124) eil->action_mask = 0;
        if (eil->anime_end) obj->step_s = SPECIAL_END;
        break;
    case SPECIAL_END:
        ActionEndByWait(obj);
        return;
    }
    if (obj->step_s < SPECIAL_RECOVER) EilWeaponRotHoseiSet(0);
    eil->attacking_on = 1;
}

/* She finishes an enemy that lies on the floor, with two strikes. EilBattleFinishReport sees to it that she then leaves it alone for 10 seconds. */
// XBOX 0x0004f310 PC 0x00448fa0
static void EilAttackFinish(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgAnime *anm = EilGetAnime(eil);

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->speed = 0.0f;
        eil->action_mask = 1;
        eil->action_target = eil->next_action_target;
        if (eil->action_target == EIL_TARGET_ENEMY) FaceToEnemy(eil);
        else FaceToNone(eil);
        if (eil->weapon_type == EIL_ARMS_HANDBAG) EilAnimeSet(eil, EIL_ANIME_HANDBAG_FINISH);
        else EilAnimeSet(eil, EIL_ANIME_ATTACK_FINISH);
        EilBattleFinishReport(eil);
        obj->step_s++;
        break;
    case FINISH_SWING_1:
        if (sgAnimeCurrentFrame(anm) > 15) {
            EilSeArmsAttack(eil, eil->weapon_type);
            EileenWeaponHitSet(EIL_AK_FINISH);
            obj->step_s++;
        }
        /* fall through */
    case FINISH_HIT_1:
        if (sgAnimeCurrentFrame(anm) > 40) {
            EileenWeaponHitDelete();
            obj->step_s++;
        }
        /* fall through */
    case FINISH_SWING_2:
        if (sgAnimeCurrentFrame(anm) > 55) {
            EilSeArmsAttack(eil, eil->weapon_type);
            EileenWeaponHitSet(EIL_AK_FINISH);
            obj->step_s++;
        }
        /* fall through */
    case FINISH_HIT_2:
        if (sgAnimeCurrentFrame(anm) > 75) {
            EileenWeaponHitDelete();
            obj->step_s++;
        }
        if (sgAnimeCurrentFrame(anm) > 95) eil->action_mask = 0;
        if (eil->anime_end) obj->step_s++;
        break;
    case FINISH_END:
        ActionEndByWait(obj);
        break;
    }
    eil->attacking_on = 1;
    TurnToTarget(eil);
    if (obj->step_s < FINISH_HIT_2) EilWeaponRotHoseiSet(0);
}

/* She fires one to four bursts: within a burst one shot in every fourth frame, until the animation ends. After each burst she stops if the enemy is
   gone or more than 60 degrees to a side, or if none of her shots has hit an enemy yet. Each shot raises the curse by 0.0025, but not in the game
   with all weapons. */
// XBOX 0x0004f4b0 PC 0x00449140
static void EilGunAttack(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    float r;

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->speed = 0.0f;
        eil->action_mask = 1;
        eil->action_target = eil->next_action_target;
        if (eil->action_target == EIL_TARGET_ENEMY) FaceToEnemy(eil);
        else FaceToNone(eil);
        sgVectorCopy(eil->arm_drot, sg_vector_unit_w);
        EilAnimeSet(eil, EIL_ANIME_GUN_READY);
        obj->step_s++;
        /* fall through */
    case GUN_RAISE:
        if (!eil->anime_end) break;
        eil->gun_attack_result = 0;
        eil->attack_times = (sgMathRandI() & 3) + 1;
        obj->step_s++;
        /* fall through */
    case GUN_BURST:
        EilAnimeSet(eil, EIL_ANIME_GUN_SHOOT);
        EilAnimeSetGunAimTarget(eil, eil->battle_target_center);
        FaceToEnemy(eil);
        obj->step_s++;
        /* fall through */
    case GUN_FIRE:
        EilSeArmsAttack(eil, eil->weapon_type);
        EileenWeaponHitSet(EIL_AK_NORMAL);
        eil->timer = 3;
        EileenWeaponGunfireSet();
        if (McGetGameMode() != MC_GAME_ALL_WEAPONS) EilBattleAdvanceCurse(eil, 0.0025f);
        eil->attacking_on = 1;                  /* for this frame only: a shot can hit for one frame */
        obj->step_s = GUN_NEXT;
        /* fall through */
    case GUN_NEXT:
        eil->timer--;
        if (eil->timer < 0) {
            obj->step_s = GUN_FIRE;
            eil->attacking_on = 0;
            eil->gun_attack_result |= EileenWeaponHitCheck();
        }
        if (!eil->anime_end) break;

        /* the burst is over: another one? */
        r = sgMathAbsF(eil->battle_target_angle_y);
        if (r > RAD(60.0f)) eil->battle_target = 0;
        if (!eil->gun_attack_result) eil->battle_target = 0;
        if (!eil->battle_target) {
            obj->step_s = GUN_LOWER;
            break;
        }
        eil->attack_times--;
        if (eil->attack_times <= 0) {
            obj->step_s = GUN_LOWER;
            break;
        }
        obj->step_s = GUN_BURST;
        break;
    case GUN_LOWER:
        EilAnimeGunAimOff(eil);
        EilAnimeSet(eil, EIL_ANIME_GUN_END);
        obj->step_s++;
        /* fall through */
    case GUN_END:
        if (eil->anime_end) ActionEndByWait(obj);
        break;
    }
}

/* She stands and talks, until the order ends (EileenCommandTalkStop). With talk_motion she plays that animation once; else, after up to two seconds,
   one of four. What she says is not decided here (eileen_event.c). */
// XBOX 0x0004f6b0 PC 0x00449360
static void EilTalk(sfObj *obj)
{
    static int talk_anime[4] = { EIL_ANIME_TALK_0, EIL_ANIME_TALK_1, EIL_ANIME_TALK_2, EIL_ANIME_TALK_3 };
    EileenWork *eil = EIL_WORK(obj);
    sgAnime *anm;
    int anm_type;
    float f;

    if (EilCommandStatus(eil, EIL_COMMAND_TALK) != EIL_COMMAND_STATUS_ON) obj->step_s = TALK_END;
    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->speed = 0.0f;
        eil->action_mask = 0;
        if (eil->talk_motion) {
            EilAnimeSet(eil, eil->talk_motion);
            obj->step_s = TALK_MOTION;
            break;
        }
        EilAnimeSet(eil, EIL_ANIME_WAIT);
        f = 60.0f * sgMathRandF();
        eil->timer = ftoi(f);
        obj->step_s++;
        /* fall through */
    case TALK_PAUSE:
        if (eil->timer-- < 0) {
            anm_type = sgMathRandI() >> 10 & 3;
            EilAnimeSet(eil, talk_anime[anm_type]);
            anm = EilGetAnime(eil);
            f = 0.5f * (1.0f + sgMathRandF());
            sgAnimeSetPlaySpeedRatio(anm, f);
            obj->step_s++;
        }
        break;
    case TALK_MOTION:
        if (eil->anime_end) {
            EilAnimeSet(eil, EIL_ANIME_WAIT);
            obj->step_s++;
        }
        break;
    case TALK_STAND:
        break;
    case TALK_END:
        ActionEndByWait(obj);
        break;
    }
}

/* One of her fits: the curse makes her mad for a while, and she hurts Henry if he is near (curse_on_henry, see EilBattleHitProcess). There are three
   kinds. The first two last until the order ends (EileenCommandInsaneStop); the third only plays its one animation. */
// XBOX 0x0004f800 PC 0x004494b0
static void EilInsane(sfObj *obj)
{
    static struct { int start_motion, running_motion, end_motion; } insane_motions[3] = {     /* by EIL_INSANE_... */
        { EIL_ANIME_INSANE_0_START, EIL_ANIME_INSANE_0, EIL_ANIME_INSANE_0_END },
        { EIL_ANIME_INSANE_1_START, EIL_ANIME_INSANE_1, EIL_ANIME_INSANE_1_END },
        { EIL_ANIME_INSANE_2, 0, 0 }
    };
    static int ses[4] = { EIL_SE_CRY_0, EIL_SE_CRY_1, EIL_SE_PUSHED, EIL_SE_CRY_3 };
    EileenWork *eil = EIL_WORK(obj);
    int i;
    sgAnime *anm;

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->speed = 0.0f;
        eil->action_mask = 1;
        FaceToNone(eil);
        eil->insane_type = sgMathClampI(eil->insane_type, EIL_INSANE_WORDS, EIL_INSANE_ONCE);
        EilAnimeSet(eil, insane_motions[eil->insane_type].start_motion);
        eil->timer = 0;
        EilSeFrameReset(eil);
        if (eil->insane_type == EIL_INSANE_ONCE) EilSeFrameSet(eil, EIL_SE_BREATH, 112);
        obj->step_s++;
        /* fall through */
    case FIT_START:
        if (eil->insane_type == EIL_INSANE_ONCE) {
            anm = EilGetAnime(eil);
            if (sgAnimeCurrentFrame(anm) < 100) {
                eil->timer--;
                if (eil->timer < 0) {
                    i = sgMathRandI() & 3;
                    EilSe(eil, ses[i]);
                    eil->timer = (sgMathRandI() & 7) + 12;
                }
            }
        }
        eil->curse_on_henry = 1;
        if (!eil->anime_end) break;
        if (insane_motions[eil->insane_type].running_motion == 0) {
            obj->step_s = FIT_END;
            break;
        }
        EilAnimeSet(eil, insane_motions[eil->insane_type].running_motion);
        EilSeFrameReset(eil);
        if (eil->insane_type == EIL_INSANE_CRIES) EilSeFrameSet(eil, EIL_SE_INSANE_1, 5);
        obj->step_s++;
        /* fall through */
    case FIT_RUN:
        eil->curse_on_henry = 1;
        if (eil->insane_type == EIL_INSANE_CRIES) {
            eil->timer--;
            if (eil->timer < 0) {
                if (sgMathRandI() & 1) EilSe(eil, EIL_SE_CRY_0);
                else EilSe(eil, EIL_SE_CRY_1);
                eil->timer = (sgMathRandI() & 0x1f) + 15;
            }
        }
        if (EilCommandStatus(eil, EIL_COMMAND_INSANE) != EIL_COMMAND_STATUS_ON) {
            EilAnimeSet(eil, insane_motions[eil->insane_type].end_motion);
            EilSeFrameReset(eil);
            if (eil->insane_type == EIL_INSANE_WORDS) EilSeFrameSet(eil, EIL_SE_BREATH, 16);
            if (eil->insane_type == EIL_INSANE_CRIES) EilSeFrameSet(eil, EIL_SE_PUSHED, 22);
            obj->step_s++;
        }
        break;
    case FIT_END:
        if (eil->anime_end) ActionEndByWait(obj);
        break;
    }
}

/* Her life is used up. She falls and lies on the floor until a quarter of it is back: 16 to 22 seconds, or longer if a curse goes on hurting her.
   She cannot die, but each time the curse grows by 0.2, also when she only lies there again at the beginning of a scene (down_at_first).
   down_at_first is never cleared: if she is brought down once more in that scene, she lies there at once, without falling. */
// XBOX 0x0004fa40 PC 0x00449700
static void EilDown(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgAnime *anm;

    EilAnimeSetToeControlOff(eil);
    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->speed = 0.0f;
        eil->action_mask = 1;
        FaceToNone(eil);
        eil->invincible = 1;
        EilBattleAdvanceCurse(eil, 0.2f);
        EilAnimeSet(eil, EIL_ANIME_DOWN);
        EilSe(eil, EIL_SE_DOWN);
        obj->step_s++;
        if (eil->down_at_first) obj->step_s = DOWN_LIE_START;
        break;
    case DOWN_FALL:
        sgVectorCopy(eil->move_dir, eil->body_dir);
        eil->speed = 3.0f;
        anm = EilGetAnime(eil);
        if (sgAnimeCurrentFrame(anm) > 25) eil->speed = 0.0f;
        if (!eil->anime_end) break;
        obj->step_s++;
        /* fall through */
    case DOWN_LIE_START:
        eil->speed = 0.0f;
        EilAnimeSetImmediate(eil, EIL_ANIME_DOWN_STAY);
        eil->timer = 4;
        obj->step_s++;
        /* fall through */
    case DOWN_LIE:
        eil->timer--;
        if (eil->timer <= 0) {
            EilSe(eil, EIL_SE_BREATH);
            eil->timer = 80;
        }
        EilBattleRecoverLife(eil, 0.05f);
        if (EilStatusDamagedLevel(eil) <= EIL_DAMAGED_MIDDLE) {
            EilAnimeSet(eil, EIL_ANIME_DOWN_END);
            obj->step_s++;
        }
        break;
    case DOWN_GET_UP:
        if (eil->anime_end) {
            eil->down_count++;
            eil->invincible = 0;
            ActionEndByWait(obj);
        }
        break;
    }
}

/* She and Henry push each other apart when they touch: she drifts away from him slowly, and he is moved until they are 40 cm apart. */
// XBOX 0x0004fbe0 PC 0x004498b0
static void EileenObjectCollision(EileenWork *eil)
{
    sgVec4 v;
    float r;

    if (eil->out_of_scene) return;
    if (eil->hit_status != EIL_HIT_HENRY_BODY) return;
    if (eil->action != EIL_ACTION_PUSHED) {
        sgVector3Scale(v, eil->pl_dir, -1.5f);
        if (eil->last_speed != 0.0f) sgVector3Add(v, v, eil->move_dir);
        sgVector3Normalize(eil->move_dir, v);
        eil->speed = 0.5f;
    }
    sgVector3Sub(v, eil->local_pos, eil->pl_pos);
    r = METER(0.4f) - sgVector3Length(v);
    if (r > 0.0f) {
        r *= 0.9f;
        sgVector3Scale(v, eil->pl_dir, r);
        PlayerUIMoveByPush(v);
    }
}

// XBOX 0x0004fce0 PC 0x00449a10
static void EileenDestruct(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sfCharacter *chara;

    EilAnimeQuit(eil);
    EileenEventTalkCancel(eil);
    chara = eil->chara;
    sfCldObjectDestruct(eil->cld_object);
    sfCharacterDestruct(chara);
    eileen_obj = 0;
    EileenWeaponDelete();
}

/* Makes her object, in its first frame. She stands with Henry, lies on the floor if her life is used up, or is still in the scene where he left her
   (out_of_scene). */
// XBOX 0x00050d50 PC 0x0044abb0
static void EileenConstruct(sfObj *obj)
{
    EileenWork *eil;

    if (obj->step != EIL_ACTION_NONE) return;
    eileen_obj = obj;
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(EileenWork));
    if (!obj->work_pt0) {
        sfObjDestruct(obj);
        return;
    }
    sfObjSetDestructor(obj, EileenDestruct);
    GameObjConstruct(obj, GAME_OBJ_TYPE_EFFECT);
    eil = EIL_WORK(obj);
    EileenInit(eil);
    GameObjEntryCharacter(obj, eil->chara);
    GameObjSetPreRenderFunc(obj, EilDrawPre);
    GameObjSetPostRenderFunc(obj, EilDrawPost);

    if (eil->scene_no != gamew.scene) {
        /* her place, given in the coordinates of her own scene, is needed in those of this one */
        sgVec4 pl_pos, eil_pos, offset;
        sfCharacter *chara = eil->chara;
        EileenSaveData *eil_save = EileenSaveDataGet();

        sgVectorCopy(pl_pos, player_ext_info[0].pos);
        GameGetSceneOffset(offset, gamew.stage, gamew.scene);
        sgVector3Add(pl_pos, pl_pos, offset);
        eil->out_of_scene = 1;
        sgVectorCopy(eil->global_target, pl_pos);
        sgVectorCopy(eil_pos, eil_save->position);
        GameGetSceneOffset(offset, gamew.stage, eil->scene_no);
        sgVector3Add(eil_pos, eil_pos, offset);
        GameGetSceneOffset(offset, gamew.stage, gamew.scene);
        sgVector3Sub(eil_pos, eil_pos, offset);
        sfCharacterSetTrans(chara, eil_pos);
        StepChange(obj, EIL_ACTION_WAIT);
    } else {
        EileenSaveDataGet();
        if (*eil->life < 1.0f) {
            StepChange(obj, EIL_ACTION_DOWN);
            eil->down_at_first = 1;
        } else {
            StepChange(obj, EIL_ACTION_WAIT);
        }
    }
    eil->action_mask = 0;
    UpdatePlayerInfo(eil);
}

/* The function of her object: one frame of Eileen. The order counts: what touches her and the enemy must be known before she thinks, and
   EileenThink before the action. A hit that comes from the action's own weapon is tested after all objects have run (EnemyBattleExecute). */
// XBOX 0x00050f20 PC 0x0044ade0
void Eileen(sfObj *obj)
{
    EileenWork *eil;

    if (obj->step == EIL_ACTION_NONE) EileenConstruct(obj);
    eil = EIL_WORK(obj);
    EileenFirst(eil);
    EileenAnalize(eil);
    if (!eil->out_of_scene) {
        EileenCldCheck(eil);
        EilBattleHitProcess(eil);
        EilBattleEnemyAnalize(eil);
    }
    EileenEventCheck(eil);
    EileenEventProcess(eil);
    EileenThink(eil);

    if (!eil->action_mask && eil->next_action && eil->action != EIL_ACTION_HENRY_DEAD) StepChange(obj, eil->next_action);
    switch (obj->step) {
    case EIL_ACTION_ANIME_TEST: EilAnimeTest(obj); break;
    case EIL_ACTION_WAIT: EilWait(obj); break;
    case EIL_ACTION_RUN_STOP: EilRunStop(obj); break;
    case EIL_ACTION_FOLLOW: EilFollow(obj); break;
    case EIL_ACTION_TARGETING_MOVE: EilTargetingMove(obj); break;
    case EIL_ACTION_SLIDE_MOVE: EilSlideMove(obj); break;
    case EIL_ACTION_TURN: EilTurn(obj); break;
    case EIL_ACTION_STAND_BY: EilStandBy(obj); break;
    case EIL_ACTION_DAMAGE: EilDamage(obj); break;
    case EIL_ACTION_PUSHED: EilPushed(obj); break;
    case EIL_ACTION_BREATH: EilBreath(obj); break;
    case EIL_ACTION_EQUIP: EilEquip(obj); break;
    case EIL_ACTION_ATTACK: EilAttack(obj); break;
    case EIL_ACTION_MIDDLE_ATTACK: EilMiddleAttack(obj); break;
    case EIL_ACTION_LOWER_ATTACK: EilLowerAttack(obj); break;
    case EIL_ACTION_GUN_ATTACK: EilGunAttack(obj); break;
    case EIL_ACTION_ATTACK_SPECIAL: EilAttackSpecial(obj); break;
    case EIL_ACTION_ATTACK_FINISH: EilAttackFinish(obj); break;
    case EIL_ACTION_TALK: EilTalk(obj); break;
    case EIL_ACTION_INSANE: EilInsane(obj); break;
    case EIL_ACTION_DOWN: EilDown(obj); break;
    case EIL_ACTION_HENRY_DEAD: EilHenryDead(obj); break;
    }

    eil->action = obj->step;
    if (eil->step_counter) eil->step_counter--;
    if (!eil->attacking_on) EileenWeaponHitDelete();
    EilFaceMovement(eil);
    EileenEventTalk(eil);
    EileenObjectCollision(eil);
    EileenMove(eil);
    EileenAnime(eil);
    EileenSound(eil);
    UpdatePlayerInfo(eil);
}

/* ---------------------------------------------------------------- the last fight */

/* ORDER: fill gaps in memory; what the game has there is not known. The function is never called: it keeps the compiler from dropping them. The
   numbers in the names are the PC's places */
static int unused_fce6a4_j, unused_fce6ac;

static void unused_eileen(void) { unused_fce6a4_j = unused_fce6ac = 0; }

/* One step after the other she walks toward the machine that will kill her, and rests after each. How fast, and how long she rests, comes from
   moving_ratio: it begins as 1 less the curse on her (EileenLast), so without a curse she rests for 11 seconds, with the most there can be (0.95) for
   about two, and she walks nearly twice as fast. Near the end it falls down to -20: then she does not rest any more. Here wait_type is 1 when she has
   rested in this step. */
// XBOX 0x0004fd30 PC 0x00449a60
static void EilFollow_LAST(sfObj *obj)
{
    /* ORDER: these three, with the two unused ones above between them */
    static float accel_speed;
    static float max_speed;
    static int stop_timer;
    EileenWork *eil = EIL_WORK(obj);
    sgVec4 v;
    sgAnime *anm;
    float r, sp, speed_ratio;
    int frame;

    eil->limping = 0;
    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->action_mask = 0;
        eil->speed = 0.0f;
        sgVectorCopy(eil->move_dir, eil->body_dir);
        obj->step_s++;
        /* fall through */
    case FOLLOW_LAST_ANIME:
        EilAnimeSetLink(eil, EIL_ANIME_WAIT, EIL_ANIME_WALK);
        eil->timer = 0;
        eil->wait_type = 0;
        eil->anm_ratio = 1.0f;
        obj->step_s++;
        /* fall through */
    case FOLLOW_LAST_WALK:
        r = eil->moving_ratio;
        accel_speed = 0.01f + 0.01f * (1.0f - r);
        max_speed = 0.5f + 0.5f * (1.0f - r);
        stop_timer = ftoi(40.0f + 300.0f * r);

        sgVectorCopy(v, eil->target_dir);
        sgVector3Normalize(eil->move_dir, v);
        sgVectorCopy(eil->body_dir, eil->move_dir);
        anm = EilGetTargetAnime(eil);
        frame = sgAnimeCurrentFrame(anm);
        speed_ratio = eil->speed_ratio;
        speed_ratio += accel_speed;
        if (frame < 5) {
            eil->wait_type = 0;
            eil->timer = stop_timer;
        }
        if (frame >= 8 && eil->wait_type == 0) obj->step_s = FOLLOW_LAST_REST;         /* the step is taken */

        eil->speed_ratio = sgMathClampF(speed_ratio, 0.0f, max_speed);
        anm = EilGetAnime(eil);
        sp = eil->speed_ratio;
        sgAnimeSetPlaySpeedRatio(anm, sp);
        eil->speed = 6.4f * sp;
        eil->anm_ratio += 0.1f;
        if (eil->anm_ratio > 1.0f) eil->anm_ratio = 1.0f;
        break;
    case FOLLOW_LAST_REST:
        anm = EilGetAnime(eil);
        sgAnimeSetPlaySpeedRatio(anm, 0.0f);
        eil->anm_ratio -= 0.05f;
        if (eil->anm_ratio < 0.0f) eil->anm_ratio = 0.0f;
        sp = eil->last_speed - 6.0f * 0.05f;
        if (sp < 0.0f) sp = 0.0f;
        eil->speed = sp;
        eil->timer--;
        if (eil->timer < 0) {
            sgAnimeSetCurrentFrame(anm, 0);
            eil->speed_ratio = 0.0f;
            eil->wait_type = 1;
            obj->step_s = FOLLOW_LAST_WALK;
        }
        break;
    }
}

/* the steps of EileenLast (sfObj.step) */
#define LAST_BEGIN              EIL_ACTION_WAIT /* 1: EileenConstruct has begun this action */
#define LAST_WAIT               2
#define LAST_WALK               3
#define LAST_FALL               4               /* into the machine, in two steps of its own (step_s) */
#define LAST_GONE               5
#define LAST_FALL_DOWN          1               /* step_s: until the animation ends */

/* The function of her object in the last fight. She waits for 10 seconds, then walks from z 2800 toward 0; at 650 it is too late: the flag for the
   ending is set, she falls in and is gone. Nothing here lets her stop. The curse she has is what Henry's treatment has made of her
   (curse_value_base), whatever it was before.
   obj->step counts otherwise than in Eileen(): see LAST_... */
// XBOX 0x00051250 PC 0x0044b110
static void EileenLast(sfObj *obj)
{
    static sgVec4 first_position = { 0.0f, -307.0f, 2800.0f, 1.0f };
    static sgVec4 first_direction = { 0.0f, 0.0f, -1.0f, 0.0f };
    EileenWork *eil = EIL_WORK(obj);
    sgVec4 v;

    if (obj->step == EIL_ACTION_NONE) {
        EileenConstruct(obj);
        eil = EIL_WORK(obj);
        sfCharacterSetTrans(eil->chara, first_position);
        sgVectorCopy(eil->body_dir, first_direction);
        eil->out_of_scene = 0;
        eil->stage_no = gamew.stage;
        eil->scene_no = gamew.scene;
        eil->curse_value_current = eil->curse_value = eil->curse_value_base;
        EileenSaveDataGet()->cursed_ratio = eil->curse_value_base;
        gamew.eileen_status = EILEEN_STATUS_WITH_HENRY;
    }
    EileenFirst(eil);
    EileenAnalize(eil);
    FaceToNone(eil);
    sgVectorCopy(eil->target_dir, eil->body_dir);
    switch (obj->step) {
    case LAST_BEGIN:
        eil->moving_ratio = 1.0f - eil->curse_value;
        eil->timer = 300;
        obj->step++;
        /* fall through */
    case LAST_WAIT:
        eil->action_frames = 5.0f;
        EilWait(obj);
        if (eil->timer-- < 0) {
            obj->step_s = EIL_STEP_BEGIN;
            obj->step++;
        }
        break;
    case LAST_WALK:
        EilFollow_LAST(obj);
        if (eil->local_pos[2] < 920.0f) {
            eil->moving_ratio -= 0.2f;
            eil->moving_ratio = sgMathClampF(eil->moving_ratio, -20.0f, 1.0f);
        }
        if (eil->local_pos[2] < 650.0f) {
            EileenEventLastBattleDeadSet();
            EilSd(eil, EIL_SD_LAST_FALL);
            obj->step_s = EIL_STEP_BEGIN;
            obj->step++;
        }
        break;
    case LAST_FALL:
        switch (obj->step_s) {
        case EIL_STEP_BEGIN:
            EilAnimeSet(eil, EIL_ANIME_DOWN);
            obj->step_s++;
            break;
        case LAST_FALL_DOWN:
            if (eil->anime_end) {
                sfCharacterSetDrawOff(eil->chara, 1);
                obj->step_s = EIL_STEP_BEGIN;
                obj->step++;
            }
            break;
        }
        EilGetPos(eil, v);
        v[1] += 10.0f;
        sfCharacterSetTrans(eil->chara, v);
        break;
    case LAST_GONE:
        return;
    }
    EilAnimeSetToeControlOff(eil);
    EilFaceMovement(eil);
    if (obj->step < LAST_FALL) EileenMove(eil);
    EileenAnime(eil);
    EileenSound(eil);
}

// XBOX 0x00051500 PC 0x0044b3b0
void EileenLastSet(sfObj *obj)
{
    sfObj *optr = sfObjAllocate();

    if (optr) {
        sfObjConstruct(optr, EileenLast);
        GameObjDestruct(obj);
    }
}

/* The function of an Eileen who only stands there, while the water prison is seen through a hole (EileenEventMZPeepStandSet). */
// XBOX 0x00051520 PC 0x0044b3d0
void EileenStand(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);

    if (obj->step == EIL_ACTION_NONE) {
        EileenConstruct(obj);
        eil = EIL_WORK(obj);
    }
    FaceToNone(eil);
    switch (obj->step) {
    case EIL_ACTION_WAIT:
        eil->action_frames = 5.0f;
        EilWait(obj);
        break;
    }
    EilAnimeSetToeControlOff(eil);
    EilFaceMovement(eil);
    EileenAnime(eil);
}

// XBOX 0x00050000 PC 0x00449d40
sfObj *EileenObj(void)
{
    return eileen_obj;
}

// XBOX 0x00050010 PC 0x00449d50
void EilGetPos(EileenWork *eil, float *v)
{
    sfCharacter *chara = eil->chara;

    sgVectorCopy(v, sfCharacterTrans(chara));
}

// XBOX 0x00050030 PC 0x00449d80
void EilGetGlobalPos(EileenWork *eil, float *v)
{
    sgVectorCopy(v, eil->global_pos);
}

// XBOX 0x00050050 PC 0x00449da0
void EilGetRot(EileenWork *eil, float *q)
{
    sfCharacter *chara = eil->chara;

    sgVectorCopy(q, sfCharacterRot(chara));
}

// XBOX 0x00051590 PC 0x0044b440
int EileenStayStage(void)
{
    sfObj *obj = EileenObj();
    EileenSaveData *save_data = EileenSaveDataGet();

    if (EileenExistence() == EILEEN_IS_HERE) {
        if (EIL_WORK(obj)) return EIL_WORK(obj)->stage_no;
    }
    return save_data->stay_stage;
}

// XBOX 0x000515e0 PC 0x0044b490
int EileenStayScene(void)
{
    sfObj *obj = EileenObj();
    EileenSaveData *save_data = EileenSaveDataGet();

    if (EileenExistence() == EILEEN_IS_HERE) {
        if (EIL_WORK(obj)) return EIL_WORK(obj)->scene_no;
    }
    return save_data->stay_scene;
}

// XBOX 0x00051630 PC 0x0044b4e0
void EileenGetPos(float *v)
{
    sfObj *obj = EileenObj();
    EileenSaveData *save_data = EileenSaveDataGet();
    EileenWork *eil;

    if (EileenExistence() == EILEEN_IS_HERE) {
        eil = EIL_WORK(obj);
        sgVectorCopy(v, eil->local_pos);
    } else {
        sgVectorCopy(v, save_data->position);
    }
}

/* BUG (original): while she is elsewhere it gives her place instead of her rotation. Only the map asks then (misc_map.c): if she has no object in
   this scene, her arrow on it points in a wrong direction. */
// XBOX 0x00051690 PC 0x0044b540
void EileenGetRot(float *q)
{
    sfObj *obj = EileenObj();
    EileenSaveData *save_data = EileenSaveDataGet();
    EileenWork *eil;

    if (EileenExistence() == EILEEN_IS_HERE) {
        eil = EIL_WORK(obj);
        sgVectorCopy(q, sfCharacterRot(eil->chara));
    } else {
        sgVectorCopy(q, save_data->position);
    }
}

// XBOX 0x00050070 PC 0x00449dd0
int EileenExistence(void)
{
    sfObj *obj = EileenObj();
    EileenWork *eil;

    if (gamew.eileen_status == EILEEN_STATUS_NONE) return EILEEN_IS_NOWHERE;
    if (!obj) return EILEEN_IS_ELSEWHERE;
    eil = EIL_WORK(obj);
    if (!eil) return EILEEN_IS_ELSEWHERE;
    if (eil->out_of_scene) return EILEEN_IS_ELSEWHERE;
    return EILEEN_IS_HERE;
}

/* Puts her into this scene. If she is not in the game yet she comes into it now, with Henry. */
// XBOX 0x00051700 PC 0x0044b5b0
void EileenCall(void)
{
    sfObj *optr;

    if (!eileen_obj) {
        optr = sfObjAllocate();
        sfObjConstruct(optr, Eileen);
        eileen_obj = optr;
    }
    if (gamew.eileen_status == EILEEN_STATUS_NONE) {
        EileenSaveDataInit();
        EileenEventStaticInit();
    }
    if (gamew.eileen_status == EILEEN_STATUS_NONE) gamew.eileen_status = EILEEN_STATUS_WITH_HENRY;
}

/* She leaves the game. What she has suffered and said is kept, her weapon is not. */
// XBOX 0x00051750 PC 0x0044b600
void EileenDelete(void)
{
    EileenSaveData *save_data = EileenSaveDataGet();

    if (eileen_obj) {
        EileenSceneEnd();
        GameObjDestruct(eileen_obj);
        eileen_obj = 0;
    }
    gamew.eileen_status = EILEEN_STATUS_NONE;
    save_data->arms_type = EIL_ARMS_NONE;
}

// XBOX 0x000500b0 PC 0x00449e10
void EileenSetAlone(void)
{
    sfObj *eil_obj = EileenObj();

    if (gamew.eileen_status == EILEEN_STATUS_NONE) return;
    gamew.eileen_status = EILEEN_STATUS_ALONE;
    if (eil_obj) {
        if (EIL_WORK(eil_obj)) EIL_WORK(eil_obj)->status_when_end = EIL_END_STAYS;
    }
}

// XBOX 0x000500e0 PC 0x00449e40
void EileenSetWithHenry(void)
{
    sfObj *eil_obj = EileenObj();

    if (gamew.eileen_status == EILEEN_STATUS_NONE) return;
    gamew.eileen_status = EILEEN_STATUS_WITH_HENRY;
    if (eil_obj) {
        if (EIL_WORK(eil_obj)) EIL_WORK(eil_obj)->status_when_end = EIL_END_COMES;
    }
}

/* Puts her at pos (in the coordinates of that scene), facing rot, a quaternion. If it is this scene she is there at once. It counts as a change of
   scene, with all that EileenSceneEnd and EileenSceneStart do. If she was in Henry's scene she counts as alone afterwards. */
// XBOX 0x00051890 PC 0x0044b750
void EileenWarp(int stage, int scene, float *pos, float *rot)
{
    EileenSaveData *eil_save;

    if (gamew.eileen_status == EILEEN_STATUS_NONE) return;
    eil_save = EileenSaveDataGet();
    if (eileen_obj) {
        EileenSceneEnd();
        GameObjDestruct(eileen_obj);
        eileen_obj = 0;
        gamew.eileen_status = EILEEN_STATUS_ALONE;
    }
    eil_save->stay_stage = stage;
    eil_save->stay_scene = scene;
    sgVectorCopy(eil_save->position, pos);
    sgVectorCopy(eil_save->rotation, rot);
    EileenSceneStart();
}

// XBOX 0x00050110 PC 0x00449e70
void EileenMoveByForceV(float *dir, float per_sec)
{
    sfObj *eil_obj = EileenObj();
    EileenWork *eil;
    sgVec4 move_dir;
    float speed;

    if (!eil_obj) return;
    eil = EIL_WORK(eil_obj);
    if (!eil) return;
    sgVector3Normalize(move_dir, dir);
    speed = per_sec * sfSysEnvSPF();
    EilMoveAddtional(eil, move_dir, speed);
}

/* A scene begins: is she in it? She is, if she comes with Henry, if she was left here, or if a way without a door joins her scene to this one: then
   she sets out after him (out_of_scene). Each new scene also changes her life: enemies she was left with cost her 5 or 10 (not more than leaves
   her half a point), else she gets 1 back. */
// XBOX 0x00051790 PC 0x0044b640
void EileenSceneStart(void)
{
    static sgVec4 bd28_pos = { -345.0f, 0.0f, -1533.0f, 1.0f };
    EileenSaveData *eil_save = EileenSaveDataGet();
    int n;

    if (gamew.eileen_status == EILEEN_STATUS_NONE) return;
    n = eil_save->left_with_enemy_status;
    if (n == EIL_DANGER_SOME) EileenBattleSetDamageForce(5.0f);
    else if (n == EIL_DANGER_GREAT) EileenBattleSetDamageForce(10.0f);
    else EileenBattleSetRecoverForce(1.0f);
    if (gamew.eileen_status == EILEEN_STATUS_WITH_HENRY) {
        EileenCall();
        return;
    }
    if (eil_save->stay_stage != gamew.stage) return;

    if (eil_save->stay_stage == GAME_STAGE_SUBWAY) {
        /* the train has moved: another scene stands in for the station now */
        if (eil_save->stay_scene == SCENE_SB14_TRAIN && gamew.scene == SCENE_SB22_TRAIN_MOVED) eil_save->stay_scene = SCENE_SB22_TRAIN_MOVED;
        /* from the turnstiles she follows only if a way was found when he left (EileenSceneEnd) */
        if (eil_save->stay_scene == SCENE_SB20_TURNSTILES_LATE && gamew.scene != SCENE_SB20_TURNSTILES_LATE) {
            if (!EileenSaveGlobalPathEnable()) return;
        }
    }
    if (eil_save->stay_stage == GAME_STAGE_BUILDING) {
        if (eil_save->stay_scene == 23 && gamew.scene == 28) {          /* 28 stands in for 23: it has the same two doors */
            eil_save->stay_scene = 28;
            sgVectorCopy(eil_save->position, bd28_pos);
        }
    }
    if (eil_save->stay_scene == gamew.scene) {
        EileenCall();
        return;
    }
    if (EilPathCheckSceneConnection(gamew.stage, eil_save->stay_scene, gamew.scene)) EileenCall();
}

/* Henry leaves the scene: does she come along? As a rule she does if she is within 4 m of him, and not more than 2 m higher or lower. Some scenes
   have rules of their own, below; what an event has settled (EileenSetAlone, EileenSetWithHenry) overrules all of them. Then everything that lasts is
   written to EileenSaveData. */
// XBOX 0x00050160 PC 0x00449ec0
void EileenSceneEnd(void)
{
    EileenSaveData *eil_save = EileenSaveDataGet();
    sfObj *eil_obj = EileenObj();
    EileenWork *eil;
    int stage = gamew.stage;
    int scene = gamew.scene;
    int next_scene = gamew.next_scene;
    float r;
    sgVec4 v;
    int ret;

    if (gamew.eileen_status == EILEEN_STATUS_NONE) return;

    /* for the curse (CalcCurseBaseValue) */
    eil_save->scene_change_count++;
    if (eil_save->left_with_enemy_status) eil_save->left_with_enemy_count += eil_save->left_with_enemy_status;
    if (!eil_obj) return;
    eil = EIL_WORK(eil_obj);
    if (!eil) return;
    eil_save->scene_change_with_eileen_count++;

    r = sgMathAbsF(eil->local_pos[1] - eil->pl_pos[1]);
    if (eil->distance_to_henry < WITH_HENRY_DISTANCE && r < METER(2.0f)) gamew.eileen_status = EILEEN_STATUS_WITH_HENRY;
    else gamew.eileen_status = EILEEN_STATUS_ALONE;
    if (eil->out_of_scene) gamew.eileen_status = EILEEN_STATUS_ALONE;
    EilPathUpdateGlobalPathStart(eil);          /* from where she would follow him */

    if (stage == GAME_STAGE_SUBWAY) {
        if (scene == SCENE_SB13_ESCALATOR) gamew.eileen_status = EILEEN_STATUS_WITH_HENRY;
        if (next_scene == 24) gamew.eileen_status = EILEEN_STATUS_ALONE;        /* why is not known */
        /* if she cannot walk to him she stays, and does not follow later either: the turnstiles divide this scene */
        if (scene == SCENE_SB20_TURNSTILES_LATE) {
            eil->path_search_status = EIL_PATH_NONE;
            EilPathSearchRequest(eil);
            ret = EilPathSearch(eil, eil->pl_pos, v);
            if (ret < 0) {
                gamew.eileen_status = EILEEN_STATUS_ALONE;
                eil->global_target_status = EIL_GLOBAL_NONE;
            }
        }
    } else if (stage == GAME_STAGE_BUILDING) {
        if (scene == SCENE_BD12_LIFTS) {        /* only if no wall stands between them */
            if (EilCheckHurdle(eil, eil->pl_pos)) gamew.eileen_status = EILEEN_STATUS_ALONE;
            else gamew.eileen_status = EILEEN_STATUS_WITH_HENRY;
        }
    } else if (stage == GAME_STAGE_HOSPITAL) {
        if (scene == 33) gamew.eileen_status = EILEEN_STATUS_WITH_HENRY;        /* why is not known */
    }

    if (eil->status_when_end == EIL_END_STAYS) gamew.eileen_status = EILEEN_STATUS_ALONE;
    if (eil->status_when_end == EIL_END_COMES) gamew.eileen_status = EILEEN_STATUS_WITH_HENRY;

    if (gamew.eileen_status == EILEEN_STATUS_ALONE) eil_save->left_with_enemy_status = EilBattleSceneLeftEnemyCheck(eil);
    else eil_save->left_with_enemy_status = EIL_DANGER_NONE;
    if (eil->status_when_end == EIL_END_SAFE) eil_save->left_with_enemy_status = EIL_DANGER_NONE;
    EileenSaveDataFromWork(eil);
}

// XBOX 0x00050330 PC 0x0044a0a0
int EileenIsWithHenry(void)
{
    sfObj *eil_obj = EileenObj();

    if (!eil_obj) return 0;
    if (!EIL_WORK(eil_obj)) return 0;
    if (gamew.stage == GAME_STAGE_LAST) return 0;
    if (EIL_WORK(eil_obj)->out_of_scene) return 0;
    return EIL_WORK(eil_obj)->distance_to_henry < WITH_HENRY_DISTANCE;
}

/* While a demo runs only its own objects run and are drawn: so that she stays to be seen, she counts as one of them. */
// XBOX 0x00050370 PC 0x0044a0f0
void EileenDemoDisplayOn(void)
{
    sfObj *eil_obj = EileenObj();

    if (eil_obj) sfObjSetThread(eil_obj, GAME_THREAD_DEMO);
}

// XBOX 0x00050390 PC 0x0044a110
void EileenDemoDisplayOff(void)
{
    sfObj *eil_obj = EileenObj();

    if (eil_obj) sfObjSetThread(eil_obj, GAME_THREAD_ETC);
}

// XBOX 0x000503b0 PC 0x0044a130
EileenArmsTypeNo EileenCurrentEquipArms(void)
{
    sfObj *eil_obj = EileenObj();
    EileenWork *eil;
    EileenArmsTypeNo arms = EileenSaveDataGet()->arms_type;

    if (eil_obj) {
        eil = EIL_WORK(eil_obj);
        if (eil) arms = eil->weapon_type;
    }
    return arms;
}

// XBOX 0x000503e0 PC 0x0044a160
void EileenCommandEquipArms(EileenArmsTypeNo eileen_arms_type)
{
    sfObj *eil_obj = EileenObj();
    EileenWork *eil;

    if (!eil_obj) return;
    eil = EIL_WORK(eil_obj);
    eil->weapon_to_equip = eileen_arms_type;
    EilCommand(eil, EIL_COMMAND_EQUIP);
}

// XBOX 0x00050410 PC 0x0044a190
int EileenCommandGo(float *pos)
{
    sfObj *eil_obj = EileenObj();
    EileenWork *eil;

    if (!eil_obj) return 1;
    eil = EIL_WORK(eil_obj);
    sgVectorCopy(eil->go_target, pos);
    EilCommand(eil, EIL_COMMAND_GO);
    return 1;
}

// XBOX 0x00050450 PC 0x0044a1e0
int EileenCommandGoResult(void)
{
    sfObj *eil_obj = EileenObj();
    EileenWork *eil;

    if (!eil_obj) return -1;
    eil = EIL_WORK(eil_obj);
    if (EilCommandStatus(eil, EIL_COMMAND_GO) == EIL_COMMAND_STATUS_END) return 1;
    if (EilCommandStatus(eil, EIL_COMMAND_GO) == -1) return -1;     /* never: no status is -1 */
    return 0;
}

// XBOX 0x00050490 PC 0x0044a220
int EileenCommandTurn(float *pos)
{
    sfObj *eil_obj = EileenObj();
    EileenWork *eil;

    if (!eil_obj) return 1;
    if (EilCommandStatus(EIL_WORK(eil_obj), EIL_COMMAND_TURN) == EIL_COMMAND_STATUS_ON) return 0;
    eil = EIL_WORK(eil_obj);
    sgVectorCopy(eil->turn_target, pos);
    EilCommand(eil, EIL_COMMAND_TURN);
    return 1;
}

// XBOX 0x000504e0 PC 0x0044a280
int EileenCommandTurnResult(void)
{
    sfObj *eil_obj = EileenObj();
    EileenWork *eil;

    if (!eil_obj) return -1;
    eil = EIL_WORK(eil_obj);
    if (EilCommandStatus(eil, EIL_COMMAND_TURN) == EIL_COMMAND_STATUS_END) return 1;
    if (EilCommandStatus(eil, EIL_COMMAND_TURN) == -1) return -1;   /* never: no status is -1 */
    return 0;
}

// XBOX 0x00050520 PC 0x0044a2c0
int EileenCommandTalk(int motion_no)
{
    sfObj *eil_obj = EileenObj();
    EileenWork *eil;

    if (!eil_obj) return 1;
    eil = EIL_WORK(eil_obj);
    EilCommand(eil, EIL_COMMAND_TALK);
    eil->talk_motion = motion_no;
    return 1;
}

// XBOX 0x00050550 PC 0x0044a2f0
void EileenCommandTalkStop(void)
{
    sfObj *eil_obj = EileenObj();

    if (!eil_obj) return;
    EilCommandQuit(EIL_WORK(eil_obj), EIL_COMMAND_TALK);
}

// XBOX 0x00050570 PC 0x0044a310
void EileenCommandInsane(int itype)
{
    sfObj *eil_obj = EileenObj();
    EileenWork *eil;

    if (!eil_obj) return;
    eil = EIL_WORK(eil_obj);
    EilCommand(eil, EIL_COMMAND_INSANE);
    eil->insane_type = itype;
}

// XBOX 0x000505a0 PC 0x0044a340
void EileenCommandInsaneStop(void)
{
    sfObj *eil_obj = EileenObj();

    if (!eil_obj) return;
    EilCommandQuit(EIL_WORK(eil_obj), EIL_COMMAND_INSANE);
}

// XBOX 0x000505c0 PC 0x0044a360
void EileenCommandTurnFace(float *pos)
{
    sfObj *eil_obj = EileenObj();
    EileenWork *eil;

    if (!eil_obj) return;
    eil = EIL_WORK(eil_obj);
    if (pos) {
        sgVectorCopy(eil->watch_target, pos);
        EilCommand(eil, EIL_COMMAND_TURN_FACE);
    } else {
        EilCommandQuit(eil, EIL_COMMAND_TURN_FACE);
        FaceToNone(eil);
    }
}

/* ORDER: fills a gap in memory (0xbe4ff8; the number in the name is the PC's place); what the game has there is not known */
static int unused_fce6b8[2] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
