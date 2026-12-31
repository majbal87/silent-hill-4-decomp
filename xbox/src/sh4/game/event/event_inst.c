/* sh4/game/event/event_inst.c: reading and changing a running event. An _EventInst begins as a copy of the event's line in the level's table
   (_EventDriver), so what is changed here holds for this one run. An event finds its own with EventObjEventinst(obj).

   Most attributes (EV_ATTR_...) are looked at only once, right after the event's init function (EventObjConstruct in event_obj.c), so they must be
   set there; those for the end are looked at in EventObjDestruct. */
#include "game_event.h"

// XBOX 0x000d2b50 PC 0x004cf750
void EventInstSetDataFromDriver(_EventInst *inst, _EventDriver *drv) { inst->evdrv = *drv; }
int EventInstEventNumber(_EventInst *inst) { return inst->evdrv.evnum; }
EventFunc EventInstInitFunc(_EventInst *inst) { return inst->evdrv.init; }
// XBOX 0x000d2b80 PC 0x004cf770
EventFunc EventInstExecFunc(_EventInst *inst) { return inst->evdrv.exec; }
// XBOX 0x000d2b90 PC 0x004cf780
EventFunc EventInstDrawFunc(_EventInst *inst) { return inst->evdrv.draw; }
// XBOX 0x000d2ba0 PC 0x004cf790
EventFunc EventInstEndFunc(_EventInst *inst) { return inst->evdrv.end; }
// XBOX 0x000d2bb0 PC 0x004fe300
EventFunc EventInstDrawAfFunc(_EventInst *inst) { return inst->drawaf; }
// XBOX 0x000d2bc0 PC 0x004cf7a0
EventFunc EventInstEndExitFunc(_EventInst *inst) { return inst->endexitf; }
// XBOX 0x000d2bd0 PC 0x004cf7b0
unsigned int *EventInstLoadfile(_EventInst *inst) { return inst->evdrv.file; }

// XBOX 0x000d2be0 PC 0x004cf7c0
sfWork EventInstVal(_EventInst *inst, int num)
{
    if (num < 0 || num > EVENT_VAL_MAX - 1) num = 0;    /* MATCH: "> EVENT_VAL_MAX - 1"; with ">= EVENT_VAL_MAX" 2 bytes differ */
    return inst->evdrv.val[num];
}

// XBOX 0x000d2c10 PC 0x004cf7f0
unsigned int EventInstAttr(_EventInst *inst) { return inst->attr; }
// XBOX 0x00024080 PC 0x004194d0
void EventInstSetEventNumber(_EventInst *inst, int evnum) { inst->evdrv.evnum = evnum; }
void EventInstSetTriggerCheckFunc(_EventInst *inst, EventFunc func) { inst->evdrv.trgchk = func; }
void EventInstSetInitFunc(_EventInst *inst, EventFunc func) { inst->evdrv.init = func; }
// XBOX 0x00029300 PC 0x004cf800
void EventInstSetExecFunc(_EventInst *inst, EventFunc func) { inst->evdrv.exec = func; }
// XBOX 0x000d2c20 PC 0x004cf810
void EventInstSetDrawFunc(_EventInst *inst, EventFunc func) { inst->evdrv.draw = func; }
// XBOX 0x000d2c30 PC 0x004cf820
void EventInstSetEndFunc(_EventInst *inst, EventFunc func) { inst->evdrv.end = func; }
// XBOX 0x000d2c40 PC 0x004cf830
void EventInstSetFileList(_EventInst *inst, unsigned int *filelist) { inst->evdrv.file = filelist; }

/* val[num] = uni. A num that does not exist changes val[0], as in EventInstVal and EventInstSetValAddr. */
// XBOX 0x000d2c50 PC 0x004cf840
void EventInstSetVal(_EventInst *inst, int num, sfWork uni)
{
    if (num < 0 || num > EVENT_VAL_MAX - 1) num = 0;    /* MATCH: "> EVENT_VAL_MAX - 1"; with ">= EVENT_VAL_MAX" 2 bytes differ */
    inst->evdrv.val[num] = uni;
}

/* the same for a pointer */
// XBOX 0x000d2c50 PC 0x004cf840
void EventInstSetValAddr(_EventInst *inst, int num, unsigned int *uni)
{
    if (num < 0 || num > EVENT_VAL_MAX - 1) num = 0;    /* MATCH: "> EVENT_VAL_MAX - 1"; with ">= EVENT_VAL_MAX" 2 bytes differ */
    inst->evdrv.val[num].pt = uni;
}

