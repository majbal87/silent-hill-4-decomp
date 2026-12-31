/* sh4/game/event: the events: everything that happens at a place, at a time or when an item is used: texts, items lying about, memos, doors,
   scenes of the story. Every level's own events (sh4/game/event/3ldk0, subway0...) stand on this.
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the Xbox's
   (tools/xbox/offsets.py checks them).

   How an event runs. An event is an _EventDriver (gamemain.h), a variable of its own in its level's files: its number, the function that says
   whether it may start, and the functions that begin, run, draw and end it. An event starts when the player is at its place (event_hit.c), when an
   item is used (EventTriggerCheckItemUse), or by a call (EventDriverWakeUpEvent). It is then noted in a list (event_wake.c); game_misc.c, which
   may still pass over it, makes an object for it (event_obj.c), which carries an _EventController with the event's own copy of the driver, the
   _EventInst.

   How to add one: the _EventDriver in the level's file, its declaration in ev_<level>.h; its number, if it needs flags, in the level's
   event_flag_table_*.c (ev_flags.h); its place in scene_obj_data_<level>.c, with EVENT(...) (scene_obj_data.h). What the program says stands in
   msg_ev_<level>.c (game_message.h). Demos and films: ev_cmn_demo.c, below. */
#ifndef GAME_EVENT_H
#define GAME_EVENT_H

#include "player.h"
#include "game_message.h"
#include "game_camera.h"
#include "game_room.h"
#include "sys_storage.h"
#include "game_misc_item.h"
#include "game_misc.h"
#include "sg_emrender.h"

/* Is there no pointer? The mask leaves out the bits with which the PS2 marks uncached memory. */
#define EV_NO_POINTER(p) (((unsigned int)(p) & 0x4fffffff) == 0)

typedef int (*EventFunc)(sfObj *);              /* An event's functions get its object. exec and end: 1: done */

/* ---------------------------------------------------------------- event_driver.c: the fields of an _EventDriver (gamemain.h), and starting one */

#define EVENT_VAL_MAX 4                         /* places of _EventDriver.val */
int EventDriverEvnum(_EventDriver *evdrv);
EventFunc EventDriverTriggeCheckFunc(_EventDriver *evdrv);        /* "Trigge" is the developers' */
EventFunc EventDriverInitFunc(_EventDriver *evdrv);
EventFunc EventDriverExecFunc(_EventDriver *evdrv);
EventFunc EventDriverDrawFunc(_EventDriver *evdrv);
EventFunc EventDriverEndFunc(_EventDriver *evdrv);
unsigned int *EventDriverFileList(_EventDriver *evdrv);
sfWork EventDriverVal(_EventDriver *evdrv, int num);
void EventDriverSetVal(_EventDriver *evdrv, int num, sfWork uni);
void EventDriverSetSelfAtTrgchk(_EventDriver *evdrv);
_EventDriver *EventDriverSelfAtTrgchk(void);    /* for a trgchk function: the event it is asked about */
/* Start an event. trgchk 1: only if its flags and its own trgchk function allow it. The first two only note it (1: noted), as an event and as a text;
   the third begins it at once */
int EventDriverWakeUpEvent(_EventDriver *evdriver, int trgchk);
int EventDriverWakeUpEventText(_EventDriver *evdriver, int trgchk);
sfObj *EventDriverWakeUpEventForce(_EventDriver *evdrv, int trgchk);

/* two usual events: a text that is read, and an item or a memo that lies there (event_hit.c asks for those by itself). msg: a message program */
#define EV_TEXT(no, msg) { no, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)(msg) } }
#define EV_ITEM(no, msg) { no, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)(msg) } }

/* ---------------------------------------------------------------- event_inst.c: a running event */

