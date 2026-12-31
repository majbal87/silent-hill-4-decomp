/* sh4/game/event/text_event.c: an event that shows a text. If the event asks for it (EV_ATTR_SIT_ROT_MESSAGE, EV_ATTR_SIT_MESSAGE), Henry
   bends down first, when the thing lies low, and with the first of the two he also turns to it. Else only the text comes, and so it always is in the
   flat and the tunnel, seen through Henry's eyes. get_item.c and memo_item.c use the same steps, there with both as the rule. */
#include "game_event.h"

#define AACT(obj) (&((_EventObjWorkTextEvent *)(obj)->event_work)->aact)

static int end_ret;                             /* the answer of this frame; 1: over */
static sfObj *now_obj;
static EventFunc *functbl;                      /* the steps, one of the two tables below */

// XBOX 0x000d53d0 PC 0x004d20e0
int textevent_func_init(sfObj *obj)
{
    PlayerUIMotionStop();
    return 1;
}

static int textevent_func_matchless_enable(sfObj *obj)
{
    _EventObjWorkAutoAction *aact = AACT(obj);
    PlayerSetGotmode();
    PlayerSetInvincible();
    aact->matchless = 1;
    return 1;
}

static int textevent_func_matchless_disable(sfObj *obj)
{
    _EventObjWorkAutoAction *aact = AACT(obj);

    if (aact->matchless) {
        PlayerStopGotmode();
        PlayerStopInvincible();
        aact->matchless = 0;
    }
    return 1;
}

/* turns the player to the thing, if the event wants that. 1: he looks at it, and is down if he had to bend */
// XBOX 0x000d53e0 PC 0x004d20f0
int textevent_func_rot(sfObj *obj)
{
    _EventObjWorkAutoAction *aact = AACT(obj);
    int ret;
    int rot_finish;

    PlayerGetCurrentWork();
    ret = 0;
    rot_finish = 0;
    if (aact->rot_msg) {
        if (aact->trg_rot > aact->now_rot) {
            aact->now_rot += aact->rot_spd;
            if (aact->now_rot >= aact->trg_rot) rot_finish = 1;
        } else if (aact->trg_rot < aact->now_rot) {
            aact->now_rot -= aact->rot_spd;
            if (aact->now_rot <= aact->trg_rot) rot_finish = 1;
        } else {
            rot_finish = 1;
        }
    } else {
        rot_finish = 1;
    }
    if (rot_finish) {
        if (aact->rot_msg) aact->now_rot = aact->trg_rot;
        if (aact->sitdown) {
            if (PlayerUIItemMotionGetStatus() == ITEM_MOTION_STAT_GETTING) {
                textevent_func_matchless_enable(obj);
                ret = 1;
            }
        } else {
            textevent_func_matchless_enable(obj);
            ret = 1;
        }
    }
    PlayerSetAngleY(aact->now_rot, 0);
    return ret;
}

/* the event's own function */
// XBOX 0x000d5710 PC 0x004d2420
int textevent_func_event_exec(sfObj *obj)
{
    _EventObjWorkAutoAction *aact = AACT(obj);

    if (EventCheckEnableEventFunc((_EventController *)obj->event_work)) {
        if (EventFuncExecute((_EventController *)obj->event_work)) {
            if (!aact->subject) textevent_func_standup(obj);
            textevent_func_end(obj);
            aact->after_event_exec = 1;
            aact->end = 1;
            return 1;
        }
    }
    return 0;
}

/* the player bends down if the thing lies less than 90 (45 cm) above his feet */
// XBOX 0x000d5490 PC 0x004d21a0
int textevent_func_sitdown(sfObj *obj)
{
    _EventObjWorkTextEvent *work = (_EventObjWorkTextEvent *)obj->event_work;
    _EventObjWorkAutoAction *aact = &work->aact;
    sgVec4 ppos;

    if (aact->sit_msg) {
        PlayerGetPos(ppos, PlayerGetCurrentType());
        if (ppos[1] - 90.0f < aact->pos[1]) {
            if (work->evctrl.fd_obj_type == GAME_OBJ_TYPE_TEXTEVENT) {
                PlayerUISetCrouchMotionStart();
            } else {
                PlayerUISetItemMotionStart();
            }
            aact->sitdown = 1;
        }
    }
    return 1;
}

