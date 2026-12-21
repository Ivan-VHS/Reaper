from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class PrismExampleTests(unittest.TestCase):
    def test_documented_example_runs_on_both_reference_engines(self) -> None:
        source = Path("examples/prism_dual_anchor.rpr").read_text(encoding="utf-8")
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            Interpreter(output=output.append).run(source, filename="examples/prism_dual_anchor.rpr", engine=engine)
            with self.subTest(engine=engine):
                self.assertEqual(output, ["8", "sealed", "2"])


if __name__ == "__main__":
    unittest.main()
