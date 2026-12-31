/* pc/md5.cpp: the MD5 sum that guards the save file. The well-known public domain program by Colin Plumb
   (1993), made into a C++ class. There is no prototype for this file. */
#include <string.h>
#include "pc_md5.h"

// PC 0x004152f0
MD5::MD5() {}
MD5::~MD5() {}

// PC 0x00415300
void MD5::init()
{
    sum[0] = 0x67452301;
    sum[1] = 0xefcdab89;
    sum[2] = 0x98badcfe;
    sum[3] = 0x10325476;
    n_bits[0] = 0;
    n_bits[1] = 0;
    memset(block, 0, sizeof block);
}

// PC 0x00415bf0
void MD5::update(void *data, int size)
{
    u8 *from = (u8 *)data;
    u32 t = n_bits[0];

    if ((n_bits[0] = t + ((u32)size << 3)) < t) n_bits[1]++;
    n_bits[1] += size >> 29;
    t = (t >> 3) & 0x3f;
    if (t) {                                    /* fill the block begun last time */
        u8 *p = block + t;
        t = 64 - t;
        if (size < (int)t) {
            memcpy(p, from, size);
            return;
        }
        memcpy(p, from, t);
        byteOrder(block, 16);
        transform(sum, (u32 *)block);
        from += t;
        size -= t;
    }
    while (size >= 64) {
        memcpy(block, from, 64);
        byteOrder(block, 16);
        transform(sum, (u32 *)block);
        from += 64;
        size -= 64;
    }
    memcpy(block, from, size);
}

// PC 0x00415d30
void MD5::final(u8 *digest)
{
    int count = (n_bits[0] >> 3) & 0x3f;
    u8 *p = block + count;

    *p++ = 0x80;
    count = 64 - 1 - count;
    if (count < 8) {                            /* no room for the length: one more block */
        memset(p, 0, count);
        byteOrder(block, 16);
        transform(sum, (u32 *)block);
        memset(block, 0, 56);
    } else {
        memset(p, 0, count - 8);
    }
    byteOrder(block, 14);
    ((u32 *)block)[14] = n_bits[0];
    ((u32 *)block)[15] = n_bits[1];
    transform(sum, (u32 *)block);
    byteOrder((u8 *)sum, 4);
    memcpy(digest, sum, 16);
    init();
}

#define F1(x, y, z) (z ^ (x & (y ^ z)))
#define F2(x, y, z) F1(z, x, y)
#define F3(x, y, z) (x ^ y ^ z)
#define F4(x, y, z) (y ^ (x | ~z))
#define STEP(f, w, x, y, z, data, s) (w += f(x, y, z) + data, w = w << s | w >> (32 - s), w += x)

