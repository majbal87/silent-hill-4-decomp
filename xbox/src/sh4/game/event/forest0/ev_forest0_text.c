/* sh4/game/event/forest0/ev_forest0_text.c: what Henry says about the things he looks at in the forest world, and what goes with a text: doors,
   the candle stands, the doll. Most events are one line, EV_TEXT (game_event.h), and the words are in msg_ev_forest0.c. */
#include "ev_forest0.h"
#include "game_misc_map.h"

_EventDriver ev_forest0_fr16_092 = EV_TEXT(92, MsgForest0_092);
_EventDriver ev_forest0_fr17_094 = EV_TEXT(94, MsgForest0_094);
_EventDriver ev_forest0_fr09_096 = {
    96, ev_cmn_trgchk_unlock_val2, ev_cmn_init_unlock_val0, ev_cmn_exec_unlock_val1_val2, 0,
    0, 0, { (int)MsgForest0_096, ITEM_RUSTY_BLOODY_KEY }
};
_EventDriver ev_forest0_fr22_182_01 = EV_TEXT(182, MsgForest0_182_01);
_EventDriver ev_forest0_fr22_182_02 = EV_TEXT(3091, MsgForest0_182_02);

// XBOX 0x000e3c80 PC 0x004e0ba0
static int ev_forest0_fr22_183_init(sfObj *obj)
{
    sfSeCallEx(SE_STEEL_DOOR_LOCKED, 1.0f, 0.0f, 0, 1);
    return ev_cmn_init_mcd_val0(obj);
}
_EventDriver ev_forest0_fr22_183 = { 183, ev_cmn_trgchk_mcd, ev_forest0_fr22_183_init, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_183 } };

static int ev_forest0_fr22_185_init(sfObj *obj) { return ev_cmn_init_mcd_val0(obj); }

#define SE_MEDAL_SET 50101
#define SE_DOLL_PART_LAID 50103

/* the medal goes into its place */
// XBOX 0x000e3ca0 PC 0x004e0bc0
static int ev_forest0_fr22_185_exec(sfObj *obj)
{
    int ret;

    ret = ev_cmn_exec_mcd(obj);
    if (ret) {
        sfSeCallEx(SE_MEDAL_SET, 1.0f, 0.0f, 0, 1);
        miscItemmenuEraseItemByKind(ITEM_ARMORIAL_MEDAL);
    }
    return ret;
}
_EventDriver ev_forest0_fr22_185 = {
    185, ev_cmn_trgchk_mcd, ev_forest0_fr22_185_init, ev_forest0_fr22_185_exec, 0, 0, 0, { (int)MsgForest0_185 }
};
_EventDriver ev_forest0_fr22_185_move = { 3113, ev_cmn_trgchk_mcd, ev_goto_spiral_with_eileen_init, ev_goto_spiral_with_eileen_exec };

/* the door of scene 19. Later (EVENT_ST02_DOOR_UNLOCKED) it leads to the spiral stairs */
#define FR19_DOOR_STEP_BEGIN 0                  /* sfObj.step while it is locked */
#define FR19_DOOR_STEP_TEXT 1

// XBOX 0x000e3ce0 PC 0x004e0c00
static int ev_forest0_fr19_247_init(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_ST02_DOOR_UNLOCKED)) return ev_goto_spiral_with_eileen_init(obj);
    return ev_cmn_init_mcd_val0(obj);
}

// XBOX 0x000e3d00 PC 0x004e0c20
static int ev_forest0_fr19_247_exec(sfObj *obj)
{
    int ret = 0;

    if (EVENT_FLAG_CHECK(EVENT_ST02_DOOR_UNLOCKED)) {
        ret = ev_goto_spiral_with_eileen_exec(obj);
    } else {
        switch (obj->step) {
        case FR19_DOOR_STEP_BEGIN:
            miscMapDoorSetHistory(GAME_STAGE_FOREST, MAP_MARK_NO_DOOR, DOOR_HISTORY_LOCKED);
            sfSeCallEx(SE_STEEL_DOOR_LOCKED, 1.0f, 0.0f, 0, 1);
            obj->step++;
        /* fall through */
        case FR19_DOOR_STEP_TEXT:
            if (MessageCtrlDtMain()) ret = 1;
            break;
        }
    }
    return ret;
}
_EventDriver ev_forest0_fr19_247 = {
    0, ev_cmn_trgchk_mcd, ev_forest0_fr19_247_init, ev_forest0_fr19_247_exec, 0, 0, 0, { (int)MsgForest0_247 }
};

/* The first time he sees such writing one text, later one of three others.
   On the PC the third never comes, because its random number % 3 is never 2: "Someone carved some kind of weird writing...". */
