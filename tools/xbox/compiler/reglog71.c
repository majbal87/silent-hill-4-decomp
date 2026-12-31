/* reglog71.c: what the reading copy of weights.py prints: what the register allocator of compiler 7.1 works with. The places in C2.DLL 13.10.3077 were
   found by laying it beside 7.0's (tools/compiler/reglog.c, whose records these are). Hooks and tags: make.py.
   A value that wants a register: [0] its symbol, +04 kind, +05 marks, [3] priority, [4] the register it got, [5] next, [6] mentions in this block, [7] number,
   [8] free registers, [9] references, [10] [11] first and last block, [16] weight, [17] the key that decides a tie. */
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
    if (bl > 400) flush();
    bl += SP(buf + bl, fmt, a, b, c, d, e, f, g, h);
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
static int anyname(int *s)
{
    if (!okptr((unsigned)s)) return (int)"-";
    if (okstr((char *)s[1])) return s[1];
    if (okptr(s[0]) && okstr((char *)I(s[0], 4))) return I(s[0], 4);
    return (int)"-";
}
static void opnd(int *o, int depth)
{
    int k = B(o, 8);
    if (depth > 2) return;
    if (k == 1) {
        int *lt = okptr(o[7]) ? (int *)I(o[7], 8) : 0;
        if (o[7] >= 0x108a97a4 && o[7] < 0x108a97a4 + 0x60 * 64) out("R%d", (o[7] - 0x108a97a4) / 0x60, 0, 0, 0, 0, 0, 0, 0);
        else if (lt && okptr((unsigned)lt)) out(B(lt, 4) == 2 ? "v%d%s" : "r%d%s", lt[7], (int)((B(o, 0x14) & 0xf) ? "*" : ""), 0, 0, 0, 0, 0, 0);
        else out("v?", 0, 0, 0, 0, 0, 0, 0, 0);
        if (o[6]) out(":%s", anyname((int *)o[6]), 0, 0, 0, 0, 0, 0, 0);
    } else if (k == 2 || k == 3 || k == 4) out("&%s", anyname((int *)o[6]), 0, 0, 0, 0, 0, 0, 0);
    else if (k == 5 || k == 6) {
        out("[", 0, 0, 0, 0, 0, 0, 0, 0); if (o[11]) out("%s", anyname((int *)o[11]), 0, 0, 0, 0, 0, 0, 0); out("+%d", o[12], 0, 0, 0, 0, 0, 0, 0);
        if (o[13]) { out("+", 0, 0, 0, 0, 0, 0, 0, 0); opnd((int *)o[13], depth + 1); }
        if (o[14]) { out("+", 0, 0, 0, 0, 0, 0, 0, 0); opnd((int *)o[14], depth + 1); }
        out("]", 0, 0, 0, 0, 0, 0, 0, 0);
    } else if (k == 7) out("#%d", o[6], 0, 0, 0, 0, 0, 0, 0);
    else out("k%d", k, 0, 0, 0, 0, 0, 0, 0);
}
static void value(int *lt)
{
    int *sym = (int *)lt[0]; int sk = okptr((unsigned)sym) ? B(sym, 4) : -1;
    out("id%d prio%d key%u w%d refs%d f5=%x ", lt[7], lt[3], lt[17], lt[16], lt[9], B(lt, 5), 0, 0);
    if (sk == 13 && okptr(I(sym, 0x28)) && B(I(sym, 0x28), 8) == 7) out("sk%d const=%d", sk, I(I(sym, 0x28), 0x18), 0, 0, 0, 0, 0, 0);
    else if (sk == 13 && okptr(I(sym, 0x28))) { out("sk%d addr=", sk, 0, 0, 0, 0, 0, 0, 0); opnd((int *)I(sym, 0x28), 0); }
    else out("sk%d name=%s", sk, anyname(sym), 0, 0, 0, 0, 0, 0);
    out(" free%x b%x-%x\n", okptr(lt[8]) && okptr(I(lt[8], 0)) ? I(I(lt[8], 0), 8) : 0, lt[10], lt[11], 0, 0, 0, 0, 0);
}
void logger(int tag, int *r)
{
    int *f = *(int **)0x108a9128, *sp = (int *)(r[3] + 4), *ins, *lt, *o; int n;
    heapref = (unsigned)f;
    if (tag == 1) out("@F %s\n@round\n", name((int *)f[0]), 0, 0, 0, 0, 0, 0, 0);
    if (tag == 2) { out("@L ", 0, 0, 0, 0, 0, 0, 0, 0); value((int *)r[7]); }
    if (tag == 3) out("@R id%d reg%d\n", I(r[2], 28), (I(r[2], 16) - 0x108a97a4) / 0x60, 0, 0, 0, 0, 0, 0);
    if (tag == 4) {
        int *blk = (int *)sp[8];
        out("@B %x cls%d N%d W%d\n", (int)blk, sp[17], r[7], sp[9], 0, 0, 0, 0);
        for (ins = (int *)blk[7]; ins && ins != (int *)blk[8]; ins = (int *)ins[0]) {
            if (!(B(ins, 9) & 1)) continue;
            out("@I line%d op%x ", H(ins, 0x14) ? H(ins, 0x14) + f[14] : 0, ins[1], 0, 0, 0, 0, 0, 0);
            for (o = (int *)ins[11], n = 0; o && okptr((unsigned)o) && n < 8; o = (int *)o[0], n++) { out(" ", 0, 0, 0, 0, 0, 0, 0, 0); opnd(o, 0); }
            out(" <=", 0, 0, 0, 0, 0, 0, 0, 0);
            for (o = (int *)ins[10], n = 0; o && okptr((unsigned)o) && n < 8; o = (int *)o[0], n++) { out(" ", 0, 0, 0, 0, 0, 0, 0, 0); opnd(o, 0); }
            out("\n", 0, 0, 0, 0, 0, 0, 0, 0);
        }
        for (lt = (int *)r[4]; lt; lt = (int *)lt[5]) out("@1 id%d s%d f6=%x m%x\n", lt[7], lt[6], B(lt, 6), lt[4], 0, 0, 0, 0);
        for (lt = (int *)r[1]; lt; lt = (int *)lt[5]) out("@2 id%d s%d f6=%x\n", lt[7], lt[6], B(lt, 6), 0, 0, 0, 0, 0);
    }
    if (tag == 5) {
        int h, **tab = (int **)0x108807b8;
        for (h = 0; h < 1024; h++) for (lt = tab[h]; lt; lt = (int *)lt[12]) { out("@H ", 0, 0, 0, 0, 0, 0, 0, 0); value(lt); }
    }
    if (tag == 6) { lt = (int *)sp[2]; out("@X few ", 0, 0, 0, 0, 0, 0, 0, 0); value(lt); }
    if (tag == 7) { lt = (int *)sp[1]; out("@X two ", 0, 0, 0, 0, 0, 0, 0, 0); value(lt); }
    flush();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
