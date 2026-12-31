/* sh4/sys/apps/sf_pathfind.c: ways through the map. A scene can have four sets of points in the developers' colors: blue, the way between
   rooms (only for a few scenes); red, the way inside a room; green, where ghosts come out of walls; yellow, where they could appear inside a room (no
   scene has any, see warp_point in game_dataset.c). Blue and red points are linked, and sf_astar.c finds the shortest way over the links. */
#include "sys_apps.h"
#include "sf_collision.h"
#include <float.h>
#include <string.h>

typedef struct {
    int vertex_num;                         /* 0 */
    void *top;                              /* 4 the file */
    sfPathPoint *vertex_data;               /* 8 */
    int *link_ofs;                          /* c for each point: where its list of neighbors begins, from `top`; the list ends with -1 */
} sfPathData;

typedef struct {                            /* the head of the file */
    int file_size;                          /* 0 */
    int vertex_num;                         /* 4 */
    int vertex_data_offset;                 /* 8 */
    int link_data_offset;                   /* c 0: the points have no links */
} sfPathFileHead;

typedef struct { int count; } sfPathNodeWork;       /* in _sfAsNode.work: the neighbors already looked at */

static sfPathData red_path, blue_path, green_point, yellow_point;

/* a node's state is one number: the index of a point. The prototype does not name these three small functions: probably a header had them */
static __inline void *sfAsNodeData(_sfAsNode *node) { void *rtv = 0; if (node) rtv = node->data; return rtv; }
static __inline void *sfAsNodeWork(_sfAsNode *node) { void *rtv = 0; if (node) rtv = node->work; return rtv; }
static __inline void sfAsNodeSetData(_sfAsNode *node, void *data, int size) { if (node && data) memcpy(node->data, data, size); }

static sfPathData *get_data_ptr(int type)
{
    sfPathData *rtv = 0;

    switch (type) {
    case SF_BLUE_PATH: rtv = &blue_path; break;
    case SF_RED_PATH: rtv = &red_path; break;
    case SF_GREEN_POINT: rtv = &green_point; break;
    case SF_YELLOW_POINT: rtv = &yellow_point; break;
    }
    return rtv;
}

static void sfPathDataSet0(sfPathData *pathdata, void *data)
{
    sfPathFileHead *head = data;

    if (pathdata) {
        if (head) {
            pathdata->top = head;
            pathdata->vertex_num = head->vertex_num;
            pathdata->vertex_data = (sfPathPoint *)((char *)head + head->vertex_data_offset);
            if (head->link_data_offset) pathdata->link_ofs = (int *)((char *)head + head->link_data_offset);
            else pathdata->link_ofs = 0;
        } else {
            pathdata->top = 0;
            pathdata->vertex_num = 0;
            pathdata->vertex_data = 0;
            pathdata->link_ofs = 0;
        }
    }
}

// XBOX 0x00152140 PC 0x00554420
void sfPathRedDataSet(void *addr)
{
    memset(&red_path, 0, sizeof(red_path));
    if (addr) sfPathDataSet0(&red_path, addr);
}

// XBOX 0x001521a0 PC 0x00554480
void sfPathBlueDataSet(void *addr)
{
    memset(&blue_path, 0, sizeof(blue_path));
    if (addr) sfPathDataSet0(&blue_path, addr);
}

// XBOX 0x00152200 PC 0x005544e0
void sfPathGreenDataSet(void *addr)
{
    memset(&green_point, 0, sizeof(green_point));
    if (addr) sfPathDataSet0(&green_point, addr);
}

// XBOX 0x00152260 PC 0x00554540
void sfPathYellowDataSet(void *addr)
{
    memset(&yellow_point, 0, sizeof(yellow_point));
    if (addr) sfPathDataSet0(&yellow_point, addr);
}

// XBOX 0x001522c0 PC 0x005545a0
void sfPathClear(void)
{
    sfPathDataSet0(&red_path, 0);
    sfPathDataSet0(&blue_path, 0);
    sfPathDataSet0(&green_point, 0);
    sfPathDataSet0(&yellow_point, 0);
}

