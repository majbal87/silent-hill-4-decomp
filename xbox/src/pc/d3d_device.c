/* pc/d3d_device.c: starts the Xbox's Direct3D 8.

   ColdInit (main.c, 0x33d20) calls d3dStart once. The frame is always 640 x 480, and a new one is shown at every second refresh of the television, 30 a
   second. d3dSetRefresh changes that for the films and back.

   XBOX: the PC's file is much larger. The PC must find out what the graphics card can do, bring the device back when Windows has taken it
   away, and end Direct3D; an Xbox has none of that. Of the PC's functions only d3dStart is here, with d3dInitStates written into it; d3dSetRefresh
   is the Xbox's own. Not in the Xbox program: d3dListModes, d3dInitStates, d3dFreeSurfaces, d3dReset and d3dEnd. How that is known: between
   placeMarkRestore (0x12380) and the first function of screen_tex.c (0x127e0) the program has these two functions and nothing else, and
   nothing in the game's code releases the three surfaces (only d3dStart, 0xc8820 and ShadowDraw name d3d_screen_target). */
#include "sh4.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"

int sys_fps = 30;                       /* 269778  frames a second, always 30; the game asks with sfSysEnvFPS and sfSysEnvSPF */
float sys_fps_float = 30.0f;            /* 26977c  the same as a float; only set, never read. XBOX: not on the PC */
DWORD d3d_width = 640;                  /* 269780  the resolution */
DWORD d3d_height = 480;                 /* 269784 */
int tv_60hz = 1;                        /* 269788  not 0: 30 frames a second. d3dStart sets it to 1 and nothing changes it. If it were 0, the animations would
                                           run at 25 frames a second (WarmInit in main.c) and the films would reset the device around them (moviePlay):
                                           so most likely the mark of a television with 60 refreshes a second against one with 50. The name is a guess
                                           from these two uses. On the PC the variable is set to 1 in the same way, and nothing reads it */
HWND main_window = 0;                       /* 3310a0  always 0: an Xbox has no windows */
IDirect3DDevice8 *d3d_device = 0;           /* 3310a4 */
IDirect3DSurface8 *d3d_screen_target = 0;   /* 3310a8 */
IDirect3DSurface8 *d3d_depth = 0;           /* 3310ac */
IDirect3DSurface8 *d3d_back_buffer = 0;     /* 3310b0 */
int d3d_fullscreen = 0;                     /* 3310b4  set as on the PC, never read */
D3DPRESENT_PARAMETERS d3d_param;            /* fb92c0  what the device was made with. XBOX: on the PC d3dStart and d3dReset each have their own */

/* Resets the device so that it shows a new frame at every refresh of the television (every_refresh not 0), or at every second one (0), as
   d3dStart sets it. Only the films would call it, and only if tv_60hz were 0: so never.
   XBOX: the PC has no such function. */
// XBOX 0x00012390
HRESULT d3dSetRefresh(int every_refresh)
{
    d3d_param.FullScreen_PresentationInterval = every_refresh ? D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_TWO;
    return IDirect3DDevice8_Reset(d3d_device, &d3d_param);
}

#define STAGE_OFF(stage) \
    SET_TSS(stage, D3DTSS_COLOROP, D3DTOP_DISABLE); \
    SET_TSS(stage, D3DTSS_ALPHAOP, D3DTOP_DISABLE)

/* Makes the device and gives the states their first values. Returns D3D_OK, or an error.
   Much of what it asks Direct3D is not used, as on the PC: the name of the graphics chip, whether compressed textures work, how narrow a texture
   may be.
   XBOX: the first texture stage starts as "texture times color", the other three are off; the PC starts with all four off and their addressing and
   filters set. The soften filter of the television signal is switched on and the flicker filter set to 5
   (docs/xbox/drawing.md). */
