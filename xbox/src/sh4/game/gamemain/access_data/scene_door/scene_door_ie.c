/* sh4/game/gamemain/access_data/scene_door/scene_door_ie.c: the doors of the apartment world. Only a table; game_scenelink.c reads it.
   The prototype has the same tables, without names. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "gamemain.h"
#include "scene_doors.h"

struct {
    unsigned int n_scenes;
    int n_doorlinks;
    char (*doorlinks)[2];
    DoorFunc *call_functions;
    SceneDoors *scenes[24];
    char links[44][2];
    DoorFunc functions[44];
    SCENE_DOORS(7) s01;
    SCENE_DOORS(5) s02;
    SCENE_DOORS(4) s03;
    SCENE_DOORS(3) s04;
    SCENE_DOORS(4) s05;
    SCENE_DOORS(1) s06;
    SCENE_DOORS(4) s07;
    SCENE_DOORS(2) s08;
    SCENE_DOORS(2) s09;
    SCENE_DOORS(1) s10;
    SCENE_DOORS(5) s11;
    SCENE_DOORS(4) s12;
    SCENE_DOORS(5) s13;
    SCENE_DOORS(2) s14;
    SCENE_DOORS(1) s15;
    SCENE_DOORS(2) s16;
    SCENE_DOORS(2) s17;
    SCENE_DOORS(1) s18;
    SCENE_DOORS(1) s19;
    SCENE_DOORS(1) s20;
    SCENE_DOORS(1) s22;
    SCENE_DOORS(3) s23;
    SCENE_DOORS(5) s24;
    int no_doors;
} __declspec(align(16)) ie_doors = {          /* Xbox: on a 16-byte line, as all eight of these tables are */
    24, 44, ie_doors.links, ie_doors.functions, {
        (SceneDoors *)&ie_doors.s01, (SceneDoors *)&ie_doors.s02, (SceneDoors *)&ie_doors.s03, (SceneDoors *)&ie_doors.s04, (SceneDoors *)&ie_doors.s05,
        (SceneDoors *)&ie_doors.s06, (SceneDoors *)&ie_doors.s07, (SceneDoors *)&ie_doors.s08, (SceneDoors *)&ie_doors.s09, (SceneDoors *)&ie_doors.s10,
        (SceneDoors *)&ie_doors.s11, (SceneDoors *)&ie_doors.s12, (SceneDoors *)&ie_doors.s13, (SceneDoors *)&ie_doors.s14, (SceneDoors *)&ie_doors.s15,
        (SceneDoors *)&ie_doors.s16, (SceneDoors *)&ie_doors.s17, (SceneDoors *)&ie_doors.s18, (SceneDoors *)&ie_doors.s19, (SceneDoors *)&ie_doors.s20,
        (SceneDoors *)&ie_doors.no_doors, (SceneDoors *)&ie_doors.s22, (SceneDoors *)&ie_doors.s23, (SceneDoors *)&ie_doors.s24,
    }, {                                        /* the two scenes that each door joins, from door 1 */
        { 3, 8 }, { 3, 7 }, { 3, 9 }, { 1, 3 }, { 1, 2 }, { 2, 10 }, { 2, 4 }, { 2, 5 }, { 2, 6 }, { 12, 17 },
        { 12, 16 }, { 12, 18 }, { 1, 12 }, { 1, 11 }, { 11, 19 }, { 11, 13 }, { 11, 14 }, { 11, 15 }, { 24, 23 }, { 24, 20 },
        { 24, 24 }, { 24, 22 }, { 1, 24 }, { 1, 1 }, { 1, 1 }, { 4, 4 }, { 4, 4 }, { 5, 5 }, { 5, 5 }, { 5, 5 },
        { 9, 9 }, { 7, 7 }, { 7, 7 }, { 7, 7 }, { 8, 8 }, { 13, 13 }, { 13, 13 }, { 13, 13 }, { 13, 13 }, { 14, 14 },
        { 16, 16 }, { 17, 17 }, { 23, 23 }, { 23, 23 },
    }, {                                        /* asked before he goes through */
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, DoorCheckAtIe24Door20,
        DoorCheckAtIe24Door21, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0,
    },
    { 7, {                                    /* scene 1 */
        { { -1234.0f, -480.0f, 960.0f }, 4, 1, DOOR_TYPE_DOOR, { -1234.0f, 0.0f, 1360.0f }, DOOR_MAT_STEEL, { 0 },
          { -934.0f, 0.0f, 1160.0f }, { 1.0f, 0.0f, 0.0f } },
        { { 1208.0f, -480.0f, 1360.0f }, 5, 1, DOOR_TYPE_DOOR, { 1208.0f, 0.0f, 960.0f }, DOOR_MAT_STEEL, { 0 },
          { 908.0f, 0.0f, 1160.0f }, { -1.0f, 0.0f, 0.0f } },
        { { -1234.0f, -1360.0f, 960.0f }, 13, 1, DOOR_TYPE_DOOR, { -1234.0f, -880.0f, 1360.0f }, DOOR_MAT_STEEL, { 0 },
          { -934.0f, -880.0f, 1160.0f }, { 1.0f, 0.0f, 0.0f } },
        { { 1208.0f, -1360.0f, 1360.0f }, 14, 1, DOOR_TYPE_DOOR, { 1208.0f, -880.0f, 960.0f }, DOOR_MAT_STEEL, { 0 },
          { 908.0f, -880.0f, 1160.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 1234.0f, -2240.0f, 1360.0f }, 23, 1, DOOR_TYPE_DOOR, { 1234.0f, -1760.0f, 960.0f }, DOOR_MAT_STEEL, { 0 },
          { 934.0f, -1760.0f, 1160.0f }, { -1.0f, 0.0f, 0.0f } },
        { { -280.0f, -480.0f, 1480.0f }, 24, 1, DOOR_TYPE_DOOR, { 120.0f, 0.0f, 1480.0f }, DOOR_MAT_STEEL, { 0 },
          { -80.0f, 0.0f, 1180.0f }, { 0.0f, 0.0f, -1.0f } },
        { { 960.0f, -440.0f, 840.0f }, 25, 1, DOOR_TYPE_DOOR, { 760.0f, 0.0f, 840.0f }, DOOR_MAT_STEEL, { 0 },
          { 860.0f, 0.0f, 1140.0f }, { 0.0f, 0.0f, 1.0f } },
    } },
    { 5, {                                    /* scene 2 */
        { { -2240.0f, -430.97546f, -200.0f }, 5, 2, DOOR_TYPE_DOOR, { -2240.0f, 0.0f, 200.0f }, DOOR_MAT_STEEL, { 0 },
          { -1940.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -390.0f, -380.0f, -320.0f }, 6, 2, DOOR_TYPE_DOOR, { -570.0f, 0.0f, -320.0f }, DOOR_MAT_STEEL, { 0 },
          { -480.0f, 0.0f, -20.0f }, { 0.0f, 0.0f, 1.0f } },
        { { -320.0f, -380.0f, 1030.0002f }, 7, 2, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 1210.0002f }, DOOR_MAT_STEEL, { 0 },
          { -20.0f, 0.0f, 1120.0002f }, { 1.0f, 0.0f, 0.0f } },
        { { -320.0f, -380.0f, 3750.0002f }, 8, 2, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 3930.0002f }, DOOR_MAT_STEEL, { 0 },
          { -20.0f, 0.0f, 3840.0002f }, { 1.0f, 0.0f, 0.0f } },
        { { -320.0f, -380.0f, 7590.0f }, 9, 2, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 7770.0f }, DOOR_MAT_STEEL, { 0 },
          { -20.0f, 0.0f, 7680.0f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 4, {                                    /* scene 3 */
        { { 320.0f, -380.0f, 3930.0f }, 1, 3, DOOR_TYPE_DOOR, { 320.0f, -4.0f, 3750.0f }, DOOR_MAT_STEEL, { 0 },
          { 20.0f, -4.0f, 3840.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 320.0f, -380.0f, 1210.0f }, 2, 3, DOOR_TYPE_DOOR, { 320.0f, -4.0f, 1030.0f }, DOOR_MAT_STEEL, { 0 },
          { 20.0f, -4.0f, 1120.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 570.0f, -380.0f, -320.0f }, 3, 3, DOOR_TYPE_DOOR, { 390.0f, -4.0f, -320.0f }, DOOR_MAT_STEEL, { 0 },
          { 480.0f, -4.0f, -20.0f }, { 0.0f, 0.0f, 1.0f } },
        { { 2240.0f, -430.97546f, 200.0f }, 4, 3, DOOR_TYPE_DOOR, { 2240.0f, -4.0f, -200.0f }, DOOR_MAT_STEEL, { 0 },
          { 1940.0f, -4.0f, 0.0f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 3, {                                    /* scene 4 */
        { { 956.0f, -436.0f, 420.00015f }, 7, 4, DOOR_TYPE_DOOR, { 956.0f, 0.0f, 260.0f }, DOOR_MAT_STEEL, { 0 },
          { 656.0f, 0.0f, 340.00006f }, { -1.0f, 0.0f, 0.0f } },
        { { 420.0f, -436.0f, 1460.0001f }, 26, 4, DOOR_TYPE_DOOR, { 420.0f, 0.0f, 1300.0f }, DOOR_MAT_STEEL, { 0 },
          { 120.0f, 0.0f, 1380.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 80.0f, -436.0f, 1939.9999f }, 27, 4, DOOR_TYPE_DOOR, { 80.0f, 0.0f, 2100.0f }, DOOR_MAT_STEEL, { 0 },
          { 380.0f, 0.0f, 2020.0f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 4, {                                    /* scene 5 */
        { { 1040.0f, -436.0f, 419.5512f }, 8, 5, DOOR_TYPE_DOOR, { 1040.0f, 0.0f, 259.5511f }, DOOR_MAT_STEEL, { 0 },
          { 740.0f, 0.0f, 339.55115f }, { -1.0f, 0.0f, 0.0f } },
        { { 500.0f, -436.0f, 1459.5513f }, 28, 5, DOOR_TYPE_DOOR, { 500.0f, 0.0f, 1299.551f }, DOOR_MAT_STEEL, { 0 },
          { 200.0f, 0.0f, 1379.5511f }, { -1.0f, 0.0f, 0.0f } },
        { { 160.0f, -436.0f, 1300.4487f }, 29, 5, DOOR_TYPE_DOOR, { 160.0f, 0.0f, 1460.449f }, DOOR_MAT_STEEL, { 0 },
          { 460.0f, 0.0f, 1380.4489f }, { 1.0f, 0.0f, 0.0f } },
        { { 240.44879f, -436.0f, 1600.0f }, 30, 5, DOOR_TYPE_DOOR, { 400.4489f, 0.0f, 1600.0f }, DOOR_MAT_STEEL, { 0 },
          { 320.44885f, 0.0f, 1300.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 1, {                                    /* scene 6 */
        { { 680.0f, -436.0f, 48.448914f }, 9, 6, DOOR_TYPE_DOOR, { 680.0f, 0.0f, -111.55121f }, DOOR_MAT_STEEL, { 0 },
          { 380.0f, 0.0f, -31.551147f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 4, {                                    /* scene 7 */
        { { -1120.0f, -436.0f, 95.55109f }, 2, 7, DOOR_TYPE_DOOR, { -1120.0f, 0.0f, 255.55121f }, DOOR_MAT_STEEL, { 0 },
          { -820.0f, 0.0f, 175.55115f }, { 1.0f, 0.0f, 0.0f } },
        { { -784.4489f, -436.0f, 320.0f }, 32, 7, DOOR_TYPE_DOOR, { -624.4488f, 0.0f, 320.0f }, DOOR_MAT_STEEL, { 0 },
          { -704.44885f, 0.0f, 20.0f }, { 0.0f, 0.0f, -1.0f } },
        { { -240.0f, -436.0f, 1284.449f }, 33, 7, DOOR_TYPE_DOOR, { -240.0f, 0.0f, 1124.4489f }, DOOR_MAT_STEEL, { 0 },
          { -540.0f, 0.0f, 1204.449f }, { -1.0f, 0.0f, 0.0f } },
        { { -580.0f, -436.0f, 1155.551f }, 34, 7, DOOR_TYPE_DOOR, { -580.0f, 0.0f, 1315.5511f }, DOOR_MAT_STEEL, { 0 },
          { -280.0f, 0.0f, 1235.551f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 2, {                                    /* scene 8 */
        { { -942.0f, -436.0f, 418.0f }, 1, 8, DOOR_TYPE_DOOR, { -942.0f, 0.0f, 260.0f }, DOOR_MAT_STEEL, { 0 },
          { -642.0f, 0.0f, 339.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -452.0f, -436.0f, 480.0f }, 35, 8, DOOR_TYPE_DOOR, { -610.0f, 0.0f, 480.0f }, DOOR_MAT_STEEL, { 0 },
          { -531.0f, 0.0f, 180.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 2, {                                    /* scene 9 */
        { { 418.0f, -434.0f, 1020.0f }, 3, 9, DOOR_TYPE_DOOR, { 262.0f, 0.0f, 1020.0f }, DOOR_MAT_STEEL, { 0 },
          { 340.0f, 0.0f, 720.0f }, { 0.0f, 0.0f, -1.0f } },
        { { 481.0f, -434.0f, 542.0f }, 31, 9, DOOR_TYPE_DOOR, { 481.0f, 0.0f, 698.0f }, DOOR_MAT_STEEL, { 0 },
          { 181.0f, 0.0f, 620.0f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 1, {                                    /* scene 10 */
        { { -140.0f, -436.0f, 1008.0f }, 6, 10, DOOR_TYPE_DOOR, { -300.0f, 0.0f, 1008.0f }, DOOR_MAT_STEEL, { 0 },
          { -220.0f, 0.0f, 708.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 5, {                                    /* scene 11 */
        { { -2240.0f, -430.97546f, -200.0f }, 14, 11, DOOR_TYPE_DOOR, { -2240.0f, 0.0f, 200.0f }, DOOR_MAT_STEEL, { 0 },
          { -1940.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -396.0f, -380.0f, -320.0f }, 15, 11, DOOR_TYPE_DOOR, { -570.0f, 0.0f, -320.0f }, DOOR_MAT_STEEL, { 0 },
          { -483.0f, 0.0f, -20.0f }, { 0.0f, 0.0f, 1.0f } },
        { { -320.0f, -380.0f, 1036.0f }, 16, 11, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 1210.0f }, DOOR_MAT_STEEL, { 0 },
          { -20.0f, 0.0f, 1123.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -320.0f, -380.0f, 3756.0f }, 17, 11, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 3930.0f }, DOOR_MAT_STEEL, { 0 },
          { -20.0f, 0.0f, 3843.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -320.0f, -380.0f, 7596.0f }, 18, 11, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 7770.0f }, DOOR_MAT_STEEL, { 0 },
          { -20.0f, 0.0f, 7683.0f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 4, {                                    /* scene 12 */
        { { 320.0f, -380.0f, 3930.0f }, 10, 12, DOOR_TYPE_DOOR, { 320.0f, -4.0f, 3750.0f }, DOOR_MAT_STEEL, { 0 },
          { 20.0f, -4.0f, 3840.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 320.0f, -380.0f, 1210.0f }, 11, 12, DOOR_TYPE_DOOR, { 320.0f, -4.0f, 1030.0f }, DOOR_MAT_STEEL, { 0 },
          { 20.0f, -4.0f, 1120.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 570.0f, -380.0f, -320.0f }, 12, 12, DOOR_TYPE_DOOR, { 390.0f, -4.0f, -320.0f }, DOOR_MAT_STEEL, { 0 },
          { 480.0f, -4.0f, -20.0f }, { 0.0f, 0.0f, 1.0f } },
        { { 2240.0f, -430.97546f, 200.0f }, 13, 12, DOOR_TYPE_DOOR, { 2240.0f, -4.0f, -200.0f }, DOOR_MAT_STEEL, { 0 },
          { 1940.0f, -4.0f, 0.0f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 5, {                                    /* scene 13 */
        { { 1280.0f, -436.0f, 419.8846f }, 16, 13, DOOR_TYPE_DOOR, { 1280.0f, 0.0f, 259.8845f }, DOOR_MAT_STEEL, { 0 },
          { 980.0f, 0.0f, 339.88455f }, { -1.0f, 0.0f, 0.0f } },
        { { 800.11536f, -436.0f, 500.0f }, 36, 13, DOOR_TYPE_DOOR, { 960.1155f, 0.0f, 500.0f }, DOOR_MAT_STEEL, { 0 },
          { 880.1154f, 0.0f, 200.0f }, { 0.0f, 0.0f, -1.0f } },
        { { 740.0f, -436.0f, 1459.8846f }, 37, 13, DOOR_TYPE_DOOR, { 740.0f, 0.0f, 1299.8845f }, DOOR_MAT_STEEL, { 0 },
          { 440.0f, 0.0f, 1379.8845f }, { -1.0f, 0.0f, 0.0f } },
        { { 380.0f, -436.0f, 1300.1154f }, 38, 13, DOOR_TYPE_DOOR, { 380.0f, 0.0f, 1460.1155f }, DOOR_MAT_STEEL, { 0 },
          { 680.0f, 0.0f, 1380.1155f }, { 1.0f, 0.0f, 0.0f } },
        { { 740.0f, -436.0f, 2099.8845f }, 39, 13, DOOR_TYPE_DOOR, { 740.0f, 0.0f, 1939.8845f }, DOOR_MAT_STEEL, { 0 },
          { 440.0f, 0.0f, 2019.8845f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 2, {                                    /* scene 14 */
        { { 936.0f, -434.00003f, 236.0f }, 17, 14, DOOR_TYPE_DOOR, { 936.0f, -3.1e-05f, 396.0f }, DOOR_MAT_STEEL, { 0 },
          { 636.0f, -3.1e-05f, 316.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 299.88525f, -434.00003f, 1580.0f }, 40, 14, DOOR_TYPE_DOOR, { 139.88525f, -3.1e-05f, 1580.0f }, DOOR_MAT_STEEL, { 0 },
          { 219.88525f, -3.1e-05f, 1280.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 1, {                                    /* scene 15 */
        { { 954.0f, -426.0f, -232.0f }, 18, 15, DOOR_TYPE_DOOR, { 954.0f, -6.0f, -72.0f }, DOOR_MAT_STEEL, { 0 },
          { 654.0f, -6.0f, -152.0f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 2, {                                    /* scene 16 */
        { { -1023.02954f, -432.0f, 373.64478f }, 11, 16, DOOR_TYPE_DOOR, { -1023.02954f, 0.0f, 217.64478f }, DOOR_MAT_STEEL, { 0 },
          { -723.02954f, 0.0f, 295.64478f }, { 1.0f, 0.0f, 0.0f } },
        { { -542.0f, -432.0f, 440.0f }, 41, 16, DOOR_TYPE_DOOR, { -698.0f, 0.0f, 440.0f }, DOOR_MAT_STEEL, { 0 },
          { -620.0f, 0.0f, 140.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 2, {                                    /* scene 17 */
        { { -1020.0f, -437.0f, 257.0f }, 10, 17, DOOR_TYPE_DOOR, { -1020.0f, -3.0f, 103.0f }, DOOR_MAT_STEEL, { 0 },
          { -720.0f, -3.0f, 180.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -543.0f, -437.0f, 320.0f }, 42, 17, DOOR_TYPE_DOOR, { -697.0f, -3.0f, 320.0f }, DOOR_MAT_STEEL, { 0 },
          { -620.0f, -3.0f, 20.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 1, {                                    /* scene 18 */
        { { 430.0f, -282.0f, 1068.0f }, 12, 18, DOOR_TYPE_DOOR, { 272.0f, 152.0f, 1068.0f }, DOOR_MAT_STEEL, { 0 },
          { 351.0f, 152.0f, 768.0f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 1, {                                    /* scene 19 */
        { { -256.79797f, -436.08154f, 1029.8965f }, 15, 19, DOOR_TYPE_DOOR, { -417.07263f, -0.154312f, 1029.8965f }, DOOR_MAT_STEEL, { 0 },
          { -336.9353f, -0.154312f, 729.8965f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 1, {                                    /* scene 20 */
        { { 940.0f, -436.12506f, 220.00009f }, 20, 20, DOOR_TYPE_DOOR, { 940.0f, 2.522522f, 380.13223f }, DOOR_MAT_STEEL, { 0 },
          { 640.0f, 2.522522f, 300.06616f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 1, {                                    /* scene 22 */
        { { 1360.0f, -435.4088f, 1128.449f }, 22, 22, DOOR_TYPE_DOOR, { 1360.0f, 0.0f, 968.4488f }, DOOR_MAT_STEEL, { 0 },
          { 1060.0f, 0.0f, 1048.4489f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 3, {                                    /* scene 23 */
        { { -139.89355f, -436.02072f, 1024.2158f }, 19, 23, DOOR_TYPE_DOOR, { -299.78418f, -0.01712f, 1024.2158f }, DOOR_MAT_STEEL, { 0 },
          { -219.83887f, -0.01712f, 724.2158f }, { 0.0f, 0.0f, -1.0f } },
        { { -370.0f, -436.02072f, 699.9453f }, 43, 23, DOOR_TYPE_DOOR, { -370.0f, -0.01712f, 540.0547f }, DOOR_MAT_STEEL, { 0 },
          { -70.0f, -0.01712f, 620.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -1979.9453f, -436.02072f, 130.0f }, 44, 23, DOOR_TYPE_DOOR, { -1820.0547f, -0.01712f, 130.0f }, DOOR_MAT_STEEL, { 0 },
          { -1900.0f, -0.01712f, 430.0f }, { 0.0f, 0.0f, 1.0f } },
    } },
    { 5, {                                    /* scene 24 */
        { { -396.0f, -380.0f, -320.0f }, 19, 24, DOOR_TYPE_DOOR, { -570.0f, 0.0f, -320.0f }, DOOR_MAT_STEEL, { 0 },
          { -483.0f, 0.0f, -20.0f }, { 0.0f, 0.0f, 1.0f } },
        { { -320.0f, -380.0f, 1036.0f }, 20, 24, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 1210.0f }, DOOR_MAT_STEEL, { 0 },
          { -20.0f, 0.0f, 1123.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -320.0f, -380.0f, 3756.0f }, 21, 24, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 3930.0f }, DOOR_MAT_STEEL, { 0 },
          { -20.0f, 0.0f, 3843.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -320.0f, -380.0f, 7596.0f }, 22, 24, DOOR_TYPE_DOOR, { -320.0f, 0.0f, 7770.0f }, DOOR_MAT_STEEL, { 0 },
          { -20.0f, 0.0f, 7683.0f }, { 1.0f, 0.0f, 0.0f } },
        { { -2240.0f, -430.97546f, -200.0f }, 23, 24, DOOR_TYPE_DOOR, { -2240.0f, 0.0f, 200.0f }, DOOR_MAT_STEEL, { 0 },
          { -1940.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } },
    } },
    0
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
