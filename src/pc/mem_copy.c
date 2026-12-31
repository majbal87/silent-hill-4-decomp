/* pc/mem_copy.c: a fast copy: for what goes to the graphics card (textures, vertices, the films' pictures) and for the sound.
   There is no prototype for it. */
#include "sh4.h"
#include "pc_preload.h"

/* Inline assembly for `movntq`, which writes past the cache, and `prefetchnta`. First single bytes until `to` is a multiple of 4, then words
   until it is a multiple of 32, then 64 bytes at a time, then the rest. */
// PC 0x00404a00
void memCopyFast(void *to, void *from, int n_bytes)
{
    __asm {
        mov     esi, from
        mov     edi, to
        mov     edx, n_bytes
        mov     ecx, edi
        neg     ecx
        and     ecx, 3
        sub     edx, ecx
        jg      not_small
        mov     ecx, n_bytes
        jmp     last_bytes
    not_small:
        mov     ebx, edx
        shr     edx, 2
        and     ebx, 3
        rep movsb
        mov     ecx, edi
        neg     ecx
        and     ecx, 31
        shr     ecx, 2
        cmp     edx, ecx
        jg      large
        mov     ecx, edx
        jmp     last_words
    large:
        sub     edx, ecx
        rep movsd
        mov     ecx, edx
        jmp     blocks_left
        align   16
    block:
        prefetchnta [esi + 64]
        prefetchnta [esi + 96]
        movq    mm0, [esi]
        movq    mm1, [esi + 8]
        movq    mm2, [esi + 16]
        movq    mm3, [esi + 24]
        movq    mm4, [esi + 32]
        movq    mm5, [esi + 40]
        movq    mm6, [esi + 48]
        movq    mm7, [esi + 56]
        movntq  [edi], mm0
        movntq  [edi + 8], mm1
        movntq  [edi + 16], mm2
        movntq  [edi + 24], mm3
        movntq  [edi + 32], mm4
        movntq  [edi + 40], mm5
        movntq  [edi + 48], mm6
        movntq  [edi + 56], mm7
        nop
        nop
        add     esi, 64
        add     edi, 64
    blocks_left:
        sub     ecx, 16
        jge     block
        add     ecx, 16
        emms
    last_words:
        rep movsd
        mov     ecx, ebx
    last_bytes:
        rep movsb
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
