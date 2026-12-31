/* sh4/sys/geometry/collision/sf_maphit.c: asks the current map what a ball or a line hits */
#include "sf_collision.h"
#include "sg_utility.h"

static struct {
    void *data_addr;                        /* 0 */
    sgABTCell *abt_root;                    /* 4 */
    sgBSPNode *bsp_root;                    /* 8  0: the map has none */
} maphit_work;

/* It seems a long line was once tested in pieces, the first piece first. With one piece left, line_div is made and never used. Name ours. */
#define LINE_DIV 1

// PC 0x00561a00
void sfMaphitInit(void)
{
    sfMaphitMovesInit();
    sgQzero(&maphit_work, sizeof(maphit_work));
}

// PC 0x00561a20
void sfMaphitSetTarget(void *data_addr)
{
    sfMaphitData *data = data_addr;

    /* BUG (original): bsp_root is not cleared, so without a map the functions that ask the plane tree still ask that of the map before. No effect:
       in the scenes without collision data nobody asks. */
    if (data == 0) {
        maphit_work.data_addr = 0;
        maphit_work.abt_root = 0;
        return;
    }
    if (data->id != SF_MAPHIT_ID) {
        maphit_work.data_addr = 0;
        maphit_work.abt_root = 0;
        return;
    }
    maphit_work.data_addr = data_addr;
    maphit_work.abt_root = (sgABTCell *)((char *)data + data->abt_offset);
    if (data->flag & SF_MAPHIT_HAVE_BSP) maphit_work.bsp_root = (sgBSPNode *)((char *)data + data->bsp_offset);
    else maphit_work.bsp_root = 0;
    sgPolyPoolTestResultClear();
}

// PC 0x00561a70
void sfMaphitGetTargetAABB(sgAABB *aabb)
{
    sgABTCell *cell = maphit_work.abt_root;
    if (!cell) return;
    sgVectorCopy(aabb->bmin, cell->bmin);
    sgVectorCopy(aabb->bmax, cell->bmax);
}

// PC 0x00561ac0
void sfMaphitTestResultClear(void) { sgPolyPoolTestResultClear(); }
// PC 0x00561ad0
int sfMaphitTestResultNPolygons(void) { return sgPolyPoolTestResultNPolygons(); }
// PC 0x00561ae0
sgPolygon *sfMaphitTestResultPolygon(int idx) { return sgPolyPoolTestResultPolygon(idx); }

// PC 0x00561af0
sfMaphitMaterialType sfMaphitPolygonMaterial(sgPolygon *poly)
{
    if (!poly) return MH_MATERIAL_MUON;
    return SG_POLYGON_LAST_TAG(poly).id & 0xf;
}

// PC 0x00561b10
void sfMaphitPolygonSetMaterial(sgPolygon *poly, sfMaphitMaterialType mat_type)
{
    int id;
    if (!poly) return;
    id = SG_POLYGON_LAST_TAG(poly).id;
    SG_POLYGON_LAST_TAG(poly).id = (id & ~0xf) | mat_type;
}

// PC 0x00561b40
int sfMaphitPolygonIsNoLight(sgPolygon *poly)
{
    if (!poly) return 0;
    return SG_POLYGON_LAST_TAG(poly).id & SF_MAPHIT_NO_LIGHT;
}

// PC 0x00561b60
sfMaphitSpecType sfMaphitPolygonSpec(sgPolygon *poly)
{
    unsigned int id;
    if (!poly) return MH_SPEC_NORMAL;
    id = SG_POLYGON_LAST_TAG(poly).id & 0xf0;
    return id >> 4;
}

// PC 0x00561b80
int sfMaphitTestSphere(sgSphere *ball)
{
    if (!maphit_work.abt_root) return 0;
    sgPolyPoolTestResultClear();
    sgABTTestSphere(maphit_work.abt_root, ball);
    sfMaphitMovesTestSphere(ball);
    return sgPolyPoolTestResultNPolygons();
}

// PC 0x00561bc0
int sfMaphitTestLine(sgLine *line)
{
    if (!maphit_work.abt_root) return 0;
    sgPolyPoolTestResultClear();
    sgABTTestLine(maphit_work.abt_root, line);
    sfMaphitMovesTestLine(line);
    return sgPolyPoolTestResultNPolygons();
}

