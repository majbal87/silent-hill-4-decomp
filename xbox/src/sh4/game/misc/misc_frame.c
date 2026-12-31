/* sh4/game/misc/misc_frame.c: two things that menus draw: a frame (miscFrame...) and the cursor (miscCursor...).

   The frame is a rectangle of thin lines that leaves a trail when it moves. Only the text that explains an item has one (misc_iexplanation.c). A frame
   can also have a background (FRAME_LINE_WITH_BG), but nothing in the game asks for it.
   The cursor marks the chosen item in the item menu and in the item box: a corner at the top left and one at the bottom right, whose lines grow when
   the choice changes. There is only one, menu_cursor. miscCursorUpdate works it out, miscCursorDraw draws it.

   The PS2 version builds drawing packets here; this one draws with the pcPrim... functions instead, as the PC's does. The Draw...Ot and Make...
   functions kept their places, so they kept their names. */
#include "game_misc.h"
#include "pc_d3d.h"

#define CURSOR_ACT_TIME 4                       /* so many frames the cursor's lines grow */
#define PRIM_FLAT  (PRIM_SPRITE | PRIM_BLEND)                           /* rectangles of one color */
#define PRIM_TRAIL (PRIM_TRIANGLE | PRIM_BLEND | PRIM_GOURAUD)          /* triangles whose corners' colors blend into each other */

typedef struct { float x, y; } MiscVec2;
typedef struct { float x, y, w, h; } MiscRect;
typedef struct { MiscRect rect[4]; unsigned int col; } MiscCursorParam;
typedef struct {
    sf2dQuad c_line[4];                         /* 000 the four lines: left, top, right, bottom */
    MiscCursorParam param[2];                   /* 1e0 the lines of this frame and of the one before, for the trail */
    float cx, cy, w, h;                         /* 268 the middle and the size of what the cursor marks */
    unsigned int argb;                          /* 278 */
    int param_index;                            /* 27c the param that miscCursorUpdate fills next: when it is done, the older one */
    int timer;                                  /* 280 frames since the lines began to grow */
    unsigned char blur_flag;                    /* 284 never read */
    unsigned char disp_flag;                    /* 285 */
} MiscCursor;

static float base_alpha_ratio = 1.0f;
static MiscCursor menu_cursor;

/* ---------------------------------------------------------------- the frame */

/* Never reached: no frame has the type FRAME_LINE_WITH_BG. Copies what is on the screen into the texture for MakeSoftFocusPlane, and then four times
   over itself, 2 pixels toward each corner. By its name that should give a soft focus, but each copy replaces the one before (ALPHA: the new color
   times 0x80, which is 1). */