enum {                                          /* _EventInst.attr. Named after the functions that set them */
    EV_ATTR_FADE_OUT = 2,                       /* the picture goes dark before the event begins */
    EV_ATTR_FADE_IN = 4,                        /* and comes back after it */
    EV_ATTR_MULTI = 8,                          /* it may be started again while it runs; no function here sets it */
    EV_ATTR_NO_FINISH_FLAG = 0x10,              /* its flags are not set when it ends */
    EV_ATTR_PLAYER_STOP = 0x20,
    EV_ATTR_PLAYER_MATCHLESS = 0x40,            /* nothing can hurt the player */
    EV_ATTR_SUBTITLE_DISABLE = 0x100,           /* no subtitles of PlayableSubtitle... meanwhile */
    EV_ATTR_GUI_OFF = 0x200,
    EV_ATTR_SIT_ROT_MESSAGE = 0x400,            /* the player turns to the thing, and bends down if it lies low */
    EV_ATTR_GUI_NOT_ON_AT_END = 0x800,
    EV_ATTR_SIT_MESSAGE = 0x1000,               /* he only bends down, if it lies low */
    EV_ATTR_GUI_ON = 0x2000
};
typedef struct {
    _EventDriver evdrv;                         /* 00 */
    unsigned int attr;                          /* 2c EV_ATTR_... */
    EventFunc drawaf;                           /* 30 would draw after the filters; nothing sets it */
    EventFunc endexitf;                         /* 34 would be called last of all; nothing sets it */
} _EventInst;                                   /* 0x38 bytes */
void EventInstSetEventNumber(_EventInst *inst, int evnum);
void EventInstSetDataFromDriver(_EventInst *inst, _EventDriver *drv);
int EventInstEventNumber(_EventInst *inst);
EventFunc EventInstInitFunc(_EventInst *inst);
EventFunc EventInstExecFunc(_EventInst *inst);
EventFunc EventInstDrawFunc(_EventInst *inst);
EventFunc EventInstEndFunc(_EventInst *inst);
EventFunc EventInstDrawAfFunc(_EventInst *inst);
EventFunc EventInstEndExitFunc(_EventInst *inst);
unsigned int *EventInstLoadfile(_EventInst *inst);
sfWork EventInstVal(_EventInst *inst, int num);
unsigned int EventInstAttr(_EventInst *inst);
void EventInstSetTriggerCheckFunc(_EventInst *inst, EventFunc func);
void EventInstSetInitFunc(_EventInst *inst, EventFunc func);
void EventInstSetExecFunc(_EventInst *inst, EventFunc func);
void EventInstSetDrawFunc(_EventInst *inst, EventFunc func);
void EventInstSetEndFunc(_EventInst *inst, EventFunc func);
void EventInstSetFileList(_EventInst *inst, unsigned int *filelist);
void EventInstSetValAddr(_EventInst *inst, int num, unsigned int *uni);
void EventInstSetVal(_EventInst *inst, int num, sfWork uni);
void EventInstSetStartFadeOut(_EventInst *inst, int flag);
void EventInstSetEndFadeIn(_EventInst *inst, int flag);
void EventFadeSetFadeOutTime(float time);       /* seconds */
void EventFadeSetFadeInTime(float time);
void EventInstSetFadeflag(_EventInst *inst, int flag);
void EventInstSetDisableFlagSetFinish(_EventInst *inst, int flag);
void EventInstSetPlayerStop(_EventInst *inst, int flag);
void EventInstSetPlayerMathless(_EventInst *inst, int flag);    /* "Mathless" is the developers' */
void EventInstSetPlayerStopMatchless(_EventInst *inst, int flag); /* the player stands still and nothing hurts him */
void EventInstSetSubtitleDisable(_EventInst *inst, int flag);
void EventInstSetGuiDispOff(_EventInst *inst, int flag);
void EventInstSetSitRotMessage(_EventInst *inst, int flag);
void EventInstSetSitMessage(_EventInst *inst, int flag);
void EventInstSetGuiDispOnAtEndDisable(_EventInst *inst, int flag);
void EventInstSetGuiDispOn(_EventInst *inst, int flag);

/* ---------------------------------------------------------------- event_main.c */

typedef struct _EventCtrlLink {                 /* the events that run, in a chain */
    struct _EventCtrlLink *prev;                /* 0 */
    struct _EventCtrlLink *next;                /* 4 */
    void *evctrl;                               /* 8 */
} _EventCtrlLink;
typedef struct {
    _EventCtrlLink header;                      /* 00 the chain's beginning; not an event */
    float fade_out_time;                        /* 0c seconds */
    float fade_in_time;                         /* 10 */
    char drive_text;                            /* 14 1: a text, an item or a memo is shown */
    char drive_demo;                            /* 15 1: an event that loads files runs */
} _EventHandler;                                /* 0x18 bytes */
typedef struct {                                /* behind sfObj.event_work of an event's object */
    _EventDriver *evdriver;                     /* 00 */
    _EventInst evinst;                          /* 04 */
    sfObj *obj;                                 /* 3c */
    _EventCtrlLink evlink;                      /* 40 */
    short step;                                 /* 4c EVOBJ_STEP_... in event_obj.c */
    short loadstep;                             /* 4e */
    unsigned int *loadfile;                     /* 50 */
    unsigned char active;                       /* 54 */
    unsigned char loadend;                      /* 55 */
    unsigned char exec_enable;                  /* 56 */
    short fd_obj_type;                          /* 58 GameObjType of the place that started it */
} _EventController;                             /* 0x5c bytes */
#define EVCTRL(obj) ((_EventController *)(obj)->event_work)
#define EVENT_FILE_END 0x0fffffff               /* ends _EventDriver.file, the list of the files an event needs */