// XBOX 0x000e3d70 PC 0x004e0c90
static int ev_forest0_frxx_249_init(sfObj *obj)
{
    _EventInst *evinst;

    evinst = EventObjEventinst(obj);
    EventInstSetSitRotMessage(evinst, 1);
    if (EVENT_FLAG_CHECK(EVENT_FR_WRITING_SEEN)) {
        switch (sgMathRandI() % 3) {
        case 0:
            MessageCtrlDtInit((McdData *)MsgForest0_249_02);
            break;
        case 1:
            MessageCtrlDtInit((McdData *)MsgForest0_249_03);
            break;
        case 2:
            MessageCtrlDtInit((McdData *)MsgForest0_249_04);
            break;
        }
    } else {
        MessageCtrlDtInit((McdData *)MsgForest0_249_01);
    }
    return 1;
}

// XBOX 0x000e3e00 PC 0x004e0d20
static int ev_forest0_frxx_249_end(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_FR_WRITING_SEEN)) EVENT_FLAG_ON(EVENT_FR_WRITING_SEEN);
    return 1;
}
_EventDriver ev_forest0_frxx_249 = { 249, ev_cmn_trgchk_mcd, ev_forest0_frxx_249_init, ev_cmn_exec_mcd, 0, ev_forest0_frxx_249_end };

/* the answer yes takes Henry through this door of scene 23 */
#define FR23_DOOR 21

// XBOX 0x000e3e20 PC 0x004e0d40
void ev_forest0_fr23_180_MoveExecute(void)
{
    int *door;
    int next_scene;

    door = GameSceneLinkGetDoor(gamew.scene, FR23_DOOR);
    if (door) {
        gamew.player_touch_door_no = FR23_DOOR;
        EVENT_FLAG_ON(EVENT_FR23_DOOR21_PASSED);
        next_scene = GameSceneLinkDoorNextSceneNo(door);
        GameSetNextSceneDoor(next_scene, FR23_DOOR);
    }
}
_EventDriver ev_forest0_fr23_180 = EV_TEXT(180, MsgForest0_180);

/* the door of scene 20, while it is locked (098 in ev_forest0_etc.c) */
// XBOX 0x000e3e60 PC 0x004e0d80
static int ev_forest0_fr20_098_msg_trgchk(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_FR20_DOOR_OPEN)) return ev_cmn_trgchk_mcd(obj);
    return 0;
}

// XBOX 0x000e3e80 PC 0x004e0da0
static int ev_forest0_fr20_098_msg_init(sfObj *obj)
{
    DoorSeCallKeyLock(SCENE_FR20_HOUSE, FR20_DOOR);
    return ev_cmn_init_mcd_val0(obj);
}
_EventDriver ev_forest0_fr20_098_msg = {
    0, ev_forest0_fr20_098_msg_trgchk, ev_forest0_fr20_098_msg_init, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_LockedKey }
};

/* here the thing of scene 7 falls down */
// XBOX 0x000e3ea0 PC 0x004e0dc0
static int ev_forest0_fr07_thing_trgchk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_FOREST_THING_FALLEN)) return 0;
    return 1;
}

// XBOX 0x000e3eb0 PC 0x004e0dd0
static int ev_forest0_fr07_thing_end(sfObj *obj)
{
    ev_forest0_fr07_thing_fall_start(obj);
    return 1;
}
_EventDriver ev_forest0_fr07_thing = { 0, ev_forest0_fr07_thing_trgchk, 0, 0, 0, ev_forest0_fr07_thing_end };

/* a candle stand: with the torch in his hand he may light the torch at it */
// XBOX 0x000e3ed0 PC 0x004e0df0
static int ev_forest0_candlestand_trgchk(sfObj *obj) { return miscItemmenuGetEquipWeaponKind() == ITEM_CLUB; }

// XBOX 0x000e3ee0 PC 0x004e0e00
static int ev_forest0_candlestand_end(sfObj *obj)
{
    if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) PlayerStickSetFire();
    return 1;
}
_EventDriver ev_forest0_candlestand = {
    2261, ev_forest0_candlestand_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_forest0_candlestand_end, 0, { (int)MsgForest0_2261 }
};

/* ---- scene 23: the doll is put together in the wheelchair. 2262: the memo there; 3162 to 3166: a part is laid down, one event for each; 2268: all
   five are there. It has nothing to do but set its flag (EVENT_DOLL_PARTS_LAID), and then demo 2269 may begin (ev_forest0_demo.c). */

