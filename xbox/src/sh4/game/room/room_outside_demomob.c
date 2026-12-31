/* sh4/game/room/room_outside_demomob.c: the people one can watch from the flat's window.
   - The tenants in the rooms opposite: what each does next is chosen at random from the tables below. Who is there is decided again each
     time (SetMobObj). In names like 106re the number is the room, the letters seem to say who it is ("ri": Richard, who lives in 207).
   - The scenes that happen once, when the story has come so far (MOB_EVENT_..., SetMobEventObj). Some are still to be seen afterwards
     (SetMobEventObjAgain).

   room_outside.c makes the objects for this: RoomOutSideDemoMobEventControl if a scene can begin, and the tenants (RoomOutSideDemoMobControl) when it
   is over; or else the tenants at once, and RoomOutSideDemoMobEventAgainControl. */
#include "game_room.h"
#include "sf_filter.h"
#include "ev_3ldk0.h"

/* Files: number n of a tenant's archive. 0 is the model, 1 its texture, the others are animations */
#define F_106RE(n) (FILE_TWDM_106RE00 + ((n) << 16))
#define F_106MA(n) (FILE_TWDM_106MA00 + ((n) << 16))
#define F_107MA(n) (FILE_TWDM_107MA00 + ((n) << 16))
#define F_206CH0(n) (FILE_TWDM_206CH00 + ((n) << 16))
#define F_206CH1(n) (FILE_TWDM_206CH01 + ((n) << 16))
#define F_206FE(n) (FILE_TWDM_206FE00 + ((n) << 16))
#define F_206MA(n) (FILE_TWDM_206MA00 + ((n) << 16))
#define F_207RI(n) (FILE_TWDM_207RI00 + ((n) << 16))
#define F_207KI(n) (FILE_TWDM_KI00 + ((n) << 16))
/* the same for the scenes: 0 the model, 1 the texture, 2 the animation */
#define F_CAR(n) (FILE_TW_CARS + ((n) << 16))   /* the cars' archive (room_outside_car.c): 2 and 3 textures, 14 the ambulance, 17 the police car */
#define F_EVENT0(n) (FILE_TWDM_CYN00 + ((n) << 16))
#define F_EVENT1_A(n) (FILE_TWDM_DETECTIVE00 + ((n) << 16))
#define F_EVENT1_B(n) (FILE_TWDM_POLICE00 + ((n) << 16))
#define F_EVENT_AMBUL(n) (FILE_CAR_AMBUL01 + ((n) << 16))


/* The scenes, with the number of the event each one stands for. The files are named after who is in them (sf_filetable.c). */
#define MOB_EVENT_NONE      (-1)
#define MOB_EVENT_CYNTHIA   0                   /* 71, once Henry has woken up after the prologue: Cynthia (twdm_cyn00.bin). No text */
#define MOB_EVENT_POLICE    1                   /* 87, after the subway: detective, policeman, ambulance, police car: "Is it Cynthia...?" */
#define MOB_EVENT_MAN_207   2                   /* 116, after the building: the man in Richard's room (twdm_ki00.bin), who points at room 303 */
#define MOB_EVENT_AMBULANCE 3                   /* 146, at the beginning of the second half: an ambulance: "Eileen......" */
#define MOB_EVENT_MAX       4
/* those events' numbers, for event_flag_check.c */
#define EVNUM_CYNTHIA           71
#define EVNUM_POLICE            87
#define EVNUM_MAN_207           116
#define EVNUM_AMBULANCE         146
/* the texts, of MES_PACK_3LDK */
#define MES_POLICE_1            406
#define MES_POLICE_2            407
#define MES_AMBULANCE           408             /* "Eileen......" */
#define MES_MAN_207_1           409
#define MES_MAN_207_2           410

/* the steps of a tenant and of the three objects that make people */
#define MOB_STEP_MAKE           0
#define MOB_STEP_RUN            1
/* and of the one that shows a scene, after MOB_STEP_MAKE (RoomOutSideDemoMobEventControl) */
#define SCENE_STEP_WATCH        1               /* until the player ends it */
#define SCENE_STEP_END          2               /* in the dark: the scene ends */

/* what the tenants can be doing, one bit each; named after the tables */
enum {
    GROUP_106RE_0 = 0x1, GROUP_106RE_1 = 0x2, GROUP_106MA_0 = 0x4,
    GROUP_107MA_0 = 0x8, GROUP_107MA_1 = 0x10, GROUP_107MA_2 = 0x20, GROUP_107MA_3 = 0x40,
    GROUP_206MA_0 = 0x80, GROUP_206FE_0 = 0x100,
    GROUP_206CH0_0 = 0x200, GROUP_206CH0_1 = 0x400, GROUP_206CH0_2 = 0x800, GROUP_206CH0_3 = 0x1000,
    GROUP_206CH1_0 = 0x2000, GROUP_206CH1_1 = 0x4000, GROUP_206CH1_2 = 0x8000,
    GROUP_207RI_0 = 0x10000, GROUP_207RI_1 = 0x20000, GROUP_207RI_2 = 0x40000, GROUP_207KI_0 = 0x80000
};
#define GROUP_106RE (GROUP_106RE_0 | GROUP_106RE_1)
#define GROUP_107MA (GROUP_107MA_0 | GROUP_107MA_1 | GROUP_107MA_2 | GROUP_107MA_3)
#define GROUP_206CH0 (GROUP_206CH0_0 | GROUP_206CH0_1 | GROUP_206CH0_2 | GROUP_206CH0_3)
#define GROUP_206CH1 (GROUP_206CH1_0 | GROUP_206CH1_1 | GROUP_206CH1_2)
#define GROUP_207RI (GROUP_207RI_0 | GROUP_207RI_1 | GROUP_207RI_2)

/* who they are (RoomChara.id, RoomGroup.chara_no) */
#define CHARA_106RE             0
#define CHARA_106MA             1
#define CHARA_107MA             2
#define CHARA_206MA             3
#define CHARA_206FE             4
#define CHARA_206CH0            5
#define CHARA_206CH1            6
#define CHARA_207RI             7
#define CHARA_207KI             8

