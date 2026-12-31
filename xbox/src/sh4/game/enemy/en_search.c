/* sh4/game/enemy/en_search.c: finding ways and places. A way (EnemySearchData) goes through one room (ENEMY_PATH_DETAIL) or from room to room
   (ENEMY_PATH_STAGE); all enemies ask only for the first kind, so what is done here for the second is never reached. The search itself is in
   sf_pathfind.c.
   The level designers also set points where ghosts go through a wall ("appear", G) and points they warp to (W); no scene has any of the latter.
   A point that an enemy uses is locked, so that no other takes it. The places of a way or a point are handed around as an EnemySearchPoint. */
#include "enemy.h"

#define SEARCH_SAME (METER(0.5f) * METER(0.5f))         /* two places nearer than 50 cm (this is the square) count as the same */
#define FLOAT_BIG 1.7014118e38f             /* greater than any distance */
#define PATH_ATTR_THIN_WALL 3               /* sfPathPoint.val.attr of a point where ghosts appear: it is in a thin wall */

typedef struct {
    sfAllocateList work_list;               /* 00 EnemySearchData */
    sfAllocateList point_list;              /* 0c EnemySearchPoint; not used */
    EnemySearchPoint tmp_point;             /* 18 */
    u64 appear_point;                       /* 38 one bit for each point: locked. `1 << i` is an int, enough for 32; a scene has at most 24 */
    u64 warp_point;                         /* 40 */
} EnemySearchWork;                          /* 0x48 bytes */

static EnemySearchWork en_search_work;      /* 0xbe7708 */

// XBOX 0x00070c30 PC 0x0046cf00
void EnemySearchWorkInit(void)
{
    sfAllocateListConstruct(&en_search_work.work_list, sizeof(EnemySearchData));
    sfAllocateListConstruct(&en_search_work.point_list, sizeof(EnemySearchPoint));
    en_search_work.appear_point = 0;
    en_search_work.warp_point = 0;
}

// XBOX 0x00071940 PC 0x0046de50
EnemySearchData *EnemySearchDataAllocate(EnemySearchPathType type)
{
    EnemySearchData *esd = sfAllocateListAllocate(&en_search_work.work_list);

    if (!esd) return 0;
    EnemySearchDataConstruct(esd, type);
    return esd;
}

void EnemySearchDataConstruct(EnemySearchData *esd, EnemySearchPathType type)
{
    if (esd) {
        esd->type = type;
        esd->success = 0;
    }
}

// XBOX 0x00070c70 PC 0x0046cf40
void EnemySearchDataDestruct(EnemySearchData *esd)
{
    if (esd) sfAllocateListFree(&en_search_work.work_list, esd);
}

// XBOX 0x00070c90 PC 0x0046cf60
void EnemySearchDataWorkAllDestruct(void)
{
    sfAllocateListAllDestruct(&en_search_work.work_list);
    sfAllocateListAllDestruct(&en_search_work.point_list);
}

/* pos stays as it is if esp holds nothing */
// XBOX 0x00070cb0 PC 0x0046cf80
void EnemySearchPointGetPos(EnemySearchPoint *esp, float *pos)
{
    if (esp->available) {
        switch (esp->type) {
        case SF_STAGE_PATH:                 /* these are places in the whole stage */
            sfPathCopyVec(pos, &esp->pathpoint);
            EnemyTransToLocalPos(pos, pos);
            break;
        case SF_DETAIL_PATH:
        case SF_GHOST_POINT:
            sfPathCopyVec(pos, &esp->pathpoint);
            break;
        case SF_WARP_POINT:
            sgVectorCopy(pos, esp->pos);
            break;
        }
    }
}

/* A point for a short while. There is only one: the next call takes it away again. */
// XBOX 0x00070d10 PC 0x0046cff0
EnemySearchPoint *EnemySearchPointTmpAllocate(void)
{
    EnemySearchPoint *esp = &en_search_work.tmp_point;

    esp->available = 0;
    return esp;
}

