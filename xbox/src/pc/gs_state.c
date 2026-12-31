/* pc/gs_state.c: the PS2's drawing registers, translated to the Xbox's Direct3D 8.
   The PS2's Graphics Synthesizer ("GS") is told how to draw by 64-bit registers: PRIM, ALPHA, TEST, TEX0, TEX1, CLAMP. The Xbox version, like
   the PC's, keeps the game's register values and turns them into Direct3D states here.
   XBOX: the source is the PC's but for gsSetAlpha, which has a fixed blend value here, and the order: gsSetPrim and gsSetAlpha stand last. What a
   state costs is different: xbox_d3d.h says how the Xbox sets one. The names of the registers and their fields are Sony's (GS User's Manual). A
   number behind a field's name is its place in the register, counted in bits from the lowest. */
#include "sh4.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"
#include "sf_2d.h"              /* PRIM_...; CLAMP_... and TFX_... (sg_texture.h) by way of it */

#define GET_RS(state, value) IDirect3DDevice8_GetRenderState(d3d_device, state, value)

/* The register PRIM: the shapes and the other flags are in sf_2d.h. Sony's field IIP is PRIM_GOURAUD there, ABE is PRIM_BLEND. */
#define PRIM_FGE 0x20                   /* fog */

/* the register TEST. ATST: how a pixel's alpha must compare with AREF to pass; ZTST: its depth with the one in the depth buffer */
#define TEST_ATE 0x1                    /* the alpha test is on */
#define TEST_ZTE 0x10000                /* the depth test is on */
#define ATST_NEVER    0
#define ATST_ALWAYS   1
#define ATST_LESS     2
#define ATST_LEQUAL   3
#define ATST_EQUAL    4
#define ATST_GEQUAL   5
#define ATST_GREATER  6
#define ATST_NOTEQUAL 7
#define ZTST_NEVER    0
#define ZTST_ALWAYS   1
#define ZTST_GEQUAL   2
#define ZTST_GREATER  3

/* the register TEX1, its fields MMAG and MMIN */
#define TEX1_NEAREST 0                  /* not smoothed */
#define TEX1_LINEAR  1                  /* smoothed */

D3DPRIMITIVETYPE gs_primitive = D3DPT_FORCE_DWORD;      /* what gsSetPrim chose last. Nothing reads it: who draws names the shape himself */

/* TEST: ATE 0 alpha test on, ATST 1-3 its comparison, AREF 4-11 the value compared with, ZTE 16 depth test on, ZTST 17-18 its comparison.
   AFAIL 12-13 is not looked at: what a pixel still writes on the PS2 when it fails the alpha test. ATST 0, which no pixel passes, together with
   AFAIL 1, only the color, is the PS2's way to draw without writing the depth (0x31001). Here all these pixels pass, and the depth is written.
   As on the PS2 the larger depth is nearer to the camera. With the depth test on, the depth is also written; who does not want that switches it off
   afterwards (pcPrimNoZWrite in sf_2d.c).
   BUG (original): the PS2's alpha 0x80 should become Direct3D's 0xff. AREF 0x80 itself becomes 0, for 0x80 * 2 does not fit into a byte. No TEST
   value written in the source has it; of the calculated ones only that of hit_blood_drop.c could, if two times were exactly equal. */
