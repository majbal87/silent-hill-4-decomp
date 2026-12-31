/* sh4/game/gamemain/game_scenelink.c: the doors of the scenes: where they stand, where they lead, and whether the player is at one.

   Each stage has a table of doors (StageDoors, scene_doors.h). A door has a number, the same on both of its sides, and one SceneDoor in each of the two
   scenes that it joins. The other files get a door as an int *, which stands for a SceneDoor, and know nothing of the tables. GameAccessCheck
   (game_common.c) asks in every frame whether the player is at one; if he may go through, GameSceneLinkMoveExecute gives the next scene. */
#include "gamemain.h"
#include "scene_doors.h"
#include "player.h"

/* access_data/scene_door/scene_door_...c, one for each stage. Not in a header, because there each has a type of its own: a structure with all of its
   stage's doors, of which StageDoors is only the beginning. */
extern StageDoors rl_doors, sb_doors, fr_doors, mz_doors, bd_doors, ie_doors, hs_doors, cm_doors;

/* by GAME_STAGE_...; the last fight, the tunnel and the spiral stairs have no doors */
static StageDoors *data_tops[14] = {
    0, &rl_doors, &sb_doors, &fr_doors, &mz_doors, &bd_doors, &ie_doors, &hs_doors, &cm_doors
};
struct { int next_door; } link_work = { 0 };       /* the door he went through last; nothing reads it. MATCH: not static on the Xbox:
                                                   GameSceneLinkMoveExecute keeps both of its stores */
Hs32RoomData hs32_roomdata;

static __inline char (*GetDoorLinks(StageDoors *data_top))[2]
{
    if (!data_top) return 0;
    return data_top->doorlinks;
}

/* the function that is asked before the player goes through this door; 0: none */
static __inline DoorFunc DoorFunction(StageDoors *data_top, int door_no)
{
    DoorFunc *functions;
    if (!data_top) functions = 0;
    else functions = data_top->call_functions;
    return functions[door_no - 1];
}

static __inline SceneDoors *GetScene(StageDoors *data_top, unsigned int scene_no)
{
    if (!data_top) return 0;
    if (scene_no > data_top->n_scenes) return 0;
    return data_top->scenes[scene_no - 1];
}

static __inline SceneDoor *GetDoor(SceneDoors *scene, unsigned int door_idx)
{
    if (door_idx >= scene->n_doors) return 0;
    return &scene->doors[door_idx];
}

/* This and the next leave the fourth number alone on the Xbox (the PC sets it to 1): DoorUnderLine sets it in what it gives back. */
static __inline void DoorGetMin(SceneDoor *door, float *bmin)
{
    bmin[0] = door->bmin[0];
    bmin[1] = door->bmin[1];
    bmin[2] = door->bmin[2];
}

static __inline void DoorGetMax(SceneDoor *door, float *bmax)
{
    bmax[0] = door->bmax[0];
    bmax[1] = door->bmax[1];
    bmax[2] = door->bmax[2];
}

static __inline void DoorGetStartPosition(SceneDoor *door, float *pos)
{
    pos[0] = door->start_position[0];
    pos[1] = door->start_position[1];
    pos[2] = door->start_position[2];
    pos[3] = 1.0f;
}

static __inline void DoorGetStartDirection(SceneDoor *door, float *dir)
{
    dir[0] = door->start_direction[0];
    dir[1] = door->start_direction[1];
    dir[2] = door->start_direction[2];
    dir[3] = 1.0f;
}

/* the line on the floor under the door, from p0 to p1 */
static __inline void DoorUnderLine(SceneDoor *door, float *p0, float *p1)
{
    sgVec4 v;
    sgVec4 bmin;
    sgVec4 bmax;

    DoorGetMin(door, bmin);
    DoorGetMax(door, bmax);
    sgVectorCopy(p0, bmin);
    p0[1] = bmax[1];
    sgVector3Sub(v, bmax, bmin);
    v[1] = 1.0f;
    sgVector3Add(p1, p0, v);
    p0[3] = 1.0f;
    p1[3] = 1.0f;
}

/* Returns 1 if a line from the player's feet straight ahead, 1.5 m long in the flat and 1 m elsewhere, meets the wall that stands on the line from p0 to
   p1. It reaches 1 m above and below that line. */