int EventSetDisable(void);                      /* no new event starts */
int EventSetEnable(void);
int EventCheckEnable(void);
void EventHandlerInit(void);
_EventHandler *EventHandlerGet(void);
void EventStageInit(void);
void EventSceneInit(void);
int EventTriggerCheckFlag(_EventDriver *evdrv); /* do the event flags allow it? */
int EventTriggerCheckFunc(_EventDriver *evdriver);      /* does its own trgchk function? */
int EventTriggerCheckItemUse(GameItem item_kind);
void EventFileLoadInit(sfObj *obj);
int EventFileLoad(sfObj *obj);                  /* 1: all there */
int EventFileFree(sfObj *obj);
int EventFuncInit(_EventController *evctrl);
int EventFuncExecute(_EventController *evctrl);
int EventFuncDraw(_EventController *evctrl);
int EventFuncEnd(_EventController *evctrl);
int EventFuncEndExit(_EventController *evctrl);
void EventEndFlagSetFinish(_EventController *evctrl);
int EventCheckEnableEventFunc(_EventController *evctrl);
void EventCtrlLinkResetPtr(void);               /* to go through the chain: this, then EventCtrlLinkGetPtr until it returns 0 */
_EventCtrlLink *EventCtrlLinkGetPtr(void);
void EventCtrlLinkAdd(_EventCtrlLink *evlink, _EventController *evctrl);
void EventCtrlLinkDelete(_EventCtrlLink *evlink);
int EventCheckAlreadyActive(_EventDriver *evdrv);
void EventPreObjExec(void);
void EventPostObjExec(void);
void EventPreObjRender(void);
void EventPostObjRender(void);
void EventDrawAfterfilter(void);

/* ---------------------------------------------------------------- event_wake.c: the events about to start */

enum { EVENT_TYPE_INVALID, EVENT_TYPE_ITEM, EVENT_TYPE_MEMO, EVENT_TYPE_TEXT, EVENT_TYPE_FILELOAD, EVENT_TYPE_ETC, EVENT_TYPE_MAX };
void EventWakeHandlerInit(void);
void EventWakeListClear(void);
int EventWakeListAdd(_EventDriver *evdrv, _EventHitWork *evhit, int etype);     /* etype: EVENT_TYPE_... 1: noted; game_misc.c may refuse it */
int EventWakeGetAllNum(void);
int EventWakeGetEventType(int no);
sfObj *EventWakeEventObjCreate(int no);
int EventObjtype2Eventtype(GameObjType gtype);

/* ---------------------------------------------------------------- event_hit.c: the places where events wait (_EventHitWork in gamemain.h) */

typedef struct {
    _EventHitWork *first_evhit;                 /* 00 */
    _EventHitWork *last_evhit;                  /* 04 */
    short enforce_itemset;                      /* 08 1: the object being made is an enforced item */
    _EventHitWork *lastconst_item;              /* 0c */
    _EnforceItemWork *lastconst_enforce_item;   /* 10 */
} _EventHitHandler;
extern _EventHitHandler evhit_handler;
int EventLevelSetCheck(int level_id);
int EventHitGameobjTriggerItem(sfObj *obj);     /* the item that must be used here; 0: none */
void EventHitHandlerInit(void);
void EventHitConstruct(sfObj *obj);
void EventHitDestruct(sfObj *obj);
void EventExistenceSet(sfObj *obj);
void EventHitExec(sfObj *obj);
void EventHitDraw(sfObj *obj);
int EventExistenceCheck(sfObj *obj);
void EventHitAfSearchListAdd(void);
_EnforceItemWork *EventHitEnforceItem(_EventHitWork *evhit);

/* ---------------------------------------------------------------- event_obj.c: the object of a running event */

typedef struct {
    _EventController evctrl;                    /* 00 */
    _EventHitWork *evhit;                       /* 5c */
} _EventObjWork;                                /* 0x60 bytes */
typedef struct {                                /* what the player does meanwhile: turns to the thing, bends down, stands up, as the event asks */
    sgVec4 pos;                                 /* 00 the thing */
    short step;                                 /* 10 */
    short cancel;                               /* 12 */
    float now_rot;                              /* 14 */
    float trg_rot;                              /* 18 */
    float rot_spd;                              /* 1c radians in a frame */
    short matchless;                            /* 20 1: nothing can hurt him */
    short sitdown;                              /* 22 1: he bends down, or is down */
    short timer;                                /* 24 */
    char end;                                   /* 26 */
    char subject;                               /* 27 1: he does not move: in the flat, and for texts that do not ask for it */
    char rot_msg;                               /* 28 1: he is to turn to the thing */
    char sit_msg;                               /* 29 1: he is to bend down, if it lies less than 45 cm above his feet */
    char after_event_exec;                      /* 2a the event itself is over */
} _EventObjWorkAutoAction;                      /* 0x2c bytes */
typedef struct {
    _EventController evctrl;                    /* 00 */
    _EventHitWork *evhit;                       /* 5c */
    _EventObjWorkAutoAction aact;               /* 60 */
} _EventObjWorkTextEvent;                       /* 0x8c bytes */
typedef struct {
    _EventController evctrl;                    /* 00 */
    _EventHitWork *evhit;                       /* 5c */
    _EventObjWorkAutoAction aact;               /* 60 */
    short item_id;                              /* 8c */
} _EventObjWorkMemoItem;                        /* 0x90 bytes */
typedef struct {
    _EventController evctrl;                    /* 00 */
    _EventHitWork *evhit;                       /* 5c */
    _EventObjWorkAutoAction aact;               /* 60 */
    short item_id;                              /* 8c */
    short serial_no;                            /* 8e */
    short full;                                 /* 90 1: there is no room for the item */
    short full_disp;                            /* 92 */
    _EnforceItemWork *enforce;                  /* 94 */
} _EventObjWorkGetItem;                         /* 0x98 bytes */
_EventInst *EventObjEventinst(sfObj *obj);
_EnforceItemWork *EventObjEnforceitem(sfObj *obj);
sfObj *EventObjCreate(_EventDriver *evdriver, _EventHitWork *evhit, int obj_type);
void EventObjConstruct(sfObj *obj);
void EventObjDestruct(sfObj *obj);
void EventObjExec(sfObj *obj);
void EventObjDraw(sfObj *obj);

