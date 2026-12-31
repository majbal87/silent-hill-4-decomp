/* sh4/game/event/ev_cmn_func.c: the functions that the events of many levels share: showing a message program, unlocking a door, a character or
   a thing that stands in the scene while an event runs, going on to the spiral stairs.

   Most of them are made for the lines of the levels' tables (_EventDriver) and named after what they are there: trgchk (may it start?), init, exec.
   A name with val0, val1 or val2 says which of the driver's four values the function reads. "mcd" is a message program (message_ctrl_dt.c), a list
   of words that shows texts, asks questions and gives items; exec functions with it return 1 when the program is over. */
#include "game_event.h"
#include "camera_3ldk_work.h"
#include "ev_spiral0.h"
#include "game_misc_map.h"

sfObj *mcd_obj;                                 /* the event whose message program ev_cmn_init_mcd_val0 began last */
unsigned int blank_loadfiles[] = { EVENT_FILE_END };
static int ev_unlock_door_no;                   /* the door the player touched when the unlocking began */

/* a test text until the button is pressed; used where a demo of the tunnel is missing (ev_tunnel0_demo.c) */
// XBOX 0x000d08d0 PC 0x004cd530
int ev_cmn_exec_dummy(sfObj *obj)
{
    MessagePut(MES_PACK_COMMON, 8, 0x80, 0x17c);
    if (GamePadChkTrg(0, KEY_ACTION)) {
        MessageClear();
        return 1;
    }
    return 0;
}

// XBOX 0x000d0910 PC 0x004cd570
int ev_cmn_flagset_val0(sfObj *obj)
{
    _EventInst *evinst;
    sfWork val;

    evinst = EventObjEventinst(obj);
    val = EventInstVal(evinst, 0);
    EVENT_FLAG_ON(val.si);
    return 1;
}

// XBOX 0x000d0950 PC 0x004cd5b0
int ev_cmn_trgchk_not_fadeblack(sfObj *obj)
{
    if (sfFilterAutoFadeCheckEnd() && sfFilterAutoFadeCheckFadeNone()) return 1;
    return 0;
}

// XBOX 0x000d0a30 PC 0x004cd690
int ev_cmn_trgchk_mcd(sfObj *obj)
{
    if (GameSetNextStageSceneCheck() == 1) return 0;
    return ev_cmn_trgchk_not_fadeblack(obj);
}

// XBOX 0x000d0970 PC 0x004cd5d0
int ev_cmn_init_mcd_val0(sfObj *obj)
{
    _EventInst *evinst;
    sfWork val;

    evinst = EventObjEventinst(obj);
    val = EventInstVal(evinst, 0);
    MessageCtrlDtInit(val.pt);
    mcd_obj = obj;
    return 1;
}

// XBOX 0x000d09a0 PC 0x004cd600
int ev_cmn_init_mcd_val0_sitrot(sfObj *obj)
{
    _EventInst *evinst;
    evinst = EventObjEventinst(obj);
    EventInstSetSitRotMessage(evinst, 1);
    ev_cmn_init_mcd_val0(obj);
    return 1;
}

// XBOX 0x000d09e0 PC 0x004cd640
int ev_cmn_init_mcd_val0_sit(sfObj *obj)
{
    _EventInst *evinst;
    evinst = EventObjEventinst(obj);
    EventInstSetSitMessage(evinst, 1);
    ev_cmn_init_mcd_val0(obj);
    return 1;
}

// XBOX 0x000d0a20 PC 0x004cd680
int ev_cmn_exec_mcd(sfObj *obj) { return MessageCtrlDtMain(); }

int ev_cmn_objhit_checkfunc_item(void *obj) { return ev_cmn_trgchk_mcd(obj); }

// XBOX 0x000d0a60 PC 0x004cd6c0
int ev_cmn_trgchk_unlock_val2(sfObj *obj)
{
    _EventDriver *ev;
    sfWork val;

    ev = EventDriverSelfAtTrgchk();
    val = EventDriverVal(ev, 2);
    if (val.si && EVENT_FLAG_CHECK(val.si)) return 0;
    return ev_cmn_trgchk_mcd(obj);
}

/* Unlocking a door: val[0] is the message, val[1] the key, val[2] the event flag of the lock (0: none). First the sound; when the message is over,
   the key is gone, the flag is set and the door is marked on the map. */
