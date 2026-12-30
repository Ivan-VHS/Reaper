"""Validated RGUI project documents, editing history and native application generation.

This module is independent of Tk so project persistence and code generation can be
tested on headless build agents. The Studio window is a thin interactive client.
"""
from __future__ import annotations

import copy
import json
import math
import os
import shutil
import subprocess
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Iterable

SCHEMA_ID = "reaper.gui-builder.v1"
MAX_NODES = 128
MAX_TEXT = 127
MAX_ACTION_MESSAGE = 512
MAX_GAP = 256.0
ALLOWED_LAYOUTS = {"absolute", "horizontal", "vertical", "grid", "dock", "flow"}
ALLOWED_DOCK_EDGES = {"none", "left", "right", "top", "bottom", "fill"}
ALLOWED_ACTIONS = {"", "show-message", "close-window"}

COMPONENT_NAMES = frozenset({
    "button",
    "icon_button",
    "toggle_button",
    "label",
    "rich_text",
    "text_field",
    "password_field",
    "number_field",
    "search_field",
    "checkbox",
    "radio_button",
    "switch",
    "combo_box",
    "slider",
    "range_slider",
    "progress_bar",
    "progress_ring",
    "spinner",
    "calendar",
    "time_picker",
    "color_picker",
    "panel",
    "card",
    "group_box",
    "stack",
    "split_view",
    "scroll_view",
    "tabs",
    "breadcrumbs",
    "pagination",
    "navigation_rail",
    "list_view",
    "tree_view",
    "table_view",
    "grid_view",
    "command_bar",
    "toolbar",
    "menu",
    "context_menu",
    "dialog",
    "modal_dialog",
    "desktop",
    "application_window",
    "desktop_shell",
    "taskbar",
    "dock",
    "start_menu",
    "app_launcher",
    "system_tray",
    "notification_center",
    "quick_settings",
    "widget_panel",
    "lock_screen",
    "login_screen",
    "window_switcher",
    "virtual_desktop",
    "snap_layout",
    "status_bar",
    "window_titlebar",
    "control_panel",
    "file_browser",
    "directory_tree",
    "file_grid",
    "file_table",
    "file_preview",
    "file_properties",
    "file_search",
    "file_filter",
    "file_transfer_queue",
    "archive_manager",
    "storage_usage",
    "settings_page",
    "settings_group",
    "settings_row",
    "settings_card",
    "settings_search",
    "settings_action",
    "theme_picker",
    "accessibility_panel",
    "process_table",
    "process_tree",
    "resource_chart",
    "event_log",
    "service_list",
    "performance_dashboard",
    "hardware_tree",
    "sensor_dashboard",
    "gpu_information",
    "battery_monitor",
    "driver_properties",
    "firewall_rules",
    "permission_matrix",
    "certificate_viewer",
    "security_dashboard",
    "network_interface_list",
    "wifi_network_list",
    "ip_configuration",
    "routing_table",
    "vpn_connection_list",
    "port_monitor",
    "disk_list",
    "partition_table",
    "backup_browser",
    "snapshot_browser",
    "terminal_view",
    "terminal_tabs",
    "code_editor",
    "diagnostic_list",
    "screen_reader_settings",
    "magnifier_settings",
    "caption_editor",
    "color_filter_settings",
    "image_viewer",
    "video_player",
    "audio_player",
    "waveform_viewer",
    "screen_recorder",
    "clock_widget",
    "calendar_widget",
    "calculator",
    "unit_converter",
    "task_list"
})
COMPONENT_DIMENSIONS = {
    "button": (112.0, 36.0),
    "icon_button": (36.0, 36.0),
    "toggle_button": (112.0, 36.0),
    "label": (80.0, 24.0),
    "rich_text": (240.0, 120.0),
    "text_field": (220.0, 36.0),
    "password_field": (220.0, 36.0),
    "number_field": (120.0, 36.0),
    "search_field": (240.0, 36.0),
    "checkbox": (180.0, 28.0),
    "radio_button": (180.0, 28.0),
    "switch": (72.0, 32.0),
    "combo_box": (180.0, 36.0),
    "slider": (200.0, 28.0),
    "range_slider": (220.0, 28.0),
    "progress_bar": (200.0, 12.0),
    "progress_ring": (32.0, 32.0),
    "spinner": (24.0, 24.0),
    "calendar": (280.0, 260.0),
    "time_picker": (160.0, 36.0),
    "color_picker": (240.0, 180.0),
    "panel": (320.0, 220.0),
    "card": (280.0, 160.0),
    "group_box": (280.0, 160.0),
    "stack": (240.0, 180.0),
    "split_view": (480.0, 320.0),
    "scroll_view": (320.0, 240.0),
    "tabs": (360.0, 240.0),
    "breadcrumbs": (320.0, 32.0),
    "pagination": (240.0, 36.0),
    "navigation_rail": (72.0, 320.0),
    "list_view": (240.0, 240.0),
    "tree_view": (240.0, 280.0),
    "table_view": (520.0, 300.0),
    "grid_view": (420.0, 300.0),
    "command_bar": (480.0, 40.0),
    "toolbar": (480.0, 40.0),
    "menu": (220.0, 280.0),
    "context_menu": (200.0, 220.0),
    "dialog": (480.0, 320.0),
    "modal_dialog": (480.0, 320.0),
    "desktop": (1280.0, 800.0),
    "application_window": (960.0, 640.0),
    "desktop_shell": (1280.0, 800.0),
    "taskbar": (1280.0, 48.0),
    "dock": (720.0, 72.0),
    "start_menu": (520.0, 620.0),
    "app_launcher": (720.0, 540.0),
    "system_tray": (240.0, 36.0),
    "notification_center": (380.0, 640.0),
    "quick_settings": (360.0, 420.0),
    "widget_panel": (420.0, 640.0),
    "lock_screen": (1280.0, 800.0),
    "login_screen": (1280.0, 800.0),
    "window_switcher": (720.0, 420.0),
    "virtual_desktop": (1280.0, 800.0),
    "snap_layout": (640.0, 420.0),
    "status_bar": (640.0, 28.0),
    "window_titlebar": (640.0, 40.0),
    "control_panel": (960.0, 640.0),
    "file_browser": (960.0, 640.0),
    "directory_tree": (240.0, 420.0),
    "file_grid": (640.0, 480.0),
    "file_table": (640.0, 480.0),
    "file_preview": (320.0, 360.0),
    "file_properties": (360.0, 420.0),
    "file_search": (280.0, 36.0),
    "file_filter": (220.0, 36.0),
    "file_transfer_queue": (420.0, 280.0),
    "archive_manager": (640.0, 420.0),
    "storage_usage": (320.0, 220.0),
    "settings_page": (800.0, 600.0),
    "settings_group": (640.0, 260.0),
    "settings_row": (640.0, 56.0),
    "settings_card": (360.0, 160.0),
    "settings_search": (360.0, 36.0),
    "settings_action": (180.0, 36.0),
    "theme_picker": (360.0, 240.0),
    "accessibility_panel": (640.0, 420.0),
    "process_table": (680.0, 360.0),
    "process_tree": (520.0, 360.0),
    "resource_chart": (360.0, 220.0),
    "event_log": (680.0, 420.0),
    "service_list": (620.0, 360.0),
    "performance_dashboard": (960.0, 640.0),
    "hardware_tree": (320.0, 480.0),
    "sensor_dashboard": (800.0, 520.0),
    "gpu_information": (360.0, 240.0),
    "battery_monitor": (320.0, 220.0),
    "driver_properties": (420.0, 320.0),
    "firewall_rules": (680.0, 420.0),
    "permission_matrix": (640.0, 420.0),
    "certificate_viewer": (640.0, 420.0),
    "security_dashboard": (840.0, 580.0),
    "network_interface_list": (520.0, 300.0),
    "wifi_network_list": (420.0, 360.0),
    "ip_configuration": (440.0, 360.0),
    "routing_table": (640.0, 320.0),
    "vpn_connection_list": (480.0, 320.0),
    "port_monitor": (620.0, 360.0),
    "disk_list": (520.0, 300.0),
    "partition_table": (680.0, 360.0),
    "backup_browser": (640.0, 420.0),
    "snapshot_browser": (640.0, 420.0),
    "terminal_view": (720.0, 420.0),
    "terminal_tabs": (720.0, 460.0),
    "code_editor": (720.0, 480.0),
    "diagnostic_list": (520.0, 240.0),
    "screen_reader_settings": (420.0, 300.0),
    "magnifier_settings": (420.0, 300.0),
    "caption_editor": (520.0, 320.0),
    "color_filter_settings": (420.0, 280.0),
    "image_viewer": (640.0, 480.0),
    "video_player": (720.0, 480.0),
    "audio_player": (420.0, 180.0),
    "waveform_viewer": (640.0, 220.0),
    "screen_recorder": (420.0, 280.0),
    "clock_widget": (180.0, 80.0),
    "calendar_widget": (280.0, 280.0),
    "calculator": (280.0, 360.0),
    "unit_converter": (360.0, 240.0),
    "task_list": (320.0, 360.0),
}
CONTAINER_COMPONENTS = frozenset({"panel", "card", "group_box", "stack", "split_view", "scroll_view", "tabs", "navigation_rail", "command_bar", "toolbar", "menu", "context_menu", "dialog", "modal_dialog", "desktop", "application_window", "desktop_shell", "taskbar", "dock", "start_menu", "app_launcher", "system_tray", "notification_center", "quick_settings", "widget_panel", "lock_screen", "login_screen", "window_switcher", "virtual_desktop", "snap_layout", "status_bar", "window_titlebar", "control_panel", "file_browser", "settings_page", "settings_group", "settings_card", "accessibility_panel", "performance_dashboard", "sensor_dashboard", "security_dashboard", "terminal_tabs"})

