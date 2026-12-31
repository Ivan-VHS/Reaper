#ifndef IVHS_REAPER_ZIG_H
#define IVHS_REAPER_ZIG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ABI v1 status codes: 0 success, 1 invalid output, 2 overflow, 3 bad range/order. */
enum {
    IVHS_REAPER_ZIG_OK = 0,
    IVHS_REAPER_ZIG_INVALID_OUTPUT = 1,
    IVHS_REAPER_ZIG_OVERFLOW = 2,
    IVHS_REAPER_ZIG_INVALID_ARGUMENT = 3
};

enum {
    IVHS_REAPER_ZIG_TYPE_U8 = 1,
    IVHS_REAPER_ZIG_TYPE_I16 = 2,
    IVHS_REAPER_ZIG_TYPE_U32 = 3,
    IVHS_REAPER_ZIG_TYPE_I64 = 4,
    IVHS_REAPER_ZIG_TYPE_USIZE = 5,
    IVHS_REAPER_ZIG_TYPE_F32 = 6,
    IVHS_REAPER_ZIG_TYPE_F64 = 7,
    IVHS_REAPER_ZIG_TYPE_POINTER = 8
};

enum {
    IVHS_REAPER_ZIG_MEMORY_ORDER_MONOTONIC = 0,
    IVHS_REAPER_ZIG_MEMORY_ORDER_ACQUIRE = 1,
    IVHS_REAPER_ZIG_MEMORY_ORDER_RELEASE = 2,
    IVHS_REAPER_ZIG_MEMORY_ORDER_ACQ_REL = 3,
    IVHS_REAPER_ZIG_MEMORY_ORDER_SEQ_CST = 4
};

typedef struct IvhsReaperTypeLayout {
    size_t size;
    size_t alignment;
    size_t bit_width;
} IvhsReaperTypeLayout;

uint32_t ivhs_reaper_zig_abi_version(void);

uint8_t ivhs_reaper_size_add(size_t left, size_t right, size_t *out);
uint8_t ivhs_reaper_size_multiply(size_t left, size_t right, size_t *out);
uint8_t ivhs_reaper_size_align_forward(size_t value, size_t alignment, size_t *out);
uint8_t ivhs_reaper_slice_end(size_t length, size_t start, size_t count, size_t *out);

uint8_t ivhs_reaper_i64_add_checked(int64_t left, int64_t right, int64_t *out);
uint8_t ivhs_reaper_i64_subtract_checked(int64_t left, int64_t right, int64_t *out);
uint8_t ivhs_reaper_i64_multiply_checked(int64_t left, int64_t right, int64_t *out);
uint8_t ivhs_reaper_i64_add_wrapping(int64_t left, int64_t right, int64_t *out);
uint8_t ivhs_reaper_i64_add_saturating(int64_t left, int64_t right, int64_t *out);

/* Input/output arrays must each contain four naturally aligned float values. */
uint8_t ivhs_reaper_f32x4_add(const float left[4], const float right[4], float out[4]);

/* value must point to a naturally aligned int64_t; previous receives its old value. */
uint8_t ivhs_reaper_atomic_fetch_add_i64(
    int64_t *value,
    int64_t operand,
    uint8_t memory_order,
    int64_t *previous
);

uint8_t ivhs_reaper_type_layout(uint32_t type_id, IvhsReaperTypeLayout *out);
uint32_t ivhs_reaper_pointer_width_bits(void);

#ifdef __cplusplus
}
#endif

#endif
