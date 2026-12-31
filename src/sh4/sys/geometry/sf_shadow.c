/* sh4/sys/geometry/sf_shadow.c: draws the characters' shadows on the screen. The order in a frame: sfShadowSetDrawEnv; then each character draws
   its shadow volume (sfCharacterShadowDraw), and sgSVRenderDraw (sglib) counts in Direct3D's stencil buffer, for every pixel, the volumes it lies
   in; then sfShadowReflectResult makes the pixels with a count darker.
   The stencil buffer is the PC's way. On the PS2 the count was an image of its own in the video memory. The buffers for that are still set up
   here, but without effect. sgSVRender is given the screen too, but does not look at it. */
#include "sf_geometry.h"
#include "pc_d3d.h"
#include "sys_env.h"
#include "sg_texture.h"
#include "gamemain.h"
#include "game_misc.h"
#include "sg_dma.h"

typedef struct ScClip { int x0, y0, x1, y1; } ScClip;        /* corners in the PS2's 1/16 of a pixel */

static struct {                                              /* set up as on the PS2; nothing of it has an effect on the PC */
    sfFrame volume_buffer;                                   /* 000 */
    ScClip volume_clip;                                      /* 1f0 */
    sgTexture volume_buffer_tex;                             /* 200 */
    sgScreen volume_screen;                                  /* 210 */
    sfFrame volume_zbuffer;                                  /* 2b0 */
    sgTexture volume_zbuffer_tex;                            /* 4a0 */
    sfFrame shadow_buffer;                                   /* 4b0 */
    ScClip shadow_clip;                                      /* 6a0 */
    sgTexture shadow_buffer_tex;                             /* 6b0 */
    int mainframe_w;                                         /* 6c0 */
    int mainframe_h;                                         /* 6c4 */
    int mainframe_zbp;                                       /* 6c8 */
    int mainframe_zpsm;                                      /* 6cc */
    int sb_w;                                                /* 6d0 */
    int sb_h;                                                /* 6d4 */
    int usging_zfail;                                        /* 6d8 the developers' spelling */
    int density;                                             /* 6dc set by the game, but not used: see ShadowDraw */
} shadow_work;                                               /* 0x6e0 bytes */

/* not in the PS2 prototype */
#define SHADOW_FVF (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1)
typedef struct { float x, y, z, rhw; D3DCOLOR color; float u, v; } ShadowVertex;     /* a corner on the screen */
/* half of the background's color; its strength (alpha) is a / 2, or more if the background has an alpha */
#define SHADOW_COLOR(a) ((((int)frame_clear_color >> 24 | a) & 0xfe) << 23 | ((int)frame_clear_color >> 16 & 0xfe) << 15 \
    | ((int)frame_clear_color >> 8 & 0xfe) << 7 | ((int)frame_clear_color & 0xfe) >> 1)
#define N_BLUR 5
static float blur_offset[N_BLUR][2] = { { 0.0f, 0.0f }, { -2.0f, -2.0f }, { 2.0f, 2.0f }, { -2.0f, 2.0f }, { 2.0f, -2.0f } };
static int shadow_first_draw = 1;                            /* the first time ShadowDraw does not ask whether the room has shadows */
static IDirect3DTexture8 *shadow_tex = 0;                        /* the shadows alone, as large as the screen */
static IDirect3DVertexBuffer8 *shadow_vb = 0;                    /* one rectangle over the whole screen */
static IDirect3DVertexBuffer8 *shadow_blur_vb = 0;               /* five, each moved by blur_offset */

static void ScClipConstruct(ScClip *sc_clip, int w, int h)
{
    sc_clip->x0 = (0x800 - w / 2) << 4;
    sc_clip->y0 = (0x800 - h / 2) << 4;
    sc_clip->x1 = (0x800 + w / 2) << 4;
    sc_clip->y1 = (0x800 + h / 2) << 4;
}

