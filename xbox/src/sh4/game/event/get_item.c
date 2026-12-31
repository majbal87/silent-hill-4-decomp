/* sh4/game/event/get_item.c: an event that gives an item: the steps of a text event (text_event.c), with a look at whether there is room. */
#include "game_event.h"

static int end_ret;                             /* the answer of this frame; 1: over */
static sfObj *now_obj;
static EventFunc *functbl;                      /* the steps, one of the two tables below */

// XBOX 0x000d44e0 PC 0x004d10e0
static int getitem_func_rot(sfObj *obj)
{
    if (((_EventObjWorkGetItem *)obj->event_work)->item_id == ITEM_PICK_OF_HOPE) return 1;
    return textevent_func_rot(obj);
}

/* no room: the event becomes the message that says so */
// XBOX 0x000d4510 PC 0x004d1110
static int getitem_func_fullcheck(sfObj *obj)
{
    _EventObjWorkGetItem *work;
    _EventInst *inst;

    if (GameItemCheckPossessionFull()) {
        work = (_EventObjWorkGetItem *)obj->event_work;
        inst = EventObjEventinst(obj);
        MessageCtrlDtInit((McdData *)MsgCommon_ItemFull);
        EventInstSetTriggerCheckFunc(inst, 0);
        EventInstSetInitFunc(inst, 0);
        EventInstSetExecFunc(inst, ev_cmn_exec_mcd);
        EventInstSetDrawFunc(inst, 0);
        EventInstSetEndFunc(inst, 0);
        EventInstSetDisableFlagSetFinish(inst, 1);
        work->full = 1;
    }
    return 1;
}
static int getitem_func_get_item(sfObj *obj);

// XBOX 0x000d46d0 PC 0x004d12c0
static int getitem_func_event_exec(sfObj *obj)
{
    _EventObjWorkGetItem *work = (_EventObjWorkGetItem *)obj->event_work;
    _EventObjWorkAutoAction *aact = &work->aact;

    if (EventCheckEnableEventFunc((_EventController *)obj->event_work)) {
        if (EventFuncExecute((_EventController *)obj->event_work)) {
            if (!work->full) getitem_func_get_item(obj);
            if (!aact->subject) textevent_func_standup(obj);
            textevent_func_end(obj);
            aact->after_event_exec = 1;
            aact->end = 1;
            return 1;
        }
    }
    return 0;
}

/* if the player said yes: the item no longer lies there */
// XBOX 0x000d4580 PC 0x004d1180
static int getitem_func_get_item(sfObj *obj)
{
    _EventObjWorkGetItem *work = (_EventObjWorkGetItem *)obj->event_work;
    _EnforceItemWork *enforce;

    if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) {
        enforce = EventObjEnforceitem(obj);
        if (!enforce) {
            GameGetItemSetPutDisable(GameGetItemDiasableDataFlagPtr(), gamew.stage, gamew.scene, work->serial_no);
        } else {
            GameGetItemEnforceDataDelete(enforce);
            GameObjDestruct(((_EventObjWorkGetItem *)obj->event_work)->evhit->obj);
        }
    }
    return 1;
}

static EventFunc getitem_func[] = {
    textevent_func_init, textevent_func_sitdown, getitem_func_rot, getitem_func_fullcheck, getitem_func_event_exec
};
static EventFunc getitem_subject_func[] = { textevent_subject_func_init, getitem_func_fullcheck, getitem_func_event_exec };

// XBOX 0x000d45f0 PC 0x004d11f0
void GetItemInit(sfObj *obj)
{
    GameObjEventData *soeve;
    _EventObjWorkGetItem *work;
    _EventObjWorkAutoAction *aact;
    sgVec4 trans;

    soeve = GameObjGetWorkEvent(obj);
    work = (_EventObjWorkGetItem *)obj->event_work;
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
    work->serial_no = soeve->dmy[OBJ_DMY_ITEM_SERIAL].si;
    work->enforce = soeve->dmy[0].pt;
    if (StageInfoSubjectivity()) {
        aact->subject = 1;
        functbl = getitem_subject_func;
    } else {
        aact->rot_msg = 1;
        aact->sit_msg = 1;
        aact->subject = 0;
        functbl = getitem_func;
    }
}

// XBOX 0x000d4740 PC 0x004d1330
static void GetItemMainSub(void)
{
    _EventObjWorkAutoAction *aact = &((_EventObjWorkGetItem *)now_obj->event_work)->aact;

    end_ret = 0;
    aact->timer++;
    if (functbl[aact->step] != getitem_func_event_exec) {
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
// XBOX 0x000d47e0 PC 0x004d13d0
int GetItemMain(sfObj *obj)
{
    now_obj = obj;
    GetItemMainSub();
    return end_ret;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
