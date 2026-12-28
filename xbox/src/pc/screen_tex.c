/* pc/screen_tex.c: the textures the game draws into, and the copy of the screen as a texture.

   Filters, the pause and some effects need the frame as it has been drawn so far. They get it with pcScreenCapture, which copies the back buffer
   into screen_copy_tex. Those that need a second image draw it into one of target_tex (screenSetTarget): two are as large as the screen, the
   third has half its width and height.

   XBOX: much of the PC's file is not here. There is no reset of the device, so nothing is saved and brought back, and the work textures of a fixed
   size are gone; the third target takes the place of the small one. Not in the Xbox program: screenFreeSavedWork, screenSaveWork,
   screenRestoreWork, screenCreateTargets, screenSetTargetWork4096 and screenSetTargetWork256. How that is known: from 0x127e0 to gsSetTest
   (0x12bc0) the program has the first ten functions below and nothing else. screenSetTargetScreen has no copy of its own there either:
   its callers (the filters, MakeSoftFocusTex and others) call the function at 0xc8820, which stands among en_tex_made.c's functions and
   does the same three steps (EnemyTexMadeFinish): the linker made functions with the same bytes one. New here: screenSetScale. */
#include "sh4.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"

/* ---------------------------------------------------------------- the file's variables
   ORDER: do not rename or move them. */

IDirect3DTexture8 *target_tex[3];                       /* fb52a0  screenSetTarget draws into them: 0 and 1 are 640 x 480, 2 is 320 x 240 */
IDirect3DTexture8 *screen_copy_tex;                     /* fb52ac  pcScreenCapture puts the frame here */

static DWORD multisample_type = D3DMULTISAMPLE_NONE;     /* 269798  how the back buffer is sampled: D3DMULTISAMPLE_...; never another */
static float screen_scale_x = 1.0f;                     /* 26979c  how many times wider and higher the back buffer is than the 640 x 480 frame: see
                                                           screenSetScale */
static float screen_scale_y = 1.0f;
static float screen_offset_x = 0.53125f;                /* 2697a4  added to x and y on the screen, in pixels, by every vertex shader but vs_2d_1: shaderSetScreen and
                                                           shaderSetScreen640 (d3d_vshader.c) hand the two to the vertex shaders */
static float screen_offset_y = 0.53125f;
static int scr_h = 0;                                   /* 3310d0  the size of screen_copy_tex: the back buffer's */
/* STAND-IN: 12 bytes between scr_h and scr_w that nothing in the program names (tools/xbox/refs.py finds no use of 0x3310d4, 0x3310d8 or
   0x3310dc). What stood there is not known; the name is a placeholder of ours, and the array is there only to keep scr_w at its place. */
static int unused_3310d4[3] = { 0 };
static int scr_w = 0;                                   /* 3310e0 */
static int init_unused[6] = { 0 };                      /* 3310e4  only ever cleared, by screenInit; the name is ours */

/* Sets the four numbers that go with a way of sampling: how many times wider and higher the back buffer is than the frame, and the shift in
   pixels that the vertex shaders add to every point (all but vs_2d_1, which hands the position on as it is; 0.53125 without antialiasing and for supersampling, 0.03125 for multisampling; why these
   values, the program does not say). The game only ever passes D3DMULTISAMPLE_NONE: 1, 1, 0.53125, 0.53125. */
