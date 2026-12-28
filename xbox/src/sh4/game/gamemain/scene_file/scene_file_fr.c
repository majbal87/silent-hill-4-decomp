/* sh4/game/gamemain/scene_file/scene_file_fr.c: the files of the forest world.
   stage_file: those of the whole stage; _01 and on: those of each scene; 0xfffffff ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"

static int stage_file[11] = {
    0xf000f0c4, 0xf000f0ac, 0xf000f0ad, 0xf000f20a, 0xf000f066, 0xf000f020, 0xf000f003, 0xf000f057, 0xf000f0b5, 0xf000f0df, 0xfffffff,
};
static int _01[4] = { 0xf000f0c5, 0xf000f0b8, 0xf000f0ba, 0xfffffff };
static int _02[2] = { 0xf000f0c6, 0xfffffff };
static int _03[3] = { 0xf000f0c7, 0xf000f0b9, 0xfffffff };
static int _04[3] = { 0xf000f0c8, 0xf000f0b9, 0xfffffff };
static int _05[2] = { 0xf000f0c9, 0xfffffff };
static int _06[3] = { 0xf000f0ca, 0xf000f0c0, 0xfffffff };
static int _07[3] = { 0xf000f0cb, 0xf000f068, 0xfffffff };
static int _08[4] = { 0xf000f0cc, 0xf000f068, 0xf000f0b9, 0xfffffff };
static int _09[5] = { 0xf000f0cd, 0xf000f0c0, 0xf000f0c2, 0xf000f0c3, 0xfffffff };
static int _10[5] = { 0xf000f0ce, 0xf000f0dc, 0xf000f068, 0xf000f0b9, 0xfffffff };
static int _11[3] = { 0xf000f0cf, 0xf000f0b9, 0xfffffff };
static int _12[4] = { 0xf000f0d0, 0xf000f068, 0xf000f0b9, 0xfffffff };
static int _13[2] = { 0xf000f0d1, 0xfffffff };
static int _14[3] = { 0xf000f0d2, 0xf000f0dd, 0xfffffff };
static int _15[4] = { 0xf000f0d3, 0xf000f0b8, 0xf000f0ba, 0xfffffff };
static int _16[2] = { 0xf000f0d4, 0xfffffff };
static int _17[2] = { 0xf000f0d5, 0xfffffff };
static int _18[4] = { 0xf000f0d6, 0xf000f0b8, 0xf000f0ba, 0xfffffff };
static int _19[4] = { 0xf000f0d7, 0xf000f0c1, 0xf000f0e0, 0xfffffff };
static int _20[3] = { 0xf000f0d8, 0xf000f0c0, 0xfffffff };
static int _21[2] = { 0xf000f0d9, 0xfffffff };
static int _22[2] = { 0xf000f0da, 0xfffffff };
static int _23[2] = { 0xf000f0db, 0xfffffff };
int *scene_files_fr[25] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, 0,
};
