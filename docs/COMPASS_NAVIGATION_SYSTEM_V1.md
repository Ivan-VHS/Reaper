# Compass Navigation System v1

**Status:** implemented host-side component model and bounded navigation primitives.  
**Owner:** Reaper Language Engineering.  
**Source modules:** reaper.compass, domains/compass/navigation.rpr, src/compass.c.  
**Component registry:** COMPASS_COMPONENTS (COMPASS_COMPONENT_COUNT == 45).

## Purpose and boundary

Compass Navigation gives Reaper one composable model for compass construction, bearing calculation, map alignment, correction, sighting and digital display. The 45 named parts are implemented as concrete Python component types and exposed through a single CompassSystem assembly. The Reaper source module contains pure language-level functions for angle normalization, course error and map-scale conversion. C17 supplies bounded, reusable numeric primitives.

The magnetometer and inclinometer classes process vectors supplied by a host. They do not open device handles, discover sensors, read a physical compass, or install drivers. A host adapter must acquire samples, establish units and coordinate orientation, and pass validated measurements to CompassSystem.measure. The package is not a hardware driver, a navigation safety certification or an autopilot.

## Component families

| Range | Family | Implemented components |
|---:|---|---|
| 1–10 | Housing and protection | CompassCase, CompassPlatform, CompassCover, CompassMirror, SealRing, CoverGlass, LanyardLoop, Lanyard, WristStrap, GimbalMount |
| 11–20 | Magnetic and damping | MagneticNeedle, CompassCard, PivotAxis, JewelBearing, LiquidCapsule, DampingFluid, ExpansionMembrane, Counterweight, NeedleArrestor, ReleaseButton |
| 21–30 | Scales and orientation | BezelRing, KnurledRim, CourseLine, OrientingLines, OrientingArrow, RhumbGrid, LuminousMarks, DeclinationScale, CoordinateRuler, MapScale |
| 31–38 | Sighting and optics | Sight, FrontSight, RearSight, SightingThread, Magnifier, Prism, Diopter, BubbleLevel |
| 39–45 | Correction, electronics and mounting | DeviationMagnets, AdjustmentScrew, Binnacle, Backlight, Magnetometer, Inclinometer, DisplayController |

The machine-readable Python registry retains stable numbering, group ID, component name and implementation class. CompassSystem.components() returns the complete 45-name assembly map.

## Coordinate and correction conventions

- Bearings are degrees clockwise from north and normalized to [0, 360).
- The horizontal vector uses east as its x component and north as its y component. Bearing is atan2(east, north).
- Positive magnetic declination means magnetic north is east of true north; true bearing is magnetic bearing plus declination.
- Deviation and binnacle mounting corrections are signed degree offsets added to the measured magnetic bearing before declination is applied.
- Signed course error is the shortest turn from current bearing to target, in [-180, 180). A 180-degree tie resolves to -180.
- Map-scale conversion uses millimetres on the map and metres on the ground: ground_m = map_mm * denominator / 1000.

Tilt compensation rotates the supplied three-axis field vector using the declared pitch/roll convention in Inclinometer. The Counterweight contributes its configured inclination offset before compensation. The liquid damping model uses a first-order circular blend so that a transition such as 359° → 1° follows the short path through north.

## Python host API

~~~python
from reaper.compass import CompassSystem, DeclinationScale, MapScale
from reaper.compass.electronics import Binnacle, DeviationMagnets

compass = CompassSystem(
    declination_scale=DeclinationScale(4.2),
    deviation_magnets=DeviationMagnets(1.0),
    binnacle=Binnacle(-0.3),
    map_scale=MapScale(25_000),
)

# The host supplies calibrated sensor samples; no device access is implicit.
reading = compass.measure(
    east_field=0.0,
    north_field=48.0,
    up_field=0.0,
    pitch_degrees=0.0,
    roll_degrees=0.0,
)
compass.set_course(90.0)
course_error = compass.course_error()
display = compass.display_state()
ground_distance_m = compass.map_distance_meters(2.0)
~~~

The arrestor holds the last complete reading while locked. Locking before the first measurement fails closed. release_needle() invokes the release button and resumes readings. The accepts_environment helper combines declared case, seal and liquid-capsule limits; these values are component-model limits, not a waterproofing certification.

## Reaper source profile

domains/compass/navigation.rpr exports:
- compass_normalize_degrees(degrees);
- compass_course_error(current, target);
- compass_map_distance_meters(map_mm, scale_denominator).

domains/compass/conformance.rpr is executed through the reference runtime by tests.test_compass. No new grammar keyword or ambient I/O effect is introduced.

## C17 API

Public header: include/reaper/compass.h. Implementation: src/compass.c. The static target is reaper_compass.

- reaper_compass_normalize_degrees
- reaper_compass_angular_difference
- reaper_compass_correct_bearing
- reaper_compass_bearing_from_components

Each function rejects null outputs, non-finite values and inputs outside its documented finite numeric envelope. Outputs are written only on success. A zero horizontal vector has no defined bearing and is rejected. The C17 test target is native-compass-navigation.

## Verification

~~~sh
python -m unittest tests.test_compass -v
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DREAPER_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build -R compass --output-on-failure
python -m reaper --check domains/compass/conformance.rpr
python -m reaper domains/compass/conformance.rpr
~~~

A passing host-model or numeric test proves only those tested software contracts. Device integration, sensor calibration on real hardware, environmental ratings, navigational suitability and native backend parity require separate host/device evidence.
