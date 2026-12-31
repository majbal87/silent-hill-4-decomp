/* sh4/sys/raster/sf_frame.c: a frame buffer, a place the game draws to. On the PS2 the game set up its frame buffers itself. On the PC Direct3D
   owns the real one, and only one thing here has an effect: frame_clear_color. raster.c clears the screen with it, and sf_shadow.c makes the
   shadows' color of it in some stages. Sizes and formats are kept, but no picture depends on them. The nine empty functions set up, chose or cleared
   a frame on the PS2; sf_shadow.c still calls them. */
#include "sys_env.h"
#include <string.h>

u32 frame_clear_color = 0;
static int frame_flag = 0;                      /* 1 while a demo plays (DemoDraw, DemoDestruct); nothing reads it */

// PC 0x005683a0
void sfFrameSetFlag(int flag) { frame_flag = flag; }

// PC 0x005683b0
void sfFrameConstruct(sfFrame *frame)
{
    memset(frame, 0, sizeof(*frame));
    frame->draw_w = 512;
    frame->draw_h = 240;
    frame->disp_w = 512;
    frame->disp_h = 240;
    frame->draw_psm = 0;
    frame->disp_psm = 0;
    frame->zpsm = 0x3a;                     /* GS_PSMZ16S (sg_texture.h): 16 bits a pixel */
}

/* There is one color for all frames: `frame` is not used. */
// PC 0x00568400
void sfFrameSetClearColor(sfFrame *frame, u8 red, u8 green, u8 blue, u8 alpha)
{
    frame_clear_color = (((((alpha << 8) | red) << 8) | green) << 8) | blue;
}

// PC 0x00401000
void sfFrameSetDither(sfFrame *frame, int dither) {}
// PC 0x00401000
void sfFrameSetSize(sfFrame *frame, int w, int h) {}
// PC 0x00401000
void sfFrameSetPixelFormat(sfFrame *frame, int psm) {}
// PC 0x00401000
void sfFrameSetVRamAddr(sfFrame *frame, int vram_addr) {}
// PC 0x00401000
void sfFrameSetZPixelFormat(sfFrame *frame, int psm) {}
// PC 0x00568430
int sfFrameZPixelFormat(sfFrame *frame) { return frame->zpsm; }
// PC 0x00401000
void sfFrameSetZVRamAddr(sfFrame *frame, int zbuf_addr) {}
// PC 0x00568440
unsigned int sfFrameZVRamAddr(sfFrame *frame) { return frame->z_buffer_addr; }
// PC 0x00401000
void sfFrameSetZMode(sfFrame *frame, int compare_func, int update_enable) {}
// PC 0x00401000
void sfFrameSetDrawFrame(sfFrame *frame) {}
// PC 0x00401000
void sfFrameClearDrawFrameRGBA(sfFrame *frame) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
