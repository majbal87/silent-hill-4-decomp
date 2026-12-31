/* sh4/sys/apps/sf_memorystack.c: the big memory, handed out like a stack. Files are loaded into it, so every change tells the
   file system which addresses are gone or moved. On the PS2 a fixed 23 MB, on the PC 64 MB from Windows. */
#include "sys_apps.h"
#include "ps2_sys.h"
#include "sg_utility.h"
#include "sys_storage.h"
#include <string.h>

/* from Windows, declared here to keep its header out */
__declspec(dllimport) void *__stdcall VirtualAlloc(void *address, unsigned int size, unsigned int type, unsigned int protect);
__declspec(dllimport) int __stdcall VirtualFree(void *address, unsigned int size, unsigned int type);
#define MEM_COMMIT 0x1000
#define MEM_RELEASE 0x8000
#define PAGE_READWRITE 4

#define STACK_SIZE 0x4000000

typedef struct {
    char *buffer;                           /* 0 */
    char *buffer_top;                       /* 4 the first free byte */
    char *buffer_end;                       /* 8 */
    char *current_bookmark;                 /* c */
} sfMemoryStackWork;

static sfMemoryStackWork mem_stack_work;
static char *stack_buffer = 0;                  /* an array on the PS2 */

// PC 0x00551f80
void sfMemoryStackInit(void)
{
    sgQzero(&mem_stack_work, sizeof(mem_stack_work));
    stack_buffer = VirtualAlloc(0, STACK_SIZE, MEM_COMMIT, PAGE_READWRITE);
    memset(stack_buffer, 0, STACK_SIZE);
    mem_stack_work.buffer = stack_buffer;
    mem_stack_work.buffer_top = mem_stack_work.buffer;
    mem_stack_work.buffer_end = mem_stack_work.buffer + STACK_SIZE;
}

// PC 0x00551fe0
void sfMemoryStackQuit(void) { VirtualFree(stack_buffer, 0, MEM_RELEASE); }

// PC 0x00552000
void *sfMemoryStackAlloc(unsigned int size)
{
    sfMemoryStackWork *work = &mem_stack_work;
    void *new_buffer;

    work->buffer_top = (char *)(((unsigned int)work->buffer_top + 127) & ~127);
    new_buffer = work->buffer_top;
    work->buffer_top += size;
    if (work->buffer_top >= work->buffer_end) {
        work->buffer_top = new_buffer;
        return 0;
    }
    sgQzero(new_buffer, size);
    sfFileDelete(new_buffer, (char *)new_buffer + size);
    return new_buffer;
}

// PC 0x00552050
void sfMemoryStackFree(void *ptr)
{
    sfMemoryStackWork *work = &mem_stack_work;
    if (ptr && (char *)ptr >= work->buffer && (char *)ptr <= work->buffer_top) {
        work->buffer_top = ptr;
        sfFileFlush(ptr);
    }
}

// PC 0x00552080
void sfMemoryStackFreeAll(void) { sfMemoryStackFree(mem_stack_work.buffer); }

/* Frees the memory from ptr on, but keeps what lay there: moves it to the end of the buffer. Returns how far it moved. 0: there was no room, and it stays
   only until its place is given out again; or ptr was not in use, and nothing was done. */
// PC 0x005520a0
int sfMemoryStackSaveFree(void *ptr)
{
    sfMemoryStackWork *work = &mem_stack_work;
    int move_size, move_interval;
    char *move_dist, *old_move_start, *old_move_end;        /* old_move_end is ours */

    if (!ptr || (char *)ptr < work->buffer || (char *)ptr > work->buffer_top) return 0;
    old_move_start = work->buffer_top;
    move_size = old_move_start - (char *)ptr;
    move_dist = work->buffer_end - move_size;
    old_move_end = old_move_start + move_size;
    if (old_move_end < work->buffer_end) {
        memmove(old_move_start, old_move_end, work->buffer_end - old_move_end);
        sfFileMove(old_move_end, work->buffer_end, -move_size);
    }
    if (move_dist < old_move_start) {
        move_interval = 0;
    } else {
        memmove(move_dist, ptr, move_size);
        move_interval = move_dist - (char *)ptr;
        sfFileMove(ptr, old_move_start, move_interval);
        FlushCache(0);
    }
    work->buffer_top = ptr;
    return move_interval;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
