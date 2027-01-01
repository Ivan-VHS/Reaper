#ifdef NDEBUG
#undef NDEBUG
#endif
#include "reaper/compiler_runtime.h"
#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>

static void test_add_subtract(void) {
    int64_t result = 91;
    assert(rpr_add_i64(20, 22, &result) && result == 42);
    assert(rpr_sub_i64(20, 22, &result) && result == -2);
    result = 91;
    assert(!rpr_add_i64(INT64_MAX, 1, &result) && result == 91);
    assert(!rpr_sub_i64(INT64_MIN, 1, &result) && result == 91);
    assert(rpr_add_i64(INT64_MIN, 0, &result) && result == INT64_MIN);
    assert(!rpr_add_i64(1, 1, NULL));
}

static void test_multiply(void) {
    int64_t result = 17;
    assert(rpr_mul_i64(-7, 6, &result) && result == -42);
    assert(rpr_mul_i64(INT64_MIN, 1, &result) && result == INT64_MIN);
    result = 17;
    assert(!rpr_mul_i64(INT64_MAX, 2, &result) && result == 17);
    assert(!rpr_mul_i64(INT64_MIN, -1, &result) && result == 17);
    assert(rpr_mul_i64(0, INT64_MIN, &result) && result == 0);
}

static void test_floor_division_modulo(void) {
    int64_t result = 0;
    assert(rpr_div_i64(7, 3, &result) && result == 2);
    assert(rpr_div_i64(-7, 3, &result) && result == -3);
    assert(rpr_div_i64(7, -3, &result) && result == -3);
    assert(rpr_div_i64(-7, -3, &result) && result == 2);
    assert(rpr_mod_i64(-7, 3, &result) && result == 2);
    assert(rpr_mod_i64(7, -3, &result) && result == -2);
    assert(rpr_mod_i64(-7, -3, &result) && result == -1);
    result = 73;
    assert(!rpr_div_i64(1, 0, &result) && result == 73);
    assert(!rpr_div_i64(INT64_MIN, -1, &result) && result == 73);
    assert(!rpr_mod_i64(1, 0, &result) && result == 73);
}

int main(void) {
    test_add_subtract();
    test_multiply();
    test_floor_division_modulo();
    puts("Reaper compiler runtime tests passed");
    return 0;
}
