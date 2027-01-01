#include "reaper/compiler_runtime.h"
#include <limits.h>
#include <stddef.h>

int rpr_add_i64(int64_t left, int64_t right, int64_t *output) {
    if (output == NULL) return 0;
    if ((right > 0 && left > INT64_MAX - right) ||
        (right < 0 && left < INT64_MIN - right)) return 0;
    *output = left + right;
    return 1;
}

int rpr_sub_i64(int64_t left, int64_t right, int64_t *output) {
    if (output == NULL) return 0;
    if ((right < 0 && left > INT64_MAX + right) ||
        (right > 0 && left < INT64_MIN + right)) return 0;
    *output = left - right;
    return 1;
}

int rpr_mul_i64(int64_t left, int64_t right, int64_t *output) {
    if (output == NULL) return 0;
    if (left == 0 || right == 0) {
        *output = 0;
        return 1;
    }
    if (left > 0) {
        if ((right > 0 && left > INT64_MAX / right) ||
            (right < 0 && right < INT64_MIN / left)) return 0;
    } else if (right > 0) {
        if (left < INT64_MIN / right) return 0;
    } else if (left < INT64_MAX / right) {
        return 0;
    }
    *output = left * right;
    return 1;
}

int rpr_div_i64(int64_t left, int64_t right, int64_t *output) {
    if (output == NULL || right == 0 ||
        (left == INT64_MIN && right == -1)) return 0;
    int64_t quotient = left / right;
    const int64_t remainder = left % right;
    if (remainder != 0 && ((remainder < 0) != (right < 0))) --quotient;
    *output = quotient;
    return 1;
}

int rpr_mod_i64(int64_t left, int64_t right, int64_t *output) {
    if (output == NULL || right == 0) return 0;
    int64_t remainder = 0;
    if (left == INT64_MIN && right == -1) {
        remainder = 0;
    } else {
        remainder = left % right;
        if (remainder != 0 && ((remainder < 0) != (right < 0))) {
            remainder += right;
        }
    }
    *output = remainder;
    return 1;
}
