/* sh4/game/gamemain/game.c: a frame of the game. MainStep (common/step.c) calls GameMain, which runs one of GameStart, GamePlay and GameOver. GamePlay
   goes through the list of functions of the present mode: play, demo or pause (GameSetModePlay and its neighbors choose it). What happens in the
   scene comes from GameStageExecute, which leads to game_stage.c and from there to game_3ldk.c or game_anotherworld.c; it is only in the list for play.
   GameExecPostdrawOt comes after MainStep: what lies over the 3D picture.

   Here is also gamew, the state of the running game, and what clears it: see _GAME_WORK in gamemain.h. */
#include "gamemain.h"
#include "game_effect.h"
#include "game_event.h"
#include "game_filter.h"
#include "pc_settings.h"
#include "sg_dma.h"
#include "sg_terender.h"
#include "sys_sound.h"

int pcDrawBeltRequest = 0;                          /* 1: the letterbox bars are to be drawn in this frame although no demo asks for them */
static MzStageRotInfo water_stage_rot_info = { 0 };     /* how the floors of the water prison are turned */
int pcAfterShadowRender = 0;                        /* 1 while the things are drawn that come after the shadows */
unsigned char pcNoEffects = 0;                      /* 1 leaves out candle flames, blood pools, blood on the floor, the curse on Eileen's skin, two
                                                       refrigerators, a lift's door, the building's lift and the cell behind a peephole of the
                                                       water prison. On the Xbox GameExecPostShadowRender sets it while it draws the objects and
                                                       characters a second time; on the PC nothing sets it */
_GAME_WORK gamew;

static void GameExecPreObjExec(void);
static void GameExecPostObjExec(void);
static void GameExecPreObjRender(void);
static void GameDemoPreObjRender(void);
static void GameExecPostObjRender(void);
static void GameExecPreShadowRender(void);
static void GameDemoPreShadowRender(void);
static void GameExecPostShadowRender(void);
static void GameDemoPostShadowRender(void);
static void GameCameraExecute(void);
static void GameDemoCameraExecute(void);
static void GameStageExecute(void);
static void GamePlayObjsExecute(void);
static void GameDemoObjsExecute(void);
static void GamePauseObjsExecute(void);
static void GamePlayObjsRender(void);
static void GameDemoObjsRender(void);
static void GameExecPost3DRender(void);
static void GameDemoPost3DRender(void);
static void GameStart(void);
static void GamePlay(void);
static void GameOver(void);

/* ---------------------------------------------------------------- the lists of a frame

   Play: the camera, the stage's own steps, the map; the objects run and are drawn; the shadows; then what must come after the shadows: effects, fog,
   what one can see through. A demo has no stage steps, and runs only its own objects and those that always run. In a pause a still of the last frame
   is shown (sys/env/raster.c). */

/* the steps of GameMain: places in game_func. The last one, the 0 behind them, goes back to StepGame (common/step.c) */
#define GAME_FUNC_PLAY 1
#define GAME_FUNC_OVER 2
static void (*game_func[])(void) = { GameStart, GamePlay, GameOver, 0 };
/* the steps of GameOver */
#define GAME_OVER_STEP_INIT   0
#define GAME_OVER_STEP_SHOW   1                 /* "game over"; then back to the title */
#define GAME_OVER_STEP_RESULT 2
#define GAME_OVER_STEP_SAVE   3                 /* then back to the title */
static void (*game_play_flow[])(void) = {
    GameCameraExecute, GameStageExecute, GameCommonMapDraw, GameExecPreObjExec, GamePlayObjsExecute, GameExecPostObjExec, GamePadVibeDrive,
    GameExecPreObjRender, GamePlayObjsRender, GameExecPostObjRender, GameExecPreShadowRender, GameObjRenderCharactersShadow,
    GameExecPostShadowRender, GameCommonMapDrawSortPart, GameExecPost3DRender, 0
};
static void (*game_demo_flow[])(void) = {
    GameDemoCameraExecute, GameExecPreObjExec, GameDemoObjsExecute, GameExecPostObjExec, GameCommonMapDraw,
    GameDemoPreObjRender, GameDemoObjsRender, GameExecPostObjRender, GameDemoPreShadowRender, GameObjRenderCharactersShadowDemo,
    GameDemoPostShadowRender, GameCommonMapDrawSortPart, GameDemoPost3DRender, 0
};
static void (*game_pause_flow[])(void) = { GameExecPreObjExec, GamePauseObjsExecute, GameExecPostObjExec, 0 };
static void (**game_flow[])(void) = { game_play_flow, game_demo_flow, game_pause_flow };        /* by gamew.game_mode */

