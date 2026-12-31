/* sh4/sys/sound/sf_sound_data.c: which sound banks a stage and its enemies need. On the PS2 they had to be loaded into the sound chip for each stage.
   Banks ("slots"): 0 system, 1 the stage's sequence, 2 the stage's effects, 3 to 5 enemies; in room 302 3 and 4 hold more effects.

   Here all effects are in one file (sound.xwb), and the only function with an effect is sfSoundDataStageLoad, which reads the stage's sequence.
   The others still walk the tables, but nothing in the program reads the banks' files (data\se_*.bin, which are on the disc), so they find
   nothing to load. */
#include <stdio.h>
#include <string.h>
#include "sys_sound.h"
#include "pc_sound.h"

/* seSlotInfo.stat */
#define SLOT_FREE        0
#define SLOT_USED        1
#define SLOT_REPLACEABLE 2                      /* used, but may be given to another enemy. Nothing sets this one */
/* se_load_step, of sfSoundDataLoadSetEndCheck */
#define SE_LOAD_IDLE  (-1)
#define SE_LOAD_BEGIN 0
#define SE_LOAD_ENTER 1                         /* waits for the files and enters their banks */
#define SE_LOAD_WAIT  2                         /* waits until the banks are loaded */

typedef struct { int data_id; int se_slot; } SE_DATA;           /* a file's number, and its bank: CHANNEL_... in pc_sound.h */
typedef struct { int seq_data_id; int vab_data_id; } seSceneData;
typedef struct {                                /* what is in banks 3 to 5 */
    int stat;                                   /* SLOT_... */
    int en_id;
} seSlotInfo;

/* sd_se_file, stage_se_file, fr_scene_se_data and the last three tables are not used by anything, as in the prototype */
int sd_se_file[1] = { FILE_SE_START };          /* XBOX: the number behind the name is one higher than the PC's, as in ss_sdb_info (sound.c) */
static SE_DATA start_se_data[2] = { { FILE_SE_START, CHANNEL_STAGE }, { 0 } };
static SE_DATA *sd_se_data[1] = { start_se_data };

int stage_se_file[12] = {           /* by stage */
    0, FILE_SE_RL, FILE_SE_SB, FILE_SE_FR, FILE_SE_MZ, FILE_SE_BD, FILE_SE_IE, FILE_SE_HS, FILE_SE_CM, FILE_SE_LS, 0, FILE_SE_ST,
};
static SE_DATA rl_stage_se_data[4] = {
    { ARC(FILE_SE_RL, 0), CHANNEL_STAGE }, { ARC(FILE_SE_RL, 1), CHANNEL_ENEMIES }, { ARC(FILE_SE_RL, 2), CHANNEL_ENEMIES + 1 }, { 0 }
};
static SE_DATA sb_stage_se_data[3] = { { ARC(FILE_SE_SB, 0), CHANNEL_STAGE }, { ARC(FILE_SE_SB, 1), CHANNEL_SEQ }, { 0 } };
static SE_DATA fr_stage_se_data[3] = { { ARC(FILE_SE_FR, 0), CHANNEL_STAGE }, { ARC(FILE_SE_FR, 1), CHANNEL_SEQ }, { 0 } };
static SE_DATA mz_stage_se_data[3] = { { ARC(FILE_SE_MZ, 0), CHANNEL_STAGE }, { ARC(FILE_SE_MZ, 1), CHANNEL_SEQ }, { 0 } };
static SE_DATA bd_stage_se_data[3] = { { ARC(FILE_SE_BD, 0), CHANNEL_STAGE }, { ARC(FILE_SE_BD, 1), CHANNEL_SEQ }, { 0 } };
static SE_DATA ie_stage_se_data[3] = { { ARC(FILE_SE_IE, 0), CHANNEL_STAGE }, { ARC(FILE_SE_IE, 1), CHANNEL_SEQ }, { 0 } };
static SE_DATA hs_stage_se_data[3] = { { ARC(FILE_SE_HS, 0), CHANNEL_STAGE }, { ARC(FILE_SE_HS, 1), CHANNEL_SEQ }, { 0 } };
static SE_DATA cm_stage_se_data[3] = { { ARC(FILE_SE_CM, 0), CHANNEL_STAGE }, { ARC(FILE_SE_CM, 1), CHANNEL_SEQ }, { 0 } };
static SE_DATA ls_stage_se_data[3] = { { ARC(FILE_SE_LS, 0), CHANNEL_STAGE }, { ARC(FILE_SE_LS, 1), CHANNEL_SEQ }, { 0 } };
static SE_DATA gt_stage_se_data[1] = { 0 };
static SE_DATA st_stage_se_data[2] = { { FILE_SE_ST, CHANNEL_STAGE }, { 0 } };
seSceneData fr_scene_se_data[3] = { { 0, FILE_SE_FR }, { 0, 0 }, { -1, -1 } };
static SE_DATA *stage_se_data[13] = {
    0, rl_stage_se_data, sb_stage_se_data, fr_stage_se_data, mz_stage_se_data, bd_stage_se_data, ie_stage_se_data, hs_stage_se_data,
    cm_stage_se_data, ls_stage_se_data, gt_stage_se_data, st_stage_se_data, 0,
};
int enemy_se_data[22] = {           /* by kind of enemy (ENEMY_KIND_...), but the killer has 16 to 19 and the nurse 20; -1 ends the list */
    0, 0, FILE_SE_EN_HILL, FILE_SE_EN_HACHI, FILE_SE_EN_HILL, FILE_SE_EN_KABE,
    FILE_SE_EN_CHAIR, FILE_SE_EN_JINMEN, FILE_SE_EN_TWINS, FILE_SE_EN_HILL, FILE_SE_EN_HYENA, FILE_SE_EN_GHOST,
    FILE_SE_EN_LONGHAIR, FILE_SE_EN_FIREMAN, FILE_SE_EN_BALOON, FILE_SE_EN_SCRATCH, FILE_SE_EN_KILLER, FILE_SE_EN_KILLER,
    FILE_SE_EN_KILLER, FILE_SE_EN_KILLER, FILE_SE_EN_NURSE, -1,
};
int ls_se_data_enemy[21] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1 };
int *se_data_enemy[13] = {          /* by stage */
    0, 0, enemy_se_data, enemy_se_data, enemy_se_data, enemy_se_data, enemy_se_data, enemy_se_data, enemy_se_data, enemy_se_data,
    enemy_se_data, enemy_se_data, 0,
};

