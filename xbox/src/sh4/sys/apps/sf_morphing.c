/* sh4/sys/apps/sf_morphing.c: draws one picture turning into another. A picture is drawn through a net of triangles. There are two sets of corner
   points, src and dst, and the same triangles join the points of both; while the change runs, every point moves from its place in src to its place
   in dst. The points are given in parts of the picture, 0 to 1.

   There are two ways to use it. sfMorphUpdate and sfMorphDraw have two textures and fade the first out over the second: misc_option.c draws the
   moving background of the menus so, with the same texture twice. sfMorphFilter takes the screen itself as the picture and pulls it out of shape:
   the map and the memos when they close, in the second half of the game (misc_map_memo.c). */
#include "sys_apps.h"
#include "sg_math.h"
#include "pc_d3d.h"
#include "sys_env.h"
#include <string.h>

/* a color as the PS2 has it, red in the lowest byte; 128 is full */
static __inline u32 pcColor(u8 r, u8 g, u8 b, u8 a) { return (((((a << 8) | b) << 8) | g) << 8) | r; }

/* sfMorphFilter draws in the coordinates of the 640 x 480 screen; the positions it is given are for 512 x 448 */
#define SCALE_X (640.0f / 512.0f)
#define SCALE_Y (480.0f / 448.0f)

#define MORPH_PRIM    (PRIM_UV | PRIM_BLEND | PRIM_TEXTURE | PRIM_GOURAUD | PRIM_TRIANGLE)
#define CAPTURE_ALPHA ALPHA_COPY_80         /* the PS2's register ALPHA: the color times FIX, which is 0x80, all of it. So it covers what was there */

/* The usual rate_func: returns 0 to 1, evenly over the time. */
// XBOX 0x00150870 PC 0x00552c70
static float linear_rate(int cur_time, int max_time)
{
    float t = 1.0f;
    if (cur_time <= 0) return 0.0f;
    if (cur_time >= max_time) return t;
    if (max_time) t = (float)cur_time / (float)max_time;
    return t;
}

/* 1 frame, the picture's own colors, not transparent. The caller sets points, triangles, places and textures. */
// XBOX 0x001508c0 PC 0x00552cb0
void sfMorphConstruct(sfMorph *m)
{
    if (!m) return;
    memset(m, 0, sizeof(*m));
    m->morphing_timer = 1;
    m->timer = 0;
    m->rate_func = linear_rate;
    m->scale = 1.0f;
    m->rot = 0.0f;
    m->r = m->g = m->b = 128;
    m->base_alpha = 128;
}

// XBOX 0x00150920 PC 0x00552d10
void sfMorphSetSrcVertices(sfMorph *m, float (*src)[4], unsigned int v_num) { if (m && src) { m->src.v = src; m->src.vertex_num = v_num; } }
// XBOX 0x00150940 PC 0x00552d30
void sfMorphSetDstVertices(sfMorph *m, float (*dst)[4], unsigned int v_num) { if (m && dst) { m->dst.v = dst; m->dst.vertex_num = v_num; } }
// XBOX 0x00150960 PC 0x00552d50
void sfMorphSetIndices(sfMorph *m, unsigned int *index, unsigned int i_num) { if (m) { m->index = index; m->index_num = i_num; } }

// XBOX 0x00150980 PC 0x00552d70
void sfMorphSetXYWH(sfMorph *m, int kind, float x, float y, float w, float h)
{
    sfMorphImage *mimg;

    if (!m) return;
    switch (kind) {
    case SF_MORPH_SRC: mimg = &m->src; break;
    case SF_MORPH_DST: mimg = &m->dst; break;
    }
    mimg->x = x;
    mimg->y = y;
    mimg->w = w;
    mimg->h = h;
}

// XBOX 0x001509d0 PC 0x00552db0
void sfMorphSetOffsetXY(sfMorph *m, int kind, float x, float y)
{
    sfMorphImage *mimg;

    if (!m) return;
    switch (kind) {
    case SF_MORPH_SRC: mimg = &m->src; break;
    case SF_MORPH_DST: mimg = &m->dst; break;
    }
    mimg->ofs_x = x;
    mimg->ofs_y = y;
}

