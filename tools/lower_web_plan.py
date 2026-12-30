#!/usr/bin/env python3
"""Lower a validated Reaper web render plan into typed C17 node records.

This is an adapter for the existing C17 render-plan validator. It does not
compile Reaper functions, execute event handlers, or claim native .rpr AOT.
"""

from __future__ import annotations

import hashlib
import json
import math
import re
from typing import Any

from reaper.web_typed_ui_ir import TypedUIApplication, create_typed_ui_ir


PLAN_SCHEMA = "reaper.web.render-plan.v1"
MAX_SIGNALS = 16384
MAX_BINDINGS = 262144
MAX_ROUTES = 16384

ROLES = {
    "screen": "REAPER_WEB_ROLE_SCREEN",
    "stack": "REAPER_WEB_ROLE_STACK",
    "row": "REAPER_WEB_ROLE_ROW",
    "grid": "REAPER_WEB_ROLE_GRID",
    "text": "REAPER_WEB_ROLE_TEXT",
    "heading": "REAPER_WEB_ROLE_HEADING",
    "button": "REAPER_WEB_ROLE_BUTTON",
    "input": "REAPER_WEB_ROLE_INPUT",
    "form": "REAPER_WEB_ROLE_FORM",
    "image": "REAPER_WEB_ROLE_IMAGE",
    "link": "REAPER_WEB_ROLE_LINK",
    "list": "REAPER_WEB_ROLE_LIST",
    "list_item": "REAPER_WEB_ROLE_LIST_ITEM",
    "canvas": "REAPER_WEB_ROLE_CANVAS",
    "component": "REAPER_WEB_ROLE_COMPONENT",
    "slot": "REAPER_WEB_ROLE_SLOT",
    "divider": "REAPER_WEB_ROLE_DIVIDER",
    "modal": "REAPER_WEB_ROLE_MODAL",
    "menu": "REAPER_WEB_ROLE_MENU",
    "menu_item": "REAPER_WEB_ROLE_MENU_ITEM",
    "table": "REAPER_WEB_ROLE_TABLE",
    "table_row": "REAPER_WEB_ROLE_TABLE_ROW",
    "table_cell": "REAPER_WEB_ROLE_TABLE_CELL",
}

PROPERTY_KEYS = {
    "text": "REAPER_WEB_PROPERTY_TEXT",
    "label": "REAPER_WEB_PROPERTY_LABEL",
    "value": "REAPER_WEB_PROPERTY_VALUE",
    "placeholder": "REAPER_WEB_PROPERTY_PLACEHOLDER",
    "alt": "REAPER_WEB_PROPERTY_ALT",
    "url": "REAPER_WEB_PROPERTY_URL",
    "name": "REAPER_WEB_PROPERTY_NAME",
    "input_type": "REAPER_WEB_PROPERTY_INPUT_TYPE",
    "disabled": "REAPER_WEB_PROPERTY_DISABLED",
    "checked": "REAPER_WEB_PROPERTY_CHECKED",
    "required": "REAPER_WEB_PROPERTY_REQUIRED",
    "multiple": "REAPER_WEB_PROPERTY_MULTIPLE",
    "selected": "REAPER_WEB_PROPERTY_SELECTED",
    "visible": "REAPER_WEB_PROPERTY_VISIBLE",
    "component": "REAPER_WEB_PROPERTY_COMPONENT",
    "accessible_name": "REAPER_WEB_PROPERTY_ACCESSIBLE_NAME",
    "role": "REAPER_WEB_PROPERTY_ROLE",
    "min": "REAPER_WEB_PROPERTY_MIN",
    "max": "REAPER_WEB_PROPERTY_MAX",
    "step": "REAPER_WEB_PROPERTY_STEP",
    "tab_index": "REAPER_WEB_PROPERTY_TAB_INDEX",
    "busy": "REAPER_WEB_PROPERTY_BUSY",
    "expanded": "REAPER_WEB_PROPERTY_EXPANDED",
    "pressed": "REAPER_WEB_PROPERTY_PRESSED",
    "title": "REAPER_WEB_PROPERTY_TITLE",
    "read_only": "REAPER_WEB_PROPERTY_READ_ONLY",
    "autofocus": "REAPER_WEB_PROPERTY_AUTOFOCUS",
}

EVENT_KINDS = {
    "click": "REAPER_WEB_EVENT_CLICK",
    "input": "REAPER_WEB_EVENT_INPUT",
    "change": "REAPER_WEB_EVENT_CHANGE",
    "submit": "REAPER_WEB_EVENT_SUBMIT",
    "focus": "REAPER_WEB_EVENT_FOCUS",
    "blur": "REAPER_WEB_EVENT_BLUR",
    "key_down": "REAPER_WEB_EVENT_KEY_DOWN",
    "key_up": "REAPER_WEB_EVENT_KEY_UP",
    "pointer_down": "REAPER_WEB_EVENT_POINTER_DOWN",
    "pointer_up": "REAPER_WEB_EVENT_POINTER_UP",
}

