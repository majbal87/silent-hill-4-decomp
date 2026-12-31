/* sh4/game/gamemain/save_data.c: what goes into a saved game, and into the system data that is kept apart from the games: gathering it, giving it
   back, and the code both are written in: every byte combined (xor) with one of three keys that change as they go. */
#include "player.h"
#include "enemy.h"
#include "sys_storage_mc.h"
#include "game_misc.h"
#include "game_event.h"
#include "game_misc_map.h"

typedef struct {                                /* a saved game. The places of the parts are kept in it, so that they may move */
    int size;                                   /* 00 */
    unsigned int played;                        /* 04 */
    int last;                                   /* 08 not used */
    int level;                                  /* 0c */
    short ending;                               /* 10 */
    short dress;                                /* 12 */
    int stage;                                  /* 14 */
    int scene;                                  /* 18 */
    char dress_ava;                             /* 1c */
    char cyn_ava;                               /* 1d */
    unsigned short hi_score;                    /* 1e */
    unsigned int continue_count;                /* 20 */
    int killed_enemy;                           /* 24 */
    unsigned int l_key;                         /* 28 */
    int offset_event_flag;                      /* 2c */
    int offset_game_item;
    int offset_enemy_data;
    int offset_putitem_disable_data;
    int offset_enforce_item_data;
    int offset_player_data;
    int offset_eileen_data;
    int offset_mz_rot_info;
    int offset_map_flag_data;
    int offset_phenom_data;
    int offset_hospital_door_data;
    int offset_hr3ldk_another_data;
    int offset_dummy_02;                        /* 5c */
    int offset_dummy_03;
    int offset_dummy_04;
    int offset_dummy_05;
    int offset_dummy_06;
    int offset_dummy_07;
    int offset_dummy_08;
    int offset_dummy_09;                        /* 78 */
    __declspec(align(16)) EventFlag event_flag;                         /* 0080 */
    __declspec(align(16)) GameItemData game_item;                       /* 01c0 */
    __declspec(align(16)) EnemyManageData enemy_data;                   /* 06e0 */
    __declspec(align(16)) _PutItemDisableData putitem_disable_data;     /* 2270 */
    __declspec(align(16)) _EnforceItemData enforce_item_data;           /* 36c0 */
    __declspec(align(16)) PlayerSaveData player_data;                   /* 46c0 */
    __declspec(align(16)) unsigned char eileen_data[0x60];              /* 5170 an EileenSaveData (eileen.h) */
    __declspec(align(16)) MzStageRotInfo mz_rot_info;                   /* 51d0 */
    __declspec(align(16)) unsigned char map_flag_data[0x5f0];           /* 51e0 a MapFlag, 0x5e6 bytes (misc_map.c) */
    __declspec(align(16)) unsigned char phenom_data[0x230];             /* 57d0 a PhenomSave (game_room.h) */
    __declspec(align(16)) unsigned char hospital_door_data[0x20];       /* 5a00 an Hs32RoomData, 0x16 bytes (gamemain.h) */
    __declspec(align(16)) unsigned char hr3ldk_another_data[0x10];      /* 5a20 an _Hr3ldkAnotherData, 4 bytes (game_event.h) */
} SaveData;
typedef char SaveData_size_check[sizeof(SaveData) == SAVE_DATA_SIZE ? 1 : -1];
#define SAVE_OFFSET(part) ((char *)&save_data.part - (char *)&save_data)
#define SAVE_PART(part) ((void *)((char *)&save_data + save_data.offset_##part))

static __declspec(align(16)) CommonSaveData common_save_data[2];      /* one for each memory card; the PC uses the first */
static void *coded_work;                        /* the data as it is in the file */
static __declspec(align(16)) SaveData save_data;
static sgVec4 saved_pos[2] = { 0 }, saved_rot[2] = { 0 };       /* PC only, names ours: see pcRestoreSavedPlace */

// PC 0x004fbce0
CommonSaveData *GetCommonSaveDataAddress(int port) { return &common_save_data[port]; }

/* the linker made the two one */
// PC 0x004fbd00
void *GetCodedCommonSaveDataAddress(void) { return coded_work; }
// PC 0x004fbd00
void *GetCodedSaveDataAddress(void) { return coded_work; }

