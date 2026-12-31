/* sh4/game/message: the texts of the game. A text is named by its pack and its number (message_load.c). MessageSubtitlesPut and the others like it
   show one until the player has read it (message_handle.c). An event gives a list of commands instead, a message program, which shows texts, asks
   questions, hands out items and calls functions (message_ctrl_dt.c); how events are tied to such lists: game_event.h. How a text is drawn, and the
   codes in it: sf_message.h.
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the Xbox's
   (tools/xbox/offsets.py checks them). */
#ifndef GAME_MESSAGE_H
#define GAME_MESSAGE_H
#include "gamemain.h"
#include "sf_message.h"
#include "sf_2d.h"
#include "sf_filter.h"

/* ---------------------------------------------------------------- message_load.c: finding a text */

/* the packs (message_dataid): the first three are for the whole game; the others belong to one stage each (stage_message). The tunnel and the spiral
   stairs have none: their number is 3, which is empty */
#define MES_PACK_COMMON 0                       /* menus and questions */
#define MES_PACK_ITEM   1
#define MES_PACK_MEMO   2
#define MES_PACK_3LDK   4                       /* room 302 */
#define MES_PACK_SUBWAY 5
#define MES_PACK_FOREST 6
#define MES_PACK_WATER  7
#define MES_PACK_BUILDING 8
#define MES_PACK_HOME   9                       /* the apartments */
#define MES_PACK_HOSPITAL 10
#define MES_PACK_PAST_HOME 11                   /* the same files as 9 */
#define MES_PACK_LAST   12

/* texts of MES_PACK_COMMON that several files use */
#define MES_BRIGHTNESS  0x28
#define MES_EXIT        0x30
#define MES_PRESS       0x33                    /* stands behind a line without choices */
#define MES_DIGIT_0     0x3e                    /* "0", and up to "10" behind it */
#define MES_CHANGE_OK   0x49                    /* "Do you want to change the options?" */
#define MES_SET_DEFAULT 0x4a                    /* "Default" */
#define MES_KEY_STAR    0x4e                    /* the two keys of a telephone beside the 0 */
#define MES_KEY_SHARP   0x4f

void MessageFontLoadAll(void);
void MessageLoad(int ID);
void MessageReload(void);
unsigned short *MessageAddress(int packid, int num);    /* packid below 0: num is the address itself */
unsigned short *MessageYesNo(int yn);           /* the word "yes" (0) or "no" (1) */
int MessageDataFileGetId(void);
void MessageDataFileLoad(void);

/* ---------------------------------------------------------------- message_backlog.c: keeps the texts shown last, but nothing shows them again */

typedef struct { unsigned short bytes, lines; } MessageInfoTag;
typedef struct {
    unsigned short *current;                    /* 00 */
    unsigned short *last;                       /* 04 */
    unsigned short *end;                        /* 08 */
    unsigned short *view[16];                   /* 0c never read, nor is the next */
    int view_pos[16];                           /* 4c */
    int all_line;                               /* 8c */
    int view_line;                              /* 90 */
    int view_num;                               /* 94 never read */
} MessageBacklogWork;                           /* 0x98 bytes */
void MessageBacklogClear(void);
void MessageBacklogPush(unsigned short *mes);

/* ---------------------------------------------------------------- message_handle.c: the message on the screen. There is one at a time */

