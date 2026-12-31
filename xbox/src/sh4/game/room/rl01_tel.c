/* sh4/game/room/rl01_tel.c: the telephone of the bedroom and the stand it is on, as models of their own beside the room's map. The object of the
   scene's list draws the telephone only in RL_MAP_BEDROOM_DAYTIME, the bedroom from the end of the prologue to that of the water prison. Demos
   draw what they need of the two themselves (ev_3ldk0_demo.c, ev_3ldk0_demowake.c); only event 2 needs the stand. */
#define NO_PC_FLOATS                    /* XBOX: no set of the three numbers of sh4.h is left for this file in the Xbox program, between the
                                           variables of rl00_fridge.c and of room_outside.c: the files there that have them fill the sets the
                                           program has */
#include "game_room.h"
#include "sys_storage.h"

#define BEDROOM_FILE(n) (FILE_RL01A + ((n) << 16))      /* 1: the texture, 5: the telephone, 6: its stand */

static sgEMModel telephone;
static sgEMModel telstand;

// XBOX 0x001498c0 PC 0x0054b820
void RL01aTelephoneModelConstruct(void)
{
    sgEMModelConstruct(&telephone);
    sgEMModelSetModelData(&telephone, sfFileArcGetAddress(BEDROOM_FILE(5)));
    sgEMModelSetTexture(&telephone, sfFileArcGetAddress(BEDROOM_FILE(1)));
    sgEMModelSetGlobalTexture(&telephone, sfFileArcGetAddress(FLAT_GTEX));
}

// XBOX 0x00149910 PC 0x0054b870
void RL01aTelephoneModelDraw(void) { sgEMRenderDraw(&telephone); }

// XBOX 0x00149920 PC 0x0054b880
void RL01aTelephoneConstruct(sfObj *obj)
{
    if (gamew.real_scene != RL_MAP_BEDROOM_DAYTIME) {           /* no telephone of its own here: the object goes */
        GameObjSetDestructor(obj, 0);
        GameObjDestruct(obj);
        return;
    }
    RL01aTelephoneModelConstruct();
}

void RL01aTelephoneDestruct(sfObj *obj) {}
void RL01aTelephoneExec(sfObj *obj) {}
// XBOX 0x00149950 PC 0x0054b8b0
void RL01aTelephoneDraw(sfObj *obj) { RL01aTelephoneModelDraw(); }

// XBOX 0x00149960 PC 0x0054b8c0
void RL01aTelephoneStandModelConstruct(void)
{
    sgEMModelConstruct(&telstand);
    sgEMModelSetModelData(&telstand, sfFileArcGetAddress(BEDROOM_FILE(6)));
    sgEMModelSetTexture(&telstand, sfFileArcGetAddress(BEDROOM_FILE(1)));
}

// XBOX 0x001499a0 PC 0x0054b900
void RL01aTelephoneStandModelDraw(void) { sgEMRenderDraw(&telstand); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
