/* sglib/intersect/sg_polygon.c: single polygons and runs of them, against lines, balls and points. The map's walls and floors are such polygons.

   The two functions for a run (sgPolygonsCollide...) do not return what they find: they call hit_callback for each polygon that is hit.
   sg_polypool.c sets that function and keeps the list. All tests take a polygon to be flat and convex; its plane comes from its first three
   corners. How a polygon lies in memory: sg_intersect.h. */
#include "sg_intersect.h"
#include <stdio.h>

static sgPolygonCallback hit_callback = 0;      /* called for every polygon that is hit; what it returns is not looked at */

/* The plane of the polygon. If its last corner is marked SG_POLYGON_REVERSE, the normal points the other way; the line that is printed then is left
   over from the developers' tests. */
// XBOX 0x00025920 PC 0x0041f360
void sgPolygonGetPlane(sgPolygon *poly, sgPlane *plane)
{

    sgVec4 tv0, tv1, v;

    sgVectorSub(tv0, poly->vertex[0].node, poly->vertex[1].node);
    sgVectorSub(tv1, poly->vertex[2].node, poly->vertex[1].node);
    if (poly->vertex[SG_POLYGON_TAG(poly).next_offset - 1].data[3].flags & SG_POLYGON_REVERSE) {
        printf("reverse found\n");
        sgVector3Cross(v, tv0, tv1);
    } else {
        sgVector3Cross(v, tv1, tv0);
    }
    sgVector3Normalize(plane->abcd, v);
    sgVectorMul(v, plane->abcd, poly->vertex[0].node);
    plane->abcd[3] = -v[0] - v[1] - v[2];
}

/* Does the line hit the polygon? It is cut into triangles that all begin at corner 0. Returns 1 at the first one that is hit; point, if it is not
   0, gets the place. */
// XBOX 0x000259e0 PC 0x0041f4a0
int sgPolygonIntersectLine(sgPolygon *poly, sgLine *line, float *point)
{
    int j, n_vertices;

    if (SG_POLYGON_TAG(poly).flags & SG_POLYGON_TRIANGLE) n_vertices = 3; else n_vertices = SG_POLYGON_TAG(poly).next_offset;
    for (j = 1; j < n_vertices - 1; j++) {
        sgTriangle pol;
        sgVectorCopy(pol.p0, poly->vertex[0].node);
        sgVectorCopy(pol.p1, poly->vertex[j].node);
        sgVectorCopy(pol.p2, poly->vertex[j + 1].node);
        if (sgLineIntersectTriangle(line, &pol, point)) return 1;
    }
    return 0;
}

// XBOX 0x00025a70 PC 0x0041f560
void sgPolygonsHitSetCallback(sgPolygonCallback func) { hit_callback = func; }

/* ---------------------------------------------------------------- is the ball's box beside the polygon's box?
   On the PS2 this test runs inside vector unit 0, on its registers. Here, as on the PC, those registers are variables and each instruction is a
   small function; the names are the PS2's. The answer is read from the unit's status flags: 0x40 is set when one of the results was zero.
   vf12 starts as the highest corner of the ball's box (vf10) and goes down to the lowest x, y and z among the polygon's corners; vf13 starts as
   the box's lowest corner (vf11) and goes up to the highest. If one of their coordinates has not moved, the polygon lies wholly on one side of the
   ball, and they cannot touch. */
static sgVec4 vf10, vf11, vf12, vf13, vf16, vf17, vf20;       /* Xbox: static, unlike the PC's: they stand in this file's own block of variables */
static sgVec4 vf4, vf5, vf6;                    /* ORDER, STAND-IN: nothing uses these three but unused_vf, which is never called; without it they would get no place. As on the PC there is room for two vectors between vf10 and vf11 and for one between vf13 and vf20 */
static void unused_vf(void) { vf4[0] = vf5[0] = vf6[0] = 0.0f; }
int vu0_status_flag = 0;
#define VU0_ZERO_STICKY 0x40

static __inline void vmini_xyz(float *d, float *a, float *b)
{
    d[0] = a[0] < b[0] ? a[0] : b[0]; d[1] = a[1] < b[1] ? a[1] : b[1]; d[2] = a[2] < b[2] ? a[2] : b[2];
}

