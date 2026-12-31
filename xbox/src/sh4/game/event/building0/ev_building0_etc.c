/* sh4/game/event/building0/ev_building0_etc.c: what moves or can be worked in the building world: the two lifts of scene 12, the fan of scene 17, the
   clock of scene 24, the four things that are shown once Henry has put them back in their places, and the lock with numbers of the bar (scene 14).

   Two kinds of functions stand here. The init, exec, draw and end functions of the lifts, the fan, the clock and the things belong to objects of the
   scenes' tables (scene_obj_data_building.c); a _bdNN_ in a name is the scene. The _EventDriver lines belong to events, whose numbers and flags stand
   in event_flag_table_building.c.

   The building is visited twice, once in each half of the game. The clock runs, and the four things can be put back, only on the second visit. */
#include "ev_building0.h"
#include "sf_filter.h"
#include "sf_collision.h"
#include "sf_message.h"
#include "sys_env.h"
#include "sys_apps.h"
#include "eileen.h"
#include "game_effect.h"

/* ---------------------------------------------------------------- the lifts

   Two lifts stand side by side in scene 12, each an object (sfObj.kind: 0 or 1). Floor 0 is the lowest, and the others are 8 and 16 m above it. An
   event flag for each floor says where a lift is (ev_building0_elvflag); so it is still there when Henry comes back. The player chooses a floor in
   ev_building0_text.c, which calls ev_building0_bd12_elv_select_floor; that only sets next_floor and the flags, and the lift's exec function does
   the rest.

   The door handled here is that of floor 0, toward the hall. On the upper floors it stays shut, and he leaves through the doors of the scene
   (ElvDoorCheckBD in doorfunc_bd.c), which open only where the lift is. Henry does not ride by himself: while the lift moves, this file sets his
   height in every frame, and Eileen's. */

#define ELV_DOOR_MAX 4                          /* the door has four leaves */
#define ELV_FLOOR_MAX 3
#define ELV_SPEED 300.0f                        /* 1.5 m in a second; it takes a second to reach it, and one to stop */
enum {                                          /* sfObj.step */
    ELV_STEP_WAIT,
    ELV_STEP_START,
    ELV_STEP_FASTER,
    ELV_STEP_MOVE,
    ELV_STEP_SLOWER,
    ELV_STEP_DOOR_OPEN,
    ELV_STEP_DOOR_CLOSE,                        /* before ELV_STEP_START, if it leaves floor 0 */
    ELV_STEP_END
};
typedef struct {
    sgEMModel emmodel;                          /* 000 the lift itself */
    sgEMModel em_door[ELV_DOOR_MAX];            /* 014 */
    sgBone bone;                                /* 070 */
    sgBone bone_door[ELV_DOOR_MAX];             /* 0e0 */
    union {
        struct { float pos_x, pos_y, pos_z, pos_padding; } str;
        sgVec4 pos;
    } p;                                        /* 2a0 where it is */
    float move_speed;                           /* 2b0 in a second; below 0: up */
    float move_time;                            /* 2b4 seconds at full speed */
    float elv_timer;                            /* 2b8 seconds since it started */
    sgVec4 hitpoly[4];                          /* 2bc its floor, for the collisions */
    sgVec4 hitpoly_door[8];                     /* 2fc the door, for the collisions: two walls, see ..._posinit */
    int se_slot;                                /* 37c of SE_ELEVATOR_MOVE */
    int maphit_id;                              /* 380 */
    int maphit_id_door;                         /* 384 */
    float door_tarance_rate;                    /* 388 how far the door is open: 0 closed, 2 open. "tarance" is the developers' */
    float door_tarance_speed;                   /* 38c in a frame */
    unsigned char now_floor;                    /* 390 */
    unsigned char next_floor;                   /* 391 */
} _ElvWork;                                     /* 0x3a0 bytes */
/* The way of one leaf. pos[n] is for a rate from n to n + 1: x at its beginning, x at its end, z. */
typedef struct { sgVec4 pos[3]; } ElvDoorPos;

/* where each lift stands on each floor (y points down) */
static const float elvpos[2][ELV_FLOOR_MAX][4] = {
    { { 800.0f, 0.0f, 0.0f, 1.0f }, { 800.0f, -1600.0f, 0.0f, 1.0f }, { 800.0f, -3200.0f, 0.0f, 1.0f } },
    { { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, -1600.0f, 0.0f, 1.0f }, { 0.0f, -3200.0f, 0.0f, 1.0f } }
};
const int ev_building0_elvflag[2][ELV_FLOOR_MAX] = { { 919, 920, 921 }, { 922, 923, 924 } };
/* The two inner leaves (the second and the third) go first; from rate 1 on the outer ones go with them. */
static ElvDoorPos elvdoor_pos[ELV_DOOR_MAX] = {
    { { { 185.0f, 185.0f, -436.0f }, { 185.0f, 305.0f, -436.0f }, { 305.0f, 305.0f, -436.0f } } },
    { { { 65.0f, 185.0f, -422.0f }, { 185.0f, 305.0f, -422.0f }, { 305.0f, 305.0f, -422.0f } } },
    { { { -55.0f, -175.0f, -436.0f }, { -175.0f, -295.0f, -436.0f }, { -295.0f, -295.0f, -436.0f } } },
    { { { -175.0f, -175.0f, -422.0f }, { -175.0f, -295.0f, -422.0f }, { -295.0f, -295.0f, -422.0f } } }
};
static unsigned int model_elvdoor[ELV_DOOR_MAX] = { ARC(FILE_BD12, 15), ARC(FILE_BD12, 16), ARC(FILE_BD12, 17), ARC(FILE_BD12, 18) };
static unsigned int emt_elvdoor[ELV_DOOR_MAX] = { ARC(FILE_BD12, 8), ARC(FILE_BD12, 9), ARC(FILE_BD12, 10), ARC(FILE_BD12, 11) };
static sfObj *elvobj[2];
static float elvCamViewAngle;                   /* the camera's view angle before scene 12, to put it back */
#define BD_GLOBAL_EMT ARC(FILE_BDGB, 0)         /* the texture all rooms share */

static int ev_building0_bd12_elv_get_into_player(void);
static int ev_building0_bd12_elv_set_player_pos(sfObj *obj);
static int ev_building0_bd12_elv_set_camera(int no);
static int ev_building0_bd12_elv_flaginit(int no);

/* Called when the stage begins. */
// XBOX 0x000dffb0 PC 0x004dd020
int ev_building0_stage_init(void)
{
    ev_building0_bd12_elv_flaginit(0);
    ev_building0_bd12_elv_flaginit(1);
    return 1;
}

// XBOX 0x000de540 PC 0x004db4d0
static int ev_building0_bd12_elv_modelinit(sfObj *obj, int no)
{
    int i;
    _ElvWork *wk;

    wk = (_ElvWork *)sfObjWorkAllocateAlign16(obj, sizeof(_ElvWork));
    obj->work_pt0 = (sfWork *)wk;

    if (wk) {
        sgEMModelConstruct(&wk->emmodel);
        sgEMModelSetModelData(&wk->emmodel, sfFileArcGetAddress(ARC(FILE_BD12, 12)));
        sgEMModelSetTexture(&wk->emmodel, sfFileArcGetAddress(ARC(FILE_BD12, 5)));
        sgEMModelSetGlobalTexture(&wk->emmodel, sfFileArcGetAddress(BD_GLOBAL_EMT));

        for (i = 0; i < ELV_DOOR_MAX; i++) {
            sgEMModelSetModelData(&wk->em_door[i], sfFileArcGetAddress(model_elvdoor[i]));
            sgEMModelSetTexture(&wk->em_door[i], sfFileArcGetAddress(emt_elvdoor[i]));
            sgEMModelSetGlobalTexture(&wk->em_door[i], sfFileArcGetAddress(BD_GLOBAL_EMT));
        }
        return 1;
    }
    return 0;
}

/* A lift that has no floor yet gets one: lift 0 the middle floor, lift 1 the highest. */
// XBOX 0x000de600 PC 0x004db590
static int ev_building0_bd12_elv_flaginit(int no)
{
    if (!EVENT_FLAG_CHECK(ev_building0_elvflag[no][0]) && !EVENT_FLAG_CHECK(ev_building0_elvflag[no][1])
        && !EVENT_FLAG_CHECK(ev_building0_elvflag[no][2])) {
        if (no == 0) EVENT_FLAG_ON(920);        /* ev_building0_elvflag[0][1] */
        else if (no == 1) EVENT_FLAG_ON(924);   /* ev_building0_elvflag[1][2] */
        return 1;
    }
    return 0;
}

/* Puts the lift on the floor its event flags say, opens the door if that is floor 0, and enters its floor and its door into the collisions. If the
   player is on this lift's side, he is put on the floor he stands over (ev_building0_bd12_elv_set_player_pos). */
