/* sh4/game/event/subway0/ev_subway0_item.c: the subway world's items that ask before they are taken, and those used up at a place. */
#include "ev_subway0.h"

_EventDriver ev_subway0_sb03_083_2 = { 3021, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgSubway0_083_2 } };
_EventDriver ev_subway0_sb20_176 = { 176, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgSubway0_176 } };
_EventDriver ev_subway0_sb24_handle = { 2223, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgSubway0_2223 } };

#define SE_TOYBOX_OPEN 50307
#define SE_VENDING_MACHINE 50309                /* it takes the coin and gives the key */

/* the toy box in scene 18: Henry opens it with the toy key, while the picture is dark, and finds the dirty coin */
#define TOYBOX_STEP_BEGIN 0                     /* sfObj.step */
#define TOYBOX_STEP_FADE_OUT 1
#define TOYBOX_STEP_DARK 2                      /* a second; step_s counts the frames */
#define TOYBOX_STEP_TEXT 3                      /* the first text, still in the dark */
#define TOYBOX_STEP_FADE_IN 4
#define TOYBOX_STEP_COIN 5                      /* the second text, with which he gets the coin */

// XBOX 0x000f1e60 PC 0x004ef010
static int ev_subway0_sb18_2220_exec(sfObj *obj)
{
    int rtv = 0;
    _EventInst *evinst;
    sfWork val;

    switch (obj->step) {
    case TOYBOX_STEP_BEGIN:
        sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
        sfSeCallEx(SE_TOYBOX_OPEN, 1.0f, 0.0f, 0, 1);
        obj->step++;
    /* fall through */
    case TOYBOX_STEP_FADE_OUT:
        if (sfFilterAutoFadeCheckEnd()) {
            obj->step_s = 0;
            miscItemmenuEraseItemByKind(ITEM_TOY_KEY);
            obj->step++;
        }
        break;
    case TOYBOX_STEP_DARK:
        obj->step_s++;
        if (obj->step_s > 30) {
            obj->step++;
            obj->step_s = 0;
        }
        break;
    case TOYBOX_STEP_TEXT:
        if (ev_cmn_exec_mcd(obj)) {
            sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
            obj->step++;
        }
        break;
    case TOYBOX_STEP_FADE_IN:
        if (sfFilterAutoFadeCheckEnd()) {
            evinst = EventObjEventinst(obj);
            val = EventInstVal(evinst, 1);
            MessageCtrlDtInit(val.pt);
            obj->step++;
        }
        break;
    case TOYBOX_STEP_COIN:
        rtv = ev_cmn_exec_mcd(obj);
        break;
    }
    return rtv;
}
_EventDriver ev_subway0_sb18_2220 = {
    2220, 0, ev_cmn_init_mcd_val0, ev_subway0_sb18_2220_exec, 0, 0, 0, { (int)MsgSubway0_2220_0, (int)MsgSubway0_2220_1 }
};

/* the coin, clean by now, goes into the vending machine in scene 21, and the key for scene 24 comes out */
#define VENDING_STEP_BEGIN 0                    /* sfObj.step */
#define VENDING_STEP_FADE_OUT 1
#define VENDING_STEP_TEXT 2                     /* when the picture is back */

// XBOX 0x000f1f90 PC 0x004ef140
static int ev_subway0_sb21_2221_exec(sfObj *obj)
{
    int rtv = 0;

    switch (obj->step) {
    case VENDING_STEP_BEGIN:
        sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
        obj->step++;
    /* fall through */
    case VENDING_STEP_FADE_OUT:
        if (sfFilterAutoFadeCheckEnd()) {
            sfSeCallEx(SE_VENDING_MACHINE, 1.0f, 0.0f, 0, 1);
            miscItemmenuEraseItemByKind(ITEM_1SS_COIN);
            sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
            obj->step++;
        }
        break;
    case VENDING_STEP_TEXT:
        if (sfFilterAutoFadeCheckEnd()) rtv = ev_cmn_exec_mcd(obj);
        break;
    }
    return rtv;
}
_EventDriver ev_subway0_sb21_2221 = { 2221, 0, ev_cmn_init_mcd_val0, ev_subway0_sb21_2221_exec, 0, 0, 0, { (int)MsgSubway0_2221 } };
_EventDriver ev_subway0_sb19_horsewhip = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QuestionHorseWhip } };
_EventDriver ev_subway0_sb25_plate = { 2227, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgSubway0_plate } };
_EventDriver ev_subway0_sb24_key = {
    3186, ev_cmn_trgchk_unlock_val2, ev_cmn_init_unlock_val0, ev_cmn_exec_unlock_val1_val2, 0, 0, 0,
    { (int)MsgSubway0_use_sb24_key, ITEM_SB24_KEY, EVENT_SB_DOOR70_UNLOCKED }
};

