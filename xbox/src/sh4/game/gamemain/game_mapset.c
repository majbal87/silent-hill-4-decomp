/* sh4/game/gamemain/game_mapset.c: the files that make up each scene's map.

   In most stages scene n has row n. Not so in Henry's flat, whose rooms change with the story: there a room has one map for each state it can be
   in, and the tables of GAME_CROSSDATA say which one it shows now. The number of that map is gamew.real_scene; what must know the state of a room
   asks for that. GameMapsetGetFileID sets it when the scene is loaded, for the flat and the tunnel; elsewhere it means nothing. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2bf138, without the three numbers of sh4.h in front of them */
#include "gamemain.h"

/* One row for each scene, or for each map of the flat, from 1: model, textures shared with other scenes, half-transparent textures (never any),
   collision, the scene's own textures, mode (read by nobody), and the file to load, which holds all of them but the shared textures. The numbers are
   file numbers, see sys_storage.h; 0: there is none. The last row is empty. */
static GAME_MAPDATA maps_rl[31] = {                       /* Henry's flat, by map, not by scene */
    { 0xf000f022, 0xf000f021, 0, 0xf002f022, 0xf001f022, 1, 0xf000f022 },
    { 0xf000f023, 0xf000f021, 0, 0xf002f023, 0xf001f023, 1, 0xf000f023 },
    { 0xf000f024, 0xf000f021, 0, 0xf002f024, 0xf001f024, 1, 0xf000f024 },
    { 0xf000f025, 0xf000f021, 0, 0xf002f025, 0xf001f025, 1, 0xf000f025 },
    { 0xf000f026, 0xf000f021, 0, 0xf002f026, 0xf001f026, 1, 0xf000f026 },
    { 0xf000f027, 0xf000f021, 0, 0, 0xf001f027, 1, 0xf000f027 },
    { 0xf000f028, 0xf000f021, 0, 0, 0xf001f028, 1, 0xf000f028 },
    { 0xf000f029, 0xf000f021, 0, 0xf002f029, 0xf001f029, 1, 0xf000f029 },
    { 0xf000f02a, 0xf000f021, 0, 0xf002f02a, 0xf001f02a, 1, 0xf000f02a },
    { 0xf000f02b, 0xf000f021, 0, 0xf002f02b, 0xf001f02b, 1, 0xf000f02b },
    { 0xf000f02c, 0xf000f021, 0, 0xf002f02c, 0xf001f02c, 1, 0xf000f02c },
    { 0xf000f02d, 0xf000f021, 0, 0xf002f02d, 0xf001f02d, 1, 0xf000f02d },
    { 0xf000f02e, 0xf000f021, 0, 0, 0xf001f02e, 1, 0xf000f02e },
    { 0xf000f02f, 0xf000f021, 0, 0, 0xf001f02f, 1, 0xf000f02f },
    { 0xf000f030, 0xf000f021, 0, 0xf002f030, 0xf001f030, 1, 0xf000f030 },
    { 0xf000f031, 0xf000f021, 0, 0xf002f031, 0xf001f031, 1, 0xf000f031 },
    { 0xf000f032, 0xf000f021, 0, 0xf002f032, 0xf001f032, 1, 0xf000f032 },
    { 0xf000f033, 0xf000f021, 0, 0xf002f033, 0xf001f033, 1, 0xf000f033 },
    { 0xf000f034, 0xf000f021, 0, 0, 0xf001f034, 1, 0xf000f034 },
    { 0xf000f035, 0xf000f021, 0, 0xf002f035, 0xf001f035, 1, 0xf000f035 },
    { 0xf000f037, 0xf000f021, 0, 0xf002f037, 0xf001f037, 1, 0xf000f037 },
    { 0xf000f038, 0xf000f021, 0, 0xf002f038, 0xf001f038, 1, 0xf000f038 },
    { 0xf000f039, 0xf000f021, 0, 0xf002f039, 0xf001f039, 1, 0xf000f039 },
    { 0xf000f03a, 0xf000f021, 0, 0xf002f03a, 0xf001f03a, 1, 0xf000f03a },
    { 0xf000f03b, 0xf000f021, 0, 0xf002f03b, 0xf001f03b, 1, 0xf000f03b },
    { 0xf000f03c, 0xf000f021, 0, 0xf002f03c, 0xf001f03c, 1, 0xf000f03c },
    { 0xf000f03d, 0xf000f021, 0, 0xf002f03d, 0xf001f03d, 1, 0xf000f03d },
    { 0xf000f03e, 0xf000f021, 0, 0xf002f03e, 0xf001f03e, 1, 0xf000f03e },
    { 0xf000f03f, 0xf000f021, 0, 0xf002f03f, 0xf001f03f, 1, 0xf000f03f },
    { 0xf000f036, 0xf000f021, 0, 0xf002f036, 0xf001f036, 1, 0xf000f036 },
    { 0, 0, 0, 0, 0, 0, 0 },
};
static GAME_MAPDATA maps_sb[26] = {                       /* subway */
    { 0xf000f075, 0xf000f074, 0, 0xf002f075, 0xf001f075, 1, 0xf000f075 },
    { 0xf000f076, 0xf000f074, 0, 0xf002f076, 0xf001f076, 1, 0xf000f076 },
    { 0xf000f077, 0xf000f074, 0, 0xf002f077, 0xf001f077, 1, 0xf000f077 },
    { 0xf000f078, 0xf000f074, 0, 0xf002f078, 0xf001f078, 1, 0xf000f078 },
    { 0xf000f079, 0xf000f074, 0, 0xf002f079, 0xf001f079, 1, 0xf000f079 },
    { 0xf000f07a, 0xf000f074, 0, 0xf001f07a, 0, 0, 0xf000f07a },
    { 0xf000f07b, 0xf000f074, 0, 0xf002f07b, 0xf001f07b, 1, 0xf000f07b },
    { 0xf000f07c, 0xf000f074, 0, 0xf002f07c, 0xf001f07c, 1, 0xf000f07c },
    { 0xf000f07d, 0xf000f074, 0, 0xf002f07d, 0xf001f07d, 1, 0xf000f07d },
    { 0xf000f07e, 0xf000f074, 0, 0xf002f07e, 0xf001f07e, 1, 0xf000f07e },
    { 0xf000f07f, 0xf000f074, 0, 0xf002f07f, 0xf001f07f, 1, 0xf000f07f },
    { 0xf000f080, 0xf000f074, 0, 0xf002f080, 0xf001f080, 1, 0xf000f080 },
    { 0xf000f081, 0xf000f074, 0, 0xf002f081, 0xf001f081, 1, 0xf000f081 },
    { 0xf000f082, 0xf000f074, 0, 0xf002f082, 0xf001f082, 1, 0xf000f082 },
    { 0xf000f083, 0xf000f074, 0, 0xf002f083, 0xf001f083, 1, 0xf000f083 },
    { 0xf000f084, 0xf000f074, 0, 0xf002f084, 0xf001f084, 1, 0xf000f084 },
    { 0xf000f085, 0xf000f074, 0, 0xf002f085, 0xf001f085, 1, 0xf000f085 },
    { 0xf000f086, 0xf000f074, 0, 0xf002f086, 0xf001f086, 1, 0xf000f086 },
    { 0xf000f087, 0xf000f074, 0, 0xf002f087, 0xf001f087, 1, 0xf000f087 },
    { 0xf000f088, 0xf000f074, 0, 0xf002f088, 0xf001f088, 1, 0xf000f088 },
    { 0xf000f089, 0xf000f074, 0, 0xf002f089, 0xf001f089, 1, 0xf000f089 },
    { 0xf000f08a, 0xf000f074, 0, 0xf002f08a, 0xf001f08a, 1, 0xf000f08a },
    { 0xf000f08b, 0xf000f074, 0, 0xf002f08b, 0xf001f08b, 1, 0xf000f08b },
    { 0xf000f08c, 0xf000f074, 0, 0xf002f08c, 0xf001f08c, 1, 0xf000f08c },
    { 0xf000f08d, 0xf000f074, 0, 0xf002f08d, 0xf001f08d, 1, 0xf000f08d },
    { 0, 0, 0, 0, 0, 0, 0 },
};
static GAME_MAPDATA maps_fr[24] = {                       /* forest */
    { 0xf000f0c5, 0xf000f0c4, 0, 0xf002f0c5, 0xf001f0c5, 1, 0xf000f0c5 },
    { 0xf000f0c6, 0xf000f0c4, 0, 0xf002f0c6, 0xf001f0c6, 1, 0xf000f0c6 },
    { 0xf000f0c7, 0xf000f0c4, 0, 0xf002f0c7, 0xf001f0c7, 1, 0xf000f0c7 },
    { 0xf000f0c8, 0xf000f0c4, 0, 0xf002f0c8, 0xf001f0c8, 1, 0xf000f0c8 },
    { 0xf000f0c9, 0xf000f0c4, 0, 0xf002f0c9, 0xf001f0c9, 1, 0xf000f0c9 },
    { 0xf000f0ca, 0xf000f0c4, 0, 0xf002f0ca, 0xf001f0ca, 1, 0xf000f0ca },
    { 0xf000f0cb, 0xf000f0c4, 0, 0xf002f0cb, 0xf001f0cb, 1, 0xf000f0cb },
    { 0xf000f0cc, 0xf000f0c4, 0, 0xf002f0cc, 0xf001f0cc, 1, 0xf000f0cc },
    { 0xf000f0cd, 0xf000f0c4, 0, 0xf002f0cd, 0xf001f0cd, 1, 0xf000f0cd },
    { 0xf000f0ce, 0xf000f0c4, 0, 0xf002f0ce, 0xf001f0ce, 1, 0xf000f0ce },
    { 0xf000f0cf, 0xf000f0c4, 0, 0xf002f0cf, 0xf001f0cf, 1, 0xf000f0cf },
    { 0xf000f0d0, 0xf000f0c4, 0, 0xf002f0d0, 0xf001f0d0, 1, 0xf000f0d0 },
    { 0xf000f0d1, 0xf000f0c4, 0, 0xf002f0d1, 0xf001f0d1, 1, 0xf000f0d1 },
    { 0xf000f0d2, 0xf000f0c4, 0, 0xf002f0d2, 0xf001f0d2, 1, 0xf000f0d2 },
    { 0xf000f0d3, 0xf000f0c4, 0, 0xf002f0d3, 0xf001f0d3, 1, 0xf000f0d3 },
    { 0xf000f0d4, 0xf000f0c4, 0, 0xf002f0d4, 0xf001f0d4, 1, 0xf000f0d4 },
    { 0xf000f0d5, 0xf000f0c4, 0, 0xf002f0d5, 0xf001f0d5, 1, 0xf000f0d5 },
    { 0xf000f0d6, 0xf000f0c4, 0, 0xf002f0d6, 0xf001f0d6, 1, 0xf000f0d6 },
    { 0xf000f0d7, 0xf000f0c4, 0, 0xf002f0d7, 0xf001f0d7, 1, 0xf000f0d7 },
    { 0xf000f0d8, 0xf000f0c4, 0, 0xf002f0d8, 0xf001f0d8, 1, 0xf000f0d8 },
    { 0xf000f0d9, 0xf000f0c4, 0, 0xf002f0d9, 0xf001f0d9, 1, 0xf000f0d9 },
    { 0xf000f0da, 0xf000f0c4, 0, 0xf002f0da, 0xf001f0da, 1, 0xf000f0da },
    { 0xf000f0db, 0xf000f0c4, 0, 0xf002f0db, 0xf001f0db, 1, 0xf000f0db },
    { 0, 0, 0, 0, 0, 0, 0 },
};
static GAME_MAPDATA maps_mz[44] = {                       /* water prison */
    { 0xf000f1a3, 0xf000f1a2, 0, 0xf002f1a3, 0xf001f1a3, 1, 0xf000f1a3 },
    { 0xf001f1a4, 0xf000f1a2, 0, 0xf003f1a4, 0xf002f1a4, 1, 0xf000f1a4 },
    { 0xf000f1a5, 0xf000f1a2, 0, 0xf002f1a5, 0xf001f1a5, 1, 0xf000f1a5 },
    { 0xf001f1a6, 0xf000f1a2, 0, 0xf003f1a6, 0xf002f1a6, 1, 0xf000f1a6 },
    { 0xf001f1a7, 0xf000f1a2, 0, 0xf003f1a7, 0xf002f1a7, 1, 0xf000f1a7 },
    { 0xf001f1a8, 0xf000f1a2, 0, 0xf003f1a8, 0xf002f1a8, 1, 0xf000f1a8 },
    { 0xf001f1a9, 0xf000f1a2, 0, 0xf003f1a9, 0xf002f1a9, 1, 0xf000f1a9 },
    { 0xf001f1aa, 0xf000f1a2, 0, 0xf003f1aa, 0xf002f1aa, 1, 0xf000f1aa },
    { 0xf001f1ab, 0xf000f1a2, 0, 0xf003f1ab, 0xf002f1ab, 1, 0xf000f1ab },
    { 0xf001f1ac, 0xf000f1a2, 0, 0xf003f1ac, 0xf002f1ac, 1, 0xf000f1ac },
    { 0xf000f1ad, 0xf000f1a2, 0, 0xf002f1ad, 0xf001f1ad, 1, 0xf000f1ad },
    { 0xf001f1ae, 0xf000f1a2, 0, 0xf003f1ae, 0xf002f1ae, 1, 0xf000f1ae },
    { 0xf000f1af, 0xf000f1a2, 0, 0xf002f1af, 0xf001f1af, 1, 0xf000f1af },
    { 0xf001f1b0, 0xf000f1a2, 0, 0xf003f1b0, 0xf002f1b0, 1, 0xf000f1b0 },
    { 0xf001f1b1, 0xf000f1a2, 0, 0xf003f1b1, 0xf002f1b1, 1, 0xf000f1b1 },
    { 0xf001f1b2, 0xf000f1a2, 0, 0xf003f1b2, 0xf002f1b2, 1, 0xf000f1b2 },
    { 0xf001f1b3, 0xf000f1a2, 0, 0xf003f1b3, 0xf002f1b3, 1, 0xf000f1b3 },
    { 0xf001f1b4, 0xf000f1a2, 0, 0xf003f1b4, 0xf002f1b4, 1, 0xf000f1b4 },
    { 0xf001f1b5, 0xf000f1a2, 0, 0xf003f1b5, 0xf002f1b5, 1, 0xf000f1b5 },
    { 0xf001f1b6, 0xf000f1a2, 0, 0xf003f1b6, 0xf002f1b6, 1, 0xf000f1b6 },
    { 0xf000f1b7, 0xf000f1a2, 0, 0xf002f1b7, 0xf001f1b7, 1, 0xf000f1b7 },
    { 0xf001f1b8, 0xf000f1a2, 0, 0xf003f1b8, 0xf002f1b8, 1, 0xf000f1b8 },
    { 0xf000f1b9, 0xf000f1a2, 0, 0xf002f1b9, 0xf001f1b9, 1, 0xf000f1b9 },
    { 0xf001f1ba, 0xf000f1a2, 0, 0xf003f1ba, 0xf002f1ba, 1, 0xf000f1ba },
    { 0xf001f1bb, 0xf000f1a2, 0, 0xf003f1bb, 0xf002f1bb, 1, 0xf000f1bb },
    { 0xf001f1bc, 0xf000f1a2, 0, 0xf003f1bc, 0xf002f1bc, 1, 0xf000f1bc },
    { 0xf001f1bd, 0xf000f1a2, 0, 0xf003f1bd, 0xf002f1bd, 1, 0xf000f1bd },
    { 0xf001f1be, 0xf000f1a2, 0, 0xf003f1be, 0xf002f1be, 1, 0xf000f1be },
    { 0xf001f1bf, 0xf000f1a2, 0, 0xf003f1bf, 0xf002f1bf, 1, 0xf000f1bf },
    { 0xf001f1c0, 0xf000f1a2, 0, 0xf003f1c0, 0xf002f1c0, 1, 0xf000f1c0 },
    { 0xf000f1c1, 0xf000f1a2, 0, 0xf002f1c1, 0xf001f1c1, 1, 0xf000f1c1 },
    { 0xf000f1c2, 0xf000f1a2, 0, 0xf002f1c2, 0xf001f1c2, 1, 0xf000f1c2 },
    { 0xf000f1c3, 0xf000f1a2, 0, 0xf002f1c3, 0xf001f1c3, 1, 0xf000f1c3 },
    { 0xf000f1c4, 0xf000f1a2, 0, 0xf002f1c4, 0xf001f1c4, 1, 0xf000f1c4 },
    { 0xf000f1c5, 0xf000f1a2, 0, 0xf002f1c5, 0xf001f1c5, 1, 0xf000f1c5 },
    { 0xf001f1c6, 0xf000f1a2, 0, 0xf003f1c6, 0xf002f1c6, 1, 0xf000f1c6 },
    { 0xf001f1c7, 0xf000f1a2, 0, 0xf003f1c7, 0xf002f1c7, 1, 0xf000f1c7 },
    { 0xf001f1c8, 0xf000f1a2, 0, 0xf003f1c8, 0xf002f1c8, 1, 0xf000f1c8 },
    { 0xf000f1c9, 0xf000f1a2, 0, 0xf002f1c9, 0xf001f1c9, 1, 0xf000f1c9 },
    { 0xf000f1ca, 0xf000f1a2, 0, 0xf002f1ca, 0xf001f1ca, 1, 0xf000f1ca },
    { 0xf000f1cb, 0xf000f1a2, 0, 0xf002f1cb, 0xf001f1cb, 1, 0xf000f1cb },
    { 0xf000f1cc, 0xf000f1a2, 0, 0xf002f1cc, 0xf001f1cc, 1, 0xf000f1cc },
    { 0xf000f1cd, 0xf000f1a2, 0, 0xf002f1cd, 0xf001f1cd, 1, 0xf000f1cd },
    { 0, 0, 0, 0, 0, 0, 0 },
};
static GAME_MAPDATA maps_bd[29] = {                       /* building */
    { 0xf000f125, 0xf000f124, 0, 0xf002f125, 0xf001f125, 1, 0xf000f125 },
    { 0xf000f126, 0xf000f124, 0, 0xf002f126, 0xf001f126, 1, 0xf000f126 },
    { 0xf000f127, 0xf000f124, 0, 0xf002f127, 0xf001f127, 1, 0xf000f127 },
    { 0xf000f128, 0xf000f124, 0, 0xf002f128, 0xf001f128, 1, 0xf000f128 },
    { 0xf000f129, 0xf000f124, 0, 0xf002f129, 0xf001f129, 1, 0xf000f129 },
    { 0xf000f12a, 0xf000f124, 0, 0xf002f12a, 0xf001f12a, 1, 0xf000f12a },
    { 0xf000f12b, 0xf000f124, 0, 0xf002f12b, 0xf001f12b, 1, 0xf000f12b },
    { 0xf000f12c, 0xf000f124, 0, 0xf002f12c, 0xf001f12c, 1, 0xf000f12c },
    { 0xf000f12d, 0xf000f124, 0, 0xf002f12d, 0xf001f12d, 1, 0xf000f12d },
    { 0xf000f12e, 0xf000f124, 0, 0xf002f12e, 0xf001f12e, 1, 0xf000f12e },
    { 0xf000f12f, 0xf000f124, 0, 0xf002f12f, 0xf001f12f, 1, 0xf000f12f },
    { 0xf000f130, 0xf000f124, 0, 0xf002f130, 0xf001f130, 1, 0xf000f130 },
    { 0xf000f131, 0xf000f124, 0, 0xf002f131, 0xf001f131, 1, 0xf000f131 },
    { 0xf000f132, 0xf000f124, 0, 0xf002f132, 0xf001f132, 1, 0xf000f132 },
    { 0xf000f133, 0xf000f124, 0, 0xf002f133, 0xf001f133, 1, 0xf000f133 },
    { 0xf000f134, 0xf000f124, 0, 0xf002f134, 0xf001f134, 1, 0xf000f134 },
    { 0xf000f135, 0xf000f124, 0, 0xf002f135, 0xf001f135, 1, 0xf000f135 },
    { 0xf000f136, 0xf000f124, 0, 0xf002f136, 0xf001f136, 1, 0xf000f136 },
    { 0xf000f137, 0xf000f124, 0, 0xf002f137, 0xf001f137, 1, 0xf000f137 },
    { 0xf000f138, 0xf000f124, 0, 0xf002f138, 0xf001f138, 1, 0xf000f138 },
    { 0xf000f139, 0xf000f124, 0, 0xf002f139, 0xf001f139, 1, 0xf000f139 },
    { 0xf000f13a, 0xf000f124, 0, 0xf002f13a, 0xf001f13a, 1, 0xf000f13a },
    { 0xf000f13b, 0xf000f124, 0, 0xf002f13b, 0xf001f13b, 1, 0xf000f13b },
    { 0xf000f13c, 0xf000f124, 0, 0xf002f13c, 0xf001f13c, 1, 0xf000f13c },
    { 0xf000f13d, 0xf000f124, 0, 0xf002f13d, 0xf001f13d, 1, 0xf000f13d },
    { 0xf000f13e, 0xf000f124, 0, 0xf002f13e, 0xf001f13e, 1, 0xf000f13e },
    { 0xf000f13f, 0xf000f124, 0, 0xf002f13f, 0xf001f13f, 1, 0xf000f13f },
    { 0xf000f140, 0xf000f124, 0, 0xf002f140, 0xf001f140, 1, 0xf000f140 },
    { 0, 0, 0, 0, 0, 0, 0 },
};
static GAME_MAPDATA maps_ie[25] = {                       /* home */
    { 0xf000f170, 0xf000f16f, 0, 0xf002f170, 0xf001f170, 1, 0xf000f170 },
    { 0xf000f171, 0xf000f16f, 0, 0xf002f171, 0xf001f171, 1, 0xf000f171 },
    { 0xf000f172, 0xf000f16f, 0, 0xf002f172, 0xf001f172, 1, 0xf000f172 },
    { 0xf000f173, 0xf000f16f, 0, 0xf002f173, 0xf001f173, 1, 0xf000f173 },
    { 0xf000f174, 0xf000f16f, 0, 0xf002f174, 0xf001f174, 1, 0xf000f174 },
    { 0xf000f175, 0xf000f16f, 0, 0xf002f175, 0xf001f175, 1, 0xf000f175 },
    { 0xf000f176, 0xf000f16f, 0, 0xf002f176, 0xf001f176, 1, 0xf000f176 },
    { 0xf000f177, 0xf000f16f, 0, 0xf002f177, 0xf001f177, 1, 0xf000f177 },
    { 0xf000f178, 0xf000f16f, 0, 0xf002f178, 0xf001f178, 1, 0xf000f178 },
    { 0xf000f179, 0xf000f16f, 0, 0xf002f179, 0xf001f179, 1, 0xf000f179 },
    { 0xf000f17a, 0xf000f16f, 0, 0xf002f17a, 0xf001f17a, 1, 0xf000f17a },
    { 0xf000f17b, 0xf000f16f, 0, 0xf002f17b, 0xf001f17b, 1, 0xf000f17b },
    { 0xf000f17c, 0xf000f16f, 0, 0xf002f17c, 0xf001f17c, 1, 0xf000f17c },
    { 0xf000f17d, 0xf000f16f, 0, 0xf002f17d, 0xf001f17d, 1, 0xf000f17d },
    { 0xf000f17e, 0xf000f16f, 0, 0xf002f17e, 0xf001f17e, 1, 0xf000f17e },
    { 0xf000f17f, 0xf000f16f, 0, 0xf002f17f, 0xf001f17f, 1, 0xf000f17f },
    { 0xf000f180, 0xf000f16f, 0, 0xf002f180, 0xf001f180, 1, 0xf000f180 },
    { 0xf000f181, 0xf000f16f, 0, 0xf002f181, 0xf001f181, 1, 0xf000f181 },
    { 0xf000f182, 0xf000f16f, 0, 0xf002f182, 0xf001f182, 1, 0xf000f182 },
    { 0xf000f183, 0xf000f16f, 0, 0xf002f183, 0xf001f183, 1, 0xf000f183 },
    { 0xf000f184, 0xf000f16f, 0, 0, 0, 1, 0xf000f184 },
    { 0xf000f185, 0xf000f16f, 0, 0xf002f185, 0xf001f185, 1, 0xf000f185 },
    { 0xf000f186, 0xf000f16f, 0, 0xf002f186, 0xf001f186, 1, 0xf000f186 },
    { 0xf000f187, 0xf000f16f, 0, 0xf003f187, 0xf001f187, 1, 0xf000f187 },
    { 0, 0, 0, 0, 0, 0, 0 },
};
static GAME_MAPDATA maps_hs[35] = {                       /* hospital */
    { 0xf000f147, 0xf000f146, 0, 0xf002f147, 0xf001f147, 1, 0xf000f147 },
    { 0xf000f148, 0xf000f146, 0, 0xf002f148, 0xf001f148, 1, 0xf000f148 },
    { 0xf000f149, 0xf000f146, 0, 0xf002f149, 0xf001f149, 1, 0xf000f149 },
    { 0xf000f14a, 0xf000f146, 0, 0xf002f14a, 0xf001f14a, 1, 0xf000f14a },
    { 0xf000f14b, 0xf000f146, 0, 0xf002f14b, 0xf001f14b, 1, 0xf000f14b },
    { 0xf000f14c, 0xf000f146, 0, 0xf002f14c, 0xf001f14c, 1, 0xf000f14c },
    { 0xf000f14d, 0xf000f146, 0, 0xf002f14d, 0xf001f14d, 1, 0xf000f14d },
    { 0xf000f14e, 0xf000f146, 0, 0xf002f14e, 0xf001f14e, 1, 0xf000f14e },
    { 0xf000f14f, 0xf000f146, 0, 0xf002f14f, 0xf001f14f, 1, 0xf000f14f },
    { 0xf000f150, 0xf000f146, 0, 0xf002f150, 0xf001f150, 1, 0xf000f150 },
    { 0xf000f151, 0xf000f146, 0, 0xf002f151, 0xf001f151, 1, 0xf000f151 },
    { 0xf000f152, 0xf000f146, 0, 0xf002f152, 0xf001f152, 1, 0xf000f152 },
    { 0xf000f153, 0xf000f146, 0, 0xf002f153, 0xf001f153, 1, 0xf000f153 },
    { 0xf000f154, 0xf000f146, 0, 0xf002f154, 0xf001f154, 1, 0xf000f154 },
    { 0xf000f155, 0xf000f146, 0, 0xf002f155, 0xf001f155, 1, 0xf000f155 },
    { 0xf000f156, 0xf000f146, 0, 0xf002f156, 0xf001f156, 1, 0xf000f156 },
    { 0xf000f157, 0xf000f146, 0, 0xf002f157, 0xf001f157, 1, 0xf000f157 },
    { 0xf000f158, 0xf000f146, 0, 0xf002f158, 0xf001f158, 1, 0xf000f158 },
    { 0xf000f159, 0xf000f146, 0, 0xf002f159, 0xf001f159, 1, 0xf000f159 },
    { 0xf000f15a, 0xf000f146, 0, 0xf002f15a, 0xf001f15a, 1, 0xf000f15a },
    { 0xf000f15b, 0xf000f146, 0, 0xf002f15b, 0xf001f15b, 1, 0xf000f15b },
    { 0xf000f15c, 0xf000f146, 0, 0xf002f15c, 0xf001f15c, 1, 0xf000f15c },
    { 0xf000f15d, 0xf000f146, 0, 0xf002f15d, 0xf001f15d, 1, 0xf000f15d },
    { 0xf000f15e, 0xf000f146, 0, 0xf002f15e, 0xf001f15e, 1, 0xf000f15e },
    { 0xf000f15f, 0xf000f146, 0, 0xf002f15f, 0xf001f15f, 1, 0xf000f15f },
    { 0xf000f160, 0xf000f146, 0, 0xf002f160, 0xf001f160, 1, 0xf000f160 },
    { 0xf000f161, 0xf000f146, 0, 0xf002f161, 0xf001f161, 1, 0xf000f161 },
    { 0xf000f162, 0xf000f146, 0, 0xf002f162, 0xf001f162, 1, 0xf000f162 },
    { 0xf000f163, 0xf000f146, 0, 0xf002f163, 0xf001f163, 1, 0xf000f163 },
    { 0xf000f164, 0xf000f146, 0, 0xf002f164, 0xf001f164, 1, 0xf000f164 },
    { 0xf000f165, 0xf000f146, 0, 0xf002f165, 0xf001f165, 1, 0xf000f165 },
    { 0xf000f166, 0xf000f146, 0, 0xf002f166, 0xf001f166, 1, 0xf000f166 },
    { 0xf000f167, 0xf000f146, 0, 0xf002f167, 0xf001f167, 1, 0xf000f167 },
    { 0xf000f168, 0xf000f146, 0, 0xf002f168, 0xf001f168, 1, 0xf000f168 },
    { 0, 0, 0, 0, 0, 0, 0 },
};
static GAME_MAPDATA maps_cm[26] = {                       /* past home */
    { 0xf000f0f0, 0xf000f0ef, 0, 0xf002f0f0, 0xf001f0f0, 1, 0xf000f0f0 },
    { 0xf000f0f1, 0xf000f0ef, 0, 0xf002f0f1, 0xf001f0f1, 1, 0xf000f0f1 },
    { 0xf000f0f2, 0xf000f0ef, 0, 0xf002f0f2, 0xf001f0f2, 1, 0xf000f0f2 },
    { 0xf000f0f3, 0xf000f0ef, 0, 0xf002f0f3, 0xf001f0f3, 1, 0xf000f0f3 },
    { 0xf000f0f4, 0xf000f0ef, 0, 0xf002f0f4, 0xf001f0f4, 1, 0xf000f0f4 },
    { 0xf000f0f5, 0xf000f0ef, 0, 0xf002f0f5, 0xf001f0f5, 1, 0xf000f0f5 },
    { 0xf000f0f6, 0xf000f0ef, 0, 0xf002f0f6, 0xf001f0f6, 1, 0xf000f0f6 },
    { 0xf000f0f7, 0xf000f0ef, 0, 0xf002f0f7, 0xf001f0f7, 1, 0xf000f0f7 },
    { 0xf000f0f8, 0xf000f0ef, 0, 0xf002f0f8, 0xf001f0f8, 1, 0xf000f0f8 },
    { 0xf000f0f9, 0xf000f0ef, 0, 0xf002f0f9, 0xf001f0f9, 1, 0xf000f0f9 },
    { 0xf000f0fa, 0xf000f0ef, 0, 0xf002f0fa, 0xf001f0fa, 1, 0xf000f0fa },
    { 0xf000f0fb, 0xf000f0ef, 0, 0xf002f0fb, 0xf001f0fb, 1, 0xf000f0fb },
    { 0xf000f0fc, 0xf000f0ef, 0, 0xf002f0fc, 0xf001f0fc, 1, 0xf000f0fc },
    { 0xf000f0fd, 0xf000f0ef, 0, 0xf002f0fd, 0xf001f0fd, 1, 0xf000f0fd },
    { 0xf000f0fe, 0xf000f0ef, 0, 0xf002f0fe, 0xf001f0fe, 1, 0xf000f0fe },
    { 0xf000f0ff, 0xf000f0ef, 0, 0xf002f0ff, 0xf001f0ff, 1, 0xf000f0ff },
    { 0xf000f100, 0xf000f0ef, 0, 0xf002f100, 0xf001f100, 1, 0xf000f100 },
    { 0xf000f101, 0xf000f0ef, 0, 0xf002f101, 0xf001f101, 1, 0xf000f101 },
    { 0xf000f102, 0xf000f0ef, 0, 0xf002f102, 0xf001f102, 1, 0xf000f102 },
    { 0xf000f103, 0xf000f0ef, 0, 0xf002f103, 0xf001f103, 1, 0xf000f103 },
    { 0xf000f104, 0xf000f0ef, 0, 0xf002f104, 0xf001f104, 1, 0xf000f104 },
    { 0xf000f104, 0xf000f0ef, 0, 0xf002f104, 0xf001f104, 1, 0xf000f104 },               /* scene 22 is the map of 21 once more */
    { 0xf000f105, 0xf000f0ef, 0, 0xf002f105, 0xf001f105, 1, 0xf000f105 },
    { 0xf000f106, 0xf000f0ef, 0, 0xf002f106, 0xf001f106, 1, 0xf000f106 },
    { 0xf000f107, 0xf000f0ef, 0, 0xf002f107, 0xf001f107, 1, 0xf000f107 },
    { 0, 0, 0, 0, 0, 0, 0 },
};
static GAME_MAPDATA maps_ls[3] = {                       /* last */
    { 0xf000f18e, 0xf000f18d, 0, 0xf002f18e, 0xf001f18e, 1, 0xf000f18e },
    { 0xf000f18f, 0xf000f18d, 0, 0xf002f18f, 0xf001f18f, 1, 0xf000f18f },
    { 0, 0, 0, 0, 0, 0, 0 },
};
static GAME_MAPDATA maps_gt[13] = {                       /* tunnel. The last map is scene 1 as it is the first time */
    { 0xf000f09c, 0xf000f09b, 0, 0xf002f09c, 0xf001f09c, 1, 0xf000f09c },
    { 0xf000f09d, 0xf000f09b, 0, 0, 0xf001f09d, 1, 0xf000f09d },
    { 0xf000f09e, 0xf000f09b, 0, 0, 0xf001f09e, 1, 0xf000f09e },
    { 0xf000f09f, 0xf000f09b, 0, 0, 0xf001f09f, 1, 0xf000f09f },
    { 0xf000f0a0, 0xf000f09b, 0, 0, 0xf001f0a0, 1, 0xf000f0a0 },
    { 0xf000f0a1, 0xf000f09b, 0, 0, 0xf001f0a1, 1, 0xf000f0a1 },
    { 0xf000f0a2, 0xf000f09b, 0, 0, 0xf001f0a2, 1, 0xf000f0a2 },
    { 0xf000f0a3, 0xf000f09b, 0, 0, 0xf001f0a3, 1, 0xf000f0a3 },
    { 0xf000f0a4, 0xf000f09b, 0, 0, 0xf001f0a4, 1, 0xf000f0a4 },
    { 0xf000f0a5, 0xf000f09b, 0, 0, 0xf001f0a5, 1, 0xf000f0a5 },
    { 0xf000f0a6, 0xf000f09b, 0, 0, 0xf001f0a6, 1, 0xf000f0a6 },
    { 0xf000f0a7, 0xf000f09b, 0, 0xf002f0a7, 0xf001f0a7, 1, 0xf000f0a7 },
    { 0, 0, 0, 0, 0, 0, 0 },
};
static GAME_MAPDATA maps_st[8] = {                       /* spiral */
    { 0xf000f1d3, 0xf000f1d2, 0, 0xf002f1d3, 0xf001f1d3, 1, 0xf000f1d3 },
    { 0xf000f1d4, 0xf000f1d2, 0, 0xf002f1d4, 0xf001f1d4, 1, 0xf000f1d4 },
    { 0xf000f1d5, 0xf000f1d2, 0, 0xf002f1d5, 0xf001f1d5, 1, 0xf000f1d5 },
    { 0xf000f1d6, 0xf000f1d2, 0, 0xf002f1d6, 0xf001f1d6, 1, 0xf000f1d6 },
    { 0xf000f1d7, 0xf000f1d2, 0, 0xf002f1d7, 0xf001f1d7, 1, 0xf000f1d7 },
    { 0xf000f1d8, 0xf000f1d2, 0, 0xf002f1d8, 0xf001f1d8, 1, 0xf000f1d8 },
    { 0xf000f1d9, 0xf000f1d2, 0, 0xf002f1d9, 0xf001f1d9, 1, 0xf000f1d9 },
    { 0, 0, 0, 0, 0, 0, 0 },
};

