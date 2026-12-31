/* sh4/game/gamemain/demo/demo_event_mz.c: demos of the water prison ("mz"): 30 its first, 33 the last of the first visit. The prison is a round tower
   of three floors with eight cells on each, so one demo (10, the jump through the hole in the floor of a cell) serves for every cell: it is turned and
   moved. */
#include "game_demo.h"
// FLAGS /Z7
/* MATCH: debug information, as the game was built with; it shows only in DemoEventInitMZ033 */

#define MZ_FLOOR_HEIGHT 1280.0f

/* Where each cell lies as seen from scene 9 (mz09), for which demo 10 was made */
static struct {
    short scene;                                /* 0; 0 ends the list */
    char turn_from_mz09;                        /* 2 in eighths of a circle */
    char floor_from_mz09;                       /* 3 */
} demo010_offset[] = {
    { 2, 6, 0 }, { 4, 5, 0 }, { 5, 4, 0 }, { 6, 3, 0 }, { 7, 2, 0 }, { 8, 1, 0 }, { 9, 0, 0 }, { 10, 7, 0 },
    { 12, 6, 1 }, { 14, 5, 1 }, { 15, 4, 1 }, { 16, 3, 1 }, { 17, 2, 1 }, { 18, 1, 1 }, { 19, 0, 1 }, { 20, 7, 1 },
    { 22, 6, 2 }, { 24, 5, 2 }, { 25, 4, 2 }, { 26, 3, 2 }, { 27, 2, 2 }, { 28, 1, 2 }, { 29, 0, 2 }, { 30, 7, 2 },
    { 0, 0, 0 }
};

static void DemoEventInitMZ010(sfObj *obj);
static void DemoEventInitMZ015(sfObj *obj);
static void DemoEventInitMZ033(sfObj *obj);
static void DemoEventInitMZ067(sfObj *obj);
static void DemoEventExecMZ067(sfObj *obj);
static void DemoEventInitMZ088(sfObj *obj);

DemoEventTable demo_event_mz030 = { 30, DemoEventInitStageStart, 0, DemoEventEndStageStart, (DemoEventFunc)DemoEventDrawStageStart };
DemoEventTable demo_event_mz010 = { 10, DemoEventInitMZ010, 0, 0, 0 };
DemoEventTable demo_event_mz011 = { 11, 0, 0, 0, 0 };
DemoEventTable demo_event_mz013 = { 13, 0, 0, 0, 0 };
DemoEventTable demo_event_mz014 = { 14, 0, 0, 0, 0 };
DemoEventTable demo_event_mz015 = { 15, DemoEventInitMZ015, 0, 0, 0 };
DemoEventTable demo_event_mz016 = { 16, DemoEventInitMZ015, 0, 0, 0 };
DemoEventTable demo_event_mz033 = { 33, DemoEventInitMZ033, 0, DemoEventEndStageFinish, (DemoEventFunc)DemoEventDrawStageFinish };
DemoEventTable demo_event_mz067 = { 67, DemoEventInitMZ067, DemoEventExecMZ067, 0, 0 };
DemoEventTable demo_event_mz088 = { 88, DemoEventInitMZ088, 0, 0, 0 };

/* 10: puts the demo into the cell where the player is */
// PC 0x00508400
static void DemoEventInitMZ010(sfObj *obj)
{
    int i;
    int scene_no;
    __declspec(align(16)) sgQuatTrans qt;

    DemoSetOffsetFlag(1);
    scene_no = gamew.scene;
    for (i = 0; demo010_offset[i].scene; i++) {
        if (demo010_offset[i].scene == scene_no) {
            memset(&qt, 0, sizeof qt);
            qt.t[1] += MZ_FLOOR_HEIGHT * demo010_offset[i].floor_from_mz09;
            sgQuatFromAxisAngle(qt.q, sg_vector_unit_y, RAD(45.0f) * demo010_offset[i].turn_from_mz09);
            DemoSetOffset(qt);
            return;
        }
    }
}

/* 15 and 16: Henry turns one of the valves. The demos are made for scene 13, on the second floor; in scene 23, on the third, they are moved one floor
   up. (Up, although y points down: the offset of a demo most likely comes in with a minus sign, see docs/evidence.md.) */
// PC 0x005084c0
static void DemoEventInitMZ015(sfObj *obj)
{
    __declspec(align(16)) sgQuatTrans qt;

    if (gamew.scene == SCENE_MZ23_MIDDLE_3F) {
        DemoSetOffsetFlag(1);
        memset(&qt, 0, sizeof qt);
        qt.t[1] = MZ_FLOOR_HEIGHT;
        sgQuatFromAxisAngle(qt.q, sg_vector_unit_y, 0.0f);
        DemoSetOffset(qt);
    }
}

/* MATCH: without optimization, as in the game: so what is never used is still in the program. pos and rot are probably the place of an object that was
   taken out. The `if (0)`, never reached, would load the picture of the water (WATER_TEX_FILE of effect/water_mz39.c). */
#pragma optimize("", off)

// PC 0x00508520
static void DemoEventInitMZ033(sfObj *obj)
{
    sgVec4 pos = { 54.867996f, -23.432007f, -494.43005f, 0.0f };
    sgVec4 rot = { -0.264063f, -0.246986f, 0.662569f, 0.65595f };

    if (0) {
        sfFileLoadSetPath(sfFilePathData());
        sfFileLoad(FILE_MZ39_WATER_FLOOR);
        sfFileWait(0);
    }
    DemoEventStageFinishSetTime(510);
    WaterFloor_SceneInit_mz39(1);
}
#pragma optimize("", on)

/* 67: the gate in scene 33 is opened: water shoots out of its four sluice gates ("suimon") */
// PC 0x005085c0
static void DemoEventInitMZ067(sfObj *obj)
{
    sgVec4 pos = { 0.0f, -390.0f, -2080.0f, 0.0f };
    sgVec4 rot = { 0.0f, 0.0f, 0.0f, 1.0f };

    DemoEventSetOkimono(ARC(FILE_MZ33, 6), ARC(FILE_MZ33, 5), 0, pos, rot);     /* the valve, as in ev_mz33_valve_init */
    WaterRipple_Top_mz33(1);
}

// PC 0x00508640
static void DemoEventExecMZ067(sfObj *obj)
{
    if (DemoEventJustTime(150) || DemoEventJustTime(165) || DemoEventJustTime(180)) FallWaterParticle_SuimonOpen4_Demo();
}

/* 88: in scene 33, on the top of the tower */
// PC 0x00508680
static void DemoEventInitMZ088(sfObj *obj)
{
    WaterRipple_Top_mz33(1);
    WaterRipple_Btm_mz31(1);
    DemoSetLightEffectPow(0);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
