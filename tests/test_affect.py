from __future__ import annotations

from pathlib import Path
import unittest

from reaper.runtime import Interpreter


ROOT = Path(__file__).resolve().parents[1]


class AffectFrameworkTests(unittest.TestCase):
    def test_affective_state_extension_acceptance_program(self) -> None:
        source_path = ROOT / "examples" / "affect.rpr"
        output: list[str] = []
        interpreter = Interpreter(output=output.append)

        interpreter.run(
            source_path.read_text(encoding="utf-8"),
            filename=str(source_path),
        )

        self.assertEqual(output, ["AFFECT_OK"])


if __name__ == "__main__":
    unittest.main()
