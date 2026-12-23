/* sh4/game/event/hole_ctrl.c: the holes that join Henry's flat to the other stages, by way of the tunnel: where each stands, which one was
   used last (an event flag each), and where the tunnel leads.

   There (HoleAnotherToHole): the player goes into a hole of another stage. The hole is remembered, he crawls through the tunnel and wakes up in the
   bedroom. Back (HoleToAnother, called by ev_3ldk0_text.c): from the hole in the flat through the tunnel to the hole that was remembered, or to a
   new stage. The crawling itself is ev_tunnel0_demo.c.

   The tunnel has a scene for each stage: 1 subway, 2 forest, 3 water prison, 4 building, 5 apartments; in the second half of the game 6 hospital,
   7 subway, 8 forest, 9 water prison, 10 building, 11 past home. The spiral stairs' scenes 1 to 5 share 6 to 10. */
#include "game_event.h"

typedef struct {
    int stage;                                  /* 00 GAME_STAGE_... */
    short sn;                                   /* 04 the scene */
    short flag;                                 /* 06 the event flag that says this hole was the last one */
    short map_flag;                             /* 08 the event flag that puts it on the map. It is also set when he only sees it (misc_map.c) */
    sgVec4 pos;                                 /* 10 where the player stands when he comes out */
    float angle;                                /* 20 */
} _HoleData;                                    /* 0x30 bytes */

static _HoleData holedata[] = {
    { GAME_STAGE_SUBWAY, 3, 9, 38, { 395.0f, 0.0f, -432.0f, 0.0f }, -1.57f },
    { GAME_STAGE_SUBWAY, 14, 22, 51, { 10532.0f, 0.0f, 160.0f, 0.0f }, -1.57f },
    { GAME_STAGE_SUBWAY, 22, 23, 52, { 10532.0f, 0.0f, 160.0f, 0.0f }, -1.57f },
    { GAME_STAGE_SUBWAY, 10, 24, 53, { 62.0f, 0.0f, -207.0f, 0.0f }, -1.57f },
    { GAME_STAGE_FOREST, 2, 10, 39, { 4230.0f, 580.0f, 716.0f, 0.0f }, -1.57f },
    { GAME_STAGE_FOREST, 9, 11, 40, { 420.7f, 0.0f, -978.0f, 0.0f }, 0.0f },
    { GAME_STAGE_FOREST, 23, 12, 41, { 420.7f, 0.0f, -978.0f, 0.0f }, 0.0f },
    { GAME_STAGE_FOREST, 18, 13, 42, { -1860.0f, -241.0f, 814.0f, 0.0f }, 1.57f },
    { GAME_STAGE_FOREST, 15, 27, 56, { 5409.0f, -637.0f, 1307.0f, 0.0f }, 3.1415927f },
    { GAME_STAGE_FOREST, 16, 28, 57, { -186.0f, 1.0f, 1995.0f, 0.0f }, 1.57f },
    { GAME_STAGE_WATER, 34, 14, 43, { 0.0f, 0.0f, 657.0f, 0.0f }, 3.1415927f },
    { GAME_STAGE_WATER, 32, 25, 54, { -702.0f, 0.0f, 3293.0f, 0.0f }, 2.793f },
    { GAME_STAGE_WATER, 43, 30, 59, { 0.0f, 0.0f, -340.0f, 0.0f }, 0.0f },
    { GAME_STAGE_BUILDING, 14, 15, 44, { 658.0f, 0.0f, -264.0f, 0.0f }, -1.57f },
    { GAME_STAGE_BUILDING, 18, 16, 45, { -6985.0f, 0.0f, 60.0f, 0.0f }, 0.0f },
    { GAME_STAGE_BUILDING, 8, 17, 46, { 137.0f, 0.0f, 340.0f, 0.0f }, 3.1415927f },
    { GAME_STAGE_BUILDING, 3, 29, 58, { -2257.0f, 1600.0f, 1046.0f, 0.0f }, 1.57f },
    { GAME_STAGE_HOME, 22, 18, 47, { -98.0f, 0.0f, 1347.0f, 0.0f }, 1.57f },
    { GAME_STAGE_HOME, 1, 26, 55, { -818.0f, 0.0f, -114.0f, 0.0f }, 1.57f },
    { GAME_STAGE_HOSPITAL, 6, 19, 48, { -180.0f, 0.0f, -40.0f, 0.0f }, 1.57f },
    { GAME_STAGE_PAST_HOME, 21, 20, 49, { 674.0f, -42.0f, 1218.0f, 0.0f }, 3.1415927f },
    { GAME_STAGE_SPIRAL, 1, 31, 60, { -1122.0f, 2390.0f, -240.0f, 0.0f }, 3.1415927f },
    { GAME_STAGE_SPIRAL, 2, 32, 61, { -1122.0f, 2390.0f, -240.0f, 0.0f }, 3.1415927f },
    { GAME_STAGE_SPIRAL, 3, 33, 62, { -1122.0f, 2390.0f, -240.0f, 0.0f }, 3.1415927f },
    { GAME_STAGE_SPIRAL, 4, 34, 63, { -1122.0f, 2390.0f, -240.0f, 0.0f }, 3.1415927f },
    { GAME_STAGE_SPIRAL, 5, 35, 64, { -1122.0f, 5010.0f, -240.0f, 0.0f }, 3.1415927f }
};
#define HOLE_MAX (sizeof(holedata) / sizeof(holedata[0]))
#define FLAG_FIRST_HOLE 9                       /* holedata[0].flag */

