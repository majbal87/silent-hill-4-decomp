/* sh4/game/eileen/eil_path.c: finds Eileen's way along the points of the maps: inside a scene (the "detail" path), and from scene to scene
   through a stage (the "global" path) when Henry has left her behind */
#define NO_PC_FLOATS            /* see sh4.h. The Xbox program has no copy of the three numbers in front of this file's variables */
#include "eileen.h"

typedef struct {
    sfPath eil_path;      /* 000 */
    sfPath *cur_path;     /* 208 = &eil_path */
    sgVec4 path_start;                          /* 20c */
    sgVec4 path_target;                         /* 21c */
    int n_path_point;                           /* 22c */
    int path_point_index;                       /* 230 the point she goes to now */
    int global_searching;                       /* 234 1: a path through the stage */
    int current_target_is_valid;                /* 238 1: current_target is worked out */
    sgVec4 current_target;                      /* 23c where that point is, corrected so that she can stand there */
} EilPathWork;                                  /* 0x24c bytes */

static sgVec4 error_target = { 2000000.0f, 2000000.0f, 2000000.0f, 0.0f };
static EilPathWork path_work;                   /* 0xbe4a50 */

static sfPath *PathWorkPath(EilPathWork *w)
{
    return w->cur_path;
}

static int PathWorkCurrentPointIndex(EilPathWork *w)
{
    return w->path_point_index;
}

/* Lets EilPathSearch look for a new way, if she is not on one already. The name is ours: the PC version has this line in EileenSceneEnd, its
   only caller. */
// XBOX 0x00048cf0
void EilPathSearchRequest(EileenWork *eil)
{
    if (!eil->path_search_status) eil->path_search_status = EIL_PATH_SEARCH;
}

/* Goes on to the next point, even past the last one. 0: she was past it already */
// XBOX 0x00048d10 PC 0x00441fa0
static int PathWorkPointIncrement(EilPathWork *w)
{
    if (w->path_point_index < w->n_path_point) {
        w->path_point_index++;
        w->current_target_is_valid = 0;
        return 1;
    }
    return 0;
}

/* corrects a point: she must be able to stand there. The points of a global path are in the stage's coordinates */
// XBOX 0x00048d40 PC 0x00441fd0
static void PathWorkPointHosei(EilPathWork *w, float *v)
{
    sgVec4 offset;

    if (!sfMaphitHaveBSPTree()) return;
    if (w->global_searching) {
        GameGetSceneOffset(offset, gamew.stage, gamew.scene);
        sgVector3Sub(v, v, offset);
    }
    if (!sfMaphitBSPTestPoint(v)) GetStandPosition(v, v);
    if (w->global_searching) sgVector3Add(v, v, offset);
}

// XBOX 0x00048db0 PC 0x00442070
static void PathWorkCurrentPoint(EilPathWork *w, float *pos)
{
    sfPathPoint path_point;
    sgVec4 v;

    if (!w->current_target_is_valid) {
        sfPathGetNthPoint(&path_point, PathWorkPath(w), PathWorkCurrentPointIndex(w));
        sfPathCopyVec(v, &path_point);
        PathWorkPointHosei(w, v);
        sgVectorCopy(w->current_target, v);
        w->current_target_is_valid = 1;
    }
    sgVectorCopy(pos, w->current_target);
}

/* the scenes that the point belongs to: a door belongs to two */
// XBOX 0x00048e30 PC 0x00442140
static void PathWorkTargetPointScene(EilPathWork *w, int *scene)
{
    sfPathPoint path_point;
    int scene0, scene1, idx;

    idx = PathWorkCurrentPointIndex(w);
    sfPathGetNthPoint(&path_point, PathWorkPath(w), idx);
    scene0 = sfPathGetSceneNoFromV(&path_point, 0);
    scene1 = sfPathGetSceneNoFromV(&path_point, 1);
    scene[0] = scene0;
    scene[1] = scene1;
}

