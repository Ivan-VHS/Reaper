"""Native UI Builder for Reaper Studio.

The builder edits a versioned JSON design document and previews it with native
Tk widgets. It is a Studio tool, not a Reaper language grammar extension.
"""
from __future__ import annotations

import copy
import json
from pathlib import Path
import tkinter as tk
from tkinter import filedialog, font as tkfont, messagebox, ttk
from time import perf_counter
from typing import Any

from .ui_theme import apply_studio_surface, fit_studio_window, studio_font

from .ui_theme import contrast_ratio

UI_DOCUMENT_FORMAT = "reaper-studio-ui/v1"
MAX_DOCUMENT_BYTES = 512 * 1024
MAX_COMPONENTS = 250
COMPONENT_TYPES = (
    "status.badge", "input.text", "slider.number", "select.list",
    "switch.toggle", "preset.card", "button",
)
LOCALES = ("ru", "uk", "en")
DEVICE_WIDTHS = {"Desktop": 720, "Tablet": 540, "Mobile": 375}
PRESETS = (
    ("warm_analog", "Warm Analog Console"),
    ("vocal_clarity", "Broadcast Vocal Clarity"),
    ("transparent_flat", "Transparent Mastering"),
)


def default_ui_document() -> dict[str, Any]:
    """Return a useful native-builder starter document."""
    return {
        "format": UI_DOCUMENT_FORMAT,
        "name": "Studio Profile",
        "route": "/profiles/studio-master/edit",
        "locale": "ru",
        "widgets": [
            {
                "id": "w_badge", "type": "status.badge",
                "label": {"ru": "Синхронизация: локально", "uk": "Синхронізація: локально", "en": "Sync: local"},
                "bind": "profile.syncState", "variant": "accent", "min_height": 44, "min_width": 44,
            },
            {
                "id": "w_title", "type": "input.text",
                "label": {"ru": "Название профиля", "uk": "Назва профілю", "en": "Profile title"},
                "bind": "form.title", "placeholder": {"ru": "Введите имя пресета", "uk": "Введіть назву пресету", "en": "Enter preset name"},
                "min_height": 64, "min_width": 44,
            },
            {
                "id": "w_gain", "type": "slider.number",
                "label": {"ru": "Базовый уровень (dB)", "uk": "Базовий рівень (dB)", "en": "Base gain (dB)"},
                "bind": "form.gainDb", "min": -24.0, "max": 12.0, "step": 0.5, "min_height": 76, "min_width": 44,
            },
            {
                "id": "w_preset", "type": "select.list",
                "label": {"ru": "Пресет обработки", "uk": "Пресет обробки", "en": "Processing preset"},
                "bind": "form.presetId", "min_height": 70, "min_width": 44,
            },
            {
                "id": "w_norm", "type": "switch.toggle",
                "label": {"ru": "Авто-нормализация пиков", "uk": "Авто-нормалізація піків", "en": "Auto peak normalization"},
                "bind": "form.autoNormalize", "min_height": 48, "min_width": 44,
            },
            {
                "id": "w_telemetry", "type": "preset.card",
                "label": {"ru": "Телеметрия профиля", "uk": "Телеметрія профілю", "en": "Profile telemetry"},
                "bind": "form.summary", "min_height": 92, "min_width": 44,
            },
            {
                "id": "w_save", "type": "button",
                "label": {"ru": "Сохранить профиль", "uk": "Зберегти профіль", "en": "Save profile"},
                "bind": "form.submit", "variant": "primary", "min_height": 48, "min_width": 44,
            },
        ],
        "form_data": {
            "title": "Studio Master EQ",
            "gainDb": -3.5,
            "presetId": "warm_analog",
            "autoNormalize": True,
        },
    }