// PC 0x00415340
void MD5::transform(u32 *sum, u32 *data)
{
    u32 a = sum[0], b = sum[1], c = sum[2], d = sum[3];

    STEP(F1, a, b, c, d, data[0] + 0xd76aa478, 7);
    STEP(F1, d, a, b, c, data[1] + 0xe8c7b756, 12);
    STEP(F1, c, d, a, b, data[2] + 0x242070db, 17);
    STEP(F1, b, c, d, a, data[3] + 0xc1bdceee, 22);
    STEP(F1, a, b, c, d, data[4] + 0xf57c0faf, 7);
    STEP(F1, d, a, b, c, data[5] + 0x4787c62a, 12);
    STEP(F1, c, d, a, b, data[6] + 0xa8304613, 17);
    STEP(F1, b, c, d, a, data[7] + 0xfd469501, 22);
    STEP(F1, a, b, c, d, data[8] + 0x698098d8, 7);
    STEP(F1, d, a, b, c, data[9] + 0x8b44f7af, 12);
    STEP(F1, c, d, a, b, data[10] + 0xffff5bb1, 17);
    STEP(F1, b, c, d, a, data[11] + 0x895cd7be, 22);
    STEP(F1, a, b, c, d, data[12] + 0x6b901122, 7);
    STEP(F1, d, a, b, c, data[13] + 0xfd987193, 12);
    STEP(F1, c, d, a, b, data[14] + 0xa679438e, 17);
    STEP(F1, b, c, d, a, data[15] + 0x49b40821, 22);

    STEP(F2, a, b, c, d, data[1] + 0xf61e2562, 5);
    STEP(F2, d, a, b, c, data[6] + 0xc040b340, 9);
    STEP(F2, c, d, a, b, data[11] + 0x265e5a51, 14);
    STEP(F2, b, c, d, a, data[0] + 0xe9b6c7aa, 20);
    STEP(F2, a, b, c, d, data[5] + 0xd62f105d, 5);
    STEP(F2, d, a, b, c, data[10] + 0x02441453, 9);
    STEP(F2, c, d, a, b, data[15] + 0xd8a1e681, 14);
    STEP(F2, b, c, d, a, data[4] + 0xe7d3fbc8, 20);
    STEP(F2, a, b, c, d, data[9] + 0x21e1cde6, 5);
    STEP(F2, d, a, b, c, data[14] + 0xc33707d6, 9);
    STEP(F2, c, d, a, b, data[3] + 0xf4d50d87, 14);
    STEP(F2, b, c, d, a, data[8] + 0x455a14ed, 20);
    STEP(F2, a, b, c, d, data[13] + 0xa9e3e905, 5);
    STEP(F2, d, a, b, c, data[2] + 0xfcefa3f8, 9);
    STEP(F2, c, d, a, b, data[7] + 0x676f02d9, 14);
    STEP(F2, b, c, d, a, data[12] + 0x8d2a4c8a, 20);

    STEP(F3, a, b, c, d, data[5] + 0xfffa3942, 4);
    STEP(F3, d, a, b, c, data[8] + 0x8771f681, 11);
    STEP(F3, c, d, a, b, data[11] + 0x6d9d6122, 16);
    STEP(F3, b, c, d, a, data[14] + 0xfde5380c, 23);
    STEP(F3, a, b, c, d, data[1] + 0xa4beea44, 4);
    STEP(F3, d, a, b, c, data[4] + 0x4bdecfa9, 11);
    STEP(F3, c, d, a, b, data[7] + 0xf6bb4b60, 16);
    STEP(F3, b, c, d, a, data[10] + 0xbebfbc70, 23);
    STEP(F3, a, b, c, d, data[13] + 0x289b7ec6, 4);
    STEP(F3, d, a, b, c, data[0] + 0xeaa127fa, 11);
    STEP(F3, c, d, a, b, data[3] + 0xd4ef3085, 16);
    STEP(F3, b, c, d, a, data[6] + 0x04881d05, 23);
    STEP(F3, a, b, c, d, data[9] + 0xd9d4d039, 4);
    STEP(F3, d, a, b, c, data[12] + 0xe6db99e5, 11);
    STEP(F3, c, d, a, b, data[15] + 0x1fa27cf8, 16);
    STEP(F3, b, c, d, a, data[2] + 0xc4ac5665, 23);

    STEP(F4, a, b, c, d, data[0] + 0xf4292244, 6);
    STEP(F4, d, a, b, c, data[7] + 0x432aff97, 10);
    STEP(F4, c, d, a, b, data[14] + 0xab9423a7, 15);
    STEP(F4, b, c, d, a, data[5] + 0xfc93a039, 21);
    STEP(F4, a, b, c, d, data[12] + 0x655b59c3, 6);
    STEP(F4, d, a, b, c, data[3] + 0x8f0ccc92, 10);
    STEP(F4, c, d, a, b, data[10] + 0xffeff47d, 15);
    STEP(F4, b, c, d, a, data[1] + 0x85845dd1, 21);
    STEP(F4, a, b, c, d, data[8] + 0x6fa87e4f, 6);
    STEP(F4, d, a, b, c, data[15] + 0xfe2ce6e0, 10);
    STEP(F4, c, d, a, b, data[6] + 0xa3014314, 15);
    STEP(F4, b, c, d, a, data[13] + 0x4e0811a1, 21);
    STEP(F4, a, b, c, d, data[4] + 0xf7537e82, 6);
    STEP(F4, d, a, b, c, data[11] + 0xbd3af235, 10);
    STEP(F4, c, d, a, b, data[2] + 0x2ad7d2bb, 15);
    STEP(F4, b, c, d, a, data[9] + 0xeb86d391, 21);

    sum[0] += a;
    sum[1] += b;
    sum[2] += c;
    sum[3] += d;
}

/* The sum is defined on words with the low byte first. On this machine they already are: the loop changes nothing. */
// PC 0x00415bb0
void MD5::byteOrder(u8 *data, int n_words)
{
    do {
        u32 t = (u32)((unsigned)data[3] << 8 | data[2]) << 16 | ((unsigned)data[1] << 8 | data[0]);
        *(u32 *)data = t;
        data += 4;
    } while (--n_words);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
