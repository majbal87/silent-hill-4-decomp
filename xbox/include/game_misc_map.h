/* sh4/game/misc: the map of each stage: which floors it has, which parts of the picture show which rooms, the marks for doors and holes. The tables
   are in misc_mapdata.c; misc_map.c shows the map and remembers where Henry has been. The rest of the menus: game_misc.h.
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the Xbox's
   (tools/xbox/offsets.py checks them). */
#ifndef GAME_MISC_MAP_H
#define GAME_MISC_MAP_H
#include "game_misc.h"

/* ---------------------------------------------------------------- misc_mapdata.c */

/* FILE_x: sys_storage_files.h. A source that uses these names includes it itself; why: docs/xbox/open-functions.md, "Ties" */
#define SB_MAP_ARC FILE_MAP_SB                  /* files with pictures of maps */
#define MZ_MAP_ARC FILE_MAP_MZ

/* one map for each floor. SB: subway, FR: forest, MZ: water prison, BD: building world, IE: apartments, HS: hospital, CM: the apartments of
   the past. The names are not always those on the map itself: it calls the subway's floors B4 (SB_B3) to B1 (SB_B0), and those of the building
   world B23 (BD_B8) to B1 (BD_15F) */
typedef enum {
    MAP_ID_DUMMY, MAP_ID_3LDK, MAP_ID_SB_B3, MAP_ID_SB_B2, MAP_ID_SB_B1, MAP_ID_SB_B0, MAP_ID_FR_FIELD, MAP_ID_MZ_B2, MAP_ID_MZ_B1,
    MAP_ID_MZ_1F, MAP_ID_MZ_2F, MAP_ID_MZ_3F, MAP_ID_MZ_RF, MAP_ID_BD_B8, MAP_ID_BD_B7, MAP_ID_BD_B6, MAP_ID_BD_B5, MAP_ID_BD_B4,
    MAP_ID_BD_B3, MAP_ID_BD_B2, MAP_ID_BD_B1, MAP_ID_BD_1F, MAP_ID_BD_2F, MAP_ID_BD_3F, MAP_ID_BD_4F, MAP_ID_BD_5F, MAP_ID_BD_6F,
    MAP_ID_BD_7F, MAP_ID_BD_8F, MAP_ID_BD_9F, MAP_ID_BD_10F, MAP_ID_BD_11F, MAP_ID_BD_12F, MAP_ID_BD_13F, MAP_ID_BD_14F, MAP_ID_BD_15F,
    MAP_ID_IE_1F, MAP_ID_IE_2F, MAP_ID_IE_3F, MAP_ID_HS_B1, MAP_ID_HS_1F, MAP_ID_HS_2F, MAP_ID_CM_1F, MAP_ID_CM_2F, MAP_ID_CM_3F,
    MAX_MAP_ID_NUM
} MapId;
/* the same floors as numbers inside their stage, from the lowest: the stage's first MapId plus this gives the map. The other four of the water
   prison are MZ_FLOOR_B1 to MZ_FLOOR_3F in gamemain.h */
#define MAP_FLOOR_NONE (-1)
#define SB_FLOOR_B3 0
#define SB_FLOOR_B2 1
#define SB_FLOOR_B1 2
#define SB_FLOOR_B0 3
#define MZ_FLOOR_B2 0
#define MZ_FLOOR_RF 5                           /* the roof */
#define BD_FLOOR_B8  0
#define BD_FLOOR_B7  1
#define BD_FLOOR_B6  2
#define BD_FLOOR_B5  3
#define BD_FLOOR_B4  4
#define BD_FLOOR_B3  5
#define BD_FLOOR_B2  6
#define BD_FLOOR_B1  7
#define BD_FLOOR_1F  8
#define BD_FLOOR_2F  9
#define BD_FLOOR_3F  10
#define BD_FLOOR_4F  11
#define BD_FLOOR_5F  12
#define BD_FLOOR_6F  13
#define BD_FLOOR_7F  14
#define BD_FLOOR_8F  15
#define BD_FLOOR_9F  16
#define BD_FLOOR_10F 17
#define BD_FLOOR_11F 18
#define BD_FLOOR_12F 19
#define BD_FLOOR_13F 20
#define BD_FLOOR_14F 21
#define BD_FLOOR_15F 22
#define IE_FLOOR_1F 0
#define IE_FLOOR_2F 1
#define IE_FLOOR_3F 2
#define HS_FLOOR_B1 0
#define HS_FLOOR_1F 1
#define HS_FLOOR_2F 2
#define CM_FLOOR_1F 0
#define CM_FLOOR_2F 1
#define CM_FLOOR_3F 2