static __inline void vmax_xyz(float *d, float *a, float *b)
{
    d[0] = a[0] > b[0] ? a[0] : b[0]; d[1] = a[1] > b[1] ? a[1] : b[1]; d[2] = a[2] > b[2] ? a[2] : b[2];
}

static __inline void vsub_xyz(float *d, float *a, float *b) { d[0] = a[0] - b[0]; d[1] = a[1] - b[1]; d[2] = a[2] - b[2]; }
static __inline void SetZeroFlag(float f) { if (sgMathAbsF(f) <= 0.00001f) vu0_status_flag |= VU0_ZERO_STICKY; }

/* Calls hit_callback for each of the polygons that the ball touches. Always returns 0. (The PC version also writes 1 into the
   w of the ball's center when the ball reaches the plane of a polygon; the Xbox program does not.)

   The ball cuts the plane of the polygon in a circle: hv is its center, r2 the square of its radius. The ball touches the polygon if a corner lies
   in the circle, if an edge runs through it, or if its center lies inside the polygon, which means on the inner side of every edge. */
// XBOX 0x00025a80 PC 0x0041f570
int sgPolygonsCollideSphere(sgPolygon *poly, int n_polygons, sgSphere *ball)
{
    int i;
    float r2;
    int n_vertices;
    sgVec4 min, max, r, hv;

    /* the box around the ball */
    sgVectorCopy(min, ball->center);
    sgVectorCopy(max, ball->center);
    r[0] = r[1] = r[2] = ball->radius;
    sgVector3Sub(min, min, r);
    sgVector3Add(max, max, r);
    sgVectorCopyInline(vf10, max);
    sgVectorCopyInline(vf12, max);
    sgVectorCopyInline(vf11, min);
    sgVectorCopyInline(vf13, min);

    for (i = 0; i < n_polygons; i++, poly = sgPolygonNext(poly)) {
        int j;
        float m2;
        int check;
        sgVec4 fnv, tv0, tv1, plane, v;
        float l;

        /* the boxes, as told above; then vf12 and vf13 are set back for the next polygon */
        if (SG_POLYGON_TAG(poly).flags & SG_POLYGON_TRIANGLE) n_vertices = 3; else n_vertices = SG_POLYGON_TAG(poly).next_offset;
        for (j = 0; j < n_vertices; j++) {
            vu0_status_flag = 0;
            sgVectorCopyInline(vf20, poly->vertex[j].node);
            vmini_xyz(vf12, vf12, vf20);
            vmax_xyz(vf13, vf13, vf20);
        }
        vsub_xyz(vf16, vf12, vf10);
        SetZeroFlag(vf16[0]); SetZeroFlag(vf16[1]); SetZeroFlag(vf16[2]);
        vsub_xyz(vf17, vf13, vf11);
        SetZeroFlag(vf17[0]); SetZeroFlag(vf17[1]); SetZeroFlag(vf17[2]);
        sgVector3CopyXYZ(vf12, vf10);
        sgVector3CopyXYZ(vf13, vf11);
        if (vu0_status_flag & VU0_ZERO_STICKY) continue;

        /* the plane: fnv is its normal, l the distance of the ball's center from it */
        sgVectorSub(tv0, poly->vertex[0].node, poly->vertex[1].node);
        sgVectorSub(tv1, poly->vertex[2].node, poly->vertex[1].node);
        sgVector3Cross(fnv, tv1, tv0);
        sgVector3Normalize(plane, fnv);
        sgVectorMul(v, plane, poly->vertex[0].node);
        plane[3] = -v[0] - v[1] - v[2];
        l = plane[0] * ball->center[0] + (plane[1] * ball->center[1] + plane[2] * ball->center[2]) + plane[3];
        sgVectorScale(v, plane, -l);
        l = sgMathAbsF(l);
        if (l > ball->radius) continue;

        /* the circle against each edge, from v0 to v1. check counts the edges that have hv on their inner side */
        sgVectorAdd(hv, ball->center, v);
        r2 = ball->radius * ball->radius - l * l;
        check = 0;
        for (j = 0; j < n_vertices; j++) {
            float *v0, *v1;
            sgVec4 ov, tv;
            float ll, d2;
            sgVec4 tv2;
            if (j != n_vertices - 1) {
                v0 = poly->vertex[j].node;
                v1 = poly->vertex[j + 1].node;
            } else {
                v0 = poly->vertex[j].node;
                v1 = poly->vertex[0].node;
            }

            sgVectorSub(ov, hv, v0);
            sgVectorSub(tv, v1, v0);
            d2 = sgVector3Dot(ov, ov);
            if (d2 < r2) {                          /* the corner v0 is in the circle: a hit */
                if (hit_callback) hit_callback(poly);
                break;
            }
            sgVector3Cross(tv2, tv, ov);
            if (sgVector3Dot(tv2, fnv) > -0.00001f) {
                check++;
                continue;
            }

            /* hv is outside this edge. d2 - m2 is the square of its distance from the edge's line */
            ll = sgVector3Dot(tv, tv);
            sgVector3Normalize(tv, tv);
            m2 = sgVector3Dot(tv, ov);              /* MATCH: one variable for the product and for its square; see sgPolygonCollideSphere */
            m2 = m2 * m2;
            if (d2 - m2 > r2) break;                /* the whole circle is outside it: no hit */
            if (sgVector3Dot(ov, tv) < 0.00001f) continue;      /* the line comes nearest to hv before v0 ... */
            if (m2 > ll) continue;                              /* ... or behind v1, so not on the edge itself */
            if (hit_callback) hit_callback(poly);
            goto next;
        }
        if (check == n_vertices) {
            if (hit_callback) hit_callback(poly);
        }
    next: ;
    }
    return 0;
}

