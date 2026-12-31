/* pc/shaders/vs_shadow.h (Xbox): the vertex shader for shadows, chosen by 4.......
   Written out from the program by a script, one line an instruction; how to read a line: xvs.h. */
static DWORD vs_shadow_code[] = {
    XVS(7),
    MOV(D(R(0), xyzw), S(V(0), xyzw)),
    DP4(D(OPOS, x), S(R(0), xyzw), S(C(6), xyzw)),
    DP4(D(OPOS, y), S(R(0), xyzw), S(C(7), xyzw)),
    DP4(D(OPOS, z), S(R(0), xyzw), S(C(8), xyzw)),
    DP4(D(OPOS, w), S(R(0), xyzw), S(C(9), xyzw)),
    MUL_RCC(D(OPOS, xyz), S(R(12), xyzw), S(C(3), xyzw), D(R(1), x), S(R(12), wwww)),
    LAST(MAD(D(OPOS, xyz), S(R(12), xyzw), S(R(1), xxxx), S(C(4), xyzw))),
};

static VertexShader vs_shadow = { -1, decl_shadow, vs_shadow_code, 0x10 };       /* 291374 */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
