/* sh4/game/event/afobj_entry.c: the objects the camera of Henry's flat may turn to ("af": auto focus): gathered again in every frame. */
#include "game_event.h"
#include "camera_3ldk_work.h"

typedef struct {
    sfObj *obj[64];                             /* 000 */
    int cnt;                                    /* 100 */
} _AfObjEntryHandler;
static _AfObjEntryHandler afobj_handler;

// PC 0x004ccb50
void AfObjEntryInit(void) { sgQzero(&afobj_handler, sizeof(afobj_handler)); }

// PC 0x004ccb70
void AfObjEntryDelete(void)
{
    int cnt;
    for (cnt = 0; cnt < afobj_handler.cnt; cnt++) Camera3ldkAFEjectItem(afobj_handler.obj[cnt]);
}

// PC 0x004ccba0
void AfObjEntryAdd(sfObj *obj)
{
    if (afobj_handler.cnt >= 64) afobj_handler.cnt = 63;
    afobj_handler.obj[afobj_handler.cnt] = obj;
    afobj_handler.cnt++;
    Camera3ldkAFSearch(obj);
}

// PC 0x004ccbd0
void AfObjEntryAddMain(void)
{
    AfObjEntryInit();
    EventHitAfSearchListAdd();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
