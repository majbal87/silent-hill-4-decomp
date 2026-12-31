/* sh4/game/gamemain/game_peep.c: Henry looks through one of the two holes of his flat: the peephole of the front door, or the hole in the wall to
   Eileen's room. The events (event/3ldk0/ev_3ldk0_peepdoor.c, ev_3ldk0_peeproom.c) and the demos (demo/demo_event_rl.c) show what is behind them. In
   each frame they call GamePeep, which draws the hole over the picture as it is then.

   The door's peephole has a lens: the picture is copied from the screen and drawn again as a bulging disk (DrawLens). Over it comes the edge of the
   hole, and black around that (HoleDraw). The hole in the wall has only an edge, as large as the screen.

   In demos 58 and 59 someone knocks at the door, and the peephole shakes: the four GamePeepShake functions move it or change its size, and it comes
   to rest by itself. All measures are in pixels of the PS2's screen, 512 x 448. */
#include "gamemain.h"
#include "sf_2d.h"
#include "pc_d3d.h"
#include "sys_storage_files.h"

typedef struct {
    float x;                                    /* 0 not used */
    float y;                                    /* 4 how far the peephole is moved, in pixels; above 0: down */
    float scale;                                /* 8 how much larger it is: 0.06 is 6 percent */
} PeepingWork;
static PeepingWork peeping_work;
#define EDGE_COLOR 0x80505050                   /* the texture is darkened: 0x80 would leave it as it is */

/* Does nothing. */
// PC 0x00401000
void GamePeepInit(void) {}

static PeepingWork *GamePeepGetWork(void) { return &peeping_work; }

// PC 0x004f9330
void GamePeepShakeUp(void)
{
    PeepingWork *wk = GamePeepGetWork();
    wk->y -= 10.0f;
}

// PC 0x004f9350
void GamePeepShakeDown(void)
{
    PeepingWork *wk = GamePeepGetWork();
    wk->y += 10.0f;
}

// PC 0x004f9370
void GamePeepShakeBig(void)
{
    PeepingWork *wk = GamePeepGetWork();
    wk->scale += 0.06f;
}

// PC 0x004f9390
void GamePeepShakeSmall(void)
{
    PeepingWork *wk = GamePeepGetWork();
    wk->scale -= 0.06f;
}

static void DrawLens(void);
static void HoleDraw(int which_peep);

/* Draws the hole over the picture. which_peep: PEEP_DOOR or PEEP_WALL. */
// PC 0x004f9bb0
void GamePeep(int which_peep)
{
    PeepingWork *wk;

    /* the shaking: each frame of a demo takes half of it away */
    if (DemoPlayFlag()) {
        wk = GamePeepGetWork();
        wk->y *= 0.5f;
        wk->scale *= 0.5f;
    }

    if (which_peep == PEEP_DOOR) DrawLens();
    HoleDraw(which_peep);
}

#define LENS_SECTORS 32.0f
#define LENS_RINGS 16.0f
#define LENS_RADIUS 200.0f
#define LENS_PI 3.1415927f
/* The angle of a sector's side, and how high a ring lies on the half ball: 0 for the outermost.
   MATCH: these have to be macros, and lensPoint a function (docs/evidence.md) */
#define LENS_ANGLE(i) ((i) * (2.0f * LENS_PI / LENS_SECTORS))
#define LENS_RISE(j) ((LENS_RINGS - (j)) * (LENS_PI / 2.0f / LENS_RINGS))

#define LENS_PRIM (PRIM_UV | PRIM_TEXTURE | PRIM_TRIANGLE_STRIP)       /* without PRIM_BLEND: ALPHA has no effect */

/* one more point of the disk: its place on the screen, and in the copied picture from 0 to 1 */
static __inline void lensPoint(float x, float y, float u, float v) { pcPrimPoint(x, y, 0.0f, u, v, 0x80808080); }

