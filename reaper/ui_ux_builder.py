"""Visual UI/UX builder desktop host for Reaper's .rpr semantic engine.

The Reaper domain owns document validity, component identity, layout policy,
accessibility checks and source validation. This module is only the Tk host:
it paints the canvas and forwards edits to the Reaper reference runtime.
"""
from __future__ import annotations

from copy import deepcopy
import json
import math
import os
from pathlib import Path
import re
import tempfile
import tkinter as tk
from tkinter import filedialog, messagebox, ttk
from tkinter.scrolledtext import ScrolledText
from typing import Any

from reaper import Interpreter
from .ui_theme import apply_studio_surface, fit_studio_window, studio_font

PACKAGE_DIR = Path(__file__).resolve().with_name("ui_ux_builder")
DOMAIN_PATH = PACKAGE_DIR / "domain.rpr"
REGISTRY_PATH = PACKAGE_DIR / "registry.rpr"
PROJECT_SCHEMA = "reaper.uiux.project.v1"
GRID_SIZE = 8
MAX_HISTORY = 64

def snap_to_grid(value: float, grid_size: int = GRID_SIZE) -> int:
    """Round a logical-pixel coordinate to the nearest grid intersection."""
    if isinstance(value, bool) or not isinstance(value, (int, float)) or not math.isfinite(float(value)):
        raise ValueError("coordinate must be a finite number")
    if isinstance(grid_size, bool) or not isinstance(grid_size, int) or not 1 <= grid_size <= 256:
        raise ValueError("grid size must be an integer between 1 and 256")
    return int(round(float(value) / grid_size) * grid_size)


def resize_node_geometry(
    node: dict[str, Any],
    delta_x: float,
    delta_y: float,
    *,
    snap: bool = True,
    grid_size: int = GRID_SIZE,
) -> tuple[int, int]:
    """Return safe component dimensions after a drag-resize gesture."""
    if not isinstance(node, dict):
        raise TypeError("node must be a component dictionary")
    width, height = node.get("width"), node.get("height")
    if any(isinstance(value, bool) or not isinstance(value, int) for value in (width, height)):
        raise ValueError("component dimensions must be integers")
    if any(
        isinstance(value, bool) or not isinstance(value, (int, float)) or not math.isfinite(float(value))
        for value in (delta_x, delta_y)
    ):
        raise ValueError("resize delta must contain finite numbers")
    if type(snap) is not bool:
        raise ValueError("snap must be boolean")

    component_type = node.get("type")
    minimums = {
        "button": (48, 48), "input": (48, 48),
        "toggle": (48, 48), "slider": (48, 48),
        "badge": (32, 24), "divider": (24, 2),
    }
    minimum_width, minimum_height = minimums.get(component_type, (24, 16))

    def resolve(value: float, minimum: int) -> int:
        bounded = max(minimum, min(8192, value))
        rounded = snap_to_grid(bounded, grid_size) if snap else int(round(bounded))
        return max(minimum, min(8192, rounded))

    return resolve(width + float(delta_x), minimum_width), resolve(height + float(delta_y), minimum_height)

COMPONENTS: tuple[tuple[str, str, int, int], ...] = (
    ("container", "Container", 480, 280),
    ("card", "Card", 320, 180),
    ("text", "Text", 240, 48),
    ("button", "Button", 144, 44),
    ("input", "Input", 260, 44),
    ("toggle", "Toggle", 64, 44),
    ("slider", "Slider", 240, 44),
    ("badge", "Badge", 96, 32),
    ("divider", "Divider", 240, 2),
    ("table", "Data table", 420, 220),
    ("chart", "Chart", 420, 240),
    ("image", "Image", 320, 200),
)

PALETTES: dict[str, dict[str, str]] = {
    "dark": {
        "canvas": "#10151D", "surface": "#1B2430", "elevated": "#263242",
        "text": "#F3F6FA", "muted": "#9BA9B8", "accent": "#F3C969",
        "border": "#354355", "danger": "#E77B78", "on_accent": "#17202A",
    },
    "light": {
        "canvas": "#F2F5FA", "surface": "#FFFFFF", "elevated": "#F7F9FD",
        "text": "#17243A", "muted": "#5F6F85", "accent": "#175FE8",
        "border": "#7C94B4", "danger": "#B42318", "on_accent": "#FFFFFF",
    },
    "mora": {
        "canvas": "#050505", "surface": "#111111", "elevated": "#1B1B1B",
        "text": "#FFFFFF", "muted": "#B6B6B6", "accent": "#FFE600",
        "border": "#3A3A3A", "danger": "#FF7777", "on_accent": "#090909",
    },
}


def _rpr_literal(value: Any) -> str:
    """Serialize the bounded JSON-compatible values accepted by the Reaper UI schema."""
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
            raise ValueError("UI project values must be finite numbers")
        return repr(value)
    if isinstance(value, (list, tuple)):
        return "[" + ", ".join(_rpr_literal(item) for item in value) + "]"
    raise TypeError(f"Unsupported Reaper UI value: {type(value).__name__}")


def _wire_document(document: dict[str, Any]) -> list[Any]:
    nodes: list[list[Any]] = []
    for node in document["nodes"]:
        properties = [[key, value] for key, value in sorted(node.get("properties", {}).items())]
        binding = node.get("binding")
        binding_value = None if binding is None else [binding["path"], binding["mode"]]
        nodes.append([
            node["id"], node.get("parent", "root" if node["id"] != "root" else ""),
            node["type"], node["label"], node["x"], node["y"],
            node["width"], node["height"], properties, binding_value,
            bool(node.get("enabled", True)),
        ])
    tokens = [[key, value] for key, value in sorted(document["tokens"].items())]
    return [
        PROJECT_SCHEMA, document["id"], document["title"],
        document["width"], document["height"], document["revision"],
        nodes, tokens, document["theme"],
    ]


def _default_document(project_id: str = "interface.main", title: str = "Untitled interface") -> dict[str, Any]:
    document = {
        "schema": PROJECT_SCHEMA,
        "version": 1,
        "id": project_id,
        "title": title,
        "width": 1280,
        "height": 800,
        "revision": 1,
        "theme": "light",
        "tokens": dict(PALETTES["light"]),
        "nodes": [
            {
                "id": "root", "parent": "", "type": "canvas", "label": title,
                "x": 0, "y": 0, "width": 1280, "height": 800,
                "properties": {}, "binding": None, "enabled": True,
            }
        ],
    }
    return document


