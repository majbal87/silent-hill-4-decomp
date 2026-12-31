/* sglib/utility, between the folders `dma` and `packet`: memory, logarithm, sorting (see sg_utility.h).
   The prototype has these functions without debug data, so the names of the file and of its folder `misc` are ours. They are all in one file
   here because they stand side by side in both programs; the developers may have had several. sgMallocInit is empty here (0x172250,
   the one empty function the linker left). Not in the program: sgQzeroUncache, sgFreeAll. */
#include <string.h>
#include <malloc.h>
#include "sg_utility.h"

// XBOX 0x00032b10 PC 0x0042bb90
void sgQzero(void *ptr, unsigned int size) { memset(ptr, 0, size); }

/* inline assembly in the game: it saves ebx, esi and edi, which the compiler has already saved */
// XBOX 0x00032b30 PC 0x0042bbb0
void sgQcopy(void *dst, void *src, unsigned int bytes)
{
    __asm {
        push ecx
        push esi
        push edi
        push ebx
        mov ecx, bytes
        mov esi, src
        mov edi, dst
        mov ebx, ecx
        shr ecx, 2
        and ebx, 3
        rep movsd
        mov ecx, ebx
        rep movsb
        pop ebx
        pop edi
        pop esi
        pop ecx
    }
}

// XBOX 0x00032b60 PC 0x0042bbe0
int sgLog2(unsigned int n)
{
    unsigned int x = 0;
    unsigned int v = 1;

    while (v < n && x < 32) {
        v <<= 1;
        x++;
    }
    return x;
}

/* On the PS2 it sets up a heap. Empty here, where sgMalloc takes its memory from the C runtime: EnemySystemPrepare still calls it.
   The Xbox program calls the plain malloc (0x17896e) and free (0x1788c3), where the PC version asks for memory aligned to 16 bytes.
   The prototype has it without debug data: the parameters are what the caller hands over */
// XBOX 0x00172250 PC 0x00401000
void sgMallocInit(int heap, void *top, u32 size) {}
// XBOX 0x00032b80 PC 0x0042bc00
void *sgMalloc(int heap, int size) { return malloc(size); }
// XBOX 0x00032b90 PC 0x0042bc10
void sgFree(int heap, void *ptr) { free(ptr); }

#define MEDIAN(a, b, c) ((a) > (b) ? ((b) > (c) ? (b) : (a) > (c) ? (c) : (a)) : ((b) < (c) ? (b) : (a) > (c) ? (a) : (c)))
/* two entries change places, as 64-bit numbers */
#define SWAP(x, y) { u64 tmp = (x).ul; (x).ul = (y).ul; (y).ul = tmp; }

/* quicksort; up to 8 entries: the smallest of the rest goes to the front, again and again */
// XBOX 0x00032ba0 PC 0x0042bc20
void sgQsortEasy(sgQsortEasyData *data, int n)
{
    if (n < 2) return;
    if (n == 2) {
        if (data[0].value > data[1].value) SWAP(data[0], data[1]);
    } else if (n <= 8) {
        int i, j, min, key;
        for (i = 0; i < n - 1; i++) {
            min = i;
            key = data[i].value;
            for (j = i + 1; j < n; j++) {
                if (data[j].value < key) {
                    min = j;
                    key = data[j].value;
                }
            }
            if (min != i) SWAP(data[i], data[min]);
        }
    } else {
        int a = data[0].value, b = data[n / 2].value, c = data[n - 1].value;
        int pivot = MEDIAN(a, b, c);
        sgQsortEasyData *lo = data;             /* nothing before it is larger than the pivot */
        sgQsortEasyData *hi = data + n - 1;     /* nothing after it is smaller */
        int rest = n;                           /* how many are still to be looked at */
        int left = 0;                           /* how many are before lo */
        do {
            while (rest > 0 && lo->value < pivot) { lo++; left++; rest--; }
            while (rest > 0 && hi->value > pivot) { hi--; rest--; }
            if (rest > 0) {
                SWAP(*lo, *hi);
                lo++;
                hi--;
                left++;
                rest -= 2;
            }
        } while (rest > 0);
        if (left > 1) sgQsortEasy(data, left);
        if (n - left > 1) sgQsortEasy(lo, n - left);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
