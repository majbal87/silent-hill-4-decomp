/* The few things every file needs. And what to know before reading any of them:

   - This is the program of the PC version of Silent Hill 4 (Konami, 2004), written back as C from the finished program. Compiled with Konami's own
     compiler it gives the same bytes. Most names are the developers', known from a prototype for the PS2 ("the prototype"); comments, and the names
     listed in docs/our-names.tsv, are ours.
   - `// PC 0x...` above a function is its place in the program. A function without it was put into its callers by the compiler, is one with another
     function of the same bytes, or is not in the program.
   - `MATCH:` the bytes need this form, odd as it may look. `ORDER:` the name or place of a variable decides where it lies in memory. `STAND-IN`: the
     bytes are right, but what the developers wrote is not known. Reasons: docs/evidence.md, for STAND-IN
     docs/stand-ins.md.
   - `// PC-EDITED 0x...` instead of `// PC 0x...`: somebody changed this function in the finished program after Konami. The source is what Konami
     wrote, as far as that is known. What is different in the GOG build, which is the program sold today: docs/hand-edits.md, and mostly a
     comment there. HAND EDIT, where it stands, marks the line.
   - `// TIE`, `// FLAGS` and `// PCT` are for the checking tools.
   - `BUG (original):` a mistake of the developers'. It is in the game.
   - One unit of length is 5 mm, y points down, angles are radians, and the game runs at 30 frames a second.
   - "3LDK" is room 302, Henry's flat; "another world" is every stage but that and the tunnel that leads out of it.
   - Whoever changes a file checks it with `python3 -I tools/match.py <file>`: it still has to give the same bytes. Building and all else: README.md. */
#ifndef SH4_H
#define SH4_H
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
typedef unsigned __int64 u64; typedef __int64 s64;      /* the PS2's 64-bit `long` */
typedef struct { u64 d[2]; } u128;                      /* 16 bytes, the PS2's largest number */

/* The PC build does square roots with inline assembly: the matching code proves it. */
static __inline float sgSqrt(float f) { float r; __asm { fld f } __asm { fsqrt } __asm { fstp r } return r; }

/* ---------------------------------------------------------------- the PC developers' header for floating point
   Every C file of the game has its own copy of three numbers at the start of its variables, 555 times in the program: they stood in a header.
   Only the first is ever used: x - 0.49 is rounded to the nearest whole number. The other two belong to a function that nobody calls, so it is
   not in the program; its text here is ours: 1 / ln 2 is what one needs to calculate e to the power of x.
   The developers' C++ files did not include it, nor did some C files: those say NO_PC_FLOATS above their first #include. How many copies stand
   between the variables of two files shows it; where that leaves a choice between neighbors, the file says so. */
#if !defined(__cplusplus) && !defined(NO_PC_FLOATS)
static float ftoi_ofs = 0.49f;
static float float_one = 1.0f;
static float float_log2e = 1.44269504f;
static __inline int ftoi(float f) { int r; __asm { fld f } __asm { fsub ftoi_ofs } __asm { fistp r } return r; }

static __inline float floatExp(float f)
{
    float r;
    __asm { fld f } __asm { fmul float_log2e } __asm { fld st(0) } __asm { frndint } __asm { fsub st(1), st } __asm { fxch st(1) }
    __asm { f2xm1 } __asm { fadd float_one } __asm { fscale } __asm { fstp st(1) } __asm { fstp r }
    return r;
}
#else
int ftoi(float f);
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
