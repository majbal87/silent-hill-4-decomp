/* sh4/sys/apps: what the engine offers to the game: objects (sfObj), memory, lists, the path search, gauges, menus, the controller (SF_PAD_...), and
   the steps of nested jobs. A section for each file.
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the Xbox's
   (tools/xbox/offsets.py).
   Structures the prototype leaves unnamed carry a name of ours. */
#ifndef SYS_APPS_H
#define SYS_APPS_H
#include "sh4.h"
#include "sf_2d.h"
#include "sg_sot.h"         /* the drawing order table */

/* ---------------------------------------------------------------- sf_obj.c: the object system. Nearly everything that acts in a scene is an
   object: characters, items, events, effects. The game's side of it, with the kinds and the threads: game_objs.h */

/* one word of an object's own memory */
typedef union {
    int si;
    unsigned int ui;
    void *pt;
    short ss[2];
    unsigned short us[2];
    char sc[4];
    unsigned char uc[4];
    float f;
    float fv[1];
    int iv[1];
} sfWork;

typedef struct sfObj {
    sfWork fwork[256];                      /* 000 the object's own memory, handed out by sfObjWorkAllocate */
    sfWork *work;                           /* 400 the first word of fwork that is still free */
    void (*func)(struct sfObj *);           /* 404 run every frame; 0: this place in the table is free */
    sfWork *work_pt0;                       /* 408 */
    sfWork *work_pt1;                       /* 40c */
    unsigned short step;                    /* 410 what it is doing; the numbers are those of its function */
    unsigned short step_s;                  /* 412 a step inside the step */
    unsigned short kind;                    /* 414 which one, where several objects share a function. Enemies and some events read it as signed */
    unsigned short pad;                     /* 416 */
    sfWork *sys_work;                       /* 418 these four: game_objs.h */
    sfWork *scene_work;                     /* 41c */
    sfWork *event_work;                     /* 420 */
    sfWork *objhit_work;                    /* 424 */
    void (*destructor)(struct sfObj *);     /* 428 called by sfObjDestruct; 0: none */
    short flag;                             /* 42c bit 0: do not run. Nothing sets it */
    short thread_no;                        /* 42e the group of objects it runs with (sfObjExec), GAME_THREAD_... */
} sfObj;                                    /* 0x430 bytes */

#define SF_OBJ_MAX 300
void sfObjFuncDummy(sfObj *obj);                /* an empty function */
extern __declspec(align(16)) sfObj sf_obj_work[SF_OBJ_MAX];

void sfObjInit(void);
void sfObjExec(int thread_no);
sfObj *sfObjAllocate(void);                     /* a free place, or 0. It is taken only with sfObjConstruct */
void sfObjConstruct(sfObj *obj, void *func);
void sfObjDestruct(sfObj *obj);
void sfObjSetDestructor(sfObj *obj, void (*func)(sfObj *));
void sfObjSetThread(sfObj *obj, int thread_no);
int sfObjWorkRest(sfObj *obj);                  /* the bytes that are left; -1: none */
sfWork *sfObjWorkAllocate(sfObj *obj, int size);                /* size in bytes; 0: there is not so much left */
sfWork *sfObjWorkAllocateAlign16(sfObj *obj, int size);
sfObj *sfObjSearchFunc(void *func);

/* ---------------------------------------------------------------- sf_allocatelist.c: linked lists whose nodes are allocated */

typedef struct {
    char *work_top;                         /* 0 the first node */
    unsigned int size;                      /* 4 a node's size; the pointer to the next node follows it */
    int number;                             /* 8 */
} sfAllocateList;

/* The same with 32 nodes to a block. A block ends with the bits of the nodes in use and the pointer to the next block. */
typedef struct {
    char *work_top;                         /* 0 the first block */
    unsigned int size;                      /* 4 a node's size */
    unsigned int lsize;                     /* 8 a block's size */
    int number;                             /* c */
} sfAllocateList2;

