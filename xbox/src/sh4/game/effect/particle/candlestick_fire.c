/* sh4/game/effect/particle/candlestick_fire.c: the flame of a candle that stands in a scene: a fire (fire.c) that does not move. The candles of
   the forest world have it (ev_forest0_CandleLight_init), and the one in demo 18. The flames of the candles that Henry puts down are in
   player_candle_effect.c. */
#include "game_effect.h"
#include "camera_funcs.h"

/* STAND-IN: nobody uses these two, and they may belong to another file (docs/stand-ins.md). */
static sgVec4 TestPos0 = { METER(1.0f), METER(-0.3f), METER(0.3f), 0.0f };
static sgVec4 TestPos1 = { METER(-0.3f), METER(-0.8f), METER(3.0f), 0.0f };
static FireWork FireWAry[5];                    /* by CandleNo */

/* Lights candle CandleNo (0 to 4) at GenPos. Fire_GenerateInit is called twice, so the candle has twice as many flames as one call gives. All of
   them follow the same FireWork; its pObj is only the last object made. */
// XBOX 0x0003b680 PC 0x00433f40
void CandlestickFire_Generate(int CandleNo, float *GenPos, float FireHeight, float FireWidth, unsigned int DemoFlag)
{
    FireWork *pFW = &FireWAry[CandleNo];

    Fire_GenerateInit(pFW, FireHeight, DemoFlag != 0);
    Fire_GenerateInit(pFW, FireHeight, DemoFlag != 0);
    FIRE_MOVE(pFW, GenPos);
    pFW->BrightRate = 0.6f;
    pFW->MaxPolyWidth = FireWidth;
    pFW->ChgColTime = 0.1f;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