static void sfPathPointClear(sfPathPoint *point)
{
    sgVectorCopy(point->vec, sg_vector_zero);
    point->val.scene[0] = point->val.scene[1] = -1;
    point->val.attr = 0;
}

// XBOX 0x00152320 PC 0x00554600
int sfPathGetSceneNoFromV(sfPathPoint *v, int no)
{
    int rtv = -1;
    if (no == 0 || no == 1) rtv = v->val.scene[no];
    return rtv;
}

// XBOX 0x00152340 PC 0x00554620
void sfPathCopyVec(float *dst, sfPathPoint *point)
{
    if (point) {
        sgVectorCopy(dst, point->vec);
        dst[3] = 1.0f;
    }
}

// XBOX 0x00152370 PC 0x00554650
int sfPathGetNPath(sfPath *path)
{
    if (path) return path->path_num;
    return 0;
}

// XBOX 0x00152390 PC 0x00554670
void sfPathGetNthPoint(sfPathPoint *dst, sfPath *path, int index)
{
    if (index >= 0 && index < path->path_num) *dst = path->path[index];
}

/* the index of the point nearest to `from`; for the red points only those that can be seen from there. -1: none */
static int sfPathGetNearestPoint(sfPathType type, float *from)
{
    int rtv = -1;
    int i;
    float min_len = FLT_MAX;
    float len;
    sgLine line;
    sgPlane dummy;
    sfPathData *pd = get_data_ptr(type);
    sfPathPoint *vertex = pd->vertex_data;
    int vertex_num = pd->vertex_num;
    sgVec4 l;

    sgVectorCopy(line.start, from);
    for (i = 0; i < vertex_num; i++, vertex++) {
        if (type == SF_RED_PATH) {
            sgVectorCopy(line.end, vertex->vec);
            if (sfMaphitHybTestLineFrontHitPlane(&line, &dummy)) continue;
        }
        sgVector3Sub(l, vertex->vec, from);
        len = sgVector3Length(l);
        if (min_len > len) {
            min_len = len;
            rtv = i;
        }
    }
    return rtv;
}
static int sfPathGetNearestVectorCld(float *dst, float *src, float *offset, int scene_no, sfPathType type);

/* the blue point of that room nearest to `from` with no wall between; the map's collision data lies `offset` away. 0: none */
// XBOX 0x00153180 PC 0x00555a40
int sfPathGetNearestStagePoint(float *dst, float *from, float *offset, int current_scene)
{
    return sfPathGetNearestVectorCld(dst, from, offset, current_scene, SF_BLUE_PATH);
}

/* ---- what the A* search needs to know */

/* the distance in a straight line. The linker made GetCost, which is the same, one with it. */
// XBOX 0x001523d0 PC 0x005546b0
static float GetEstimatedCost(_sfAsNode *cur, _sfAsNode *goal, void *data, int size)
{
    int cur_index = *(int *)sfAsNodeData(cur);
    int goal_index = *(int *)sfAsNodeData(goal);
    sfPathData *pd = data;
    sgVec4 len;

    sgVector3Sub(len, pd->vertex_data[cur_index].vec, pd->vertex_data[goal_index].vec);
    return sgVector3Length(len);
}

static float GetCost(_sfAsNode *target, _sfAsNode *from, void *data, int size)
{
    int target_index = *(int *)sfAsNodeData(target);
    int from_index = *(int *)sfAsNodeData(from);
    sfPathData *pd = data;
    sgVec4 len;

    sgVector3Sub(len, pd->vertex_data[target_index].vec, pd->vertex_data[from_index].vec);
    return sgVector3Length(len);
}

/* each call gives cur's next neighbor, then 0 */
// XBOX 0x00152420 PC 0x00554720
static int GetNext(_sfAsNode *dst, _sfAsNode *cur, void *data, int size)
{
    int rtv = 0;
    int cur_index = *(int *)sfAsNodeData(cur);
    sfPathNodeWork *cw = sfAsNodeWork(cur);
    sfPathData *pd = data;
    int *link;

    if (pd->link_ofs) {
        link = (int *)((char *)pd->top + pd->link_ofs[cur_index]);
        if (link[cw->count] != -1) {
            sfAsNodeSetData(dst, link + cw->count, sizeof(int));
            cw->count++;
            rtv = 1;
        }
    }
    return rtv;
}

