#include "ivhs_native.h"

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            fprintf(stderr, "FAIL: %s:%d: %s\\n", __FILE__, __LINE__, #condition); \
            return EXIT_FAILURE;                                                \
        }                                                                       \
    } while (0)

int main(void)
{
    int32_t sum = 0;

    CHECK(ivhs_checked_add_i32(19, 23, &sum));
    CHECK(sum == 42);
    CHECK(!ivhs_checked_add_i32(INT32_MAX, 1, &sum));
    CHECK(!ivhs_checked_add_i32(1, 2, NULL));

#if defined(IVHS_HAVE_X86_64_GAS)
    CHECK(ivhs_asm_add_gas(19, 23) == 42);
#endif

#if defined(IVHS_HAVE_NASM)
    CHECK(ivhs_asm_add_nasm(19, 23) == 42);
#endif

    puts("native C and assembly ABI tests passed");
    return EXIT_SUCCESS;
}
