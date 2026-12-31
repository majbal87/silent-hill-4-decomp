/* sh4/game/message/message_handle.c: the message that is on the screen: subtitles, explanations, memos, and questions with their answers. There is
   only one at a time (m_handle_work).

   A ...Put function shows a message by its pack and number. From then on MessageHandle, called once a frame, prints it again, turns its pages and
   lets the player choose an answer. What becomes of it is told by MessageStatusCheck: MES_STATUS_END after the last page, MES_STATUS_SELECT_END
   when an answer is chosen (MessageNowSelect). Demo and playable subtitles never end by themselves: they stay until MessageClear.

   A message can have several pages, one text after the other in the pack. A ...Next function shows the next one. */
#include "game_message.h"
#include "game_misc_item.h"
#include "sys_sound.h"

enum { MES_FLAG_PUT = 1, MES_FLAG_SUSPEND = 2 };                /* the second is never set: MessageUiSuspend is empty */
#define MES_BOTTOM 156                          /* the lower edge of a text, counted from the middle of the screen */
#define MES_BOTTOM_DEMO 184                     /* the same in a demo */
#define ITEMMENU_HEIGHT 18                      /* the text goes that much higher when the item menu is shown */
#define YESNO_W 72                              /* the areas of "yes" and "no" */
#define YES_X 164
#define NO_X 276

/* MessageKeyCheck: what a direction button does; 0: nothing */
#define PRESS_REPEAT 1                          /* it is held and repeats: this stops at the last answer */
#define PRESS_NEW    2                          /* just pressed: this goes on from the last answer to the first */
/* where the three answers of SELECT_TYPE_TRIANGLE_V and SELECT_TYPE_TRIANGLE_A stand */
#define ANSWER_V_LEFT  0
#define ANSWER_V_RIGHT 1
#define ANSWER_V_BELOW 2
#define ANSWER_A_ABOVE 0
#define ANSWER_A_LEFT  1
#define ANSWER_A_RIGHT 2

/* for MessageChangeButtonIcon: the button that each of the first 12 button pictures shows, and the keys that pictures 90 to 92 stand for */
const unsigned int icon_num[12] = { 0x400, 0x100, 0x800, 0x200, 0x40, 0x80, 0x10, 0x20, 0x2000, 0x4000, 0x8000, 0x1000 };
const int key_num[3] = { KEY_ACTION, KEY_CANCEL, KEY_MAP };
MessageHandleWork m_handle_work = { 0 };

/* Not in the Xbox program: rect_to_area (PC 0x0050adc0), which only the mouse needs. */

static __inline void decision_sound_reset(void)
{
    int i;
    for (i = 0; i < 4; i++) m_handle_work.decision_sound[i] = SE_DECISION;
}

// XBOX 0x0010d4d0 PC 0x0050c220
void MessageInit(void)
{
    sgQzero(&m_handle_work, sizeof(m_handle_work));
    sfMessageWorkInit();
    MessageFontLoadAll();
    MessageClear();
    MessageBacklogClear();
    MessageChangeButtonIcon();
}

// XBOX 0x0010c260 PC 0x0050adf0
MessageStatus MessageStatusCheck(void) { return m_handle_work.status; }

// XBOX 0x0010c270 PC 0x0050ae00
void MessageClear(void)
{
    m_handle_work.status = MES_STATUS_NOTHING;
    m_handle_work.mes_adr = 0;
    m_handle_work.select = -1;
    m_handle_work.select_max = 0;
    m_handle_work.count = 0;
    m_handle_work.alpha = 0x80;
    m_handle_work.demo_alpha = 0x80;
    m_handle_work.page_no = 0;
    decision_sound_reset();
}

