/* sh4/sys/geometry/sf_shadow.c: draws the characters' shadows on the screen. The order in a frame: sfShadowSetDrawEnv; then each character draws
   its shadow volume (sfCharacterShadowDraw), and sgSVRenderDraw (sglib) counts in Direct3D's stencil buffer, for every pixel, the volumes it lies
   in; then sfShadowReflectResult makes the pixels with a count darker.
   On the PS2 the count was an image of its own in the video memory. The buffers for that are still set up here, but without effect. The screen that
   is set up with them has one: sgSVRenderUpdateMatrices (sg_svrender.c) makes the shadow volumes' matrix from it. */
#include "sf_geometry.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"
#include "sys_env.h"
#include "sg_texture.h"
#include "gamemain.h"
#include "sg_dma.h"

typedef struct ScClip { int x0, y0, x1, y1; } ScClip;        /* corners in the PS2's 1/16 of a pixel */

static struct {                                              /* set up as on the PS2; only volume_screen has an effect */
    sfFrame volume_buffer;                                   /* 000 */
    ScClip volume_clip;                                      /* 1f0 */
    sgTexture volume_buffer_tex;                             /* 200 */
    sgScreen volume_screen;                                  /* 210 */
    sfFrame volume_zbuffer;                                  /* 270 */
    sgTexture volume_zbuffer_tex;                            /* 460 */
    sfFrame shadow_buffer;                                   /* 470 */
    ScClip shadow_clip;                                      /* 660 */
    sgTexture shadow_buffer_tex;                             /* 670 */
    int mainframe_w;                                         /* 680 */
    int mainframe_h;                                         /* 684 */
    int mainframe_zbp;                                       /* 688 */
    int mainframe_zpsm;                                      /* 68c */
    int sb_w;                                                /* 690 */
    int sb_h;                                                /* 694 */
    int usging_zfail;                                        /* 698 the developers' spelling. Only written */
    int density;                                             /* 69c only written: how dark a shadow is ShadowDraw chooses */
} shadow_work;                                               /* 0x6a0 bytes */

/* What ShadowDraw draws, all of it rectangles as large as the screen; the names are ours. x, y: pixels of the 640 x 480 screen. u, v: pixels of the
   texture, which is as large. */
typedef struct { float x, y, z, rhw; D3DCOLOR color; float u, v; } ShadowVertex;     /* 0x1c bytes */

/* the shadow's color: x, y, z, rhw of the four corners */
static float screen_corners[4][4] = {
    { 0.0f, 0.0f, 0.0f, 1.0f }, { 640.0f, 0.0f, 0.0f, 1.0f }, { 640.0f, 480.0f, 0.0f, 1.0f }, { 0.0f, 480.0f, 0.0f, 1.0f }
};
/* the texture with the shadows, moved by dx, dy pixels */
#define BLUR_RECT(dx, dy) \
    { 0.0f + (dx), 0.0f + (dy), 0.0f, 1.0f, 0xffffffff, 0.0f, 0.0f }, \
    { 640.0f + (dx), 0.0f + (dy), 0.0f, 1.0f, 0xffffffff, 640.0f, 0.0f }, \
    { 640.0f + (dx), 480.0f + (dy), 0.0f, 1.0f, 0xffffffff, 640.0f, 480.0f }, \
    { 0.0f + (dx), 480.0f + (dy), 0.0f, 1.0f, 0xffffffff, 0.0f, 480.0f }
#define N_BLUR 5
#define N_BLUR_DRAWN 3                                       /* the last two are never drawn */
static ShadowVertex blur_corners[N_BLUR * 4] = {
    BLUR_RECT(0.0f, 0.0f), BLUR_RECT(-2.5f, -2.5f), BLUR_RECT(2.5f, 2.5f), BLUR_RECT(-2.5f, 2.5f), BLUR_RECT(2.5f, -2.5f)
};

