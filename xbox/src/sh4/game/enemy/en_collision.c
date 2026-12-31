/* sh4/game/enemy/en_collision.c: enemies as things that bump into walls, people and each other, and what enemies ask about the map around them.
   An enemy with an EnemyCollision enters itself each frame with the way it wants to go (EnemyClAddMove, EnemyClExecMove); EnemyCollide then moves
   all of them at once. One of its parts, the "move part", is the ball that must stay out of walls and others; the other parts are there for the
   others to bump into (CLD_KIND_ENEMY_BODY) or to be damaged (CLD_KIND_ENEMY_TARGET).
   The second half answers questions: is there a wall between two places, what is under one, is this a staircase, which way is free. */
#include "enemy.h"
#include "gamemain.h"
#include "sg_utility.h"
#include "sg_light.h"

#define FLOAT_BIG 1.7014118e38f             /* greater than any distance */

/* EnemyClMapHitCache.type: the function that asked */
#define CACHE_ANY_WALL   0                  /* check_hit_line */
#define CACHE_NO_THROUGH 1                  /* check_hit_line2 */

/* EnemyCollisionWork.player_only: whom check_hit_chara_sphere looks for */
#define CHARA_ALL          0                /* Henry, Cynthia and the enemies; only the enemies while player_ignore is 1. If Eileen
                                                   (CLD_KIND_ENEMY_BODY) is the nearest, the answer is nobody: EnemyClGetHitPos leaves her out */
#define CHARA_PEOPLE       1
#define CHARA_ENEMY_TARGET 2                /* the parts of enemies that can be damaged */

/* What get_near_poly_data (a line) and ..._s (a ball) return. The first gives no EDGE */
#define NEAR_POLY_NONE 0
#define NEAR_POLY_FACE 1                    /* the line hits it; of a ball: it lies straight before the ball's middle */
#define NEAR_POLY_EDGE 2                    /* it lies beside the middle: the ball only touches its edge */

/* calc_repel_aabb and ..._obb: `f` has a bit for each axis on which the ball's middle lies outside the box ... */
#define OUTSIDE_X 1
#define OUTSIDE_Y 2
#define OUTSIDE_Z 4
/* ... but in the switch 3 and 4 change places, so that afterwards all below OUT_EDGE_XY are faces, and the others edges and corners */
#define OUT_FACE_Z  3
#define OUT_EDGE_XY 4

/* EnemyClBackupBoneNumber: instead of the number of a bone */
#define PART_BONE_ROOT (-1)                 /* the part hangs on the character's root, which EnemyObjGetCharaBone gives for any number below 0 */
#define PART_BONE_NONE (-2)                 /* it hangs on no bone of this character: its parent is not changed */

static void EnemyClPartTransferBonesParents(void *work);

/* ---------------------------------------------------------------- what only this file knows */

typedef struct {                            /* an answer that is kept, because the same line is often asked for again */
    EnemyClHitResult result;                /* 00 */
    float start[3];                         /* 30 */
    int type;                               /* 3c CACHE_... */
    float end[3];                           /* 40 */
    int lru;                                /* 4c 0: free, 1: just stored or found; counts up when another one is found again, not when one is
                                                   stored; the highest is replaced */
} EnemyClMapHitCache;                       /* 0x50 bytes */
typedef enum { EN_CL_HTYPE_NOHIT, EN_CL_HTYPE_NORMAL, EN_CL_HTYPE_GRAZE } EnClType;
/* GRAZE: an edge or a corner of a box, or a ball whose two directions in calc_repel differ by more than 90 degrees; NORMAL: any other hit. Both have
   the same effect in the end. A polygon never gives GRAZE (get_polydata) */
typedef struct {                            /* how a ball touches one polygon */
    sgVec4 cpos;                            /* 00 the point of the polygon that the ball touches. Nobody reads it */
    sgPlane  plane;                          /* 10 */
    float dist;                             /* 20 from the ball's middle to the plane */
    float push;                             /* 24 how far to move along the plane's direction to be free */
    sgPolygon *poly;                        /* 28 */
    EnClType htype;                         /* 2c */
} EnClColis;                                /* 0x30 bytes */
typedef struct {                            /* how a ball touches another shape */
    sgVec4 cpos;                            /* 00 where. Set only for a ball against a ball, and nobody reads it */
    sgVec4 repel;                           /* 10 how to move the ball so that it is free */
    EnClType htype;                         /* 20 */
} EnClColisChara;                           /* 0x24 bytes */
typedef struct {                            /* for sort_data */
    EnemyCollision *pcld;                   /* 0 */
    int priority;                           /* 4 */
    float move_dist;                        /* 8 the square of how far it wants to go */
} EnemyCollisionTmp;
typedef __declspec(align(16)) struct {      /* a part of one of the people as it was before EnemyCollide changed it */
    sfCldBody original;                     /* 00 */
    sfCldPart *part;                        /* 50 */
    sgBone *parent;                         /* 54 */
    int player;                             /* 58 EnemyPlayerType */
} EnClPlayerPart;                           /* 0x60 bytes, rounded up */
typedef struct {
    EnemyClMapHitCache hit_cache[16];       /* 000 */
    EnemyClHitResult tmp_result[4];         /* 500 for EnemyClHitResultTmpNew */
    sfCldObject *testobj;                   /* 5c0 these three only during EnemyCollide: the ball that is tested, ... */
    sfCldObject *camobj;                    /* 5c4 ... the camera ... */
    sfCldObject *donotenterareaobj;         /* 5c8 ... and the places where no enemy may go */
    EnemyMeasureResult my_floor;            /* 5cc the last answer of EnemyMeasureMyFloor ... */
    sfObj *my_floor_obj;                    /* 5f8 ... and for whom it was */
    EnemyCollision *colli_top;              /* 5fc the enemies that move in this frame */
    sfAllocateList result_list;             /* 600 always empty: nobody puts anything in */
    void *tmp;                              /* 60c the table of EnemyClBackupBoneNumber */
    EnClColis *tmp_ecc;                     /* 610 the polygon that hit_test_map pushes the ball away from ... */
    EnClColis *tmp_ecc2;                    /* 614 ... and the one that is just being looked at */
    short polygon_vertices;                 /* 618 how many corners the last polygon_copy has */
    int number;                             /* 61c how many enemies are in colli_top */
    sfAllocateList player_cld_part_list;    /* 620 */
    int player_only;                        /* 62c CHARA_... */
    int player_ignore;                      /* 630 1: CHARA_ALL leaves Henry and Cynthia out (EnemyClIgnorePlayer) */
    int polygon_check_type;                 /* 634 EN_CL_POLY_... */
    sgPolygon *lasthit_poly;                /* 638 see EnemyClGetLastHitPolygon */
    sgPlane lasthit_plane;    /* 63c */
} EnemyCollisionWork;                       /* 0x64c bytes */

static const float stungun_light_color[4] = { 0.7f, 0.85f, 1.0f, 1.0f };     /* the flash of the stun gun (player_battle_general.c) */
static EnemyCollisionWork en_cl_work;

static __inline int cl_min(int a, int b) { return a < b ? a : b; }

/* These two return 1 if a polygon counts in a test of this type (EN_CL_POLY_...). Of the materials only EXISTENCE is ever asked for, of
   the slopes only FLOOR. */
static __inline int check_polygon_material(int type, sgPolygon *pp)
{
    switch (type & 7) {
    case EN_CL_POLY_EXISTENCE: return EnemyMapPolygonIsExistence(pp);
    case EN_CL_POLY_CAN_CATCH: return EnemyMapPolygonCanCatch(pp);
    case EN_CL_POLY_NO_THROUGH: return EnemyMapPolygonIsNoThrough(pp);
    default: return 1;
    }
}

static __inline int check_polygon_slope(int type, sgPlane *plane)
{
    switch ((type >> 3) & 7) {              /* y points down: up to 45 degrees steep it is a floor, in most of this file */
    case EN_CL_POLY_FLOOR >> 3: return plane->abcd[1] < -COS45;
    case EN_CL_POLY_NO_FLOOR >> 3: return plane->abcd[1] > -COS45;
    default: return 1;
    }
}

static void entry_data(EnemyCollision *pec);
static void set_target(sfObj *obj);

/* ---------------------------------------------------------------- a polygon in the working space */

static __inline int polygon_vertices(sgPolygon *poly) { return SG_POLYGON_TAG(poly).flags & SG_POLYGON_TRIANGLE ? 3 : SG_POLYGON_TAG(poly).next_offset; }

/* XBOX: sg_math.h's sgMathDivSqrtF as a function of its own, for the callers that the compiler did not put it into. The program has one copy for
   all files; it stands here, in front of this file's first function. Which file's copy the linker kept is not known. */
// XBOX 0x00056dd0
extern __inline float sgMathDivSqrtF(float n, float d);

/* A copy in the working space (EnemyScratchAllocate); polygon_free gives it back. get_cross_point and get_polydata use it.
   XBOX: a real function, where the PC version has its lines in the two callers; the compiler hands poly over in a register (ecx), as it
   may for a static function. It stands up here because the Xbox program has it before EnemyCollisionWorkInit. */
// XBOX 0x00056e20
static sgPolygon *polygon_copy(sgPolygon *poly)
{
    sgPolygon *tpp;
    sgPolygonVertex *src, *dst;
    int m;

    m = polygon_vertices(poly);
    en_cl_work.polygon_vertices = m;
    tpp = EnemyScratchAllocate(m);
    src = poly->vertex;
    dst = tpp->vertex;
    while (m > 0) {
        *dst++ = *src++;
        m--;
    }
    return tpp;
}

static __inline void polygon_free(void) { EnemyScratchFree(en_cl_work.polygon_vertices); }

/* ---------------------------------------------------------------- construction */

// XBOX 0x00056e80 PC 0x00451110
void EnemyCollisionWorkInit(void)
{
    int i;

    sgQzero(&en_cl_work, sizeof(en_cl_work));
    for (i = 0; i < 4; i++) en_cl_work.tmp_result[i].type = EN_CL_RESULT_VOID;
    sfAllocateListConstruct(&en_cl_work.result_list, sizeof(EnemyClHitResult));
    sfAllocateListConstruct(&en_cl_work.player_cld_part_list, sizeof(EnClPlayerPart));
}

/* in each frame, before the enemies run */
// XBOX 0x00056ed0 PC 0x00451160
void EnemyCollisionReset(void)
{
    int i;
    EnemyClMapHitCache *p;

    en_cl_work.colli_top = 0;
    en_cl_work.number = 0;
    p = en_cl_work.hit_cache;
    for (i = 0; i < 16; i++, p++) {
        if (p->type == 2) p->lru = 0;       /* never true: there is no test with type 2 */
    }
    en_cl_work.my_floor_obj = 0;
    en_cl_work.lasthit_poly = 0;
}

// XBOX 0x00056f10 PC 0x004511a0
void EnemyCollisionWorkAllDestruct(void) { sfAllocateListAllDestruct(&en_cl_work.result_list); }

/* getfunc and setfunc give and take the enemy's place; 0: the place of the move part. The move part comes behind the parts that the model brings with
   it. If it brings none there is still an empty part 0. Many kinds fill part 0 with EnemyClPartSet... */
// XBOX 0x0005ada0 PC 0x00455920
void EnemyClConstruct(sfObj *obj, void (*getfunc)(sfObj *, float *), void (*setfunc)(sfObj *, float *), EnemyClPriority priority,
                      EnemyCollisionType type, float radius)
{
    EnemyCollision *pec;
    sfCharacter *chara;
    EnemyObjHook2 *phook;
    sfCldPart *pp;
    sfCldBody *pcb;
    float *pos;

    pec = EnemyObjWorkAllocateDirectAlign16(obj, sizeof(EnemyCollision));
    if (!pec) return;
    sgQzero(pec, sizeof(EnemyCollision));
    EnemyObjSetCollisionData(obj, pec);
    sfCldObjectConstruct(&pec->cld);
    pec->obj = obj;
    if (getfunc) pec->getfunc = getfunc;
    else pec->getfunc = EnemyClMovePartGetPos;
    if (setfunc) pec->setfunc = setfunc;
    else pec->setfunc = EnemyClSetPosByMovePart;
    chara = EnemyObjChara(obj);
    if (chara) sfCharacterCldObjectCreate(chara, &pec->cld);
    if (!pec->cld.n_parts) sfCldObjectSetNParts(&pec->cld, 1);
    pec->type = type;
    pec->priority = priority;
    pec->player_ignore = 0;
    sfCldEntryObject(&pec->cld);
    pec->cld.data = obj;
    pec->move_part_n = EnemyClPartAdd(obj);
    pec->reset = 1;
    pec->expand = 0.0f;
    if (pec->move_part_n >= 0) {
        pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
        if (pp) {
            pcb = sfCldPartLocalBody(pp);
            sfCldPartSetType(pp, SF_CLD_TYPE_SPHERE);
            sfCldPartSetParent(pp, &chara->root);
            switch (type) {
            case EN_CL_TYPE_THROUGH_ALL:
            case EN_CL_TYPE_THROUGH_CHARA:
            case EN_CL_TYPE_THROUGH_CHARA_W:
            case EN_CL_TYPE_NOMOVE:
                sfCldPartSetKind(pp, 0);
                break;
            default:
                sfCldPartSetKind(pp, CLD_KIND_ENEMY_BODY);
                break;
            }
            sgVectorClear(pcb->sphere.center);
            pcb->sphere.radius = radius * EnemyObjCharaScale(obj);
            sfCldPartUpdate(pp);
            pos = sgBoneAbsTrans(&chara->root);
            pec->old_pos[0] = pos[0];
            pec->old_pos[1] = pos[1];
            pec->old_pos[2] = pos[2];
        }
    }
    phook = EnemyObjHook2WorkAllocate(obj);
    EnemyObjEntryAnimeChangeHook2(obj, phook, EnemyClPartTransferBonesParents, pec);
}

/* The same for a thing that is one ball on its root bone, passes through everything and does not follow a change of skeleton. Only the invisible ball
   below the Buzz is one (EnemyBuzzSubObjInit in en_buzz.c). */
// XBOX 0x0005af30 PC 0x00455ac0
void EnemyClConstruct2(sfObj *obj, void (*getfunc)(sfObj *, float *), void (*setfunc)(sfObj *, float *), float radius)
{
    EnemyCollision *pec;
    sfCharacter *chara;
    sfCldPart *pp;
    sgBone *bone;
    sfCldBody *pcb;
    float *pos;

    pec = EnemyObjWorkAllocateDirectAlign16(obj, sizeof(EnemyCollision));
    if (!pec) return;
    EnemyObjSetCollisionData(obj, pec);
    sfCldObjectConstruct(&pec->cld);
    pec->obj = obj;
    if (getfunc) pec->getfunc = getfunc;
    else pec->getfunc = EnemyClMovePartGetPos;
    if (setfunc) pec->setfunc = setfunc;
    else pec->setfunc = EnemyClSetPosByMovePart;
    chara = EnemyObjChara(obj);
    bone = &chara->root;
    sfCldObjectSetNParts(&pec->cld, 1);
    pec->type = EN_CL_TYPE_THROUGH_ALL;
    pec->priority = EN_CL_PRIO_LIGHT;
    sfCldEntryObject(&pec->cld);
    pec->cld.data = obj;
    pec->move_part_n = 0;
    pec->reset = 1;
    pec->expand = 0.0f;
    pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
    if (pp) {
        pcb = sfCldPartLocalBody(pp);
        sfCldPartSetType(pp, SF_CLD_TYPE_SPHERE);
        sfCldPartSetParent(pp, bone);
        sfCldPartSetKind(pp, CLD_KIND_ENEMY_TARGET);
        sgVectorClear(pcb->sphere.center);
        pcb->sphere.radius = radius * EnemyObjCharaScale(obj);
        sfCldPartUpdate(pp);
        pos = sgBoneAbsTrans(bone);
        pec->old_pos[0] = pos[0];
        pec->old_pos[1] = pos[1];
        pec->old_pos[2] = pos[2];
    }
}

// XBOX 0x00056f20 PC 0x004511b0
void EnemyClDestruct(sfObj *obj)
{
    EnemyCollision *pec = EnemyObjCollisionData(obj);
    if (pec) {
        sfCldObjectDestruct(&pec->cld);
        EnemyObjSetCollisionData(obj, 0);
    }
}

// XBOX 0x00056f50 PC 0x004511e0
sfCldObject *EnemyClGetCldObj(sfObj *obj)
{
    EnemyCollision *pec;

    if (!obj) return 0;
    pec = EnemyObjCollisionData(obj);
    return &pec->cld;
}

/* the enemy has been put elsewhere: do not look at the way there */
// XBOX 0x00056f70 PC 0x00451200
void EnemyClResetPos(sfObj *obj)
{
    EnemyCollision *pec = EnemyObjCollisionData(obj);
    if (pec) {
        pec->reset = 1;
        pec->expand = 0.0f;
    }
}

// XBOX 0x00056fa0 PC 0x00451230
void EnemyClSetPriority(sfObj *obj, EnemyClPriority priority)
{
    EnemyCollision *pec = EnemyObjCollisionData(obj);
    if (pec) pec->priority = priority;
}

// XBOX 0x00056fc0 PC 0x00451250
void EnemyClSetType(sfObj *obj, EnemyCollisionType type)
{
    EnemyCollision *pec;
    sfCldPart *pp;

    pec = EnemyObjCollisionData(obj);
    if (!pec) return;
    pec->type = type;
    pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
    if (!pp) return;
    switch (type) {
    case EN_CL_TYPE_THROUGH_ALL:
    case EN_CL_TYPE_THROUGH_CHARA:
    case EN_CL_TYPE_THROUGH_CHARA_W:
    case EN_CL_TYPE_NOMOVE:
        sfCldPartSetKind(pp, 0);
        break;
    default:
        sfCldPartSetKind(pp, CLD_KIND_ENEMY_BODY);
        break;
    }
}

// XBOX 0x00057010 PC 0x004512a0
EnemyCollisionType EnemyClType(sfObj *obj)
{
    EnemyCollision *pec = EnemyObjCollisionData(obj);
    if (!pec) return EN_CL_TYPE_NOMOVE;
    return pec->type;
}

/* ---------------------------------------------------------------- the move part */

/* its radius, without the enemy's own scale */
// XBOX 0x00057030 PC 0x004512c0
float EnemyClMovePartSize(sfObj *obj)
{
    EnemyCollision *pec;
    sfCldPart *pp;
    sfCldBody *pcb;

    pec = EnemyObjCollisionData(obj);
    if (!pec || pec->move_part_n < 0) return 0.0f;
    pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
    if (!pp) return 0.0f;
    if (sfCldPartParent(pp)) pcb = sfCldPartLocalBody(pp);
    else pcb = sfCldPartWorldBody(pp);
    return pcb->sphere.radius / EnemyObjCharaScale(obj);
}

// XBOX 0x00057080 PC 0x00451320
void EnemyClMovePartChangeSize(sfObj *obj, float size)
{
    EnemyCollision *pec;
    sfCldPart *pp;
    sfCldBody *pcb;

    pec = EnemyObjCollisionData(obj);
    if (!pec || pec->move_part_n < 0) return;
    pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
    if (!pp) return;
    if (sfCldPartParent(pp)) pcb = sfCldPartLocalBody(pp);
    else pcb = sfCldPartWorldBody(pp);
    size *= EnemyObjCharaScale(obj);
    if (size > pcb->sphere.radius) pec->expand += size - pcb->sphere.radius;
    pcb->sphere.radius = size;
}

// XBOX 0x00057100 PC 0x00451390
void EnemyClMovePartSetParent(sfObj *obj, sgBone *parent)
{
    EnemyCollision *pec;
    sfCldPart *pp;

    pec = EnemyObjCollisionData(obj);
    if (!pec || pec->move_part_n < 0) return;
    pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
    if (!pp) return;
    sfCldPartSetParent(pp, parent);
}

// XBOX 0x00057140 PC 0x004513d0
void EnemyClMovePartSetLocalPos(sfObj *obj, float *trans)
{
    EnemyCollision *pec;
    sfCldPart *pp;
    sfCldBody *pcb;

    pec = EnemyObjCollisionData(obj);
    if (!pec || pec->move_part_n < 0) return;
    pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
    if (!pp) return;
    if (sfCldPartParent(pp)) {
        pcb = sfCldPartLocalBody(pp);
        sgVectorScale(pcb->sphere.center, trans, 1.0f / EnemyObjCharaScale(obj));
    } else {
        pcb = sfCldPartWorldBody(pp);
        sgVectorCopy(pcb->sphere.center, trans);
    }
}

// XBOX 0x000571b0 PC 0x00451450
void EnemyClMovePartGetPos(sfObj *obj, float *pos)
{
    EnemyCollision *pec;
    sfCldPart *pp;
    sfCldBody *pcb;

    pec = EnemyObjCollisionData(obj);
    if (!pec || pec->move_part_n < 0) {
        sgVectorClear(pos);
        return;
    }
    pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
    if (!pp) {
        sgVectorClear(pos);
        return;
    }
    pcb = sfCldPartWorldBody(pp);
    sgVectorCopy(pos, pcb->sphere.center);
}

// XBOX 0x0005e790 PC 0x004599c0
void EnemyClMovePartUpdate(sfObj *obj)
{
    EnemyCollision *pec;

    if (!obj) return;
    pec = EnemyObjCollisionData(obj);
    if (!pec || pec->move_part_n < 0) return;
    sfCldObjectUpdate(&pec->cld);
    set_target(obj);
}

/* Puts the move part level with the character's middle first, over or under its bone, if it is of a type that walls stop. The other types get it
   right on the bone. */
