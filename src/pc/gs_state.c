/* pc/gs_state.c: the PS2's drawing registers, translated to Direct3D 8.
   The PS2's Graphics Synthesizer ("GS") is told how to draw by 64-bit registers: PRIM, ALPHA, TEST, TEX0, TEX1, CLAMP. The PC version keeps
   the game's register values and turns them into Direct3D states here. The names of the registers and their fields are Sony's (GS User's Manual). A
   number behind a field's name is its place in the register, counted in bits from the lowest. */
#include "sh4.h"
#include "pc_d3d.h"

#define GET_RS(state, value) IDirect3DDevice8_GetRenderState(d3d_device, state, value)

/* flags of the register PRIM */
#define PRIM_IIP 0x08                   /* smooth shading: the color runs from corner to corner */
#define PRIM_FGE 0x20                   /* fog */
#define PRIM_ABE 0x40                   /* blending */

D3DPRIMITIVETYPE gs_primitive = D3DPT_FORCE_DWORD;      /* what gsSetPrim chose last. Nothing reads it: who draws names the shape himself */

/* PRIM: PRIM 0-2 the shape, IIP 3, TME 4 texture (not looked at here), FGE 5, ABE 6 */
// PC 0x00403870
void gsSetPrim(u64 prim)
{
    switch (prim & 7) {
    case 0: gs_primitive = D3DPT_POINTLIST; break;
    case 1: gs_primitive = D3DPT_LINELIST; break;
    case 2: gs_primitive = D3DPT_LINESTRIP; break;
    case 3: gs_primitive = D3DPT_TRIANGLELIST; break;
    case 5: gs_primitive = D3DPT_TRIANGLEFAN; break;
    case 4:                                                 /* triangle strip */
    case 6: gs_primitive = D3DPT_TRIANGLESTRIP; break;      /* sprite: a rectangle */
    }
    if (prim & PRIM_ABE) SET_RS(D3DRS_ALPHABLENDENABLE, TRUE);
    else SET_RS(D3DRS_ALPHABLENDENABLE, FALSE);
    if (prim & PRIM_FGE) {
        SET_RS(D3DRS_FOGENABLE, TRUE);
        SET_RS(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
    } else {
        SET_RS(D3DRS_FOGENABLE, FALSE);
        SET_RS(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
    }
    if (prim & PRIM_IIP) SET_RS(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
    else SET_RS(D3DRS_SHADEMODE, D3DSHADE_FLAT);
}

/* ALPHA, its low byte: how the new color is mixed with the one on the screen, (A - B) * C + D, two bits each, A lowest.
   A, B, D: 0 the new color Cs, 1 the screen's Cd, 2 nothing. C: 0 the new alpha As, 1 the screen's Ad, 2 the fixed value FIX.
   The formula each value stands for is written beside it. Where Direct3D 8 draws something else:
   - It has no fixed value. In 0x62, 0x64 and 0x68 As takes FIX's place: there the caller must put the strength into the colors' alpha. The other
     values with FIX in their formula are drawn as the usual (Cs - Cd) * As + Cd.
   - 0x52 is drawn with As instead of Ad.
   - 16 values are not translated at all (the last cases): the states stay as they were. */
#define BLEND(op, src, dst) \
    SET_RS(D3DRS_BLENDOP, D3DBLENDOP_##op); \
    SET_RS(D3DRS_SRCBLEND, D3DBLEND_##src); \
    SET_RS(D3DRS_DESTBLEND, D3DBLEND_##dst)

// PC 0x00403990
void gsSetAlpha(u64 alpha)
{
    u8 abcd = (u8)alpha;        /* only the lowest byte: the four two-bit choices A, B, C, D */

    switch (abcd) {
    case 0x00: BLEND(ADD, ONE, ZERO); break;                      /* Cs */
    case 0x01: BLEND(ADD, INVSRCALPHA, SRCALPHA); break;          /* (Cd - Cs) * As + Cs */
    case 0x02: BLEND(ADD, INVSRCALPHA, ZERO); break;              /* Cs - Cs * As */
    case 0x05: BLEND(ADD, ONE, ZERO); break;                      /* Cs */
    case 0x06: BLEND(SUBTRACT, ONE, SRCALPHA); break;             /* Cs - Cd * As */
    case 0x09: BLEND(ADD, ONE, SRCALPHA); break;                  /* Cd * As + Cs */
    case 0x0a: BLEND(ADD, ONE, ZERO); break;                      /* Cs */
    case 0x10: BLEND(ADD, ONE, ZERO); break;                      /* Cs */
    case 0x11: BLEND(ADD, INVDESTALPHA, DESTALPHA); break;        /* (Cd - Cs) * Ad + Cs */
    case 0x15: BLEND(ADD, ONE, ZERO); break;                      /* Cs */
    case 0x16: BLEND(SUBTRACT, ONE, DESTALPHA); break;            /* Cs - Cd * Ad */
    case 0x19: BLEND(ADD, ONE, DESTALPHA); break;                 /* Cd * Ad + Cs */
    case 0x1a: BLEND(ADD, ONE, ZERO); break;                      /* Cs */
    case 0x20: BLEND(ADD, ONE, ZERO); break;                      /* Cs */
    case 0x21: BLEND(ADD, SRCALPHA, INVSRCALPHA); break;          /* (Cd - Cs) * FIX + Cs */
    case 0x22: BLEND(ADD, SRCALPHA, INVSRCALPHA); break;          /* Cs - Cs * FIX */
    case 0x25: BLEND(ADD, ONE, ZERO); break;                      /* Cs */
    case 0x26: BLEND(ADD, SRCALPHA, INVSRCALPHA); break;          /* Cs - Cd * FIX */
    case 0x29: BLEND(ADD, SRCALPHA, INVSRCALPHA); break;          /* Cd * FIX + Cs */
    case 0x2a: BLEND(ADD, ONE, ZERO); break;                      /* Cs */
    case 0x40: BLEND(ADD, ZERO, ONE); break;                      /* Cd */
    case 0x42: BLEND(REVSUBTRACT, SRCALPHA, ONE); break;          /* Cd - Cs * As */
    case 0x44: BLEND(ADD, SRCALPHA, INVSRCALPHA); break;          /* (Cs - Cd) * As + Cd */
    case 0x45: BLEND(ADD, ZERO, ONE); break;                      /* Cd */
    case 0x46: BLEND(ADD, ZERO, INVSRCALPHA); break;              /* Cd - Cd * As */
    case 0x48: BLEND(ADD, SRCALPHA, ONE); break;                  /* Cs * As + Cd */
    case 0x4a: BLEND(ADD, ZERO, ONE); break;                      /* Cd */
    case 0x50: BLEND(ADD, ZERO, ONE); break;                      /* Cd */
    case 0x52: BLEND(REVSUBTRACT, SRCALPHA, ONE); break;          /* Cd - Cs * Ad   BUG (original): surely DESTALPHA was meant */
    case 0x54: BLEND(ADD, DESTALPHA, INVDESTALPHA); break;        /* (Cs - Cd) * Ad + Cd */
    case 0x55: BLEND(ADD, ZERO, ONE); break;                      /* Cd */
    case 0x56: BLEND(ADD, ZERO, INVDESTALPHA); break;             /* Cd - Cd * Ad */
    case 0x58: BLEND(ADD, DESTALPHA, ONE); break;                 /* Cs * Ad + Cd */
    case 0x5a: BLEND(ADD, ZERO, ONE); break;                      /* Cd */
    case 0x60: BLEND(ADD, ZERO, ONE); break;                      /* Cd */
    case 0x62: BLEND(REVSUBTRACT, SRCALPHA, ONE); break;          /* Cd - Cs * FIX */
    case 0x64: BLEND(ADD, SRCALPHA, INVSRCALPHA); break;          /* (Cs - Cd) * FIX + Cd */
    case 0x65: BLEND(ADD, ZERO, ONE); break;                      /* Cd */
    case 0x66: BLEND(ADD, SRCALPHA, INVSRCALPHA); break;          /* Cd - Cd * FIX */
    case 0x68: BLEND(ADD, SRCALPHA, ONE); break;                  /* Cs * FIX + Cd */
    case 0x6a: BLEND(ADD, ZERO, ONE); break;                      /* Cd */
    case 0x80: BLEND(ADD, ZERO, ZERO); break;                     /* 0 */
    case 0x81: BLEND(REVSUBTRACT, SRCALPHA, SRCALPHA); break;     /* (Cd - Cs) * As */
    case 0x82: BLEND(REVSUBTRACT, SRCALPHA, ZERO); break;         /* -Cs * As */
    case 0x84: BLEND(SUBTRACT, SRCALPHA, SRCALPHA); break;        /* (Cs - Cd) * As */
    case 0x85: BLEND(SUBTRACT, ZERO, ZERO); break;                /* 0 */
    case 0x86: BLEND(SUBTRACT, ZERO, SRCALPHA); break;            /* -Cd * As */
    case 0x88: BLEND(ADD, SRCALPHA, ZERO); break;                 /* Cs * As */
    case 0x89: BLEND(ADD, ZERO, SRCALPHA); break;                 /* Cd * As */
    case 0x8a: BLEND(ADD, ZERO, ZERO); break;                     /* 0 */
    case 0x90: BLEND(ADD, ZERO, ZERO); break;                     /* 0 */
    case 0x91: BLEND(REVSUBTRACT, DESTALPHA, DESTALPHA); break;   /* (Cd - Cs) * Ad */
    case 0x92: BLEND(REVSUBTRACT, DESTALPHA, ZERO); break;        /* -Cs * Ad */
    case 0x94: BLEND(SUBTRACT, DESTALPHA, DESTALPHA); break;      /* (Cs - Cd) * Ad */
    case 0x95: BLEND(SUBTRACT, ZERO, ZERO); break;                /* 0 */
    case 0x96: BLEND(SUBTRACT, ZERO, DESTALPHA); break;           /* -Cd * Ad */
    case 0x98: BLEND(ADD, DESTALPHA, ZERO); break;                /* Cs * Ad */
    case 0x99: BLEND(ADD, ZERO, DESTALPHA); break;                /* Cd * Ad */
    case 0x9a: BLEND(ADD, ZERO, ZERO); break;                     /* 0 */
    case 0xa0: BLEND(ADD, ZERO, ZERO); break;                     /* 0 */
    case 0xa1: BLEND(ADD, SRCALPHA, INVSRCALPHA); break;          /* (Cd - Cs) * FIX */
    case 0xa2: BLEND(ADD, SRCALPHA, INVSRCALPHA); break;          /* -Cs * FIX */
    case 0xa5: BLEND(ADD, ZERO, ZERO); break;                     /* 0 */
    case 0xa8: BLEND(ADD, SRCALPHA, INVSRCALPHA); break;          /* Cs * FIX */
    case 0xaa: BLEND(ADD, ZERO, ZERO); break;                     /* 0 */
    case 0x04: case 0x08: case 0x12: case 0x14: case 0x18: case 0x24: case 0x28: case 0x41: case 0x49: case 0x51: case 0x59: case 0x61:
    case 0x69: case 0xa4: case 0xa6: case 0xa9:                   /* not translated: the states stay as they are */
        break;
    default:                                                      /* a field is 3, which the PS2 does not know */
        SET_RS(D3DRS_ALPHABLENDENABLE, TRUE);
        BLEND(ADD, SRCALPHA, INVSRCALPHA);
        break;
    }
}

/* TEST: ATE 0 alpha test on, ATST 1-3 its comparison, AREF 4-11 the value compared with, ZTE 16 depth test on, ZTST 17-18 its comparison.
   AFAIL 12-13 is not looked at: what a pixel still writes on the PS2 when it fails the alpha test. ATST 0, which no pixel passes, together with
   AFAIL 1, only the color, is the PS2's way to draw without writing the depth (0x31001). Here all these pixels pass, and the depth is written.
   As on the PS2 the larger depth is nearer to the camera. With the depth test on, the depth is also written; who does not want that switches it off
   afterwards (pcPrimNoZWrite in sf_2d.c).
   BUG (original): the PS2's alpha 0x80 should become Direct3D's 0xff. AREF 0x80 itself becomes 0, for 0x80 * 2 does not fit into a byte. No TEST
   value written in the source has it; of the calculated ones only that of hit_blood_drop.c could, if two times were exactly equal. */
// PC 0x00404070
void gsSetTest(u64 test)
{
    u8 aref = (u8)(test >> 4);

    if (test & 1) {
        if (aref > 0x80) aref = 0xff; else aref <<= 1;
        SET_RS(D3DRS_ALPHAREF, aref);
        SET_RS(D3DRS_ALPHATESTENABLE, TRUE);
        switch ((test >> 1) & 7) {
        case 0: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL); break;    /* on the PS2 none passes, see above */
        case 1: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_ALWAYS); break;
        case 2: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_LESS); break;
        case 3: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_LESSEQUAL); break;
        case 4: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_EQUAL); break;
        case 5: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL); break;
        case 6: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_GREATER); break;
        case 7: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_NOTEQUAL); break;
        default: SET_RS(D3DRS_ALPHAFUNC, D3DCMP_ALWAYS); break;         /* never reached */
        }
    } else {
        SET_RS(D3DRS_ALPHATESTENABLE, FALSE);
        SET_RS(D3DRS_ALPHAREF, 0);
        SET_RS(D3DRS_ALPHAFUNC, D3DCMP_ALWAYS);
    }
    if (test & 0x10000) {
        SET_RS(D3DRS_ZENABLE, D3DZB_TRUE);
        SET_RS(D3DRS_ZWRITEENABLE, TRUE);
        switch ((test >> 17) & 7) {
        case 0: SET_RS(D3DRS_ZFUNC, D3DCMP_NEVER); break;
        case 1: SET_RS(D3DRS_ZFUNC, D3DCMP_ALWAYS); break;
        case 2: SET_RS(D3DRS_ZFUNC, D3DCMP_GREATEREQUAL); break;
        case 3: SET_RS(D3DRS_ZFUNC, D3DCMP_GREATER); break;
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

/* TEX0, two of its fields: TCC 34 use the texture's alpha, TFX 35-36 how texture and vertex color are mixed: 0 multiply, 1 texture alone,
   2 and 3 highlight.
   BUG (original): 2 and 3 stand below as 0x10 and 0x11, binary digits taken for hexadecimal. So these cases are never reached. The player notices
   nothing: every caller asks for TFX 0. */
// PC 0x004042c0
void gsSetTexFunc(gsTex0 tex0)
{
    if (!(tex0.reg & ((u64)1 << 34))) {
        switch ((tex0.reg >> 35) & 3) {
        case 0: TEX_STAGE(MODULATE, SELECTARG2); break;
        case 1: TEX_STAGE(SELECTARG1, SELECTARG2); break;
        case 0x10: TEX_STAGE(MODULATECOLOR_ADDALPHA, SELECTARG2); break;
        case 0x11: TEX_STAGE(MODULATECOLOR_ADDALPHA, SELECTARG2); break;
        }
    } else {
        switch ((tex0.reg >> 35) & 3) {
        case 0: TEX_STAGE(MODULATE, MODULATE); break;
        case 1: TEX_STAGE(SELECTARG1, SELECTARG1); break;
        case 0x10: TEX_STAGE(MODULATECOLOR_ADDALPHA, ADD); break;
        case 0x11: TEX_STAGE(MODULATECOLOR_ADDALPHA, SELECTARG1); break;
        }
    }
}

/* the same, from the two fields */
// PC 0x00404550
void gsSetTexFunc2(int tcc, int tfx)
{
    gsTex0 tex0;
    tex0.bits.TCC = tcc;
    tex0.bits.TFX = tfx;
    gsSetTexFunc(tex0);
}

/* CLAMP: WMS 0-1 and WMT 2-3, what lies beside the texture, across and down: 0 the texture again, 1 its last column or row. The PS2's 2 and 3, the
   same for a part of the texture, are treated like 0 here; for flat drawing gsClampCoord does them, point by point. */
// PC 0x004045a0
void gsSetClamp(u64 clamp)
{
    switch (clamp & 3) {
    case 0: SET_TSS(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP); break;
    case 1: SET_TSS(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP); break;
    default: SET_TSS(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP); break;
    }
    switch ((clamp >> 2) & 3) {
    case 0: SET_TSS(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP); break;
    case 1: SET_TSS(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP); break;
    default: SET_TSS(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP); break;
    }
}

/* TEX1: MMAG 5 and MMIN 6-8, how a texture is smoothed when drawn larger and smaller: 0 not at all, 1 yes. MMIN 2 to 5, the PS2's ways with smaller
   copies of the texture, change nothing. */
// PC 0x00404630
void gsSetTexFilter(u64 tex1)
{
    switch ((tex1 >> 5) & 1) {
    case 0: SET_TSS(0, D3DTSS_MAGFILTER, D3DTEXF_POINT); break;
    case 1: SET_TSS(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR); break;
    }
    switch ((tex1 >> 6) & 7) {
    case 0: SET_TSS(0, D3DTSS_MINFILTER, D3DTEXF_POINT); break;
    case 1: SET_TSS(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR); break;
    }
}

/* Brings *f back between min and max by whole lengths of that stretch. */
// PC 0x004046d0
void gsRepeatCoord(float min, float max, float *f)
{
    float v = *f;
    float len = max - min;
    if (v < min) *f = (int)((max - v) / len) * len + v;
    else if (v > max) *f = v - (int)((v - min) / len) * len;
}

/* Changes a texture coordinate as the PS2's CLAMP modes do: 0 repeat, 1 clamp, 2 region clamp, 3 region repeat. 0 is for coordinates in pixels only:
   it cuts off the fraction. The game uses only 3 (last_pool_surface.c, by way of pcPrimSetClamp). */
// PC 0x00404740
void gsClampCoord(int mode, float min, float max, float *f)
{
    float v = *f;

    switch (mode) {
    case 0: *f = (float)((int)v % (int)max); break;
    case 1:
        if (v < 0.0f) *f = 0.0f;
        else if (v > max) *f = max;
        break;
    case 2:
        if (v < min) *f = min;
        else if (v > max) *f = max;
        break;
    case 3: gsRepeatCoord(min, max, f); break;
    }
}

/* ---------------------------------------------------------------- keep the states set by gsSetPrim, gsSetAlpha and gsSetTest, and bring them back
   Of gsSetTest's states only the three of the depth test are kept, not those of the alpha test. There is one place for each state, so a second
   gsSave... overwrites what the first has kept. */

/* STAND-IN, ORDER: written with = 0 to keep them in the game's order (docs/stand-ins.md) */
static DWORD saved_blend_enable = 0;    /* 6e8e10 */
static DWORD saved_z_write = 0;         /* 6e8e14 */
static DWORD saved_shade_mode = 0;      /* 6e8e18 */
static DWORD saved_fog_table = 0;       /* 6e8e1c */
static DWORD saved_z_func = 0;          /* 6e8e20 */
static DWORD saved_z_enable = 0;        /* 6e8e24 */
static DWORD saved_src_blend = 0;       /* 6e8e28 */
static DWORD saved_dst_blend = 0;       /* 6e8e2c */
static DWORD saved_blend_op = 0;        /* 6e8e30 */
static DWORD saved_fog_enable = 0;      /* 6e8e34 */

// PC 0x00404810
void gsSavePrim(void)
{
    GET_RS(D3DRS_ALPHABLENDENABLE, &saved_blend_enable);
    GET_RS(D3DRS_FOGENABLE, &saved_fog_enable);
    GET_RS(D3DRS_FOGTABLEMODE, &saved_fog_table);
    GET_RS(D3DRS_SHADEMODE, &saved_shade_mode);
}

// PC 0x00404870
void gsRestorePrim(void)
{
    SET_RS(D3DRS_ALPHABLENDENABLE, saved_blend_enable);
    SET_RS(D3DRS_FOGENABLE, saved_fog_enable);
    SET_RS(D3DRS_FOGTABLEMODE, saved_fog_table);
    SET_RS(D3DRS_SHADEMODE, saved_shade_mode);
}

// PC 0x004048d0
void gsSaveAlpha(void)
{
    GET_RS(D3DRS_BLENDOP, &saved_blend_op);
    GET_RS(D3DRS_SRCBLEND, &saved_src_blend);
    GET_RS(D3DRS_DESTBLEND, &saved_dst_blend);
}

// PC 0x00404920
void gsRestoreAlpha(void)
{
    SET_RS(D3DRS_BLENDOP, saved_blend_op);
    SET_RS(D3DRS_SRCBLEND, saved_src_blend);
    SET_RS(D3DRS_DESTBLEND, saved_dst_blend);
}

// PC 0x00404970
void gsSaveTest(void)
{
    GET_RS(D3DRS_ZENABLE, &saved_z_enable);
    GET_RS(D3DRS_ZFUNC, &saved_z_func);
    GET_RS(D3DRS_ZWRITEENABLE, &saved_z_write);
}

// PC 0x004049b0
void gsRestoreTest(void)
{
    SET_RS(D3DRS_ZENABLE, saved_z_enable);
    SET_RS(D3DRS_ZFUNC, saved_z_func);
    SET_RS(D3DRS_ZWRITEENABLE, saved_z_write);
}
