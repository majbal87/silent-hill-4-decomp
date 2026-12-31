/* sh4/sys/raster/sf_frame.c: a frame buffer, a place the game draws to. On the PS2 the game set up its frame buffers itself. Here Direct3D
   owns the real one, and only one thing here has an effect: frame_clear_color. raster.c clears the screen with it; nothing else reads it (on the
   PC sf_shadow.c makes the shadows' color of it too). Sizes and formats are kept, but no picture depends on them. The nine empty functions set
   up, chose or cleared a frame on the PS2; sf_shadow.c still calls them. */
#include "sys_env.h"
#include <string.h>

u32 frame_clear_color = 0;
static int frame_flag = 0;                      /* 1 while a demo plays (DemoDraw, DemoDestruct); nothing reads it */

// XBOX 0x00164540 PC 0x005683a0
void sfFrameSetFlag(int flag) { frame_flag = flag; }

// XBOX 0x00164550 PC 0x005683b0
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
// XBOX 0x001645a0 PC 0x00568400
void sfFrameSetClearColor(sfFrame *frame, u8 red, u8 green, u8 blue, u8 alpha)
{
    frame_clear_color = (((((alpha << 8) | red) << 8) | green) << 8) | blue;
}

/* The seven empty functions among the next ones are in the Xbox program as the one empty function at 0x172250 that the linker made of
   all empty functions: CreateShadowFrameBuffer (0x15b040) calls that place seven times between sfFrameConstruct and sfFrameSetClearColor,
   where the source calls these seven. */
// XBOX 0x00172250 PC 0x00401000
void sfFrameSetDither(sfFrame *frame, int dither) {}
// XBOX 0x00172250 PC 0x00401000
void sfFrameSetSize(sfFrame *frame, int w, int h) {}
// XBOX 0x00172250 PC 0x00401000
void sfFrameSetPixelFormat(sfFrame *frame, int psm) {}
// XBOX 0x00172250 PC 0x00401000
void sfFrameSetVRamAddr(sfFrame *frame, int vram_addr) {}
// XBOX 0x00172250 PC 0x00401000
void sfFrameSetZPixelFormat(sfFrame *frame, int psm) {}
// XBOX 0x001645d0 PC 0x00568430
int sfFrameZPixelFormat(sfFrame *frame) { return frame->zpsm; }
// XBOX 0x00172250 PC 0x00401000
void sfFrameSetZVRamAddr(sfFrame *frame, int zbuf_addr) {}
// XBOX 0x001645e0 PC 0x00568440
unsigned int sfFrameZVRamAddr(sfFrame *frame) { return frame->z_buffer_addr; }
// XBOX 0x00172250 PC 0x00401000
void sfFrameSetZMode(sfFrame *frame, int compare_func, int update_enable) {}
// XBOX 0x00172250 PC 0x00401000
void sfFrameSetDrawFrame(sfFrame *frame) {}
// XBOX 0x00172250 PC 0x00401000
void sfFrameClearDrawFrameRGBA(sfFrame *frame) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
