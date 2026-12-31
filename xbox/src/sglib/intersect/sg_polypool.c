/* sglib/intersect/sg_polypool.c: tests a run of polygons and keeps a list of those hit */
#include "sg_intersect.h"

#define HIT_POLYGONS_MAX 256
static struct {                             /* 0x428 bytes, as on the PC; the fields are the developers' */
    float work[8];                          /* 000  work[0]: how far along the line the nearest hit is */
    sgPolygon *hit_polygons[HIT_POLYGONS_MAX]; /* 020 */
    int n_hit;                              /* 420 */
    void *target;                           /* 424  the line being tested */
} hit_work;

// XBOX 0x00026c90 PC 0x00420950
void sgPolyPoolMakePolygonsFromOBB(sgPolyPool *pool, sgOBB *obb)
{
    static sgVec4 s[8] = {
        { -1.0f, -1.0f, -1.0f, 1.0f }, { 1.0f, -1.0f, -1.0f, 1.0f }, { 1.0f, 1.0f, -1.0f, 1.0f }, { -1.0f, 1.0f, -1.0f, 1.0f },
        { -1.0f, -1.0f, 1.0f, 1.0f }, { 1.0f, -1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, { -1.0f, 1.0f, 1.0f, 1.0f }
    };
    static int box_idx[6][4] = { { 3, 2, 1, 0 }, { 2, 6, 5, 1 }, { 5, 4, 0, 1 }, { 6, 7, 4, 5 }, { 7, 3, 0, 4 }, { 7, 6, 2, 3 } };
    float p[8][4];
    sgPolygon *poly;
    int i;

    pool->n_polygons = 6;
    for (i = 0; i < 8; i++) {
        sgVec4 v;
        sgVector3Mul(v, obb->half_w, s[i]);
        sgMatrixRotTransVector3(p[i], obb->mat, v);
    }
    poly = (sgPolygon *)((char *)pool + pool->polygons_offset);
    for (i = 0; i < 6; i++) {
        int j;
        SG_POLYGON_TAG(poly).next_offset = 4;
        poly->vertex[3].data[3].flags = 0;
        for (j = 0; j < 4; j++) {
            int idx = box_idx[i][j];
            sgVector3Copy(poly->vertex[j].node, p[idx]);
        }
        poly = sgPolygonNext(poly);
    }
}

// XBOX 0x00026d40 PC 0x00420a70
static int HitWorkAdd(sgPolygon *poly)
{
    if (hit_work.n_hit < HIT_POLYGONS_MAX) hit_work.hit_polygons[hit_work.n_hit++] = poly;
    return 0;
}

/* Keeps the polygon if the line begins in front of it and it is nearer than the one kept before.
   BUG (original): a line that begins exactly on the polygon's plane is let through, but sgLineIntersectPlaneRatio then writes nothing, so u has no
   value. No effect is known: it only counts if several polygons are hit. */
// XBOX 0x00026d60 PC 0x00420a90
static int LineFirstHitFromPositive(sgPolygon *poly)
{
    sgLine *line = hit_work.target;
    sgPlane plane;
    float u;

    sgPolygonGetPlane(poly, &plane);
    if (sgSideOf(sgPlaneDistanceInline(&plane, line->start)) < 0) return 0;
    sgLineIntersectPlaneRatio(line, &plane, &u);
    if (hit_work.n_hit == 0) {
        hit_work.work[0] = u;
        hit_work.n_hit = 1;
        hit_work.hit_polygons[0] = poly;
        return 0;
    }
    if (u < hit_work.work[0]) {
        hit_work.hit_polygons[0] = poly;
        hit_work.work[0] = u;
    }
    return 0;
}

// XBOX 0x00026e10 PC 0x00420b50
static int LineFirstHitFromNegative(sgPolygon *poly)
{
    sgLine *line = hit_work.target;
    sgPlane plane;
    float u;

    sgPolygonGetPlane(poly, &plane);
    if (sgSideOf(sgPlaneDistanceInline(&plane, line->start)) >= 0) return 0;
    sgLineIntersectPlaneRatio(line, &plane, &u);
    if (hit_work.n_hit == 0) {
        hit_work.work[0] = u;
        hit_work.n_hit = 1;
        hit_work.hit_polygons[0] = poly;
        return 0;
    }
    if (u < hit_work.work[0]) {
        hit_work.hit_polygons[0] = poly;
        hit_work.work[0] = u;
    }
    return 0;
}

// XBOX 0x00026ec0 PC 0x00420c10
int sgPolyPoolTestSphere(sgPolyPool *ppool, sgSphere *ball)
{
    sgPolygon *poly = (sgPolygon *)((char *)ppool + ppool->polygons_offset);
    int n_polygons = ppool->n_polygons;
    sgPolygonsHitSetCallback(HitWorkAdd);
    return sgPolygonsCollideSphere(poly, n_polygons, ball);
}

// XBOX 0x00026ef0 PC 0x00420c40
int sgPolyPoolTestLine(sgPolyPool *ppool, sgLine *line)
{
    sgPolygon *poly = (sgPolygon *)((char *)ppool + ppool->polygons_offset);
    int n_polygons = ppool->n_polygons;
    sgPolygonsHitSetCallback(HitWorkAdd);
    return sgPolygonsCollideLine(poly, n_polygons, line);
}

// XBOX 0x00026f20 PC 0x00420c70
int sgPolyPoolTestLineFirstFrontHit(sgPolyPool *ppool, sgLine *line)
{
    sgPolygon *poly = (sgPolygon *)((char *)ppool + ppool->polygons_offset);
    int n_polygons = ppool->n_polygons;
    hit_work.target = line;
    sgPolygonsHitSetCallback(LineFirstHitFromPositive);
    return sgPolygonsCollideLine(poly, n_polygons, line);
}

// XBOX 0x00026f60 PC 0x00420cb0
int sgPolyPoolTestLineFirstBackHit(sgPolyPool *ppool, sgLine *line)
{
    sgPolygon *poly = (sgPolygon *)((char *)ppool + ppool->polygons_offset);
    int n_polygons = ppool->n_polygons;
    hit_work.target = line;
    sgPolygonsHitSetCallback(LineFirstHitFromNegative);
    return sgPolygonsCollideLine(poly, n_polygons, line);
}

// XBOX 0x00026fa0 PC 0x00420cf0
void sgPolyPoolTestResultClear(void) { hit_work.n_hit = 0; }
// XBOX 0x00026fb0 PC 0x00420d00
int sgPolyPoolTestResultNPolygons(void) { return hit_work.n_hit; }
// XBOX 0x00026fc0 PC 0x00420d10
sgPolygon *sgPolyPoolTestResultPolygon(int idx) { return hit_work.hit_polygons[idx]; }

/* The PC program's copy of sgVector3Mul (PC 0x00420920) stands here, because the PC header has it as an inline function. On the Xbox it is an ordinary
   function of sg_vector.c. */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
