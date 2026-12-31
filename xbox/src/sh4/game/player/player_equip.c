/* sh4/game/player/player_equip.c: Henry's model has several right and left hands (open, holding a pipe, holding a gun ...); one of
   each is shown. */
#include "player.h"
#include "player_battle.h"

// PC 0x005309b0. The Xbox program has it only inside PlayerEquipHandModelSet, its one caller.
void PlayerEquipHandModelAllReset(int player_type)
{
    sgTEModel *model = &playerw[player_type].obj->model_work;
    int i;
    for (i = HAND_R_EMPTY; i < HAND_PART_END; i++) sgTEModelSetPartHide(model, i);
}

static __inline void PlayerEquipHandModelSetOne(int player_type, int num) { sgTEModelSetPartUnHide(&playerw[player_type].obj->model_work, num); }

/* mode HAND_MODEL_WEAPON: the hands that fit his weapon, by whether it is raised; else empty hands. player_type only says whose battle_stat is
   asked: the hands are always Henry's. */
// XBOX 0x0012ffb0 PC 0x005309f0
void PlayerEquipHandModelSet(int player_type, int mode)
{
    _PLAYER_WORK *p = &playerw[player_type];
    int equip[4];                               /* the pair for walking, the pair for fighting: HAND_L_..., HAND_R_... */

    PlayerEquipHandModelAllReset(PLAYER_HENRY);
    switch (mode) {
    case HAND_MODEL_WEAPON:
        PlayerWeaponGetEquipNum(PLAYER_HENRY, equip);
        if (p->battle_stat > PB_STAT_START && p->battle_stat < PB_STAT_FIGHT_END) {
            PlayerEquipHandModelSetOne(PLAYER_HENRY, equip[2]);
            PlayerEquipHandModelSetOne(PLAYER_HENRY, equip[3]);
        } else {
            PlayerEquipHandModelSetOne(PLAYER_HENRY, equip[0]);
            PlayerEquipHandModelSetOne(PLAYER_HENRY, equip[1]);
        }
        break;
    default:
        PlayerEquipHandModelSetOne(PLAYER_HENRY, HAND_R_EMPTY);
        PlayerEquipHandModelSetOne(PLAYER_HENRY, HAND_L_EMPTY);
        break;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
