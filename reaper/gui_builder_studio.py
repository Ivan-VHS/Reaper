"""Interactive Reaper GUI Builder Studio.

Tk is the portable design-time canvas used by Reaper Studio. Generated
applications run through the C17 native host and the Win32 renderer.
"""
from __future__ import annotations

import copy
import json
import subprocess
import tkinter as tk
from pathlib import Path
from tkinter import colorchooser, filedialog, messagebox, simpledialog, ttk
from typing import Any

from .gui_builder_rpr import (
    GuiBuilderRprError,
    load_rpr_project,
    parse_rpr_declarations,
    save_rpr_project,
    serialize_rpr_project,
)

from .ui_theme import apply_studio_surface, fit_studio_window, studio_font

from .gui_builder_project import (
    COMPONENT_DIMENSIONS,
    COMPONENT_NAMES,
    CONTAINER_COMPONENTS,
    DEFAULT_THEME,
    GuiBuilderProjectError,
    ProjectHistory,
    build_windows_executable,
    generate_app_source,
    load_project,
    new_project,
    save_project,
    resolve_project_layout,
    snap_coordinate,
    validate_project,
)

PALETTE_GROUPS = {
    "Basic controls": [
        "button", "icon_button", "toggle_button", "label", "rich_text",
        "text_field", "password_field", "number_field", "search_field",
        "checkbox", "radio_button", "switch", "combo_box", "slider",
        "progress_bar", "spinner",
    ],
    "Layout": [
        "panel", "card", "group_box", "stack", "split_view", "scroll_view",
        "tabs", "navigation_rail", "toolbar", "dialog",
    ],
    "Desktop": [
        "application_window", "desktop", "taskbar", "dock", "start_menu",
        "app_launcher", "notification_center", "quick_settings", "status_bar",
    ],
    "System panels": [
        "file_browser", "settings_page", "control_panel", "process_table",
        "performance_dashboard", "hardware_tree", "security_dashboard",
        "network_interface_list", "disk_list", "terminal_tabs",
    ],
    "Media & productivity": [
        "image_viewer", "video_player", "audio_player", "waveform_viewer",
        "clock_widget", "calendar_widget", "calculator", "task_list",
    ],
}
ACTION_LABELS = {
    "": "No action",
    "show-message": "Show message",
    "close-window": "Close window",
}
THEME_FIELDS = {
    "canvas": "Canvas",
    "surface": "Surface",
    "text": "Text",
    "muted": "Muted text",
    "accent": "Accent",
    "border": "Border",
    "button_text": "Button text",
}


