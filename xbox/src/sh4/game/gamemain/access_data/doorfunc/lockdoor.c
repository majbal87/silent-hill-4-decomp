/* sh4/game/gamemain/access_data/doorfunc/lockdoor.c: doors that do not simply open. The stages from the subway to the past's apartments have a table
   of them each (doorfunc_*.c); here is what the kinds of locks (LDOOR_...) do: check an event flag, take a key, give a
   message, make a sound, and tell the map. */
#include "player.h"             /* the items; it brings gamemain.h */
#include "game_event.h"
#include "game_misc_map.h"

static int unlock_door_not_erase_exec(sfObj *obj);
static _EventDriver message_door = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd };
static _EventDriver unlock_door = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_unlock_val1_val2 };        /* val: message, item, flag */
static _EventDriver unlock_door_not_erase = { 0, 0, ev_cmn_init_mcd_val0, unlock_door_not_erase_exec };   /* val: message, flag */
static LockDoor *stage_lockdoor[GAME_STAGE_MAX] = { 0, 0, sb_stg_ld, fr_stg_ld, mz_stg_ld, bd_stg_ld, ie_stg_ld, hs_stg_ld, cm_stg_ld };

/* the message, then the event flag of val[1] is set */
// XBOX 0x000ffc30 PC 0x004fd930
static int unlock_door_not_erase_exec(sfObj *obj)
{
    _EventInst *evinst;
    sfWork val;

    if (ev_cmn_exec_mcd(obj)) {
        evinst = EventObjEventinst(obj);
        val = EventInstVal(evinst, 1);
        if (val.si) EVENT_FLAG_ON(val.si);
        return 1;
    }
    return 0;
}

/* opens from one side only; once open, it stays open */
// XBOX 0x000ffc90 PC 0x004fd990
int LockDoorUnlockOnesideTouch(LockDoor *ldoor, int scene_no)
{
    int ret = -1;
    int lock_flag = ldoor->v0.si;

    if (ldoor->v1.si == scene_no) {
        if (EVENT_FLAG_CHECK(lock_flag)) {
            ret = 1;
        } else {
            EVENT_FLAG_ON(lock_flag);
            DoorSeCallKeyUnLock(scene_no, gamew.player_touch_door_no);
            EventDriverSetVal(&message_door, 0, ldoor->v2);
            EventDriverWakeUpEventText(&message_door, 0);
            miscMapDoorSetHistory(gamew.stage, gamew.player_touch_door_no, DOOR_HISTORY_UNLOCKED);
        }
    } else {
        if (EVENT_FLAG_CHECK(lock_flag)) {
            ret = 1;
        } else {
            DoorSeCallKeyLock(scene_no, gamew.player_touch_door_no);
            EventDriverSetVal(&message_door, 0, ldoor->v3);
            EventDriverWakeUpEventText(&message_door, 0);
            miscMapDoorSetHistory(gamew.stage, gamew.player_touch_door_no, DOOR_HISTORY_LOCKED);
        }
    }
    return ret;
}

/* opens from one side with a key; erase_flag: the key is used up */
// XBOX 0x000ffdb0 PC 0x004fda80
static int LockDoorUnlockItemUse(LockDoor *ldoor, int scene_no, int erase_flag)
{
    int ret = -1;
    int lock_flag = ldoor->v0.si;
    int index;
    _EventDriver *ed;

    if (ldoor->v1.si == scene_no) {
        if (EVENT_FLAG_CHECK(lock_flag)) {
            ret = 1;
        } else if (ldoor->v4.si && GameItemPossessionNumberSum(ldoor->v5.si)) {
            index = 0;
            if (erase_flag) ed = &unlock_door;
            else ed = &unlock_door_not_erase;
            DoorSeCallKeyUnLock(scene_no, gamew.player_touch_door_no);
            EventDriverSetVal(ed, index++, ldoor->v4);
            if (erase_flag) EventDriverSetVal(ed, index++, ldoor->v5);
            EventDriverSetVal(ed, index++, ldoor->v0);
            EventDriverWakeUpEventText(ed, 0);
            miscMapDoorSetHistory(gamew.stage, gamew.player_touch_door_no, DOOR_HISTORY_UNLOCKED);
        } else {
            DoorSeCallKeyLock(scene_no, gamew.player_touch_door_no);
            EventDriverSetVal(&message_door, 0, ldoor->v2);
            EventDriverWakeUpEventText(&message_door, 0);
            miscMapDoorSetHistory(gamew.stage, gamew.player_touch_door_no, DOOR_HISTORY_LOCKED);
        }
    } else {
        if (EVENT_FLAG_CHECK(lock_flag)) {
            ret = 1;
        } else {
            DoorSeCallKeyLock(scene_no, gamew.player_touch_door_no);
            EventDriverSetVal(&message_door, 0, ldoor->v3);
            EventDriverWakeUpEventText(&message_door, 0);
            miscMapDoorSetHistory(gamew.stage, gamew.player_touch_door_no, DOOR_HISTORY_LOCKED);
        }
    }
    return ret;
}

