/* The PC version's settings and its look at the computer: the part of src/pc/main.c before WinMain (0x413d20 to 0x414a50). Only DataPathType,
   SoftResetDisable and SoftResetEnable are the developers' names. "Today": in the GOG build, which somebody changed after Konami
   (docs/hand-edits.md); there checkSpec looks at nothing. What the player sets in the options is elsewhere: game_misc.h, MiscOption. */
#ifndef PC_SETTINGS_H
#define PC_SETTINGS_H
#include <windows.h>
#ifdef __cplusplus
extern "C" {
#endif

/* `language`, in the order of names[] in settingsReadLanguage: for the messages of a failed start only. The game's texts: LANGUAGE_... */
enum { LANG_ENGLISH_, LANG_JAPANESE_, LANG_FRENCH_, LANG_GERMAN_, LANG_ITALIAN_, LANG_SPANISH_, N_LANGUAGES };
#define LANG_NOT_INSTALLED (-1)                 /* the game has no entry in the registry */
#define N_ERROR_LINES 13

/* what settingsReadSafeMode returns: is the mark there? Then the last run did not end properly */
#define SAFE_MODE_MARK    1
#define SAFE_MODE_NO_MARK (-1)

/* what DataPathType returns: where the data are read from */
#define DATA_PATH_DISC      0                   /* the PS2's: packed files on the disc. Never so on the PC */
#define DATA_PATH_HARD_DISK 1

extern char movie_path[260];                                    /* 0xecb220  folder of the movies, ends with a backslash */
extern int pcFrameSkip;                         /* 1: this frame of a demo is not drawn; always 0 today (GamePlay in game.c) */
extern char error_text[N_LANGUAGES][N_ERROR_LINES][512];        /* 0xecb340  the messages that appear when the start fails */
extern UINT cpu_class;                          /* ed4f40  0 slow to 4 fast; always 0 today */
extern int cpu_has_sse;                         /* 0xed4f50 */
extern DWORD video_memory;                      /* ed4f58  bytes; always 0 today */
extern int pcSavedPlaceWaits;                   /* ed5764  nothing sets it, so it is always 0 */
extern int screen_size_wanted;                  /* the resolution chosen in the options, 0 to 5, see screenSizeApply */

void settingsReadMoviePath(void);       /* 0x413d20 */
int settingsReadSafeMode(void);         /* 0x413db0  SAFE_MODE_... */
int settingsWriteSafeMode(void);        /* 0x413e30  1: written, 0: not */
void settingsDeleteSafeMode(void);      /* 0x413e90 */
int settingsReadLanguage(void);         /* 0x413ed0  LANG_... */
void *errorTextFind(int language);      /* 0x414010 */
void errorTextSplit(char *text, int language);  /* 0x414090 */
void errorTextInit(void);               /* 0x4140e0 */
void settingsInit(void);                /* 0x414150 */
int DataPathType(void);                 /* 0x414190  always DATA_PATH_HARD_DISK */
void SoftResetDisable(void);            /* 0x4141a0  these two have no effect */
void SoftResetEnable(void);             /* 0x4141b0 */
void accessKeysOff(void);               /* 0x4141c0  Windows' hot keys for sticky keys and the like, while the game runs */
void accessKeysRestore(void);           /* 0x4142a0 */
int cpuId(DWORD number, DWORD *a, DWORD *b, DWORD *c, DWORD *d);        /* 0x414370  0: the processor does not know the instruction */
DWORD cpuHas3DNow(void);                /* 0x414410 */
LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);   /* 0x414480 */
void gameFreeMemory(void);              /* 0x4144b0  at the end of the program */
int checkSpec(HWND window);             /* 0x4144e0  1: good enough, or CheckSpec.dll is missing; always 1 today */
void gameRestartMemory(void);           /* 0x414a00  ends the running game and gives back its memory */
extern int language;                    /* 0xecb338  LANG_... */
#ifdef __cplusplus
}
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