typedef struct { int file_id, arc_id, image_no, clut_no; } MapTexture;
typedef struct { MapTexture arc; } MapData;
typedef struct { const MapData *table; MapId start_id; int map_num; } MapInfo;
typedef struct { short x0, y0, x1, y1; } MapRect;
typedef struct {
    short u0, v0, u1, v1;                       /* 00 where the room is in the picture */
    float x, y, w, h;                           /* 08 where it is on the map */
    MapRect rect3d;                             /* 18 the room's place in its scene, */
    MapRect offset;                             /* 20 and the same corners inside the picture */
    int scene;                                  /* 28 */
} MapParts;                                     /* 0x2c bytes */
typedef struct { const MapParts *parts; int start_index, num; } MapPartsSet;             /* start_index: how many the floors before it have */
/* a door. rot_n: turned by so many times 22.5 degrees, 4 is upright. The mark is drawn at 1 - scale / 4 of its size */
typedef struct { short cx, cy; unsigned char rot_n, scale, door_no; } MapMark;
#define MAP_MARK_NO_DOOR 0x80                   /* door_no of a way that the stage's table of doors does not have */
typedef struct { const MapMark *parts; int start_index, num; } MapMarkSet;
typedef struct { int flag; short cx, cy, map_id; unsigned char scale; } MapHole;         /* a hole. Its mark is seen when event flag `flag` is set */
typedef struct { const MapHole *mark; int num; } MapHoleSet;
/* a handwritten label, and the part it belongs to (index in the floor's MapParts) */
typedef struct { short x, y, w, h, u, v, parent_index; } MapName;
typedef struct { int map_id; const MapName *mark; int num; } MapNameSet;

int miscMapDataGetFloorNo_sb(int scene, float *pos);            /* the floors count from the lowest, 0 */
int miscMapDataGetFloorNo_mz(int scene, float *pos);
int miscMapDataGetFloorNo_bd(int scene, float *local_pos);
int miscMapDataGetFloorNo_ie(int scene, float *pos);
int miscMapDataGetFloorNo_hs(int scene, float *pos);
int miscMapDataGetFloorNo_cm(int scene, float *pos);
int miscMapDataSceneToFloor(int stage, int scene, float *pos);                  /* MAP_FLOOR_NONE: none */
MapId miscMapDataGetMapIDStageFloor(int stage, int floor);
MapId miscMapDataGetMapIDStageScene(int stage, int scene, float *pos);
MapId miscMapDataGetNextMapID(int stage, MapId cur_map);
MapId miscMapDataGetPrevMapID(int stage, MapId cur_map);
MapTexture miscMapDataGetTextureData(MapId m_id);
const MapPartsSet *miscMapDataGetPartsSet(MapId m_id);          /* 0: none; the next three too */
const MapMarkSet *miscMapDataGetMarkPartsSet(MapId m_id);
const MapHoleSet *miscMapDataGetHolePartsSet(int stage);
const MapNameSet *miscMapDataGetNameMarkInfo(MapId m_id);
int miscMapDataMapIDToFloor(MapId m_id);
void miscMapDataDrawFloorNo(int stage, int floor);

/* ---------------------------------------------------------------- misc_map.c */

/* `kind` of miscMapDoorSetHistory */
#define DOOR_HISTORY_TOUCHED 0                  /* he has only tried it; nobody passes this */
enum { DOOR_HISTORY_PASSED = 1, DOOR_HISTORY_LOCKED, DOOR_HISTORY_UNLOCKED, DOOR_HISTORY_BLOCKED };
void miscMapRecordBdElevator(void);             /* after the first ride of the elevator in the building world */
void miscMapDoorSetHistory(int stage, int door_no, int kind);   /* what happened to a door; from this follows its mark */
void miscMapFlagDataCopyToSave(void *adr);
void miscMapFlagDataCopyFromLoad(void *adr);
void miscMapWarmInit(void);
void miscMapStepInit(void);
int miscMapMain(void);                          /* one frame of the screen. MAP_MEMO_... in game_misc.h */
void miscMapMzPeepRec(int scene);               /* Henry peeps into this cell from the middle room */
void miscMapRecordPlayerPosForceInit(void);
void miscMapForceRecordPlayerPos(void);
void miscMapRecord(void);                       /* every frame of the play: marks the part of the map where Henry is */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
