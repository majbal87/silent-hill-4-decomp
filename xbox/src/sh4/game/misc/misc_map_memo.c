/* sh4/game/misc/misc_map_memo.c: the frame around two screens of the pause, the map (misc_map.c) and the memos (misc_memo.c). The game fades to
   black, the screen runs until it says that it is closed, and the game fades in again. game_pause.c calls miscMapMemoInit once and then
   miscMapMemoMain in every frame.

   The player goes from the map to the memos and back with one key (the PC version has a key for each, and shuts that way). The miscStep
   functions, which count steps inside steps, are used by other menus too. */
#include "game_misc.h"
#include "game_misc_map.h"
#include "sys_sound.h"

#define STEP_DEPTH 15
#define FADE_SPEED 0x10
enum { MODE_MAP, MODE_MEMO };

/* the steps of miscMapMemoMain */
#define SCREEN_STEP_INIT     0                  /* chooses one of the two and prepares it */
#define SCREEN_STEP_FADE_OUT 1
#define SCREEN_STEP_RUN      2
#define SCREEN_STEP_FADE_IN  3

/* In the second half of the game the map or the memo page is pulled out of shape while it closes: a net of 8 points and 10 triangles, from src to
   dst. The numbers are parts of the screen's width and height. */
static sgVec4 src[8] = {
    { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 0.4f, 0.2f }, { 0.65f, 0.35f }, { 0.25f, 0.55f }, { 0.55f, 0.6f }, { 0.0f, 1.0f }, { 1.0f, 1.0f },
};
static sgVec4 dst[8] = {
    { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 0.55f, 0.1f }, { 0.85f, 0.5f }, { 0.1f, 0.7f }, { 0.75f, 0.85f }, { 0.0f, 1.0f }, { 1.0f, 1.0f },
};
static unsigned int tri_index[30] = { 0, 1, 2, 1, 3, 2, 0, 2, 4, 0, 4, 6, 1, 7, 3, 2, 5, 4, 2, 3, 5, 3, 7, 5, 4, 5, 6, 5, 7, 6 };
static sfMorph morph;
static struct { int level; int step[STEP_DEPTH]; } local_step_work;
static int misc_map_memo_mode = 0;
static int fade_depth = 0;

static void miscMapMemoMorphConstruct(void);

// XBOX 0x00120000 PC 0x0051e690
void miscStepInit(void) { memset(&local_step_work, 0, sizeof(local_step_work)); }
// XBOX 0x00120020 PC 0x0051e6b0
void miscStepPush(void) { local_step_work.level++; }
// XBOX 0x00120030 PC 0x0051e6c0
void miscStepPop(void) { local_step_work.level--; }
// XBOX 0x00120040 PC 0x0051e6d0
int miscStepGet(void) { return local_step_work.step[local_step_work.level]; }

/* The steps of all levels below this one begin again at 0. */
// XBOX 0x00120050 PC 0x0051e6e0
void miscStepSet(int step)
{
    int i;
    local_step_work.step[local_step_work.level] = step;
    for (i = local_step_work.level + 1; i < STEP_DEPTH; i++) local_step_work.step[i] = 0;
}

// XBOX 0x00120080 PC 0x0051e710
void miscStepUp(void) { miscStepSet(miscStepGet() + 1); }

/* Makes the screen darker by d_depth, or brighter if that is negative. Returns how dark it is now, 0 to FADE_MAX (black). */
// XBOX 0x001200b0 PC 0x0051e740
int miscMMFade(int d_depth)
{
    fade_depth += d_depth;
    if (fade_depth <= 0) fade_depth = 0;
    else if (fade_depth >= FADE_MAX) fade_depth = FADE_MAX;
    return fade_depth;
}

int miscMMFadeGet(void) { return fade_depth; }

/* The alpha for text, from 1 when the screen is bright to 0 when it is black. Text is drawn after the darkness (GameExecPostdrawOt) and must fade
   by itself. */
// XBOX 0x001200e0 PC 0x0051e770
float miscMMFadeStrAlphaRatioGet(void) { return itof(FADE_MAX - miscMMFadeGet()) / FADE_MAX; }
// XBOX 0x00120110 PC 0x0051e790
void miscMapMemoModeReset(void) { misc_map_memo_mode = MODE_MAP; }
/* pcMapMemoSwitchEnabled (PC 0x0051e7a0) and its variable pc_switch_enable are not in the Xbox program: miscMapMemoModeReset (0x120110) is
   followed at once by miscMapMemoMain (0x120120), and the map and the scrapbook change to each other without asking (misc_map.c, misc_memo.c). */