// XBOX 0x000dffd0 PC 0x004dd040
static int ev_building0_bd12_elv_posinit(sfObj *obj, int no)
{
    float x, z;
    int i;
    sgVec4 pos;
    _ElvWork *wk;
    int floor;
    ElvDoorPos *dp;

    wk = (_ElvWork *)obj->work_pt0;

    if (wk) {
        floor = 0;
        if (EVENT_FLAG_CHECK(ev_building0_elvflag[no][0])) floor = 0;
        if (EVENT_FLAG_CHECK(ev_building0_elvflag[no][1])) floor = 1;
        if (EVENT_FLAG_CHECK(ev_building0_elvflag[no][2])) floor = 2;

        sgBoneConstruct(&wk->bone);
        sgBoneSetLocalTrans(&wk->bone, (float *)elvpos[no][floor]);
        wk->emmodel.parent_bone = &wk->bone;
        wk->now_floor = wk->next_floor = floor;
        wk->p.str.pos_x = elvpos[no][floor][0];
        wk->p.str.pos_y = elvpos[no][floor][1];
        wk->p.str.pos_z = elvpos[no][floor][2];
        x = wk->p.str.pos_x;
        z = wk->p.str.pos_z;

        /* the door's leaves */
        if (wk->now_floor == 0) wk->door_tarance_rate = 2.0f;
        else wk->door_tarance_rate = 0.0f;
        for (i = 0, dp = elvdoor_pos; i < ELV_DOOR_MAX; dp++, i++) {
            sgVec4 pp;                          /* MATCH: declared in the loop; at the function's top 10 bytes differ. In elv_move_door and
                                                   elv_set_floor, which have the same loop, either place gives the same bytes */

            sgVectorCopy(pp, dp->pos[(int)wk->door_tarance_rate % 3]);
            sgBoneConstruct(&wk->bone_door[i]);
            pos[0] = pp[0] + (pp[1] - pp[0]) * (wk->door_tarance_rate - (int)wk->door_tarance_rate % 3);
            pos[0] += elvpos[no][wk->now_floor][0];
            pos[1] = elvpos[no][wk->now_floor][1];
            pos[2] = pp[2];
            sgBoneSetLocalTrans(&wk->bone_door[i], pos);
            wk->em_door[i].parent_bone = &wk->bone_door[i];
        }

        /* the lift's floor: one polygon of four corners */
        {
            sgPolygon *pol = (sgPolygon *)wk->hitpoly;
            sgPolygonCorner(pol, 0)->data[3].next_offset = 4;
            sgPolygonCorner(pol, 3)->data[3].flags = 0;
            sgPolygonCorner(pol, 0)->node[1] = sgPolygonCorner(pol, 1)->node[1] =
                sgPolygonCorner(pol, 2)->node[1] = sgPolygonCorner(pol, 3)->node[1] = wk->p.str.pos_y;
            sgPolygonCorner(pol, 0)->node[0] = sgPolygonCorner(pol, 1)->node[0] = x + 310.0f;
            sgPolygonCorner(pol, 2)->node[0] = sgPolygonCorner(pol, 3)->node[0] = x - 310.0f;
            sgPolygonCorner(pol, 1)->node[2] = sgPolygonCorner(pol, 2)->node[2] = z + 400.0f;
            sgPolygonCorner(pol, 0)->node[2] = sgPolygonCorner(pol, 3)->node[2] = z - 400.0f;
            wk->maphit_id = sfMaphitMovesEntry(pol, 1);
            sfMaphitPolygonSetMaterial(pol, MH_MATERIAL_TETU);
        }

        /* The door: two walls across it, 4 m high, that look in opposite directions: corners 0 to 3 at the door, corners 4 to 7 half a meter out in
           the hall. */
        {
            sgPolygon *pol = (sgPolygon *)wk->hitpoly_door;
            /* MATCH: these two through wk, all else through pol; with pol here too 291 bytes differ */
            sgPolygonCorner((sgPolygon *)wk->hitpoly_door[4], 0)->data[3].next_offset = 4;
            sgPolygonCorner((sgPolygon *)wk->hitpoly_door[4], 3)->data[3].flags = 0;
            sgPolygonCorner(pol, 0)->data[3].next_offset = 4;
            sgPolygonCorner(pol, 3)->data[3].flags = 0;

            sgPolygonCorner(pol, 0)->node[1] = sgPolygonCorner(pol, 1)->node[1] =
                sgPolygonCorner(pol, 4)->node[1] = sgPolygonCorner(pol, 7)->node[1] = 0.0f;
            sgPolygonCorner(pol, 2)->node[1] = sgPolygonCorner(pol, 3)->node[1] =
                sgPolygonCorner(pol, 5)->node[1] = sgPolygonCorner(pol, 6)->node[1] = -800.0f;
            sgPolygonCorner(pol, 0)->node[0] = sgPolygonCorner(pol, 3)->node[0] =
                sgPolygonCorner(pol, 4)->node[0] = sgPolygonCorner(pol, 5)->node[0] = x + 310.0f;
            sgPolygonCorner(pol, 1)->node[0] = sgPolygonCorner(pol, 2)->node[0] =
                sgPolygonCorner(pol, 7)->node[0] = sgPolygonCorner(pol, 6)->node[0] = x - 310.0f;
            sgPolygonCorner(pol, 0)->node[2] = sgPolygonCorner(pol, 1)->node[2] =
                sgPolygonCorner(pol, 2)->node[2] = sgPolygonCorner(pol, 3)->node[2] = z - 400.0f;
            sgPolygonCorner(pol, 4)->node[2] = sgPolygonCorner(pol, 5)->node[2] =
                sgPolygonCorner(pol, 6)->node[2] = sgPolygonCorner(pol, 7)->node[2] = -500.0f;
            wk->maphit_id_door = sfMaphitMovesEntry(pol, 2);
            sfMaphitPolygonSetMaterial(pol, MH_MATERIAL_TETU);
        }

        elvobj[no] = obj;
        if (ev_building0_bd12_elv_get_into_player() == no) ev_building0_bd12_elv_set_player_pos(obj);
        return 1;
    }
    return 0;
}

/* The camera for scene 12, if the player is on this lift's side. The place set here holds only until the lift's exec function runs. */
// XBOX 0x000e0420 PC 0x004dd400
static int ev_building0_bd12_elv_init_camera(sfObj *obj, int no)
{
    _ElvWork *wk;
    sgVec4 pos;

    wk = (_ElvWork *)obj->work_pt0;

    if (ev_building0_bd12_elv_get_into_player() == no) {
        elvCamViewAngle = CameraEngine_GetViewAngle();
        CameraEngine_SetViewAngle(RAD(160));
        if (no == 0) CameraEngine_SetViewRotBaseMatrix(RAD(-30), RAD(90));
        else CameraEngine_SetViewRotBaseMatrix(RAD(-30), RAD(-90));

        sgVectorCopy(pos, wk->p.pos);
        pos[0] -= 260.0f;
        pos[1] -= 560.0f;
        CameraEngine_SetCameraPosition(pos, 0);
        PlayerGetPos(pos, PLAYER_HENRY);
        pos[1] -= 300.0f;
        CameraEngine_SetWatchPosition(pos, 0);
    }
    return 1;
}

// XBOX 0x000e0510 PC 0x004dd500
int ev_building0_bd12_elv_init(sfObj *obj)
{
    if (ev_building0_bd12_elv_modelinit(obj, obj->kind)) {
        EileenEventBD12StandSet();
        ev_building0_bd12_elv_posinit(obj, obj->kind);
        ev_building0_bd12_elv_init_camera(obj, obj->kind);
        return 1;
    }
    return 0;
}

/* puts the door's leaves where the rate says, at the lift's height */
// XBOX 0x000de6b0 PC 0x004db640
static void ev_building0_bd12_elv_move_door(sfObj *obj)
{
    _ElvWork *wk;
    ElvDoorPos *dp;
    int i, no;
    sgVec4 pos;

    wk = (_ElvWork *)obj->work_pt0;
    no = obj->kind;

    for (i = 0, dp = elvdoor_pos; i < ELV_DOOR_MAX; dp++, i++) {
        sgVec4 pp;

        sgVectorCopy(pp, dp->pos[(int)wk->door_tarance_rate % 3]);
        pos[0] = pp[0] + (pp[1] - pp[0]) * (wk->door_tarance_rate - (int)wk->door_tarance_rate % 3);
        pos[0] += elvpos[no][wk->now_floor][0];
        pos[1] = wk->p.str.pos_y;
        pos[2] = pp[2];
        sgBoneSetLocalTrans(&wk->bone_door[i], pos);
    }
}

