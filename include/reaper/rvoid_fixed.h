#ifndef REAPER_RVOID_FIXED_H
#define REAPER_RVOID_FIXED_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_Q16_FRACTION_BITS 16u
#define REAPER_Q16_SCALE INT64_C(65536)
#define REAPER_Q16_ZERO INT64_C(0)
#define REAPER_Q16_ONE REAPER_Q16_SCALE

typedef enum {
    REAPER_Q16_OK = 0,
    REAPER_Q16_INVALID_ARGUMENT,
    REAPER_Q16_DIVIDE_BY_ZERO,
    REAPER_Q16_OVERFLOW,
    REAPER_Q16_DOMAIN_ERROR
} ReaperQ16Status;

/* All values use signed Q16.16 raw representation. Arithmetic truncates
 * toward zero where a fractional raw unit must be discarded. Output values
 * are left unchanged when an operation fails. */
ReaperQ16Status reaper_q16_add(int64_t lhs, int64_t rhs, int64_t *result);
ReaperQ16Status reaper_q16_sub(int64_t lhs, int64_t rhs, int64_t *result);
ReaperQ16Status reaper_q16_mul(int64_t lhs, int64_t rhs, int64_t *result);
ReaperQ16Status reaper_q16_div(int64_t lhs, int64_t rhs, int64_t *result);
ReaperQ16Status reaper_q16_from_ratio(int64_t numerator, int64_t denominator,
                                      int64_t *result);
ReaperQ16Status reaper_q16_sqrt(int64_t value, int64_t *result);
const char *reaper_q16_status_name(ReaperQ16Status status);

#ifdef __cplusplus
}
#endif
#endif
