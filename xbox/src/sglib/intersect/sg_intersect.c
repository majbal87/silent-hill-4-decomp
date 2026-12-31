/* sglib/intersect/sg_intersect.c: do two shapes touch, and where?
   "Collide" answers yes or no; "Intersect" also gives the point. Both return 1 or 0. A line has two ends, except in
   sgPointToInfiniteLineNearestPoint.
   On the PS2 every small vector step is a vector-unit instruction; here most are calls of the functions of sg_vector.c, and the dot product
   (sgVector3Dot) is a call of sceVu0InnerProduct in libvu0.c (0x110c0). The PC version's sgLineIntersectTriangle and sgLineIntersectAABB first
   write 0 into the w of the line's ends; the Xbox program does not. */
#include "sg_intersect.h"

// XBOX 0x00024880 PC 0x0041df00
void sgOBBFromAABB(sgOBB *obb, sgAABB *aabb)
{
    sgVec4 center, w, v;

    sgVector3Sub(v, aabb->bmax, aabb->bmin);
    sgVector3Scale(w, v, 0.5f);
    sgVector3Add(center, aabb->bmin, w);
    sgMatrixCopy(obb->mat, sg_matrix_unit);
    sgVectorCopy(obb->mat[3], center);
    obb->mat[3][3] = 1.0f;
    w[3] = 1.0f;
    sgVectorCopy(obb->half_w, w);
}

/* The distance of p from the line. If p lies beyond an end, it is the distance to that end. */
// XBOX 0x00024910 PC 0x0041dfc0
float sgPointToLineDistance(float *p, sgLine *line)
{
    float a, b, c;
    sgVec4 ov, ld, v;

    sgVector3Sub(ov, p, line->end);
    sgVector3Sub(ld, line->start, line->end);
    if (sgVector3Dot(ov, ld) < 0.0f) {
        sgVector3Sub(v, p, line->end);
        return sgVector3Length(v);
    }
    sgVector3Sub(ov, p, line->start);
    sgVector3Sub(ld, line->end, line->start);
    if (sgVector3Dot(ov, ld) < 0.0f) {
        sgVector3Sub(v, p, line->start);
        return sgVector3Length(v);
    }
    sgVector3Normalize(ld, ld);
    a = sgVector3Dot(ov, ov);
    b = sgVector3Dot(ld, ov);
    c = a - b * b;
    return sgMathSqrtF(c);
}

/* the same; near_p gets the nearest point of the line */
// XBOX 0x00024a40 PC 0x0041e170
float sgPointToLineNearestPoint(float *p, sgLine *line, float *near_p)
{
    float a, b, c;
    sgVec4 ov, ld, v;

    sgVector3Sub(ov, p, line->end);
    sgVector3Sub(ld, line->start, line->end);
    if (sgVector3Dot(ov, ld) < 0.0f) {
        sgVectorCopy(near_p, line->end);
        sgVector3Sub(v, p, line->end);
        return sgVector3Length(v);
    }
    sgVector3Sub(ov, p, line->start);
    sgVector3Sub(ld, line->end, line->start);
    if (sgVector3Dot(ov, ld) < 0.0f) {
        sgVectorCopy(near_p, line->start);
        sgVector3Sub(v, p, line->start);
        return sgVector3Length(v);
    }
    sgVector3Normalize(ld, ld);
    a = sgVector3Dot(ov, ov);
    b = sgVector3Dot(ld, ov);
    sgVector3Scale(ld, ld, b);
    sgVector3Add(near_p, line->start, ld);
    c = a - b * b;
    return sgMathSqrtF(c);
}

/* the same; *type tells what is nearest: SG_LINE_NEAR_... */
// XBOX 0x00024bc0 PC 0x0041e370
float sgPointToLineNearestPointAndType(float *p, sgLine *line, float *near_p, int *type)
{
    float a, b, c;
    sgVec4 ov, ld, v;

    sgVector3Sub(ov, p, line->end);
    sgVector3Sub(ld, line->start, line->end);
    if (sgVector3Dot(ov, ld) < 0.0f) {
        sgVectorCopy(near_p, line->end);
        sgVector3Sub(v, p, line->end);
        *type = SG_LINE_NEAR_END;
        return sgVector3Length(v);
    }
    sgVector3Sub(ov, p, line->start);
    sgVector3Sub(ld, line->end, line->start);
    if (sgVector3Dot(ov, ld) < 0.0f) {
        sgVectorCopy(near_p, line->start);
        sgVector3Sub(v, p, line->start);
        *type = SG_LINE_NEAR_START;
        return sgVector3Length(v);
    }
    *type = SG_LINE_NEAR_BETWEEN;
    sgVector3Normalize(ld, ld);
    a = sgVector3Dot(ov, ov);
    b = sgVector3Dot(ld, ov);
    sgVector3Scale(ld, ld, b);
    sgVector3Add(near_p, line->start, ld);
    c = a - b * b;
    return sgMathSqrtF(c);
}

