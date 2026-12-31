/* sh4/game/enemy/en_dt.c: how much time one step of the enemies' code stands for */
#include "enemy.h"
#include "sys_env.h"

static EnemyDeltaTime en_delta_time = { 1, 30.0f, 1.0f / 30.0f, 0.0f };

/* fpi: steps to a picture */
// XBOX 0x000630f0 PC 0x0045e830
void EnemySetDeltaFrame(int fpi)
{
    en_delta_time.delta_frame = fpi;
    en_delta_time.frame_per_second = itof(fpi) * itof(sfSysEnvFPS());
    en_delta_time.second_per_frame = 1.0f / en_delta_time.frame_per_second;
    en_delta_time.reverse_delta_time = 1.0f / (1.0f + en_delta_time.second_per_frame);
}

// XBOX 0x00063160 PC 0x0045e880
float EnemyFramePerSecond(void) { return en_delta_time.frame_per_second; }
// XBOX 0x00063170 PC 0x0045e890
float EnemySecondPerFrame(void) { return en_delta_time.second_per_frame; }
// XBOX 0x00063180 PC 0x0045e8a0
float EnemyReverseDT(void) { return en_delta_time.reverse_delta_time; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
