"""Correction, sensor-input and display components for host integrations."""
from __future__ import annotations

from dataclasses import dataclass
import math

from .common import CompassError, HeadingReading, finite_number, normalize_degrees


@dataclass(frozen=True, slots=True)
class DeviationMagnets:
    correction_degrees: float = 0.0

    def correct(self, magnetic_bearing: float) -> float:
        correction = finite_number(self.correction_degrees, "deviation correction", -180.0, 180.0)
        return normalize_degrees(normalize_degrees(magnetic_bearing) + correction)


@dataclass(slots=True)
class AdjustmentScrew:
    position_degrees: float = 0.0
    minimum_degrees: float = -45.0
    maximum_degrees: float = 45.0
    degrees_per_turn: float = 2.0

    def turn(self, turns: float) -> float:
        delta_turns = finite_number(turns, "screw turns", -10_000.0, 10_000.0)
        step = finite_number(self.degrees_per_turn, "degrees per turn", 0.001, 360.0)
        next_position = self.position_degrees + delta_turns * step
        self.position_degrees = finite_number(next_position, "screw position", self.minimum_degrees, self.maximum_degrees)
        return self.position_degrees


@dataclass(frozen=True, slots=True)
class Binnacle:
    mounting_error_degrees: float = 0.0

    def correct_mounting(self, bearing_degrees: float) -> float:
        error = finite_number(self.mounting_error_degrees, "mounting error", -180.0, 180.0)
        return normalize_degrees(normalize_degrees(bearing_degrees) + error)


@dataclass(slots=True)
class Backlight:
    level: float = 0.0
    enabled: bool = False

    def set_level(self, level: float) -> float:
        self.level = finite_number(level, "backlight level", 0.0, 1.0)
        self.enabled = self.level > 0.0
        return self.level

    def brightness_for(self, ambient_lux: float) -> float:
        lux = finite_number(ambient_lux, "ambient light", 0.0, 200_000.0)
        return self.level if self.enabled and lux < 20.0 else 0.0


@dataclass(frozen=True, slots=True)
class Magnetometer:
    hard_iron_offset: tuple[float, float, float] = (0.0, 0.0, 0.0)
    soft_iron_matrix: tuple[tuple[float, float, float], ...] = (
        (1.0, 0.0, 0.0),
        (0.0, 1.0, 0.0),
        (0.0, 0.0, 1.0),
    )

    def calibrate(self, east: float, north: float, up: float = 0.0) -> tuple[float, float, float]:
        vector = tuple(finite_number(value, name) for value, name in (
            (east, "east field"), (north, "north field"), (up, "up field")
        ))
        if len(self.hard_iron_offset) != 3 or len(self.soft_iron_matrix) != 3 or any(len(row) != 3 for row in self.soft_iron_matrix):
            raise CompassError("magnetometer calibration must be a 3x3 matrix and 3D offset")
        centered = tuple(vector[i] - finite_number(self.hard_iron_offset[i], "hard-iron offset") for i in range(3))
        corrected = []
        for row in self.soft_iron_matrix:
            corrected.append(sum(finite_number(row[i], "soft-iron coefficient", -100.0, 100.0) * centered[i] for i in range(3)))
        return tuple(corrected)  # type: ignore[return-value]


@dataclass(frozen=True, slots=True)
class Inclinometer:
    maximum_tilt_degrees: float = 89.0

    def horizontal_components(
        self, east: float, north: float, up: float = 0.0,
        pitch_degrees: float = 0.0, roll_degrees: float = 0.0,
    ) -> tuple[float, float]:
        east_value = finite_number(east, "east field")
        north_value = finite_number(north, "north field")
        up_value = finite_number(up, "up field")
        pitch = finite_number(pitch_degrees, "pitch", -90.0, 90.0)
        roll = finite_number(roll_degrees, "roll", -90.0, 90.0)
        limit = finite_number(self.maximum_tilt_degrees, "maximum tilt", 0.0, 90.0)
        if max(abs(pitch), abs(roll)) > limit:
            raise CompassError("tilt exceeds inclinometer compensation range")
        pitch_radians = math.radians(pitch)
        roll_radians = math.radians(roll)
        east_horizontal = east_value * math.cos(pitch_radians) + (
            north_value * math.sin(roll_radians) + up_value * math.cos(roll_radians)
        ) * math.sin(pitch_radians)
        north_horizontal = north_value * math.cos(roll_radians) - up_value * math.sin(roll_radians)
        if math.hypot(east_horizontal, north_horizontal) <= 1e-12:
            raise CompassError("tilt compensation produced a zero horizontal field")
        return east_horizontal, north_horizontal

    def heading(
        self, east: float, north: float, up: float = 0.0,
        pitch_degrees: float = 0.0, roll_degrees: float = 0.0,
    ) -> float:
        from .common import bearing_from_components
        horizontal = self.horizontal_components(east, north, up, pitch_degrees, roll_degrees)
        return bearing_from_components(*horizontal)


@dataclass(frozen=True, slots=True)
class DisplayController:
    decimal_places: int = 1

    def render(self, reading: HeadingReading) -> dict[str, float | str | bool]:
        places = int(finite_number(self.decimal_places, "decimal places", 0.0, 3.0))
        return {
            "heading": round(reading.true_bearing, places),
            "magnetic": round(reading.magnetic_bearing, places),
            "cardinal": reading.cardinal,
            "pitch": round(reading.pitch_degrees, places),
            "roll": round(reading.roll_degrees, places),
            "stable": reading.stable,
        }
