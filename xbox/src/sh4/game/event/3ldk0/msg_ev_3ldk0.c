/* sh4/game/event/3ldk0/msg_ev_3ldk0.c: the message programs of Henry's flat: what is shown when he looks at something, takes something or is asked
   something. The events that use them are in the other files of this folder.

   A program is a list of commands, MCD_..., each followed by what it needs; they are explained in game_message.h. MSG_TEXT (one text) and MSG_GET_ITEM
   (a question, then the item) in game_event.h are the two commonest programs. MCD_FUNC_PACK says from which pack the texts are: the flat's
   (MES_PACK_3LDK, data/message_room0_...), those of the memos or those of the items. The first number after MCD_MSG_... is the text in that pack,
   -2: none.
   The number in a program's name is the event's, or the text's own: Msg_1303_05 is text 5 of the group 1303. A program with "_off" is for a player who
   wants no subtitles: the same times, but without what is spoken.
   Nobody uses Msg3ldk0_166_first, the three Msg3ldk0_plate_... (their texts are about the dirty stone and the channeling stone), Msg_1324_02 to 04 and
   Msg_1338_09. */
#include "ev_3ldk0.h"

#define SE_PIPE_TAKEN   0xc354                  /* the steel pipe in the bathroom */
#define SE_SHIRT_USED   0xc6d6                  /* event 2217: the prisoner's shirt, in the bathroom */

