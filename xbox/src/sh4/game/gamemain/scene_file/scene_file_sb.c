/* sh4/game/gamemain/scene_file/scene_file_sb.c: the files of the subway world.
   stage_file: those of the whole stage; _01 and on: those of each scene; FILE_LIST_END ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"
#include "sys_storage_files.h"

static int stage_file[10] = {
    FILE_SBGB, FILE_HENRY01, FILE_ENEMY_MUSH, FILE_ENEMY_TEX, FILE_SB_PATH, FILE_ITEM_MODEL, FILE_WP_MODEL, FILE_MAP_SB, FILE_EVENT_SB, FILE_LIST_END,
};
static int _01[6] = { FILE_SB01, FILE_CYNL, FILE_CYNL_ANM, FILE_EVENT_RL03_CMN, FILE_ITEM_MODEL2, FILE_LIST_END };
static int _02[5] = { FILE_SB02, FILE_CYNL, FILE_CYNL_ANM, FILE_ENEMY_HYENA, FILE_LIST_END };
static int _03[2] = { FILE_SB03, FILE_LIST_END };
static int _04[5] = { FILE_SB04, FILE_ENEMY_HYENA, FILE_CYNL, FILE_CYNL_ANM, FILE_LIST_END };
static int _05[5] = { FILE_SB05, FILE_ENEMY_MM, FILE_ENEMY_MM_SB05, FILE_ENEMY_HYENA, FILE_LIST_END };
static int _06[2] = { FILE_SB06, FILE_LIST_END };
static int _07[7] = { FILE_SB07, FILE_CYNL, FILE_CYNL_ANM, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLT, FILE_ENEMY_MODEL_MLB, FILE_LIST_END };
static int _08[9] = {
    FILE_SB08, FILE_CYNL, FILE_CYNL_ANM, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLT,
    FILE_ENEMY_MODEL_MLB, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_BAB, FILE_LIST_END
};
static int _09[9] = {
    FILE_SB09, FILE_CYNL, FILE_CYNL_ANM, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLT,
    FILE_ENEMY_MODEL_MLB, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_BAB, FILE_LIST_END
};
static int _10[5] = { FILE_SB10, FILE_ENEMY_HIL, FILE_CYNL, FILE_CYNL_ANM, FILE_LIST_END };
static int _11[4] = { FILE_SB11, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_BAB, FILE_LIST_END };
static int _12[7] = {
    FILE_SB12, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLT, FILE_ENEMY_MODEL_MLB, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_BAB, FILE_LIST_END
};
static int _13[4] = { FILE_SB13, FILE_ENEMY_KABE, FILE_ENEMY_MODEL_KBO_LR, FILE_LIST_END };
static int _14[5] = { FILE_SB14, FILE_ENEMY_MM, FILE_ENEMY_MM_SB14, FILE_ENEMY_HYENA, FILE_LIST_END };
static int _15[2] = { FILE_SB15, FILE_LIST_END };
static int _16[6] = { FILE_SB16, FILE_CYNL, FILE_CYNL_ANM, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_BAB, FILE_LIST_END };
static int _17[6] = { FILE_SB17, FILE_CYNL, FILE_CYNL_ANM, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_BAB, FILE_LIST_END };
static int _18[6] = { FILE_SB18, FILE_CYNL, FILE_CYNL_ANM, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_BAB, FILE_LIST_END };
static int _19[2] = { FILE_SB19, FILE_LIST_END };
static int _20[2] = { FILE_SB20, FILE_LIST_END };
static int _21[9] = {
    FILE_SB21, FILE_CYNL, FILE_CYNL_ANM, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLT,
    FILE_ENEMY_MODEL_MLB, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_BAB, FILE_LIST_END
};
static int _22[4] = { FILE_SB22, FILE_ENEMY_MM, FILE_ENEMY_MM_SB14, FILE_LIST_END };
static int _23[2] = { FILE_SB23, FILE_LIST_END };
static int _24[2] = { FILE_SB24, FILE_LIST_END };
static int _25[2] = { FILE_SB25, FILE_LIST_END };
int *scene_files_sb[27] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, 0,
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
