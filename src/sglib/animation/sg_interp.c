/* sglib/animation/sg_interp.c: values between two keys of an animation (see sg_interp.h).
   sgInterpVectorStep has no address of its own on the PC: the linker merged it with the identical sgQuatCopy. */
#include "sg_interp.h"

static sgMat4 hermite_base_matrix = {
    {  2.0f, -2.0f,  1.0f,  1.0f },
    { -3.0f,  3.0f, -2.0f, -1.0f },
    {  0.0f,  0.0f,  1.0f,  0.0f },
    {  1.0f,  0.0f,  0.0f,  0.0f }
};
static sgMat4 bezier_base_matrix = {         /* nothing uses it */
    { -1.0f,  3.0f, -3.0f,  1.0f },
    {  3.0f, -6.0f,  3.0f,  0.0f },
    { -3.0f,  3.0f,  0.0f,  0.0f },
    {  1.0f,  0.0f,  0.0f,  0.0f }
};

/* 16 bit numbers to float */
static __inline void VectorFromS4(float *v, short *s)
{
    v[0] = s[0] * (1.0f / 16); v[1] = s[1] * (1.0f / 16); v[2] = s[2] * (1.0f / 16); v[3] = s[3] * (1.0f / 16);
}

static __inline void VectorFromS12(float *v, short *s)
{
    v[0] = s[0] * (1.0f / 4096); v[1] = s[1] * (1.0f / 4096); v[2] = s[2] * (1.0f / 4096); v[3] = s[3] * (1.0f / 4096);
}

static __inline void QuatFromS15(float *q, short *s)
{
    q[0] = s[0] * (1.0f / 32768); q[1] = s[1] * (1.0f / 32768); q[2] = s[2] * (1.0f / 32768); q[3] = s[3] * (1.0f / 32768);
}

/* how much key0's value, key1's value, key0's slope and key1's slope count at u */
static void sgHermiteCalcBasis(float *v, float u)
{
    sgVec4 t;

    t[3] = 1.0f;
    t[2] = u;
    t[1] = u * u;
    t[0] = u * u * u;
    sgMatrixMulVector(v, hermite_base_matrix, t);
}

// PC 0x0041b5c0
void sgInterpVectorHermite(float *val, sgVectorHermiteKey *key0, sgVectorHermiteKey *key1, float u)
{
    int i;
    sgVec4 v;
    sgVec4 pt;
    sgVec4 r;

    sgHermiteCalcBasis(v, u);
    for (i = 0; i < 3; i++) {
        pt[0] = key0->p[i];
        pt[1] = key1->p[i];
        pt[2] = key0->Td[i];
        pt[3] = key1->Ts[i];
        sgVectorMul(r, v, pt);
        val[i] = r[0] + r[1] + r[2] + r[3];
    }
}

// PC 0x0041b6f0
void sgInterpVectorCardinal(float *val, sgVectorCardinalKey *key0, sgVectorCardinalKey *key1, float u)
{
    int i;
    sgVec4 v;
    sgVec4 pt;
    sgVec4 r;

    sgHermiteCalcBasis(v, u);
    for (i = 0; i < 3; i++) {
        pt[0] = key0->p[i];
        pt[1] = key1->p[i];
        pt[2] = key0->Tsd[i];
        pt[3] = key1->Tsd[i];
        sgVectorMul(r, v, pt);
        val[i] = r[0] + r[1] + r[2] + r[3];
    }
}

/* ((p0 * s + out * 3u) * s + in * 3u^2) * s + p1 * u^3, with s = 1 - u */
// PC 0x0041b820
void sgInterpVectorBezier(float *val, sgVectorBezierKey *key0, sgVectorBezierKey *key1, float u)
{
    float s = 1.0f - u;
    float u2 = u * u;
    sgVec4 v0;
    sgVec4 v1;
    sgVec4 out;
    sgVec4 in;
    sgVec4 p;

    sgVectorCopy(v0, key0->p);
    sgVectorCopy(out, key0->out_knot);
    sgVectorCopy(in, key1->in_knot);
    sgVectorCopy(v1, key1->p);
    sgVector3Scale(v0, v0, s);
    sgVector3Scale(out, out, 3.0f * u);
    sgVector3Add(p, v0, out);
    sgVector3Scale(p, p, s);
    sgVector3Scale(in, in, 3.0f * u2);
    sgVector3Add(p, p, in);
    sgVector3Scale(p, p, s);
    sgVector3Scale(v1, v1, u * u2);
    sgVector3Add(p, p, v1);
    sgVectorCopy(val, p);
}

// PC 0x0041b9c0
void sgInterpVectorLinear(float *val, sgVectorLinearKey *key0, sgVectorLinearKey *key1, float u)
{
    sgVec4 v0;
    sgVec4 v1;

    sgVectorCopy(v0, key0->p);
    sgVectorCopy(v1, key1->p);
    sgVector3Lerp(v0, v0, v1, u);
    sgVectorCopy(val, v0);
}

// PC 0x0041ba40
void sgInterpVectorS4Hermite(float *val, sgVectorS4HermiteKey *key0, sgVectorS4HermiteKey *key1, float u)
{
    sgVectorHermiteKey hkey0;
    sgVectorHermiteKey hkey1;

    VectorFromS4(hkey0.p, key0->p);
    VectorFromS4(hkey0.Td, key0->Td);
    VectorFromS4(hkey1.p, key1->p);
    VectorFromS4(hkey1.Ts, key1->Ts);
    sgInterpVectorHermite(val, &hkey0, &hkey1, u);
}

