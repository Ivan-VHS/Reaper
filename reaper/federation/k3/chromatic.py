"""Deterministic reference calculations for Kaskad Chromatic Harmony v1.

This module implements the core color-space, circular-geometry, contrast,
gamut and palette-statistic operations. It does not score universal beauty.
Only finite sRGB/D65 inputs are accepted.
"""
from __future__ import annotations

from itertools import combinations
import math
import re
from typing import Iterable, Sequence

_EPS = 1e-12
_DEFAULT_CHROMA_EPS = 1e-4


def _finite(value: float, name: str) -> float:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise ValueError(f"{name} must be a finite real number")
    value = float(value)
    if not math.isfinite(value):
        raise ValueError(f"{name} must be finite")
    return value


def _rgb(rgb: Sequence[float]) -> tuple[float, float, float]:
    if len(rgb) != 3:
        raise ValueError("RGB must contain exactly three channels")
    values = tuple(_finite(v, "RGB channel") for v in rgb)
    if any(v < 0.0 or v > 1.0 for v in values):
        raise ValueError("encoded sRGB channels must be in [0, 1]")
    return values


def hex_to_srgb(value: str) -> tuple[float, float, float]:
    if not isinstance(value, str) or not re.fullmatch(r"#[0-9A-Fa-f]{6}", value):
        raise ValueError("color must be #RRGGBB")
    return tuple(int(value[i:i + 2], 16) / 255.0 for i in (1, 3, 5))


def srgb_to_linear(channel: float) -> float:
    channel = _finite(channel, "channel")
    if not 0.0 <= channel <= 1.0:
        raise ValueError("encoded channel must be in [0, 1]")
    return channel / 12.92 if channel <= 0.04045 else ((channel + 0.055) / 1.055) ** 2.4


def linear_to_srgb(channel: float) -> float:
    channel = _finite(channel, "channel")
    return 12.92 * channel if channel <= 0.0031308 else 1.055 * (channel ** (1.0 / 2.4)) - 0.055


def srgb_to_oklab(rgb: Sequence[float]) -> tuple[float, float, float]:
    red, green, blue = (srgb_to_linear(v) for v in _rgb(rgb))
    l = 0.4122214708 * red + 0.5363325363 * green + 0.0514459929 * blue
    m = 0.2119034982 * red + 0.6806995451 * green + 0.1073969566 * blue
    s = 0.0883024619 * red + 0.2817188376 * green + 0.6299787005 * blue
    lp, mp, sp = math.copysign(abs(l) ** (1.0 / 3.0), l), math.copysign(abs(m) ** (1.0 / 3.0), m), math.copysign(abs(s) ** (1.0 / 3.0), s)
    return (
        0.2104542553 * lp + 0.7936177850 * mp - 0.0040720468 * sp,
        1.9779984951 * lp - 2.4285922050 * mp + 0.4505937099 * sp,
        0.0259040371 * lp + 0.7827717662 * mp - 0.8086757660 * sp,
    )


def oklab_to_linear_srgb(lab: Sequence[float]) -> tuple[float, float, float]:
    if len(lab) != 3:
        raise ValueError("OKLab must contain L, a, b")
    L, a, b = (_finite(v, "OKLab component") for v in lab)
    lp = L + 0.3963377774 * a + 0.2158037573 * b
    mp = L - 0.1055613458 * a - 0.0638541728 * b
    sp = L - 0.0894841775 * a - 1.2914855480 * b
    l, m, s = lp ** 3, mp ** 3, sp ** 3
    return (
        4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s,
        -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s,
        -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s,
    )


def oklab_to_srgb(lab: Sequence[float]) -> tuple[float, float, float]:
    return tuple(linear_to_srgb(v) for v in oklab_to_linear_srgb(lab))


def oklch_to_oklab(L: float, C: float, hue_deg: float) -> tuple[float, float, float]:
    L, C, hue_deg = _finite(L, "L"), _finite(C, "C"), _finite(hue_deg, "hue")
    if C < 0.0:
        raise ValueError("chroma must be non-negative")
    angle = math.radians(hue_deg % 360.0)
    return L, C * math.cos(angle), C * math.sin(angle)