// XBOX 0x0010d8b0 PC 0x0050c640
static void MakeSoftFocusTex(void)
{
    float w, h, tex_w, tex_h;
    struct IDirect3DTexture8 *tex;
    int i;

    screenGetSize(0, &w, &h);
    tex = pcScreenCapture(&tex_w, &tex_h);
    screenSetTarget(0);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    for (i = 0; i < 4; i++) {
        float x = (float)(i / 2 ? -2 : 2);
        float y = (float)(i % 2 ? -2 : 2);
        pcPrimRect(x, y, x + w, y + h, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    }
    pcPrimDraw(SCE_GS_SET_ALPHA(0, 2, 2, 2, 0x80), PRIM_RECT_TEX, TEST_ALL, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 1, PC_SPACE_640);
    screenSetTargetScreen();
}

/* Never reached: DrawPlaneOt is only called with 0. A background like uneven glass: what is behind the frame, darkened, in 4 x 4 pieces that show
   what lies a little beside them. The places in the texture are counted in its pixels (as in PauseTextureDraw, raster.c), but they are those of the
   512 x 448 screen and the texture has 640 x 480: so it would show what lies farther to the left and above. */
// XBOX 0x0010d9d0 PC 0x0050c770
static void MakeSoftFocusPlane(MiscFrame *wk)
{
    float w, h;
    struct IDirect3DTexture8 *tex;
    int i, j;
    int ofs_x, ofs_y;

    screenGetSize(0, &w, &h);
    tex = screenGetTargetTexture(0);
    pcPrimClear();
    ofs_x = -4;                                 /* MATCH: ofs_x and ofs_y, not `- 4.0f` or `- 4` written in the call (12 bytes differ) */
    ofs_y = -4;
    pcPrimRect(wk->x - wk->bold, wk->y - wk->bold, wk->x + wk->w + wk->bold, wk->y + wk->h + wk->bold,
               wk->x + ofs_x, wk->y + ofs_y, wk->x + wk->w + ofs_x, wk->y + wk->h + ofs_y, 0x80406040, 0x80406040);
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            float u0, v0, x0, y0, x1, y1, u1, v1;
            ofs_x = j % 2 ? -12 : 4;
            ofs_y = i % 2 ? -12 : 4;
            u0 = wk->x + wk->w * j / 4.0f + ofs_x;
            v0 = wk->y + wk->h * i / 4.0f + ofs_y;
            x0 = wk->x + wk->w * j / 4.0f;
            y0 = wk->y + wk->h * i / 4.0f;
            x1 = x0 + wk->w / 4.0f - 2.0f;
            y1 = y0 + wk->h / 4.0f - 2.0f;
            u1 = u0 + wk->w / 4.0f - 2.0f;
            v1 = v0 + wk->h / 4.0f - 2.0f;
            pcPrimRect(x0, y0, x1, y1, u0, v0, u1, v1, 0x80406040, 0x80406040);
        }
    }
    pcPrimDraw(ALPHA_MIX_80, PRIM_RECT_TEX, TEST_ALL, 0, tex, 1.0f, 1.0f, NULL, PC_Z_SHAPES, 1, PC_SPACE_PS2);
}

/* Never reached either: the background that a frame of the type FRAME_LINE_WITH_BG would have, a dark veil. */
// XBOX 0x0010dc30 PC 0x0050c990
static void MakePktTransparentPlane(MiscFrame *wk)
{
    pcPrimClear();
    pcPrimRect(wk->x - wk->bold, wk->y - wk->bold, wk->x + wk->w + wk->bold, wk->y + wk->h + wk->bold,
               0.0f, 0.0f, 1.0f, 1.0f, 0x30000000, 0x30000000);
    pcPrimDraw(ALPHA_MIX_80, PRIM_FLAT, TEST_ALL, 0, NULL, 1.0f, 1.0f, NULL, PC_Z_SHAPES, 1, PC_SPACE_PS2);
}

static void DrawPlaneOt(MiscFrame *wk, int kind)
{
    static void (*plane_pkt[2])(MiscFrame *) = { MakePktTransparentPlane, MakeSoftFocusPlane };
    if (sfOtSotWork()) plane_pkt[kind](wk);
}

/* The four lines, half of bold thick, around the outside of the rectangle. They are always opaque: the alpha of wk->col is not used. */
// XBOX 0x0010dce0 PC 0x0050ca20
static void MakePktLineFrame(MiscFrame *wk)
{
    u32 col = wk->col | 0xff000000;
    float b = wk->bold * 0.5f;

    pcPrimClear();
    pcPrimRect(wk->x - b, wk->y - b, wk->x, wk->y + wk->h, 0.0f, 0.0f, 1.0f, 1.0f, col, col);
    pcPrimRect(wk->x, wk->y - b, wk->x + wk->w + b, wk->y, 0.0f, 0.0f, 1.0f, 1.0f, col, col);
    pcPrimRect(wk->x + wk->w, wk->y, wk->x + wk->w + b, wk->y + wk->h + b, 0.0f, 0.0f, 1.0f, 1.0f, col, col);
    pcPrimRect(wk->x - b, wk->y + wk->h, wk->x + wk->w, wk->y + wk->h + b, 0.0f, 0.0f, 1.0f, 1.0f, col, col);
    pcPrimDraw(ALPHA_MIX_80, PRIM_FLAT, TEST_ALL, 0, NULL, 1.0f, 1.0f, NULL, PC_Z_SHAPES, 1, PC_SPACE_PS2);
}

