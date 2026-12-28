/* sh4/game/gamemain/scene_file/scene_file_bd.c: the files of the building world.
   stage_file: those of the whole stage; _01 and on: those of each scene; 0xfffffff ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"

static int stage_file[10] = {
    0xf000f124, 0xf000f10f, 0xf000f110, 0xf000f20a, 0xf000f003, 0xf000f057, 0xf000f066, 0xf000f020, 0xf000f119, 0xfffffff,
};
static int _01[3] = { 0xf000f125, 0xf000f071, 0xfffffff };
static int _02[3] = { 0xf000f126, 0xf000f071, 0xfffffff };
static int _03[2] = { 0xf000f127, 0xfffffff };
static int _04[4] = { 0xf000f128, 0xf000f071, 0xf000f068, 0xfffffff };
static int _05[3] = { 0xf000f129, 0xf000f071, 0xfffffff };
static int _06[3] = { 0xf000f12a, 0xf000f06e, 0xfffffff };
static int _07[5] = { 0xf000f12b, 0xf000f0bb, 0xf000f0be, 0xf000f121, 0xfffffff };
static int _08[2] = { 0xf000f12c, 0xfffffff };
static int _09[2] = { 0xf000f12d, 0xfffffff };
static int _10[5] = { 0xf000f12e, 0xf000f0bb, 0xf000f0be, 0xf000f06e, 0xfffffff };
static int _11[3] = { 0xf000f12f, 0xf000f067, 0xfffffff };
static int _12[2] = { 0xf000f130, 0xfffffff };
static int _13[6] = { 0xf000f131, 0xf000f0bb, 0xf000f0be, 0xf000f123, 0xf000f004, 0xfffffff };
static int _14[3] = { 0xf000f132, 0xf000f06e, 0xfffffff };
static int _15[3] = { 0xf000f133, 0xf000f118, 0xfffffff };
static int _16[5] = { 0xf000f134, 0xf000f0bb, 0xf000f0be, 0xf000f123, 0xfffffff };
static int _17[2] = { 0xf000f135, 0xfffffff };
static int _18[3] = { 0xf000f136, 0xf000f11f, 0xfffffff };
static int _19[2] = { 0xf000f137, 0xfffffff };
static int _20[4] = { 0xf000f138, 0xf000f0bb, 0xf000f123, 0xfffffff };
static int _21[2] = { 0xf000f139, 0xfffffff };
static int _22[2] = { 0xf000f13a, 0xfffffff };
static int _23[4] = { 0xf000f13b, 0xf000f068, 0xf000f0b9, 0xfffffff };
static int _24[2] = { 0xf000f13c, 0xfffffff };
static int _25[2] = { 0xf000f13d, 0xfffffff };
static int _26[4] = { 0xf000f13e, 0xf000f0bb, 0xf000f0be, 0xfffffff };
static int _27[2] = { 0xf000f13f, 0xfffffff };
static int _28[2] = { 0xf000f140, 0xfffffff };
int *scene_files_bd[30] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, _26, _27, _28, 0,
};
