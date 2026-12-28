/* sh4/game/gamemain/scene_file/scene_file_st.c: the files of the spiral stairs.
   stage_file: those of the whole stage; _01 and on: those of each scene; 0xfffffff ends a list. Only tables; game_fileread.c reads them. */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "sh4.h"
#include "gamemain.h"

static int stage_file[10] = {
    0xf000f1d2, 0xf000f20a, 0xf000f057, 0xf000f058, 0xf000f05a, 0xf000f05b, 0xf000f1da, 0xf000f1db, 0xf000f1d1, 0xfffffff,
};
static int _01[2] = { 0xf000f1d3, 0xfffffff };
static int _02[2] = { 0xf000f1d4, 0xfffffff };
static int _03[2] = { 0xf000f1d5, 0xfffffff };
static int _04[2] = { 0xf000f1d6, 0xfffffff };
static int _05[2] = { 0xf000f1d7, 0xfffffff };
static int _06[2] = { 0xf000f1d8, 0xfffffff };
static int _07[3] = { 0xf000f1d9, 0xf000f1dc, 0xfffffff };
int *scene_files_st[9] = {
    stage_file, _01, _02, _03, _04, _05, _06, _07, 0,
};
