/* il71.c: what the reading copy of compiler 7.1 prints about its own instructions of a function between the steps of its back end (make.py's list IL has the
   places; read with stages.py). It is tools/compiler/illog.c and tuples.h with the addresses of C2.DLL 13.10.3077; the form of the records is 7.0's:
   an instruction: [0] next, [1] what it does (below 0x24a the processor's, above the compiler's own), +8 kind (0d instruction, 0f call, 10 return,
   12 jump, 14 switch, 17 marks, 18 start, 1a end, 1b label), +9 flags, [10] sources, [11] results. An operand: [0] next, +8 kind (1 register or variable,
   2-4 symbol, 5-6 memory with base and index, 7 number), +10 type. */
typedef int (*sprintf_t)(char *, const char *, ...);
typedef int (*write_t)(int, const void *, unsigned);
#define SP (*(sprintf_t *)0x108660f0)
#define WR (*(write_t *)0x10866078)
#define B(p, o) (*(unsigned char *)((char *)(p) + (o)))
#define H(p, o) (*(unsigned short *)((char *)(p) + (o)))
#define I(p, o) (*(int *)((char *)(p) + (o)))
#define buf ((char *)0x10908000)
#define bl (*(int *)0x10908400)
static void flush(void) { if (bl) WR(2, buf, bl); bl = 0; }
static void out(const char *fmt, int a, int b, int c, int d, int e, int f)
{
    if (bl > 400) flush();
    bl += SP(buf + bl, fmt, a, b, c, d, e, f);
}
#define heapref (*(unsigned *)0x1090840c)
static int okptr(unsigned p) { return (p >= 0x1087f000 && p < 0x108b2000) || (p > heapref - 0x4000000 && p < heapref + 0x4000000 && !(p & 3)); }
static int okstr(const char *s)
{
    int i;
    if (!okptr((unsigned)s)) return 0;
    for (i = 0; i < 60; i++) { unsigned char c = s[i]; if (!c) return i > 0; if (c < 32 || c > 126) return 0; }
    return 1;
}
static void sym(int *s)
{
    if (!okptr((unsigned)s)) { out("sym?%x", (int)s, 0, 0, 0, 0, 0); return; }
    if (okstr((char *)s[1])) out("%s", s[1], 0, 0, 0, 0, 0);
    else out("$%x", (int)s & 0xfffff, 0, 0, 0, 0, 0);
    out(":k%d", B(s, 0x30), 0, 0, 0, 0, 0);
}
static void opnd(int *o, int depth)
{
    int k = B(o, 8);
    if (depth > 3) { out("...", 0, 0, 0, 0, 0, 0); return; }
    out("%d.t%x<", k, H(o, 10), 0, 0, 0, 0);
    switch (k) {
    case 1: {
        unsigned r = (unsigned)o[7];
        if (r >= 0x108a97a4 && r < 0x108a97a4 + 0x60 * 64) out("R%d", (r - 0x108a97a4) / 0x60, 0, 0, 0, 0, 0);
        else out("v%x", r & 0xfffff, 0, 0, 0, 0, 0);
        if (o[6]) { out(" ", 0, 0, 0, 0, 0, 0); sym((int *)o[6]); }
        break; }
    case 2: case 3: case 4: sym((int *)o[6]); if (o[7]) out("+%d", o[7], 0, 0, 0, 0, 0); break;
    case 5: case 6:
        if (o[11]) { sym((int *)o[11]); }
        out("+%d s%d ", o[12], B(o, 0x15) & 7, 0, 0, 0, 0);
        if (o[13]) { out("b=", 0, 0, 0, 0, 0, 0); opnd((int *)o[13], depth + 1); }
        if (o[14]) { out(" i=", 0, 0, 0, 0, 0, 0); opnd((int *)o[14], depth + 1); }
        break;
    case 7: out("#%d", o[6], 0, 0, 0, 0, 0); if (o[7] && o[7] != -1) out(":%d", o[7], 0, 0, 0, 0, 0); break;
    default: out("%x %x", o[6], o[7], 0, 0, 0, 0);
    }
    out(">", 0, 0, 0, 0, 0, 0);
}
static void ops(int *o)
{
    int n = 0;
    for (; o && n < 12; o = (int *)o[0], n++) { out(" ", 0, 0, 0, 0, 0, 0); opnd(o, 0); }
}
static void dump(int tag, int *func)
{
    int *first, *last, *t; int n = 0;
    heapref = (unsigned)func;
    char **names = (char **)0x108743a8;
    out("@D %x func %x %s\n", tag, (int)func, okstr((char *)I(I(func, 0), 4)) ? I(I(func, 0), 4) : (int)"?", 0, 0, 0);
    last = *(int **)(((int *)func[2])[1] + 0x20);
    first = (int *)**(int **)(*(int *)func[2] + 0x1c);
    for (t = first; t && n < 5000; t = (int *)t[0], n++) {
        int op = t[1], k = B(t, 8);
        out("@d %05x k%02x f%02x ", (int)t & 0xfffff, k, B(t, 9), 0, 0, 0);
        if (op >= 0 && op < 0x24a) out("%-7s", (int)names[op], 0, 0, 0, 0, 0); else out("op%x  ", op, 0, 0, 0, 0, 0);
        if (k == 0x1b) { int *rf; int c = 0; out(" LABEL ", 0, 0, 0, 0, 0, 0); if (okptr(t[7])) sym((int *)t[7]);
            out(" refs:", 0, 0, 0, 0, 0, 0); for (rf = (int *)t[8]; rf && c < 40; rf = (int *)rf[0], c++) out(" %05x", rf[3] & 0xfffff, 0, 0, 0, 0, 0); }
        else if (k == 0x17 || k == 0x18 || k == 0x1a || k == 0x10 || k == 0x0f || k == 0x14) { out(" [%x %x %x %x]", t[7], t[10], t[11], t[12], 0, 0); }
        else {
            if (okptr(t[11])) { ops((int *)t[11]); }
            out(" <=", 0, 0, 0, 0, 0, 0);
            if (okptr(t[10])) ops((int *)t[10]);
        }
        out("\n", 0, 0, 0, 0, 0, 0);
        if (t == last) break;
    }
    flush();
}
void logger(int tag, int *r) { dump(tag, *(int **)0x108a9128); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