// XBOX 0x00070d20 PC 0x0046d000
int EnemySearchPointIsThinWall(EnemySearchPoint *esp)
{
    if (!esp->available) return 0;
    switch (esp->type) {
    case SF_STAGE_PATH:
    case SF_DETAIL_PATH:
    case SF_WARP_POINT:
        return 0;
    }
    return esp->pathpoint.val.attr == PATH_ATTR_THIN_WALL;
}

/* 1: the way ends here */
// XBOX 0x00070d50 PC 0x0046d030
int EnemySearchPointIsGoal(EnemySearchPoint *esp)
{
    if (!esp->available) return 0;
    switch (esp->type) {
    case SF_GHOST_POINT:
    case SF_WARP_POINT:
        return 0;
    }
    return esp->pathpoint.val.attr == SF_PATH_ATTR_END;
}

/* the next EnemySearchPath searches again */
// XBOX 0x00070d80 PC 0x0046d060
void EnemySearchPathReset(EnemySearchData *esd) { esd->success = 0; }

/* Finds the way, unless esd still holds one between nearly the same places. esp (may be 0) gets its first point. Returns 0 if there is none. */
// XBOX 0x00070d90 PC 0x0046d070
int EnemySearchPath(EnemySearchData *esd, EnemySearchPoint *esp, float *start, float *goal)
{
    sgVec4 sp;
    sgVec4 gp;
    int r = 0;

    if (esp) esp->available = 0;

    if (esd->success && EnemyMeasureTargetDistSq(start, esd->start) < SEARCH_SAME
        && EnemyMeasureTargetDistSq(goal, esd->goal) < SEARCH_SAME) {
        r = 1;
    } else {
        switch (esd->type) {
        case ENEMY_PATH_STAGE:
            EnemyTransToGlobalPos(sp, start);
            EnemyTransToGlobalPos(gp, goal);
            r = sfPathSearchStagePath(&esd->path, sp, gp);
            break;
        case ENEMY_PATH_DETAIL:
            sgVectorCopy(sp, start);
            sgVectorCopy(gp, goal);
            r = sfPathSearchDetailPath(&esd->path, sp, gp);
            break;
        }
        esd->success = r;
        sgVectorCopy(esd->start, start);
        sgVectorCopy(esd->goal, goal);
    }

    if (r && esp) {
        sfPathGetNthPoint(&esp->pathpoint, &esd->path, 0);
        esp->type = esd->type;
        esp->index = 0;
        esp->available = 1;
    }
    return r;
}

/* 1: something hit_width to each side cannot go straight from pos to target */
// XBOX 0x00070ec0 PC 0x0046d200
static int check_hit(float *pos, float *target, float hit_width)
{
    int r;
    sgVec4 tpos;
    sgVec4 ttarget;
    sgVec4 vec;

    sgVectorCopy(tpos, pos);
    tpos[1] -= 4.0f;
    sgVectorCopy(ttarget, target);
    ttarget[1] -= 4.0f;
    r = EnemyClCheckHitToWallTwoWay(0, tpos, ttarget, 100.0f) != 0;
    if (r || hit_width < 1.0f / 65536.0f) return r;

    /* the same beside it, on one side and on the other */
    sgVector3Sub(vec, target, pos);
    sgVector3Cross(vec, vec, sg_vector_unit_y);
    sgVectorNormalize(vec, vec);
    sgVector3Scale(vec, vec, hit_width);
    sgVector3Add(tpos, tpos, vec);
    sgVector3Add(ttarget, ttarget, vec);
    r = EnemyClCheckHitToWallTwoWay(0, tpos, ttarget, 100.0f) != 0;
    if (r) return r;
    sgVector3Sub(tpos, pos, vec);
    tpos[1] -= 4.0f;
    sgVector3Sub(ttarget, target, vec);
    ttarget[1] -= 4.0f;
    return EnemyClCheckHitToWallTwoWay(0, tpos, ttarget, 100.0f) != 0;
}

