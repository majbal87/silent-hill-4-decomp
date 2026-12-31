/* sglib/renderer/TErender/light.c: the lights that shine on characters and other models (TE renderer), and what the drawing code needs of them.

   sg_terender_light.c translates the game's lights into these; it uses only the first 8 of the 16 places. LightUpdateInfoByScene works out the
   parallel lights and the highlight; in spite of its name it also runs before each model, because a point light's highlight depends on where the
   model is (sgTERenderLightUpdateByPos). LightUpdateInfoByPos chooses the point and spot lights for one model.
   model3_vu1.c fetches the results: of the parallel lights it uses only the first matrix, so only the three strongest count.

   A light's "intensity" is its color as one number. A "reflection" light does not light the model; it only makes the highlight on it. */
#define LIGHT_ACCESSORS_ARE_FUNCTIONS   /* see sg_renderer.h */
#include "sg_renderer.h"
#include "sg_terender.h"
#include <string.h>
#include <stdlib.h>

LightWork light_work = { 0 };            /* Xbox: `= 0`, see sg_matrix_zero (sg_matrix.c) */
sgVec4 monochrome_vector = { 0.3f, 0.6f, 0.1f, 0.0f };       /* how much red, green and blue count for brightness */

/* Only the Xbox has these three as functions that can be called (sgTERenderLightUpdateByPos does); this file's own uses are inline. LightPos has
   no place of its own: the linker made it one with sgLightPosition, which has the same instructions. */
// XBOX 0x0002ca60
Light *LightPointer(int n) { return &light_work.lights[n]; }
// XBOX 0x00027560
float *LightPos(Light *l) { return l->pos; }
// XBOX 0x0002ca70
float *LightDir(Light *l) { return l->dir; }

static void UpdateIntensity(Light *l)
{
    l->intensity2 = sceVu0InnerProduct(l->color, monochrome_vector);
    l->intensity = sgMathAbsF(l->intensity2);
}

/* The falloff, 1 at f_start and 0 at f_end, in two forms: distance * f_a + f_b (CalcInfluence), and f_ra / distance + f_rb (for the shaders). */
static void UpdateFParam(Light *l)
{
    float a = 1.0f / (l->f_start - l->f_end);
    l->f_a = a;
    l->f_b = -(a * l->f_end);
    l->f_rb = l->f_start / (l->f_start - l->f_end);
    l->f_ra = -(l->f_rb * l->f_end);
}

/* the same for the spread of a spot light, in its first form */
static void UpdateSParam(Light *l)
{
    l->s_a = 1.0f / (l->s_start - l->s_end);
    l->s_b = -(l->s_a * l->s_end);
}

// XBOX 0x0002ca80 PC 0x00426010
void LightDelete(int n)
{
    Light *l = LightPointer(n);
    l->kind = LIGHT_NONE;
}

// XBOX 0x0002d550 PC 0x00426ba0
void LightSetParallel(int n, float *dir, float *color)
{
    Light *l = LightPointer(n);
    memset(l, 0, sizeof(Light));
    l->kind = LIGHT_PARALLEL;
    LightSetDir(n, dir);
    LightSetColor(n, color);
}

/* full light up to the distance f_start, none from f_end on */
// XBOX 0x0002d5a0 PC 0x00426be0
void LightSetPoint(int n, float *pos, float *color, float f_start, float f_end)
{
    Light *l = LightPointer(n);

    memset(l, 0, sizeof(Light));
    l->kind = LIGHT_POINT;
    LightSetPos(n, pos);
    LightSetDir(n, unit_fvector_z);
    LightSetColor(n, color);
    LightSetFalloff(n, f_start, f_end);
}

/* Never called with a light of the game: sf_light.c hands no spot lights on. */
// XBOX 0x0002d6c0 PC 0x00426c80
void LightSetSpot(int n, float *pos, float *dir, float *color, float f_start, float f_end, float s_start, float s_end)
{
    Light *l = LightPointer(n);

    memset(l, 0, sizeof(Light));
    l->kind = LIGHT_SPOT;
    LightSetPos(n, pos);
    LightSetDir(n, dir);
    LightSetColor(n, color);
    LightSetFalloff(n, f_start, f_end);
    LightSetSpread(n, s_start, s_end);
}