/* The same test for one polygon: returns 1 if the ball touches it, and calls nothing.
   MATCH: the first two steps stand in blocks of their own. Certain: the Xbox's frame is 0x84 bytes, which is room for the three vectors that
   live through the whole function, the single numbers and four vectors more, and the function has nine more (min max; tv0 tv1 plane v;
   ov tv tv2): they share places. With all of them declared at the top our frame is larger and 1,202 bytes differ. The blocks follow the order
   of the prototype's list of locals (fnv r hv; min max; tv0 tv1 plane v l; v0 v1 ov tv ...), and sgPolygonsCollideSphere has the same locals
   inside its loop. Not known: whether the developers had bare blocks here or something else that ends a local's life (a macro, a function put
   inline). */
// XBOX 0x00026190 PC 0x0041fcf0
int sgPolygonCollideSphere(sgPolygon *poly, sgSphere *ball)
{
    int j;
    float r2;
    int n_vertices, check;
    sgVec4 fnv, r, hv;

    /* the boxes */
    {
        sgVec4 min, max;

        sgVectorCopy(min, ball->center);
        sgVectorCopy(max, ball->center);
        r[0] = r[1] = r[2] = ball->radius;
        sgVector3Sub(min, min, r);
        sgVector3Add(max, max, r);
        sgVectorCopyInline(vf10, max);
        sgVectorCopyInline(vf12, max);
        sgVectorCopyInline(vf11, min);
        sgVectorCopyInline(vf13, min);
        if (SG_POLYGON_TAG(poly).flags & SG_POLYGON_TRIANGLE) n_vertices = 3; else n_vertices = SG_POLYGON_TAG(poly).next_offset;
        for (j = 0; j < n_vertices; j++) {
            vu0_status_flag = 0;
            sgVectorCopyInline(vf20, poly->vertex[j].node);
            vmini_xyz(vf12, vf12, vf20);
            vmax_xyz(vf13, vf13, vf20);
        }
        vsub_xyz(vf16, vf12, vf10);
        SetZeroFlag(vf16[0]); SetZeroFlag(vf16[1]); SetZeroFlag(vf16[2]);
        vsub_xyz(vf17, vf13, vf11);
        SetZeroFlag(vf17[0]); SetZeroFlag(vf17[1]); SetZeroFlag(vf17[2]);
        sgVector3CopyXYZ(vf12, vf10);
        sgVector3CopyXYZ(vf13, vf11);
        if (vu0_status_flag & VU0_ZERO_STICKY) return 0;
    }

    /* the plane, and the circle in which the ball cuts it */
    {
        sgVec4 tv0, tv1, plane, v;
        float l;

        sgVectorSub(tv0, poly->vertex[0].node, poly->vertex[1].node);
        sgVectorSub(tv1, poly->vertex[2].node, poly->vertex[1].node);
        sgVector3Cross(fnv, tv1, tv0);
        sgVector3Normalize(plane, fnv);
        sgVectorMul(v, plane, poly->vertex[0].node);
        plane[3] = -v[0] - v[1] - v[2];
        l = plane[0] * ball->center[0] + (plane[1] * ball->center[1] + plane[2] * ball->center[2]) + plane[3];
        sgVectorScale(v, plane, -l);
        l = sgMathAbsF(l);
        if (l > ball->radius) return 0;
        sgVectorAdd(hv, ball->center, v);
        r2 = ball->radius * ball->radius - l * l;
    }

    /* the circle against each edge */
    check = 0;
    for (j = 0; j < n_vertices; j++) {
        float *v0, *v1;
        sgVec4 ov, tv;
        float ll, d2, m2;
        sgVec4 tv2;

        if (j != n_vertices - 1) {
            v0 = poly->vertex[j].node;
            v1 = poly->vertex[j + 1].node;
        } else {
            v0 = poly->vertex[j].node;
            v1 = poly->vertex[0].node;
        }

        sgVectorSub(ov, hv, v0);
        sgVectorSub(tv, v1, v0);
        d2 = sgVector3Dot(ov, ov);
        if (d2 < r2) return 1;
        sgVector3Cross(tv2, tv, ov);
        if (sgVector3Dot(tv2, fnv) > -0.00001f) {
            check++;
            continue;
        }

        ll = sgVector3Dot(tv, tv);
        sgVector3Normalize(tv, tv);
        /* MATCH: one variable holds the product and then its square. Certain: the Xbox program stores both at the same place on the stack (0x2672d,
           0x2674d). The PC source has `vl = sgVector3Dot(tv, ov); m2 = vl * vl;` and the prototype lists both vl and m2; with two variables 84
           bytes differ here and 772 in sgPolygonsCollideSphere, also with vl in a block of its own or the square in a small function. Not known:
           which of the two names the one variable had (`vl = vl * vl` gives the same bytes). */
        m2 = sgVector3Dot(tv, ov);
        m2 = m2 * m2;
        if (d2 - m2 > r2) break;
        if (sgVector3Dot(ov, tv) < 0.00001f) continue;
        if (m2 > ll) continue;
        return 1;
    }
    if (check == n_vertices) return 1;
    return 0;
}

