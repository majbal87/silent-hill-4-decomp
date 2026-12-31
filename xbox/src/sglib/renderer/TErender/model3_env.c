/* sglib/renderer/TErender/model3_env.c: how the next models are to be drawn (blending, depth and alpha test), as the game asks for it through
   sg_terender.c. The game still hands over values of the PS2's drawing registers.

   What the Xbox program reads of it: test, which Model3Draw (model3.c, 0x2db8c), DrawParts and DrawPartsVu0 (model3_vu1.c) hand to
   Model3EnvApplyTEST; and in the last two vu1_alpha and vu0_alpha, the blending for the two lists of parts, handed to gsSetAlpha as they are, and
   update_z_first, which is always 0, because the one function that could set it
   (Model3EnvSetUpdateZFirst) is not in the program. FBA, TFX, backclip and normalize_normal are set and never read: the only instructions
   of the program that name their addresses are those that write them, in this file's functions. */
#include "sg_terender.h"
#include "xbox_d3d_sg.h"

Model3Env model3_env;

/* The nine values of TEST that are known here (TEST_... in sg_texture.h, which says what they mean), each with a number */
#define KIND_ALL      0
#define KIND_ALL_NO_Z       1                   /* the color and its alpha, not the depth */
#define KIND_ALL_RGB        2                   /* only the color */
#define KIND_NEAR     3
#define KIND_NEAR_NO_Z      4
#define KIND_NEAR_RGB       5
#define KIND_NEAR_Z_ONLY    6                   /* only the depth: nothing is seen */
#define KIND_ALL_ALPHA      7                   /* everything, but no pixels whose alpha is 0 */
#define KIND_NEAR_ALPHA     8                   /* the usual one */
#define N_TESTS             9
typedef struct TestKind { int kind; u64 test; } TestKind;
static TestKind test_kinds[N_TESTS] = {
    { KIND_ALL, TEST_ALL }, { KIND_ALL_NO_Z, TEST_ALL_NO_Z }, { KIND_ALL_RGB, TEST_ALL_RGB },
    { KIND_NEAR, TEST_NEAR }, { KIND_NEAR_NO_Z, TEST_NEAR_NO_Z }, { KIND_NEAR_RGB, TEST_NEAR_RGB }, { KIND_NEAR_Z_ONLY, TEST_NEAR_Z_ONLY },
    { KIND_ALL_ALPHA, TEST_ALL_ALPHA }, { KIND_NEAR_ALPHA, TEST_NEAR_ALPHA },
};

/* BUG (original): a value that is not in the list takes the number in front of the list (entry -1), which is other data of the program. No harm is
   done: the game sets only values that are in it. */
// XBOX 0x0002dfc0 PC 0x004276d0
void Model3EnvSetTEST(u64 test)
{
    int found = -1;
    int i;

    for (i = 0; i < N_TESTS; i++) {
        if (test == test_kinds[i].test) {
            found = i;
            break;
        }
    }
    model3_env.test = test_kinds[found].kind;
}

// XBOX 0x0002e010 PC 0x00427720
void Model3EnvResetTEST(void) { model3_env.test = KIND_NEAR_ALPHA; }

/* Sets Direct3D's alpha test, depth test and color mask for one of the nine kinds. In the depth buffer larger numbers are nearer. The states are
   the PC's; the Xbox's library has other numbers for the comparisons and the colors (xbox_d3d_sg.h). */
#define TEST_STATES(alpha_test, alpha_func, z_func, z_write, colour_mask) \
    XSET_RS(D3DRS_ALPHATESTENABLE, alpha_test); \
    XSET_RS(D3DRS_ALPHAREF, 0); \
    XSET_RS(D3DRS_ALPHAFUNC, alpha_func); \
    XSET_RS(D3DRS_ZENABLE, D3DZB_TRUE); \
    XSET_RS(D3DRS_ZFUNC, z_func); \
    XSET_RS(D3DRS_ZWRITEENABLE, z_write); \
    XSET_RS(D3DRS_COLORWRITEENABLE, colour_mask)
#define RGB_ONLY XD3DCOLORWRITEENABLE_RGB
#define RGBA (RGB_ONLY | XD3DCOLORWRITEENABLE_ALPHA)

