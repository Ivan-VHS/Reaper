from __future__ import annotations
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
C_COMPILER = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")


class SelfHostedCompilerCliTests(unittest.TestCase):
    def _source(self, directory: Path, contents: str) -> Path:
        source = directory / "program.rpr"
        source.write_text(contents, encoding="utf-8")
        return source

    def _run_cli(self, source: Path, *arguments: str) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [sys.executable, "-m", "reaper", "compile", str(source), *arguments],
            cwd=ROOT, text=True, capture_output=True, check=False, timeout=180,
        )

    def test_emits_c_from_the_reaper_authored_compiler(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-compile-cli-") as folder:
            directory = Path(folder)
            source = self._source(directory,
                "vary total := 0\nloop while total < 5 {\n change total := total + 1\n}\nemit total\n")
            generated = directory / "program.c"
            result = self._run_cli(source, "--emit-c", str(generated))
            self.assertEqual(result.returncode, 0, msg=result.stderr)
            c_source = generated.read_text(encoding="utf-8")
            self.assertIn('#include "reaper/compiler_runtime.h"', c_source)
            self.assertIn("rpr_add_i64", c_source)
            self.assertNotIn("static inline int rpr_add_i64", c_source)

    @unittest.skipUnless(C_COMPILER, "a GCC-compatible C17 compiler is required")
    def test_builds_and_executes_native_cfg_program(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-compile-cli-") as folder:
            directory = Path(folder)
            source = self._source(directory,
                "vary total := 0\nloop while total < 5 {\n change total := total + 1\n}\nemit total\n")
            executable = directory / ("program.exe" if os.name == "nt" else "program")
            result = self._run_cli(source, "--native", str(executable), "--cc", C_COMPILER, "--json")
            self.assertEqual(result.returncode, 0, msg=result.stderr or result.stdout)
            self.assertTrue(executable.is_file())
            executed = subprocess.run([str(executable)], text=True, capture_output=True,
                                      check=False, timeout=10)
            self.assertEqual(executed.returncode, 0, msg=executed.stderr)
            self.assertEqual(executed.stdout, "5\n")

    def test_unsupported_native_value_fails_with_source_diagnostic(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-compile-cli-") as folder:
            source = self._source(Path(folder), 'emit "not native yet"\n')
            result = self._run_cli(source, "--emit-c", str(Path(folder) / "program.c"))
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("RPR-E5003", result.stderr)


if __name__ == "__main__":
    unittest.main()
