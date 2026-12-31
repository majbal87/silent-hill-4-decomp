/* The class MD5 (src/pc/md5.cpp) gives the MD5 sums of the standard's own examples, also when the data comes in pieces. */
#include "../../src/pc/md5.cpp"
#include "test.h"

static int same(const u8 *digest, const char *hex)
{
    for (int i = 0; i < 32; i++) {
        int d = i & 1 ? digest[i / 2] & 15 : digest[i / 2] >> 4;
        if (hex[i] != (d < 10 ? '0' + d : 'a' + d - 10)) return 0;
    }
    return 1;
}

static void sumOf(char *text, int size, int piece, u8 *digest)
{
    MD5 md5;
    md5.init();
    while (size > 0) {
        md5.update(text, size < piece ? size : piece);
        text += piece;
        size -= piece;
    }
    md5.final(digest);
}

int test(void)
{
    u8 digest[16];
    char *digits = "12345678901234567890123456789012345678901234567890123456789012345678901234567890";

    sumOf("", 0, 64, digest);
    CHECK(1, same(digest, "d41d8cd98f00b204e9800998ecf8427e"));
    sumOf("abc", 3, 64, digest);
    CHECK(2, same(digest, "900150983cd24fb0d6963f7d28e17f72"));
    sumOf("message digest", 14, 64, digest);
    CHECK(3, same(digest, "f96b697d7cb7938d525a2f31aaf161d0"));
    sumOf(digits, 80, 80, digest);
    CHECK(4, same(digest, "57edf4a22be3c955ac49da2e2107b67a"));
    sumOf(digits, 80, 7, digest);
    CHECK(5, same(digest, "57edf4a22be3c955ac49da2e2107b67a"));
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
