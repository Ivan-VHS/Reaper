from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper.runtime import Interpreter


class BootstrapReferenceSmokeTests(unittest.TestCase):
    """One end-to-end fixture for the language features needed by the bootstrap."""

    def test_function_loop_list_import_and_output(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-bootstrap-smoke-") as folder:
            root = Path(folder)
            helper = root / "helper.rpr"
            entry = root / "main.rpr"
            helper.write_text(
                "export craft twice(value) {\n"
                "    yield value * 2\n"
                "}\n",
                encoding="utf-8",
            )
            source = (
                'import "helper.rpr" as helper\n'
                "craft sum_to(limit) {\n"
                "    vary total := 0\n"
                "    loop while total < limit {\n"
                "        change total := total + 1\n"
                "    }\n"
                "    yield total\n"
                "}\n"
                "make values := [helper.twice(2), helper.twice(3)]\n"
                "emit sum_to(3)\n"
                "emit values[1]\n"
            )
            entry.write_text(source, encoding="utf-8")

            output: list[str] = []
            interpreter = Interpreter(output=output.append, max_steps=10_000)
            interpreter.run(source, filename=str(entry), engine="treewalk")

            self.assertEqual(output, ["3", "6"])


if __name__ == "__main__":
    unittest.main()
