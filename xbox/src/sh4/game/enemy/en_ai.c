/* sh4/game/enemy/en_ai.c: a list that nothing enters anything into. All that is left of it are its beginning and end */
#include "enemy.h"

/* nobody uses these two, in the prototype either */
static float modify_table1[5] = { 0.8f, 0.9f, 1.0f, 1.2f, 1.5f };
static float modify_table1d[5] = { 1.5f, 1.2f, 1.0f, 0.8f, 0.5f };

static sfAllocateList2 en_ai_work;          /* 0xbe5194; EnemyAiWork in the prototype */

// XBOX 0x00053a60 PC 0x0044db90
void EnemyAiWorkInit(void) { sfAllocateList2Construct(&en_ai_work, 0x18); }
// XBOX 0x00053a70 PC 0x0044dba0
void EnemyAiWorkAllDestruct(void) { sfAllocateList2AllDestruct(&en_ai_work); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
