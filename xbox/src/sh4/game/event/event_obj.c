/* sh4/game/event/event_obj.c: the object of a running event: gets its files, calls its functions, holds the player still and hides the displays
   as the event's attributes say.

   EventObjCreate makes it when the event starts. EventObjConstruct calls the event's init function at once, before the event's files are loaded.
   EventObjExec then fades out if the event wants that, waits for the files, and calls the exec function in every frame until that returns 1; for
   texts, memos and items the steps of text_event.c, memo_item.c and get_item.c stand in between. EventObjDestruct sets the event's flags and calls
   its end function. The memory behind event_work begins with the _EventController for all kinds; EVCTRL(obj) is that. */
// TIE: EventObjConstruct (its bytes depend on how many declarations the headers in front of it hold: docs/xbox/open-functions.md, "Ties")
#include "game_event.h"
#include "camera_3ldk_work.h"

enum {                                          /* _EventController.step */
    EVOBJ_STEP_FADE_OUT,
    EVOBJ_STEP_FADE_OUT_WAIT,                   /* the files are loaded meanwhile */
    EVOBJ_STEP_LOAD,                            /* without a fade: only the files */
    EVOBJ_STEP_3,                               /* not used */
    EVOBJ_STEP_READY,
    EVOBJ_STEP_RUN
};

/* what an item without an event of its own does: asks whether to take it. EventObjConstruct puts the item's message into val[0] */
static _EventDriver evdrv_def_getitem = { 0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd };
static sfObj *wait_loadend_obj;                 /* the event evobj_fade_loadend_wait waits for */

// XBOX 0x000d3930 PC 0x004d0500
_EventInst *EventObjEventinst(sfObj *obj) { return &EVCTRL(obj)->evinst; }

// XBOX 0x000d3940 PC 0x004d0510
_EnforceItemWork *EventObjEnforceitem(sfObj *obj)
{
    if (EVCTRL(obj)->fd_obj_type == GAME_OBJ_TYPE_ITEM) return ((_EventObjWorkGetItem *)obj->event_work)->enforce;
    return 0;
}

/* obj_type: the kind of the place that starts it, evhit; for an event started by a call evhit is 0. Returns 0 if no event may start now or Henry is
   dead. */
// XBOX 0x000d3ff0 PC 0x004d0bd0
sfObj *EventObjCreate(_EventDriver *evdriver, _EventHitWork *evhit, int obj_type)
{
    GameObjSetData objdata;
    sfObj *obj;
    int player;

    if (!EventCheckEnable()) return 0;
    player = PlayerGetCurrentType();
    if (player_ext_info[player].status == PLAYER_STAT_DEAD) return 0;

    objdata.type = GAME_OBJ_TYPE_EVENT;
    objdata.func = EventObjExec;
    objdata.cnst = EventObjConstruct;
    objdata.dest = EventObjDestruct;
    objdata.rend = EventObjDraw;
    objdata.dmy[0].pt = evdriver;
    objdata.dmy[1].pt = evhit;
    objdata.dmy[2].si = obj_type;
    obj = GameObjAdd(&objdata, gamew.scene);
    return obj;
}

