/* injected into a scratch copy of C2.DLL: prints the scheduler's choice for each cycle (see make.py) */
typedef int (*sprintf_t)(char *, const char *, ...);
typedef int (*write_t)(int, const void *, unsigned);
void logger(int n, int cycle)
{
    sprintf_t sp = *(sprintf_t *)0x1084c160;
    write_t wr = *(write_t *)0x1084c0e8;
    volatile unsigned int fmt[12];
    char buf[200];
    int i, len;
    int *chosen = (int *)0x108957e0;
    int *busy = (int *)0x1089567c;
    /* "@%d %d %x %d %x %d %d %d %d %x %d %d\n" */
    fmt[0] = 0x20642540; fmt[1] = 0x25206425; fmt[2] = 0x64252078; fmt[3] = 0x20782520; fmt[4] = 0x25206425; fmt[5] = 0x64252064;
    fmt[6] = 0x20642520; fmt[7] = 0x25207825; fmt[8] = 0x64252064; fmt[9] = 0x0000000a;
    if (n == 0) {
        len = sp(buf, (const char *)fmt, cycle, -1, 0, 0, 0, 0, 0, 0, 0, 0, busy[0], busy[6]);
        wr(2, buf, len);
    }
    for (i = 0; i < n; i++) {
        unsigned char *nd = (unsigned char *)chosen[i];
        int *ins = *(int **)(nd + 0x1c);
        len = sp(buf, (const char *)fmt, cycle, *(unsigned short *)(nd + 0x36), ins ? ins[1] : -1, *(unsigned short *)(nd + 0x3a), *(int *)(nd + 0x28),
                 *(int *)(nd + 0x30), *(unsigned short *)(nd + 0x34), *(unsigned short *)(nd + 0x22), nd[0x38], nd[0x3c], busy[0], busy[6]);
        wr(2, buf, len);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