// XBOX 0x0005e7c0 PC 0x004599f0
void EnemyClMovePartUpdateByCenter(sfObj *obj)
{
    EnemyCollision *pec;
    sfCldPart *pp;
    sfCldBody *pcb;
    sgBone *cbone, *pbone;
    float *cpos, *ppos, *crot;
    sgVec4 center, vec, rrot;
    float d;

    if (!obj) return;
    pec = EnemyObjCollisionData(obj);
    if (!pec || pec->move_part_n < 0) return;
    pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
    if (!pp) return;
    pbone = sfCldPartParent(pp);
    if (!pbone) return;
    sgVectorClear(center);
    switch (pec->type) {
    case EN_CL_TYPE_NORMAL:
    case EN_CL_TYPE_NORMAL_H:
    case EN_CL_TYPE_NORMAL_W:
    case EN_CL_TYPE_THROUGH_CHARA:
    case EN_CL_TYPE_THROUGH_CHARA_W:
        cbone = EnemyObjGetCharaRoot(obj);
        cpos = sgBoneAbsTrans(cbone);
        crot = sgBoneAbsRot(cbone);
        ppos = sgBoneAbsTrans(pbone);
        sgVector3Sub(vec, ppos, cpos);
        sgQuatConjugate(rrot, crot);
        sgQuatMulVector(vec, rrot, vec);
        d = -EnemyObjCenterHeight(obj) * EnemyObjCharaScale(obj);
        center[1] = d - vec[1];
        sgQuatMulVector(center, crot, center);
        sgQuatConjugate(rrot, sgBoneAbsRot(pbone));
        sgQuatMulVector(center, rrot, center);
        break;
    }
    pcb = sfCldPartLocalBody(pp);
    sgVectorCopy(pcb->sphere.center, center);
    sfCldObjectUpdate(&pec->cld);
    set_target(obj);
}

/* puts the character where its move part stands at pos */
// XBOX 0x00057210 PC 0x004514b0
void EnemyClSetPosByMovePart(sfObj *obj, float *pos)
{
    EnemyCollision *pec;
    sfCldPart *pp;
    sfCldBody *pcb;
    sgBone *cbone, *pbone;
    float *prot;
    sgVec4 tpos, vec;

    pbone = 0;
    pec = EnemyObjCollisionData(obj);
    if (pec && pec->move_part_n >= 0) {
        pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
        if (pp) pbone = sfCldPartParent(pp);
    }
    if (!pbone) {
        EnemyObjSetCharaPos(obj, pos);
        return;
    }
    cbone = EnemyObjGetCharaRoot(obj);
    pcb = sfCldPartLocalBody(pp);
    prot = sgBoneAbsRot(pbone);
    sgQuatMulVector(vec, prot, pcb->sphere.center);
    sgVector3Sub(tpos, pos, vec);
    if (cbone != pbone) {
        sgVector3Sub(vec, sgBoneAbsTrans(pbone), sgBoneAbsTrans(cbone));
        sgVector3Sub(tpos, tpos, vec);
    }
    EnemyObjSetCharaPos(obj, tpos);
}

/* ---------------------------------------------------------------- the other parts: what others bump into, and what can be damaged */

/* gives the new part's number, or -1 if there is no room */
// XBOX 0x000572e0 PC 0x004515d0
int EnemyClPartAdd(sfObj *obj)
{
    EnemyCollision *pec;
    int n;

    pec = EnemyObjCollisionData(obj);
    n = pec->cld.n_parts;
    sfCldObjectSetNParts(&pec->cld, n + 1);
    if (!sfCldObjectPart(&pec->cld, n)) return -1;
    return n;
}

// XBOX 0x00057320 PC 0x00451610
void EnemyClPartSetSphere(sfObj *obj, int part_n, float *center, float radius, EnemyClTargetType type)
{
    EnemyCollision *pec;
    sfCldPart *pp;
    sfCldBody *pcb;
    int kind;

    pec = EnemyObjCollisionData(obj);
    if (!pec || part_n < 0) return;
    pp = sfCldObjectPart(&pec->cld, part_n);
    if (!pp) return;
    sfCldPartSetType(pp, SF_CLD_TYPE_SPHERE);
    sfCldPartSetParent(pp, 0);
    kind = 0;
    if (type == EN_CL_TTYPE_ENEMY || type == EN_CL_TTYPE_BOTH) kind |= CLD_KIND_ENEMY_BODY;
    if (type == EN_CL_TTYPE_ENEMY_TARGET || type == EN_CL_TTYPE_BOTH) kind |= CLD_KIND_ENEMY_TARGET;
    sfCldPartSetKind(pp, kind);
    pcb = sfCldPartWorldBody(pp);
    sgVectorCopy(pcb->sphere.center, center);
    pcb->sphere.radius = radius * EnemyObjCharaScale(obj);
}

// XBOX 0x000573b0 PC 0x004516b0
void EnemyClPartSetSphereFollowBone(sfObj *obj, int part_n, int bone_n, float *center, float radius, EnemyClTargetType type)
{
    EnemyCollision *pec;
    sfCldPart *pp;
    sfCldBody *pcb;
    sgBone *bone;
    int kind;

    pec = EnemyObjCollisionData(obj);
    if (!pec || part_n < 0) return;
    pp = sfCldObjectPart(&pec->cld, part_n);
    if (!pp) return;
    bone = EnemyObjGetCharaBone(obj, bone_n);
    sfCldPartSetType(pp, SF_CLD_TYPE_SPHERE);
    sfCldPartSetParent(pp, bone);
    kind = 0;
    if (type == EN_CL_TTYPE_ENEMY || type == EN_CL_TTYPE_BOTH) kind |= CLD_KIND_ENEMY_BODY;
    if (type == EN_CL_TTYPE_ENEMY_TARGET || type == EN_CL_TTYPE_BOTH) kind |= CLD_KIND_ENEMY_TARGET;
    sfCldPartSetKind(pp, kind);
    pcb = sfCldPartLocalBody(pp);
    sgVectorCopy(pcb->sphere.center, center);
    pcb->sphere.radius = radius * EnemyObjCharaScale(obj);
}

// XBOX 0x00057440 PC 0x00451760
void EnemyClPartSetObbFollowBone(sfObj *obj, int part_n, int bone_n, sgOBB *obb, EnemyClTargetType type)
{
    EnemyCollision *pec;
    sfCldPart *pp;
    sfCldBody *pcb;
    sgBone *bone;
    int kind;

    pec = EnemyObjCollisionData(obj);
    if (!pec || part_n < 0) return;
    pp = sfCldObjectPart(&pec->cld, part_n);
    if (!pp) return;
    bone = EnemyObjGetCharaBone(obj, bone_n);
    sfCldPartSetType(pp, SF_CLD_TYPE_OBB);
    sfCldPartSetParent(pp, bone);
    kind = 0;
    if (type == EN_CL_TTYPE_ENEMY || type == EN_CL_TTYPE_BOTH) kind |= CLD_KIND_ENEMY_BODY;
    if (type == EN_CL_TTYPE_ENEMY_TARGET || type == EN_CL_TTYPE_BOTH) kind |= CLD_KIND_ENEMY_TARGET;
    sfCldPartSetKind(pp, kind);
    pcb = sfCldPartLocalBody(pp);
    pcb->obb = *obb;
    sgVector3Scale(pcb->obb.half_w, pcb->obb.half_w, EnemyObjCharaScale(obj));
}

// XBOX 0x000574e0 PC 0x00451820
void EnemyClPartChangeType(sfObj *obj, int part_n, EnemyClTargetType type)
{
    EnemyCollision *pec;
    sfCldPart *pp;
    int kind;

    pec = EnemyObjCollisionData(obj);
    if (!pec || part_n < 0) return;
    pp = sfCldObjectPart(&pec->cld, part_n);
    if (!pp) return;
    kind = 0;
    if (type == EN_CL_TTYPE_ENEMY || type == EN_CL_TTYPE_BOTH) kind |= CLD_KIND_ENEMY_BODY;
    if (type == EN_CL_TTYPE_ENEMY_TARGET || type == EN_CL_TTYPE_BOTH) kind |= CLD_KIND_ENEMY_TARGET;
    sfCldPartSetKind(pp, kind);
}

// XBOX 0x00057540 PC 0x00451880
void EnemyClPartTransSphereCenter(sfObj *obj, int part_n, float *center)
{
    EnemyCollision *pec;
    sfCldPart *pp;
    sfCldBody *pcb;

    pec = EnemyObjCollisionData(obj);
    if (!pec || part_n < 0) return;
    pp = sfCldObjectPart(&pec->cld, part_n);
    if (!pp) return;
    if (sfCldPartParent(pp)) pcb = sfCldPartLocalBody(pp);
    else pcb = sfCldPartWorldBody(pp);
    sgVectorCopy(pcb->sphere.center, center);
}

// XBOX 0x00057590 PC 0x004518e0
void EnemyClPartChangeRadius(sfObj *obj, int part_n, float radius)
{
    EnemyCollision *pec;
    sfCldPart *pp;
    sfCldBody *pcb;

    pec = EnemyObjCollisionData(obj);
    if (!pec || part_n < 0) return;
    pp = sfCldObjectPart(&pec->cld, part_n);
    if (!pp) return;
    if (sfCldPartParent(pp)) pcb = sfCldPartLocalBody(pp);
    else pcb = sfCldPartWorldBody(pp);
    pcb->sphere.radius = radius * EnemyObjCharaScale(obj);
}

/* the character goes over to another skeleton (EnemyObjEntryAnimeChangeHook2): the parts follow the same bones there. work: EnemyCollision */
// XBOX 0x000575e0 PC 0x00451930
static void EnemyClPartTransferBonesParents(void *work)
{
    EnemyCollision *pec = work;
    sfCldPart *pp;
    int n, nm;
    sgBone *parent, *nparent;

    nm = pec->cld.n_parts;
    if (!nm) return;
    for (n = 0; n < nm; n++) {
        pp = sfCldObjectPart(&pec->cld, n);
        if (!pp) continue;
        parent = sfCldPartParent(pp);
        if (!parent) continue;
        nparent = EnemyAnimeCheckBones(parent);
        if (nparent && nparent != parent) sfCldPartSetParent(pp, nparent);
    }
}

/* These two for a character that gets another body (EnemyObjCharaChange): the parts keep their bones by number, or PART_BONE_... */
// XBOX 0x00057650 PC 0x004519a0
void EnemyClBackupBoneNumber(sfObj *obj)
{
    EnemyCollision *pec;
    sgAnime *panime;
    sfCldPart *pp;
    int i, m, n, nm;
    sgBone **bone_table, *root, *parent;
    int *num_table, *pn;

    pec = EnemyObjCollisionData(obj);
    panime = EnemyObjCharaAnime(obj);
    m = sgAnimeNBones(panime);
    nm = pec->cld.n_parts;
    if (!m || !nm) return;
    num_table = sgMalloc(0, (nm + 1) * sizeof(int));
    bone_table = sgMalloc(0, m * sizeof(sgBone *));
    en_cl_work.tmp = num_table;
    for (i = 0; i < m; i++) bone_table[i] = sgAnimeBone(panime, i);
    root = &EnemyObjChara(obj)->root;
    pn = num_table;
    *pn++ = nm;
    for (n = 0; n < nm; n++, pn++) {
        pp = sfCldObjectPart(&pec->cld, n);
        *pn = PART_BONE_NONE;
        if (!pp) continue;
        parent = sfCldPartParent(pp);
        if (!parent) continue;
        if (parent == root) {
            *pn = PART_BONE_ROOT;
            continue;
        }
        for (i = 0; i < m; i++) {
            if (parent == bone_table[i]) {
                *pn = i;
                break;
            }
        }
    }
    sgFree(0, bone_table);
}

// XBOX 0x00057790 PC 0x00451ae0
void EnemyClRestoreBoneNumber(sfObj *obj)
{
    EnemyCollision *pec;
    sfCldPart *pcp;
    int n, nm;
    int *num_table, *pn;

    num_table = en_cl_work.tmp;
    if (!num_table) return;
    pec = EnemyObjCollisionData(obj);
    pn = num_table;
    nm = cl_min(pec->cld.n_parts, *pn);
    pn++;
    for (n = 0; n < nm; n++, pn++) {
        if (*pn == PART_BONE_NONE) continue;
        pcp = sfCldObjectPart(&pec->cld, n);
        if (!pcp) continue;
        sfCldPartSetParent(pcp, EnemyObjGetCharaBone(obj, *pn));
    }
    sgFree(0, num_table);
    en_cl_work.tmp = 0;
}

/* ---------------------------------------------------------------- what the last EnemyCollide found. To be asked before EnemyClExecMove: that sets
   the answers to 0. "Chara" is anything but a wall, so also the camera and the places where no enemy may go */

// XBOX 0x00057840 PC 0x00451b90
int EnemyClCheckLastCollideMap(sfObj *obj)
{
    EnemyCollision *pec = EnemyObjCollisionData(obj);
    return (pec->result & CLD_MAP) != 0;
}

// XBOX 0x00057860 PC 0x00451bb0
int EnemyClCheckLastCollideFloor(sfObj *obj)
{
    EnemyCollision *pec = EnemyObjCollisionData(obj);
    return (pec->result & CLD_FLOOR) != 0;
}

// XBOX 0x00057880 PC 0x00451bd0
int EnemyClCheckLastCollideChara(sfObj *obj)
{
    EnemyCollision *pec = EnemyObjCollisionData(obj);
    return (pec->result & CLD_CHARA) != 0;
}

// XBOX 0x000578a0 PC 0x00451bf0
int EnemyClCheckLastCollidePlayer(sfObj *obj)
{
    EnemyCollision *pec = EnemyObjCollisionData(obj);
    return (pec->result & CLD_PLAYER) != 0;
}

/* the same as a condition for EnemyEventSet (en_eventdrive.c) */
// XBOX 0x000578a0 PC 0x00451bf0
int EnemyEDClCheckLastCollidePlayer(void *obj) { return EnemyClCheckLastCollidePlayer(obj); }

/* ---------------------------------------------------------------- the way it wants to go in this frame */

// XBOX 0x000578c0 PC 0x00451c10
void EnemyClGetMove(sfObj *obj, float *move)
{
    EnemyCollision *pec = EnemyObjCollisionData(obj);

    if (pec) {
        move[0] = pec->move[0];
        move[1] = pec->move[1];
        move[2] = pec->move[2];
        move[3] = 0.0f;
    } else {
        sgVectorClear(move);
    }
}

/* a big enemy goes further with the same move */
// XBOX 0x00057900 PC 0x00451c50
void EnemyClAddMove(sfObj *obj, float *move)
{
    EnemyCollision *pec;
    float vec[4];

    pec = EnemyObjCollisionData(obj);
    if (pec) {
        sgVector3Scale(vec, move, EnemyObjCharaScale(obj));
        pec->move[0] += vec[0];
        pec->move[1] += vec[1];
        pec->move[2] += vec[2];
    }
}

// XBOX 0x00057970 PC 0x00451cb0
void EnemyClAddMoveDirect(sfObj *obj, float *move)
{
    EnemyCollision *pec = EnemyObjCollisionData(obj);
    if (pec) sgVector3AddXYZInline(pec->move, move, pec->move);     /* MATCH: move first, for EnemyClFreeFall, which takes this function in */
}

/* keeps pos + the move inside a box; 1: the move had to be changed */
// XBOX 0x000579c0 PC 0x00451ce0
int EnemyClLimitMove(sfObj *obj, float *pos, sgAABB *limit)
{
    EnemyCollision *pec;
    int i, f;
    float d, p;

    pec = EnemyObjCollisionData(obj);
    if (!pec) return 0;
    f = 0;
    for (i = 0; i < 3; i++) {
        p = pos[i] + pec->move[i];
        d = limit->bmin[i] - p;
        if (d > 0.0f) {
            pec->move[i] += d;
            f = 1;
        }
        d = limit->bmax[i] - p;
        if (d < 0.0f) {
            pec->move[i] += d;
            f = 1;
        }
    }
    return f;
}

/* Turns the move along the slope under the enemy: looks for the floor in front (h_range) and behind, each time also downwards (v_range). Does nothing
   if one of the two is missing, or if they differ by more than 45 degrees from how the enemy stands or from each other. Only the Wheelmen use it. */
// XBOX 0x00057ad0 PC 0x00451de0
void EnemyClMoveBalanceByFloor(sfObj *obj, float h_range, float v_range)
{
    EnemyCollision *pec;
    float *pos, *rot;
    sgVec4 fvec, dnom, dvec, vec, trot;
    sgLine line;
    sgPolygon *poly;
    sgPlane plane1, plane2;
    sgPlane *plane;
    float d1, d2;

    pec = EnemyObjCollisionData(obj);
    if (!pec) return;
    pos = EnemyObjCharaCenterPos(obj);
    if (sfMaphitBSPTestPoint(pos)) return;
    rot = EnemyObjCharaRot(obj);
    EnemyQuatToVectorZ(fvec, rot);
    sgVector3Scale(fvec, fvec, h_range);
    EnemyQuatToVectorY(dnom, rot);
    sgVector3Scale(dvec, dnom, v_range);

    /* in front: d1 is -1 if the floor there is just what the enemy stands on now */
    sgVectorCopy(line.start, pos);
    sgVector3Add(line.end, pos, fvec);
    poly = sfMaphitHybTestLineFrontHit(&line);
    if (!poly) {
        sgVectorCopy(line.start, line.end);
        sgVector3Add(line.end, line.start, dvec);
        poly = sfMaphitHybTestLineFrontHit(&line);
        if (!poly) return;
    }
    plane = &plane1;
    sgPolygonGetPlane(poly, plane);
    d1 = sgVector3Dot(plane->abcd, dnom);
    if (d1 > -COS45) return;

    /* behind */
    sgVectorCopy(line.start, pos);
    sgVector3Sub(line.end, pos, fvec);
    poly = sfMaphitHybTestLineFrontHit(&line);
    if (!poly) {
        sgVectorCopy(line.start, line.end);
        sgVector3Add(line.end, line.start, dvec);
        poly = sfMaphitHybTestLineFrontHit(&line);
        if (!poly) return;
    }
    plane = &plane2;
    sgPolygonGetPlane(poly, plane);
    d2 = sgVector3Dot(plane->abcd, dnom);
    if (d2 > -COS45) return;
    if (sgVector3Dot(plane1.abcd, plane2.abcd) < COS45) return;

    /* the one that differs more from how the enemy stands: by its slope, forwards or backwards, the move is turned */
    if (d2 > d1) sgVectorCopy(vec, plane2.abcd);
    else sgVectorCopy(vec, plane1.abcd);
    sgQuatConjugate(trot, rot);
    sgQuatMulVector(vec, trot, vec);
    d1 = sgMathAtan2F(-vec[2], -vec[1]);
    EnemyQuatToVectorX(vec, rot);
    sgQuatFromAxisAngle(trot, vec, d1);
    vec[0] = pec->move[0];
    vec[1] = pec->move[1];
    vec[2] = pec->move[2];
    vec[3] = 0.0f;
    sgQuatMulVector(vec, trot, vec);
    pec->move[0] = vec[0];
    pec->move[1] = vec[1];
    pec->move[2] = vec[2];
}

/* goes there at once, through everything */
// XBOX 0x00057de0 PC 0x004521e0
void EnemyClMoveForce(sfObj *obj)
{
    EnemyCollision *pec;
    sgVec4 pos;

    pec = EnemyObjCollisionData(obj);
    if (!pec) return;
    EnemyObjGetCharaPos(obj, pos);
    pos[0] += pec->move[0];
    pos[1] += pec->move[1];
    pos[2] += pec->move[2];
    EnemyObjSetCharaPos(obj, pos);
    pec->move[0] = pec->move[1] = pec->move[2] = 0.0f;
    pec->reset = 1;
    pec->expand = 0.0f;
}

/* The people do not count, or count again. The first two are for the tests with a ball (CHARA_ALL), leave out only Henry and Cynthia, not Eileen, and
   hold until the next enemy's turn begins (EnemyObjCommonHandle). The other two are for this enemy's way in EnemyCollide, and hold until they are
   changed. */
// XBOX 0x00057e70 PC 0x00452260
void EnemyClIgnorePlayer(void) { en_cl_work.player_ignore = 1; }
// XBOX 0x00057e80 PC 0x00452270
void EnemyClExistPlayer(void) { en_cl_work.player_ignore = 0; }

// XBOX 0x00057e90 PC 0x00452280
void EnemyClIgnorePlayerMove(sfObj *obj)
{
    EnemyCollision *pec = EnemyObjCollisionData(obj);
    if (pec) pec->player_ignore = 1;
}

// XBOX 0x00057eb0 PC 0x004522a0
void EnemyClExistPlayerMove(sfObj *obj)
{
    EnemyCollision *pec = EnemyObjCollisionData(obj);
    if (pec) pec->player_ignore = 0;
}

/* adds it to the enemies that EnemyCollide moves in this frame */
// XBOX 0x00057ed0 PC 0x004522c0
static void entry_data(EnemyCollision *pec)
{
    EnemyCollision *ppec;

    ppec = en_cl_work.colli_top;
    if (ppec) {
        while (ppec->next) ppec = ppec->next;
        ppec->next = pec;
    } else {
        en_cl_work.colli_top = pec;
    }
    en_cl_work.number++;
    pec->next = 0;
    pec->result = 0;
}

/* Where others aim at the enemy (ENEMY_FLAG_TARGET_IS_MOVEPART): the target height h above the floor under its move part. If there is no floor down
   to h + 2 m below the move part's middle, it is that middle. */
