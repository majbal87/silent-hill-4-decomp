/* sh4/game/gamemain/battle/battle_damage_type.c: what kind of attack a BattleAttackKind is */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "game_battle.h"

// XBOX 0x00100270 PC 0x004fdf40
BattleDamageType BattleDamageTypeGet(BattleAttackKind kind)
{
    if (kind < 0 || kind >= BAK_MAX_NUMBER) return BDT_OTHER;
    return battle_damage_type[kind];
}

// XBOX 0x00100290 PC 0x004fdf60
int BattleHitTypeGet(BattleAttackKind kind)
{
    if (kind < 0 || kind >= BAK_MAX_NUMBER) return BDT_OTHER;
    return battle_hit_type[kind];
}

// XBOX 0x001002b0 PC 0x004fdf80
BattleAttackAttribute BattleAttackAttributeGet(BattleAttackKind kind)
{
    if (kind < 0 || kind >= BAK_MAX_NUMBER) return BAA_UNDEFINED;
    return battle_attack_attribute[kind];
}

// XBOX 0x001002d0 PC 0x004fdfa0
int BattleAttackStrength(BattleAttackKind kind)
{
    int r = 2;

    switch (BattleDamageTypeGet(kind)) {
    case BDT_GUN:
    case BDT_PIPE:
    case BDT_BAT:
    case BDT_CLUB:
    case BDT_CUTTER:
    case BDT_BOTTLE:
    case BDT_SCOOP:
    case BDT_HATCHET:
    case BDT_PICK:
    case BDT_CHAINSAW:
    case BDT_SMALL:
        r = 0;
        break;
    case BDT_REVOLVER:
    case BDT_PIPE_ST:
    case BDT_BAT_ST:
    case BDT_CLUB_ST:
    case BDT_CUTTER_ST:
    case BDT_BOTTLE_ST:
    case BDT_SCOOP_ST:
    case BDT_HATCHET_ST:
    case BDT_PICK_ST:
    case BDT_CHAINSAW_ST:
        r = 1;
        break;
    }
    return r;
}

// XBOX 0x00100330 PC 0x004fe000
int BattleAttackIsExorcism(BattleAttackKind kind)
{
    int r = 0;

    switch (BattleAttackAttributeGet(kind)) {
    case BAA_EXORCISM:
    case BAA_EXORCISM_SHOOT:
        r = 1;
        break;
    }
    return r;
}

// XBOX 0x00100360 PC 0x004fe030
int BattleAttackIsShoot(BattleAttackKind kind)
{
    int r = 0;

    switch (BattleAttackAttributeGet(kind)) {
    case BAA_SHOOT:
    case BAA_EXORCISM_SHOOT:
        r = 1;
        break;
    }
    return r;
}

// XBOX 0x00100390 PC 0x004fe060
int BattleAttackIsContinuiously(BattleAttackKind kind)
{
    int r = 0;

    switch (kind) {
    case BAK_PLAYER_CHAINSAW:
    case BAK_PLAYER_CHAINSAW_ST:
    case BAK_KILLER_CHAINSAW_STAB:
    case BAK_KILLER_CHAINSAW_SHAKE:
        r = 1;
        break;
    }
    return r;
}

// XBOX 0x00100400 PC 0x004fe0d0
int BattleAttackIsFinish(BattleAttackKind kind)
{
    return BattleAttackAttributeGet(kind) == BAA_FINISH;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
