/* sh4/game/misc/misc_map.c: the map of the stage. The file has two halves.

   What Henry knows of it: miscMapRecord runs in every frame of play and marks the part of the map he is in, the holes and the pipes he sees, and
   where he and Eileen are. Doors are reported from outside (miscMapDoorSetHistory). Parts, doors and pipes are kept in MapFlag, which goes into the
   save file; the holes are event flags.

   The screen: miscMapMain, called by misc_map_memo.c. The player can page through the floors Henry knows and enlarge the map. The tables of all
   parts, doors and labels are in misc_mapdata.c.

   A "virtual" scene or door is the one whose place on the map is used instead. There are three reasons for it: some scenes show the same room as
   another; in the water prison ("MZ") two of the floors turn, and the cells with them; in the hospital ("HS") the 22 rooms of the upper floor are
   dealt out at random in each new game.

   A floor of the water prison, from the inside: a middle room (scenes 3, 13, 23), from which Henry can peep into the cells; eight cells around it;
   a round corridor outside them (scenes 1, 11, 21). A "place" (pos_no) is one of the eight positions on that round, whichever cell is there now. */
#include "game_misc_map.h"
#include "player.h"
#include "eileen.h"
#include "game_objs.h"
#include "game_message.h"
#include "sg_dma.h"
#include "sys_sound.h"

#define MAP_SCENE_MAX 128
#define MAP_DOOR_MAX 64
#define MAP_HISTORY 1                           /* how many positions of Henry, and of Eileen, are remembered */
#define frames(n) ftoi((n) * (itof(sfSysEnvFPS()) / 30.0f))           /* as many frames as take the time of n frames at 30 a second */
#define HS_ROOM_FIRST 10                        /* the 22 rooms of the hospital's upper floor are scenes 10 to 31 */
#define HS_ROOM_NUM 22
#define HS_ROOM_OTHER_SIDE 21                   /* from this one on they are on the other side of the corridor */
#define ZOOM 1.5f
#define ZOOM_SPEED 8.0f
#define FADE_SPEED 0x10
#define STEP_DEPTH 7
#define MES_ZOOM 0x99                           /* "Zoom in/out". XBOX: 0x99 (the PC: 131, a whole sentence) */
#define MES_GOTO_MEMO 0x95                      /* "To Scrapbook"; XBOX only */

/* the steps of miscMapExec */
#define EXEC_OPEN    0
#define EXEC_FADE_IN 1
#define EXEC_SHOW    2
#define EXEC_CHANGE  3
#define EXEC_ZOOM    4
#define EXEC_LEAVE   5

/* the steps of miscMapMain */
#define MAIN_STEP_INIT 0
#define MAIN_STEP_RUN  1
#define MAIN_STEP_END  2                        /* tells miscMapMemoMain how it ended */

/* the steps of miscMapChange */
#define CHANGE_STEP_INIT     0
#define CHANGE_STEP_FADE_OUT 1
#define CHANGE_STEP_CHANGE   2                  /* the other floor takes the place of this one */
#define CHANGE_STEP_FADE_IN  3

/* the steps of miscMapZoomHandle */
#define ZOOM_STEP_INIT 0
#define ZOOM_STEP_IN   1
#define ZOOM_STEP_SHOW 2                        /* the enlarged map; the player moves it */
#define ZOOM_STEP_OUT  3

/* MapPlayer.draw_step: Henry's arrow, or Eileen's */
#define ARROW_STEP_INIT   0
#define ARROW_STEP_APPEAR 1
#define ARROW_STEP_PULSE  2                     /* weaker and stronger */

/* what is known of a part of the map (MapStageFlag.pass) or of a pipe (MapPipe): seen in the first half of the game, seen in the
   second. In MapPipe they are bits: both can be set */
#define SEEN_1ST 1
#define SEEN_2ND 2

/* the marks of doors, see GetMarkKind. ..._V: for a door in a wall that runs up and down on the map */
#define MARK_NONE        0
#define MARK_BAR         1
#define MARK_BAR_V       2
#define MARK_ARROW_V     3
#define MARK_ARROW       4
#define MARK_BROKEN      5
#define MARK_BROKEN_V    6
#define MARK_BAR_ARROW   7
#define MARK_BAR_ARROW_V 8

/* `dir` of miscMapArrowImgConstruct */
#define PAGE_UP   0                             /* to the floor above */
#define PAGE_DOWN 1

enum { SE_CLOSE = 0xa472 };
enum { MAP_NONE, MAP_CLOSE, MAP_CHANGE, MAP_MEMO, MAP_ZOOM };           /* what miscMapHandle returns; CHANGE: to another floor */
#define EIL_WORK_OF(obj) ((EileenWork *)(obj)->work_pt0)

typedef struct {
    unsigned char touch_1st : 1;                /* tried in the first half of the game, */
    unsigned char touch_2nd : 1;                /* in the second */
    unsigned char is_through : 1;               /* Henry has gone through it */
    unsigned char is_locked : 1;                /* set and cleared, but nothing reads it */
    unsigned char is_broken : 1;                /* nothing sets it */
    unsigned char is_key : 1;                   /* it was found locked or blocked, or has been unlocked; never cleared */
    unsigned char padding : 2;
} MapDoorStat;
typedef struct {                                /* what is known of one stage. 1: seen in the first half of the game, 2: in the second */
    unsigned char pass[MAP_SCENE_MAX];          /* one for each part of the map (MapPartsSet.start_index) */
    unsigned char additional_flag[16];          /* not used */
    MapDoorStat door_stat[MAP_DOOR_MAX];        /* the same with the doors (MapMarkSet.start_index) */
} MapStageFlag;                                 /* d0 bytes */
typedef struct {                                /* pipes of a floor of the water prison: which Henry has seen. 1: in the first half, 2: in the second.
                                                   0 to 3 turn with the floor. 4 to 7 are the places 1, 3, 5 and 7, where water comes from above */
    struct { unsigned char pipe_0 : 2, pipe_1 : 2, pipe_2 : 2, pipe_3 : 2; } move;
    struct { unsigned char pipe_4 : 2, pipe_5 : 2, pipe_6 : 2, pipe_7 : 2; } fixed;
} MapPipe;
typedef struct {                                /* goes into the save file as it is */
    unsigned char have_map[MAX_MAP_ID_NUM];     /* 000 1: Henry has been on this floor */
    MapStageFlag sb, fr, mz, bd, ie, hs, cm;    /* 02d */
    unsigned char mz_peep[3];                   /* 5dd for each floor, one bit for each cell he has peeped into from the middle room */
    MapPipe mz_pipe_1f, mz_pipe_2f, mz_pipe_3f;                 /* 5e0 */
} MapFlag;                                      /* 0x5e6 bytes */
typedef struct { int flag; short stage, scene; } HoleData;
typedef struct { int flag; short stage, scene; float x0, z0, x1, z1; } HoleDataRange;
typedef struct { sf2dTri img; int flag; } MapArrow;             /* 0x88 bytes; flag 1: it is shown */
typedef struct {                                /* where Henry or Eileen is, and the arrow for it */
    sgVec4 pos[MAP_HISTORY];                    /* 00 */
    float rot[MAP_HISTORY];                     /* 10 */
    int stage, scene;                           /* 14 */
    int map_id;                                 /* 1c */
    float ofs_x, ofs_y;                         /* 20 nothing reads them */
    sf2dTri img;                                /* 28 */
    int disp_flag;                              /* a8 1: on the floor that is shown */
    unsigned int arrow_timer;                   /* ac */
    unsigned int rec_timer;                     /* b0 0 or 1: records in every second frame */
    unsigned char init_flag;                    /* b4 */
    unsigned char force_init_flag;              /* b5 */
    unsigned char draw_step;                    /* b6 ARROW_STEP_... */
    unsigned char head, tail;                   /* b7 of the queue in pos and rot; with MAP_HISTORY 1 always 0 */
} MapPlayer;                                    /* 0xc0 bytes */
typedef struct {
    float scale;                                /* 000 */
    float mx, my;                               /* 004 the middle of the picture */
    float vx, vy;                               /* 00c nothing reads them */
    MapId map_id;                               /* 014 the floor Henry is on; on the screen the one that is shown */
    MapId change_map_id;                        /* 018 the next one to show */
    const MapPartsSet *map_parts;               /* 01c */
    const MapMarkSet *mark_parts;               /* 020 */
    MapFlag flag;                               /* 024 */
    MapTexture map_tex;                         /* 60c */
    sf2dQuad map_img;                           /* 620 */
    sf2dQuad map_bg;                            /* 698 */
    sgTexData *tex;                             /* 710 not used, like cbp */
    unsigned int cbp;                           /* 714 */
    float map_player_pos[2];                    /* 718 Henry's place on the map, for the zoom */
    MapArrow arw_up, arw_down;                  /* 720 */
    MapPlayer player;                           /* 830 */
    MapPlayer eileen;                           /* 8f0 */
    float mes_alpha_ratio;                      /* 9b0 the alpha of the line "To Scrapbook" (miscMapDraw): it fades away during the zoom */
    int zoom_timer;                             /* 9b4 */
    unsigned char is_zoom_in;                   /* 9b8 nothing reads it */
    unsigned char morph_flag;                   /* 9b9 1: the page is pulled out of shape (miscMapMemoMorphDraw) */
    char is_next;                               /* 9ba meant to say whether the player goes up, but see miscMapHandle */
} MapWork;                                      /* 0x9c0 bytes */

static const unsigned char prison_scene_1f[8] = { 7, 8, 9, 10, 2, 4, 5, 6 };     /* the cells, by their places before any floor was turned */
static const unsigned char prison_scene_2f[8] = { 17, 18, 19, 20, 12, 14, 15, 16 };
static const unsigned char prison_scene_3f[8] = { 27, 28, 29, 30, 22, 24, 25, 26 };
/* Nothing reads it. 10 to 31 are the scenes of the hospital's 22 rooms, see hs32_roomdata. */
static const unsigned char unused_hs_scene[32] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31
};
static const unsigned char *prison_scene[3] = { prison_scene_1f, prison_scene_2f, prison_scene_3f };
static MapWork map_work;
static struct { int level; int step[STEP_DEPTH]; } map_step_work;
static int memo_step_flag = 0;                  /* ORDER: not used */
static unsigned char mes_draw_flag = 0;

/* ---------------------------------------------------------------- scenes and doors that share a place on the map */

/* Some scenes show the same room as others: the map knows only one of them. */
// XBOX 0x0011a8f0 PC 0x005191a0
static int get_virtual_sb_scene(int scene)
{
    switch (scene) {
    case SCENE_SB20_TURNSTILES_LATE: case 25:
        scene = SCENE_SB04_TURNSTILES;
        break;
    case SCENE_SB21_TRAIN_OPEN:
        scene = 9;
        break;
    case SCENE_SB22_TRAIN_MOVED:
        scene = SCENE_SB14_TRAIN;
        break;
    }
    return scene;
}

// XBOX 0x0011a930 PC 0x005191e0
static int get_virtual_fr_scene(int scene)
{
    if (scene == SCENE_FR23_BURNT_HOUSE) scene = 9;
    return scene;
}

// XBOX 0x0011a940 PC 0x005191f0
static int get_virtual_mz_scene(int scene)
{
    if (scene == 42) scene = 41;
    return scene;
}

// XBOX 0x0011a950 PC 0x00519200
static int get_virtual_bd_scene(int scene)
{
    switch (scene) {
    case 27:
        scene = 16;
        break;
    case 28:
        scene = 23;
        break;
    }
    return scene;
}

/* XBOX: the linker made one function of all that only return their argument; this is the place the table of get_virtual_scene names. */
// XBOX 0x0011aa70 PC 0x00519220
static int get_virtual_ie_scene(int scene) { return scene; }
static int get_virtual_hs_scene(int scene) { return scene; }
static int get_virtual_cm_scene(int scene) { return scene; }
static int get_virtual_dmy_scene(int scene) { return scene; }

static int get_virtual_scene(void)
{
    static int (*get_scene[14])(int) = {
        get_virtual_dmy_scene, get_virtual_dmy_scene, get_virtual_sb_scene, get_virtual_fr_scene, get_virtual_mz_scene, get_virtual_bd_scene,
        get_virtual_ie_scene, get_virtual_hs_scene, get_virtual_cm_scene, get_virtual_dmy_scene, get_virtual_dmy_scene, get_virtual_dmy_scene,
        get_virtual_dmy_scene, get_virtual_dmy_scene,
    };
    int stage = gamew.stage;
    int scene = gamew.scene;
    return get_scene[stage](scene);
}

static int get_virtual_scene_eileen(void)
{
    static int (*get_scene[14])(int) = {
        get_virtual_dmy_scene, get_virtual_dmy_scene, get_virtual_sb_scene, get_virtual_fr_scene, get_virtual_mz_scene, get_virtual_bd_scene,
        get_virtual_ie_scene, get_virtual_hs_scene, get_virtual_cm_scene, get_virtual_dmy_scene, get_virtual_dmy_scene, get_virtual_dmy_scene,
        get_virtual_dmy_scene, get_virtual_dmy_scene,
    };
    int stage = EileenStayStage();
    int scene = EileenStayScene();
    return get_scene[stage](scene);
}

/* The same for doors: what happens to one of these is noted for another one. */
// XBOX 0x0011a970 PC 0x00519230
static int get_virtual_sb_door_no(int door_no)
{
    switch (door_no) {
    case 81: case 83:
        door_no = 73;
        break;
    case 56:
        door_no = 32;
        break;
    case 57:
        door_no = 11;
        break;
    case 82:
        door_no = 74;
        break;
    }
    return door_no;
}

// XBOX 0x0011a9e0 PC 0x005192a0
static int get_virtual_fr_door_no(int door_no)
{
    switch (door_no) {
    case 22:
        door_no = 8;
        break;
    case 23:
        door_no = 9;
        break;
    case 24:
        door_no = 15;
        break;
    case 25:
        door_no = 16;
        break;
    }
    return door_no;
}

// XBOX 0x0011aa20 PC 0x005192e0
static int get_virtual_mz_door_no(int door_no)
{
    if (door_no == 42) door_no = 14;
    return door_no;
}

// XBOX 0x0011aa30 PC 0x005192f0
static int get_virtual_bd_door_no(int door_no)
{
    switch (door_no) {
    case 32:
        door_no = 30;
        break;
    case 35:
        door_no = 10;
        break;
    case 36:
        door_no = 11;
        break;
    }
    return door_no;
}

static int get_virtual_ie_door_no(int door_no) { return door_no; }
static int get_virtual_hs_door_no(int door_no) { return door_no; }

// XBOX 0x0011aa60 PC 0x00519320
static int get_virtual_cm_door_no(int door_no)
{
    if (door_no == 54) door_no = 21;
    return door_no;
}