/* ---------------------------------------------------------------- text_event.c, get_item.c, memo_item.c */

/* the steps of these events, in tables. They return 1 when done */
int textevent_func_init(sfObj *obj);
int textevent_func_sitdown(sfObj *obj);
int textevent_func_rot(sfObj *obj);
int textevent_func_event_exec(sfObj *obj);
int textevent_func_standup(sfObj *obj);
int textevent_func_end(sfObj *obj);
int textevent_func_cancel(sfObj *obj);
int textevent_subject_func_init(sfObj *obj);
int textevent_detect_cancel();                  /* takes nothing, but is called with the timer: so without (void) */
void TextEventInit(sfObj *obj);
int TextEventMain(sfObj *obj);
void GetItemInit(sfObj *obj);
int GetItemMain(sfObj *obj);
void MemoItemInit(sfObj *obj);
int MemoItemMain(sfObj *obj);

/* ---------------------------------------------------------------- afobj_entry.c: the things the camera of the flat may look at */

void AfObjEntryInit(void);
void AfObjEntryDelete(void);
void AfObjEntryAdd(sfObj *obj);
void AfObjEntryAddMain(void);

/* ---------------------------------------------------------------- demo_mode.c */

void DemoModeEnter(void);                       /* a demo, the window or a peephole: he and the enemies stand still, and the displays are gone */
void DemoModeExit(void);

/* ---------------------------------------------------------------- event_epi.c: the endings (EventEpilogueID: sys_storage_mc.h) */

void EventEpilogueSet(void);                    /* chooses the ending by what the player has done */
void EventEpilogueSetE(void);                   /* the fifth */
#define EPILOGUE_ESCAPE     1                   /* named as ENDING_... in sys_storage_mc.h, whose bits are 1 << these */
#define EPILOGUE_MOTHER     2
#define EPILOGUE_EILEEN     3                   /* her death */
#define EPILOGUE_SACRAMENTS 4
#define EPILOGUE_UFO        5                   /* never reached */
int EventEpilogueID(void);                      /* EPILOGUE_... */
void EventEpilogueSetCostumeChange(void);       /* these two: unlock the other clothes, if the endings reached earn them */
void EventEpilogueSetCynthiaCostumeChange(void);

/* ---------------------------------------------------------------- ev_cmn_func.c: functions for the levels' tables of _EventDriver.
   "mcd" is a message program (message_ctrl_dt.c). "val0": works with the driver's val[0]. More of them in gamemain.h and player.h */

int ev_cmn_exec_dummy(sfObj *obj);              /* a test text until the button is pressed */
int ev_cmn_flagset_val0(sfObj *obj);            /* sets the event flag val[0] */
/* the function's place in the driver is in its name: trgchk, init or exec */
int ev_cmn_trgchk_mcd(sfObj *obj);              /* the picture is not dark and no other stage or scene is about to come */
int ev_cmn_init_mcd_val0(sfObj *obj);           /* begins the message in val[0] */
int ev_cmn_trgchk_not_fadeblack(sfObj *obj);
int ev_cmn_trgchk_unlock_val2(sfObj *obj);      /* as ev_cmn_trgchk_mcd, and the event flag val[2] is not set */
int ev_cmn_objhit_checkfunc_item(void *obj);    /* the same as ev_cmn_trgchk_mcd; for _ObjHitData.check_func (HIT_CHECK in the lists) */
int ev_cmn_init_mcd_val0_sitrot(sfObj *obj);    /* begins it, and the player turns to the thing and bends down, if it lies low */
int ev_cmn_init_mcd_val0_sit(sfObj *obj);       /* the same without turning */
int ev_cmn_exec_mcd(sfObj *obj);                /* 1: the message is over */
int ev_cmn_init_unlock_val0(sfObj *obj);        /* begins the message with the sound of the lock of the door he stands at */
int ev_cmn_exec_unlock_val1_val2(sfObj *obj);   /* the message, then the item val[1] is gone and the event flag val[2] is set */
int ev_cmn_exec_unlock_not_erase_val1_val2(sfObj *obj);        /* the same, but the item stays */
int ev_cmn_exec_item_consume(sfObj *obj);       /* the message, then the item val[1] is gone */
/* one of several messages: val[0] is a list, ended by msg 0; the first whose event flag is not set (or that has none) is shown */
typedef struct {
    unsigned int *msg;                          /* 0 */
    short flag;                                 /* 4 0: none */
} _MessageList;                                 /* 0x8 bytes */
int ev_cmn_trgchk_mcd_msg_list(sfObj *obj);
int ev_cmn_init_mcd_msg_list(sfObj *obj);
extern unsigned int blank_loadfiles[];          /* an empty list of files: an event with it counts as one that loads files */

