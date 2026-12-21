"""Bearing scales, map rulers and orientation marks."""
from __future__ import annotations

from dataclasses import dataclass

from .common import angular_difference, finite_number, normalize_degrees


@dataclass(slots=True)
class BezelRing:
    offset_degrees: float = 0.0

    def rotate(self, delta_degrees: float) -> float:
        self.offset_degrees = normalize_degrees(
            self.offset_degrees + finite_number(delta_degrees, "bezel rotation")
        )
        return self.offset_degrees

    def read_relative(self, heading_degrees: float) -> float:
        return normalize_degrees(normalize_degrees(heading_degrees) - self.offset_degrees)


@dataclass(frozen=True, slots=True)
class KnurledRim:
    detent_degrees: float = 2.0

    def snap(self, bearing_degrees: float) -> float:
        step = finite_number(self.detent_degrees, "detent", 0.01, 90.0)
        bearing = normalize_degrees(bearing_degrees)
        return normalize_degrees(round(bearing / step) * step)


@dataclass(frozen=True, slots=True)
class CourseLine:
    course_degrees: float = 0.0

    def error_from(self, current_bearing: float, target_course: float | None = None) -> float:
        target = self.course_degrees if target_course is None else target_course
        return angular_difference(current_bearing, target)


@dataclass(frozen=True, slots=True)
class OrientingLines:
    map_meridian_degrees: float = 0.0

    def rotation_to_align(self, map_meridian_bearing: float) -> float:
        return angular_difference(self.map_meridian_degrees, map_meridian_bearing)


@dataclass(frozen=True, slots=True)
class OrientingArrow:
    north_reference_degrees: float = 0.0

    def alignment_error(self, needle_bearing: float) -> float:
        return angular_difference(needle_bearing, self.north_reference_degrees)


@dataclass(frozen=True, slots=True)
class RhumbGrid:
    sectors: tuple[str, ...] = (
        "N", "NE", "E", "SE", "S", "SW", "W", "NW",
    )

    def sector(self, bearing_degrees: float) -> str:
        bearing = normalize_degrees(bearing_degrees)
        width = 360.0 / len(self.sectors)
        index = int((bearing + width / 2.0) // width) % len(self.sectors)
        return self.sectors[index]


@dataclass(frozen=True, slots=True)
class LuminousMarks:
    minimum_ambient_lux: float = 2.0

    def visible(self, ambient_lux: float, charged: bool = True) -> bool:
        lux = finite_number(ambient_lux, "ambient light", 0.0, 200_000.0)
        threshold = finite_number(self.minimum_ambient_lux, "luminous threshold", 0.0, 200_000.0)
        return bool(charged) and lux <= threshold


@dataclass(frozen=True, slots=True)
class DeclinationScale:
    declination_degrees: float = 0.0
    # Positive declination means magnetic north lies east of true north.

    def true_from_magnetic(self, magnetic_bearing: float) -> float:
        return normalize_degrees(normalize_degrees(magnetic_bearing) + finite_number(self.declination_degrees, "declination", -180.0, 180.0))

    def magnetic_from_true(self, true_bearing: float) -> float:
        return normalize_degrees(normalize_degrees(true_bearing) - finite_number(self.declination_degrees, "declination", -180.0, 180.0))


@dataclass(frozen=True, slots=True)
class CoordinateRuler:
    scale_denominator: int = 25_000

    def map_to_ground_meters(self, map_distance_mm: float) -> float:
        distance = finite_number(map_distance_mm, "map distance", 0.0, 1_000_000.0)
        denominator = finite_number(self.scale_denominator, "scale denominator", 1.0, 10_000_000.0)
        return distance * denominator / 1_000.0


@dataclass(frozen=True, slots=True)
class MapScale:
    denominator: int = 25_000

    def map_to_ground_meters(self, map_distance_mm: float) -> float:
        return CoordinateRuler(self.denominator).map_to_ground_meters(map_distance_mm)

    def ground_to_map_millimeters(self, ground_distance_m: float) -> float:
        distance = finite_number(ground_distance_m, "ground distance", 0.0, 1_000_000_000.0)
        denominator = finite_number(self.denominator, "scale denominator", 1.0, 10_000_000.0)
        return distance * 1_000.0 / denominator
