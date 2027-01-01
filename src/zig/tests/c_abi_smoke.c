#include "ivhs_reaper_zig.h"

#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>

static void test_checked_sizes(void)
{
    size_t value = 77u;

    assert(ivhs_reaper_size_add(20u, 22u, &value) == IVHS_REAPER_ZIG_OK);
    assert(value == 42u);
    assert(ivhs_reaper_size_add(SIZE_MAX, 1u, &value) == IVHS_REAPER_ZIG_OVERFLOW);
    assert(value == 42u);
    assert(ivhs_reaper_size_add(1u, 1u, NULL) == IVHS_REAPER_ZIG_INVALID_OUTPUT);

    assert(ivhs_reaper_size_multiply(6u, 7u, &value) == IVHS_REAPER_ZIG_OK);
    assert(value == 42u);
    assert(ivhs_reaper_size_multiply(SIZE_MAX, 2u, &value) == IVHS_REAPER_ZIG_OVERFLOW);
    assert(value == 42u);

    assert(ivhs_reaper_size_align_forward(13u, 8u, &value) == IVHS_REAPER_ZIG_OK);
    assert(value == 16u);
    assert(ivhs_reaper_size_align_forward(13u, 3u, &value) == IVHS_REAPER_ZIG_INVALID_ARGUMENT);
    assert(value == 16u);
}

static void test_slices_and_integer_modes(void)
{
    size_t end = 0u;
    int64_t value = 0;

    assert(ivhs_reaper_slice_end(10u, 4u, 6u, &end) == IVHS_REAPER_ZIG_OK);
    assert(end == 10u);
    assert(ivhs_reaper_slice_end(10u, 9u, 2u, &end) == IVHS_REAPER_ZIG_INVALID_ARGUMENT);
    assert(end == 10u);

    assert(ivhs_reaper_i64_add_checked(20, 22, &value) == IVHS_REAPER_ZIG_OK);
    assert(value == 42);
    assert(ivhs_reaper_i64_add_checked(INT64_MAX, 1, &value) == IVHS_REAPER_ZIG_OVERFLOW);
    assert(value == 42);
    assert(ivhs_reaper_i64_subtract_checked(INT64_MIN, 1, &value) == IVHS_REAPER_ZIG_OVERFLOW);
    assert(ivhs_reaper_i64_multiply_checked(INT64_MAX, 2, &value) == IVHS_REAPER_ZIG_OVERFLOW);

    assert(ivhs_reaper_i64_add_wrapping(INT64_MAX, 1, &value) == IVHS_REAPER_ZIG_OK);
    assert(value == INT64_MIN);
    assert(ivhs_reaper_i64_add_saturating(INT64_MAX, 1, &value) == IVHS_REAPER_ZIG_OK);
    assert(value == INT64_MAX);
}

static void test_vector_atomic_and_layout(void)
{
    const float left[4] = {1.0f, 2.0f, 3.0f, 4.0f};
    const float right[4] = {10.0f, 20.0f, 30.0f, 40.0f};
    float sum[4] = {0};
    int64_t counter = 10;
    int64_t previous = 0;
    IvhsReaperTypeLayout layout = {0};

    assert(ivhs_reaper_f32x4_add(left, right, sum) == IVHS_REAPER_ZIG_OK);
    assert(sum[0] == 11.0f && sum[1] == 22.0f && sum[2] == 33.0f && sum[3] == 44.0f);
    assert(ivhs_reaper_f32x4_add(NULL, right, sum) == IVHS_REAPER_ZIG_INVALID_OUTPUT);

    assert(ivhs_reaper_atomic_fetch_add_i64(
        &counter, 5, IVHS_REAPER_ZIG_MEMORY_ORDER_ACQ_REL, &previous
    ) == IVHS_REAPER_ZIG_OK);
    assert(previous == 10);
    assert(counter == 15);
    assert(ivhs_reaper_atomic_fetch_add_i64(
        &counter, 1, 99u, &previous
    ) == IVHS_REAPER_ZIG_INVALID_ARGUMENT);
    assert(counter == 15);

    assert(ivhs_reaper_type_layout(IVHS_REAPER_ZIG_TYPE_I64, &layout) == IVHS_REAPER_ZIG_OK);
    assert(layout.size == sizeof(int64_t));
    assert(layout.alignment == _Alignof(int64_t));
    assert(layout.bit_width == sizeof(int64_t) * 8u);
    assert(ivhs_reaper_type_layout(99u, &layout) == IVHS_REAPER_ZIG_INVALID_ARGUMENT);
    assert(ivhs_reaper_zig_abi_version() == 1u);
    assert(ivhs_reaper_pointer_width_bits() == sizeof(void *) * 8u);
}

int main(void)
{
    test_checked_sizes();
    test_slices_and_integer_modes();
    test_vector_atomic_and_layout();
    (void)puts("REAPER_ZIG_C_ABI:PASS");
    return 0;
}
