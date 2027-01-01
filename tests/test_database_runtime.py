from __future__ import annotations

import unittest
from pathlib import Path

from reaper.runtime import Interpreter


ROOT = Path(__file__).resolve().parents[1]


class SQLiteRuntimeTests(unittest.TestCase):
    def test_sqlite_example_runs_in_reference_runtime_and_vm(self) -> None:
        source_path = ROOT / "examples" / "database_sqlite.rpr"
        source = source_path.read_text(encoding="utf-8")
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                output: list[str] = []
                interpreter = Interpreter(output=output.append, allow_native_ffi=True)
                interpreter.run(source, filename=str(source_path), engine=engine)
                self.assertIn("REAPER_DATABASE_SQLITE:PASS", output)

    def test_sqlite_api_requires_explicit_native_ffi_permission(self) -> None:
        source_path = ROOT / "examples" / "database_sqlite_disabled.rpr"
        source = source_path.read_text(encoding="utf-8")
        output: list[str] = []
        Interpreter(output=output.append, allow_native_ffi=False).run(
            source, filename=str(source_path)
        )
        self.assertIn("REAPER_DATABASE_SQLITE_DISABLED:PASS", output)


if __name__ == "__main__":
    unittest.main()
