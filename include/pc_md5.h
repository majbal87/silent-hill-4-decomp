/* The MD5 sum that guards the save file (src/pc/md5.cpp, 0x4152f0 to 0x415e0a), C++. Only save_file.cpp uses it: init, update, final. */
#ifndef PC_MD5_H
#define PC_MD5_H
#include "sh4.h"

class MD5 {
    u32 sum[4];                                 /* 00 */
    u32 n_bits[2];                              /* 10 bits so far; the low half first */
    u8 block[64];                               /* 18 the part of the data that does not fill a block yet */

    void transform(u32 *sum, u32 *data);        /* 0x415340 */
    void byteOrder(u8 *data, int n_words);      /* 0x415bb0 */
public:
    MD5();                                      /* 0x4152f0 */
    ~MD5();                                     /* 0x401000 empty; the linker made all empty functions one */
    void init();                                /* 0x415300 */
    void update(void *data, int size);          /* 0x415bf0 */
    void final(u8 *digest);                     /* 0x415d30 the 16 bytes of the sum; ready for new data afterwards */
};                                              /* 0x58 bytes */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