static void PathWorkTarget(EilPathWork *w, float *pos)
{
    sgVectorCopy(pos, w->path_target);
}

/* these three find a path; 0: there is none */
// XBOX 0x00048e80 PC 0x004421b0
static int PathWorkCreateDetail(EilPathWork *w, float *from_pos, float *to_pos)
{
    int pathfind_success;

    sgVectorCopy(w->path_start, from_pos);
    w->path_start[1] -= 80.0f;
    sgVectorCopy(w->path_target, to_pos);
    w->path_target[1] -= 80.0f;
    pathfind_success = sfPathSearchDetailPath(PathWorkPath(w), w->path_start, w->path_target);
    if (!pathfind_success) {
        sgVectorCopy(w->path_target, error_target);
        w->n_path_point = 0;
        return 0;
    }
    w->n_path_point = sfPathGetNPath(PathWorkPath(w));
    w->path_point_index = 0;
    w->global_searching = 0;
    w->current_target_is_valid = 0;
    return 1;
}

/* the target has moved */
// XBOX 0x00048f40 PC 0x00442290
static int PathWorkReserchDetail(EilPathWork *w, float *to_pos)
{
    int pathfind_success;

    sgVectorCopy(w->path_target, to_pos);
    w->path_target[1] -= 80.0f;
    pathfind_success = sfPathReSearchDetailPath(PathWorkPath(w), PathWorkCurrentPointIndex(w), w->path_target);
    if (!pathfind_success) {
        sgVectorCopy(w->path_target, error_target);
        w->n_path_point = 0;
        return 0;
    }
    w->n_path_point = sfPathGetNPath(PathWorkPath(w));
    w->path_point_index = 0;
    w->global_searching = 0;
    w->current_target_is_valid = 0;
    return 1;
}

// XBOX 0x00048fd0 PC 0x00442340
static int PathWorkCreateGlobal2(EilPathWork *w, float *from_pos, int from_scene, float *to_pos, int to_scene)
{
    int pathfind_success;

    sgVectorCopy(w->path_start, from_pos);
    sgVectorCopy(w->path_target, to_pos);
    pathfind_success = sfPathSearchStagePathByScenePos(PathWorkPath(w), w->path_start, from_scene, w->path_target, to_scene);
    if (!pathfind_success) {
        w->n_path_point = 0;
        return 0;
    }
    w->n_path_point = sfPathGetNPath(PathWorkPath(w));
    w->path_point_index = 0;
    w->global_searching = 1;
    w->current_target_is_valid = 0;
    return 1;
}

/* is she there? Nearer than 80 (the second: 40), height left out */
static int ArriveCheck(float *current_pos, float *target_pos)
{
    sgVec4 v;
    float r;

    sgVector3Sub(v, current_pos, target_pos);
    v[1] = 0.0f;
    r = sgVector3Dot(v, v);
    if (r < 80.0f * 80.0f) return 1;
    return 0;
}

// XBOX 0x00049050 PC 0x004423e0
static int ArriveCheck2(float *current_pos, float *target_pos)
{
    sgVec4 v;
    float r;

    sgVector3Sub(v, current_pos, target_pos);
    v[1] = 0.0f;
    r = sgVector3Dot(v, v);
    if (r < 40.0f * 40.0f) return 1;
    return 0;
}

// XBOX 0x000490a0 PC 0x00442410
void EilPathSearchInit(EileenWork *eil)
{
    sgVectorCopy(path_work.path_target, error_target);
    path_work.cur_path = &path_work.eil_path;
}