/* How the answers stand on the screen, for the direction buttons. TRIANGLE_V: two above, one below; TRIANGLE_A: one above, two below. */
// XBOX 0x0010c2d0 PC 0x0050ae50
static void set_select_type(void)
{
    MessageSelectType type = SELECT_TYPE_NOTHING;
    sfMessageRect *rect = m_handle_work.select_rect;

    switch (m_handle_work.select_max) {
    case 2:
        if (rect[0].y == rect[1].y) type = SELECT_TYPE_CROSSWISE_2;
        else type = SELECT_TYPE_LENGTHWISE_2;
        break;
    case 3:
        if (rect[0].y == rect[1].y) {
            if (rect[1].y == rect[2].y) type = SELECT_TYPE_CROSSWISE_3;
            else type = SELECT_TYPE_TRIANGLE_V;
        } else {
            if (rect[1].y == rect[2].y) type = SELECT_TYPE_TRIANGLE_A;
            else type = SELECT_TYPE_LENGTHWISE_3;
        }
        break;
    case 4:
        if (rect[0].y == rect[1].y) {
            if (rect[1].y == rect[2].y) type = SELECT_TYPE_CROSSWISE_4;
            else type = SELECT_TYPE_RECTANGLE;
        } else type = SELECT_TYPE_LENGTHWISE_4;
        break;
    }
    m_handle_work.select_type = type;
}

// XBOX 0x0010d550 PC 0x0050c2a0
void MessageSubtitlesPut(int packid, int id)
{
    unsigned short *mes = MessageAddress(packid, id);

    m_handle_work.next_adr = mes;
    m_handle_work.flag &= ~MES_FLAG_PUT;
    m_handle_work.cancel_no = -1;
    m_handle_work.page_no = 0;
    MessageSubtitlesNext();
    decision_sound_reset();
}

/* Shows the next page. Returns 1 if there is none; the message is then over. */
// XBOX 0x0010c380 PC 0x0050af00
int MessageSubtitlesNext(void)
{
    unsigned short *mes = m_handle_work.next_adr;
    sfMessageType type;
    MessageStatus status;
    int i;
    int mp;
    int ofs = 0;

    if (!m_handle_work.next_adr) {
        m_handle_work.status = MES_STATUS_END;
        m_handle_work.page_no = -1;
        return 1;
    }

    /* print it, and ask what was printed */
    m_handle_work.flag |= MES_FLAG_PUT;
    m_handle_work.mes_adr = m_handle_work.next_adr;
    sfMessageDefaultSetting();
    sfMessageSetAlpha(m_handle_work.alpha);
    if (miscItemmenuIsDisp()) ofs = -ITEMMENU_HEIGHT;
    sfMessagePrintAlign(mes, sfSysEnvDrawBufferWidth() / 2, sfSysEnvDrawBufferHeight() / 2 + MES_BOTTOM + ofs,
                        SF_MES_ALIGN_MAXLEFT, SF_MES_ALIGN_BOTTOM);
    sfMessageSetSkipCharacterPosAtLastLine();
    m_handle_work.width = sfMessageGetMaxWidth();
    m_handle_work.height = sfMessageGetHeight();
    sfMessageSetAlpha(0x80);
    m_handle_work.type = type = sfMessageGetLastType();
    m_handle_work.select_max = 0;
    m_handle_work.next_adr = sfMessageGetNextAddress();

    if (type == SF_MES_TYPE_SELECT) {           /* the answers stand in the text. The cancel key does nothing here: cancel_no stays -1 */
        mp = sfMessageGetSelectMax();
        for (i = 0; i < mp; i++) sfMessageGetSelectRect(&m_handle_work.select_rect[i], i);
        m_handle_work.select_max = mp;
        set_select_type();
        m_handle_work.select = sfMessageGetDefaultSelect();
        m_handle_work.target_rect = m_handle_work.select_rect[m_handle_work.select];
        for (i = 0; i < 5; i++) m_handle_work.past_rect[i] = m_handle_work.target_rect;
        status = MES_STATUS_SELECT;
    } else if (type == SF_MES_TYPE_YESNO) {     /* "yes" and "no" belong in the empty last line, but come out lower: see sfMessageGetLastLines */
        int *pos_x;
        int *pos_y;
        int *pos_w;
        int lines = sfMessageGetLastLines(&pos_x, &pos_y, &pos_w);
        m_handle_work.select_rect[0].y = m_handle_work.select_rect[1].y = pos_y[lines - 1];
        m_handle_work.select_rect[0].h = m_handle_work.select_rect[1].h = sfMessageGetLineHeight();
        m_handle_work.select_rect[0].x = YES_X;
        m_handle_work.select_rect[1].x = NO_X;
        m_handle_work.select_rect[0].w = m_handle_work.select_rect[1].w = YESNO_W;
        m_handle_work.select_max = 2;
        m_handle_work.select_type = SELECT_TYPE_CROSSWISE_2;
        m_handle_work.select = sfMessageGetDefaultSelect();
        m_handle_work.target_rect = m_handle_work.select_rect[m_handle_work.select];
        for (i = 0; i < 5; i++) m_handle_work.past_rect[i] = m_handle_work.target_rect;
        status = MES_STATUS_SELECT;
        m_handle_work.cancel_no = MES_ANSWER_NO;                /* the cancel key means "no" */
    } else {
        if (type == SF_MES_TYPE_NORMAL) m_handle_work.type = SF_MES_TYPE_KEY;
        m_handle_work.count = sfMessageGetWait() * (1.0f / 60);         /* seconds */
        status = MES_STATUS_WAIT;
    }

    m_handle_work.count2 = 0;
    m_handle_work.status = status;
    m_handle_work.page_no++;
    sfMessageSetSkipCharacterEnable(0);
    MessageBacklogPush(mes);
    return 0;
}

