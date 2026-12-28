/* sh4/game/enemy/texture/en_tex_mucus.c: slime, and what is left of a crushed "hil" (leech; hiru in Japanese) */
#include "en_texture.h"

#define MUCUS_TEX_FILE     0xf00af06e                                           /* parts 10 and 11 of enemy_hil.bin */
#define CRUSH_HIL_TEX_FILE 0xf00bf06e

static EnemyTexRectangle crush_hil_tex[5] = {                                   /* 0x2a9364 */
    { 64, 64, 64, 64 }, { 64, 0, 64, 64 }, { 0, 0, 64, 64 }, { 0, 64, 16, 64 }, { 16, 64, 16, 64 }
};

// XBOX 0x000c88d0 PC 0x004c5300
void *EnemyTexMucusTexData(void)
{
    return EnemyTexDataAddress(MUCUS_TEX_FILE, 0);
}

// XBOX 0x000c88e0 PC 0x004c5310
void EnemyTexMucusParameterSet(EnemyTexParameter *ptex)
{
    EnemyTexParameterConstruct(ptex, EN_TEX_ID_MUCUS);
}

// XBOX 0x000c88f0 PC 0x004c5320
void *EnemyTexCrushHilTexData(void)
{
    return EnemyTexDataAddress(CRUSH_HIL_TEX_FILE, 0);
}

/* type: 0 to 4 */
// XBOX 0x000c8900 PC 0x004c5330
void EnemyTexCrushHilParameterSet(EnemyTexParameter *ptex, int type)
{
    EnemyTexParameterConstruct(ptex, EN_TEX_ID_CRUSH_HIL);
    EnemyTexParameterSetSTAndRegionClampByRect(ptex, &crush_hil_tex[type]);
}
