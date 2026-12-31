/* pc/shaders/vs_2d.h: the vertex shaders for flat drawing, chosen by 1000000n. */
static DWORD vs_2d_0[] = {
    VS_1_1, ASSEMBLER_MARK,
    MOV, D(R(0), xyzw), S(V(0), xyzw),
    MOV, D(OFOG, x), S(C(1), xyzw),
    MOV, D(OD(0), xyzw), S(V(1), xyzw),
    MOV, D(OT(0), xyzw), S(V(2), xyzw),
    MOV, D(OT(0), w), S(C(1), xyzw),
    MUL, D(R(1), xyz), S(R(0), xyzw), S(C(2), xyzw),
    RCP, D(R(2), xyzw), S(R(0), xyzw),
    MAD, D(R(2), xyz), S(R(1), xyzw), S(R(2), w), S(C(3), xyzw),
    MOV, D(OPOS, xyzw), S(R(2), xyzw),
    END
};
static DWORD vs_2d_1[] = {
    VS_1_1, ASSEMBLER_MARK,
    MOV, D(R(0), xyzw), S(V(0), xyzw),
    MOV, D(OFOG, x), S(C(1), xyzw),
    MOV, D(OD(0), xyzw), S(V(1), xyzw),
    MOV, D(OT(0), xyzw), S(V(2), xyzw),
    MOV, D(OT(0), w), S(C(1), xyzw),
    MOV, D(R(1), xyzw), S(C(94), xyzw),
    MAD, D(OPOS, xyzw), S(R(0), xyzw), S(R(1), xyzw), S(C(95), xyzw),
    END
};
static DWORD vs_2d_2[] = {
    VS_1_1, ASSEMBLER_MARK,
    MOV, D(R(0), xyz), S(V(0), xyz),
    MOV, D(R(0), w), S(C(1), w),
    MOV, D(OFOG, x), S(C(1), xyzw),
    MOV, D(OD(0), xyzw), S(V(1), xyzw),
    MOV, D(OT(0), xyzw), S(V(2), xyzw),
    MUL, D(R(1), xyz), S(R(0), xyzw), S(C(2), xyzw),
    RCP, D(R(2), x), S(R(0), w),
    MAD, D(R(3), xyz), S(R(1), xyzw), S(R(2), x), S(C(3), xyzw),
    MUL, D(R(3), xyz), S(R(3), xyz), S(V(0), w),
    MOV, D(R(3), w), S(V(0), w),
    MOV, D(OPOS, xyzw), S(R(3), xyzw),
    END
};
static DWORD vs_2d_3[] = {
    VS_1_1,
    MOV, D(R(0), xyzw), S(V(0), xyzw),
    MOV, D(OFOG, x), S(C(1), xyzw),
    MOV, D(OD(0), xyzw), S(V(1), xyzw),
    MOV, D(OT(0), xyzw), S(V(2), xyzw),
    MOV, D(OT(0), w), S(C(1), xyzw),
    MOV, D(R(1), xyzw), S(C(40), xyzw),
    MAD, D(OPOS, xyzw), S(R(0), xyzw), S(R(1), xyzw), S(C(41), xyzw),
    END
};

static VertexShader vs_2d[4] = {       /* 5d5928 */
    { -1, decl_2d, vs_2d_0, 0x1c },
    { -1, decl_2d, vs_2d_1, 0x1c },
    { -1, decl_2d, vs_2d_2, 0x1c },
    { -1, decl_2d, vs_2d_3, 0x1c },
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