/* Copies the picture from the screen and draws it again as a disk of 32 sectors with 16 rings. In the copied picture the rings are equally wide. On
   the screen they lie like rings on a half ball seen from above: wide in the middle, narrow at the edge. So the middle of the view is
   magnified, about one and a half times. The disk covers its own part of the picture; outside of it the old picture stays, for HoleDraw to cover. */
// PC 0x004f93b0
static void DrawLens(void)
{
    float w, h;
    int i;
    int j;
    PeepingWork *wk = GamePeepGetWork();
    void *tex = pcScreenCapture(&w, &h);

    for (i = 0; i < LENS_SECTORS; i++) {
        /* a sector is a strip of triangles from the middle outwards, two points for each ring: one on each of its sides */
        pcPrimClear();
        lensPoint(256.0f, (int)wk->y + 224, 0.5f, wk->y * (1.0f / 448.0f) + 0.5f);
        for (j = 1; j <= LENS_RINGS; j++) {
            float x, y, u, v;
            int r = (int)(LENS_RADIUS * (1.0f + wk->scale));

            u = (sgMathCosF(LENS_ANGLE(i)) * (r * (float)j / LENS_RINGS) + 256.0f) * (1.0f / 512.0f);
            v = (sgMathSinF(LENS_ANGLE(i)) * (r * (float)j / LENS_RINGS) + wk->y + 224.0f) * (1.0f / 448.0f);
            x = r * sgMathCosF(LENS_ANGLE(i)) * sgMathCosF(LENS_RISE(j)) + 256.0f;
            y = r * sgMathSinF(LENS_ANGLE(i)) * sgMathCosF(LENS_RISE(j)) + wk->y + 224.0f;
            lensPoint(x, y, u, v);

            u = (sgMathCosF(LENS_ANGLE(i + 1)) * (r * (float)j / LENS_RINGS) + 256.0f) * (1.0f / 512.0f);
            v = (sgMathSinF(LENS_ANGLE(i + 1)) * (r * (float)j / LENS_RINGS) + wk->y + 224.0f) * (1.0f / 448.0f);
            x = r * sgMathCosF(LENS_ANGLE(i + 1)) * sgMathCosF(LENS_RISE(j)) + 256.0f;
            y = r * sgMathSinF(LENS_ANGLE(i + 1)) * sgMathCosF(LENS_RISE(j)) + wk->y + 224.0f;
            lensPoint(x, y, u, v);
        }
        pcPrimDraw(ALPHA_ONLY, LENS_PRIM, TEST_ALL_NO_Z, 0, tex, 1.0f, 1.0f, 0, 0.0f, 1, PC_SPACE_PS2);
    }
}