// XBOX 0x000127e0
void screenSetScale(DWORD type)
{
    multisample_type = type;
    switch (type) {
    case D3DMULTISAMPLE_NONE:
        screen_scale_x = 1.0f;
        screen_scale_y = 1.0f;
        screen_offset_x = 0.53125f;
        screen_offset_y = 0.53125f;
        break;
    case XB_SAMPLE_MULTI_2X1:
        screen_scale_x = 1.0f;
        screen_scale_y = 1.0f;
        screen_offset_x = 0.03125f;
        screen_offset_y = 0.03125f;
        break;
    case XB_SAMPLE_MULTI_2X1_B:
        screen_scale_x = 1.0f;
        screen_scale_y = 1.0f;
        screen_offset_x = 0.03125f;
        screen_offset_y = 0.03125f;
        break;
    case XB_SAMPLE_SUPER_2X1:
        screen_scale_x = 2.0f;
        screen_scale_y = 1.0f;
        screen_offset_x = 0.53125f;
        screen_offset_y = 0.53125f;
        break;
    case XB_SAMPLE_SUPER_1X2:
        screen_scale_x = 1.0f;
        screen_scale_y = 2.0f;
        screen_offset_x = 0.53125f;
        screen_offset_y = 0.53125f;
        break;
    case XB_SAMPLE_MULTI_2X2:
        screen_scale_x = 1.0f;
        screen_scale_y = 1.0f;
        screen_offset_x = 0.03125f;
        screen_offset_y = 0.03125f;
        break;
    case XB_SAMPLE_MULTI_2X2_C:
        screen_scale_x = 1.0f;
        screen_scale_y = 1.0f;
        screen_offset_x = 0.03125f;
        screen_offset_y = 0.03125f;
        break;
    case XB_SAMPLE_SUPER_2X2:
        screen_scale_x = 2.0f;
        screen_scale_y = 2.0f;
        screen_offset_x = 0.53125f;
        screen_offset_y = 0.53125f;
        break;
    case XB_SAMPLE_SUPER_2X2_C:
        screen_scale_x = 2.0f;
        screen_scale_y = 2.0f;
        screen_offset_x = 0.53125f;
        screen_offset_y = 0.53125f;
        break;
    case XB_SAMPLE_MULTI_3X3_C:
        screen_scale_x = 1.5f;
        screen_scale_y = 1.5f;
        screen_offset_x = 0.03125f;
        screen_offset_y = 0.03125f;
        break;
    case XB_SAMPLE_SUPER_3X3_C:
        screen_scale_x = 3.0f;
        screen_scale_y = 3.0f;
        screen_offset_x = 0.53125f;
        screen_offset_y = 0.53125f;
        break;
    }
}

/* The size of target_tex[no].
   XBOX: on the PC the first parameter is not used and the size is the screen's. */
// XBOX 0x00012900 PC 0x00403600
void screenGetSize(int no, float *w, float *h)
{
    if (no == 0 || no == 1) {
        *w = 640.0f;
        *h = 480.0f;
    } else {
        *w = 320.0f;
        *h = 240.0f;
    }
}

// XBOX 0x00012950 PC 0x00403810
IDirect3DTexture8 *screenGetTargetTexture(int no)
{
    if (no >= 0 && no < 3) return target_tex[no];
    return NULL;
}

// XBOX 0x00012970 PC 0x00403830
float screenScaleX(void) { return screen_scale_x; }
// XBOX 0x00012980 PC 0x00403840
float screenScaleY(void) { return screen_scale_y; }
/* XBOX: the two names are the PC source's (ours, not the developers'), where the values have no effect. Here they are wrong: these two give
   the shift in pixels, screen_offset_x and screen_offset_y, to shaderSetScreen and shaderSetScreen640 (d3d_vshader.c). They are kept
   because pc_d3d.h declares them so and the judge's list of matched functions knows them by these names. */
// XBOX 0x00012990 PC 0x00403850
float screenUnused2(void) { return screen_offset_x; }
// XBOX 0x000129a0 PC 0x00403860
float screenUnused3(void) { return screen_offset_y; }

/* Makes all the textures, once at the start. w, h: the size of the frame; the copy of the screen is as large as the back buffer, which the way of
   sampling can make two or three times as wide and high.
   XBOX: the third parameter is the way of sampling; on the PC it says whether this is a reset. */
