#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include "mm_alloc.h"

#define WSIZE       8
#define DSIZE       16
#define CHUNKSIZE   (1 << 12)
#define NUM_CLASSES 8

#define MAX(x, y) ((x) > (y) ? (x) : (y))

#define PACK(size, alloc)  ((size) | (alloc))

#define GET(p)       (*(uint64_t *)(p))
#define PUT(p, val)  (*(uint64_t *)(p) = (val))

#define GET_SIZE(p)  (GET(p) & ~0xF)
#define GET_ALLOC(p) (GET(p) & 0x1)

#define HDRP(bp) ((char *)(bp) - WSIZE)
#define FTRP(bp) ((char *)(bp) + GET_SIZE(HDRP(bp)) - DSIZE)

#define NEXT_BLKP(bp) ((char *)(bp) + GET_SIZE(((char *)(bp) - WSIZE)))
#define PREV_BLKP(bp) ((char *)(bp) - GET_SIZE(((char *)(bp) - DSIZE)))

#define PREV_FREE_PTR(bp) ((char **)(bp))
#define NEXT_FREE_PTR(bp) ((char **)(bp) + 1)

static char *heap_listp = NULL;
static char *free_lists[NUM_CLASSES];

static int get_class(size_t size) {
    if (size <= 32) return 0;
    if (size <= 64) return 1;
    if (size <= 128) return 2;
    if (size <= 256) return 3;
    if (size <= 512) return 4;
    if (size <= 1024) return 5;
    if (size <= 2048) return 6;
    return 7;
}

static void insert_free_block(void *bp) {
    size_t size = GET_SIZE(HDRP(bp));
    int cls = get_class(size);
    
    char *head = free_lists[cls];
    *PREV_FREE_PTR(bp) = NULL;
    *NEXT_FREE_PTR(bp) = head;
    if (head != NULL) {
        *PREV_FREE_PTR(head) = (char *)bp;
    }
    free_lists[cls] = (char *)bp;
}

static void remove_free_block(void *bp) {
    size_t size = GET_SIZE(HDRP(bp));
    int cls = get_class(size);
    
    char *prev = *PREV_FREE_PTR(bp);
    char *next = *NEXT_FREE_PTR(bp);
    
    if (prev == NULL) {
        free_lists[cls] = next;
    } else {
        *NEXT_FREE_PTR(prev) = next;
    }
    
    if (next != NULL) {
        *PREV_FREE_PTR(next) = prev;
    }
}

static void *coalesce(void *bp) {
    size_t prev_alloc = GET_ALLOC(FTRP(PREV_BLKP(bp)));
    size_t next_alloc = GET_ALLOC(HDRP(NEXT_BLKP(bp)));
    size_t size = GET_SIZE(HDRP(bp));

    if (prev_alloc && next_alloc) {
        insert_free_block(bp);
        return bp;
    } else if (prev_alloc && !next_alloc) {
        remove_free_block(NEXT_BLKP(bp));
        size += GET_SIZE(HDRP(NEXT_BLKP(bp)));
        PUT(HDRP(bp), PACK(size, 0));
        PUT(FTRP(bp), PACK(size, 0));
    } else if (!prev_alloc && next_alloc) {
        remove_free_block(PREV_BLKP(bp));
        size += GET_SIZE(HDRP(PREV_BLKP(bp)));
        PUT(FTRP(bp), PACK(size, 0));
        PUT(HDRP(PREV_BLKP(bp)), PACK(size, 0));
        bp = PREV_BLKP(bp);
    } else {
        remove_free_block(PREV_BLKP(bp));
        remove_free_block(NEXT_BLKP(bp));
        size += GET_SIZE(HDRP(PREV_BLKP(bp))) + GET_SIZE(FTRP(NEXT_BLKP(bp)));
        PUT(HDRP(PREV_BLKP(bp)), PACK(size, 0));
        PUT(FTRP(NEXT_BLKP(bp)), PACK(size, 0));
        bp = PREV_BLKP(bp);
    }
    
    insert_free_block(bp);
    return bp;
}