STYLE_KEYS = {
    "layout": "REAPER_WEB_STYLE_LAYOUT",
    "direction": "REAPER_WEB_STYLE_DIRECTION",
    "align": "REAPER_WEB_STYLE_ALIGN",
    "justify": "REAPER_WEB_STYLE_JUSTIFY",
    "gap": "REAPER_WEB_STYLE_GAP",
    "padding": "REAPER_WEB_STYLE_PADDING",
    "width": "REAPER_WEB_STYLE_WIDTH",
    "height": "REAPER_WEB_STYLE_HEIGHT",
    "min_width": "REAPER_WEB_STYLE_MIN_WIDTH",
    "max_width": "REAPER_WEB_STYLE_MAX_WIDTH",
    "surface": "REAPER_WEB_STYLE_SURFACE",
    "ink": "REAPER_WEB_STYLE_INK",
    "font_scale": "REAPER_WEB_STYLE_FONT_SCALE",
    "font_weight": "REAPER_WEB_STYLE_FONT_WEIGHT",
    "corner": "REAPER_WEB_STYLE_CORNER",
    "border": "REAPER_WEB_STYLE_BORDER",
    "overflow": "REAPER_WEB_STYLE_OVERFLOW",
    "motion": "REAPER_WEB_STYLE_MOTION",
    "opacity": "REAPER_WEB_STYLE_OPACITY",
    "display": "REAPER_WEB_STYLE_DISPLAY",
    "position": "REAPER_WEB_STYLE_POSITION",
    "grid_columns": "REAPER_WEB_STYLE_GRID_COLUMNS",
    "grid_rows": "REAPER_WEB_STYLE_GRID_ROWS",
    "z_index": "REAPER_WEB_STYLE_Z_INDEX",
    "margin": "REAPER_WEB_STYLE_MARGIN",
    "border_width": "REAPER_WEB_STYLE_BORDER_WIDTH",
    "line_height": "REAPER_WEB_STYLE_LINE_HEIGHT",
    "letter_spacing": "REAPER_WEB_STYLE_LETTER_SPACING",
    "flex_grow": "REAPER_WEB_STYLE_FLEX_GROW",
    "flex_shrink": "REAPER_WEB_STYLE_FLEX_SHRINK",
    "grid_column_gap": "REAPER_WEB_STYLE_GRID_COLUMN_GAP",
    "grid_row_gap": "REAPER_WEB_STYLE_GRID_ROW_GAP",
    "aspect_ratio": "REAPER_WEB_STYLE_ASPECT_RATIO",
    "order": "REAPER_WEB_STYLE_ORDER",
    "outline_width": "REAPER_WEB_STYLE_OUTLINE_WIDTH",
    "overflow_x": "REAPER_WEB_STYLE_OVERFLOW_X",
    "overflow_y": "REAPER_WEB_STYLE_OVERFLOW_Y",
    "text_align": "REAPER_WEB_STYLE_TEXT_ALIGN",
    "font_style": "REAPER_WEB_STYLE_FONT_STYLE",
    "text_decoration": "REAPER_WEB_STYLE_TEXT_DECORATION",
    "white_space": "REAPER_WEB_STYLE_WHITE_SPACE",
    "flex_wrap": "REAPER_WEB_STYLE_FLEX_WRAP",
    "object_fit": "REAPER_WEB_STYLE_OBJECT_FIT",
    "border_style": "REAPER_WEB_STYLE_BORDER_STYLE",
    "cursor": "REAPER_WEB_STYLE_CURSOR",
    "visibility": "REAPER_WEB_STYLE_VISIBILITY",
    "user_select": "REAPER_WEB_STYLE_USER_SELECT",
    "pointer_events": "REAPER_WEB_STYLE_POINTER_EVENTS",
    "text_transform": "REAPER_WEB_STYLE_TEXT_TRANSFORM",
    "font_family": "REAPER_WEB_STYLE_FONT_FAMILY",
}

CONTAINER_ROLES = {
    "screen", "stack", "row", "grid", "heading", "button", "form", "link",
    "list", "list_item", "component", "slot", "modal", "menu", "menu_item",
    "table", "table_row", "table_cell",
}

