/* pc/shaders/xvs.h (Xbox): the machine code of the Xbox's vertex shaders, written so that it can be read. One line is one instruction: its
   name, where the result goes and what it is made of. `MAD(D(R(2), xyz), S(R(1), xyzw), S(R(2), wwww), S(C(3), xyzw))` is
       r2.xyz = r1 * r2.w + c3

   A shader is a word with the mark 0x2078 and the number of instructions, then four words for each instruction, the first always 0. The
   other three hold the fields below; the last instruction has the lowest bit of its last word set. The layout is the graphics chip's own
   and is public (docs/xbox/drawing.md, section 5, with its sources); every one of the program's 9,850 instructions was
   written out by a script and comes out of these macros with the program's words again (the judge compares them: they are d3d_vshader.c's
   data).
   The developers will have had the shaders as text, and Microsoft's assembler turned them into these tables; that text is lost, so the
   registers have no names here. What the constants hold is said where they are set: shaderSetScreen in d3d_vshader.c and the drawing code
   of rooms and models.
   The names of the instructions and registers are the usual ones of vertex shader assembly; the macros themselves are ours. */
#ifndef SHADER_XVS_H
#define SHADER_XVS_H

#define XVS(n_instructions) (0x2078 | ((n_instructions) << 16))

/* ---------------------------------------------------------------- registers
   An instruction has one field for the number of a constant and one for the number of a vertex input: two operands of one instruction
   cannot name two different constants or two different inputs. */
#define R(n)    (0x10000000 | ((n) << 24))      /* for results in between. The shaders read r12 right after they have written OPOS, as if it
                                                   were that result (flat drawing: vs_2d.h) */
#define V(n)    (0x20000000 | ((n) << 8))       /* v0 to v15: what a vertex consists of (the declarations in d3d_vshader.c) */
#define C(n)    (0x30000000 | ((n) << 12))      /* the constants, numbered as D3DDevice_SetVertexShaderConstant1 numbers them */
#define CA(n)   (C(n) | 0x00100000)             /* constant n + a0.x: a bone's matrix */
#define XVS_OUT(n) (0x40000000 | ((n) << 8))
#define OPOS    XVS_OUT(0)                      /* results: the place on the screen, */
#define OD0     XVS_OUT(3)                      /* the color, */
#define OFOG    XVS_OUT(5)                      /* the fog, */
#define OT0     XVS_OUT(9)                      /* the places in the first and the second texture */
#define OT1     XVS_OUT(10)

/* which of a source's four numbers go where: two bits for each of x, y, z, w */
#define SW_xyzw 0x1b
#define SW_xxxx 0x00
#define SW_yyyy 0x55
#define SW_zzzz 0xaa
#define SW_wwww 0xff
#define SW_xyyy 0x15
#define SW_xyzz 0x1a
/* which of the result's four numbers are written: x 8, y 4, z 2, w 1 */
#define MK_x 8
#define MK_y 4
#define MK_z 2
#define MK_w 1
#define MK_xy 12
#define MK_xz 10
#define MK_xw 9
#define MK_yz 6
#define MK_yw 5
#define MK_zw 3
#define MK_xyz 14
#define MK_xyw 13
#define MK_xzw 11
#define MK_yzw 7
#define MK_xyzw 15

#define S(reg, swizzle)  ((reg) | SW_##swizzle)                 /* a source */
#define SN(reg, swizzle) ((reg) | SW_##swizzle | 0x80000000)    /* a source with its sign turned */
#define D(reg, mask)     ((reg) | MK_##mask)                    /* where the result goes */

/* ---------------------------------------------------------------- how an instruction is packed
   Word 1: 25-27 the second operation, 21-24 the first, 13-20 the constant's number, 9-12 the input's, 8 source A's sign, 0-7 its swizzle.
   Word 2: 28-31 A's r, 26-27 A's kind (1 r, 2 v, 3 c), 25 B's sign, 17-24 its swizzle, 13-16 its r, 11-12 its kind, 10 C's sign, 2-9 its
           swizzle, 0-1 the upper half of C's r.
   Word 3: 30-31 the lower half of C's r, 28-29 C's kind, 24-27 what the first operation writes of an r, 20-23 that r, 16-19 what the second
           operation writes of it, 12-15 what is written of a result register, 11 always 1 here (0: a constant is written), 3-10 the result
           register, 2 the result register takes the second operation, 1 the constant is n + a0.x, 0 the last instruction.
   A source that an instruction does not use is v0 with xyzw; an r that is not written is 7, a result register that is not written 255. */
