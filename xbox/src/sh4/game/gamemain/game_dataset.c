/* sh4/game/gamemain/game_dataset.c: the data files that belong to each scene besides its map: the ways that enemies, ghosts and Eileen take, the
   lights and the fog. For each of the three: tables of file numbers (see sys_storage.h), one row for each scene from 0, 0: none; then the functions
   that hand the files over. They are called when a scene is set up (GameCommonSceneSet, GameAnotherWorldSceneSet); those for lights and fog also
   later, to put the scene's own back: the lights after most demos, the fog after most looks through a peephole.
   In the names: rl the flat, sb subway, fr forest, mz water prison, bd building, ie apartments, hs hospital, cm apartments of the past, st spiral
   stairs, ls last stage, gt the tunnel, dmy a stage without any. */
#include "gamemain.h"
#include "sg_light.h"
#include "sys_storage.h"

#define TBL(t) { t, sizeof(t) / sizeof(t[0]) }

/* ---------------------------------------------------------------- paths

   Four sets of points, which sf_pathfind.c knows by the developers' colors: red, the way inside a scene; blue, the way from scene to scene; green,
   where ghosts come out; yellow, where they could appear inside a room. No scene has yellow points. */

typedef struct {
    unsigned int detail_path;                   /* 00 red */
    unsigned int stage_path;                    /* 04 blue; always 0 and not used: Get..BluePath choose the file */
    unsigned int ghost_point;                   /* 08 green */
    unsigned int warp_point;                    /* 0c yellow; always 0 */
} PathSet;
typedef struct { const PathSet *tbl; int num; } StagePathTbl;
typedef struct { const unsigned int *tbl; int num; } StageFileTbl;

