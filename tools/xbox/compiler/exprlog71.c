/* exprlog71.c: every distinct expression that compiler 7.1 enters in its table (0x1076151e in C2.DLL 13.10.3077, 7.0's 0x10706dfe), with its number; read with exprs.py */
typedef int (*sprintf_t)(char *, const char *, ...);
typedef int (*write_t)(int, const void *, unsigned);
#define SP (*(sprintf_t *)0x108660f0)
#define WR (*(write_t *)0x10866078)
#define B(p, o) (*(unsigned char *)((char *)(p) + (o)))
#define H(p, o) (*(unsigned short *)((char *)(p) + (o)))
#define I(p, o) (*(int *)((char *)(p) + (o)))
#define buf ((char *)0x10908000)
#define bl (*(int *)0x10908400)
#define lastf (*(int **)0x10908408)
#define heapref (*(unsigned *)0x1090840c)
static void flush(void) { if (bl) WR(2, buf, bl); bl = 0; }
static void out(const char *fmt, int a, int b, int c, int d)
{
    if (bl > 400) flush();
    bl += SP(buf + bl, fmt, a, b, c, d);
}
static int okptr(unsigned p) { return (p >= 0x1087f000 && p < 0x108b2000) || (p > heapref - 0x4000000 && p < heapref + 0x4000000 && !(p & 3)); }
static int okstr(const char *s)
{
    int i;
    if (!okptr((unsigned)s & ~3)) return 0;
    for (i = 0; i < 60; i++) { unsigned char c = s[i]; if (!c) return i > 0; if (c < 32 || c > 126) return 0; }
    return 1;
}
static void opd(int *o)
{
    int k = B(o, 8);
    if (k >= 1 && k <= 4) {
        int *s = (int *)o[6];
        out(k == 3 || k == 4 ? " &" : " ", 0, 0, 0, 0);
        if (okptr((unsigned)s) && okptr(s[0]) && okstr((char *)I(s[0], 4))) out("%s", I(s[0], 4), 0, 0, 0); else out("t", 0, 0, 0, 0);
        if (okptr((unsigned)s)) out("{%x}", s[7], 0, 0, 0);
    } else if (k == 7) out(" #%x", o[6], 0, 0, 0);
    else if (k == 5 || k == 6) {
        out(" [", 0, 0, 0, 0); if (o[13]) opd((int *)o[13]);
        if (o[14]) { out(" i", 0, 0, 0, 0); opd((int *)o[14]); }
        out(" +%d]", o[12], 0, 0, 0);
    } else if (k == 9) out(" const", 0, 0, 0, 0);
    else out(" k%d", k, 0, 0, 0);
}
void logger(int tag, int *r)
{
    int *f = *(int **)0x108a9128, *rec = (int *)r[7], **a;
    if (f != lastf) { lastf = f; heapref = (unsigned)f; out("@F %s\n", okptr(f[0]) && okstr((char *)I(f[0], 4)) ? I(f[0], 4) : (int)"?", 0, 0, 0); }
    out("@E %x op%x ty%x", rec[7], r[2], H(rec, 16), 0);
    for (a = (int **)0x10882190; *a; a++) opd(*a);
    out("\n", 0, 0, 0, 0); flush();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
