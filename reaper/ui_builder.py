"""Reaper-native declarative UI design model and Clo Reaper Studio visual builder.

The builder edits a `make ui := {...}` declaration in ordinary .rpr source.
The Reaper parser remains the syntax authority; no parallel source grammar or
one-way code-export format is introduced.
"""
from __future__ import annotations

from .ui_theme import apply_studio_surface, fit_studio_window, studio_font

from dataclasses import dataclass, field, replace
import json
import math
import re
import tkinter as tk
from tkinter import messagebox, ttk
from typing import Any, Callable, Mapping

from .parser import Node, parse

UI_SCHEMA = "reaper.studio-ui.v1"
UI_VERSION = 1
MAX_UI_NODES = 256
MAX_UI_DEPTH = 24
_ID_PATTERN = re.compile(r"^[A-Za-z][A-Za-z0-9_-]{0,47}$")
_KEY_PATTERN = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")

CONTAINER_TYPES = frozenset({"column", "row", "card"})
COMPONENT_TYPES = (
    "column", "row", "card", "text", "button", "input", "checkbox", "slider", "spacer",
)
_PROPERTY_KEYS: dict[str, frozenset[str]] = {
    "column": frozenset({"gap", "padding", "tone"}),
    "row": frozenset({"gap", "padding", "tone"}),
    "card": frozenset({"gap", "padding", "tone"}),
    "text": frozenset({"text", "tone", "size"}),
    "button": frozenset({"text", "variant", "disabled"}),
    "input": frozenset({"text", "placeholder", "disabled"}),
    "checkbox": frozenset({"text", "checked"}),
    "slider": frozenset({"text", "minimum", "maximum", "value"}),
    "spacer": frozenset({"size"}),
}
_TONES = frozenset({"default", "muted", "accent", "surface", "raised"})
_BUTTON_VARIANTS = frozenset({"primary", "secondary", "ghost", "destructive"})
_TEXT_SIZES = frozenset({"small", "body", "title"})


class UIBuilderError(ValueError):
    """Invalid or unsupported Reaper UI design/source."""


@dataclass(frozen=True, slots=True)
class UIComponent:
    type: str
    id: str
    props: Mapping[str, Any] = field(default_factory=dict)
    children: tuple["UIComponent", ...] = ()


@dataclass(frozen=True, slots=True)
class UIDesign:
    name: str
    root: UIComponent
    version: int = UI_VERSION


def default_design() -> UIDesign:
    return UIDesign(
        name="New screen",
        root=UIComponent(
            "column", "root",
            {"gap": 12, "padding": 16, "tone": "surface"},
            (
                UIComponent("text", "title", {"text": "New screen", "size": "title"}),
                UIComponent("text", "description", {"text": "Build a Reaper-native interface"}),
                UIComponent("button", "continue", {"text": "Continue", "variant": "primary"}),
            ),
        ),
    )


def _validate_component(node: UIComponent, seen: set[str], depth: int, count: list[int]) -> None:
    if depth > MAX_UI_DEPTH:
        raise UIBuilderError(f"UI tree exceeds maximum depth ({MAX_UI_DEPTH})")
    count[0] += 1
    if count[0] > MAX_UI_NODES:
        raise UIBuilderError(f"UI tree exceeds maximum node count ({MAX_UI_NODES})")
    if not isinstance(node, UIComponent):
        raise UIBuilderError("every child must be a UIComponent")
    if not isinstance(node.type, str) or node.type not in COMPONENT_TYPES:
        raise UIBuilderError(f"unsupported component type: {node.type!r}")
    if not isinstance(node.id, str) or not _ID_PATTERN.fullmatch(node.id):
        raise UIBuilderError(f"invalid component id: {node.id!r}")
    folded_id = node.id.casefold()
    if folded_id in seen:
        raise UIBuilderError(f"duplicate component id: {node.id!r}")
    seen.add(folded_id)
    if not isinstance(node.props, Mapping):
        raise UIBuilderError(f"properties for {node.id!r} must be a mapping")
    if not isinstance(node.children, tuple):
        raise UIBuilderError(f"children for {node.id!r} must be an immutable tuple")
    unknown = set(node.props) - _PROPERTY_KEYS[node.type]
    if unknown:
        raise UIBuilderError(
            f"unsupported {node.type!r} properties: {', '.join(sorted(map(str, unknown)))}"
        )
    if node.type not in CONTAINER_TYPES and node.children:
        raise UIBuilderError(f"{node.type!r} is a leaf component and cannot contain children")
    if node.type in CONTAINER_TYPES:
        for key in ("gap", "padding"):
            value = node.props.get(key, 8 if key == "gap" else 12)
            if isinstance(value, bool) or not isinstance(value, int) or not 0 <= value <= 96:
                raise UIBuilderError(f"{node.id}.{key} must be an integer between 0 and 96")
        tone = node.props.get("tone", "surface")
        if not isinstance(tone, str) or tone not in _TONES:
            raise UIBuilderError(f"{node.id}.tone must be one of {sorted(_TONES)}")
    if node.type in {"text", "button", "input", "checkbox", "slider"}:
        label = node.props.get("text", "")
        if not isinstance(label, str) or len(label) > 256:
            raise UIBuilderError(f"{node.id}.text must be text no longer than 256 characters")
    if node.type == "text":
        text_size = node.props.get("size", "body")
        text_tone = node.props.get("tone", "default")
        if not isinstance(text_size, str) or text_size not in _TEXT_SIZES:
            raise UIBuilderError(f"{node.id}.size must be one of {sorted(_TEXT_SIZES)}")
        if not isinstance(text_tone, str) or text_tone not in _TONES:
            raise UIBuilderError(f"{node.id}.tone must be one of {sorted(_TONES)}")
    if node.type == "button":
        variant = node.props.get("variant", "primary")
        if not isinstance(variant, str) or variant not in _BUTTON_VARIANTS:
            raise UIBuilderError(f"{node.id}.variant must be one of {sorted(_BUTTON_VARIANTS)}")
        if type(node.props.get("disabled", False)) is not bool:
            raise UIBuilderError(f"{node.id}.disabled must be boolean")
    if node.type == "input":
        placeholder = node.props.get("placeholder", "")
        if not isinstance(placeholder, str) or len(placeholder) > 256:
            raise UIBuilderError(f"{node.id}.placeholder must be text no longer than 256 characters")
        if type(node.props.get("disabled", False)) is not bool:
            raise UIBuilderError(f"{node.id}.disabled must be boolean")
    if node.type == "checkbox" and type(node.props.get("checked", False)) is not bool:
        raise UIBuilderError(f"{node.id}.checked must be boolean")
    if node.type == "slider":
        minimum = node.props.get("minimum", 0)
        maximum = node.props.get("maximum", 100)
        value = node.props.get("value", 50)
        numbers = (minimum, maximum, value)
        if any(isinstance(item, bool) or not isinstance(item, (int, float)) for item in numbers):
            raise UIBuilderError(f"{node.id} slider bounds and value must be numeric")
        if not all(math.isfinite(float(item)) for item in numbers):
            raise UIBuilderError(f"{node.id} slider values must be finite")
        if maximum <= minimum or not minimum <= value <= maximum:
            raise UIBuilderError(f"{node.id} slider requires minimum < value range <= maximum")
    if node.type == "spacer":
        size = node.props.get("size", 16)
        if isinstance(size, bool) or not isinstance(size, int) or not 0 <= size <= 256:
            raise UIBuilderError(f"{node.id}.size must be an integer between 0 and 256")
    for child in node.children:
        _validate_component(child, seen, depth + 1, count)


