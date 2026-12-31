/* sh4/game/event/ev_3ldk_save.c: the place in Henry's flat where the game is saved. The game stands still while the menu of save_main.c is
   shown, on a picture that comes and goes through red. ev3ldkSaveExecEnding does the same at the end of the game (GameOver in game.c). */
#include "game_event.h"
#include "sys_storage_mc.h"
#include "sys_sound.h"
#include "game_filter.h"
#include "pc_settings.h"

enum {
    EVSAVE_STEP_BEGIN,
    EVSAVE_STEP_TO_RED,
    EVSAVE_STEP_FROM_RED,
    EVSAVE_STEP_MAIN,
    EVSAVE_STEP_END_TO_RED,
    EVSAVE_STEP_END_FROM_RED
};
#define EVSAVE_MENU_FILE FILE_SAVE_ICON         /* loaded with SAVE_BG_FILE; what is in it was not looked up */
#define EVSAVE_FADE (128.0f / itof(20))         /* 20 frames for each way. XBOX: the division is done in the game; the PC program has the result */
typedef struct {
    sf2dQuad img;                               /* 00 */
    float fade_depth;                           /* 78 0 to 128: how red */
    char disp_flag;                             /* 7c 1: the menu is shown */
    unsigned char step;                         /* 7d EVSAVE_STEP_... */
    unsigned char step_s;                       /* 7e set to 0 and never read */
    unsigned char is_save_func_end;             /* 7f */
} EvSaveWork;                                   /* 0x80 bytes */
#define EVSAVE_EXEC_BEGIN 0                     /* sfObj.step of the event: the menu itself runs in pausefunc_save_exec */
#define EVSAVE_EXEC_WAIT  1
#define EVSAVE_ENDING_LOAD  0                   /* sfStepGet() in ev3ldkSaveExecEnding */
#define EVSAVE_ENDING_WAIT  1                   /* until the files are there */
#define EVSAVE_ENDING_MENU  2
static EvSaveWork ev_save_work;
static sfObj *save_fade_obj = 0;

static void work_init(EvSaveWork *wk) { memset(wk, 0, sizeof(EvSaveWork)); }