unsigned int Msg3ldk0_007[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SELECT, 39, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_069[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 33, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 34, 9, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 35, MCD_FUNC_GET_ITEM, ITEM_FIRST_LETTER, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};

// XBOX 0x000de230 PC 0x004db1a0
static void Msg3ldk0_006_func(void) { sfSeCallEx(SE_PIPE_TAKEN, 1.0f, 0.0f, 0, 1); }
unsigned int Msg3ldk0_006[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SELECT, 37, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetIgetSound, MCD_ANSWER_0, MCD_GO_NEXT,
    MCD_ANSWER_1, MCD_GO_END,
    MCD_MSG_SUBTITLES, 38, MCD_FUNC_GET_ITEM, ITEM_IRON_PIPE, MCD_FUNC_CALL, (unsigned int)Msg3ldk0_006_func, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_070[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 36, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 37, 10, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 38, MCD_FUNC_GET_ITEM, ITEM_SCRAP_OF_BOOK, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_012[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SELECT, 45, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_012_yes[] = MSG_TEXT(MES_PACK_3LDK, 46);
unsigned int Msg3ldk0_078[] = MSG_GET_ITEM(MES_PACK_3LDK, 124, 125, ITEM_HANDGUN);
unsigned int Msg3ldk0_077[] = MSG_TEXT(MES_PACK_3LDK, 123);
unsigned int Msg3ldk0_065[] = MSG_TEXT(MES_PACK_3LDK, 0);
unsigned int Msg3ldk0_072[] = MSG_TEXT(MES_PACK_3LDK, 122);
unsigned int Msg3ldk0_093[] = MSG_GET_ITEM(MES_PACK_3LDK, 127, 128, ITEM_CHOCOLATE_MILK);
unsigned int Msg3ldk0_088[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 39, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 40, 11, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 41, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0408, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_089[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SELECT, 126, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_108[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 42, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 43, 11, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 44, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0404, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_109[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 53, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 54, 12, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 55, MCD_FUNC_GET_ITEM, ITEM_SUPERINTENDANTS_MEMO,
    MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_099[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SELECT, 129, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_110[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SELECT, 130, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_014[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_BLUR_IN, -2, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 30, MCD_GO_NEXT,
    MCD_MSG_DEMO_TIME, 49, 60, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 30, MCD_GO_NEXT,
    MCD_MSG_DEMO_TIME, 50, 60, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 30, MCD_GO_NEXT,
    MCD_MSG_DEMO_TIME, 51, 60, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 90, MCD_GO_NEXT,
    MCD_MSG_BLUR_OUT, -2, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_014_off[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_BLUR_IN, -2, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 30, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 60, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 30, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 60, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 30, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 60, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 90, MCD_GO_NEXT,
    MCD_MSG_BLUR_OUT, -2, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_039[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SELECT, 107, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_3073[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 71, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 72, 18, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 73, MCD_FUNC_GET_ITEM, ITEM_MIKES_LOVELETTER, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_3071[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 60, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 67, 13, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 68, MCD_FUNC_GET_ITEM, ITEM_SCRAP_OF_RED_DIARY,
    MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_3072[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 60, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 69, 14, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 70, MCD_FUNC_GET_ITEM, ITEM_SCRAP_OF_RED_DIARY_2,
    MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_142[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 59, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 61, 11, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 62, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0502, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_3069[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 59, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 63, 11, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 64, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0514, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_3070[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 59, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 65, 11, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 66, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0520, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_143[] = MSG_GET_ITEM(MES_PACK_3LDK, 139, 140, ITEM_KEY_WITH_DOLL);

// XBOX 0x000de250 PC 0x004db1c0
static void Msg3ldk0_138_func(void)
{
    MessageCtrlDtCancelEnable(0);
    sfSdCallEx(SD_CASSETTE, SD_TRACK_AUTO, 1.0f, 0, SD_VOL_FIXED, SD_STOP_NEVER);
}
unsigned int Msg3ldk0_138[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SUBTITLES, 131, MCD_FUNC_CALL, (unsigned int)Msg3ldk0_138_func, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 90, MCD_GO_NEXT,
    MCD_MSG_DEMO_TIME, 132, 180, MCD_GO_NEXT,
    MCD_MSG_DEMO_TIME, 133, 150, MCD_GO_NEXT,
    MCD_MSG_DEMO_TIME, 134, 40, MCD_GO_NEXT,
    MCD_MSG_DEMO_TIME, 135, 90, MCD_GO_NEXT,
    MCD_MSG_DEMO_TIME, 136, 60, MCD_GO_NEXT,
    MCD_MSG_DEMO_TIME, 137, 90, MCD_GO_NEXT,
    MCD_MSG_DEMO_TIME, 138, 135, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 360, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_138_off[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SUBTITLES, 131, MCD_FUNC_CALL, (unsigned int)Msg3ldk0_138_func, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 90, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 180, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 150, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 40, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 90, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 60, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 90, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 135, MCD_GO_NEXT,
    MCD_MSG_WAIT_TIME, -2, 360, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_147[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 74, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 75, 11, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 76, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0713, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_147_card[] = MSG_GET_ITEM(MES_PACK_MEMO, 77, 78, ITEM_CHARM_OF_SUCCUBUS);
unsigned int Msg3ldk0_149[] = MSG_TEXT(MES_PACK_3LDK, 141);
unsigned int Msg3ldk0_150[] = MSG_TEXT(MES_PACK_3LDK, 142);
unsigned int Msg3ldk0_152[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SUBTITLES, 144, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 145, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_152_2[] = MSG_TEXT(MES_PACK_3LDK, 145);
unsigned int Msg3ldk0_166_first[] = MSG_GET_ITEM(MES_PACK_ITEM, 25, 26, ITEM_LOADS_PRAYER);
unsigned int Msg3ldk0_166[] = {                 /* XBOX: one text more than on the PC, the second */
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 79, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 80, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 81, 19, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 82, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0720, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 83, MCD_FUNC_GET_ITEM, ITEM_SMALL_KEY, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_167[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 92, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 93, 20, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 94, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0611, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_3088[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_MEMO_PICT, 95, 20, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 96, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0614,
    MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_3089[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_MEMO_PICT, 97, 20, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 98, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_SOMETIMEAGO,
    MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_169[] = MSG_TEXT(MES_PACK_3LDK, 147);
unsigned int Msg3ldk0_196[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 99, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 100, 15, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 101, MCD_FUNC_GET_ITEM, ITEM_JOSEPHS_LETTER, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_FindLiberationKey[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SELECT, 148, MCD_ANSWER_0, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END,
    MCD_MSG_SUBTITLES, 149, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_199[] = MSG_GET_ITEM(MES_PACK_3LDK, 150, 151, ITEM_KEY_OF_LIBERATION);
unsigned int Msg3ldk0_UseLiberationKey[] = MSG_TEXT(MES_PACK_3LDK, 152);
unsigned int Msg3ldk0_151[] = MSG_TEXT(MES_PACK_3LDK, 143);
unsigned int Msg_1304_02[] = MSG_TEXT(MES_PACK_3LDK, 175);
unsigned int Msg_1324_02[] = MSG_TEXT(MES_PACK_3LDK, 234);
unsigned int Msg_1324_03[] = MSG_TEXT(MES_PACK_3LDK, 235);
unsigned int Msg_1324_04[] = MSG_TEXT(MES_PACK_3LDK, 236);
unsigned int Msg_1324_05[] = MSG_TEXT(MES_PACK_3LDK, 237);
unsigned int Msg3ldk0_2211[] = {                /* XBOX: one text more than on the PC, the second */
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 135, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 136, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 137, 23, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 138, MCD_FUNC_GET_ITEM, ITEM_CHILD_LETTER, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 139, MCD_FUNC_GET_ITEM, ITEM_TOY_KEY, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_2212_WASH[] = MSG_TEXT(MES_PACK_ITEM, 267);
unsigned int Msg3ldk0_2212_GET[] = {
    MCD_FUNC_PACK, MES_PACK_ITEM, MCD_MSG_SUBTITLES, 270, MCD_FUNC_GET_ITEM, ITEM_1SS_COIN,
    MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_2216[] = MSG_TEXT(MES_PACK_3LDK, 212);

// XBOX 0x000de280 PC 0x004db1f0
static void Msg3ldk0_2217_func(void)
{
    if (MessageCtrlDtDispTimer() == 0) sfSeCallEx(SE_SHIRT_USED, 1.0f, 0.0f, 0, 1);
}
unsigned int Msg3ldk0_2217[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 132, MCD_FUNC_CALL_DISP, (unsigned int)Msg3ldk0_2217_func, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 133, 6, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 134, MCD_FUNC_GET_ITEM, ITEM_BLOODY_SHIRT, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_2310[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 147, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 148, 11, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 149, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0717, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_2219[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 150, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 151, 11, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 152, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0718, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_2320[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 165, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 166, 11, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 167, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0723, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_1335[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 212, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 213, 11, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 214, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0728, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_1336[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 215, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 216, 11, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 217, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0729, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_1333[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 206, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 207, 11, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 208, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0807, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg3ldk0_1334[] = MSG_TEXT(MES_PACK_3LDK, 396);
unsigned int Msg3ldk0_PlateOfDesire[] = MSG_TEXT(MES_PACK_ITEM, 349);
unsigned int Msg3ldk0_PlateOfOrigin[] = MSG_TEXT(MES_PACK_ITEM, 354);
unsigned int Msg3ldk0_PlateOfObservation[] = MSG_TEXT(MES_PACK_ITEM, 359);
unsigned int Msg3ldk0_PlateOfChaos[] = MSG_TEXT(MES_PACK_ITEM, 364);
unsigned int Msg3ldk0_plate_361[] = MSG_TEXT(MES_PACK_ITEM, 369);
unsigned int Msg3ldk0_plate_364[] = {
    MCD_FUNC_PACK, MES_PACK_ITEM, MCD_MSG_SUBTITLES, 372, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int Msg3ldk0_plate_365[] = MSG_TEXT(MES_PACK_ITEM, 373);
unsigned int Msg3ldk0_CloseHole[] = MSG_TEXT(MES_PACK_3LDK, 262);
unsigned int Msg_1330_02[] = MSG_TEXT(MES_PACK_3LDK, 250);
unsigned int Msg_1330_03[] = MSG_TEXT(MES_PACK_3LDK, 251);
unsigned int Msg_1330_09[] = MSG_TEXT(MES_PACK_3LDK, 257);
unsigned int Msg_1330_11[] = MSG_TEXT(MES_PACK_3LDK, 259);
unsigned int Msg_1330_10[] = MSG_TEXT(MES_PACK_3LDK, 258);
unsigned int Msg_1330_19[] = MSG_TEXT(MES_PACK_3LDK, 267);
unsigned int Msg_1330_12[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SELECT, 260, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg_1330_16[] = MSG_TEXT(MES_PACK_3LDK, 264);
unsigned int Msg3ldk0_1331[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 190, MCD_GO_NEXT,
    MCD_MSG_MEMO_PICT, 191, 11, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 192, MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0725, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int Msg_first5_1[] = MSG_TEXT(MES_PACK_3LDK, 347);
unsigned int Msg_first5_2[] = MSG_TEXT(MES_PACK_3LDK, 348);
unsigned int Msg_first5_3[] = MSG_TEXT(MES_PACK_3LDK, 349);
unsigned int Msg_first5_4[] = MSG_TEXT(MES_PACK_3LDK, 350);
unsigned int Msg_first5_5[] = MSG_TEXT(MES_PACK_3LDK, 351);
unsigned int Msg_1320_01[] = MSG_TEXT(MES_PACK_3LDK, 213);
unsigned int Msg_1302_01[] = MSG_TEXT(MES_PACK_3LDK, 157);
unsigned int Msg_1330_85[] = MSG_TEXT(MES_PACK_3LDK, 332);
unsigned int Msg_1330_86[] = MSG_TEXT(MES_PACK_3LDK, 333);
unsigned int Msg_1330_87[] = MSG_TEXT(MES_PACK_3LDK, 334);
unsigned int Msg_1330_88[] = MSG_TEXT(MES_PACK_3LDK, 335);
unsigned int Msg_1320_02[] = MSG_TEXT(MES_PACK_3LDK, 214);
unsigned int Msg_1302_02[] = MSG_TEXT(MES_PACK_3LDK, 158);
unsigned int Msg_1330_81[] = MSG_TEXT(MES_PACK_3LDK, 328);
unsigned int Msg_1330_82[] = MSG_TEXT(MES_PACK_3LDK, 329);
unsigned int Msg_1330_83[] = MSG_TEXT(MES_PACK_3LDK, 330);
unsigned int Msg_1330_84[] = MSG_TEXT(MES_PACK_3LDK, 331);
unsigned int Msg_1320_03[] = MSG_TEXT(MES_PACK_3LDK, 215);
unsigned int Msg_1302_03[] = MSG_TEXT(MES_PACK_3LDK, 159);
unsigned int Msg_1330_89[] = MSG_TEXT(MES_PACK_3LDK, 336);
unsigned int Msg_1330_90[] = MSG_TEXT(MES_PACK_3LDK, 337);
unsigned int Msg_1330_91[] = MSG_TEXT(MES_PACK_3LDK, 338);
unsigned int Msg_1330_92[] = MSG_TEXT(MES_PACK_3LDK, 339);
unsigned int Msg_1320_04[] = MSG_TEXT(MES_PACK_3LDK, 216);
unsigned int Msg_1302_04[] = MSG_TEXT(MES_PACK_3LDK, 160);
unsigned int Msg_1330_93[] = MSG_TEXT(MES_PACK_3LDK, 340);
unsigned int Msg_1330_94[] = MSG_TEXT(MES_PACK_3LDK, 341);
unsigned int Msg_1330_95[] = MSG_TEXT(MES_PACK_3LDK, 342);
unsigned int Msg_1330_96[] = MSG_TEXT(MES_PACK_3LDK, 343);
unsigned int Msg_1323_01[] = MSG_TEXT(MES_PACK_3LDK, 231);
unsigned int Msg_1305_01[] = MSG_TEXT(MES_PACK_3LDK, 180);
unsigned int Msg_1330_97[] = MSG_TEXT(MES_PACK_3LDK, 344);
unsigned int Msg_1330_98[] = MSG_TEXT(MES_PACK_3LDK, 345);
unsigned int Msg_1330_99[] = MSG_TEXT(MES_PACK_3LDK, 346);
unsigned int Msg_1332_01[] = MSG_TEXT(MES_PACK_3LDK, 352);
unsigned int Msg_1332_02[] = MSG_TEXT(MES_PACK_3LDK, 353);
unsigned int Msg_1323_02[] = MSG_TEXT(MES_PACK_3LDK, 232);
unsigned int Msg_1305_02[] = MSG_TEXT(MES_PACK_3LDK, 181);
unsigned int Msg_1332_03[] = MSG_TEXT(MES_PACK_3LDK, 354);
unsigned int Msg_1332_04[] = MSG_TEXT(MES_PACK_3LDK, 355);
unsigned int Msg_1332_05[] = MSG_TEXT(MES_PACK_3LDK, 356);
unsigned int Msg_1332_06[] = MSG_TEXT(MES_PACK_3LDK, 357);

// XBOX 0x000de2a0 PC 0x004db210
static void msg_callse_window(void)
{
    if (MessageCtrlDtDispTimer() == 0) sfSeCallEx(SE_WINDOW_TEXT, 1.0f, 0.0f, 0, 1);
}
unsigned int Msg_1321_06[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SUBTITLES, 222, MCD_FUNC_CALL_DISP, (unsigned int)msg_callse_window, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg_1303_06[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SUBTITLES, 166, MCD_FUNC_CALL_DISP, (unsigned int)msg_callse_window, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg_1321_01[] = MSG_TEXT(MES_PACK_3LDK, 217);
unsigned int Msg_1303_01[] = MSG_TEXT(MES_PACK_3LDK, 161);
unsigned int Msg_1330_43[] = MSG_TEXT(MES_PACK_3LDK, 290);
unsigned int Msg_1330_44[] = MSG_TEXT(MES_PACK_3LDK, 291);
unsigned int Msg_1330_45[] = MSG_TEXT(MES_PACK_3LDK, 292);
unsigned int Msg_1330_46[] = MSG_TEXT(MES_PACK_3LDK, 293);
unsigned int Msg_1330_47[] = MSG_TEXT(MES_PACK_3LDK, 294);
unsigned int Msg_1321_12[] = MSG_TEXT(MES_PACK_3LDK, 228);
unsigned int Msg_1303_03[] = MSG_TEXT(MES_PACK_3LDK, 163);
unsigned int Msg_1330_34[] = MSG_TEXT(MES_PACK_3LDK, 282);
unsigned int Msg_1330_35[] = MSG_TEXT(MES_PACK_3LDK, 283);
unsigned int Msg_1330_36[] = MSG_TEXT(MES_PACK_3LDK, 284);
unsigned int Msg_1330_37[] = MSG_TEXT(MES_PACK_3LDK, 285);
unsigned int Msg_1321_07[] = MSG_TEXT(MES_PACK_3LDK, 223);
unsigned int Msg_1303_07[] = MSG_TEXT(MES_PACK_3LDK, 167);
unsigned int Msg_1330_26[] = MSG_TEXT(MES_PACK_3LDK, 274);
unsigned int Msg_1330_69[] = MSG_TEXT(MES_PACK_3LDK, 316);
unsigned int Msg_1330_70[] = MSG_TEXT(MES_PACK_3LDK, 317);
unsigned int Msg_1330_71[] = MSG_TEXT(MES_PACK_3LDK, 318);
unsigned int Msg_1330_72[] = MSG_TEXT(MES_PACK_3LDK, 319);
unsigned int Msg_1321_08[] = MSG_TEXT(MES_PACK_3LDK, 224);
unsigned int Msg_1303_08[] = MSG_TEXT(MES_PACK_3LDK, 168);
unsigned int Msg_1330_60[] = MSG_TEXT(MES_PACK_3LDK, 307);
unsigned int Msg_1330_61[] = MSG_TEXT(MES_PACK_3LDK, 308);
unsigned int Msg_1330_62[] = MSG_TEXT(MES_PACK_3LDK, 309);
unsigned int Msg_1330_63[] = MSG_TEXT(MES_PACK_3LDK, 310);
unsigned int Msg_1330_64[] = MSG_TEXT(MES_PACK_3LDK, 311);
unsigned int Msg_1321_09[] = MSG_TEXT(MES_PACK_3LDK, 225);
unsigned int Msg_1303_09[] = MSG_TEXT(MES_PACK_3LDK, 169);
unsigned int Msg_1330_48[] = MSG_TEXT(MES_PACK_3LDK, 295);
unsigned int Msg_1330_49[] = MSG_TEXT(MES_PACK_3LDK, 296);
unsigned int Msg_1330_50[] = MSG_TEXT(MES_PACK_3LDK, 297);
unsigned int Msg_1330_51[] = MSG_TEXT(MES_PACK_3LDK, 298);
unsigned int Msg_1321_10[] = MSG_TEXT(MES_PACK_3LDK, 226);
unsigned int Msg_1303_10[] = MSG_TEXT(MES_PACK_3LDK, 170);
unsigned int Msg_1330_52[] = MSG_TEXT(MES_PACK_3LDK, 299);
unsigned int Msg_1330_53[] = MSG_TEXT(MES_PACK_3LDK, 300);
unsigned int Msg_1330_54[] = MSG_TEXT(MES_PACK_3LDK, 301);
unsigned int Msg_1330_55[] = MSG_TEXT(MES_PACK_3LDK, 302);
unsigned int Msg_1321_11[] = MSG_TEXT(MES_PACK_3LDK, 227);
unsigned int Msg_1303_11[] = MSG_TEXT(MES_PACK_3LDK, 171);
unsigned int Msg_1330_38[] = MSG_TEXT(MES_PACK_3LDK, 286);
unsigned int Msg_1330_39[] = MSG_TEXT(MES_PACK_3LDK, 287);
unsigned int Msg_1330_40[] = MSG_TEXT(MES_PACK_3LDK, 288);
unsigned int Msg_1330_41[] = MSG_TEXT(MES_PACK_3LDK, 289);
unsigned int Msg_1321_03[] = MSG_TEXT(MES_PACK_3LDK, 219);
unsigned int Msg_1303_12[] = MSG_TEXT(MES_PACK_3LDK, 172);
unsigned int Msg_1330_56[] = MSG_TEXT(MES_PACK_3LDK, 303);
unsigned int Msg_1330_57[] = MSG_TEXT(MES_PACK_3LDK, 304);
unsigned int Msg_1330_58[] = MSG_TEXT(MES_PACK_3LDK, 305);
unsigned int Msg_1330_59[] = MSG_TEXT(MES_PACK_3LDK, 306);
unsigned int Msg_1330_20[] = MSG_TEXT(MES_PACK_3LDK, 268);
unsigned int Msg_1321_13[] = MSG_TEXT(MES_PACK_3LDK, 229);
unsigned int Msg_1303_13[] = MSG_TEXT(MES_PACK_3LDK, 173);
unsigned int Msg_1330_73[] = MSG_TEXT(MES_PACK_3LDK, 320);
unsigned int Msg_1330_74[] = MSG_TEXT(MES_PACK_3LDK, 321);
unsigned int Msg_1330_75[] = MSG_TEXT(MES_PACK_3LDK, 322);
unsigned int Msg_1330_76[] = MSG_TEXT(MES_PACK_3LDK, 323);
unsigned int Msg_1324_01[] = MSG_TEXT(MES_PACK_3LDK, 233);
unsigned int Msg_1322_01[] = MSG_TEXT(MES_PACK_3LDK, 230);
unsigned int Msg_1304_01[] = MSG_TEXT(MES_PACK_3LDK, 174);
unsigned int Msg_1304_03[] = MSG_TEXT(MES_PACK_3LDK, 176);
unsigned int Msg_1304_04[] = MSG_TEXT(MES_PACK_3LDK, 177);
unsigned int Msg_1304_05[] = MSG_TEXT(MES_PACK_3LDK, 178);
unsigned int Msg_1304_06[] = MSG_TEXT(MES_PACK_3LDK, 179);
unsigned int Msg_1303_05[] = MSG_TEXT(MES_PACK_3LDK, 165);
unsigned int Msg_1330_18[] = MSG_TEXT(MES_PACK_3LDK, 266);
unsigned int Msg_1330_77[] = MSG_TEXT(MES_PACK_3LDK, 324);
unsigned int Msg_1330_78[] = MSG_TEXT(MES_PACK_3LDK, 325);
unsigned int Msg_1330_79[] = MSG_TEXT(MES_PACK_3LDK, 326);
unsigned int Msg_1330_80[] = MSG_TEXT(MES_PACK_3LDK, 327);
unsigned int Msg_1321_04[] = MSG_TEXT(MES_PACK_3LDK, 220);
unsigned int Msg_1303_04[] = MSG_TEXT(MES_PACK_3LDK, 164);

/* the first look at the television that has come on by itself; afterwards Msg_1330_13 is shown */
// XBOX 0x000de2c0 PC 0x004db230
static void Msg_1312_01_func(void) { EVENT_FLAG_ON(EVENT_TV_LOOKED_AT); }
unsigned int Msg_1312_01[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SUBTITLES, 205, MCD_FUNC_CALL, (unsigned int)Msg_1312_01_func, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg_1330_13[] = MSG_TEXT(MES_PACK_3LDK, 261);
unsigned int Msg_1330_65[] = MSG_TEXT(MES_PACK_3LDK, 312);
unsigned int Msg_1330_66[] = MSG_TEXT(MES_PACK_3LDK, 313);
unsigned int Msg_1330_67[] = MSG_TEXT(MES_PACK_3LDK, 314);
unsigned int Msg_1330_68[] = MSG_TEXT(MES_PACK_3LDK, 315);
unsigned int Msg_1325_03[] = MSG_TEXT(MES_PACK_3LDK, 240);
unsigned int Msg_1325_02[] = MSG_TEXT(MES_PACK_3LDK, 239);
unsigned int Msg_1306_01[] = MSG_TEXT(MES_PACK_3LDK, 182);
unsigned int Msg_1307_03[] = MSG_TEXT(MES_PACK_3LDK, 189);
unsigned int Msg_1332_07[] = MSG_TEXT(MES_PACK_3LDK, 358);
unsigned int Msg_1332_08[] = MSG_TEXT(MES_PACK_3LDK, 359);
unsigned int Msg_1332_09[] = MSG_TEXT(MES_PACK_3LDK, 360);
unsigned int Msg_1332_10[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SELECT, 361, MCD_ANSWER_0, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END,
    MCD_MSG_SUBTITLES, 362, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg_1332_12[] = MSG_TEXT(MES_PACK_3LDK, 363);
unsigned int Msg_1306_02[] = MSG_TEXT(MES_PACK_3LDK, 183);
unsigned int Msg_1307_06[] = MSG_TEXT(MES_PACK_3LDK, 192);
unsigned int Msg_1312_02[] = MSG_TEXT(MES_PACK_3LDK, 206);
unsigned int Msg_1312_04[] = MSG_TEXT(MES_PACK_3LDK, 208);
unsigned int Msg_1306_03[] = MSG_TEXT(MES_PACK_3LDK, 184);
unsigned int Msg_1307_04[] = MSG_TEXT(MES_PACK_3LDK, 190);
unsigned int Msg_1312_03[] = MSG_TEXT(MES_PACK_3LDK, 207);
unsigned int Msg_1306_04[] = MSG_TEXT(MES_PACK_3LDK, 185);
unsigned int Msg_1307_01[] = MSG_TEXT(MES_PACK_3LDK, 187);
unsigned int Msg_1308_01[] = MSG_TEXT(MES_PACK_3LDK, 193);
unsigned int Msg_1332_17[] = MSG_TEXT(MES_PACK_3LDK, 368);
unsigned int Msg_1332_18[] = MSG_TEXT(MES_PACK_3LDK, 369);
unsigned int Msg_1332_19[] = MSG_TEXT(MES_PACK_3LDK, 370);
unsigned int Msg_1332_20[] = MSG_TEXT(MES_PACK_3LDK, 371);
unsigned int Msg_1306_05[] = MSG_TEXT(MES_PACK_3LDK, 186);
unsigned int Msg_1307_05[] = MSG_TEXT(MES_PACK_3LDK, 191);
unsigned int Msg_1307_02[] = MSG_TEXT(MES_PACK_3LDK, 188);
unsigned int Msg_1308_02[] = MSG_TEXT(MES_PACK_3LDK, 194);
unsigned int Msg_1332_13[] = MSG_TEXT(MES_PACK_3LDK, 364);
unsigned int Msg_1332_14[] = MSG_TEXT(MES_PACK_3LDK, 365);
unsigned int Msg_1332_15[] = MSG_TEXT(MES_PACK_3LDK, 366);
unsigned int Msg_1332_16[] = MSG_TEXT(MES_PACK_3LDK, 367);
unsigned int Msg_1309_01[] = MSG_TEXT(MES_PACK_3LDK, 195);

/* the first look at the dryer after it has sprayed blood; afterwards Msg_1314_02 is shown */
// XBOX 0x000de2d0 PC 0x004db240
static void Msg_1314_First_func(void) { EVENT_FLAG_ON(EVENT_DRYER_LOOKED_AT); }
unsigned int Msg_1314_First[] = {               /* XBOX: two texts; the PC has the first only */
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SUBTITLES, 210, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 211, MCD_FUNC_CALL, (unsigned int)Msg_1314_First_func, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg_1314_02[] = MSG_TEXT(MES_PACK_3LDK, 211);
unsigned int Msg_1309_02[] = MSG_TEXT(MES_PACK_3LDK, 196);
unsigned int Msg_1309_03[] = MSG_TEXT(MES_PACK_3LDK, 197);
unsigned int Msg_1309_06[] = MSG_TEXT(MES_PACK_3LDK, 200);
unsigned int Msg_1303_02[] = MSG_TEXT(MES_PACK_3LDK, 162);
unsigned int Msg_1309_04[] = MSG_TEXT(MES_PACK_3LDK, 198);
unsigned int Msg_1309_05[] = MSG_TEXT(MES_PACK_3LDK, 199);
unsigned int Msg3ldk0_1330_01[] = MSG_TEXT(MES_PACK_3LDK, 249);
unsigned int Msg3ldk0_PlateOfOrigin_Exp[] = MSG_TEXT(MES_PACK_3LDK, 254);
unsigned int Msg3ldk0_PlateOfOrigin_AfterSet[] = MSG_TEXT(MES_PACK_3LDK, 270);
unsigned int Msg3ldk0_PlateOfChaos_Exp[] = MSG_TEXT(MES_PACK_3LDK, 256);
unsigned int Msg3ldk0_PlateOfChaos_AfterSet[] = MSG_TEXT(MES_PACK_3LDK, 271);
unsigned int Msg3ldk0_PlateOfDesire_Exp[] = MSG_TEXT(MES_PACK_3LDK, 253);
unsigned int Msg3ldk0_PlateOfDesire_AfterSet[] = MSG_TEXT(MES_PACK_3LDK, 272);
unsigned int Msg3ldk0_PlateOfObservation_Exp[] = MSG_TEXT(MES_PACK_3LDK, 255);
unsigned int Msg3ldk0_PlateOfObservation_AfterSet[] = MSG_TEXT(MES_PACK_3LDK, 273);
unsigned int Msg_1330_27[] = {
    MCD_FUNC_PACK, MES_PACK_3LDK, MCD_MSG_SELECT, 275, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int Msg_1338_01[] = MSG_TEXT(MES_PACK_3LDK, 397);
unsigned int Msg_1338_02[] = MSG_TEXT(MES_PACK_3LDK, 398);
unsigned int Msg_1338_03[] = MSG_TEXT(MES_PACK_3LDK, 399);
unsigned int Msg_1338_04[] = MSG_TEXT(MES_PACK_3LDK, 400);
unsigned int Msg_1338_05[] = MSG_TEXT(MES_PACK_3LDK, 401);
unsigned int Msg_1338_06[] = MSG_TEXT(MES_PACK_3LDK, 402);
unsigned int Msg_1338_07[] = MSG_TEXT(MES_PACK_3LDK, 403);
unsigned int Msg_1338_08[] = MSG_TEXT(MES_PACK_3LDK, 404);
unsigned int Msg_1338_09[] = MSG_TEXT(MES_PACK_3LDK, 405);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