// XBOX 0x000129b0 PC 0x004034f0
void screenInit(int w, int h, int type)
{
    int i;

    multisample_type = type;
    memset(init_unused, 0, sizeof init_unused);
    screenSetScale(type);
    scr_w = w;
    scr_h = h;
    switch (multisample_type) {     /* MATCH: every kind has its own lines, as in screenSetScale; with the cases of equal lines joined the bytes differ */
    case D3DMULTISAMPLE_NONE:
        break;
    case XB_SAMPLE_MULTI_2X1:
        scr_w *= 2;
        break;
    case XB_SAMPLE_MULTI_2X1_B:
        scr_w *= 2;
        break;
    case XB_SAMPLE_SUPER_2X1:
        scr_w *= 2;
        break;
    case XB_SAMPLE_SUPER_1X2:
        scr_h *= 2;
        break;
    case XB_SAMPLE_MULTI_2X2:
        scr_w *= 2;
        scr_h *= 2;
        break;
    case XB_SAMPLE_MULTI_2X2_C:
        scr_w *= 2;
        scr_h *= 2;
        break;
    case XB_SAMPLE_SUPER_2X2:
        scr_w *= 2;
        scr_h *= 2;
        break;
    case XB_SAMPLE_SUPER_2X2_C:
        scr_w *= 2;
        scr_h *= 2;
        break;
    case XB_SAMPLE_MULTI_3X3_C:
        scr_w *= 3;
        scr_h *= 3;
        break;
    case XB_SAMPLE_SUPER_3X3_C:
        scr_w *= 3;
        scr_h *= 3;
        break;
    }
    IDirect3DDevice8_CreateTexture(d3d_device, scr_w, scr_h, 1, 0, D3DFMT_LIN_A8R8G8B8, 0, &screen_copy_tex);
    for (i = 0; i < 2; i++) {
        IDirect3DDevice8_CreateTexture(d3d_device, 640, 480, 1, 0, D3DFMT_LIN_A8R8G8B8, 0, &target_tex[i]);
    }
    IDirect3DDevice8_CreateTexture(d3d_device, 320, 240, 1, 0, D3DFMT_LIN_A8R8G8B8, 0, &target_tex[2]);
}

/* Copies what has been drawn so far into screen_copy_tex; returns that, and its size in w and h. The next call overwrites it. */
// XBOX 0x00012ad0 PC 0x004036e0
IDirect3DTexture8 *pcScreenCapture(float *w, float *h)
{
    IDirect3DSurface8 *surface;
    RECT rect;

    rect.left = 0;
    rect.top = 0;
    rect.right = scr_w;
    rect.bottom = scr_h;
    IDirect3DTexture8_GetSurfaceLevel(screen_copy_tex, 0, &surface);
    IDirect3DDevice8_CopyRects(d3d_device, d3d_back_buffer, &rect, 1, surface, NULL);
    if (surface) IDirect3DSurface8_Release(surface);
    if (screen_copy_tex) {
        *w = (float)scr_w;
        *h = (float)scr_h;
    }
    return screen_copy_tex;
}

/* From now on everything is drawn into target_tex[no], with the screen's depth buffer. The texture is cleared first, the depth buffer is not.
   XBOX: waits first until the chip has finished drawing with the texture. */
// XBOX 0x00012b60 PC 0x004037a0
void screenSetTarget(int no)
{
    IDirect3DSurface8 *surface;

    if (no >= 0 && no < 3) {
        IDirect3DTexture8_GetSurfaceLevel(target_tex[no], 0, &surface);
        if (D3DResource_IsBusy(surface)) D3DResource_BlockUntilNotBusy(surface);
        IDirect3DDevice8_SetRenderTarget(d3d_device, surface, d3d_depth);
        if (surface) IDirect3DSurface8_Release(surface);
        IDirect3DDevice8_Clear(d3d_device, 0, NULL, D3DCLEAR_TARGET, 0, 0.0f, 0);
    }
}

/* Back to the screen: everything is drawn into the back buffer again, with the screen's depth buffer.
   XBOX: the place is EnemyTexMadeFinish's (en_tex_made.c), with which the linker made it one; see the head of the file. */
// XBOX 0x000c8820 PC 0x00403780
void screenSetTargetScreen(void) { IDirect3DDevice8_SetRenderTarget(d3d_device, d3d_screen_target, d3d_depth); }
