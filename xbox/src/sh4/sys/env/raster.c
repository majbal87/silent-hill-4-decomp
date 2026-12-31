/* sh4/sys/env/raster.c: the finished frame on its way to the screen: brightness, contrast, and the still picture behind the pause. The
   PS2 version runs its two frame buffers and its video output here; Direct3D does that on the Xbox, so much of what is kept here has no effect.

   The main loop (pc/main.c) calls SwapFrameBuffer at the end of a frame. It copies the frame, draws it again with brightness and contrast
   (DrawToDisp), shows it, and begins the next one.

   The pause: sfSysEnvSetPauseDraw(1) (gamemain/game_pause.c) asks for the still picture. SwapFrameBuffer makes it from the frame that is just
   finished, and from then on every frame begins with it as its background, until sfSysEnvSetPauseDraw(0).

   XBOX: all three functions that draw do it with pcPrimRect and pcPrimDraw (sf_2d.c); the PC has a pixel shader and points of its own for that. */
#include "sys_env.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"
#include "pc_misc.h"
#include "ps2_sys.h"
#include "sf_2d.h"
#include "sg_utility.h"

/* a color for pcPrimRect: 0xaabbggrr, 128 is full */
#define RGBA(r, g, b, a) ((((((a) << 8) | (b)) << 8 | (g)) << 8) | (r))

typedef struct {
    sfFrame frames[2];                      /* 000 the PS2's two frame buffers; no effect here */
    int current_draw_frame;                 /* 3e0 the one that is drawn into; always 0 */
    int current_draw_buffer_fbp;            /* 3e4 not used */
    float blur_rate;                        /* 3e8 see DrawToDisp: there is no blur */
    int contrast;                           /* 3ec 128: unchanged */
    int bright;                             /* 3f0 128: unchanged; more is brighter, less darker (DrawToDisp) */
    int disp_x_offset;                      /* 3f4 set by the options and read by nothing, like the next one */
    int disp_y_offset;                      /* 3f8 */
} ScrWork;                                  /* 0x400 bytes */

/* Not used: the PS2's dither patterns, and which of them is in use. A pattern is 16 numbers of 3 bits for 4 x 4 pixels. The PS2's
   `unsigned long` has 64 bits, so there each word is a whole pattern; here only the lower halves are left. */
int dither_type = 3;
unsigned long dither_matrices[9] = {
    0, 0x73621504, 0x37265140, 0x35247160, 0x71064325, 0x20046336, 0x20056427, 0x31057426, 0x30057426
};
static struct {                             /* only for the PS2's functions below */
    int callback_id;
    int frame_count;                        /* PS2: frames shown since sfVSync last waited. Nothing reads or writes it here */
    sfFrame *set_disp[2];
    unsigned char unknown_10[0x800];        /* Xbox: the room up to scr_work (0xf29568 to 0xf29d68); nothing names it */
} vb_work;
static ScrWork scr_work;
static int current_texture_buffer_fbp;      /* only written: SwapFrameBuffer */

// XBOX 0x00157560 PC 0x0055a040
static void ScrConstruct(ScrWork *scr)
{
    int i;

    sgQzero(scr, sizeof(*scr));
    for (i = 0; i < 2; i++) sfFrameConstruct(&scr->frames[i]);
    scr->contrast = 128;
    scr->bright = 128;
    scr->disp_x_offset = 0;
    scr->disp_y_offset = 0;
    scr->blur_rate = 0.0f;
}

static __inline sfFrame *ScrFrame(ScrWork *scr, int n) { return &scr->frames[n]; }
static __inline sfFrame *ScrDrawFrame(ScrWork *scr) { return ScrFrame(scr, scr->current_draw_frame); }
static __inline sfFrame *ScrDispFrame(ScrWork *scr) { return ScrFrame(scr, scr->current_draw_frame ^ 1); }

