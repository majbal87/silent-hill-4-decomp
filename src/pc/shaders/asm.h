/* pc/shaders/asm.h: the machine code of Direct3D 8's shaders, version 1.1, written so that it can be read. One line is one
   instruction: its name, where the result goes and what it is made of, in the order of Microsoft's assembler. `mad r2.xyz, r10.x, c18, r2` is
       MAD, D(R(2), xyz), S(R(10), x), S(C(18), xyzw), S(R(2), xyzw),
   The developers will have had the shaders as text and Microsoft's assembler ("D3DX8 Shader Assembler Version 0.91", as it left it in each)
   turned them into tables of numbers; that text is lost, so register numbers have no names here. What the constants hold is said where they
   are set: shaderSetScreen in d3d_vshader.c, sg_emrender_vu1.c, model3_vu1.c. */
#ifndef SHADER_ASM_H
#define SHADER_ASM_H

#define VS_1_1 0xfffe0101
#define PS_1_1 0xffff0101
#define END    0x0000ffff
#define ASSEMBLER_MARK 0x0009fffe, 0x58443344, 0x68532038, 0x72656461, 0x73734120, 0x6c626d65, 0x56207265, 0x69737265, 0x30206e6f, 0x0031392e

/* instructions */
#define MOV  0x01
#define ADD  0x02
#define SUB  0x03
#define MAD  0x04
#define MUL  0x05
#define RCP  0x06
#define RSQ  0x07
#define DP3  0x08
#define DP4  0x09
#define MIN  0x0a
#define MAX  0x0b
#define LRP  0x12
#define M4X4 0x14
#define M4X3 0x15
#define M3X3 0x17
#define TEX  0x42
#define DEF  0x51

/* registers */
#define R(n)    (0x80000000 | (n))      /* for results in between */
#define V(n)    (0x90000000 | (n))      /* what a vertex consists of; in a pixel shader its two colors */
#define C(n)    (0xa0000000 | (n))      /* constants */
#define C_A0(n) (0xa0002000 | (n))      /* constant n + a0.x: a bone's matrix */
#define A0      0xb0000000
#define T(n)    (0xb0000000 | (n))      /* pixel shaders: textures */
#define OPOS    0xc0000000              /* results of a vertex shader: place, fog, */
#define OFOG    0xc0000001
#define OD(n)   (0xd0000000 | (n))      /* colors, */
#define OT(n)   (0xe0000000 | (n))      /* places in the textures */

/* D: the parts of a register that are written. S: the parts that are read; the last one named is repeated */
#define D(reg, parts) (reg | WRITE_##parts)
#define S(reg, parts) (reg | READ_##parts)
#define NEG 0x01000000                  /* minus */
#define SAT 0x00100000                  /* held between 0 and 1 */
#define WRITE_x    0x10000
#define WRITE_y    0x20000
#define WRITE_xy   0x30000
#define WRITE_z    0x40000
#define WRITE_xyz  0x70000
#define WRITE_w    0x80000
#define WRITE_xyzw 0xf0000
#define READ_x     0x000000
#define READ_y     0x550000
#define READ_z     0xaa0000
#define READ_w     0xff0000
#define READ_xy    0x540000
#define READ_xyz   0xa40000
#define READ_xyzw  0xe40000

#define FLOAT_0_25 0x3e800000
#define FLOAT_1    0x3f800000
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