static int load_count;
static int se_load_step;
static int enemyID[3];                          /* this and enTotal: the scene's enemies. Nothing sets them, so there are none */
static seSlotInfo se_slot_info[3];
static int se_load_no;
static struct { void *start_addr; void *end_addr; } data_addr_check;            /* never set */
static int enTotal = 0;

/* Would give back the memory into which the banks were read. */
// XBOX 0x00169750 PC 0x0056d720
static void SeDataAddrCheckFreeMemory(void)
{
    void *current_addr;

    if (data_addr_check.end_addr) {
        current_addr = sfMemoryStackAlloc(0);
        if (data_addr_check.end_addr == current_addr && data_addr_check.start_addr != data_addr_check.end_addr)
            sfMemoryStackSaveFree(data_addr_check.start_addr);
        data_addr_check.start_addr = 0;
        data_addr_check.end_addr = 0;
    }
}

/* Starts loading set data_no of sd_se_data. There is only set 0, the title's (common/step.c). */
// XBOX 0x001697a0 PC 0x0056d770
void sfSoundDataLoadSet(int data_no)
{
    if (data_no >= 1) se_load_step = SE_LOAD_IDLE;
    else {
        se_load_step = SE_LOAD_BEGIN;
        se_load_no = data_no;
    }
}

/* Returns 1 when that is done, 0 as long as it goes on. */
// XBOX 0x001697d0 PC 0x0056d7a0
int sfSoundDataLoadSetEndCheck(void)
{
    SE_DATA *se_data;
    int n, slot_no;
    char *data;

    switch (se_load_step) {
    default:
        return 1;

    case SE_LOAD_BEGIN:
        se_load_step++;
        break;

    case SE_LOAD_ENTER:
        if (!sfFileWait(1)) break;

        n = 0;
        for (se_data = sd_se_data[se_load_no]; se_data->data_id; se_data++) {
            slot_no = se_data->se_slot;
            data = sfFileArcGetAddress(se_data->data_id);
            if (data) {
                if (sfIsSoundOn()) sdLoadEntry(slot_no, data);
                n++;
            }
        }
        if (n == 0) {
            se_load_step = SE_LOAD_IDLE;
            return 1;
        }

        if (sfIsSoundOn()) sdLoadStart();
        se_load_step++;
        break;

    case SE_LOAD_WAIT:
        if (!sdLoadCheckStatus()) {
            SeDataAddrCheckFreeMemory();
            se_load_step = SE_LOAD_IDLE;
            return 1;
        }
        break;
    }
    return 0;
}

// XBOX 0x001698a0 PC 0x0056d870
void sfSoundDataStageLoad(void) { pcSoundStageLoad(gamew.stage); }