// PC 0x0041bbd0
void sgInterpVectorS4Cardinal(float *val, sgVectorS4CardinalKey *key0, sgVectorS4CardinalKey *key1, float u)
{
    sgVectorCardinalKey ckey0;
    sgVectorCardinalKey ckey1;

    VectorFromS4(ckey0.p, key0->p);
    VectorFromS4(ckey0.Tsd, key0->Tsd);
    VectorFromS4(ckey1.p, key1->p);
    VectorFromS4(ckey1.Tsd, key1->Tsd);
    sgInterpVectorCardinal(val, &ckey0, &ckey1, u);
}

// PC 0x0041bd60
void sgInterpVectorS4Bezier(float *val, sgVectorS4BezierKey *key0, sgVectorS4BezierKey *key1, float u)
{
    sgVectorBezierKey bkey0;
    sgVectorBezierKey bkey1;

    VectorFromS4(bkey0.p, key0->p);
    VectorFromS4(bkey0.out_knot, key0->out_knot);
    VectorFromS4(bkey1.p, key1->p);
    VectorFromS4(bkey1.in_knot, key1->in_knot);
    sgInterpVectorBezier(val, &bkey0, &bkey1, u);
}

// PC 0x0041bef0
void sgInterpVectorS4Linear(float *val, sgVectorS4LinearKey *key0, sgVectorS4LinearKey *key1, float u)
{
    sgVec4 v0;
    sgVec4 v1;

    VectorFromS4(v0, key0->p);
    VectorFromS4(v1, key1->p);
    sgVector3Lerp(v0, v0, v1, u);
    sgVectorCopy(val, v0);
}

// PC 0x0041bfd0
void sgInterpVectorS12Cardinal(float *val, sgVectorS12CardinalKey *key0, sgVectorS12CardinalKey *key1, float u)
{
    sgVectorCardinalKey ckey0;
    sgVectorCardinalKey ckey1;

    VectorFromS12(ckey0.p, key0->p);
    VectorFromS12(ckey0.Tsd, key0->Tsd);
    VectorFromS12(ckey1.p, key1->p);
    VectorFromS12(ckey1.Tsd, key1->Tsd);
    sgInterpVectorCardinal(val, &ckey0, &ckey1, u);
}

// PC 0x0041c160
void sgInterpVectorS12Linear(float *val, sgVectorS12LinearKey *key0, sgVectorS12LinearKey *key1, float u)
{
    sgVec4 v0;
    sgVec4 v1;

    VectorFromS12(v0, key0->p);
    VectorFromS12(v1, key1->p);
    sgVector3Lerp(v0, v0, v1, u);
    sgVectorCopy(val, v0);
}

void sgInterpVectorStep(float *val, sgVectorStepKey *key0, sgVectorStepKey *key1, float u) { sgVectorCopy(val, key0->p); }

// PC 0x0041c240
void sgInterpFloatLinear(float *val, sgFloatLinearKey *key0, sgFloatLinearKey *key1, float u)
{
    *val = key0->value * (1.0f - u) + key1->value * u;
}

// PC 0x0041c270
void sgInterpFloatCardinal(float *val, sgFloatCardinalKey *key0, sgFloatCardinalKey *key1, float u)
{
    sgVec4 v;
    sgVec4 pt;
    sgVec4 r;

    sgHermiteCalcBasis(v, u);
    pt[0] = key0->value;
    pt[1] = key1->value;
    pt[2] = key0->tan;
    pt[3] = key1->tan;
    sgVectorMul(r, v, pt);
    *val = r[0] + r[1] + r[2] + r[3];
}

// PC 0x0041c310
void sgInterpQuatSquad(float *val, sgQuatSquadKey *key0, sgQuatSquadKey *key1, float u) { sgQuatSquad(val, key0->q, key0->Td, key1->Ts, key1->q, u); }
// PC 0x0041c340
void sgInterpQuatBoehm(float *val, sgQuatBoehmKey *key0, sgQuatBoehmKey *key1, float u) { sgQuatSquad(val, key0->q, key0->Tq, key1->Tq, key1->q, u); }
// PC 0x0041c370
void sgInterpQuatLinear(float *val, sgQuatLinearKey *key0, sgQuatLinearKey *key1, float u) { sgQuatSlerp(val, key0->q, key1->q, u); }

// PC 0x0041c380
void sgInterpQuatS15Squad(float *val, sgQuatS15SquadKey *key0, sgQuatS15SquadKey *key1, float u)
{
    sgVec4 q0, t0, t1, q1;

    QuatFromS15(q0, key0->q);
    QuatFromS15(t0, key0->Td);
    QuatFromS15(q1, key1->q);
    QuatFromS15(t1, key1->Ts);
    sgQuatSquad(val, q0, t0, t1, q1, u);
}

// PC 0x0041c520
void sgInterpQuatS15Boehm(float *val, sgQuatS15BoehmKey *key0, sgQuatS15BoehmKey *key1, float u)
{
    sgVec4 q0, t0, t1, q1;

    QuatFromS15(q0, key0->q);
    QuatFromS15(t0, key0->Tq);
    QuatFromS15(q1, key1->q);
    QuatFromS15(t1, key1->Tq);
    sgQuatSquad(val, q0, t0, t1, q1, u);
}

// PC 0x0041c6c0
void sgInterpQuatS15Linear(float *val, sgQuatS15LinearKey *key0, sgQuatS15LinearKey *key1, float u)
{
    sgVec4 q0, q1;
    QuatFromS15(q0, key0->q);
    QuatFromS15(q1, key1->q);
    sgQuatSlerp(val, q0, q1, u);
}

/* Copies of inline functions of sg_math.h, made here because this file is the first to need them. The game has a third one between these two,
   sgVectorScale (0x0041b560): something in the developers' file used it, which is not in the finished program and is not known. */
// PC 0x0041b530
void sgVector3Add(float *dst, float *a, float *b);

// PC 0x0041b590
void sgVector3Scale(float *dst, float *v, float s);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
