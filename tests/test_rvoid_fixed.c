#include "reaper/rvoid_fixed.h"

#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stddef.h>

int main(void) {
    int64_t result = INT64_C(123);

    assert(reaper_q16_add(INT64_C(81920), INT64_C(163840), &result) == REAPER_Q16_OK);
    assert(result == INT64_C(245760));
    assert(reaper_q16_add(INT64_MAX, INT64_C(1), &result) == REAPER_Q16_OVERFLOW);
    assert(result == INT64_C(245760));
    assert(reaper_q16_add(INT64_MIN, -INT64_C(1), &result) == REAPER_Q16_OVERFLOW);

    assert(reaper_q16_sub(INT64_C(163840), INT64_C(65536), &result) == REAPER_Q16_OK);
    assert(result == INT64_C(98304));
    assert(reaper_q16_sub(INT64_MIN, INT64_C(1), &result) == REAPER_Q16_OVERFLOW);
    assert(reaper_q16_sub(INT64_MAX, -INT64_C(1), &result) == REAPER_Q16_OVERFLOW);

    assert(reaper_q16_mul(INT64_C(98304), INT64_C(131072), &result) == REAPER_Q16_OK);
    assert(result == INT64_C(196608));
    assert(reaper_q16_mul(-INT64_C(98304), INT64_C(131072), &result) == REAPER_Q16_OK);
    assert(result == -INT64_C(196608));
    result = INT64_C(123);
    assert(reaper_q16_mul(INT64_MIN, INT64_C(131072), &result) == REAPER_Q16_OVERFLOW);
    assert(result == INT64_C(123));
    assert(reaper_q16_mul(INT64_MAX, INT64_MAX, &result) == REAPER_Q16_OVERFLOW);
    assert(result == INT64_C(123));
    assert(reaper_q16_mul(INT64_C(1), INT64_C(1), &result) == REAPER_Q16_OK);
    assert(result == INT64_C(0));
    assert(reaper_q16_mul(INT64_MIN, INT64_C(0), &result) == REAPER_Q16_OK);
    assert(result == INT64_C(0));

    assert(reaper_q16_div(INT64_C(196608), INT64_C(131072), &result) == REAPER_Q16_OK);
    assert(result == INT64_C(98304));
    assert(reaper_q16_div(-INT64_C(196608), INT64_C(131072), &result) == REAPER_Q16_OK);
    assert(result == -INT64_C(98304));
    result = INT64_C(123);
    assert(reaper_q16_div(INT64_C(1), INT64_C(0), &result) == REAPER_Q16_DIVIDE_BY_ZERO);
    assert(result == INT64_C(123));
    assert(reaper_q16_div(INT64_MIN, -INT64_C(1), &result) == REAPER_Q16_OVERFLOW);
    assert(result == INT64_C(123));
    assert(reaper_q16_from_ratio(INT64_MIN, INT64_MIN, &result) == REAPER_Q16_OK);
    assert(result == REAPER_Q16_ONE);
    assert(reaper_q16_from_ratio(INT64_C(1), INT64_C(3), &result) == REAPER_Q16_OK);
    assert(result == INT64_C(21845));
    assert(reaper_q16_from_ratio(-INT64_C(1), INT64_C(10), &result) == REAPER_Q16_OK);
    assert(result == -INT64_C(6553));
    result = INT64_C(123);
    assert(reaper_q16_from_ratio(INT64_MIN, INT64_C(1), &result) == REAPER_Q16_OVERFLOW);
    assert(result == INT64_C(123));

    assert(reaper_q16_sqrt(INT64_C(262144), &result) == REAPER_Q16_OK);
    assert(result == INT64_C(131072));
    assert(reaper_q16_sqrt(INT64_C(16384), &result) == REAPER_Q16_OK);
    assert(result == INT64_C(32768));
    assert(reaper_q16_sqrt(INT64_C(0), &result) == REAPER_Q16_OK);
    assert(result == INT64_C(0));
    result = INT64_C(123);
    assert(reaper_q16_sqrt(-INT64_C(1), &result) == REAPER_Q16_DOMAIN_ERROR);
    assert(result == INT64_C(123));
    assert(reaper_q16_sqrt(INT64_MAX, &result) == REAPER_Q16_OK);
    assert(result == INT64_C(777472127993));

    assert(reaper_q16_add(INT64_C(1), INT64_C(2), NULL) == REAPER_Q16_INVALID_ARGUMENT);
    assert(reaper_q16_sub(INT64_C(1), INT64_C(2), NULL) == REAPER_Q16_INVALID_ARGUMENT);
    assert(reaper_q16_mul(INT64_C(1), INT64_C(2), NULL) == REAPER_Q16_INVALID_ARGUMENT);
    assert(reaper_q16_div(INT64_C(1), INT64_C(2), NULL) == REAPER_Q16_INVALID_ARGUMENT);
    assert(reaper_q16_from_ratio(INT64_C(1), INT64_C(2), NULL) == REAPER_Q16_INVALID_ARGUMENT);
    assert(reaper_q16_sqrt(INT64_C(1), NULL) == REAPER_Q16_INVALID_ARGUMENT);
    assert(reaper_q16_status_name(REAPER_Q16_DIVIDE_BY_ZERO)[0] == 'd');
    assert(reaper_q16_status_name((ReaperQ16Status)99)[0] == 'u');
    return 0;
}