def validate_ui_document(document: Any) -> dict[str, Any]:
    """Validate a design document and return a defensive normalized copy."""
    if not isinstance(document, dict):
        raise ValueError("UI document root must be an object")
    if document.get("format") != UI_DOCUMENT_FORMAT:
        raise ValueError(f"unsupported UI document format; expected {UI_DOCUMENT_FORMAT}")
    widgets = document.get("widgets")
    if not isinstance(widgets, list) or len(widgets) > MAX_COMPONENTS:
        raise ValueError(f"widgets must be a list with at most {MAX_COMPONENTS} components")
    result = copy.deepcopy(document)
    seen: set[str] = set()
    for index, widget in enumerate(result["widgets"]):
        if not isinstance(widget, dict):
            raise ValueError(f"widget {index + 1} must be an object")
        identifier = widget.get("id")
        kind = widget.get("type")
        if not isinstance(identifier, str) or not identifier or len(identifier) > 80:
            raise ValueError(f"widget {index + 1} has an invalid id")
        if identifier in seen:
            raise ValueError(f"duplicate widget id: {identifier}")
        seen.add(identifier)
        if kind not in COMPONENT_TYPES:
            raise ValueError(f"unsupported native component type: {kind!r}")
        labels = widget.get("label")
        if not isinstance(labels, dict):
            raise ValueError(f"{identifier}: label must be a locale map")
        for locale in LOCALES:
            value = labels.get(locale, "")
            if not isinstance(value, str) or len(value) > 240:
                raise ValueError(f"{identifier}: label.{locale} must be text up to 240 characters")
        height = widget.get("min_height", 44)
        if isinstance(height, bool) or not isinstance(height, (int, float)) or not 1 <= height <= 512:
            raise ValueError(f"{identifier}: min_height must be between 1 and 512")
        widget["min_height"] = int(height)
        width = widget.get("min_width", 44)
        if isinstance(width, bool) or not isinstance(width, (int, float)) or not 1 <= width <= 512:
            raise ValueError(f"{identifier}: min_width must be between 1 and 512")
        widget["min_width"] = int(width)
        if kind == "slider.number":
            low, high = widget.get("min", 0), widget.get("max", 100)
            if isinstance(low, bool) or isinstance(high, bool) or not isinstance(low, (int, float)) or not isinstance(high, (int, float)) or low >= high:
                raise ValueError(f"{identifier}: slider minimum must be below its maximum")
    result["name"] = str(result.get("name", "Untitled UI"))[:120]
    result["route"] = str(result.get("route", "/"))[:240]
    result["locale"] = result.get("locale") if result.get("locale") in LOCALES else "ru"
    if not isinstance(result.get("form_data"), dict):
        result["form_data"] = {}
    return result


def add_ui_component(document: dict[str, Any], component_type: str) -> dict[str, Any]:
    """Append one safe default component and return it."""
    if component_type not in COMPONENT_TYPES:
        raise ValueError(f"unsupported component type: {component_type}")
    normalized = validate_ui_document(document)
    if len(normalized["widgets"]) >= MAX_COMPONENTS:
        raise ValueError(f"UI document is limited to {MAX_COMPONENTS} components")
    base = {
        "id": f"w_{len(normalized['widgets']) + 1}",
        "type": component_type,
        "label": {"ru": component_type, "uk": component_type, "en": component_type},
        "bind": "",
        "min_height": 48,
        "min_width": 44,
        "variant": "default",
    }
    occupied = {item["id"] for item in normalized["widgets"]}
    suffix = 2
    original = base["id"]
    while base["id"] in occupied:
        base["id"] = f"{original}_{suffix}"
        suffix += 1
    if component_type == "slider.number":
        base.update({"min": 0.0, "max": 100.0, "step": 1.0, "min_height": 76})
    if component_type == "input.text":
        base["placeholder"] = {"ru": "", "uk": "", "en": ""}
        base["min_height"] = 64
    normalized["widgets"].append(base)
    document.clear()
    document.update(normalized)
    return base


def move_ui_component(document: dict[str, Any], identifier: str, delta: int) -> bool:
    """Move one component up/down without losing stable IDs."""
    normalized = validate_ui_document(document)
    index = next((i for i, item in enumerate(normalized["widgets"]) if item["id"] == identifier), None)
    if index is None:
        return False
    target = index + (-1 if delta < 0 else 1)
    if target < 0 or target >= len(normalized["widgets"]):
        return False
    normalized["widgets"][index], normalized["widgets"][target] = normalized["widgets"][target], normalized["widgets"][index]
    document.clear()
    document.update(normalized)
    return True


def remove_ui_component(document: dict[str, Any], identifier: str) -> bool:
    normalized = validate_ui_document(document)
    kept = [item for item in normalized["widgets"] if item["id"] != identifier]
    if len(kept) == len(normalized["widgets"]):
        return False
    normalized["widgets"] = kept
    document.clear()
    document.update(normalized)
    return True


def load_ui_document(path: Path) -> dict[str, Any]:
    path = Path(path)
    if path.is_symlink() or not path.is_file():
        raise ValueError("UI document must be a regular non-symlink file")
    size = path.stat().st_size
    if size > MAX_DOCUMENT_BYTES:
        raise ValueError(f"UI document exceeds {MAX_DOCUMENT_BYTES} bytes")
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise ValueError(f"cannot read UI document: {error}") from error
    return validate_ui_document(payload)


def save_ui_document(path: Path, document: dict[str, Any]) -> None:
    normalized = validate_ui_document(document)
    payload = json.dumps(normalized, ensure_ascii=False, indent=2) + "\n"
    if len(payload.encode("utf-8")) > MAX_DOCUMENT_BYTES:
        raise ValueError(f"UI document exceeds {MAX_DOCUMENT_BYTES} bytes")
    path = Path(path)
    if path.exists() and path.is_symlink():
        raise ValueError("refusing to overwrite a symlink")
    path.write_text(payload, encoding="utf-8", newline="\n")