STYLE_TOKENS = {
    "layout": {
        "flow": "REAPER_WEB_TOKEN_LAYOUT_FLOW",
        "block": "REAPER_WEB_TOKEN_LAYOUT_BLOCK",
        "flex": "REAPER_WEB_TOKEN_LAYOUT_FLEX",
        "grid": "REAPER_WEB_TOKEN_LAYOUT_GRID",
    },
    "direction": {
        "row": "REAPER_WEB_TOKEN_DIRECTION_ROW",
        "column": "REAPER_WEB_TOKEN_DIRECTION_COLUMN",
    },
    "align": {
        "start": "REAPER_WEB_TOKEN_ALIGN_START",
        "center": "REAPER_WEB_TOKEN_ALIGN_CENTER",
        "end": "REAPER_WEB_TOKEN_ALIGN_END",
        "stretch": "REAPER_WEB_TOKEN_ALIGN_STRETCH",
        "baseline": "REAPER_WEB_TOKEN_ALIGN_BASELINE",
    },
    "justify": {
        "start": "REAPER_WEB_TOKEN_JUSTIFY_START",
        "center": "REAPER_WEB_TOKEN_JUSTIFY_CENTER",
        "end": "REAPER_WEB_TOKEN_JUSTIFY_END",
        "space_between": "REAPER_WEB_TOKEN_JUSTIFY_SPACE_BETWEEN",
        "space_around": "REAPER_WEB_TOKEN_JUSTIFY_SPACE_AROUND",
        "space_evenly": "REAPER_WEB_TOKEN_JUSTIFY_SPACE_EVENLY",
    },
    "surface": {
        "canvas": "REAPER_WEB_TOKEN_SURFACE_CANVAS",
        "panel": "REAPER_WEB_TOKEN_SURFACE_PANEL",
        "raised": "REAPER_WEB_TOKEN_SURFACE_RAISED",
        "inset": "REAPER_WEB_TOKEN_SURFACE_INSET",
        "action.primary": "REAPER_WEB_TOKEN_SURFACE_ACTION_PRIMARY",
        "action.secondary": "REAPER_WEB_TOKEN_SURFACE_ACTION_SECONDARY",
    },
    "ink": {
        "text.primary": "REAPER_WEB_TOKEN_INK_PRIMARY",
        "text.secondary": "REAPER_WEB_TOKEN_INK_SECONDARY",
        "text.muted": "REAPER_WEB_TOKEN_INK_MUTED",
        "text.inverse": "REAPER_WEB_TOKEN_INK_INVERSE",
        "text.on_action": "REAPER_WEB_TOKEN_INK_ON_ACTION",
    },
    "border": {
        "none": "REAPER_WEB_TOKEN_BORDER_NONE",
        "subtle": "REAPER_WEB_TOKEN_BORDER_SUBTLE",
        "strong": "REAPER_WEB_TOKEN_BORDER_STRONG",
        "focus": "REAPER_WEB_TOKEN_BORDER_FOCUS",
    },
    "overflow": {
        "visible": "REAPER_WEB_TOKEN_OVERFLOW_VISIBLE",
        "hidden": "REAPER_WEB_TOKEN_OVERFLOW_HIDDEN",
        "clip": "REAPER_WEB_TOKEN_OVERFLOW_CLIP",
        "auto": "REAPER_WEB_TOKEN_OVERFLOW_AUTO",
        "scroll": "REAPER_WEB_TOKEN_OVERFLOW_SCROLL",
    },
    "motion": {
        "none": "REAPER_WEB_TOKEN_MOTION_NONE",
        "standard": "REAPER_WEB_TOKEN_MOTION_STANDARD",
        "emphasized": "REAPER_WEB_TOKEN_MOTION_EMPHASIZED",
    },
    "display": {
        "block": "REAPER_WEB_TOKEN_DISPLAY_BLOCK",
        "inline": "REAPER_WEB_TOKEN_DISPLAY_INLINE",
        "flex": "REAPER_WEB_TOKEN_DISPLAY_FLEX",
        "grid": "REAPER_WEB_TOKEN_DISPLAY_GRID",
        "none": "REAPER_WEB_TOKEN_DISPLAY_NONE",
    },
    "position": {
        "static": "REAPER_WEB_TOKEN_POSITION_STATIC",
        "relative": "REAPER_WEB_TOKEN_POSITION_RELATIVE",
        "absolute": "REAPER_WEB_TOKEN_POSITION_ABSOLUTE",
        "fixed": "REAPER_WEB_TOKEN_POSITION_FIXED",
        "sticky": "REAPER_WEB_TOKEN_POSITION_STICKY",
    },
    "overflow_x": {
        "visible": "REAPER_WEB_TOKEN_OVERFLOW_VISIBLE",
        "hidden": "REAPER_WEB_TOKEN_OVERFLOW_HIDDEN",
        "clip": "REAPER_WEB_TOKEN_OVERFLOW_CLIP",
        "auto": "REAPER_WEB_TOKEN_OVERFLOW_AUTO",
        "scroll": "REAPER_WEB_TOKEN_OVERFLOW_SCROLL",
    },
    "overflow_y": {
        "visible": "REAPER_WEB_TOKEN_OVERFLOW_VISIBLE",
        "hidden": "REAPER_WEB_TOKEN_OVERFLOW_HIDDEN",
        "clip": "REAPER_WEB_TOKEN_OVERFLOW_CLIP",
        "auto": "REAPER_WEB_TOKEN_OVERFLOW_AUTO",
        "scroll": "REAPER_WEB_TOKEN_OVERFLOW_SCROLL",
    },
    "text_align": {
        "start": "REAPER_WEB_TOKEN_TEXT_ALIGN_START",
        "center": "REAPER_WEB_TOKEN_TEXT_ALIGN_CENTER",
        "end": "REAPER_WEB_TOKEN_TEXT_ALIGN_END",
        "justify": "REAPER_WEB_TOKEN_TEXT_ALIGN_JUSTIFY",
    },
    "font_style": {
        "normal": "REAPER_WEB_TOKEN_FONT_STYLE_NORMAL",
        "italic": "REAPER_WEB_TOKEN_FONT_STYLE_ITALIC",
    },
    "text_decoration": {
        "none": "REAPER_WEB_TOKEN_TEXT_DECORATION_NONE",
        "underline": "REAPER_WEB_TOKEN_TEXT_DECORATION_UNDERLINE",
        "line_through": "REAPER_WEB_TOKEN_TEXT_DECORATION_LINE_THROUGH",
        "overline": "REAPER_WEB_TOKEN_TEXT_DECORATION_OVERLINE",
    },
    "white_space": {
        "normal": "REAPER_WEB_TOKEN_WHITE_SPACE_NORMAL",
        "nowrap": "REAPER_WEB_TOKEN_WHITE_SPACE_NOWRAP",
        "pre": "REAPER_WEB_TOKEN_WHITE_SPACE_PRE",
        "pre_wrap": "REAPER_WEB_TOKEN_WHITE_SPACE_PRE_WRAP",
        "pre_line": "REAPER_WEB_TOKEN_WHITE_SPACE_PRE_LINE",
    },
    "flex_wrap": {
        "nowrap": "REAPER_WEB_TOKEN_FLEX_WRAP_NOWRAP",
        "wrap": "REAPER_WEB_TOKEN_FLEX_WRAP_WRAP",
        "wrap_reverse": "REAPER_WEB_TOKEN_FLEX_WRAP_WRAP_REVERSE",
    },
    "object_fit": {
        "contain": "REAPER_WEB_TOKEN_OBJECT_FIT_CONTAIN",
        "cover": "REAPER_WEB_TOKEN_OBJECT_FIT_COVER",
        "fill": "REAPER_WEB_TOKEN_OBJECT_FIT_FILL",
        "none": "REAPER_WEB_TOKEN_OBJECT_FIT_NONE",
        "scale_down": "REAPER_WEB_TOKEN_OBJECT_FIT_SCALE_DOWN",
    },
    "border_style": {
        "none": "REAPER_WEB_TOKEN_BORDER_STYLE_NONE",
        "solid": "REAPER_WEB_TOKEN_BORDER_STYLE_SOLID",
        "dashed": "REAPER_WEB_TOKEN_BORDER_STYLE_DASHED",
        "dotted": "REAPER_WEB_TOKEN_BORDER_STYLE_DOTTED",
        "double": "REAPER_WEB_TOKEN_BORDER_STYLE_DOUBLE",
    },
    "cursor": {
        "default": "REAPER_WEB_TOKEN_CURSOR_DEFAULT",
        "pointer": "REAPER_WEB_TOKEN_CURSOR_POINTER",
        "text": "REAPER_WEB_TOKEN_CURSOR_TEXT",
        "grab": "REAPER_WEB_TOKEN_CURSOR_GRAB",
        "not_allowed": "REAPER_WEB_TOKEN_CURSOR_NOT_ALLOWED",
    },
    "visibility": {
        "visible": "REAPER_WEB_TOKEN_VISIBILITY_VISIBLE",
        "hidden": "REAPER_WEB_TOKEN_VISIBILITY_HIDDEN",
    },
    "user_select": {
        "auto": "REAPER_WEB_TOKEN_USER_SELECT_AUTO",
        "none": "REAPER_WEB_TOKEN_USER_SELECT_NONE",
        "text": "REAPER_WEB_TOKEN_USER_SELECT_TEXT",
    },
    "pointer_events": {
        "auto": "REAPER_WEB_TOKEN_POINTER_EVENTS_AUTO",
        "none": "REAPER_WEB_TOKEN_POINTER_EVENTS_NONE",
    },
    "text_transform": {
        "none": "REAPER_WEB_TOKEN_TEXT_TRANSFORM_NONE",
        "uppercase": "REAPER_WEB_TOKEN_TEXT_TRANSFORM_UPPERCASE",
        "lowercase": "REAPER_WEB_TOKEN_TEXT_TRANSFORM_LOWERCASE",
        "capitalize": "REAPER_WEB_TOKEN_TEXT_TRANSFORM_CAPITALIZE",
    },
    "font_family": {
        "ui_sans": "REAPER_WEB_TOKEN_FONT_FAMILY_UI_SANS",
        "ui_serif": "REAPER_WEB_TOKEN_FONT_FAMILY_UI_SERIF",
        "ui_mono": "REAPER_WEB_TOKEN_FONT_FAMILY_UI_MONO",
    },
}