/* The upper edge of the two walls. The way through is only free while the lift stands still on floor 0: then the edge is below the hall's floor. */
static void ev_building0_bd12_elv_set_door_hitpoly(sfObj *obj, int fMove)
{
    _ElvWork *wk;
    sgPolygon *pol;

    wk = (_ElvWork *)obj->work_pt0;
    pol = (sgPolygon *)wk->hitpoly_door;

    if (fMove || wk->now_floor != 0) {
        sgPolygonCorner(pol, 5)->node[1] = sgPolygonCorner(pol, 6)->node[1] =
            sgPolygonCorner(pol, 2)->node[1] = sgPolygonCorner(pol, 3)->node[1] = -800.0f;

    } else {
        sgPolygonCorner(pol, 5)->node[1] = sgPolygonCorner(pol, 6)->node[1] =
            sgPolygonCorner(pol, 2)->node[1] = sgPolygonCorner(pol, 3)->node[1] = 300.0f;
    }
}

/* The door's speed, never below 0: where it would fall below, it grows again, so the door always gets to its end. The name is ours.
   MATCH: the speed is stored in both halves of the test; one store of x < 0.0f ? -x : x (the PC's text) puts the second branch of the two door
   steps into the first one's code. */
static void ev_building0_bd12_elv_set_door_speed(_ElvWork *wk, float speed)
{
    if (speed < 0.0f) wk->door_tarance_speed = -speed;
    else wk->door_tarance_speed = speed;
}

/* Returns by how much the lift's speed changes in one frame while it gets faster: positive for down, negative for up. The name is ours.
   XBOX: a function of its own, called twice by ev_building0_bd12_elv_exec; the PC program has the calculation in that function. */
// XBOX 0x000de7a0
static float ev_building0_bd12_elv_speed_step(sfObj *obj)
{
    float dir;
    _ElvWork *wk = (_ElvWork *)obj->work_pt0;

    dir = wk->now_floor >= wk->next_floor ? 1.0f : -1.0f;
    return sfSysEnvSPF() * dir * ELV_SPEED;
}

/* One frame of a lift. Leaving floor 0: DOOR_CLOSE, START, FASTER, MOVE, SLOWER, END, WAIT; arriving there: ... SLOWER, DOOR_OPEN, END, WAIT. While
   it moves, EVENT_LIFT_MOVES is set: then no floor can be chosen and no door of the lifts opens. fMove is 1 while anything of it moves. */
// XBOX 0x000e0560 PC 0x004dd550
int ev_building0_bd12_elv_exec(sfObj *obj)
{
    int fMove = 0;
    float start_pos_y, end_pos_y;
    int no;
    _ElvWork *wk;
    float dir;

    wk = (_ElvWork *)obj->work_pt0;
    no = obj->kind;

    switch (obj->step) {
    case ELV_STEP_WAIT:                         /* for next_floor to change */
        fMove = 0;
        if (wk->now_floor != wk->next_floor) {
            fMove = 1;
            EileenEventBD12StandSet();          /* she comes into the lift, too */
            if (wk->now_floor == 0) {
                obj->step = ELV_STEP_DOOR_CLOSE;
                EVENT_FLAG_ON(EVENT_LIFT_MOVES);
                sfSeCallEx(SE_ELEVATOR_DOOR_CLOSE, 1.0f, 0.0f, 0, 1);
            } else {
                obj->step = ELV_STEP_START;
                EVENT_FLAG_ON(EVENT_LIFT_MOVES);
            }
        }
        break;

    case ELV_STEP_START:                        /* how long at full speed: the way without the first and the last second */
        start_pos_y = elvpos[no][wk->now_floor][1];
        end_pos_y = elvpos[no][wk->next_floor][1];
        wk->move_speed = 0.0f;
        wk->elv_timer = 0.0f;
        wk->move_time = (sgMathAbsF(end_pos_y - start_pos_y) - ELV_SPEED * 0.5 - ELV_SPEED * 0.5) / ELV_SPEED;
        obj->step = ELV_STEP_FASTER;
        wk->se_slot = sfSeCallEx(SE_ELEVATOR_MOVE, 1.0f, 0.0f, 0, 1);
    /* fall through */
    case ELV_STEP_FASTER:
        wk->elv_timer += sfSysEnvSPF();
        fMove = 1;
        wk->p.str.pos_y += sfSysEnvSPF() * wk->move_speed;
        wk->move_speed += ev_building0_bd12_elv_speed_step(obj);
        if (wk->elv_timer <= 1.0f) break;
        dir = wk->now_floor >= wk->next_floor ? 1.0f : -1.0f;
        wk->move_speed = dir * ELV_SPEED;
        obj->step = ELV_STEP_MOVE;
        break;

    case ELV_STEP_MOVE:
        fMove = 1;
        wk->elv_timer += sfSysEnvSPF();
        wk->p.str.pos_y += (sfSysEnvSPF()) * wk->move_speed;     /* MATCH: the brackets; without them 24 bytes differ. The same below */
        if (wk->move_time + 1.0f >= wk->elv_timer) break;
        obj->step = ELV_STEP_SLOWER;
        sfSeStop(SE_ELEVATOR_MOVE, wk->se_slot);
        sfSeCallEx(SE_ELEVATOR_STOP, 1.0f, 0.0f, 0, 1);
        break;

    case ELV_STEP_SLOWER:
        fMove = 1;
        wk->elv_timer += sfSysEnvSPF();
        wk->move_speed -= ev_building0_bd12_elv_speed_step(obj);
        wk->p.str.pos_y += (sfSysEnvSPF()) * wk->move_speed;
        if (wk->move_time + 2.0f >= wk->elv_timer) break;

        /* it is there */
        wk->p.str.pos_y = elvpos[no][wk->next_floor][1];
        wk->now_floor = wk->next_floor;
        if (wk->now_floor == 0) {
            obj->step = ELV_STEP_DOOR_OPEN;
            sfSeCallEx(SE_ELEVATOR_DOOR_OPEN, 1.0f, 0.0f, 0, 1);
        } else {
            obj->step = ELV_STEP_END;
        }
        break;

    case ELV_STEP_END:
        fMove = 1;
        EVENT_FLAG_OFF(EVENT_LIFT_MOVES);
        obj->step = ELV_STEP_WAIT;
        break;

    case ELV_STEP_DOOR_OPEN:                    /* faster at the beginning, slower at the end, even in between */
        fMove = 1;
        if (wk->door_tarance_rate <= 0.15f) ev_building0_bd12_elv_set_door_speed(wk, wk->door_tarance_speed + sfSysEnvSPF() * 0.2f);
        else if (wk->door_tarance_rate >= 1.85f) ev_building0_bd12_elv_set_door_speed(wk, wk->door_tarance_speed - sfSysEnvSPF() * 0.2f);
        wk->door_tarance_rate += wk->door_tarance_speed;
        if (wk->door_tarance_rate >= 2.0f) {
            wk->door_tarance_rate = 2.0f;
            obj->step = ELV_STEP_END;
            wk->door_tarance_speed = 0.0f;
        }
        break;

    case ELV_STEP_DOOR_CLOSE:                   /* the same the other way round */
        fMove = 1;
        if (wk->door_tarance_rate <= 0.15f) ev_building0_bd12_elv_set_door_speed(wk, wk->door_tarance_speed - sfSysEnvSPF() * 0.2f);
        else if (wk->door_tarance_rate >= 1.85f) ev_building0_bd12_elv_set_door_speed(wk, wk->door_tarance_speed + sfSysEnvSPF() * 0.2f);
        wk->door_tarance_rate -= wk->door_tarance_speed;
        if (wk->door_tarance_rate <= 0.0f) {
            wk->door_tarance_rate = 0.0f;
            obj->step = ELV_STEP_START;
            wk->door_tarance_speed = 0.0f;
        }
        break;
    }

    if (fMove) {
        switch (obj->step) {
        case ELV_STEP_FASTER:
        case ELV_STEP_MOVE:
        case ELV_STEP_SLOWER:
            sgBoneSetLocalTrans(&wk->bone, wk->p.pos);
            if (ev_building0_bd12_elv_get_into_player() == no) {
                sgPolygon *pol = (sgPolygon *)wk->hitpoly;
                sgPolygonCorner(pol, 0)->node[1] = sgPolygonCorner(pol, 1)->node[1] =
                    sgPolygonCorner(pol, 2)->node[1] = sgPolygonCorner(pol, 3)->node[1] = wk->p.str.pos_y;
                ev_building0_bd12_elv_set_player_pos(obj);
                PlayerUIMoveByForce(PI * 1e9f, 0.0f);           /* does nothing: the speed is 0 */
            }
            break;
        }
        ev_building0_bd12_elv_move_door(obj);
    }

    ev_building0_bd12_elv_set_door_hitpoly(obj, fMove);
    ev_building0_bd12_elv_set_camera(no);
    return 1;
}

