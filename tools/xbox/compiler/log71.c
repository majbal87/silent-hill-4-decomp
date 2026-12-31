/* log71.c: what the reading copy of compiler 7.1 prints (make.py lays it into a section of its own at the end of C2.DLL; hooks and tags are listed there).
   The places in C2.DLL 13.10.3077 were read from its own instructions; the forms of the records are those of 7.0 (tools/compiler/tuples.h). */
typedef int (*sprintf_t)(char *, const char *, ...);
typedef int (*write_t)(int, const void *, unsigned);
#define SP (*(sprintf_t *)0x108660f0)
#define WR (*(write_t *)0x10866078)
#define B(p, o) (*(unsigned char *)((char *)(p) + (o)))
#define I(p, o) (*(int *)((char *)(p) + (o)))
#define buf ((char *)0x10908000)
#define bl (*(int *)0x10908400)
#define lastnode (*(int **)0x10908408)
#define heapref (*(unsigned *)0x1090840c)
static void flush(void) { if (bl) WR(2, buf, bl); bl = 0; }
static void out(const char *fmt, int a, int b, int c, int d, int e, int f)
{
    if (bl > 400) flush();
    bl += SP(buf + bl, fmt, a, b, c, d, e, f);
}
static int okptr(unsigned p) { return (p >= 0x1087f000 && p < 0x108b2000) || (p > heapref - 0x4000000 && p < heapref + 0x4000000 && !(p & 3)); }
static int okstr(const char *s)
{
    int i;
    if (!okptr((unsigned)s & ~3)) return 0;
    for (i = 0; i < 60; i++) { unsigned char c = s[i]; if (!c) return i > 0; if (c < 32 || c > 126) return 0; }
    return 1;
}
static int name(int *s) { return okptr((unsigned)s) && okstr((char *)s[1]) ? s[1] : (int)"-"; }
static void who(void)
{
    int *f = *(int **)0x108a9128;
    heapref = (unsigned)f; out("@F %s\n", name((int *)f[0]), 0, 0, 0, 0, 0);
}
static void slots(int tag, int total)
{
    int i, n = *(int *)0x108a788c; int *s = *(int **)0x108a7890, *m;
    who(); out("@P %s %d frame %d\n", (int)(tag == 1 ? "before" : "after"), n, total, 0, 0, 0);
    for (i = 0; i < n; i++, s += 7) {
        out("@p size %d refs %d flag %d", s[2], s[3], B(s, 24) & 1, 0, 0, 0);
        for (m = *(int **)s[0]; m; m = (int *)m[1]) {
            int k;
            for (k = 0; k < 32; k++) if (m[2] & (1u << k)) {
                int *y = (*(int ***)0x108a7898)[m[0] + k];
                out(" %s", okptr((unsigned)y) ? name((int *)y[0]) : (int)"?", 0, 0, 0, 0, 0);
                if (okptr((unsigned)y)) out("{%d}", I(y, 0x38), 0, 0, 0, 0, 0);
            }
        }
        out("\n", 0, 0, 0, 0, 0, 0);
    }
}
static void keys(int *o)
{
    for (; o; o = (int *)o[0]) {
        int k = B(o, 8);
        out(" [k%d key %08x", k, o[4], 0, 0, 0, 0);
        if ((k == 1 || k == 2 || k == 3) && okptr(o[6])) { int *s = (int *)o[6]; out(" id %x", s[7], 0, 0, 0, 0, 0); if (okstr((char *)s[1])) out(" %s", s[1], 0, 0, 0, 0, 0); else if (okptr(s[0]) && okstr((char *)I(s[0], 4))) out(" %s", I(s[0], 4), 0, 0, 0, 0, 0); }
        if (k == 5 || k == 6) { int *bs = (int *)o[13]; out(" +%d", o[12], 0, 0, 0, 0, 0);
            if (bs && okptr((unsigned)bs)) { out(" base k%d key %08x", B(bs, 8), bs[4], 0, 0, 0, 0); if (okptr(bs[6])) { int *s = (int *)bs[6]; out(" id %x", s[7], 0, 0, 0, 0, 0); if (okptr(s[0]) && okstr((char *)I(s[0], 4))) out(" %s", I(s[0], 4), 0, 0, 0, 0, 0); } } }
        if (k == 7) out(" #%x", o[6], 0, 0, 0, 0, 0);
        out("]", 0, 0, 0, 0, 0, 0);
    }
}
void logger(int tag, int *r)
{
    if (tag == 1) slots(1, r[0]);
    if (tag == 2) slots(2, 0);
    if (tag == 3 || tag == 4) {
        int *node = (int *)r[0];
        if (tag == 3) { who(); lastnode = node; } else if (node != lastnode) return; else lastnode = 0;
        out("@S op%x n%05x %s:", node[1], (int)node & 0xfffff, (int)(tag == 3 ? "before" : "after"), 0, 0, 0); keys((int *)(tag == 3 ? r[7] : node[10])); out("\n", 0, 0, 0, 0, 0, 0);
    }
    flush();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
