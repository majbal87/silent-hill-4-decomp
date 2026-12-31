/* sh4/game/message/message_ctrl_dt.c: runs message programs, the lists of MCD_... commands (game_message.h) with which events show texts, ask
   questions, open memos and hand out items.

   MessageCtrlDtInit takes a list, then the event calls MessageCtrlDtMain every frame until it returns 1. The first call stops the game; from then on
   the pause calls message_pause_func every frame, and that does the work. At the end of the list it lets the game go on.

   "now" is the message the list has come to, "disp" the one that is shown. message_set_disp_msg makes the one the other and chooses what must happen
   to the screen first (pre_proc). So each message goes through this: pre_proc, put the text, wait for its end, run its functions, go on.

   Two things to know before writing a list. It must have an MCD_FUNC_PACK: that is not tested. And MCD_GO_END ends it at once: a blur or a picture
   only fades away if another message follows, if need be an MCD_MSG_WAIT_TIME of 0. */
#include "game_message.h"
#include "game_event.h"
#include "sys_sound.h"

enum {                                          /* pre_proc: what happens before the message shows; _BLUR and _PICT: what stays behind it */
    MCD_PROC_NONE, MCD_PROC_BLUR_IN, MCD_PROC_BLUR_OUT, MCD_PROC_BLUR, MCD_PROC_FADE_WAIT, MCD_PROC_PICT_LOAD, MCD_PROC_PICT_FADE_IN,
    MCD_PROC_PICT_FADE_OUT, MCD_PROC_PICT, MCD_PROC_PICT_LOAD_WAIT
};
enum { SE_ITEM_GET = 0x9c46, SE_ELEVATOR = 0xc418 };

/* run instead of a missing list, or one without a message. Text 10 of pack 0 is the same as message_undefined in sf_message.c */
McdData mcd_dummy[6] = { { MCD_FUNC_PACK }, { 0 }, { MCD_MSG_SUBTITLES }, { 10 }, { MCD_GO_END }, { MCD_LIST_END } };
/* The pictures of MCD_MSG_MEMO_PICT and MCD_MSG_SUBTITLES_PICT, as large as the screen: number, the file to load, where the picture is (for
   sf2dGetTex), and 1 if it has a color table. Picture 3 needs no loading: it is in the file of its scene, number 38 of the water prison. */
_McdPict mcdpict_dt[33] = {
    { 0, FILE_SNAP_KYOTEN, FILE_SNAP_KYOTEN, 1 },
    { 1, FILE_SNAP_HISEKI, FILE_SNAP_HISEKI, 1 },
    { 2, FILE_SNAP_PAPA, FILE_SNAP_PAPA, 1 },
    { 3, 0, ARC(FILE_MZ38, 8), 1 },
    { 4, FILE_SNAP_PICT, FILE_SNAP_PICT, 1 },
    { 5, FILE_SNAP_BOOKRED, FILE_SNAP_BOOKRED, 1 },
    { 6, FILE_SNAP_SHIRT, FILE_SNAP_SHIRT, 1 },
    { 7, FILE_SNAP_TOWN, FILE_SNAP_TOWN, 1 },
    { 8, FILE_SNAP_SPDIAL, FILE_SNAP_SPDIAL, 1 },
    { 9, FILE_SNAP_1STLET, FILE_SNAP_1STLET, 1 },
    { 10, FILE_SNAP_REDSCP, FILE_SNAP_REDSCP, 1 },
    { 11, FILE_SNAP_DIALRED, FILE_SNAP_DIALRED, 1 },
    { 12, FILE_SNAP_SPMEM, FILE_SNAP_SPMEM, 1 },
    { 13, FILE_SNAP_SPSCP, FILE_SNAP_SPSCP, 1 },
    { 14, FILE_SNAP_REDSCP2, FILE_SNAP_REDSCP2, 1 },
    { 15, FILE_SNAP_LETJOS, FILE_SNAP_LETJOS, 1 },
    { 16, FILE_SNAP_SPDIAL2, FILE_SNAP_SPDIAL2, 1 },
    { 17, FILE_SNAP_RINJIN, FILE_SNAP_RINJIN, 1 },
    { 18, FILE_SNAP_LOVLET, FILE_SNAP_LOVLET, 1 },
    { 19, FILE_SNAP_REDENV, FILE_SNAP_REDENV, 1 },
    { 20, FILE_SNAP_DIALRED2, FILE_SNAP_DIALRED2, 1 },
    { 21, FILE_SNAP_DIALRED3, FILE_SNAP_DIALRED3, 1 },
    { 22, FILE_SNAP_NURSEMEM, FILE_SNAP_NURSEMEM, 1 },
    { 23, FILE_SNAP_CHILDENV, FILE_SNAP_CHILDENV, 1 },
    { 24, FILE_SNAP_BARMEM, FILE_SNAP_BARMEM, 1 },
    { 25, FILE_SNAP_OMOIDE, FILE_SNAP_OMOIDE, 1 },
    { 26, FILE_SNAP_DOKUBOU, FILE_SNAP_DOKUBOU, 1 },
    { 27, FILE_SNAP_MZREPO, FILE_SNAP_MZREPO, 1 },
    { 28, FILE_SNAP_CORDMZ, FILE_SNAP_CORDMZ, 1 },
    { 29, FILE_SNAP_KIREHASHI, FILE_SNAP_KIREHASHI, 1 },
    { 30, FILE_SNAP_SHIROMEMO, FILE_SNAP_SHIROMEMO, 1 },
    { 31, FILE_SNAP_YAKEMEMO, FILE_SNAP_YAKEMEMO, 1 },
    { 32, FILE_SNAP_WISH, FILE_SNAP_WISH, 1 },
};
static _MsgCtrlDtHandler msg_ctrldt_handler;

