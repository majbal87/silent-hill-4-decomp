/* sh4/game/room: what is special about single rooms and places of the game. The events of the flat: ev_3ldk0.h.
   - phenom_*.c: the haunted places of Henry's flat in the second half of the game ("phenom": phenomenon).
   - rl00_fridge.c, rl01_tel.c, rl03_wall.c: the refrigerator, the telephone and a wall of the flat.
   - room_outside*.c: the street and the house seen from the flat's windows, with their cars and people.
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's. */
#ifndef GAME_ROOM_H
#define GAME_ROOM_H
#include "player.h"             /* GameItem; includes gamemain.h */
#include "sg_light.h"

/* files */
/* FILE_x: sys_storage_files.h. A source that uses these names includes it itself; why: docs/xbox/open-functions.md, "Ties" */
#define FLAT_GTEX FILE_RLGB                     /* the textures all rooms of the flat share */
#define CAR_FILE(n) (FILE_TW_CARS + ((n) << 16))    /* 0: a texture for all, 1 to 3: textures, 4: textures of the siren's light and the
                                                       window's frame, 5 to 33: models */
#define MOB_FILE(n) (FILE_TW_MOB + ((n) << 16))     /* people. 0 to 2: textures, 3 to 14: models, 15 to 17: how they move */

/* ---------------------------------------------------------------- phenom_control.c: the haunted places. There are 15, in a fixed order. One that has
   started has the strength 10000. After 9000 frames it loses strength by itself, and at any time while a holy candle or the medallion works near it
   (PlayerCurseSetDamageSpot). At 0 it is over. How it ended is counted: the game's ending depends on it. */

enum {                                          /* named after the files */
    PHENOM_CRACK, PHENOM_WINDOW, PHENOM_WINDOW_R, PHENOM_PICT, PHENOM_SOFA, PHENOM_ENT, PHENOM_GHOST, PHENOM_PHONE, PHENOM_DOLL, PHENOM_TV,
    PHENOM_SHADOW, PHENOM_SHOE, PHENOM_CLOCK, PHENOM_FRIGE, PHENOM_SINK, PHENOM_MAX
};
enum { PHENOM_STAT_NONE, PHENOM_STAT_ON, PHENOM_STAT_END };     /* not yet, now, over */
#define PHENOM_STEP_BEGIN 0                     /* sfObj.step of a phenomenon's object: the first; it is set again when the phenomenon is over.
                                                   If a file does anything in the steps after it, it names them; step++ goes from one to the next */
/* PhenomData.room_no: the rooms that can have it */
#define PHENOM_IN_LIVING_ROOM (1 << SCENE_RL00_LIVING_ROOM)
#define PHENOM_IN_BEDROOM     (1 << SCENE_RL01_BEDROOM)
#define PHENOM_IN_BATHROOM    (1 << SCENE_RL02_BATHROOM)
#define PHENOM_IN_STORE_ROOM  (1 << SCENE_RL03_STORE_ROOM)
/* PhenomData.timing: how far the story must be (PhenomUpdate) */
#define PHENOM_FROM_BEGINNING 1                 /* as soon as the flat is haunted */
#define PHENOM_FROM_FOREST    2                 /* EVENT_FR_SECOND_VISIT */
#define PHENOM_AFTER_FOREST   3                 /* EVENT_FR_LEFT_WITH_EILEEN */
#define PHENOM_NEVER          99                /* the right window: it comes with the left one */
#define PHENOM_FILE(n) (FILE_PHE_RL01 + ((n) << 16))   /* file n of the phenomena's archives, for sfFileArcGetAddress */
#define PHENOM_FILE2(n) (FILE_PHE_RL02 + ((n) << 16))
#define PHENOM_LEVEL_MAX 10000.0f

typedef struct {                                /* what is known of a place, always */
    sgVec4 pos0;                                /* 00 where it is */
    sgVec4 spot;                                /* 10 the middle of its curse, where candles and the medallion work on it too: below pos0,
                                                   near the floor */
    float level;                                /* 20 its strength */
    float damage;                               /* 24 how much of it candles and the medallion have taken */
    int stat;                                   /* 28 PHENOM_STAT_... */
    int timer;                                  /* 2c how long it has lasted, in frames */
    int mdl_disp;                               /* 30 0: its model is moved out of sight (for tests) */
} PhenomWork;                                   /* 0x40 bytes */

typedef struct {                                /* behind work_pt0 of its object, while Henry is in the room */
    sgVec4 pos0;                                /* 000 */
    float power;                                /* 010 */
    float rot_y;                                /* 014 */
    int n;                                      /* 018 PHENOM_...; of a doll of phenom_doll.c: its place in sptr */
    int kind;                                   /* 01c which part, where a phenomenon has several (named in its file); of a window: how it jumps */
    int timer;                                  /* 020 */
    int id;                                     /* 024 of phenom_crack.c: the number of its effect */
    int alpha;                                  /* 028 128: solid. For PhenomSetAlpha */
    int se;                                     /* 02c the sound that runs; 0: none */
    int se_slot;                                /* 030 */
    __declspec(align(16)) sfCharacter chara;    /* 040 */
    sfObj *sptr[30];                            /* 130 more objects that belong to it */
} PhenomObj;                                    /* 0x1b0 bytes */