/* dest_pos: where to go next on the way to target_pos. 1: she is there, 0: not yet, -1: there is no way */
// XBOX 0x000490c0 PC 0x00442450
int EilPathSearch(EileenWork *eil, float *target_pos, float *dest_pos)
{
    sgVec4 eil_pos, current_target, path_target, v;
    float r;
    EilPathWork *w = &path_work;
    int ret, arrive = 0;

    EilGetPos(eil, eil_pos);
    if (eil->path_search_status == EIL_PATH_SEARCH) {
        ret = PathWorkCreateDetail(w, eil_pos, target_pos);
        if (!ret) return -1;
        eil->path_search_status++;
    }
    PathWorkTarget(w, path_target);
    sgVector3Sub(v, path_target, target_pos);
    r = sgVector3Dot(v, v);
    if (r > 600.0f * 600.0f) {
        ret = PathWorkReserchDetail(w, target_pos);
        if (!ret) return -1;
    }
    PathWorkCurrentPoint(w, current_target);
    if (EilCheckHurdle(eil, current_target)) {
        ret = PathWorkCreateDetail(w, eil_pos, target_pos);
        if (!ret) return -1;
        PathWorkCurrentPoint(w, current_target);
    }
    if (ArriveCheck(eil_pos, current_target)) {
        if (!PathWorkPointIncrement(w)) arrive = 1;
    }
    PathWorkCurrentPoint(w, dest_pos);
    return arrive;
}

/* a point she can go to straight, 3 m or more from caused_point, most nearly the opposite way. 0: there is none */
// XBOX 0x00049230 PC 0x004425b0
int EilPathEscapePoint(EileenWork *eil, float *caused_point, float *destination)
{
    int n_points;

    struct { sgVec4 pos; float dot; } points[32];
    sgVec4 v, to_enemy, eil_pos;
    float small_dot, d;
    int good_point_n, i;

    n_points = sfPathGetDetailPointNum();
    if (n_points > 32) n_points = 32;
    for (i = 0; i < n_points; i++) {
        sfPathGetDetailPointPos(points[i].pos, i);
        points[i].pos[1] = CheckPointHeight(points[i].pos);
    }
    EilGetPos(eil, eil_pos);
    sgVector3Sub(to_enemy, caused_point, eil_pos);
    sgVector3Normalize(to_enemy, to_enemy);
    small_dot = 2.0f;
    good_point_n = -1;
    for (i = 0; i < n_points; i++) {
        if (EilCheckHurdle(eil, points[i].pos)) continue;
        sgVector3Sub(v, points[i].pos, caused_point);
        if (sgVector3Dot(v, v) < 600.0f * 600.0f) continue;
        sgVector3Sub(v, points[i].pos, eil_pos);
        sgVector3Normalize(v, v);
        d = sgVector3Dot(v, to_enemy);
        if (d < small_dot) {
            small_dot = d;
            good_point_n = i;
        }
    }
    if (good_point_n >= 0) {
        sgVectorCopy(destination, points[good_point_n].pos);
        return 1;
    }
    return 0;
}

/* the nearest point that she can go to straight. 0: there is none within 20 m, or she already stands there (30 cm) */
// XBOX 0x000493b0 PC 0x00442790
int EilPathNearestPoint(EileenWork *eil, float *destination)
{
    int n_points, i;
    sgVec4 v, pos;
    float d, nearest_r = 20000.0f;

    sgVectorCopy(destination, eil->local_pos);
    n_points = sfPathGetDetailPointNum();
    for (i = 0; i < n_points; i++) {
        sfPathGetDetailPointPos(pos, i);
        pos[1] = CheckPointHeight(pos);
        if (EilCheckHurdle(eil, pos)) continue;
        sgVector3Sub(v, pos, eil->local_pos);
        d = sgVector3Length(v);
        if (d < nearest_r) {
            sgVectorCopy(destination, pos);
            nearest_r = d;
        }
    }
    if (nearest_r < 60.0f) return 0;
    if (nearest_r < 4000.0f) return 1;
    return 0;
}