static void DrawLineOt(MiscFrame *wk)
{
    if (sfOtSotWork()) MakePktLineFrame(wk);
}

// XBOX 0x0010de90 PC 0x0050cb80
static void DrawFrameLine(MiscFrame *wk) { DrawLineOt(wk); }

// XBOX 0x0010deb0 PC 0x0050cba0
static void DrawFrameLineWithBg(MiscFrame *wk)
{
    DrawPlaneOt(wk, 0);
    DrawLineOt(wk);
}

/* The trail: the area between the rectangle's sides now (dst) and where they were before the last miscFrameSetRect (src), faintly in the frame's
   color. Corners: 0 top left, 1 top right, 2 bottom left, 3 bottom right. */
// XBOX 0x0010dee0 PC 0x0050cbd0
static void MakeBlurPkt(MiscFrame *wk)
{
    static MiscVec2 src[4], dst[4];
    static int index[4][2] = { { 0, 1 }, { 0, 2 }, { 1, 3 }, { 2, 3 } };
    int i;
    int *line;                                  /* a side: its two corners */

    for (i = 0; i < 4; i++) {
        float w, h, pre_w, pre_h;
        w = i % 2 ? wk->w : 0.0f;
        dst[i].x = wk->x + w;
        h = i / 2 ? wk->h : 0.0f;
        dst[i].y = wk->y + h;
        pre_w = i % 2 ? wk->pre_w : 0.0f;
        src[i].x = wk->pre_x + pre_w;
        pre_h = i / 2 ? wk->pre_h : 0.0f;
        src[i].y = wk->pre_y + pre_h;
    }
    pcPrimClear();
    line = index[0];
    for (i = 0; i < 4; i++) {
        pcVertex v[3];
        u32 dst_col = (wk->col & 0xffffff) | 0x10000000;
        u32 src_col = (wk->pre_col & 0xffffff) | 0x10000000;
        v[0].x = dst[line[0]].x;
        v[0].y = dst[line[0]].y;
        v[0].col = dst_col;
        v[1].x = dst[line[1]].x;
        v[1].y = dst[line[1]].y;
        v[1].col = dst_col;
        v[2].x = src[line[0]].x;
        v[2].y = src[line[0]].y;
        v[2].col = src_col;
        pcPrimTriangle(&v[0], &v[1], &v[2]);
        v[0].x = src[line[0]].x;
        v[0].y = src[line[0]].y;
        v[0].col = src_col;
        v[1].x = dst[line[1]].x;
        v[1].y = dst[line[1]].y;
        v[1].col = dst_col;
        v[2].x = src[line[1]].x;
        v[2].y = src[line[1]].y;
        v[2].col = src_col;
        pcPrimTriangle(&v[0], &v[1], &v[2]);
        line += 2;
    }
    pcPrimDraw(ALPHA_MIX_80, PRIM_TRAIL, TEST_ALL, 0, NULL, 1.0f, 1.0f, NULL, PC_Z_SHAPES, 1, PC_SPACE_PS2);
}

static void DrawBlurFrame(MiscFrame *wk)
{
    if (sfOtSotWork()) MakeBlurPkt(wk);
}

// XBOX 0x0010e190 PC 0x0050cdd0
void miscFrameDraw(MiscFrame *wk)
{
    static void (*draw_frame[2])(MiscFrame *) = { DrawFrameLine, DrawFrameLineWithBg };

    if (!wk) return;
    if (!wk->disp_flag) return;
    wk->timer++;                                /* never read */
    if (wk->type == FRAME_LINE_WITH_BG) MakeSoftFocusTex();
    draw_frame[wk->type](wk);
    if (wk->blur_flag && (wk->x != wk->pre_x || wk->y != wk->pre_y || wk->w != wk->pre_w || wk->h != wk->pre_h)) DrawBlurFrame(wk);
}