DEFAULT_THEME = {
    "canvas": "#F2F5FA",
    "surface": "#FFFFFF",
    "text": "#17243A",
    "muted": "#5F6F85",
    "accent": "#175FE8",
    "border": "#7C94B4",
    "button_text": "#FFFFFF",
}

class GuiBuilderProjectError(ValueError):
    """Invalid or unsupported RGUI project data."""


@dataclass(frozen=True)
class BuildResult:
    executable: Path
    compiler: str
    command: tuple[str, ...]
    stdout: str
    stderr: str


def _finite_number(value: Any, field: str, minimum: float, maximum: float) -> float:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise GuiBuilderProjectError(f"{field} must be a number")
    result = float(value)
    if not math.isfinite(result) or result < minimum or result > maximum:
        raise GuiBuilderProjectError(f"{field} must be between {minimum:g} and {maximum:g}")
    return result


def snap_coordinate(value: int | float, step: int = 8) -> float:
    """Snap a finite design coordinate to a symmetric nearest grid point."""
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise ValueError("coordinate must be a finite number")
    coordinate = float(value)
    if not math.isfinite(coordinate):
        raise ValueError("coordinate must be a finite number")
    if isinstance(step, bool) or not isinstance(step, int) or not 1 <= step <= 256:
        raise ValueError("snap step must be an integer from 1 to 256")
    magnitude = math.floor(abs(coordinate) / step + 0.5) * step
    return math.copysign(float(magnitude), coordinate)