class RguiDesignerWindow(tk.Frame):
    """A draggable, editable project canvas with properties, events and theme tabs."""

    def __init__(
        self,
        master: tk.Misc,
        project_path: str | Path | None = None,
        *,
        host: tk.Misc | None = None,
    ) -> None:
        super().__init__(master)
        apply_studio_surface(self)
        self.title("RGUI Studio · Reaper")
        fit_studio_window(self, preferred_width=1600, preferred_height=1000,
                          min_width=980, min_height=620, aspect_ratio=16 / 9)
        self.transient(master)
        self.project = new_project()
        self.history = ProjectHistory(self.project)
        self._saved_snapshot = copy.deepcopy(self.project)
        self.project_path: Path | None = None
        self.selected_id: int | None = None
        self._drag_state: dict[str, object] | None = None
        self._drag_component: str | None = None
        self._scale = 1.0
        self._node_canvas_boxes: dict[int, tuple[float, float, float, float]] = {}
        self._property_vars: dict[str, tk.StringVar] = {}
        self._theme_vars: dict[str, tk.StringVar] = {}
        self._theme_entries: dict[str, ttk.Entry] = {}
        self._status_var = tk.StringVar(value="Ready · drag a component from the palette onto the canvas")
        self._title_var = tk.StringVar(value="Untitled Reaper Application")
        self._component_filter = tk.StringVar()
        self._selected_label = tk.StringVar(value="Nothing selected")
        self._snap_enabled = tk.BooleanVar(value=True)
        self._snap_step = tk.IntVar(value=8)
        self._preset_var = tk.StringVar(value="Studio HUD")
        self._build_shell()
        self._render_all()
        if project_path is not None:
            self.open_project(project_path)

        self.bind("<Control-s>", lambda _event: self.save_project_dialog())
        self.bind("<Control-z>", lambda _event: self.undo())
        self.bind("<Control-y>", lambda _event: self.redo())
        self.bind("<Control-d>", lambda _event: self.duplicate_selected())
        self.bind("<Control-Shift-s>", lambda _event: self.export_rpr_dialog())
        self.bind("<Control-Shift-p>", lambda _event: self.show_code_preview())
        self.bind("<Delete>", lambda _event: self.delete_selected())

    def _build_shell(self) -> None:
        toolbar = ttk.Frame(self, padding=(10, 8))
        toolbar.pack(fill="x")
        for label, action in (
            ("New", self.new_document),
            ("Open", self.open_project_dialog),
            ("Import .RPR", self.import_rpr_dialog),
            ("Save", self.save_project_dialog),
            ("Export .RPR", self.export_rpr_dialog),
            ("Undo", self.undo),
            ("Redo", self.redo),
            ("Duplicate", self.duplicate_selected),
            ("Delete", self.delete_selected),
            ("Code", self.show_code_preview),
            ("Export C", self.export_c),
            ("Build .exe", self.build_executable),
        ):
            ttk.Button(toolbar, text=label, command=action).pack(side="left", padx=(0, 5))

        design_options = ttk.Frame(self, padding=(10, 0, 10, 7))
        design_options.pack(fill="x")
        ttk.Label(design_options, text="STARTER PRESET").pack(side="left", padx=(0, 6))
        ttk.Combobox(
            design_options,
            textvariable=self._preset_var,
            state="readonly",
            width=22,
            values=("Studio HUD", "VentuSample Deck", "Potreby HUD"),
        ).pack(side="left")
        ttk.Button(
            design_options, text="Load preset", command=self.load_selected_preset
        ).pack(side="left", padx=(6, 18))
        ttk.Checkbutton(
            design_options, text="Snap to grid", variable=self._snap_enabled,
            command=self._draw_canvas,
        ).pack(side="left")
        ttk.Label(design_options, text="Grid step").pack(side="left", padx=(10, 4))
        grid_step = ttk.Spinbox(
            design_options, from_=1, to=256, increment=1,
            textvariable=self._snap_step, width=5, command=self._draw_canvas,
        )
        grid_step.pack(side="left")
        grid_step.bind("<KeyRelease>", lambda _event: self._draw_canvas(), add="+")
        ttk.Label(design_options, text="px").pack(side="left", padx=(3, 0))
        ttk.Separator(self, orient="horizontal").pack(fill="x")

        workspace = ttk.Panedwindow(self, orient="horizontal")
        workspace.pack(fill="both", expand=True, padx=8, pady=8)

        palette = ttk.Frame(workspace, padding=8)
        workspace.add(palette, weight=1)
        ttk.Label(palette, text="COMPONENT PALETTE", font=studio_font(self, "ui", 9, "bold")).pack(anchor="w")
        ttk.Entry(palette, textvariable=self._component_filter).pack(fill="x", pady=(7, 8))
        self.palette_tree = ttk.Treeview(palette, show="tree", selectmode="browse", height=24)
        self.palette_tree.pack(fill="both", expand=True)
        for group, names in PALETTE_GROUPS.items():
            parent = self.palette_tree.insert("", "end", text=group, open=True)
            for name in names:
                self.palette_tree.insert(parent, "end", iid=f"component:{name}", text=name)
        self._component_filter.trace_add("write", self._filter_palette)
        self.palette_tree.bind("<<TreeviewSelect>>", self._palette_select)
        self.palette_tree.bind("<ButtonPress-1>", self._palette_press)
        self.palette_tree.bind("<ButtonRelease-1>", self._palette_release)
        ttk.Label(
            palette,
            text="Drag a component onto the canvas.\nSelect a container to drop inside it.",
            wraplength=190,
        ).pack(anchor="w", pady=(8, 0))

        canvas_host = ttk.Frame(workspace, padding=8)
        workspace.add(canvas_host, weight=4)
        canvas_toolbar = ttk.Frame(canvas_host)
        canvas_toolbar.pack(fill="x", pady=(0, 7))
        ttk.Label(canvas_toolbar, text="DESIGN CANVAS", font=studio_font(self, "ui", 9, "bold")).pack(side="left")
        ttk.Label(canvas_toolbar, textvariable=self._selected_label).pack(side="right")
        canvas_frame = ttk.Frame(canvas_host)
        canvas_frame.pack(fill="both", expand=True)
        self.canvas = tk.Canvas(
            canvas_frame, background=self.project["theme"]["canvas"],
            highlightthickness=1, highlightbackground=self.project["theme"]["border"],
            width=820, height=650, scrollregion=(0, 0, 1100, 800),
        )
        horizontal = ttk.Scrollbar(canvas_frame, orient="horizontal", command=self.canvas.xview)
        vertical = ttk.Scrollbar(canvas_frame, orient="vertical", command=self.canvas.yview)
        self.canvas.configure(xscrollcommand=horizontal.set, yscrollcommand=vertical.set)
        self.canvas.grid(row=0, column=0, sticky="nsew")
        vertical.grid(row=0, column=1, sticky="ns")
        horizontal.grid(row=1, column=0, sticky="ew")
        canvas_frame.rowconfigure(0, weight=1)
        canvas_frame.columnconfigure(0, weight=1)
        self.canvas.bind("<ButtonPress-1>", self._canvas_press)
        self.canvas.bind("<B1-Motion>", self._canvas_motion)
        self.canvas.bind("<ButtonRelease-1>", self._canvas_release)
        self.canvas.bind("<Configure>", lambda _event: self._draw_canvas())

        inspector = ttk.Frame(workspace, padding=8)
        workspace.add(inspector, weight=2)
        ttk.Label(inspector, text="OBJECT INSPECTOR", font=studio_font(self, "ui", 9, "bold")).pack(anchor="w")
        self.inspector_tabs = ttk.Notebook(inspector)
        self.inspector_tabs.pack(fill="both", expand=True, pady=(8, 0))
        properties_tab = ttk.Frame(self.inspector_tabs, padding=8)
        events_tab = ttk.Frame(self.inspector_tabs, padding=8)
        theme_tab = ttk.Frame(self.inspector_tabs, padding=8)
        self.inspector_tabs.add(properties_tab, text="Properties")
        self.inspector_tabs.add(events_tab, text="Events")
        self.inspector_tabs.add(theme_tab, text="Theme")

        self._build_properties_tab(properties_tab)
        self._build_events_tab(events_tab)
        self._build_theme_tab(theme_tab)

        status = ttk.Label(self, textvariable=self._status_var, anchor="w", padding=(10, 5))
        status.pack(fill="x")

    def _build_properties_tab(self, parent: ttk.Frame) -> None:
        fields = (
            ("text", "Caption"),
            ("x", "X"),
            ("y", "Y"),
            ("width", "Width"),
            ("height", "Height"),
            ("min_width", "Min width"),
            ("min_height", "Min height"),
            ("max_width", "Max width"),
            ("max_height", "Max height"),
            ("gap", "Child gap"),
            ("grid_columns", "Grid columns"),
        )
        for key, label in fields:
            line = ttk.Frame(parent)
            line.pack(fill="x", pady=3)
            ttk.Label(line, text=label, width=13).pack(side="left")
            variable = tk.StringVar()
            self._property_vars[key] = variable
            ttk.Entry(line, textvariable=variable).pack(side="left", fill="x", expand=True)
        line = ttk.Frame(parent)
        line.pack(fill="x", pady=4)
        ttk.Label(line, text="Layout", width=13).pack(side="left")
        self._layout_var = tk.StringVar(value="absolute")
        ttk.Combobox(
            line, textvariable=self._layout_var, state="readonly",
            values=("absolute", "horizontal", "vertical", "grid", "dock", "flow"),
        ).pack(side="left", fill="x", expand=True)
        line = ttk.Frame(parent)
        line.pack(fill="x", pady=4)
        ttk.Label(line, text="Dock edge", width=13).pack(side="left")
        self._dock_var = tk.StringVar(value="none")
        ttk.Combobox(
            line, textvariable=self._dock_var, state="readonly",
            values=("none", "left", "right", "top", "bottom", "fill"),
        ).pack(side="left", fill="x", expand=True)
        self._visible_var = tk.BooleanVar(value=True)
        self._enabled_var = tk.BooleanVar(value=True)
        ttk.Checkbutton(parent, text="Visible", variable=self._visible_var).pack(anchor="w", pady=2)
        ttk.Checkbutton(parent, text="Enabled", variable=self._enabled_var).pack(anchor="w", pady=2)
        ttk.Button(parent, text="Apply properties", command=self.apply_properties).pack(fill="x", pady=(10, 4))
        ttk.Button(parent, text="Duplicate component", command=self.duplicate_selected).pack(fill="x", pady=4)
        ttk.Button(parent, text="Delete component", command=self.delete_selected).pack(fill="x", pady=4)
        ttk.Label(
            parent, text="Canvas: drag to move, drag the lower-right handle to resize.",
            wraplength=230,
        ).pack(anchor="w", pady=(12, 0))

    def _build_events_tab(self, parent: ttk.Frame) -> None:
        ttk.Label(parent, text="EVENT DESIGNER", font=studio_font(self, "ui", 9, "bold")).pack(anchor="w")
        ttk.Label(parent, text="Supported event").pack(anchor="w", pady=(12, 3))
        self._event_action_var = tk.StringVar(value="")
        ttk.Combobox(
            parent, textvariable=self._event_action_var, state="readonly",
            values=("", "show-message", "close-window"),
        ).pack(fill="x")
        ttk.Label(parent, text="Message shown by the native action").pack(anchor="w", pady=(12, 3))
        self._event_message_var = tk.StringVar()
        ttk.Entry(parent, textvariable=self._event_message_var).pack(fill="x")
        ttk.Button(parent, text="Apply event binding", command=self.apply_event).pack(fill="x", pady=(10, 4))
        ttk.Label(
            parent,
            text="Bindings are explicit and allowlisted. Generated apps do not execute arbitrary shell commands or source snippets.",
            wraplength=230,
        ).pack(anchor="w", pady=(12, 0))

    def _build_theme_tab(self, parent: ttk.Frame) -> None:
        ttk.Label(parent, text="THEME STUDIO", font=studio_font(self, "ui", 9, "bold")).pack(anchor="w")
        for key, label in (
            ("canvas", "Canvas"), ("surface", "Surface"), ("text", "Text"),
            ("muted", "Muted"), ("accent", "Accent"), ("border", "Border"),
            ("button_text", "Button text"),
        ):
            line = ttk.Frame(parent)
            line.pack(fill="x", pady=4)
            ttk.Label(line, text=label, width=12).pack(side="left")
            variable = tk.StringVar(value=self.project["theme"][key])
            self._theme_vars[key] = variable
            entry = ttk.Entry(line, textvariable=variable, width=10)
            entry.pack(side="left", fill="x", expand=True)
            self._theme_entries[key] = entry
            ttk.Button(line, text="…", width=3, command=lambda field=key: self.choose_theme_color(field)).pack(side="left", padx=(4, 0))
        ttk.Button(parent, text="Apply theme", command=self.apply_theme).pack(fill="x", pady=(10, 4))
        ttk.Button(parent, text="Reset theme", command=self.reset_theme).pack(fill="x", pady=4)
        ttk.Label(
            parent, text="Semantic colors are saved with the project and embedded in generated applications.",
            wraplength=230,
        ).pack(anchor="w", pady=(12, 0))

    def _filter_palette(self, *_args: object) -> None:
        query = self._component_filter.get().strip().casefold()
        self.palette_tree.delete(*self.palette_tree.get_children(""))
        for group, names in PALETTE_GROUPS.items():
            matches = [name for name in names if query in name.casefold()]
            if not matches:
                continue
            parent = self.palette_tree.insert("", "end", text=group, open=True)
            for name in matches:
                self.palette_tree.insert(parent, "end", iid=f"component:{name}", text=name)

    def _palette_select(self, _event: tk.Event | None = None) -> None:
        selection = self.palette_tree.selection()
        if selection and selection[0].startswith("component:"):
            self._drag_component = selection[0].split(":", 1)[1]
            self._status_var.set(f"Selected {self._drag_component} · drag it onto the canvas")

    def _palette_press(self, event: tk.Event) -> None:
        row = self.palette_tree.identify_row(event.y)
        if row.startswith("component:"):
            self._drag_component = row.split(":", 1)[1]

    def _palette_release(self, event: tk.Event) -> None:
        if not self._drag_component:
            return
        widget = self.winfo_containing(event.x_root, event.y_root)
        if widget is not self.canvas:
            self._drag_component = None
            return
        x = self.canvas.canvasx(event.x_root - self.canvas.winfo_rootx()) / self._scale
        y = self.canvas.canvasy(event.y_root - self.canvas.winfo_rooty()) / self._scale
        self.add_component(self._drag_component, x, y)
        self._drag_component = None

    def _absolute_frames(self) -> dict[int, tuple[float, float, float, float]]:
        return resolve_project_layout(self.project)

    def _render_all(self) -> None:
        self._draw_canvas()
        self._refresh_inspector()
        self._update_status()
        self._update_window_title()

    def _update_window_title(self) -> None:
        title = self.project.get("metadata", {}).get("title", "Untitled Reaper Application")
        dirty = self.project != self._saved_snapshot

    def confirm_close(self) -> bool:
        if self.project == self._saved_snapshot:
            return True
        choice = messagebox.askyesnocancel(
            "Unsaved RGUI project",
            "Save changes before closing Reaper Studio?",
            parent=self,
        )
        if choice is None:
            return False
        return not choice or self.save_project_dialog()

    def _close_window(self) -> None:
        if self.confirm_close():
            self.host.show_ide()

    def _draw_canvas(self) -> None:
        if not hasattr(self, "canvas"):
            return
        self.canvas.delete("all")
        self._node_canvas_boxes.clear()
        viewport = self.project["viewport"]
        width = float(viewport["width"])
        height = float(viewport["height"])
        available_width = max(300, self.canvas.winfo_width() - 24)
        available_height = max(240, self.canvas.winfo_height() - 24)
        self._scale = min(1.0, available_width / width, available_height / height)
        if self._scale <= 0:
            self._scale = 1.0
        root_box = (10, 10, 10 + width * self._scale, 10 + height * self._scale)
        canvas_width = max(available_width, root_box[2] + 20)
        canvas_height = max(available_height, root_box[3] + 20)
        self.canvas.configure(scrollregion=(0, 0, canvas_width, canvas_height))
        theme = self.project["theme"]
        self.canvas.configure(background=theme["canvas"])
        self.canvas.create_rectangle(*root_box, fill=theme["canvas"], outline=theme["border"], width=2, tags=("root",))
        self.canvas.create_text(
            root_box[0] + 14, root_box[1] + 12, anchor="nw",
            text=self.project.get("metadata", {}).get("title", "RGUI Application"),
            fill=theme["muted"], font=studio_font(self, "ui", max(8, int(10 * self._scale))),
        )
        # The canvas grid is a visual aid and never becomes a serialized component.
        if self._snap_enabled.get():
            grid = max(3, int(self._current_snap_step() * self._scale))
        else:
            grid = max(12, int(20 * self._scale))
        for x in range(int(root_box[0] + grid), int(root_box[2]), grid):
            self.canvas.create_line(x, root_box[1], x, root_box[3], fill=theme["border"], dash=(1, 6))
        for y in range(int(root_box[1] + grid), int(root_box[3]), grid):
            self.canvas.create_line(root_box[0], y, root_box[2], y, fill=theme["border"], dash=(1, 6))

        absolute_frames = self._absolute_frames()
        for node in self.project["nodes"]:
            if node["id"] == self.project["root_id"] or not node.get("visible", True):
                continue
            absolute = absolute_frames.get(node["id"])
            if absolute is None:
                continue
            x, y, w, h = absolute
            left = root_box[0] + x * self._scale
            top = root_box[1] + y * self._scale
            right = left + w * self._scale
            bottom = top + h * self._scale
            self._node_canvas_boxes[node["id"]] = (left, top, right, bottom)
            selected = node["id"] == self.selected_id
            container = node["component"] in {
                "panel", "card", "group_box", "stack", "split_view", "scroll_view",
                "tabs", "dialog", "modal_dialog", "application_window", "desktop",
                "desktop_shell", "control_panel", "settings_page", "file_browser",
            }
            fill = theme["surface"] if container else theme["accent"]
            outline = theme["accent"] if selected else theme["border"]
            self.canvas.create_rectangle(
                left, top, right, bottom, fill=fill, outline=outline,
                width=2 if selected else 1,
            )
            label = node.get("text") or node["component"]
            text_color = theme["text"] if container else theme["button_text"]
            if node.get("on_click"):
                label = f"{label}  ·  {node['on_click']}"
            self.canvas.create_text(
                left + 8, top + max(5, 8 * self._scale), anchor="nw",
                text=label, fill=text_color,
                font=studio_font(self, "ui", max(7, int(9 * self._scale))),
                width=max(10, right - left - 16),
            )
            if selected:
                handle = 7
                self.canvas.create_rectangle(
                    right - handle, bottom - handle, right + handle, bottom + handle,
                    fill=theme["accent"], outline=theme["text"],
                )
        self.canvas.create_text(
            root_box[0] + 12, root_box[3] + 12, anchor="nw",
            text=f"{int(width)} × {int(height)} · zoom {self._scale:.2f}×",
            fill=theme["muted"],
        )

    def _canvas_press(self, event: tk.Event) -> None:
        x = self.canvas.canvasx(event.x)
        y = self.canvas.canvasy(event.y)
        resize_id: int | None = None
        if self.selected_id in self._node_canvas_boxes:
            left, top, right, bottom = self._node_canvas_boxes[self.selected_id]
            if abs(x - right) <= 11 and abs(y - bottom) <= 11:
                resize_id = self.selected_id
        target: int | None = resize_id
        mode = "resize" if resize_id else "move"
        if target is None:
            for node in reversed(self.project["nodes"]):
                node_id = node["id"]
                if node_id not in self._node_canvas_boxes:
                    continue
                left, top, right, bottom = self._node_canvas_boxes[node_id]
                if left <= x <= right and top <= y <= bottom:
                    target = node_id
                    break
        if target is None:
            self.selected_id = None
            self._drag_state = None
            self._render_all()
            return
        self.selected_id = target
        node = self._find_node(target)
        frame = node["frame"]
        self._drag_state = {
            "id": target,
            "mode": mode,
            "start_x": x,
            "start_y": y,
            "original": copy.deepcopy(frame),
            "moved": False,
        }
        self._refresh_inspector()
        self._draw_canvas()

    def _canvas_motion(self, event: tk.Event) -> None:
        if not self._drag_state:
            return
        x = self.canvas.canvasx(event.x)
        y = self.canvas.canvasy(event.y)
        dx = (x - float(self._drag_state["start_x"])) / self._scale
        dy = (y - float(self._drag_state["start_y"])) / self._scale
        original = self._drag_state["original"]
        assert isinstance(original, dict)
        node = self._find_node(int(self._drag_state["id"]))
        frame = node["frame"]
        snap_step = self._current_snap_step() if self._snap_enabled.get() else 0
        if self._drag_state["mode"] == "resize":
            width = float(original["width"]) + dx
            height = float(original["height"]) + dy
            if snap_step:
                width = snap_coordinate(width, snap_step)
                height = snap_coordinate(height, snap_step)
            frame["width"] = max(
                float(node["min_width"]),
                min(float(node["max_width"]), width),
            )
            frame["height"] = max(
                float(node["min_height"]),
                min(float(node["max_height"]), height),
            )
        else:
            left = float(original["x"]) + dx
            top = float(original["y"]) + dy
            if snap_step:
                left = snap_coordinate(left, snap_step)
                top = snap_coordinate(top, snap_step)
            frame["x"] = max(-1000000, min(1000000, left))
            frame["y"] = max(-1000000, min(1000000, top))
        self._drag_state["moved"] = abs(dx) > 0 or abs(dy) > 0
        self._draw_canvas()

    def _canvas_release(self, _event: tk.Event) -> None:
        drag = self._drag_state
        if drag and drag["moved"]:
            node = self._find_node(int(drag["id"]))
            original = drag["original"]
            assert isinstance(original, dict)
            try:
                validate_project(self.project)
                resolve_project_layout(self.project)
            except GuiBuilderProjectError as exc:
                node["frame"].update(original)
                self._status_var.set(f"Geometry rejected; original frame restored: {exc}")
            else:
                self.history.record()
                self.history.replace(self.project, record=False)
                self._status_var.set("Component geometry changed · undo available")
        self._drag_state = None
        self._refresh_inspector()
        self._draw_canvas()

    def _current_snap_step(self) -> int:
        try:
            value = int(self._snap_step.get())
        except (TypeError, ValueError, tk.TclError):
            value = 8
        return max(1, min(256, value))

    def _find_node(self, node_id: int) -> dict[str, object]:
        for node in self.project["nodes"]:
            if node["id"] == node_id:
                return node
        raise GuiBuilderProjectError(f"component {node_id} does not exist")

    def _selected_node(self) -> dict[str, object] | None:
        if self.selected_id is None:
            return None
        try:
            return self._find_node(self.selected_id)
        except GuiBuilderProjectError:
            return None

    def _next_id(self) -> int:
        return max((node["id"] for node in self.project["nodes"]), default=0) + 1

    def add_component(self, component: str, x: float, y: float) -> None:
        if component not in COMPONENT_NAMES or component == "application_window":
            return
        if len(self.project["nodes"]) >= 128:
            messagebox.showwarning("RGUI capacity", "A project supports at most 128 components.", parent=self)
            return
        parent = self._selected_node()
        if not parent or parent["component"] not in CONTAINER_COMPONENTS:
            parent = next(n for n in self.project["nodes"] if n["id"] == self.project["root_id"])
        dimensions = COMPONENT_DIMENSIONS[component]
        parent_id = int(parent["id"])
        parent_frame = self._absolute_frames()[parent_id]
        new_node = {
            "id": self._next_id(),
            "parent_id": parent_id,
            "component": component,
            "layout": "absolute",
            "frame": {
                "x": max(0, min(parent_frame[2] - 32, x - parent_frame[0])),
                "y": max(0, min(parent_frame[3] - 28, y - parent_frame[1])),
                "width": dimensions[0],
                "height": dimensions[1],
            },
            "min_width": min(24.0, dimensions[0]),
            "min_height": min(20.0, dimensions[1]),
            "max_width": 1000000,
            "max_height": 1000000,
            "gap": 0,
            "grid_columns": 0,
            "dock_edge": "left" if parent["layout"] == "dock" else "none",
            "visible": True,
            "enabled": True,
            "text": component.replace("_", " ").title() if component in {"button", "label"} else "",
            "on_click": "",
            "event_message": "",
        }
        self._change(lambda: self.project["nodes"].append(new_node))
        self.selected_id = int(new_node["id"])
        self._render_all()
        self._status_var.set(f"Added {component} · id {self.selected_id}")

    def _change(self, mutation) -> None:
        self.history.record()
        mutation()
        try:
            validate_project(self.project)
            resolve_project_layout(self.project)
        except Exception:
            previous = self.history.undo()
            if previous is not None:
                self.project = previous
            raise
        self.history.replace(self.project, record=False)

    def apply_properties(self) -> None:
        node = self._selected_node()
        if node is None:
            return
        try:
            values = {key: value.get() for key, value in self._property_vars.items()}
            numeric = {
                key: float(values[key])
                for key in ("x", "y", "width", "height", "min_width", "min_height",
                            "max_width", "max_height", "gap")
            }
            for key, number in numeric.items():
                if not math.isfinite(number):
                    raise ValueError(f"{key} must be finite")
            grid_columns = int(values["grid_columns"])
            candidate = copy.deepcopy(node)
            candidate["text"] = values["text"]
            candidate["frame"].update({
                "x": numeric["x"], "y": numeric["y"],
                "width": numeric["width"], "height": numeric["height"],
            })
            for key in ("min_width", "min_height", "max_width", "max_height", "gap"):
                candidate[key] = numeric[key]
            candidate["grid_columns"] = grid_columns
            candidate["layout"] = self._layout_var.get()
            candidate["dock_edge"] = self._dock_var.get()
            candidate["visible"] = bool(self._visible_var.get())
            candidate["enabled"] = bool(self._enabled_var.get())
            previous_layout = node["layout"]
            def mutation() -> None:
                node.clear()
                node.update(candidate)
                for child in self.project["nodes"]:
                    if child["parent_id"] != node["id"]:
                        continue
                    if candidate["layout"] == "dock" and child.get("dock_edge", "none") == "none":
                        child["dock_edge"] = "left"
                    elif previous_layout == "dock" and candidate["layout"] != "dock":
                        child["dock_edge"] = "none"
            self._change(mutation)
        except (ValueError, GuiBuilderProjectError) as exc:
            messagebox.showerror("Invalid component properties", str(exc), parent=self)
            return
        self._render_all()
        self._status_var.set(f"Updated component {self.selected_id}")

    def apply_event(self) -> None:
        node = self._selected_node()
        if node is None:
            return
        action = self._event_action_var.get()
        message = self._event_message_var.get()
        candidate = copy.deepcopy(node)
        candidate["on_click"] = action
        candidate["event_message"] = message
        def mutation() -> None:
            node.clear()
            node.update(candidate)
        try:
            self._change(mutation)
        except GuiBuilderProjectError as exc:
            messagebox.showerror("Event binding rejected", str(exc), parent=self)
            return
        self._render_all()
        self._status_var.set("Event binding stored")

    def choose_theme_color(self, key: str) -> None:
        selected = colorchooser.askcolor(self._theme_vars[key].get(), parent=self)
        if selected and selected[1]:
            self._theme_vars[key].set(selected[1].upper())

    def apply_theme(self) -> None:
        candidate = {key: variable.get() for key, variable in self._theme_vars.items()}
        try:
            project_theme = copy.deepcopy(self.project["theme"])
            project_theme.update(candidate)
            def mutation() -> None:
                self.project["theme"] = project_theme
            self._change(mutation)
        except GuiBuilderProjectError as exc:
            messagebox.showerror("Theme rejected", str(exc), parent=self)
            return
        self._render_all()
        self._status_var.set("Theme tokens applied")

    def reset_theme(self) -> None:
        def mutation() -> None:
            self.project["theme"] = copy.deepcopy(DEFAULT_THEME)
        self._change(mutation)
        for key, variable in self._theme_vars.items():
            variable.set(self.project["theme"][key])
        self._render_all()

    def _refresh_inspector(self) -> None:
        node = self._selected_node()
        if node is None:
            self._selected_label.set("Nothing selected")
            for key, variable in self._property_vars.items():
                variable.set("")
            self._event_action_var.set("")
            self._event_message_var.set("")
            self._layout_var.set("absolute")
            self._dock_var.set("none")
            self._visible_var.set(True)
            self._enabled_var.set(True)
            return
        self._selected_label.set(f"{node['component']} · #{node['id']}")
        frame = node["frame"]
        values = {
            "text": node.get("text", ""),
            "x": frame["x"], "y": frame["y"],
            "width": frame["width"], "height": frame["height"],
            "min_width": node["min_width"], "min_height": node["min_height"],
            "max_width": node["max_width"], "max_height": node["max_height"],
            "gap": node.get("gap", 0), "grid_columns": node.get("grid_columns", 0),
        }
        for key, variable in self._property_vars.items():
            variable.set(str(values[key]))
        self._layout_var.set(str(node["layout"]))
        self._dock_var.set(str(node.get("dock_edge", "none")))
        self._visible_var.set(bool(node.get("visible", True)))
        self._enabled_var.set(bool(node.get("enabled", True)))
        self._event_action_var.set(str(node.get("on_click", "")))
        self._event_message_var.set(str(node.get("event_message", "")))

    def _update_status(self) -> None:
        self._title_var.set(self.project.get("metadata", {}).get("title", "RGUI Application"))

    def undo(self) -> None:
        restored = self.history.undo()
        if restored is not None:
            self.project = restored
            if self.selected_id and not any(n["id"] == self.selected_id for n in self.project["nodes"]):
                self.selected_id = None
            self._render_all()
            self._status_var.set("Undo")
    
    def redo(self) -> None:
        restored = self.history.redo()
        if restored is not None:
            self.project = restored
            self._render_all()
            self._status_var.set("Redo")

    def duplicate_selected(self) -> None:
        selected = self._selected_node()
        if selected is None or selected["id"] == self.project["root_id"]:
            return
        clone = copy.deepcopy(selected)
        clone["id"] = self._next_id()
        clone["frame"]["x"] = min(1000000, float(clone["frame"]["x"]) + 24)
        clone["frame"]["y"] = min(1000000, float(clone["frame"]["y"]) + 24)
        clone["text"] = (clone.get("text") or clone["component"]).strip()
        self._change(lambda: self.project["nodes"].append(clone))
        self.selected_id = clone["id"]
        self._render_all()

    def delete_selected(self) -> None:
        selected = self._selected_node()
        if selected is None or selected["id"] == self.project["root_id"]:
            return
        doomed = {selected["id"]}
        changed = True
        while changed:
            changed = False
            for node in self.project["nodes"]:
                if node["parent_id"] in doomed and node["id"] not in doomed:
                    doomed.add(node["id"])
                    changed = True
        self._change(lambda: self.project.__setitem__(
            "nodes", [node for node in self.project["nodes"] if node["id"] not in doomed]
        ))
        self.selected_id = None
        self._render_all()

    def new_document(self) -> None:
        if not messagebox.askyesno("New RGUI project", "Replace the current design with a new project?", parent=self):
            return
        self.project = new_project()
        self.history = ProjectHistory(self.project)
        self._saved_snapshot = copy.deepcopy(self.project)
        self.project_path = None
        self.selected_id = None
        self._render_all()

    def import_legacy_flow_dialog(self) -> None:
        path = filedialog.askopenfilename(
            parent=self,
            title="Import legacy Flow UI source",
            filetypes=(("Legacy Reaper Flow UI", "*.rpr"), ("All files", "*.*")),
        )
        if not path:
            return
        if self.project != self._saved_snapshot:
            choice = messagebox.askyesnocancel(
                "Unsaved RGUI project",
                "Save current changes before importing another design?",
                parent=self,
            )
            if choice is None:
                return
            if choice and not self.save_project_dialog():
                return
        source_path = Path(path)
        try:
            from .gui_builder_flow_import import import_flow_file
            project = import_flow_file(source_path, write=False)
        except (OSError, ValueError) as exc:
            messagebox.showerror("Cannot import legacy Flow UI", str(exc), parent=self)
            return

        self.project = copy.deepcopy(project)
        self.history = ProjectHistory(self.project)
        self._saved_snapshot = {}
        self.project_path = source_path.with_suffix(".rgui.json")
        self.selected_id = None
        title = project.get("metadata", {}).get("title", "Reaper Application")
        self.title(f"{title} · RGUI Studio")
        self._render_all()
        self._status_var.set(
            f"Imported {source_path.name} · Save to create {self.project_path.name}"
        )

    def open_project_dialog(self) -> None:
        path = filedialog.askopenfilename(
            parent=self, title="Open RGUI project",
            filetypes=(("RGUI projects", "*.rgui.json"), ("JSON files", "*.json"), ("All files", "*.*")),
        )
        if path:
            self.open_project(path)

    def open_project(self, path: str | Path) -> None:
        try:
            project = load_project(path)
        except GuiBuilderProjectError as exc:
            messagebox.showerror("Cannot open RGUI project", str(exc), parent=self)
            return
        self.project = copy.deepcopy(project)
        self.history = ProjectHistory(self.project)
        self._saved_snapshot = copy.deepcopy(self.project)
        self.project_path = Path(path)
        self.selected_id = None
        title = project.get("metadata", {}).get("title", "RGUI Application")
        self._render_all()
        self._status_var.set(f"Opened {self.project_path}")

    def save_project_dialog(self) -> bool:
        path = self.project_path
        if path is None:
            chosen = filedialog.asksaveasfilename(
                parent=self, title="Save RGUI project",
                defaultextension=".rgui.json",
                filetypes=(("RGUI projects", "*.rgui.json"), ("JSON files", "*.json")),
            )
            if not chosen:
                return False
            path = Path(chosen)
        try:
            self.project["metadata"]["title"] = self._title_var.get() or "Reaper Application"
            save_project(self.project, path)
        except (OSError, GuiBuilderProjectError) as exc:
            messagebox.showerror("Cannot save RGUI project", str(exc), parent=self)
            return False
        self.project_path = Path(path)
        self._saved_snapshot = copy.deepcopy(self.project)
        self._render_all()
        self._status_var.set(f"Saved {self.project_path}")
        return True

    def _replace_with_imported_project(
        self, project: dict[str, Any], status: str
    ) -> None:
        self.project = copy.deepcopy(project)
        self.history = ProjectHistory(self.project)
        # The imported design is not yet saved as an RGUI project.
        self._saved_snapshot = {}
        self.project_path = None
        self.selected_id = None
        self._render_all()
        self._status_var.set(status)

    def load_selected_preset(self) -> None:
        declarations = {
            "Studio HUD": "studio",
            "VentuSample Deck": "deck",
            "Potreby HUD": "fighters",
        }
        declaration = declarations.get(self._preset_var.get())
        if declaration is None:
            messagebox.showerror("RGUI preset", "Choose a known starter preset.", parent=self)
            return
        if self.project != self._saved_snapshot and not messagebox.askyesno(
            "Replace current design",
            "Discard the current unsaved changes and load this preset?",
            parent=self,
        ):
            return
        preset_path = Path(__file__).with_name("gui_builder_presets.rpr")
        try:
            project = load_rpr_project(preset_path, declaration)
        except (GuiBuilderRprError, GuiBuilderProjectError, OSError) as exc:
            messagebox.showerror("Preset load failed", str(exc), parent=self)
            return
        self._replace_with_imported_project(
            project, f"Loaded {self._preset_var.get()} · save as .rgui.json or export .rpr"
        )

    def import_rpr_dialog(self) -> None:
        chosen = filedialog.askopenfilename(
            parent=self, title="Import a Reaper GUI declaration",
            filetypes=(("Reaper source", "*.rpr"), ("All files", "*.*")),
        )
        if not chosen:
            return
        try:
            source = Path(chosen).read_text(encoding="utf-8")
            declarations = parse_rpr_declarations(source, chosen)
        except (OSError, UnicodeError, GuiBuilderRprError) as exc:
            messagebox.showerror("Cannot inspect .rpr source", str(exc), parent=self)
            return
        if not declarations:
            messagebox.showerror("Import .rpr", "No immutable data declarations were found.", parent=self)
            return
        default_name = next(iter(declarations))
        declaration = simpledialog.askstring(
            "Import .rpr",
            "Declaration name to import:",
            initialvalue=default_name,
            parent=self,
        )
        if declaration is None:
            return
        try:
            project = load_rpr_project(chosen, declaration.strip())
        except (GuiBuilderRprError, GuiBuilderProjectError, OSError) as exc:
            messagebox.showerror("Import failed", str(exc), parent=self)
            return
        if self.project != self._saved_snapshot and not messagebox.askyesno(
            "Replace current design",
            "Discard the current unsaved changes and import this declaration?",
            parent=self,
        ):
            return
        self._replace_with_imported_project(project, f"Imported {declaration.strip()} from {chosen}")

    def export_rpr_dialog(self) -> None:
        chosen = filedialog.asksaveasfilename(
            parent=self, title="Export editable Reaper source",
            defaultextension=".rpr",
            filetypes=(("Reaper source", "*.rpr"),),
        )
        if not chosen:
            return
        declaration = simpledialog.askstring(
            "Export .rpr",
            "Name for the immutable project declaration:",
            initialvalue="layout",
            parent=self,
        )
        if declaration is None:
            return
        try:
            destination = save_rpr_project(self.project, chosen, declaration.strip())
        except (OSError, GuiBuilderRprError, GuiBuilderProjectError) as exc:
            messagebox.showerror("RPR export failed", str(exc), parent=self)
            return
        self._status_var.set(f"Exported editable Reaper source: {destination}")

    def show_code_preview(self) -> None:
        try:
            outputs = {
                ".RPR": serialize_rpr_project(self.project, "layout"),
                "C17": generate_app_source(self.project),
                "RGUI JSON": json.dumps(
                    self.project, ensure_ascii=False, indent=2, sort_keys=True
                ) + "\n",
            }
        except (GuiBuilderProjectError, GuiBuilderRprError) as exc:
            messagebox.showerror("Code preview failed", str(exc), parent=self)
            return

        window = tk.Toplevel(self)
        window.title("RGUI Studio · Generated source")
        window.geometry("980x720")
        window.transient(self)
        notebook = ttk.Notebook(window)
        notebook.pack(fill="both", expand=True, padx=8, pady=8)
        for label, content in outputs.items():
            page = ttk.Frame(notebook, padding=6)
            notebook.add(page, text=label)
            toolbar = ttk.Frame(page)
            toolbar.pack(fill="x", pady=(0, 5))
            code_area = ttk.Frame(page)
            code_area.pack(fill="both", expand=True)
            editor = tk.Text(code_area, wrap="none", undo=False)
            vertical = ttk.Scrollbar(code_area, orient="vertical", command=editor.yview)
            horizontal = ttk.Scrollbar(code_area, orient="horizontal", command=editor.xview)
            editor.configure(yscrollcommand=vertical.set, xscrollcommand=horizontal.set)
            editor.grid(row=0, column=0, sticky="nsew")
            vertical.grid(row=0, column=1, sticky="ns")
            horizontal.grid(row=1, column=0, sticky="ew")
            code_area.rowconfigure(0, weight=1)
            code_area.columnconfigure(0, weight=1)
            editor.insert("1.0", content)
            editor.configure(state="disabled")
            ttk.Button(
                toolbar, text="Copy",
                command=lambda text=content: self._copy_preview_text(text),
            ).pack(side="left")

    def _copy_preview_text(self, content: str) -> None:
        self.clipboard_clear()
        self.clipboard_append(content)
        self._status_var.set("Generated source copied to clipboard")

    def export_c(self) -> None:
        path = filedialog.asksaveasfilename(
            parent=self, title="Export native C application source",
            defaultextension=".c", filetypes=(("C source", "*.c"),),
        )
        if not path:
            return
        try:
            source = generate_app_source(self.project)
            Path(path).write_text(source, encoding="utf-8", newline="\n")
        except (OSError, GuiBuilderProjectError) as exc:
            messagebox.showerror("C source export failed", str(exc), parent=self)
            return
        self._status_var.set(f"Generated native app source: {path}")

    def build_executable(self) -> None:
        if self.project_path is None:
            messagebox.showinfo("Build application", "Save the RGUI project before building.", parent=self)
            return
        output = filedialog.asksaveasfilename(
            parent=self, title="Build native Windows application",
            defaultextension=".exe", filetypes=(("Windows application", "*.exe"),),
        )
        if not output:
            return
        repository_root = Path(__file__).resolve().parents[1]
        try:
            result = build_windows_executable(
                self.project, output, repository_root=repository_root
            )
        except (OSError, GuiBuilderProjectError, subprocess.SubprocessError) as exc:
            messagebox.showerror("Native application build failed", str(exc), parent=self)
            return
        self._status_var.set(f"Built {result.executable} with {result.compiler}")
        messagebox.showinfo(
            "Build complete",
            f"Executable created:\n{result.executable}\n\nCompiler: {result.compiler}",
            parent=self,
        )


def main() -> int:
    """Open the RGUI designer as a page in the one Reaper Studio application."""
    import argparse
    from reaper.desktop import ReaperStudio

    parser = argparse.ArgumentParser(prog="reaper-gui-builder", description="Open the Reaper visual GUI Builder.")
    parser.add_argument("project", nargs="?", help="optional .rgui.json project to open")
    args = parser.parse_args()
    root = ReaperStudio()
    root.after_idle(lambda: root.open_gui_builder(args.project))
    root.mainloop()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