// XBOX 0x000d5510 PC 0x004d2230
int textevent_func_standup(sfObj *obj)
{
    if (AACT(obj)->sitdown) {
        return PlayerUISetItemMotionEnd() == 1;
    }
    return 1;
}

// XBOX 0x000d5540 PC 0x004d2260
int textevent_func_end(sfObj *obj)
{
    PlayerUIMotionStart();
    textevent_func_matchless_disable(obj);
    return 1;
}

// XBOX 0x000d5580 PC 0x004d22a0
int textevent_func_cancel(sfObj *obj)
{
    textevent_func_end(obj);
    PlayerUISetItemMotionEnd();
    return 1;
}

// XBOX 0x000d55c0 PC 0x004d22e0
int textevent_subject_func_init(sfObj *obj)
{
    PlayerUIMotionStop();
    textevent_func_matchless_enable(obj);
    return 1;
}

/* 1: the player was hurt */
// XBOX 0x000d55f0 PC 0x004d2310
int textevent_detect_cancel() { return PlayerGetCurrentWork()->damage != 0; }

static EventFunc textevent_func[] = { textevent_func_init, textevent_func_sitdown, textevent_func_rot, textevent_func_event_exec };
static EventFunc textevent_subject_func[] = { textevent_subject_func_init, textevent_func_event_exec };

// XBOX 0x000d5610 PC 0x004d2330
void TextEventInit(sfObj *obj)
{
    GameObjEventData *soeve;
    _EventObjWorkTextEvent *work;
    _EventObjWorkAutoAction *aact;
    sgVec4 trans;
    _EventInst *evinst;

    soeve = GameObjGetWorkEvent(obj);
    work = (_EventObjWorkTextEvent *)obj->event_work;
    aact = &work->aact;
    trans[0] = soeve->x;
    trans[1] = soeve->y;
    trans[2] = soeve->z;
    trans[3] = 1.0f;
    sgVectorCopy(aact->pos, trans);
    aact->rot_spd = RAD(90.0f) / (float)sfSysEnvFPS();
    GetPlayerRotationToTargetXZ(aact->pos, &aact->now_rot, &aact->trg_rot);
    aact->sitdown = 0;
    if (StageInfoSubjectivity()) {
        aact->subject = 1;
        functbl = textevent_subject_func;
    } else {
        evinst = EventObjEventinst(obj);
        if (EventInstAttr(evinst) & EV_ATTR_SIT_ROT_MESSAGE) {
            aact->rot_msg = 1;
            aact->sit_msg = 1;
            aact->subject = 0;
            functbl = textevent_func;
        } else if (EventInstAttr(evinst) & EV_ATTR_SIT_MESSAGE) {
            aact->rot_msg = 0;
            aact->sit_msg = 1;
            aact->subject = 0;
            functbl = textevent_func;
        } else {
            aact->subject = 1;
            functbl = textevent_subject_func;
        }
    }
}

// XBOX 0x000d57a0 PC 0x004d24b0
static void TextEventMainSub(void)
{
    _EventObjWorkAutoAction *aact = AACT(now_obj);

    end_ret = 0;
    aact->timer++;
    if (functbl[aact->step] != textevent_func_event_exec) {
        if (textevent_detect_cancel()) aact->cancel = 1;
    }
    if (aact->cancel) {
        textevent_func_cancel(now_obj);
        end_ret = 1;
    } else {
        if (functbl[aact->step](now_obj)) {
            if (aact->end) end_ret = 1;
            else aact->step++;
        }
    }
}

/* one frame. 1: over */
// XBOX 0x000d5850 PC 0x004d2560
int TextEventMain(sfObj *obj)
{
    now_obj = obj;
    TextEventMainSub();
    return end_ret;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