/* A subtitle of a demo or a film, and of some events. It has one page and does not react to keys. */
// XBOX 0x0010c640 PC 0x0050b1c0
void MessageDemoSubtitlesPut(int packid, int id)
{
    unsigned short *mes = MessageAddress(packid, id);

    if (!mes) {
        m_handle_work.status = MES_STATUS_END;
        m_handle_work.page_no = -1;
        return;
    }
    m_handle_work.flag |= MES_FLAG_PUT;
    m_handle_work.mes_adr = mes;
    sfMessageDefaultSetting();
    sfMessageSetAlpha(m_handle_work.demo_alpha);
    sfMessagePrintAlign(mes, sfSysEnvDrawBufferWidth() / 2, sfSysEnvDrawBufferHeight() / 2 + MES_BOTTOM_DEMO,
                        SF_MES_ALIGN_MAXLEFT, SF_MES_ALIGN_BOTTOM);
    m_handle_work.width = sfMessageGetMaxWidth();
    m_handle_work.height = sfMessageGetHeight();
    sfMessageSetAlpha(0x80);
    m_handle_work.type = SF_MES_TYPE_NORMAL;
    m_handle_work.select_max = 0;
    m_handle_work.next_adr = 0;
    m_handle_work.status = MES_STATUS_DEMO;
    m_handle_work.page_no = 1;
    sfMessageSetSkipCharacterEnable(0);
    MessageBacklogPush(mes);
}

/* The same while the player can act (playable_subtitle.c): it stands higher, and goes out of the way of the item menu. */
// XBOX 0x0010c720 PC 0x0050b2a0
void MessagePlayableSubtitlesPut(int packid, int id)
{
    unsigned short *mes;
    int ofs = 0;

    mes = MessageAddress(packid, id);
    if (!mes) {
        m_handle_work.status = MES_STATUS_END;
        m_handle_work.page_no = -1;
        return;
    }
    m_handle_work.flag |= MES_FLAG_PUT;
    m_handle_work.mes_adr = mes;
    sfMessageDefaultSetting();
    sfMessageSetAlpha(m_handle_work.demo_alpha);
    if (miscItemmenuIsDisp()) ofs = -ITEMMENU_HEIGHT;
    sfMessagePrintAlign(mes, sfSysEnvDrawBufferWidth() / 2, sfSysEnvDrawBufferHeight() / 2 + MES_BOTTOM + ofs,
                        SF_MES_ALIGN_MAXLEFT, SF_MES_ALIGN_BOTTOM);
    m_handle_work.width = sfMessageGetMaxWidth();
    m_handle_work.height = sfMessageGetHeight();
    sfMessageSetAlpha(0x80);
    m_handle_work.type = SF_MES_TYPE_NORMAL;
    m_handle_work.select_max = 0;
    m_handle_work.next_adr = 0;
    m_handle_work.status = MES_STATUS_PLAYABLE;
    m_handle_work.page_no = 1;
    sfMessageSetSkipCharacterEnable(0);
    MessageBacklogPush(mes);
}

