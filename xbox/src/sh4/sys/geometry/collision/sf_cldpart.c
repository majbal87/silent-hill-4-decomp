/* sh4/sys/geometry/collision/sf_cldpart.c: one shape of a thing: where it is, and whether it touches another one (see sf_collision.h) */
#include "sf_collision.h"
#include "sg_utility.h"
/* XBOX: not optimized, as all six files of this folder (sf_cld.c says how that is known) */
#pragma optimize("", off)

static int sfCldLineSphare(sfCldBody *body, sfCldBody *target);
static int sfCldLineAABB(sfCldBody *body, sfCldBody *target);
static int sfCldLineOBB(sfCldBody *body, sfCldBody *target);
static int sfCldSphereSphere(sfCldBody *body, sfCldBody *target);
static int sfCldSphereAABB(sfCldBody *body, sfCldBody *target);
static int sfCldSphereOBB(sfCldBody *body, sfCldBody *target);
static int sfCldAABBAABB(sfCldBody *body, sfCldBody *target);
static int sfCldAABBOBB(sfCldBody *body, sfCldBody *target);
static int sfCldOBBOBB(sfCldBody *body, sfCldBody *target);

/* [the lower type][the higher type]. In the world an offset AABB is an AABB. Two lines never touch */
static int (*judge_func_table[7][8])(sfCldBody *body, sfCldBody *target) = {
    { 0 },
    { 0, 0, sfCldLineSphare, sfCldLineAABB, sfCldLineAABB, sfCldLineOBB },
    { 0, 0, sfCldSphereSphere, sfCldSphereAABB, sfCldSphereAABB, sfCldSphereOBB },
    { 0, 0, 0, sfCldAABBAABB, sfCldAABBAABB, sfCldAABBOBB },
    { 0, 0, 0, 0, sfCldAABBAABB, sfCldAABBOBB },
    { 0, 0, 0, 0, 0, sfCldOBBOBB }
};

// XBOX 0x0015cd60 PC 0x005614e0
void sfCldPartConstruct(sfCldPart *cld_part)
{
    if (!cld_part) return;
    sgQzero(cld_part, sizeof(*cld_part));
}

/* a plain AABB cannot be moved: it stays as it is */
// XBOX 0x0015cd80 PC 0x00561500
void sfCldPartUpdateByMatrix(sfCldPart *cld_part, float lwm[4][4])
{
    sfCldBody *local, *world;
    sgVec4 v;

    if (!cld_part) return;
    local = &cld_part->local_hit;
    world = &cld_part->world_hit;
    switch (sfCldPartType(cld_part)) {
    case SF_CLD_TYPE_LINE:
        sgMatrixRotTransVector3(world->line.start, lwm, local->line.start);
        sgMatrixRotTransVector3(world->line.end, lwm, local->line.end);
        break;
    case SF_CLD_TYPE_SPHERE:
        sgMatrixRotTransVector3(world->sphere.center, lwm, local->sphere.center);
        world->sphere.radius = local->sphere.radius;
        break;
    case SF_CLD_TYPE_OFFSET_AABB:
        sgMatrixRotTransVector3(v, lwm, local->offset_aabb.offset);
        sgVector3Add(world->aabb.bmin, v, local->aabb.bmin);
        sgVector3Add(world->aabb.bmax, v, local->aabb.bmax);
        break;
    case SF_CLD_TYPE_OBB:
        sgMatrixMul(world->obb.mat, lwm, local->obb.mat);
        sgVectorCopy(world->obb.half_w, local->obb.half_w);
        break;
    }
}

// XBOX 0x0015ceb0 PC 0x005615f0
void sfCldPartUpdate(sfCldPart *cld_part)
{
    sgMat4 lwm;
    sgVec4 q, t;

    if (!cld_part) return;
    if (!cld_part->parent) return;
    sgBoneGetAbsRot(cld_part->parent, q);
    sgBoneGetAbsTrans(cld_part->parent, t);
    sgMatrixFromQuat(lwm, q);
    sgVectorCopy(lwm[3], t);
    lwm[3][3] = 1.0f;
    sfCldPartUpdateByMatrix(cld_part, lwm);
}

// XBOX 0x0015cf40 PC 0x00561680
void sfCldPartGetCenter(sfCldPart *cld_part, float *v)
{
    sfCldBody *world;

    if (!cld_part) return;
    world = &cld_part->world_hit;
    switch (sfCldPartType(cld_part)) {
    case SF_CLD_TYPE_LINE:
        sgVector3Add(v, world->line.end, world->line.start);
        sgVector3Scale(v, v, 0.5f);
        break;
    case SF_CLD_TYPE_AABB:
    case SF_CLD_TYPE_OFFSET_AABB:
        sgVector3Add(v, world->aabb.bmax, world->aabb.bmin);
        sgVector3Scale(v, v, 0.5f);
        break;
    case SF_CLD_TYPE_SPHERE:
        sgVectorCopy(v, world->sphere.center);
        break;
    case SF_CLD_TYPE_OBB:
        sgVectorCopy(v, world->obb.mat[3]);
        break;
    }
}