/* Which point of the way to go to from pos, with hit_width of room to each side: the goal itself if nothing is in between, else the first point. But
   the second if it can be reached too and pos is already within `range` of the line between those two; and the third if it and the second can be
   reached and it lies more than 75 degrees to the side of the one chosen so far. Returns 0 if esd holds no way. */
// XBOX 0x00071030 PC 0x0046d420
int EnemySearchPathGetTargetPoint(EnemySearchData *esd, EnemySearchPoint *esp, float *pos, float hit_width, float range)
{
    sgVec4 p1;
    sgVec4 p2;
    sgVec4 vec;
    sgVec4 vec2;
    sfPathPoint tpp;
    float d;
    int nm;

    esp->available = 0;
    if (!esd->success) return 0;

    sfPathGetNthPoint(&esp->pathpoint, &esd->path, 0);
    esp->type = esd->type;
    esp->index = 0;
    esp->available = 1;

    if (!check_hit(pos, esd->goal, hit_width)) {
        sgVectorCopy(esp->pos, esd->goal);
        esp->pathpoint.val.attr = SF_PATH_ATTR_END;
        return 1;
    }

    nm = sfPathGetNPath(&esd->path);
    if (nm > 1) {
        sfPathCopyVec(p1, &esp->pathpoint);
        sfPathGetNthPoint(&tpp, &esd->path, 1);
        sfPathCopyVec(p2, &tpp);
        switch (esd->type) {
        case ENEMY_PATH_STAGE:
            EnemyTransToLocalPos(p1, p1);
            EnemyTransToLocalPos(p2, p2);
            EnemyTransToLocalPos(vec2, vec2);       /* BUG (original): nothing is in it yet. Never reached (see the head) */
            break;
        }

        /* the second point. d: the square of the distance */
        if (check_hit(pos, p2, hit_width)) return 1;
        d = EnemyCalcIntersectionLineAndPerpendicular(0, p1, p2, pos);
        if (d < range * range) {
            esp->pathpoint = tpp;
            sgVectorCopy(p1, p2);
        }

        /* the third */
        if (nm > 2) {
            sfPathGetNthPoint(&tpp, &esd->path, 2);
            sfPathCopyVec(p2, &tpp);
            switch (esd->type) {
            case ENEMY_PATH_STAGE:
                EnemyTransToLocalPos(p2, p2);
                break;
            }

            sgVector3Sub(vec, p1, pos);
            sgVector3Sub(vec2, p2, pos);
            sgVector3Normalize(vec, vec);
            sgVector3Normalize(vec2, vec2);
            if (sgVector3Dot(vec, vec2) > COS75) return 1;
            if (check_hit(pos, p2, hit_width)) return 1;
            esp->pathpoint = tpp;
        }
    }
    return 1;
}

/* the place where the way ends; without a way the place where it was to begin */
// XBOX 0x00071270 PC 0x0046d6b0
void EnemySearchPathGetLastPos(EnemySearchData *esd, float *pos)
{
    sfPathPoint tpp;
    int m;

    sgVectorCopy(pos, esd->start);

    if (esd->success) {
        m = sfPathGetNPath(&esd->path);
        if (m) {
            sfPathGetNthPoint(&tpp, &esd->path, m - 1);
            sfPathCopyVec(pos, &tpp);
        }
    }
}

/* The nearest free point for a ghost to appear at, on this side of a dividing wall (EnemyGetPartitionInScene); not one that is at `ignore` (may be 0,
   and always is). Returns 0 if there is none. */