NUMERIC_STYLES = {
    "gap", "padding", "width", "height", "min_width", "max_width",
    "font_scale", "font_weight", "corner", "opacity", "grid_columns",
    "grid_rows", "z_index", "margin", "border_width", "line_height",
    "letter_spacing", "flex_grow", "flex_shrink", "grid_column_gap",
    "grid_row_gap", "aspect_ratio", "order", "outline_width",
}
BOOLEAN_PROPERTIES = {
    "disabled", "checked", "required", "multiple", "selected",
    "visible", "busy", "expanded", "pressed", "read_only", "autofocus",
}
NUMERIC_PROPERTIES = {"min", "max", "step", "tab_index"}


class LoweringError(ValueError):
    """Raised when a render plan cannot be represented by the C17 UI ABI."""


def _require_pair(value: Any, where: str) -> tuple[str, Any]:
    if not isinstance(value, list) or len(value) != 2 or not isinstance(value[0], str):
        raise LoweringError(f"{where} must be a [name, value] pair")
    return value[0], value[1]


def _fnv1a(value: str) -> int:
    result = 2166136261
    for byte in value.encode("utf-8"):
        result ^= byte
        result = (result * 16777619) & 0xFFFFFFFF
    result &= 0x7FFFFFFF
    return result or 1


def _child_role_allowed(parent_role: str, child_role: str) -> bool:
    if parent_role == "list":
        return child_role == "list_item"
    if parent_role == "table":
        return child_role == "table_row"
    if parent_role == "table_row":
        return child_role == "table_cell"
    if parent_role == "menu":
        return child_role == "menu_item"
    return parent_role in CONTAINER_ROLES


def _stable_ids(names: list[str], prefix: str) -> dict[str, int]:
    result: dict[str, int] = {}
    occupied: dict[int, str] = {}
    for name in names:
        value = _fnv1a(prefix + ":" + name)
        previous = occupied.get(value)
        if previous is not None and previous != name:
            raise LoweringError(f"stable ID collision between {previous!r} and {name!r}")
        occupied[value] = name
        result[name] = value
    return result


def _c_string(value: str) -> str:
    encoded = value.encode("utf-8")
    if len(encoded) > 65535:
        raise LoweringError("text value exceeds the C17 render-plan ABI limit")
    pieces = ['"']
    for byte in encoded:
        if byte == 0:
            raise LoweringError("NUL bytes are not permitted in UI text")
        if byte == 34:
            pieces.append(r'\"')
        elif byte == 92:
            pieces.append(r"\\")
        elif byte == 10:
            pieces.append(r"\n")
        elif byte == 13:
            pieces.append(r"\r")
        elif byte == 9:
            pieces.append(r"\t")
        elif 32 <= byte <= 126:
            pieces.append(chr(byte))
        else:
            pieces.append(f"\\{byte:03o}")
    pieces.append('"')
    return "".join(pieces)


def _c_number(value: int | float) -> str:
    if isinstance(value, bool):
        raise LoweringError("boolean is not a numeric UI value")
    if isinstance(value, int):
        if value < -(2**63) or value > (2**63 - 1):
            raise LoweringError("integer does not fit the C17 render-plan ABI")
        return str(value)
    if not math.isfinite(value):
        raise LoweringError("non-finite numbers are not permitted in a render plan")
    rendered = format(value, ".17g")
    if "." not in rendered and "e" not in rendered.lower():
        rendered += ".0"
    return rendered


