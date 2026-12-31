/* sh4/game/enemy/wheel: the "Wheelmen": wheelchairs, empty or with a figure in them, that roll about on rails nobody sees (en_wheel.c, en_rail.c).
   Names of structures, fields and functions are the developers' (prototype's debug data) unless docs/our-names.tsv lists them; offsets are the
   PC's. */
#ifndef EN_WHEEL_H
#define EN_WHEEL_H
#include "gamemain.h"           /* GAME_STAGE_... */
#include "player.h"
#include "enemy.h"

/* ---------------------------------------------------------------- en_wheel.c */
typedef enum {                              /* EnemyObjStep: which function of en_wheel.c is at work; named after the functions */
    EN_WHEEL_STEP_INIT, EN_WHEEL_STEP_WANDER, EN_WHEEL_STEP_INTO_DOOR, EN_WHEEL_STEP_FROM_DOOR, EN_WHEEL_STEP_DAMAGE, EN_WHEEL_STEP_EVENT,
    EN_WHEEL_STEP_MAX
} EnemyWheelStep;
typedef enum {
    EN_WHEEL_ANM_NT, EN_WHEEL_ANM_NT2, EN_WHEEL_ANM_NT3,            /* files: the figure in the chair moves */
    EN_WHEEL_ANM_RIGHTTURN, EN_WHEEL_ANM_LEFTTURN                   /* no files: turn_main turns the chair on the spot */
} EnemyWheelAnime;
#define WHEEL_TYPE_EMPTY 0                  /* EnemyObjType: an empty chair, without animations ... */
#define WHEEL_TYPE_OCCUPIED 1               /* ... or one with somebody in it */
#define WHEEL_NO_DOOR (-1)                  /* EnemyWheelWork.target_door */
typedef struct {                            /* EnemyObjCommonWork.work */
    sgVec4 target;                          /* 00 where it rolls to, or where it turns; a door's fourth number is its direction */
    sgVec4 wheel[4];                        /* 10 where the four wheels were in the last frame: the big ones left and right, then the small ones */
    sgVec4 wheel_rot[4];                    /* 50 how far they are turned */
    sgVec4 shock;                           /* 90 the push of a hit; fades away */
    float target_dir;                       /* a0 the direction it rolls or turns to */
    int target_jc;                          /* a4 the junction it rolls to */
    int target_door;                        /* a8 the door it goes to or comes from, or has turned back from, or WHEEL_NO_DOOR */
    int anime_step;                         /* ac TURN_...: of turn_main */
    int jc_count;                           /* b0 junctions since it began to wander; from the 5th on it looks for a door at each */
    int on_attack;                          /* b4 so many frames it still hurts who touches it */
    float timer;                            /* b8 seconds */
    float turn_time_r;                      /* bc 1 / the seconds a turn takes */
    float turn_start_dir;                   /* c0 the direction in which a turn began */
    EnemySoundTypeControl *sound_control;   /* c4 */
} EnemyWheelWork;                           /* 0xd0 bytes */
typedef char EnemyWheelWork_size_check[sizeof(EnemyWheelWork) == 0xd0 ? 1 : -1];

void EnemyWheelConstruct(sfObj *obj);
void EnemyWheelHandle(sfObj *obj);
void EnemyWheelDraw(sfObj *obj);
void EnemyWheelDestruct(sfObj *obj);
void EnemyWheelDataPreserve(sfObj *obj);
void EnemyWheelDataExtract(sfObj *obj);

/* ---------------------------------------------------------------- en_rail.c: the rails of a scene: points ("junctions") joined by straight lines.
   A junction's number counts from 1 */
typedef struct {                            /* an entry is as long as its list of branches, rounded up to an even number */
    short x;                                /* 0 */
    short z;                                /* 2 */
    u8 next_offset;                         /* 4 from here to the next junction in bytes; 0: this is the end */
    u8 branch[1];                           /* 5 the junctions it is joined to; 0 ends the list */
} EnemyRailJunction;
typedef struct {
    int scene;                              /* 0 */
    EnemyRailJunction *data;                /* 4 0: the end of the table */
} EnemyRailData;

#ifndef EN_RAILDATA_HERE                    /* rail_data.c, which has them as larger structures */
extern EnemyRailData en_raildata_bd[];      /* the building */
extern EnemyRailData en_raildata_hs[];      /* the hospital */
extern EnemyRailData en_raildata_test[];    /* the subway and the test stage */
#endif

void EnemyRailGetJunctionPosition(int junction, float *pos);
int EnemyRailGetJunctionBranchNumber(int junction);
int EnemyRailGetJunctionBranch(int junction, int index);            /* gives a junction */
float EnemyRailGetJunctionDirection(int junction, int index);       /* ... and the way to it */
/* These two find a rail near pos. point: a place on it; junction[0], [1]: its ends. They return the direction from [1] to [0] */
float EnemyRailGetNearPoint(float *point, int *junction, float *pos);
float EnemyRailGetNearPointWithDirection(float *point, int *junction, float *pos, float direction);     /* rather one that lies ahead */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
