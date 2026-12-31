/* sh4/sys/geometry/collision/sf_maphit_sp.c: keeps a ball out of the map's walls. A character is a ball here: the caller puts one round him,
   lets a function of this file move its center, and takes his new place from it.

   sfMaphitSphereSlipOffFromLastPosition is the one that moves Henry and Eileen along walls. It knows where the ball came from. The three
   SlipOff functions know only where the ball is now; Eileen uses the second. sfMaphitSphereSlipOff and sfMaphitSphereStopFromLastPosition are
   called only by the developers' test enemy (enemy/debug/en_sample.c). sfMaphitCutLineWithSpec is about lines: Henry's
   shots, and Eileen's look at the ground before her.

   Three of the functions use one trick: a plane moved outward by the ball's radius (abcd[3] -= r) is where the ball's center is when the ball
   touches the wall. So the center can be tested like a point.
   MATCH: `__declspec(align(16))` in front of plain pointers is needed. */
#include "sf_collision.h"

/* like sgSideOf, but coarser: up to 0.001 away counts as on the plane */
static __inline sgSide SideOf(float len)
{
    if (len < -0.001f) return NEGATIVE;
    if (len > 0.001f) return POSITIVE;
    return ZERO;
}

/* Where the line meets the plane. Returns 0 if both ends are on the same side. Unlike sgLineIntersectPlane it also has an answer for a line that
   begins on the plane: the start if the line leads behind the plane, otherwise the end. */
// PC 0x00562550
static int LineIntersectPlane(sgLine *line, sgPlane *plane, float *point)
{
    float len_s = sgPlaneDistance(plane, line->start), len_e;
    sgSide s = SideOf(len_s), e;

    len_e = sgPlaneDistance(plane, line->end);
    e = SideOf(len_e);
    if (s == e) return 0;

    if (s == ZERO) {
        if (e < ZERO) sgVectorCopy(point, line->start);
        else sgVectorCopy(point, line->end);
        return 1;
    }
    if (e == ZERO) {
        sgVectorCopy(point, line->end);
        return 1;
    }
    sgVector3Lerp(point, line->start, line->end, len_s / (len_s - len_e));
    return 1;
}

/* Pushes the ball straight away from the nearest point of each polygon it is in. Returns the last polygon that pushed it, or 0. */
// PC 0x00562690
static sgPolygon *SolveByPlanesEdge(sgSphere *ball, int n_polys)
{
    int i;
    float *p = ball->center;
    float r;
    sgVec4 v;
    sgPolygon *poly;
    int last_solved = -1;

    for (i = 0; i < n_polys; i++) {
        float to_hit;
        __declspec(align(16)) sgPlane plane;

        poly = sfMaphitTestResultPolygon(i);
        to_hit = sgPolygonNearestPoint(poly, p, v);
        r = ball->radius;
        if (to_hit >= r) continue;

        r = r - to_hit + 0.002f;
        sgPolygonGetPlane(poly, &plane);
        if (to_hit < -0.001f || to_hit > 0.001f) {
            sgVector3Sub(v, p, v);
            sgVector3Normalize(v, v);
        } else {                                             /* the center lies on the polygon: along its normal */
            sgVectorCopy(v, plane.abcd);
        }
        sgVector3Scale(v, v, r);
        sgVector3Add(p, p, v);
        last_solved = i;
    }
    if (last_solved >= 0) return sfMaphitTestResultPolygon(last_solved);
    return 0;
}

/* Pushes the ball back against dir (length 1) until it only just touches the edges where two of the polygons' planes meet. Returns the first
   polygon of the last such pair, or 0. */
// PC 0x005627f0
static sgPolygon *SolveByPlanesEdge2(sgSphere *ball, int n_polys, float *dir)
{
    int i, j;
    __declspec(align(16)) sgPlane planes[16];
    float r;
    sgVec4 v;
    sgPolygon *poly;
    __declspec(align(16)) sgLine line;
    int last_solved = -1;

    if (n_polys > 16) n_polys = 16;
    for (i = 0; i < n_polys; i++) {
        poly = sfMaphitTestResultPolygon(i);
        sgPolygonGetPlane(poly, &planes[i]);
    }

    r = ball->radius;
    for (i = 0; i < n_polys; i++) {
        sgPlane *pa = &planes[i], *pb;
        for (j = i + 1; j < n_polys; j++) {
            float to_edge;
            sgVec4 near_p, to_near_p;
            float b, c, d;

            pb = &planes[j];
            if (!sgPlaneIntersectPlane(pa, pb, &line)) continue;
            to_edge = sgPointToInfiniteLineNearestPoint(ball->center, &line, near_p);
            if (to_edge >= r) continue;

            /* how far back along dir is the edge just r away from the center? d*d + b*d + c = 0 */
            sgVector3Sub(to_near_p, near_p, ball->center);
            b = sgVector3Dot(to_near_p, dir);
            b = 2.0f * b;
            c = sgVector3Dot(to_near_p, to_near_p) - r * r;
            d = (-b + sgMathSqrtF(b * b - 4.0f * c)) * 0.5f;
            sgVector3Scale(v, dir, d * 1.01f);
            sgVector3Sub(ball->center, ball->center, v);
            last_solved = i;
        }
    }
    if (last_solved >= 0) return sfMaphitTestResultPolygon(last_solved);
    return 0;
}