// XBOX 0x000fc400 PC 0x004f9c10
static int PlayerDoorAccessCheck_Line(float *p0, float *p1)
{
    sgVec4 pl_pos;
    sgVec4 pl_rot;
    sgVec4 v;
    sgVec4 door[4];
    sgPolygon *poly;
    sgLine line;
    float r;

    sgVectorCopy(pl_pos, player_ext_info[0].pos);
    sgVectorCopy(pl_rot, player_ext_info[0].rot);
    if (gamew.stage == GAME_STAGE_3LDK) r = METER(1.5f);
    else r = METER(1.0f);
    sgQuatMulVector(v, pl_rot, sg_vector_unit_z);
    sgVector3Scale(v, v, r);
    sgVectorCopy(line.start, pl_pos);
    sgVectorAdd(line.end, pl_pos, v);

    /* the wall as a polygon with four corners */
    sgVector3Scale(v, sg_vector_unit_y, METER(1.0f));
    sgVector3Add(door[0], p0, v);
    sgVector3Add(door[1], p1, v);
    sgVector3Sub(door[2], p1, v);
    sgVector3Sub(door[3], p0, v);
    poly = (sgPolygon *)door;
    poly->vertex[0].data[3].next_offset = 4;
    poly->vertex[3].data[3].flags = 0;
    if (sgPolygonIntersectLine(poly, &line, 0)) return 1;
    return 0;
}

/* Returns 1 if the player stands in front of the door and looks at it. */
// XBOX 0x000fc520 PC 0x004f9e10
static int DoorPlayerCheck(SceneDoor *door)
{
    sgVec4 p0;
    sgVec4 p1;

    DoorUnderLine(door, p0, p1);
    return PlayerDoorAccessCheck_Line(p0, p1);
}

/* For a way on without a door. Returns 1 if the player is within 50 cm of its line and has crossed it: he is not on the side on which he would
   stand after coming in here. */
// XBOX 0x000fc5e0 PC 0x004f9e90
static int DoorNextPlayerCheck(SceneDoor *door)
{
    sgLine line;
    sgVec4 pl_pos;
    sgVec4 v0;
    sgVec4 v1;
    sgVec4 v2;
    sgVec4 v_start;
    float r;

    DoorUnderLine(door, line.start, line.end);
    PlayerGetPos(pl_pos, 0);
    r = sgPointToLineDistance(pl_pos, &line);
    if (r < METER(0.5f)) {
        pl_pos[1] = 0.0f;
        line.end[1] = 0.0f;
        line.start[1] = 0.0f;
        sgVector3Sub(v0, line.end, line.start);
        sgVector3Sub(v1, pl_pos, line.start);
        sgVector3Cross(v2, v0, v1);             /* its y says on which side of the line he is ... */
        DoorGetStartPosition(door, v1);
        sgVector3Sub(v1, v1, line.start);
        sgVector3Cross(v_start, v0, v1);        /* ... and here, on which side that place is */
        if (v_start[1] * v2[1] < 0.0f) return 1;
    }
    return 0;
}

static __inline void LinkWork_Clear(void) { link_work.next_door = 0; }
static __inline StageDoors *CurrentLinkData(void) { return data_tops[gamew.stage]; }

/* ---------------------------------------------------------------- scene 32 of the hospital: 22 doors to 22 rooms, mixed once in each game

   The rooms are scenes 10 to 31, and the door to a room has the room's number. So a door gets another room by getting another number. */

#define HS32_DOORS 22                           /* the first 22 of the scene; it has two more, which stay as they are */
#define HS32_ROOM_FIRST 10

/* Deals the rooms out to the doors at random. */
// XBOX 0x000fc7b0 PC 0x004f9fa0
int GameSceneLinkhs32DoorAssignedScene(void)
{
    int i;
    int num;

    memset(&hs32_roomdata, -1, sizeof(hs32_roomdata));
    for (i = 0; i < HS32_DOORS; i++) {
        do num = sgMathRandI() % HS32_DOORS; while (hs32_roomdata.door_num[num] != -1);
        hs32_roomdata.door_num[num] = i + HS32_ROOM_FIRST;
    }
    return 1;
}

/* Writes them into the stage's table of doors. */
// XBOX 0x000fcad0 PC 0x004fa270
int GameSceneLinkhs32DoorReplaceScene(void)
{
    SceneDoor *linkdoor;
    int i;

    linkdoor = (SceneDoor *)GameSceneLinkGetDoorByIndex(SCENE_HS32_CORRIDOR, 0);
    for (i = 0; i < HS32_DOORS; i++) linkdoor[i].door_no = hs32_roomdata.door_num[i];
    return 1;
}

/* for the saved game */
// XBOX 0x000fc810 PC 0x004fa000
void GameSceneLinkhs32DoorCopySaveArea(void *pDst) { memcpy(pDst, &hs32_roomdata, sizeof(hs32_roomdata)); }
// XBOX 0x000fc850 PC 0x004fa020
void GameSceneLinkhs32DoorCopyLoadArea(void *pSrc) { memcpy(&hs32_roomdata, pSrc, sizeof(hs32_roomdata)); }

/* ---------------------------------------------------------------- the doors of a scene of the present stage

   scene_no is a scene from 1; door_no is a door's number, door_idx its place in the scene's list from 0. A door that does not exist is 0. */