static void *extend_heap(size_t words) {
    char *bp;
    size_t size = (words % 2) ? (words + 1) * WSIZE : words * WSIZE;
    
    void *p = sbrk(size);
    if (p == (void *)-1)
        return NULL;
        
    bp = (char *)p;
    
    PUT(HDRP(bp), PACK(size, 0));
    PUT(FTRP(bp), PACK(size, 0));
    PUT(HDRP(NEXT_BLKP(bp)), PACK(0, 1));
    
    return coalesce(bp);
}

int mm_init(void) {
    if (heap_listp != NULL) return 0;

    for (int i = 0; i < NUM_CLASSES; i++) {
        free_lists[i] = NULL;
    }
    
    intptr_t p = (intptr_t)sbrk(0);
    if (p % DSIZE != 0) {
        if (sbrk(DSIZE - (p % DSIZE)) == (void *)-1)
            return -1;
    }
    
    if ((heap_listp = sbrk(4 * WSIZE)) == (void *)-1)
        return -1;
        
    PUT(heap_listp, 0);
    PUT(heap_listp + (1 * WSIZE), PACK(DSIZE, 1));
    PUT(heap_listp + (2 * WSIZE), PACK(DSIZE, 1));
    PUT(heap_listp + (3 * WSIZE), PACK(0, 1));
    heap_listp += (2 * WSIZE);
    
    if (extend_heap(CHUNKSIZE / WSIZE) == NULL)
        return -1;
        
    return 0;
}

static void place(void *bp, size_t asize) {
    size_t csize = GET_SIZE(HDRP(bp));
    remove_free_block(bp);
    
    if ((csize - asize) >= (2 * DSIZE)) {
        PUT(HDRP(bp), PACK(asize, 1));
        PUT(FTRP(bp), PACK(asize, 1));
        bp = NEXT_BLKP(bp);
        PUT(HDRP(bp), PACK(csize - asize, 0));
        PUT(FTRP(bp), PACK(csize - asize, 0));
        insert_free_block(bp);
    } else {
        PUT(HDRP(bp), PACK(csize, 1));
        PUT(FTRP(bp), PACK(csize, 1));
    }
}

void *mm_malloc(size_t size) {
    size_t asize;
    size_t extendsize;
    char *bp;
    
    if (heap_listp == NULL) {
        if (mm_init() == -1) return NULL;
    }
    
    if (size == 0) return NULL;
    
    if (size <= DSIZE) {
        asize = 2 * DSIZE;
    } else {
        asize = DSIZE * ((size + (DSIZE) + (DSIZE - 1)) / DSIZE);
    }
    
    int cls = get_class(asize);
    for (int i = cls; i < NUM_CLASSES; i++) {
        bp = free_lists[i];
        while (bp != NULL) {
            if (GET_SIZE(HDRP(bp)) >= asize) {
                place(bp, asize);
                return bp;
            }
            bp = *NEXT_FREE_PTR(bp);
        }
    }
    
    extendsize = MAX(asize, CHUNKSIZE);
    if ((bp = extend_heap(extendsize / WSIZE)) == NULL)
        return NULL;
        
    place(bp, asize);
    return bp;
}

void mm_free(void *ptr) {
    if (ptr == NULL) return;
    
    size_t size = GET_SIZE(HDRP(ptr));
    PUT(HDRP(ptr), PACK(size, 0));
    PUT(FTRP(ptr), PACK(size, 0));
    coalesce(ptr);
}

void *mm_realloc(void *ptr, size_t size) {
    if (ptr == NULL) return mm_malloc(size);
    if (size == 0) {
        mm_free(ptr);
        return NULL;
    }
    
    size_t old_size = GET_SIZE(HDRP(ptr)) - DSIZE;
    void *new_ptr = mm_malloc(size);
    if (new_ptr == NULL) return NULL;
    
    size_t copy_size = old_size < size ? old_size : size;
    memcpy(new_ptr, ptr, copy_size);
    mm_free(ptr);
    return new_ptr;
}
