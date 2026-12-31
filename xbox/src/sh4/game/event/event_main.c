/* sh4/game/event/event_main.c: the running events: may one start, its files, its functions, the chain of all that run, and the check, every
   frame, whether the player is at a place where one waits.

   EventPostObjExec, once in every frame, goes through the places of event_hit.c and notes the events that start (event_wake.c). In the same way
   EventTriggerCheckItemUse is asked when the player uses an item. The rest are parts for event_obj.c, whose object runs an event from its
   beginning to its end; between the two stands GamePlayEventConflictSolveAndExecute (game_misc.c), which can still refuse an event. */
#include "game_event.h"
#include "game_camera.h"
#include "camera_3ldk_work.h"
#include "game_effect.h"

static _EventHandler evhandler;
/* STAND-IN, ORDER: these two variables and their function do nothing; they only keep places in memory that the game has (Xbox: 0xbe81cc, 0xbe81d4).
   The numbers in their names are their places in the PC program */
static int unused_fd1980_d, unused_fd1988;
static void unused_event_main(void) { unused_fd1980_d = unused_fd1988 = 0; }
static _EventCtrlLink *evctrl_link_search;      /* where EventCtrlLinkGetPtr stands in the chain */

// XBOX 0x000d2e80 PC 0x004cfa70
int EventSetDisable(void) { return gamew.event_disable = 1; }

// XBOX 0x000d2e90 PC 0x004cfa80
int EventSetEnable(void)
{
    gamew.event_disable = 0;
    return 1;
}

// XBOX 0x000d2ea0 PC 0x004cfa90
int EventCheckEnable(void) { return gamew.event_disable == 0; }
// XBOX 0x000d2eb0 PC 0x004cfaa0
void EventHandlerInit(void) { sgQzero(&evhandler, sizeof(evhandler)); }
// XBOX 0x000d2ec0 PC 0x004cfab0
_EventHandler *EventHandlerGet(void) { return &evhandler; }

// XBOX 0x000d2ed0 PC 0x004cfac0
void EventStageInit(void)
{
    sgQzero(&evhandler, sizeof(evhandler));
    EventHitHandlerInit();
}

/* a new scene: everything is forgotten but the times of the fades */
// XBOX 0x000d2ef0 PC 0x004cfae0
void EventSceneInit(void)
{
    float fade_out_time;
    float fade_in_time;

    fade_out_time = evhandler.fade_out_time;
    fade_in_time = evhandler.fade_in_time;
    sgQzero(&evhandler, sizeof(evhandler));
    evhandler.fade_out_time = fade_out_time;
    evhandler.fade_in_time = fade_in_time;

    EventHitHandlerInit();
    EventWakeHandlerInit();
}

// XBOX 0x000d2f50 PC 0x004cfb30
int EventTriggerCheckFlag(_EventDriver *evdrv)
{
    if (EV_NO_POINTER(evdrv)) return 1;
    return EventFlagCheckMayBegin(evdrv->evnum);
}

/* Asks the event's own trgchk function, which gets no object (0); the event it is asked about is EventDriverSelfAtTrgchk(). */
// XBOX 0x000d2f70 PC 0x004cfb50
int EventTriggerCheckFunc(_EventDriver *evdriver)
{
    EventFunc func;

    if (EV_NO_POINTER(evdriver)) return 1;
    func = EventDriverTriggeCheckFunc(evdriver);
    if (EV_NO_POINTER(func)) return 1;
    EventDriverSetSelfAtTrgchk(evdriver);
    return func(0);
}

/* is the player where evhit waits, and may it start? */
// XBOX 0x000d34f0 PC 0x004d00a0
static int EventTriggerCheckCommon(_EventHitWork *evhit)
{
    sfObj *obj;

    obj = evhit->obj;

    if (EventCheckAlreadyActive(evhit->evdriver)) return 0;
    EventExistenceSet(obj);
    if (!GameObjGetExistence(obj)) return 0;
    if (!ObjHitCheckFunc(obj)) return 0;
    if (!ObjHitPlayerHitCheckDefault(obj)) return 0;
    return 1;
}

