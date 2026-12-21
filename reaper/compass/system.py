"""Composable compass assembly exposing all 45 named component models."""
from __future__ import annotations

from dataclasses import dataclass, field

from .common import CompassError, HeadingReading, finite_number, normalize_degrees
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


@dataclass(slots=True)
class CompassSystem:
    # 1–10: housing and protection
    case: CompassCase = field(default_factory=CompassCase)
    platform: CompassPlatform = field(default_factory=CompassPlatform)
    cover: CompassCover = field(default_factory=CompassCover)
    mirror: CompassMirror = field(default_factory=CompassMirror)
    seal_ring: SealRing = field(default_factory=SealRing)
    cover_glass: CoverGlass = field(default_factory=CoverGlass)
    lanyard_loop: LanyardLoop = field(default_factory=LanyardLoop)
    lanyard: Lanyard = field(default_factory=Lanyard)
    wrist_strap: WristStrap = field(default_factory=WristStrap)
    gimbal_mount: GimbalMount = field(default_factory=GimbalMount)

    # 11–20: magnetic and damping assembly
    needle: MagneticNeedle = field(default_factory=MagneticNeedle)
    card: CompassCard = field(default_factory=CompassCard)
    pivot_axis: PivotAxis = field(default_factory=PivotAxis)
    jewel_bearing: JewelBearing = field(default_factory=JewelBearing)
    liquid_capsule: LiquidCapsule = field(default_factory=LiquidCapsule)
    damping_fluid: DampingFluid = field(default_factory=DampingFluid)
    expansion_membrane: ExpansionMembrane = field(default_factory=ExpansionMembrane)
    counterweight: Counterweight = field(default_factory=Counterweight)
    arrestor: NeedleArrestor = field(default_factory=NeedleArrestor)
    release_button: ReleaseButton = field(default_factory=ReleaseButton)

    # 21–30: scales and orientation marks
    bezel: BezelRing = field(default_factory=BezelRing)
    knurled_rim: KnurledRim = field(default_factory=KnurledRim)
    course_line: CourseLine = field(default_factory=CourseLine)
    orienting_lines: OrientingLines = field(default_factory=OrientingLines)
    orienting_arrow: OrientingArrow = field(default_factory=OrientingArrow)
    rhumb_grid: RhumbGrid = field(default_factory=RhumbGrid)
    luminous_marks: LuminousMarks = field(default_factory=LuminousMarks)
    declination_scale: DeclinationScale = field(default_factory=DeclinationScale)
    coordinate_ruler: CoordinateRuler = field(default_factory=CoordinateRuler)
    map_scale: MapScale = field(default_factory=MapScale)

    # 31–38: sighting and optics
    sight: Sight = field(default_factory=Sight)
    front_sight: FrontSight = field(default_factory=FrontSight)
    rear_sight: RearSight = field(default_factory=RearSight)
    sighting_thread: SightingThread = field(default_factory=SightingThread)
    magnifier: Magnifier = field(default_factory=Magnifier)
    prism: Prism = field(default_factory=Prism)
    diopter: Diopter = field(default_factory=Diopter)
    bubble_level: BubbleLevel = field(default_factory=BubbleLevel)

    # 39–45: correction, electronics and installation
    deviation_magnets: DeviationMagnets = field(default_factory=DeviationMagnets)
    adjustment_screw: AdjustmentScrew = field(default_factory=AdjustmentScrew)
    binnacle: Binnacle = field(default_factory=Binnacle)
    backlight: Backlight = field(default_factory=Backlight)
    magnetometer: Magnetometer = field(default_factory=Magnetometer)
    inclinometer: Inclinometer = field(default_factory=Inclinometer)
    display: DisplayController = field(default_factory=DisplayController)

    _last_reading: HeadingReading | None = field(default=None, init=False, repr=False)
    _target_course: float | None = field(default=None, init=False, repr=False)

    def components(self) -> dict[str, object]:
        """Return the complete stable component-name to instance mapping."""
        return {
            "case": self.case, "platform": self.platform, "cover": self.cover,
            "mirror": self.mirror, "seal-ring": self.seal_ring,
            "cover-glass": self.cover_glass, "lanyard-loop": self.lanyard_loop,
            "lanyard": self.lanyard, "wrist-strap": self.wrist_strap,
            "gimbal-mount": self.gimbal_mount, "magnetic-needle": self.needle,
            "compass-card": self.card, "pivot-axis": self.pivot_axis,
            "jewel-bearing": self.jewel_bearing, "liquid-capsule": self.liquid_capsule,
            "damping-fluid": self.damping_fluid, "expansion-membrane": self.expansion_membrane,
            "counterweight": self.counterweight, "needle-arrestor": self.arrestor,
            "release-button": self.release_button, "bezel-ring": self.bezel,
            "knurled-rim": self.knurled_rim, "course-line": self.course_line,
            "orienting-lines": self.orienting_lines, "orienting-arrow": self.orienting_arrow,
            "rhumb-grid": self.rhumb_grid, "luminous-marks": self.luminous_marks,
            "declination-scale": self.declination_scale, "coordinate-ruler": self.coordinate_ruler,
            "map-scale": self.map_scale, "sight": self.sight, "front-sight": self.front_sight,
            "rear-sight": self.rear_sight, "sighting-thread": self.sighting_thread,
            "magnifier": self.magnifier, "prism": self.prism, "diopter": self.diopter,
            "bubble-level": self.bubble_level, "deviation-magnets": self.deviation_magnets,
            "adjustment-screw": self.adjustment_screw, "binnacle": self.binnacle,
            "backlight": self.backlight, "magnetometer": self.magnetometer,
            "inclinometer": self.inclinometer, "display-controller": self.display,
        }

    def accepts_environment(self, depth_m: float, temperature_c: float, dusty: bool = False) -> bool:
        return (
            self.case.accepts_environment(depth_m, temperature_c, dusty)
            and self.seal_ring.seals(depth_m, dusty)
            and self.liquid_capsule.within_limits(depth_m, temperature_c)
        )

    def measure(
        self,
        east_field: float,
        north_field: float,
        up_field: float = 0.0,
        pitch_degrees: float = 0.0,
        roll_degrees: float = 0.0,
        elapsed_seconds: float = 0.25,
    ) -> HeadingReading:
        elapsed = finite_number(elapsed_seconds, "elapsed time", 0.0, 3_600.0)
        if self.arrestor.locked:
            if self._last_reading is None:
                raise CompassError("cannot read a locked needle before the first measurement")
            return self._last_reading

        corrected_pitch = self.counterweight.correct_inclination(pitch_degrees)
        calibrated = self.magnetometer.calibrate(east_field, north_field, up_field)
        east_horizontal, north_horizontal = self.inclinometer.horizontal_components(
            *calibrated, pitch_degrees=corrected_pitch, roll_degrees=roll_degrees
        )
        magnetic = self.needle.heading(east_horizontal, north_horizontal)
        corrected = self.binnacle.correct_mounting(self.deviation_magnets.correct(magnetic))
        true_bearing = self.declination_scale.true_from_magnetic(corrected)
        if self._last_reading is not None:
            true_bearing = self.damping_fluid.smooth(
                self._last_reading.true_bearing, true_bearing, elapsed
            )
        true_bearing = self.arrestor.apply(true_bearing)
        corrected_smoothed = normalize_degrees(
            true_bearing - self.declination_scale.declination_degrees
        )
        reading = HeadingReading(
            magnetic_bearing=magnetic,
            corrected_bearing=corrected_smoothed,
            true_bearing=true_bearing,
            cardinal=self.card.direction_for(true_bearing),
            pitch_degrees=finite_number(pitch_degrees, "pitch", -90.0, 90.0),
            roll_degrees=finite_number(roll_degrees, "roll", -90.0, 90.0),
            stable=True,
        )
        self._last_reading = reading
        return reading

    def lock_needle(self) -> None:
        self.arrestor.lock(
            None if self._last_reading is None else self._last_reading.true_bearing
        )

    def release_needle(self) -> None:
        self.release_button.press(self.arrestor)

    def set_course(self, course_degrees: float) -> float:
        self._target_course = normalize_degrees(course_degrees)
        return self._target_course

    def course_error(self, current_bearing: float | None = None) -> float:
        target = self.course_line.course_degrees if self._target_course is None else self._target_course
        if current_bearing is None:
            if self._last_reading is None:
                raise CompassError("course error requires a measurement or explicit bearing")
            current_bearing = self._last_reading.true_bearing
        return self.course_line.error_from(current_bearing, target)

    def map_distance_meters(self, map_distance_mm: float) -> float:
        return self.map_scale.map_to_ground_meters(map_distance_mm)

    def display_state(self) -> dict[str, float | str | bool]:
        if self._last_reading is None:
            raise CompassError("display state requires an initial compass measurement")
        return self.display.render(self._last_reading)

    @property
    def last_reading(self) -> HeadingReading | None:
        return self._last_reading
