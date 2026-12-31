/* sh4/game/enemy/en_collision2.c: two things that have nothing to do with each other. 1. The body of MM, the worm (en_mm.c), as walls of the map: in
   every frame an outline, seen from above, is drawn around the thick lines from bone to bone (EnemyExtendedPolygon), and its sides become polygons
   that the map's collision knows (EnemyMaphitMoves). 2. Capsules on the bones of the ghost with the long hair, which keep the hair out of her body
   (en_pickgirl_hair.c). A frame's tests stand between EnemyLocalHitTestPre and EnemyLocalHitTestPost. Two functions of the prototype, make_box and
   EnemyBlockHitMake, are not in the program: they made a box as walls. */
#include "enemy.h"
#include "sg_utility.h"

static void EnemyLocalHitCheckParents(void *elh);

typedef struct {                            /* a capsule: a bone of its own that hangs on one of the enemy's */
    sgBone bone;                            /* 00 its y axis goes through the capsule */
    float radius;                           /* 70 */
    float height;                           /* 74 from the middle to the center of either end */
    int id;                                 /* 78 */
} EnemyCapsuleSet;                          /* 0x80 bytes */
typedef struct {                            /* the same in the world, for one series of tests */
    float trans[4];                         /* 00 */
    float rot[4];                           /* 10 */
    float radius;                           /* 20 */
    float height;                           /* 24 */
    int padding[2];                         /* 28 */
} EnemyCapsule;                             /* 0x30 bytes */

/* the corners of a box's six sides; each bit of a number is one axis, probably x, y, z. Nobody reads it: it was for make_box */
static const u8 box_vertices[6][4] = { { 0, 2, 6, 4 }, { 2, 3, 7, 6 }, { 3, 1, 5, 7 }, { 1, 0, 4, 5 }, { 0, 1, 3, 2 }, { 5, 4, 6, 7 } };
static int tmp_capsule_number;
static EnemyCapsule *tmp_spr_work;          /* the capsules of the present series of tests; 0: there is none */
static int tmp_hit_count;                   /* nobody reads it */

/* ---------------------------------------------------------------- an outline */

// XBOX 0x0005f0a0 PC 0x0045a470
void EnemyExtendedPolygonConstruct(EnemyExtendedPolygon *pep, int max)
{
    EnemyExtendedPolygonVertex *pv;
    int i;

    pep->work = sgMalloc(0, max * sizeof(EnemyExtendedPolygonVertex));
    if (!pep->work) return;
    pep->top = 0;
    pep->vertex_max = max;
    pep->vertex_number = 0;
    pep->higher = 0.0f;
    pep->lower = 0.0f;
    pv = pep->work;
    for (i = 0; i < max; i++, pv++) pv->next = 0;
}

// XBOX 0x0005f100 PC 0x0045a4c0
void EnemyExtendedPolygonDestruct(EnemyExtendedPolygon *pep)
{
    if (pep->work) {
        sgFree(0, pep->work);
        pep->work = 0;
        pep->top = 0;
        pep->vertex_max = 0;
        pep->vertex_number = 0;
    }
}

/* Does not look whether there is a free one: with more corners than vertex_max, which nobody reads, it goes past the end of the array. */
static EnemyExtendedPolygonVertex *allocate_vertex(EnemyExtendedPolygon *pep)
{
    EnemyExtendedPolygonVertex *pv;

    pv = pep->work;
    while (pv->next) pv++;
    return pv;
}

static void free_vertex(EnemyExtendedPolygon *pep, EnemyExtendedPolygonVertex *pv) { pv->next = 0; }

/* Grows the outline so that pos is inside it. It is a ring of corners, and each side runs from a corner to its `next`. The sign of the cross product
   of the side's direction (dx, dz of its corner) and the way from that corner to pos tells whether pos is inside or outside of the side. */