static const PathSet dmy_path_tbl[1] = { { 0, 0, 0, 0 } };
static const PathSet sb_path_tbl[26] = {               /* subway */
    { 0, 0, 0, 0 },
    { ARC(FILE_SB_PATH, 0), 0, ARC(FILE_SB_PATH, 39), 0 },
    { ARC(FILE_SB_PATH, 1), 0, ARC(FILE_SB_PATH, 40), 0 },
    { ARC(FILE_SB_PATH, 2), 0, ARC(FILE_SB_PATH, 41), 0 },
    { ARC(FILE_SB_PATH, 3), 0, ARC(FILE_SB_PATH, 42), 0 },
    { ARC(FILE_SB_PATH, 4), 0, ARC(FILE_SB_PATH, 43), 0 },
    { 0, 0, 0, 0 },
    { ARC(FILE_SB_PATH, 5), 0, ARC(FILE_SB_PATH, 44), 0 },
    { ARC(FILE_SB_PATH, 6), 0, ARC(FILE_SB_PATH, 45), 0 },
    { ARC(FILE_SB_PATH, 7), 0, ARC(FILE_SB_PATH, 46), 0 },
    { ARC(FILE_SB_PATH, 8), 0, ARC(FILE_SB_PATH, 47), 0 },
    { ARC(FILE_SB_PATH, 9), 0, ARC(FILE_SB_PATH, 48), 0 },
    { ARC(FILE_SB_PATH, 10), 0, ARC(FILE_SB_PATH, 49), 0 },
    { ARC(FILE_SB_PATH, 11), 0, ARC(FILE_SB_PATH, 50), 0 },
    { ARC(FILE_SB_PATH, 12), 0, ARC(FILE_SB_PATH, 51), 0 },
    { ARC(FILE_SB_PATH, 13), 0, ARC(FILE_SB_PATH, 52), 0 },
    { ARC(FILE_SB_PATH, 14), 0, ARC(FILE_SB_PATH, 53), 0 },
    { ARC(FILE_SB_PATH, 15), 0, ARC(FILE_SB_PATH, 54), 0 },
    { ARC(FILE_SB_PATH, 16), 0, ARC(FILE_SB_PATH, 55), 0 },
    { ARC(FILE_SB_PATH, 17), 0, ARC(FILE_SB_PATH, 56), 0 },
    { ARC(FILE_SB_PATH, 18), 0, ARC(FILE_SB_PATH, 57), 0 },
    { ARC(FILE_SB_PATH, 19), 0, ARC(FILE_SB_PATH, 58), 0 },
    { ARC(FILE_SB_PATH, 20), 0, ARC(FILE_SB_PATH, 59), 0 },
    { ARC(FILE_SB_PATH, 21), 0, ARC(FILE_SB_PATH, 60), 0 },
    { 0, 0, 0, 0 },
    { ARC(FILE_SB_PATH, 22), 0, ARC(FILE_SB_PATH, 61), 0 },
};
static const unsigned int sb_blue_path[5] = {
    ARC(FILE_SB_PATH, 23), ARC(FILE_SB_PATH, 24), ARC(FILE_SB_PATH, 25), ARC(FILE_SB_PATH, 26), ARC(FILE_SB_PATH, 27)
};
static const PathSet fr_path_tbl[24] = {               /* forest */
    { 0, 0, 0, 0 },
    { ARC(FILE_FR_PATH, 0), 0, ARC(FILE_FR_PATH, 24), 0 },
    { ARC(FILE_FR_PATH, 1), 0, ARC(FILE_FR_PATH, 25), 0 },
    { ARC(FILE_FR_PATH, 2), 0, ARC(FILE_FR_PATH, 26), 0 },
    { ARC(FILE_FR_PATH, 3), 0, ARC(FILE_FR_PATH, 27), 0 },
    { ARC(FILE_FR_PATH, 4), 0, ARC(FILE_FR_PATH, 28), 0 },
    { ARC(FILE_FR_PATH, 5), 0, ARC(FILE_FR_PATH, 29), 0 },
    { ARC(FILE_FR_PATH, 6), 0, ARC(FILE_FR_PATH, 30), 0 },
    { ARC(FILE_FR_PATH, 7), 0, ARC(FILE_FR_PATH, 31), 0 },
    { ARC(FILE_FR_PATH, 8), 0, ARC(FILE_FR_PATH, 32), 0 },
    { ARC(FILE_FR_PATH, 9), 0, ARC(FILE_FR_PATH, 33), 0 },
    { ARC(FILE_FR_PATH, 10), 0, ARC(FILE_FR_PATH, 34), 0 },
    { ARC(FILE_FR_PATH, 11), 0, ARC(FILE_FR_PATH, 35), 0 },
    { ARC(FILE_FR_PATH, 12), 0, ARC(FILE_FR_PATH, 36), 0 },
    { ARC(FILE_FR_PATH, 13), 0, ARC(FILE_FR_PATH, 37), 0 },
    { ARC(FILE_FR_PATH, 14), 0, ARC(FILE_FR_PATH, 38), 0 },
    { ARC(FILE_FR_PATH, 15), 0, ARC(FILE_FR_PATH, 39), 0 },
    { ARC(FILE_FR_PATH, 16), 0, ARC(FILE_FR_PATH, 40), 0 },
    { ARC(FILE_FR_PATH, 17), 0, ARC(FILE_FR_PATH, 41), 0 },
    { ARC(FILE_FR_PATH, 18), 0, ARC(FILE_FR_PATH, 42), 0 },
    { ARC(FILE_FR_PATH, 19), 0, ARC(FILE_FR_PATH, 43), 0 },
    { 0, 0, 0, 0 },
    { ARC(FILE_FR_PATH, 20), 0, ARC(FILE_FR_PATH, 44), 0 },
    { ARC(FILE_FR_PATH, 21), 0, ARC(FILE_FR_PATH, 45), 0 },
};
static const unsigned int fr_blue_path[2] = { ARC(FILE_FR_PATH, 22), ARC(FILE_FR_PATH, 23) };
static const PathSet mz_path_tbl[44] = {               /* water prison */
    { 0, 0, 0, 0 },
    { ARC(FILE_MZ_PATH, 0), 0, ARC(FILE_MZ_PATH, 47), 0 },
    { ARC(FILE_MZ_PATH, 1), 0, ARC(FILE_MZ_PATH, 48), 0 },
    { ARC(FILE_MZ_PATH, 2), 0, ARC(FILE_MZ_PATH, 49), 0 },
    { ARC(FILE_MZ_PATH, 3), 0, ARC(FILE_MZ_PATH, 50), 0 },
    { ARC(FILE_MZ_PATH, 4), 0, ARC(FILE_MZ_PATH, 51), 0 },
    { ARC(FILE_MZ_PATH, 5), 0, ARC(FILE_MZ_PATH, 52), 0 },
    { ARC(FILE_MZ_PATH, 6), 0, ARC(FILE_MZ_PATH, 53), 0 },
    { ARC(FILE_MZ_PATH, 7), 0, ARC(FILE_MZ_PATH, 54), 0 },
    { ARC(FILE_MZ_PATH, 8), 0, ARC(FILE_MZ_PATH, 55), 0 },
    { ARC(FILE_MZ_PATH, 9), 0, ARC(FILE_MZ_PATH, 56), 0 },
    { ARC(FILE_MZ_PATH, 10), 0, ARC(FILE_MZ_PATH, 57), 0 },
    { ARC(FILE_MZ_PATH, 11), 0, ARC(FILE_MZ_PATH, 58), 0 },
    { ARC(FILE_MZ_PATH, 12), 0, ARC(FILE_MZ_PATH, 59), 0 },
    { ARC(FILE_MZ_PATH, 13), 0, ARC(FILE_MZ_PATH, 60), 0 },
    { ARC(FILE_MZ_PATH, 14), 0, ARC(FILE_MZ_PATH, 61), 0 },
    { ARC(FILE_MZ_PATH, 15), 0, ARC(FILE_MZ_PATH, 62), 0 },
    { ARC(FILE_MZ_PATH, 16), 0, ARC(FILE_MZ_PATH, 63), 0 },
    { ARC(FILE_MZ_PATH, 17), 0, ARC(FILE_MZ_PATH, 64), 0 },
    { ARC(FILE_MZ_PATH, 18), 0, ARC(FILE_MZ_PATH, 65), 0 },
    { ARC(FILE_MZ_PATH, 19), 0, ARC(FILE_MZ_PATH, 66), 0 },
    { ARC(FILE_MZ_PATH, 20), 0, ARC(FILE_MZ_PATH, 67), 0 },
    { ARC(FILE_MZ_PATH, 21), 0, ARC(FILE_MZ_PATH, 68), 0 },
    { ARC(FILE_MZ_PATH, 22), 0, ARC(FILE_MZ_PATH, 69), 0 },
    { ARC(FILE_MZ_PATH, 23), 0, ARC(FILE_MZ_PATH, 70), 0 },
    { ARC(FILE_MZ_PATH, 24), 0, ARC(FILE_MZ_PATH, 71), 0 },
    { ARC(FILE_MZ_PATH, 25), 0, ARC(FILE_MZ_PATH, 72), 0 },
    { ARC(FILE_MZ_PATH, 26), 0, ARC(FILE_MZ_PATH, 73), 0 },
    { ARC(FILE_MZ_PATH, 27), 0, ARC(FILE_MZ_PATH, 74), 0 },
    { ARC(FILE_MZ_PATH, 28), 0, ARC(FILE_MZ_PATH, 75), 0 },
    { ARC(FILE_MZ_PATH, 29), 0, ARC(FILE_MZ_PATH, 76), 0 },
    { ARC(FILE_MZ_PATH, 30), 0, ARC(FILE_MZ_PATH, 77), 0 },
    { ARC(FILE_MZ_PATH, 31), 0, ARC(FILE_MZ_PATH, 78), 0 },
    { ARC(FILE_MZ_PATH, 32), 0, ARC(FILE_MZ_PATH, 79), 0 },
    { ARC(FILE_MZ_PATH, 33), 0, ARC(FILE_MZ_PATH, 80), 0 },
    { ARC(FILE_MZ_PATH, 34), 0, ARC(FILE_MZ_PATH, 81), 0 },
    { ARC(FILE_MZ_PATH, 35), 0, ARC(FILE_MZ_PATH, 82), 0 },
    { ARC(FILE_MZ_PATH, 36), 0, ARC(FILE_MZ_PATH, 83), 0 },
    { ARC(FILE_MZ_PATH, 37), 0, ARC(FILE_MZ_PATH, 84), 0 },
    { ARC(FILE_MZ_PATH, 38), 0, ARC(FILE_MZ_PATH, 85), 0 },
    { ARC(FILE_MZ_PATH, 39), 0, ARC(FILE_MZ_PATH, 86), 0 },
    { ARC(FILE_MZ_PATH, 40), 0, ARC(FILE_MZ_PATH, 87), 0 },
    { ARC(FILE_MZ_PATH, 41), 0, ARC(FILE_MZ_PATH, 88), 0 },
    { ARC(FILE_MZ_PATH, 42), 0, ARC(FILE_MZ_PATH, 89), 0 },
};
static const PathSet bd_path_tbl[29] = {               /* building */
    { 0, 0, 0, 0 },
    { ARC(FILE_BD_PATH, 0), 0, ARC(FILE_BD_PATH, 31), 0 },
    { ARC(FILE_BD_PATH, 1), 0, ARC(FILE_BD_PATH, 32), 0 },
    { ARC(FILE_BD_PATH, 2), 0, ARC(FILE_BD_PATH, 33), 0 },
    { ARC(FILE_BD_PATH, 3), 0, ARC(FILE_BD_PATH, 34), 0 },
    { ARC(FILE_BD_PATH, 4), 0, ARC(FILE_BD_PATH, 35), 0 },
    { ARC(FILE_BD_PATH, 5), 0, ARC(FILE_BD_PATH, 36), 0 },
    { ARC(FILE_BD_PATH, 6), 0, ARC(FILE_BD_PATH, 37), 0 },
    { ARC(FILE_BD_PATH, 7), 0, ARC(FILE_BD_PATH, 38), 0 },
    { ARC(FILE_BD_PATH, 8), 0, ARC(FILE_BD_PATH, 39), 0 },
    { ARC(FILE_BD_PATH, 9), 0, ARC(FILE_BD_PATH, 40), 0 },
    { ARC(FILE_BD_PATH, 10), 0, ARC(FILE_BD_PATH, 41), 0 },
    { ARC(FILE_BD_PATH, 11), 0, ARC(FILE_BD_PATH, 42), 0 },
    { ARC(FILE_BD_PATH, 12), 0, ARC(FILE_BD_PATH, 43), 0 },
    { ARC(FILE_BD_PATH, 13), 0, ARC(FILE_BD_PATH, 44), 0 },
    { ARC(FILE_BD_PATH, 14), 0, ARC(FILE_BD_PATH, 45), 0 },
    { ARC(FILE_BD_PATH, 15), 0, ARC(FILE_BD_PATH, 46), 0 },
    { ARC(FILE_BD_PATH, 16), 0, ARC(FILE_BD_PATH, 47), 0 },
    { ARC(FILE_BD_PATH, 17), 0, ARC(FILE_BD_PATH, 48), 0 },
    { ARC(FILE_BD_PATH, 18), 0, ARC(FILE_BD_PATH, 49), 0 },
    { ARC(FILE_BD_PATH, 19), 0, ARC(FILE_BD_PATH, 50), 0 },
    { ARC(FILE_BD_PATH, 20), 0, ARC(FILE_BD_PATH, 51), 0 },
    { ARC(FILE_BD_PATH, 21), 0, ARC(FILE_BD_PATH, 52), 0 },
    { ARC(FILE_BD_PATH, 22), 0, ARC(FILE_BD_PATH, 53), 0 },
    { ARC(FILE_BD_PATH, 23), 0, ARC(FILE_BD_PATH, 54), 0 },
    { ARC(FILE_BD_PATH, 24), 0, ARC(FILE_BD_PATH, 55), 0 },
    { ARC(FILE_BD_PATH, 25), 0, ARC(FILE_BD_PATH, 56), 0 },
    { ARC(FILE_BD_PATH, 26), 0, ARC(FILE_BD_PATH, 57), 0 },
    { ARC(FILE_BD_PATH, 27), 0, ARC(FILE_BD_PATH, 58), 0 },
};
static const unsigned int bd_blue_path[3] = { ARC(FILE_BD_PATH, 28), ARC(FILE_BD_PATH, 29), ARC(FILE_BD_PATH, 30) };
static const PathSet ie_path_tbl[25] = {               /* apartment house */
    { 0, 0, 0, 0 },
    { ARC(FILE_IE_PATH, 0), 0, ARC(FILE_IE_PATH, 26), 0 },
    { ARC(FILE_IE_PATH, 1), 0, ARC(FILE_IE_PATH, 27), 0 },
    { ARC(FILE_IE_PATH, 2), 0, ARC(FILE_IE_PATH, 28), 0 },
    { ARC(FILE_IE_PATH, 3), 0, ARC(FILE_IE_PATH, 29), 0 },
    { ARC(FILE_IE_PATH, 4), 0, ARC(FILE_IE_PATH, 30), 0 },
    { ARC(FILE_IE_PATH, 5), 0, ARC(FILE_IE_PATH, 31), 0 },
    { ARC(FILE_IE_PATH, 6), 0, ARC(FILE_IE_PATH, 32), 0 },
    { ARC(FILE_IE_PATH, 7), 0, ARC(FILE_IE_PATH, 33), 0 },
    { ARC(FILE_IE_PATH, 8), 0, ARC(FILE_IE_PATH, 34), 0 },
    { ARC(FILE_IE_PATH, 9), 0, ARC(FILE_IE_PATH, 35), 0 },
    { ARC(FILE_IE_PATH, 10), 0, ARC(FILE_IE_PATH, 36), 0 },
    { ARC(FILE_IE_PATH, 11), 0, ARC(FILE_IE_PATH, 37), 0 },
    { ARC(FILE_IE_PATH, 12), 0, ARC(FILE_IE_PATH, 38), 0 },
    { ARC(FILE_IE_PATH, 13), 0, ARC(FILE_IE_PATH, 39), 0 },
    { ARC(FILE_IE_PATH, 14), 0, ARC(FILE_IE_PATH, 40), 0 },
    { ARC(FILE_IE_PATH, 15), 0, ARC(FILE_IE_PATH, 41), 0 },
    { ARC(FILE_IE_PATH, 16), 0, ARC(FILE_IE_PATH, 42), 0 },
    { ARC(FILE_IE_PATH, 17), 0, ARC(FILE_IE_PATH, 43), 0 },
    { ARC(FILE_IE_PATH, 18), 0, ARC(FILE_IE_PATH, 44), 0 },
    { ARC(FILE_IE_PATH, 19), 0, ARC(FILE_IE_PATH, 45), 0 },
    { 0, 0, 0, 0 },
    { ARC(FILE_IE_PATH, 20), 0, ARC(FILE_IE_PATH, 46), 0 },
    { ARC(FILE_IE_PATH, 21), 0, ARC(FILE_IE_PATH, 47), 0 },
    { ARC(FILE_IE_PATH, 22), 0, ARC(FILE_IE_PATH, 48), 0 },
};
static const PathSet hs_path_tbl[35] = {               /* hospital */
    { 0, 0, 0, 0 },
    { ARC(FILE_HS_PATH, 0), 0, ARC(FILE_HS_PATH, 36), 0 },
    { ARC(FILE_HS_PATH, 1), 0, ARC(FILE_HS_PATH, 37), 0 },
    { ARC(FILE_HS_PATH, 2), 0, ARC(FILE_HS_PATH, 38), 0 },
    { ARC(FILE_HS_PATH, 3), 0, ARC(FILE_HS_PATH, 39), 0 },
    { ARC(FILE_HS_PATH, 4), 0, ARC(FILE_HS_PATH, 40), 0 },
    { ARC(FILE_HS_PATH, 5), 0, ARC(FILE_HS_PATH, 41), 0 },
    { ARC(FILE_HS_PATH, 6), 0, ARC(FILE_HS_PATH, 42), 0 },
    { ARC(FILE_HS_PATH, 7), 0, ARC(FILE_HS_PATH, 43), 0 },
    { ARC(FILE_HS_PATH, 8), 0, ARC(FILE_HS_PATH, 44), 0 },
    { ARC(FILE_HS_PATH, 9), 0, ARC(FILE_HS_PATH, 45), 0 },
    { ARC(FILE_HS_PATH, 10), 0, ARC(FILE_HS_PATH, 46), 0 },
    { ARC(FILE_HS_PATH, 11), 0, ARC(FILE_HS_PATH, 47), 0 },
    { ARC(FILE_HS_PATH, 12), 0, ARC(FILE_HS_PATH, 48), 0 },
    { ARC(FILE_HS_PATH, 13), 0, ARC(FILE_HS_PATH, 49), 0 },
    { ARC(FILE_HS_PATH, 14), 0, ARC(FILE_HS_PATH, 50), 0 },
    { ARC(FILE_HS_PATH, 15), 0, ARC(FILE_HS_PATH, 51), 0 },
    { ARC(FILE_HS_PATH, 16), 0, ARC(FILE_HS_PATH, 52), 0 },
    { ARC(FILE_HS_PATH, 17), 0, ARC(FILE_HS_PATH, 53), 0 },
    { ARC(FILE_HS_PATH, 18), 0, ARC(FILE_HS_PATH, 54), 0 },
    { ARC(FILE_HS_PATH, 19), 0, ARC(FILE_HS_PATH, 55), 0 },
    { ARC(FILE_HS_PATH, 20), 0, ARC(FILE_HS_PATH, 56), 0 },
    { ARC(FILE_HS_PATH, 21), 0, ARC(FILE_HS_PATH, 57), 0 },
    { ARC(FILE_HS_PATH, 22), 0, ARC(FILE_HS_PATH, 58), 0 },
    { ARC(FILE_HS_PATH, 23), 0, ARC(FILE_HS_PATH, 59), 0 },
    { ARC(FILE_HS_PATH, 24), 0, ARC(FILE_HS_PATH, 60), 0 },
    { ARC(FILE_HS_PATH, 25), 0, ARC(FILE_HS_PATH, 61), 0 },
    { ARC(FILE_HS_PATH, 26), 0, ARC(FILE_HS_PATH, 62), 0 },
    { ARC(FILE_HS_PATH, 27), 0, ARC(FILE_HS_PATH, 63), 0 },
    { ARC(FILE_HS_PATH, 28), 0, ARC(FILE_HS_PATH, 64), 0 },
    { ARC(FILE_HS_PATH, 29), 0, ARC(FILE_HS_PATH, 65), 0 },
    { ARC(FILE_HS_PATH, 30), 0, ARC(FILE_HS_PATH, 66), 0 },
    { ARC(FILE_HS_PATH, 31), 0, ARC(FILE_HS_PATH, 67), 0 },
    { ARC(FILE_HS_PATH, 32), 0, ARC(FILE_HS_PATH, 68), 0 },
    { ARC(FILE_HS_PATH, 33), 0, ARC(FILE_HS_PATH, 69), 0 },
};
static const PathSet cm_path_tbl[26] = {               /* past home */
    { 0, 0, 0, 0 },
    { ARC(FILE_CM_PATH, 0), 0, ARC(FILE_CM_PATH, 25), 0 },
    { ARC(FILE_CM_PATH, 1), 0, ARC(FILE_CM_PATH, 26), 0 },
    { ARC(FILE_CM_PATH, 2), 0, ARC(FILE_CM_PATH, 27), 0 },
    { ARC(FILE_CM_PATH, 3), 0, ARC(FILE_CM_PATH, 28), 0 },
    { ARC(FILE_CM_PATH, 4), 0, ARC(FILE_CM_PATH, 29), 0 },
    { ARC(FILE_CM_PATH, 5), 0, ARC(FILE_CM_PATH, 30), 0 },
    { ARC(FILE_CM_PATH, 6), 0, ARC(FILE_CM_PATH, 31), 0 },
    { ARC(FILE_CM_PATH, 7), 0, ARC(FILE_CM_PATH, 32), 0 },
    { ARC(FILE_CM_PATH, 8), 0, ARC(FILE_CM_PATH, 33), 0 },
    { ARC(FILE_CM_PATH, 9), 0, ARC(FILE_CM_PATH, 34), 0 },
    { ARC(FILE_CM_PATH, 10), 0, ARC(FILE_CM_PATH, 35), 0 },
    { ARC(FILE_CM_PATH, 11), 0, ARC(FILE_CM_PATH, 36), 0 },
    { ARC(FILE_CM_PATH, 12), 0, ARC(FILE_CM_PATH, 37), 0 },
    { ARC(FILE_CM_PATH, 13), 0, ARC(FILE_CM_PATH, 38), 0 },
    { ARC(FILE_CM_PATH, 14), 0, ARC(FILE_CM_PATH, 39), 0 },
    { ARC(FILE_CM_PATH, 15), 0, ARC(FILE_CM_PATH, 40), 0 },
    { ARC(FILE_CM_PATH, 16), 0, ARC(FILE_CM_PATH, 41), 0 },
    { ARC(FILE_CM_PATH, 17), 0, ARC(FILE_CM_PATH, 42), 0 },
    { ARC(FILE_CM_PATH, 18), 0, ARC(FILE_CM_PATH, 43), 0 },
    { ARC(FILE_CM_PATH, 19), 0, ARC(FILE_CM_PATH, 44), 0 },
    { ARC(FILE_CM_PATH, 20), 0, ARC(FILE_CM_PATH, 45), 0 },
    { 0, 0, 0, 0 },
    { ARC(FILE_CM_PATH, 21), 0, ARC(FILE_CM_PATH, 46), 0 },
    { ARC(FILE_CM_PATH, 22), 0, ARC(FILE_CM_PATH, 47), 0 },
    { ARC(FILE_CM_PATH, 23), 0, ARC(FILE_CM_PATH, 48), 0 },
};
static const unsigned int cm_blue_path[1] = { ARC(FILE_CM_PATH, 24) };
static const PathSet st_path_tbl[8] = {               /* spiral stairs */
    { 0, 0, 0, 0 },
    { ARC(FILE_ST_PATH, 0), 0, 0, 0 },
    { ARC(FILE_ST_PATH, 1), 0, 0, 0 },
    { ARC(FILE_ST_PATH, 2), 0, 0, 0 },
    { ARC(FILE_ST_PATH, 3), 0, 0, 0 },
    { ARC(FILE_ST_PATH, 4), 0, 0, 0 },
    { ARC(FILE_ST_PATH, 5), 0, 0, 0 },
    { ARC(FILE_ST_PATH, 6), 0, 0, 0 },
};
static const PathSet ls_path_tbl[3] = {               /* last stage */
    { 0, 0, 0, 0 },
    { ARC(FILE_LS_PATH, 0), 0, 0, 0 },
    { ARC(FILE_LS_PATH, 1), 0, 0, 0 },
};
static const StagePathTbl stage_path_tbl[GAME_STAGE_MAX + 1] = {
    TBL(dmy_path_tbl),
    TBL(dmy_path_tbl),
    TBL(sb_path_tbl),
    TBL(fr_path_tbl),
    TBL(mz_path_tbl),
    TBL(bd_path_tbl),
    TBL(ie_path_tbl),
    TBL(hs_path_tbl),
    TBL(cm_path_tbl),
    TBL(ls_path_tbl),
    TBL(dmy_path_tbl),
    TBL(st_path_tbl),
    TBL(dmy_path_tbl),
    TBL(dmy_path_tbl),
};

