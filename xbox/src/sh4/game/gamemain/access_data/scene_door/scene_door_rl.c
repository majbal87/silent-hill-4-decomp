/* sh4/game/gamemain/access_data/scene_door/scene_door_rl.c: the doors of Henry's flat. Only a table; game_scenelink.c reads it.
   The prototype has the same tables, without names. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "gamemain.h"
#include "scene_doors.h"

struct {
    unsigned int n_scenes;
    int n_doorlinks;
    char (*doorlinks)[2];
    DoorFunc *call_functions;
    SceneDoors *scenes[5];
    char links[4][2];
    DoorFunc functions[4];
    SCENE_DOORS(4) s01;
    SCENE_DOORS(1) s02;
    SCENE_DOORS(1) s03;
    SCENE_DOORS(1) s04;
    SCENE_DOORS(1) s05;
    int no_doors;
} __declspec(align(16)) rl_doors = {          /* Xbox: on a 16-byte line, as all eight of these tables are */
    5, 4, rl_doors.links, rl_doors.functions, {
        (SceneDoors *)&rl_doors.s01, (SceneDoors *)&rl_doors.s02, (SceneDoors *)&rl_doors.s03, (SceneDoors *)&rl_doors.s04, (SceneDoors *)&rl_doors.s05,
    }, {                                        /* the two scenes that each door joins, from door 1 */
        { 1, 2 }, { 1, 3 }, { 1, 4 }, { 1, 5 },
    }, {                                        /* asked before he goes through */
        DoorCheckAtRL00Door01, DoorCheckAtRL00Door02, DoorCheckAtRL00Door03, DoorCheckAtRL00Door04,
    },
    { 4, {                                    /* scene 1 */
        { { -322.12674f, -419.35974f, 105.08268f }, 1, 1, DOOR_TYPE_DOOR, { -474.91473f, -1.332428f, 105.08268f }, DOOR_MAT_WOOD, { 0 },
          { -410.8426f, -18.117788f, 159.17067f }, { 0.0f, 0.0f, 1.0f } },
        { { -473.8302f, -419.35974f, 208.21347f }, 2, 1, DOOR_TYPE_DOOR, { -321.04218f, -1.332428f, 208.21347f }, DOOR_MAT_WOOD, { 0 },
          { -402.42944f, -18.117788f, 159.04118f }, { 0.0f, 0.0f, -1.0f } },
        { { 426.4273f, -419.35974f, 405.02515f }, 3, 1, DOOR_TYPE_DOOR, { 426.4273f, -1.332428f, 557.8131f }, DOOR_MAT_WOOD, { 0 },
          { 488.96884f, -18.117788f, 481.3127f }, { 1.0f, 0.0f, 0.0f } },
        { { -491.44318f, -419.35974f, 80.71483f }, 4, 1, DOOR_TYPE_DOOR, { -491.44318f, -1.332428f, 233.50282f }, DOOR_MAT_NONE, { 0 },
          { -428.90167f, -18.117788f, 157.0024f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 1, {                                    /* scene 2 */
        { { -36.48624f, -424.2567f, -158.91318f }, 1, 2, DOOR_TYPE_DOOR, { 121.205734f, -2.890076f, -158.91318f }, DOOR_MAT_WOOD, { 0 },
          { 47.4918f, -15.713736f, -217.953f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 1, {                                    /* scene 3 */
        { { 50.891277f, -425.86f, -168.2f }, 2, 3, DOOR_TYPE_DOOR, { -111.29126f, 0.34f, -168.2f }, DOOR_MAT_WOOD, { 0 },
          { 0.0f, -10.775248f, 3.761015f }, { 0.0f, 0.0f, 1.0f } },
    } },
    { 1, {                                    /* scene 4 */
        { { -63.320335f, -422.28772f, 80.37372f }, 3, 4, DOOR_TYPE_DOOR, { -63.320335f, -3.90303f, -77.17777f }, DOOR_MAT_WOOD, { 0 },
          { -120.27588f, -10.89352f, 26.833035f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 1, {                                    /* scene 5 */
        { { -95.05493f, -292.23523f, 80.431755f }, 4, 5, DOOR_TYPE_DOOR, { -95.05493f, -52.492447f, -65.60897f }, DOOR_MAT_NONE, { 0 },
          { -169.38411f, 0.0f, -30.90951f }, { -1.0f, 0.0f, 0.0f } },
    } },
    0
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
