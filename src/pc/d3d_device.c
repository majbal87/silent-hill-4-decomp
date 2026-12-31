/* pc/d3d_device.c: starts Direct3D 8, brings the device back when it was lost, and ends it.

   WinMain calls d3dStart once. Its main loop calls d3dReset before every frame, which does nothing as long as the device works. When Windows has
   taken the device away, or the player has chosen another resolution (screenSizeApply), everything in D3DPOOL_DEFAULT is released, the device is
   reset and those things are made again. cacheReleaseAll releases what was made with cacheCreateTexture and its like, but it does not clear the
   game's pointers. So whoever adds such a texture must also make it again in d3dReset. cacheEnd calls d3dEnd at the end of the program.

   The game always runs on the full screen: nothing sets d3d_fullscreen to 0, so the parts for a window are never reached.
   Two functions were changed in the finished program (PC-EDITED): the source is what they were before. */
#include "sh4.h"
#include "pc_d3d.h"
#include "eileen.h"
#include "en_texture.h"
#include "game_misc.h"
#include "pc_settings.h"
#include "pc_sound.h"
#include <d3dx8.h>
#ifdef GOG_EDITS
#include "sf_geometry.h"                /* sfCameraInit */
#endif

/* d3dStart sets these three, and nothing reads them. ORDER: do not rename or move them. */
int cpu_is_fast;                        /* 13dc3a8  cpu_class is not 0 */
int rate_known;                         /* 13dc3a4  d3dListModes found a display mode with a refresh rate */
int half_rate;                          /* 13dc3ac  the device can show a frame for two refreshes of the screen */

int sys_fps = 30;                       /* 5d5248  frames a second, always 30; the game asks with sfSysEnvFPS and sfSysEnvSPF */
DWORD d3d_width = 1024;                 /* 5d524c  the resolution; screenSizeApply (main.c) changes it */
DWORD d3d_height = 768;                 /* 5d5250 */
int unused_254 = 1;                     /* 5d5254  set to 1 by d3dStart, never read */
HWND main_window = 0;                       /* 6e7d90  the game's window; WinMain makes it */
IDirect3DDevice8 *d3d_device = 0;           /* 6e7d94 */
IDirect3DSurface8 *d3d_screen_target = 0;   /* 6e7d98 */
IDirect3DSurface8 *d3d_depth = 0;           /* 6e7d9c */
IDirect3DSurface8 *d3d_back_buffer = 0;     /* 6e7da0 */
int d3d_fullscreen = 0;                     /* 6e7da4  settingsInit (main.c) makes it 1 before d3dStart */
static IDirect3DSurface8 *cursor = 0;       /* 6e7da8  the picture of the mouse pointer */
int pcFrameSkipEnable = 0;                  /* 6e7dac  WinMain and game.c ask; always 1 after the start */
static int use_vsync = 0;                   /* 6e7db0  always 1 after the start */
static UINT highest_rate = 0;               /* 6e7db4  refreshes a second */
static D3DDISPLAYMODE modes[256] = { 0 };       /* 6e7db8  the 4:3 display modes; filled, but nothing reads the list */
static UINT n_modes = 0;                    /* 6e8db8 */

HRESULT d3dInitStates(int again);
void d3dFreeSurfaces(void);

/* Goes through the display modes of the first graphics card. Returns the largest width among those that are 4:3 and not wider than the limit;
   highest_rate gets their highest refresh rate. The limit depends on the card's memory: 1024 pixels, or 1280 with more than 59 MB, 1600 with more
   than 123 MB.
   The three limits were changed after the program was built, one byte each: now they are 0xf00, 0xf00 and 0xf40 (3840, 3840 and 3904 pixels). There
   video_memory is always 0 (checkSpec in main.c), so only the first one counts. */
// PC-EDITED 0x004025b0
static UINT d3dListModes(IDirect3D8 *d3d)
{
    UINT i, n;
    D3DDISPLAYMODE mode = { 0 };
    UINT best_w = 0, best_rate = 0;
#ifdef GOG_EDITS                        /* pictures up to 3840 wide. The second line never counts: nobody asks for the card's memory any more (checkSpec) */
    UINT limit = 3840;
    if (video_memory > 123 * 1024 * 1024) limit = 3904;
#else
    UINT limit = 1024;

    if (video_memory > 59 * 1024 * 1024) limit = 1280;
    if (video_memory > 123 * 1024 * 1024) limit = 1600;
#endif
    if (d3d) {
        n = IDirect3D8_GetAdapterModeCount(d3d, D3DADAPTER_DEFAULT);
        for (i = 0; i < n; i++) {
            if (FAILED(IDirect3D8_EnumAdapterModes(d3d, D3DADAPTER_DEFAULT, i, &mode))) continue;
            if (mode.Width / 4 != mode.Height / 3) continue;
            if (mode.Width > limit) continue;
            if (n_modes < 255) {
                modes[n_modes] = mode;
                n_modes++;
            }
            if (best_w <= mode.Width) best_w = mode.Width;
            if (best_rate <= mode.RefreshRate) best_rate = mode.RefreshRate;
        }
    }
    highest_rate = best_rate;
    return best_w;
}