/* Notes every event whose place the player is at, but for those that wait for an item (EventWakeListAdd). Returns 1 if there was at least one. */
// XBOX 0x000d3540 PC 0x004d00f0
static int EventTriggerCheck(void)
{
    _EventHitWork *evhit;
    sfObj *obj;
    int ret = 0;

    for (evhit = evhit_handler.first_evhit; evhit; evhit = evhit->next) {
        obj = evhit->obj;
        if (EventHitGameobjTriggerItem(obj)) continue;
        if (!EventTriggerCheckCommon(evhit)) continue;
        ret |= EventWakeListAdd(evhit->evdriver, evhit, EventObjtype2Eventtype(GameObjGetType(obj)));
    }
    if (ret) Camera3ldkAFCancel();
    return ret;
}

/* The player uses an item: notes the first event that waits for it here. Returns 0 if there is none, or if nothing may start now (the player cannot
   act, a demo plays, the picture is dark): the item then does what it always does. */
// XBOX 0x000d35e0 PC 0x004d0190
int EventTriggerCheckItemUse(GameItem item_kind)
{
    _EventHitWork *evhit;
    sfObj *obj;
    int ret = 0;

    if (!PlayerInfoAccessReady()) return 0;
    if (DemoPlayFlag()) {
        if (!DemoHalfDemo()) return 0;
    }
    if (!sfFilterAutoFadeCheckEnd() || !sfFilterAutoFadeCheckFadeNone()) return 0;

    for (evhit = evhit_handler.first_evhit; evhit; evhit = evhit->next) {
        obj = evhit->obj;
        if (!EventHitGameobjTriggerItem(obj)) continue;
        if (item_kind != EventHitGameobjTriggerItem(obj)) continue;
        if (!EventTriggerCheckCommon(evhit)) continue;
        ret |= EventWakeListAdd(evhit->evdriver, evhit, EventObjtype2Eventtype(GameObjGetType(obj)));
        if (ret) {
            EventActiveTriggerItemKeep(item_kind);
            break;
        }
    }
    if (ret) Camera3ldkAFCancel();
    return ret;
}

/* ---------------------------------------------------------------- the files of an event */

#define EVLOAD_BEGIN       0                    /* _EventController.loadstep */
#define EVLOAD_ORDER       1
#define EVLOAD_FADE        2
#define EVLOAD_NOW_LOADING 3
#define EVLOAD_CLEAR       4                    /* waits until no fade runs any more */
#define EVLOAD_END         5

// XBOX 0x000d2fb0 PC 0x004cfb90
void EventFileLoadInit(sfObj *obj)
{
    EVCTRL(obj)->loadstep = EVLOAD_BEGIN;
    EVCTRL(obj)->loadend = 0;
}