// XBOX 0x00150a10 PC 0x00552df0
void sfMorphSetUV(sfMorph *m, int kind, float u0, float v0, float u1, float v1)
{
    sfMorphImage *mimg;

    if (!m) return;
    switch (kind) {
    case SF_MORPH_SRC: mimg = &m->src; break;
    case SF_MORPH_DST: mimg = &m->dst; break;
    }
    mimg->u0 = u0;
    mimg->v0 = v0;
    mimg->u1 = u1;
    mimg->v1 = v1;
}

// XBOX 0x00150a60 PC 0x00552e30
void sfMorphSetTex(sfMorph *m, int kind, sgTexData *tex)
{
    sfMorphImage *mimg;

    if (!m || !tex) return;
    switch (kind) {
    case SF_MORPH_SRC: mimg = &m->src; break;
    case SF_MORPH_DST: mimg = &m->dst; break;
    }
    mimg->tex = tex;
}

// XBOX 0x00150a90 PC 0x00552e60
void sfMorphSetClut(sfMorph *m, int kind, unsigned int cbp, unsigned int c_ofs)
{
    sfMorphImage *mimg;

    if (!m) return;
    switch (kind) {
    case SF_MORPH_SRC: mimg = &m->src; break;
    case SF_MORPH_DST: mimg = &m->dst; break;
    }
    mimg->cbp = cbp;
    mimg->c_ofs = c_ofs;
}

// XBOX 0x00150ad0 PC 0x00552ea0
void sfMorphSetMorphTime(sfMorph *m, unsigned int time) { if (m) m->morphing_timer = time; }
// XBOX 0x00150af0 PC 0x00552ec0
void sfMorphSetRateFunc(sfMorph *m, float (*func)(int, int)) { if (m) m->rate_func = func; }
// XBOX 0x00150b10 PC 0x00552ee0
void sfMorphSetColor(sfMorph *m, unsigned char r, unsigned char g, unsigned char b) { if (m) { m->r = r; m->g = g; m->b = b; } }
// XBOX 0x00150b40 PC 0x00552f10
void sfMorphSetAlpha(sfMorph *m, unsigned char alpha) { if (m) m->base_alpha = alpha; }

/* Goes on by a frame. Returns 1 when the change is complete, else 0. */
// XBOX 0x00150b60 PC 0x00552f30
int sfMorphUpdate(sfMorph *m)
{
    int rtv = 0;

    if (m && m->src.v && m->dst.v && m->rate_func) {
        if (m->timer < m->morphing_timer) m->timer++;
        if (m->timer == m->morphing_timer) rtv = 1;
    }
    return rtv;
}

// XBOX 0x00150bb0 PC 0x00552f80
void sfMorphTimerClear(sfMorph *m) { if (m) m->timer = 0; }

/* Draws one of the two pictures (src_dst: SF_MORPH_SRC or SF_MORPH_DST) through the net as it is at `rate`, 0 to 1. Place and size of the whole
   also change from src's to dst's. alpha: 128 is full.
   The start position goes through src_base_x and src_base_y, here and in MakePacket_capture_tex, as the PC program's order of instructions shows.
   The Xbox's bytes come out without that detour too. */