// XBOX 0x000f2260 PC 0x004ef410
void GameClearMzStageRotInfo(void) { memset(&water_stage_rot_info, 0, sizeof(water_stage_rot_info)); }
// XBOX 0x000f2280 PC 0x004ef430
MzStageRotInfo *GameGetMzStageRotInfo(void) { return &water_stage_rot_info; }
// XBOX 0x000f2290 PC 0x004ef440
void GameSaveMzRotInfo(void *dst) { memcpy(dst, &water_stage_rot_info, sizeof(water_stage_rot_info)); }
// XBOX 0x000f22c0 PC 0x004ef470
void GameLoadMzRotInfo(void *src) { memcpy(&water_stage_rot_info, src, sizeof(water_stage_rot_info)); }

/* ---------------------------------------------------------------- gamew is cleared, from the mark to work_end

   Each part of it holds the top of the stack memory of its time (warm: since the program's start or the last soft reset, game, stage, scene). What was
   allocated after that is given back when the next one begins. */

#define GAME_WORK_SIZE(from, to) ((char *)gamew.to - (char *)gamew.from)

// XBOX 0x000f22f0 PC 0x004ef4a0
void GameWorkInitCold(void) { sgQzero(gamew.init_at_cold, GAME_WORK_SIZE(init_at_cold, work_end)); }

// XBOX 0x000f2310 PC 0x004ef4c0
void GameWorkInitWarm(void)
{
    _GAME_WORK *w = &gamew;
    if (w->warm_memory_top) sfMemoryStackFree(w->warm_memory_top);
    sgQzero(w->init_at_warm, GAME_WORK_SIZE(init_at_warm, work_end));
    w->level = ACTION_LEVEL_NORMAL;
    w->warm_memory_top = sfMemoryStackAlloc(0);
}

// XBOX 0x000f2350 PC 0x004ef500
void GameWorkInitGame(void)
{
    _GAME_WORK *w = &gamew;

    if (w->game_memory_top) sfMemoryStackFree(w->game_memory_top);
    sgQzero(w->init_at_game, GAME_WORK_SIZE(init_at_game, work_end));
    w->game_memory_top = sfMemoryStackAlloc(0);
    sgMatrixCopy(w->current_camera_mtx, sg_matrix_unit);
    sgMatrixCopy(w->next_camera_mtx, sg_matrix_unit);
    w->game_view_angle = RAD(30.0f);
    sgVectorCopy(w->map_offset, sg_vector_unit_w);
    w->next_flags = 0;
    w->player_pos = 0;
    w->open_door_sn = -1;
    w->open_door_dn = -1;
    w->close_door_se_reserve = 0;
}

/* stage_data_save: the last stage was the tunnel, in which the files of the next stage have been read already (game_tunnel.c). They must stay:
   sfMemoryStackSaveFree moves them out of the way instead of giving them back. */
// XBOX 0x000f23f0 PC 0x004ef5b0
void GameWorkInitStage(void)
{
    _GAME_WORK *w = &gamew;

    if (w->stage_memory_top) {
        if (w->stage_data_save) sfMemoryStackSaveFree(w->stage_memory_top);
        else sfMemoryStackFree(w->stage_memory_top);
    }
    sgQzero(w->init_at_stage, GAME_WORK_SIZE(init_at_stage, work_end));
    w->stage_memory_top = sfMemoryStackAlloc(0);
}

/* What GameFileReadAhead has read already for the next scene stays. */
// XBOX 0x000f2430 PC 0x004ef5f0
void GameWorkInitScene(void)
{
    _GAME_WORK *w = &gamew;
    if (w->scene_memory_top && !w->stage_data_save) sfMemoryStackSaveFree(w->scene_memory_top);
    sgQzero(w->init_at_scene, GAME_WORK_SIZE(init_at_scene, work_end));
    w->scene_memory_top = sfMemoryStackAlloc(0);
    w->shadow_density = -1;                     /* below 0: as the scene's lights say; see GameExecPreShadowRender */
}

/* in every frame */
static __inline void GameWorkInitLoop(void) { sgQzero(gamew.init_at_loop, GAME_WORK_SIZE(init_at_loop, work_end)); }

