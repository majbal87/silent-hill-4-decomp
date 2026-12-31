/* sh4/game/enemy/en_event.c: a few things that have happened in the story and that enemies wait for, one bit each */
#include "enemy.h"

static u32 event_status;                                /* 0xfcefdc */
static float water_ghost_appear_pos[4] = { -1640.0f, 1080.0f, 640.0f, 0.0f };     /* 0x6150d8 nobody uses it, in the prototype either */

static void water_ghost_appear(void);

// PC 0x00462690
void EnemyEventHappen(EnemyEventID event)
{
    event_status |= 1 << event;
    if (event == ENEMY_EVENT_WATERGHOSTAPPEAR) water_ghost_appear();
}

// PC 0x00462640
void EnemyEventClearAll(void) { event_status = 0; }
// PC 0x00462650
void EnemyEventClear(EnemyEventID event) { event_status &= ~(1 << event); }
// PC 0x00462670
int EnemyCheckEventHappen(EnemyEventID event) { return (event_status & (1 << event)) != 0; }

/* empty, in the prototype too; by the names, a ghost was to come out at water_ghost_appear_pos */
static void water_ghost_appear(void) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