// XBOX 0x0005f140 PC 0x0045a500
static void add_vertex_in_polygon(EnemyExtendedPolygon *pep, float *pos)
{
    EnemyExtendedPolygonVertex *npv, *pv, *pv2, *tpv;
    int n, i;
    float px, pz, dx, dz;

    px = pos[0];
    pz = pos[2];
    pv = pep->top;
    n = pep->vertex_number;
    if (!n) {
        npv = allocate_vertex(pep);
        if (npv) {
            npv->x = px;
            npv->z = pz;
            npv->dx = 0.0f;
            npv->dz = 0.0f;
            npv->next = npv;
            npv->prev = npv;
            pep->top = npv;
            pep->vertex_number = 1;
        }
        return;
    }
    pv2 = pv;
    do {                                    /* is it there already? */
        if (sgMathAbsF(pv2->x - px) < EPSILON && sgMathAbsF(pv2->z - pz) < EPSILON) return;
        pv2 = pv2->next;
    } while (pv2 != pv);
    npv = allocate_vertex(pep);
    if (!npv) return;
    if (n == 1) {
        pv2 = pv;
    } else {
        pv2 = pv->next;
        dx = px - pv2->x;
        dz = pz - pv2->z;
        if (dx * pv->dz < dz * pv->dx) {    /* outside of this side: back to the first side that it is outside of */
            pv2 = pv;
            do {
                tpv = pv2;
                dx = px - tpv->x;
                pv2 = tpv->prev;
                dz = pz - tpv->z;
            } while (dx * pv2->dz < dz * pv2->dx);
        } else {                            /* inside: on to the first side that it is outside of */
            i = 0;
            do {
                i++;
                if (i >= n) return;
                tpv = pv2;
                pv2 = pv2->next;
                dx = px - pv2->x;
                dz = pz - pv2->z;
            } while (dx * tpv->dz >= dz * tpv->dx);
        }
        pep->top = tpv;
        pv = tpv;
        pv2 = tpv->next;
        dx = pv2->x - px;
        dz = pv2->z - pz;
        while (pv2->dx * dz < pv2->dz * dx) {       /* the points that are inside now */
            tpv = pv2->next;
            free_vertex(pep, pv2);
            pep->vertex_number--;
            dx = tpv->x - px;
            dz = tpv->z - pz;
            pv2 = tpv;
        }
    }
    npv->x = px;
    npv->z = pz;
    npv->dx = pv2->x - px;
    npv->dz = pv2->z - pz;
    npv->next = pv2;
    npv->prev = pv;
    pv->dx = px - pv->x;
    pv->dz = pz - pv->z;
    pv->next = npv;
    pv2->prev = npv;
    pep->vertex_number++;
}

/* Seen from above, a thick line becomes six corners: two at each end and two that stand out in the middle. */
// XBOX 0x0005f330 PC 0x0045a6d0
void EnemyExtendedPolygonAddPrism(EnemyExtendedPolygon *pep, EnemyPrism *pp)
{
    float *pos, *tpos, *dir, *dir2, *dir3;
    float d;

    pos = EnemyScratchAllocate(5);
    tpos = pos + 4;
    dir = pos + 8;
    dir2 = pos + 12;
    dir3 = pos + 16;
    sgVector3Sub(dir, pp->end, pp->top);
    sgVector3Normalize(dir, dir);
    d = sgSquareSum2(dir[0], dir[2]);
    if (d < EPSILON) sgVectorCopy(dir2, sg_vector_unit_x);
    else sgVector3Scale(dir2, dir, sgMathDivSqrtF(1.0f, d));
    dir2[1] = 0.0f;
    dir3[0] = dir2[2];
    dir3[2] = -dir2[0];
    dir3[1] = 0.0f;
    dir3[3] = 0.0f;
    sgVector3Scale(dir2, dir2, sgMathAbsF(dir[1]) * pp->width);
    sgVector3Scale(dir3, dir3, pp->width);

    /* d: 1 if the line is level, 0 if it is upright */
    if (!pep->vertex_number) {              /* the first line. MATCH: the height goes through a local; the prototype lists none */
        float y = pp->top[1];
        pep->lower = y;
        pep->higher = y;
    }
    d *= pp->width;
    pep->higher = sgMathMinF(sgMathMinF(pep->higher, pp->top[1] - d), pp->end[1] - d);
    pep->lower = sgMathMaxF(sgMathMaxF(pep->lower, pp->top[1] + d), pp->end[1] + d);

    sgVector3Sub(tpos, pp->top, dir2);
    sgVector3Add(pos, tpos, dir3);
    add_vertex_in_polygon(pep, pos);
    sgVector3Sub(pos, tpos, dir3);
    add_vertex_in_polygon(pep, pos);
    sgVector3Add(tpos, pp->end, dir2);
    sgVector3Add(pos, tpos, dir3);
    add_vertex_in_polygon(pep, pos);
    sgVector3Sub(pos, tpos, dir3);
    add_vertex_in_polygon(pep, pos);
    sgVector3Add(tpos, pp->top, pp->end);
    sgVector3Scale(tpos, tpos, 0.5f);
    sgVector3Scale(dir3, dir3, 1.4142135f);
    sgVector3Add(pos, tpos, dir3);
    add_vertex_in_polygon(pep, pos);
    sgVector3Sub(pos, tpos, dir3);
    add_vertex_in_polygon(pep, pos);
    EnemyScratchFree(5);
}