static void ScClipConstruct(ScClip *sc_clip, int w, int h)
{
    sc_clip->x0 = (0x800 - w / 2) << 4;
    sc_clip->y0 = (0x800 - h / 2) << 4;
    sc_clip->x1 = (0x800 + w / 2) << 4;
    sc_clip->y1 = (0x800 + h / 2) << 4;
}

/* XBOX: two functions of the PC are not in the Xbox program: ShadowFree (PC 0x0055e610) and ShadowMakeVertices (PC 0x0055e960). No function stands
   between CreateShadowFrameBuffer (0x15b040) and ShadowDraw (0x15b340) or elsewhere in this file's stretch (0x15b040 to 0x15b830), and those two,
   their only callers on the PC, match without them: the shadows go into a texture that screen_tex.c has made, and the corners are data. */

/* Sets up the PS2's three buffers and the screen of the shadow renderer. XBOX: all the sfFrameSet... called here but sfFrameSetClearColor are
   the program's empty function. */
// XBOX 0x0015b040 PC 0x0055e660
static void CreateShadowFrameBuffer(void)
{
    sfFrame *fr;
    sgScreen *scr;
    int w;
    int h;

    w = sfSysEnvDrawBufferWidth();
    h = sfSysEnvDrawBufferHeight();
    shadow_work.mainframe_w = w;
    shadow_work.mainframe_h = h;
    shadow_work.mainframe_zbp = sfSysEnvZBufferAddress() >> 6;
    shadow_work.mainframe_zpsm = sfSysEnvZBufferPixelFormat();
    shadow_work.sb_w = w;
    shadow_work.sb_h = h;

    /* the PS2's buffer for the count */
    sfFrameConstruct(&shadow_work.volume_buffer);
    sfFrameSetSize(&shadow_work.volume_buffer, shadow_work.sb_w, shadow_work.sb_h);
    sfFrameSetVRamAddr(&shadow_work.volume_buffer, 0xa8000);
    sfFrameSetPixelFormat(&shadow_work.volume_buffer, GS_PSMCT16S);
    sfFrameSetDither(&shadow_work.volume_buffer, 0);
    sfFrameSetZVRamAddr(&shadow_work.volume_buffer, 0xc8000);
    sfFrameSetZPixelFormat(&shadow_work.volume_buffer, GS_PSMZ16S);
    sfFrameSetZMode(&shadow_work.volume_buffer, 2, 1);
    sfFrameSetClearColor(&shadow_work.volume_buffer, 0, 0, 0, 0);
    ScClipConstruct(&shadow_work.volume_clip, shadow_work.sb_w, shadow_work.sb_h);
    sgTextureConstruct(&shadow_work.volume_buffer_tex, 0x2a00, GS_PSMCT16S, shadow_work.sb_w, shadow_work.sb_h);

    /* the screen for the shadow renderer */
    scr = &shadow_work.volume_screen;
    sgScreenConstruct(scr);
    sgScreenSetSize(scr, shadow_work.sb_w, shadow_work.sb_h);
    sgScreenSetCenter(scr, 0x800, 0x800);
    sgScreenSetZRange(scr, sfCameraScreenZMin(), sfCameraScreenZMax());
    sgScreenSetPixelAspect(scr, sfSysEnvPixelAspect());
    sgSVRenderStateSetScreen(scr);

    /* two more buffers of the PS2 */
    fr = &shadow_work.volume_zbuffer;
    sfFrameConstruct(fr);
    sfFrameSetSize(fr, shadow_work.sb_w, shadow_work.sb_h);
    sfFrameSetVRamAddr(fr, 0xc8000);
    sfFrameSetPixelFormat(fr, GS_PSMZ16S);
    sfFrameSetDither(fr, 0);
    sfFrameSetZMode(fr, 1, 0);
    sfFrameSetClearColor(fr, 0, 0, 0, 0);
    sgTextureConstruct(&shadow_work.volume_zbuffer_tex, 0x3200, GS_PSMZ16S, shadow_work.sb_w, shadow_work.sb_h);

    w = shadow_work.sb_w / 2;
    h = shadow_work.sb_h / 2;
    fr = &shadow_work.shadow_buffer;
    sfFrameConstruct(fr);
    sfFrameSetSize(fr, w, h);
    sfFrameSetVRamAddr(fr, 0xc8000);
    sfFrameSetPixelFormat(fr, GS_PSMCT32);
    sfFrameSetZMode(fr, 1, 0);
    sfFrameSetClearColor(fr, 0, 0, 0, 0);
    ScClipConstruct(&shadow_work.shadow_clip, w, h);
    sgTextureConstruct(&shadow_work.shadow_buffer_tex, 0x3200, GS_PSMCT32, w, h);
}

