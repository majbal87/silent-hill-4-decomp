/* sh4/game/event/building0/ev_building0_demo.c: the demos of the building world, and a film. bd18 is scene 18. val[0] of an event is the demo or the
   film. The last two belong to Henry's second visit (EVENT_BD_SECOND_VISIT). */
#include "ev_building0.h"
#include "sf_filter.h"
#include "enemy.h"
#include "game_misc_map.h"

/* Henry comes into this world for the first time. (FILE_JIN is loaded too, but the demo has no character from it.) */
static int ev_building0_bd18_111_end(sfObj *obj);
static unsigned int ev_building0_bd18_111_file[] = { DEMO_FILE_HENRY, FILE_JIN, FILE_FLR, EVENT_FILE_END };
_EventDriver ev_building0_bd18_111 = {
    111, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_building0_bd18_111_end, ev_building0_bd18_111_file, { 34 }
};

// XBOX 0x000de440 PC 0x004db3d0
static int ev_building0_bd18_111_end(sfObj *obj)
{
    DemoModeExit();
    sfFilterAutoFadeSetCurrent(128);
    GameCommonMapDrawOn();
    GameSetContinue();
    return ev_demo_end(obj);
}

/* Henry meets Richard Braintree from room 207, who has also fallen into this world. */
static unsigned int ev_building0_bd01_035_file[] = { DEMO_FILE_HENRY, DEMO_FILE_RICHARD, FILE_DI35, EVENT_FILE_END };
_EventDriver ev_building0_bd01_035 = {
    35, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_demo_end, ev_building0_bd01_035_file, { 35 }
};

/* The first ride of the lift: Henry and Richard meet the child there. The demo ends on the lowest floor, and from then on the lift can be used
   (ev_building0_text.c). */
static int ev_building0_bd12_036_end(sfObj *obj);
static unsigned int ev_building0_bd12_036_file[] = {
    DEMO_FILE_HENRY, DEMO_FILE_RICHARD, DEMO_FILE_CHILD, FILE_DI35, FILE_BD12_ELEA, FILE_BD12_ELEC, EVENT_FILE_END
};
_EventDriver ev_building0_bd12_036 = {
    36, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_building0_bd12_036_end, ev_building0_bd12_036_file, { 36 }
};

// XBOX 0x000de470 PC 0x004db400
static int ev_building0_bd12_036_end(sfObj *obj)
{
    ev_building0_bd12_elv_set_floor(1, 0);
    miscMapRecordBdElevator();
    return ev_demo_end(obj);
}

/* The last demo of the first visit: Richard dies on the electric chair, the number 19121 is seen; then back to the flat. */
static int ev_building0_bd15_037_end(sfObj *obj);
static unsigned int ev_building0_bd15_037_file[] = { DEMO_FILE_HENRY, FILE_RICH_ZK, DEMO_FILE_CHILD, FILE_BD15_CHIR, EVENT_FILE_END };
_EventDriver ev_building0_bd15_037 = {
    37, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_building0_bd15_037_end, ev_building0_bd15_037_file, { 37 }
};

// XBOX 0x000de490 PC 0x004db420
static int ev_building0_bd15_037_end(sfObj *obj)
{
    DemoModeExit();
    sfFilterAutoFadeSetCurrent(128);
    GameCommonMapDrawOn();
    GameSetNextStage(GAME_STAGE_3LDK, SCENE_RL01_BEDROOM);
    EnemyManageStageEnemyDestroy(GAME_STAGE_BUILDING);
    return 1;
}

/* The child Walter meets the grown Walter, who takes him along to "Mother". Afterwards Henry stands in another place. */
static int ev_building0_bd04_048_end(sfObj *obj);
static unsigned int ev_building0_bd04_048_file[] = { FILE_KL2HK, DEMO_FILE_CHILD, EVENT_FILE_END };
_EventDriver ev_building0_bd04_048 = {
    48, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_building0_bd04_048_end, ev_building0_bd04_048_file, { 39 }
};

// XBOX 0x000de4c0 PC 0x004db450
static int ev_building0_bd04_048_end(sfObj *obj)
{
    sgVec4 pos = { -287.0f, 0.0f, 486.0f };
    PlayerSetLocalPos(pos, PLAYER_HENRY);
    PlayerSetAngleY(-0.506f, PLAYER_HENRY);
    return ev_demo_end(obj);
}

/* film 13, when he comes into scene 3 */
static int ev_building0_bd03_2703_end(sfObj *obj);
_EventDriver ev_building0_bd03_2703 = { 2703, 0, ev_movie_init, ev_movie_exec, ev_movie_draw, ev_building0_bd03_2703_end, 0, { MOVIE_ENSCR } };

// XBOX 0x000de520 PC 0x004db4b0
static int ev_building0_bd03_2703_end(sfObj *obj)
{
    ev_movie_end(obj);
    GameSetContinue();
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