def _integer(value: Any, field: str, minimum: int, maximum: int) -> int:
    if isinstance(value, bool) or not isinstance(value, int) or not minimum <= value <= maximum:
        raise GuiBuilderProjectError(f"{field} must be an integer from {minimum} to {maximum}")
    return value


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise GuiBuilderProjectError(f"duplicate JSON property: {key}")
        result[key] = value
    return result


def _hex_color(value: Any, field: str) -> str:
    if not isinstance(value, str) or len(value) != 7 or value[0] != "#":
        raise GuiBuilderProjectError(f"{field} must be a #RRGGBB color")
    try:
        int(value[1:], 16)
    except ValueError as exc:
        raise GuiBuilderProjectError(f"{field} must be a #RRGGBB color") from exc
    return value.upper()


def new_project(title: str = "Untitled Reaper Application",
                width: int = 1000, height: int = 700) -> dict[str, Any]:
    root = {
        "id": 1,
        "parent_id": 0,
        "component": "application_window",
        "layout": "absolute",
        "frame": {"x": 0, "y": 0, "width": width, "height": height},
        "min_width": 320, "min_height": 240,
        "max_width": 1000000, "max_height": 1000000,
        "gap": 0, "grid_columns": 0, "dock_edge": "none",
        "visible": True, "enabled": True, "text": "",
        "on_click": "", "event_message": "",
    }
    project = {
        "schema": SCHEMA_ID,
        "document_id": "rgui-app",
        "root_id": 1,
        "viewport": {"width": width, "height": height},
        "nodes": [root],
        "metadata": {"title": title, "description": "", "locale": "en", "theme": "custom", "version": "1.0.0"},
        "theme": copy.deepcopy(DEFAULT_THEME),
    }
    validate_project(project)
    return project


def _validate_node(node: Any, index: int) -> None:
    prefix = f"nodes[{index}]"
    if not isinstance(node, dict):
        raise GuiBuilderProjectError(f"{prefix} must be an object")
    required = {
        "id", "parent_id", "component", "layout", "frame",
        "min_width", "min_height", "max_width", "max_height",
    }
    allowed = required | {
        "gap", "grid_columns", "dock_edge", "visible", "enabled",
        "text", "on_click", "event_message",
    }
    missing = required - node.keys()
    extra = node.keys() - allowed
    if missing:
        raise GuiBuilderProjectError(f"{prefix} misses: {', '.join(sorted(missing))}")
    if extra:
        raise GuiBuilderProjectError(f"{prefix} contains unknown properties: {', '.join(sorted(extra))}")
    _integer(node["id"], f"{prefix}.id", 1, 0xFFFFFFFF)
    _integer(node["parent_id"], f"{prefix}.parent_id", 0, 0xFFFFFFFF)
    component = node["component"]
    if not isinstance(component, str) or component not in COMPONENT_NAMES:
        raise GuiBuilderProjectError(f"{prefix}.component is not in the RGUI component catalogue")
    if not isinstance(node["layout"], str) or node["layout"] not in ALLOWED_LAYOUTS:
        raise GuiBuilderProjectError(f"{prefix}.layout is unsupported")
    if not isinstance(node["frame"], dict) or set(node["frame"]) != {"x", "y", "width", "height"}:
        raise GuiBuilderProjectError(f"{prefix}.frame must contain x, y, width and height only")
    frame = node["frame"]
    _finite_number(frame["x"], f"{prefix}.frame.x", -1000000, 1000000)
    _finite_number(frame["y"], f"{prefix}.frame.y", -1000000, 1000000)
    _finite_number(frame["width"], f"{prefix}.frame.width", 0, 1000000)
    _finite_number(frame["height"], f"{prefix}.frame.height", 0, 1000000)
    for key in ("min_width", "min_height", "max_width", "max_height"):
        _finite_number(node[key], f"{prefix}.{key}", 0, 1000000)
    if node["min_width"] > node["max_width"] or node["min_height"] > node["max_height"]:
        raise GuiBuilderProjectError(f"{prefix} has inverted size constraints")
    _finite_number(node.get("gap", 0), f"{prefix}.gap", 0, MAX_GAP)
    _integer(node.get("grid_columns", 0), f"{prefix}.grid_columns", 0, MAX_NODES)
    if not isinstance(node.get("dock_edge", "none"), str) or node.get("dock_edge", "none") not in ALLOWED_DOCK_EDGES:
        raise GuiBuilderProjectError(f"{prefix}.dock_edge is unsupported")
    for key in ("visible", "enabled"):
        if key in node and not isinstance(node[key], bool):
            raise GuiBuilderProjectError(f"{prefix}.{key} must be boolean")
    text = node.get("text", "")
    if not isinstance(text, str) or len(text) > MAX_TEXT:
        raise GuiBuilderProjectError(f"{prefix}.text must be text up to {MAX_TEXT} characters")
    action = node.get("on_click", "")
    if not isinstance(action, str) or action not in ALLOWED_ACTIONS:
        raise GuiBuilderProjectError(f"{prefix}.on_click is not an allowed action")
    message = node.get("event_message", "")
    if not isinstance(message, str) or len(message) > MAX_ACTION_MESSAGE:
        raise GuiBuilderProjectError(f"{prefix}.event_message must be text up to {MAX_ACTION_MESSAGE} characters")
    if action and component not in {
        "button", "icon_button", "toggle_button", "checkbox", "radio_button",
        "switch", "settings_action", "pagination", "menu", "context_menu",
    }:
        raise GuiBuilderProjectError(f"{prefix}.component does not support click actions")


