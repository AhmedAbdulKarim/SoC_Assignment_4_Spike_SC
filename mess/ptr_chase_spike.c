#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

#ifndef ARRAY_ELEMS
#define ARRAY_ELEMS 4096
#endif

#ifndef ITERS
#define ITERS 100
#endif

#ifndef CACHE_LINE
#define CACHE_LINE 64
#endif

struct line {
    struct line *next;
    uint8_t pad[CACHE_LINE - 8];
};

int main(void) {
    uint64_t array_bytes = (uint64_t)ARRAY_ELEMS * CACHE_LINE;
    void *raw = malloc(array_bytes + CACHE_LINE);
    if (!raw) {
        printf("Allocation of array failed\n");
        return 1;
    }
    struct line *array = (struct line *)(((uintptr_t)raw + CACHE_LINE - 1) & ~(uintptr_t)(CACHE_LINE - 1));

    FILE *fp = fopen("array.dat", "r");
    if (!fp) {
        printf("Random walk file (array.dat) cannot be located.\n");
        free(raw);
        return 1;
    }

    for (uint64_t i = 0; i < ARRAY_ELEMS; ++i) {
        uint64_t tmp = 0;
        if (fscanf(fp, "%lu", &tmp) != 1) {
            printf("Failed reading entry %lu\n", i);
            fclose(fp);
            free(raw);
            return 1;
        }
        array[i].next = (struct line *)tmp;
    }
    fclose(fp);

    uint64_t start_cycles = 0, start_instret = 0, end_cycles = 0, end_instret = 0;
    uint64_t i = ITERS;
    struct line *start = array;
    struct line *next = 0;

    __asm__ __volatile__("rdcycle %0"   : "=r"(start_cycles));
    __asm__ __volatile__("rdinstret %0" : "=r"(start_instret));

    __asm__ __volatile__ (
        "start_loop:\n"
        "li x20, 1;\n"
        #include "loop.h"
        "sub %0, %0, x20;\n"
        "bgt %0, x0, start_loop;\n"
        : "+r" (i), "+r" (start), "+r" (next)
        :
        : "x20", "x21", "memory"
    );

    __asm__ __volatile__("rdcycle %0"   : "=r"(end_cycles));
    __asm__ __volatile__("rdinstret %0" : "=r"(end_instret));

    printf("cycles: %lu  insts: %lu\n", end_cycles - start_cycles, end_instret - start_instret);
    printf("Done walking!\n");
    free(raw);
    return 0;
}
