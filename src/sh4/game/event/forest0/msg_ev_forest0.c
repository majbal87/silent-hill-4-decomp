/* sh4/game/event/forest0/msg_ev_forest0.c: the message programs of the forest world (see game_event.h). The words themselves are in the message
   packs 0, 1, 2 and 6: a number here is a place in a pack. */
#include "ev_forest0.h"

unsigned int MsgForest0_025[] = MSG_GET_ITEM(6, 45, 46, ITEM_SHOVEL_WITH_BLOOD_CHARACTER);

/* from now on demo 022 takes the place of 020 (ev_forest0_demo.c) */
// PC 0x004e0f50
static void MsgForest0_091_func(void) { EVENT_FLAG_ON(EVENT_FR09_DOOR_LOCKED); }
unsigned int MsgForest0_091[] = {
    MCD_FUNC_PACK, 6, MCD_MSG_SUBTITLES, 65, MCD_FUNC_CALL, (unsigned int)MsgForest0_091_func, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgForest0_092[] = MSG_TEXT(6, 66);
unsigned int MsgForest0_094[] = MSG_TEXT(6, 67);
unsigned int MsgForest0_095[] = {
    MCD_FUNC_PACK, 6, MCD_MSG_SUBTITLES, 68, MCD_FUNC_GET_ITEM, ITEM_RUSTY_BLOODY_KEY, MCD_FUNC_CALL_DISP,
    (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgForest0_096[] = MSG_TEXT(6, 69);
/* the memo in scene 20: while Henry reads, something is heard to open, after a second or on the second page, and to close, after three seconds */
static int msg097_step;
static int msg097_se_close;
static int msg097_se_open;

// PC 0x004e0f60
static void MsgForest0_097_func_disp(void)
{
    sgVec4 pos = { 1122.2812f, -300.0f, 352.90918f };
    unsigned int timer;

    timer = MessageCtrlDtDispTimer();
    if (timer == 0) {
        msg097_se_open = 0;
        msg097_se_close = 0;
        msg097_step = 0;
    }
    switch (msg097_step) {
    case 0:
        if (timer >= (unsigned int)(1.0f * sfSysEnvFPS()) || MessageNowPage() >= 2) {
            sfSePosCallEx(SE_WOOD_DOOR_OPEN, 1.0f, pos, 0, 0, 4000.0f, 1);
            msg097_se_open = 1;
            msg097_step++;
        }
        break;
    case 1:
        if (timer >= (unsigned int)(sfSysEnvFPS() * 3)) {
            sfSePosCallEx(SE_WOOD_DOOR_CLOSE, 1.0f, pos, 0, 0, 4000.0f, 1);
            msg097_se_close = 1;
            msg097_step++;
        }
        break;
    }
}

/* turned over too soon: then it closes now */
// PC 0x004e1060
static void MsgForest0_097_func_send(void)
{
    sgVec4 pos = { 1122.2812f, -300.0f, 352.90918f, 0.0f };

    if (msg097_se_open) {
        if (!msg097_se_close) {
            sfSePosCallEx(SE_WOOD_DOOR_CLOSE, 1.0f, pos, 0, 0, 4000.0f, 1);
            msg097_se_close = 1;
            msg097_step++;
        }
    }
}
unsigned int MsgForest0_097[] = {
    MCD_FUNC_PACK, 2, MCD_MSG_SUBTITLES, 45, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 46, 0, MCD_FUNC_CALL_DISP,
    (unsigned int)MsgForest0_097_func_disp, MCD_FUNC_CALL, (unsigned int)MsgForest0_097_func_send, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 47,
    MCD_FUNC_GET_ITEM, ITEM_SCRAP_OF_BIBLE, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgForest0_180[] = {
    MCD_FUNC_PACK, 6, MCD_MSG_SELECT, 70, MCD_ANSWER_0, MCD_FUNC_CALL, (unsigned int)ev_forest0_fr23_180_MoveExecute, MCD_GO_END,
    MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgForest0_181[] = {
    MCD_FUNC_PACK, 2, MCD_MSG_SUBTITLES, 83, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 84, 1, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 85, MCD_FUNC_GET_ITEM,
    ITEM_HOLY_MOTHER_21_SACRAMENTS, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgForest0_182_01[] = MSG_TEXT(6, 71);
unsigned int MsgForest0_182_02[] = MSG_TEXT(6, 72);
unsigned int MsgForest0_183[] = MSG_TEXT(6, 73);
unsigned int MsgForest0_184[] = MSG_GET_ITEM(6, 74, 75, ITEM_ARMORIAL_MEDAL);
unsigned int MsgForest0_185[] = MSG_TEXT(6, 76);
unsigned int MsgForest0_247[] = MSG_TEXT(6, 29);
unsigned int MsgForest0_249_01[] = MSG_TEXT(6, 0);
unsigned int MsgForest0_249_02[] = MSG_TEXT(6, 1);
unsigned int MsgForest0_249_03[] = MSG_TEXT(6, 2);
unsigned int MsgForest0_249_04[] = MSG_TEXT(6, 3);
unsigned int MsgForest0_CandleStand[] = MSG_TEXT(6, 198);
unsigned int MsgForest0_2260[] = {
    MCD_FUNC_PACK, 6, MCD_MSG_SUBTITLES, 198, MCD_GO_NEXT, MCD_MSG_SELECT, 196, MCD_FUNC_CALL_DISP,
    (unsigned int)MessageCtrlDtDispFuncSetIgetSound, MCD_ANSWER_0, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END, MCD_MSG_SUBTITLES, 197,
    MCD_FUNC_GET_ITEM, ITEM_CLUB, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgForest0_2261[] = {
    MCD_FUNC_PACK, 6, MCD_MSG_SELECT, 191, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetIgetSound, MCD_ANSWER_0, MCD_GO_END,
    MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgForest0_2262[] = {
    MCD_FUNC_PACK, 2, MCD_MSG_SUBTITLES, 219, MCD_GO_NEXT, MCD_MSG_MEMO, 220, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 221, MCD_FUNC_GET_ITEM,
    ITEM_DOLLS_TEXT, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgForest0_2263[] = MSG_GET_ITEM(1, 282, 283, ITEM_DOLLS_HEAD);
unsigned int MsgForest0_2264[] = MSG_GET_ITEM(1, 287, 288, ITEM_DOLLS_RIGHT_ARM);
unsigned int MsgForest0_2265[] = MSG_GET_ITEM(1, 297, 298, ITEM_DOLLS_LEFT_ARM);
unsigned int MsgForest0_2266[] = MSG_GET_ITEM(1, 302, 303, ITEM_DOLLS_RIGHT_LEG);
unsigned int MsgForest0_2267[] = MSG_GET_ITEM(1, 307, 308, ITEM_DOLLS_LEFT_LEG);
unsigned int MsgForest0_2268_1[] = MSG_TEXT(1, 284);
unsigned int MsgForest0_2268_2[] = MSG_TEXT(1, 289);
unsigned int MsgForest0_2268_3[] = MSG_TEXT(1, 299);
unsigned int MsgForest0_2268_4[] = MSG_TEXT(1, 304);
unsigned int MsgForest0_2268_5[] = MSG_TEXT(1, 309);
unsigned int MsgForest0_2270[] = MSG_TEXT(6, 195);
unsigned int MsgForest0_2271[] = MSG_GET_ITEM(1, 344, 345, ITEM_PLATE_OF_ORIGIN);
unsigned int MsgForest0_GetPick[] = MSG_GET_ITEM(1, 161, 162, ITEM_PICK_OF_DESPAIR);
unsigned int MsgForest0_701_01[] = MSG_TEXT(6, 174);
unsigned int MsgForest0_701_02[] = MSG_TEXT(6, 175);
unsigned int MsgForest0_701_03[] = MSG_TEXT(6, 176);
unsigned int MsgForest0_701_04[] = MSG_TEXT(6, 177);
unsigned int MsgForest0_701_05[] = MSG_TEXT(6, 178);
unsigned int MsgForest0_701_06[] = MSG_TEXT(6, 179);
unsigned int MsgForest0_701_07[] = MSG_TEXT(6, 180);
unsigned int MsgForest0_702_01[] = MSG_TEXT(6, 181);
unsigned int MsgForest0_702_02[] = MSG_TEXT(6, 182);
unsigned int MsgForest0_708[] = {
    MCD_FUNC_PACK, 2, MCD_MSG_SUBTITLES, 185, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 186, 31, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 187,
    MCD_FUNC_GET_ITEM, ITEM_BURNED_OUT_MEMO, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgForest0_709[] = {
    MCD_FUNC_PACK, 2, MCD_MSG_SUBTITLES, 191, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 192, 30, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 193,
    MCD_FUNC_GET_ITEM, ITEM_JASPERS_MEMO, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgForest0_702_03[] = MSG_TEXT(6, 183);
unsigned int MsgForest0_702_04[] = MSG_TEXT(6, 184);
unsigned int MsgForest0_702_05[] = MSG_TEXT(6, 185);
unsigned int MsgForest0_703_01[] = MSG_TEXT(6, 186);
unsigned int MsgForest0_703_02[] = MSG_TEXT(6, 187);
unsigned int MsgForest0_703_03[] = MSG_TEXT(6, 188);
unsigned int MsgForest0_703_04[] = MSG_TEXT(6, 189);
unsigned int MsgForest0_704_01[] = MSG_TEXT(6, 190);
unsigned int MsgForest0_712_01[] = MSG_TEXT(6, 199);
unsigned int MsgForest0_712_02[] = MSG_TEXT(6, 200);
unsigned int MsgForest0_712_03[] = MSG_TEXT(6, 201);
unsigned int MsgForest0_712_04[] = MSG_TEXT(6, 202);
unsigned int MsgForest0_712_05[] = MSG_TEXT(6, 203);
unsigned int MsgForest0_712_06[] = MSG_TEXT(6, 204);
unsigned int MsgForest0_712_07[] = MSG_TEXT(6, 205);
unsigned int MsgForest0_712_08[] = MSG_TEXT(6, 206);
unsigned int MsgForest0_712_09[] = MSG_TEXT(6, 207);
unsigned int MsgForest0_712_10[] = MSG_TEXT(6, 208);
unsigned int MsgForest0_712_11[] = MSG_TEXT(6, 209);
unsigned int MsgForest0_712_12[] = MSG_TEXT(6, 210);
unsigned int MsgForest0_712_13[] = MSG_TEXT(6, 211);
unsigned int MsgForest0_712_14[] = MSG_TEXT(6, 212);
unsigned int MsgForest0_712_15[] = MSG_TEXT(6, 213);
unsigned int MsgForest0_712_16[] = MSG_TEXT(6, 214);
unsigned int MsgForest0_712_17[] = MSG_TEXT(6, 215);
unsigned int MsgForest0_712_18[] = MSG_TEXT(6, 216);
unsigned int MsgForest0_712_19[] = MSG_TEXT(6, 217);
unsigned int MsgForest0_712_20[] = MSG_TEXT(6, 218);
unsigned int MsgForest0_712_21[] = MSG_TEXT(6, 219);
unsigned int MsgForest0_712_22[] = MSG_TEXT(6, 220);
unsigned int MsgForest0_712_23[] = MSG_TEXT(6, 221);
unsigned int MsgForest0_712_24[] = MSG_TEXT(6, 222);
unsigned int MsgForest0_806_01[] = MSG_TEXT(0, 362);
unsigned int MsgBuilding0_GetSpadeMashy[] = MSG_GET_ITEM(1, 95, 96, ITEM_SPADE_MASHY);