def validate_project(project: Any) -> dict[str, Any]:
    if not isinstance(project, dict):
        raise GuiBuilderProjectError("project must be an object")
    required = {"schema", "document_id", "root_id", "viewport", "nodes"}
    allowed = required | {"metadata", "theme"}
    missing = required - project.keys()
    extra = project.keys() - allowed
    if missing:
        raise GuiBuilderProjectError(f"project misses: {', '.join(sorted(missing))}")
    if extra:
        raise GuiBuilderProjectError(f"project has unknown properties: {', '.join(sorted(extra))}")
    if project["schema"] != SCHEMA_ID:
        raise GuiBuilderProjectError("unsupported RGUI document schema")
    document_id = project["document_id"]
    if not isinstance(document_id, str) or not document_id or len(document_id) > 96:
        raise GuiBuilderProjectError("document_id must contain 1–96 characters")
    if not isinstance(project["viewport"], dict) or set(project["viewport"]) != {"width", "height"}:
        raise GuiBuilderProjectError("viewport must contain width and height")
    width = _finite_number(project["viewport"]["width"], "viewport.width", 1, 1000000)
    height = _finite_number(project["viewport"]["height"], "viewport.height", 1, 1000000)
    nodes = project["nodes"]
    if not isinstance(nodes, list) or not 1 <= len(nodes) <= MAX_NODES:
        raise GuiBuilderProjectError(f"nodes must contain 1–{MAX_NODES} entries")
    for index, node in enumerate(nodes):
        _validate_node(node, index)

    by_id: dict[int, dict[str, Any]] = {}
    for node in nodes:
        if node["id"] in by_id:
            raise GuiBuilderProjectError(f"duplicate component id: {node['id']}")
        by_id[node["id"]] = node
    root_id = _integer(project["root_id"], "root_id", 1, 0xFFFFFFFF)
    root = by_id.get(root_id)
    if root is None or root["parent_id"] != 0 or root["component"] not in CONTAINER_COMPONENTS:
        raise GuiBuilderProjectError("root_id must identify a root container with parent_id 0")
    for node in nodes:
        if node["id"] == root_id:
            continue
        parent = by_id.get(node["parent_id"])
        if parent is None:
            raise GuiBuilderProjectError(f"component {node['id']} references missing parent {node['parent_id']}")
        if parent["component"] not in CONTAINER_COMPONENTS:
            raise GuiBuilderProjectError(f"component {node['id']} has a non-container parent")
        if node["id"] == node["parent_id"]:
            raise GuiBuilderProjectError(f"component {node['id']} cannot parent itself")
    seen_ids = {root_id}
    for node in nodes:
        if node["id"] == root_id:
            continue
        if node["parent_id"] not in seen_ids:
            raise GuiBuilderProjectError(
                f"parent {node['parent_id']} must be serialized before child {node['id']}"
            )
        seen_ids.add(node["id"])
        parent = by_id[node["parent_id"]]
        edge = node.get("dock_edge", "none")
        if parent["layout"] == "dock":
            if edge == "none":
                raise GuiBuilderProjectError(f"component {node['id']} needs a dock edge")
        elif edge != "none":
            raise GuiBuilderProjectError(f"component {node['id']} has a dock edge outside a dock parent")

    for parent in nodes:
        if parent["layout"] != "dock":
            continue
        children = [node for node in nodes if node["parent_id"] == parent["id"]]
        fill = [index for index, node in enumerate(children) if node.get("dock_edge") == "fill"]
        if len(fill) > 1 or (fill and fill[0] != len(children) - 1):
            raise GuiBuilderProjectError(f"dock container {parent['id']} permits one final fill child")

    for node in nodes:
        visited: set[int] = set()
        current = node
        while current["parent_id"]:
            current_id = current["id"]
            if current_id in visited:
                raise GuiBuilderProjectError(f"parent cycle detected at component {current_id}")
            visited.add(current_id)
            parent = by_id.get(current["parent_id"])
            if parent is None:
                raise GuiBuilderProjectError(f"component {current_id} references a missing ancestor")
            current = parent

    metadata = project.get("metadata", {})
    if not isinstance(metadata, dict):
        raise GuiBuilderProjectError("metadata must be an object")
    if set(metadata) - {"title", "description", "locale", "theme", "version"}:
        raise GuiBuilderProjectError("metadata contains an unknown property")
    for key, maximum in (("title", 160), ("description", 2000), ("locale", 32),
                         ("theme", 96), ("version", 32)):
        value = metadata.get(key, "")
        if not isinstance(value, str) or len(value) > maximum:
            raise GuiBuilderProjectError(f"metadata.{key} must be text up to {maximum} characters")
    theme = project.get("theme", DEFAULT_THEME)
    if not isinstance(theme, dict) or set(theme) != set(DEFAULT_THEME):
        raise GuiBuilderProjectError("theme must define every RGUI semantic color token")
    for key, value in theme.items():
        _hex_color(value, f"theme.{key}")
    # Keep this explicit: node frames are user-space design units, not OS pointers.
    if root["frame"]["width"] <= 0 or root["frame"]["height"] <= 0:
        raise GuiBuilderProjectError("root frame dimensions must be positive")
    if root["frame"]["width"] > width or root["frame"]["height"] > height:
        raise GuiBuilderProjectError("root frame cannot exceed the declared viewport")
    return project


