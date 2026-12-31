/* sglib/math/sg_vector.c: fixed vectors, no code (0x6112c0 in the program). */
#include "sg_math.h"

sgVec4 sg_vector_zero;
sgVec4 sg_vector_unit_x = { 1.0f, 0.0f, 0.0f, 0.0f };
sgVec4 sg_vector_unit_y = { 0.0f, 1.0f, 0.0f, 0.0f };
sgVec4 sg_vector_unit_z = { 0.0f, 0.0f, 1.0f, 0.0f };
sgVec4 sg_vector_unit_w = { 0.0f, 0.0f, 0.0f, 1.0f };        /* also the quaternion that turns nothing */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