/* the same for a line without ends */
// XBOX 0x00024d60 PC 0x0041e5b0
float sgPointToInfiniteLineNearestPoint(float *p, sgLine *line, float *near_p)
{
    float a, b, c;
    sgVec4 ov, ld;

    sgVector3Sub(ov, p, line->start);
    sgVector3Sub(ld, line->end, line->start);
    sgVector3Normalize(ld, ld);
    a = sgVector3Dot(ov, ov);
    b = sgVector3Dot(ld, ov);
    sgVector3Scale(ld, ld, b);
    sgVector3Add(near_p, line->start, ld);
    c = a - b * b;
    return sgMathSqrtF(c);
}

// XBOX 0x00024e30 PC 0x0041e6c0
int sgLineIntersectTriangle(sgLine *line, sgTriangle *tri, float *point)
{
    sgVec4 dir;
    float len;
    int ret;

    sgVectorSub(dir, line->end, line->start);
    ret = ktRayTriIntersect(line->start, dir, tri->p0, tri->p1, tri->p2, 0, 0, &len);
    if (!ret || len > 1.0f) return 0;
    if (point) sgVector3Lerp(point, line->start, line->end, len);
    return 1;
}

/* the square of the distance of p from the line */
// XBOX 0x00024eb0 PC 0x0041e770
static float LinePointDistancePow(sgLine *line, float *p)
{
    sgVec4 ps, es, v;
    float t;

    sgVector3Sub(es, line->end, line->start);
    sgVector3Sub(ps, p, line->start);
    t = sgVector3Dot(ps, es) / sgVector3Dot(es, es);
    if (t > 1.0f) t = 1.0f;
    else if (t < 0.0f) t = 0.0f;
    sgVector3Lerp(v, line->start, line->end, t);
    sgVector3Sub(v, v, p);
    return sgVector3Dot(v, v);
}

// XBOX 0x00024f60 PC 0x0041e850
int sgLineCollideSphere(sgLine *line, sgSphere *sphere)
{
    float len = LinePointDistancePow(line, sphere->center);
    if (len < sphere->radius * sphere->radius) return 1;
    return 0;
}

// XBOX 0x00024fa0 PC 0x0041e880
int sgLineIntersectAABB(sgLine *line, sgAABB *aabb, float *point)
{
    sgVec4 dir;
    int ret;
    float len;

    sgVectorSub(dir, line->end, line->start);
    ret = ktRayAABBIntersect(line->start, dir, aabb->bmin, aabb->bmax, &len);
    if (!ret || len > 1.0f) return 0;
    if (point) sgVector3Lerp(point, line->start, line->end, len);
    return 1;
}

// XBOX 0x00025020 PC 0x0041e920
int sgLineIntersectOBB(sgLine *line, sgOBB *obb, float *point)
{
    sgVec4 dir;
    int ret;
    float len;

    sgVectorSub(dir, line->end, line->start);
    ret = ktRayOBBIntersect(line->start, dir, obb->mat, obb->half_w, &len);
    if (!ret || len > 1.0f) return 0;
    if (point) sgVector3Lerp(point, line->start, line->end, len);
    return 1;
}

/* Does the line go through the plane? It also counts if it ends on the plane, but not if it starts there. point may be 0. */
// XBOX 0x000250a0 PC 0x0041e9c0
int sgLineIntersectPlane(sgLine *line, sgPlane *plane, float *point)
{
    float len_s = sgPlaneDistance(plane, line->start), len_e, d;            /* d: the developers' (the prototype lists it); nothing uses it */
    sgSide s = sgSideOf(len_s), e;

    len_e = sgPlaneDistance(plane, line->end);
    e = sgSideOf(len_e);
    if (s == e) return 0;
    if (s == ZERO) return 0;
    if (e == ZERO) {
        if (point) sgVectorCopy(point, line->end);
        return 1;
    }
    if (point) sgVector3Lerp(point, line->start, line->end, len_s / (len_s - len_e));
    return 1;
}

