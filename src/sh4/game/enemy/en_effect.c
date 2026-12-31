/* sh4/game/enemy/en_effect.c: draws the enemies' effects: boards with a texture in the room or on a wall or the floor, strips along a wall, sparks
   and flames that face the camera, strings, and textures laid on a wall through a net of points, so that they can follow a round one.
   Nearly all go the same way: the corners are worked out in the room (of sparks and flames only the middle, the corners in en_packet.c), en_packet.c
   brings them onto the screen, pcPrimDraw draws. If a point cannot be
   brought there (behind the camera or far outside), nearly all of them draw nothing at all. Sizes named width and height, or w and h, are half
   the size: so far to each side of the middle. */
#include "gamemain.h"
#include "game_misc.h"
#include "enemy.h"
#include "en_texture.h"
#include "sg_utility.h"
#include "pc_d3d.h"

/* nobody uses these two, in the prototype either. What sphere_rot was for is a guess from its name */
static float vertex_clip_data[4][2] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 4095.0f, 4095.0f }, { 65535.0f, 65535.0f } };
static sgVec4 sphere_rot[9] = {             /* turns that make a ball out of a ring */
    { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.70711f, 0.70711f }, { 0.70711f, 0.0f, 0.0f, 0.70711f },
    { 0.38268f, 0.0f, 0.0f, 0.92388f }, { 0.92388f, 0.0f, 0.0f, 0.38268f }, { 0.0f, 0.0f, 0.38268f, 0.92388f },
    { 0.0f, 0.0f, 0.92388f, 0.38268f }, { 0.2706f, 0.2706f, 0.65328f, 0.65328f }, { 0.65328f, 0.65328f, 0.2706f, 0.2706f }
};
static int effect_sotenvid;                 /* 0xfcefcc; only the PS2 reads it */

/* PRIM_... of sf_2d.h, with one more flag of the PS2, fog (0x20), which pcPrimDraw switches off again */
#define EFFECT_PRIM 0x74                                        /* a strip of triangles with texture, fog and transparency */
#define EFFECT_PRIM_SHADED 0x7c                                 /* the same, with a color for each point */

// PC 0x0045e8b0
void EnemyEffectWorkInit(void) { effect_sotenvid = 1; }

/* A board that lies on a wall or on the floor, a little before it, turned by `rotate`. mode is not used on the PC. */
// PC 0x0045e8c0
void EnemyEffectDrawStuckPolygonWithRot(float *center, float *normal, float width, float height, float rotate, EnemyTexParameter *tex, u32 color,
                                        int mode)
{
    float *cpos, *pos, *vec, *vec2, *vertical, *quat;
    pcVertex vtx[4];
    void *texture, *clut;

    if (color & 0xff000000) {
        cpos = EnemyScratchAllocate(6);
        pos = cpos + 4;
        vec = cpos + 8;
        vec2 = cpos + 12;
        vertical = cpos + 16;
        quat = cpos + 20;
        if (gamew.stage == GAME_STAGE_PAST_HOME && gamew.scene == 8) sgVector3Scale(vec, normal, 12.0f);    /* before the wall: 6 cm there, else 4 */
        else sgVector3Scale(vec, normal, 8.0f);
        sgVector3Add(cpos, center, vec);
        EnemyCalcVerticalVector(vertical, normal);
        sgVector3Scale(vec, vertical, height);
        sgVector3Scale(vec2, vertical, width);
        sgQuatFromAxisAngle(quat, normal, rotate);
        sgQuatMulVector(vec, quat, vec);
        sgQuatFromAxisAngle(quat, normal, rotate + RAD(90.0f));
        sgQuatMulVector(vec2, quat, vec2);
        pcPrimClear();
        sgVector3Add(pos, cpos, vec);
        sgVector3Add(pos, pos, vec2);
        if (EnemyPacketSpkSetData(pos, color, tex, 0, &vtx[0])) goto end;
        sgVector3Add(pos, cpos, vec);
        sgVector3Sub(pos, pos, vec2);
        if (EnemyPacketSpkSetData(pos, color, tex, 1, &vtx[1])) goto end;
        sgVector3Sub(pos, cpos, vec);
        sgVector3Add(pos, pos, vec2);
        if (EnemyPacketSpkSetData(pos, color, tex, 3, &vtx[3])) goto end;
        sgVector3Sub(pos, cpos, vec);
        sgVector3Sub(pos, pos, vec2);
        if (EnemyPacketSpkSetData(pos, color, tex, 2, &vtx[2])) goto end;
        EnemyTexLoad(tex->texid);
        texture = EnemyTexPcTexture(tex->texid);
        clut = EnemyTexPcClutTexture(tex->texid);
        pcPrimSetW(1.0f);
        pcPrimQuad(&vtx[0], &vtx[1], &vtx[2], &vtx[3]);
        pcPrimSetW(-1.0f);
        pcPrimNoZWrite = 1;
        pcPrimDraw(ALPHA_MIX, EFFECT_PRIM, TEST_NEAR_PASS2, 0, texture, 1.0f, 1.0f, clut, PC_Z_OF_POINTS, 1, PC_SPACE_PS2_W);
        pcPrimNoZWrite = 0;
end:
        EnemyScratchFree(6);
    }
}

/* ---------------------------------------------------------------- a strip along a line of points on a wall */

/* The strip's two edges, on the screen: two points of plist for each of vlist. Where the line bends so sharply that an edge would run backwards, the
   edge stays where it was. Returns how often that happened, or -1: it cannot be drawn. */