/* The structures are unnamed in the prototype */
typedef struct { char id; unsigned int mdl; unsigned int tex; } RoomChara;      /* id: CHARA_... */
typedef struct {
    unsigned int anm_id;                        /* 0 */
    unsigned char next_anm_no[4];               /* 4 what may follow: places in the same table */
    unsigned char next_percent[4];              /* 8 how often each of them does; together 100 */
} RoomAction;
typedef struct { unsigned int group_id; unsigned char chara_no; RoomAction *action; } RoomGroup;
typedef struct {                                /* behind work_pt0 of a tenant's object */
    sfCharacter chara;    /* 00 */
    unsigned int group_id;                      /* f0 */
    unsigned char action_no;                    /* f4 */
} RoomMobWork;                                  /* 0x100 bytes */
typedef struct { int n_obj; sfObj *chara[6]; } RoomMobControl;  /* behind work_pt0 of the object that made them */
typedef struct {                                /* one of a scene */
    int event_id;                               /* 000 not used */
    sfCharacter chara;    /* 010 */
    unsigned int anm;                           /* 100 */
    int loop;                                   /* 104 1: begins again at the end */
} MobEventWork;                                 /* 0x110 bytes */
typedef struct {                                /* the scene */
    int event_id;                               /* 00 MOB_EVENT_... */
    int n_chara;                                /* 04 */
    sfObj *obj[4];                              /* 08 */
    int timer;                                  /* 18 not used */
    int se_no;                                  /* 1c SD_STREET; 0: the scene leaves the sound alone */
} MobEventControl;                              /* 0x20 bytes */
typedef struct {
    int event_id;                               /* 00 MOB_EVENT_... */
    float rot[2][2];                            /* 04 where to look, from the bedroom's and from the living room's window: rl_angle, ud_angle */
    float angle;                                /* 14 the camera's view angle, in degrees */
} MobEventParam;                                /* 0x18 bytes */

