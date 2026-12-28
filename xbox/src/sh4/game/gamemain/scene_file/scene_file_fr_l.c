/* sh4/game/gamemain/scene_file/scene_file_fr_l.c: the files of the forest world, second half of the game.
   stage_file: those of the whole stage; _01 and on: those of each scene; 0xfffffff ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"

static int stage_file[15] = {
    0xf000f0c4, 0xf000f0ad, 0xf000f0ac, 0xf000f0b6, 0xf000f20a, 0xf000f003, 0xf000f057, 0xf000f058, 0xf000f05a, 0xf000f05b, 0xf000f066, 0xf000f020,
    0xf000f0bf, 0xf000f0df, 0xfffffff,
};
static int _01[3] = { 0xf000f0c5, 0xf000f071, 0xfffffff };
static int _02[3] = { 0xf000f0c6, 0xf000f071, 0xfffffff };
static int _03[8] = { 0xf000f0c7, 0xf000f069, 0xf000f0b7, 0xf000f0b8, 0xf000f0ba, 0xf000f0bb, 0xf000f06a, 0xfffffff };
static int _04[7] = { 0xf000f0c8, 0xf000f0b8, 0xf000f0bc, 0xf000f0ba, 0xf000f0bb, 0xf000f06a, 0xfffffff };
static int _05[5] = { 0xf000f0c9, 0xf000f0b8, 0xf000f0bc, 0xf000f0b9, 0xfffffff };
static int _06[4] = { 0xf000f0ca, 0xf000f0b8, 0xf000f0bc, 0xfffffff };
static int _07[4] = { 0xf000f0cb, 0xf000f0b8, 0xf000f0bc, 0xfffffff };
static int _08[5] = { 0xf000f0cc, 0xf000f0b8, 0xf000f0bc, 0xf000f0bd, 0xfffffff };
static int _09[4] = { 0xf000f0cd, 0xf000f0c2, 0xf000f278, 0xfffffff };
static int _10[3] = { 0xf000f0ce, 0xf000f0bd, 0xfffffff };
static int _11[7] = { 0xf000f0cf, 0xf000f0bb, 0xf000f0be, 0xf000f06b, 0xf000f0b8, 0xf000f0ba, 0xfffffff };
static int _12[4] = { 0xf000f0d0, 0xf000f0bd, 0xf000f0b9, 0xfffffff };
static int _13[4] = { 0xf000f0d1, 0xf000f072, 0xf000f0b9, 0xfffffff };
static int _14[5] = { 0xf000f0d2, 0xf000f0de, 0xf000f072, 0xf000f068, 0xfffffff };
static int _15[4] = { 0xf000f0d3, 0xf000f072, 0xf000f068, 0xfffffff };
static int _16[4] = { 0xf000f0d4, 0xf000f0c1, 0xf000f0e0, 0xfffffff };
static int _17[2] = { 0xf000f0d5, 0xfffffff };
static int _18[2] = { 0xf000f0d6, 0xfffffff };
static int _19[6] = { 0xf000f0d7, 0xf000f072, 0xf000f0b9, 0xf000f0c1, 0xf000f0e0, 0xfffffff };
static int _20[2] = { 0xf000f0d8, 0xfffffff };
static int _21[2] = { 0xf000f0d9, 0xfffffff };
static int _22[2] = { 0xf000f0da, 0xfffffff };
static int _23[4] = { 0xf000f0db, 0xf000f269, 0xf000f268, 0xfffffff };
int *scene_files_fr_l[25] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, 0,
};