// XBOX 0x00152480 PC 0x00554780
static int Compare(_sfAsNode *data0, _sfAsNode *data1, void *data, int size)
{
    int index0 = *(int *)sfAsNodeData(data0);
    int index1 = *(int *)sfAsNodeData(data1);
    return index0 == index1;
}

/* the same code as Compare: one function in the game */
static int IsGoal(_sfAsNode *cur, _sfAsNode *goal, void *data, int size)
{
    int cur_index = *(int *)sfAsNodeData(cur);
    int goal_index = *(int *)sfAsNodeData(goal);
    return cur_index == goal_index;
}

static void FuncSet(sfAstarWork *work)
{
    sfAsFuncSet_GetEstimatedCost(work, GetEstimatedCost);
    sfAsFuncSet_GetCost(work, GetCost);
    sfAsFuncSet_GetNext(work, GetNext);
    sfAsFuncSet_Compare(work, Compare);
    sfAsFuncSet_IsGoal(work, IsGoal);
}

/* writes the way found into dst, the goal itself as its last point */
// XBOX 0x001524b0 PC 0x005547b0
static void PathTrim(sfPath *dst, sfAstarWork *src, sfPathPoint *base_v, float *start, float *goal)
{
    int index;
    _sfAsNode *node = src->found_path;
    sfPathPoint *goal_point;

    dst->path_num = 0;
    do {
        index = *(int *)sfAsNodeData(node);
        sgVectorCopy(dst->path[dst->path_num++].vec, base_v[index].vec);
        node = node->Parent;
        if (dst->path_num == SF_PATH_MAX) {
            dst->path[dst->path_num - 1].val.attr = SF_PATH_ATTR_END;
            return;
        }
    } while (node);
    goal_point = &dst->path[dst->path_num];
    sfPathPointClear(goal_point);
    sgVector3Copy(goal_point->vec, goal);
    goal_point->val.attr = SF_PATH_ATTR_END;
    dst->path_num++;
}

/* the same, but leaves out every point that can be passed by in a straight line */
// XBOX 0x00152560 PC 0x00554890
static void PathTrim_hit(sfPath *dst, sfAstarWork *src, sfPathPoint *base_v, float *start, float *goal)
{
    int index;
    sgLine line;
    _sfAsNode *node = src->found_path;
    _sfAsNode *pre_node = node;
    sgPlane plane;
    sfPathPoint *goal_point;

    sgVectorCopy(line.start, start);
    dst->path_num = 0;
    do {
        index = *(int *)sfAsNodeData(node);
        sgVectorCopy(line.end, base_v[index].vec);
        if (sfMaphitHybTestLineFrontHitPlane(&line, &plane)) {
            index = *(int *)sfAsNodeData(pre_node);
            sgVectorCopy(dst->path[dst->path_num++].vec, base_v[index].vec);
            sgVectorCopy(line.start, base_v[index].vec);
            if (dst->path_num == SF_PATH_MAX) {
                dst->path[dst->path_num - 1].val.attr = SF_PATH_ATTR_END;
                return;
            }
        } else {
            pre_node = node;
            node = node->Parent;
        }
    } while (node);
    sgVectorCopy(line.end, goal);
    if (sfMaphitHybTestLineFrontHitPlane(&line, &plane)) {
        index = *(int *)sfAsNodeData(pre_node);
        sgVectorCopy(dst->path[dst->path_num++].vec, base_v[index].vec);
        if (dst->path_num == SF_PATH_MAX) {
            dst->path[dst->path_num - 1].val.attr = SF_PATH_ATTR_END;
            return;
        }
    }
    goal_point = &dst->path[dst->path_num];
    sfPathPointClear(goal_point);
    sgVector3Copy(goal_point->vec, goal);
    goal_point->val.attr = SF_PATH_ATTR_END;
    dst->path_num++;
}

