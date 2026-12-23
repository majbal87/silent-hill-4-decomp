/* sh4/game/player/player_manage.c: the players' part of a saved game. */
#include "player.h"
#include "player_battle.h"

/* In the prototype too, and there too no function of this file reads it. Probably: in this stage, scene src is replaced by scene cur once the
   event flag is set. */
static struct { int stage; int src; int cur; unsigned int flag; } trans_data[10] = {
    { GAME_STAGE_SUBWAY, 4, 20, 0x46a }, { GAME_STAGE_SUBWAY, 25, 20, 0x46a }, { GAME_STAGE_SUBWAY, 4, 25, 0x13a }, { GAME_STAGE_SUBWAY, 9, 21, 0x137 },
    { GAME_STAGE_SUBWAY, 14, 22, 0x150 }, { GAME_STAGE_FOREST, 9, 23, 0x46a }, { GAME_STAGE_WATER, 41, 42, 0x46a },
    { GAME_STAGE_BUILDING, 16, 27, 0x46a }, { GAME_STAGE_BUILDING, 23, 28, 0x3b9 }, { 0 }
};

// PC 0x00532ff0
void PlayerManageRestoreData(PlayerSaveData *load_data)
{
    int i;
    PlayerSaveParam *param;

    sgQzero(playerw, sizeof(playerw));
    param = load_data->params;
    for (i = 0; i < PLAYER_MAX; i++) {
        playerw[i].num = i;
        playerw[i].type = i;
        playerw[i].life = param->life;
        playerw[i].str = param->str;
        playerw[i].def = param->def;
        playerw[i].life_max = param->life_max;
        playerw[i].str_max = param->str_max;
        playerw[i].def_max = param->def_max;
        sgVectorCopy(playerw[i].pos, param->pos);
        sgVectorCopy(playerw[i].v_pos, param->pos);
        sgVectorCopy(playerw[i].pos_bak, param->pos);
        sgVectorCopy(playerw[i].prev_pos, param->pos);
        sgVectorCopy(playerw[i].rot, param->rot);
        sgVectorCopy(playerw[i].v_rot, param->rot);
        sgVectorCopy(playerw[i].rot_bak, param->rot);
        sgVectorCopy(playerw[i].prev_rot, param->rot);
        param++;
    }
    playerw[0].pos_f = 1;
    PlayerSwordRestoreData(load_data->finish_data);
    PlayerBattleHolyRestoreData(load_data->holy_data);
    playerw[0].wp_last = load_data->add_data.wp_last;
    PlayerCurseStepSet(load_data->add_data.curse_step);
    PlayerSetType(PLAYER_HENRY);
}

// PC 0x00533310
void PlayerManageMakeData(PlayerSaveData *save_data)
{
    int i;
    PlayerSaveParam *param = save_data->params;

    for (i = 0; i < PLAYER_MAX; i++) {
        param->life = playerw[i].life;
        param->str = playerw[i].str;
        param->def = playerw[i].def;
        param->life_max = playerw[i].life_max;
        param->str_max = playerw[i].str_max;
        param->def_max = playerw[i].def_max;
        sgVectorCopy(param->pos, playerw[i].pos);
        sgVectorCopy(param->rot, playerw[i].rot);
        param++;
    }
    PlayerSwordMakeData(save_data->finish_data);
    PlayerBattleHolyMakeData(save_data->holy_data);
    save_data->add_data.wp_last = playerw[0].wp_last;
    save_data->add_data.curse_step = PlayerCurseStepGet();
}
