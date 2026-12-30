from __future__ import annotations

import subprocess
import sys
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
FIXTURE = ROOT / "tests" / "repository_fabric_v1.rpr"
MARKER = "REAPER_REPOSITORY_FABRIC_V1:PASS"


class RepositoryFabricTests(unittest.TestCase):
    def _run(self, *arguments: str) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [sys.executable, "-m", "reaper", *arguments, str(FIXTURE)],
            cwd=ROOT,
            capture_output=True,
            text=True,
            check=False,
            timeout=60,
        )

    def test_static_check_passes(self) -> None:
        result = self._run("--check")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_reference_runtime_passes(self) -> None:
        result = self._run()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn(MARKER, result.stdout)

    def test_bytecode_vm_passes(self) -> None:
        result = self._run("--engine", "vm")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn(MARKER, result.stdout)


if __name__ == "__main__":
    unittest.main()
