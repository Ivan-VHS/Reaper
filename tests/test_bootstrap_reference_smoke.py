"""Cross-feature smoke for the reference runtime during native bootstrap work."""

from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper import Interpreter


class BootstrapReferenceSmokeTests(unittest.TestCase):
    def test_function_loop_list_import_and_output_on_both_engines(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-bootstrap-smoke-") as directory:
            root = Path(directory)
            helper = root / "helper.rpr"
            entry = root / "main.rpr"

            helper.write_text(
                """export craft increment(value) {
    yield value + 1
}
""",
                encoding="utf-8",
            )
            entry.write_text(
                """import "helper.rpr" as helper

craft sum_items(values) {
    vary total := 0
    each item in values {
        change total := total + item
    }
    yield total
}

make values := [1, 2, 3]
emit helper["increment"](sum_items(values))
""",
                encoding="utf-8",
            )

            for engine in ("treewalk", "vm"):
                with self.subTest(engine=engine):
                    output: list[str] = []
                    interpreter = Interpreter(output=output.append)
                    interpreter.run(
                        entry.read_text(encoding="utf-8"),
                        str(entry),
                        engine=engine,
                    )
                    self.assertEqual(output, ["7"])


if __name__ == "__main__":
    unittest.main()
