/* sh4/game/event/subway0/cynthia.c: Cynthia, who walks with Henry in the subway. She is a smaller Eileen (eileen.c): she has an EileenWork too
   and is moved, animated and heard by Eileen's functions, but she thinks for herself, does less and cannot fight. The event with which she joins
   Henry (74) is in ev_subway0_etc.c. */
#include "ev_subway0.h"
#include "sys_storage_mc.h"

/* her files; named after their use */
#define CYN_TEXTURE ARC(FILE_CYNL, 0)
#define CYN_MODEL ARC(FILE_CYNL, 1)
#define CYN_SHADOW ARC(FILE_CYNL, 2)
#define CYN_DRESS_TEXTURE ARC(FILE_CYBL, 0)     /* in her other dress */
#define CYN_DRESS_MODEL ARC(FILE_CYBL, 1)
#define CYN_DRESS_SHADOW ARC(FILE_CYBL, 2)
#define CYN_ANIME_WAIT ARC(FILE_CYNL_ANM, 0)
#define CYN_ANIME_WALK ARC(FILE_CYNL_ANM, 1)
#define CYN_ANIME_RUN ARC(FILE_CYNL_ANM, 2)
#define CYN_ANIME_WAIT_LONG ARC(FILE_CYNL_ANM, 3)
#define CYN_ANIME_DAMAGE_FRONT ARC(FILE_CYNL_ANM, 4)
#define CYN_ANIME_DAMAGE_BACK ARC(FILE_CYNL_ANM, 5)
#define CYN_ANIME_DRESS_STAND ARC(FILE_CYNL_ANM, 6)

/* what she can do (EileenWork.action, and sfObj.step): one function each. Named after the functions */
enum { CYN_ACTION_NONE, CYN_ACTION_FIRST_WALK, CYN_ACTION_WAIT, CYN_ACTION_TURN, CYN_ACTION_FOLLOW, CYN_ACTION_PUSHED, CYN_ACTION_DAMAGE };
/* sfObj.step_s of each action, after EIL_STEP_BEGIN (eileen.h) */
#define CYN_FIRST_WALK_GO 1
#define CYN_WAIT_STAND 1
#define CYN_WAIT_LONG 2                         /* now and then another animation, once */
#define CYN_TURN_GO 1
#define CYN_TURN_END 2
#define CYN_FOLLOW_GO 1
#define CYN_PUSHED_BACK_START 1                 /* Henry walks into her from the front; she goes backwards */
#define CYN_PUSHED_AHEAD_START 2                /* from behind; she goes forwards */
#define CYN_PUSHED_GO 3
#define CYN_DAMAGE_REEL 1
#define CYN_DAMAGE_END 2
#define CYN_PUSHED_BACK 1                       /* EileenWork.breath_type, which here says which way she is pushed */
#define CYN_PUSHED_AHEAD 2
#define CYN_STANDING_BEGIN 0                    /* sfObj.step of CynthiaStanding */
#define CYN_STANDING_STAY 1

#define CYN_SE_DAMAGE 40131

static sfObj *cynthia_obj;
static CynthiaWork cyn_work;

/* the program has it only inside Cynthia() */
static void CynthiaSaveStatus(EileenWork *eil) { EileenSaveDataFromWork(eil); }

/* goes over to the animation in sec seconds */
// XBOX 0x000ee7c0 PC 0x004eb710
static void CynAnimeSetDelay(EileenWork *eil, void *anm_data, float sec)
{
    sfAnimeControl *anm_ctrl = eil->anm_ctrl;

    if (!anm_data) return;
    eil->anm_slot = sfAnimeControlDelay(anm_ctrl, anm_data, sec);
    eil->anime_mixer_using = 0;
    eil->anime_end = 0;
}

/* a mix of the two: EileenWork.anm_ratio */
// XBOX 0x000ee7f0 PC 0x004eb740
static void CynAnimeSetMixer(EileenWork *eil, void *anm_data0, void *anm_data1)
{
    sfAnimeControl *anm_ctrl = eil->anm_ctrl;

    if (!anm_data0) return;
    if (!anm_data1) return;
    eil->anm_slot = sfAnimeControlLinkMix(anm_ctrl, anm_data0, anm_data1);
    sfAnimeControlSetDelay(anm_ctrl, 0.2f);
    eil->anime_mixer_using = 1;
    eil->anime_end = 0;
}

// XBOX 0x000ee830 PC 0x004eb780
static void StepChange(sfObj *obj, int new_step)
{
    if (obj->step != new_step) {
        obj->step = new_step;
        obj->step_s = EIL_STEP_BEGIN;
        EIL_WORK(obj)->action_mask = 1;
    }
}

