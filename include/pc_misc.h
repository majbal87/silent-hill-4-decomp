/* Small parts of the PC version (src/pc) that other files call; each part has its own file, named at the divider. There is no prototype for them. */
#ifndef PC_MISC_H
#define PC_MISC_H

/* ---------------------------------------------------------------- place_mark.c: where the player is. Nothing reads the mark */
#define PLACE_MARK_TITLE 1              /* a stage: its number + 2 */
void placeMarkSet(int place);           /* 0x402590 PLACE_MARK_TITLE */
void placeMarkSetStage(int stage);      /* 0x4025a0 */

/* ---------------------------------------------------------------- wait_screen.c: a box that waits for a button. It never comes in this version */
void waitScreenAllow(void);             /* 0x4052d0 these two: whether the box may come */
void waitScreenForbid(void);            /* 0x4052e0 */
void pcMessageUpdate(void);             /* 0x4053d0 at the end of each frame: shows the box if it is needed */

/* ---------------------------------------------------------------- timer.c */
void timerStart(void);                  /* 0x408130 */
int timerGet(float *seconds);           /* 0x408150 seconds since timerStart */

/* ---------------------------------------------------------------- frame_time.c */
void frameSetLimit(int frames);         /* 0x413bb0 has no effect */

/* ---------------------------------------------------------------- options.c: where the player came from */
int gamePrevStage(void);                /* 0x413c10 */
int gamePrevScene(void);                /* 0x413c20 */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