/* Where the middle of the explanation is, from the middle of the screen. One that is already shown moves there too. */
// XBOX 0x0010c810 PC 0x0050b390
void MessageExplanationSetPos(int pos_x, int pos_y)
{
    m_handle_work.exp_pos_x = pos_x;
    m_handle_work.exp_pos_y = pos_y;
}

/* The text that explains an item, in the small font (misc_iexplanation.c). */
// XBOX 0x0010d5b0 PC 0x0050c300
void MessageExplanationPut(int packid, int id)
{
    unsigned short *mes = MessageAddress(packid, id);

    m_handle_work.next_adr = mes;
    m_handle_work.flag &= ~MES_FLAG_PUT;
    m_handle_work.page_no = 0;
    MessageExplanationNext();
}

// XBOX 0x0010c830 PC 0x0050b3b0
int MessageExplanationNext(void)
{
    unsigned short *mes = m_handle_work.next_adr;

    if (!m_handle_work.next_adr) {
        m_handle_work.status = MES_STATUS_END;
        m_handle_work.page_no = -1;
        return 1;
    }
    m_handle_work.flag |= MES_FLAG_PUT;
    m_handle_work.mes_adr = m_handle_work.next_adr;
    sfMessageDefaultSetting();
    sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
    sfMessageSetAlpha(m_handle_work.alpha);
    sfMessagePrintAlign(mes, sfSysEnvDrawBufferWidth() / 2 + m_handle_work.exp_pos_x, sfSysEnvDrawBufferHeight() / 2 + m_handle_work.exp_pos_y,
                        SF_MES_ALIGN_MAXLEFT, SF_MES_ALIGN_MIDDLE);
    sfMessageSetSkipCharacterPosAtLastLine();
    sfMessageSetAlpha(0x80);
    m_handle_work.width = sfMessageGetMaxWidth();
    m_handle_work.height = sfMessageGetHeight();
    m_handle_work.type = SF_MES_TYPE_KEY;
    m_handle_work.select_max = 0;
    m_handle_work.next_adr = sfMessageGetNextAddress();
    m_handle_work.count2 = 0;
    m_handle_work.status = MES_STATUS_EXPLANATION;
    m_handle_work.page_no++;
    sfMessageSetSkipCharacterEnable(0);
    return 0;
}

/* A memo, in the middle of the screen. */
// XBOX 0x0010d5f0 PC 0x0050c340
void MessageMemoPut(int packid, int id)
{
    unsigned short *mes = MessageAddress(packid, id);

    m_handle_work.next_adr = mes;
    m_handle_work.flag &= ~MES_FLAG_PUT;
    m_handle_work.page_no = 0;
    MessageMemoNext();
}

// XBOX 0x0010c920 PC 0x0050b4a0
int MessageMemoNext(void)
{
    unsigned short *mes = m_handle_work.next_adr;

    if (!mes) {
        m_handle_work.status = MES_STATUS_END;
        m_handle_work.page_no = -1;
        return 1;
    }
    m_handle_work.flag |= MES_FLAG_PUT;
    m_handle_work.mes_adr = mes;
    sfMessageDefaultSetting();
    sfMessageSetAlpha(m_handle_work.alpha);
    sfMessagePrintAlign(mes, sfSysEnvDrawBufferWidth() / 2, sfSysEnvDrawBufferHeight() / 2, SF_MES_ALIGN_MAXLEFT, SF_MES_ALIGN_MIDDLE);
    sfMessageSetSkipCharacterPosAtLastLine();
    sfMessageSetAlpha(0x80);
    m_handle_work.width = sfMessageGetMaxWidth();
    m_handle_work.height = sfMessageGetHeight();
    m_handle_work.type = SF_MES_TYPE_KEY;
    m_handle_work.select_max = 0;
    m_handle_work.next_adr = sfMessageGetNextAddress();
    m_handle_work.count2 = 0;
    m_handle_work.status = MES_STATUS_MEMO;
    m_handle_work.page_no++;
    sfMessageSetSkipCharacterEnable(0);
    MessageBacklogPush(mes);
    return 0;
}

