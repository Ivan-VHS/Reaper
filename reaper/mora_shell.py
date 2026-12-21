"""Validated panel metrics for the shared Mora native desktop shell."""
from __future__ import annotations

import json
from pathlib import Path
from typing import Any

_LAYOUT_PATH = Path(__file__).resolve().parents[1] / "mora" / "shell-layout.v1.json"


def load_shell_layout(path: str | Path | None = None) -> dict[str, Any]:
    """Load and validate the versioned shell contract before constructing widgets."""
    source = Path(path) if path is not None else _LAYOUT_PATH
    try:
        layout = json.loads(source.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise ValueError(f"Cannot read Mora shell layout at {source}: {error}") from error

    if not isinstance(layout, dict) or layout.get("schema") != "mora.shell-layout.v1":
        raise ValueError("Unsupported Mora shell layout schema.")
    if layout.get("version") != 1:
        raise ValueError("Unsupported Mora shell layout version.")

    window = layout.get("window")
    panels = layout.get("panels")
    if not isinstance(window, dict) or not isinstance(panels, dict):
        raise ValueError("Mora shell layout must define window and panels.")

    for name in ("minimum_width", "minimum_height"):
        value = window.get(name)
        if not isinstance(value, int) or isinstance(value, bool) or value < 320:
            raise ValueError(f"Invalid shell window dimension: {name}.")

    for name in ("navigation", "workspace", "inspector"):
        panel = panels.get(name)
        if not isinstance(panel, dict):
            raise ValueError(f"Missing shell panel: {name}.")
        minimum = panel.get("minimum_width")
        if not isinstance(minimum, int) or isinstance(minimum, bool) or minimum < 1:
            raise ValueError(f"Invalid minimum width for {name}.")
        if name != "workspace":
            preferred = panel.get("preferred_width")
            maximum = panel.get("maximum_width")
            if (
                not isinstance(preferred, int)
                or isinstance(preferred, bool)
                or not isinstance(maximum, int)
                or isinstance(maximum, bool)
                or not minimum <= preferred <= maximum
            ):
                raise ValueError(f"Invalid preferred/maximum width for {name}.")

    security = layout.get("security")
    if not isinstance(security, dict) or security.get("local_only") is not True:
        raise ValueError("Mora shell must preserve its local-only boundary.")
    return layout


def initial_panel_widths(layout: dict[str, Any]) -> tuple[int, int]:
    """Return the initial navigation and inspector widths in logical pixels."""
    panels = layout["panels"]
    return panels["navigation"]["preferred_width"], panels["inspector"]["preferred_width"]
