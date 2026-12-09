from __future__ import annotations

import os
import subprocess
import tempfile
import unittest
from pathlib import Path

from reaper.native_compiler import (
    NativeToolchainError,
    build_executable,
    find_c_compiler,
)
from reaper.runtime import Interpreter


ROOT = Path(__file__).resolve().parents[1]
MODULE_PATH = ROOT / "stdlib" / "martial_guardian.rpr"
RUNTIME_FIXTURE_PATH = ROOT / "tests" / "martial_guardian_conformance.rpr"
NATIVE_DRIVER_PATH = ROOT / "tests" / "martial_guardian_native_driver.rpr"

EXPECTED_SCORES = [
    "57", "53", "52", "58", "59", "60", "59", "55", "58", "57",
    "52", "58", "59", "55", "61", "53", "55", "55", "55", "57",
    "0", "100", "-1", "-1",
]


class MartialGuardianRuntimeTests(unittest.TestCase):
    def _run_reference(self, engine: str) -> list[str]:
        output: list[str] = []
        source = RUNTIME_FIXTURE_PATH.read_text(encoding="utf-8")
        Interpreter(output=output.append).run(
            source,
            str(RUNTIME_FIXTURE_PATH),
            engine=engine,
        )
        return output

    def test_treewalk_and_vm_match_all_twenty_profiles(self) -> None:
        expected = ["REAPER_MARTIAL_GUARDIAN_V1:PASS"]
        self.assertEqual(self._run_reference("treewalk"), expected)
        self.assertEqual(self._run_reference("vm"), expected)

    def test_native_aot_binary_matches_reference_profile_scores(self) -> None:
        try:
            compiler = find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")

        module_source = MODULE_PATH.read_text(encoding="utf-8")
        module_source = module_source.replace("export craft ", "craft ")
        driver_source = NATIVE_DRIVER_PATH.read_text(encoding="utf-8")
        combined_source = module_source + "\n" + driver_source

        with tempfile.TemporaryDirectory(prefix="reaper-martial-guardian-") as folder:
            executable_name = "martial-guardian.exe" if os.name == "nt" else "martial-guardian"
            executable = Path(folder) / executable_name
            build_executable(
                combined_source,
                executable,
                filename="martial_guardian_native.rpr",
                compiler=compiler,
            )
            result = subprocess.run(
                [str(executable)],
                capture_output=True,
                text=True,
                check=False,
            )

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")
        self.assertEqual(result.stdout.splitlines(), EXPECTED_SCORES)


if __name__ == "__main__":
    unittest.main()