// XBOX 0x000712d0 PC 0x0046d740
int EnemySearchNearestGhostPoint(EnemySearchPoint *esp, float *pos, float *ignore)
{
    int i;
    int m;
    int r;
    int pp;
    float d;
    float dm;
    sfPathPoint tpp;
    sgVec4 ppos;
    sgVec4 vec;

    esp->available = 0;
    pp = EnemyGetPartitionInScene(pos);
    m = sfPathGetGhostPointNum();
    dm = FLOAT_BIG;
    r = 0;

    for (i = 0; i < m; i++) {
        if (en_search_work.appear_point & (1 << i)) continue;
        sfPathGetGhostPoint(&tpp, i);
        sfPathCopyVec(ppos, &tpp);
        if (ignore && EnemyMeasureTargetDistSq(ppos, ignore) < SEARCH_SAME) continue;
        d = EnemyMeasureTargetDist(ppos, pos);
        sgVector3Sub(vec, ppos, pos);
        if (d > METER(0.5f)) {              /* the point is inside the wall: what is asked is the place 50 cm before it */
            sgVector3Scale(vec, vec, (d - METER(0.5f)) / d);
            sgVector3Add(vec, pos, vec);
            if (EnemyGetPartitionInScene(vec) != pp) continue;
        }
        if (d < dm) {
            dm = d;
            esp->pathpoint = tpp;
            esp->type = SF_GHOST_POINT;
            esp->index = i;
            esp->available = 1;
            r = 1;
        }
    }
    return r;
}

// XBOX 0x00071460 PC 0x0046d930
int EnemySearchAppearPointNumber(void) { return sfPathGetGhostPointNum(); }

/* Returns 0 if there is no such point. BUG (original): `>` should be `>=`. The number after the last one passes and gives the place 0, 0, 0; nobody
   asks for it. The same mistake in EnemySearchWarpPointGet, where the old place stays. */
// XBOX 0x00071470 PC 0x0046d940
int EnemySearchAppearPointGet(EnemySearchPoint *esp, int index)
{
    if (index < 0 || index > sfPathGetGhostPointNum()) {
        esp->available = 0;
        return 0;
    }
    sfPathGetGhostPoint(&esp->pathpoint, index);
    esp->type = SF_GHOST_POINT;
    esp->index = index;
    esp->available = 1;
    return 1;
}

/* Of the free points for a ghost to appear at beside the line from pos to target, the one nearest to pos, on pos's side of a dividing wall. Returns
   0 if there is none.
   BUG (original): "beside" was to mean nearer than width, but width is compared with the square of the distance. The one caller,
   EnemyGhostCommonSearchPath, gives the ghost's goal as pos, the ghost's own place as target and 1.5 to 2 m as width; so only points within about
   10 cm of the line count. If there is
   none, the ghost does not go through the dividing wall but the ordinary way. */
// XBOX 0x000714c0 PC 0x0046d990
int EnemySearchAppearPointNearLine(EnemySearchPoint *esp, float *pos, float *target, float width)
{
    float ppos[4];
    float cpos[4];
    sgVec4 vec;
    sfPathPoint tpp;
    int i;
    int m;
    int r;
    int pp;
    float d;
    float dm;

    esp->available = 0;
    m = sfPathGetGhostPointNum();
    if (!m) return 0;
    pp = EnemyGetPartitionInScene(pos);
    r = 0;
    dm = FLOAT_BIG;

    for (i = 0; i < m; i++) {
        if (en_search_work.appear_point & (1 << i)) continue;
        sfPathGetGhostPoint(&tpp, i);
        sfPathCopyVec(ppos, &tpp);
        d = EnemyCalcIntersectionLineAndPerpendicular(cpos, pos, target, ppos);
        if (d < width) {
            d = EnemyMeasureTargetDist(cpos, pos);
            if (d > width) {                /* on the line, `width` before it */
                sgVector3Sub(vec, cpos, pos);
                sgVector3Scale(vec, vec, (d - width) / d);
                sgVector3Add(vec, pos, vec);
                if (EnemyGetPartitionInScene(vec) != pp) continue;
            }
            if (d < dm) {
                dm = d;
                r = 1;
                esp->pathpoint = tpp;
                esp->type = SF_GHOST_POINT;
                esp->index = i;
                esp->available = 1;
            }
        }
    }
    return r;
}

// XBOX 0x00071650 PC 0x0046db60
int EnemySearchWarpPointNumber(void) { return sfPathGetWarpPointNum(); }