def _read_module_catalog() -> list[tuple[str, str, str, str]]:
    """Read the simple literal registry rows for display; Reaper validates the registry."""
    rows: list[tuple[str, str, str, str]] = []
    try:
        source = REGISTRY_PATH.read_text(encoding="utf-8")
    except OSError:
        return rows
    for line in source.splitlines():
        stripped = line.strip()
        if not stripped.startswith('["Reaper'):
            continue
        try:
            row = json.loads(stripped.rstrip(","))
        except (json.JSONDecodeError, TypeError):
            continue
        if isinstance(row, list) and len(row) == 4 and all(isinstance(item, str) for item in row):
            rows.append((row[0], row[1], row[2], row[3]))
    return rows


def _validate_with_reaper(document: dict[str, Any]) -> tuple[bool, str]:
    """Ask Reaper to validate the project, module registry and layout/a11y reports."""
    output: list[str] = []
    try:
        source_file = PACKAGE_DIR / "__uiux_builder_host_check__.rpr"
        wire = _rpr_literal(_wire_document(document))
        width = int(document["width"])
        height = int(document["height"])
        source = (
            'import "domain.rpr" as builder\n'
            'assert(builder["uiux_builder_contract_valid"](), "UI/UX module registry rejected")\n'
            f"make project := {wire}\n"
            'assert(builder["uiux_document_valid"](project), "invalid UI/UX project")\n'
            f'make layout := builder["uiux_layout_plan"](project, {width}, {height}, 1, {GRID_SIZE})\n'
            'assert(layout[0] == "OK", "layout plan failed")\n'
            'make accessibility := builder["uiux_accessibility_lint"](project)\n'
            'assert(accessibility[0] == "OK", "accessibility analysis failed")\n'
            'emit "UIUX_REAPER_VALID"\n'
            'emit "UIUX_LAYOUT:" ++ layout[1][0]\n'
            'emit "UIUX_A11Y_ISSUES:" ++ text(accessibility[1][0])\n'
        )
        Interpreter(output=output.append, max_steps=500_000, max_collection_items=50_000).run(
            source, str(source_file)
        )
    except Exception as error:  # Reaper and serialization diagnostics are surfaced in the inspector.
        return False, str(error) or error.__class__.__name__
    return True, "\n".join(output)

def _domain_import_for(target_path: Path) -> str:
    relative = os.path.relpath(DOMAIN_PATH, target_path.parent)
    relative = relative.replace("\\", "/")
    if not relative.startswith("."):
        relative = "./" + relative
    return relative


def _generate_reaper_source(document: dict[str, Any], target_path: Path) -> str:
    wire = _rpr_literal(_wire_document(document))
    import_path = json.dumps(_domain_import_for(target_path), ensure_ascii=False)
    width = int(document["width"])
    height = int(document["height"])
    return (
        "# Generated by Reaper UI/UX Builder. Edit the project in the visual builder,\n"
        "# or keep this .rpr file as a checked declarative UI project.\n"
        f"import {import_path} as builder\n"
        'assert(builder["uiux_builder_contract_valid"](), "UI/UX module registry rejected")\n'
        f"make ui_project := {wire}\n"
        'assert(builder["uiux_document_valid"](ui_project), "UI project schema rejected")\n'
        f'make layout_plan := builder["uiux_layout_plan"](ui_project, {width}, {height}, 1, {GRID_SIZE})\n'
        'assert(layout_plan[0] == "OK", "UI layout plan rejected")\n'
        'make a11y_report := builder["uiux_accessibility_lint"](ui_project)\n'
        'assert(a11y_report[0] == "OK", "UI accessibility report unavailable")\n'
        'emit "REAPER_UIUX_BUILD_OK"\n'
        'emit "project = " ++ ui_project[2]\n'
        'emit "components = " ++ text(size(ui_project[6]) - 1)\n'
        'emit "responsive = " ++ layout_plan[1][0]\n'
        'emit "accessibility_issues = " ++ text(a11y_report[1][0])\n'
    )


