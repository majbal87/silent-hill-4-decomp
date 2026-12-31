/* XBOX only (file and names ours): 176 bytes that the Xbox program has twice, at 0x2a3098 and at 0x2a3168, each time behind a set of the three
   numbers of sh4.h (0x2a3088, 0x2a3158), between the variables of sg_svrender_vd_vu1.c and those of TErender/3d.c. The PC program does not have
   them, and no instruction of the Xbox program points at them (tools/xbox/refs.py). Twice the same bytes in two files that are not known means
   a static table of a header that both included; this header stands in for it.
   What the numbers are is not known. As they read: five rows of a number 0 to 2, -1.0 or 1.0 and a bit pattern; five zeros; five rows of four
   numbers that are -1.0, 0.0 or 1.0; two zeros; two words. That they divide like this is our reading: only the bytes are the program's. */
static struct {
    struct { int n; float sign; u32 bits; } row[5];     /* 00 */
    int zero_3c[5];                                     /* 3c */
    float vec[5][4];                                    /* 50 */
    int zero_a0[2];                                     /* a0 */
    u32 word_a8[2];                                     /* a8 */
} sv_lost_tables = {
    { { 2, -1.0f, 0x820 }, { 1, -1.0f, 0x208 }, { 1, 1.0f, 0x104 }, { 0, -1.0f, 0x82 }, { 0, 1.0f, 0x41 } },
    { 0 },
    { { -1.0f, 1.0f, -1.0f, 0.0f }, { 0.0f, 1.0f, 1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, -1.0f }, { 0.0f, 1.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f, 0.0f } },
    { 0 },
    { 0x80000008, 0x800000f8 },
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