/* These two print a text for this frame only and leave the message on the screen alone: for menus. */
// XBOX 0x0010ca00 PC 0x0050b580
void MessagePut(int packid, int id, int pos_x, int pos_y)
{
    sfMessagePrint(MessageAddress(packid, id), pos_x, pos_y);
    sfMessageSetSkipCharacterEnable(0);
}

// XBOX 0x0010ca30 PC 0x0050b5b0
void MessagePutAlign(int packid, int id, int pos_x, int pos_y, sfMessageAlignRow align1, sfMessageAlignColumn align2)
{
    sfMessagePrintAlign(MessageAddress(packid, id), pos_x, pos_y, align1, align2);
    sfMessageSetSkipCharacterEnable(0);
}

/* 0x80 is full, and what MessageClear sets again. The second is for demo and playable subtitles, the first for all others. */
// XBOX 0x0010ca70 PC 0x0050b5f0
void MessageSetAlpha(unsigned int alpha) { m_handle_work.alpha = alpha; }
// XBOX 0x0010ca80 PC 0x0050b600
void MessageSetDemoAlpha(unsigned int alpha) { m_handle_work.demo_alpha = alpha; }

/* The sound that is played when answer select_no is chosen; 0: none. The next message has SE_DECISION again. */
// XBOX 0x0010ca90 PC 0x0050b610
void MessageChangeDecisionSound(int select_no, int se_no) { m_handle_work.decision_sound[select_no] = se_no; }

/* Pictures 90 to 92 in the texts are to show the buttons that now stand for the three keys of key_num. */
// XBOX 0x0010caa0 PC 0x0050b620
void MessageChangeButtonIcon(void)
{
    unsigned int i;
    unsigned int j;
    unsigned int key;

    for (i = 0; i < 3; i++) {
        key = GamePadGetWork(key_num[i]);
        for (j = 0; j < 12; j++) {
            if (key & icon_num[j]) {
                sfMessageSetExtraCharaNumber(i, j);
                break;
            }
        }
    }
}

// XBOX 0x0010cae0 PC 0x0050b660
int MessageGetWidth(void) { return m_handle_work.width; }
// XBOX 0x0010caf0 PC 0x0050b670
int MessageGetHeight(void) { return m_handle_work.height; }
/* The first page is 1; -1: the message is over. */
// XBOX 0x0010cb00 PC 0x0050b680
int MessageNowPage(void) { return m_handle_work.page_no; }

static __inline void MessageSoundCallNext(void) {}
static __inline void MessageSoundCallCancel(void) { sfSeSysCallEx(SE_CANCEL); }

static __inline void MessageSoundCallDecision(void)
{
    if (m_handle_work.decision_sound[m_handle_work.select]) sfSeSysCallEx(m_handle_work.decision_sound[m_handle_work.select]);
}

static __inline void MessageSoundCallSelect(void) { sfSeSysCallEx(SE_SELECT); }

static __inline int MessageKeyCheckNext(void)
{
    if (GamePadChkTrg(0, KEY_ACTION) || GamePadChkTrg(0, KEY_CANCEL)) return 1;
    return 0;
}

static __inline int MessageKeyCheckDecision(void) { return GamePadChkTrg(0, KEY_ACTION); }
static __inline int MessageKeyCheckCancel(void) { return GamePadChkTrg(0, KEY_CANCEL); }

static __inline int MessageKeyCheck(unsigned int pad)
{
    if (sfPadGetTriggerForMenu(0) & pad) return PRESS_NEW;
    if (sfPadGetRepeat(0) & pad) return PRESS_REPEAT;
    return 0;
}

