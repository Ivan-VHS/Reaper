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
