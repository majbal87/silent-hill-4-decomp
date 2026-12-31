/* sglib/intersect: lines, planes, boxes, balls and polygons: what hits what, and where. Below the shapes come the tests of two shapes, then ways to test
   many at once: runs of polygons, a tree of boxes (ABT), a tree of planes (BSP), and a tree for things that move (QT).
   What the game asks about its map and its characters is in sf_collision.h, which is built on this.
   The fields' names are the developers' (prototype's debug data); most structures have no name there. */
#ifndef SG_INTERSECT_H
#define SG_INTERSECT_H
#include "sg_math.h"

typedef struct { float start[4], end[4]; } sgLine;
typedef struct { float bmin[4], bmax[4]; } sgAABB;           /* a box along the axes */
typedef struct { float mat[4][4], half_w[4]; } sgOBB;        /* a turned box: mat puts its center and axes in the world, half_w is half its size */
typedef struct { float abcd[4]; } sgPlane;                   /* a*x + b*y + c*z + d = 0 */
typedef struct { float center[4], radius; } sgSphere;
typedef struct { float p0[4], p1[4], p2[4]; } sgTriangle;

/* A polygon is its corners, one after the other. The w places of the corners carry other data. The first one's says how many corners follow each other
   in the list (so where the next polygon begins) and whether it is a plain triangle; the last one's which material it has (the id, see
   sf_collision.h) and whether its front is the other side. */
typedef struct { u8 next_offset; u8 flags; short id; } sgPolygonTag;
typedef union { float node[4]; sgPolygonTag data[4]; } sgPolygonVertex;
typedef struct { sgPolygonVertex vertex[1]; } sgPolygon;     /* as many as there are */
#define SG_POLYGON_TAG(poly) ((poly)->vertex[0].data[3])
#define SG_POLYGON_LAST_TAG(poly) ((poly)->vertex[SG_POLYGON_TAG(poly).next_offset - 1].data[3])
#define SG_POLYGON_TRIANGLE 1                                /* first corner's flags: three corners, whatever next_offset says */
#define SG_POLYGON_REVERSE  4                                /* last corner's flags: the front is the other side */
static __inline sgPolygon *sgPolygonNext(sgPolygon *poly) { return (sgPolygon *)&poly->vertex[SG_POLYGON_TAG(poly).next_offset]; }

/* A corner of a polygon. MATCH: that it is a function keeps the order in which corners are written (docs/solved-functions.md). */
static __inline sgPolygonVertex *sgPolygonCorner(sgPolygon *poly, int n) { return &poly->vertex[n]; }
typedef int (*sgPolygonCallback)(sgPolygon *poly);

/* the side of a plane a point is on */
typedef enum { NEGATIVE = -1, ZERO = 0, POSITIVE = 1 } sgSide;

/* how far p lies in front of the plane; below 0: behind it */
static __inline float sgPlaneDistance(sgPlane *plane, float *p) { return sgVector3Dot(plane->abcd, p) + plane->abcd[3]; }

static __inline sgSide sgSideOf(float len)
{
    if (len < -0.00001f) return NEGATIVE;
    if (len > 0.00001f) return POSITIVE;
    return ZERO;
}

/* ---------------------------------------------------------------- src/pc/kt_intersect.c, of Konami's library "kt" (one more at the end)
   A ray begins at start and has no end; t: how many times dir to the hit. */

int ktRayTriIntersect(float *start, float *dir, float *p0, float *p1, float *p2, float *u, float *v, float *t);
int ktRayAABBIntersect(float *start, float *dir, float *bmin, float *bmax, float *t);
int ktRayOBBIntersect(float *start, float *dir, float mat[4][4], float *half_w, float *t);
int ktOBBIntersect(float mat_a[4][4], float *half_w_a, float mat_b[4][4], float *half_w_b);

/* ---------------------------------------------------------------- sg_intersect.c: two shapes
   "Intersect" gives the point too, "Collide" only says yes or no. Both return 1 if they touch, else 0. */

