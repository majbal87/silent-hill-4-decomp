/* sh4/game/gamemain/game_3ldk.c: the course of a stage that is seen through Henry's eyes: his flat ("3LDK") and the tunnel behind the hole.
   The other stages have the same thing in game_anotherworld.c. Game3ldkMain runs in every frame of such a stage, one step of g3ldk_funcs after the
   other: the stage begins; for each scene it is set up, its files are read, its map and objects are made, it is played, it ends; the stage ends.

   Also here: what depends on how far the story is: the time of day in the flat, and which of the demos behind the peepholes come. */
#include "gamemain.h"
#include "sys_sound.h"
#include "sys_storage.h"
#include "sf_filter.h"
#include "game_camera.h"
#include "ev_3ldk0.h"
#include "pc_settings.h"

static void g3ldkInit(void);
static void g3ldkSceneInit(void);
static void g3ldkLoad(void);
static void g3ldkSceneSet(void);
static void g3ldkStageMain(void);
static void g3ldkSceneEnd(void);
static void g3ldkEnd(void);

/* The time of day in the flat, from the end of the story back to its beginning: the first row whose event flag is set counts; flag 0: always. */
static struct { int time, flag; } time_table[8] = {
    { GAME_3LDK_TIME_NIGHT, 2060 },             /* event 222 sets it, but the game has no such event: never set */
    { GAME_3LDK_TIME_NIGHT, EVENT_LAST_CHAMBER_LEFT },
    { GAME_3LDK_TIME_NIGHT, EVENT_RADIO_NOISE_ONLY },
    { GAME_3LDK_TIME_NIGHT, EVENT_LATTER_HALF },
    { GAME_3LDK_TIME_EVENING, EVENT_MZ_LAST_DEMO_OVER },
    { GAME_3LDK_TIME_DAYTIME, EVENT_FURNITURE_STRAIGHT },
    { GAME_3LDK_TIME_DAYTIME, EVENT_AFTER_PROLOGUE },
    { GAME_3LDK_TIME_NIGHT, 0 }
};

#define G3LDK_STEP_SCENE_INIT 1                 /* the step of g3ldkSceneInit: its place in g3ldk_funcs */
/* the steps of g3ldkLoad */
#define G3LDK_LOAD_START   0
#define G3LDK_LOAD_WAIT    1
#define G3LDK_LOAD_PRELOAD 2
#define G3LDK_LOAD_FADE    3                    /* until the picture is dark */
/* the steps of g3ldkSceneEnd */
#define G3LDK_END_FADE_START 0
#define G3LDK_END_FADE_WAIT  1
#define G3LDK_END_CLEAR      2
#define G3LDK_END_FILE_WAIT  3                  /* until nothing is being read any more */
static void (*g3ldk_funcs[8])(void) = { g3ldkInit, g3ldkSceneInit, g3ldkLoad, g3ldkSceneSet, g3ldkStageMain, g3ldkSceneEnd, g3ldkEnd, 0 };

/* Returns how far the story is, for what is to be seen through the hole in the wall: PEEP_LEVEL_... */
// PC 0x004efc90
int ev_3ldk_get_peep_level(void)
{
    int rtv = PEEP_LEVEL_START;
    if (EVENT_FLAG_CHECK(EVENT_BD_FIRST_DEMO_OVER)) rtv = PEEP_LEVEL_BUILDING;
    else if (EVENT_FLAG_CHECK(EVENT_MZ_FIRST_DEMO_OVER)) rtv = PEEP_LEVEL_WATER;
    return rtv;
}

/* A new game: what was seen last through the two peepholes: nobody (see ev_3ldk0_peep.c and ev_3ldk0_peepdoor.c). A new game has no event flags, so
   it is always one of the first two types. */
// PC 0x004efcc0
void Peep3ldkInit(void)
{
    gamew.pre_demo_index = EIL_DEMO_NOBODY;
    gamew.eil_interval = 0;
    switch (ev_3ldk_get_peep_level()) {
    case PEEP_LEVEL_START:
    case PEEP_LEVEL_WATER:
        if (sgMathRandI() & 1) gamew.pre_demo_type = EIL_DEMO_TYPE_CHANGABLE_UNDRESS;
        else gamew.pre_demo_type = EIL_DEMO_TYPE_SINGLE_UNDRESS;
        break;
    case PEEP_LEVEL_BUILDING:
        gamew.pre_demo_type = EIL_DEMO_TYPE_SINGLE_DRESSUP;
        break;
    }
    gamew.pre_door_demo_no = 0;
    gamew.door_interval = 0;
}

/* empty in the prototype too */
// PC 0x00401000
void Peep3ldkExec(void) {}

