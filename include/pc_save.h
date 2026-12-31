/* The PC version's saved games (0x407c10 to 0x4089d5): save_file.cpp reads and writes the file, save_data.cpp its parts. There is no prototype for it.
   Where the PS2 writes to memory cards, the PC keeps everything in one file, save\sh4.sav beside the program: the system data (options and
   what stays from game to game), 30 places for saved games, and an MD5 sum over it all. Every call reads the whole file; one that changes something
   then writes all of it again.
   The game's side, with the functions for C at the end: mc_sys.c, save_main.c, misc_option.c. What the parts hold: sys_storage_mc.h. */
#ifndef PC_SAVE_H
#define PC_SAVE_H
#include "sh4.h"
#include <windows.h>

#define N_SAVES 30
enum { SAVE_KIND_SYSTEM, SAVE_KIND_GAME };
#define SAVE_FILE_VERSION      0x7ffff005               /* the only one the game writes */
#define SAVE_FILE_VERSION_OLD  0x7ffff003               /* these two are read without looking at the sum */
#define SAVE_FILE_VERSION_OLD2 0x7ffff004

typedef struct {                                        /* the whole file */
    int version;                                        /* 00000 SAVE_FILE_VERSION */
    int used[N_SAVES];                                  /* 00004 1: a game is saved here */
    char system[0x5e4];                                 /* 0007c a CommonSaveData, coded (gamemain/save_data.c) */
    char game[N_SAVES][0x5a30];                         /* 00660 a SaveData each, coded too */
    char sum[16];                                       /* a9800 the MD5 sum of all before it */
} SaveFileData;                                         /* 0xa9810 bytes */

#ifdef __cplusplus
/* ---------------------------------------------------------------- save_file.cpp */
class SaveFile {
    HANDLE handle;                                      /* 0 */

    void getPath(char *path);                           /* 0x407c10 also makes the folder */
    int open(DWORD access, DWORD how);                  /* 0x407d60 */
    int openToWrite();                                  /* 0x407df0 */
    void close() { if (handle && handle != INVALID_HANDLE_VALUE) { CloseHandle(handle); handle = NULL; } }
public:
    SaveFile() : handle(NULL) {}
    ~SaveFile();                                        /* 0x4081a0, save_data.cpp */
    int read(SaveFileData *data);                       /* 0x407ea0 0: no file, or not a good one; then the data are all 0 */
    int write(SaveFileData *data);                      /* 0x408030 1: done, 0: failed */
};

/* ---------------------------------------------------------------- save_data.cpp, for C++
   1: done, 0: failed; the two Is...Used: 1: yes, 0: no, or the file cannot be read. no: 0 to 29. size must be that of the part */
int saveFileMake(void);                                 /* 0x4081c0 makes an empty file if there is none, or none that can be read */
int saveFileIsUsed(int no);                             /* 0x4082a0 */
int saveFileIsAnyUsed(void);                            /* 0x408380 */
int saveFileReadSystem(void *system, int size);         /* 0x408460 */
int saveFileWriteSystem(void *system, int size);        /* 0x408540 */
int saveFileReadGame(int no, void *game, int size);     /* 0x408640 */
int saveFileWriteGame(int no, void *game, int size);    /* 0x408730 */
int saveFileDeleteGame(int no);                         /* 0x408840 */
extern "C" {
#endif

/* ---------------------------------------------------------------- save_data.cpp, for C: the same functions */
int saveRead(int kind, int no, void *data, int size);   /* 0x408920 kind: SAVE_KIND_...; for the system data no is not used */
int saveWrite(int kind, int no, void *data, int size);  /* 0x408960 */
int saveDelete(int kind, int no);                       /* 0x4089a0 always a game, whatever kind says */
int saveIsUsed(int no);                                 /* 0x4089b0 */
int saveIsAnyUsed(void);                                /* 0x4089c0 */
int saveMakeFile(void);                                 /* 0x4089d0 */
#ifdef __cplusplus
}
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
