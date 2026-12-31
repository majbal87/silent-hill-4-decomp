/* sh4/sys/geometry/collision: what the game asks about hits: the map's walls and floors (sfMaphit...), and the shapes of characters, weapons and things
   that hit each other (sfCld...). It stands on sg_intersect.h (shapes, polygons, trees). Who asks about shapes: en_collision.c and en_battle.c for
   enemies, player_weapon.c and player_battle_hit.c for Henry, eil_battle.c for Eileen. battle_hit.c hangs the damage of an attack on its shape. */
#ifndef SF_COLLISION_H
#define SF_COLLISION_H
#include "sg_intersect.h"
#include "sg_bone.h"

/* ---------------------------------------------------------------- sf_maphit.c: the map's collision data
   A map brings a tree of boxes with polygons (ABT) and nearly always a tree of planes (BSP). Polygons that move, doors for example, are kept
   apart in sf_maphit_moves.c. "Hyb" functions ask the plane tree (the boxes, if there is none) and the moving polygons. The two that
   give a plane give the nearer one. sfMaphitHybTestLineFrontHit forgets a moving polygon if the line also meets a wall of the map: BUG (original), see there. */
typedef struct {                                             /* the head of the data */
    u16 id;                                                  /* 0  SF_MAPHIT_ID */
    u16 flag;                                                /* 2  2: there is a BSP tree */
    int abt_offset;                                          /* 4  from here */
    int bsp_offset;                                          /* 8 */
} sfMaphitData;
#define SF_MAPHIT_ID 0xff11
#define SF_MAPHIT_HAVE_BSP 2

/* what a polygon is made of: the lowest 4 bits of the id in its last corner (SG_POLYGON_LAST_TAG). The Japanese names: silent, concrete, earth, grass,
   iron, water, tree, carpet, net, glass, curtain, flesh, rubble */
typedef enum {
    MH_MATERIAL_MUON, MH_MATERIAL_CON, MH_MATERIAL_TUCHI, MH_MATERIAL_KUSA, MH_MATERIAL_TETU, MH_MATERIAL_MIZU, MH_MATERIAL_TREE,
    MH_MATERIAL_JUUTAN, MH_MATERIAL_AMI, MH_MATERIAL_GARAS, MH_MATERIAL_KAATEN, MH_MATERIAL_NIKU, MH_MATERIAL_GAREKI
} sfMaphitMaterialType;
/* the next 4 bits. PERMEATE: a shot can go through, see sfMaphitCutLineWithSpec */
typedef enum { MH_SPEC_NORMAL, MH_SPEC_PERMEATE } sfMaphitSpecType;
#define SF_MAPHIT_NO_LIGHT 0x100                             /* the bit after them, for sfMaphitPolygonIsNoLight */

void sfMaphitInit(void);
void sfMaphitSetTarget(void *data_addr);                     /* 0: no map */
void sfMaphitGetTargetAABB(sgAABB *aabb);
void sfMaphitTestResultClear(void);
int sfMaphitTestResultNPolygons(void);
sgPolygon *sfMaphitTestResultPolygon(int idx);
sfMaphitMaterialType sfMaphitPolygonMaterial(sgPolygon *poly);
void sfMaphitPolygonSetMaterial(sgPolygon *poly, sfMaphitMaterialType mat_type);
int sfMaphitPolygonIsNoLight(sgPolygon *poly);
sfMaphitSpecType sfMaphitPolygonSpec(sgPolygon *poly);
/* the number of polygons hit; read them with sfMaphitTestResultPolygon */
int sfMaphitTestSphere(sgSphere *ball);
int sfMaphitTestLine(sgLine *line);
int sfMaphitTestLineFirstFrontHit(sgLine *line);
int sfMaphitTestLineFirstBackHit(sgLine *line);
int sfMaphitHaveBSPTree(void);
int sfMaphitBSPTestPoint(float *point);                      /* 1: inside something solid; 0 also if the map has no plane tree */
/* the first wall that the line meets from its front, or from its back; 0: none */
int sfMaphitHybTestLineFrontHitPlane(sgLine *line, sgPlane *plane);
sgPolygon *sfMaphitHybTestLineFrontHit(sgLine *line);
int sfMaphitHybTestLineBackHitPlane(sgLine *line, sgPlane *plane);

/* ---------------------------------------------------------------- sf_maphit_moves.c: polygons that move
   The four tests are called by those above, and the one for a ball also by player_maphit.c. */

void sfMaphitMovesInit(void);
int sfMaphitMovesEntry(sgPolygon *polygons, int n_polygons);   /* returns an id, or -1 when 8 are in use; the polygons stay the caller's */
void sfMaphitMovesRemove(int id);
void sfMaphitMovesRemoveAll(void);
void sfMaphitMovesTestSphere(sgSphere *ball);
void sfMaphitMovesTestLine(sgLine *line);
void sfMaphitMovesTestFirstFrontHit(sgLine *line);
void sfMaphitMovesTestFirstBackHit(sgLine *line);
/* writes a round wall of `vertex` flat faces, and a second one, 5 wider, that faces the other way: 2 * vertex polygons of 4 corners.
   pos is the middle of one end, h how far down the other end is (below 0: up), rot its turn about the y axis. 0: vertex was 0 */
