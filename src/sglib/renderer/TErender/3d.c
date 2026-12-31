/* sglib/renderer/TErender/3d.c: vectors and matrices everybody can use. The file, the names and their order are the prototype's. */
#include "sg_renderer.h"

typedef __declspec(align(16)) int sgIVec4[4];

sgIVec4 zero_ivector = { 0, 0, 0, 0 };
sgIVec4 unit_ivector_x = { 1, 0, 0, 0 };
sgIVec4 unit_ivector_y = { 0, 1, 0, 0 };
sgIVec4 unit_ivector_z = { 0, 0, 1, 0 };
sgIVec4 unit_ivector_w = { 0, 0, 0, 1 };
sgVec4 zero_fvector = { 0.0f, 0.0f, 0.0f, 0.0f };
sgVec4 unit_fvector_x = { 1.0f, 0.0f, 0.0f, 0.0f };
sgVec4 unit_fvector_y = { 0.0f, 1.0f, 0.0f, 0.0f };
sgVec4 unit_fvector_z = { 0.0f, 0.0f, 1.0f, 0.0f };
sgVec4 unit_fvector_w = { 0.0f, 0.0f, 0.0f, 1.0f };
sgMat4 zero_fmatrix = { { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f } };
sgMat4 unit_fmatrix = { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f } };
/* from Softimage's coordinates to the PS2's and back: y and z turned round */
sgMat4 si2ps_fmatrix = { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f } };
sgMat4 ps2si_fmatrix = { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f } };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
