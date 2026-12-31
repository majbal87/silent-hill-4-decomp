/* sh4/game/event/event_misc.c: small things events need. */
#include "game_event.h"

static GameItem active_trigger_item;
_Hr3ldkAnotherData hr3ldk_another_data;

/* does an event run that wants no subtitles? */
// XBOX 0x000d36c0 PC 0x004d0270
int EventIsThereSubtitleDisableInActive(void)
{
    _EventCtrlLink *now;

    EventCtrlLinkResetPtr();
    while (now = EventCtrlLinkGetPtr(), !EV_NO_POINTER(now)) {
        if (EventInstAttr(&((_EventController *)now->evctrl)->evinst) & EV_ATTR_SUBTITLE_DISABLE) return 1;
    }
    return 0;
}

// XBOX 0x000d3700 PC 0x004d02b0
void EventActiveTriggerItemKeep(GameItem item) { active_trigger_item = item; }
// XBOX 0x000d3710 PC 0x004d02c0
GameItem EventActiveTriggerItem(void) { return active_trigger_item; }
// XBOX 0x000d3720 PC 0x004d02d0
void EventWalterKnockdownSetState(void) { EVENT_FLAG_ON(EVENT_WALTER_KNOCKED_DOWN); }

// XBOX 0x000d3730 PC 0x004d02e0
int ReturnTo3ldkStatus(int stage, int scene, int latter)
{
    int ret = HR3LDK_STAT_NONE;

    switch (stage) {
    case GAME_STAGE_SUBWAY:
        if (latter) ret = HR3LDK_STAT_SUBWAY_LATER;
        else ret = HR3LDK_STAT_SUBWAY;
        break;
    case GAME_STAGE_FOREST:
        if (latter) ret = HR3LDK_STAT_FOREST_LATER;
        else ret = HR3LDK_STAT_FOREST;
        break;
    case GAME_STAGE_WATER:
        if (latter) ret = HR3LDK_STAT_WATER_LATER;
        else ret = HR3LDK_STAT_WATER;
        break;
    case GAME_STAGE_BUILDING:
        if (latter) ret = HR3LDK_STAT_BUILDING_LATER;
        else ret = HR3LDK_STAT_BUILDING;
        break;
    case GAME_STAGE_HOSPITAL:
        ret = HR3LDK_STAT_HOSPITAL;
        break;
    case GAME_STAGE_HOME:
        ret = HR3LDK_STAT_HOME;
        break;
    case GAME_STAGE_PAST_HOME:
        if (scene == SCENE_CM21_OLD_ROOM_302) ret = HR3LDK_STAT_OLD_3LDK;
        else ret = HR3LDK_STAT_PAST_HOME;
        break;
    case GAME_STAGE_SPIRAL:
        if (scene == SCENE_ST01_UNDER_HOSPITAL) ret = HR3LDK_STAT_UNDER_HOSPITAL;
        else if (scene == SCENE_ST02_UNDER_SUBWAY) ret = HR3LDK_STAT_UNDER_SUBWAY;
        else if (scene == SCENE_ST03_UNDER_FOREST) ret = HR3LDK_STAT_UNDER_FOREST;
        else if (scene == SCENE_ST04_UNDER_WATER) ret = HR3LDK_STAT_UNDER_WATER;
        else if (scene == SCENE_ST05_UNDER_BUILDING) ret = HR3LDK_STAT_UNDER_BUILDING;
        else ret = HR3LDK_STAT_NONE;
        break;
    }
    return ret;
}

// XBOX 0x000d3810 PC 0x004d03c0
int EventMiscReturnTo3ldkStatus(void)
{
    if (HoleNotUseTunnle()) return HR3LDK_STAT_NONE;
    if (EVENT_FLAG_CHECK(EVENT_CAME_THROUGH_HOLE)) return HoleReturnTo3ldkStatus();
    return ReturnTo3ldkStatus(hr3ldk_another_data.stage, hr3ldk_another_data.scene, StageInfoIsLatterHalf());
}

// XBOX 0x000d3850 PC 0x004d0400
void EventMiscHr3ldkAnotherDataLoad(void *adr) { hr3ldk_another_data = *(_Hr3ldkAnotherData *)adr; }
// XBOX 0x000d3860 PC 0x004d0410
void EventMiscHr3ldkAnotherDataSave(void *adr) { *(_Hr3ldkAnotherData *)adr = hr3ldk_another_data; }

// XBOX 0x000d3870 PC 0x004d0420
void EventInitAll(void)
{
    EventWakeHandlerInit();
    EventHandlerInit();
    EventHitHandlerInit();
    AfObjEntryInit();
}

// XBOX 0x000d3890 PC 0x004d0440
int EventMiscGetMemoNum(void)
{
    int i;
    int cnt = 0;

    for (i = EVENT_MEMO_FIRST; i < EVENT_MEMO_LAST + 1; i++) {
        if (EVENT_FLAG_CHECK(i)) cnt++;
    }
    return cnt;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
