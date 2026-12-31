/* sh4/sys/geometry/collision/sf_maphit_moves.c: polygons that are not part of the map's own data because they move or come and go. */
#include "sf_collision.h"
#include "sg_utility.h"

#define MOVES_MAX 8
#define RAD_TO_DEG 57.295776f
#define DEG_TO_RAD 0.017453292f
static sgPolyPool moves_pool[MOVES_MAX];    /* n_polygons 0: free */

static __inline sgPolyPool *Pool(int n)
{
    if (n < 0) return 0;
    return &moves_pool[n];
}

// PC 0x005620e0
static int GetPool(void)
{
    int i;
    sgPolyPool *pool;

    for (i = 0; i < MOVES_MAX; i++) {
        pool = Pool(i);
        if (pool->n_polygons <= 0) return i;
    }
    return -1;
}

// PC 0x00562120
void sfMaphitMovesInit(void) { sgQzero(moves_pool, sizeof(moves_pool)); }

// PC 0x00562130
int sfMaphitMovesEntry(sgPolygon *polygons, int n_polygons)
{
    sgPolyPool *pool;
    int idx = GetPool();

    pool = Pool(idx);
    if (!pool) return -1;
    pool->n_polygons = n_polygons;
    pool->polygons_offset = (char *)polygons - (char *)pool;
    return idx;
}

// PC 0x00562160
void sfMaphitMovesRemove(int id)
{
    sgPolyPool *pool = Pool(id);
    if (pool) pool->n_polygons = 0;
}

// PC 0x00562180
void sfMaphitMovesRemoveAll(void)
{
    int i;
    for (i = 0; i < MOVES_MAX; i++) sfMaphitMovesRemove(i);
}

// PC 0x005621b0
void sfMaphitMovesTestSphere(sgSphere *ball)
{
    int i;
    sgPolyPool *pool;

    for (i = 0; i < MOVES_MAX; i++) {
        pool = Pool(i);
        if (pool->n_polygons > 0) sgPolyPoolTestSphere(pool, ball);
    }
}

// PC 0x005621f0
void sfMaphitMovesTestLine(sgLine *line)
{
    int i;
    sgPolyPool *pool;

    for (i = 0; i < MOVES_MAX; i++) {
        pool = Pool(i);
        if (pool->n_polygons > 0) sgPolyPoolTestLine(pool, line);
    }
}

// PC 0x00562230
void sfMaphitMovesTestFirstFrontHit(sgLine *line)
{
    int i;
    sgPolyPool *pool;

    for (i = 0; i < MOVES_MAX; i++) {
        pool = Pool(i);
        if (pool->n_polygons > 0) sgPolyPoolTestLineFirstFrontHit(pool, line);
    }
}

// PC 0x00562270
void sfMaphitMovesTestFirstBackHit(sgLine *line)
{
    int i;
    sgPolyPool *pool;

    for (i = 0; i < MOVES_MAX; i++) {
        pool = Pool(i);
        if (pool->n_polygons > 0) sgPolyPoolTestLineFirstBackHit(pool, line);
    }
}

// PC 0x005622b0
int sfMaphitMovesCreateCylinder(sgPolygon *pol, float *pos, float r, float h, float rot, int vertex, sfMaphitMaterialType material_type)
{
    int i;

    if (vertex == 0) return 0;
    for (i = 0; i < vertex; i++) {
        float v0, v1;
        /* each angle is brought into range in place, on one line as in the prototype: probably a macro stood there */
        v0 = DEG_TO_RAD * (360.0f * i / vertex - 180.0f + RAD_TO_DEG * rot); v0 = sgMathAngleRegulateF(v0);
        v1 = DEG_TO_RAD * (360.0f * (i + 1) / vertex - 180.0f + RAD_TO_DEG * rot); v1 = sgMathAngleRegulateF(v1);
        SG_POLYGON_TAG(pol).next_offset = 4;
        SG_POLYGON_LAST_TAG(pol).flags = 0;
        pol->vertex[0].node[0] = pol->vertex[1].node[0] = pos[0] + r * sgMathSinF(v0);
        pol->vertex[0].node[2] = pol->vertex[1].node[2] = pos[2] + r * sgMathCosF(v0);
        pol->vertex[2].node[0] = pol->vertex[3].node[0] = pos[0] + r * sgMathSinF(v1);
        pol->vertex[2].node[2] = pol->vertex[3].node[2] = pos[2] + r * sgMathCosF(v1);
        pol->vertex[3].node[1] = pol->vertex[0].node[1] = pos[1];
        pol->vertex[2].node[1] = pol->vertex[1].node[1] = pos[1] + h;
        sfMaphitPolygonSetMaterial(pol, material_type);
        pol = sgPolygonNext(pol);
    }
    r += 5.0f;
    for (i = 0; i < vertex; i++) {
        float v0, v1;
        v0 = DEG_TO_RAD * (360.0f * (i + 1) / vertex - 180.0f + RAD_TO_DEG * rot); v0 = sgMathAngleRegulateF(v0);
        v1 = DEG_TO_RAD * (360.0f * i / vertex - 180.0f + RAD_TO_DEG * rot); v1 = sgMathAngleRegulateF(v1);
        SG_POLYGON_TAG(pol).next_offset = 4;
        SG_POLYGON_LAST_TAG(pol).flags = 0;
        pol->vertex[0].node[0] = pol->vertex[1].node[0] = pos[0] + r * sgMathSinF(v0);
        pol->vertex[0].node[2] = pol->vertex[1].node[2] = pos[2] + r * sgMathCosF(v0);
        pol->vertex[2].node[0] = pol->vertex[3].node[0] = pos[0] + r * sgMathSinF(v1);
        pol->vertex[2].node[2] = pol->vertex[3].node[2] = pos[2] + r * sgMathCosF(v1);
        pol->vertex[3].node[1] = pol->vertex[0].node[1] = pos[1];
        pol->vertex[2].node[1] = pol->vertex[1].node[1] = pos[1] + h;
        sfMaphitPolygonSetMaterial(pol, material_type);
        pol = sgPolygonNext(pol);
    }
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
