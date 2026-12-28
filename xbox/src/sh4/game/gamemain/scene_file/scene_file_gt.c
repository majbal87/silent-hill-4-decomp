/* sh4/game/gamemain/scene_file/scene_file_gt.c: the files of the tunnels.
   stage_file: those of the whole stage; _01 and on: those of each scene; 0xfffffff ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"

static int stage_file[2] = { 0xf000f09b, 0xfffffff };
static int _01[1] = { 0xfffffff };
static int _02[1] = { 0xfffffff };
static int _03[1] = { 0xfffffff };
static int _04[1] = { 0xfffffff };
static int _05[1] = { 0xfffffff };
static int _06[1] = { 0xfffffff };
static int _07[1] = { 0xfffffff };
static int _08[1] = { 0xfffffff };
static int _09[1] = { 0xfffffff };
static int _10[1] = { 0xfffffff };
static int _11[1] = { 0xfffffff };
int *scene_files_gt[13] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, _08, _09, _10, _11, 0,
};
