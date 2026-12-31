/* sh4/game/gamemain/game_gui.c: the order in which the things over the picture are handled and drawn, the letterbox bars of the demos, and the
   access mark: see gamemain.h. */
#include "gamemain.h"
#include "game_misc.h"
#include "sf_2d.h"
#include "game_misc_item.h"
#include "pc_misc.h"
#include "sys_storage_files.h"

typedef struct {
    sf2dQuad belt;                              /* 00 */
    unsigned int color;                         /* 78 */
    int x, y, w, h;                             /* 7c */
    int disp_flag;                              /* 8c */
    int flag;                                   /* 90 1: the quad has been set up */
} GuiBelt;                                      /* 0x98 bytes */
/* the access mark: AccessMark.step, and step_s while it goes away */
#define ACCESS_MARK_SHOWN      0
#define ACCESS_MARK_GOES_AWAY  1
#define ACCESS_MARK_GO_BEGIN   0
#define ACCESS_MARK_GO_FLATTEN 1                /* it grows wide and flat, and fades; after ten frames nothing is drawn */
typedef struct {
    sf2dQuad img;                               /* 00 */
    float x, y;                                 /* 78 */
    float scale_x, scale_y;                     /* 80 */
    int timer;                                  /* 88 frames */
    unsigned char alpha;                        /* 8c */
    unsigned char step;                         /* 8d ACCESS_MARK_... */
    unsigned char step_s;                       /* 8e ACCESS_MARK_GO_... */
    unsigned char disp_flag;                    /* 8f 0: switched off, with the rest of the GUI or by an event alone */
    unsigned char draw_cmd;                     /* 90 1: show it in this frame */
} AccessMark;                                   /* 0x98 bytes */

static AccessMark access_mark;
static GuiBelt gui_btm_belt;
static GuiBelt gui_top_belt;
static char game_gui_disp_flag;

static void GameGuiSetTopBeltStart(int x, int y);
static void GameGuiSetTopBeltSize(int w, int h);
static void GameGuiSetBtmBeltStart(int x, int y);
static void GameGuiSetBtmBeltSize(int w, int h);

/* XBOX: game_misc_item.h's iconSetXYWH as a function of its own, for the three callers that the compiler did not put it into (the end of
   miscItemmenuSlide, miscItemmenuUpdate_Use and miscItemmenuUpdate_Rob, misc_itemmenu.c). The program has one copy for all files; it stands
   in front of this file's first function. Which file's copy the linker kept is not known. */
// XBOX 0x000f73c0
extern __inline void iconSetXYWH(MiscItemIcon *wk, float x, float y, float w, float h);

// XBOX 0x000f7c80 PC 0x004f4fb0
void GameGuiInitBelt(void)
{
    int drawBufferWidth = sfSysEnvDrawBufferWidth();
    int drawBufferHeight = sfSysEnvDrawBufferHeight();

    GameGuiSetTopBeltColor(0x80000000);
    GameGuiSetTopBeltStart(0, 0);
    GameGuiSetTopBeltSize(drawBufferWidth, 62);          /* the PC has 51 and 68: the Xbox's bars are higher */
    GameGuiSetBtmBeltColor(0x80000000);
    GameGuiSetBtmBeltStart(0, drawBufferHeight - 81);
    GameGuiSetBtmBeltSize(drawBufferWidth, 81);
    gui_top_belt.disp_flag = 0;
    gui_btm_belt.disp_flag = 0;
    gui_top_belt.flag = 0;
    gui_btm_belt.flag = 0;
}

// XBOX 0x000f7420 PC 0x004f4810
void GameGuiSetTopBeltColor(unsigned int col)
{
    gui_top_belt.color = col;
    sf2dQuadSetColor(&gui_top_belt.belt, gui_top_belt.color, gui_top_belt.color, gui_top_belt.color, gui_top_belt.color);
}

