/* sh4/game/event/memo_item.c: an event that gives a memo: the steps of a text event (text_event.c), around the memo's own function. */
#include "game_event.h"

static int end_ret;                             /* the answer of this frame; 1: over */
static sfObj *now_obj;
static EventFunc *functbl;                      /* the steps, one of the two tables below */

// XBOX 0x000d4f10 PC 0x004d1c20
static int memo_func_rot(sfObj *obj)
{
    if (((_EventObjWorkMemoItem *)obj->event_work)->item_id == ITEM_SENTINELS_DIARY) return 1;
    return textevent_func_rot(obj);
}

static EventFunc memo_func[] = { textevent_func_init, textevent_func_sitdown, memo_func_rot, textevent_func_event_exec };
static EventFunc memo_subject_func[] = { textevent_subject_func_init, textevent_func_event_exec };

// XBOX 0x000d4f40 PC 0x004d1c50
void MemoItemInit(sfObj *obj)
{
    GameObjEventData *soeve;
    _EventObjWorkMemoItem *work;
    _EventObjWorkAutoAction *aact;
    sgVec4 trans;

    soeve = GameObjGetWorkEvent(obj);
    work = (_EventObjWorkMemoItem *)obj->event_work;
    aact = &work->aact;
    trans[0] = soeve->x;
    trans[1] = soeve->y;
    trans[2] = soeve->z;
    trans[3] = 1.0f;
    sgVectorCopy(aact->pos, trans);
    aact->rot_spd = RAD(90.0f) / (float)sfSysEnvFPS();
    GetPlayerRotationToTargetXZ(aact->pos, &aact->now_rot, &aact->trg_rot);
    aact->sitdown = 0;
    work->item_id = soeve->id3;
    if (StageInfoSubjectivity()) {
        aact->subject = 1;
        functbl = memo_subject_func;
    } else {
        aact->rot_msg = 1;
        aact->sit_msg = 1;
        aact->subject = 0;
        functbl = memo_func;
    }
}

// XBOX 0x000d5010 PC 0x004d1d10
static void MemoItemMainSub(void)
{
    _EventObjWorkAutoAction *aact = &((_EventObjWorkMemoItem *)now_obj->event_work)->aact;

    end_ret = 0;
    aact->timer++;
    if (functbl[aact->step] != textevent_func_event_exec) {
        if (textevent_detect_cancel(aact->timer)) aact->cancel = 1;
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
// XBOX 0x000d50b0 PC 0x004d1db0
int MemoItemMain(sfObj *obj)
{
    now_obj = obj;
    MemoItemMainSub();
    return end_ret;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
