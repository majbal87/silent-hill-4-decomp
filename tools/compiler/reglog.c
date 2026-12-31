/* reglog.c: injected into a scratch copy of C2.DLL (make.py). Prints what the register allocator (P2\color.c) works with:
   @F            a function's allocation starts (FUN_1072311b)
   @B ...        a block's weights were counted (end of the block loop in FUN_10725e1e), with its instructions (@I) and operands (@O)
   @1 / @2       the lifetimes of that block: referenced-only list and live list, with the sum of reference weights of this block
   @L ...        a lifetime is taken from the priority list (allocation order)
   @R id reg     the register chosen for it */
typedef int (*sprintf_t)(char *, const char *, ...);
typedef int (*write_t)(int, const void *, unsigned);
#define SP (*(sprintf_t *)0x1084c160)
#define WR (*(write_t *)0x1084c0e8)
#define B(p, o) (*(unsigned char *)((char *)(p) + (o)))
#define H(p, o) (*(unsigned short *)((char *)(p) + (o)))
#define I(p, o) (*(int *)((char *)(p) + (o)))

static void out(const char *fmt, int a, int b, int c, int d, int e, int f, int g, int h)
{
    char buf[200];
    int n = SP(buf, fmt, a, b, c, d, e, f, g, h);
    WR(2, buf, n);
}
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
        out("@F\n", 0, 0, 0, 0, 0, 0, 0, 0);
    } else if (tag == 1) {
        int *lt = (int *)r[7];                  /* eax */
        int *sym = (int *)lt[0];
        int sk = sym ? B(sym, 4) : -1, cv = 0;
        int *av = (int *)lt[8];
        if (sk == 13 && I(sym, 0x28) && B(I(sym, 0x28), 8) == 7) cv = I(I(sym, 0x28), 0x18);
        out("@L id%d prio%d key%u w%d refs%d f5=%x f6=%x ", lt[7], lt[3], lt[17], lt[16], lt[9], B(lt, 5), B(lt, 6), 0);
        out("sym%x sk%d cv%d av%x b%x-%x\n", (int)sym, sk, cv, (av && av[0]) ? I(av[0], 8) : 0, lt[10], lt[11], 0, 0);
    } else if (tag == 2) {
        int *lt = (int *)r[2];                  /* ebp */
        out("@R id%d reg%d\n", lt[7], (lt[4] - 0x10865dac) / 0x60, 0, 0, 0, 0, 0, 0);
    } else if (tag == 3) {
        int *fr = (int *)(r[3] + 4);
        int *blk = (int *)fr[8], *ins, *lt;
        out("@B %x cls%d N%d W%d d%d\n", (int)blk, fr[17], r[7], r[2], B(blk, 0xa6), 0, 0, 0);
        for (ins = (int *)blk[7]; ins != (int *)blk[8]; ins = (int *)ins[0]) {
            if (!(B(ins, 9) & 1)) continue;
            out("@I %x op%x\n", (int)ins, ins[1], 0, 0, 0, 0, 0, 0);
            ops((int *)ins[10], 's');
            ops((int *)ins[11], 'd');
        }
        for (lt = (int *)r[4]; lt; lt = (int *)lt[5]) out("@1 id%d s%d f6=%x m%x prio%d\n", lt[7], lt[6], B(lt, 6), lt[4], lt[3], 0, 0, 0);
        for (lt = (int *)r[1]; lt; lt = (int *)lt[5]) out("@2 id%d s%d f6=%x prio%d\n", lt[7], lt[6], B(lt, 6), lt[3], 0, 0, 0, 0);
    } else if (tag == 0x200) {                  /* every lifetime there is when the priority list is made */
        int h, *lt, **tab = (int **)0x1086e3c4;
        for (h = 0; h < 1024; h++)
            for (lt = tab[h]; lt; lt = (int *)lt[12])
                out("@H id%d c%d refs%d w%d key%d prio%d sk%d av%x\n", lt[7], I(0x108530e0, 4 * (H(lt[0], 0x10) >> 12)), lt[9], lt[16], lt[17], lt[3], B(lt[0], 4),
                    (lt[8] && I(lt[8], 0)) ? I(I(lt[8], 0), 8) : 0);
    } else {                                    /* a call that sets a lifetime aside: tag = 0x100 + 0x10 * (which stack argument) + site */
        int *lt = *(int **)(r[3] + 4 * ((tag >> 4) & 0xf));
        out("@X site%d id%d refs%d w%d f5=%x\n", tag & 0xf, lt[7], lt[9], lt[16], B(lt, 5), 0, 0, 0);
    }
}
__asm__(
    ".globl stubF\nstubF:\n"
    "  pushal\n  pushl %esp\n  pushl $0\n  call logger\n  addl $8, %esp\n  popal\n"
    "  subl $0xc, %esp\n  pushl %ebx\n  pushl %ebp\n  jmp *0x14(%esp)\n"
    ".globl stubA\nstubA:\n"
    "  movl %eax, %ebp\n  pushal\n  pushl %esp\n  pushl $1\n  call logger\n  addl $8, %esp\n  popal\n"
    "  movl 0x14(%eax), %eax\n  ret\n"
    ".globl stubB\nstubB:\n"
    "  movl 0x28(%esp), %edx\n  pushal\n  pushl %esp\n  pushl $2\n  call logger\n  addl $8, %esp\n  popal\n"
    "  xchgl %edi, (%esp)\n  jmp *%edi\n"
    ".globl stubC\nstubC:\n"
    "  movl 0x28(%esp), %ebp\n  pushal\n  pushl %esp\n  pushl $3\n  call logger\n  addl $8, %esp\n  popal\n"
    "  imull %ebp, %eax\n  ret\n"
#define SITE(name, tag, target) ".globl " #name "\n" #name ":\n  pushal\n  pushl %esp\n  pushl $" #tag "\n  call logger\n  addl $8, %esp\n  popal\n  pushl $" #target "\n  ret\n"
    SITE(stubX1, 0x111, 0x1074f745)             /* no register is free for it at the start (FUN_1072550c) */
    SITE(stubX2, 0x122, 0x1072a0f7)             /* fewer than two references (FUN_10726e87) */
    SITE(stubX3, 0x113, 0x10726fca)             /* exactly two references (FUN_10726e87) */
    SITE(stubX4, 0x114, 0x1074f745)
    SITE(stubX5, 0x115, 0x1074f745)
    SITE(stubH, 0x200, 0x1072550c)
);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