/* ---------------------------------------------------------------- ... as walls of the map */

// XBOX 0x0005f610 PC 0x0045aa70
void EnemyMaphitMovesConstruct(EnemyMaphitMoves *pmm)
{
    pmm->listbuffer = 0;
    pmm->n_polygons = 0;
}

// XBOX 0x0005f630 PC 0x0045aa90
void EnemyMaphitMovesDestruct(EnemyMaphitMoves *pmm)
{
    if (pmm->listbuffer) {
        sfMaphitMovesRemove(pmm->id);
        sfMemorySmallFree(pmm->listbuffer);
        pmm->listbuffer = 0;
    }
    pmm->n_polygons = 0;
}

/* One upright polygon of four corners for each side. They are made again only if the number of sides has changed, otherwise their corners are
   moved. */
/* MATCH: the corners go through sgPolygonCorner (sg_intersect.h), as in ev_building0_etc.c; only so does the compiler leave the step to the next
   polygon as late as the Xbox program has it. Corner 3 in the last line needs the plain form: with sgPolygonCorner there too, the step comes
   one store too late (3 instructions differ). In some 500 trials of the corners and the step every equal one had the plain form at this corner. */
// XBOX 0x0005f660 PC 0x0045aac0
void EnemyMaphitMovesSetExtendedPolygon(EnemyMaphitMoves *pmm, EnemyExtendedPolygon *pep, sfMaphitMaterialType mtype)
{
    int i, vn, renew;
    sgPolygon *pp;
    EnemyExtendedPolygonVertex *pv;

    vn = pep->vertex_number;
    if (pmm->n_polygons != vn) {
        renew = 1;
        if (pmm->listbuffer) {
            sfMaphitMovesRemove(pmm->id);
            sfMemorySmallFree(pmm->listbuffer);
        }
        pp = sfMemorySmallAlloc(vn * sizeof(sgPolygonVertex) * 4);
        pmm->listbuffer = pp;
        sgQzero(pp, vn * sizeof(sgPolygonVertex) * 4);
        pmm->n_polygons = vn;
        for (i = 0; i < vn; i++) {
            SG_POLYGON_TAG(pp).next_offset = 4;
            SG_POLYGON_LAST_TAG(pp).flags = 0;
            sfMaphitPolygonSetMaterial(pp, mtype);
            pp = sgPolygonNext(pp);
        }
    } else {
        renew = 0;
    }
    pp = pmm->listbuffer;
    pv = pep->top;
    for (i = 0; i < vn; i++) {
        sgPolygonCorner(pp, 1)->node[1] = sgPolygonCorner(pp, 2)->node[1] = pep->higher;
        sgPolygonCorner(pp, 0)->node[1] = sgPolygonCorner(pp, 3)->node[1] = pep->lower;
        sgPolygonCorner(pp, 0)->node[0] = sgPolygonCorner(pp, 1)->node[0] = pv->x;
        sgPolygonCorner(pp, 0)->node[2] = sgPolygonCorner(pp, 1)->node[2] = pv->z;
        pv = pv->next;
        sgPolygonCorner(pp, 2)->node[0] = sgPolygonCorner(pp, 3)->node[0] = pv->x;
        sgPolygonCorner(pp, 2)->node[2] = pp->vertex[3].node[2] = pv->z;    /* MATCH: see above */
        pp = sgPolygonNext(pp);
    }
    if (renew) pmm->id = sfMaphitMovesEntry(pmm->listbuffer, vn);
}

/* Never called: the pointers in en_mm.c and en_ghost_common.c for which it would be are always 0, as EnemyBlockHitMake is gone. */
// XBOX 0x0005f950 PC 0x0045acf0
void EnemyBlockHitDelete(EnemyBlockHitWork *pbhw)
{
    if (pbhw) {
        sfMaphitMovesRemove(pbhw->id);
        pbhw->id = -1;
        sfMemorySmallFree(pbhw);
    }
}

/* ---------------------------------------------------------------- capsules */