// XBOX 0x000de7e0 PC 0x004db710
int ev_building0_bd12_elv_draw(sfObj *obj)
{
    int i;
    _ElvWork *wk;

    if (pcNoEffects) return 1;                  /* XBOX: the PC program draws the lift without asking */
    wk = (_ElvWork *)obj->work_pt0;

    if (wk) {
        sgEMRenderDraw(&wk->emmodel);
        for (i = 0; i < ELV_DOOR_MAX; i++) sgEMRenderDraw(&wk->em_door[i]);
    }
    return 1;
}

// XBOX 0x000de830 PC 0x004db750
int ev_building0_bd12_elv_end(sfObj *obj)
{
    int i;
    _ElvWork *wk;

    wk = (_ElvWork *)obj->work_pt0;
    sfMaphitMovesRemove(wk->maphit_id);
    sfMaphitMovesRemove(wk->maphit_id_door);
    elvobj[obj->kind] = 0;
    CameraEngine_SetViewAngle(elvCamViewAngle);
    sgBoneDestruct(&wk->bone);
    for (i = 0; i < ELV_DOOR_MAX; i++) sgBoneDestruct(&wk->bone_door[i]);
    return 1;
}

/* The lift is to go to this floor. Returns 0 if it is there or on its way there. */
// XBOX 0x000de8a0 PC 0x004db7c0
int ev_building0_bd12_elv_select_floor(int no, int floor)
{
    _ElvWork *wk;

    wk = (_ElvWork *)elvobj[no]->work_pt0;

    if (wk->next_floor != (unsigned char)floor) {
        wk->next_floor = floor;

        EVENT_FLAG_ON(ev_building0_elvflag[no][floor]);
        EVENT_FLAG_OFF(ev_building0_elvflag[no][(floor + 1) % ELV_FLOOR_MAX]);
        EVENT_FLAG_OFF(ev_building0_elvflag[no][(floor + 2) % ELV_FLOOR_MAX]);
        return 1;
    }
    return 0;
}

/* the number of the lift on whose side of scene 12 the player is, in the lift or before it */
// XBOX 0x000de970 PC 0x004db890
static int ev_building0_bd12_elv_get_into_player(void)
{
    sgVec4 pos;

    PlayerGetPos(pos, PLAYER_HENRY);
    if (pos[0] <= 400.0f) return 1;
    return 0;
}

/* Puts the player on the lift's floor if he is inside, behind the door, otherwise on that of the hall; and Eileen as high as him. */
// XBOX 0x000de9a0 PC 0x004db8d0
static int ev_building0_bd12_elv_set_player_pos(sfObj *obj)
{
    sgVec4 pos;
    _ElvWork *wk;

    wk = (_ElvWork *)obj->work_pt0;

    PlayerGetPos(pos, PLAYER_HENRY);
    if (pos[2] > -400.0f) pos[1] = wk->p.str.pos_y;
    else pos[1] = 0.0f;
    PlayerSetLocalPos(pos, PLAYER_HENRY);
    EileenEventBD12StandUpDown();
    return 1;
}

/* If the player is on this lift's side: the camera stands 1 m beside the middle of the lift, toward the other one, 2.8 m above the player's feet,
   and looks at him. */
// XBOX 0x000dea00 PC 0x004db940
static int ev_building0_bd12_elv_set_camera(int no)
{
    _ElvWork *wk;

    wk = (_ElvWork *)elvobj[no]->work_pt0;

    if (ev_building0_bd12_elv_get_into_player() == no) {
        sgVec4 pos, pl_pos;

        PlayerGetPos(pl_pos, PLAYER_HENRY);
        sgVectorCopy(pos, wk->p.pos);
        if (no == 0) pos[0] -= 200.0f;
        else pos[0] += 200.0f;
        pos[1] = pl_pos[1] - 560.0f;
        CameraEngine_SetCameraPosition(pos, 0);
        pl_pos[1] -= 300.0f;
        CameraEngine_SetWatchPosition(pl_pos, 0);
    }
    return 1;
}

/* Puts the lift on a floor at once, with the player, the door and the camera: at the end of the demo of the first ride (event 36). Returns 0 if there
   is no lift or it is there. */
// XBOX 0x000dead0 PC 0x004dba10
int ev_building0_bd12_elv_set_floor(int no, int floor)
{
    int i;
    sgVec4 pos;
    sfObj *obj;
    _ElvWork *wk;
    sgPolygon *pol;
    ElvDoorPos *dp;

    obj = elvobj[no];

    if (obj) {
        wk = (_ElvWork *)obj->work_pt0;
        if (wk && wk->next_floor != (unsigned char)floor) {
            wk->next_floor = floor;
            EVENT_FLAG_ON(ev_building0_elvflag[no][floor]);
            EVENT_FLAG_OFF(ev_building0_elvflag[no][(floor + 1) % ELV_FLOOR_MAX]);
            EVENT_FLAG_OFF(ev_building0_elvflag[no][(floor + 2) % ELV_FLOOR_MAX]);

            wk->now_floor = wk->next_floor;
            wk->p.str.pos_y = elvpos[no][wk->now_floor][1];
            ev_building0_bd12_elv_set_player_pos(obj);
            pol = (sgPolygon *)wk->hitpoly;
            sgPolygonCorner(pol, 0)->node[1] = sgPolygonCorner(pol, 1)->node[1] =
                sgPolygonCorner(pol, 2)->node[1] = sgPolygonCorner(pol, 3)->node[1] = wk->p.str.pos_y;
            sgBoneSetLocalTrans(&wk->bone, wk->p.pos);

            if (wk->now_floor == 0) wk->door_tarance_rate = 2.0f;
            else wk->door_tarance_rate = 0.0f;
            for (i = 0, dp = elvdoor_pos; i < ELV_DOOR_MAX; dp++, i++) {
                sgVec4 pp;

                sgVectorCopy(pp, dp->pos[(int)wk->door_tarance_rate % 3]);
                pos[0] = pp[0] + (pp[1] - pp[0]) * (wk->door_tarance_rate - (int)wk->door_tarance_rate % 3);
                pos[0] += elvpos[no][wk->now_floor][0];
                pos[1] = wk->p.str.pos_y;
                pos[2] = pp[2];
                sgBoneSetLocalTrans(&wk->bone_door[i], pos);
            }

            ev_building0_bd12_elv_set_camera(no);
            return 1;
        }
        return 0;                               /* MATCH: without this line the two ways out with 0 become one (26 bytes differ);
                                                   `else return 0;` gives the same bytes. The prototype's lines 1024 to 1028 have
                                                   room for one `return 0;` only */
    }
    return 0;
}

/* ---------------------------------------------------------------- the fan of scene 17 */

// XBOX 0x000ded30 PC 0x004dbc40
int ev_building0_bd17_fan_init(sfObj *obj)
{
    _evBgCharData dat = { ARC(FILE_BD17, 5), ARC(FILE_BD17, 7), ARC(FILE_BD17, 6), 0 };

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(float));       /* its angle */
    return ev_cmn_bg_char_init(obj, &dat);
}

// XBOX 0x000ded80 PC 0x004dbc90
int ev_building0_bd17_fan_exec(sfObj *obj)
{
    sgVec4 rot;
    float *r;

    r = (float *)obj->work_pt0;
    ev_cmn_bg_char_exec(obj);
    *r = sgMathAngleRegulateF(*r + RAD(10));    /* in every frame */
    sgQuatFromAxisAngle(rot, sg_vector_unit_y, *r);
    ev_cmn_bg_char_SetRot(obj, rot);
    return 1;
}

int ev_building0_bd17_fan_draw(sfObj *obj)
{
    ev_cmn_bg_char_draw(obj);
    return 1;
}

// XBOX 0x000dede0 PC 0x004e5710
int ev_building0_bd17_fan_end(sfObj *obj)
{
    ev_cmn_bg_char_end(obj);
    return 1;
}

/* ---------------------------------------------------------------- the clock of scene 24

   Rust ("sabi") lies on it and it stands still, until EVENT_CLOCK_GOES is set: by game_building.c, once all four things are back (or by event 2246
   below). mhari is an object for each hand ("hari"), furi the pendulum. */

static float clock_timer;                       /* minutes since twelve; the clock's hour takes a second. Only the hour hand's exec counts it */
#define MHARI_KIND_HOUR 0                       /* sfObj.kind; the minute hand has 1 */

// XBOX 0x000dee00 PC 0x004dbcf0
int ev_building0_bd24_mhari_init(sfObj *obj)    /* sfObj.kind: which hand */
{
    _evCmnBgObjData dat[2] = {
        { ARC(FILE_BD24, 6), ARC(FILE_BD24, 10), BD_GLOBAL_EMT }, { ARC(FILE_BD24, 8), ARC(FILE_BD24, 12), BD_GLOBAL_EMT }
    };
    return ev_cmn_bg_obj_init(obj, &dat[obj->kind]);
}

