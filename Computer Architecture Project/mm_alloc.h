#ifndef MM_ALLOC_H
#define MM_ALLOC_H

#include <stddef.h>

int mm_init(void);
void *mm_malloc(size_t size);
void mm_free(void *ptr);
void *mm_realloc(void *ptr, size_t size);

#endif /* MM_ALLOC_H */