// PC 0x004fbd10
void AllocateCodedSaveData(void) { coded_work = sfMemoryStackAlloc(sizeof(SaveData)); }

// PC 0x004fbd30
void FreeCodedSaveData(void)
{
    sfMemoryStackSaveFree(coded_work);
    coded_work = 0;
}

/* The same for writing and reading. The key itself, which is among the data, becomes unreadable: whoever writes must put it back into dest. */
// PC 0x004fbd50
void mem_card_code(unsigned char *dest, unsigned char *src, int size, unsigned int key)
{
    unsigned char c;
    unsigned char u;
    unsigned char dk;
    unsigned char ukey[3];
    unsigned char *uptr;
    int cnt;

    dk = key >> 24;
    ukey[0] = (key & 0xff0000) >> 16;
    ukey[1] = (key & 0xff00) >> 8;
    ukey[2] = key & 0xff;
    cnt = 0;
    uptr = ukey;
    do {
        c = *src++;
        u = *uptr;
        c ^= u;
        *dest++ = c;
        u += dk;
        *uptr++ = u;
        cnt++;
        if (cnt == 3) {
            cnt = 0;
            uptr = ukey;
        }
        size--;
    } while (size != 0);
}

static unsigned int mem_card_make_key(void)
{
    unsigned int key;
    unsigned int c;

    key = sgMathRandI() & 0xffffff;
    c = sgMathRandI() % 240 + 8;
    key += c << 24;
    return key;
}

// PC 0x004fbdc0
void EncodeCommonSaveData(int port)
{
    unsigned int c_key;
    CommonSaveData *ptr = coded_work;

    c_key = mem_card_make_key();
    common_save_data[port].c_key = c_key;
    mem_card_code((unsigned char *)ptr, (unsigned char *)&common_save_data[port], sizeof(CommonSaveData), c_key);
    ptr->c_key = c_key;
}

// PC 0x004fbe40
void EncodeSaveData(void)
{
    unsigned int l_key;
    SaveData *ptr = coded_work;

    l_key = mem_card_make_key();
    save_data.l_key = l_key;
    mem_card_code((unsigned char *)ptr, (unsigned char *)&save_data, sizeof(SaveData), l_key);
    ptr->l_key = l_key;
}

// PC 0x004fbeb0
void DecodeCommonSaveData(int port)
{
    CommonSaveData *ptr = coded_work;
    mem_card_code((unsigned char *)&common_save_data[port], (unsigned char *)ptr, sizeof(CommonSaveData), ptr->c_key);
}

/* system data in place; PC only */
// PC 0x004fbee0
void pcDecodeCommonSaveData(CommonSaveData *data, int size)
{
    CommonSaveData tmp;
    if (size == sizeof(CommonSaveData)) {
        mem_card_code((unsigned char *)&tmp, (unsigned char *)data, sizeof(CommonSaveData), data->c_key);
        *data = tmp;
    }
}

// PC 0x004fbf50
void pcEncodeCommonSaveData(CommonSaveData *data, int size)
{
    CommonSaveData tmp;
    unsigned int c_key;

    if (size == sizeof(CommonSaveData)) {
        c_key = mem_card_make_key();
        data->c_key = c_key;
        mem_card_code((unsigned char *)&tmp, (unsigned char *)data, sizeof(CommonSaveData), c_key);
        tmp.c_key = c_key;
        *data = tmp;
    }
}

// PC 0x004fc000
void DecodeSaveData(void)
{
    SaveData *ptr = coded_work;
    mem_card_code((unsigned char *)&save_data, (unsigned char *)ptr, sizeof(SaveData), ptr->l_key);
}

/* the players' places as RestoreSaveData left them: starting the stage moves the players, this would put them back. Never happens:
   nothing sets pcSavedPlaceWaits */
// PC 0x004fc020
void pcRestoreSavedPlace(void)
{
    sgVectorCopy(playerw[0].pos, saved_pos[0]);
    sgVectorCopy(playerw[1].pos, saved_pos[1]);
    sgVectorCopy(playerw[0].rot, saved_rot[0]);
    sgVectorCopy(playerw[1].rot, saved_rot[1]);
}

