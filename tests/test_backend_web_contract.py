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

        interpreter.run(source, filename="backend/web.v1.rpr", engine="treewalk")

        self.assertIn("REAPER_WEB_BACKEND_V1:PASS", output)
        self.assertIn('"http.request_head"', source)
        self.assertIn('"http.application_runtime"', source)
        self.assertIn('"http.template_renderer"', source)


if __name__ == "__main__":
    unittest.main()
