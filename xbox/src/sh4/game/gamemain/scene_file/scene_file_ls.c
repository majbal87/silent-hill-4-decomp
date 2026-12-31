/* sh4/game/gamemain/scene_file/scene_file_ls.c: the files of the last stage.
   stage_file: those of the whole stage; _01 and on: those of each scene; FILE_LIST_END ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"
#include "sys_storage_files.h"

static int stage_file[9] = {
    FILE_LSGB, FILE_HENRY01, FILE_WP_MODEL, FILE_LAST_BOSS_BG_EFF, FILE_LS_PATH, FILE_EIL, FILE_EIL_ARMS, FILE_EIL_ANM, FILE_LIST_END
};
static int _01[2] = { FILE_LS01, FILE_LIST_END };
static int _02[3] = { FILE_LS02, FILE_ENEMY_KILLER_LAST, FILE_LIST_END };
int *scene_files_ls[4] = {
    stage_file, _01, _02, 0,
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
