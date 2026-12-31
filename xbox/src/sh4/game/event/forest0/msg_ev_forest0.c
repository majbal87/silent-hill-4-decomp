/* sh4/game/event/forest0/msg_ev_forest0.c: the message programs of the forest world (see game_event.h). The words themselves are in the packs
   MES_PACK_COMMON, _ITEM, _MEMO and _FOREST: a number here is a place in a pack. */
#define NO_PC_FLOATS                            /* XBOX: no copy of the three numbers of sh4.h stands before this file's variables in the Xbox program */
#include "ev_forest0.h"

unsigned int MsgForest0_025[] = MSG_GET_ITEM(MES_PACK_FOREST, 45, 46, ITEM_SHOVEL_WITH_BLOOD_CHARACTER);

/* from now on demo 022 takes the place of 020 (ev_forest0_demo.c) */
// XBOX 0x000e4030 PC 0x004e0f50
static void MsgForest0_091_func(void) { EVENT_FLAG_ON(EVENT_FR09_DOOR_LOCKED); }
unsigned int MsgForest0_091[] = {
    MCD_FUNC_PACK, MES_PACK_FOREST, MCD_MSG_SUBTITLES, 65, MCD_FUNC_CALL, (unsigned int)MsgForest0_091_func, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgForest0_092[] = MSG_TEXT(MES_PACK_FOREST, 66);
unsigned int MsgForest0_094[] = MSG_TEXT(MES_PACK_FOREST, 67);
unsigned int MsgForest0_095[] = {
    MCD_FUNC_PACK, MES_PACK_FOREST, MCD_MSG_SUBTITLES, 68, MCD_FUNC_GET_ITEM, ITEM_RUSTY_BLOODY_KEY, MCD_FUNC_CALL_DISP,
    (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgForest0_096[] = MSG_TEXT(MES_PACK_FOREST, 69);
/* the memo in scene 20: while Henry reads, something is heard to open, after a second or on the second page, and to close, after three seconds */
static int msg097_step;                         /* MSG097_STEP_...; after them both sounds are over */
static int msg097_se_close;
static int msg097_se_open;
#define MSG097_STEP_OPEN 0
#define MSG097_STEP_CLOSE 1

// XBOX 0x000e4040 PC 0x004e0f60
static void MsgForest0_097_func_disp(void)
{
    sgVec4 pos = { 1122.2812f, -300.0f, 352.90918f };
    unsigned int timer;

    timer = MessageCtrlDtDispTimer();
    if (timer == 0) {
        msg097_se_open = 0;
        msg097_se_close = 0;
        msg097_step = MSG097_STEP_OPEN;
    }
    switch (msg097_step) {
    case MSG097_STEP_OPEN:
        if (timer >= (unsigned int)(1.0f * sfSysEnvFPS()) || MessageNowPage() >= 2) {
            sfSePosCallEx(SE_WOOD_DOOR_OPEN, 1.0f, pos, 0, 0, 4000.0f, 1);
            msg097_se_open = 1;
            msg097_step++;
        }
        break;
    case MSG097_STEP_CLOSE:
        if (timer >= (unsigned int)(sfSysEnvFPS() * 3)) {
            sfSePosCallEx(SE_WOOD_DOOR_CLOSE, 1.0f, pos, 0, 0, 4000.0f, 1);
            msg097_se_close = 1;
            msg097_step++;
        }
        break;
    }
}

/* turned over too soon: then it closes now */
// XBOX 0x000e4150 PC 0x004e1060
static void MsgForest0_097_func_send(void)
{
    sgVec4 pos = { 1122.2812f, -300.0f, 352.90918f };

    if (msg097_se_open) {
        if (!msg097_se_close) {
            sfSePosCallEx(SE_WOOD_DOOR_CLOSE, 1.0f, pos, 0, 0, 4000.0f, 1);
            msg097_se_close = 1;
            msg097_step++;
        }
    }
}
unsigned int MsgForest0_097[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 45, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 46, 0, MCD_FUNC_CALL_DISP,
    (unsigned int)MsgForest0_097_func_disp, MCD_FUNC_CALL, (unsigned int)MsgForest0_097_func_send, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 47,
    MCD_FUNC_GET_ITEM, ITEM_SCRAP_OF_BIBLE, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgForest0_180[] = {
    MCD_FUNC_PACK, MES_PACK_FOREST, MCD_MSG_SELECT, 70, MCD_ANSWER_0, MCD_FUNC_CALL, (unsigned int)ev_forest0_fr23_180_MoveExecute, MCD_GO_END,
    MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgForest0_181[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 84, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 85, 1, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 86, MCD_FUNC_GET_ITEM,
    ITEM_HOLY_MOTHER_21_SACRAMENTS, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgForest0_182_01[] = MSG_TEXT(MES_PACK_FOREST, 71);
unsigned int MsgForest0_182_02[] = MSG_TEXT(MES_PACK_FOREST, 72);
unsigned int MsgForest0_183[] = MSG_TEXT(MES_PACK_FOREST, 73);
unsigned int MsgForest0_184[] = MSG_GET_ITEM(MES_PACK_FOREST, 74, 75, ITEM_ARMORIAL_MEDAL);
unsigned int MsgForest0_185[] = MSG_TEXT(MES_PACK_FOREST, 76);
unsigned int MsgForest0_247[] = MSG_TEXT(MES_PACK_FOREST, 29);
unsigned int MsgForest0_249_01[] = MSG_TEXT(MES_PACK_FOREST, 0);
unsigned int MsgForest0_249_02[] = MSG_TEXT(MES_PACK_FOREST, 1);
unsigned int MsgForest0_249_03[] = MSG_TEXT(MES_PACK_FOREST, 2);
unsigned int MsgForest0_249_04[] = MSG_TEXT(MES_PACK_FOREST, 3);
unsigned int MsgForest0_CandleStand[] = MSG_TEXT(MES_PACK_FOREST, 198);
unsigned int MsgForest0_2260[] = {
    MCD_FUNC_PACK, MES_PACK_FOREST, MCD_MSG_SUBTITLES, 198, MCD_GO_NEXT, MCD_MSG_SELECT, 196, MCD_FUNC_CALL_DISP,
    (unsigned int)MessageCtrlDtDispFuncSetIgetSound, MCD_ANSWER_0, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END, MCD_MSG_SUBTITLES, 197,
    MCD_FUNC_GET_ITEM, ITEM_CLUB, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgForest0_2261[] = {
    MCD_FUNC_PACK, MES_PACK_FOREST, MCD_MSG_SELECT, 191, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetIgetSound, MCD_ANSWER_0, MCD_GO_END,
    MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgForest0_2262[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 221, MCD_GO_NEXT, MCD_MSG_MEMO, 222, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 223, MCD_FUNC_GET_ITEM,
    ITEM_DOLLS_TEXT, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
/* XBOX: a text comes before the question for each part of the doll; the PC begins with the question (MSG_GET_ITEM). The macro's name is ours. */
#define MSG_TEXT_GET_ITEM(pack, text, question, got, item) { \
    MCD_FUNC_PACK, pack, MCD_MSG_SUBTITLES, text, MCD_GO_NEXT, \
    MCD_MSG_SELECT, question, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetIgetSound, \
    MCD_ANSWER_0, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END, MCD_MSG_SUBTITLES, got, MCD_FUNC_GET_ITEM, item, MCD_GO_END, MCD_LIST_END }
unsigned int MsgForest0_2263[] = MSG_TEXT_GET_ITEM(MES_PACK_ITEM, 285, 286, 287, ITEM_DOLLS_HEAD);
unsigned int MsgForest0_2264[] = MSG_TEXT_GET_ITEM(MES_PACK_ITEM, 291, 292, 293, ITEM_DOLLS_RIGHT_ARM);
unsigned int MsgForest0_2265[] = MSG_TEXT_GET_ITEM(MES_PACK_ITEM, 302, 303, 304, ITEM_DOLLS_LEFT_ARM);
unsigned int MsgForest0_2266[] = MSG_TEXT_GET_ITEM(MES_PACK_ITEM, 308, 309, 310, ITEM_DOLLS_RIGHT_LEG);
unsigned int MsgForest0_2267[] = MSG_TEXT_GET_ITEM(MES_PACK_ITEM, 314, 315, 316, ITEM_DOLLS_LEFT_LEG);
unsigned int MsgForest0_2268_1[] = MSG_TEXT(MES_PACK_ITEM, 288);
unsigned int MsgForest0_2268_2[] = MSG_TEXT(MES_PACK_ITEM, 294);
unsigned int MsgForest0_2268_3[] = MSG_TEXT(MES_PACK_ITEM, 305);
unsigned int MsgForest0_2268_4[] = MSG_TEXT(MES_PACK_ITEM, 311);
unsigned int MsgForest0_2268_5[] = MSG_TEXT(MES_PACK_ITEM, 317);
unsigned int MsgForest0_2270[] = MSG_TEXT(MES_PACK_FOREST, 195);
unsigned int MsgForest0_2271[] = MSG_GET_ITEM(MES_PACK_ITEM, 352, 353, ITEM_PLATE_OF_ORIGIN);
unsigned int MsgForest0_GetPick[] = MSG_GET_ITEM(MES_PACK_ITEM, 161, 162, ITEM_PICK_OF_DESPAIR);
unsigned int MsgForest0_701_01[] = MSG_TEXT(MES_PACK_FOREST, 174);
unsigned int MsgForest0_701_02[] = MSG_TEXT(MES_PACK_FOREST, 175);
unsigned int MsgForest0_701_03[] = MSG_TEXT(MES_PACK_FOREST, 176);
unsigned int MsgForest0_701_04[] = MSG_TEXT(MES_PACK_FOREST, 177);
unsigned int MsgForest0_701_05[] = MSG_TEXT(MES_PACK_FOREST, 178);
unsigned int MsgForest0_701_06[] = MSG_TEXT(MES_PACK_FOREST, 179);
unsigned int MsgForest0_701_07[] = MSG_TEXT(MES_PACK_FOREST, 180);
unsigned int MsgForest0_702_01[] = MSG_TEXT(MES_PACK_FOREST, 181);
unsigned int MsgForest0_702_02[] = MSG_TEXT(MES_PACK_FOREST, 182);
unsigned int MsgForest0_708[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 187, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 188, 31, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 189,
    MCD_FUNC_GET_ITEM, ITEM_BURNED_OUT_MEMO, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgForest0_709[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 193, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 194, 30, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 195,
    MCD_FUNC_GET_ITEM, ITEM_JASPERS_MEMO, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgForest0_702_03[] = MSG_TEXT(MES_PACK_FOREST, 183);
unsigned int MsgForest0_702_04[] = MSG_TEXT(MES_PACK_FOREST, 184);
unsigned int MsgForest0_702_05[] = MSG_TEXT(MES_PACK_FOREST, 185);
unsigned int MsgForest0_703_01[] = MSG_TEXT(MES_PACK_FOREST, 186);
unsigned int MsgForest0_703_02[] = MSG_TEXT(MES_PACK_FOREST, 187);
unsigned int MsgForest0_703_03[] = MSG_TEXT(MES_PACK_FOREST, 188);
unsigned int MsgForest0_703_04[] = MSG_TEXT(MES_PACK_FOREST, 189);
unsigned int MsgForest0_704_01[] = MSG_TEXT(MES_PACK_FOREST, 190);
unsigned int MsgForest0_712_01[] = MSG_TEXT(MES_PACK_FOREST, 199);
unsigned int MsgForest0_712_02[] = MSG_TEXT(MES_PACK_FOREST, 200);
unsigned int MsgForest0_712_03[] = MSG_TEXT(MES_PACK_FOREST, 201);
unsigned int MsgForest0_712_04[] = MSG_TEXT(MES_PACK_FOREST, 202);
unsigned int MsgForest0_712_05[] = MSG_TEXT(MES_PACK_FOREST, 203);
unsigned int MsgForest0_712_06[] = MSG_TEXT(MES_PACK_FOREST, 204);
unsigned int MsgForest0_712_07[] = MSG_TEXT(MES_PACK_FOREST, 205);
unsigned int MsgForest0_712_08[] = MSG_TEXT(MES_PACK_FOREST, 206);
unsigned int MsgForest0_712_09[] = MSG_TEXT(MES_PACK_FOREST, 207);
unsigned int MsgForest0_712_10[] = MSG_TEXT(MES_PACK_FOREST, 208);
unsigned int MsgForest0_712_11[] = MSG_TEXT(MES_PACK_FOREST, 209);
unsigned int MsgForest0_712_12[] = MSG_TEXT(MES_PACK_FOREST, 210);
unsigned int MsgForest0_712_13[] = MSG_TEXT(MES_PACK_FOREST, 211);
unsigned int MsgForest0_712_14[] = MSG_TEXT(MES_PACK_FOREST, 212);
unsigned int MsgForest0_712_15[] = MSG_TEXT(MES_PACK_FOREST, 213);
unsigned int MsgForest0_712_16[] = MSG_TEXT(MES_PACK_FOREST, 214);
unsigned int MsgForest0_712_17[] = MSG_TEXT(MES_PACK_FOREST, 215);
unsigned int MsgForest0_712_18[] = MSG_TEXT(MES_PACK_FOREST, 216);
unsigned int MsgForest0_712_19[] = MSG_TEXT(MES_PACK_FOREST, 217);
unsigned int MsgForest0_712_20[] = MSG_TEXT(MES_PACK_FOREST, 218);
unsigned int MsgForest0_712_21[] = MSG_TEXT(MES_PACK_FOREST, 219);
unsigned int MsgForest0_712_22[] = MSG_TEXT(MES_PACK_FOREST, 220);
unsigned int MsgForest0_712_23[] = MSG_TEXT(MES_PACK_FOREST, 221);
unsigned int MsgForest0_712_24[] = MSG_TEXT(MES_PACK_FOREST, 222);
unsigned int MsgForest0_806_01[] = MSG_TEXT(MES_PACK_COMMON, 305);
unsigned int MsgBuilding0_GetSpadeMashy[] = MSG_GET_ITEM(MES_PACK_ITEM, 95, 96, ITEM_SPADE_MASHY);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
