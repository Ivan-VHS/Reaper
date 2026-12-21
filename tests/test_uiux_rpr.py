from __future__ import annotations

import subprocess
import sys
from pathlib import Path


def test_reaper_native_uiux_contract_example_checks_and_runs():
    root = Path(__file__).resolve().parents[1]
    example = root / "examples" / "uiux" / "repository_workbench.rpr"
    checked = subprocess.run(
        [sys.executable, "-m", "reaper", "--check", str(example)],
        cwd=root, capture_output=True, text=True, check=False,
    )
    assert checked.returncode == 0, checked.stdout + checked.stderr
    executed = subprocess.run(
        [sys.executable, "-m", "reaper", str(example)],
        cwd=root, capture_output=True, text=True, check=False,
    )
    assert executed.returncode == 0, executed.stdout + executed.stderr