def _property_initializer(name: str, value: Any) -> str:
    key = PROPERTY_KEYS.get(name)
    if key is None:
        raise LoweringError(f"unsupported property {name!r}")
    if name in BOOLEAN_PROPERTIES:
        if not isinstance(value, bool):
            raise LoweringError(f"property {name!r} must be boolean")
        return (
            "{.key = " + key + ", .value_kind = REAPER_WEB_VALUE_BOOLEAN, "
            ".value.boolean = " + ("1u" if value else "0u") + "}"
        )
    if name in NUMERIC_PROPERTIES:
        if isinstance(value, bool) or not isinstance(value, (int, float)):
            raise LoweringError(f"property {name!r} must be numeric")
        if name == "step" and value <= 0:
            raise LoweringError("property 'step' must be positive")
        kind = "REAPER_WEB_VALUE_INTEGER" if isinstance(value, int) else "REAPER_WEB_VALUE_NUMBER"
        field = "integer" if isinstance(value, int) else "number"
        return (
            "{.key = " + key + ", .value_kind = " + kind + ", "
            ".value." + field + " = " + _c_number(value) + "}"
        )
    if name == "value" and isinstance(value, (int, float)) and not isinstance(value, bool):
        kind = "REAPER_WEB_VALUE_INTEGER" if isinstance(value, int) else "REAPER_WEB_VALUE_NUMBER"
        field = "integer" if isinstance(value, int) else "number"
        return (
            "{.key = " + key + ", .value_kind = " + kind + ", "
            ".value." + field + " = " + _c_number(value) + "}"
        )
    if not isinstance(value, str):
        raise LoweringError(f"property {name!r} must be text")
    literal = _c_string(value)
    return (
        "{.key = " + key + ", .value_kind = REAPER_WEB_VALUE_TEXT, "
        f".value.text = {{{literal}, {len(value.encode('utf-8'))}u}}"
        + "}"
    )


def _style_initializer(name: str, value: Any) -> str:
    key = STYLE_KEYS.get(name)
    if key is None:
        raise LoweringError(f"unsupported style {name!r}")
    if name in NUMERIC_STYLES:
        if isinstance(value, bool) or not isinstance(value, (int, float)):
            raise LoweringError(f"style {name!r} must be numeric")
        if (value < 0 and name not in {"order", "margin", "letter_spacing"}) or value > 1_000_000:
            raise LoweringError(f"style {name!r} is outside the C17 ABI range")
        if name == "opacity" and value > 1:
            raise LoweringError("style 'opacity' must be between 0 and 1")
        if name == "font_scale" and value > 8:
            raise LoweringError("style 'font_scale' must be at most 8")
        if name == "font_weight" and (value < 100 or value > 900 or value % 100 != 0):
            raise LoweringError("style 'font_weight' must be 100..900 in steps of 100")
        if name in {"grid_columns", "grid_rows"} and (
            value < 1 or value > 64 or int(value) != value
        ):
            raise LoweringError(f"style {name!r} must be an integer from 1 to 64")
        if name == "z_index" and int(value) != value:
            raise LoweringError("style 'z_index' must be an integer")
        if name == "order" and (value < -1000 or value > 1000 or int(value) != value):
            raise LoweringError("style 'order' must be an integer from -1000 to 1000")
        if name == "line_height" and (value < 0.8 or value > 4.0):
            raise LoweringError("style 'line_height' must be from 0.8 to 4.0")
        if name == "aspect_ratio" and value <= 0:
            raise LoweringError("style 'aspect_ratio' must be positive")
        if name in {"flex_grow", "flex_shrink"} and value > 1000:
            raise LoweringError(f"style {name!r} must not exceed 1000")
        if name in {"border_width", "outline_width"} and value > 64:
            raise LoweringError(f"style {name!r} must not exceed 64")
        return (
            "{.key = " + key + ", .value_kind = REAPER_WEB_STYLE_NUMBER, "
            ".value.number = " + _c_number(value) + "}"
        )
    if not isinstance(value, str):
        raise LoweringError(f"style {name!r} must be a semantic token")
    token = STYLE_TOKENS.get(name, {}).get(value)
    if token is None:
        raise LoweringError(f"unsupported {name!r} style token {value!r}")
    return (
        "{.key = " + key + ", .value_kind = REAPER_WEB_STYLE_TOKEN, "
        ".value.token = " + token + "}"
    )


