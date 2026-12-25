"""Versioned immutable Typed UI IR for Reaper browser applications.

The IR is a compiler-owned semantic representation. It is deliberately
independent of the JSON transport plan and of DOM/CSS host implementation.
"""

from __future__ import annotations

from dataclasses import asdict, dataclass
import hashlib
import json
import math
from typing import Any


TYPED_UI_IR_SCHEMA = "reaper.web.typed-ui-ir.v1"
TYPED_UI_IR_VERSION = 1
SIGNAL_BINDING_PROPERTIES = frozenset({
    "text", "value", "checked", "disabled", "selected", "visible"
})
PROPERTY_KEYS = frozenset({
    "text", "label", "value", "placeholder", "alt", "url", "name",
    "input_type", "disabled", "checked", "required", "multiple",
    "selected", "visible", "component", "accessible_name", "role",
    "min", "max", "step", "tab_index", "busy", "expanded", "pressed",
    "title", "read_only", "autofocus"
})
STYLE_KEYS = frozenset({
    "layout", "direction", "align", "justify", "gap", "padding", "width",
    "height", "min_width", "max_width", "surface", "ink", "font_scale",
    "font_weight", "corner", "border", "overflow", "motion", "opacity",
    "display", "position", "grid_columns", "grid_rows", "z_index", "margin",
    "border_width", "line_height", "letter_spacing", "flex_grow", "flex_shrink",
    "grid_column_gap", "grid_row_gap", "aspect_ratio", "order", "outline_width",
    "overflow_x", "overflow_y", "text_align", "font_style", "text_decoration",
    "white_space", "flex_wrap", "object_fit", "border_style", "cursor",
    "visibility", "user_select", "pointer_events", "text_transform", "font_family"
})
EVENT_KINDS = frozenset({
    "click", "input", "change", "submit", "focus", "blur",
    "key_down", "key_up", "pointer_down", "pointer_up"
})
NODE_ROLES = frozenset({
    "screen", "stack", "row", "grid", "text", "heading", "button", "input",
    "form", "image", "link", "list", "list_item", "canvas", "component",
    "slot", "divider", "modal", "menu", "menu_item", "table", "table_row",
    "table_cell"
})
BOOLEAN_PROPERTIES = frozenset({
    "disabled", "checked", "required", "multiple", "selected", "visible",
    "busy", "expanded", "pressed", "read_only", "autofocus"
})
NUMERIC_PROPERTIES = frozenset({"min", "max", "step", "tab_index"})
TEXT_PROPERTIES = frozenset({
    "text", "label", "placeholder", "alt", "url", "name", "input_type",
    "component", "accessible_name", "role", "title"
})
NUMERIC_STYLES = frozenset({
    "gap", "padding", "width", "height", "min_width", "max_width",
    "font_scale", "font_weight", "corner", "opacity", "grid_columns",
    "grid_rows", "z_index", "margin", "border_width", "line_height",
    "letter_spacing", "flex_grow", "flex_shrink", "grid_column_gap",
    "grid_row_gap", "aspect_ratio", "order", "outline_width"
})
STYLE_TOKEN_VALUES = {
    "layout": frozenset({"flow", "block", "flex", "grid"}),
    "direction": frozenset({"row", "column"}),
    "align": frozenset({"start", "center", "end", "stretch", "baseline"}),
    "justify": frozenset({"start", "center", "end", "space_between", "space_around", "space_evenly"}),
    "surface": frozenset({"canvas", "panel", "raised", "inset", "action.primary", "action.secondary"}),
    "ink": frozenset({"text.primary", "text.secondary", "text.muted", "text.inverse", "text.on_action"}),
    "border": frozenset({"none", "subtle", "strong", "focus"}),
    "overflow": frozenset({"visible", "hidden", "clip", "auto", "scroll"}),
    "motion": frozenset({"none", "standard", "emphasized"}),
    "display": frozenset({"block", "inline", "flex", "grid", "none"}),
    "position": frozenset({"static", "relative", "absolute", "fixed", "sticky"}),
    "overflow_x": frozenset({"visible", "hidden", "clip", "auto", "scroll"}),
    "overflow_y": frozenset({"visible", "hidden", "clip", "auto", "scroll"}),
    "text_align": frozenset({"start", "center", "end", "justify"}),
    "font_style": frozenset({"normal", "italic"}),
    "text_decoration": frozenset({"none", "underline", "line_through", "overline"}),
    "white_space": frozenset({"normal", "nowrap", "pre", "pre_wrap", "pre_line"}),
    "flex_wrap": frozenset({"nowrap", "wrap", "wrap_reverse"}),
    "object_fit": frozenset({"contain", "cover", "fill", "none", "scale_down"}),
    "border_style": frozenset({"none", "solid", "dashed", "dotted", "double"}),
    "cursor": frozenset({"default", "pointer", "text", "grab", "not_allowed"}),
    "visibility": frozenset({"visible", "hidden"}),
    "user_select": frozenset({"auto", "none", "text"}),
    "pointer_events": frozenset({"auto", "none"}),
    "text_transform": frozenset({"none", "uppercase", "lowercase", "capitalize"}),
    "font_family": frozenset({"ui_sans", "ui_serif", "ui_mono"}),
}