/* ---------------------------------------------------------------- the functions of the lists */

// XBOX 0x000f2480 PC 0x004ef640
static void GameExecPreObjExec(void)
{
    EnemyExecute();
    EventPreObjExec();
    DemoPlayFlagSet(0);
}

// XBOX 0x000f24a0 PC 0x004ef660
static void GameExecPostObjExec(void)
{
    EnemyExecuteAfter();
    EventPostObjExec();
    GamePlayEventConflictSolveAndExecute();
}

// XBOX 0x000f24b0 PC 0x004ef670
static void GameExecPreObjRender(void)
{
    sgEMRenderDrawVU1PartWait();
    GameMultimapDraw();
    sgTexManageTextureReset();
    EnemyDrawPre();
    EventPreObjRender();
    sgTERenderStateResetGS_FBA(0);
}

// XBOX 0x000f24e0 PC 0x004ef6a0
static void GameDemoPreObjRender(void)
{
    sgEMRenderDrawVU1PartWait();
    GameMultimapDraw();
    EnemyDrawPre();
    EventPreObjRender();
    sfSysEnvClearDrawBufferAlpha();
    sgTERenderStateSetGS_FBA(1);
}

// XBOX 0x000f2510 PC 0x004ef6d0
static void GameExecPostObjRender(void)
{
    EnemyDrawPost();
    EventPostObjRender();
    sgTERenderStateResetGS_FBA();
}

// XBOX 0x000f2520 PC 0x004ef6f0
static void GameExecPreShadowRender(void)
{
    unsigned char val;                          /* how dark the shadows are to be. Without effect (ShadowDraw in sf_shadow.c) */

    sgSVRenderStateSetAutoVolumePushIn(1);
    if (gamew.shadow_density >= 0) val = gamew.shadow_density;
    else val = sfLightGetShadowDensity();
    if (val > 96) val = 48;                     /* more than 96 is not taken: then it is the usual 48 */
    sfShadowSetDensity(val);
    sfShadowSetDrawEnv(1);
}

// XBOX 0x000f2560 PC 0x004ef730
static void GameDemoPreShadowRender(void)
{
    sgSVRenderStateSetVolumePushIn(2.0f);
    sfShadowSetDensity(DemoGetShadowPow());
    sfShadowSetDrawEnv(1);
}

/* The Xbox draws the objects and characters in two passes: before the shadows the parts of Model3DrawVu1Parts (GamePlayObjsRender), here after the
   shadows and the effects the parts of Model3DrawVu0Parts, with pcNoEffects (see above) and pcAfterShadowRender set meanwhile (with that one no
   shadow volume is made: sgSVRenderDrawVolumeVU1).
   The PC draws every model whole in one pass and calls GameObjRenderAfterShadow here instead, which the Xbox program does not have. */
// XBOX 0x000f2580 PC 0x004ef760
static void GameExecPostShadowRender(void)
{
    sfShadowReflectResult();
    pcAfterShadowRender = 1;
    GameObjEffectRender();
    pcNoEffects = 1;
    model3_draw_parts = MODEL3_DRAW_VU0_PARTS;
    GameObjRenderCharacters();
    GameObjRender();
    pcNoEffects = 0;
    pcAfterShadowRender = 0;
    model3_draw_parts = MODEL3_DRAW_ALL_PARTS;
    GameObjFogRender();
}

// XBOX 0x000f25d0 PC 0x004ef790
static void GameDemoPostShadowRender(void)
{
    sfShadowReflectResultDistAlphaRefer(0.8f);
    pcAfterShadowRender = 1;
    GameObjEffectRenderDemo();
    pcAfterShadowRender = 0;
}

/* The camera calculated in one frame (next_camera_mtx) is used in the next one. */
// XBOX 0x000f2600 PC 0x004ef7c0
static void GameCameraExecute(void)
{
    sgMatrixCopy(gamew.current_camera_mtx, gamew.next_camera_mtx);
    sfCameraSetViewWorldMatrix(gamew.current_camera_mtx);
    sfCameraSetViewAngle(gamew.game_view_angle);
    sfCameraUpdate();
}

/* This still sets the demo's camera as the frame before left it. DemoCameraUpdate (game_demo.c) sets the new one later in the same frame, but not
   for the peepholes, which have a camera of their own. DemoCameraViewAngle returns degrees. */
