/* Small parts of the Xbox version (xbox/src/pc) that other files call; each part has its own file, named at the divider. There is no prototype for them.
   The addresses are the Xbox program's. */
#ifndef PC_MISC_H
#define PC_MISC_H

/* ---------------------------------------------------------------- place_mark.c: where the player is. Nothing reads the mark */
#define PLACE_MARK_NONE  0              /* from the start or a reset (WarmInit) until the title, and while a film plays */
#define PLACE_MARK_TITLE 1              /* a stage: its number + 2 */
void placeMarkSet(int place);           /* 0x12350  PLACE_MARK_... */
void placeMarkSetStage(int stage);      /* 0x12360 */
void placeMarkSave(void);               /* 0x12370  Xbox only: moviePlay keeps the mark ... */
void placeMarkRestore(void);            /* 0x12380  ... and puts it back */

/* ---------------------------------------------------------------- wait_screen.c: the box that comes when a gamepad is missing, and waits for START or A */
void waitScreenAllow(void);             /* 0x15120  these two: whether the box may come */
void waitScreenForbid(void);            /* 0x15130 */
void pcMessageUpdate(void);             /* 0x15220  at the end of each frame: shows the box if it is needed */

/* ---------------------------------------------------------------- timer.c */
void timerStart(void);                  /* 0x152f0 */
int timerGet(float *seconds);           /* 0x15310  seconds since timerStart */

/* ---------------------------------------------------------------- options.c: where the player came from */
int gamePrevStage(void);                /* 0x29330 */
int gamePrevScene(void);                /* 0x29340 */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
