/* sh4/game/player/battle/pl_weaponadj.c: corrections for the boxes with which weapons hit. Each weapon's box comes with its model; the numbers here
   move it and stretch it, one row for each weapon. The rows of the guns, the spray and the stun gun are not used. */
#define NO_PC_FLOATS            /* see sh4.h. The Xbox program has no copy of the three numbers in front of this file's variables */
#include "player_battle.h"

/* Henry's weapons, from ITEM_HANDGUN on */
#define WEAPON_MAX (ITEM_CHAIN_SAW - ITEM_HANDGUN + 1)
sgVec4 pl_weapon_hit_offsets[WEAPON_MAX] = {
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* ITEM_HANDGUN */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* ITEM_REVOLVER */
    { 0.0f, -3.0f, 18.0f, 0.0f },           /* ITEM_IRON_PIPE */
    { 1.5f, 0.0f, 13.0f, 0.0f },            /* ITEM_CUTTER_KNIFE */
    { 0.0f, 0.0f, 5.0f, 0.0f },             /* ITEM_METAL_BAT */
    { -11.5f, -6.5f, 2.5f, 0.0f },          /* ITEM_DRIVER */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* ITEM_DRIVER_BROKEN */
    { -4.0f, -6.5f, 4.5f, 0.0f },           /* ITEM_SPOON */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* ITEM_SPOON_BROKEN */
    { -4.0f, -6.5f, 4.5f, 0.0f },           /* ITEM_MID_MASHY */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* ITEM_MID_MASHY_BROKEN */
    { -4.0f, -6.5f, 4.5f, 0.0f },           /* ITEM_MASHY_IRON */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* ITEM_MASHY_IRON_BROKEN */
    { -4.0f, -6.5f, 4.5f, 0.0f },           /* ITEM_MASHY */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* ITEM_MASHY_BROKEN */
    { -4.0f, -6.5f, 4.5f, 0.0f },           /* ITEM_SPADE_MASHY */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* ITEM_SPADE_MASHY_BROKEN */
    { -4.0f, -6.5f, 4.5f, 0.0f },           /* ITEM_MASHY_NIBLICK */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* ITEM_MASHY_NIBLICK_BROKEN */
    { -4.0f, -6.5f, 4.5f, 0.0f },           /* ITEM_PITCHER */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* ITEM_PITCHER_BROKEN */
    { -4.0f, -6.5f, 4.5f, 0.0f },           /* ITEM_NIBLICK */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* ITEM_NIBLICK_BROKEN */
    { -4.0f, -6.5f, 4.5f, 0.0f },           /* ITEM_PITCHING_WEDGE */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* ITEM_PITCHING_WEDGE_BROKEN */
    { -4.0f, -6.5f, 4.5f, 0.0f },           /* ITEM_SAND_WEDGE */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* ITEM_SAND_WEDGE_BROKEN */
    { -4.0f, -6.5f, 4.5f, 0.0f },           /* ITEM_PUTTER */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* ITEM_PUTTER_BROKEN */
    { 0.0f, 0.0f, 20.0f, 0.0f },            /* ITEM_WINE_BOTTLE */
    { 0.0f, 0.0f, 24.5f, 0.0f },            /* ITEM_WINE_BOTTLE_BROKEN */
    { 0.0f, -1.5f, 38.5f, 0.0f },           /* ITEM_SCOOP */
    { 0.0f, 0.0f, 28.0f, 0.0f },            /* ITEM_RUSTY_HATCHET */
    { 0.0f, 0.0f, 49.5f, 0.0f },            /* ITEM_PICK_OF_DESPAIR */
    { 9.5f, 0.0f, 31.5f, 0.0f },            /* ITEM_STUN_GUN */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* ITEM_SPRAY */
    { 0.0f, 0.0f, 2.5f, 0.0f },             /* ITEM_CLUB */
    { 5.0f, 1.5f, 48.0f, 0.0f },            /* ITEM_CHAIN_SAW */
};
sgVec4 pl_weapon_hit_scales[WEAPON_MAX] = {
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* ITEM_HANDGUN */
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* ITEM_REVOLVER */
    { 1.96f, 1.37f, 1.0f, 1.0f },           /* ITEM_IRON_PIPE */
    { 1.15f, 2.26f, 0.4f, 1.0f },           /* ITEM_CUTTER_KNIFE */
    { 1.54f, 1.6f, 1.14f, 1.0f },           /* ITEM_METAL_BAT */
    { 1.36f, 2.05f, 1.1f, 1.0f },           /* ITEM_DRIVER */
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* ITEM_DRIVER_BROKEN */
    { 1.27f, 2.0f, 1.0f, 1.0f },            /* ITEM_SPOON */
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* ITEM_SPOON_BROKEN */
    { 1.27f, 2.0f, 1.0f, 1.0f },            /* ITEM_MID_MASHY */
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* ITEM_MID_MASHY_BROKEN */
    { 1.27f, 2.0f, 1.0f, 1.0f },            /* ITEM_MASHY_IRON */
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* ITEM_MASHY_IRON_BROKEN */
    { 1.27f, 2.0f, 1.0f, 1.0f },            /* ITEM_MASHY */
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* ITEM_MASHY_BROKEN */
    { 1.27f, 2.0f, 1.0f, 1.0f },            /* ITEM_SPADE_MASHY */
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* ITEM_SPADE_MASHY_BROKEN */
    { 1.27f, 2.0f, 1.0f, 1.0f },            /* ITEM_MASHY_NIBLICK */
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* ITEM_MASHY_NIBLICK_BROKEN */
    { 1.27f, 2.0f, 1.0f, 1.0f },            /* ITEM_PITCHER */
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* ITEM_PITCHER_BROKEN */
    { 1.27f, 2.0f, 1.0f, 1.0f },            /* ITEM_NIBLICK */
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* ITEM_NIBLICK_BROKEN */
    { 1.27f, 2.0f, 1.0f, 1.0f },            /* ITEM_PITCHING_WEDGE */
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* ITEM_PITCHING_WEDGE_BROKEN */
    { 1.27f, 2.0f, 1.0f, 1.0f },            /* ITEM_SAND_WEDGE */
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* ITEM_SAND_WEDGE_BROKEN */
    { 1.27f, 2.0f, 1.0f, 1.0f },            /* ITEM_PUTTER */
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* ITEM_PUTTER_BROKEN */
    { 2.14f, 2.14f, 0.93f, 1.0f },          /* ITEM_WINE_BOTTLE */
    { 2.43f, 2.57f, 1.0f, 1.0f },           /* ITEM_WINE_BOTTLE_BROKEN */
    { 1.33f, 4.14f, 1.0f, 1.0f },           /* ITEM_SCOOP */
    { 1.23f, 2.72f, 0.96f, 1.0f },          /* ITEM_RUSTY_HATCHET */
    { 1.06f, 2.03f, 0.77f, 1.0f },          /* ITEM_PICK_OF_DESPAIR */
    { 0.85f, 2.14f, 1.33f, 1.0f },          /* ITEM_STUN_GUN */
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* ITEM_SPRAY */
    { 2.46f, 1.77f, 1.0f, 1.0f },           /* ITEM_CLUB */
    { 1.11f, 1.21f, 0.86f, 1.0f },          /* ITEM_CHAIN_SAW */
};
/* Eileen's weapons */
sgVec4 eil_weapon_hit_offsets[EIL_ARMS_MAX] = {
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* EIL_ARMS_NONE */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* EIL_ARMS_HANDBAG */
    { 0.0f, 7.0f, -14.5f, 0.0f },           /* EIL_ARMS_CLUB */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* EIL_ARMS_ROD */
    { -17.5f, 0.0f, 0.0f, 0.0f },           /* EIL_ARMS_CHAIN */
    { 0.0f, 0.0f, 0.0f, 0.0f },             /* EIL_ARMS_GUN */
};
sgVec4 eil_weapon_hit_scales[EIL_ARMS_MAX] = {
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* EIL_ARMS_NONE */
    { 1.17f, 2.32f, 1.15f, 1.0f },          /* EIL_ARMS_HANDBAG */
    { 1.46f, 1.38f, 1.0f, 1.0f },           /* EIL_ARMS_CLUB */
    { 1.77f, 1.7f, 1.12f, 1.0f },           /* EIL_ARMS_ROD */
    { 1.45f, 2.3f, 2.88f, 1.0f },           /* EIL_ARMS_CHAIN */
    { 1.0f, 1.0f, 1.0f, 1.0f },             /* EIL_ARMS_GUN */
};

