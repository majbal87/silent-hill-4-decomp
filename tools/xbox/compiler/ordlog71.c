/* ordlog71.c: what the reading copy of order.py prints: the compiler's stretches of instructions as it puts them in order.
   A stretch: [0] first node, [1] last. A node: [0] next, [1] previous, +08 the list of what it waits for, +0c the list of what waits for it, +1c the instruction,
   +20 how many it still waits for, +22 how many wait for it, +28 priority, +30 the step from which it can go, +34 length of the chain behind it,
   +36 its number, +3a the unit it was given to, +3c marks (1 on the longest chain, 2 reads memory, 4 and 10 see order.py). A line of a list: [0] next, +08 the
   earlier node, +0c the later, +10 why, +14 steps between the two. The names of the records are ours. Hooks and tags: make.py. */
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
static void sym(int *s)
{
    if (!okptr((unsigned)s)) { out("?", 0, 0, 0, 0, 0, 0, 0, 0); return; }
    if (okstr((char *)s[1])) out("%s", s[1], 0, 0, 0, 0, 0, 0, 0);
    else if (okptr(s[0]) && okstr((char *)I(s[0], 4))) out("%s", I(s[0], 4), 0, 0, 0, 0, 0, 0, 0);
    else out("$%x", (int)s & 0xfffff, 0, 0, 0, 0, 0, 0, 0);
}
static void opnd(int *o, int depth)
{
    int k = B(o, 8);
    if (depth > 2) return;
    switch (k) {
    case 1: out("r%x", o[7] & 0xfffff, 0, 0, 0, 0, 0, 0, 0); if (o[6]) { out(":", 0, 0, 0, 0, 0, 0, 0, 0); sym((int *)o[6]); } break;
    case 2: case 3: case 4: out("&", 0, 0, 0, 0, 0, 0, 0, 0); sym((int *)o[6]); break;
    case 5: case 6: out("[", 0, 0, 0, 0, 0, 0, 0, 0); if (o[11]) sym((int *)o[11]); out("+%d", o[12], 0, 0, 0, 0, 0, 0, 0);
        if (o[13]) { out("+", 0, 0, 0, 0, 0, 0, 0, 0); opnd((int *)o[13], depth + 1); }
        if (o[14]) { out("+", 0, 0, 0, 0, 0, 0, 0, 0); opnd((int *)o[14], depth + 1); }
        out("]", 0, 0, 0, 0, 0, 0, 0, 0); break;
    case 7: out("#%d", o[6], 0, 0, 0, 0, 0, 0, 0); break;
    default: out("k%d", k, 0, 0, 0, 0, 0, 0, 0);
    }
}
void logger(int tag, int *r)
{
    int *f = *(int **)0x108a9128, *n, *l, *e; int i;
    heapref = (unsigned)f;
    if (tag == 1) {
        int *g = (int *)r[7];
        out("@F %s\n@g\n", name((int *)f[0]), 0, 0, 0, 0, 0, 0, 0);
        for (n = (int *)g[0], i = 0; n && i < 200; n = (int *)n[0], i++) {
            int *ins = (int *)n[7]; int op = ins ? ins[1] : -1;
            out("@n %d op %x prio %x height %d after %d marks %x |", H(n, 0x36), op, n[10], H(n, 0x34), H(n, 0x22), B(n, 0x3c), 0, 0);
            for (l = (int *)n[3]; l; l = (int *)l[0]) out(" %d:%d:%x", H(l[3], 0x36), H(l, 0x14), l[4], 0, 0, 0, 0, 0);
            out(" |", 0, 0, 0, 0, 0, 0, 0, 0);
            if (ins && op > 0 && B(ins, 8) == 0x0d) {
                for (e = (int *)ins[11]; e && okptr((unsigned)e); e = (int *)e[0]) { out(" ", 0, 0, 0, 0, 0, 0, 0, 0); opnd(e, 0); }
                out(" <=", 0, 0, 0, 0, 0, 0, 0, 0);
                for (e = (int *)ins[10]; e && okptr((unsigned)e); e = (int *)e[0]) { out(" ", 0, 0, 0, 0, 0, 0, 0, 0); opnd(e, 0); }
            }
            out("\n", 0, 0, 0, 0, 0, 0, 0, 0);
            if (n == (int *)g[1]) break;
        }
    }
    if (tag == 2) {
        int c = r[7]; int *busy = (int *)0x108a7d90;
        out("@c %d busy %d %d %d %d :", *(int *)0x108a8018, busy[0], busy[3], busy[6], busy[9], 0, 0, 0);
        for (i = 0; i < c; i++) { n = ((int **)0x108a802c)[i]; out(" %d/%d", H(n, 0x36), H(n, 0x3a), 0, 0, 0, 0, 0, 0); }
        out(" |", 0, 0, 0, 0, 0, 0, 0, 0);
        for (n = *(int **)0x108a8044, i = 0; n && i < 90; n = (int *)n[4], i++) out(" %d(%x,%d)", H(n, 0x36), n[10], n[12], 0, 0, 0, 0, 0);
        out("\n", 0, 0, 0, 0, 0, 0, 0, 0);
    }
    if (tag == 3) {
        int *sp = (int *)(r[3] + 4), *ins = (int *)sp[13];
        out("@F %s\n", name((int *)f[0]), 0, 0, 0, 0, 0, 0, 0);
        out("@s %d last %d pass %d live %x op %x |", r[1], *(int *)0x108b022c, r[2], sp[6] ? (*(int **)sp[6] ? (*(int **)sp[6])[2] : 0) : 0, okptr((unsigned)ins) ? ins[1] : -1, 0, 0, 0);
        if (okptr((unsigned)ins) && B(ins, 8) == 0x0d) {
            for (e = (int *)ins[11]; e && okptr((unsigned)e); e = (int *)e[0]) { out(" ", 0, 0, 0, 0, 0, 0, 0, 0); opnd(e, 0); }
            out(" <=", 0, 0, 0, 0, 0, 0, 0, 0);
            for (e = (int *)ins[10]; e && okptr((unsigned)e); e = (int *)e[0]) { out(" ", 0, 0, 0, 0, 0, 0, 0, 0); opnd(e, 0); }
        }
        out("\n", 0, 0, 0, 0, 0, 0, 0, 0);
    }
    flush();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
