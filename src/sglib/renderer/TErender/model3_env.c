/* sglib/renderer/TErender/model3_env.c: how the next models are to be drawn (blending, depth and alpha test), as the game asks for it through
   sg_terender.c. The game still hands over values of the PS2's drawing registers.

   On the PC only three things here have an effect, all in DrawParts (model3_vu1.c): test, and vu1_alpha and vu0_alpha, the blending for the two
   lists of parts. Of vu0_alpha only counts whether it adds or subtracts: DrawPart then sets the factors for the second list itself, always by the
   new color's alpha. FBA, TFX, backclip, normalize_normal and update_z_first are set and never read. */
#include "sg_terender.h"
#include "pc_d3d.h"

Model3Env model3_env;

/* Not in the PS2 prototype: the nine values of TEST that are known here (TEST_... in sg_texture.h, which says what they mean), each with a number */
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
// PC 0x004276d0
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

// PC 0x00427720
void Model3EnvResetTEST(void) { model3_env.test = KIND_NEAR_ALPHA; }

/* Not in the PS2 prototype. Sets Direct3D's alpha test, depth test and color mask for one of the nine kinds. In the depth buffer larger numbers are
   nearer. */
#define TEST_STATES(alpha_test, alpha_func, z_func, z_write, colour_mask) \
    SET_RS(D3DRS_ALPHATESTENABLE, alpha_test); \
    SET_RS(D3DRS_ALPHAREF, 0); \
    SET_RS(D3DRS_ALPHAFUNC, alpha_func); \
    SET_RS(D3DRS_ZENABLE, D3DZB_TRUE); \
    SET_RS(D3DRS_ZFUNC, z_func); \
    SET_RS(D3DRS_ZWRITEENABLE, z_write); \
    SET_RS(D3DRS_COLORWRITEENABLE, colour_mask)
#define RGB_ONLY (D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE)
#define RGBA (RGB_ONLY | D3DCOLORWRITEENABLE_ALPHA)

// PC 0x00427730
void Model3EnvApplyTEST(int test)
{
    switch (test) {
    case KIND_ALL: TEST_STATES(FALSE, D3DCMP_ALWAYS, D3DCMP_ALWAYS, TRUE, RGBA); break;
    case KIND_ALL_NO_Z: TEST_STATES(FALSE, D3DCMP_ALWAYS, D3DCMP_ALWAYS, FALSE, RGBA); break;
    case KIND_ALL_RGB: TEST_STATES(FALSE, D3DCMP_ALWAYS, D3DCMP_ALWAYS, FALSE, RGB_ONLY); break;
    case KIND_NEAR: TEST_STATES(FALSE, D3DCMP_ALWAYS, D3DCMP_GREATEREQUAL, TRUE, RGBA); break;
    case KIND_NEAR_NO_Z: TEST_STATES(FALSE, D3DCMP_ALWAYS, D3DCMP_GREATEREQUAL, FALSE, RGBA); break;
    case KIND_NEAR_RGB: TEST_STATES(FALSE, D3DCMP_ALWAYS, D3DCMP_GREATEREQUAL, FALSE, RGB_ONLY); break;
    case KIND_NEAR_Z_ONLY: TEST_STATES(FALSE, D3DCMP_ALWAYS, D3DCMP_GREATEREQUAL, TRUE, 0); break;
    case KIND_ALL_ALPHA: TEST_STATES(TRUE, D3DCMP_GREATER, D3DCMP_ALWAYS, TRUE, RGBA); break;
    case KIND_NEAR_ALPHA: TEST_STATES(TRUE, D3DCMP_GREATER, D3DCMP_GREATEREQUAL, TRUE, RGBA); break;
    }
}

/* ALPHA: see ALPHA_... in sg_texture.h. The usual ones are ALPHA_MIX_FIX with 0x80 above it, which means "the new color alone" on the PS2, for the
   first list of parts, and ALPHA_MIX for the second. On the PC the first list is blended only if the game has chosen a value
   (te_alpha_is_set). */
void Model3EnvSetVu0ALPHA(u64 alpha) { model3_env.vu0_alpha = alpha; }

// PC 0x00427b60
void Model3EnvSetALPHA(u64 alpha)
{
    model3_env.vu1_alpha = alpha;
    model3_env.vu0_alpha = alpha;
}

// PC 0x00427b80
void Model3EnvResetALPHA(void)
{
    model3_env.vu1_alpha = (u64)0x80 << 32 | ALPHA_MIX_FIX;
    Model3EnvSetVu0ALPHA(ALPHA_MIX);
}

void Model3EnvSetVu1FBA(u64 fba) { model3_env.vu1_fba = fba; }
void Model3EnvSetVu0FBA(u64 fba) { model3_env.vu0_fba = fba; }

// PC 0x00427bb0
void Model3EnvSetFBA(u64 fba)
{
    Model3EnvSetVu1FBA(fba);
    Model3EnvSetVu0FBA(fba);
}

void Model3EnvResetVu1FBA(void) { model3_env.vu1_fba = 1; }
void Model3EnvResetVu0FBA(void) { model3_env.vu0_fba = 1; }

// PC 0x00427bd0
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

// PC 0x00427bf0
void Model3EnvSetNormalizeNormal(u8 normalize_normal) { model3_env.normalize_normal = normalize_normal; }
void Model3EnvResetNormalizeNormal(void) { model3_env.normalize_normal = 0; }
/* Nobody calls this one, so it is not in the program. */
void Model3EnvSetUpdateZFirst(u8 update_z_first) { model3_env.update_z_first = update_z_first; }
void Model3EnvResetUpdateZFirst(void) { model3_env.update_z_first = 0; }

// PC 0x00427c00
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