#define STAGE_COLOR(stage) \
    SET_TSS(stage, D3DTSS_COLOROP, D3DTOP_DISABLE); \
    SET_TSS(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE); \
    SET_TSS(stage, D3DTSS_COLORARG2, D3DTA_DIFFUSE); \
    SET_TSS(stage, D3DTSS_ALPHAOP, D3DTOP_DISABLE); \
    SET_TSS(stage, D3DTSS_ALPHAARG1, D3DTA_TEXTURE); \
    SET_TSS(stage, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE)
#define STAGE_SAMPLE(stage) \
    SET_TSS(stage, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP); \
    SET_TSS(stage, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP); \
    SET_TSS(stage, D3DTSS_MAGFILTER, D3DTEXF_LINEAR); \
    SET_TSS(stage, D3DTSS_MINFILTER, D3DTEXF_LINEAR)

#define RESOURCE_CURSOR 102             /* the pointer's picture, among the program's resources */

/* After a start or a reset: gets the surfaces, sets the mouse pointer, makes shaders and textures, and gives the states their first values.
   Always returns 0. If the pointer's picture cannot be made it stops right there, without shaders and textures, and the callers do not learn of it.
   `again` is not used. */
// PC 0x004026d0
HRESULT d3dInitStates(int again)
{
    IDirect3DDevice8_GetBackBuffer(d3d_device, 0, D3DBACKBUFFER_TYPE_MONO, &d3d_screen_target);
    IDirect3DDevice8_GetRenderTarget(d3d_device, &d3d_back_buffer);
    IDirect3DDevice8_GetDepthStencilSurface(d3d_device, &d3d_depth);
    if (FAILED(IDirect3DDevice8_CreateImageSurface(d3d_device, 32, 32, D3DFMT_A8R8G8B8, &cursor))) return 0;
    if (FAILED(D3DXLoadSurfaceFromResourceA(cursor, NULL, NULL, GetModuleHandleA(NULL), MAKEINTRESOURCEA(RESOURCE_CURSOR), NULL, D3DX_DEFAULT,
        0xff008080, NULL)))                 /* this color is transparent */
        return 0;
    IDirect3DDevice8_SetCursorProperties(d3d_device, 0, 0, cursor);
    IDirect3DDevice8_ShowCursor(d3d_device, FALSE);
    IDirect3DDevice8_SetCursorPosition(d3d_device, 320, 240, D3DCURSOR_IMMEDIATE_UPDATE);
    shaderInitVertex();
    shaderInitPixel();
    screenInit(d3d_width, d3d_height, 0);

    SET_RS(D3DRS_ZENABLE, D3DZB_FALSE);
    SET_RS(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    SET_RS(D3DRS_ZWRITEENABLE, FALSE);
    SET_RS(D3DRS_ALPHATESTENABLE, FALSE);
    SET_RS(D3DRS_ALPHABLENDENABLE, FALSE);
    SET_RS(D3DRS_DITHERENABLE, FALSE);
    SET_RS(D3DRS_SPECULARENABLE, FALSE);
    SET_RS(D3DRS_LOCALVIEWER, FALSE);
    SET_RS(D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
    SET_RS(D3DRS_LIGHTING, FALSE);
    SET_RS(D3DRS_AMBIENT, 0);
    SET_RS(D3DRS_FILLMODE, D3DFILL_SOLID);
    SET_RS(D3DRS_FOGENABLE, FALSE);
    SET_RS(D3DRS_FOGCOLOR, 0xffffffff);
    SET_RS(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
    SET_RS(D3DRS_RANGEFOGENABLE, FALSE);
    SET_RS(D3DRS_ALPHABLENDENABLE, FALSE);
    SET_RS(D3DRS_ALPHATESTENABLE, FALSE);
    SET_RS(D3DRS_MULTISAMPLEANTIALIAS, FALSE);
    SET_RS(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
    STAGE_COLOR(0);
    STAGE_COLOR(1);
    STAGE_COLOR(2);
    STAGE_COLOR(3);
    STAGE_SAMPLE(0);
    STAGE_SAMPLE(1);
    STAGE_SAMPLE(2);
    STAGE_SAMPLE(3);
    IDirect3DDevice8_Clear(d3d_device, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 0.0f, 0);
    return 0;
}

// PC 0x00402c70
void d3dFreeSurfaces(void)
{
    RELEASE(cursor);
    RELEASE(d3d_depth);
    RELEASE(d3d_back_buffer);
    RELEASE(d3d_screen_target);
}

/* Brings the device back after Windows took it away, for example because another program came to the front. Returns at once if the device works
   (a success code) or cannot be reset yet (D3DERR_DEVICELOST). force 1: resets it in any case, for a new resolution.
   Changed after the program was built: sfCameraInit is called too, right after sfShadowInit (docs/hand-edits.md). */
// PC-EDITED 0x00402cd0
HRESULT d3dReset(int force)
{
    D3DPRESENT_PARAMETERS param = { 0 };
    IDirect3D8 *d3d = NULL;
    D3DDISPLAYMODE mode = { 0 };
    HRESULT hr;

    if (!d3d_device) return E_POINTER;
    if (!force) {
        hr = IDirect3DDevice8_TestCooperativeLevel(d3d_device);
        if (SUCCEEDED(hr)) return hr;
        if (hr == D3DERR_DEVICELOST) return hr;
    }
    hr = IDirect3DDevice8_GetDirect3D(d3d_device, &d3d);
    if (FAILED(hr)) return hr;
    IDirect3D8_Release(d3d);                /* d3dStart's own reference keeps it alive */
    hr = IDirect3D8_GetAdapterDisplayMode(d3d, D3DADAPTER_DEFAULT, &mode);
    if (FAILED(hr)) return hr;
    soundStopForDevice();                       /* single sounds end here; see SoundEngine::stopForDevice */

    param.BackBufferWidth = d3d_width;
    param.BackBufferHeight = d3d_height;
    param.BackBufferFormat = D3DFMT_A8R8G8B8;
    param.BackBufferCount = 1;
    param.SwapEffect = D3DSWAPEFFECT_COPY_VSYNC;
    param.EnableAutoDepthStencil = TRUE;
    param.AutoDepthStencilFormat = D3DFMT_D24S8;
    if (d3d_fullscreen) {
        param.Windowed = FALSE;
        if (use_vsync) {
            param.FullScreen_RefreshRateInHz = 0;
            param.FullScreen_PresentationInterval = D3DPRESENT_INTERVAL_ONE;
        } else {                            /* never reached */
            param.FullScreen_RefreshRateInHz = 60;
            param.FullScreen_PresentationInterval = D3DPRESENT_INTERVAL_TWO;
        }
    } else {
        param.Windowed = TRUE;
        param.FullScreen_RefreshRateInHz = 0;
        param.FullScreen_PresentationInterval = 0;
    }
    param.Flags |= D3DPRESENTFLAG_LOCKABLE_BACKBUFFER;
    param.hDeviceWindow = main_window;

    /* the reset fails as long as anything is left in D3DPOOL_DEFAULT */
    effectFreeTextures();                   /* the texture for Eileen's body (eil_sub.c) */
    if (earthworm_tex_constructed) {
        EnemyTexEarthwormDestruct();
        earthworm_tex_constructed = 1;      /* Destruct has cleared it; it is asked again below */
    }
    sysError();                             /* does nothing */
    d3dFreeSurfaces();
    cacheReleaseAll();
    hr = IDirect3DDevice8_Reset(d3d_device, &param);

    /* and all of it again, even if the reset has failed. The gamma is set twice, first slightly wrong: perhaps so that the driver does not take the
       second call for no change. But with the usual gamma of 1.0 the first call does nothing: gammaSet refuses 0.9. */
    gammaSet(gammaGet() - 1);
    gammaSet(gammaGet());
    sysError(d3d_device);
    if (earthworm_tex_constructed) EnemyTexEarthwormConstruct();
    effectMakeTextures();
    d3dInitStates(1);
    sfShadowInit();
#ifdef GOG_EDITS
    sfCameraInit();                     /* the picture may be wide now, or no longer */
#endif
    screenCreateTargets(d3d_width, d3d_height);     /* a second time: d3dInitStates has just done it */
    return hr;
}

// PC 0x00402e90
void d3dEnd(void)
{
    IDirect3D8 *d3d = NULL;

    d3dFreeSurfaces();
    RELEASE(d3d_depth);                     /* these three do nothing: d3dFreeSurfaces has released them */
    RELEASE(d3d_back_buffer);
    RELEASE(d3d_screen_target);
    if (d3d_device) {
        IDirect3DDevice8_GetDirect3D(d3d_device, &d3d);
        if (d3d) IDirect3D8_Release(d3d);
        IDirect3DDevice8_Release(d3d_device);
        d3d_device = NULL;
    }
    if (d3d) IDirect3D8_Release(d3d);       /* the reference that d3dStart has kept */
}

/* Makes the device for main_window. Returns D3D_OK, or an error, and then WinMain gives up.
   Much of what it asks Direct3D is not used: the names of the graphics cards, whether compressed textures work, how narrow a texture may be. */
// PC 0x00402f20
HRESULT d3dStart(void)
{
    D3DPRESENT_PARAMETERS param;
    D3DDISPLAYMODE mode;
    D3DCAPS8 caps;
    D3DADAPTER_IDENTIFIER8 id;
    D3DADAPTER_IDENTIFIER8 ids[16];
    IDirect3D8 *d3d;
    HRESULT hr;
    int i, n;

    d3d_device = NULL;
    d3d_screen_target = NULL;
    d3d_depth = NULL;
    memset(&param, 0, sizeof param);
    d3d = Direct3DCreate8(220);         /* D3D_SDK_VERSION of DirectX 8.1; our headers are those of 8.0 */
    if (!d3d) return E_FAIL;

    /* what the graphics card can do */
    n = IDirect3D8_GetAdapterCount(d3d);
    for (i = 0; i < n; i++) {
        hr = IDirect3D8_GetAdapterIdentifier(d3d, i, D3DENUM_NO_WHQL_LEVEL, &id);
        if (hr != D3D_OK) return hr;
        ids[i] = id;
    }
    IDirect3D8_GetDeviceCaps(d3d, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &caps);
    if (!(caps.Caps2 & D3DCAPS2_CANRENDERWINDOWED)) d3d_fullscreen = 1;
    IDirect3D8_CheckDeviceFormat(d3d, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_A8R8G8B8, 0, D3DRTYPE_TEXTURE, D3DFMT_DXT1);
    IDirect3D8_CheckDeviceFormat(d3d, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_A8R8G8B8, 0, D3DRTYPE_TEXTURE, D3DFMT_DXT3);
    IDirect3D8_CheckDeviceFormat(d3d, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_A8R8G8B8, 0, D3DRTYPE_TEXTURE, D3DFMT_DXT5);
    if (caps.TextureCaps & D3DPTEXTURECAPS_SQUAREONLY) caps.MaxTextureAspectRatio = 1;
    else if (caps.MaxTextureAspectRatio == 0) caps.MaxTextureAspectRatio = max(1, max(caps.MaxTextureWidth, caps.MaxTextureHeight));
    if (FAILED(IDirect3D8_GetAdapterDisplayMode(d3d, D3DADAPTER_DEFAULT, &mode))) return E_FAIL;
    mode_width = d3dListModes(d3d);
    cpu_is_fast = 0 < cpu_class;
    rate_known = 0 < highest_rate;
    if (caps.PresentationIntervals & D3DPRESENT_INTERVAL_TWO) half_rate = 1; else half_rate = 0;
    use_vsync = 1;
    pcFrameSkipEnable = 1;

    param.BackBufferWidth = d3d_width;
    param.BackBufferHeight = d3d_height;
    param.BackBufferFormat = D3DFMT_A8R8G8B8;
    param.BackBufferCount = 1;
    param.SwapEffect = D3DSWAPEFFECT_COPY_VSYNC;
    param.EnableAutoDepthStencil = TRUE;
    param.AutoDepthStencilFormat = D3DFMT_D24S8;
    param.hDeviceWindow = main_window;
    param.FullScreen_RefreshRateInHz = 0;
    if (d3d_fullscreen) {
        param.Windowed = FALSE;
        param.FullScreen_PresentationInterval = D3DPRESENT_INTERVAL_ONE;
    } else {
        param.Windowed = TRUE;
        param.FullScreen_PresentationInterval = 0;
    }
    unused_254 = 1;
    sys_fps = 30;
    param.MultiSampleType = D3DMULTISAMPLE_NONE;
    param.Flags |= D3DPRESENTFLAG_LOCKABLE_BACKBUFFER;
    if (FAILED(IDirect3D8_CreateDevice(d3d, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, main_window, D3DCREATE_HARDWARE_VERTEXPROCESSING, &param,
        &d3d_device))) return E_FAIL;

    d3dInitStates(0);
    IDirect3DDevice8_Clear(d3d_device, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 0.0f, 0);
    if (GetForegroundWindow() == main_window) IDirect3DDevice8_Present(d3d_device, NULL, NULL, NULL, NULL);
    return D3D_OK;
}

/* STAND-IN: 8 bytes that nothing uses; what stood here is not known (docs/evidence.md) */
static int unused_6e8dbc[2] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
