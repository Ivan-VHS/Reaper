"""Optical sighting and alignment components."""
from __future__ import annotations

from dataclasses import dataclass
import math

from .common import CompassError, finite_number, normalize_degrees


@dataclass(frozen=True, slots=True)
class Sight:
    earth_radius_m: float = 6_371_000.0

    def bearing_between(
        self, start_latitude: float, start_longitude: float,
        target_latitude: float, target_longitude: float,
    ) -> float:
        lat1 = math.radians(finite_number(start_latitude, "start latitude", -90.0, 90.0))
        lon1 = math.radians(finite_number(start_longitude, "start longitude", -180.0, 180.0))
        lat2 = math.radians(finite_number(target_latitude, "target latitude", -90.0, 90.0))
        lon2 = math.radians(finite_number(target_longitude, "target longitude", -180.0, 180.0))
        delta_lon = lon2 - lon1
        y = math.sin(delta_lon) * math.cos(lat2)
        x = math.cos(lat1) * math.sin(lat2) - math.sin(lat1) * math.cos(lat2) * math.cos(delta_lon)
        if math.hypot(x, y) <= 1e-12:
            raise CompassError("geographic bearing is undefined for coincident or antipodal points")
        return normalize_degrees(math.degrees(math.atan2(y, x)))


@dataclass(slots=True)
class FrontSight:
    horizontal_offset_mm: float = 0.0

    def adjust(self, delta_mm: float) -> float:
        self.horizontal_offset_mm = finite_number(
            self.horizontal_offset_mm + finite_number(delta_mm, "front sight adjustment"),
            "front sight offset", -100.0, 100.0,
        )
        return self.horizontal_offset_mm


@dataclass(frozen=True, slots=True)
class RearSight:
    alignment_tolerance_degrees: float = 1.0

    def aligned(self, front_bearing: float, rear_bearing: float) -> bool:
        tolerance = finite_number(self.alignment_tolerance_degrees, "sight tolerance", 0.0, 45.0)
        return abs((normalize_degrees(front_bearing) - normalize_degrees(rear_bearing) + 180.0) % 360.0 - 180.0) <= tolerance


@dataclass(frozen=True, slots=True)
class SightingThread:
    angular_offset_degrees: float = 0.0

    def bearing(self, observed_bearing: float) -> float:
        return normalize_degrees(normalize_degrees(observed_bearing) + finite_number(self.angular_offset_degrees, "thread offset", -90.0, 90.0))


@dataclass(frozen=True, slots=True)
class Magnifier:
    magnification: float = 2.0

    def magnify(self, detail_size: float) -> float:
        size = finite_number(detail_size, "detail size", 0.0, 1_000_000.0)
        factor = finite_number(self.magnification, "magnification", 1.0, 20.0)
        return size * factor


@dataclass(frozen=True, slots=True)
class Prism:
    angular_offset_degrees: float = 0.0

    def read_bearing(self, card_bearing: float) -> float:
        return normalize_degrees(normalize_degrees(card_bearing) + finite_number(self.angular_offset_degrees, "prism offset", -45.0, 45.0))


@dataclass(frozen=True, slots=True)
class Diopter:
    tolerance_mm: float = 0.5

    def in_tolerance(self, focus_error_mm: float) -> bool:
        error = abs(finite_number(focus_error_mm, "focus error", -100.0, 100.0))
        tolerance = finite_number(self.tolerance_mm, "diopter tolerance", 0.0, 20.0)
        return error <= tolerance


@dataclass(frozen=True, slots=True)
class BubbleLevel:
    maximum_tilt_degrees: float = 1.5

    def is_level(self, pitch_degrees: float, roll_degrees: float) -> bool:
        pitch = abs(finite_number(pitch_degrees, "pitch", -90.0, 90.0))
        roll = abs(finite_number(roll_degrees, "roll", -90.0, 90.0))
        limit = finite_number(self.maximum_tilt_degrees, "level tolerance", 0.0, 45.0)
        return max(pitch, roll) <= limit