static const PathSet *GameDataGetPathSet(int stage, int scene)
{
    const PathSet *rtv = 0;
    const StagePathTbl *ps;

    /* BUG (original): one too many gets through; no stage has that number */
    if (stage >= 0 && stage <= sizeof(stage_path_tbl) / sizeof(stage_path_tbl[0])) {
        ps = &stage_path_tbl[stage];
        if (scene >= 0 && scene < ps->num) rtv = &ps->tbl[scene];
    }
    return rtv;
}

/* The way from scene to scene. In the subway it changes with the story, because other doors are open then (the same flags stand in doorfunc_sb.c):
   the first flag that is set counts. In the forest, the building and the apartments of the past only the pairs of scenes named below
   have one: a door joins the two of each pair (scene_door_*.c). The other stages have none. */
// XBOX 0x000f3ae0 PC 0x004f0d60
static void *GetSbBluePath(int scene)
{
    void *adr = 0;
    int index = -1;
    int i;

    static struct { unsigned int flag; int index; } tbl[5] = {
        { EVENT_SB_TRAIN_MOVED, 4 },            /* scene 14 has become 22 */
        { EVENT_LATTER_HALF, 3 },
        { EVENT_SB13_REACHED, 2 },
        { EVENT_SB15_BUTTON_PRESSED, 1 },
        { 0, 0 }
    };
    for (i = 0; i < sizeof(tbl) / sizeof(tbl[0]); i++) {
        if (tbl[i].flag == 0) {
            index = tbl[i].index;
            break;
        } else if (EVENT_FLAG_CHECK(tbl[i].flag)) {
            index = tbl[i].index;
            break;
        }
    }
    if (index > -1) adr = sfFileArcGetAddress(sb_blue_path[index]);
    return adr;
}

