/* sh4/game/event/event_wake.c: the list of the events about to start. An item, a memo or a text can only start alone: of those the player
   reaches in the same frame the nearest was meant to be kept, but it is the first that is (see EventWakeListAdd).
   GamePlayEventConflictSolveAndExecute (game_misc.c) then makes the objects. */
#include "game_event.h"

typedef struct _EventWakeWork {                 /* the memory of an object that lives two frames */
    int use;                                    /* 00 */
    int type;                                   /* 04 EVENT_TYPE_... */
    _EventDriver *evdrv;                        /* 08 */
    _EventHitWork *evhit;                       /* 0c 0: started by a call */
    GameObjType gameobj_type;                   /* 10 */
    int no;                                     /* 14 its place in the list */
    struct _EventWakeWork *next;                /* 18 */
} _EventWakeWork;                               /* 1c bytes */
typedef struct {
    _EventWakeWork *top;                        /* 00 */
    _EventWakeWork *last;                       /* 04 */
    int no;                                     /* 08 how many */
    _EventWakeWork *item_add_pt;                /* 0c the item or memo among them, if there is one */
    float item_add_dist;                        /* 10 meant to be how far it is; 0 once there is one */
    _EventWakeWork *text_add_pt;                /* 14 the same for a text */
    float text_add_dist;                        /* 18 */
} _EventWakeHandler;                            /* 0x1c bytes */
typedef struct {
    int etype;                                  /* 0 EVENT_TYPE_... */
    GameObjType gtype;                          /* 4 */
} _EtypeGtype;

static _EventWakeHandler hndl;
static _EtypeGtype etype_gtype_data[] = {
    { EVENT_TYPE_ITEM, GAME_OBJ_TYPE_ITEM },
    { EVENT_TYPE_MEMO, GAME_OBJ_TYPE_MEMOITEM },
    { EVENT_TYPE_TEXT, GAME_OBJ_TYPE_TEXTEVENT },
    { EVENT_TYPE_ETC, GAME_OBJ_TYPE_EVENT }
};
#define ETYPE_GTYPE_MAX (sizeof(etype_gtype_data) / sizeof(etype_gtype_data[0]))
#define DIST_FAR 3.4028235e38f

static GameObjType EventEventtype2Objtype(int etype);

// XBOX 0x000d40f0 PC 0x004d0cb0
void EventWakeHandlerInit(void)
{
    sgQzero(&hndl, sizeof(hndl));
    hndl.item_add_dist = DIST_FAR;
    hndl.text_add_dist = DIST_FAR;
}

// XBOX 0x000d40d0 PC 0x004d0ce0
static void EventAutoDie(sfObj *obj)
{
    obj->step++;
    if (obj->step > 2) sfObjDestruct(obj);
}

/* the linker merged this with EventWakeHandlerInit. The prototype still has a loop over the list here that does nothing */
void EventWakeListClear(void) { EventWakeHandlerInit(); }

/* How far apart two places are. The macro is ours; the prototype has one line at each of the two places.
   XBOX: a macro and not the PC's small function, so that the compiler itself decides at each place what it calls. In the Xbox program the
   first place (an item) calls sgMathAbsF's copy three times and sgMathSqrtF, the second (a text) has the absolute values in place and calls
   sgMathSqrtF; a function forced into the caller has everything in place at both. */
#define EV_DISTANCE(a, b) sgMathSqrtF(sgSquareSum3(sgMathAbsF((a)[0] - (b)[0]), sgMathAbsF((a)[1] - (b)[1]), sgMathAbsF((a)[2] - (b)[2])))

/* Notes the event. Returns 1 if it is noted, 0 if it cannot start now, or if there is one of its kind already.
   BUG (original): a nearer one was meant to take the place of a farther one, but the distance is only measured when there is one already: the first
   is noted with 0, and nothing is nearer than that. So of two things within reach Henry takes the one that stands first in the scene's list. */
