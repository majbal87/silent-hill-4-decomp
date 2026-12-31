/* sh4/game/event/3ldk0/ev_3ldk0_text.c: things to look at in Henry's flat, each with a text, and the holes in its walls. The message programs are
   in msg_ev_3ldk0.c.

   Most things have a list of texts for the parts of the story. A line of such a list (_MessageList in game_event.h) is a text and the event flag that
   ends its time: the first line whose flag is not set is shown, and a line without a flag stays for good. The flags are explained in
   event_flag.h; at EVENT_LATTER_HALF Henry has come back from the apartments. If the last line has a flag too, the thing has no text any more after it.
   Until the prologue is over, the first five looks at most things show five fixed texts instead ("first5"). */
#include "ev_3ldk0.h"

/* --------- the living room and the bathroom, texts of the story */

_EventDriver ev_3ldk0_rl00_065 = EV_TEXT(65, Msg3ldk0_065);

/* after the text the chest opens */
// XBOX 0x000dd150 PC 0x004da0b0
static int ev_3ldk0_rl00_072_end(sfObj *obj)
{
    _EventInst *inst;
    inst = EventObjEventinst(obj);
    EventDriverWakeUpEvent(&ev_itembox, 0);
    EventInstSetPlayerStopMatchless(inst, 0);
    return 1;
}
_EventDriver ev_3ldk0_rl00_072 = {
    72, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_3ldk0_rl00_072_end, 0, { (int)Msg3ldk0_072 }
};

/* --------- 7: the hole in the bathroom, the first time. For each world there is a question of its own until its flag is set; then "go in?"
   is asked, and the hole leads to where the player was */

// XBOX 0x000dd180 PC 0x004da0e0
static int ev_3ldk0_rl02_007_trgchk(sfObj *obj)
{
    if (gamew.real_scene != RL_MAP_BATHROOM_TO_SUBWAY) return 0;
    return ev_cmn_trgchk_mcd(obj);
}

// XBOX 0x000dd1a0 PC 0x004da100
static int ev_3ldk0_rl02_007_init(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_SB_FIRST_DEMO_OVER)) MessageCtrlDtInit((McdData *)Msg3ldk0_007);
    else MessageCtrlDtInit((McdData *)MsgCommon_QustionEnterHole);
    return 1;
}

// XBOX 0x000dd1d0 PC 0x004da130
static int ev_3ldk0_rl02_007_end(sfObj *obj)
{
    if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) {
        PlayerUIMotionStop();
        if (!EVENT_FLAG_CHECK(EVENT_SB_FIRST_DEMO_OVER)) {
            EventDriverWakeUpEvent(&ev_3ldk0_rl02_demo53, 0);
            HoleToAnother(GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL);
        } else {
            GameSetNextStage(GAME_STAGE_TUNNEL, SCENE_GT01_TO_SUBWAY);
            HoleToAnother(HoleAnotherStage(), HoleAnotherScene());
        }
    }
    return 1;
}
_EventDriver ev_3ldk0_rl02_007 = { 7, ev_3ldk0_rl02_007_trgchk, ev_3ldk0_rl02_007_init, ev_cmn_exec_mcd, 0, ev_3ldk0_rl02_007_end };

/* --------- 12: somebody has moved a piece of furniture. Shall Henry put it straight? If so the scene is built again, now with the hole in the wall
   behind it free, and once it is bright the text of ev_3ldk0_rl00_012_yes comes */

#define SE_FURNITURE_STRAIGHT 0xc6d4            /* heard while the picture is still dark */
#define STRAIGHT_STEP_BEGIN 0
#define STRAIGHT_STEP_LIGHT 1

// XBOX 0x000dd230 PC 0x004da190
static int ev_3ldk0_012_mes(sfObj *obj)
{
    int rtv = 0;

    if (MessageCtrlDtMain()) {
        if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) GameSetNextScene(gamew.scene);
        rtv = 1;
    }
    return rtv;
}
_EventDriver ev_3ldk0_rl00_012 = { 12, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_3ldk0_012_mes, 0, 0, 0, { (int)Msg3ldk0_012 } };

// XBOX 0x000dd260 PC 0x004da1c0
static int rl00_012_yes_trg_chk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_FURNITURE_STRAIGHT) && !EVENT_FLAG_CHECK(EVENT_FURNITURE_TEXT_OVER)
        && gamew.real_scene == RL_MAP_LIVING_STRAIGHT) return 1;
    return 0;
}

// XBOX 0x000dd290 PC 0x004da1f0
static int rl00_012_yes_exec(sfObj *obj)
{
    int rtv = 0;

    switch (obj->step) {
    case STRAIGHT_STEP_BEGIN:
        sfSeCallEx(SE_FURNITURE_STRAIGHT, 1.0f, 0.0f, 0, 1);
        sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
        obj->step++;
    /* fall through */
    case STRAIGHT_STEP_LIGHT:                   /* until the picture is back; then the text */
        if (sfFilterAutoFadeCheckEnd()) obj->step++;
        break;
    default:
        rtv = ev_cmn_exec_mcd(obj);
        break;
    }
    return rtv;
}

// XBOX 0x000dd300 PC 0x004da260
static int destruct_rl00_012_yes(sfObj *obj)
{
    EVENT_FLAG_ON(EVENT_FURNITURE_TEXT_OVER);
    return 1;
}
_EventDriver ev_3ldk0_rl00_012_yes = {
    0, rl00_012_yes_trg_chk, ev_cmn_init_mcd_val0, rl00_012_yes_exec, 0, destruct_rl00_012_yes, 0, { (int)Msg3ldk0_012_yes }
};
_EventDriver ev_3ldk0_rl00_077 = EV_TEXT(77, Msg3ldk0_077);

/* --------- 89, 99, 110, 39: the hole to the forest, the water prison, the building and the home world */

// XBOX 0x000dd320 PC 0x004da280
static int ev_3ldk0_rl02_089_trgchk(sfObj *obj)
{
    if (gamew.real_scene != RL_MAP_BATHROOM_TO_FOREST && gamew.real_scene != 28) return 0;      /* 28: no room ever has it (game_mapset.c) */
    return ev_cmn_trgchk_mcd(obj);
}

// XBOX 0x000dd340 PC 0x004da2a0
static int ev_3ldk0_rl02_089_init(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_FOREST_HOLE_ASKED)) MessageCtrlDtInit((McdData *)Msg3ldk0_089);
    else MessageCtrlDtInit((McdData *)MsgCommon_QustionEnterHole);
    return 1;
}

// XBOX 0x000dd370 PC 0x004da2d0
static int ev_3ldk0_rl02_089_exec(sfObj *obj)
{
    int ret = 0;

    if (MessageCtrlDtMain()) {
        if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) {
            GameSetNextStage(GAME_STAGE_TUNNEL, SCENE_GT02_TO_FOREST);
            if (!EVENT_FLAG_CHECK(EVENT_FR_FIRST_DEMO_OVER)) HoleToAnother(GAME_STAGE_FOREST, SCENE_FR01_ARRIVAL);
            else HoleToAnother(HoleAnotherStage(), HoleAnotherScene());
        }
        ret = 1;
    }
    return ret;
}
_EventDriver ev_3ldk0_rl02_089 = { 89, ev_3ldk0_rl02_089_trgchk, ev_3ldk0_rl02_089_init, ev_3ldk0_rl02_089_exec };

// XBOX 0x000dd3d0 PC 0x004da330
static int ev_3ldk0_rl02_099_trgchk(sfObj *obj)
{
    if (gamew.real_scene != RL_MAP_BATHROOM_TO_WATER) return 0;
    return ev_cmn_trgchk_mcd(obj);
}