/* a list of capsules for this enemy, which follow its bones when the animation changes */
// XBOX 0x0005fff0 PC 0x0045b440
EnemyLocalHitWork *EnemyLocalHitWorkNew(sfObj *obj)
{
    EnemyObjHook2 *phook;
    EnemyLocalHitWork *elh;

    phook = EnemyObjHook2WorkAllocate(obj);
    if (!phook) return 0;
    elh = sfMemorySmallAlloc(sizeof(EnemyLocalHitWork));
    if (!elh) return 0;
    sfAllocateListConstruct(&elh->capsules, sizeof(EnemyCapsuleSet));
    elh->id = 0;
    EnemyObjEntryAnimeChangeHook2(obj, phook, EnemyLocalHitCheckParents, elh);
    return elh;
}

// XBOX 0x0005f980 PC 0x0045ad20
void EnemyLocalHitWorkDelete(EnemyLocalHitWork *elh)
{
    EnemyCapsuleSet *pc;

    if (!elh) return;
    pc = sfAllocateListTop(&elh->capsules);
    while (pc) {
        sgBoneDestruct(&pc->bone);
        pc = sfAllocateListNext(&elh->capsules, pc);
    }
    sfAllocateListAllDestruct(&elh->capsules);
    sfMemorySmallFree(elh);
}

// XBOX 0x0005f9d0 PC 0x0045ad70
int EnemyLocalHitCapsuleNew(EnemyLocalHitWork *elh)
{
    EnemyCapsuleSet *pc;
    int id;

    if (!elh) return 0;
    pc = sfAllocateListAllocate(&elh->capsules);
    if (!pc) return 0;
    id = ++elh->id;
    sgBoneConstruct(&pc->bone);
    pc->id = id;
    pc->radius = 0.0f;
    pc->height = 0.0f;
    return id;
}

static EnemyCapsuleSet *get_capsule(EnemyLocalHitWork *elh, int id)
{
    EnemyCapsuleSet *pc;

    if (!elh || !id) return 0;
    pc = sfAllocateListTop(&elh->capsules);
    while (pc) {
        if (pc->id == id) break;
        pc = sfAllocateListNext(&elh->capsules, pc);
    }
    return pc;
}

/* pos1 and pos2: the centers of its two ends, relative to the bone `parent`; parent 0: in the world */
// XBOX 0x0005fa20 PC 0x0045adc0
void EnemyLocalHitCapsuleSet(EnemyLocalHitWork *elh, int id, sgBone *parent, float *pos1, float *pos2, float radius)
{
    EnemyCapsuleSet *pc;
    sgVec4 tpos, vec, rot;

    pc = get_capsule(elh, id);
    if (!pc) return;
    sgBoneSetParent(&pc->bone, parent);
    sgVector3Sub(vec, pos2, pos1);
    sgVector3Scale(vec, vec, 0.5f);
    sgVector3Add(tpos, pos1, vec);
    EnemyCalcRotLowerVector(rot, vec);
    if (parent) {
        sgBoneSetLocalTrans(&pc->bone, tpos);
        sgBoneSetLocalRot(&pc->bone, rot);
    } else {
        sgBoneSetAbsTrans(&pc->bone, tpos);
        sgBoneSetAbsRot(&pc->bone, rot);
    }
    pc->radius = radius;
    pc->height = sgVector3Length(vec);
}

/* the enemy goes over to another skeleton (EnemyObjEntryAnimeChangeHook2) */
// XBOX 0x0005fb20 PC 0x0045af00
static void EnemyLocalHitCheckParents(void *elh)
{
    EnemyCapsuleSet *pc;
    sfAllocateList *plist;
    sgBone *parent, *nparent;

    plist = &((EnemyLocalHitWork *)elh)->capsules;
    pc = sfAllocateListTop(plist);
    while (pc) {
        parent = sgBoneParent(&pc->bone);
        nparent = EnemyAnimeCheckBones(parent);
        if (nparent && nparent != parent) sgBoneReplaceParent(&pc->bone, nparent);
        pc = sfAllocateListNext(plist, pc);
    }
}

/* Pushes a ball at pos out of the capsule, 0.125 further than needed; returns 1 if it had to. ppos: where the ball was before. If since then it has
   gone past the capsule's axis, it comes out sideways and not on the far side; at the round ends ppos is not looked at. */