// PC 0x0045ec00
static int eedbpww_calc_vertex(float (*plist)[4], float (*vlist)[4], int vnum, float *normal, float *def, float width, float float_height)
{
    float *pos, *vec;
    float *dif, *pdif;                      /* from the next point to this one; the same one point before */
    float *floatv;
    float *ndef;                            /* the line's direction here, backwards */
    float *lpos, *rpos;                     /* the two edges */

    float (*plp)[4];
    int i, r;
    float d;

    r = 0;
    pos = EnemyScratchAllocate(8);
    vec = pos + 4;
    dif = pos + 8;
    pdif = pos + 12;
    floatv = pos + 16;
    ndef = pos + 20;
    lpos = pos + 24;
    rpos = pos + 28;
    sgVector3Scale(floatv, normal, float_height);
    sgVectorSet(pdif, 0.0f, 0.0f, 0.0f, 0.0f);
    sgVector3Normalize(ndef, def);
    plp = plist;
    for (i = 0; i < vnum; i++) {
        /* the direction: the middle of those before and behind the point. Two points too close together: as before */
        if (i < vnum - 1) {
            sgVector3Sub(dif, vlist[i], vlist[i + 1]);
            sgVector3Add(vec, dif, pdif);
        } else {
            sgVectorCopy(vec, pdif);
        }
        d = sgVector3Dot(vec, vec);
        if (d >= 1.0f) sgVector3Scale(ndef, vec, sgMathDivSqrtF(1.0f, d));
        sgVectorCopy(pdif, dif);

        /* one edge */
        sgVector3Cross(vec, normal, ndef);
        sgVector3Scale(dif, vec, width);
        sgVector3Add(pos, vlist[i], dif);
        sgVector3Add(pos, pos, floatv);
        if (i > 0) {
            sgVector3Sub(vec, lpos, pos);
            if (sgVector3Dot(vec, ndef) > 0.0f) sgVectorCopy(lpos, pos);
            else r++;
        } else {
            sgVectorCopy(lpos, pos);
        }
        if (EnemyPacketRotTransPersAndClip(plp[i * 2], lpos)) {
            r = -1;
            break;
        }

        /* the other */
        sgVector3Sub(pos, vlist[i], dif);
        sgVector3Add(pos, pos, floatv);
        if (i > 0) {
            sgVector3Sub(vec, rpos, pos);
            if (sgVector3Dot(vec, ndef) > 0.0f) sgVectorCopy(rpos, pos);
            else r++;
        } else {
            sgVectorCopy(rpos, pos);
        }
        if (EnemyPacketRotTransPersAndClip(plp[i * 2 + 1], rpos)) {
            r = -1;
            break;
        }
    }
    EnemyScratchFree(8);
    return r;
}

