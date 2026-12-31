/* sh4/sys/storage, saved games: mc_sys.c (reading and writing) and save_main.c (the save and load screens).
   "mc" is the PS2's memory card. It had two of them, port 0 and 1; the PC has one save file and always uses port 0.
   The file has two parts for the game: the system data (CommonSaveData: the options, and the list of the saved games) and the saved games themselves
   (SaveData in save_data.c). How it lies on the disc: pc_save.h. The save screen is opened by ev_3ldk_save.c, the load screen by common/step.c.
   Names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's. */
#ifndef SYS_STORAGE_MC_H
#define SYS_STORAGE_MC_H
#include "sys_storage.h"
#include "sys_apps.h"
#include "gamemain.h"
#include "sf_message.h"
#include "pc_input.h"
#include "pc_save.h"

/* ---------------------------------------------------------------- sh4/game/gamemain/save_data.c: the system data ("common save data"), saved apart
   from the games */

#define SAVE_LIST_NUM 30
#define SAVE_LIST_USED 7                        /* SaveListEntry.ver.xx */
#define SAVE_BG_FILE FILE_SNAP_SAVE             /* the picture behind the save and load screens */
/* the endings, one bit each: 1 << EventEpilogueID(). Named after the game's texts 0x11f to 0x123 */
#define ENDING_ESCAPE     0x02
#define ENDING_MOTHER     0x04
#define ENDING_EILEEN     0x08                  /* "Eileen's Death" */
#define ENDING_SACRAMENTS 0x10                  /* "21 Sacraments" */
#define ENDING_UFO        0x20                  /* "U.F.O.", a text that is never shown */
#define SCORE_COMPLETE    200                   /* end_sc, when result_check_complete says so */
/* The kinds of game. ONE_WEAPON can be chosen after an ending with 100 points or more, ALL_WEAPONS once ONE_WEAPON was won on
   "Hard" */
#define MC_GAME_NORMAL      0
#define MC_GAME_ONE_WEAPON  1
#define MC_GAME_ALL_WEAPONS 2

typedef struct {                                /* 0x30 bytes: what the list shows of a saved game */
    struct { short xx, yy; } ver;               /* 00 xx: SAVE_LIST_USED, or 0 for an empty place. yy: 1 */
    unsigned int played;                        /* 04 frames */
    struct { u8 stat, second, minute, hour, pad, day, month, year; } clock;     /* 08 never set on the PC: sceCdReadClock writes nothing */
    int last;                                   /* 10 from where Henry last came back (lvp_list in save_main.c), or LAST_VISIT_CLEARED: the end */
    int level;                                  /* 14 1 easy, 2 normal, 3 hard */
    short ending;                               /* 18 the endings seen, ENDING_... */
    char end_no;                                /* 1a of a finished game: its ending, ENDING_... */
    u8 end_sc;                                  /* 1b of a finished game: its score, or SCORE_COMPLETE */
    int save;                                   /* 1c how often it was saved */
    int dress_ava;                              /* 20 1: Eileen's costume is unlocked */
    char game_mode;                             /* 24 MC_GAME_... */
    char clear_1wep;                            /* 25 1: MC_GAME_ONE_WEAPON was won on "Hard" */
    u16 hi_score;                               /* 26 */
    int pad2, pad3;                             /* 28 */
} SaveListEntry;
typedef struct {                                /* 0x5e4 bytes */
    int size;                                   /* 000 */
    int last;                                   /* 004 the number of the game saved last; nobody reads it */
    int file_cursor;                            /* 008 the chosen line of the list ... */
    int file_start;                             /* 00c ... and the first one shown */
    unsigned int c_key;                         /* 010 the key with which it is coded in the file */
    int pad1, pad2, pad3;                       /* 014 */
    SaveListEntry list[SAVE_LIST_NUM];          /* 020 */
    char option[0x24];                          /* 5c0 the options, see miscOptionWorkLoad */
} CommonSaveData;
#define SAVE_DATA_SIZE 0x5a30                   /* one saved game */
#define LAST_VISIT_CLEARED 0x12

CommonSaveData *GetCommonSaveDataAddress(int port);
void *GetCodedCommonSaveDataAddress(void);                      /* the coded copy, as it goes into the file; the same buffer as the next */
void *GetCodedSaveDataAddress(void);
void AllocateCodedSaveData(void);
void FreeCodedSaveData(void);
void EncodeCommonSaveData(int port);
void EncodeSaveData(void);
void DecodeCommonSaveData(int port);
void pcDecodeCommonSaveData(CommonSaveData *data, int size);    /* these two: in place */
void pcEncodeCommonSaveData(CommonSaveData *data, int size);
void DecodeSaveData(void);
void pcRestoreSavedPlace(void);                 /* would put the players where the saved game says. Never happens: nothing sets pcSavedPlaceWaits */
void RestoreSaveData(void);
void MakeSaveData(void);
void Make1stCommonSaveData(int port);
void Make2ndCommonSaveData(int port, int file_no);
void Del2ndCommonSaveData(int port, int file_no);

