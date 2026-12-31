/* The Xbox version's saved games (0x15360 to 0x16223): save_file.cpp: a class that reads and writes the files, and
   the functions for the game's C code. There is no prototype for it; the class, its fields and all names here are ours.
   Where the PS2 writes to memory cards and the PC keeps one file, the Xbox has a saved game of its own kind: a folder on drive U: that the Xbox's
   own menu shows as "GAME DATA". In it lie sh4_common.dat (the system data: options and the list of saved games), sh4_save_00.dat to
   sh4_save_29.dat (one saved game each) and saveimage.xbx (the picture for the menu). Each .dat file is the data, coded by the game
   (gamemain/save_data.c), with a signature of 20 bytes behind it that the Xbox's library makes from the data; a file whose signature
   does not fit is not read.
   The game's side: mc_sys.c, save_main.c, misc_option.c. What the parts hold: sys_storage_mc.h. */
#ifndef XBOX_SAVE_H
#define XBOX_SAVE_H
#include "xbox_xapi.h"
#include "pc_save.h"                    /* the functions for C */

#define N_SAVE_SLOTS 30
#define SAVE_FILE_NAME_SIZE 32
#define SAVE_NAME_SIZE 32               /* letters of the saved game's name, with the 0 at the end */

#ifdef __cplusplus
/* ---------------------------------------------------------------- the class
   The functions return 1 when they succeed and 0 when not, unless something else is said. One that fails calls reset(). */
class XboxSave {
    WCHAR name[SAVE_NAME_SIZE];                         /* 000 the name of the saved game */
    char folder[MAX_PATH];                              /* 040 its folder, with the \ at the end, as XCreateSaveGame gave it */
    char file_name[SAVE_FILE_NAME_SIZE];                /* 144 the file in the folder that the next open or delete means */
    HANDLE handle;                                      /* 164 the open file */
    BYTE signature[SIGNATURE_SIZE];            /* 168 made from the data by sign() */
    BYTE file_signature[SIGNATURE_SIZE];       /* 17c read from the file */

    void reset();                                       /* 0x15360 */
    BOOL openToWrite();                                 /* 0x154d0 makes the file if there is none */
    BOOL write(const void *data, DWORD size);           /* 0x15610 */
    BOOL writeSignature();                              /* 0x15660 */
    BOOL openToRead();                                  /* 0x156d0 0: there is no such file */
    BOOL read(void *data, DWORD size);                  /* 0x15770 */
    BOOL readSignature();                               /* 0x15830 */
    BOOL signatureFits();                               /* 0x15880 */
    BOOL nameFits(const WCHAR *found);                  /* 0x158b0 */
    BOOL findSavedGames(char drive, WCHAR (*names)[SAVE_NAME_SIZE], int *n_names, int max_names);   /* 0x15aa0 */
    BOOL sign(const void *data, DWORD size);            /* 0x15c20 */
public:
    XboxSave();                                         /* 0x15a00 */
    static XboxSave *get();                             /* 0x15a70 the one object; made at the first call */
    BOOL close();                                       /* 0x156b0 0: no file was open */
    BOOL leaveToFreeBlocks(DWORD blocks);               /* 0x153b0 */
    BOOL getBlocks(char drive, DWORD *free_for_game, DWORD *total, DWORD *free);        /* 0x15410 */
    BOOL openImage();                                   /* 0x15570 */
    BOOL writeImage();                                  /* 0x15bd0 */
    BOOL deleteFile();                                  /* 0x157c0 */
    BOOL setFileName(int kind, int no);                 /* 0x15910 always 1 */
    BOOL createSavedGame(char drive);                   /* 0x15b70 */
    BOOL openSavedGame(char drive, const WCHAR *saved_game);    /* 0x15c80 saved_game NULL: "GAME DATA" */
    BOOL readFile(int kind, int no, void *data, DWORD size);    /* 0x15cf0 */
    BOOL writeFile(int kind, int no, void *data, DWORD size);   /* 0x15d90 */
    BOOL savedGameExists();                             /* 0x15e00 */
    BOOL slotExists(int no);                            /* 0x15e80 */
    BOOL anySlotExists();                               /* 0x15f10 */
    BOOL systemDataExists();                            /* 0x15fb0 */
};
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
