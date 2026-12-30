from __future__ import annotations

import os
import subprocess
import unittest
from pathlib import Path

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]
FIXTURE = ROOT / "tests" / "fixtures" / "dabi64_lir_smoke.rpr"


class Dabi64LirDifferentialTests(unittest.TestCase):
    def setUp(self) -> None:
        compiler = os.environ.get("REAPER_NATIVE_COMPILER")
        if not compiler:
            self.skipTest("REAPER_NATIVE_COMPILER is not set")
        self.compiler = Path(compiler)
        if not self.compiler.is_file():
            self.skipTest("native reaper-c binary is not available")

    def test_native_lir_matches_reference_runtime(self) -> None:
        source = FIXTURE.read_text(encoding="utf-8")
        reference_output: list[str] = []
        Interpreter(output=reference_output.append).run(source, str(FIXTURE))

        native = subprocess.run(
            [str(self.compiler), "--run-dabi64-program", str(FIXTURE)],
            cwd=ROOT,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(native.returncode, 0, native.stderr)
        self.assertEqual(native.stderr, "")
        self.assertEqual(native.stdout.splitlines(), reference_output)

    def test_unsupported_f64_fails_closed_without_reference_fallback(self) -> None:
        unsupported = ROOT / "tests" / "fixtures" / "dabi64_lir_unsupported_f64.rpr"
        native = subprocess.run(
            [str(self.compiler), "--run-dabi64-program", str(unsupported)],
            cwd=ROOT,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertNotEqual(native.returncode, 0)
        self.assertIn("DABI64", native.stderr)
        self.assertEqual(native.stdout, "")


if __name__ == "__main__":
    unittest.main()