// XBOX 0x0010cb10 PC 0x0050b690
static void MessageKeyCheckNormal(void)
{
    if (MessageKeyCheckNext()) {
        MessageSoundCallNext();
        if (m_handle_work.status == MES_STATUS_EXPLANATION) MessageExplanationNext();
        else if (m_handle_work.status == MES_STATUS_MEMO) MessageMemoNext();
        else MessageSubtitlesNext();
    }
}

/* The player chooses an answer. A direction that repeats stops at the last answer, one that was just pressed wraps around (MessageKeyCheck). */
// XBOX 0x0010cb50 PC 0x0050b6e0
static void MessageKeyCheckSelect(void)
{
    int up, down, right, left;
    int s, m;

    if (MessageKeyCheckDecision()) {
        MessageSoundCallDecision();
        m_handle_work.status = MES_STATUS_SELECT_END;
        return;
    }
    if (MessageKeyCheckCancel() && m_handle_work.cancel_no >= 0) {
        m_handle_work.select = m_handle_work.cancel_no;
        MessageSoundCallCancel();
        m_handle_work.status = MES_STATUS_SELECT_END;
        return;
    }

    up = MessageKeyCheck(SF_PAD_UP);
    down = MessageKeyCheck(SF_PAD_DOWN);
    right = MessageKeyCheck(SF_PAD_RIGHT);
    left = MessageKeyCheck(SF_PAD_LEFT);
    s = m_handle_work.select;

    switch (m_handle_work.select_type) {
    case SELECT_TYPE_CROSSWISE_2:
    case SELECT_TYPE_CROSSWISE_3:
    case SELECT_TYPE_CROSSWISE_4:
        up = left;
        down = right;
    /* fall through */
    case SELECT_TYPE_LENGTHWISE_2:
    case SELECT_TYPE_LENGTHWISE_3:
    case SELECT_TYPE_LENGTHWISE_4:
        m = m_handle_work.select_max;
        if (up) {
            s = m_handle_work.select - 1;
            if (s < 0) {
                if (up == PRESS_REPEAT) s = 0;
                else s = m - 1;
            }
        }
        if (down) {
            s++;
            if (s >= m) {
                if (down == PRESS_REPEAT) s = m - 1;
                else s = 0;
            }
        }
        break;
    case SELECT_TYPE_TRIANGLE_V:
        switch (m_handle_work.select) {
        case ANSWER_V_LEFT:
            if (up == PRESS_NEW || down) s = ANSWER_V_BELOW;
            else if (left == PRESS_NEW || right) s = ANSWER_V_RIGHT;
            break;
        case ANSWER_V_RIGHT:
            if (up == PRESS_NEW || down) s = ANSWER_V_BELOW;
            else if (left || right == PRESS_NEW) s = ANSWER_V_LEFT;
            break;
        case ANSWER_V_BELOW:
            if (up || down == PRESS_NEW) s = ANSWER_V_LEFT;
            break;
        default:
            return;
        }
        break;
    case SELECT_TYPE_TRIANGLE_A:
        switch (m_handle_work.select) {
        case ANSWER_A_ABOVE:
            if (up == PRESS_NEW || down) s = ANSWER_A_LEFT;
            break;
        case ANSWER_A_LEFT:
            if (up || down == PRESS_NEW) s = ANSWER_A_ABOVE;
            else if (left == PRESS_NEW || right) s = ANSWER_A_RIGHT;
            break;
        case ANSWER_A_RIGHT:
            if (up || down == PRESS_NEW) s = ANSWER_A_ABOVE;
            else if (left || right == PRESS_NEW) s = ANSWER_A_LEFT;
            break;
        default:
            return;
        }
        break;
    case SELECT_TYPE_RECTANGLE:
        switch (m_handle_work.select) {         /* bit 0: the right column, bit 1: the lower row */
        case 0: s = (right || left == PRESS_NEW) | (down || up == PRESS_NEW) << 1; break;
        case 1: s = ((left || right == PRESS_NEW) ^ 1) | (down || up == PRESS_NEW) << 1; break;
        case 2: s = (right || left == PRESS_NEW) | ((up || down == PRESS_NEW) ^ 1) << 1; break;
        case 3: s = ((left || right == PRESS_NEW) ^ 1) | ((up || down == PRESS_NEW) ^ 1) << 1; break;
        default: return;
        }
        break;
    default:
        return;
    }

    if (s == m_handle_work.select) return;
    MessageSoundCallSelect();
    m_handle_work.select = s;
}