// XBOX 0x0002d7c0 PC 0x00426d40
void LightSetReflection(int n, float *dir, float *color)
{
    Light *l = LightPointer(n);
    memset(l, 0, sizeof(Light));
    l->kind = LIGHT_REFLECTION;
    LightSetDir(n, dir);
    LightSetColor(n, color);
}

// XBOX 0x0002caa0 PC 0x00426030
void LightSetPos(int n, float *pos)
{
    Light *l = LightPointer(n);
    sceVu0CopyVector(l->pos, pos);
}

/* dir need not have the length 1; for (0, 0, 0) it becomes the z axis */
// XBOX 0x0002cac0 PC 0x00426060
void LightSetDir(int n, float *dir)
{
    Light *l = LightPointer(n);

    if (dir[0] == 0.0f && dir[1] == 0.0f && dir[2] == 0.0f) {
        sceVu0CopyVector(l->dir, unit_fvector_z);
    } else {
        sceVu0Normalize(l->dir, dir);
        l->dir[3] = 0.0f;
    }
}

/* shadow_density comes to nothing: only UpdateShadows asks for it, and only for LIGHT_SHADOW1 and 2 (see there). */
// XBOX 0x0002cb30 PC 0x004260e0
void LightSetColor(int n, float *color)
{
    Light *l = LightPointer(n);

    sceVu0CopyVector(l->color, color);
    UpdateIntensity(l);
    switch (l->kind) {
    case LIGHT_PARALLEL:
    case LIGHT_POINT:
        l->shadow_density = l->intensity;
        break;
    case LIGHT_SHADOW1:
    case LIGHT_SHADOW2:
        break;
    default:
        l->shadow_density = 0.0f;
        break;
    }
}

void LightSetFalloff(int n, float f_start, float f_end)
{
    Light *l = LightPointer(n);
    l->f_start = f_start;
    l->f_end = f_end;
    UpdateFParam(l);
}

void LightSetSpread(int n, float s_start, float s_end)
{
    Light *l = LightPointer(n);
    l->s_start = s_start;
    l->s_end = s_end;
    UpdateSParam(l);
}

/* influence: how strongly the light reaches the nearest point of a ball around center */
// XBOX 0x0002cbc0 PC 0x00426170
static void CalcInfluence(Light *l, float *center, float radius)
{
    sgVec4 diff;
    float dist;
    float f_inf;

    switch (l->kind) {
    case LIGHT_NONE:
        l->influence = 0.0f;
        l->influence2 = 0.0f;
        break;
    case LIGHT_PARALLEL:
    case LIGHT_REFLECTION:
        l->influence = l->intensity;
        l->influence2 = l->intensity2;
        break;
    case LIGHT_POINT:
    case LIGHT_SPOT:
        sceVu0SubVector(diff, center, l->pos);
        dist = sgMathSqrtF(sceVu0InnerProduct(diff, diff));
        f_inf = ktClampFloat((dist - radius) * l->f_a + l->f_b, 0.0f, 1.0f);
        l->influence = f_inf * l->intensity;
        l->influence2 = f_inf * l->intensity2;
        break;
    }
}

/* for qsort: the strongest first */
// XBOX 0x0002cca0 PC 0x00426240
static int CompareByIntensity(const void *xx, const void *yy)
{
    Light *x = *(Light **)xx, *y = *(Light **)yy;
    if (x->intensity < y->intensity) return 1;
    if (x->intensity > y->intensity) return -1;
    return 0;
}

// XBOX 0x0002ccd0 PC 0x00426280
static int CompareByInfluence(const void *xx, const void *yy)
{
    Light *x = *(Light **)xx, *y = *(Light **)yy;
    if (x->influence < y->influence) return 1;
    if (x->influence > y->influence) return -1;
    return 0;
}