class TypedUIIRVerificationError(ValueError):
    """Raised when a Typed UI IR module violates its versioned contract."""


@dataclass(frozen=True, slots=True)
class TypedUIValue:
    kind: str
    value: bool | int | float | str | tuple["TypedUIValue", ...]


@dataclass(frozen=True, slots=True)
class TypedUIProperty:
    key: str
    value: TypedUIValue


@dataclass(frozen=True, slots=True)
class TypedUIStyle:
    key: str
    kind: str
    value: int | float | str


@dataclass(frozen=True, slots=True)
class TypedUIEvent:
    event_kind: str
    handler_name: str
    handler_id: int


@dataclass(frozen=True, slots=True)
class TypedUINode:
    node_id: int
    source_name: str
    role: str
    parent_id: int
    depth: int
    text: str | None
    properties: tuple[TypedUIProperty, ...]
    styles: tuple[TypedUIStyle, ...]
    events: tuple[TypedUIEvent, ...]


@dataclass(frozen=True, slots=True)
class TypedUISignal:
    signal_id: str
    version: int
    initial_value: TypedUIValue
    dependencies: tuple[str, ...]
    subscribers: tuple[str, ...]


@dataclass(frozen=True, slots=True)
class TypedUIBinding:
    signal_id: str
    node_name: str
    property_name: str


@dataclass(frozen=True, slots=True)
class TypedUIRoute:
    path: str
    node_name: str


@dataclass(frozen=True, slots=True)
class TypedUIApplication:
    schema: str
    version: int
    application_id: str
    source_sha256: str
    nodes: tuple[TypedUINode, ...]
    signals: tuple[TypedUISignal, ...]
    bindings: tuple[TypedUIBinding, ...]
    routes: tuple[TypedUIRoute, ...]


def _stable_id(prefix: str, name: str) -> int:
    result = 2166136261
    for byte in (prefix + ":" + name).encode("utf-8"):
        result ^= byte
        result = (result * 16777619) & 0xFFFFFFFF
    result &= 0x7FFFFFFF
    return result or 1


def _verify_typed_value(value: TypedUIValue) -> None:
    if not isinstance(value, TypedUIValue):
        raise TypedUIIRVerificationError("expected a typed UI value")
    if value.kind == "boolean" and type(value.value) is bool:
        return
    if value.kind == "integer" and type(value.value) is int:
        return
    if value.kind == "number" and type(value.value) is float and math.isfinite(value.value):
        return
    if value.kind == "text" and isinstance(value.value, str):
        return
    if value.kind == "list" and isinstance(value.value, tuple):
        for item in value.value:
            _verify_typed_value(item)
        return
    raise TypedUIIRVerificationError("typed UI value kind/value mismatch")


def _typed_value(value: Any) -> TypedUIValue:
    if type(value) is bool:
        return TypedUIValue("boolean", value)
    if type(value) is int:
        return TypedUIValue("integer", value)
    if type(value) is float:
        if not math.isfinite(value):
            raise TypedUIIRVerificationError("Typed UI IR does not permit non-finite numbers")
        return TypedUIValue("number", value)
    if isinstance(value, str):
        return TypedUIValue("text", value)
    if isinstance(value, list):
        return TypedUIValue("list", tuple(_typed_value(item) for item in value))
    raise TypedUIIRVerificationError(
        f"unsupported Typed UI IR value type: {type(value).__name__}"
    )


def _node_property(name: str, value: Any) -> TypedUIProperty:
    return TypedUIProperty(name, _typed_value(value))


def _node_style(name: str, value: Any) -> TypedUIStyle:
    if type(value) in (int, float):
        if not math.isfinite(float(value)):
            raise TypedUIIRVerificationError("style number must be finite")
        return TypedUIStyle(name, "number", value)
    if isinstance(value, str):
        return TypedUIStyle(name, "token", value)
    raise TypedUIIRVerificationError(f"unsupported typed style value for {name!r}")