/* Rounds to a whole number away from 0. Below 0 it goes one too far for most numbers, -2.3 gives -4: ftoi does not cut the fraction off, it already
   gives -3. */
// XBOX 0x0010cea0
static int roundup(float src)
{
    int r = ftoi(src);

    if (src != itof(r)) {
        if (r < 0) r--;
        else r++;
    }
    return r;
}

/* One frame of the bar's way to the chosen answer, 1024 pixels a second. While it moves it does not pulse (count2). */
// XBOX 0x0010cef0 PC 0x0050bc70
static void rect_move(sfMessageRect *rect, sfMessageRect *target)
{
    float x, y, tx, ty;
    float dx, dy;
    float d;
    float ms = 1024.0f * sfSysEnvSPF();

    x = itof(rect->x);
    y = itof(rect->y);
    tx = itof(target->x);
    ty = itof(target->y);
    dx = tx - x;
    dy = ty - y;
    d = sgMathSqrtF(dx * dx + dy * dy);
    if (d <= ms) {
        *rect = *target;
        return;
    }
    d = ms / d;
    dx *= d;
    dy *= d;
    rect->x += roundup(dx);
    rect->y += roundup(dy);
    x = itof(rect->w);
    y = itof(rect->h);
    tx = itof(target->w);
    ty = itof(target->h);
    dx = tx - x;
    dy = ty - y;
    dx *= d;
    dy *= d;
    rect->w += roundup(dx);
    rect->h += roundup(dy);
    m_handle_work.count2 = 0;
}

/* Empty, so nothing is ever suspended and is_pausing gives 0. Nobody calls it either, so it is not in the program. */
void MessageUiSuspend(void) {}
// XBOX 0x0010d090 PC 0x0050be50
void MessageUiResume(void) { m_handle_work.flag &= ~MES_FLAG_SUSPEND; }
static __inline int is_pausing(void) { return (m_handle_work.flag & MES_FLAG_SUSPEND) != 0; }