/* One frame of loading. Returns 1 when all files are there. If they take longer than the fade, "now loading" is shown until they are there. */
// XBOX 0x000d2fd0 PC 0x004cfbb0
int EventFileLoad(sfObj *obj)
{
    if (EVCTRL(obj)->loadend) return 1;

    switch (EVCTRL(obj)->loadstep) {
    case EVLOAD_BEGIN:                          /* are there any? */
        EVCTRL(obj)->loadfile = EventInstLoadfile(&EVCTRL(obj)->evinst);
        if (EV_NO_POINTER(EVCTRL(obj)->evdriver) || EV_NO_POINTER(EVCTRL(obj)->loadfile)) {
            EVCTRL(obj)->loadend = 1;
            break;
        }
        if (*EVCTRL(obj)->loadfile == EVENT_FILE_END) {
            EVCTRL(obj)->loadend = 1;
            break;
        }
        EVCTRL(obj)->loadstep++;
    /* fall through */
    case EVLOAD_ORDER:                          /* orders them all */
        while (*EVCTRL(obj)->loadfile != EVENT_FILE_END) {
            sfFileLoad(*EVCTRL(obj)->loadfile);
            EVCTRL(obj)->loadfile++;
        }
        EVCTRL(obj)->loadstep++;
    /* fall through */
    case EVLOAD_FADE:                           /* waits for the fade; if they are not there by then ... */
        if (!sfFilterAutoFadeCheckEnd()) break;
        if (sfFileWait(1) == 1) {
            EVCTRL(obj)->loadend = 1;
            break;
        }
        NowLoadingByObj();
        EVCTRL(obj)->loadstep++;
        break;

    case EVLOAD_NOW_LOADING:                    /* ... "now loading" */
        if (sfFileWait(1) == 1) {
            NowLoadingKill();
            EVCTRL(obj)->loadstep++;
        }
        break;

    case EVLOAD_CLEAR:
        if (sfFilterAutoFadeCheckEnd()) EVCTRL(obj)->loadstep++;
        break;

    case EVLOAD_END:
        EVCTRL(obj)->loadend = 1;
        break;
    }

    return EVCTRL(obj)->loadend;
}

// XBOX 0x000d3160 PC 0x004cfd10
int EventFileFree(sfObj *obj)
{
    EVCTRL(obj)->loadfile = EventInstLoadfile(&EVCTRL(obj)->evinst);
    if (EV_NO_POINTER(EVCTRL(obj)->loadfile)) return 1;

    while (*EVCTRL(obj)->loadfile != EVENT_FILE_END) {
        sfFileFree(*EVCTRL(obj)->loadfile);
        EVCTRL(obj)->loadfile++;
    }
    return 1;
}

/* ---------------------------------------------------------------- calling an event's functions. All return 1 when there is none */

// XBOX 0x000d31d0 PC 0x004cfd80
int EventFuncInit(_EventController *evctrl)
{
    EventFunc func;
    if (EV_NO_POINTER(evctrl)) return 1;
    func = EventInstInitFunc(&evctrl->evinst);
    if (EV_NO_POINTER(func)) return 1;
    return func(evctrl->obj);
}

// XBOX 0x000d3210 PC 0x004cfdc0
int EventFuncExecute(_EventController *evctrl)
{
    EventFunc func;
    if (EV_NO_POINTER(evctrl)) return 1;
    func = EventInstExecFunc(&evctrl->evinst);
    if (EV_NO_POINTER(func)) return 1;
    return func(evctrl->obj);
}

// XBOX 0x000d3250 PC 0x004cfe00
int EventFuncDraw(_EventController *evctrl)
{
    EventFunc func;
    if (EV_NO_POINTER(evctrl)) return 1;
    func = EventInstDrawFunc(&evctrl->evinst);
    if (EV_NO_POINTER(func)) return 1;
    return func(evctrl->obj);
}

/* This and EventFuncEndExit never find a function: nothing in the game sets _EventInst.drawaf or .endexitf. */
static int EventFuncDrawAfterfilter(_EventController *evctrl)
{
    EventFunc func;
    if (EV_NO_POINTER(evctrl)) return 1;
    func = EventInstDrawAfFunc(&evctrl->evinst);
    if (EV_NO_POINTER(func)) return 1;
    return func(evctrl->obj);
}

// XBOX 0x000d3290 PC 0x004cfe40
int EventFuncEnd(_EventController *evctrl)
{
    EventFunc func;
    int ret;

    if (EV_NO_POINTER(evctrl)) return 1;
    func = EventInstEndFunc(&evctrl->evinst);
    if (EV_NO_POINTER(func)) {
        evctrl->active = 0;
        return 1;
    }
    ret = func(evctrl->obj);
    if (ret) evctrl->active = 0;
    return ret;
}

