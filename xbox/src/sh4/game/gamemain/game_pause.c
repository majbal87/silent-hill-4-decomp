/* sh4/game/gamemain/game_pause.c: everything for which the game stands still: the pause with the way to the options, the map and the memos, the
   item menu; and whatever an event shows meanwhile (GamePauseEnter, see event/event_pause.c).

   GamePlay (game.c) calls GamePauseSet and GamePauseMain in every frame. GamePauseSet looks whether the player asks for one of these. If so,
   pause_enter sets PAUSE_STATUS_NEXT_ENTER, and GamePauseMain takes this frame's picture as the still that is shown behind the pause. In the
   next frame the wished status begins, and gamew.game_mode is GAME_MODE_PAUSE: the camera, the stage and most objects do not run any more.
   pause_exit sets PAUSE_STATUS_EXIT, and the next frame is the game again.

   The Xbox has no pause menu as the PC has: the pause shows three texts, the pause button ends it and one button of the pad opens the options.
   So the PC's pcPauseMenuDraw, pcPauseMenuExec, pcPauseMapMode, pcPauseMapDirect, GamePauseSeFlag and GamePauseSeFlag2 (PC 0x4f8a30 to 0x4f8e90)
   and the variables they use are not in the Xbox program: every beginning between GamePauseForceItemInfoSet (0xfb5a0) and GamePeepInit (0xfba60) is
   one of the functions below, and behind pause_work (0xc91bac) force_item_info follows at once (0xc91bbc). */
#include "gamemain.h"
#include "game_message.h"
#include "sys_sound.h"
#include "game_camera.h"
#include "camera_3ldk_work.h"     /* ORDER: brings an unused cam3_work */
#include "game_misc_item.h"

typedef enum {
    PAUSE_STATUS_NONE,
    PAUSE_STATUS_NEXT_ENTER = -1,               /* begins with the next frame */
    PAUSE_STATUS_NORMAL = 1,                    /* the game stands still for an event, see GamePauseEnter */
    PAUSE_STATUS_USER,                          /* the player's pause */
    PAUSE_STATUS_MAP,                           /* the map and the memos (miscMapMemoMain) */
    PAUSE_STATUS_MESSAGE,                       /* not used, FUNC neither */
    PAUSE_STATUS_ITEM,
    PAUSE_STATUS_OPTION,
    PAUSE_STATUS_FUNC,
    PAUSE_STATUS_EXIT
} GamePauseStatus;

static struct {
    int enable;                                 /* 00 1: a pause may begin */
    int status;                                 /* 04 GamePauseStatus */
    int enter_mode;                             /* 08 the status that is to begin; 0: none */
    void (*mfunc)(void);                        /* 0c called every frame of the pause */
} pause_work;
static struct {
    unsigned char flag;                         /* 1: it is to open */
    unsigned char menu_id;                      /* the item's place, 0 to 9 */
} force_item_info = { 0 };                      /* Henry has found something new: the item menu opens by itself and shows it */

/* The texts of the pause (MES_PACK_COMMON). The three names are ours, after where the text is put on the screen */
#define MES_PAUSE_TITLE  0x97                   /* "PAUSE" */
#define MES_PAUSE_LEFT   0x7a                   /* the picture of a button, as misc_opt_screen.c has it for SF_PAD_DEFAULT */
#define MES_PAUSE_RIGHT  0x98                   /* "To Options" */
#define PAD_PAUSE_OPTION 0x800                  /* our name: the bit of sfPadGetTrigger that opens the options from the pause. sys_apps.h has the
                                                   same bit as SF_PAD_DEFAULT; which button it is was not looked up */

/* Opens the item menu as soon as a pause is allowed, with the cursor on this place, 0 to 9. */
// XBOX 0x000fb5a0 PC 0x004f8b60
void GamePauseForceItemInfoSet(int menu_id)
{
    if (menu_id >= 0 && menu_id < 10) {
        force_item_info.flag = 1;
        force_item_info.menu_id = menu_id;
    }
}

/* Returns 0 while a pause is forbidden, and while there is one. */
static __inline int pause_can_enter(void)
{
    if (!pause_work.enable) return 0;
    if (pause_work.enter_mode || pause_work.status) return 0;
    return 1;
}

/* mode: PAUSE_STATUS_...; sd_kind: what happens to the sounds, see sfSdPause. MATCH: forced inline; with plain __inline the compiler
   calls it, and 138 bytes of GamePauseSet differ. A macro gives the same bytes */
static __forceinline void pause_enter(int mode, int sd_kind)
{
    sfSdPause(sd_kind);
    pause_work.status = PAUSE_STATUS_NEXT_ENTER;
    pause_work.enter_mode = mode;
    pause_work.mfunc = 0;
    gamew.event_disable = 1;
    Camera3ldkAFCancel();
    sfPadActuatorStopAll();
}

/* the pause ends with the next frame */
// XBOX 0x000fb5c0
static void pause_exit(void)
{
    sfSdPause(SD_PAUSE_END);
    sfSysEnvSetPauseDraw(0);
    pause_work.status = PAUSE_STATUS_EXIT;
}

static __inline void pause_clear(void)
{
    pause_work.status = PAUSE_STATUS_NONE;
    pause_work.enter_mode = 0;
    pause_work.mfunc = 0;
    gamew.event_disable = 0;
    sfSysEnvSetPauseDraw(0);
}

// XBOX 0x000fb5e0 PC 0x004f8b80
void GamePauseCancel(void) { pause_clear(); }

/* Begins a pause if the player asks for it, for the map or for the items, but not while the picture is still fading. Returns 1 then; nobody
   uses the result. */
