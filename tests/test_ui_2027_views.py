from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class UI2027PortfolioTests(unittest.TestCase):
    VIEWS = (
        ("pytyliki_view.rpr", "PYTYLIKI_UI_2027_RPR_PACKET_READY"),
        ("reaper_view.rpr", "REAPER_UI_2027_RPR_PACKET_READY"),
        ("oplague_view.rpr", "OPLAGUE_UI_2027_RPR_PACKET_READY"),
        ("ventusample_view.rpr", "VENTUSAMPLE_UI_2027_RPR_PACKET_READY"),
        ("dak_view.rpr", "DAK_UI_2027_RPR_PACKET_READY"),
        ("kaskad_view.rpr", "KASKAD_UI_2027_RPR_PACKET_READY"),
        ("sam_view.rpr", "SAM_UI_2027_RPR_PACKET_READY"),
        ("kungen_view.rpr", "KUNGEN_UI_2027_RPR_PACKET_READY"),
        ("potreby_view.rpr", "POTREBY_UI_2027_RPR_PACKET_READY"),
    )

    def test_all_product_views_emit_valid_16_9_scene_packets(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        view_root = repository / "ui" / "2027"

        for filename, expected_marker in self.VIEWS:
            with self.subTest(view=filename):
                source_path = view_root / filename
                self.assertTrue(source_path.is_file(), f"missing view source: {source_path}")

                output: list[str] = []
                source = source_path.read_text(encoding="utf-8")
                Interpreter(output=output.append, max_steps=750_000).run(
                    source,
                    str(source_path),
                )

                self.assertEqual(output, [expected_marker])


if __name__ == "__main__":
    unittest.main()