/* Pushes the ball out of the plane of each polygon it touches, one after the other and always to the front: also a ball whose center is behind
   the wall, by less than its radius. */
// PC 0x005629f0
void sfMaphitSphereSlipOff(sgSphere *ball)
{
    int i;
    float r, d;
    int n_polys;
    sgPolygon *poly;

    n_polys = sfMaphitTestSphere(ball);
    if (!n_polys) return;

    r = ball->radius;
    for (i = 0; i < n_polys; i++) {
        __declspec(align(16)) sgPlane plane;
        sgVec4 v;

        poly = sfMaphitTestResultPolygon(i);
        sgPolygonGetPlane(poly, &plane);
        d = sgPlaneDistance(&plane, ball->center);
        if (sgMathAbsF(d) > r) continue;
        sgVector3Scale(v, plane.abcd, r - d);
        sgVector3Add(ball->center, ball->center, v);
    }
}

typedef struct HogePlane {                                   /* a polygon and how far the ball is from it; "hoge" is the Japanese "foo" */
    sgPlane plane;                                           /* 00  moved outward by the ball's radius */
    sgPolygon *poly;                                         /* 10 */
    float dn;                                                /* 14  distance of the ball's center from that plane: below 0 when the ball is in it */
    struct HogePlane *next;                                  /* 18 */
    struct HogePlane *prev;                                  /* 1c */
} HogePlane;

/* like SlipOff, but beginning with the polygon the ball is least deep in, and testing again before each push */
// PC 0x00562ac0
void sfMaphitSphereSlipOff2(sgSphere *ball)
{
    int i;
    float r, d;
    float *p;
    sgVec4 v;
    __declspec(align(16)) sgPlane *plane;
    __declspec(align(16)) sgPolygon *poly;
    int n_polys;
    __declspec(align(16)) HogePlane hoge_plane[32];
    __declspec(align(16)) HogePlane hplane_top;
    HogePlane *hplane;

    n_polys = sfMaphitTestSphere(ball);
    if (!n_polys) return;
    if (n_polys > 32) n_polys = 32;

    /* a ring of the polygons, sorted by dn from hplane_top on: the deepest first */
    r = ball->radius;
    p = ball->center;
    hplane_top.next = hplane_top.prev = &hplane_top;
    hplane_top.dn = 0.0f;
    for (i = 0; i < n_polys; i++) {
        int j;
        HogePlane *h_top;

        hplane = &hoge_plane[i];
        plane = &hplane->plane;
        poly = sfMaphitTestResultPolygon(i);
        sgPolygonGetPlane(poly, plane);
        plane->abcd[3] = plane->abcd[3] - r;
        d = sgPlaneDistance(plane, p);
        hplane->dn = d;
        hplane->poly = poly;
        h_top = hplane_top.next;
        for (j = 0; j < i; j++) {
            if (hplane->dn < h_top->dn) break;
            h_top = h_top->next;
        }
        hplane->next = h_top;
        hplane->prev = h_top->prev;
        h_top->prev->next = hplane;
        h_top->prev = hplane;
    }

    /* pushed out of them from the other end */
    hplane = hplane_top.prev;
    for (i = 0; i < n_polys; i++) {
        poly = hplane->poly;
        if (sgPolygonCollideSphere(poly, ball)) {
            plane = &hplane->plane;
            d = -sgPlaneDistance(plane, p);
            sgVector3Scale(v, plane->abcd, d);
            sgVector3Add(p, p, v);
        }
        hplane = hplane->prev;
    }
}

/* If the ball touches several polygons, SolveByPlanesEdge comes first. What it touches then pushes it out as in SlipOff. Returns the last polygon
   that pushed it, or 0. */
