/* The few things every file needs. And what to know before reading any of them:

   - This is the program of the Xbox version of Silent Hill 4 (Konami; the American disc, built June 29, 2004), written back as C and C++
     from the finished program. It is built with Microsoft C 13.10.3077 (Visual C++ 7.1). It began as a copy of the PC source (src, include), its
     sibling, which is finished; xbox/README.md says how far this one is. Most names are the developers', known from a prototype for the PS2
     ("the prototype"). Ours are the comments, and the names in two lists: docs/our-names.tsv for what the PC source has too, and
     tools/xbox/our-names.tsv for what only the Xbox's has. Where a comment here points to the first, look into both.
   - `// XBOX 0x... PC 0x...` above a function: its place in the Xbox program, then the sibling's in the PC program. `XBOX 0x...` alone: only the
     Xbox has it. `guess`: the place came from the order of the functions alone. `XBOX none`: no place is known, and it is not compared. A
     function without such a line was put into its callers by the compiler, is one with another function of the same bytes, or is not in the
     program. `XBOX-OPEN` would mark a function that does not give the program's bytes; today there is none.
   - An address in a comment is the Xbox program's, unless PC stands with it.
   - `MATCH:` the bytes need this form, odd as it may look. `ORDER:` the name or place of a variable decides where it lies in memory. `STAND-IN`: the
     bytes are right, but what the developers wrote is not known. docs/xbox/forms-for-the-bytes.md sorts and counts these places. Notes
     that cite docs/evidence.md or docs/stand-ins.md were taken over from the PC source, and what those pages say is about the PC program; the
     pages about the Xbox are in docs/xbox.
   - `PC-EDITED`: the PC function at that address was changed in the finished program after Konami (docs/hand-edits.md). It says nothing about the
     Xbox.
   - `// TIE`, `// FLAGS` and `// PCT` are for the checking tools.
   - `BUG (original):` a mistake of the developers'. It is in the game.
   - One unit of length is 5 mm, y points down, angles are radians, and the game runs at 30 frames a second.
   - "3LDK" is room 302, Henry's flat; "another world" is every stage but that and the tunnel that leads out of it.
   - Whoever changes a file checks it with `python3 -I tools/xbox/match.py <file>`: it still has to give the same bytes. The run without file names
     decides. All else: xbox/README.md. */
#ifndef SH4_H
#define SH4_H
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
typedef unsigned __int64 u64; typedef __int64 s64;      /* the PS2's 64-bit `long` */
typedef struct { u64 d[2]; } u128;                      /* 16 bytes, the PS2's largest number */

/* The square root is inline assembly. MATCH: with the C library's sqrt 114 functions differ. */
static __inline float sgSqrt(float f) { float r; __asm { fld f } __asm { fsqrt } __asm { fstp r } return r; }

/* ---------------------------------------------------------------- the developers' header for floating point
   Most C files of the game have their own copy of three numbers at the start of their variables, 423 times in the Xbox program: they stood in a
   header. (The PC program has them 555 times: about a hundred files that have them there have none here.)
   Only the first is ever used: x - 0.49 is rounded to the nearest whole number. The other two belong to a function that nobody calls, so it is
   not in the program; its text here is ours: 1 / ln 2 is what one needs to calculate e to the power of x.
   The developers' C++ files did not include it, nor did some C files: those say NO_PC_FLOATS above their first #include. How many copies stand
   between the variables of two files shows it; where that leaves a choice between neighbors, the file says so. tools/xbox/make_blocks.py lays
   every file's variables against the program and shows where the count does not fit. */
#if !defined(__cplusplus) && !defined(NO_PC_FLOATS)
#ifdef PC_FLOATS_LATER
/* The numbers do not always stand at the start of a file's variables: in a few files
   the tables of another header (camera_funcs.h) stand in front of them, so the developers' header came behind that one there. Such a file says
   PC_FLOATS_LATER above its first #include and PC_FLOATS_HERE at the place where the numbers stand; up to there they are only announced.
   (The compiler lays a static with a value down where its value is given: tried.) */
static float ftoi_ofs, float_one, float_log2e;
#define PC_FLOATS_HERE static float ftoi_ofs = 0.49f; static float float_one = 1.0f; static float float_log2e = 1.44269504f;
#else
static float ftoi_ofs = 0.49f;
static float float_one = 1.0f;
static float float_log2e = 1.44269504f;
#endif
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