static int get_virtual_dmy_door_no(int door_no) { return door_no; }

static int get_virtual_door_no(int door_no)
{
    static int (*get_door_no[14])(int) = {
        get_virtual_dmy_door_no, get_virtual_dmy_door_no, get_virtual_sb_door_no, get_virtual_fr_door_no, get_virtual_mz_door_no,
        get_virtual_bd_door_no, get_virtual_ie_door_no, get_virtual_hs_door_no, get_virtual_cm_door_no, get_virtual_dmy_door_no,
        get_virtual_dmy_door_no, get_virtual_dmy_door_no, get_virtual_dmy_door_no, get_virtual_dmy_door_no,
    };
    int stage = gamew.stage;
    return get_door_no[stage](door_no);
}

/* ---------------------------------------------------------------- what Henry has seen */

/* the area that a part of the map covers in its scene */
static __inline MapRect miscMapGetRect3d(MapWork *work, int index)
{
    MapRect r;
    const MapParts *parts;

    memset(&r, 0, sizeof(r));
    if (work) {
        parts = work->map_parts->parts;
        return parts[index].rect3d;
    }
    return r;
}

/* the same area inside the part's picture */
static __inline MapRect miscMapGetRect2d(MapWork *work, int index)
{
    MapRect r;
    const MapParts *parts;

    memset(&r, 0, sizeof(r));
    if (work) {
        parts = work->map_parts->parts;
        return parts[index].offset;
    }
    return r;
}

/* For each stage a function that marks a part of the map as seen, and one that asks. In the second half of the game SEEN_1ST becomes SEEN_2ND. */
// XBOX 0x0011aa80 PC 0x00519330
static void MapSbOn(MapWork *work, int index)
{
    int flag = SEEN_1ST;
    if (StageInfoIsLatterHalf()) flag = SEEN_2ND;
    work->flag.sb.pass[index] = flag;
}

// XBOX 0x0011aab0 PC 0x00519360
static int MapSbPassGet(MapWork *work, int index) { return work->flag.sb.pass[index]; }

// XBOX 0x0011aac0 PC 0x00519370
static void MapFrOn(MapWork *work, int index)
{
    int flag = SEEN_1ST;
    if (StageInfoIsLatterHalf()) flag = SEEN_2ND;
    work->flag.fr.pass[index] = flag;
}

// XBOX 0x0011ab00 PC 0x005193b0
static int MapFrPassGet(MapWork *work, int index) { return work->flag.fr.pass[index]; }

// XBOX 0x0011ab20 PC 0x005193d0
static void MapMzOn(MapWork *work, int index)
{
    int flag = SEEN_1ST;
    if (StageInfoIsLatterHalf()) flag = SEEN_2ND;
    work->flag.mz.pass[index] = flag;
}

// XBOX 0x0011ab60 PC 0x00519410
static int MapMzPassGet(MapWork *work, int index) { return work->flag.mz.pass[index]; }

// XBOX 0x0011ab80 PC 0x00519430
static void MapBdOn(MapWork *work, int index)
{
    int flag = SEEN_1ST;
    if (StageInfoIsLatterHalf()) flag = SEEN_2ND;
    work->flag.bd.pass[index] = flag;
}

// XBOX 0x0011abc0 PC 0x00519470
static int MapBdPassGet(MapWork *work, int index) { return work->flag.bd.pass[index]; }

// XBOX 0x0011abe0 PC 0x00519490
static void MapIeOn(MapWork *work, int index)
{
    int flag = SEEN_1ST;
    if (StageInfoIsLatterHalf()) flag = SEEN_2ND;
    work->flag.ie.pass[index] = flag;
}

// XBOX 0x0011ac20 PC 0x005194d0
static int MapIePassGet(MapWork *work, int index) { return work->flag.ie.pass[index]; }

// XBOX 0x0011ac40 PC 0x005194f0
static void MapHsOn(MapWork *work, int index)
{
    int flag = SEEN_1ST;
    if (StageInfoIsLatterHalf()) flag = SEEN_2ND;
    work->flag.hs.pass[index] = flag;
}

// XBOX 0x0011ac80 PC 0x00519530
static int MapHsPassGet(MapWork *work, int index) { return work->flag.hs.pass[index]; }

// XBOX 0x0011aca0 PC 0x00519550
static void MapCmOn(MapWork *work, int index)
{
    int flag = SEEN_1ST;
    if (StageInfoIsLatterHalf()) flag = SEEN_2ND;
    work->flag.cm.pass[index] = flag;
}

// XBOX 0x0011ace0 PC 0x00519590
static int MapCmPassGet(MapWork *work, int index) { return work->flag.cm.pass[index]; }

static void MapDmyOn(void) {}
static int MapDmyPassGet(void) { return 0; }

static void (*pass_on[13])(MapWork *, int) = {
    MapDmyOn, MapDmyOn, MapSbOn, MapFrOn, MapMzOn, MapBdOn, MapIeOn, MapHsOn, MapCmOn, MapDmyOn, MapDmyOn, MapDmyOn, MapDmyOn,
};
static int (*is_pass[13])(MapWork *, int) = {
    MapDmyPassGet, MapDmyPassGet, MapSbPassGet, MapFrPassGet, MapMzPassGet, MapBdPassGet, MapIePassGet, MapHsPassGet, MapCmPassGet,
    MapDmyPassGet, MapDmyPassGet, MapDmyPassGet, MapDmyPassGet,
};

/* val: DOOR_HISTORY_... GetMarkKind chooses the mark from this. */
// XBOX 0x0011ad00 PC 0x005195b0
static void DoorSetHistory(MapDoorStat *stat, int val)
{
    switch (val) {
    case DOOR_HISTORY_TOUCHED:
        break;
    case DOOR_HISTORY_PASSED:
        stat->is_through = 1;
        break;
    case DOOR_HISTORY_LOCKED:
        stat->is_locked = 1;
        stat->is_key = 1;
        stat->is_through = 0;
        break;
    case DOOR_HISTORY_UNLOCKED:
        stat->is_locked = 0;
        stat->is_key = 1;
        break;
    case DOOR_HISTORY_BLOCKED:
        stat->is_key = 1;
        break;
    default:
        return;
    }
    if (StageInfoIsLatterHalf()) stat->touch_2nd = 1;
    else stat->touch_1st = 1;
}

/* Something happened to a door. It is only noted if the door is on the map of the floor Henry is on. */
// XBOX 0x0011ad60 PC 0x00519610
void miscMapDoorSetHistory(int stage, int real_door_no, int val)
{
    static MapDoorStat *door_stat[13] = {
        0, 0, map_work.flag.sb.door_stat, map_work.flag.fr.door_stat, map_work.flag.mz.door_stat, map_work.flag.bd.door_stat,
        map_work.flag.ie.door_stat, map_work.flag.hs.door_stat, map_work.flag.cm.door_stat, 0, 0, 0, 0,
    };
    MapDoorStat *stat;
    const MapMarkSet *parts_set;
    const MapMark *parts;
    int start, i, door_no;

    if (!door_stat[stage]) return;
    parts_set = miscMapDataGetMarkPartsSet(map_work.map_id);
    if (!parts_set) return;
    parts = parts_set->parts;
    if (!parts) return;
    start = parts_set->start_index;
    door_no = get_virtual_door_no(real_door_no);
    for (i = 0; i < parts_set->num; i++) {
        if (parts->door_no == door_no) {
            if (start + i >= MAP_DOOR_MAX) return;
            stat = door_stat[stage] + start + i;
            if (stat) DoorSetHistory(stat, val);
        }
        parts++;
    }
}

static int is_prison_room(int scene);
static int mz_door_to_floor_2_3(int door_no);

/* The door of a cell or a hospital room moves with it. Returns the door whose mark lies where this one is now; other doors are returned unchanged.
   For the cells of the first floor, which never turns, it returns -1, and miscMapMarkDraw then takes the door's own mark. */
// XBOX 0x0011f240 PC 0x0051d8e0
static int get_virtual_map_door_no(int stage, int door_no)
{
    int pos_no, floor, i;

    if (stage == GAME_STAGE_WATER) {
        pos_no = GameWaterDoorToPos(door_no);
        if (pos_no != -1) {
            floor = mz_door_to_floor_2_3(door_no);
            pos_no = (pos_no - GameWaterGetFloorRot(floor) + 8) % 8;
            door_no = GameWaterPosToDoor(floor, pos_no);
        }
    } else if (stage == GAME_STAGE_HOSPITAL) {
        if (door_no >= HS_ROOM_FIRST && door_no <= HS_ROOM_FIRST + HS_ROOM_NUM - 1) {
            for (i = 0; i < HS_ROOM_NUM; i++) {
                if (hs32_roomdata.door_num[i] == door_no) {
                    door_no = i + HS_ROOM_FIRST;
                    break;
                }
            }
        }
    }
    return door_no;
}

/* Returns what is known of a door on the floor that is shown, or 0 if it has no mark there. */
// XBOX 0x0011ae10 PC 0x005196c0
static MapDoorStat *miscMapDoorStatusGet(int stage, int door_no)
{
    static MapDoorStat *door_stat[13] = {
        0, 0, map_work.flag.sb.door_stat, map_work.flag.fr.door_stat, map_work.flag.mz.door_stat, map_work.flag.bd.door_stat,
        map_work.flag.ie.door_stat, map_work.flag.hs.door_stat, map_work.flag.cm.door_stat, 0, 0, 0, 0,
    };
    MapDoorStat *rtv = 0;
    const MapMarkSet *parts_set;
    const MapMark *parts;
    int start, i;

    if (door_stat[stage]) {
        parts_set = miscMapDataGetMarkPartsSet(map_work.map_id);
        if (parts_set) {
            parts = parts_set->parts;
            if (parts) {
                start = parts_set->start_index;
                for (i = 0; i < parts_set->num; i++) {
                    if (parts->door_no == door_no) rtv = door_stat[stage] + start + i;
                    parts++;
                }
            }
        }
    }
    return rtv;
}

static void PlayerRecQueueInit(MapPlayer *p, float *default_pos, float default_rot)
{
    int i;

    p->head = 0;
    p->tail = 0;
    for (i = 0; i < MAP_HISTORY; i++) {
        sgVectorCopy(p->pos[i], default_pos);
        p->rot[i] = default_rot;
    }
}

static void PlayerRecEnQueue(MapPlayer *p, float *pos, float rot)
{
    int index = p->head;
    sgVectorCopy(p->pos[index], pos);
    p->rot[index] = rot;
    p->tail = (p->tail + 1) % MAP_HISTORY;
    p->head = (p->head + 1) % MAP_HISTORY;
}

/* The maps of both apartment stages are turned by 180 degrees against those of the other stages, so Henry's arrow is turned too. */
// XBOX 0x0011ae80 PC 0x00519720
static void miscMapSetPlayerPos(MapPlayer *p, float *pos, float rot)
{
    int stage = gamew.stage;
    if (stage == GAME_STAGE_HOME || stage == GAME_STAGE_PAST_HOME) rot += PI;
    if (rot > PI * 2) rot -= PI * 2;
    PlayerRecEnQueue(p, pos, rot);
}

/* Fills the queue with Henry's position, also when p is Eileen's. Neither that nor the missing turn (see above) is normally seen, because
   miscMapForceRecordPlayerPos records both again when the map opens. But miscMapRecord still runs in the frame of the key: if Henry gets to another
   floor in just that frame, it is seen. */
// XBOX 0x0011af00 PC 0x00519790
static void miscMapOverWritePlayerPos(MapPlayer *p)
{
    sgVec4 pos;
    float rot;
    _PLAYER_WORK *pw = PlayerGetCurrentWork();

    PlayerGetPos(pos, PLAYER_HENRY);
    rot = pw->rot[1];
    if (rot > PI * 2) rot -= PI * 2;
    PlayerRecQueueInit(p, pos, rot);
}

/* Records a position in every second frame, and at once when the stage, the scene or the floor is a new one. */
// XBOX 0x0011af70 PC 0x00519800
static void miscMapRecordPlayerPos(MapPlayer *p, int map_id, int stage, int scene, float *pos, float rot)
{
    if (p->force_init_flag || p->stage != stage || p->scene != scene || p->map_id != map_id) {
        p->init_flag = 1;
        p->force_init_flag = 0;
        p->stage = stage;
        p->scene = scene;
        p->map_id = map_id;
        p->rec_timer = 0;
    }
    if (p->init_flag) {
        miscMapOverWritePlayerPos(p);
        p->init_flag = 0;
    }
    if (p->rec_timer) {
        miscMapSetPlayerPos(p, pos, rot);
        p->rec_timer = 0;
    } else {
        p->rec_timer++;
    }
}

/* Finds the floor and the part of the map Henry is in, and marks both as known. */
// XBOX 0x0011aff0 PC 0x00519880
static void miscMapRecBase(MapWork *work)
{
    int stage = gamew.stage;
    int scene = get_virtual_scene();
    sgVec4 player;
    const MapPartsSet *p_set;

    PlayerGetPos(player, PLAYER_HENRY);
    work->map_id = miscMapDataGetMapIDStageScene(stage, scene, player);
    work->map_parts = miscMapDataGetPartsSet(work->map_id);
    p_set = work->map_parts;
    if (p_set) {
        const MapParts *parts = p_set->parts;
        int start = p_set->start_index;
        int i;
        work->flag.have_map[work->map_id] = 1;
        for (i = 0; i < work->map_parts->num; i++) {
            if (parts->scene == scene) {
                MapRect rect3d;
                MapRect rect2d;
                float x0, x1, y0, y1;
                rect3d = miscMapGetRect3d(work, i);
                rect2d = miscMapGetRect2d(work, i);             /* not used */
                x0 = itof(rect3d.x0);
                x1 = itof(rect3d.x1);
                y0 = itof(rect3d.y0);
                y1 = itof(rect3d.y1);
                if (x0 > x1) {
                    float tmp = x0;
                    x0 = x1;
                    x1 = tmp;
                }
                if (y0 > y1) {
                    float tmp = y0;
                    y0 = y1;
                    y1 = tmp;
                }
                if (player[0] >= x0 && player[0] <= x1 && player[2] >= y0 && player[2] <= y1) {
                    if (start + i < MAP_SCENE_MAX) pass_on[stage](work, start + i);
                }
            }
            parts++;
        }
    }
}

/* Henry is in the round corridor outside the cells. By where he stands, not by where he looks, he sees three of the eight places: the
   pipes there are known from now on. The pipes that turn are the odd ones of the floor, so with the floor turned by an odd number of places they
   are at even places.

   BUG (original): in the second half of the game every step of the loop first sets all four of them back to "seen in the first half". So only a
   pipe at the last of the three places stays marked as seen now, and only those are drawn (miscMapMzMovePipeIsTouch): the map shows at most one of
   them on each floor, and none on a floor that is turned by an odd number of places. */
