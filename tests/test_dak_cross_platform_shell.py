from __future__ import annotations

import subprocess
import sys
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "examples" / "dak_cross_platform_shell.rpr"
EXPECTED = "dak-cross-platform-policy=OK\n"


class DAKCrossPlatformShellTests(unittest.TestCase):
    def test_desktop_and_mobile_contracts_match_across_reference_engines(self) -> None:
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                result = subprocess.run(
                    [sys.executable, "-m", "reaper", "--engine", engine, str(SOURCE)],
                    cwd=ROOT,
                    capture_output=True,
                    text=True,
                    encoding="utf-8",
                    timeout=30,
                    check=False,
                )
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertEqual(result.stdout, EXPECTED)

    def test_policy_modules_are_individually_parseable(self) -> None:
        modules = (
            ROOT / "targets" / "dak" / "ui_contract_v1.rpr",
            ROOT / "targets" / "dak" / "desktop_shell_v1.rpr",
            ROOT / "targets" / "dak" / "mobile_shell_v1.rpr",
            ROOT / "targets" / "dak" / "mora_adaptive_layout_v1.rpr",
        )
        for module in modules:
            with self.subTest(module=module.name):
                result = subprocess.run(
                    [sys.executable, "-m", "reaper", "--check", "--syntax-only", str(module)],
                    cwd=ROOT,
                    capture_output=True,
                    text=True,
                    encoding="utf-8",
                    timeout=30,
                    check=False,
                )
                self.assertEqual(result.returncode, 0, result.stderr)

    def test_source_is_parseable(self) -> None:
        result = subprocess.run(
            [sys.executable, "-m", "reaper", "--check", "--syntax-only", str(SOURCE)],
            cwd=ROOT,
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=30,
            check=False,
        )
        self.assertEqual(result.returncode, 0, result.stderr)


if __name__ == "__main__":
    unittest.main()
