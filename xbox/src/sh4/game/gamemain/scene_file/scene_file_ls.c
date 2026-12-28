/* sh4/game/gamemain/scene_file/scene_file_ls.c: the files of the last stage.
   stage_file: those of the whole stage; _01 and on: those of each scene; 0xfffffff ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"

static int stage_file[9] = { 0xf000f18d, 0xf000f20a, 0xf000f057, 0xf000f195, 0xf000f194, 0xf000f058, 0xf000f05a, 0xf000f05b, 0xfffffff };
static int _01[2] = { 0xf000f18e, 0xfffffff };
static int _02[3] = { 0xf000f18f, 0xf000f193, 0xfffffff };
int *scene_files_ls[4] = {
    stage_file, _01, _02, 0,
};