// XBOX 0x00150bd0 PC 0x00552fa0
static void MakePacket_tex(sfMorph *m, int src_dst, float rate, float alpha)
{
    unsigned int prim_num = m->index_num / 3;
    int i, j, index, tex_w, tex_h;

    float (*src_v)[4] = m->src.v;
    float (*dst_v)[4] = m->dst.v;
    sfMorphImage *img;
    unsigned char a;
    float src_base_x, dst_base_x, src_base_y, dst_base_y, base_x, base_y, base_w, base_h, base_alpha_ratio;
    u32 col;
    pcVertex v[3];

    src_base_x = m->src.x - m->src.ofs_x;
    dst_base_x = m->dst.x - m->dst.ofs_x;
    src_base_y = m->src.y - m->src.ofs_y;
    dst_base_y = m->dst.y - m->dst.ofs_y;
    src_base_x += (dst_base_x - src_base_x) * rate;
    src_base_y += (dst_base_y - src_base_y) * rate;
    base_x = src_base_x;
    base_y = src_base_y;
    base_w = m->src.w + (m->dst.w - m->src.w) * rate;
    base_h = m->src.h + (m->dst.h - m->src.h) * rate;
    base_alpha_ratio = m->base_alpha / 128.0f;

    switch (src_dst) {
    case SF_MORPH_SRC: img = &m->src; break;
    case SF_MORPH_DST: img = &m->dst; break;
    }
    alpha *= base_alpha_ratio;
    a = ftoi(alpha);

    pcTexGetSize(img->tex, &tex_w, &tex_h);
    pcTexSet(img->tex, 0);
    if (img->cbp) pcTexSetClut(img->cbp, 0, img->c_ofs);
    pcPrimClear();
    col = pcColor(m->r, m->g, m->b, a);
    if (sgMathAbsF(rate) < 1.0f / 65536) {      /* at the very beginning: the whole picture as one rectangle, without the net */
        pcPrimRect(base_x, base_y, base_x + base_w, base_y + base_h, img->u0, img->v0, img->u1, img->v1, col, col);
    } else {
        for (i = 0; i < prim_num; i++) {
            for (j = 0; j < 3; j++) {
                sgVec4 vec;
                float tu, tv;

                index = m->index[i * 3 + j];
                sgVector3Lerp(vec, src_v[index], dst_v[index], rate);
                tu = img->v[index][0];
                tv = img->v[index][1];
                tu = img->u0 + (img->u1 - img->u0) * tu;
                tv = img->v0 + (img->v1 - img->v0) * tv;
                v[j].x = base_x + (base_x + base_w - base_x) * vec[0];
                v[j].y = base_y + (base_y + base_h - base_y) * vec[1];
                v[j].z = PC_Z_SHAPES;
                v[j].u = tu;
                v[j].v = tv;
                v[j].col = col;
            }
            pcPrimTriangle(&v[0], &v[1], &v[2]);
        }
    }
    pcPrimDraw(ALPHA_MIX, MORPH_PRIM, TEST_ALL_ALPHA, 1, img->tex, (float)tex_w, (float)tex_h, 0, PC_Z_SHAPES, 1, PC_SPACE_PS2);
}

/* Draws dst, and src over it, which gets more and more transparent. If only one of them has a texture, it fades out or in alone. */
// XBOX 0x00150f60 PC 0x00553290
void sfMorphDraw(sfMorph *m)
{
    float rate, src_alpha, dst_alpha;

    if (!m || !m->index || !m->src.v || !m->dst.v) return;
    if (!m->src.tex && !m->dst.tex) return;
    rate = m->rate_func(m->timer, m->morphing_timer);
    if (m->src.tex && m->dst.tex) {
        src_alpha = (1.0f - rate) * 128.0f;
        dst_alpha = 128.0f;
    } else {
        src_alpha = (1.0f - rate) * 128.0f;
        dst_alpha = rate * 128.0f;
    }
    if (m->dst.tex) MakePacket_tex(m, SF_MORPH_DST, rate, dst_alpha);
    if (m->src.tex) MakePacket_tex(m, SF_MORPH_SRC, rate, src_alpha);
}

/* Copies the screen into a texture and returns it. sfMorphFilter does not need it; misc_map.c draws the texture itself. */
// XBOX 0x00151060 PC 0x00553380
IDirect3DTexture8 *sfMorphCapture(float *tex_w, float *tex_h) { return pcScreenCapture(tex_w, tex_h); }

/* The same with the screen as the picture: it is copied into a texture and drawn back over itself. The u and v that were set count as pixels of
   the draw buffer (sfSysEnvDrawBufferWidth and Height). alpha has no effect (CAPTURE_ALPHA). */