def create_typed_ui_ir(
    normalized_nodes: list[dict[str, Any]],
    metadata: dict[str, Any],
    plan: list[Any],
    source_sha256: str,
) -> TypedUIApplication:
    """Build an immutable IR from the compiler-validated Reaper render plan."""
    if len(source_sha256) != 64 or any(c not in "0123456789abcdef" for c in source_sha256):
        raise TypedUIIRVerificationError("source SHA-256 must be 64 lowercase hex characters")

    typed_nodes: list[TypedUINode] = []
    for node in normalized_nodes:
        events = tuple(
            TypedUIEvent(kind, name, handler_id)
            for (kind, name), (_, handler_id) in zip(
                node["handlers"], node["compiled_handlers"], strict=True
            )
        )
        typed_nodes.append(TypedUINode(
            node_id=node["numeric_id"],
            source_name=node["id"],
            role=node["role"],
            parent_id=node["parent_numeric_id"],
            depth=node["depth"],
            text=node["text"] if node["has_text"] else None,
            properties=tuple(_node_property(k, v) for k, v in node["properties"]),
            styles=tuple(_node_style(k, v) for k, v in node["styles"]),
            events=events,
        ))

    signals: list[TypedUISignal] = []
    for signal in plan[3]:
        signals.append(TypedUISignal(
            signal_id=signal[0],
            version=signal[1],
            initial_value=_typed_value(signal[2]),
            dependencies=tuple(signal[3]),
            subscribers=tuple(signal[4]),
        ))

    bindings = tuple(
        TypedUIBinding(signal_id=descriptor[1], node_name=descriptor[2], property_name=descriptor[3])
        for descriptor in plan[4]
    )
    routes = tuple(
        TypedUIRoute(path=descriptor[1], node_name=descriptor[2])
        for descriptor in plan[5]
    )

    application = TypedUIApplication(
        schema=TYPED_UI_IR_SCHEMA,
        version=TYPED_UI_IR_VERSION,
        application_id=metadata["application_id"],
        source_sha256=source_sha256,
        nodes=tuple(typed_nodes),
        signals=tuple(signals),
        bindings=bindings,
        routes=routes,
    )
    verify_typed_ui_ir(application)
    return application