// XBOX 0x0010b2c0 PC 0x00509e10
static unsigned int get_pictfile(int id)
{
    int i;

    for (i = 0; i < sizeof(mcdpict_dt) / sizeof(mcdpict_dt[0]); i++) {
        if (mcdpict_dt[i].id == id) return mcdpict_dt[i].file;
    }
    return 0;
}

static __inline unsigned int get_pictemt(int id)
{
    int i;

    for (i = 0; i < sizeof(mcdpict_dt) / sizeof(mcdpict_dt[0]); i++) {
        if (mcdpict_dt[i].id == id) return mcdpict_dt[i].emt;
    }
    return 0;
}

static __inline int get_pict_useclut(int id)
{
    int i;

    for (i = 0; i < sizeof(mcdpict_dt) / sizeof(mcdpict_dt[0]); i++) {
        if (mcdpict_dt[i].id == id) return mcdpict_dt[i].useclut;
    }
    return 0;
}

/* Steps over a command and its arguments. For an unknown command it returns 0, and the searches below do not test that. */
// XBOX 0x0010b2f0 PC 0x00509e40
static McdData *MessageCtrlDtNextCmd(McdData *dt)
{
    switch (dt->ui) {
    case MCD_LIST_END:
    case MCD_GO_END:
    case MCD_GO_NEXT:
    case MCD_ANSWER_0:
    case MCD_ANSWER_1:
    case MCD_ANSWER_2:
    case MCD_ANSWER_3:
        return dt + 1;
    case MCD_FUNC_PACK:
    case MCD_MSG_SUBTITLES:
    case MCD_MSG_SELECT:
    case MCD_MSG_MEMO:
    case MCD_GO_MSG:
    case MCD_FUNC_CALL:
    case MCD_FUNC_GET_ITEM:
    case MCD_FUNC_CALL_DISP:
    case MCD_MSG_BLUR_IN:
    case MCD_MSG_BLUR_OUT:
        return dt + 2;
    case MCD_MSG_MEMO_PICT:
    case MCD_MSG_SUBTITLES_PICT:
    case MCD_MSG_DEMO_TIME:
    case MCD_MSG_WAIT_TIME:
        return dt + 3;
    }
    return 0;
}

/* Returns the first command of a category from dt on, or 0. The next function takes two categories, the third looks for one command. */
// XBOX 0x0010b370 PC 0x00509ec0
static McdData *MessageCtrlDtSearchCmdCategoly(McdData *dt, int cate)
{
    for (;;) {
        if ((dt->si & MCD_CATEGORY) == MCD_END) return 0;
        if ((dt->si & MCD_CATEGORY) == cate) return dt;
        dt = MessageCtrlDtNextCmd(dt);
    }
}

