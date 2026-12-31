/* sglib/intersect/sg_abt.c: finds the polygons a ball or a line hits by going down a tree of boxes */
#include "sg_intersect.h"

static __inline sgABTCell *sgABTChild(sgABTCell *node, int i) { return (sgABTCell *)((char *)node + node->child_offsets[i]); }

// PC 0x0041d670
void sgABTTestSphere(sgABTCell *node, sgSphere *ball)
{
    int i;
    sgVec4 v, r;

    r[0] = r[1] = r[2] = ball->radius;
    sgVector3Add(v, node->bmax, r);
    sgVector3Sub(v, v, ball->center);
    if (v[0] < 0.0f || v[1] < 0.0f || v[2] < 0.0f) return;
    sgVector3Sub(v, node->bmin, r);
    sgVector3Sub(v, ball->center, v);
    if (v[0] < 0.0f || v[1] < 0.0f || v[2] < 0.0f) return;
    sgPolyPoolTestSphere(&node->poly_pool, ball);
    for (i = 0; i < node->n_children; i++) sgABTTestSphere(sgABTChild(node, i), ball);
}

// PC 0x0041d7b0
void sgABTTestLine(sgABTCell *node, sgLine *line)
{
    int i;
    __declspec(align(16)) sgAABB aabb;

    sgVector3Set(aabb.bmax, node->bmax[0], node->bmax[1], node->bmax[2]);
    sgVector3Set(aabb.bmin, node->bmin[0], node->bmin[1], node->bmin[2]);
    aabb.bmax[3] = 1.0f;
    aabb.bmin[3] = 1.0f;
    if (!sgLineCollideAABB(line, &aabb)) return;
    sgPolyPoolTestLine(&node->poly_pool, line);
    for (i = 0; i < node->n_children; i++) sgABTTestLine(sgABTChild(node, i), line);
}

// PC 0x0041d850
void sgABTTestLineFirstFrontHit(sgABTCell *node, sgLine *line)
{
    int i;
    __declspec(align(16)) sgAABB aabb;

    sgVector3Set(aabb.bmax, node->bmax[0], node->bmax[1], node->bmax[2]);
    sgVector3Set(aabb.bmin, node->bmin[0], node->bmin[1], node->bmin[2]);
    aabb.bmax[3] = 1.0f;
    aabb.bmin[3] = 1.0f;
    if (!sgLineCollideAABB(line, &aabb)) return;
    sgPolyPoolTestLineFirstFrontHit(&node->poly_pool, line);
    for (i = 0; i < node->n_children; i++) sgABTTestLineFirstFrontHit(sgABTChild(node, i), line);
}

// PC 0x0041d8f0
void sgABTTestLineFirstBackHit(sgABTCell *node, sgLine *line)
{
    int i;
    __declspec(align(16)) sgAABB aabb;

    sgVector3Set(aabb.bmax, node->bmax[0], node->bmax[1], node->bmax[2]);
    sgVector3Set(aabb.bmin, node->bmin[0], node->bmin[1], node->bmin[2]);
    aabb.bmax[3] = 1.0f;
    aabb.bmin[3] = 1.0f;
    if (!sgLineCollideAABB(line, &aabb)) return;
    sgPolyPoolTestLineFirstBackHit(&node->poly_pool, line);
    for (i = 0; i < node->n_children; i++) sgABTTestLineFirstBackHit(sgABTChild(node, i), line);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
