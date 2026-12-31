/* sh4/game/gamemain/scene_file/scene_file_rl_l.c: the files of Henry's flat, second half of the game.
   stage_file: those of the whole stage; _01 and on: those of each scene; FILE_LIST_END ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"
#include "sys_storage_files.h"

static int stage_file[8] = {
    FILE_RLGB, FILE_RL_CANDLE, FILE_CRACK_3LDK, FILE_ENEMY_WALL_GHOST, FILE_ITEM_MODEL, FILE_WP_MODEL, FILE_ENEMY_TEX, FILE_LIST_END
};
static int _01[8] = {
    FILE_ITEM_L, FILE_SNAP_ITEMBOX, FILE_SNAP_SAVE, FILE_SAVE_ICON, FILE_EVENT_RL00_CMN, FILE_EVENT_RL00_L, FILE_PHE_RL01, FILE_LIST_END
};
static int _02[4] = { FILE_EVENT_RL01_CMN, FILE_SNAP_DIAL, FILE_PHE_RL02, FILE_LIST_END };
static int _03[2] = { FILE_SNAP_SHIRT, FILE_LIST_END };     /* XBOX: one file (0x2e4100); the PC program has an empty list here */
static int _04[3] = { FILE_EVENT_RL03_CMN, FILE_EVENT_RL03_L, FILE_LIST_END };
static int _05[2] = { FILE_EVENT_RL04_L, FILE_LIST_END };
static int _06[1] = { FILE_LIST_END };
static int _07[1] = { FILE_LIST_END };
int *scene_files_rl_l[9] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, 0,
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