// XBOX 0x000f3b40 PC 0x004f0dc0
static void *GetFrBluePath(int scene)
{
    void *adr = 0;
    int index = -1;

    switch (scene) {
    case 11:
    case 16:
        index = 0;
        break;
    case 22:
    case SCENE_FR23_BURNT_HOUSE:
        index = 1;
        break;
    }
    if (index >= 0) adr = sfFileArcGetAddress(fr_blue_path[index]);
    return adr;
}

// XBOX 0x000f3ba0 PC 0x004f0e20
static void *GetBdBluePath(int scene)
{
    void *adr = 0;
    int index = -1;

    switch (scene) {
    case 1:
    case SCENE_BD18_ARRIVAL:
        index = 0;
        break;
    case 2:
    case SCENE_BD03_SCRATCH:
        index = 1;
        break;
    case 4:
    case 5:
        index = 2;
        break;
    }
    if (index >= 0) adr = sfFileArcGetAddress(bd_blue_path[index]);
    return adr;
}

static void *GetCmBluePath(int scene)
{
    void *adr = 0;
    int index = -1;

    switch (scene) {
    case 3:
    case 12:
        index = 0;
        break;
    }
    if (index >= 0) adr = sfFileArcGetAddress(cm_blue_path[index]);
    return adr;
}

/* Only the stages of "another world" have ways: the flat and the tunnel never call this. */
// XBOX 0x000f3c20 PC 0x004f0ea0
void GameDataSetPathData(void)
{
    int stage = gamew.stage;
    int scene = gamew.scene;
    const PathSet *data;
    void *adr;

    sfPathClear();
    if (stage == GAME_STAGE_3LDK) scene = gamew.real_scene;     /* never */
    data = GameDataGetPathSet(stage, scene);
    if (data) {
        if (data->detail_path) {
            adr = sfFileArcGetAddress(data->detail_path);
            if (adr) sfPathRedDataSet(adr);
        }
        switch (stage) {
        case GAME_STAGE_SUBWAY: adr = GetSbBluePath(scene); break;
        case GAME_STAGE_FOREST: adr = GetFrBluePath(scene); break;
        case GAME_STAGE_BUILDING: adr = GetBdBluePath(scene); break;
        case GAME_STAGE_PAST_HOME: adr = GetCmBluePath(scene); break;
        default: adr = 0; break;
        }
        if (adr) sfPathBlueDataSet(adr);
        if (data->ghost_point) {
            adr = sfFileArcGetAddress(data->ghost_point);
            if (adr) sfPathGreenDataSet(adr);
        }
        if (data->warp_point) {
            adr = sfFileArcGetAddress(data->warp_point);
            if (adr) sfPathYellowDataSet(adr);
        }
    }
}

/* ---------------------------------------------------------------- lights */

