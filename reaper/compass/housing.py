"""Housing, protection and mounting components of the compass."""
from __future__ import annotations

from dataclasses import dataclass

from .common import CompassError, finite_number


@dataclass(frozen=True, slots=True)
class CompassCase:
    maximum_depth_m: float = 0.0
    minimum_temperature_c: float = -20.0
    maximum_temperature_c: float = 60.0

    def accepts_environment(self, depth_m: float, temperature_c: float, dusty: bool = False) -> bool:
        depth = finite_number(depth_m, "depth", 0.0, 11_000.0)
        temperature = finite_number(temperature_c, "temperature", -100.0, 150.0)
        return depth <= self.maximum_depth_m and self.minimum_temperature_c <= temperature <= self.maximum_temperature_c


@dataclass(frozen=True, slots=True)
class CompassPlatform:
    width_mm: float = 80.0
    height_mm: float = 120.0

    def contains(self, x_mm: float, y_mm: float, margin_mm: float = 0.0) -> bool:
        x = finite_number(x_mm, "x")
        y = finite_number(y_mm, "y")
        margin = finite_number(margin_mm, "margin", 0.0, min(self.width_mm, self.height_mm) / 2.0)
        return margin <= x <= self.width_mm - margin and margin <= y <= self.height_mm - margin


@dataclass(slots=True)
class CompassCover:
    is_open: bool = False

    def open(self) -> None:
        self.is_open = True

    def close(self) -> None:
        self.is_open = False

    @property
    def protects_face(self) -> bool:
        return not self.is_open


@dataclass(frozen=True, slots=True)
class CompassMirror:
    angular_offset_degrees: float = 0.0

    def transfer_bearing(self, observed_bearing: float) -> float:
        from .common import normalize_degrees
        offset = finite_number(self.angular_offset_degrees, "mirror offset")
        return normalize_degrees(finite_number(observed_bearing, "observed bearing") + offset)


@dataclass(frozen=True, slots=True)
class SealRing:
    rated_depth_m: float = 0.0
    dust_protected: bool = False

    def seals(self, depth_m: float, dusty: bool = False) -> bool:
        depth = finite_number(depth_m, "depth", 0.0, 11_000.0)
        return depth <= self.rated_depth_m and (not dusty or self.dust_protected)


@dataclass(frozen=True, slots=True)
class CoverGlass:
    light_transmission: float = 0.94
    scratch_wear: float = 0.0

    def visibility(self) -> float:
        transmission = finite_number(self.light_transmission, "light transmission", 0.0, 1.0)
        wear = finite_number(self.scratch_wear, "scratch wear", 0.0, 1.0)
        return transmission * (1.0 - wear * 0.65)


@dataclass(frozen=True, slots=True)
class LanyardLoop:
    maximum_cord_diameter_mm: float = 4.0

    def accepts(self, cord_diameter_mm: float) -> bool:
        diameter = finite_number(cord_diameter_mm, "cord diameter", 0.0, 100.0)
        return diameter > 0.0 and diameter <= self.maximum_cord_diameter_mm


@dataclass(frozen=True, slots=True)
class Lanyard:
    safe_working_load_n: float = 40.0

    def supports_load(self, load_n: float, safety_factor: float = 2.0) -> bool:
        load = finite_number(load_n, "load", 0.0, 100_000.0)
        factor = finite_number(safety_factor, "safety factor", 1.0, 20.0)
        return load * factor <= self.safe_working_load_n


@dataclass(frozen=True, slots=True)
class WristStrap:
    minimum_circumference_mm: float = 140.0
    maximum_circumference_mm: float = 230.0

    def fits(self, wrist_circumference_mm: float) -> bool:
        circumference = finite_number(wrist_circumference_mm, "wrist circumference", 1.0, 2_000.0)
        return self.minimum_circumference_mm <= circumference <= self.maximum_circumference_mm


@dataclass(frozen=True, slots=True)
class GimbalMount:
    maximum_tilt_degrees: float = 35.0

    def leveling_correction(self, pitch_degrees: float, roll_degrees: float) -> tuple[float, float]:
        pitch = finite_number(pitch_degrees, "pitch", -90.0, 90.0)
        roll = finite_number(roll_degrees, "roll", -90.0, 90.0)
        if max(abs(pitch), abs(roll)) > self.maximum_tilt_degrees:
            raise CompassError("gimbal tilt exceeds its declared travel")
        return -pitch, -roll
