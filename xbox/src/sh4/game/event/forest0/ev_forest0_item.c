/* sh4/game/event/forest0/ev_forest0_item.c: the items and memos of the forest world.
   Without a place of their own, because the linker made them one with equal functions: ev_forest0_dollget_evcamera_trgchk (one with
   ev_forest0_fr_Stickfire_trgchk), Sb22ChainDestruct (one with functions of other levels, 0xf05c0). */
#include "ev_forest0.h"
#include "sys_storage_mc.h"

_EventDriver ev_forest0_fr09_025_GetShovel = { 3108, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_025 } };
_EventDriver ev_forest0_fr16_184 = { 184, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_184 } };

/* the memo in scene 20: Jasper falls silent */
// XBOX 0x000e3ad0 PC 0x004e09f0
static int ev_forest0_fr20_097_init(sfObj *obj)
{
    walk_jasper_touch_memo();
    StreamStop(SD_FADE_0_5_SEC);
    PlayableSubtitleEnd();
    return ev_cmn_init_mcd_val0(obj);
}
_EventDriver ev_forest0_fr20_097 = { 97, 0, ev_forest0_fr20_097_init, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_097 } };
_EventDriver ev_forest0_fr22_181 = { 181, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_181 } };
_EventDriver ev_forest0_fr19_2260 = { 2260, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_2260 } };

/* ---- the five parts of the doll: Henry finds them only with the burning torch in his hand */

// XBOX 0x000e3af0 PC 0x004e0a10
int ev_forest0_fr_Stickfire_trgchk(sfObj *obj) { return PlayerStickCheckFire(); }
int ev_forest0_dollget_evcamera_trgchk(sfObj *obj) { return PlayerStickCheckFire(); }
_EventDriver ev_forest0_fr15_2263 = {
    2263, ev_forest0_fr_Stickfire_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_2263 }
};
_EventDriver ev_forest0_fr01_2264 = {
    2264, ev_forest0_fr_Stickfire_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_2264 }
};
_EventDriver ev_forest0_fr07_2265 = {
    2265, ev_forest0_fr_Stickfire_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_2265 }
};
_EventDriver ev_forest0_fr10_2266 = {
    2266, ev_forest0_fr_Stickfire_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_2266 }
};
_EventDriver ev_forest0_fr18_2267 = {
    2267, ev_forest0_fr_Stickfire_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_2267 }
};

_EventDriver ev_forest0_GetPick = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_GetPick } };
_EventDriver ev_forest0_fr23_708 = { 708, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_708 } };
_EventDriver ev_building0_GetSpadeMashy = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgBuilding0_GetSpadeMashy } };

/* ---- the chain in scene 23, in the second half, as long as Henry has not taken it. The names are from scene 22 of the subway, where it is not */

// XBOX 0x000e3b00 PC 0x004e0a20
int ev_subway0_chain_chk(sfObj *obj) { return !GameItemFlagGet(ITEM_CHAIN); }
_EventDriver ev_subway0_sb22_chain = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QuestionChain } };
typedef struct {
    sfCharacter chara;                          /* 00 */
    int draw_flag;                              /* f0 */
} ChainWork;                                    /* 0x100 bytes */

// XBOX 0x000e3b20 PC 0x004e0a40
void Sb22ChainConstruct(sfObj *obj)
{
    static sgVec4 rot = { 0.0f, -0.7578f, 0.0f, 0.652438f };
    ChainWork *wk;
    GameObjFigureData *fig;
    sgVec4 pos;

    if (GameItemFlagGet(ITEM_CHAIN)) {
        GameObjSetDestructor(obj, 0);
        GameObjDestruct(obj);
        return;
    }
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(ChainWork));
    wk = (ChainWork *)obj->work_pt0;
    if (wk) {
        fig = GameObjGetWorkFigure(obj);
        wk->draw_flag = 1;
        sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(ARC(FILE_EVENT_FR_L, 11)), sfFileArcGetAddress(ARC(FILE_EVENT_FR_L, 2)));
        pos[0] = fig->x;
        pos[1] = fig->y;
        pos[2] = fig->z;
        pos[3] = 0.0f;
        sfCharacterSetTrans(&wk->chara, pos);
        sfCharacterSetRot(&wk->chara, rot);
    }
}

// XBOX 0x000e3bf0 PC 0x004e0b10
void Sb22ChainExec(sfObj *obj)
{
    ChainWork *wk = (ChainWork *)obj->work_pt0;
    if (wk) {
        if (GameItemFlagGet(ITEM_CHAIN)) wk->draw_flag = 0;
    }
}

// XBOX 0x000e3c20 PC 0x004e0b40
void Sb22ChainDraw(sfObj *obj)
{
    ChainWork *wk = (ChainWork *)obj->work_pt0;

    if (wk) {
        if (wk->draw_flag) {
            sfCharacterSetLightUpOn(&wk->chara, 1);
            sfCharacterDraw(&wk->chara);
        }
    }
}

void Sb22ChainDestruct(sfObj *obj)
{
    ChainWork *wk = (ChainWork *)obj->work_pt0;
    if (wk) sfCharacterDestruct(&wk->chara);
}

/* the chainsaw in scene 5: only when the game has been finished before, and not in a game with one weapon */
// XBOX 0x000e3c50 PC 0x004e0b70
int ev_chainsaw_trgchk(sfObj *obj)
{
    int rtv = 0;

    if (McGetEndingInfo()) {
        if (!GameItemFlagGet(ITEM_CHAIN_SAW)) {
            if (McGetGameMode() != MC_GAME_ONE_WEAPON) rtv = 1;
        }
    }
    return rtv;
}
_EventDriver ev_water0_mz13_chainsaw = {
    0, ev_chainsaw_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QuestionChainsaw }
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