// XBOX 0x00012bc0 PC 0x00404070
void gsSetTest(u64 test)
{
    u8 aref = (u8)(test >> 4);

    if (test & TEST_ATE) {
        if (aref > 0x80) aref = 0xff; else aref <<= 1;
        SET_RS(D3DRS_ALPHAREF, aref);
        SET_RS(D3DRS_ALPHATESTENABLE, TRUE);
        switch ((test >> 1) & 7) {
        case ATST_NEVER: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL); break;    /* on the PS2 none passes, see above */
        case ATST_ALWAYS: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_ALWAYS); break;
        case ATST_LESS: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_LESS); break;
        case ATST_LEQUAL: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_LESSEQUAL); break;
        case ATST_EQUAL: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_EQUAL); break;
        case ATST_GEQUAL: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL); break;
        case ATST_GREATER: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_GREATER); break;
        case ATST_NOTEQUAL: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_NOTEQUAL); break;
        default: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_ALWAYS); break;         /* never reached */
        }
    } else {
        SET_RS(D3DRS_ALPHATESTENABLE, FALSE);
        SET_RS(D3DRS_ALPHAREF, 0);
        SET_RS(D3DRS_ALPHAFUNC, D3DCMP_ALWAYS);
    }
    if (test & TEST_ZTE) {
        SET_RS(D3DRS_ZENABLE, D3DZB_TRUE);
        SET_RS(D3DRS_ZWRITEENABLE, TRUE);
        switch ((test >> 17) & 7) {
        case ZTST_NEVER: SET_RS(D3DRS_ZFUNC, D3DCMP_NEVER); break;
        case ZTST_ALWAYS: SET_RS(D3DRS_ZFUNC, D3DCMP_ALWAYS); break;
        case ZTST_GEQUAL: SET_RS(D3DRS_ZFUNC, D3DCMP_GREATEREQUAL); break;
        case ZTST_GREATER: SET_RS(D3DRS_ZFUNC, D3DCMP_GREATER); break;
        case 4: SET_RS(D3DRS_ZFUNC, D3DCMP_LESSEQUAL); break;           /* not a PS2 value: ZTST has two bits */
        default: SET_RS(D3DRS_ZFUNC, D3DCMP_ALWAYS); break;
        }
    } else {
        SET_RS(D3DRS_ZENABLE, D3DZB_FALSE);
        SET_RS(D3DRS_ZFUNC, D3DCMP_ALWAYS);
        SET_RS(D3DRS_ZWRITEENABLE, FALSE);
    }
}