/* First target_tex[1] (screen_tex.c) is cleared and gets the shadow's color where the stencil buffer has a count. Then it is blended over the screen
   three times: in its place, 2.5 pixels to the left and up, and 2.5 to the right and down, so that the edges are softer.
   XBOX: the PC draws it twice, with more strength each time, and only in some places if its option "realtime shadows" is off. The Xbox asks for
   no option. The PC's fault in the last stage (a missing break: each scene gets the strength of scene 1) is not here. */
// XBOX 0x0015b340 PC 0x0055f660
static void ShadowDraw(void)
{
    DWORD color_op, color_arg1, alpha_op, alpha_arg1, color_op1;
    DWORD stencil, z, blend, src_blend, dest_blend, z_write, factor, stencil_func, cull;

    screenSetTarget(1);

    /* keep the states */
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_STENCILENABLE, &stencil);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_ZENABLE, &z);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_ALPHABLENDENABLE, &blend);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_SRCBLEND, &src_blend);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_DESTBLEND, &dest_blend);
    IDirect3DDevice8_GetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, &color_op);
    IDirect3DDevice8_GetTextureStageState(d3d_device, 0, D3DTSS_COLORARG1, &color_arg1);
    IDirect3DDevice8_GetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, &alpha_op);
    IDirect3DDevice8_GetTextureStageState(d3d_device, 0, D3DTSS_ALPHAARG1, &alpha_arg1);
    IDirect3DDevice8_GetTextureStageState(d3d_device, 1, D3DTSS_COLOROP, &color_op1);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_ZWRITEENABLE, &z_write);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, &factor);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_STENCILFUNC, &stencil_func);
    IDirect3DDevice8_GetRenderState(d3d_device, D3DRS_CULLMODE, &cull);

    /* one color, only where 0 is less than the count */
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ZWRITEENABLE, FALSE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILENABLE, TRUE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILREF, 0);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILFUNC, D3DCMP_LESS);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILFAIL, D3DSTENCILOP_KEEP);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ZENABLE, FALSE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ALPHABLENDENABLE, TRUE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_SRCBLEND, D3DBLEND_ONE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_DESTBLEND, D3DBLEND_ZERO);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 1, D3DTSS_COLOROP, D3DTOP_DISABLE);

    /* the shadow's color is black; the highest byte is its strength, of 255 */
    switch (gamew.stage) {
    case GAME_STAGE_3LDK:
    case GAME_STAGE_SUBWAY:
    case GAME_STAGE_PAST_HOME:
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x16000000);
        break;
    case GAME_STAGE_FOREST:
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x18000000);
        break;
    case GAME_STAGE_WATER:
        if (gamew.scene == SCENE_MZ31_TOWER) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0);
        else IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x20000000);
        break;
    case GAME_STAGE_BUILDING:
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x18000000);
        break;
    case GAME_STAGE_HOME:
    case GAME_STAGE_HOSPITAL:
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x15000000);
        break;
    case GAME_STAGE_LAST:
        if (gamew.scene == SCENE_LS01_ARRIVAL) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x0a000000);
        else IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x18000000);
        break;
    case GAME_STAGE_SPIRAL:
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x08000000);
        break;
    case GAME_STAGE_TUNNEL:
    default:
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x12000000);
        break;
    }
    if (DemoPlayFlag()) {                                    /* three demos have a strength of their own. SendMeshVU1 knows three more, without shadows */
        if (GetDemoID() == DEMO_SB01_CYNTHIA || GetDemoID() == DEMO_DOOR_TEXT) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x08000000);
        if (GetDemoID() == DEMO_FR01_ARRIVAL) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x30000000);
    }
    shaderSetVertex(VS_2D_RAW);
    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_QUADLIST, 1, screen_corners, sizeof(screen_corners[0]));

    /* blend it over the screen */
    IDirect3DDevice8_SetRenderTarget(d3d_device, d3d_screen_target, d3d_depth);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ZENABLE, FALSE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILENABLE, FALSE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ALPHATESTENABLE, FALSE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ALPHABLENDENABLE, TRUE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ADDRESSW, D3DTADDRESS_CLAMP);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    IDirect3DDevice8_SetTexture(d3d_device, 0, screenGetTargetTexture(1));
    shaderSetVertex(VS_2D_RAW);
    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_QUADLIST, N_BLUR_DRAWN, blur_corners, sizeof(blur_corners[0]));

    /* put the states back */
    IDirect3DDevice8_SetTexture(d3d_device, 0, NULL);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLOROP, color_op);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_COLORARG1, color_arg1);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAOP, alpha_op);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 0, D3DTSS_ALPHAARG1, alpha_arg1);
    IDirect3DDevice8_SetTextureStageState(d3d_device, 1, D3DTSS_COLOROP, color_op1);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILENABLE, stencil);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ZENABLE, z);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ALPHABLENDENABLE, blend);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_SRCBLEND, src_blend);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_DESTBLEND, dest_blend);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_ZWRITEENABLE, z_write);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, factor);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILFUNC, stencil_func);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_CULLMODE, cull);
}