// XBOX 0x000dd3f0 PC 0x004da350
static int ev_3ldk0_rl02_099_init(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_WATER_HOLE_ASKED)) MessageCtrlDtInit((McdData *)Msg3ldk0_099);
    else MessageCtrlDtInit((McdData *)MsgCommon_QustionEnterHole);
    return 1;
}

// XBOX 0x000dd420 PC 0x004da380
static int ev_3ldk0_rl02_099_exec(sfObj *obj)
{
    int ret = 0;

    if (MessageCtrlDtMain()) {
        if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) {
            GameSetNextStage(GAME_STAGE_TUNNEL, SCENE_GT03_TO_WATER);
            if (!EVENT_FLAG_CHECK(EVENT_MZ_FIRST_DEMO_OVER)) HoleToAnother(GAME_STAGE_WATER, SCENE_MZ01_CORRIDOR_1F);
            else HoleToAnother(HoleAnotherStage(), HoleAnotherScene());
            ev_3ldk0_2203_knock_off();
            ev_3ldk0_2202_tv_off();
        }
        ret = 1;
    }
    return ret;
}
_EventDriver ev_3ldk0_rl02_099 = { 99, ev_3ldk0_rl02_099_trgchk, ev_3ldk0_rl02_099_init, ev_3ldk0_rl02_099_exec };

// XBOX 0x000dd480 PC 0x004da3e0
static int ev_3ldk0_rl02_110_trgchk(sfObj *obj)
{
    if (gamew.real_scene != RL_MAP_BATHROOM_TO_BUILDING) return 0;
    return ev_cmn_trgchk_mcd(obj);
}

// XBOX 0x000dd4a0 PC 0x004da400
static int ev_3ldk0_rl02_110_init(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_BUILDING_HOLE_ASKED)) MessageCtrlDtInit((McdData *)Msg3ldk0_110);
    else MessageCtrlDtInit((McdData *)MsgCommon_QustionEnterHole);
    return 1;
}

// XBOX 0x000dd4d0 PC 0x004da430
static int ev_3ldk0_rl02_110_exec(sfObj *obj)
{
    int ret = 0;

    if (MessageCtrlDtMain()) {
        if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) {
            GameSetNextStage(GAME_STAGE_TUNNEL, SCENE_GT04_TO_BUILDING);
            if (!EVENT_FLAG_CHECK(EVENT_BD_FIRST_DEMO_OVER)) HoleToAnother(GAME_STAGE_BUILDING, SCENE_BD18_ARRIVAL);
            else HoleToAnother(HoleAnotherStage(), HoleAnotherScene());
            ev_3ldk0_2202_tv_off();
        }
        ret = 1;
    }
    return ret;
}
_EventDriver ev_3ldk0_rl02_110 = { 110, ev_3ldk0_rl02_110_trgchk, ev_3ldk0_rl02_110_init, ev_3ldk0_rl02_110_exec };

// XBOX 0x000dd530 PC 0x004da490
static int ev_3ldk0_rl02_039_trgchk(sfObj *obj)
{
    if (gamew.real_scene != RL_MAP_BATHROOM_TO_HOME) return 0;
    return ev_cmn_trgchk_mcd(obj);
}

// XBOX 0x000dd550 PC 0x004da4b0
static int ev_3ldk0_rl02_039_init(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_APARTMENTS_HOLE_ASKED)) MessageCtrlDtInit((McdData *)Msg3ldk0_039);
    else MessageCtrlDtInit((McdData *)MsgCommon_QustionEnterHole);
    return 1;
}

// XBOX 0x000dd580 PC 0x004da4e0
static int ev_3ldk0_rl02_039_exec(sfObj *obj)
{
    int ret = 0;

    if (MessageCtrlDtMain()) {
        if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) {
            GameSetNextStage(GAME_STAGE_TUNNEL, SCENE_GT05_TO_HOME);
            if (!EVENT_FLAG_CHECK(EVENT_IE_FIRST_DEMO_OVER)) HoleToAnother(GAME_STAGE_HOME, SCENE_IE24_HALLWAY);
            else HoleToAnother(HoleAnotherStage(), HoleAnotherScene());
            ev_3ldk0_2207_knock_off();
        }
        ret = 1;
    }
    return ret;
}
_EventDriver ev_3ldk0_rl02_039 = { 39, ev_3ldk0_rl02_039_trgchk, ev_3ldk0_rl02_039_init, ev_3ldk0_rl02_039_exec };

/* --------- 154: the hole in the store room: to the hospital the first time, afterwards to where the hole is that was used last */

// XBOX 0x000dd5e0 PC 0x004da540
static int ev_3ldk0_rl03_154_trgchk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_WAKE_DEMO_164)) {
        if (!miscMemoHaveAMemo(ITEM_RED_DIARY_0720)) return 0;
    }
    return ev_cmn_trgchk_mcd(obj);
}

// XBOX 0x000dd600 PC 0x004da560
static int ev_3ldk0_rl03_154_init(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_HOSPITAL_HOLE_ASKED)) MessageCtrlDtInit((McdData *)Msg_1330_27);
    else MessageCtrlDtInit((McdData *)MsgCommon_QustionEnterHole);
    return 1;
}

// XBOX 0x000dd630 PC 0x004da590
static int ev_3ldk0_rl03_154_exec(sfObj *obj)
{
    int ret = 0;

    if (MessageCtrlDtMain()) {
        if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) {
            if (!EVENT_FLAG_CHECK(EVENT_HS_FIRST_DEMO_OVER)) {
                GameSetNextStage(GAME_STAGE_TUNNEL, SCENE_GT06_TO_HOSPITAL);
                HoleToAnother(GAME_STAGE_HOSPITAL, SCENE_HS01_ARRIVAL);
            } else {
                GameSetNextStage(GAME_STAGE_TUNNEL, HoleHalfLatterTunnelScene());
                HoleToAnother(HoleAnotherStage(), HoleAnotherScene());
            }
            ev_3ldk0_2209_washer_off();
        }
        ret = 1;
    }
    return ret;
}
_EventDriver ev_3ldk0_rl03_154 = {
    154, ev_3ldk0_rl03_154_trgchk, ev_3ldk0_rl03_154_init, ev_3ldk0_rl03_154_exec, 0, 0, 0, { (int)MsgCommon_QustionEnterHole }
};

// XBOX 0x000dd6b0 PC 0x004da610
static int ev_3ldk0_rl03_169_trgchk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_WAKE_DEMO_164) && !miscMemoHaveAMemo(ITEM_RED_DIARY_0720)) return ev_cmn_trgchk_mcd(obj);
    return 0;
}
_EventDriver ev_3ldk0_rl03_169 = { 169, ev_3ldk0_rl03_169_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg3ldk0_169 } };

/* --------- 138: the cassette "Skinned Mike" is played, with or without subtitles */

// XBOX 0x000dd6e0 PC 0x004da640
static int ev_3ldk0_rl00_138_init(sfObj *obj)
{
    _EventInst *inst;

    if (!miscOptionGetPtr()->subtitles) {
        inst = EventObjEventinst(obj);
        EventInstSetValAddr(inst, 0, Msg3ldk0_138_off);
    }
    return ev_cmn_init_mcd_val0(obj);
}

// XBOX 0x000dd720 PC 0x004da680
static int ev_3ldk0_rl00_138_end(sfObj *obj)
{
    sfSdStop(SD_CASSETTE, SD_FADE_0_3_SEC2);
    return 1;
}
_EventDriver ev_3ldk0_rl00_138 = {
    138, ev_cmn_trgchk_mcd, ev_3ldk0_rl00_138_init, ev_cmn_exec_mcd, 0, ev_3ldk0_rl00_138_end, 0, { (int)Msg3ldk0_138 }
};

