/* sh4/game/event/water0/ev_water0_feel.c: a dark cell of the water prison, and someone who is not there: he walks on a circle round the middle of
   the tower, a light there throws his shadow into the cell, he yawns, coughs... The first time (EVENT_MZ_FEEL_OVER is off) he begins with his shadow.
   ev_water0_okimono.c uses the two functions for the angle and the volume of a sound too.
   Without a place of its own: ev_water0_deserted_feel_draw (the linker made it one with others that return 1, 0xf1bd0). */
#include "ev_water0.h"
#include "enemy.h"
#include "sf_geometry.h"
#include "sg_light.h"
#include "sg_math.h"
#include "sys_apps.h"
#include "sys_sound.h"

#define MZ_STEP_SE 50607                        /* a step */
#define SD_YAWN 20117                           /* the sounds he makes, one for each function man_... below, whose names say what they are */
#define SD_MOVE_CHAIR 20118
#define SD_CLATTER 20119
#define SD_DROP_CAN 20120
#define SD_DROP_WEIGHT 20121
#define SD_DROP_PEN 20122
#define SD_COUGH_1 20123
#define SD_COUGH_2 20124
#define SD_SPIT 20125
#define SHADOW_FILE(n) (FILE_MZ_KAGE + ((n) << 16))

/* the angle of a place as the camera hears it: 0 in front */
// XBOX 0x000ecab0 PC 0x004e99c0
float MzEvGetSoundAngle(float *sound_pos)
{
    sgVec4 dir_z;
    sgVec4 dir;
    float c_ang;
    float angle;
    sgVec4 cam_pos;

    sfCameraGetDirZ(dir_z);
    c_ang = sgMathAtanV(dir_z);
    sfCameraGetPos(cam_pos);
    sgVector3Sub(dir, sound_pos, cam_pos);
    sgVector3Normalize(dir, dir);
    angle = sgMathAtanV(dir);
    return -(angle - c_ang);
}

// XBOX 0x000ecb30 PC 0x004e9a60
float MzEvGetSoundVolume(float *sound_pos, float max_distance)
{
    sgVec4 cam_pos;
    sgVec4 cam_to_sound;
    float dist;
    float ratio;

    sfCameraGetPos(cam_pos);
    sgVector3Sub(cam_to_sound, sound_pos, cam_pos);
    dist = sgVector3Length(cam_to_sound);
    if (sgMathIsNearZeroF(max_distance)) ratio = 1.0f;
    else ratio = 1.0f - dist / max_distance;
    return ratio;
}