/* One frame of the message: time, keys, and printing it. */
// XBOX 0x0010d0a0 PC 0x0050be60
void MessageHandle(void)
{
    float dt;
    float d;
    int i;
    int w;
    int h;
    int ofs = 0;

    dt = sfSysEnvSPF();
    if (m_handle_work.status == MES_STATUS_NOTHING || m_handle_work.status == MES_STATUS_END || m_handle_work.status == MES_STATUS_SELECT_END) return;

    if (!is_pausing()) {
        /* a page that turns by itself after some time */
        if (m_handle_work.type == SF_MES_TYPE_TIME || m_handle_work.type == SF_MES_TYPE_BOTH) {
            m_handle_work.count -= dt;
            if (m_handle_work.count <= 0) MessageSubtitlesNext();
        }

        /* the arrow that tells of another page: half a second on, half a second off */
        if (m_handle_work.next_adr && (m_handle_work.type == SF_MES_TYPE_KEY || m_handle_work.type == SF_MES_TYPE_BOTH)) {
            m_handle_work.count2 += dt;
            sfMessageSetSkipCharacterEnable(~ftoi(2.0f * m_handle_work.count2) & 1);
        } else {
            sfMessageSetSkipCharacterEnable(0);

            /* the bar behind the chosen answer: one second even, then in the next it gets twice as bright, dark, and even again */
            if (m_handle_work.type == SF_MES_TYPE_SELECT || m_handle_work.type == SF_MES_TYPE_YESNO) {
                d = m_handle_work.count2 + dt;
                if (d >= 2.0f) d -= 2.0f;
                m_handle_work.count2 = d;
                if (d <= 1.0f) d = 0.25f;
                else if (d <= 1.5f) {
                    d -= 1.25f;
                    d = 0.5f - sgMathAbsF(d);
                } else {
                    d -= 1.75f;
                    d = sgMathAbsF(d);
                }
                sfMessageSetSelectColorAlpha(ftoi(192.0f * d));
            }
        }

        /* the keys; not in the frame in which the page was put */
        if (!(m_handle_work.flag & MES_FLAG_PUT) && m_handle_work.status != MES_STATUS_SELECT_END) {
            switch (m_handle_work.type) {
            case SF_MES_TYPE_KEY:
            case SF_MES_TYPE_BOTH:
                MessageKeyCheckNormal();
                break;
            case SF_MES_TYPE_SELECT:
            case SF_MES_TYPE_YESNO:
                MessageKeyCheckSelect();
                break;
            }
            if (m_handle_work.status == MES_STATUS_NOTHING || m_handle_work.status == MES_STATUS_END
                || m_handle_work.status == MES_STATUS_SELECT_END) return;
        }

        /* the bar's last places, for its trail. target_rect lies just before past_rect, so past_rect[0] gets the bar's place until now */
        if (m_handle_work.select_max) {
            for (i = 4; i >= 0; i--) m_handle_work.past_rect[i] = (&m_handle_work.target_rect)[i];
            rect_move(&m_handle_work.target_rect, &m_handle_work.select_rect[m_handle_work.select]);
        }
    }

    /* print it, if the ...Put or ...Next function has not done so in this frame */
    sfMessageDefaultSetting();
    if (m_handle_work.flag & MES_FLAG_PUT) {
        m_handle_work.flag &= ~MES_FLAG_PUT;
    } else {
        w = sfSysEnvDrawBufferWidth() / 2;
        h = sfSysEnvDrawBufferHeight() / 2;
        if (m_handle_work.status == MES_STATUS_DEMO || m_handle_work.status == MES_STATUS_PLAYABLE) sfMessageSetAlpha(m_handle_work.demo_alpha);
        else sfMessageSetAlpha(m_handle_work.alpha);
        switch (m_handle_work.status) {
        default:
            if (miscItemmenuIsDisp()) ofs = -ITEMMENU_HEIGHT;
            sfMessagePrintAlign(m_handle_work.mes_adr, w, h + MES_BOTTOM + ofs, SF_MES_ALIGN_MAXLEFT, SF_MES_ALIGN_BOTTOM);
            break;
        case MES_STATUS_EXPLANATION:
            sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
            sfMessagePrintAlign(m_handle_work.mes_adr, w + m_handle_work.exp_pos_x, h + m_handle_work.exp_pos_y,
                                SF_MES_ALIGN_MAXLEFT, SF_MES_ALIGN_MIDDLE);
            break;
        case MES_STATUS_MEMO:
            sfMessagePrintAlign(m_handle_work.mes_adr, w, h, SF_MES_ALIGN_MAXLEFT, SF_MES_ALIGN_MIDDLE);
            break;
        case MES_STATUS_DEMO:
            sfMessagePrintAlign(m_handle_work.mes_adr, w, h + MES_BOTTOM_DEMO, SF_MES_ALIGN_MAXLEFT, SF_MES_ALIGN_BOTTOM);
            break;
        }
        sfMessageSetAlpha(0x80);
    }

    /* "yes" and "no", which are texts of their own, and the bar */
    switch (m_handle_work.type) {
    case SF_MES_TYPE_YESNO:
        sfMessageSetAlpha(m_handle_work.alpha);
        sfMessagePrintAlign(MessageYesNo(MES_ANSWER_YES), YES_X + YESNO_W / 2, m_handle_work.select_rect[0].y, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        sfMessagePrintAlign(MessageYesNo(MES_ANSWER_NO), NO_X + YESNO_W / 2, m_handle_work.select_rect[1].y, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        sfMessageSetAlpha(0x80);
    /* fall through */
    case SF_MES_TYPE_SELECT:
        sfMessagePutSelectBarWithBlur(&m_handle_work.target_rect, 5);
        break;
    }
}

/* The answer the bar is on; the chosen one when the status is MES_STATUS_SELECT_END. The first is 0. */
// XBOX 0x0010d4c0 PC 0x0050c210
int MessageNowSelect(void) { return m_handle_work.select; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
