/* sh4/sys/env and sh4/sys/raster/sf_frame.c: the picture the game draws into and what becomes of it on its way to the screen: brightness, contrast,
   and the still picture behind a pause (raster.c); and how long a frame lasts (sf_env.c).
   Names are the developers' unless docs/our-names.tsv lists them. */
#ifndef SYS_ENV_H
#define SYS_ENV_H
#include "sh4.h"
#include "sg_math.h"                          /* itof */

/* ---------------------------------------------------------------- sf_frame.c: a frame buffer. Only its color has an effect here */

/* The PS2's description of one frame: ready-made register values for its video output and its graphics chip. This version, like the PC's, only keeps
   the numbers and never uses most of them. The bit fields are Sony's (GS User's Manual). */
typedef struct {                                /* on the PS2 aligned to 16 bytes, so what follows lies lower here */
    u64 pmode;                                  /* 00 */
    u64 smode2;                                 /* 08 */
    u64 dispfb;                                 /* 10 */
    struct {
        u32 DX : 12, DY : 11, MAGH : 4, MAGV : 2, p0 : 3;
        u32 DW : 12, DH : 11, p1 : 9;
    } display;                                  /* 18 where the picture stands on the television */
    u64 bgcolor;                                /* 20 */
} sfFrameDisp;                                  /* 0x28 bytes */

typedef struct {
    sfFrameDisp disp;                           /* 000 */
    u8 draw[0x120];                             /* 028 drawing registers, not used here */
    u8 clear[0x80];                             /* 148 the packet that clears the frame, not used here */
    int draw_w, draw_h;                         /* 1c8 */
    int disp_w, disp_h;                         /* 1d0 */
    int draw_psm;                               /* 1d8 pixel formats, the PS2's numbers */
    int disp_psm;                               /* 1dc */
    int zpsm;                                   /* 1e0 */
    int buffer_addr;                            /* 1e4 */
    int z_buffer_addr;                          /* 1e8 */
    u8 half_offset_on;                          /* 1ec */
} sfFrame;                                      /* 0x1f0 bytes (0x200 on the PS2) */

/* Empty here: ClearDrawFrameRGBA, SetDither, SetDrawFrame, SetPixelFormat, SetSize, SetVRamAddr, SetZMode, SetZPixelFormat, SetZVRamAddr */
void sfFrameClearDrawFrameRGBA(sfFrame *frame);
void sfFrameSetDither(sfFrame *frame, int on);
void sfFrameSetDrawFrame(sfFrame *frame);
void sfFrameSetPixelFormat(sfFrame *frame, int psm);
void sfFrameSetSize(sfFrame *frame, int w, int h);
void sfFrameSetVRamAddr(sfFrame *frame, int addr);
void sfFrameSetZMode(sfFrame *frame, int test, int write);
void sfFrameSetZPixelFormat(sfFrame *frame, int psm);
void sfFrameSetZVRamAddr(sfFrame *frame, int addr);
extern u32 frame_clear_color;                   /* 0xaarrggbb, Direct3D's order: with this the screen is cleared after every frame */
void sfFrameSetFlag(int flag);                  /* not in the prototype; no effect */
void sfFrameConstruct(sfFrame *frame);
void sfFrameSetClearColor(sfFrame *frame, u8 red, u8 green, u8 blue, u8 alpha);     /* one color for all frames */
int sfFrameZPixelFormat(sfFrame *frame);
unsigned int sfFrameZVRamAddr(sfFrame *frame);

/* ---------------------------------------------------------------- raster.c */

/* sfSysEnvPauseStatus: START in the frame that becomes the still picture, ON while it is shown, END in the last frame */
enum { PAUSE_NONE, PAUSE_START, PAUSE_ON, PAUSE_END };

void sfSysEnvClearDrawBufferAlpha(void);        /* empty here */
int sfSysEnvPauseStatus(void);                  /* PAUSE_...; the prototype has no such function */
void InitScreenSetting(void);
void sfVSync(int n);                            /* XBOX: empty; not on the PC */
void VsyncCallbackAbrogate(void);               /* Xbox and PS2: takes the PS2's callback of the vertical blank out; without effect */
int sfSysEnvDrawBufferWidth(void);              /* 512: the size the game draws for. The real one is d3d_width, d3d_height */
int sfSysEnvDrawBufferHeight(void);             /* 448 */
/* a place on the PS2's screen (its middle is at 2048, 2048) to one on the picture. MATCH: no brackets around the whole: with them four functions
   differ (draw_erode_bg, draw_one_ptcl, EnemyEffectDrawBillboard, EnemyEffectDrawBlinds). So use them only as a whole right side */
#define SCR_X(x) (x) - 2048.0f + sfSysEnvDrawBufferWidth() / 2
#define SCR_Y(y) (y) - 2048.0f + sfSysEnvDrawBufferHeight() / 2
float sfSysEnvPixelAspect(void);                /* a width is multiplied by it, so that a square looks about square. XBOX: 0.965 (the PC: 25 / 28) */
/* XBOX: in the Xbox program only draw_grid, sfCameraInit and CreateShadowFrameBuffer call sfSysEnvPixelAspect. The other places where the PC source
   calls it work the number out from the size of the picture: 3/4 of width over height, times 25/24. With 512 x 448 that is 25 / 28, the number
   the PC's function gives. The name is ours; that it was a macro is a guess from the same instructions at every such place. */
#define SCR_PIXEL_ASPECT ((float)sfSysEnvDrawBufferWidth() * 3.0f / ((float)sfSysEnvDrawBufferHeight() * 4.0f) * 1.0416667f)
unsigned int sfSysEnvZBufferAddress(void);
int sfSysEnvZBufferPixelFormat(void);
void sfSysEnvSetClearColor(u8 *rgba);
void sfSysEnvSetPauseDraw(int on);              /* 1: from the next frame on the still picture lies behind everything */
void sfSysEnvSetBlurRatio(float rate);          /* no blur, it only weakens the contrast: see DrawToDisp */
void sfSysEnvSetContrast(int contrast);         /* this and the next: 0 to 255, 128 is the usual */
void sfSysEnvSetBright(int bright);
void sfSysEnvSetScreenAdjust(int x, int y);     /* no effect */
void MakePauseTexture(int no);                  /* keeps the frame in the texture `no` of screenSetTarget */
void PauseTextureDraw(int no);
void SetFrameBuffer(void);                      /* once, at the start of the program */
void SwapFrameBuffer(void);                     /* the end of a frame: shows it. While the game is paused, it also begins the next with the still picture */

/* ---------------------------------------------------------------- sf_env.c */

int sfSysEnvFPS(void);                          /* frames a second: 30 */
float sfSysEnvSPF(void);                        /* seconds a frame */

/* as many frames as take the time of f frames at 30 a second.
   XBOX: not forced into the caller as in the PC header. Each of the three files that use it has a copy of its own (0x12e540, 0x1364a0, 0x13dd00),
   which they call; the line in front of a declaration there says where. MATCH: `itof(f);`, whose result nobody takes: the program converts f once
   more than it needs (0x1364bd). No locals: with one, the bytes of two functions in en_jinmen.c change, which depend on the number of declarations
   in front of them. */
static __inline int sfFrame30(int f)
{
    if (sfSysEnvFPS() == 30) return f;
    itof(f);
    return ftoi(f * itof(sfSysEnvFPS()) * (1.0f / 30.0f));
}
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