// XBOX 0x000fcb30 PC 0x004fa2d0
int *GameSceneLinkGetDoor(int scene_no, int door_no)
{
    int n_doors;
    int i;
    int *door_;

    n_doors = GameSceneLinkNDoors(scene_no);
    for (i = 0; i < n_doors; i++) {
        door_ = GameSceneLinkGetDoorByIndex(scene_no, i);
        if (GameSceneLinkDoorNo(door_) == door_no) return door_;
    }
    return 0;
}

// XBOX 0x000fc890 PC 0x004fa040
int GameSceneLinkNDoors(int scene_no)
{
    StageDoors *link_data = CurrentLinkData();
    SceneDoors *scene = GetScene(link_data, scene_no);
    if (!scene) return 0;
    return scene->n_doors;
}

// XBOX 0x000fc8c0 PC 0x004fa070
int *GameSceneLinkGetDoorByIndex(int scene_no, int door_idx)
{
    StageDoors *link_data = CurrentLinkData();
    SceneDoors *scene;
    SceneDoor *door;

    if (!link_data) return 0;
    scene = GetScene(link_data, scene_no);
    if (!scene) return 0;
    door = GetDoor(scene, door_idx);
    return (int *)door;
}

// XBOX 0x000fc900 PC 0x004fa0b0
int GameSceneLinkDoorNo(int *door_)
{
    SceneDoor *door = (SceneDoor *)door_;
    if (!door) return 0;
    return door->door_no;
}

// XBOX 0x000fc910 PC 0x004fa0c0
int GameSceneLinkDoorType(int *door_)
{
    SceneDoor *door = (SceneDoor *)door_;
    if (!door) return 0;
    return door->door_type;
}

// XBOX 0x000fc920 PC 0x004fa0d0
int GameSceneLinkDoorMaterial(int *door_)
{
    SceneDoor *door = (SceneDoor *)door_;
    if (!door) return 0;
    return door->door_material;
}

/* Returns the scene on the other side of the door; 0: none. */
// XBOX 0x000fc930 PC 0x004fa0e0
int GameSceneLinkDoorNextSceneNo(int *door_)
{
    SceneDoor *door = (SceneDoor *)door_;
    StageDoors *link_data = CurrentLinkData();
    char (*door_links)[2];
    int next_scene_no;
    int scene_no;
    int door_no;

    door_links = GetDoorLinks(link_data);
    scene_no = door->scene_no;
    door_no = door->door_no;
    if (door_links[door_no - 1][0] == scene_no) next_scene_no = door_links[door_no - 1][1];
    else if (door_links[door_no - 1][1] == scene_no) next_scene_no = door_links[door_no - 1][0];
    else return 0;
    return next_scene_no;
}

// XBOX 0x000fc980 PC 0x004fa130
void GameSceneLinkDoorStartPosition(int *door_, float *pos)
{
    SceneDoor *door = (SceneDoor *)door_;
    if (door) DoorGetStartPosition(door, pos);
}

/* Returns the direction in which the player looks after coming in, as an angle around the y axis. */
// XBOX 0x000fc9b0 PC 0x004fa160
float GameSceneLinkDoorStartRotationAngleY(int *door_)
{
    SceneDoor *door = (SceneDoor *)door_;
    sgVec4 v;
    if (!door) return 0.0f;
    DoorGetStartDirection(door, v);
    return sgMathAtan2F(v[0], v[2]);
}

/* Returns 1 if the player is at the door. Whether he may go through is asked elsewhere. */
// XBOX 0x000fca10 PC 0x004fa1b0
int GameSceneLinkDoorPlayerCheck(int *door_)
{
    SceneDoor *door = (SceneDoor *)door_;
    if (door->door_type == DOOR_TYPE_NEXT) return DoorNextPlayerCheck(door);
    return DoorPlayerCheck(door);
}

/* Asks the door's own function. Returns 0 if it says no, or does the rest itself (-1). */
// XBOX 0x000fca30 PC 0x004fa1d0
static int GameSceneLinkCallbackExec(int *door_, int scene_no, int next_scene_no)
{
    StageDoors *link_data = CurrentLinkData();
    DoorFunc door_func;
    int ret = 0;

    door_func = DoorFunction(link_data, ((SceneDoor *)door_)->door_no);
    if (door_func) ret = door_func(scene_no, next_scene_no);
    if (ret == -1) return 0;
    return 1;
}

/* The player goes through the door. Returns the next scene; 0: he cannot, or the door's own function has done the rest. The scene is changed by
   GamePlayDoorMoveExecute (game_misc.c), not here. */
// XBOX 0x000fca70 PC 0x004fa210
int GameSceneLinkMoveExecute(int *door_)
{
    SceneDoor *door = (SceneDoor *)door_;
    int scene;
    int next_scene;

    if (!door) return 0;
    scene = door->scene_no;
    next_scene = GameSceneLinkDoorNextSceneNo(door_);
    if (!next_scene) return 0;
    if (!GameSceneLinkCallbackExec(door_, scene, next_scene)) return 0;
    LinkWork_Clear();
    link_work.next_door = door->door_no;
    return next_scene;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