// XBOX 0x000ee860 PC 0x004eb7b0
void CynthiaGameInit(void) { cynthia_obj = 0; }

// XBOX 0x000ee870 PC 0x004eb7c0
static void CynthiaInit(EileenWork *eil, CynthiaWork *cyn)
{
    sgAnime *anime;
    int with_henry = 0;

    eil->chara = &cyn->chara;
    eil->cld_object = &cyn->cld_object;
    eil->local_pos = cyn->local_pos;
    eil->life = &cyn->life;
    eil->life_max = &cyn->life_max;
    if (McGetCynthiaDress()) {
        sfCharacterConstruct(&cyn->chara, sfFileArcGetAddress(CYN_DRESS_MODEL), sfFileArcGetAddress(CYN_DRESS_TEXTURE));
        sfCharacterSetShadowModel(&cyn->chara, sfFileArcGetAddress(CYN_DRESS_SHADOW));
    } else {
        sfCharacterConstruct(&cyn->chara, sfFileArcGetAddress(CYN_MODEL), sfFileArcGetAddress(CYN_TEXTURE));
        sfCharacterSetShadowModel(&cyn->chara, sfFileArcGetAddress(CYN_SHADOW));
    }
    anime = sfCharacterAnime(&cyn->chara);
    sgAnimeSetPlayData(anime, sfFileArcGetAddress(CYN_ANIME_WAIT));
    sgAnimeUpdateAnimation(anime);
    EilAnimeInit(eil, sfFileArcGetAddress(CYN_ANIME_WAIT), EIL_SKELETON_CYNTHIA);
    EileenSaveDataToWork(eil);
    if (gamew.cynthia_status == CYNTHIA_STATUS_WITH_HENRY) {
        eil->scene_no = gamew.scene;
        with_henry = 1;
    }
    EilMoveInit(eil, with_henry);
    EilPathSearchInit(eil);
    sfCldObjectConstruct(eil->cld_object);
    sfCharacterCldObjectCreate(&cyn->chara, eil->cld_object);
    sfCldObjectUpdate(eil->cld_object);
    sfCldEntryObject(eil->cld_object);
    if (McGetCynthiaDress()) EileenBustMoveSet(eil->chara, EILEEN_BUST_EOL);
}

// XBOX 0x000ee9c0 PC 0x004eb920
static void CynthiaDestruct(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sfCharacter *chara;

    EilAnimeQuit(eil);
    chara = eil->chara;
    sfCldObjectDestruct(eil->cld_object);
    sfCharacterDestruct(chara);
    cynthia_obj = 0;
}

// XBOX 0x000eea00 PC 0x004eb960
static void CynthiaFirst(EileenWork *eil)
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
    eil->next_action = CYN_ACTION_NONE;
    eil->speed = 0.0f;
}

// XBOX 0x000eeaa0 PC 0x004eba80
static void CynthiaAnalize(EileenWork *eil)
{
    sgVec4 eil_pos, eil_rot, to_pl;
    float angle, r;

    sgVectorCopy(eil->pl_pos, player_ext_info[PLAYER_HENRY].pos);
    sgVectorCopy(eil->pl_rot, player_ext_info[PLAYER_HENRY].rot);
    EilGetPos(eil, eil_pos);
    EilGetRot(eil, eil_rot);
    sgVector3Sub(to_pl, eil->pl_pos, eil->local_pos);
    r = sgVector3NormalizeLen(eil->pl_dir, to_pl);
    eil->distance_to_henry_last = eil->distance_to_henry;
    eil->distance_to_henry = r;
    angle = AngleZXFromVertices(eil->body_dir, eil->pl_dir);
    eil->to_henry_angle_y = angle;
}

/* What touches her in this frame: hit_status becomes the one with the highest EIL_HIT_... number, so Henry's body goes before his attack. The attacks
   of enemies are not looked for. */
// XBOX 0x000eeb20 PC 0x004ebb50
static void CynthiaCldCheck(EileenWork *eil)
{
    sfCldObject *cld_object;
    int n_hits, i;
    sfCldPart *hit_part;
    int hit_kind, status;

    eil->hit_status = EIL_HIT_NONE;
    cld_object = eil->cld_object;
    sfCldObjectUpdate(cld_object);
    if (!sfCldTestObject(cld_object)) return;
    status = EIL_HIT_NONE;
    n_hits = sfCldTestResultNParts();
    for (i = 0; i < n_hits; i++) {
        hit_part = sfCldTestResultPart(i);
        if (!hit_part) break;
        hit_kind = sfCldPartKind(hit_part);
        if (hit_kind == CLD_KIND_PLAYER_BODY) status = EIL_HIT_HENRY_BODY;
        else if (hit_kind == CLD_KIND_PLAYER_WEAPON) status = EIL_HIT_HENRY_ATTACK;
        if (hit_kind & CLD_KIND_ENEMY_BODY) status = EIL_HIT_ENEMY_BODY;
        if (eil->hit_status < status) {
            eil->hit_status = status;
            sfCldPartGetCenter(hit_part, eil->hit_origin);
        }
    }
}

