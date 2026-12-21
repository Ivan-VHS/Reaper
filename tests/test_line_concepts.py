from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]
EXAMPLES = {
    "failure_policy": "REAPER_FAILURE_POLICY:PASS",
    "error_envelope": "REAPER_ERROR_ENVELOPE:PASS",
    "hollow_concept": "REAPER_HOLLOW_CONCEPT:PASS",
    "scene_navigation": "REAPER_SCENE_NAVIGATION:PASS",
    "calculation_flow": "REAPER_CALCULATION_FLOW:PASS",
}


def run_example(name: str) -> list[str]:
    path = ROOT / "examples" / "advanced" / f"{name}.rpr"
    output: list[str] = []
    source = path.read_text(encoding="utf-8")
    Interpreter(output=output.append).run(source, str(path))
    return output


class LineConceptIntegrationTests(unittest.TestCase):
    def test_each_supplied_line_has_an_independent_executable_example(self) -> None:
        for name, marker in EXAMPLES.items():
            with self.subTest(example=name):
                output = run_example(name)
                self.assertEqual(output, [marker])


if __name__ == "__main__":
    unittest.main()
