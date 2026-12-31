/* pc/shaders/vs_shadow.h: the vertex shader for the shadows' shapes, chosen by 4....... */
static DWORD vs_shadow_code[] = {
    VS_1_1, ASSEMBLER_MARK,
    M4X4, D(OPOS, xyzw), S(V(0), xyzw), S(C(5), xyzw),
    MOV, D(OD(0), xyzw), S(C(9), xyzw),
    END
};

static VertexShader vs_shadow = { -1, decl_shadow, vs_shadow_code, 0x10 };      /* 5ff22c */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
