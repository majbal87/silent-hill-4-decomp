/* sh4/game/misc/misc_gauge.c: Henry's gauge in the upper left corner: the bar of his health, and beside it the circle that fills while he gathers
   strength for an attack. With the option "hide gauge" it fades out when nothing happens, and comes back when he takes up his weapon.
   Without functions of their own in the program (they went into their callers): the helpers without an address here. */
#include "game_misc.h"
#include "player.h"
#include "game_objs.h"
#include "sys_storage_files.h"

#define FRAME_X 22.0f
#define FRAME_Y 22.0f
#define BAR_X 41.0f
#define BAR_Y 44.0f
#define BAR_W 134.0f
#define BAR_H 5.0f
#define CHARGE_X 206.0f
#define CHARGE_Y 47.0f
#define CHARGE_R 8.0f
#define CIRCLE_NUM 64                           /* corners of a full circle */
#define HIDE_TIME (sfSysEnvFPS() * 5)           /* the gauge begins to fade after 5 seconds, for one second */
#define ALPHA_RATIO_MAX 0.7f
#define COL_BAR 0x80204080                      /* alpha, blue, green, red */
#define COL_MINUS 0x80000040
#define COL_PLUS 0x80800000
#define COL_FRAME 0x50808080
#define COL_CHARGE 0x50003040
enum { EFF_BLINK = 2 };                         /* GaugeWork.eff_flag; names ours, here and in the next line */
enum { GAUGE_STEP_INIT, GAUGE_STEP_DISP, GAUGE_STEP_HIDE };

typedef union { unsigned int abgr; unsigned char rgba[4]; } GaugeColor;
typedef struct { int flag; sf2dQuad img, diff_img; } GaugeBar;                  /* diff_img: what is being lost or won */
typedef struct { sf2dQuad img; } GaugeFrame;
typedef struct { int flag, dx, dy, cnt; } GaugeVib;                             /* the gauge shakes when Henry is hurt */
typedef struct { int cnt; } GaugeBlink;
typedef struct {
    sfGauge gauge;                              /* 00 */
    int disp_flag;                              /* 1c */
    int cnt;                                    /* 20 */
    int blink_cnt;                              /* 24 */
    unsigned int col;                           /* 28 */
} GaugeCharge;                                  /* 0x2c bytes */
typedef struct {
    sfGauge gauge;                              /* 000 */
    float cx, cy, w, h;                         /* 01c */
    float scale_x, scale_y;                     /* 02c */
    int disp_flag;                              /* 034 */
    unsigned int eff_flag;                      /* 038 */
    int hide_timer;                             /* 03c */
    int is_hidden;                              /* 040 */
    int step;                                   /* 044 */
    int sub_step;                               /* 048 */
    int cnt;                                    /* 04c */
    GaugeBar bar;                               /* 050 */
    GaugeFrame frame;                           /* 148 */
    GaugeVib vib;                               /* 1c0 */
    GaugeBlink blink;                           /* 1d0 */
    GaugeCharge charge;                         /* 1d4 */
} GaugeWork;                                    /* 0x200 bytes */

static GaugeWork GaugeHenry;
static float base_alpha_ratio = ALPHA_RATIO_MAX;/* how much of the gauge is seen */

static void miscGaugeUpdate(GaugeWork *work);

static int miscGaugeHideModeGet(void) { return miscOptionGetPtr()->hide_gauge; }

static void miscGaugeSetAlphaRatio(float ratio)
{
    if (ratio <= 0.0f) ratio = 0.0f;
    else if (ratio >= ALPHA_RATIO_MAX) ratio = ALPHA_RATIO_MAX;
    base_alpha_ratio = ratio;
}

static unsigned int BaseAlphaMul(unsigned int src_col)
{
    unsigned char s_a = src_col >> 24;
    float tmp = itof(s_a) * base_alpha_ratio;
    s_a = ftoi(tmp);
    return (src_col & 0xffffff) | s_a << 24;
}