static RoomChara room_chara_data[10] = {
    { CHARA_106RE, F_106RE(0), F_106RE(1) },
    { CHARA_106MA, F_106MA(0), F_106MA(1) },
    { CHARA_107MA, F_107MA(0), F_107MA(1) },
    { CHARA_206MA, F_206MA(0), F_206MA(1) },
    { CHARA_206FE, F_206FE(0), F_206FE(1) },
    { CHARA_206CH0, F_206CH0(0), F_206CH0(1) },
    { CHARA_206CH1, F_206CH1(0), F_206CH1(1) },
    { CHARA_207RI, F_207RI(0), F_207RI(1) },
    { CHARA_207KI, F_207KI(0), F_207KI(1) },
    { 0, 0, 0 },
};
/* What each group does: a table of animations, each with what may follow it. In the beginning it is chosen as if the first one had just ended. */
static RoomAction room_action_106re_0[23] = {
    { F_106RE(2), { 0, 1, 2, 12 }, { 40, 20, 20, 20 } }, { F_106RE(6), { 0, 5, 12 }, { 30, 50, 20 } }, { F_106RE(7), { 3 }, { 100 } },
    { F_106RE(8), { 3, 4 }, { 70, 30 } }, { F_106RE(9), { 0 }, { 100 } }, { F_106RE(10), { 6 }, { 100 } },
    { F_106RE(11), { 6, 7, 8, 9 }, { 40, 20, 20, 20 } }, { F_106RE(12), { 6, 8, 9 }, { 60, 20, 20 } }, { F_106RE(13), { 6, 7, 9 }, { 60, 20, 20 } },
    { F_106RE(3), { 0 }, { 100 } }, { F_106RE(4), { 11 }, { 100 } }, { F_106RE(5), { 0 }, { 100 } }, { F_106RE(14), { 13 }, { 100 } },
    { F_106RE(17), { 13, 14, 18, 22 }, { 50, 20, 20, 10 } }, { F_106RE(18), { 15, 16 }, { 70, 30 } }, { F_106RE(19), { 15, 16, 17 }, { 50, 30, 20 } },
    { F_106RE(20), { 15, 17 }, { 60, 40 } }, { F_106RE(21), { 13 }, { 100 } }, { F_106RE(22), { 19, 20 }, { 70, 30 } },
    { F_106RE(23), { 19, 20, 21 }, { 50, 30, 20 } }, { F_106RE(24), { 19, 21 }, { 60, 40 } }, { F_106RE(15), { 13 }, { 100 } },
    { F_106RE(16), { 0 }, { 100 } },
};
static RoomAction room_action_106re_1[10] = {
    { F_106RE(25), { 0, 1, 2, 6 }, { 40, 20, 20, 20 } }, { F_106RE(27), { 0, 1, 2, 6 }, { 20, 40, 20, 20 } }, { F_106RE(28), { 3, 4 }, { 50, 50 } },
    { F_106RE(29), { 3, 4, 5 }, { 30, 40, 30 } }, { F_106RE(30), { 3, 4, 5 }, { 30, 40, 30 } }, { F_106RE(31), { 0, 1 }, { 50, 50 } },
    { F_106RE(32), { 7, 8 }, { 50, 50 } }, { F_106RE(33), { 7, 8, 9 }, { 30, 40, 30 } }, { F_106RE(34), { 7, 8, 9 }, { 30, 40, 30 } },
    { F_106RE(26), { 0, 1 }, { 50, 50 } },
};
static RoomAction room_action_106ma_0[10] = {
    { F_106MA(2), { 0, 1, 2, 6 }, { 40, 20, 20, 20 } }, { F_106MA(4), { 0, 1, 2, 6 }, { 20, 40, 20, 20 } }, { F_106MA(5), { 3, 4 }, { 50, 50 } },
    { F_106MA(6), { 3, 4, 5 }, { 30, 40, 30 } }, { F_106MA(7), { 3, 4, 5 }, { 30, 40, 30 } }, { F_106MA(8), { 0, 1 }, { 50, 50 } },
    { F_106MA(9), { 7, 8 }, { 50, 50 } }, { F_106MA(10), { 7, 8, 9 }, { 30, 40, 30 } }, { F_106MA(11), { 7, 8, 9 }, { 30, 40, 30 } },
    { F_106MA(3), { 0, 1 }, { 50, 50 } },
};
static RoomAction room_action_107ma_0[14] = {
    { F_107MA(2), { 0, 1, 2, 4 }, { 50, 15, 15, 20 } }, { F_107MA(3), { 0, 1, 2, 5 }, { 10, 60, 15, 15 } }, { F_107MA(9), { 8, 11 }, { 50, 50 } },
    { F_107MA(16), { 0, 1 }, { 50, 50 } }, { F_107MA(4), { 0, 5 }, { 30, 70 } }, { F_107MA(5), { 6 }, { 100 } }, { F_107MA(6), { 6, 7 }, { 70, 30 } },
    { F_107MA(7), { 0 }, { 100 } }, { F_107MA(10), { 9 }, { 100 } }, { F_107MA(11), { 9, 10 }, { 80, 20 } }, { F_107MA(12), { 3 }, { 100 } },
    { F_107MA(13), { 12 }, { 100 } }, { F_107MA(14), { 12, 13 }, { 80, 20 } }, { F_107MA(15), { 3 }, { 100 } },
};
static RoomAction room_action_107ma_1[5] = {
    { F_107MA(18), { 0, 1, 2 }, { 70, 10, 20 } }, { F_107MA(19), { 0, 2 }, { 60, 40 } }, { F_107MA(20), { 3 }, { 100 } },
    { F_107MA(21), { 3, 4 }, { 70, 30 } }, { F_107MA(22), { 0, 1 }, { 80, 20 } },
};
static RoomAction room_action_107ma_2[1] = {
    { F_107MA(17), { 0 }, { 100 } },
};
static RoomAction room_action_107ma_3[10] = {
    { F_107MA(23), { 0, 1, 2, 9 }, { 70, 10, 10, 10 } }, { F_107MA(25), { 0, 3 }, { 70, 30 } }, { F_107MA(26), { 0, 3 }, { 70, 30 } },
    { F_107MA(27), { 4 }, { 100 } }, { F_107MA(29), { 4, 5, 6, 8 }, { 70, 10, 10, 10 } }, { F_107MA(28), { 4, 8 }, { 70, 30 } },
    { F_107MA(30), { 4, 7, 8 }, { 40, 50, 10 } }, { F_107MA(31), { 4, 8 }, { 70, 30 } }, { F_107MA(32), { 0 }, { 100 } },
    { F_107MA(24), { 0, 3 }, { 70, 30 } },
};
static RoomAction room_action_206ma_0[10] = {
    { F_206MA(2), { 0, 1, 2, 9 }, { 70, 10, 10, 10 } }, { F_206MA(4), { 0, 3 }, { 70, 30 } }, { F_206MA(5), { 0, 3 }, { 70, 30 } },
    { F_206MA(6), { 4 }, { 100 } }, { F_206MA(7), { 4, 5, 6, 8 }, { 70, 10, 10, 10 } }, { F_206MA(8), { 4, 8 }, { 70, 30 } },
    { F_206MA(9), { 4, 7, 8 }, { 40, 50, 10 } }, { F_206MA(10), { 4, 8 }, { 70, 30 } }, { F_206MA(11), { 0 }, { 100 } },
    { F_206MA(3), { 0, 3 }, { 70, 30 } },
};
static RoomAction room_action_206fe_0[3] = {
    { F_206FE(2), { 0, 1, 2 }, { 70, 15, 15 } }, { F_206FE(3), { 0, 1, 2 }, { 70, 15, 15 } }, { F_206FE(4), { 0, 1, 2 }, { 70, 15, 15 } },
};
static RoomAction room_action_206ch0_0[3] = {
    { F_206CH0(2), { 0, 1 }, { 90, 10 } }, { F_206CH0(3), { 2 }, { 100 } }, { F_206CH0(4), { 0 }, { 100 } },
};
static RoomAction room_action_206ch0_1[4] = {
    { F_206CH0(5), { 0, 1, 2, 3 }, { 85, 5, 5, 5 } }, { F_206CH0(6), { 0, 1, 2, 3 }, { 85, 5, 5, 5 } },
    { F_206CH0(7), { 0, 1, 2, 3 }, { 85, 5, 5, 5 } }, { F_206CH0(8), { 0, 1, 2, 3 }, { 85, 5, 5, 5 } },
};
static RoomAction room_action_206ch0_2[5] = {
    { F_206CH0(9), { 0, 1, 2, 3 }, { 25, 25, 25, 25 } }, { F_206CH0(10), { 0, 1, 2, 4 }, { 25, 25, 25, 25 } },
    { F_206CH0(11), { 0, 1, 3, 4 }, { 25, 25, 25, 25 } }, { F_206CH0(12), { 0, 2, 3, 4 }, { 25, 25, 25, 25 } },
    { F_206CH0(13), { 1, 2, 3, 4 }, { 25, 25, 25, 25 } },
};
static RoomAction room_action_206ch0_3[5] = {
    { F_206CH0(14), { 0, 1, 2, 3 }, { 25, 25, 25, 25 } }, { F_206CH0(14), { 0, 1, 2, 4 }, { 25, 25, 25, 25 } },
    { F_206CH0(14), { 0, 1, 3, 4 }, { 25, 25, 25, 25 } }, { F_206CH0(14), { 0, 2, 3, 4 }, { 25, 25, 25, 25 } },
    { F_206CH0(14), { 1, 2, 3, 4 }, { 25, 25, 25, 25 } },
};
static RoomAction room_action_206ch1_0[6] = {
    { F_206CH1(2), { 0, 1, 2, 3 }, { 50, 20, 20, 10 } }, { F_206CH1(3), { 0, 1, 2, 3 }, { 50, 20, 20, 10 } },
    { F_206CH1(4), { 0, 1, 2, 3 }, { 50, 20, 20, 10 } }, { F_206CH1(5), { 4 }, { 100 } }, { F_206CH1(6), { 4, 5 }, { 90, 10 } },
    { F_206CH1(7), { 0, 1, 2 }, { 60, 20, 20 } },
};
static RoomAction room_action_206ch1_1[5] = {
    { F_206CH1(8), { 0, 1, 2, 3 }, { 25, 25, 25, 25 } }, { F_206CH1(9), { 0, 1, 2, 4 }, { 25, 25, 25, 25 } },
    { F_206CH1(10), { 0, 1, 3, 4 }, { 25, 25, 25, 25 } }, { F_206CH1(11), { 0, 2, 3, 4 }, { 25, 25, 25, 25 } },
    { F_206CH1(12), { 1, 2, 3, 4 }, { 25, 25, 25, 25 } },
};
static RoomAction room_action_206ch1_2[5] = {
    { F_206CH1(13), { 0, 1, 2, 3 }, { 25, 25, 25, 25 } }, { F_206CH1(14), { 0, 1, 2, 4 }, { 25, 25, 25, 25 } },
    { F_206CH1(15), { 0, 1, 3, 4 }, { 25, 25, 25, 25 } }, { F_206CH1(16), { 0, 2, 3, 4 }, { 25, 25, 25, 25 } },
    { F_206CH1(17), { 1, 2, 3, 4 }, { 25, 25, 25, 25 } },
};
static RoomAction room_action_207ri_0[18] = {
    { F_207RI(2), { 0, 1, 2, 5 }, { 60, 10, 10, 20 } }, { F_207RI(3), { 0, 2, 4, 5 }, { 50, 10, 20, 20 } },
    { F_207RI(4), { 0, 1, 4, 5 }, { 50, 10, 20, 20 } }, { F_207RI(12), { 0 }, { 100 } }, { F_207RI(11), { 13, 15, 16, 17 }, { 70, 10, 10, 10 } },
    { F_207RI(10), { 7, 8, 9, 10 }, { 25, 25, 25, 25 } }, { F_207RI(9), { 0 }, { 100 } }, { F_207RI(5), { 6, 7, 9, 10 }, { 25, 25, 25, 25 } },
    { F_207RI(6), { 6, 7, 8, 10 }, { 25, 25, 25, 25 } }, { F_207RI(7), { 6, 8, 9, 10 }, { 25, 25, 25, 25 } },
    { F_207RI(8), { 6, 7, 8, 9 }, { 25, 25, 25, 25 } }, { F_207RI(19), { 0 }, { 100 } }, { F_207RI(13), { 13, 15, 16, 17 }, { 25, 25, 25, 25 } },
    { F_207RI(14), { 12, 13, 16, 17 }, { 25, 25, 25, 25 } }, { F_207RI(14), { 11, 13, 15, 16 }, { 15, 25, 30, 30 } },
    { F_207RI(15), { 11, 14, 15, 17 }, { 15, 30, 30, 25 } }, { F_207RI(16), { 11, 13, 14, 17 }, { 15, 30, 25, 30 } },
    { F_207RI(17), { 11, 15, 16, 17 }, { 15, 30, 25, 30 } },
};
static RoomAction room_action_207ri_1[9] = {
    { F_207RI(20), { 0, 1, 2, 3 }, { 55, 15, 15, 15 } }, { F_207RI(21), { 0, 4, 5 }, { 60, 20, 20 } }, { F_207RI(22), { 0, 4, 5 }, { 60, 20, 20 } },
    { F_207RI(23), { 0, 4, 5 }, { 60, 20, 20 } }, { F_207RI(24), { 0, 1, 3, 5 }, { 60, 10, 10, 20 } }, { F_207RI(28), { 6, 7 }, { 50, 50 } },
    { F_207RI(25), { 6, 7, 8 }, { 10, 50, 40 } }, { F_207RI(26), { 6, 7, 8 }, { 10, 50, 40 } }, { F_207RI(27), { 0 }, { 100 } },
};
static RoomAction room_action_207ri_2[1] = {
    { F_207RI(32), { 0 }, { 100 } },
};
static RoomAction room_action_207ki_0[1] = {
    { F_207KI(2), { 0 }, { 100 } },
};
static RoomGroup group_room_action[21] = {
    { GROUP_106RE_0, CHARA_106RE, room_action_106re_0 }, { GROUP_106RE_1, CHARA_106RE, room_action_106re_1 },
    { GROUP_106MA_0, CHARA_106MA, room_action_106ma_0 }, { GROUP_107MA_0, CHARA_107MA, room_action_107ma_0 },
    { GROUP_107MA_1, CHARA_107MA, room_action_107ma_1 }, { GROUP_107MA_2, CHARA_107MA, room_action_107ma_2 },
    { GROUP_107MA_3, CHARA_107MA, room_action_107ma_3 }, { GROUP_206MA_0, CHARA_206MA, room_action_206ma_0 },
    { GROUP_206FE_0, CHARA_206FE, room_action_206fe_0 }, { GROUP_206CH0_0, CHARA_206CH0, room_action_206ch0_0 },
    { GROUP_206CH0_1, CHARA_206CH0, room_action_206ch0_1 }, { GROUP_206CH0_2, CHARA_206CH0, room_action_206ch0_2 },
    { GROUP_206CH0_3, CHARA_206CH0, room_action_206ch0_3 }, { GROUP_206CH1_0, CHARA_206CH1, room_action_206ch1_0 },
    { GROUP_206CH1_1, CHARA_206CH1, room_action_206ch1_1 }, { GROUP_206CH1_2, CHARA_206CH1, room_action_206ch1_2 },
    { GROUP_207RI_0, CHARA_207RI, room_action_207ri_0 }, { GROUP_207RI_1, CHARA_207RI, room_action_207ri_1 },
    { GROUP_207RI_2, CHARA_207RI, room_action_207ri_2 }, { GROUP_207KI_0, CHARA_207KI, room_action_207ki_0 },
    { 0, 0, 0 },
};
static short couple_anm;                        /* what the first of a couple does; the second does the same (RoomOutSideDemoMob) */