// XBOX 0x00151070 PC 0x00553390
static void MakePacket_capture_tex(sfMorph *m, int src_dst, float rate, float alpha)
{
    int i, j, index;
    unsigned int prim_num = m->index_num / 3;

    float (*src_v)[4] = m->src.v;
    float (*dst_v)[4] = m->dst.v;
    sfMorphImage *img;
    struct IDirect3DTexture8 *tex;
    float tex_w, tex_h;
    unsigned char a;
    float src_base_x, dst_base_x, src_base_y, dst_base_y, base_x, base_y, base_w, base_h, base_alpha_ratio;
    u32 col;
    pcVertex v[3];

    src_base_x = m->src.x - m->src.ofs_x;
    dst_base_x = m->dst.x - m->dst.ofs_x;
    src_base_y = m->src.y - m->src.ofs_y;
    dst_base_y = m->dst.y - m->dst.ofs_y;
    src_base_x += (dst_base_x - src_base_x) * rate;
    src_base_y += (dst_base_y - src_base_y) * rate;
    base_x = src_base_x;
    base_y = src_base_y;
    base_w = m->src.w + (m->dst.w - m->src.w) * rate;
    base_h = m->src.h + (m->dst.h - m->src.h) * rate;
    base_alpha_ratio = m->base_alpha / 128.0f;

    tex = pcScreenCapture(&tex_w, &tex_h);
    if (!tex) return;

    switch (src_dst) {
    case SF_MORPH_SRC: img = &m->src; break;
    case SF_MORPH_DST: img = &m->dst; break;
    }
    alpha *= base_alpha_ratio;
    a = ftoi(alpha);

    pcPrimClear();
    col = pcColor(m->r, m->g, m->b, a);
    if (sgMathAbsF(rate) < 1.0f / 65536) {      /* at the very beginning: the whole picture as one rectangle, without the net */
        pcPrimRect(base_x * SCALE_X, base_y * SCALE_Y, (base_x + base_w) * SCALE_X, (base_y + base_h) * SCALE_Y,
                   tex_w * img->u0 / sfSysEnvDrawBufferWidth(), tex_h * img->v0 / sfSysEnvDrawBufferHeight(),
                   tex_w * img->u1 / sfSysEnvDrawBufferWidth(), tex_h * img->v1 / sfSysEnvDrawBufferHeight(), col, col);
    } else {
        for (i = 0; i < prim_num; i++) {
            for (j = 0; j < 3; j++) {
                sgVec4 vec;
                float tu, tv;

                index = m->index[i * 3 + j];
                sgVector3Lerp(vec, src_v[index], dst_v[index], rate);
                tu = img->v[index][0];
                tv = img->v[index][1];
                tu = img->u0 + (img->u1 - img->u0) * tu;
                tv = img->v0 + (img->v1 - img->v0) * tv;
                v[j].x = (base_x + (base_x + base_w - base_x) * vec[0]) * SCALE_X;
                v[j].y = (base_y + (base_y + base_h - base_y) * vec[1]) * SCALE_Y;
                v[j].z = PC_Z_SHAPES;
                v[j].u = tu * tex_w / sfSysEnvDrawBufferWidth();
                v[j].v = tv * tex_h / sfSysEnvDrawBufferHeight();
                v[j].col = col;
            }
            pcPrimTriangle(&v[0], &v[1], &v[2]);
        }
    }
    pcPrimDraw(CAPTURE_ALPHA, MORPH_PRIM, TEST_ALL, 0, tex, 1.0f, 1.0f, 0, PC_Z_SHAPES, 1, PC_SPACE_640);
}

/* Goes on by a frame and draws the screen out of shape. Returns 1 when the change is complete, or if something is missing.
   Nothing fades here: the second drawing covers the first, but it copies the screen again and so begins with what the first has left. The screen is
   bent twice, until at the end the first has no effect any more. */
// XBOX 0x00151510 PC 0x00553740
int sfMorphFilter(sfMorph *m)
{
    int rtv;
    float rate, src_alpha, dst_alpha;

    if (!m || !m->index || !m->src.v || !m->dst.v) return 1;
    rtv = sfMorphUpdate(m);
    rate = m->rate_func(m->timer, m->morphing_timer);
    if (m->src.tex && m->dst.tex) {
        src_alpha = (1.0f - rate) * 128.0f;
        dst_alpha = 128.0f;
    } else {
        src_alpha = (1.0f - rate) * 128.0f;
        dst_alpha = rate * 128.0f;
    }
    MakePacket_capture_tex(m, SF_MORPH_DST, rate, dst_alpha);
    MakePacket_capture_tex(m, SF_MORPH_SRC, rate, src_alpha);
    return rtv;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
