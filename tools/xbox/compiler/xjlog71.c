/* xjlog71.c: what the reading copy of joins.py prints: the function's instructions before and after the compiler joins equal ends of branches, with the
   list of jumps at every label, and what it joins. Hooks and tags: make.py. The forms of the records are 7.0's (tools/compiler/tuples.h). */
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
#define curfunc (*(int **)0x10908410)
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
static void sym(int *s)
{
    if (!okptr((unsigned)s)) { out("?", 0, 0, 0, 0, 0, 0); return; }
    if (okstr((char *)s[1])) out("%s", s[1], 0, 0, 0, 0, 0);
    else if (okptr(s[0]) && okstr((char *)I(s[0], 4))) out("%s", I(s[0], 4), 0, 0, 0, 0, 0);
    else out("$%x", (int)s & 0xfffff, 0, 0, 0, 0, 0);
}
static void opnd(int *o, int depth)
{
    int k = B(o, 8); unsigned r = (unsigned)o[7];
    if (depth > 2) return;
    switch (k) {
    case 1: if (r >= 0x108a97a4 && r < 0x108a97a4 + 0x60 * 64) out("R%d", (r - 0x108a97a4) / 0x60, 0, 0, 0, 0, 0); else { out("v:", 0, 0, 0, 0, 0, 0); if (o[6]) sym((int *)o[6]); } break;
    case 2: case 3: out("&", 0, 0, 0, 0, 0, 0); sym((int *)o[6]); break;
    case 4: out("L", 0, 0, 0, 0, 0, 0); sym((int *)o[6]); break;
    case 5: case 6: out("[", 0, 0, 0, 0, 0, 0); if (o[11]) sym((int *)o[11]); out("+%d", o[12], 0, 0, 0, 0, 0);
        if (o[13]) { out("+", 0, 0, 0, 0, 0, 0); opnd((int *)o[13], depth + 1); }
        if (o[14]) { out("+", 0, 0, 0, 0, 0, 0); opnd((int *)o[14], depth + 1); }
        out("]", 0, 0, 0, 0, 0, 0); break;
    case 7: out("#%d", o[6], 0, 0, 0, 0, 0); break;
    default: out("k%d", k, 0, 0, 0, 0, 0);
    }
}
static void dump(int tag, int *f)
{
    int *first, *last, *t, *o; int n = 0, c;
    heapref = (unsigned)f; out("@F ", 0, 0, 0, 0, 0, 0); if (okptr(f[0]) && okstr((char *)I(f[0], 4))) out("%s", I(f[0], 4), 0, 0, 0, 0, 0); out("\n@D %d\n", tag, 0, 0, 0, 0, 0);
    last = *(int **)(((int *)f[2])[1] + 0x20); first = (int *)**(int **)(*(int *)f[2] + 0x1c);
    for (t = first; t && n < 5000; t = (int *)t[0], n++) {
        int k = B(t, 8);
        out("@d %x line%d k%x op%x", (int)t & 0xffffff, H(t, 0x14) ? H(t, 0x14) + f[14] : 0, k, t[1], 0, 0);
        if (k == 0x1b) {
            int *rf; out(" LABEL ", 0, 0, 0, 0, 0, 0); if (okptr(t[7])) sym((int *)t[7]);
            out(" from", 0, 0, 0, 0, 0, 0); for (rf = (int *)t[8], c = 0; rf && c < 40; rf = (int *)rf[0], c++) out(" %x", rf[3] & 0xffffff, 0, 0, 0, 0, 0);
        } else if (k == 0x0d || k == 0x12) {
            for (o = (int *)t[11], c = 0; o && okptr((unsigned)o) && c < 6; o = (int *)o[0], c++) { out(" ", 0, 0, 0, 0, 0, 0); opnd(o, 0); }
            out(" <=", 0, 0, 0, 0, 0, 0);
            for (o = (int *)t[10], c = 0; o && okptr((unsigned)o) && c < 6; o = (int *)o[0], c++) { out(" ", 0, 0, 0, 0, 0, 0); opnd(o, 0); }
        }
        out("\n", 0, 0, 0, 0, 0, 0);
        if (t == last) break;
    }
    flush();
}
void logger(int tag, int *r)
{
    int *sp = (int *)(r[3] + 4);
    if (tag == 1) { curfunc = (int *)r[6]; dump(10 + r[7], curfunc); return; }
    if (tag == 2) { dump(2, (int *)r[1]); return; }
    if (tag == 3) { if (r[7]) out("@X two jumps joined: %x with %x, label of %x\n", I(r[1], 12) & 0xffffff, r[4] & 0xffffff, sp[7] & 0xffffff, 0, 0, 0); }
    if (tag == 4) { if (r[7]) out("@X joined with the code above the label: %x\n", r[4] & 0xffffff, 0, 0, 0, 0, 0); }
    if (tag >= 5 && r[7]) out("@X rule %d at %x -> %x\n", tag, r[4] & 0xffffff, r[7] & 0xffffff, 0, 0, 0);
    flush();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
