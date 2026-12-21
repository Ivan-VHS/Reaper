"""Manifest-driven Reaper UI/UX application foundry.

Reaper owns the portable application contract. This host module validates it,
exports safe previews and mounts native Tk/ttk controls. Third-party frameworks
remain explicit catalogue references until independently qualified.
"""
from __future__ import annotations

import html
import json
import math
import re
from collections import Counter
from pathlib import Path
from typing import Any, Callable

MAX_MANIFEST_BYTES = 2 * 1024 * 1024
MAX_SCREENS = 64
MAX_COMPONENTS = 256
MAX_COMPONENT_DEPTH = 4
APPLICATION_SCHEMA = "reaper.uiux.application/v1"
CATALOG_SCHEMA = "reaper.uiux.tool-catalog/v1"
_ID = re.compile(r"^[a-z][a-z0-9_-]{0,63}$")
_ACTION = re.compile(r"^[a-z][a-z0-9_.:-]{0,95}$")
COMPONENT_TYPES = {
    "heading", "text", "button", "badge", "card", "metric", "metric_grid",
    "table", "tabs", "input", "textarea", "select", "checkbox", "progress",
    "divider", "empty_state",
}
INTERACTIVE_TYPES = {"button", "input", "textarea", "select", "checkbox"}


class UiUxError(ValueError):
    """Invalid UI/UX manifest, catalogue or renderer request."""


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise UiUxError(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def _reject_constant(value: str) -> None:
    raise UiUxError(f"non-finite JSON number is not permitted: {value}")


def load_manifest(path: str | Path) -> dict[str, Any]:
    """Read a bounded UTF-8 JSON manifest without following symlinks."""
    source = Path(path).expanduser()
    if source.is_symlink():
        raise UiUxError("manifest must not be a symbolic link")
    try:
        resolved = source.resolve(strict=True)
        if not resolved.is_file():
            raise UiUxError("manifest path must be a regular file")
        if resolved.stat().st_size > MAX_MANIFEST_BYTES:
            raise UiUxError(f"manifest exceeds {MAX_MANIFEST_BYTES} bytes")
        raw = resolved.read_bytes()
    except OSError as error:
        raise UiUxError(f"cannot read manifest: {error}") from error
    try:
        value = json.loads(
            raw.decode("utf-8"),
            object_pairs_hook=_unique_object,
            parse_constant=_reject_constant,
        )
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise UiUxError(f"invalid UTF-8 JSON manifest: {error}") from error
    if not isinstance(value, dict):
        raise UiUxError("manifest root must be a JSON object")
    return value


def _catalog_path() -> Path:
    return Path(__file__).with_name("uiux_catalog.v1.json")


def load_catalog(path: str | Path | None = None) -> list[dict[str, Any]]:
    """Load and verify all 233 tools grouped into their source categories."""
    source = Path(path) if path is not None else _catalog_path()
    try:
        value = json.loads(source.read_text(encoding="utf-8"), object_pairs_hook=_unique_object)
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as error:
        raise UiUxError(f"cannot load UI/UX catalogue: {error}") from error
    if not isinstance(value, dict) or value.get("schema") != CATALOG_SCHEMA:
        raise UiUxError("unsupported UI/UX catalogue schema")
    categories = value.get("categories")
    if not isinstance(categories, list):
        raise UiUxError("catalogue categories must be an array")

    entries: list[dict[str, Any]] = []
    seen_ids: set[int] = set()
    seen_names: set[str] = set()
    seen_categories: set[str] = set()
    for category in categories:
        if not isinstance(category, dict):
            raise UiUxError("catalogue category must be an object")
        category_id = category.get("id")
        category_name = category.get("name")
        tools = category.get("tools")
        if not isinstance(category_id, str) or not category_id or category_id in seen_categories:
            raise UiUxError("catalogue category IDs must be unique non-empty text")
        if not isinstance(category_name, str) or not category_name.strip() or not isinstance(tools, list):
            raise UiUxError(f"invalid catalogue category: {category_id}")
        seen_categories.add(category_id)
        for item in tools:
            if not isinstance(item, dict):
                raise UiUxError(f"invalid tool entry in {category_id}")
            tool_id = item.get("id")
            name = item.get("name")
            if not isinstance(tool_id, int) or isinstance(tool_id, bool) or tool_id < 1 or tool_id in seen_ids:
                raise UiUxError("catalogue tool IDs must be unique positive integers")
            if not isinstance(name, str) or not name.strip() or name.casefold() in seen_names:
                raise UiUxError(f"invalid or duplicate catalogue tool name: {name!r}")
            if item.get("integration_tier") not in {"native-renderer", "catalog-only"}:
                raise UiUxError(f"unsupported integration tier for {name}")
            hint = item.get("license_hint", "not-stated")
            if hint not in {"OSS", "free-tier", "not-stated"}:
                raise UiUxError(f"unsupported license hint for {name}")
            seen_ids.add(tool_id)
            seen_names.add(name.casefold())
            entries.append({**item, "category_id": category_id, "category": category_name})

    if len(categories) != 11 or len(entries) != 233:
        raise UiUxError(f"expected 11 categories and 233 entries, found {len(categories)} and {len(entries)}")
    if seen_ids != set(range(1, 234)):
        raise UiUxError("catalogue IDs must cover the inclusive range 1..233")
    return entries


def catalog_summary() -> dict[str, Any]:
    entries = load_catalog()
    categories = Counter(entry["category"] for entry in entries)
    tiers = Counter(entry["integration_tier"] for entry in entries)
    return {
        "schema": CATALOG_SCHEMA,
        "tool_count": len(entries),
        "category_count": len(categories),
        "integration_tiers": dict(sorted(tiers.items())),
        "categories": [{"name": name, "count": count} for name, count in categories.items()],
        "licensing_note": "OSS/free-tier hints reproduce the supplied list; verify current terms before adoption.",
    }


def find_tool(reference: int | str) -> dict[str, Any] | None:
    for entry in load_catalog():
        if reference == entry["id"] or (
            isinstance(reference, str) and reference.casefold() == entry["name"].casefold()
        ):
            return entry
    return None


def responsive_grid_plan(
    item_count: int,
    available_width: float,
    minimum_item_width: float = 224.0,
    gap: float = 16.0,
) -> tuple[int, int]:
    """Return a deterministic row-major responsive grid plan."""
    values = (available_width, minimum_item_width, gap)
    if not isinstance(item_count, int) or isinstance(item_count, bool) or not 1 <= item_count <= 512:
        raise UiUxError("item_count must be an integer in the range 1..512")
    if any(not isinstance(value, (int, float)) or isinstance(value, bool) or not math.isfinite(value) for value in values):
        raise UiUxError("grid dimensions must be finite numbers")
    if not 0 < available_width <= 1_000_000 or not 1 <= minimum_item_width <= 4096 or not 0 <= gap <= 256:
        raise UiUxError("grid dimensions are outside the supported bounds")
    columns = max(1, min(item_count, int((available_width + gap) // (minimum_item_width + gap))))
    return columns, (item_count + columns - 1) // columns


def effective_motion_duration(
    requested_ms: int, *, reduce_motion: bool = False, eco_visuals: bool = False
) -> int:
    """Apply Reaper Studio's existing reduced-motion and eco policy."""
    if not isinstance(requested_ms, int) or isinstance(requested_ms, bool) or not 0 <= requested_ms <= 60_000:
        raise UiUxError("motion duration must be an integer in the range 0..60000")
    if not isinstance(reduce_motion, bool) or not isinstance(eco_visuals, bool):
        raise UiUxError("motion preferences must be boolean")
    if reduce_motion:
        return 0
    if eco_visuals:
        return min(requested_ms, 80)
    if requested_ms == 220:
        from .ui_motion import MotionPreferences, duration_for
        return duration_for("spatial", MotionPreferences())
    return requested_ms


def _is_text(value: Any, maximum: int = 4096, allow_empty: bool = False) -> bool:
    return isinstance(value, str) and len(value) <= maximum and (allow_empty or bool(value.strip()))


def validate_manifest(manifest: dict[str, Any]) -> list[dict[str, str]]:
    """Return stable machine-readable contract and accessibility violations."""
    issues: list[dict[str, str]] = []

    def issue(code: str, path: str, message: str) -> None:
        issues.append({"code": code, "path": path, "message": message})

    if not isinstance(manifest, dict):
        return [{"code": "RPR-UIUX-E-ROOT", "path": "$", "message": "manifest root must be an object"}]

    allowed = {"schema", "id", "name", "version", "description", "theme", "motion", "shell", "screens"}
    for key in sorted(set(manifest) - allowed):
        issue("RPR-UIUX-E-UNKNOWN-FIELD", f"$.{key}", "unknown application field")
    if manifest.get("schema") != APPLICATION_SCHEMA:
        issue("RPR-UIUX-E-SCHEMA", "$.schema", f"schema must be {APPLICATION_SCHEMA}")
    for field in ("id", "name", "version"):
        value = manifest.get(field)
        valid = _is_text(value, 128)
        if field == "id":
            valid = valid and _ID.fullmatch(value) is not None
        if not valid:
            issue("RPR-UIUX-E-IDENTITY", f"$.{field}", f"{field} must be non-empty valid text")
    if not _is_text(manifest.get("description", ""), 2000, allow_empty=True):
        issue("RPR-UIUX-E-DESCRIPTION", "$.description", "description must be text up to 2000 characters")

    try:
        from .ui_theme import PALETTES
        valid_themes = set(PALETTES)
    except Exception:
        valid_themes = {"light", "dark", "dawn", "sunset", "night", "mora"}
    theme = manifest.get("theme", "mora")
    if not isinstance(theme, str) or theme not in valid_themes:
        issue("RPR-UIUX-E-THEME", "$.theme", f"unsupported theme: {theme!r}")
    motion = manifest.get("motion", "normal")
    if not isinstance(motion, str) or motion not in {"normal", "expressive", "reduced", "eco"}:
        issue("RPR-UIUX-E-MOTION", "$.motion", "motion must be normal, expressive, reduced or eco")

    shell = manifest.get("shell", {})
    if not isinstance(shell, dict):
        issue("RPR-UIUX-E-SHELL", "$.shell", "shell must be an object")
    else:
        for key in ("sidebar", "topbar"):
            if key in shell and not isinstance(shell[key], bool):
                issue("RPR-UIUX-E-SHELL", f"$.shell.{key}", f"{key} must be boolean")
        for key in set(shell) - {"sidebar", "topbar"}:
            issue("RPR-UIUX-E-UNKNOWN-FIELD", f"$.shell.{key}", "unknown shell field")

    screens = manifest.get("screens")
    if not isinstance(screens, list) or not 1 <= len(screens) <= MAX_SCREENS:
        issue("RPR-UIUX-E-SCREENS", "$.screens", f"screens must contain 1..{MAX_SCREENS} entries")
        return issues

    seen_ids: set[str] = set()
    component_count = 0
    component_fields = {
        "id", "type", "label", "action", "variant", "tone", "value", "items",
        "columns", "rows", "options", "components", "message", "name",
    }

    def add_id(value: Any, path: str, code: str) -> None:
        if not _is_text(value, 64) or _ID.fullmatch(value) is None:
            issue(code, path, "ID must be lowercase kebab/snake text")
        elif value in seen_ids:
            issue("RPR-UIUX-E-DUPLICATE-ID", path, f"duplicate ID: {value}")
        else:
            seen_ids.add(value)

    def walk_component(component: Any, path: str, depth: int) -> None:
        nonlocal component_count
        component_count += 1
        if component_count > MAX_COMPONENTS:
            issue("RPR-UIUX-E-COMPONENT-LIMIT", path, f"application exceeds {MAX_COMPONENTS} components")
            return
        if depth > MAX_COMPONENT_DEPTH:
            issue("RPR-UIUX-E-DEPTH", path, f"component nesting exceeds {MAX_COMPONENT_DEPTH}")
            return
        if not isinstance(component, dict):
            issue("RPR-UIUX-E-COMPONENT", path, "component must be an object")
            return
        kind = component.get("type")
        if not isinstance(kind, str) or kind not in COMPONENT_TYPES:
            issue("RPR-UIUX-E-COMPONENT-TYPE", f"{path}.type", f"unsupported component type: {kind!r}")
            return
        for key in set(component) - component_fields:
            issue("RPR-UIUX-E-UNKNOWN-FIELD", f"{path}.{key}", "unknown component field")
        add_id(component.get("id"), f"{path}.id", "RPR-UIUX-E-COMPONENT-ID")
        label = component.get("label")
        if (kind in INTERACTIVE_TYPES or kind in {"heading", "text", "badge", "empty_state", "metric", "progress", "card"}) and not _is_text(label, 512):
            issue("RPR-UIUX-E-ACCESSIBLE-LABEL", f"{path}.label", f"{kind} requires a non-empty accessible label")
        if kind == "button":
            action = component.get("action")
            if action is not None and (not _is_text(action, 96) or _ACTION.fullmatch(action) is None):
                issue("RPR-UIUX-E-ACTION", f"{path}.action", "action must be a stable lowercase action key")
            variant = component.get("variant", "secondary")
            if not isinstance(variant, str) or variant not in {"primary", "secondary", "destructive", "quiet"}:
                issue("RPR-UIUX-E-VARIANT", f"{path}.variant", "unsupported button variant")
        elif kind == "metric":
            value = component.get("value")
            if isinstance(value, bool) or not isinstance(value, (str, int, float)):
                issue("RPR-UIUX-E-METRIC", f"{path}.value", "metric requires a text or numeric value")
            elif isinstance(value, float) and not math.isfinite(value):
                issue("RPR-UIUX-E-METRIC", f"{path}.value", "metric value must be finite")
        elif kind == "metric_grid":
            items = component.get("items")
            if not isinstance(items, list) or not 1 <= len(items) <= 8:
                issue("RPR-UIUX-E-METRIC-GRID", f"{path}.items", "metric_grid requires 1..8 items")
            else:
                for index, item in enumerate(items):
                    valid_value = isinstance(item, dict) and not isinstance(item.get("value"), bool) and isinstance(item.get("value"), (str, int, float))
                    if valid_value and isinstance(item["value"], float):
                        valid_value = math.isfinite(item["value"])
                    if not isinstance(item, dict) or not _is_text(item.get("label")) or not valid_value:
                        issue("RPR-UIUX-E-METRIC-GRID", f"{path}.items[{index}]", "each metric needs a label and finite text or numeric value")
        elif kind == "table":
            columns = component.get("columns")
            rows = component.get("rows", [])
            if not isinstance(columns, list) or not 1 <= len(columns) <= 12 or any(not _is_text(value, 128) for value in columns):
                issue("RPR-UIUX-E-TABLE", f"{path}.columns", "table requires 1..12 named columns")
            if not isinstance(rows, list) or len(rows) > 500:
                issue("RPR-UIUX-E-TABLE", f"{path}.rows", "table rows must be an array of at most 500 rows")
            elif isinstance(columns, list):
                for index, row in enumerate(rows):
                    valid_row = isinstance(row, list) and len(row) == len(columns)
                    if valid_row:
                        valid_row = all(
                            isinstance(value, (str, int, float, bool)) and
                            not (isinstance(value, float) and not math.isfinite(value))
                            for value in row
                        )
                    if not valid_row:
                        issue("RPR-UIUX-E-TABLE-ROW", f"{path}.rows[{index}]", "row values must be finite and match the table columns")
                        break
        elif kind == "select":
            options = component.get("options")
            if not isinstance(options, list) or not 1 <= len(options) <= 64 or any(not _is_text(value, 160) for value in options):
                issue("RPR-UIUX-E-OPTIONS", f"{path}.options", "select requires 1..64 text options")
        elif kind == "progress":
            value = component.get("value")
            if isinstance(value, bool) or not isinstance(value, (int, float)) or not math.isfinite(value) or not 0 <= value <= 100:
                issue("RPR-UIUX-E-PROGRESS", f"{path}.value", "progress value must be between 0 and 100")
        elif kind == "empty_state" and not _is_text(component.get("message", ""), 2000, allow_empty=True):
            issue("RPR-UIUX-E-MESSAGE", f"{path}.message", "empty-state message must be text")

        if kind in {"card", "tabs"}:
            if kind == "card":
                children = component.get("components", [])
                child_path = f"{path}.components"
                if not isinstance(children, list):
                    issue("RPR-UIUX-E-CHILDREN", child_path, "card components must be an array")
                    children = []
                groups = [(child, f"{child_path}[{index}]") for index, child in enumerate(children)]
            else:
                items = component.get("items")
                if not isinstance(items, list) or not 1 <= len(items) <= 8:
                    issue("RPR-UIUX-E-TABS", f"{path}.items", "tabs requires 1..8 tab definitions")
                    items = []
                groups = []
                for index, tab in enumerate(items):
                    tab_path = f"{path}.items[{index}]"
                    if not isinstance(tab, dict) or not _is_text(tab.get("id"), 64) or not _is_text(tab.get("label"), 128):
                        issue("RPR-UIUX-E-TAB", tab_path, "tab requires an ID and accessible label")
                        continue
                    add_id(tab["id"], f"{tab_path}.id", "RPR-UIUX-E-TAB-ID")
                    children = tab.get("components", [])
                    if not isinstance(children, list):
                        issue("RPR-UIUX-E-CHILDREN", f"{tab_path}.components", "tab components must be an array")
                        continue
                    groups.extend((child, f"{tab_path}.components[{child_index}]") for child_index, child in enumerate(children))
            for child, child_path in groups:
                walk_component(child, child_path, depth + 1)

    for index, screen in enumerate(screens):
        path = f"$.screens[{index}]"
        if not isinstance(screen, dict):
            issue("RPR-UIUX-E-SCREEN", path, "screen must be an object")
            continue
        for key in set(screen) - {"id", "title", "components"}:
            issue("RPR-UIUX-E-UNKNOWN-FIELD", f"{path}.{key}", "unknown screen field")
        add_id(screen.get("id"), f"{path}.id", "RPR-UIUX-E-SCREEN-ID")
        if not _is_text(screen.get("title"), 160):
            issue("RPR-UIUX-E-SCREEN-TITLE", f"{path}.title", "screen requires a title")
        components = screen.get("components")
        if not isinstance(components, list) or len(components) > MAX_COMPONENTS:
            issue("RPR-UIUX-E-COMPONENTS", f"{path}.components", "screen components must be a bounded array")
            continue
        for component_index, component in enumerate(components):
            walk_component(component, f"{path}.components[{component_index}]", 1)
    return issues


def _require_valid(manifest: dict[str, Any]) -> None:
    issues = validate_manifest(manifest)
    if issues:
        first = issues[0]
        raise UiUxError(f"{first['code']} at {first['path']}: {first['message']}")


def _render_html_component(component: dict[str, Any]) -> str:
    kind = component["type"]
    component_id = html.escape(str(component["id"]), quote=True)
    label = html.escape(str(component.get("label", "")))
    if kind == "heading":
        return f'<h2 id="{component_id}">{label}</h2>'
    if kind == "text":
        return f'<p id="{component_id}">{label}</p>'
    if kind == "button":
        action = component.get("action")
        action_attr = f' data-action="{html.escape(action, quote=True)}"' if action else ""
        variant = html.escape(component.get("variant", "secondary"), quote=True)
        return f'<button class="button {variant}" id="{component_id}"{action_attr} disabled aria-disabled="true">{label}</button>'
    if kind == "badge":
        tone = html.escape(str(component.get("tone", "neutral")), quote=True)
        return f'<span class="badge {tone}" id="{component_id}">{label}</span>'
    if kind == "metric":
        return f'<article class="metric" id="{component_id}"><span>{label}</span><strong>{html.escape(str(component["value"]))}</strong></article>'
    if kind == "metric_grid":
        cards = "".join(
            f'<article class="metric"><span>{html.escape(str(item["label"]))}</span><strong>{html.escape(str(item["value"]))}</strong></article>'
            for item in component["items"]
        )
        return f'<section class="metric-grid" id="{component_id}">{cards}</section>'
    if kind == "table":
        headings = "".join(f'<th scope="col">{html.escape(str(value))}</th>' for value in component["columns"])
        rows = "".join(
            "<tr>" + "".join(f"<td>{html.escape(str(value))}</td>" for value in row) + "</tr>"
            for row in component.get("rows", [])
        )
        return f'<div class="table-wrap" id="{component_id}"><table><thead><tr>{headings}</tr></thead><tbody>{rows}</tbody></table></div>'
    if kind in INTERACTIVE_TYPES:
        name = html.escape(str(component.get("name", component_id)), quote=True)
        if kind == "input":
            control = f'<input id="{component_id}" name="{name}" aria-label="{label}">'
        elif kind == "textarea":
            control = f'<textarea id="{component_id}" name="{name}" aria-label="{label}"></textarea>'
        elif kind == "select":
            options = "".join(f'<option>{html.escape(str(value))}</option>' for value in component["options"])
            control = f'<select id="{component_id}" name="{name}" aria-label="{label}">{options}</select>'
        else:
            control = f'<input type="checkbox" id="{component_id}" name="{name}" aria-label="{label}">'
        return f'<label class="field" for="{component_id}"><span>{label}</span>{control}</label>'
    if kind == "progress":
        value = float(component["value"])
        return f'<div class="progress" id="{component_id}" role="progressbar" aria-label="{label}" aria-valuemin="0" aria-valuemax="100" aria-valuenow="{value:g}"><span style="width:{value:g}%"></span></div>'
    if kind == "divider":
        return f'<hr id="{component_id}">'
    if kind == "empty_state":
        message = html.escape(str(component.get("message", "")))
        return f'<section class="empty" id="{component_id}"><h3>{label}</h3><p>{message}</p></section>'
    if kind == "card":
        children = "".join(_render_html_component(child) for child in component.get("components", []))
        return f'<article class="card" id="{component_id}"><h3>{label}</h3>{children}</article>'
    if kind == "tabs":
        panels = []
        for index, item in enumerate(component["items"]):
            children = "".join(_render_html_component(child) for child in item.get("components", []))
            panels.append(
                f'<section role="tabpanel" aria-label="{html.escape(str(item["label"]), quote=True)}" aria-selected="{str(index == 0).lower()}">{children}</section>'
            )
        return f'<div class="tabs" id="{component_id}">{"".join(panels)}</div>'
    raise UiUxError(f"HTML renderer has no component for {kind!r}")


def render_html(manifest: dict[str, Any], theme: str | None = None) -> str:
    """Render a self-contained, script-free responsive HTML preview."""
    _require_valid(manifest)
    from .ui_theme import PALETTES

    theme_name = theme or manifest.get("theme", "mora")
    if not isinstance(theme_name, str) or theme_name not in PALETTES:
        raise UiUxError(f"unsupported preview theme: {theme_name!r}")
    palette = PALETTES[theme_name]
    nav = "".join(
        f'<a href="#{html.escape(screen["id"], quote=True)}">{html.escape(screen["title"])}</a>'
        for screen in manifest["screens"]
    )
    screens = "".join(
        f'<section class="screen" id="{html.escape(screen["id"], quote=True)}">'
        f'<h1>{html.escape(screen["title"])}</h1>'
        f'{"".join(_render_html_component(item) for item in screen["components"])}</section>'
        for screen in manifest["screens"]
    )
    css = f"""
:root{{--page:{palette['bg']};--surface:{palette['surface']};--raised:{palette['elevated']};--text:{palette['fg']};--muted:{palette['muted']};--accent:{palette['blue']};--border:{palette['border']};--danger:{palette['red']};}}
*{{box-sizing:border-box}}body{{margin:0;background:var(--page);color:var(--text);font:15px/1.5 Inter,Segoe UI,sans-serif}}
.shell{{max-width:1440px;margin:auto;padding:24px}}header{{display:flex;justify-content:space-between;align-items:center;gap:20px;padding:18px 22px;background:var(--surface);border:1px solid var(--border);border-radius:14px}}
header strong{{font-size:18px}}nav{{display:flex;gap:8px;flex-wrap:wrap}}nav a{{color:var(--text);padding:8px 12px;border:1px solid var(--border);border-radius:8px;text-decoration:none}}
.screen{{margin-top:20px;padding:24px;background:var(--surface);border:1px solid var(--border);border-radius:14px}}h1,h2,h3{{line-height:1.2}}.metric-grid{{display:grid;grid-template-columns:repeat(auto-fit,minmax(180px,1fr));gap:12px}}.metric,.card,.empty{{padding:16px;background:var(--raised);border:1px solid var(--border);border-radius:12px}}.metric span{{display:block;color:var(--muted)}}.metric strong{{display:block;font-size:26px;margin-top:6px}}.badge{{display:inline-block;padding:3px 9px;border:1px solid var(--border);border-radius:999px}}.button{{padding:10px 16px;border:1px solid var(--border);border-radius:8px;background:var(--raised);color:var(--text);font:inherit}}.button.primary{{background:var(--accent);color:#101010}}.button.destructive{{border-color:var(--danger)}}.field{{display:grid;gap:6px;margin:12px 0}}input,textarea,select{{font:inherit;padding:10px;border:1px solid var(--border);border-radius:8px;background:var(--page);color:var(--text)}}.table-wrap{{overflow:auto}}table{{width:100%;border-collapse:collapse}}th,td{{padding:10px;text-align:left;border-bottom:1px solid var(--border)}}.progress{{height:8px;background:var(--raised);border-radius:8px;overflow:hidden}}.progress span{{display:block;height:100%;background:var(--accent)}}hr{{border:0;border-top:1px solid var(--border);margin:18px 0}}.tabs{{display:grid;gap:12px}}@media(max-width:720px){{.shell{{padding:10px}}header{{align-items:flex-start;flex-direction:column}}.screen{{padding:14px}}}}
"""
    title = html.escape(str(manifest["name"]))
    description = html.escape(str(manifest.get("description", "")))
    return (
        '<!doctype html><html lang="en"><head><meta charset="utf-8">'
        '<meta name="viewport" content="width=device-width, initial-scale=1">'
        f"<title>{title}</title><style>{css}</style></head><body>"
        f'<main class="shell"><header><div><strong>{title}</strong><div>{description}</div></div>'
        f'<nav aria-label="Application screens">{nav}</nav></header>{screens}</main>'
        "</body></html>\n"
    )


class TkMountedApp:
    """Mounted Tk/ttk app with stable screen navigation."""
    def __init__(self, frame: Any, screens: dict[str, Any], variables: list[Any] | None = None) -> None:
        self.frame = frame
        self._screens = screens
        # Tkinter unsets a Tcl variable when its Python wrapper is collected.
        # Keep checkbox variables alive for the mounted-window lifetime.
        self._variables = list(variables or [])

    def show_screen(self, screen_id: str) -> None:
        if screen_id not in self._screens:
            raise UiUxError(f"unknown screen: {screen_id}")
        for key, screen in self._screens.items():
            if key == screen_id:
                screen.pack(fill="both", expand=True)
            else:
                screen.pack_forget()


def _render_tk_component(
    parent: Any,
    component: dict[str, Any],
    action_handler: Callable[[str], None] | None,
    variables: list[Any],
) -> Any:
    import tkinter as tk
    from tkinter import ttk

    kind = component["type"]
    label = str(component.get("label", ""))
    if kind == "heading":
        widget = ttk.Label(parent, text=label, font=("Segoe UI", 16, "bold"))
    elif kind == "text":
        widget = ttk.Label(parent, text=label, wraplength=760)
    elif kind == "button":
        action = component.get("action")
        command = (lambda selected=action: action_handler(selected)) if action and callable(action_handler) else None
        widget = ttk.Button(parent, text=label, command=command, state="normal" if command else "disabled")
    elif kind == "badge":
        widget = ttk.Label(parent, text=label, padding=(8, 3), relief="solid")
    elif kind == "metric":
        widget = ttk.Label(parent, text=f"{label}\n{component['value']}", padding=12, relief="solid")
    elif kind == "metric_grid":
        widget = ttk.Frame(parent)
        columns, _ = responsive_grid_plan(len(component["items"]), 720.0, 200.0, 12.0)
        for index, item in enumerate(component["items"]):
            card = ttk.Label(widget, text=f"{item['label']}\n{item['value']}", padding=12, relief="solid")
            card.grid(row=index // columns, column=index % columns, sticky="nsew", padx=6, pady=6)
        for column in range(columns):
            widget.columnconfigure(column, weight=1)
    elif kind == "card":
        widget = ttk.LabelFrame(parent, text=label, padding=12)
        for child in component.get("components", []):
            _render_tk_component(widget, child, action_handler, variables).pack(fill="x", pady=4)
    elif kind == "table":
        columns = [f"c{index}" for index in range(len(component["columns"]))]
        widget = ttk.Treeview(parent, columns=columns, show="headings", height=min(12, max(3, len(component.get("rows", [])))))
        for index, heading in enumerate(component["columns"]):
            widget.heading(columns[index], text=heading)
            widget.column(columns[index], width=140, stretch=True)
        for row in component.get("rows", []):
            widget.insert("", "end", values=row)
    elif kind in {"input", "textarea", "select"}:
        widget = ttk.Frame(parent)
        ttk.Label(widget, text=label).pack(anchor="w")
        if kind == "input":
            control = ttk.Entry(widget)
        elif kind == "textarea":
            control = tk.Text(widget, height=4, wrap="word")
        else:
            control = ttk.Combobox(widget, values=component["options"], state="readonly")
            if component["options"]:
                control.current(0)
        control.pack(fill="x")
    elif kind == "checkbox":
        value = tk.BooleanVar(parent, value=bool(component.get("value", False)))
        variables.append(value)
        widget = ttk.Checkbutton(parent, text=label, variable=value)
    elif kind == "progress":
        widget = ttk.Frame(parent)
        ttk.Label(widget, text=label).pack(anchor="w")
        ttk.Progressbar(widget, maximum=100, value=component["value"], mode="determinate").pack(fill="x")
    elif kind == "divider":
        widget = ttk.Separator(parent, orient="horizontal")
    elif kind == "empty_state":
        widget = ttk.Label(parent, text=f"{label}\n{component.get('message', '')}", padding=20, justify="center")
    elif kind == "tabs":
        widget = ttk.Notebook(parent)
        for item in component["items"]:
            panel = ttk.Frame(widget, padding=8)
            widget.add(panel, text=item["label"])
            for child in item.get("components", []):
                _render_tk_component(panel, child, action_handler, variables).pack(fill="x", pady=4)
    else:
        raise UiUxError(f"Tk renderer has no widget for component type: {kind}")
    return widget


def mount_tk(
    parent: Any,
    manifest: dict[str, Any],
    *,
    theme: str | None = None,
    action_handler: Callable[[str], None] | None = None,
) -> TkMountedApp:
    """Mount a real Tk/ttk UI into an existing Tk parent."""
    _require_valid(manifest)
    from tkinter import ttk
    from .ui_theme import PALETTES

    theme_name = theme or manifest.get("theme", "mora")
    if not isinstance(theme_name, str) or theme_name not in PALETTES:
        raise UiUxError(f"unsupported native theme: {theme_name!r}")
    palette = PALETTES[theme_name]
    style = ttk.Style(parent)
    style.configure("ReaperUI.TFrame", background=palette["bg"])
    style.configure("ReaperUI.TLabel", background=palette["bg"], foreground=palette["fg"])
    style.configure("ReaperUI.Title.TLabel", background=palette["bg"], foreground=palette["fg"], font=("Segoe UI", 18, "bold"))
    style.configure("ReaperUI.TButton", padding=(12, 8))

    frame = ttk.Frame(parent, padding=16, style="ReaperUI.TFrame")
    frame.pack(fill="both", expand=True)
    if manifest.get("shell", {}).get("topbar", True):
        topbar = ttk.Frame(frame, style="ReaperUI.TFrame")
        topbar.pack(fill="x", pady=(0, 14))
        ttk.Label(topbar, text=manifest["name"], style="ReaperUI.Title.TLabel").pack(anchor="w")
        if manifest.get("description"):
            ttk.Label(topbar, text=manifest["description"], style="ReaperUI.TLabel").pack(anchor="w", pady=(4, 0))

    body = ttk.Frame(frame, style="ReaperUI.TFrame")
    body.pack(fill="both", expand=True)
    sidebar = None
    if manifest.get("shell", {}).get("sidebar", True):
        sidebar = ttk.Frame(body, padding=(0, 0, 12, 0), style="ReaperUI.TFrame")
        sidebar.pack(side="left", fill="y")
    stage = ttk.Frame(body, style="ReaperUI.TFrame")
    stage.pack(side="left", fill="both", expand=True)
    screen_frames: dict[str, Any] = {}
    variables: list[Any] = []
    app = TkMountedApp(frame, screen_frames, variables)

    for index, screen in enumerate(manifest["screens"]):
        screen_frame = ttk.Frame(stage, padding=8, style="ReaperUI.TFrame")
        screen_frames[screen["id"]] = screen_frame
        ttk.Label(screen_frame, text=screen["title"], style="ReaperUI.Title.TLabel").pack(anchor="w", pady=(0, 12))
        for component in screen["components"]:
            _render_tk_component(screen_frame, component, action_handler, variables).pack(fill="x", pady=5)
        if sidebar is not None:
            ttk.Button(
                sidebar,
                text=screen["title"],
                command=lambda selected=screen["id"]: app.show_screen(selected),
            ).pack(fill="x", pady=3)
        if index == 0:
            app.show_screen(screen["id"])
    return app
