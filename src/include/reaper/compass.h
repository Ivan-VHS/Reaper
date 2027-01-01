#ifndef REAPER_COMPASS_H
#define REAPER_COMPASS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    REAPER_COMPASS_OK = 0,
    REAPER_COMPASS_INVALID_ARGUMENT = 1
} ReaperCompassStatus;

/* Outputs are written only on success. Bearings are degrees clockwise from north. */
ReaperCompassStatus reaper_compass_normalize_degrees(double degrees, double *normalized);
ReaperCompassStatus reaper_compass_angular_difference(
    double source_degrees, double target_degrees, double *difference
);
ReaperCompassStatus reaper_compass_correct_bearing(
    double magnetic_degrees, double declination_degrees,
    double deviation_degrees, double mounting_degrees, double *corrected
);
ReaperCompassStatus reaper_compass_bearing_from_components(
    double east_component, double north_component, double *bearing_degrees
);

#ifdef __cplusplus
}
#endif

#endif
