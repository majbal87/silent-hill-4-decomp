/* sh4/game/gamemain/game_anotherworld.c: the course of a stage outside Henry's flat, "another world": every stage but the flat and the tunnel.
   First the tables that say where the scenes lie, then the steps. GameAnotherWorldMain runs in every frame of such a stage, one step of
   stage_func_tbl after the other, as in game_3ldk.c. New against that: the sounds of each scene are read, blood can fly, the map in the menu
   is kept up to date, and Eileen comes along. */
#include "gamemain.h"
#include "sys_sound.h"
#include "sys_storage.h"
#include "sf_filter.h"
#include "game_camera.h"
#include "camera_funcs.h"
#include "game_effect.h"
#include "game_event.h"
#include "game_misc_map.h"
#include "pc_settings.h"
#include "sys_storage_mc.h"

static void GameAnotherWorldStageInit(void);
static void GameAnotherWorldSceneInit(void);
static void GameAnotherWorldLoading(void);
static void GameAnotherWorldSceneSet(void);
static void AnotherWorldMain(void);
static void GameAnotherWorldSceneEnd(void);
static void GameAnotherWorldStageEnd(void);

/* ---------------------------------------------------------------- where the scenes lie

   Every scene has a zero point of its own. A row says where it lies in the whole stage: a place in the scene + the row = the place in the stage
   (gamew.map_offset, GameGetSceneOffset). One table for each stage, one row for each scene from 0. The fourth number is 1, or -1 where there is no
   scene. No code asks for it, but all four numbers are taken from the positions of a demo (sf_sqtanime.c).
   rl the flat, sb subway, fr forest, mz water prison, bd building, ie apartments, hs hospital, cm apartments of the past, ls last stage, st spiral. */