typedef enum {                                  /* what becomes of it: END after the last page, SELECT_END when an answer is chosen */
    MES_STATUS_NOTHING, MES_STATUS_WAIT, MES_STATUS_END, MES_STATUS_SELECT, MES_STATUS_SELECT_END, MES_STATUS_EXPLANATION,
    MES_STATUS_MEMO, MES_STATUS_DEMO, MES_STATUS_PLAYABLE
} MessageStatus;
typedef enum {                                  /* how the answers stand on the screen */
    SELECT_TYPE_NOTHING, SELECT_TYPE_LENGTHWISE_2, SELECT_TYPE_LENGTHWISE_3, SELECT_TYPE_LENGTHWISE_4, SELECT_TYPE_CROSSWISE_2,
    SELECT_TYPE_CROSSWISE_3, SELECT_TYPE_CROSSWISE_4, SELECT_TYPE_TRIANGLE_V, SELECT_TYPE_TRIANGLE_A, SELECT_TYPE_RECTANGLE
} MessageSelectType;
typedef struct {
    MessageStatus status;                       /* 00 */
    sfMessageType type;                         /* 04 */
    float count;                                /* 08 seconds until the page turns by itself */
    float count2;                               /* 0c seconds, for the arrow that blinks and the bar that pulses */
    unsigned int flag;                          /* 10 1: put in this frame, already printed; 2: suspended (never set: MessageUiSuspend is empty) */
    int max;                                    /* 14 never used */
    unsigned short *mes_adr;                    /* 18 the page that is shown */
    unsigned short *next_adr;                   /* 1c the next page; 0: there is none */
    int width;                                  /* 20 */
    int height;                                 /* 24 */
    int exp_pos_x;                              /* 28 of the explanation of an item: its middle, from the middle of the screen */
    int exp_pos_y;                              /* 2c */
    int select;                                 /* 30 the chosen answer */
    MessageSelectType select_type;              /* 34 */
    int select_max;                             /* 38 how many answers there are */
    sfMessageRect select_rect[4];               /* 3c the answers' places */
    sfMessageRect target_rect;                  /* 5c the bar on the chosen one ... */
    sfMessageRect past_rect[5];                 /* 64 ... and where it was before, for its trail */
    unsigned int alpha;                         /* 8c 0x80: full */
    unsigned int demo_alpha;                    /* 90 the same for demo and playable subtitles */
    int decision_sound[4];                      /* 94 the sound that each answer makes; 0: none */
    int cancel_no;                              /* a4 the answer that the cancel key gives; -1: none */
    int page_no;                                /* a8 the first is 1; -1: over */
} MessageHandleWork;                            /* 0xac bytes */

void MessageInit(void);
MessageStatus MessageStatusCheck(void);
void MessageClear(void);
void MessageSubtitlesPut(int packid, int id);                   /* a text or a question that waits for the player */
int MessageSubtitlesNext(void);
void MessageDemoSubtitlesPut(int packid, int id);               /* these two stay until MessageClear */
void MessagePlayableSubtitlesPut(int packid, int id);
void MessageExplanationSetPos(int pos_x, int pos_y);
void MessageExplanationPut(int packid, int id);
int MessageExplanationNext(void);
void MessageMemoPut(int packid, int id);
int MessageMemoNext(void);
void MessagePut(int packid, int id, int pos_x, int pos_y);      /* this and the next: for this frame only, for menus */
void MessagePutAlign(int packid, int id, int pos_x, int pos_y, sfMessageAlignRow align1, sfMessageAlignColumn align2);
void MessageSetAlpha(unsigned int alpha);
void MessageSetDemoAlpha(unsigned int alpha);
void MessageChangeDecisionSound(int select_no, int se_no);
void MessageChangeButtonIcon(void);
int MessageGetWidth(void);
int MessageGetHeight(void);
int MessageNowPage(void);
void MessageUiSuspend(void);                    /* empty, so MessageUiResume has nothing to do */
void MessageUiResume(void);
void MessageHandle(void);
/* the answers to a question with yes and no, here and from MessageCtrlDtSelectedAtLast; other answers are counted from 0 as they stand */
#define MES_ANSWER_YES 0
#define MES_ANSWER_NO  1
int MessageNowSelect(void);

/* ---------------------------------------------------------------- message_ctrl_dt.c: message programs. An event gives a list of commands, each
   with its arguments: messages one after the other, answers with their own ways on, functions to call, items to give. Most lists are in the
   files msg_ev_*.c */

