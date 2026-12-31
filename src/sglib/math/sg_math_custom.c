/* sglib/math/sg_math_custom.c: angles, random numbers, noise.
   The prototype's sgMathSinF, CosF, Atan2F and AcosF are inline on the PC (sg_math.h); its own random generator is replaced by the C library's. */
#include "sg_math.h"
#include "libvu0.h"
#include "pc_settings.h"
#include <stdlib.h>

/* An angle is scaled so that a whole turn is 2^24, cut to 24 bits with sign, and scaled back: the result lies between -pi and pi. */
#define TURN24_FROM_RADIAN 2670176.75f        /* 2^24 / (2 pi) */
#define RADIAN_FROM_TURN24 3.74507039e-07f    /* (2 pi) / 2^24 */

static const float range_table[4] = { TURN24_FROM_RADIAN, RADIAN_FROM_TURN24 };
/* for the PS2's sgMathSinF, CosF and sg_atan_asm; not used on the PC, but still in the program. The sine: x * (1 + x2 * (...)) with these
   four coefficients from the last to the first, then pi/2, pi, 1/pi, 1/(2 pi). The arctangent's end with pi/2 and pi. */
unsigned int sincosdata[8] = { 0x362e9c14, 0xb94fb21f, 0x3c08873e, 0xbe2aaaa4, 0x3fc90fdb, 0x40490fdb, 0x3ea2f984, 0x3e22f984 };
unsigned int atandata[12] = {
    0x4c6a8d56, 0x4c005bfa, 0x4aaf3f3e, 0x48100000, 0x4c8b2f4c, 0x4c42dbd2, 0x4b47dae4, 0x495a0610, 0x4c0373c8, 0x3fc90fdb, 0x40490fdb, 0
};
static float radian_from_turn24_xmm[4];         /* ORDER: the names of this one and of turn24_from_radian_xmm. Each number four times, for SSE */

static unsigned int mt_state[624];
static int mt_left = 1;

static float turn24_from_radian_xmm[4];

// PC 0x00421440
float sgMathAngleRegulateF(float a)
{
    float r;

    if (cpu_has_sse) {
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
    } else {
        int turn = a * TURN24_FROM_RADIAN;
        __asm {
            mov eax, turn
            shl eax, 8
            sar eax, 8
            mov turn, eax
        }
        return turn * RADIAN_FROM_TURN24;
    }
}

/* the same for four angles at once */
// PC 0x004214c0
void sgMathAngleRegulateV(float *dst, float *src)
{
    if (cpu_has_sse) {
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
    } else {
        dst[0] = sgMathAngleRegulateF(src[0]);
        dst[1] = sgMathAngleRegulateF(src[1]);
        dst[2] = sgMathAngleRegulateF(src[2]);
        dst[3] = sgMathAngleRegulateF(src[3]);
    }
}

/* Fills the prototype's generator (Mersenne Twister). On the PC nothing reads its numbers any more: see sgMathRandI.
   BUG (original): so main.c's call, which was meant to start the random numbers from the clock, has no effect. Nothing calls srand() for the C
   library's rand() either, and its sequence is the same each time the game is started. */
// PC 0x00421590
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

/* a random number from 0 to 0.99 */
// PC 0x004215d0
float sgMathRandF(void)
{
    float f = ((int)mt_rand() & 0x7fffffff) * (1.0f / 2147483648.0f);
    if (f < 0.0f) return 0.0f;
    if (f > 0.99f) return 0.99f;
    return f;
}

/* a random number from -0.99 to 0.99 */
// PC 0x00421620
float sgMathRandFs(void)
{
    unsigned int r = mt_rand();
    float f = (int)(r & 0x7fffffff) * (1.0f / 2147483648.0f);

    if (r & 0x80000000) f = -f;
    if (f > 0.99f) return 0.99f;
    if (f < -0.99f) return -0.99f;
    return f;
}

/* A random step from 0 to limit; the smaller rate, the more often it is small. If limit is below 0, the step's sign is random as well. */
// PC 0x00421680
float sgMathNoise1fSub(float limit, float rate)
{
    if (limit < 0.0f && (rand() & 0x2000)) limit = -limit;
    return ((rate + 1.0f) * rate / (sgMathRandF() + rate) - rate) * limit;
}

/* One step of a value that trembles around `normal`: *p_add is its speed, pushed at random, pulled back by t_rate and braked by a_rate. */
// PC 0x004216d0
float sgMathNoise1f(float *p_base, float *p_add, float normal, float limit, float rate, float t_rate, float a_rate)
{
    *p_add = (*p_add + sgMathNoise1fSub(-limit, rate) - (*p_base - normal) * t_rate) * a_rate;
    return *p_base += *p_add;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
