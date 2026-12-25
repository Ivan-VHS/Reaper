from __future__ import annotations

import subprocess
import sys
from pathlib import Path


def test_reaper_ui_render_pipeline_contract_checks_and_runs() -> None:
    repository = Path(__file__).resolve().parents[1]
    fixture = repository / "tests" / "reaper_render_pipeline_conformance.rpr"

    checked = subprocess.run(
        [sys.executable, "-m", "reaper", "--check", str(fixture)],
        cwd=repository, capture_output=True, text=True, check=False,
    )
    assert checked.returncode == 0, checked.stdout + checked.stderr

    executed = subprocess.run(
        [sys.executable, "-m", "reaper", str(fixture)],
        cwd=repository, capture_output=True, text=True, check=False,
    )
    assert executed.returncode == 0, executed.stdout + executed.stderr
    assert "REAPER_UI_RENDER_PIPELINE_V1:PASS" in executed.stdout
