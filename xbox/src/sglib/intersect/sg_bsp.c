/* sglib/intersect/sg_bsp.c: is a point inside, and where does a line first go in or come out? Answered by a tree of planes.
   Each node cuts space in two. Where no node follows, the space in front of the plane is open and the space behind it is solid. */
#include "sg_intersect.h"

static __inline sgBSPNode *sgBSPPositive(sgBSPNode *node) { return node->positive_offset == 0 ? 0 : (sgBSPNode *)((char *)node + node->positive_offset); }
static __inline sgBSPNode *sgBSPNegative(sgBSPNode *node) { return node->negative_offset == 0 ? 0 : (sgBSPNode *)((char *)node + node->negative_offset); }

/* the node whose solid side holds the point, or 0 */
// XBOX 0x00024330 PC 0x0041d990
static sgBSPNode *sgBSPTestPoint_In(sgBSPNode *node, float *point)
{
    sgBSPNode *next;

    if (sgSideOf(sgPlaneDistanceInline(&node->plane, point)) >= 0) {
        next = sgBSPPositive(node);
        if (next) return sgBSPTestPoint_In(next, point);
        return 0;
    }
    next = sgBSPNegative(node);
    if (next) return sgBSPTestPoint_In(next, point);
    return node;
}

// XBOX 0x00024390 PC 0x0041d9e0
int sgBSPTestPoint(sgBSPNode *root_node, float *point) { return sgBSPTestPoint_In(root_node, point) != 0; }

/* Follows the line from `from` to `to`. Gives back a node when solid space is met; the first node on the way back up whose plane the line
   had to cross to get there takes its place and sets *flag: that is the plane where the line went in. */
// XBOX 0x000243b0 PC 0x0041da00
static sgBSPNode *BSPIntersectLine_Trv(sgBSPNode *node, float *from, float *to, int *flag)
{
    float t;
    int s1, s2;
    sgVec4 mid;
    sgBSPNode *p, *from_side, *to_side, *posi, *nega;
    sgLine line;

    t = sgPlaneDistanceInline(&node->plane, from);
    s1 = sgSideOf(t);
    t = sgPlaneDistanceInline(&node->plane, to);
    s2 = sgSideOf(t);
    posi = sgBSPPositive(node);
    nega = sgBSPNegative(node);
    p = 0;
    if (s1 + s2 > 0) {
        if (posi) p = BSPIntersectLine_Trv(posi, from, to, flag);
    } else if (s1 + s2 < 0) {
        if (!nega) p = node;
        else p = BSPIntersectLine_Trv(nega, from, to, flag);
    }
    if (s1 + s2 != 0) {
        if (s1 == ZERO && p && *flag == 0) {
            *flag = 1;
            p = node;
        }
        return p;
    }
    if (s1 == ZERO && s2 == ZERO) {
        p = 0;
        if (nega) p = BSPIntersectLine_Trv(nega, from, to, flag);
        if (posi && *flag == 0) p = BSPIntersectLine_Trv(posi, from, to, flag);
        if (*flag == 0) p = 0;
        return p;
    }
    sgVectorCopy(line.start, from);
    sgVectorCopy(line.end, to);
    sgLineIntersectPlane(&line, &node->plane, mid);
    if (s1 == POSITIVE) {
        from_side = posi;
        to_side = nega;
    } else {
        from_side = nega;
        to_side = posi;
    }
    if (from_side) {
        p = BSPIntersectLine_Trv(from_side, from, mid, flag);
        if (p) return p;
    } else {
        if (s1 == NEGATIVE) return node;
    }
    if (to_side) p = BSPIntersectLine_Trv(to_side, mid, to, flag);
    else if (s1 == POSITIVE) p = node;
    else p = 0;
    if (p && *flag == 0) {
        *flag = 1;
        p = node;
    }
    return p;
}

// XBOX 0x000245f0 PC 0x0041dc50
sgBSPNode *sgBSPTestLineFirstFrontHit(sgBSPNode *root_node, sgLine *line)
{
    sgBSPNode *hit_node;
    int flag = 0;
    hit_node = BSPIntersectLine_Trv(root_node, line->start, line->end, &flag);
    if (flag == 0) hit_node = 0;
    return hit_node;
}

/* the same with solid and open exchanged: where a line that begins inside comes out */
// XBOX 0x00024620 PC 0x0041dc80
static sgBSPNode *BSPIntersectLineFromBack_Trv(sgBSPNode *node, float *from, float *to, int *flag)
{
    float t;
    int s1, s2;
    sgVec4 mid;
    sgBSPNode *p, *from_side, *to_side, *posi, *nega;
    sgLine line;

    t = sgPlaneDistanceInline(&node->plane, from);
    s1 = sgSideOf(t);
    t = sgPlaneDistanceInline(&node->plane, to);
    s2 = sgSideOf(t);
    posi = sgBSPPositive(node);
    nega = sgBSPNegative(node);
    p = 0;
    if (s1 + s2 > 0) {
        if (!posi) p = node;
        else p = BSPIntersectLineFromBack_Trv(posi, from, to, flag);
    } else if (s1 + s2 < 0) {
        if (nega) p = BSPIntersectLineFromBack_Trv(nega, from, to, flag);
    }
    if (s1 + s2 != 0) {
        if (s1 == ZERO && p && *flag == 0) {
            *flag = 1;
            p = node;
        }
        return p;
    }
    if (s1 == ZERO && s2 == ZERO) {
        p = 0;
        if (nega) p = BSPIntersectLineFromBack_Trv(nega, from, to, flag);
        if (posi && *flag == 0) p = BSPIntersectLineFromBack_Trv(posi, from, to, flag);
        return p;
    }
    sgVectorCopy(line.start, from);
    sgVectorCopy(line.end, to);
    sgLineIntersectPlane(&line, &node->plane, mid);
    if (s1 == POSITIVE) {
        from_side = posi;
        to_side = nega;
    } else {
        from_side = nega;
        to_side = posi;
    }
    if (from_side) {
        p = BSPIntersectLineFromBack_Trv(from_side, from, mid, flag);
        if (p) return p;
    } else {
        if (s1 == POSITIVE) return node;
    }
    if (to_side) p = BSPIntersectLineFromBack_Trv(to_side, mid, to, flag);
    else if (s1 == NEGATIVE) p = node;
    else p = 0;
    if (p && *flag == 0) {
        *flag = 1;
        p = node;
    }
    return p;
}

// XBOX 0x00024850 PC 0x0041ded0
sgBSPNode *sgBSPTestLineFirstBackHit(sgBSPNode *node, sgLine *line)
{
    int flag = 0;
    sgBSPNode *hit_node;
    hit_node = BSPIntersectLineFromBack_Trv(node, line->start, line->end, &flag);
    if (flag == 0) hit_node = 0;
    return hit_node;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