void sfAllocateListConstruct(sfAllocateList *pal, unsigned int size);
void *sfAllocateListAllocate(sfAllocateList *pal);
int sfAllocateListNumber(sfAllocateList *pal);
void *sfAllocateListTop(sfAllocateList *pal);
void *sfAllocateListNext(sfAllocateList *pal, void *pwl);
void sfAllocateListFree(sfAllocateList *pal, void *pwl);
void sfAllocateListAllDestruct(sfAllocateList *pal);
void sfAllocateListMoveToTop(sfAllocateList *dst, sfAllocateList *src, void *pwl);
void sfAllocateListMoveToLast(sfAllocateList *dst, sfAllocateList *src, void *pwl);
void sfAllocateList2Construct(sfAllocateList2 *pal, unsigned int size);
void *sfAllocateList2Allocate(sfAllocateList2 *pal);
void *sfAllocateList2Top(sfAllocateList2 *pal);
void *sfAllocateList2Next(sfAllocateList2 *pal, void *pwl);
void sfAllocateList2Free(sfAllocateList2 *pal, void *pwl);
void sfAllocateList2AllDestruct(sfAllocateList2 *pal);

/* ---------------------------------------------------------------- sf_astar.c: the shortest way between two states (A*) */

typedef struct _sfAsNode {
    unsigned char data[64];                 /* 00 the caller's state */
    float CostFromStart;                    /* 40 */
    float CostToGoal;                       /* 44 */
    float TotalCost;                        /* 48 */
    unsigned char work[64];                 /* 4c */
    struct _sfAsNode *Parent;               /* 8c */
    struct _sfAsNode *next;                 /* 90 */
    unsigned int id;                        /* 94 */
} _sfAsNode;                                /* 0x98 bytes */

typedef float (*sfAsCostFunc)(_sfAsNode *, _sfAsNode *, void *, int);
typedef int (*sfAsStateFunc)(_sfAsNode *, _sfAsNode *, void *, int);

typedef struct {
    void *data;                             /* 000 handed to the five functions */
    int data_size;                          /* 004 */
    _sfAsNode start_state;                  /* 008 */
    _sfAsNode goal_state;                   /* 0a0 */
    sfAsCostFunc GetEstimatedCost;          /* 138 */
    sfAsCostFunc GetCost;                   /* 13c */
    sfAsStateFunc GetNext;                  /* 140 */
    sfAsStateFunc Compare;                  /* 144 */
    sfAsStateFunc IsGoal;                   /* 148 */
    _sfAsNode *found_path;                  /* 14c */
    struct {
        _sfAsNode *open_top;                /* 150 */
        unsigned int open_num;              /* 154 */
        _sfAsNode *closed_top;              /* 158 */
        unsigned int closed_num;            /* 15c */
        unsigned int push_cnt;              /* 160 */
    } list_mng;
} sfAstarWork;                              /* 0x164 bytes */

void sfAstarSearchInit(sfAstarWork *work);
void sfAstarSearchDataSet(sfAstarWork *work, void *data, int data_size);
void sfAsFuncSet_GetEstimatedCost(sfAstarWork *work, sfAsCostFunc f);
void sfAsFuncSet_GetCost(sfAstarWork *work, sfAsCostFunc f);
void sfAsFuncSet_GetNext(sfAstarWork *work, sfAsStateFunc f);
void sfAsFuncSet_Compare(sfAstarWork *work, sfAsStateFunc f);
void sfAsFuncSet_IsGoal(sfAstarWork *work, sfAsStateFunc f);
void sfAsNodeClear(_sfAsNode *node);
void sfAstarSearchClear(sfAstarWork *work);
int sfAstarSearch(sfAstarWork *work);

/* ---------------------------------------------------------------- sf_gauge.c: a value that moves smoothly to its new size */

typedef enum { SF_GAUGE_NORMAL, SF_GAUGE_MINUS, SF_GAUGE_PLUS } sfGaugeStat;
typedef struct {
    float max_val;                          /* 00 */
    float cur_val;                          /* 04 */
    float prev_val;                         /* 08 the value before the last change */
    float d_val;                            /* 0c what is still left of the change; it shrinks to 0 */
    sfGaugeStat stat;                       /* 10 */
    int max_cnt;                            /* 14 frames a change takes */
    int cnt;                                /* 18 frames since then */
} sfGauge;