// XBOX 0x000fb600 PC 0x004f8ba0
int GamePauseSet(void)
{
    if (!pause_can_enter()) return 0;
    if (!sfFilterAutoFadeCheckEnd()) return 0;
    if (GamePadChkTrg(0, KEY_PAUSE)) {
        pause_enter(PAUSE_STATUS_USER, SD_PAUSE_SILENT);
        return 1;
    }
    if (GamePadChkTrg(0, KEY_MAP)) {
        miscMapMemoInit();
        pause_enter(PAUSE_STATUS_MAP, SD_PAUSE_NO_VOICES);
        return 1;
    }
    if (GamePadChkTrg(0, KEY_ITEMINFO) || force_item_info.flag) {
        if (gamew.stage == GAME_STAGE_TUNNEL) return 0;         /* there the item menu does not open */
        miscItemmenuReflectPossession();
        miscItemExplInit();
        miscCursorDispOff();
        pause_enter(PAUSE_STATUS_ITEM, SD_PAUSE_NO_VOICES);
        if (force_item_info.flag) miscItemmenuCursorForceSet(force_item_info.menu_id);
        force_item_info.flag = 0;
        return 1;
    }
    force_item_info.flag = 0;
    return 0;
}

// XBOX 0x000fb740 PC 0x004f8d90
void GamePauseEnable(void) { pause_work.enable = 1; }
// XBOX 0x000fb750 PC 0x004f8da0
void GamePauseDisable(void) { pause_work.enable = 0; }
// XBOX 0x000fb760 PC 0x004f8db0
int GamePauseIsPausing(void) { return pause_work.status > 0; }
/* Returns 1 while a pause has been asked for and not yet begun: one frame, or two if an event asks, because GamePauseMain has run by then. */
// XBOX 0x000fb770 PC 0x004f8dc0
int GamePauseShiftNextLoop(void) { return pause_work.enter_mode != 0; }

/* For events: stops the game, until GamePauseExit lets it go on. Returns 0 if that is not possible now. */
// XBOX 0x000fb780 PC 0x004f8dd0
int GamePauseEnter(void)
{
    if (!pause_can_enter()) return 0;
    pause_enter(PAUSE_STATUS_NORMAL, SD_PAUSE_NO_VOICES);
    GameGuiDispOff();
    return 1;
}

/* func is called in every frame of the pause. Returns 0 if there is no pause. */
// XBOX 0x000fb7f0 PC 0x004f8e40
int GamePauseSetExecuteFunc(void (*func)(void))
{
    if (pause_work.status) {
        pause_work.mfunc = func;
        return 1;
    }
    return 0;
}

// XBOX 0x000fb810 PC 0x004f8e60
int GamePauseExit(void)
{
    pause_exit();
    return 1;
}

/* a frame of the pause, if there is one */
// XBOX 0x000fb840 PC 0x004f9110
void GamePauseMain(void)
{
    /* the still picture has been taken: now the pause begins */
    if (pause_work.enter_mode && pause_work.status != PAUSE_STATUS_NEXT_ENTER && pause_work.status != pause_work.enter_mode) {
        pause_work.status = pause_work.enter_mode;
        pause_work.enter_mode = 0;
        GameSetModePause();
    }

    switch (pause_work.status) {
    case PAUSE_STATUS_NEXT_ENTER:
        pause_work.status = PAUSE_STATUS_NONE;
        sfSysEnvSetPauseDraw(1);                /* the still picture */
        break;
    case PAUSE_STATUS_EXIT:
        MessageUiResume();
        GamePauseCancel();
        GameSetModePlay();
        miscItemmenuUpdate();
        miscCursorUpdate();
        break;
    case PAUSE_STATUS_USER:
        MessagePut(MES_PACK_COMMON, MES_PAUSE_TITLE, sfSysEnvDrawBufferWidth() / 2 - 40, sfSysEnvDrawBufferHeight() / 2 - 12);
        sfMessageSetFontType(1);
        MessagePut(MES_PACK_COMMON, MES_PAUSE_LEFT, 274, sfSysEnvDrawBufferHeight() - 114);
        MessagePut(MES_PACK_COMMON, MES_PAUSE_RIGHT, 304, sfSysEnvDrawBufferHeight() - 114);
        sfMessageSetFontType(0);
        MessageUiSuspend();
        if (sfPadGetTrigger(0) & PAD_PAUSE_OPTION) {
            pause_work.status = PAUSE_STATUS_OPTION;
            miscOptionStepInit();
            GameGuiDispOff();
        } else if (GamePadChkTrg(0, KEY_PAUSE)) {
            pause_exit();
        }
        break;
    case PAUSE_STATUS_MAP:
        if (miscMapMemoMain()) pause_exit();
        break;
    case PAUSE_STATUS_ITEM:
        miscItemmenuDispOn();
        miscItemmenuHideModeForceOff();
        if (miscItemExplExec_Menu(0, 0)) {
            miscItemmenuUpdate();
            miscCursorUpdate();
            miscItemExplClear();
            miscCursorDispOn();
            miscItemmenuSetIdleStep();
            pause_exit();
        } else {
            miscItemmenuUpdate();
            miscCursorUpdate();
            miscItemExplDisp_Menu();
        }
        break;
    case PAUSE_STATUS_OPTION:
        MessageUiResume();
        if (miscOptionMain(OPTION_FROM_PAUSE)) {
            pause_work.status = PAUSE_STATUS_USER;
            GameGuiDispOn();
        }
        GamePadVibeDrive();                     /* so that the player feels the vibration he switches on */
        break;
    }

    if (GamePauseIsPausing() && pause_work.mfunc) pause_work.mfunc();
    if (GamePauseIsPausing()) {
        if (DemoPlayFlag() && !DemoWithoutBGM()) StreamPause();
        if (pause_work.status != PAUSE_STATUS_OPTION) sfPadActuatorStopAll();
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