/* gives everything back to the game. After "new horror" (the game again, after its end) only what lasts beyond the end */
// PC 0x004fc5b0
void RestoreSaveData(void)
{
    McSetEndingInfo(save_data.ending);
    McSetEileenDressAvailable(save_data.dress_ava);
    McSetCynthiaDressAvailable(save_data.cyn_ava);
    McSetHiScore(save_data.hi_score);
    if (McIsNewHorror() && gamew.load_stage_start == LOAD_START_SAVED) {
        GameSetGameLevel(McGetNewLevel());
        McSetSaveNum(0);
        McSetNewGameMode();
        MakeSaveData();
        McSetContinueExist(0);
        return;
    }
    McSetEileenDress(save_data.dress);
    GameSetPlayTime(save_data.played);
    GameSetGameLevel(save_data.level);
    GameSetNextStage(save_data.stage, save_data.scene);
    GameSetContinueCount(save_data.continue_count);
    GameSetKilledEnemy(save_data.killed_enemy);
    EventFlagDataLoad(SAVE_PART(event_flag));
    memcpy(&game_item, SAVE_PART(game_item), sizeof(GameItemData));
    GameGetItemDiasableDataLoad(SAVE_PART(putitem_disable_data));
    GameGetItemEnforceDataLoad(SAVE_PART(enforce_item_data));
    PlayerManageRestoreData(SAVE_PART(player_data));
    EileenSaveDataRestore(SAVE_PART(eileen_data));
    EnemyManageDataLoad(SAVE_PART(enemy_data));
    GameLoadMzRotInfo(SAVE_PART(mz_rot_info));
    miscMapFlagDataCopyFromLoad(SAVE_PART(map_flag_data));
    PhenomWhenLoad(SAVE_PART(phenom_data));
    GameSceneLinkhs32DoorCopyLoadArea(SAVE_PART(hospital_door_data));
    EventMiscHr3ldkAnotherDataLoad(SAVE_PART(hr3ldk_another_data));
    sgVectorCopy(saved_pos[0], playerw[0].pos);
    sgVectorCopy(saved_pos[1], playerw[1].pos);
    sgVectorCopy(saved_rot[0], playerw[0].rot);
    sgVectorCopy(saved_rot[1], playerw[1].rot);
}

// PC 0x004fc0e0
void MakeSaveData(void)
{
    McSetContinueExist(1);
    save_data.size = sizeof(SaveData);
    save_data.played = GameGetPlayTime();
    save_data.level = GameGetGameLevel();
    save_data.ending = McGetEndingInfo();
    save_data.dress = McGetEileenDress();
    save_data.dress_ava = McGetEileenDressAvailable();
    save_data.cyn_ava = McGetCynthiaDressAvailable();
    save_data.hi_score = McGetHiScore();
    save_data.stage = gamew.stage;
    save_data.scene = gamew.scene;
    save_data.continue_count = GameGetContinueCount();
    save_data.killed_enemy = GameGetKilledEnemy();
    save_data.offset_event_flag = SAVE_OFFSET(event_flag);
    EventFlagDataSave(&save_data.event_flag);
    save_data.offset_game_item = SAVE_OFFSET(game_item);
    memcpy(&save_data.game_item, &game_item, sizeof(GameItemData));
    save_data.offset_enemy_data = SAVE_OFFSET(enemy_data);
    EnemyManageDataSave(&save_data.enemy_data);
    save_data.offset_putitem_disable_data = SAVE_OFFSET(putitem_disable_data);
    GameGetItemDiasableDataSave(&save_data.putitem_disable_data);
    save_data.offset_enforce_item_data = SAVE_OFFSET(enforce_item_data);
    GameGetItemEnforceDataSave(&save_data.enforce_item_data);
    save_data.offset_player_data = SAVE_OFFSET(player_data);
    PlayerManageMakeData(&save_data.player_data);
    save_data.offset_eileen_data = SAVE_OFFSET(eileen_data);
    EileenSaveDataUpdate((EileenSaveData *)save_data.eileen_data);
    save_data.offset_mz_rot_info = SAVE_OFFSET(mz_rot_info);
    GameSaveMzRotInfo(&save_data.mz_rot_info);
    save_data.offset_map_flag_data = SAVE_OFFSET(map_flag_data);
    miscMapFlagDataCopyToSave(save_data.map_flag_data);
    save_data.offset_phenom_data = SAVE_OFFSET(phenom_data);
    PhenomWhenSave((PhenomSave *)save_data.phenom_data);
    save_data.offset_hospital_door_data = SAVE_OFFSET(hospital_door_data);
    GameSceneLinkhs32DoorCopySaveArea(save_data.hospital_door_data);
    save_data.offset_hr3ldk_another_data = SAVE_OFFSET(hr3ldk_another_data);
    EventMiscHr3ldkAnotherDataSave(save_data.hr3ldk_another_data);
    save_data.offset_dummy_02 = 0;
    save_data.offset_dummy_03 = 0;
    save_data.offset_dummy_04 = 0;
    save_data.offset_dummy_05 = 0;
    save_data.offset_dummy_06 = 0;
    save_data.offset_dummy_07 = 0;
    save_data.offset_dummy_08 = 0;
    save_data.offset_dummy_09 = 0;
}

