/* pc/shaders/vs_2d.h (Xbox): the vertex shaders for flat drawing, chosen by 1000000n.
   Written out from the program by a script, one line an instruction; how to read a line: xvs.h. */
static DWORD vs_2d_0[] = {
    XVS(7),
    MOV(D(OPOS, xyzw), S(V(0), xyzw)),
    MOV(D(OFOG, x), S(C(1), xyzw)),
    MOV(D(OD0, xyzw), S(V(1), xyzw)),
    MOV(D(OT0, xyz), S(V(2), xyzw)),
    MOV(D(OT0, w), S(C(1), xyzw)),
    MUL_RCC(D(OPOS, xyz), S(R(12), xyzw), S(C(3), xyzw), D(R(1), x), S(R(12), wwww)),
    LAST(MAD(D(OPOS, xyz), S(R(12), xyzw), S(R(1), xxxx), S(C(4), xyzw))),
};
static DWORD vs_2d_1[] = {
    XVS(5),
    MOV(D(OPOS, xyzw), S(V(0), xyzw)),
    MOV(D(OFOG, x), S(C(1), xyzw)),
    MOV(D(OD0, xyzw), S(V(1), xyzw)),
    MOV(D(OT0, xyz), S(V(2), xyzw)),
    LAST(MOV(D(OT0, w), S(C(1), xyzw))),
};
static DWORD vs_2d_2[] = {
    XVS(8),
    MOV(D(OPOS, xyz), S(V(0), xyzz)),
    MOV(D(OPOS, w), S(C(1), wwww)),
    MOV(D(OFOG, x), S(C(1), xyzw)),
    MOV(D(OD0, xyzw), S(V(1), xyzw)),
    MOV(D(OT0, xyzw), S(V(2), xyzw)),
    MUL_RCC(D(OPOS, xyz), S(R(12), xyzw), S(C(3), xyzw), D(R(1), x), S(R(12), wwww)),
    MOV(D(OPOS, w), S(V(0), wwww)),
    LAST(MAD(D(OPOS, xyz), S(R(12), xyzw), S(R(1), xxxx), S(C(4), xyzw))),
};

static VertexShader vs_2d[3] = {       /* 269b84 */
    { -1, decl_2d, vs_2d_0, 0x1c },
    { -1, decl_2d, vs_2d_1, 0x1c },
    { -1, decl_2d, vs_2d_2, 0x1c },
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