/* ---- what to do next: next_action. Later calls overrule earlier ones */

// XBOX 0x000eebb0 PC 0x004ebbe0
static void CynthiaThink_ToHenry(EileenWork *eil)
{
    sgVec4 move_dir, move_target;
    float r, angle;
    int path_result;

    sgVectorCopy(move_target, eil->pl_pos);
    sgVectorCopy(move_dir, eil->pl_dir);
    angle = eil->to_henry_angle_y;
    if (EilCheckHurdle(eil, eil->pl_pos)) {
        if (!eil->path_search_status) eil->path_search_status = EIL_PATH_SEARCH;
    } else {
        eil->path_search_status = EIL_PATH_NONE;
    }
    if (eil->path_search_status) {
        path_result = EilPathSearch(eil, eil->pl_pos, move_target);
        if (path_result == 0) {
            sgVector3Sub(move_dir, move_target, eil->local_pos);
            sgVector3Normalize(move_dir, move_dir);
            angle = AngleZXFromVertices(eil->body_dir, move_dir);
        } else if (path_result < 0) {
            eil->next_action = CYN_ACTION_WAIT;
            return;
        }
    }
    sgVectorCopy(eil->target_dir, move_dir);
    if (eil->battle_target) r = 700.0f;
    else r = 500.0f;
    if (eil->distance_to_henry > r || eil->path_search_status) eil->next_action = CYN_ACTION_FOLLOW;
    if (sgMathAbsF(angle) > PI / 2.0f) eil->next_action = CYN_ACTION_TURN;
}

/* in the first scene there are places where she does not follow him */
// XBOX 0x000eecf0 PC 0x004ebd70
static void CynthiaThink_ByScene(EileenWork *eil)
{
    sgVec4 pl_pos;
    int scene_no;

    scene_no = gamew.scene;
    if (scene_no == SCENE_SB01_ARRIVAL) {
        sgVectorCopy(pl_pos, player_ext_info[PLAYER_HENRY].pos);
        if (pl_pos[2] < -600.0f) {
            if (eil->next_action == CYN_ACTION_FOLLOW) eil->next_action = CYN_ACTION_WAIT;
        }
        if (pl_pos[0] < -4500.0f) {
            if (eil->next_action == CYN_ACTION_FOLLOW) eil->next_action = CYN_ACTION_WAIT;
        }
    }
}

static void CynthiaThink_Collision(EileenWork *eil)
{
    if (eil->hit_status == EIL_HIT_NONE) return;
    switch (eil->hit_status) {
    case EIL_HIT_HENRY_ATTACK:
    case EIL_HIT_ENEMY_ATTACK:                  /* never: CynthiaCldCheck does not set it */
        eil->next_action = CYN_ACTION_DAMAGE;
        break;
    case EIL_HIT_HENRY_BODY:
        eil->next_action = CYN_ACTION_PUSHED;
        break;
    }
}

// XBOX 0x000eed50 PC 0x004ebdc0
static void CynthiaThink(EileenWork *eil)
{
    eil->next_action = CYN_ACTION_NONE;
    if (gamew.cynthia_status == CYNTHIA_STATUS_NONE) {
        eil->next_action = CYN_ACTION_FIRST_WALK;
        return;
    }
    CynthiaThink_ToHenry(eil);
    CynthiaThink_ByScene(eil);
    CynthiaThink_Collision(eil);
    if (eil->action != CYN_ACTION_WAIT) {
        if (eil->action_mask) eil->next_action = CYN_ACTION_NONE;
    }
}

/* ---- the actions */

