#include "reaper/rvoid_fixed.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t high;
    uint64_t low;
} ReaperU128;

static ReaperU128 multiply_u64(uint64_t lhs, uint64_t rhs) {
    const uint64_t lhs_low = (uint64_t)(uint32_t)lhs;
    const uint64_t lhs_high = lhs >> 32u;
    const uint64_t rhs_low = (uint64_t)(uint32_t)rhs;
    const uint64_t rhs_high = rhs >> 32u;
    const uint64_t low_product = lhs_low * rhs_low;
    uint64_t middle = lhs_high * rhs_low + (low_product >> 32u);
    uint64_t middle_low = (uint64_t)(uint32_t)middle;
    const uint64_t middle_high = middle >> 32u;
    uint64_t cross = lhs_low * rhs_high + middle_low;
    ReaperU128 result;

    result.high = lhs_high * rhs_high + middle_high + (cross >> 32u);
    result.low = (cross << 32u) | (uint64_t)(uint32_t)low_product;
    return result;
}

static uint64_t magnitude_i64(int64_t value) {
    if (value >= 0) return (uint64_t)value;
    return (uint64_t)(-(value + INT64_C(1))) + UINT64_C(1);
}

static ReaperQ16Status encode_signed_magnitude(uint64_t magnitude, int negative,
                                              int64_t *result) {
    const uint64_t negative_limit = UINT64_C(1) << 63u;
    if (result == NULL) return REAPER_Q16_INVALID_ARGUMENT;
    if (negative != 0) {
        if (magnitude > negative_limit) return REAPER_Q16_OVERFLOW;
        if (magnitude == negative_limit) {
            *result = INT64_MIN;
        } else {
            *result = -(int64_t)magnitude;
        }
        return REAPER_Q16_OK;
    }
    if (magnitude > (uint64_t)INT64_MAX) return REAPER_Q16_OVERFLOW;
    *result = (int64_t)magnitude;
    return REAPER_Q16_OK;
}

static int compare_u128(ReaperU128 lhs, ReaperU128 rhs) {
    if (lhs.high < rhs.high) return -1;
    if (lhs.high > rhs.high) return 1;
    if (lhs.low < rhs.low) return -1;
    if (lhs.low > rhs.low) return 1;
    return 0;
}

/* Computes floor((numerator << 16) / denominator) without a wider integer
 * type. The 80-bit numerator is divided with a bounded 80-step long division.
 * numerator and denominator are unsigned magnitudes; quotient overflow is
 * reported before it can be truncated. */
static ReaperQ16Status scaled_unsigned_divide(uint64_t numerator,
                                             uint64_t denominator,
                                             uint64_t *quotient) {
    const uint64_t high = numerator >> 48u;
    const uint64_t low = numerator << 16u;
    uint64_t remainder = UINT64_C(0);
    uint64_t value = UINT64_C(0);
    int bit_index;

    if (quotient == NULL) return REAPER_Q16_INVALID_ARGUMENT;
    if (denominator == UINT64_C(0)) return REAPER_Q16_DIVIDE_BY_ZERO;

    for (bit_index = 79; bit_index >= 0; --bit_index) {
        const uint64_t input_bit = bit_index >= 64
            ? ((high >> (unsigned)(bit_index - 64)) & UINT64_C(1))
            : ((low >> (unsigned)bit_index) & UINT64_C(1));
        remainder = (remainder << 1u) | input_bit;
        if (remainder >= denominator) {
            remainder -= denominator;
            if (bit_index >= 64) return REAPER_Q16_OVERFLOW;
            value |= UINT64_C(1) << (unsigned)bit_index;
        }
    }
    *quotient = value;
    return REAPER_Q16_OK;
}

ReaperQ16Status reaper_q16_add(int64_t lhs, int64_t rhs, int64_t *result) {
    int64_t value;
    if (result == NULL) return REAPER_Q16_INVALID_ARGUMENT;
    if ((rhs > 0 && lhs > INT64_MAX - rhs) ||
        (rhs < 0 && lhs < INT64_MIN - rhs)) {
        return REAPER_Q16_OVERFLOW;
    }
    value = lhs + rhs;
    *result = value;
    return REAPER_Q16_OK;
}

ReaperQ16Status reaper_q16_sub(int64_t lhs, int64_t rhs, int64_t *result) {
    int64_t value;
    if (result == NULL) return REAPER_Q16_INVALID_ARGUMENT;
    if ((rhs < 0 && lhs > INT64_MAX + rhs) ||
        (rhs > 0 && lhs < INT64_MIN + rhs)) {
        return REAPER_Q16_OVERFLOW;
    }
    value = lhs - rhs;
    *result = value;
    return REAPER_Q16_OK;
}

ReaperQ16Status reaper_q16_mul(int64_t lhs, int64_t rhs, int64_t *result) {
    const ReaperU128 product = multiply_u64(magnitude_i64(lhs),
                                            magnitude_i64(rhs));
    uint64_t magnitude;
    if (result == NULL) return REAPER_Q16_INVALID_ARGUMENT;
    if (product.high > UINT64_C(0xffff)) return REAPER_Q16_OVERFLOW;
    magnitude = (product.high << 48u) | (product.low >> 16u);
    return encode_signed_magnitude(magnitude, (lhs < 0) != (rhs < 0), result);
}

ReaperQ16Status reaper_q16_from_ratio(int64_t numerator, int64_t denominator,
                                      int64_t *result) {
    uint64_t quotient;
    ReaperQ16Status status;
    if (result == NULL) return REAPER_Q16_INVALID_ARGUMENT;
    if (denominator == 0) return REAPER_Q16_DIVIDE_BY_ZERO;
    status = scaled_unsigned_divide(magnitude_i64(numerator),
                                    magnitude_i64(denominator), &quotient);
    if (status != REAPER_Q16_OK) return status;
    return encode_signed_magnitude(quotient,
                                   (numerator < 0) != (denominator < 0), result);
}

ReaperQ16Status reaper_q16_div(int64_t lhs, int64_t rhs, int64_t *result) {
    return reaper_q16_from_ratio(lhs, rhs, result);
}

ReaperQ16Status reaper_q16_sqrt(int64_t value, int64_t *result) {
    const uint64_t input = value < 0 ? UINT64_C(0) : (uint64_t)value;
    const ReaperU128 radicand = {
        input >> 48u,
        input << 16u
    };
    uint64_t low = UINT64_C(0);
    uint64_t high = UINT64_C(1) << 40u;

    if (result == NULL) return REAPER_Q16_INVALID_ARGUMENT;
    if (value < 0) return REAPER_Q16_DOMAIN_ERROR;

    while (low < high) {
        const uint64_t midpoint = low + ((high - low) >> 1u) + UINT64_C(1);
        const ReaperU128 square = multiply_u64(midpoint, midpoint);
        if (compare_u128(square, radicand) <= 0) {
            low = midpoint;
        } else {
            high = midpoint - UINT64_C(1);
        }
    }
    *result = (int64_t)low;
    return REAPER_Q16_OK;
}

const char *reaper_q16_status_name(ReaperQ16Status status) {
    switch (status) {
    case REAPER_Q16_OK: return "ok";
    case REAPER_Q16_INVALID_ARGUMENT: return "invalid_argument";
    case REAPER_Q16_DIVIDE_BY_ZERO: return "divide_by_zero";
    case REAPER_Q16_OVERFLOW: return "overflow";
    case REAPER_Q16_DOMAIN_ERROR: return "domain_error";
    default: return "unknown_status";
    }
}
