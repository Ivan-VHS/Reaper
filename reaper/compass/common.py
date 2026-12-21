"""Shared compass geometry, validation and immutable reading records."""
from __future__ import annotations

from dataclasses import dataclass
import math
from typing import Any


class CompassError(ValueError):
    """Invalid compass input or an operation outside its declared bounds."""


def finite_number(
    value: Any,
    name: str,
    minimum: float = -1_000_000_000.0,
    maximum: float = 1_000_000_000.0,
) -> float:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise CompassError(f"{name} must be a finite number")
    result = float(value)
    if not math.isfinite(result) or result < minimum or result > maximum:
        raise CompassError(f"{name} must be between {minimum} and {maximum}")
    return result


def normalize_degrees(degrees: float) -> float:
    value = finite_number(degrees, "degrees")
    result = value % 360.0
    return 0.0 if math.isclose(result, 360.0, abs_tol=1e-12) else result


def angular_difference(source_degrees: float, target_degrees: float) -> float:
    """Return the signed shortest turn from source to target in [-180, 180)."""
    source = normalize_degrees(source_degrees)
    target = normalize_degrees(target_degrees)
    return (target - source + 180.0) % 360.0 - 180.0


def bearing_from_components(east: float, north: float) -> float:
    """Calculate clockwise-from-north bearing from east/north vector components."""
    east_value = finite_number(east, "east component")
    north_value = finite_number(north, "north component")
    if math.hypot(east_value, north_value) <= 1e-12:
        raise CompassError("bearing is undefined for a zero horizontal vector")
    return normalize_degrees(math.degrees(math.atan2(east_value, north_value)))


def circular_blend(previous: float, current: float, alpha: float) -> float:
    factor = finite_number(alpha, "alpha", 0.0, 1.0)
    return normalize_degrees(normalize_degrees(previous) + angular_difference(previous, current) * factor)


@dataclass(frozen=True, slots=True)
class HeadingReading:
    magnetic_bearing: float
    corrected_bearing: float
    true_bearing: float
    cardinal: str
    pitch_degrees: float
    roll_degrees: float
    stable: bool = True

    def as_dict(self) -> dict[str, float | str | bool]:
        return {
            "magnetic_bearing": self.magnetic_bearing,
            "corrected_bearing": self.corrected_bearing,
            "true_bearing": self.true_bearing,
            "cardinal": self.cardinal,
            "pitch_degrees": self.pitch_degrees,
            "roll_degrees": self.roll_degrees,
            "stable": self.stable,
        }