// XBOX 0x0005e670 PC 0x00459880
static void set_target(sfObj *obj)
{
    EnemyCollision *pec;
    EnemyClHitResult *cres;
    sfCldPart *pp;
    sfCldBody *pcb;
    sgVec4 tpos, cpos;
    float h;

    if (!EnemyObjFlagCheck(obj, ENEMY_FLAG_TARGET_IS_MOVEPART)) return;
    pec = EnemyObjCollisionData(obj);
    if (!pec || pec->move_part_n < 0) return;
    pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
    if (!pp) return;
    pcb = sfCldPartWorldBody(pp);
    h = EnemyObjTargetHeight(obj);
    sgVectorCopy(tpos, pcb->sphere.center);
    sgVectorCopy(cpos, tpos);
    cpos[1] += h + METER(2.0f);
    cres = EnemyClHitResultTmpNew();
    if (EnemyClCheckHitOnlyFloor(cres, tpos, cpos)) {
        sgVectorCopy(tpos, cres->cp);
        tpos[1] -= h;
    }
    EnemyObjSetTargetPos(obj, tpos);
    EnemyObjTargetPosIsMovePart(obj, h);
    EnemyClHitResultTmpDelete(cres);
}

// XBOX 0x0005e760 PC 0x00459990
void EnemyClExecMove(sfObj *obj)
{
    EnemyCollision *pec = EnemyObjCollisionData(obj);
    if (!pec) return;
    entry_data(pec);
    sfCldObjectUpdate(&pec->cld);
    set_target(obj);
}

// XBOX 0x0005e920 PC 0x00459b90
void EnemyClExecMoveCenter(sfObj *obj)
{
    EnemyCollision *pec = EnemyObjCollisionData(obj);

    if (!pec) return;
    EnemyClMovePartUpdateByCenter(obj);
    entry_data(pec);
    sfCldObjectUpdate(&pec->cld);
    set_target(obj);
}

/* ---------------------------------------------------------------- tests that were made before. Only walls that were found are kept, and nothing
   clears them within a scene: an answer stays until newer ones take its place, also if the wall has moved meanwhile */

/* Returns what a test of this type (CACHE_...) gave for this line, or for one whose ends are less than 5 mm away; 0 if that is not known. */
// XBOX 0x00057f20 PC 0x00452320
static EnemyClHitResult *check_cache(sgLine *line, int type)
{
    int i;
    EnemyClMapHitCache *pmhc;
    EnemyClHitResult *pres;
    sgVec4 vec;

    pres = 0;
    pmhc = en_cl_work.hit_cache;
    for (i = 0; i < 16; i++, pmhc++) {
        if (pmhc->lru && pmhc->type == type) {
            sgVector3Sub(vec, line->end, pmhc->end);
            if (sgSquareSum3(vec[0], vec[1], vec[2]) < 1.0f) {
                sgVector3Sub(vec, line->start, pmhc->start);
                if (sgSquareSum3(vec[0], vec[1], vec[2]) < 1.0f) {
                    pres = &pmhc->result;
                    pmhc->lru = 1;
                    break;
                }
            }
        }
    }
    if (pres) {                             /* all the others get older by one */
        pmhc = en_cl_work.hit_cache;
        for (i = 0; i < 16; i++, pmhc++) {
            if (pmhc->lru) {
                if (&pmhc->result == pres) pmhc->lru = 1;
                else pmhc->lru++;
            }
        }
    }
    return pres;
}

// XBOX 0x00058040 PC 0x00452410
static void set_cache(sgLine *line, EnemyClHitResult *res, int type)
{
    int i, m;
    EnemyClMapHitCache *pmhc, *ptmhc;

    if (check_cache(line, type)) return;
    pmhc = en_cl_work.hit_cache;
    ptmhc = 0;
    m = 0;
    for (i = 0; i < 16; i++, pmhc++) {
        if (!pmhc->lru) {
            ptmhc = pmhc;
            break;
        }
        if (pmhc->lru > m) {
            m = pmhc->lru;
            ptmhc = pmhc;
        }
    }
    if (ptmhc) {
        ptmhc->result = *res;
        ptmhc->start[0] = line->start[0];
        ptmhc->start[1] = line->start[1];
        ptmhc->start[2] = line->start[2];
        ptmhc->end[0] = line->end[0];
        ptmhc->end[1] = line->end[1];
        ptmhc->end[2] = line->end[2];
        ptmhc->type = type;
        ptmhc->lru = 1;
    }
}

/* ---------------------------------------------------------------- a ball against the map */

/* the point of the polygon's edge that is nearest to pos; gives the square of the distance */
// XBOX 0x000580c0 PC 0x004524a0
static float get_cross_point(sgPolygon *pp, float *vertex, float *pos)
{
    int i, m;
    float d, dm;
    float *cp, *vtx1, *vtx2;
    sgPolygon *tpp;

    cp = EnemyScratchAllocate(1);
    tpp = polygon_copy(pp);
    dm = FLOAT_BIG;
    m = polygon_vertices(tpp);
    vtx1 = tpp->vertex[m - 1].node;
    for (i = 0; i < m; i++) {
        vtx2 = tpp->vertex[i].node;
        d = EnemyCalcIntersectionLineAndPerpendicular(cp, vtx2, vtx1, pos);
        if (d < dm) {
            dm = d;
            sgVectorCopy(vertex, cp);
        }
        vtx1 = vtx2;
    }
    polygon_free();
    EnemyScratchFree(1);
    return dm;
}

/* The push for a ball that only touches an edge. Never reached: see get_polydata. */
// XBOX 0x00058190 PC 0x004525b0
static void get_graze_push(EnClColis *pecc, sgSphere *psp)
{
    sgVec4 nom, vec;
    float d;

    get_cross_point(pecc->poly, pecc->cpos, psp->center);
    sgVector3Sub(nom, pecc->cpos, psp->center);
    sgVector3Scale(vec, pecc->plane.abcd, pecc->dist);
    sgVector3Add(vec, nom, vec);
    d = sgVector3Dot(vec, vec);
    d = sgMathSqrtF(psp->radius * psp->radius - d) - pecc->dist;
    pecc->push = sgMathMaxF(d, 0.0f);
}

/* How the ball psp touches the polygon pp. NOHIT if the ball's middle is behind it.
   BUG (original): after GRAZE an `else` is missing, so NORMAL always takes its place. A ball that only touches an edge is pushed as far as if the
   wall went on there: an enemy that brushes the end of a wall is pushed farther than it needs to be. */
// XBOX 0x00058250 PC 0x00452680
static void get_polydata(EnClColis *pecc, sgPolygon *pp, sgSphere *psp)
{
    sgLine *line;
    float *cpos, *vec;
    sgPolygon *tpp;
    sgPlane *plane;

    line = EnemyScratchAllocate(4);
    cpos = (float *)line + 8;
    vec = (float *)line + 12;
    pecc->poly = pp;
    tpp = polygon_copy(pp);
    plane = &pecc->plane;
    sgPolygonGetPlane(tpp, plane);
    pecc->dist = sgPlaneDistance(plane, psp->center);
    if (pecc->dist < -EPSILON) {
        pecc->htype = EN_CL_HTYPE_NOHIT;
    } else {
        sgVector3Scale(vec, pecc->plane.abcd, psp->radius);
        sgVectorCopy(line->start, psp->center);
        sgVector3Sub(line->end, psp->center, vec);
        if (!sgPolygonIntersectLine(tpp, line, cpos)) {     /* from the ball's middle straight to the plane: beside the polygon */
            sgVector3Scale(vec, pecc->plane.abcd, pecc->dist);
            sgVector3Sub(pecc->cpos, psp->center, vec);
            pecc->htype = EN_CL_HTYPE_GRAZE;
        }
        sgVectorCopy(pecc->cpos, cpos);
        pecc->push = psp->radius - pecc->dist;
        pecc->htype = EN_CL_HTYPE_NORMAL;
    }
    polygon_free();
    EnemyScratchFree(4);
}

/* of the polygons that the ball touches, the one that stands least against the move (its direction times the move is the greatest).
   ppoly: those that had their turn already */
// XBOX 0x0005b040 PC 0x00455bc0
static void collide_nearest_poly(EnClColis *pecc, int npolys, sgSphere *psp, float *move, sgPolygon **ppoly, int pcount)
{
    sgPolygon *pp;
    EnClColis *ecc;
    int i, j, t;
    float d, dn, dnd;

    ecc = en_cl_work.tmp_ecc2;
    dn = -FLOAT_BIG;
    dnd = 0.0f;
    pecc->htype = EN_CL_HTYPE_NOHIT;
    t = en_cl_work.polygon_check_type;
    for (i = 0; i < npolys; i++) {
        pp = sfMaphitTestResultPolygon(i);
        for (j = 0; j < pcount; j++) {
            if (ppoly[j] == pp) break;
        }
        if (j < pcount) continue;
        if (!check_polygon_material(t, pp)) continue;
        get_polydata(ecc, pp, psp);
        if (!check_polygon_slope(t, &ecc->plane)) continue;
        d = sgVector3Dot(ecc->plane.abcd, move);
        switch (ecc->htype) {
        case EN_CL_HTYPE_NORMAL:
            if (pecc->htype == EN_CL_HTYPE_NOHIT || d > dn || (sgMathAbsF(d - dn) < EPSILON && ecc->dist > dnd)) {
                dn = d;
                dnd = ecc->dist;
                *pecc = *ecc;
            }
            break;
        case EN_CL_HTYPE_GRAZE:             /* never reached, nor is get_graze_push below */
            if (pecc->htype != EN_CL_HTYPE_NORMAL && (d > dn || (sgMathAbsF(d - dn) < EPSILON && ecc->dist > dnd))) {
                dn = d;
                dnd = ecc->dist;
                *pecc = *ecc;
            }
            break;
        }
    }
    if (pecc->htype == EN_CL_HTYPE_GRAZE) get_graze_push(pecc, psp);
}

/* Pushes a ball at pos out of one polygon and adds that to ppoly. Returns EN_CL_REPEL_NOTHING, ..._WALL or ..._FLOOR. */
// XBOX 0x0005b270 PC 0x00455df0
static int hit_test_map(float *pos, float radius, float *move, sgPolygon **ppoly, int pcount)
{
    sgVec4 vec;
    sgSphere *sphere;
    int npolys, retv;
    EnClColis *ecc;

    retv = EN_CL_REPEL_NOTHING;
    ecc = en_cl_work.tmp_ecc;
    sphere = EnemyScratchAllocate(2);
    sgVectorCopy(sphere->center, pos);
    sphere->radius = radius;
    npolys = sfMaphitTestSphere(sphere);
    if (npolys) {
        collide_nearest_poly(ecc, npolys, sphere, move, ppoly, pcount);
        switch (ecc->htype) {
        case EN_CL_HTYPE_NORMAL:
        case EN_CL_HTYPE_GRAZE:
            sgVector3Scale(vec, ecc->plane.abcd, ecc->push + 0.001f);
            sgVector3Add(pos, pos, vec);
            ppoly[pcount] = ecc->poly;
            if (ecc->plane.abcd[1] < -COS45) retv = EN_CL_REPEL_FLOOR;
            else retv = EN_CL_REPEL_WALL;
            break;
        }
    }
    EnemyScratchFree(2);
    return retv;
}

/* the same for an enemy; NOTHING for the types that go through walls */
static int collide_map(EnemyCollision *pec, float *pos, float *move, sgPolygon **ppoly, int pcount)
{
    sfCldPart *pp;
    sfCldBody *pcb;
    int r;

    pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
    if (!pp) return EN_CL_REPEL_WALL;
    pcb = sfCldPartLocalBody(pp);
    switch (pec->type) {
    case EN_CL_TYPE_NORMAL:
    case EN_CL_TYPE_NORMAL_H:
    case EN_CL_TYPE_NORMAL_W:
    case EN_CL_TYPE_THROUGH_CHARA:
    case EN_CL_TYPE_THROUGH_CHARA_W:
        r = hit_test_map(pos, pcb->sphere.radius, move, ppoly, pcount);
        break;
    default:
        r = EN_CL_REPEL_NOTHING;
        break;
    }
    return r;
}

/* ---------------------------------------------------------------- a ball against other shapes */

/* of two balls: psp goes away from the other by as much as they stand in each other. center: the middle of the whole other object, pobj being
   one part of it; the direction lies between those from the two middles, and the push gets smaller the more they differ, and above 90
   degrees it turns round. */
// XBOX 0x00058370 PC 0x00452860
static void calc_repel(EnClColisChara *pecc, sgSphere *psp, sgSphere *pobj, float *center)
{
    float vec[4], vec2[4], tvec[4];
    float d, len;

    sgVector3Sub(vec, psp->center, pobj->center);
    len = sgVector3NormalizeLen(vec, vec);
    sgVector3Scale(tvec, vec, len * pobj->radius / (psp->radius + pobj->radius));
    sgVector3Add(pecc->cpos, pobj->center, tvec);
    sgVector3Sub(vec2, psp->center, center);
    sgVector3Normalize(vec2, vec2);
    d = sgVector3Dot(vec, vec2);
    if (d < 0.0f) pecc->htype = EN_CL_HTYPE_GRAZE;
    else pecc->htype = EN_CL_HTYPE_NORMAL;
    sgVector3Add(tvec, vec, vec2);
    sgVector3Scale(pecc->repel, tvec, (psp->radius + pobj->radius - len) * d * 0.5f);
}

/* A ball against a box. vec: how far its middle lies outside, for each axis (below 0: inside); t: the axis on which that is greatest. `f`:
   OUTSIDE_...; one bit is a face, two an edge, three a corner; with none the middle is in the box. horizontal: for the types that are pushed only
   sideways. BUG (original): `f &= OUTSIDE_Y` keeps the bit of the height; probably it was to take it away. So an enemy whose middle is above or
   below the box is pushed only up or down, hit_test_chara leaves that out, and it is not stopped at all. */
// XBOX 0x00058460 PC 0x004529c0
static void calc_repel_aabb(EnClColisChara *pecc, sgSphere *psp, sgAABB *paabb, int horizontal)
{
    float *center, *half, *tpos, *vec;
    float d, r;
    int i, t, f;

    center = EnemyScratchAllocate(4);
    half = center + 4;
    tpos = center + 8;
    vec = center + 12;
    sgVector3Sub(half, paabb->bmax, paabb->bmin);
    sgVector3Scale(half, half, 0.5f);
    sgVector3Add(center, paabb->bmin, half);
    sgVector3Sub(tpos, psp->center, center);
    sgVector3Abs(vec, tpos);
    sgVector3Abs(half, half);
    sgVector3Sub(vec, vec, half);
    d = -FLOAT_BIG;
    t = 0;
    f = 0;
    for (i = 0; i < 3; i++) {
        f |= (vec[i] > 0.0) << i;
        if (vec[i] > d) {
            d = vec[i];
            t = i;
        }
    }
    if (horizontal) f &= OUTSIDE_Y;
    r = psp->radius + 0.1f;
    switch (f) {
    case 0:                                 /* inside (or beside it, if horizontal): out through the nearest face */
        break;
    case OUTSIDE_X:
        t = 0;
        break;
    case OUTSIDE_Y:
        t = 1;
        break;
    case OUTSIDE_Z:
        t = 2;
        f = OUT_FACE_Z;
        break;
    case OUTSIDE_X | OUTSIDE_Y:
        f = OUT_EDGE_XY;
        d = sgMathSqrtF(sgSquareSum2(vec[1], vec[0]));
        d = (r - d) / d;
        vec[2] = 0.0f;
        sgVector3Scale(vec, vec, d);
        break;
    case OUTSIDE_X | OUTSIDE_Z:
        d = sgMathSqrtF(sgSquareSum2(vec[0], vec[2]));
        d = (r - d) / d;
        vec[1] = 0.0f;
        sgVector3Scale(vec, vec, d);
        break;
    case OUTSIDE_Y | OUTSIDE_Z:
        d = sgMathSqrtF(sgSquareSum2(vec[1], vec[2]));
        d = (r - d) / d;
        vec[0] = 0.0f;
        sgVector3Scale(vec, vec, d);
        break;
    case OUTSIDE_X | OUTSIDE_Y | OUTSIDE_Z:
        d = sgMathSqrtF(sgSquareSum3(vec[0], vec[1], vec[2]));
        d = (r - d) / d;
        sgVector3Scale(vec, vec, d);
        break;
    }
    if (f < OUT_EDGE_XY) {
        pecc->htype = EN_CL_HTYPE_NORMAL;
        d = r - d;                          /* vec becomes the push; for edges and corners it is that already */
        sgVectorClear(vec);
        vec[t] = d;
    } else {
        pecc->htype = EN_CL_HTYPE_GRAZE;
    }
    if (d < 0.0f) {                         /* the ball is too far away to touch it */
        pecc->htype = EN_CL_HTYPE_NOHIT;
    } else {
        for (i = 0; i < 3; i++) {           /* to the side on which it lies */
            if (tpos[i] < 0.0f) vec[i] = -vec[i];
        }
        sgVector3Add(tpos, tpos, vec);
        sgVector3Add(tpos, tpos, center);
        sgVector3Sub(pecc->repel, tpos, psp->center);
    }
    EnemyScratchFree(4);
}

/* The same for a turned box, in the box's own directions. center: the middle of the whole other object; the ball is pushed to the side on which it
   lies from there (cp), through the box if it must be. A ball that is over or under the box, or nearest to its top or bottom, is moved sideways. BUG
   (original), it seems: that uses the rule for a ball outside of an upright edge, but this one lies inside of all four. It ends its own radius away
   from the nearest one, still over the box: if its radius is greater than its distance (d) it even goes inwards. */
// XBOX 0x00058870 PC 0x00452e90
static void calc_repel_obb(EnClColisChara *pecc, sgSphere *psp, sgOBB *pobb, float *center)
{
    float *tpos, *vec, *cp;

    float (*inv)[4];
    float d, r;
    int i, t, f;

    inv = EnemyScratchAllocate(7);
    tpos = inv[4];
    vec = inv[5];
    cp = inv[6];
    sgMatrixInverse(inv, pobb->mat);
    sgMatrixRotTransVector3(tpos, inv, psp->center);
    sgMatrixRotTransVector3(cp, inv, center);
    sgVector3Sub(cp, tpos, cp);
    sgVector3Abs(vec, tpos);
    sgVector3Sub(vec, vec, pobb->half_w);
    d = -FLOAT_BIG;
    t = 0;
    f = 0;
    for (i = 0; i < 3; i++) {
        f |= (vec[i] > 0.0) << i;
        if (vec[i] > d) {
            d = vec[i];
            t = i;
        }
    }
    r = psp->radius + 0.1f;
    switch (f) {
    case 0:                                 /* inside: along the axis of the nearest face; for top and bottom see t == 1 below */
        break;
    case OUTSIDE_X:
        t = 0;
        break;
    case OUTSIDE_Y:
        t = 1;
        break;
    case OUTSIDE_Z:
        t = 2;
        f = OUT_FACE_Z;
        break;
    case OUTSIDE_X | OUTSIDE_Y:
        f = OUT_EDGE_XY;
        d = sgMathSqrtF(sgSquareSum2(vec[1], vec[0]));
        d = (r - d) / d;
        vec[2] = 0.0f;
        sgVector3Scale(vec, vec, d);
        break;
    case OUTSIDE_X | OUTSIDE_Z:
        d = sgMathSqrtF(sgSquareSum2(vec[0], vec[2]));
        d = (r - d) / d;
        vec[1] = 0.0f;
        sgVector3Scale(vec, vec, d);
        break;
    case OUTSIDE_Y | OUTSIDE_Z:
        d = sgMathSqrtF(sgSquareSum2(vec[1], vec[2]));
        d = (r - d) / d;
        vec[0] = 0.0f;
        sgVector3Scale(vec, vec, d);
        break;
    case OUTSIDE_X | OUTSIDE_Y | OUTSIDE_Z:
        d = sgMathSqrtF(sgSquareSum3(vec[0], vec[1], vec[2]));
        d = (r - d) / d;
        sgVector3Scale(vec, vec, d);
        break;
    }
    if (f < OUT_EDGE_XY) {
        pecc->htype = EN_CL_HTYPE_NORMAL;
        if (t == 1) {
            d = sgMathSqrtF(sgSquareSum2(vec[0], vec[2]));
            if (d < EPSILON) {
                sgVector3Scale(vec, sg_vector_unit_z, r);
            } else {
                d = (r - d) / d;
                vec[1] = 0.0f;
                sgVector3Scale(vec, vec, d);
            }
            d = r;
        } else {
            d = r - d;
            sgVectorClear(vec);
            vec[t] = d;
        }
    } else {
        pecc->htype = EN_CL_HTYPE_GRAZE;
    }
    if (d < 0.0f) {
        pecc->htype = EN_CL_HTYPE_NOHIT;
    } else {
        for (i = 0; i < 3; i++) {
            /* the middle of the whole object is on the other side: through the box */
            if (cp[i] * tpos[i] < 0.0f && vec[i] > 0.0f) vec[i] += 2.0f * sgMathAbsF(tpos[i]);
            if (cp[i] < 0.0f) vec[i] = -vec[i];
        }
        sgVector3Add(tpos, tpos, vec);
        sgMatrixRotTransVector3(tpos, pobb->mat, tpos);
        sgVector3Sub(pecc->repel, tpos, psp->center);
    }
    EnemyScratchFree(7);
}

/* ---------------------------------------------------------------- pushing the others away */