void sfGaugeConstruct(sfGauge *gauge, float max_val, float cur_val);
void sfGaugeSetMaxCnt(sfGauge *gauge, int cnt);
void sfGaugeSetCurVal(sfGauge *gauge, float val);
sfGaugeStat sfGaugeGetStat(sfGauge *gauge);
void sfGaugeUpdate(sfGauge *gauge);
float sfGaugeGetPrevVal(sfGauge *gauge);
float sfGaugeGetDiffRate(sfGauge *gauge);
float sfGaugeGetCurRate(sfGauge *gauge);
int sfGaugeIsFull(sfGauge *gauge);

/* ---------------------------------------------------------------- sf_list.c: lists linked by number inside one array */

typedef struct { short prev, next; } sfList;    /* begins every node; node 0 is the list's head; prev is -1 in a free node */
typedef struct {
    void *start;                            /* 0 */
    unsigned int size;                      /* 4 a node's size */
    int max;                                /* 8 */
    short free_top;                         /* c the first free node */
    short free_last;                        /* e written once, never read */
} sfListMan;

void sfListInit(sfListMan *listman, void *start, unsigned int size, int max);
short sfListGetLast(sfListMan *listman);
void sfListLinkToTop(sfListMan *listman, short n);
short sfListLinkFreeTop(sfListMan *listman);
int sfListTellFree(sfListMan *listman, short n);

/* ---------------------------------------------------------------- sf_memory.c: memory for small things, 1 MB. sf_memorystack.c: for files and
   other big things, 28 MB (on the PC 64), handed out like a stack */

void sfMemoryInit(void);
void *sfMemorySmallAlloc(unsigned int size);
void sfMemorySmallFree(void *ap);

void sfMemoryStackInit(void);
void sfMemoryStackQuit(void);               /* not in the prototype */
void *sfMemoryStackAlloc(unsigned int size);
void sfMemoryStackFree(void *ptr);
int sfMemoryStackSaveFree(void *ptr);

/* ---------------------------------------------------------------- sf_menu.c: a menu's items and its cursor */

typedef struct _sfMenuObjRect {
    int x, y, w, h;                         /* 00 */
    struct _sfMenuObjRect *next;            /* 10 */
    struct _sfMenuObjRect *prev;            /* 14 */
} _sfMenuObjRect;

typedef struct _sfMenuObj {
    _sfMenuObjRect *atari;                  /* 0 the item's place on the screen ("atari": hit area) */
    short id;                               /* 4 */
    unsigned short flag;                    /* 6 SF_MENU_OBJ_OFF, which nothing sets */
#define SF_MENU_OBJ_OFF 1                   /* cannot be chosen */
    struct _sfMenuObj *next;                /* 8 the items form a ring */
    struct _sfMenuObj *prev;                /* c */
} _sfMenuObj;

/* how the cursor moves: through the list, to the nearest item in that direction (no menu of the game), or freely (ev_panel.c) */
typedef enum { SF_MENU_LINEAR, SF_MENU_ATARI, SF_MENU_CURSOR_POS } sfMenuType;
typedef enum {                              /* nobody gives PAGEUP or PAGEDOWN */
    SF_MENU_UP, SF_MENU_DOWN, SF_MENU_LEFT, SF_MENU_RIGHT, SF_MENU_PAGEUP, SF_MENU_PAGEDOWN, SF_MENU_INVALID_CMD
} sfMenuCmd;
#define SF_MENU_OPT_LOOP 1                  /* past the last item comes the first */

typedef struct {                            /* On the PS2 the enum takes one byte and what follows it lies 2 bytes lower */
    _sfMenuObj *cur;                        /* 00 the chosen item */
    _sfMenuObj *pre;                        /* 04 written, never read */
    _sfMenuObj *top;                        /* 08 the first item shown */
    sfMenuType type;                        /* 0c */
    unsigned short option;                  /* 10 SF_MENU_OPT_... */
    unsigned short num;                     /* 12 items in it */
    unsigned short timer;                   /* 14 not used, nor is the next */
    unsigned char step;                     /* 16 */
    struct {
        int dir;                            /* 18 -1, 0 or 1: how the list has just moved */
        unsigned short flag;                /* 1c 1: more items than are shown at once */
        unsigned short disp_num;            /* 1e so many are shown */
    } scrl;
    _sfMenuObjRect *atari_top;              /* 20 */
    float cursor_x, cursor_y;               /* 24 for SF_MENU_CURSOR_POS */
} sfMenu;                                   /* 0x2c bytes */