// XBOX 0x000f2630 PC 0x004ef7f0
static void GameDemoCameraExecute(void)
{
    DemoCamera demo_camera;

    DemoCameraCurrentFrame(&demo_camera);
    sgMatrixCopy(gamew.next_camera_mtx, demo_camera.view_world);
    if (DemoPlayFlag()) demo_camera.view_angle = DemoCameraViewAngle() * 0.017453292f;
    if (demo_camera.view_angle > 0.0f) sfCameraSetViewAngle(demo_camera.view_angle);
    sgMatrixCopy(gamew.current_camera_mtx, gamew.next_camera_mtx);
    sfCameraSetViewWorldMatrix(gamew.current_camera_mtx);
    sfCameraUpdate();
}

// XBOX 0x000f26b0 PC 0x004ef870
static void GameStageExecute(void)
{
    sfLightReflectSceneLight();
    GameStageMain();
    GameGuiExec();
}

// XBOX 0x000f26c0 PC 0x004ef880
static void GamePlayObjsExecute(void)
{
    sfObjExec(GAME_THREAD_4);
    sfObjExec(GAME_THREAD_PLAYER);
    sfObjExec(GAME_THREAD_ENEMY);
    sfObjExec(GAME_THREAD_ETC);
    sfObjExec(GAME_THREAD_ALWAYS);
    PlayerRotNormalize();
    miscGaugeValSet(playerw[0].life);
}

/* The event that plays the demo is one of these objects. If it has just ended the demo, the demo's objects are taken away. */
// XBOX 0x000f2700 PC 0x004ef8c0
static void GameDemoObjsExecute(void)
{
    sfObjExec(GAME_THREAD_DEMO);
    sfObjExec(GAME_THREAD_ALWAYS);
    if (gamew.game_mode != GAME_MODE_DEMO) GameObjDestructSpecifiedThread(GAME_THREAD_DEMO);
}

// XBOX 0x000f2730 PC 0x004ef8f0
static void GamePauseObjsExecute(void) { sfObjExec(GAME_THREAD_ALWAYS); }

// XBOX 0x000f2740 PC 0x004ef900
static void GamePlayObjsRender(void)
{
    model3_draw_parts = MODEL3_DRAW_VU1_PARTS;      /* the other parts come after the shadows: see GameExecPostShadowRender */
    GameObjRender();
    GameObjRenderCharacters();
    model3_draw_parts = MODEL3_DRAW_ALL_PARTS;
}

// XBOX 0x000f2760 PC 0x004ef910
static void GameDemoObjsRender(void)
{
    sgTexManageTextureReset();
    GameObjRenderDemo();
    sgTexManageTextureReset();
    GameObjRenderCharactersDemo();
    DemoDraw();
}

// XBOX 0x000f2780 PC 0x004ef940
static void GameExecPost3DRender(void) { GameGuiAccessMarkDraw(); }

// XBOX 0x000f2790 PC 0x004ef950
static void GameDemoPost3DRender(void) { DemoDrawAfter(); }

// XBOX 0x000f27a0 PC 0x004ef960
static void GameStart(void)
{
    GameInit();
    sfStepSet(GAME_FUNC_PLAY);
    SoftResetEnable();
}

/* A frame of the running game. The Xbox draws every frame of a demo: the PC's skipping of every second one (pcFrameSkip) is not in it. */
// XBOX 0x000f27c0 PC 0x004ef980
static void GamePlay(void)
{
    void (**func_table)(void);
    void (*func)(void);

    GamePauseSet();
    GamePauseMain();
    GamePadForceValueUpdate();
    func_table = game_flow[gamew.game_mode];

    while (1) {
        func = *func_table;
        if (!func) break;
        func();
        func_table++;
    }

    if (gamew.game_in_action) gamew.play_time++;        /* set by a scene and by a demo: loading and pauses do not count */
    if (gamew.gameover_ok) sfStepSet(GAME_FUNC_OVER);           /* the stage has ended for good */
    Peep3ldkExec();
    if (gamew.game_mode == GAME_MODE_PLAY || gamew.game_mode == GAME_MODE_DEMO) Player3ldkRecoverLife();
}

