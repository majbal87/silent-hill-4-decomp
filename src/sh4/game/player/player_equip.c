/* sh4/game/player/player_equip.c: Henry's model has several right and left hands (open, holding a pipe, holding a gun ...); one of
   each is shown. */
#include "player.h"
#include "player_battle.h"

// PC 0x005309b0
void PlayerEquipHandModelAllReset(int player_type)
{
    sgTEModel *model = &playerw[player_type].obj->model_work;
    int i;
    for (i = 1; i < 8; i++) sgTEModelSetPartHide(model, i);
}

static __inline void PlayerEquipHandModelSetOne(int player_type, int num) { sgTEModelSetPartUnHide(&playerw[player_type].obj->model_work, num); }

/* mode 1: the hands that fit his weapon, by whether it is raised; else empty hands. player_type only says whose battle_stat is asked: the hands are
   always Henry's. */
// PC 0x005309f0
void PlayerEquipHandModelSet(int player_type, int mode)
{
    _PLAYER_WORK *p = &playerw[player_type];
    int equip[4];                               /* the pair for walking, the pair for fighting; parts 1 to 7 of the model */

    PlayerEquipHandModelAllReset(PLAYER_HENRY);
    switch (mode) {
    case 1:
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
        PlayerEquipHandModelSetOne(PLAYER_HENRY, 1);
        PlayerEquipHandModelSetOne(PLAYER_HENRY, 6);
        break;
    }
}
