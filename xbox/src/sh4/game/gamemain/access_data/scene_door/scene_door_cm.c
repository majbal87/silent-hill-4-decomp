/* sh4/game/gamemain/access_data/scene_door/scene_door_cm.c: the doors of the apartment world of the past. Only a table; game_scenelink.c reads it.
   The prototype has the same tables, without names. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "gamemain.h"
#include "scene_doors.h"

struct {
    unsigned int n_scenes;
    int n_doorlinks;
    char (*doorlinks)[2];
    DoorFunc *call_functions;
    SceneDoors *scenes[25];
    char links[55][2];
    DoorFunc functions[55];
    SCENE_DOORS(7) s01;
    SCENE_DOORS(5) s02;
    SCENE_DOORS(5) s03;
    SCENE_DOORS(3) s04;
    SCENE_DOORS(4) s05;
    SCENE_DOORS(1) s06;
    SCENE_DOORS(4) s07;
    SCENE_DOORS(2) s08;
    SCENE_DOORS(2) s09;
    SCENE_DOORS(1) s10;
    SCENE_DOORS(5) s11;
    SCENE_DOORS(5) s12;
    SCENE_DOORS(6) s13;
    SCENE_DOORS(3) s14;
    SCENE_DOORS(2) s15;
    SCENE_DOORS(3) s16;
    SCENE_DOORS(3) s17;
    SCENE_DOORS(1) s18;
    SCENE_DOORS(1) s19;
    SCENE_DOORS(6) s20;
    SCENE_DOORS(3) s21;
    SCENE_DOORS(3) s23;
    SCENE_DOORS(5) s24;
    SCENE_DOORS(1) s25;
    int no_doors;
} __declspec(align(16)) cm_doors = {          /* Xbox: on a 16-byte line, as all eight of these tables are */
    25, 55, cm_doors.links, cm_doors.functions, {
        (SceneDoors *)&cm_doors.s01, (SceneDoors *)&cm_doors.s02, (SceneDoors *)&cm_doors.s03, (SceneDoors *)&cm_doors.s04, (SceneDoors *)&cm_doors.s05,
        (SceneDoors *)&cm_doors.s06, (SceneDoors *)&cm_doors.s07, (SceneDoors *)&cm_doors.s08, (SceneDoors *)&cm_doors.s09, (SceneDoors *)&cm_doors.s10,
        (SceneDoors *)&cm_doors.s11, (SceneDoors *)&cm_doors.s12, (SceneDoors *)&cm_doors.s13, (SceneDoors *)&cm_doors.s14, (SceneDoors *)&cm_doors.s15,
        (SceneDoors *)&cm_doors.s16, (SceneDoors *)&cm_doors.s17, (SceneDoors *)&cm_doors.s18, (SceneDoors *)&cm_doors.s19, (SceneDoors *)&cm_doors.s20,
        (SceneDoors *)&cm_doors.s21, (SceneDoors *)&cm_doors.no_doors, (SceneDoors *)&cm_doors.s23, (SceneDoors *)&cm_doors.s24, (SceneDoors *)&cm_doors.s25,
    }, {                                        /* the two scenes that each door joins, from door 1 */
        { 3, 8 }, { 3, 7 }, { 3, 9 }, { 1, 3 }, { 1, 2 }, { 2, 10 }, { 2, 4 }, { 2, 5 }, { 2, 6 }, { 12, 17 },
        { 12, 16 }, { 12, 18 }, { 1, 12 }, { 1, 11 }, { 11, 19 }, { 11, 13 }, { 11, 14 }, { 11, 15 }, { 24, 23 }, { 24, 20 },
        { 24, 0 }, { 24, 15 }, { 1, 24 }, { 12, 3 }, { 16, 17 }, { 14, 13 }, { 21, 25 }, { 1, 0 }, { 1, 0 }, { 4, 0 },
        { 4, 0 }, { 5, 0 }, { 5, 0 }, { 5, 0 }, { 9, 0 }, { 7, 0 }, { 7, 0 }, { 7, 0 }, { 8, 0 }, { 17, 0 },
        { 13, 0 }, { 13, 0 }, { 13, 0 }, { 13, 0 }, { 14, 0 }, { 23, 0 }, { 23, 0 }, { 20, 0 }, { 20, 0 }, { 20, 0 },
        { 20, 0 }, { 20, 0 }, { 21, 0 }, { 21, 0 }, { 16, 0 },
    }, {                                        /* asked before he goes through */
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
    },
    { 7, {                                    /* scene 1 */
        { { -1234.0f, -480.0f, 960.0f }, 4, 1, DOOR_TYPE_DOOR, { -1234.0f, 0.0f, 1360.0f }, DOOR_MAT_STEEL, { 0 },
          { -934.0f, 0.0f, 1160.0f }, { 1.0f, 0.0f, 0.0f } },
        { { 1206.0f, -480.0f, 1360.0f }, 5, 1, DOOR_TYPE_DOOR, { 1206.0f, 0.0f, 960.0f }, DOOR_MAT_STEEL, { 0 },
          { 906.0f, 0.0f, 1160.0f }, { -1.0f, 0.0f, 0.0f } },
        { { -1234.0f, -1360.0f, 960.0f }, 13, 1, DOOR_TYPE_DOOR, { -1234.0f, -880.0f, 1360.0f }, DOOR_MAT_STEEL, { 0 },
          { -934.0f, -880.0f, 1160.0f }, { 1.0f, 0.0f, 0.0f } },
        { { 1206.0f, -1360.0f, 1360.0f }, 14, 1, DOOR_TYPE_DOOR, { 1206.0f, -880.0f, 960.0f }, DOOR_MAT_STEEL, { 0 },
          { 906.0f, -880.0f, 1160.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 1236.0f, -2240.0f, 1360.0f }, 23, 1, DOOR_TYPE_DOOR, { 1236.0f, -1760.0f, 960.0f }, DOOR_MAT_STEEL, { 0 },
          { 936.0f, -1760.0f, 1160.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 120.0f, -480.0f, 1480.0f }, 28, 1, DOOR_TYPE_DOOR, { -280.0f, 0.0f, 1480.0f }, DOOR_MAT_STEEL, { 0 },
          { -80.0f, 0.0f, 1780.0f }, { 0.0f, 0.0f, 1.0f } },
        { { 760.0f, -480.0f, 820.0f }, 29, 1, DOOR_TYPE_DOOR, { 960.0f, 0.0f, 820.0f }, DOOR_MAT_STEEL, { 0 },
          { 860.0f, 0.0f, 520.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 5, {                                    /* scene 2 */
        { { -2240.0f, -430.97546f, -200.0f }, 5, 2, DOOR_TYPE_DOOR, { -2240.0f, 0.0f, 200.0f }, DOOR_MAT_STEEL, { 0 },
          { -1940.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -390.0f, -380.0f, -320.0f }, 6, 2, DOOR_TYPE_DOOR, { -570.0f, 0.0f, -320.0f }, DOOR_MAT_WOOD, { 0 },
          { -480.0f, 0.0f, -20.0f }, { 0.0f, 0.0f, 1.0f } },
        { { -320.0f, -380.0f, 1030.0002f }, 7, 2, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 1210.0002f }, DOOR_MAT_WOOD, { 0 },
          { -20.0f, 0.0f, 1120.0002f }, { 1.0f, 0.0f, 0.0f } },
        { { -320.0f, -380.0f, 3750.0002f }, 8, 2, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 3930.0002f }, DOOR_MAT_WOOD, { 0 },
          { -20.0f, 0.0f, 3840.0002f }, { 1.0f, 0.0f, 0.0f } },
        { { -320.0f, -380.0f, 7590.0f }, 9, 2, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 7770.0f }, DOOR_MAT_WOOD, { 0 },
          { -20.0f, 0.0f, 7680.0f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 5, {                                    /* scene 3 */
        { { 320.0f, -380.0f, 3930.0f }, 1, 3, DOOR_TYPE_DOOR, { 320.0f, -4.0f, 3750.0f }, DOOR_MAT_WOOD, { 0 },
          { 200.0f, 0.0f, 3840.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 320.0f, -380.0f, 1210.0f }, 2, 3, DOOR_TYPE_DOOR, { 320.0f, -4.0f, 1030.0f }, DOOR_MAT_WOOD, { 0 },
          { 20.0f, -4.0f, 1120.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 570.0f, -380.0f, -320.0f }, 3, 3, DOOR_TYPE_DOOR, { 390.0f, -4.0f, -320.0f }, DOOR_MAT_WOOD, { 0 },
          { 480.0f, -4.0f, -20.0f }, { 0.0f, 0.0f, 1.0f } },
        { { 2240.0f, -430.97546f, 200.0f }, 4, 3, DOOR_TYPE_DOOR, { 2240.0f, -4.0f, -200.0f }, DOOR_MAT_STEEL, { 0 },
          { 1940.0f, -4.0f, 0.0f }, { -1.0f, 0.0f, 0.0f } },
        { { -320.0f, -1388.8f, 4960.0f }, 24, 3, DOOR_TYPE_NEXT, { -48.0f, -672.8f, 4960.0f }, DOOR_MAT_NONE, { 0 },
          { -184.0f, -672.8f, 4660.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 3, {                                    /* scene 4 */
        { { 957.6001f, -436.0f, 380.00015f }, 7, 4, DOOR_TYPE_DOOR, { 957.6001f, 0.0f, 220.00002f }, DOOR_MAT_WOOD, { 0 },
          { 657.6001f, 0.0f, 300.0001f }, { -1.0f, 0.0f, 0.0f } },
        { { 420.0f, -436.0f, 1420.0001f }, 30, 4, DOOR_TYPE_DOOR, { 420.0f, 0.0f, 1260.0f }, DOOR_MAT_WOOD, { 0 },
          { 120.0f, 0.0f, 1340.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 60.0f, -436.0f, 1899.9999f }, 31, 4, DOOR_TYPE_DOOR, { 60.0f, 0.0f, 2060.0f }, DOOR_MAT_WOOD, { 0 },
          { 360.0f, 0.0f, 1980.0f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 4, {                                    /* scene 5 */
        { { 1040.0f, -436.0f, 419.5512f }, 8, 5, DOOR_TYPE_DOOR, { 1040.0f, 0.0f, 259.5511f }, DOOR_MAT_WOOD, { 0 },
          { 740.0f, 0.0f, 339.55115f }, { -1.0f, 0.0f, 0.0f } },
        { { 500.0f, -436.0f, 1459.5513f }, 32, 5, DOOR_TYPE_DOOR, { 500.0f, 0.0f, 1299.551f }, DOOR_MAT_WOOD, { 0 },
          { 200.0f, 0.0f, 1379.5511f }, { -1.0f, 0.0f, 0.0f } },
        { { 140.0f, -436.0f, 1300.4487f }, 33, 5, DOOR_TYPE_DOOR, { 140.0f, 0.0f, 1460.449f }, DOOR_MAT_WOOD, { 0 },
          { 440.0f, 0.0f, 1380.4489f }, { 1.0f, 0.0f, 0.0f } },
        { { 240.44879f, -436.0f, 1600.0f }, 34, 5, DOOR_TYPE_DOOR, { 400.4489f, 0.0f, 1600.0f }, DOOR_MAT_WOOD, { 0 },
          { 320.44885f, 0.0f, 1300.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 1, {                                    /* scene 6 */
        { { 700.0f, -436.0f, 68.44891f }, 9, 6, DOOR_TYPE_DOOR, { 700.0f, 0.0f, -91.55121f }, DOOR_MAT_WOOD, { 0 },
          { 400.0f, 0.0f, -11.551147f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 4, {                                    /* scene 7 */
        { { -1100.0f, -436.0f, 95.55109f }, 2, 7, DOOR_TYPE_DOOR, { -1100.0f, 0.0f, 255.55121f }, DOOR_MAT_WOOD, { 0 },
          { -800.0f, 0.0f, 175.55115f }, { 1.0f, 0.0f, 0.0f } },
        { { -777.4787f, -436.0f, 315.64795f }, 36, 7, DOOR_TYPE_DOOR, { -617.4786f, 0.0f, 315.64795f }, DOOR_MAT_WOOD, { 0 },
          { -697.47864f, 0.0f, 15.647949f }, { 0.0f, 0.0f, -1.0f } },
        { { -220.0f, -436.0f, 1304.449f }, 37, 7, DOOR_TYPE_DOOR, { -220.0f, 0.0f, 1144.4489f }, DOOR_MAT_WOOD, { 0 },
          { -520.0f, 0.0f, 1224.449f }, { -1.0f, 0.0f, 0.0f } },
        { { -560.0f, -436.0f, 1135.551f }, 38, 7, DOOR_TYPE_DOOR, { -560.0f, 0.0f, 1295.5511f }, DOOR_MAT_WOOD, { 0 },
          { -260.0f, 0.0f, 1215.551f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 2, {                                    /* scene 8 */
        { { -942.0f, -436.0f, 498.0f }, 1, 8, DOOR_TYPE_DOOR, { -942.0f, 0.0f, 340.0f }, DOOR_MAT_WOOD, { 0 },
          { -642.0f, 0.0f, 419.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -452.0f, -436.0f, 580.0f }, 39, 8, DOOR_TYPE_DOOR, { -610.0f, 0.0f, 580.0f }, DOOR_MAT_WOOD, { 0 },
          { -531.0f, 0.0f, 280.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 2, {                                    /* scene 9 */
        { { 418.0f, -434.0f, 1020.0f }, 3, 9, DOOR_TYPE_DOOR, { 262.0f, 0.0f, 1020.0f }, DOOR_MAT_WOOD, { 0 },
          { 340.0f, 0.0f, 720.0f }, { 0.0f, 0.0f, -1.0f } },
        { { 501.0f, -434.0f, 542.0f }, 35, 9, DOOR_TYPE_DOOR, { 501.0f, 0.0f, 698.0f }, DOOR_MAT_WOOD, { 0 },
          { 201.0f, 0.0f, 620.0f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 1, {                                    /* scene 10 */
        { { -340.0f, -436.0f, 1020.0f }, 6, 10, DOOR_TYPE_DOOR, { -500.0f, 0.0f, 1020.0f }, DOOR_MAT_WOOD, { 0 },
          { -420.0f, 0.0f, 720.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 5, {                                    /* scene 11 */
        { { -2240.0f, -430.97546f, -200.0f }, 14, 11, DOOR_TYPE_DOOR, { -2240.0f, 0.0f, 200.0f }, DOOR_MAT_STEEL, { 0 },
          { -1940.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -396.0f, -380.0f, -320.0f }, 15, 11, DOOR_TYPE_DOOR, { -570.0f, 0.0f, -320.0f }, DOOR_MAT_WOOD, { 0 },
          { -483.0f, 0.0f, -20.0f }, { 0.0f, 0.0f, 1.0f } },
        { { -320.0f, -380.0f, 1036.0f }, 16, 11, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 1210.0f }, DOOR_MAT_WOOD, { 0 },
          { -20.0f, 0.0f, 1123.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -320.0f, -380.0f, 3756.0f }, 17, 11, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 3930.0f }, DOOR_MAT_WOOD, { 0 },
          { -20.0f, 0.0f, 3843.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -320.0f, -380.0f, 7596.0f }, 18, 11, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 7770.0f }, DOOR_MAT_WOOD, { 0 },
          { -20.0f, 0.0f, 7683.0f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 5, {                                    /* scene 12 */
        { { 320.0f, -380.0f, 3930.0f }, 10, 12, DOOR_TYPE_DOOR, { 320.0f, -4.0f, 3750.0f }, DOOR_MAT_WOOD, { 0 },
          { 20.0f, -4.0f, 3840.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 320.0f, -380.0f, 1210.0f }, 11, 12, DOOR_TYPE_DOOR, { 320.0f, -4.0f, 1030.0f }, DOOR_MAT_WOOD, { 0 },
          { 20.0f, -4.0f, 1120.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 570.0f, -380.0f, -320.0f }, 12, 12, DOOR_TYPE_DOOR, { 390.0f, -4.0f, -320.0f }, DOOR_MAT_WOOD, { 0 },
          { 480.0f, -4.0f, -20.0f }, { 0.0f, 0.0f, 1.0f } },
        { { 2240.0f, -430.97546f, 200.0f }, 13, 12, DOOR_TYPE_DOOR, { 2240.0f, -4.0f, -200.0f }, DOOR_MAT_STEEL, { 0 },
          { 1940.0f, -4.0f, 0.0f }, { -1.0f, 0.0f, 0.0f } },
        { { -40.0f, 0.0f, 4480.0f }, 24, 12, DOOR_TYPE_NEXT, { -320.0f, 476.0f, 4480.0f }, DOOR_MAT_NONE, { 0 },
          { -180.0f, 240.0f, 4880.0f }, { 0.0f, 0.0f, 1.0f } },
    } },
    { 6, {                                    /* scene 13 */
        { { 1280.0f, -436.0f, 419.8846f }, 16, 13, DOOR_TYPE_DOOR, { 1280.0f, 0.0f, 259.8845f }, DOOR_MAT_WOOD, { 0 },
          { 980.0f, 0.0f, 339.88455f }, { -1.0f, 0.0f, 0.0f } },
        { { -40.75406f, -321.84866f, 2240.0f }, 26, 13, DOOR_TYPE_DOOR, { 152.65677f, 0.0f, 2240.0f }, DOOR_MAT_NONE, { 0 },
          { 55.951355f, 0.0f, 1940.0f }, { 0.0f, 0.0f, -1.0f } },
        { { 800.11536f, -436.0f, 500.0f }, 41, 13, DOOR_TYPE_DOOR, { 960.1155f, 0.0f, 500.0f }, DOOR_MAT_WOOD, { 0 },
          { 880.1154f, 0.0f, 200.0f }, { 0.0f, 0.0f, -1.0f } },
        { { 740.0f, -436.0f, 1459.8846f }, 42, 13, DOOR_TYPE_DOOR, { 740.0f, 0.0f, 1299.8845f }, DOOR_MAT_WOOD, { 0 },
          { 440.0f, 0.0f, 1379.8845f }, { -1.0f, 0.0f, 0.0f } },
        { { 380.0f, -436.0f, 1320.1154f }, 43, 13, DOOR_TYPE_DOOR, { 380.0f, 0.0f, 1480.1155f }, DOOR_MAT_WOOD, { 0 },
          { 680.0f, 0.0f, 1400.1155f }, { 1.0f, 0.0f, 0.0f } },
        { { 740.0f, -436.0f, 2099.8845f }, 44, 13, DOOR_TYPE_DOOR, { 740.0f, 0.0f, 1939.8845f }, DOOR_MAT_WOOD, { 0 },
          { 440.0f, 0.0f, 2019.8845f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 3, {                                    /* scene 14 */
        { { 936.0f, -434.00003f, 196.0f }, 17, 14, DOOR_TYPE_DOOR, { 936.0f, -3.1e-05f, 356.0f }, DOOR_MAT_WOOD, { 0 },
          { 636.0f, -3.1e-05f, 276.0f }, { -1.0f, 0.0f, 0.0f } },
        { { -344.88525f, -315.00003f, -534.0f }, 26, 14, DOOR_TYPE_DOOR, { -184.88525f, -3.1e-05f, -534.0f }, DOOR_MAT_NONE, { 0 },
          { -264.88525f, -3.1e-05f, -234.0f }, { 0.0f, 0.0f, 1.0f } },
        { { 299.88525f, -434.00003f, 1560.0f }, 45, 14, DOOR_TYPE_DOOR, { 139.88525f, -3.1e-05f, 1560.0f }, DOOR_MAT_WOOD, { 0 },
          { 219.88525f, -3.1e-05f, 1260.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 2, {                                    /* scene 15 */
        { { 554.0f, -426.0f, -232.0f }, 18, 15, DOOR_TYPE_DOOR, { 554.0f, -6.0f, -72.0f }, DOOR_MAT_WOOD, { 0 },
          { 254.0f, -6.0f, -152.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 554.0f, -1300.0f, -232.0f }, 22, 15, DOOR_TYPE_DOOR, { 554.0f, -880.0f, -72.0f }, DOOR_MAT_WOOD, { 0 },
          { 254.0f, -880.0f, -152.0f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 3, {                                    /* scene 16 */
        { { -940.03735f, -434.0f, 373.55103f }, 11, 16, DOOR_TYPE_DOOR, { -940.03735f, -2.0f, 217.55103f }, DOOR_MAT_WOOD, { 0 },
          { -640.03735f, -2.0f, 295.55103f }, { 1.0f, 0.0f, 0.0f } },
        { { 396.96265f, -434.0f, 2186.551f }, 25, 16, DOOR_TYPE_DOOR, { 240.96265f, -2.0f, 2186.551f }, DOOR_MAT_NONE, { 0 },
          { 318.96265f, -2.0f, 1886.551f }, { 0.0f, 0.0f, -1.0f } },
        { { -462.0f, -434.0f, 440.0f }, 55, 16, DOOR_TYPE_DOOR, { -618.0f, -2.0f, 440.0f }, DOOR_MAT_WOOD, { 0 },
          { -540.0f, -2.0f, 140.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 3, {                                    /* scene 17 */
        { { -942.0f, -434.0f, 336.0f }, 10, 17, DOOR_TYPE_DOOR, { -942.0f, 0.0f, 182.0f }, DOOR_MAT_WOOD, { 0 },
          { -642.0f, 0.0f, 259.0f }, { 1.0f, 0.0f, 0.0f } },
        { { 247.0f, -434.0f, -550.0f }, 25, 17, DOOR_TYPE_DOOR, { 401.0f, 0.0f, -550.0f }, DOOR_MAT_NONE, { 0 },
          { 324.0f, 0.0f, -250.0f }, { 0.0f, 0.0f, 1.0f } },
        { { -463.0f, -434.0f, 400.0f }, 40, 17, DOOR_TYPE_DOOR, { -617.0f, 0.0f, 400.0f }, DOOR_MAT_WOOD, { 0 },
          { -540.0f, 0.0f, 100.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 1, {                                    /* scene 18 */
        { { 430.0f, -282.0f, 1068.0f }, 12, 18, DOOR_TYPE_DOOR, { 272.0f, 152.0f, 1068.0f }, DOOR_MAT_WOOD, { 0 },
          { 351.0f, 152.0f, 768.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 1, {                                    /* scene 19 */
        { { -256.79797f, -436.08154f, 1029.8965f }, 15, 19, DOOR_TYPE_DOOR, { -417.07263f, -0.154312f, 1029.8965f }, DOOR_MAT_WOOD, { 0 },
          { -336.9353f, -0.154312f, 729.8965f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 6, {                                    /* scene 20 */
        { { 940.0f, -436.12506f, 220.00009f }, 20, 20, DOOR_TYPE_DOOR, { 940.0f, 2.522522f, 380.13223f }, DOOR_MAT_WOOD, { 0 },
          { 640.0f, 2.522522f, 300.06616f }, { -1.0f, 0.0f, 0.0f } },
        { { 620.06604f, -436.12506f, 440.0f }, 48, 20, DOOR_TYPE_DOOR, { 459.93393f, 2.522522f, 440.0f }, DOOR_MAT_WOOD, { 0 },
          { 540.0f, 2.522522f, 140.0f }, { 0.0f, 0.0f, -1.0f } },
        { { 400.0f, -436.12506f, 1259.934f }, 49, 20, DOOR_TYPE_DOOR, { 400.0f, 2.522522f, 1420.066f }, DOOR_MAT_WOOD, { 0 },
          { 100.0f, 2.522522f, 1340.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 60.0f, -436.12506f, 1420.066f }, 50, 20, DOOR_TYPE_DOOR, { 60.0f, 2.522522f, 1259.934f }, DOOR_MAT_WOOD, { 0 },
          { 360.0f, 2.522522f, 1340.0f }, { 1.0f, 0.0f, 0.0f } },
        { { 400.0f, -436.12506f, 1899.934f }, 51, 20, DOOR_TYPE_DOOR, { 400.0f, 2.522522f, 2060.0662f }, DOOR_MAT_WOOD, { 0 },
          { 100.0f, 2.522522f, 1980.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 60.0f, -436.12506f, 2080.0662f }, 52, 20, DOOR_TYPE_DOOR, { 60.0f, 2.522522f, 1919.934f }, DOOR_MAT_WOOD, { 0 },
          { 360.0f, 2.522522f, 2000.0f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 3, {                                    /* scene 21 */
        { { 76.3999f, -422.0f, 1368.6f }, 27, 21, DOOR_TYPE_DOOR, { 76.3999f, 0.0f, 1212.6f }, DOOR_MAT_WOOD, { 0 },
          { 173.87866f, -2.0f, 1304.7656f }, { 1.0f, 0.0f, 0.0f } },
        { { 636.73535f, -422.0f, 557.6928f }, 53, 21, DOOR_TYPE_DOOR, { 480.73535f, 0.0f, 557.6928f }, DOOR_MAT_WOOD, { 0 },
          { 558.73535f, 0.0f, 257.6928f }, { 0.0f, 0.0f, -1.0f } },
        { { 936.0f, -422.0f, 329.99994f }, 54, 21, DOOR_TYPE_DOOR, { 936.0f, 0.0f, 485.99994f }, DOOR_MAT_WOOD, { 0 },
          { 636.0f, 0.0f, 407.99994f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 3, {                                    /* scene 23 */
        { { -139.89355f, -436.02072f, 1024.2158f }, 19, 23, DOOR_TYPE_DOOR, { -299.78418f, -0.01712f, 1024.2158f }, DOOR_MAT_WOOD, { 0 },
          { -219.83887f, -0.01712f, 724.2158f }, { 0.0f, 0.0f, -1.0f } },
        { { -370.0f, -436.02072f, 699.9453f }, 46, 23, DOOR_TYPE_DOOR, { -370.0f, -0.01712f, 540.0547f }, DOOR_MAT_WOOD, { 0 },
          { -70.0f, -0.01712f, 620.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -1979.9453f, -436.02072f, 150.0f }, 47, 23, DOOR_TYPE_DOOR, { -1820.0547f, -0.01712f, 150.0f }, DOOR_MAT_WOOD, { 0 },
          { -1900.0f, -0.01712f, 450.0f }, { 0.0f, 0.0f, 1.0f } },
    } },
    { 5, {                                    /* scene 24 */
        { { -396.0f, -380.0f, -320.0f }, 19, 24, DOOR_TYPE_DOOR, { -570.0f, 0.0f, -320.0f }, DOOR_MAT_WOOD, { 0 },
          { -483.0f, 0.0f, -20.0f }, { 0.0f, 0.0f, 1.0f } },
        { { -320.0f, -380.0f, 1036.0f }, 20, 24, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 1210.0f }, DOOR_MAT_WOOD, { 0 },
          { -20.0f, 0.0f, 1123.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -320.0f, -380.0f, 3756.0f }, 21, 24, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 3930.0f }, DOOR_MAT_WOOD, { 0 },
          { -20.0f, 0.0f, 3843.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -320.0f, -380.0f, 7596.0f }, 22, 24, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 7770.0f }, DOOR_MAT_WOOD, { 0 },
          { -20.0f, 0.0f, 7683.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -2240.0f, -430.97546f, -200.0f }, 23, 24, DOOR_TYPE_DOOR, { -2240.0f, 0.0f, 200.0f }, DOOR_MAT_STEEL, { 0 },
          { -1940.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 1, {                                    /* scene 25 */
        { { 340.02295f, -421.4607f, 175.73672f }, 27, 25, DOOR_TYPE_DOOR, { 340.02295f, 0.539307f, 331.73672f }, DOOR_MAT_WOOD, { 0 },
          { 40.02295f, 0.539307f, 253.73672f }, { -1.0f, 0.0f, 0.0f } },
    } },
    0
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