// XBOX 0x0002cd00 PC 0x004262c0
static int CompareByShadowDensity(const void *xx, const void *yy)
{
    Light *x = *(Light **)xx, *y = *(Light **)yy;
    if (x->shadow_density < y->shadow_density) return 1;
    if (x->shadow_density > y->shadow_density) return -1;
    return 0;
}

// XBOX 0x0002cd30 PC 0x00426300
static void UpdateViewParams(void)
{
    sgMat4 wvm;
    int i;
    Light *l;

    sceVu0CopyMatrix(wvm, *sgTERenderWorldViewMatrix());
    for (i = 0; i < 16; i++) {
        l = LightPointer(i);
        if (l->kind > LIGHT_NONE && l->kind <= LIGHT_SHADOW2) {
            ktVu0ApplyMatrixXYZ1(l->vpos, wvm, l->pos);
            ktVu0ApplyMatrixXYZ0(l->vdir, wvm, l->dir);
        }
    }
}

/* The parallel lights, strongest first, packed for the shaders: a matrix holds the directions of up to four lights as its columns
   (nlms in the world, vnlms as the camera sees them) and another their colors as its rows (lcms). The first matrix takes three
   lights only: its fourth column is for the highlight (UpdateReflections). */
// XBOX 0x0002cda0 PC 0x00426370
static void UpdateParallels(void)
{
    Light *a[16];
    int n_parallels = 0;
    int matrix_no;
    int offset;
    int i;

    light_work.n_valid_parallels = 0;
    light_work.n_valid_parallel_matrices = 0;
    for (i = 0; i < 2; i++) {
        sceVu0CopyMatrix(light_work.nlms[i], zero_fmatrix);
        sceVu0CopyMatrix(light_work.vnlms[i], zero_fmatrix);
        sceVu0CopyMatrix(light_work.lcms[i], zero_fmatrix);
    }
    for (i = 0; i < 16; i++) {
        Light *l = LightPointer(i);
        switch (l->kind) {
        case LIGHT_PARALLEL:
            if (!(l->intensity <= 0.0f)) a[n_parallels++] = l;
            break;
        }
    }
    qsort(a, n_parallels, sizeof(Light *), CompareByIntensity);
    matrix_no = 0;
    offset = 0;
    for (i = 0; i < n_parallels; i++) {
        Light *l = a[i];
        switch (l->kind) {
        case LIGHT_PARALLEL:
            if (matrix_no < 2) {
                float (*nlm)[4] = light_work.nlms[matrix_no];
                float (*vnlm)[4] = light_work.vnlms[matrix_no];
                float (*lcm)[4] = light_work.lcms[matrix_no];
                nlm[0][offset] = l->dir[0];
                nlm[1][offset] = l->dir[1];
                nlm[2][offset] = l->dir[2];
                vnlm[0][offset] = l->vdir[0];
                vnlm[1][offset] = l->vdir[1];
                vnlm[2][offset] = l->vdir[2];
                lcm[offset][0] = l->color[0];
                lcm[offset][1] = l->color[1];
                lcm[offset][2] = l->color[2];
                offset++;
                if ((offset == 3 && matrix_no == 0) || offset == 4) {
                    matrix_no++;
                    offset = 0;
                }
                light_work.n_valid_parallels++;
            }
            break;
        }
    }
    light_work.n_valid_parallel_matrices = (light_work.n_valid_parallels + 4) / 4;
}

/* The strongest reflection light gives the highlight: its half vector (between the light and the eye) goes into the fourth column of
   the first direction matrices, and a matrix that looks along it (nhm in the world, vnhm as the camera sees it) is built for the
   shaders that fetch the highlight from a texture. nhm and nlms, the ones in the world, are not used by anything.
   Strongest means by the color the light was added with: sgTERenderLightUpdateByPos makes a highlight weaker with the distance, but leaves its
   intensity as it is. */