// XBOX 0x0002e020 PC 0x00427730
void Model3EnvApplyTEST(int test)
{
    switch (test) {
    case KIND_ALL: TEST_STATES(FALSE, XD3DCMP_ALWAYS, XD3DCMP_ALWAYS, TRUE, RGBA); break;
    case KIND_ALL_NO_Z: TEST_STATES(FALSE, XD3DCMP_ALWAYS, XD3DCMP_ALWAYS, FALSE, RGBA); break;
    case KIND_ALL_RGB: TEST_STATES(FALSE, XD3DCMP_ALWAYS, XD3DCMP_ALWAYS, FALSE, RGB_ONLY); break;
    case KIND_NEAR: TEST_STATES(FALSE, XD3DCMP_ALWAYS, XD3DCMP_GREATEREQUAL, TRUE, RGBA); break;
    case KIND_NEAR_NO_Z: TEST_STATES(FALSE, XD3DCMP_ALWAYS, XD3DCMP_GREATEREQUAL, FALSE, RGBA); break;
    case KIND_NEAR_RGB: TEST_STATES(FALSE, XD3DCMP_ALWAYS, XD3DCMP_GREATEREQUAL, FALSE, RGB_ONLY); break;
    case KIND_NEAR_Z_ONLY: TEST_STATES(FALSE, XD3DCMP_ALWAYS, XD3DCMP_GREATEREQUAL, TRUE, 0); break;
    case KIND_ALL_ALPHA: TEST_STATES(TRUE, XD3DCMP_GREATER, XD3DCMP_ALWAYS, TRUE, RGBA); break;
    case KIND_NEAR_ALPHA: TEST_STATES(TRUE, XD3DCMP_GREATER, XD3DCMP_GREATEREQUAL, TRUE, RGBA); break;
    }
}

/* ALPHA: see ALPHA_... in sg_texture.h. The usual ones are ALPHA_MIX_FIX with 0x80 above it, which means "the new color alone" on the PS2, for the
   first list of parts, and ALPHA_MIX for the second. */
void Model3EnvSetVu0ALPHA(u64 alpha) { model3_env.vu0_alpha = alpha; }

// XBOX 0x0002e430 PC 0x00427b60
void Model3EnvSetALPHA(u64 alpha)
{
    model3_env.vu1_alpha = alpha;
    model3_env.vu0_alpha = alpha;
}

// XBOX 0x0002e450 PC 0x00427b80
void Model3EnvResetALPHA(void)
{
    model3_env.vu1_alpha = (u64)0x80 << 32 | ALPHA_MIX_FIX;
    Model3EnvSetVu0ALPHA(ALPHA_MIX);
}

void Model3EnvSetVu1FBA(u64 fba) { model3_env.vu1_fba = fba; }
void Model3EnvSetVu0FBA(u64 fba) { model3_env.vu0_fba = fba; }

// XBOX 0x0002e480 PC 0x00427bb0
void Model3EnvSetFBA(u64 fba)
{
    Model3EnvSetVu1FBA(fba);
    Model3EnvSetVu0FBA(fba);
}

void Model3EnvResetVu1FBA(void) { model3_env.vu1_fba = 1; }
void Model3EnvResetVu0FBA(void) { model3_env.vu0_fba = 1; }

// XBOX 0x0002e4a0 PC 0x00427bd0
void Model3EnvResetFBA(void)
{
    Model3EnvResetVu1FBA();
    Model3EnvResetVu0FBA();
}

void Model3EnvResetTFX(void)
{
    model3_env.vu1_tfx = 0x1800000000;
    model3_env.vu0_tfx = 0x1800000000;
}

void Model3EnvResetBackclip(void)
{
    model3_env.vu1_backclip_force = 0;
    model3_env.vu0_backclip_force = 0;
}

// XBOX 0x0002e4c0 PC 0x00427bf0
void Model3EnvSetNormalizeNormal(u8 normalize_normal) { model3_env.normalize_normal = normalize_normal; }
void Model3EnvResetNormalizeNormal(void) { model3_env.normalize_normal = 0; }
/* Nobody calls this one, so it is not in the program. */
void Model3EnvSetUpdateZFirst(u8 update_z_first) { model3_env.update_z_first = update_z_first; }
void Model3EnvResetUpdateZFirst(void) { model3_env.update_z_first = 0; }

// XBOX 0x0002e4d0 PC 0x00427c00
void Model3EnvReset(void)
{
    Model3EnvResetTEST();
    Model3EnvResetALPHA();
    Model3EnvResetFBA();
    Model3EnvResetTFX();
    Model3EnvResetBackclip();
    Model3EnvResetNormalizeNormal();
    Model3EnvResetUpdateZFirst();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
