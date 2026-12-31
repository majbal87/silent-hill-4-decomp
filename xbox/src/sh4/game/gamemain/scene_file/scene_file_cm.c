/* sh4/game/gamemain/scene_file/scene_file_cm.c: the files of the apartment world of the past.
   stage_file: those of the whole stage; _01 and on: those of each scene; FILE_LIST_END ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"
#include "sys_storage_files.h"

static int stage_file[13] = {
    FILE_CMGB, FILE_CM_PATH, FILE_MAP_CM, FILE_EVENT_CM, FILE_HENRY01, FILE_WP_MODEL, FILE_ITEM_MODEL, FILE_EIL, FILE_EIL_ARMS, FILE_EIL_ANM,
    FILE_ENEMY_MUSH, FILE_ENEMY_TEX, FILE_LIST_END,
};
static int _01[4] = { FILE_CM01, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_DET, FILE_LIST_END };
static int _02[3] = { FILE_CM02, FILE_ENEMY_TWINS, FILE_LIST_END };
static int _03[2] = { FILE_CM03, FILE_LIST_END };
static int _04[3] = { FILE_CM04, FILE_ENEMY_TWINS, FILE_LIST_END };
static int _05[7] = { FILE_CM05, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_FLA, FILE_FLAME_TEX, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLT, FILE_LIST_END };
static int _06[3] = { FILE_CM06, FILE_ENEMY_KABE_DEK, FILE_LIST_END };
static int _07[2] = { FILE_CM07, FILE_LIST_END };
static int _08[3] = { FILE_CM08, FILE_ENEMY_FAT, FILE_LIST_END };
static int _09[2] = { FILE_CM09, FILE_LIST_END };
static int _10[3] = { FILE_CM10, FILE_ENEMY_KABE_DEK, FILE_LIST_END };
static int _11[3] = { FILE_CM11, FILE_ENEMY_KILLER, FILE_LIST_END };
static int _12[3] = { FILE_CM12, FILE_ENEMY_TWINS, FILE_LIST_END };
static int _13[4] = { FILE_CM13, FILE_ENEMY_PICKGIRL, FILE_ENEMY_MODEL_CYO, FILE_LIST_END };
static int _14[2] = { FILE_CM14, FILE_LIST_END };
static int _15[3] = { FILE_CM15, FILE_ENEMY_TWINS, FILE_LIST_END };
static int _16[3] = { FILE_CM16, FILE_ENEMY_KILLER, FILE_LIST_END };
static int _17[6] = { FILE_CM17, FILE_ENEMY_KABE, FILE_ENEMY_MODEL_KBO_CM, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_SCR, FILE_LIST_END };
static int _18[2] = { FILE_CM18, FILE_LIST_END };
static int _19[3] = { FILE_CM19, FILE_ENEMY_KILLER, FILE_LIST_END };
static int _20[4] = { FILE_CM20, FILE_ENEMY_SCRATCH, FILE_ENEMY_MODEL_DET, FILE_LIST_END };
static int _21[2] = { FILE_CM21, FILE_LIST_END };
static int _22[1] = { FILE_LIST_END };
static int _23[5] = { FILE_CM23, FILE_ENEMY_TWINS, FILE_ENEMY_KABE, FILE_ENEMY_MODEL_KBO_CM2, FILE_LIST_END };
static int _24[4] = { FILE_CM24, FILE_ENEMY_TWINS, FILE_CHIK, FILE_LIST_END };
static int _25[2] = { FILE_CM25, FILE_LIST_END };
int *scene_files_cm[27] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, 0,
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
