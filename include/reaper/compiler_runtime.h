#ifndef REAPER_COMPILER_RUNTIME_H
#define REAPER_COMPILER_RUNTIME_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Format a signed i64 as decimal text. Failure leaves buffer unchanged. */
int rpr_format_i64(int64_t value, char *buffer, size_t capacity);
/* Checked operations leave *output unchanged when returning zero. */
int rpr_add_i64(int64_t left, int64_t right, int64_t *output);
int rpr_sub_i64(int64_t left, int64_t right, int64_t *output);
/* Checked negation; INT64_MIN is rejected without changing *output. */
int rpr_neg_i64(int64_t value, int64_t *output);
int rpr_mul_i64(int64_t left, int64_t right, int64_t *output);
int rpr_div_i64(int64_t left, int64_t right, int64_t *output);
int rpr_mod_i64(int64_t left, int64_t right, int64_t *output);
#ifdef __cplusplus
}
#endif
#endif