def validate_design(design: UIDesign) -> None:
    if not isinstance(design, UIDesign):
        raise UIBuilderError("expected a UIDesign")
    if type(design.version) is not int or design.version != UI_VERSION:
        raise UIBuilderError(f"unsupported UI design version: {design.version!r}")
    if not isinstance(design.name, str) or not design.name.strip() or len(design.name) > 80:
        raise UIBuilderError("screen name must contain 1–80 characters")
    if not isinstance(design.root, UIComponent):
        raise UIBuilderError("the screen root must be a UIComponent")
    if not isinstance(design.root.type, str) or design.root.type not in CONTAINER_TYPES:
        raise UIBuilderError("the screen root must be a column, row or card")
    _validate_component(design.root, set(), 1, [0])


def _component_to_value(node: UIComponent) -> dict[str, Any]:
    return {
        "type": node.type,
        "id": node.id,
        "props": dict(node.props),
        "children": [_component_to_value(child) for child in node.children],
    }


def design_to_value(design: UIDesign) -> dict[str, Any]:
    validate_design(design)
    return {
        "schema": UI_SCHEMA,
        "version": design.version,
        "name": design.name,
        "root": _component_to_value(design.root),
    }


def _format_reaper_value(value: Any, depth: int = 0) -> str:
    if depth > MAX_UI_DEPTH + 4:
        raise UIBuilderError("serialized UI value exceeds the nesting limit")
    if value is None:
        return "nothing"
    if value is True:
        return "true"
    if value is False:
        return "false"
    if isinstance(value, str):
        return json.dumps(value, ensure_ascii=False)
    if isinstance(value, int) and not isinstance(value, bool):
        return str(value)
    if isinstance(value, float):
        if not math.isfinite(value):
            raise UIBuilderError("Reaper UI values cannot contain non-finite numbers")
        return repr(value)
    if isinstance(value, (list, tuple)):
        if not value:
            return "[]"
        inner = ",\n".join(
            "    " * (depth + 1) + _format_reaper_value(item, depth + 1)
            for item in value
        )
        return "[\n" + inner + "\n" + "    " * depth + "]"
    if isinstance(value, Mapping):
        if not value:
            return "{}"
        rows = []
        for key, item in value.items():
            if not isinstance(key, str):
                raise UIBuilderError("Reaper UI map keys must be text")
            key_source = key if _KEY_PATTERN.fullmatch(key) else json.dumps(key, ensure_ascii=False)
            rows.append(
                "    " * (depth + 1)
                + key_source + ": " + _format_reaper_value(item, depth + 1)
            )
        return "{\n" + ",\n".join(rows) + "\n" + "    " * depth + "}"
    raise UIBuilderError(f"cannot serialize UI value of type {type(value).__name__}")


def serialize_ui_declaration(design: UIDesign) -> str:
    return "make ui := " + _format_reaper_value(design_to_value(design)) 


