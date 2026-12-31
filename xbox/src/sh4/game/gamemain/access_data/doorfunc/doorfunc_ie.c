/* sh4/game/gamemain/access_data/doorfunc/doorfunc_ie.c: the locked doors of Henry's apartment house ("IE", house): the table of its locks, which
   lockdoor.c reads, and two doors with functions of their own: that of room 302, seen from the hallway, and Eileen's. */
#include "player.h"             /* the items; it brings gamemain.h */
#include "ev_home0.h"
#include "game_misc_map.h"

/* opened with the key to the apartments from that scene; the key is kept. The flag remembers that the door is open. */
#define MASTER_KEY_DOOR(door, flag, scene) { door, LDOOR_UNLOCK_ITEM_USE_NOT_ERASE, flag, scene, (int)MsgCommon_LockedKey, \
    (int)MsgCommon_BacksideLock, (int)MsgHome0_use_master_key, ITEM_MASTER_KEY_TO_APART }

/* A row: the door, the kind of its lock, then what that kind needs (LDOOR_... in gamemain.h) */
LockDoor ie_stg_ld[37] = {
    { 3, LDOOR_UNLOCK_ITEM_USE, EVENT_IE_DOOR3_UNLOCKED, 3, (int)MsgCommon_LockedKey, (int)MsgCommon_BacksideLock,
      (int)MsgHome0_use_key_of_superintendant, ITEM_KEY_OF_SUPERINTENDANT },
    MASTER_KEY_DOOR(1, EVENT_IE_DOOR1_UNLOCKED, 3),
    MASTER_KEY_DOOR(2, EVENT_IE_DOOR2_UNLOCKED, 3),
    MASTER_KEY_DOOR(6, EVENT_IE_DOOR6_UNLOCKED, 2),
    MASTER_KEY_DOOR(7, EVENT_IE_DOOR7_UNLOCKED, 2),
    MASTER_KEY_DOOR(8, EVENT_IE_DOOR8_UNLOCKED, 2),
    MASTER_KEY_DOOR(9, EVENT_IE_DOOR9_UNLOCKED, 2),
    MASTER_KEY_DOOR(10, EVENT_IE_DOOR10_UNLOCKED, 12),
    MASTER_KEY_DOOR(11, EVENT_IE_DOOR11_UNLOCKED, 12),
    MASTER_KEY_DOOR(12, EVENT_IE_DOOR12_UNLOCKED, 12),
    MASTER_KEY_DOOR(15, EVENT_IE_DOOR15_UNLOCKED, 11),
    MASTER_KEY_DOOR(16, EVENT_IE_DOOR16_UNLOCKED, 11),
    MASTER_KEY_DOOR(17, EVENT_IE_DOOR17_UNLOCKED, 11),
    MASTER_KEY_DOOR(18, EVENT_IE_DOOR18_UNLOCKED, 11),
    MASTER_KEY_DOOR(19, EVENT_IE_DOOR19_UNLOCKED, SCENE_IE24_HALLWAY),
    { 24, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 25, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 26, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 27, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 28, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 29, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 30, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 31, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 32, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 33, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 34, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 35, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 36, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 37, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 38, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 39, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 40, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 41, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 42, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 43, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 44, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { -1 }
};

static int ev_home0_ie24_Msg_118_init(sfObj *obj);
static _EventDriver locked_door_21_first = { 118, 0, ev_home0_ie24_Msg_118_init, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgHome0_118 } };
static _EventDriver locked_door_20_first = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgHome0_119 } };
static _EventDriver locked_door_20_first_addition = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgHome0_119_addition } };
static _EventDriver locked_door_20 = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_LockedKey } };       /* not used */
static _EventDriver unlock_door_20 = {
    0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_unlock_val1_val2, 0, 0, 0, { (int)MsgHome0_use_key_with_doll, ITEM_KEY_WITH_DOLL, EVENT_DOOR_20_OPEN }
};

/* Chooses what Henry says at door 21, the door of his own flat: with the key to the apartments, that even this does not open it; else, while a red
   paper is in its crack, only that it is locked; else that it must be locked from the other side too. */
// XBOX 0x000fefe0 PC 0x004fcc70
static int ev_home0_ie24_Msg_118_init(sfObj *obj)
{
    _EventInst *inst = EventObjEventinst(obj);
    int i;
    int is_paper;

    if (inst) {
        is_paper = 0;
        for (i = 0; i < 6; i++) {
            if (ev_cmn_redpaper_is_disp_ok(i)) {
                is_paper = 1;
                break;
            }
        }
        if (GameItemPossessionNumberSum(ITEM_MASTER_KEY_TO_APART)) {
            EventInstSetValAddr(inst, 0, MsgHome0_118_master_key);
        } else if (is_paper) {
            EventInstSetValAddr(inst, 0, MsgHome0_118_red);
        } else {
            EventInstSetValAddr(inst, 0, MsgHome0_118);
        }
        DoorSeCallKeyLock(gamew.scene, gamew.player_touch_door_no);
    }
    ev_cmn_init_mcd_val0(obj);
    return 1;
}

/* Never opens. */
// XBOX 0x000ff080 PC 0x004fcd10
int DoorCheckAtIe24Door21(void)
{
    EventDriverWakeUpEventText(&locked_door_21_first, 0);
    miscMapDoorSetHistory(gamew.stage, gamew.player_touch_door_no, DOOR_HISTORY_LOCKED);
    return -1;
}

/* Eileen's door. The key on the doll opens it from the hallway, scene 24. From inside it opens once it has been unlocked; before that, nothing
   happens there. */
// XBOX 0x000ff0b0 PC 0x004fcd40
int DoorCheckAtIe24Door20(int scene_no)
{
    int rtv = -1;

    if (scene_no == SCENE_IE24_HALLWAY) {
        if (EVENT_FLAG_CHECK(EVENT_DOOR_20_OPEN)) {
            rtv = 1;
        } else if (GameItemPossessionNumberSum(ITEM_KEY_WITH_DOLL)) {
            DoorSeCallKeyUnLock(scene_no, gamew.player_touch_door_no);
            EventDriverWakeUpEventText(&unlock_door_20, 0);
            miscMapDoorSetHistory(gamew.stage, gamew.player_touch_door_no, DOOR_HISTORY_UNLOCKED);
        } else {
            DoorSeCallKeyLock(scene_no, gamew.player_touch_door_no);
            miscMapDoorSetHistory(gamew.stage, gamew.player_touch_door_no, DOOR_HISTORY_LOCKED);
            /* no difference: both texts are "It's locked." */
            if (!EVENT_FLAG_CHECK(EVENT_IE17_EILEEN_SEEN)) EventDriverWakeUpEventText(&locked_door_20_first, 0);
            else EventDriverWakeUpEventText(&locked_door_20_first_addition, 0);
        }
    } else {
        if (EVENT_FLAG_CHECK(EVENT_DOOR_20_OPEN)) rtv = 1;
    }
    if (rtv == 1) miscMapDoorSetHistory(gamew.stage, gamew.player_touch_door_no, DOOR_HISTORY_PASSED);
    return rtv;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