static const unsigned int dmy_light_tbl[1] = { 0 };
static const unsigned int rl_light_tbl[31] = {
    0, ARC(FILE_RL00A, 3), ARC(FILE_RL01A, 3), ARC(FILE_RL02A, 3), ARC(FILE_RL03A, 3),
    ARC(FILE_RL04A, 3), 0, 0, ARC(FILE_RL00B, 3), ARC(FILE_RL01B, 3),
    ARC(FILE_RL02B, 3), ARC(FILE_RL03B, 3), ARC(FILE_RL04B, 3), 0, 0,
    ARC(FILE_RL00C, 3), ARC(FILE_RL01C, 6), ARC(FILE_RL02C, 3), ARC(FILE_RL03C, 3), 0,
    ARC(FILE_RL00D, 3), ARC(FILE_RL02D, 3), ARC(FILE_RL00E, 3), ARC(FILE_RL02E, 3), ARC(FILE_RL00F, 3),
    ARC(FILE_RL02F, 3), ARC(FILE_RL00G, 3), ARC(FILE_RL02G, 3), ARC(FILE_RL02H, 3), ARC(FILE_RL00H, 3),
    ARC(FILE_RL01D, 4),
};
static const unsigned int sb_light_tbl[26] = {
    0, ARC(FILE_SB01, 3), ARC(FILE_SB02, 3), ARC(FILE_SB03, 3), ARC(FILE_SB04, 3),
    ARC(FILE_SB05, 3), 0, ARC(FILE_SB07, 3), ARC(FILE_SB08, 3), ARC(FILE_SB09, 3),
    ARC(FILE_SB10, 3), ARC(FILE_SB11, 3), ARC(FILE_SB12, 3), ARC(FILE_SB13, 3), ARC(FILE_SB14, 3),
    ARC(FILE_SB15, 3), ARC(FILE_SB16, 3), ARC(FILE_SB17, 3), ARC(FILE_SB18, 3), ARC(FILE_SB19, 3),
    ARC(FILE_SB20, 3), ARC(FILE_SB21, 3), ARC(FILE_SB22, 3), ARC(FILE_SB23, 3), ARC(FILE_SB24, 3),
    ARC(FILE_SB25, 3),
};
static const unsigned int fr_light_tbl[24] = {
    0, ARC(FILE_FR01, 3), ARC(FILE_FR02, 3), ARC(FILE_FR03, 3), ARC(FILE_FR04, 3),
    ARC(FILE_FR05, 3), ARC(FILE_FR06, 3), ARC(FILE_FR07, 3), ARC(FILE_FR08, 3), ARC(FILE_FR09, 3),
    ARC(FILE_FR10, 3), ARC(FILE_FR11, 3), ARC(FILE_FR12, 3), ARC(FILE_FR13, 3), ARC(FILE_FR14, 3),
    ARC(FILE_FR15, 3), ARC(FILE_FR16, 3), ARC(FILE_FR17, 3), ARC(FILE_FR18, 3), ARC(FILE_FR19, 3),
    ARC(FILE_FR20, 3), ARC(FILE_FR21, 3), ARC(FILE_FR22, 3), ARC(FILE_FR23, 3),
};
static const unsigned int mz_light_tbl[44] = {
    0, ARC(FILE_MZ01, 3), ARC(FILE_MZ02, 5), ARC(FILE_MZ03, 3), ARC(FILE_MZ04, 5),
    ARC(FILE_MZ05, 5), ARC(FILE_MZ06, 5), ARC(FILE_MZ07, 5), ARC(FILE_MZ08, 5), ARC(FILE_MZ09, 5),
    ARC(FILE_MZ10, 5), ARC(FILE_MZ11, 3), ARC(FILE_MZ12, 5), ARC(FILE_MZ13, 3), ARC(FILE_MZ14, 5),
    ARC(FILE_MZ15, 5), ARC(FILE_MZ16, 5), ARC(FILE_MZ17, 5), ARC(FILE_MZ18, 5), ARC(FILE_MZ19, 5),
    ARC(FILE_MZ20, 5), ARC(FILE_MZ21, 3), ARC(FILE_MZ22, 5), ARC(FILE_MZ23, 3), ARC(FILE_MZ24, 5),
    ARC(FILE_MZ25, 5), ARC(FILE_MZ26, 5), ARC(FILE_MZ27, 5), ARC(FILE_MZ28, 5), ARC(FILE_MZ29, 5),
    ARC(FILE_MZ30, 5), ARC(FILE_MZ31, 3), ARC(FILE_MZ32, 3), ARC(FILE_MZ33, 3), ARC(FILE_MZ34, 3),
    ARC(FILE_MZ35, 3), ARC(FILE_MZ36, 5), ARC(FILE_MZ37, 5), ARC(FILE_MZ38, 5), ARC(FILE_MZ39, 3),
    ARC(FILE_MZ40, 3), ARC(FILE_MZ41, 3), ARC(FILE_MZ42, 3), ARC(FILE_MZ43, 3),
};
/* the same for a cell while the light of the tower falls into it (GameWaterIsBright) */
static const unsigned int mz_bright_light_tbl[44] = {
    0, ARC(FILE_MZ01, 3), ARC(FILE_MZ02, 4), ARC(FILE_MZ03, 3), ARC(FILE_MZ04, 4),
    ARC(FILE_MZ05, 4), ARC(FILE_MZ06, 4), ARC(FILE_MZ07, 4), ARC(FILE_MZ08, 4), ARC(FILE_MZ09, 4),
    ARC(FILE_MZ10, 4), ARC(FILE_MZ11, 3), ARC(FILE_MZ12, 4), ARC(FILE_MZ13, 3), ARC(FILE_MZ14, 4),
    ARC(FILE_MZ15, 4), ARC(FILE_MZ16, 4), ARC(FILE_MZ17, 4), ARC(FILE_MZ18, 4), ARC(FILE_MZ19, 4),
    ARC(FILE_MZ20, 4), ARC(FILE_MZ21, 3), ARC(FILE_MZ22, 4), ARC(FILE_MZ23, 3), ARC(FILE_MZ24, 4),
    ARC(FILE_MZ25, 4), ARC(FILE_MZ26, 4), ARC(FILE_MZ27, 4), ARC(FILE_MZ28, 4), ARC(FILE_MZ29, 4),
    ARC(FILE_MZ30, 4), ARC(FILE_MZ31, 3), ARC(FILE_MZ32, 3), ARC(FILE_MZ33, 3), ARC(FILE_MZ34, 3),
    ARC(FILE_MZ35, 3), ARC(FILE_MZ36, 4), ARC(FILE_MZ37, 4), ARC(FILE_MZ38, 4), ARC(FILE_MZ39, 3),
    ARC(FILE_MZ40, 3), ARC(FILE_MZ41, 3), ARC(FILE_MZ42, 3), ARC(FILE_MZ43, 3),
};
static const unsigned int bd_light_tbl[29] = {
    0, ARC(FILE_BD01, 3), ARC(FILE_BD02, 3), ARC(FILE_BD03, 3), ARC(FILE_BD04, 3),
    ARC(FILE_BD05, 3), ARC(FILE_BD06, 3), ARC(FILE_BD07, 3), ARC(FILE_BD08, 3), ARC(FILE_BD09, 3),
    ARC(FILE_BD10, 3), ARC(FILE_BD11, 3), ARC(FILE_BD12, 3), ARC(FILE_BD13, 3), ARC(FILE_BD14, 3),
    ARC(FILE_BD15, 3), ARC(FILE_BD16, 3), ARC(FILE_BD17, 3), ARC(FILE_BD18, 3), ARC(FILE_BD19, 3),
    ARC(FILE_BD20, 3), ARC(FILE_BD21, 3), ARC(FILE_BD22, 3), ARC(FILE_BD23, 3), ARC(FILE_BD24, 3),
    ARC(FILE_BD25, 3), ARC(FILE_BD26, 3), ARC(FILE_BD27, 3), ARC(FILE_BD28, 3),
};
static const unsigned int ie_light_tbl[25] = {
    0, ARC(FILE_IE01, 3), ARC(FILE_IE02, 3), ARC(FILE_IE03, 3), ARC(FILE_IE04, 3),
    ARC(FILE_IE05, 3), ARC(FILE_IE06, 3), ARC(FILE_IE07, 3), ARC(FILE_IE08, 3), ARC(FILE_IE09, 3),
    ARC(FILE_IE10, 3), ARC(FILE_IE11, 3), ARC(FILE_IE12, 3), ARC(FILE_IE13, 3), ARC(FILE_IE14, 3),
    ARC(FILE_IE15, 3), ARC(FILE_IE16, 3), ARC(FILE_IE17, 3), ARC(FILE_IE18, 3), ARC(FILE_IE19, 3),
    ARC(FILE_IE20, 3), 0, ARC(FILE_IE22, 3), ARC(FILE_IE23, 3), ARC(FILE_IE24, 4),
};
static const unsigned int hs_light_tbl[35] = {
    0, ARC(FILE_HS01, 3), ARC(FILE_HS02, 3), ARC(FILE_HS03, 3), ARC(FILE_HS04, 3),
    ARC(FILE_HS05, 3), ARC(FILE_HS06, 3), ARC(FILE_HS07, 3), ARC(FILE_HS08, 3), ARC(FILE_HS09, 3),
    ARC(FILE_HS10, 3), ARC(FILE_HS11, 3), ARC(FILE_HS12, 3), ARC(FILE_HS13, 3), ARC(FILE_HS14, 3),
    ARC(FILE_HS15, 3), ARC(FILE_HS16, 3), ARC(FILE_HS17, 3), ARC(FILE_HS18, 3), ARC(FILE_HS19, 3),
    ARC(FILE_HS20, 3), ARC(FILE_HS21, 3), ARC(FILE_HS22, 3), ARC(FILE_HS23, 3), ARC(FILE_HS24, 3),
    ARC(FILE_HS25, 3), ARC(FILE_HS26, 3), ARC(FILE_HS27, 3), ARC(FILE_HS28, 3), ARC(FILE_HS29, 3),
    ARC(FILE_HS30, 3), ARC(FILE_HS31, 3), ARC(FILE_HS32, 3), ARC(FILE_HS33, 3), ARC(FILE_HS34, 3),
};
static const unsigned int cm_light_tbl[26] = {
    0, ARC(FILE_CM01, 3), ARC(FILE_CM02, 3), ARC(FILE_CM03, 3), ARC(FILE_CM04, 3),
    ARC(FILE_CM05, 3), ARC(FILE_CM06, 3), ARC(FILE_CM07, 3), ARC(FILE_CM08, 3), ARC(FILE_CM09, 3),
    ARC(FILE_CM10, 3), ARC(FILE_CM11, 3), ARC(FILE_CM12, 3), ARC(FILE_CM13, 3), ARC(FILE_CM14, 3),
    ARC(FILE_CM15, 3), ARC(FILE_CM16, 3), ARC(FILE_CM17, 3), ARC(FILE_CM18, 3), ARC(FILE_CM19, 3),
    ARC(FILE_CM20, 3), ARC(FILE_CM21, 3), 0, ARC(FILE_CM23, 3), ARC(FILE_CM24, 3),
    ARC(FILE_CM25, 3),
};
static const unsigned int st_light_tbl[8] = {
    0, ARC(FILE_ST01, 3), ARC(FILE_ST02, 3), ARC(FILE_ST03, 3), ARC(FILE_ST04, 3), ARC(FILE_ST05, 3), ARC(FILE_ST06, 3), ARC(FILE_ST07, 3),
};
static const unsigned int ls_light_tbl[3] = { 0, ARC(FILE_LS01, 3), ARC(FILE_LS02, 3) };
static const StageFileTbl stage_light_tbl[GAME_STAGE_MAX + 1] = {
    TBL(dmy_light_tbl),
    TBL(rl_light_tbl),
    TBL(sb_light_tbl),
    TBL(fr_light_tbl),
    TBL(mz_light_tbl),
    TBL(bd_light_tbl),
    TBL(ie_light_tbl),
    TBL(hs_light_tbl),
    TBL(cm_light_tbl),
    TBL(ls_light_tbl),
    TBL(dmy_light_tbl),
    TBL(st_light_tbl),
    TBL(dmy_light_tbl),
    TBL(dmy_light_tbl),
};

