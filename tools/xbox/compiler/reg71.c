/* reg71.c: what the reading copy of compiler 7.1 prints about its register allocator (make.py's list REG has the places; read with registers.py).
   It is tools/compiler/reglog.c with 7.1's addresses: allocator and records of C2.DLL 13.10.3077 are those of 7.0.
   @F  a function's allocation starts          @B  a block's weights were counted, with its instructions (@I) and operands (@O)
   @1 / @2  the values of that block: only mentioned, and alive in it; with the sum of its mentions there
   @L  a value is taken from the list          @R  the register chosen for it          @X  a value is set aside          @H  every value there is
   @N  the name of a value's variable */
typedef int (*sprintf_t)(char *, const char *, ...);
typedef int (*write_t)(int, const void *, unsigned);
#define SP (*(sprintf_t *)0x108660f0)
#define WR (*(write_t *)0x10866078)
#define B(p, o) (*(unsigned char *)((char *)(p) + (o)))
#define H(p, o) (*(unsigned short *)((char *)(p) + (o)))
#define I(p, o) (*(int *)((char *)(p) + (o)))
#define buf ((char *)0x10908000)
#define bl (*(int *)0x10908400)
#define heapref (*(unsigned *)0x1090840c)
static void flush(void) { if (bl) WR(2, buf, bl); bl = 0; }
static void out(const char *fmt, int a, int b, int c, int d, int e, int f, int g, int h)
{
    if (bl > 700) flush();
    bl += SP(buf + bl, fmt, a, b, c, d, e, f, g, h);
}
static int okptr(unsigned p) { return (p >= 0x1087f000 && p < 0x108b2000) || (p > heapref - 0x2000000 && p < heapref + 0x2000000 && !(p & 3)); }
static int okstr(const char *s)
{
    int i;
    if (!okptr((unsigned)s & ~3)) return 0;
    for (i = 0; i < 60; i++) { unsigned char c = s[i]; if (!c) return i > 0; if (c < 32 || c > 126) return 0; }
    return 1;
}
static int name(int *s) { return okptr((unsigned)s) && okstr((char *)s[1]) ? s[1] : (int)"-"; }
static void ops(int *o, int tag)
{
    for (; o; o = (int *)o[0]) {
        int kind = B(o, 8), ltk = -1, id = -1, cv = 0;
        if (kind == 1 && o[7]) {
            int *lt = (int *)I(o[7], 8);
            if (lt) { ltk = B(lt, 4); id = lt[7]; }
        }
        if (kind == 7) cv = o[6];
        out("@O %c k%d c%d lt%d id%d sub%d f%x v%d\n", tag, kind, H(o, 10) >> 12, ltk, id, B(o, 0x14) & 0xf, B(o, 0x15), cv);
    }
}
void logger(int tag, int *r)
{
    if (tag == 0) {
        int *f = *(int **)0x108a9128;
        heapref = (unsigned)f; out("@F %s\n", name((int *)f[0]), 0, 0, 0, 0, 0, 0, 0);
    } else if (tag == 1) {
        int *lt = (int *)r[7];                  /* eax */
        int *sym = (int *)lt[0];
        int sk = sym ? B(sym, 4) : -1, cv = 0;
        int *av = (int *)lt[8];
        if (sk == 13 && I(sym, 0x28) && B(I(sym, 0x28), 8) == 7) cv = I(I(sym, 0x28), 0x18);
        out("@L id%d prio%d key%u w%d refs%d f5=%x f6=%x ", lt[7], lt[3], lt[17], lt[16], lt[9], B(lt, 5), B(lt, 6), 0);
        out("sym%x sk%d cv%d av%x b%x-%x\n", (int)sym, sk, cv, (av && av[0]) ? I(av[0], 8) : 0, lt[10], lt[11], 0, 0);
        out("@N id%d %s\n", lt[7], name(sym), 0, 0, 0, 0, 0, 0);
    } else if (tag == 2) {
        int *lt = (int *)r[2];                  /* ebp */
        out("@R id%d reg%d\n", lt[7], (lt[4] - 0x108a97a4) / 0x60, 0, 0, 0, 0, 0, 0);
    } else if (tag == 3) {
        int *fr = (int *)(r[3] + 4);
        int *blk = (int *)fr[8], *ins, *lt;
        out("@B %x cls%d N%d W%d d%d\n", (int)blk, fr[17], r[7], fr[9], B(blk, 0xa6), 0, 0, 0);
        for (ins = (int *)blk[7]; ins != (int *)blk[8]; ins = (int *)ins[0]) {
            if (!(B(ins, 9) & 1)) continue;
            out("@I %x op%x\n", (int)ins, ins[1], 0, 0, 0, 0, 0, 0);
            ops((int *)ins[10], 's');
            ops((int *)ins[11], 'd');
        }
        for (lt = (int *)r[4]; lt; lt = (int *)lt[5]) out("@1 id%d s%d f6=%x m%x prio%d\n", lt[7], lt[6], B(lt, 6), lt[4], lt[3], 0, 0, 0);
        for (lt = (int *)r[1]; lt; lt = (int *)lt[5]) out("@2 id%d s%d f6=%x prio%d\n", lt[7], lt[6], B(lt, 6), lt[3], 0, 0, 0, 0);
    } else if (tag == 4) {
        int i, *p = (int *)0x10880680, *lt = *(int **)(r[3] + 4 + 0x20);
        out("@W id%d av%x", lt[7], (lt[8] && I(lt[8], 0)) ? I(I(lt[8], 0), 8) : 0, 0, 0, 0, 0, 0, 0);
        for (i = 0; i < 75; i++) if (p[i]) out(" %d:%d", i, p[i], 0, 0, 0, 0, 0, 0);
        out("\n", 0, 0, 0, 0, 0, 0, 0, 0);
    } else if (tag == 5) {
        out("@w likes id%d reg%d by%d\n", I(r[0], 0x1c), r[7], r[6], 0, 0, 0, 0, 0);
    } else if (tag == 6) {
        out("@w only id%d reg%d by%d\n", I(r[0], 0x1c), r[1], r[7] * 100, 0, 0, 0, 0, 0);
    } else if (tag == 7) {
        out("@w own reg%d by%d\n", r[6], r[5], 0, 0, 0, 0, 0, 0);
    } else if (tag == 0x200) {                  /* every lifetime there is when the priority list is made */
        int h, *lt, **tab = (int **)0x108807b8;
        for (h = 0; h < 1024; h++)
            for (lt = tab[h]; lt; lt = (int *)lt[12])
                out("@H id%d c%d refs%d w%d key%d prio%d sk%d av%x\n", lt[7], I(0x10869140, 4 * (H(lt[0], 0x10) >> 12)), lt[9], lt[16], lt[17], lt[3], B(lt[0], 4),
                    (lt[8] && I(lt[8], 0)) ? I(I(lt[8], 0), 8) : 0);
    } else {                                    /* a call that sets a lifetime aside: tag = 0x100 + 0x10 * (which stack argument) + site */
        int *lt = *(int **)(r[3] + 4 * ((tag >> 4) & 0xf));
        out("@X site%d id%d refs%d w%d f5=%x\n", tag & 0xf, lt[7], lt[9], lt[16], B(lt, 5), 0, 0, 0);
    }
    flush();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