#define XVS_KIND(p) (((p) >> 28) & 3)
#define XVS_REG(p)  (((p) >> 24) & 15)
#define XVS_NEG(p)  (((p) >> 31) & 1)
#define XVS_SWZ(p)  ((p) & 255)
#define XVS_CI(p)   (((p) >> 12) & 255)
#define XVS_VI(p)   (((p) >> 8) & 15)
#define XVS_A0(p)   (((p) >> 20) & 1)
#define XVS_NONE    S(V(0), xyzw)
#define XVS_INS(mac, ilu, a, b, c, dest) \
    0, \
    ((ilu) << 25) | ((mac) << 21) | ((XVS_CI(a) | XVS_CI(b) | XVS_CI(c)) << 13) | ((XVS_VI(a) | XVS_VI(b) | XVS_VI(c)) << 9) | (XVS_NEG(a) << 8) | XVS_SWZ(a), \
    (XVS_REG(a) << 28) | (XVS_KIND(a) << 26) | (XVS_NEG(b) << 25) | (XVS_SWZ(b) << 17) | (XVS_REG(b) << 13) | (XVS_KIND(b) << 11) | (XVS_NEG(c) << 10) | \
        (XVS_SWZ(c) << 2) | (XVS_REG(c) >> 2), \
    (((XVS_REG(c) & 3) << 30) | (XVS_KIND(c) << 28) | (dest) | ((XVS_A0(a) | XVS_A0(b) | XVS_A0(c)) << 1))

#define XVS_DMASK(d) ((d) & 15)
#define XVS_DOUT(d)  (((d) >> 30) & 1)
#define XVS_DADDR(d) (((d) >> 8) & 255)
#define XVS_DEST_NONE ((7 << 20) | (1 << 11) | (255 << 3))
#define XVS_DEST_MAC(d) \
    (XVS_DOUT(d) ? (7 << 20) | (XVS_DMASK(d) << 12) | (1 << 11) | (XVS_DADDR(d) << 3) : (XVS_DMASK(d) << 24) | (XVS_REG(d) << 20) | (1 << 11) | (255 << 3))
#define XVS_DEST_ILU(d) ((XVS_DMASK(d) << 16) | (XVS_REG(d) << 20) | (1 << 11) | (255 << 3))

/* ---------------------------------------------------------------- the instructions the game's shaders have */
#define MOV(d, a)       XVS_INS(1, 0, a, XVS_NONE, XVS_NONE, XVS_DEST_MAC(d))   /* d = a */
#define MUL(d, a, b)    XVS_INS(2, 0, a, b, XVS_NONE, XVS_DEST_MAC(d))          /* d = a * b */
#define ADD(d, a, c)    XVS_INS(3, 0, a, XVS_NONE, c, XVS_DEST_MAC(d))          /* d = a + c */
#define MAD(d, a, b, c) XVS_INS(4, 0, a, b, c, XVS_DEST_MAC(d))                 /* d = a * b + c */
#define DP3(d, a, b)    XVS_INS(5, 0, a, b, XVS_NONE, XVS_DEST_MAC(d))          /* d = the dot product of the first three numbers */
#define DP4(d, a, b)    XVS_INS(7, 0, a, b, XVS_NONE, XVS_DEST_MAC(d))          /* d = the dot product of all four */
#define MIN(d, a, b)    XVS_INS(9, 0, a, b, XVS_NONE, XVS_DEST_MAC(d))
#define MAX(d, a, b)    XVS_INS(10, 0, a, b, XVS_NONE, XVS_DEST_MAC(d))
#define ARL(a)          XVS_INS(13, 0, a, XVS_NONE, XVS_NONE, XVS_DEST_NONE)    /* a0.x = a, as a whole number */
#define RCP(d, c)       XVS_INS(0, 2, XVS_NONE, XVS_NONE, c, XVS_DEST_ILU(d))   /* d = 1 / c */
#define RSQ(d, c)       XVS_INS(0, 4, XVS_NONE, XVS_NONE, c, XVS_DEST_ILU(d))   /* d = 1 / the square root of c */
/* two operations in one instruction: d = a * b for a result register, and d2 (always r1) = 1 / c (the chip's operation "RCC"; how it
   differs from RCP is not shown by the game) */
#define MUL_RCC(d, a, b, d2, c) \
    XVS_INS(2, 3, a, b, c, (XVS_DMASK(d2) << 16) | (XVS_REG(d2) << 20) | (XVS_DMASK(d) << 12) | (1 << 11) | (XVS_DADDR(d) << 3))
#define LAST(instruction) instruction | 1       /* marks the shader's last instruction: the bit goes into its last word */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