// XBOX 0x00071660 PC 0x0046db70
int EnemySearchWarpPointGet(EnemySearchPoint *esp, int index)
{
    if (index < 0 || index > sfPathGetWarpPointNum()) {
        esp->available = 0;
        return 0;
    }
    sfPathGetWarpPointPos(esp->pos, index);
    esp->type = SF_WARP_POINT;
    esp->index = index;
    esp->available = 1;
    return 1;
}

/* The nearest, locked or not. Fills in only its number, not esp->pos. */
// XBOX 0x000716b0 PC 0x0046dbc0
int EnemySearchNearestWarpPoint(EnemySearchPoint *esp, float *pos)
{
    int i;
    int m;
    float d;
    float dm;
    sgVec4 tpos;

    m = sfPathGetWarpPointNum();
    if (!m) {
        esp->available = 0;
        return 0;
    }

    dm = FLOAT_BIG;
    for (i = 0; i < m; i++) {
        sfPathGetWarpPointPos(tpos, i);
        d = EnemyMeasureTargetDistSq(tpos, pos);
        if (d < dm) {
            dm = d;
            esp->index = i;
        }
    }
    esp->type = SF_WARP_POINT;
    esp->available = 1;
    return 1;
}

/* nobody else takes it, until EnemySearchPointUnlockD */
// XBOX 0x00071750 PC 0x0046dc50
void EnemySearchPointLock(EnemySearchPoint *esp)
{
    if (esp && esp->available) {
        switch (esp->type) {
        case SF_GHOST_POINT: en_search_work.appear_point |= 1 << esp->index; break;
        case SF_WARP_POINT: en_search_work.warp_point |= 1 << esp->index; break;
        }
    }
}

/* G: a point for ghosts to appear at, W: one to warp to */
// XBOX 0x000717c0 PC 0x0046dcc0
int EnemySearchPointIsLockG(int index)
{
    if (en_search_work.appear_point & (1 << index)) return 1;
    return 0;
}

// XBOX 0x000717f0 PC 0x0046dcf0
int EnemySearchPointIsLockW(int index)
{
    if (en_search_work.warp_point & (1 << index)) return 1;
    return 0;
}

/* A point in one word: its index and its type. The ghosts keep it in EnemyGhostCommonWork.enter_pos[3], to unlock the point later. */
// XBOX 0x00071820 PC 0x0046dd20
void EnemySearchPointDataWrite(sfWork *p, EnemySearchPoint *esp)
{
    p->us[0] = esp->index;
    p->us[1] = esp->type;
}

// XBOX 0x00071840 PC 0x0046dd40
void EnemySearchPointDataReset(sfWork *p) { p->si = -1; }

// XBOX 0x00071850 PC 0x0046dd50
void EnemySearchPointUnlockD(sfWork *p)
{
    switch (p->us[1]) {
    case SF_GHOST_POINT: en_search_work.appear_point &= ~(1 << p->us[0]); break;
    case SF_WARP_POINT: en_search_work.warp_point &= ~(1 << p->us[0]); break;
    }
}

/* the nearest other enemy of that kind, height not counted; 0: none is nearer than limit. charapos gets its place */
// XBOX 0x000718b0 PC 0x0046ddc0
sfObj *EnemySearchNearestEnemyByKind(sfObj *obj, float *pos, EnemyKind kind, float limit, float *charapos)
{
    sfObj *tobj;
    sfObj *robj = 0;
    float *tpos;
    float dist;
    float dlim = limit;

    for (tobj = EnemyControlSearchObjKind(kind, 0); tobj; tobj = EnemyControlSearchObjKind(kind, tobj)) {
        if (tobj != obj) {
            tpos = EnemyObjCharaPos(tobj);
            dist = EnemyMeasureTargetDistXZ(tpos, pos);
            if (dist < dlim) {
                dlim = dist;
                robj = tobj;
                sgVectorCopy(charapos, tpos);
            }
        }
    }
    return robj;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