void sgOBBFromAABB(sgOBB *obb, sgAABB *aabb);
float sgPointToLineDistance(float *p, sgLine *line);
float sgPointToLineNearestPoint(float *p, sgLine *line, float *near_p);                 /* returns the distance */
#define SG_LINE_NEAR_START   0                  /* the type of the next one: what of the line is nearest */
#define SG_LINE_NEAR_END     1
#define SG_LINE_NEAR_BETWEEN 2
float sgPointToLineNearestPointAndType(float *p, sgLine *line, float *near_p, int *type);
float sgPointToInfiniteLineNearestPoint(float *p, sgLine *line, float *near_p);
int sgLineIntersectTriangle(sgLine *line, sgTriangle *tri, float *point);               /* point may be 0 */
int sgLineCollideSphere(sgLine *line, sgSphere *sphere);
int sgLineIntersectAABB(sgLine *line, sgAABB *aabb, float *point);
int sgLineIntersectOBB(sgLine *line, sgOBB *obb, float *point);
int sgLineIntersectPlane(sgLine *line, sgPlane *plane, float *point);
int sgLineIntersectPlaneRatio(sgLine *line, sgPlane *plane, float *u);                  /* u: 0 at the start, 1 at the end */
int sgPlaneIntersectPlane(sgPlane *pa, sgPlane *pb, sgLine *line);
int sgAABBCollidePoint(sgAABB *aabb, float *point);
int sgOBBCollidePoint(sgOBB *obb, float *point);                                       /* does not work, see there */
int sgLineCollideAABB(sgLine *line, sgAABB *aabb);
int sgLineCollideOBB(sgLine *line, sgOBB *obb);
int sgSphereCollideSphere(sgSphere *sphere, sgSphere *sphere_target);
int sgSphereCollideAABB(sgSphere *sphere, sgAABB *aabb);
int sgSphereCollideOBB(sgSphere *sphere, sgOBB *obb);
int sgAABBCollideAABB(sgAABB *box1, sgAABB *box2);
int sgAABBCollideOBB(sgAABB *aabb, sgOBB *obb);
int sgOBBCollideOBB(sgOBB *box1, sgOBB *box2);

/* ---------------------------------------------------------------- sg_polypool.c: a run of polygons, stored behind its own header */

typedef struct {                                             /* named after the functions */
    int n_polygons;
    int polygons_offset;                                     /* from this structure to the first polygon */
} sgPolyPool;

/* ---------------------------------------------------------------- sg_abt.c: a tree of boxes along the axes ("ABT", probably adaptive binary tree)
   Each box has polygons and smaller boxes in it. */

typedef struct sgABTCell {
    float bmax[3];                                           /* 00 */
    int n_children;                                          /* 0c */
    float bmin[3];                                           /* 10 */
    int parent_offset;                                       /* 1c */
    sgPolyPool poly_pool;                                    /* 20 */
    int child_offsets[1];                                    /* 28  from this cell; as many as n_children */
} sgABTCell;

/* ---------------------------------------------------------------- sg_bsp.c: a tree of planes that cuts space into open and solid */

typedef struct sgBSPNode {
    sgPlane plane;                                           /* 00 */
    int positive_offset;                                     /* 10  from this node to the one on the plane's front; 0: nothing there, open space */
    int negative_offset;                                     /* 14  the same for its back; 0: nothing there, solid */
} sgBSPNode;

/* ---------------------------------------------------------------- sg_quadtree.c: finds the balls near a ball
   The tree divides the floor (x and z) into quarters. */

typedef struct sgQTNode { int dummy; } sgQTNode;             /* what the users see; inside it is an sgQTNodeIN */
typedef struct sgQTObject {                                  /* begins every object that is put in the tree */
    sgSphere bounding_ball;                                  /* 00 */
    struct sgQTObject *next;                                 /* 14  in the same node */
    struct sgQTObject *prev;                                 /* 18  not used here */
} sgQTObject;
typedef struct sgQTNodeIN {
    struct sgQTNodeIN *child[2][2];                          /* 00  [x greater than cx][z greater than cz] */
    float half_length;                                       /* 10 */
    float cx, cz;                                            /* 14  the center */
    sgQTObject *objects;                                     /* 1c */
    struct sgQTNodeIN *parent;                               /* 20 */
} sgQTNodeIN;                                                /* 0x24 bytes */

