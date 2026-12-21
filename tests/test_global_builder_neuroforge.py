from __future__ import annotations

import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def test_global_builder_neuroforge_reaper_contract() -> None:
    fixture = ROOT / "applications" / "global_native_builder_neuro" / "checks.rpr"
    result = subprocess.run(
        [sys.executable, "-m", "reaper", str(fixture)],
        cwd=ROOT,
        check=False,
        capture_output=True,
        text=True,
    )
    assert result.returncode == 0, result.stdout + result.stderr
    assert "GLOBAL_NATIVE_BUILDER_NEUROFORGE_456_OK" in result.stdout
