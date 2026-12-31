/* sh4/game/gamemain/game_spiral.c: the great spiral staircase; scene 7 is the fight with the Wall Men (en_kabe_boss.c). */
#include "gamemain.h"
#include "eileen.h"

/* left_enemy_check_step counts the frames up to the look at the enemies, and stands still after it */
#define LEFT_ENEMY_CHECK_NOW  30
#define LEFT_ENEMY_CHECK_OVER 31
static int left_enemy_check_step;

// PC 0x004fa360
void GameSpiralSceneInit(void) { left_enemy_check_step = 0; }

/* Thirty frames after scene 7 has begun, once: if no enemies are there, the flag for the end of the fight is set, and with it the door opens
   (event 3167). */
// PC 0x004fa370
void GameSpiralMain(void)
{
    if (gamew.scene != SCENE_ST07_WALL_MEN) return;
    switch (left_enemy_check_step) {
    case LEFT_ENEMY_CHECK_NOW:
        if (!EilBattleSceneLeftEnemyCheck(0) && !EVENT_FLAG_CHECK(EVENT_KABEBOSS_FALLEN)) EVENT_FLAG_ON(EVENT_KABEBOSS_FALLEN);
        left_enemy_check_step++;
        break;
    case LEFT_ENEMY_CHECK_OVER:
        break;
    default:
        left_enemy_check_step++;
        break;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
