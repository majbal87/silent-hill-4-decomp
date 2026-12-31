/* sh4/game/enemy/wheel/rail_data.c: the rails that wheelchairs roll on, one table for each stage that has some; en_rail.c reads them.
   Each line of a scene is a junction (EnemyRailJunction, en_wheel.h), numbered from 1: x, z, the bytes to the next junction, the numbers of the
   junctions it is joined to, and a 0. The last line, all 0, ends the scene. A join stands at both of its ends, but for one:
   BUG (original), probably: in the building 4 is joined to 2, but 2 not to 4. A chair that turns back on that rail is sent to junction 1, not 4.
   Chairs roll in scene 17 of the building and scene 32 of the hospital only; no scene of the subway has one.
   ORDER: each table and its rails are one structure, for the table must stand before the rails.
   The four tables stand on 16-byte boundaries, as in the PC version: at 0x2a9580, 0x2a9650, 0x2a9690 and 0x2a9770, with 10 and 8 bytes of zeros
   behind the second and the third, which are 54 and 216 bytes long. So `__declspec(align(16))` stays on them. */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#define EN_RAILDATA_HERE         /* see en_wheel.h */
#include "en_wheel.h"

/* a junction with room for n branches, the 0 at the end included */
#define JUNCTION(n) struct { short x, z; u8 next_offset; u8 branch[n]; }

/* 0x2a9580: the building; its scene 17 */
typedef struct {
    JUNCTION(3) j1; JUNCTION(5) j2; JUNCTION(3) j3; JUNCTION(5) j4, j5, j6; JUNCTION(7) j7, j8; JUNCTION(5) j9; JUNCTION(7) j10;
    JUNCTION(9) j11, j12; JUNCTION(7) j13; JUNCTION(5) j14; JUNCTION(7) j15, j16; JUNCTION(5) j17; JUNCTION(1) end;
} RailBd17;
typedef struct {
    EnemyRailData table[2];
    RailBd17 rail_bd17;
} RailFileBd;
__declspec(align(16)) RailFileBd en_raildata_bd = {
    { { SCENE_BD17_WHEELCHAIRS, (EnemyRailJunction *)&en_raildata_bd.rail_bd17 }, { 0, 0 } },
    {
        { -940, -40, 8, { 2, 4, 0 } },
        { -400, -40, 10, { 1, 3, 5, 0 } },
        { 1050, -40, 8, { 2, 9, 0 } },
        { -940, -400, 10, { 1, 2, 5, 6, 0 } },
        { -400, -400, 10, { 2, 4, 7, 0 } },
        { -940, -820, 10, { 4, 7, 10, 11, 0 } },
        { -400, -820, 12, { 5, 6, 8, 10, 11, 12, 0 } },
        { 300, -820, 12, { 7, 9, 11, 12, 13, 0 } },
        { 1050, -820, 10, { 3, 8, 12, 13, 0 } },
        { -940, -1440, 12, { 6, 7, 11, 14, 15, 0 } },
        { -400, -1440, 14, { 6, 7, 8, 10, 12, 14, 15, 16, 0 } },
        { 300, -1440, 14, { 7, 8, 9, 11, 13, 15, 16, 17, 0 } },
        { 1050, -1440, 12, { 8, 9, 12, 16, 17, 0 } },
        { -940, -2100, 10, { 10, 11, 15, 0 } },
        { -400, -2100, 12, { 10, 11, 12, 14, 16, 0 } },
        { 300, -2100, 12, { 11, 12, 13, 15, 17, 0 } },
        { 1050, -2100, 10, { 12, 13, 16, 0 } },
        { 0, 0, 0, { 0 } }
    }
};

/* 0x2a9650: a square of 200 by 1200 for scene 1 of a stage that is not known: nothing in the program uses it */
typedef struct {
    JUNCTION(3) j1, j2, j3, j4; JUNCTION(1) end;
} Rail1;
typedef struct {
    EnemyRailData table[2];
    Rail1 rail_1;
} RailFile1;
__declspec(align(16)) RailFile1 en_raildata_unused = {
    { { 1, (EnemyRailJunction *)&en_raildata_unused.rail_1 }, { 0, 0 } },
    {
        { -100, -600, 8, { 2, 4, 0 } },
        { -100, 600, 8, { 1, 3, 0 } },
        { 100, 600, 8, { 2, 4, 0 } },
        { 100, -600, 8, { 1, 3, 0 } },
        { 0, 0, 0, { 0 } }
    }
};

