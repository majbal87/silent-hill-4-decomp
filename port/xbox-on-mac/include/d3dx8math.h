/* Stand-in for D3DX: the one class that the Xbox version's sound uses, a place in the room. (For the matrices the game has its own declarations, xbox_d3d_sg.h.) */
#ifndef STANDIN_D3DX8MATH_H
#define STANDIN_D3DX8MATH_H
#include <windows.h>
#ifdef __cplusplus
struct D3DXVECTOR3 {
    float x, y, z;
    D3DXVECTOR3() {}
    D3DXVECTOR3(float a, float b, float c) : x(a), y(b), z(c) {}
    D3DXVECTOR3(const float *p) : x(p[0]), y(p[1]), z(p[2]) {}
    D3DXVECTOR3 operator-(const D3DXVECTOR3 &o) const { return D3DXVECTOR3(x - o.x, y - o.y, z - o.z); }
    D3DXVECTOR3 operator/(float f) const { return D3DXVECTOR3(x / f, y / f, z / f); }
    operator float *() { return &x; }
    operator const float *() const { return &x; }
};
#else
typedef struct { float x, y, z; } D3DXVECTOR3;
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