static void move_part(sfCldPart *pp, float *move)
{
    sfCldBody *pcb;

    if (!pp) return;
    pcb = sfCldPartWorldBody(pp);
    switch (sfCldPartType(pp)) {
    case SF_CLD_TYPE_LINE:
        sgVector3Add(pcb->line.start, pcb->line.start, move);
        sgVector3Add(pcb->line.end, pcb->line.end, move);
        break;
    case SF_CLD_TYPE_SPHERE:
        sgVector3Add(pcb->sphere.center, pcb->sphere.center, move);
        break;
    case SF_CLD_TYPE_AABB:
    case SF_CLD_TYPE_OFFSET_AABB:
        sgVector3Add(pcb->aabb.bmin, pcb->aabb.bmin, move);
        sgVector3Add(pcb->aabb.bmax, pcb->aabb.bmax, move);
        break;
    case SF_CLD_TYPE_OBB:
        sgVector3Add(pcb->obb.mat[3], pcb->obb.mat[3], move);
        break;
    }
}

// XBOX 0x00058da0 PC 0x00453420
static void move_player_part(int player, float *move)
{
    sfAllocateList *plist;
    sfCldObject *pco;
    EnClPlayerPart *pcp;

    plist = &en_cl_work.player_cld_part_list;
    pco = EnemyGetPlayerCollideObj(player);
    pcp = sfAllocateListTop(plist);
    while (pcp) {
        if (pcp->player == player) move_part(pcp->part, move);
        pcp = sfAllocateListNext(plist, pcp);
    }
    sfCldObjectUpdate(pco);
}

// XBOX 0x00058e50 PC 0x00453520
static void move_enemy_part(EnemyCollision *cld, float *move)
{
    int i, n;
    sfCldObject *pco;
    sfCldPart *pp;

    pco = &cld->cld;
    n = pco->n_parts;
    for (i = 0; i < n; i++) {
        pp = sfCldObjectPart(pco, i);
        if (pp) move_part(pp, move);
    }
}

/* ---------------------------------------------------------------- a ball against the others */

/* By EnemyClPriority: how heavy each is. When two are pushed apart, the share of each is the other one's weight divided by the sum of both. */
static float weight_rate[6] = { 1.0f, 100.0f, 9.0f, 3.0f, 1.0f, 0.0f };

/* Of the things that the last test found: the nearest one, and of it the nearest part. *pecc says how the ball must move; what the other one has to
   move is done here. Who gives way:
   - Something that is neither one of the people nor an enemy of this frame (the camera, a place where no enemy may go), a dead one of the people, and
   a heavier enemy never do: the ball goes the whole way, or, if it is S_HEAVY itself, stays.
   - A FEATHER always goes the whole way itself. S_HEAVY stays, and the other goes the whole way; two S_HEAVY share it.
   - All others share the way by weight_rate. An enemy that had its turn already keeps its part as a move for the next frame. */
// XBOX 0x0005b350 PC 0x00455ef0
static void collide_nearest_chara(EnClColisChara *pecc, sgSphere *psp, EnemyCollision *pec, sfCldObject **pobj, int pcount)
{
    sfCldObject *pc, *pcm, *myobj;
    sfCldPart *pp, *ppm;
    int i, j, nm, npm, p_ig;
    sgVec4 vec, tpos;
    float d, dm;
    sgOBB obb, *pobb;
    int myweight, tweight;
    sfObj *tobj;
    EnemyCollision *tcld;
    EnemyPlayerType pn;

    nm = sfCldTestResultNObjects();
    dm = FLOAT_BIG;
    pcm = 0;
    myobj = &pec->cld;
    p_ig = pec->player_ignore;

    /* the nearest thing that is not the enemy itself and had no turn yet */
    for (i = 0; i < nm; i++) {
        pc = sfCldTestResultObject(i);
        if (pc != myobj && (!p_ig || EnemyCheckPlayerCollideObj(pc) == ENEMY_PLAYER_TYPE_NOTHING)) {
            for (j = 0; j < pcount; j++) {
                if (pc == pobj[j]) break;
            }
            if (j == pcount) {
                sgVectorCopy(vec, pc->tree_object.bounding_ball.center);
                sgVector3Sub(tpos, vec, psp->center);
                d = sgVector3Dot(tpos, tpos);
                if (d < dm) {
                    dm = d;
                    pcm = pc;
                }
            }
        }
    }
    if (!pcm) {
        pecc->htype = EN_CL_HTYPE_NOHIT;
        return;
    }

    /* its nearest part, of those that touch the ball */
    {
        sfCldPart *parts[SF_CLD_PART_MAX];

        npm = pcm->n_parts;
        for (i = 0; i < npm; i++) parts[i] = sfCldObjectPart(pcm, i);
        nm = sfCldTestResultNParts();
        dm = FLOAT_BIG;
        ppm = 0;
        for (i = 0; i < nm; i++) {
            pp = sfCldTestResultPart(i);
            for (j = 0; j < npm; j++) {
                if (pp == parts[j]) {
                    sfCldPartGetCenter(pp, tpos);
                    sgVector3Sub(tpos, tpos, psp->center);
                    d = sgVector3Dot(tpos, tpos);
                    if (d < dm) {
                        dm = d;
                        ppm = pp;
                    }
                    break;
                }
            }
        }
    }
    if (!ppm) {
        pecc->htype = EN_CL_HTYPE_NOHIT;
        return;
    }
    if (sfCldPartKind(ppm) & CLD_KIND_PLAYER_BODY) pec->result |= CLD_PLAYER;

    /* the ball's way out. j: only sideways, so ball and part are put at the same height */
    if (pec->type == EN_CL_TYPE_NORMAL_H || pec->type == EN_CL_TYPE_THROUGH_WALL_H) j = 1;
    else j = 0;
    sgVectorCopy(vec, pcm->tree_object.bounding_ball.center);
    switch (sfCldPartType(ppm)) {
    case SF_CLD_TYPE_AABB:
    case SF_CLD_TYPE_OFFSET_AABB:
        calc_repel_aabb(pecc, psp, &sfCldPartWorldBody(ppm)->aabb, j);
        break;
    case SF_CLD_TYPE_OBB:
        pobb = &sfCldPartWorldBody(ppm)->obb;
        obb = *pobb;
        if (j) {
            vec[1] = psp->center[1];
            obb.mat[3][1] = psp->center[1];
        }
        calc_repel_obb(pecc, psp, &obb, vec);
        break;
    default:
        {
            sgSphere sphere;

            sfCldPartMakeSphere(ppm, &sphere);
            if (j) {
                vec[1] = psp->center[1];
                sphere.center[1] = psp->center[1];
            }
            calc_repel(pecc, psp, &sphere, vec);
        }
        break;
    }
    pobj[pcount] = pcm;

    /* who gives way */
    tobj = EnemyClGetObj(pcm);
    myweight = pec->priority;
    if (myweight == EN_CL_PRIO_FEATHER) return;
    if (tobj) {
        tcld = EnemyObjCollisionData(tobj);
        tweight = tcld->priority;
        tcld->result |= CLD_CHARA;
        if (myweight > tweight || (tweight == EN_CL_PRIO_S_HEAVY && myweight != EN_CL_PRIO_S_HEAVY)) return;
    } else {
        pn = EnemyCheckPlayerCollideObj(pcm);
        if (pn != ENEMY_PLAYER_TYPE_NOTHING) {
            if (EnemyIsPlayerDead(pn)) {
                if (myweight == EN_CL_PRIO_S_HEAVY) sgVectorClear(pecc->repel);
                return;
            }
            tweight = EN_CL_PRIO_PLAYER;
        } else {
            if (myweight == EN_CL_PRIO_S_HEAVY) sgVectorClear(pecc->repel);
            return;
        }
    }
    /* MATCH: the share is kept in `d`. The prototype has a variable of its own for it (pr); with that, d and dm change places on the stack, in all
       of some 40 forms of this block and of the two loops above that were tried */
    if (myweight == EN_CL_PRIO_S_HEAVY && tweight != EN_CL_PRIO_S_HEAVY) d = 0.0f;
    else d = weight_rate[tweight] / (weight_rate[myweight] + weight_rate[tweight]);
    sgVector3Scale(tpos, pecc->repel, d - 1.0f);
    sgVector3Scale(pecc->repel, pecc->repel, d);
    if (tobj) {
        move_enemy_part(tcld, tpos);
        sgVector3AddXYZInline(tcld->move, tcld->move, tpos);
    } else {
        move_player_part(pn, tpos);
        EnemyPlayerPush(pn, tpos);
    }
}

/* Pushes a ball at pos away from the nearest other one and adds that to pobj, those that had their turn already. Returns 1 if there was one. */
// XBOX 0x0005b820 PC 0x004563a0
static int hit_test_chara(EnemyCollision *pec, float *pos, float radius, sfCldObject **pobj, int pcount)
{
    int nobjs;
    EnClColisChara ecc;
    sfCldObject *pco;
    sfCldPart *pcp;
    sfCldBody *pcb;

    pco = en_cl_work.testobj;
    if (!pco) return 0;
    pcp = sfCldObjectPart(pco, 0);
    if (!pcp) return 0;
    pcb = sfCldPartWorldBody(pcp);
    sfCldPartSetType(pcp, SF_CLD_TYPE_SPHERE);
    sgVectorCopy(pcb->sphere.center, pos);
    pcb->sphere.radius = radius;
    sfCldObjectUpdate(pco);
    nobjs = sfCldTestObjectByKindAND(pco, CLD_KIND_PLAYER_BODY | CLD_KIND_ENEMY_BODY);
    if (nobjs < 1) return 0;
    collide_nearest_chara(&ecc, &pcb->sphere, pec, pobj, pcount);
    switch (ecc.htype) {
    case EN_CL_HTYPE_NORMAL:
    case EN_CL_HTYPE_GRAZE:
        if (pec->type == EN_CL_TYPE_NORMAL_H || pec->type == EN_CL_TYPE_THROUGH_WALL_H) ecc.repel[1] = 0.0f;
        sgVector3Add(pos, pos, ecc.repel);
        break;
    default:
        return 0;
    }
    return 1;
}

/* the same for an enemy; 0 for the types that go through the others */
static int collide_chara(EnemyCollision *pec, float *pos, sfCldObject **pobj, int pcount)
{
    sfCldPart *pp;
    sfCldBody *pcb;

    pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
    if (!pp) return 0;
    pcb = sfCldPartLocalBody(pp);
    switch (pec->type) {
    case EN_CL_TYPE_NORMAL:
    case EN_CL_TYPE_NORMAL_H:
    case EN_CL_TYPE_NORMAL_W:
    case EN_CL_TYPE_THROUGH_WALL:
    case EN_CL_TYPE_THROUGH_WALL_H:
        return hit_test_chara(pec, pos, pcb->sphere.radius, pobj, pcount);
    default:
        return 0;
    }
}

/* ---------------------------------------------------------------- one enemy's way */

/* Returns 1 if there is a wall between pos and tpos: then tpos becomes the point where it is. */
// XBOX 0x00058ef0 PC 0x00453610
static int check_collide_line(float *tpos, float *pos)
{
    sgPolygon *poly;
    sgLine *line;
    sgPlane *plane;
    int r;

    r = 0;
    line = EnemyScratchAllocate(3);
    plane = (sgPlane *)(line + 1);
    sgVectorCopy(line->start, pos);
    sgVectorCopy(line->end, tpos);
    poly = sfMaphitHybTestLineFrontHit(line);
    if (poly) {
        sgPolygonGetPlane(poly, plane);
        if (sgLineIntersectPlane(line, plane, tpos)) r = 1;
    }
    EnemyScratchFree(3);
    return r;
}

/* the same, but only for the polygons that polygon_check_type names, and also from behind */
// XBOX 0x0005b8e0 PC 0x00456470
static int check_collide_line_with_type(float *tpos, float *pos)
{
    sgPolygon *poly;
    sgLine *line;
    sgPlane *plane;
    int i, npolys, t, r;

    line = EnemyScratchAllocate(3);
    plane = (sgPlane *)(line + 1);
    sgVectorCopy(line->start, pos);
    sgVectorCopy(line->end, tpos);
    npolys = sfMaphitTestLine(line);
    r = 0;
    if (npolys) {
        t = en_cl_work.polygon_check_type;
        for (i = 0; i < npolys; i++) {
            poly = sfMaphitTestResultPolygon(i);
            if (!check_polygon_material(t, poly)) continue;
            sgPolygonGetPlane(poly, plane);
            if (!check_polygon_slope(t, plane)) continue;
            if (sgLineIntersectPlane(line, plane, tpos)) {
                sgVectorCopy(line->end, tpos);
                r = 1;
            }
        }
    }
    EnemyScratchFree(3);
    return r;
}

/* One step of the way: first out of the others, then out of the walls. Returns 0 if pos has moved. After five pushes by the others, or by walls, it
   gives up, and the step does not take place.
   pobj and ppoly have room for four; the fifth is written behind them, into working space that nobody needs at that moment. */
// XBOX 0x0005ba70 PC 0x00456600
static int collide_one_main(EnemyCollision *pec, float *pos, float *move)
{
    float *tpos, *tmove;
    float move_dist;
    int count, retv;
    sfCldObject **pobj;
    sfCldPart *pp;
    sfCldBody *pcb;
    float r;
    sgVec4 tpos2;
    sgPolygon **ppoly;
    float d;

    retv = 1;
    tpos = EnemyScratchAllocate(3);
    sgVector3Add(tpos, pos, move);
    pobj = (sfCldObject **)(tpos + 8);
    count = 0;
    while (collide_chara(pec, tpos, pobj, count)) {
        pec->result |= CLD_CHARA;
        count++;
        if (count > 4) goto end;
    }
    switch (pec->type) {
    case EN_CL_TYPE_NORMAL:
    case EN_CL_TYPE_NORMAL_H:
    case EN_CL_TYPE_NORMAL_W:
    case EN_CL_TYPE_THROUGH_CHARA:
    case EN_CL_TYPE_THROUGH_CHARA_W:
        /* not through a wall. The second line begins a little behind pos: it also finds a wall that pos itself is already in */
        check_collide_line(tpos, pos);
        pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
        if (pp) {
            pcb = sfCldPartWorldBody(pp);
            r = pcb->sphere.radius;
            sgVector3Sub(tpos2, tpos, pos);
            sgVectorNormalize(tpos2, tpos2);
            sgVector3Scale(tpos2, tpos2, r * 0.8f);
            sgVector3Sub(tpos2, pos, tpos2);
            check_collide_line(tpos, tpos2);
        }
        break;
    }
    tmove = tpos + 4;
    sgVector3Sub(tmove, tpos, pos);
    move_dist = sgMathSqrtF(sgSquareSum3(tmove[0], tmove[1], tmove[2])) + pec->expand;
    ppoly = (sgPolygon **)(tpos + 8);
    count = 0;
    while ((retv = collide_map(pec, tpos, tmove, ppoly, count)) != EN_CL_REPEL_NOTHING) {
        pec->result |= CLD_MAP;
        if (retv == EN_CL_REPEL_FLOOR) pec->result |= CLD_FLOOR;
        count++;
        if (count > 4) goto end;
        sgVector3Sub(tmove, tpos, pos);
    }
    d = sgSquareSum3(tmove[0], tmove[1], tmove[2]);   /* the walls must not make the way longer, but for what the ball has grown */
    if (d > move_dist * move_dist) {
        sgVector3Scale(tmove, tmove, sgMathDivSqrtF(move_dist, d));
        sgVector3Add(tpos, pos, tmove);
    }
    sgVectorCopy(pos, tpos);
    retv = 0;
end:
    EnemyScratchFree(3);
    return retv;
}

/* The whole way of this frame, from where the enemy was after the last EnemyCollide (old_pos) to pos + move: so what its animation or its own code
   has moved it is tested too, unless EnemyClResetPos was called. In steps no longer than the ball's radius, or 20 cm if that is more. */
// XBOX 0x0005bd60 PC 0x004569c0
static void collide_one(EnemyCollision *pec, float *pos)
{
    float *move, *tpos;
    int ct;
    float r, d;
    sfCldPart *pp;
    sfCldBody *pcb;
    sgVec4 tpos2;
    float d2;

    move = EnemyScratchAllocate(2);
    tpos = move + 4;
    move[0] = pec->move[0];
    move[1] = pec->move[1];
    move[2] = pec->move[2];
    move[3] = 0.0f;
    sgVector3Add(tpos, pos, move);
    if (!pec->reset) {
        pos[0] = pec->old_pos[0];
        pos[1] = pec->old_pos[1];
        pos[2] = pec->old_pos[2];
        pos[3] = 0.0f;
    }
    switch (pec->type) {
    case EN_CL_TYPE_NORMAL:
    case EN_CL_TYPE_NORMAL_H:
    case EN_CL_TYPE_NORMAL_W:
    case EN_CL_TYPE_THROUGH_CHARA:
    case EN_CL_TYPE_THROUGH_CHARA_W:
        /* not through a wall. The second line begins a little behind pos: it also finds a wall that pos itself is already in */
        check_collide_line(tpos, pos);
        pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
        if (pp) {
            pcb = sfCldPartWorldBody(pp);
            r = pcb->sphere.radius;
            sgVector3Sub(tpos2, tpos, pos);
            sgVectorNormalize(tpos2, tpos2);
            d = r * 0.8f;
            sgVector3Scale(tpos2, tpos2, d);
            sgVector3Sub(tpos2, pos, tpos2);
            check_collide_line(tpos, tpos2);
        }
        break;
    }
    sgVector3Sub(move, tpos, pos);
    d = sgVector3Length(move);
    if (pec->move_part_n < 0) {
        sgVectorCopy(pos, tpos);
        goto end;
    }
    pp = sfCldObjectPart(&pec->cld, pec->move_part_n);
    if (!pp) {
        sgVectorCopy(pos, tpos);
        goto end;
    }
    pcb = sfCldPartWorldBody(pp);
    r = pcb->sphere.radius;
    ct = 1;
    if (r > 0.0f) {
        if (r < METER(0.2f)) r = METER(0.2f);
        if (r < d) {
            do {
                ct++;
                d2 = 1.0f / itof(ct);
            } while (r < d * d2);
            sgVector3Scale(move, move, d2);
        }
    }
    while (ct--) {
        if (collide_one_main(pec, pos, move)) break;
    }
    if (pec->result & CLD_CHARA) collide_one_main(pec, pos, sg_vector_zero);        /* once more without a move, to get free of the others */
end:
    EnemyScratchFree(2);
}

/* ---------------------------------------------------------------- all of them, once per frame */

/* The people's parts are taken off their bones for the time of EnemyCollide, so that they can be moved. They begin where the enemies have pushed them
   already in this frame (EnemyGetPlayerCompelMove). */
// XBOX 0x00058f70 PC 0x004536b0
static void player_cld_set(void)
{
    sfAllocateList *plist;
    int i, j, n;
    sfCldObject *pco;
    sfCldPart *pp;
    EnClPlayerPart *pcp;
    float *move;

    plist = &en_cl_work.player_cld_part_list;
    for (i = 0; i < ENEMY_PLAYER_TYPE_MAX; i++) {
        if (!EnemyIsPlayerExistence(i)) continue;
        pco = EnemyGetPlayerCollideObj(i);
        sfCldObjectUpdate(pco);
        move = EnemyGetPlayerCompelMove(i);
        n = pco->n_parts;
        for (j = 0; j < n; j++) {
            pcp = sfAllocateListAllocate(plist);
            if (!pcp) continue;
            pp = sfCldObjectPart(pco, j);
            if (!pp) continue;
            pcp->original = *sfCldPartWorldBody(pp);
            pcp->part = pp;
            pcp->parent = sfCldPartParent(pp);
            if (pcp->parent) sfCldPartSetParent(pp, 0);
            pcp->player = i;
            move_part(pp, move);
        }
        sfCldObjectUpdate(pco);
    }
}

// XBOX 0x000590c0 PC 0x00453890
static void player_cld_recovery(void)
{
    sfAllocateList *plist;
    EnClPlayerPart *pcp, *npcp;

    plist = &en_cl_work.player_cld_part_list;
    pcp = sfAllocateListTop(plist);
    while (pcp) {
        npcp = sfAllocateListNext(plist, pcp);
        sfCldPartSetParent(pcp->part, pcp->parent);
        *sfCldPartWorldBody(pcp->part) = pcp->original;
        sfAllocateListFree(plist, pcp);
        pcp = npcp;
    }
}

/* the camera is a thing too, so that enemies do not come too near to it */
static void set_camera_obj(void)
{
    sfCldObject *pco;
    sfCldPart *pp;
    sfCldBody *pcb;

    pco = en_cl_work.camobj;
    if (!pco) return;
    pp = sfCldObjectPart(pco, 0);
    if (!pp) return;
    pcb = sfCldPartWorldBody(pp);
    if (!pcb) return;
    sfCldPartSetType(pp, SF_CLD_TYPE_SPHERE);
    EnemyGetCameraPos(pcb->sphere.center);
    pcb->sphere.radius = METER(0.3f);
    sfCldPartSetKind(pp, CLD_KIND_ENEMY_BODY);
    sfCldEntryObject(pco);
}

/* and so are the places of the scene where no enemy may go */
// XBOX 0x00059130 PC 0x00453900
static void set_donotenterarea(void)
{
    sfCldObject *pco;
    sfCldPart *pp;
    sfCldBody *pcb;
    int n;
    EnemyAreaBox *pa;

    pa = EnemyGetDoNotEnterAreaInScene(0);
    if (pa) {
        pco = sgMalloc(0, sizeof(sfCldObject));
        en_cl_work.donotenterareaobj = pco;
        if (!pco) return;
        sfCldObjectConstruct(pco);
        n = 0;
        while (pa) {
            sfCldObjectSetNParts(pco, n + 1);
            pp = sfCldObjectPart(pco, n);
            if (!pp) {
                if (!n) {
                    sfCldObjectDestruct(pco);
                    sgFree(0, pco);
                    en_cl_work.donotenterareaobj = 0;
                }
                break;
            }
            sfCldPartSetType(pp, SF_CLD_TYPE_AABB);
            pcb = sfCldPartWorldBody(pp);
            pcb->aabb.bmin[0] = pa->x_mini;
            pcb->aabb.bmin[1] = pa->y_mini;
            pcb->aabb.bmin[2] = pa->z_mini;
            pcb->aabb.bmax[0] = pa->x_max;
            pcb->aabb.bmax[1] = pa->y_max;
            pcb->aabb.bmax[2] = pa->z_max;
            sfCldPartSetKind(pp, CLD_KIND_ENEMY_BODY);
            n++;
            pa = EnemyGetDoNotEnterAreaInScene(n);
        }
        if (n) sfCldEntryObject(pco);
    } else {
        en_cl_work.donotenterareaobj = 0;
    }
}

