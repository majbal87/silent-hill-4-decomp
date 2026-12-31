/* sh4/game/gamemain/battle/battle_damage.c: how much an attack hurts */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "game_battle.h"

// XBOX 0x00100210 PC 0x004fdf00
float BattleGetDamage(BattleAttackKind kind)
{
    float damage = 0.0f;
    if (kind >= BAK_PLAYER_TABLE_START && kind < BAK_MAX_NUMBER) damage = battle_weapon_table[kind].damage;
    return damage;
}

// XBOX 0x00100240 PC 0x004fdf20
float BattleGetShock(BattleAttackKind kind)
{
    float shock = 0.0f;
    if (kind >= BAK_PLAYER_TABLE_START && kind < BAK_MAX_NUMBER) shock = battle_weapon_table[kind].shock;
    return shock;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