// XBOX 0x000e3f00 PC 0x004e0e20
static int ev_forest0_fr23_2262_init(sfObj *obj)
{
    MessageCtrlDtInit((McdData *)MsgForest0_2262);
    return 1;
}
_EventDriver ev_forest0_fr23_2262 = { 2262, 0, ev_forest0_fr23_2262_init, ev_cmn_exec_mcd };
_EventDriver ev_forest0_fr23_2268 = { 2268, 0, 0, ev_cmn_flagset_val0 };

// XBOX 0x000e3f20 PC 0x004e0e40
static int ev_forest0_fr23_2268_cmn_exec(sfObj *obj)
{
    if (ev_cmn_exec_item_consume(obj)) {
        sfSeCallEx(SE_DOLL_PART_LAID, 1.0f, 0.0f, 0, 1);
        return 1;
    }
    return 0;
}
_EventDriver ev_forest0_fr23_2268_01 = {
    3162, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_forest0_fr23_2268_cmn_exec, 0, 0, 0, { (int)MsgForest0_2268_1, ITEM_DOLLS_HEAD }
};
_EventDriver ev_forest0_fr23_2268_02 = {
    3163, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_forest0_fr23_2268_cmn_exec, 0, 0, 0, { (int)MsgForest0_2268_2, ITEM_DOLLS_RIGHT_ARM }
};
_EventDriver ev_forest0_fr23_2268_03 = {
    3164, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_forest0_fr23_2268_cmn_exec, 0, 0, 0, { (int)MsgForest0_2268_3, ITEM_DOLLS_LEFT_ARM }
};
_EventDriver ev_forest0_fr23_2268_04 = {
    3165, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_forest0_fr23_2268_cmn_exec, 0, 0, 0, { (int)MsgForest0_2268_4, ITEM_DOLLS_RIGHT_LEG }
};
_EventDriver ev_forest0_fr23_2268_05 = {
    3166, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_forest0_fr23_2268_cmn_exec, 0, 0, 0, { (int)MsgForest0_2268_5, ITEM_DOLLS_LEFT_LEG }
};
_EventDriver ev_forest0_fr20_2270 = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_2270 }
};
_EventDriver ev_forest0_fr20_2271 = { 2271, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_2271 } };

/* ---- one text each. "701_03" is probably page 701, text 3 of the developers' list */

_EventDriver ev_forest0_msg_701_01 = EV_TEXT(0, MsgForest0_701_01);
_EventDriver ev_forest0_msg_701_02 = EV_TEXT(0, MsgForest0_701_02);
_EventDriver ev_forest0_msg_701_03 = EV_TEXT(0, MsgForest0_701_03);

/* text 4 from the second time on; the first time 5 */
// XBOX 0x000e3f60 PC 0x004e0e80
static int ev_forest0_msg_701_0405_init(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_FR_TEXT_701_05_SEEN)) MessageCtrlDtInit((McdData *)MsgForest0_701_04);
    else MessageCtrlDtInit((McdData *)MsgForest0_701_05);
    return 1;
}

// XBOX 0x000e3f90 PC 0x004e0eb0
static int ev_forest0_msg_701_0405_end(sfObj *obj)
{
    EVENT_FLAG_ON(EVENT_FR_TEXT_701_05_SEEN);
    return 1;
}
_EventDriver ev_forest0_msg_701_0405 = {
    0, ev_cmn_trgchk_mcd, ev_forest0_msg_701_0405_init, ev_cmn_exec_mcd, 0, ev_forest0_msg_701_0405_end
};
_EventDriver ev_forest0_msg_701_04 = EV_TEXT(0, MsgForest0_701_04);
_EventDriver ev_forest0_msg_701_05 = EV_TEXT(0, MsgForest0_701_05);
_EventDriver ev_forest0_msg_701_06 = EV_TEXT(0, MsgForest0_701_06);
_EventDriver ev_forest0_msg_701_07 = EV_TEXT(0, MsgForest0_701_07);
_EventDriver ev_forest0_msg_702_01 = EV_TEXT(0, MsgForest0_702_01);
_EventDriver ev_forest0_msg_702_02 = EV_TEXT(3199, MsgForest0_702_02);
_EventDriver ev_forest0_msg_709 = EV_TEXT(709, MsgForest0_709);
_EventDriver ev_forest0_msg_702_03 = EV_TEXT(0, MsgForest0_702_03);
_EventDriver ev_forest0_msg_702_04 = EV_TEXT(0, MsgForest0_702_04);
_EventDriver ev_forest0_msg_702_05 = EV_TEXT(0, MsgForest0_702_05);