// XBOX 0x0010f180 PC 0x0050dc60
static void miscGaugeReflectAlpha(GaugeWork *work)
{
    unsigned int col;

    col = BaseAlphaMul(COL_BAR);
    sf2dQuadSetColor(&work->bar.img, col, col, col, col);
    col = BaseAlphaMul(COL_MINUS);
    sf2dQuadSetColor(&work->bar.diff_img, col, col, col, col);
    col = BaseAlphaMul(COL_FRAME);
    sf2dQuadSetColor(&work->frame.img, col, col, col, col);
}

// XBOX 0x0010f290 PC 0x0050dd20
void miscGaugeDispOn(void) { GaugeHenry.disp_flag = 1; }

// XBOX 0x001105a0 PC 0x0050ed90
void miscGaugeDispOff(void)
{
    GaugeWork *work = &GaugeHenry;

    work->disp_flag = 0;
    miscGaugeHideModeForceOn();
    if (miscGaugeHideModeGet()) {
        miscGaugeSetAlphaRatio(0.0f);
        work->hide_timer = HIDE_TIME + sfSysEnvFPS() + 1;
        work->is_hidden = 1;
        work->step = GAUGE_STEP_HIDE;
        work->sub_step = 0;
        miscGaugeReflectAlpha(work);
        miscGaugeUpdate(work);
    }
}

/* as if nothing had happened for long enough */
// XBOX 0x0010f2a0 PC 0x0050dd30
void miscGaugeHideModeForceOn(void)
{
    GaugeHenry.hide_timer = HIDE_TIME + sfSysEnvFPS() + 1;
    GaugeHenry.is_hidden = 1;
}

