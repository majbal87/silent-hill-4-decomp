/* sh4/game/gamemain/scene_file/scene_file_rl_l.c: the files of Henry's flat, second half of the game.
   stage_file: those of the whole stage; _01 and on: those of each scene; 0xfffffff ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"

static int stage_file[8] = { 0xf000f021, 0xf000f00b, 0xf000f005, 0xf000f20c, 0xf000f003, 0xf000f057, 0xf000f020, 0xfffffff };
static int _01[8] = { 0xf000f008, 0xf000f007, 0xf000f00a, 0xf000f1ea, 0xf000f017, 0xf000f019, 0xf000f040, 0xfffffff };
static int _02[4] = { 0xf000f01a, 0xf000f006, 0xf000f041, 0xfffffff };
static int _03[2] = { 0xf000f01f, 0xfffffff };          /* XBOX: one file (0x2e4100); the PC program has an empty list here */
static int _04[3] = { 0xf000f01c, 0xf000f01d, 0xfffffff };
static int _05[2] = { 0xf000f01e, 0xfffffff };
static int _06[1] = { 0xfffffff };
static int _07[1] = { 0xfffffff };
int *scene_files_rl_l[9] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, 0,
};