// PC 0x00562c90
sgPolygon *sfMaphitSphereSlipOff3(sgSphere *ball)
{
    int i;
    float r, d;
    __declspec(align(16)) sgPolygon *poly, *last_poly = 0;
    int n_polys;

    n_polys = sfMaphitTestSphere(ball);
    if (!n_polys) return 0;
    if (n_polys > 1) {
        poly = SolveByPlanesEdge(ball, n_polys);
        if (poly) {
            n_polys = sfMaphitTestSphere(ball);
            if (!n_polys) return poly;
        }
    }

    r = ball->radius;
    for (i = 0; i < n_polys; i++) {
        __declspec(align(16)) sgPlane plane;
        sgVec4 v;

        poly = sfMaphitTestResultPolygon(i);
        sgPolygonGetPlane(poly, &plane);
        d = sgPlaneDistance(&plane, ball->center);
        if (sgMathAbsF(d) > r) continue;
        sgVector3Scale(v, plane.abcd, r - d);
        sgVector3Add(ball->center, ball->center, v);
        last_poly = poly;
    }
    return last_poly;
}

/* Stops the ball at the first wall on its way from `last`; it does not slide. Returns that wall, or 0. */
// PC 0x00562db0
sgPolygon *sfMaphitSphereStopFromLastPosition(sgSphere *ball, float *last)
{
    int i;
    float r;
    sgVec4 dir, v;
    __declspec(align(16)) sgPlane plane;
    sgPolygon *poly, *nearest_poly = 0;
    __declspec(align(16)) sgLine line;
    int n_polys;

    sgVector3Sub(dir, ball->center, last);
    if (sgVector3Length(dir) < 0.001f) return sfMaphitSphereSlipOff3(ball);
    sgVector3Normalize(dir, dir);
    r = ball->radius;
    n_polys = sfMaphitTestSphere(ball);
    if (!n_polys) return 0;

    /* the way, begun 0.1 earlier; each wall that it meets cuts it shorter, so the last one found is the first on the way */
    sgVector3Sub(v, ball->center, last);
    sgVector3Normalize(v, v);
    sgVector3Scale(v, v, 0.1f);
    sgVector3Sub(line.start, last, v);
    sgVectorCopy(line.end, ball->center);
    for (i = 0; i < n_polys; i++) {
        poly = sfMaphitTestResultPolygon(i);
        sgPolygonGetPlane(poly, &plane);
        plane.abcd[3] -= r;
        if (LineIntersectPlane(&line, &plane, line.end)) nearest_poly = poly;
    }

    if (!nearest_poly) {
        nearest_poly = SolveByPlanesEdge2(ball, n_polys, dir);
        if (nearest_poly) return nearest_poly;
    }
    sgVectorCopy(ball->center, line.end);
    return nearest_poly;
}

/* Follows the way from `last` to the wall that stops the ball first, then lets it slide along that wall, as far as the other walls allow and no
   further than it had moved. Returns a wall that was in the way, or 0. */