/* dmy[0] to [2] of the object's data are what EventObjCreate put there: the _EventDriver, the place and its kind. */
// XBOX 0x000d3960 PC 0x004d0530
void EventObjConstruct(sfObj *obj)
{
    GameObjEventData *soeve;
    sfObj *fd_obj;
    _EventInst *inst;
    _EventObjWork *eveobj;

    soeve = GameObjGetWorkEvent(obj);

    switch (soeve->dmy[2].si) {
    case GAME_OBJ_TYPE_EVENT:
    case GAME_OBJ_TYPE_EVHIT:
        obj->event_work = sfObjWorkAllocate(obj, sizeof(_EventObjWork));
        break;
    case GAME_OBJ_TYPE_TEXTEVENT:
        obj->event_work = sfObjWorkAllocate(obj, sizeof(_EventObjWorkTextEvent));
        break;
    case GAME_OBJ_TYPE_MEMOITEM:
        obj->event_work = sfObjWorkAllocate(obj, sizeof(_EventObjWorkMemoItem));
        break;
    case GAME_OBJ_TYPE_ITEM:
        obj->event_work = sfObjWorkAllocate(obj, sizeof(_EventObjWorkGetItem));
        break;
    }

    EVCTRL(obj)->evdriver = soeve->dmy[0].pt;
    EVCTRL(obj)->fd_obj_type = soeve->dmy[2].si;
    EVCTRL(obj)->obj = obj;
    EVCTRL(obj)->active = 1;
    eveobj = (_EventObjWork *)obj->event_work;
    eveobj->evhit = soeve->dmy[1].pt;

    if (!EV_NO_POINTER(soeve->dmy[1].pt)) {
        fd_obj = ((_EventHitWork *)soeve->dmy[1].pt)->obj;
        if (fd_obj) {                           /* the event takes over what the place was made with; dmy[0] to [2] are overwritten by that */
            obj->kind = fd_obj->kind;
            memcpy(&soeve->x, &GameObjGetWorkEvent(fd_obj)->x, sizeof(GameObjEventData) - sizeof(int));
        }
    }

    if (EVCTRL(obj)->fd_obj_type == GAME_OBJ_TYPE_ITEM && EV_NO_POINTER(EVCTRL(obj)->evdriver)) {
        if (soeve->id3 == ITEM_FINISHER && eveobj->evhit->is_enforce_item) {    /* the sword is stuck in a ghost (PlayerSwordAdd) */
            evdrv_def_getitem.val[0].pt = MsgCommon_QustionGetFinisherEnforce;
        } else {
            evdrv_def_getitem.val[0].pt = GameGetItemMsgCtrlDt(soeve->id3);
        }
        EVCTRL(obj)->evdriver = &evdrv_def_getitem;
    }

    EventInstSetDataFromDriver(&EVCTRL(obj)->evinst, EVCTRL(obj)->evdriver);
    inst = EventObjEventinst(obj);
    EventCtrlLinkAdd(&EVCTRL(obj)->evlink, EVCTRL(obj));
    EventFuncInit(EVCTRL(obj));
    EventFileLoadInit(obj);

    /* a text, a memo, an item: how the player gets to it; and no answer has been given yet */
    switch (EVCTRL(obj)->fd_obj_type) {
    case GAME_OBJ_TYPE_TEXTEVENT:
        TextEventInit(obj);
        MessageCtrlDtInitLastSel();
        break;
    case GAME_OBJ_TYPE_MEMOITEM:
        MemoItemInit(obj);
        MessageCtrlDtInitLastSel();
        break;
    case GAME_OBJ_TYPE_ITEM:
        GetItemInit(obj);
        MessageCtrlDtInitLastSel();
        break;
    }

    /* Both keep texts, memos and items from starting, drive_text also events with files (GamePlayEventConflictSolveAndExecute, EventWakeListAdd). */
    switch (EVCTRL(obj)->fd_obj_type) {
    case GAME_OBJ_TYPE_EVENT:
    case GAME_OBJ_TYPE_EVHIT:
        if (EVCTRL(obj)->evdriver->file) EventHandlerGet()->drive_demo = 1;
        break;
    case GAME_OBJ_TYPE_TEXTEVENT:
    case GAME_OBJ_TYPE_MEMOITEM:
    case GAME_OBJ_TYPE_ITEM:
        EventHandlerGet()->drive_text = 1;
        miscItemmenuHandleLock();
        GameGuiDispOff();
        GamePauseDisable();
        gamew.door_move_disable = 1;
        break;
    }

    /* what the event's init function has asked for */
    if (EventInstAttr(inst) & EV_ATTR_FADE_OUT) EventInstSetPlayerStopMatchless(inst, 1);
    if (EventInstAttr(inst) & EV_ATTR_PLAYER_STOP) PlayerUIMotionStop();
    if (EventInstAttr(inst) & EV_ATTR_PLAYER_MATCHLESS) {
        PlayerSetGotmode();
        PlayerSetInvincible();
    }
    if (EventInstAttr(inst) & EV_ATTR_GUI_ON) GameGuiDispOn();
    if (EventInstAttr(inst) & EV_ATTR_GUI_OFF) GameGuiDispOff();

    if (EventInstAttr(inst) & EV_ATTR_FADE_OUT) {
        GamePauseDisable();
        EVCTRL(obj)->step = EVOBJ_STEP_FADE_OUT;
    } else {
        EVCTRL(obj)->step = EVOBJ_STEP_LOAD;
    }
}

/* The event is over. Its flags are set, for a memo, a text or an item only if no hit on the player stopped it before its own exec function
   was reached; for a text or an item also only if he did not answer a question with no (MessageCtrlDtSelectedAtLast), and for an item if there was
   room for it. */