// XBOX 0x000dee50 PC 0x004dbd40
int ev_building0_bd24_mhari_exec(sfObj *obj)
{
    sgVec4 rot;

    if (obj->kind == MHARI_KIND_HOUR) {
        if (EVENT_FLAG_CHECK(EVENT_CLOCK_GOES)) clock_timer += sfSysEnvSPF() * 60.0f;
        if (720.0f < clock_timer) clock_timer -= 720.0f;
        sgQuatFromAxisAngle(rot, sg_vector_unit_z, sgMathAngleRegulateF(clock_timer * RAD(0.5f)));
    } else {
        sgQuatFromAxisAngle(rot, sg_vector_unit_z, sgMathAngleRegulateF(clock_timer * RAD(6)));
    }
    ev_cmn_bg_obj_SetRot(obj, rot);
    ev_cmn_bg_obj_exec(obj);
    return 1;
}

// XBOX 0x000def20 PC 0x004dbec0
int ev_building0_bd24_mhari_draw(sfObj *obj)
{
    ev_cmn_bg_obj_draw(obj);
    return 1;
}

int ev_building0_bd24_mhari_end(sfObj *obj)
{
    ev_cmn_bg_obj_end(obj);
    return 1;
}

// XBOX 0x000def40 PC 0x004dbe10
int ev_building0_bd24_furi_init(sfObj *obj)
{
    _evCmnBgObjData dat = { ARC(FILE_BD24, 5), ARC(FILE_BD24, 9), BD_GLOBAL_EMT };
    return ev_cmn_bg_obj_init(obj, &dat);
}

/* it swings by 15 degrees to each side, to and fro in 1.2 seconds. MATCH: the brackets round the first product; without them 72 bytes differ */
// XBOX 0x000def70 PC 0x004dbe40
int ev_building0_bd24_furi_exec(sfObj *obj)
{
    sgVec4 rot;

    sgQuatFromAxisAngle(rot, sg_vector_unit_z, sgMathSinF(sgMathAngleRegulateF((clock_timer * RAD(0.5f)) * 10.0f)) * RAD(15));
    ev_cmn_bg_obj_SetRot(obj, rot);
    ev_cmn_bg_obj_exec(obj);
    return 1;
}

// XBOX 0x000def20 PC 0x004dbec0
int ev_building0_bd24_furi_draw(sfObj *obj)
{
    ev_cmn_bg_obj_draw(obj);
    return 1;
}

int ev_building0_bd24_furi_end(sfObj *obj)
{
    ev_cmn_bg_obj_end(obj);
    return 1;
}

// XBOX 0x000deff0 PC 0x004dbee0
int ev_building0_bd24_sabi_init(sfObj *obj)
{
    _evCmnBgObjData dat = { ARC(FILE_BD24, 7), ARC(FILE_BD24, 11), BD_GLOBAL_EMT };
    return ev_cmn_bg_obj_init(obj, &dat);
}

// XBOX 0x000df020 PC 0x004dbf10
int ev_building0_bd24_sabi_exec(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_CLOCK_GOES)) ev_cmn_bg_obj_exec(obj);
    return 1;
}

// XBOX 0x000df040 PC 0x004dbf30
int ev_building0_bd24_sabi_draw(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_CLOCK_GOES)) ev_cmn_bg_obj_draw(obj);
    return 1;
}

// XBOX 0x000df060 PC 0x004dbf50
int ev_building0_bd24_sabi_end(sfObj *obj)
{
    ev_cmn_bg_obj_end(obj);
    return 1;
}

/* ---------------------------------------------------------------- the four things: shown when their event flag says that they were put there

   Each event flag is set when Henry has put the thing down (events 2241 to 2244, ev_building0_text.c). When all four are back, event 2245 below
   starts the clock. */

#define EVENT_FLAG_IS_ON(no) (EVENT_FLAG_CHECK(no) != 0)

// XBOX 0x000df080 PC 0x004dbf70
int ev_building0_bd07_candle_init(sfObj *obj)
{
    _evBgCharData dat = { ARC(FILE_EVENT_BD_L, 8), ARC(FILE_EVENT_BD_L, 9), 0, 0 };
    return ev_cmn_bg_char_init(obj, &dat);
}

// XBOX 0x000df0b0 PC 0x004dbfa0
int ev_building0_bd07_candle_exec(sfObj *obj)
{
    ev_cmn_bg_char_DispSwitch(obj, EVENT_FLAG_IS_ON(EVENT_CANDLE_BACK));
    ev_cmn_bg_char_exec(obj);
    return 1;
}

/* "valley": the volleyball */
// XBOX 0x000df0e0 PC 0x004dbfd0
int ev_building0_bd08_valley_init(sfObj *obj)
{
    _evBgCharData dat = { ARC(FILE_EVENT_BD_L, 4), ARC(FILE_EVENT_BD_L, 5), 0, 0 };
    return ev_cmn_bg_char_init(obj, &dat);
}

// XBOX 0x000df110 PC 0x004dc000
int ev_building0_bd08_valley_exec(sfObj *obj)
{
    ev_cmn_bg_char_DispSwitch(obj, EVENT_FLAG_IS_ON(EVENT_VOLLEYBALL_BACK));
    ev_cmn_bg_char_exec(obj);
    return 1;
}

/* also in scene 28 */
// XBOX 0x000df140 PC 0x004dc030
int ev_building0_bd23_cat_init(sfObj *obj)
{
    _evBgCharData dat = { ARC(FILE_EVENT_BD_L, 2), ARC(FILE_EVENT_BD_L, 3), 0, 0 };
    return ev_cmn_bg_char_init(obj, &dat);
}

// XBOX 0x000df170 PC 0x004dc060
int ev_building0_bd23_cat_exec(sfObj *obj)
{
    ev_cmn_bg_char_DispSwitch(obj, EVENT_FLAG_IS_ON(EVENT_CAT_BACK));
    ev_cmn_bg_char_exec(obj);
    return 1;
}

// XBOX 0x000df1a0 PC 0x004dc090
int ev_building0_bd14_ball_init(sfObj *obj)
{
    _evBgCharData dat = { ARC(FILE_EVENT_BD_L, 0), ARC(FILE_EVENT_BD_L, 1), 0, 0 };
    return ev_cmn_bg_char_init(obj, &dat);
}

// XBOX 0x000df1d0 PC 0x004dc0c0
int ev_building0_bd14_ball_exec(sfObj *obj)
{
    ev_cmn_bg_char_DispSwitch(obj, EVENT_FLAG_IS_ON(EVENT_BALL_BACK));
    ev_cmn_bg_char_exec(obj);
    return 1;
}

/* ---------------------------------------------------------------- small ones */

/* "kami", paper: the newspaper on the ground of scene 20 */
// XBOX 0x000df200 PC 0x004dc0f0
int ev_building0_bd20_kami_init(sfObj *obj)
{
    _evCmnBgObjData dat = { ARC(FILE_BD20, 5), ARC(FILE_BD20, 6), BD_GLOBAL_EMT };
    return ev_cmn_bg_obj_init(obj, &dat);
}

/* Events that only set the flags of their number: 2245 EVENT_CLOCK_STARTED (game_building.c starts it), 2246 EVENT_CLOCK_GOES, in
   scene 24. But game_building.c sets that flag itself in any other scene, a few frames after 2245; the four things belong in other scenes, so 2246
   comes too late. ev_building0_bd_null is not used. */
_EventDriver ev_building0_bd24_2246 = { 2246, 0, 0, ev_cmn_flagset_val0 };
_EventDriver ev_building0_bd_null = { 0, 0, 0, ev_cmn_flagset_val0 };
_EventDriver ev_building0_bd_2245 = { 2245, 0, 0, ev_cmn_flagset_val0 };

/* ---------------------------------------------------------------- 2249, 3152, 3153: a sound, until the newspaper is read

   On the second visit a sound plays until Henry has read the newspaper in scene 20. ..._01 is for scenes 19 and 20 (sfObj.kind 0 and 1), where it
   comes from a place, ..._02 for scene 23, where it comes from everywhere. Then ..._03 starts another one in scene 20 (BD_2249_BGM). The events of
   the first never end by themselves, only with the scene. */

#define BD_2249_SE 0xc80b
#define BD_2249_BGM 0x4ef7
typedef struct { int se_slot; } Bd2249Work;     /* -1: no sound */
#define BD_2249_STEP_BEGIN 0                    /* sfObj.step of ..._01 and ..._02; after BD_2249_STEP_PLAY it is silent */
#define BD_2249_STEP_PLAY 1

