/* sh4/game/gamemain/scene_file/scene_file_cm.c: the files of the apartment world of the past.
   stage_file: those of the whole stage; _01 and on: those of each scene; 0xfffffff ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"

static int stage_file[13] = {
    0xf000f0ef, 0xf000f0e6, 0xf000f0e4, 0xf000f0e5, 0xf000f20a, 0xf000f057, 0xf000f003, 0xf000f058, 0xf000f05a, 0xf000f05b, 0xf000f066, 0xf000f020,
    0xfffffff,
};
static int _01[4] = { 0xf000f0f0, 0xf000f0e7, 0xf000f0e8, 0xfffffff };
static int _02[3] = { 0xf000f0f1, 0xf000f0bd, 0xfffffff };
static int _03[2] = { 0xf000f0f2, 0xfffffff };
static int _04[3] = { 0xf000f0f3, 0xf000f0bd, 0xfffffff };
static int _05[7] = { 0xf000f0f4, 0xf000f0b8, 0xf000f0bc, 0xf000f0bf, 0xf000f0bb, 0xf000f06a, 0xfffffff };
static int _06[3] = { 0xf000f0f5, 0xf000f0ea, 0xfffffff };
static int _07[2] = { 0xf000f0f6, 0xfffffff };
static int _08[3] = { 0xf000f0f7, 0xf000f0eb, 0xfffffff };
static int _09[2] = { 0xf000f0f8, 0xfffffff };
static int _10[3] = { 0xf000f0f9, 0xf000f0ea, 0xfffffff };
static int _11[3] = { 0xf000f0fa, 0xf000f072, 0xfffffff };
static int _12[3] = { 0xf000f0fb, 0xf000f0bd, 0xfffffff };
static int _13[4] = { 0xf000f0fc, 0xf000f06c, 0xf000f070, 0xfffffff };
static int _14[2] = { 0xf000f0fd, 0xfffffff };
static int _15[3] = { 0xf000f0fe, 0xf000f0bd, 0xfffffff };
static int _16[3] = { 0xf000f0ff, 0xf000f072, 0xfffffff };
static int _17[6] = { 0xf000f100, 0xf000f0ec, 0xf000f0ed, 0xf000f0e7, 0xf000f0e9, 0xfffffff };
static int _18[2] = { 0xf000f101, 0xfffffff };
static int _19[3] = { 0xf000f102, 0xf000f072, 0xfffffff };
static int _20[4] = { 0xf000f103, 0xf000f0e7, 0xf000f0e8, 0xfffffff };
static int _21[2] = { 0xf000f104, 0xfffffff };
static int _22[1] = { 0xfffffff };
static int _23[5] = { 0xf000f105, 0xf000f0bd, 0xf000f0ec, 0xf000f0ee, 0xfffffff };
static int _24[4] = { 0xf000f106, 0xf000f0bd, 0xf000f0c1, 0xfffffff };
static int _25[2] = { 0xf000f107, 0xfffffff };
int *scene_files_cm[27] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, 0,
};
