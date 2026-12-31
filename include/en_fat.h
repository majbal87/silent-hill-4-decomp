/* sh4/game/enemy/fat: FAT, the ghost of Andrew DeSalvo. It floats through the water prison in the second half of the game, and through one scene of
   the past home, and sings; the song hurts the player near it if they look at each other. It dashes as a rolling ball, hurls itself at him, and goes
   into walls. The top of en_fat.c tells how it behaves. Names of structures, fields and functions are the developers' (prototype's debug data)
   unless docs/our-names.tsv lists them; offsets are the PC's. */
#ifndef EN_FAT_H
#define EN_FAT_H
#include "player.h"
#include "en_ghost.h"

typedef enum {
    EN_FAT_ANM_NT,                          /* 00 floats */
    EN_FAT_ANM_NTSP,                        /* 01 becomes a ball; backwards: out of it */
    EN_FAT_ANM_ANT,                         /* 02 the same as a balloon */
    EN_FAT_ANM_DMH1, EN_FAT_ANM_DMH2, EN_FAT_ANM_DMP1, EN_FAT_ANM_DMP2, EN_FAT_ANM_DMP3,    /* 03 DM: hurt; 1 from the front, 2 from behind, P3: as a ball */
    EN_FAT_ANM_XXPS,                        /* 08 XX: falls. S: as a ball, U: on its back, D: on its face */
    EN_FAT_ANM_XXPU, EN_FAT_ANM_XXPD, EN_FAT_ANM_XXSU, EN_FAT_ANM_XXSD,
    EN_FAT_ANM_ROTS, EN_FAT_ANM_ROTU, EN_FAT_ANM_ROTD,  /* 0d struggles: as a ball, on its back, on its face */
    EN_FAT_ANM_UPS,                         /* 10 bursts out of the ball */
    EN_FAT_ANM_SPH,                         /* 11 a ball */
    EN_FAT_ANM_ATT1,                        /* 12 sings */
    EN_FAT_ANM_BRS1, EN_FAT_ANM_BRS2, EN_FAT_ANM_BRS3,  /* 13 fills itself with air, lets it out; BRS3 is not used */
    EN_FAT_ANM_WA,                          /* 16 comes out of a wall */
    EN_FAT_ANM_DNTU, EN_FAT_ANM_DNTD,       /* 17 lies */
    EN_FAT_ANM_TDMU, EN_FAT_ANM_TDMD,       /* 19 writhes under the sword */
    EN_FAT_ANM_UPU, EN_FAT_ANM_UPD          /* 1b gets up */
} EnemyFatAnime;
typedef enum {                              /* EnemyObjStep: which EnemyFatControl... function runs. Named after the functions */
    EN_FAT_STEP_INIT, EN_FAT_STEP_FLOAT, EN_FAT_STEP_BALLOON, EN_FAT_STEP_RISE, EN_FAT_STEP_CONFRONT, EN_FAT_STEP_IDLING, EN_FAT_STEP_DASH,
    EN_FAT_STEP_HURL, EN_FAT_STEP_CAUTION, EN_FAT_STEP_ESCAPE, EN_FAT_STEP_CHASE, EN_FAT_STEP_INTO_WALL, EN_FAT_STEP_IN_WALL,
    EN_FAT_STEP_FROM_WALL, EN_FAT_STEP_DAMAGE, EN_FAT_STEP_DOWN, EN_FAT_STEP_DOWN2, EN_FAT_STEP_EXORCISM_DOWN,
    EN_FAT_STEP_EXORCISM_DOWN_T, EN_FAT_STEP_FINISHED, EN_FAT_STEP_WAIT,
    EN_FAT_STEP_GONE                        /* 15 has no function: the player leaves the scene (EnemyFatDestruct) */
} EnemyFatStep;
typedef enum {                              /* EnemyObjMode: how EnemyFatRotateControl turns it */
    EN_FAT_MODE_FLOAT, EN_FAT_MODE_UNROLL, EN_FAT_MODE_BALLOON, EN_FAT_MODE_ROLL, EN_FAT_MODE_DASH, EN_FAT_MODE_BRAKE, EN_FAT_MODE_SING,
    EN_FAT_MODE_DAMAGE, EN_FAT_MODE_LIE, EN_FAT_MODE_WALL
} EnemyFatMode;
/* EnemyFatWork.on_sing */
#define FAT_SING_OFF  0
#define FAT_SING_ON   1
#define FAT_SING_STOP (-1)                  /* it is to stop: EnemyFatControl fades it out and makes this OFF */
/* EnemyFatWork.song_pause */
#define FAT_SONG_HEARD  0
#define FAT_SONG_SILENT 1                   /* but it plays on */
#define FAT_SONG_FADING 2                   /* then SILENT */
/* EnemyFatWork.falling_direction: added to the ...U animations, gives the ...D ones */
#define FAT_ON_BACK 0
#define FAT_ON_FACE 1
typedef struct {                            /* EnemyObjCommonWork.work */
    sgVec4 tmp_move;                        /* 00 in FLOAT: the direction of its last moves, so that it does not turn at once */
    sgVec4 end_point;                       /* 10 its lower end: it hangs on after the body like a pendulum */
    sgVec4 end_move;                        /* 20 how that end moves, a second */
    sgVec4 hitback;                         /* 30 the push of the hits; fades quickly */
    float rot;                              /* 40 the direction it looks, or turns to */
    float idling_speed;                     /* 44 how fast the ball turns, a second */
    float dash_speed;                       /* 48 0 to 1: how fast it throws itself at him (HURL) */
    int on_attack;                          /* 4c not 0: its attack can hurt now. Outside IDLING, DASH and HURL: for so many frames */
    int on_sing;                            /* 50 a FAT_SING_... */
    int singing_song;                       /* 54 the song's number; 0: none */
    float song_volume;                      /* 58 */
    int song_pause;                         /* 5c a FAT_SONG_... */
    int down_count;                         /* 60 goes up by 1 when it gets up, then is halved if it had no health; the higher, the less health it gets
                                               back. 0 when the sword is pulled out, or when a candle or the medallion strikes it
                                               down */
    int falling_direction;                  /* 64 how it lies: FAT_ON_BACK or FAT_ON_FACE */
    float timer;                            /* 68 seconds; each step uses these two for its own purpose */
    float timer2;                           /* 6c */
    float move_size;                        /* 70 radius to which the ball grows or shrinks with which it bumps into walls and others */
    float movesound_timer;                  /* 74 seconds until SE_FAT_MOVE is heard again */
    float slowly;                           /* 78 0 to 1: how much candles and the medallion slow it down */
    EnemySenseData *player_check;           /* 7c for noticing him */
} EnemyFatWork;                             /* 0x80 bytes */
typedef char EnemyFatWork_size_check[sizeof(EnemyFatWork) == 0x80 ? 1 : -1];

void EnemyFatConstruct(sfObj *obj);
void EnemyFatHandle(sfObj *obj);
void EnemyFatDraw(sfObj *obj);
void EnemyFatDestruct(sfObj *obj);
void EnemyFatDataPreserve(sfObj *obj);
void EnemyFatDataExtract(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