// PC 0x0055e610
static void ShadowFree(void)
{
    if (shadow_tex) cacheReleaseTexture(shadow_tex);
    shadow_tex = 0;
    if (shadow_vb) cacheReleaseVertexBuffer(shadow_vb);
    shadow_vb = 0;
    if (shadow_blur_vb) cacheReleaseVertexBuffer(shadow_blur_vb);
    shadow_blur_vb = 0;
}

// PC 0x0055e660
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

    /* the PS2's buffer for the count. All the sfFrameSet... called here are empty on the PC */
    sfFrameConstruct(&shadow_work.volume_buffer);
    sfFrameSetSize(&shadow_work.volume_buffer, shadow_work.sb_w, shadow_work.sb_h);
    sfFrameSetVRamAddr(&shadow_work.volume_buffer, 0xa8000);
    sfFrameSetPixelFormat(&shadow_work.volume_buffer, GS_PSMCT16S);
    sfFrameSetDither(&shadow_work.volume_buffer, 0);
    sfFrameSetZVRamAddr(&shadow_work.volume_buffer, 0xc8000);
    sfFrameSetZPixelFormat(&shadow_work.volume_buffer, GS_PSMZ16S);
    sfFrameSetZMode(&shadow_work.volume_buffer, 2, 1);
    ScClipConstruct(&shadow_work.volume_clip, shadow_work.sb_w, shadow_work.sb_h);
    sgTextureConstruct(&shadow_work.volume_buffer_tex, 0x2a00, GS_PSMCT16S, shadow_work.sb_w, shadow_work.sb_h);

    /* the screen for the shadow renderer, which does not look at it on the PC */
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
    sgTextureConstruct(&shadow_work.volume_zbuffer_tex, 0x3200, GS_PSMZ16S, shadow_work.sb_w, shadow_work.sb_h);

    w = shadow_work.sb_w / 2;
    h = shadow_work.sb_h / 2;
    fr = &shadow_work.shadow_buffer;
    sfFrameConstruct(fr);
    sfFrameSetSize(fr, w, h);
    sfFrameSetVRamAddr(fr, 0xc8000);
    sfFrameSetPixelFormat(fr, GS_PSMCT32);
    sfFrameSetZMode(fr, 1, 0);
    ScClipConstruct(&shadow_work.shadow_clip, w, h);
    sgTextureConstruct(&shadow_work.shadow_buffer_tex, 0x3200, GS_PSMCT32, w, h);

    if (shadow_tex) ShadowFree();
    cacheCreateTexture(d3d_device, d3d_width, d3d_height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &shadow_tex, 1);
}

/* one corner of a rectangle over the whole screen; a rectangle is two triangles */
#define SET_CORNER(p, px, py, tu, tv) \
    (p).x = px; (p).y = py; (p).z = 0.0f; (p).rhw = 1.0f; (p).color = 0xffffffff; (p).u = tu; (p).v = tv