static int sfPathSearchCore(sfAstarWork *dst, float *start, float *goal, sfPathType type)
{
    int rtv = 0;
    int index;
    sfPathData *pd;

    sfAstarSearchInit(dst);
    FuncSet(dst);
    pd = get_data_ptr(type);
    sfAstarSearchDataSet(dst, pd, sizeof(*pd));
    sfAsNodeClear(&dst->start_state);
    index = sfPathGetNearestPoint(type, start);
    if (index == -1) return 0;
    sfAsNodeSetData(&dst->start_state, &index, sizeof(index));
    sfAsNodeClear(&dst->goal_state);
    index = sfPathGetNearestPoint(type, goal);
    if (index == -1) return 0;
    sfAsNodeSetData(&dst->goal_state, &index, sizeof(index));
    if (sfAstarSearch(dst)) rtv = 1;
    return rtv;
}

/* the way from room to room. 0: none was found, and the result is the goal alone */
// XBOX 0x001526e0 PC 0x00554a90
int sfPathSearchStagePath(sfPath *result, float *start, float *goal)
{
    int rtv = 0;
    sfAstarWork AsWork;

    result->type = SF_STAGE_PATH;
    if (sfPathSearchCore(&AsWork, start, goal, SF_STAGE_PATH)) {
        PathTrim(result, &AsWork, blue_path.vertex_data, start, goal);
        sfAstarSearchClear(&AsWork);
        rtv = 1;
    } else {
        result->path_num = 0;
        sgVectorCopy(result->path[result->path_num++].vec, goal);
    }
    return rtv;
}

/* the place of that room's point nearest to src */
static void sfPathGetNearestVector(float *dst, float *src, int scene_no, sfPathType type)
{
    sfPathData *pd;
    sfPathPoint *v;
    float length = FLT_MAX;
    int i;
    int s0, s1;
    sgVec4 d;

    switch (type) {
    case SF_BLUE_PATH: pd = &blue_path; break;
    case SF_RED_PATH: return;
    case SF_GREEN_POINT: pd = &green_point; break;
    }
    sgVectorCopy(dst, sg_vector_zero);
    v = pd->vertex_data;
    for (i = 0; i < pd->vertex_num; i++) {
        s0 = sfPathGetSceneNoFromV(v, 0);
        s1 = sfPathGetSceneNoFromV(v, 1);
        if (s0 == scene_no || s1 == scene_no) {
            sgVector3Sub(d, v->vec, src);
            if (length > sgVector3Length(d)) {
                sgVectorCopy(dst, v->vec);
                length = sgVector3Length(d);
            }
        }
        v++;
    }
}

static int sfPathGetNearestVectorCld(float *dst, float *src, float *offset, int scene_no, sfPathType type)
{
    sfPathData *pd;
    sfPathPoint *v;
    float length = FLT_MAX;
    sgLine line;
    int i;
    int rtv = 0;
    int s0, s1;
    sgVec4 d;

    switch (type) {
    case SF_BLUE_PATH: pd = &blue_path; break;
    case SF_RED_PATH: pd = &red_path; break;
    case SF_GREEN_POINT: pd = &green_point; break;
    }
    sgVectorCopy(dst, sg_vector_zero);
    sgVector3Sub(line.start, src, offset);
    v = pd->vertex_data;
    for (i = 0; i < pd->vertex_num; i++) {
        s0 = sfPathGetSceneNoFromV(v, 0);
        s1 = sfPathGetSceneNoFromV(v, 1);
        if (s0 == scene_no || s1 == scene_no) {
            sgVector3Sub(line.end, v->vec, offset);
            if (!sfMaphitTestLine(&line)) {
                sgVector3Sub(d, v->vec, src);
                if (length > sgVector3Length(d)) {
                    sgVectorCopy(dst, v->vec);
                    length = sgVector3Length(d);
                    rtv = 1;
                }
            }
        }
        v++;
    }
    return rtv;
}

/* the same as sfPathSearchStagePath, but from and to the nearest point of the two rooms */
// XBOX 0x00152900 PC 0x00554d60
int sfPathSearchStagePathByScenePos(sfPath *result, float *start_pos, int start_scene, float *goal_pos, int goal_scene)
{
    int rtv = 0;
        sfAstarWork AsWork;
    sgVec4 start, goal;

    sfPathGetNearestVector(start, start_pos, start_scene, SF_STAGE_PATH);
    sfPathGetNearestVector(goal, goal_pos, goal_scene, SF_STAGE_PATH);
    result->type = SF_STAGE_PATH;
    if (sfPathSearchCore(&AsWork, start, goal, SF_STAGE_PATH)) {
        PathTrim(result, &AsWork, blue_path.vertex_data, start, goal);
        sfAstarSearchClear(&AsWork);
        rtv = 1;
    } else {
        result->path_num = 0;
        sgVectorCopy(result->path[result->path_num++].vec, goal);
    }
    return rtv;
}