// XBOX 0x0011b180 PC 0x00519a30
void miscMapMzPipeRec(int scene)
{
    static const float div[4] = { -PI * 0.75f, -PI * 0.25f, PI * 0.25f, PI * 0.75f };
    static const unsigned char pipe_no[4][3] = { { 7, 6, 5 }, { 5, 4, 3 }, { 1, 2, 3 }, { 7, 0, 1 } };
    MapPipe *pf = 0;
    int floor;
    sgVec4 pos;
    float rad;
    int i, index;

    switch (scene) {
    case SCENE_MZ01_CORRIDOR_1F:
        pf = &map_work.flag.mz_pipe_1f;
        floor = MZ_FLOOR_1F;
        break;
    case SCENE_MZ11_CORRIDOR_2F:
        pf = &map_work.flag.mz_pipe_2f;
        floor = MZ_FLOOR_2F;
        break;
    case SCENE_MZ21_CORRIDOR_3F:
        pf = &map_work.flag.mz_pipe_3f;
        floor = MZ_FLOOR_3F;
        break;
    }
    if (!pf) return;
    PlayerGetPos(pos, PLAYER_HENRY);
    rad = sgMathAtanV(pos);
    for (index = 0; index < sizeof(div) / sizeof(div[0]) - 1; index++) {
        if (rad >= div[index] && rad < div[index + 1]) break;
    }
    for (i = 0; i < 3; i++) {
        int pos_no = pipe_no[index][i];
        int rot_n = GameWaterGetFloorRot(floor);
        int val = SEEN_1ST;
        int pipe = (pos_no + rot_n) % 8;
        if (StageInfoIsLatterHalf()) {
            pf->move.pipe_0 = SEEN_1ST;
            pf->move.pipe_1 = SEEN_1ST;
            pf->move.pipe_2 = SEEN_1ST;
            pf->move.pipe_3 = SEEN_1ST;
            val |= SEEN_2ND;
        }
        if (GameWaterIsExistPipe(floor, pos_no)) {
            switch (pipe) {
            case 1:
                pf->move.pipe_0 = val;
                break;
            case 3:
                pf->move.pipe_1 = val;
                break;
            case 5:
                pf->move.pipe_2 = val;
                break;
            case 7:
                pf->move.pipe_3 = val;
                break;
            }
        }
        switch (pos_no) {
        case 1:
            pf->fixed.pipe_4 = val;
            break;
        case 3:
            pf->fixed.pipe_5 = val;
            break;
        case 5:
            pf->fixed.pipe_6 = val;
            break;
        case 7:
            pf->fixed.pipe_7 = val;
            break;
        }
    }
}

/* Has Henry seen the turning pipe that is at this place now, in this half of the game? */
// XBOX 0x0011b370 PC 0x00519c30
static int miscMapMzMovePipeIsTouch(int scene, int pos_no)
{
    int rtv = 0;
    MapPipe *pf = 0;
    int floor, rot_n, pipe, val;

    switch (scene) {
    case SCENE_MZ01_CORRIDOR_1F:
        pf = &map_work.flag.mz_pipe_1f;
        floor = MZ_FLOOR_1F;
        break;
    case SCENE_MZ11_CORRIDOR_2F:
        pf = &map_work.flag.mz_pipe_2f;
        floor = MZ_FLOOR_2F;
        break;
    case SCENE_MZ21_CORRIDOR_3F:
        pf = &map_work.flag.mz_pipe_3f;
        floor = MZ_FLOOR_3F;
        break;
    }
    if (pf) {
        rot_n = GameWaterGetFloorRot(floor);
        pipe = (pos_no + rot_n) % 8;
        val = SEEN_1ST;
        if (StageInfoIsLatterHalf()) val = SEEN_2ND;
        switch (pipe) {
        case 1:
            rtv = pf->move.pipe_0 & val;
            break;
        case 3:
            rtv = pf->move.pipe_1 & val;
            break;
        case 5:
            rtv = pf->move.pipe_2 & val;
            break;
        case 7:
            rtv = pf->move.pipe_3 & val;
            break;
        }
    }
    return rtv;
}

/* the same for what comes from above at this place */
// XBOX 0x0011b450 PC 0x00519d20
static int miscMapMzFixedPipeIsTouch(int scene, int pos_no)
{
    int rtv = 0;
    MapPipe *pf = 0;
    int val;

    switch (scene) {
    case SCENE_MZ01_CORRIDOR_1F:
        pf = &map_work.flag.mz_pipe_1f;
        break;
    case SCENE_MZ11_CORRIDOR_2F:
        pf = &map_work.flag.mz_pipe_2f;
        break;
    case SCENE_MZ21_CORRIDOR_3F:
        pf = &map_work.flag.mz_pipe_3f;
        break;
    }
    if (pf) {
        val = SEEN_1ST;
        if (StageInfoIsLatterHalf()) val = SEEN_2ND;
        switch (pos_no) {
        case 1:
            rtv = pf->fixed.pipe_4 & val;
            break;
        case 3:
            rtv = pf->fixed.pipe_5 & val;
            break;
        case 5:
            rtv = pf->fixed.pipe_6 & val;
            break;
        case 7:
            rtv = pf->fixed.pipe_7 & val;
            break;
        }
    }
    return rtv;
}

/* as miscMapRecBase, and the pipes */
// XBOX 0x0011b500 PC 0x00519de0
static void miscMapMzRec(MapWork *work)
{
    int stage = gamew.stage;
    int scene = get_virtual_scene();
    sgVec4 player;
    const MapPartsSet *p_set;

    PlayerGetPos(player, PLAYER_HENRY);
    work->map_id = miscMapDataGetMapIDStageScene(stage, scene, player);
    work->map_parts = miscMapDataGetPartsSet(work->map_id);
    p_set = work->map_parts;
    if (p_set) {
        const MapParts *parts = p_set->parts;
        int start = p_set->start_index;
        int i;
        work->flag.have_map[work->map_id] = 1;
        for (i = 0; i < work->map_parts->num; i++) {
            if (parts->scene == scene) {
                MapRect rect3d;
                MapRect rect2d;
                float x0, x1, y0, y1;
                rect3d = miscMapGetRect3d(work, i);
                rect2d = miscMapGetRect2d(work, i);             /* not used */
                x0 = itof(rect3d.x0);
                x1 = itof(rect3d.x1);
                y0 = itof(rect3d.y0);
                y1 = itof(rect3d.y1);
                if (x0 > x1) {
                    float tmp = x0;
                    x0 = x1;
                    x1 = tmp;
                }
                if (y0 > y1) {
                    float tmp = y0;
                    y0 = y1;
                    y1 = tmp;
                }
                if (player[0] >= x0 && player[0] <= x1 && player[2] >= y0 && player[2] <= y1) {
                    if (start + i < MAP_SCENE_MAX) pass_on[stage](work, start + i);
                }
            }
            parts++;
        }
    }
    miscMapMzPipeRec(scene);
}

/* The holes are on the map once Henry has seen them: in these scenes as soon as he is there, in three others when he comes into the part of the
   scene where the hole is. The flags are those of hole_ctrl.c, which sets them too when he uses a hole. */
// XBOX 0x0011b6a0 PC 0x00519fa0
static void miscHoleRecord()
{
    static const HoleData hole_data[15] = {
        { 53, GAME_STAGE_SUBWAY, SCENE_SB10_LADDER }, { 39, GAME_STAGE_FOREST, 2 }, { 40, GAME_STAGE_FOREST, 9 }, { 42, GAME_STAGE_FOREST, 18 },
        { 56, GAME_STAGE_FOREST, 15 }, { 57, GAME_STAGE_FOREST, 16 }, { 43, GAME_STAGE_WATER, 34 }, { 54, GAME_STAGE_WATER, SCENE_MZ32_WATER_WHEEL },
        { 59, GAME_STAGE_WATER, SCENE_MZ43_SECOND_START }, { 44, GAME_STAGE_BUILDING, SCENE_BD14_BAR },
        { 45, GAME_STAGE_BUILDING, SCENE_BD18_ARRIVAL }, { 46, GAME_STAGE_BUILDING, 8 }, { 47, GAME_STAGE_HOME, 22 },
        { 55, GAME_STAGE_HOME, SCENE_IE01_STAIRCASE }, { 48, GAME_STAGE_HOSPITAL, 6 },
    };
    static const HoleDataRange hole_data_range_check[3] = {
        { 38, GAME_STAGE_SUBWAY, SCENE_SB03_TOILETS, 723.0f, -870.0f, -450.0f, 45.0f },
        { 51, GAME_STAGE_SUBWAY, SCENE_SB14_TRAIN, 13600.0f, -1200.0f, 10300.0f, 997.0f },
        { 58, GAME_STAGE_BUILDING, SCENE_BD03_SCRATCH, -180.0f, 131.0f, -2590.0f, 2380.0f },
    };
    sgVec4 pos;
    int i;
    int stage = gamew.stage;
    int scene = get_virtual_scene();
    const HoleData *a = hole_data;
    const HoleDataRange *b;

    for (i = 0; i < sizeof(hole_data) / sizeof(hole_data[0]); i++) {
        if (stage == a->stage && scene == a->scene) EVENT_FLAG_ON(a->flag);
        a++;
    }
    PlayerGetPos(pos, PLAYER_HENRY);
    b = hole_data_range_check;
    for (i = 0; i < sizeof(hole_data_range_check) / sizeof(hole_data_range_check[0]); i++) {
        if (stage == b->stage && scene == b->scene) {
            float x0 = b->x0;
            float x1 = b->x1;
            float z0, z1;
            if (x0 > x1) {
                float tmp = x0;
                x0 = x1;
                x1 = tmp;
            }
            z0 = b->z0;
            z1 = b->z1;
            if (z0 > z1) {
                float tmp = z0;
                z0 = z1;
                z1 = tmp;
            }
            if (x0 < pos[0] && pos[0] < x1 && z0 < pos[2] && pos[2] < z1) EVENT_FLAG_ON(b->flag);
        }
        b++;
    }
}

/* Henry peeps into this cell from the middle room. */
// XBOX 0x0011f2c0 PC 0x0051d960
void miscMapMzPeepRec(int scene)
{
    int i;
    const unsigned char *prison;
    unsigned char *dst;
    int floor;

    if (is_prison_room(scene)) {
        floor = GameWaterPrisonSceneToFloor(scene);
        switch (floor) {
        case MZ_FLOOR_1F:
            dst = &map_work.flag.mz_peep[0];
            break;
        case MZ_FLOOR_2F:
            dst = &map_work.flag.mz_peep[1];
            break;
        case MZ_FLOOR_3F:
            dst = &map_work.flag.mz_peep[2];
            break;
        }
        floor -= MZ_FLOOR_1F;
        prison = *(prison_scene + floor);
        for (i = 0; i < 8; i++) {
            if (*prison == scene) {
                *dst |= 1 << i;
                break;
            }
            prison++;
        }
    }
}

// XBOX 0x0011f330 PC 0x0051d9d0
static int miscMapMzPeepGet(int scene)
{
    int i;
    const unsigned char *prison;
    unsigned char *src;
    int floor;

    if (is_prison_room(scene)) {
        floor = GameWaterPrisonSceneToFloor(scene);
        switch (floor) {
        case MZ_FLOOR_1F:
            src = &map_work.flag.mz_peep[0];
            break;
        case MZ_FLOOR_2F:
            src = &map_work.flag.mz_peep[1];
            break;
        case MZ_FLOOR_3F:
            src = &map_work.flag.mz_peep[2];
            break;
        }
        floor -= MZ_FLOOR_1F;
        prison = *(prison_scene + floor);
        for (i = 0; i < 8; i++) {
            if (*prison == scene) return (*src & 1 << i) != 0;
            prison++;
        }
    }
    return 0;
}

static void miscMapDummyRec(void) {}

// XBOX 0x0011b910 PC 0x0051a340
void miscMapRecordPlayerPosForceInit(void) { map_work.player.force_init_flag = 1; }

static __inline void EileenGetSceneOffset(float *ofs)
{
    int stage = gamew.stage;
    GameGetSceneOffset(ofs, stage, EileenStayScene());
}

/* Records where Henry and Eileen are, just before the map or the memos open. His position is the one in his scene, hers has the scene's offset
   added; miscMapEileenTriDraw takes it off again. */
// XBOX 0x0011b920 PC 0x0051a350
void miscMapForceRecordPlayerPos(void)
{
    MapPlayer *p = &map_work.player;
    _PLAYER_WORK *pw = PlayerGetCurrentWork();
    sgVec4 pos;

    PlayerGetPos(pos, PLAYER_HENRY);
    miscMapSetPlayerPos(p, pos, pw->rot[1]);
    if (EileenExistence()) {
        sfObj *obj;
        EileenWork *eil;
        sgVec4 eil_rot, ofs, front;
        float rot;
        EileenGetPos(pos);
        EileenGetSceneOffset(ofs);
        sgVector3Add(pos, pos, ofs);
        EileenGetRot(eil_rot);
        sgQuatMulVector(front, eil_rot, sg_vector_unit_z);
        rot = sgMathAtanV(front);
        obj = EileenObj();
        eil = obj ? EIL_WORK_OF(obj) : 0;
        if (eil && EileenExistence() == EILEEN_IS_ELSEWHERE) {
            EilGetGlobalPos(eil, pos);
            EilGetRot(eil, eil_rot);
            sgQuatMulVector(front, eil_rot, sg_vector_unit_z);
            rot = sgMathAtanV(front);
        }
        miscMapSetPlayerPos(&map_work.eileen, pos, rot);
    }
}

/* Called in every frame of play in the other worlds (game_anotherworld.c). */
// XBOX 0x0011bad0 PC 0x0051a490
void miscMapRecord(void)
{
    static void (*map_rec[13])(MapWork *) = {
        miscMapDummyRec, miscMapDummyRec, miscMapRecBase, miscMapRecBase, miscMapMzRec, miscMapRecBase, miscMapRecBase, miscMapRecBase,
        miscMapRecBase, miscMapDummyRec, miscMapDummyRec, miscMapDummyRec, miscMapDummyRec,
    };
    int stage = gamew.stage;
    sgVec4 pos;
    _PLAYER_WORK *pw = PlayerGetCurrentWork();
    map_rec[stage](&map_work);
    miscHoleRecord();                           /* XBOX: without the argument that the PC version hands over and the function does not take */
    PlayerGetPos(pos, PLAYER_HENRY);
    miscMapRecordPlayerPos(&map_work.player, map_work.map_id, stage, gamew.scene, pos, pw->rot[1]);
    if (EileenExistence()) {
        sfObj *obj;
        EileenWork *eil;
        sgVec4 eil_rot, ofs, front;
        float rot;
        EileenGetPos(pos);
        EileenGetSceneOffset(ofs);
        sgVector3Add(pos, pos, ofs);
        EileenGetRot(eil_rot);
        sgQuatMulVector(front, eil_rot, sg_vector_unit_z);
        rot = sgMathAtanV(front);
        obj = EileenObj();
        eil = obj ? EIL_WORK_OF(obj) : 0;
        if (eil && EileenExistence() == EILEEN_IS_ELSEWHERE) {
            EilGetGlobalPos(eil, pos);
            EilGetRot(eil, eil_rot);
            sgQuatMulVector(front, eil_rot, sg_vector_unit_z);
            rot = sgMathAtanV(front);
        }
        miscMapRecordPlayerPos(&map_work.eileen, map_work.map_id, stage, EileenStayScene(), pos, rot);
    }
}

