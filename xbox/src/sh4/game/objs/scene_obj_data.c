/* sh4/game/objs/scene_obj_data.c: the list for GAME_STAGE_DUMMY and GAME_STAGE_TEST, which are no places of the game: the player, a figure and
   a sample enemy.
   scene_obj_data.h explains the words. The file's name is ours, after the developers' names of its lists.

   XBOX: the two unused lists of room 302 that follow in the PC program (scene_obj_data_3ldk_old and its copy) are not in the Xbox program:
   the list of scene_obj_data_3ldk.c begins at 0x2e5d00, 0x160 bytes behind this one (0x2e5ba0), which is the length of this list alone. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "game_event.h"
#include "ev_3ldk0.h"
#include "ev_building0.h"
#include "scene_obj_data.h"

LIST_FIRST(scene_obj_data_start, 0)
    OBJ(PLAYER) PLAYER_FUNCS POS(0.0f, 0.0f, 0.0f) ROT(1.57f)

SCENE(1)
    OBJ(PLAYER) PLAYER_FUNCS POS(-1200.0f, 0.0f, 0.0f) ROT(1.57f)
    OBJ(FIGURE) MODEL(OBJ_FILE(FILE_PRC_OBJECTS, 0)) TEX(OBJ_FILE(FILE_PRC_OBJECTS, 3)) POS(0.0f, 0.0f, 0.0f) ROT(0.0f)    /* the PC has the same number here, where it is mc_icon_kari.bin */

SCENE(2)

SCENE(100)
    OBJ(PLAYER) PLAYER_FUNCS POS(-1200.0f, 0.0f, 0.0f) ROT(1.57f)
    OBJ(ENEMY) ENEMY(SAMPLE) POS(0.0f, 0.0f, -500.0f) ROT(1.5708f) INI(0) DIF(0x1f)
LIST_END
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
