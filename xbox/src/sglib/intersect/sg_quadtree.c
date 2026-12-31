/* sglib/intersect/sg_quadtree.c: a "loose" quad tree. Every node counts as half as large again as its square, so an object goes in the
   smallest node whose enlarged square holds it, and a search only opens nodes whose enlarged square is near. */
#include "sg_intersect.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct QuadTreeWork {
    sgAABB world_box;                                        /* 00 */
    float world_size;                                        /* 20 */
    sgQTNodeIN *nodes;                                       /* 24  the root */
    void *nodework_top;                                      /* 28  the next free node while the tree is made */
    int nodework_size;                                       /* 2c */
    int max_depth;                                           /* 30 */
    int (*judge)(sgQTObject *, sgQTObject *);                /* 34 */
    int (*line_judge)(sgLine *, sgQTObject *);               /* 38 */
    void *(*malloc_func)(unsigned int);                      /* 3c */
    void (*free_func)(void *);                               /* 40 */
} QuadTreeWork;
static QuadTreeWork qt_work;

/* along one axis: does the node, made half as large again, hold the whole ball? */
static __inline int QT_Holds(float c, float size, float x, float r)
{
    if (x - r < c - size) return 0;
    if (x + r > c + size) return 0;
    return 1;
}

// XBOX 0x00026fd0 PC 0x00420d20
static sgQTNodeIN *QT_NodeMake(sgQTNodeIN *parent, float x, float z, int depth)
{
    sgQTNodeIN *node;
    int i, j;
    float halfsize, offset, cx;

    if (depth > qt_work.max_depth) return 0;
    node = qt_work.nodework_top;
    if (!node) return 0;
    qt_work.nodework_top = node + 1;
    node->cx = x;
    node->cz = z;
    node->parent = parent;
    node->objects = 0;
    /* MATCH: itof (sg_math.h, assembly, a name of ours) for the Xbox's stored number and cvtsi2ss; with the plain cast `(float)(2 << depth)`
       this compiler gives 242 bytes against the program's 258 */
    halfsize = qt_work.world_size / itof(2 << depth);
    node->half_length = halfsize;
    offset = halfsize * 0.5f;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            cx = x + (j == 0 ? -offset : offset);
            node->child[j][i] = QT_NodeMake(node, cx, z + (i == 0 ? -offset : offset), depth + 1);
        }
    }
    return node;
}

// XBOX 0x000270e0 PC 0x00420de0
static sgQTNodeIN *QT_NodeObjectInsert(sgQTNodeIN *node, sgQTObject *object)
{
    sgQTNodeIN *child;
    float x = object->bounding_ball.center[0], z = object->bounding_ball.center[2], r = object->bounding_ball.radius;
    float cx, cz, size;

    child = node->child[x <= node->cx ? 0 : 1][z <= node->cz ? 0 : 1];
    if (child) {
        cx = child->cx;
        cz = child->cz;
        size = child->half_length * 1.5f;
        if (QT_Holds(cx, size, x, r) && QT_Holds(cz, size, z, r)) return QT_NodeObjectInsert(child, object);
    }
    object->next = node->objects;
    node->objects = object;
    return node;
}

/* the compiler has put it into sgQTRemoveObject */
static int QT_NodeObjectRemove(sgQTNodeIN *node, sgQTObject *object)
{
    sgQTObject *o, **p;

    p = &node->objects;
    for (o = *p; o; o = *p) {
        if (o == object) {
            *p = o->next;
            return 1;
        }
        p = &o->next;
    }
    return 0;
}

// XBOX 0x000271a0 PC 0x00420ed0
static int QT_NodeObjectJudge(sgQTNodeIN *node, sgQTObject *object)
{
    int i, j;
    float x, z, r, dx, dz, size;
    sgQTObject *o;

    x = object->bounding_ball.center[0];
    dx = sgMathAbsF(node->cx - x);
    z = object->bounding_ball.center[2];
    dz = sgMathAbsF(node->cz - z);
    r = object->bounding_ball.radius;
    size = node->half_length * 1.5f;
    if (dx > size + r || dz > size + r) return 0;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            if (node->child[j][i]) QT_NodeObjectJudge(node->child[j][i], object);
        }
    }
    for (o = node->objects; o; o = o->next) {
        if (o != object) qt_work.judge(object, o);
    }
    return 0;
}

// XBOX 0x00027270 PC 0x00420fa0
void sgQTInit(void)
{
    memset(&qt_work, 0, sizeof(qt_work));
    qt_work.malloc_func = malloc;
    qt_work.free_func = free;
}

// XBOX 0x000272a0 PC 0x00420fd0
void sgQTQuit(void)
{
    if (qt_work.nodes) {
        if (qt_work.free_func) qt_work.free_func(qt_work.nodes);
    }
    qt_work.nodes = 0;
}

// XBOX 0x000272d0 PC 0x00421000
void sgQTSetMallocFunc(void *(*malloc_func)(unsigned int), void (*free_func)(void *))
{
    qt_work.malloc_func = malloc_func;
    qt_work.free_func = free_func;
}

// XBOX 0x000272f0 PC 0x00421020
void sgQTMakeByDepth(float *min_, float *max_, int depth_)
{
    sgVec4 center, size;
    float qt_size;
    int qt_depth, n_nodes, n;

    sgVectorCopy(qt_work.world_box.bmin, min_);
    sgVectorCopy(qt_work.world_box.bmax, max_);
    sgVector3Sub(size, max_, min_);
    sgVector3Scale(center, size, 0.5f);
    sgVector3Add(center, center, min_);
    qt_size = size[0] > size[2] ? size[0] : size[2];
    qt_depth = depth_;
    qt_work.world_size = qt_size;
    qt_work.max_depth = qt_depth;
    printf("QuadTree depth:%d\n", qt_depth);
    n_nodes = 0;
    for (n = 0; n <= qt_work.max_depth; n++) n_nodes += (1 << n) * (1 << n);
    qt_work.nodework_top = qt_work.malloc_func(n_nodes * sizeof(sgQTNodeIN));
    qt_work.nodework_size = n_nodes * sizeof(sgQTNodeIN);
    qt_work.nodes = QT_NodeMake(0, center[0], center[2], 0);
}

// XBOX 0x000273e0 PC 0x00421130
sgQTNode *sgQTInsertObject(sgQTObject *object) { return (sgQTNode *)QT_NodeObjectInsert(qt_work.nodes, object); }

// XBOX 0x00027400 PC 0x00421150
int sgQTRemoveObject(sgQTNode *node, sgQTObject *object)
{
    if (!node) return 0;
    return QT_NodeObjectRemove((sgQTNodeIN *)node, object);
}

// XBOX 0x00027430 PC 0x00421180
void sgQTSetTestCallback(int (*func)(sgQTObject *object, sgQTObject *other)) { qt_work.judge = func; }

// XBOX 0x00027440 PC 0x00421190
void sgQTTestObject(sgQTObject *object)
{
    if (qt_work.judge) QT_NodeObjectJudge(qt_work.nodes, object);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
