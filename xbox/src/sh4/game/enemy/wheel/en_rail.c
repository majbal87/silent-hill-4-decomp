/* sh4/game/enemy/wheel/en_rail.c: the rails that the wheelchairs follow (en_wheel.c is the only one who asks). The rails of a scene are points on the
   floor, the junctions, joined by straight lines; they are in rail_data.c, and en_wheel.h explains their form. A junction goes by its number, from 1.
   The functions for one junction do not test whether the scene has rails at all: without them they would read from address 0. */
#include "sg_utility.h"
#include "en_wheel.h"

#define FLOAT_BIG 1.7014118e38f             /* greater than any distance */
#define NEAR_JUNCTIONS 10                   /* so many of the nearest junctions are looked at */

/* the junction after this one, or 0 */
static __inline EnemyRailJunction *next_junction(EnemyRailJunction *prj)
{
    int nofs = prj->next_offset;
    if (!nofs) return 0;
    return (EnemyRailJunction *)((u8 *)prj + nofs);
}

/* the first junction of the scene; 0: it has no rails */
// XBOX 0x000ccef0 PC 0x004c99c0
static EnemyRailJunction *get_data_base_address(void)
{
    EnemyRailData *prd;
    int n;

    switch (EnemyNowStage()) {
    case GAME_STAGE_HOSPITAL:
        prd = en_raildata_hs;
        break;
    case GAME_STAGE_BUILDING:
        prd = en_raildata_bd;
        break;
    case GAME_STAGE_SUBWAY:
    case GAME_STAGE_TEST:
        prd = en_raildata_test;
        break;
    default:
        return 0;
    }
    n = EnemyNowScene();
    while (prd->scene != n) {
        if (!prd->data) return 0;
        prd++;
    }
    return prd->data;
}

/* 0 gives the first junction, as 1 does */
static EnemyRailJunction *get_junction_address(EnemyRailJunction *prd, int junction)
{
    while (prd && --junction > 0) prd = next_junction(prd);
    return prd;
}

/* without the entry that ends the list */
static int get_all_junction_number(EnemyRailJunction *prj)
{
    int n;
    int nofs;

    if (!prj) return 0;
    n = 0;
    while ((nofs = prj->next_offset) != 0) {
        prj = (EnemyRailJunction *)((u8 *)prj + nofs);
        n++;
    }
    return n;
}

// XBOX 0x000ccf60 PC 0x004c9a30
void EnemyRailGetJunctionPosition(int junction, float *pos)
{
    EnemyRailJunction *prj;
    prj = get_junction_address(get_data_base_address(), junction);
    sgVectorClear(pos);
    pos[0] = itof(prj->x);
    pos[2] = itof(prj->z);
}

// XBOX 0x000ccfe0 PC 0x004c9a90
int EnemyRailGetJunctionBranchNumber(int junction)
{
    EnemyRailJunction *prj;
    int n;

    prj = get_junction_address(get_data_base_address(), junction);
    n = 0;
    while (prj->branch[n]) n++;
    return n;
}

// XBOX 0x000cd020 PC 0x004c9ad0
int EnemyRailGetJunctionBranch(int junction, int index)
{
    EnemyRailJunction *prj;
    prj = get_junction_address(get_data_base_address(), junction);
    return prj->branch[index];
}

// XBOX 0x000cd060 PC 0x004c9b10
float EnemyRailGetJunctionDirection(int junction, int index)
{
    EnemyRailJunction *prd;
    EnemyRailJunction *prj;
    EnemyRailJunction *prj2;

    prd = get_data_base_address();
    prj = get_junction_address(prd, junction);
    prj2 = get_junction_address(prd, prj->branch[index]);
    return sgMathAtan2F(itof(prj2->x - prj->x), itof(prj2->z - prj->z));
}

/* Seen from above: where the ray from `point` in `direction` (a vector) cuts the line between the two edges, its ends. `intersection` gets that place,
   or one of the two edges if the ray misses the line; it may be 0. Returns how far the line is from `point`, below 0 if the ray misses it. */