def load_project(path: str | os.PathLike[str]) -> dict[str, Any]:
    source = Path(path)
    try:
        raw = source.read_text(encoding="utf-8")
        project = json.loads(raw, object_pairs_hook=_unique_object)
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise GuiBuilderProjectError(f"cannot read RGUI project {source}: {exc}") from exc
    validate_project(project)
    resolve_project_layout(project)
    return project


def save_project(project: dict[str, Any], path: str | os.PathLike[str]) -> Path:
    validate_project(project)
    resolve_project_layout(project)
    destination = Path(path)
    destination.parent.mkdir(parents=True, exist_ok=True)
    encoded = json.dumps(project, ensure_ascii=False, indent=2, sort_keys=True) + "\n"
    temporary_name: str | None = None
    try:
        with tempfile.NamedTemporaryFile(
            "w", encoding="utf-8", newline="\n", dir=destination.parent,
            prefix=f".{destination.name}.", suffix=".tmp", delete=False,
        ) as stream:
            temporary_name = stream.name
            stream.write(encoded)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_name, destination)
    except OSError:
        if temporary_name:
            try:
                os.unlink(temporary_name)
            except OSError:
                pass
        raise
    return destination


def _resolve_dimension(preferred: float, minimum: float, maximum: float,
                      available: float, field: str) -> float:
    if available < minimum:
        raise GuiBuilderProjectError(f"{field} cannot meet its minimum size in this layout")
    resolved = preferred if preferred > 0 else available
    resolved = max(minimum, min(maximum, resolved))
    if resolved > available:
        raise GuiBuilderProjectError(f"{field} exceeds the available layout space")
    return resolved