// XBOX 0x0015d020 PC 0x00561710
void sfCldPartMakeSphere(sfCldPart *cld_part, sgSphere *sphere)
{
    sfCldBody *world;
    sgVec4 v;
    sgVec4 p;                                                /* MATCH: nothing uses this and q. The Xbox function's frame has 16 bytes more above v and 4 below */
    float q;                                                 /* world; the compiler places a local by its name, and these names (ours) come there */

    if (!cld_part) return;
    world = &cld_part->world_hit;
    switch (sfCldPartType(cld_part)) {
    case SF_CLD_TYPE_LINE:
        sgVector3Add(v, world->line.end, world->line.start);
        sgVector3Scale(sphere->center, v, 0.5f);
        sgVector3Sub(v, world->line.end, sphere->center);
        sphere->radius = sgMathSqrtF(sgVector3Dot(v, v));
        break;
    case SF_CLD_TYPE_AABB:
    case SF_CLD_TYPE_OFFSET_AABB:
        sgVector3Add(v, world->aabb.bmax, world->aabb.bmin);
        sgVector3Scale(sphere->center, v, 0.5f);
        sgVector3Sub(v, world->aabb.bmax, sphere->center);
        sphere->radius = sgMathSqrtF(sgVector3Dot(v, v));
        break;
    case SF_CLD_TYPE_SPHERE:
        sgVectorCopy(sphere->center, world->sphere.center);
        sphere->radius = world->sphere.radius;
        break;
    case SF_CLD_TYPE_OBB:
        sgVectorCopy(sphere->center, world->obb.mat[3]);
        sphere->radius = sgMathSqrtF(sgVector3Dot(world->obb.half_w, world->obb.half_w));
        break;
    default:
        sgVectorCopy(sphere->center, sg_vector_unit_w);
        sphere->radius = 0.0f;
        break;
    }
}

// XBOX 0x0015d1d0 PC 0x00561910
static int sfCldLineSphare(sfCldBody *body, sfCldBody *target) { return sgLineCollideSphere(&body->line, &target->sphere); }
// XBOX 0x0015d1f0 PC 0x00561920
static int sfCldLineAABB(sfCldBody *body, sfCldBody *target) { return sgLineCollideAABB(&body->line, &target->aabb); }
// XBOX 0x0015d210 PC 0x00561930
static int sfCldLineOBB(sfCldBody *body, sfCldBody *target) { return sgLineCollideOBB(&body->line, &target->obb); }
// XBOX 0x0015d230 PC 0x00561940
static int sfCldSphereSphere(sfCldBody *body, sfCldBody *target) { return sgSphereCollideSphere(&body->sphere, &target->sphere); }
// XBOX 0x0015d250 PC 0x00561950
static int sfCldSphereAABB(sfCldBody *body, sfCldBody *target) { return sgSphereCollideAABB(&body->sphere, &target->aabb); }
// XBOX 0x0015d270 PC 0x00561960
static int sfCldSphereOBB(sfCldBody *body, sfCldBody *target) { return sgSphereCollideOBB(&body->sphere, &target->obb); }
// XBOX 0x0015d290 PC 0x00561970
static int sfCldAABBAABB(sfCldBody *body, sfCldBody *target) { return sgAABBCollideAABB(&body->aabb, &target->aabb); }
// XBOX 0x0015d2b0 PC 0x00561980
static int sfCldAABBOBB(sfCldBody *body, sfCldBody *target) { return sgAABBCollideOBB(&body->aabb, &target->obb); }
// XBOX 0x0015d2d0 PC 0x00561990
static int sfCldOBBOBB(sfCldBody *body, sfCldBody *target) { return sgOBBCollideOBB(&body->obb, &target->obb); }

// XBOX 0x0015d2f0 PC 0x005619a0
int sfCldPartJudge(sfCldPart *test_part, sfCldPart *target)
{
    sfCldType type_a, type_b;

    int (*judge)(sfCldBody *, sfCldBody *);
    int ret;
    if (!test_part) return 0;
    if (!target) return 0;
    type_a = sfCldPartType(test_part);
    type_b = sfCldPartType(target);
    if (type_a <= type_b) {
        judge = judge_func_table[type_a][type_b];
        if (!judge) return 0;
        ret = judge(&test_part->world_hit, &target->world_hit);
    } else {
        judge = judge_func_table[type_b][type_a];
        if (!judge) return 0;
        ret = judge(&target->world_hit, &test_part->world_hit);
    }
    return ret;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