// XBOX 0x0015b780 PC 0x0055ffe0
void sfShadowInit(void)
{
    shadow_work.density = 0x40;
    CreateShadowFrameBuffer();
}

// XBOX 0x0015b790 PC 0x0055fff0
void sfShadowSetDensity(int density) { shadow_work.density = density; }

/* Before the shadow volumes are drawn. zfail was for the PS2's renderer; DrawVolume (sg_svrender_vd_vu1.c) always counts where a volume's face lies
   behind what is drawn. */
// XBOX 0x0015b7a0 PC 0x00560000
void sfShadowSetDrawEnv(int zfail)
{
    shadow_work.usging_zfail = zfail;
    sgDmaDrawPathWait();
    sgDmaSetChannel(SG_DMA_VIF1, 1, 1, 0);
    sgSVRenderStateSetScreen(&shadow_work.volume_screen);
    sgSVRenderLoadVU1MicroProgram();
    sfFrameSetDrawFrame(&shadow_work.volume_buffer);
    sfFrameClearDrawFrameRGBA(&shadow_work.volume_buffer);
    if (zfail) sgSVRenderStateSetZFail(1);
    else sgSVRenderStateSetZFail(0);
}

// XBOX 0x0015b800 PC 0x00560070
void sfShadowReflectResult(void) { ShadowDraw(); }

/* Like sfShadowReflectResult, but for demos: it does nothing during the drawing that comes after the shadows, and it clears the count at the end.
   ratio is not used. By the name of the function it made the shadows weaker with the distance. */
// XBOX 0x0015b810 PC 0x00560080
void sfShadowReflectResultDistAlphaRefer(float ratio)
{
    if (!pcAfterShadowRender) {
        ShadowDraw();
        D3DDevice_Clear(0, NULL, D3DCLEAR_STENCIL, 0, 0.0f, 0);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