/* The functions below set (flag 1) or clear (anything else) an attribute. These first two also set the time of the fade, always to 1 second:
   nobody asks for another. */
void EventInstSetStartFadeOut(_EventInst *inst, int flag)
{
    if (flag == 1) inst->attr |= EV_ATTR_FADE_OUT;
    else inst->attr &= ~EV_ATTR_FADE_OUT;
    EventFadeSetFadeOutTime(1.0f);
}

void EventInstSetEndFadeIn(_EventInst *inst, int flag)
{
    if (flag == 1) inst->attr |= EV_ATTR_FADE_IN;
    else inst->attr &= ~EV_ATTR_FADE_IN;
    EventFadeSetFadeInTime(1.0f);
}

// XBOX 0x000d2e20 PC 0x004cfa10
void EventInstSetFadeflag(_EventInst *inst, int flag)
{
    EventInstSetStartFadeOut(inst, flag);
    EventInstSetEndFadeIn(inst, flag);
}

// XBOX 0x000d2c70 PC 0x004cf860
void EventInstSetDisableFlagSetFinish(_EventInst *inst, int flag)
{
    if (flag == 1) inst->attr |= EV_ATTR_NO_FINISH_FLAG;
    else inst->attr &= ~EV_ATTR_NO_FINISH_FLAG;
}

// XBOX 0x000d2c90 PC 0x004cf880
void EventInstSetPlayerStop(_EventInst *inst, int flag)
{
    if (flag == 1) inst->attr |= EV_ATTR_PLAYER_STOP;
    else inst->attr &= ~EV_ATTR_PLAYER_STOP;
}

// XBOX 0x000d2cb0 PC 0x004cf8a0
void EventInstSetPlayerMathless(_EventInst *inst, int flag)
{
    if (flag == 1) inst->attr |= EV_ATTR_PLAYER_MATCHLESS;
    else inst->attr &= ~EV_ATTR_PLAYER_MATCHLESS;
}

// XBOX 0x000d2cd0 PC 0x004cf8c0
void EventInstSetPlayerStopMatchless(_EventInst *inst, int flag)
{
    EventInstSetPlayerStop(inst, flag);
    EventInstSetPlayerMathless(inst, flag);
}

// XBOX 0x000d2d00 PC 0x004cf8f0
void EventInstSetSubtitleDisable(_EventInst *inst, int flag)
{
    if (flag == 1) inst->attr |= EV_ATTR_SUBTITLE_DISABLE;
    else inst->attr &= ~EV_ATTR_SUBTITLE_DISABLE;
}

// XBOX 0x000d2d30 PC 0x004cf920
void EventInstSetGuiDispOff(_EventInst *inst, int flag)
{
    if (flag == 1) inst->attr |= EV_ATTR_GUI_OFF;
    else inst->attr &= ~EV_ATTR_GUI_OFF;
}

// XBOX 0x000d2d60 PC 0x004cf950
void EventInstSetSitRotMessage(_EventInst *inst, int flag)
{
    if (flag == 1) inst->attr |= EV_ATTR_SIT_ROT_MESSAGE;
    else inst->attr &= ~EV_ATTR_SIT_ROT_MESSAGE;
}

// XBOX 0x000d2d90 PC 0x004cf980
void EventInstSetSitMessage(_EventInst *inst, int flag)
{
    if (flag == 1) inst->attr |= EV_ATTR_SIT_MESSAGE;
    else inst->attr &= ~EV_ATTR_SIT_MESSAGE;
}

// XBOX 0x000d2dc0 PC 0x004cf9b0
void EventInstSetGuiDispOnAtEndDisable(_EventInst *inst, int flag)
{
    if (flag == 1) inst->attr |= EV_ATTR_GUI_NOT_ON_AT_END;
    else inst->attr &= ~EV_ATTR_GUI_NOT_ON_AT_END;
}

// XBOX 0x000d2df0 PC 0x004cf9e0
void EventInstSetGuiDispOn(_EventInst *inst, int flag)
{
    if (flag == 1) inst->attr |= EV_ATTR_GUI_ON;
    else inst->attr &= ~EV_ATTR_GUI_ON;
}

/* how long the picture takes to get dark before the event and to come back after it, in seconds; one value for all events */
void EventFadeSetFadeOutTime(float time) { EventHandlerGet()->fade_out_time = time; }
void EventFadeSetFadeInTime(float time) { EventHandlerGet()->fade_in_time = time; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
