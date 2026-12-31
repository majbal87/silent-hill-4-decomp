/* sh4/sys/geometry/collision/sf_maphit.c: asks the current map what a ball or a line hits */
#define NO_PC_FLOATS                    /* see sh4.h. Xbox: judge_func_table of sf_cldpart.c ends at 0x325248, where this file's ball begins, so the three
                                           numbers do not stand before this file's variables as they do on the PC */
#include "sf_collision.h"
#include "sg_utility.h"
/* XBOX: not optimized, as all six files of this folder (sf_cld.c says how that is known) */
#pragma optimize("", off)

static struct {
    void *data_addr;                        /* 0 */
    sgABTCell *abt_root;                    /* 4 */
    sgBSPNode *bsp_root;                    /* 8  0: the map has none */
} maphit_work;

/* It seems a long line was once tested in pieces, the first piece first. With one piece left, line_div is made and never used. Name ours. */
#define LINE_DIV 1

// XBOX 0x0015d3a0 PC 0x00561a00
void sfMaphitInit(void)
{
    sfMaphitMovesInit();
    sgQzero(&maphit_work, sizeof(maphit_work));
}

// XBOX 0x0015d3c0 PC 0x00561a20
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

/* the map's tree of boxes; only the Xbox version has this as a function, and the name is ours */
// XBOX 0x0015d450
static sgABTCell *sfMaphitABTRoot(void) { return maphit_work.abt_root; }

// XBOX 0x0015d460 PC 0x00561a70
void sfMaphitGetTargetAABB(sgAABB *aabb)
{
    sgABTCell *cell = sfMaphitABTRoot();

    if (!cell) return;
    sgVectorCopy(aabb->bmin, sgABTCellBMin(cell));
    sgVectorCopy(aabb->bmax, sgABTCellBMax(cell));
}

// XBOX 0x0015d4b0 PC 0x00561ac0
void sfMaphitTestResultClear(void) { sgPolyPoolTestResultClear(); }
// XBOX 0x0015d4c0 PC 0x00561ad0
int sfMaphitTestResultNPolygons(void) { return sgPolyPoolTestResultNPolygons(); }
// XBOX 0x0015d4d0 PC 0x00561ae0
sgPolygon *sfMaphitTestResultPolygon(int idx) { return sgPolyPoolTestResultPolygon(idx); }

// XBOX 0x0015d4f0 PC 0x00561af0
sfMaphitMaterialType sfMaphitPolygonMaterial(sgPolygon *poly)
{
    int id;

    if (!poly) return MH_MATERIAL_MUON;
    id = sgPolygonId(poly);
    return id & 0xf;
}

// XBOX 0x0015d520 PC 0x00561b10
void sfMaphitPolygonSetMaterial(sgPolygon *poly, sfMaphitMaterialType mat_type)
{
    int id;

    if (!poly) return;
    id = sgPolygonId(poly);
    id &= ~0xf;
    id |= mat_type;
    sgPolygonSetId(poly, id);
}

// XBOX 0x0015d570 PC 0x00561b40
int sfMaphitPolygonIsNoLight(sgPolygon *poly)
{
    int id;

    if (!poly) return 0;
    id = sgPolygonId(poly);
    return id & SF_MAPHIT_NO_LIGHT;
}

// XBOX 0x0015d5a0 PC 0x00561b60
sfMaphitSpecType sfMaphitPolygonSpec(sgPolygon *poly)
{
    unsigned int id;

    if (!poly) return MH_SPEC_NORMAL;
    id = sgPolygonId(poly);
    id &= 0xf0;
    id >>= 4;
    return id;
}

// XBOX 0x0015d5e0 PC 0x00561b80
int sfMaphitTestSphere(sgSphere *ball)
{
    if (!maphit_work.abt_root) return 0;
    sgPolyPoolTestResultClear();
    sgABTTestSphere(maphit_work.abt_root, ball);
    sfMaphitMovesTestSphere(ball);
    return sgPolyPoolTestResultNPolygons();
}

// XBOX 0x0015d620 PC 0x00561bc0
int sfMaphitTestLine(sgLine *line)
{
    if (!maphit_work.abt_root) return 0;
    sgPolyPoolTestResultClear();
    sgABTTestLine(maphit_work.abt_root, line);
    sfMaphitMovesTestLine(line);
    return sgPolyPoolTestResultNPolygons();
}

// XBOX 0x0015d660 PC 0x00561c00
int sfMaphitTestLineFirstFrontHit(sgLine *line)
{
    int i;
    float u = 0.0f;
    sgLine line_div;

    sgPolyPoolTestResultClear();
    u = 0.0f;
    for (i = 0; i < LINE_DIV; i++) {
        int unused[6];                                       /* MATCH: nothing uses them; the Xbox function's frame has 24 bytes more, below the other locals */

        sgVector3Lerp(line_div.start, line->start, line->end, u);
        u += 1.0f / LINE_DIV;
        sgVector3Lerp(line_div.end, line->start, line->end, u);
        sgABTTestLineFirstFrontHit(maphit_work.abt_root, line);
        if (sgPolyPoolTestResultNPolygons()) break;
    }
    sfMaphitMovesTestFirstFrontHit(line);
    return sgPolyPoolTestResultNPolygons();
}