// XBOX 0x0002cee0 PC 0x004264d0
void UpdateReflections(void)
{
    static sgVec4 nhm3 = { 0.5f, 0.5f, 0.0f, 1.0f };
    Light *a[16];
    int n_reflections = 0;
    sgMat4 wvm;
    sgMat4 vwm;
    int i;
    Light *l;
    sgVec4 hv;
    sgVec4 vhv;

    float (*nlm)[4];
    float (*vnlm)[4];
    float (*nhm)[4];
    float (*vnhm)[4];
    float *dir_y;

    light_work.reflection_brightness = 0.0f;
    sceVu0CopyVector(light_work.reflection_color, zero_fvector);
    sceVu0CopyMatrix(light_work.nhm, zero_fmatrix);
    for (i = 0; i < 16; i++) {
        l = LightPointer(i);
        if (l->kind == LIGHT_REFLECTION) a[n_reflections++] = l;
    }
    if (n_reflections == 0) return;

    sceVu0CopyMatrix(wvm, *sgTERenderWorldViewMatrix());
    sceVu0TransposeMatrix(vwm, wvm);
    vwm[2][3] = 0.0f;
    vwm[1][3] = 0.0f;
    dir_y = vwm[1];

    /* the half vector, in the world and as the camera sees it */
    qsort(a, n_reflections, sizeof(Light *), CompareByIntensity);
    l = a[0];
    sceVu0AddVector(hv, l->dir, vwm[2]);
    sceVu0Normalize(hv, hv);
    sceVu0AddVector(vhv, l->vdir, unit_fvector_z);
    sceVu0Normalize(vhv, vhv);
    nlm = light_work.nlms[0];
    vnlm = light_work.vnlms[0];
    nlm[0][3] = hv[0];
    nlm[1][3] = hv[1];
    nlm[2][3] = hv[2];
    vnlm[0][3] = vhv[0];
    vnlm[1][3] = vhv[1];
    vnlm[2][3] = vhv[2];
    light_work.reflection_brightness = sceVu0InnerProduct(l->color, monochrome_vector);

    /* The two matrices. Their last row, nhm3, puts the middle of the texture where the surface looks along the half vector. */
    nhm = light_work.nhm;
    vnhm = light_work.vnhm;
    if (hv[0] == 0.0f && hv[1] == 0.0f && hv[2] == 0.0f) hv[0] = 1.0f;
    sceVu0OuterProduct(nhm[0], dir_y, hv);
    sceVu0OuterProduct(nhm[1], hv, nhm[0]);
    sceVu0Normalize(nhm[0], nhm[0]);
    sceVu0Normalize(nhm[1], nhm[1]);
    sceVu0CopyVector(nhm[2], hv);
    sceVu0CopyVector(nhm[3], unit_fvector_w);
    sceVu0TransposeMatrix(nhm, nhm);
    sceVu0CopyVector(nhm[3], nhm3);

    if (vhv[0] == 0.0f && vhv[1] == 0.0f && vhv[2] == 0.0f) vhv[0] = 1.0f;
    sceVu0OuterProduct(vnhm[0], unit_fvector_y, vhv);
    sceVu0OuterProduct(vnhm[1], vhv, vnhm[0]);
    sceVu0Normalize(vnhm[0], vnhm[0]);
    sceVu0Normalize(vnhm[1], vnhm[1]);
    sceVu0CopyVector(vnhm[2], vhv);
    sceVu0CopyVector(vnhm[3], unit_fvector_w);
    sceVu0TransposeMatrix(vnhm, vnhm);
    sceVu0CopyVector(vnhm[3], nhm3);

    sceVu0CopyVector(light_work.reflection_color, l->color);
}

/* Not used by anything in the program. The second looks like a color, the first like three numbers for tuning. */
static sgVec4 unused_numbers = { -11.105f, -11.5428f, -11.9768f, 0.0f };
static sgVec4 unused_color = { 0.8f, 0.8f, 0.8f, 0.0f };

/* The lights that throw a shadow (LIGHT_SHADOW1 and 2): the eight densest are kept. It never finds any: no function makes a light of these kinds, and
   nobody asks for valid_shadows. The game's shadows are the SV renderer's. */