// XBOX 0x000d0ac0 PC 0x004cd720
int ev_cmn_init_unlock_val0(sfObj *obj)
{
    DoorSeCallKeyUnLock(gamew.scene, gamew.player_touch_door_no);
    ev_unlock_door_no = gamew.player_touch_door_no;
    ev_cmn_init_mcd_val0(obj);
    return 1;
}

// XBOX 0x000d0b10 PC 0x004cd770
int ev_cmn_exec_unlock_val1_val2(sfObj *obj)
{
    _EventInst *evinst;
    sfWork val;

    if (ev_cmn_exec_mcd(obj)) {
        evinst = EventObjEventinst(obj);
        val = EventInstVal(evinst, 1);
        miscItemmenuEraseItemByKind(val.si);
        val = EventInstVal(evinst, 2);
        if (val.si) EVENT_FLAG_ON(val.si);
        miscMapDoorSetHistory(gamew.stage, ev_unlock_door_no, DOOR_HISTORY_UNLOCKED);
        return 1;
    }
    return 0;
}

/* the same, but the key stays: val[1] is read and not used */
// XBOX 0x000d0b90 PC 0x004cd7f0
int ev_cmn_exec_unlock_not_erase_val1_val2(sfObj *obj)
{
    _EventInst *evinst;
    sfWork val;

    if (ev_cmn_exec_mcd(obj)) {
        evinst = EventObjEventinst(obj);
        val = EventInstVal(evinst, 1);
        val = EventInstVal(evinst, 2);
        if (val.si) EVENT_FLAG_ON(val.si);
        miscMapDoorSetHistory(gamew.stage, ev_unlock_door_no, DOOR_HISTORY_UNLOCKED);
        return 1;
    }
    return 0;
}

float wake_link_rot_y = -1.37075f;               /* where Henry looks when he has woken up, in radians */

/* Henry will come into room 302 where he stands after waking up. */
// XBOX 0x000d0c00 PC 0x004cd870
void WakedemoSetNextPlayerPositionRot(void)
{
    sgVec4 pos = { 416.975f, 0.0f, -334.6f };
    pos[1] = -597.1f;
    PlayerSetNextStartPos(pos, wake_link_rot_y);
}

/* To scene 43 of the water prison: from scene 6 of the spiral stairs (ev_spiral0_etc.c), or after event 186 in scene 33 (ev_water0_demo.c). */
// XBOX 0x000d0c50 PC 0x004cd8b0
void St03GotoMz43SetPlayerPos(void)
{
    sgVec4 pos = { 75.0f, 0.0f, -350.0f, 1.0f };
    if (gamew.stage == GAME_STAGE_WATER) GameSetNextScene(SCENE_MZ43_SECOND_START);
    else GameSetNextStage(GAME_STAGE_WATER, SCENE_MZ43_SECOND_START);
    PlayerSetNextStartPos(pos, PI);
}

/* Six papers: pages of the red diary and Mike's love letter. kind: RED_PAPER_... Returns 1 if the event flag of this one is set and the player does
   not have the page yet. The first asks for EVENT_IE_FIRST_DEMO_OVER, not for EVENT_PAPER_1_IN_DOOR. */
// XBOX 0x000d0cd0 PC 0x004cd910
int ev_cmn_redpaper_is_disp_ok(int kind)
{
    static const struct {
        unsigned short flag;
        GameItem kind;
    } red_check[] = {
        { EVENT_IE_FIRST_DEMO_OVER, ITEM_RED_DIARY_0502 }, { EVENT_PAPER_2_IN_DOOR, ITEM_RED_DIARY_0514 },
        { EVENT_PAPER_3_IN_DOOR, ITEM_RED_DIARY_0520 }, { EVENT_PAPER_4_IN_DOOR, ITEM_SCRAP_OF_RED_DIARY },
        { EVENT_PAPER_5_IN_DOOR, ITEM_SCRAP_OF_RED_DIARY_2 }, { EVENT_PAPER_6_IN_DOOR, ITEM_MIKES_LOVELETTER }
    };
    int b0;
    int b1;

    b0 = EVENT_FLAG_CHECK(red_check[kind].flag) != 0;
    b1 = miscMemoHaveAMemo(red_check[kind].kind) == 0;
    return b0 && b1;
}