// XBOX 0x000cff40 PC 0x004ccc10
static void bg_init(void)
{
    sf2dConstruct(&ev_save_work.img, SF_2D_QUAD);
    sf2dQuadUseSprite(&ev_save_work.img);
    sf2dQuadSetXYWH(&ev_save_work.img, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    sf2dQuadSetColor(&ev_save_work.img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
    sf2dSetPrim(&ev_save_work.img, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(&ev_save_work.img, SF_2D_QUAD, ALPHA_MIX_80);
    sf2dSetPrim(&ev_save_work.img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(&ev_save_work.img, 0, 0, 512, 448);
    ev_save_work.fade_depth = 128.0f;
}

// XBOX 0x000d0010 PC 0x004ccce0
static void bg_draw(void)
{
    sgTexData *tex;
    unsigned int cbp;

    tex = sf2dGetTex(SAVE_BG_FILE, 0);
    cbp = sf2dGetCBP(SAVE_BG_FILE, 0);
    sf2dSetTexData(&ev_save_work.img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&ev_save_work.img, SF_2D_QUAD, cbp, 0);
    sf2dDraw(&ev_save_work.img, SF_2D_QUAD);
}

/* the function of save_fade_obj: lays the red over everything */
// XBOX 0x000d0060 PC 0x004ccd30
static void SaveRedFade(sfObj *obj)
{
    EvSaveWork *wk = &ev_save_work;
    int dep;

    dep = ftoi(wk->fade_depth);
    sfFilterFadeRed(dep);
}

// XBOX 0x000d0090 PC 0x004ccd60
static void pausefunc_save_init(void)
{
    work_init(&ev_save_work);
    bg_init();
    ev_save_work.disp_flag = 0;
    ev_save_work.is_save_func_end = 0;
    ev_save_work.fade_depth = 0.0f;

    save_fade_obj = sfObjAllocate();
    if (save_fade_obj) {
        sfObjConstruct(save_fade_obj, SaveRedFade);
        sfObjSetThread(save_fade_obj, GAME_THREAD_ALWAYS);
    }
}

/* One frame of saving. The picture turns red; while it is all red the menu takes the place of the scene; it comes back out of the red. When the
   player is done with the menu, the same way back. */
// XBOX 0x000d00f0 PC 0x004ccdc0
static void pausefunc_save_exec(void)
{
    EvSaveWork *wk = &ev_save_work;

    switch (wk->step) {
    case EVSAVE_STEP_BEGIN:
        wk->disp_flag = 0;
        wk->fade_depth = 0.0f;
        sfFilterAutoFadeSetCurrent(0);
        GameFilterControlClear();
        wk->step++;
        wk->step_s = 0;
    /* fall through */
    case EVSAVE_STEP_TO_RED:
        wk->fade_depth += EVSAVE_FADE;
        if (wk->fade_depth >= 128.0f) {             /* all red: from here on the menu is drawn */
            wk->fade_depth = 128.0f;
            GameCommonMapDrawOff();
            sfPadActuatorStopAll();                 /* XBOX: the PC program has no call here */
            ev_save_work.disp_flag = 1;
            if (!gamew.game_complete) McSaveSet();
            else McSaveSetEnding();
            wk->step++;
            wk->step_s = 0;
        }
        break;

    case EVSAVE_STEP_FROM_RED:
        wk->fade_depth -= EVSAVE_FADE;
        if (wk->fade_depth <= 0.0f) {
            wk->fade_depth = 0.0f;
            wk->step++;
            wk->step_s = 0;
        }
        break;

    case EVSAVE_STEP_MAIN:                          /* the player chooses and saves (save_main.c) */
        if (McGetSaveEnd()) {
            wk->step++;
            wk->step_s = 0;
        }
        break;

    case EVSAVE_STEP_END_TO_RED:
        wk->fade_depth += EVSAVE_FADE;
        if (wk->fade_depth >= 128.0f) {
            wk->fade_depth = 128.0f;
            GameCommonMapDrawOn();
            ev_save_work.disp_flag = 0;
            wk->step++;
            wk->step_s = 0;
        }
        break;

    case EVSAVE_STEP_END_FROM_RED:
        wk->fade_depth -= EVSAVE_FADE;
        if (wk->fade_depth <= 0.0f) {
            EventPauseFuncEnd();
            wk->is_save_func_end = 1;
            if (save_fade_obj) {
                sfObjDestruct(save_fade_obj);
                save_fade_obj = 0;
            }
        }
        break;
    }

    if (ev_save_work.disp_flag) {
        bg_draw();
        McSaveDraw((int)wk->fade_depth);
    }
}

/* the event of the save point, ev_save_point */
// XBOX 0x000d0300 PC 0x004ccf70
static int ev_save_point_trgchk(sfObj *obj) { return StageInfoIsAfterPrologue(); }

// XBOX 0x000d0310 PC 0x004ccf80
static int ev_save_point_init(sfObj *obj)
{
    _EventInst *evinst;

    if (obj) {
        evinst = EventObjEventinst(obj);
        pausefunc_save_init();
        GameGuiDispOff();
        EventInstSetPlayerStop(evinst, 1);
        EventInstSetSubtitleDisable(evinst, 1);
        EventInstSetPlayerMathless(evinst, 1);
    }
    sfSdPause(SD_PAUSE_NO_VOICES);
    sfSeSysCallEx(SE_SAVE_BEGIN);
    return 1;
}

// XBOX 0x000d0370 PC 0x004ccfe0
static int ev_save_point_exec(sfObj *obj)
{
    int rtv = 0;
    EvSaveWork *wk = &ev_save_work;

    switch (obj->step) {
    case EVSAVE_EXEC_BEGIN:
        obj->step++;
        SoftResetDisable();
        EventPauseSet();
        EventPauseFuncSet(pausefunc_save_exec);
        break;
    case EVSAVE_EXEC_WAIT:
        if (wk->is_save_func_end) {
            wk->fade_depth = 0.0f;
            SoftResetEnable();
            rtv = 1;
        }
        break;
    }
    return rtv;
}

static int ev_save_point_draw(sfObj *obj) { return 1; }

// XBOX 0x000d03d0 PC 0x004cd040
static int ev_save_point_end(sfObj *obj)
{
    GameGuiDispOn();
    sfSdPause(SD_PAUSE_END);
    return 1;
}

static unsigned int ev_cmn_save_file[] = { EVENT_FILE_END };
_EventDriver ev_save_point = {
    3015, ev_save_point_trgchk, ev_save_point_init, ev_save_point_exec, ev_save_point_draw, ev_save_point_end, ev_cmn_save_file
};

/* Saving after the end of the game: called in every frame by GameOver (game.c), after the result. Returns 1 when it is over. The game's own loop
   no longer runs then, so the files are loaded here and the red is drawn by hand. */
// XBOX 0x000d03f0 PC 0x004cd060
int ev3ldkSaveExecEnding(void)
{
    int rtv = 0;
    EvSaveWork *wk = &ev_save_work;

    sfStepPush();
    if (wk) {
        switch (sfStepGet()) {
        case EVSAVE_ENDING_LOAD:
            sfStepUp();
            sfFileLoad(SAVE_BG_FILE);
            sfFileLoad(EVSAVE_MENU_FILE);
            pausefunc_save_init();
            SoftResetDisable();
            break;
        case EVSAVE_ENDING_WAIT:
            if (sfFileWait(1) == 1) sfStepUp();
            break;
        case EVSAVE_ENDING_MENU:
            pausefunc_save_exec();
            if (wk->is_save_func_end) {
                wk->fade_depth = 0.0f;
                SoftResetEnable();
                rtv = 1;
            }
            break;
        }
    }
    sfStepPop();

    if (save_fade_obj) save_fade_obj->func(save_fade_obj);
    return rtv;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