// XBOX 0x000123b0 PC 0x00402f20
HRESULT d3dStart(void)
{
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
    memset(&d3d_param, 0, sizeof d3d_param);
    d3d_width = 640;
    d3d_height = 480;
    d3d = Direct3DCreate8(D3D_SDK_VERSION);
    if (!d3d) return E_FAIL;
    Direct3D_SetPushBufferSize(0x80000, 0x8000);

    /* what the graphics chip can do */
    n = IDirect3D8_GetAdapterCount(d3d);
    for (i = 0; i < n; i++) {
        hr = IDirect3D8_GetAdapterIdentifier(d3d, i, D3DENUM_NO_WHQL_LEVEL, &id);
        if (hr != D3D_OK) return hr;
        ids[i] = id;
    }
    IDirect3D8_GetDeviceCaps(d3d, 0, D3DDEVTYPE_HAL, &caps);
    if (!(caps.Caps2 & D3DCAPS2_CANRENDERWINDOWED)) d3d_fullscreen = 1;
    IDirect3D8_CheckDeviceFormat(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, 0, D3DRTYPE_TEXTURE, D3DFMT_DXT1);
    IDirect3D8_CheckDeviceFormat(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, 0, D3DRTYPE_TEXTURE, D3DFMT_DXT3);
    IDirect3D8_CheckDeviceFormat(d3d, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, 0, D3DRTYPE_TEXTURE, D3DFMT_DXT5);
    if (caps.TextureCaps & D3DPTEXTURECAPS_SQUAREONLY) caps.MaxTextureAspectRatio = 1;
    else if (caps.MaxTextureAspectRatio == 0) caps.MaxTextureAspectRatio = max(1, max(caps.MaxTextureWidth, caps.MaxTextureHeight));
    if (FAILED(IDirect3D8_GetAdapterDisplayMode(d3d, 0, &mode))) return E_FAIL;

    d3d_param.BackBufferWidth = d3d_width;
    d3d_param.BackBufferHeight = d3d_height;
    d3d_param.BackBufferFormat = D3DFMT_A8R8G8B8;
    d3d_param.BackBufferCount = 1;
    d3d_param.SwapEffect = D3DSWAPEFFECT_DISCARD;
    d3d_param.EnableAutoDepthStencil = TRUE;
    d3d_param.AutoDepthStencilFormat = D3DFMT_D24S8;
    d3d_param.Flags |= XB_PRESENT_FLAG_100;
    d3d_param.FullScreen_PresentationInterval = D3DPRESENT_INTERVAL_TWO;
    tv_60hz = 1;
    sys_fps = 30;
    sys_fps_float = 30.0f;
    d3d_param.MultiSampleType = D3DMULTISAMPLE_NONE;
    if (FAILED(IDirect3D8_CreateDevice(d3d, 0, D3DDEVTYPE_HAL, main_window, D3DCREATE_HARDWARE_VERTEXPROCESSING, &d3d_param, &d3d_device))) return E_FAIL;

    d3d_screen_target = D3DDevice_GetBackBuffer2(0);
    d3d_back_buffer = D3DDevice_GetRenderTarget2();
    d3d_depth = D3DDevice_GetDepthStencilSurface2();
    IDirect3DDevice8_Clear(d3d_device, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 1.0f, 0);
    IDirect3DDevice8_Present(d3d_device, NULL, NULL, NULL, NULL);
    shaderInitVertex();
    shaderInitPixel();
    screenInit(640, 480, D3DMULTISAMPLE_NONE);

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
    STAGE_OFF(1);
    STAGE_OFF(2);
    STAGE_OFF(3);
    SET_TSS(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    SET_TSS(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    SET_TSS(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    SET_TSS(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    SET_TSS(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    SET_TSS(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    D3DDevice_SetSoftDisplayFilter(TRUE);
    D3DDevice_SetFlickerFilter(5);
    D3DDevice_KickPushBuffer();
    IDirect3DDevice8_Clear(d3d_device, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 0.0f, 0);
    IDirect3DDevice8_Present(d3d_device, NULL, NULL, NULL, NULL);
    return D3D_OK;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