static struct {
    int current_hole_index;                     /* 00 not used */
    int another_stage;                          /* 04 the end of the tunnel away from the flat */
    int another_scene;                          /* 08 */
    int room_scene;                             /* 0c the scene of the flat at its other end */
    int to_another;                             /* 10 1: the player came into the tunnel from the flat */
} holework;                                     /* 0x14 bytes */

/* every scene of the tunnel begins with this */
// PC 0x004d13f0
void HoleWorkInit(void)
{
    if (gamew.prev_stage == GAME_STAGE_3LDK) holework.to_another = 1;
    else holework.to_another = 0;
}

/* In the tunnel: the stage he crawls to. */
// PC 0x004d1410
int HoleStageToGo(void)
{
    if (gamew.stage != GAME_STAGE_TUNNEL) return gamew.stage;
    if (!holework.to_another) return GAME_STAGE_3LDK;
    return holework.another_stage;
}

/* In the tunnel: the scene he crawls to.
   BUG (original): elsewhere it returns the stage, where surely gamew.scene was meant. A player does not notice: only the tunnel asks. */
// PC 0x004d1430
int HoleSceneToGo(void)
{
    if (gamew.stage != GAME_STAGE_TUNNEL) return gamew.stage;
    if (!holework.to_another) return holework.room_scene;
    return holework.another_scene;
}

/* Notes where the tunnel leads when he goes through it to the scene sn of stage. GameSetNextStage has made the present stage
   gamew.prev_stage before: so the first branch is the way out of the flat. (The first time of all it is called before that, but then the last change
   of scene was inside the flat.) */
static void HoleSetThroughAfterStageScene(int stage, int sn)
{
    if (gamew.prev_stage == GAME_STAGE_3LDK) {
        holework.another_stage = stage;
        holework.another_scene = sn;
        holework.room_scene = gamew.scene;
    } else {
        holework.another_stage = gamew.stage;
        holework.another_scene = gamew.scene;
        holework.room_scene = sn;
    }
}

/* The hole of this scene is the last one used. If the scene is not in the list, the first hole counts. */
// PC 0x004d1450
void HoleMemorize(int stage, int sn)
{
    int i;

    for (i = 0; i < HOLE_MAX; i++) EVENT_FLAG_OFF(holedata[i].flag);
    for (i = 0; i < HOLE_MAX; i++) {
        if (holedata[i].stage == stage && holedata[i].sn == sn) {
            EVENT_FLAG_ON(holedata[i].flag);
            EVENT_FLAG_ON(holedata[i].map_flag);
            return;
        }
    }
    EVENT_FLAG_ON(FLAG_FIRST_HOLE);
}

/* The next three speak of the hole last used, or of the first one if none was: where he comes out, its stage, its scene. */
// PC 0x004d1550
void HoleSetAnotherPlayerPositionRot(void)
{
    int i;

    for (i = 0; i < HOLE_MAX; i++) {
        if (EVENT_FLAG_CHECK(holedata[i].flag)) {
            PlayerSetNextStartPos(holedata[i].pos, holedata[i].angle);
            return;
        }
    }
    PlayerSetNextStartPos(holedata[0].pos, holedata[0].angle);
}

// PC 0x004d15d0
int HoleAnotherStage(void)
{
    int i;
    for (i = 0; i < HOLE_MAX; i++) {
        if (EVENT_FLAG_CHECK(holedata[i].flag)) return holedata[i].stage;
    }
    return holedata[0].stage;
}

// PC 0x004d1630
int HoleAnotherScene(void)
{
    int i;
    for (i = 0; i < HOLE_MAX; i++) {
        if (EVENT_FLAG_CHECK(holedata[i].flag)) return holedata[i].sn;
    }
    return holedata[0].sn;
}

/* The scene of the tunnel for the hole last used, in the second half of the game; 1 if none was. There is no case for GAME_STAGE_HOME, and sn would
   have no value. It does not happen: this is asked only when he has been in the hospital, and he comes back from there through its hole. */
