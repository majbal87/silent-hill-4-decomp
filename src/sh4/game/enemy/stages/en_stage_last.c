/* sh4/game/enemy/stages/en_stage_last.c: the last stage, where Henry fights Walter, in answer to the questions of en_stage.c (what each one
   means stands there): an enemy may be anywhere, and none of the textures that only some scenes need is used. */
#include "enemy.h"

int EnemyStageLastCheckInMovableRangeInScene(float *pos, int scene) { return 1; }
int EnemyStageLastCheckUseTexInScene(int texid, int scene) { return 0; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
