from __future__ import annotations

import unittest

from reaper.hope_you_rise import (
    Affine2DQ16, HopeYouRiseError, HopeYouRiseRenderer, Q16_ONE,
    SpriteInstance, Surface, Texture, Vec2Q16, sin_cos_turns_q16,
)


class HopeYouRiseMathTests(unittest.TestCase):
    def test_cordic_rotation_cardinal_angles(self) -> None:
        sine, cosine = sin_cos_turns_q16(0)
        self.assertGreaterEqual(cosine, Q16_ONE - 3)
        self.assertLessEqual(cosine, Q16_ONE + 3)
        self.assertLessEqual(abs(sine), 3)
        sine, cosine = sin_cos_turns_q16(Q16_ONE // 4)
        self.assertGreaterEqual(sine, Q16_ONE - 3)
        self.assertLessEqual(abs(cosine), 3)
        sine, cosine = sin_cos_turns_q16(Q16_ONE // 2)
        self.assertLessEqual(abs(sine), 3)
        self.assertLessEqual(cosine, -Q16_ONE + 3)

    def test_affine_composition_and_inverse(self) -> None:
        parent = Affine2DQ16.from_transform(Vec2Q16(3 * Q16_ONE, 2 * Q16_ONE))
        local = Affine2DQ16.from_transform(
            Vec2Q16(Q16_ONE, -Q16_ONE),
            scale_x_q16=2 * Q16_ONE, scale_y_q16=2 * Q16_ONE,
        )
        combined = parent.compose(local)
        point = Vec2Q16(Q16_ONE, Q16_ONE)
        restored = combined.inverse().transform_point(combined.transform_point(point))
        self.assertLessEqual(abs(restored.x - point.x), 2)
        self.assertLessEqual(abs(restored.y - point.y), 2)

    def test_singular_transform_is_rejected(self) -> None:
        with self.assertRaises(HopeYouRiseError):
            Affine2DQ16(a=0, b=0, c=0, d=0).inverse()


class HopeYouRiseSurfaceTests(unittest.TestCase):
    def test_fill_rect_clips_and_blends_alpha(self) -> None:
        surface = Surface(3, 2, 0xFF000000)
        surface.fill_rect(-1, 0, 2, 2, 0xFFFF0000)
        self.assertEqual(surface.pixel(0, 0), 0xFFFF0000)
        self.assertEqual(surface.pixel(1, 0), 0xFF000000)
        surface.fill_rect(1, 0, 1, 1, 0x800000FF)
        pixel = surface.pixel(1, 0)
        self.assertEqual((pixel >> 24) & 0xFF, 255)
        self.assertEqual((pixel >> 16) & 0xFF, 0)
        self.assertGreater(pixel & 0xFF, 0)

    def test_line_draws_endpoints_and_enforces_work_budget(self) -> None:
        surface = Surface(4, 4, 0x00000000)
        surface.draw_line(0, 0, 3, 3, 0xFFFFFFFF)
        self.assertEqual(surface.pixel(0, 0), 0xFFFFFFFF)
        self.assertEqual(surface.pixel(3, 3), 0xFFFFFFFF)
        with self.assertRaises(HopeYouRiseError):
            surface.draw_line(-(1 << 31), 0, (1 << 31) - 1, 0, 0xFFFFFFFF)

    def test_sprite_scaling_tint_and_stable_layer_order(self) -> None:
        textures = {10: Texture(1, 1, (0xFFFF0000,)), 11: Texture(1, 1, (0xFF0000FF,))}
        red = SpriteInstance(7, 1, 1, 10, Vec2Q16(Q16_ONE, Q16_ONE),
                             2 * Q16_ONE, 2 * Q16_ONE, layer=0)
        blue = SpriteInstance(7, 2, 1, 11, Vec2Q16(Q16_ONE, Q16_ONE),
                              2 * Q16_ONE, 2 * Q16_ONE, layer=1)
        surface = HopeYouRiseRenderer().render([blue, red], textures, 4, 4)
        self.assertEqual(surface.pixel(1, 1), 0xFF0000FF)
        self.assertEqual(surface.pixel(2, 2), 0xFF0000FF)
        self.assertEqual(surface.pixel(0, 0), 0xFF000000)
        self.assertEqual(len(surface.digest()), 64)

    def test_rotated_sprite_uses_fixed_point_math(self) -> None:
        texture = Texture(1, 2, (0xFFFF0000, 0xFF00FF00))
        sprite = SpriteInstance(
            2, 0, 1, 4, Vec2Q16(2 * Q16_ONE, Q16_ONE),
            rotation_turns_q16=Q16_ONE // 4,
        )
        surface = HopeYouRiseRenderer().render([sprite], {4: texture}, 4, 4)
        colors = {surface.pixel(x, y) for y in range(4) for x in range(4)}
        self.assertIn(0xFFFF0000, colors)
        self.assertIn(0xFF00FF00, colors)

    def test_dak_snapshot_adapter(self) -> None:
        item = {
            "entity": {"world_generation": 9, "index": 3, "generation": 2},
            "transform": {
                "x_q16": Q16_ONE, "y_q16": 0, "rotation_turns_q16": 0,
                "scale_x_q16": Q16_ONE, "scale_y_q16": Q16_ONE,
            },
            "sprite": {"asset_id": 55, "tint_argb": 0xFFFFFFFF, "layer": 4},
        }
        surface = HopeYouRiseRenderer().render_dak_snapshot(
            [item], {55: Texture(1, 1, (0xFFABCDEF,))}, 2, 1
        )
        self.assertEqual(surface.pixel(1, 0), 0xFFABCDEF)

    def test_invalid_snapshots_and_missing_assets_fail_closed(self) -> None:
        base = SpriteInstance(1, 0, 1, 3, Vec2Q16(0, 0))
        other_world = SpriteInstance(2, 1, 1, 3, Vec2Q16(0, 0))
        renderer = HopeYouRiseRenderer()
        textures = {3: Texture(1, 1, (0xFFFFFFFF,))}
        with self.assertRaises(HopeYouRiseError):
            renderer.render([base, other_world], textures, 1, 1)
        with self.assertRaises(HopeYouRiseError):
            renderer.render([base, base], textures, 1, 1)
        with self.assertRaises(HopeYouRiseError):
            renderer.render([base], {}, 1, 1)

    def test_surface_budget_is_enforced(self) -> None:
        with self.assertRaises(HopeYouRiseError):
            Surface(16_384, 16_384)


if __name__ == "__main__":
    unittest.main()