static GAME_MAPDATA *tbl[15] = {                /* by GAME_STAGE_... */
    0, maps_rl, maps_sb, maps_fr, maps_mz, maps_bd, maps_ie, maps_hs, maps_cm, maps_ls, maps_gt, maps_st, 0, 0, 0
};

/* For each of the flat's seven scenes, which map to show once an event has happened. The first row whose event flag is set counts, so the latest
   state stands first; flag 0 is always true. rl00 is scene 1, and so on. */
typedef struct { int mapnum, flag; } GAME_CROSSDATA;
static GAME_CROSSDATA cross_tbl_rl00[10] = {    /* the living room */
    { RL_MAP_LIVING_ENDING, EVENT_ENDING_4 }, { RL_MAP_LIVING_STRAIGHT, EVENT_ENDING_3 }, { RL_MAP_LIVING_ENDING, EVENT_ENDING_2 },
    { RL_MAP_LIVING_DOOR_OPEN, EVENT_FRONT_DOOR_OPEN }, { RL_MAP_LIVING_NOISE, EVENT_RADIO_NOISE_ONLY }, { RL_MAP_LIVING_NIGHT, EVENT_LATTER_HALF },
    { RL_MAP_LIVING_EVENING, EVENT_MZ_LAST_DEMO_OVER }, { RL_MAP_LIVING_STRAIGHT, EVENT_FURNITURE_STRAIGHT },
    { RL_MAP_LIVING_DAYTIME, EVENT_AFTER_PROLOGUE }, { RL_MAP_LIVING_PROLOGUE, 0 }
};
static GAME_CROSSDATA cross_tbl_rl01[5] = {     /* the bedroom */
    { RL_MAP_BEDROOM_DAYTIME, EVENT_ENDING_3 }, { RL_MAP_BEDROOM_NIGHT, EVENT_LATTER_HALF }, { RL_MAP_BEDROOM_EVENING, EVENT_MZ_LAST_DEMO_OVER },
    { RL_MAP_BEDROOM_DAYTIME, EVENT_AFTER_PROLOGUE }, { RL_MAP_BEDROOM_PROLOGUE, 0 }
};
static GAME_CROSSDATA cross_tbl_rl02[7] = {     /* the bathroom */
    { RL_MAP_BATHROOM_NIGHT, EVENT_LATTER_HALF }, { RL_MAP_BATHROOM_TO_HOME, EVENT_BD_LAST_DEMO_OVER },
    { RL_MAP_BATHROOM_TO_BUILDING, EVENT_MZ_LAST_DEMO_OVER }, { RL_MAP_BATHROOM_TO_WATER, EVENT_FR_LAST_DEMO_OVER },
    { RL_MAP_BATHROOM_TO_FOREST, EVENT_SB_LAST_DEMO_OVER }, { RL_MAP_BATHROOM_TO_SUBWAY, EVENT_BATH_NOISE_OVER }, { RL_MAP_BATHROOM, 0 }
};
static GAME_CROSSDATA cross_tbl_rl03[3] = {     /* the store room */
    { RL_MAP_STORE_ROOM_LAST, EVENT_CM21_DEMO_OVER }, { RL_MAP_STORE_ROOM_PLATES, EVENT_IE_FIRST_DEMO_OVER }, { RL_MAP_STORE_ROOM, 0 }
};
static GAME_CROSSDATA cross_tbl_rl04[2] = {     /* the room behind the living room's wall */
    { RL_MAP_HIDDEN_ROOM_EMPTY, EVENT_CM_FILM_OVER }, { RL_MAP_HIDDEN_ROOM, 0 }
};
static GAME_CROSSDATA cross_tbl_rl05[3] = {     /* Eileen's room, as the hole in the wall shows it */
    { RL_MAP_EILEENS_NIGHT, EVENT_LATTER_HALF }, { RL_MAP_EILEENS_EVENING, EVENT_MZ_LAST_DEMO_OVER }, { RL_MAP_EILEENS_DAYTIME, 0 }
};
static GAME_CROSSDATA cross_tbl_rl06[2] = {     /* the hallway outside, as the peephole of the front door shows it */
    { RL_MAP_HALLWAY_NIGHT, EVENT_LATTER_HALF }, { RL_MAP_HALLWAY, 0 }
};