// XBOX 0x00120450 PC 0x0051eaf0
void miscMapMemoInit(void)
{
    miscStepInit();
    fade_depth = 0;
    miscMapMemoMorphConstruct();
    miscMapForceRecordPlayerPos();
}

/* One frame of the map or the memos. Returns 1 when they are closed and the game is bright again. */
// XBOX 0x00120120 PC 0x0051e7b0
int miscMapMemoMain(void)
{
    static void (*init[2])(void) = { miscMapStepInit, miscMemoInit };
    static int (*func[2])(void) = { miscMapMain, miscMemoMain };
    int rtv = 0;

    miscStepPush();
    switch (miscStepGet()) {
    case SCREEN_STEP_INIT:                      /* which of the two: the one shown last (at a stage's start the map), or the memos if there is no map */
        switch (gamew.stage) {
        case GAME_STAGE_3LDK:
        case GAME_STAGE_LAST:
        case GAME_STAGE_TUNNEL:
        case GAME_STAGE_SPIRAL:
        case GAME_STAGE_TEST:
            misc_map_memo_mode = MODE_MEMO;     /* there is no map */
            break;
        case GAME_STAGE_PAST_HOME:
            /* no part of a map shows these two */
            if (gamew.scene == SCENE_CM21_OLD_ROOM_302 || gamew.scene == 25) misc_map_memo_mode = MODE_MEMO;
            break;
        }
        init[misc_map_memo_mode]();
        GameGuiDispOff();
        switch (misc_map_memo_mode) {
        case MODE_MAP:
            sfSeSysCallEx(SE_MAP_OPEN);
            break;
        case MODE_MEMO:
            sfSeSysCallEx(SE_MEMO_OPEN);
            break;
        }
        miscStepUp();
    /* fall through */
    case SCREEN_STEP_FADE_OUT:                  /* the game fades to black */
        if (miscMMFade(FADE_SPEED) == FADE_MAX) miscStepSet(SCREEN_STEP_RUN);
        break;
    case SCREEN_STEP_RUN:                       /* the screen runs; it does its own fading */
        switch (func[misc_map_memo_mode]()) {
        case MAP_MEMO_TO_MAP:                   /* from the memos to the map */
            misc_map_memo_mode = MODE_MAP;
            init[MODE_MAP]();
            break;
        case MAP_MEMO_TO_MEMO:                  /* from the map to the memos */
            misc_map_memo_mode = MODE_MEMO;
            init[MODE_MEMO]();
            break;
        case MAP_MEMO_CLOSED:
            miscStepSet(SCREEN_STEP_FADE_IN);
            break;
        }
        break;
    case SCREEN_STEP_FADE_IN:                   /* the game fades in */
        if (miscMMFade(-FADE_SPEED) == 0) {
            miscMapRecordPlayerPosForceInit();
            GameGuiDispOn();
            rtv = 1;
        }
        break;
    }
    miscStepPop();
    sfFilterAutoFadeSetCurrent(miscMMFadeGet());
    return rtv;
}

/* fast at first, then slower.
   MATCH: `r - 1.0f` written out twice; with 1 taken off r first and `1.0f - r * r` 17 bytes differ. */
// XBOX 0x00120290 PC 0x0051e950
static float get_ratio(int cnt, int max)
{
    float r;
    if (cnt < 0) return 0.0f;
    if (cnt > max) return 1.0f;
    r = itof(cnt) / itof(max);
    return 1.0f - (r - 1.0f) * (r - 1.0f);
}

// XBOX 0x00120300 PC 0x0051e990
static void miscMapMemoMorphConstruct(void)
{
    sfMorphConstruct(&morph);
    sfMorphSetRateFunc(&morph, get_ratio);
    sfMorphSetMorphTime(&morph, 16);
    sfMorphSetIndices(&morph, tri_index, 30);
    sfMorphSetColor(&morph, 0x80, 0x80, 0x80);
    sfMorphSetXYWH(&morph, 0, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    sfMorphSetUV(&morph, 0, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    sfMorphSetSrcVertices(&morph, src, 8);
    sfMorphSetXYWH(&morph, 1, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    sfMorphSetUV(&morph, 1, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    sfMorphSetDstVertices(&morph, dst, 8);
}

/* Draws the screen as it is so far through the net, one frame further each time. */
// XBOX 0x00120440 PC 0x0051eae0
int miscMapMemoMorphDraw(void) { return sfMorphFilter(&morph); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
