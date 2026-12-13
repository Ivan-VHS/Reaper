from __future__ import annotations

import unittest
from pathlib import Path

from reaper.runtime import Interpreter


class BackendWebContractTests(unittest.TestCase):
    def test_reaper_native_route_and_feature_registry(self) -> None:
        root = Path(__file__).resolve().parents[1]
        source = (root / "backend" / "web.v1.rpr").read_text(encoding="utf-8")
        output: list[str] = []
        interpreter = Interpreter(output=output.append)

        interpreter.run(source, filename="backend/web.v1.rpr", engine="interpreter")

        self.assertIn("REAPER_WEB_BACKEND_V1:PASS", output)


if __name__ == "__main__":
    unittest.main()