static unsigned int GameDataGetLightArcId(int stage, int scene)
{
    unsigned int rtv = 0;
    const StageFileTbl *gl;

    /* BUG (original): one too many gets through; no stage has that number */
    if (stage >= 0 && stage <= sizeof(stage_light_tbl) / sizeof(stage_light_tbl[0])) {
        if (stage == GAME_STAGE_WATER && GameWaterIsBright(scene)) {
            gl = &stage_light_tbl[stage];
            if (scene >= 0 && scene < gl->num) rtv = mz_bright_light_tbl[scene];
        } else {
            gl = &stage_light_tbl[stage];
            if (scene >= 0 && scene < gl->num) rtv = gl->tbl[scene];
        }
    }
    return rtv;
}

// XBOX 0x000f3d40 PC 0x004f0fc0
static void light_hit_destruct(sfObj *obj) { sfLightRemoveAll(); }

/* an object that does nothing but take the lights away when the scene's objects go */
// XBOX 0x000f3d50 PC 0x004f0fd0
void GameDataLightHitDestructor(void)
{
    sfObj *obj = sfObjAllocate();

    if (obj) {
        sfObjConstruct(obj, sfObjFuncDummy);
        GameObjConstruct(obj, GAME_OBJ_TYPE_EFFECT);
        GameObjSetDestructor(obj, light_hit_destruct);
    }
}

typedef struct {                                /* the head of a light file */
    char file_type[4];                          /* 00 "SLGT" */
    int version;                                /* 04 */
    int light_num;                              /* 08 */
    int padding;                                /* 0c */
} LightFile;
typedef struct {
    int kind;                                   /* 00 sgLightType */
    unsigned char r, g, b;                      /* 04 */
    struct {
        unsigned char value : 4;                /* 07 LIGHT_DATA_... */
        unsigned char glow_value : 4;           /* 0: does not glow */
    } light_flag;
    float intensity;                            /* 08 not used */
    float scale;                                /* 0c how far a point light reaches */
    float position[4];                          /* 10 */
    float direction[4];                         /* 20 */
    float cone_angle;                           /* 30 */
    float penumbra_angle;                       /* 34 */
    float shadow_length;                        /* 38 */
    int pad;
} LightData;                                    /* 0x40 bytes */
enum { LIGHT_DATA_LIGHT = 1, LIGHT_DATA_SHADOW = 2 };   /* bits: it lights, it throws shadows */

static __inline int LightDataFlag(const LightData *dat, int flag) { if (dat) return dat->light_flag.value & flag; return 0; }
static __inline int LightDataIsGlow(const LightData *dat) { if (dat) return dat->light_flag.glow_value != 0; return 0; }
static __inline int LightDataGlowValue(const LightData *dat) { if (dat) return dat->light_flag.glow_value; return 0; }

/* Adds the lights of a file. Their places are given in the whole stage, so the scene's own is taken off. One that lights and throws shadows is added
   twice. */
// XBOX 0x000f3d80 PC 0x004f1000
void GameDataSetLightData(void *adr)
{
    LightFile *head;
    unsigned int file_type;
    LightData *dat;
    int i;
    sgLight light;
    sgVec4 col;
    sgVec4 pos;
    int id;

    if (!adr) return;
    head = adr;
    file_type = *(unsigned int *)head->file_type;
    if (file_type != 'TGLS') return;            /* "SLGT" read as a number */

    dat = (LightData *)(head + 1);
    sgLightConstruct(&light);
    for (i = 0; i < head->light_num; i++) {
        col[0] = itof(dat->r) / 255.0f;
        col[1] = itof(dat->g) / 255.0f;
        col[2] = itof(dat->b) / 255.0f;
        col[3] = 0.0f;
        sgLightSetColor(&light, col);
        sgLightSetType(&light, dat->kind);
        sgVectorCopy(pos, sg_vector_zero);

        switch (dat->kind) {
        case SG_LIGHT_DIRECTIONAL:
        case SG_LIGHT_REFRECT_DIRECTIONAL:
            sgVector3Sub(pos, dat->position, gamew.map_offset);
            sgLightSetPosition(&light, pos);
            sgLightSetDirection(&light, dat->direction);
            break;
        case SG_LIGHT_POINT:
        case SG_LIGHT_REFRECT_POINT:
            sgVector3Sub(pos, dat->position, gamew.map_offset);
            sgLightSetPosition(&light, pos);
            sgLightSetFalloff(&light, dat->scale / 2.0f, dat->scale);
            break;
        case SG_LIGHT_SPOT:
            sgVector3Sub(pos, dat->position, gamew.map_offset);
            sgLightSetPosition(&light, pos);
            sgLightSetDirection(&light, dat->direction);
            sgLightSetSpreadAngle(&light, dat->cone_angle);
            sgLightSetSpreadFalloffAngle(&light, dat->penumbra_angle);
            break;
        }

        if (LightDataFlag(dat, LIGHT_DATA_LIGHT)) {
            id = sfLightAdd(&light);
            if (LightDataIsGlow(dat)) {
                int val = LightDataGlowValue(dat);
                sfLightSetGlowValue(id, val);
            }
        }
        if ((dat->kind == SG_LIGHT_DIRECTIONAL || dat->kind == SG_LIGHT_POINT) && LightDataFlag(dat, LIGHT_DATA_SHADOW)) {
            int id = sfLightAddForShadow(&light);
            if (sgMathAbsF(dat->shadow_length) < 1.0f / 65536.0f) sfLightSetShadowLength(id, 0.0f);
            else sfLightSetShadowLength(id, dat->shadow_length);
        }
        dat++;
    }
}