int sfMaphitMovesCreateCylinder(sgPolygon *pol, float *pos, float r, float h, float rot, int vertex, sfMaphitMaterialType material_type);

/* ---------------------------------------------------------------- sf_maphit_sp.c: keeps balls out of walls
   Each of these moves ball->center; those that return a polygon return one that was in the way, or 0. */

void sfMaphitSphereSlipOff(sgSphere *ball);                  /* only the developers' test enemy calls it (en_sample.c) */
void sfMaphitSphereSlipOff2(sgSphere *ball);                 /* for Eileen */
sgPolygon *sfMaphitSphereSlipOff3(sgSphere *ball);
/* last: where the ball was before. The first of the two is only called by the test enemy */
sgPolygon *sfMaphitSphereStopFromLastPosition(sgSphere *ball, float *last);
sgPolygon *sfMaphitSphereSlipOffFromLastPosition(sgSphere *ball, float *last);
/* the line up to the first wall. Of polygons that may be shot through (MH_SPEC_PERMEATE), cut_rate is the chance that they stop it; 1: always */
sgPolygon *sfMaphitCutLineWithSpec(sgLine *result, sgLine *line, float cut_rate);

/* ---------------------------------------------------------------- sf_cld.c, sf_cldpart.c, sf_cldbuffer.c: things that hit each other ("cld": collide)
   A thing (sfCldObject) has up to 6 parts, each a shape that hangs on a bone. The things stand in a quadtree by their bounding ball; a test
   looks for things near one, then compares part with part. */
typedef enum { SF_CLD_TYPE_NONE, SF_CLD_TYPE_LINE, SF_CLD_TYPE_SPHERE, SF_CLD_TYPE_AABB, SF_CLD_TYPE_OFFSET_AABB, SF_CLD_TYPE_OBB } sfCldType;

/* a box that moves with its bone but does not turn: aabb is around offset */
typedef struct sfOffsetAABB { sgAABB aabb; float offset[4]; } sfOffsetAABB;
typedef union sfCldBody {
    sgOBB obb;
    sgAABB aabb;
    sfOffsetAABB offset_aabb;
    sgLine line;
    sgSphere sphere;
} sfCldBody;                                                 /* 0x50 bytes */

/* sfCldPart.hit_kind: what a shape is, one bit each */
#define CLD_KIND_PLAYER_BODY    0x01
#define CLD_KIND_PLAYER_WEAPON  0x02
#define CLD_KIND_ENEMY_BODY     0x04            /* others bump into it */
#define CLD_KIND_ENEMY_TARGET   0x08            /* can be hurt */
#define CLD_KIND_ENEMY_ATTACK   0x10
#define CLD_KIND_EILEEN_WEAPON  0x20
#define CLD_KIND_SHADOW_LIGHT   0x40            /* the ball around a light that throws shadows (sfLightWork.cld) */
#define CLD_KIND_CAMERA         0x80

typedef struct __declspec(align(16)) sfCldPart {
    sfCldBody world_hit;                                     /* 00  where the shape is now; an offset_aabb has become a plain aabb here */
    sfCldBody local_hit;                                     /* 50  relative to the bone */
    u8 hit_type;                                             /* a0  SF_CLD_TYPE_... */
    u8 pad[3];
    int hit_kind;                                            /* a4  CLD_KIND_...; tests choose by them (the lower 16 bits only) */
    sgBone *parent;                                          /* a8  0: world_hit is not updated */
    void *data;                                              /* ac  not used */
    void *parent_cld;                                        /* b0  the sfCldObject it belongs to */
} sfCldPart;                                                 /* 0xc0 bytes */

#define SF_CLD_PART_MAX 6
typedef struct __declspec(align(16)) sfCldObject {
    sgQTObject tree_object;                                  /* 00  with the bounding ball */
    sgQTNode *stay_node;                                     /* 1c  where it is in the tree; 0: not entered */
    sfCldPart *parts[SF_CLD_PART_MAX];                       /* 20 */
    u8 n_parts;                                              /* 38 */
    u8 pad[3];
    void *data;                                              /* 3c  for the user: an enemy's sfObj, or the BattleHit of a weapon or an attack; else 0 */
} sfCldObject;                                               /* 0x40 bytes; the PC has a gap of 4 bytes at 1c and so 0x50 */

/* MATCH: the form with the early return: with `part ? x : 0` 27 functions differ (tried with the Xbox's compiler) */
/* XBOX: sfCldObjectPart, sfCldPartKind, sfCldPartType, sfCldPartSetType and sfCldPartSetParent are `__inline` without `static` here: the Xbox
   program has one real copy of each (0x2bc30, 0x2bbe0, 0x2bbc0, 0x2bba0, 0x2bc00). The files of sys/geometry/collision, built without
   optimisation, call them, and so do a few optimised functions, EnemyBattleAttackStart among them: the compiler makes those calls only when
   the functions are not static, and everywhere else still puts them into the caller. A sixth of the kind, for the number of parts
   (0x2bc20, name ours), is only declared here: sf_cld.c calls it eight times where the PC version reads the field.
   sg_svrender_vd_vu1.c says where the copies stand. */