/* MATCH: this file writes out what SCR_X and SCR_Y (sys_env.h) say (docs/evidence.md). */
// PC 0x0045f000
static int eedbpww_make_packet(float (*plist)[4], int vnum, EnemyTexParameter *tex, u32 rgba)
{
    float s, t, q, rate, rm;

    float (*plp)[4];
    int i;
    void *texture, *clut;

    plp = plist;
    pcPrimClear();
    rate = 1.0f / (vnum - 1);
    for (i = 0; i < vnum; i++) {
        rm = i * rate;
        s = 0.0f;
        t = rm;
        q = 1.0f / plp[0][3];
        EnemyTexSTMiddle(tex, &s, &t, q);
        plp[0][0] = plp[0][0] - 2048.0f + sfSysEnvDrawBufferWidth() / 2;
        plp[0][1] = plp[0][1] - 2048.0f + sfSysEnvDrawBufferHeight() / 2;
        pcPrimPoint(plp[0][0], plp[0][1], plp[0][2], s, t, rgba);
        q = 1.0f / plp[1][3];
        s = 1.0f;
        t = rm;
        EnemyTexSTMiddle(tex, &s, &t, q);
        plp[1][0] = plp[1][0] - 2048.0f + sfSysEnvDrawBufferWidth() / 2;
        plp[1][1] = plp[1][1] - 2048.0f + sfSysEnvDrawBufferHeight() / 2;
        pcPrimPoint(plp[1][0], plp[1][1], plp[1][2], s, t, rgba);
        plp += 2;
    }

    EnemyTexLoad(tex->texid);
    texture = EnemyTexPcTexture(tex->texid);
    clut = EnemyTexPcClutTexture(tex->texid);
    pcPrimNoZWrite = 1;
    pcPrimDraw(ALPHA_MIX, EFFECT_PRIM, TEST_NEAR_PASS2, 0, texture, 1.0f, 1.0f, clut, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
    pcPrimNoZWrite = 0;
    return 1;
}

/* taken off the picture; the fog makes it weaker */
// PC 0x0045f1e0
static int eedbpww_make_packet_rev(float (*plist)[4], int vnum, EnemyTexParameter *tex, u32 rgba)
{
    float s, t, q, rate, rm;

    float (*plp)[4];
    int i, f;
    u32 rgb, a, at;
    void *texture, *clut;

    rate = 1.0f / (vnum - 1);
    rgb = rgba & 0xffffff;
    a = rgba >> 24;
    plp = plist;
    pcPrimClear();
    for (i = 0; i < vnum; i++) {
        rm = i * rate;
        s = 0.0f;
        t = rm;
        q = 1.0f / plp[0][3];
        EnemyTexSTMiddle(tex, &s, &t, q);
        f = EnemyCalcFog(q);
        at = (f * a >> 8) << 24 | rgb;
        plp[0][0] = plp[0][0] - 2048.0f + sfSysEnvDrawBufferWidth() / 2;
        plp[0][1] = plp[0][1] - 2048.0f + sfSysEnvDrawBufferHeight() / 2;
        pcPrimPoint(plp[0][0], plp[0][1], plp[0][2], s, t, at);
        q = 1.0f / plp[1][3];
        s = 1.0f;
        t = rm;
        EnemyTexSTMiddle(tex, &s, &t, q);
        f = EnemyCalcFog(q);
        at = (f * a >> 8) << 24 | rgb;
        plp[1][0] = plp[1][0] - 2048.0f + sfSysEnvDrawBufferWidth() / 2;
        plp[1][1] = plp[1][1] - 2048.0f + sfSysEnvDrawBufferHeight() / 2;
        pcPrimPoint(plp[1][0], plp[1][1], plp[1][2], s, t, at);
        plp += 2;
    }

    EnemyTexLoad(tex->texid);
    texture = EnemyTexPcTexture(tex->texid);
    clut = EnemyTexPcClutTexture(tex->texid);
    pcPrimNoZWrite = 1;
    pcPrimDraw(ALPHA_SUB, EFFECT_PRIM, TEST_NEAR_PASS2, 0, texture, 1.0f, 1.0f, clut, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
    pcPrimNoZWrite = 0;
    return 1;
}

/* vlist: the line's vnum points; def: the direction from the second point to the first, for the case that they are too close together to have one;
   float_height: how far before the wall. Returns the same as eedbpww_calc_vertex. */
// PC 0x0045f410
int EnemyEffectDrawBoardParallelWithWall(float vlist[][4], int vnum, float *normal, float *def, float width, float float_height,
                                         EnemyTexParameter *tex, u32 rgba)
{
    float (*plist)[4];
    int r;

    plist = sgMalloc(0, vnum * 2 * sizeof(sgVec4));
    r = eedbpww_calc_vertex(plist, vlist, vnum, normal, def, width, float_height);
    if (r != -1) eedbpww_make_packet(plist, vnum, tex, rgba);
    sgFree(0, plist);
    return r;
}

// PC 0x0045f480
int EnemyEffectDrawBoardParallelWithWallSub(float vlist[][4], int vnum, float *normal, float *def, float width, float float_height,
                                            EnemyTexParameter *tex, u32 rgba)
{
    float (*plist)[4];
    int r;

    plist = sgMalloc(0, vnum * 2 * sizeof(sgVec4));
    r = eedbpww_calc_vertex(plist, vlist, vnum, normal, def, width, float_height);
    if (r != -1) eedbpww_make_packet_rev(plist, vnum, tex, rgba);
    sgFree(0, plist);
    return r;
}

/* ---------------------------------------------------------------- boards in the room */

/* rot: the board's height goes along its z axis, the width along the x axis */
// PC 0x0045f4f0
void EnemyEffectDrawBoard(float *center, float *rot, float w, float h, EnemyTexParameter *tex, u32 rgba)
{
    float *pos, *pos0, *dir, *dirv, *rotv;
    pcVertex vtx[4];
    void *texture, *clut;

    pos = EnemyScratchAllocate(5);
    pos0 = pos + 4;
    dir = pos + 8;
    dirv = pos + 12;
    rotv = pos + 16;
    EnemyQuatToVectorZ(dir, rot);
    sgQuatMul(rotv, rot, (float *)en_quat_rot_y_270);
    EnemyQuatToVectorZ(dirv, rotv);
    sgVector3Scale(dir, dir, h);
    sgVector3Scale(dirv, dirv, w);
    sgVector3Add(pos0, center, dir);
    sgVector3Add(pos, pos0, dirv);
    if (EnemyPacketSpkSetData(pos, rgba, tex, 0, &vtx[0])) goto end;
    sgVector3Sub(pos, pos0, dirv);
    if (EnemyPacketSpkSetData(pos, rgba, tex, 1, &vtx[1])) goto end;
    sgVector3Sub(pos0, center, dir);
    sgVector3Add(pos, pos0, dirv);
    if (EnemyPacketSpkSetData(pos, rgba, tex, 3, &vtx[3])) goto end;
    sgVector3Sub(pos, pos0, dirv);
    if (EnemyPacketSpkSetData(pos, rgba, tex, 2, &vtx[2])) goto end;
    EnemyTexLoad(tex->texid);
    texture = EnemyTexPcTexture(tex->texid);
    clut = EnemyTexPcClutTexture(tex->texid);
    pcPrimClear();
    pcPrimSetW(1.0f);
    pcPrimQuad(&vtx[0], &vtx[1], &vtx[2], &vtx[3]);
    pcPrimSetW(-1.0f);
    pcPrimDraw(ALPHA_MIX, EFFECT_PRIM, TEST_NEAR_PASS2, 0, texture, 1.0f, 1.0f, clut, PC_Z_OF_POINTS, 1, PC_SPACE_PS2_W);
end:
    EnemyScratchFree(5);
}

/* The points of a board with an edge around it that fades out: 0 to 3 are the corners (left upper, right upper, left lower, right lower), 4 to 7 the
   inner ones in the same order. It is drawn in two halves, each with half of the edge and half of the inside. */
#define THIN_EDGE_STRIP1(point) point(0) point(1) point(4) point(5) point(7) point(1) point(3)
#define THIN_EDGE_STRIP2(point) point(3) point(2) point(7) point(6) point(4) point(2) point(0)
#define POINT(no) pcPrimPoint(v[no].x, v[no].y, v[no].z, v[no].u, v[no].v, v[no].col);

/* margin: the edge's width, 0 to 0.5 of the board; rgba1: the color of the end where the z axis points (the texture's top), rgba2: of the
   other end. A corner that cannot be drawn is left out here, and the strip goes on with the next. */
// PC 0x0045f740
void EnemyEffectDrawBoardThinEdge2(float *center, float *rot, float w, float h, float margin, EnemyTexParameter *tex, u32 rgba1, u32 rgba2)
{
    float *pos, *dir, *dirv, *rotv, (*vtx)[4];
    pcVertex v[8];
    int off[8];                             /* 1: cannot be drawn */
    u32 rgb01, rgb02;
    float m2;
    void *texture, *clut;

    off[0] = off[1] = off[2] = off[3] = off[4] = off[5] = off[6] = off[7] = 0;

    /* the corners in the room, then the inner points */
    pos = EnemyScratchAllocate(12);
    dir = pos + 4;
    dirv = pos + 8;
    rotv = pos + 12;
    vtx = (float (*)[4])(pos + 16);
    EnemyQuatToVectorZ(dir, rot);
    sgQuatMul(rotv, rot, (float *)en_quat_rot_y_270);
    EnemyQuatToVectorZ(dirv, rotv);
    sgVector3Scale(dir, dir, h);
    sgVector3Scale(dirv, dirv, w);
    sgVector3Add(pos, center, dir);
    sgVector3Add(vtx[0], pos, dirv);
    sgVector3Sub(vtx[1], pos, dirv);
    sgVector3Sub(pos, center, dir);
    sgVector3Add(vtx[2], pos, dirv);
    sgVector3Sub(vtx[3], pos, dirv);
    m2 = 1.0f - 2.0f * margin;
    sgVector3Scale(dir, dir, m2);
    sgVector3Scale(dirv, dirv, m2);
    sgVector3Add(pos, center, dir);
    sgVector3Add(vtx[4], pos, dirv);
    sgVector3Sub(vtx[5], pos, dirv);
    sgVector3Sub(pos, center, dir);
    sgVector3Add(vtx[6], pos, dirv);
    sgVector3Sub(vtx[7], pos, dirv);

    /* on the screen; the corners fully transparent */
    rgb01 = rgba1 & 0xffffff;
    rgb02 = rgba2 & 0xffffff;
    m2 = 1.0f - margin;
    if (EnemyPacketSpkSetData(vtx[0], rgb01, tex, 0, &v[0])) off[0] = 1;
    if (EnemyPacketSpkSetData(vtx[1], rgb01, tex, 1, &v[1])) off[1] = 1;
    if (EnemyPacketSpkSetData(vtx[2], rgb02, tex, 3, &v[2])) off[2] = 1;
    if (EnemyPacketSpkSetData(vtx[3], rgb02, tex, 2, &v[3])) off[3] = 1;
    if (EnemyPacketSpkSetDataByST(vtx[4], rgba1, tex, margin, margin, &v[4])) off[4] = 1;
    if (EnemyPacketSpkSetDataByST(vtx[5], rgba1, tex, m2, margin, &v[5])) off[5] = 1;
    if (EnemyPacketSpkSetDataByST(vtx[6], rgba2, tex, margin, m2, &v[6])) off[6] = 1;
    if (EnemyPacketSpkSetDataByST(vtx[7], rgba2, tex, m2, m2, &v[7])) off[7] = 1;

    EnemyTexLoad(tex->texid);
    texture = EnemyTexPcTexture(tex->texid);
    clut = EnemyTexPcClutTexture(tex->texid);
#define POINT_W(no) if (!off[no]) { pcPrimSetW(v[no].w); POINT(no) }
    pcPrimClear();
    THIN_EDGE_STRIP1(POINT_W)
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 2, D3DTSS_COLOROP, D3DTOP_DISABLE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 2, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 3, D3DTSS_COLOROP, D3DTOP_DISABLE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 3, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    pcPrimNoZWrite = 0;
    pcPrimDraw(ALPHA_MIX, EFFECT_PRIM_SHADED, TEST_NEAR_PASS2, 0, texture, 1.0f, 1.0f, clut, PC_Z_OF_POINTS, 1, PC_SPACE_PS2_W);
    pcPrimNoZWrite = 0;
    pcPrimClear();
    THIN_EDGE_STRIP2(POINT_W)
    pcPrimSetW(-1.0f);
    pcPrimNoZWrite = 0;
    pcPrimDraw(ALPHA_MIX, EFFECT_PRIM_SHADED, TEST_NEAR_PASS2, 0, texture, 1.0f, 1.0f, clut, PC_Z_OF_POINTS, 1, PC_SPACE_PS2_W);
    pcPrimNoZWrite = 0;
    EnemyScratchFree(12);
}

/* the same, but slanting: each of the two sides is shortened at one end by left_gap and at the other by right_gap of the height, crosswise */
// PC 0x00460010
void EnemyEffectDrawParallelogramThinEdge(float *center, float *rot, float w, float h, float left_gap, float right_gap, float margin,
                                          EnemyTexParameter *tex, u32 rgba)
{
    float *pos, *dir, *dirv, *vec, *rotv, (*vtx)[4];
    pcVertex v[8];
    u32 rgb0;
    float lg, rg, m2;
    void *texture, *clut;

    pos = EnemyScratchAllocate(13);
    dir = pos + 4;
    dirv = pos + 8;
    vec = pos + 12;
    rotv = pos + 16;
    vtx = (float (*)[4])(pos + 20);
    EnemyQuatToVectorZ(dir, rot);
    sgQuatMul(rotv, rot, (float *)en_quat_rot_y_270);
    EnemyQuatToVectorZ(dirv, rotv);
    sgVector3Scale(dir, dir, h);
    sgVector3Scale(dirv, dirv, w);
    lg = 1.0f - 2.0f * left_gap;
    rg = 1.0f - 2.0f * right_gap;

    /* the corners in the room, then the inner points */
    sgVector3Add(pos, center, dirv);
    sgVector3Scale(vec, dir, lg);
    sgVector3Add(vtx[0], pos, vec);
    sgVector3Scale(vec, dir, rg);
    sgVector3Sub(vtx[2], pos, vec);
    sgVector3Sub(pos, center, dirv);
    sgVector3Scale(vec, dir, rg);
    sgVector3Add(vtx[1], pos, vec);
    sgVector3Scale(vec, dir, lg);
    sgVector3Sub(vtx[3], pos, vec);
    m2 = 2.0f * margin;
    lg -= m2;
    rg -= m2;
    m2 = 1.0f - m2;
    sgVector3Scale(dirv, dirv, m2);
    sgVector3Add(pos, center, dirv);
    sgVector3Scale(vec, dir, lg);
    sgVector3Add(vtx[4], pos, vec);
    sgVector3Scale(vec, dir, rg);
    sgVector3Sub(vtx[6], pos, vec);
    sgVector3Sub(pos, center, dirv);
    sgVector3Scale(vec, dir, rg);
    sgVector3Add(vtx[5], pos, vec);
    sgVector3Scale(vec, dir, lg);
    sgVector3Sub(vtx[7], pos, vec);

    /* on the screen; the corners fully transparent */
    rgb0 = rgba & 0xffffff;
    m2 = 1.0f - margin;
    lg = left_gap + margin;
    rg = right_gap + margin;
    if (EnemyPacketSpkSetDataByST(vtx[0], rgb0, tex, 0.0f, left_gap, &v[0])) goto end;
    if (EnemyPacketSpkSetDataByST(vtx[1], rgb0, tex, 1.0f, right_gap, &v[1])) goto end;
    if (EnemyPacketSpkSetDataByST(vtx[2], rgb0, tex, 0.0f, 1.0f - right_gap, &v[2])) goto end;
    if (EnemyPacketSpkSetDataByST(vtx[3], rgb0, tex, 1.0f, 1.0f - left_gap, &v[3])) goto end;
    if (EnemyPacketSpkSetDataByST(vtx[4], rgba, tex, margin, lg, &v[4])) goto end;
    if (EnemyPacketSpkSetDataByST(vtx[5], rgba, tex, m2, rg, &v[5])) goto end;
    if (EnemyPacketSpkSetDataByST(vtx[6], rgba, tex, margin, 1.0f - rg, &v[6])) goto end;
    if (EnemyPacketSpkSetDataByST(vtx[7], rgba, tex, m2, 1.0f - lg, &v[7])) goto end;
    EnemyTexLoad(tex->texid);
    texture = EnemyTexPcTexture(tex->texid);
    clut = EnemyTexPcClutTexture(tex->texid);
    pcPrimClear();
    THIN_EDGE_STRIP1(POINT)
    pcPrimNoZWrite = 1;
    pcPrimDraw(ALPHA_MIX, EFFECT_PRIM_SHADED, TEST_NEAR_PASS2, 0, texture, 1.0f, 1.0f, clut, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
    pcPrimNoZWrite = 0;
    pcPrimClear();
    THIN_EDGE_STRIP2(POINT)
    pcPrimNoZWrite = 1;
    pcPrimDraw(ALPHA_MIX, EFFECT_PRIM_SHADED, TEST_NEAR_PASS2, 0, texture, 1.0f, 1.0f, clut, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
    pcPrimNoZWrite = 0;
end:
    EnemyScratchFree(13);
}

/* ---------------------------------------------------------------- what faces the camera; sotenvid is not used on the PC */

/* a point of the picture, 0 to 1 in each direction, as a position in its texture */
#define TEX_S(tex, s) (((tex)->st[1].S - (tex)->st[0].S) * (s) + (tex)->st[0].S)
#define TEX_T(tex, t) (((tex)->st[1].T - (tex)->st[0].T) * (t) + (tex)->st[0].T)

/* Seen from above or below it gets flatter. The texture lies on it mirrored, its left edge at the top. Only the sparks (en_particle.c) are drawn with
   this, and because of TEST_NONE also where something stands before them. */
// PC 0x004607d0
void EnemyEffectDrawBillboard(float *center, float w, float h, EnemyTexParameter *tex, u32 rgba, int sotenvid)
{
    float (*vtx)[4], *vec;
    float x, y, z;
    void *texture, *clut;

    vtx = EnemyScratchAllocate(6);
    vec = vtx[5];
    sgVector3Sub(vec, center, EnemyCameraPos());
    sgVector3Normalize(vec, vec);
    h *= sgMathSqrtF(1.0f - vec[1] * vec[1]);
    EnemyPacketClipReset();
    if (EnemyPacketRotTransPersAndClipBillboard(vtx, center, w, h)) goto end;
    if (EnemyPacketClipCheck()) goto end;
    pcPrimClear();
    EnemyTexLoad(tex->texid);
    texture = EnemyTexPcTexture(tex->texid);
    clut = EnemyTexPcClutTexture(tex->texid);
    if (texture) d3dSetTexture(d3d_device, 0, texture);
    if (clut) d3dSetTexture(d3d_device, 0, clut);
    x = vtx[1][0] - 2048.0f + sfSysEnvDrawBufferWidth() / 2;
    y = vtx[1][1] - 2048.0f + sfSysEnvDrawBufferHeight() / 2;
    z = vtx[1][2];
    pcPrimPoint(x, y, z,
                TEX_S(tex, 0.0f), TEX_T(tex, 0.0f), rgba);
    x = vtx[2][0] - 2048.0f + sfSysEnvDrawBufferWidth() / 2;
    y = vtx[2][1] - 2048.0f + sfSysEnvDrawBufferHeight() / 2;
    z = vtx[2][2];
    pcPrimPoint(x, y, z,
                TEX_S(tex, 0.0f), TEX_T(tex, 1.0f), rgba);
    x = vtx[4][0] - 2048.0f + sfSysEnvDrawBufferWidth() / 2;
    y = vtx[4][1] - 2048.0f + sfSysEnvDrawBufferHeight() / 2;
    z = vtx[4][2];
    pcPrimPoint(x, y, z,
                TEX_S(tex, 1.0f), TEX_T(tex, 0.0f), rgba);
    x = vtx[3][0] - 2048.0f + sfSysEnvDrawBufferWidth() / 2;
    y = vtx[3][1] - 2048.0f + sfSysEnvDrawBufferHeight() / 2;
    z = vtx[3][2];
    pcPrimPoint(x, y, z,
                TEX_S(tex, 1.0f), TEX_T(tex, 1.0f), rgba);
    pcPrimDraw(ALPHA_MIX, EFFECT_PRIM, TEST_NONE, 1, texture, 1.0f, 1.0f, NULL, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
end:
    EnemyScratchFree(6);
}

/* A strip through `div` points, w wide to each side of them, level on the screen unless the camera is tilted; added to the picture. Flames and
   torches are drawn so. */
// PC 0x00460b20
void EnemyEffectDrawBlinds(float (*center)[4], float w, int div, EnemyTexParameter *tex, u32 rgba, int sotenvid)
{
    float (*vtx)[4], (*tvtx)[4];
    int i;
    float x, y, z, t;
    void *texture, *clut;

    if (div <= 1) return;
    vtx = EnemyScratchAllocate(div * 3);
    EnemyPacketClipReset();
    tvtx = vtx;
    for (i = 0; i < div; i++) {
        if (EnemyPacketRotTransPersAndClipHorizontalLine(tvtx, center[i], w)) goto end;
        tvtx += 3;
    }
    if (EnemyPacketClipCheck()) goto end;
    pcPrimClear();
    EnemyTexLoad(tex->texid);
    texture = EnemyTexPcTexture(tex->texid);
    clut = EnemyTexPcClutTexture(tex->texid);
    if (texture) d3dSetTexture(d3d_device, 0, texture);
    if (clut) d3dSetTexture(d3d_device, 0, clut);
    tvtx = vtx;
    for (i = 0; i < div; i++, tvtx += 3) {
        x = tvtx[1][0] - 2048.0f + sfSysEnvDrawBufferWidth() / 2;
        y = tvtx[1][1] - 2048.0f + sfSysEnvDrawBufferHeight() / 2;
        z = tvtx[1][2];
        t = (tex->st[1].T - tex->st[0].T) * i / (div - 1) + tex->st[0].T;
        pcPrimPoint(x, y, z,
                    TEX_S(tex, 0.0f), t, rgba);
        x = tvtx[2][0] - 2048.0f + sfSysEnvDrawBufferWidth() / 2;
        y = tvtx[2][1] - 2048.0f + sfSysEnvDrawBufferHeight() / 2;
        z = tvtx[2][2];
        t = (tex->st[1].T - tex->st[0].T) * i / (div - 1) + tex->st[0].T;
        pcPrimPoint(x, y, z,
                    TEX_S(tex, 1.0f), t, rgba);
    }
    pcPrimNoZWrite = 1;
    pcPrimDraw(ALPHA_ADD, EFFECT_PRIM, TEST_NEAR_PASS2, 1, texture, 1.0f, 1.0f, NULL, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
    pcPrimNoZWrite = 0;
end:
    EnemyScratchFree(div * 3);
}

/* ---------------------------------------------------------------- strings, from pos1 to pos2 */

/* dir: an EN_STRING_... for the end at pos2; alpha: 0 to 1 */
// PC 0x00460d90
void EnemyEffectDrawString(float *pos1, float *pos2, float width, int dir, float alpha, EnemyTexParameter *tex)
{
    float (*tpos)[4], *vec;
    u32 color;
    pcVertex v[4];
    void *texture, *clut;

    if (alpha <= 0.0f) return;
    color = ftoi(alpha * 128.0f) << 24 | 0x808080;
    tpos = EnemyScratchAllocate(5);
    vec = tpos[4];
    sgVectorCopy(tpos[0], pos1);
    sgVectorCopy(tpos[1], pos1);
    tpos[0][1] -= width;
    tpos[1][1] += width;

    /* vec: from pos2 to one edge */
    sgVector3Sub(vec, pos1, pos2);
    switch (dir & EN_STRING_DIR) {
    case EN_STRING_FLAT:
        sgQuatMulVector(vec, (float *)en_quat_rot_y_90, vec);
        /* fall through */
    case EN_STRING_ALONG:
        vec[1] = 0.0f;
        sgVector3Scale(vec, vec, sgMathDivSqrtF(width, sgVector3Dot(vec, vec)));
        break;
    case EN_STRING_UPRIGHT:
        sgVectorSet(vec, 0.0f, 0.0f, 0.0f, 0.0f);
        vec[1] = width;
        break;
    }
    if (dir < EN_STRING_TWISTED) {
        sgVector3Sub(tpos[2], pos2, vec);
        sgVector3Add(tpos[3], pos2, vec);
    } else {
        sgVector3Add(tpos[2], pos2, vec);
        sgVector3Sub(tpos[3], pos2, vec);
    }

    pcPrimClear();
    if (EnemyPacketSpkSetData(tpos[0], color, tex, 0, &v[0])) goto end;
    if (EnemyPacketSpkSetData(tpos[1], color, tex, 3, &v[3])) goto end;
    if (EnemyPacketSpkSetData(tpos[2], color, tex, 1, &v[1])) goto end;
    if (EnemyPacketSpkSetData(tpos[3], color, tex, 2, &v[2])) goto end;
    EnemyTexLoad(tex->texid);
    texture = EnemyTexPcTexture(tex->texid);
    clut = EnemyTexPcClutTexture(tex->texid);
    pcPrimSetW(1.0f);
    pcPrimQuad(&v[0], &v[1], &v[2], &v[3]);
    pcPrimSetW(-1.0f);
    pcPrimDraw(ALPHA_MIX, EFFECT_PRIM, TEST_NEAR_ALPHA, 0, texture, 1.0f, 1.0f, clut, PC_Z_OF_POINTS, 1, PC_SPACE_PS2_W);
end:
    EnemyScratchFree(5);
}

/* A string that has snapped in the middle: snap_rate, 0 to 1, is how much of it is gone. The rest as in EnemyEffectDrawString. */
// PC 0x004610a0
void EnemyEffectDrawSnappedString(float *pos1, float *pos2, float width, int dir, float snap_rate, float alpha, EnemyTexParameter *tex)
{
    float (*tpos)[4], *vec;
    u32 color;
    pcVertex v[8];
    void *texture, *clut;

    if (alpha <= 0.0f) return;
    color = ftoi(alpha * 128.0f) << 24 | 0x808080;
    tpos = EnemyScratchAllocate(5);
    vec = tpos[4];
    sgVectorCopy(tpos[0], pos1);
    sgVectorCopy(tpos[1], pos1);
    tpos[0][1] -= width;
    tpos[1][1] += width;
    sgVector3Sub(vec, pos1, pos2);
    switch (dir & EN_STRING_DIR) {
    case EN_STRING_FLAT:
        sgQuatMulVector(vec, (float *)en_quat_rot_y_90, vec);
        /* fall through */
    case EN_STRING_ALONG:
        vec[1] = 0.0f;
        sgVector3Scale(vec, vec, sgMathDivSqrtF(width, sgVector3Dot(vec, vec)));
        break;
    case EN_STRING_UPRIGHT:
        sgVectorSet(vec, 0.0f, 0.0f, 0.0f, 0.0f);
        vec[1] = width;
        break;
    }
    if (dir < EN_STRING_TWISTED) {
        sgVector3Sub(tpos[2], pos2, vec);
        sgVector3Add(tpos[3], pos2, vec);
    } else {
        sgVector3Add(tpos[2], pos2, vec);
        sgVector3Sub(tpos[3], pos2, vec);
    }

    if (EnemyPacketSpkSetData(tpos[0], color, tex, 0, &v[0])) goto end;
    if (EnemyPacketSpkSetData(tpos[1], color, tex, 3, &v[1])) goto end;
    snap_rate = 0.5f - 0.5f * snap_rate;                    /* now: how far the first piece reaches */
    sgVector3Lerp(vec, tpos[0], tpos[2], snap_rate);
    if (EnemyPacketSpkSetDataByST(vec, color, tex, 0.5f, 0.0f, &v[2])) goto end;
    sgVector3Lerp(vec, tpos[1], tpos[3], snap_rate);
    if (EnemyPacketSpkSetDataByST(vec, color, tex, 0.5f, 1.0f, &v[3])) goto end;
    snap_rate = 1.0f - snap_rate;                           /* and where the second one begins */
    sgVector3Lerp(vec, tpos[0], tpos[2], snap_rate);
    if (EnemyPacketSpkSetDataByST(vec, color, tex, 0.5f, 0.0f, &v[4])) goto end;
    sgVector3Lerp(vec, tpos[1], tpos[3], snap_rate);
    if (EnemyPacketSpkSetDataByST(vec, color, tex, 0.5f, 1.0f, &v[5])) goto end;
    if (EnemyPacketSpkSetData(tpos[2], color, tex, 1, &v[6])) goto end;
    if (EnemyPacketSpkSetData(tpos[3], color, tex, 2, &v[7])) goto end;

    EnemyTexLoad(tex->texid);
    texture = EnemyTexPcTexture(tex->texid);
    clut = EnemyTexPcClutTexture(tex->texid);
    pcPrimClear();
    pcPrimSetW(1.0f);
    pcPrimQuad(&v[0], &v[2], &v[3], &v[1]);
    pcPrimQuad(&v[4], &v[6], &v[7], &v[5]);
    pcPrimSetW(-1.0f);
    pcPrimDraw(ALPHA_MIX, EFFECT_PRIM, TEST_NEAR_ALPHA, 0, texture, 1.0f, 1.0f, clut, PC_Z_OF_POINTS, 1, PC_SPACE_PS2_W);
end:
    EnemyScratchFree(5);
}

/* ---------------------------------------------------------------- a texture on a net of points, which can bend. Only the stains that ghosts leave on
   walls (ghost/en_ghoststain.c) are drawn with these */

#define DRAW_POINT(p) {                     /* the variables are the function's */ \
    u = (p)->u; v = (p)->v; \
    px = (p)->x - 2048.0f + sfSysEnvDrawBufferWidth() / 2; \
    py = (p)->y - 2048.0f + sfSysEnvDrawBufferHeight() / 2; \
    pz = (p)->z; pcPrimPoint(px, py, pz, u, v, color); \
}

/* pvtx: width_div points for each of the net's height_div lines; sheet: how many textures (tex) are drawn over each other, each with its
   own alpha, 0 to 255. The first and last point of the lines between are drawn twice, so that one strip can go from line to line */
// PC 0x004614c0
static void draw_divide_texture(float (*pvtx)[4], int width_div, int height_div, EnemyTexParameter *tex, float *alpha, int sheet)
{
    int x, y, i;
    u32 color;
    EnemyPacketPoint *buf, *pbu, *pbub;     /* the points on the screen; this line's and the one's before */

    float (*pvt)[4];
    float s, t, f, u, v, px, py, pz;
    void *texture, *clut;

    EnemyTexLoad(tex->texid);
    texture = EnemyTexPcTexture(tex->texid);
    clut = EnemyTexPcClutTexture(tex->texid);
    if (texture) d3dSetTexture(d3d_device, 0, texture);
    if (clut) d3dSetTexture(d3d_device, 0, clut);

    /* the first texture; its points are kept in buf */
    buf = sgMalloc(0, width_div * height_div * sizeof(EnemyPacketPoint));
    f = sgMathClampF(alpha[0], 0.0f, 255.0f);
    color = ftoi(f) << 24 | 0x808080;
    EnemyPacketClipReset();
    pcPrimClear();
    pbub = buf;
    pbu = buf;
    pvt = pvtx;
    for (y = 0; y < height_div; y++) {
        t = y * (1.0f / (height_div - 1));
        for (x = 0; x < width_div; x++) {
            s = x * (1.0f / (width_div - 1));
            if (y > 0) {
                DRAW_POINT(pbub)
                if (x == 0 && y > 1) DRAW_POINT(pbub)
                pbub++;
                if (EnemyPacketSpkMakeDataByST(0, *pvt, color, tex, s, t, pbu)) goto discard;
                if (x == width_div - 1 && y < height_div - 1) DRAW_POINT(pbu)
            } else {
                if (EnemyPacketSpkMakeDataOnlyByST(pbu, *pvt, color, tex, s, t)) goto discard;
            }
            pvt++;
            pbu++;
        }
    }
    if (EnemyPacketClipCheck()) goto discard;
    pcPrimNoZWrite = 1;
    pcPrimDraw(ALPHA_MIX, EFFECT_PRIM, TEST_NEAR_PASS2, 1, texture, 1.0f, 1.0f, NULL, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
    pcPrimNoZWrite = 0;

    /* The others, on the same points. BUG (original): u and v are not worked out again, so each shows the first one's part of its texture. The four
       of a ghost's stain are different parts of one texture (EnemyTexGhostStainParameterSet, 8 to 11): only the first is seen, four times over. */
    for (i = 1; i < sheet; i++) {
        float a;                            /* MATCH: not f */

        tex++;
        a = sgMathClampF(alpha[i], 0.0f, 255.0f);
        color = ftoi(a) << 24 | 0x808080;
        EnemyTexLoad(tex->texid);
        texture = EnemyTexPcTexture(tex->texid);
        clut = EnemyTexPcClutTexture(tex->texid);
        if (texture) d3dSetTexture(d3d_device, 0, texture);
        if (clut) d3dSetTexture(d3d_device, 0, clut);
        pcPrimClear();
        pbub = buf;
        pbu = buf;
        for (y = 0; y < height_div; y++) {
            for (x = 0; x < width_div; x++) {
                if (y > 0) {
                    DRAW_POINT(pbub)
                    if (x == 0 && y > 1) DRAW_POINT(pbub)
                    pbub++;
                    DRAW_POINT(pbu)
                    if (x == width_div - 1 && y < height_div - 1) DRAW_POINT(pbu)
                }
                pbu++;
            }
        }
        pcPrimNoZWrite = 1;
        pcPrimDraw(ALPHA_MIX, EFFECT_PRIM, TEST_NEAR_PASS2, 1, texture, 1.0f, 1.0f, NULL, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
        pcPrimNoZWrite = 0;
    }
    goto end;

discard:
    EnemyPacketWorkDiscard();
    pcPrimClear();
end:
    sgFree(0, buf);
}

/* These three lay a net around center: on a flat wall, on one that curves about an upright axis through c_center (the round rooms of the water
   prison), or about an axis along c_dir. The last is never called: EnemyGetDrumCenterPos finds no such wall. normal: the wall's at center; width,
   height: where the net's width_div columns and height_div lines are, seen from center.
   MATCH: sgVector3Neg(v, v), not `v[0] = -v[0]` and so on (docs/evidence.md). */

// PC 0x00461c00
void EnemyEffectDrawTexture(float *center, float *normal, float *width, float *height, int width_div, int height_div, float *alpha,
                            EnemyTexParameter *tex, int sheet)
{
    float *cpos, *pos, *vec, *vertical, *horizontal, (*pvtx)[4], (*pvt)[4];
    int x, y;

    cpos = EnemyScratchAllocate(5);
    pos = cpos + 4;
    vec = cpos + 8;
    vertical = cpos + 12;
    horizontal = cpos + 16;
    pvtx = sgMalloc(0, width_div * height_div * sizeof(sgVec4));
    if (gamew.stage == GAME_STAGE_PAST_HOME && gamew.scene == 8) sgVector3Scale(vec, normal, 12.0f);    /* before the wall: 6 cm there, else 4 */
    else sgVector3Scale(vec, normal, 8.0f);
    sgVector3Add(cpos, center, vec);
    EnemyCalcVerticalVector(vertical, normal);
    EnemyCalcVerticalHorizontalVector(horizontal, normal);
    sgVector3Neg(vertical, vertical);
    sgVector3Neg(horizontal, horizontal);
    pvt = pvtx;
    for (y = 0; y < height_div; y++) {
        sgVector3Scale(pos, vertical, height[y]);
        sgVector3Add(pos, cpos, pos);
        for (x = 0; x < width_div; x++) {
            sgVector3Scale(vec, horizontal, width[x]);
            sgVector3Add(*pvt, pos, vec);
            pvt++;
        }
    }
    draw_divide_texture(pvtx, width_div, height_div, tex, alpha, sheet);
    sgFree(0, pvtx);
    EnemyScratchFree(5);
}

// PC 0x00461f50
void EnemyEffectDrawTextureOnCylinder(float *center, float *normal, float *c_center, float *width, float *height, int width_div,
                                      int height_div, float *alpha, EnemyTexParameter *tex, int sheet)
{
    float *cpos, *pos, *tpos, *vec, *vertical, *horizontal, (*pvtx)[4], (*pvt)[4];
    int x, y;

    cpos = EnemyScratchAllocate(6);
    pos = cpos + 4;
    tpos = cpos + 8;
    vec = cpos + 12;
    vertical = cpos + 16;
    horizontal = cpos + 20;
    pvtx = sgMalloc(0, width_div * height_div * sizeof(sgVec4));
    sgVector3Scale(vec, normal, 14.0f);
    sgVector3Add(cpos, center, vec);
    EnemyCalcVerticalVector(vertical, normal);
    EnemyCalcVerticalHorizontalVector(horizontal, normal);
    sgVector3Neg(vertical, vertical);
    sgVector3Neg(horizontal, horizontal);
    pvt = pvtx;
    for (y = 0; y < height_div; y++) {
        sgVector3Scale(vec, vertical, height[y]);
        sgVector3Add(pos, cpos, vec);
        for (x = 0; x < width_div; x++) {
            sgVector3Scale(vec, horizontal, width[x]);
            sgVector3Add(tpos, pos, vec);
            EnemyCalcCylinderCurvePoint(*pvt, vec, tpos, center, c_center);
            pvt++;
        }
    }
    draw_divide_texture(pvtx, width_div, height_div, tex, alpha, sheet);
    sgFree(0, pvtx);
    EnemyScratchFree(6);
}

// PC 0x00462170
void EnemyEffectDrawTextureOnDrum(float *center, float *normal, float *c_center, float *c_dir, float *width, float *height, int width_div,
                                  int height_div, float *alpha, EnemyTexParameter *tex, int sheet)
{
    float *cpos, *pos, *tpos, *vec, *vertical, *horizontal, (*pvtx)[4], (*pvt)[4];
    int x, y;

    cpos = EnemyScratchAllocate(6);
    pos = cpos + 4;
    tpos = cpos + 8;
    vec = cpos + 12;
    vertical = cpos + 16;
    horizontal = cpos + 20;
    pvtx = sgMalloc(0, width_div * height_div * sizeof(sgVec4));
    sgVector3Scale(vec, normal, 10.0f);
    sgVector3Add(cpos, center, vec);
    EnemyCalcVerticalVector(vertical, normal);
    EnemyCalcVerticalHorizontalVector(horizontal, normal);
    sgVector3Neg(vertical, vertical);
    sgVector3Neg(horizontal, horizontal);
    pvt = pvtx;
    for (y = 0; y < height_div; y++) {
        sgVector3Scale(vec, vertical, height[y]);
        sgVector3Add(pos, cpos, vec);
        for (x = 0; x < width_div; x++) {
            sgVector3Scale(vec, horizontal, width[x]);
            sgVector3Add(tpos, pos, vec);
            EnemyCalcDrumCurvePoint(*pvt, vec, tpos, center, c_center, c_dir);
            pvt++;
        }
    }
    draw_divide_texture(pvtx, width_div, height_div, tex, alpha, sheet);
    sgFree(0, pvtx);
    EnemyScratchFree(6);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
