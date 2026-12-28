/* sh4/game/gamemain/scene_file/scene_file_hs.c: the files of the hospital world.
   stage_file: those of the whole stage; _01 and on: those of each scene; 0xfffffff ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"

static int stage_file[13] = {
    0xf000f146, 0xf000f145, 0xf000f143, 0xf000f144, 0xf000f20a, 0xf000f003, 0xf000f057, 0xf000f058, 0xf000f05a, 0xf000f05b, 0xf000f066, 0xf000f020,
    0xfffffff,
};
static int _01[4] = { 0xf000f147, 0xf000f0e7, 0xf000f0e8, 0xfffffff };
static int _02[2] = { 0xf000f148, 0xfffffff };
static int _03[4] = { 0xf000f149, 0xf000f0e7, 0xf000f0e8, 0xfffffff };
static int _04[5] = { 0xf000f14a, 0xf000f0e7, 0xf000f0e8, 0xf000f0b9, 0xfffffff };
static int _05[3] = { 0xf000f14b, 0xf000f01c, 0xfffffff };
static int _06[2] = { 0xf000f14c, 0xfffffff };
static int _07[2] = { 0xf000f14d, 0xfffffff };
static int _08[2] = { 0xf000f14e, 0xfffffff };
static int _09[2] = { 0xf000f14f, 0xfffffff };
static int _10[3] = { 0xf000f150, 0xf000f058, 0xfffffff };
static int _11[2] = { 0xf000f151, 0xfffffff };
static int _12[2] = { 0xf000f152, 0xfffffff };
static int _13[2] = { 0xf000f153, 0xfffffff };
static int _14[2] = { 0xf000f154, 0xfffffff };
static int _15[2] = { 0xf000f155, 0xfffffff };
static int _16[2] = { 0xf000f156, 0xfffffff };
static int _17[2] = { 0xf000f157, 0xfffffff };
static int _18[3] = { 0xf000f158, 0xf000f0b9, 0xfffffff };
static int _19[2] = { 0xf000f159, 0xfffffff };
static int _20[2] = { 0xf000f15a, 0xfffffff };
static int _21[2] = { 0xf000f15b, 0xfffffff };
static int _22[2] = { 0xf000f15c, 0xfffffff };
static int _23[4] = { 0xf000f15d, 0xf000f0e7, 0xf000f0e8, 0xfffffff };
static int _24[2] = { 0xf000f15e, 0xfffffff };
static int _25[2] = { 0xf000f15f, 0xfffffff };
static int _26[2] = { 0xf000f160, 0xfffffff };
static int _27[2] = { 0xf000f161, 0xfffffff };
static int _28[2] = { 0xf000f162, 0xfffffff };
static int _29[2] = { 0xf000f163, 0xfffffff };
static int _30[4] = { 0xf000f164, 0xf000f0e7, 0xf000f0e8, 0xfffffff };
static int _31[3] = { 0xf000f165, 0xf000f20b, 0xfffffff };
static int _32[5] = { 0xf000f166, 0xf000f0e7, 0xf000f0e8, 0xf000f20b, 0xfffffff };
static int _33[4] = { 0xf000f167, 0xf000f0e7, 0xf000f0e8, 0xfffffff };
static int _34[4] = { 0xf000f168, 0xf000f0e7, 0xf000f0e8, 0xfffffff };
int *scene_files_hs[36] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, _26, _27, _28, _29, _30, _31,
    _32, _33, _34, 0,
};
