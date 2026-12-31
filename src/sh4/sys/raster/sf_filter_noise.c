/* sh4/sys/raster/sf_filter_noise.c: the noise over the picture. White noise covers it with small squares of grain, each cut at random from
   one texture; film noise draws the specks and scratches of an old film ("virt": the scratches are vertical lines). */
#include "game_filter.h"
#include "sf_2d.h"
#include "sg_math.h"            /* sgMathRandI */
#include "pc_d3d.h"
#include "sys_storage.h"
#include <stdlib.h>
#include <string.h>

/* a scratch: a line from the top of the picture to the bottom, which trembles for a while and goes */
typedef struct {
    int pos;                                /* 00 its left side, in pixels */
    int h;                                  /* 04 how wide */
    int speed;                              /* 08 5 to 20: in each frame it jumps by 0 to speed - 1, less 8, ... */
    int dig;                                /* 0c ... times this, 1 or -1 */
    int u;                                  /* 10 its place in the texture; not used on the PC */
    int count;                              /* 14 frames left; 0: this place is free */
} VirtWork;

#define VIRT_MAX 16
#define VERTEX_MAX 10240
#define TEX_NOISE FILE_SYSTEM_LOAD

static pcVertex vertex[VERTEX_MAX];         /* 137fa30 */
static VirtWork vwork[VIRT_MAX];            /* 13c5a30 */
static sgTexData *noise_dat = 0;                /* 13c5bb0 */
static int vertex_num = 0;                      /* 13c5bb4 */

/* one more corner of a triangle, and one more rectangle as two triangles; ours. The copy of vertex_num is in the original (its value is
   written back last) */
#define SET_VERTEX(n, px, py, pu, pv) \
    vertex[n].x = (px); \
    vertex[n].y = (py); \
    vertex[n].z = 0.0f; \
    vertex[n].w = 1.0f; \
    vertex[n].col = col; \
    vertex[n].u = (pu); \
    vertex[n].v = (pv);
#define ADD_RECT(x0, y0, x1, y1, u0, v0, u1, v1) { \
    int n = vertex_num; \
    SET_VERTEX(n, x0, y0, u0, v0) \
    SET_VERTEX(n + 1, x1, y0, u1, v0) \
    SET_VERTEX(n + 2, x0, y1, u0, v1) \
    SET_VERTEX(n + 3, x1, y0, u1, v0) \
    SET_VERTEX(n + 4, x1, y1, u1, v1) \
    SET_VERTEX(n + 5, x0, y1, u0, v1) \
    vertex_num += 6; \
}

/* a new scratch, if there is a free place */
// PC 0x00566ca0
static void set_virt(void)
{
    int i;

    for (i = 0; i < VIRT_MAX; i++) {
        if (vwork[i].count == 0) {
            vwork[i].pos = sgMathRandI() % d3d_width;
            vwork[i].h = sgMathRandI() % 8 + 5;
            vwork[i].speed = sgMathRandI() % 16 + 5;
            vwork[i].dig = sgMathRandI() % 2 * 2 - 1;
            vwork[i].count = sgMathRandI() % 64 + 16;
            vwork[i].u = sgMathRandI() % 8 * 8 + 64;
            return;
        }
    }
}

/* how many scratches there are */
// PC 0x00566dc0
static int count_virt(void)
{
    int i, c;
    for (c = 0, i = 0; i < VIRT_MAX; i++) {
        if (vwork[i].count) c++;
    }
    return c;
}

// PC 0x00566e20
static void draw_virt(u32 col)
{
    int i, u;
    float x0, x1, y1, u0, u1;

    for (i = 0; i < VIRT_MAX; i++) {
        if (vwork[i].count) {
            vwork[i].pos += (sgMathRandI() % vwork[i].speed - 8) * vwork[i].dig;
            u = sgMathRandI() % 8 * 8 + 64;
            u0 = (float)u / 128.0f;
            u1 = (float)(u + 8) / 128.0f;
            x0 = (float)vwork[i].pos;
            x1 = (float)(vwork[i].pos + vwork[i].h);
            y1 = (float)d3d_height;
            ADD_RECT(x0, 0.0f, x1, y1, u0, 0.0f, u1, 1.0f)
            vwork[i].count--;
        }
    }
}