static MobEventParam mob_demo_event_param[4] = {
    { MOB_EVENT_CYNTHIA, { { 0.7854f, 0.7373f }, { 0.901f, 0.6776f } }, 20.0f },
    { MOB_EVENT_POLICE, { { 0.7854f, 0.7373f }, { 0.901f, 0.6776f } }, 20.0f },
    { MOB_EVENT_MAN_207, { { -0.467f, 0.677f }, { -0.076f, 0.6504f } }, 20.0f },
    { MOB_EVENT_AMBULANCE, { { 0.8994f, 1.0f }, { 1.0f, 1.0f } }, 40.0f },
};
static int room_outside_mob_event_moving = 0;       /* 1: a scene runs */
static sfCharacter *ambul_chara;                /* the ambulance */
/* STAND-IN, ORDER: nothing uses this variable; it keeps a place in memory that the game has. Its name is a guess */
static sfObj *ambul_obj;

static void unused_ambul_obj(void) { ambul_obj = 0; }

static void SetMobObj(sfObj *obj);
static int GetMobEventID(void);

/* ---------------------------------------------------------------- the tenants */

/* A tenant: does one thing after the other. Some groups are couples: 106re_1 with 106ma_0, 206ch0_2 with 206ch1_1, 206ch0_3 with 206ch1_2. When an
   animation of the second ends, it does not choose for itself but takes the number that the first has chosen last. */