// XBOX 0x000dd740 PC 0x004da6a0
static int ev_3ldk0_rl00_149_trgchk(sfObj *obj)
{
    if (!ev_cmn_trgchk_mcd(obj)) return 0;
    return gamew.real_scene == RL_MAP_LIVING_NIGHT;
}
_EventDriver ev_3ldk0_rl00_149 = { 149, ev_3ldk0_rl00_149_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg3ldk0_149 } };
_EventDriver ev_3ldk0_rl03_150 = EV_TEXT(150, Msg3ldk0_150);

// XBOX 0x000dd770 PC 0x004da6d0
static int ev_3ldk0_rl03_152_init(sfObj *obj)
{
    _EventInst *inst;

    inst = EventObjEventinst(obj);
    if (!EVENT_FLAG_CHECK(EVENT_WALL_LOOKED_AT)) EventInstSetValAddr(inst, 0, Msg3ldk0_152);
    else EventInstSetValAddr(inst, 0, Msg3ldk0_152_2);
    ev_cmn_init_mcd_val0(obj);
    return 1;
}
_EventDriver ev_3ldk0_rl03_152 = { 152, ev_cmn_trgchk_mcd, ev_3ldk0_rl03_152_init, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg3ldk0_152 } };

/* --------- what the events of the things share */

// XBOX 0x000dd7b0 PC 0x004da710
static int ev_mes_trgchk_before_furniture_moved(sfObj *obj)
{
    if (!ev_cmn_trgchk_mcd_msg_list(obj)) return 0;
    if (!EVENT_FLAG_CHECK(EVENT_FURNITURE_STRAIGHT)) return ev_cmn_trgchk_mcd(obj);
    return 0;
}

// XBOX 0x000dd7e0 PC 0x004da740
static int ev_mes_trgchk_after_furniture_moved(sfObj *obj)
{
    if (!ev_cmn_trgchk_mcd_msg_list(obj)) return 0;
    if (EVENT_FLAG_CHECK(EVENT_FURNITURE_STRAIGHT)) return ev_cmn_trgchk_mcd(obj);
    return 0;
}

#define SE_FRONT_DOOR_TEXT 0xc357               /* what it is like is not known */
#define SOUND_TEXT_STEP_SOUND 0
#define SOUND_TEXT_STEP_TEXT  1

/* with one of three sounds (sfObj.kind, TEXT_SOUND_...) first */
// XBOX 0x000dd810 PC 0x004da770
static int ev_mes_exec_with_se(sfObj *obj)
{
    int rtv = 0;
    short kind = obj->kind;

    switch (obj->step) {
    case SOUND_TEXT_STEP_SOUND:
        switch (kind) {
        case TEXT_SOUND_WINDOW: sfSeCallEx(SE_WINDOW_TEXT, 1.0f, 0.0f, 0, 1); break;
        case TEXT_SOUND_FRONT: sfSeCallEx(SE_FRONT_DOOR_TEXT, 1.0f, 0.0f, 0, 1); break;
        case TEXT_SOUND_LOCKED: sfSeCallEx(SE_STEEL_DOOR_LOCKED, 1.0f, 0.0f, 0, 1); break;
        }
        obj->step++;
        break;
    case SOUND_TEXT_STEP_TEXT:
        rtv = ev_cmn_exec_mcd(obj);
        break;
    }
    return rtv;
}
static int first5_msg_cnt;

// XBOX 0x000dd8c0 PC 0x004da820
void ev_3ldk0_first5_msg_init(void)
{
    if (!StageInfoIsAfterPrologue()) first5_msg_cnt = 0;
}

/* Returns 1 if one of the five is shown. XBOX: called without an argument; the PC program gives it the object, which it does not take. */
// XBOX 0x000dd8d0 PC 0x004da830
static int ev_3ldk0_init_mcd__first5()
{
    if (!StageInfoIsAfterPrologue() && first5_msg_cnt < 5) {
        unsigned int *msg[5] = { Msg_first5_1, Msg_first5_2, Msg_first5_3, Msg_first5_4, Msg_first5_5 };
        MessageCtrlDtInit((McdData *)msg[first5_msg_cnt]);
        first5_msg_cnt++;
        return 1;
    }
    return 0;
}

// XBOX 0x000dd940 PC 0x004da8a0
static int ev_cmn_init_mcd_val0__first5(sfObj *obj)
{
    if (ev_3ldk0_init_mcd__first5()) return 1;
    return ev_cmn_init_mcd_val0(obj);
}

/* If all flags of the list are set, its first text is shown again; never reached: an event is not started then, or its list ends with a line without a
   flag. */
// XBOX 0x000dd960 PC 0x004da8d0
static int ev_3ldk0_init_msg_list(sfObj *obj)
{
    _EventInst *evinst;
    sfWork val;

    if (ev_3ldk0_init_mcd__first5()) return 1;
    if (ev_cmn_init_mcd_msg_list(obj)) return 1;
    evinst = EventObjEventinst(obj);
    val = EventInstVal(evinst, 0);
    MessageCtrlDtInit((McdData *)((_MessageList *)val.pt)->msg);
    return 1;
}

/* --------- the living room */

static _MessageList smallpict_msg[] = {
    { Msg_1321_01, EVENT_AFTER_PROLOGUE }, { Msg_1303_01, EVENT_WAKE_DEMO_11 }, { Msg_1330_43, EVENT_FURNITURE_STRAIGHT },
    { Msg_1303_01, EVENT_SB_LAST_DEMO_OVER },
    { Msg_1330_44, EVENT_FR_LAST_DEMO_OVER }, { Msg_1330_45, EVENT_BD_LAST_DEMO_OVER },
    { Msg_1330_46, EVENT_LATTER_HALF }, { Msg_1330_47, EVENT_SB_SECOND_VISIT }, { 0 }
};
_EventDriver ev_3ldk0_rl00_Msg_SmallPict_before = {
    0, ev_mes_trgchk_before_furniture_moved, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)smallpict_msg }
};
_EventDriver ev_3ldk0_rl00_Msg_SmallPict_after = {
    0, ev_mes_trgchk_after_furniture_moved, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)smallpict_msg }
};
static _MessageList middlepict_msg[] = {
    { Msg_1321_12, EVENT_AFTER_PROLOGUE }, { Msg_1303_03, EVENT_SB_LAST_DEMO_OVER }, { Msg_1330_34, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1330_35, EVENT_BD_LAST_DEMO_OVER }, { Msg_1330_36, EVENT_LATTER_HALF }, { Msg_1330_37, EVENT_SB_SECOND_VISIT },
    { 0 }
};
_EventDriver ev_3ldk0_rl00_Msg_MiddlePict = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)middlepict_msg }
};
static _MessageList faucet_msg[] = {
    { Msg_1303_05, EVENT_AFTER_PROLOGUE }, { Msg_1303_05, EVENT_SB_LAST_DEMO_OVER }, { Msg_1330_77, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1330_78, EVENT_BD_LAST_DEMO_OVER }, { Msg_1330_79, EVENT_LATTER_HALF }, { Msg_1330_80 }, { 0 }
};

// XBOX 0x000dd9a0 PC 0x004da910
static int ev_3ldk0_rl00_Msg_Faucet_trgchk(sfObj *obj)
{
    if (PhenomGetStatus(PHENOM_SINK) == PHENOM_STAT_ON) return 0;
    return ev_cmn_trgchk_mcd_msg_list(obj);
}