/* 0x2a9690: the hospital; its scene 32, the corridor with the 22 doors */
typedef struct {
    JUNCTION(5) j1; JUNCTION(7) j2; JUNCTION(5) j3, j4; JUNCTION(7) j5; JUNCTION(5) j6, j7; JUNCTION(7) j8; JUNCTION(5) j9, j10;
    JUNCTION(7) j11; JUNCTION(5) j12, j13; JUNCTION(7) j14; JUNCTION(5) j15, j16; JUNCTION(7) j17; JUNCTION(5) j18; JUNCTION(1) end;
} RailHs32;
typedef struct {
    EnemyRailData table[2];
    RailHs32 rail_hs32;
} RailFileHs;
__declspec(align(16)) RailFileHs en_raildata_hs = {
    { { SCENE_HS32_CORRIDOR, (EnemyRailJunction *)&en_raildata_hs.rail_hs32 }, { 0, 0 } },
    {
        { -180, 4900, 10, { 2, 4, 5, 0 } },
        { 0, 4900, 12, { 1, 3, 4, 5, 6, 0 } },
        { 180, 4900, 10, { 2, 5, 6, 0 } },
        { -180, 3000, 10, { 1, 2, 7, 8, 0 } },
        { 0, 3000, 12, { 1, 2, 3, 7, 8, 9, 0 } },
        { 180, 3000, 10, { 2, 3, 8, 9, 0 } },
        { -180, 1200, 10, { 4, 5, 10, 11, 0 } },
        { 0, 1200, 12, { 4, 5, 6, 10, 11, 12, 0 } },
        { 180, 1200, 10, { 5, 6, 11, 12, 0 } },
        { -180, -600, 10, { 7, 8, 13, 14, 0 } },
        { 0, -600, 12, { 7, 8, 9, 13, 14, 15, 0 } },
        { 180, -600, 10, { 8, 9, 14, 15, 0 } },
        { -180, -2400, 10, { 10, 11, 16, 17, 0 } },
        { 0, -2400, 12, { 10, 11, 12, 16, 17, 18, 0 } },
        { 180, -2400, 10, { 11, 12, 17, 18, 0 } },
        { -180, -4300, 10, { 13, 14, 17, 0 } },
        { 0, -4300, 12, { 13, 14, 15, 16, 18, 0 } },
        { 180, -4300, 10, { 14, 15, 17, 0 } },
        { 0, 0, 0, { 0 } }
    }
};

/* 0x2a9770: the subway and the test stage; the same rails for scenes 0 and 1 */
typedef struct {
    JUNCTION(3) j1, j2; JUNCTION(5) j3, j4; JUNCTION(3) j5, j6, j7; JUNCTION(1) end;
} RailTest;
typedef struct {
    EnemyRailData table[3];
    RailTest rail_test0;
    RailTest rail_test1;
} RailFileTest;
__declspec(align(16)) RailFileTest en_raildata_test = {
    { { 0, (EnemyRailJunction *)&en_raildata_test.rail_test0 }, { 1, (EnemyRailJunction *)&en_raildata_test.rail_test1 }, { 0, 0 } },
    {
        { -600, 400, 8, { 2, 3, 0 } },
        { -600, -400, 8, { 1, 4, 0 } },
        { -3600, 400, 10, { 1, 4, 6, 0 } },
        { -3600, -400, 10, { 2, 3, 5, 7, 0 } },
        { -3600, -4000, 8, { 4, 0 } },
        { -6600, 400, 8, { 3, 7, 0 } },
        { -6600, -400, 8, { 4, 6, 0 } },
        { 0, 0, 0, { 0 } }
    },
    {
        { -600, 400, 8, { 2, 3, 0 } },
        { -600, -400, 8, { 1, 4, 0 } },
        { -3600, 400, 10, { 1, 4, 6, 0 } },
        { -3600, -400, 10, { 2, 3, 5, 7, 0 } },
        { -3600, -4000, 8, { 4, 0 } },
        { -6600, 400, 8, { 3, 7, 0 } },
        { -6600, -400, 8, { 4, 6, 0 } },
        { 0, 0, 0, { 0 } }
    }
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
