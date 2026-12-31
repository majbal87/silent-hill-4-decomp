/* pc/shaders/ps.h: the pixel shaders, in the order of the program. */
static DWORD ps_code0[] = {      /* 5d52a0 */
    PS_1_1, ASSEMBLER_MARK,
    TEX, D(T(0), xyzw),
    ADD, D(R(1), xyzw), S(T(0), xyzw), S(C(0), xyzw),
    MUL, D(T(1), xyzw), S(R(1), xyzw), S(C(1), xyzw),
    LRP, D(R(0), xyzw), S(C(2), xyzw), S(T(1), xyzw), S(R(1), xyzw),
    END
};
static DWORD ps_code3[] = {      /* 5d5310 */
    PS_1_1, ASSEMBLER_MARK,
    TEX, D(T(0), xyzw),
    TEX, D(T(1), xyzw),
    SUB, D(R(1), xyzw), S(T(0), xyzw), S(T(1), xyzw),
    MAD, D(R(0), xyzw) | SAT, S(R(1), xyzw), S(V(0), xyzw), S(V(0), w),
    MOV, D(R(0), w), S(T(0), w),
    END
};
static DWORD ps_code1[] = {      /* 5d5380 */
    PS_1_1, ASSEMBLER_MARK,
    DEF, D(C(0), xyzw), FLOAT_0_25, FLOAT_0_25, FLOAT_0_25, FLOAT_1,
    TEX, D(T(0), xyzw),
    TEX, D(T(1), xyzw),
    ADD, D(R(1), xyzw), S(T(0), xyzw), S(C(0), xyzw),
    SUB, D(R(1), xyzw), S(R(1), xyzw), S(T(1), xyzw),
    ADD, D(R(1), xyzw), S(R(1), xyzw), S(T(0), xyzw),
    SUB, D(R(1), xyzw), S(R(1), xyzw), S(C(0), xyzw),
    MOV, D(R(0), w), S(C(0), w),
    MUL, D(R(0), xyzw), S(R(1), xyzw), S(V(0), xyzw),
    END
};
static DWORD ps_code2[] = {      /* 5d5438 */
    PS_1_1, ASSEMBLER_MARK,
    DEF, D(C(0), xyzw), FLOAT_0_25, FLOAT_0_25, FLOAT_0_25, FLOAT_0_25,
    DEF, D(C(1), xyzw), FLOAT_0_25, FLOAT_0_25, FLOAT_0_25, FLOAT_0_25,
    DEF, D(C(2), xyzw), FLOAT_0_25, FLOAT_0_25, FLOAT_0_25, FLOAT_0_25,
    DEF, D(C(3), xyzw), FLOAT_0_25, FLOAT_0_25, FLOAT_0_25, FLOAT_0_25,
    TEX, D(T(0), xyzw),
    TEX, D(T(1), xyzw),
    TEX, D(T(2), xyzw),
    TEX, D(T(3), xyzw),
    MUL, D(R(1), xyzw), S(C(0), xyzw), S(T(0), xyzw),
    MAD, D(R(1), xyzw), S(C(1), xyzw), S(T(1), xyzw), S(R(1), xyzw),
    MAD, D(R(1), xyzw), S(C(2), xyzw), S(T(2), xyzw), S(R(1), xyzw),
    MAD, D(R(0), xyzw), S(C(3), xyzw), S(T(3), xyzw), S(R(1), xyzw),
    END
};
static DWORD ps_code4[] = {      /* 5d5538 */
    PS_1_1, ASSEMBLER_MARK,
    TEX, D(T(0), xyzw),
    MUL, D(R(0), xyzw), S(T(0), xyzw), S(V(0), xyzw),
    MOV, D(R(0), w), S(C(0), w),
    END
};
static DWORD ps_code5[] = {      /* 5d5590 */
    PS_1_1, ASSEMBLER_MARK,
    TEX, D(T(0), xyzw),
    MUL, D(R(0), xyzw), S(T(0), xyzw), S(V(0), xyzw),
    MUL, D(R(0), w), S(T(0), w), S(C(0), w),
    END
};
static DWORD ps_code6[] = {      /* 5d55e8 */
    PS_1_1, ASSEMBLER_MARK,
    TEX, D(T(0), xyzw),
    MAD, D(R(0), xyzw) | SAT, S(T(0), xyzw), S(V(0), xyzw), S(V(0), w),
    MOV, D(R(0), w), S(T(0), w),
    END
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