/* When the train has moved, scene 22 takes the place of scene 14, and these two items are in the lists of both. Does the item still lie there, or did
   Henry take it in scene 14? */
#define SB14_SERIAL_DRINK 63                    /* a health drink: its ITEM_SERIAL in the list of scene 14 */
#define SB14_SERIAL_CLUB 30                     /* a golf club */

// XBOX 0x000f2030 PC 0x004ef1e0
static int sb14_22_check_63(sfObj *obj)
{
    if (GameGetItemCheckPutDisable(GameGetItemDiasableDataFlagPtr(), GAME_STAGE_SUBWAY, SCENE_SB14_TRAIN, SB14_SERIAL_DRINK)) return 1;
    return 0;
}
_EventDriver ev_sb14_22_check63_drink = {
    0, sb14_22_check_63, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QustionGetHealthDrink }
};

// XBOX 0x000f2050 PC 0x004ef200
static int sb14_22_check_30(sfObj *obj)
{
    if (GameGetItemCheckPutDisable(GameGetItemDiasableDataFlagPtr(), GAME_STAGE_SUBWAY, SCENE_SB14_TRAIN, SB14_SERIAL_CLUB)) return 1;
    return 0;
}
_EventDriver ev_building0_GetNiblick = {
    0, sb14_22_check_30, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgBuilding0_GetNiblick }
};

/* ---- "sp": the weapons that lie in scene 1 in the special game modes (GameSpecialModeItemSelect) */

_EventDriver ev_sp_bottle = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QustionGetWine } };
_EventDriver ev_sp_stungun = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QustionGetStangun } };
_EventDriver ev_sp_bat = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QuestionMetalBat } };
static unsigned int MsgSp_QustionGetScoop[] = MSG_GET_ITEM(MES_PACK_ITEM, 153, 154, ITEM_SCOOP);
_EventDriver ev_sp_scoop = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgSp_QustionGetScoop } };
static unsigned int MsgSp_GetRustyHatchet[] = MSG_GET_ITEM(MES_PACK_ITEM, 157, 158, ITEM_RUSTY_HATCHET);
_EventDriver ev_sp_axe = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgSp_GetRustyHatchet } };
_EventDriver ev_sp_spray = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QustionGetSpray } };
_EventDriver ev_sp_revolver = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QuestionRevolver } };
_EventDriver ev_sp_cutter = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QustionGetCutter } };
static unsigned int MsgSp_GetPick[] = MSG_GET_ITEM(MES_PACK_ITEM, 161, 162, ITEM_PICK_OF_DESPAIR);
_EventDriver ev_sp_pick = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgSp_GetPick } };
static unsigned int MsgSp_GetPipe[] = MSG_GET_ITEM(MES_PACK_ITEM, 47, 48, ITEM_IRON_PIPE);
_EventDriver ev_sp_pipe = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgSp_GetPipe } };
_EventDriver ev_sp_chainsaw = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QuestionChainsaw } };
/* never finished, and nothing uses it: it is the pipe's text and item, and the line below still points to the pipe's */
static unsigned int MsgSp_GetHundgun[] = MSG_GET_ITEM(MES_PACK_ITEM, 47, 48, ITEM_IRON_PIPE);
_EventDriver ev_sp_hundgun = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgSp_GetPipe } };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