def verify_typed_ui_ir(application: TypedUIApplication) -> None:
    """Fail-closed verifier for identity, tree shape, types and references."""
    if not isinstance(application, TypedUIApplication):
        raise TypedUIIRVerificationError("expected a TypedUIApplication")
    if application.schema != TYPED_UI_IR_SCHEMA or application.version != TYPED_UI_IR_VERSION:
        raise TypedUIIRVerificationError("unsupported Typed UI IR schema/version")
    if not isinstance(application.application_id, str) or not application.application_id:
        raise TypedUIIRVerificationError("application identity must not be empty")
    if (
        len(application.source_sha256) != 64
        or any(c not in "0123456789abcdef" for c in application.source_sha256)
    ):
        raise TypedUIIRVerificationError("invalid source digest")

    if not application.nodes:
        raise TypedUIIRVerificationError("Typed UI IR requires at least one node")
    node_ids = [node.node_id for node in application.nodes]
    node_names = [node.source_name for node in application.nodes]
    if len(node_ids) != len(set(node_ids)) or 0 in node_ids:
        raise TypedUIIRVerificationError("node IDs must be unique non-zero integers")
    if len(node_names) != len(set(node_names)) or any(not name for name in node_names):
        raise TypedUIIRVerificationError("source node names must be unique and non-empty")
    for node in application.nodes:
        if node.node_id != _stable_id("node", node.source_name):
            raise TypedUIIRVerificationError("node ID does not match its stable source symbol")
        if node.role not in NODE_ROLES:
            raise TypedUIIRVerificationError(f"unknown Typed UI node role {node.role!r}")

    by_name = {node.source_name: node for node in application.nodes}
    by_id = {node.node_id: node for node in application.nodes}
    root = application.nodes[0]
    if root.role != "screen" or root.depth != 0 or root.parent_id != 0:
        raise TypedUIIRVerificationError("first node must be an unparented screen root")

    ancestor_stack: list[int] = [root.node_id]
    for index, node in enumerate(application.nodes):
        if node.depth < 0 or node.depth >= 128:
            raise TypedUIIRVerificationError("node depth is outside the C17 renderer limit")
        if index == 0:
            continue
        if node.parent_id not in by_id:
            raise TypedUIIRVerificationError(f"node {node.source_name!r} has no parent")
        if node.depth == 0 or node.depth > len(ancestor_stack):
            raise TypedUIIRVerificationError("node depth breaks preorder tree structure")
        ancestor_stack = ancestor_stack[:node.depth]
        if ancestor_stack[-1] != node.parent_id:
            raise TypedUIIRVerificationError("node parent does not match preorder ancestry")
        ancestor_stack.append(node.node_id)

    signal_ids = [signal.signal_id for signal in application.signals]
    if len(signal_ids) != len(set(signal_ids)) or any(not value for value in signal_ids):
        raise TypedUIIRVerificationError("signal IDs must be unique and non-empty")
    signal_id_set = set(signal_ids)
    for signal in application.signals:
        if type(signal.version) is not int or signal.version < 0:
            raise TypedUIIRVerificationError("signal versions must be non-negative integers")
        if any(not isinstance(item, str) or not item for item in signal.dependencies):
            raise TypedUIIRVerificationError("signal dependencies must be non-empty symbols")
        if any(not isinstance(item, str) or not item for item in signal.subscribers):
            raise TypedUIIRVerificationError("signal subscribers must be non-empty symbols")
        if any(dependency not in signal_id_set for dependency in signal.dependencies):
            raise TypedUIIRVerificationError("signal dependency references an unknown signal")
        if len(signal.dependencies) != len(set(signal.dependencies)):
            raise TypedUIIRVerificationError("signal dependencies must be unique")
        if len(signal.subscribers) != len(set(signal.subscribers)):
            raise TypedUIIRVerificationError("signal subscribers must be unique")

    binding_targets: set[tuple[str, str]] = set()
    for binding in application.bindings:
        if binding.signal_id not in signal_id_set:
            raise TypedUIIRVerificationError("binding references an unknown signal")
        if binding.node_name not in by_name:
            raise TypedUIIRVerificationError("binding references an unknown node")
        if binding.property_name not in SIGNAL_BINDING_PROPERTIES:
            raise TypedUIIRVerificationError("binding property is not supported")
        target = (binding.node_name, binding.property_name)
        if target in binding_targets:
            raise TypedUIIRVerificationError("duplicate signal binding target")
        binding_targets.add(target)

    route_paths: set[str] = set()
    for route in application.routes:
        if not route.path.startswith("/") or route.path in route_paths:
            raise TypedUIIRVerificationError("routes require unique absolute paths")
        if route.node_name not in by_name:
            raise TypedUIIRVerificationError("route references an unknown node")
        route_paths.add(route.path)

    for node in application.nodes:
        property_keys = [prop.key for prop in node.properties]
        style_keys = [style.key for style in node.styles]
        event_kinds = [event.event_kind for event in node.events]
        if node.text is not None and not isinstance(node.text, str):
            raise TypedUIIRVerificationError("node text must be a string or null")
        if len(property_keys) != len(set(property_keys)):
            raise TypedUIIRVerificationError("node properties must be unique")
        if len(style_keys) != len(set(style_keys)):
            raise TypedUIIRVerificationError("node styles must be unique")
        if len(event_kinds) != len(set(event_kinds)):
            raise TypedUIIRVerificationError("event kinds must be unique per node")
        for prop in node.properties:
            if prop.key not in PROPERTY_KEYS:
                raise TypedUIIRVerificationError(f"unknown typed UI property {prop.key!r}")
            _verify_typed_value(prop.value)
            if prop.key in BOOLEAN_PROPERTIES and prop.value.kind != "boolean":
                raise TypedUIIRVerificationError(f"property {prop.key!r} must be boolean")
            if prop.key in NUMERIC_PROPERTIES and prop.value.kind not in {"integer", "number"}:
                raise TypedUIIRVerificationError(f"property {prop.key!r} must be numeric")
            if prop.key in TEXT_PROPERTIES and prop.value.kind != "text":
                raise TypedUIIRVerificationError(f"property {prop.key!r} must be text")
            if prop.key == "value" and prop.value.kind not in {"text", "integer", "number"}:
                raise TypedUIIRVerificationError("value property has an unsupported type")
        for style in node.styles:
            if style.key not in STYLE_KEYS:
                raise TypedUIIRVerificationError(f"unknown typed UI style {style.key!r}")
            if style.key in NUMERIC_STYLES:
                if style.kind != "number" or type(style.value) not in (int, float) or not math.isfinite(float(style.value)):
                    raise TypedUIIRVerificationError(f"style {style.key!r} must be a finite number")
            else:
                if style.kind != "token" or not isinstance(style.value, str):
                    raise TypedUIIRVerificationError(f"style {style.key!r} must be a semantic token")
                allowed_tokens = STYLE_TOKEN_VALUES.get(style.key)
                if allowed_tokens is None or style.value not in allowed_tokens:
                    raise TypedUIIRVerificationError(f"style {style.key!r} has an unknown token")
        for event in node.events:
            if (
                event.event_kind not in EVENT_KINDS
                or not event.handler_name
                or event.handler_id != _stable_id("handler", event.handler_name)
            ):
                raise TypedUIIRVerificationError("event handler identity is invalid")


def typed_ui_ir_to_dict(application: TypedUIApplication) -> dict[str, Any]:
    verify_typed_ui_ir(application)
    return asdict(application)


def typed_ui_ir_json(application: TypedUIApplication) -> bytes:
    value = typed_ui_ir_to_dict(application)
    return (json.dumps(value, ensure_ascii=False, indent=2, allow_nan=False) + "\n").encode("utf-8")


def typed_ui_ir_digest(application: TypedUIApplication) -> str:
    return hashlib.sha256(typed_ui_ir_json(application)).hexdigest()