// XBOX 0x0015d720 PC 0x00561c50
int sfMaphitTestLineFirstBackHit(sgLine *line)
{
    int i;
    float u = 0.0f;
    sgLine line_div;

    sgPolyPoolTestResultClear();
    u = 0.0f;
    for (i = 0; i < LINE_DIV; i++) {
        int unused[6];                                       /* MATCH: nothing uses them; the Xbox function's frame has 24 bytes more, below the other locals */

        sgVector3Lerp(line_div.start, line->start, line->end, u);
        u += 1.0f / LINE_DIV;
        sgVector3Lerp(line_div.end, line->start, line->end, u);
        sgABTTestLineFirstBackHit(maphit_work.abt_root, line);
        if (sgPolyPoolTestResultNPolygons()) break;
    }
    sfMaphitMovesTestFirstBackHit(line);
    return sgPolyPoolTestResultNPolygons();
}

// XBOX 0x0015d7e0 PC 0x00561ca0
int sfMaphitHaveBSPTree(void)
{
    if (maphit_work.bsp_root) return 1;
    return 0;
}

// XBOX 0x0015d800 PC 0x00561cb0
int sfMaphitBSPTestPoint(float *point)
{
    if (!maphit_work.bsp_root) return 0;
    return sgBSPTestPoint(maphit_work.bsp_root, point);
}

/* The plane the line first goes into the solid through (FrontHit) or comes out of it through (BackHit), by the map's tree of planes.
   Return 1 if there is one. */
// XBOX 0x0015d830
static int sfMaphitBSPTestLineFrontHit(sgLine *line, sgPlane *plane)
{
    sgBSPNode *hit_node;

    if (!maphit_work.bsp_root) return 0;
    hit_node = sgBSPTestLineFirstFrontHit(maphit_work.bsp_root, line);
    if (hit_node) {
        sgVectorCopy(plane->abcd, sgBSPNodePlane(hit_node)->abcd);
        return 1;
    }
    return 0;
}

// XBOX 0x0015d890
static int sfMaphitBSPTestLineBackHit(sgLine *line, sgPlane *plane)
{
    sgBSPNode *hit_node;

    if (!maphit_work.bsp_root) return 0;
    hit_node = sgBSPTestLineFirstBackHit(maphit_work.bsp_root, line);
    if (hit_node) {
        sgVectorCopy(plane->abcd, sgBSPNodePlane(hit_node)->abcd);
        return 1;
    }
    return 0;
}

// XBOX 0x0015d8f0 PC 0x00561cd0
int sfMaphitHybTestLineFrontHitPlane(sgLine *line, sgPlane *plane)
{
    int hit;
    sgPolygon *poly;

    sgPolyPoolTestResultClear();
    if (sfMaphitHaveBSPTree()) {
        int move_hit = 0, stand_hit = 0;
        sgPlane plane_tmp;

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
            float t_move, t_stand;

            sgLineIntersectPlaneRatio(line, &plane_tmp, &t_move);
            sgLineIntersectPlaneRatio(line, plane, &t_stand);
            if (t_stand > t_move) sgVectorCopy(plane->abcd, plane_tmp.abcd);
            return 1;
        }
        return 0;
    }
    hit = sfMaphitTestLineFirstFrontHit(line);
    if (!hit) return 0;
    poly = sfMaphitTestResultPolygon(0);
    sgPolygonGetPlane(poly, plane);
    return 1;
}

// XBOX 0x0015da40 PC 0x00561e20
sgPolygon *sfMaphitHybTestLineFrontHit(sgLine *line)
{
    int hit, move_hit = 0;
    sgPlane plane;
    float t_move, t = 1.0f;
    sgVec4 point;                                            /* MATCH: nothing uses it; the Xbox function's frame has 16 bytes more, above the other locals */
    static sgSphere ball = { { 0.0f, 0.0f, 0.0f, 1.0f }, 1.0f };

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
        sgPlane plane_tmp;
        sgPolygon *poly;

        poly = sfMaphitTestResultPolygon(0);
        sgPolygonGetPlane(poly, &plane_tmp);
        sgLineIntersectPlaneRatio(line, &plane_tmp, &t_move);
        if (t > t_move) sgPolyPoolTestResultPolygon(0);       /* BUG (original): not returned, so the nearer moving polygon is forgotten */
    }
    /* the plane tree does not know the polygon: look for one at the point that was hit */
    sgVector3Lerp(ball.center, line->start, line->end, t);
    sgPolyPoolTestResultClear();
    sgABTTestSphere(maphit_work.abt_root, &ball);
    hit = sgPolyPoolTestResultNPolygons();
    if (!hit) return 0;
    return sgPolyPoolTestResultPolygon(0);
}

// XBOX 0x0015dbb0 PC 0x00561f90
int sfMaphitHybTestLineBackHitPlane(sgLine *line, sgPlane *plane)
{
    int hit;
    sgPolygon *poly;

    sgPolyPoolTestResultClear();
    if (sfMaphitHaveBSPTree()) {
        int move_hit = 0, stand_hit = 0;
        sgPlane plane_tmp;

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
            float t_move, t_stand;

            sgLineIntersectPlaneRatio(line, &plane_tmp, &t_move);
            sgLineIntersectPlaneRatio(line, plane, &t_stand);
            if (t_stand > t_move) sgVectorCopy(plane->abcd, plane_tmp.abcd);
            return 1;
        }
        return 0;
    }
    sgPolyPoolTestResultClear();
    hit = sfMaphitTestLineFirstBackHit(line);
    if (!hit) return 0;
    poly = sfMaphitTestResultPolygon(0);
    sgPolygonGetPlane(poly, plane);
    return 1;
}
/* Probably the counterpart of sfMaphitHybTestLineFrontHit for back hits stood here (the prototype has none). Nothing calls it, so only its sphere is left. */
static sgSphere ball_back = { { 0.0f, 0.0f, 0.0f, 1.0f }, 1.0f };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