// XBOX 0x000dd9c0 PC 0x004da930
static int ev_3ldk0_rl00_Msg_Faucet_init(sfObj *obj)
{
    if (GameItemPossessionNumberSum(ITEM_1SS_COIN_DIRTY)) {
        MessageCtrlDtInit((McdData *)Msg_1330_18);
        return 1;
    }
    ev_3ldk0_init_msg_list(obj);
    return 1;
}
_EventDriver ev_3ldk0_rl00_Msg_Faucet = {
    0, ev_3ldk0_rl00_Msg_Faucet_trgchk, ev_3ldk0_rl00_Msg_Faucet_init, ev_cmn_exec_mcd, 0, 0, 0, { (int)faucet_msg }
};
static _MessageList furniture_msg[] = {
    { Msg_1321_08, EVENT_AFTER_PROLOGUE }, { Msg_1303_08, EVENT_FURNITURE_STRAIGHT }, { Msg_1330_60, EVENT_SB_LAST_DEMO_OVER },
    { Msg_1330_61, EVENT_FR_LAST_DEMO_OVER }, { Msg_1330_62, EVENT_BD_LAST_DEMO_OVER }, { Msg_1330_63, EVENT_LATTER_HALF },
    { Msg_1330_64, EVENT_SB_SECOND_VISIT }, { 0 }
};

// XBOX 0x000dda20 PC 0x004da990
static int ev_3ldk0_rl00_msg_furniture_before_trgchk(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_WAKE_DEMO_11) && !EVENT_FLAG_CHECK(EVENT_FURNITURE_STRAIGHT)) return ev_cmn_trgchk_mcd(obj);
    return 0;
}
_EventDriver ev_3ldk0_rl00_Msg_Furniture_before = {
    0, ev_3ldk0_rl00_msg_furniture_before_trgchk, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)furniture_msg }
};
_EventDriver ev_3ldk0_rl00_Msg_Furniture_after = {
    0, ev_mes_trgchk_after_furniture_moved, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)furniture_msg }
};
static _MessageList clock_msg[] = {
    { Msg_1321_09, EVENT_AFTER_PROLOGUE }, { Msg_1303_09, EVENT_SB_LAST_DEMO_OVER }, { Msg_1330_48, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1330_49, EVENT_BD_LAST_DEMO_OVER }, { Msg_1330_50, EVENT_LATTER_HALF }, { Msg_1330_51, EVENT_SB_SECOND_VISIT },
    { 0 }
};

// XBOX 0x000dda40 PC 0x004da9b0
static int ev_3ldk0_rl00_Msg_Clock_trgchk(sfObj *obj)
{
    if (PhenomGetStatus(PHENOM_CLOCK) == PHENOM_STAT_ON) return 0;
    return ev_cmn_trgchk_mcd_msg_list(obj);
}
_EventDriver ev_3ldk0_rl00_Msg_Clock = {
    0, ev_3ldk0_rl00_Msg_Clock_trgchk, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)clock_msg }
};
static _MessageList shoes_msg[] = {
    { Msg_1321_10, EVENT_AFTER_PROLOGUE }, { Msg_1303_10, EVENT_SB_LAST_DEMO_OVER }, { Msg_1330_52, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1330_53, EVENT_BD_LAST_DEMO_OVER }, { Msg_1330_54, EVENT_LATTER_HALF }, { Msg_1330_55, EVENT_SB_SECOND_VISIT },
    { 0 }
};

// XBOX 0x000dda60 PC 0x004da9d0
static int ev_3ldk0_rl00_Msg_Shoes_trgchk(sfObj *obj)
{
    if (PhenomGetStatus(PHENOM_SHOE) == PHENOM_STAT_ON) return 0;
    return ev_cmn_trgchk_mcd_msg_list(obj);
}
_EventDriver ev_3ldk0_rl00_Msg_Shoes = {
    0, ev_3ldk0_rl00_Msg_Shoes_trgchk, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)shoes_msg }
};
static _MessageList bookshelf_msg[] = {
    { Msg_1321_11, EVENT_AFTER_PROLOGUE }, { Msg_1303_11, EVENT_SB_LAST_DEMO_OVER }, { Msg_1330_38, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1330_39, EVENT_BD_LAST_DEMO_OVER }, { Msg_1330_40, EVENT_LATTER_HALF }, { Msg_1330_41, EVENT_SB_SECOND_VISIT },
    { 0 }
};
_EventDriver ev_3ldk0_rl00_Msg_BookShelf = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)bookshelf_msg }
};
static _MessageList largepict_msg[] = {
    { Msg_1321_03, EVENT_AFTER_PROLOGUE }, { Msg_1303_12, EVENT_SB_LAST_DEMO_OVER }, { Msg_1330_56, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1330_57, EVENT_BD_LAST_DEMO_OVER }, { Msg_1330_58, EVENT_LATTER_HALF }, { Msg_1330_59, EVENT_SB_SECOND_VISIT },
    { 0 }
};
_EventDriver ev_3ldk0_rl00_Msg_LargePict = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)largepict_msg }
};
static _MessageList kitchen_msg[] = {
    { Msg_1321_13, EVENT_AFTER_PROLOGUE }, { Msg_1303_13, EVENT_SB_LAST_DEMO_OVER }, { Msg_1330_73, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1330_74, EVENT_BD_LAST_DEMO_OVER }, { Msg_1330_75, EVENT_LATTER_HALF }, { Msg_1330_76, EVENT_SB_SECOND_VISIT },
    { 0 }
};
_EventDriver ev_3ldk0_rl00_Msg_Kitchen = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)kitchen_msg }
};

// XBOX 0x000dda80 PC 0x004da9f0
static int ev_3ldk0_trgchk_mcd_prologue_only(sfObj *obj)
{
    if (!StageInfoIsAfterPrologue()) return ev_cmn_trgchk_mcd(obj);
    return 0;
}
_EventDriver ev_3ldk0_rl00_Msg_ItemBox = {
    0, ev_3ldk0_trgchk_mcd_prologue_only, ev_cmn_init_mcd_val0__first5, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg_1325_03 }
};
_EventDriver ev_3ldk0_rl00_Msg_Compo = {
    0, ev_3ldk0_trgchk_mcd_prologue_only, ev_cmn_init_mcd_val0__first5, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg_1325_02 }
};

/* the front door as long as it does not stand open; EVENT_PEEPHOLE_USED also lets the player use the peephole */
// XBOX 0x000ddaa0 PC 0x004daa10
static int ev_mes_trgchk(sfObj *obj)
{
    if (Room302EntranceOpen() == 1) return 0;
    if (EVENT_FLAG_CHECK(EVENT_PEEPHOLE_USED)) return ev_cmn_trgchk_mcd(obj);
    return 0;
}

// XBOX 0x000ddac0 PC 0x004daa30
static int ev_3ldk0_rl00_Msg_Front_trgchk(sfObj *obj)
{
    if (Room302EntranceOpen() == 1) return 0;
    if (!StageInfoIsAfterPrologue()) return ev_cmn_trgchk_mcd(obj);
    if (StageInfoIsAfterPrologue() && EVENT_FLAG_CHECK(EVENT_PEEPHOLE_USED)) return ev_cmn_trgchk_mcd(obj);
    return 0;
}

static int ev_3ldk0_rl00_Msg_Front_init(sfObj *obj)
{
    if (!StageInfoIsAfterPrologue()) MessageCtrlDtInit((McdData *)Msg_1322_01);
    else if (EVENT_FLAG_CHECK(EVENT_PEEPHOLE_USED)) MessageCtrlDtInit((McdData *)Msg_1304_01);
    return 1;
}