def _normalise_plan(plan: Any) -> tuple[list[dict[str, Any]], dict[str, Any]]:
    if (
        not isinstance(plan, list)
        or len(plan) != 6
        or plan[0] != PLAN_SCHEMA
        or not isinstance(plan[1], str)
        or not plan[1]
        or not isinstance(plan[2], list)
        or any(not isinstance(plan[index], list) for index in (3, 4, 5))
    ):
        raise LoweringError("unsupported Reaper render-plan envelope")

    if len(plan[3]) > MAX_SIGNALS or len(plan[4]) > MAX_BINDINGS or len(plan[5]) > MAX_ROUTES:
        raise LoweringError("signal, binding or route descriptors exceed the Reaper web limits")

    nodes: dict[str, dict[str, Any]] = {}
    ordered_ids: list[str] = []
    parent_of: dict[str, str] = {}
    global_styles: list[tuple[str, Any]] = []
    has_global_style = False
    binding_instructions: list[tuple[str, str, str]] = []
    route_instructions: list[tuple[str, str]] = []
    signal_ids: list[str] = []
    for signal in plan[3]:
        if (
            not isinstance(signal, list)
            or len(signal) != 5
            or not isinstance(signal[0], str)
            or not signal[0]
            or signal[0] in signal_ids
        ):
            raise LoweringError("invalid or duplicate Reaper signal descriptor")
        signal_ids.append(signal[0])

    expected_bindings: list[tuple[str, str, str]] = []
    binding_targets: set[tuple[str, str]] = set()
    for descriptor in plan[4]:
        if (
            not isinstance(descriptor, list)
            or len(descriptor) != 4
            or descriptor[0] != "reaper.web.binding.v1"
            or not all(isinstance(value, str) for value in descriptor[1:])
            or descriptor[1] not in signal_ids
            or descriptor[3] not in {"text", "value", "checked", "disabled", "selected", "visible"}
        ):
            raise LoweringError("invalid Reaper signal binding descriptor")
        target = (descriptor[2], descriptor[3])
        if target in binding_targets:
            raise LoweringError("duplicate Reaper signal binding target")
        binding_targets.add(target)
        expected_bindings.append((descriptor[1], descriptor[2], descriptor[3]))

    expected_routes: list[tuple[str, str]] = []
    route_paths: set[str] = set()
    for descriptor in plan[5]:
        if (
            not isinstance(descriptor, list)
            or len(descriptor) != 3
            or descriptor[0] != "reaper.web.route.v1"
            or not isinstance(descriptor[1], str)
            or not descriptor[1].startswith("/")
            or not isinstance(descriptor[2], str)
        ):
            raise LoweringError("invalid Reaper route descriptor")
        if descriptor[1] in route_paths:
            raise LoweringError("duplicate Reaper route path")
        route_paths.add(descriptor[1])
        expected_routes.append((descriptor[1], descriptor[2]))

    for index, instruction in enumerate(plan[2]):
        if not isinstance(instruction, list) or not instruction or not isinstance(instruction[0], str):
            raise LoweringError(f"instruction {index} has an invalid shape")
        opcode = instruction[0]

        if opcode == "set_global_style":
            if has_global_style or len(instruction) != 2 or not isinstance(instruction[1], list):
                raise LoweringError("invalid or duplicate set_global_style instruction")
            has_global_style = True
            global_styles = [_require_pair(entry, "global style") for entry in instruction[1]]
        elif opcode == "create_node":
            if len(instruction) != 3:
                raise LoweringError("create_node requires node ID and role")
            node_id, role = instruction[1], instruction[2]
            if (
                not isinstance(node_id, str)
                or not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_.:-]{0,127}", node_id)
                or node_id in nodes
            ):
                raise LoweringError(f"invalid or duplicate node ID {node_id!r}")
            if not isinstance(role, str) or role not in ROLES:
                raise LoweringError(f"unsupported node role {role!r}")
            nodes[node_id] = {
                "id": node_id,
                "role": role,
                "properties": [],
                "styles": [],
                "handlers": [],
            }
            ordered_ids.append(node_id)
        elif opcode in {"set_property", "set_style", "bind_event"}:
            expected_length = 4
            if (
                len(instruction) != expected_length
                or not isinstance(instruction[1], str)
                or instruction[1] not in nodes
            ):
                raise LoweringError(f"{opcode} has an invalid target or shape")
            node = nodes[instruction[1]]
            if opcode == "set_property":
                name, value = instruction[2], instruction[3]
                if not isinstance(name, str):
                    raise LoweringError("property name must be text")
                if any(pair[0] == name for pair in node["properties"]):
                    raise LoweringError(f"duplicate property {name!r} on {instruction[1]!r}")
                node["properties"].append((name, value))
            elif opcode == "set_style":
                name, value = instruction[2], instruction[3]
                if not isinstance(name, str):
                    raise LoweringError("style name must be text")
                if any(pair[0] == name for pair in node["styles"]):
                    raise LoweringError(f"duplicate style {name!r} on {instruction[1]!r}")
                node["styles"].append((name, value))
            else:
                event_kind, handler_name = instruction[2], instruction[3]
                if (
                    not isinstance(event_kind, str)
                    or event_kind not in EVENT_KINDS
                    or not isinstance(handler_name, str)
                    or not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", handler_name, flags=re.ASCII)
                ):
                    raise LoweringError("unsupported event kind or handler symbol")
                if any(entry[0] == event_kind for entry in node["handlers"]):
                    raise LoweringError(f"duplicate {event_kind!r} event on {instruction[1]!r}")
                node["handlers"].append((event_kind, handler_name))
        elif opcode == "bind_signal":
            if (
                len(instruction) != 4
                or not all(isinstance(value, str) for value in instruction[1:])
            ):
                raise LoweringError("bind_signal requires signal, node and property names")
            signal_id, node_id, property_name = instruction[1:]
            if node_id not in nodes:
                raise LoweringError(f"bind_signal refers to unknown node {node_id!r}")
            if property_name not in {"text", "value", "checked", "disabled", "selected", "visible"}:
                raise LoweringError(f"unsupported signal binding property {property_name!r}")
            if not signal_id:
                raise LoweringError("signal binding requires a non-empty signal ID")
            binding_instructions.append((signal_id, node_id, property_name))
        elif opcode == "register_route":
            if (
                len(instruction) != 3
                or not isinstance(instruction[1], str)
                or not instruction[1].startswith("/")
                or not isinstance(instruction[2], str)
                or instruction[2] not in nodes
            ):
                raise LoweringError("register_route requires an absolute path and existing node")
            route_instructions.append((instruction[1], instruction[2]))
        elif opcode == "append_child":
            if (
                len(instruction) != 3
                or not isinstance(instruction[1], str)
                or not isinstance(instruction[2], str)
            ):
                raise LoweringError("append_child requires text parent and child IDs")
            parent_id, child_id = instruction[1], instruction[2]
            if parent_id not in nodes or child_id not in nodes or child_id in parent_of:
                raise LoweringError("append_child refers to a missing node or repeats a parent")
            parent_of[child_id] = parent_id
        else:
            raise LoweringError(f"unsupported render-plan opcode {opcode!r}")

    if binding_instructions != expected_bindings:
        raise LoweringError("render-plan signal bindings do not match binding descriptors")
    if route_instructions != expected_routes:
        raise LoweringError("render-plan routes do not match route descriptors")
    if not ordered_ids:
        raise LoweringError("render plan contains no UI nodes")
    root_id = ordered_ids[0]
    if nodes[root_id]["role"] != "screen" or root_id in parent_of:
        raise LoweringError("render plan root must be an unparented screen node")
    if len(parent_of) != len(ordered_ids) - 1:
        raise LoweringError("every non-root node must have exactly one parent")

    ordered_nodes: list[dict[str, Any]] = []
    ancestry: list[str] = []
    for index, node_id in enumerate(ordered_ids):
        node = nodes[node_id]
        if index == 0:
            depth = 0
            ancestry = [node_id]
        else:
            parent_id = parent_of.get(node_id)
            if parent_id is None or parent_id not in ancestry:
                raise LoweringError(f"node {node_id!r} is not in its parent's preorder subtree")
            parent_node = nodes[parent_id]
            if not _child_role_allowed(parent_node["role"], node["role"]):
                raise LoweringError(
                    f"role {parent_node['role']!r} cannot contain {node['role']!r}"
                )
            depth = ancestry.index(parent_id) + 1
            if depth >= 128:
                raise LoweringError("render tree exceeds the C17 depth limit")
            ancestry = ancestry[:depth]
            ancestry.append(node_id)
        node["depth"] = depth
        node["parent"] = parent_of.get(node_id)
        ordered_nodes.append(node)

    if global_styles:
        root = nodes[root_id]
        local_keys = {name for name, _ in root["styles"]}
        global_keys = set()
        merged = []
        for name, value in global_styles:
            if name in global_keys:
                raise LoweringError(f"duplicate global style {name!r}")
            global_keys.add(name)
            if name not in local_keys:
                merged.append((name, value))
        root["styles"] = merged + root["styles"]

    for node in ordered_nodes:
        if len(node["properties"]) > 32 or len(node["styles"]) > 32 or len(node["handlers"]) > 16:
            raise LoweringError("a node exceeds the C17 per-node descriptor limits")
        if node["role"] == "text":
            text_values = [value for name, value in node["properties"] if name == "text"]
            if len(text_values) != 1 or not isinstance(text_values[0], str):
                raise LoweringError("text role requires exactly one text property")
            node["text"] = text_values[0]
            node["has_text"] = True
            node["properties"] = [(name, value) for name, value in node["properties"] if name != "text"]
        elif node["role"] == "heading":
            text_values = [value for name, value in node["properties"] if name == "text"]
            if len(text_values) > 1:
                raise LoweringError("heading role has duplicate text values")
            node["text"] = text_values[0] if text_values else ""
            node["has_text"] = bool(text_values)
            node["properties"] = [(name, value) for name, value in node["properties"] if name != "text"]
        else:
            node["text"] = ""
            node["has_text"] = False

    node_names = [node["id"] for node in ordered_nodes]
    node_ids = _stable_ids(node_names, "node")
    handler_names = sorted({
        handler_name
        for node in ordered_nodes
        for _, handler_name in node["handlers"]
    })
    handler_ids = _stable_ids(handler_names, "handler")

    for node in ordered_nodes:
        node["numeric_id"] = node_ids[node["id"]]
        node["parent_numeric_id"] = node_ids[node["parent"]] if node["parent"] else 0
        node["compiled_handlers"] = [
            (EVENT_KINDS[event_kind], handler_ids[handler_name])
            for event_kind, handler_name in node["handlers"]
        ]

    return ordered_nodes, {
        "node_ids": node_ids,
        "handler_ids": handler_ids,
        "application_id": plan[1],
        "signal_count": len(plan[3]) if isinstance(plan[3], list) else 0,
        "binding_count": len(plan[4]) if isinstance(plan[4], list) else 0,
        "route_count": len(plan[5]) if isinstance(plan[5], list) else 0,
    }