/* Calls hit_callback for each of the polygons that the line hits. Always returns 0. */
// XBOX 0x000267c0 PC 0x004203a0
int sgPolygonsCollideLine(sgPolygon *poly, int n_polygons, sgLine *line)
{
    int i;
    sgVec4 p;

    for (i = 0; i < n_polygons; i++) {
        if (sgPolygonIntersectLine(poly, line, p)) {
            if (hit_callback) hit_callback(poly);
        }
        poly = sgPolygonNext(poly);
    }
    return 0;
}

/* The point of the polygon that is nearest to p goes into near_p; returns its distance. That is p moved straight onto the plane, if it comes to lie
   inside the polygon, else a point on one of the edges.
   BUG (original): in a polygon marked SG_POLYGON_REVERSE only the edges count. sgPolygonGetPlane turns the normal round, but here the corners are
   still taken in the old sense, so point_in always becomes 0. The next function has the same fault. */
// XBOX 0x00026810 PC 0x00420400
float sgPolygonNearestPoint(sgPolygon *poly, float *p, float *near_p)
{
    sgVec4 v;
    sgPlane plane;
    sgLine line;
    float near_r, r;
    int j, n_vertices;
    sgVec4 plane_p;
    float plane_r;
    int point_in = 1;
    float *v0, *v1;
    sgVec4 ov, tv, tv2;

    /* plane_p: p moved straight onto the plane */
    sgPolygonGetPlane(poly, &plane);
    plane_r = sgPlaneDistanceInline(&plane, p);
    sgVector3Scale(v, plane.abcd, -plane_r);
    sgVector3Add(plane_p, p, v);
    plane_r = sgMathAbsF(plane_r);

    near_r = 10000000.0f;
    if (SG_POLYGON_TAG(poly).flags & SG_POLYGON_TRIANGLE) n_vertices = 3; else n_vertices = SG_POLYGON_TAG(poly).next_offset;
    for (j = 0; j < n_vertices; j++) {
        if (j != n_vertices - 1) {
            v0 = poly->vertex[j].node;
            v1 = poly->vertex[j + 1].node;
        } else {
            v0 = poly->vertex[j].node;
            v1 = poly->vertex[0].node;
        }

        /* does plane_p lie on the inner side of this edge? */
        sgVectorSub(ov, plane_p, v0);
        sgVectorSub(tv, v1, v0);
        sgVector3Cross(tv2, tv, ov);
        if (sgVector3Dot(tv2, plane.abcd) < 0.00001f) point_in = 0;

        /* the nearest point of the edge */
        sgVectorCopy(line.start, v0);
        sgVectorCopy(line.end, v1);
        r = sgPointToLineNearestPoint(p, &line, v);
        if (r < near_r) {
            sgVectorCopy(near_p, v);
            near_r = r;
        }
    }

    if (point_in) {
        if (plane_r < near_r) {
            near_r = plane_r;
            sgVectorCopy(near_p, plane_p);
        }
    }
    return near_r;
}

