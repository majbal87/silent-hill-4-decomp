/* sh4/sys/env/raster.c: the finished frame on its way to the screen: brightness, contrast, and the still picture behind the pause. The
   PS2 version runs its two frame buffers and its video output here; Direct3D does that on the PC, so much of what is kept here has no effect.

   The main loop (pc/main.c) calls PauseTextureToDrawFrame at the beginning of a frame and SwapFrameBuffer at its end. SwapFrameBuffer copies the
   frame, draws it again through a pixel shader that applies brightness and contrast, and shows it.

   The pause: sfSysEnvSetPauseDraw(1) (gamemain/game_pause.c) asks for the still picture. SwapFrameBuffer makes it from the frame that is just
   finished, and from then on every frame begins with it as its background, until sfSysEnvSetPauseDraw(0). */
#include "sys_env.h"
#include "pc_d3d.h"
#include "pc_input.h"
#include "pc_misc.h"
#include "ps2_sys.h"
#include "sf_2d.h"
#include "sg_utility.h"

#define SET4(c, x, y, z, w) ((c)[0] = (x), (c)[1] = (y), (c)[2] = (z), (c)[3] = (w))

typedef struct {
    sfFrame frames[2];                      /* 000 the PS2's two frame buffers; no effect on the PC */
    int current_draw_frame;                 /* 3e0 the one that is drawn into; always 0 on the PC */
    int current_draw_buffer_fbp;            /* 3e4 not used */
    float blur_rate;                        /* 3e8 see DrawToDisp: on the PC there is no blur */
    int contrast;                           /* 3ec 128: unchanged */
    int bright;                             /* 3f0 128: unchanged, but for one step of 255 (DrawToDisp) */
    int disp_x_offset;                      /* 3f4 set by the options and read by nothing, like the next one */
    int disp_y_offset;                      /* 3f8 */
} ScrWork;                                  /* 0x400 bytes */

/* a corner of a rectangle in pixels of the real screen */
typedef struct { float x, y, z, rhw; D3DCOLOR col; float u, v; } ScreenVertex;
#define FVF_SCREEN (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1)

/* Not used on the PC: the PS2's dither patterns, and which of them is in use. A pattern is 16 numbers of 3 bits for 4 x 4 pixels. The PS2's
   `unsigned long` has 64 bits, so there each word is a whole pattern; here only the lower halves are left. */
int dither_type = 3;
unsigned long dither_matrices[9] = {
    0, 0x73621504, 0x37265140, 0x35247160, 0x71064325, 0x20046336, 0x20056427, 0x31057426, 0x30057426
};
static struct {                             /* only for the PS2's functions below */
    int callback_id;
    int frame_count;                        /* frames the PS2 has shown since sfVSync last waited */
    sfFrame *set_disp[2];
} vb_work;
static ScrWork scr_work;
static int current_texture_buffer_fbp;      /* only written: SwapFrameBuffer */

// PC 0x0055a040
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

/* ---------------------------------------------------------------- not in the PC program: how the PS2 waits for its video output
   Nobody calls these five, so their code cannot be compared with the game's. They are written after the prototype and stand here because the
   game still has their variables, odd and vb_work (ORDER). The live code goes on at pause_status. */
#define GS_CSR ((volatile unsigned __int64 *)0x12001000)        /* the graphics chip's status; bit 13: the field of the odd lines is shown */
static void VBlankSetDispFrame(sfFrame *even_disp, sfFrame *odd_disp)
{
    vb_work.set_disp[0] = even_disp;
    vb_work.set_disp[1] = odd_disp;
}

/* Called by the PS2 at each vertical blank. Waits, but not for ever, until the other field has begun. */
static int VSyncCallbackFunc(int cause)
{
    static int odd = 0;
    int line;
    int count;

    for (count = 0; count <= 40000; count++) {
        line = (int)(*GS_CSR >> 13) & 1;
        if (line != odd) {
            odd = line;
            break;
        }
    }
    vb_work.frame_count++;
    return 1;
}

/* Waits until n frames have been shown. */
void sfVSync(int n)
{
    if (n == 0) n = 1;
    while ((unsigned int)vb_work.frame_count < (unsigned int)n) ;
    vb_work.frame_count = 0;
}

static void VBlankInit(void)
{
    VBlankSetDispFrame(0, 0);
    DisableIntc(INTC_VBLANK_S);
    vb_work.frame_count = 0;
    vb_work.callback_id = AddIntcHandler(INTC_VBLANK_S, VSyncCallbackFunc, 0);
    EnableIntc(INTC_VBLANK_S);
}

static void VBlankQuit(void)
{
    DIntr();
    DisableIntc(INTC_VBLANK_S);
    RemoveIntcHandler(INTC_VBLANK_S, vb_work.callback_id);
    EIntr();
}

