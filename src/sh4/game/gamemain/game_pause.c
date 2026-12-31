/* sh4/game/gamemain/game_pause.c: everything for which the game stands still: the pause menu with the options and the question whether to leave, the
   map, the memos, the item menu; and whatever an event shows meanwhile (GamePauseEnter, see event/event_pause.c).

   GamePlay (game.c) calls GamePauseSet and GamePauseMain in every frame. GamePauseSet looks whether the player asks for one of these. If so,
   pause_enter sets PAUSE_STATUS_NEXT_ENTER, and GamePauseMain takes this frame's picture as the still that is shown behind the pause. In the
   next frame the wished status begins, and gamew.game_mode is GAME_MODE_PAUSE: the camera, the stage and most objects do not run any more.
   pause_exit sets PAUSE_STATUS_EXIT, and the next frame is the game again. The menu is the PC version's own. */
#include "gamemain.h"
#include "game_message.h"
#include "sys_sound.h"
#include "pc_input.h"
#include "game_camera.h"
#include "camera_3ldk_work.h"     /* ORDER: brings an unused cam3_work */
#include "game_misc_item.h"
#include "pc_d3d.h"

typedef enum {
    PAUSE_STATUS_NONE,
    PAUSE_STATUS_NEXT_ENTER = -1,               /* begins with the next frame */
    PAUSE_STATUS_NORMAL = 1,                    /* the game stands still for an event, see GamePauseEnter */
    PAUSE_STATUS_USER,                          /* the pause menu */
    PAUSE_STATUS_MAP,                           /* the map or the memos, see pause_map_mode */
    PAUSE_STATUS_MESSAGE,                       /* not used, FUNC neither */
    PAUSE_STATUS_ITEM,
    PAUSE_STATUS_OPTION,
    PAUSE_STATUS_FUNC,
    PAUSE_STATUS_EXIT,
    PAUSE_STATUS_QUIT                           /* PC only: the question whether to leave the game */
} GamePauseStatus;

static struct {
    int enable;                                 /* 00 1: a pause may begin */
    int status;                                 /* 04 GamePauseStatus */
    int enter_mode;                             /* 08 the status that is to begin; 0: none */
    void (*mfunc)(void);                        /* 0c called every frame of the pause */
} pause_work;
int pcTitleRequest = 0;                         /* PC_TITLE_... Set here when the player wants to leave the game; WinMain does the rest */
static struct {
    unsigned char flag;                         /* 1: it is to open */
    unsigned char menu_id;                      /* the item's place, 0 to 9 */
} force_item_info = { 0 };                      /* Henry has found something new: the item menu opens by itself and shows it */

/* texts of MES_PACK_COMMON: the entries of the menu, and the question whether to leave */
#define MES_PAUSE_CONTINUE 0x7a
#define MES_PAUSE_OPTION   0x7b
#define MES_PAUSE_MAP      0x7c
#define MES_PAUSE_MEMO     0x7d
#define MES_PAUSE_QUIT     0x7e
#define MES_PAUSE_ASK_QUIT 0x7f

/* The entries of the menu, from the top. ORDER: do not rename or move the variables below. */
enum { PAUSE_MENU_CONTINUE, PAUSE_MENU_OPTION, PAUSE_MENU_MAP, PAUSE_MENU_MEMO, PAUSE_MENU_QUIT, PAUSE_MENU_MAX };
static int pause_menu_cursor = 0;               /* PAUSE_MENU_... */
static int pause_map_mode = 0;                  /* PC_PAUSE_MAP or PC_PAUSE_MEMO */
static int pause_map_direct = 0;                /* 1: opened from the play, not from the menu */

/* Should sfSdPause make a sound when the menu opens and closes? The first is 1 since the menu was last there, but 0 after it has led to the map, the
   memos or the question. The second counts only once: for the first pause after the program has started or the player has left a game. */
static int pause_se_flag = 0;
static int pause_se_flag2 = 1;

