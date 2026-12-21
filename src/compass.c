#include "reaper/compass.h"

#include <stddef.h>

#include <math.h>

#define REAPER_COMPASS_MAX_INPUT 1000000000.0
#define REAPER_COMPASS_ZERO_VECTOR 1e-12

static int finite_input(double value) {
    return isfinite(value) && value >= -REAPER_COMPASS_MAX_INPUT &&
           value <= REAPER_COMPASS_MAX_INPUT;
}

static double normalize_unchecked(double degrees) {
    double normalized = fmod(degrees, 360.0);
    if (normalized < 0.0) normalized += 360.0;
    if (normalized >= 360.0) normalized = 0.0;
    return normalized;
}

ReaperCompassStatus reaper_compass_normalize_degrees(double degrees, double *normalized) {
    if (normalized == NULL || !finite_input(degrees)) return REAPER_COMPASS_INVALID_ARGUMENT;
    *normalized = normalize_unchecked(degrees);
    return REAPER_COMPASS_OK;
}

ReaperCompassStatus reaper_compass_angular_difference(
    double source_degrees, double target_degrees, double *difference
) {
    double source;
    double target;
    double result;
    if (difference == NULL || !finite_input(source_degrees) || !finite_input(target_degrees))
        return REAPER_COMPASS_INVALID_ARGUMENT;
    source = normalize_unchecked(source_degrees);
    target = normalize_unchecked(target_degrees);
    result = fmod(target - source + 540.0, 360.0) - 180.0;
    if (result >= 180.0) result -= 360.0;
    *difference = result;
    return REAPER_COMPASS_OK;
}

ReaperCompassStatus reaper_compass_correct_bearing(
    double magnetic_degrees, double declination_degrees,
    double deviation_degrees, double mounting_degrees, double *corrected
) {
    double total;
    if (corrected == NULL || !finite_input(magnetic_degrees) ||
        !finite_input(declination_degrees) || !finite_input(deviation_degrees) ||
        !finite_input(mounting_degrees)) return REAPER_COMPASS_INVALID_ARGUMENT;
    total = magnetic_degrees + declination_degrees + deviation_degrees + mounting_degrees;
    if (!isfinite(total) || !finite_input(total)) return REAPER_COMPASS_INVALID_ARGUMENT;
    *corrected = normalize_unchecked(total);
    return REAPER_COMPASS_OK;
}

ReaperCompassStatus reaper_compass_bearing_from_components(
    double east_component, double north_component, double *bearing_degrees
) {
    if (bearing_degrees == NULL || !finite_input(east_component) || !finite_input(north_component))
        return REAPER_COMPASS_INVALID_ARGUMENT;
    if (hypot(east_component, north_component) <= REAPER_COMPASS_ZERO_VECTOR)
        return REAPER_COMPASS_INVALID_ARGUMENT;
    *bearing_degrees = normalize_unchecked(atan2(east_component, north_component) * (180.0 / acos(-1.0)));
    return REAPER_COMPASS_OK;
}