def _node_to_value(node: Node, depth: int = 0) -> Any:
    if depth > MAX_UI_DEPTH + 8:
        raise UIBuilderError("parsed UI declaration exceeds the nesting limit")
    children = node.children or []
    if node.kind == "literal":
        return node.value
    if node.kind == "unary":
        if node.value not in {"-", "MINUS"} or len(children) != 1:
            raise UIBuilderError("only negative numeric unary values are supported in UI literals")
        operand = _node_to_value(children[0], depth + 1)
        if isinstance(operand, bool) or not isinstance(operand, (int, float)):
            raise UIBuilderError("negative UI literal values must be numeric")
        return -operand
    if node.kind == "list":
        return [_node_to_value(child, depth + 1) for child in children]
    if node.kind == "map":
        if len(children) % 2:
            raise UIBuilderError("Reaper UI map has an incomplete key/value pair")
        result: dict[str, Any] = {}
        for offset in range(0, len(children), 2):
            key_node = children[offset]
            if key_node.kind != "literal" or not isinstance(key_node.value, str):
                raise UIBuilderError("UI maps require literal text keys")
            key = key_node.value
            if key in result:
                raise UIBuilderError(f"duplicate UI map key: {key!r}")
            result[key] = _node_to_value(children[offset + 1], depth + 1)
        return result
    raise UIBuilderError(
        f"UI declarations must use literal maps, lists and scalar values; found {node.kind!r}"
    )


def _mapping_to_component(value: Any) -> UIComponent:
    if not isinstance(value, Mapping):
        raise UIBuilderError("component descriptor must be a Reaper map")
    expected = {"type", "id", "props", "children"}
    if set(value) != expected:
        raise UIBuilderError(
            "component descriptor must contain exactly: type, id, props, children"
        )
    props = value["props"]
    children = value["children"]
    if not isinstance(props, Mapping) or not isinstance(children, list):
        raise UIBuilderError("component props must be a map and children must be a list")
    if not isinstance(value["type"], str) or not isinstance(value["id"], str):
        raise UIBuilderError("component type and id must be text")
    return UIComponent(
        value["type"], value["id"], dict(props),
        tuple(_mapping_to_component(child) for child in children),
    )


def _value_to_design(value: Any) -> UIDesign:
    if not isinstance(value, Mapping):
        raise UIBuilderError("make ui must contain a Reaper map")
    if value.get("schema") != UI_SCHEMA:
        raise UIBuilderError(f"unsupported UI schema: {value.get('schema')!r}")
    version = value.get("version")
    if type(version) is not int or version != UI_VERSION:
        raise UIBuilderError(f"unsupported UI version: {version!r}")
    name = value.get("name")
    if not isinstance(name, str):
        raise UIBuilderError("screen name must be text")
    design = UIDesign(name, _mapping_to_component(value.get("root")), version)
    validate_design(design)
    return design


def _ui_declarations(tree: Node) -> list[Node]:
    declarations = []
    for statement in tree.children or []:
        if statement.kind != "declare" or not isinstance(statement.value, tuple):
            continue
        if len(statement.value) != 3:
            raise UIBuilderError("malformed Reaper declaration in UI source")
        name, mutable, declared_type = statement.value
        if name != "ui":
            continue
        if mutable:
            raise UIBuilderError("the UI design must use 'make ui', not 'vary ui'")
        if declared_type is not None:
            raise UIBuilderError("the UI design must not use a host-specific declared type")
        declarations.append(statement)
    return declarations


def load_design_from_source(source: str, filename: str = "<memory>") -> UIDesign:
    """Load the canonical UI map from a .rpr program, or return a starter design."""
    try:
        tree = parse(source, filename)
    except Exception as error:
        raise UIBuilderError(f"Reaper source could not be parsed: {error}") from error
    declarations = _ui_declarations(tree)
    if not declarations:
        return default_design()
    if len(declarations) != 1:
        raise UIBuilderError("source contains more than one top-level 'make ui' declaration")
    statement = declarations[0]
    if not statement.children:
        raise UIBuilderError("'make ui' has no initializer")
    return _value_to_design(_node_to_value(statement.children[0]))


def upsert_ui_source(source: str, design: UIDesign, filename: str = "<memory>") -> str:
    """Update one AST-owned UI declaration, preserving all other Reaper source."""
    declaration = serialize_ui_declaration(design)
    try:
        tree = parse(source, filename)
    except Exception as error:
        raise UIBuilderError(f"Reaper source could not be parsed: {error}") from error
    matches = _ui_declarations(tree)
    if len(matches) > 1:
        raise UIBuilderError("source contains more than one top-level 'make ui' declaration")
    if not matches:
        separator = "\n" if source.endswith("\n") else "\n\n" if source else ""
        return source + separator + declaration + "\n"
    statement = matches[0]
    if statement.token.span is None or statement.end_token is None or statement.end_token.span is None:
        raise UIBuilderError("parser did not provide a complete source range for 'make ui'")
    start = statement.token.span.start
    end = statement.end_token.span.end
    return source[:start] + declaration + source[end:]


def _find_node(node: UIComponent, component_id: str) -> UIComponent | None:
    if node.id == component_id:
        return node
    for child in node.children:
        found = _find_node(child, component_id)
        if found is not None:
            return found
    return None


def _find_parent(
    node: UIComponent, component_id: str
) -> tuple[UIComponent | None, int]:
    for index, child in enumerate(node.children):
        if child.id == component_id:
            return node, index
        parent, child_index = _find_parent(child, component_id)
        if parent is not None:
            return parent, child_index
    return None, -1


def _replace_node(node: UIComponent, component_id: str, replacement: UIComponent) -> UIComponent:
    if node.id == component_id:
        return replacement
    children = tuple(
        _replace_node(child, component_id, replacement) for child in node.children
    )
    return replace(node, children=children) if children != node.children else node


def _delete_node(node: UIComponent, component_id: str) -> UIComponent:
    children = tuple(
        child for child in node.children if child.id != component_id
    )
    children = tuple(
        _delete_node(child, component_id) for child in children
    )
    return replace(node, children=children) if children != node.children else node