/* ---------------------------------------------------------------- the functions of sg_polygon.c, then those of the four above
   sgPolygonsCollide... call the function set with sgPolygonsHitSetCallback for each polygon that is hit, and always return 0. */

void sgPolygonGetPlane(sgPolygon *poly, sgPlane *plane);
int sgPolygonIntersectLine(sgPolygon *poly, sgLine *line, float *point);
void sgPolygonsHitSetCallback(sgPolygonCallback func);
int sgPolygonsCollideSphere(sgPolygon *poly, int n_polygons, sgSphere *ball);
int sgPolygonCollideSphere(sgPolygon *poly, sgSphere *ball);
int sgPolygonsCollideLine(sgPolygon *poly, int n_polygons, sgLine *line);
float sgPolygonNearestPoint(sgPolygon *poly, float *p, float *near_p);
#define SG_POLYGON_NEAR_CORNER 0                             /* the type of the next one: what of the polygon is nearest */
#define SG_POLYGON_NEAR_EDGE   1
#define SG_POLYGON_NEAR_FACE   2
float sgPolygonNearestPointAndType(sgPolygon *poly, float *p, float *near_p, int *type);

void sgABTTestSphere(sgABTCell *node, sgSphere *ball);       /* read the answer with sgPolyPoolTestResult... */
void sgABTTestLine(sgABTCell *node, sgLine *line);
void sgABTTestLineFirstFrontHit(sgABTCell *node, sgLine *line);
void sgABTTestLineFirstBackHit(sgABTCell *node, sgLine *line);

int sgBSPTestPoint(sgBSPNode *root_node, float *point);      /* 1: in the solid */
sgBSPNode *sgBSPTestLineFirstFrontHit(sgBSPNode *root_node, sgLine *line);   /* the node at whose plane the line first goes into the solid, or 0 */
sgBSPNode *sgBSPTestLineFirstBackHit(sgBSPNode *node, sgLine *line);         /* the same for where it comes out of it */

void sgPolyPoolMakePolygonsFromOBB(sgPolyPool *pool, sgOBB *obb);           /* the box's six faces, where polygons_offset points */
/* The tests add what they hit to a list; empty it first with sgPolyPoolTestResultClear. "First" keeps only the nearest polygon that has the
   line's start in front of it (FrontHit) or behind it (BackHit). All return 0: ask sgPolyPoolTestResultNPolygons. */
int sgPolyPoolTestSphere(sgPolyPool *ppool, sgSphere *ball);
int sgPolyPoolTestLine(sgPolyPool *ppool, sgLine *line);
int sgPolyPoolTestLineFirstFrontHit(sgPolyPool *ppool, sgLine *line);
int sgPolyPoolTestLineFirstBackHit(sgPolyPool *ppool, sgLine *line);
void sgPolyPoolTestResultClear(void);
int sgPolyPoolTestResultNPolygons(void);
sgPolygon *sgPolyPoolTestResultPolygon(int idx);

void sgQTInit(void);
void sgQTQuit(void);
void sgQTSetMallocFunc(void *(*malloc_func)(unsigned int), void (*free_func)(void *));
void sgQTMakeByDepth(float *min_, float *max_, int depth_);                  /* depth_ 0: one node */
sgQTNode *sgQTInsertObject(sgQTObject *object);                              /* keep the node: sgQTRemoveObject wants it */
int sgQTRemoveObject(sgQTNode *node, sgQTObject *object);                    /* 1: removed, 0: was not there */
void sgQTSetTestCallback(int (*func)(sgQTObject *object, sgQTObject *other));
void sgQTTestObject(sgQTObject *object);                                     /* calls that function for every object that may touch it */
int ktAABBIntersect(float *min_a, float *max_a, float *min_b, float *max_b);      /* src/pc/kt_intersect.c */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