// XBOX 0x0014c280 PC 0x0054e520
static void RoomOutSideDemoMob(sfObj *obj)
{
    int i;
    int j;
    RoomMobWork *wk = (RoomMobWork *)obj->work_pt0;
    sgAnime *anm;

    switch (obj->step) {
    case MOB_STEP_MAKE:                         /* makes the character and begins with a first animation */
        for (i = 0; group_room_action[i].group_id != 0; i++) {
            if (group_room_action[i].group_id == wk->group_id) {
                int percent = sgMathRandI() % 99 + 1;
                void *mdl_data;
                void *tex_data;
                void *anm_data;                 /* MATCH: through a variable, as the two above; without it the lookup
                                                   in MOB_STEP_RUN is added up in another order. Other variables here do the same; the prototype lists none */
                for (j = 0; ; j++) {
                    if (group_room_action[i].chara_no == room_chara_data[j].id) {
                        mdl_data = sfFileArcGetAddress(room_chara_data[j].mdl);
                        tex_data = sfFileArcGetAddress(room_chara_data[j].tex);
                        break;
                    }
                }
                sfCharacterConstruct(&wk->chara, mdl_data, tex_data);

                anm = sfCharacterAnime(&wk->chara);
                for (j = 0; percent > 0; j++) percent -= group_room_action[i].action->next_percent[j];
                wk->action_no = group_room_action[i].action->next_anm_no[j - 1];
                anm_data = sfFileArcGetAddress(group_room_action[i].action[wk->action_no].anm_id);
                sgAnimeSetPlayData(anm, anm_data);
                break;
            }
        }
        obj->step++;
        break;
    case MOB_STEP_RUN:                          /* at the end of an animation: the next one */
        anm = sfCharacterAnime(&wk->chara);
        sgAnimeProcess(anm);
        if (sgAnimeIsPlayEnd(anm)) {
            int percent = sgMathRandI() % 99 + 1;
            for (i = 0; group_room_action[i].group_id != 0; i++) {
                if (group_room_action[i].group_id == wk->group_id) {
                    for (j = 0; percent > 0; j++) percent -= group_room_action[i].action[wk->action_no].next_percent[j];
                    wk->action_no = group_room_action[i].action[wk->action_no].next_anm_no[j - 1];

                    if (group_room_action[i].group_id == GROUP_106RE_1) couple_anm = wk->action_no;
                    if (group_room_action[i].group_id == GROUP_106MA_0) wk->action_no = couple_anm;
                    if (group_room_action[i].group_id == GROUP_206CH0_2) couple_anm = wk->action_no;
                    if (group_room_action[i].group_id == GROUP_206CH1_1) wk->action_no = couple_anm;
                    if (group_room_action[i].group_id == GROUP_206CH0_3) couple_anm = wk->action_no;
                    if (group_room_action[i].group_id == GROUP_206CH1_2) wk->action_no = couple_anm;

                    sgAnimeSetPlayData(anm, sfFileArcGetAddress(group_room_action[i].action[wk->action_no].anm_id));
                    sgAnimeSetCurrentTime(anm, 0);
                }
            }
        }
        sfCharacterDraw(&wk->chara);
        break;
    }
}

// XBOX 0x0014c510 PC 0x0054e7d0
static void RoomOutSideDemoMobControlDestruct(sfObj *obj)
{
    RoomMobControl *wk = (RoomMobControl *)obj->work_pt0;
    int i;

    for (i = 0; i < wk->n_obj; i++) {
        sfCharacterDestruct((sfCharacter *)wk->chara[i]->work_pt0);
        sfObjDestruct(wk->chara[i]);
    }
}

/* Chooses who is at home and what he does, loads the files and makes the objects. GROUP_207RI_1 and GROUP_207KI_0 are never chosen; the man of
   GROUP_207KI_0 comes as a scene. */