// XBOX 0x000fff40 PC 0x004fdc10
static int LockDoorBroken(LockDoor *ldoor, int scene_no)
{
    DoorSeCallBroken(scene_no, gamew.player_touch_door_no);
    EventDriverSetVal(&message_door, 0, ldoor->v0);
    EventDriverWakeUpEventText(&message_door, 0);
    miscMapDoorSetHistory(gamew.stage, gamew.player_touch_door_no, DOOR_HISTORY_BLOCKED);
    return -1;
}

// XBOX 0x000fff90 PC 0x004fdc60
static int LockDoorHardClose(LockDoor *ldoor, int scene_no)
{
    DoorSeCallKeyLock(scene_no, gamew.player_touch_door_no);
    EventDriverSetVal(&message_door, 0, ldoor->v0);
    EventDriverWakeUpEventText(&message_door, 0);
    miscMapDoorSetHistory(gamew.stage, gamew.player_touch_door_no, DOOR_HISTORY_BLOCKED);
    return -1;
}

/* open only while up to three event flags are as they must be; no message */
// XBOX 0x000fffe0 PC 0x004fdcb0
static int LockDoorCondition(LockDoor *ldoor)
{
    if (ldoor->v0.si && (EVENT_FLAG_CHECK(ldoor->v0.si) != 0) != ldoor->v1.si) return -1;
    if (ldoor->v2.si && (EVENT_FLAG_CHECK(ldoor->v2.si) != 0) != ldoor->v3.si) return -1;
    if (ldoor->v4.si && (EVENT_FLAG_CHECK(ldoor->v4.si) != 0) != ldoor->v5.si) return -1;
    return 1;
}

// XBOX 0x00100080 PC 0x004fdd50
static int LockDoorLockMessage(LockDoor *ldoor)
{
    int ret = -1;
    int lock_flag = ldoor->v0.si;

    if (EVENT_FLAG_CHECK(lock_flag)) {
        ret = 1;
    } else {
        EventDriverSetVal(&message_door, 0, ldoor->v1);
        EventDriverWakeUpEventText(&message_door, 0);
        DoorSeCallKeyLock(gamew.scene, gamew.player_touch_door_no);
        miscMapDoorSetHistory(gamew.stage, gamew.player_touch_door_no, DOOR_HISTORY_LOCKED);
    }
    return ret;
}

// XBOX 0x00100100 PC 0x004fddd0
static int LockDoorDataProcess(LockDoor *ldoor, int scene_no)
{
    int ret = -1;

    switch (ldoor->type) {
    case LDOOR_UNLOCK_ONESIDE_TOUCH: ret = LockDoorUnlockOnesideTouch(ldoor, scene_no); break;
    case LDOOR_UNLOCK_ITEM_USE: ret = LockDoorUnlockItemUse(ldoor, scene_no, 1); break;
    case LDOOR_UNLOCK_ITEM_USE_NOT_ERASE: ret = LockDoorUnlockItemUse(ldoor, scene_no, 0); break;
    case LDOOR_BROKEN: ret = LockDoorBroken(ldoor, scene_no); break;
    case LDOOR_HARD_CLOSE: ret = LockDoorHardClose(ldoor, scene_no); break;
    case LDOOR_CONDITION: ret = LockDoorCondition(ldoor); break;
    case LDOOR_LOCK_MESSAGE: ret = LockDoorLockMessage(ldoor); break;
    }
    return ret;
}

int LockDoorDataMain(void) { return 1; }        /* in the tables of scene_doors.h; 0xf1bd0, one with many others */

/* an empty check of the developers: always free */
static int LockDoorCheckPath(void) { return 1; }

/* Is the way free? Without a message. Always 1, because of the empty check */
// XBOX 0x00100180 PC 0x004fde60
int LockDoorCheckThrough(int door_no)
{
    LockDoor *stg_list;
    int ret;

    if (door_no == -1) door_no = gamew.player_touch_door_no;
    stg_list = stage_lockdoor[gamew.stage];
    if (!stg_list) return 1;
    for (; stg_list->door != -1; stg_list++) {
        if (stg_list->door == door_no) {
            ret = LockDoorCheckPath();
            if (ret == -1) return ret;
        }
    }
    return 1;
}

// XBOX 0x001001b0 PC 0x004fde90
int LockDoorCheckThroughAndWakeUpEvent(int door_no)
{
    LockDoor *stg_list;
    int ret;

    if (door_no == -1) door_no = gamew.player_touch_door_no;
    stg_list = stage_lockdoor[gamew.stage];
    if (!stg_list) return 1;
    for (; stg_list->door != -1; stg_list++) {
        if (stg_list->door == door_no) {
            ret = LockDoorDataProcess(stg_list, gamew.scene);
            if (ret == -1) return ret;
        }
    }
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