// XBOX 0x000cd110 PC 0x004c9ba0
static float calc_intersection_line_xz(float *intersection, float *line_edge1, float *line_edge2, float *point, float *direction)
{
    float lx, lz, lx2, lz2;                 /* the edges */
    float ldx, ldz;                         /* from the first to the second */
    float px, pz, pdx, pdz;
    float plx, plz;                         /* from the first edge to the point */
    float r, c, d;
    float ldr;
    float cx, cz;
    int f;                                  /* 1: the ray misses the line */

    lx = line_edge1[0];
    lz = line_edge1[2];
    lx2 = line_edge2[0];
    lz2 = line_edge2[2];
    px = point[0];
    pz = point[2];
    ldx = lx2 - lx;
    ldz = lz2 - lz;
    plx = px - lx;
    plz = pz - lz;
    ldr = sgSquareSum2(ldx, ldz);
    if (ldr < EPSILON) {
        if (intersection) {
            sgVectorClear(intersection);
            r = point[1];
            intersection[0] = lx;
            intersection[2] = lz;
            intersection[1] = r;
        }
        d = -sgMathSqrtF(sgSquareSum2(plx, plz));
        return d;
    }
    ldr = 1.0f / ldr;
    pdx = direction[0];
    pdz = direction[2];
    c = (plx * ldx + plz * ldz) * ldr;
    f = 0;
    d = ldx * pdz - ldz * pdx;
    if (sgMathAbsF(d) < EPSILON) {          /* they are parallel */
        if (c < 0.5f) {
            cx = lx;
            cz = lz;
        } else {
            cx = lx2;
            cz = lz2;
        }
        f = 1;
    } else {
        r = (ldz * plx - ldx * plz) / d;
        if (r >= 0.0f) {
            pdx *= r;
            pdz *= r;
            cx = px + pdx;
            cz = pz + pdz;
            pdx = cx - lx;
            pdz = cz - lz;
            d = (pdx * ldx + pdz * ldz) * ldr;
            if (d < 0.0f) {
                cx = lx;
                cz = lz;
                f = 1;
            } else if (d > 1.0f) {
                cx = lx2;
                cz = lz2;
                f = 1;
            }
        } else {
            if (c < 0.5f) {
                cx = lx;
                cz = lz;
            } else {
                cx = lx2;
                cz = lz2;
            }
            f = 1;
        }
    }
    if (intersection) {
        sgVectorClear(intersection);
        r = point[1];
        intersection[0] = cx;
        intersection[2] = cz;
        intersection[1] = r;
    }
    c = sgMathClampF(c, 0.0f, 1.0f);
    ldx *= c;
    ldz *= c;
    cx = lx + ldx;
    cz = lz + ldz;
    d = sgMathSqrtF(sgSquareSum2(cx - px, cz - pz));
    if (f) d = -d;
    return d;
}

/* Finds the rail that is nearest to pos. point gets its nearest place (with a height of 0), junction[0] and [1] the numbers of its two ends. Returns
   the direction from [1] to [0]. For the rail from 4 to 2 of the building [1] is 0 (see rail_data.c).
   If the scene has no rails it returns 0, and point and junction stay as they were. BUG (original): then the working space is not given back. That
   does no harm: EnemySystemPrepare takes back all of it before the next enemy moves, and every scene in which a chair rolls has rails. */
// XBOX 0x000cd480 PC 0x004c9e60
float EnemyRailGetNearPoint(float *point, int *junction, float *pos)
{
    sgQsortEasyData *base_data;
    sgQsortEasyData *pd;
    EnemyRailJunction *prd;
    EnemyRailJunction *prj;
    EnemyRailJunction *prj2;
    EnemyRailJunction *tp;
    float *tpos;
    float *ipos;
    float *jpos1;
    float *jpos2;
    float *jposb;
    int i;
    int j;
    int n;
    int m;
    float d;
    float dm;
    float rot;

    tpos = EnemyScratchAllocate(5);
    ipos = tpos + 4;
    jpos1 = tpos + 8;
    jpos2 = tpos + 12;
    jposb = tpos + 16;
    sgVectorCopy(tpos, pos);
    prd = get_data_base_address();
    n = get_all_junction_number(prd);
    if (!n) return 0.0f;

    /* the junctions, the nearest first */
    base_data = sgMalloc(0, n * sizeof(sgQsortEasyData));
    prj = prd;
    pd = base_data;
    for (i = 0; i < n; i++) {
        pd->fvalue = sgSquareSum2(tpos[0] - itof(prj->x), tpos[2] - itof(prj->z));
        pd->data = prj;
        prj = next_junction(prj);
        pd++;
    }
    sgQsortEasy(base_data, n);
    if (n > NEAR_JUNCTIONS) n = NEAR_JUNCTIONS;

    /* the nearest of the rails that begin at them; each comes twice if both its ends are among them */
    sgVectorClear(jpos1);
    sgVectorClear(jpos2);
    dm = FLOAT_BIG;
    pd = base_data;
    for (i = 0; i < n; i++, pd++) {
        prj = pd->data;
        jpos1[0] = itof(prj->x);
        jpos1[2] = itof(prj->z);
        j = 0;
        while ((m = prj->branch[j++]) != 0) {
            prj2 = get_junction_address(prd, m);
            jpos2[0] = itof(prj2->x);
            jpos2[2] = itof(prj2->z);
            d = EnemyCalcIntersectionLineAndPerpendicular(ipos, jpos1, jpos2, pos);
            if (d < dm) {
                dm = d;
                sgVectorCopy(point, ipos);
                sgVectorCopy(jposb, jpos2);
                junction[0] = m;
                tp = prj;
            }
        }
    }

    /* the rail begins at tp: which number is that? */
    prj = get_junction_address(prd, junction[0]);
    j = 0;
    while ((m = prj->branch[j++]) != 0) {
        if (get_junction_address(prd, m) == tp) break;
    }
    junction[1] = m;
    sgVector3Sub(jposb, jposb, point);
    rot = sgMathAtanV(jposb);
    sgFree(0, base_data);
    EnemyScratchFree(5);
    return rot;
}