/* The scene's own lights, and one that shines from the camera. The other directions for that one in three stages have no effect: see
   sfLightCameraZLightSetDirection (sf_light.c). */
// XBOX 0x000f4020 PC 0x004f12d0
void GameDataSetSceneLightData(void)
{
    int stage = gamew.stage;
    int scene = gamew.scene;
    unsigned int id;
    sgVec4 cam_dir_light;

    sfLightCameraZLightAdd();
    switch (gamew.stage) {
    case GAME_STAGE_FOREST:
        cam_dir_light[0] = -0.52f;
        cam_dir_light[1] = 0.81f;
        cam_dir_light[2] = 0.28f;
        sfLightCameraZLightSetDirection(cam_dir_light);
        break;
    case GAME_STAGE_HOME:
    case GAME_STAGE_PAST_HOME:
        cam_dir_light[0] = 0.0f;
        cam_dir_light[1] = -0.97f;
        cam_dir_light[2] = 0.28f;
        sfLightCameraZLightSetDirection(cam_dir_light);
        break;
    }
    if (stage == GAME_STAGE_3LDK) scene = gamew.real_scene;
    id = GameDataGetLightArcId(stage, scene);
    if (id) {
        GameDataSetLightData(sfFileArcGetAddress(id));
        sfLightReflectSceneLight();
    }
}

/* ---------------------------------------------------------------- fog */

static const unsigned int dmy_fog_tbl[1] = { 0 };
static const unsigned int rl_fog_tbl[31] = {
    0, ARC(FILE_RL00A, 4), ARC(FILE_RL01A, 4), ARC(FILE_RL02A, 4), ARC(FILE_RL03A, 4),
    ARC(FILE_RL04A, 4), ARC(FILE_RL05A, 2), ARC(FILE_RL06A, 2), ARC(FILE_RL00B, 4), ARC(FILE_RL01B, 4),
    ARC(FILE_RL02B, 4), ARC(FILE_RL03B, 4), ARC(FILE_RL04B, 4), ARC(FILE_RL05B, 2), ARC(FILE_RL06B, 2),
    ARC(FILE_RL00C, 4), ARC(FILE_RL01C, 3), ARC(FILE_RL02C, 4), ARC(FILE_RL03C, 4), ARC(FILE_RL05C, 2),
    ARC(FILE_RL00D, 4), ARC(FILE_RL02D, 4), ARC(FILE_RL00E, 4), ARC(FILE_RL02E, 4), ARC(FILE_RL00F, 4),
    ARC(FILE_RL02F, 4), ARC(FILE_RL00G, 4), ARC(FILE_RL02G, 4), ARC(FILE_RL02H, 4), ARC(FILE_RL00H, 4),
    ARC(FILE_RL01D, 3),
};
static const unsigned int sb_fog_tbl[26] = {
    0, ARC(FILE_SB01, 4), ARC(FILE_SB02, 4), ARC(FILE_SB03, 4), ARC(FILE_SB04, 4),
    ARC(FILE_SB05, 4), 0, ARC(FILE_SB07, 4), ARC(FILE_SB08, 4), ARC(FILE_SB09, 4),
    ARC(FILE_SB10, 4), ARC(FILE_SB11, 4), ARC(FILE_SB12, 4), ARC(FILE_SB13, 4), ARC(FILE_SB14, 4),
    ARC(FILE_SB15, 4), ARC(FILE_SB16, 4), ARC(FILE_SB17, 4), ARC(FILE_SB18, 4), ARC(FILE_SB19, 4),
    ARC(FILE_SB20, 4), ARC(FILE_SB21, 4), ARC(FILE_SB22, 4), ARC(FILE_SB23, 4), 0,
    ARC(FILE_SB25, 4),
};
static const unsigned int fr_fog_tbl[24] = {
    0, ARC(FILE_FR01, 4), ARC(FILE_FR02, 4), ARC(FILE_FR03, 4), ARC(FILE_FR04, 4),
    ARC(FILE_FR05, 4), ARC(FILE_FR06, 4), ARC(FILE_FR07, 4), ARC(FILE_FR08, 4), ARC(FILE_FR09, 4),
    ARC(FILE_FR10, 4), ARC(FILE_FR11, 4), ARC(FILE_FR12, 4), ARC(FILE_FR13, 4), ARC(FILE_FR14, 4),
    ARC(FILE_FR15, 4), ARC(FILE_FR16, 4), ARC(FILE_FR17, 4), ARC(FILE_FR18, 4), ARC(FILE_FR19, 4),
    ARC(FILE_FR20, 4), ARC(FILE_FR21, 4), ARC(FILE_FR22, 4), ARC(FILE_FR23, 4),
};
static const unsigned int mz_fog_tbl[44] = {
    0, ARC(FILE_MZ01, 4), ARC(FILE_MZ02, 6), ARC(FILE_MZ03, 4), ARC(FILE_MZ04, 6),
    ARC(FILE_MZ05, 6), ARC(FILE_MZ06, 6), ARC(FILE_MZ07, 6), ARC(FILE_MZ08, 6), ARC(FILE_MZ09, 6),
    ARC(FILE_MZ10, 6), ARC(FILE_MZ11, 4), ARC(FILE_MZ12, 6), ARC(FILE_MZ13, 4), ARC(FILE_MZ14, 6),
    ARC(FILE_MZ15, 6), ARC(FILE_MZ16, 6), ARC(FILE_MZ17, 6), ARC(FILE_MZ18, 6), ARC(FILE_MZ19, 6),
    ARC(FILE_MZ20, 6), ARC(FILE_MZ21, 4), ARC(FILE_MZ22, 6), ARC(FILE_MZ23, 4), ARC(FILE_MZ24, 6),
    ARC(FILE_MZ25, 6), ARC(FILE_MZ26, 6), ARC(FILE_MZ27, 6), ARC(FILE_MZ28, 6), ARC(FILE_MZ29, 6),
    ARC(FILE_MZ30, 6), ARC(FILE_MZ31, 4), ARC(FILE_MZ32, 4), ARC(FILE_MZ33, 4), ARC(FILE_MZ34, 4),
    ARC(FILE_MZ35, 4), ARC(FILE_MZ36, 6), ARC(FILE_MZ37, 6), ARC(FILE_MZ38, 6), ARC(FILE_MZ39, 4),
    ARC(FILE_MZ40, 4), ARC(FILE_MZ41, 4), ARC(FILE_MZ42, 4), ARC(FILE_MZ43, 4),
};
static const unsigned int bd_fog_tbl[29] = {
    0, ARC(FILE_BD01, 4), ARC(FILE_BD02, 4), ARC(FILE_BD03, 4), ARC(FILE_BD04, 4),
    ARC(FILE_BD05, 4), ARC(FILE_BD06, 4), ARC(FILE_BD07, 4), ARC(FILE_BD08, 4), ARC(FILE_BD09, 4),
    ARC(FILE_BD10, 4), ARC(FILE_BD11, 4), ARC(FILE_BD12, 4), ARC(FILE_BD13, 4), ARC(FILE_BD14, 4),
    ARC(FILE_BD15, 4), ARC(FILE_BD16, 4), ARC(FILE_BD17, 4), ARC(FILE_BD18, 4), ARC(FILE_BD19, 4),
    ARC(FILE_BD20, 4), ARC(FILE_BD21, 4), ARC(FILE_BD22, 4), ARC(FILE_BD23, 4), ARC(FILE_BD24, 4),
    ARC(FILE_BD25, 4), ARC(FILE_BD26, 4), ARC(FILE_BD27, 4), ARC(FILE_BD28, 4),
};
static const unsigned int ie_fog_tbl[25] = {
    0, ARC(FILE_IE01, 4), ARC(FILE_IE02, 4), ARC(FILE_IE03, 4), ARC(FILE_IE04, 4),
    ARC(FILE_IE05, 4), ARC(FILE_IE06, 4), ARC(FILE_IE07, 4), ARC(FILE_IE08, 4), ARC(FILE_IE09, 4),
    ARC(FILE_IE10, 4), ARC(FILE_IE11, 4), ARC(FILE_IE12, 4), ARC(FILE_IE13, 4), ARC(FILE_IE14, 4),
    ARC(FILE_IE15, 4), ARC(FILE_IE16, 4), ARC(FILE_IE17, 4), ARC(FILE_IE18, 4), ARC(FILE_IE19, 4),
    ARC(FILE_IE20, 4), 0, ARC(FILE_IE22, 4), ARC(FILE_IE23, 4), ARC(FILE_IE24, 5),
};
static const unsigned int hs_fog_tbl[35] = {
    0, ARC(FILE_HS01, 4), ARC(FILE_HS02, 4), ARC(FILE_HS03, 4), ARC(FILE_HS04, 4),
    ARC(FILE_HS05, 4), ARC(FILE_HS06, 4), ARC(FILE_HS07, 4), ARC(FILE_HS08, 4), ARC(FILE_HS09, 4),
    ARC(FILE_HS10, 4), ARC(FILE_HS11, 4), ARC(FILE_HS12, 4), ARC(FILE_HS13, 4), ARC(FILE_HS14, 4),
    ARC(FILE_HS15, 4), ARC(FILE_HS16, 4), ARC(FILE_HS17, 4), ARC(FILE_HS18, 4), ARC(FILE_HS19, 4),
    ARC(FILE_HS20, 4), ARC(FILE_HS21, 4), ARC(FILE_HS22, 4), ARC(FILE_HS23, 4), ARC(FILE_HS24, 4),
    ARC(FILE_HS25, 4), ARC(FILE_HS26, 4), ARC(FILE_HS27, 4), ARC(FILE_HS28, 4), ARC(FILE_HS29, 4),
    ARC(FILE_HS30, 4), ARC(FILE_HS31, 4), ARC(FILE_HS32, 4), ARC(FILE_HS33, 4), ARC(FILE_HS34, 4),
};
static const unsigned int cm_fog_tbl[26] = {
    0, ARC(FILE_CM01, 4), ARC(FILE_CM02, 4), ARC(FILE_CM03, 4), ARC(FILE_CM04, 4),
    ARC(FILE_CM05, 4), ARC(FILE_CM06, 4), ARC(FILE_CM07, 4), ARC(FILE_CM08, 4), ARC(FILE_CM09, 4),
    ARC(FILE_CM10, 4), ARC(FILE_CM11, 4), ARC(FILE_CM12, 4), ARC(FILE_CM13, 4), ARC(FILE_CM14, 4),
    ARC(FILE_CM15, 4), ARC(FILE_CM16, 4), ARC(FILE_CM17, 4), ARC(FILE_CM18, 4), ARC(FILE_CM19, 4),
    ARC(FILE_CM20, 4), ARC(FILE_CM21, 4), 0, ARC(FILE_CM23, 4), ARC(FILE_CM24, 4),
    ARC(FILE_CM25, 4),
};
static const unsigned int st_fog_tbl[8] = {
    0, ARC(FILE_ST01, 4), ARC(FILE_ST02, 4), ARC(FILE_ST03, 4), ARC(FILE_ST04, 4), ARC(FILE_ST05, 4), ARC(FILE_ST06, 4), ARC(FILE_ST07, 4),
};
static const unsigned int ls_fog_tbl[3] = { 0, ARC(FILE_LS01, 4), ARC(FILE_LS02, 4) };
/* the tunnel has a fog of its own only the first time: then its scene 1 counts as 12 (GameMapsetGetFileID) */
static const unsigned int gt_fog_tbl[13] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, ARC(FILE_GT12, 3),
};
static const StageFileTbl stage_fog_tbl[GAME_STAGE_MAX + 1] = {
    TBL(dmy_fog_tbl),
    TBL(rl_fog_tbl),
    TBL(sb_fog_tbl),
    TBL(fr_fog_tbl),
    TBL(mz_fog_tbl),
    TBL(bd_fog_tbl),
    TBL(ie_fog_tbl),
    TBL(hs_fog_tbl),
    TBL(cm_fog_tbl),
    TBL(ls_fog_tbl),
    TBL(gt_fog_tbl),
    TBL(st_fog_tbl),
    TBL(dmy_fog_tbl),
    TBL(dmy_fog_tbl),
};