static void delete_donotenterarea(void)
{
    if (en_cl_work.donotenterareaobj) {
        sfCldObjectDestruct(en_cl_work.donotenterareaobj);
        sgFree(0, en_cl_work.donotenterareaobj);
        en_cl_work.donotenterareaobj = 0;
    }
}

/* the heavy ones first, and among equals those that go furthest */
// XBOX 0x00059230 PC 0x00453a10
static void sort_data(void)
{
    EnemyCollisionTmp *ptmp, *pst, *ptbase, *ptt;
    EnemyCollision *pec, **pprev;
    int i, j, m, pm, pt;
    float dm;

    m = en_cl_work.number;
    if (!m) return;
    ptbase = sgMalloc(0, m * sizeof(EnemyCollisionTmp));
    ptmp = ptbase;
    pec = en_cl_work.colli_top;
    while (pec) {
        ptmp->pcld = pec;
        dm = sgSquareSum3(pec->move[0], pec->move[1], pec->move[2]);
        ptmp->move_dist = dm;
        ptmp->priority = pec->priority;
        ptmp++;
        pec = pec->next;
    }
    pst = ptbase;
    pprev = &en_cl_work.colli_top;
    i = 0;
    while (i < m) {
        if (!pst->pcld) {
            pst++;
            i++;
            continue;
        }
        pm = pst->priority;
        dm = pst->move_dist;
        ptt = pst;
        ptmp = pst + 1;
        for (j = i + 1; j < m; j++, ptmp++) {
            if (ptmp->pcld) {
                pt = ptmp->priority;
                if (pt < pm || (pt == pm && ptmp->move_dist > dm)) {
                    ptt = ptmp;
                    pm = pt;
                    dm = ptmp->move_dist;
                }
            }
        }
        pec = ptt->pcld;
        *pprev = pec;
        pprev = &pec->next;
        ptt->pcld = 0;
        if (ptt == pst) {
            pst++;
            i++;
        }
    }
    *pprev = 0;
    sgFree(0, ptbase);
}

/* Moves the enemies that have entered themselves in this frame; EnemyExecuteAfter calls it, after all of them have run. The people's shapes are put
   back at the end: they themselves are pushed by EnemyPlayerPush. */
// XBOX 0x0005bf80 PC 0x00456c60
void EnemyCollide(void)
{
    EnemyCollision *pec;
    float *pos;
    int i;

    sort_data();
    en_cl_work.testobj = sgMalloc(0, sizeof(sfCldObject));
    sfCldObjectConstruct(en_cl_work.testobj);
    sfCldObjectSetNParts(en_cl_work.testobj, 1);
    en_cl_work.camobj = sgMalloc(0, sizeof(sfCldObject));
    sfCldObjectConstruct(en_cl_work.camobj);
    sfCldObjectSetNParts(en_cl_work.camobj, 1);
    set_donotenterarea();
    en_cl_work.tmp_ecc = sgMalloc(0, sizeof(EnClColis));
    en_cl_work.tmp_ecc2 = sgMalloc(0, sizeof(EnClColis));
    pos = EnemyScratchAllocate(1);
    player_cld_set();
    set_camera_obj();
    pec = en_cl_work.colli_top;
    while (pec) {
        pec->getfunc(pec->obj, pos);
        if (pec->type == EN_CL_TYPE_NOMOVE) {       /* its move is thrown away */
            pec->expand = 0.0f;
            pec->move[0] = 0.0f;
            pec->move[1] = 0.0f;
            pec->move[2] = 0.0f;
            for (i = 0; i < 3; i++) pec->old_pos[i] = pos[i];
            pec->reset = 0;
            pec = pec->next;
            continue;
        }
        if (pec->type == EN_CL_TYPE_THROUGH_ALL) {
            pos[0] += pec->move[0];
            pos[1] += pec->move[1];
            pos[2] += pec->move[2];
        } else {
            collide_one(pec, pos);
        }
        pec->setfunc(pec->obj, pos);
        pec->expand = 0.0f;
        pec->move[0] = 0.0f;
        pec->move[1] = 0.0f;
        pec->move[2] = 0.0f;
        for (i = 0; i < 3; i++) pec->old_pos[i] = pos[i];
        pec->reset = 0;
        sfCldObjectUpdate(&pec->cld);
        pec = pec->next;
    }

    pec = en_cl_work.colli_top;             /* those that were pushed after their turn back to where their bones are */
    while (pec) {
        sfCldObjectUpdate(&pec->cld);
        pec = pec->next;
    }
    player_cld_recovery();
    EnemyScratchFree(1);
    sgFree(0, en_cl_work.tmp_ecc2);
    sgFree(0, en_cl_work.tmp_ecc);
    delete_donotenterarea();
    sfCldObjectDestruct(en_cl_work.camobj);
    sgFree(0, en_cl_work.camobj);
    sfCldObjectDestruct(en_cl_work.testobj);
    sgFree(0, en_cl_work.testobj);
}

/* ---------------------------------------------------------------- answers of a test. Whoever does not bring an EnemyClHitResult gets one of
   four that stand here, and gives it back at the end. For a wall `dist` is not measured along the line: it is how far the start is from the wall's
   plane, so less if the line comes in at a slant */

/* BUG (original): if all four are in use it gives the memory behind them, that is testobj to my_floor. It does not happen: at most
   three are in use at once. */
// XBOX 0x00059450 PC 0x00453c60
EnemyClHitResult *EnemyClHitResultTmpNew(void)
{
    EnemyClHitResult *res;
    int i;

    res = en_cl_work.tmp_result;
    i = 0;
    while (res->type != EN_CL_RESULT_VOID) {
        res++;
        i++;
        if (i >= 4) break;
    }
    return res;
}

// XBOX 0x00059480 PC 0x00453c90
void EnemyClHitResultTmpDelete(EnemyClHitResult *res) { res->type = EN_CL_RESULT_VOID; }
/* On the PC the linker made this one with another function of the same bytes: EnemyMushSkeletonControl calls it at 0x004fe1a0 there. */
// XBOX 0x00059490 PC 0x004fe1a0
float EnemyClHitResultGetDistance(EnemyClHitResult *res) { return res->dist; }
void EnemyClHitResultGetPos(EnemyClHitResult *res, float *pos) { sgVectorCopy(pos, res->cp); }
void EnemyClHitResultGetNormal(EnemyClHitResult *res, float *normal) { sgVectorCopy(normal, res->normal); }
/* On the Xbox the linker made this one with sgEMModelGlobalTexture (sg_emmodel.c), the first function of the program with these bytes; the
   place behind EnemyClHitResultTmpDelete, where the PC has it, is EnemyClHitResultGetDistance there. */
// XBOX 0x00020f50 PC 0x00453ca0
sgPolygon *EnemyClHitResultPolygon(EnemyClHitResult *res) { return res->u.poly; }
sfCldObject *EnemyClHitResultObject(EnemyClHitResult *res) { return res->u.cld; }

/* Returns 1 if a character was hit, or a wall that is more than `error` nearer than the end. At a slant a wall right at the end counts too (dist). */
// XBOX 0x000594a0 PC 0x00453cb0
int EnemyClHitResultCheckEffective(EnemyClHitResult *res, float error)
{
    int r;

    r = 0;
    switch (res->type) {
    case EN_CL_RESULT_WALL:
        if (res->dist < res->sdist - error) r = 1;
        break;
    case EN_CL_RESULT_CHARA:
        r = 1;
        break;
    }
    return r;
}

/* ---------------------------------------------------------------- lines and balls against walls. theta_mini and theta_max are no angles but cosines:
   only polygons count for which the dot product of their direction and `normal` lies between them (for the y axis a floor has -1 to -COS45) */

/* of the polygons the last sfMaphitTestLine found, the one nearest to the line's start */
// XBOX 0x0005c1d0 PC 0x00456e90
static int get_near_poly_data(EnemyClHitResult *res, int npolys, sgLine *line, float *normal, float theta_mini, float theta_max)
{
    float dist, d;
    int i, t;
    sgPolygon *poly;
    sgPlane plane;
    sgVec4 cpos;
    sgLine cline;

    if (!npolys) {
        en_cl_work.lasthit_poly = 0;
        return NEAR_POLY_NONE;
    }
    theta_mini -= EPSILON;
    theta_max += EPSILON;
    dist = FLOAT_BIG;
    cline = *line;
    t = en_cl_work.polygon_check_type;
    for (i = 0; i < npolys; i++) {
        poly = sfMaphitTestResultPolygon(i);
        if (!check_polygon_material(t, poly)) continue;
        sgPolygonGetPlane(poly, &plane);
        if (!check_polygon_slope(t, &plane)) continue;
        d = sgVector3Dot(plane.abcd, normal);
        if (d >= theta_mini && d <= theta_max) {
            d = sgPlaneDistance(&plane, line->start);
            if (d > -EPSILON && d < dist) {
                if (sgLineIntersectPlane(&cline, &plane, cpos)) {
                    res->type = EN_CL_RESULT_WALL;
                    res->u.poly = poly;
                    sgVectorCopy(res->cp, cpos);
                    sgVectorCopy(res->normal, plane.abcd);
                    res->normal[3] = 0.0f;
                    res->dist = d;
                    dist = d;
                    en_cl_work.lasthit_plane = plane;
                }
            }
        }
    }
    if (res->type != EN_CL_RESULT_WALL) return NEAR_POLY_NONE;
    en_cl_work.lasthit_poly = res->u.poly;
    return NEAR_POLY_FACE;
}

/* The same for a ball and its middle. An edge counts only if no polygon lies straight before the middle. */
// XBOX 0x0005c420 PC 0x00457110
static int get_near_poly_data_s(EnemyClHitResult *res, int npolys, sgSphere *sphere, float *normal, float theta_mini, float theta_max)
{
    float dist, dist2, d;
    int i, t, c;
    sgPolygon *poly;
    sgPlane plane;
    sgVec4 cpos;
    sgLine cline;

    if (!npolys) {
        en_cl_work.lasthit_poly = 0;
        return NEAR_POLY_NONE;
    }
    theta_mini -= EPSILON;
    theta_max += EPSILON;
    dist = dist2 = FLOAT_BIG;
    t = en_cl_work.polygon_check_type;
    for (i = 0; i < npolys; i++) {
        poly = sfMaphitTestResultPolygon(i);
        if (!check_polygon_material(t, poly)) continue;
        sgPolygonGetPlane(poly, &plane);
        if (!check_polygon_slope(t, &plane)) continue;
        d = sgVector3Dot(plane.abcd, normal);
        if (d >= theta_mini && d <= theta_max) {
            d = sgPlaneDistance(&plane, sphere->center);
            if (d > -EPSILON && d < dist) {
                sgVector3Scale(cpos, plane.abcd, sphere->radius);
                sgVector3Add(cline.start, sphere->center, cpos);
                sgVector3Sub(cline.end, sphere->center, cpos);
                c = 0;
                if (sgPolygonIntersectLine(poly, &cline, cpos)) {
                    if (d < dist) {
                        dist2 = -FLOAT_BIG;
                        dist = d;
                        c = 1;
                    }
                } else if (d < dist2) {
                    if (sgLineIntersectPlane(&cline, &plane, cpos)) {
                        dist2 = d;
                        c = 1;
                    }
                }
                if (c) {
                    res->type = EN_CL_RESULT_WALL;
                    res->u.poly = poly;
                    sgVectorCopy(res->cp, cpos);
                    sgVectorCopy(res->normal, plane.abcd);
                    res->normal[3] = 0.0f;
                    res->dist = d;
                    en_cl_work.lasthit_plane = plane;
                }
            }
        }
    }
    if (res->type != EN_CL_RESULT_WALL) return NEAR_POLY_NONE;
    en_cl_work.lasthit_poly = res->u.poly;
    if (dist2 > 0.0f) return NEAR_POLY_EDGE;
    return NEAR_POLY_FACE;
}

/* what is under somebody who stands at pos turned by rot: along his own y axis, from `limit` above pos to `limit` below it */
// XBOX 0x0005c700 PC 0x00457410
EnemyClHitResultType EnemyClCheckHitUnder(EnemyClHitResult *res, float *pos, float *rot, float limit)
{
    sgLine line;
    int npolys;
    sgVec4 under, vec;
    EnemyClHitResult *tres;
    EnemyClHitResultType r;

    if (res) tres = res;
    else tres = EnemyClHitResultTmpNew();
    EnemyQuatToVectorY(under, rot);
    sgVector3Scale(vec, under, limit);
    sgVector3Sub(line.start, pos, vec);
    sgVector3Add(line.end, pos, vec);
    npolys = sfMaphitTestLine(&line);
    tres->type = EN_CL_RESULT_NOTHING;
    get_near_poly_data(tres, npolys, &line, under, -1.0f, -COS45);
    r = tres->type;
    if (!res) EnemyClHitResultTmpDelete(tres);
    return r;
}

/* where the line from vtx1 to vtx2 goes into a ball; gives the way from vtx1, or -1 if it does not */
// XBOX 0x000594d0 PC 0x00453ce0
static float get_cross_point_line_sphere(float *cross, float *vtx1, float *vtx2, float *center, float radius)
{
    sgVec4 vec, vec2;
    float d, d2, d3;

    sgVector3Sub(vec, vtx2, vtx1);
    sgVector3Sub(vec2, center, vtx1);
    d = sgVector3Dot(vec, vec2);
    d2 = sgVector3Dot(vec, vec);
    if (d2 == 0.0f) return -1.0f;
    d /= d2;
    sgVector3Lerp(cross, vtx1, vtx2, d);
    sgVector3Sub(vec, cross, center);
    d3 = sgVector3Dot(vec, vec);
    d3 = radius * radius - d3;
    if (d3 < 0.0f) return -1.0f;
    d3 = sgMathSqrtF(d3 / d2);
    d -= d3;
    if (d < 0.0f) {
        if (d >= -(d3 + d3)) {
            sgVectorCopy(cross, vtx1);
            return 0.0f;
        }
        return -1.0f;
    }
    if (d > 1.0f) return -1.0f;
    sgVector3Lerp(cross, vtx1, vtx2, d);
    return d * sgMathSqrtF(d2);
}

/* a ball against the characters (which ones: player_only): looks only at the nearest one, and takes it if it is nearer than what res has
   already */
// XBOX 0x0005c7c0 PC 0x00457500
static void check_hit_chara_sphere(EnemyClHitResult *res, sgSphere *sphere, sfCldObject *ignore_cld)
{
    int ncld, i;
    sfCldObject *pc, *pcm;
    sfCldPart *pp;
    sgVec4 cp, vec, dir;
    float d, dm;
    int kind;

    pc = sgMalloc(0, sizeof(sfCldObject));
    sfCldObjectConstruct(pc);
    sfCldObjectSetNParts(pc, 1);
    pp = sfCldObjectPart(pc, 0);
    if (!pp) {
        ncld = 0;
    } else {
        sfCldPartSetType(pp, SF_CLD_TYPE_SPHERE);
        sfCldPartWorldBody(pp)->sphere = *sphere;
        sfCldObjectUpdate(pc);
        switch (en_cl_work.player_only) {
        case CHARA_PEOPLE:
            kind = CLD_KIND_PLAYER_BODY;
            break;
        case CHARA_ENEMY_TARGET:
            kind = CLD_KIND_ENEMY_TARGET;
            break;
        default:
            kind = CLD_KIND_ENEMY_BODY;
            if (!en_cl_work.player_ignore) kind |= CLD_KIND_PLAYER_BODY;
            break;
        }
        ncld = sfCldTestObjectByKindAND(pc, kind);
    }
    sfCldObjectDestruct(pc);
    sgFree(0, pc);
    if (!ncld) return;
    dm = FLOAT_BIG;
    pcm = 0;
    for (i = 0; i < ncld; i++) {
        pc = sfCldTestResultObject(i);
        if (pc != ignore_cld) {
            sgVectorCopy(cp, pc->tree_object.bounding_ball.center);
            sgVector3Sub(vec, cp, sphere->center);
            d = sgVector3Dot(vec, vec);
            if (d < dm) {
                dm = d;
                pcm = pc;
                sgVectorCopy(dir, vec);
            }
        }
    }
    if (!pcm) return;
    sgVector3Scale(dir, dir, sgMathDivSqrtF(1.0f, dm));
    if (EnemyClGetHitPos(pcm, cp, sphere->center, dir, sphere->radius)) {
        sgVector3Sub(vec, cp, sphere->center);
        d = sgVector3Length(vec);
        if (res->type == EN_CL_RESULT_NOTHING || d < res->dist) {
            res->type = EN_CL_RESULT_CHARA;
            res->dist = d;
            res->u.cld = pcm;
            sgVectorCopy(res->cp, cp);
        }
    }
}

/* The first wall on the line. If there is none, res keeps its type, and lasthit_poly becomes whatever polygon res had before. */
// XBOX 0x00059640 PC 0x00453ee0
static void check_hit_line(EnemyClHitResult *res, sgLine *line)
{
    sgPolygon *poly;
    sgPlane plane;
    EnemyClHitResult *cres;

    cres = check_cache(line, CACHE_ANY_WALL);
    if (cres) {
        *res = *cres;
    } else {
        poly = sfMaphitHybTestLineFrontHit(line);
        if (poly) {
            sgPolygonGetPlane(poly, &plane);
            if (sgLineIntersectPlane(line, &plane, res->cp)) {
                res->type = EN_CL_RESULT_WALL;
                res->u.poly = poly;
                sgVectorCopy(res->normal, plane.abcd);
                res->normal[3] = 0.0f;
                res->dist = sgPlaneDistance(&plane, line->start);
                set_cache(line, res, CACHE_ANY_WALL);
                en_cl_work.lasthit_plane = plane;
            }
        }
    }
    en_cl_work.lasthit_poly = res->u.poly;
}

/* the same, but looks through nets, iron and invisible walls (EnemyMapPolygonIsNoThrough) */
// XBOX 0x0005c9e0 PC 0x00457790
static void check_hit_line2(EnemyClHitResult *res, sgLine *line)
{
    sgPolygon *poly;
    sgPlane plane;
    int npolys, i;
    float d, dist;
    sgVec4 cpos;
    EnemyClHitResult *cres;
    sgLine tline;

    cres = check_cache(line, CACHE_NO_THROUGH);
    if (cres) {
        *res = *cres;
    } else {
        poly = sfMaphitHybTestLineFrontHit(line);
        if (poly) {
            sgPolygonGetPlane(poly, &plane);
            if (sgLineIntersectPlane(line, &plane, cpos)) {
                if (EnemyMapPolygonIsNoThrough(poly)) {
                    res->type = EN_CL_RESULT_WALL;
                    res->u.poly = poly;
                    sgVectorCopy(res->cp, cpos);
                    sgVectorCopy(res->normal, plane.abcd);
                    res->normal[3] = 0.0f;
                    res->dist = sgPlaneDistance(&plane, line->start);
                    set_cache(line, res, CACHE_NO_THROUGH);
                    en_cl_work.lasthit_plane = plane;
                } else {
                    /* Through this one, to what stops the view behind it. BUG (original): meant to be the nearest, but the back of a wall gives a
                       distance below 0, so it wins over the front of a nearer one. res->dist is then measured from here, not from the start, and
                       the answer is kept for this shorter line, so it does not help when the same question comes again. */
                    sgVectorCopy(tline.start, cpos);
                    sgVectorCopy(tline.end, line->end);
                    npolys = sfMaphitTestLine(&tline);
                    dist = FLOAT_BIG;
                    for (i = 0; i < npolys; i++) {
                        poly = sfMaphitTestResultPolygon(i);
                        if (EnemyMapPolygonIsNoThrough(poly)) {
                            sgPolygonGetPlane(poly, &plane);
                            d = sgPlaneDistance(&plane, cpos);
                            if (d < dist) {
                                res->type = EN_CL_RESULT_WALL;
                                res->u.poly = poly;
                                res->dist = d;
                                dist = d;
                                en_cl_work.lasthit_plane = plane;
                            }
                        }
                    }
                    if (res->type == EN_CL_RESULT_WALL) {
                        sgPolygonGetPlane(res->u.poly, &plane);
                        sgLineIntersectPlane(&tline, &plane, cpos);
                        sgVectorCopy(res->cp, cpos);
                        sgVectorCopy(res->normal, plane.abcd);
                        res->normal[3] = 0.0f;
                        set_cache(&tline, res, CACHE_NO_THROUGH);
                        en_cl_work.lasthit_plane = plane;
                    }
                }
            }
        }
    }
    en_cl_work.lasthit_poly = res->u.poly;
}

static void common_init(EnemyClHitResult *res, sgLine *line, float *start, float *end)
{
    res->type = EN_CL_RESULT_NOTHING;
    sgVectorCopy(line->start, start);
    sgVectorCopy(line->end, end);
    res->sdist = EnemyMeasureTargetDist(end, start);
}