static __inline McdData *MessageCtrlDtSearchCmdCategoly2(McdData *dt, int cate, int cate2)
{
    for (;;) {
        if ((dt->si & MCD_CATEGORY) == MCD_END) return 0;
        if ((dt->si & MCD_CATEGORY) == cate) return dt;
        if ((dt->si & MCD_CATEGORY) == cate2) return dt;
        dt = MessageCtrlDtNextCmd(dt);
    }
}

// XBOX 0x0010b3a0 PC 0x00509ef0
static McdData *MessageCtrlDtSearchCmd(McdData *dt, int cmd)
{
    McdData *pt;

    for (pt = dt; ; pt = MessageCtrlDtNextCmd(pt)) {
        if ((pt->si & MCD_CATEGORY) == MCD_END) return 0;
        if (pt->si == cmd) return pt;
    }
}

// XBOX 0x0010b3e0 PC 0x00509f30
static void MessageCtrlDtSetNowMsg(McdData *pt)
{
    _MsgCtrlDtHandler *handler = &msg_ctrldt_handler;

    handler->now_msg_pt = pt;
    handler->now_msg_cmd = handler->now_msg_pt[0].si;
    handler->now_msg = handler->now_msg_pt[1].si;
    handler->wait_timer = 0;
    if (handler->now_msg_cmd == MCD_MSG_MEMO_PICT || handler->now_msg_cmd == MCD_MSG_SUBTITLES_PICT) {
        handler->pictload = 0;
        handler->pictid = handler->now_msg_pt[2].si;
        handler->pictemt = get_pictemt(handler->pictid);
    }
}

/* Runs the functions between two commands. For when a message is over. */
// XBOX 0x0010b460 PC 0x00509fb0
static void MessageCtrlDtFunctinoGroup(McdData *st, McdData *ed)
{
    McdData *pt = st;
    _MsgCtrlDtHandler *handler = &msg_ctrldt_handler;

    for (;;) {
        pt = MessageCtrlDtSearchCmdCategoly(pt, MCD_FUNC);
        if (!pt) return;
        if (pt >= ed) return;
        switch (pt->si) {
        case MCD_FUNC_PACK:
            handler->now_pack = pt[1].si;
            pt = MessageCtrlDtNextCmd(pt);
            break;
        case MCD_FUNC_CALL:
            ((void (*)(void))pt[1].pt)();
            pt = MessageCtrlDtNextCmd(pt);
            break;
        case MCD_FUNC_GET_ITEM:
            miscItemmenuGetItem(pt[1].si);
            pt = MessageCtrlDtNextCmd(pt);
            break;
        default:
            pt = MessageCtrlDtNextCmd(pt);
            break;
        }
    }
}

/* The same for MCD_FUNC_CALL_DISP: every frame while the message is shown. */
// XBOX 0x0010b4f0 PC 0x0050a040
static void MessageCtrlDtExecDispFunction(McdData *st, McdData *ed)
{
    McdData *pt = st;

    for (;;) {
        pt = MessageCtrlDtSearchCmdCategoly(pt, MCD_FUNC);
        if (!pt) return;
        if (pt >= ed) return;
        switch (pt->si) {
        case MCD_FUNC_CALL_DISP:
            ((void (*)(void))pt[1].pt)();
            pt = MessageCtrlDtNextCmd(pt);
            break;
        default:
            pt = MessageCtrlDtNextCmd(pt);
            break;
        }
    }
}

static __inline void memo_func_blur_in_init(_MsgCtrlDtHandler *handler)
{
    handler->blurexec = 1;
    handler->blurtime = 0;
}

static __inline void memo_func_blur_out_init(_MsgCtrlDtHandler *handler)
{
    handler->blurexec = 1;
    handler->blurtime = 0;
}

/* One frame of the blur that comes or goes. It takes a second, and the picture gets a little darker with it. Both return 1 when done. */
// XBOX 0x0010b550 PC 0x0050a0a0
static int memo_func_blur_in(_MsgCtrlDtHandler *handler)
{
    int w;

    handler->blurtime++;
    if (handler->blurtime >= sfSysEnvFPS()) {
        sfFilterAutoFadeSetCurrent(16);
        sfFilterBlurBL(4, 0x80);
        return 1;
    }
    w = 16.0f * ((float)handler->blurtime / sfSysEnvFPS());
    if (w > 16) w = 16;
    sfFilterAutoFadeSetCurrent(w);
    sfFilterBlurBL(4, (float)handler->blurtime / sfSysEnvFPS() * 128.0f);
    return 0;
}

