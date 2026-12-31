/* sh4/game/gamemain/save_data.c: what goes into a saved game, and into the system data that is kept apart from the games: gathering it, giving it
   back, and the code both are written in: every byte combined (xor) with one of three keys that change as they go. */
#include "player.h"
#include "enemy.h"
#include "sys_storage_mc.h"
#include "game_misc.h"
#include "game_event.h"
#include "game_misc_map.h"

/* A saved game. The places of the parts are kept in it, so that they may move. On the Xbox the last parts are only as large as what is copied into
   them, and the whole has 0x53d4 bytes where the PC has 0x5a30 (the numbers MakeSaveData at 0xfe640 stores). The coded copy and the file keep
   the PC's size, SAVE_DATA_SIZE. BUG (original), only on the Xbox: save_data itself is no larger than this structure; the lists of scene_access_hs.c
   follow at once (0xc97d5c, the address their table at 0x2c1288 holds). So EncodeSaveData reads 0x65c bytes of those lists too, and DecodeSaveData
   writes over them. No effect: nothing reads the lists (scene_access.h). */
typedef struct {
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
    EventFlag event_flag;                         /* 007c */
    GameItemData game_item;                       /* 01bc */
    EnemyManageData enemy_data;                   /* 06dc */
    _PutItemDisableData putitem_disable_data;     /* 2264 */
    _EnforceItemData enforce_item_data;           /* 36b4 */
    PlayerSaveData player_data;                   /* 4434 */
    unsigned char eileen_data[0x58];              /* 4bcc an EileenSaveData (eileen.h) */
    MzStageRotInfo mz_rot_info;                   /* 4c24 */
    unsigned char map_flag_data[0x5e8];           /* 4c34 a MapFlag, 0x5e6 bytes (misc_map.c) */
    unsigned char phenom_data[0x19c];             /* 521c a PhenomSave (game_room.h) */
    unsigned char hospital_door_data[0x16];       /* 53b8 an Hs32RoomData (gamemain.h) */
    unsigned char hr3ldk_another_data[6];         /* 53ce an _Hr3ldkAnotherData, 4 bytes (game_event.h) */
} SaveData;                                       /* 0x53d4 bytes */
#define SAVE_OFFSET(part) ((char *)&save_data.part - (char *)&save_data)
#define SAVE_PART(part) ((void *)((char *)&save_data + save_data.offset_##part))

static CommonSaveData common_save_data[2];      /* one for each memory card; only the first is used */
static void *coded_work;                        /* the data as it is in the file */
static SaveData save_data;
/* The PC's saved_pos and saved_rot, with pcRestoreSavedPlace (PC 0x4fc020), and its pcDecodeCommonSaveData and pcEncodeCommonSaveData
   (0x4fbee0, 0x4fbf50) are not in the Xbox program: DecodeSaveData follows DecodeCommonSaveData directly (0xfe5f0, 0xfe620) and MakeSaveData comes
   next (0xfe640); RestoreSaveData ends with EventMiscHr3ldkAnotherDataLoad. */

// XBOX 0x000fe480 PC 0x004fbce0
CommonSaveData *GetCommonSaveDataAddress(int port) { return &common_save_data[port]; }

/* the linker made the two one */
// XBOX 0x000fe490 PC 0x004fbd00
void *GetCodedCommonSaveDataAddress(void) { return coded_work; }
// XBOX 0x000fe490 PC 0x004fbd00
void *GetCodedSaveDataAddress(void) { return coded_work; }

// XBOX 0x000fe4a0 PC 0x004fbd10
void AllocateCodedSaveData(void) { coded_work = sfMemoryStackAlloc(SAVE_DATA_SIZE); }

// XBOX 0x000fe4c0 PC 0x004fbd30
void FreeCodedSaveData(void) { sfMemoryStackSaveFree(coded_work); }

/* The same for writing and reading. The key itself, which is among the data, becomes unreadable: whoever writes must put it back into dest. */
// XBOX 0x000fe4d0 PC 0x004fbd50
static void mem_card_code(unsigned char *dest, unsigned char *src, int size, unsigned int key)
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

// XBOX 0x000fe540 PC 0x004fbdc0
void EncodeCommonSaveData(int port)
{
    unsigned int c_key;
    CommonSaveData *ptr = coded_work;

    c_key = mem_card_make_key();
    common_save_data[port].c_key = c_key;
    mem_card_code((unsigned char *)ptr, (unsigned char *)&common_save_data[port], sizeof(CommonSaveData), c_key);
    ptr->c_key = c_key;
}

// XBOX 0x000fe5a0 PC 0x004fbe40
void EncodeSaveData(void)
{
    unsigned int l_key;
    SaveData *ptr = coded_work;

    l_key = mem_card_make_key();
    save_data.l_key = l_key;
    mem_card_code((unsigned char *)ptr, (unsigned char *)&save_data, SAVE_DATA_SIZE, l_key);
    ptr->l_key = l_key;
}

// XBOX 0x000fe5f0 PC 0x004fbeb0
void DecodeCommonSaveData(int port)
{
    CommonSaveData *ptr = coded_work;
    mem_card_code((unsigned char *)&common_save_data[port], (unsigned char *)ptr, sizeof(CommonSaveData), ptr->c_key);
}

// XBOX 0x000fe620 PC 0x004fc000
void DecodeSaveData(void)
{
    SaveData *ptr = coded_work;
    mem_card_code((unsigned char *)&save_data, (unsigned char *)ptr, SAVE_DATA_SIZE, ptr->l_key);
}

/* gives everything back to the game. After "new horror" (the game again, after its end) only what lasts beyond the end */
// XBOX 0x000fea60 PC 0x004fc5b0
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
}

// XBOX 0x000fe640 PC 0x004fc0e0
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
// XBOX 0x000fe7f0 PC 0x004fc290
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
// XBOX 0x000fe860 PC 0x004fc300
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

/* Takes a game out of the list; the one with the latest date is to become the last one saved. BUG (original): no date is ever set (sceCdReadClock
   writes nothing), so that is always place 0. No effect: nobody reads CommonSaveData.last. */
// XBOX 0x000fe940 PC 0x004fc3e0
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