// PC 0x00561c00
int sfMaphitTestLineFirstFrontHit(sgLine *line)
{
    int i;
    float u = 0.0f;
    __declspec(align(16)) sgLine line_div;

    sgPolyPoolTestResultClear();
    for (i = 0; i < LINE_DIV; i++) {
        sgVector3Lerp(line_div.start, line->start, line->end, u);
        u += 1.0f / LINE_DIV;
        sgVector3Lerp(line_div.end, line->start, line->end, u);
        sgABTTestLineFirstFrontHit(maphit_work.abt_root, line);
        if (sgPolyPoolTestResultNPolygons()) break;
    }
    sfMaphitMovesTestFirstFrontHit(line);
    return sgPolyPoolTestResultNPolygons();
}

// PC 0x00561c50
int sfMaphitTestLineFirstBackHit(sgLine *line)
{
    int i;
    float u = 0.0f;
    __declspec(align(16)) sgLine line_div;

    sgPolyPoolTestResultClear();
    for (i = 0; i < LINE_DIV; i++) {
        sgVector3Lerp(line_div.start, line->start, line->end, u);
        u += 1.0f / LINE_DIV;
        sgVector3Lerp(line_div.end, line->start, line->end, u);
        sgABTTestLineFirstBackHit(maphit_work.abt_root, line);
        if (sgPolyPoolTestResultNPolygons()) break;
    }
    sfMaphitMovesTestFirstBackHit(line);
    return sgPolyPoolTestResultNPolygons();
}

// PC 0x00561ca0
int sfMaphitHaveBSPTree(void) { return maphit_work.bsp_root != 0; }

// PC 0x00561cb0
int sfMaphitBSPTestPoint(float *point)
{
    if (!maphit_work.bsp_root) return 0;
    return sgBSPTestPoint(maphit_work.bsp_root, point);
}

/* the compiler has put these two into the functions below */
static __inline int sfMaphitBSPTestLineFrontHit(sgLine *line, sgPlane *plane)
{
    sgBSPNode *hit_node;

    if (!maphit_work.bsp_root) return 0;
    hit_node = sgBSPTestLineFirstFrontHit(maphit_work.bsp_root, line);
    if (hit_node) {
        sgVectorCopy(plane->abcd, hit_node->plane.abcd);
        return 1;
    }
    return 0;
}

static __inline int sfMaphitBSPTestLineBackHit(sgLine *line, sgPlane *plane)
{
    sgBSPNode *hit_node;

    if (!maphit_work.bsp_root) return 0;
    hit_node = sgBSPTestLineFirstBackHit(maphit_work.bsp_root, line);
    if (hit_node) {
        sgVectorCopy(plane->abcd, hit_node->plane.abcd);
        return 1;
    }
    return 0;
}

// PC 0x00561cd0
int sfMaphitHybTestLineFrontHitPlane(sgLine *line, sgPlane *plane)
{
    int hit = 0;                            /* never read */
    sgPolygon *poly;
    int move_hit, stand_hit;
    __declspec(align(16)) sgPlane plane_tmp;
    float t_move, t_stand;

    sgPolyPoolTestResultClear();
    if (sfMaphitHaveBSPTree()) {
        move_hit = 0;
        sfMaphitMovesTestFirstFrontHit(line);
        if (sgPolyPoolTestResultNPolygons()) {
            move_hit = 1;
            poly = sfMaphitTestResultPolygon(0);
            sgPolygonGetPlane(poly, &plane_tmp);
        }
        stand_hit = sfMaphitBSPTestLineFrontHit(line, plane);
        if (stand_hit && !move_hit) return 1;
        if (!stand_hit && move_hit) {
            sgVectorCopy(plane->abcd, plane_tmp.abcd);
            return 1;
        }
        if (stand_hit && move_hit) {
            sgLineIntersectPlaneRatio(line, &plane_tmp, &t_move);
            sgLineIntersectPlaneRatio(line, plane, &t_stand);
            if (t_move < t_stand) sgVectorCopy(plane->abcd, plane_tmp.abcd);
            return 1;
        }
        return 0;
    }
    if (!sfMaphitTestLineFirstFrontHit(line)) return 0;
    poly = sfMaphitTestResultPolygon(0);
    sgPolygonGetPlane(poly, plane);
    return 1;
}

