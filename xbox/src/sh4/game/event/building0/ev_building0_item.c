/* sh4/game/event/building0/ev_building0_item.c: the things that lie about in the building world. */
#include "ev_building0.h"
#include "enemy.h"

static int ev_building0_bd07_2231_1_a_exec(sfObj *obj);
static int ev_building0_bd07_2231_1_a_end(sfObj *obj);
static int ev_3ldk0_rl02_trgchk_walldepth(sfObj *obj);
_EventDriver ev_building0_bd07_2231_1_A = { 2231, 0, 0, ev_building0_bd07_2231_1_a_exec, 0, ev_building0_bd07_2231_1_a_end };
_EventDriver ev_building0_bd07_2231_1_B = EV_ITEM(3150, MsgBuilding0_2231_02);
_EventDriver ev_building0_bd07_2231_2 = {
    3151, ev_cmn_trgchk_unlock_val2, ev_cmn_init_unlock_val0, ev_cmn_exec_unlock_val1_val2, 0, 0, 0,
    { (int)MsgBuilding0_msg_475_03, ITEM_GHOSTS_KEY, EVENT_BD_DOOR3_UNLOCKED }
};
_EventDriver ev_building0_bd24_2232 = EV_ITEM(2232, MsgBuilding0_2232);
_EventDriver ev_building0_bd08_2233 = {
    2233, ev_cmn_trgchk_unlock_val2, ev_cmn_init_unlock_val0, ev_cmn_exec_unlock_val1_val2, 0, 0, 0,
    { (int)MsgBuilding0_msg_456_05, ITEM_ALBERT_SPORTS_KEY, EVENT_BD_DOOR6_UNLOCKED }
};
_EventDriver ev_building0_bd14_2234 = EV_ITEM(2234, MsgBuilding0_2234);
_EventDriver ev_building0_bd14_2247 = EV_ITEM(2247, MsgBuilding0_2247);
_EventDriver ev_building0_bd03_2236 = EV_ITEM(2236, MsgBuilding0_2236);
_EventDriver ev_building0_bd03_2237 = EV_ITEM(2237, MsgBuilding0_2237);                 /* in scene 7, not 3 */
_EventDriver ev_building0_bd03_2238 = EV_ITEM(2238, MsgBuilding0_2238);
_EventDriver ev_building0_bd03_2239 = EV_ITEM(2239, MsgBuilding0_2239);
_EventDriver ev_building0_bd03_2240 = EV_ITEM(2240, MsgBuilding0_2240);
_EventDriver ev_building0_bd16_2253 = EV_ITEM(2253, MsgBuilding0_2253);
_EventDriver ev_building0_GetDriver = EV_ITEM(0, MsgBuilding0_GetDriver);
_EventDriver ev_building0_GetSpoon = EV_ITEM(0, MsgBuilding0_GetSpoon);
_EventDriver ev_building0_GetMidMashy = EV_ITEM(0, MsgBuilding0_GetMidMashy);
_EventDriver ev_building0_GetMashy = EV_ITEM(0, MsgBuilding0_GetMashy);
_EventDriver ev_building0_GetMashyNiblick = EV_ITEM(0, MsgBuilding0_GetMashyNiblick);
_EventDriver ev_building0_GetPitcher = EV_ITEM(0, MsgBuilding0_GetPitcher);
_EventDriver ev_building0_GetPitchingWedge = EV_ITEM(0, MsgBuilding0_GetPitchingWedge);
_EventDriver ev_building0_GetSandWedge = EV_ITEM(0, MsgBuilding0_GetSandWedge);
_EventDriver ev_water0_mz13_metal_bat = EV_ITEM(0, MsgCommon_QuestionMetalBat);
_EventDriver ev_3ldk0_rl02_get_scoop = {
    0, ev_3ldk0_rl02_trgchk_walldepth, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg3ldk0_QustionGetScoop }
};
_EventDriver ev_hospital0_GetRustyHatchet = EV_ITEM(0, MsgHospital0_GetRustyHatchet);

/* a ghost pinned down by a sword holds the key in his hand: take the key? The sword is the next event, ..._2231_1_B */
#define GHOSTS_KEY_STEP_LOOK 0                  /* sfObj.step: the first text begins, ... */
#define GHOSTS_KEY_STEP_LOOK_TEXT 1             /* ... and is read; the same for the two others */
#define GHOSTS_KEY_STEP_FULL 2                  /* there is no room for the key */
#define GHOSTS_KEY_STEP_FULL_TEXT 3
#define GHOSTS_KEY_STEP_ASK 4                   /* take it? */
#define GHOSTS_KEY_STEP_ASK_TEXT 5

// XBOX 0x000e0ae0 PC 0x004ddac0
static int ev_building0_bd07_2231_1_a_exec(sfObj *obj)
{
    int ret = 0;

    switch (obj->step) {
    case GHOSTS_KEY_STEP_LOOK:
        MessageCtrlDtInit((McdData *)MsgBuilding0_2231_00);
        obj->step = GHOSTS_KEY_STEP_LOOK_TEXT;
    /* fall through */
    case GHOSTS_KEY_STEP_LOOK_TEXT:
        if (MessageCtrlDtMain()) obj->step = GameItemCheckPossessionFull() ? GHOSTS_KEY_STEP_FULL : GHOSTS_KEY_STEP_ASK;
        break;
    case GHOSTS_KEY_STEP_FULL:
        MessageCtrlDtInit((McdData *)MsgCommon_ItemFull);
        obj->step = GHOSTS_KEY_STEP_FULL_TEXT;
    /* fall through */
    case GHOSTS_KEY_STEP_FULL_TEXT:
        ret = MessageCtrlDtMain();
        if (ret) {
            _EventInst *inst = EventObjEventinst(obj);
            EventInstSetDisableFlagSetFinish(inst, 1);
        }
        break;
    case GHOSTS_KEY_STEP_ASK:
        MessageCtrlDtInit((McdData *)MsgBuilding0_2231_01);
        obj->step = GHOSTS_KEY_STEP_ASK_TEXT;
    /* fall through */
    case GHOSTS_KEY_STEP_ASK_TEXT:
        ret = MessageCtrlDtMain();
        if (ret && MessageCtrlDtSelectedAtLast() != MES_ANSWER_YES) {
            _EventInst *inst = EventObjEventinst(obj);
            EventInstSetDisableFlagSetFinish(inst, 1);
        }
        break;
    }
    return ret;
}

// XBOX 0x000e0bc0 PC 0x004ddba0
static int ev_building0_bd07_2231_1_a_end(sfObj *obj)
{
    if (obj->step == GHOSTS_KEY_STEP_ASK_TEXT && MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) EnemyEventHappen(ENEMY_EVENT_GET_GHOSTS_KEY);
    return 1;
}

// XBOX 0x000e0bf0 PC 0x004ddbd0
int ev_building0_bd16_2253_checkfunc(void *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_BD16_DOOR4_TOUCHED) && ev_cmn_objhit_checkfunc_item(obj)) return 1;
    return 0;
}

static int ev_3ldk0_rl02_trgchk_walldepth(sfObj *obj) { return 1; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