/* a character that stands in the scene, for an object of the scene's list; everything lies behind sfObj.work_pt1 */
typedef struct {
    int model_id, emt_id, kage_id, anim_id;     /* files: model, texture, shadow ("kage"), animation; the last two may be 0 */
} _evBgCharData;                                /* 0x10 bytes */
typedef struct {
    sfCharacter chara;                          /* 000 */
    sfAnimeControl *anime;                      /* 0f0 */
    sfCldObject cld_obj;                        /* 100 */
    int now_slot;                               /* 140 */
    int old_slot;                               /* 144 */
} _evCmnBgChar;                                 /* 0x150 bytes */
int ev_cmn_bg_char_init(sfObj *obj, _evBgCharData *dt);
int ev_cmn_bg_char_exec(sfObj *obj);
int ev_cmn_bg_char_draw(sfObj *obj);            /* nothing: the game draws the character */
int ev_cmn_bg_char_end(sfObj *obj);
sfCharacter *ev_cmn_bg_char_GetInst(sfObj *obj);
int ev_cmn_bg_char_SetPos(sfObj *obj, float *pos);
int ev_cmn_bg_char_SetRot(sfObj *obj, float *rot);
int ev_cmn_bg_char_DispSwitch(sfObj *obj, int sw);
int ev_cmn_bg_char_SetAnim(sfObj *obj, int anim_id);
int ev_cmn_bg_char_SetAnimDelay(sfObj *obj, int anim_id, float timer);  /* blends to it in timer seconds */
float ev_cmn_bg_char_GetAnimFrame(sfObj *obj);
/* the same for a thing without a skeleton */
typedef struct {
    int model_id, emt_id, GB_emt_id;            /* files: model, texture, the texture it shares; the last may be 0 */
} _evCmnBgObjData;                              /* 0xc bytes */
typedef struct {
    sgEMModel emmodel;                          /* 00 */
    sgBone bone;                                /* 20 */
} _evCmnBgObj;                                  /* 0x90 bytes */
int ev_cmn_bg_obj_init(sfObj *obj, _evCmnBgObjData *dt);
int ev_cmn_bg_obj_exec(sfObj *obj);
int ev_cmn_bg_obj_draw(sfObj *obj);
int ev_cmn_bg_obj_end(sfObj *obj);
int ev_cmn_bg_obj_SetRot(sfObj *obj, float *rot);

/* out to the spiral stairs; the last one is in no scene's list */
extern _EventDriver ev_goto_spiral_with_eileen, ev_goto_spiral_non_eileen, ev_goto_spiral_elevator_with_eileen;
extern _EventDriver ev_water0_get_underground_key;
void EvGetUndergroundKey(void);                 /* water prison: Henry gets the key to the cellar, with its message, if he has not had it */
void WakuupDemoSetEnable(void);                 /* the next arrival in the flat begins with a demo: Henry wakes up. "Wakuup": theirs */
void WakuupDemoSetDisable(void);
int WakuupDemoCheckEnable(void);
extern int pcUndergroundKeyEvent;               /* 1: that is asked for, but has not begun (common/step.c) */
void WakedemoSetNextPlayerPositionRot(void);
void St03GotoMz43SetPlayerPos(void);
/* the six red papers in the crack of the door of room 302, and their pages in the flat (EVENT_PAPER_1_IN_DOOR ...) */
#define RED_PAPER_1   0
#define RED_PAPER_2   1
#define RED_PAPER_3   2
#define RED_PAPER_4   3
#define RED_PAPER_5   4
#define RED_PAPER_6   5
#define RED_PAPER_NUM 6
int ev_cmn_redpaper_is_disp_ok(int no);         /* no: RED_PAPER_... 1: it is there, and Henry has not taken its page yet */

/* ---------------------------------------------------------------- ev_cmn_demo.c: for events that play a demo or a film (val[0]: which) */