/* After the first ride of the lift in the building world: its scene, 12, is to be marked on all five floors it passes. They become known, too.

   BUG (original): miscMapGetRect3d looks into the parts of work->map_parts, not of the floor to be marked, so j is an index into the wrong table.
   work->map_parts is still the floor where Henry got in, because miscMapRecord does not run during the demo of the ride. A player does not notice,
   if he got in from scene 3 (door 15 or 20): calculated from the tables, the wrong areas hold his place too, and all five floors are marked. */
// XBOX 0x0011bc50 PC 0x0051a610
void miscMapRecordBdElevator(void)
{
    MapWork *work = &map_work;
    int floor[5] = { BD_FLOOR_4F, BD_FLOOR_5F, BD_FLOOR_6F, BD_FLOOR_7F, BD_FLOOR_8F };
    int i;

    for (i = 0; i < sizeof(floor) / sizeof(floor[0]); i++) {
        MapId id = miscMapDataGetMapIDStageFloor(GAME_STAGE_BUILDING, floor[i]);
        const MapPartsSet *map_parts = miscMapDataGetPartsSet(id);
        const MapPartsSet *p_set = map_parts;
        if (p_set) {
            const MapParts *parts = p_set->parts;
            int start = p_set->start_index;
            sgVec4 player;
            int j;
            PlayerGetPos(player, PLAYER_HENRY);
            work->flag.have_map[id] = 1;
            for (j = 0; j < p_set->num; j++) {
                if (parts->scene == SCENE_BD12_LIFTS) {
                    MapRect rect3d;
                    MapRect rect2d;
                    float x0, x1, y0, y1, tmp;
                    rect3d = miscMapGetRect3d(work, j);
                    rect2d = miscMapGetRect2d(work, j);         /* not used */
                    x0 = itof(rect3d.x0);
                    x1 = itof(rect3d.x1);
                    y0 = itof(rect3d.y0);
                    y1 = itof(rect3d.y1);
                    if (x0 > x1) {
                        tmp = x0;
                        x0 = x1;
                        x1 = tmp;
                    }
                    if (y0 > y1) {
                        tmp = y0;
                        y0 = y1;
                        y1 = tmp;
                    }
                    if (player[0] >= x0 && player[0] <= x1 && player[2] >= y0 && player[2] <= y1) {
                        if (start + j < MAP_SCENE_MAX) pass_on[GAME_STAGE_BUILDING](work, start + j);
                    }
                }
                parts++;
            }
        }
    }
}

// XBOX 0x0011be10 PC 0x0051a7e0
void miscMapFlagDataCopyToSave(void *dst) { *(MapFlag *)dst = map_work.flag; }
// XBOX 0x0011be30 PC 0x0051a800
void miscMapFlagDataCopyFromLoad(void *src) { map_work.flag = *(MapFlag *)src; }

/* ---------------------------------------------------------------- places on the map */

/* From 0 to 1 in max_cnt frames, slow at first, then faster. */
static __inline float get_ratio(int cnt, int max_cnt)
{
    float t;
    if (cnt <= 0) return 0.0f;
    if (cnt >= max_cnt) return 1.0f;
    t = itof(cnt) / itof(max_cnt);
    return t * t;
}

/* Is the scene one of the 24 cells? */
// XBOX 0x0011be50 PC 0x0051a820
static int is_prison_room(int scene)
{
    int i, j;
    const unsigned char *r;

    for (i = 0; i < sizeof(prison_scene) / sizeof(prison_scene[0]); i++) {
        r = prison_scene[i];
        for (j = 0; j < 8; j++) {
            if (scene == r[j]) return 1;
        }
    }
    return 0;
}

/* Returns the cell that was at first where this one is now: its picture is drawn for this one. */
// XBOX 0x0011be90 PC 0x0051a860
static int get_virtual_mz_rot_scene(int org_scene)
{
    int floor = GameWaterPrisonSceneToFloor(org_scene);
    int pos;

    if (floor == MZ_FLOOR_1F || floor == MZ_FLOOR_2F || floor == MZ_FLOOR_3F) {
        pos = GameWaterSceneToPos(floor, org_scene);
        if (pos >= 0 && pos < 8) return prison_scene[floor - MZ_FLOOR_1F][pos];
    }
    return org_scene;
}

/* The floor of a cell's door, but only for the two upper floors, which turn; MAP_FLOOR_NONE for all other doors. */
// XBOX 0x0011bed0 PC 0x0051a8a0
static int mz_door_to_floor_2_3(int door_no)
{
    int rtv = MAP_FLOOR_NONE;

    switch (door_no) {
    case 25: case 26: case 27: case 28: case 29: case 30: case 31: case 32:     /* door_2f and door_3f in game_water.c */
        rtv = MZ_FLOOR_2F;
        break;
    case 33: case 34: case 35: case 36: case 37: case 38: case 39: case 40:
        rtv = MZ_FLOOR_3F;
        break;
    }
    return rtv;
}

/* Where one of the hospital's 22 rooms is in this game: returns the scene that the map's table has at that place. 0: not one of these rooms. */
// XBOX 0x0011bf10 PC 0x0051a8e0
static int hs_scene_to_virtualscene(int current_scene)
{
    int i;

    if (current_scene >= HS_ROOM_FIRST && current_scene <= HS_ROOM_FIRST + HS_ROOM_NUM - 1) {
        for (i = 0; i < HS_ROOM_NUM; i++) {
            if (hs32_roomdata.door_num[i] == current_scene) return i + HS_ROOM_FIRST;
        }
    }
    return 0;
}

/* Are the two rooms on different sides of the corridor? */
// XBOX 0x0011bf40 PC 0x0051a910
static int hs_scene_is_opposit(int scene0, int scene1)
{
    int rtv = 0;
    if ((scene0 <= HS_ROOM_OTHER_SIDE - 1 && scene1 >= HS_ROOM_OTHER_SIDE)
        || (scene1 <= HS_ROOM_OTHER_SIDE - 1 && scene0 >= HS_ROOM_OTHER_SIDE)) rtv = 1;
    return rtv;
}