/* the same; *u tells how far along the line, from 0 at the start to 1 at the end */
// XBOX 0x00025190 PC 0x0041eac0
int sgLineIntersectPlaneRatio(sgLine *line, sgPlane *plane, float *u)
{
    float len_s = sgPlaneDistance(plane, line->start), len_e;
    sgSide s = sgSideOf(len_s), e;

    len_e = sgPlaneDistance(plane, line->end);
    e = sgSideOf(len_e);
    if (s == e) return 0;
    if (s == ZERO) return 0;
    if (e == ZERO) {
        *u = 1.0f;
        return 1;
    }
    if (u) *u = len_s / (len_s - len_e);
    return 1;
}

/* The line in which two planes meet: a point on it, and the point one unit further. Returns 0 if the planes are (nearly) parallel. */
// XBOX 0x00025260 PC 0x0041eba0
int sgPlaneIntersectPlane(sgPlane *pa, sgPlane *pb, sgLine *line)
{
    sgVec4 n, p1, p2;
    float c1, c2, dot_ab, deter;

    sgVector3Cross(n, pa->abcd, pb->abcd);
    if (sgVector3Length(n) < 0.001f) return 0;
    sgVector3Normalize(n, n);
    dot_ab = sgVector3Dot(pa->abcd, pb->abcd);
    deter = 1.0f - dot_ab * dot_ab;
    c1 = (dot_ab * pb->abcd[3] - pa->abcd[3]) / deter;
    c2 = (dot_ab * pa->abcd[3] - pb->abcd[3]) / deter;
    sgVector3Scale(p1, pa->abcd, c1);
    sgVector3Scale(p2, pb->abcd, c2);
    sgVector3Add(line->start, p1, p2);
    sgVector3Add(line->end, line->start, n);
    return 1;
}

// XBOX 0x00025350 PC 0x0041ed00
int sgAABBCollidePoint(sgAABB *aabb, float *point)
{
    sgVec4 v;

    sgVector3Sub(v, aabb->bmax, point);
    if (v[0] < 0.0f || v[1] < 0.0f || v[2] < 0.0f) return 0;
    sgVector3Sub(v, point, aabb->bmin);
    if (v[0] < 0.0f || v[1] < 0.0f || v[2] < 0.0f) return 0;
    return 1;
}

/* BUG (original): bmax should be half_w added, not taken away. As it is, the box has no size: only a point exactly at its lowest corner counts.
   sgLineCollideOBB, the only caller, therefore misses a line that lies wholly inside the box; one that comes out of it is still found. */
// XBOX 0x000253d0 PC 0x0041edb0
int sgOBBCollidePoint(sgOBB *obb, float *point)
{
    float inv[4][4];
    sgVec4 v;
    sgAABB aabb;

    sgMatrixInverse(inv, obb->mat);
    sgMatrixRotTransVector3(v, inv, point);
    sgVector3Sub(aabb.bmin, sg_vector_unit_w, obb->half_w);
    sgVector3Sub(aabb.bmax, sg_vector_unit_w, obb->half_w);
    return sgAABBCollidePoint(&aabb, v);
}

// XBOX 0x00025440 PC 0x0041ee50
int sgLineCollideAABB(sgLine *line, sgAABB *aabb)
{
    if (sgAABBCollidePoint(aabb, line->start)) return 1;
    return sgLineIntersectAABB(line, aabb, 0);
}

// XBOX 0x000254b0 PC 0x0041ee80
int sgLineCollideOBB(sgLine *line, sgOBB *obb)
{
    if (sgOBBCollidePoint(obb, line->start)) return 1;
    return sgLineIntersectOBB(line, obb, 0);
}

// XBOX 0x00025520 PC 0x0041eeb0
int sgSphereCollideSphere(sgSphere *sphere, sgSphere *sphere_target)
{
    float len2, r2;
    sgVec4 v;

    sgVector3Sub(v, sphere_target->center, sphere->center);
    len2 = sgVector3Dot(v, v);
    r2 = sphere->radius + sphere_target->radius;
    r2 = r2 * r2;
    if (len2 < r2) return 1;
    return 0;
}

// XBOX 0x00025580 PC 0x0041ef10
static float DistanceXYZ(float *a, float *b)
{
    sgVec4 v;
    sgVector3Sub(v, a, b);
    return sgMathSqrtF(sgVector3Dot(v, v));
}

