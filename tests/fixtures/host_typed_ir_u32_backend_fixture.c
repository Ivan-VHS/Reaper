#include <stdint.h>
#include <limits.h>

static int reaper_tir_add_i64(int64_t a, int64_t b, int64_t *out) {
    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)) return 0;
    *out = a + b; return 1;
}
static int reaper_tir_sub_i64(int64_t a, int64_t b, int64_t *out) {
    if ((b < 0 && a > INT64_MAX + b) || (b > 0 && a < INT64_MIN + b)) return 0;
    *out = a - b; return 1;
}
static int reaper_tir_mul_i64(int64_t a, int64_t b, int64_t *out) {
    if (a == 0 || b == 0) { *out = 0; return 1; }
    if ((a == -1 && b == INT64_MIN) || (b == -1 && a == INT64_MIN)) return 0;
    if (a > 0) {
        if ((b > 0 && a > INT64_MAX / b) || (b < 0 && b < INT64_MIN / a)) return 0;
    } else {
        if ((b > 0 && a < INT64_MIN / b) || (b < 0 && a < INT64_MAX / b)) return 0;
    }
    *out = a * b; return 1;
}
static int reaper_tir_add_u32(uint32_t a, uint32_t b, uint32_t *out) {
    if (a > UINT32_MAX - b) return 0;
    *out = a + b; return 1;
}
static int reaper_tir_sub_u32(uint32_t a, uint32_t b, uint32_t *out) {
    if (a < b) return 0;
    *out = a - b; return 1;
}
static int reaper_tir_mul_u32(uint32_t a, uint32_t b, uint32_t *out) {
    if (b != 0u && a > UINT32_MAX / b) return 0;
    *out = a * b; return 1;
}
static int reaper_tir_div_u32(uint32_t a, uint32_t b, uint32_t *out) {
    if (b == 0u) return 0;
    *out = a / b; return 1;
}

int reaper_generated_typed_ir_entry(int64_t *result) {
    if (result == 0) return 0;
    uint32_t v0 = UINT32_C(120);
    uint32_t v1 = UINT32_C(24);
    uint32_t v2;
    if (!reaper_tir_add_u32(v0, v1, &v2)) return 0;
    uint32_t v3;
    if (!reaper_tir_sub_u32(v2, v1, &v3)) return 0;
    uint32_t v4;
    if (!reaper_tir_mul_u32(v3, v1, &v4)) return 0;
    uint32_t v5 = UINT32_C(48);
    uint32_t v6;
    if (!reaper_tir_div_u32(v4, v5, &v6)) return 0;
    *result = (int64_t)v6;
    return 1;
}