/* empty system data */
// PC 0x004fc290
void Make1stCommonSaveData(int port)
{
    int i;

    sfNMcSetDecide(port, 0);
    common_save_data[port].size = sizeof(CommonSaveData);
    common_save_data[port].last = 0;
    common_save_data[port].file_cursor = 0;
    common_save_data[port].file_start = 0;
    common_save_data[port].c_key = 0;
    common_save_data[port].pad1 = common_save_data[port].pad2 = common_save_data[port].pad3 = 0;
    for (i = 0; i < SAVE_LIST_NUM; i++) common_save_data[port].list[i].ver.xx = 0;
}


/* writes the game in save_data into the list */
// PC 0x004fc300
void Make2ndCommonSaveData(int port, int file_no)
{
    SaveListEntry *lptr;

    common_save_data[port].size = sizeof(CommonSaveData);
    common_save_data[port].last = file_no;
    McGetCursor(port, &common_save_data[port].file_cursor, &common_save_data[port].file_start);
    lptr = &common_save_data[port].list[file_no];
    lptr->ver.xx = SAVE_LIST_USED;
    lptr->ver.yy = 1;
    lptr->played = save_data.played;
    sceCdReadClock(&lptr->clock);
    lptr->clock.pad = 0;
    lptr->last = McGetLastVisitPlace();
    lptr->level = save_data.level;
    lptr->ending = save_data.ending;
    lptr->end_no = McGetEndNo();
    lptr->end_sc = McGetEndSc();
    lptr->dress_ava = save_data.dress_ava;
    lptr->save = McGetSaveNum();
    lptr->game_mode = McGetGameMode();
    lptr->clear_1wep = McGetClear1Weapon();
    lptr->hi_score = save_data.hi_score;
    lptr->pad2 = lptr->pad3 = 0;
    miscOptionWorkSave((MiscOption *)common_save_data[port].option);
}

/* Takes a game out of the list; the one with the latest date is to become the last one saved. BUG (original): on the PC no date is ever set
   (sceCdReadClock writes nothing), so that is always place 0. No effect: nobody reads CommonSaveData.last. */
// PC 0x004fc3e0
void Del2ndCommonSaveData(int port, int file_no)
{
    int i;
    int newest;
    unsigned __int64 l0;
    SaveListEntry *lptr;

    lptr = &common_save_data[port].list[file_no];
    lptr->ver.xx = 0;
    newest = 0;
    l0 = 0;
    for (i = 0; i < SAVE_LIST_NUM; i++) {
        lptr = &common_save_data[port].list[i];
        if (lptr->ver.xx == SAVE_LIST_USED) {
            if (*(unsigned __int64 *)&lptr->clock > l0) {
                l0 = *(unsigned __int64 *)&lptr->clock;
                newest = i;
            }
        }
    }
    common_save_data[port].last = newest;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