// XBOX 0x000ddaf0 PC 0x004daa60
static int ev_3ldk0_rl00_Msg_Front_init__first5(sfObj *obj)
{
    if (ev_3ldk0_init_mcd__first5()) return 1;
    return ev_3ldk0_rl00_Msg_Front_init(obj);
}
_EventDriver ev_3ldk0_rl00_Msg_Front = {
    0, ev_3ldk0_rl00_Msg_Front_trgchk, ev_3ldk0_rl00_Msg_Front_init__first5, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg_1322_01,
    (int)Msg_1304_01 }
};
_EventDriver ev_3ldk0_rl00_Msg_1304_02 = { 0, ev_mes_trgchk, ev_cmn_init_mcd_val0, ev_mes_exec_with_se, 0, 0, 0, { (int)Msg_1304_02 } };
_EventDriver ev_3ldk0_rl00_Msg_1304_03 = { 0, ev_mes_trgchk, ev_cmn_init_mcd_val0, ev_mes_exec_with_se, 0, 0, 0, { (int)Msg_1304_03 } };
_EventDriver ev_3ldk0_rl00_Msg_1304_04 = { 0, ev_mes_trgchk, ev_cmn_init_mcd_val0, ev_mes_exec_with_se, 0, 0, 0, { (int)Msg_1304_04 } };
_EventDriver ev_3ldk0_rl00_Msg_1304_05 = { 0, ev_mes_trgchk, ev_cmn_init_mcd_val0, ev_mes_exec_with_se, 0, 0, 0, { (int)Msg_1304_05 } };
_EventDriver ev_3ldk0_rl00_Msg_1304_06 = { 0, ev_mes_trgchk, ev_cmn_init_mcd_val0, ev_mes_exec_with_se, 0, 0, 0, { (int)Msg_1304_06 } };
static _MessageList window_msg[] = {
    { Msg_1321_06, EVENT_AFTER_PROLOGUE }, { Msg_1303_06 }, { 0 }
};

/* not the window of the living room while it is haunted */
// XBOX 0x000ddb40 PC 0x004daab0
int ev_3ldk0_rl00_window_trgchk(void)
{
    if (gamew.scene == SCENE_RL00_LIVING_ROOM && PhenomGetStatus(PHENOM_WINDOW) == PHENOM_STAT_ON) return 0;
    return 1;
}

// XBOX 0x000ddb70 PC 0x004daae0
static int ev_3ldk0_rl01_Msg_Window_trgchk(sfObj *obj)
{
    if (!ev_3ldk0_rl00_window_trgchk()) return 0;
    return ev_cmn_trgchk_mcd_msg_list(obj);
}
_EventDriver ev_3ldk0_rl01_Msg_Window = {
    0, ev_3ldk0_rl01_Msg_Window_trgchk, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)window_msg }
};
static _MessageList tv_msg[] = {
    { Msg_1321_04, EVENT_AFTER_PROLOGUE }, { Msg_1303_04, EVENT_SB_LAST_DEMO_OVER }, { Msg_1330_65, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1330_66, EVENT_MZ_FIRST_DEMO_OVER }, { Msg_1330_66, EVENT_BD_LAST_DEMO_OVER }, { Msg_1330_67, EVENT_LATTER_HALF },
    { Msg_1330_68, EVENT_SB_SECOND_VISIT }, { 0 }
};

// XBOX 0x000ddb90 PC 0x004dab00
static int ev_3ldk0_rl03_Msg_TV_init(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_TV_DRAWN) && !EVENT_FLAG_CHECK(EVENT_TV_OFF)) {
        if (!EVENT_FLAG_CHECK(EVENT_TV_LOOKED_AT)) MessageCtrlDtInit((McdData *)Msg_1312_01);
        else MessageCtrlDtInit((McdData *)Msg_1330_13);
        return 1;
    }
    ev_3ldk0_init_msg_list(obj);
    return 1;
}
_EventDriver ev_3ldk0_rl03_Msg_TV = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_rl03_Msg_TV_init, ev_cmn_exec_mcd, 0, 0, 0, { (int)tv_msg }
};
static _MessageList table_msg[] = {
    { Msg_1321_07, EVENT_AFTER_PROLOGUE }, { Msg_1303_07, EVENT_SB_LAST_DEMO_OVER }, { Msg_1330_69, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1330_70, EVENT_MZ_FIRST_DEMO_OVER }, { Msg_1330_70, EVENT_BD_LAST_DEMO_OVER }, { Msg_1330_71, EVENT_LATTER_HALF },
    { Msg_1330_72, EVENT_SB_SECOND_VISIT }, { 0 }
};

// XBOX 0x000ddc10 PC 0x004dab80
static int ev_3ldk0_rl00_Msg_Table_init(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_TV_DRAWN) && !EVENT_FLAG_CHECK(EVENT_TV_OFF)) {
        MessageCtrlDtInit((McdData *)Msg_1330_26);
        return 1;
    }
    ev_cmn_init_mcd_msg_list(obj);
    return 1;
}
_EventDriver ev_3ldk0_rl00_Msg_Table = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_rl00_Msg_Table_init, ev_cmn_exec_mcd, 0, 0, 0, { (int)table_msg }
};

/* --------- 2212: the dirty coin is washed: it goes dark, a sound for two seconds, a text, and the clean coin */

typedef struct { int timer; } _ev2212work;      /* frames */
#define SE_COIN_WASHED 0xc60c
#define WASH_STEP_BEGIN     0
#define WASH_STEP_DARK      1                   /* until it is */
#define WASH_STEP_SOUND     2
#define WASH_STEP_WAIT      3
#define WASH_STEP_TEXT      4                   /* Msg3ldk0_2212_WASH */
#define WASH_STEP_FADE_IN   5
#define WASH_STEP_LIGHT     6                   /* until the picture is back */
#define WASH_STEP_GET       7                   /* the text with the clean coin */

// XBOX 0x000ddc50 PC 0x004dabc0
static int ev_3ldk0_rl00_2212_trgchk(sfObj *obj)
{
    if (PhenomGetStatus(PHENOM_SINK) == PHENOM_STAT_ON) return 0;
    return ev_cmn_trgchk_mcd(obj);
}

// XBOX 0x000ddc70 PC 0x004dabe0
static int ev_3ldk0_rl00_2212_init(sfObj *obj)
{
    _EventInst *evinst;
    evinst = EventObjEventinst(obj);
    EventInstSetPlayerStopMatchless(evinst, 1);
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_ev2212work));
    return 1;
}

// XBOX 0x000ddca0 PC 0x004dac10
static int ev_3ldk0_rl00_2212_exec(sfObj *obj)
{
    _ev2212work *wk = (_ev2212work *)obj->work_pt0;
    int ret = 0;

    switch (obj->step) {
    case WASH_STEP_BEGIN:
        sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
        obj->step++;
        break;
    case WASH_STEP_DARK:
        if (sfFilterAutoFadeCheckEnd()) obj->step++;
        break;
    case WASH_STEP_SOUND:
        sfSeCallEx(SE_COIN_WASHED, 1.0f, 0.0f, 0, 1);
        wk->timer = sfSysEnvFPS() * 2;
        obj->step++;
        break;
    case WASH_STEP_WAIT:
        if (wk->timer-- == 0) {
            MessageCtrlDtInit((McdData *)Msg3ldk0_2212_WASH);
            obj->step++;
        }
        break;
    case WASH_STEP_TEXT:
        if (MessageCtrlDtMainHoldPuaseDisable()) {
            miscItemmenuEraseItemByKind(ITEM_1SS_COIN_DIRTY);
            obj->step++;
        }
        break;
    case WASH_STEP_FADE_IN:
        sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
        obj->step++;
        break;
    case WASH_STEP_LIGHT:
        if (sfFilterAutoFadeCheckEnd()) {
            MessageCtrlDtInit((McdData *)Msg3ldk0_2212_GET);
            obj->step++;
        }
        break;
    case WASH_STEP_GET:
        if (MessageCtrlDtMainHoldPuaseDisable()) {
            obj->step++;
            ret = 1;
        }
        break;
    }
    return ret;
}
_EventDriver ev_3ldk0_rl00_2212 = { 2212, ev_3ldk0_rl00_2212_trgchk, ev_3ldk0_rl00_2212_init, ev_3ldk0_rl00_2212_exec };