// XBOX 0x0010f2d0 PC 0x0050dd60
static void miscGaugeBarConstruct(GaugeWork *wk, GaugeBar *bar)
{
    bar->flag = 0;
    sf2dConstruct(&bar->img, SF_2D_QUAD);
    sf2dQuadUseSprite(&bar->img);
    sf2dQuadSetXYWH(&bar->img, BAR_X, BAR_Y, BAR_W, BAR_H);
    sf2dQuadSetColor(&bar->img, COL_BAR, COL_BAR, COL_BAR, COL_BAR);
    sf2dSetPrim(&bar->img, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(&bar->img, SF_2D_QUAD, ALPHA_MIX_80);
    sf2dSetPrim(&bar->img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(&bar->img, 248, 49, 256, 54);
    sf2dSetPrim(&bar->img, SF_2D_QUAD, PRIM_GOURAUD);
    sf2dConstruct(&bar->diff_img, SF_2D_QUAD);
    sf2dQuadUseSprite(&bar->diff_img);
    sf2dQuadSetXYWH(&bar->diff_img, BAR_X, BAR_Y, BAR_W, BAR_H);
    sf2dQuadSetColor(&bar->diff_img, COL_MINUS, COL_MINUS, COL_MINUS, COL_MINUS);
    sf2dSetPrim(&bar->diff_img, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(&bar->diff_img, SF_2D_QUAD, ALPHA_MIX_80);
    sf2dSetPrim(&bar->diff_img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(&bar->diff_img, 248, 49, 256, 54);
    wk->is_hidden = 0;
    wk->hide_timer = 0;
    miscGaugeSetAlphaRatio(1.0f);
}

// XBOX 0x0010f420 PC 0x0050dea0
static void miscGaugeFrameConstruct(GaugeWork *wk, GaugeFrame *frame)
{
    sf2dConstruct(&frame->img, SF_2D_QUAD);
    sf2dQuadUseSprite(&frame->img);
    sf2dQuadSetXYWH(&frame->img, FRAME_X, FRAME_Y, 200.0f, 48.0f);
    sf2dQuadSetColor(&frame->img, COL_FRAME, COL_FRAME, COL_FRAME, COL_FRAME);
    sf2dSetPrim(&frame->img, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(&frame->img, SF_2D_QUAD, ALPHA_MIX_80);
    sf2dSetPrim(&frame->img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(&frame->img, 0, 0, 200, 48);
    sf2dSetTest(&frame->img, SF_2D_QUAD, TEST_ALL_ALPHA);
}

static void miscGaugeChargeConstruct(GaugeCharge *charge, float val)
{
    memset(charge, 0, sizeof(*charge));
    sfGaugeConstruct(&charge->gauge, val, 0.0f);
    sfGaugeSetMaxCnt(&charge->gauge, 1);
    charge->disp_flag = 0;
    charge->col = COL_CHARGE;
}

static void miscGaugeVibConstruct(GaugeVib *vib)
{
    vib->flag = 0;
    vib->dx = 0;
    vib->dy = 0;
    vib->cnt = 0;
}

// XBOX 0x0010f4b0 PC 0x0050df30
void miscGaugeConstruct(float max_hp, float max_charge)
{
    memset(&GaugeHenry, 0, sizeof(GaugeHenry));
    GaugeHenry.cx = 96.0f;
    GaugeHenry.cy = 48.0f;
    GaugeHenry.w = 200.0f;
    GaugeHenry.h = 48.0f;
    miscGaugeDispOn();
    sfGaugeConstruct(&GaugeHenry.gauge, max_hp, 0.0f);
    miscGaugeBarConstruct(&GaugeHenry, &GaugeHenry.bar);
    miscGaugeFrameConstruct(&GaugeHenry, &GaugeHenry.frame);
    miscGaugeChargeConstruct(&GaugeHenry.charge, max_charge);
    miscGaugeVibConstruct(&GaugeHenry.vib);
    GaugeHenry.eff_flag |= EFF_BLINK;
}

/* fast at first, then slower. On the PC the linker merged it with the one of misc_map_memo.c; here that one stands by itself, at 0x120290 */
// XBOX 0x0010f5a0 PC 0x0051e950
static float get_ratio(int cnt, int max_cnt)
{
    float t;
    if (cnt < 0) return 0.0f;
    if (cnt > max_cnt) return 1.0f;
    t = itof(cnt) / itof(max_cnt) - 1.0f;
    return 1.0f - t * t;
}

/* Henry's health; a hidden gauge comes back when it changes */
// XBOX 0x0010f600 PC 0x0050e010
void miscGaugeValSet(float val)
{
    GaugeWork *p_gw = &GaugeHenry;
    float prev_val = sfGaugeGetPrevVal(&p_gw->gauge);

    sfGaugeSetCurVal(&p_gw->gauge, val);
    if (sgMathAbsF(prev_val - val) >= 1.0f) {
        p_gw->hide_timer = 0;
        p_gw->is_hidden = 0;
    }
}

// XBOX 0x0010f660 PC 0x0050e070
void miscGaugeChargeValSet(float val) { sfGaugeSetCurVal(&GaugeHenry.charge.gauge, val); }

static int IsPlayerAlive(void)
{
    return player_ext_info->status != PLAYER_STAT_DEAD;
}

/* 1: nothing has happened for 5 seconds */
// XBOX 0x0010f680 PC 0x0050e090
static int miscGaugeHideCheck(GaugeWork *work)
{
    int rtv = 0;

    if (miscGaugeHideModeGet() == 1) {
        int timer;
        if (IsPlayerAlive()) {
            if (GamePadChk(0, KEY_FIGHTING_POSE)) {
                work->hide_timer = 0;
                work->is_hidden = 0;
            } else {
                work->hide_timer++;
            }
        }
        timer = work->hide_timer;
        if (timer > HIDE_TIME) rtv = 1;
    }
    return rtv;
}

/* the bar's color: between green (empty) and blue (full), below a half between red and green, below 0.3 red. It pulses when the bar is full and
   below a half, faster below 0.3 */
// XBOX 0x0010f6d0 PC 0x0050e0f0
static void miscGaugeBlinkUpdate(GaugeWork *work)
{
    float add_v;
    float val_rate;
    GaugeColor col;
    int i;
    float ratio;
    unsigned int col_src;
    unsigned int col_dst;

    if (!(work->eff_flag & EFF_BLINK)) return;
    add_v = 0.0f;
    val_rate = sfGaugeGetCurRate(&work->gauge);
    col_dst = 0x80502020;
    col_src = 0x80205020;
    if (sfGaugeIsFull(&work->gauge)) {
        work->blink.cnt %= 64;
        add_v = sgMathSinF(PI2 * work->blink.cnt / 64.0f) * 16.0f;
    } else if (val_rate < 0.3f) {
        col_src = col_dst = 0x80002050;
        work->blink.cnt %= 16;
        add_v = sgMathSinF(PI2 * work->blink.cnt / 16.0f) * 64.0f;
        work->hide_timer = 0;
        work->is_hidden = 0;
    } else if (val_rate < 0.5f) {
        col_dst = 0x80205020;
        col_src = 0x80002050;
        work->blink.cnt %= 24;
        add_v = sgMathSinF(PI2 * work->blink.cnt / 24.0f) * 48.0f;
    }
    ratio = val_rate;
    if (val_rate < 0.3f) ratio = 0.0f;
    col.abgr = 0;
    for (i = 0; i < sizeof(col.abgr); i++) {
        int src = col_src >> (i * 8) & 0xff;
        int dst = col_dst >> (i * 8) & 0xff;
        float c = src + (dst - src) * ratio;
        c = sgMathClampF(c, 0.0f, 255.0f);
        col.abgr |= ftoi(c) << (i * 8);
    }
    for (i = 0; i < 3; i++) {
        float c = itof(col.rgba[i]) + add_v;
        c = sgMathClampF(c, 0.0f, 255.0f);
        col.rgba[i] = ftoi(c);
    }
    sf2dQuadSetColor(&work->bar.img, BaseAlphaMul(col.abgr), BaseAlphaMul(col.abgr), BaseAlphaMul(col.abgr), BaseAlphaMul(col.abgr));
    work->blink.cnt++;
}

/* the circle's color: brighter the fuller it is; when it is full it pulses */
// XBOX 0x0010fa50 PC 0x0050e3f0
static void miscGaugeChargeColor(GaugeCharge *charge)
{
    int cycle = sfSysEnvFPS() / 5;
    float v;
    GaugeColor col;
    int i;
    float ratio = base_alpha_ratio / ALPHA_RATIO_MAX;
    float tmp_alpha;

    col.abgr = COL_CHARGE;
    if (sfGaugeIsFull(&charge->gauge)) {
        charge->blink_cnt %= cycle;
        v = sgMathSinF(PI2 * charge->blink_cnt / cycle) * 72.0f;
        for (i = 0; i < 3; i++) {
            float c = itof(col.rgba[i]) + v;
            c = sgMathClampF(c, 0.0f, 255.0f);
            col.rgba[i] = ftoi(c);
        }
        tmp_alpha = itof(col.rgba[3]) * ratio;
        col.rgba[3] = ftoi(tmp_alpha);
        charge->col = col.abgr;
        charge->blink_cnt++;
    } else {
        float rate = sfGaugeGetCurRate(&charge->gauge);
        for (i = 0; i < 3; i++) {
            float org = itof(col.rgba[i]);
            float c = org + (72.0f + org - org) * rate;
            c = sgMathClampF(c, 0.0f, 255.0f);
            col.rgba[i] = ftoi(c);
        }
        tmp_alpha = itof(col.rgba[3]) * ratio;
        col.rgba[3] = ftoi(tmp_alpha);
        charge->col = col.abgr;
    }
}

// XBOX 0x0010fcb0 PC 0x0050e5c0
static void miscGaugeVibUpdate(GaugeWork *work)
{
    if (!work->vib.flag && sfGaugeGetStat(&work->gauge) == SF_GAUGE_MINUS) work->vib.flag = 1;
    if (work->vib.flag) {
        if (++work->vib.cnt > 8) {
            work->vib.dx = 0;
            work->vib.dy = 0;
            work->vib.flag = 0;
            work->vib.cnt = 0;
        } else {
            work->vib.dx = sgMathRandI() % 3 - 1;
            work->vib.dy = sgMathRandI() % 3 - 1;
        }
    }
}

// XBOX 0x0010fd40 PC 0x0050e660
static void miscGaugeBarUpdate(GaugeWork *work)
{
    float d_val;
    float x = BAR_X + work->vib.dx;
    float y = BAR_Y + work->vib.dy;
    float rate = sfGaugeGetCurRate(&work->gauge);
    sfGaugeStat stat = sfGaugeGetStat(&work->gauge);
    float bar_w = rate * BAR_W;

    sf2dQuadSetXYWH(&work->bar.img, x, y, bar_w, BAR_H);
    switch (stat) {
    case SF_GAUGE_MINUS:
        d_val = sfGaugeGetDiffRate(&work->gauge) * BAR_W;
        sf2dQuadSetXYWH(&work->bar.diff_img, x + bar_w, y, d_val, BAR_H);
        sf2dQuadSetColor(&work->bar.diff_img, BaseAlphaMul(COL_MINUS), BaseAlphaMul(COL_MINUS), BaseAlphaMul(COL_MINUS), BaseAlphaMul(COL_MINUS));
        break;
    case SF_GAUGE_PLUS:
        d_val = sfGaugeGetDiffRate(&work->gauge) * BAR_W;
        sf2dQuadSetXYWH(&work->bar.diff_img, x + bar_w - d_val, y, d_val, BAR_H);
        sf2dQuadSetColor(&work->bar.diff_img, BaseAlphaMul(COL_PLUS), BaseAlphaMul(COL_PLUS), BaseAlphaMul(COL_PLUS), BaseAlphaMul(COL_PLUS));
        break;
    }
}

// XBOX 0x00110060 PC 0x0050e8a0
static void miscGaugeFrameUpdate(GaugeWork *work)
{
    sgTexData *tex = sf2dGetTex(MISC_PARTS_TEX, 0);
    unsigned int cbp = sf2dGetCBP(MISC_PARTS_TEX, 0);
    sf2dQuadSetXY(&work->frame.img, FRAME_X + work->vib.dx, FRAME_Y + work->vib.dy);
    sf2dSetTexData(&work->frame.img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&work->frame.img, SF_2D_QUAD, cbp, 0);
}

static void miscGaugeChargeUpdate(GaugeWork *work)
{
    GaugeCharge *charge = &work->charge;
    sfGaugeUpdate(&charge->gauge);
    charge->disp_flag = 0;
    if (sfGaugeGetCurRate(&charge->gauge) > 0.0f) charge->disp_flag = 1;
    miscGaugeChargeColor(charge);
}

/* the gauge fades out; returns 1: it is seen again */
// XBOX 0x001100e0 PC 0x0050e910
static int miscGaugeUpdate_Hide(GaugeWork *work)
{
    int rtv = 0;
    float alpha_ratio = 0.0f;

    if (IsPlayerAlive()) {
        if (!miscGaugeHideModeGet() || GamePadChk(0, KEY_FIGHTING_POSE)) {
            work->hide_timer = 0;
            work->is_hidden = 0;
            alpha_ratio = 1.0f;
            rtv = 1;
        } else {
            int timer = work->hide_timer;
            int cnt = timer - HIDE_TIME;
            float ratio = 1.0f - get_ratio(cnt, sfSysEnvFPS());
            if (cnt > sfSysEnvFPS()) work->is_hidden = 1;
            alpha_ratio = ratio;
            work->hide_timer++;
        }
    }
    miscGaugeSetAlphaRatio(alpha_ratio);
    miscGaugeReflectAlpha(work);
    return rtv;
}

// XBOX 0x001101a0 PC 0x0050ea00
static void miscGaugeUpdate(GaugeWork *work)
{
    sfGaugeUpdate(&work->gauge);
    miscGaugeBlinkUpdate(work);
    miscGaugeVibUpdate(work);
    miscGaugeBarUpdate(work);
    miscGaugeFrameUpdate(work);
    miscGaugeChargeUpdate(work);
}

/* A filled piece of a circle, from its right side upwards: num points of its edge, so one part less than num of CIRCLE_NUM. Even the full circle
   lacks its last part, too thin to be noticed. */
// XBOX 0x00110200 PC 0x0050ea60
static void DrawCircle(float cx, float cy, float r, int num, unsigned int col)
{
    int i;
    float aspect = (float)sfSysEnvDrawBufferWidth() * 3.0f / ((float)sfSysEnvDrawBufferHeight() * 4.0f);   /* XBOX: without the 25 / 24 of SCR_PIXEL_ASPECT */
    sgVec4 l = { r, 0.0f, 0.0f, 1.0f };
    int x;
    int y;

    if (!(col & 0xff000000)) return;
    pcPrimClear();
    x = ftoi(cx);
    y = ftoi(cy);
    pcPrimPointFan((float)x, (float)y, 0.0f, 1.0f, 1.0f, col);
    for (i = 0; i < num; i++) {
        sgVec4 rot;
        sgVec4 pos;
        float rad = -PI2 * i / CIRCLE_NUM;
        sgQuatFromAxisAngle(rot, sg_vector_unit_z, rad);
        sgQuatMulVector(pos, rot, l);
        x = ftoi(cx + pos[0] * aspect);
        y = ftoi(cy + pos[1]);
        pcPrimPointFan((float)x, (float)y, 0.0f, 1.0f, 1.0f, col);
    }
    pcPrimDraw(SCE_GS_SET_ALPHA(0, 2, 2, 2, 0x80), 0xcd, TEST_ALL, 0, 0, 1.0f, 1.0f, 0, 0.0f, 1, PC_SPACE_PS2);
}

// XBOX 0x001103d0 PC 0x0050ebd0
void miscGaugeExec(void)
{
    GaugeWork *p_gw = &GaugeHenry;

    switch (p_gw->step) {
    case GAUGE_STEP_INIT:
        p_gw->step++;
        p_gw->sub_step = 0;
        break;
    case GAUGE_STEP_DISP:
        if (miscGaugeHideCheck(p_gw)) {
            p_gw->step++;
            p_gw->sub_step = 0;
        }
        break;
    case GAUGE_STEP_HIDE:
        if (miscGaugeUpdate_Hide(p_gw)) {
            p_gw->step = GAUGE_STEP_DISP;
            p_gw->sub_step = 0;
        }
        break;
    }
    miscGaugeUpdate(p_gw);
}

// XBOX 0x00110440 PC 0x0050ec40
void miscGaugeDraw(void)
{
    GaugeWork *work = &GaugeHenry;
    GaugeCharge *charge = &work->charge;
    sgTexData *tex;
    unsigned int cbp;

    if (!EVENT_FLAG_CHECK(EVENT_WOKE_AFTER_PROLOGUE)) return;
    if (!work->disp_flag) return;
    tex = sf2dGetTex(MISC_PARTS_TEX, 0);
    cbp = sf2dGetCBP(MISC_PARTS_TEX, 0);
    if (charge->disp_flag) {
        float rate = sfGaugeGetCurRate(&charge->gauge);
        int range = ftoi(rate * CIRCLE_NUM);
        if (range) {
            float x = CHARGE_X + work->vib.dx;
            float y = CHARGE_Y + work->vib.dy;
            DrawCircle(x, y, CHARGE_R, range, charge->col);
        }
    }
    sf2dSetTexData(&work->bar.img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&work->bar.img, SF_2D_QUAD, cbp, 0);
    sf2dDraw(&work->bar.img, SF_2D_QUAD);
    if (sfGaugeGetStat(&work->gauge) != SF_GAUGE_NORMAL) {
        sf2dSetTexData(&work->bar.diff_img, SF_2D_QUAD, tex, 1, 0);
        sf2dSetClutData(&work->bar.diff_img, SF_2D_QUAD, cbp, 0);
        sf2dDraw(&work->bar.diff_img, SF_2D_QUAD);
    }
    sf2dSetTexData(&work->frame.img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&work->frame.img, SF_2D_QUAD, cbp, 0);
    sf2dDraw(&work->frame.img, SF_2D_QUAD);
}

/* pcGaugeDispOff (PC 0x0050ee20), which the PC's main.c calls before the game goes back to the title, is not in the Xbox program: miscGaugeDispOff
   (0x1105a0, 141 bytes) is the last function of this file there, and what follows at 0x110630 is stepSet of misc_iexplanation.c (called only by
   miscItemExplExec_Menu and miscItemExplExec_Box). */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