// XBOX 0x000eedc0 PC 0x004ebe30
static void CynWait(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgVec4 v;

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->action_mask = 0;
        eil->speed = 0.0f;
        CynAnimeSetDelay(eil, sfFileArcGetAddress(CYN_ANIME_WAIT), 1.0f);
        eil->speed = 0.0f;
        eil->timer = ftoi(60.0f + 1800.0f * sgMathRandF());
        obj->step_s++;
    /* fall through */
    case CYN_WAIT_STAND:
        if (!eil->battle_target) {
            EilAnimeSetTurnFace(eil, 1);
            sgVectorCopy(v, eil->pl_pos);
            v[1] -= FACE_HEIGHT;
            EilAnimeSetTurnFaceTarget(eil, v);
        } else {
            EilAnimeSetTurnFace(eil, 1);
            EilAnimeSetTurnFaceTarget(eil, eil->battle_target_center);
        }
        if (eil->timer-- < 0) {
            CynAnimeSetDelay(eil, sfFileArcGetAddress(CYN_ANIME_WAIT_LONG), 1.0f);
            obj->step_s++;
        }
        break;
    case CYN_WAIT_LONG:
        if (eil->anime_end) obj->step_s = EIL_STEP_BEGIN;
        break;
    }
}

/* straight ahead for four seconds */
// XBOX 0x000eef40 PC 0x004ebfb0
static void CynFirstWalk(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgVec4 v, q;

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->action_mask = 1;
        CynAnimeSetDelay(eil, sfFileArcGetAddress(CYN_ANIME_WALK), 0.3f);
        EilGetRot(eil, q);
        sgQuatMulVector(v, q, sg_vector_unit_z);
        sgVectorCopy(eil->body_dir, v);
        sgVectorCopy(eil->move_dir, eil->body_dir);
        eil->timer = 120;
        obj->step_s++;
    /* fall through */
    case CYN_FIRST_WALK_GO:
        EilAnimeSetTurnFace(eil, 0);
        sgVectorCopy(eil->move_dir, eil->body_dir);
        eil->speed = 6.0f;
        if (eil->timer-- < 0) StepChange(obj, CYN_ACTION_FOLLOW);
        break;
    }
}

// XBOX 0x000ef070 PC 0x004ec130
static void CynFollow(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgVec4 v, q;
    sgAnime *anm;
    float r, angle, speed_ratio;
    int slowdown = 0;

    if (!eil->battle_target) {
        EilAnimeSetTurnFace(eil, 1);
        sgVectorCopy(v, eil->pl_pos);
        v[1] -= FACE_HEIGHT;
        EilAnimeSetTurnFaceTarget(eil, v);
    } else {
        EilAnimeSetTurnFace(eil, 1);
        EilAnimeSetTurnFaceTarget(eil, eil->battle_target_center);
    }
    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->action_mask = 0;
        eil->speed = 0.0f;
        CynAnimeSetMixer(eil, sfFileArcGetAddress(CYN_ANIME_WALK), sfFileArcGetAddress(CYN_ANIME_WAIT));
        sgVectorCopy(eil->move_dir, eil->body_dir);
        eil->speed_ratio = 0.05f;
        obj->step_s++;
    /* fall through */
    case CYN_FOLLOW_GO:
        sgVectorCopy(v, eil->target_dir);
        angle = AngleZXFromVertices(eil->move_dir, v);
        if (sgMathAbsF(angle) > 0.05f) {
            angle = sgMathClampF(angle, -0.1f, 0.1f);
            sgQuatFromAxisAngle(q, sg_vector_unit_y, angle);
            sgQuatMulVector(v, q, eil->move_dir);
            if (sgMathAbsF(angle) > 0.03f) slowdown = 1;
        }
        sgVector3Normalize(eil->move_dir, v);
        sgVectorCopy(eil->body_dir, eil->move_dir);

        speed_ratio = eil->speed_ratio;
        if (eil->path_search_status || eil->battle_target) {
            speed_ratio += 0.05f;
        } else if (eil->distance_to_henry > 1000.0f) {
            speed_ratio += 0.02f;
        } else if (eil->distance_to_henry > 500.0f) {
            if (speed_ratio > 0.5f) speed_ratio -= 0.02f;
            if (speed_ratio < 0.4f) speed_ratio += 0.02f;
        } else {
            if (speed_ratio < 0.5f) speed_ratio += 0.01f;
            else if (eil->distance_to_henry < eil->distance_to_henry_last) speed_ratio -= 0.01f;
            else speed_ratio += 0.01f;
        }
        if (eil->hurdle_status) speed_ratio -= 0.1f;
        if (eil->slope_status) slowdown = 1;
        speed_ratio = sgMathClampF(speed_ratio, 0.0f, 1.5f);
        if (slowdown && speed_ratio > 0.5f) {
            speed_ratio *= 0.8f;
            eil->speed_ratio += sgMathClampF(speed_ratio - eil->speed_ratio, -0.2f, 0.2f);
        } else {
            eil->speed_ratio = speed_ratio;
        }

        r = eil->speed_ratio;
        anm = EilGetTargetAnime(eil);
        if (r < 0.5f) {                         /* walking, mixed with standing */
            sgAnimeSetPlayData(anm, sfFileArcGetAddress(CYN_ANIME_WAIT));
            r = sgMathClampF(2.0f * r, 0.0f, 1.0f);
            eil->speed = 6.0f * r;
            eil->anm_ratio = 1.0f - r;
        } else {                                /* walking, mixed with running */
            sgAnimeSetPlayData(anm, sfFileArcGetAddress(CYN_ANIME_RUN));
            r = sgMathClampF(r - 0.5f, 0.0f, 1.0f);
            eil->speed = 6.0f + 10.0f * r;
            eil->anm_ratio = r;
        }
        if (eil->battle_target) r = 700.0f;
        else r = 200.0f;
        if (eil->distance_to_henry < r) StepChange(obj, CYN_ACTION_WAIT);
        break;
    }
}