/* ---------------------------------------------------------------- settings, and what the game asks for */

static int pause_status = 0;                /* PAUSE_...: START in the frame that becomes the still picture, ON while it is shown, END in the last */

// PC 0x0055a0a0
int sfSysEnvPauseStatus(void) { return pause_status; }
// PC 0x0055a0b0
void InitScreenSetting(void) { ScrConstruct(&scr_work); }

/* The size the game draws for, that of the PS2's frame buffer. The real one is d3d_width and d3d_height. */
// PC 0x0055a0c0
int sfSysEnvDrawBufferWidth(void) { return 512; }
// PC 0x0055a0d0
int sfSysEnvDrawBufferHeight(void) { return 448; }

/* What a width in these pixels is multiplied by so that a square looks about square: 25 / 28. On a screen of 4 : 3 it would have to be 24 / 28. */
// PC 0x0055a0e0
float sfSysEnvPixelAspect(void) { return 0.89285719f; }

// PC 0x0055a0f0
unsigned int sfSysEnvZBufferAddress(void) { return sfFrameZVRamAddr(ScrDrawFrame(&scr_work)); }
// PC 0x0055a110
int sfSysEnvZBufferPixelFormat(void) { return sfFrameZPixelFormat(ScrDrawFrame(&scr_work)); }
// PC 0x0055a130
void sfSysEnvSetClearColor(u8 *rgba) { sfFrameSetClearColor(0, rgba[0], rgba[1], rgba[2], rgba[3]); }

// PC 0x0055a160
void sfSysEnvSetPauseDraw(int on)
{
    if (on) {
        if (pause_status == PAUSE_NONE) pause_status = PAUSE_START;
    } else {
        pause_status = PAUSE_END;
    }
}

/* On the PS2 it clears the alpha of the frame buffer. Empty on the PC, but GameDraw still calls it. */
// PC 0x00401000
void sfSysEnvClearDrawBufferAlpha(void) {}

/* How much of the last frame is to stay in the next one, 0 to 1. The title and the zoom of the map set it, but there is no blur on the PC: see
   DrawToDisp. */
// PC 0x0055a190
void sfSysEnvSetBlurRatio(float rate) { scr_work.blur_rate = rate; }

// PC 0x0055a1a0
void sfSysEnvSetContrast(int contrast)
{
    if (contrast < 0) contrast = 0;
    else if (contrast > 255) contrast = 255;
    scr_work.contrast = contrast;
}

// PC 0x0055a1d0
void sfSysEnvSetBright(int bright)
{
    if (bright < 0) bright = 0;
    else if (bright > 255) bright = 255;
    scr_work.bright = bright;
}

/* The place of the picture on a television. No effect on the PC. */
// PC 0x0055a200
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

/* Two triangles that cover w x h pixels with a whole texture. In Direct3D 8 the pixels of texture and screen fall together only if the corners are
   moved by half a pixel.
   z1: the second corner's depth. BUG (original): two of the three callers have 0.5 there, surely a slip. No effect, as the depth test lets
   everything pass. */
#define SET_QUAD(q, w, h, z1) \
    q[0].x = 0.0f - 0.5f; q[0].y = 0.0f - 0.5f; q[0].z = 0.0f; q[0].rhw = 1.0f; q[0].col = 0xffffffff; q[0].u = 0.0f; q[0].v = 0.0f; \
    q[1].x = (w) - 0.5f;  q[1].y = 0.0f - 0.5f; q[1].z = z1;   q[1].rhw = 1.0f; q[1].col = 0xffffffff; q[1].u = 1.0f; q[1].v = 0.0f; \
    q[2].x = 0.0f - 0.5f; q[2].y = (h) - 0.5f;  q[2].z = 0.0f; q[2].rhw = 1.0f; q[2].col = 0xffffffff; q[2].u = 0.0f; q[2].v = 1.0f; \
    q[3].x = (w) - 0.5f;  q[3].y = (h) - 0.5f;  q[3].z = 0.0f; q[3].rhw = 1.0f; q[3].col = 0xffffffff; q[3].u = 1.0f; q[3].v = 1.0f;

/* Copies the frame and draws it over itself through PIXEL_SHADER_BRIGHTNESS (ps_code0 in pc/shaders/ps.h). For each color the shader calculates
       plain = texture + bright,   strong = plain * contrast,   result = strong * blur + plain * (1 - blur).

   BUG (original): with a blur_rate above 0 the frame is meant to be mixed with the last one, as its name says. But the shader reads only one
   texture, so it mixes the frame with itself: all that blur_rate does is to weaken the contrast. The player never sees the blur of the title and
   of the map's zoom.

   as_is leaves brightness and contrast out. The only caller gives 0 for all three parameters; a0 and a1 are not used. */