static __declspec(align(16)) float rl_offset[][4] = {
    { 0.0f, 0.0f, 0.0f, -1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
};
static __declspec(align(16)) float sb_offset[][4] = {
    { 0.0f, 0.0f, 0.0f, -1.0f },
    { -70.0f, 0.0f, -10912.51f, 1.0f },
    { -79.44751f, 0.0f, -2990.0002f, 1.0f },
    { -1259.6812f, 0.0f, -4941.615f, 1.0f },
    { -9.447296f, 0.0f, -10.307503f, 1.0f },
    { 10.610845f, 1e-06f, 6569.4536f, 1.0f },
    { 0.0f, 0.0f, 0.0f, -1.0f },
    { 78.00313f, 426.89075f, 0.0f, 1.0f },
    { 1878.1261f, 2520.0154f, -4680.078f, 1.0f },
    { -907.79205f, 2520.0154f, -4680.078f, 1.0f },
    { 1843.2148f, 2480.3577f, 2128.0776f, 1.0f },
    { -873.9502f, 2484.566f, 2127.276f, 1.0f },
    { 759.509f, 3240.313f, 2079.9963f, 1.0f },
    { 10058.453f, 2242.072f, 5772.7485f, 1.0f },
    { 7634.2827f, 4202.254f, 5439.494f, 1.0f },
    { -16.328354f, 2488.6555f, 909.01135f, 1.0f },
    { -16.559696f, 2486.4138f, 116.484436f, 1.0f },
    { -18.053381f, 2493.9006f, -3673.5933f, 1.0f },
    { -15.780952f, 2493.9006f, -7486.83f, 1.0f },
    { -4116.134f, 0.0f, -16152.068f, 1.0f },
    { -9.447296f, 0.0f, -10.307503f, 1.0f },
    { -907.79205f, 2520.0154f, -4680.078f, 1.0f },
    { 7634.2827f, 4202.254f, 5439.494f, 1.0f },
    { 19749.754f, 4893.749f, 1501.9513f, 1.0f },
    { -11.122413f, 0.0f, -6.649766f, 1.0f },
    { -9.447296f, 0.0f, -10.307503f, 1.0f },
    { 0.0f, 0.0f, 0.0f, -1.0f },
};
static __declspec(align(16)) float fr_offset[][4] = {
    { 0.0f, 0.0f, 0.0f, -1.0f },
    { 469.67642f, -3760.0f, -2165.2969f, 1.0f },
    { 1762.6731f, -3832.4678f, -2505.6145f, 1.0f },
    { 6879.9995f, -3199.9998f, -960.0001f, 1.0f },
    { 9280.0f, -2560.0f, -3200.0f, 1.0f },
    { 12744.201f, -1905.0865f, -4475.744f, 1.0f },
    { 16480.0f, -1280.0f, -5280.0f, 1.0f },
    { 21110.383f, -1235.6799f, -2877.6284f, 1.0f },
    { 24920.867f, -571.98004f, 790.0f, 1.0f },
    { 30080.0f, 0.0f, 2560.0f, 1.0f },
    { 35306.652f, -24.999973f, 2097.6836f, 1.0f },
    { 39678.562f, -719.31635f, -1294.6174f, 1.0f },
    { 27413.348f, -18.240002f, 6862.3164f, 1.0f },
    { 23038.645f, -714.36f, 9592.077f, 1.0f },
    { 35133.848f, -76.44f, 6887.3774f, 1.0f },
    { 38183.535f, -684.7254f, 11808.352f, 1.0f },
    { 43364.867f, -1281.0022f, -3840.0f, 1.0f },
    { 18240.0f, -1280.0f, 13760.0f, 1.0f },
    { 15680.0f, -1280.0f, 12960.0f, 1.0f },
    { 44640.0f, 0.0f, 15520.0f, 1.0f },
    { 32640.0f, -160.0f, 5120.0f, 1.0f },
    { 33760.0f, -159.99998f, 5279.9995f, 1.0f },
    { 33760.0f, 800.0001f, 4640.0f, 1.0f },
    { 30080.0f, 0.0f, 2560.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, -1.0f },
};
static __declspec(align(16)) float mz_offset[][4] = {
    { 0.0f, 0.0f, 0.0f, -1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, -1280.0f, 0.0f, 1.0f },
    { 0.0f, -1280.0f, 0.0f, 1.0f },
    { 0.0f, -1280.0f, 0.0f, 1.0f },
    { 0.0f, -1280.0f, 0.0f, 1.0f },
    { 0.0f, -1280.0f, 0.0f, 1.0f },
    { 0.0f, -1280.0f, 0.0f, 1.0f },
    { 0.0f, -1280.0f, 0.0f, 1.0f },
    { 0.0f, -1280.0f, 0.0f, 1.0f },
    { 0.0f, -1280.0f, 0.0f, 1.0f },
    { 0.0f, -1280.0f, 0.0f, 1.0f },
    { 0.0f, -2560.0f, 0.0f, 1.0f },
    { 0.0f, -2560.0f, 0.0f, 1.0f },
    { 0.0f, -2560.0f, 0.0f, 1.0f },
    { 0.0f, -2560.0f, 0.0f, 1.0f },
    { 0.0f, -2560.0f, 0.0f, 1.0f },
    { 0.0f, -2560.0f, 0.0f, 1.0f },
    { 0.0f, -2560.0f, 0.0f, 1.0f },
    { 0.0f, -2560.0f, 0.0f, 1.0f },
    { 0.0f, -2560.0f, 0.0f, 1.0f },
    { 0.0f, -2560.0f, 0.0f, 1.0f },
    { 0.0f, -1296.06f, 2320.0f, 1.0f },
    { 0.0f, 3200.0f, -1600.0f, 1.0f },
    { 0.0f, -3840.0f, 1440.0f, 1.0f },
    { 0.0f, 0.0f, 2720.0f, 1.0f },
    { 0.0f, 1280.0f, 240.0f, 1.0f },
    { -640.0f, 1280.0f, 640.0f, 1.0f },
    { 1120.0f, 1280.0f, 480.0f, 1.0f },
    { -1200.0f, 1280.0f, -560.0f, 1.0f },
    { 160.0f, 1280.0f, -1440.0f, 1.0f },
    { 80.0f, 1280.0f, 2320.0f, 1.0f },
    { -4080.0f, 3200.0f, -4080.0f, 1.0f },
    { -4080.0f, 3200.0f, -4080.0f, 1.0f },
    { 0.0f, -4000.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, -1.0f },
};
static __declspec(align(16)) float bd_offset[][4] = {
    { 0.0f, 0.0f, 0.0f, -1.0f },
    { 160.0f, -1600.0f, 0.0f, 1.0f },
    { 1920.0f, 1600.0f, 640.0f, 1.0f },
    { 160.0f, 4000.0f, 2080.0f, 1.0f },
    { 400.0f, 7200.0f, 2480.0f, 1.0f },
    { -640.0f, 7200.0f, 5920.0f, 1.0f },
    { -3040.0f, 9600.0f, 5760.0f, 1.0f },
    { 160.0f, 0.0f, -720.0f, 1.0f },
    { 640.0f, 1600.0f, 0.0f, 1.0f },
    { 640.0f, 1600.0f, 1280.0f, 1.0f },
    { -1120.0f, 0.0f, -320.0f, 1.0f },
    { -1280.0f, 8000.0f, 160.0f, 1.0f },
    { -1680.0f, 7200.0f, 1440.0f, 1.0f },
    { -1680.0f, 4000.0f, 240.0f, 1.0f },
    { -2560.0f, 9600.0f, 8000.0f, 1.0f },
    { -2560.0f, 800.0f, 9040.0f, 1.0f },
    { -1440.0f, 9600.0f, 8960.0f, 1.0f },
    { -1120.0f, 7200.0f, 5040.0f, 1.0f },
    { -4640.0f, -1600.0f, -4240.0f, 1.0f },
    { 320.0f, 1600.0f, -1120.0f, 1.0f },
    { 1200.0f, 3200.0f, -1920.0f, 1.0f },
    { 2720.0f, 4000.0f, -5200.0f, 1.0f },
    { 2720.0f, 5600.0f, -1600.0f, 1.0f },
    { -1520.0f, 3200.0f, -1520.0f, 1.0f },
    { 2640.0f, 4000.0f, -3520.0f, 1.0f },
    { 3280.0f, 5600.0f, -3200.0f, 1.0f },
    { -400.0f, 1600.0f, 640.0f, 1.0f },
    { -1440.0f, 9600.0f, 8800.0f, 1.0f },
    { -320.0f, 3200.0f, -320.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, -1.0f },
};
static __declspec(align(16)) float ie_offset[][4] = {
    { 0.0f, 0.0f, 0.0f, -1.0f },
    { 160.0f, 0.0f, -5800.0f, 1.0f },
    { 3680.0f, 0.0f, -4640.0f, 1.0f },
    { -3360.0f, 0.0f, -4640.0f, 1.0f },
    { 2400.0f, 0.0f, -3840.0f, 1.0f },
    { 2320.0f, 0.0f, -1120.0f, 1.0f },
    { 2680.0f, 0.0f, 3080.0f, 1.0f },
    { -1900.0f, 0.0f, -3680.0f, 1.0f },
    { -2080.0f, 0.0f, -1120.0f, 1.0f },
    { -3200.0f, 0.0f, -6000.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 3680.0f, -880.0f, -4640.0f, 1.0f },
    { -3360.0f, -880.0f, -4640.0f, 1.0f },
    { 2080.0f, -880.0f, -3840.0f, 1.0f },
    { 2400.0f, -880.0f, -1080.0f, 1.0f },
    { 2400.0f, -880.0f, 3200.0f, 1.0f },
    { -2000.0f, -880.0f, -3800.0f, 1.0f },
    { -2000.0f, -880.0f, -960.0f, 1.0f },
    { -3200.0f, -880.0f, -6000.0f, 1.0f },
    { 3516.0f, -880.0f, -6002.0f, 1.0f },
    { 2400.0f, -1760.0f, -3800.0f, 1.0f },
    { 2400.0f, -1760.0f, -1200.0f, 1.0f },
    { 2000.0f, -1760.0f, 2000.0f, 1.0f },
    { 3400.0f, -1760.0f, -6000.0f, 1.0f },
    { 3680.0f, -1760.0f, -4640.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, -1.0f },
    { 0.0f, 0.0f, 0.0f, -1.0f },
};
static __declspec(align(16)) float hs_offset[][4] = {
    { 0.0f, 0.0f, 0.0f, -1.0f },
    { -804.3659f, 0.0f, 797.4317f, 1.0f },
    { -804.3659f, 0.0f, 3197.603f, 1.0f },
    { -1122.6545f, 0.0f, 4322.1216f, 1.0f },
    { -2400.0042f, 0.0f, 2079.9922f, 1.0f },
    { -3039.8848f, 0.0f, 639.9999f, 1.0f },
    { -3520.002f, 0.0f, 2879.9927f, 1.0f },
    { -3520.0015f, 0.0f, 3839.997f, 1.0f },
    { -3121.4717f, -0.898504f, 4966.058f, 1.0f },
    { -3518.0938f, 0.0f, 1761.2842f, 1.0f },
    { -1987.4177f, -800.537f, -3881.0664f, 1.0f },
    { -1987.4177f, -800.537f, -3079.898f, 1.0f },
    { -1987.4177f, -800.537f, -2280.5598f, 1.0f },
    { -1987.4177f, -800.537f, -1479.9406f, 1.0f },
    { -1987.4177f, -800.537f, -681.763f, 1.0f },
    { -1987.4177f, -800.537f, 120.206436f, 1.0f },
    { -1987.4177f, -800.537f, 919.3879f, 1.0f },
    { -1987.1614f, -800.537f, 1720.5665f, 1.0f },
    { -1987.4177f, -800.537f, 2519.4873f, 1.0f },
    { -1987.4177f, -800.537f, 3319.88f, 1.0f },
    { -1987.4177f, -800.537f, 4119.1304f, 1.0f },
    { -3452.617f, -800.537f, -3959.139f, 1.0f },
    { -3452.4783f, -800.537f, -3159.8323f, 1.0f },
    { -3452.617f, -800.537f, -2358.6794f, 1.0f },
    { -3452.5642f, -800.537f, -1557.9302f, 1.0f },
    { -3452.617f, -800.537f, -760.0138f, 1.0f },
    { -3452.6807f, -800.537f, 36.396152f, 1.0f },
    { -3452.617f, -800.537f, 835.33417f, 1.0f },
    { -3452.3672f, -800.537f, 1640.877f, 1.0f },
    { -3452.617f, -800.537f, 2440.7915f, 1.0f },
    { -3452.5642f, -800.537f, 3240.7395f, 1.0f },
    { -3452.6807f, -800.537f, 4032.5632f, 1.0f },
    { -2720.1785f, -800.1785f, 0.0f, 1.0f },
    { -2718.811f, 0.0f, 5535.7354f, 1.0f },
    { -2720.0042f, 0.0f, 6065.03f, 1.0f },
    { 0.0f, 0.0f, 0.0f, -1.0f },
};
static __declspec(align(16)) float cm_offset[][4] = {
    { 0.0f, 0.0f, 0.0f, -1.0f },
    { 160.0f, 0.0f, -6000.0f, 1.0f },
    { 3680.0f, 0.0f, -4640.0f, 1.0f },
    { -3360.0f, 0.0f, -4640.0f, 1.0f },
    { 2400.0f, 0.0f, -3800.0f, 1.0f },
    { 2320.0f, 0.0f, -1120.0f, 1.0f },
    { 2660.0f, 0.0f, 3060.0f, 1.0f },
    { -1920.0f, 0.0f, -3680.0f, 1.0f },
    { -2080.0f, 0.0f, -1200.0f, 1.0f },
    { -3200.0f, 0.0f, -6000.0f, 1.0f },
    { 3600.0f, 0.0f, -6000.0f, 1.0f },
    { 3680.0f, -880.0f, -4640.0f, 1.0f },
    { -3360.0f, -880.0f, -4640.0f, 1.0f },
    { 2080.0f, -880.0f, -3840.0f, 1.0f },
    { 2400.0f, -880.0f, -1040.0f, 1.0f },
    { 2800.0f, -880.0f, 3200.0f, 1.0f },
    { -2080.0f, -880.0f, -3800.0f, 1.0f },
    { -2080.0f, -880.0f, -1040.0f, 1.0f },
    { -3200.0f, -880.0f, -6000.0f, 1.0f },
    { 3516.0f, -880.0f, -6002.0f, 1.0f },
    { 2400.0f, -1760.0f, -3800.0f, 1.0f },
    { 2400.0f, -1760.0f, -1200.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, -1.0f },
    { 3400.0f, -1760.0f, -6000.0f, 1.0f },
    { 3680.0f, -1760.0f, -4640.0f, 1.0f },
    { 2080.0f, -2000.0f, -320.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, -1.0f },
};
static __declspec(align(16)) float ls_offset[][4] = {
    { 0.0f, 0.0f, 0.0f, -1.0f },
    { 0.0f, -7680.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, -1.0f },
};
/* BUG (original): the spiral has seven scenes, but the table ends at 6, whose row says that there is no such scene. For scene 7 what follows in
   memory is read, scene_offset_tbl. Its addresses are next to nothing as numbers, so the scene lies at 0, and nobody notices. */
static __declspec(align(16)) float st_offset[][4] = {
    { 0.0f, 0.0f, 0.0f, -1.0f },
    { 1120.0f, 0.0f, 0.0f, 1.0f },
    { 1120.0f, 0.0f, 0.0f, 1.0f },
    { 1120.0f, 0.0f, 0.0f, 1.0f },
    { 1120.0f, 0.0f, 0.0f, 1.0f },
    { 1120.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, -1.0f },
};
/* by GAME_STAGE_... */
float (*scene_offset_tbl[15])[4] = {
    0, rl_offset, sb_offset, fr_offset, mz_offset, bd_offset, ie_offset, hs_offset, cm_offset, ls_offset, 0, st_offset, 0, 0, 0
};

/* ---------------------------------------------------------------- the steps of a stage */

#define ANOTHER_STEP_SCENE_INIT 1               /* the step of GameAnotherWorldSceneInit: its place in stage_func_tbl */
/* the steps of GameAnotherWorldLoading */
#define ANOTHER_LOAD_START      0
#define ANOTHER_LOAD_WAIT       1
#define ANOTHER_LOAD_SOUND      2
#define ANOTHER_LOAD_SOUND_WAIT 3
#define ANOTHER_LOAD_FADE       4               /* until the picture is dark */
/* the steps of GameAnotherWorldSceneEnd */
#define ANOTHER_END_FADE_START  0
#define ANOTHER_END_FADE_WAIT   1
#define ANOTHER_END_CLEAR       2
#define ANOTHER_END_FILE_WAIT   3               /* until nothing is being read any more */
static void (*stage_func_tbl[8])(void) = {
    GameAnotherWorldStageInit, GameAnotherWorldSceneInit, GameAnotherWorldLoading, GameAnotherWorldSceneSet, AnotherWorldMain,
    GameAnotherWorldSceneEnd, GameAnotherWorldStageEnd, 0
};
static sfObj *splash_obj;                       /* moves and draws all blood that splashes in the air ... */
static sfObj *drop_obj;                         /* ... and this one all drops, seen only as spots on the floor */

// PC 0x004f0000
static void GameAnotherWorldStageInit(void)
{
    GameCommonStageInit();
    if (gamew.stage != GAME_STAGE_LAST) GameSetContinue();
    splash_obj = 0;
    drop_obj = 0;
    sfStepUp();
}

// PC 0x004f0030
static void GameAnotherWorldSceneInit(void)
{
    GameCommonSceneInit();
    sfStepUp();
}

/* The scene's files are read, then its sounds; after that it waits until the picture is dark. */
// PC 0x004f0040
static void GameAnotherWorldLoading(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case ANOTHER_LOAD_START:
        NowLoadingByObj();
        GameFileLoadScene(gamew.stage, gamew.scene);
        sfSoundDataLoadSceneData();
        sfStepUp();
        break;
    case ANOTHER_LOAD_WAIT:
        if (!sfFileWait(1)) break;
        sfStepUp();
        /* fall through */
    case ANOTHER_LOAD_SOUND:
        pcGameFilePreloadScene(gamew.stage, gamew.scene);
        SoftResetDisable();
        sfSoundDataSetSceneData();
        sfStepUp();
        break;
    case ANOTHER_LOAD_SOUND_WAIT:
        if (!sfSoundDataSetEndCheck()) break;
        SoftResetEnable();
        NowLoadingKill();
        sfStepUp();
        break;
    case ANOTHER_LOAD_FADE:
        if (!sfFilterAutoFadeCheckEnd()) break;
        sfStepPop();
        sfStepUp();
        return;
    }
    sfStepPop();
}

