/* Three functions that the PC source counts among its settings. DataPathType, SoftResetDisable and SoftResetEnable are the developers' names, and on the
   Xbox they stand in main.c. What the player sets in the options is elsewhere: game_misc.h, MiscOption.
   XBOX: the PC's header has more: its settings in the registry, its look at the computer, the messages of a failed start and the window. None of that is
   in the Xbox program (head of main.c), so its declarations are gone from here, with pcFrameSkip (game.c) and pcSavedPlaceWaits. */
#ifndef PC_SETTINGS_H
#define PC_SETTINGS_H
#ifdef __cplusplus
extern "C" {
#endif

/* what DataPathType returns: where the data are read from */
#define DATA_PATH_DISC      0           /* the PS2's: packed files on the disc. Never so here */
#define DATA_PATH_FILES     1           /* what main sets: single files on the disc, under d:\ (sf_filepath.c). The PC's DATA_PATH_HARD_DISK */
int DataPathType(void);
void SoftResetDisable(void);            /* XBOX: these two do have an effect: whether the buttons for a reset count (SoftResetCheck) */
void SoftResetEnable(void);
#ifdef __cplusplus
}
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