// PC 0x0055a260
static void DrawToDisp(int a0, int a1, int as_is)
{
    float w = d3d_width, h = d3d_height;
    float blur = 1.0f - scr_work.blur_rate;
    float contrast = scr_work.contrast * (1.0f / 128.0f);
    float bright = scr_work.bright * (1.0f / 255.0f);
    float c[3][4];
    float tex_w, tex_h;
    IDirect3DTexture8 *tex;
    static ScreenVertex tex_vtx[4];         /* ORDER: the same name in all three functions (docs/evidence.md) */

    if (as_is) {
        contrast = 1.0f;
        bright = 0.5f;
    }
    bright = (bright - 0.5f) * 2.0f;        /* -1 to 1; the usual 128 gives 0.004, one step of 255 */
    SET4(c[0], bright, bright, bright, 1.0f);
    SET4(c[1], contrast, contrast, contrast, 1.0f);
    SET4(c[2], blur, blur, blur, 1.0f);

    tex = pcScreenCapture(&tex_w, &tex_h);
    shaderSetPixel(PIXEL_SHADER_BRIGHTNESS);
    IDirect3DDevice8_SetPixelShaderConstant(d3d_device, 0, c[0], 1);
    IDirect3DDevice8_SetPixelShaderConstant(d3d_device, 1, c[1], 1);
    IDirect3DDevice8_SetPixelShaderConstant(d3d_device, 2, c[2], 1);
    IDirect3DDevice8_SetVertexShader(d3d_device, FVF_SCREEN);
    SET_RS(D3DRS_ALPHATESTENABLE, FALSE);
    SET_RS(D3DRS_ALPHABLENDENABLE, FALSE);
    SET_RS(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    SET_RS(D3DRS_ZWRITEENABLE, FALSE);
    SET_RS(D3DRS_SPECULARENABLE, FALSE);
    SET_RS(D3DRS_CULLMODE, D3DCULL_NONE);
    SET_RS(D3DRS_COLORWRITEENABLE, 15);
    d3dSetTexture(d3d_device, 0, tex);
    SET_RS(D3DRS_FOGENABLE, FALSE);
    SET_TSS(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    SET_TSS(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    SET_TSS(0, D3DTSS_MAGFILTER, D3DTEXF_POINT);
    SET_TSS(0, D3DTSS_MINFILTER, D3DTEXF_POINT);

    SET_QUAD(tex_vtx, w, h, 0.5f)
    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_TRIANGLESTRIP, 2, tex_vtx, sizeof(tex_vtx[0]));
    shaderSetPixel(PIXEL_SHADER_NONE);
    shaderSetVertex(-1);
}

/* Keeps the frame as it is now, for the time of the pause: draws it into work_tex_4096. The shader has nothing to do here, as contrast is 1 and
   brightness 0; those are applied when the still picture is shown. mode is not used. */
// PC 0x0055a5c0
void MakePauseTexture(int mode)
{
    float blur = 1.0f - scr_work.blur_rate;
    float c[3][4];
    float tex_w, tex_h;
    IDirect3DTexture8 *tex;
    static ScreenVertex tex_vtx[4];

    SET4(c[0], 0.0f, 0.0f, 0.0f, 1.0f);
    SET4(c[1], 1.0f, 1.0f, 1.0f, 1.0f);
    SET4(c[2], blur, blur, blur, 1.0f);

    tex = pcScreenCapture(&tex_w, &tex_h);
    screenSetTargetWork4096();
    pcEmpty();
    shaderSetPixel(PIXEL_SHADER_BRIGHTNESS);
    IDirect3DDevice8_SetPixelShaderConstant(d3d_device, 0, c[0], 1);
    IDirect3DDevice8_SetPixelShaderConstant(d3d_device, 1, c[1], 1);
    IDirect3DDevice8_SetPixelShaderConstant(d3d_device, 2, c[2], 1);
    SET_RS(D3DRS_ALPHATESTENABLE, FALSE);
    IDirect3DDevice8_SetVertexShader(d3d_device, FVF_SCREEN);
    SET_RS(D3DRS_ALPHABLENDENABLE, FALSE);
    SET_RS(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    SET_RS(D3DRS_ZWRITEENABLE, FALSE);
    SET_RS(D3DRS_SPECULARENABLE, FALSE);
    SET_RS(D3DRS_CULLMODE, D3DCULL_NONE);
    SET_RS(D3DRS_COLORWRITEENABLE, 15);
    d3dSetTexture(d3d_device, 0, tex);
    SET_TSS(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    SET_TSS(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    SET_RS(D3DRS_FOGENABLE, FALSE);

    SET_QUAD(tex_vtx, 4096.0f, 4096.0f, 0.5f)
    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_TRIANGLESTRIP, 2, tex_vtx, sizeof(tex_vtx[0]));
    screenSetTargetScreen();
    pcEmpty();
    shaderSetPixel(PIXEL_SHADER_NONE);
    shaderSetVertex(-1);
}

/* Draws the still picture over the whole screen. mode is not used. */
// PC 0x0055a8c0
void PauseTextureDraw(int mode)
{
    float w = d3d_width, h = d3d_height;
    static ScreenVertex tex_vtx[4];

    IDirect3DDevice8_SetVertexShader(d3d_device, FVF_SCREEN);
    SET_RS(D3DRS_ALPHATESTENABLE, FALSE);
    SET_RS(D3DRS_ALPHABLENDENABLE, FALSE);
    SET_RS(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    SET_RS(D3DRS_ZWRITEENABLE, FALSE);
    SET_RS(D3DRS_SPECULARENABLE, FALSE);
    SET_RS(D3DRS_CULLMODE, D3DCULL_NONE);
    SET_RS(D3DRS_COLORWRITEENABLE, 15);
    d3dSetTexture(d3d_device, 0, work_tex_4096);
    SET_TSS(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    SET_TSS(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    SET_TSS(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    SET_TSS(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
    SET_TSS(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    SET_TSS(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    SET_TSS(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    SET_TSS(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    SET_TSS(0, D3DTSS_MAGFILTER, D3DTEXF_POINT);
    SET_TSS(0, D3DTSS_MINFILTER, D3DTEXF_POINT);
    SET_RS(D3DRS_FOGENABLE, FALSE);

    SET_QUAD(tex_vtx, w, h, 0.0f)
    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_TRIANGLESTRIP, 2, tex_vtx, sizeof(tex_vtx[0]));
    shaderSetVertex(-1);
}

/* ---------------------------------------------------------------- the beginning and the end of a frame */

/* Once, at the start of the program. */
// PC 0x0055abc0
void SetFrameBuffer(void)
{
    sfFrameSetClearColor(0, 0, 0, 0, 0);
    scr_work.blur_rate = 0.0f;
    pause_status = PAUSE_NONE;
}

/* The end of a frame: shows it, and clears the screen for the next one with the color of sfFrameSetClearColor. */
// PC 0x0055abf0
void SwapFrameBuffer(void)
{
    if (pause_status == PAUSE_END) {
        pause_status = PAUSE_NONE;
    } else if (pause_status == PAUSE_START) {
        MakePauseTexture(1);
        screenSaveWork();
        pcPadRumblePause();
    }

    DrawToDisp(0, 0, 0);

    /* Direct3D's states as every frame begins with them: no buffers, no textures, no shaders, and texture times color in the first stage */
    d3dSetStreamSource(d3d_device, 0, 0, 0);
    d3dSetStreamSource(d3d_device, 1, 0, 0);
    d3dSetIndices(d3d_device, 0, 0);
    d3dSetTexture(d3d_device, 0, 0);
    d3dSetTexture(d3d_device, 1, 0);
    d3dSetTexture(d3d_device, 2, 0);
    d3dSetTexture(d3d_device, 3, 0);
    SET_RS(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
    pcEmpty();
    pcEmpty();
    shaderSetVertex(-1);
    shaderSetPixel(PIXEL_SHADER_NONE);
    SET_TSS(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    SET_TSS(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    SET_TSS(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    SET_TSS(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    SET_TSS(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    SET_TSS(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    SET_TSS(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    SET_TSS(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    SET_TSS(2, D3DTSS_COLOROP, D3DTOP_DISABLE);
    SET_TSS(2, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    SET_TSS(3, D3DTSS_COLOROP, D3DTOP_DISABLE);
    SET_TSS(3, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

    IDirect3DDevice8_EndScene(d3d_device);
    IDirect3DDevice8_Present(d3d_device, 0, 0, 0, 0);
    pcMessageUpdate();                      /* does nothing in this version (pc/wait_screen.c) */
    IDirect3DDevice8_Clear(d3d_device, 0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, frame_clear_color, 0.0f, 0);
    pcPrimClear();
    current_texture_buffer_fbp = 0x70000;
    sgTexManageReset();
}

/* The beginning of a frame: while the game is paused, the still picture. What the frame draws comes over it. */
// PC 0x0055ae20
void PauseTextureToDrawFrame(void)
{
    if (pause_status == PAUSE_START || pause_status == PAUSE_ON) {
        if (pause_status == PAUSE_START) pause_status = PAUSE_ON;
        PauseTextureDraw(1);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