def in_srgb_gamut(linear_rgb: Sequence[float], tolerance: float = 1e-9) -> bool:
    if len(linear_rgb) != 3:
        return False
    values = tuple(_finite(v, "linear RGB channel") for v in linear_rgb)
    return all(-tolerance <= v <= 1.0 + tolerance for v in values)


def gamut_map_oklch(L: float, C: float, hue_deg: float, iterations: int = 36) -> tuple[float, float, float]:
    """Reduce chroma by binary search while preserving OKLab L and hue."""
    L, C, hue_deg = _finite(L, "L"), _finite(C, "C"), _finite(hue_deg, "hue")
    if not 0.0 <= L <= 1.0 or C < 0.0:
        raise ValueError("L must be in [0, 1] and chroma must be non-negative")
    if isinstance(iterations, bool) or not isinstance(iterations, int) or not 1 <= iterations <= 100:
        raise ValueError("iterations must be an integer in [1, 100]")
    full = oklch_to_oklab(L, C, hue_deg)
    linear = oklab_to_linear_srgb(full)
    if in_srgb_gamut(linear):
        return tuple(min(1.0, max(0.0, linear_to_srgb(v))) for v in linear)
    low, high = 0.0, C
    best = oklab_to_linear_srgb(oklch_to_oklab(L, 0.0, hue_deg))
    if not in_srgb_gamut(best):
        raise ValueError("lightness itself is outside the target sRGB gamut")
    for _ in range(iterations):
        middle = (low + high) / 2.0
        candidate = oklab_to_linear_srgb(oklch_to_oklab(L, middle, hue_deg))
        if in_srgb_gamut(candidate):
            low, best = middle, candidate
        else:
            high = middle
    return tuple(min(1.0, max(0.0, linear_to_srgb(v))) for v in best)


def oklch_from_srgb(rgb: Sequence[float], chroma_epsilon: float = _DEFAULT_CHROMA_EPS) -> tuple[float, float, float | None]:
    L, a, b = srgb_to_oklab(rgb)
    C = math.hypot(a, b)
    if C <= _finite(chroma_epsilon, "chroma epsilon"):
        return L, C, None
    return L, C, math.degrees(math.atan2(b, a)) % 360.0


def delta_e_ok(left: Sequence[float], right: Sequence[float]) -> float:
    if len(left) != 3 or len(right) != 3:
        raise ValueError("both colors must be OKLab triples")
    return math.dist(tuple(map(float, left)), tuple(map(float, right)))


def wrap_hue(degrees: float) -> float:
    return _finite(degrees, "hue") % 360.0


def hue_distance(left: float, right: float) -> float:
    difference = abs(wrap_hue(left) - wrap_hue(right))
    return min(difference, 360.0 - difference)


def circular_mean(hues: Iterable[float], weights: Iterable[float] | None = None) -> float | None:
    values = tuple(wrap_hue(v) for v in hues)
    if not values:
        raise ValueError("at least one hue is required")
    w = tuple(1.0 for _ in values) if weights is None else tuple(_finite(v, "weight") for v in weights)
    if len(w) != len(values) or any(v < 0.0 for v in w) or sum(w) <= _EPS:
        raise ValueError("weights must be non-negative, match hues and have positive sum")
    x = sum(weight * math.cos(math.radians(h)) for h, weight in zip(values, w))
    y = sum(weight * math.sin(math.radians(h)) for h, weight in zip(values, w))
    if math.hypot(x, y) <= _EPS:
        return None
    return math.degrees(math.atan2(y, x)) % 360.0


def relative_luminance(rgb: Sequence[float]) -> float:
    red, green, blue = (srgb_to_linear(v) for v in _rgb(rgb))
    return 0.2126 * red + 0.7152 * green + 0.0722 * blue