void SetDemoDefViewAngle(void);                 /* keeps the camera's view angle of now */
float GetDemoDefViewAngle(void);
void DemoAutoFade(void);
int ev_demo_trgchk(sfObj *obj);                 /* always 1 */
int ev_demo_init(sfObj *obj);
int ev_demo_exec(sfObj *obj);
int ev_demo_exec_nfade(sfObj *obj, float in, float out);        /* not for a table: called with the times of the darkness, in seconds */
int ev_demo_draw(sfObj *obj);                   /* nothing */
int ev_demo_end(sfObj *obj);
void ev_demo_set_hit(float *pos, float scale, float rot);
void ev_demo_remove_hit(void);
int ev_movie_init(sfObj *obj);
int ev_movie_exec(sfObj *obj);
int ev_movie_draw(sfObj *obj);
int ev_movie_end(sfObj *obj);

/* ---------------------------------------------------------------- ev_3ldk_save.c, ev_cmn_itembox.c: the save point and the chest in the flat */

extern _EventDriver ev_save_point, ev_itembox;
int ev3ldkSaveExecEnding(void);

/* ---------------------------------------------------------------- ev_panel.c: a panel of buttons: the two locks with numbers (ev_building0_etc.c,
   ev_water0_etc.c) and the telephone of the flat (ev_3ldk0_etc.c). What is pressed is shown with MES_DIGIT_0 and MES_KEY_... of game_message.h */

#define PANEL_KEY_MAX    12                     /* of the locks: 0 to 9, then two that are drawn and cannot be pressed */
#define PANEL_BUTTON_MAX 10                     /* those that can */
#define PANEL_FIGURES    4                      /* an answer has so many */
/* XBOX: four shorts, 8 bytes, as on the PS2; the PC has four floats. Known from ev_panel_init (0xd1810), which reads them with movsx and steps by 8,
   and from the three lists of buttons in the Xbox program's data (the telephone's at 0x2ac360: 12 entries of 8 bytes). */
typedef struct { short x, y, w, h; } EvPanelButton;     /* 8 bytes */
typedef struct {
    sfMenu menu;                                /* 00 each button is an item of it */
    char result_stack[16];                      /* 2c the buttons pressed; -1: none */
    unsigned char max_figure;                   /* 3c how many make an answer */
    unsigned char cur_figure;                   /* 3d */
    unsigned char number_disp_ok;               /* 3e */
} EvPanel;                                      /* 0x40 bytes */
int ev_panel_init(EvPanel *pnl, EvPanelButton *button, int button_num, int max_figure);
#define PANEL_GOES_ON  0
#define PANEL_FULL     1                        /* as many buttons as an answer has were pressed */
#define PANEL_QUIT     (-1)                     /* the player breaks off */
int ev_panel_exec(EvPanel *pnl);                /* PANEL_GOES_ON, _FULL or _QUIT */
void ev_panel_get_result(EvPanel *pnl, char *dst);
int ev_panel_get_id(EvPanel *pnl);              /* the button under the cursor; -1: none */
int ev_panel_check_answer(EvPanel *pnl, char *ans);
void ev_panel_set_cursor_pos(EvPanel *pnl, float x, float y);
void ev_panel_get_cursor_pos(EvPanel *pnl, float *x, float *y);
void ev_panel_end(EvPanel *pnl);

/* ---------------------------------------------------------------- message programs: msg_ev_common.c here, msg_ev_<level>.c in each level */

/* A program is a list of words: MCD_... commands (game_message.h), numbers, addresses. The two commonest shapes: */
/* one text: the pack, its number there */
#define MSG_TEXT(pack, msg) { MCD_FUNC_PACK, pack, MCD_MSG_SUBTITLES, msg, MCD_GO_END, MCD_LIST_END }
/* a question (yes: the sound of taking, the second text, the item; no: nothing) */
#define MSG_GET_ITEM(pack, question, got, item) { \
    MCD_FUNC_PACK, pack, MCD_MSG_SELECT, question, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetIgetSound, \
    MCD_ANSWER_0, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END, MCD_MSG_SUBTITLES, got, MCD_FUNC_GET_ITEM, item, MCD_GO_END, MCD_LIST_END }