/* Henry is dead, or the game is won (game_complete): then the page with the results comes, and the game can be saved. */
// XBOX 0x000f2830 PC 0x004efa30
static void GameOver(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case GAME_OVER_STEP_INIT:
        sfSdStopAll();
        GameWorkInitScene();
        {
            unsigned char color[4] = { 0, 0, 0, 0 };
            sfSysEnvSetClearColor(color);
        }
        sfPadActuatorStopAll();
        gamew.game_overed = 1;
        sfStepUp();
        if (gamew.game_complete) sfStepUp();    /* past the "game over" */
        break;
    case GAME_OVER_STEP_SHOW:
        if (miscGameOver()) {
            GameQuit();
            sfStepPop();
            sfStepUp();
            return;
        }
        break;
    case GAME_OVER_STEP_RESULT:
        if (miscResult()) sfStepUp();
        break;
    case GAME_OVER_STEP_SAVE:
        if (ev3ldkSaveExecEnding()) {
            GameQuit();
            sfStepPop();
            sfStepUp();
            return;
        }
        break;
    }
    sfStepPop();
}

/* ---------------------------------------------------------------- the modes */

/* After a demo the camera stands again where it was before.
   BUG (original): game_view_angle gets its own value; game_view_angle_back was probably meant, which nothing reads. It does no harm: only
   the game's camera sets game_view_angle, and it does not run in a demo. */
// XBOX 0x000f28e0 PC 0x004efae0
void GameSetModePlay(void)
{
    if (gamew.game_mode == GAME_MODE_DEMO) {
        sgMatrixCopy(gamew.current_camera_mtx, gamew.game_camera_back);
        sgMatrixCopy(gamew.next_camera_mtx, gamew.game_camera_back);
        gamew.game_view_angle = gamew.game_view_angle;
    }
    gamew.game_mode = GAME_MODE_PLAY;
    sfSdPause(SD_PAUSE_END);
    sfPadActuatorStopAll();
}

// XBOX 0x000f2930 PC 0x004efb30
void GameSetModeDemo(void)
{
    if (gamew.game_mode == GAME_MODE_PLAY) {
        sgMatrixCopy(gamew.game_camera_back, gamew.current_camera_mtx);
        gamew.game_view_angle_back = gamew.game_view_angle;
    }
    gamew.game_mode = GAME_MODE_DEMO;
    sfSdPause(SD_PAUSE_NO_VOICES);
    sfPadActuatorStopAll();
}

// XBOX 0x000f2980 PC 0x004efb70
void GameSetModePause(void) { gamew.game_mode = GAME_MODE_PAUSE; }

/* One frame of the game's step, as long as StepGame (common/step.c) is at it. After GameOver has ended, StepGame goes on to the title. */
// XBOX 0x000f2990 PC 0x004efb80
void GameMain(void)
{
    void (*func)(void);

    sfStepPush();
    GameWorkInitLoop();
    func = game_func[sfStepGet()];
    if (func) {
        func();
    } else {
        sfStepPop();
        sfStepUp();
        return;
    }
    sfStepPop();
}

/* What lies over the 3D picture: filters, the items' menu and the gauge, "now loading", the darkness when a scene changes, the letterbox bars of a
   demo, messages. MainLoop (pc/main.c) calls it after MainStep in every frame, also outside the game. */
// XBOX 0x000f29d0 PC 0x004efbc0
void GameExecPostdrawOt(void)
{
    int status;

    sgDmaDrawPathWait();
    sfFilterFocus();
    if (sfLightGetGlowOriginNum() && !gamew.fog_effect_off) GameFilterLightFogDraw();
    if (gamew.game_in_action || gamew.game_mode == GAME_MODE_DEMO) {
        GameFilterControlDraw();
        GameFilterNoiseDraw();
    }
    GameGuiDraw();
    NowLoadingDrawControl();
    sfFilterAutoFade();
    EventDrawAfterfilter();
    status = sfSysEnvPauseStatus();
    if (status == PAUSE_NONE || status == PAUSE_START) sgDmaWait(SG_DMA_VIF0);
    if (DemoPlayFlag() || pcDrawBeltRequest) {
        if ((!DemoGetDontDrawBelt() && !DemoHalfDemo()) || pcDrawBeltRequest) {
            GameGuiDrawBelt();
            pcDrawBeltRequest = 0;
        }
    }
    MessageHandle();
    sgTexManageTextureReset();
    sgDmaWait(SG_DMA_VIF1);
    sfMessageSetFontTexture();
    sfMessageDraw();
    sfMessageBufferClear();
    sgDmaWait(SG_DMA_VIF1);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
