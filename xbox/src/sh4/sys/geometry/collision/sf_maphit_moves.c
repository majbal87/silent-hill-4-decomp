/* sh4/sys/geometry/collision/sf_maphit_moves.c: polygons that are not part of the map's own data because they move or come and go. */
#include "sf_collision.h"
#include "sg_utility.h"
/* XBOX: not optimized, as all six files of this folder (sf_cld.c says how that is known) */
#pragma optimize("", off)

#define MOVES_MAX 8
#define RAD_TO_DEG 57.295776f
#define DEG_TO_RAD 0.017453292f
static sgPolyPool moves_pool[MOVES_MAX];    /* n_polygons 0: free */

// XBOX 0x0015dd00
static sgPolyPool *Pool(int n)
{
    sgPolyPool *pool;

    if (n < 0) return 0;
    pool = &moves_pool[n];
    return pool;
}

// XBOX 0x0015dd30 PC 0x005620e0
static int GetPool(void)
{
    int i;
    sgPolyPool *pool;

    for (i = 0; i < MOVES_MAX; i++) {
        pool = Pool(i);
        if (sgPolyPoolNPolygons(pool) <= 0) return i;
    }
    return -1;
}

// XBOX 0x0015dd80 PC 0x00562120
void sfMaphitMovesInit(void) { sgQzero(moves_pool, sizeof(moves_pool)); }

// XBOX 0x0015dda0 PC 0x00562130
int sfMaphitMovesEntry(sgPolygon *polygons, int n_polygons)
{
    sgPolyPool *pool;
    int idx = GetPool();

    pool = Pool(idx);
    if (!pool) return -1;
    sgPolyPoolSetPolygons(pool, n_polygons, polygons);
    return idx;
}

// XBOX 0x0015ddf0 PC 0x00562160
void sfMaphitMovesRemove(int id)
{
    sgPolyPool *pool = Pool(id);

    if (!pool) return;
    /* Two calls of the function at 0x24080, which writes its second argument to the place its first points to. Two functions of the header
       may have stood here that came out alike; the second call changes nothing. */
    sgPolyPoolSetNPolygons(pool, 0);
    sgPolyPoolSetNPolygons(pool, 0);
}

// XBOX 0x0015de30 PC 0x00562180
void sfMaphitMovesRemoveAll(void)
{
    int i;

    for (i = 0; i < MOVES_MAX; i++) sfMaphitMovesRemove(i);
}

// XBOX 0x0015de60 PC 0x005621b0
void sfMaphitMovesTestSphere(sgSphere *ball)
{
    int i;
    sgPolyPool *pool;

    for (i = 0; i < MOVES_MAX; i++) {
        pool = Pool(i);
        if (sgPolyPoolNPolygons(pool) <= 0) continue;
        sgPolyPoolTestSphere(pool, ball);
    }
}

// XBOX 0x0015dec0 PC 0x005621f0
void sfMaphitMovesTestLine(sgLine *line)
{
    int i;
    sgPolyPool *pool;

    for (i = 0; i < MOVES_MAX; i++) {
        pool = Pool(i);
        if (sgPolyPoolNPolygons(pool) <= 0) continue;
        sgPolyPoolTestLine(pool, line);
    }
}

// XBOX 0x0015df20 PC 0x00562230
void sfMaphitMovesTestFirstFrontHit(sgLine *line)
{
    int i;
    sgPolyPool *pool;

    for (i = 0; i < MOVES_MAX; i++) {
        pool = Pool(i);
        if (sgPolyPoolNPolygons(pool) <= 0) continue;
        sgPolyPoolTestLineFirstFrontHit(pool, line);
    }
}

// XBOX 0x0015df80 PC 0x00562270
void sfMaphitMovesTestFirstBackHit(sgLine *line)
{
    int i;
    sgPolyPool *pool;

    for (i = 0; i < MOVES_MAX; i++) {
        pool = Pool(i);
        if (sgPolyPoolNPolygons(pool) <= 0) continue;
        sgPolyPoolTestLineFirstBackHit(pool, line);
    }
}

// XBOX 0x0015dfe0 PC 0x005622b0
int sfMaphitMovesCreateCylinder(sgPolygon *pol, float *pos, float r, float h, float rot, int vertex, sfMaphitMaterialType material_type)
{
    int i;

    if (vertex == 0) return 0;
    for (i = 0; i < vertex; i++) {
        float v0, v1;

        v0 = sgMathAngleRegulateF((360.0f * i / vertex - 180.0f + rot * RAD_TO_DEG) * DEG_TO_RAD);
        v1 = sgMathAngleRegulateF((360.0f * (i + 1) / vertex - 180.0f + rot * RAD_TO_DEG) * DEG_TO_RAD);
        sgPolygonSetNVertices(pol, 4);
        sgPolygonCorner(pol, 0)->node[0] = sgPolygonCorner(pol, 1)->node[0] = sgMathSinF(v0) * r + pos[0];
        sgPolygonCorner(pol, 0)->node[2] = sgPolygonCorner(pol, 1)->node[2] = sgMathCosF(v0) * r + pos[2];
        sgPolygonCorner(pol, 2)->node[0] = sgPolygonCorner(pol, 3)->node[0] = sgMathSinF(v1) * r + pos[0];
        sgPolygonCorner(pol, 2)->node[2] = sgPolygonCorner(pol, 3)->node[2] = sgMathCosF(v1) * r + pos[2];
        sgPolygonCorner(pol, 3)->node[1] = sgPolygonCorner(pol, 0)->node[1] = pos[1];
        sgPolygonCorner(pol, 2)->node[1] = sgPolygonCorner(pol, 1)->node[1] = pos[1] + h;
        sfMaphitPolygonSetMaterial(pol, material_type);
        pol = sgPolygonNext(pol);
    }
    r += 5.0f;
    for (i = 0; i < vertex; i++) {
        float v0, v1;

        v0 = sgMathAngleRegulateF((360.0f * (i + 1) / vertex - 180.0f + rot * RAD_TO_DEG) * DEG_TO_RAD);
        v1 = sgMathAngleRegulateF((360.0f * i / vertex - 180.0f + rot * RAD_TO_DEG) * DEG_TO_RAD);
        sgPolygonSetNVertices(pol, 4);
        sgPolygonCorner(pol, 0)->node[0] = sgPolygonCorner(pol, 1)->node[0] = sgMathSinF(v0) * r + pos[0];
        sgPolygonCorner(pol, 0)->node[2] = sgPolygonCorner(pol, 1)->node[2] = sgMathCosF(v0) * r + pos[2];
        sgPolygonCorner(pol, 2)->node[0] = sgPolygonCorner(pol, 3)->node[0] = sgMathSinF(v1) * r + pos[0];
        sgPolygonCorner(pol, 2)->node[2] = sgPolygonCorner(pol, 3)->node[2] = sgMathCosF(v1) * r + pos[2];
        sgPolygonCorner(pol, 3)->node[1] = sgPolygonCorner(pol, 0)->node[1] = pos[1];
        sgPolygonCorner(pol, 2)->node[1] = sgPolygonCorner(pol, 1)->node[1] = pos[1] + h;
        sfMaphitPolygonSetMaterial(pol, material_type);
        pol = sgPolygonNext(pol);
    }
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