def resolve_project_layout(project: dict[str, Any]) -> dict[int, tuple[float, float, float, float]]:
    """Resolve all nodes using the same six layout rules as the C17 core."""
    validate_project(project)
    nodes = project["nodes"]
    by_id = {node["id"]: node for node in nodes}
    root_id = project["root_id"]
    viewport = project["viewport"]
    frames: dict[int, tuple[float, float, float, float]] = {
        root_id: (0.0, 0.0, float(viewport["width"]), float(viewport["height"]))
    }
    for parent in nodes:
        parent_id = parent["id"]
        available = frames.get(parent_id)
        if available is None:
            continue
        children = [node for node in nodes if node["parent_id"] == parent_id]
        if not children:
            continue
        x, y, width, height = available
        layout = parent["layout"]
        gap = float(parent.get("gap", 0))
        if layout == "absolute":
            for child in children:
                frame = child["frame"]
                child_width = float(frame["width"])
                child_height = float(frame["height"])
                if not (child["min_width"] <= child_width <= child["max_width"]):
                    raise GuiBuilderProjectError(f"component {child['id']} violates its absolute width limits")
                if not (child["min_height"] <= child_height <= child["max_height"]):
                    raise GuiBuilderProjectError(f"component {child['id']} violates its absolute height limits")
                frames[child["id"]] = (
                    x + float(frame["x"]), y + float(frame["y"]),
                    child_width, child_height,
                )
            continue

        if layout in {"horizontal", "vertical"}:
            horizontal = layout == "horizontal"
            main_available = width if horizontal else height
            cross_available = height if horizontal else width
            total_gaps = gap * max(0, len(children) - 1)
            fixed_total = 0.0
            flexible_count = 0
            for child in children:
                preferred = float(child["frame"]["width" if horizontal else "height"])
                minimum = float(child["min_width" if horizontal else "min_height"])
                maximum = float(child["max_width" if horizontal else "max_height"])
                if preferred <= 0:
                    flexible_count += 1
                else:
                    fixed_total += max(minimum, min(maximum, preferred))
            if fixed_total + total_gaps > main_available:
                raise GuiBuilderProjectError(f"{layout} container {parent_id} overflows its main axis")
            flexible_size = (
                (main_available - fixed_total - total_gaps) / flexible_count
                if flexible_count else 0.0
            )
            cursor = x if horizontal else y
            for child in children:
                frame = child["frame"]
                preferred_main = float(frame["width" if horizontal else "height"])
                min_main = float(child["min_width" if horizontal else "min_height"])
                max_main = float(child["max_width" if horizontal else "max_height"])
                preferred_cross = float(frame["height" if horizontal else "width"])
                min_cross = float(child["min_height" if horizontal else "min_width"])
                max_cross = float(child["max_height" if horizontal else "max_width"])
                main_size = _resolve_dimension(
                    preferred_main, min_main, max_main,
                    main_available if preferred_main > 0 else flexible_size,
                    f"component {child['id']} main axis",
                )
                cross_size = _resolve_dimension(
                    preferred_cross, min_cross, max_cross, cross_available,
                    f"component {child['id']} cross axis",
                )
                if horizontal:
                    frames[child["id"]] = (cursor, y, main_size, cross_size)
                else:
                    frames[child["id"]] = (x, cursor, cross_size, main_size)
                cursor += main_size + gap
            continue

        if layout in {"grid", "flow"}:
            columns = int(parent.get("grid_columns", 0))
            if columns == 0:
                if layout == "flow":
                    minimum_width = max(
                        [160.0, *(float(child["min_width"]) for child in children)]
                    )
                    columns = max(1, math.floor((width + gap) / (minimum_width + gap)))
                else:
                    columns = max(1, math.ceil(math.sqrt(len(children))))
            columns = min(columns, len(children))
            rows = math.ceil(len(children) / columns)
            horizontal_gaps = gap * max(0, columns - 1)
            vertical_gaps = gap * max(0, rows - 1)
            if horizontal_gaps > width or vertical_gaps > height:
                raise GuiBuilderProjectError(f"{layout} container {parent_id} overflows its gap budget")
            cell_width = (width - horizontal_gaps) / columns
            cell_height = (height - vertical_gaps) / rows
            for index, child in enumerate(children):
                frame = child["frame"]
                child_width = _resolve_dimension(
                    float(frame["width"]), float(child["min_width"]),
                    float(child["max_width"]), cell_width,
                    f"component {child['id']} width",
                )
                child_height = _resolve_dimension(
                    float(frame["height"]), float(child["min_height"]),
                    float(child["max_height"]), cell_height,
                    f"component {child['id']} height",
                )
                column = index % columns
                row = index // columns
                frames[child["id"]] = (
                    x + column * (cell_width + gap),
                    y + row * (cell_height + gap),
                    child_width, child_height,
                )
            continue

        if layout == "dock":
            remaining_x, remaining_y = x, y
            remaining_width, remaining_height = width, height
            for index, child in enumerate(children):
                edge = child["dock_edge"]
                frame = child["frame"]
                result = [remaining_x, remaining_y, remaining_width, remaining_height]
                if edge in {"left", "right"}:
                    size = _resolve_dimension(
                        float(frame["width"]), float(child["min_width"]),
                        float(child["max_width"]), remaining_width,
                        f"component {child['id']} dock width",
                    )
                    cross = _resolve_dimension(
                        0.0, float(child["min_height"]), float(child["max_height"]),
                        remaining_height, f"component {child['id']} dock height",
                    )
                    result[2], result[3] = size, cross
                    if edge == "right":
                        result[0] = remaining_x + remaining_width - size
                    remaining_width -= size
                    if edge == "left":
                        remaining_x += size
                elif edge in {"top", "bottom"}:
                    size = _resolve_dimension(
                        float(frame["height"]), float(child["min_height"]),
                        float(child["max_height"]), remaining_height,
                        f"component {child['id']} dock height",
                    )
                    cross = _resolve_dimension(
                        0.0, float(child["min_width"]), float(child["max_width"]),
                        remaining_width, f"component {child['id']} dock width",
                    )
                    result[2], result[3] = cross, size
                    if edge == "bottom":
                        result[1] = remaining_y + remaining_height - size
                    remaining_height -= size
                    if edge == "top":
                        remaining_y += size
                elif edge == "fill":
                    result[2] = _resolve_dimension(
                        0.0, float(child["min_width"]), float(child["max_width"]),
                        remaining_width, f"component {child['id']} fill width",
                    )
                    result[3] = _resolve_dimension(
                        0.0, float(child["min_height"]), float(child["max_height"]),
                        remaining_height, f"component {child['id']} fill height",
                    )
                else:
                    raise GuiBuilderProjectError(f"component {child['id']} has no dock edge")
                frames[child["id"]] = tuple(result)
                if index + 1 < len(children) and edge != "fill":
                    if edge in {"left", "right"}:
                        if remaining_width < gap:
                            raise GuiBuilderProjectError(f"dock container {parent_id} has no horizontal gap space")
                        if edge == "left":
                            remaining_x += gap
                        remaining_width -= gap
                    else:
                        if remaining_height < gap:
                            raise GuiBuilderProjectError(f"dock container {parent_id} has no vertical gap space")
                        if edge == "top":
                            remaining_y += gap
                        remaining_height -= gap
            continue

        raise GuiBuilderProjectError(f"unsupported layout mode: {layout}")

    if len(frames) != len(nodes):
        missing = sorted(set(by_id) - set(frames))
        raise GuiBuilderProjectError(f"layout could not resolve component IDs: {missing}")
    return frames


