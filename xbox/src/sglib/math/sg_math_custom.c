/* sglib/math/sg_math_custom.c: angles, random numbers, noise.
   The prototype's sgMathSinF, CosF, Atan2F and AcosF are inline (sg_math.h), as on the PC. The random generator is the prototype's; the PC
   version replaced it by the C library's. sgMathAngleRegulateF and V have only the SSE form: the PC version's test of the processor is not here. */
#include "sg_math.h"

/* An angle is scaled so that a whole turn is 2^24, cut to 24 bits with sign, and scaled back: the result lies between -pi and pi. */
#define TURN24_FROM_RADIAN 2670176.75f        /* 2^24 / (2 pi) */
#define RADIAN_FROM_TURN24 3.74507039e-07f    /* (2 pi) / 2^24 */

static const float range_table[4] = { TURN24_FROM_RADIAN, RADIAN_FROM_TURN24 };
/* for the PS2's sgMathSinF, CosF and sg_atan_asm; nothing uses them here, but they are still in the program. The sine: x * (1 + x2 * (...)) with these
   four coefficients from the last to the first, then pi/2, pi, 1/pi, 1/(2 pi). The arctangent's end with pi/2 and pi. */
unsigned int sincosdata[8] = { 0x362e9c14, 0xb94fb21f, 0x3c08873e, 0xbe2aaaa4, 0x3fc90fdb, 0x40490fdb, 0x3ea2f984, 0x3e22f984 };
unsigned int atandata[12] = {
    0x4c6a8d56, 0x4c005bfa, 0x4aaf3f3e, 0x48100000, 0x4c8b2f4c, 0x4c42dbd2, 0x4b47dae4, 0x495a0610, 0x4c0373c8, 0x3fc90fdb, 0x40490fdb, 0
};
/* ORDER: these four stand in the Xbox program in this order; `= 0` keeps it whatever the names are */
static float turn24_from_radian_xmm[4] = { 0 };         /* this one and radian_from_turn24_xmm: each number four times, for SSE */
static unsigned int *mt_next = 0;
static unsigned int mt_state[624] = { 0 };
static float radian_from_turn24_xmm[4] = { 0 };
static int mt_left = 1;

// XBOX 0x000276c0 PC 0x00421440
float sgMathAngleRegulateF(float a)
{
    float r;
    float b = TURN24_FROM_RADIAN;
    float c = RADIAN_FROM_TURN24;
    __asm {
        movss    xmm0, a
        movss    xmm1, b
        mulss    xmm0, xmm1
        cvtss2si eax, xmm0
        shl      eax, 8
        sar      eax, 8
        cvtsi2ss xmm0, eax
        mulss    xmm0, c
        movss    r, xmm0
    }
    return r;
}

/* the same for four angles at once */
// XBOX 0x00027710 PC 0x004214c0
void sgMathAngleRegulateV(float *dst, float *src)
{
    turn24_from_radian_xmm[0] = range_table[0];
    turn24_from_radian_xmm[1] = range_table[0];
    turn24_from_radian_xmm[2] = range_table[0];
    turn24_from_radian_xmm[3] = range_table[0];
    radian_from_turn24_xmm[0] = range_table[1];
    radian_from_turn24_xmm[1] = range_table[1];
    radian_from_turn24_xmm[2] = range_table[1];
    radian_from_turn24_xmm[3] = range_table[1];
    __asm {
        mov      eax, src
        lea      ecx, turn24_from_radian_xmm
        movups   xmm0, [eax]
        movups   xmm1, [ecx]
        mulps    xmm0, xmm1
        nop
        nop
        cvtps2pi mm0, xmm0              /* x and y as whole numbers */
        shufps   xmm0, xmm0, 0eh
        cvtps2pi mm1, xmm0              /* z and w */
        pslld    mm0, 8
        pslld    mm1, 8
        psrad    mm0, 8
        psrad    mm1, 8
        cvtpi2ps xmm0, mm1
        shufps   xmm0, xmm0, 40h
        cvtpi2ps xmm0, mm0
        lea      ecx, radian_from_turn24_xmm
        movups   xmm1, [ecx]
        mulps    xmm0, xmm1
        mov      eax, dst
        movups   [eax], xmm0
        emms
    }
}

