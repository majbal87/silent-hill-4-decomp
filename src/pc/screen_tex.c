/* pc/screen_tex.c: the textures the PC version draws into, and the copy of the screen as a texture.

   Filters, the pause and some effects need the picture that has been drawn so far. They get it with pcScreenCapture, which copies the screen into
   screen_copy_tex. Those that need a second picture draw it into one of target_tex (screenSetTarget), as large as the screen, or into a work texture
   of a fixed size, and then go back to the screen (screenSetTargetScreen).
   A reset of the Direct3D device destroys all of them. d3d_device.c then makes them again (screenInit), and the work textures get their contents
   back, if they were saved: the still picture behind the pause is one (screenSaveWork, called by raster.c when a pause begins). */
#include "sh4.h"
#include "pc_d3d.h"

/* ---------------------------------------------------------------- the file's variables
   ORDER: do not rename or move them. Nothing uses the three `unused_...` (docs/evidence.md). */

IDirect3DTexture8 *screen_copy_tex;                     /* as large as the screen: pcScreenCapture puts the picture here */

static float screen_scale_x = 1.0f;                     /* these four never change */
static float screen_scale_y = 1.0f;
static float screen_unused2 = 0.53125f;                 /* shaderSetScreen (d3d_vshader.c) asks for these two and does nothing with them */
static float screen_unused3 = 0.53125f;
static IDirect3DTexture8 *target_tex[2] = { 0 };        /* as large as the screen: screenSetTarget draws into them */
static int unused_6e8dcc = 0;
static int scr_h = 0;                                   /* the size of screen_copy_tex and target_tex */
static int unused_6e8dd4[3] = { 0 };
static int scr_w = 0;
static int init_unused = 0;                             /* only ever set to 0 */
static int init_again = 0;                              /* never read */
static int unused_6e8dec = 0;

/* The work textures, squares named after their size. The 512 and the 128 are only made, saved and brought back: nothing draws into them. */
static IDirect3DTexture8 *work_tex_512 = 0;
IDirect3DTexture8 *work_tex_4096 = 0;                   /* the still picture behind the pause (raster.c) */
IDirect3DTexture8 *work_tex_256 = 0;                    /* the picture made small (sf_filter_sharp.c) */
static IDirect3DTexture8 *work_tex_128 = 0;
static IDirect3DSurface8 *work_save_512 = 0;            /* what the work textures held, in ordinary memory */
static IDirect3DSurface8 *work_save_4096 = 0;
static IDirect3DSurface8 *work_save_256 = 0;
static IDirect3DSurface8 *work_save_128 = 0;

// PC 0x004031f0
void screenFreeSavedWork(void)
{
    RELEASE(work_save_512);
    RELEASE(work_save_4096);
    RELEASE(work_save_256);
    RELEASE(work_save_128);
}

/* Copies the four work textures into ordinary memory, where a reset of the device does not reach them.

   BUG (original): the first size should be 512. So each pause asks for 64 MB where 1 would do. And on the way back the first picture is too large
   for its texture: if Direct3D refuses that copy, screenRestoreWork does not go on to the others, and after a reset during the pause the still
   picture is gone. That it refuses was not tried. */
// PC 0x00403250
void screenSaveWork(void)
{
    IDirect3DSurface8 *surface = NULL;

    screenFreeSavedWork();
    {
        IDirect3DTexture8 *tex[4] = { NULL };
        IDirect3DSurface8 **save[4] = { NULL };
        int size[4] = { 4096, 4096, 256, 128 };
        int i;

        tex[0] = work_tex_512;
        tex[1] = work_tex_4096;
        tex[2] = work_tex_256;
        tex[3] = work_tex_128;
        save[0] = &work_save_512;
        save[1] = &work_save_4096;
        save[2] = &work_save_256;
        save[3] = &work_save_128;

        for (i = 0; i < 4; i++) {
            if (SUCCEEDED(d3dTextureGetSurface(tex[i], 0, &surface))) {
                if (SUCCEEDED(IDirect3DDevice8_CreateImageSurface(d3d_device, size[i], size[i], D3DFMT_A8R8G8B8, save[i]))) {
                    IDirect3DDevice8_CopyRects(d3d_device, surface, NULL, 0, *save[i], NULL);
                }
            }
            RELEASE(surface);
        }
    }
}

/* And back. What was not saved is left out; after the first copy that fails nothing more is done. */
// PC 0x00403360
void screenRestoreWork(void)
{
    HRESULT hr = D3D_OK;
    IDirect3DSurface8 *surface = NULL;
    IDirect3DTexture8 *tex[4] = { NULL };
    IDirect3DSurface8 **save[4] = { NULL };
    int i;

    tex[0] = work_tex_512;
    tex[1] = work_tex_4096;
    tex[2] = work_tex_256;
    tex[3] = work_tex_128;
    save[0] = &work_save_512;
    save[1] = &work_save_4096;
    save[2] = &work_save_256;
    save[3] = &work_save_128;

    for (i = 0; i < 4; i++) {
        if (tex[i] && *save[i]) {
            if (SUCCEEDED(hr)) {
                hr = d3dTextureGetSurface(tex[i], 0, &surface);
                if (SUCCEEDED(hr)) hr = IDirect3DDevice8_CopyRects(d3d_device, *save[i], NULL, 0, surface, NULL);
            }
            RELEASE(surface);
        }
    }
}

