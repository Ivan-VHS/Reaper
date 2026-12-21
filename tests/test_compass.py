from __future__ import annotations

from pathlib import Path
import unittest

from reaper.compass import (
    COMPASS_COMPONENTS,
    COMPASS_COMPONENT_COUNT,
    AdjustmentScrew,
    Backlight,
    CompassCard,
    CompassCover,
    CompassError,
    CompassSystem,
    CoordinateRuler,
    DampingFluid,
    DeclinationScale,
    DeviationMagnets,
    Inclinometer,
    Magnetometer,
    MapScale,
    RhumbGrid,
    Sight,
    BubbleLevel,
    bearing_from_components,
    normalize_degrees,
)
from reaper.compass.electronics import Binnacle
from reaper.runtime import Interpreter


ROOT = Path(__file__).resolve().parents[1]


class CompassRegistryTests(unittest.TestCase):
    def test_all_45_physical_parts_have_a_concrete_component_type(self) -> None:
        self.assertEqual(COMPASS_COMPONENT_COUNT, 45)
        self.assertEqual([item.number for item in COMPASS_COMPONENTS], list(range(1, 46)))
        self.assertEqual(
            [sum(item.group == group for item in COMPASS_COMPONENTS)
             for group in ("housing", "magnetic", "scales", "sighting", "electronics")],
            [10, 10, 10, 8, 7],
        )
        for item in COMPASS_COMPONENTS:
            with self.subTest(component=item.name):
                self.assertTrue(item.implementation().__class__.__name__)

    def test_composed_system_contains_every_registered_component(self) -> None:
        compass = CompassSystem()
        self.assertEqual(len(compass.components()), 45)
        self.assertEqual(set(compass.components()), {item.name for item in COMPASS_COMPONENTS})


class CompassGeometryTests(unittest.TestCase):
    def test_degrees_and_cardinal_geometry(self) -> None:
        self.assertEqual(normalize_degrees(-10), 350)
        self.assertEqual(normalize_degrees(360), 0)
        self.assertAlmostEqual(bearing_from_components(1, 0), 90)
        with self.assertRaises(CompassError):
            bearing_from_components(0, 0)
        with self.assertRaises(CompassError):
            normalize_degrees(float("nan"))

    def test_card_and_rhumb_grid_are_consistent(self) -> None:
        card = CompassCard()
        self.assertEqual(card.direction_for(0), "N")
        self.assertEqual(card.direction_for(90), "E")
        self.assertEqual(RhumbGrid().sector(180), "S")


class CompassNavigationTests(unittest.TestCase):
    def test_corrections_and_true_north_are_composed(self) -> None:
        compass = CompassSystem(
            deviation_magnets=DeviationMagnets(2.0),
            binnacle=Binnacle(-1.0),
            declination_scale=DeclinationScale(10.0),
            damping_fluid=DampingFluid(0.01),
        )
        reading = compass.measure(0.0, 1.0, elapsed_seconds=1.0)
        self.assertAlmostEqual(reading.magnetic_bearing, 0.0)
        self.assertAlmostEqual(reading.corrected_bearing, 1.0)
        self.assertAlmostEqual(reading.true_bearing, 11.0)
        self.assertEqual(reading.cardinal, "N")

    def test_damping_uses_the_short_angular_path(self) -> None:
        fluid = DampingFluid(time_constant_seconds=0.1)
        smoothed = fluid.smooth(359.0, 1.0, 0.1)
        self.assertGreater(smoothed, 0.0)
        self.assertLess(smoothed, 1.0)

    def test_locked_needle_holds_last_reading_until_release(self) -> None:
        compass = CompassSystem(damping_fluid=DampingFluid(0.001))
        first = compass.measure(0.0, 1.0, elapsed_seconds=1.0)
        compass.lock_needle()
        held = compass.measure(1.0, 0.0, elapsed_seconds=1.0)
        self.assertEqual(held, first)
        compass.release_needle()
        moved = compass.measure(1.0, 0.0, elapsed_seconds=1.0)
        self.assertAlmostEqual(moved.true_bearing, 90.0)

    def test_lock_before_first_measurement_fails_closed(self) -> None:
        compass = CompassSystem()
        compass.lock_needle()
        with self.assertRaises(CompassError):
            compass.measure(0.0, 1.0)

    def test_map_scale_course_and_geographic_sighting(self) -> None:
        self.assertEqual(MapScale(25000).map_to_ground_meters(2), 50)
        self.assertEqual(MapScale(25000).ground_to_map_millimeters(50), 2)
        self.assertEqual(CoordinateRuler(50000).map_to_ground_meters(1), 50)
        self.assertAlmostEqual(Sight().bearing_between(0, 0, 0, 1), 90, places=6)
        compass = CompassSystem()
        compass.set_course(10)
        self.assertAlmostEqual(compass.course_error(350), 20)

    def test_tilt_range_and_sensor_calibration_are_bounded(self) -> None:
        self.assertEqual(Magnetometer().calibrate(1, 2, 3), (1.0, 2.0, 3.0))
        self.assertEqual(Inclinometer().heading(0, 1, 0, 0, 30), 0)
        with self.assertRaises(CompassError):
            Inclinometer(maximum_tilt_degrees=20).heading(0, 1, 0, 0, 21)
        with self.assertRaises(CompassError):
            Magnetometer().calibrate(float("inf"), 1, 0)

    def test_display_and_component_adjustments(self) -> None:
        cover = CompassCover()
        self.assertTrue(cover.protects_face)
        cover.open()
        self.assertFalse(cover.protects_face)
        screw = AdjustmentScrew()
        self.assertEqual(screw.turn(2), 4)
        with self.assertRaises(CompassError):
            screw.turn(100)
        backlight = Backlight()
        backlight.set_level(0.7)
        self.assertEqual(backlight.brightness_for(1), 0.7)
        self.assertEqual(backlight.brightness_for(100), 0.0)
        self.assertTrue(BubbleLevel().is_level(1, -1))


class CompassLanguageConformanceTests(unittest.TestCase):
    def test_reaper_source_contract_runs_on_reference_runtime(self) -> None:
        path = ROOT / "domains" / "compass" / "conformance.rpr"
        output: list[str] = []
        Interpreter(output=output.append).run(
            path.read_text(encoding="utf-8"),
            filename=str(path),
        )
        self.assertEqual(output, ["COMPASS_NAVIGATION_V1:PASS"])


if __name__ == "__main__":
    unittest.main()
