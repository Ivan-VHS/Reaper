from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class StudioAdaptiveExperienceContractTests(unittest.TestCase):
    def test_reaper_native_adaptive_experience_contract(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        module = repository / "frameworks" / "studio_adaptive_experience.rpr"
        fixtures = repository / "tests" / "studio_adaptive_experience_conformance.rpr"
        output: list[str] = []

        program = (
            module.read_text(encoding="utf-8")
            + "\n\n"
            + fixtures.read_text(encoding="utf-8")
        )
        Interpreter(output=output.append, max_steps=250_000).run(
            program,
            str(fixtures),
        )

        self.assertEqual(output, ["REAPER_STUDIO_ADAPTIVE_EXPERIENCE_V1_OK"])


if __name__ == "__main__":
    unittest.main()