int Room302EntranceOpen(void);                  /* 1: the front door of room 302 stands open */
extern sfObj *mcd_obj;                          /* the event whose program runs; for functions called by a program */
/* more MsgCommon_...: gamemain.h */
extern unsigned int MsgCommon_QustionEnterHole[], MsgCommon_ItemFull[], MsgCommon_NotWorrisome[], MsgCommon_DontCare[],
                    MsgCommon_CantUse[], MsgCommon_EileenCantPlaced[], MsgCommon_DummyQustionGet[], MsgCommon_QustionGetSilverBullet[],
                    MsgCommon_QustionGetCandle[], MsgCommon_QustionGetMedallion[], MsgCommon_QustionGetBulletS[],
                    MsgCommon_QustionGetBulletL[], MsgCommon_QustionGetRedChrism[], MsgCommon_QustionGetLoadsPrayer[],
                    MsgCommon_QustionGetHealthDrink[], MsgCommon_QustionGetFirstAid[], MsgCommon_QustionGetAmple[],
                    MsgCommon_QustionGetCutter[], MsgCommon_QustionGetBat[], MsgCommon_QustionGetDriver[], MsgCommon_QustionGetSpoon[],
                    MsgCommon_QustionGet3rdIron[], MsgCommon_QustionGet4shIron[], MsgCommon_QustionGet5thIron[],
                    MsgCommon_QustionGet6thIron[], MsgCommon_QustionGet7thIron[], MsgCommon_QustionGet8thIron[],
                    MsgCommon_QustionGet9thIron[], MsgCommon_QustionGetPitchingWedge[], MsgCommon_QustionGetSandWedge[],
                    MsgCommon_QustionGetPutter[], MsgCommon_QustionGetDriver_Broken[], MsgCommon_QustionGetSpoon_Broken[],
                    MsgCommon_QustionGet3rdIron_Broken[], MsgCommon_QustionGet4shIron_Broken[], MsgCommon_QustionGet5thIron_Broken[],
                    MsgCommon_QustionGet6thIron_Broken[], MsgCommon_QustionGet7thIron_Broken[], MsgCommon_QustionGet8thIron_Broken[],
                    MsgCommon_QustionGet9thIron_Broken[], MsgCommon_QustionGetPitchingWedge_Broken[],
                    MsgCommon_QustionGetSandWedge_Broken[], MsgCommon_QustionGetPutter_Broken[], MsgCommon_QustionGetWine[],
                    MsgCommon_QustionGetBrokenWine[], MsgCommon_QustionGetStangun[], MsgCommon_QustionGetSpray[],
                    MsgCommon_QustionPipe[], MsgCommon_QustionGetFinisherEnforce[], MsgCommon_QustionGetFinisher[],
                    MsgCommon_QuestionMetalBat[], MsgCommon_QuestionChainsaw[], MsgCommon_QuestionBrownJack[],
                    MsgCommon_QuestionChain[], MsgCommon_QuestionRevolver[], MsgCommon_QuestionSubMachineGun[],
                    MsgCommon_QuestionHorseWhip[], MsgCommon_QuestionDirtyStone1[], MsgCommon_QuestionDirtyStone2[],
                    MsgCommon_QuestionDirtyStone3[], MsgCommon_QuestionDirtyStone4[], MsgCommon_QuestionDirtyStone5[],
                    MsgHome0_ie22_porno[], MsgHome0_ie22_floor[], MsgHome0_ie22_desk[], MsgHome0_ie22_report[],
                    MsgHome0_ie03_doorplate[], MsgHome0_ie03_end_of_the_holl[], MsgHome0_ie11_end_of_the_holl[],
                    MsgHome0_ie07_uniform[], MsgHome0_ie08_speeker[], MsgHome0_ie08_turntable[], MsgHome0_ie08_rack[],
                    MsgHome0_ie04_light[], MsgHome0_ie05_lamp[], MsgHome0_ie06_bookrack[], MsgHome0_ie06_gun_1st[], MsgHome0_ie06_gun[],
                    MsgHome0_ie06_target[], MsgHome0_ie18_console[], MsgHome0_ie18_tv[], MsgHome0_ie18_bookrack[],
                    MsgHome0_ie18_barbell[], MsgHome0_ie16_toys[], MsgHome0_ie16_bed[], MsgHome0_ie16_wall[], MsgHome0_ie19_kitchen[],
                    MsgHome0_ie19_bottle[], MsgHome0_ie19_bottle_on_the_floor[], MsgHome0_ie19_bottle_in_the_box[],
                    MsgHome0_ie15_plate[];
extern unsigned int MsgCommon_LockedKey[], MsgCommon_OpenKey[], MsgCommon_BrokenKey[], MsgCommon_HardClose[], MsgCommon_BacksideLock[];
extern unsigned int MsgCommon_LadderUp[], MsgCommon_LadderDown[], MsgCommon_LadderUpDown[];

/* ---------------------------------------------------------------- event_misc.c, playable_subtitle.c */

typedef struct { short pack_id; short msg_id; float time; } _SubtitleMessageData;       /* one text and its seconds; pack_id -2 ends the list */
/* subtitles while the player can act. An event gives the list, then calls PlayableSubtitleCall every frame: a frame
   without the call is a pause */