/* ---------------------------------------------------------------- a character in the scene */

/* Makes the character where the scene's table puts the object. Returns 0 if dt names neither model nor texture. */
// XBOX 0x000d0d30 PC 0x004cd970
int ev_cmn_bg_char_init(sfObj *obj, _evBgCharData *dt)
{
    _evCmnBgChar *wk;
    GameObjFigureData *fig;
    sgVec4 pos;
    sgVec4 rot;

    if (!(dt->model_id | dt->emt_id)) return 0;
    obj->work_pt1 = sfObjWorkAllocateAlign16(obj, sizeof(_evCmnBgChar));
    wk = (_evCmnBgChar *)obj->work_pt1;

    if (wk) {
        fig = GameObjGetWorkFigure(obj);
        sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(dt->model_id), sfFileArcGetAddress(dt->emt_id));
        if (dt->kage_id) sfCharacterSetShadowModel(&wk->chara, sfFileArcGetAddress(dt->kage_id));
        if (dt->anim_id) {
            wk->anime = sfAnimeControlAllocate(&wk->chara, sfFileArcGetAddress(dt->anim_id));
            sfAnimeControlNormal(wk->anime, sfFileArcGetAddress(dt->anim_id));
        } else {
            wk->anime = 0;
        }

        pos[0] = fig->x;
        pos[1] = fig->y;
        pos[2] = fig->z;
        pos[3] = 0.0f;
        sfCharacterSetTrans(&wk->chara, pos);
        sgQuatFromAxisAngle(rot, sg_vector_unit_y, fig->rot);
        sfCharacterSetRot(&wk->chara, rot);

        GameObjEntryCharacter(obj, &wk->chara);
    }
    return 1;
}

// XBOX 0x000d0e60 PC 0x004cda90
int ev_cmn_bg_char_exec(sfObj *obj)
{
    _evCmnBgChar *wk = (_evCmnBgChar *)obj->work_pt1;
    if (wk->anime) sfAnimeControlUpdate(wk->anime);
    return 1;
}

int ev_cmn_bg_char_draw(sfObj *obj) { return 1; }

// XBOX 0x000d0e90 PC 0x004cdac0
int ev_cmn_bg_char_end(sfObj *obj)
{
    _evCmnBgChar *wk = (_evCmnBgChar *)obj->work_pt1;
    if (wk->anime) sfAnimeControlDestruct(wk->anime);
    sfCharacterDestruct(&wk->chara);
    return 1;
}

// XBOX 0x000d0ec0 PC 0x004cdaf0
int ev_cmn_bg_char_SetPos(sfObj *obj, float *pos)
{
    sfCharacterSetTrans(&((_evCmnBgChar *)obj->work_pt1)->chara, pos);
    return 1;
}

// XBOX 0x000d0ee0 PC 0x004cdb10
int ev_cmn_bg_char_SetRot(sfObj *obj, float *rot)
{
    sfCharacterSetRot(&((_evCmnBgChar *)obj->work_pt1)->chara, rot);
    return 1;
}

sfCharacter *ev_cmn_bg_char_GetInst(sfObj *obj) { return &((_evCmnBgChar *)obj->work_pt1)->chara; }

/* sw 1: shows the character, 0: hides it. Returns sw. */
// XBOX 0x000d0f10 PC 0x004cdb30
int ev_cmn_bg_char_DispSwitch(sfObj *obj, int sw)
{
    _evCmnBgChar *wk;

    if (sw) {
        wk = (_evCmnBgChar *)obj->work_pt1;
        GameObjEntryCharacter(obj, &wk->chara);
    } else {
        GameObjEntryCharacter(obj, 0);
    }
    return sw;
}

/* anim_id 0: no animation any more */
// XBOX 0x000d0f50 PC 0x004cdb70
int ev_cmn_bg_char_SetAnim(sfObj *obj, int anim_id)
{
    _evCmnBgChar *wk = (_evCmnBgChar *)obj->work_pt1;

    if (anim_id) {
        if (!wk->anime) wk->anime = sfAnimeControlAllocate(&wk->chara, sfFileArcGetAddress(anim_id));
        wk->old_slot = wk->now_slot;
        wk->now_slot = sfAnimeControlNormal(wk->anime, sfFileArcGetAddress(anim_id));
    } else {
        if (wk->anime) {
            sfAnimeControlDestruct(wk->anime);
            sgAnimeDestruct(&wk->chara.anime_work);
        }
        wk->anime = 0;
        wk->now_slot = 0;
        wk->old_slot = 0;
    }
    return 1;
}

