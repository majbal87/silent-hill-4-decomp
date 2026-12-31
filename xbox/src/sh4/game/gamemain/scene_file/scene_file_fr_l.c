/* sh4/game/gamemain/scene_file/scene_file_fr_l.c: the files of the forest world, second half of the game.
   stage_file: those of the whole stage; _01 and on: those of each scene; FILE_LIST_END ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"
#include "sys_storage_files.h"

static int stage_file[15] = {
    FILE_FRGB, FILE_FR_PATH, FILE_MAP_FR, FILE_EVENT_FR_L, FILE_HENRY01, FILE_ITEM_MODEL, FILE_WP_MODEL, FILE_EIL, FILE_EIL_ARMS, FILE_EIL_ANM,
    FILE_ENEMY_MUSH, FILE_ENEMY_TEX, FILE_FLAME_TEX, FILE_JSP_FIRE, FILE_LIST_END,
};
static int _01[3] = { FILE_FR01, FILE_ENEMY_JINMEN, FILE_LIST_END };
static int _02[3] = { FILE_FR02, FILE_ENEMY_JINMEN, FILE_LIST_END };
static int _03[8] = {
    FILE_FR03, FILE_ENEMY_MM, FILE_ENEMY_MM_FR03, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_OJI, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLT, FILE_LIST_END
};
static int _04[7] = {
    FILE_FR04, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_FLA, FILE_ENEMY_MODEL_OJI, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLT, FILE_LIST_END
};
static int _05[5] = { FILE_FR05, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_FLA, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _06[4] = { FILE_FR06, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_FLA, FILE_LIST_END };
static int _07[4] = { FILE_FR07, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_FLA, FILE_LIST_END };
static int _08[5] = { FILE_FR08, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_FLA, FILE_ENEMY_TWINS, FILE_LIST_END };
static int _09[4] = { FILE_FR09, FILE_DI14, FILE_DI500K, FILE_LIST_END };
static int _10[3] = { FILE_FR10, FILE_ENEMY_TWINS, FILE_LIST_END };
static int _11[7] = {
    FILE_FR11, FILE_ENEMY_MULTI, FILE_ENEMY_MODEL_MLU, FILE_ENEMY_MODEL_MLB, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_OJI, FILE_LIST_END
};
static int _12[4] = { FILE_FR12, FILE_ENEMY_TWINS, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _13[4] = { FILE_FR13, FILE_ENEMY_KILLER, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _14[5] = { FILE_FR14, FILE_FR52, FILE_ENEMY_KILLER, FILE_ENEMY_HYENA, FILE_LIST_END };
static int _15[4] = { FILE_FR15, FILE_ENEMY_KILLER, FILE_ENEMY_HYENA, FILE_LIST_END };
static int _16[4] = { FILE_FR16, FILE_CHIK, FILE_FRCHI, FILE_LIST_END };
static int _17[2] = { FILE_FR17, FILE_LIST_END };
static int _18[2] = { FILE_FR18, FILE_LIST_END };
static int _19[6] = { FILE_FR19, FILE_ENEMY_KILLER, FILE_ENEMY_BUZZ, FILE_CHIK, FILE_FRCHI, FILE_LIST_END };
static int _20[2] = { FILE_FR20, FILE_LIST_END };
static int _21[2] = { FILE_FR21, FILE_LIST_END };
static int _22[2] = { FILE_FR22, FILE_LIST_END };
static int _23[4] = { FILE_FR23, FILE_WHPK, FILE_PRIK, FILE_LIST_END };
int *scene_files_fr_l[25] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, 0,
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
