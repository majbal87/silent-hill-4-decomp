/* sh4/game/gamemain/scene_file/scene_file_fr.c: the files of the forest world.
   stage_file: those of the whole stage; _01 and on: those of each scene; FILE_LIST_END ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"
#include "sys_storage_files.h"

static int stage_file[11] = {
    FILE_FRGB, FILE_MAP_FR, FILE_FR_PATH, FILE_HENRY01, FILE_ENEMY_MUSH, FILE_ENEMY_TEX, FILE_ITEM_MODEL, FILE_WP_MODEL, FILE_EVENT_FR, FILE_JSP_FIRE,
    FILE_LIST_END,
};
static int _01[4] = { FILE_FR01, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_OJI, FILE_LIST_END };
static int _02[2] = { FILE_FR02, FILE_LIST_END };
static int _03[3] = { FILE_FR03, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _04[3] = { FILE_FR04, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _05[2] = { FILE_FR05, FILE_LIST_END };
static int _06[3] = { FILE_FR06, FILE_GEIK, FILE_LIST_END };
static int _07[3] = { FILE_FR07, FILE_ENEMY_HYENA, FILE_LIST_END };
static int _08[4] = { FILE_FR08, FILE_ENEMY_HYENA, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _09[5] = { FILE_FR09, FILE_GEIK, FILE_DI14, FILE_DI351, FILE_LIST_END };
static int _10[5] = { FILE_FR10, FILE_FR50, FILE_ENEMY_HYENA, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _11[3] = { FILE_FR11, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _12[4] = { FILE_FR12, FILE_ENEMY_HYENA, FILE_ENEMY_BUZZ, FILE_LIST_END };
static int _13[2] = { FILE_FR13, FILE_LIST_END };
static int _14[3] = { FILE_FR14, FILE_FR51, FILE_LIST_END };
static int _15[4] = { FILE_FR15, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_OJI, FILE_LIST_END };
static int _16[2] = { FILE_FR16, FILE_LIST_END };
static int _17[2] = { FILE_FR17, FILE_LIST_END };
static int _18[4] = { FILE_FR18, FILE_ENEMY_FLAMES, FILE_ENEMY_MODEL_OJI, FILE_LIST_END };
static int _19[4] = { FILE_FR19, FILE_CHIK, FILE_FRCHI, FILE_LIST_END };
static int _20[3] = { FILE_FR20, FILE_GEIK, FILE_LIST_END };
static int _21[2] = { FILE_FR21, FILE_LIST_END };
static int _22[2] = { FILE_FR22, FILE_LIST_END };
static int _23[2] = { FILE_FR23, FILE_LIST_END };
int *scene_files_fr[25] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, _12, _13, _14, _15,
    _16, _17, _18, _19, _20, _21, _22, _23, 0,
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