// XBOX 0x000d1000 PC 0x004cdc20
int ev_cmn_bg_char_SetAnimDelay(sfObj *obj, int anim_id, float timer)
{
    _evCmnBgChar *wk = (_evCmnBgChar *)obj->work_pt1;

    if (anim_id) {
        if (!wk->anime) return ev_cmn_bg_char_SetAnim(obj, anim_id);
        wk->old_slot = wk->now_slot;
        wk->now_slot = sfAnimeControlDelay(wk->anime, sfFileArcGetAddress(anim_id), timer);
    } else {
        if (wk->anime) {
            sfAnimeControlDestruct(wk->anime);
            sgAnimeDestruct(&wk->chara.anime_work);
        }
        wk->anime = 0;
        wk->now_slot = 0;
        wk->old_slot = 0;
    }
    return 1;
}

// XBOX 0x000d10b0 PC 0x004cdcd0
float ev_cmn_bg_char_GetAnimFrame(sfObj *obj)
{
    _evCmnBgChar *wk = (_evCmnBgChar *)obj->work_pt1;
    sgAnime *sganim;

    sganim = sfAnimeControlGetAnime(wk->anime, wk->now_slot);
    return sgAnimeCurrentFloatFrame(sganim);
}

/* ---------------------------------------------------------------- a thing in the scene */

// XBOX 0x000d10e0 PC 0x004cdd00
int ev_cmn_bg_obj_init(sfObj *obj, _evCmnBgObjData *dt)
{
    _evCmnBgObj *wk;
    GameObjFigureData *fig;
    sgVec4 pos;
    sgVec4 rot;

    if (!(dt->model_id | dt->emt_id)) return 0;
    obj->work_pt1 = sfObjWorkAllocateAlign16(obj, sizeof(_evCmnBgObj));
    wk = (_evCmnBgObj *)obj->work_pt1;

    if (wk) {
        fig = GameObjGetWorkFigure(obj);
        sgEMModelConstruct(&wk->emmodel);
        sgEMModelSetModelData(&wk->emmodel, sfFileArcGetAddress(dt->model_id));
        sgEMModelSetTexture(&wk->emmodel, sfFileArcGetAddress(dt->emt_id));
        if (dt->GB_emt_id) sgEMModelSetGlobalTexture(&wk->emmodel, sfFileArcGetAddress(dt->GB_emt_id));
        sgBoneConstruct(&wk->bone);
        wk->emmodel.parent_bone = &wk->bone;

        pos[0] = fig->x;
        pos[1] = fig->y;
        pos[2] = fig->z;
        pos[3] = 0.0f;
        sgBoneSetLocalTrans(&wk->bone, pos);
        sgQuatFromAxisAngle(rot, sg_vector_unit_y, fig->rot);
        sgBoneSetLocalRot(&wk->bone, rot);
    }
    return 1;
}

int ev_cmn_bg_obj_exec(sfObj *obj) { return 1; }

// XBOX 0x000d11d0 PC 0x004e5d30
int ev_cmn_bg_obj_draw(sfObj *obj)
{
    _evCmnBgObj *wk = (_evCmnBgObj *)obj->work_pt1;
    if (wk) sgEMRenderDraw(&wk->emmodel);
    return 1;
}

int ev_cmn_bg_obj_end(sfObj *obj)
{
    _evCmnBgObj *wk = (_evCmnBgObj *)obj->work_pt1;
    if (wk) sgBoneDestruct(&wk->bone);
    return 1;
}

// XBOX 0x000d11f0 PC 0x004cddf0
int ev_cmn_bg_obj_SetRot(sfObj *obj, float *rot)
{
    sgBoneSetLocalRot(&((_evCmnBgObj *)obj->work_pt1)->bone, rot);
    return 1;
}

/* ---------------------------------------------------------------- on to the spiral stairs */

#define GOTO_STEP_GO    0
#define GOTO_STEP_ALONE 1                       /* the message that Eileen is not there */