/* ---------------------------------------------------------------- how the PS2 waits for its video output
   Of the prototype's five functions for this, the Xbox program has two. VBlankQuit stands inside VsyncCallbackAbrogate (0x1575e0). sfVSync
   is empty: the three calls with the argument 1 in SoftReset (main.c), where the prototype calls sfVSync, lead to the program's shared empty
   function. VBlankSetDispFrame, VSyncCallbackFunc and VBlankInit are not in the program: nothing calls them and no instruction names
   vb_work's frame_count or set_disp. They are taken out here; the PC source's raster.c has them, written after the prototype. */
// XBOX 0x00172250
void sfVSync(int n) { }

static void VBlankQuit(void)
{
    DIntr();
    DisableIntc(INTC_VBLANK_S);
    RemoveIntcHandler(INTC_VBLANK_S, vb_work.callback_id);
    EIntr();
}

/* ---------------------------------------------------------------- settings, and what the game asks for */

static int pause_status = 0;                /* PAUSE_...: START in the frame that becomes the still picture, ON while it is shown, END in the last */

// XBOX 0x001575c0 PC 0x0055a0a0
int sfSysEnvPauseStatus(void) { return pause_status; }
// XBOX 0x001575d0 PC 0x0055a0b0
void InitScreenSetting(void) { ScrConstruct(&scr_work); }

/* Takes the callback of the vertical blank out again. The PS2's four functions for that give 0 and do nothing here. The program calls it from the
   function at 0x33fb0, which stops everything (sound, rumble, pause) for a new start of the game.
   Xbox only: on the PC it is gone. Its name is from the prototype, whose function of this name is nothing but the call of VBlankQuit and stands
   behind SwapFrameBuffer (VsyncCallbackRestart follows it there, then sfSysEnvDrawBufferWidth). */
// XBOX 0x001575e0
void VsyncCallbackAbrogate(void) { VBlankQuit(); }

/* The size the game draws for, that of the PS2's frame buffer. The real one is d3d_width and d3d_height. */
// XBOX 0x00157610 PC 0x0055a0c0
int sfSysEnvDrawBufferWidth(void) { return 512; }
// XBOX 0x00157620 PC 0x0055a0d0
int sfSysEnvDrawBufferHeight(void) { return 448; }

/* What a width in these pixels is multiplied by so that a square looks about square. XBOX: 0.965; the PC's function gives 25 / 28 = 0.893. On the
   Xbox only draw_grid, sfCameraInit and CreateShadowFrameBuffer ask here; the others work out 25 / 28 themselves (SCR_PIXEL_ASPECT, sys_env.h). */
// XBOX 0x00157630 PC 0x0055a0e0
float sfSysEnvPixelAspect(void) { return 0.965f; }

// XBOX 0x00157640 PC 0x0055a0f0
unsigned int sfSysEnvZBufferAddress(void) { return sfFrameZVRamAddr(ScrDrawFrame(&scr_work)); }
// XBOX 0x00157660 PC 0x0055a110
int sfSysEnvZBufferPixelFormat(void) { return sfFrameZPixelFormat(ScrDrawFrame(&scr_work)); }
// XBOX 0x00157680 PC 0x0055a130
void sfSysEnvSetClearColor(u8 *rgba) { sfFrameSetClearColor(0, rgba[0], rgba[1], rgba[2], rgba[3]); }

// XBOX 0x001576b0 PC 0x0055a160
void sfSysEnvSetPauseDraw(int on)
{
    if (on) {
        if (pause_status == PAUSE_NONE) pause_status = PAUSE_START;
    } else {
        pause_status = PAUSE_END;
    }
}

/* On the PS2 it clears the alpha of the frame buffer. Empty here. The place is that of all empty functions: GameDemoPreObjRender (game.c), which
   matches, has its third call of 0x172250 (at 0xf24f4) where this call stands. */
// XBOX 0x00172250 PC 0x00401000
void sfSysEnvClearDrawBufferAlpha(void) {}

/* How much of the last frame is to stay in the next one, 0 to 1. The title and the zoom of the map set it, but there is no blur: see DrawToDisp. */
// XBOX 0x001576e0 PC 0x0055a190
void sfSysEnvSetBlurRatio(float rate) { scr_work.blur_rate = rate; }

