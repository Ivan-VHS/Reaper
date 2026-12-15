from __future__ import annotations

import json

import pytest

from reaper.mora_shell import initial_panel_widths, load_shell_layout


def test_mora_shell_contract_defines_three_distinct_zones():
    layout = load_shell_layout()
    assert set(("navigation", "workspace", "inspector")) <= set(layout["panels"])
    assert layout["window"]["minimum_width"] >= (
        layout["panels"]["navigation"]["minimum_width"]
        + layout["panels"]["workspace"]["minimum_width"]
        + layout["panels"]["inspector"]["minimum_width"]
    )


def test_initial_panel_widths_follow_the_shared_contract():
    layout = load_shell_layout()
    assert initial_panel_widths(layout) == (224, 256)


def test_shell_contract_rejects_unsafe_or_inconsistent_panel_widths(tmp_path):
    layout = load_shell_layout()
    layout["panels"]["inspector"]["preferred_width"] = 9999
    source = tmp_path / "shell.json"
    source.write_text(json.dumps(layout), encoding="utf-8")
    with pytest.raises(ValueError, match="preferred/maximum"):
        load_shell_layout(source)


def test_shell_contract_rejects_non_local_configuration(tmp_path):
    layout = load_shell_layout()
    layout["security"]["local_only"] = False
    source = tmp_path / "shell.json"
    source.write_text(json.dumps(layout), encoding="utf-8")
    with pytest.raises(ValueError, match="local-only"):
        load_shell_layout(source)