/* --------- the places of the four plates. val[0]: the flag of the plate, val[1]: the text without, val[2]: with it */

// XBOX 0x000dde10 PC 0x004dad80
static int ev_3ldk0_rl03_plate_text_init(sfObj *obj)
{
    _EventInst *evinst;
    sfWork flag;
    sfWork msg;

    evinst = EventObjEventinst(obj);
    flag = EventInstVal(evinst, 0);
    if (!EVENT_FLAG_CHECK(flag.ui)) msg = EventInstVal(evinst, 1);
    else msg = EventInstVal(evinst, 2);
    MessageCtrlDtInit((McdData *)msg.pt);
    return 1;
}
_EventDriver ev_3ldk0_rl03_plate_temp_text = {
    3193, ev_cmn_trgchk_mcd, ev_3ldk0_rl03_plate_text_init, ev_cmn_exec_mcd, 0, 0, 0,
    { EVENT_PLATE_OF_TEMPTATION_SET, (int)Msg3ldk0_PlateOfDesire_Exp, (int)Msg3ldk0_PlateOfDesire_AfterSet }
};
_EventDriver ev_3ldk0_rl03_plate_origin_text = {
    3194, ev_cmn_trgchk_mcd, ev_3ldk0_rl03_plate_text_init, ev_cmn_exec_mcd, 0, 0, 0,
    { EVENT_PLATE_OF_ORIGIN_SET, (int)Msg3ldk0_PlateOfOrigin_Exp, (int)Msg3ldk0_PlateOfOrigin_AfterSet }
};
_EventDriver ev_3ldk0_rl03_plate_surveil_text = {
    3195, ev_cmn_trgchk_mcd, ev_3ldk0_rl03_plate_text_init, ev_cmn_exec_mcd, 0, 0, 0,
    { EVENT_PLATE_OF_SURVEILLANCE_SET, (int)Msg3ldk0_PlateOfObservation_Exp, (int)Msg3ldk0_PlateOfObservation_AfterSet }
};
_EventDriver ev_3ldk0_rl03_plate_chaos_text = {
    3196, ev_cmn_trgchk_mcd, ev_3ldk0_rl03_plate_text_init, ev_cmn_exec_mcd, 0, 0, 0,
    { EVENT_PLATE_OF_CHAOS_SET, (int)Msg3ldk0_PlateOfChaos_Exp, (int)Msg3ldk0_PlateOfChaos_AfterSet }
};

/* --------- the living room again */

/* the meat in the refrigerator */
// XBOX 0x000dde60 PC 0x004dadd0
static int ev_3ldk0_rl00_Msg_PhenomMeat_trgchk(sfObj *obj)
{
    if (!RL00FridgeIsOpen()) return 0;
    if (PhenomGetStatus(PHENOM_FRIGE) != PHENOM_STAT_ON) return 0;
    return ev_cmn_trgchk_mcd(obj);
}
_EventDriver ev_3ldk0_rl00_Msg_PhenomMeat = {
    0, ev_3ldk0_rl00_Msg_PhenomMeat_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg_1330_16 }
};

/* the key of liberation is used at the front door: event 200 */
// XBOX 0x000dde80 PC 0x004dadf0
static int ev_3ldk0_rl00_UseLiberationKey_trgchk(sfObj *obj)
{
    if (!EventFlagCheckMayBegin(200)) return 0;
    return ev_cmn_trgchk_mcd(obj);
}

// XBOX 0x000ddea0 PC 0x004dae10
static int ev_3ldk0_rl00_UseLiberationKey_end(sfObj *obj)
{
    PlayerStopGotmode();
    PlayerStopInvincible();
    EventDriverWakeUpEvent(&ev_3ldk0_rl00_200, 0);
    return 1;
}
_EventDriver ev_3ldk0_rl00_UseLiberationKey = {
    0, ev_3ldk0_rl00_UseLiberationKey_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_3ldk0_rl00_UseLiberationKey_end, 0, {
    (int)Msg3ldk0_UseLiberationKey }
};

/* The same when he only looks at the door and has the key. Never happens: no scene has this event. */
// XBOX 0x000ddec0 PC 0x004dae30
static int ev_3ldk0_rl00_HaveLiberationKey_trgchk(sfObj *obj)
{
    if (!GameItemPossessionNumberSum(ITEM_KEY_OF_LIBERATION)) return 0;
    if (!EventFlagCheckMayBegin(200)) return 0;
    return ev_cmn_trgchk_mcd(obj);
}
_EventDriver ev_3ldk0_rl00_HaveLiberationKey = {
    0, ev_3ldk0_rl00_HaveLiberationKey_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_3ldk0_rl00_UseLiberationKey_end, 0, {
    (int)Msg3ldk0_UseLiberationKey }
};

/* The ceiling fan has fallen down ("clushlight" is the developers'). The text comes once. */
// XBOX 0x000ddef0 PC 0x004dae60
static int ev_3ldk0_rl00_clushlight_trgchk(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_RADIO_NOISE_ONLY)) return 0;
    if (EVENT_FLAG_CHECK(EVENT_FAN_LOOKED_AT)) return 0;
    return ev_cmn_trgchk_mcd(obj);
}

// XBOX 0x000ddf10 PC 0x004dae80
static int ev_3ldk0_rl00_clushlight_end(sfObj *obj)
{
    EVENT_FLAG_ON(EVENT_FAN_LOOKED_AT);
    return 1;
}
_EventDriver ev_3ldk0_rl00_clushlight = {
    0, ev_3ldk0_rl00_clushlight_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_3ldk0_rl00_clushlight_end, 0, { (int)Msg_1330_20 }
};

// XBOX 0x000ddf20 PC 0x004dae90
static int ev_3ldk0_rl00_fridge_trgchk(sfObj *obj)
{
    if (StageInfoIsAfterPrologue()) return 0;
    return ev_cmn_trgchk_mcd(obj);
}
_EventDriver ev_3ldk0_rl00_fridge = {
    0, ev_3ldk0_rl00_fridge_trgchk, ev_cmn_init_mcd_val0__first5, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg_1324_01 }
};
_EventDriver ev_3ldk0_rl00_1334 = EV_TEXT(1334, Msg3ldk0_1334);

/* --------- the bedroom */

static _MessageList lakepict_msg[] = {
    { Msg_1320_01, EVENT_AFTER_PROLOGUE }, { Msg_1302_01, EVENT_SB_LAST_DEMO_OVER }, { Msg_1330_85, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1330_86, EVENT_BD_LAST_DEMO_OVER }, { Msg_1330_87, EVENT_LATTER_HALF }, { Msg_1330_88, EVENT_SB_SECOND_VISIT },
    { 0 }
};
_EventDriver ev_3ldk0_rl01_Msg_LakePict = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)lakepict_msg }
};
static _MessageList churchpict_msg[] = {
    { Msg_1320_02, EVENT_AFTER_PROLOGUE }, { Msg_1302_02, EVENT_SB_LAST_DEMO_OVER }, { Msg_1330_81, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1330_82, EVENT_BD_LAST_DEMO_OVER }, { Msg_1330_83, EVENT_LATTER_HALF }, { Msg_1330_84, EVENT_SB_SECOND_VISIT },
    { 0 }
};