// XBOX 0x000df230 PC 0x004dc120
static int ev_building0_bd_2249_03_exec(sfObj *obj)
{
    sfSdCallEx(BD_2249_BGM, SD_TRACK_AUTO, 0.3f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
    return 1;
}

// XBOX 0x000df250 PC 0x004dc140
static int ev_building0_bd_2249_01_exec(sfObj *obj)
{
    Bd2249Work *wk;
    sgVec4 pos[2] = { { -1500.0f, 1600.0f, 0.0f, 1.0f }, { -1500.0f, 0.0f, 0.0f, 1.0f } };             /* scene 19, scene 20 */

    wk = (Bd2249Work *)obj->work_pt0;
    switch (obj->step) {
    case BD_2249_STEP_BEGIN:
        wk->se_slot = sfSePosCallEx(BD_2249_SE, 0.3f, pos[obj->kind], 0, 0, 4000.0f, 1);
        obj->step++;
        break;
    case BD_2249_STEP_PLAY:
        if (wk->se_slot != -1) sfSePosChangeEx(BD_2249_SE, 0.3f, pos[obj->kind], 0, 0, 4000.0f, wk->se_slot);
        if (EVENT_FLAG_CHECK(EVENT_BD20_NEWSPAPER_READ)) {
            sfSeStop(BD_2249_SE, wk->se_slot);
            wk->se_slot = -1;
            obj->step++;
        }
        break;
    }
    return 0;
}

// XBOX 0x000df360 PC 0x004dc250
static int ev_building0_bd_2249_02_exec(sfObj *obj)
{
    Bd2249Work *wk;

    wk = (Bd2249Work *)obj->work_pt0;
    switch (obj->step) {
    case BD_2249_STEP_BEGIN:
        wk->se_slot = sfSeCallEx(BD_2249_SE, 1.0f, 0.0f, 0, 1);
        obj->step++;
        break;
    case BD_2249_STEP_PLAY:
        if (wk->se_slot != -1) sfSeChangeEx(BD_2249_SE, 1.0f, 0.0f, 0, wk->se_slot);
        if (EVENT_FLAG_CHECK(EVENT_BD20_NEWSPAPER_READ)) {
            sfSeStop(BD_2249_SE, wk->se_slot);
            wk->se_slot = -1;
            obj->step++;
        }
        break;
    }
    return 0;
}

// XBOX 0x000df3f0 PC 0x004dc2e0
static int ev_building0_bd_2249_01_init(sfObj *obj)
{
    Bd2249Work *wk;

    wk = (Bd2249Work *)sfObjWorkAllocateAlign16(obj, sizeof(Bd2249Work));
    obj->work_pt0 = (sfWork *)wk;
    wk->se_slot = -1;
    return 1;
}

/* Leaving scene 19 or 20 also stops the sound of ..._03. */
// XBOX 0x000df420 PC 0x004dc310
static int ev_building0_bd_2249_01_end(sfObj *obj)
{
    Bd2249Work *wk;

    wk = (Bd2249Work *)obj->work_pt0;
    if (wk->se_slot != -1) {
        sfSeStop(BD_2249_SE, wk->se_slot);
        wk->se_slot = -1;
    }
    sfSdStop(BD_2249_BGM, SD_FADE_AT_ONCE);
    return 1;
}

// XBOX 0x000df460 PC 0x004dc350
static int ev_building0_bd_2249_02_end(sfObj *obj)
{
    Bd2249Work *wk;

    wk = (Bd2249Work *)obj->work_pt0;
    if (wk->se_slot != -1) {
        sfSeStop(BD_2249_SE, wk->se_slot);
        wk->se_slot = -1;
    }
    return 1;
}

_EventDriver ev_building0_bd20_2249_03 = { 3153, 0, 0, ev_building0_bd_2249_03_exec };
_EventDriver ev_building0_bd20_2249_01 = {
    2249, 0, ev_building0_bd_2249_01_init, ev_building0_bd_2249_01_exec, 0, ev_building0_bd_2249_01_end
};
_EventDriver ev_building0_bd20_2249_02 = {
    3152, 0, ev_building0_bd_2249_01_init, ev_building0_bd_2249_02_exec, 0, ev_building0_bd_2249_02_end
};

/* ---------------------------------------------------------------- scene 11 */

// XBOX 0x000df490 PC 0x004dc380
int ev_building0_bd11_dropliquid_init(sfObj *obj)
{
    DropLiquid_MzDropWater(0);
    return 1;
}

/* ---------------------------------------------------------------- 2251: in scene 16 the camera turns to a place high up, with a sound

   On the first visit, at one place of scene 16. The camera stays where it is and turns; Henry stands still meanwhile and nothing can hurt him. */

typedef struct {
    int sd_track;                               /* 00 never read */
    sgVec4 ViewVec;                             /* 04 where the camera looks: a direction */
    sgVec4 ViewOmegaVec;                        /* 14 how fast it turns, as a vector */
    sgVec4 WatchTgtPos;                         /* 24 */
    sgVec4 CamPos;                              /* 34 */
    float MaxOmega;                             /* 44 these three: FilterCameraMove_ViewSmooth */
    float RotAcclVal;                           /* 48 */
    float DragCoffForYaw;                       /* 4c */
    float counter;                              /* 50 seconds */
} Bd2251Work;                                   /* 0x54 bytes */
#define BD_2251_BGM 0x4efa
#define BD_2251_STEP_SOUND 0                    /* sfObj.step */
#define BD_2251_STEP_WAIT 1
#define BD_2251_STEP_TURN 2
#define BD_2251_STEP_END 3

// XBOX 0x000df4a0 PC 0x004dc390
static int ev_building0_bd16_2251_init(sfObj *obj)
{
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(Bd2251Work));
    PlayerUIMotionStop();
    PlayerSetGotmode();
    return 1;
}

// XBOX 0x000df4d0 PC 0x004dc3c0
static int ev_building0_bd16_2251_exec(sfObj *obj)
{
    static sgVec4 target_pos = { 0.0f, -8800.0f, -800.0f, 0.0f };               /* 44 m up */
    int ret = 0;
    Bd2251Work *wk;

    if (obj->work_pt0) wk = (Bd2251Work *)obj->work_pt0;

    switch (obj->step) {
    case BD_2251_STEP_SOUND: {
        sgVec4 targetVec;

        sgVectorCopy(wk->ViewOmegaVec, sg_vector_zero);
        sgVectorCopy(wk->WatchTgtPos, target_pos);
        wk->MaxOmega = 8.0f;
        wk->RotAcclVal = 1.2f;
        wk->DragCoffForYaw = 10.0f;
        CameraEngine_GetCameraPosition(wk->CamPos);
        sgVector3Sub(targetVec, target_pos, wk->CamPos);
        sfSdCallEx(BD_2251_BGM, SD_TRACK_AUTO, 1.0f, sgMathAtanV(targetVec), SD_VOL_FIXED, SD_STOP_NEVER);
        wk->sd_track = sdGetTrackNo(BD_2251_BGM);
        wk->counter = 0.0f;
        obj->step++;
        break;
    }

    case BD_2251_STEP_WAIT:                     /* half a second later the camera */
        wk->counter += sfSysEnvSPF();
        if (wk->counter < 0.5f) break;
        CameraEngine_GetViewVector(wk->ViewVec);
        CameraEngine_GetCameraPosition(wk->CamPos);
        wk->counter = 0.0f;
        obj->step++;
    /* fall through */
    case BD_2251_STEP_TURN: {                   /* it turns; 2 seconds after it has come to rest it is over */
        sgVec4 targetPos;

        FilterCameraMove_ViewSmooth(wk->ViewVec, wk->ViewOmegaVec, wk->WatchTgtPos, wk->CamPos, wk->MaxOmega, wk->RotAcclVal,
                                    wk->DragCoffForYaw);
        sgVector3Add(targetPos, wk->CamPos, wk->ViewVec);
        CameraEngine_SetBypassCamera(wk->CamPos, targetPos, CameraEngine_GetViewAngle());
        if (sgVector3Length(wk->ViewOmegaVec) < 0.001f) {
            wk->counter += sfSysEnvSPF();
            if (wk->counter > 2.0f) obj->step++;
        }
        break;
    }

    case BD_2251_STEP_END:
        PlayerUIMotionStart();
        PlayerStopGotmode();
        obj->step++;
        ret = 1;
        break;
    }

    return ret;
}

_EventDriver ev_building0_bd16_2251 = { 2251, 0, ev_building0_bd16_2251_init, ev_building0_bd16_2251_exec };

/* ---------------------------------------------------------------- 2235, 2248: the lock with numbers

   It is at door 32 of the bar, scene 14; 2235 is the event of the first visit, 2248 that of the second. The answer is the end of the bar's telephone
   number, which is another one on the second visit (bar_answer in 3ldk0/ev_3ldk0_etc.c). The game stands still meanwhile: the picture goes dark,
   then pausefunc_ev_panel_main runs in its place until it sets is_panel_func_end. If the answer was wrong, the event sets no flag and can be begun
   again. The water prison has the same lock with other numbers (ev_water0_etc.c). What was pressed is kept by ev_panel.c. */