// PC 0x00561e20
sgPolygon *sfMaphitHybTestLineFrontHit(sgLine *line)
{
    int hit, move_hit = 0;
    __declspec(align(16)) sgPlane plane;
    float t_move, t = 1.0f;
    __declspec(align(16)) sgPlane plane_tmp;
    sgPolygon *poly;
    static __declspec(align(16)) sgSphere ball = { { 0.0f, 0.0f, 0.0f, 1.0f }, 1.0f };

    sgPolyPoolTestResultClear();
    if (!sfMaphitHaveBSPTree()) {
        hit = sfMaphitTestLineFirstFrontHit(line);
        if (hit) return sfMaphitTestResultPolygon(0);
        return 0;
    }
    hit = sfMaphitBSPTestLineFrontHit(line, &plane);
    sfMaphitMovesTestFirstFrontHit(line);
    if (sgPolyPoolTestResultNPolygons()) move_hit = 1;
    if (!hit && !move_hit) return 0;
    if (!hit && move_hit) return sgPolyPoolTestResultPolygon(0);
    sgLineIntersectPlaneRatio(line, &plane, &t);
    if (move_hit) {
        poly = sfMaphitTestResultPolygon(0);
        sgPolygonGetPlane(poly, &plane_tmp);
        sgLineIntersectPlaneRatio(line, &plane_tmp, &t_move);
        if (t_move < t) sgPolyPoolTestResultPolygon(0);       /* BUG (original): not returned, so the nearer moving polygon is forgotten */
    }
    /* the plane tree does not know the polygon: look for one at the point that was hit */
    sgVector3Lerp(ball.center, line->start, line->end, t);
    sgPolyPoolTestResultClear();
    sgABTTestSphere(maphit_work.abt_root, &ball);
    hit = sgPolyPoolTestResultNPolygons();
    if (!hit) return 0;
    return sgPolyPoolTestResultPolygon(0);
}

// PC 0x00561f90
int sfMaphitHybTestLineBackHitPlane(sgLine *line, sgPlane *plane)
{
    int hit = 0;                            /* never read */
    sgPolygon *poly;
    int move_hit, stand_hit;
    __declspec(align(16)) sgPlane plane_tmp;
    float t_move, t_stand;

    sgPolyPoolTestResultClear();
    if (sfMaphitHaveBSPTree()) {
        move_hit = 0;
        sfMaphitMovesTestFirstBackHit(line);
        if (sgPolyPoolTestResultNPolygons()) {
            move_hit = 1;
            poly = sfMaphitTestResultPolygon(0);
            sgPolygonGetPlane(poly, &plane_tmp);
        }
        stand_hit = sfMaphitBSPTestLineBackHit(line, plane);
        if (stand_hit && !move_hit) return 1;
        if (!stand_hit && move_hit) {
            sgVectorCopy(plane->abcd, plane_tmp.abcd);
            return 1;
        }
        if (stand_hit && move_hit) {
            sgLineIntersectPlaneRatio(line, &plane_tmp, &t_move);
            sgLineIntersectPlaneRatio(line, plane, &t_stand);
            if (t_move < t_stand) sgVectorCopy(plane->abcd, plane_tmp.abcd);
            return 1;
        }
        return 0;
    }
    sgPolyPoolTestResultClear();
    if (!sfMaphitTestLineFirstBackHit(line)) return 0;
    poly = sfMaphitTestResultPolygon(0);
    sgPolygonGetPlane(poly, plane);
    return 1;
}
/* Probably the counterpart of sfMaphitHybTestLineFrontHit for back hits stood here (the prototype has none). Nothing calls it, so only its sphere is left. */
static __declspec(align(16)) sgSphere ball_back = { { 0.0f, 0.0f, 0.0f, 1.0f }, 1.0f };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