// XBOX 0x000d32e0 PC 0x004cfe90
int EventFuncEndExit(_EventController *evctrl)
{
    EventFunc func;
    if (EV_NO_POINTER(evctrl)) return 1;
    func = EventInstEndExitFunc(&evctrl->evinst);
    if (EV_NO_POINTER(func)) return 1;
    return func(evctrl->obj);
}

/* The event is over: sets and clears the event flags that its number stands for (EventFlagSetFinish). */
// XBOX 0x000d3320 PC 0x004cfed0
void EventEndFlagSetFinish(_EventController *evctrl)
{
    if (EV_NO_POINTER(evctrl)) return;
    if (!(EventInstAttr(&evctrl->evinst) & EV_ATTR_NO_FINISH_FLAG)) EventFlagSetFinish(EventInstEventNumber(&evctrl->evinst));
}

// XBOX 0x000d3360 PC 0x004cff10
int EventCheckEnableEventFunc(_EventController *evctrl)
{
    return evctrl->active == 1 && evctrl->loadend == 1 && evctrl->exec_enable == 1;
}

/* ---------------------------------------------------------------- the chain of the running events */

// XBOX 0x000d3380 PC 0x004cff30
void EventCtrlLinkResetPtr(void) { evctrl_link_search = &evhandler.header; }

/* the next event of the chain; at the end 0, and again 0 until EventCtrlLinkResetPtr */
// XBOX 0x000d3390 PC 0x004cff40
_EventCtrlLink *EventCtrlLinkGetPtr(void)
{
    _EventCtrlLink *next = evctrl_link_search->next;

    if (!EV_NO_POINTER(next)) evctrl_link_search = next;
    return next;
}

// XBOX 0x000d33b0 PC 0x004cff60
void EventCtrlLinkAdd(_EventCtrlLink *evlink, _EventController *evctrl)
{
    _EventCtrlLink *now = &evhandler.header;

    while (now->next) now = now->next;
    now->next = evlink;
    evlink->prev = now;
    evlink->next = 0;
    evlink->evctrl = evctrl;
}

// XBOX 0x000d33f0 PC 0x004cffa0
void EventCtrlLinkDelete(_EventCtrlLink *evlink)
{
    _EventCtrlLink *prev = evlink->prev;
    _EventCtrlLink *next = evlink->next;

    if (prev) prev->next = next;
    if (next) next->prev = prev;
}

/* Does this event run already? Two places that have the same _EventDriver count as one event. */
// XBOX 0x000d3410 PC 0x004cffc0
int EventCheckAlreadyActive(_EventDriver *evdrv)
{
    _EventCtrlLink *now;
    _EventController *evctrl;

    EventCtrlLinkResetPtr();
    while (now = EventCtrlLinkGetPtr(), !EV_NO_POINTER(now)) {
        evctrl = now->evctrl;
        if (evctrl->evdriver == evdrv && !(EventInstAttr(&evctrl->evinst) & EV_ATTR_MULTI)) return 1;
    }
    return 0;
}

/* ---------------------------------------------------------------- every frame: before the objects run, after them, after the filters */

// XBOX 0x000d3460 PC 0x004d0010
void EventPreObjExec(void)
{
    if (StageInfoSubjectivity()) AfObjEntryAddMain();
    PlayableSubtitleVariousInit();
}

// XBOX 0x000d36a0 PC 0x004d0250
void EventPostObjExec(void)
{
    EventTriggerCheck();
    if (StageInfoSubjectivity()) AfObjEntryDelete();
    PlayableSubtitleMain();
}

void EventPreObjRender(void) {}
void EventPostObjRender(void) {}

// XBOX 0x000d3480 PC 0x004d0030
void EventDrawAfterfilter(void)
{
    _EventCtrlLink *now;

    EventCtrlLinkResetPtr();
    while (now = EventCtrlLinkGetPtr(), !EV_NO_POINTER(now)) {
        if (EventCheckEnableEventFunc(now->evctrl)) EventFuncDrawAfterfilter(now->evctrl);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