// XBOX 0x0011bf60 PC 0x0051a930
static void miscMapImgConstruct(MapWork *work)
{
    sf2dQuad *img = &work->map_img;

    sf2dConstruct(img, SF_2D_QUAD);
    sf2dQuadUseSprite(img);
    sf2dQuadSetXYWH(img, (float)(sfSysEnvDrawBufferWidth() / 2), (float)(sfSysEnvDrawBufferHeight() / 2),
                    (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    sf2dQuadSetOffsetXY(img, sfSysEnvDrawBufferWidth() / 2, sfSysEnvDrawBufferHeight() / 2);
    sf2dQuadSetColor(img, 0x80000000, 0x80000000, 0x80000000, 0x80000000);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(img, 0, 0, 512, 512);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(img, SF_2D_QUAD, ALPHA_MIX_80);
    sf2dSetTest(img, SF_2D_QUAD, TEST_ALL_ALPHA);
}

// XBOX 0x0011c050 PC 0x0051aa30
static void miscMapBaseImgConstruct(MapWork *work)
{
    sf2dQuad *img = &work->map_bg;

    sf2dConstruct(img, SF_2D_QUAD);
    sf2dQuadUseSprite(img);
    sf2dQuadSetXYWH(img, (float)(sfSysEnvDrawBufferWidth() / 2), (float)(sfSysEnvDrawBufferHeight() / 2),
                    (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    sf2dQuadSetOffsetXY(img, sfSysEnvDrawBufferWidth() / 2, sfSysEnvDrawBufferHeight() / 2);
    sf2dQuadSetColor(img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(img, 0, 0, 512, 448);
    sf2dSetTest(img, SF_2D_QUAD, TEST_ALL);
}

// XBOX 0x0011c130 PC 0x0051ab10
static void miscMapPlayerImgConstruct(MapWork *work)
{
    sf2dTri *img = &work->player.img;

    sf2dConstruct(img, SF_2D_TRI);
    sf2dTriSetOffsetXY(img, sfSysEnvDrawBufferWidth() / 2, sfSysEnvDrawBufferHeight() / 2);
    work->player.ofs_x = (float)(sfSysEnvDrawBufferWidth() / 2);
    work->player.ofs_y = (float)(sfSysEnvDrawBufferHeight() / 2);
    sf2dTriSetColor(img, 0x80802020, 0x80802020, 0x80802020);
    sf2dSetPrim(img, SF_2D_TRI, PRIM_GOURAUD);
    sf2dSetPrim(img, SF_2D_TRI, PRIM_BLEND);
    sf2dSetAlpha(img, SF_2D_TRI, ALPHA_MIX_80);
    work->player.disp_flag = 0;
    work->player.arrow_timer = 0;
}

// XBOX 0x0011c1e0 PC 0x0051abd0
static void miscMapEileenImgConstruct(MapWork *work)
{
    sf2dTri *img = &work->eileen.img;

    sf2dConstruct(img, SF_2D_TRI);
    sf2dTriSetOffsetXY(img, sfSysEnvDrawBufferWidth() / 2, sfSysEnvDrawBufferHeight() / 2);
    work->eileen.ofs_x = (float)(sfSysEnvDrawBufferWidth() / 2);
    work->eileen.ofs_y = (float)(sfSysEnvDrawBufferHeight() / 2);
    sf2dTriSetColor(img, 0x80202080, 0x80202080, 0x80202080);
    sf2dSetPrim(img, SF_2D_TRI, PRIM_GOURAUD);
    sf2dSetPrim(img, SF_2D_TRI, PRIM_BLEND);
    sf2dSetAlpha(img, SF_2D_TRI, ALPHA_MIX_80);
    work->eileen.disp_flag = 0;
    work->eileen.arrow_timer = 0;
}

/* the arrows that say there is a map of the floor above (PAGE_UP) or below (PAGE_DOWN).
   It has no place of its own on the Xbox: the compiler put it, twice, into miscMapInit0 (0x11c2f0), which follows miscMapPlayerInit (0x11c290) at
   once. */
static void miscMapArrowImgConstruct(MapArrow *arw, int dir)
{
    sf2dConstruct(&arw->img, SF_2D_TRI);
    switch (dir) {
    case PAGE_UP:
        sf2dTriSetXY(&arw->img, (float)(sfSysEnvDrawBufferWidth() / 2), 36.0f, (float)(sfSysEnvDrawBufferWidth() / 2 - 12), 48.0f,
                     (float)(sfSysEnvDrawBufferWidth() / 2 + 12), 48.0f);
        break;
    case PAGE_DOWN:
        sf2dTriSetXY(&arw->img, (float)(sfSysEnvDrawBufferWidth() / 2), (float)(sfSysEnvDrawBufferHeight() - 44),
                     (float)(sfSysEnvDrawBufferWidth() / 2 - 12), (float)(sfSysEnvDrawBufferHeight() - 56),
                     (float)(sfSysEnvDrawBufferWidth() / 2 + 12), (float)(sfSysEnvDrawBufferHeight() - 56));
        break;
    }
    sf2dSetPrim(&arw->img, SF_2D_TRI, PRIM_BLEND);
    sf2dSetAlpha(&arw->img, SF_2D_TRI, ALPHA_MIX_80);
    sf2dTriSetColor(&arw->img, 0x80206020, 0x80206020, 0x80206020);
    arw->flag = 0;
}

// XBOX 0x0011c290 PC 0x0051add0
static void miscMapPlayerInit(MapPlayer *p)
{
    sgVec4 pos;

    PlayerGetPos(pos, PLAYER_HENRY);
    memset(p, 0, sizeof(*p));
    p->init_flag = 1;
    p->force_init_flag = 1;
    p->stage = gamew.stage;
    p->scene = gamew.scene;
    p->map_id = miscMapDataGetMapIDStageScene(p->stage, p->scene, pos);
}

// XBOX 0x0011c2f0 PC 0x0051ae30
static void miscMapInit0(MapWork *work)
{
    get_virtual_scene();
    memset(work, 0, sizeof(*work));
    work->scale = 1.0f;
    work->mx = (float)(sfSysEnvDrawBufferWidth() / 2);
    work->my = (float)(sfSysEnvDrawBufferHeight() / 2);
    miscMapImgConstruct(work);
    miscMapBaseImgConstruct(work);
    miscMapPlayerInit(&work->player);
    miscMapPlayerImgConstruct(work);
    miscMapPlayerInit(&work->eileen);
    miscMapEileenImgConstruct(work);
    miscMapArrowImgConstruct(&work->arw_up, PAGE_UP);
    miscMapArrowImgConstruct(&work->arw_down, PAGE_DOWN);
    work->morph_flag = 0;
}

/* From a position in a scene (src) to a place on the map (dst). For a cell on a turned floor, and for a room on the other side of the hospital's
   corridor, src itself is turned too. If no part of the map has the position, dst stays as it was. */
// XBOX 0x0011c500 PC 0x0051aee0
static void miscMapCalculatePosition(float *dst, float *src, MapWork *work, int scene)
{
    static MapRect rect_hs17 = { 740, -360, -480, 360 };        /* these two rooms are longer than the others */
    static MapRect rect_hs20 = { 630, -360, -480, 360 };
    int v_scene = 0;
    const MapParts *parts;
    int i, stage;

    /* which part's place on the map is used */
    if (!work->map_parts) return;
    parts = work->map_parts->parts;
    if (!parts) return;
    stage = gamew.stage;
    if (stage == GAME_STAGE_WATER) {
        int floor = GameWaterPrisonSceneToFloor(scene);
        int pos_no = GameWaterSceneToPos(floor, scene);
        int tmp = GameWaterGetDefaultRotScene(floor, pos_no);
        if (tmp != -1) {
            sgVec4 rot_q;
            int rot_n = GameWaterGetFloorRot(floor);
            scene = tmp;
            sgQuatFromAxisAngle(rot_q, sg_vector_unit_y, rot_n * (PI / 4));
            sgQuatMulVector(src, rot_q, src);
        }
    } else if (stage == GAME_STAGE_HOSPITAL) {
        v_scene = hs_scene_to_virtualscene(scene);
        if (v_scene) {
            if (hs_scene_is_opposit(v_scene, scene)) {
                sgVec4 rot_q;
                sgQuatFromAxisAngle(rot_q, sg_vector_unit_y, PI);
                sgQuatMulVector(src, rot_q, src);
            }
            scene = v_scene;
        }
    }

    /* which part of that scene has the position */
    for (i = 0; i < work->map_parts->num; i++) {
        if (parts->scene == scene) {
            MapRect rect3d;
            MapRect rect2d;
            float x0, x1, y0, y1;
            rect3d = miscMapGetRect3d(work, i);
            rect2d = miscMapGetRect2d(work, i);
            x0 = itof(rect3d.x0);
            x1 = itof(rect3d.x1);
            y0 = itof(rect3d.y0);
            y1 = itof(rect3d.y1);
            if (stage == GAME_STAGE_HOSPITAL && v_scene) {
                int r_scene = hs32_roomdata.door_num[v_scene - HS_ROOM_FIRST];
                switch (r_scene) {
                case 17:
                    x0 = itof(rect_hs17.x0);
                    x1 = itof(rect_hs17.x1);
                    y0 = itof(rect_hs17.y0);
                    y1 = itof(rect_hs17.y1);
                    break;
                case 20:
                    x0 = itof(rect_hs20.x0);
                    x1 = itof(rect_hs20.x1);
                    y0 = itof(rect_hs20.y0);
                    y1 = itof(rect_hs20.y1);
                    break;
                }
                if (hs_scene_is_opposit(v_scene, r_scene)) {
                    x0 *= -1.0f;
                    x1 *= -1.0f;
                    y0 *= -1.0f;
                    y1 *= -1.0f;
                }
            }
            if (x0 > x1) {
                float tmp = x0;
                x0 = x1;
                x1 = tmp;
            }
            if (y0 > y1) {
                float tmp = y0;
                y0 = y1;
                y1 = tmp;
            }
            if (x0 <= src[0] && src[0] <= x1 && src[2] >= y0 && src[2] <= y1) {
                /* as far between the edges in the picture as between those in the scene */
                float len, p_len, ratio, tmp;
                float r2x0 = itof(rect2d.x0), r2x1 = itof(rect2d.x1), r2y0 = itof(rect2d.y0), r2y1 = itof(rect2d.y1);
                len = sgMathAbsF(itof(rect3d.x1 - rect3d.x0));
                p_len = sgMathAbsF(src[0] - itof(rect3d.x0));
                ratio = p_len / len;
                tmp = r2x0 + (r2x1 - r2x0) * ratio;
                dst[0] = parts->x + tmp;
                len = sgMathAbsF(itof(rect3d.y1 - rect3d.y0));
                p_len = sgMathAbsF(src[2] - itof(rect3d.y0));
                ratio = p_len / len;
                tmp = r2y0 + (r2y1 - r2y0) * ratio;
                dst[1] = parts->y + tmp;
                return;
            }
        }
        parts++;
    }
}

/* The same for a direction. */
// XBOX 0x0011ca00 PC 0x0051b2f0
static float miscMapCalculateRot(float rot, int scene)
{
    float rtv = rot;
    int stage = gamew.stage;

    if (stage == GAME_STAGE_WATER) {
        if (GameWaterIsRotScene(scene)) {
            int floor = GameWaterPrisonSceneToFloor(scene);
            int rot_n = GameWaterGetFloorRot(floor);
            rtv = rot + rot_n * (PI / 4);
        }
    } else if (stage == GAME_STAGE_HOSPITAL) {
        int v_scene = hs_scene_to_virtualscene(scene);
        if (v_scene && hs_scene_is_opposit(v_scene, scene)) rtv = rot + PI;
    }
    return rtv;
}

/* ---------------------------------------------------------------- the arrows for Henry and Eileen */

/* an arrow at pos that points to rad; 0 is down */
// XBOX 0x0011ca80 PC 0x0051b370
static void DrawTri(sf2dTri *img, float *pos, float rad, unsigned int aabbggrr)
{
    static sgVec4 base_tri[3] = { { 0.0f, 12.0f, 0.0f, 1.0f }, { 6.0f, -6.0f, 0.0f, 1.0f }, { -6.0f, -6.0f, 0.0f, 1.0f } };
    sgVec4 rot_q;
    sgVec4 tri[3];
    int i;

    sf2dTriSetColor(img, aabbggrr, aabbggrr, aabbggrr);
    sgQuatFromAxisAngle(rot_q, sg_vector_unit_z, rad);
    for (i = 0; i < sizeof(base_tri) / sizeof(base_tri[0]); i++) {
        sgQuatMulVector(tri[i], rot_q, base_tri[i]);
        sgVector3Add(tri[i], pos, tri[i]);
    }
    sf2dTriSetXY(img, tri[0][0], tri[0][1], tri[1][0], tri[1][1], tri[2][0], tri[2][1]);
    sf2dDraw(img, SF_2D_TRI);
}

/* The blue arrow at Henry's place: it appears within 16 frames, then it gets weaker and stronger every 32 frames. */
// XBOX 0x0011cb10 PC 0x0051b420
static void miscMapPlayerTriDraw(MapWork *work)
{
    static int index, history_count = 0;
    MapPlayer *pl = &work->player;
    sf2dTri *img = &work->player.img;
    unsigned char a;
    unsigned int col;
    sgVec4 pos;
    float rot, alpha;
    int cnt;
    int v_scene = get_virtual_scene();

    switch (pl->draw_step) {
    case ARROW_STEP_INIT:
        work->player.arrow_timer = 0;
        history_count = 0;
        index = pl->head;
        pl->draw_step++;
    /* fall through */
    case ARROW_STEP_APPEAR:
        alpha = get_ratio(work->player.arrow_timer, frames(16.0f)) * 96.0f + 32.0f;
        a = ftoi(alpha);
        col = a << 24 | 0x802020;
        rot = pl->rot[index];
        sgVectorCopy(pos, pl->pos[index]);
        pos[3] = 1.0f;
        miscMapCalculatePosition(pos, pos, work, v_scene);
        rot = miscMapCalculateRot(rot, v_scene);
        DrawTri(img, pos, rot, col);
        cnt = ++work->player.arrow_timer;
        if (cnt >= frames(16.0f)) {
            work->player.arrow_timer = 0;
            index = 0;
            history_count++;
        }
        if (history_count > 0) pl->draw_step++;
        break;
    case ARROW_STEP_PULSE:
        index = pl->tail;
        cnt = work->player.arrow_timer;
        alpha = sgMathClampF(sgMathCosF(cnt * (PI * 2) / frames(32.0f)) * 32.0f + 96.0f, 0.0f, 255.0f);
        a = ftoi(alpha);
        col = a << 24 | 0x802020;
        rot = pl->rot[index];
        sgVectorCopy(pos, pl->pos[index]);
        pos[3] = 1.0f;
        miscMapCalculatePosition(pos, pos, work, v_scene);
        rot = miscMapCalculateRot(rot, v_scene);
        DrawTri(img, pos, rot, col);
        cnt = ++work->player.arrow_timer;
        if (cnt > frames(32.0f)) work->player.arrow_timer = 0;
        break;
    }
}

/* The same for Eileen, in red. */
// XBOX 0x0011cee0 PC 0x0051b760
static void miscMapEileenTriDraw(MapWork *work)
{
    static int index, history_count = 0;
    MapPlayer *eileen = &work->eileen;
    sf2dTri *img = &work->eileen.img;
    unsigned char a;
    unsigned int col;
    sgVec4 pos;
    float rot, alpha;
    int cnt;
    int v_scene = get_virtual_scene_eileen();
    sgVec4 ofs;

    EileenGetSceneOffset(ofs);
    switch (eileen->draw_step) {
    case ARROW_STEP_INIT:
        work->eileen.arrow_timer = 0;
        history_count = 0;
        index = eileen->head;
        eileen->draw_step++;
    /* fall through */
    case ARROW_STEP_APPEAR:
        alpha = get_ratio(work->eileen.arrow_timer, frames(16.0f)) * 96.0f + 32.0f;
        a = ftoi(alpha);
        col = a << 24 | 0x202080;
        rot = eileen->rot[index];
        sgVector3Sub(pos, eileen->pos[index], ofs);
        pos[3] = 1.0f;
        miscMapCalculatePosition(pos, pos, work, v_scene);
        rot = miscMapCalculateRot(rot, v_scene);
        DrawTri(img, pos, rot, col);
        cnt = ++work->eileen.arrow_timer;
        if (cnt >= frames(16.0f)) {
            work->eileen.arrow_timer = 0;
            index = 0;
            history_count++;
        }
        if (history_count > 0) eileen->draw_step++;
        break;
    case ARROW_STEP_PULSE:
        index = eileen->tail;
        cnt = work->eileen.arrow_timer;
        alpha = sgMathClampF(sgMathCosF(cnt * (PI * 2) / frames(32.0f)) * 32.0f + 96.0f, 0.0f, 255.0f);
        a = ftoi(alpha);
        col = a << 24 | 0x202080;
        rot = eileen->rot[index];
        sgVector3Sub(pos, eileen->pos[index], ofs);
        pos[3] = 1.0f;
        miscMapCalculatePosition(pos, pos, work, v_scene);
        rot = miscMapCalculateRot(rot, v_scene);
        DrawTri(img, pos, rot, col);
        cnt = ++work->eileen.arrow_timer;
        if (cnt > frames(32.0f)) work->eileen.arrow_timer = 0;
        break;
    }
}

/* ---------------------------------------------------------------- keys, change of floor and zoom */

/* steps inside steps, as in misc_map_memo.c */
static __inline void stepPush(void) { map_step_work.level++; }
static __inline void stepPop(void) { map_step_work.level--; }
static __inline int stepGet(void) { return map_step_work.step[map_step_work.level]; }

/* XBOX: stepSet (below, in front of miscMapExec) and stepUp are functions of their own, the first of this file in the program (0x11a890,
   0x11a8c0); in the PC program they went into their callers. */
// XBOX 0x0011a8c0
static void stepUp(void)
{
    int i;
    map_step_work.step[map_step_work.level]++;
    for (i = map_step_work.level + 1; i < STEP_DEPTH; i++) map_step_work.step[i] = 0;
}

/* What the player wants: returns MAP_... */
// XBOX 0x0011d2d0 PC 0x0051bad0
static int miscMapHandle(MapWork *work)
{
    int rtv = MAP_NONE;
    MapId m_id = work->map_id;
    unsigned int trig;
    int stage;

    if (GamePadChkTrg(0, KEY_CANCEL)) {
        rtv = MAP_CLOSE;
    } else if (GamePadChkTrg(0, KEY_ACTION)) {
        rtv = MAP_ZOOM;
    } else if (GamePadChkTrg(0, KEY_MAP)) {     /* XBOX: the map key leads to the memos (on the PC it closes the map) */
        rtv = MAP_MEMO;
    } else {
        trig = sfPadGetTrigger(0);
        stage = gamew.stage;
        if (trig & SF_PAD_UP) m_id = miscMapDataGetNextMapID(stage, m_id);
        else if (trig & SF_PAD_DOWN) m_id = miscMapDataGetPrevMapID(stage, m_id);
        if (work->flag.have_map[m_id] && work->map_id != m_id) {
            work->change_map_id = m_id;
            rtv = MAP_CHANGE;
            /* BUG (original): LEFT where DOWN is meant, so is_next stays 1 on the way down. Nobody notices: both ways have the same sound. */
            if (trig & SF_PAD_UP) work->is_next = 1;
            else if (trig & SF_PAD_LEFT) work->is_next = 0;
        }
    }
    return rtv;
}

static __inline int IsSameFloor(MapWork *work, int stage, int scene, float *pos)
{
    MapId id = miscMapDataGetMapIDStageScene(stage, scene, pos);
    return id == work->map_id;
}

/* Fades to black, changes to the map of another floor and fades in again. Returns 1 when done. */
// XBOX 0x0011d390 PC 0x0051bc00
static int miscMapChange(MapWork *work)
{
    int rtv = 0;
    MapId next_m_id, prev_m_id;
    int stage = gamew.stage;
    int scene = get_virtual_scene();
    sgVec4 pos;

    stepPush();
    switch (stepGet()) {
    case CHANGE_STEP_INIT:
        if (work->is_next) sfSeSysCallEx(SE_MAP_FLOOR);         /* both branches are the same */
        else sfSeSysCallEx(SE_MAP_FLOOR);
        stepUp();
    /* fall through */
    case CHANGE_STEP_FADE_OUT:
        if (miscMMFade(FADE_SPEED) == FADE_MAX) stepUp();
        break;
    case CHANGE_STEP_CHANGE:
        work->map_id = work->change_map_id;
        work->map_tex = miscMapDataGetTextureData(work->map_id);
        work->map_parts = miscMapDataGetPartsSet(work->map_id);
        work->mark_parts = miscMapDataGetMarkPartsSet(work->map_id);
        next_m_id = miscMapDataGetNextMapID(stage, work->map_id);
        prev_m_id = miscMapDataGetPrevMapID(stage, work->map_id);
        if (work->flag.have_map[next_m_id] && work->map_id != next_m_id) work->arw_up.flag = 1;
        else work->arw_up.flag = 0;
        if (work->flag.have_map[prev_m_id] && work->map_id != prev_m_id) work->arw_down.flag = 1;
        else work->arw_down.flag = 0;
        PlayerGetPos(pos, PLAYER_HENRY);
        work->player.disp_flag = IsSameFloor(work, stage, scene, pos);
        EileenGetPos(pos);
        if (EileenExistence() && IsSameFloor(work, EileenStayStage(), EileenStayScene(), pos)) work->eileen.disp_flag = 1;
        else work->eileen.disp_flag = 0;
        stepUp();
    /* fall through */
    case CHANGE_STEP_FADE_IN:
        if (miscMMFade(-FADE_SPEED) == 0) rtv = 1;
        break;
    }
    stepPop();
    return rtv;
}

/* Where Henry is on the map, for zoom_in. */
// XBOX 0x0011d580 PC 0x0051be60
static int zoom_init(MapWork *work)
{
    MapPlayer *pl = &work->player;
    int index;
    int v_scene = get_virtual_scene();
    sgVec4 pos;

    index = pl->tail;
    sgVectorCopy(pos, pl->pos[index]);
    pos[3] = 1.0f;
    miscMapCalculatePosition(pos, pos, work, v_scene);
    work->map_player_pos[0] = pos[0];
    work->map_player_pos[1] = pos[1];
    work->vx = work->vy = 0.0f;
    return 1;
}

/* Half the width or height of the enlarged map. The two limits keep its middle so that no edge of it comes into the screen. */
static __inline float zoomHalf(int size) { return 0.5f * (itof(size) * ZOOM); }
#define ZOOM_LIMIT_HIGH(v, size) if (zoomHalf(size()) < v) v = zoomHalf(size())
#define ZOOM_LIMIT_LOW(v, size) if (zoomHalf(size()) + v < size()) v = (float)size() - zoomHalf(size())

static __inline void tri_alpha_set(sf2dTri *img, unsigned char alpha)
{
    unsigned int col = alpha << 24 | (img->v[0].col & 0xffffff);
    sf2dTriSetColor(img, col, col, col);
}

/* The map grows within a fifth of a second. If Henry is on this floor, his place moves toward the middle, as far as the edges allow. Returns 1 when
   done; so do the next two functions. */
// XBOX 0x0011d610 PC 0x0051bef0
static int zoom_in(MapWork *work)
{
    static float dst_x, dst_y;
    int rtv = 0;
    float ratio, alpha;

    if (work->zoom_timer == 0) {
        sfSysEnvSetBlurRatio(0.75f);
        work->mx = dst_x = (float)(sfSysEnvDrawBufferWidth() / 2);
        work->my = dst_y = (float)(sfSysEnvDrawBufferHeight() / 2);
        if (work->player.disp_flag) {
            dst_x = (float)(sfSysEnvDrawBufferWidth() / 2) - (work->map_player_pos[0] - (float)(sfSysEnvDrawBufferWidth() / 2)) * ZOOM;
            ZOOM_LIMIT_HIGH(dst_x, sfSysEnvDrawBufferWidth);
            else ZOOM_LIMIT_LOW(dst_x, sfSysEnvDrawBufferWidth);
            dst_y = (float)(sfSysEnvDrawBufferHeight() / 2) - (work->map_player_pos[1] - (float)(sfSysEnvDrawBufferHeight() / 2)) * ZOOM;
            ZOOM_LIMIT_HIGH(dst_y, sfSysEnvDrawBufferHeight);
            else ZOOM_LIMIT_LOW(dst_y, sfSysEnvDrawBufferHeight);
        }
    }
    work->zoom_timer++;
    ratio = get_ratio(work->zoom_timer, sfSysEnvFPS() / 5);
    work->mes_alpha_ratio = 1.0f - ratio;
    alpha = 128.0f - ratio * 128.0f;
    tri_alpha_set(&work->arw_up.img, ftoi(alpha));
    tri_alpha_set(&work->arw_down.img, ftoi(alpha));
    work->mx = (float)(sfSysEnvDrawBufferWidth() / 2) + (dst_x - (float)(sfSysEnvDrawBufferWidth() / 2)) * ratio;
    work->my = (float)(sfSysEnvDrawBufferHeight() / 2) + (dst_y - (float)(sfSysEnvDrawBufferHeight() / 2)) * ratio;
    work->scale = 1.0f + (ZOOM - 1.0f) * ratio;
    if (work->zoom_timer >= sfSysEnvFPS() / 5) {
        sfSysEnvSetBlurRatio(0.0f);
        work->zoom_timer = 0;
        work->scale = ZOOM;
        rtv = 1;
    }
    return rtv;
}

/* The enlarged map: the direction keys move it, until the player ends the zoom. */
// XBOX 0x0011daf0 PC 0x0051c2e0
static int zoom_handle(MapWork *work)
{
    int rtv = 0;
    unsigned int pad;

    work->mes_alpha_ratio = 0.0f;
    if (GamePadChkTrg(0, KEY_CANCEL) || GamePadChkTrg(0, KEY_ACTION)) {
        work->zoom_timer = 0;
        rtv = 1;
    } else {
        pad = sfPadGetForMenu(0);
        if (pad & SF_PAD_UP) {
            work->my += ZOOM_SPEED;
            ZOOM_LIMIT_HIGH(work->my, sfSysEnvDrawBufferHeight);
        } else if (pad & SF_PAD_DOWN) {
            work->my -= ZOOM_SPEED;
            ZOOM_LIMIT_LOW(work->my, sfSysEnvDrawBufferHeight);
        }
        if (pad & SF_PAD_LEFT) {
            work->mx += ZOOM_SPEED;
            ZOOM_LIMIT_HIGH(work->mx, sfSysEnvDrawBufferWidth);
        } else if (pad & SF_PAD_RIGHT) {
            work->mx -= ZOOM_SPEED;
            ZOOM_LIMIT_LOW(work->mx, sfSysEnvDrawBufferWidth);
        }
    }
    return rtv;
}

// XBOX 0x0011ddb0 PC 0x0051c500
static int zoom_out(MapWork *work)
{
    static float src_x, src_y;
    int rtv = 0;
    float ratio, alpha;

    if (work->zoom_timer == 0) {
        sfSysEnvSetBlurRatio(0.75f);
        src_x = work->mx;
        src_y = work->my;
    }
    work->zoom_timer++;
    ratio = get_ratio(work->zoom_timer, sfSysEnvFPS() / 5);
    work->mes_alpha_ratio = ratio;
    alpha = ratio * 128.0f;
    tri_alpha_set(&work->arw_up.img, ftoi(alpha));
    tri_alpha_set(&work->arw_down.img, ftoi(alpha));
    work->mx = src_x + ((float)(sfSysEnvDrawBufferWidth() / 2) - src_x) * ratio;
    work->my = src_y + ((float)(sfSysEnvDrawBufferHeight() / 2) - src_y) * ratio;
    work->scale = ZOOM - (ZOOM - 1.0f) * ratio;
    if (work->zoom_timer >= sfSysEnvFPS() / 5) {
        sfSysEnvSetBlurRatio(0.0f);
        work->zoom_timer = 0;
        work->scale = 1.0f;
        rtv = 1;
    }
    return rtv;
}

/* The whole zoom, from the first key to the second. Returns 1 when the map has its usual size again. */
// XBOX 0x0011dfa0 PC 0x0051c6b0
static int miscMapZoomHandle(MapWork *work)
{
    int rtv = 0;

    stepPush();
    switch (stepGet()) {
    case ZOOM_STEP_INIT:
        zoom_init(work);
        stepUp();
    /* fall through */
    case ZOOM_STEP_IN:
        if (zoom_in(work)) stepUp();
        break;
    case ZOOM_STEP_SHOW:
        if (zoom_handle(work)) stepUp();
        break;
    case ZOOM_STEP_OUT:
        if (zoom_out(work)) rtv = 1;
        break;
    }
    stepPop();
    return rtv;
}

/* ---------------------------------------------------------------- drawing */

/* one part of the map */
// XBOX 0x0011e030 PC 0x0051c7c0
static void draw_one_parts(sf2dQuad *img, const MapParts *parts, sgTexData *tex, unsigned int cbp, unsigned int col)
{
    sf2dQuadSetUV(img, parts->u0, parts->v0, parts->u1, parts->v1);
    sf2dQuadSetOffsetXY(img, 0, 0);
    sf2dQuadSetXYWH(img, parts->x, parts->y, parts->w, parts->h);
    sf2dSetTexData(img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(img, SF_2D_QUAD, cbp, 0);
    sf2dQuadSetColor(img, col, col, col, col);
    sf2dDraw(img, SF_2D_QUAD);
}

/* the handwritten labels that belong to a part; index: the part's place in the table of its floor */
// XBOX 0x0011e0b0 PC 0x0051c840
static void miscMapDrawNameParts(MapId m_id, int index, sgTexData *tex, unsigned int cbp, unsigned int col)
{
    static sf2dQuad img;
    static char flag = 0;
    const MapNameSet *info = miscMapDataGetNameMarkInfo(m_id);
    const MapName *mark;
    int i;

    if (!flag) {
        sf2dConstruct(&img, SF_2D_QUAD);
        sf2dQuadUseSprite(&img);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetAlpha(&img, SF_2D_QUAD, ALPHA_MIX_80);
        sf2dSetTest(&img, SF_2D_QUAD, TEST_ALL_ALPHA);
        flag++;
    }
    if (info) {
        mark = info->mark;
        sf2dSetTexData(&img, SF_2D_QUAD, tex, 1, 0);
        sf2dSetClutData(&img, SF_2D_QUAD, cbp, 0);
        for (i = 0; i < info->num; i++) {
            if (index == mark->parent_index) {
                sf2dQuadSetUV(&img, mark->u, mark->v, mark->u + mark->w, mark->v + mark->h);
                sf2dQuadSetXYWH(&img, (float)mark->x, (float)mark->y, (float)mark->w, (float)mark->h);
                sf2dQuadSetColor(&img, col, col, col, col);
                sf2dDraw(&img, SF_2D_QUAD);
            }
            mark++;
        }
    }
}

/* The pictures of the parts are white lines, which these colors turn into ink. */
#define COL_NOW 0x80000000                      /* black: seen in this half of the game */
#define COL_BEFORE 0x80303030                   /* gray: only in the first half */
#define COL_PEEP 0x50100000                     /* thin, nearly black: a cell he has only peeped into */

/* The parts of the floor Henry has been in. In the second half of the game those he has not visited again are gray. */
// XBOX 0x0011e230 PC 0x0051c9c0
static void miscMapDrawParts(MapWork *work, sgTexData *tex, unsigned int cbp)
{
    int i;
    const MapParts *parts = work->map_parts->parts;
    int start, parts_num, stage, check_flag;

    if (!parts) return;
    start = work->map_parts->start_index;
    parts_num = work->map_parts->num;
    stage = gamew.stage;
    check_flag = SEEN_1ST;
    if (StageInfoIsLatterHalf()) {
        for (i = 0; i < parts_num; i++) {
            if (is_pass[stage](work, start + i) == SEEN_1ST) {
                draw_one_parts(&work->map_img, parts, tex, cbp, COL_BEFORE);
                miscMapDrawNameParts(work->map_id, i, tex, cbp, COL_BEFORE);
            }
            parts++;
        }
        check_flag = SEEN_2ND;
    }
    parts = work->map_parts->parts;
    for (i = 0; i < parts_num; i++) {
        if (is_pass[stage](work, start + i) == check_flag) {
            draw_one_parts(&work->map_img, parts, tex, cbp, COL_NOW);
            miscMapDrawNameParts(work->map_id, i, tex, cbp, COL_NOW);
        }
        parts++;
    }
}

/* the subway's train, at one of its two places */
// XBOX 0x0011e380 PC 0x0051cb00
static void miscMapDrawSubwayTrain(unsigned int col)
{
    static struct { short x, y, w, h, u0, v0, u1, v1; } d[2][2] = {
        { { 112, 208, 72, 32, 0, 336, 72, 368 }, { 176, 208, 80, 32, 72, 336, 152, 368 } },
        { { 32, 208, 80, 32, 0, 368, 80, 400 }, { 104, 208, 80, 32, 80, 368, 160, 400 } },
    };
    static sf2dQuad train;
    static unsigned char flag = 0;
    sgTexData *tex = sf2dGetTex(SB_MAP_ARC, 3);
    unsigned int cbp = sf2dGetCBP(SB_MAP_ARC, 3);
    int i;

    if (!flag) {
        sf2dConstruct(&train, SF_2D_QUAD);
        sf2dQuadUseSprite(&train);
        sf2dSetPrim(&train, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetAlpha(&train, SF_2D_QUAD, ALPHA_MIX_80);
        sf2dSetPrim(&train, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dSetTest(&train, SF_2D_QUAD, TEST_ALL_ALPHA);
        flag++;
    }
    if (!EVENT_FLAG_CHECK(EVENT_SB_TRAIN_MOVED)) {
        for (i = 0; i < 2; i++) {
            sf2dQuadSetUV(&train, d[0][i].u0, d[0][i].v0, d[0][i].u1, d[0][i].v1);
            sf2dQuadSetXYWH(&train, (float)d[0][i].x, (float)d[0][i].y, (float)d[0][i].w, (float)d[0][i].h);
            sf2dQuadSetColor(&train, col, col, col, col);
            sf2dSetTexData(&train, SF_2D_QUAD, tex, 1, 0);
            sf2dSetClutData(&train, SF_2D_QUAD, cbp, 0);
            sf2dDraw(&train, SF_2D_QUAD);
        }
    } else {
        for (i = 0; i < 2; i++) {
            sf2dQuadSetUV(&train, d[1][i].u0, d[1][i].v0, d[1][i].u1, d[1][i].v1);
            sf2dQuadSetXYWH(&train, (float)d[1][i].x, (float)d[1][i].y, (float)d[1][i].w, (float)d[1][i].h);
            sf2dQuadSetColor(&train, col, col, col, col);
            sf2dSetTexData(&train, SF_2D_QUAD, tex, 1, 0);
            sf2dSetClutData(&train, SF_2D_QUAD, cbp, 0);
            sf2dDraw(&train, SF_2D_QUAD);
        }
    }
}

// XBOX 0x0011e5b0 PC 0x0051cd30
static void miscMapDrawPartsSb(MapWork *work, sgTexData *tex, unsigned int cbp)
{
    unsigned int col;

    miscMapDrawParts(work, tex, cbp);
    if (work->map_id == MAP_ID_SB_B3 && EVENT_FLAG_CHECK(EVENT_SB_TRAIN_ON_MAP)) {
        col = COL_NOW;
        if (StageInfoIsLatterHalf()) col = COL_BEFORE;
        if (EVENT_FLAG_CHECK(EVENT_SB_TRAIN_ON_MAP_AGAIN)) col = COL_NOW;
        miscMapDrawSubwayTrain(col);
    }
}

/* The entry of a scene in the table of a floor; 0 if there is none. The next function is the same. */
static __inline const MapParts *get_virtual_mz_parts(const MapParts *org_parts, int org_scene, int num)
{
    int i;

    for (i = 0; i < num; i++) {
        if (org_parts->scene == org_scene) return org_parts;
        org_parts++;
    }
    return 0;
}

static __inline const MapParts *get_virtual_hs_parts(const MapParts *org_parts, int org_scene, int num)
{
    int i;

    for (i = 0; i < num; i++) {
        if (org_parts->scene == org_scene) return org_parts;
        org_parts++;
    }
    return 0;
}

/* the hole in the floor of the cell at this place */
// XBOX 0x0011e610 PC 0x0051cd90
static void miscMapDrawMzHole(int pos_no, unsigned int col)
{
    static unsigned short xy[8][2] = {
        { 240, 164 }, { 216, 184 }, { 218, 222 }, { 238, 246 }, { 268, 246 }, { 288, 220 }, { 288, 188 }, { 268, 164 },
    };
    static sf2dQuad hole;
    static unsigned char flag = 0;
    sgTexData *tex = sf2dGetTex(MZ_MAP_ARC, 0);
    unsigned int cbp = sf2dGetCBP(MZ_MAP_ARC, 0);

    if (!flag) {
        sf2dConstruct(&hole, SF_2D_QUAD);
        sf2dSetPrim(&hole, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetAlpha(&hole, SF_2D_QUAD, ALPHA_MIX_80);
        sf2dSetPrim(&hole, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dQuadSetUV(&hole, 336, 0, 360, 24);
        flag++;
    }
    sf2dSetTest(&hole, SF_2D_QUAD, TEST_ALL_ALPHA);
    sf2dQuadSetColor(&hole, col, col, col, col);
    sf2dSetTexData(&hole, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&hole, SF_2D_QUAD, cbp, 0);
    sf2dQuadSetXYWH(&hole, (float)xy[pos_no][0], (float)xy[pos_no][1], 24.0f, 24.0f);
    sf2dDraw(&hole, SF_2D_QUAD);
}

/* What is at a place of the round corridor: a pipe with water in it, a dry pipe, or water that runs out. col is not used. */
// XBOX 0x0011e730 PC 0x0051cec0
static void miscMapDrawMzPipe(int floor, int pos_no, unsigned int col)
{
    static unsigned short xy[8][2] = {
        { 258, 144 }, { 215, 163 }, { 202, 206 }, { 217, 257 }, { 258, 275 }, { 298, 258 }, { 316, 210 }, { 300, 164 },
    };
    static sf2dQuad pipe;
    static unsigned char flag = 0;
    sgTexData *tex = sf2dGetTex(MZ_MAP_ARC, 0);
    unsigned int cbp = sf2dGetCBP(MZ_MAP_ARC, 0);
    int is_draw = 0;

    if (!flag) {
        sf2dConstruct(&pipe, SF_2D_QUAD);
        sf2dSetPrim(&pipe, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetAlpha(&pipe, SF_2D_QUAD, ALPHA_MIX_80);
        sf2dSetPrim(&pipe, SF_2D_QUAD, PRIM_TEXTURE);
        flag++;
    }
    if (GameWaterIsExistPipe(floor, pos_no)) {
        if (GameWaterIsWaterFlow(floor, pos_no)) {
            sf2dQuadSetColor(&pipe, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
            sf2dQuadSetUV(&pipe, 456, 104, 472, 120);
            is_draw = 1;
        } else {
            sf2dQuadSetColor(&pipe, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
            sf2dQuadSetUV(&pipe, 456, 88, 472, 104);
            is_draw = 1;
        }
    } else if (GameWaterIsWaterLeakage(floor, pos_no)) {
        sf2dQuadSetColor(&pipe, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
        sf2dQuadSetUV(&pipe, 456, 120, 472, 136);
        is_draw = 1;
    }
    if (is_draw) {
        sf2dSetTest(&pipe, SF_2D_QUAD, TEST_ALL_ALPHA);
        sf2dSetTexData(&pipe, SF_2D_QUAD, tex, 1, 0);
        sf2dSetClutData(&pipe, SF_2D_QUAD, cbp, 0);
        sf2dQuadSetXYWH(&pipe, (float)xy[pos_no][0], (float)xy[pos_no][1], 16.0f, 16.0f);
        sf2dDraw(&pipe, SF_2D_QUAD);
    }
}

/* The cells Henry has peeped into. Those he has been in are drawn over this by the caller. */
// XBOX 0x0011f3a0 PC 0x0051da50
static void miscMapDrawPartsMzPeep(MapWork *work, sgTexData *tex, unsigned int cbp)
{
    int floor, i;
    const MapParts *parts;
    const unsigned char *prison;
    int virtual_scene, pos_no;

    switch (work->map_id) {
    case MAP_ID_MZ_1F:
        floor = MZ_FLOOR_1F;
        prison = prison_scene_1f;
        break;
    case MAP_ID_MZ_2F:
        floor = MZ_FLOOR_2F;
        prison = prison_scene_2f;
        break;
    case MAP_ID_MZ_3F:
        floor = MZ_FLOOR_3F;
        prison = prison_scene_3f;
        break;
    default:
        return;
    }
    for (i = 0; i < 8; i++) {
        if (miscMapMzPeepGet(*prison)) {
            virtual_scene = get_virtual_mz_rot_scene(*prison);
            parts = get_virtual_mz_parts(work->map_parts->parts, virtual_scene, work->map_parts->num);
            if (parts) {
                draw_one_parts(&work->map_img, parts, tex, cbp, COL_PEEP);
                if (GameWaterIsHole(*prison)) {
                    pos_no = GameWaterSceneToPos(floor, *prison);
                    miscMapDrawMzHole(pos_no, COL_PEEP);
                }
            }
        }
        prison++;
    }
}

/* As miscMapDrawParts, but each cell is drawn where it is now, with its hole; then the pipes. */
// XBOX 0x0011f4e0 PC 0x0051db90
static void miscMapDrawPartsMz(MapWork *work, sgTexData *tex, unsigned int cbp)
{
    int i;
    const MapParts *parts0 = work->map_parts->parts;
    int start, parts_num, stage, check_flag;
    const MapParts *parts;
    int floor, scene;

    if (!parts0) return;
    start = work->map_parts->start_index;
    parts_num = work->map_parts->num;
    stage = gamew.stage;
    check_flag = SEEN_1ST;
    miscMapDrawPartsMzPeep(work, tex, cbp);
    if (StageInfoIsLatterHalf()) {
        for (i = 0; i < parts_num; i++) {
            if (is_pass[stage](work, start + i) == SEEN_1ST) {
                if (is_prison_room(parts0->scene)) {
                    int virtual_scene = get_virtual_mz_rot_scene(parts0->scene);
                    parts = get_virtual_mz_parts(work->map_parts->parts, virtual_scene, parts_num);
                    if (GameWaterIsHole(parts0->scene)) {
                        int floor = GameWaterPrisonSceneToFloor(parts->scene);
                        int pos_no = GameWaterSceneToPos(floor, parts0->scene);
                        miscMapDrawMzHole(pos_no, COL_BEFORE);
                    }
                } else {
                    parts = parts0;
                }
                if (parts) draw_one_parts(&work->map_img, parts, tex, cbp, COL_BEFORE);
                miscMapDrawNameParts(work->map_id, i, tex, cbp, COL_BEFORE);
            }
            parts0++;
        }
        check_flag = SEEN_2ND;
    }
    parts0 = work->map_parts->parts;
    for (i = 0; i < parts_num; i++) {
        if (is_pass[stage](work, start + i) == check_flag) {
            if (is_prison_room(parts0->scene)) {
                int virtual_scene = get_virtual_mz_rot_scene(parts0->scene);
                parts = get_virtual_mz_parts(work->map_parts->parts, virtual_scene, parts_num);
                if (GameWaterIsHole(parts0->scene)) {
                    int floor = GameWaterPrisonSceneToFloor(parts->scene);
                    int pos_no = GameWaterSceneToPos(floor, parts0->scene);
                    miscMapDrawMzHole(pos_no, COL_NOW);
                }
            } else {
                parts = parts0;
            }
            if (parts) draw_one_parts(&work->map_img, parts, tex, cbp, COL_NOW);
            miscMapDrawNameParts(work->map_id, i, tex, cbp, COL_NOW);
        }
        parts0++;
    }
    switch (work->map_id) {
    case MAP_ID_MZ_1F:
        floor = MZ_FLOOR_1F;
        scene = SCENE_MZ01_CORRIDOR_1F;
        break;
    case MAP_ID_MZ_2F:
        floor = MZ_FLOOR_2F;
        scene = SCENE_MZ11_CORRIDOR_2F;
        break;
    case MAP_ID_MZ_3F:
        floor = MZ_FLOOR_3F;
        scene = SCENE_MZ21_CORRIDOR_3F;
        break;
    default:
        return;
    }
    for (i = 0; i < 8; i++) {
        if (miscMapMzMovePipeIsTouch(scene, i)) miscMapDrawMzPipe(floor, i, 0x80808080);
    }
    /* once there is water, also the places where it runs out because no pipe takes it on */
    if (EVENT_FLAG_CHECK(EVENT_MZ_WATER_ON)) {
        for (i = 0; i < 8; i++) {
            if (miscMapMzFixedPipeIsTouch(scene, i) && GameWaterIsWaterLeakage(floor, i)) miscMapDrawMzPipe(floor, i, 0x80808080);
        }
    }
}

/* As miscMapDrawParts, but each of the 22 rooms is drawn where it is in this game. Henry only comes to the hospital in the second half of the game, so
   the first loop never finds a part. */
// XBOX 0x0011e8e0 PC 0x0051d080
static void miscMapDrawPartsHs(MapWork *work, sgTexData *tex, unsigned int cbp)
{
    int i;
    const MapParts *parts0 = work->map_parts->parts;
    int start, parts_num, stage, check_flag;
    const MapParts *parts;

    if (!parts0) return;
    start = work->map_parts->start_index;
    parts_num = work->map_parts->num;
    stage = gamew.stage;
    check_flag = SEEN_1ST;
    if (StageInfoIsLatterHalf()) {
        for (i = 0; i < parts_num; i++) {
            if (is_pass[stage](work, start + i) == SEEN_1ST) {
                int virtual_scene = hs_scene_to_virtualscene(parts0->scene);
                if (virtual_scene) parts = get_virtual_hs_parts(work->map_parts->parts, virtual_scene, parts_num);
                else parts = parts0;
                if (parts) draw_one_parts(&work->map_img, parts, tex, cbp, COL_BEFORE);
                miscMapDrawNameParts(work->map_id, i, tex, cbp, COL_BEFORE);
            }
            parts0++;
        }
        check_flag = SEEN_2ND;
    }
    parts0 = work->map_parts->parts;
    for (i = 0; i < parts_num; i++) {
        if (is_pass[stage](work, start + i) == check_flag) {
            int virtual_scene = hs_scene_to_virtualscene(parts0->scene);
            if (virtual_scene) parts = get_virtual_hs_parts(work->map_parts->parts, virtual_scene, parts_num);
            else parts = parts0;
            if (parts) draw_one_parts(&work->map_img, parts, tex, cbp, COL_NOW);
            miscMapDrawNameParts(work->map_id, i, tex, cbp, COL_NOW);
        }
        parts0++;
    }
}

/* The picture of the action key's button and, 24 pixels to the right of it, the text of MES_ZOOM.
   XBOX: with the button (the PC version puts only the text, 100 pixels to the left of x). */
// XBOX 0x0011eb20 PC 0x0051d2a0
static void disp_mes_zoom(int x, int y, float ratio)
{
    int mes_id = miscOptionGetButtonMesId(GamePadGetWork(KEY_ACTION));

    sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
    sfMessageSetAlpha(ftoi(ratio * 128.0f));
    MessagePut(MES_PACK_COMMON, mes_id, x, y);
    MessagePut(MES_PACK_COMMON, MES_ZOOM, x + 24, y);
    sfMessageSetAlpha(128);
    sfMessageSetFontType(SF_MES_FONT_TYPE_NORMAL);
}

/* The same for the map key, which leads to the memos (MES_GOTO_MEMO).
   XBOX: whole, and a function of its own (the PC function only looks up the button's text and draws nothing). */
// XBOX 0x0011ebb0
static void disp_mes_goto_memo(int x, int y, float ratio)
{
    int mes_id = miscOptionGetButtonMesId(GamePadGetWork(KEY_MAP));

    sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
    sfMessageSetAlpha(ftoi(ratio * 128.0f));
    MessagePut(MES_PACK_COMMON, mes_id, x, y);
    MessagePut(MES_PACK_COMMON, MES_GOTO_MEMO, x + 24, y);
    sfMessageSetAlpha(128);
    sfMessageSetFontType(SF_MES_FONT_TYPE_NORMAL);
}

/* A door's mark. kind: MARK_... The last two pictures, two rings, are not used here; the second is the one of OneHoleDraw. rot in degrees. */
// XBOX 0x0011ec40 PC 0x0051d310
static void OneMarkDraw(float cx, float cy, int kind, int alpha, float rot, float scale, sgTexData *tex, unsigned int cbp)
{
    static sgVec4 tex_uv[10] = {
        { 0.0f, 480.0f, 32.0f, 512.0f }, { 32.0f, 480.0f, 64.0f, 512.0f }, { 64.0f, 480.0f, 96.0f, 512.0f }, { 96.0f, 480.0f, 128.0f, 512.0f },
        { 128.0f, 480.0f, 160.0f, 512.0f }, { 160.0f, 480.0f, 192.0f, 512.0f }, { 224.0f, 480.0f, 256.0f, 512.0f },
        { 192.0f, 480.0f, 224.0f, 512.0f }, { 256.0f, 480.0f, 288.0f, 512.0f }, { 288.0f, 480.0f, 320.0f, 512.0f },
    };
    static sf2dQuad img;
    static unsigned char flag = 0;
    unsigned int col;
    int index;
    sgVec4 uv;

    if (!flag) {
        sf2dConstruct(&img, SF_2D_QUAD);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dSetTest(&img, SF_2D_QUAD, TEST_ALL_ALPHA);
        sf2dQuadSetOffsetXY(&img, 16, 16);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetAlpha(&img, SF_2D_QUAD, ALPHA_MIX_80);
        flag++;
    }
    if (kind) {
        index = kind - 1;
        sf2dQuadSetXYWH(&img, cx, cy, 32.0f, 32.0f);
        if (alpha < 0) alpha = 0;
        else if (alpha > 255) alpha = 255;
        col = alpha << 24 | 0x404040;
        sf2dQuadSetColor(&img, col, col, col, col);
        sgVectorCopy(uv, tex_uv[index]);
        sf2dQuadSetUV(&img, uv[0], uv[1], uv[2], uv[3]);
        sf2dSetTexData(&img, SF_2D_QUAD, tex, 1, 0);
        sf2dSetClutData(&img, SF_2D_QUAD, cbp, 0);
        sf2dQuadSetRot(&img, rot * (PI / 180.0f));
        sf2dQuadSetScaleX(&img, scale);
        sf2dQuadSetScaleY(&img, scale);
        sf2dDraw(&img, SF_2D_QUAD);
    }
}

/* Which mark a door gets. For each there are two pictures, one of them (..._V) for a door in a wall that runs up and down on the map:
     MARK_NONE       Henry has not tried it
     MARK_BAR        a bar: it was locked or blocked, or he has unlocked it, and he has not gone through
     MARK_ARROW      an arrow with two heads: he has gone through
     MARK_BROKEN     a zigzag line: broken; never seen, because nothing sets is_broken
     MARK_BAR_ARROW  an arrow across a bar: he has gone through, and it has also been locked or blocked */
static __inline int GetMarkKind(MapDoorStat *stat, int is_vertical)
{
    int kind = MARK_NONE;

    if (stat->touch_1st || stat->touch_2nd) {
        if (stat->is_broken) kind = is_vertical ? MARK_BROKEN_V : MARK_BROKEN;
        else if (stat->is_key) {
            if (stat->is_through) kind = is_vertical ? MARK_BAR_ARROW_V : MARK_BAR_ARROW;
            else kind = is_vertical ? MARK_BAR_V : MARK_BAR;
        } else if (stat->is_through) kind = is_vertical ? MARK_ARROW_V : MARK_ARROW;
    }
    return kind;
}

// XBOX 0x0011edd0 PC 0x0051d4a0
static void OneHoleDraw(float cx, float cy, float scale, sgTexData *tex, unsigned int cbp)
{
    static sf2dQuad img;
    static unsigned char flag = 0;
    sgVec4 hole_uv = { 288.0f, 480.0f, 320.0f, 512.0f };

    if (!flag) {
        sf2dConstruct(&img, SF_2D_QUAD);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dSetTest(&img, SF_2D_QUAD, TEST_ALL_ALPHA);
        sf2dQuadSetOffsetXY(&img, 16, 16);
        sf2dQuadSetColor(&img, 0x80404040, 0x80404040, 0x80404040, 0x80404040);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetAlpha(&img, SF_2D_QUAD, ALPHA_MIX_80);
        flag++;
    }
    sf2dQuadSetXYWH(&img, cx, cy, 32.0f, 32.0f);
    sf2dQuadSetUV(&img, hole_uv[0], hole_uv[1], hole_uv[2], hole_uv[3]);
    sf2dSetTexData(&img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&img, SF_2D_QUAD, cbp, 0);
    sf2dQuadSetScaleX(&img, scale);
    sf2dQuadSetScaleY(&img, scale);
    sf2dDraw(&img, SF_2D_QUAD);
}

/* the mark of a door; 0 if the floor has none for it */
static __inline const MapMark *get_param(int door_no, const MapMarkSet *set)
{
    int i;
    const MapMark *parts = set->parts;

    for (i = 0; i < set->num; i++) {
        if (door_no == parts->door_no) return parts;
        parts++;
    }
    return 0;
}

/* the doors Henry has tried and the holes he has seen */
// XBOX 0x0011f870 PC 0x0051df10
static void miscMapMarkDraw(MapWork *work)
{
    sgTexData *tex = sf2dGetTex(MAP_MEMO_TEX, PICT_MAP_PAPER);
    unsigned int cbp = sf2dGetCBP(MAP_MEMO_TEX, PICT_MAP_PAPER);
    const MapMarkSet *parts_set = work->mark_parts;
    int stage = gamew.stage;
    int i;
    const MapMark *parts;
    const MapHoleSet *hole;

    if (!parts_set) return;
    parts = parts_set->parts;
    hole = miscMapDataGetHolePartsSet(stage);
    if (parts) {
        for (i = 0; i < parts_set->num; i++) {
            MapDoorStat *stat = miscMapDoorStatusGet(stage, parts->door_no);
            if (stat) {
                int d = parts->rot_n == 4;
                int kind = GetMarkKind(stat, d);
                float rot = 0.0f;
                float scale = 1.0 - parts->scale * 0.25;
                const MapMark *v_parts = 0;
                if (kind && (stage == GAME_STAGE_WATER || stage == GAME_STAGE_HOSPITAL))
                    v_parts = get_param(get_virtual_map_door_no(stage, parts->door_no), parts_set);
                if (v_parts) {
                    if (v_parts->rot_n && !d) rot = v_parts->rot_n * -22.5f;
                    OneMarkDraw((float)v_parts->cx, (float)v_parts->cy, kind, 0x40, rot, scale, tex, cbp);
                } else {
                    if (parts->rot_n && !d) rot = parts->rot_n * -22.5f;
                    OneMarkDraw((float)parts->cx, (float)parts->cy, kind, 0x40, rot, scale, tex, cbp);
                }
            }
            parts++;
        }
    }
    if (hole) {
        const MapHole *mark = hole->mark;
        for (i = 0; i < hole->num; i++) {
            if (mark->map_id == work->map_id && EVENT_FLAG_CHECK(mark->flag))
                OneHoleDraw((float)mark->cx, (float)mark->cy, 1.0f - mark->scale * 0.25f, tex, cbp);
            mark++;
        }
    }
}

/* The whole screen: the paper, the parts, the marks, the arrows, the floor's name and the text. */
// XBOX 0x0011fb70 PC 0x0051e1d0
static void miscMapDraw(MapWork *work)
{
    static void (*draw_parts[13])(MapWork *, sgTexData *, unsigned int) = {
        miscMapDrawParts, miscMapDrawParts, miscMapDrawPartsSb, miscMapDrawParts, miscMapDrawPartsMz, miscMapDrawParts, miscMapDrawParts,
        miscMapDrawPartsHs, miscMapDrawParts, miscMapDrawParts, miscMapDrawParts, miscMapDrawParts, miscMapDrawParts,
    };
    sgTexData *tex;
    unsigned int cbp;
    int stage = gamew.stage;
    int floor = miscMapDataMapIDToFloor(work->map_id);
    int zoom_ofs, memo_ofs;

    if (work->map_tex.arc_id) {
        tex = sf2dGetTex(MAP_MEMO_TEX, PICT_MAP_PAPER);
        cbp = sf2dGetCBP(MAP_MEMO_TEX, PICT_MAP_PAPER);
        sf2dSetTexData(&work->map_bg, SF_2D_QUAD, tex, 1, 0);
        sf2dSetClutData(&work->map_bg, SF_2D_QUAD, cbp, 0);
        sf2dDraw(&work->map_bg, SF_2D_QUAD);
        tex = sf2dGetTex(work->map_tex.arc_id, work->map_tex.image_no);
        cbp = sf2dGetCBP(work->map_tex.arc_id, work->map_tex.clut_no);
        sf2dSetTexData(&work->map_img, SF_2D_QUAD, tex, 1, 0);
        sf2dSetClutData(&work->map_img, SF_2D_QUAD, cbp, 0);
        draw_parts[stage](work, tex, cbp);
        miscMapMarkDraw(work);
        if (work->eileen.disp_flag) miscMapEileenTriDraw(work);
        if (work->player.disp_flag) miscMapPlayerTriDraw(work);
        miscMapDataDrawFloorNo(stage, floor);
        if (work->arw_up.flag) sf2dDraw(&work->arw_up.img, SF_2D_TRI);
        if (work->arw_down.flag) sf2dDraw(&work->arw_down.img, SF_2D_TRI);
        /* XBOX: the two lines stand elsewhere in Korean and in Japanese */
        if (miscOptionGetPtr()->language == LANGUAGE_KOREAN || miscOptionGetPtr()->language == LANGUAGE_JAPANESE) {
            zoom_ofs = 23;
            memo_ofs = -50;
        } else {
            zoom_ofs = 0;
            memo_ofs = 0;
        }
        disp_mes_zoom(zoom_ofs + 354, sfSysEnvDrawBufferHeight() - 84, miscMMFadeStrAlphaRatioGet());
        disp_mes_goto_memo(memo_ofs + 354, sfSysEnvDrawBufferHeight() - 60, work->mes_alpha_ratio);
        if (mes_draw_flag) {                    /* the map closes: the text now, so that the morph below has it too */
            sgDmaWait(SG_DMA_VIF1);
            sfMessageSetFontTexture();
            sfMessageDraw();
            sfMessageBufferClear();
            sgDmaWait(SG_DMA_VIF1);
        }
        if (StageInfoIsLatterHalf() && work->morph_flag) miscMapMemoMorphDraw();
    }
}

/* The zoom: takes the picture that has just been drawn and lays it larger over the screen. cx, cy: its middle, in the PS2's 512 x 448. */
// XBOX 0x0011ef00 PC 0x0051d5e0
static void miscMapCaptureDraw(float cx, float cy, float scale)
{
    float w = scale * 640.0f;
    float h = scale * 480.0f;
    float tex_h, tex_w;
    struct IDirect3DTexture8 *tex = sfMorphCapture(&tex_w, &tex_h);

    if (tex) {
        float u1 = tex_w;
        float v1 = tex_h;
        pcPrimClear();
        pcPrimRect(cx * 1.25f - w * 0.5f, cy * (480.0f / 448.0f) - h * 0.5f, cx * 1.25f + w * 0.5f, cy * (480.0f / 448.0f) + h * 0.5f,
                   0.0f, 0.0f, u1, v1, 0x80808080, 0x80808080);
        pcPrimDraw(SCE_GS_SET_ALPHA(0, 2, 2, 2, 0x80), PRIM_RECT_TEX, TEST_ALL, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 1, PC_SPACE_640);
    }
}

/* Which arrows are shown. miscMapStepInit has chosen the floor Henry is on, so the first question is always answered with yes. */
// XBOX 0x0011f020 PC 0x0051d6e0
static void miscMapDispInit(MapWork *work)
{
    int stage = gamew.stage;
    int scene = get_virtual_scene();
    sgVec4 pos;
    MapId next_m_id, prev_m_id;

    PlayerGetPos(pos, PLAYER_HENRY);
    if (IsSameFloor(work, stage, scene, pos)) {
        mes_draw_flag = 0;
        work->player.disp_flag = 1;
        next_m_id = miscMapDataGetNextMapID(stage, work->map_id);
        prev_m_id = miscMapDataGetPrevMapID(stage, work->map_id);
        if (work->flag.have_map[next_m_id] && work->map_id != next_m_id) work->arw_up.flag = 1;
        else work->arw_up.flag = 0;
        if (work->flag.have_map[prev_m_id] && work->map_id != prev_m_id) work->arw_down.flag = 1;
        else work->arw_down.flag = 0;
    } else {
        work->player.disp_flag = 0;
    }
    EileenGetPos(pos);
    if (EileenExistence() && IsSameFloor(work, EileenStayStage(), EileenStayScene(), pos)) work->eileen.disp_flag = 1;
    else work->eileen.disp_flag = 0;
}

// XBOX 0x0011a890
static void stepSet(int step)
{
    int i;
    map_step_work.step[map_step_work.level] = step;
    for (i = map_step_work.level + 1; i < STEP_DEPTH; i++) map_step_work.step[i] = 0;
}

/* ---------------------------------------------------------------- the screen, step by step */

/* One frame of the screen. Returns MAP_MEMO_OPEN, then MAP_MEMO_TO_MEMO when it is closed for the memos (the map key: MAP_MEMO), or MAP_MEMO_CLOSED. */
// XBOX 0x0011fd60 PC 0x0051e390
static int miscMapExec(MapWork *work)
{
    static int goto_memo_flag = 0;
    int rtv = MAP_MEMO_OPEN;
    int fade_speed;
    int capture = 0;

    work->is_zoom_in = 0;
    work->mes_alpha_ratio = miscMMFadeStrAlphaRatioGet();
    stepPush();
    switch (stepGet()) {
    case EXEC_OPEN:
        miscMapDispInit(work);
        stepSet(EXEC_FADE_IN);
    /* fall through */
    case EXEC_FADE_IN:
        if (miscMMFade(-FADE_SPEED) == 0) stepSet(EXEC_SHOW);
        break;
    case EXEC_SHOW:
        goto_memo_flag = 0;
        switch (miscMapHandle(work)) {
        case MAP_CLOSE:
            sfSeSysCallEx(SE_CLOSE);
            stepSet(EXEC_LEAVE);
            break;
        case MAP_CHANGE:
            stepSet(EXEC_CHANGE);
            break;
        case MAP_MEMO:
            sfSeSysCallEx(SE_TO_MAP_OR_MEMO);
            goto_memo_flag = 1;
            stepSet(EXEC_LEAVE);
            break;
        case MAP_ZOOM:
            stepSet(EXEC_ZOOM);
            break;
        }
        break;
    case EXEC_CHANGE:
        if (miscMapChange(work)) stepSet(EXEC_SHOW);
        break;
    case EXEC_ZOOM:
        work->is_zoom_in = 1;
        capture = 1;
        if (miscMapZoomHandle(work)) {
            work->is_zoom_in = 0;
            stepSet(EXEC_SHOW);
        }
        break;
    case EXEC_LEAVE:
        if (!goto_memo_flag) {                  /* back to the game: 16 frames, as long as the morph of misc_map_memo.c */
            fade_speed = 8;
            work->morph_flag = 1;
            mes_draw_flag = 1;
        } else {
            fade_speed = FADE_SPEED;
            work->morph_flag = 0;
        }
        if (miscMMFade(fade_speed) == FADE_MAX) {
            if (goto_memo_flag) rtv = MAP_MEMO_TO_MEMO;
            else rtv = MAP_MEMO_CLOSED;
        }
        break;
    }
    if (stepGet() >= EXEC_OPEN && stepGet() <= EXEC_LEAVE) {    /* always */
        miscMapDraw(work);
        if (capture) miscMapCaptureDraw(work->mx, work->my, work->scale);
    }
    stepPop();
    return rtv;
}

/* When a game begins: Henry knows nothing of any map. */
// XBOX 0x0011f120 PC 0x0051d800
void miscMapWarmInit(void)
{
    memset(&map_step_work, 0, sizeof(map_step_work));
    miscMapInit0(&map_work);
}

/* Before the screen opens, and when a scene begins: chooses the map of the floor Henry is on. */
// XBOX 0x0011f160 PC 0x0051d820
void miscMapStepInit(void)
{
    int stage = gamew.stage;
    int scene = get_virtual_scene();
    sgVec4 pos;

    PlayerGetPos(pos, PLAYER_HENRY);
    memset(&map_step_work, 0, sizeof(map_step_work));
    map_work.map_id = miscMapDataGetMapIDStageScene(stage, scene, pos);
    map_work.map_tex = miscMapDataGetTextureData(map_work.map_id);
    map_work.map_parts = miscMapDataGetPartsSet(map_work.map_id);
    map_work.mark_parts = miscMapDataGetMarkPartsSet(map_work.map_id);
    map_work.player.draw_step = ARROW_STEP_INIT;
    map_work.eileen.draw_step = ARROW_STEP_INIT;
}

/* One frame of the map. Returns MAP_MEMO_OPEN while it is open, then what miscMapExec returned. */
// XBOX 0x0011ff50 PC 0x0051e5e0
int miscMapMain(void)
{
    static int f_rtv;
    int rtv = MAP_MEMO_OPEN;

    stepPush();
    switch (stepGet()) {
    case MAIN_STEP_INIT:
        map_work.morph_flag = 0;
        stepUp();
    /* fall through */
    case MAIN_STEP_RUN:
        f_rtv = miscMapExec(&map_work);
        if (f_rtv) stepUp();
        break;
    case MAIN_STEP_END:
        rtv = f_rtv;
        break;
    }
    stepPop();
    return rtv;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