/* The stage's banks. That of a sequence is loaded if the stage has one (sdChangeStage2TrgNo), and in the last stage, though that has none. */
// XBOX 0x001698b0 PC 0x0056d880
void sfSoundDataStageSet(void)
{
    int stage_no, seq_no, slot_no;
    SE_DATA *se_data;
    char *data;

    memset(se_slot_info, 0, sizeof(se_slot_info));
    load_count = 0;
    stage_no = gamew.stage;
    se_data = stage_se_data[stage_no];
    if (!se_data) return;

    for (; se_data->data_id; se_data++) {
        slot_no = se_data->se_slot;
        data = sfFileArcGetAddress(se_data->data_id);
        if (!data) continue;                    /* always so */

        if (slot_no == CHANNEL_STAGE) {
            if (sfIsSoundOn()) sdLoadEntry(slot_no, data);
            load_count++;
        } else if (slot_no == CHANNEL_SEQ) {
            seq_no = sdChangeStage2TrgNo(stage_no);
            if (seq_no >= 0 || stage_no == GAME_STAGE_3LDK || stage_no == GAME_STAGE_LAST) {
                if (sfIsSoundOn()) sdLoadEntry(slot_no, data);
                load_count++;
            }
        } else if (stage_no == GAME_STAGE_3LDK) {
            if (sfIsSoundOn()) sdLoadEntry(slot_no, data);
            load_count++;
        }
    }
    if (load_count && sfIsSoundOn()) sdLoadStart();
}

static int sfSoundDataEntryEnemy(int slot_no, int id)
{
    void *data;

    if (id == 0) {
        printf("[[[[[ ERROR: Can't find se enemy data id. ]]]]]\n");
        return 0;
    }
    data = sfFileArcGetAddress(id);
    if (!data) {
        printf("[[[[[ ERROR: Can't find se enemy data. ]]]]]\n");
        return 0;
    }
    if (sfIsSoundOn()) sdLoadEntry(slot_no, data);
    return 1;
}

/* Puts the enemies' sounds into banks 3 to 5: first into a free one, else in the place of one that may be replaced. */
// XBOX 0x001699a0 PC 0x0056d960
static void sfSoundDataEntrySceneEnemy(int *en_id, int en_kind_num)
{
    int entry, i, j;

    load_count = 0;
    for (i = 0; i < en_kind_num; i++) {
        if (en_id[i] == 0) continue;

        entry = 0;
        for (j = 0; j < 3; j++) {
            if (se_slot_info[j].stat == SLOT_FREE) {
                if (!sfSoundDataEntryEnemy(CHANNEL_ENEMIES + j, en_id[i])) {
                    se_slot_info[j].stat = SLOT_FREE;
                    se_slot_info[j].en_id = 0;
                } else {
                    entry = 1;
                    se_slot_info[j].stat = SLOT_USED;
                    se_slot_info[j].en_id = en_id[i];
                    load_count++;
                }
                break;
            }
        }
        if (entry) continue;

        for (j = 0; j < 3; j++) {
            if (se_slot_info[j].stat == SLOT_REPLACEABLE) {
                if (!sfSoundDataEntryEnemy(CHANNEL_ENEMIES + j, en_id[i])) {
                    se_slot_info[j].stat = SLOT_FREE;
                    se_slot_info[j].en_id = 0;
                } else {
                    se_slot_info[j].stat = SLOT_USED;
                    se_slot_info[j].en_id = en_id[i];
                    load_count++;
                }
                break;
            }
        }
    }
    if (load_count && sfIsSoundOn()) sdLoadStart();
}

/* On the PS2 it finds the scene's enemies and loads their sounds. Empty here: GameAnotherWorldLoading still calls it (at 0xf2e40, the empty
   function that all empty ones share). */
// XBOX 0x00172250 PC 0x00401000
void sfSoundDataLoadSceneData(void) {}

// XBOX 0x00169af0 PC 0x0056dab0
void sfSoundDataSetSceneData(void) { sfSoundDataEntrySceneEnemy(enemyID, enTotal); }

/* Returns 1 when what sfSoundDataStageSet or sfSoundDataSetSceneData began is loaded; here always. */
// XBOX 0x00169b10 PC 0x0056dad0
int sfSoundDataSetEndCheck(void)
{
    if (load_count == 0) {
        SeDataAddrCheckFreeMemory();
        return 1;
    } else if (sdLoadCheckStatus() == 0) {
        SeDataAddrCheckFreeMemory();
        return 1;
    }
    return 0;
}

/* ORDER, STAND-IN: nothing uses it, and what stood here (0xf88ab8; 13cdc2c is the PC's place) is not known. */
static int unused_13cdc2c[4] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
