/* sh4/game/gamemain/mapdata/multimap_all.c: the scenes that are drawn with a further map, for things that change in the flat. Only a table;
   game_multimap.c reads it. The rows come in pairs, one drawn while an event flag is not set, the other while it is. Only the first pair waits for
   two different flags: so from EVENT_WALL_SEEN to EVENT_WALL_GONE, while the wall with the plates is there (room/rl03_wall.c), neither is drawn.
   The scene of a row is gamew.real_scene here: the map that a room of the flat shows now (game_mapset.c). */
#define NO_PC_FLOATS                    /* XBOX: this file's tables stand straight behind those of the file before it, without the three numbers of
                                           sh4.h in front: the lists and the table that points at them leave no room for them */
#include "gamemain.h"
#include "sys_storage_files.h"

MULTIMAP_TABLE game_multimap_tbl[11] = {
    /* stage, scene, flag, mode, flagmode, files (GAME_MAPDATA) */
    { GAME_STAGE_3LDK, RL_MAP_STORE_ROOM_PLATES, EVENT_WALL_SEEN, MULTIMAP_ALWAYS, MULTIMAP_FLAG_NOT_SET,
        { ARC(FILE_RL03A, 5), FILE_RLGB, 0, 0, ARC(FILE_RL03A, 1), 1, FILE_RL03A } },
    { GAME_STAGE_3LDK, RL_MAP_STORE_ROOM_PLATES, EVENT_WALL_GONE, MULTIMAP_ALWAYS, MULTIMAP_FLAG_SET,
        { ARC(FILE_RL03A, 7), FILE_RLGB, 0, 0, ARC(FILE_RL03A, 1), 1, FILE_RL03A } },
    { GAME_STAGE_3LDK, RL_MAP_STORE_ROOM_PLATES, EVENT_WALL_SEEN, MULTIMAP_ALWAYS, MULTIMAP_FLAG_NOT_SET,
        { ARC(FILE_RL03A, 8), FILE_RLGB, 0, 0, ARC(FILE_RL03A, 1), 1, FILE_RL03A } },
    { GAME_STAGE_3LDK, RL_MAP_STORE_ROOM_PLATES, EVENT_WALL_SEEN, MULTIMAP_ALWAYS, MULTIMAP_FLAG_SET,
        { ARC(FILE_RL03A, 9), FILE_RLGB, 0, 0, ARC(FILE_RL03A, 1), 1, FILE_RL03A } },
    { GAME_STAGE_3LDK, RL_MAP_STORE_ROOM_PLATES, EVENT_WALL_SEEN, MULTIMAP_ALWAYS, MULTIMAP_FLAG_NOT_SET,
        { ARC(FILE_RL03A, 10), FILE_RLGB, 0, 0, ARC(FILE_RL03A, 1), 1, FILE_RL03A } },
    { GAME_STAGE_3LDK, RL_MAP_STORE_ROOM_PLATES, EVENT_WALL_SEEN, MULTIMAP_ALWAYS, MULTIMAP_FLAG_SET,
        { ARC(FILE_RL03A, 11), FILE_RLGB, 0, 0, ARC(FILE_RL03A, 1), 1, FILE_RL03A } },
    { GAME_STAGE_3LDK, RL_MAP_LIVING_DAYTIME, EVENT_SB03_HOLE_USED, MULTIMAP_ALWAYS, MULTIMAP_FLAG_NOT_SET,
        { ARC(FILE_RL00A, 5), FILE_RLGB, 0, 0, ARC(FILE_RL00A, 1), 1, FILE_RL00A } },
    { GAME_STAGE_3LDK, RL_MAP_LIVING_DAYTIME, EVENT_SB03_HOLE_USED, MULTIMAP_ALWAYS, MULTIMAP_FLAG_SET,
        { ARC(FILE_RL00A, 6), FILE_RLGB, 0, 0, ARC(FILE_RL00A, 1), 1, FILE_RL00A } },
    { GAME_STAGE_3LDK, RL_MAP_LIVING_NOISE, EVENT_PICK_OF_HOPE_USED, MULTIMAP_ALWAYS, MULTIMAP_FLAG_NOT_SET,
        { ARC(FILE_RL00E, 7), FILE_RLGB, 0, 0, ARC(FILE_RL00E, 1), 1, FILE_RL00E } },
    { GAME_STAGE_3LDK, RL_MAP_LIVING_NOISE, EVENT_PICK_OF_HOPE_USED, MULTIMAP_ALWAYS, MULTIMAP_FLAG_SET,
        { ARC(FILE_RL00E, 8), FILE_RLGB, 0, 0, ARC(FILE_RL00E, 1), 1, FILE_RL00E } },
    { 0, 0, 0, MULTIMAP_END, 0, { 0, 0, 0, 0, 0, 0, 0 } },
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
