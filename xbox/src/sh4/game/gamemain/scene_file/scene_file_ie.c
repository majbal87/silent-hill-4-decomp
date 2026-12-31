/* sh4/game/gamemain/scene_file/scene_file_ie.c: the files of the apartment world.
   stage_file: those of the whole stage; _01 and on: those of each scene; FILE_LIST_END ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"
#include "sys_storage_files.h"

static int stage_file[10] = {
    FILE_IEGB, FILE_HENRY01, FILE_ENEMY_MUSH, FILE_ENEMY_TEX, FILE_ITEM_MODEL, FILE_WP_MODEL, FILE_MAP_IE, FILE_EVENT_IE, FILE_IE_PATH, FILE_LIST_END,
};
static int _01[5] = { FILE_IE01, FILE_KL1LK, FILE_DI20, FILE_ENEMY_HYENA, FILE_LIST_END };
static int _02[3] = { FILE_IE02, FILE_ENEMY_HYENA, FILE_LIST_END };
static int _03[4] = { FILE_IE03, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_OJI, FILE_LIST_END };
static int _04[2] = { FILE_IE04, FILE_LIST_END };
static int _05[4] = { FILE_IE05, FILE_ENEMY_HIL, FILE_EIL_ARMS, FILE_LIST_END };
static int _06[4] = { FILE_IE06, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_OJI, FILE_LIST_END };
static int _07[4] = { FILE_IE07, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_OJI, FILE_LIST_END };
static int _08[4] = { FILE_IE08, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_OJI, FILE_LIST_END };
static int _09[4] = { FILE_IE09, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_OJI, FILE_LIST_END };
static int _10[3] = { FILE_IE10, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _11[6] = { FILE_IE11, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLT, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_BAB, FILE_LIST_END };
static int _12[3] = { FILE_IE12, FILE_ENEMY_HYENA, FILE_LIST_END };
static int _13[4] = { FILE_IE13, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLT, FILE_LIST_END };
static int _14[2] = { FILE_IE14, FILE_LIST_END };
static int _15[5] = { FILE_IE15, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_BAB, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _16[3] = { FILE_IE16, FILE_ENEMY_HYENA, FILE_LIST_END };
static int _17[3] = { FILE_IE17, FILE_EV_KILLER, FILE_LIST_END };
static int _18[4] = { FILE_IE18, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLT, FILE_LIST_END };
static int _19[2] = { FILE_IE19, FILE_LIST_END };
static int _20[2] = { FILE_IE20, FILE_LIST_END };
static int _21[2] = { FILE_IE21, FILE_LIST_END };
static int _22[4] = { FILE_IE22, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_BAB, FILE_LIST_END };
static int _23[2] = { FILE_IE23, FILE_LIST_END };
static int _24[4] = { FILE_IE24, FILE_ENEMY_HYENA, FILE_CHIK, FILE_LIST_END };
int *scene_files_ie[26] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, _24, 0,
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