/* Returns the files of the scene that runs, 0 if its stage has no maps. */
// XBOX 0x000f9a10 PC 0x004f6e30
GAME_MAPDATA *GameMapsetGetTable(void)
{
    int idx = gamew.scene - 1;

    if (gamew.stage == GAME_STAGE_3LDK || gamew.stage == GAME_STAGE_TUNNEL) idx = gamew.real_scene - 1;
    if (!tbl[gamew.stage]) return 0;
    return &tbl[gamew.stage][idx];
}

// XBOX 0x000f9a40 PC 0x004f6e60
static int _tbl2scene(GAME_CROSSDATA *ctbl)
{
    int i;

    for (i = 0; ; i++) {
        if (ctbl[i].flag == 0) return ctbl[i].mapnum;
        if (EVENT_FLAG_CHECK(ctbl[i].flag)) return ctbl[i].mapnum;
    }
}

/* The map of the scene of the flat that runs. */
// XBOX 0x000f9a90 PC 0x004f6eb0
static int _get_3ldk_scene(void)
{
    switch (gamew.scene) {
    case SCENE_RL00_LIVING_ROOM: return _tbl2scene(cross_tbl_rl00);
    case SCENE_RL01_BEDROOM: return _tbl2scene(cross_tbl_rl01);
    case SCENE_RL02_BATHROOM: return _tbl2scene(cross_tbl_rl02);
    case SCENE_RL03_STORE_ROOM: return _tbl2scene(cross_tbl_rl03);
    case SCENE_RL04_HIDDEN_ROOM: return _tbl2scene(cross_tbl_rl04);
    case SCENE_RL05_EILEENS_ROOM: return _tbl2scene(cross_tbl_rl05);
    case SCENE_RL06_HALLWAY: return _tbl2scene(cross_tbl_rl06);
    }
    return 1;
}

