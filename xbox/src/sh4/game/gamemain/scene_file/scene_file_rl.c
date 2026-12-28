/* sh4/game/gamemain/scene_file/scene_file_rl.c: the files of Henry's flat.
   stage_file: those of the whole stage; _01 and on: those of each scene; 0xfffffff ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"

static int stage_file[8] = { 0xf000f021, 0xf000f00b, 0xf000f005, 0xf000f003, 0xf000f057, 0xf000f020, 0xf000f016, 0xfffffff };
static int _01[8] = { 0xf000f008, 0xf000f007, 0xf000f00a, 0xf000f1ea, 0xf000f017, 0xf000f018, 0xf000f00e, 0xfffffff };
static int _02[4] = { 0xf000f01a, 0xf000f01b, 0xf000f006, 0xfffffff };
static int _03[2] = { 0xf000f004, 0xfffffff };
static int _04[1] = { 0xfffffff };
static int _05[1] = { 0xfffffff };
static int _06[1] = { 0xfffffff };
static int _07[1] = { 0xfffffff };
int *scene_files_rl[9] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, 0,
};