/* a long sound, never softer than half */
// XBOX 0x000ecbc0 PC 0x004e9af0
static void MzEvSoundCall(int se_no, float *sound_pos)
{
    float r;
    float angle;
    float volume;

    angle = MzEvGetSoundAngle(sound_pos);
    volume = MzEvGetSoundVolume(sound_pos, 2400.0f);
    sfSdCallEx(se_no, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
    r = sgMathClampF(volume, 0.5f, 1.0f);
    sfSdSetAngle(se_no, angle);
    sfSdSetVolume(se_no, r);
}

/* a short one: full to 1000, silent from 4000 on */
// XBOX 0x000ecc50 PC 0x004e9b80
static void se_pos_call(int se_no, float *sound_source)
{
    sgVec4 cam_pos;
    sgVec4 cam_dir;
    sgVec4 d;
    float a;
    float b;
    float pan;
    float vol;
    float len;

    sfCameraGetPos(cam_pos);
    sfCameraGetDirZ(cam_dir);
    sgVector3Sub(d, sound_source, cam_pos);
    a = sgMathAtan2F(cam_dir[0], cam_dir[2]);
    b = sgMathAtan2F(d[0], d[2]);
    pan = sgMathAngleRegulateF(b - a);
    len = sgVector3Length(d);
    if (len < 1000.0f) {
        vol = 1.0f;
    } else {
        vol = (3000.0f - (len - 1000.0f)) / 3000.0f;
        if (vol < 0.0f) vol = 0.0f;
    }
    sfSeCallEx(se_no, vol, pan, 0, 1);
}

/* from base to target, but not further than limit */
// XBOX 0x00069760 PC 0x004656e0
static float CloseToTargetAngle(float base, float target, float limit)
{
    float d = sgMathAngleRegulateF(target - base);
    if (d < -limit) target = base - limit;
    else if (d > limit) target = base + limit;
    target = sgMathAngleRegulateF(target);
    return target;
}

/* ---- the one who is there */

typedef struct {
    sgVec4 pos;                                 /* 00 */
    int step;                                   /* 10 what he does: place in man_func */
    int step_s;                                 /* 14 MAN_SUB_BEGIN, then MAN_..._... */
    int prev_step;                              /* 18 */
    int dir;                                    /* 1c 1, -1: which way he walks */
    int timer;                                  /* 20 frames */
    int foot_timer;                             /* 24 */
    int foot_se_no;                             /* 28 not used */
    float rad;                                  /* 2c where he is on his round */
    float target_rad;                           /* 30 */
    int is_shadow_ok;                           /* 34 1: his shadow is moved with him */
    float len;                                  /* 38 not used */
    float y_pos;                                /* 3c not used */
} FeelMan;                                      /* 0x40 bytes */
typedef struct {                                /* behind sfObj.work_pt0 */
    sfCharacter chara;                          /* 000 only throws the shadow */
    sgLight light;                              /* 0f0 */
    FeelMan man;                                /* 138 */
} FeelWork;                                     /* 0x180 bytes */
#define N_MAN_FUNC 11
#define MAN_STEP_IDLE 0                         /* FeelMan.step: a place in man_func. He begins with one of these two (man_init) */
#define MAN_STEP_CHECKING 2
/* FeelMan.step_s: the first step of each function, then its others */
#define MAN_SUB_BEGIN 0
#define MAN_IDLE_WAIT 1
#define MAN_AROUND_WALK 1
#define MAN_AROUND_TO_TARGET 2
#define MAN_CHECKING_COME 1                     /* to the light ... */
#define MAN_CHECKING_STAND 2                    /* ... stands there ... */
#define MAN_CHECKING_LEAVE 3                    /* ... and goes off */
#define MAN_SOUND_BEFORE 1                      /* man_general and man_cough: nothing yet */
#define MAN_SOUND_CALL 2
#define MAN_SOUND_AFTER 3                       /* nothing any more */
static const float probability[N_MAN_FUNC] = { 0.1f, 0.2f, 0.3f, 0.05f, 0.05f, 0.05f, 0.05f, 0.05f, 0.05f, 0.05f, 0.05f };
static const sgVec4 base_pos = { 0.0f, 0.0f, -1000.0f, 0.0f };

static int is_shadow_range(FeelMan *man)
{
    int scene;
    int floor;
    int pos_no;

    if (man->is_shadow_ok) {
        scene = gamew.scene;
        floor = GameWaterPrisonSceneToFloor(scene);
        pos_no = GameWaterSceneToPos(floor, scene);     /* not used any more */
        return 1;
    }
    return 0;
}

// XBOX 0x000ecd30 PC 0x004e9c70
static void man_init(FeelMan *man, int pos_no)
{
    sgVec4 rot;
    sgVec4 pos;
    float rad;

    rad = pos_no * RAD(45.0f) + RAD(157.5f);
    sgQuatFromAxisAngle(rot, sg_vector_unit_y, rad);
    sgQuatMulVector(pos, rot, (float *)base_pos);
    sgVectorCopy(man->pos, pos);
    if (!EVENT_FLAG_CHECK(EVENT_MZ_FEEL_OVER)) {
        man->step = MAN_STEP_CHECKING;
        man->step_s = MAN_SUB_BEGIN;
        man->prev_step = MAN_STEP_CHECKING;
    } else {
        man->step = MAN_STEP_IDLE;
        man->step_s = MAN_SUB_BEGIN;
        man->prev_step = MAN_STEP_IDLE;
    }
    man->dir = 1;
    man->timer = 0;
    man->rad = rad;
}
/* What he does. Each function gives 1 when it is over. */

/* nothing, 5 to 10 seconds */
// XBOX 0x000ecdc0 PC 0x004e9d10
static int man_idle(FeelMan *man)
{
    int rtv = 0;

    man->is_shadow_ok = 0;
    switch (man->step_s) {
    case MAN_SUB_BEGIN:
        man->timer = sgMathRandI() % (sfSysEnvFPS() * 5) + sfSysEnvFPS() * 5;
        man->step_s++;
    /* fall through */
    case MAN_IDLE_WAIT:
        if (--man->timer <= 0) rtv = 1;
        break;
    }
    return rtv;
}

/* walks round the middle of the tower for 5 to 15 seconds, 5 m from it, at a speed of one round in a minute, with a step every second */
// XBOX 0x000ece20 PC 0x004e9d80
static int man_around(FeelMan *man)
{
    int rtv = 0;
    sgVec4 rot;

    man->is_shadow_ok = 0;
    switch (man->step_s) {
    case MAN_SUB_BEGIN:
        man->foot_timer = 0;
        man->timer = sgMathRandI() % (sfSysEnvFPS() * 5 * 2) + sfSysEnvFPS() * 5;
        man->dir = sgMathRandI() & 1 ? -1 : 1;
        man->step_s++;
    /* fall through */
    case MAN_AROUND_WALK:
        man->rad += man->dir * (PI2 / (sfSysEnvFPS() * 60.0f));
        if (man->rad > PI2) man->rad -= PI2;
        else if (man->rad < 0.0f) man->rad += PI2;
        sgQuatFromAxisAngle(rot, sg_vector_unit_y, man->rad);
        sgQuatMulVector(man->pos, rot, (float *)base_pos);
        if (--man->timer <= 0) rtv = 1;
        break;
    case MAN_AROUND_TO_TARGET:                  /* never reached */
        man->rad = CloseToTargetAngle(man->rad, man->target_rad, RAD(1.875f));
        if (man->rad < 0.0f) man->rad += PI2;
        if (sgMathAbsF(man->rad - man->target_rad) < 1.0f / 65536.0f) rtv = 1;
        break;
    }
    if (man->foot_timer > 0 && man->foot_timer % sfSysEnvFPS() == 0) se_pos_call(MZ_STEP_SE, man->pos);
    man->foot_timer++;
    return rtv;
}

/* goes to where the light throws his shadow into the cell, stands there for 1 to 4 seconds (with the sound of a step
   every second) and goes off to a side */
// XBOX 0x000ecfb0 PC 0x004e9f20
static int man_checking(FeelMan *man)
{
    int rtv = 0;
    int scene;
    int floor;
    int pos_no;
    int rot_n;
    int interval;
    sgVec4 rot;

    interval = sfSysEnvFPS();
    man->is_shadow_ok = 1;
    switch (man->step_s) {
    case MAN_SUB_BEGIN:
        scene = gamew.scene;
        floor = GameWaterPrisonSceneToFloor(scene);
        pos_no = GameWaterSceneToPos(floor, scene);
        rot_n = (GameWaterGetFloorRot(floor) + pos_no) % 8;
        man->target_rad = RAD(-22.5f) - rot_n * RAD(45.0f);
        if (man->target_rad > PI2) man->target_rad -= PI2;
        if (man->target_rad < 0.0f) man->target_rad += PI2;
        man->timer = sgMathRandI() % (sfSysEnvFPS() * 3) + sfSysEnvFPS();
        man->foot_timer = 0;
        man->dir = sgMathRandI() & 1 ? -1 : 1;
        man->step_s++;
    /* fall through */
    case MAN_CHECKING_COME:
        interval = sfSysEnvFPS() / 2;
        man->rad = CloseToTargetAngle(man->rad, man->target_rad, RAD(2.8125f));
        if (man->rad < 0.0f) man->rad += PI2;
        if (sgMathAbsF(man->rad - man->target_rad) < 1.0f / 65536.0f) man->step_s++;
        break;
    case MAN_CHECKING_STAND:
        if (--man->timer <= 0) {
            man->target_rad += man->dir * RAD(120.0f);
            if (man->target_rad > PI2) man->target_rad -= PI2;
            if (man->target_rad < 0.0f) man->target_rad += PI2;
            man->step_s = MAN_CHECKING_LEAVE;
        }
        break;
    case MAN_CHECKING_LEAVE:
        man->rad = CloseToTargetAngle(man->rad, man->target_rad, RAD(1.875f));
        if (man->rad < 0.0f) man->rad += PI2;
        if (sgMathEqualF(man->rad, man->target_rad)) rtv = 1;
        break;
    }
    sgQuatFromAxisAngle(rot, sg_vector_unit_y, man->rad);
    sgQuatMulVector(man->pos, rot, (float *)base_pos);
    if (man->foot_timer > 0 && man->foot_timer % interval == 0) se_pos_call(MZ_STEP_SE, man->pos);
    man->foot_timer++;
    return rtv;
}

/* up to 5 seconds of nothing, one sound, 5 to 10 seconds of nothing */
// XBOX 0x000ed240 PC 0x004ea1a0
static int man_general(FeelMan *man, int se_no)
{
    int rtv = 0;

    man->is_shadow_ok = 0;
    switch (man->step_s) {
    case MAN_SUB_BEGIN:
        man->timer = sgMathRandI() % (sfSysEnvFPS() * 5);
        man->step_s++;
    /* fall through */
    case MAN_SOUND_BEFORE:
        if (--man->timer <= 0) man->step_s++;
        break;
    case MAN_SOUND_CALL:
        MzEvSoundCall(se_no, man->pos);
        man->timer = sgMathRandI() % (sfSysEnvFPS() * 5) + sfSysEnvFPS() * 5;
        man->step_s++;
    /* fall through */
    case MAN_SOUND_AFTER:
        if (--man->timer <= 0) rtv = 1;
        break;
    }
    return rtv;
}

// XBOX 0x000ed2e0 PC 0x004ea270
static int man_yawn(FeelMan *man) { return man_general(man, SD_YAWN); }
// XBOX 0x000ed300 PC 0x004ea290
static int man_move_chair(FeelMan *man) { return man_general(man, SD_MOVE_CHAIR); }
// XBOX 0x000ed320 PC 0x004ea2b0
static int man_clatter(FeelMan *man) { return man_general(man, SD_CLATTER); }
// XBOX 0x000ed340 PC 0x004ea2d0
static int man_drop_can(FeelMan *man) { return man_general(man, SD_DROP_CAN); }
// XBOX 0x000ed360 PC 0x004ea2f0
static int man_drop_weight(FeelMan *man) { return man_general(man, SD_DROP_WEIGHT); }
// XBOX 0x000ed380 PC 0x004ea310
static int man_drop_pen(FeelMan *man) { return man_general(man, SD_DROP_PEN); }

/* one of two coughs */
// XBOX 0x000ed3a0 PC 0x004ea330
static int man_cough(FeelMan *man)
{
    int rtv = 0;

    man->is_shadow_ok = 0;
    switch (man->step_s) {
    case MAN_SUB_BEGIN:
        man->timer = sgMathRandI() % (sfSysEnvFPS() * 5);
        man->step_s++;
    /* fall through */
    case MAN_SOUND_BEFORE:
        if (--man->timer <= 0) man->step_s++;
        break;
    case MAN_SOUND_CALL:
        if (sgMathRandI() & 1) MzEvSoundCall(SD_COUGH_1, man->pos);
        else MzEvSoundCall(SD_COUGH_2, man->pos);
        man->timer = sgMathRandI() % (sfSysEnvFPS() * 5) + sfSysEnvFPS() * 5;
        man->step_s++;
    /* fall through */
    case MAN_SOUND_AFTER:
        if (--man->timer <= 0) rtv = 1;
        break;
    }
    return rtv;
}

// XBOX 0x000ed460 PC 0x004ea410
static int man_spit(FeelMan *man) { return man_general(man, SD_SPIT); }

/* When one thing is over, the next is chosen at random. If it is the one before the last, the next in the list is taken instead.
   BUG (original), surely: the last one is not excluded, so the same thing can come twice running. */
// XBOX 0x000ed480 PC 0x004ea430
static void man_exec(FeelMan *man)
{
    static int (*man_func[N_MAN_FUNC])(FeelMan *) = {
        man_idle, man_around, man_checking, man_yawn, man_move_chair, man_clatter, man_drop_can, man_drop_weight, man_drop_pen, man_cough, man_spit
    };
    float ratio;
    float prob;
    int step;
    int i;
    if (man_func[man->step](man)) {
        ratio = sgMathRandF();
        prob = 0.0f;
        step = sgMathRandI() % N_MAN_FUNC;
        for (i = 0; i < N_MAN_FUNC; i++) {
            prob += probability[step];
            if (ratio <= prob) {
                if (step == man->prev_step) step = (step + 1) % N_MAN_FUNC;
                man->prev_step = man->step;
                man->step = step;
                man->step_s = MAN_SUB_BEGIN;
                break;
            }
            step = (step + 1) % N_MAN_FUNC;
        }
    }
}

/* ---- his shadow */

// XBOX 0x000ed520 PC 0x004ea4e0
static void shadow_model_trans(FeelWork *wk)
{
    sgVec4 shadow_base_pos = { 0.0f, 345.0f, -110.0f, 0.0f };
    sgVec4 pos;
    sgVec4 rot;

    sgQuatFromAxisAngle(rot, sg_vector_unit_y, wk->man.rad);
    sfCharacterSetRot(&wk->chara, rot);
    sgQuatMulVector(pos, rot, shadow_base_pos);
    sfCharacterSetTrans(&wk->chara, pos);
}

/* ---- the event */

#define FEEL_STEP_BEGIN 0                       /* sfObj.step: makes the shadow */
#define FEEL_STEP_RUN 1

// XBOX 0x000ed5a0 PC 0x004ea550
static int ev_water0_deserted_feel_trgchk() { return !GameWaterIsBright(gamew.scene); }

// XBOX 0x000ed5c0 PC 0x004ea570
static void light_init(sgLight *l, int pos_no)  /* pos_no: ours, not used */
{
    sgVec4 col = { 0.1875f, 0.1875f, 0.1875f };
    sgVec4 pos = { 0.0f, -400.0f, 0.0f };
    int id;

    sgLightConstruct(l);
    sgLightSetType(l, SG_LIGHT_POINT);
    sgLightSetFalloff(l, 10.0f, 4000.0f);
    sgLightSetPosition(l, pos);
    sgLightSetColor(l, col);
    id = sfLightAddForShadow(l);
    sfLightSetShadowLength(id, 2500.0f);
}

// XBOX 0x000ed650 PC 0x004ea600
static void shadow_model_init(FeelWork *wk)
{
    sgVec4 rot;
    sgVec4 pos;
    FeelMan *man;

    sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(SHADOW_FILE(0)), sfFileArcGetAddress(SHADOW_FILE(2)));
    sfCharacterSetShadowModel(&wk->chara, sfFileArcGetAddress(SHADOW_FILE(1)));
    man = &wk->man;
    sgQuatFromAxisAngle(rot, sg_vector_unit_y, man->rad);
    sfCharacterSetRot(&wk->chara, rot);
    sgVector3Set(pos, 0.0f, 0.0f, -600.0f);
    sgQuatMulVector(pos, rot, pos);
    sgVectorNormalize(pos, pos);
    sfCharacterSetTrans(&wk->chara, pos);
}

