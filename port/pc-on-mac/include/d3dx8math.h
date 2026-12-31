/* Stand-in for D3DX 8: a matrix, a vector and the one function that the game's portable files use. picture.c has the function. */
#ifndef STANDIN_D3DX8MATH_H
#define STANDIN_D3DX8MATH_H
#include <d3d8.h>
typedef struct { float x, y, z; } D3DXVECTOR3;
typedef struct { union { struct { float _11, _12, _13, _14, _21, _22, _23, _24, _31, _32, _33, _34, _41, _42, _43, _44; }; float m[4][4]; }; } D3DXMATRIX;
#ifdef __cplusplus
extern "C"
#endif
D3DXMATRIX *D3DXMatrixTranspose(D3DXMATRIX *to, const D3DXMATRIX *from);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
