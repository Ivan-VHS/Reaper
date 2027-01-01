"""Launch Reaper Studio and persist startup exceptions for screenshot CI diagnostics."""
from __future__ import annotations

import traceback
from pathlib import Path
import sys

log_path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("reaper-studio-startup.log")
try:
    from reaper.desktop import main

    raise SystemExit(main())
except BaseException:
    log_path.write_text(traceback.format_exc(), encoding="utf-8")
    raise