/* Starts the generator (Mersenne Twister) from a number.
   BUG (original): ColdInit (pc/main.c) calls this once with what a clock function gives, and that function is empty on the Xbox:
   see docs/xbox/program-facts.md. */
// XBOX 0x000277b0 PC 0x00421590
void sgMathSrand(unsigned int seed)
{
    unsigned int s = seed;
    int j;

    mt_state[0] = s;
    for (j = 1; j < 624; j++) {
        s = 1812433253U * (s ^ (s >> 30)) + j;
        mt_state[j] = s;
    }
    mt_left = 1;
}

/* The next 32 bits. After 624 numbers the whole state is made anew. As the PS2 prototype has it (its names and line order). */
#define MT_MIX(u, v) (((u) & 0x80000000U) | ((v) & 0x7fffffffU))
#define MT_TWIST(u, v) ((MT_MIX(u, v) >> 1) ^ ((v) & 1U ? 0x9908b0dfU : 0U))
// XBOX 0x000277f0
static unsigned int mt_rand(void)
{
    unsigned int y;
    unsigned int *p;
    int j;

    if (--mt_left == 0) {
        p = mt_state;
        mt_left = 624;
        mt_next = mt_state;
        for (j = 624 - 397 + 1; --j; p++) *p = p[397] ^ MT_TWIST(p[0], p[1]);
        for (j = 397; --j; p++) *p = p[397 - 624] ^ MT_TWIST(p[0], p[1]);
        *p = p[397 - 624] ^ MT_TWIST(p[0], mt_state[0]);
    }
    y = *mt_next++;
    y ^= y >> 11;
    y ^= (y << 7) & 0x9d2c5680U;
    y ^= (y << 15) & 0xefc60000U;
    y ^= y >> 18;
    return y;
}

/* a random whole number from 0 up */
// XBOX 0x00027900
int sgMathRandI(void) { return mt_rand() >> 1; }

/* a random number from 0 to 0.99 */
// XBOX 0x00027910 PC 0x004215d0
float sgMathRandF(void)
{
    float f = itof(mt_rand() & 0x7fffffff) * (1.0f / 2147483648.0f);
    if (f < 0.0f) f = 0.0f;
    else if (f > 0.99f) f = 0.99f;
    return f;
}

/* a random number from -0.99 to 0.99 */
// XBOX 0x00027970 PC 0x00421620
float sgMathRandFs(void)
{
    unsigned int r = mt_rand();
    float f = itof(r & 0x7fffffff) * (1.0f / 2147483648.0f);

    if (r & 0x80000000) f = -f;
    if (f > 0.99f) f = 0.99f;
    else if (f < -0.99f) f = -0.99f;
    return f;
}

/* A random step from 0 to limit; the smaller rate, the more often it is small. If limit is below 0, the step's sign is random as well. */
// XBOX 0x000279e0 PC 0x00421680
float sgMathNoise1fSub(float limit, float rate)
{
    if (limit < 0.0f && (mt_rand() & 0x2000)) limit = -limit;
    return ((rate + 1.0f) * rate / (sgMathRandF() + rate) - rate) * limit;
}

/* One step of a value that trembles around `normal`: *p_add is its speed, pushed at random, pulled back by t_rate and braked by a_rate. */
// XBOX 0x00027a70 PC 0x004216d0
float sgMathNoise1f(float *p_base, float *p_add, float normal, float limit, float rate, float t_rate, float a_rate)
{
    *p_add = (*p_add + sgMathNoise1fSub(-limit, rate) - (*p_base - normal) * t_rate) * a_rate;
    return *p_base += *p_add;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