// PC 0x00562f90
sgPolygon *sfMaphitSphereSlipOffFromLastPosition(sgSphere *ball, float *last)
{
    int i;
    float ball_r, d, r;
    float *p = ball->center;
    sgVec4 v;
    __declspec(align(16)) sgPlane plane, nearest_plane;
    sgPolygon *poly, *nearest_poly = 0;
    __declspec(align(16)) sgLine line;
    int n_polys;
    __declspec(align(16)) sgSphere check_ball;
    sgVec4 entry_pos;
    sgSide result;
    sgVec4 near_p;

    sgVector3Sub(v, p, last);
    if (sgVector3Length(v) < 0.001f) return sfMaphitSphereSlipOff3(ball);

    /* do not let the center jump through a wall */
    sgVectorCopy(line.start, last);
    sgVectorCopy(line.end, p);
    if (sfMaphitHybTestLineFrontHitPlane(&line, &plane)) {
        LineIntersectPlane(&line, &plane, line.end);
        sgVectorCopy(p, line.end);
    }

    ball_r = ball->radius;
    n_polys = sfMaphitTestSphere(ball);
    if (!n_polys) return 0;
    sgVectorCopy(entry_pos, p);

    /* The wall that stops the ball first: each wall cuts the line shorter, so it is the last one found. */
    sgVectorCopy(line.start, last);
    sgVectorCopy(line.end, p);
    for (i = 0; i < n_polys; i++) {
        poly = sfMaphitTestResultPolygon(i);
        sgPolygonGetPlane(poly, &plane);
        plane.abcd[3] -= ball_r;
        if (LineIntersectPlane(&line, &plane, line.end)) nearest_poly = poly;
    }
    if (!nearest_poly) {
        nearest_poly = SolveByPlanesEdge(ball, n_polys);
        if (nearest_poly) goto solved;
        nearest_poly = sfMaphitTestResultPolygon(0);
    }

    sgPolygonGetPlane(nearest_poly, &nearest_plane);
    nearest_plane.abcd[3] -= ball_r;
    result = SideOf(sgPlaneDistance(&nearest_plane, line.start));
    if (result == ZERO) {
        /* it began touching the wall: start a little away from it and look again */
        sgPolygonNearestPoint(nearest_poly, line.start, near_p);
        sgVector3Sub(v, line.start, near_p);
        sgVector3Normalize(v, v);
        sgVector3Scale(v, v, 0.002f);
        sgVector3Add(line.start, last, v);
        sgVectorCopy(line.end, p);
        for (i = 0; i < n_polys; i++) {
            poly = sfMaphitTestResultPolygon(i);
            sgPolygonGetPlane(poly, &plane);
            plane.abcd[3] -= ball_r;
            if (LineIntersectPlane(&line, &plane, line.end)) nearest_poly = poly;
        }
        sgPolygonGetPlane(nearest_poly, &nearest_plane);
        nearest_plane.abcd[3] -= ball_r;
    }

    /* Slide: the new goal is where it wanted to go, moved straight back to the wall. The other walls cut the way from line.start to there
       shorter, but for those at a right angle to the first (dot product 0), which are left to the test at the end. */
    sgVectorCopy(line.end, p);
    d = -sgPlaneDistance(&nearest_plane, line.end);
    sgVector3Scale(v, nearest_plane.abcd, d);
    sgVector3Add(line.end, p, v);
    for (i = 0; i < n_polys; i++) {
        poly = sfMaphitTestResultPolygon(i);
        if (poly == nearest_poly) continue;
        sgPolygonGetPlane(poly, &plane);
        if (SideOf(sgVector3Dot(nearest_plane.abcd, plane.abcd)) != ZERO) {
            plane.abcd[3] -= ball_r;
            LineIntersectPlane(&line, &plane, line.end);
        }
    }
    sgVectorCopy(p, line.end);

solved:
    /* no further from `last` than it wanted to go */
    sgVector3Sub(v, p, last);
    r = sgVector3Length(v);
    sgVector3Sub(v, entry_pos, last);
    d = sgVector3Length(v);
    if (r > d) {
        sgVector3Normalize(v, v);
        sgVector3Scale(v, v, d);
        sgVector3Add(p, last, v);
    }

    /* Still in a wall? A smaller ball is asked, so up to 0.3 of the radius may stay in it. */
    check_ball.radius = ball_r * 0.7f;
    sgVectorCopy(check_ball.center, p);
    n_polys = sfMaphitTestSphere(&check_ball);
    if (n_polys) {
        /* STAND-IN (docs/stand-ins.md): nobody uses this r, but the bytes need the line. */
        r = sgVector3Dot(v, v);
        nearest_poly = sfMaphitSphereSlipOff3(ball);
    }
    return nearest_poly;
}

/* Cuts a line, such as a shot, at the first wall that stops it. A wall marked MH_SPEC_PERMEATE stops it only with the chance cut_rate (1: always); one
   with a higher mark never does. Returns the polygon that stopped it, or 0. `result` and `line` may be the same. */
// PC 0x005635f0
sgPolygon *sfMaphitCutLineWithSpec(sgLine *result, sgLine *line, float cut_rate)
{
    __declspec(align(16)) sgLine search_line;
    sfMaphitSpecType spec;
    __declspec(align(16)) sgPlane plane;
    sgPolygon *poly;
    sgVec4 v;
    float r;

    sgVectorCopy(search_line.start, line->start);
    sgVectorCopy(search_line.end, line->end);
    sgVectorCopy(result->start, line->start);
    sgVectorCopy(result->end, line->end);
    if (cut_rate >= 1.0f) cut_rate = 2.0f;

    for (;;) {
        poly = sfMaphitHybTestLineFrontHit(&search_line);
        if (!poly) break;

        spec = sfMaphitPolygonSpec(poly);
        if (spec == MH_SPEC_PERMEATE) {
            r = sgMathRandF();
            if (r < cut_rate) spec = MH_SPEC_NORMAL;
        }
        sgPolygonGetPlane(poly, &plane);
        sgLineIntersectPlane(&search_line, &plane, search_line.start);
        if (spec == MH_SPEC_NORMAL) {
            sgVectorCopy(result->end, search_line.start);
            break;
        }

        /* it goes through: look on from 1 cm behind */
        sgVector3Sub(v, search_line.end, search_line.start);
        sgVector3Normalize(v, v);
        sgVector3Scale(v, v, METER(0.01f));
        sgVector3Add(search_line.start, search_line.start, v);
    }
    return poly;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