class ProjectHistory:
    """Bounded snapshot history. Mutations are recorded before they are applied."""

    def __init__(self, initial: dict[str, Any], limit: int = 100) -> None:
        if limit < 1:
            raise ValueError("history limit must be positive")
        self.limit = limit
        self._undo: list[dict[str, Any]] = []
        self._redo: list[dict[str, Any]] = []
        validate_project(initial)
        resolve_project_layout(initial)
        self._current = copy.deepcopy(initial)

    @property
    def can_undo(self) -> bool:
        return bool(self._undo)

    @property
    def can_redo(self) -> bool:
        return bool(self._redo)

    def record(self) -> None:
        self._undo.append(copy.deepcopy(self._current))
        if len(self._undo) > self.limit:
            del self._undo[0]
        self._redo.clear()

    def replace(self, project: dict[str, Any], *, record: bool = True) -> None:
        validate_project(project)
        resolve_project_layout(project)
        candidate = copy.deepcopy(project)
        if record:
            self.record()
        self._current = candidate

    def snapshot(self) -> dict[str, Any]:
        return copy.deepcopy(self._current)

    def undo(self) -> dict[str, Any] | None:
        if not self._undo:
            return None
        self._redo.append(copy.deepcopy(self._current))
        self._current = self._undo.pop()
        return self.snapshot()

    def redo(self) -> dict[str, Any] | None:
        if not self._redo:
            return None
        self._undo.append(copy.deepcopy(self._current))
        self._current = self._redo.pop()
        return self.snapshot()


def _c_string(value: str) -> str:
    encoded = value.encode("utf-8")
    pieces: list[str] = ['"']
    for byte in encoded:
        if byte == 0x22:
            pieces.append(r'\"')
        elif byte == 0x5C:
            pieces.append(r'\\')
        elif 0x20 <= byte <= 0x7E:
            pieces.append(chr(byte))
        else:
            pieces.append(f"\\{byte:03o}")
    pieces.append('"')
    return "".join(pieces)


def _enum_name(component: str) -> str:
    return "RGUI_COMPONENT_" + component.upper()


