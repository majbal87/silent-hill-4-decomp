/* sh4/game/enemy/en_dt.c: how much time one step of the enemies' code stands for */
#include "enemy.h"
#include "sys_env.h"

static EnemyDeltaTime en_delta_time = { 1, 30.0f, 1.0f / 30.0f, 0.0f };

/* fpi: steps to a picture */
// PC 0x0045e830
void EnemySetDeltaFrame(int fpi)
{
    en_delta_time.delta_frame = fpi;
    en_delta_time.frame_per_second = (float)fpi * (float)sfSysEnvFPS();
    en_delta_time.second_per_frame = 1.0f / en_delta_time.frame_per_second;
    en_delta_time.reverse_delta_time = 1.0f / (1.0f + en_delta_time.second_per_frame);
}

// PC 0x0045e880
float EnemyFramePerSecond(void) { return en_delta_time.frame_per_second; }
// PC 0x0045e890
float EnemySecondPerFrame(void) { return en_delta_time.second_per_frame; }
// PC 0x0045e8a0
float EnemyReverseDT(void) { return en_delta_time.reverse_delta_time; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