// XBOX 0x0010b600 PC 0x0050a150
static int memo_func_blur_out(_MsgCtrlDtHandler *handler)
{
    int w;

    handler->blurtime++;
    if (handler->blurtime >= sfSysEnvFPS()) {
        sfFilterAutoFadeSetCurrent(0);
        sfFilterBlurBL(4, 0);
        return 1;
    }
    w = 16 - (int)(16.0f * ((float)handler->blurtime / sfSysEnvFPS()));
    if (w < 0) w = 0;
    sfFilterAutoFadeSetCurrent(w);
    sfFilterBlurBL(4, 0x80 - (int)((float)handler->blurtime / sfSysEnvFPS() * 128.0f));
    return 0;
}

static __inline void memo_func_blur_max(void)
{
    sfFilterAutoFadeSetCurrent(16);
    sfFilterBlurBL(4, 0x80);
}

static __inline void memo_func_fade_out_start(void) { sfFilterAutoFadeSetTarget(0x80, 128.0f / sfSysEnvFPS()); }
static __inline void memo_func_fade_in_start(void) { sfFilterAutoFadeSetTarget(0, 128.0f / sfSysEnvFPS()); }
static __inline int memo_func_fade_wait(void) { return sfFilterAutoFadeCheckEnd(); }

/* Draws the picture over the whole screen. f_rate: from 0, black, to 1, full brightness. The fade to black that came before is taken away: the
   picture covers everything. */
