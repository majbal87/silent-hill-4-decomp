/* sh4/game/gamemain/scene_file/scene_file_st.c: the files of the spiral stairs.
   stage_file: those of the whole stage; _01 and on: those of each scene; FILE_LIST_END ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"
#include "sys_storage_files.h"

static int stage_file[10] = {
    FILE_STGB, FILE_HENRY01, FILE_WP_MODEL, FILE_EIL, FILE_EIL_ARMS, FILE_EIL_ANM, FILE_ST_ALL, FILE_ST_PATH, FILE_EVENT_ST, FILE_LIST_END,
};
static int _01[2] = { FILE_ST01, FILE_LIST_END };
static int _02[2] = { FILE_ST02, FILE_LIST_END };
static int _03[2] = { FILE_ST03, FILE_LIST_END };
static int _04[2] = { FILE_ST04, FILE_LIST_END };
static int _05[2] = { FILE_ST05, FILE_LIST_END };
static int _06[2] = { FILE_ST06, FILE_LIST_END };
static int _07[3] = { FILE_ST07, FILE_ENEMY_KABE_BOSS, FILE_LIST_END };
int *scene_files_st[9] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, 0,
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
