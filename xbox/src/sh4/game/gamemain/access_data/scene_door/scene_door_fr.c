/* sh4/game/gamemain/access_data/scene_door/scene_door_fr.c: the doors of the forest world. Only a table; game_scenelink.c reads it.
   The prototype has the same tables, without names. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "gamemain.h"
#include "scene_doors.h"

struct {
    unsigned int n_scenes;
    int n_doorlinks;
    char (*doorlinks)[2];
    DoorFunc *call_functions;
    SceneDoors *scenes[23];
    char links[26][2];
    DoorFunc functions[26];
    SCENE_DOORS(1) s01;
    SCENE_DOORS(2) s02;
    SCENE_DOORS(2) s03;
    SCENE_DOORS(2) s04;
    SCENE_DOORS(2) s05;
    SCENE_DOORS(2) s06;
    SCENE_DOORS(2) s07;
    SCENE_DOORS(3) s08;
    SCENE_DOORS(5) s09;
    SCENE_DOORS(3) s10;
    SCENE_DOORS(2) s11;
    SCENE_DOORS(3) s12;
    SCENE_DOORS(2) s13;
    SCENE_DOORS(3) s14;
    SCENE_DOORS(2) s15;
    SCENE_DOORS(1) s16;
    SCENE_DOORS(2) s17;
    SCENE_DOORS(1) s18;
    SCENE_DOORS(1) s19;
    SCENE_DOORS(3) s20;
    SCENE_DOORS(1) s21;
    SCENE_DOORS(1) s22;
    SCENE_DOORS(5) s23;
    int no_doors;
} __declspec(align(16)) fr_doors = {          /* Xbox: on a 16-byte line, as all eight of these tables are */
    23, 26, fr_doors.links, fr_doors.functions, {
        (SceneDoors *)&fr_doors.s01, (SceneDoors *)&fr_doors.s02, (SceneDoors *)&fr_doors.s03, (SceneDoors *)&fr_doors.s04, (SceneDoors *)&fr_doors.s05,
        (SceneDoors *)&fr_doors.s06, (SceneDoors *)&fr_doors.s07, (SceneDoors *)&fr_doors.s08, (SceneDoors *)&fr_doors.s09, (SceneDoors *)&fr_doors.s10,
        (SceneDoors *)&fr_doors.s11, (SceneDoors *)&fr_doors.s12, (SceneDoors *)&fr_doors.s13, (SceneDoors *)&fr_doors.s14, (SceneDoors *)&fr_doors.s15,
        (SceneDoors *)&fr_doors.s16, (SceneDoors *)&fr_doors.s17, (SceneDoors *)&fr_doors.s18, (SceneDoors *)&fr_doors.s19, (SceneDoors *)&fr_doors.s20,
        (SceneDoors *)&fr_doors.s21, (SceneDoors *)&fr_doors.s22, (SceneDoors *)&fr_doors.s23,
    }, {                                        /* the two scenes that each door joins, from door 1 */
        { 1, 2 }, { 2, 3 }, { 3, 4 }, { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 8 }, { 8, 9 }, { 9, 10 }, { 10, 11 },
        { 11, 16 }, { 18, 17 }, { 13, 17 }, { 12, 13 }, { 12, 9 }, { 14, 9 }, { 14, 15 }, { 15, 19 }, { 20, 21 }, { 9, 20 },
        { 22, 23 }, { 8, 23 }, { 23, 10 }, { 12, 23 }, { 14, 23 }, { 20, 0 },
    }, {                                        /* asked before he goes through */
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, DoorFuncFr20Door19, 0,
        0, 0, 0, 0, 0,
        0,
    },
    { 1, {                                    /* scene 1 */
        { { 784.0306f, -522.95215f, -615.1045f }, 1, 1, DOOR_TYPE_DOOR, { 784.03064f, -91.63287f, -175.10449f }, DOOR_MAT_KOSHI, { 0 },
          { 484.03064f, -91.63287f, -395.1045f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 2, {                                    /* scene 2 */
        { { -454.17856f, -472.16464f, 165.21309f }, 1, 2, DOOR_TYPE_DOOR, { -454.17862f, -40.845367f, -274.78687f }, DOOR_MAT_KOSHI, { 0 },
          { -154.17859f, -40.845367f, -54.78689f }, { 1.0f, 0.0f, 0.0f } },
        { { 4607.7715f, 167.46777f, 1325.2131f }, 2, 2, DOOR_TYPE_DOOR, { 4607.7715f, 598.78705f, 1765.2131f }, DOOR_MAT_STEEL, { 0 },
          { 4307.7715f, 598.78705f, 1545.2131f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 2, {                                    /* scene 3 */
        { { -451.65967f, -440.00024f, 219.99985f }, 2, 3, DOOR_TYPE_DOOR, { -451.65967f, -8.680969f, -219.59875f }, DOOR_MAT_STEEL, { 0 },
          { 160.00049f, -0.000244f, 0.0f }, { 1.0f, 0.0f, 0.0f } },
        { { 2180.0005f, 199.99976f, -1566.9999f }, 3, 3, DOOR_TYPE_DOOR, { 2619.599f, 631.31903f, -1566.9999f }, DOOR_MAT_STEEL, { 0 },
          { 2399.7998f, 631.31903f, -1266.9999f }, { 0.0f, 0.0f, 1.0f } },
    } },
    { 2, {                                    /* scene 4 */
        { { 220.40134f, -444.87207f, 608.93994f }, 3, 4, DOOR_TYPE_DOOR, { -219.59863f, -13.552765f, 608.93994f }, DOOR_MAT_STEEL, { 0 },
          { 0.0f, 0.0f, -160.0f }, { 0.0f, 0.0f, -1.0f } },
        { { 2850.0f, 200.0f, -1500.4014f }, 4, 4, DOOR_TYPE_DOOR, { 2850.0f, 631.31934f, -1060.4014f }, DOOR_MAT_KOSHI, { 0 },
          { 2550.0f, 631.31934f, -1280.4014f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 2, {                                    /* scene 5 */
        { { -552.66064f, -444.91357f, 216.14569f }, 4, 5, DOOR_TYPE_DOOR, { -552.66077f, -13.594269f, -223.85431f }, DOOR_MAT_KOSHI, { 0 },
          { -252.6607f, -13.594269f, -3.854309f }, { 1.0f, 0.0f, 0.0f } },
        { { 3223.119f, 145.08656f, -924.25586f }, 5, 5, DOOR_TYPE_DOOR, { 3223.119f, 625.08655f, -684.25586f }, DOOR_MAT_KOSHI, { 0 },
          { 2923.119f, 625.08655f, -804.25586f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 2, {                                    /* scene 6 */
        { { -430.01953f, -479.99997f, 120.00001f }, 5, 6, DOOR_TYPE_DOOR, { -430.01953f, 1.5e-05f, -119.99999f }, DOOR_MAT_KOSHI, { 0 },
          { -130.01953f, 1.5e-05f, 8e-06f }, { 1.0f, 0.0f, 0.0f } },
        { { 3961.1191f, -479.99997f, 2120.0f }, 6, 6, DOOR_TYPE_DOOR, { 3961.1191f, 1.5e-05f, 2360.0f }, DOOR_MAT_KOSHI, { 0 },
          { 3661.1191f, 1.5e-05f, 2240.0f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 2, {                                    /* scene 7 */
        { { -586.58344f, -524.32007f, -42.370605f }, 6, 7, DOOR_TYPE_DOOR, { -586.58344f, -44.32007f, -282.3706f }, DOOR_MAT_KOSHI, { 0 },
          { -286.58344f, -44.32007f, -162.3706f }, { 1.0f, 0.0f, 0.0f } },
        { { 3179.2578f, 115.67993f, 3877.6284f }, 7, 7, DOOR_TYPE_DOOR, { 3179.2578f, 595.67993f, 4117.6284f }, DOOR_MAT_KOSHI, { 0 },
          { 2879.2578f, 595.67993f, 3997.6284f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 3, {                                    /* scene 8 */
        { { -564.42773f, -548.01996f, 449.99994f }, 7, 8, DOOR_TYPE_DOOR, { -564.42773f, -68.01993f, 209.99994f }, DOOR_MAT_KOSHI, { 0 },
          { -264.42773f, -68.01993f, 329.99994f }, { 1.0f, 0.0f, 0.0f } },
        { { 3208.5098f, 91.98009f, 1490.0f }, 8, 8, DOOR_TYPE_DOOR, { 3208.5098f, 571.9801f, 1730.0f }, DOOR_MAT_WOOD, { 0 },
          { 2908.5098f, 571.9801f, 1610.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 3208.5098f, 91.98009f, 1490.0f }, 22, 8, DOOR_TYPE_DOOR, { 3208.5098f, 571.9801f, 1730.0f }, DOOR_MAT_WOOD, { 0 },
          { 2908.5098f, 571.9801f, 1610.0f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 5, {                                    /* scene 9 */
        { { -1884.0605f, -480.0f, 9.616661f }, 8, 9, DOOR_TYPE_DOOR, { -1884.0605f, 0.0f, -329.61655f }, DOOR_MAT_WOOD, { 0 },
          { -1584.0605f, 0.0f, -159.99994f }, { 1.0f, 0.0f, 0.0f } },
        { { 4440.078f, -480.0f, -600.0f }, 9, 9, DOOR_TYPE_DOOR, { 4440.078f, 0.0f, -360.00012f }, DOOR_MAT_WOOD, { 0 },
          { 4140.078f, 0.0f, -480.00006f }, { -1.0f, 0.0f, 0.0f } },
        { { -1885.2207f, -480.0f, 4440.0f }, 15, 9, DOOR_TYPE_DOOR, { -1885.2207f, 0.0f, 4200.0f }, DOOR_MAT_WOOD, { 0 },
          { -1585.2207f, 0.0f, 4320.0f }, { 1.0f, 0.0f, 0.0f } },
        { { 4437.2383f, -440.0f, 3942.0f }, 16, 9, DOOR_TYPE_DOOR, { 4437.2383f, -8.680725f, 4382.0f }, DOOR_MAT_KOSHI, { 0 },
          { 4137.2383f, -8.680725f, 4162.0f }, { -1.0f, 0.0f, 0.0f } },
        { { 1577.8203f, -640.0f, 2120.0f }, 20, 9, DOOR_TYPE_DOOR, { 1577.8203f, -160.0f, 2360.0f }, DOOR_MAT_WOOD, { 0 },
          { 1440.0f, -160.0f, 2239.9995f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 3, {                                    /* scene 10 */
        { { -711.0117f, -455.00003f, 102.31641f }, 9, 10, DOOR_TYPE_DOOR, { -711.0117f, 24.99997f, -137.6836f }, DOOR_MAT_WOOD, { 0 },
          { -411.01172f, 24.99997f, -17.683594f }, { 1.0f, 0.0f, 0.0f } },
        { { 3698.668f, -1095.0f, -3017.6836f }, 10, 10, DOOR_TYPE_DOOR, { 3698.668f, -615.0f, -2777.6836f }, DOOR_MAT_KOSHI, { 0 },
          { 3398.668f, -615.0f, -2897.6836f }, { -1.0f, 0.0f, 0.0f } },
        { { -711.0117f, -455.00003f, 102.31641f }, 23, 10, DOOR_TYPE_DOOR, { -711.0117f, 24.99997f, -137.6836f }, DOOR_MAT_WOOD, { 0 },
          { -411.01172f, 24.99997f, -17.683594f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 2, {                                    /* scene 11 */
        { { -605.28125f, -400.68365f, 614.81744f }, 10, 11, DOOR_TYPE_DOOR, { -605.28125f, 79.316345f, 374.81744f }, DOOR_MAT_KOSHI, { 0 },
          { -305.28125f, 79.316345f, 494.81744f }, { 1.0f, 0.0f, 0.0f } },
        { { 3164.4766f, -1005.68365f, -3085.784f }, 11, 11, DOOR_TYPE_NEXT, { 3164.4766f, -574.452f, -2645.784f }, DOOR_MAT_NONE, { 0 },
          { 2864.4766f, -574.452f, -2865.784f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 3, {                                    /* scene 12 */
        { { -3693.3477f, -1101.76f, 3017.6836f }, 14, 12, DOOR_TYPE_DOOR, { -3693.3477f, -621.76f, 2777.6836f }, DOOR_MAT_KOSHI, { 0 },
          { -3393.3477f, -621.76f, 2897.6836f }, { 1.0f, 0.0f, 0.0f } },
        { { 706.65234f, -461.76f, -102.31641f }, 15, 12, DOOR_TYPE_DOOR, { 706.65234f, 18.23999f, 137.6836f }, DOOR_MAT_WOOD, { 0 },
          { 406.65234f, 18.23999f, 17.683594f }, { -1.0f, 0.0f, 0.0f } },
        { { 706.65234f, -461.76f, -102.31641f }, 24, 12, DOOR_TYPE_DOOR, { 706.65234f, 18.23999f, 137.6836f }, DOOR_MAT_WOOD, { 0 },
          { 406.65234f, 18.23999f, 17.683594f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 2, {                                    /* scene 13 */
        { { -3155.504f, -1045.64f, 3487.9229f }, 13, 13, DOOR_TYPE_DOOR, { -3155.504f, -565.64f, 3247.9229f }, DOOR_MAT_KOSHI, { 0 },
          { -2855.504f, -565.64f, 3367.9229f }, { 1.0f, 0.0f, 0.0f } },
        { { 615.61523f, -405.64f, 47.92285f }, 14, 13, DOOR_TYPE_DOOR, { 615.61523f, 74.359985f, 287.92285f }, DOOR_MAT_KOSHI, { 0 },
          { 315.61523f, 74.359985f, 167.92285f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 3, {                                    /* scene 14 */
        { { -533.84766f, -363.56f, 53.023926f }, 16, 14, DOOR_TYPE_DOOR, { -533.8477f, 67.75928f, -386.97604f }, DOOR_MAT_KOSHI, { 0 },
          { -233.84766f, 67.75928f, -166.97606f }, { 1.0f, 0.0f, 0.0f } },
        { { 2586.1523f, -998.56f, 4732.221f }, 17, 14, DOOR_TYPE_DOOR, { 2586.1523f, -567.2407f, 5172.221f }, DOOR_MAT_KOSHI, { 0 },
          { 2286.1523f, -567.2407f, 4952.221f }, { -1.0f, 0.0f, 0.0f } },
        { { -533.84766f, -363.56f, 53.023926f }, 25, 14, DOOR_TYPE_DOOR, { -533.8477f, 67.75928f, -386.97604f }, DOOR_MAT_KOSHI, { 0 },
          { -233.84766f, 67.75928f, -166.97606f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 2, {                                    /* scene 15 */
        { { -383.53516f, -406.14667f, 252.0498f }, 17, 15, DOOR_TYPE_DOOR, { -383.53516f, 25.172607f, -187.9502f }, DOOR_MAT_KOSHI, { 0 },
          { -83.53516f, 25.172607f, 32.049805f }, { 1.0f, 0.0f, 0.0f } },
        { { 6516.867f, -1035.2747f, 1591.6484f }, 18, 15, DOOR_TYPE_DOOR, { 6076.867f, -603.9554f, 1591.6484f }, DOOR_MAT_STEEL, { 0 },
          { 6296.867f, -603.9554f, 1291.6484f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 1, {                                    /* scene 16 */
        { { -447.5078f, -438.9978f, -98.59863f }, 11, 16, DOOR_TYPE_NEXT, { -447.5078f, -7.766174f, -538.59863f }, DOOR_MAT_NONE, { 0 },
          { -147.50781f, -7.766174f, -318.59863f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 2, {                                    /* scene 17 */
        { { -1560.0f, -480.0f, -680.0f }, 12, 17, DOOR_TYPE_DOOR, { -1560.0f, 0.0f, -920.0f }, DOOR_MAT_KOSHI, { 0 },
          { -1260.0f, 0.0f, -800.0f }, { 1.0f, 0.0f, 0.0f } },
        { { 1560.0f, -480.0f, -920.0f }, 13, 17, DOOR_TYPE_DOOR, { 1560.0f, 0.0f, -680.0f }, DOOR_MAT_KOSHI, { 0 },
          { 1260.0f, 0.0f, -800.0f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 1, {                                    /* scene 18 */
        { { 927.3594f, -480.0f, -120.0f }, 12, 18, DOOR_TYPE_DOOR, { 927.3594f, 0.0f, 120.0f }, DOOR_MAT_KOSHI, { 0 },
          { 627.3594f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f } },
    } },
    { 1, {                                    /* scene 19 */
        { { -380.40234f, -440.0f, -2028.2402f }, 18, 19, DOOR_TYPE_DOOR, { 59.597626f, -8.680725f, -2028.2402f }, DOOR_MAT_STEEL, { 0 },
          { -160.40236f, -8.680725f, -1728.2402f }, { 0.0f, 0.0f, 1.0f } },
    } },
    { 3, {                                    /* scene 20 */
        { { 1020.0f, -420.0f, 355.7202f }, 19, 20, DOOR_TYPE_DOOR, { 1220.0f, 0.0f, 355.7202f }, DOOR_MAT_WOOD, { 0 },
          { 1120.0f, 0.0f, 655.7202f }, { 0.0f, 0.0f, 1.0f } },
        { { -940.0f, -420.0f, -220.0f }, 20, 20, DOOR_TYPE_DOOR, { -940.0f, 0.0f, -420.0f }, DOOR_MAT_WOOD, { 0 },
          { -640.0f, 0.0f, -320.0f }, { 1.0f, 0.0f, 0.0f } },
        { { 1663.8398f, -820.0f, -1582.0f }, 26, 20, DOOR_TYPE_DOOR, { 1863.8398f, -400.0f, -1582.0f }, DOOR_MAT_WOOD, { 0 },
          { 1763.8398f, -400.0f, -1282.0f }, { 0.0f, 0.0f, 1.0f } },
    } },
    { 1, {                                    /* scene 21 */
        { { 100.0f, -416.35376f, 130.67822f }, 19, 21, DOOR_TYPE_DOOR, { -100.0f, -6.1e-05f, 130.67822f }, DOOR_MAT_WOOD, { 0 },
          { 0.0f, -6.1e-05f, -169.32178f }, { 0.0f, 0.0f, -1.0f } },
    } },
    { 1, {                                    /* scene 22 */
        { { -89.36719f, -1009.16046f, -560.0001f }, 21, 22, DOOR_TYPE_NEXT, { -89.36719f, -600.0001f, -760.0001f }, DOOR_MAT_NONE, { 0 },
          { -13.425781f, -560.0001f, -660.0f }, { 1.0f, 0.0f, 0.0f } },
    } },
    { 5, {                                    /* scene 23 */
        { { 3520.0f, -459.1f, 1580.0f }, 21, 23, DOOR_TYPE_DOOR, { 3200.0f, -171.70035f, 1580.0f }, DOOR_MAT_NONE, { 0 },
          { 3360.0f, -171.70035f, 1880.0f }, { 0.0f, 0.0f, 1.0f } },
        { { -1878.7207f, -480.0f, -40.0f }, 22, 23, DOOR_TYPE_DOOR, { -1878.7207f, 0.0f, -280.0f }, DOOR_MAT_WOOD, { 0 },
          { -1578.7207f, 0.0f, -160.0f }, { 1.0f, 0.0f, 0.0f } },
        { { 4445.5f, -480.0f, -600.0f }, 23, 23, DOOR_TYPE_DOOR, { 4445.5f, 0.0f, -360.0f }, DOOR_MAT_WOOD, { 0 },
          { 4145.5f, 0.0f, -480.0f }, { -1.0f, 0.0f, 0.0f } },
        { { -1878.7207f, -480.0f, 4438.866f }, 24, 23, DOOR_TYPE_DOOR, { -1878.7207f, 0.0f, 4198.866f }, DOOR_MAT_WOOD, { 0 },
          { -1578.7207f, 0.0f, 4318.866f }, { 1.0f, 0.0f, 0.0f } },
        { { 4442.66f, -440.0f, 3942.04f }, 25, 23, DOOR_TYPE_DOOR, { 4442.66f, -8.680725f, 4382.04f }, DOOR_MAT_KOSHI, { 0 },
          { 4142.66f, -8.680725f, 4162.04f }, { -1.0f, 0.0f, 0.0f } },
    } },
    0
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