/* The next functions look along the way from start to end */
// XBOX 0x00059740 PC 0x00454000
EnemyClHitResultType EnemyClCheckHitOnlyWall(EnemyClHitResult *res, float *start, float *end)
{
    sgLine line;
    EnemyClHitResult *tres;
    EnemyClHitResultType r;

    if (res) tres = res;
    else tres = EnemyClHitResultTmpNew();
    common_init(tres, &line, start, end);
    check_hit_line(tres, &line);
    r = tres->type;
    if (!res) EnemyClHitResultTmpDelete(tres);
    return r;
}

/* `height` over the way */
// XBOX 0x000597d0 PC 0x004540b0
EnemyClHitResultType EnemyClCheckHitOnlyWallPlus(EnemyClHitResult *res, float *start, float *end, float height)
{
    sgVec4 sp, ep;

    sgVectorCopy(sp, start);
    sgVectorCopy(ep, end);
    sp[1] -= height;
    ep[1] -= height;
    return EnemyClCheckHitOnlyWall(res, sp, ep);
}

// XBOX 0x0005cc60 PC 0x00457a40
EnemyClHitResultType EnemyClCheckHitOnlyFloor(EnemyClHitResult *res, float *start, float *end)
{
    sgLine line;
    int npolys;
    EnemyClHitResult *tres;
    EnemyClHitResultType r;

    if (res) tres = res;
    else tres = EnemyClHitResultTmpNew();
    common_init(tres, &line, start, end);
    npolys = sfMaphitTestLine(&line);
    get_near_poly_data(tres, npolys, &line, sg_vector_unit_y, -1.0f, -COS45);
    r = tres->type;
    if (!res) EnemyClHitResultTmpDelete(tres);
    return r;
}

/* STAND-IN, as in the PC source: this file's constants have a -0.2 (0x1fd5d0) between those of calc_repel_aabb and EnemyClStickFloor, and none of its
   functions in the program reads it: only CynFollow and two of the camera's do, which come later. So there was code that left no instruction, or a
   function the linker removed, somewhere between those two. The prototype's file has no such number. Where it stood and what it did is not
   known, and the name is ours. */
int polygon_faces_up(sgPlane *plane) { return plane->abcd[1] < -0.2f; }

/* the same plane, or as good as: two walls in one line, up to 60 (30 cm) apart */
// XBOX 0x00059830 PC 0x00454120
static int check_polygon_on_same_plane(sgPolygon *poly1, sgPolygon *poly2)
{
    sgPlane plane1, plane2;
    sgVec4 vec;

    if (!poly1 || !poly2) return 0;
    if (poly1 == poly2) return 1;
    sgPolygonGetPlane(poly1, &plane1);
    sgPolygonGetPlane(poly2, &plane2);
    sgVectorSub(vec, plane1.abcd, plane2.abcd);
    if (sgVector3Dot(vec, vec) < EPSILON && sgMathAbsF(vec[3]) < 60.0f) return 1;
    return 0;
}

/* a wall that `end` itself stands at (within `range`) does not count */
// XBOX 0x0005cd00 PC 0x00457b00
EnemyClHitResultType EnemyClCheckHitToWall(EnemyClHitResult *res, float *start, float *end, float range)
{
    sgLine line;
    sgPolygon *poly;
    EnemyClHitResult *tres;
    EnemyClHitResultType r;

    if (res) tres = res;
    else tres = EnemyClHitResultTmpNew();
    common_init(tres, &line, start, end);
    check_hit_line(tres, &line);
    if (tres->type) {
        poly = EnemyClCheckJustWall(end, range);
        if (check_polygon_on_same_plane(poly, tres->u.poly)) tres->type = EN_CL_RESULT_NOTHING;
    }
    r = tres->type;
    if (!res) EnemyClHitResultTmpDelete(tres);
    return r;
}

/* and if there is none, the way back too: walls count only from the front, so this finds those that face the other way */
// XBOX 0x0005cdb0 PC 0x00457bd0
EnemyClHitResultType EnemyClCheckHitToWallTwoWay(EnemyClHitResult *res, float *start, float *end, float range)
{
    sgLine line;
    sgPolygon *poly;
    sgVec4 vec;
    EnemyClHitResult *tres;
    EnemyClHitResultType r;

    if (res) tres = res;
    else tres = EnemyClHitResultTmpNew();
    common_init(tres, &line, start, end);
    check_hit_line(tres, &line);
    if (tres->type) {
        poly = EnemyClCheckJustWall(end, range);
        if (check_polygon_on_same_plane(poly, tres->u.poly)) {
            tres->type = EN_CL_RESULT_NOTHING;
            sgVector3Sub(vec, tres->cp, start);
            sgVector3Normalize(vec, vec);
            sgVector3Sub(line.end, tres->cp, vec);
        }
    }
    if (!tres->type) {
        sgVectorSwap(line.start, line.end);
        check_hit_line(tres, &line);
    }
    r = tres->type;
    if (!res) EnemyClHitResultTmpDelete(tres);
    return r;
}

/* only what one cannot see through */
// XBOX 0x0005ceb0 PC 0x00457d50
EnemyClHitResultType EnemyClCheckHitEyeOnlyWall(EnemyClHitResult *res, float *start, float *end)
{
    sgLine line;
    EnemyClHitResult *tres;
    EnemyClHitResultType r;

    if (res) tres = res;
    else tres = EnemyClHitResultTmpNew();
    common_init(tres, &line, start, end);
    check_hit_line2(tres, &line);
    r = tres->type;
    if (!res) EnemyClHitResultTmpDelete(tres);
    return r;
}

/* A ball. Any polygon that it touches and whose front is on the side of its middle. */
// XBOX 0x0005cf40 PC 0x00457e00
EnemyClHitResultType EnemyClCheckHitSphereOnlyWall(EnemyClHitResult *res, float *pos, float radius)
{
    sgSphere sphere;
    int npolys;
    EnemyClHitResult *tres;
    EnemyClHitResultType r;

    if (res) tres = res;
    else tres = EnemyClHitResultTmpNew();
    sgVectorCopy(sphere.center, pos);
    sphere.radius = radius;
    npolys = sfMaphitTestSphere(&sphere);
    tres->type = EN_CL_RESULT_NOTHING;
    tres->sdist = radius;
    get_near_poly_data_s(tres, npolys, &sphere, sg_vector_zero, -1.0f, 1.0f);
    r = tres->type;
    if (!res) EnemyClHitResultTmpDelete(tres);
    return r;
}

/* not those that look the same way as `normal` (30 degrees) */
// XBOX 0x0005cfe0 PC 0x00457ea0
EnemyClHitResultType EnemyClCheckHitSphereOnlyWallN(EnemyClHitResult *res, float *pos, float radius, float *normal)
{
    sgSphere sphere;
    int npolys;
    EnemyClHitResult *tres;
    EnemyClHitResultType r;

    if (res) tres = res;
    else tres = EnemyClHitResultTmpNew();
    sgVectorCopy(sphere.center, pos);
    sphere.radius = radius;
    npolys = sfMaphitTestSphere(&sphere);
    tres->type = EN_CL_RESULT_NOTHING;
    tres->sdist = radius;
    get_near_poly_data_s(tres, npolys, &sphere, normal, -1.0f, COS30);
    r = tres->type;
    if (!res) EnemyClHitResultTmpDelete(tres);
    return r;
}

// XBOX 0x0005d080 PC 0x00457f40
EnemyClHitResultType EnemyClCheckHitSphereOnlyChara(EnemyClHitResult *res, float *pos, float radius, sfObj *ignore_obj)
{
    sgSphere sphere;
    EnemyClHitResult *tres;
    EnemyClHitResultType r;
    EnemyCollision *pec;
    sfCldObject *ignore_cld;

    if (res) tres = res;
    else tres = EnemyClHitResultTmpNew();
    tres->type = EN_CL_RESULT_NOTHING;
    tres->sdist = radius;
    sgVectorCopy(sphere.center, pos);
    sphere.radius = radius;
    ignore_cld = 0;
    if (ignore_obj) {
        pec = EnemyObjCollisionData(ignore_obj);
        if (pec) ignore_cld = &pec->cld;
    }
    check_hit_chara_sphere(tres, &sphere, ignore_cld);
    r = tres->type;
    if (!res) EnemyClHitResultTmpDelete(tres);
    return r;
}

// XBOX 0x0005d120 PC 0x00457ff0
EnemyClHitResultType EnemyClCheckHitSphereOnlyPlayer(EnemyClHitResult *res, float *pos, float radius)
{
    sgSphere sphere;
    EnemyClHitResult *tres;
    EnemyClHitResultType r;

    if (res) tres = res;
    else tres = EnemyClHitResultTmpNew();
    tres->type = EN_CL_RESULT_NOTHING;
    tres->sdist = radius;
    sgVectorCopy(sphere.center, pos);
    sphere.radius = radius;
    en_cl_work.player_only = CHARA_PEOPLE;
    check_hit_chara_sphere(tres, &sphere, 0);
    en_cl_work.player_only = CHARA_ALL;
    r = tres->type;
    if (!res) EnemyClHitResultTmpDelete(tres);
    return r;
}

/* the parts of enemies that can be hit (EN_CL_TTYPE_ENEMY_TARGET) */
// XBOX 0x0005d1c0 PC 0x00458090
EnemyClHitResultType EnemyClCheckHitSphereEnemyTarget(EnemyClHitResult *res, float *pos, float radius, sfObj *ignore_obj)
{
    sgSphere sphere;
    EnemyClHitResult *tres;
    EnemyClHitResultType r;
    EnemyCollision *pec;
    sfCldObject *ignore_cld;

    if (res) tres = res;
    else tres = EnemyClHitResultTmpNew();
    tres->type = EN_CL_RESULT_NOTHING;
    tres->sdist = radius;
    sgVectorCopy(sphere.center, pos);
    sphere.radius = radius;
    ignore_cld = 0;
    if (ignore_obj) {
        pec = EnemyObjCollisionData(ignore_obj);
        if (pec) ignore_cld = &pec->cld;
    }
    en_cl_work.player_only = CHARA_ENEMY_TARGET;
    check_hit_chara_sphere(tres, &sphere, ignore_cld);
    en_cl_work.player_only = CHARA_ALL;
    r = tres->type;
    if (!res) EnemyClHitResultTmpDelete(tres);
    return r;
}

/* Something of this size at hpos that moves along hdir: where does it hit cld? Looks at Henry, Cynthia and the parts of enemies that can be damaged,
   not at Eileen. The way begins 1 m behind the thing's back and ends at its front. If it misses a part that the thing touches, the way toward that
   part's middle counts instead. Returns 1 if pos is the point: of several parts the one that is hit first. BUG (original): for balls and for boxes
   along the axes, line2's vec is multiplied by size though it has a length already, so the line ends far behind the part. At the Twins' box this
   helps: the line as meant could end before it. For an OBB d is measured from hpos, not from the start of the way; without effect: only Cynthia in
   her other dress has a second part beside one, and it is the same box. */
// XBOX 0x000598c0 PC 0x004541e0
int EnemyClGetHitPos(sfCldObject *cld, float *pos, float *hpos, float *hdir, float size)
{
    sfCldPart *tcp;
    sfCldBody *tcb;
    sgVec4 tpos, vec;
    sgSphere sphere;
    sgLine line, line2;
    int i, m;
    float d, dm, dn;

    sgVectorCopy(sphere.center, hpos);
    sphere.radius = size;
    sgVector3Scale(vec, hdir, size + METER(1.0f));
    sgVector3Sub(line.start, hpos, vec);
    sgVector3Scale(vec, hdir, size);
    sgVector3Add(line.end, hpos, vec);
    m = cld->n_parts;
    dm = FLOAT_BIG;
    for (i = 0; i < m; i++) {
        tcp = sfCldObjectPart(cld, i);
        if (tcp && sfCldPartKind(tcp) & (CLD_KIND_PLAYER_BODY | CLD_KIND_ENEMY_TARGET)) {
            tcb = sfCldPartWorldBody(tcp);
            d = dm;
            switch (sfCldPartType(tcp)) {
            case SF_CLD_TYPE_AABB:
            case SF_CLD_TYPE_OFFSET_AABB:
                if (sgSphereCollideAABB(&sphere, &tcb->aabb)) {
                    if (sgLineIntersectAABB(&line, &tcb->aabb, tpos)) {
                        sgVector3Sub(vec, tpos, line.start);
                        d = sgVector3Length(vec);
                    } else {
                        sgVector3Add(vec, tcb->aabb.bmin, tcb->aabb.bmax);
                        sgVector3Scale(vec, vec, 0.5f);
                        sgVector3Sub(vec, vec, hpos);
                        sgVector3Normalize(vec, vec);
                        sgVector3Scale(vec, vec, size + METER(1.0f));
                        sgVector3Sub(line2.start, hpos, vec);
                        sgVector3Scale(vec, vec, size);
                        sgVector3Add(line2.end, hpos, vec);
                        if (sgLineIntersectAABB(&line2, &tcb->aabb, tpos)) {
                            sgVector3Sub(vec, tpos, line.start);
                            d = sgVector3Length(vec);
                        }
                    }
                }
                break;
            case SF_CLD_TYPE_SPHERE:
                sgVector3Sub(vec, hpos, tcb->sphere.center);
                dn = sgVector3Length(vec);
                if (dn <= tcb->sphere.radius + size) {
                    dn = get_cross_point_line_sphere(tpos, line.start, line.end, tcb->sphere.center, tcb->sphere.radius);
                    if (dn >= 0.0f) {
                        d = dn;
                    } else {
                        sgVector3Sub(vec, tcb->sphere.center, hpos);
                        sgVector3Normalize(vec, vec);
                        sgVector3Scale(vec, vec, size + METER(1.0f));
                        sgVector3Sub(line2.start, hpos, vec);
                        sgVector3Scale(vec, vec, size);
                        sgVector3Add(line2.end, hpos, vec);
                        dn = get_cross_point_line_sphere(tpos, line2.start, line2.end, tcb->sphere.center, tcb->sphere.radius);
                        if (dn >= 0.0f) d = dn;
                    }
                }
                break;
            case SF_CLD_TYPE_OBB:
                if (sgSphereCollideOBB(&sphere, &tcb->obb)) {
                    if (sgLineIntersectOBB(&line, &tcb->obb, tpos)) {
                        sgVector3Sub(vec, tpos, line.start);
                        d = sgVector3Length(vec);
                    } else {
                        sgVector3Sub(vec, tcb->obb.mat[3], hpos);
                        sgVector3Normalize(vec, vec);
                        sgVector3Scale(vec, vec, size + METER(1.0f));
                        sgVector3Sub(line2.start, hpos, vec);
                        sgVector3Add(line2.end, hpos, vec);
                        if (sgLineIntersectOBB(&line2, &tcb->obb, tpos)) {
                            sgVector3Sub(vec, tpos, hpos);
                            d = sgVector3Length(vec);
                        }
                    }
                }
                break;
            }
            if (d < dm) {
                dm = d;
                sgVectorCopy(pos, tpos);
            }
        }
    }
    if (dm < FLOAT_BIG) return 1;
    return 0;
}

/* ---------------------------------------------------------------- the wall somebody stands at */

// XBOX 0x00059d40 PC 0x004546a0
int EnemyClCheckInWall(float *pos) { return sfMaphitBSPTestPoint(pos); }

/* looks along z and x, there and back */
// XBOX 0x00059d50 PC 0x004546b0
static sgPolygon *EnemyClCheckJustWallOldType(float *pos, float range)
{
    sgPolygon *poly, *rpoly;
    sgLine line;
    sgPlane plane;
    float dm, d;
    int i;

    rpoly = 0;
    dm = FLOAT_BIG;
    sgVectorCopy(line.start, pos);
    sgVectorCopy(line.end, pos);
    if (sgMathAbsF(pos[1]) < EPSILON) {     /* at height 0 it looks 4 higher; probably because the floor is there */
        line.start[1] = -4.0f;
        line.end[1] = -4.0f;
    }
    for (i = 0; i < 4; i++) {
        switch (i) {
        case 0:                             /* along z */
            line.start[2] = pos[2] - range;
            line.end[2] = pos[2] + range;
            break;
        case 2:                             /* along x */
            line.start[0] = pos[0] - range;
            line.end[0] = (pos[0] + range);     /* MATCH: the parentheses; without them this case and case 0 share no code */
            line.start[2] = pos[2];
            line.end[2] = pos[2];
            break;
        default:                            /* the line before, the other way round */
            sgVectorSwap(line.start, line.end);
            break;
        }
        poly = sfMaphitHybTestLineFrontHit(&line);
        if (poly) {
            sgPolygonGetPlane(poly, &plane);
            d = sgPlaneDistance(&plane, pos);
            if (d < dm) {
                dm = d;
                rpoly = poly;
                en_cl_work.lasthit_plane = plane;
            }
        }
    }
    en_cl_work.lasthit_poly = rpoly;
    return rpoly;
}

/* The polygon within range with the smallest distance to its plane; upright ones before floors and ceilings.
   BUG (original): behind a wall the distance is below 0, so such a wall wins over the one in front of pos. */
// XBOX 0x00059ec0 PC 0x00454850
sgPolygon *EnemyClCheckJustWall(float *pos, float range)
{
    sgPolygon *poly, *rpoly;
    sgSphere sphere;
    sgPlane plane;
    float dm, d;
    int i, n;

    sgVectorCopy(sphere.center, pos);
    sphere.radius = range;
    n = sfMaphitTestSphere(&sphere);
    if (!n) return EnemyClCheckJustWallOldType(pos, range);
    dm = FLOAT_BIG;
    rpoly = 0;
    for (i = 0; i < n; i++) {
        poly = sfMaphitTestResultPolygon(i);
        sgPolygonGetPlane(poly, &plane);
        if (plane.abcd[1] < -COS45 || plane.abcd[1] > COS45) continue;
        d = sgPlaneDistance(&plane, pos);
        if (d < dm) {
            rpoly = poly;
            dm = d;
            en_cl_work.lasthit_plane = plane;
        }
    }
    if (!rpoly) {
        for (i = 0; i < n; i++) {
            poly = sfMaphitTestResultPolygon(i);
            sgPolygonGetPlane(poly, &plane);
            d = sgPlaneDistance(&plane, pos);
            if (d < dm) {
                rpoly = poly;
                dm = d;
                en_cl_work.lasthit_plane = plane;
            }
        }
    }
    en_cl_work.lasthit_poly = rpoly;
    return rpoly;
}

// XBOX 0x0005a050 PC 0x00454a10
int EnemyClGetWallNormal(float *normal, float *pos, float range)
{
    sgPolygon *poly;
    sgPlane *plane;

    poly = EnemyClCheckJustWall(pos, range);
    if (!poly) return 0;
    plane = &en_cl_work.lasthit_plane;
    sgPolygonGetPlane(poly, plane);
    if (normal) {
        sgVectorCopy(normal, plane->abcd);
        normal[3] = 0.0f;
    }
    return 1;
}

/* the point where the wall is, looked for along normal from `range` before pos to `range` behind it. Returns 0 if there is none */
// XBOX 0x0005a0a0 PC 0x00454a70
int EnemyClGetWallPos(float *wpos, float *pos, float *normal, float range)
{
    sgVec4 vec;
    sgLine line;
    sgPlane plane;
    sgPolygon *poly;

    sgVector3Scale(vec, normal, range);
    sgVector3Add(line.start, pos, vec);
    sgVector3Sub(line.end, pos, vec);
    poly = sfMaphitHybTestLineFrontHit(&line);
    if (!poly) return 0;
    sgPolygonGetPlane(poly, &plane);
    if (!sgLineIntersectPlane(&line, &plane, wpos)) return 0;
    return 1;
}

/* ---------------------------------------------------------------- stairs and floors */

/* Returns 0 in scenes where EnemyClCheckStairs is not to look for stairs. */
static int exist_stairs(void)
{
    int r;

    r = 1;
    switch (EnemyNowStage()) {
    case GAME_STAGE_FOREST:
        r = 0;
        break;
    case GAME_STAGE_PAST_HOME:
        if (EnemyNowScene() == SCENE_CM12_CORRIDOR) r = 0;
        break;
    }
    return r;
}

/* Returns 1 in the one place that does not count as stairs either: this scene below a height of 25 cm. It fixes nothing. */
static int fix_stairs(float *pos)
{
    if (EnemyNowStage() == GAME_STAGE_PAST_HOME && EnemyNowScene() == 15 && pos[1] > -50.0f) return 1;
    return 0;
}

/* Returns 1 if pos is on stairs; normal: the direction that stands on their slope (may be 0). Measures the height of the floor under pos and at eight
   points around it, 50 cm away. It is stairs if the heights differ by 30 cm or more, and if there are two neighboring points with flat floor (up to
   30 degrees), one of them at another height than pos, but neither by more than 80 cm. */
