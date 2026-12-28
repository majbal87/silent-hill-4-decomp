/* sh4/game/gamemain/scene_file/scene_file_mz_l.c: the files of the water prison, second half of the game.
   stage_file: those of the whole stage; _01 and on: those of each scene; 0xfffffff ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"

static int stage_file[15] = {
    0xf000f1a2, 0xf000f1a1, 0xf000f19c, 0xf000f19a, 0xf000f20a, 0xf000f057, 0xf000f003, 0xf000f058, 0xf000f05a, 0xf000f05b, 0xf000f0eb, 0xf000f066,
    0xf000f067, 0xf000f020, 0xfffffff,
};
static int _01[6] = { 0xf000f1a3, 0xf000f06e, 0xf000f0b9, 0xf000f0bd, 0xf000f20d, 0xfffffff };
static int _02[3] = { 0xf000f1a4, 0xf000f1ce, 0xfffffff };
static int _03[3] = { 0xf000f1a5, 0xf000f19e, 0xfffffff };
static int _04[3] = { 0xf000f1a6, 0xf000f1ce, 0xfffffff };
static int _05[4] = { 0xf000f1a7, 0xf000f19e, 0xf000f1ce, 0xfffffff };
static int _06[3] = { 0xf000f1a8, 0xf000f1ce, 0xfffffff };
static int _07[3] = { 0xf000f1a9, 0xf000f1ce, 0xfffffff };
static int _08[3] = { 0xf000f1aa, 0xf000f1ce, 0xfffffff };
static int _09[4] = { 0xf000f1ab, 0xf000f19e, 0xf000f1ce, 0xfffffff };
static int _10[4] = { 0xf000f1ac, 0xf000f19e, 0xf000f1ce, 0xfffffff };
static int _11[4] = { 0xf000f1ad, 0xf000f06e, 0xf000f0bd, 0xfffffff };
static int _12[4] = { 0xf000f1ae, 0xf000f1ce, 0xf000f0bd, 0xfffffff };
static int _13[4] = { 0xf000f1af, 0xf000f0bd, 0xf000f19e, 0xfffffff };
static int _14[4] = { 0xf000f1b0, 0xf000f1ce, 0xf000f01c, 0xfffffff };
static int _15[3] = { 0xf000f1b1, 0xf000f1ce, 0xfffffff };
static int _16[4] = { 0xf000f1b2, 0xf000f19e, 0xf000f1ce, 0xfffffff };
static int _17[4] = { 0xf000f1b3, 0xf000f0bd, 0xf000f1ce, 0xfffffff };
static int _18[4] = { 0xf000f1b4, 0xf000f19e, 0xf000f1ce, 0xfffffff };
static int _19[3] = { 0xf000f1b5, 0xf000f1ce, 0xfffffff };
static int _20[4] = { 0xf000f1b6, 0xf000f19e, 0xf000f1ce, 0xfffffff };
static int _21[3] = { 0xf000f1b7, 0xf000f0bd, 0xfffffff };
static int _22[3] = { 0xf000f1b8, 0xf000f1ce, 0xfffffff };
static int _23[5] = { 0xf000f1b9, 0xf000f19e, 0xf000f0ec, 0xf000f19f, 0xfffffff };
static int _24[3] = { 0xf000f1ba, 0xf000f1ce, 0xfffffff };
static int _25[4] = { 0xf000f1bb, 0xf000f19e, 0xf000f1ce, 0xfffffff };
static int _26[5] = { 0xf000f1bc, 0xf000f0ec, 0xf000f19f, 0xf000f1ce, 0xfffffff };
static int _27[4] = { 0xf000f1bd, 0xf000f19e, 0xf000f1ce, 0xfffffff };
static int _28[3] = { 0xf000f1be, 0xf000f1ce, 0xfffffff };
static int _29[3] = { 0xf000f1bf, 0xf000f1ce, 0xfffffff };
static int _30[4] = { 0xf000f1c0, 0xf000f19e, 0xf000f1ce, 0xfffffff };
static int _31[4] = { 0xf000f1c1, 0xf000f072, 0xf000f0b9, 0xfffffff };
static int _32[5] = { 0xf000f1c2, 0xf000f069, 0xf000f19d, 0xf000f0b9, 0xfffffff };
static int _33[4] = { 0xf000f1c3, 0xf000f072, 0xf000f0b9, 0xfffffff };
static int _34[3] = { 0xf000f1c4, 0xf000f06e, 0xfffffff };
static int _35[2] = { 0xf000f1c5, 0xfffffff };
static int _36[2] = { 0xf000f1c6, 0xfffffff };
static int _37[2] = { 0xf000f1c7, 0xfffffff };
static int _38[2] = { 0xf000f1c8, 0xfffffff };
static int _39[3] = { 0xf000f1c9, 0xf000f19b, 0xfffffff };
static int _40[2] = { 0xf000f1ca, 0xfffffff };
static int _41[2] = { 0xf000f1cb, 0xfffffff };
static int _42[3] = { 0xf000f1cc, 0xf000f0bd, 0xfffffff };
static int _43[2] = { 0xf000f1cd, 0xfffffff };
int *scene_files_mz_l[45] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, _26, _27, _28, _29, _30, _31,
    _32, _33, _34, _35, _36, _37, _38, _39, _40, _41, _42, _43, 0,
};