// XBOX 0x001576f0 PC 0x0055a1a0
void sfSysEnvSetContrast(int contrast)
{
    if (contrast < 0) contrast = 0;
    else if (contrast > 255) contrast = 255;
    scr_work.contrast = contrast;
}

// XBOX 0x00157720 PC 0x0055a1d0
void sfSysEnvSetBright(int bright)
{
    if (bright < 0) bright = 0;
    else if (bright > 255) bright = 255;
    scr_work.bright = bright;
}

/* The place of the picture on a television. Nothing reads what is kept here. */
// XBOX 0x00157750 PC 0x0055a200
void sfSysEnvSetScreenAdjust(int x, int y)
{
    sfFrame *frame;

    scr_work.disp_x_offset = x;
    scr_work.disp_y_offset = y;
    frame = ScrDispFrame(&scr_work);
    frame->disp.display.DY = 50 + y;
    frame->disp.display.DX = 636 + x * 4;
}

/* ---------------------------------------------------------------- drawing the whole frame, and the still picture */

/* Copies the frame and draws it over itself with brightness and contrast, in up to three steps:
   the frame times contrast / 128, at most times 1 (pcGsColor cuts off what is above);
   if contrast is above 128, the frame times (contrast - 128) / 128, added;
   if bright is not 128, an even gray of the difference, added or taken away.

   blur_rate makes the first step see-through. BUG (original): with it the frame is meant to be mixed with the last one, as its name says. But what is
   copied is the frame that stands on the screen, so it is mixed with itself: all that blur_rate does is to weaken the contrast.

   bright_default leaves brightness and contrast out; the only caller gives 0. */
// XBOX 0x001577b0 PC 0x0055a260
static void DrawToDisp(int bright_default)
{
    u32 blur_a;
    int cont, bright;
    float w, h;
    IDirect3DTexture8 *tex;
    u32 col;
    u64 alpha;

    blur_a = (int)((1.0f - scr_work.blur_rate) * 128.0f);
    cont = scr_work.contrast;
    bright = scr_work.bright;
    if (bright_default) {
        cont = 128;
        bright = 128;
    }
    col = RGBA(cont, cont, cont, blur_a);
    tex = pcScreenCapture(&w, &h);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, w, h, col, col);
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_ALL_PASS, 0, tex, 1.0f, 1.0f, 0, 0.0f, 1, PC_SPACE_640);
    if (cont > 128) {
        cont -= 128;
        col = RGBA(cont, cont, cont, blur_a);
        pcPrimClear();
        pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, w, h, col, col);
        pcPrimDraw(ALPHA_ADD_80, PRIM_RECT_TEX_GOURAUD, TEST_ALL_PASS, 0, tex, 1.0f, 1.0f, 0, 0.0f, 1, PC_SPACE_640);
    }

    pcPrimClear();
    if (bright > 128) {
        bright -= 128;
        alpha = ALPHA_ADD_FIX | ALPHA_FIX(0x80);
        col = RGBA(bright, bright, bright, 128);
        pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 1.0f, 1.0f, col, col);
    } else if (bright < 128) {
        bright = 128 - bright;
        alpha = ALPHA_SUB_FIX | ALPHA_FIX(0x80);
        col = RGBA(bright, bright, bright, 128);
        pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 1.0f, 1.0f, col, col);
    } else {
        return;
    }
    pcPrimDraw(alpha, PRIM_SPRITE | PRIM_GOURAUD | PRIM_BLEND, TEST_ALL_PASS, 0, 0, 1.0f, 1.0f, 0, 0.0f, 1, PC_SPACE_640);
}

/* Keeps the frame as it is now: draws it into the texture `no` (screenSetTarget). The pause has 1, the waiting screens have 2 (pc/wait_screen.c).
   Brightness and contrast are applied when the still picture is shown. */