def lower_plan_artifacts(
    plan: Any,
    source_sha256: str | None = None,
) -> tuple[str, TypedUIApplication]:
    """Return deterministic C17 records and the immutable Typed UI IR."""
    nodes, metadata = _normalise_plan(plan)
    if source_sha256 is None:
        encoded_plan = json.dumps(plan, ensure_ascii=False, allow_nan=False, separators=(",", ":"))
        source_sha256 = hashlib.sha256(encoded_plan.encode("utf-8")).hexdigest()
    typed_ir = create_typed_ui_ir(nodes, metadata, plan, source_sha256)
    property_arrays: list[str] = []
    style_arrays: list[str] = []
    handler_arrays: list[str] = []
    node_initializers: list[str] = []
    property_total = 0
    style_total = 0
    handler_total = 0
    text_count = 0

    for index, node in enumerate(nodes):
        properties = [
            _property_initializer(name, value)
            for name, value in node["properties"]
        ]
        styles = [
            _style_initializer(name, value)
            for name, value in node["styles"]
        ]
        handlers = [
            "{.event_kind = " + event_kind + ", .handler_id = " + str(handler_id) + "u}"
            for event_kind, handler_id in node["compiled_handlers"]
        ]
        if properties:
            property_arrays.append(
                f"static const ReaperWebProperty properties_{index}[] = {{\n    "
                + ",\n    ".join(properties)
                + "\n};"
            )
        if styles:
            style_arrays.append(
                f"static const ReaperWebStyle styles_{index}[] = {{\n    "
                + ",\n    ".join(styles)
                + "\n};"
            )
        if handlers:
            handler_arrays.append(
                f"static const ReaperWebHandler handlers_{index}[] = {{\n    "
                + ",\n    ".join(handlers)
                + "\n};"
            )

        text = node["text"]
        has_text = node["has_text"]
        text_initializer = (
            "{" + _c_string(text) + ", " + str(len(text.encode("utf-8"))) + "u}"
            if has_text
            else "{NULL, 0u}"
        )
        if has_text:
            text_count += 1
        parent = node["parent_numeric_id"]
        node_initializers.append(
            "    {\n"
            f"        .node_id = {node['numeric_id']}u,\n"
            f"        .parent_id = {parent}u,\n"
            f"        .depth = {node['depth']}u,\n"
            f"        .role = {ROLES[node['role']]},\n"
            f"        .text = {text_initializer},\n"
            f"        .properties = {'properties_' + str(index) if properties else 'NULL'},\n"
            f"        .property_count = {len(properties)}u,\n"
            f"        .styles = {'styles_' + str(index) if styles else 'NULL'},\n"
            f"        .style_count = {len(styles)}u,\n"
            f"        .handlers = {'handlers_' + str(index) if handlers else 'NULL'},\n"
            f"        .handler_count = {len(handlers)}u,\n"
            "        .source_file_id = 0u, .source_start = 0u, .source_end = 0u\n"
            "    }"
        )
        property_total += len(properties)
        style_total += len(styles)
        handler_total += len(handlers)

    node_count = len(nodes)
    instruction_capacity = node_count + text_count + property_total + style_total + handler_total + node_count - 1
    scratch_capacity = node_count * 2 + 1
    if node_count > 16384 or instruction_capacity > 262144:
        raise LoweringError("render plan exceeds the C17 node or instruction limit")
    source = [
        "/* Generated by tools/lower_web_plan.py. Do not edit by hand. */",
        '#include "reaper/web_render_plan.h"',
        "",
    ]
    source.extend(property_arrays)
    source.extend(style_arrays)
    source.extend(handler_arrays)
    source.extend([
        "",
        f"static const char application_id[] = {_c_string(metadata['application_id'])};",
        "static const ReaperWebNode application_nodes[] = {",
        ",\n".join(node_initializers),
        "};",
        f"static ReaperWebInstruction application_instructions[{max(1, instruction_capacity)}u];",
        f"static uint32_t application_scratch[{scratch_capacity}u];",
        "static ReaperWebRenderPlan application_plan = {0u, 0u};",
        "static uint32_t application_plan_ready = 0u;",
        "",
        "uint32_t reaper_web_app_abi_version(void) { return 1u; }",
        "uint32_t reaper_web_app_application_id_ptr(void) { return (uint32_t)(uintptr_t)application_id; }",
        f"uint32_t reaper_web_app_application_id_length(void) {{ return {len(metadata['application_id'].encode('utf-8'))}u; }}",
        f"uint32_t reaper_web_app_node_count(void) {{ return {node_count}u; }}",
        f"uint32_t reaper_web_app_handler_count(void) {{ return {len(metadata['handler_ids'])}u; }}",
        f"uint32_t reaper_web_app_instruction_capacity(void) {{ return {instruction_capacity}u; }}",
        "",
        "uint32_t reaper_web_app_plan_build(void) {",
        f"    const ReaperWebDocument document = {{application_nodes, {node_count}u}};",
        "    ReaperWebPlanDiagnostic diagnostic = {REAPER_WEB_PLAN_OK, 0u, 0u};",
        "    const ReaperWebPlanStatus status = reaper_web_plan_build(",
        "        &document, application_instructions,",
        f"        {instruction_capacity}u, application_scratch, {scratch_capacity}u,",
        "        &application_plan, &diagnostic);",
        "    application_plan_ready = status == REAPER_WEB_PLAN_OK ? 1u : 0u;",
        "    return (uint32_t)status;",
        "}",
        "uint32_t reaper_web_app_instruction_count(void) {",
        "    return application_plan_ready ? (uint32_t)application_plan.instruction_count : 0u;",
        "}",
        "",
    ])
    source.append("uint32_t reaper_web_app_handler_name_ptr(uint32_t handler_id) {")
    source.append("    switch (handler_id) {")
    for name, handler_id in sorted(metadata["handler_ids"].items(), key=lambda item: item[1]):
        source.append(
            f"        case {handler_id}u: return (uint32_t)(uintptr_t){_c_string(name)};"
        )
    source.extend(["        default: return 0u;", "    }", "}", ""])
    source.append("uint32_t reaper_web_app_handler_name_length(uint32_t handler_id) {")
    source.append("    switch (handler_id) {")
    for name, handler_id in sorted(metadata["handler_ids"].items(), key=lambda item: item[1]):
        source.append(
            f"        case {handler_id}u: return {len(name.encode('utf-8'))}u;"
        )
    source.extend(["        default: return 0u;", "    }", "}", ""])

    source.append("uint32_t reaper_web_app_node_name_ptr(uint32_t node_id) {")
    source.append("    switch (node_id) {")
    for name, node_id in sorted(metadata["node_ids"].items(), key=lambda item: item[1]):
        source.append(
            f"        case {node_id}u: return (uint32_t)(uintptr_t){_c_string(name)};"
        )
    source.extend(["        default: return 0u;", "    }", "}", ""])
    source.append("uint32_t reaper_web_app_node_name_length(uint32_t node_id) {")
    source.append("    switch (node_id) {")
    for name, node_id in sorted(metadata["node_ids"].items(), key=lambda item: item[1]):
        source.append(
            f"        case {node_id}u: return {len(name.encode('utf-8'))}u;"
        )
    source.extend(["        default: return 0u;", "    }", "}", ""])
    source.append("uint32_t reaper_web_app_signal_count(void) { return " + str(metadata["signal_count"]) + "u; }")
    source.append("uint32_t reaper_web_app_binding_count(void) { return " + str(metadata["binding_count"]) + "u; }")
    source.append("uint32_t reaper_web_app_route_count(void) { return " + str(metadata["route_count"]) + "u; }")
    source.append("")
    return "\n".join(source), typed_ir


def lower_plan(plan: Any) -> str:
    """Compatibility helper returning only the C17 application descriptor."""
    source, _ = lower_plan_artifacts(plan)
    return source
