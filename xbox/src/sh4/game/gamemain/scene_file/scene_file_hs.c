/* sh4/game/gamemain/scene_file/scene_file_hs.c: the files of the hospital world.
   stage_file: those of the whole stage; _01 and on: those of each scene; FILE_LIST_END ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"
#include "sys_storage_files.h"

static int stage_file[13] = {
    FILE_HSGB, FILE_HS_PATH, FILE_MAP_HS, FILE_EVENT_HS, FILE_HENRY01, FILE_ITEM_MODEL, FILE_WP_MODEL, FILE_EIL, FILE_EIL_ARMS, FILE_EIL_ANM,
    FILE_ENEMY_MUSH, FILE_ENEMY_TEX, FILE_LIST_END,
};
static int _01[4] = { FILE_HS01, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_DET, FILE_LIST_END };
static int _02[2] = { FILE_HS02, FILE_LIST_END };
static int _03[4] = { FILE_HS03, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_DET, FILE_LIST_END };
static int _04[5] = { FILE_HS04, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_DET, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _05[3] = { FILE_HS05, FILE_EVENT_RL03_CMN, FILE_LIST_END };
static int _06[2] = { FILE_HS06, FILE_LIST_END };
static int _07[2] = { FILE_HS07, FILE_LIST_END };
static int _08[2] = { FILE_HS08, FILE_LIST_END };
static int _09[2] = { FILE_HS09, FILE_LIST_END };
static int _10[3] = { FILE_HS10, FILE_EIL, FILE_LIST_END };
static int _11[2] = { FILE_HS11, FILE_LIST_END };
static int _12[2] = { FILE_HS12, FILE_LIST_END };
static int _13[2] = { FILE_HS13, FILE_LIST_END };
static int _14[2] = { FILE_HS14, FILE_LIST_END };
static int _15[2] = { FILE_HS15, FILE_LIST_END };
static int _16[2] = { FILE_HS16, FILE_LIST_END };
static int _17[2] = { FILE_HS17, FILE_LIST_END };
static int _18[3] = { FILE_HS18, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _19[2] = { FILE_HS19, FILE_LIST_END };
static int _20[2] = { FILE_HS20, FILE_LIST_END };
static int _21[2] = { FILE_HS21, FILE_LIST_END };
static int _22[2] = { FILE_HS22, FILE_LIST_END };
static int _23[4] = { FILE_HS23, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_DET, FILE_LIST_END };
static int _24[2] = { FILE_HS24, FILE_LIST_END };
static int _25[2] = { FILE_HS25, FILE_LIST_END };
static int _26[2] = { FILE_HS26, FILE_LIST_END };
static int _27[2] = { FILE_HS27, FILE_LIST_END };
static int _28[2] = { FILE_HS28, FILE_LIST_END };
static int _29[2] = { FILE_HS29, FILE_LIST_END };
static int _30[4] = { FILE_HS30, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_DET, FILE_LIST_END };
static int _31[3] = { FILE_HS31, FILE_ENEMY_WHEEL, FILE_LIST_END };
static int _32[5] = { FILE_HS32, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_DET, FILE_ENEMY_WHEEL, FILE_LIST_END };
static int _33[4] = { FILE_HS33, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_DET, FILE_LIST_END };
static int _34[4] = { FILE_HS34, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_DET, FILE_LIST_END };
int *scene_files_hs[36] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, _26, _27, _28, _29, _30, _31,
    _32, _33, _34, 0,
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