// XBOX 0x0002d1e0 PC 0x004267d0
static void UpdateShadows(void)
{
    Light *a[16];
    int n_shadows = 0;
    int i;

    light_work.n_valid_shadows = 0;
    for (i = 0; i < 16; i++) {
        Light *l = LightPointer(i);
        switch (l->kind) {
        case LIGHT_SHADOW1:
        case LIGHT_SHADOW2:
            if (!(l->shadow_density <= 0.0f)) a[n_shadows++] = l;
            break;
        }
    }
    if (n_shadows) {
        qsort(a, n_shadows, sizeof(Light *), CompareByShadowDensity);
        light_work.n_valid_shadows = n_shadows < 8 ? n_shadows : 8;
        for (i = 0; i < light_work.n_valid_shadows; i++) {
            Light *l = a[i];
            switch (l->kind) {
            case LIGHT_SHADOW1:
            case LIGHT_SHADOW2:
                light_work.valid_shadows[i] = l;
                break;
            }
        }
    }
}

/* the point and spot lights that reach a ball around center: the four strongest are kept */
// XBOX 0x0002d380 PC 0x004269c0
static void UpdateExtras(float *center, float radius)
{
    Light *a[16];
    int n_extras = 0;
    int i;
    Light *l;

    light_work.n_valid_extras = 0;
    for (i = 0; i < 16; i++) {
        l = LightPointer(i);
        switch (l->kind) {
        case LIGHT_POINT:
        case LIGHT_SPOT:
            CalcInfluence(l, center, radius);
            if (!(l->influence <= 0.0f)) a[n_extras++] = l;
            break;
        }
    }
    if (n_extras) {
        qsort(a, n_extras, sizeof(Light *), CompareByInfluence);
        light_work.n_valid_extras = n_extras < 4 ? n_extras : 4;
        for (i = 0; i < light_work.n_valid_extras; i++) light_work.valid_extras[i] = a[i];
    }
}

// XBOX 0x0002d430 PC 0x00426a70
void LightUpdateInfoByScene(void)
{
    UpdateViewParams();
    UpdateParallels();
    UpdateReflections();
    UpdateShadows();
}

// XBOX 0x0002d450 PC 0x00426a90
void LightUpdateInfoByPos(float *center, float radius) { UpdateExtras(center, radius); }

/* How many matrices with parallel lights there are. For exactly 4 lights it says 1, though they take two. That does no harm: what MakeData does
   with a second one is not used, and the three functions for lit parts (model3_vu1.c) call it and do not look at the answer. */
// XBOX 0x0002d460 PC 0x00426aa0
int LightNValidParallelMatrices(void) { return (light_work.n_valid_parallels + 3) / 4; }
// XBOX 0x0002d480 PC 0x00426ac0
void LightGetNthViewNLM(float nlm[4][4], int n) { sceVu0CopyMatrix(nlm, light_work.vnlms[n]); }
// XBOX 0x0002d4a0 PC 0x00426ae0
void LightGetNthLCM(float lcm[4][4], int n) { sceVu0CopyMatrix(lcm, light_work.lcms[n]); }
// XBOX 0x0002d4c0 PC 0x00426b00
float LightReflectionBrightness(void) { return light_work.reflection_brightness; }
// XBOX 0x0002d4d0 PC 0x00426b10
void LightGetReflectionColor(float *color) { sceVu0CopyVector(color, light_work.reflection_color); }

/* nobody calls it, and the Xbox program has no such function */
float *LightReflectionColor(void) { return light_work.reflection_color; }
// XBOX 0x0002d4f0 PC 0x00426b30
void LightGetNthViewNHM(float nhm[4][4], int n) { sceVu0CopyMatrix(nhm, light_work.vnhm); }
// XBOX 0x0002d500 PC 0x00426b50
int LightNValidExtras(void) { return light_work.n_valid_extras; }
// XBOX 0x0002d510 PC 0x00426b60
Light *LightNthValidExtra(int n) { return n < light_work.n_valid_extras ? light_work.valid_extras[n] : 0; }
// XBOX 0x0002d530 PC 0x00426b80
void LightInit(void) { memset(&light_work, 0, sizeof(light_work)); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
