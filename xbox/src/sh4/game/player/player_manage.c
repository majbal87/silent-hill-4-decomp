/* sh4/game/player/player_manage.c: the players' part of a saved game. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x321038, without the three numbers of sh4.h in front of them */
#include "player.h"
#include "player_battle.h"

/* In the prototype too, and there too no function of this file reads it. Probably: in this stage, scene src is replaced by scene cur once the
   event flag is set. */
static struct { int stage; int src; int cur; unsigned int flag; } trans_data[10] = {
    { GAME_STAGE_SUBWAY, SCENE_SB04_TURNSTILES, SCENE_SB20_TURNSTILES_LATE, EVENT_LATTER_HALF },
    { GAME_STAGE_SUBWAY, 25, SCENE_SB20_TURNSTILES_LATE, EVENT_LATTER_HALF },
    { GAME_STAGE_SUBWAY, SCENE_SB04_TURNSTILES, 25, EVENT_SB13_REACHED },
    { GAME_STAGE_SUBWAY, 9, SCENE_SB21_TRAIN_OPEN, EVENT_SB15_BUTTON_PRESSED },
    { GAME_STAGE_SUBWAY, SCENE_SB14_TRAIN, SCENE_SB22_TRAIN_MOVED, EVENT_SB_TRAIN_MOVED },
    { GAME_STAGE_FOREST, 9, SCENE_FR23_BURNT_HOUSE, EVENT_LATTER_HALF },
    { GAME_STAGE_WATER, 41, 42, EVENT_LATTER_HALF },
    { GAME_STAGE_BUILDING, 16, 27, EVENT_LATTER_HALF },
    { GAME_STAGE_BUILDING, 23, 28, EVENT_BD_SCENE_28_OPEN },
    { 0 }
};

// XBOX 0x00131e40 PC 0x00532ff0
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

// XBOX 0x00131f60 PC 0x00533310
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
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