#define PANEL_FILE ARC(FILE_BD14, 5)            /* its picture */
#define SE_PANEL_BUTTON 0xc420
#define SE_PANEL_WRONG 0xc421
#define SE_PANEL_RIGHT 0xc422
typedef struct {
    EvPanel panel;                              /* 000 */
    sf2dQuad img;                               /* 040 the whole panel */
    sf2dQuad button_img;                        /* 0b8 one button; drawn again for each */
    sf2dQuad asterisk;                          /* 130 stands on the panel's display for a figure */
    sf2dQuad cursor;                            /* 1a8 */
    unsigned char btn_timer;                    /* 220 frames for which the button still looks pressed */
    char pushed_btn;                            /* 221 -1: none */
    unsigned char is_panel_ok;                  /* 222 the answer was right */
    unsigned char step;                         /* 223 PANEL_STEP_... */
    unsigned char step_s;                       /* 224 never read */
    unsigned char is_panel_func_end;            /* 225 */
    unsigned char wait;                         /* 226 frames in PANEL_STEP_RESULT */
} EvPanelWork;                                  /* 0x228 bytes */
enum { PANEL_STEP_BEGIN, PANEL_STEP_FADE_IN, PANEL_STEP_MAIN, PANEL_STEP_RESULT, PANEL_STEP_END = 100 };
#define PASSWORD_STEP_BEGIN 0                   /* sfObj.step of the event around the panel */
#define PASSWORD_STEP_FADE_OUT 1
#define PASSWORD_STEP_PANEL 2
#define PASSWORD_STEP_FADE_IN 3

static EvPanelButton button_atari[PANEL_KEY_MAX] = {            /* "atari": where a button can be hit */
    { 250, 247, 18, 18 }, { 227, 177, 18, 18 }, { 250, 177, 18, 18 }, { 273, 177, 18, 18 },
    { 227, 200, 18, 18 }, { 250, 200, 18, 18 }, { 273, 200, 18, 18 }, { 227, 224, 18, 18 },
    { 250, 224, 18, 18 }, { 273, 224, 18, 18 }, { 227, 247, 18, 18 }, { 273, 247, 18, 18 }
};
static const char answer_f[PANEL_FIGURES] = { 3, 7, 5, 0 };     /* in the first half of the game */
static const char answer_l[PANEL_FIGURES] = { 4, 8, 9, 0 };     /* in the second half */
static EvPanelWork ev_panel_work;

// XBOX 0x000ec080 PC 0x004dc600
static void bg_init(sf2dQuad *img)
{
    sf2dConstruct(img, SF_2D_QUAD);
    sf2dQuadSetXYWH(img, 0.0f, 0.0f, 512.0f, 448.0f);
    sf2dQuadSetColor(img, 0x80606060, 0x80606060, 0x80606060, 0x80606060);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(img, 0, 0, 512, 448);
}

// XBOX 0x000ec0e0 PC 0x004dc660
static void button_img_init(sf2dQuad *img)
{
    sf2dConstruct(img, SF_2D_QUAD);
    sf2dQuadSetXYWH(img, 0.0f, 0.0f, 24.0f, 24.0f);
    sf2dQuadSetColor(img, 0x80606060, 0x80606060, 0x80606060, 0x80606060);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(img, 0, 0, 24, 24);
}

// XBOX 0x000ec140 PC 0x004dc6c0
static void asterisk_init(sf2dQuad *img)
{
    sf2dConstruct(img, SF_2D_QUAD);
    sf2dQuadSetXYWH(img, 0.0f, 0.0f, 24.0f, 24.0f);
    sf2dQuadSetColor(img, 0x80404040, 0x80404040, 0x80404040, 0x80404040);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(img, 0, 0, 24, 24);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(img, SF_2D_QUAD, ALPHA_MIX_80);
}

// XBOX 0x000ec1c0 PC 0x004e9100
static void cursor_init(sf2dQuad *img, float x, float y)
{
    sf2dConstruct(img, SF_2D_QUAD);
    sf2dQuadSetXYWH(img, x, y, 32.0f, 32.0f);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(img, 480, 448, 512, 480);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_GOURAUD);            /* smooth colors from corner to corner; no difference here: all four are the same */
    sf2dQuadSetColor(img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(img, SF_2D_QUAD, ALPHA_MIX_80);
}

