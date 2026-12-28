/* sh4/game/gamemain/scene_file/scene_file_ie.c: the files of the apartment world.
   stage_file: those of the whole stage; _01 and on: those of each scene; 0xfffffff ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"

static int stage_file[10] = {
    0xf000f16f, 0xf000f20a, 0xf000f066, 0xf000f020, 0xf000f003, 0xf000f057, 0xf000f16c, 0xf000f16d, 0xf000f16e, 0xfffffff,
};
static int _01[5] = { 0xf000f170, 0xf000f188, 0xf000f189, 0xf000f068, 0xfffffff };
static int _02[3] = { 0xf000f171, 0xf000f068, 0xfffffff };
static int _03[4] = { 0xf000f172, 0xf000f0b8, 0xf000f0ba, 0xfffffff };
static int _04[2] = { 0xf000f173, 0xfffffff };
static int _05[4] = { 0xf000f174, 0xf000f06e, 0xf000f05a, 0xfffffff };
static int _06[4] = { 0xf000f175, 0xf000f0b8, 0xf000f0ba, 0xfffffff };
static int _07[4] = { 0xf000f176, 0xf000f0b8, 0xf000f0ba, 0xfffffff };
static int _08[4] = { 0xf000f177, 0xf000f0b8, 0xf000f0ba, 0xfffffff };
static int _09[4] = { 0xf000f178, 0xf000f0b8, 0xf000f0ba, 0xfffffff };
static int _10[3] = { 0xf000f179, 0xf000f0b9, 0xfffffff };
static int _11[6] = { 0xf000f17a, 0xf000f0bb, 0xf000f06a, 0xf000f06c, 0xf000f06d, 0xfffffff };
static int _12[3] = { 0xf000f17b, 0xf000f068, 0xfffffff };
static int _13[4] = { 0xf000f17c, 0xf000f0bb, 0xf000f06a, 0xfffffff };
static int _14[2] = { 0xf000f17d, 0xfffffff };
static int _15[5] = { 0xf000f17e, 0xf000f06c, 0xf000f06d, 0xf000f0b9, 0xfffffff };
static int _16[3] = { 0xf000f17f, 0xf000f068, 0xfffffff };
static int _17[3] = { 0xf000f180, 0xf000f18a, 0xfffffff };
static int _18[4] = { 0xf000f181, 0xf000f0bb, 0xf000f06a, 0xfffffff };
static int _19[2] = { 0xf000f182, 0xfffffff };
static int _20[2] = { 0xf000f183, 0xfffffff };
static int _21[2] = { 0xf000f184, 0xfffffff };
static int _22[4] = { 0xf000f185, 0xf000f06c, 0xf000f06d, 0xfffffff };
static int _23[2] = { 0xf000f186, 0xfffffff };
static int _24[4] = { 0xf000f187, 0xf000f068, 0xf000f0c1, 0xfffffff };
int *scene_files_ie[26] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, _24, 0,
};