/* shadow_vb is made once, shadow_blur_vb is written again in every frame. */
// PC 0x0055e960
static void ShadowMakeVertices(void)
{
    ShadowVertex *v = 0;
    int i;

    if (!shadow_vb) {
        cacheCreateVertexBuffer(d3d_device, 6 * sizeof(ShadowVertex), 0, SHADOW_FVF, D3DPOOL_MANAGED, &shadow_vb, 1);
        d3dBufferLock(shadow_vb, 0, 0, (BYTE **)&v, D3DLOCK_NOSYSLOCK);
        SET_CORNER(v[0], 0.0f, 0.0f, 0.0f, 0.0f);
        SET_CORNER(v[1], (float)d3d_width, 0.0f, 1.0f, 0.0f);
        SET_CORNER(v[2], 0.0f, (float)d3d_height, 0.0f, 1.0f);
        SET_CORNER(v[3], (float)d3d_width, 0.0f, 1.0f, 0.0f);
        SET_CORNER(v[4], (float)d3d_width, (float)d3d_height, 1.0f, 1.0f);
        SET_CORNER(v[5], 0.0f, (float)d3d_height, 0.0f, 1.0f);
        d3dBufferUnlock(shadow_vb);
    }
    if (!shadow_blur_vb) {
        cacheCreateVertexBuffer(d3d_device, N_BLUR * 6 * sizeof(ShadowVertex), 0, SHADOW_FVF, D3DPOOL_MANAGED, &shadow_blur_vb, 1);
    }
    d3dBufferLock(shadow_blur_vb, 0, 0, (BYTE **)&v, D3DLOCK_NOSYSLOCK);
    for (i = 0; i < N_BLUR; i++) {
        SET_CORNER(v[0], blur_offset[i][0], blur_offset[i][1], 0.0f, 0.0f);
        SET_CORNER(v[1], (float)d3d_width + blur_offset[i][0], blur_offset[i][1], 1.0f, 0.0f);
        SET_CORNER(v[2], blur_offset[i][0], (float)d3d_height + blur_offset[i][1], 0.0f, 1.0f);
        SET_CORNER(v[3], (float)d3d_width + blur_offset[i][0], blur_offset[i][1], 1.0f, 0.0f);
        SET_CORNER(v[4], (float)d3d_width + blur_offset[i][0], (float)d3d_height + blur_offset[i][1], 1.0f, 1.0f);
        SET_CORNER(v[5], blur_offset[i][0], (float)d3d_height + blur_offset[i][1], 0.0f, 1.0f);
        v += 6;
    }
    d3dBufferUnlock(shadow_blur_vb);
}

/* First shadow_tex is cleared and gets the shadow's color where the stencil buffer has a count. Then shadow_tex is blended over the screen twice,
   the second time moved by two pixels, so that the edges are softer.
   With the option "realtime shadows" off there are shadows only in these places: two scenes of the hospital, the flat's bedroom (not during
   demos), and the cells of the water prison: scenes 2 to 30 without 3, 11, 13, 21 and 23. sfCharacterShadowDraw has the same list. */