def _move_sibling(node: UIComponent, component_id: str, delta: int) -> UIComponent:
    parent, index = _find_parent(node, component_id)
    if parent is None:
        return node
    target = index + delta
    if target < 0 or target >= len(parent.children):
        return node

    def move(current: UIComponent) -> UIComponent:
        if current.id == parent.id:
            items = list(current.children)
            items[index], items[target] = items[target], items[index]
            return replace(current, children=tuple(items))
        children = tuple(move(child) for child in current.children)
        return replace(current, children=children) if children != current.children else current

    return move(node)


class ReaperUIBuilder(tk.Frame):
    """Live visual projection of a literal Reaper UI declaration."""

    def __init__(
        self,
        master: tk.Misc,
        source_provider: Callable[[], str],
        source_setter: Callable[[str], None],
        source_name_provider: Callable[[], str],
        *,
        host: tk.Misc | None = None,
    ) -> None:
        super().__init__(master)
        apply_studio_surface(self)
        self.source_provider = source_provider
        self.source_setter = source_setter
        self.source_name_provider = source_name_provider
        self.design = load_design_from_source(source_provider(), source_name_provider())
        self.selected_id = self.design.root.id
        self.viewport_width = tk.IntVar(value=1280)
        self.node_type = tk.StringVar(value="text")
        self.id_var = tk.StringVar()
        self.text_var = tk.StringVar()
        self.gap_var = tk.StringVar(value="8")
        self.padding_var = tk.StringVar(value="12")
        self.style_var = tk.StringVar(value="default")
        self.placeholder_var = tk.StringVar()
        self.minimum_var = tk.StringVar(value="0")
        self.maximum_var = tk.StringVar(value="100")
        self.value_var = tk.StringVar(value="50")
        self.size_var = tk.StringVar(value="body")
        self.checked_var = tk.BooleanVar(value=False)
        self.disabled_var = tk.BooleanVar(value=False)
        self.status_var = tk.StringVar(value="AST-backed design · изменения синхронизируются с редактором")
        self.title("Clo Reaper Studio // UI Builder")
        fit_studio_window(self, preferred_width=1440, preferred_height=900,
                          min_width=960, min_height=580, aspect_ratio=16 / 9)
        self.transient(master)
        self._build()
        self._refresh_tree()
        self._refresh_inspector()
        self._draw_preview()
        self.bind("<Escape>", lambda _event: self.host.show_ide())

    def _build(self) -> None:
        root = ttk.Frame(self, padding=12)
        root.pack(fill="both", expand=True)

        header = ttk.Frame(root)
        header.pack(fill="x", pady=(0, 10))
        ttk.Label(header, text="CLO REAPER STUDIO · UI BUILDER", style="PaneTitle.TLabel").pack(side="left")
        ttk.Label(header, text="AST / SOURCE SYNC", style="Muted.TLabel").pack(side="left", padx=14)
        ttk.Label(header, text="Viewport").pack(side="right", padx=(8, 4))
        viewport = ttk.Combobox(
            header, state="readonly", width=18,
            values=("Desktop · 1280 px", "Tablet · 768 px", "Mobile · 375 px"),
        )
        viewport.current(0)
        viewport.pack(side="right")
        viewport.bind("<<ComboboxSelected>>", self._on_viewport)

        panes = ttk.Panedwindow(root, orient="horizontal")
        panes.pack(fill="both", expand=True)
        left = ttk.Frame(panes, width=245, padding=(0, 0, 8, 0))
        center = ttk.Frame(panes, padding=(6, 0, 6, 0))
        right = ttk.Frame(panes, width=270, padding=(8, 0, 0, 0))
        panes.add(left, weight=1)
        panes.add(center, weight=4)
        panes.add(right, weight=1)

        ttk.Label(left, text="КОМПОНЕНТЫ / СЛОИ", style="PaneTitle.TLabel").pack(anchor="w", pady=(0, 6))
        self.component_box = ttk.Combobox(
            left, textvariable=self.node_type, state="readonly", values=COMPONENT_TYPES
        )
        self.component_box.pack(fill="x", pady=(0, 6))
        ttk.Button(left, text="＋ Добавить дочерний", command=self._add_component).pack(fill="x")
        ttk.Button(
            left,
            text="Открыть галерею шаблонов",
            command=self._open_workbench_gallery,
        ).pack(fill="x", pady=(6, 0))
        self.tree = ttk.Treeview(left, show="tree", selectmode="browse", height=18)
        self.tree.pack(fill="both", expand=True, pady=8)
        self.tree.bind("<<TreeviewSelect>>", self._on_tree_select)
        actions = ttk.Frame(left)
        actions.pack(fill="x")
        ttk.Button(actions, text="↑", width=4, command=lambda: self._move(-1)).pack(side="left")
        ttk.Button(actions, text="↓", width=4, command=lambda: self._move(1)).pack(side="left", padx=3)
        ttk.Button(actions, text="Удалить", command=self._delete_component).pack(side="right")
        ttk.Button(left, text="Синхронизировать из редактора", command=self._reload_source).pack(fill="x", pady=(6, 0))

        preview_header = ttk.Frame(center)
        preview_header.pack(fill="x")
        ttk.Label(preview_header, text="ЖИВОЙ ПРЕДПРОСМОТР", style="PaneTitle.TLabel").pack(side="left")
        ttk.Label(preview_header, text="белый · кобальт · нейтральный", style="Muted.TLabel").pack(side="right")
        canvas_frame = ttk.Frame(center)
        canvas_frame.pack(fill="both", expand=True, pady=(6, 0))
        self.canvas = tk.Canvas(
            canvas_frame, background=self._studio_palette["bg"], highlightthickness=1,
            highlightbackground=self._studio_palette["border_strong"], width=650, height=600,
        )
        scrollbar = ttk.Scrollbar(canvas_frame, orient="vertical", command=self.canvas.yview)
        self.canvas.configure(yscrollcommand=scrollbar.set)
        self.canvas.pack(side="left", fill="both", expand=True)
        scrollbar.pack(side="right", fill="y")
        self.canvas.bind("<Configure>", lambda _event: self._draw_preview())

        ttk.Label(right, text="ИНСПЕКТОР СВОЙСТВ", style="PaneTitle.TLabel").pack(anchor="w", pady=(0, 8))
        self._field(right, "Component ID", self.id_var)
        self._field(right, "Текст / подпись", self.text_var)
        self._field(right, "Placeholder", self.placeholder_var)
        self._field(right, "Gap", self.gap_var)
        self._field(right, "Padding", self.padding_var)
        self._field(right, "Minimum", self.minimum_var)
        self._field(right, "Maximum", self.maximum_var)
        self._field(right, "Value / Size", self.value_var)
        ttk.Checkbutton(right, text="Checked", variable=self.checked_var).pack(anchor="w", pady=(4, 0))
        ttk.Checkbutton(right, text="Disabled", variable=self.disabled_var).pack(anchor="w", pady=(2, 0))
        ttk.Label(right, text="Размер / вариант / тон").pack(anchor="w", pady=(8, 2))
        self.style_box = ttk.Combobox(
            right, textvariable=self.style_var, state="readonly",
            values=("default", "muted", "accent", "surface", "raised",
                    "primary", "secondary", "ghost", "destructive"),
        )
        self.style_box.pack(fill="x")
        ttk.Label(right, text="Text size").pack(anchor="w", pady=(8, 2))
        self.size_box = ttk.Combobox(
            right, textvariable=self.size_var, state="readonly",
            values=("small", "body", "title"),
        )
        self.size_box.pack(fill="x")
        ttk.Button(right, text="Применить свойства", command=self._apply_properties).pack(fill="x", pady=(10, 12))
        ttk.Separator(right).pack(fill="x", pady=8)
        ttk.Label(
            right,
            text="Код хранится в обычном .rpr: make ui := { ... }. Парсер Reaper остаётся единственным источником синтаксиса. Сохраните файл в основном редакторе (Ctrl+S).",
            wraplength=245, justify="left",
        ).pack(anchor="w")
        footer = ttk.Frame(root)
        footer.pack(fill="x", pady=(8, 0))
        ttk.Label(footer, textvariable=self.status_var, style="Muted.TLabel").pack(anchor="w")

    def _open_workbench_gallery(self) -> None:
        from .ui_workbench_catalog import UIWorkbenchCatalogError, load_workbench_catalog

        try:
            templates = load_workbench_catalog()
        except (UIWorkbenchCatalogError, OSError) as error:
            messagebox.showerror("UI Builder · Gallery", str(error), parent=self)
            return

        dialog = tk.Toplevel(self)
        dialog.title("Clo Reaper Studio · UI Workbench Gallery")
        dialog.geometry("660x560")
        dialog.minsize(560, 440)
        dialog.transient(self)

        body = ttk.Frame(dialog, padding=14)
        body.pack(fill="both", expand=True)
        ttk.Label(body, text="15 CANONICAL REAPER WORKBENCHES", style="PaneTitle.TLabel").pack(anchor="w")
        ttk.Label(
            body,
            text="Choose a starting layout. The current source file is preserved outside its make ui declaration.",
            style="Muted.TLabel",
            wraplength=610,
        ).pack(anchor="w", pady=(4, 12))

        content = ttk.Frame(body)
        content.pack(fill="both", expand=True)
        listbox = tk.Listbox(content, width=34, height=18, exportselection=False)
        listbox.pack(side="left", fill="y")
        scrollbar = ttk.Scrollbar(content, orient="vertical", command=listbox.yview)
        scrollbar.pack(side="left", fill="y")
        listbox.configure(yscrollcommand=scrollbar.set)

        details = ttk.Frame(content, padding=(14, 0, 0, 0))
        details.pack(side="left", fill="both", expand=True)
        name_var = tk.StringVar(value=templates[0].name)
        category_var = tk.StringVar(value=templates[0].category)
        description_var = tk.StringVar(value=templates[0].description)
        ttk.Label(details, textvariable=name_var, style="PaneTitle.TLabel", wraplength=330).pack(anchor="w")
        ttk.Label(details, textvariable=category_var, style="Muted.TLabel").pack(anchor="w", pady=(4, 12))
        ttk.Label(
            details,
            textvariable=description_var,
            wraplength=330,
            justify="left",
        ).pack(anchor="w")

        for template in templates:
            listbox.insert("end", f"{template.name}  ·  {template.category}")
        listbox.selection_set(0)

        def show_selection(_event: tk.Event | None = None) -> None:
            selection = listbox.curselection()
            if not selection:
                return
            template = templates[selection[0]]
            name_var.set(template.name)
            category_var.set(template.category)
            description_var.set(template.description)

        listbox.bind("<<ListboxSelect>>", show_selection)

        def apply_template() -> None:
            selection = listbox.curselection()
            if not selection:
                messagebox.showinfo("UI Builder · Gallery", "Select a workbench first.", parent=dialog)
                return
            template = templates[selection[0]]
            confirmed = messagebox.askyesno(
                "Replace current UI design?",
                f"Load {template.name}? Only the current make ui declaration will be replaced; other Reaper source is preserved. The editor buffer will become modified.",
                parent=dialog,
            )
            if not confirmed:
                return
            try:
                design = load_design_from_source(template.source, template.file)
                updated_source = upsert_ui_source(
                    self.source_provider(),
                    design,
                    self.source_name_provider(),
                )
                self.source_setter(updated_source)
            except (UIWorkbenchCatalogError, UIBuilderError, OSError, UnicodeError) as error:
                messagebox.showerror("UI Builder · Gallery", str(error), parent=dialog)
                return

            self.design = design
            self.selected_id = design.root.id
            self._refresh_tree()
            self._refresh_inspector()
            self._draw_preview()
            self.status_var.set(
                f"{template.name} loaded into the editor buffer · press Ctrl+S in Clo Reaper Studio to save"
            )
            dialog.destroy()

        footer = ttk.Frame(body)
        footer.pack(fill="x", pady=(14, 0))
        ttk.Button(footer, text="Закрыть", command=dialog.destroy).pack(side="right")
        ttk.Button(footer, text="Применить шаблон", command=apply_template).pack(side="right", padx=(0, 8))
        listbox.bind("<Double-Button-1>", lambda _event: apply_template())
        listbox.focus_set()

    @staticmethod
    def _field(parent: ttk.Frame, label: str, variable: tk.StringVar) -> None:
        ttk.Label(parent, text=label).pack(anchor="w", pady=(6, 2))
        ttk.Entry(parent, textvariable=variable).pack(fill="x")

    def _on_viewport(self, event: tk.Event | None = None) -> None:
        widget = event.widget if event is not None else None
        if isinstance(widget, ttk.Combobox):
            index = widget.current()
            self.viewport_width.set((1280, 768, 375)[max(0, min(2, index))])
        self._draw_preview()

    def _selected_node(self) -> UIComponent:
        return _find_node(self.design.root, self.selected_id) or self.design.root

    def _refresh_tree(self) -> None:
        self.tree.delete(*self.tree.get_children())

        def add(parent: str, node: UIComponent) -> None:
            self.tree.insert(parent, "end", iid=node.id, text=f"{node.type}  ·  {node.id}")
            for child in node.children:
                add(node.id, child)

        add("", self.design.root)
        if self.tree.exists(self.selected_id):
            self.tree.selection_set(self.selected_id)
            self.tree.focus(self.selected_id)
            self.tree.see(self.selected_id)

    def _on_tree_select(self, _event: tk.Event | None = None) -> None:
        selection = self.tree.selection()
        if not selection:
            return
        self.selected_id = selection[0]
        self._refresh_inspector()
        self._draw_preview()

    def _refresh_inspector(self) -> None:
        node = self._selected_node()
        self.id_var.set(node.id)
        self.text_var.set(str(node.props.get("text", "")))
        self.gap_var.set(str(node.props.get("gap", 8)))
        self.padding_var.set(str(node.props.get("padding", 12)))
        self.placeholder_var.set(str(node.props.get("placeholder", "")))
        self.minimum_var.set(str(node.props.get("minimum", 0)))
        self.maximum_var.set(str(node.props.get("maximum", 100)))
        self.value_var.set(str(node.props.get("value", node.props.get("size", 16))))
        self.size_var.set(str(node.props.get("size", "body")))
        self.checked_var.set(bool(node.props.get("checked", False)))
        self.disabled_var.set(bool(node.props.get("disabled", False)))
        style = node.props.get("variant", node.props.get("tone", node.props.get("size", "default")))
        self.style_var.set(str(style))

    @staticmethod
    def _parse_number(value: str) -> int | float:
        text = value.strip()
        try:
            return int(text)
        except ValueError:
            number = float(text)
            if not math.isfinite(number):
                raise ValueError("number must be finite")
            return number

    def _apply_properties(self) -> None:
        node = self._selected_node()
        props = dict(node.props)
        new_id = self.id_var.get().strip()
        if node.type in {"text", "button", "input", "checkbox", "slider"}:
            props["text"] = self.text_var.get()
        if node.type in CONTAINER_TYPES:
            try:
                props["gap"] = int(self.gap_var.get())
                props["padding"] = int(self.padding_var.get())
            except ValueError:
                messagebox.showerror("UI Builder", "Gap и Padding должны быть целыми числами.", parent=self)
                return
            tone = self.style_var.get()
            props["tone"] = tone if tone in _TONES else "surface"
        elif node.type == "text":
            props["size"] = self.size_var.get()
            props["tone"] = self.style_var.get() if self.style_var.get() in _TONES else "default"
        elif node.type == "button":
            props["variant"] = self.style_var.get() if self.style_var.get() in _BUTTON_VARIANTS else "primary"
            props["disabled"] = self.disabled_var.get()
        elif node.type == "input":
            props["placeholder"] = self.placeholder_var.get()
            props["disabled"] = self.disabled_var.get()
        elif node.type == "checkbox":
            props["checked"] = self.checked_var.get()
        elif node.type == "slider":
            try:
                props["minimum"] = self._parse_number(self.minimum_var.get())
                props["maximum"] = self._parse_number(self.maximum_var.get())
                props["value"] = self._parse_number(self.value_var.get())
            except ValueError:
                messagebox.showerror("UI Builder", "Minimum, Maximum и Value должны быть числами.", parent=self)
                return
        elif node.type == "spacer":
            try:
                props["size"] = int(self.value_var.get())
            except ValueError:
                messagebox.showerror("UI Builder", "Размер Spacer должен быть целым числом.", parent=self)
                return
        try:
            candidate = replace(node, id=new_id, props=props)
            updated = UIDesign(self.design.name, _replace_node(self.design.root, node.id, candidate))
            validate_design(updated)
        except UIBuilderError as error:
            messagebox.showerror("UI Builder", str(error), parent=self)
            return
        self.design = updated
        self.selected_id = new_id
        self._refresh_tree()
        self._refresh_inspector()
        self._commit()

    def _default_component(self, component_type: str, component_id: str) -> UIComponent:
        defaults: dict[str, dict[str, Any]] = {
            "column": {"gap": 10, "padding": 12, "tone": "surface"},
            "row": {"gap": 8, "padding": 8, "tone": "surface"},
            "card": {"gap": 8, "padding": 14, "tone": "raised"},
            "text": {"text": "Text", "size": "body"},
            "button": {"text": "Button", "variant": "primary"},
            "input": {"text": "Enter value", "placeholder": "Enter value"},
            "checkbox": {"text": "Enable option", "checked": False},
            "slider": {"text": "Amount", "minimum": 0, "maximum": 100, "value": 50},
            "spacer": {"size": 16},
        }
        return UIComponent(component_type, component_id, defaults[component_type], ())

    def _add_component(self) -> None:
        selected = self._selected_node()
        parent = selected if selected.type in CONTAINER_TYPES else _find_parent(self.design.root, selected.id)[0]
        if parent is None:
            parent = self.design.root
        component_type = self.node_type.get()
        existing: set[str] = set()

        def collect(node: UIComponent) -> None:
            existing.add(node.id.casefold())
            for child in node.children:
                collect(child)
        collect(self.design.root)
        base = component_type
        suffix = 1
        component_id = f"{base}_{suffix}"
        while component_id.casefold() in existing:
            suffix += 1
            component_id = f"{base}_{suffix}"
        component = self._default_component(component_type, component_id)

        def append_child(node: UIComponent) -> UIComponent:
            if node.id == parent.id:
                return replace(node, children=(*node.children, component))
            children = tuple(append_child(child) for child in node.children)
            return replace(node, children=children) if children != node.children else node

        self.design = replace(self.design, root=append_child(self.design.root))
        self.selected_id = component_id
        self._refresh_tree()
        self._refresh_inspector()
        self._commit()

    def _delete_component(self) -> None:
        if self.selected_id == self.design.root.id:
            messagebox.showinfo("UI Builder", "Корневой контейнер нельзя удалить.", parent=self)
            return
        parent, _index = _find_parent(self.design.root, self.selected_id)
        if parent is None:
            return
        self.design = replace(self.design, root=_delete_node(self.design.root, self.selected_id))
        self.selected_id = parent.id
        self._refresh_tree()
        self._refresh_inspector()
        self._commit()

    def _move(self, delta: int) -> None:
        updated = _move_sibling(self.design.root, self.selected_id, delta)
        if updated == self.design.root:
            return
        self.design = replace(self.design, root=updated)
        self._refresh_tree()
        self._commit()

    def _reload_source(self) -> None:
        try:
            self.design = load_design_from_source(
                self.source_provider(), self.source_name_provider()
            )
        except UIBuilderError as error:
            messagebox.showerror("UI Builder", str(error), parent=self)
            return
        self.selected_id = self.design.root.id
        self._refresh_tree()
        self._refresh_inspector()
        self._draw_preview()
        self.status_var.set("Дизайн перечитан из текущего Reaper source/AST")

    def _commit(self) -> None:
        try:
            validate_design(self.design)
            source = upsert_ui_source(
                self.source_provider(), self.design, self.source_name_provider()
            )
            self.source_setter(source)
        except UIBuilderError as error:
            messagebox.showerror("UI Builder", str(error), parent=self)
            return
        self._draw_preview()
        self.status_var.set("Синхронизировано с .rpr · Ctrl+S в основном редакторе сохраняет файл")

    def _measure(self, node: UIComponent, width: float, scale: float) -> float:
        if node.type == "spacer":
            return max(2.0, float(node.props.get("size", 16)) * scale)
        if node.type not in CONTAINER_TYPES:
            return 48.0 * scale if node.type != "slider" else 64.0 * scale
        padding = float(node.props.get("padding", 12)) * scale
        gap = float(node.props.get("gap", 8)) * scale
        inner_width = max(1.0, width - 2 * padding)
        if not node.children:
            return 46.0 * scale + 2 * padding
        if node.type == "row":
            count = len(node.children)
            child_width = max(1.0, (inner_width - gap * (count - 1)) / count)
            content_height = max(self._measure(child, child_width, scale) for child in node.children)
        else:
            content_height = sum(self._measure(child, inner_width, scale) for child in node.children)
            content_height += gap * (len(node.children) - 1)
        return min(1800.0, content_height + 2 * padding + 24.0 * scale)

    def _draw_preview(self) -> None:
        if not hasattr(self, "canvas") or not self.canvas.winfo_exists():
            return
        canvas = self.canvas
        canvas.delete("all")
        palette = self._studio_palette
        logical_width = self.viewport_width.get()
        canvas_width = max(360, canvas.winfo_width())
        scale = min(0.92, max(0.24, (canvas_width - 54) / logical_width))
        device_width = logical_width * scale
        x0 = max(18.0, (canvas_width - device_width) / 2)
        y0 = 18.0
        device_height = 820.0 * scale
        canvas.create_text(
            x0, 8, anchor="sw", text=f"PREVIEW · {logical_width} px",
            fill=palette["muted"], font=studio_font(self, "ui", 9, "bold"),
        )
        canvas.create_rectangle(
            x0 - 8, y0, x0 + device_width + 8, y0 + device_height,
            fill=palette["surface"], outline=palette["border_strong"], width=1,
        )
        content_x = x0 + 8 + 12 * scale
        content_y = y0 + 14 * scale
        content_width = device_width - 40 * scale
        self._draw_component(self.design.root, content_x, content_y, content_width, scale)
        used_height = max(device_height + y0 + 20, self._measure(self.design.root, content_width, scale) + y0 + 30)
        canvas.configure(scrollregion=(0, 0, canvas_width, used_height))

    def _draw_component(self, node: UIComponent, x: float, y: float, width: float, scale: float) -> float:
        height = self._measure(node, width, scale)
        selected = node.id == self.selected_id
        is_container = node.type in CONTAINER_TYPES
        palette = self._studio_palette
        fill = {
            "default": palette["surface"],
            "muted": palette["bg"],
            "accent": palette["brand_secondary"],
            "surface": palette["surface"],
            "raised": palette["elevated"],
        }.get(str(node.props.get("tone", "surface")), palette["surface"])
        if node.type == "card":
            fill = palette["surface"]
        outline = palette["focus"] if selected else palette["border_strong"]
        canvas = self.canvas

        if is_container:
            canvas.create_rectangle(
                x, y, x + width, y + height,
                fill=fill, outline=outline, width=2 if selected else 1,
                tags=(f"component:{node.id}",),
            )
            canvas.create_text(
                x + 8 * scale, y + 7 * scale, anchor="nw",
                text=f"{node.type.upper()} · {node.id}",
                fill=palette["muted"], font=studio_font(self, "ui", max(7, int(9 * scale)), "bold"),
                tags=(f"component:{node.id}",),
            )
            padding = float(node.props.get("padding", 12)) * scale
            gap = float(node.props.get("gap", 8)) * scale
            child_y = y + padding + 16 * scale
            child_x = x + padding
            child_width = max(1.0, width - 2 * padding)
            if node.type == "row" and node.children:
                child_width = max(1.0, (child_width - gap * (len(node.children) - 1)) / len(node.children))
                for child in node.children:
                    child_height = self._draw_component(child, child_x, child_y, child_width, scale)
                    child_x += child_width + gap
                self.canvas.tag_bind(f"component:{node.id}", "<Button-1>", lambda _e, item=node.id: self._select_canvas(item))
                return height
            for child in node.children:
                child_height = self._draw_component(child, child_x, child_y, child_width, scale)
                child_y += child_height + gap
        else:
            if node.type == "button":
                variant = node.props.get("variant", "primary")
                if variant == "primary":
                    fill, foreground = palette["brand"], palette["on_brand"]
                elif variant == "destructive":
                    fill, foreground = palette["surface"], palette["error"]
                elif variant == "ghost":
                    fill, foreground = palette["bg"], palette["brand"]
                else:
                    fill, foreground = palette["elevated"], palette["fg"]
            elif node.type == "text":
                fill = palette["surface"]
                foreground = palette["brand"] if node.props.get("tone") == "accent" else palette["fg"]
            elif node.type == "spacer":
                fill = palette["bg"]
                foreground = palette["muted"]
            else:
                fill = palette["elevated"]
                foreground = palette["fg"]
            canvas.create_rectangle(
                x, y, x + width, y + height,
                fill=fill, outline=outline, width=2 if selected else 1,
                tags=(f"component:{node.id}",),
            )
            label = str(node.props.get("text", node.id))
            if node.type == "input":
                label = str(node.props.get("placeholder", label))
            if node.type == "checkbox":
                checked = "☑" if node.props.get("checked", False) else "☐"
                label = f"{checked}  {label}"
            if node.type == "slider":
                label = f"{label}  ·  {node.props.get('value', 50)}"
            if node.type == "spacer":
                label = "SPACER"
            anchor = "center" if node.type == "button" else "w"
            text_x = x + width / 2 if anchor == "center" else x + 10 * scale
            canvas.create_text(
                text_x, y + height / 2, anchor="center" if anchor == "center" else "w",
                text=label, fill=foreground,
                font=studio_font(self, "ui", max(8, int((13 if node.type == "text" else 11) * scale))),
                width=max(20, width - 20 * scale),
                tags=(f"component:{node.id}",),
            )
            if node.type == "slider":
                track_y = y + height - 12 * scale
                canvas.create_line(x + 12 * scale, track_y, x + width - 12 * scale, track_y, fill=palette["border_strong"], width=2)
                value = float(node.props.get("value", 50))
                low = float(node.props.get("minimum", 0))
                high = float(node.props.get("maximum", 100))
                point_x = x + 12 * scale + (width - 24 * scale) * ((value - low) / (high - low))
                canvas.create_oval(point_x - 4 * scale, track_y - 4 * scale, point_x + 4 * scale, track_y + 4 * scale, fill=palette["brand"], outline="")
        self.canvas.tag_bind(f"component:{node.id}", "<Button-1>", lambda _e, item=node.id: self._select_canvas(item))
        return height

    def _select_canvas(self, component_id: str) -> None:
        if not self.tree.exists(component_id):
            return
        self.tree.selection_set(component_id)
        self.tree.focus(component_id)
        self.selected_id = component_id
        self._refresh_inspector()
        self._draw_preview()