// XBOX 0x0014c560 PC 0x0054e820
static void SetMobObj(sfObj *obj)
{
    RoomMobControl *wk = (RoomMobControl *)obj->work_pt0;
    int i;
    unsigned int mob_member = 0;
    sfObj *optr;

    memset(wk, 0, sizeof(RoomMobControl));
    if (!EVENT_FLAG_CHECK(EVENT_CM21_DEMO_OVER)) {                /* after that nobody is there any more */
        switch (sgMathRandI() % 2) {
        case 0: mob_member |= GROUP_106RE_0; break;
        case 1: mob_member |= GROUP_106RE_1; break;
        }
        if (mob_member & GROUP_106RE_1) mob_member |= GROUP_106MA_0;
        switch (sgMathRandI() % 4) {
        case 0: mob_member |= GROUP_107MA_0; break;
        case 1: mob_member |= GROUP_107MA_1; break;
        case 2: mob_member |= GROUP_107MA_2; break;
        case 3: mob_member |= GROUP_107MA_3; break;
        }
        switch (sgMathRandI() % 2) {
        default: mob_member |= GROUP_206MA_0; break;
        case 0: mob_member |= GROUP_206FE_0; break;
        }
        switch (sgMathRandI() % 4) {
        case 0: mob_member |= GROUP_206CH0_0; break;
        case 1: mob_member |= GROUP_206CH0_1; break;
        case 2: mob_member |= GROUP_206CH0_2; break;
        case 3: mob_member |= GROUP_206CH0_3; break;
        }
        if (mob_member & GROUP_206CH0_2) mob_member |= GROUP_206CH1_1;
        else if (mob_member & GROUP_206CH0_3) mob_member |= GROUP_206CH1_2;
        else mob_member |= GROUP_206CH1_0;

        /* Richard is not at home while the doorbell of event 21 rings, nor from the moment Henry has seen him at the door until the forest is over;
           and not after the building */
        if ((!EVENT_FLAG_CHECK(EVENT_RICHARD_IN_HALLWAY) || EVENT_FLAG_CHECK(EVENT_FR_LAST_DEMO_OVER))
            && !EventCheckAlreadyActive(&ev_3ldk0_021a_chaim)) {
            if (EVENT_FLAG_CHECK(EVENT_MZ_FIRST_DEMO_OVER) && !EVENT_FLAG_CHECK(EVENT_BD_LAST_DEMO_OVER)) mob_member |= GROUP_207RI_2;
            else if (!EVENT_FLAG_CHECK(EVENT_BD_LAST_DEMO_OVER)) mob_member |= GROUP_207RI_0;
        }
    }

    if (mob_member & GROUP_207RI) sfFileLoad(F_207RI(0));
    if (mob_member & GROUP_207KI_0) sfFileLoad(F_207KI(0));
    if (mob_member & GROUP_107MA) sfFileLoad(F_107MA(0));
    if (mob_member & GROUP_106RE) sfFileLoad(F_106RE(0));
    if (mob_member & GROUP_106MA_0) sfFileLoad(F_106MA(0));
    if (mob_member & GROUP_206MA_0) sfFileLoad(F_206MA(0));
    if (mob_member & GROUP_206FE_0) sfFileLoad(F_206FE(0));
    if (mob_member & GROUP_206CH0) sfFileLoad(F_206CH0(0));
    if (mob_member & GROUP_206CH1) sfFileLoad(F_206CH1(0));
    sfFileWait(0);

    for (i = 0; group_room_action[i].group_id != 0; i++) {
        if (mob_member & group_room_action[i].group_id) {
            optr = sfObjAllocate();
            sfObjConstruct(optr, RoomOutSideDemoMob);
            sfObjSetThread(optr, GAME_THREAD_DEMO);
            wk->chara[wk->n_obj] = optr;
            optr->work_pt0 = sfObjWorkAllocateAlign16(optr, sizeof(RoomMobWork));
            ((RoomMobWork *)optr->work_pt0)->group_id = group_room_action[i].group_id;
            wk->n_obj++;
        }
    }
}

/* ---------------------------------------------------------------- the scenes */

/* Returns the scene that can begin now, or MOB_EVENT_NONE. While one runs this is still that one: its event is only marked as over when Henry leaves
   the window (RoomOutSideEventFlagSet). */
// XBOX 0x0014c800 PC 0x0054eaf0
static int GetMobEventID(void)
{
    if (EventFlagCheckMayBegin(EVNUM_CYNTHIA)) return MOB_EVENT_CYNTHIA;
    if (EventFlagCheckMayBegin(EVNUM_POLICE)) return MOB_EVENT_POLICE;
    if (EventFlagCheckMayBegin(EVNUM_MAN_207)) return MOB_EVENT_MAN_207;
    return EventFlagCheckMayBegin(EVNUM_AMBULANCE) ? MOB_EVENT_AMBULANCE : MOB_EVENT_NONE;
}

/* Where the scene is to be seen from window pos (OutSideWork.stand_position). */
// XBOX 0x0014c850 PC 0x0054eb40
void GetMobEventViewDirection(int pos, float *rot_rl, float *rot_ud)
{
    int i;

    for (i = 0; i < MOB_EVENT_MAX; i++) {
        if (GetMobEventID() == mob_demo_event_param[i].event_id) {
            *rot_rl = mob_demo_event_param[i].rot[pos][0];
            *rot_ud = mob_demo_event_param[i].rot[pos][1];
            return;
        }
    }
}

// XBOX 0x0014c8f0 PC 0x0054ebe0
float GetMobEventViewAngle(void)
{
    int i;

    for (i = 0; i < MOB_EVENT_MAX; i++) {
        if (GetMobEventID() == mob_demo_event_param[i].event_id) return mob_demo_event_param[i].angle;
    }
    return 0.0f;
}

/* The objects of a scene: a character that moves, a thing that does not, the ambulance. */
// XBOX 0x0014c980 PC 0x0054ec70
static void RoomOutSideDemoMobEvent(sfObj *obj)
{
    MobEventWork *wk = (MobEventWork *)obj->work_pt0;
    sfCharacter *chara = &wk->chara;
    sgAnime *anm = sfCharacterAnime(chara);

    sgAnimeProcess(anm);
    if (wk->loop && sgAnimeIsPlayEnd(anm)) {
        sgAnimeSetPlayData(anm, sfFileArcGetAddress(wk->anm));
        sgAnimeSetCurrentTime(anm, 0);
    }
    sfCharacterDraw(chara);
}

// XBOX 0x0014c9f0 PC 0x0054ece0
static void RoomOutSideDemoMobNoanimeEvent(sfObj *obj) { sfCharacterDraw(&((MobEventWork *)obj->work_pt0)->chara); }

/* Moves the ambulance; it is drawn with the other cars. While it is at the junction they wait. */
// XBOX 0x0014ca10 PC 0x0054ed00
static void RoomOutSideDemoMobAmbulEvent(sfObj *obj)
{
    sgAnime *anm;

    if (ambul_chara) {
        anm = sfCharacterAnime(ambul_chara);
        if (anm) {
            sgAnimeProcess(anm);
            if (sgAnimeCurrentTime(anm) > 60000 && sgAnimeCurrentTime(anm) < 125000) RoomOutSideCarStopJunction(1);
            else RoomOutSideCarStopJunction(0);
        }
    }
}

// XBOX 0x0014ca70 PC 0x0054ed60
static void MobEventObjCreate(sfObj **obj, unsigned int mdl, unsigned int tex, unsigned int anm, int loop)
{
    MobEventWork *wk;
    sfCharacter *chara;
    sgAnime *anime;

    *obj = sfObjAllocate();
    sfObjConstruct(*obj, RoomOutSideDemoMobEvent);
    sfObjSetThread(*obj, GAME_THREAD_DEMO);
    (*obj)->work_pt0 = sfObjWorkAllocateAlign16(*obj, sizeof(MobEventWork));
    wk = (MobEventWork *)(*obj)->work_pt0;
    chara = &wk->chara;
    sfCharacterConstruct(chara, sfFileArcGetAddress(mdl), sfFileArcGetAddress(tex));
    anime = sfCharacterAnime(chara);
    sgAnimeSetPlayData(anime, sfFileArcGetAddress(anm));
    wk->anm = anm;
    wk->loop = loop;
}

