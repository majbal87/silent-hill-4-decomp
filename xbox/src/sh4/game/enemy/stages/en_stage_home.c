/* sh4/game/enemy/stages/en_stage_home.c: the apartment house (GAME_STAGE_HOME) in answer to the questions of en_stage.c. What each
   question means stands there; `scene` is the number in a scene's name. */
#define NO_PC_FLOATS                    /* XBOX: no set of the three numbers of sh4.h is left for this file in the Xbox program, between the
                                           variables of en_stage_forest.c and of en_stage_hospital.c: the files there that have them fill the
                                           sets the program has */
#include "enemy.h"

/* Only floor 1 matters, that of the FLAMES: for the other ghosts of this house EnemyManageMayAppearGhost names their scenes itself. */
// XBOX 0x000c6170 PC 0x004c18b0
int EnemyStageHomeGetFloorNumber(int scene)
{
    int r = GHOST_FLOOR_NONE;

    switch (scene) {
    case 3:
    case 6:
    case 7:
    case 8:
    case 9:
        r = 1;
        break;
    case 13:
    case 18:
        r = 2;
        break;
    case 15:
    case 22:
        r = 3;
        break;
    }
    return r;
}

// XBOX 0x000c6380 PC 0x004c1910 (an identical function of en_stage_pasthome.c: the linker kept only that copy; en_stage.c calls it for both stages)
float EnemyStageHomeGetBottomHeightInScene(int scene) { return 0.0f; }
float EnemyStageHomeGetAbyssHeightInScene(int scene) { return EnemyStageHomeGetBottomHeightInScene(scene); }
int EnemyStageHomeCheckInMovableRangeInScene(float *pos, int scene) { return 1; }
float EnemyStageHomeGetWallThickness(float *pos, int scene) { return METER(0.5f); }

// XBOX 0x000c61d0 PC 0x004c1920
int EnemyStageHomeCheckUseTexInScene(int texid, int scene)
{
    int r = 0;

    switch (texid) {
    case EN_TEX_ID_MUCUS:
    case EN_TEX_ID_CRUSH_HIL:
        r = 1;
        break;
    }
    return r;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