_sfMenuObj *sfMenuGetTop(sfMenu *menu);         /* the first item shown; the linker merged it with sfMenuObjGetNext */
_sfMenuObj *sfMenuObjGetNext(_sfMenuObj *obj);
_sfMenuObj *sfMenuObjGetPrev(_sfMenuObj *obj);
short sfMenuObjGetId(_sfMenuObj *obj);
void sfMenuConstruct(sfMenu *menu);
void sfMenuDestruct(sfMenu *menu);
void sfMenuSetXY(sfMenu *menu, short id, int x, int y);
_sfMenuObjRect sfMenuGetRect(sfMenu *menu, short id);
short sfMenuGetId(sfMenu *menu);
void sfMenuSetCurSelId(sfMenu *menu, short id);
void sfMenuSetType(sfMenu *menu, sfMenuType type);
void sfMenuOptionOff(sfMenu *menu, unsigned int opt);
int sfMenuAdd(sfMenu *menu, _sfMenuObjRect rect);
void sfMenuSetDispNum(sfMenu *menu, unsigned short num);
int sfMenuHandle(sfMenu *menu, sfMenuCmd cmd);
void sfMenuSetCursorXY(sfMenu *menu, float x, float y);
void sfMenuGetCursorXY(sfMenu *menu, float *x, float *y);

/* ---------------------------------------------------------------- sf_morphing.c: one picture turning into another */

typedef struct {
    sgTexData *tex;                         /* 00 */
    float (*v)[4];                          /* 04 corner points, 0..1 of the picture */
    unsigned int vertex_num;                /* 08 */
    float u0, v0, u1, v1;                   /* 0c */
    float x, y, w, h;                       /* 1c */
    float ofs_x, ofs_y;                     /* 2c */
    unsigned int cbp;                       /* 34 the color table, 0: none */
    char c_ofs;                             /* 38 */
} sfMorphImage;                             /* 0x3c bytes */

typedef struct {
    sfMorphImage src;                       /* 00 */
    sfMorphImage dst;                       /* 3c */
    float rot;                              /* 78 not used, nor is the next */
    float scale;                            /* 7c */
    unsigned int *index;                    /* 80 three to a triangle */
    unsigned int index_num;                 /* 84 */
    unsigned int morphing_timer;            /* 88 frames the change takes */
    unsigned int timer;                     /* 8c frames since it began */
    float (*rate_func)(int, int);           /* 90 gives 0 to 1 for timer and morphing_timer */
    float rate;                             /* 94 not used */
    unsigned char r, g, b, base_alpha;      /* 98 128: unchanged */
} sfMorph;                                  /* 0x9c bytes */

enum { SF_MORPH_SRC, SF_MORPH_DST };

void sfMorphConstruct(sfMorph *m);
void sfMorphSetSrcVertices(sfMorph *m, float (*src)[4], unsigned int v_num);
void sfMorphSetDstVertices(sfMorph *m, float (*dst)[4], unsigned int v_num);
void sfMorphSetIndices(sfMorph *m, unsigned int *index, unsigned int i_num);
void sfMorphSetXYWH(sfMorph *m, int kind, float x, float y, float w, float h);
void sfMorphSetOffsetXY(sfMorph *m, int kind, float x, float y);
void sfMorphSetUV(sfMorph *m, int kind, float u0, float v0, float u1, float v1);
void sfMorphSetTex(sfMorph *m, int kind, sgTexData *tex);
void sfMorphSetClut(sfMorph *m, int kind, unsigned int cbp, unsigned int c_ofs);
void sfMorphSetMorphTime(sfMorph *m, unsigned int time);
void sfMorphSetRateFunc(sfMorph *m, float (*func)(int, int));
void sfMorphSetColor(sfMorph *m, unsigned char r, unsigned char g, unsigned char b);
void sfMorphSetAlpha(sfMorph *m, unsigned char alpha);
int sfMorphUpdate(sfMorph *m);
void sfMorphTimerClear(sfMorph *m);
void sfMorphDraw(sfMorph *m);
struct IDirect3DTexture8 *sfMorphCapture(float *tex_w, float *tex_h);       /* the picture on the screen; the PS2 gave an sgTexData */
int sfMorphFilter(sfMorph *m);

