/* sh4/game/room/rl03_wall.c: the wall with places for four plates in the store room (scene 4). It appears when Henry uses the charm of the succubus
   on the stain there (event 151), and goes when all four plates are in it (event 3156): then the hole behind it is free. Both events are in
   ev_3ldk0_etc.c. */
#define NO_PC_FLOATS                    /* XBOX: no set of the three numbers of sh4.h is left for this file in the Xbox program, between the
                                           variables of rl00_fridge.c and of room_outside.c: the files there that have them fill the sets the
                                           program has */
#include "game_room.h"
#include "sys_storage.h"

#define STORE_ROOM_FILE(n) (FILE_RL03A + ((n) << 16))   /* 1: the texture, 6: the wall */

static sgEMModel a2_wall;

// XBOX 0x001499b0 PC 0x0054b910
void RL03A2WallConstruct(sfObj *obj)
{
    if (gamew.real_scene != RL_MAP_STORE_ROOM_PLATES) {
        GameObjSetDestructor(obj, 0);
        GameObjDestruct(obj);
        return;
    }
    sgEMModelConstruct(&a2_wall);
    sgEMModelSetModelData(&a2_wall, sfFileArcGetAddress(STORE_ROOM_FILE(6)));
    sgEMModelSetTexture(&a2_wall, sfFileArcGetAddress(STORE_ROOM_FILE(1)));
    sgEMModelSetGlobalTexture(&a2_wall, sfFileArcGetAddress(FLAT_GTEX));
}

void RL03A2WallDestruct(sfObj *obj) {}

// XBOX 0x00149a20 PC 0x0054b990
void RL03A2WallExec(sfObj *obj)
{
    GameObjRemoveExistence(obj);
    if (EVENT_FLAG_CHECK(EVENT_WALL_SEEN) && !EVENT_FLAG_CHECK(EVENT_WALL_GONE)) GameObjSetExistence(obj);
}

// XBOX 0x00149a50 PC 0x0054b9c0
void RL03A2WallDraw(sfObj *obj)
{
    if (GameObjGetExistence(obj)) sgEMRenderDraw(&a2_wall);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
