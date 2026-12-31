/* sh4/game/event/playable_subtitle.c: subtitles that go on while the player can act: a list of messages, each with its time. */
#define NO_PC_FLOATS                    /* XBOX: no set of the three numbers of sh4.h is left for this file in the Xbox program, between the
                                           variables of msg_ev_common.c and of text_event.c: the files there that have them fill the sets the
                                           program has */
#include "game_event.h"
#include "game_effect.h"

enum { PHNDL_STAT_STOP, PHNDL_STAT_PAUSE, PHNDL_STAT_PLAY };
enum { PMSG_STAT_INIT, PMSG_STAT_PUT, PMSG_STAT_BLANK, PMSG_STAT_END };
enum { PMSG_BLANK = -1, PMSG_END = -2 };        /* _SubtitleMessageData.pack_id: no text for this time; the list's end. */

typedef struct {
    int stat;                                   /* 00 PHNDL_STAT_... */
    short call;                                 /* 04 1: PlayableSubtitleCall was called in this frame */
    int msg_stat;                               /* 08 PMSG_STAT_... */
    _SubtitleMessageData *msg_dt;               /* 0c the list */
    short msg_idx;                              /* 10 */
    unsigned short msg_timer;                   /* 12 frames */
    unsigned int msg_alpha;                     /* 14 */
} _PlayableSubtitleHandler;                     /* 0x18 bytes */
static _PlayableSubtitleHandler active_handler;

static int PlayableSubtitleIsEnable(void)
{
    if (EventIsThereSubtitleDisableInActive() == 1) return 0;
    if (GamePauseShiftNextLoop() == 1) return 0;
    if (!sfFilterAutoFadeCheckEnd() || !sfFilterAutoFadeCheckFadeNone()) return 0;
    if (sfObjSearchFunc(NowLoadingMain)) return 0;
    return 1;
}

/* every frame, before the objects run */
// XBOX 0x000d50f0 PC 0x004d1df0
void PlayableSubtitleVariousInit(void)
{
    active_handler.call = 0;
    active_handler.msg_alpha = 0x80;
}

// XBOX 0x000d5110 PC 0x004d1e10
void PlayableSubtitleHandlerInit(void)
{
    active_handler.stat = PHNDL_STAT_STOP;
    active_handler.call = 0;
    active_handler.msg_stat = PMSG_STAT_INIT;
    active_handler.msg_dt = 0;
}

// XBOX 0x000d5130 PC 0x004d1e30
void PlayableSubtitleMessageDataInit(_SubtitleMessageData *msg_dt)
{
    active_handler.msg_stat = PMSG_STAT_INIT;
    active_handler.msg_dt = msg_dt;
    active_handler.msg_idx = 0;
    active_handler.msg_timer = 0;
}

// XBOX 0x000d5150 PC 0x004d1e50
int PlayableSubtitleCall(void)
{
    if (active_handler.msg_stat == PMSG_STAT_END) return 1;
    active_handler.call = 1;
    return 0;
}

/* one frame of the list. 1: over. A text shows only if the player wants subtitles, but for message 40 of the forest */
// XBOX 0x000d5170 PC 0x004d1e70
static int PlayableSubtitleMessageMain(void)
{
    _SubtitleMessageData *msg_dt;
    int wait;

    if (!active_handler.msg_dt) return 1;
    if (active_handler.msg_stat == PMSG_STAT_END) return 1;
    msg_dt = &active_handler.msg_dt[active_handler.msg_idx];
    switch (msg_dt->pack_id) {
    case PMSG_END:
        active_handler.msg_stat = PMSG_STAT_END;
        return 1;
    case PMSG_BLANK:
        active_handler.msg_stat = PMSG_STAT_BLANK;
        break;
    default:
        active_handler.msg_stat = PMSG_STAT_PUT;
        if (miscOptionGetPtr()->subtitles || (msg_dt->pack_id == MES_PACK_FOREST && msg_dt->msg_id == 40)) {
            MessageSetDemoAlpha(active_handler.msg_alpha);
            MessagePlayableSubtitlesPut(msg_dt->pack_id, msg_dt->msg_id);
        }
        break;
    }
    if (msg_dt->time < 2147483647.0f) wait = (int)((float)sfSysEnvFPS() * msg_dt->time);
    else wait = 0x7fffffff;
    active_handler.msg_timer++;
    if (active_handler.msg_timer >= wait) {
        active_handler.msg_idx++;
        active_handler.msg_timer = 0;
    }
    return 0;
}

/* every frame, after the objects have run */
// XBOX 0x000d5260 PC 0x004d1f60
void PlayableSubtitleMain(void)
{
    if (!active_handler.call) return;
    active_handler.call = 0;
    MessageClear();
    if (PlayableSubtitleIsEnable()) {
        if (active_handler.stat != PHNDL_STAT_PLAY) active_handler.stat = PHNDL_STAT_PLAY;
        PlayableSubtitleMessageMain();
    } else {
        if (active_handler.stat == PHNDL_STAT_PLAY) active_handler.stat = PHNDL_STAT_PAUSE;
    }
}

static void PlayableSubtitleMessageEnd(void)
{
    if (EV_NO_POINTER(active_handler.msg_dt)) return;
    switch (active_handler.msg_stat) {
    case PMSG_STAT_PUT:
        MessageClear();
        break;
    }
}

/* the event no longer needs its subtitles: takes the text away */
// XBOX 0x000d52e0 PC 0x004d1fe0
void PlayableSubtitleEnd(void)
{
    active_handler.call = 0;
    PlayableSubtitleMessageEnd();
}

// XBOX 0x000d5310 PC 0x004d2010
int PlayableSubtitleMessageIsEnd(void) { return active_handler.msg_stat == PMSG_STAT_END; }
// XBOX 0x000d5320 PC 0x004d2020
_SubtitleMessageData *PlayableSubtitleMessageData(void) { return active_handler.msg_dt; }
// XBOX 0x000d5330 PC 0x004d2030
void PlayableSubtitleMessageSetAlpha(int alpha) { active_handler.msg_alpha = alpha; }

// XBOX 0x000d5340 PC 0x004d2040
int PlayableSubtitleMessageForceSetByTime(float time)
{
    int i;
    float wk_time;
    int ret;                                    /* not used */

    if (!active_handler.msg_dt) return 0;
    if (active_handler.msg_stat == PMSG_STAT_END) return 0;
    i = 0;
    wk_time = time;
    while (1) {
        if (active_handler.msg_dt[i].pack_id == PMSG_END) {
            active_handler.msg_idx = i;
            active_handler.msg_stat = PMSG_STAT_END;
            ret = 0;
            break;
        }
        if (wk_time - active_handler.msg_dt[i].time < 0.0f) {
            active_handler.msg_idx = i;
            active_handler.msg_timer = (int)((float)sfSysEnvFPS() * wk_time);
            ret = 1;
            break;
        }
        wk_time -= active_handler.msg_dt[i].time;
        i++;
    }
    return ret;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