/* 1: a way without a door (DOOR_TYPE_NEXT) leads from one scene to the other, and she would use it */
// XBOX 0x000494a0 PC 0x004428d0
int EilPathCheckSceneConnection(int stage, int from_scene, int to_scene)
{
    int n_doors, i, connect_scene;
    int *door;

    if (stage != gamew.stage) return 0;
    n_doors = GameSceneLinkNDoors(from_scene);
    for (i = 0; i < n_doors; i++) {
        door = GameSceneLinkGetDoorByIndex(from_scene, i);
        connect_scene = GameSceneLinkDoorNextSceneNo(door);
        if (connect_scene == to_scene) {
            if (GameSceneLinkDoorType(door) == DOOR_TYPE_NEXT) break;
        }
    }
    if (i == n_doors) return 0;
    if (stage == GAME_STAGE_SUBWAY) {
        if (from_scene == 8 && to_scene == SCENE_SB07_ESCALATOR_TOP) return 0;
        if (from_scene == SCENE_SB13_ESCALATOR || to_scene == SCENE_SB13_ESCALATOR) return 0;
    }
    if (stage == GAME_STAGE_FOREST) {
        if (from_scene == 22 || to_scene == SCENE_FR23_BURNT_HOUSE) return 0;
    }
    EilPathSearchInit(0);
    return 1;
}

/* The way through the whole stage; 1 as soon as she is at a point of Henry's scene. global_target_status is its step */
// XBOX 0x00049560 PC 0x004429c0
int EilPathSearchGlobal(EileenWork *eil, float *target_pos, float *dest_pos)
{
    sgVec4 eil_pos, current_target;
    EilPathWork *w = &path_work;
    int path_result;
    int scene[2];

    EilGetGlobalPos(eil, eil_pos);
    switch (eil->global_target_status) {
    case EIL_GLOBAL_NONE:
        return -1;
    case EIL_GLOBAL_START_SET:
        if (gamew.stage == GAME_STAGE_BUILDING && gamew.scene == 2 && eil->scene_no == SCENE_BD03_SCRATCH && eil->global_pos[1] > 5000.0f) {
            eil->global_target_status = EIL_GLOBAL_NONE;
            return -1;
        }
        path_result = PathWorkCreateGlobal2(w, eil->first_global_target, eil->scene_no, target_pos, gamew.scene);
        if (!path_result) {
            eil->global_target_status = EIL_GLOBAL_NONE;
            return -1;
        }
        PathWorkPointHosei(w, eil->first_global_target);
        eil->global_target_status++;
    /* fall through */
    case EIL_GLOBAL_TO_START:
        if (!ArriveCheck2(eil_pos, eil->first_global_target)) {
            sgVectorCopy(dest_pos, eil->first_global_target);
            break;
        }
        eil->global_target_status++;
    /* fall through */
    case EIL_GLOBAL_ON_PATH:
        PathWorkCurrentPoint(w, current_target);
        if (ArriveCheck2(eil_pos, current_target)) {
            PathWorkTargetPointScene(w, scene);
            if (scene[0] == gamew.scene || scene[1] == gamew.scene) {
                eil->global_target_status++;
                return 1;
            }
            PathWorkPointIncrement(w);
        }
        PathWorkCurrentPoint(w, dest_pos);
        break;
    case EIL_GLOBAL_ARRIVED:
        return 1;
    }
    return 0;
}

/* Henry leaves the scene: from which point would she follow him? */
// XBOX 0x000496c0 PC 0x00442b60
void EilPathUpdateGlobalPathStart(EileenWork *eil)
{
    sgVec4 gl_pos, offset;
    int idx;

    eil->global_target_status = EIL_GLOBAL_NONE;
    EilGetGlobalPos(eil, gl_pos);
    gl_pos[1] -= 100.0f;
    GameGetSceneOffset(offset, gamew.stage, gamew.scene);
    idx = sfPathGetNearestStagePoint(eil->first_global_target, gl_pos, offset, gamew.scene);
    if (idx > 0) eil->global_target_status = EIL_GLOBAL_START_SET;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