// XBOX 0x0005d270 PC 0x00458150
int EnemyClCheckStairs(float *pos, float *normal)
{
    EnemyClHitResult *cres;
    sgVec4 pos2, vec, vec2, dvec, cpos, spos[8];
    int ignore[8];
    sgPolygon *poly;
    sgLine line;
    sgPlane plane;
    int npolys, i, j, n, r;
    float d1, d2, hmin, hmax;

    if (!exist_stairs()) return 0;
    if (fix_stairs(pos)) return 0;
    cres = EnemyClHitResultTmpNew();
    r = 0;

    /* pos2: 1 m above pos, or just under the ceiling. From there it looks down */
    sgVectorCopy(line.start, pos);
    sgVector3Scale(vec, sg_vector_unit_y, -METER(1.0f));
    sgVector3Add(pos2, pos, vec);
    sgVectorCopy(line.end, pos2);
    poly = sfMaphitHybTestLineFrontHit(&line);
    if (poly) {
        sgPolygonGetPlane(poly, &plane);
        if (sgLineIntersectPlane(&line, &plane, pos2)) pos2[1] += 1.0f;
    }

    /* cpos: the floor under pos */
    sgVectorCopy(line.start, pos2);
    sgVector3Scale(dvec, sg_vector_unit_y, METER(4.0f));
    sgVector3Add(line.end, pos2, dvec);
    npolys = sfMaphitTestLine(&line);
    cres->type = EN_CL_RESULT_NOTHING;
    en_cl_work.polygon_check_type = EN_CL_POLY_EXISTENCE | EN_CL_POLY_FLOOR;
    if (get_near_poly_data(cres, npolys, &line, sg_vector_unit_y, -1.0f, -COS30)) {
        sgPolygonGetPlane(cres->u.poly, &plane);
        if (sgLineIntersectPlane(&line, &plane, cpos)) {
            /* spos: the floor at the eight points; ignore: there is none */
            for (i = 0; i < 8; i++) {
                EnemySinCosEasy(vec, i, 8);
                sgVector3Scale(vec, vec, METER(0.5f));
                sgVectorCopy(line.start, pos);
                sgVector3Add(line.end, pos, vec);
                ignore[i] = 1;
                if (sfMaphitHybTestLineFrontHit(&line)) {       /* a step, or a wall? Again from pos2: a wall is there too, so just before it */
                    sgVectorCopy(line.start, pos2);
                    sgVector3Add(line.end, pos2, vec);
                    poly = sfMaphitHybTestLineFrontHit(&line);
                    if (poly) {
                        sgPolygonGetPlane(poly, &plane);
                        if (!sgLineIntersectPlane(&line, &plane, vec)) continue;
                        sgVector3Sub(vec, vec, line.start);
                        d1 = sgVector3Length(vec);
                        sgVector3Scale(vec, vec, (d1 - 1.0f) / d1);
                        sgVector3Add(line.end, line.start, vec);
                    }
                }
                sgVectorCopy(line.start, line.end);
                sgVector3Add(line.end, line.end, dvec);
                npolys = sfMaphitTestLine(&line);
                if (!npolys) {
                    line.start[1] -= 200.0f;
                    npolys = sfMaphitTestLine(&line);
                }
                cres->type = EN_CL_RESULT_NOTHING;
                if (get_near_poly_data(cres, npolys, &line, sg_vector_unit_y, -1.0f, -COS30)) {
                    sgPolygonGetPlane(cres->u.poly, &plane);
                    if (sgLineIntersectPlane(&line, &plane, spos[i])) ignore[i] = 0;
                }
            }

            /* each point with its neighbor: dvec sums up the directions of the triangles that they make with cpos */
            sgVectorClear(dvec);
            hmin = hmax = cpos[1];
            n = 0;
            for (i = 0; i < 8; i++) {
                if (ignore[i]) continue;
                j = i < 7 ? i + 1 : 0;
                if (ignore[j]) {
                    i++;
                    continue;
                }
                hmin = sgMathMinF(hmin, spos[i][1]);
                hmax = sgMathMaxF(hmax, spos[i][1]);
                sgVector3Sub(vec, spos[i], cpos);
                sgVector3Sub(vec2, spos[j], cpos);
                d1 = sgMathAbsF(vec[1]);
                d2 = sgMathAbsF(vec2[1]);
                if (d1 < 1.0f && d2 < 1.0f) continue;
                if (d1 > METER(0.8f) || d2 > METER(0.8f)) continue;
                sgVector3Cross(vec, vec2, vec);
                sgVectorNormalize(vec, vec);
                sgVector3Add(dvec, dvec, vec);
                n++;
            }
            if (n && hmax - hmin >= 60.0f) {
                r = 1;
                if (normal) sgVectorNormalize(normal, dvec);
            }
        }
    }
    en_cl_work.polygon_check_type = EN_CL_POLY_ANY;
    EnemyClHitResultTmpDelete(cres);
    return r;
}

/* Returns 1 if there are walls on both sides within range. The first pair of lines goes along x. BUG (original): line.end[0] is not put back
   after them, so the second pair does not go along z but at 45 degrees to it. Between two long walls the answer is the same. */
// XBOX 0x0005a120 PC 0x00454b20
int EnemyClCheckNarrowPassage(float *pos, float range)
{
    sgLine line;

    sgVectorCopy(line.start, pos);
    sgVectorCopy(line.end, pos);
    line.end[0] = pos[0] - range;
    if (sfMaphitHybTestLineFrontHit(&line)) {
        line.end[0] = pos[0] + range;
        if (sfMaphitHybTestLineFrontHit(&line)) return 1;
    }
    line.end[2] = pos[2] - range;
    if (sfMaphitHybTestLineFrontHit(&line)) {
        line.end[2] = pos[2] + range;
        if (sfMaphitHybTestLineFrontHit(&line)) return 1;
    }
    return 0;
}

/* Polygon and plane of the last test that stores them; EnemyClCheckRepelWall, ...RepelWallLine, EnemyClGetWallPos, EnemyClCheckNarrowPassage and
   EnemyClMoveBalanceByFloor do not. To be asked right after a test that has found one: some leave old ones when they find nothing, and a kept answer
   (check_cache) brings no plane. */
// XBOX 0x0005a1e0 PC 0x00454bd0
sgPolygon *EnemyClGetLastHitPolygon(void) { return en_cl_work.lasthit_poly; }
// XBOX 0x0005a1f0 PC 0x00454be0
void EnemyClGetLastHitPlane(sgPlane *plane) { *plane = en_cl_work.lasthit_plane; }

/* 1: a kind that always stands upright */
// XBOX 0x0005a220 PC 0x00454c10
static int check_fix_normal(sfObj *obj, sgPlane *plane)         /* plane is not used */
{
    switch (EnemyObjKind(obj)) {
    case ENEMY_KIND_JINMEN:
    case ENEMY_KIND_TWINS:
    case ENEMY_KIND_SCRATCH:
    case ENEMY_KIND_NURSE:
        return 1;
    default:
        return 0;
    }
}

/* Turns the enemy so that it stands on the floor under it, and adds the move that brings it there. Returns 1 if there is no floor to stand on.
   "Under" is where its feet point; for the types ..._W the floor may be a wall or a ceiling. */
// XBOX 0x0005e960 PC 0x00459bd0
int EnemyClStickFloor(sfObj *obj)
{
    sgVec4 pos, cpos, under, vec, rot, trot;
    float h, fh, d;
    sgLine line, line2;
    sgPolygon *poly, *poly2;
    sgPlane plane;
    int f;

    /* the floor under where it will be after its move */
    EnemyObjGetCharaCenterPos(obj, pos);
    if (EnemyObjFlagCheck(obj, ENEMY_FLAG_TARGET_IS_MOVEPART) && EnemyObjCollisionData(obj)) {
        EnemyClMovePartGetPos(obj, vec);
        pos[0] = vec[0];
        pos[2] = vec[2];
    }
    EnemyObjGetCharaRot(obj, rot);
    EnemyClGetMove(obj, vec);
    sgVector3Add(pos, pos, vec);
    fh = EnemyObjFloatHeight(obj);
    h = EnemyObjCenterHeight(obj) * EnemyObjCharaScale(obj);
    EnemyQuatToVectorY(under, rot);
    sgVector3Scale(vec, under, h + fh + 4.0f);
    sgVector3Sub(line.start, pos, vec);
    sgVector3Scale(vec, under, (h + fh) * 2.0f + 4.0f);
    sgVector3Add(line.end, pos, vec);
    poly = sfMaphitHybTestLineFrontHit(&line);
    en_cl_work.lasthit_poly = poly;
    if (!poly || !EnemyMapPolygonIsExistence(poly)) return 1;
    sgPolygonGetPlane(poly, &plane);
    en_cl_work.lasthit_plane = plane;
    switch (EnemyClType(obj)) {
    case EN_CL_TYPE_NORMAL_W:
    case EN_CL_TYPE_THROUGH_CHARA_W:
        break;
    default:
        if (plane.abcd[1] > -COS45) return 1;
        break;
    }

    /* the turn */
    if (!check_fix_normal(obj, &plane)) sgVectorCopy(vec, plane.abcd);
    else sgVectorCopy(vec, (float *)en_vector_unit_y_minus);
    sgVu0QuatAdjustToNormal(trot, rot, vec);
    d = sgMathAbsF(sgQuatDot(rot, trot));
    if (d < 0.60876143f) return 1;          /* more than 105 degrees */
    if (!sgMathEqualF(d, 1.0f)) {
        switch (EnemyClType(obj)) {
        case EN_CL_TYPE_NORMAL_W:
        case EN_CL_TYPE_THROUGH_CHARA_W:
            break;
        default:
            /* Never true: such a plane has ended the function above. No floor but a slope: is there one straight below, or beside it? */
            if (plane.abcd[1] > -COS45) {
                sgVector3Scale(vec, sg_vector_unit_y, 4.0f);
                sgVector3Sub(line2.start, pos, vec);
                sgVector3Scale(vec, sg_vector_unit_y, (h + fh + 4.0f) * 2.0f);
                sgVector3Add(line2.end, pos, vec);
                f = 0;
                poly2 = sfMaphitHybTestLineFrontHit(&line2);
                if (poly2 && poly != poly2 && EnemyMapPolygonIsExistence(poly2)) {
                    en_cl_work.lasthit_poly = poly2;
                    sgPolygonGetPlane(poly2, &plane);
                    if (plane.abcd[1] < -COS45) {
                        en_cl_work.lasthit_plane = plane;
                        f = 1;
                    }
                }
                if (!f) {
                    d = sgSquareSum2(under[0], under[2]);
                    if (sgMathIsZeroF(d) || sgMathIsNearZeroF(h + fh)) return 1;
                    sgVector3Scale(vec, under, sgMathDivSqrtF(h + fh, d));
                    vec[1] = 0.0f;
                    sgVector3Sub(line2.start, line2.start, vec);
                    sgVector3Sub(line2.end, line2.end, vec);
                    poly2 = sfMaphitHybTestLineFrontHit(&line2);
                    if (poly2 && poly != poly2 && EnemyMapPolygonIsExistence(poly2)) {
                        en_cl_work.lasthit_poly = poly2;
                        sgPolygonGetPlane(poly2, &plane);
                        if (plane.abcd[1] < -COS45) {
                            en_cl_work.lasthit_plane = plane;
                            f = 1;
                        }
                    }
                    if (!f) return 1;
                }
            }
            break;
        }

        /* the turn has moved its middle: where is the floor from there? */
        EnemyObjSetCharaRot(obj, trot);
        EnemyClMovePartUpdateByCenter(obj);
        EnemyQuatToVectorY(under, trot);
        EnemyObjGetCharaCenterPos(obj, pos);
        if (EnemyObjFlagCheck(obj, ENEMY_FLAG_TARGET_IS_MOVEPART) && EnemyObjCollisionData(obj)) {
            EnemyClMovePartGetPos(obj, vec);
            pos[0] = vec[0];
            pos[2] = vec[2];
        }
        EnemyClGetMove(obj, vec);
        sgVector3Add(pos, pos, vec);
        sgVector3Scale(vec, under, 4.0f);
        sgVector3Sub(line2.start, pos, vec);
        sgVector3Scale(vec, under, (h + fh) * 2.0f + 4.0f);
        sgVector3Add(line2.end, pos, vec);
        if (sgLineIntersectPlane(&line2, &plane, cpos)) goto found;
    }
    if (!sgLineIntersectPlane(&line, &plane, cpos)) return 1;
found:
    /* the move */
    sgVector3Sub(vec, pos, cpos);
    d = h + fh - sgVector3Dot(vec, plane.abcd);
    sgVector3Scale(vec, plane.abcd, d);
    d = EnemySecondPerFrame() * METER(0.5f);        /* not all at once: at most 50 cm a second up and 1 m down, but 2 m if it is far off */
    if (vec[1] > 8.0f * d) vec[1] = 4.0f * d;
    else if (vec[1] < -8.0f * d) vec[1] = -4.0f * d;
    else vec[1] = sgMathClampF(vec[1], -d, 2.0f * d);
    EnemyClAddMoveDirect(obj, vec);
    return 0;
}

/* Adds one frame's fall: 9.8 m a second, always the same speed, or as far as the floor. Here a slope of up to 85 degrees is a floor. */
// XBOX 0x0005d860 PC 0x004588c0
void EnemyClFreeFall(sfObj *obj)
{
    EnemyClHitResult *tres;
    sgLine line;
    sgVec4 pos, vec;
    float h, hd;
    int r, npolys;

    EnemyObjGetCharaCenterPos(obj, pos);
    h = EnemyObjCenterHeight(obj) * EnemyObjCharaScale(obj);
    hd = 0.0f;
    if (EnemyObjFlagCheck(obj, ENEMY_FLAG_TARGET_IS_MOVEPART) && EnemyObjCollisionData(obj)) {
        EnemyClMovePartGetPos(obj, vec);
        pos[0] = vec[0];
        pos[2] = vec[2];
        if (vec[1] > pos[1]) hd = vec[1] - pos[1];
    }

    /* from its middle down to its feet (pos), and as far again as it may fall. hd: how much lower than its middle the move part is */
    EnemyClGetMove(obj, vec);
    sgVector3Add(pos, pos, vec);
    sgVector3Sub(line.start, pos, sg_vector_unit_y);
    sgVector3Scale(vec, sg_vector_unit_y, h + EnemyObjFloatHeight(obj));
    sgVector3Add(pos, pos, vec);
    sgVector3Scale(vec, sg_vector_unit_y, hd);
    sgVector3Add(line.end, pos, vec);
    sgVector3Scale(vec, sg_vector_unit_y, EnemySecondPerFrame() * 1960.0f);
    sgVector3Add(line.end, line.end, vec);
    npolys = sfMaphitTestLine(&line);
    tres = EnemyClHitResultTmpNew();
    tres->type = EN_CL_RESULT_NOTHING;
    en_cl_work.polygon_check_type = EN_CL_POLY_EXISTENCE;
    r = get_near_poly_data(tres, npolys, &line, sg_vector_unit_y, -1.0f, -0.08715574f);
    en_cl_work.polygon_check_type = EN_CL_POLY_ANY;
    if (r) sgVector3Sub(vec, tres->cp, pos);
    EnemyClHitResultTmpDelete(tres);

    EnemyClAddMoveDirect(obj, vec);
}

/* The end of a fall: adds the move that puts the enemy on a floor that is no deeper below its middle than `size` and one frame's fall together.
   Returns 0 if it has landed. */
// XBOX 0x0005dab0 PC 0x00458b90
int EnemyClLanding(sfObj *obj, float size)
{
    EnemyCollision *pec;
    EnemyClHitResult *tres;
    sgVec4 pos, vec, move;
    sgLine line;
    sgSphere sphere;
    float d, h, hd;
    int r, npolys;

    EnemyObjGetCharaCenterPos(obj, pos);
    hd = 0.0f;
    if (EnemyObjFlagCheck(obj, ENEMY_FLAG_TARGET_IS_MOVEPART) && EnemyObjCollisionData(obj)) {
        EnemyClMovePartGetPos(obj, vec);
        pos[0] = vec[0];
        pos[2] = vec[2];
        if (vec[1] < pos[1]) hd = pos[1] - vec[1];
    }

    /* its move would take it through a floor: from just above that */
    pec = EnemyObjCollisionData(obj);
    if (pec) {
        move[0] = pec->move[0];
        move[1] = pec->move[1];
        move[2] = pec->move[2];
        move[3] = 0.0f;
        sgVector3Add(vec, pos, move);
        en_cl_work.polygon_check_type = EN_CL_POLY_EXISTENCE | EN_CL_POLY_FLOOR;
        if (check_collide_line_with_type(vec, pos)) {
            sgVectorCopy(pos, vec);
            pos[1] -= 1.0f;
        }
    }

    /* first a ball around its middle, then a line down through it, from above */
    h = EnemyObjCenterHeight(obj) * EnemyObjCharaScale(obj) + EnemyObjFloatHeight(obj);
    d = size + EnemySecondPerFrame() * 1960.0f;
    sgVectorCopy(sphere.center, pos);
    sphere.radius = d;
    npolys = sfMaphitTestSphere(&sphere);
    tres = EnemyClHitResultTmpNew();
    tres->type = EN_CL_RESULT_NOTHING;
    en_cl_work.polygon_check_type = EN_CL_POLY_EXISTENCE;
    r = get_near_poly_data_s(tres, npolys, &sphere, sg_vector_unit_y, -1.0f, -COS45);
    if (!r) {
        sgVector3Scale(vec, sg_vector_unit_y, h + size + hd);
        sgVector3Sub(line.start, pos, vec);
        sgVector3Scale(vec, sg_vector_unit_y, d);
        sgVector3Add(line.end, pos, vec);
        npolys = sfMaphitTestLine(&line);
        r = get_near_poly_data(tres, npolys, &line, sg_vector_unit_y, -1.0f, -COS45);
    }
    en_cl_work.polygon_check_type = EN_CL_POLY_ANY;
    switch (r) {
    case NEAR_POLY_FACE:                    /* not EDGE, where the ball only touches the edge of a floor */
        sgVector3Sub(vec, pos, tres->cp);
        d = sgVector3Dot(vec, tres->normal);
        sgVector3Scale(vec, tres->normal, h - d);
        if (pec) vec[1] -= move[1];
        EnemyClAddMoveDirect(obj, vec);
        r = 0;
        break;
    default:
        r = 1;
        break;
    }
    EnemyClHitResultTmpDelete(tres);
    return r;
}

/* ---------------------------------------------------------------- whose collision object is it? */

/* of the enemies that move in this frame (between EnemyClExecMove and the beginning of the next frame); 0: none of them */
// XBOX 0x0005a260 PC 0x00454c50
sfObj *EnemyClGetObj(sfCldObject *cld)
{
    EnemyCollision *pec;

    pec = en_cl_work.colli_top;
    while (pec) {
        if (&pec->cld == cld) return pec->obj;
        pec = pec->next;
    }
    return 0;
}

/* of all enemies in the scene */
// XBOX 0x0005a290 PC 0x00454c80
sfObj *EnemyClGetControlObj(sfCldObject *cld)
{
    sfObj *obj;

    obj = EnemyControlSearchObj(0);
    while (obj) {
        if (EnemyClGetCldObj(obj) == cld) return obj;
        obj = EnemyControlSearchObj(obj);
    }
    return 0;
}

/* ---------------------------------------------------------------- choosing a way */

static __inline int float_sign(float f)
{
    if (sgMathAbsF(f) < EPSILON) return 0;
    if (f > 0.0f) return 1;
    return -1;
}

/* Meant to return 1 if there is more room on the right of somebody at pos who looks along rot, -1 if there is more on the left, 0 if there is no
   difference. dl is the right side, dr the left. BUG (original): the length taken is that of the whole way (vec), not of the way up to the wall
   (vec2). So the answer is 0 if there are walls on both sides or on none, however near they are; if there is one on one side only, rounding decides
   between 0, 1 and -1. The next function has the same mistake. EnemyClSetTargetEvadeWall, the only one who asks, takes 0 for the right: whoever has
   to avoid a wall mostly turns to the right, also where only the left is open. */
// XBOX 0x0005a2d0 PC 0x00454cc0
int EnemyClWhichRotRightOrLeft(float *pos, float *rot, float limit)
{
    EnemyClHitResult *cres;
    sgVec4 pos2, tpos, vec, vec2;
    float dl, dr;

    cres = EnemyClHitResultTmpNew();
    sgVector3Sub(pos2, pos, sg_vector_unit_y);
    sgQuatMulVector(vec, rot, sg_vector_unit_x);
    sgVector3Scale(vec, vec, limit);
    sgVector3Add(tpos, pos2, vec);
    if (EnemyClCheckHitOnlyWall(cres, pos2, tpos)) {
        sgVectorCopy(vec2, cres->cp);
        sgVector3Sub(vec2, vec2, pos2);
        dl = sgVector3Length(vec);
    } else {
        dl = limit;
    }
    sgVector3Sub(tpos, pos2, vec);
    if (EnemyClCheckHitOnlyWall(cres, pos2, tpos)) {
        sgVectorCopy(vec2, cres->cp);
        sgVector3Sub(vec2, vec2, pos2);
        dr = sgVector3Length(vec);
    } else {
        dr = limit;
    }
    EnemyClHitResultTmpDelete(cres);
    return float_sign(dl - dr);
}

/* The same for somebody at pos who looks at tpos and wants to go round it, with the same mistake. The Gumheads and the ordinary ghosts then choose a
   side by other rules if the answer is 0; for the Buzz it is the same as 1. */
// XBOX 0x0005a450 PC 0x00454e60
int EnemyClWhichRoundRightOrLeft(float *pos, float *tpos, float limit)
{
    EnemyClHitResult *cres;
    sgVec4 pos2, tpos2, tpos3, vec, vec2;
    float dl, dr;

    cres = EnemyClHitResultTmpNew();
    sgVector3Sub(pos2, pos, sg_vector_unit_y);
    sgVector3Sub(tpos2, pos, sg_vector_unit_y);
    sgVector3Sub(vec, tpos, pos2);
    sgVector3Normalize(vec, vec);
    sgQuatMulVector(vec, (float *)en_quat_rot_y_90, vec);
    sgVector3Scale(vec, vec, limit);
    sgVector3Add(tpos3, tpos2, vec);
    if (EnemyClCheckHitOnlyWall(cres, pos2, tpos3)) {
        sgVectorCopy(vec2, cres->cp);
        sgVector3Sub(vec2, vec2, tpos2);
        dl = sgVector3Length(vec);
    } else {
        dl = limit;
    }
    sgVector3Sub(tpos3, tpos2, vec);
    if (EnemyClCheckHitOnlyWall(cres, pos2, tpos3)) {
        sgVectorCopy(vec2, cres->cp);
        sgVector3Sub(vec2, vec2, tpos2);
        dr = sgVector3Length(vec);
    } else {
        dr = limit;
    }
    EnemyClHitResultTmpDelete(cres);
    return float_sign(dl - dr);
}