// PC 0x0055f660
static void ShadowDraw(void)
{
    IDirect3DSurface8 *surface;
    DWORD color_op, color_arg1, alpha_op, alpha_arg1, color_op1;
    DWORD stencil, z, blend, src_blend, dest_blend, z_write, factor, stencil_func, cull;
    int draw = 0;

    if (!miscOptionGetPtr()->realtime_shadow && !shadow_first_draw) {
        if (gamew.stage == GAME_STAGE_HOSPITAL) {
            if (gamew.scene != SCENE_HS31_WHEELCHAIR && gamew.scene != SCENE_HS01_ARRIVAL) return;
        } else {
            if (gamew.stage == GAME_STAGE_3LDK) {
                if (gamew.scene != SCENE_RL01_BEDROOM) return;
                if (!DemoPlayFlag()) draw = 1;
            }
            /* the cells: all scenes of the three floors but the corridors around them and the rooms in the middle */
            if (gamew.stage == GAME_STAGE_WATER
                && (gamew.scene == 2 || gamew.scene == 4 || gamew.scene == 5 || gamew.scene == 6 || gamew.scene == 7 || gamew.scene == 8
                    || gamew.scene == 9 || gamew.scene == 10 || gamew.scene == 12 || gamew.scene == 14 || gamew.scene == 15
                    || gamew.scene == 16 || gamew.scene == 17 || gamew.scene == 18 || gamew.scene == 19 || gamew.scene == 20
                    || gamew.scene == 22 || gamew.scene == 24 || gamew.scene == 25 || gamew.scene == 26 || gamew.scene == 27
                    || gamew.scene == 28 || gamew.scene == 29 || gamew.scene == 30)) draw = 1;
            if (!draw) return;
        }
    }

    /* draw into shadow_tex */
    ShadowMakeVertices();
    shadow_first_draw = 0;
    d3dTextureGetSurface(shadow_tex, 0, &surface);
    IDirect3DDevice8_SetRenderTarget(d3d_device, surface, d3d_depth);
    IDirect3DDevice8_Clear(d3d_device, 0, NULL, D3DCLEAR_TARGET, 0, 0.0f, 0);
    if (surface) IDirect3DSurface8_Release(surface);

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
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_FOGENABLE, FALSE);

    /* the shadow's color: black, or half the color of the background; the highest byte is its strength */
    switch (gamew.stage) {
    case GAME_STAGE_3LDK:
    case GAME_STAGE_SUBWAY:
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x32000000);
        break;
    case GAME_STAGE_FOREST:
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x3c000000);
        break;
    case GAME_STAGE_WATER:
        if (gamew.scene == SCENE_MZ31_TOWER) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0);
        else IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x50000000);
        break;
    case GAME_STAGE_BUILDING:
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x3c000000);
        break;
    case GAME_STAGE_HOME:
    case GAME_STAGE_HOSPITAL:
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x34000000);
        break;
    case GAME_STAGE_LAST:
        if (gamew.scene == SCENE_LS01_ARRIVAL) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, SHADOW_COLOR(0x5a));
        else IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x3c000000);
        /* BUG (original): the break is missing, so what was set just now has no effect: every scene of this stage gets the color meant for scene 1 */
        /* fall through */
    case GAME_STAGE_TUNNEL:
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, SHADOW_COLOR(0x5a));
        break;
    case GAME_STAGE_SPIRAL:
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, SHADOW_COLOR(0x28));
        break;
    case GAME_STAGE_PAST_HOME:
    default:
        IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x2d000000);
        break;
    }
    if (DemoPlayFlag()) {                                    /* some demos have a strength of their own; 0: no shadows to be seen */
        if (GetDemoID() == DEMO_SB01_CYNTHIA || GetDemoID() == DEMO_DOOR_TEXT) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x14000000);
        if (GetDemoID() == DEMO_FR01_ARRIVAL) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0x78000000);
        if (GetDemoID() == DEMO_MZ33_GATE) IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_TEXTUREFACTOR, 0);
    }
    IDirect3DDevice8_SetVertexShader(d3d_device, SHADOW_FVF);
    IDirect3DDevice8_SetPixelShader(d3d_device, 0);
    d3dSetStreamSource(d3d_device, 0, shadow_vb, sizeof(ShadowVertex));
    IDirect3DDevice8_DrawPrimitive(d3d_device, D3DPT_TRIANGLELIST, 0, 2);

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
    d3dSetTexture(d3d_device, 0, shadow_tex);
    d3dSetStreamSource(d3d_device, 0, shadow_blur_vb, sizeof(ShadowVertex));
    IDirect3DDevice8_DrawPrimitive(d3d_device, D3DPT_TRIANGLELIST, 0, 4);         /* only the first two of the five rectangles */

    /* put the states back */
    d3dSetStreamSource(d3d_device, 0, NULL, 0);
    shaderSetVertex(-1);
    d3dSetTexture(d3d_device, 0, NULL);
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

// PC 0x0055ffe0
void sfShadowInit(void)
{
    shadow_work.density = 0x40;
    CreateShadowFrameBuffer();
}

// PC 0x0055fff0
void sfShadowSetDensity(int density) { shadow_work.density = density; }

/* Before the shadow volumes are drawn. zfail was for the PS2's renderer; the PC always counts where a volume's face lies behind what is drawn. */
// PC 0x00560000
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

// PC 0x00560070
void sfShadowReflectResult(void) { ShadowDraw(); }

/* Like sfShadowReflectResult, but for demos: it does nothing during the drawing that comes after the shadows, and it clears the count at the end.
   ratio is not used on the PC. By the name of the function it made the shadows weaker with the distance. */
// PC 0x00560080
void sfShadowReflectResultDistAlphaRefer(float ratio)
{
    if (!pcAfterShadowRender) {
        ShadowDraw();
        IDirect3DDevice8_Clear(d3d_device, 0, NULL, D3DCLEAR_STENCIL, 0, 0.0f, 0);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