/* The same for any scene of the flat. */
// XBOX 0x000f9b30 PC 0x004f6f50
int GameMapsetGet3ldkScene(int scene)
{
    switch (scene) {
    case SCENE_RL00_LIVING_ROOM: return _tbl2scene(cross_tbl_rl00);
    case SCENE_RL01_BEDROOM: return _tbl2scene(cross_tbl_rl01);
    case SCENE_RL02_BATHROOM: return _tbl2scene(cross_tbl_rl02);
    case SCENE_RL03_STORE_ROOM: return _tbl2scene(cross_tbl_rl03);
    case SCENE_RL04_HIDDEN_ROOM: return _tbl2scene(cross_tbl_rl04);
    case SCENE_RL05_EILEENS_ROOM: return _tbl2scene(cross_tbl_rl05);
    case SCENE_RL06_HALLWAY: return _tbl2scene(cross_tbl_rl06);
    }
    return 1;
}

/* Returns the file with the map of the scene that is about to be loaded, and sets gamew.real_scene. The game asks only in the flat and the tunnel
   (game_fileread.c): the other stages have their maps in the lists of scene_file_*.c. So the last branch is never reached. */
// XBOX 0x000f9bc0 PC 0x004f6fe0
int GameMapsetGetFileID(void)
{
    GAME_MAPDATA *dat;

    if (gamew.stage == GAME_STAGE_3LDK) {
        gamew.real_scene = _get_3ldk_scene();
        dat = &tbl[gamew.stage][gamew.real_scene - 1];
    } else if (gamew.stage == GAME_STAGE_TUNNEL) {
        if (gamew.scene == SCENE_GT01_TO_SUBWAY && !EVENT_FLAG_CHECK(EVENT_TUNNEL_PASSED)) {
            gamew.real_scene = GT_MAP_FIRST_TIME;
            dat = &tbl[gamew.stage][gamew.real_scene - 1];
        } else {
            gamew.real_scene = gamew.scene;
            dat = GameMapsetGetTable();
        }
    } else {
        dat = GameMapsetGetTable();
        gamew.real_scene = gamew.scene;
    }
    return dat->file;
}