typedef struct {
    void (*func)(int);                          /* 00 makes its object */
    sgVec4 pos0;                                /* 10 */
    sgVec4 spot;                                /* 20 */
    int para0;                                  /* 30 model file, read for the windows only */
    int para1;                                  /* 34 texture file, the same */
    int rad;                                    /* 38 how far its curse reaches */
    int room_no;                                /* 3c PHENOM_IN_..., one bit for each scene of the flat that shows it */
    int timing;                                 /* 40 how far the story must be: PHENOM_FROM_BEGINNING to PHENOM_NEVER */
    char *name;                                 /* 44 */
} PhenomData;                                   /* 0x50 bytes */

typedef struct { float l_hand; float s_hand; int frame; } PhenomClockSave;     /* the hands' angles and the frame of its animation */
typedef struct { short access; short timer; } PhenomSofaSave;
typedef struct {                                /* where something was on a wall */
    sgVec4 pos;                                 /* 00 */
    char room;                                  /* 10 */
    char dir;                                   /* 11 */
    char pad0, pad1;
} PhenomMarkSave;                               /* 0x20 bytes */
typedef struct {                                /* the phenomena in a saved game */
    struct {
        float level;                            /* 0 */
        float damage;                           /* 4 */
        short timer;                            /* 8 */
        char stat;                              /* a */
        char pad0;
    } ps[PHENOM_MAX];                           /* 000 */
    int time;                                   /* 0b4 */
    short curse;                                /* 0b8 */
    short not_curse;                            /* 0ba */
    char cover;                                 /* 0bc */
    char pad1, pad2, pad3;
    PhenomClockSave clock;                      /* 0c0 */
    struct {
        PhenomMarkSave crack[5];                /* 0d0 */
        PhenomMarkSave ghost[5];                /* 170 */
        char crack_no;                          /* 210 */
        char ghost_no;                          /* 211 */
        char pad0, pad1;
    } mark;
    PhenomSofaSave sofa;                        /* 220 */
} PhenomSave;                                   /* 0x230 bytes */
typedef char PhenomSave_size_check[sizeof(PhenomSave) == 0x230 && sizeof(PhenomObj) == 0x1b0 && sizeof(PhenomData) == 0x50 ? 1 : -1];

/* phenom_data.c */
extern sgVec4 PhenomNullPos;
extern PhenomData phenom_data[PHENOM_MAX];

float PhenomGetRadioVolume(void);               /* 0 to 1: the strongest phenomenon; the radio's noise */
float PhenomGetCameraDist(float *pos0);
void PhenomCallNormalSound(int se, float *pos0);
void PhenomCallLoopSound(PhenomObj *pptr, int se, float vol);   /* nothing if one runs */
void PhenomChangeLoopSound(PhenomObj *pptr);    /* each frame: volume and direction follow the camera */
void PhenomStopLoopSound(PhenomObj *pptr);
int PhenomGetStatus(int no);                    /* PHENOM_STAT_...; the dolls count as on until the last is in the wall */
int PhenomGetCurseLevel(void);                  /* how many ended without being driven out. Meant to make the flat heal less, but a haunted flat does
                                                   not heal at all */
int PhenomGetCurseForEnding(void);              /* 1: at least four of five were driven out; two of the endings need it */
void PhenomSetAlpha(sfObj *obj);                /* these two: for GameObjSetPreRenderFunc and GameObjSetPostRenderFunc */
void PhenomResetAlpha(sfObj *obj);
void PhenomMdlTexSet(sfObj *obj, sfCharacter *chara, int mdl, int tex, float *pos);
void PhenomGTexSet(sfCharacter *chara);
void PhenomAnimeSet(sfCharacter *chara, int file);
void PhenomWhenLoad(PhenomSave *ptr);
void PhenomWhenSave(PhenomSave *ptr);
void PhenomSysInit(void);
void PhenomSysStart(void);
int IsPhenomDebugMode(void);
int GetPhenomDebugNum(void);
PhenomWork *GetPhenomWork(int n);
void PhenomCommonDestruct(sfObj *obj);
void PhenomDebugDrawFunc(sfObj *obj);           /* does nothing */
void PhenomControlSet(sfObj *obj);              /* the object that runs all this in a scene of the flat */

