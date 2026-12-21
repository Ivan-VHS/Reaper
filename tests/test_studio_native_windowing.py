from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class StudioNativeWindowingContractTests(unittest.TestCase):
    def test_reaper_native_windowing_contract(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        module = repository / "frameworks" / "studio_native_windowing.rpr"
        fixture = repository / "tests" / "studio_native_windowing_conformance.rpr"
        output: list[str] = []

        program = (
            module.read_text(encoding="utf-8")
            + "\n\n"
            + fixture.read_text(encoding="utf-8")
        )
        Interpreter(output=output.append, max_steps=100_000).run(
            program,
            str(fixture),
        )

        self.assertEqual(output, ["REAPER_STUDIO_NATIVE_WINDOWING_V1_OK"])


if __name__ == "__main__":
    unittest.main()