static int unused_no = -1;                      /* nothing reads it. ORDER: its place is a guess (docs/evidence.md) */

// XBOX 0x0010e220 PC 0x0050ce50
void miscFrameConstruct(MiscFrame *wk)
{
    if (wk) {
        wk->x = 0.0f;
        wk->y = 0.0f;
        wk->w = 0.0f;
        wk->h = 0.0f;
        wk->pre_x = 0.0f;
        wk->pre_y = 0.0f;
        wk->pre_w = 0.0f;
        wk->pre_h = 0.0f;
        wk->bold = 2.0f;
        wk->type = FRAME_LINE;
        wk->col = wk->pre_col = 0x80808080;
        wk->alpha = 0;
        wk->timer = 0;
        wk->ot = 0x10;
        wk->blur_flag = 1;
        wk->disp_flag = 1;
    }
}

// XBOX 0x0010e290 PC 0x0050cea0
void miscFrameSetRect(MiscFrame *work, float x, float y, float w, float h)
{
    if (work) {
        work->pre_x = work->x;
        work->pre_y = work->y;
        work->pre_w = work->w;
        work->pre_h = work->h;
        work->x = x;
        work->y = y;
        work->w = w;
        work->h = h;
    }
}

// XBOX 0x0010e2e0 PC 0x0050cee0
void miscFrameGetRect(float *dst, MiscFrame *work)
{
    if (work) {
        dst[0] = work->x;
        dst[1] = work->y;
        dst[2] = work->w;
        dst[3] = work->h;
    }
}

// XBOX 0x0010e310 PC 0x0050cf10
void miscFrameSetColor(MiscFrame *work, unsigned int rgba)
{
    if (work) {
        work->pre_col = work->col;
        work->col = rgba;
    }
}

// XBOX 0x0010e330 PC 0x0050cf30
void miscFrameDispOn(MiscFrame *work) { if (work) work->disp_flag = 1; }
// XBOX 0x0010e340 PC 0x0050cf40
void miscFrameDispOff(MiscFrame *work) { if (work) work->disp_flag = 0; }

/* ---------------------------------------------------------------- the cursor */

/* How much of the cursor is seen, 0 to 1: it fades away together with the item menu. */
// XBOX 0x0010e350 PC 0x0050cf50
void miscCursorSetBaseAlphaRatio(float val)
{
    if (val <= 0.0f) val = 0.0f;
    else if (val >= 1.0f) val = 1.0f;
    base_alpha_ratio = val;
}

static unsigned int BaseAlphaMul(unsigned int src_col)
{
    unsigned char s_a = src_col >> 24;
    float tmp = itof(s_a) * base_alpha_ratio;
    s_a = ftoi(tmp);
    return (src_col & 0xffffff) | s_a << 24;
}

