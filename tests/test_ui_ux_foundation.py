from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class UiUxFoundationTests(unittest.TestCase):
    def test_five_frameworks_and_failure_boundaries(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        fixture = repository / "tests" / "ui_ux_foundation_conformance.rpr"
        output: list[str] = []
        Interpreter(output=output.append, max_steps=300_000).run(
            fixture.read_text(encoding="utf-8"),
            str(fixture),
        )
        self.assertEqual(output, ["REAPER_UI_UX_FOUNDATION_V1_OK"])


if __name__ == "__main__":
    unittest.main()
