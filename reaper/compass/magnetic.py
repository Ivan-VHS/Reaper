"""Needle, card, pivot, liquid damping and arrestor mechanisms."""
from __future__ import annotations

from dataclasses import dataclass, field
import math

from .common import CompassError, bearing_from_components, circular_blend, finite_number, normalize_degrees


@dataclass(frozen=True, slots=True)
class MagneticNeedle:
    polarity: str = "north-seeking"

    def heading(self, east: float, north: float) -> float:
        return bearing_from_components(east, north)


@dataclass(frozen=True, slots=True)
class CompassCard:
    sectors: tuple[str, ...] = (
        "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE",
        "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW",
    )

    def direction_for(self, bearing_degrees: float) -> str:
        bearing = normalize_degrees(bearing_degrees)
        index = int((bearing + 11.25) // 22.5) % len(self.sectors)
        return self.sectors[index]


@dataclass(frozen=True, slots=True)
class PivotAxis:
    minimum_span_mm: float = 0.1

    def bearing_between(
        self, origin_east_mm: float, origin_north_mm: float,
        target_east_mm: float, target_north_mm: float,
    ) -> float:
        east_delta = finite_number(target_east_mm, "target east") - finite_number(origin_east_mm, "origin east")
        north_delta = finite_number(target_north_mm, "target north") - finite_number(origin_north_mm, "origin north")
        if math.hypot(east_delta, north_delta) < self.minimum_span_mm:
            raise CompassError("pivot bearing requires two distinct points")
        return bearing_from_components(east_delta, north_delta)


@dataclass(frozen=True, slots=True)
class JewelBearing:
    friction_coefficient: float = 0.02

    def transmitted_torque(self, input_torque: float) -> float:
        torque = finite_number(input_torque, "input torque", 0.0, 1_000_000.0)
        friction = finite_number(self.friction_coefficient, "friction coefficient", 0.0, 1.0)
        return torque * (1.0 - friction)


@dataclass(frozen=True, slots=True)
class LiquidCapsule:
    maximum_depth_m: float = 10.0
    minimum_temperature_c: float = -20.0
    maximum_temperature_c: float = 60.0

    def within_limits(self, depth_m: float, temperature_c: float) -> bool:
        depth = finite_number(depth_m, "capsule depth", 0.0, 11_000.0)
        temperature = finite_number(temperature_c, "capsule temperature", -100.0, 150.0)
        return depth <= self.maximum_depth_m and self.minimum_temperature_c <= temperature <= self.maximum_temperature_c


@dataclass(frozen=True, slots=True)
class DampingFluid:
    time_constant_seconds: float = 0.45

    def blend_factor(self, elapsed_seconds: float) -> float:
        elapsed = finite_number(elapsed_seconds, "elapsed time", 0.0, 3_600.0)
        tau = finite_number(self.time_constant_seconds, "time constant", 0.001, 600.0)
        return 1.0 - math.exp(-elapsed / tau)

    def smooth(self, previous_degrees: float, current_degrees: float, elapsed_seconds: float) -> float:
        return circular_blend(previous_degrees, current_degrees, self.blend_factor(elapsed_seconds))


@dataclass(frozen=True, slots=True)
class ExpansionMembrane:
    reference_temperature_c: float = 20.0
    reference_volume_ml: float = 8.0
    expansion_per_degree: float = 0.0008
    minimum_volume_ml: float = 5.0
    maximum_volume_ml: float = 12.0

    def compensated_volume(self, temperature_c: float) -> float:
        temperature = finite_number(temperature_c, "temperature", -100.0, 150.0)
        coefficient = finite_number(self.expansion_per_degree, "expansion coefficient", 0.0, 0.01)
        volume = self.reference_volume_ml * (1.0 + coefficient * (temperature - self.reference_temperature_c))
        if not self.minimum_volume_ml <= volume <= self.maximum_volume_ml:
            raise CompassError("capsule expansion exceeds membrane compensation range")
        return volume


@dataclass(frozen=True, slots=True)
class Counterweight:
    mass_grams: float = 1.0
    arm_millimeters: float = 3.0
    balance_offset_degrees: float = 0.0

    def balancing_moment_gram_mm(self) -> float:
        mass = finite_number(self.mass_grams, "counterweight mass", 0.0, 10_000.0)
        arm = finite_number(self.arm_millimeters, "counterweight arm", 0.0, 1_000.0)
        return mass * arm

    def correct_inclination(self, inclination_degrees: float) -> float:
        inclination = finite_number(inclination_degrees, "inclination", -90.0, 90.0)
        offset = finite_number(self.balance_offset_degrees, "balance offset", -45.0, 45.0)
        return max(-90.0, min(90.0, inclination - offset))


@dataclass(slots=True)
class NeedleArrestor:
    locked: bool = False
    held_bearing: float | None = None

    def lock(self, bearing_degrees: float | None = None) -> None:
        if bearing_degrees is not None:
            self.held_bearing = normalize_degrees(bearing_degrees)
        self.locked = True

    def unlock(self) -> None:
        self.locked = False

    def apply(self, bearing_degrees: float) -> float:
        current = normalize_degrees(bearing_degrees)
        if self.locked:
            if self.held_bearing is None:
                raise CompassError("needle arrestor is locked before a heading was captured")
            return self.held_bearing
        self.held_bearing = current
        return current


@dataclass(frozen=True, slots=True)
class ReleaseButton:
    def press(self, arrestor: NeedleArrestor) -> None:
        if not isinstance(arrestor, NeedleArrestor):
            raise CompassError("release button requires a needle arrestor")
        arrestor.unlock()