/* the way inside a room: straight to the goal if no wall is between, else over the red points */
// XBOX 0x00152c70 PC 0x00555290
int sfPathSearchDetailPath(sfPath *result, float *start, float *goal)
{
    int rtv = 0;
    sgLine line;
    sfAstarWork AsWork;

    if (!result) return 0;
    sgVectorCopy(line.start, start);
    sgVectorCopy(line.end, goal);
    result->type = SF_DETAIL_PATH;
    if (sfMaphitTestLine(&line)) {
        if (sfPathSearchCore(&AsWork, start, goal, SF_DETAIL_PATH)) {
            PathTrim_hit(result, &AsWork, red_path.vertex_data, start, goal);
            sfAstarSearchClear(&AsWork);
            rtv = 1;
        } else {
            result->path_num = 0;
            sgVectorCopy(result->path[result->path_num++].vec, goal);
        }
    } else {
        result->path_num = 0;
        sgVectorCopy(result->path[result->path_num++].vec, goal);
        rtv = 1;
    }
    return rtv;
}

/* The goal has moved: keeps the points behind cur_index up to the first one that sees the new goal; if cur_index sees it itself, only the goal is left.
   If none does, searches again from the point cur_index. */
// XBOX 0x00152f90 PC 0x005556c0
int sfPathReSearchDetailPath(sfPath *path, int cur_index, float *goal)
{
    sgLine line;
    int i, j;
    sgVec4 tmp;

    if (!path) return 0;
    sgVectorCopy(line.end, goal);
    for (i = cur_index; i < path->path_num; i++) {
        sgVectorCopy(line.start, path->path[i].vec);
        if (!sfMaphitTestLine(&line)) {
            path->path_num = 0;
            for (j = cur_index + 1; j <= i; j++) {
                sgVectorCopy(tmp, path->path[j].vec);
                sgVectorCopy(path->path[path->path_num++].vec, tmp);
            }
            sgVectorCopy(path->path[path->path_num++].vec, goal);
            return 1;
        }
    }
    return sfPathSearchDetailPath(path, path->path[cur_index].vec, goal);
}

// XBOX 0x001530a0 PC 0x00555940
int sfPathGetDetailPointNum(void) { return get_data_ptr(SF_DETAIL_PATH)->vertex_num; }

// XBOX 0x001530b0 PC 0x00555950
void sfPathGetDetailPointPos(float *dst, int n)
{
    sfPathData *pd = get_data_ptr(SF_DETAIL_PATH);
    if (n < pd->vertex_num) {
        sgVector3Copy(dst, pd->vertex_data[n].vec);
        dst[3] = 0.0f;
    }
}

// XBOX 0x001530e0 PC 0x00555990
int sfPathGetGhostPointNum(void) { return get_data_ptr(SF_GHOST_POINT)->vertex_num; }

// XBOX 0x001530f0 PC 0x005559a0
void sfPathGetGhostPoint(sfPathPoint *dst, int n)
{
    sfPathData *pd = get_data_ptr(SF_GHOST_POINT);
    if (n < pd->vertex_num) memcpy(dst, &pd->vertex_data[n], sizeof(*dst));
    else memset(dst, 0, sizeof(*dst));
}

// XBOX 0x00153140 PC 0x005559f0
int sfPathGetWarpPointNum(void) { return get_data_ptr(SF_WARP_POINT)->vertex_num; }

// XBOX 0x00153150 PC 0x00555a00
void sfPathGetWarpPointPos(float *dst, int n)
{
    sfPathData *pd = get_data_ptr(SF_WARP_POINT);
    if (n < pd->vertex_num) {
        sgVector3Copy(dst, pd->vertex_data[n].vec);
        dst[3] = 0.0f;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
