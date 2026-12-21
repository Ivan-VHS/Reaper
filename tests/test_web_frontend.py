from __future__ import annotations

from pathlib import Path
import unittest

from reaper.runtime import Interpreter


ROOT = Path(__file__).resolve().parents[1]


class WebFrontendTests(unittest.TestCase):
    def test_reaper_web_frontend_contract_executes(self) -> None:
        source_path = ROOT / "examples" / "web_frontend_smoke.rpr"
        output: list[str] = []
        interpreter = Interpreter(output=output.append)

        interpreter.run(
            source_path.read_text(encoding="utf-8"),
            filename=str(source_path),
        )

        self.assertEqual(output, ["Reaper web frontend smoke checks passed"])


if __name__ == "__main__":
    unittest.main()