// XBOX 0x0014cb00 PC 0x0054ee00
static void MobEventObjNoanmieCreate(sfObj **obj, unsigned int mdl, unsigned int tex, float *pos, float *rot)
{
    sfCharacter *chara;

    *obj = sfObjAllocate();
    sfObjConstruct(*obj, RoomOutSideDemoMobNoanimeEvent);
    sfObjSetThread(*obj, GAME_THREAD_DEMO);
    (*obj)->work_pt0 = sfObjWorkAllocateAlign16(*obj, sizeof(MobEventWork));
    chara = &((MobEventWork *)(*obj)->work_pt0)->chara;
    sfCharacterConstruct(chara, sfFileArcGetAddress(mdl), sfFileArcGetAddress(tex));
    sfCharacterSetTrans(chara, pos);
    sfCharacterSetRot(chara, rot);
}

// XBOX 0x0014cb80 PC 0x0054ee80
static void MobEventAmbulObjCreate(sfObj **obj, sfCharacter *chara)
{
    sgAnime *anime;
    sgVec4 rot = { 0.0f, 0.0f, 0.0f, 1.0f };

    *obj = sfObjAllocate();
    sfObjConstruct(*obj, RoomOutSideDemoMobAmbulEvent);
    sfObjSetThread(*obj, GAME_THREAD_DEMO);
    anime = sfCharacterAnime(ambul_chara);
    sgAnimeSetPlayData(anime, sfFileArcGetAddress(F_EVENT_AMBUL(2)));
    sfCharacterSetRot(chara, rot);
}

