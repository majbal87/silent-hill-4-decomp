/* The Xbox version's saved games as the game's C code sees them: the functions at the end of pc/save_file.cpp (0x16040 to 0x16223). The game's side: mc_sys.c,
   save_main.c, misc_option.c. What the parts hold: sys_storage_mc.h. How a saved game lies on the disk, and the class behind these functions: xbox_save.h.
   XBOX: the PC's header of this name describes one file, save\sh4.sav, and a class SaveFile for it. None of that is in the Xbox program (save_data.cpp says
   how that is known), so SaveFileData, SaveFile and the saveFile... functions are gone from here. */
#ifndef PC_SAVE_H
#define PC_SAVE_H
#ifdef __cplusplus
extern "C" {
#endif

enum { SAVE_KIND_SYSTEM, SAVE_KIND_GAME };
/* 1: done or yes, 0: failed or no */
int saveRead(int kind, int no, void *data, int size);   /* 0x160d0 kind: SAVE_KIND_...; for the system data no is not used */
int saveWrite(int kind, int no, void *data, int size);  /* 0x16100 */
int saveDelete(int kind, int no);                       /* 0x16130 deletes the file */
int saveIsUsed(int no);                                 /* 0x161c0 there is a file for this saved game */
int saveIsAnyUsed(void);                                /* 0x161e0 */
int saveSystemDataExists(void);                         /* 0x161f0 there is a file with the system data */

/* Drive 'U' is where an Xbox game saves, "blocks" are its unit, and a full disk sends the player to the Xbox's own menu to make room. The names are
   ours. On the PC, where all but xbSaveOpen only return 1, xbSaveCreate is called xbSaveCheckDrive, xbSaveWriteImage xbSaveVerify
   and xbSaveExists xbSaveHasDrive; xbSaveLeaveToFreeBlocks is not there. */
#define SAVE_DRIVE 'U'
int xbSaveCreate(int drive);                            /* 0x16040 makes the saved game on the drive, or opens it */
int xbSaveOpen(int drive, int name);                    /* 0x16060 opens the game's saved game on the drive. name: always 0 */
int xbSaveGetBlocks(int drive, int *a, int *b, unsigned int *free);     /* 0x16080 the room on the drive in blocks: for the game, in all, free */
int xbSaveLeaveToFreeBlocks(int blocks);                /* 0x160b0 leaves the game for the Xbox's own menu. Comes back only if that fails, with 0 */
int xbSaveWriteImage(void);                             /* 0x16160 writes the picture for the Xbox's own menu */
int xbSaveExists(void);                                 /* 0x161b0 1: drive U: has the saved game */

int xboxLanguageGet(void);                              /* 0x16200 the language that is set in the console, as LANGUAGE_...: Japanese, Korean, or English
                                                           for every other one. The name is ours */
#ifdef __cplusplus
}
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