static void GameGuiSetTopBeltStart(int x, int y)
{
    gui_top_belt.x = x;
    gui_top_belt.y = y;
}

static void GameGuiSetTopBeltSize(int w, int h)
{
    gui_top_belt.w = w;
    gui_top_belt.h = h;
}

// XBOX 0x000f7440 PC 0x004f4830
void GameGuiSetBtmBeltColor(unsigned int col)
{
    gui_btm_belt.color = col;
    sf2dQuadSetColor(&gui_btm_belt.belt, gui_btm_belt.color, gui_btm_belt.color, gui_btm_belt.color, gui_btm_belt.color);
}

static void GameGuiSetBtmBeltStart(int x, int y)
{
    gui_btm_belt.x = x;
    gui_btm_belt.y = y;
}

static void GameGuiSetBtmBeltSize(int w, int h)
{
    gui_btm_belt.w = w;
    gui_btm_belt.h = h;
}

// XBOX 0x000f7460 PC 0x004f4850
void GameGuiBeltDispOn(void)
{
    gui_top_belt.disp_flag = 1;
    gui_btm_belt.disp_flag = 1;
}

// XBOX 0x000f7470 PC 0x004f4860
void GameGuiBeltDispOff(void)
{
    gui_top_belt.disp_flag = 0;
    gui_btm_belt.disp_flag = 0;
}