/* in the spiral only in scene 7, the only one with enemies */
// PC 0x004f0100
static void GameAnotherWorldSetupBloodSplash(void)
{
    if (gamew.stage == GAME_STAGE_SPIRAL && gamew.scene != SCENE_ST07_WALL_MEN) return;
    HitBloodSplash_AllocObjAndInit();
    HitBloodDrop_AllocObjAndInit();
    splash_obj = sfObjAllocate();
    sfObjConstruct(splash_obj, HitBloodSplash_CalcAll);
    GameObjConstruct(splash_obj, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(splash_obj, HitBloodSplash_DrawAll);
    drop_obj = sfObjAllocate();
    sfObjConstruct(drop_obj, HitBloodDrop_CalcAll);
    GameObjConstruct(drop_obj, GAME_OBJ_TYPE_ENEMY);            /* not _EFFECT; in the prototype too */
    GameObjSetRenderFunc(drop_obj, HitBloodDrop_DrawAll);
}

/* The files are there: everything is set up. */
// PC 0x004f0190
static void GameAnotherWorldSceneSet(void)
{
    sfObj *optr;

    CameraInitScene();
    GameCommonSceneSet();
    sdInitAfterSceneChange();
    GameAnotherWorldSetupBloodSplash();
    PlayerSplay_SceneInit();
    Stungun_SceneInit(0);
    TexFog_SceneInit_And_SetParam();
    miscMapStepInit();
    GameDataSetPathData();
    EileenSceneStart();
    optr = sfObjAllocate();
    if (optr) sfObjConstruct(optr, GameFileReadAhead);
    sfStepUp();
    if (pcSavedPlaceWaits) {                    /* never: nothing sets it (src/pc/main.c) */
        pcSavedPlaceWaits = 0;
        pcRestoreSavedPlace();
    }
    *(char *)&pcUndergroundKeyEvent = 0;        /* an event that has not begun yet is forgotten (ev_cmn_func.c). Only one byte of the int is cleared,
                                                   which is enough: it is 0 or 1 */
}

/* until something sets the next scene, or the game is over */
// PC 0x004f0210
static void AnotherWorldMain(void)
{
    GameCommonSceneMain();
    miscMapRecord();
    if (gamew.next_scene) {
        miscItemmenuHideModeForceOn();
        miscGaugeHideModeForceOn();
        sfStepUp();
    } else if (gamew.gameover) {
        gamew.prev_scene = gamew.scene;
        gamew.next_scene = 0;
        sfStepUp();
    }
}

/* The picture goes dark, during which nothing can happen to him any more; then all that belongs to the scene is taken away. */
// PC 0x004f0260
static void GameAnotherWorldSceneEnd(void)
{
    static int fade_timer;

    sfStepPush();
    switch (sfStepGet()) {
    case ANOTHER_END_FADE_START:
        GamePauseDisable();
        PlayerUIMotionStop();
        PlayerSetInvincible();
        EventSetDisable();
        sdInitBeforeSceneChange();
        sfFilterAutoFadeSetTarget(FADE_MAX, 16);
        fade_timer = 0;
        sfStepUp();
        break;
    case ANOTHER_END_FADE_WAIT:
        if (fade_timer++ < 16) break;
        EileenSceneEnd();
        sfStepUp();
        break;
    case ANOTHER_END_CLEAR:
        GameCommonSceneEnd();
        if (splash_obj) sfObjDestruct(splash_obj);
        splash_obj = 0;
        if (drop_obj) sfObjDestruct(drop_obj);
        drop_obj = 0;
        sfStepUp();
        /* fall through */
    case ANOTHER_END_FILE_WAIT:
        if (!sfFileWait(1)) break;
        sfStepPop();
        if (gamew.gameover) sfStepUp();
        else if (!gamew.next_stage) sfStepSet(ANOTHER_STEP_SCENE_INIT);         /* the next scene of the same stage */
        else sfStepUp();
        return;
    }
    sfStepPop();
}

// PC 0x004f0360
static void GameAnotherWorldStageEnd(void)
{
    GameCommonStageEnd();
    sfStepUp();
}

// PC 0x004f0370
void GameAnotherWorldMain(void)
{
    int step;
    void (*func)(void);

    sfStepPush();
    step = sfStepGet();
    func = stage_func_tbl[step];
    if (!func) GameStageSetEndStep();
    else func();
    sfStepPop();
}

/* STAND-IN: 88 bytes that nothing uses; whose they are is not known (docs/stand-ins.md) */
static char unused_fd6b28[88] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