// XBOX 0x0010b6b0 PC 0x0050a200
static void memo_func_pict_disp(_MsgCtrlDtHandler *handler, float f_rate)
{
    int bri;
    u32 col;

    sfFilterAutoFadeSetCurrent(0);
    if (f_rate > 1.0f) f_rate = 1.0f;
    if (f_rate == 1.0f) {
        sf2dQuadSetColor(&handler->pictpoly, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
    } else {
        bri = 128.0f * f_rate;
        col = 0x80000000 | bri << 16 | bri << 8 | bri;
        sf2dQuadSetColor(&handler->pictpoly, col, col, col, col);
    }
    handler->picttex = sf2dGetTex(handler->pictemt, 0);
    sf2dSetTexData(&handler->pictpoly, SF_2D_QUAD, handler->picttex, 1, 0);
    if (get_pict_useclut(handler->pictid)) {
        handler->pictcbp = sf2dGetCBP(handler->pictemt, 0);
        sf2dSetClutData(&handler->pictpoly, SF_2D_QUAD, handler->pictcbp, 0);
    }
    sf2dDraw(&handler->pictpoly, SF_2D_QUAD);
}

// XBOX 0x0010b7a0 PC 0x0050a300
static void memo_func_pict_fade_init(_MsgCtrlDtHandler *handler)
{
    handler->pictfade = 0;
    sf2dConstruct(&handler->pictpoly, SF_2D_QUAD);
    sf2dQuadSetXYWH(&handler->pictpoly, 0, 0, 512.0f, 448.0f);
    sf2dSetPrim(&handler->pictpoly, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(&handler->pictpoly, 0, 0, 512, 448);
    sf2dSetPrim(&handler->pictpoly, SF_2D_QUAD, PRIM_GOURAUD);             /* the colors of the corners blend into each other */
}

/* One frame of the picture's fade, which takes a second. Both return 1 when done. */
// XBOX 0x0010b800 PC 0x0050a360
static int memo_func_pict_fade_in(_MsgCtrlDtHandler *handler)
{
    handler->pictfade++;
    if (handler->pictfade <= sfSysEnvFPS()) {
        memo_func_pict_disp(handler, (float)handler->pictfade / sfSysEnvFPS());
        return 0;
    }
    memo_func_pict_disp(handler, 1.0f);
    return 1;
}

// XBOX 0x0010b860 PC 0x0050a3d0
static int memo_func_pict_fade_out(_MsgCtrlDtHandler *handler)
{
    handler->pictfade++;
    if (handler->pictfade <= sfSysEnvFPS()) {
        memo_func_pict_disp(handler, 1.0f - (float)handler->pictfade / sfSysEnvFPS());
        return 0;
    }
    memo_func_pict_disp(handler, 0);
    return 1;
}

/* Gets a list ready. Nothing is shown yet. */
// XBOX 0x0010c170 PC 0x0050acd0
void MessageCtrlDtInit(McdData *dt)
{
    McdData *pt;
    _MsgCtrlDtHandler *handler = &msg_ctrldt_handler;

    sgQzero(handler, sizeof(*handler));
    handler->disp_pack = -1;
    handler->disp_msg_cmd = 0;
    handler->disp_msg = -1;
    handler->pictload = 0;
    handler->pictid = -1;
    handler->pictemt = 0;
    MessageCtrlDtInitLastSel();

    if (!dt) dt = mcd_dummy;
    handler->data_top = dt;
    pt = MessageCtrlDtSearchCmd(handler->data_top, MCD_FUNC_PACK);
    handler->now_pack = pt[1].si;
    pt = MessageCtrlDtSearchCmdCategoly(handler->data_top, MCD_MSG);
    if (!pt) {
        MessageCtrlDtInit(mcd_dummy);
        return;
    }
    MessageCtrlDtSetNowMsg(pt);
    MessageClear();
}

// XBOX 0x0010b8d0 PC 0x0050a440
void MessageCtrlDtInitLastSel(void) { msg_ctrldt_handler.last_yesno = 0; }

/* From now on the player can break the list off with the cancel key. func is then called, if it is not 0. */
// XBOX 0x0010b8e0 PC 0x0050a450
void MessageCtrlDtCancelEnable(void (*func)(void))
{
    msg_ctrldt_handler.cancel_enable = 1;
    msg_ctrldt_handler.cancel_func = func;
}

static __inline void set_message(_MsgCtrlDtHandler *handler)
{
    handler->disp_pack = handler->now_pack;
    handler->disp_msg = handler->now_msg;
    handler->disp_msg_pt = handler->now_msg_pt;
    handler->disp_msg_cmd = handler->now_msg_pt->si;
    handler->msg_put_issue = 1;
    handler->disp_timer = 0;
}

/* Makes the "now" message the shown one, and chooses what must come or go on the screen before. If two of the tests are true, the later one
   counts. */
// XBOX 0x0010b900 PC 0x0050a470
static void message_set_disp_msg(_MsgCtrlDtHandler *handler)
{
    if (handler->disp_msg_cmd != MCD_MSG_MEMO && handler->now_msg_cmd == MCD_MSG_MEMO) {
        memo_func_blur_in_init(handler);
        handler->pre_proc = MCD_PROC_BLUR_IN;
    } else if (handler->disp_msg_cmd == MCD_MSG_MEMO && handler->now_msg_cmd != MCD_MSG_MEMO) {
        memo_func_blur_out_init(handler);
        handler->pre_proc = MCD_PROC_BLUR_OUT;
    }

    if (handler->disp_msg_cmd != MCD_MSG_MEMO_PICT && handler->now_msg_cmd == MCD_MSG_MEMO_PICT) {
        memo_func_fade_out_start();
        handler->pre_proc = MCD_PROC_PICT_LOAD;
    } else if (handler->disp_msg_cmd == MCD_MSG_MEMO_PICT && handler->now_msg_cmd != MCD_MSG_MEMO_PICT) {
        memo_func_pict_fade_init(handler);
        handler->pre_proc = MCD_PROC_PICT_FADE_OUT;
    }

    if (handler->disp_msg_cmd != MCD_MSG_SUBTITLES_PICT && handler->now_msg_cmd == MCD_MSG_SUBTITLES_PICT) {
        memo_func_fade_out_start();
        handler->pre_proc = MCD_PROC_PICT_LOAD;
    } else if (handler->disp_msg_cmd == MCD_MSG_SUBTITLES_PICT && handler->now_msg_cmd != MCD_MSG_SUBTITLES_PICT) {
        memo_func_pict_fade_init(handler);
        handler->pre_proc = MCD_PROC_PICT_FADE_OUT;
    }

    if (handler->now_msg_cmd == MCD_MSG_BLUR_IN) {
        memo_func_blur_in_init(handler);
        handler->pre_proc = MCD_PROC_BLUR_IN;
    }
    if (handler->now_msg_cmd == MCD_MSG_BLUR_OUT) {
        memo_func_blur_out_init(handler);
        handler->pre_proc = MCD_PROC_BLUR_OUT;
    }

    set_message(handler);
}

/* One frame of the list, while the game stands still. */
// XBOX 0x0010ba30 PC 0x0050a5a0
static void message_pause_func(void)
{
    _MsgCtrlDtHandler *handler = &msg_ctrldt_handler;
    McdData *pt;
    McdData *end_cmd;
    int next_msg_no;
    int now_msg_end;
    int wait_time;
    unsigned int time;
    McdData *st;

    /* broken off by the player */
    if (handler->cancel_enable && GamePadChkTrg(0, KEY_CANCEL) && EventPauseFuncEnd() == 1) {
        handler->msg_quit = 1;
        MessageClear();
        if (handler->cancel_func) handler->cancel_func();
        return;
    }

    /* what must happen before the message shows: until that is done, the rest waits */
    switch (handler->pre_proc) {
    case MCD_PROC_BLUR_IN:
        if (memo_func_blur_in(handler)) handler->pre_proc = MCD_PROC_BLUR;
        return;
    case MCD_PROC_BLUR:
        memo_func_blur_max();
        break;
    case MCD_PROC_BLUR_OUT:
        if (memo_func_blur_out(handler)) handler->pre_proc = MCD_PROC_NONE;
        return;
    case MCD_PROC_PICT_LOAD:                    /* the screen gets dark, and the file is read meanwhile */
        if (get_pictfile(handler->pictid)) {
            if (!handler->pictload) {
                sfFileLoadToAddr(get_pictfile(handler->pictid), gamew.snap_texture_load_buffer);
                handler->pictload = 1;
            }
            if (memo_func_fade_wait()) {
                memo_func_pict_fade_init(handler);
                handler->pre_proc = MCD_PROC_PICT_LOAD_WAIT;
            }
        } else {
            if (memo_func_fade_wait()) {
                memo_func_pict_fade_init(handler);
                handler->pre_proc = MCD_PROC_PICT_FADE_IN;
            }
        }
        return;
    case MCD_PROC_PICT_LOAD_WAIT:
        if (sfFileWait(1) == 1) handler->pre_proc = MCD_PROC_PICT_FADE_IN;
        return;
    case MCD_PROC_PICT_FADE_IN:
        if (memo_func_pict_fade_in(handler)) handler->pre_proc = MCD_PROC_PICT;
        return;
    case MCD_PROC_PICT:
        memo_func_pict_disp(handler, 1.0f);
        break;
    case MCD_PROC_PICT_FADE_OUT:
        if (memo_func_pict_fade_out(handler)) {
            sfFilterAutoFadeSetCurrent(0x80);
            memo_func_fade_in_start();
            handler->pre_proc = MCD_PROC_FADE_WAIT;
        }
        return;
    case MCD_PROC_FADE_WAIT:
        if (memo_func_fade_wait()) handler->pre_proc = MCD_PROC_NONE;
        return;
    }

    /* put the message, once. disp_msg_chkstat: the status that will tell that it is over */
    if (handler->msg_put_issue) {
        switch (handler->disp_msg_cmd) {
        case MCD_MSG_SELECT:
            handler->disp_msg_chkstat = MES_STATUS_SELECT_END;
            MessageSubtitlesPut(handler->disp_pack, handler->disp_msg);
            break;
        case MCD_MSG_SUBTITLES:
        case MCD_MSG_SUBTITLES_PICT:
            handler->disp_msg_chkstat = MES_STATUS_END;
            MessageSubtitlesPut(handler->disp_pack, handler->disp_msg);
            break;
        case MCD_MSG_MEMO:
        case MCD_MSG_MEMO_PICT:
            handler->disp_msg_chkstat = MES_STATUS_END;
            MessageMemoPut(handler->disp_pack, handler->disp_msg);
            break;
        case MCD_MSG_DEMO_TIME:
            handler->disp_msg_chkstat = MES_STATUS_DEMO;
            MessageDemoSubtitlesPut(handler->disp_pack, handler->disp_msg);
            break;
        case MCD_MSG_WAIT_TIME:
            handler->disp_msg_chkstat = MES_STATUS_NOTHING;
            break;
        case MCD_MSG_BLUR_IN:
        case MCD_MSG_BLUR_OUT:
            handler->disp_msg_chkstat = MES_STATUS_NOTHING;
            break;
        }
        handler->msg_put_issue = 0;
    }

    pt = handler->disp_msg_pt;
    end_cmd = MessageCtrlDtSearchCmdCategoly2(handler->disp_msg_pt, MCD_ANSWER, MCD_GO);
    MessageCtrlDtExecDispFunction(handler->disp_msg_pt, end_cmd);
    if (handler->disp_timer < 0xffffffff) handler->disp_timer++;

    /* is it over? */
    now_msg_end = 0;
    switch (handler->disp_msg_cmd) {
    case MCD_MSG_DEMO_TIME:
    case MCD_MSG_WAIT_TIME:
        pt = &handler->disp_msg_pt[2];
        time = pt->ui;                          /* in 1/30 seconds */
        wait_time = sfSysEnvFPS() * (time / 30.0f);
        if (time > 0 && wait_time == 0) wait_time = 1;
        if (handler->wait_timer >= wait_time) now_msg_end = 1;
        handler->wait_timer++;
        break;
    case MCD_MSG_BLUR_IN:
    case MCD_MSG_BLUR_OUT:
        now_msg_end = 1;
        break;
    default:
        if (MessageStatusCheck() == handler->disp_msg_chkstat) now_msg_end = 1;
        break;
    }

    if (now_msg_end) {
        /* run its functions; after a question those of the chosen answer */
        switch (handler->disp_msg_cmd) {
        case MCD_MSG_SELECT:
            if (MessageNowSelect() == 0) pt = MessageCtrlDtSearchCmd(handler->disp_msg_pt, MCD_ANSWER_0);
            else if (MessageNowSelect() == 1) pt = MessageCtrlDtSearchCmd(handler->disp_msg_pt, MCD_ANSWER_1);
            else if (MessageNowSelect() == 2) pt = MessageCtrlDtSearchCmd(handler->disp_msg_pt, MCD_ANSWER_2);
            else if (MessageNowSelect() == 3) pt = MessageCtrlDtSearchCmd(handler->disp_msg_pt, MCD_ANSWER_3);
            end_cmd = MessageCtrlDtSearchCmdCategoly(pt, MCD_GO);
            MessageCtrlDtFunctinoGroup(pt, end_cmd);
            handler->last_yesno = MessageNowSelect();
            break;
        case MCD_MSG_SUBTITLES:
        case MCD_MSG_MEMO:
        case MCD_MSG_MEMO_PICT:
        case MCD_MSG_DEMO_TIME:
        case MCD_MSG_WAIT_TIME:
        case MCD_MSG_BLUR_IN:
        case MCD_MSG_BLUR_OUT:
        case MCD_MSG_SUBTITLES_PICT:
            st = handler->disp_msg_pt;
            end_cmd = MessageCtrlDtSearchCmdCategoly(st, MCD_GO);
            MessageCtrlDtFunctinoGroup(st, end_cmd);
            handler->last_yesno = 0;            /* so the answer to a question is forgotten when a text after it is over */
            break;
        }

        /* and go on */
        switch (end_cmd->si) {
        case MCD_GO_END:
            handler->msg_quit_issue = 1;
            break;
        case MCD_GO_NEXT:
            pt = MessageCtrlDtSearchCmdCategoly(MessageCtrlDtNextCmd(end_cmd), MCD_MSG);
            if (!pt) {
                handler->msg_quit_issue = 1;
            } else {
                MessageCtrlDtSetNowMsg(pt);
                MessageClear();
                message_set_disp_msg(handler);
            }
            break;
        case MCD_GO_MSG:                        /* no list of the game has this */
            next_msg_no = end_cmd[1].si;
            pt = handler->data_top;
            for (;;) {
                pt = MessageCtrlDtSearchCmdCategoly(pt, MCD_MSG);
                if (!pt) {
                    handler->msg_quit_issue = 1;
                    break;
                }
                if (pt[1].si == next_msg_no) {
                    MessageCtrlDtSetNowMsg(pt);
                    break;
                }
                pt = MessageCtrlDtNextCmd(pt);
            }
            MessageClear();
            message_set_disp_msg(handler);
            break;
        }
    }

    if (handler->msg_quit_issue && EventPauseFuncEnd() == 1) {
        handler->msg_quit = 1;
        MessageClear();
    }
}

/* Called every frame by the event. Returns 1 when the list is over. If the game cannot be stopped yet, it is tried again in the next frame. */
// XBOX 0x0010bfc0 PC 0x0050ab20
int MessageCtrlDtMain(void)
{
    _MsgCtrlDtHandler *handler = &msg_ctrldt_handler;

    if (handler->msg_quit) {
        EventPauseReset();
        return 1;
    }
    if (!handler->first_disp_msg) {
        message_set_disp_msg(handler);
        if (EventPauseSet()) {
            EventPauseFuncSet(message_pause_func);
            handler->first_disp_msg = 1;
        }
    }
    return 0;
}

/* The same, but at the end the player still cannot pause the game: for an event that goes on after the list (ev_3ldk0_rl00_2212). */
// XBOX 0x0010c010 PC 0x0050ab70
int MessageCtrlDtMainHoldPuaseDisable(void)
{
    _MsgCtrlDtHandler *handler = &msg_ctrldt_handler;

    if (handler->msg_quit) return 1;
    if (!handler->first_disp_msg) {
        message_set_disp_msg(handler);
        if (EventPauseSet()) {
            EventPauseFuncSet(message_pause_func);
            handler->first_disp_msg = 1;
        }
    }
    return 0;
}

/* Returns the answer to the last question, 0 for the first one ("yes"). It is also 0 if nothing was asked, or if a text came after the question. */
// XBOX 0x0010c060 PC 0x0050abc0
int MessageCtrlDtSelectedAtLast(void) { return msg_ctrldt_handler.last_yesno; }

/* Returns for how many frames the message has been shown; 0 in its first frame. For the functions of MCD_FUNC_CALL_DISP. */
// XBOX 0x0010c070 PC 0x0050abd0
unsigned int MessageCtrlDtDispTimer(void) { return msg_ctrldt_handler.disp_timer; }

/* For MCD_FUNC_CALL_DISP; they act in the message's first frame only. ...Set...: which sound an answer makes when it is chosen (0 is the first
   answer). MessageCtrlDtDispFuncCallIgetSound plays its sound at once. */
// XBOX 0x0010c080 PC 0x0050abe0
void MessageCtrlDtDispFuncSetIgetSound(void) { if (!MessageCtrlDtDispTimer()) MessageChangeDecisionSound(0, SE_ITEM_GET); }
// XBOX 0x0010c0a0 PC 0x0050ac00
void MessageCtrlDtDispFuncCallIgetSound(void) { if (!MessageCtrlDtDispTimer()) sfSeSysCallEx(SE_ITEM_GET); }
// XBOX 0x0010c0c0 PC 0x0050ac20
void MessageCtrlDtDispFuncSetLadderSound_sel2(void) { if (!MessageCtrlDtDispTimer()) MessageChangeDecisionSound(0, SE_LADDER); }

// XBOX 0x0010c0e0 PC 0x0050ac40
void MessageCtrlDtDispFuncSetElevatorSound(void)
{
    if (!MessageCtrlDtDispTimer()) {
        MessageChangeDecisionSound(0, SE_ELEVATOR);
        MessageChangeDecisionSound(1, SE_ELEVATOR);
        MessageChangeDecisionSound(2, SE_ELEVATOR);
    }
}

// XBOX 0x0010c120 PC 0x0050ac80
void MessageCtrlDtDispFuncSetLadderSound_sel3(void)
{
    if (!MessageCtrlDtDispTimer()) {
        MessageChangeDecisionSound(0, SE_LADDER);
        MessageChangeDecisionSound(2, SE_LADDER);
    }
}

// XBOX 0x0010c150 PC 0x0050acb0
void MessageCtrlDtDispFuncSetTrainDoorSound(void) { if (!MessageCtrlDtDispTimer()) MessageChangeDecisionSound(0, SE_TRAIN_DOOR); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
