"""HopeYouRise: deterministic 2D reference renderer for Reaper.

Reaper owns graphics math, frame validation and a portable software backend.
Native windows, GPU submission and device resource loading remain host work.
"""

from __future__ import annotations

from array import array
from dataclasses import dataclass
from hashlib import sha256
from typing import Mapping, Sequence

Q16_SHIFT = 16
Q16_ONE = 1 << Q16_SHIFT
Q16_MIN = -(1 << 31)
Q16_MAX = (1 << 31) - 1
U32_MAX = (1 << 32) - 1
U64_MAX = (1 << 64) - 1
MAX_DIMENSION = 16_384
MAX_SURFACE_PIXELS = 16_777_216
MAX_TEXTURE_PIXELS = 16_777_216
MAX_RENDER_COMMANDS = 65_536

# atan(2^-i) in turns * 2^30; integer CORDIC avoids platform libm drift.
_CORDIC_ATAN_TURNS_Q30 = (
    134217728, 79233351, 41864727, 21251189, 10666833, 5338626,
    2670123, 1335163, 667590, 333796, 166898, 83449, 41724, 20862,
    10431, 5216, 2608, 1304, 652, 326, 163, 81, 41, 20, 10, 5, 3, 1,
)
_CORDIC_GAIN_Q30 = 652032874


class HopeYouRiseError(ValueError):
    """Invalid graphics input or unsupported rendering operation."""


def _integer(value: object, name: str, minimum: int, maximum: int) -> int:
    if isinstance(value, bool) or not isinstance(value, int):
        raise HopeYouRiseError(f"{name} must be an integer")
    if value < minimum or value > maximum:
        raise HopeYouRiseError(f"{name} is outside [{minimum}, {maximum}]")
    return value


def _q16_mul(left: int, right: int) -> int:
    return _integer((left * right) >> Q16_SHIFT, "Q16.16 result", Q16_MIN, Q16_MAX)


def sin_cos_turns_q16(turns_q16: int) -> tuple[int, int]:
    """Return (sin, cos) in Q16.16 for a Q16.16 turn angle."""
    turns_q16 = _integer(turns_q16, "rotation_turns_q16", Q16_MIN, Q16_MAX)
    full, half, quarter = 1 << 30, 1 << 29, 1 << 28
    angle = (turns_q16 << 14) % full
    negate = False
    if quarter < angle < 3 * quarter:
        angle -= half
        negate = True
    elif angle >= 3 * quarter:
        angle -= full

    x, y, z = _CORDIC_GAIN_Q30, 0, angle
    for shift, step in enumerate(_CORDIC_ATAN_TURNS_Q30):
        old_x, old_y = x, y
        if z >= 0:
            x, y, z = old_x - (old_y >> shift), old_y + (old_x >> shift), z - step
        else:
            x, y, z = old_x + (old_y >> shift), old_y - (old_x >> shift), z + step
    if negate:
        x, y = -x, -y
    return (
        _integer((y + (1 << 13)) >> 14, "sine", Q16_MIN, Q16_MAX),
        _integer((x + (1 << 13)) >> 14, "cosine", Q16_MIN, Q16_MAX),
    )


@dataclass(frozen=True, slots=True)
class Vec2Q16:
    x: int
    y: int

    def __post_init__(self) -> None:
        _integer(self.x, "x", Q16_MIN, Q16_MAX)
        _integer(self.y, "y", Q16_MIN, Q16_MAX)

    def add(self, other: "Vec2Q16") -> "Vec2Q16":
        return Vec2Q16(
            _integer(self.x + other.x, "vector x", Q16_MIN, Q16_MAX),
            _integer(self.y + other.y, "vector y", Q16_MIN, Q16_MAX),
        )


