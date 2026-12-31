/* inllog.c: injected into a scratch copy of C2.DLL (make.py). Prints what the inliner (P2\inline.c) decides:
   @E caller threshold budget size     the inliner starts on a function (FUN_1076fc15): budget = what may still be added
   @N caller callee size flags threshold level budget total     one call is weighed (FUN_107715e6) */
typedef int (*sprintf_t)(char *, const char *, ...);
typedef int (*write_t)(int, const void *, unsigned);
#define SP (*(sprintf_t *)0x1084c160)
#define WR (*(write_t *)0x1084c0e8)
#define B(p, o) (*(unsigned char *)((char *)(p) + (o)))
#define H(p, o) (*(unsigned short *)((char *)(p) + (o)))
#define I(p, o) (*(int *)((char *)(p) + (o)))
static void out(const char *fmt, int a, int b, int c, int d, int e, int f, int g, int h)
{
    char buf[300];
    int n = SP(buf, fmt, a, b, c, d, e, f, g, h);
    WR(2, buf, n);
}
void logger(int tag, int *r)
{
    int *st = (int *)r[3];
    if (tag == 1) {
        int *site = (int *)r[0], *call = (int *)site[1], *op = (int *)call[10];
        int *callee = B(op, 8) == 4 ? (int *)op[6] : *(int **)I(op[6], 8);
        int *caller = *(int **)r[4];
        out("@N %s %s size%d flags%x thr%d lvl%d budget%d total%d\n", I(caller, 4), I(callee, 4), H(callee, 0x68), I(callee, 100), st[1], st[2], st[3], *(int *)0x1087075c);
    } else if (tag == 4) {                      /* the cost of putting an unmarked function inline, as it is compared with the limit + 5 */
        out("@T %s cost%d adjusted%d callers%d size%d limit%d\n", I(r[0], 4), r[1], r[5], r[4], r[2], *(int *)0x1086f5a8, 0, 0);
    } else if (tag == 5) {                      /* too dear for that: the cost weighed against how often the call's block runs */
        out("@W weighed%d limit%d cost%d often%u:%u\n", r[7], *(int *)0x1086f5a4, r[1], r[4], r[2], 0, 0, 0);
    } else if (tag == 6) {                      /* cheap enough; last question: is it a call without effects that is better left a call? */
        int *sum = (int *)r[0], *site = (int *)st[1], *call = (int *)site[1], *op = (int *)call[10];
        int *callee = B(op, 8) == 4 ? (int *)op[6] : *(int **)I(op[6], 8);
        out("@P %s result%d site18=%x sum4c=%x sumc=%x b6=%x f37=%x call3b=%x opt%d\n", I(callee, 4), call[11] != 0, site[6], B(sum, 0x4c), sum[3], B(callee, 0xb6), I(callee, 0x37), B(call, 0x3b));
        out("@P   opt91c=%d\n", *(int *)0x1086c91c, 0, 0, 0, 0, 0, 0, 0);
    } else if (tag == 3) {
        int *cd = (int *)r[7], *caller = (int *)st[1], *site = (int *)st[2];
        out("@C %s in %s: callee84=%x caller84=%x site18=%x p7=%d sym100=%x\n", I(cd[0], 4), I(caller[0], 4), cd[0x21], caller[0x21], site[6], st[7], I(cd[0], 100), 0);
    } else {
        int *caller = *(int **)r[6];
        out("@E %s thr%d budget%d size%d\n", I(caller, 4), r[5], st[1], H(caller, 0x68), 0, 0, 0, 0);
    }
}
__asm__(
#define SITE(name, tag, target) ".globl " #name "\n" #name ":\n  pushal\n  pushl %esp\n  pushl $" #tag "\n  call logger\n  addl $8, %esp\n  popal\n  pushl $" #target "\n  ret\n"
    SITE(stubN, 1, 0x107715e6)
    SITE(stubE, 2, 0x1076fc15)
    SITE(stubC, 3, 0x10773c48)
    SITE(stubP, 6, 0x10773f1b)
    ".globl stubW\nstubW:\n  pushal\n  pushl %esp\n  pushl $5\n  call logger\n  addl $8, %esp\n  popal\n  cmpl 0x1086f5a4, %eax\n  ret\n"
    ".globl stubT\nstubT:\n  pushal\n  pushl %esp\n  pushl $4\n  call logger\n  addl $8, %esp\n  popal\n  movl 0x1086f5a8, %eax\n  ret\n"
);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
