/* sglib/animation/sg_interp.c: values between two keys of an animation. sg_anime.c calls these for the animations of characters, sf_sqtanime.c for the
   demos. The structures and their fields are the developers' (prototype).

   u goes from 0 (key0) to 1 (key1). The kinds of keys, by the end of their name:
   Linear     a straight line
   Hermite    p with a slope for leaving a key (Td) and one for reaching it (Ts)
   Cardinal   p with one slope for both (Tsd)
   Bezier     p with a control point before it (in_knot) and one after it (out_knot)
   Squad      a quaternion with a control quaternion for each side (Ts, Td); Boehm: with one for both (Tq)
   Step       key0 until key1 is reached
   Before that stands how the numbers are kept: nothing for float; S4, S12 and S15 for 16 bit numbers with 4, 12 or 15 bits after the point.
   The vectors' fourth number is not interpolated: the functions copy key0's, or leave val[3] alone (Hermite and Cardinal). */
#ifndef SG_INTERP_H
#define SG_INTERP_H
#include "sg_math.h"

/* ---------------------------------------------------------------- the keys */

typedef struct { float p[4]; } sgVectorLinearKey;
typedef struct { float p[4]; float Tsd[4]; } sgVectorCardinalKey;
typedef struct { float p[4]; float Ts[4]; float Td[4]; } sgVectorHermiteKey;
typedef struct { float p[4]; float in_knot[4]; float out_knot[4]; } sgVectorBezierKey;
typedef struct { float p[4]; } sgVectorStepKey;
typedef struct { short p[4]; } sgVectorS4LinearKey;
typedef struct { short p[4]; short Tsd[4]; } sgVectorS4CardinalKey;
typedef struct { short p[4]; short Ts[4]; short Td[4]; } sgVectorS4HermiteKey;
typedef struct { short p[4]; short in_knot[4]; short out_knot[4]; } sgVectorS4BezierKey;
typedef struct { short p[4]; } sgVectorS12LinearKey;
typedef struct { short p[4]; short Tsd[4]; } sgVectorS12CardinalKey;
typedef struct { float value; } sgFloatLinearKey;
typedef struct { float value; float tan; } sgFloatCardinalKey;
typedef struct { float q[4]; } sgQuatLinearKey;
typedef struct { float q[4]; float Tq[4]; } sgQuatBoehmKey;
typedef struct { float q[4]; float Ts[4]; float Td[4]; } sgQuatSquadKey;
typedef struct { short q[4]; } sgQuatS15LinearKey;
typedef struct { short q[4]; short Tq[4]; } sgQuatS15BoehmKey;
typedef struct { short q[4]; short Ts[4]; short Td[4]; } sgQuatS15SquadKey;

/* ---------------------------------------------------------------- the functions */

void sgInterpVectorHermite(float *val, sgVectorHermiteKey *key0, sgVectorHermiteKey *key1, float u);
void sgInterpVectorCardinal(float *val, sgVectorCardinalKey *key0, sgVectorCardinalKey *key1, float u);
void sgInterpVectorBezier(float *val, sgVectorBezierKey *key0, sgVectorBezierKey *key1, float u);
void sgInterpVectorLinear(float *val, sgVectorLinearKey *key0, sgVectorLinearKey *key1, float u);
void sgInterpVectorS4Hermite(float *val, sgVectorS4HermiteKey *key0, sgVectorS4HermiteKey *key1, float u);
void sgInterpVectorS4Cardinal(float *val, sgVectorS4CardinalKey *key0, sgVectorS4CardinalKey *key1, float u);
void sgInterpVectorS4Bezier(float *val, sgVectorS4BezierKey *key0, sgVectorS4BezierKey *key1, float u);
void sgInterpVectorS4Linear(float *val, sgVectorS4LinearKey *key0, sgVectorS4LinearKey *key1, float u);
void sgInterpVectorS12Cardinal(float *val, sgVectorS12CardinalKey *key0, sgVectorS12CardinalKey *key1, float u);
void sgInterpVectorS12Linear(float *val, sgVectorS12LinearKey *key0, sgVectorS12LinearKey *key1, float u);
void sgInterpVectorStep(float *val, sgVectorStepKey *key0, sgVectorStepKey *key1, float u);
void sgInterpFloatLinear(float *val, sgFloatLinearKey *key0, sgFloatLinearKey *key1, float u);
void sgInterpFloatCardinal(float *val, sgFloatCardinalKey *key0, sgFloatCardinalKey *key1, float u);
void sgInterpQuatSquad(float *val, sgQuatSquadKey *key0, sgQuatSquadKey *key1, float u);
void sgInterpQuatBoehm(float *val, sgQuatBoehmKey *key0, sgQuatBoehmKey *key1, float u);
void sgInterpQuatLinear(float *val, sgQuatLinearKey *key0, sgQuatLinearKey *key1, float u);
void sgInterpQuatS15Squad(float *val, sgQuatS15SquadKey *key0, sgQuatS15SquadKey *key1, float u);
void sgInterpQuatS15Boehm(float *val, sgQuatS15BoehmKey *key0, sgQuatS15BoehmKey *key1, float u);
void sgInterpQuatS15Linear(float *val, sgQuatS15LinearKey *key0, sgQuatS15LinearKey *key1, float u);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
