from __future__ import annotations

import subprocess
import sys
import unittest
from pathlib import Path


class StudioShellChromeTests(unittest.TestCase):
    def test_reaper_chrome_contract_executes(self) -> None:
        repository_root = Path(__file__).resolve().parents[1]
        contract = repository_root / "tests" / "studio_shell_chrome.rpr"
        result = subprocess.run(
            [sys.executable, "-m", "reaper", str(contract)],
            cwd=repository_root,
            capture_output=True,
            text=True,
            check=False,
            timeout=20,
        )
        self.assertEqual(
            result.returncode,
            0,
            msg=f"Reaper shell contract failed.\nstdout:\n{result.stdout}\nstderr:\n{result.stderr}",
        )
        self.assertIn("REAPER_STUDIO_CHROME:PASS", result.stdout)


if __name__ == "__main__":
    unittest.main()
