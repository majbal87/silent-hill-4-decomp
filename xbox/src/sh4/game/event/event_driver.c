/* sh4/game/event/event_driver.c: reading an event's line in its level's table, and starting an event by a call.
   Without a place of their own: EventDriverEvnum and EventDriverEndFunc (the linker made them one with equal functions of sg_anime.c). */
#define NO_PC_FLOATS                    /* XBOX: of the files ev_panel.c, event_camera.c, event_driver.c the Xbox program has the three numbers of
                                           sh4.h for 2 only. Which ones cannot be told from the program; that ev_panel.c and event_camera.c
                                           have them is a guess */
#include "game_event.h"

static _EventDriver *now_trgchk_evdrv;          /* the event whose trgchk function is being asked */

int EventDriverEvnum(_EventDriver *evdrv)
{
    if (!evdrv) return 0;
    return evdrv->evnum;
}

// XBOX 0x000d1fc0 PC 0x004ceba0
EventFunc EventDriverTriggeCheckFunc(_EventDriver *evdrv)
{
    if (!evdrv) return 0;
    return evdrv->trgchk;
}

// XBOX 0x000d1fd0 PC 0x004cebb0
EventFunc EventDriverInitFunc(_EventDriver *evdrv)
{
    if (!evdrv) return 0;
    return evdrv->init;
}

// XBOX 0x000d1fe0 PC 0x004cebc0
EventFunc EventDriverExecFunc(_EventDriver *evdrv)
{
    if (!evdrv) return 0;
    return evdrv->exec;
}

// XBOX 0x000d1ff0 PC 0x004cebd0
EventFunc EventDriverDrawFunc(_EventDriver *evdrv)
{
    if (!evdrv) return 0;
    return evdrv->draw;
}

EventFunc EventDriverEndFunc(_EventDriver *evdrv)
{
    if (!evdrv) return 0;
    return evdrv->end;
}

// XBOX 0x000d2000 PC 0x004cebe0
unsigned int *EventDriverFileList(_EventDriver *evdrv)
{
    if (!evdrv) return 0;
    return evdrv->file;
}

// XBOX 0x000d2010 PC 0x004cebf0
sfWork EventDriverVal(_EventDriver *evdrv, int num)
{
    sfWork dummy;

    if (!evdrv) {
        dummy.ui = 0;
        return dummy;
    }
    if (num < 0 || num > EVENT_VAL_MAX - 1) num = 0;    /* MATCH: "> EVENT_VAL_MAX - 1"; with ">= EVENT_VAL_MAX" 2 bytes differ */
    return evdrv->val[num];
}

// XBOX 0x000d2030 PC 0x004cec10
void EventDriverSetVal(_EventDriver *evdrv, int num, sfWork uni)
{
    if (!evdrv) return;
    if (num < 0 || num > EVENT_VAL_MAX - 1) num = 0;    /* MATCH: "> EVENT_VAL_MAX - 1"; with ">= EVENT_VAL_MAX" 2 bytes differ */
    evdrv->val[num] = uni;
}

// XBOX 0x000d2050 PC 0x004cec30
void EventDriverSetSelfAtTrgchk(_EventDriver *evdrv) { now_trgchk_evdrv = evdrv; }
// XBOX 0x000d2060 PC 0x004cec40
_EventDriver *EventDriverSelfAtTrgchk(void) { return now_trgchk_evdrv; }

/* notes the event as about to start; trgchk 1: only if its flags and its own function allow it. 1: noted */
static int EventDriverWakeUpEventWithType(_EventDriver *evdriver, int trgchk, int type)
{
    if (EventCheckAlreadyActive(evdriver)) return 0;
    if (trgchk == 1) {
        if (!EventTriggerCheckFlag(evdriver)) return 0;
        if (!EventTriggerCheckFunc(evdriver)) return 0;
    }
    if (EventWakeListAdd(evdriver, 0, type)) return 1;
    return 0;
}

// XBOX 0x000d2070 PC 0x004cec50
int EventDriverWakeUpEvent(_EventDriver *evdriver, int trgchk) { return EventDriverWakeUpEventWithType(evdriver, trgchk, EVENT_TYPE_ETC); }
// XBOX 0x000d20c0 PC 0x004ceca0
int EventDriverWakeUpEventText(_EventDriver *evdriver, int trgchk) { return EventDriverWakeUpEventWithType(evdriver, trgchk, EVENT_TYPE_TEXT); }

/* starts the event at once */
// XBOX 0x000d2110 PC 0x004cecf0
sfObj *EventDriverWakeUpEventForce(_EventDriver *evdriver, int trgchk)
{
    if (EventCheckAlreadyActive(evdriver)) return 0;
    if (trgchk == 1) {
        if (!EventTriggerCheckFlag(evdriver)) return 0;
        if (!EventTriggerCheckFunc(evdriver)) return 0;
    }
    return EventObjCreate(evdriver, 0, GAME_OBJ_TYPE_EVENT);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
