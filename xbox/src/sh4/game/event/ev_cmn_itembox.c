/* sh4/game/event/ev_cmn_itembox.c: the chest in Henry's flat. The game stands still while its menu is shown. */
#include "game_event.h"
#include "sys_sound.h"

enum {
    EVBOX_STEP_BEGIN,
    EVBOX_STEP_FADE_IN,
    EVBOX_STEP_MAIN,
    EVBOX_STEP_QUIT = 0x80,
    EVBOX_STEP_FADE_OUT
};
typedef struct {
    unsigned char step;                         /* 0 EVBOX_STEP_... */
    unsigned char step_s;                       /* 1 set to 0 and never read */
    unsigned char is_pausefunc_end;             /* 2 */
} EvBoxWork;
#define EVBOX_EXEC_BEGIN 0                      /* sfObj.step of the event: the menu itself runs in pausefunc_itembox_exec */
#define EVBOX_EXEC_WAIT  1
static EvBoxWork ev_box_work;

static void work_init(EvBoxWork *wk) { memset(wk, 0, sizeof(EvBoxWork)); }

static void pausefunc_itembox_init(void)
{
    work_init(&ev_box_work);
    ev_box_work.is_pausefunc_end = 0;
}

// XBOX 0x000d1550 PC 0x004ce1a0
static void pausefunc_itembox_exec(void)
{
    EvBoxWork *wk = &ev_box_work;

    miscItemmenuHideModeForceOff();
    if (wk->step > EVBOX_STEP_BEGIN) {
        miscItemmenuUpdate_Box();
        miscCursorUpdate();
        miscItemBoxDraw();
        miscItemmenuDraw();
        miscCursorDraw();
    }
    switch (wk->step) {
    case EVBOX_STEP_BEGIN:
        sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS() * 2);
        miscItemBoxConstruct();
        miscItemmenuReflectPossession();
        GameCommonMapDrawOff();
        GameGuiDispOff();
        sfPadActuatorStopAll();                 /* XBOX: the PC program has no call here */
        miscItemmenuDispOn();
        miscCursorDispOn();
        wk->step++;
        wk->step_s = 0;
    /* fall through */
    case EVBOX_STEP_FADE_IN:
        if (sfFilterAutoFadeCheckEnd()) {
            miscItemmenuHandleUnlock();
            wk->step++;
            wk->step_s = 0;
        }
        break;
    case EVBOX_STEP_MAIN:
        if (miscItemBoxExec(0)) {
            miscItemmenuDispActive();
            wk->step = EVBOX_STEP_QUIT;
            wk->step_s = 0;
        }
        break;
    case EVBOX_STEP_QUIT:
        sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS() * 2);
        wk->step++;
        wk->step_s = 0;
        break;
    case EVBOX_STEP_FADE_OUT:
        if (sfFilterAutoFadeCheckEnd()) {
            EventPauseFuncEnd();
            wk->is_pausefunc_end = 1;
        }
        break;
    }
}

// XBOX 0x000d1700 PC 0x004ce350
static int ev_cmn_itembox_trgchk_072(sfObj *obj) { return EVENT_FLAG_CHECK(EVENT_ITEMBOX_NOTICED); }

// XBOX 0x000d1710 PC 0x004ce360
static int ev_cmn_itembox_init(sfObj *obj)
{
    _EventInst *evinst;

    pausefunc_itembox_init();
    miscItemmenuHandleLock();
    evinst = EventObjEventinst(obj);
    if (evinst) {
        EventInstSetFadeflag(evinst, 1);
        EventInstSetPlayerStop(evinst, 1);
        EventInstSetSubtitleDisable(evinst, 1);
    }
    sfSdPause(SD_PAUSE_NO_VOICES);
    sfSeCallEx(SE_ITEMBOX_OPEN, 1.0f, 0.0f, 0, 1);
    return 1;
}

// XBOX 0x000d1780 PC 0x004ce3d0
static int ev_cmn_itembox_exec(sfObj *obj)
{
    int rtv = 0;
    EvBoxWork *wk = &ev_box_work;

    switch (obj->step) {
    case EVBOX_EXEC_BEGIN:
        obj->step++;
        EventPauseSet();
        EventPauseFuncSet(pausefunc_itembox_exec);
        break;
    case EVBOX_EXEC_WAIT:
        if (wk->is_pausefunc_end) {
            sfSeCallEx(SE_ITEMBOX_CLOSE, 1.0f, 0.0f, 0, 1);
            rtv = 1;
        }
        break;
    }
    return rtv;
}
static int ev_cmn_itembox_draw(sfObj *obj) { return 1; }        /* one with many others that return 1: 0xf1bd0 */

// XBOX 0x000d17e0 PC 0x004ce430
static int ev_cmn_itembox_end(sfObj *obj)
{
    GameGuiDispOn();
    miscItemBoxDestruct();
    GameCommonMapDrawOn();
    EVENT_FLAG_ON(EVENT_ITEMBOX_CLOSED);
    miscItemmenuSetIdleStep();
    sfSdPause(SD_PAUSE_END);
    return 1;
}
static unsigned int ev_cmn_itembox_file[] = { EVENT_FILE_END };
_EventDriver ev_itembox = {
    3016, ev_cmn_itembox_trgchk_072, ev_cmn_itembox_init, ev_cmn_itembox_exec, ev_cmn_itembox_draw, ev_cmn_itembox_end, ev_cmn_itembox_file
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
