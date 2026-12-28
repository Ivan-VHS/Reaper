from __future__ import annotations

import unittest

from reaper.ui_ux_builder import resize_node_geometry, snap_to_grid


class MouseCanvasGeometryTests(unittest.TestCase):
    def test_snap_to_eight_pixel_grid(self) -> None:
        self.assertEqual(snap_to_grid(83), 80)
        self.assertEqual(snap_to_grid(85), 88)
        self.assertEqual(snap_to_grid(85, 4), 84)

    def test_snap_rejects_invalid_input(self) -> None:
        with self.assertRaises(ValueError):
            snap_to_grid(float("nan"))
        with self.assertRaises(ValueError):
            snap_to_grid(8, 0)

    def test_resize_respects_interactive_touch_target(self) -> None:
        node = {"type": "button", "width": 144, "height": 44}
        self.assertEqual(resize_node_geometry(node, -500, -500), (48, 48))

    def test_resize_keeps_divider_thickness(self) -> None:
        node = {"type": "divider", "width": 240, "height": 2}
        self.assertEqual(resize_node_geometry(node, -500, 80), (24, 80))

    def test_resize_snaps_to_grid(self) -> None:
        node = {"type": "card", "width": 160, "height": 64}
        self.assertEqual(resize_node_geometry(node, 21, 15), (184, 80))

    def test_resize_can_disable_snap(self) -> None:
        node = {"type": "card", "width": 160, "height": 64}
        self.assertEqual(
            resize_node_geometry(node, 7.4, 4.4, snap=False),
            (167, 68),
        )

    def test_resize_caps_dimensions_at_schema_limit(self) -> None:
        node = {"type": "image", "width": 8192, "height": 8192}
        self.assertEqual(resize_node_geometry(node, 10000, 10000), (8192, 8192))


if __name__ == "__main__":
    unittest.main()