// PC 0x00567020
void sfFilterNoiseInit(void)
{
    memset(vwork, 0, sizeof(vwork));
}
/* Direct3D's states for the noise, and its texture; ours */
#define NOISE_STATES() \
    IDirect3DDevice8_SetVertexShader(d3d_device, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1); \
    SET_RS(D3DRS_ALPHABLENDENABLE, TRUE); \
    SET_RS(D3DRS_BLENDOP, D3DBLENDOP_ADD); \
    SET_RS(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA); \
    SET_RS(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA); \
    SET_RS(D3DRS_ZFUNC, D3DCMP_ALWAYS); \
    SET_RS(D3DRS_ZWRITEENABLE, FALSE); \
    SET_RS(D3DRS_SPECULARENABLE, FALSE); \
    SET_RS(D3DRS_CULLMODE, D3DCULL_NONE); \
    SET_RS(D3DRS_COLORWRITEENABLE, 0xf); \
    SET_RS(D3DRS_FOGENABLE, FALSE); \
    noise_dat = sgTexArcGetTexture(sfFileArcGetAddress(TEX_NOISE), 0); \
    pcTexSet(noise_dat, 0); \
    SET_TSS(0, D3DTSS_COLOROP, D3DTOP_MODULATE); \
    SET_TSS(0, D3DTSS_COLORARG1, D3DTA_TEXTURE); \
    SET_TSS(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE); \
    SET_TSS(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE); \
    SET_TSS(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE); \
    SET_TSS(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE); \
    SET_TSS(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP); \
    SET_TSS(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP); \
    SET_TSS(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR); \
    SET_TSS(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR); \
    SET_TSS(0, D3DTSS_MIPFILTER, D3DTEXF_NONE);

/* mode: sfFilterNoiseType; other modes do nothing. depth: how strong, 0..255; white noise gets half of it. On the PS2 128 was
   full strength, and no caller asks for more than that here either, so the grain is about half as strong (docs/faults.md) */
// PC 0x00567040
void sfFilterNoiseSet(int mode, int depth)
{
    int set_f;                              /* a speck in this frame: one frame in two */
    u32 col;

    if (mode > SF_NOISE_WHITE) return;
    if (mode == SF_NOISE_FILM) {
        set_f = sgMathRandI() % 2 == 0;
        if (sgMathRandI() % 16 == 0) set_virt();
        if (count_virt() == 0 && set_f == 0) return;
    }
    if (depth > 255) depth = 255;
    if (mode == SF_NOISE_WHITE) col = depth / 2 << 24 | 0xffffff;
    else col = depth << 24 | 0xffffff;
    vertex_num = 0;
    if (mode == SF_NOISE_WHITE) {
        int x, y, u, v;
        float w = (float)d3d_width;
        float h = (float)d3d_height;
        w /= 40.0f;
        h /= 30.0f;
        for (y = 0; y < 30; y++) {
            for (x = 0; x < 40; x++) {
                float x0, y0, x1, y1, u0, v0, u1, v1;
                u = sgMathRandI() % 4 * 16;
                v = sgMathRandI() % 4 * 16;
                u0 = (float)u / 128.0f;
                v0 = (float)v / 128.0f;
                u1 = (float)(u + 16) / 128.0f;
                v1 = (float)(v + 16) / 128.0f;
                x0 = (float)x * w;
                y0 = (float)y * h;
                x1 = x0 + w;
                y1 = y0 + h;
                ADD_RECT(x0, y0, x1, y1, u0, v0, u1, v1)
            }
        }
    } else {
        if (set_f) {
            int x, y, w, h, u, v;
            float x0, y0, x1, y1, u0, v0, u1, v1;
            u = sgMathRandI() % 4 * 16;
            v = (sgMathRandI() % 4 + 4) * 16;
            x = sgMathRandI() % d3d_width;
            y = sgMathRandI() % d3d_height;
            w = sgMathRandI() % 64 + 12;
            h = sgMathRandI() % 64 + 12;
            u0 = (float)u / 128.0f;
            v0 = (float)v / 128.0f;
            u1 = (float)(u + 16) / 128.0f;
            v1 = (float)(v + 16) / 128.0f;
            x0 = (float)x * 0.978125f;
            y0 = (float)y * 0.97f;
            x1 = (float)(x + w) * 0.978125f;
            y1 = (float)(y + h) * 0.97f;
            ADD_RECT(x0, y0, x1, y1, u0, v0, u1, v1)
        }
        if (count_virt()) draw_virt(col);
    }
    if (vertex_num >= 3) {
        NOISE_STATES()
        IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_TRIANGLELIST, vertex_num / 3, vertex, sizeof(pcVertex));
        shaderSetVertex(-1);
    }
    vertex_num = 0;
}

/* The states of sfFilterNoiseSet without a drawing. game_filter_noise.c calls it in place of the film noise when that is off; what for is not known. */
// PC 0x00567850
void sfFilterNoiseSetState(void)
{
    NOISE_STATES()
    shaderSetVertex(-1);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
