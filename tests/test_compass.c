#include "reaper/compass.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stddef.h>
#include <math.h>
#include <stdio.h>

int main(void) {
    double value = -777.0;

    assert(reaper_compass_normalize_degrees(370.0, &value) == REAPER_COMPASS_OK);
    assert(fabs(value - 10.0) < 1e-9);
    assert(reaper_compass_normalize_degrees(-10.0, &value) == REAPER_COMPASS_OK);
    assert(fabs(value - 350.0) < 1e-9);
    assert(reaper_compass_normalize_degrees(360.0, &value) == REAPER_COMPASS_OK);
    assert(fabs(value) < 1e-9);

    assert(reaper_compass_angular_difference(350.0, 10.0, &value) == REAPER_COMPASS_OK);
    assert(fabs(value - 20.0) < 1e-9);
    assert(reaper_compass_angular_difference(10.0, 350.0, &value) == REAPER_COMPASS_OK);
    assert(fabs(value + 20.0) < 1e-9);
    assert(reaper_compass_angular_difference(0.0, 180.0, &value) == REAPER_COMPASS_OK);
    assert(fabs(value + 180.0) < 1e-9);

    assert(reaper_compass_correct_bearing(350.0, 20.0, 2.0, -1.0, &value) == REAPER_COMPASS_OK);
    assert(fabs(value - 11.0) < 1e-9);

    assert(reaper_compass_bearing_from_components(1.0, 0.0, &value) == REAPER_COMPASS_OK);
    assert(fabs(value - 90.0) < 1e-9);
    assert(reaper_compass_bearing_from_components(0.0, -1.0, &value) == REAPER_COMPASS_OK);
    assert(fabs(value - 180.0) < 1e-9);

    value = 123.0;
    assert(reaper_compass_normalize_degrees(NAN, &value) == REAPER_COMPASS_INVALID_ARGUMENT);
    assert(value == 123.0);
    assert(reaper_compass_normalize_degrees(1.0, NULL) == REAPER_COMPASS_INVALID_ARGUMENT);
    assert(reaper_compass_bearing_from_components(0.0, 0.0, &value) == REAPER_COMPASS_INVALID_ARGUMENT);
    assert(value == 123.0);
    assert(reaper_compass_bearing_from_components(INFINITY, 1.0, &value) == REAPER_COMPASS_INVALID_ARGUMENT);
    assert(reaper_compass_correct_bearing(1.0, 2.0, NAN, 0.0, &value) == REAPER_COMPASS_INVALID_ARGUMENT);

    puts("Reaper compass C17 tests passed.");
    return 0;
}
