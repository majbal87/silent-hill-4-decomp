/* sh4/game/enemy/stages/en_stage_pasthome.c: the apartment world of the past (GAME_STAGE_PAST_HOME) in answer to the questions of en_stage.c.
   What each question means stands there; `scene` is the number in a scene's name, 12 for cm12. */
#define NO_PC_FLOATS            /* XBOX: the program's file has no copy of the three numbers of sh4.h (its variables show it); the PC's has */
#include "enemy.h"

static EnemyAreaBox do_not_enter_cm12 = { -400.0f, -800.0f, 4000.0f, 50.0f, 8000.0f, 5500.0f };

/* XBOX: the copy the linker kept of the functions that return 0: this one, the next, and the two of en_stage_home.c. */
// XBOX 0x000c6380 PC 0x004c1910
float EnemyStagePastHomeGetBottomHeightInScene(int scene) { return 0.0f; }
float EnemyStagePastHomeGetAbyssHeightInScene(int scene) { return EnemyStagePastHomeGetBottomHeightInScene(scene); }

// XBOX 0x000c6390 PC 0x004c1ac0
EnemyAreaBox *EnemyStagePastHomeDoNotEnterArea(int scene, int index)
{
    EnemyAreaBox *pa = 0;

    switch (scene) {
    case 12:
        if (index == 0) pa = &do_not_enter_cm12;
        break;
    }
    return pa;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