/* the same; *type tells where the nearest point lies: SG_POLYGON_NEAR_... */
// XBOX 0x00026a10 PC 0x00420660
float sgPolygonNearestPointAndType(sgPolygon *poly, float *p, float *near_p, int *type)
{
    sgVec4 v;
    sgPlane plane;
    sgLine line;
    float near_r, r;
    int j, n_vertices;
    sgVec4 plane_p;
    float plane_r;
    int point_in = 1, tp, near_type = SG_LINE_NEAR_START;
    float *v0, *v1;
    sgVec4 ov, tv, tv2;

    /* plane_p: p moved straight onto the plane */
    sgPolygonGetPlane(poly, &plane);
    plane_r = sgPlaneDistanceInline(&plane, p);
    sgVector3Scale(v, plane.abcd, -plane_r);
    sgVector3Add(plane_p, p, v);
    plane_r = sgMathAbsF(plane_r);

    near_r = 10000000.0f;
    if (SG_POLYGON_TAG(poly).flags & SG_POLYGON_TRIANGLE) n_vertices = 3; else n_vertices = SG_POLYGON_TAG(poly).next_offset;
    for (j = 0; j < n_vertices; j++) {
        if (j != n_vertices - 1) {
            v0 = poly->vertex[j].node;
            v1 = poly->vertex[j + 1].node;
        } else {
            v0 = poly->vertex[j].node;
            v1 = poly->vertex[0].node;
        }

        /* does plane_p lie on the inner side of this edge? */
        sgVectorSub(ov, plane_p, v0);
        sgVectorSub(tv, v1, v0);
        sgVector3Cross(tv2, tv, ov);
        if (sgVector3Dot(tv2, plane.abcd) < 0.00001f) point_in = 0;

        /* the nearest point of the edge */
        sgVectorCopy(line.start, v0);
        sgVectorCopy(line.end, v1);
        r = sgPointToLineNearestPointAndType(p, &line, v, &tp);
        if (r < near_r) {
            sgVectorCopy(near_p, v);
            near_r = r;
            near_type = tp;
        }
    }
    near_type--;                                /* from SG_LINE_NEAR_... to SG_POLYGON_NEAR_...: START and END become CORNER, BETWEEN becomes EDGE */
    if (near_type < SG_POLYGON_NEAR_CORNER) near_type = SG_POLYGON_NEAR_CORNER;

    if (point_in) {
        if (plane_r < near_r) {
            near_r = plane_r;
            sgVectorCopy(near_p, plane_p);
            near_type = SG_POLYGON_NEAR_FACE;
        }
    }
    *type = near_type;
    return near_r;
}

/* ORDER: 16 bytes that nothing uses; what stood here is not known. The name is their address on the PC. The Xbox program has room for them too
   (0xb1521c): 20 bytes lie between vu0_status_flag (0xb15218) and hit_work of sg_polypool.c (0xb15230). */
static int unused_ed7508[4] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