u32 sfCldObjectNParts(sfCldObject *cld_object);
__inline sfCldPart *sfCldObjectPart(sfCldObject *cld_object, u32 idx) { if (idx >= cld_object->n_parts) return 0; return cld_object->parts[idx]; }
__inline short sfCldPartKind(sfCldPart *part) { if (!part) return 0; return part->hit_kind; }
__inline int sfCldPartType(sfCldPart *part) { if (!part) return SF_CLD_TYPE_NONE; return part->hit_type; }
static __inline sgBone *sfCldPartParent(sfCldPart *part) { if (!part) return 0; return part->parent; }
__inline void sfCldPartSetType(sfCldPart *part, int type) { if (part) part->hit_type = type; }
static __inline void sfCldPartSetKind(sfCldPart *part, int kind) { if (part) part->hit_kind = kind; }
__inline void sfCldPartSetParent(sfCldPart *part, sgBone *parent) { if (part) part->parent = parent; }

/* its shape: from the bone it hangs on ("local"), and where it is now ("world") */
static __inline sfCldBody *sfCldPartLocalBody(sfCldPart *part) { if (!part) return 0; return &part->local_hit; }
static __inline sfCldBody *sfCldPartWorldBody(sfCldPart *part) { if (!part) return 0; return &part->world_hit; }
static __inline sgOBB *sfCldPartLocalOBB(sfCldPart *part) { if (!part) return 0; return &part->local_hit.obb; }
static __inline sgLine *sfCldPartLocalLine(sfCldPart *part) { if (!part) return 0; return &part->local_hit.line; }
static __inline sgSphere *sfCldPartSphere(sfCldPart *part) { if (!part) return 0; return &part->world_hit.sphere; }
static __inline sgLine *sfCldPartLine(sfCldPart *part) { if (!part) return 0; return &part->world_hit.line; }
static __inline sgOBB *sfCldPartOBB(sfCldPart *part) { if (!part) return 0; return &part->world_hit.obb; }

/* ---------------------------------------------------------------- the functions of sf_cld.c
   A thing: sfCldObjectConstruct, sfCldObjectSetNParts, then the parts' type, kind, parent and local shape, then sfCldEntryObject, if
   others are to find it; in each frame sfCldObjectUpdate; at the end sfCldObjectDestruct. The tests work for a thing that is not entered, too. */

void sfCldObjectConstruct(sfCldObject *cld_object);
void sfCldObjectDestruct(sfCldObject *cld_object);           /* takes it out of the tree and gives its parts back */
void sfCldObjectSetNParts(sfCldObject *cld_object, int n_parts);     /* gets or gives back parts; fewer than asked for if none are left */
sfCldObject *sfCldObjectFromPart(sfCldPart *cld_part);
void sfCldObjectUpdate(sfCldObject *cld_object);             /* moves the parts to where their bones are now, and the object in the tree */
void sfCldObjectUpdateBoundingVolume(sfCldObject *cld_object);
void sfCldInit(void);
void sfCldQuit(void);
void sfCldBuild(float *bmin, float *bmax, u32 depth);        /* a new tree for a place of this size */
void sfCldDestroy(void);
void sfCldEntryObject(sfCldObject *cld_object);
void sfCldRemoveObject(sfCldObject *cld_object);

/* the number of things hit; read them with sfCldTestResult... "KindAND": only parts whose hit_kind has one of these bits */
int sfCldTestObject(sfCldObject *cld_test_object);
int sfCldTestObjectByKindAND(sfCldObject *cld_test_object, u32 kind);
int sfCldTestObjectPartByKindAND(sfCldObject *cld_test_object, int part_idx, u32 kind);      /* only this one part of the tester */
int sfCldTestResultNObjects(void);
sfCldObject *sfCldTestResultObject(int idx);
int sfCldTestResultNParts(void);
sfCldPart *sfCldTestResultPart(int idx);

/* ---------------------------------------------------------------- sf_cldpart.c: one part */

void sfCldPartConstruct(sfCldPart *cld_part);
void sfCldPartUpdateByMatrix(sfCldPart *cld_part, float lwm[4][4]);  /* lwm: local to world */
void sfCldPartUpdate(sfCldPart *cld_part);
void sfCldPartGetCenter(sfCldPart *cld_part, float *v);
void sfCldPartMakeSphere(sfCldPart *cld_part, sgSphere *sphere);     /* the ball around it */
int sfCldPartJudge(sfCldPart *test_part, sfCldPart *target);         /* 1: they touch */

/* ---------------------------------------------------------------- sf_cldbuffer.c: 100 parts for everybody */

void sfCldPartBufferReset(void);
void sfCldBufferInit(void);
sfCldPart *sfCldBufferPartAllocate(void);                    /* 0: none left; its content is not cleared */
void sfCldBufferPartFree(sfCldPart *cld_part);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