// XBOX 0x000ed700 PC 0x004ea6b0
static int ev_water0_deserted_feel_init(sfObj *obj)
{
    FeelWork *wk;
    int scene;                                  /* not in the prototype */
    int floor;
    int pos_no;

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(FeelWork));
    wk = (FeelWork *)obj->work_pt0;
    if (wk) {
        scene = gamew.scene;
        floor = GameWaterPrisonSceneToFloor(scene);
        pos_no = GameWaterSceneToPos(floor, scene);
        light_init(&wk->light, pos_no);
        man_init(&wk->man, pos_no);
    }
    return 1;
}

// XBOX 0x000ed760 PC 0x004ea710
static int ev_water0_deserted_feel_exec(sfObj *obj)
{
    FeelWork *wk;

    wk = (FeelWork *)obj->work_pt0;
    if (wk) {
        switch (obj->step) {
        case FEEL_STEP_BEGIN:
            shadow_model_init(wk);
            GameObjEntryCharacter(obj, &wk->chara);
            obj->step++;
            break;
        case FEEL_STEP_RUN:
            man_exec(&wk->man);
            if (is_shadow_range(&wk->man)) shadow_model_trans(wk);
            break;
        }
    }
    return 0;
}

static int ev_water0_deserted_feel_draw() { return 1; }

// XBOX 0x000ed7e0 PC 0x004ea790
static int ev_water0_deserted_feel_end(sfObj *obj)
{
    FeelWork *wk = (FeelWork *)obj->work_pt0;

    if (wk) {
        sfCharacterDestruct(&wk->chara);
        GameObjEntryCharacter(obj, 0);
    }
    EVENT_FLAG_ON(EVENT_MZ_FEEL_OVER);
    return 1;
}
_EventDriver ev_water0_deserted_feel = {
    0, ev_water0_deserted_feel_trgchk, ev_water0_deserted_feel_init, ev_water0_deserted_feel_exec, ev_water0_deserted_feel_draw,
    ev_water0_deserted_feel_end
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
