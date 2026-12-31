/* Konami's random number on the PC (sgMathRandI, include/sg_math.h): with each of the 32,768 numbers that rand() can give, sgMathRandI() % 3 is never 2, % 6 never 2 or 5, and % 15 never 2, 5, 8, 11 or 14. */
#include "../../include/sg_math.h"
#include "test.h"

static int now;                                 /* what rand() gives; the test goes through all it can give (15 bits) */
int rand(void) { return now; }

static int count[16];

/* counts how often each result of sgMathRandI() % n comes */
static void countAll(int n)
{
    int i;
    for (i = 0; i < 16; i++) count[i] = 0;
    for (now = 0; now < 0x8000; now++) count[sgMathRandI() % n]++;
}

static int allCome(int n)
{
    int i;
    countAll(n);
    for (i = 0; i < n; i++) if (!count[i]) return 0;
    return 1;
}

/* does every third result (2, 5, 8 ...) stay away, and do all others come? */
static int everyThirdMissing(int n)
{
    int i;
    countAll(n);
    for (i = 0; i < n; i++) if ((count[i] == 0) != (i % 3 == 2)) return 0;
    return 1;
}

int test(void)
{
    for (now = 0; now < 0x8000; now++) CHECK(1, sgMathRandI() >= 0);

    CHECK(2, everyThirdMissing(3));
    CHECK(3, count[0] == 0x4000 && count[1] == 0x4000);     /* 0 and 1 come equally often */
    CHECK(4, everyThirdMissing(6));
    CHECK(5, everyThirdMissing(15));
    CHECK(6, everyThirdMissing(9) && everyThirdMissing(12));

    /* numbers that 3 does not divide are not affected */
    CHECK(7, allCome(2) && allCome(4) && allCome(5) && allCome(7) && allCome(8) && allCome(10) && allCome(16));
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
