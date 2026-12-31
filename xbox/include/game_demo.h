/* sh4/game/gamemain/demo: the cutscenes. game_demo.c plays them ("demos"; its functions are in gamemain.h); this folder says what else happens in
   each: its objects and effects (demo_event*.c), its files, its subtitles, its fog. An event starts a demo with ev_demo_... of game_event.h.
   Names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the Xbox's (tools/xbox/offsets.py
   checks them). */
#ifndef GAME_DEMO_H
#define GAME_DEMO_H
#include "gamemain.h"
#include "game_effect.h"
#include "game_filter.h"
#include "sys_storage.h"

/* ---------------------------------------------------------------- demo_param.c */

typedef struct {                                /* what a demo is set to */
    short demo_id;                              /* 0 */
    unsigned char clip;                         /* 2 what is nearer than this is not drawn */
    unsigned char color_r, color_g, color_b;    /* 3 the fog */
    unsigned short near_, far_;                 /* 6 where it begins, and where it is as thick as it gets */
    unsigned char near_value, far_value;        /* a how thick it is there */
} DemoParam;                                    /* 0xc bytes */
DemoParam GetDemoParam(int demo_id);

/* ---------------------------------------------------------------- demo_event.c */

/* What happens in one demo beside its film. Any of the four may be 0. They get an empty object made for the demo (DemoGetEventOBj), for their own use;
   most have no use for it. */
typedef struct {
    int demo_id;                                /* 00 */
    void (*init)(sfObj *);                      /* 04 before the first frame */
    void (*exec)(sfObj *);                      /* 08 every frame in which the demo goes on */
    void (*end)(sfObj *);                       /* 0c */
    void (*draw)(sfObj *);                      /* 10 after the scene is drawn */
} DemoEventTable;                               /* 0x14 bytes */
typedef void (*DemoEventFunc)(sfObj *);
void DemoEventInit(int demo_id);                /* these four: called by game_demo.c */
void DemoEventExec(int demo_id);
void DemoEventEnd(int demo_id);
void DemoEventDraw(int demo_id);
int DemoEventJustTime(int time);                /* 1: the demo has reached this frame since the game's last frame */
int DemoEventDuringTime(int start_time, int end_time);          /* 1: the demo is between these frames */

/* ---------------------------------------------------------------- demo_event_cmn.c: what several demos share. The functions with empty brackets take
   nothing, but some callers give them the object */

void DemoEventInitStageStart();
void DemoEventEndStageStart();
void DemoEventDrawStageStart(void);             /* the picture is blurred at first and grows clear in 200 frames */
void DemoEventStageFinishSetTime(int time);     /* so many frames before the end DemoEventDrawStageFinish begins */
void DemoEventEndStageFinish();
void DemoEventDrawStageFinish(void);            /* the grain grows until the end */
/* "okimono": an ornament; here any object that the demo's film does not know. It only stands there, unless the demo's own functions move it (the fans,
   demo 26). mdl, tex, sdw: files of its model, texture and shadow (0: none) */
sfObj *DemoEventSetOkimono(unsigned int mdl, unsigned int tex, unsigned int sdw, float *pos, float *rot);
sfCharacter *DemoEventGetOkimonoChara(sfObj *obj);

/* ---------------------------------------------------------------- demo_event_*.c: one file for each stage. bd the building, cm the apartment house
   of the past, ep the endings, fr the forest, hs the hospital, ie the houses, ls the last stage, mz the water prison, rl Henry's flat,
   sb the subway. The number is the demo's */

extern DemoEventTable demo_event_bd034, demo_event_bd036, demo_event_bd037, demo_event_bd039;
extern DemoEventTable demo_event_ls069, demo_event_ls070, demo_event_ep071;
extern DemoEventTable demo_event_fr009, demo_event_fr012, demo_event_fr017, demo_event_fr018;
extern DemoEventTable demo_event_hs038, demo_event_hs040;
extern DemoEventTable demo_event_ie019, demo_event_ie021, demo_event_cm022, demo_event_cm023, demo_event_cm024, demo_event_cm025,
    demo_event_cm026, demo_event_cm065;
extern DemoEventTable demo_event_mz010, demo_event_mz011, demo_event_mz013, demo_event_mz014, demo_event_mz015, demo_event_mz016,
    demo_event_mz030, demo_event_mz033, demo_event_mz067, demo_event_mz088;
extern DemoEventTable demo_event_rl045, demo_event_rl046, demo_event_rl047, demo_event_rl048, demo_event_rl049, demo_event_rl050,
    demo_event_rl054, demo_event_rl055, demo_event_rl056, demo_event_rl057, demo_event_rl058, demo_event_rl059, demo_event_rl060,
    demo_event_rl061, demo_event_rl062, demo_event_rl063, demo_event_rl064, demo_event_rl066, demo_event_rl074, demo_event_rl075,
    demo_event_rl079, demo_event_rl087, demo_event_rl101, demo_event_rl102, demo_event_rl103, demo_event_rl104, demo_event_rl105,
    demo_event_rl106, demo_event_rl107, demo_event_rl108, demo_event_rl109, demo_event_rl110, demo_event_rl111, demo_event_rl112,
    demo_event_rl113, demo_event_rl114, demo_event_rl115, demo_event_rl116, demo_event_rl117, demo_event_rl118, demo_event_rl119,
    demo_event_rl120, demo_event_rl121, demo_event_rl122, demo_event_rl123, demo_event_rl124, demo_event_rl125, demo_event_rl126,
    demo_event_rl127, demo_event_rl128, demo_event_rl129, demo_event_rl130, demo_event_rl131, demo_event_rl132, demo_event_rl133,
    demo_event_rl134, demo_event_rl135, demo_event_rl136, demo_event_rl137, demo_event_rl138, demo_event_rl139, demo_event_rl140,
    demo_event_rl141, demo_event_rl142, demo_event_rl143, demo_event_rl144, demo_event_rl145, demo_event_rl146, demo_event_rl147,
    demo_event_rl148, demo_event_rl149, demo_event_rl150;
extern DemoEventTable demo_event_sb001, demo_event_sb002, demo_event_sb004, demo_event_sb006, demo_event_sb007;

/* demo_event_rl.c: where the camera of the two peepholes stands, for the event files */
void peepdoor_get_camera_vwm(float vwm[4][4]);
void peeproom_get_camera_vwm(float vwm[4][4]);

/* ---------------------------------------------------------------- demo_file.c */

void DemoGetFileName(int demo_id, char *name);
int DemoGetFileNumber(int demo_id);
int DemoGetADXNumber(int demo_id);              /* its sound; 0: none */

/* ---------------------------------------------------------------- demo_message.c */

void DemoMessage(int demo_id);                  /* each frame: shows the subtitle that is due */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