class NativeUIBuilder:
    """Native component-tree editor and interactive Tk preview."""

    def __init__(self, parent: tk.Misc, *, host: tk.Misc | None = None) -> None:
        self.parent = parent
        self.window = tk.Toplevel(parent)
        apply_studio_surface(self.window)
        self.window.title("Reaper Studio — Native UI Builder")
        fit_studio_window(self.window, preferred_width=1600, preferred_height=1000,
                          min_width=980, min_height=620, aspect_ratio=16 / 9)
        self.document = default_ui_document()
        self.document_path: Path | None = None
        self._dirty = False
        self.selected_id: str | None = None
        self.locale = tk.StringVar(value="ru")
        self.device = tk.StringVar(value="Desktop")
        self.preview_theme = tk.StringVar(value="light")
        self.mode = tk.StringVar(value="builder")
        self.show_grid = tk.BooleanVar(value=True)
        self.zoom = tk.IntVar(value=100)
        self.form_data = dict(self.document["form_data"])
        self._preview_vars: dict[str, tk.Variable] = {}
        self._property_vars: dict[str, tk.StringVar] = {}
        self._refresh_duration_ms = 0.0
        self._build()
        self.refresh_all()

    def _build(self) -> None:
        root = ttk.Frame(self.window, padding=8)
        root.pack(fill="both", expand=True)
        toolbar = ttk.Frame(root)
        toolbar.pack(fill="x", pady=(0, 7))
        for label, command in (
            ("Новый", self.new_document), ("Открыть UI JSON", self.open_document),
            ("Сохранить", self.save_document), ("Добавить компонент", self.add_selected_component),
            ("Удалить", self.delete_selected), ("Обновить Preview", self.refresh_preview),
            ("Аудит", self.run_audit),
        ):
            ttk.Button(toolbar, text=label, command=command).pack(side="left", padx=(0, 5))
        ttk.Label(toolbar, text="Локальный UI-документ · native Tk widgets").pack(side="right")

        controls = ttk.Frame(root)
        controls.pack(fill="x", pady=(0, 6))
        ttk.Label(controls, text="Locale").pack(side="left")
        locale_box = ttk.Combobox(controls, textvariable=self.locale, values=LOCALES, width=6, state="readonly")
        locale_box.pack(side="left", padx=(4, 12))
        locale_box.bind("<<ComboboxSelected>>", lambda _event: self.refresh_preview())
        ttk.Label(controls, text="Viewport").pack(side="left")
        device_box = ttk.Combobox(controls, textvariable=self.device, values=tuple(DEVICE_WIDTHS), width=10, state="readonly")
        device_box.pack(side="left", padx=(4, 12))
        device_box.bind("<<ComboboxSelected>>", lambda _event: self.refresh_preview())
        ttk.Label(controls, text="Preview").pack(side="left")
        mode_box = ttk.Combobox(controls, textvariable=self.mode, values=("builder", "interactive"), width=12, state="readonly")
        mode_box.pack(side="left", padx=(4, 12))
        mode_box.bind("<<ComboboxSelected>>", lambda _event: self.refresh_preview())
        ttk.Label(controls, text="Theme").pack(side="left")
        theme_box = ttk.Combobox(controls, textvariable=self.preview_theme, values=("light", "dark"), width=8, state="readonly")
        theme_box.pack(side="left", padx=(4, 12))
        theme_box.bind("<<ComboboxSelected>>", lambda _event: self.refresh_preview())
        ttk.Checkbutton(controls, text="Сетка", variable=self.show_grid, command=self.refresh_preview).pack(side="left", padx=5)
        ttk.Label(controls, text="Zoom").pack(side="left", padx=(12, 4))
        tk.Scale(controls, from_=60, to=130, resolution=10, orient="horizontal", length=130,
                 variable=self.zoom, showvalue=True, command=lambda _value: self.refresh_preview()).pack(side="left")

        panes = ttk.Panedwindow(root, orient="horizontal")
        panes.pack(fill="both", expand=True)
        left = ttk.Frame(panes, width=260)
        center = ttk.Frame(panes)
        right = ttk.Frame(panes, width=290)
        panes.add(left, weight=1)
        panes.add(center, weight=4)
        panes.add(right, weight=1)

        ttk.Label(left, text="COMPONENT CATALOG").pack(anchor="w", pady=(0, 5))
        self.catalog = ttk.Treeview(left, columns=("purpose",), show="tree headings", height=8)
        self.catalog.heading("#0", text="Component")
        self.catalog.heading("purpose", text="Native control")
        self.catalog.column("#0", width=130)
        self.catalog.column("purpose", width=105)
        self.catalog.pack(fill="x")
        names = {
            "status.badge": "Status label", "input.text": "Text entry",
            "slider.number": "Numeric scale", "select.list": "Dropdown",
            "switch.toggle": "Checkbox", "preset.card": "Telemetry card",
            "button": "Action button",
        }
        for kind in COMPONENT_TYPES:
            self.catalog.insert("", "end", iid=f"catalog-{kind}", text=kind, values=(names[kind],))
        self.catalog.selection_set("catalog-input.text")
        ttk.Button(left, text="Добавить выбранный", command=self.add_selected_component).pack(fill="x", pady=(5, 10))

        ttk.Label(left, text="LAYER TREE").pack(anchor="w", pady=(0, 5))
        self.layers = ttk.Treeview(left, show="tree", height=14, selectmode="browse")
        self.layers.pack(fill="both", expand=True)
        self.layers.bind("<<TreeviewSelect>>", self.select_layer)
        layer_buttons = ttk.Frame(left)
        layer_buttons.pack(fill="x", pady=(5, 0))
        ttk.Button(layer_buttons, text="↑", width=4, command=lambda: self.move_selected(-1)).pack(side="left")
        ttk.Button(layer_buttons, text="↓", width=4, command=lambda: self.move_selected(1)).pack(side="left", padx=3)
        ttk.Button(layer_buttons, text="Удалить", command=self.delete_selected).pack(side="right")

        ttk.Label(center, text="NATIVE PREVIEW CANVAS").pack(anchor="w", pady=(0, 5))
        preview_area = ttk.Frame(center)
        preview_area.pack(fill="both", expand=True)
        self.preview_canvas = tk.Canvas(preview_area, highlightthickness=1, highlightbackground="#778899")
        horizontal_scroll = ttk.Scrollbar(preview_area, orient="horizontal", command=self.preview_canvas.xview)
        vertical_scroll = ttk.Scrollbar(preview_area, orient="vertical", command=self.preview_canvas.yview)
        self.preview_canvas.configure(
            xscrollcommand=horizontal_scroll.set,
            yscrollcommand=vertical_scroll.set,
        )
        self.preview_canvas.grid(row=0, column=0, sticky="nsew")
        vertical_scroll.grid(row=0, column=1, sticky="ns")
        horizontal_scroll.grid(row=1, column=0, sticky="ew")
        preview_area.grid_rowconfigure(0, weight=1)
        preview_area.grid_columnconfigure(0, weight=1)
        self.preview_canvas.bind("<Configure>", lambda _event: self._draw_grid())
        self.preview_canvas.bind("<Control-MouseWheel>", self._zoom_wheel)

        ttk.Label(right, text="COMPONENT INSPECTOR").pack(anchor="w", pady=(0, 5))
        property_frame = ttk.Frame(right)
        property_frame.pack(fill="both", expand=True)
        fields = (
            ("label_ru", "Label · RU"), ("label_uk", "Label · UK"), ("label_en", "Label · EN"),
            ("bind", "Data binding"), ("placeholder_ru", "Placeholder · RU"),
            ("placeholder_uk", "Placeholder · UK"), ("placeholder_en", "Placeholder · EN"),
            ("minimum", "Slider minimum"), ("maximum", "Slider maximum"),
            ("min_height", "Minimum height (px)"), ("min_width", "Minimum width (px)"),
            ("variant", "Variant"),
        )
        self.property_frame = property_frame
        for key, label in fields:
            ttk.Label(property_frame, text=label).pack(anchor="w", pady=(4, 0))
            variable = tk.StringVar()
            self._property_vars[key] = variable
            entry = ttk.Entry(property_frame, textvariable=variable)
            entry.pack(fill="x")
            entry.bind("<Return>", lambda _event: self.apply_properties())
        ttk.Button(property_frame, text="Применить свойства", command=self.apply_properties).pack(fill="x", pady=8)
        self.selection_status = tk.StringVar(value="Выберите узел дерева")
        ttk.Label(right, textvariable=self.selection_status, wraplength=260).pack(anchor="w", pady=6)

        dock = ttk.Notebook(root)
        dock.pack(fill="x", expand=False, pady=(7, 0))
        form_page = ttk.Frame(dock, padding=7)
        audit_page = ttk.Frame(dock, padding=7)
        flow_page = ttk.Frame(dock, padding=7)
        dock.add(form_page, text="Form State")
        dock.add(audit_page, text="Quality Forge")
        dock.add(flow_page, text="UX Flow")
        self.form_status = tk.StringVar(value="Локальная форма готова")
        ttk.Label(form_page, textvariable=self.form_status).pack(anchor="w")
        form_buttons = ttk.Frame(form_page)
        form_buttons.pack(fill="x")
        ttk.Button(form_buttons, text="Сбросить форму", command=self.reset_form).pack(side="left")
        ttk.Button(form_buttons, text="Проверить форму", command=self.submit_form).pack(side="left", padx=5)
        ttk.Label(form_page, text="Form data хранится в локальном UI-документе; серверная отправка не имитируется.").pack(anchor="w", pady=(4, 0))

        self.audit_output = ScrolledText(audit_page, height=6, wrap="word", state="disabled")
        self.audit_output.pack(fill="both", expand=True)
        self.flow_output = ScrolledText(flow_page, height=6, wrap="word", state="disabled")
        self.flow_output.pack(fill="both", expand=True)
        self.status = tk.StringVar(value="Готово")
        ttk.Label(root, textvariable=self.status, anchor="w").pack(fill="x", pady=(5, 0))

    def _locale_text(self, value: Any) -> str:
        if isinstance(value, dict):
            return str(value.get(self.locale.get(), value.get("en", value.get("ru", ""))))
        return str(value or "")

    def _selected_widget(self) -> dict[str, Any] | None:
        return next((item for item in self.document["widgets"] if item["id"] == self.selected_id), None)

    def refresh_all(self) -> None:
        self.document = validate_ui_document(self.document)
        self.layers.delete(*self.layers.get_children())
        for index, item in enumerate(self.document["widgets"], start=1):
            label = self._locale_text(item["label"])
            self.layers.insert("", "end", iid=item["id"], text=f"{index:02d}  {item['type']}  ·  {label}")
        self.refresh_properties()
        self.refresh_preview()
        self.refresh_flow()

    def refresh_properties(self) -> None:
        widget = self._selected_widget()
        for key, variable in self._property_vars.items():
            if widget is None:
                variable.set("")
                continue
            if key.startswith("label_"):
                variable.set(widget.get("label", {}).get(key[-2:], ""))
            elif key.startswith("placeholder_"):
                variable.set(widget.get("placeholder", {}).get(key[-2:], ""))
            elif key == "minimum":
                variable.set(str(widget.get("min", "")))
            elif key == "maximum":
                variable.set(str(widget.get("max", "")))
            else:
                variable.set(str(widget.get(key, "")))
        self.selection_status.set(f"Selected: {widget['id']} · {widget['type']}" if widget else "Выберите узел дерева")

    def select_layer(self, _event: Any = None) -> None:
        selected = self.layers.selection()
        if not selected:
            return
        self.selected_id = selected[0]
        self.refresh_properties()
        self.refresh_preview()

    def add_selected_component(self) -> None:
        selection = self.catalog.selection()
        if not selection:
            return
        kind = selection[0].removeprefix("catalog-")
        try:
            widget = add_ui_component(self.document, kind)
        except ValueError as error:
            messagebox.showerror("UI Builder", str(error), parent=self.window)
            return
        self.selected_id = widget["id"]
        self._dirty = True
        self.refresh_all()
        self.layers.selection_set(self.selected_id)
        self.status.set(f"Добавлен компонент {kind}")

    def move_selected(self, delta: int) -> None:
        if self.selected_id and move_ui_component(self.document, self.selected_id, delta):
            self._dirty = True
            self.refresh_all()
            self.layers.selection_set(self.selected_id)

    def delete_selected(self) -> None:
        if self.selected_id and remove_ui_component(self.document, self.selected_id):
            self._dirty = True
            self.selected_id = None
            self.refresh_all()
            self.status.set("Компонент удалён")

    def apply_properties(self) -> None:
        widget = self._selected_widget()
        if widget is None:
            return
        try:
            labels = dict(widget.get("label", {}))
            placeholders = dict(widget.get("placeholder", {}))
            for locale in LOCALES:
                labels[locale] = self._property_vars[f"label_{locale}"].get()
                placeholders[locale] = self._property_vars[f"placeholder_{locale}"].get()
            widget["label"] = labels
            widget["bind"] = self._property_vars["bind"].get().strip()
            if widget["type"] == "input.text":
                widget["placeholder"] = placeholders
            if widget["type"] == "slider.number":
                widget["min"] = float(self._property_vars["minimum"].get())
                widget["max"] = float(self._property_vars["maximum"].get())
            widget["min_height"] = int(self._property_vars["min_height"].get())
            widget["min_width"] = int(self._property_vars["min_width"].get())
            widget["variant"] = self._property_vars["variant"].get().strip()[:40]
            self.document = validate_ui_document(self.document)
        except (ValueError, TypeError) as error:
            messagebox.showerror("Invalid component properties", str(error), parent=self.window)
            return
        self._dirty = True
        self.refresh_all()
        self.layers.selection_set(self.selected_id)
        self.status.set("Свойства компонента применены · несохранённые изменения")

    def _draw_grid(self) -> None:
        self.preview_canvas.delete("grid")
        if not self.show_grid.get():
            return
        width = max(1, self.preview_canvas.winfo_width())
        height = max(1, self.preview_canvas.winfo_height())
        for x in range(0, width, 20):
            grid_color = "#E4EBF5" if self.preview_theme.get() == "light" else "#283341"
            self.preview_canvas.create_line(x, 0, x, height, fill=grid_color, tags="grid")
        for y in range(0, height, 20):
            grid_color = "#E4EBF5" if self.preview_theme.get() == "light" else "#283341"
            self.preview_canvas.create_line(0, y, width, y, fill=grid_color, tags="grid")
        self.preview_canvas.tag_lower("grid")

    def refresh_preview(self) -> None:
        started = perf_counter()
        self.preview_canvas.delete("preview")
        previous = getattr(self, "_preview_shell", None)
        if previous is not None:
            try:
                previous.destroy()
            except tk.TclError:
                pass
            self._preview_shell = None
        self._preview_vars.clear()
        theme = self.preview_theme.get()
        if theme == "light":
            colors = {"bg": "#F2F5FA", "fg": "#17243A", "card": "#FFFFFF", "border": "#7C94B4",
                      "accent": "#175FE8", "muted": "#5F6F85"}
        else:
            colors = {"bg": "#0F1720", "fg": "#EEF4F7", "card": "#172532", "border": "#385064",
                      "accent": "#8ABBD2", "muted": "#A6B7C1"}
        width = DEVICE_WIDTHS.get(self.device.get(), 720)
        zoom = self.zoom.get() / 100.0
        self.preview_canvas.configure(scrollregion=(0, 0, int(width * zoom + 70), 1600))
        self._draw_grid()
        shell = tk.Frame(self.preview_canvas, background=colors["border"], padx=1, pady=1)
        shell.configure(width=int(width * zoom), height=1000)
        shell.pack_propagate(False)
        screen = tk.Frame(shell, background=colors["bg"], padx=int(18 * zoom), pady=int(18 * zoom))
        screen.pack(fill="both", expand=True)
        self._preview_shell = shell
        self.preview_canvas.create_window((25, 20), window=shell, anchor="nw", tags="preview")

        header = tk.Frame(screen, background=colors["bg"])
        header.pack(fill="x", pady=(0, int(12 * zoom)))
        tk.Label(header, text=self.document["name"], background=colors["bg"], foreground=colors["fg"],
                 font=studio_font(self.window, "ui", max(8, int(12 * zoom)), "bold")).pack(side="left")
        tk.Label(header, text=self.document["route"], background=colors["bg"], foreground=colors["muted"],
                 font=("Consolas", max(7, int(8 * zoom)))).pack(side="right")

        interactive = self.mode.get() == "interactive"
        for item in self.document["widgets"]:
            block = tk.Frame(screen, background=colors["card"], highlightthickness=1,
                             highlightbackground=colors["border"], padx=int(12 * zoom), pady=int(8 * zoom))
            block.pack(fill="x", pady=(0, int(8 * zoom)))
            block.bind("<Button-1>", lambda event, identifier=item["id"]: self._select_preview(identifier))
            label = self._locale_text(item["label"])
            if item["type"] != "switch.toggle":
                title = tk.Label(block, text=label, anchor="w", background=colors["card"],
                                 foreground=colors["fg"], font=studio_font(self.window, "ui", max(8, int(10 * zoom))))
                title.pack(fill="x")
                title.bind("<Button-1>", lambda event, identifier=item["id"]: self._select_preview(identifier))
            if item["type"] == "status.badge":
                tk.Label(block, text="● Local state", anchor="w", background=colors["card"],
                         foreground=colors["accent"]).pack(anchor="w", pady=(5, 0))
            elif item["type"] == "input.text":
                variable = tk.StringVar(value=str(self.form_data.get("title", "")))
                self._preview_vars[item["id"]] = variable
                entry = tk.Entry(block, textvariable=variable, state="normal" if interactive else "disabled",
                                 relief="solid", bd=1, highlightthickness=1)
                entry.pack(fill="x", pady=(5, 0), ipady=max(2, int(5 * zoom)))
                entry.bind("<FocusOut>", lambda _event: self._capture_form())
                tk.Label(block, text=self._locale_text(item.get("placeholder", {})),
                         background=colors["card"], foreground=colors["muted"],
                         font=studio_font(self.window, "ui", max(7, int(8 * zoom)))).pack(anchor="w")
                entry.bind("<Button-1>", lambda event, identifier=item["id"]: self._select_preview(identifier), add="+")
            elif item["type"] == "slider.number":
                variable = tk.DoubleVar(value=float(self.form_data.get("gainDb", -3.5)))
                self._preview_vars[item["id"]] = variable
                scale = tk.Scale(block, from_=item.get("min", -24), to=item.get("max", 12),
                                 resolution=item.get("step", 0.5), orient="horizontal",
                                 variable=variable, state="normal" if interactive else "disabled",
                                 background=colors["card"], foreground=colors["fg"],
                                 highlightthickness=0, command=lambda _value: self._capture_form())
                scale.pack(fill="x", pady=(3, 0))
            elif item["type"] == "select.list":
                preset_id = str(self.form_data.get("presetId", "warm_analog"))
                preset_name = dict(PRESETS).get(preset_id, preset_id)
                variable = tk.StringVar(value=f"{preset_id} — {preset_name}")
                self._preview_vars[item["id"]] = variable
                combo = ttk.Combobox(block, textvariable=variable,
                                     values=tuple(f"{key} — {name}" for key, name in PRESETS),
                                     state="readonly" if interactive else "disabled")
                combo.pack(fill="x", pady=(5, 0))
                combo.bind("<<ComboboxSelected>>", lambda _event: self._capture_form())
            elif item["type"] == "switch.toggle":
                variable = tk.BooleanVar(value=bool(self.form_data.get("autoNormalize", True)))
                self._preview_vars[item["id"]] = variable
                control = tk.Checkbutton(block, text=label, variable=variable,
                                         state="normal" if interactive else "disabled",
                                         background=colors["card"], foreground=colors["fg"],
                                         activebackground=colors["card"], command=self._capture_form)
                control.pack(anchor="w", pady=(4, 0))
            elif item["type"] == "preset.card":
                gain = self.form_data.get("gainDb", -3.5)
                preset = dict(PRESETS).get(self.form_data.get("presetId", "warm_analog"), "Unknown")
                tk.Label(block, text=f"Gain: {gain} dB    Preset: {preset}",
                         background=colors["card"], foreground=colors["muted"]).pack(anchor="w", pady=(4, 0))
            elif item["type"] == "button":
                button = tk.Button(block, text=label, state="normal" if interactive else "disabled",
                                   command=self.submit_form, background=colors["accent"],
                                   foreground="#FFFFFF", relief="flat", padx=12, pady=max(3, int(5 * zoom)))
                button.pack(fill="x", pady=(5, 0))
            if self.selected_id == item["id"]:
                block.configure(highlightbackground=colors["accent"], highlightthickness=2)
        self._refresh_duration_ms = (perf_counter() - started) * 1000.0
        self._draw_grid()

    def _select_preview(self, identifier: str) -> None:
        self.selected_id = identifier
        self.refresh_properties()
        self.refresh_preview()

    def _capture_form(self) -> None:
        for identifier, variable in self._preview_vars.items():
            widget = next((item for item in self.document["widgets"] if item["id"] == identifier), None)
            if widget is None:
                continue
            if widget["type"] == "input.text":
                self.form_data["title"] = variable.get()
            elif widget["type"] == "slider.number":
                self.form_data["gainDb"] = float(variable.get())
            elif widget["type"] == "select.list":
                selected = str(variable.get()).split(" — ", 1)[0]
                self.form_data["presetId"] = selected
            elif widget["type"] == "switch.toggle":
                self.form_data["autoNormalize"] = bool(variable.get())
        updated = dict(self.form_data)
        if updated != self.document.get("form_data", {}):
            self._dirty = True
        self.document["form_data"] = updated

    def submit_form(self) -> None:
        self._capture_form()
        title = str(self.form_data.get("title", "")).strip()
        try:
            gain = float(self.form_data.get("gainDb", -3.5))
        except (ValueError, TypeError):
            gain = float("nan")
        if len(title) < 2 or len(title) > 48:
            self.form_status.set("Ошибка: название должно содержать от 2 до 48 символов")
            return
        if not -24.0 <= gain <= 12.0:
            self.form_status.set("Ошибка: gain должен быть в диапазоне -24..12 dB")
            return
        self.form_status.set("Локальный черновик проверен и обновлён; сетевой запрос не выполнялся")
        self.document["form_data"] = dict(self.form_data)
        self._dirty = True
        self.status.set("Form validation: PASS · local draft only · unsaved")

    def reset_form(self) -> None:
        self.form_data = dict(default_ui_document()["form_data"])
        self.document["form_data"] = dict(self.form_data)
        self._dirty = True
        self.refresh_preview()
        self.form_status.set("Форма сброшена к значениям по умолчанию")

    def run_audit(self) -> None:
        self._capture_form()
        messages: list[str] = []
        width = DEVICE_WIDTHS.get(self.device.get(), 720)
        available = max(120, width - 72)
        font = ("Segoe UI", 10)
        for item in self.document["widgets"]:
            identifier = item["id"]
            if item.get("min_height", 44) < 44 or item.get("min_width", 44) < 44:
                messages.append(f"WARNING {identifier}: minimum touch target is below 44 × 44 px")
            label = self._locale_text(item.get("label", {}))
            measured = tk.font.Font(self.window, font=font).measure(label)
            if measured > available:
                messages.append(
                    f"WARNING {identifier}: {self.locale.get()} label measures {measured}px; available {available}px"
                )
        theme = "light" if self.preview_theme.get() == "light" else "dark"
        colors = {"light": ("#17212B", "#F8FAFC"), "dark": ("#EEF4F7", "#0F1720")}
        ratio = contrast_ratio(*colors[theme])
        messages.append(f"{'PASS' if ratio >= 4.5 else 'WARNING'} contrast: {ratio:.2f}:1")
        messages.append(f"INFO native preview refresh: {self._refresh_duration_ms:.2f} ms (measurement; not an FPS guarantee)")
        messages.append(f"INFO viewport: {self.device.get()} {width}px · locale: {self.locale.get()}")
        if not messages:
            messages.append("PASS no current builder warnings")
        self.audit_output.configure(state="normal")
        self.audit_output.delete("1.0", "end")
        self.audit_output.insert("1.0", "\n".join(messages))
        self.audit_output.configure(state="disabled")

    def refresh_flow(self) -> None:
        lines = [
            f"Screen: {self.document['name']}",
            f"Route: {self.document['route']}",
            "Entry: current native preview",
            "Transitions: not declared in this UI document",
            "Actions: component form submission validates and updates local draft only",
        ]
        self.flow_output.configure(state="normal")
        self.flow_output.delete("1.0", "end")
        self.flow_output.insert("1.0", "\n".join(lines))
        self.flow_output.configure(state="disabled")

    def _confirm_discard(self) -> bool:
        if not self._dirty:
            return True
        answer = messagebox.askyesnocancel(
            "Unsaved UI document",
            "Save changes to the UI document before continuing?",
            parent=self.window,
        )
        if answer is None:
            return False
        if answer:
            self.save_document()
            return not self._dirty
        return True

    def close(self) -> None:
        if not self._confirm_discard():
            return
        self.window.destroy()
        callback = getattr(self.host, "show_native_workbench", None)
        if callable(callback):
            callback()

    def new_document(self) -> None:
        if not self._confirm_discard():
            return
        self.document = default_ui_document()
        self.form_data = dict(self.document["form_data"])
        self.document_path = None
        self.selected_id = None
        self._dirty = False
        self.refresh_all()
        self.status.set("Создан новый UI-документ")

    def open_document(self) -> None:
        if not self._confirm_discard():
            return
        path = filedialog.askopenfilename(parent=self.window, title="Открыть native UI document",
                                          filetypes=(("Reaper UI JSON", "*.reaper-ui.json *.json"), ("JSON", "*.json")))
        if not path:
            return
        try:
            document = load_ui_document(Path(path))
        except (OSError, ValueError) as error:
            messagebox.showerror("Open UI document", str(error), parent=self.window)
            return
        self.document = document
        self.form_data = dict(document.get("form_data", {}))
        self.document_path = Path(path)
        self._dirty = False
        self.selected_id = document["widgets"][0]["id"] if document["widgets"] else None
        self.locale.set(document.get("locale", "ru"))
        self.refresh_all()
        self.status.set(f"Открыт {Path(path).name}")

    def save_document(self) -> None:
        path = self.document_path
        if path is None:
            selected = filedialog.asksaveasfilename(parent=self.window, title="Сохранить UI document",
                                                    initialfile="studio.reaper-ui.json",
                                                    defaultextension=".reaper-ui.json",
                                                    filetypes=(("Reaper UI JSON", "*.reaper-ui.json"), ("JSON", "*.json")))
            if not selected:
                return
            path = Path(selected)
        self._capture_form()
        self.document["locale"] = self.locale.get()
        self.document["form_data"] = dict(self.form_data)
        try:
            save_ui_document(path, self.document)
        except (OSError, ValueError) as error:
            messagebox.showerror("Save UI document", str(error), parent=self.window)
            return
        self.document_path = path
        self._dirty = False
        self.status.set(f"UI document saved: {path}")

    def _zoom_wheel(self, event: Any) -> str:
        delta = getattr(event, "delta", 0)
        self.zoom.set(max(60, min(130, self.zoom.get() + (10 if delta > 0 else -10))))
        self.refresh_preview()
        return "break"
