#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "mm_alloc.h"

#define NUM_ITERS 100000
#define MAX_ALLOC_SIZE 2048

double get_time_sec() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

void test_basic() {
    printf("[*] Basic Functionality Test\n");
    void *p1 = mm_malloc(128);
    void *p2 = mm_malloc(256);
    void *p3 = mm_malloc(512);

    if (p1 && p2 && p3) {
        printf("    Allocations successful.\n");
    } else {
        printf("    Allocations failed.\n");
    }

    memset(p1, 0xAA, 128);
    memset(p2, 0xBB, 256);
    memset(p3, 0xCC, 512);

    void *p4 = mm_realloc(p2, 1024);
    if (p4) {
        printf("    Reallocation successful.\n");
        memset(p4, 0xDD, 1024);
    } else {
        printf("    Reallocation failed.\n");
    }

    mm_free(p1);
    mm_free(p4);
    mm_free(p3);
    printf("    Frees successful.\n");
}

void test_stress_custom() {
    printf("[*] Stress Test (Custom mm_malloc)\n");
    void **ptrs = malloc(NUM_ITERS * sizeof(void *));
    size_t *sizes = malloc(NUM_ITERS * sizeof(size_t));

    srand(42);
    for (int i = 0; i < NUM_ITERS; i++) {
        sizes[i] = (rand() % MAX_ALLOC_SIZE) + 1;
    }

    double start = get_time_sec();
    for (int i = 0; i < NUM_ITERS; i++) {
        ptrs[i] = mm_malloc(sizes[i]);
    }
    for (int i = 0; i < NUM_ITERS; i++) {
        mm_free(ptrs[i]);
    }
    double end = get_time_sec();
    
    printf("    Time: %.6f seconds\n", end - start);

    free(ptrs);
    free(sizes);
}

void test_stress_glibc() {
    printf("[*] Stress Test (glibc malloc)\n");
    void **ptrs = malloc(NUM_ITERS * sizeof(void *));
    size_t *sizes = malloc(NUM_ITERS * sizeof(size_t));

    srand(42);
    for (int i = 0; i < NUM_ITERS; i++) {
        sizes[i] = (rand() % MAX_ALLOC_SIZE) + 1;
    }

    double start = get_time_sec();
    for (int i = 0; i < NUM_ITERS; i++) {
        ptrs[i] = malloc(sizes[i]);
    }
    for (int i = 0; i < NUM_ITERS; i++) {
        free(ptrs[i]);
    }
    double end = get_time_sec();
    
    printf("    Time: %.6f seconds\n", end - start);

    free(ptrs);
    free(sizes);
}

int main() {
    mm_init();
    test_basic();
    test_stress_custom();
    test_stress_glibc();
    printf("[+] All tests completed.\n");
    return 0;
}
