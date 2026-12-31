/* what the own files of the two 64-bit trials share */
#ifndef TRIAL_H
#define TRIAL_H
#include <windows.h>
#ifdef __cplusplus
extern "C" {
#endif
/* system.c */
void *window_memory(size_t size);               /* cleared memory above 4 GB and below 8 GB; port64.h says why there. It is never given back */
extern int files_opened, files_missing;
/* start.c */
extern int trial_frame, trial_frames;           /* the frame that runs, from 1 on (0: the start); how many shall run */
void trial_begin(int argc, char **argv);        /* reads the command line, goes to the game's folder, watches for crashes */
void trial_before_frame(void);                  /* goes to the wanted scene */
void trial_after_frame(void);                   /* says where the game stands, if that has changed */
void trial_end(void);                           /* the summary; ends the program */
void trial_stick(short *x, short *y);           /* the stick, up is +: pushed forward, with turns, from frame 400 on if a scene was asked for */
long nothing_done(const char *name);            /* for a function that only answers 0: trial_end names all that were asked */
#define NOTHING(name) long name() { static const char text[] = #name; return nothing_done(text); }
/* each trial's picture file */
void picture_report(void);
#ifdef __cplusplus
}
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