class UIUXBuilderWindow(tk.Frame):
    """Canvas, component tree and inspector backed by the Reaper UI/UX domain."""

    def __init__(self, master: tk.Misc, *, host: tk.Misc | None = None) -> None:
        super().__init__(master)
        apply_studio_surface(self)
        self.master = master
        self.document = _default_document()
        self._saved_document = copy.deepcopy(self.document)
        self.current_path: Path | None = None
        self.selected_id = "root"
        self.zoom = 1.0
        self.grid_visible = tk.BooleanVar(self, value=True)
        self.snap_enabled = tk.BooleanVar(self, value=True)
        self._undo: list[dict[str, Any]] = []
        self._redo: list[dict[str, Any]] = []
        self._drag_id: str | None = None
        self._drag_mode: str | None = None
        self._drag_origin: tuple[float, float, dict[str, Any]] | None = None
        self._inspector_after: str | None = None
        inherited = dict(getattr(master, "_studio_palette", getattr(master, "_dak_palette", {})))
        selected_theme = getattr(master, "_dak_theme", "light")
        self.palette = dict(PALETTES.get(selected_theme, PALETTES["light"]))
        self.palette.update({
            "canvas": inherited.get("bg", self.palette["canvas"]),
            "surface": inherited.get("surface", self.palette["surface"]),
            "elevated": inherited.get("elevated", self.palette["elevated"]),
            "text": inherited.get("fg", inherited.get("text", self.palette["text"])),
            "muted": inherited.get("muted", self.palette["muted"]),
            "accent": inherited.get("brand", inherited.get("blue", self.palette["accent"])),
            "border": inherited.get("border", self.palette["border"]),
            "danger": inherited.get("danger", inherited.get("red", self.palette["danger"])),
            "on_accent": inherited.get("on_brand", self.palette["on_accent"]),
        })
        self._module_rows = _read_module_catalog()

        self.title("Reaper UI/UX Builder")
        fit_studio_window(self, preferred_width=1600, preferred_height=1000,
                          min_width=980, min_height=620, aspect_ratio=16 / 9)
        self.configure(background=self.palette.get("bg", self.palette["canvas"]))
        self._build_styles()
        self._build_toolbar()
        self._build_workspace()
        self._build_statusbar()
        self._refresh_everything()

    def _build_styles(self) -> None:
        style = ttk.Style(self)
        style.configure("UIUX.TButton", padding=(9, 6))
        style.configure("UIUX.TLabel", font=studio_font(self, "ui", 9))
        style.configure("UIUX.Heading.TLabel", font=studio_font(self, "heading", 10))
        style.configure("UIUX.Treeview", rowheight=25)
        try:
            style.configure("UIUX.TNotebook", tabmargins=(3, 3, 3, 0))
        except tk.TclError:
            pass

    def _build_toolbar(self) -> None:
        bar = ttk.Frame(self, padding=(10, 8))
        bar.pack(fill="x")
        for label, action in (
            ("New", self.new_project), ("Open", self.open_project),
            ("Save", self.save_project), ("Export .rpr", self.export_reaper),
            ("Validate", self.validate_project), ("Undo", self.undo), ("Redo", self.redo),
        ):
            ttk.Button(bar, text=label, command=action, style="UIUX.TButton").pack(side="left", padx=(0, 5))
        ttk.Separator(bar, orient="vertical").pack(side="left", fill="y", padx=8)
        ttk.Label(bar, text="Theme").pack(side="left", padx=(0, 5))
        self.theme_var = tk.StringVar(value=self.document["theme"])
        theme_box = ttk.Combobox(
            bar, textvariable=self.theme_var, values=("dark", "light", "mora"),
            width=9, state="readonly",
        )
        theme_box.pack(side="left")
        theme_box.bind("<<ComboboxSelected>>", self._change_theme)
        ttk.Label(bar, text="Zoom").pack(side="left", padx=(14, 5))
        self.zoom_var = tk.DoubleVar(value=1.0)
        zoom = ttk.Scale(bar, from_=0.5, to=2.0, variable=self.zoom_var, command=self._change_zoom, length=130)
        zoom.pack(side="left")
        self.zoom_label = ttk.Label(bar, text="100%")
        self.zoom_label.pack(side="left", padx=(5, 0))
        ttk.Checkbutton(
            bar, text="Grid", variable=self.grid_visible, command=self._draw_canvas,
        ).pack(side="left", padx=(14, 4))
        ttk.Checkbutton(
            bar, text="Snap 8 px", variable=self.snap_enabled,
        ).pack(side="left", padx=(4, 0))

    def _build_workspace(self) -> None:
        panes = ttk.Panedwindow(self, orient="horizontal")
        panes.pack(fill="both", expand=True, padx=8, pady=(0, 8))

        left = ttk.Frame(panes, padding=6)
        center = ttk.Frame(panes, padding=4)
        right = ttk.Frame(panes, padding=8)
        panes.add(left, weight=1)
        panes.add(center, weight=5)
        panes.add(right, weight=2)

        ttk.Label(left, text="Builder", style="UIUX.Heading.TLabel").pack(anchor="w", pady=(0, 6))
        self.left_tabs = ttk.Notebook(left, style="UIUX.TNotebook")
        self.left_tabs.pack(fill="both", expand=True)

        components_page = ttk.Frame(self.left_tabs, padding=4)
        layers_page = ttk.Frame(self.left_tabs, padding=4)
        modules_page = ttk.Frame(self.left_tabs, padding=4)
        self.left_tabs.add(components_page, text="Components")
        self.left_tabs.add(layers_page, text="Layers")
        self.left_tabs.add(modules_page, text="50 modules")

        self.component_filter = tk.StringVar()
        filter_entry = ttk.Entry(components_page, textvariable=self.component_filter)
        filter_entry.pack(fill="x", pady=(0, 6))
        filter_entry.insert(0, "")
        self.component_list = tk.Listbox(
            components_page, height=16, activestyle="none", exportselection=False,
            borderwidth=0, highlightthickness=1,
        )
        self.component_list.pack(fill="both", expand=True)
        self.component_list.configure(
            background=self.palette["surface"], foreground=self.palette["text"],
            selectbackground=self.palette["accent"], selectforeground=self.palette["on_accent"],
            highlightbackground=self.palette["border"], highlightcolor=self.palette["accent"],
        )
        self.component_list.bind("<Double-Button-1>", lambda _event: self.add_component())
        self.component_filter.trace_add("write", lambda *_: self._refresh_component_list())
        ttk.Button(components_page, text="Add component", command=self.add_component).pack(fill="x", pady=(6, 0))

        self.layers_tree = ttk.Treeview(layers_page, columns=("kind",), show="tree headings", height=18)
        self.layers_tree.heading("#0", text="Component")
        self.layers_tree.heading("kind", text="Type")
        self.layers_tree.column("kind", width=75, stretch=False)
        self.layers_tree.pack(fill="both", expand=True)
        self.layers_tree.bind("<<TreeviewSelect>>", self._select_from_tree)
        layer_actions = ttk.Frame(layers_page)
        layer_actions.pack(fill="x", pady=(6, 0))
        ttk.Button(layer_actions, text="Duplicate", command=self.duplicate_component).pack(side="left", expand=True, fill="x")
        ttk.Button(layer_actions, text="Delete", command=self.delete_component).pack(side="left", expand=True, fill="x", padx=(5, 0))

        self.modules_tree = ttk.Treeview(
            modules_page, columns=("group", "maturity"), show="tree headings", height=18,
        )
        self.modules_tree.heading("#0", text="Framework")
        self.modules_tree.heading("group", text="Group")
        self.modules_tree.heading("maturity", text="Maturity")
        self.modules_tree.column("group", width=70, stretch=False)
        self.modules_tree.column("maturity", width=135, stretch=False)
        self.modules_tree.pack(fill="both", expand=True)
        self.modules_tree.bind("<<TreeviewSelect>>", self._show_module_details)
        ttk.Label(
            modules_page,
            text="Registry status is evidence-based. Planned and host-required modules are not presented as complete.",
            wraplength=190,
        ).pack(anchor="w", pady=(6, 0))

        canvas_header = ttk.Frame(center)
        canvas_header.pack(fill="x", pady=(0, 5))
        ttk.Label(canvas_header, text="Canvas · logical pixels", style="UIUX.Heading.TLabel").pack(side="left")
        ttk.Label(
            canvas_header,
            text="Drag to move · lower-right handle to resize · arrows to nudge",
        ).pack(side="right")
        canvas_frame = ttk.Frame(center)
        canvas_frame.pack(fill="both", expand=True)
        self.canvas = tk.Canvas(
            canvas_frame, background=self.palette["canvas"], highlightthickness=1,
            highlightbackground=self.palette["border"], relief="flat", takefocus=True, cursor="crosshair",
        )
        x_scroll = ttk.Scrollbar(canvas_frame, orient="horizontal", command=self.canvas.xview)
        y_scroll = ttk.Scrollbar(canvas_frame, orient="vertical", command=self.canvas.yview)
        self.canvas.configure(xscrollcommand=x_scroll.set, yscrollcommand=y_scroll.set)
        self.canvas.grid(row=0, column=0, sticky="nsew")
        y_scroll.grid(row=0, column=1, sticky="ns")
        x_scroll.grid(row=1, column=0, sticky="ew")
        canvas_frame.rowconfigure(0, weight=1)
        canvas_frame.columnconfigure(0, weight=1)
        self.canvas.bind("<ButtonPress-1>", self._canvas_press)
        self.canvas.bind("<B1-Motion>", self._canvas_drag)
        self.canvas.bind("<ButtonRelease-1>", self._canvas_release)
        self.canvas.bind("<MouseWheel>", self._canvas_wheel)
        self.canvas.bind("<Delete>", self._canvas_delete)
        self.canvas.bind("<Control-z>", self._canvas_undo)
        self.canvas.bind("<Control-y>", self._canvas_redo)
        self.canvas.bind("<Left>", lambda event: self._canvas_nudge(event, -1, 0))
        self.canvas.bind("<Right>", lambda event: self._canvas_nudge(event, 1, 0))
        self.canvas.bind("<Up>", lambda event: self._canvas_nudge(event, 0, -1))
        self.canvas.bind("<Down>", lambda event: self._canvas_nudge(event, 0, 1))
        self.canvas.bind("<Escape>", self._canvas_cancel_drag)

        self.right_tabs = ttk.Notebook(right, style="UIUX.TNotebook")
        self.right_tabs.pack(fill="both", expand=True)
        inspector_page = ttk.Frame(self.right_tabs, padding=8)
        source_page = ttk.Frame(self.right_tabs, padding=6)
        validation_page = ttk.Frame(self.right_tabs, padding=6)
        self.right_tabs.add(inspector_page, text="Inspector")
        self.right_tabs.add(source_page, text="Reaper source")
        self.right_tabs.add(validation_page, text="Checks")

        ttk.Label(inspector_page, text="Selected component", style="UIUX.Heading.TLabel").pack(anchor="w", pady=(0, 8))
        self.inspector_vars: dict[str, tk.StringVar] = {}
        for key, label in (
            ("id", "Stable ID"), ("label", "Accessible name"), ("alt", "Image alt text"),
            ("x", "X"), ("y", "Y"), ("width", "Width"), ("height", "Height"),
        ):
            ttk.Label(inspector_page, text=label).pack(anchor="w", pady=(5, 2))
            value = tk.StringVar()
            self.inspector_vars[key] = value
            entry = ttk.Entry(inspector_page, textvariable=value, state="readonly" if key == "id" else "normal")
            entry.pack(fill="x")
            entry.bind("<Return>", self._apply_inspector)
            entry.bind("<FocusOut>", self._apply_inspector)
        ttk.Label(inspector_page, text="Binding", style="UIUX.Heading.TLabel").pack(anchor="w", pady=(14, 3))
        self.binding_label = ttk.Label(inspector_page, text="No data binding", wraplength=230)
        self.binding_label.pack(anchor="w")
        ttk.Label(
            inspector_page,
            text="Edits are accepted only when the Reaper project validator approves the new tree.",
            wraplength=230,
        ).pack(anchor="w", pady=(12, 0))
        ttk.Button(inspector_page, text="Apply properties", command=self._apply_inspector).pack(fill="x", pady=(12, 0))

        self.source_view = ScrolledText(source_page, wrap="none", height=24, font=studio_font(self, "mono", 9))
        self.source_view.pack(fill="both", expand=True)
        self.source_view.configure(state="disabled")
        self.validation_view = ScrolledText(validation_page, wrap="word", height=24, font=studio_font(self, "mono", 9))
        self.validation_view.pack(fill="both", expand=True)
        self.validation_view.configure(state="disabled")
        for view in (self.source_view, self.validation_view):
            view.configure(
                background=self.palette["surface"], foreground=self.palette["text"],
                insertbackground=self.palette["text"], selectbackground=self.palette["accent"],
                selectforeground=self.palette["on_accent"], highlightbackground=self.palette["border"],
            )
        self._populate_module_tree()

    def _build_statusbar(self) -> None:
        bar = ttk.Frame(self, padding=(10, 5))
        bar.pack(fill="x")
        self.status_var = tk.StringVar(value="Ready · Reaper semantic engine")
        ttk.Label(bar, textvariable=self.status_var).pack(side="left", fill="x", expand=True)
        self.revision_var = tk.StringVar(value="Revision 1")
        ttk.Label(bar, textvariable=self.revision_var).pack(side="right")

    def _populate_module_tree(self) -> None:
        for item in self.modules_tree.get_children(""):
            self.modules_tree.delete(item)
        for name, group, maturity, _description in self._module_rows:
            self.modules_tree.insert("", "end", iid=name, text=name, values=(group, maturity))

    def _show_module_details(self, _event: tk.Event | None = None) -> None:
        selection = self.modules_tree.selection()
        if not selection:
            return
        row = next((item for item in self._module_rows if item[0] == selection[0]), None)
        if row:
            self.status_var.set(f"{row[0]} · {row[1]} · {row[2]} — {row[3]}")

    def _refresh_component_list(self) -> None:
        query = self.component_filter.get().strip().casefold()
        self.component_list.delete(0, "end")
        self._visible_components: list[str] = []
        for kind, label, _width, _height in COMPONENTS:
            if not query or query in kind.casefold() or query in label.casefold():
                self._visible_components.append(kind)
                self.component_list.insert("end", f"{label}  ·  {kind}")

    def _refresh_everything(self) -> None:
        self._refresh_component_list()
        self._refresh_layers()
        self._refresh_inspector()
        self._draw_canvas()
        self._refresh_source()
        self.theme_var.set(self.document["theme"])
        self.revision_var.set(f"Revision {self.document['revision']}")

    def _refresh_layers(self) -> None:
        for item in self.layers_tree.get_children(""):
            self.layers_tree.delete(item)
        for node in self.document["nodes"]:
            parent = "" if node["id"] == "root" else node.get("parent", "root")
            self.layers_tree.insert(
                parent, "end", iid=node["id"],
                text=node["label"], values=(node["type"],), open=True,
            )
        if self.layers_tree.exists(self.selected_id):
            self.layers_tree.selection_set(self.selected_id)
            self.layers_tree.see(self.selected_id)

    def _refresh_inspector(self) -> None:
        node = self._selected_node()
        for key, variable in self.inspector_vars.items():
            value = node.get(key, "")
            variable.set(str(value))
        self.inspector_vars["alt"].set(node.get("properties", {}).get("alt", ""))
        binding = node.get("binding")
        if binding:
            self.binding_label.configure(text=f"{binding['mode']} · {binding['path']}")
        else:
            self.binding_label.configure(text="No data binding")
        root_selected = node["id"] == "root"
        for key in ("id",):
            # IDs are immutable through the inspector to preserve event and tree references.
            self.inspector_vars[key].set(node[key])

    def _selected_node(self) -> dict[str, Any]:
        return next((node for node in self.document["nodes"] if node["id"] == self.selected_id), self.document["nodes"][0])

    def _draw_canvas(self) -> None:
        self.canvas.delete("all")
        scale = self.zoom
        padding = 32
        canvas_width = int(self.document["width"] * scale)
        canvas_height = int(self.document["height"] * scale)
        self.canvas.configure(scrollregion=(0, 0, canvas_width + padding * 2, canvas_height + padding * 2))
        self.canvas.create_rectangle(
            padding, padding, padding + canvas_width, padding + canvas_height,
            fill=self.palette["surface"], outline=self.palette["border"], width=1, tags=("artboard",),
        )
        grid_step = max(4, int(GRID_SIZE * scale))
        if self.grid_visible.get() and grid_step >= 4:
            for x in range(padding, padding + canvas_width + 1, grid_step):
                self.canvas.create_line(x, padding, x, padding + canvas_height, fill=self.palette["border"], stipple="gray25", tags=("grid",))
            for y in range(padding, padding + canvas_height + 1, grid_step):
                self.canvas.create_line(padding, y, padding + canvas_width, y, fill=self.palette["border"], stipple="gray25", tags=("grid",))
        for node in self.document["nodes"][1:]:
            self._draw_node(node, padding, scale)
        self.canvas.configure(scrollregion=(0, 0, canvas_width + padding * 2, canvas_height + padding * 2))

    def _draw_node(self, node: dict[str, Any], padding: int, scale: float) -> None:
        x1 = padding + node["x"] * scale
        y1 = padding + node["y"] * scale
        x2 = x1 + node["width"] * scale
        y2 = y1 + node["height"] * scale
        kind = node["type"]
        selected = node["id"] == self.selected_id
        fill = self.palette["elevated"]
        outline = self.palette["accent"] if selected else self.palette["border"]
        if kind == "button":
            fill = self.palette["accent"]
        elif kind == "badge":
            fill = self.palette["accent"]
        elif kind in {"container", "card", "input", "table", "chart", "image"}:
            fill = self.palette["surface"]
        dash = (4, 3) if kind == "image" else ()
        tags = ("node", f"node:{node['id']}")
        if kind == "divider":
            self.canvas.create_line(x1, y1 + max(1, (y2-y1)/2), x2, y1 + max(1, (y2-y1)/2), fill=outline, width=max(1, 2*scale), tags=tags)
        else:
            self.canvas.create_rectangle(
                x1, y1, x2, y2, fill=fill, outline=outline,
                width=2 if selected else 1, dash=dash, tags=tags,
            )
            text_color = self.palette["on_accent"] if kind in {"button", "badge"} else self.palette["text"]
            if kind == "slider":
                track_y = (y1 + y2) / 2
                self.canvas.create_line(x1 + 12, track_y, x2 - 12, track_y, fill=self.palette["muted"], width=3, tags=tags)
                self.canvas.create_oval((x1+x2)/2-5, track_y-5, (x1+x2)/2+5, track_y+5, fill=self.palette["accent"], outline="", tags=tags)
            if kind == "toggle":
                self.canvas.create_oval(x1+5, y1+6, x1+34, y2-6, fill=self.palette["accent"], outline="", tags=tags)
            if kind == "chart":
                points = [x1+12, y2-18, x1+(x2-x1)*0.36, y1+(y2-y1)*0.52, x1+(x2-x1)*0.58, y1+(y2-y1)*0.67, x2-12, y1+18]
                self.canvas.create_line(*points, fill=self.palette["accent"], width=2, smooth=True, tags=tags)
            if kind == "table":
                for row in range(1, 4):
                    yy = y1 + (y2-y1)*row/4
                    self.canvas.create_line(x1, yy, x2, yy, fill=self.palette["border"], tags=tags)
            if kind == "image":
                self.canvas.create_text((x1+x2)/2, (y1+y2)/2, text="IMAGE", fill=self.palette["muted"], font=studio_font(self, "ui", 9, "bold"), tags=tags)
            self.canvas.create_text(
                x1 + 10, y1 + min(20, max(13, 18*scale)), anchor="w",
                text=node["label"], fill=text_color, width=max(30, x2-x1-20),
                font=studio_font(self, "ui", max(8, int(9*scale))), tags=tags,
            )

        if selected:
            grip_size = 14
            grip_tags = tags + ("resize-grip",)
            self.canvas.create_rectangle(
                max(x1, x2 - grip_size), max(y1, y2 - grip_size), x2, y2,
                fill=self.palette["accent"], outline=self.palette["on_accent"],
                width=1, tags=grip_tags,
            )
            self.canvas.create_line(
                x2 - 10, y2 - 3, x2 - 3, y2 - 10,
                fill=self.palette["on_accent"], width=1, tags=grip_tags,
            )
            self.canvas.create_line(
                x2 - 7, y2 - 3, x2 - 3, y2 - 7,
                fill=self.palette["on_accent"], width=1, tags=grip_tags,
            )

    def _select_node(self, node_id: str) -> None:
        if not any(node["id"] == node_id for node in self.document["nodes"]):
            return
        self.selected_id = node_id
        self._refresh_layers()
        self._refresh_inspector()
        self._draw_canvas()

    def _select_from_tree(self, _event: tk.Event | None = None) -> None:
        selection = self.layers_tree.selection()
        if selection:
            self._select_node(selection[0])

    def _canvas_node_at(self, event: tk.Event) -> str | None:
        x = self.canvas.canvasx(event.x)
        y = self.canvas.canvasy(event.y)
        items = self.canvas.find_overlapping(x-1, y-1, x+1, y+1)
        for item in reversed(items):
            for tag in self.canvas.gettags(item):
                if tag.startswith("node:"):
                    return tag.split(":", 1)[1]
        return None

    def _canvas_press(self, event: tk.Event) -> None:
        node_id = self._canvas_node_at(event)
        if node_id is None:
            return
        self.canvas.focus_set()
        self._select_node(node_id)
        if node_id == "root":
            return
        node = self._selected_node()
        px = self.canvas.canvasx(event.x)
        py = self.canvas.canvasy(event.y)
        right = 32 + (node["x"] + node["width"]) * self.zoom
        bottom = 32 + (node["y"] + node["height"]) * self.zoom
        self._drag_mode = "resize" if px >= right - 16 and py >= bottom - 16 else "move"
        self._drag_id = node_id
        self._drag_origin = (px, py, deepcopy(self.document))
        self.canvas.configure(cursor="sizing" if self._drag_mode == "resize" else "fleur")

    def _canvas_drag(self, event: tk.Event) -> None:
        if not self._drag_id or not self._drag_origin:
            return
        node = next((item for item in self.document["nodes"] if item["id"] == self._drag_id), None)
        if node is None:
            return
        start_x, start_y, original = self._drag_origin
        delta_x = (self.canvas.canvasx(event.x) - start_x) / self.zoom
        delta_y = (self.canvas.canvasy(event.y) - start_y) / self.zoom
        origin_node = next(item for item in original["nodes"] if item["id"] == self._drag_id)
        if self._drag_mode == "resize":
            node["width"], node["height"] = resize_node_geometry(
                origin_node, delta_x, delta_y,
                snap=self.snap_enabled.get(), grid_size=GRID_SIZE,
            )
        else:
            target_x = origin_node["x"] + delta_x
            target_y = origin_node["y"] + delta_y
            if self.snap_enabled.get():
                node["x"] = max(0, min(100000, snap_to_grid(target_x)))
                node["y"] = max(0, min(100000, snap_to_grid(target_y)))
            else:
                node["x"] = max(0, min(100000, int(round(target_x))))
                node["y"] = max(0, min(100000, int(round(target_y))))
        self._draw_canvas()

    def _canvas_release(self, _event: tk.Event) -> None:
        if not self._drag_id or not self._drag_origin:
            return
        before = self._drag_origin[2]
        drag_mode = self._drag_mode or "move"
        self._drag_id = None
        self._drag_mode = None
        self._drag_origin = None
        self.canvas.configure(cursor="crosshair")
        candidate = deepcopy(self.document)
        if candidate["nodes"] == before["nodes"]:
            return
        candidate["revision"] = before["revision"] + 1
        action = "Resized component" if drag_mode == "resize" else "Moved component"
        self._commit_candidate(before, candidate, action)

    def _canvas_delete(self, _event: tk.Event) -> str:
        self.delete_component()
        return "break"

    def _canvas_undo(self, _event: tk.Event) -> str:
        self.undo()
        return "break"

    def _canvas_redo(self, _event: tk.Event) -> str:
        self.redo()
        return "break"

    def _canvas_nudge(self, event: tk.Event, delta_x: int, delta_y: int) -> str:
        if self.selected_id == "root":
            return "break"
        before = deepcopy(self.document)
        candidate = deepcopy(self.document)
        node = next((item for item in candidate["nodes"] if item["id"] == self.selected_id), None)
        if node is None:
            return "break"
        step = GRID_SIZE if self.snap_enabled.get() else 1
        if event.state & 0x0001:
            step *= 4
        target_x = node["x"] + delta_x * step
        target_y = node["y"] + delta_y * step
        if self.snap_enabled.get():
            node["x"] = max(0, min(100000, snap_to_grid(target_x)))
            node["y"] = max(0, min(100000, snap_to_grid(target_y)))
        else:
            node["x"] = max(0, min(100000, target_x))
            node["y"] = max(0, min(100000, target_y))
        if node["x"] == self._selected_node()["x"] and node["y"] == self._selected_node()["y"]:
            return "break"
        candidate["revision"] = before["revision"] + 1
        self._commit_candidate(before, candidate, "Nudged component")
        return "break"

    def _canvas_cancel_drag(self, _event: tk.Event) -> str:
        if self._drag_origin is not None:
            self.document = deepcopy(self._drag_origin[2])
        self._drag_id = None
        self._drag_mode = None
        self._drag_origin = None
        self.canvas.configure(cursor="crosshair")
        self._refresh_everything()
        self.status_var.set("Mouse edit cancelled")
        return "break"

    def _canvas_wheel(self, event: tk.Event) -> str:
        if event.state & 0x0004:
            step = 0.1 if event.delta > 0 else -0.1
            self.zoom = max(0.5, min(2.0, round(self.zoom + step, 2)))
            self.zoom_var.set(self.zoom)
            self.zoom_label.configure(text=f"{int(self.zoom*100)}%")
            self._draw_canvas()
        return "break"

    def _change_zoom(self, value: str) -> None:
        self.zoom = max(0.5, min(2.0, float(value)))
        self.zoom_label.configure(text=f"{int(self.zoom*100)}%")
        self._draw_canvas()

    def _change_theme(self, _event: tk.Event | None = None) -> None:
        theme = self.theme_var.get()
        if theme not in PALETTES:
            return
        before = deepcopy(self.document)
        candidate = deepcopy(self.document)
        candidate["theme"] = theme
        candidate["tokens"] = dict(PALETTES[theme])
        candidate["revision"] = before["revision"] + 1
        self.palette = dict(PALETTES[theme])
        self._commit_candidate(before, candidate, "Changed theme")
        self.configure(background=self.palette["canvas"])

    def _apply_inspector(self, _event: tk.Event | None = None) -> None:
        if self._inspector_after:
            try:
                self.after_cancel(self._inspector_after)
            except tk.TclError:
                pass
            self._inspector_after = None
        current = self._selected_node()
        if current["id"] == "root":
            return
        before = deepcopy(self.document)
        candidate = deepcopy(self.document)
        node = next(item for item in candidate["nodes"] if item["id"] == self.selected_id)
        try:
            node["label"] = self.inspector_vars["label"].get().strip()
            alt_text = self.inspector_vars["alt"].get().strip()
            if alt_text:
                node.setdefault("properties", {})["alt"] = alt_text
            else:
                node.setdefault("properties", {}).pop("alt", None)
            for key in ("x", "y", "width", "height"):
                raw = self.inspector_vars[key].get().strip()
                if not re.fullmatch(r"\d{1,5}", raw):
                    raise ValueError(f"{key} must be a non-negative integer")
                node[key] = int(raw)
            if not node["label"]:
                raise ValueError("Accessible name cannot be empty")
        except ValueError as error:
            self.status_var.set(str(error))
            self._refresh_inspector()
            return
        candidate["revision"] = before["revision"] + 1
        self._commit_candidate(before, candidate, "Updated component properties")

    def _commit_candidate(self, before: dict[str, Any], candidate: dict[str, Any], success_message: str) -> bool:
        valid, report = _validate_with_reaper(candidate)
        if not valid:
            self.document = before
            self.palette = dict(PALETTES.get(before.get("theme", "dark"), PALETTES["dark"]))
            self._refresh_everything()
            detail = report.splitlines()[-1] if report.splitlines() else "validation failed"
            self.status_var.set("Rejected by Reaper: " + detail[:180])
            self._show_validation(report, failed=True)
            return False
        self._undo.append(before)
        if len(self._undo) > MAX_HISTORY:
            self._undo.pop(0)
        self._redo.clear()
        self.document = candidate
        self._refresh_everything()
        self.status_var.set(success_message + " · " + report.replace("\n", " · "))
        self._show_validation(report)
        return True

    def add_component(self) -> None:
        selection = self.component_list.curselection()
        if not selection:
            self.status_var.set("Select a component in the Components panel")
            return
        component_type = self._visible_components[selection[0]]
        label, width, height = next(
            (label, width, height) for kind, label, width, height in COMPONENTS if kind == component_type
        )
        before = deepcopy(self.document)
        number = 1
        existing_ids = {node["id"] for node in self.document["nodes"]}
        while f"{component_type}.{number:03d}" in existing_ids:
            number += 1
        offset = 24 + (len(self.document["nodes"]) - 1) * 18
        node = {
            "id": f"{component_type}.{number:03d}", "parent": "root",
            "type": component_type, "label": label, "x": offset, "y": offset,
            "width": width, "height": height, "properties": {},
            "binding": None, "enabled": True,
        }
        candidate = deepcopy(self.document)
        candidate["nodes"].append(node)
        candidate["revision"] = before["revision"] + 1
        if self._commit_candidate(before, candidate, f"Added {component_type}"):
            self._select_node(node["id"])

    def duplicate_component(self) -> None:
        node = self._selected_node()
        if node["id"] == "root":
            self.status_var.set("The project root cannot be duplicated")
            return
        before = deepcopy(self.document)
        candidate = deepcopy(self.document)
        copy_node = deepcopy(node)
        base = copy_node["id"].split(".", 1)[0]
        number = 1
        existing_ids = {item["id"] for item in candidate["nodes"]}
        while f"{base}.{number:03d}" in existing_ids:
            number += 1
        copy_node["id"] = f"{base}.{number:03d}"
        copy_node["x"] = min(100000, copy_node["x"] + GRID_SIZE * 2)
        copy_node["y"] = min(100000, copy_node["y"] + GRID_SIZE * 2)
        candidate["nodes"].append(copy_node)
        candidate["revision"] = before["revision"] + 1
        if self._commit_candidate(before, candidate, "Duplicated component"):
            self._select_node(copy_node["id"])

    def delete_component(self) -> None:
        if self.selected_id == "root":
            self.status_var.set("The project root cannot be deleted")
            return
        before = deepcopy(self.document)
        candidate = deepcopy(self.document)
        candidate["nodes"] = [node for node in candidate["nodes"] if node["id"] != self.selected_id]
        candidate["revision"] = before["revision"] + 1
        if self._commit_candidate(before, candidate, "Deleted component"):
            self.selected_id = "root"
            self._refresh_everything()

    def undo(self) -> None:
        if not self._undo:
            self.status_var.set("Nothing to undo")
            return
        snapshot = self._undo.pop()
        before = deepcopy(self.document)
        candidate = deepcopy(snapshot)
        candidate["revision"] = before["revision"] + 1
        valid, report = _validate_with_reaper(candidate)
        if not valid:
            self._undo.append(snapshot)
            detail = report.splitlines()[-1] if report.splitlines() else "validation failed"
            self.status_var.set("Undo rejected by Reaper: " + detail[:160])
            return
        self._redo.append(before)
        self.document = candidate
        self.selected_id = "root" if not any(n["id"] == self.selected_id for n in candidate["nodes"]) else self.selected_id
        self._refresh_everything()
        self.status_var.set("Undo · Reaper accepted restored snapshot")
        self._show_validation(report)

    def redo(self) -> None:
        if not self._redo:
            self.status_var.set("Nothing to redo")
            return
        snapshot = self._redo.pop()
        before = deepcopy(self.document)
        candidate = deepcopy(snapshot)
        candidate["revision"] = before["revision"] + 1
        valid, report = _validate_with_reaper(candidate)
        if not valid:
            self._redo.append(snapshot)
            detail = report.splitlines()[-1] if report.splitlines() else "validation failed"
            self.status_var.set("Redo rejected by Reaper: " + detail[:160])
            return
        self._undo.append(before)
        self.document = candidate
        self._refresh_everything()
        self.status_var.set("Redo · Reaper accepted restored snapshot")
        self._show_validation(report)

    def new_project(self) -> None:
        if self._undo and not messagebox.askyesno("New project", "Create a new project and discard the current unsaved history?", parent=self):
            return
        self.document = _default_document()
        self._saved_document = copy.deepcopy(self.document)
        self.current_path = None
        self.selected_id = "root"
        self._undo.clear()
        self._redo.clear()
        valid, report = _validate_with_reaper(self.document)
        if not valid:
            messagebox.showerror("Reaper UI/UX Builder", report, parent=self)
            return
        self._refresh_everything()
        self._show_validation(report)
        self.status_var.set("New project created")

    def open_project(self) -> None:
        filename = filedialog.askopenfilename(
            parent=self, title="Open UI/UX project",
            filetypes=(("Reaper UI project", "*.uix.json"), ("JSON files", "*.json"), ("All files", "*.*")),
        )
        if not filename:
            return
        path = Path(filename)
        try:
            candidate = json.loads(path.read_text(encoding="utf-8"))
            if not isinstance(candidate, dict) or candidate.get("schema") != PROJECT_SCHEMA or candidate.get("version") != 1:
                raise ValueError("Unknown UI/UX project schema")
            valid, report = _validate_with_reaper(candidate)
            if not valid:
                raise ValueError(report)
        except (OSError, ValueError, TypeError, KeyError) as error:
            messagebox.showerror("Cannot open project", str(error), parent=self)
            return
        self.document = candidate
        self._saved_document = copy.deepcopy(candidate)
        self.current_path = path
        self.selected_id = "root"
        self._undo.clear()
        self._redo.clear()
        self.palette = dict(PALETTES.get(candidate.get("theme", "dark"), PALETTES["dark"]))
        self._refresh_everything()
        self._show_validation(report)
        self.status_var.set(f"Opened {path.name} · Reaper validated")

    def save_project(self) -> bool:
        if self.current_path is None:
            filename = filedialog.asksaveasfilename(
                parent=self, title="Save UI/UX project", defaultextension=".uix.json",
                filetypes=(("Reaper UI project", "*.uix.json"), ("JSON files", "*.json")),
            )
            if not filename:
                return False
            self.current_path = Path(filename)
        valid, report = _validate_with_reaper(self.document)
        if not valid:
            messagebox.showerror("Project rejected by Reaper", report, parent=self)
            return False
        target = self.current_path
        payload = json.dumps(self.document, ensure_ascii=False, indent=2) + "\n"
        temporary: Path | None = None
        try:
            target.parent.mkdir(parents=True, exist_ok=True)
            with tempfile.NamedTemporaryFile(
                "w", encoding="utf-8", newline="\n", dir=target.parent,
                prefix=target.name + ".", suffix=".tmp", delete=False,
            ) as stream:
                stream.write(payload)
                temporary = Path(stream.name)
            os.replace(temporary, target)
        except OSError as error:
            if temporary is not None:
                temporary.unlink(missing_ok=True)
            messagebox.showerror("Cannot save project", str(error), parent=self)
            return False
        self._saved_document = copy.deepcopy(self.document)
        self.status_var.set(f"Saved {target.name} · Reaper validated")
        self._show_validation(report)
        return True

    def export_reaper(self) -> None:
        filename = filedialog.asksaveasfilename(
            parent=self, title="Export declarative Reaper source",
            defaultextension=".rpr", filetypes=(("Reaper source", "*.rpr"),),
            initialfile=(self.current_path.stem if self.current_path else "interface") + ".rpr",
        )
        if not filename:
            return
        target = Path(filename)
        valid, report = _validate_with_reaper(self.document)
        if not valid:
            messagebox.showerror("Project rejected by Reaper", report, parent=self)
            return
        source = _generate_reaper_source(self.document, target)
        try:
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(source, encoding="utf-8", newline="\n")
        except OSError as error:
            messagebox.showerror("Cannot export Reaper source", str(error), parent=self)
            return
        self._refresh_source(target)
        self.status_var.set(f"Exported {target.name} · run with reaper {target}")
        messagebox.showinfo(
            "Reaper source exported",
            "The .rpr file contains the validated project data and calls the Reaper UI/UX domain.\n\n"
            "Run it with the Reaper CLI from an environment that can resolve the imported domain file.",
            parent=self,
        )

    def validate_project(self) -> None:
        valid, report = _validate_with_reaper(self.document)
        self._show_validation(report, failed=not valid)
        self.status_var.set("Reaper validation passed" if valid else "Reaper validation failed")
        self.right_tabs.select(2)

    def _refresh_source(self, target: Path | None = None) -> None:
        preview_path = target or (self.current_path.with_suffix(".rpr") if self.current_path else PACKAGE_DIR / "preview.rpr")
        try:
            source = _generate_reaper_source(self.document, preview_path)
        except (ValueError, TypeError, KeyError) as error:
            source = f"# Source preview unavailable: {error}\n"
        self.source_view.configure(state="normal")
        self.source_view.delete("1.0", "end")
        self.source_view.insert("1.0", source)
        self.source_view.configure(state="disabled")

    def _show_validation(self, report: str, failed: bool = False) -> None:
        self.validation_view.configure(state="normal")
        self.validation_view.delete("1.0", "end")
        self.validation_view.insert("1.0", ("FAILED\n" if failed else "PASSED\n") + report)
        self.validation_view.configure(state="disabled")

    def confirm_close(self) -> bool:
        if self.document == self._saved_document:
            return True
        choice = messagebox.askyesnocancel(
            "Unsaved UI/UX project",
            "Save changes before closing Reaper Studio?",
            parent=self,
        )
        if choice is None:
            return False
        if choice:
            return self.save_project()
        return True

    def _close(self) -> None:
        callback = getattr(self.host, "show_ide", None)
        if callable(callback):
            callback()
