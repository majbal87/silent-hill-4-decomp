/* sh4/game/enemy/stages/en_stage_last.c: the last stage, where Henry fights Walter, in answer to the questions of en_stage.c (what each one
   means stands there): an enemy may be anywhere, and none of the textures that only some scenes need is used. */
#define NO_PC_FLOATS                    /* XBOX: no set of the three numbers of sh4.h is left for this file in the Xbox program, between the
                                           variables of en_stage_hospital.c and of en_stage_pasthome.c: the files there that have them fill
                                           the sets the program has */
#include "enemy.h"

int EnemyStageLastCheckInMovableRangeInScene(float *pos, int scene) { return 1; }
int EnemyStageLastCheckUseTexInScene(int texid, int scene) { return 0; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