// XBOX 0x000ddf40 PC 0x004daeb0
static int ev_3ldk0_rl01_Msg_ChurchPict_trgchk(sfObj *obj)
{
    if (PhenomGetStatus(PHENOM_PICT) == PHENOM_STAT_ON) return 0;
    return ev_cmn_trgchk_mcd_msg_list(obj);
}
_EventDriver ev_3ldk0_rl01_Msg_ChurchPict = {
    0, ev_3ldk0_rl01_Msg_ChurchPict_trgchk, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)churchpict_msg }
};
static _MessageList lighthouse_msg[] = {
    { Msg_1320_03, EVENT_AFTER_PROLOGUE }, { Msg_1302_03, EVENT_SB_LAST_DEMO_OVER }, { Msg_1330_89, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1330_90, EVENT_BD_LAST_DEMO_OVER }, { Msg_1330_91, EVENT_LATTER_HALF }, { Msg_1330_92, EVENT_SB_SECOND_VISIT },
    { 0 }
};
_EventDriver ev_3ldk0_rl01_Msg_LightHouse = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)lighthouse_msg }
};
static _MessageList cyclepict_msg[] = {
    { Msg_1320_04, EVENT_AFTER_PROLOGUE }, { Msg_1302_04, EVENT_SB_LAST_DEMO_OVER }, { Msg_1330_93, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1330_94, EVENT_BD_LAST_DEMO_OVER }, { Msg_1330_95, EVENT_LATTER_HALF }, { Msg_1330_96, EVENT_SB_SECOND_VISIT },
    { 0 }
};
_EventDriver ev_3ldk0_rl01_Msg_CyclePict = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)cyclepict_msg }
};
static _MessageList note_msg[] = {
    { Msg_1323_01, EVENT_AFTER_PROLOGUE }, { Msg_1305_01, EVENT_SB_LAST_DEMO_OVER }, { Msg_1330_97, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1330_98, EVENT_BD_LAST_DEMO_OVER }, { Msg_1330_99, EVENT_LATTER_HALF }, { Msg_1332_01, EVENT_SB_SECOND_VISIT },
    { Msg_1332_02 }, { 0 }
};
_EventDriver ev_3ldk0_rl01_Msg_Note = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)note_msg }
};
static _MessageList desk_articles_msg[] = {
    { Msg_1323_02, EVENT_AFTER_PROLOGUE }, { Msg_1305_02, EVENT_SB_LAST_DEMO_OVER }, { Msg_1332_03, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1332_04, EVENT_BD_LAST_DEMO_OVER }, { Msg_1332_05, EVENT_LATTER_HALF }, { Msg_1332_06, EVENT_SB_SECOND_VISIT },
    { 0 }
};
_EventDriver ev_3ldk0_rl01_Msg_SmallArticles = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)desk_articles_msg }
};

static int ev_3ldk0_rl01_Msg_Bed_init(sfObj *obj)
{
    if (!StageInfoIsAfterPrologue()) MessageCtrlDtInit((McdData *)Msg_1330_02);
    else if (EVENT_FLAG_CHECK(EVENT_RED_PAGE_5_TAKEN)) MessageCtrlDtInit((McdData *)Msg_1330_03);
    else MessageCtrlDtInit((McdData *)Msg_1330_02);
    return 1;
}

// XBOX 0x000ddf60 PC 0x004daed0
static int ev_3ldk0_rl01_Msg_Bed_init__first5(sfObj *obj)
{
    if (ev_3ldk0_init_mcd__first5()) return 1;
    return ev_3ldk0_rl01_Msg_Bed_init(obj);
}
_EventDriver ev_3ldk0_rl01_Msg_Bed = { 0, ev_cmn_trgchk_mcd, ev_3ldk0_rl01_Msg_Bed_init__first5, ev_cmn_exec_mcd };

/* --------- the bathroom and the store room */

static _MessageList underhole_msg[] = {
    { Msg_1307_02, EVENT_SB_LAST_DEMO_OVER }, { Msg_1308_02, EVENT_FR_LAST_DEMO_OVER }, { Msg_1332_13, EVENT_MZ_LAST_DEMO_OVER },
    { Msg_1332_14, EVENT_BD_LAST_DEMO_OVER }, { Msg_1332_15, EVENT_LATTER_HALF }, { Msg_1332_16 }, { 0 }
};

// XBOX 0x000ddfb0 PC 0x004daf20
static int ev_3ldk0_rl03_Msg_UnderHole_trgchk(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_BATH_NOISE_OVER)) return 0;
    return ev_cmn_trgchk_mcd_msg_list(obj);
}
_EventDriver ev_3ldk0_rl03_Msg_UnderHole = {
    0, ev_3ldk0_rl03_Msg_UnderHole_trgchk, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)underhole_msg }
};

// XBOX 0x000ddfd0 PC 0x004daf40
static int ev_3ldk0_rl03_Msg_Shelf_init(sfObj *obj)
{
    if (!StageInfoIsAfterPrologue()) MessageCtrlDtInit((McdData *)Msg_1324_05);
    else if (HoleBathroomHoleLevel() == HOLE_LEVEL_FOREST || HoleBathroomHoleLevel() == HOLE_LEVEL_SUBWAY)
        MessageCtrlDtInit((McdData *)Msg_1307_05);
    else MessageCtrlDtInit((McdData *)Msg_1306_05);
    return 1;
}
_EventDriver ev_3ldk0_rl03_Msg_Shelf = { 0, ev_cmn_trgchk_mcd, ev_3ldk0_rl03_Msg_Shelf_init, ev_cmn_exec_mcd };
static _MessageList washstand_msg[] = {
    { Msg_1306_04, EVENT_BATH_NOISE_OVER }, { Msg_1307_01, EVENT_SB_LAST_DEMO_OVER }, { Msg_1308_01, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1332_17, EVENT_MZ_LAST_DEMO_OVER }, { Msg_1332_18, EVENT_BD_LAST_DEMO_OVER }, { Msg_1332_19, EVENT_LATTER_HALF },
    { Msg_1332_20 }, { 0 }
};
_EventDriver ev_3ldk0_rl03_Msg_Washstand = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)washstand_msg }
};
static _MessageList toilet_msg[] = {
    { Msg_1306_01, EVENT_BATH_NOISE_OVER }, { Msg_1307_03, EVENT_SB_LAST_DEMO_OVER }, { Msg_1332_07, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1332_08, EVENT_MZ_LAST_DEMO_OVER }, { Msg_1332_09, EVENT_BD_LAST_DEMO_OVER }, { Msg_1332_10, EVENT_LATTER_HALF },
    { Msg_1332_12 }, { 0 }
};
_EventDriver ev_3ldk0_rl03_Msg_Toilet = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)toilet_msg }
};
static _MessageList bathtub_msg[] = {
    { Msg_1306_02, EVENT_BATH_NOISE_OVER }, { Msg_1307_06, EVENT_SB_LAST_DEMO_OVER }, { Msg_1307_06, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1307_06, EVENT_SHOWER_BEGUN }, { Msg_1312_02 }, { 0 }
};
_EventDriver ev_3ldk0_rl03_Msg_Bathtub = { 0, ev_cmn_trgchk_mcd, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)bathtub_msg } };

// XBOX 0x000de030 PC 0x004dafa0
static int ev_3ldk0_rl03_Msg_BathtubWall_trgchk(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_SHOWER_BEGUN)) return 0;
    return ev_cmn_trgchk_mcd(obj);
}
_EventDriver ev_3ldk0_rl03_Msg_BathtubWall = {
    0, ev_3ldk0_rl03_Msg_BathtubWall_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg_1312_04 }
};
static _MessageList shower_msg[] = {
    { Msg_1306_03, EVENT_BATH_NOISE_OVER }, { Msg_1307_04, EVENT_SB_LAST_DEMO_OVER }, { Msg_1307_04, EVENT_FR_LAST_DEMO_OVER },
    { Msg_1307_04, EVENT_SHOWER_BEGUN }, { Msg_1312_03 }, { 0 }
};
_EventDriver ev_3ldk0_rl02_Msg_Shower = { 0, ev_cmn_trgchk_mcd, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)shower_msg } };

