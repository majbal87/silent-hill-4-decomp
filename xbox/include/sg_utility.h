/* sglib/utility: memory, logarithm, sorting. The functions' names are the developers', the parameters' are ours. */
#ifndef SG_UTILITY_H
#define SG_UTILITY_H
#include "sh4.h"

typedef union sgQsortEasyData {                               /* what sgQsortEasy sorts */
    u64 ul;                                                   /* 0  the whole entry */
    struct {
        union { int value; float fvalue; };                   /* 0  the key. A float that is not below 0 sorts like the int with the same bits */
        void *data;                                           /* 4  the caller's */
    };
} sgQsortEasyData;                                            /* 0x8 bytes */

void sgQzero(void *ptr, unsigned int size);                   /* fills with zero */
void sgQcopy(void *dst, void *src, unsigned int bytes);
int sgLog2(unsigned int n);                                   /* the smallest x with 2^x >= n */
void sgMallocInit(int heap, void *top, u32 size);             /* empty here */
void *sgMalloc(int heap, int size);                           /* the C library's malloc; `heap` is not used (the PC version aligns to 16 bytes) */
void sgFree(int heap, void *ptr);
void sgQsortEasy(sgQsortEasyData *data, int n);               /* by value, smallest first */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
