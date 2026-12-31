/* sh4/sys/geometry/collision/sf_cld.c: which things touch each other (see sf_collision.h) */
#include "sf_collision.h"
#include "sg_utility.h"
#include "sys_apps.h"

#define HIT_PART_MAX 0x100
#define HIT_OBJECT_MAX 0xe0
static struct {                                              /* the last test's question and answer; the fields' names are ours */
    sfCldPart *parts[HIT_PART_MAX];                          /* 000 */
    sfCldObject *objects[HIT_OBJECT_MAX];                    /* 400 */
    int n_parts;                                             /* 780 */
    int n_objects;                                           /* 784 */
    u32 part_idx;                                            /* 788 */
    u32 kind;                                                /* 78c */
} hit_work;
static int cld_init_ok = 0;
static int tree_build = 0;

/* ab becomes a ball around a and b; ab may be one of them */
// PC 0x00560ca0
static void MakeBoundingBall(sgSphere *ab, sgSphere *a, sgSphere *b)
{
    sgVec4 v0, v1, v, h;
    float r;
    sgSphere *b_s, *b_b;                                     /* the smaller and the bigger one */

    if (a->radius > b->radius) {
        b_b = a;
        b_s = b;
    } else {
        b_s = a;
        b_b = b;
    }
    sgVector3Sub(v, b_b->center, b_s->center);
    r = sgVector3Dot(v, v);
    if (r < 0.001f) {
        *ab = *b_b;
    } else {
        sgVector3Normalize(v0, v);
        sgVector3Scale(v, v0, b_b->radius);
        sgVector3Add(h, b_b->center, v);
        sgVector3Scale(v, v0, b_s->radius);
        sgVector3Sub(v1, b_s->center, v);
        sgVector3Sub(v, v1, b_b->center);
        r = sgVector3Dot(v, v);
        if (r <= b_b->radius * b_b->radius) {
            *ab = *b_b;
        } else {
            sgVector3Add(v, h, v1);
            sgVector3Scale(ab->center, v, 0.5f);
            sgVector3Sub(v, v1, h);
            r = sgVector3Dot(v, v);
            ab->radius = sgMathSqrtF(r) * 0.5f;
        }
    }
}

// PC 0x00560eb0
void sfCldObjectConstruct(sfCldObject *cld_object) { sgQzero(cld_object, sizeof(*cld_object)); }

// PC 0x00561340
void sfCldObjectDestruct(sfCldObject *cld_object)
{
    sfCldRemoveObject(cld_object);
    sfCldObjectSetNParts(cld_object, 0);
}

// PC 0x00560ec0
void sfCldObjectSetNParts(sfCldObject *cld_object, int n_parts)
{
    int i;
    sfCldPart *part;

    i = cld_object->n_parts;
    if (i > n_parts) {
        for (i = n_parts; (u32)i < cld_object->n_parts; i++) {
            cld_object->parts[i]->parent_cld = 0;
            sfCldBufferPartFree(cld_object->parts[i]);
            cld_object->parts[i] = 0;
        }
    } else {
        for (; i < n_parts; i++) {
            part = sfCldBufferPartAllocate();
            if (!part) {
                n_parts = i;
                break;
            }
            sfCldPartConstruct(part);
            cld_object->parts[i] = part;
            part->parent_cld = cld_object;
        }
    }
    cld_object->n_parts = n_parts;
}

// PC 0x00560f60
sfCldObject *sfCldObjectFromPart(sfCldPart *cld_part)
{
    if (!cld_part) return 0;
    return cld_part->parent_cld;
}

// PC 0x00561370
void sfCldObjectUpdate(sfCldObject *cld_object)
{
    int i;

    for (i = 0; (u32)i < cld_object->n_parts; i++) sfCldPartUpdate(sfCldObjectPart(cld_object, i));
    sfCldObjectUpdateBoundingVolume(cld_object);
    if (cld_object->stay_node) {
        sfCldRemoveObject(cld_object);
        sfCldEntryObject(cld_object);
    }
}

// PC 0x00560f70
void sfCldObjectUpdateBoundingVolume(sfCldObject *cld_object)
{
    int i;
    __declspec(align(16)) sgSphere ball;

    if (cld_object->n_parts == 0) return;
    sfCldPartMakeSphere(sfCldObjectPart(cld_object, 0), &cld_object->tree_object.bounding_ball);
    for (i = 1; (u32)i < cld_object->n_parts; i++) {
        sfCldPartMakeSphere(sfCldObjectPart(cld_object, i), &ball);
        MakeBoundingBall(&cld_object->tree_object.bounding_ball, &cld_object->tree_object.bounding_ball, &ball);
    }
}

static __inline sfCldPart *HitWorkPart(int idx) { return hit_work.parts[idx]; }
static __inline sfCldObject *HitWorkObject(int idx) { return hit_work.objects[idx]; }
static __inline void HitWorkAddPart(sfCldPart *part) { if (hit_work.n_parts < HIT_PART_MAX) hit_work.parts[hit_work.n_parts++] = part; }
static __inline void HitWorkAddObject(sfCldObject *object) { if (hit_work.n_objects < HIT_OBJECT_MAX) hit_work.objects[hit_work.n_objects++] = object; }