// PC 0x004d1690
int HoleHalfLatterTunnelScene(void)
{
    int i;
    int sn;

    for (i = 0; i < HOLE_MAX; i++) {
        if (EVENT_FLAG_CHECK(holedata[i].flag)) {
            switch (holedata[i].stage) {
            case GAME_STAGE_SUBWAY:
                sn = 7;
                break;
            case GAME_STAGE_FOREST:
                sn = 8;
                break;
            case GAME_STAGE_WATER:
                sn = 9;
                break;
            case GAME_STAGE_BUILDING:
                sn = 10;
                break;
            case GAME_STAGE_HOSPITAL:
                sn = 6;
                break;
            case GAME_STAGE_PAST_HOME:
                sn = 11;
                break;
            case GAME_STAGE_SPIRAL: {
                short room_to_spiral_tunnel[] = { 0, 6, 7, 8, 9, 10 };          /* by the stairs' scene */
                short st_sn;
                st_sn = HoleAnotherScene();
                if (st_sn < 1 || st_sn > 5) st_sn = 1;
                sn = room_to_spiral_tunnel[st_sn];
                break;
            }
            }
            return sn;
        }
    }
    return 1;
}

/* How large the hole in the bathroom is, 0 (there is none) to 6: each size has its own map of the room, and the story decides which one is shown
   (cross_tbl_rl02 in game_mapset.c). */
// PC 0x004d1840
int HoleBathroomHoleLevel(void)
{
    int bath_scene;
    int level = 0;

    bath_scene = GameMapsetGet3ldkScene(3);
    switch (bath_scene) {
    case 3: level = 0; break;
    case 10: level = 1; break;
    case 17:
    case 28: level = 2; break;                  /* 28 is not in that table */
    case 21: level = 3; break;
    case 23: level = 4; break;
    case 25: level = 5; break;
    case 27: level = 6; break;
    }
    return level;
}

static int tunnle_scene(void);

/* Henry goes into the hole of this scene: through the tunnel to the bedroom (scene 2), where he wakes up. Eileen stays behind. Chance decides whether
   the rabbit balloon can be seen outside the window this time (room_outside_etc.c). */
// PC 0x004d1b60
void HoleAnotherToHole(void)
{
    GameSetNextStage(GAME_STAGE_TUNNEL, tunnle_scene());
    HoleMemorize(gamew.stage, gamew.scene);
    HoleSetThroughAfterStageScene(GAME_STAGE_3LDK, 2);
    EileenSetAlone();
    WakuupDemoSetEnable();
    RoomOutSideUsaBallSetRand();
}

/* From the flat to the scene sn of stage. The caller has chosen the scene of the tunnel. */
// PC 0x004d18e0
void HoleToAnother(int stage, int sn)
{
    HoleSetThroughAfterStageScene(stage, sn);
    WakuupDemoSetEnable();
}

/* the scene of the tunnel for the stage the player is in ("tunnle": theirs) */
// PC 0x004d1920
static int tunnle_scene(void)
{
    int sn;

    switch (gamew.stage) {
    case GAME_STAGE_SUBWAY:
        if (StageInfoIsLatterHalf()) sn = 7;
        else sn = 1;
        break;
    case GAME_STAGE_FOREST:
        if (StageInfoIsLatterHalf()) sn = 8;
        else sn = 2;
        break;
    case GAME_STAGE_WATER:
        if (StageInfoIsLatterHalf()) sn = 9;
        else sn = 3;
        break;
    case GAME_STAGE_BUILDING:
        if (StageInfoIsLatterHalf()) sn = 10;
        else sn = 4;
        break;
    case GAME_STAGE_HOME:
        sn = 5;
        break;
    case GAME_STAGE_HOSPITAL:
        sn = 6;
        break;
    case GAME_STAGE_PAST_HOME:
        sn = 11;
        break;
    case GAME_STAGE_SPIRAL: {
        short spiral_to_tunnel[] = { 0, 6, 7, 8, 9, 10 };
        short st_sn;
        st_sn = gamew.scene;
        if (st_sn < 1 || st_sn > 5) st_sn = 1;
        sn = spiral_to_tunnel[st_sn];
        break;
    }
    default:
        sn = 1;
        break;
    }
    return sn;
}

/* the event of a hole: asks whether he will go in */
// PC 0x004d1bf0
int ev_hole_allpurpose_exec(sfObj *obj)
{
    int ret = 0;

    if (MessageCtrlDtMain()) {
        if (!MessageCtrlDtSelectedAtLast()) HoleAnotherToHole();        /* yes */
        ret = 1;
    }
    return ret;
}
_EventDriver ev_hole_allpurpose = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_hole_allpurpose_exec, 0, 0, 0, { (int)MsgCommon_QustionEnterHole }
};

/* The world of the hole last used, as the list of saved games names it (HR3LDK_STAT_...). */
// PC 0x004d1a90
int HoleReturnTo3ldkStatus(void)
{
    int ret = HR3LDK_STAT_NONE;
    int i;

    for (i = 0; i < HOLE_MAX; i++) {
        if (EVENT_FLAG_CHECK(holedata[i].flag)) {
            ret = ReturnTo3ldkStatus(holedata[i].stage, holedata[i].sn, StageInfoIsLatterHalf());
            break;
        }
    }
    return ret;
}

/* Returns 1 as long as he has not gone into any hole of another stage. */
// PC 0x004d1b10
int HoleNotUseTunnle(void)
{
    int i;
    for (i = 0; i < HOLE_MAX; i++) {
        if (EVENT_FLAG_CHECK(holedata[i].flag)) return 0;
    }
    return 1;
}
