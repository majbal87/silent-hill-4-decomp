/* sh4/sys/raster/sf_filter_noise.c: the noise over the picture. White noise covers it with small squares of grain, each cut at random from
   one texture; film noise draws the specks and scratches of an old film ("virt": the scratches are vertical lines). */
#include "game_filter.h"
#include "sf_2d.h"
#include "sg_math.h"
#include "pc_d3d.h"
#include "sys_storage.h"
#include "sys_env.h"            /* sfSysEnvDrawBufferHeight */
#include <stdlib.h>
#include <string.h>

/* a scratch: a line from the top of the picture to the bottom, which trembles for a while and goes */
typedef struct {
    int pos;                                /* 00 its left side, in pixels */
    int h;                                  /* 04 how wide */
    int speed;                              /* 08 5 to 20: in each frame it jumps by 0 to speed - 1, less 8, ... */
    int dig;                                /* 0c ... times this, 1 or -1 */
    int u;                                  /* 10 a place in the texture; nothing reads it (draw_virt takes a new one in every frame) */
    int count;                              /* 14 frames left; 0: this place is free */
} VirtWork;

#define VIRT_MAX 16
#define TEX_NOISE FILE_SYSTEM_LOAD

static VirtWork vwork[VIRT_MAX];
static sgTexData *noise_dat = 0;

/* A random number as this file takes it on the Xbox: the C library's rand(), which gives 0 to 0x7fff, so the "% 0xffff" changes nothing.
   The PC version takes sgMathRandI() in these places. The name is ours. */
#define NOISE_RAND() (rand() % 0xffff)

/* a new scratch, if there is a free place */
// XBOX 0x00163610 PC 0x00566ca0
static void set_virt(void)
{
    int i;

    for (i = 0; i < VIRT_MAX; i++) {
        if (vwork[i].count == 0) {
            vwork[i].pos = NOISE_RAND() % 640;
            vwork[i].h = NOISE_RAND() % 8 + 5;
            vwork[i].speed = NOISE_RAND() % 16 + 5;
            vwork[i].dig = NOISE_RAND() % 2 * 2 - 1;
            vwork[i].count = NOISE_RAND() % 64 + 16;
            vwork[i].u = NOISE_RAND() % 8 * 8 + 64;
            return;
        }
    }
}

/* how many scratches there are */
// XBOX 0x00163710 PC 0x00566dc0
static int count_virt(void)
{
    int i, c;
    for (c = 0, i = 0; i < VIRT_MAX; i++) {
        if (vwork[i].count) c++;
    }
    return c;
}

/* One rectangle of the noise texture into the list of points: u, v in pixels of the texture, x, y in pixels of the screen. Always returns 1.
   Only the Xbox has this function and the next; their names are ours. */
// XBOX 0x00163750
int NoiseSprite(u16 u0, u16 v0, u16 u1, u16 v1, short x0, short y0, short x1, short y1, u32 col)
{
    pcPrimRect((float)x0, (float)y0, (float)x1, (float)y1, (float)u0, (float)v0, (float)u1, (float)v1, col, col);
    return 1;
}

/* Draws the collected rectangles with the noise texture. Always returns 1. */
// XBOX 0x001637e0
int NoiseDraw(int filter)
{
    noise_dat = sgTexArcGetTexture(sfFileArcGetAddress(TEX_NOISE), 0);
    pcTexSet(noise_dat, 0);
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX, TEST_ALL_NO_ATE, 1, noise_dat, -1.0f, -1.0f, NULL, 0.0f, filter, PC_SPACE_640);
    return 1;
}

// XBOX 0x00163840 PC 0x00566e20
static void draw_virt(u32 col)
{
    int i, u;

    for (i = 0; i < VIRT_MAX; i++) {
        if (vwork[i].count) {
            vwork[i].pos += (NOISE_RAND() % vwork[i].speed - 8) * vwork[i].dig;
            u = NOISE_RAND() % 8 * 8 + 64;
            NoiseSprite(u, 0, u + 8, 128, vwork[i].pos, 0, vwork[i].pos + vwork[i].h, (float)sfSysEnvDrawBufferHeight() * 1.0714285f, col);
            vwork[i].count--;
        }
    }
}

// XBOX 0x00163930 PC 0x00567020
void sfFilterNoiseInit(void)
{
    memset(vwork, 0, sizeof(vwork));
}

/* Draws the noise of one frame. mode: sfFilterNoiseType; other modes do nothing. Film: in half of the frames a speck at a random place, now and then
   a new scratch, and the scratches there are. White: the whole screen in squares of 16 pixels cut at random from the texture, at half the depth.
   depth: how strong, up to 128, and three quarters of that are used. XBOX: the PC takes up to 255 and all of it, fills an array of its own
   instead of the list of points, and draws that with Direct3D. */
// XBOX 0x00163950 PC 0x00567040
void sfFilterNoiseSet(int mode, int depth)
{
    int set_f;                              /* a speck in this frame: one frame in two. Not set for white noise, which does not use it */
    u32 col;

    if (mode > SF_NOISE_WHITE) return;
    if (mode == SF_NOISE_FILM) {
        set_f = NOISE_RAND() % 2 == 0;
        if (NOISE_RAND() % 16 == 0) set_virt();
        if (count_virt() == 0 && set_f == 0) return;
    }
    if (depth >= 128) depth = 128;
    depth = (int)((float)depth * 0.75f);
    if (mode == SF_NOISE_WHITE) col = depth / 2 << 24 | 0x808080;
    else col = depth << 24 | 0x808080;
    pcPrimClear();
    if (mode == SF_NOISE_WHITE) {
        int x, y, u, v;

        for (y = 0; y < 30; y++) {
            for (x = 0; x < 40; x++) {
                u = NOISE_RAND() % 4 * 16;
                v = NOISE_RAND() % 4 * 16;
                NoiseSprite(u, v, u + 16, v + 16, x * 16, y * 16, x * 16 + 16, y * 16 + 16, col);
            }
        }
    } else {
        if (set_f) {
            int x, y, w, h, u, v;

            u = NOISE_RAND() % 4 * 16;
            v = (NOISE_RAND() % 4 + 4) * 16;
            x = NOISE_RAND() % 627;
            y = NOISE_RAND() % 467;
            w = NOISE_RAND() % 64 + 12;
            h = NOISE_RAND() % 64 + 12;
            NoiseSprite(u, v, u + 16, v + 16, x, y, x + w, y + h, col);
        }
        if (count_virt()) draw_virt(col);
    }
    NoiseDraw(1);
}

/* The PC's sfFilterNoiseSetState (0x567850), which sets Direct3D's states for the noise and draws nothing, is not in the Xbox program:
   sfFilterSharpLow (0x163c30) follows at once, and its only caller, noise_draw (0x3a570), has no call in its place. */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