static void bg_draw(sf2dQuad *img)
{
    sgTexData *tex;
    unsigned int cbp;

    tex = sf2dGetTex(PANEL_FILE, 0);
    cbp = sf2dGetCBP(PANEL_FILE, 0);
    sf2dSetTexData(img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(img, SF_2D_QUAD, cbp, 0);
    sf2dDraw(img, SF_2D_QUAD);
}

/* The twelve buttons. Their pictures stand side by side in the file, first the two that cannot be pressed; the pressed ones are below. */
// XBOX 0x000df6c0 PC 0x004dc740
static void button_img_draw(sf2dQuad *img, int pushed_number)
{
    sgTexData *tex;
    unsigned int cbp;
    int i;
    EvPanelButton *b;
    float u, v;

    tex = sf2dGetTex(PANEL_FILE, 0);
    cbp = sf2dGetCBP(PANEL_FILE, 0);
    b = button_atari;
    sf2dSetTexData(img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(img, SF_2D_QUAD, cbp, 0);
    for (i = 0; i < sizeof(button_atari) / sizeof(button_atari[0]); b++, i++) {
        v = 448.0f;
        sf2dQuadSetXYWH(img, b->x, b->y, 24.0f, 24.0f);
        if (i == pushed_number) v = 472.0f;
        if (i < 10) u = (i + 2) * 24.0f;
        else u = (i - 10) * 24.0f;
        sf2dQuadSetUV(img, (int)u, (int)v, (int)(u + 24.0f), (int)(v + 24.0f));
        sf2dDraw(img, SF_2D_QUAD);
    }
}

// XBOX 0x000df7e0 PC 0x004dc810
static void asterisk_draw(sf2dQuad *img, int ast_num)
{
    sgTexData *tex;
    unsigned int cbp;
    int i;

    if (ast_num) {
        tex = sf2dGetTex(PANEL_FILE, 0);
        cbp = sf2dGetCBP(PANEL_FILE, 0);
        sf2dSetTexData(img, SF_2D_QUAD, tex, 1, 0);
        sf2dSetClutData(img, SF_2D_QUAD, cbp, 0);
        for (i = 0; i < ast_num; i++) {
            sf2dQuadSetXYWH(img, i * 15.0f + 231.0f, 141.0f, 14.0f, 12.0f);
            sf2dQuadSetUV(img, 288, 448, 302, 460);
            sf2dDraw(img, SF_2D_QUAD);
        }
    }
}

static void cursor_draw(sf2dQuad *img)
{
    sgTexData *tex;
    unsigned int cbp;

    tex = sf2dGetTex(PANEL_FILE, 0);
    cbp = sf2dGetCBP(PANEL_FILE, 0);
    sf2dSetTexData(img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(img, SF_2D_QUAD, cbp, 0);
    sf2dDraw(img, SF_2D_QUAD);
}

static void cursor_set_xy(sf2dQuad *img, float x, float y) { sf2dQuadSetXYWH(img, x, y, 32.0f, 32.0f); }

// XBOX 0x000df890 PC 0x004dc8c0
static void pausefunc_ev_panel_init(void)
{
    memset(&ev_panel_work, 0, sizeof(ev_panel_work));
    ev_panel_init(&ev_panel_work.panel, button_atari, PANEL_BUTTON_MAX, PANEL_FIGURES);
    ev_panel_set_cursor_pos(&ev_panel_work.panel, 256.0f, 224.0f);
    ev_panel_work.btn_timer = 0;
    ev_panel_work.pushed_btn = -1;
    ev_panel_work.is_panel_ok = 0;

    bg_init(&ev_panel_work.img);
    button_img_init(&ev_panel_work.button_img);
    asterisk_init(&ev_panel_work.asterisk);
    cursor_init(&ev_panel_work.cursor, 256.0f, 224.0f);
}

/* Returns whether the figures pressed so far are shown; 0 if there is no pnl. The name is ours: the prototype has no such function.
   MATCH: the check for pnl, which cannot fail here (the one caller hands in the address of a static structure). Certain: the Xbox program
   widens the byte and tests the whole word in pausefunc_ev_panel_draw (movzx eax, test eax, eax). Tried there: the field read in place, with
   and without `val`, and this function without the check: 21 bytes differ each time. With the check the bytes are the program's, in this
   wording (the one ev_panel.c's functions have), with an early return, and with `?:`. Each of the three files with a panel
   (ev_3ldk0_etc.c, ev_building0_etc.c, ev_water0_etc.c) has its own copy; whether the developers had one function for all is not known. */
static __inline int ev_panel_is_number_disp(EvPanel *pnl)
{
    int rtv = 0;
    if (pnl) rtv = pnl->number_disp_ok;
    return rtv;
}

/* The panel, the buttons, below it the figures pressed so far as text, and on the panel's display an asterisk for each. */
// XBOX 0x000df920 PC 0x004dc950
static void pausefunc_ev_panel_draw(void)
{
    static char buf[16];
    int ast_num = 0;
    EvPanelWork *wk = &ev_panel_work;
    int i, val, mes_id;

    bg_draw(&wk->img);
    button_img_draw(&wk->button_img, wk->pushed_btn);
    memset(buf, -1, sizeof(buf));
    ev_panel_get_result(&wk->panel, buf);

    val = ev_panel_is_number_disp(&wk->panel);
    if (val) {
        sfMessageSetFontType(SF_MES_FONT_TYPE_NORMAL);
        for (i = 0; i < sizeof(answer_f); i++) {
            if (buf[i] == -1) continue;
            val = buf[i];
            if (val >= 0 && val <= 9) mes_id = val + MES_DIGIT_0;
            else if (val == 10) mes_id = MES_KEY_STAR;                    /* this and the next are never reached: these two cannot be pressed */
            else if (val == 11) mes_id = MES_KEY_SHARP;
            else mes_id = -1;
            if (mes_id != -1) MessagePut(MES_PACK_COMMON, mes_id, 192 + i * 20, 384);
        }
    }

    for (i = 0; i < PANEL_FIGURES; i++) {
        if (buf[i] != -1) ast_num++;
    }
    asterisk_draw(&wk->asterisk, ast_num);
    cursor_draw(&wk->cursor);
}

/* One frame of the lock, instead of the game (EventPauseFuncSet). */
// XBOX 0x000dfac0 PC 0x004dcaf0
static void pausefunc_ev_panel_main(void)
{
    int f_rtv;
    float x, y;
    EvPanelWork *wk = &ev_panel_work;
    int id;

    sfPadGet(0);
    x = 0.0f;
    y = 0.0f;

    switch (wk->step) {
    case PANEL_STEP_BEGIN:
        sfFilterAutoFadeSetTarget(0, 128 / sfSysEnvFPS());
        GameGuiDispOff();
        wk->step++;
        wk->step_s = 0;
    /* fall through */
    case PANEL_STEP_FADE_IN:
        if (sfFilterAutoFadeCheckEnd()) {
            wk->step++;
            wk->step_s = 0;
        }
        break;

    case PANEL_STEP_MAIN:                       /* the player presses buttons */
        ev_panel_get_cursor_pos(&wk->panel, &x, &y);
        cursor_set_xy(&wk->cursor, x, y);
        if (GamePadChkTrg(0, KEY_ACTION)) {
            id = ev_panel_get_id(&wk->panel);
            if (id != -1) {
                sfSeCallEx(SE_PANEL_BUTTON, 1.0f, 0.0f, 0, 1);
                wk->btn_timer = 4;
                wk->pushed_btn = id;
            }
        }

        f_rtv = ev_panel_exec(&wk->panel);
        if (f_rtv != PANEL_GOES_ON) {
            if (f_rtv == PANEL_FULL) {          /* four figures; otherwise the player breaks off */
                if (ev_panel_check_answer(&wk->panel, (char *)(StageInfoIsLatterHalf() ? answer_l : answer_f))) {
                    sfSeCallEx(SE_PANEL_RIGHT, 1.0f, 0.0f, 0, 1);
                    wk->is_panel_ok = 1;
                } else {
                    sfSeCallEx(SE_PANEL_WRONG, 1.0f, 0.0f, 0, 1);
                }
            }
            wk->wait = 0;
            wk->step++;
            wk->step_s = 0;
        }
        break;

    case PANEL_STEP_RESULT:                     /* half a second, or until a button is pressed */
        if (GamePadChkTrg(0, KEY_ACTION) || GamePadChkTrg(0, KEY_CANCEL) || ++wk->wait > sfSysEnvFPS() / 2) {
            wk->panel.number_disp_ok = 0;
            sfFilterAutoFadeSetTarget(128, 128 / sfSysEnvFPS());
            wk->step = PANEL_STEP_END;
            wk->step_s = 0;
        }
        break;

    case PANEL_STEP_END:
        if (sfFilterAutoFadeCheckEnd()) {
            EventPauseFuncEnd();
            GameGuiDispOn();
            wk->is_panel_func_end = 1;
        }
        break;
    }

    if (wk->btn_timer) {
        wk->btn_timer--;
        if (wk->btn_timer == 0) {
            wk->pushed_btn = -1;
            wk->btn_timer = 0;
        }
    }

    pausefunc_ev_panel_draw();
}

// XBOX 0x000dfd70 PC 0x004dcdc0
static int ev_building0_password_init(sfObj *obj)
{
    _EventInst *inst;

    inst = EventObjEventinst(obj);
    pausefunc_ev_panel_init();
    EventInstSetPlayerStopMatchless(inst, 1);
    return 1;
}

/* Goes dark, stops the game and lets the lock run, comes back out of the dark. */
// XBOX 0x000dfda0 PC 0x004dcdf0
static int ev_building0_password_exec(sfObj *obj)
{
    int rtv = 0;
    _EventInst *inst;

    switch (obj->step) {
    case PASSWORD_STEP_BEGIN:
        sfFilterAutoFadeSetTarget(128, 128 / sfSysEnvFPS());
        obj->step++;
    /* fall through */
    case PASSWORD_STEP_FADE_OUT:
        if (sfFilterAutoFadeCheckEnd()) {
            obj->step++;
            EventPauseSet();
            EventPauseFuncSet(pausefunc_ev_panel_main);
        }
        break;

    case PASSWORD_STEP_PANEL:                   /* the lock runs */
        if (ev_panel_work.is_panel_func_end) {
            EventPauseReset();
            sfFilterAutoFadeSetTarget(0, 128 / sfSysEnvFPS());
            obj->step++;
        }
        break;

    case PASSWORD_STEP_FADE_IN:
        if (sfFilterAutoFadeCheckEnd()) {
            inst = EventObjEventinst(obj);
            if (ev_panel_work.is_panel_ok) EventInstSetDisableFlagSetFinish(inst, 0);
            else EventInstSetDisableFlagSetFinish(inst, 1);
            rtv = 1;
        }
        break;
    }
    return rtv;
}

static int ev_building0_password_draw(sfObj *obj) { return 1; }

// XBOX 0x000dfea0 PC 0x004dcef0
static int ev_building0_password_end(sfObj *obj)
{
    ev_panel_end(&ev_panel_work.panel);
    return 1;
}

_EventDriver ev_building0_password_2235 = {
    2235, 0, ev_building0_password_init, ev_building0_password_exec, ev_building0_password_draw, ev_building0_password_end
};
_EventDriver ev_building0_password_2248 = {
    2248, 0, ev_building0_password_init, ev_building0_password_exec, ev_building0_password_draw, ev_building0_password_end
};

/* ---------------------------------------------------------------- more for the lifts, the clock and scene 16 */

/* One of the ten doors of the lifts that do not move, two for each upper floor and one, at the back, for floor 0. */
// XBOX 0x000dfec0 PC 0x004dcf10
int ev_building0_bd12_elvdoor_init(sfObj *obj)
{
    _evCmnBgObjData dat = { ARC(FILE_BD12, 14), ARC(FILE_BD12, 7), BD_GLOBAL_EMT };
    return ev_cmn_bg_obj_init(obj, &dat);
}

/* Until the clock goes, scene 24 is seen upside down. Only the scene of the second visit has this object. */
// XBOX 0x000dfef0 PC 0x004dcf40
int ev_building0_bd24_camera_func(sfObj *obj)
{
    sgVec4 cam_pos, watch_pos;

    if (!EVENT_FLAG_CHECK(EVENT_CLOCK_GOES)) {
        CameraEngine_GetCameraPosition(cam_pos);
        CameraEngine_GetViewVector(watch_pos);
        sgVector3Add(watch_pos, cam_pos, watch_pos);
        CameraEngine_SetBypassCamera(cam_pos, watch_pos, RAD(80));
        CameraEngine_SetBypassCameraRoll(RAD(180));
    }
    return 1;
}

/* the plate of chaos is there until it is taken */
// XBOX 0x000dff50 PC 0x004dcfc0
int ev_building0_bd16_plate_of_chaos_init(sfObj *obj)
{
    _evBgCharData dat = { ARC(FILE_ITEM_MODEL, 24), ARC(FILE_ITEM_MODEL, 25), 0, 0 };
    return ev_cmn_bg_char_init(obj, &dat);
}

// XBOX 0x000dff80 PC 0x004dcff0
int ev_building0_bd16_plate_of_chaos_exec(sfObj *obj)
{
    ev_cmn_bg_char_DispSwitch(obj, !EVENT_FLAG_CHECK(EVENT_PLATE_OF_CHAOS_TAKEN));
    return ev_cmn_bg_char_exec(obj);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