// XBOX 0x000d3c00 PC 0x004d07e0
void EventObjDestruct(sfObj *obj)
{
    _EventInst *inst;
    _EventObjWorkAutoAction *aact;

    inst = EventObjEventinst(obj);
    EventFileFree(obj);
    EventCtrlLinkDelete(&EVCTRL(obj)->evlink);

    switch (EVCTRL(obj)->fd_obj_type) {
    case GAME_OBJ_TYPE_EVENT:
    case GAME_OBJ_TYPE_EVHIT:
        EventEndFlagSetFinish(EVCTRL(obj));
        break;
    case GAME_OBJ_TYPE_MEMOITEM:
        aact = &((_EventObjWorkMemoItem *)obj->event_work)->aact;
        if (aact->after_event_exec || !aact->cancel) EventEndFlagSetFinish(EVCTRL(obj));
        break;
    case GAME_OBJ_TYPE_TEXTEVENT:
        aact = &((_EventObjWorkTextEvent *)obj->event_work)->aact;
        if (aact->after_event_exec || !aact->cancel) {
            if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) EventEndFlagSetFinish(EVCTRL(obj));
        }
        break;
    case GAME_OBJ_TYPE_ITEM:
        aact = &((_EventObjWorkGetItem *)obj->event_work)->aact;
        if (aact->after_event_exec || !aact->cancel) {
            if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES && !((_EventObjWorkGetItem *)obj->event_work)->full)
                EventEndFlagSetFinish(EVCTRL(obj));
        }
        break;
    }
    EventFuncEnd(EVCTRL(obj));

    /* undoes what the attributes did */
    if (EventInstAttr(inst) & EV_ATTR_FADE_IN) {
        sfFilterAutoFadeSetTarget(0, (int)(128.0f / (float)sfSysEnvFPS() * (1.0f / EventHandlerGet()->fade_in_time)));
    }
    if (EventInstAttr(inst) & EV_ATTR_PLAYER_STOP) PlayerUIMotionStart();
    if (EventInstAttr(inst) & EV_ATTR_PLAYER_MATCHLESS) {
        PlayerStopGotmode();
        PlayerStopInvincible();
    }
    if (!(EventInstAttr(inst) & EV_ATTR_GUI_NOT_ON_AT_END)) GameGuiDispOn();
    miscItemmenuHandleUnlock();
    EventFuncEndExit(EVCTRL(obj));

    switch (EVCTRL(obj)->fd_obj_type) {
    case GAME_OBJ_TYPE_EVENT:
    case GAME_OBJ_TYPE_EVHIT:
        if (EVCTRL(obj)->evdriver->file) EventHandlerGet()->drive_demo = 0;
        break;
    case GAME_OBJ_TYPE_TEXTEVENT:
    case GAME_OBJ_TYPE_MEMOITEM:
    case GAME_OBJ_TYPE_ITEM:
        EventHandlerGet()->drive_text = 0;
        gamew.door_move_disable = 0;
        break;
    }

    GameObjSetDestructor(obj, 0);
    GameObjDestruct(obj);

    if (gamew.next_scene) {                     /* the event sends him to another scene */
        PlayerSetSceneChange();
        GamePauseDisable();
    }
}

/* the game stands still in the dark until the files are there */
// XBOX 0x000d3df0 PC 0x004d09d0
static void evobj_fade_loadend_wait(void)
{
    if (EventFileLoad(wait_loadend_obj)) {
        EventPauseFuncEnd();
        EVCTRL(wait_loadend_obj)->step = EVOBJ_STEP_READY;
    }
}

// XBOX 0x000d3e20 PC 0x004d0a00
void EventObjExec(sfObj *obj)
{
    switch (EVCTRL(obj)->step) {
    case EVOBJ_STEP_FADE_OUT:
        sfFilterAutoFadeSetTarget(0x80, (int)(128.0f / (float)sfSysEnvFPS() * (1.0f / EventHandlerGet()->fade_out_time)));
        EVCTRL(obj)->step = EVOBJ_STEP_FADE_OUT_WAIT;
    /* fall through */
    case EVOBJ_STEP_FADE_OUT_WAIT:
        if (EventFileLoad(obj) && sfFilterAutoFadeCheckEnd()) {
            EVCTRL(obj)->step = EVOBJ_STEP_READY;
        } else if (sfFilterAutoFadeCheckEnd()) {                /* dark, but the files are not there yet */
            wait_loadend_obj = obj;
            EventPauseSet();
            EventPauseFuncSet(evobj_fade_loadend_wait);
        }
        break;

    case EVOBJ_STEP_LOAD:
        if (!EventFileLoad(obj)) break;
        EVCTRL(obj)->step = EVOBJ_STEP_READY;
    /* fall through */
    case EVOBJ_STEP_READY:
        EVCTRL(obj)->exec_enable = 1;
        EVCTRL(obj)->step = EVOBJ_STEP_RUN;
    /* fall through */
    case EVOBJ_STEP_RUN:
        if (!EventCheckEnableEventFunc(EVCTRL(obj))) break;

        switch (EVCTRL(obj)->fd_obj_type) {
        case GAME_OBJ_TYPE_EVENT:
        case GAME_OBJ_TYPE_EVHIT:
            if (EventFuncExecute(EVCTRL(obj))) GameObjDestruct(obj);
            break;
        case GAME_OBJ_TYPE_TEXTEVENT:
            if (TextEventMain(obj)) {
                GameObjDestruct(obj);
                EventHandlerGet()->drive_text = 0;
            }
            break;
        case GAME_OBJ_TYPE_MEMOITEM:
            if (MemoItemMain(obj)) {
                GameObjDestruct(obj);
                EventHandlerGet()->drive_text = 0;
            }
            break;
        case GAME_OBJ_TYPE_ITEM:
            if (GetItemMain(obj)) {
                GameObjDestruct(obj);
                EventHandlerGet()->drive_text = 0;
            }
            break;
        }
        break;
    }
}

// XBOX 0x000d3fc0 PC 0x004d0ba0
void EventObjDraw(sfObj *obj)
{
    if (EventCheckEnableEventFunc(EVCTRL(obj))) EventFuncDraw(EVCTRL(obj));
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