def contrast_ratio(foreground: Sequence[float], background: Sequence[float]) -> float:
    first, second = relative_luminance(foreground), relative_luminance(background)
    lighter, darker = max(first, second), min(first, second)
    return (lighter + 0.05) / (darker + 0.05)


def wcag_text_pass(foreground: Sequence[float], background: Sequence[float], large: bool = False) -> bool:
    return contrast_ratio(foreground, background) >= (3.0 if large else 4.5)


def polygon_area(points: Sequence[Sequence[float]]) -> float:
    if len(points) < 3:
        return 0.0
    if any(len(point) != 2 for point in points):
        raise ValueError("polygon points must be pairs")
    total = sum(
        float(points[i][0]) * float(points[(i + 1) % len(points)][1])
        - float(points[(i + 1) % len(points)][0]) * float(points[i][1])
        for i in range(len(points))
    )
    return abs(total) / 2.0


def hue_entropy(hues: Iterable[float], bins: int = 12) -> float:
    values = tuple(wrap_hue(v) for v in hues)
    if not values:
        raise ValueError("at least one hue is required")
    if isinstance(bins, bool) or not isinstance(bins, int) or bins < 2:
        raise ValueError("bins must be an integer >= 2")
    counts = [0] * bins
    for hue in values:
        counts[min(bins - 1, int(hue * bins / 360.0))] += 1
    total = len(values)
    return -sum((count / total) * math.log(count / total) for count in counts if count)


def scheme_offsets(name: str) -> tuple[float, ...]:
    schemes = {
        "analogous": (-30.0, 0.0, 30.0),
        "complementary": (0.0, 180.0),
        "triadic": (0.0, 120.0, 240.0),
        "square": (0.0, 90.0, 180.0, 270.0),
        "tetradic": (0.0, 90.0, 180.0, 270.0),
        "split_complementary": (0.0, 150.0, 210.0),
        "monochromatic": (),
    }
    try:
        return schemes[name]
    except KeyError as exc:
        raise ValueError(f"unknown scheme: {name}") from exc


def harmony_residual(hues: Sequence[float], scheme: str) -> float:
    """Minimum mean angular assignment error; returns degrees in [0, 180]."""
    targets = scheme_offsets(scheme)
    if not targets:
        if hues:
            return 0.0
        return 0.0
    observed = tuple(wrap_hue(h) for h in hues)
    if len(observed) != len(targets):
        raise ValueError("hue count must match the selected scheme profile")
    base = observed[0]
    expected = tuple(wrap_hue(base + offset) for offset in targets)
    best = math.inf
    for assignment in __import__("itertools").permutations(expected):
        error = sum(hue_distance(actual, target) for actual, target in zip(observed, assignment)) / len(observed)
        best = min(best, error)
    return best


def palette_statistics(colors: Sequence[str]) -> dict[str, float | int]:
    labs = tuple(srgb_to_oklab(hex_to_srgb(value)) for value in colors)
    if not labs:
        raise ValueError("palette cannot be empty")
    distances = tuple(delta_e_ok(a, b) for a, b in combinations(labs, 2))
    return {
        "color_count": len(labs),
        "minimum_delta_e_ok": min(distances) if distances else 0.0,
        "mean_delta_e_ok": sum(distances) / len(distances) if distances else 0.0,
        "maximum_delta_e_ok": max(distances) if distances else 0.0,
    }


def weighted_objective(errors: Sequence[float], weights: Sequence[float]) -> float:
    if len(errors) == 0 or len(errors) != len(weights):
        raise ValueError("errors and weights must be non-empty and have equal length")
    e = tuple(_finite(v, "error") for v in errors)
    w = tuple(_finite(v, "weight") for v in weights)
    if any(v < 0.0 or v > 1.0 for v in e):
        raise ValueError("normalized errors must be in [0, 1]")
    if any(v < 0.0 for v in w) or abs(sum(w) - 1.0) > 1e-9:
        raise ValueError("weights must be non-negative and sum to one")
    return sum(error * weight for error, weight in zip(e, w))