def generate_app_source(project: dict[str, Any]) -> str:
    """Generate a self-contained Win32 entry point using the supported RGUI C ABI."""
    validate_project(project)
    nodes = project["nodes"]
    root_id = project["root_id"]
    root = next(node for node in nodes if node["id"] == root_id)
    theme = project.get("theme", DEFAULT_THEME)
    title = project.get("metadata", {}).get("title", "Reaper Application")
    lines = [
        "/* Generated by Reaper GUI Builder v1. This file is deterministic. */",
        '#include "reaper/gui_builder.h"',
        '#include "reaper/gui_builder_win32.h"',
        "#include <windows.h>",
        "#include <stdio.h>",
        "#include <string.h>",
        "",
        "static const RguiNativeThemeV1 APP_THEME = {",
        f"    (uint32_t)sizeof(RguiNativeThemeV1), RGUI_NATIVE_HOST_ABI_V1, 0u,",
        f"    0x{theme['canvas'][1:]}u, 0x{theme['surface'][1:]}u, 0x{theme['text'][1:]}u,",
        f"    0x{theme['muted'][1:]}u, 0x{theme['accent'][1:]}u, 0x{theme['border'][1:]}u,",
        f"    0x{theme['button_text'][1:]}u",
        "};",
        "",
        "static int app_action(void *context, uint32_t node_id, const char *action, const char *message) {",
        "    (void)context;",
        "    (void)node_id;",
        '    if (strcmp(action, "show-message") == 0) {',
        f"        MessageBoxA(NULL, message[0] ? message : {_c_string(title)}, {_c_string(title)}, MB_OK | MB_ICONINFORMATION);",
        "        return 0;",
        "    }",
        '    if (strcmp(action, "close-window") == 0) {',
        "        PostQuitMessage(0);",
        "        return 0;",
        "    }",
        "    return 1;",
        "}",
        "",
        "int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show_command) {",
        "    RguiDocument document;",
        "    RguiNode node;",
        "    RguiWin32Options options;",
        "    (void)instance; (void)previous; (void)command_line; (void)show_command;",
        f"    if (rgui_document_init(&document, {root_id}u, {_enum_name(root['component'])},",
        f"                          {float(project['viewport']['width']):.3f}, {float(project['viewport']['height']):.3f}) != RGUI_STATUS_OK) return 2;",
        f"    document.nodes[0].child_layout = RGUI_LAYOUT_{root['layout'].upper()};",
        f"    document.nodes[0].gap = {float(root.get('gap', 0)):.3f};",
        f"    document.nodes[0].grid_columns = {int(root.get('grid_columns', 0))}u;",
    ]
    for node in nodes:
        if node["id"] == root_id:
            continue
        frame = node["frame"]
        lines.extend([
            f"    if (rgui_node_init(&node, {node['id']}u, {node['parent_id']}u, {_enum_name(node['component'])}) != RGUI_STATUS_OK) return 3;",
            f"    node.child_layout = RGUI_LAYOUT_{node['layout'].upper()};",
            f"    node.frame = (RguiRect){{{float(frame['x']):.3f}, {float(frame['y']):.3f}, {float(frame['width']):.3f}, {float(frame['height']):.3f}}};",
            f"    node.min_width = {float(node['min_width']):.3f}; node.min_height = {float(node['min_height']):.3f};",
            f"    node.max_width = {float(node['max_width']):.3f}; node.max_height = {float(node['max_height']):.3f};",
            f"    node.gap = {float(node.get('gap', 0)):.3f}; node.grid_columns = {int(node.get('grid_columns', 0))}u;",
            f"    node.dock_edge = RGUI_DOCK_{node.get('dock_edge', 'none').upper()};",
            f"    node.flags = {(1 if node.get('visible', True) else 0) | (2 if node.get('enabled', True) else 0)}u;",
            f"    (void)snprintf(node.text, sizeof(node.text), \"%s\", {_c_string(node.get('text', ''))});",
            f"    (void)snprintf(node.on_click, sizeof(node.on_click), \"%s\", {_c_string(node.get('on_click', ''))});",
            f"    (void)snprintf(node.event_message, sizeof(node.event_message), \"%s\", {_c_string(node.get('event_message', ''))});",
            "    if (rgui_document_add(&document, &node) != RGUI_STATUS_OK) return 4;",
        ])
    lines.extend([
        "    memset(&options, 0, sizeof(options));",
        "    options.struct_size = (uint32_t)sizeof(options);",
        f"    options.title = {_c_string(title)};",
        "    options.theme = APP_THEME;",
        "    options.on_action = app_action;",
        "    options.resizable = 1u;",
        "    return rgui_win32_run(&document, &options);",
        "}",
        "",
    ])
    return "\n".join(lines)


def build_windows_executable(
    project: dict[str, Any],
    output_path: str | os.PathLike[str],
    *,
    repository_root: str | os.PathLike[str],
    compiler: str | None = None,
) -> BuildResult:
    """Compile a generated app with MSVC or a MinGW-w64 compiler; never invokes a shell."""
    validate_project(project)
    if os.name == "nt":
        candidates = [compiler] if compiler else ["cl", "gcc", "clang"]
    else:
        candidates = [compiler] if compiler else ["x86_64-w64-mingw32-gcc"]
    selected = next((candidate for candidate in candidates if candidate and shutil.which(candidate)), None)
    if selected is None:
        target_hint = "MSVC or MinGW-w64" if os.name == "nt" else "x86_64-w64-mingw32-gcc"
        raise GuiBuilderProjectError(
            f"Windows executable generation needs {target_hint}; use Export C to create the source on this host"
        )

    root = Path(repository_root).resolve()
    output = Path(output_path).resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="reaper-rgui-") as temporary:
        source = Path(temporary) / "rgui_generated_app.c"
        source.write_text(generate_app_source(project), encoding="utf-8", newline="\n")
        include_dir = root / "include"
        core = root / "src" / "gui_builder.c"
        win32 = root / "src" / "gui_builder_win32.c"
        if not core.is_file() or not win32.is_file():
            raise GuiBuilderProjectError("the native RGUI sources are missing from this Reaper checkout")

        compiler_name = Path(selected).name.casefold()
        if compiler_name in {"cl", "cl.exe"}:
            command = [
                selected, "/nologo", "/std:c17", "/W4", "/O2",
                f"/I{include_dir}", str(source), str(core), str(win32),
                f"/Fe:{output}", "/link", "user32.lib", "gdi32.lib", "/SUBSYSTEM:WINDOWS",
            ]
        else:
            command = [
                selected, "-std=c17", "-O2", "-Wall", "-Wextra", "-Wpedantic",
                "-D_WIN32_WINNT=0x0601", "-I", str(include_dir),
                str(source), str(core), str(win32), "-o", str(output),
                "-mwindows", "-luser32", "-lgdi32", "-lm",
            ]
        completed = subprocess.run(
            command, cwd=root, capture_output=True, text=True,
            timeout=180, check=False,
        )
        if completed.returncode != 0:
            details = completed.stderr.strip() or completed.stdout.strip() or "compiler returned a non-zero exit code"
            raise GuiBuilderProjectError(f"native app build failed ({completed.returncode}): {details}")
    if not output.is_file():
        raise GuiBuilderProjectError("compiler reported success but no executable was produced")
    return BuildResult(output, selected, tuple(command), completed.stdout, completed.stderr)