/* black, faint from 2.5 m on, half as thick as can be at 15 m */
static void GameDataSetDefaultFog(void)
{
    unsigned char col[4];

    col[0] = 0; col[1] = 0; col[2] = 0; col[3] = 0;
    sfSceneSetFogEnable(1);
    sfSceneSetFogColor(col);
    sfSceneSetFogPower(METER(2.5f), 8, METER(15.0f), 0x80);
    sfSysEnvSetClearColor(col);
}

static unsigned int GameDataGetFogArcId(int stage, int scene)
{
    unsigned int rtv = 0;
    const StageFileTbl *gf;

    /* BUG (original): one too many gets through; no stage has that number */
    if (stage >= 0 && stage <= sizeof(stage_fog_tbl) / sizeof(stage_fog_tbl[0])) {
        gf = &stage_fog_tbl[stage];
        if (scene >= 0 && scene < gf->num) rtv = gf->tbl[scene];
    }
    return rtv;
}

typedef struct {                                /* a fog file */
    float near_, far_;                          /* 00 "near" and "far" in the prototype, words this compiler keeps for itself */
    unsigned char col[4];                       /* 08 */
    unsigned char near_pow;                     /* 0c how thick it is at near_, 0 to 255 */
    unsigned char far_pow;                      /* 0d and at far_ */
} FogData;

/* The scene's fog, and the color of what lies behind everything. No file: the default fog; a file with both strengths 0: no fog. */
// XBOX 0x000f4110 PC 0x004f13b0
void GameDataSetFogData(void)
{
    int stage = gamew.stage;
    int scene = gamew.scene;
    unsigned int id;
    void *adr;
    FogData *fog;

    GameDataSetDefaultFog();
    if (stage == GAME_STAGE_3LDK || stage == GAME_STAGE_TUNNEL) scene = gamew.real_scene;
    id = GameDataGetFogArcId(stage, scene);
    if (id) {
        adr = sfFileArcGetAddress(id);
        if (adr) {
            fog = adr;
            if (fog->near_pow || fog->far_pow) {        /* if one is set, the other must not be 0: that would mean no fog */
                if (fog->near_pow <= 0) fog->near_pow = 1;
                if (fog->far_pow <= 0) fog->far_pow = 1;
            }
            if (fog->near_pow && fog->far_pow) {
                sfSceneSetFogEnable(1);
                sfSceneSetFogColor(fog->col);
                sfSceneSetFogPower(fog->near_, fog->near_pow, fog->far_, fog->far_pow);
                sfSysEnvSetClearColor(fog->col);
            } else {
                unsigned char col[4];
                sfSceneSetFogEnable(0);
                col[0] = 0; col[1] = 0; col[2] = 0; col[3] = 0;
                sfSysEnvSetClearColor(col);
            }
        }
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