/* Eileen must come along, so she has to be near. */
// XBOX 0x000e9e50 PC 0x004cde20
int ev_goto_spiral_with_eileen_init(sfObj *obj)
{
    _EventInst *evinst;

    if (EileenIsWithHenry()) {
        evinst = EventObjEventinst(obj);
        EventInstSetGuiDispOn(evinst, 1);
        EileenSetWithHenry();
        obj->step = GOTO_STEP_GO;
    } else {
        MessageCtrlDtInit((McdData *)MsgCommon_EileenCantPlaced);
        obj->step = GOTO_STEP_ALONE;
    }
    return 1;
}

// XBOX 0x000d1220 PC 0x004cde80
int ev_goto_spiral_with_eileen_exec(sfObj *obj)
{
    int rtv = 0;

    switch (obj->step) {
    case GOTO_STEP_GO:
        EvGotoSpiral();
        rtv = 1;
        break;
    case GOTO_STEP_ALONE:
        rtv = ev_cmn_exec_mcd(obj);
        break;
    }
    return rtv;
}
_EventDriver ev_goto_spiral_with_eileen = { 0, ev_cmn_trgchk_mcd, ev_goto_spiral_with_eileen_init, ev_goto_spiral_with_eileen_exec };
/* without an init function: step is GOTO_STEP_GO, he simply goes */
_EventDriver ev_goto_spiral_non_eileen = { 0, 0, 0, ev_goto_spiral_with_eileen_exec };

/* By the elevator, so says the driver's name; asks first. No scene has it. step as above; while it is GOTO_STEP_GO, step_s is GOTO_STEP_ASK until the
   player has answered. */
#define GOTO_STEP_ASK      100
#define GOTO_STEP_ANSWERED 0

// XBOX 0x000d1250 PC 0x004cdeb0
static int ev_goto_spiral_elevator_with_eileen_init(sfObj *obj)
{
    if (EileenIsWithHenry()) {
        EileenSetWithHenry();
        MessageCtrlDtInit((McdData *)MsgCommon_QustionEnterHole);
        obj->step = GOTO_STEP_GO;
        obj->step_s = GOTO_STEP_ASK;
    } else {
        MessageCtrlDtInit((McdData *)MsgCommon_EileenCantPlaced);
        obj->step = GOTO_STEP_ALONE;
    }
    return 1;
}

// XBOX 0x000d12b0 PC 0x004cdf10
static int ev_goto_spiral_elevator_with_eileen_exec(sfObj *obj)
{
    int rtv = 0;

    switch (obj->step) {
    case GOTO_STEP_GO:
        switch (obj->step_s) {
        case GOTO_STEP_ASK:
            if (ev_cmn_exec_mcd(obj)) {
                if (MessageCtrlDtSelectedAtLast() != MES_ANSWER_YES) rtv = 1;
                else obj->step_s = GOTO_STEP_ANSWERED;
            }
            break;
        case GOTO_STEP_ANSWERED:
            EvGotoSpiral();
            rtv = 1;
            break;
        }
        break;
    case GOTO_STEP_ALONE:
        if (ev_cmn_exec_mcd(obj)) rtv = 1;
        break;
    }
    return rtv;
}
_EventDriver ev_goto_spiral_elevator_with_eileen = {
    0, ev_cmn_trgchk_mcd, ev_goto_spiral_elevator_with_eileen_init, ev_goto_spiral_elevator_with_eileen_exec
};

/* ---------------------------------------------------------------- small ones */

/* val[0]: the message, val[1]: the item that is used up */
// XBOX 0x000d1320 PC 0x004cdf80
int ev_cmn_exec_item_consume(sfObj *obj)
{
    _EventInst *evinst;
    sfWork val;

    if (ev_cmn_exec_mcd(obj)) {
        evinst = EventObjEventinst(obj);
        val = EventInstVal(evinst, 1);
        miscItemmenuEraseItemByKind(val.si);
        return 1;
    }
    return 0;
}

/* EVENT_NO_WAKE_DEMO: the next time Henry comes into room 302 he does not wake up in a demo */
// XBOX 0x000d1350 PC 0x004cdfb0
void WakuupDemoSetEnable(void) { EVENT_FLAG_OFF(EVENT_NO_WAKE_DEMO); }
// XBOX 0x000d1360 PC 0x004cdfc0
void WakuupDemoSetDisable(void) { EVENT_FLAG_ON(EVENT_NO_WAKE_DEMO); }