/* The sign at the doors 8 and 22 of scene 8, read once by itself when he touches one of them. Door 8 opens only after that (doorfunc_fr.c). */
// XBOX 0x000e3fa0 PC 0x004e0ec0
static int ev_forest0_msg_702_05_FirstTouch_trgchk(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_FR08_SIGN_READ)) return ev_cmn_trgchk_mcd(obj);
    return 0;
}

// XBOX 0x000e3fc0 PC 0x004e0ee0
static int ev_forest0_msg_702_05_FirstTouch_end(sfObj *obj)
{
    EVENT_FLAG_ON(EVENT_FR08_SIGN_READ);
    return 1;
}
_EventDriver ev_forest0_msg_702_05_FirstTouch = {
    0, ev_forest0_msg_702_05_FirstTouch_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_forest0_msg_702_05_FirstTouch_end,
    0, { (int)MsgForest0_702_05 }
};
_EventDriver ev_forest0_msg_703_01 = EV_TEXT(0, MsgForest0_703_01);
_EventDriver ev_forest0_msg_703_02 = EV_TEXT(0, MsgForest0_703_02);
_EventDriver ev_forest0_msg_703_03 = EV_TEXT(0, MsgForest0_703_03);
_EventDriver ev_forest0_msg_703_04 = EV_TEXT(0, MsgForest0_703_04);
_EventDriver ev_forest0_msg_704_01 = EV_TEXT(0, MsgForest0_704_01);
_EventDriver ev_forest0_msg_712_01 = EV_TEXT(0, MsgForest0_712_01);
_EventDriver ev_forest0_msg_712_02 = EV_TEXT(0, MsgForest0_712_02);
_EventDriver ev_forest0_msg_712_03 = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_712_03 }
};
_EventDriver ev_forest0_msg_712_04 = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_712_04 }
};
_EventDriver ev_forest0_msg_712_05 = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_712_05 }
};
_EventDriver ev_forest0_msg_712_06 = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_712_06 }
};
_EventDriver ev_forest0_msg_712_07 = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_712_07 }
};
_EventDriver ev_forest0_msg_712_08 = EV_TEXT(0, MsgForest0_712_08);
_EventDriver ev_forest0_msg_712_09 = EV_TEXT(0, MsgForest0_712_09);
_EventDriver ev_forest0_msg_712_10 = EV_TEXT(0, MsgForest0_712_10);
_EventDriver ev_forest0_msg_712_11 = EV_TEXT(0, MsgForest0_712_11);
_EventDriver ev_forest0_msg_712_12 = EV_TEXT(0, MsgForest0_712_12);
_EventDriver ev_forest0_msg_712_13 = EV_TEXT(0, MsgForest0_712_13);
_EventDriver ev_forest0_msg_712_14 = EV_TEXT(0, MsgForest0_712_14);

/* the lake: one text the first time (EVENT_FR_LAKE_SEEN is this event's own flag), one for later, and one for later in the second half of the game */
// XBOX 0x000e3fd0 PC 0x004e0ef0
static int ev_forest0_msg_712_lake_init(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_FR_LAKE_SEEN)) {
        MessageCtrlDtInit((McdData *)MsgForest0_712_15);
    } else if (!EVENT_FLAG_CHECK(EVENT_LATTER_HALF)) {
        MessageCtrlDtInit((McdData *)MsgForest0_712_16);
    } else {
        MessageCtrlDtInit((McdData *)MsgForest0_712_17);
        EVENT_FLAG_ON(EVENT_FR_LAKE_SEEN_LATE);
    }
    return 1;
}
_EventDriver ev_forest0_msg_712_lake = { 2563, ev_cmn_trgchk_mcd, ev_forest0_msg_712_lake_init, ev_cmn_exec_mcd };
_EventDriver ev_forest0_msg_712_18 = EV_TEXT(0, MsgForest0_712_18);
_EventDriver ev_forest0_msg_712_19 = EV_TEXT(0, MsgForest0_712_19);
_EventDriver ev_forest0_msg_712_20 = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_712_20 }
};
_EventDriver ev_forest0_msg_712_21 = EV_TEXT(0, MsgForest0_712_21);
_EventDriver ev_forest0_msg_806_01 = EV_TEXT(0, MsgForest0_806_01);
_EventDriver ev_forest0_msg_712_22 = EV_TEXT(0, MsgForest0_712_22);
_EventDriver ev_forest0_msg_712_23 = EV_TEXT(0, MsgForest0_712_23);
_EventDriver ev_forest0_msg_712_24 = EV_TEXT(0, MsgForest0_712_24);
_EventDriver ev_forest0_msg_candle_stand = EV_TEXT(0, MsgForest0_CandleStand);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