#define TEX_STAGE(color_op, alpha_op) \
    SET_TSS(0, D3DTSS_COLOROP, D3DTOP_##color_op); \
    SET_TSS(0, D3DTSS_COLORARG1, D3DTA_TEXTURE); \
    SET_TSS(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE); \
    SET_TSS(0, D3DTSS_ALPHAOP, D3DTOP_##alpha_op); \
    SET_TSS(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE); \
    SET_TSS(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE)

/* TEX0, two of its fields: TCC 34 use the texture's alpha, TFX 35-36 how texture and vertex color are mixed: TFX_MODULATE,
   TFX_DECAL, 2 and 3 highlight.
   BUG (original): 2 and 3 stand below as 0x10 and 0x11, binary digits taken for hexadecimal. So these cases are never reached. The player notices
   nothing: every caller asks for TFX_MODULATE. */
// XBOX 0x00012e90 PC 0x004042c0
void gsSetTexFunc(gsTex0 tex0)
{
    if (!(tex0.reg & ((u64)1 << 34))) {
        switch ((tex0.reg >> 35) & 3) {
        case TFX_MODULATE: TEX_STAGE(MODULATE, SELECTARG2); break;
        case TFX_DECAL: TEX_STAGE(SELECTARG1, SELECTARG2); break;
        case 0x10: TEX_STAGE(MODULATECOLOR_ADDALPHA, SELECTARG2); break;
        case 0x11: TEX_STAGE(MODULATECOLOR_ADDALPHA, SELECTARG2); break;
        }
    } else {
        switch ((tex0.reg >> 35) & 3) {
        case TFX_MODULATE: TEX_STAGE(MODULATE, MODULATE); break;
        case TFX_DECAL: TEX_STAGE(SELECTARG1, SELECTARG1); break;
        case 0x10: TEX_STAGE(MODULATECOLOR_ADDALPHA, ADD); break;
        case 0x11: TEX_STAGE(MODULATECOLOR_ADDALPHA, SELECTARG1); break;
        }
    }
}

/* the same, from the two fields */
// XBOX 0x00013010 PC 0x00404550
void gsSetTexFunc2(int tcc, int tfx)
{
    gsTex0 tex0;
    tex0.bits.TCC = tcc;
    tex0.bits.TFX = tfx;
    gsSetTexFunc(tex0);
}

/* CLAMP: WMS 0-1 and WMT 2-3, what lies beside the texture, across and down: CLAMP_... The two for a part of the texture are treated like
   CLAMP_REPEAT here; for flat drawing gsClampCoord does them, point by point. */
// XBOX 0x00013060 PC 0x004045a0
void gsSetClamp(u64 clamp)
{
    switch (clamp & 3) {
    case CLAMP_REPEAT: SET_TSS(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP); break;
    case CLAMP_EDGE: SET_TSS(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP); break;
    default: SET_TSS(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP); break;
    }
    switch ((clamp >> 2) & 3) {
    case CLAMP_REPEAT: SET_TSS(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP); break;
    case CLAMP_EDGE: SET_TSS(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP); break;
    default: SET_TSS(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP); break;
    }
}

/* TEX1: MMAG 5 and MMIN 6-8, how a texture is smoothed when drawn larger and smaller: 0 not at all, 1 yes. MMIN 2 to 5, the PS2's ways with smaller
   copies of the texture, change nothing. */
// XBOX 0x000130d0 PC 0x00404630
void gsSetTexFilter(u64 tex1)
{
    switch ((tex1 >> 5) & 1) {
    case TEX1_NEAREST: SET_TSS(0, D3DTSS_MAGFILTER, D3DTEXF_POINT); break;
    case TEX1_LINEAR: SET_TSS(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR); break;
    }
    switch ((tex1 >> 6) & 7) {
    case TEX1_NEAREST: SET_TSS(0, D3DTSS_MINFILTER, D3DTEXF_POINT); break;
    case TEX1_LINEAR: SET_TSS(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR); break;
    }
}

/* Brings *f back between min and max by whole lengths of that stretch. */
// XBOX 0x00013160 PC 0x004046d0
void gsRepeatCoord(float min, float max, float *f)
{
    float v = *f;
    float len = max - min;
    if (v < min) *f = (int)((max - v) / len) * len + v;
    else if (v > max) *f = v - (int)((v - min) / len) * len;
}

/* Changes a texture coordinate as the PS2's CLAMP does; mode: CLAMP_... CLAMP_REPEAT is for coordinates in pixels only: it cuts off the
   fraction. The game uses only CLAMP_REGION_REPEAT (last_pool_surface.c, by way of pcPrimSetClamp). */
// XBOX 0x000131d0 PC 0x00404740
void gsClampCoord(int mode, float min, float max, float *f)
{
    float v = *f;

    switch (mode) {
    case CLAMP_REPEAT: *f = (float)((int)v % (int)max); break;
    case CLAMP_EDGE:
        if (v < 0.0f) *f = 0.0f;
        else if (v > max) *f = max;
        break;
    case CLAMP_REGION_EDGE:
        if (v < min) *f = min;
        else if (v > max) *f = max;
        break;
    case CLAMP_REGION_REPEAT: gsRepeatCoord(min, max, f); break;
    }
}

/* ---------------------------------------------------------------- keep the states set by gsSetPrim, gsSetAlpha and gsSetTest, and bring them back
   Of gsSetTest's states only the three of the depth test are kept, not those of the alpha test. There is one place for each state, so a second
   gsSave... overwrites what the first has kept. */

/* STAND-IN, ORDER: written with = 0 to keep them in the game's order (docs/stand-ins.md) */
static DWORD saved_blend_enable = 0;    /* 331100 */
static DWORD saved_z_write = 0;         /* 331104 */
static DWORD saved_shade_mode = 0;      /* 331108 */
static DWORD saved_fog_table = 0;       /* 33110c */
static DWORD saved_z_func = 0;          /* 331110 */
static DWORD saved_z_enable = 0;        /* 331114 */
static DWORD saved_src_blend = 0;       /* 331118 */
static DWORD saved_dst_blend = 0;       /* 33111c */
static DWORD saved_blend_op = 0;        /* 331120 */
static DWORD saved_fog_enable = 0;      /* 331124 */

// XBOX 0x000132a0 PC 0x00404810
void gsSavePrim(void)
{
    GET_RS(D3DRS_ALPHABLENDENABLE, &saved_blend_enable);
    GET_RS(D3DRS_FOGENABLE, &saved_fog_enable);
    GET_RS(D3DRS_FOGTABLEMODE, &saved_fog_table);
    GET_RS(D3DRS_SHADEMODE, &saved_shade_mode);
}

// XBOX 0x000132d0 PC 0x00404870
void gsRestorePrim(void)
{
    SET_RS(D3DRS_ALPHABLENDENABLE, saved_blend_enable);
    SET_RS(D3DRS_FOGENABLE, saved_fog_enable);
    SET_RS(D3DRS_FOGTABLEMODE, saved_fog_table);
    SET_RS(D3DRS_SHADEMODE, saved_shade_mode);
}

// XBOX 0x00013330 PC 0x004048d0
void gsSaveAlpha(void)
{
    GET_RS(D3DRS_BLENDOP, &saved_blend_op);
    GET_RS(D3DRS_SRCBLEND, &saved_src_blend);
    GET_RS(D3DRS_DESTBLEND, &saved_dst_blend);
}

// XBOX 0x00013360 PC 0x00404920
void gsRestoreAlpha(void)
{
    SET_RS(D3DRS_BLENDOP, saved_blend_op);
    SET_RS(D3DRS_SRCBLEND, saved_src_blend);
    SET_RS(D3DRS_DESTBLEND, saved_dst_blend);
}

// XBOX 0x000133b0 PC 0x00404970
void gsSaveTest(void)
{
    GET_RS(D3DRS_ZENABLE, &saved_z_enable);
    GET_RS(D3DRS_ZFUNC, &saved_z_func);
    GET_RS(D3DRS_ZWRITEENABLE, &saved_z_write);
}

// XBOX 0x000133e0 PC 0x004049b0
void gsRestoreTest(void)
{
    SET_RS(D3DRS_ZENABLE, saved_z_enable);
    SET_RS(D3DRS_ZFUNC, saved_z_func);
    SET_RS(D3DRS_ZWRITEENABLE, saved_z_write);
}

/* PRIM: PRIM 0-2 the shape, IIP 3, TME 4 texture (not looked at here), FGE 5, ABE 6 */
// XBOX 0x00013420 PC 0x00403870
void gsSetPrim(u64 prim)
{
    switch (prim & 7) {
    case PRIM_POINT: gs_primitive = D3DPT_POINTLIST; break;
    case PRIM_LINE: gs_primitive = D3DPT_LINELIST; break;
    case PRIM_LINE_STRIP: gs_primitive = D3DPT_LINESTRIP; break;
    case PRIM_TRIANGLE: gs_primitive = D3DPT_TRIANGLELIST; break;
    case PRIM_TRIANGLE_STRIP: gs_primitive = D3DPT_TRIANGLESTRIP; break;
    case PRIM_TRIANGLE_FAN: gs_primitive = D3DPT_TRIANGLEFAN; break;
    case PRIM_SPRITE: gs_primitive = D3DPT_TRIANGLESTRIP; break;
    }
    if (prim & PRIM_BLEND) SET_RS(D3DRS_ALPHABLENDENABLE, TRUE);
    else SET_RS(D3DRS_ALPHABLENDENABLE, FALSE);
    if (prim & PRIM_FGE) {
        SET_RS(D3DRS_FOGENABLE, TRUE);
        SET_RS(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
    } else {
        SET_RS(D3DRS_FOGENABLE, FALSE);
        SET_RS(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
    }
    if (prim & PRIM_GOURAUD) SET_RS(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
    else SET_RS(D3DRS_SHADEMODE, D3DSHADE_FLAT);
}

/* ALPHA: how the new color is mixed with the one on the screen, (A - B) * C + D. The low byte has the four choices, two bits each, A lowest.
   A, B, D: 0 the new color Cs, 1 the screen's Cd, 2 nothing. C: 0 the new alpha As, 1 the screen's Ad, 2 the fixed value FIX, which is the
   register's byte 4 (0x80 is one).
   The formula each value stands for is written beside it. What differs from the PC version, whose Direct3D 8 has no fixed value:
   - FIX is handed to the chip as D3DRS_BLENDCOLOR, doubled as every PS2 alpha, and the cases with FIX blend with it (D3DBLEND_CONSTANTALPHA).
     On the PC three of them take the color's alpha instead and the rest are drawn as the usual (Cs - Cd) * As + Cd.
   - 0xa4, 0xa6 and 0xa9 are translated; on the PC they are not.
   Left as on the PC: 0x52 is drawn with As instead of Ad, and 13 values are not translated at all (the last cases): the states stay as they were. */
#define CS  0                           /* A, B, D: the new color, */
#define CD  1                           /* the screen's color, */
#define NIL 2                           /* nothing */
#define AS  0                           /* C: the new alpha, */
#define AD  1                           /* the screen's alpha, */
#define FIX 2                           /* the fixed value */
#define ALPHA_OF(a, b, c, d) ((a) | (b) << 2 | (c) << 4 | (d) << 6)
#define BLEND(op, src, dst) \
    SET_RS(D3DRS_BLENDOP, D3DBLENDOP_##op); \
    SET_RS(D3DRS_SRCBLEND, D3DBLEND_##src); \
    SET_RS(D3DRS_DESTBLEND, D3DBLEND_##dst)
/* the same for a formula with FIX */
#define BLEND_FIX(op, src, dst) { \
    u8 f = fix;                             /* MATCH: a variable of its own; `fix` itself doubled gives other registers */ \
    if (f >= 0x80) f = 0xff; else f <<= 1; \
    SET_RS(D3DRS_BLENDCOLOR, D3DCOLOR_ARGB(f, f, f, f)); \
    BLEND(op, src, dst); }

// XBOX 0x00013550 PC 0x00403990
void gsSetAlpha(u64 alpha)
{
    u8 *reg = (u8 *)&alpha;     /* MATCH: the register read as bytes, through a pointer: with alpha >> 32 FIX is in one register, not in two */
    u8 abcd = reg[0];           /* the four two-bit choices A, B, C, D */
    u8 fix = reg[4];

    switch (abcd) {
    case ALPHA_OF(CS, CS, AS, CS): BLEND(ADD, ONE, ZERO); break;                                            /* 0x00: Cs */
    case ALPHA_OF(CD, CS, AS, CS): BLEND(ADD, INVSRCALPHA, SRCALPHA); break;                                /* 0x01: (Cd - Cs) * As + Cs */
    case ALPHA_OF(NIL, CS, AS, CS): BLEND(ADD, INVSRCALPHA, ZERO); break;                                   /* 0x02: Cs - Cs * As */
    case ALPHA_OF(CD, CD, AS, CS): BLEND(ADD, ONE, ZERO); break;                                            /* 0x05: Cs */
    case ALPHA_OF(NIL, CD, AS, CS): BLEND(SUBTRACT, ONE, SRCALPHA); break;                                  /* 0x06: Cs - Cd * As */
    case ALPHA_OF(CD, NIL, AS, CS): BLEND(ADD, ONE, SRCALPHA); break;                                       /* 0x09: Cd * As + Cs */
    case ALPHA_OF(NIL, NIL, AS, CS): BLEND(ADD, ONE, ZERO); break;                                          /* 0x0a: Cs */
    case ALPHA_OF(CS, CS, AD, CS): BLEND(ADD, ONE, ZERO); break;                                            /* 0x10: Cs */
    case ALPHA_OF(CD, CS, AD, CS): BLEND(ADD, INVDESTALPHA, DESTALPHA); break;                              /* 0x11: (Cd - Cs) * Ad + Cs */
    case ALPHA_OF(CD, CD, AD, CS): BLEND(ADD, ONE, ZERO); break;                                            /* 0x15: Cs */
    case ALPHA_OF(NIL, CD, AD, CS): BLEND(SUBTRACT, ONE, DESTALPHA); break;                                 /* 0x16: Cs - Cd * Ad */
    case ALPHA_OF(CD, NIL, AD, CS): BLEND(ADD, ONE, DESTALPHA); break;                                      /* 0x19: Cd * Ad + Cs */
    case ALPHA_OF(NIL, NIL, AD, CS): BLEND(ADD, ONE, ZERO); break;                                          /* 0x1a: Cs */
    case ALPHA_OF(CS, CS, FIX, CS): BLEND(ADD, ONE, ZERO); break;                                           /* 0x20: Cs */
    case ALPHA_OF(CD, CS, FIX, CS): BLEND_FIX(ADD, INVCONSTANTALPHA, CONSTANTALPHA); break;                 /* 0x21: (Cd - Cs) * FIX + Cs */
    case ALPHA_OF(NIL, CS, FIX, CS): BLEND_FIX(ADD, INVCONSTANTALPHA, ZERO); break;                         /* 0x22: Cs - Cs * FIX */
    case ALPHA_OF(CD, CD, FIX, CS): BLEND(ADD, ONE, ZERO); break;                                           /* 0x25: Cs */
    case ALPHA_OF(NIL, CD, FIX, CS): BLEND_FIX(SUBTRACT, ONE, CONSTANTALPHA); break;                        /* 0x26: Cs - Cd * FIX */
    case ALPHA_OF(CD, NIL, FIX, CS): BLEND_FIX(ADD, ONE, CONSTANTALPHA); break;                             /* 0x29: Cd * FIX + Cs */
    case ALPHA_OF(NIL, NIL, FIX, CS): BLEND(ADD, ONE, ZERO); break;                                         /* 0x2a: Cs */
    case ALPHA_OF(CS, CS, AS, CD): BLEND(ADD, ZERO, ONE); break;                                            /* 0x40: Cd */
    case ALPHA_OF(NIL, CS, AS, CD): BLEND(REVSUBTRACT, SRCALPHA, ONE); break;                               /* 0x42: Cd - Cs * As */
    case ALPHA_OF(CS, CD, AS, CD): BLEND(ADD, SRCALPHA, INVSRCALPHA); break;                                /* 0x44: (Cs - Cd) * As + Cd */
    case ALPHA_OF(CD, CD, AS, CD): BLEND(ADD, ZERO, ONE); break;                                            /* 0x45: Cd */
    case ALPHA_OF(NIL, CD, AS, CD): BLEND(ADD, ZERO, INVSRCALPHA); break;                                   /* 0x46: Cd - Cd * As */
    case ALPHA_OF(CS, NIL, AS, CD): BLEND(ADD, SRCALPHA, ONE); break;                                       /* 0x48: Cs * As + Cd */
    case ALPHA_OF(NIL, NIL, AS, CD): BLEND(ADD, ZERO, ONE); break;                                          /* 0x4a: Cd */
    case ALPHA_OF(CS, CS, AD, CD): BLEND(ADD, ZERO, ONE); break;                                            /* 0x50: Cd */
    /* BUG (original): in the next one surely DESTALPHA was meant */
    case ALPHA_OF(NIL, CS, AD, CD): BLEND(REVSUBTRACT, SRCALPHA, ONE); break;                               /* 0x52: Cd - Cs * Ad */
    case ALPHA_OF(CS, CD, AD, CD): BLEND(ADD, DESTALPHA, INVDESTALPHA); break;                              /* 0x54: (Cs - Cd) * Ad + Cd */
    case ALPHA_OF(CD, CD, AD, CD): BLEND(ADD, ZERO, ONE); break;                                            /* 0x55: Cd */
    case ALPHA_OF(NIL, CD, AD, CD): BLEND(ADD, ZERO, INVDESTALPHA); break;                                  /* 0x56: Cd - Cd * Ad */
    case ALPHA_OF(CS, NIL, AD, CD): BLEND(ADD, DESTALPHA, ONE); break;                                      /* 0x58: Cs * Ad + Cd */
    case ALPHA_OF(NIL, NIL, AD, CD): BLEND(ADD, ZERO, ONE); break;                                          /* 0x5a: Cd */
    case ALPHA_OF(CS, CS, FIX, CD): BLEND(ADD, ZERO, ONE); break;                                           /* 0x60: Cd */
    case ALPHA_OF(NIL, CS, FIX, CD): BLEND_FIX(REVSUBTRACT, CONSTANTALPHA, ONE); break;                     /* 0x62: Cd - Cs * FIX */
    case ALPHA_OF(CS, CD, FIX, CD): BLEND_FIX(ADD, CONSTANTALPHA, INVCONSTANTALPHA); break;                 /* 0x64: (Cs - Cd) * FIX + Cd */
    case ALPHA_OF(CD, CD, FIX, CD): BLEND(ADD, ZERO, ONE); break;                                           /* 0x65: Cd */
    case ALPHA_OF(NIL, CD, FIX, CD): BLEND_FIX(ADD, ZERO, INVCONSTANTALPHA); break;                         /* 0x66: Cd - Cd * FIX */
    case ALPHA_OF(CS, NIL, FIX, CD): BLEND_FIX(ADD, CONSTANTALPHA, ONE); break;                             /* 0x68: Cs * FIX + Cd */
    case ALPHA_OF(NIL, NIL, FIX, CD): BLEND(ADD, ZERO, ONE); break;                                         /* 0x6a: Cd */
    case ALPHA_OF(CS, CS, AS, NIL): BLEND(ADD, ZERO, ZERO); break;                                          /* 0x80: 0 */
    case ALPHA_OF(CD, CS, AS, NIL): BLEND(REVSUBTRACT, SRCALPHA, SRCALPHA); break;                          /* 0x81: (Cd - Cs) * As */
    case ALPHA_OF(NIL, CS, AS, NIL): BLEND(REVSUBTRACT, SRCALPHA, ZERO); break;                             /* 0x82: -Cs * As */
    case ALPHA_OF(CS, CD, AS, NIL): BLEND(SUBTRACT, SRCALPHA, SRCALPHA); break;                             /* 0x84: (Cs - Cd) * As */
    case ALPHA_OF(CD, CD, AS, NIL): BLEND(SUBTRACT, ZERO, ZERO); break;                                     /* 0x85: 0 */
    case ALPHA_OF(NIL, CD, AS, NIL): BLEND(SUBTRACT, ZERO, SRCALPHA); break;                                /* 0x86: -Cd * As */
    case ALPHA_OF(CS, NIL, AS, NIL): BLEND(ADD, SRCALPHA, ZERO); break;                                     /* 0x88: Cs * As */
    case ALPHA_OF(CD, NIL, AS, NIL): BLEND(ADD, ZERO, SRCALPHA); break;                                     /* 0x89: Cd * As */
    case ALPHA_OF(NIL, NIL, AS, NIL): BLEND(ADD, ZERO, ZERO); break;                                        /* 0x8a: 0 */
    case ALPHA_OF(CS, CS, AD, NIL): BLEND(ADD, ZERO, ZERO); break;                                          /* 0x90: 0 */
    case ALPHA_OF(CD, CS, AD, NIL): BLEND(REVSUBTRACT, DESTALPHA, DESTALPHA); break;                        /* 0x91: (Cd - Cs) * Ad */
    case ALPHA_OF(NIL, CS, AD, NIL): BLEND(REVSUBTRACT, DESTALPHA, ZERO); break;                            /* 0x92: -Cs * Ad */
    case ALPHA_OF(CS, CD, AD, NIL): BLEND(SUBTRACT, DESTALPHA, DESTALPHA); break;                           /* 0x94: (Cs - Cd) * Ad */
    case ALPHA_OF(CD, CD, AD, NIL): BLEND(SUBTRACT, ZERO, ZERO); break;                                     /* 0x95: 0 */
    case ALPHA_OF(NIL, CD, AD, NIL): BLEND(SUBTRACT, ZERO, DESTALPHA); break;                               /* 0x96: -Cd * Ad */
    case ALPHA_OF(CS, NIL, AD, NIL): BLEND(ADD, DESTALPHA, ZERO); break;                                    /* 0x98: Cs * Ad */
    case ALPHA_OF(CD, NIL, AD, NIL): BLEND(ADD, ZERO, DESTALPHA); break;                                    /* 0x99: Cd * Ad */
    case ALPHA_OF(NIL, NIL, AD, NIL): BLEND(ADD, ZERO, ZERO); break;                                        /* 0x9a: 0 */
    case ALPHA_OF(CS, CS, FIX, NIL): BLEND(ADD, ZERO, ZERO); break;                                         /* 0xa0: 0 */
    case ALPHA_OF(CD, CS, FIX, NIL): BLEND_FIX(REVSUBTRACT, CONSTANTALPHA, CONSTANTALPHA); break;           /* 0xa1: (Cd - Cs) * FIX */
    case ALPHA_OF(NIL, CS, FIX, NIL): BLEND_FIX(REVSUBTRACT, CONSTANTALPHA, ZERO); break;                   /* 0xa2: -Cs * FIX */
    case ALPHA_OF(CS, CD, FIX, NIL): BLEND_FIX(SUBTRACT, CONSTANTALPHA, CONSTANTALPHA); break;              /* 0xa4: (Cs - Cd) * FIX */
    /* BUG (original): the next one has no break, so 0xa6 is done on top. Both give black, nothing to notice */
    case ALPHA_OF(CD, CD, FIX, NIL): BLEND(ADD, ZERO, ZERO);                                                /* 0xa5: 0 */
        /* fall through */
    case ALPHA_OF(NIL, CD, FIX, NIL): BLEND_FIX(SUBTRACT, ZERO, CONSTANTALPHA); break;                      /* 0xa6: -Cd * FIX */
    case ALPHA_OF(CS, NIL, FIX, NIL): BLEND_FIX(ADD, CONSTANTALPHA, ZERO); break;                           /* 0xa8: Cs * FIX */
    case ALPHA_OF(CD, NIL, FIX, NIL): BLEND_FIX(ADD, ZERO, CONSTANTALPHA); break;                           /* 0xa9: Cd * FIX */
    case ALPHA_OF(NIL, NIL, FIX, NIL): BLEND(ADD, ZERO, ZERO); break;                                       /* 0xaa: 0 */
    /* not translated: the states stay as they are: 0x04, 0x08, 0x12, 0x14, 0x18, 0x24, 0x28, 0x41, 0x49, 0x51, 0x59, 0x61, 0x69 */
    case ALPHA_OF(CS, CD, AS, CS): case ALPHA_OF(CS, NIL, AS, CS): case ALPHA_OF(NIL, CS, AD, CS): case ALPHA_OF(CS, CD, AD, CS):
    case ALPHA_OF(CS, NIL, AD, CS): case ALPHA_OF(CS, CD, FIX, CS): case ALPHA_OF(CS, NIL, FIX, CS): case ALPHA_OF(CD, CS, AS, CD):
    case ALPHA_OF(CD, NIL, AS, CD): case ALPHA_OF(CD, CS, AD, CD): case ALPHA_OF(CD, NIL, AD, CD): case ALPHA_OF(CD, CS, FIX, CD):
    case ALPHA_OF(CD, NIL, FIX, CD):
        break;
    default:                                                                    /* a field is 3, which the PS2 does not know */
        SET_RS(D3DRS_ALPHABLENDENABLE, TRUE);
        BLEND(ADD, SRCALPHA, INVSRCALPHA);
        break;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