// XBOX 0x000ef570 PC 0x004ec610
static void CynTurn(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgAnime *anm;
    sfCharacter *chara = eil->chara;
    sgVec4 q;
    float turn_angle;
    sgVec4 v;

    EilAnimeSetTurnFace(eil, 1);
    sgVectorCopy(v, eil->pl_pos);
    v[1] -= FACE_HEIGHT;
    EilAnimeSetTurnFaceTarget(eil, v);
    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->action_mask = 1;
        eil->speed = 0.0f;
        turn_angle = AngleZXFromVertices(eil->body_dir, eil->target_dir);
        eil->max_angle_sp = 1.0f;
        CynAnimeSetMixer(eil, sfFileArcGetAddress(CYN_ANIME_WALK), sfFileArcGetAddress(CYN_ANIME_WAIT));
        eil->anm_ratio = 0.5f;
        anm = EilGetAnime(eil);
        sgAnimeSetPlaySpeedRatio(anm, 1.3f);
        eil->action_frames = 30.0f;
        eil->angle_speed = turn_angle / 30.0f;
        obj->step_s++;
    /* fall through */
    case CYN_TURN_GO:
        anm = EilGetAnime(eil);
        if (sgAnimeCurrentFrame(anm) > 15) eil->action_mask = 0;
        if (sgAnimeCurrentFrame(anm) > 30) {
            obj->step_s++;
            break;
        }
        turn_angle = AngleZXFromVertices(eil->body_dir, eil->target_dir);
        turn_angle /= eil->action_frames;
        if (eil->angle_speed < turn_angle) eil->angle_speed += 0.05f;
        if (eil->angle_speed > turn_angle) eil->angle_speed -= 0.05f;
        if (eil->angle_speed > 0.0f) {
            if (turn_angle < 0.0f) eil->angle_speed = 0.0f;
            if (eil->angle_speed > eil->max_angle_sp) eil->angle_speed = eil->max_angle_sp;
        }
        if (eil->angle_speed < 0.0f) {
            if (turn_angle > 0.0f) eil->angle_speed = 0.0f;
            if (eil->angle_speed < -eil->max_angle_sp) eil->angle_speed = -eil->max_angle_sp;
        }
        sgQuatFromAxisAngle(q, sg_vector_unit_y, eil->angle_speed);
        sgQuatMul(q, sfCharacterRot(chara), q);
        sgQuatMulVector(eil->body_dir, q, sg_vector_unit_z);
        sgVectorCopy(eil->move_dir, eil->body_dir);
        eil->action_frames -= 1.0f;
        if (eil->action_frames < 1.0f) eil->action_frames = 1.0f;
        break;
    case CYN_TURN_END:
        StepChange(obj, CYN_ACTION_WAIT);
        eil->action_mask = 0;
        break;
    }
}