// XBOX 0x0014cc00 PC 0x0054ef00
static void SetMobEventObj(sfObj *obj)
{
    MobEventControl *wk = (MobEventControl *)obj->work_pt0;
    sgVec4 pos = { 6950.0f, 0.0f, -7800.0f, 1.0f };
    sgVec4 rot = { 0.0f, 1.0f, 0.0f, 0.0f };

    memset(wk, 0, sizeof(MobEventControl));
    wk->event_id = GetMobEventID();
    switch (wk->event_id) {
    case MOB_EVENT_CYNTHIA:
        sfFileLoad(F_EVENT0(0));
        sfFileWait(0);
        wk->n_chara = 1;
        MobEventObjCreate(&wk->obj[0], F_EVENT0(0), F_EVENT0(1), F_EVENT0(2), 0);
        break;
    case MOB_EVENT_POLICE:
        sfFileLoad(F_EVENT1_A(0));
        sfFileLoad(F_EVENT1_B(0));
        sfFileWait(0);
        wk->n_chara = 4;
        MobEventObjCreate(&wk->obj[0], F_EVENT1_A(0), F_EVENT1_A(1), F_EVENT1_A(2), 0);
        MobEventObjCreate(&wk->obj[1], F_EVENT1_B(0), F_EVENT1_B(1), F_EVENT1_B(2), 0);
        MobEventObjNoanmieCreate(&wk->obj[2], F_CAR(17), F_CAR(2), pos, rot);
        pos[0] += 50.0f;
        pos[2] += 1700.0f;
        MobEventObjNoanmieCreate(&wk->obj[3], F_CAR(14), F_CAR(2), pos, rot);
        sfSdStop(SD_STREET, SD_FADE_AT_ONCE);
        wk->se_no = SD_STREET;
        sfSdCallEx(wk->se_no, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
        break;
    case MOB_EVENT_MAN_207:
        sfFileLoad(F_207KI(0));
        sfFileWait(0);
        wk->n_chara = 1;
        MobEventObjCreate(&wk->obj[0], F_207KI(0), F_207KI(1), F_207KI(2), 1);
        sfSdStop(SD_STREET, SD_FADE_AT_ONCE);
        wk->se_no = SD_STREET;
        sfSdCallEx(wk->se_no, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
        break;
    case MOB_EVENT_AMBULANCE:
        sfFileLoad(F_EVENT_AMBUL(0));
        sfFileWait(0);
        wk->n_chara = 1;
        ambul_chara = RoomOutSideCarCreateAmbulance();
        MobEventAmbulObjCreate(&wk->obj[0], ambul_chara);
        sfSdStop(SD_STREET, SD_FADE_AT_ONCE);
        wk->se_no = SD_STREET;
        sfSdCallEx(wk->se_no, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
        break;
    }
}

/* What two of the scenes leave behind for a while: the police until Henry comes to the forest, the man in 207 until he comes to the apartments. */
// XBOX 0x0014ce80 PC 0x0054f160
static void SetMobEventObjAgain(sfObj *obj)
{
    MobEventControl *wk = (MobEventControl *)obj->work_pt0;
    sgVec4 pos = { 6950.0f, 0.0f, -7800.0f, 1.0f };
    sgVec4 rot = { 0.0f, 1.0f, 0.0f, 0.0f };

    memset(wk, 0, sizeof(MobEventControl));
    if (EVENT_FLAG_CHECK(EVENT_SB_LAST_DEMO_OVER) && !EVENT_FLAG_CHECK(EVENT_FR_FIRST_DEMO_OVER)) {
        sfFileLoad(F_EVENT1_A(0));
        sfFileLoad(F_EVENT1_B(0));
        sfFileWait(0);
        wk->n_chara = 4;
        MobEventObjCreate(&wk->obj[0], F_EVENT1_A(0), F_EVENT1_A(1), F_EVENT1_A(2), 0);
        MobEventObjCreate(&wk->obj[1], F_EVENT1_B(0), F_EVENT1_B(1), F_EVENT1_B(2), 0);
        MobEventObjNoanmieCreate(&wk->obj[2], F_CAR(17), F_CAR(3), pos, rot);
        pos[0] += 50.0f;
        pos[2] += 1700.0f;
        MobEventObjNoanmieCreate(&wk->obj[3], F_CAR(14), F_CAR(3), pos, rot);
    }
    if (EVENT_FLAG_CHECK(EVENT_BD_LAST_DEMO_OVER) && !EVENT_FLAG_CHECK(EVENT_IE_FIRST_DEMO_OVER)) {
        sfFileLoad(F_207KI(0));
        sfFileWait(0);
        wk->n_chara = 1;
        MobEventObjCreate(&wk->obj[0], F_207KI(0), F_207KI(1), F_207KI(2), 1);
    }
}

// XBOX 0x0014d010 PC 0x0054f2d0
int RoomOutSideMobEventCanStartCheck(void) { return GetMobEventID() != MOB_EVENT_NONE; }
// XBOX 0x0014d020 PC 0x0054f2e0
int RoomOutSideEventMovingCheck(void) { return room_outside_mob_event_moving; }
// XBOX 0x0014d030 PC 0x0054f2f0
void RoomOutSideEventMovingFlagSet(int flag) { room_outside_mob_event_moving = flag; }

/* The scene has been seen and does not come again. */
// XBOX 0x0014d040 PC 0x0054f300
void RoomOutSideEventFlagSet(void)
{
    switch (GetMobEventID()) {
    case MOB_EVENT_CYNTHIA: EventFlagSetFinish(EVNUM_CYNTHIA); break;
    case MOB_EVENT_POLICE: EventFlagSetFinish(EVNUM_POLICE); break;
    case MOB_EVENT_MAN_207: EventFlagSetFinish(EVNUM_MAN_207); break;
    case MOB_EVENT_AMBULANCE: EventFlagSetFinish(EVNUM_AMBULANCE); break;
    }
}

// XBOX 0x0014d090 PC 0x0054f350
static void RoomOutSideDemoMobEventControlDestruct(sfObj *obj)
{
    MobEventControl *wk = (MobEventControl *)obj->work_pt0;
    MobEventWork *wk_obj;
    int i;

    for (i = 0; i < wk->n_chara; i++) {
        wk_obj = (MobEventWork *)wk->obj[i]->work_pt0;
        if (wk_obj) sfCharacterDestruct(&wk_obj->chara);        /* the ambulance's object has none */
        sfObjDestruct(wk->obj[i]);
    }
}

/* The object that shows a scene, with its subtitles, until the player presses the cancel button. Afterwards he can look round himself. */
// XBOX 0x0014d0f0 PC 0x0054f3b0
void RoomOutSideDemoMobEventControl(sfObj *obj)
{
    static int mob_timer;
    MobEventControl *wk = (MobEventControl *)obj->work_pt0;

    switch (obj->step) {
    case MOB_STEP_MAKE:
        obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(MobEventControl));
        SetMobEventObj(obj);
        sfObjSetDestructor(obj, RoomOutSideDemoMobEventControlDestruct);
        GameGuiInitBelt();
        GameGuiBeltDispOn();
        mob_timer = 0;
        obj->step++;
        break;
    case SCENE_STEP_WATCH:
        mob_timer++;

        /* two texts, after one second and after five, away after nine; the ambulance has only one, away after five */
        if (GetMobEventID() == MOB_EVENT_POLICE) {              /* an ambulance and a police car near the subway entrance; is it Cynthia? */
            if (mob_timer == sfSysEnvFPS()) MessageDemoSubtitlesPut(MES_PACK_3LDK, MES_POLICE_1);
            if (mob_timer == sfSysEnvFPS() * 5) MessageDemoSubtitlesPut(MES_PACK_3LDK, MES_POLICE_2);
            if (mob_timer == sfSysEnvFPS() * 9) MessageClear();
        }
        if (GetMobEventID() == MOB_EVENT_MAN_207) {             /* a man in 207 points his finger, at room 303, Eileen's */
            if (mob_timer == sfSysEnvFPS()) MessageDemoSubtitlesPut(MES_PACK_3LDK, MES_MAN_207_1);
            if (mob_timer == sfSysEnvFPS() * 5) MessageDemoSubtitlesPut(MES_PACK_3LDK, MES_MAN_207_2);
            if (mob_timer == sfSysEnvFPS() * 9) MessageClear();
        } else if (GetMobEventID() == MOB_EVENT_AMBULANCE) {    /* "Eileen......" */
            if (mob_timer == sfSysEnvFPS()) MessageDemoSubtitlesPut(MES_PACK_3LDK, MES_AMBULANCE);
            if (mob_timer == sfSysEnvFPS() * 5) MessageClear();
        }

        if (McGetEndingInfo() == 0) {           /* who has not finished the game yet must watch for a while */
            if (GetMobEventID() == MOB_EVENT_CYNTHIA) {
                if (mob_timer < sfSysEnvFPS() * 10) break;
            } else if (GetMobEventID() == MOB_EVENT_AMBULANCE) {
                if (mob_timer < sfSysEnvFPS() * 6) break;
            }
        }

        if (GamePadChkTrg(0, KEY_CANCEL)) {
            sfFilterAutoFadeSetTarget(128, 128 / sfSysEnvFPS() * 2);
            obj->step++;
            if (wk->se_no) sfSdStop(wk->se_no, SD_FADE_0_5_SEC);
        }
        break;
    case SCENE_STEP_END:
        if (sfFilterAutoFadeCheckEnd()) {
            if (wk->se_no) {
                wk->se_no = SD_STREET;
                sfSdCallEx(wk->se_no, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
            }
            MessageClear();
            RoomOutSideEventMovingFlagSet(0);
            GameGuiBeltDispOff();
            sfFilterAutoFadeSetTarget(0, 128 / sfSysEnvFPS() * 4);
            obj->step++;
        }
        break;
    }
}

/* the object for what earlier scenes have left behind */
// XBOX 0x0014d350 PC 0x0054f620
void RoomOutSideDemoMobEventAgainControl(sfObj *obj)
{
    switch (obj->step) {
    case MOB_STEP_MAKE:
        obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(MobEventControl));
        SetMobEventObjAgain(obj);
        sfObjSetDestructor(obj, RoomOutSideDemoMobEventControlDestruct);
        obj->step++;
        break;
    }
}

/* the object that makes the tenants */
// XBOX 0x0014d390 PC 0x0054f660
void RoomOutSideDemoMobControl(sfObj *obj)
{
    switch (obj->step) {
    case MOB_STEP_MAKE:
        obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(RoomMobControl));
        SetMobObj(obj);
        sfObjSetDestructor(obj, RoomOutSideDemoMobControlDestruct);
        obj->step++;
        break;
    case MOB_STEP_RUN:
        break;
    }
}

void RoomOutSideDemoMobControlDraw(void) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