void PlayableSubtitleVariousInit(void);
void PlayableSubtitleHandlerInit(void);
void PlayableSubtitleMessageDataInit(_SubtitleMessageData *msg_dt);
int PlayableSubtitleCall(void);                 /* 1: over */
void PlayableSubtitleMain(void);
void PlayableSubtitleEnd(void);                 /* takes the text away */
int PlayableSubtitleMessageIsEnd(void);
_SubtitleMessageData *PlayableSubtitleMessageData(void);
void PlayableSubtitleMessageSetAlpha(int alpha);
int PlayableSubtitleMessageForceSetByTime(float time);  /* goes to where the list is after this many seconds; 0: past its end */
int EventIsThereSubtitleDisableInActive(void);
void EventActiveTriggerItemKeep(GameItem item);
GameItem EventActiveTriggerItem(void);          /* the item whose use started the event */
void EventWalterKnockdownSetState(void);        /* sets EVENT_WALTER_KNOCKED_DOWN */
enum {                                          /* from where the player last came back to the flat: names the saved games */
    HR3LDK_STAT_NONE,
    HR3LDK_STAT_SUBWAY,
    HR3LDK_STAT_SUBWAY_LATER,
    HR3LDK_STAT_FOREST,
    HR3LDK_STAT_FOREST_LATER,
    HR3LDK_STAT_WATER,
    HR3LDK_STAT_WATER_LATER,
    HR3LDK_STAT_BUILDING,
    HR3LDK_STAT_BUILDING_LATER,
    HR3LDK_STAT_HOSPITAL,
    HR3LDK_STAT_HOME,
    HR3LDK_STAT_OLD_3LDK,
    HR3LDK_STAT_PAST_HOME,
    HR3LDK_STAT_UNDER_HOSPITAL,
    HR3LDK_STAT_UNDER_SUBWAY,
    HR3LDK_STAT_UNDER_FOREST,
    HR3LDK_STAT_UNDER_WATER,
    HR3LDK_STAT_UNDER_BUILDING
};
typedef struct {                                /* where the player was before he came back to the flat, if not through a hole */
    short stage;                                /* 0 */
    short scene;                                /* 2 */
} _Hr3ldkAnotherData;
extern _Hr3ldkAnotherData hr3ldk_another_data;
int ReturnTo3ldkStatus(int stage, int scene, int latter);
int EventMiscReturnTo3ldkStatus(void);          /* HR3LDK_STAT_... */
void EventMiscHr3ldkAnotherDataLoad(void *adr);
void EventMiscHr3ldkAnotherDataSave(void *adr);
void EventInitAll(void);
int EventMiscGetMemoNum(void);                  /* how many memos the player has */

/* ---------------------------------------------------------------- hole_ctrl.c: the holes that lead out of the flat */

void HoleWorkInit(void);
int HoleStageToGo(void);                        /* from the tunnel: the stage and the scene its other end leads to */
int HoleSceneToGo(void);
void HoleMemorize(int stage, int sn);           /* the player has gone into a hole there: he will come out at it again */
void HoleSetAnotherPlayerPositionRot(void);
int HoleAnotherStage(void);                     /* where the hole last used is */
int HoleAnotherScene(void);
int HoleHalfLatterTunnelScene(void);
#define HOLE_LEVEL_NONE     0
#define HOLE_LEVEL_SUBWAY   1                   /* these five: it leads to this new stage */
#define HOLE_LEVEL_FOREST   2
#define HOLE_LEVEL_WATER    3
#define HOLE_LEVEL_BUILDING 4
#define HOLE_LEVEL_HOME     5
#define HOLE_LEVEL_CLOSED   6                   /* the second half of the game */
int HoleBathroomHoleLevel(void);                /* HOLE_LEVEL_...: how large the hole in the bathroom has grown */
void HoleAnotherToHole(void);                   /* from another stage into the tunnel */
void HoleToAnother(int stage, int sn);          /* notes that the tunnel leads from the flat to that place; the caller sends him in */
int HoleReturnTo3ldkStatus(void);
int HoleNotUseTunnle(void);                     /* 1: no hole used yet. "Tunnle" is the developers' */
extern _EventDriver ev_hole_allpurpose;         /* the event of most holes outside the flat: asks, then goes in */
/* used by the levels as they are */
int ev_goto_spiral_with_eileen_init(sfObj *obj);        /* these two: ev_cmn_func.c */
int ev_goto_spiral_with_eileen_exec(sfObj *obj);
int ev_hole_allpurpose_exec(sfObj *obj);

/* ---------------------------------------------------------------- event_camera.c: a fixed camera while the player is in its place (OBJ(EVCAMERA) in
   the lists) */

void EventCameraExec(sfObj *obj);
void EventCameraConstruct(sfObj *obj);
void EventCameraDestruct(sfObj *obj);
void EventCameraDraw(sfObj *obj);

/* ---------------------------------------------------------------- event_eicheck.c */

int EventEileenCheckTalkingPossible(void);      /* 0: an event that loads files still waits in the scene */

/* ---------------------------------------------------------------- event_pause.c */

int EventPauseSet(void);
void EventPauseFuncSet(void (*func)(void));
int EventPauseFuncEnd(void);
void EventPauseReset(void);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
