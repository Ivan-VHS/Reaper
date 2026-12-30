#include "reaper/compiler_runtime.h"
#include <limits.h>
#include <stddef.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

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

int rpr_neg_i64(int64_t value, int64_t *output) {
    if (output == NULL || value == INT64_MIN) return 0;
    *output = -value;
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

int rpr_add_u64(uint64_t left, uint64_t right, uint64_t *output) {
    if (output == NULL || right > UINT64_MAX - left) return 0;
    *output = left + right;
    return 1;
}

int rpr_sub_u64(uint64_t left, uint64_t right, uint64_t *output) {
    if (output == NULL || left < right) return 0;
    *output = left - right;
    return 1;
}

int rpr_mul_u64(uint64_t left, uint64_t right, uint64_t *output) {
    if (output == NULL || (left != 0U && right > UINT64_MAX / left)) return 0;
    *output = left * right;
    return 1;
}

int rpr_div_u64(uint64_t left, uint64_t right, uint64_t *output) {
    if (output == NULL || right == 0U) return 0;
    *output = left / right;
    return 1;
}

int rpr_mod_u64(uint64_t left, uint64_t right, uint64_t *output) {
    if (output == NULL || right == 0U) return 0;
    *output = left % right;
    return 1;
}

int rpr_format_i64(int64_t value, char *buffer, size_t capacity) {
    if (buffer == NULL || capacity == 0U) return 0;

    char formatted[32];
    const int written = snprintf(formatted, sizeof formatted, "%" PRId64, value);
    if (written < 0 || (size_t)written >= sizeof formatted ||
        (size_t)written >= capacity) return 0;

    memcpy(buffer, formatted, (size_t)written + 1U);
    return 1;
}

int rpr_format_u64(uint64_t value, char *buffer, size_t capacity) {
    if (buffer == NULL || capacity == 0U) return 0;

    char formatted[32];
    const int written = snprintf(formatted, sizeof formatted, "%" PRIu64, value);
    if (written < 0 || (size_t)written >= sizeof formatted ||
        (size_t)written >= capacity) return 0;

    memcpy(buffer, formatted, (size_t)written + 1U);
    return 1;
}