// XBOX 0x000d1370 PC 0x004cdfd0
int WakuupDemoCheckEnable(void)
{
    if (EVENT_FLAG_CHECK(EVENT_NO_WAKE_DEMO)) return 0;
    return 1;
}

/* Returns 1 if the front door of room 302 is open. */
// XBOX 0x000d1390 PC 0x004d5460
int Room302EntranceOpen(void)
{
    if (EVENT_FLAG_CHECK(EVENT_FRONT_DOOR_OPEN)) return 1;
    return 0;
}

/* ---------------------------------------------------------------- the key to the cellar of the water prison */

/* Henry gets it when he has stabbed the sword of obedience into the fat ghost (player_sword.c). An event may not be able to start at that moment, so
   pcUndergroundKeyEvent keeps the wish: MainStep (common/step.c) calls EvGetUndergroundKey again in every frame until the event begins. A new
   scene clears it (game_anotherworld.c). */

int pcUndergroundKeyEvent = 0;                      /* 1: asked for, but not begun */

// XBOX 0x000d13a0 PC 0x004cdff0
static int ev_water0_get_underground_key_init(sfObj *obj)
{
    _EventInst *evinst;

    evinst = EventObjEventinst(obj);
    pcUndergroundKeyEvent = 0;
    if (evinst) EventInstAttr(evinst);          /* does nothing */
    return ev_cmn_init_mcd_val0(obj);
}

// XBOX 0x000d13f0 PC 0x004ce040
static int ev_water0_get_underground_key_end(sfObj *obj)
{
    PlayerStopInvincible();
    return 1;
}

#define EVENT_MZ_CELLAR_KEY_TAKEN 732                   /* set by event 2304, the one below */
static unsigned int MsgWater0_487[] = {
    MCD_FUNC_PACK, MES_PACK_ITEM, MCD_MSG_SUBTITLES, 400, MCD_FUNC_GET_ITEM, ITEM_UNDERGROUND_KEY,
    MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
_EventDriver ev_water0_get_underground_key = {
    2304, ev_cmn_trgchk_mcd, ev_water0_get_underground_key_init, ev_cmn_exec_mcd, 0, ev_water0_get_underground_key_end, 0,
    { (int)MsgWater0_487 }
};

/* Until the event is over nothing can hurt Henry. */
// XBOX 0x000d1400 PC 0x004ce050
void EvGetUndergroundKey(void)
{
    if (gamew.stage == GAME_STAGE_WATER && !EVENT_FLAG_CHECK(EVENT_MZ_CELLAR_KEY_TAKEN)) {
        PlayerSetInvincible();
        EventDriverWakeUpEventText(&ev_water0_get_underground_key, 0);
        pcUndergroundKeyEvent = 1;
    }
}

/* ---------------------------------------------------------------- one of several messages */

/* val[0] is a list of messages with an event flag each: the first whose flag is not set, or that has none, is shown (_MessageList). May it start:
   only if there is one. */
// XBOX 0x000d1440 PC 0x004ce090
int ev_cmn_trgchk_mcd_msg_list(sfObj *obj)
{
    sfWork val;
    _MessageList *list;

    if (!ev_cmn_trgchk_mcd(obj)) return 0;
    val = EventDriverVal(EventDriverSelfAtTrgchk(), 0);
    list = val.pt;

    while (list->msg) {
        if (!list->flag) return 1;
        if (!EVENT_FLAG_CHECK(list->flag)) return 1;
        list++;
    }
    return 0;
}

// XBOX 0x000d14d0 PC 0x004ce120
int ev_cmn_init_mcd_msg_list(sfObj *obj)
{
    _EventInst *evinst;
    sfWork val;
    _MessageList *list;
    unsigned int *msg = 0;

    evinst = EventObjEventinst(obj);
    val = EventInstVal(evinst, 0);
    list = val.pt;

    while (list->msg) {
        if (!list->flag) {
            msg = list->msg;
            break;
        }
        if (!EVENT_FLAG_CHECK(list->flag)) {
            msg = list->msg;
            break;
        }
        list++;
    }

    if (!msg) return 0;
    MessageCtrlDtInit((McdData *)msg);
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