/* Makes the textures that are as large as the screen, and releases the old ones. */
// PC 0x00403440
void screenCreateTargets(int w, int h)
{
    int i;

    if (screen_copy_tex) {
        cacheReleaseTexture(screen_copy_tex);
        screen_copy_tex = NULL;
    }
    for (i = 0; i < 2; i++) {
        if (target_tex[i]) {
            cacheReleaseTexture(target_tex[i]);
            target_tex[i] = NULL;
        }
    }

    cacheCreateTexture(d3d_device, w, h, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &screen_copy_tex, 1);
    for (i = 0; i < 2; i++) {
        cacheCreateTexture(d3d_device, w, h, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &target_tex[i], 1);
    }
    scr_h = h;
    scr_w = w;
}

/* Makes all the textures: at the start and after each reset of the device. The old ones are not released here; before a reset cacheReleaseAll has done
   that. `again` was meant for a reset, but d3dInitStates, the only caller, always passes 0. */
// PC 0x004034f0
void screenInit(int w, int h, int again)
{
    init_again = again;
    init_unused = 0;
    if (!again) {
        screen_scale_x = 1.0f;
        screen_scale_y = 1.0f;
        screen_unused2 = 0.53125f;
        screen_unused3 = 0.53125f;
    }

    screen_copy_tex = NULL;
    memset(target_tex, 0, sizeof target_tex);
    screenCreateTargets(w, h);
    cacheCreateTexture(d3d_device, 512, 512, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &work_tex_512, 1);
    cacheCreateTexture(d3d_device, 4096, 4096, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &work_tex_4096, 1);
    cacheCreateTexture(d3d_device, 256, 256, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &work_tex_256, 1);
    cacheCreateTexture(d3d_device, 128, 128, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &work_tex_128, 1);
    screenRestoreWork();
}

/* The size of the screen. The first parameter is not used. */
// PC 0x00403600
void screenGetSize(int unused, float *w, float *h)
{
    *w = (float)scr_w;
    *h = (float)scr_h;
}

/* From now on everything is drawn into the large work texture, without a depth buffer. The texture is cleared first. */
// PC 0x00403620
void screenSetTargetWork4096(void)
{
    IDirect3DSurface8 *surface;

    d3dTextureGetSurface(work_tex_4096, 0, &surface);
    IDirect3DDevice8_SetRenderTarget(d3d_device, surface, NULL);
    IDirect3DSurface8_Release(surface);
    IDirect3DDevice8_Clear(d3d_device, 0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0);
}

/* the same with the small one */
// PC 0x00403680
void screenSetTargetWork256(void)
{
    IDirect3DSurface8 *surface;

    d3dTextureGetSurface(work_tex_256, 0, &surface);
    IDirect3DDevice8_SetRenderTarget(d3d_device, surface, NULL);
    IDirect3DSurface8_Release(surface);
    IDirect3DDevice8_Clear(d3d_device, 0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0);
}

/* Copies what has been drawn so far into screen_copy_tex; returns that, and its size in w and h. The next call overwrites it. */
// PC 0x004036e0
IDirect3DTexture8 *pcScreenCapture(float *w, float *h)
{
    IDirect3DSurface8 *surface;
    RECT rect;

    rect.left = 0;
    rect.top = 0;
    rect.right = scr_w;
    rect.bottom = scr_h;
    d3dTextureGetSurface(screen_copy_tex, 0, &surface);
    IDirect3DDevice8_CopyRects(d3d_device, d3d_back_buffer, &rect, 1, surface, NULL);
    if (surface) IDirect3DSurface8_Release(surface);
    if (screen_copy_tex) {
        *w = (float)scr_w;
        *h = (float)scr_h;
    }
    return screen_copy_tex;
}

/* From now on everything is drawn on the screen again. */
// PC 0x00403780
void screenSetTargetScreen(void) { IDirect3DDevice8_SetRenderTarget(d3d_device, d3d_screen_target, d3d_depth); }

/* From now on everything is drawn into target_tex[no], with the screen's depth buffer. The texture is cleared first, the depth buffer is not. */
// PC 0x004037a0
void screenSetTarget(int no)
{
    IDirect3DSurface8 *surface;

    if (no >= 0 && no < 2) {
        d3dTextureGetSurface(target_tex[no], 0, &surface);
        IDirect3DDevice8_SetRenderTarget(d3d_device, surface, d3d_depth);
        if (surface) IDirect3DSurface8_Release(surface);
        IDirect3DDevice8_Clear(d3d_device, 0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0);
    }
}

// PC 0x00403810
IDirect3DTexture8 *screenGetTargetTexture(int no)
{
    if (no >= 0 && no < 2) return target_tex[no];
    return NULL;
}

// PC 0x00403830
float screenScaleX(void) { return screen_scale_x; }
// PC 0x00403840
float screenScaleY(void) { return screen_scale_y; }
// PC 0x00403850
float screenUnused2(void) { return screen_unused2; }
// PC 0x00403860
float screenUnused3(void) { return screen_unused3; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