/* draws one entry of the menu, with its shadow */
static __inline void pcPauseMenuPut(int item, unsigned int color)
{
    static const struct { int item, message; } menu[PAUSE_MENU_MAX] = {
        { PAUSE_MENU_CONTINUE, MES_PAUSE_CONTINUE }, { PAUSE_MENU_OPTION, MES_PAUSE_OPTION }, { PAUSE_MENU_MAP, MES_PAUSE_MAP },
        { PAUSE_MENU_MEMO, MES_PAUSE_MEMO }, { PAUSE_MENU_QUIT, MES_PAUSE_QUIT }
    };
    int message = menu[item].message;
    int y = item * 28 + 126;

    sfMessageSetColor(SF_MES_COLOR_GRAY);                       /* first the shadow */
    MessagePutAlign(MES_PACK_COMMON, message, 0x102, y + 2, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
    sfMessageSetColorDirect(color);
    MessagePutAlign(MES_PACK_COMMON, message, 0x100, y, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
}

/* Draws the menu. The entry under the cursor is bright; the map is dark where there is none. */
// PC 0x004f8a30
static void pcPauseMenuDraw(void)
{
    unsigned int i;

    for (i = 0; i < PAUSE_MENU_MAX; i++) {
        if (i == pause_menu_cursor) pcPauseMenuPut(i, 0x808080);
        else if (i == PAUSE_MENU_MAP && !miscMapCanGo()) pcPauseMenuPut(PAUSE_MENU_MAP, 0x101010);
        else pcPauseMenuPut(i, 0x404040);
    }
}

/* PC only: the first two are for the map screen (misc_map_memo.c), the other two for sfSdPause (sound.c) */
// PC 0x004f8b10
int pcPauseMapMode(void) { return pause_map_mode; }
// PC 0x004f8b20
int pcPauseMapDirect(void) { return pause_map_direct; }
// PC 0x004f8b30
int GamePauseSeFlag(void) { return pause_se_flag; }

// PC 0x004f8b40
int GamePauseSeFlag2(void)
{
    if (pause_se_flag2) {
        pause_se_flag2 = 0;
        return 1;
    }
    return 0;
}

/* Opens the item menu as soon as a pause is allowed, with the cursor on this place, 0 to 9. */
// PC 0x004f8b60
void GamePauseForceItemInfoSet(int menu_id)
{
    if (menu_id >= 0 && menu_id < 10) {
        force_item_info.flag = 1;
        force_item_info.menu_id = menu_id;
    }
}

/* Returns 0 while a pause is forbidden, and while there is one; in the second case it also shows the mouse pointer. */
static __inline int pause_can_enter(void)
{
    if (!pause_work.enable) return 0;
    if (pause_work.enter_mode || pause_work.status) {
        mouseShow();
        return 0;
    }
    return 1;
}

/* mode: PAUSE_STATUS_...; sd_kind: what happens to the sounds, see sfSdPause */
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
static __forceinline void pause_exit(void)
{
    screenFreeSavedWork();
    pcPadRumbleResume();
    sfSdPause(SD_PAUSE_END);
    sfSysEnvSetPauseDraw(0);
    pause_work.status = PAUSE_STATUS_EXIT;
}

static __forceinline void pause_clear(void)
{
    pause_work.status = PAUSE_STATUS_NONE;
    pause_work.enter_mode = 0;
    pause_work.mfunc = 0;
    gamew.event_disable = 0;
    sfSysEnvSetPauseDraw(0);
}

// PC 0x004f8b80
void GamePauseCancel(void) { pause_clear(); }

/* Begins a pause if the player asks for the menu, the map, the memos or the items. Returns 1 then, and also if he asks for a map where there is
   none; nobody uses the result. */
// PC 0x004f8ba0
int GamePauseSet(void)
{
    if (!pause_can_enter()) return 0;
    if (GamePadChkTrg(0, KEY_PAUSE)) {
        pause_enter(PAUSE_STATUS_USER, SD_PAUSE_SILENT);
        GameGuiDispOff();
        return 1;
    }
    if (GamePadChkTrg(0, KEY_MAP)) {
        if (miscMapCanGo()) {
            miscMapMemoInit();
            pause_enter(PAUSE_STATUS_MAP, SD_PAUSE_NO_VOICES);
            pause_map_mode = PC_PAUSE_MAP;
            pause_map_direct = 1;
        } else {
            sfSeSysCallEx(SE_REFUSED);
        }
        return 1;
    }
    if (sfPadGet(0) & GamePadGetWork(PC_KEY_MEMO)) {
        miscMapMemoInit();
        pause_enter(PAUSE_STATUS_MAP, SD_PAUSE_NO_VOICES);
        pause_map_mode = PC_PAUSE_MEMO;
        pause_map_direct = 1;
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

// PC 0x004f8d90
void GamePauseEnable(void) { pause_work.enable = 1; }
// PC 0x004f8da0
void GamePauseDisable(void) { pause_work.enable = 0; }
// PC 0x004f8db0
int GamePauseIsPausing(void) { return pause_work.status > 0; }
/* Returns 1 while a pause has been asked for and not yet begun: one frame, or two if an event asks, because GamePauseMain has run by then. */
// PC 0x004f8dc0
int GamePauseShiftNextLoop(void) { return pause_work.enter_mode != 0; }

/* For events: stops the game, until GamePauseExit lets it go on. Returns 0 if that is not possible now. */
// PC 0x004f8dd0
int GamePauseEnter(void)
{
    if (!pause_can_enter()) return 0;
    pause_enter(PAUSE_STATUS_NORMAL, SD_PAUSE_NO_VOICES);
    GameGuiDispOff();
    return 1;
}

/* func is called in every frame of the pause. Returns 0 if there is no pause. */
// PC 0x004f8e40
int GamePauseSetExecuteFunc(void (*func)(void))
{
    if (pause_work.status) {
        pause_work.mfunc = func;
        return 1;
    }
    return 0;
}

// PC 0x004f8e60
int GamePauseExit(void)
{
    pause_exit();
    return 1;
}

/* A frame of the menu. The right mouse button or "cancel" closes it, the left one or "enter" takes the entry; wheel, directions and pointer move the
   cursor. */
// PC 0x004f8e90
static void pcPauseMenuExec(void)
{
    unsigned int rep;

    sfPadGetForMenu(0);
    sfPadGetTriggerForMenu(0);
    rep = GamePadGetRepForMenu(0);
    pause_se_flag = 1;
    if (mouseRightPressed() || GamePadChkTrg(0, KEY_CANCEL)) {
        pause_exit();
        return;
    }
    if (mouseLeftPressed() || GamePadChkTrg(0, PC_KEY_ENTER)) {
        switch (pause_menu_cursor) {
        case PAUSE_MENU_CONTINUE:
            pause_exit();
            break;
        case PAUSE_MENU_OPTION:
            sfSeSysCallEx(SE_PAUSE);
            pause_work.status = PAUSE_STATUS_OPTION;
            miscOptionStepInit();
            GameGuiDispOff();
            break;
        case PAUSE_MENU_MAP:
            if (miscMapCanGo()) {
                miscMapMemoInit();
                pause_map_mode = PC_PAUSE_MAP;
                pause_se_flag = 0;
                pause_map_direct = 0;
                pause_work.status = PAUSE_STATUS_MAP;
            } else {
                sfSeSysCallEx(SE_REFUSED);
            }
            break;
        case PAUSE_MENU_MEMO:
            miscMapMemoInit();
            pause_se_flag = 0;
            pause_map_direct = 0;
            pause_work.status = PAUSE_STATUS_MAP;
            pause_map_mode = PC_PAUSE_MEMO;
            break;
        case PAUSE_MENU_QUIT:
            sfSeSysCallEx(SE_PAUSE);
            pause_se_flag = 0;
            pause_work.status = PAUSE_STATUS_QUIT;
            MessageSubtitlesPut(MES_PACK_COMMON, MES_PAUSE_ASK_QUIT);
            break;
        }
        return;
    }
    if (mouseWheelUp() || mouseWheelDown() || (rep & (SF_PAD_UP | SF_PAD_DOWN))) {
        if (mouseWheelUp() || (rep & SF_PAD_UP)) {
            if (pause_menu_cursor > 0) {
                pause_menu_cursor--;
                sfSeSysCallEx(SE_SELECT);
            }
        } else if (mouseWheelDown() || (rep & SF_PAD_DOWN)) {
            if (pause_menu_cursor < PAUSE_MENU_MAX - 1) {
                pause_menu_cursor++;
                sfSeSysCallEx(SE_SELECT);
            }
        }
        return;
    }
    if (mouseMoved()) {
        _sfMenuObjRect part;
        int old = pause_menu_cursor;
        int now = pause_menu_cursor;
        int i;
        part.x = 0;
        part.y = 134;                           /* the first entry */
        part.w = 512;
        part.h = 16;
        for (i = 0; i < PAUSE_MENU_MAX; i++) {
            if (mouseInArea(&part)) now = i;
            part.y += 28;
        }
        if (now != old) {
            sfSeSysCallEx(SE_SELECT);
            pause_menu_cursor = now;
        }
    }
}

/* a frame of the pause, if there is one */
// PC 0x004f9110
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
        pause_clear();
        GameSetModePlay();
        GameGuiDispOn();
        miscItemmenuUpdate();
        miscCursorUpdate();
        break;
    case PAUSE_STATUS_QUIT:
        if (GamePadChkTrg(0, KEY_CANCEL)) {     /* only the sound: the question itself takes it as "no" (message_handle.c) */
            sfSeSysCallEx(SE_CANCEL);
        } else if (MessageStatusCheck() == MES_STATUS_SELECT_END) {
            if (MessageNowSelect() == MES_ANSWER_NO) {
                pause_work.status = PAUSE_STATUS_USER;
            } else {
                if (!pcTitleRequest) pcTitleRequest = PC_TITLE_ASKED;
                pause_se_flag2 = 1;
            }
        }
        break;
    case PAUSE_STATUS_USER:
        pcPauseMenuExec();
        pcPauseMenuDraw();
        break;
    case PAUSE_STATUS_MAP:
        if (miscMapMemoMain()) {
            if (pause_map_direct) pause_exit();
            else pause_work.status = PAUSE_STATUS_USER;
        }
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
        if (miscOptionMain(OPTION_FROM_PAUSE)) pause_work.status = PAUSE_STATUS_USER;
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