/* The same for a chair that rolls in `direction`. The nearest rail that lies ahead comes first, and point gets the place where the chair will meet it.
   If none lies ahead: the nearest one, and one of its ends. Of the two directions of the rail it chooses the one that is nearer to `direction`.
   BUG (original): as above. */
// XBOX 0x000cd7f0 PC 0x004ca2a0
float EnemyRailGetNearPointWithDirection(float *point, int *junction, float *pos, float direction)
{
    sgQsortEasyData *base_data;
    sgQsortEasyData *pd;
    EnemyRailJunction *prd;
    EnemyRailJunction *prj;
    EnemyRailJunction *prj2;
    EnemyRailJunction *tp;
    float *tpos;
    float *ipos;
    float *jpos1;
    float *jpos2;
    float *jposb;
    float *dirv;
    int i;
    int j;
    int n;
    int m;
    int f;                                  /* 1: a rail that lies ahead has been found */
    float d;
    float dm;
    float rot;

    tpos = EnemyScratchAllocate(6);
    ipos = tpos + 4;
    jpos1 = tpos + 8;
    jpos2 = tpos + 12;
    jposb = tpos + 16;
    dirv = tpos + 20;
    sgVectorCopy(tpos, pos);
    sgVu0SinCos(dirv, direction);
    prd = get_data_base_address();
    n = get_all_junction_number(prd);
    if (!n) return 0.0f;

    /* the junctions, the nearest first */
    base_data = sgMalloc(0, n * sizeof(sgQsortEasyData));
    prj = prd;
    pd = base_data;
    for (i = 0; i < n; i++) {
        pd->fvalue = sgSquareSum2(tpos[0] - itof(prj->x), tpos[2] - itof(prj->z));
        pd->data = prj;
        prj = next_junction(prj);
        pd++;
    }
    sgQsortEasy(base_data, n);
    if (n > NEAR_JUNCTIONS) n = NEAR_JUNCTIONS;

    /* the nearest of the rails that begin at them. As soon as one lies ahead (d is not below 0), only such ones count */
    sgVectorClear(jpos1);
    sgVectorClear(jpos2);
    dm = FLOAT_BIG;
    pd = base_data;
    f = 0;
    for (i = 0; i < n; i++, pd++) {
        prj = pd->data;
        jpos1[0] = itof(prj->x);
        jpos1[2] = itof(prj->z);
        j = 0;
        while ((m = prj->branch[j++]) != 0) {
            prj2 = get_junction_address(prd, m);
            jpos2[0] = itof(prj2->x);
            jpos2[2] = itof(prj2->z);
            d = calc_intersection_line_xz(ipos, jpos1, jpos2, pos, dirv);
            if (!f) {
                if (d >= 0.0f) {
                    f = 1;
                    dm = FLOAT_BIG;
                } else {
                    d = -d;
                }
            } else if (d < 0.0f) {
                continue;
            }
            if (d < dm) {
                dm = d;
                sgVectorCopy(point, ipos);
                sgVectorCopy(jposb, jpos2);
                junction[0] = m;
                tp = prj;
            }
        }
    }

    prj = get_junction_address(prd, junction[0]);
    j = 0;
    while ((m = prj->branch[j++]) != 0) {
        if (get_junction_address(prd, m) == tp) break;
    }
    junction[1] = m;
    sgVector3Sub(jposb, jposb, point);
    rot = sgMathAtanV(jposb);
    sgFree(0, base_data);
    EnemyScratchFree(6);

    if (sgMathAbsF(sgMathAngleRegulateF(rot - direction)) > RAD(90)) {      /* the other way round */
        junction[1] = junction[0];
        junction[0] = m;
        rot = sgMathAngleRegulateF(rot + RAD(180));
    }
    return rot;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
