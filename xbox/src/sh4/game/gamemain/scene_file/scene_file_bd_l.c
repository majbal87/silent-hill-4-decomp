/* sh4/game/gamemain/scene_file/scene_file_bd_l.c: the files of the building world, second half of the game.
   stage_file: those of the whole stage; _01 and on: those of each scene; 0xfffffff ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"

static int stage_file[13] = {
    0xf000f124, 0xf000f10f, 0xf000f110, 0xf000f11a, 0xf000f20a, 0xf000f057, 0xf000f003, 0xf000f058, 0xf000f05a, 0xf000f05b, 0xf000f066, 0xf000f020,
    0xfffffff,
};
static int _01[3] = { 0xf000f125, 0xf000f068, 0xfffffff };
static int _02[5] = { 0xf000f126, 0xf000f0e7, 0xf000f0e9, 0xf000f068, 0xfffffff };
static int _03[5] = { 0xf000f127, 0xf000f0e7, 0xf000f0e9, 0xf000f122, 0xfffffff };
static int _04[7] = { 0xf000f128, 0xf000f0b8, 0xf000f0ba, 0xf000f06c, 0xf000f070, 0xf000f0b9, 0xfffffff };
static int _05[2] = { 0xf000f129, 0xfffffff };
static int _06[4] = { 0xf000f12a, 0xf000f071, 0xf000f0b9, 0xfffffff };
static int _07[4] = { 0xf000f12b, 0xf000f0bb, 0xf000f0be, 0xfffffff };
static int _08[4] = { 0xf000f12c, 0xf000f0e7, 0xf000f0e9, 0xfffffff };
static int _09[2] = { 0xf000f12d, 0xfffffff };
static int _10[6] = { 0xf000f12e, 0xf000f0bb, 0xf000f123, 0xf000f0be, 0xf000f06e, 0xfffffff };
static int _11[4] = { 0xf000f12f, 0xf000f067, 0xf000f06e, 0xfffffff };
static int _12[2] = { 0xf000f130, 0xfffffff };
static int _13[4] = { 0xf000f131, 0xf000f004, 0xf000f071, 0xfffffff };
static int _14[3] = { 0xf000f132, 0xf000f071, 0xfffffff };
static int _15[2] = { 0xf000f133, 0xfffffff };
static int _16[8] = { 0xf000f134, 0xf000f0e7, 0xf000f0e9, 0xf000f0b8, 0xf000f0bc, 0xf000f0bf, 0xf000f0b9, 0xfffffff };
static int _17[3] = { 0xf000f135, 0xf000f20b, 0xfffffff };
static int _18[3] = { 0xf000f136, 0xf000f068, 0xfffffff };
static int _19[3] = { 0xf000f137, 0xf000f06e, 0xfffffff };
static int _20[2] = { 0xf000f138, 0xfffffff };
static int _21[9] = { 0xf000f139, 0xf000f0bb, 0xf000f123, 0xf000f0b8, 0xf000f0bc, 0xf000f0bf, 0xf000f06c, 0xf000f070, 0xfffffff };
static int _22[4] = { 0xf000f13a, 0xf000f0e7, 0xf000f0e9, 0xfffffff };
static int _23[7] = { 0xf000f13b, 0xf000f0bb, 0xf000f123, 0xf000f0be, 0xf000f06c, 0xf000f070, 0xfffffff };
static int _24[3] = { 0xf000f13c, 0xf000f0b9, 0xfffffff };
static int _25[4] = { 0xf000f13d, 0xf000f071, 0xf000f068, 0xfffffff };
static int _26[2] = { 0xf000f13e, 0xfffffff };
static int _27[3] = { 0xf000f13f, 0xf000f0b9, 0xfffffff };
static int _28[7] = { 0xf000f140, 0xf000f0bb, 0xf000f123, 0xf000f0be, 0xf000f06c, 0xf000f070, 0xfffffff };
int *scene_files_bd_l[30] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, _26, _27, _28, 0,
};
