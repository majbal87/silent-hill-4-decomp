/* sh4/game/message/message_backlog.c: keeps the texts shown last, as if they could be read again. But nothing shows them, and the
   prototype has no function for it either. */
#include "game_message.h"

#define BACKLOG_SIZE 0x8000                     /* bytes */

static MessageBacklogWork backlog_work;
static unsigned short backlog_buffer[BACKLOG_SIZE / 2];

// XBOX 0x0010b100 PC 0x00509c50
void MessageBacklogClear(void)
{
    sgQzero(&backlog_work, sizeof(backlog_work));
    sgQzero(backlog_buffer, sizeof(backlog_buffer));
    backlog_work.current = backlog_buffer;
}

/* makes room for size bytes: the oldest texts go. The buffer is a ring, but no text is split at its end. */
// XBOX 0x0010b130 PC 0x00509c80
static void erase_backlog(int size)
{
    int needsize;
    int n;
    unsigned short *last = backlog_work.last;
    MessageInfoTag *tag;

    if ((char *)backlog_work.current - (char *)backlog_buffer + size > BACKLOG_SIZE) {
        if (last) {
            while (last < backlog_work.end) {
                tag = (MessageInfoTag *)last;
                backlog_work.all_line -= tag->lines + 1;
                n = tag->bytes;
                if (n <= 0) break;
                last = (unsigned short *)((char *)last + n);
            }
        }
        backlog_work.end = backlog_work.current;
        backlog_work.current = last = backlog_buffer;
        needsize = size;
    } else {
        if (!last) return;
        needsize = (char *)backlog_work.current - (char *)last + size;
        if (needsize <= 0) return;
    }
    do {
        if (last >= backlog_work.end) break;
        tag = (MessageInfoTag *)last;
        backlog_work.all_line -= tag->lines + 1;
        n = tag->bytes;
        if (n <= 0) break;
        needsize -= n;
        last = (unsigned short *)((char *)last + n);
    } while (needsize > 0);
    backlog_work.last = last;
}

/* finds the texts that such a page would show, and their heights; nothing reads the result */
// XBOX 0x0010b1e0 PC 0x00509d30
static void set_view_pos(void)
{
    MessageInfoTag *ptag;
    int ln = -backlog_work.view_line;
    int ln2;
    int n = 0;
    unsigned short *p = backlog_work.last;
    unsigned short *endp = backlog_work.end;
    unsigned short *current = backlog_work.current;

    do {
        if (p == endp) p = backlog_buffer;
        ptag = (MessageInfoTag *)p;
        ln2 = ln + ptag->lines;
        if (ln2 > -16) {
            backlog_work.view[n] = p + 2;
            backlog_work.view_pos[n] = ln * 24 + 420;
            n++;
        }
        ln = ln2 + 1;
        p = (unsigned short *)((char *)p + ptag->bytes);
    } while (p != current && ln < 0);
    backlog_work.view_num = n;
}

// XBOX 0x0010b250 PC 0x00509da0
void MessageBacklogPush(unsigned short *mes)
{
    unsigned short *current;
    MessageInfoTag *tag;
    int size;
    int ln;

    size = sfMessageDataTextLength(mes);
    erase_backlog(size + sizeof(MessageInfoTag));
    tag = (MessageInfoTag *)backlog_work.current;
    current = backlog_work.current + 2;
    sfMessageDataCopyTextOnly(current, mes);
    ln = sfMessageDataLineNumber(mes);
    tag->bytes = size + sizeof(MessageInfoTag);
    tag->lines = ln;
    backlog_work.all_line += ln + 1;
    backlog_work.view_line = backlog_work.all_line - 1;
    backlog_work.current = (unsigned short *)((char *)current + size);
    set_view_pos();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