/* returns GAME_3LDK_TIME_... */
// PC 0x004efd20
int GameGet3LDKTime(void)
{
    int i;

    for (i = 0; ; i++) {
        if (time_table[i].flag == 0) return time_table[i].time;
        if (EVENT_FLAG_CHECK(time_table[i].flag)) return time_table[i].time;
    }
}

/* ---------------------------------------------------------------- the steps of a stage */

/* The stage begins. He puts his weapon away. What enemies dropped and he left lying goes into the list of lost items (game_get_item.c), and things
   that he shall have as a help or a prize are put into the flat. */
// PC 0x004efd70
static void g3ldkInit(void)
{
    GameCommonStageInit();
    if (gamew.stage == GAME_STAGE_3LDK) {
        ev_3ldk0_stage_init();
        GameSetContinue();
    }
    miscItemmenuEquipWeapon(-1);
    GameGetItemReplaceLostItem();
    GameHelpClumsyItemCheck();
    GameHelpClumsyItemSet();
    GamePrize3LDKItemSet();

    /* once he has been in the apartments, the knocking of event 2203 does not come back */
    if (EVENT_FLAG_CHECK(EVENT_IE_FIRST_DEMO_OVER)) {
        if (EVENT_FLAG_CHECK(EVENT_KNOCK_BEGUN)) event_flag.flag[EVENT_KNOCK_STOPPED / 8] |= 1 << (EVENT_KNOCK_STOPPED & 7);
    }
    sfStepUp();
}

// PC 0x004efdd0
static void g3ldkSceneInit(void)
{
    GameCommonSceneInit();
    if (gamew.stage == GAME_STAGE_3LDK) GroupErodeCrack3LDK_SceneInit();
    sfStepUp();
}

// PC 0x004efdf0
static void g3ldkLoad(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case G3LDK_LOAD_START:
        NowLoadingByObj();
        GameFileLoadScene(gamew.stage, gamew.scene);
        sfStepUp();
        break;
    case G3LDK_LOAD_WAIT:
        if (!sfFileWait(1)) break;
        sfStepUp();
        /* fall through */
    case G3LDK_LOAD_PRELOAD:
        pcGameFilePreloadScene(gamew.stage, gamew.scene);
        NowLoadingKill();
        sfStepUp();
        /* fall through */
    case G3LDK_LOAD_FADE:
        if (!sfFilterAutoFadeCheckEnd()) break;
        sfStepPop();
        sfStepUp();
        return;
    }
    sfStepPop();
}

// PC 0x004efe80
static void g3ldkSceneSet(void)
{
    GameCommonSceneSet();
    sdInitAfterSceneChange();
    sfStepUp();
    if (pcSavedPlaceWaits) {                    /* never: nothing sets it (src/pc/main.c) */
        pcSavedPlaceWaits = 0;
        pcRestoreSavedPlace();
    }
}

/* until something sets the next scene, or the game is over */
// PC 0x004efeb0
static void g3ldkStageMain(void)
{
    GameCommonSceneMain();
    if (gamew.stage == GAME_STAGE_3LDK) ev_3ldk0_stage_main();
    if (gamew.next_scene) {
        sfStepUp();
    } else if (gamew.gameover) {
        gamew.prev_scene = gamew.scene;
        gamew.next_scene = 0;
        sfStepUp();
    }
}

/* The picture goes dark, then all that belongs to the scene is taken away. */
// PC 0x004efef0
static void g3ldkSceneEnd(void)
{
    static int fade_timer;

    sfStepPush();
    switch (sfStepGet()) {
    case G3LDK_END_FADE_START:
        GamePauseDisable();
        sfFilterAutoFadeSetTarget(FADE_MAX, 16);
        fade_timer = 0;
        sdInitBeforeSceneChange();
        sfStepUp();
        break;
    case G3LDK_END_FADE_WAIT:
        if (fade_timer++ < 16) break;
        sfStepUp();
        break;
    case G3LDK_END_CLEAR:
        Camera3ldkEventSceneEnd();
        GameCommonSceneEnd();
        sfStepUp();
        /* fall through */
    case G3LDK_END_FILE_WAIT:
        if (!sfFileWait(1)) break;
        sfStepPop();
        if (gamew.gameover) sfStepUp();
        else if (!gamew.next_stage) sfStepSet(G3LDK_STEP_SCENE_INIT);           /* the next scene of the same stage */
        else sfStepUp();
        return;
    }
    sfStepPop();
}

// PC 0x004effb0
static void g3ldkEnd(void)
{
    GameCommonStageEnd();
    if (gamew.stage == GAME_STAGE_3LDK) ev_3ldk0_stage_end();
    sfStepUp();
}

// PC 0x004effd0
void Game3ldkMain(void)
{
    int step;
    void (*func)(void);

    sfStepPush();
    step = sfStepGet();
    func = g3ldk_funcs[step];
    if (!func) GameStageSetEndStep();
    else func();
    sfStepPop();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
