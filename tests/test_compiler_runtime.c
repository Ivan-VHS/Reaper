#ifdef NDEBUG
#undef NDEBUG
#endif
#include "reaper/compiler_runtime.h"
#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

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

static void test_negate(void) {
    int64_t result = 19;
    assert(rpr_neg_i64(42, &result) && result == -42);
    assert(rpr_neg_i64(0, &result) && result == 0);
    assert(rpr_neg_i64(INT64_MAX, &result) && result == -INT64_MAX);
    result = 19;
    assert(!rpr_neg_i64(INT64_MIN, &result) && result == 19);
    assert(!rpr_neg_i64(1, NULL));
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

static void test_format_i64(void) {
    char buffer[32] = "unchanged";
    assert(rpr_format_i64(0, buffer, sizeof buffer));
    assert(strcmp(buffer, "0") == 0);
    assert(rpr_format_i64(INT64_MIN, buffer, sizeof buffer));
    assert(strcmp(buffer, "-9223372036854775808") == 0);
    assert(rpr_format_i64(INT64_MAX, buffer, sizeof buffer));
    assert(strcmp(buffer, "9223372036854775807") == 0);

    char short_buffer[4] = {'s', 'a', 'f', 'e'};
    assert(!rpr_format_i64(INT64_MAX, short_buffer, sizeof short_buffer));
    assert(short_buffer[0] == 's' && short_buffer[3] == 'e');
    assert(!rpr_format_i64(1, buffer, 0U));
    assert(!rpr_format_i64(1, NULL, sizeof buffer));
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

static void test_unsigned_arithmetic(void) {
    uint64_t result = UINT64_C(73);
    assert(rpr_add_u64(20U, 22U, &result) && result == 42U);
    assert(rpr_sub_u64(22U, 20U, &result) && result == 2U);
    assert(rpr_mul_u64(6U, 7U, &result) && result == 42U);
    assert(rpr_div_u64(7U, 3U, &result) && result == 2U);
    assert(rpr_mod_u64(7U, 3U, &result) && result == 1U);
    assert(rpr_add_u64(UINT64_MAX, 0U, &result) && result == UINT64_MAX);

    result = UINT64_C(73);
    assert(!rpr_add_u64(UINT64_MAX, 1U, &result) && result == 73U);
    assert(!rpr_sub_u64(0U, 1U, &result) && result == 73U);
    assert(!rpr_mul_u64(UINT64_MAX, 2U, &result) && result == 73U);
    assert(!rpr_div_u64(1U, 0U, &result) && result == 73U);
    assert(!rpr_mod_u64(1U, 0U, &result) && result == 73U);
    assert(!rpr_add_u64(1U, 1U, NULL));
}

static void test_format_u64(void) {
    char buffer[32] = "unchanged";
    assert(rpr_format_u64(0U, buffer, sizeof buffer));
    assert(strcmp(buffer, "0") == 0);
    assert(rpr_format_u64(UINT64_MAX, buffer, sizeof buffer));
    assert(strcmp(buffer, "18446744073709551615") == 0);

    char short_buffer[8] = {'s', 'a', 'f', 'e', '!', '!', '!', '!'};
    assert(!rpr_format_u64(UINT64_MAX, short_buffer, sizeof short_buffer));
    assert(short_buffer[0] == 's' && short_buffer[7] == '!');
    assert(!rpr_format_u64(1U, buffer, 0U));
    assert(!rpr_format_u64(1U, NULL, sizeof buffer));
}

int main(void) {
    test_add_subtract();
    test_negate();
    test_multiply();
    test_floor_division_modulo();
    test_format_i64();
    test_unsigned_arithmetic();
    test_format_u64();
    puts("Reaper compiler runtime tests passed");
    return 0;
}