// XBOX 0x000f7480 PC 0x004f4870
void GameGuiDrawBelt(void)
{
    if (!gui_top_belt.flag) {
        sf2dConstruct(&gui_top_belt.belt, SF_2D_QUAD);
        sf2dSetPrim(&gui_top_belt.belt, SF_2D_QUAD, PRIM_GOURAUD);
        sf2dSetPrim(&gui_top_belt.belt, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetAlpha(&gui_top_belt.belt, SF_2D_QUAD, ALPHA_MIX);
        sf2dQuadSetXYWH(&gui_top_belt.belt, gui_top_belt.x, gui_top_belt.y, gui_top_belt.w, gui_top_belt.h);
        sf2dQuadSetColor(&gui_top_belt.belt, gui_top_belt.color, gui_top_belt.color, gui_top_belt.color, gui_top_belt.color);
        gui_top_belt.flag = 1;
    }
    if (!gui_btm_belt.flag) {
        sf2dConstruct(&gui_btm_belt.belt, SF_2D_QUAD);
        sf2dSetPrim(&gui_btm_belt.belt, SF_2D_QUAD, PRIM_GOURAUD);
        sf2dSetPrim(&gui_btm_belt.belt, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetAlpha(&gui_btm_belt.belt, SF_2D_QUAD, ALPHA_MIX);
        sf2dQuadSetXYWH(&gui_btm_belt.belt, gui_btm_belt.x, gui_btm_belt.y, gui_btm_belt.w, gui_btm_belt.h);
        sf2dQuadSetColor(&gui_btm_belt.belt, gui_btm_belt.color, gui_btm_belt.color, gui_btm_belt.color, gui_btm_belt.color);
        gui_btm_belt.flag = 1;
    }
    if (gui_top_belt.disp_flag) sf2dDraw(&gui_top_belt.belt, SF_2D_QUAD);
    if (gui_btm_belt.disp_flag) {
        sf2dDraw(&gui_btm_belt.belt, SF_2D_QUAD);
        waitScreenForbid();                     /* Xbox only: no waiting screen while the lower bar is shown */
    }
}

// XBOX 0x000f7610 PC 0x004f49e0
void GameGuiInit(void)
{
    game_gui_disp_flag = 0;
    miscItemmenuConstruct();
    miscCursorConstruct();
}

// XBOX 0x000f7d40 PC 0x004f5070
void GameGuiDispOn(void)
{
    game_gui_disp_flag = 1;
    miscItemmenuDispOn();
    miscGaugeDispOn();
    miscCursorDispOn();
    GameGuiAccessMarkOn();
}

// XBOX 0x000f7d60 PC 0x004f5090
void GameGuiDispOff(void)
{
    game_gui_disp_flag = 0;
    miscItemmenuDispOff();
    miscGaugeDispOff();
    miscCursorDispOff();
    GameGuiAccessMarkOff();
}

// XBOX 0x000f7630 PC 0x004f4a00
void GameGuiExec(void)
{
    if (game_gui_disp_flag) {
        miscGaugeExec();
        miscItemmenuHandle();
        miscItemmenuUpdate();
        miscCursorUpdate();
    }
}

// XBOX 0x000f7650 PC 0x004f4a20
void GameGuiDraw(void)
{
    if (game_gui_disp_flag) {
        miscItemmenuDraw();
        miscCursorDraw();
        miscGaugeDraw();
    }
}

void GameGuiAccessMarkOn(void) { access_mark.disp_flag = 1; }

// XBOX 0x000f7670 PC 0x004f4a40
void GameGuiAccessMarkOff(void) { access_mark.disp_flag = 0; }

static int GameGuiIsAccessMarkOk(void) { return access_mark.disp_flag; }

/* the square of how much of max has passed, 0 to 1 */
// XBOX 0x000f7680
static float get_ratio(int t, int max)
{
    float r;
    if (t <= 0) return 0.0f;
    if (t >= max) return 1.0f;
    r = itof(t) / itof(max);
    return r * r;
}

// XBOX 0x000f76d0 PC 0x004f4a50
void GameGuiAccessMarkInit(void)
{
    memset(&access_mark, 0, sizeof(access_mark));
    access_mark.timer = 0;
    access_mark.draw_cmd = 0;
    GameGuiAccessMarkOn();
    access_mark.x = 117.0f;
    access_mark.y = 74.0f;
    access_mark.scale_x = 1.0f;
    access_mark.scale_y = 1.0f;
    sf2dConstruct(&access_mark.img, SF_2D_QUAD);
    sf2dQuadUseSprite(&access_mark.img);
    access_mark.img.base.reg_prim |= 0x80;
    sf2dSetPrim(&access_mark.img, SF_2D_QUAD, PRIM_GOURAUD);
    sf2dSetPrim(&access_mark.img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(&access_mark.img, 208, 0, 248, 48);
    sf2dSetPrim(&access_mark.img, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(&access_mark.img, SF_2D_QUAD, ALPHA_MIX_80);
    sf2dSetTest(&access_mark.img, SF_2D_QUAD, TEST_ALL_ALPHA);
}

// XBOX 0x000f77d0 PC 0x004f4b40
void GameGuiAccessMarkDisp(void) { access_mark.draw_cmd = 1; }

/* The mark breathes: its light and size follow a sine, and it is drawn eight times, each time larger, the first times also
   fainter, with a little chance in the size.
   When it goes away, it grows wide and flat within ten frames. */
// XBOX 0x000f77e0 PC 0x004f4b50
void GameGuiAccessMarkDraw(void)
{
    sgTexData *tex;
    unsigned int cbp;
    float ratio;
    float bri;
    float scale_x;
    float scale_y;
    unsigned char bri_i;
    unsigned int color;

    if (gamew.stage != GAME_STAGE_3LDK) return;
    if (access_mark.draw_cmd) {
        access_mark.step = ACCESS_MARK_SHOWN;
        access_mark.step_s = ACCESS_MARK_GO_BEGIN;
    } else if (access_mark.step == ACCESS_MARK_SHOWN) {
        access_mark.step = ACCESS_MARK_GOES_AWAY;
        access_mark.step_s = ACCESS_MARK_GO_BEGIN;
    }
    if (GameGuiIsAccessMarkOk()) {
        switch (access_mark.step) {
        case ACCESS_MARK_SHOWN: {
            float val = sgMathSinF(itof(access_mark.timer) * (PI2 / 24.0f));
            int i;
            float r;
            int alpha;
            float d;
            static int draw_num = 8;
            static float rrr = 1.0f;
            static float d_r = 0.04f;
            static int debug_switch;
            r = rrr;
            alpha = access_mark.alpha / 2;
            bri = (sgMathAbsF(val * 64.0f) + 96.0f) * 0.6f;
            bri = sgMathClampF(bri, 0.0f, 255.0f);
            access_mark.alpha = ftoi(bri);
            color = access_mark.alpha << 24 | 0x808080;
            access_mark.scale_x = 1.0f + 0.2f * sgMathAbsF(val);
            access_mark.scale_y = 1.0f + 0.1f * sgMathAbsF(val);
            tex = sf2dGetTex(MISC_PARTS_TEX, 0);
            cbp = sf2dGetCBP(MISC_PARTS_TEX, 0);
            sf2dSetTexData(&access_mark.img, SF_2D_QUAD, tex, 1, 0);
            sf2dSetClutData(&access_mark.img, SF_2D_QUAD, cbp, 1);
            sf2dQuadSetColor(&access_mark.img, color, color, color, color);
            sf2dQuadSetOffsetXY(&access_mark.img, 20, 24);
            sf2dQuadSetXYWH(&access_mark.img, access_mark.x, access_mark.y, 40.0f, 48.0f);
            if (debug_switch) {
                sf2dQuadSetScaleX(&access_mark.img, access_mark.scale_x);
                sf2dQuadSetScaleY(&access_mark.img, access_mark.scale_y);
                sf2dDraw(&access_mark.img, SF_2D_QUAD);
            } else {
                for (i = 0; i < draw_num; i++) {
                    d = sgMathRandFs() * 0.02f;
                    color = alpha << 24 | 0x808080;
                    sf2dQuadSetColor(&access_mark.img, color, color, color, color);
                    sf2dQuadSetScaleX(&access_mark.img, access_mark.scale_x * (r + d));
                    sf2dQuadSetScaleY(&access_mark.img, access_mark.scale_y * (r + d));
                    sf2dDraw(&access_mark.img, SF_2D_QUAD);
                    alpha /= 2;
                    if (alpha < 8) alpha = 8;
                    r += d_r;
                }
            }
            access_mark.timer++;
            break;
        }
        case ACCESS_MARK_GOES_AWAY:
            switch (access_mark.step_s) {
            case ACCESS_MARK_GO_BEGIN:
                access_mark.timer = 0;
                access_mark.step_s++;
                /* no break */
            case ACCESS_MARK_GO_FLATTEN:
                ratio = get_ratio(access_mark.timer, 10);
                bri = (1.0f - ratio) * itof(access_mark.alpha);
                bri_i = ftoi(bri);
                color = bri_i << 24 | 0x808080;
                scale_x = access_mark.scale_x * (1.0f + 1.6f * ratio);
                scale_y = 1.0f - ratio;
                tex = sf2dGetTex(MISC_PARTS_TEX, 0);
                cbp = sf2dGetCBP(MISC_PARTS_TEX, 0);
                sf2dSetTexData(&access_mark.img, SF_2D_QUAD, tex, 1, 0);
                sf2dSetClutData(&access_mark.img, SF_2D_QUAD, cbp, 1);
                sf2dQuadSetColor(&access_mark.img, color, color, color, color);
                sf2dQuadSetOffsetXY(&access_mark.img, 20, 24);
                sf2dQuadSetXYWH(&access_mark.img, access_mark.x, access_mark.y, 40.0f, 48.0f);
                sf2dQuadSetScaleX(&access_mark.img, scale_x);
                sf2dQuadSetScaleY(&access_mark.img, scale_y);
                sf2dDraw(&access_mark.img, SF_2D_QUAD);
                access_mark.timer++;
                if (access_mark.timer > 10) access_mark.step_s++;
                break;
            }
            break;
        }
    }
    access_mark.draw_cmd = 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