/* Draws the edge of the hole, a texture with a see-through middle, and what is black around it. */
// PC 0x004f96f0
static void HoleDraw(int which_peep)
{
    int width;
    int height;
    int blank_width;
    int blank_height;
    sgTexData *tex;
    unsigned int cbp;
    PeepingWork *wk;
    float x0;                                   /* the left side of the edge, its top ... */
    float y0;
    float y1;                                   /* ... and where the black below it begins */
    static sf2dQuad img;                        /* the edge */
    static sf2dQuad blank;                      /* the black */

    if (which_peep == PEEP_DOOR) {
        wk = GamePeepGetWork();
        tex = sf2dGetTex(PEEP_TEX_DOOR, 0);
        cbp = sf2dGetCBP(PEEP_TEX_DOOR, 0);

        /* the edge: 408 wide and as high as the screen, in its middle, but for the shaking */
        sf2dConstruct(&img, SF_2D_QUAD);
        width = sfSysEnvDrawBufferHeight() - 40;
        width = width * (1.0f + wk->scale);
        height = sfSysEnvDrawBufferHeight();
        height = height * (1.0f + wk->scale);
        blank_width = (sfSysEnvDrawBufferWidth() - width) / 2.0f;
        blank_height = (sfSysEnvDrawBufferHeight() - height) / 2.0f;
        x0 = blank_width;
        y0 = blank_height + wk->y;
        y1 = height + wk->y + y0;               /* BUG (original), probably: y0 has wk->y in it already. Too small to be seen */
        sf2dQuadSetXYWH(&img, x0, y0, width, height);
        sf2dQuadSetColor(&img, EDGE_COLOR, EDGE_COLOR, EDGE_COLOR, EDGE_COLOR);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dQuadSetUV(&img, 0, 0, 256, 256);
        sf2dSetAlpha(&img, SF_2D_QUAD, ALPHA_MIX_80);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetTexData(&img, SF_2D_QUAD, tex, 1, 0);
        sf2dSetClutData(&img, SF_2D_QUAD, cbp, 0);
        sf2dDraw(&img, SF_2D_QUAD);

        /* four black quads around it: left, right, above and below. Each overlaps the edge by 5 pixels, so that no gap can be seen */
        sf2dConstruct(&blank, SF_2D_QUAD);
        sf2dQuadSetXYWH(&blank, 0.0f, 0.0f, x0 + 5.0f, sfSysEnvDrawBufferHeight());
        sf2dQuadSetColor(&blank, 0, 0, 0, 0);
        sf2dPrimRegOff(&blank, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dDraw(&blank, SF_2D_QUAD);

        sf2dConstruct(&blank, SF_2D_QUAD);
        sf2dQuadSetXYWH(&blank, x0 + width - 5.0f, 0.0f, blank_width + 10.0f, sfSysEnvDrawBufferHeight());
        sf2dQuadSetColor(&blank, 0, 0, 0, 0);
        sf2dPrimRegOff(&blank, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dDraw(&blank, SF_2D_QUAD);
        if (y0 > 0.0f) {
            sf2dConstruct(&blank, SF_2D_QUAD);
            sf2dQuadSetXYWH(&blank, 0.0f, 0.0f, sfSysEnvDrawBufferWidth(), y0 + 5.0f);
            sf2dQuadSetColor(&blank, 0, 0, 0, 0);
            sf2dPrimRegOff(&blank, SF_2D_QUAD, PRIM_TEXTURE);
            sf2dDraw(&blank, SF_2D_QUAD);
        }
        if (y1 < sfSysEnvDrawBufferHeight()) {
            sf2dConstruct(&blank, SF_2D_QUAD);
            sf2dQuadSetXYWH(&blank, 0.0f, y1 - 5.0f, sfSysEnvDrawBufferWidth(), sfSysEnvDrawBufferHeight() - y1 + 10.0f);
            sf2dQuadSetColor(&blank, 0, 0, 0, 0);
            sf2dPrimRegOff(&blank, SF_2D_QUAD, PRIM_TEXTURE);
            sf2dDraw(&blank, SF_2D_QUAD);
        }
    } else {
        tex = sf2dGetTex(PEEP_TEX_WALL, 0);
        cbp = sf2dGetCBP(PEEP_TEX_WALL, 0);

        sf2dConstruct(&img, SF_2D_QUAD);
        width = sfSysEnvDrawBufferWidth();
        height = sfSysEnvDrawBufferHeight();
        sf2dQuadSetXYWH(&img, 0.0f, 0.0f, width, height);
        sf2dQuadSetColor(&img, EDGE_COLOR, EDGE_COLOR, EDGE_COLOR, EDGE_COLOR);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dQuadSetUV(&img, 10, 0, 246, 256);
        sf2dSetAlpha(&img, SF_2D_QUAD, ALPHA_MIX_80);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetTexData(&img, SF_2D_QUAD, tex, 1, 0);
        sf2dSetClutData(&img, SF_2D_QUAD, cbp, 0);
        sf2dDraw(&img, SF_2D_QUAD);
    }
}

/* ORDER: 4 bytes that nothing uses. Whose they are and what stood there is not known (docs/evidence.md). */
static int unused_107c078 = 0;
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