/* one file each; n: PHENOM_... */
void PhenomClockTimeWhenSave(PhenomClockSave *sc);
void PhenomClockTimeWhenLoad(PhenomClockSave *sc);
void PhenomClockInit(int n);
void PhenomCopyCrackMark(float *sv);
void PhenomCrackInit(int n);
int PhenomCheckDollSub(void);                   /* 1: dolls hang there */
void PhenomDollInit(int n);
void PhenomFrigeInit(int n);
void PhenomCopyGhostMark(float *sv);
void PhenomGhostInit(int n);
void PhenomPhoneInit(int n);
void PhenomPictInit(int n);
void PhenomShadowInit(int n);
void PhenomShoeInit(int n);
void PhenomEntInit(int n);
void PhenomSinkInit(int n);
extern _EventDriver ev_sofa_check;
void PhenomSofaWhenSave(PhenomSofaSave *ss);
void PhenomSofaWhenLoad(PhenomSofaSave *ss);
int PhenomSofaAccessed(void);
void PhenomSofaAccess(void);
void PhenomSofaStart(void);
void PhenomSofaInit(int n);
void PhenomTvInit(int n);
void PhenomWindowInit(int n);

/* ---------------------------------------------------------------- rl00_fridge.c, rl01_tel.c, rl03_wall.c: things of the flat that are models
   of their own, because they change. The functions with an obj are for the tables of objects (GameObjSetData). */

typedef struct {
    char open;                                  /* 00 */
    sgEMModel close_model;                      /* 04 */
    sgEMModel open_model;                       /* 18 */
} _FRIDGE_DATA;                                 /* 0x2c bytes */
extern _FRIDGE_DATA rl00_fridge;
extern _EventDriver ev_frigde_open, ev_frigde_close;            /* "frigde" is the developers' */
int trgchk_fridge_is_open(sfObj *obj);          /* for events that happen before the open refrigerator */
int RL00FridgeIsOpen(void);
void RL00FridgeSetOpen(void);
void RL00FridgeSetClose(void);
void RL00FridgeModelConstruct(void);
void RL00FridgeModelDraw(void);
void RL00FridgeConstruct(sfObj *obj);
void RL00FridgeDestruct(sfObj *obj);
void RL00FridgeExec(sfObj *obj);
void RL00FridgeDraw(sfObj *obj);
void FanConstruct(sfObj *obj);
void FanDestruct(sfObj *obj);
void FanExec(sfObj *obj);
void FanDraw(sfObj *obj);
void FanRL01Construct(sfObj *obj);
void RL01aTelephoneModelConstruct(void);
void RL01aTelephoneModelDraw(void);
void RL01aTelephoneConstruct(sfObj *obj);
void RL01aTelephoneDestruct(sfObj *obj);
void RL01aTelephoneExec(sfObj *obj);
void RL01aTelephoneDraw(sfObj *obj);
void RL01aTelephoneStandModelConstruct(void);
void RL01aTelephoneStandModelDraw(void);
void RL03A2WallConstruct(sfObj *obj);
void RL03A2WallDestruct(sfObj *obj);
void RL03A2WallExec(sfObj *obj);
void RL03A2WallDraw(sfObj *obj);

/* ---------------------------------------------------------------- room_outside*.c: what the flat's windows show */

extern _EventDriver ev_room_outside, ev_room_outside2;          /* room_outside.c: looking out of the living room's window, and of the bedroom's */
/* room_outside_etc.c */
void RoomOutSideEtcInit(void);
void RoomOutSideEtcControl(sfObj *obj);
int RoomOutSideUsaBallSetRand(void);            /* these two: 1 if it comes this time */
int RoomOutSideKubiSetRand(void);
/* room_outside_demomob.c. The ...Control functions here and below are for objects of their own */
void GetMobEventViewDirection(int pos, float *rot_rl, float *rot_ud);           /* where to look for the scene that can begin */
float GetMobEventViewAngle(void);
int RoomOutSideMobEventCanStartCheck(void);
int RoomOutSideEventMovingCheck(void);          /* 1: a scene with people runs outside */
void RoomOutSideEventMovingFlagSet(int flag);
void RoomOutSideEventFlagSet(void);
void RoomOutSideDemoMobEventControl(sfObj *obj);
void RoomOutSideDemoMobEventAgainControl(sfObj *obj);
void RoomOutSideDemoMobControl(sfObj *obj);
void RoomOutSideDemoMobControlDraw(void);
/* room_outside_mob.c */
void RoomOutSideMobControl(sfObj *obj);
void RoomOutSideMobSetMax(int n);               /* how many people at most */
void RoomOutSideMobControlDraw(void);
/* room_outside_car.c */
void RoomOutSideCarStopJunction(int val);       /* 1: the cars wait at the junction */
void RoomOutSideCarsControl(sfObj *obj);
void RoomOutSideCarsSetMax(int n);              /* how many cars at most */
void RoomOutSideCarsControlDraw(void);
void OutSideLights(sfObj *obj);                 /* the street's lamps */
void OutSideLightsDraw(sfObj *obj);
sfCharacter *RoomOutSideCarCreateAmbulance(void);               /* its animation is left to the caller */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