// XBOX 0x0005fb70 PC 0x0045af50
static int hittest_capsule(EnemyCapsule *ptc, float *pos, float radius, float *ppos)
{
    float *vec, *vec2, *rot;
    float h, d, y, s, r;
    int rv;

    rv = 0;
    vec = EnemyScratchAllocate(3);
    vec2 = vec + 4;
    rot = vec + 8;
    sgVector3Sub(vec, pos, ptc->trans);
    sgVectorAbs(vec2, vec);
    h = ptc->height;
    r = radius + ptc->radius;
    d = r + h;
    if (vec2[0] >= d || vec2[1] >= d || vec2[2] >= d) goto end;

    /* near enough: now as the capsule sees it, with its axis along y */
    sgQuatConjugate(rot, ptc->rot);
    sgQuatMulVector(vec, rot, vec);
    d = sgSquareSum2(vec[0], vec[2]);
    if (d >= r * r) goto end;
    y = sgMathAbsF(vec[1]) - h;
    if (y > 0.0f) {                         /* at one of the round ends */
        d = sgSquareSum3(vec[0], y, vec[2]);
        if (d >= r * r) goto end;
        d = sgMathDivSqrtF(r + 0.125f, d);
        if (vec[1] < 0.0f) h = -h;
        vec[1] -= h;
        sgVector3Scale(vec, vec, d);
        vec[1] += h;
    } else {
        sgVector3Sub(vec2, ppos, ptc->trans);
        sgQuatMulVector(vec2, rot, vec2);
        if (vec[0] * vec2[0] + vec[2] * vec2[2] < 0.0f) {
            if (vec[0] * vec2[2] - vec[2] * vec2[0] < 0.0f) {
                vec[0] = -vec2[2];
                vec[2] = vec2[0];
            } else {
                vec[0] = vec2[2];
                vec[2] = -vec2[0];
            }
            d = sgSquareSum2(vec2[0], vec2[2]);
        }
        s = sgMathDivSqrtF(r + 0.125f, d);
        vec[0] *= s;
        vec[2] *= s;
    }
    sgQuatMulVector(vec, ptc->rot, vec);
    sgVector3Add(pos, ptc->trans, vec);
    rv = 1;
end:
    EnemyScratchFree(3);
    return rv;
}

/* works out where the capsules are now */
// XBOX 0x0005fe60 PC 0x0045b290
void EnemyLocalHitTestPre(EnemyLocalHitWork *elh)
{
    EnemyCapsuleSet *pc;
    EnemyCapsule *pct;
    int cn;

    if (!elh) return;
    cn = sfAllocateListNumber(&elh->capsules);
    if (!cn) return;
    tmp_spr_work = sgMalloc(0, cn * sizeof(EnemyCapsule));
    tmp_capsule_number = cn;
    pc = sfAllocateListTop(&elh->capsules);
    pct = tmp_spr_work;
    while (pc) {
        sgBoneGetAbsTrans(&pc->bone, pct->trans);
        sgBoneGetAbsRot(&pc->bone, pct->rot);
        pct->radius = pc->radius;
        pct->height = pc->height;
        pc = sfAllocateListNext(&elh->capsules, pc);
        pct++;
    }
    tmp_hit_count = 0;
}

/* Returns 1 if the ball touched a capsule. after_pos: where it is when it is free, or after five pushes (may be 0). ppos: where it was before. */
// XBOX 0x0005fef0 PC 0x0045b320
int EnemyLocalHitTestSphere(float *center, float radius, float *ppos, float *after_pos)
{
    EnemyCapsule *pct;
    float *tpos;
    int cn, i, count;

    if (after_pos) sgVectorCopy(after_pos, center);
    if (!tmp_spr_work) return 0;
    tpos = EnemyScratchAllocate(1);
    sgVectorCopy(tpos, center);
    count = 0;
    pct = tmp_spr_work;
    cn = tmp_capsule_number;
    i = 0;
    while (i < cn) {
        if (hittest_capsule(pct, tpos, radius, ppos)) {
            count++;                        /* it has moved: ask all of them again */
            if (count >= 5) break;
            i = 0;
            pct = tmp_spr_work;
        } else {
            i++;
            pct++;
        }
    }
    if (after_pos) sgVectorCopy(after_pos, tpos);
    EnemyScratchFree(1);
    tmp_hit_count += count;
    return count > 0;
}

// XBOX 0x0005ffc0 PC 0x0045b410
void EnemyLocalHitTestPost(void)
{
    if (tmp_spr_work) {
        sgFree(0, tmp_spr_work);
        tmp_spr_work = 0;
        tmp_capsule_number = 0;
    }
}

/* XBOX: the PC program has its real copy of sgVectorAbs (sg_math.h) with this file's functions (PC 0x45a410). The Xbox program has none:
   the only function of the game's code that begins with its instructions is sgVector3Abs of sg_vector.c at 0x28520, which copies the
   fourth number (searched by bytes). */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
