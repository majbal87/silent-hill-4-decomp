/* Stand-in: what the game calls of Microsoft's <malloc.h>. shared/system.c has the two functions. */
#ifndef STANDIN_MALLOC_H
#define STANDIN_MALLOC_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
void *_aligned_malloc(size_t size, size_t align);
void _aligned_free(void *p);
#ifdef __cplusplus
}
#endif
#endif
