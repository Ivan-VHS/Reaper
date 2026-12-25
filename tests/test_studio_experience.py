from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class StudioExperienceContractTests(unittest.TestCase):
    def test_reaper_native_studio_experience_contract(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        program = repository / "applications" / "studio_experience" / "checks.rpr"
        output: list[str] = []

        Interpreter(output=output.append).run(
            program.read_text(encoding="utf-8"),
            str(program),
        )

        self.assertEqual(output, ["REAPER_STUDIO_EXPERIENCE_OK", "REAPER_STUDIO_BACKEND_OK"])


if __name__ == "__main__":
    unittest.main()