/* Henry walks into her */
// XBOX 0x000ef840 PC 0x004ec910
static void CynPushed(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sgVec4 eil_pos, v;
    int hit_front;
    float r, sp;
    sgAnime *anm;

    EilGetPos(eil, eil_pos);
    sgVector3Sub(v, eil->local_pos, eil->pl_pos);
    v[1] = 0.0f;
    sgVector3Normalize(v, v);
    r = sgVector3Dot(v, eil->body_dir);
    if (r < 0.0f) hit_front = 1;
    else hit_front = 0;
    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->action_mask = 1;
        if (hit_front) obj->step_s = CYN_PUSHED_BACK_START;
        else obj->step_s = CYN_PUSHED_AHEAD_START;
        eil->timer = 15;
        CynPushed(obj);
        break;
    case CYN_PUSHED_BACK_START:
        CynAnimeSetDelay(eil, sfFileArcGetAddress(CYN_ANIME_WALK), 0.3f);
        anm = EilGetAnime(eil);
        sgAnimeSetPlaySpeedRatio(anm, -1.0f);
        sgVector3Scale(eil->move_dir, eil->body_dir, -1.0f);
        eil->accel = 0.2f;
        eil->speed = 4.0f;
        eil->breath_type = CYN_PUSHED_BACK;
        obj->step_s = CYN_PUSHED_GO;
        break;
    case CYN_PUSHED_AHEAD_START:
        CynAnimeSetDelay(eil, sfFileArcGetAddress(CYN_ANIME_WALK), 0.3f);
        sgVector3Scale(eil->move_dir, eil->body_dir, 1.0f);
        eil->accel = 0.2f;
        eil->speed = 4.0f;
        eil->breath_type = CYN_PUSHED_AHEAD;
        obj->step_s++;
        break;
    case CYN_PUSHED_GO:
        EilAnimeSetTurnFace(eil, 1);
        sgVectorCopy(v, eil->pl_pos);
        v[1] -= FACE_HEIGHT;
        EilAnimeSetTurnFaceTarget(eil, v);
        sp = sgMathClampF(eil->last_speed + eil->accel, -10.0f, 10.0f);
        eil->speed = sp;
        if (hit_front) {
            if (eil->breath_type == CYN_PUSHED_AHEAD) obj->step_s = EIL_STEP_BEGIN;
        } else {
            if (eil->breath_type == CYN_PUSHED_BACK) obj->step_s = EIL_STEP_BEGIN;
        }
        if (eil->hit_status != EIL_HIT_HENRY_BODY) {
            eil->action_mask = 0;
            if (eil->timer-- < 0) StepChange(obj, CYN_ACTION_WAIT);
            break;
        }
        eil->action_mask = 1;
        eil->timer = 15;
        break;
    }
}

// XBOX 0x000efaf0 PC 0x004ecbf0
static void CynDamage(sfObj *obj)
{
    sgVec4 v;
    float r;
    EileenWork *eil = EIL_WORK(obj);
    int hit_front, anime_type;
    sgVec4 q;
    sgAnime *anm;

    switch (obj->step_s) {
    case EIL_STEP_BEGIN:
        eil->action_mask = 1;
        sgVector3Sub(v, eil->hit_origin, eil->local_pos);
        v[1] = 0.0f;
        sgVector3Normalize(v, v);
        r = sgVector3Dot(v, eil->body_dir);
        if (r >= 0.0f) hit_front = 1;
        else hit_front = 0;
        if (hit_front) anime_type = CYN_ANIME_DAMAGE_FRONT;
        else anime_type = CYN_ANIME_DAMAGE_BACK;
        CynAnimeSetDelay(eil, sfFileArcGetAddress(anime_type), 0.0f);
        if (hit_front) sgVector3Scale(eil->move_dir, eil->body_dir, -1.0f);
        else sgVectorCopy(eil->move_dir, eil->body_dir);
        eil->angle_speed = 0.0f;
        eil->last_speed = eil->speed = 4.0f;
        EilSe(eil, CYN_SE_DAMAGE);
        EilAnimeSetTurnFace(eil, 1);
        EilAnimeSetTurnFaceTarget(eil, eil->hit_origin);
        obj->step_s++;
    /* fall through */
    case CYN_DAMAGE_REEL:
        anm = EilGetAnime(eil);
        if (sgAnimeCurrentFrame(anm) > sgAnimeEndFrame(anm) / 2) eil->action_mask = 0;
        if (sgAnimeCurrentFrame(anm) > 25) eil->speed = 0.0f;
        else if (sgAnimeCurrentFrame(anm) > 15) eil->speed = eil->last_speed * 0.5f;
        else eil->speed = eil->last_speed + 0.6f;
        sgQuatFromAxisAngle(q, sg_vector_unit_y, eil->angle_speed);
        sgQuatMulVector(eil->body_dir, q, eil->body_dir);
        sgVector3Normalize(eil->body_dir, eil->body_dir);
        eil->angle_speed *= 0.5f;
        if (eil->anime_end) {
            eil->action_mask = 0;
            obj->step_s++;
        }
        break;
    case CYN_DAMAGE_END:
        StepChange(obj, CYN_ACTION_WAIT);
        eil->action_mask = 0;
        break;
    }
}

