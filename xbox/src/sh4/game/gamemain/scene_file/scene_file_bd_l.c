/* sh4/game/gamemain/scene_file/scene_file_bd_l.c: the files of the building world, second half of the game.
   stage_file: those of the whole stage; _01 and on: those of each scene; FILE_LIST_END ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"
#include "sys_storage_files.h"

static int stage_file[13] = {
    FILE_BDGB, FILE_MAP_BD, FILE_BD_PATH, FILE_EVENT_BD_L, FILE_HENRY01, FILE_WP_MODEL, FILE_ITEM_MODEL, FILE_EIL, FILE_EIL_ARMS, FILE_EIL_ANM,
    FILE_ENEMY_MUSH, FILE_ENEMY_TEX, FILE_LIST_END,
};
static int _01[3] = { FILE_BD01, FILE_ENEMY_HYENA, FILE_LIST_END };
static int _02[5] = { FILE_BD02, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_SCR, FILE_ENEMY_HYENA, FILE_LIST_END };
static int _03[5] = { FILE_BD03, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_SCR, FILE_ENEMY_SCRATCH_EVENT_BD03, FILE_LIST_END };
static int _04[7] = { FILE_BD04, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_OJI, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_CYO, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _05[2] = { FILE_BD05, FILE_LIST_END };
static int _06[4] = { FILE_BD06, FILE_ENEMY_JINMEN, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _07[4] = { FILE_BD07, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLU, FILE_LIST_END };
static int _08[4] = { FILE_BD08, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_SCR, FILE_LIST_END };
static int _09[2] = { FILE_BD09, FILE_LIST_END };
static int _10[6] = { FILE_BD10, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLN, FILE_ENEMY_MODEL_MLU, FILE_ENEMY_HIL, FILE_LIST_END };
static int _11[4] = { FILE_BD11, FILE_ENEMY_MUSH2, FILE_ENEMY_HIL, FILE_LIST_END };
static int _12[2] = { FILE_BD12, FILE_LIST_END };
static int _13[4] = { FILE_BD13, FILE_ITEM_MODEL2, FILE_ENEMY_JINMEN, FILE_LIST_END };
static int _14[3] = { FILE_BD14, FILE_ENEMY_JINMEN, FILE_LIST_END };
static int _15[2] = { FILE_BD15, FILE_LIST_END };
static int _16[8] = {
    FILE_BD16, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_SCR, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_FLA, FILE_FLAME_TEX, FILE_ENEMY_BUZZ, FILE_LIST_END
};
static int _17[3] = { FILE_BD17, FILE_ENEMY_WHEEL, FILE_LIST_END };
static int _18[3] = { FILE_BD18, FILE_ENEMY_HYENA, FILE_LIST_END };
static int _19[3] = { FILE_BD19, FILE_ENEMY_HIL, FILE_LIST_END };
static int _20[2] = { FILE_BD20, FILE_LIST_END };
static int _21[9] = {
    FILE_BD21, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLN, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_FLA,
    FILE_FLAME_TEX, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_CYO, FILE_LIST_END
};
static int _22[4] = { FILE_BD22, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_SCR, FILE_LIST_END };
static int _23[7] = {
    FILE_BD23, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLN, FILE_ENEMY_MODEL_MLU, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_CYO, FILE_LIST_END
};
static int _24[3] = { FILE_BD24, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _25[4] = { FILE_BD25, FILE_ENEMY_JINMEN, FILE_ENEMY_HYENA, FILE_LIST_END };
static int _26[2] = { FILE_BD26, FILE_LIST_END };
static int _27[3] = { FILE_BD27, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _28[7] = {
    FILE_BD28, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLN, FILE_ENEMY_MODEL_MLU, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_CYO, FILE_LIST_END
};
int *scene_files_bd_l[30] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, _26, _27, _28, 0,
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
