"""Reaper Compass Navigation System v1.

The package provides pure navigation calculations and bounded host-side
component models. Physical sensor acquisition and device access are external.
"""
from __future__ import annotations

from dataclasses import dataclass
from typing import Type

from .common import (
    CompassError, HeadingReading, angular_difference, bearing_from_components,
    circular_blend, finite_number, normalize_degrees,
)
from .electronics import (
    AdjustmentScrew, Backlight, Binnacle, DeviationMagnets, DisplayController,
    Inclinometer, Magnetometer,
)
from .housing import (
    CompassCase, CompassCover, CompassMirror, CompassPlatform, CoverGlass,
    GimbalMount, Lanyard, LanyardLoop, SealRing, WristStrap,
)
from .magnetic import (
    CompassCard, Counterweight, DampingFluid, ExpansionMembrane, JewelBearing,
    LiquidCapsule, MagneticNeedle, NeedleArrestor, PivotAxis, ReleaseButton,
)
from .scales import (
    BezelRing, CoordinateRuler, CourseLine, DeclinationScale, KnurledRim,
    LuminousMarks, MapScale, OrientingArrow, OrientingLines, RhumbGrid,
)
from .sighting import (
    BubbleLevel, Diopter, FrontSight, Magnifier, Prism, RearSight, Sight,
    SightingThread,
)
from .system import CompassSystem


@dataclass(frozen=True, slots=True)
class ComponentSpec:
    number: int
    group: str
    name: str
    implementation: Type[object]


COMPASS_COMPONENTS: tuple[ComponentSpec, ...] = (
    ComponentSpec(1, "housing", "case", CompassCase),
    ComponentSpec(2, "housing", "platform", CompassPlatform),
    ComponentSpec(3, "housing", "cover", CompassCover),
    ComponentSpec(4, "housing", "mirror", CompassMirror),
    ComponentSpec(5, "housing", "seal-ring", SealRing),
    ComponentSpec(6, "housing", "cover-glass", CoverGlass),
    ComponentSpec(7, "housing", "lanyard-loop", LanyardLoop),
    ComponentSpec(8, "housing", "lanyard", Lanyard),
    ComponentSpec(9, "housing", "wrist-strap", WristStrap),
    ComponentSpec(10, "housing", "gimbal-mount", GimbalMount),
    ComponentSpec(11, "magnetic", "magnetic-needle", MagneticNeedle),
    ComponentSpec(12, "magnetic", "compass-card", CompassCard),
    ComponentSpec(13, "magnetic", "pivot-axis", PivotAxis),
    ComponentSpec(14, "magnetic", "jewel-bearing", JewelBearing),
    ComponentSpec(15, "magnetic", "liquid-capsule", LiquidCapsule),
    ComponentSpec(16, "magnetic", "damping-fluid", DampingFluid),
    ComponentSpec(17, "magnetic", "expansion-membrane", ExpansionMembrane),
    ComponentSpec(18, "magnetic", "counterweight", Counterweight),
    ComponentSpec(19, "magnetic", "needle-arrestor", NeedleArrestor),
    ComponentSpec(20, "magnetic", "release-button", ReleaseButton),
    ComponentSpec(21, "scales", "bezel-ring", BezelRing),
    ComponentSpec(22, "scales", "knurled-rim", KnurledRim),
    ComponentSpec(23, "scales", "course-line", CourseLine),
    ComponentSpec(24, "scales", "orienting-lines", OrientingLines),
    ComponentSpec(25, "scales", "orienting-arrow", OrientingArrow),
    ComponentSpec(26, "scales", "rhumb-grid", RhumbGrid),
    ComponentSpec(27, "scales", "luminous-marks", LuminousMarks),
    ComponentSpec(28, "scales", "declination-scale", DeclinationScale),
    ComponentSpec(29, "scales", "coordinate-ruler", CoordinateRuler),
    ComponentSpec(30, "scales", "map-scale", MapScale),
    ComponentSpec(31, "sighting", "sight", Sight),
    ComponentSpec(32, "sighting", "front-sight", FrontSight),
    ComponentSpec(33, "sighting", "rear-sight", RearSight),
    ComponentSpec(34, "sighting", "sighting-thread", SightingThread),
    ComponentSpec(35, "sighting", "magnifier", Magnifier),
    ComponentSpec(36, "sighting", "prism", Prism),
    ComponentSpec(37, "sighting", "diopter", Diopter),
    ComponentSpec(38, "sighting", "bubble-level", BubbleLevel),
    ComponentSpec(39, "electronics", "deviation-magnets", DeviationMagnets),
    ComponentSpec(40, "electronics", "adjustment-screw", AdjustmentScrew),
    ComponentSpec(41, "electronics", "binnacle", Binnacle),
    ComponentSpec(42, "electronics", "backlight", Backlight),
    ComponentSpec(43, "electronics", "magnetometer", Magnetometer),
    ComponentSpec(44, "electronics", "inclinometer", Inclinometer),
    ComponentSpec(45, "electronics", "display-controller", DisplayController),
)
COMPASS_COMPONENT_COUNT = len(COMPASS_COMPONENTS)

__all__ = [
    "AdjustmentScrew", "Backlight", "BezelRing", "Binnacle", "BubbleLevel",
    "COMPASS_COMPONENTS", "COMPASS_COMPONENT_COUNT", "CompassCard", "CompassCase",
    "CompassCover", "CompassError", "CompassMirror", "CompassPlatform",
    "CompassSystem", "ComponentSpec", "CoordinateRuler", "Counterweight",
    "CourseLine", "CoverGlass", "DampingFluid", "DeclinationScale",
    "DeviationMagnets", "Diopter", "DisplayController", "ExpansionMembrane",
    "FrontSight", "GimbalMount", "HeadingReading", "Inclinometer", "JewelBearing",
    "KnurledRim", "Lanyard", "LanyardLoop", "LiquidCapsule", "LuminousMarks",
    "Magnetometer", "Magnifier", "MagneticNeedle", "MapScale", "NeedleArrestor",
    "OrientingArrow", "OrientingLines", "PivotAxis", "Prism", "RearSight",
    "ReleaseButton", "RhumbGrid", "SealRing", "Sight", "SightingThread",
    "WristStrap", "angular_difference", "bearing_from_components", "circular_blend",
    "finite_number", "normalize_degrees",
]