typedef union {
    int si; unsigned int ui; void *pt; short ss[2]; unsigned short us[2]; char sc[4]; unsigned char uc[4]; float f; float fv[1]; int iv[1];
} McdData;
enum {                                          /* the third byte is the category */
    MCD_CATEGORY = 0xffffff00,
    MCD_END = 0xffff0000,
    MCD_LIST_END,                               /* the last command of the list */
    MCD_MSG = 0xffff0100,
    MCD_MSG_SUBTITLES,                          /* number */
    MCD_MSG_SELECT,                             /* number: a question, its answers follow as MCD_ANSWER... */
    MCD_MSG_MEMO,                               /* number: the background blurs, no picture */
    MCD_MSG_MEMO_PICT,                          /* number, picture (mcdpict_dt) */
    MCD_MSG_DEMO_TIME,                          /* number, time in 1/30 seconds */
    MCD_MSG_WAIT_TIME,                          /* -, time: no text */
    MCD_MSG_BLUR_IN,                            /* -: no text */
    MCD_MSG_BLUR_OUT,                           /* -: the same */
    MCD_MSG_SUBTITLES_PICT,                     /* number, picture */
    MCD_ANSWER = 0xffff0200,
    MCD_ANSWER_0, MCD_ANSWER_1, MCD_ANSWER_2, MCD_ANSWER_3,
    MCD_GO = 0xffff0300,
    MCD_GO_END,
    MCD_GO_NEXT,
    MCD_GO_MSG,                                 /* number of the message to go to; no list of the game has it */
    MCD_FUNC = 0xffff0400,
    MCD_FUNC_PACK,                              /* the pack the numbers belong to */
    MCD_FUNC_CALL,                              /* function: called when the message is over */
    MCD_FUNC_GET_ITEM,                          /* item */
    MCD_FUNC_CALL_DISP                          /* function: called each frame while the message is shown */
};
typedef struct { int id; unsigned int file, emt; int useclut; } _McdPict;
typedef struct {
    int pre_proc;                               /* 00 MCD_PROC_... */
    McdData *data_top;                          /* 04 the list */
    int last_yesno;                             /* 08 the answer to the last question; 0: the first one, or a text came after it */
    int wait_timer;                             /* 0c */
    int cancel_enable;                          /* 10 1: the cancel key ends the list */
    void (*cancel_func)(void);                  /* 14 */
    unsigned int disp_timer;                    /* 18 frames for which the message has been shown */
    int first_disp_msg;                         /* 1c 1: the game has been stopped, and the list runs */
    int msg_put_issue;                          /* 20 1: the text is still to be put */
    int msg_quit_issue;                         /* 24 1: the end of the list is reached */
    int msg_quit;                               /* 28 1: over */
    int now_pack;                               /* 2c "now": where the list is; "disp": what is shown */
    McdData *now_msg_pt;                        /* 30 */
    int now_msg_cmd;                            /* 34 */
    int now_msg;                                /* 38 */
    int disp_pack;                              /* 3c */
    McdData *disp_msg_pt;                       /* 40 */
    int disp_msg_cmd;                           /* 44 */
    int disp_msg;                               /* 48 */
    int disp_msg_chkstat;                       /* 4c the MES_STATUS_... that tells that it is over */
    short blurexec;                             /* 50 set, never read */
    short blurtime;                             /* 52 frames */
    short pictfade;                             /* 54 frames */
    struct sgTexData *pictdata;                 /* 58 never used */
    sgTexData *picttex;                         /* 5c */
    sf2dQuad pictpoly;                          /* 60 */
    unsigned int pictcbp;                       /* d8 */
    int pictload;                               /* dc */
    int pictid;                                 /* e0 a number of mcdpict_dt */
    unsigned int pictemt;                       /* e4 */
    void *pict_load_addr;                       /* e8 never used */
} _MsgCtrlDtHandler;                            /* 0xf0 bytes */
void MessageCtrlDtInit(McdData *dt);            /* the list to run; then MessageCtrlDtMain in every frame */
void MessageCtrlDtInitLastSel(void);
void MessageCtrlDtCancelEnable(void (*func)(void));
int MessageCtrlDtMain(void);                    /* 1: over */
int MessageCtrlDtMainHoldPuaseDisable(void);    /* the same, but the player cannot pause the game afterwards */
int MessageCtrlDtSelectedAtLast(void);          /* the answer to the last question; 0: the first one, or a text came after it */
unsigned int MessageCtrlDtDispTimer(void);

/* for MCD_FUNC_CALL_DISP: which sound the answers make, or a sound at once */
void MessageCtrlDtDispFuncSetIgetSound(void);
void MessageCtrlDtDispFuncCallIgetSound(void);
void MessageCtrlDtDispFuncSetLadderSound_sel2(void);
void MessageCtrlDtDispFuncSetElevatorSound(void);
void MessageCtrlDtDispFuncSetLadderSound_sel3(void);
void MessageCtrlDtDispFuncSetTrainDoorSound(void);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