/* ---------------------------------------------------------------- left over from the Xbox version, it seems: drive 'U' is where an Xbox
   game saves, "blocks" are its unit, and a full disk sends the player to the Xbox's own menu to make room. On the PC only
   xbSaveOpen does anything: it makes sure that there is a save file. The others just return 1. */
#define SAVE_DRIVE 'U'
int xbSaveOpen(int drive, int no);                              /* 1: good */
int xbSaveCheckDrive(int drive);                                /* 1: good */
int xbSaveVerify(void);                                         /* 1: good */
int xbSaveHasDrive(void);
int xbSaveGetBlocks(int drive, int *a, int *b, unsigned int *free);     /* leaves all three alone */
int xbSaveMakeRoom(int blocks);                                 /* always 1. With 0 save_main.c would leave the message that there is no room */

/* ---------------------------------------------------------------- mc_sys.c. The jobs: call once with fn MC_JOB_START, then with MC_JOB_GO_ON every
   frame while they answer MC_JOB_BUSY. Below 0: failed */

#define MC_JOB_START 0                          /* fn: begins at the job's first step, and does it. The answer to this call is not looked at */
#define MC_JOB_GO_ON 1
#define MC_JOB_DONE  0                          /* what the jobs return */
#define MC_JOB_BUSY  1
#define MC_JOB_NOT_OPEN   -1                    /* no save file could be made */
#define MC_JOB_FAILED     -2                    /* reading, writing or deleting failed */
#define MC_JOB_NO_PICTURE -3                    /* never on the PC. On the Xbox: the picture for its own menu could not be written */

void sfNMcSetDecide(int port, int d);
void sfNMcSetFileExist(int port);
int sfNMcGetOptionFlag(void);                                   /* 1: the options in use are those of the save file */
void sfNMcSetOptionFlag(int val);
void sfNMcDebugClusterCheck(void);                              /* this and the next two are empty on the PC */
void sfNMcDebugErrorCheck(void);
void sfMcInit(void);
int sfMcCheckCommon(int port, int fn);                          /* reads the system data */
int sfMcLoad(int port, int fn, int file_no);
int sfMcSaveCreate(int port, int fn, int file_no);
int sfMcSaveOverwrite(int port, int fn, int file_no);
int sfMcDel(int port, int fn, int file_no);

/* ---------------------------------------------------------------- save_main.c: the two screens, and what lasts from one game to the next */

enum { MC_PC_KEY_DELETE = 0x80, MC_PC_KEY_DELETE2 = 0x52 };      /* from pcPadWhichKey: Delete, and Del on the number pad */
void McSetNewGameMode(void);
int McGetGameMode(void);
void McSetGameMode(int mode);
int McGetClear1Weapon(void);
void McSetClear1Weapon(int wep);
int McGetNewLevel(void);
void McSetContinueExist(int n);
int McIsContinueExist(void);
int McIsNewHorror(void);
int McGetEileenDress(void);
void McSetEileenDress(int flag);
int McGetEileenDressAvailable(void);
void McSetEileenDressAvailable(int flag);
int McGetCynthiaDress(void);
int McGetCynthiaDressAvailable(void);
void McSetCynthiaDressAvailable(int flag);
int McGetSaveNum(void);
void McSetSaveNum(int n);
void McBackSaveNum(void);
void McNewGame(void);
int McGetEndingInfo(void);                      /* the endings seen, ENDING_... */
void McSetEndingInfo(int flag);
int McGetEndNo(void);
int McGetEndSc(void);
int McGetHiScore(void);
void McSetHiScore(int score);
void McGetCursor(int port, int *cursor, int *start);
void McSetCursor(int port, int cursor, int start);
int McGetLastVisitPlace(void);
void McSaveSet(void);                           /* opens the save screen */
void McSaveSetEnding(void);
int McGetSaveEnd(void);                         /* 1: it has been left */
void McSaveDraw(int depth);
void McLoadMain(void);                          /* one frame of the load screen */
int McCheckIsNeeded(void);                      /* 1: McCheckStart has not run yet; not in the PS2 prototype */
void McCheckStart(void);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
