/* The scrambling of the save file (src/sh4/game/gamemain/save_data.c): what is scrambled is unreadable, and the same function with the same key brings it back. */
#include "../../src/sh4/game/gamemain/save_data.c"
#include "test.h"

/* the one function that the file calls here: random numbers of 15 bits for the key */
static int numbers[4] = { 0x1234, 194, 0x7bcd, 10 }, next_number;
int rand(void) { return numbers[next_number++ & 3]; }

int test(void)
{
    static CommonSaveData data, copy;
    unsigned char *a = (unsigned char *)&data, *b = (unsigned char *)&copy;
    unsigned int key;
    int i, same;

    for (i = 0; i < sizeof(data); i++) a[i] = b[i] = (unsigned char)(i * 7);

    /* the key: 24 random bits, and above them the step by which it changes, 8 to 247 */
    key = mem_card_make_key();
    CHECK(1, (key & 0xffffff) == ((0x1234u << 17 | 0x1234u) >> 1 & 0xffffff));
    CHECK(2, key >> 24 == ((194u << 17 | 194u) >> 1) % 240 + 8);

    pcEncodeCommonSaveData(&data, sizeof(data));
    for (i = same = 0; i < sizeof(data); i++) same += a[i] == b[i];
    CHECK(3, same < sizeof(data) / 20);         /* by chance one byte in 256 stays as it is */

    pcDecodeCommonSaveData(&data, sizeof(data));
    copy.c_key = data.c_key;                    /* the key itself lies open in the data */
    for (i = same = 0; i < sizeof(data); i++) same += a[i] == b[i];
    CHECK(4, same == sizeof(data));             /* all the other bytes come back */

    pcEncodeCommonSaveData(&data, sizeof(data) - 1);        /* any other size: nothing happens */
    for (i = same = 0; i < sizeof(data); i++) same += a[i] == b[i];
    CHECK(5, same == sizeof(data));
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