// XBOX 0x000de050 PC 0x004dafc0
static int ev_3ldk0_rl02_2217_exec(sfObj *obj)
{
    if (ev_cmn_exec_mcd(obj)) {
        miscItemmenuEraseItemByKind(ITEM_PRISONERS_SHIRT);
        return 1;
    }
    return 0;
}
_EventDriver ev_3ldk0_rl02_2217 = {
    2217, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_3ldk0_rl02_2217_exec, 0, 0, 0, { (int)Msg3ldk0_2217 }
};
_EventDriver ev_3ldk0_rl02_Msg_CloseHole = EV_TEXT(0, Msg3ldk0_CloseHole);

// XBOX 0x000de080 PC 0x004daff0
static int ev_3ldk0_rl03_Msg_Drier_init(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_WASHER_BEGUN)) {
        if (!EVENT_FLAG_CHECK(EVENT_DRYER_LOOKED_AT)) MessageCtrlDtInit((McdData *)Msg_1314_First);
        else MessageCtrlDtInit((McdData *)Msg_1314_02);
    } else {
        MessageCtrlDtInit((McdData *)Msg_1309_01);
    }
    return 1;
}

// XBOX 0x000de0d0 PC 0x004db040
static int ev_3ldk0_rl03_Msg_Drier_end(sfObj *obj)
{
    ev_3ldk0_2209_washer_off();
    return 1;
}
_EventDriver ev_3ldk0_rl03_Msg_Drier = {
    0, ev_cmn_trgchk_mcd, ev_3ldk0_rl03_Msg_Drier_init, ev_cmn_exec_mcd, 0, ev_3ldk0_rl03_Msg_Drier_end
};
_EventDriver ev_3ldk0_rl03_Msg_WashingMachine = EV_TEXT(0, Msg_1309_02);
static _MessageList upperpart_shelf_msg[] = {
    { Msg_1309_03, EVENT_SB_LAST_DEMO_OVER }, { MsgCommon_NotWorrisome, EVENT_STORE_ROOM_SOUND_HEARD }, { Msg_1309_06 }, { 0 }
};
_EventDriver ev_3ldk0_rl03_Msg_UpperpartShelf = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)upperpart_shelf_msg }
};

// XBOX 0x000de0e0 PC 0x004db050
static int ev_3ldk0_rl03_Msg_ToolShelf_init(sfObj *obj)
{
    if (GameItemFlagGet(ITEM_CUTTER_KNIFE) && GameItemFlagGet(ITEM_STUN_GUN)) MessageCtrlDtInit((McdData *)Msg_1309_04);
    else MessageCtrlDtInit((McdData *)Msg_1303_02);
    return 1;
}
_EventDriver ev_3ldk0_rl03_Msg_ToolShelf = { 0, ev_cmn_trgchk_mcd, ev_3ldk0_rl03_Msg_ToolShelf_init, ev_cmn_exec_mcd };
_EventDriver ev_3ldk0_rl03_Msg_LongerShelf = EV_TEXT(0, Msg_1309_05);
_EventDriver ev_3ldk0_rl03_Msg_Kerosene = EV_TEXT(0, Msg3ldk0_1330_01);
_EventDriver ev_3ldk0_rl03_2216 = EV_TEXT(2216, Msg3ldk0_2216);

/* --------- things in the room behind the living room's wall: scene 5, rl04, whatever the names say */

static _MessageList rl05_fridge_msg[] = {
    { Msg_1338_01 }, { 0 }
};
_EventDriver ev_3ldk0_rl05_Msg_Fridge = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)rl05_fridge_msg }
};
static _MessageList rl05_cutlery_msg[] = {
    { Msg_1338_02 }, { 0 }
};
_EventDriver ev_3ldk0_rl05_Msg_Cutlery = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)rl05_cutlery_msg }
};
static _MessageList rl05_oil_msg[] = {
    { Msg_1338_03 }, { 0 }
};
_EventDriver ev_3ldk0_rl05_Msg_Oil = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)rl05_oil_msg }
};
static _MessageList rl05_cup_msg[] = {
    { Msg_1338_04 }, { 0 }
};
_EventDriver ev_3ldk0_rl05_Msg_Cup = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)rl05_cup_msg }
};
static _MessageList rl05_vessel_msg[] = {
    { Msg_1338_05 }, { 0 }
};
_EventDriver ev_3ldk0_rl05_Msg_Vessel = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)rl05_vessel_msg }
};
static _MessageList rl05_book_msg[] = {
    { Msg_1338_06 }, { 0 }
};
_EventDriver ev_3ldk0_rl05_Msg_Book = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)rl05_book_msg }
};
static _MessageList rl05_shelf1_msg[] = {
    { Msg_1338_07 }, { 0 }
};
_EventDriver ev_3ldk0_rl05_Msg_Shelf1 = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)rl05_shelf1_msg }
};
static _MessageList rl05_shelf2_msg[] = {
    { Msg_1338_08 }, { 0 }
};
_EventDriver ev_3ldk0_rl05_Msg_Shelf2 = {
    0, ev_cmn_trgchk_mcd_msg_list, ev_3ldk0_init_msg_list, ev_cmn_exec_mcd, 0, 0, 0, { (int)rl05_shelf2_msg }
};

/* --------- the room behind the wall */

_EventDriver ev_3ldk0_rl04_199_findkey = EV_TEXT(3198, Msg3ldk0_FindLiberationKey);
typedef struct { int goto_msg; } _rl04_Msg_Hollow_Work;         /* 1: the player was asked whether Henry shall go into the hollow */

// XBOX 0x000de130 PC 0x004db0a0
static int ev_3ldk0_rl04_Msg_Hollow_init(sfObj *obj)
{
    _rl04_Msg_Hollow_Work *wk;

    wk = (_rl04_Msg_Hollow_Work *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_rl04_Msg_Hollow_Work)));
    if (gamew.real_scene == RL_MAP_HIDDEN_ROOM) {
        MessageCtrlDtInit((McdData *)Msg_1330_10);
    } else if (!GameItemPossessionNumberSum(ITEM_NAVEL_STRING)) {
        MessageCtrlDtInit((McdData *)Msg_1330_19);
    } else {
        MessageCtrlDtInit((McdData *)Msg_1330_12);
        wk->goto_msg = 1;
    }
    return 1;
}

// XBOX 0x000de1b0 PC 0x004db120
static int ev_3ldk0_rl04_Msg_Hollow_end(sfObj *obj)
{
    _rl04_Msg_Hollow_Work *wk = (_rl04_Msg_Hollow_Work *)obj->work_pt0;
    if (wk->goto_msg && MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) EventDriverWakeUpEvent(&ev_3ldk0_rl04b_217, 0);
    return 1;
}
_EventDriver ev_3ldk0_rl04_Msg_Hollow = {
    0, ev_cmn_trgchk_mcd, ev_3ldk0_rl04_Msg_Hollow_init, ev_cmn_exec_mcd, 0, ev_3ldk0_rl04_Msg_Hollow_end
};

// XBOX 0x000de1e0 PC 0x004db150
static int ev_3ldk0_rl04_Msg_Walter_trgchk(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_LIBERATION_KEY_TAKEN)) return 0;
    return ev_cmn_trgchk_mcd(obj);
}

// XBOX 0x000de200 PC 0x004db170
static int ev_3ldk0_rl04_Msg_Walter_init(sfObj *obj)
{
    if (gamew.real_scene == RL_MAP_HIDDEN_ROOM) MessageCtrlDtInit((McdData *)Msg_1330_09);
    else MessageCtrlDtInit((McdData *)Msg_1330_11);
    return 1;
}
_EventDriver ev_3ldk0_rl04_Msg_Walter = { 0, ev_3ldk0_rl04_Msg_Walter_trgchk, ev_3ldk0_rl04_Msg_Walter_init, ev_cmn_exec_mcd };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