/* ---------------------------------------------------------------- sf_pad2.c: the controller */

typedef struct {
    unsigned int work;                      /* 00 buttons held */
    unsigned int trg;                       /* 04 went down in this frame: what the game takes as pressed (Pad::read in pc/input.cpp) */
    unsigned int repeat;                    /* 08 the cross and A, B, X, Y: when pressed, and while held again after 17 frames, then in every
                                               third (Pad::updateRepeat; sfPadInit sets it) */
    unsigned int cross_dir;                 /* 0c buttons held, with the left stick counted as the direction buttons */
    unsigned int cross_dir_trg;             /* 10 what went down in this frame, with the left stick counted as the direction buttons */
    struct {
        float lxf, lyf;                     /* 14 left stick, -1..1, right and down are + */
        float power_l;                      /* 1c how far it is pushed, 0..1; the first 48 of 127 steps count as 0 */
        float degree_l;                     /* 20 0..2 pi, 0 is right, a quarter is down: clockwise */
        float rxf, ryf;                     /* 24 right stick */
        float power_r;                      /* 2c */
        float degree_r;                     /* 30 */
    } stick;
} sfPadStatus;                              /* 0x34 bytes */

/* A word of buttons. The names say what the game does with them. In play it asks for its actions by KEY_... instead (GamePadChkTrg, gamemain.h).
   Which button of the gamepad has which bit is shown by MessageChangeButtonIcon (message_handle.c), whose table stands beside the pictures of
   the buttons in fontdata_ex.bin: 1, 2, 4, 8 the cross; 0x10 START, 0x20 BACK, 0x40 and 0x80 the left and the right stick pressed down;
   0x100 A, 0x200 B, 0x400 X, 0x800 Y, 0x1000 the black button, 0x2000 the white one, 0x4000 L, 0x8000 R.
   Only the cross has the PC's bits; the places named below are the Xbox program's. */
#define SF_PAD_UP      1
#define SF_PAD_DOWN    2
#define SF_PAD_LEFT    4
#define SF_PAD_RIGHT   8
#define SF_PAD_CROSS   (SF_PAD_UP | SF_PAD_DOWN | SF_PAD_LEFT | SF_PAD_RIGHT)
#define SF_PAD_CANCEL  0x200                /* on the PC 0x10. Xbox: kcnf_Select (0x119d50), with the sound SE_CANCEL; PhenomDebug (0x145d50) */
#define SF_PAD_ITEM    0x400                /* on the PC 0x20. Only the developers' test menu asks for it: PhenomDebug (0x145d50) */
#define SF_PAD_DECIDE  0x100                /* on the PC 0x40. Xbox: kcnf_Select, with the sound SE_DECISION; EilAnimeTest (0x455f0) */
#define SF_PAD_DEFAULT 0x800                /* in the options: back to the usual values. On the PC 0x80 (Xbox: tested at 0x123124 and 0x1239a0) */

#define SF_PAD_BACK    0x20                 /* not on the PC. Held together with START it is the soft reset (main.c); in the save screen it deletes a
                                               saved game (save_main.c) */
#define SF_PAD_START   0x10                 /* on the PC 0x400. Xbox: misc_TitleHandle (0x128b10) takes a line with it, moviePlay (0x1f030) skips the film */
/* On the PC 0x1000 and 0x4000. How it is known: opt_Select (0x125370) turns to the next page for 0x1000 and to the one before for 0x2000. */
#define SF_PAD_L1      0x2000               /* the page or the memo before; in a fight a jump to the left */
#define SF_PAD_R1      0x1000               /* the next one; a jump to the right */

/* no 0: all four controllers together. Any other number gives 0; only the two of the right stick then answer for that controller. Two calls ask for 1
   and get 0: in the list of saved games (save_main.c) and in PhenomDebug (phenom_control.c). All others ask for 0. */
