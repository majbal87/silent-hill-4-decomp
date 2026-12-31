/* sh4/game/eileen/eileen_save.c: what is kept of Eileen from scene to scene, and in a saved game */
#define NO_PC_FLOATS                    /* XBOX: of the files eileen_save.c, en_ai.c the Xbox program has the three numbers of sh4.h for 1 only.
                                           Which ones cannot be told from the program; that en_ai.c has them is a guess */
#include "eileen.h"

static int global_target_status;                /* 0xbe5190. ORDER: declared before first_global_target, though it lies behind it */
static EileenSaveData eil_save_data;            /* 0xbe5128 */
static sgVec4 first_global_target;              /* 0xbe5180; not in the saved game */

// XBOX 0x00053650 PC 0x0044d660
static void EileenSaveDataCopy(EileenSaveData *data, EileenSaveData *from_data)
{
    sgQzero(data, sizeof(EileenSaveData));
    sgVectorCopy(data->position, from_data->position);
    sgVectorCopy(data->rotation, from_data->rotation);
    data->cursed_ratio = from_data->cursed_ratio;
    data->total_damage = from_data->total_damage;
    data->arms_type = from_data->arms_type;
    data->stay_stage = from_data->stay_stage;
    data->stay_scene = from_data->stay_scene;
    data->status = from_data->status;
    data->cynthia_status = from_data->cynthia_status;
    data->left_with_enemy_status = from_data->left_with_enemy_status;
    data->left_with_enemy_count = from_data->left_with_enemy_count;
    data->scene_change_count = from_data->scene_change_count;
    data->scene_change_with_eileen_count = from_data->scene_change_with_eileen_count;
    data->down_count = from_data->down_count;
    data->henry_atk_count = from_data->henry_atk_count;
    data->eileen_play_time = from_data->eileen_play_time;
    data->with_henry_eileen_play_time = from_data->with_henry_eileen_play_time;
    memcpy(data->flags, from_data->flags, sizeof(data->flags));
}

/* a new game */
// XBOX 0x00053710 PC 0x0044d720
void EileenSaveDataInitAll(void)
{
    EileenSaveData *data = &eil_save_data;

    sgQzero(data, sizeof(EileenSaveData));
    sgVectorCopy(data->position, sg_vector_unit_w);
    sgVectorCopy(data->rotation, sg_vector_unit_w);
    data->stay_stage = gamew.stage;
    data->stay_scene = gamew.scene;
    global_target_status = EIL_GLOBAL_NONE;
}

/* she comes into the game: what she has suffered and said stays */
// XBOX 0x00053760 PC 0x0044d7b0
void EileenSaveDataInit(void)
{
    EileenSaveData *data = &eil_save_data;

    sgVectorCopy(data->position, sg_vector_unit_w);
    sgVectorCopy(data->rotation, sg_vector_unit_w);
    data->stay_stage = gamew.stage;
    data->stay_scene = gamew.scene;
    data->status = EILEEN_STATUS_NONE;
    data->cynthia_status = 0;                   /* CYNTHIA_STATUS_NONE */
    data->left_with_enemy_status = EIL_DANGER_NONE;
    global_target_status = EIL_GLOBAL_NONE;
}

// XBOX 0x000537b0 PC 0x0044d840
EileenSaveData *EileenSaveDataGet(void)
{
    return &eil_save_data;
}

/* these two for the saved game */
// XBOX 0x000537c0 PC 0x0044d850
void EileenSaveDataUpdate(EileenSaveData *data)
{
    EileenSaveDataCopy(data, &eil_save_data);
    data->status = gamew.eileen_status;
    data->cynthia_status = gamew.cynthia_status;
}

// XBOX 0x000537f0 PC 0x0044d880
void EileenSaveDataRestore(EileenSaveData *data)
{
    EileenSaveDataCopy(&eil_save_data, data);
    gamew.eileen_status = data->status;
    gamew.cynthia_status = data->cynthia_status;
}

/* these two when a scene begins and ends */
// XBOX 0x00053820 PC 0x0044d8b0
void EileenSaveDataToWork(EileenWork *eil)
{
    EileenSaveData *eil_save = &eil_save_data;
    sfCharacter *chara;
    sgVec4 start_position, start_rotation;

    if (!eil) return;
    sgVectorCopy(start_position, eil_save->position);
    sgVectorCopy(start_rotation, eil_save->rotation);
    eil->stage_no = eil_save->stay_stage;
    eil->scene_no = eil_save->stay_scene;
    eil->weapon_type = eil_save->arms_type;
    chara = eil->chara;
    sfCharacterSetTrans(chara, start_position);
    sfCharacterSetRot(chara, start_rotation);
    eil->eileen_play_time = eil_save->eileen_play_time;
    eil->with_henry_eileen_play_time = eil_save->with_henry_eileen_play_time;
    eil->total_damage = eil_save->total_damage;
    eil->curse_value = eil_save->cursed_ratio;
    eil->down_count = eil_save->down_count;
    eil->henry_atk_count = eil_save->henry_atk_count;
    eil->global_target_status = global_target_status;
    sgVectorCopy(eil->first_global_target, first_global_target);
}

// XBOX 0x00053910 PC 0x0044d9e0
void EileenSaveDataFromWork(EileenWork *eil)
{
    EileenSaveData *eil_save = &eil_save_data;
    sfCharacter *chara;
    sgVec4 q;

    if (!eil) return;
    eil_save->stay_stage = gamew.stage;
    chara = eil->chara;
    if (chara) {
        sgVectorCopy(q, sfCharacterRot(chara));
        sgVectorCopy(eil_save->rotation, q);
    }
    if (!eil->out_of_scene) {
        eil_save->stay_scene = gamew.scene;
        sgVectorCopy(eil_save->position, eil->local_pos);
    } else {
        sgVec4 gl_pos, offset;

        eil_save->stay_scene = eil->scene_no;
        EilGetGlobalPos(eil, gl_pos);
        GameGetSceneOffset(offset, gamew.stage, eil_save->stay_scene);
        sgVector3Sub(eil_save->position, gl_pos, offset);
    }
    eil_save->arms_type = eil->weapon_type;
    eil_save->eileen_play_time = eil->eileen_play_time;
    eil_save->with_henry_eileen_play_time = eil->with_henry_eileen_play_time;
    eil_save->total_damage = eil->total_damage;
    eil_save->cursed_ratio = eil->curse_value;
    eil_save->down_count = eil->down_count;
    eil_save->henry_atk_count = eil->henry_atk_count;
    sgVectorCopy(first_global_target, eil->first_global_target);
    global_target_status = eil->global_target_status;
}

// XBOX 0x00053a40 PC 0x0044db70
void *EileenSaveDataFlags(void)
{
    return eil_save_data.flags;
}

/* 1: a point is known from which she can set out after Henry */
// XBOX 0x00053a50 PC 0x0044db80
int EileenSaveGlobalPathEnable(void)
{
    return global_target_status != EIL_GLOBAL_NONE;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
