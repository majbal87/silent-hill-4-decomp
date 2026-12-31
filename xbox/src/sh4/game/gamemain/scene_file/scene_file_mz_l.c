/* sh4/game/gamemain/scene_file/scene_file_mz_l.c: the files of the water prison, second half of the game.
   stage_file: those of the whole stage; _01 and on: those of each scene; FILE_LIST_END ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"
#include "sys_storage_files.h"

static int stage_file[15] = {
    FILE_MZGB, FILE_MZ_PATH, FILE_MAP_MZ, FILE_EVENT_MZ, FILE_HENRY01, FILE_WP_MODEL, FILE_ITEM_MODEL, FILE_EIL, FILE_EIL_ARMS, FILE_EIL_ANM,
    FILE_ENEMY_FAT, FILE_ENEMY_MUSH, FILE_ENEMY_MUSH2, FILE_ENEMY_TEX, FILE_LIST_END,
};
static int _01[6] = { FILE_MZ01, FILE_ENEMY_HIL, FILE_ENEMY_BUZZ, FILE_ENEMY_TWINS, FILE_AND, FILE_LIST_END };
static int _02[3] = { FILE_MZ02, FILE_MZ_KAGE, FILE_LIST_END };
static int _03[3] = { FILE_MZ03, FILE_ENEMY_CELL, FILE_LIST_END };
static int _04[3] = { FILE_MZ04, FILE_MZ_KAGE, FILE_LIST_END };
static int _05[4] = { FILE_MZ05, FILE_ENEMY_CELL, FILE_MZ_KAGE, FILE_LIST_END };
static int _06[3] = { FILE_MZ06, FILE_MZ_KAGE, FILE_LIST_END };
static int _07[3] = { FILE_MZ07, FILE_MZ_KAGE, FILE_LIST_END };
static int _08[3] = { FILE_MZ08, FILE_MZ_KAGE, FILE_LIST_END };
static int _09[4] = { FILE_MZ09, FILE_ENEMY_CELL, FILE_MZ_KAGE, FILE_LIST_END };
static int _10[4] = { FILE_MZ10, FILE_ENEMY_CELL, FILE_MZ_KAGE, FILE_LIST_END };
static int _11[4] = { FILE_MZ11, FILE_ENEMY_HIL, FILE_ENEMY_TWINS, FILE_LIST_END };
static int _12[4] = { FILE_MZ12, FILE_MZ_KAGE, FILE_ENEMY_TWINS, FILE_LIST_END };
static int _13[4] = { FILE_MZ13, FILE_ENEMY_TWINS, FILE_ENEMY_CELL, FILE_LIST_END };
static int _14[4] = { FILE_MZ14, FILE_MZ_KAGE, FILE_EVENT_RL03_CMN, FILE_LIST_END };
static int _15[3] = { FILE_MZ15, FILE_MZ_KAGE, FILE_LIST_END };
static int _16[4] = { FILE_MZ16, FILE_ENEMY_CELL, FILE_MZ_KAGE, FILE_LIST_END };
static int _17[4] = { FILE_MZ17, FILE_ENEMY_TWINS, FILE_MZ_KAGE, FILE_LIST_END };
static int _18[4] = { FILE_MZ18, FILE_ENEMY_CELL, FILE_MZ_KAGE, FILE_LIST_END };
static int _19[3] = { FILE_MZ19, FILE_MZ_KAGE, FILE_LIST_END };
static int _20[4] = { FILE_MZ20, FILE_ENEMY_CELL, FILE_MZ_KAGE, FILE_LIST_END };
static int _21[3] = { FILE_MZ21, FILE_ENEMY_TWINS, FILE_LIST_END };
static int _22[3] = { FILE_MZ22, FILE_MZ_KAGE, FILE_LIST_END };
static int _23[5] = { FILE_MZ23, FILE_ENEMY_CELL, FILE_ENEMY_KABE, FILE_ENEMY_MODEL_KBO_MZ, FILE_LIST_END };
static int _24[3] = { FILE_MZ24, FILE_MZ_KAGE, FILE_LIST_END };
static int _25[4] = { FILE_MZ25, FILE_ENEMY_CELL, FILE_MZ_KAGE, FILE_LIST_END };
static int _26[5] = { FILE_MZ26, FILE_ENEMY_KABE, FILE_ENEMY_MODEL_KBO_MZ, FILE_MZ_KAGE, FILE_LIST_END };
static int _27[4] = { FILE_MZ27, FILE_ENEMY_CELL, FILE_MZ_KAGE, FILE_LIST_END };
static int _28[3] = { FILE_MZ28, FILE_MZ_KAGE, FILE_LIST_END };
static int _29[3] = { FILE_MZ29, FILE_MZ_KAGE, FILE_LIST_END };
static int _30[4] = { FILE_MZ30, FILE_ENEMY_CELL, FILE_MZ_KAGE, FILE_LIST_END };
static int _31[4] = { FILE_MZ31, FILE_ENEMY_KILLER, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _32[5] = { FILE_MZ32, FILE_ENEMY_MM, FILE_ENEMY_MM_MZ32, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _33[4] = { FILE_MZ33, FILE_ENEMY_KILLER, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _34[3] = { FILE_MZ34, FILE_ENEMY_HIL, FILE_LIST_END };
static int _35[2] = { FILE_MZ35, FILE_LIST_END };
static int _36[2] = { FILE_MZ36, FILE_LIST_END };
static int _37[2] = { FILE_MZ37, FILE_LIST_END };
static int _38[2] = { FILE_MZ38, FILE_LIST_END };
static int _39[3] = { FILE_MZ39, FILE_MZ39_WATER_FLOOR, FILE_LIST_END };
static int _40[2] = { FILE_MZ40, FILE_LIST_END };
static int _41[2] = { FILE_MZ41, FILE_LIST_END };
static int _42[3] = { FILE_MZ42, FILE_ENEMY_TWINS, FILE_LIST_END };
static int _43[2] = { FILE_MZ43, FILE_LIST_END };
int *scene_files_mz_l[45] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, _26, _27, _28, _29, _30, _31,
    _32, _33, _34, _35, _36, _37, _38, _39, _40, _41, _42, _43, 0,
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
