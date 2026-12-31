/* sglib/intersect/sg_abt.c: finds the polygons a ball or a line hits by going down a tree of boxes */
#include "sg_intersect.h"

static __inline sgABTCell *sgABTChild(sgABTCell *node, int i) { return (sgABTCell *)((char *)node + node->child_offsets[i]); }

/* ---------------------------------------------------------------- small inline functions of sg_intersect.h that the Xbox program has as functions
   Nine functions stand in the program in front of this file's (0x23fc0 to 0x24090): the one copy of each that the linker kept. Their callers are
   functions of sf_maphit.c, sf_maphit_moves.c and sf_maphit_sp.c, for which the optimizer is off (sf_cld.c), so nothing is put inline there. The
   text of all nine is in the header; this file only says where the copies stand (`extern __inline` writes the copy out here), as sg_ik2bsolver.c
   does for sgMathAbsF. That the linker took them from this file's object follows from their place alone. */
// XBOX 0x00023fc0
extern __inline float sgPointPlaneDistance(float *p, sgPlane *plane);
// XBOX 0x00023fe0
extern __inline void sgPolygonSetNVertices(sgPolygon *poly, int n);
// XBOX 0x00024000
extern __inline sgPolygonVertex *sgPolygonCorner(sgPolygon *poly, int n);
// XBOX 0x00024010
extern __inline int sgPolygonId(sgPolygon *poly);
// XBOX 0x00024030
extern __inline void sgPolygonSetId(sgPolygon *poly, int id);
// XBOX 0x00024050
extern __inline sgPolygon *sgPolygonNext(sgPolygon *poly);
// XBOX 0x00024060
extern __inline void sgPolyPoolSetPolygons(sgPolyPool *pool, int n_polygons, sgPolygon *polygons);
/* One place with every other function that stores its second argument where the first points: the linker made functions with the same bytes one. */
// XBOX 0x00024080
extern __inline void sgPolyPoolSetNPolygons(sgPolyPool *pool, int n_polygons);
/* One place with sgLightDirection (sg_light.c) and whatever else gives its argument plus 16. Callers: sfMaphitGetTargetAABB for this,
   UpdateLightStatus and sgSVRenderUpdateMatrices for the light's direction. */
// XBOX 0x00024090
extern __inline float *sgABTCellBMin(sgABTCell *cell);

// XBOX 0x000240a0 PC 0x0041d670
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

// XBOX 0x00024180 PC 0x0041d7b0
void sgABTTestLine(sgABTCell *node, sgLine *line)
{
    int i;
    sgAABB aabb;

    sgVector3Copy(aabb.bmax, node->bmax);
    sgVector3Copy(aabb.bmin, node->bmin);
    aabb.bmax[3] = 1.0f;
    aabb.bmin[3] = 1.0f;
    if (!sgLineCollideAABB(line, &aabb)) return;
    sgPolyPoolTestLine(&node->poly_pool, line);
    for (i = 0; i < node->n_children; i++) sgABTTestLine(sgABTChild(node, i), line);
}

// XBOX 0x00024210 PC 0x0041d850
void sgABTTestLineFirstFrontHit(sgABTCell *node, sgLine *line)
{
    int i;
    sgAABB aabb;

    sgVector3Copy(aabb.bmax, node->bmax);
    sgVector3Copy(aabb.bmin, node->bmin);
    aabb.bmax[3] = 1.0f;
    aabb.bmin[3] = 1.0f;
    if (!sgLineCollideAABB(line, &aabb)) return;
    sgPolyPoolTestLineFirstFrontHit(&node->poly_pool, line);
    for (i = 0; i < node->n_children; i++) sgABTTestLineFirstFrontHit(sgABTChild(node, i), line);
}

// XBOX 0x000242a0 PC 0x0041d8f0
void sgABTTestLineFirstBackHit(sgABTCell *node, sgLine *line)
{
    int i;
    sgAABB aabb;

    sgVector3Copy(aabb.bmax, node->bmax);
    sgVector3Copy(aabb.bmin, node->bmin);
    aabb.bmax[3] = 1.0f;
    aabb.bmin[3] = 1.0f;
    if (!sgLineCollideAABB(line, &aabb)) return;
    sgPolyPoolTestLineFirstBackHit(&node->poly_pool, line);
    for (i = 0; i < node->n_children; i++) sgABTTestLineFirstBackHit(sgABTChild(node, i), line);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
