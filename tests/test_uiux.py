from __future__ import annotations

from pathlib import Path

import pytest

from reaper.uiux import (
    APPLICATION_SCHEMA,
    UiUxError,
    catalog_summary,
    effective_motion_duration,
    find_tool,
    load_catalog,
    load_manifest,
    render_html,
    responsive_grid_plan,
    validate_manifest,
)


def valid_manifest() -> dict:
    return {
        "schema": APPLICATION_SCHEMA,
        "id": "sample-app",
        "name": "Sample App",
        "version": "1.0.0",
        "theme": "mora",
        "motion": "normal",
        "screens": [{
            "id": "overview",
            "title": "Overview",
            "components": [
                {"id": "title", "type": "heading", "label": "Overview"},
                {"id": "open", "type": "button", "label": "Open project", "action": "project.open"},
                {"id": "metrics", "type": "metric_grid", "items": [{"label": "Projects", "value": 3}]},
            ],
        }],
    }


def test_catalog_contains_233_tools_in_11_categories():
    entries = load_catalog()
    summary = catalog_summary()
    assert len(entries) == 233
    assert summary["category_count"] == 11
    assert {entry["id"] for entry in entries} == set(range(1, 234))
    assert find_tool("Tkinter/ttk")["integration_tier"] == "native-renderer"
    assert find_tool("Figma")["integration_tier"] == "catalog-only"


def test_manifest_accepts_a_valid_native_application():
    assert validate_manifest(valid_manifest()) == []


@pytest.mark.parametrize(("mutate", "expected"), [
    (lambda value: value.update(schema="wrong/v1"), "RPR-UIUX-E-SCHEMA"),
    (lambda value: value.update(theme="ultraviolet"), "RPR-UIUX-E-THEME"),
    (lambda value: value["screens"][0]["components"][1].update(label=""), "RPR-UIUX-E-ACCESSIBLE-LABEL"),
    (lambda value: value["screens"][0]["components"][1].update(action="Bad Action"), "RPR-UIUX-E-ACTION"),
    (lambda value: value["screens"][0]["components"].append(value["screens"][0]["components"][0]), "RPR-UIUX-E-DUPLICATE-ID"),
    (lambda value: value["screens"][0]["components"].append({"id": "bad", "type": "unknown"}), "RPR-UIUX-E-COMPONENT-TYPE"),
    (lambda value: value["screens"][0]["components"].append({"id": "bad", "type": "progress", "label": "Coverage", "value": 101}), "RPR-UIUX-E-PROGRESS"),
])
def test_manifest_rejects_invalid_or_inaccessible_components(mutate, expected):
    manifest = valid_manifest()
    mutate(manifest)
    assert expected in {issue["code"] for issue in validate_manifest(manifest)}


def test_manifest_rejects_wrong_table_row_width():
    manifest = valid_manifest()
    manifest["screens"][0]["components"].append({
        "id": "table", "type": "table", "columns": ["A", "B"], "rows": [["only-one"]]
    })
    assert any(issue["code"] == "RPR-UIUX-E-TABLE-ROW" for issue in validate_manifest(manifest))


def test_manifest_rejects_non_string_theme_and_component_type():
    manifest = valid_manifest()
    manifest["theme"] = []
    manifest["screens"][0]["components"][0]["type"] = []
    codes = {issue["code"] for issue in validate_manifest(manifest)}
    assert "RPR-UIUX-E-THEME" in codes
    assert "RPR-UIUX-E-COMPONENT-TYPE" in codes


def test_manifest_rejects_unhashable_variant_and_non_finite_metric_values():
    manifest = valid_manifest()
    button = manifest["screens"][0]["components"][1]
    button["variant"] = []
    manifest["screens"][0]["components"].append({
        "id": "metrics-bad",
        "type": "metric_grid",
        "items": [{"label": "Coverage", "value": float("nan")}],
    })
    codes = {issue["code"] for issue in validate_manifest(manifest)}
    assert "RPR-UIUX-E-VARIANT" in codes
    assert "RPR-UIUX-E-METRIC-GRID" in codes


def test_responsive_grid_has_stable_bounds():
    assert responsive_grid_plan(7, 500, 224, 16) == (2, 4)
    assert responsive_grid_plan(3, 80, 224, 16) == (1, 3)
    assert responsive_grid_plan(4, 1200, 224, 16) == (4, 1)
    with pytest.raises(UiUxError):
        responsive_grid_plan(0, 500)


def test_motion_preferences_override_requested_spatial_motion():
    assert effective_motion_duration(220, reduce_motion=True) == 0
    assert effective_motion_duration(220, eco_visuals=True) <= 80
    assert effective_motion_duration(140) == 140


def test_html_preview_escapes_untrusted_content_and_has_no_script_runtime():
    manifest = valid_manifest()
    manifest["name"] = "<script>alert(1)</script>"
    output = render_html(manifest)
    assert "&lt;script&gt;" in output
    assert "<script>" not in output
    assert 'aria-label="Application screens"' in output
    assert 'data-action="project.open"' in output
    assert 'disabled aria-disabled="true"' in output


def test_manifest_loader_rejects_duplicate_json_keys_and_symlinks(tmp_path: Path):
    duplicate = tmp_path / "duplicate.json"
    duplicate.write_text('{"schema":"one","schema":"two"}', encoding="utf-8")
    with pytest.raises(UiUxError, match="duplicate JSON key"):
        load_manifest(duplicate)
    link = tmp_path / "linked.json"
    link.symlink_to(duplicate)
    with pytest.raises(UiUxError, match="symbolic link"):
        load_manifest(link)


def test_unknown_top_level_fields_are_rejected():
    manifest = valid_manifest()
    manifest["execute_shell"] = True
    assert any(issue["code"] == "RPR-UIUX-E-UNKNOWN-FIELD" for issue in validate_manifest(manifest))