@dataclass(frozen=True, slots=True)
class Affine2DQ16:
    """2D affine matrix [a c tx; b d ty; 0 0 1], all values Q16.16."""
    a: int = Q16_ONE
    b: int = 0
    c: int = 0
    d: int = Q16_ONE
    tx: int = 0
    ty: int = 0

    def __post_init__(self) -> None:
        for name in ("a", "b", "c", "d", "tx", "ty"):
            _integer(getattr(self, name), name, Q16_MIN, Q16_MAX)

    @classmethod
    def from_transform(
        cls, position: Vec2Q16, scale_x_q16: int = Q16_ONE,
        scale_y_q16: int = Q16_ONE, rotation_turns_q16: int = 0,
    ) -> "Affine2DQ16":
        scale_x_q16 = _integer(scale_x_q16, "scale_x_q16", Q16_MIN, Q16_MAX)
        scale_y_q16 = _integer(scale_y_q16, "scale_y_q16", Q16_MIN, Q16_MAX)
        sine, cosine = sin_cos_turns_q16(rotation_turns_q16)
        return cls(
            _q16_mul(cosine, scale_x_q16),
            _q16_mul(sine, scale_x_q16),
            _integer(-_q16_mul(sine, scale_y_q16), "matrix c", Q16_MIN, Q16_MAX),
            _q16_mul(cosine, scale_y_q16),
            position.x, position.y,
        )

    def transform_point(self, point: Vec2Q16) -> Vec2Q16:
        x = ((self.a * point.x + self.c * point.y) >> Q16_SHIFT) + self.tx
        y = ((self.b * point.x + self.d * point.y) >> Q16_SHIFT) + self.ty
        return Vec2Q16(
            _integer(x, "transformed x", Q16_MIN, Q16_MAX),
            _integer(y, "transformed y", Q16_MIN, Q16_MAX),
        )

    def inverse(self) -> "Affine2DQ16":
        determinant = self.a * self.d - self.b * self.c
        if determinant == 0:
            raise HopeYouRiseError("transform matrix is singular")
        scale = 1 << 32
        ia = _integer((self.d * scale) // determinant, "inverse a", Q16_MIN, Q16_MAX)
        ib = _integer((-self.b * scale) // determinant, "inverse b", Q16_MIN, Q16_MAX)
        ic = _integer((-self.c * scale) // determinant, "inverse c", Q16_MIN, Q16_MAX)
        id_ = _integer((self.a * scale) // determinant, "inverse d", Q16_MIN, Q16_MAX)
        itx = -((ia * self.tx + ic * self.ty) >> Q16_SHIFT)
        ity = -((ib * self.tx + id_ * self.ty) >> Q16_SHIFT)
        return Affine2DQ16(
            ia, ib, ic, id_,
            _integer(itx, "inverse tx", Q16_MIN, Q16_MAX),
            _integer(ity, "inverse ty", Q16_MIN, Q16_MAX),
        )

    def compose(self, local: "Affine2DQ16") -> "Affine2DQ16":
        """Return self composed with local (local coordinates transform first)."""
        values = (
            _q16_mul(self.a, local.a) + _q16_mul(self.c, local.b),
            _q16_mul(self.b, local.a) + _q16_mul(self.d, local.b),
            _q16_mul(self.a, local.c) + _q16_mul(self.c, local.d),
            _q16_mul(self.b, local.c) + _q16_mul(self.d, local.d),
            _q16_mul(self.a, local.tx) + _q16_mul(self.c, local.ty) + self.tx,
            _q16_mul(self.b, local.tx) + _q16_mul(self.d, local.ty) + self.ty,
        )
        return Affine2DQ16(*(
            _integer(value, "composed matrix value", Q16_MIN, Q16_MAX)
            for value in values
        ))


@dataclass(frozen=True, slots=True)
class Texture:
    width: int
    height: int
    pixels: tuple[int, ...]

    def __post_init__(self) -> None:
        width = _integer(self.width, "texture width", 1, MAX_DIMENSION)
        height = _integer(self.height, "texture height", 1, MAX_DIMENSION)
        if width * height > MAX_TEXTURE_PIXELS:
            raise HopeYouRiseError("texture pixel budget exceeded")
        pixels = tuple(self.pixels)
        if len(pixels) != width * height:
            raise HopeYouRiseError("texture pixel count does not match its dimensions")
        for pixel in pixels:
            _integer(pixel, "texture ARGB pixel", 0, U32_MAX)
        object.__setattr__(self, "pixels", pixels)


@dataclass(frozen=True, slots=True)
class SpriteInstance:
    world_generation: int
    entity_index: int
    entity_generation: int
    asset_id: int
    position: Vec2Q16
    scale_x_q16: int = Q16_ONE
    scale_y_q16: int = Q16_ONE
    rotation_turns_q16: int = 0
    tint_argb: int = U32_MAX
    layer: int = 0

    def __post_init__(self) -> None:
        _integer(self.world_generation, "world_generation", 1, U64_MAX)
        _integer(self.entity_index, "entity_index", 0, U32_MAX)
        _integer(self.entity_generation, "entity_generation", 1, U32_MAX)
        _integer(self.asset_id, "asset_id", 1, U64_MAX)
        _integer(self.scale_x_q16, "scale_x_q16", Q16_MIN, Q16_MAX)
        _integer(self.scale_y_q16, "scale_y_q16", Q16_MIN, Q16_MAX)
        _integer(self.rotation_turns_q16, "rotation_turns_q16", Q16_MIN, Q16_MAX)
        _integer(self.tint_argb, "tint_argb", 0, U32_MAX)
        _integer(self.layer, "layer", -(1 << 31), (1 << 31) - 1)
        if not isinstance(self.position, Vec2Q16):
            raise HopeYouRiseError("position must be Vec2Q16")

    @classmethod
    def from_dak_render_item(cls, item: Mapping[str, object]) -> "SpriteInstance":
        """Normalize a DakGameRenderItem-shaped mapping from DAK's C ABI."""
        try:
            entity, transform, sprite = item["entity"], item["transform"], item["sprite"]
            if not all(isinstance(part, Mapping) for part in (entity, transform, sprite)):
                raise TypeError("nested records must be mappings")
            return cls(
                entity["world_generation"], entity["index"], entity["generation"],
                sprite["asset_id"],
                Vec2Q16(transform["x_q16"], transform["y_q16"]),
                transform["scale_x_q16"], transform["scale_y_q16"],
                transform["rotation_turns_q16"], sprite["tint_argb"], sprite["layer"],
            )
        except (KeyError, TypeError) as exc:
            raise HopeYouRiseError(f"invalid DAK render item: {exc}") from exc


class Surface:
    """Bounded ARGB8888 framebuffer; exported host frames use RGBA byte order."""
    __slots__ = ("width", "height", "_pixels")

    def __init__(self, width: int, height: int, clear_argb: int = 0xFF000000) -> None:
        width = _integer(width, "surface width", 1, MAX_DIMENSION)
        height = _integer(height, "surface height", 1, MAX_DIMENSION)
        if width * height > MAX_SURFACE_PIXELS:
            raise HopeYouRiseError("surface pixel budget exceeded")
        self.width, self.height = width, height
        self._pixels = array("I", [0]) * (width * height)
        self.clear(clear_argb)

    def clear(self, argb: int) -> None:
        argb = _integer(argb, "clear_argb", 0, U32_MAX)
        self._pixels[:] = array("I", [argb]) * len(self._pixels)

    def pixel(self, x: int, y: int) -> int:
        x = _integer(x, "pixel x", 0, self.width - 1)
        y = _integer(y, "pixel y", 0, self.height - 1)
        return self._pixels[y * self.width + x]

    def _blend_pixel(self, x: int, y: int, source: int) -> None:
        if x < 0 or y < 0 or x >= self.width or y >= self.height:
            return
        sa = (source >> 24) & 0xFF
        if sa == 0:
            return
        index = y * self.width + x
        if sa == 255:
            self._pixels[index] = source
            return
        destination = self._pixels[index]
        da, inverse = (destination >> 24) & 0xFF, 255 - sa
        out_a = sa + (da * inverse + 127) // 255
        if out_a == 0:
            self._pixels[index] = 0
            return
        channels = []
        for shift in (16, 8, 0):
            sc, dc = (source >> shift) & 0xFF, (destination >> shift) & 0xFF
            numerator = sc * sa * 255 + dc * da * inverse
            denominator = out_a * 255
            channels.append((numerator + denominator // 2) // denominator)
        self._pixels[index] = (
            (out_a << 24) | (channels[0] << 16) | (channels[1] << 8) | channels[2]
        )

    def fill_rect(self, x: int, y: int, width: int, height: int, argb: int) -> None:
        x = _integer(x, "rect x", -(1 << 31), (1 << 31) - 1)
        y = _integer(y, "rect y", -(1 << 31), (1 << 31) - 1)
        width = _integer(width, "rect width", 0, MAX_DIMENSION * 2)
        height = _integer(height, "rect height", 0, MAX_DIMENSION * 2)
        argb = _integer(argb, "rect argb", 0, U32_MAX)
        left, top = max(0, x), max(0, y)
        right, bottom = min(self.width, x + width), min(self.height, y + height)
        if left >= right or top >= bottom:
            return
        for row in range(top, bottom):
            start, end = row * self.width + left, row * self.width + right
            if argb >> 24 == 255:
                self._pixels[start:end] = array("I", [argb]) * (end - start)
            else:
                for column in range(left, right):
                    self._blend_pixel(column, row, argb)

    def draw_line(self, x0: int, y0: int, x1: int, y1: int, argb: int) -> None:
        for name, value in (("line x0", x0), ("line y0", y0), ("line x1", x1), ("line y1", y1)):
            _integer(value, name, -(1 << 31), (1 << 31) - 1)
        argb = _integer(argb, "line argb", 0, U32_MAX)
        dx, sx = abs(x1 - x0), 1 if x0 < x1 else -1
        if max(dx, abs(y1 - y0)) > MAX_DIMENSION * 4:
            raise HopeYouRiseError("line work budget exceeded")
        dy, sy = -abs(y1 - y0), 1 if y0 < y1 else -1
        error = dx + dy
        while True:
            self._blend_pixel(x0, y0, argb)
            if x0 == x1 and y0 == y1:
                break
            twice = 2 * error
            if twice >= dy:
                error += dy
                x0 += sx
            if twice <= dx:
                error += dx
                y0 += sy

    def blit(self, texture: Texture, transform: Affine2DQ16, tint_argb: int = U32_MAX) -> None:
        if not isinstance(texture, Texture) or not isinstance(transform, Affine2DQ16):
            raise HopeYouRiseError("blit requires a Texture and Affine2DQ16")
        tint_argb = _integer(tint_argb, "tint_argb", 0, U32_MAX)
        inverse = transform.inverse()
        corners = (
            transform.transform_point(Vec2Q16(0, 0)),
            transform.transform_point(Vec2Q16(texture.width * Q16_ONE, 0)),
            transform.transform_point(Vec2Q16(0, texture.height * Q16_ONE)),
            transform.transform_point(Vec2Q16(texture.width * Q16_ONE, texture.height * Q16_ONE)),
        )
        min_x = max(0, min(p.x for p in corners) // Q16_ONE)
        min_y = max(0, min(p.y for p in corners) // Q16_ONE)
        max_x = min(self.width, (max(p.x for p in corners) + Q16_ONE - 1) // Q16_ONE)
        max_y = min(self.height, (max(p.y for p in corners) + Q16_ONE - 1) // Q16_ONE)
        if min_x >= max_x or min_y >= max_y:
            return
        ta, tr, tg, tb = ((tint_argb >> shift) & 0xFF for shift in (24, 16, 8, 0))
        for y in range(min_y, max_y):
            sample_y = (y << Q16_SHIFT) + (Q16_ONE >> 1)
            for x in range(min_x, max_x):
                sample_x = (x << Q16_SHIFT) + (Q16_ONE >> 1)
                local = inverse.transform_point(Vec2Q16(sample_x, sample_y))
                source_x, source_y = local.x >> Q16_SHIFT, local.y >> Q16_SHIFT
                if source_x < 0 or source_y < 0 or source_x >= texture.width or source_y >= texture.height:
                    continue
                source = texture.pixels[source_y * texture.width + source_x]
                sa = (((source >> 24) & 0xFF) * ta + 127) // 255
                if sa == 0:
                    continue
                sr = (((source >> 16) & 0xFF) * tr + 127) // 255
                sg = (((source >> 8) & 0xFF) * tg + 127) // 255
                sb = ((source & 0xFF) * tb + 127) // 255
                self._blend_pixel(x, y, (sa << 24) | (sr << 16) | (sg << 8) | sb)

    def to_rgba_bytes(self) -> bytes:
        output = bytearray(len(self._pixels) * 4)
        offset = 0
        for argb in self._pixels:
            output[offset:offset + 4] = bytes((
                (argb >> 16) & 0xFF, (argb >> 8) & 0xFF,
                argb & 0xFF, (argb >> 24) & 0xFF,
            ))
            offset += 4
        return bytes(output)

    def digest(self) -> str:
        return sha256(self.to_rgba_bytes()).hexdigest()


class HopeYouRiseRenderer:
    """Reference renderer consuming normalized DAK render snapshots."""

    def render(
        self, instances: Sequence[SpriteInstance], textures: Mapping[int, Texture],
        width: int, height: int, clear_argb: int = 0xFF000000,
    ) -> Surface:
        if len(instances) > MAX_RENDER_COMMANDS:
            raise HopeYouRiseError("render command budget exceeded")
        normalized = tuple(instances)
        world_generation = None
        seen_entities: set[tuple[int, int]] = set()
        for instance in normalized:
            if not isinstance(instance, SpriteInstance):
                raise HopeYouRiseError("instances must contain SpriteInstance records")
            if world_generation is None:
                world_generation = instance.world_generation
            elif instance.world_generation != world_generation:
                raise HopeYouRiseError("render snapshot mixes world generations")
            identity = (instance.entity_index, instance.entity_generation)
            if identity in seen_entities:
                raise HopeYouRiseError("render snapshot contains a duplicate entity")
            seen_entities.add(identity)
            if instance.asset_id not in textures:
                raise HopeYouRiseError(f"missing texture asset {instance.asset_id}")

        surface = Surface(width, height, clear_argb)
        ordered = sorted(
            normalized, key=lambda item: (item.layer, item.entity_index, item.entity_generation)
        )
        for instance in ordered:
            transform = Affine2DQ16.from_transform(
                instance.position, instance.scale_x_q16,
                instance.scale_y_q16, instance.rotation_turns_q16,
            )
            surface.blit(textures[instance.asset_id], transform, instance.tint_argb)
        return surface

    def render_dak_snapshot(
        self, items: Sequence[Mapping[str, object]], textures: Mapping[int, Texture],
        width: int, height: int, clear_argb: int = 0xFF000000,
    ) -> Surface:
        instances = tuple(SpriteInstance.from_dak_render_item(item) for item in items)
        return self.render(instances, textures, width, height, clear_argb)
