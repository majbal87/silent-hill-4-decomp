/* sh4/game/gamemain/access_data/scene_door/scene_door_mz.c: the doors of the water prison. Only a table; game_scenelink.c reads it.
   The prototype has the same tables, without names; there doors 8 and 10 have mz36_to_mz40 instead of LockDoorDataMain. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "gamemain.h"
#include "scene_doors.h"

struct {
    unsigned int n_scenes;
    int n_doorlinks;
    char (*doorlinks)[2];
    DoorFunc *call_functions;
    SceneDoors *scenes[43];
    char links[42][2];
    DoorFunc functions[42];
    SCENE_DOORS(9) s01;
    SCENE_DOORS(1) s02;
    SCENE_DOORS(2) s03;
    SCENE_DOORS(1) s04;
    SCENE_DOORS(1) s05;
    SCENE_DOORS(1) s06;
    SCENE_DOORS(1) s07;
    SCENE_DOORS(1) s08;
    SCENE_DOORS(1) s09;
    SCENE_DOORS(1) s10;
    SCENE_DOORS(9) s11;
    SCENE_DOORS(1) s12;
    SCENE_DOORS(2) s13;
    SCENE_DOORS(1) s14;
    SCENE_DOORS(1) s15;
    SCENE_DOORS(1) s16;
    SCENE_DOORS(1) s17;
    SCENE_DOORS(1) s18;
    SCENE_DOORS(1) s19;
    SCENE_DOORS(1) s20;
    SCENE_DOORS(9) s21;
    SCENE_DOORS(1) s22;
    SCENE_DOORS(1) s23;
    SCENE_DOORS(1) s24;
    SCENE_DOORS(1) s25;
    SCENE_DOORS(1) s26;
    SCENE_DOORS(1) s27;
    SCENE_DOORS(1) s28;
    SCENE_DOORS(1) s29;
    SCENE_DOORS(1) s30;
    SCENE_DOORS(4) s31;
    SCENE_DOORS(3) s32;
    SCENE_DOORS(2) s33;
    SCENE_DOORS(3) s34;
    SCENE_DOORS(4) s35;
    SCENE_DOORS(2) s36;
    SCENE_DOORS(1) s37;
    SCENE_DOORS(2) s38;
    SCENE_DOORS(1) s39;
    SCENE_DOORS(3) s40;
    SCENE_DOORS(1) s41;
    SCENE_DOORS(1) s42;
    SCENE_DOORS(1) s43;
    int no_doors;
} __declspec(align(16)) mz_doors = {          /* Xbox: on a 16-byte line, as all eight of these tables are */
    43, 42, mz_doors.links, mz_doors.functions, {
        (SceneDoors *)&mz_doors.s01, (SceneDoors *)&mz_doors.s02, (SceneDoors *)&mz_doors.s03, (SceneDoors *)&mz_doors.s04, (SceneDoors *)&mz_doors.s05,
        (SceneDoors *)&mz_doors.s06, (SceneDoors *)&mz_doors.s07, (SceneDoors *)&mz_doors.s08, (SceneDoors *)&mz_doors.s09, (SceneDoors *)&mz_doors.s10,
        (SceneDoors *)&mz_doors.s11, (SceneDoors *)&mz_doors.s12, (SceneDoors *)&mz_doors.s13, (SceneDoors *)&mz_doors.s14, (SceneDoors *)&mz_doors.s15,
        (SceneDoors *)&mz_doors.s16, (SceneDoors *)&mz_doors.s17, (SceneDoors *)&mz_doors.s18, (SceneDoors *)&mz_doors.s19, (SceneDoors *)&mz_doors.s20,
        (SceneDoors *)&mz_doors.s21, (SceneDoors *)&mz_doors.s22, (SceneDoors *)&mz_doors.s23, (SceneDoors *)&mz_doors.s24, (SceneDoors *)&mz_doors.s25,
        (SceneDoors *)&mz_doors.s26, (SceneDoors *)&mz_doors.s27, (SceneDoors *)&mz_doors.s28, (SceneDoors *)&mz_doors.s29, (SceneDoors *)&mz_doors.s30,
        (SceneDoors *)&mz_doors.s31, (SceneDoors *)&mz_doors.s32, (SceneDoors *)&mz_doors.s33, (SceneDoors *)&mz_doors.s34, (SceneDoors *)&mz_doors.s35,
        (SceneDoors *)&mz_doors.s36, (SceneDoors *)&mz_doors.s37, (SceneDoors *)&mz_doors.s38, (SceneDoors *)&mz_doors.s39, (SceneDoors *)&mz_doors.s40,
        (SceneDoors *)&mz_doors.s41, (SceneDoors *)&mz_doors.s42, (SceneDoors *)&mz_doors.s43,
    }, {                                        /* the two scenes that each door joins, from door 1 */
        { 1, 34 }, { 34, 31 }, { 34, 40 }, { 31, 11 }, { 31, 21 }, { 31, 33 }, { 33, 43 }, { 35, 40 }, { 35, 37 }, { 35, 36 },
        { 36, 38 }, { 38, 39 }, { 40, 32 }, { 32, 41 }, { 1, 2 }, { 1, 4 }, { 1, 5 }, { 1, 6 }, { 1, 7 }, { 1, 8 },
        { 1, 9 }, { 1, 10 }, { 35, 3 }, { 13, 23 }, { 11, 12 }, { 11, 14 }, { 11, 15 }, { 11, 16 }, { 11, 17 }, { 11, 18 },
        { 11, 19 }, { 11, 20 }, { 21, 22 }, { 21, 24 }, { 21, 25 }, { 21, 26 }, { 21, 27 }, { 21, 28 }, { 21, 29 }, { 21, 30 },
        { 3, 13 }, { 32, 42 },
    }, {                                        /* asked before he goes through */
        0, 0, DoorCheckAtMz34, 0, 0,
        0, LockDoorDataMain, LockDoorDataMain, LockDoorDataMain, LockDoorDataMain,
        0, 0, 0, 0, 0,
        DoorCheckAtMz, DoorCheckAtMz, DoorCheckAtMz, DoorCheckAtMz, DoorCheckAtMz,
        DoorCheckAtMz, DoorCheckAtMz, LadderCheckFunc, LadderCheckFunc, DoorCheckAtMz,
        DoorCheckAtMz, DoorCheckAtMz, DoorCheckAtMz, DoorCheckAtMz, DoorCheckAtMz,
        DoorCheckAtMz, DoorCheckAtMz, DoorCheckAtMz, DoorCheckAtMz, DoorCheckAtMz,
        DoorCheckAtMz, DoorCheckAtMz, DoorCheckAtMz, DoorCheckAtMz, DoorCheckAtMz,
        LadderCheckFunc, 0,
    },
    { 9, {                                    /* scene 1 */
        { { 186.18164f, -414.4f, 2080.0f }, 1, 1, DOOR_TYPE_DOOR, { -186.2104f, 0.0f, 2080.0f }, DOOR_MAT_STEEL, { 0 },
          { -0.014374f, 0.0f, 1780.0f }, { 0.0f, 0.0f, -1.0f } },
        { { -636.58716f, -414.4f, 1294.9622f }, 15, 1, DOOR_TYPE_DOOR, { -465.52142f, 0.0f, 1365.8198f }, DOOR_MAT_STEEL, { 0 },
          { -665.85925f, 0.0f, 1607.5549f }, { -0.382683f, 0.0f, 0.92388f } },
        { { -1365.8121f, -414.4f, 465.53992f }, 16, 1, DOOR_TYPE_DOOR, { -1294.9545f, 0.0f, 636.60565f }, DOOR_MAT_STEEL, { 0 },
          { -1607.5474f, 0.0f, 665.8777f }, { -0.92388f, 0.0f, 0.382683f } },
        { { -1294.9622f, -414.4f, -636.58716f }, 17, 1, DOOR_TYPE_DOOR, { -1365.8198f, 0.0f, -465.52142f }, DOOR_MAT_STEEL, { 0 },
          { -1607.5549f, 0.0f, -665.85925f }, { -0.92388f, 0.0f, -0.382683f } },
        { { -465.53992f, -414.4f, -1365.8121f }, 18, 1, DOOR_TYPE_DOOR, { -636.60565f, 0.0f, -1294.9545f }, DOOR_MAT_STEEL, { 0 },
          { -665.8777f, 0.0f, -1607.5474f }, { -0.382683f, 0.0f, -0.92388f } },
        { { 636.58716f, -414.4f, -1294.9622f }, 19, 1, DOOR_TYPE_DOOR, { 465.52142f, 0.0f, -1365.8198f }, DOOR_MAT_STEEL, { 0 },
          { 665.85925f, 0.0f, -1607.5549f }, { 0.382683f, 0.0f, -0.92388f } },
        { { 1365.8121f, -414.4f, -465.53992f }, 20, 1, DOOR_TYPE_DOOR, { 1294.9545f, 0.0f, -636.60565f }, DOOR_MAT_STEEL, { 0 },
          { 1607.5474f, 0.0f, -665.8777f }, { 0.92388f, 0.0f, -0.382683f } },
        { { 1294.9622f, -414.4f, 636.58716f }, 21, 1, DOOR_TYPE_DOOR, { 1365.8198f, 0.0f, 465.52142f }, DOOR_MAT_STEEL, { 0 },
          { 1607.5549f, 0.0f, 665.85925f }, { 0.92388f, 0.0f, 0.382683f } },
        { { 465.53992f, -414.4f, 1365.8121f }, 22, 1, DOOR_TYPE_DOOR, { 636.60565f, 0.0f, 1294.9545f }, DOOR_MAT_STEEL, { 0 },
          { 665.8777f, 0.0f, 1607.5474f }, { 0.382683f, 0.0f, 0.92388f } },
    } },
    { 1, {                                    /* scene 2 */
        { { -636.58716f, -414.4f, 1294.9622f }, 15, 2, DOOR_TYPE_DOOR, { -465.52142f, 0.0f, 1365.8198f }, DOOR_MAT_STEEL, { 0 },
          { -436.24942f, 0.0f, 1053.227f }, { 0.382683f, 0.0f, -0.92388f } },
    } },
    { 2, {                                    /* scene 3 */
        { { -60.0f, -400.0f, -100.0f }, 23, 3, DOOR_TYPE_DOOR, { 60.0f, 0.0f, -100.0f }, DOOR_MAT_STEEL, { 0 },
          { 0.0f, 0.0f, -400.0f }, { 0.0f, 0.0f, -1.0f } },
        { { -60.0f, -800.0f, -100.0f }, 41, 3, DOOR_TYPE_DOOR, { 60.0f, -400.0f, -100.0f }, DOOR_MAT_STEEL, { 0 },
          { 0.0f, -400.0f, -400.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 1, {                                    /* scene 4 */
        { { -1365.8121f, -414.4f, 465.53992f }, 16, 4, DOOR_TYPE_DOOR, { -1294.9545f, 0.0f, 636.60565f }, DOOR_MAT_STEEL, { 0 },
          { -1220.0f, 0.0f, 500.0f }, { 0.92388f, 0.0f, -0.382683f } },
    } },
    { 1, {                                    /* scene 5 */
        { { -1294.9622f, -414.4f, -636.58716f }, 17, 5, DOOR_TYPE_DOOR, { -1365.8198f, 0.0f, -465.52142f }, DOOR_MAT_STEEL, { 0 },
          { -1053.227f, 0.0f, -436.24942f }, { 0.92388f, 0.0f, 0.382683f } },
    } },
    { 1, {                                    /* scene 6 */
        { { -465.53992f, -414.4f, -1365.8121f }, 18, 6, DOOR_TYPE_DOOR, { -636.60565f, 0.0f, -1294.9545f }, DOOR_MAT_STEEL, { 0 },
          { -500.0f, 0.0f, -1220.0f }, { 0.382683f, 0.0f, 0.92388f } },
    } },
    { 1, {                                    /* scene 7 */
        { { 636.58716f, -414.4f, -1294.9622f }, 19, 7, DOOR_TYPE_DOOR, { 465.52142f, 0.0f, -1365.8198f }, DOOR_MAT_STEEL, { 0 },
          { 436.24942f, 0.0f, -1053.227f }, { -0.382683f, 0.0f, 0.92388f } },
    } },
    { 1, {                                    /* scene 8 */
        { { 1365.8121f, -414.4f, -465.53992f }, 20, 8, DOOR_TYPE_DOOR, { 1294.9545f, 0.0f, -636.60565f }, DOOR_MAT_STEEL, { 0 },
          { 1053.2192f, 0.0f, -436.26785f }, { -0.92388f, 0.0f, 0.382683f } },
    } },
    { 1, {                                    /* scene 9 */
        { { 1294.9622f, -414.4f, 636.58716f }, 21, 9, DOOR_TYPE_DOOR, { 1365.8198f, 0.0f, 465.52142f }, DOOR_MAT_STEEL, { 0 },
          { 1220.0f, 0.0f, 500.0f }, { -0.92388f, 0.0f, -0.382683f } },
    } },
    { 1, {                                    /* scene 10 */
        { { 465.53992f, -414.4f, 1365.8121f }, 22, 10, DOOR_TYPE_DOOR, { 636.60565f, 0.0f, 1294.9545f }, DOOR_MAT_STEEL, { 0 },
          { 436.26785f, 0.0f, 1053.2192f }, { -0.382683f, 0.0f, -0.92388f } },
    } },
    { 9, {                                    /* scene 11 */
        { { 186.18164f, -414.4f, 2080.0f }, 4, 11, DOOR_TYPE_DOOR, { -186.2104f, 0.0f, 2080.0f }, DOOR_MAT_STEEL, { 0 },
          { -0.014374f, 0.0f, 1780.0f }, { 0.0f, 0.0f, -1.0f } },
        { { -636.58716f, -414.4f, 1294.9622f }, 25, 11, DOOR_TYPE_DOOR, { -465.52142f, 0.0f, 1365.8198f }, DOOR_MAT_STEEL, { 0 },
          { -665.85925f, 0.0f, 1607.5549f }, { -0.382683f, 0.0f, 0.92388f } },
        { { -1365.8121f, -414.4f, 465.53992f }, 26, 11, DOOR_TYPE_DOOR, { -1294.9545f, 0.0f, 636.60565f }, DOOR_MAT_STEEL, { 0 },
          { -1607.5474f, 0.0f, 665.8777f }, { -0.92388f, 0.0f, 0.382683f } },
        { { -1294.9622f, -414.4f, -636.58716f }, 27, 11, DOOR_TYPE_DOOR, { -1365.8198f, 0.0f, -465.52142f }, DOOR_MAT_STEEL, { 0 },
          { -1607.5549f, 0.0f, -665.85925f }, { -0.92388f, 0.0f, -0.382683f } },
        { { -465.53992f, -414.4f, -1365.8121f }, 28, 11, DOOR_TYPE_DOOR, { -636.60565f, 0.0f, -1294.9545f }, DOOR_MAT_STEEL, { 0 },
          { -665.8777f, 0.0f, -1607.5474f }, { -0.382683f, 0.0f, -0.92388f } },
        { { 636.58716f, -414.4f, -1294.9622f }, 29, 11, DOOR_TYPE_DOOR, { 465.52142f, 0.0f, -1365.8198f }, DOOR_MAT_STEEL, { 0 },
          { 665.85925f, 0.0f, -1607.5549f }, { 0.382683f, 0.0f, -0.92388f } },
        { { 1365.8121f, -414.4f, -465.53992f }, 30, 11, DOOR_TYPE_DOOR, { 1294.9545f, 0.0f, -636.60565f }, DOOR_MAT_STEEL, { 0 },
          { 1607.5474f, 0.0f, -665.8777f }, { 0.92388f, 0.0f, -0.382683f } },
        { { 1294.9622f, -414.4f, 636.58716f }, 31, 11, DOOR_TYPE_DOOR, { 1365.8198f, 0.0f, 465.52142f }, DOOR_MAT_STEEL, { 0 },
          { 1607.5549f, 0.0f, 665.85925f }, { 0.92388f, 0.0f, 0.382683f } },
        { { 465.53992f, -414.4f, 1365.8121f }, 32, 11, DOOR_TYPE_DOOR, { 636.60565f, 0.0f, 1294.9545f }, DOOR_MAT_STEEL, { 0 },
          { 665.8777f, 0.0f, 1607.5474f }, { 0.382683f, 0.0f, 0.92388f } },
    } },
    { 1, {                                    /* scene 12 */
        { { -636.58716f, -414.4f, 1294.9622f }, 25, 12, DOOR_TYPE_DOOR, { -465.52142f, 0.0f, 1365.8198f }, DOOR_MAT_STEEL, { 0 },
          { -436.24942f, 0.0f, 1053.227f }, { 0.382683f, 0.0f, -0.92388f } },
    } },
    { 2, {                                    /* scene 13 */
        { { -60.0f, -800.0f, -100.0f }, 24, 13, DOOR_TYPE_DOOR, { 60.0f, -400.0f, -100.0f }, DOOR_MAT_STEEL, { 0 },
          { 0.0f, -400.0f, -400.0f }, { 0.0f, 0.0f, -1.0f } },
        { { -60.0f, -400.0f, -100.0f }, 41, 13, DOOR_TYPE_DOOR, { 60.0f, 0.0f, -100.0f }, DOOR_MAT_STEEL, { 0 },
          { 0.0f, 0.0f, -400.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 1, {                                    /* scene 14 */
        { { -1365.8121f, -414.4f, 465.53992f }, 26, 14, DOOR_TYPE_DOOR, { -1294.9545f, 0.0f, 636.60565f }, DOOR_MAT_STEEL, { 0 },
          { -1220.0f, 0.0f, 500.0f }, { 0.92388f, 0.0f, -0.382683f } },
    } },
    { 1, {                                    /* scene 15 */
        { { -1294.9622f, -414.4f, -636.58716f }, 27, 15, DOOR_TYPE_DOOR, { -1365.8198f, 0.0f, -465.52142f }, DOOR_MAT_STEEL, { 0 },
          { -1220.0f, 0.0f, -500.0f }, { 0.92388f, 0.0f, 0.382683f } },
    } },
    { 1, {                                    /* scene 16 */
        { { -465.53995f, -414.4001f, -1365.8121f }, 28, 16, DOOR_TYPE_DOOR, { -636.6056f, 0.0f, -1294.9546f }, DOOR_MAT_STEEL, { 0 },
          { -436.26785f, 0.0f, -1053.2192f }, { 0.382683f, 0.0f, 0.92388f } },
    } },
    { 1, {                                    /* scene 17 */
        { { 636.58716f, -414.4f, -1294.9622f }, 29, 17, DOOR_TYPE_DOOR, { 465.52142f, 0.0f, -1365.8198f }, DOOR_MAT_STEEL, { 0 },
          { 436.24942f, 0.0f, -1053.227f }, { -0.382683f, 0.0f, 0.92388f } },
    } },
    { 1, {                                    /* scene 18 */
        { { 1365.8121f, -414.4f, -465.53992f }, 30, 18, DOOR_TYPE_DOOR, { 1294.9545f, 0.0f, -636.60565f }, DOOR_MAT_STEEL, { 0 },
          { 1220.0f, 0.0f, -500.0f }, { -0.92388f, 0.0f, 0.382683f } },
    } },
    { 1, {                                    /* scene 19 */
        { { 1294.9622f, -414.4f, 636.58716f }, 31, 19, DOOR_TYPE_DOOR, { 1365.8198f, 0.0f, 465.52142f }, DOOR_MAT_STEEL, { 0 },
          { 1220.0f, 0.0f, 500.0f }, { -0.92388f, 0.0f, -0.382683f } },
    } },
    { 1, {                                    /* scene 20 */
        { { 465.53992f, -414.4f, 1365.8121f }, 32, 20, DOOR_TYPE_DOOR, { 636.60565f, 0.0f, 1294.9545f }, DOOR_MAT_STEEL, { 0 },
          { 500.0f, 0.0f, 1220.0f }, { -0.382683f, 0.0f, -0.92388f } },
    } },
    { 9, {                                    /* scene 21 */
        { { 186.18164f, -414.4f, 2080.0f }, 5, 21, DOOR_TYPE_DOOR, { -186.2104f, 0.0f, 2080.0f }, DOOR_MAT_STEEL, { 0 },
          { -0.014374f, 0.0f, 1780.0f }, { 0.0f, 0.0f, -1.0f } },
        { { -636.58716f, -414.4f, 1294.9622f }, 33, 21, DOOR_TYPE_DOOR, { -465.52142f, 0.0f, 1365.8198f }, DOOR_MAT_STEEL, { 0 },
          { -665.85925f, 0.0f, 1607.5549f }, { -0.382683f, 0.0f, 0.92388f } },
        { { -1365.8121f, -414.4f, 465.53992f }, 34, 21, DOOR_TYPE_DOOR, { -1294.9545f, 0.0f, 636.60565f }, DOOR_MAT_STEEL, { 0 },
          { -1607.5474f, 0.0f, 665.8777f }, { -0.92388f, 0.0f, 0.382683f } },
        { { -1294.9622f, -414.4f, -636.58716f }, 35, 21, DOOR_TYPE_DOOR, { -1365.8198f, 0.0f, -465.52142f }, DOOR_MAT_STEEL, { 0 },
          { -1607.5549f, 0.0f, -665.85925f }, { -0.92388f, 0.0f, -0.382683f } },
        { { -465.53992f, -414.4f, -1365.8121f }, 36, 21, DOOR_TYPE_DOOR, { -636.60565f, 0.0f, -1294.9545f }, DOOR_MAT_STEEL, { 0 },
          { -665.8777f, 0.0f, -1607.5474f }, { -0.382683f, 0.0f, -0.92388f } },
        { { 636.58716f, -414.4f, -1294.9622f }, 37, 21, DOOR_TYPE_DOOR, { 465.52142f, 0.0f, -1365.8198f }, DOOR_MAT_STEEL, { 0 },
          { 665.85925f, 0.0f, -1607.5549f }, { 0.382683f, 0.0f, -0.92388f } },
        { { 1365.8121f, -414.4f, -465.53992f }, 38, 21, DOOR_TYPE_DOOR, { 1294.9545f, 0.0f, -636.60565f }, DOOR_MAT_STEEL, { 0 },
          { 1607.5474f, 0.0f, -665.8777f }, { 0.92388f, 0.0f, -0.382683f } },
        { { 1294.9622f, -414.4f, 636.58716f }, 39, 21, DOOR_TYPE_DOOR, { 1365.8198f, 0.0f, 465.52142f }, DOOR_MAT_STEEL, { 0 },
          { 1607.5549f, 0.0f, 665.85925f }, { 0.92388f, 0.0f, 0.382683f } },
        { { 465.53992f, -414.4f, 1365.8121f }, 40, 21, DOOR_TYPE_DOOR, { 636.60565f, 0.0f, 1294.9545f }, DOOR_MAT_STEEL, { 0 },
          { 665.8777f, 0.0f, 1607.5474f }, { 0.382683f, 0.0f, 0.92388f } },
    } },
    { 1, {                                    /* scene 22 */
        { { -636.58716f, -414.4f, 1294.9622f }, 33, 22, DOOR_TYPE_DOOR, { -465.52142f, 0.0f, 1365.8198f }, DOOR_MAT_STEEL, { 0 },
          { -436.24942f, 0.0f, 1053.227f }, { 0.382683f, 0.0f, -0.92388f } },
    } },
    { 1, {                                    /* scene 23 */
        { { -60.0f, -800.0f, -100.0f }, 24, 23, DOOR_TYPE_DOOR, { 60.0f, 0.0f, -100.0f }, DOOR_MAT_STEEL, { 0 },
          { 0.0f, 0.0f, -400.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 1, {                                    /* scene 24 */
        { { -1365.8121f, -414.4f, 465.53992f }, 34, 24, DOOR_TYPE_DOOR, { -1294.9545f, 0.0f, 636.60565f }, DOOR_MAT_STEEL, { 0 },
          { -1053.2192f, 0.0f, 436.26785f }, { 0.92388f, 0.0f, -0.382683f } },
    } },
    { 1, {                                    /* scene 25 */
        { { -1294.9622f, -414.4f, -636.58716f }, 35, 25, DOOR_TYPE_DOOR, { -1365.8198f, 0.0f, -465.52142f }, DOOR_MAT_STEEL, { 0 },
          { -1220.0f, 0.0f, -500.0f }, { 0.92388f, 0.0f, 0.382683f } },
    } },
    { 1, {                                    /* scene 26 */
        { { -465.53992f, -414.4f, -1365.8121f }, 36, 26, DOOR_TYPE_DOOR, { -636.60565f, 0.0f, -1294.9545f }, DOOR_MAT_STEEL, { 0 },
          { -436.26785f, 0.0f, -1053.2192f }, { 0.382683f, 0.0f, 0.92388f } },
    } },
    { 1, {                                    /* scene 27 */
        { { 636.58716f, -414.4f, -1294.9622f }, 37, 27, DOOR_TYPE_DOOR, { 465.52142f, 0.0f, -1365.8198f }, DOOR_MAT_STEEL, { 0 },
          { 436.24942f, 0.0f, -1053.227f }, { -0.382683f, 0.0f, 0.92388f } },
    } },
    { 1, {                                    /* scene 28 */
        { { 1365.8121f, -414.4f, -465.53992f }, 38, 28, DOOR_TYPE_DOOR, { 1294.9545f, 0.0f, -636.60565f }, DOOR_MAT_STEEL, { 0 },
          { 1220.0f, 0.0f, -500.0f }, { -0.92388f, 0.0f, 0.382683f } },
    } },
    { 1, {                                    /* scene 29 */
        { { 1294.9622f, -414.4f, 636.58716f }, 39, 29, DOOR_TYPE_DOOR, { 1365.8198f, 0.0f, 465.52142f }, DOOR_MAT_STEEL, { 0 },
          { 1220.0f, 0.0f, 500.0f }, { -0.92388f, 0.0f, -0.382683f } },
    } },
    { 1, {                                    /* scene 30 */
        { { 465.53992f, -414.4f, 1365.8121f }, 40, 30, DOOR_TYPE_DOOR, { 636.60565f, 0.0f, 1294.9545f }, DOOR_MAT_STEEL, { 0 },
          { 436.26785f, 0.0f, 1053.2192f }, { -0.382683f, 0.0f, -0.92388f } },
    } },
    { 4, {                                    /* scene 31 */
        { { -480.0f, 816.06006f, -180.0f }, 2, 31, DOOR_TYPE_DOOR, { -480.0f, 1256.06f, 20.0f }, DOOR_MAT_STEEL, { 0 },
          { -780.0f, 1256.06f, -80.0f }, { -1.0f, 0.0f, 0.0f } },
        { { -186.18164f, -398.3406f, -240.0f }, 4, 31, DOOR_TYPE_DOOR, { 186.2104f, -3.939941f, -240.0f }, DOOR_MAT_STEEL, { 0 },
          { 0.014374f, -3.939941f, 60.0f }, { 0.0f, 0.0f, 1.0f } },
        { { -186.18164f, -1678.3406f, -240.0f }, 5, 31, DOOR_TYPE_DOOR, { 186.2104f, -1283.94f, -240.0f }, DOOR_MAT_STEEL, { 0 },
          { 0.014374f, -1283.94f, 60.0f }, { 0.0f, 0.0f, 1.0f } },
        { { -300.0f, -3113.9407f, -240.0f }, 6, 31, DOOR_TYPE_DOOR, { 200.0f, -2543.94f, -240.0f }, DOOR_MAT_LARGE, { 0 },
          { -50.0f, -2543.94f, 60.0f }, { 0.0f, 0.0f, 1.0f } },
    } },
    { 3, {                                    /* scene 32 */
        { { 10.963754f, -1094.1433f, 3827.2021f }, 13, 32, DOOR_TYPE_DOOR, { 10.963754f, -640.0f, 4012.537f }, DOOR_MAT_STEEL, { 0 },
          { 310.96375f, -640.0f, 3919.8696f }, { 1.0f, 0.0f, 0.0f } },
        { { -1867.9757f, -496.00024f, -138.64386f }, 14, 32, DOOR_TYPE_DOOR, { -1732.5956f, -79.999756f, -274.02362f }, DOOR_MAT_STEEL, { 0 },
          { -1588.1536f, -79.999756f, 5.798355f }, { 0.707107f, 0.0f, 0.707107f } },
        { { -1867.9757f, -496.00024f, -138.64386f }, 42, 32, DOOR_TYPE_DOOR, { -1732.5956f, -79.999756f, -274.02362f }, DOOR_MAT_STEEL, { 0 },
          { -1588.1536f, -79.999756f, 5.798355f }, { 0.707107f, 0.0f, 0.707107f } },
    } },
    { 2, {                                    /* scene 33 */
        { { 390.18066f, -570.0f, 521.56995f }, 6, 33, DOOR_TYPE_DOOR, { -390.18066f, 0.0f, 521.56995f }, DOOR_MAT_LARGE, { 0 },
          { 0.0f, 0.0f, 221.56995f }, { 0.0f, 0.0f, -1.0f } },
        { { -93.71217f, -570.0f, -800.0f }, 7, 33, DOOR_TYPE_DOOR, { 93.71217f, -160.0f, -800.0f }, DOOR_MAT_STEEL, { 0 },
          { 0.0f, -160.0f, -500.0f }, { 0.0f, 0.0f, 1.0f } },
    } },
    { 3, {                                    /* scene 34 */
        { { -186.18164f, -415.40002f, -640.0f }, 1, 34, DOOR_TYPE_DOOR, { 187.20358f, 0.0f, -640.0f }, DOOR_MAT_STEEL, { 0 },
          { 0.510971f, 0.0f, -340.0f }, { 0.0f, 0.0f, 1.0f } },
        { { -476.3142f, -415.40002f, -385.0f }, 2, 34, DOOR_TYPE_DOOR, { -476.3142f, 0.0f, -575.0f }, DOOR_MAT_STEEL, { 0 },
          { -176.31421f, 0.0f, -480.0f }, { 1.0f, 0.0f, 0.0f } },
        { { 477.2499f, -415.40002f, -575.0f }, 3, 34, DOOR_TYPE_DOOR, { 477.2499f, 0.0f, -385.0f }, DOOR_MAT_STEEL, { 0 },
          { 177.24991f, 0.0f, -480.0f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 4, {                                    /* scene 35 */
        { { 186.1817f, -414.4f, 1828.4304f }, 8, 35, DOOR_TYPE_DOOR, { -186.2104f, 0.0f, 1828.4304f }, DOOR_MAT_STEEL, { 0 },
          { -0.014343f, 0.0f, 1528.4304f }, { 0.0f, 0.0f, -1.0f } },
        { { 320.0f, -414.4f, 933.8183f }, 9, 35, DOOR_TYPE_DOOR, { 320.0f, 0.0f, 1306.2104f }, DOOR_MAT_STEEL, { 0 },
          { 20.0f, 0.0f, 1120.0144f }, { -1.0f, 0.0f, 0.0f } },
        { { -320.0f, -414.4f, 1306.1816f }, 10, 35, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 933.7896f }, DOOR_MAT_STEEL, { 0 },
          { -20.0f, 0.0f, 1119.9856f }, { 1.0f, 0.0f, 0.0f } },
        { { -53.600002f, -800.0f, -320.0f }, 23, 35, DOOR_TYPE_DOOR, { 53.600002f, 0.0f, -320.0f }, DOOR_MAT_STEEL, { 0 },
          { 0.0f, 0.0f, -20.0f }, { 0.0f, 0.0f, 1.0f } },
    } },
    { 2, {                                    /* scene 36 */
        { { 316.5874f, -414.4f, 906.21045f }, 10, 36, DOOR_TYPE_DOOR, { 316.5874f, 0.0f, 533.81836f }, DOOR_MAT_STEEL, { 0 },
          { 16.587402f, 0.0f, 720.0144f }, { -1.0f, 0.0f, 0.0f } },
        { { -453.77856f, -414.4f, -636.5874f }, 11, 36, DOOR_TYPE_DOOR, { -826.17065f, 0.0f, -636.5874f }, DOOR_MAT_STEEL, { 0 },
          { -640.0f, 0.0f, -370.0f }, { 0.0f, 0.0f, 1.0f } },
    } },
    { 1, {                                    /* scene 37 */
        { { -796.5874f, -414.4f, 692.81836f }, 9, 37, DOOR_TYPE_DOOR, { -796.5874f, 0.0f, 1066.2103f }, DOOR_MAT_STEEL, { 0 },
          { -496.5874f, 0.0f, 879.51434f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 2, {                                    /* scene 38 */
        { { 26.181702f, -414.4f, 560.0f }, 11, 38, DOOR_TYPE_DOOR, { -346.2104f, 0.0f, 560.0f }, DOOR_MAT_STEEL, { 0 },
          { -160.01434f, 0.0f, 260.0f }, { 0.0f, 0.0f, -1.0f } },
        { { 1200.0f, -414.4f, -986.1707f }, 12, 38, DOOR_TYPE_DOOR, { 1200.0f, 0.0f, -613.7786f }, DOOR_MAT_STEEL, { 0 },
          { 900.0f, 0.0f, -799.9747f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 1, {                                    /* scene 39 */
        { { -160.0f, -415.40002f, -106.18164f }, 12, 39, DOOR_TYPE_DOOR, { -160.0f, 0.0f, 266.21033f }, DOOR_MAT_STEEL, { 0 },
          { 140.0f, 0.0f, 80.01434f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 3, {                                    /* scene 40 */
        { { 400.0f, -1695.1598f, -142.56104f }, 3, 40, DOOR_TYPE_DOOR, { 400.0f, -1260.8947f, 42.773605f }, DOOR_MAT_STEEL, { 0 },
          { 700.0f, -1260.8947f, -49.893715f }, { 1.0f, 0.0f, 0.0f } },
        { { -266.1817f, -414.4f, -240.0f }, 8, 40, DOOR_TYPE_DOOR, { 106.21031f, 0.0f, -240.0f }, DOOR_MAT_STEEL, { 0 },
          { -79.98569f, 0.0f, 60.0f }, { 0.0f, 0.0f, 1.0f } },
        { { -80.0f, 830.0611f, 92.076904f }, 13, 40, DOOR_TYPE_DOOR, { -80.0f, 1264.3264f, -93.25774f }, DOOR_MAT_STEEL, { 0 },
          { -380.0f, 1264.3264f, -0.590416f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 1, {                                    /* scene 41 */
        { { 2199.541f, -496.06168f, 2331.2847f }, 14, 41, DOOR_TYPE_DOOR, { 2331.1975f, -79.661575f, 2199.625f }, DOOR_MAT_STEEL, { 0 },
          { 2053.237f, -79.661575f, 2053.3228f }, { -0.707107f, 0.0f, -0.707107f } },
    } },
    { 1, {                                    /* scene 42 */
        { { 2199.541f, -496.06168f, 2331.2847f }, 42, 42, DOOR_TYPE_DOOR, { 2331.1975f, -79.661575f, 2199.625f }, DOOR_MAT_STEEL, { 0 },
          { 2053.237f, -79.661575f, 2053.3228f }, { -0.707107f, 0.0f, -0.707107f } },
    } },
    { 1, {                                    /* scene 43 */
        { { 93.03589f, -415.40002f, 626.278f }, 7, 43, DOOR_TYPE_DOOR, { -93.15674f, 0.0f, 626.278f }, DOOR_MAT_STEEL, { 0 },
          { -0.060425f, 0.0f, 326.278f }, { 0.0f, 0.0f, -1.0f } },
    } },
    0
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
