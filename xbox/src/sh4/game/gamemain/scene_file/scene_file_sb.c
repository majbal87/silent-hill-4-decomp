/* sh4/game/gamemain/scene_file/scene_file_sb.c: the files of the subway world.
   stage_file: those of the whole stage; _01 and on: those of each scene; 0xfffffff ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"

static int stage_file[10] = {
    0xf000f074, 0xf000f20a, 0xf000f066, 0xf000f020, 0xf000f073, 0xf000f003, 0xf000f057, 0xf000f062, 0xf000f063, 0xfffffff,
};
static int _01[6] = { 0xf000f075, 0xf000f05f, 0xf000f060, 0xf000f01c, 0xf000f004, 0xfffffff };
static int _02[5] = { 0xf000f076, 0xf000f05f, 0xf000f060, 0xf000f068, 0xfffffff };
static int _03[2] = { 0xf000f077, 0xfffffff };
static int _04[5] = { 0xf000f078, 0xf000f068, 0xf000f05f, 0xf000f060, 0xfffffff };
static int _05[5] = { 0xf000f079, 0xf000f069, 0xf000f064, 0xf000f068, 0xfffffff };
static int _06[2] = { 0xf000f07a, 0xfffffff };
static int _07[7] = { 0xf000f07b, 0xf000f05f, 0xf000f060, 0xf000f0bb, 0xf000f06a, 0xf000f06b, 0xfffffff };
static int _08[9] = { 0xf000f07c, 0xf000f05f, 0xf000f060, 0xf000f0bb, 0xf000f06a, 0xf000f06b, 0xf000f06c, 0xf000f06d, 0xfffffff };
static int _09[9] = { 0xf000f07d, 0xf000f05f, 0xf000f060, 0xf000f0bb, 0xf000f06a, 0xf000f06b, 0xf000f06c, 0xf000f06d, 0xfffffff };
static int _10[5] = { 0xf000f07e, 0xf000f06e, 0xf000f05f, 0xf000f060, 0xfffffff };
static int _11[4] = { 0xf000f07f, 0xf000f06c, 0xf000f06d, 0xfffffff };
static int _12[7] = { 0xf000f080, 0xf000f0bb, 0xf000f06a, 0xf000f06b, 0xf000f06c, 0xf000f06d, 0xfffffff };
static int _13[4] = { 0xf000f081, 0xf000f0ec, 0xf000f06f, 0xfffffff };
static int _14[5] = { 0xf000f082, 0xf000f069, 0xf000f065, 0xf000f068, 0xfffffff };
static int _15[2] = { 0xf000f083, 0xfffffff };
static int _16[6] = { 0xf000f084, 0xf000f05f, 0xf000f060, 0xf000f06c, 0xf000f06d, 0xfffffff };
static int _17[6] = { 0xf000f085, 0xf000f05f, 0xf000f060, 0xf000f06c, 0xf000f06d, 0xfffffff };
static int _18[6] = { 0xf000f086, 0xf000f05f, 0xf000f060, 0xf000f06c, 0xf000f06d, 0xfffffff };
static int _19[2] = { 0xf000f087, 0xfffffff };
static int _20[2] = { 0xf000f088, 0xfffffff };
static int _21[9] = { 0xf000f089, 0xf000f05f, 0xf000f060, 0xf000f0bb, 0xf000f06a, 0xf000f06b, 0xf000f06c, 0xf000f06d, 0xfffffff };
static int _22[4] = { 0xf000f08a, 0xf000f069, 0xf000f065, 0xfffffff };
static int _23[2] = { 0xf000f08b, 0xfffffff };
static int _24[2] = { 0xf000f08c, 0xfffffff };
static int _25[2] = { 0xf000f08d, 0xfffffff };
int *scene_files_sb[27] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, 0,
};