/* she and Henry push each other apart */
// XBOX 0x000efd40 PC 0x004eceb0
static void CynthiaObjectCollision(EileenWork *eil)
{
    sgVec4 v;
    float r;

    if (eil->hit_status == EIL_HIT_HENRY_BODY) {
        if (eil->action != CYN_ACTION_PUSHED) {
            sgVector3Scale(v, eil->pl_dir, -1.5f);
            if (eil->last_speed != 0.0f) sgVector3Add(v, v, eil->move_dir);
            sgVector3Normalize(eil->move_dir, v);
            eil->speed = 0.5f;
        }
        sgVector3Sub(v, eil->local_pos, eil->pl_pos);
        r = 80.0f - sgVector3Length(v);
        if (r > 0.0f) {
            r *= 0.9f;
            sgVector3Scale(v, eil->pl_dir, r);
            PlayerUIMoveByPush(v);
        }
    }
}

// XBOX 0x000efe30 PC 0x004ed000
static void Cynthia(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);

    if (!EVENT_FLAG_CHECK(EVENT_CYNTHIA_BACK) && EVENT_FLAG_CHECK(EVENT_SB02_DEMO_OVER)) {
        gamew.cynthia_status = CYNTHIA_STATUS_NONE;
        GameObjDestruct(obj);
        return;
    }
    if (EVENT_FLAG_CHECK(EVENT_CYNTHIA_GONE)) {
        gamew.cynthia_status = CYNTHIA_STATUS_NONE;
        GameObjDestruct(obj);
        return;
    }
    if (obj->step == CYN_ACTION_NONE) {       /* a new object: she is made */
        obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(EileenWork));
        if (!obj->work_pt0) {
            sfObjDestruct(obj);
            return;
        }
        sfObjSetDestructor(obj, CynthiaDestruct);
        GameObjConstruct(obj, GAME_OBJ_TYPE_EFFECT);
        eil = EIL_WORK(obj);
        CynthiaInit(eil, &cyn_work);
        GameObjEntryCharacter(obj, eil->chara);
        StepChange(obj, CYN_ACTION_WAIT);
    }
    CynthiaFirst(eil);
    CynthiaAnalize(eil);
    CynthiaCldCheck(eil);
    EilBattleEnemyAnalize(eil);
    CynthiaThink(eil);
    if (eil->next_action) {
        if (eil->action != CYN_ACTION_FIRST_WALK) StepChange(obj, eil->next_action);
    }
    switch (obj->step) {
    case CYN_ACTION_FIRST_WALK: CynFirstWalk(obj); break;
    case CYN_ACTION_WAIT: CynWait(obj); break;
    case CYN_ACTION_FOLLOW: CynFollow(obj); break;
    case CYN_ACTION_TURN: CynTurn(obj); break;
    case CYN_ACTION_PUSHED: CynPushed(obj); break;
    case CYN_ACTION_DAMAGE: CynDamage(obj); break;
    default: CynWait(obj); break;
    }
    eil->action = obj->step;
    CynthiaObjectCollision(eil);
    EileenMove(eil);
    EileenAnime(eil);
    EileenSound(eil);
    if (eil->distance_to_henry < 800.0f) gamew.cynthia_status = CYNTHIA_STATUS_WITH_HENRY;
    else gamew.cynthia_status = CYNTHIA_STATUS_ALONE;
    CynthiaSaveStatus(eil);
}

/* ---- for everybody else */

// XBOX 0x000effd0 PC 0x004ed1b0
static void CynthiaCall(void)
{
    sfObj *optr;

    if (!cynthia_obj) {
        optr = sfObjAllocate();
        sfObjConstruct(optr, Cynthia);
        cynthia_obj = optr;
    }
    if (gamew.cynthia_status == CYNTHIA_STATUS_NONE) {
        EileenSaveDataInit();
        gamew.cynthia_status = CYNTHIA_STATUS_ALONE;
    }
}

// XBOX 0x000f0010 PC 0x004ed1f0
void CynthiaGetPos(float *v)
{
    EileenWork *eil;
    sfCharacter *chara;

    sgVectorCopy(v, sg_vector_unit_w);
    if (!cynthia_obj) return;
    eil = EIL_WORK(cynthia_obj);
    if (!eil) return;
    chara = eil->chara;
    if (!chara) return;
    sgVectorCopy(v, sfCharacterTrans(chara));
}

// XBOX 0x000f0050 PC 0x004ed260
void CynthiaGetRot(float *q)
{
    EileenWork *eil;
    sfCharacter *chara;

    sgVectorCopy(q, sg_vector_unit_w);
    if (!cynthia_obj) return;
    eil = EIL_WORK(cynthia_obj);
    if (!eil) return;
    chara = eil->chara;
    if (!chara) return;
    sgVectorCopy(q, sfCharacterRot(chara));
}