// XBOX 0x0010e380 PC 0x0050cfa0
void miscCursorConstruct(void)
{
    int i;
    sf2dQuad *l = menu_cursor.c_line;

    for (i = 0; i < 4; i++) {
        sf2dConstruct(l, SF_2D_QUAD);
        sf2dQuadSetColor(l, BaseAlphaMul(0x8004047b), BaseAlphaMul(0x8004047b), BaseAlphaMul(0x8004047b), BaseAlphaMul(0x8004047b));
        sf2dSetPrim(l, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetAlpha(l, SF_2D_QUAD, ALPHA_MIX_80);
        sf2dSetOT(l, SF_2D_QUAD, 0x800);
        l++;
    }
    memset(menu_cursor.param, 0, sizeof(menu_cursor.param));
    menu_cursor.param_index = 0;
    menu_cursor.blur_flag = 0;
    menu_cursor.timer = 0;
    menu_cursor.disp_flag = 1;
    miscCursorSetBaseAlphaRatio(1.0f);
}

/* fast at first, then slower */
static float get_ratio(int cnt, int max_cnt)
{
    float t;

    if (cnt <= 0) return 0.0f;
    if (cnt >= max_cnt) return 1.0f;
    t = itof(cnt) / itof(max_cnt) - 1.0f;
    return 1.0f - t * t;
}

// XBOX 0x0010e520 PC 0x0050d0d0
void miscCursorSetXYWH(float cx, float cy, float w, float h)
{
    menu_cursor.cx = cx;
    menu_cursor.cy = cy;
    menu_cursor.w = w;
    menu_cursor.h = h;
}

// XBOX 0x0010e560 PC 0x0050d100
void miscCursorSetTimer(unsigned int val) { menu_cursor.timer = val; }
// XBOX 0x0010e570 PC 0x0050d110
void miscCursorSetColor(unsigned int argb) { menu_cursor.argb = argb; }

/* Two lines start at the top left corner of the box, 2 pixels outside of it, and two at the bottom right one; each grows to a third of its side.
   BUG (original): the top line's length is taken from the box's height instead of its width. In the item menu, where a place is 43 wide and
   48 high, that is hardly 2 pixels. */
// XBOX 0x0010e580 PC 0x0050d120
static void CursorActUpdate(float base_x, float base_y, float csr_w, float csr_h, int cnt)
{
    int i;
    float rate = get_ratio(cnt, CURSOR_ACT_TIME);
    sf2dQuad *l = menu_cursor.c_line;
    int idx = menu_cursor.param_index;
    float x, y, w, h;

    if (rate > 1.0f) rate = 1.0f;

    for (i = 0; i < sizeof(menu_cursor.c_line) / sizeof(menu_cursor.c_line[0]); i++) {
        x = base_x + (csr_w / 2.0f + 2.0f) * (i / 2 ? 1 : -1);
        y = base_y + (csr_h / 2.0f + 2.0f) * (i / 2 ? 1 : -1);
        switch (i) {
        case 0:                                 /* from the top left downwards */
            w = 2.0f;
            h = (csr_h / 3.0f - 2.0f) * rate + 2.0f;
            break;
        case 1:                                 /* from the top left to the right */
            w = (csr_h / 3.0f - 2.0f) * rate + 2.0f;
            h = 2.0f;
            break;
        case 2:                                 /* from the bottom right upwards */
            w = -2.0f;
            h = -((csr_h / 3.0f - 2.0f) * rate + 2.0f);
            break;
        case 3:                                 /* from the bottom right to the left */
            w = -((csr_w / 3.0f - 2.0f) * rate + 2.0f);
            h = -2.0f;
            break;
        }
        sf2dQuadSetXYWH(l, x, y, w, h);
        l++;
        menu_cursor.param[idx].rect[i].x = x;
        menu_cursor.param[idx].rect[i].y = y;
        menu_cursor.param[idx].rect[i].w = w;
        menu_cursor.param[idx].rect[i].h = h;
    }
}

/* Returns 1 when the lines have grown to their full length. */
// XBOX 0x0010e7e0 PC 0x0050d310
int miscCursorIsActDone(void) { return menu_cursor.timer >= CURSOR_ACT_TIME; }

/* Adds a quad to what pcPrimDraw will draw, as two triangles. v0 and v1 have the color argb0, v2 and v3 argb1.
   It has no place of its own on the Xbox: the compiler put it into miscCursorMakePktForBlur (0x10e7f0), its only user, which calls pcPrimTriangle
   twice itself. Unlike the PC version it does not set the corners' places in the texture (u, v): the Xbox function writes only x, y and the color. */
static void MakeQuadPkt(int *v0, int *v1, int *v2, int *v3, unsigned int argb0, unsigned int argb1)
{
    pcVertex v[3];

    v[0].x = (float)v0[0];
    v[0].y = (float)v0[1];
    v[0].col = argb0;
    v[1].x = (float)v1[0];
    v[1].y = (float)v1[1];
    v[1].col = argb0;
    v[2].x = (float)v2[0];
    v[2].y = (float)v2[1];
    v[2].col = argb1;
    pcPrimTriangle(&v[0], &v[1], &v[2]);
    v[0].x = (float)v2[0];
    v[0].y = (float)v2[1];
    v[0].col = argb1;
    v[1].x = (float)v1[0];
    v[1].y = (float)v1[1];
    v[1].col = argb0;
    v[2].x = (float)v3[0];
    v[2].y = (float)v3[1];
    v[2].col = argb1;
    pcPrimTriangle(&v[0], &v[1], &v[2]);
}

/* The trail of the moving lines: the area between where a line was in the frame before (prm0) and where it is now (prm1). It is strongest at the
   old place and fades toward the new one. */
// XBOX 0x0010e7f0 PC 0x0050d430
static void miscCursorMakePktForBlur(MiscCursor *c)
{
    MiscCursorParam *prm0 = &c->param[c->param_index];
    MiscCursorParam *prm1 = &c->param[(c->param_index + 1) % 2];
    int i;

    pcPrimClear();
    for (i = 0; i < 4; i++) {
        int v0[4] = { prm0->rect[i].x, prm0->rect[i].y, 0, 0 };
        int v1[4] = { prm0->rect[i].x + prm0->rect[i].w, prm0->rect[i].y + prm0->rect[i].h, 0, 0 };
        int v2[4] = { prm1->rect[i].x, prm1->rect[i].y, 0, 0 };
        int v3[4] = { prm1->rect[i].x + prm1->rect[i].w, prm1->rect[i].y + prm1->rect[i].h, 0, 0 };
        unsigned int tmp = BaseAlphaMul(0x40000000);
        unsigned int col0 = (prm0->col & 0xffffff) | tmp;
        unsigned int col1 = prm1->col & 0xffffff;
        MakeQuadPkt(v0, v1, v2, v3, col0, col1);
    }
    pcPrimDraw(ALPHA_MIX_80, PRIM_TRAIL, TEST_ALL, 0, NULL, 1.0f, 1.0f, NULL, PC_Z_SHAPES, 1, PC_SPACE_PS2);
}

// XBOX 0x0010ea90 PC 0x0050d5d0
void miscCursorUpdate(void)
{
    unsigned int col = menu_cursor.argb;
    int i;
    sf2dQuad *l = menu_cursor.c_line;
    float cx = menu_cursor.cx;
    float cy = menu_cursor.cy;
    float w = menu_cursor.w;
    float h = menu_cursor.h;

    menu_cursor.param[menu_cursor.param_index].col = col;
    for (i = 0; i < 4; i++) {
        sf2dQuadSetColor(l, BaseAlphaMul(col), BaseAlphaMul(col), BaseAlphaMul(col), BaseAlphaMul(col));
        l++;
    }
    CursorActUpdate(cx, cy, w, h, menu_cursor.timer);
    menu_cursor.timer++;
    menu_cursor.param_index = (menu_cursor.param_index + 1) % 2;
}

// XBOX 0x0010ec60 PC 0x0050d730
void miscCursorDispOn(void)
{
    menu_cursor.disp_flag = 1;
    miscCursorSetBaseAlphaRatio(1.0f);
}

// XBOX 0x0010ec80 PC 0x0050d750
void miscCursorDispOff() { menu_cursor.disp_flag = 0; }

// XBOX 0x0010ec90 PC 0x0050d760
void miscCursorDraw(void)
{
    sf2dQuad *l = menu_cursor.c_line;
    int i;

    if (menu_cursor.disp_flag) {
        for (i = 0; i < 4; i++) {
            sf2dDraw(l, SF_2D_QUAD);
            l++;
        }
        miscCursorMakePktForBlur(&menu_cursor);
    }
}

/* pcCursorDispOff (PC 0x0050d7a0), which the PC's WinMain calls when the player leaves the game for the title, is not in the Xbox program:
   miscCursorDraw (0x10ec90, 52 bytes) is followed at once by draw_game_over_str of misc_gameover.c (0x10ecd0), and miscCursorDispOff is called
   only by GameGuiDispOff, GamePauseSet and miscItemmenuDraw. Its empty brackets stay as the PC source has them. */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
