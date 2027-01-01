#include "ivhs_native.h"

#include <limits.h>
#include <stddef.h>

bool ivhs_checked_add_i32(int32_t lhs, int32_t rhs, int32_t *out_value)
{
    if (out_value == NULL) {
        return false;
    }

    if ((rhs > 0 && lhs > INT32_MAX - rhs) ||
        (rhs < 0 && lhs < INT32_MIN - rhs)) {
        return false;
    }

    *out_value = lhs + rhs;
    return true;
}

bool ivhs_checked_add_i64(int64_t lhs, int64_t rhs, int64_t *out_value)
{
    if (out_value == NULL ||
        (rhs > 0 && lhs > INT64_MAX - rhs) ||
        (rhs < 0 && lhs < INT64_MIN - rhs)) {
        return false;
    }

    *out_value = lhs + rhs;
    return true;
}

bool ivhs_checked_sub_i64(int64_t lhs, int64_t rhs, int64_t *out_value)
{
    if (out_value == NULL ||
        (rhs < 0 && lhs > INT64_MAX + rhs) ||
        (rhs > 0 && lhs < INT64_MIN + rhs)) {
        return false;
    }

    *out_value = lhs - rhs;
    return true;
}

bool ivhs_checked_mul_i64(int64_t lhs, int64_t rhs, int64_t *out_value)
{
    if (out_value == NULL) {
        return false;
    }
    if (lhs == 0 || rhs == 0) {
        *out_value = 0;
        return true;
    }
    if ((lhs == -1 && rhs == INT64_MIN) ||
        (rhs == -1 && lhs == INT64_MIN)) {
        return false;
    }

    if (lhs > 0) {
        if ((rhs > 0 && lhs > INT64_MAX / rhs) ||
            (rhs < 0 && rhs < INT64_MIN / lhs)) {
            return false;
        }
    } else {
        if ((rhs > 0 && lhs < INT64_MIN / rhs) ||
            (rhs < 0 && lhs < INT64_MAX / rhs)) {
            return false;
        }
    }

    *out_value = lhs * rhs;
    return true;
}