// XBOX 0x000d41d0 PC 0x004d0db0
int EventWakeListAdd(_EventDriver *evdrv, _EventHitWork *evhit, int etype)
{
    _EventWakeWork *ew;
    sgVec4 ppos;
    float dist = 0.0f;
    int nottori = 0;                            /* 1: takes the place of a farther one */
    GameObjType gameobj_type;
    sfObj *optr;

    gameobj_type = EventEventtype2Objtype(etype);
    if (GameSetNextStageSceneCheck() == 1) return 0;
    switch (gameobj_type) {
    case GAME_OBJ_TYPE_ITEM:
    case GAME_OBJ_TYPE_MEMOITEM:
    case GAME_OBJ_TYPE_TEXTEVENT:
        if (EventHandlerGet()->drive_text) return 0;
        break;
    }
    if (gameobj_type == GAME_OBJ_TYPE_ITEM || gameobj_type == GAME_OBJ_TYPE_MEMOITEM) {
        if (hndl.item_add_pt) {
            PlayerGetPos(ppos, PlayerGetCurrentType());
            dist = 0.0f;
            if (!EV_NO_POINTER(evhit)) dist = EV_DISTANCE(evhit->pos, ppos);
            if (hndl.item_add_dist > dist) {
                ew = hndl.item_add_pt;
                nottori = 1;
            } else {
                return 0;
            }
        }
    } else if (gameobj_type == GAME_OBJ_TYPE_TEXTEVENT) {
        if (hndl.text_add_pt) {
            PlayerGetPos(ppos, PlayerGetCurrentType());
            dist = 0.0f;
            if (!EV_NO_POINTER(evhit)) dist = EV_DISTANCE(evhit->pos, ppos);
            if (hndl.text_add_dist > dist) {
                ew = hndl.text_add_pt;
                nottori = 1;
            } else {
                return 0;
            }
        }
    }
    if (!nottori) {
        optr = sfObjAllocate();
        if (!optr) return 0;
        sfObjConstruct(optr, EventAutoDie);
        ew = (_EventWakeWork *)optr->work;
    }
    ew->use = 1;
    if (gameobj_type == GAME_OBJ_TYPE_ITEM) {
        ew->type = EVENT_TYPE_ITEM;
        hndl.item_add_pt = ew;
        hndl.item_add_dist = dist;
    } else if (gameobj_type == GAME_OBJ_TYPE_MEMOITEM) {
        ew->type = EVENT_TYPE_MEMO;
        hndl.item_add_pt = ew;
        hndl.item_add_dist = dist;
    } else if (gameobj_type == GAME_OBJ_TYPE_TEXTEVENT) {
        ew->type = EVENT_TYPE_TEXT;
        hndl.text_add_pt = ew;
        hndl.text_add_dist = dist;
    } else if (evdrv->file) {
        ew->type = EVENT_TYPE_FILELOAD;
    } else {
        ew->type = EVENT_TYPE_ETC;
    }
    ew->evdrv = evdrv;
    ew->evhit = evhit;
    ew->gameobj_type = gameobj_type;
    if (!nottori) {
        ew->no = hndl.no;
        hndl.no++;
        ew->next = 0;
        if (!hndl.top) {
            hndl.top = ew;
            hndl.last = ew;
        } else {
            hndl.last->next = ew;
            hndl.last = ew;
        }
    }
    return 1;
}

// XBOX 0x000d4120 PC 0x004d0d00
int EventWakeGetAllNum(void) { return hndl.no; }

// XBOX 0x000d4130 PC 0x004d0d10
int EventWakeGetEventType(int no)
{
    _EventWakeWork *ew;
    for (ew = hndl.top; ew; ew = ew->next) {
        if (ew->no == no) return ew->type;
    }
    return EVENT_TYPE_INVALID;
}

// XBOX 0x000d4160 PC 0x004d0d40
sfObj *EventWakeEventObjCreate(int no)
{
    _EventWakeWork *ew;
    for (ew = hndl.top; ew; ew = ew->next) {
        if (ew->no == no) return EventObjCreate(ew->evdrv, ew->evhit, ew->gameobj_type);
    }
    return 0;
}

// XBOX 0x000d41a0 PC 0x004d0d80
int EventObjtype2Eventtype(GameObjType gtype)
{
    int i;
    for (i = 0; i < ETYPE_GTYPE_MAX; i++) {
        if (etype_gtype_data[i].gtype == gtype) return etype_gtype_data[i].etype;
    }
    return EVENT_TYPE_ETC;
}

static GameObjType EventEventtype2Objtype(int etype)
{
    int i;
    for (i = 0; i < ETYPE_GTYPE_MAX; i++) {
        if (etype_gtype_data[i].etype == etype) return etype_gtype_data[i].gtype;
    }
    return GAME_OBJ_TYPE_EVENT;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