/* where she stands then: scene 1, or the other scene that calls this (21: game_subway.c) */
// XBOX 0x000f0090 PC 0x004ed2d0
int CynthiaFollowingInit(sfObj *obj)
{
    sgVec4 pos1 = { -1675.0f, 0.0f, 100.0f, 0.0f };
    sgVec4 pos21 = { 315.0f, 0.0f, 3220.0f, 0.0f };
    EileenSaveData *eil_save;
    sgVec4 q;

    if (cynthia_obj) {
        GameObjDestruct(cynthia_obj);
        cynthia_obj = 0;
    }
    CynthiaCall();
    eil_save = EileenSaveDataGet();
    eil_save->stay_stage = gamew.stage;
    eil_save->stay_scene = gamew.scene;
    if (gamew.scene == SCENE_SB01_ARRIVAL) {
        sgVectorCopy(eil_save->position, pos1);
        sgQuatFromAxisAngle(q, sg_vector_unit_y, 1.5f);
        sgVectorCopy(eil_save->rotation, q);
        gamew.cynthia_status = CYNTHIA_STATUS_NONE;     /* she begins with CynFirstWalk */
    } else {
        sgVectorCopy(eil_save->position, pos21);
        sgQuatFromAxisAngle(q, sg_vector_unit_y, 1.5f);
        sgVectorCopy(eil_save->rotation, q);
    }
    return 1;
}

// XBOX 0x000f01e0 PC 0x004ed3f0
int CynthiaFollowingEnd(void)
{
    if (cynthia_obj) {
        GameObjDestruct(cynthia_obj);
        cynthia_obj = 0;
    }
    return 1;
}

// XBOX 0x000f0210 PC 0x004ed420
void CynthiaSetWithHenry(void)
{
    if (gamew.cynthia_status != CYNTHIA_STATUS_NONE) gamew.cynthia_status = CYNTHIA_STATUS_WITH_HENRY;
}

// XBOX 0x000f0230 PC 0x004ed440
void CynthiaSetAlone(void)
{
    if (gamew.cynthia_status != CYNTHIA_STATUS_NONE) gamew.cynthia_status = CYNTHIA_STATUS_ALONE;
}

// XBOX 0x000f0250 PC 0x004ed460
int CynthiaExistence(void)
{
    if (gamew.cynthia_status == CYNTHIA_STATUS_NONE) return 0;
    if (!cynthia_obj) return 2;
    if (!EIL_WORK(cynthia_obj)) return 2;
    return 1;
}

// XBOX 0x000f0280 PC 0x004ed490
void CynthiaCheckAndCall(void)
{
    EileenSaveData *eil_save = EileenSaveDataGet();

    if (gamew.cynthia_status == CYNTHIA_STATUS_NONE) return;
    if (gamew.cynthia_status == CYNTHIA_STATUS_WITH_HENRY) CynthiaCall();
    else if (eil_save->stay_scene == gamew.scene) CynthiaCall();
}

/* ---- before she comes along */

// XBOX 0x000f02b0 PC 0x004ed4c0
static void CynthiaStandingDestruct(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sfCharacter *chara;

    EilAnimeQuit(eil);
    chara = eil->chara;
    sfCldObjectDestruct(eil->cld_object);
    sfCharacterDestruct(chara);
}

// XBOX 0x000f02e0 PC 0x004ed4f0
void CynthiaStanding(sfObj *obj)
{
    EileenWork *eil = EIL_WORK(obj);
    sfCharacter *chara;
    sgVec4 q, v;

    if (EVENT_FLAG_CHECK(EVENT_SB01_DEMO_2_OVER)) {
        GameObjDestruct(obj);
        return;
    }
    switch (obj->step) {
    case CYN_STANDING_BEGIN:
        obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(EileenWork));
        sfObjSetDestructor(obj, CynthiaStandingDestruct);
        eil = EIL_WORK(obj);
        CynthiaInit(eil, &cyn_work);
        GameObjEntryCharacter(obj, eil->chara);
        chara = eil->chara;
        sgQuatFromAxisAngle(q, sg_vector_unit_y, 1.5f);
        sfCharacterSetRot(chara, q);
        sgVectorSet(v, -850.0f, 0.0f, 65.0f, 0.0f);
        sfCharacterSetTrans(chara, v);
        if (McGetCynthiaDress()) CynAnimeSetDelay(eil, sfFileArcGetAddress(CYN_ANIME_DRESS_STAND), 0.0f);
        else CynAnimeSetDelay(eil, sfFileArcGetAddress(CYN_ANIME_WAIT), 0.0f);
        cynthia_obj = obj;
        obj->step++;
    /* fall through */
    case CYN_STANDING_STAY:
        EileenAnime(eil);
        if (EVENT_FLAG_CHECK(EVENT_SB01_DEMO_2_OVER)) GameObjDestruct(obj);
        break;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