void sfPadActuatorRun(int port_no, int act_no, int level, float time);
void sfPadActuatorStop(int port_no, int act_no);
void sfPadActuatorStopAll(void);
void sfPadInit(void);
void sfPadRead(void);
unsigned int sfPadGet(int no);
unsigned int sfPadGetTrigger(int no);       /* those that went down in this frame */
unsigned int sfPadGetRepeat(int no);
unsigned int sfPadGetForMenu(int no);       /* this and the next: the left stick counts as the direction buttons */
unsigned int sfPadGetTriggerForMenu(int no);
float sfPadGetAnalogLX(int no);
float sfPadGetAnalogLY(int no);
float sfPadGetAnalogRX(int no);
float sfPadGetAnalogRY(int no);

/* ---------------------------------------------------------------- sf_pathfind.c: ways through the map */

typedef enum {
    SF_STAGE_PATH, SF_DETAIL_PATH, SF_GHOST_POINT, SF_WARP_POINT, SF_PATH_TYPE_NUM,
    SF_BLUE_PATH = 0, SF_RED_PATH, SF_GREEN_POINT, SF_YELLOW_POINT      /* the same four by the color they have in the developers' editor */
} sfPathType;

typedef union {
    float vec[4];
    struct {
        float x, y, z;
        char scene[2];                      /* c the rooms it belongs to: a door has two; -1: none */
        char attr;                          /* e SF_PATH_ATTR_END */
        char padding;
    } val;
} sfPathPoint;                              /* 0x10 bytes */
#define SF_PATH_ATTR_END 4                  /* the way ends here */
#define SF_PATH_MAX 32

typedef struct {                            /* a way found */
    sfPathPoint path[SF_PATH_MAX];          /* 000 */
    int path_num;                           /* 200 */
    sfPathType type;                        /* 204 */
} sfPath;                                   /* 0x208 bytes: 8 of padding at the end */

void sfPathRedDataSet(void *addr);
void sfPathBlueDataSet(void *addr);
void sfPathGreenDataSet(void *addr);
void sfPathYellowDataSet(void *addr);
void sfPathClear(void);
int sfPathGetSceneNoFromV(sfPathPoint *v, int no);
void sfPathCopyVec(float *dst, sfPathPoint *point);
int sfPathGetNPath(sfPath *path);
void sfPathGetNthPoint(sfPathPoint *dst, sfPath *path, int index);
int sfPathGetNearestStagePoint(float *dst, float *from, float *offset, int current_scene);
int sfPathSearchStagePath(sfPath *result, float *start, float *goal);
int sfPathSearchStagePathByScenePos(sfPath *result, float *start_pos, int start_scene, float *goal_pos, int goal_scene);
int sfPathSearchDetailPath(sfPath *result, float *start, float *goal);
int sfPathReSearchDetailPath(sfPath *path, int cur_index, float *goal);
int sfPathGetDetailPointNum(void);
void sfPathGetDetailPointPos(float *dst, int n);
int sfPathGetGhostPointNum(void);
void sfPathGetGhostPoint(sfPathPoint *dst, int n);
int sfPathGetWarpPointNum(void);
void sfPathGetWarpPointPos(float *dst, int n);

/* ---------------------------------------------------------------- sf_step.c: which step each level of a nested job is at */

#define SF_STEP_LEVEL_MAX 15
void sfStepInit(void);
void sfStepPush(void);
void sfStepPop(void);
int sfStepGet(void);
void sfStepSet(int value);
void sfStepUp(void);

/* ---------------------------------------------------------------- sf_ot.c: the PS2's drawing order table and packet buffer. Packets
   are still made, but nothing here reaches the screen */

void sfOtSendAll(void);
void *sfOtPacketBufferGet(void);            /* the place for the next packet */
int sfOtPacketBufferFix(int size);          /* keeps it, when it is written */
sgSot *sfOtSotWork(void);
void sfOtInit(void);
void sfOtReset(void);

/* ---------------------------------------------------------------- sf_printf.c */

void sfPrintfEXT(char *format, ...);            /* empty in the shipped game */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