// XBOX 0x001362f0 PC 0x00537870
void PlWeaponAdjustHit(sfCldObject *cld_object, GameItem weapon_type)
{
    int wep_index;
    sfCldPart *cld_part;
    sgOBB *obb;

    if (weapon_type < ITEM_HANDGUN || weapon_type > ITEM_CHAIN_SAW) return;
    cld_part = sfCldObjectPart(cld_object, 0);
    if (!cld_part) return;
    if (sfCldPartType(cld_part) != SF_CLD_TYPE_OBB) return;
    obb = &cld_part->local_hit.obb;
    wep_index = weapon_type - ITEM_HANDGUN;
    sgVector3Add(obb->mat[3], obb->mat[3], pl_weapon_hit_offsets[wep_index]);
    sgVector3Mul(obb->half_w, obb->half_w, pl_weapon_hit_scales[wep_index]);
}

// XBOX 0x00136360 PC 0x005378e0
void PlWeaponAdjustHitEileenArms(sfCldObject *cld_object, EileenArmsTypeNo weapon_type)
{
    int wep_index;
    sfCldPart *cld_part;
    sgOBB *obb;

    if (weapon_type < EIL_ARMS_HANDBAG || weapon_type > EIL_ARMS_CHAIN) return;
    cld_part = sfCldObjectPart(cld_object, 0);
    if (!cld_part) return;
    if (sfCldPartType(cld_part) != SF_CLD_TYPE_OBB) return;
    obb = &cld_part->local_hit.obb;
    wep_index = weapon_type;
    sgVector3Add(obb->mat[3], obb->mat[3], eil_weapon_hit_offsets[wep_index]);
    sgVector3Mul(obb->half_w, obb->half_w, eil_weapon_hit_scales[wep_index]);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