// XBOX 0x00157990 PC 0x0055a5c0
void MakePauseTexture(int no)
{
    u32 blur_a = (int)((1.0f - scr_work.blur_rate) * 128.0f);
    float tex_w, tex_h;
    float w, h;
    IDirect3DTexture8 *tex;
    u32 col;

    tex = pcScreenCapture(&tex_w, &tex_h);
    screenSetTarget(no);
    screenGetSize(no, &w, &h);
    col = RGBA(128, 128, 128, blur_a);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, tex_w, tex_h, col, col);
    pcPrimDraw(ALPHA_COPY_80, PRIM_RECT_TEX_GOURAUD, TEST_ALL, 0, tex, 1.0f, 1.0f, 0, 0.0f, 1, PC_SPACE_640);
    screenSetTargetScreen();
}

/* Draws the still picture `no` over the whole screen. */
// XBOX 0x00157a50 PC 0x0055a8c0
void PauseTextureDraw(int no)
{
    float w, h;
    IDirect3DTexture8 *tex;

    screenGetSize(no, &w, &h);
    tex = screenGetTargetTexture(no);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, w, h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_COPY_80, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, 0, 0.0f, 1, PC_SPACE_640);
}

/* ---------------------------------------------------------------- the beginning and the end of a frame */

/* Once, at the start of the program. */
// XBOX 0x00157ae0 PC 0x0055abc0
void SetFrameBuffer(void)
{
    sfFrameSetClearColor(0, 0, 0, 0, 0);
    scr_work.blur_rate = 0.0f;
    pause_status = PAUSE_NONE;
}

/* While the game is paused, a frame begins with the still picture. What the frame draws comes over it. On the PC the main loop calls it.
   XBOX: only SwapFrameBuffer calls it, as its last step, and the program has it only there, in place of the call: 0x157c00 is the middle of
   SwapFrameBuffer (the call before it at 0x157bfb has no return behind it), and nothing calls that address. So there is no function to compare
   it with; that it was a function here too is taken from the PC (0x0055ae20). */
static __inline void PauseTextureToDrawFrame(void)
{
    if (pause_status == PAUSE_START || pause_status == PAUSE_ON) {
        if (pause_status == PAUSE_START) pause_status = PAUSE_ON;
        PauseTextureDraw(1);
    }
}

/* The end of a frame: shows it, and clears the screen for the next one with the color of sfFrameSetClearColor. */
// XBOX 0x00157b10 PC 0x0055abf0
void SwapFrameBuffer(void)
{
    if (pause_status == PAUSE_END) pause_status = PAUSE_NONE;
    else if (pause_status == PAUSE_START) MakePauseTexture(1);

    DrawToDisp(0);
    D3DDevice_KickPushBuffer();

    /* Direct3D's states as every frame begins with them: no buffers, no textures and no color tables */
    IDirect3DDevice8_SetStreamSource(d3d_device, 0, NULL, 0);
    IDirect3DDevice8_SetStreamSource(d3d_device, 1, NULL, 0);
    IDirect3DDevice8_SetIndices(d3d_device, NULL, 0);
    IDirect3DDevice8_SetTexture(d3d_device, 0, NULL);
    IDirect3DDevice8_SetTexture(d3d_device, 1, NULL);
    IDirect3DDevice8_SetTexture(d3d_device, 2, NULL);
    IDirect3DDevice8_SetTexture(d3d_device, 3, NULL);
    D3DDevice_SetPalette(0, NULL);
    D3DDevice_SetPalette(1, NULL);
    D3DDevice_SetPalette(2, NULL);
    D3DDevice_SetPalette(3, NULL);
    SET_RS(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);

    IDirect3DDevice8_Present(d3d_device, 0, 0, 0, 0);
    pcMessageUpdate();
    IDirect3DDevice8_Clear(d3d_device, 0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, frame_clear_color, 0.0f, 0);
    pcPrimClear();
    pcPrimTexAlphaOn();
    current_texture_buffer_fbp = 0x70000;
    sgTexManageReset();

    PauseTextureToDrawFrame();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