// PC 0x00560ff0
static int JudgePartKindAND(sfCldPart *test_part, sfCldObject *target, int kind)
{
    int j;
    int hit = 0;

    for (j = 0; (u32)j < target->n_parts; j++) {
        sfCldPart *part = sfCldObjectPart(target, j);
        if ((kind & sfCldPartKind(part)) && sfCldPartJudge(test_part, part)) {
            HitWorkAddPart(part);
            hit = 1;
        }
    }
    return hit;
}

/* called by the tree for every object near the tester */
// PC 0x00561080
static int JudgeFunc(sgQTObject *test_object_, sgQTObject *target_)
{
    sfCldObject *test_object = (sfCldObject *)test_object_;
    sfCldObject *target = (sfCldObject *)target_;
    int hit = 0;
    int i;

    for (i = 0; (u32)i < test_object->n_parts; i++) hit |= JudgePartKindAND(sfCldObjectPart(test_object, i), target, hit_work.kind);
    if (hit) HitWorkAddObject(target);
    return 0;
}

// PC 0x005610f0
static int JudgeFunc_Part(sgQTObject *test_object_, sgQTObject *target_)
{
    sfCldObject *test_object = (sfCldObject *)test_object_;
    sfCldObject *target = (sfCldObject *)target_;
    int hit;

    hit = JudgePartKindAND(sfCldObjectPart(test_object, hit_work.part_idx), target, hit_work.kind);
    if (hit) HitWorkAddObject(target);
    return 0;
}

// PC 0x00561150
void sfCldInit(void)
{
    sgQTInit();
    sgQTSetMallocFunc(sfMemoryStackAlloc, 0);
    sfCldBufferInit();
    cld_init_ok = 1;
}

// PC 0x00561180
void sfCldQuit(void)
{
    if (tree_build) {
        sgQTQuit();
        tree_build = 0;
    }
    cld_init_ok = 0;
}

// PC 0x005611b0
void sfCldBuild(float *bmin, float *bmax, u32 depth)
{
    if (tree_build) {
        sgQTQuit();
        sgQTInit();
        sgQTSetMallocFunc(sfMemoryStackAlloc, 0);
    }
    tree_build = 1;
    sgQTMakeByDepth(bmin, bmax, depth);
}

// PC 0x005611f0
void sfCldDestroy(void)
{
    if (tree_build) {
        tree_build = 0;
        sgQTQuit();
        sgQTInit();
        sgQTSetMallocFunc(sfMemoryStackAlloc, 0);
    }
}

// PC 0x005613e0
void sfCldEntryObject(sfCldObject *cld_object)
{
    if (cld_object->stay_node) {
        sgQTRemoveObject(cld_object->stay_node, &cld_object->tree_object);
        cld_object->stay_node = 0;
    }
    sfCldObjectUpdate(cld_object);
    cld_object->stay_node = sgQTInsertObject(&cld_object->tree_object);
}

// PC 0x00561220
void sfCldRemoveObject(sfCldObject *cld_object)
{
    if (cld_object->stay_node) {
        sgQTRemoveObject(cld_object->stay_node, &cld_object->tree_object);
        cld_object->stay_node = 0;
    }
}

// PC 0x00561240
int sfCldTestObject(sfCldObject *cld_test_object)
{
    hit_work.n_parts = 0;
    hit_work.n_objects = 0;
    if (!tree_build) return 0;
    hit_work.kind = -1;
    sgQTSetTestCallback(JudgeFunc);
    sgQTTestObject(&cld_test_object->tree_object);
    return hit_work.n_objects;
}

// PC 0x00561280
int sfCldTestObjectByKindAND(sfCldObject *cld_test_object, u32 kind)
{
    hit_work.n_parts = 0;
    hit_work.n_objects = 0;
    if (!tree_build) return 0;
    hit_work.kind = kind;
    sgQTSetTestCallback(JudgeFunc);
    sgQTTestObject(&cld_test_object->tree_object);
    return hit_work.n_objects;
}

// PC 0x005612c0
int sfCldTestObjectPartByKindAND(sfCldObject *cld_test_object, int part_idx, u32 kind)
{
    hit_work.n_parts = 0;
    hit_work.n_objects = 0;
    hit_work.part_idx = part_idx;
    hit_work.kind = kind;
    sgQTSetTestCallback(JudgeFunc_Part);
    sgQTTestObject(&cld_test_object->tree_object);
    return hit_work.n_objects;
}

// PC 0x00561300
int sfCldTestResultNObjects(void) { return hit_work.n_objects; }
// PC 0x00561310
sfCldObject *sfCldTestResultObject(int idx) { return HitWorkObject(idx); }
// PC 0x00561320
int sfCldTestResultNParts(void) { return hit_work.n_parts; }
// PC 0x00561330
sfCldPart *sfCldTestResultPart(int idx) { return HitWorkPart(idx); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