static __inline int IsPositive(float f) { return f > -0.00001f ? 1 : 0; }

#define BETWEEN_X 1
#define BETWEEN_Y 2
#define BETWEEN_Z 4

/* Does the ball touch the box with the center ao and half the size ar? The box is the same on all sides of its center, so the ball is moved to where
   its coordinates are positive. A bit of flag (BETWEEN_...) is set for each axis on which the ball's center lies between the box's sides. With
   none, the nearest point of the box is a corner; with one, a point on an edge; with two, a point on a face; with three the center is inside. */
// XBOX 0x000255d0 PC 0x0041ef70
static int sgSphereCollideAABB_Sub(sgSphere *sphere, float *ao, float *ar)
{
    sgVec4 o_pos, pos;
    float r;
    int i, flag;

    flag = 0;
    r = sphere->radius;
    sgVector3Sub(pos, sphere->center, ao);
    sgVectorCopy(o_pos, ar);
    for (i = 0; i < 3; i++) {
        float p = sgMathAbsF(pos[i]);
        pos[i] = p;
        flag |= IsPositive(o_pos[i] - p) << i;
    }
    switch (flag) {
    case 0: return DistanceXYZ(o_pos, pos) - r < 0.00001f;
    case BETWEEN_X: o_pos[0] = pos[0]; return DistanceXYZ(o_pos, pos) - r < 0.00001f;
    case BETWEEN_Y: o_pos[1] = pos[1]; return DistanceXYZ(o_pos, pos) - r < 0.00001f;
    case BETWEEN_Z: o_pos[2] = pos[2]; return DistanceXYZ(o_pos, pos) - r < 0.00001f;
    case BETWEEN_X | BETWEEN_Y: return o_pos[2] + r - pos[2] > -0.00001f;
    case BETWEEN_X | BETWEEN_Z: return o_pos[1] + r - pos[1] > -0.00001f;
    case BETWEEN_Y | BETWEEN_Z: return o_pos[0] + r - pos[0] > -0.00001f;
    case BETWEEN_X | BETWEEN_Y | BETWEEN_Z: return 1;
    }
    return 0;
}

// XBOX 0x00025760 PC 0x0041f130
int sgSphereCollideAABB(sgSphere *sphere, sgAABB *aabb)
{
    sgVec4 center, r;

    sgVector3Add(center, aabb->bmin, aabb->bmax);
    sgVector3Scale(center, center, 0.5f);
    sgVector3Sub(r, aabb->bmax, aabb->bmin);
    sgVector3Scale(r, r, 0.5f);
    return sgSphereCollideAABB_Sub(sphere, center, r);
}

/* the ball is brought into the box's own space */
// XBOX 0x000257d0 PC 0x0041f1d0
int sgSphereCollideOBB(sgSphere *sphere, sgOBB *obb)
{
    sgSphere local_sphere;
    float inv[4][4];

    sgMatrixInverse(inv, obb->mat);
    sgMatrixRotTransVector3(local_sphere.center, inv, sphere->center);
    local_sphere.radius = sphere->radius;
    return sgSphereCollideAABB_Sub(&local_sphere, sg_vector_unit_w, obb->half_w);
}

// XBOX 0x00025820 PC 0x0041f220
int sgAABBCollideAABB(sgAABB *box1, sgAABB *box2)
{
    return ktAABBIntersect(box1->bmin, box1->bmax, box2->bmin, box2->bmax) != 0;
}

// XBOX 0x00025850 PC 0x0041f250
int sgAABBCollideOBB(sgAABB *aabb, sgOBB *obb)
{
    sgOBB aabb_obb;
    sgVec4 v;

    sgMatrixCopy(aabb_obb.mat, sg_matrix_unit);
    sgVector3Add(v, aabb->bmin, aabb->bmax);
    sgVector3Scale(v, v, 0.5f);
    sgVector3Copy(aabb_obb.mat[3], v);
    sgVector3Sub(v, aabb->bmax, aabb->bmin);
    sgVector3Scale(v, v, 0.5f);
    sgVectorCopy(aabb_obb.half_w, v);
    return ktOBBIntersect(aabb_obb.mat, aabb_obb.half_w, obb->mat, obb->half_w) != 0;
}

// XBOX 0x000258f0 PC 0x0041f330
int sgOBBCollideOBB(sgOBB *box1, sgOBB *box2)
{
    return ktOBBIntersect(box1->mat, box1->half_w, box2->mat, box2->half_w) != 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