/* target: a point `range` ahead, or if there is a wall, to the side: turns by 30 degrees until the way is free, and once more. If it is not free
   after five turns, the sixth gives the way straight back, whatever is there. */
// XBOX 0x0005a610 PC 0x00455050
void EnemyClSetTargetEvadeWall(float *target, float *pos, float *rot, float range)
{
    EnemyClHitResult *cres;
    float *qp;
    sgVec4 trot, pos2, tpos, vec, vec2;
    int rf, c;

    cres = EnemyClHitResultTmpNew();
    sgVector3Sub(pos2, pos, sg_vector_unit_y);
    EnemyQuatToVectorZ(vec, rot);
    sgVector3Scale(vec, vec, range);
    sgVector3Add(tpos, pos2, vec);
    if (EnemyClCheckHitOnlyWall(cres, pos2, tpos)) {
        sgVector3Scale(vec2, sg_vector_unit_z, range);
        rf = EnemyClWhichRotRightOrLeft(pos2, rot, range);
        if (rf < 0) qp = (float *)en_quat_rot_y_330;
        else qp = (float *)en_quat_rot_y_30;
        sgQuatCopy(trot, rot);
        for (c = 0; c < 5; c++) {
            sgQuatMul(trot, trot, qp);
            sgQuatMulVector(vec, trot, vec2);
            sgVector3Add(tpos, pos2, vec);
            if (!EnemyClCheckHitOnlyWall(cres, pos2, tpos)) break;
        }
        sgQuatMul(trot, trot, qp);
        sgQuatMulVector(vec, trot, vec2);
        sgVector3Add(target, pos2, vec);
    } else {
        sgVectorCopy(target, tpos);
    }
    EnemyClHitResultTmpDelete(cres);
}

/* How much room there is around a point of a wall: looks in 8 directions, `range` in front of it, for walls nearer than width.
   BUG (original): they are the z axis turned around normal, so on a wall that faces along z all 8 are the same line, out of the wall or into it. */
// XBOX 0x0005a7a0 PC 0x00455280
float EnemyClGetTargetSpace(float *pos, float *normal, float width, float range)
{
    EnemyClHitResult *cres;
    sgVec4 pos2, tpos, vec, rot;
    float dist;
    int i;

    dist = width;
    cres = EnemyClHitResultTmpNew();
    sgVector3Scale(vec, normal, range);
    sgVector3Add(pos2, pos, vec);
    for (i = 0; i < 8; i++) {
        sgQuatFromAxisAngle(rot, normal, itof(i) * (PI / 4));
        sgQuatMulVector(vec, rot, sg_vector_unit_z);
        sgVector3Scale(vec, vec, dist);
        sgVector3Add(tpos, pos2, vec);
        if (EnemyClCheckHitOnlyWall(cres, pos2, tpos)) dist = EnemyClHitResultGetDistance(cres);
    }
    EnemyClHitResultTmpDelete(cres);
    return dist;
}

/* Is the wall (or the floor) flat around that point, `width` in four directions? Returns an EN_CL_SPACE_... */
// XBOX 0x0005ddd0 PC 0x00458f00
int EnemyClCheckTargetSpace(float *pos, float *normal, float width, float range)
{
    EnemyClHitResult *cres;
    sgVec4 pos2, tpos, cpos, cvec, vec, vv;
    sgPolygon *poly;
    sgVec4 rot;
    int c, r;

    r = EN_CL_SPACE_NOT_FLAT;
    cres = EnemyClHitResultTmpNew();
    sgVector3Scale(vec, normal, range);
    sgVector3Add(pos2, pos, vec);
    sgVector3Scale(cvec, normal, -(width + range));
    sgVectorCopy(tpos, pos2);
    EnemyCalcVerticalVector(vv, normal);
    sgVector3Scale(vv, vv, width);
    sgQuatFromAxisAngle(rot, normal, PI / 2);
    for (c = 0; c < 5; c++) {
        sgVector3Add(cpos, tpos, cvec);     /* first at the point itself, then around it */
        if (!EnemyClCheckHitOnlyWall(cres, tpos, cpos)) {
            if (!c) r = EN_CL_SPACE_NO_WALL;
            goto end;
        }
        if (!c) {
            poly = EnemyClHitResultPolygon(cres);
            EnemyClHitResultGetNormal(cres, vec);
            if (sgVector3Dot(vec, normal) < 0.99f) goto end;
        } else {
            if (!check_polygon_on_same_plane(poly, cres->u.poly)) goto end;     /* MATCH: the field; with EnemyClHitResultPolygon 314 bytes differ */
        }
        sgVector3Add(tpos, pos2, vv);
        sgQuatMulVector(vv, rot, vv);
    }
    if (EnemyMapPolygonCanCatch(poly)) r = EN_CL_SPACE_CAN_CATCH;
    else r = EN_CL_SPACE_FLAT;
end:
    EnemyClHitResultTmpDelete(cres);
    return r;
}

/* the way of a ball that the caller gives, not of the move part: pos goes by move, along walls (as collide_one_main). mode: EN_CL_POLY_...
   Returns an EN_CL_REPEL_..., the highest number if it met more than one thing. */
// XBOX 0x0005e020 PC 0x00459130
int EnemyClCheckRepelWall(float *pos, float radius, float *move, int mode)
{
    int retv, retvr, count, mcount;
    sgPolygon **ppoly;
    float *tpos, *tmove;

    tpos = EnemyScratchAllocate(3);
    tmove = tpos + 4;
    ppoly = (sgPolygon **)(tpos + 8);
    en_cl_work.tmp_ecc = sgMalloc(0, sizeof(EnClColis));
    en_cl_work.tmp_ecc2 = sgMalloc(0, sizeof(EnClColis));
    sgVectorCopy(tmove, move);
    sgVector3Add(tpos, pos, tmove);
    en_cl_work.polygon_check_type = mode;
    check_collide_line_with_type(tpos, pos);
    retv = EN_CL_REPEL_NOTHING;
    mcount = 0;
    do {
        count = 0;
        while ((retvr = hit_test_map(tpos, radius, tmove, ppoly, count)) != EN_CL_REPEL_NOTHING) {
            count++;
            if (count > 4) {
                retv = EN_CL_REPEL_STUCK;
                goto end;
            }
            if (retvr > retv) retv = retvr;
            sgVector3Sub(tmove, tpos, pos);
        }
        if (!count) break;
        mcount++;
    } while (mcount < 2);
    sgVectorCopy(pos, tpos);
end:
    en_cl_work.polygon_check_type = EN_CL_POLY_ANY;
    sgFree(0, en_cl_work.tmp_ecc2);
    sgFree(0, en_cl_work.tmp_ecc);
    EnemyScratchFree(3);
    return retv;
}

/* the same for a point. 1: there was a wall, and pos is there now */
// XBOX 0x0005e150 PC 0x004592a0
int EnemyClCheckRepelWallLine(float *pos, float *old_pos, int mode)
{
    int retv;

    en_cl_work.polygon_check_type = mode;
    retv = check_collide_line_with_type(pos, old_pos);
    en_cl_work.polygon_check_type = EN_CL_POLY_ANY;
    return retv;
}

/* A place anywhere on the map where something of this size has room, with a floor under it. If a thousand tries find none it is the last one
   tried. */
// XBOX 0x0005e180 PC 0x004592d0
void EnemyGetRandomPointInPassage(float *pos, float range)
{
    sgAABB aabb;
    sgVec4 base, offset, vec, tpos;
    EnemyClHitResult *cres;
    int n;

    cres = EnemyClHitResultTmpNew();
    sfMaphitGetTargetAABB(&aabb);
    sgVector3Sub(offset, aabb.bmax, aabb.bmin);
    base[0] = aabb.bmin[0] + range;
    base[1] = aabb.bmin[1] + range;
    base[2] = aabb.bmin[2] + range;
    base[3] = 0.0f;
    offset[0] -= 2.0f * range;
    offset[1] -= 2.0f * range;
    offset[2] -= 2.0f * range;
    pos[3] = 0.0f;
    for (n = 0; n < 1000; n++) {
        pos[0] = base[0] + offset[0] * sgMathRandF();
        pos[1] = base[1] + offset[1] * sgMathRandF();
        pos[2] = base[2] + offset[2] * sgMathRandF();
        if (EnemyClCheckInWall(pos)) continue;
        sgVectorCopy(tpos, pos);
        tpos[1] += offset[1] + range * 3.0f;
        if (EnemyClCheckHitOnlyFloor(cres, pos, tpos) && EnemyMapPolygonIsExistence(cres->u.poly)) {
            if (!EnemyClCheckHitSphereOnlyWall(cres, pos, range)) break;
            sgVector3Scale(vec, cres->normal, cres->dist + 1.0f);
            sgVector3Add(pos, pos, vec);
            if (!EnemyClCheckHitSphereOnlyWall(cres, pos, range)) break;
        }
    }
    EnemyClHitResultTmpDelete(cres);
}

/* ---------------------------------------------------------------- the floor under a place, light and shadow */

/* The first floor under pos: looks 1 m deep, then 10 m deeper, then 20 m deeper. Returns 1 if there is one; mres may be 0. BUG (original): mres->dist
   is measured from where the last of these looks began: from 2 cm above pos, from 1 m below it, or from 11 m below it. So a floor 2.5 m deep has a
   dist of 1.5 m. Three ask for it: FAT_FLOOR_IS_NEAR in en_fat.c, en_multi.c and en_hil.c. */
// XBOX 0x0005e350 PC 0x00459490
int EnemyMeasureFloor(EnemyMeasureResult *mres, float *pos)
{
    EnemyClHitResult *cres;
    sgVec4 vec, spos, epos;
    int r;

    r = 0;
    cres = EnemyClHitResultTmpNew();
    sgVector3Scale(vec, sg_vector_unit_y, -4.0f);
    sgVector3Add(spos, pos, vec);
    sgVector3Scale(vec, sg_vector_unit_y, METER(1.0f));
    sgVector3Add(epos, pos, vec);
    if (!EnemyClCheckHitOnlyFloor(cres, spos, epos)) {
        sgVectorCopy(spos, epos);
        sgVector3Scale(vec, sg_vector_unit_y, METER(10.0f));
        sgVector3Add(epos, spos, vec);
        if (!EnemyClCheckHitOnlyFloor(cres, spos, epos)) {
            sgVectorCopy(spos, epos);
            sgVector3Scale(vec, sg_vector_unit_y, METER(20.0f));
            sgVector3Add(epos, spos, vec);
            if (!EnemyClCheckHitOnlyFloor(cres, spos, epos)) goto end;
        }
    }
    if (mres) {
        EnemyClHitResultGetPos(cres, mres->pos);
        EnemyClHitResultGetNormal(cres, mres->normal);
        mres->dist = EnemyClHitResultGetDistance(cres);
        mres->poly = EnemyClHitResultPolygon(cres);
    }
    r = 1;
end:
    EnemyClHitResultTmpDelete(cres);
    if (mres) mres->exist = r;
    return r;
}

/* the floor under an enemy; the last answer is kept until another enemy asks or the next frame begins */
// XBOX 0x0005e4d0 PC 0x004596e0
int EnemyMeasureMyFloor(EnemyMeasureResult *mres, sfObj *obj)
{
    if (obj != en_cl_work.my_floor_obj) {
        en_cl_work.my_floor_obj = obj;
        EnemyMeasureFloor(&en_cl_work.my_floor, EnemyObjCharaCenterPos(obj));
    }
    if (mres) *mres = en_cl_work.my_floor;
    return en_cl_work.my_floor.exist;
}

/* the light that falls on something at pos, without the stun gun's flash */
// XBOX 0x0005a8c0 PC 0x004553d0
void EnemyCalcLightColor(float *color, float *pos, float *normal)
{
    int i, n;
    float d, d2;
    sgLight *light;
    sgVec4 vec;

    n = sfLightGetLightNum();
    sgVectorClear(color);
    for (i = 0; i < n; i++) {
        light = sfLightGetNthLight(i);
        sgVector3Sub(vec, sgLightColor(light), (float *)stungun_light_color);
        if (sgVector3DotZYX(vec, vec) < EPSILON) continue;
        sgVector3Sub(vec, sgLightPosition(light), pos);
        sgVectorNormalize(vec, vec);
        d = sgVector3Dot(vec, normal);
        if (d > 0.0f) {
            d2 = sgLightIntensityFromPosition(light, pos);
            sgVector3Scale(vec, sgLightColor(light), d * d2);
            sgVector3Add(color, color, vec);
        }
    }
}

/* Some places of the map are marked "no light". These functions look whether the enemy stands in one. 1: could not be found out */
// XBOX 0x0005e520 PC 0x00459730
int EnemySetLightingOffByFloor(sfObj *obj)
{
    EnemyMeasureResult mres;
    int f;

    if (EnemyMeasureMyFloor(&mres, obj)) {
        f = sfMaphitPolygonIsNoLight(mres.poly);
        sfCharacterSetLightingOff(EnemyObjChara(obj), f);
        if (EnemyObjIsCommonWorkExistence(obj)) {
            if (f) EnemyObjFlagSet(obj, ENEMY_FLAG_LIGHT_OFF);
            else EnemyObjFlagReset(obj, ENEMY_FLAG_LIGHT_OFF);
        }
        return 0;
    }
    return 1;
}

// XBOX 0x0005a9f0 PC 0x00455540
int EnemySetLightingOffByLasthitPolygon(sfObj *obj)
{
    int f;

    if (!en_cl_work.lasthit_poly) return 1;
    f = sfMaphitPolygonIsNoLight(en_cl_work.lasthit_poly);
    sfCharacterSetLightingOff(EnemyObjChara(obj), f);
    if (EnemyObjIsCommonWorkExistence(obj)) {
        if (f) EnemyObjFlagSet(obj, ENEMY_FLAG_LIGHT_OFF);
        else EnemyObjFlagReset(obj, ENEMY_FLAG_LIGHT_OFF);
    }
    return 0;
}

// XBOX 0x0005aa50 PC 0x004555b0
int EnemySetLightingOffBySphereHit(sfObj *obj, float radius)
{
    sgSphere sphere;
    int f;

    EnemyObjGetCharaCenterPos(obj, sphere.center);
    sphere.radius = radius * EnemyObjCharaScale(obj);
    if (sfMaphitTestSphere(&sphere)) {
        f = sfMaphitPolygonIsNoLight(sfMaphitTestResultPolygon(0));
        sfCharacterSetLightingOff(EnemyObjChara(obj), f);
        if (EnemyObjIsCommonWorkExistence(obj)) {
            if (f) EnemyObjFlagSet(obj, ENEMY_FLAG_LIGHT_OFF);
            else EnemyObjFlagReset(obj, ENEMY_FLAG_LIGHT_OFF);
        }
        return 0;
    }
    return 1;
}

/* These two take the shadow from the one they are given, if it touches the ball around a light that throws shadows (sfLightWork.cld). 1: it does.
   Only the ghosts ask (en_ghost_common.c, en_wall_ghost.c). */
// XBOX 0x0005aaf0 PC 0x00455650
int EnemySetShadowOffBySphereHit(sfObj *obj, float radius)
{
    sfCldObject *pc;
    sfCldPart *pp;
    sfCldBody *pcb;
    int r;

    r = 0;
    pc = sgMalloc(0, sizeof(sfCldObject));
    if (!pc) return 0;
    sfCldObjectConstruct(pc);
    sfCldObjectSetNParts(pc, 1);
    pp = sfCldObjectPart(pc, 0);
    if (pp) {
        sfCldPartSetType(pp, SF_CLD_TYPE_SPHERE);
        pcb = sfCldPartWorldBody(pp);
        EnemyObjGetTargetPos(obj, pcb->sphere.center);
        pcb->sphere.radius = radius * EnemyObjCharaScale(obj);
        sfCldPartUpdate(pp);
        r = sfCldTestObjectByKindAND(pc, CLD_KIND_SHADOW_LIGHT) > 0;
    }
    sfCharacterSetShadowOff(EnemyObjChara(obj), r);
    if (EnemyObjIsCommonWorkExistence(obj)) {
        if (r) EnemyObjFlagSet(obj, ENEMY_FLAG_SHADOW_OFF);
        else EnemyObjFlagReset(obj, ENEMY_FLAG_SHADOW_OFF);
    }
    sfCldObjectDestruct(pc);
    sgFree(0, pc);
    return r;
}

// XBOX 0x0005abb0 PC 0x00455710
int EnemySetShadowOffBySphereHitDirect(void *chara, float *pos, float radius)
{
    sfCldObject *pc;
    sfCldPart *pp;
    sfCldBody *pcb;
    int r;

    r = 0;
    pc = sgMalloc(0, sizeof(sfCldObject));
    if (!pc) return 0;
    sfCldObjectConstruct(pc);
    sfCldObjectSetNParts(pc, 1);
    pp = sfCldObjectPart(pc, 0);
    if (pp) {
        sfCldPartSetType(pp, SF_CLD_TYPE_SPHERE);
        pcb = sfCldPartWorldBody(pp);
        sgVectorCopy(pcb->sphere.center, pos);
        pcb->sphere.radius = radius;
        sfCldPartUpdate(pp);
        r = sfCldTestObjectByKindAND(pc, CLD_KIND_SHADOW_LIGHT) > 0;
    }
    sfCharacterSetShadowOff(chara, r);
    sfCldObjectDestruct(pc);
    sgFree(0, pc);
    return r;
}

/* the weapon in an enemy's hand is lit like the enemy: base's answers of the functions above for obj */
// XBOX 0x0005ac40 PC 0x004557b0
void EnemySetLightingAndShadowByObj(sfObj *obj, sfObj *base)
{
    sfCharacter *chara;

    if (!obj || !base || !EnemyObjIsCommonWorkExistence(base)) return;
    chara = EnemyObjChara(obj);
    if (!chara) return;
    sfCharacterSetLightingOff(chara, EnemyObjFlagCheck(base, ENEMY_FLAG_LIGHT_OFF));
    sfCharacterSetShadowOff(chara, EnemyObjFlagCheck(base, ENEMY_FLAG_SHADOW_OFF));
}

/* target: `height` over the floor at pos */
// XBOX 0x0005e5d0 PC 0x004597d0
void EnemyClSetTargetHeight(float *target, float *pos, float height)
{
    EnemyMeasureResult mres;

    sgVectorCopy(target, pos);
    if (EnemyMeasureFloor(&mres, pos)) target[1] = mres.pos[1] - height;
}

/* the same, but never lower than pos. 1: it had to be raised */
// XBOX 0x0005e610 PC 0x00459820
int EnemyClRaiseTargetHeight(float *target, float *pos, float height)
{
    EnemyMeasureResult mres;

    sgVectorCopy(target, pos);
    if (EnemyMeasureFloor(&mres, target) && target[1] > mres.pos[1] - height) {
        target[1] = mres.pos[1] - height;
        return 1;
    }
    return 0;
}

/* ---------------------------------------------------------------- what a polygon is */

/* One cannot see through it, and Walter's shots stop at it (EnemyBattleAttackSetLine). Nets, iron and MUON (see EnemyMapPolygonIsExistence) let both
   through. */
// XBOX 0x0005aca0 PC 0x00455810
int EnemyMapPolygonIsNoThrough(sgPolygon *poly)
{
    int r;

    r = 1;
    switch (sfMaphitPolygonMaterial(poly)) {
    case MH_MATERIAL_MUON:
    case MH_MATERIAL_TETU:
    case MH_MATERIAL_AMI:
        r = 0;
        break;
    }
    return r;
}

/* something can hold on to it */
// XBOX 0x0005acd0 PC 0x00455840
int EnemyMapPolygonCanCatch(sgPolygon *poly)
{
    int r;
    sgPlane plane;

    r = 1;
    switch (sfMaphitPolygonMaterial(poly)) {
    case MH_MATERIAL_TREE:                  /* these two only if it is a floor */
    case MH_MATERIAL_GAREKI:
        sgPolygonGetPlane(poly, &plane);
        if (plane.abcd[1] < -COS45) break;
    /* fall through */
    case MH_MATERIAL_MUON:
    case MH_MATERIAL_KAATEN:
        r = 0;
        break;
    }
    return r;
}

/* Returns 0 for the material MUON. These are, it seems, invisible walls: people and enemies are stopped by them, but one can see through, and no
   enemy stands on them. */
// XBOX 0x0005ad40 PC 0x004558c0
int EnemyMapPolygonIsExistence(sgPolygon *poly)
{
    int r;

    r = 1;
    if (sfMaphitPolygonMaterial(poly) == MH_MATERIAL_MUON) r = 0;
    return r;
}

/* 1: the camera is in this part; below 0: the move part */
// XBOX 0x0005ad60 PC 0x004558e0
int EnemyClCheckHitCamera(sfObj *obj, int part)
{
    EnemyCollision *pec;

    pec = EnemyObjCollisionData(obj);
    if (!pec) return 0;
    if (part < 0) part = pec->move_part_n;
    return sfCldTestObjectPartByKindAND(&pec->cld, part, CLD_KIND_CAMERA) != 0;
}

/* The program's one copy of this inline function of sg_math.h is the one made for this file; this line lets match.py prove it. (On the PC
   sgVector3Abs has its copy here too, PC 0x451090; on the Xbox that is a function of sg_vector.c at 0x28520 and has its line there.) */
// XBOX 0x00056df0 PC 0x004510e0
int sgMathIsNearZeroF(float f);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
