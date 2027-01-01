"""Reaper Studio desktop IDE.

Tk widgets stay on the UI thread. Normal program execution and embedded builds
run in workers and report through a queue/after bridge. Debug pauses use the
existing runtime debugger's cooperative hook.
"""
from __future__ import annotations

import hashlib
import hmac
import pprint
import queue
import re
import subprocess
import sys
import threading
import webbrowser
from pathlib import Path
import tkinter as tk
from tkinter import filedialog, font as tkfont, messagebox, simpledialog, ttk
from tkinter.scrolledtext import ScrolledText

from reaper.noo_tah import Runtime as NooTahRuntime
from reaper.embedded import (
    embedded_build_plan,
    embedded_inspect,
    embedded_targets,
    embedded_toolchain,
)
from reaper.errors import ReaperError
from reaper.parser import parse
from reaper.formatter import format_document
from reaper.runtime import Interpreter
from reaper.debugger import DebuggerStopped, RuntimeDebugger
from reaper.plugins import PluginError, PluginManager
from reaper.apps import list_apps as list_builtin_apps
from reaper.ide_support import SOURCE_EXTENSIONS, highlight_spans, iter_project_entries, normalize_diagnostics
from reaper.studio_backend import DocumentSnapshot, ProjectInfo, StudioBackend, StudioBackendError
from reaper.language_service import LanguageService
from reaper.codex66 import export_json as export_codex66_json
from reaper.codex66_ui import Codex66Window
from reaper.ui_motion import DraperyAccent, MotionController, MotionPreferences
from reaper.ui_materials import HardwareButton, TactilePanel
from reaper.ui_theme import apply_theme, apply_ui_theme, set_dpi_awareness, toggle_theme
from reaper.recovery import RecoveryStore, file_digest, text_digest

APP_TITLE = "Reaper Studio · Ivan-VHS"
EDITOR_FONT_MIN = 10
EDITOR_FONT_MAX = 28

# Keep the everyday toolbar small; less frequent commands remain available in
# the keyboard-accessible More menu and the Ctrl+K command palette.
PRIMARY_TOOLBAR_ACTIONS = (
    "new_file", "open_file", "save_file", "check_source", "run_source", "debug_source",
)
MORE_TOOLBAR_ACTIONS = (
    "open_folder", "open_kaskad_workspace", "inspect_ast", "run_node_source",
    "check_node_source", "run_node_debug", "stop_node_source",
    "toggle_breakpoint", "toggle_ui_theme",
)


def bounded_editor_font_size(current: int, delta: int) -> int:
    """Keep editor zoom predictable across high-DPI displays."""
    return max(EDITOR_FONT_MIN, min(EDITOR_FONT_MAX, int(current) + int(delta)))


STARTER = """craft double(value) {
    yield value * 2
}

make values := [1, 2, 3, 4]
emit values :: map(double)
"""


def fit_workspace_16_9(screen_width: int, screen_height: int) -> tuple[int, int, int, int]:
    """Return a centered 16:9 workspace geometry, bounded for UHD displays."""
    if (
        isinstance(screen_width, bool) or not isinstance(screen_width, int) or screen_width <= 0
        or isinstance(screen_height, bool) or not isinstance(screen_height, int) or screen_height <= 0
    ):
        raise ValueError("screen dimensions must be positive integers")

    available_width = min(int(screen_width * 0.82), 2560)
    available_height = min(int(screen_height * 0.82), 1440)
    # Integer multiples preserve the exact 16:9 ratio instead of accumulating rounding drift.
    units = max(40, min(available_width // 16, available_height // 9))
    width = 16 * units
    height = 9 * units
    x = max(0, (screen_width - width) // 2)
    y = max(0, (screen_height - height) // 2)
    return width, height, x, y


def _fit_window_16_9(window: tk.Tk) -> None:
    """Center the IDE in a DPI-aware 16:9 workspace, capped for UHD."""
    window.update_idletasks()
    width, height, x, y = fit_workspace_16_9(
        int(window.winfo_screenwidth()),
        int(window.winfo_screenheight()),
    )
    window.geometry(f"{width}x{height}+{x}+{y}")
    try:
        window.aspect(16, 9, 16, 9)
    except tk.TclError:
        # Some window managers do not support aspect hints; initial geometry stays 16:9.
        pass


class ReaperStudio(tk.Tk):
    def __init__(self) -> None:
        set_dpi_awareness()
        super().__init__()
        if apply_sovereign_theme is not None:
            apply_sovereign_theme(self)
        self.title(APP_TITLE)
        self._shell_layout = load_shell_layout()
        self.geometry("1440x900")
        self.minsize(
            self._shell_layout["window"]["minimum_width"],
            self._shell_layout["window"]["minimum_height"],
        )
        self._theme_name = apply_theme(self, "reaper-studio")
        self._editor_font_size = 14
        self._editor_font = tkfont.Font(self, family="Cascadia Code", size=self._editor_font_size)
        self.plugin_manager = PluginManager()
        self._theme_mode = tk.StringVar(value=self._theme_name)
        self._input_mode = tk.StringVar(value="keyboard")
        self._joystick_window: JoystickStudio | None = None
        self.current_file: Path | None = None
        self.project_root: Path | None = None
        self._studio_backend: StudioBackend | None = None
        self._studio_project: ProjectInfo | None = None
        self._document_snapshot: DocumentSnapshot | None = None
        self.breakpoints: set[int] = set()
        self.debugger: RuntimeDebugger | None = None
        self._debug_wait = False
        self._debug_signal = tk.BooleanVar(value=False)
        self._run_queue: queue.Queue[tuple[str, object]] = queue.Queue()
        self._studio_check_generation = 0
        self._studio_check_running = False
        self._running = False
        self._node_process: subprocess.Popen[str] | None = None
        self._closing = False
        self._dirty = False
        self._highlight_job: str | None = None
        self._material_widgets: list[tk.Widget] = []

        self._menus: list[tk.Menu] = []
        self._configure_styles()
        apply_sovereign_ttk(self, accent=self._dak_palette.get("blue", "#A78BFA"),
                            accent_secondary="#72D4FF")
        self.adapter_registry = StudioAdapterRegistry()
        self._register_studio_adapters()
        self._build_brand_strip()
        self._motion = MotionController(self, app_key="reaper-studio")
        self._build_menu()
        self._apply_menu_theme()
        self._build_toolbar()
        self._build_main_views()
        self._apply_editor_visuals()
        self._build_statusbar()
        self.bind("<Configure>", self._queue_workspace_layout, add="+")
        self.after_idle(self._apply_workspace_layout)
        self._motion = MotionController(self, app_key="reaper-studio")
        self._motion.fade_in()
        self._bind_shortcuts()
        self.bind_all("<Control-k>", self._command_palette_shortcut, add="+")
        self.bind_all("<Control-Shift-P>", self._command_palette_shortcut, add="+")
        self.editor.bind("<Control-k>", self._command_palette_shortcut, add="+")
        self.editor.bind("<Control-Shift-P>", self._command_palette_shortcut, add="+")
        self._insert_starter()
        self._offer_recovery()
        self._schedule_recovery_checkpoint()
        self.after(50, self._drain_run_queue)
        self.after(900, self._refresh_runtime_badges)
        self.protocol("WM_DELETE_WINDOW", self._on_close)

    def set_appearance(self, theme_name: str) -> None:
        """Apply one of the repository's supported semantic Studio palettes."""
        available = {"mora", "dawn", "sunset", "night", "dark", "light"}
        if theme_name not in available:
            messagebox.showerror("Unknown appearance", "The selected appearance is not supported.", parent=self)
            return
        try:
            self._theme_name = apply_theme(self, "reaper-studio", theme_name)
        except (tk.TclError, OSError, ValueError) as exc:
            messagebox.showerror("Cannot apply appearance", str(exc), parent=self)
            self._theme_mode.set(self._theme_name)
            return
        self._theme_mode.set(self._theme_name)
        self._configure_styles()
        self._apply_editor_visuals()
    def _configure_styles(self) -> None:
        """Define the studio's restrained instrument-panel hierarchy."""
        style = ttk.Style(self)
        palette = getattr(self, "_dak_palette", {})
        bg = palette.get("bg", "#050505")
        surface = palette.get("surface", "#141414")
        elevated = palette.get("elevated", "#1F1F1F")
        fg = palette.get("fg", "#FFFFFF")
        secondary = palette.get("secondary", "#F5EED6")
        muted = palette.get("muted", "#D4D4D4")
        brand = palette.get("brand", "#FFE600")
        border = palette.get("border", "#4A4A4A")

        style.configure(
            "PaneTitle.TLabel",
            background=elevated,
            foreground=secondary,
            font=("Segoe UI", 9, "bold"),
            padding=(8, 6),
        )
        style.configure("PaneTitle.TLabel", font=(heading_font, 12))
        style.configure("Toolbar.TButton", padding=(14, 14), focusthickness=3)

    def _make_material_panel(
        self,
        master: tk.Misc,
        *,
        kind: str = "metal",
        inset: int = 11,
        **kwargs: object,
    ) -> TactilePanel:
        panel = TactilePanel(
            master, palette=getattr(self, "_dak_palette", {}),
            kind=kind, inset=inset, **kwargs,
        )
        style.configure("BrandHeader.TFrame", background=bg)
        style.configure(
            "BrandTitle.TLabel",
            background=bg,
            foreground=fg,
            font=("Segoe UI", 14, "bold"),
        )
        style.configure(
            "BrandMeta.TLabel",
            background=bg,
            foreground=muted,
            font=("Segoe UI", 8, "bold"),
        )
        style.configure(
            "ToolbarGroup.TFrame",
            background=surface,
            borderwidth=1,
            bordercolor=border,
            relief="raised",
        )
        style.configure(
            "ToolbarGroupLabel.TLabel",
            background=surface,
            foreground=muted,
            font=("Segoe UI", 8, "bold"),
            padding=(2, 0, 2, 5),
        )
        style.configure(
            "ToolbarGroupContent.TFrame",
            background=surface,
        )
        style.configure(
            "FileBadge.TLabel",
            background=elevated,
            foreground=brand,
            font=("Cascadia Mono", 9, "bold"),
            padding=(10, 9),
        )
        style.configure(
            "Toolbar.TMenubutton",
            background=elevated,
            foreground=fg,
            bordercolor=border,
            lightcolor=palette.get("edge_light", surface),
            darkcolor=palette.get("edge_shadow", border),
            borderwidth=1,
            relief="raised",
            padding=(10, 7),
            font=("Segoe UI", 9, "bold"),
            focusthickness=2,
            focuscolor=palette.get("focus", brand),
        )
        style.map(
            "Toolbar.TMenubutton",
            background=[("pressed", palette.get("selection", elevated)), ("active", surface)],
            relief=[("pressed", "sunken"), ("!pressed", "raised")],
        )
        style.configure(
            "PaneHeader.TFrame",
            background=elevated,
            borderwidth=1,
            bordercolor=border,
            relief="raised",
        )
        style.configure(
            "PaneHeaderTitle.TLabel",
            background=elevated,
            foreground=secondary,
            font=("Segoe UI", 9, "bold"),
        )
        style.configure(
            "PaneHeaderMeta.TLabel",
            background=elevated,
            foreground=muted,
            font=("Cascadia Mono", 8),
        )
        style.configure(
            "ProjectEmpty.TFrame",
            background=surface,
            borderwidth=1,
            bordercolor=border,
            relief="solid",
        )
        style.configure(
            "EmptyTitle.TLabel",
            background=surface,
            foreground=fg,
            font=("Segoe UI", 11, "bold"),
        )
        style.configure(
            "EmptyBody.TLabel",
            background=surface,
            foreground=muted,
            font=("Segoe UI", 9),
        )
    def _build_brand_strip(self) -> None:
        """Render a compact Reaper identity rail with a tactile signal mark."""
        palette = getattr(self, "_dak_palette", {})
        header = ttk.Frame(self, style="BrandHeader.TFrame", padding=(16, 10))
        header.pack(fill="x")
        mark = tk.Label(
            header,
            text="R",
            width=2,
            height=1,
            background=palette.get("brand", "#FFE600"),
            foreground=palette.get("on_brand", "#0A0A0A"),
            font=("Segoe UI", 15, "bold"),
            relief="raised",
            bd=1,
            padx=5,
            pady=3,
        )
        mark.pack(side="left", padx=(0, 11))
        title_stack = ttk.Frame(header, style="BrandHeader.TFrame")
        title_stack.pack(side="left", anchor="w")
        ttk.Label(title_stack, text="REAPER STUDIO", style="BrandTitle.TLabel").pack(anchor="w")
        ttk.Label(
            title_stack,
            text="ЯЗЫКОВАЯ СРЕДА  /  ВЫПОЛНЕНИЕ  /  ОТЛАДКА",
            style="BrandMeta.TLabel",
        ).pack(anchor="w", pady=(1, 0))
        right = ttk.Frame(header, style="BrandHeader.TFrame")
        right.pack(side="right", anchor="center")
        ttk.Label(
            right,
            text="ЛОКАЛЬНЫЙ ПРОЕКТ",
            style="BrandMeta.TLabel",
        ).pack(anchor="e")
        self.brand_mark = mark
        self.brand_header = header

    def _make_menu(self, parent: tk.Misc, *, tearoff: bool = False) -> tk.Menu:
        """Create menus from the active semantic palette, including native popups."""
        palette = getattr(self, "_dak_palette", {})
        menu = tk.Menu(
            parent,
            tearoff=tearoff,
            background=palette.get("surface", "#141414"),
            foreground=palette.get("fg", "#FFFFFF"),
            activebackground=palette.get("selection", "#2E2E2E"),
            activeforeground=palette.get("selection_fg", "#FFFFFF"),
            selectcolor=palette.get("brand", "#FFE600"),
            relief="flat",
            borderwidth=0,
            activeborderwidth=0,
            font=("Segoe UI", 9),
        )
        self._menus.append(menu)
        return menu

    def _apply_menu_theme(self) -> None:
        """Repaint every root, cascade and quick-action menu after theme changes."""
        palette = getattr(self, "_dak_palette", {})
        for menu in getattr(self, "_menus", []):
            try:
                menu.configure(
                    background=palette.get("surface", "#141414"),
                    foreground=palette.get("fg", "#FFFFFF"),
                    activebackground=palette.get("selection", "#2E2E2E"),
                    activeforeground=palette.get("selection_fg", "#FFFFFF"),
                    selectcolor=palette.get("brand", "#FFE600"),
                    relief="flat",
                    borderwidth=0,
                    activeborderwidth=0,
                    font=("Segoe UI", 9),
                )
            except tk.TclError:
                continue

    def _apply_brand_strip_theme(self) -> None:
        palette = getattr(self, "_dak_palette", {})
        try:
            self.brand_mark.configure(
                background=palette.get("brand", "#FFE600"),
                foreground=palette.get("on_brand", "#0A0A0A"),
            )
        except (AttributeError, tk.TclError):
            return

    def _build_menu(self) -> None:
        menu = self._make_menu(self)

        file_menu = self._make_menu(menu)
        file_menu.add_command(label="Создать", command=self.new_file, accelerator="Ctrl+N")
        file_menu.add_command(label="Открыть…", command=self.open_file, accelerator="Ctrl+O")
        file_menu.add_command(label="Создать проект Reaper Studio…", command=self.create_managed_project)
        file_menu.add_command(label="Открыть папку проекта…", command=self.open_folder)
        file_menu.add_command(label="Project Atlas…", command=self.open_project_atlas)
        file_menu.add_command(label="Сохранить", command=self.save_file, accelerator="Ctrl+S")
        file_menu.add_command(label="Сохранить как…", command=self.save_as, accelerator="Ctrl+Shift+S")
        file_menu.add_separator()
        file_menu.add_command(label="Закрыть Reaper Studio", command=self._on_close)
        menu.add_cascade(label="Файл", menu=file_menu)

        edit_menu = self._make_menu(menu)
        edit_menu.add_command(label="Отменить", command=lambda: self.editor.edit_undo(), accelerator="Ctrl+Z")
        edit_menu.add_command(label="Повторить", command=lambda: self.editor.edit_redo(), accelerator="Ctrl+Y")
        edit_menu.add_separator()
        edit_menu.add_command(label="Найти…", command=self.find_text, accelerator="Ctrl+F")
        edit_menu.add_command(label="Перейти к строке…", command=self.goto_line, accelerator="Ctrl+G")
        edit_menu.add_command(label="Палитра команд…", command=self.show_command_palette, accelerator="Ctrl+K")
        edit_menu.add_separator()
        edit_menu.add_command(label="Выделить всё", command=lambda: self.editor.tag_add("sel", "1.0", "end-1c"))
        edit_menu.add_command(label="Отменить", command=lambda: self.editor.edit_undo(), accelerator="Ctrl+Z")
        edit_menu.add_command(label="Повторить", command=lambda: self.editor.edit_redo(), accelerator="Ctrl+Y")
        menu.add_cascade(label="Правка", menu=edit_menu)

        view_menu = self._make_menu(menu)
        view_menu.add_command(
            label="Увеличить текст редактора",
            command=lambda: self.adjust_editor_font(1),
            accelerator="Ctrl++",
        )
        view_menu.add_command(
            label="Уменьшить текст редактора",
            command=lambda: self.adjust_editor_font(-1),
            accelerator="Ctrl+-",
        )
        view_menu.add_command(
            label="Сбросить размер текста",
            command=self.reset_editor_font,
            accelerator="Ctrl+0",
        )
        appearance_menu = tk.Menu(view_menu, tearoff=False)
        for theme_name, label in (
            ("mora", "Mora 2027 · графит / жёлтый"),
            ("dawn", "Dawn · светлая бумага"),
            ("sunset", "Sunset · тёплая бумага"),
            ("night", "Night · глубокий синий"),
            ("dark", "Dark · нейтральная тёмная"),
            ("light", "Light · нейтральная светлая"),
        ):
            appearance_menu.add_radiobutton(
                label=label,
                variable=self._theme_mode,
                value=theme_name,
                command=lambda selected=theme_name: self.set_appearance(selected),
            )
        view_menu.add_cascade(label="Оформление", menu=appearance_menu)
        menu.add_cascade(label="Вид и навигация", menu=view_menu)

        profile_menu = self._make_menu(menu)
        profile_menu.add_command(label="Профили MCU…", command=self.embedded_show_targets)
        profile_menu.add_command(
            label="Проверить профиль текущего проекта…",
            command=self.embedded_inspect_project,
        )
        menu.add_cascade(label="Профиль и окружения", menu=profile_menu)

        object_menu = self._make_menu(menu)
        object_menu.add_command(
            label="Параметры встроенной сборки…",
            command=self.embedded_inspect_project,
        )
        object_menu.add_command(
            label="План C-сборки для текущего проекта…",
            command=self.embedded_build,
        )
        menu.add_cascade(label="Параметры объекта", menu=object_menu)

        node_menu = self._make_menu(menu)
        node_menu.add_command(label="Запустить JavaScript", command=self.run_node_source)
        node_menu.add_command(label="Проверить JavaScript", command=self.check_node_source)
        node_menu.add_command(
            label="Отладка JavaScript (Node Inspector)",
            command=lambda: self.run_node_source(inspect=True),
        )
        node_menu.add_command(label="Запустить npm-команду…", command=self.run_noo_tah_npm)
        node_menu.add_command(label="Остановить процесс Node.js", command=self.stop_node_source)

        process_menu = self._make_menu(menu)
        process_menu.add_command(label="Запустить", command=self.run_source, accelerator="F5")
        process_menu.add_command(label="Отладка с первого шага", command=self.debug_source)
        process_menu.add_command(label="Точка останова", command=self.toggle_breakpoint, accelerator="F9")
        process_menu.add_command(label="Продолжить", command=self.continue_debug)
        process_menu.add_command(label="Шаг", command=self.step_debug)
        process_menu.add_command(label="Остановить отладку", command=self.stop_debug)
        process_menu.add_separator()
        process_menu.add_command(
            label="Собрать встроенный проект…",
            command=self.embedded_build,
        )
        process_menu.add_cascade(label="Среда NOO TAH / Node.js", menu=node_menu)
        menu.add_cascade(label="Процесс и выполнение", menu=process_menu)

        diagnostics_menu = self._make_menu(menu)
        diagnostics_menu.add_command(
            label="Проверить синтаксис и типы",
            command=self.check_source,
            accelerator="Shift+F5",
        )
        diagnostics_menu.add_command(
            label="Инспекция AST",
            command=self.inspect_ast,
            accelerator="Ctrl+Alt+A",
        )
        diagnostics_menu.add_command(
            label="Диагностика среды Node.js",
            command=self.noo_tah_doctor,
        )
        diagnostics_menu.add_separator()
        diagnostics_menu.add_command(label="Очистить вывод", command=self.clear_output)
        menu.add_cascade(label="Диагностика и анализ", menu=diagnostics_menu)

        tools_menu = self._make_menu(menu)
        tools_menu.add_command(
            label="Автодополнение",
            command=self._open_completion_popup,
            accelerator="Ctrl+Space",
        )
        tools_menu.add_command(
            label="Палитра команд…",
            command=self.show_command_palette,
            accelerator="Ctrl+K",
        )
        tools_menu.add_command(
            label="Открыть Kaskad Research Workbench…",
            command=self.open_kaskad_workspace,
        )
        tools_menu.add_command(
            label="Каталог встроенных JSON-приложений…",
            command=self.show_app_suite,
            accelerator="Ctrl+Shift+A",
        )
        menu.add_cascade(label="Инструменты и автоматизация", menu=tools_menu)

        extensions_menu = self._make_menu(menu)
        extensions_menu.add_command(
            label="Показать зарегистрированные плагины…",
            command=self.show_plugins,
        )
        menu.add_cascade(label="Расширения и ресурсы", menu=extensions_menu)

        settings_menu = self._make_menu(menu)
        for mode, label in (
            ("system", "Системная"),
            ("mora", "Mora · чёрный / золотой"),
            ("light", "Светлая"),
            ("dark", "Тёмная"),
            ("dawn", "Рассвет"),
            ("sunset", "Закат"),
            ("night", "Ночь"),
        ):
            view_menu.add_radiobutton(label=label, variable=self._theme_mode, value=mode, command=self.apply_visual_theme)
        persona_menu = tk.Menu(view_menu, tearoff=False)
        for name, label in (
            ("mora", "MORA · базовый"),
            ("cable", "Cable"),
            ("harper", "Jack Harper / Призрак"),
            ("ging", "Ging Freecss"),
            ("shanks", "Shanks"),
        ):
            persona_menu.add_radiobutton(
                label=label,
                variable=self._mora_persona_mode,
                value=name,
                command=self.apply_mora_persona,
            )
        settings_menu.add_separator()
        settings_menu.add_command(label="Настройки движения…", command=self.show_motion_settings)
        settings_menu.add_command(label="Переключить тему", command=self.toggle_ui_theme)
        menu.add_cascade(label="Настройка", menu=settings_menu)

        help_menu = self._make_menu(menu)
        help_menu.add_command(
            label="О Reaper Studio",
            command=lambda: messagebox.showinfo(
                "Reaper Studio",
                "Среда разработки Reaper: редактор, анализ AST, выполнение, отладка и встроенные профили C.",
                parent=self,
            ),
        )
        menu.add_cascade(label="Справка и система", menu=help_menu)

        self.configure(menu=menu)
        self._style_menu_tree(menu)

    def _style_menu_tree(self, menu: tk.Menu) -> None:
        """Apply the dark machined menu surface to the entire native menu tree."""
        palette = getattr(self, "_dak_palette", {})
        menu.configure(
            background=palette.get("metal_bottom", palette.get("surface", "#17191C")),
            foreground=palette.get("fg", "#F5F2EB"),
            activebackground=palette.get("selection", "#2E2E2E"),
            activeforeground=palette.get("selection_fg", "#FFFFFF"),
            disabledforeground=palette.get("muted", "#AAB4BA"),
            selectcolor=palette.get("brand", "#FFE600"),
            borderwidth=0,
            relief="flat",
        )
        last = menu.index("end")
        if last is None:
            return
        for index in range(last + 1):
            try:
                child_path = menu.entrycget(index, "menu")
                if child_path:
                    child = self.nametowidget(child_path)
                    if isinstance(child, tk.Menu):
                        self._style_menu_tree(child)
            except (tk.TclError, KeyError):
                continue

    def _build_adapter_page(self) -> None:
        root = ttk.Frame(self.adapters_page, padding=14, style="Studio.Pane.TFrame")
        root.pack(fill="both", expand=True)
        ttk.Label(root, text="REAPER ADAPTER REGISTRY", style="Studio.PaneTitle.TLabel").pack(anchor="w")
        ttk.Label(
            root, text="Все внутренние инструменты. Каждый переход остаётся внутри этого окна.",
            style="Studio.Meta.TLabel",
        ).pack(anchor="w", pady=(3, 10))
        filter_row = ttk.Frame(root, style="Studio.Pane.TFrame")
        filter_row.pack(fill="x", pady=(0, 8))
        ttk.Label(filter_row, text="Поиск").pack(side="left", padx=(0, 8))
        self._adapter_filter = tk.StringVar()
        self._adapter_search = ttk.Entry(filter_row, textvariable=self._adapter_filter)
        self._adapter_search.pack(side="left", fill="x", expand=True)
        self._adapter_filter.trace_add("write", self._refresh_adapter_list)
        split = ttk.Panedwindow(root, orient="horizontal")
        split.pack(fill="both", expand=True)
        left = ttk.Frame(split, style="Studio.Pane.TFrame")
        right = ttk.Frame(split, padding=12, style="Studio.Pane.TFrame")
        split.add(left, weight=3)
        split.add(right, weight=2)
        self._adapter_tree = ttk.Treeview(
            left, columns=("category", "maturity"), show="tree headings", selectmode="browse",
        )
        self._adapter_tree.heading("#0", text="Адаптер")
        self._adapter_tree.heading("category", text="Раздел")
        self._adapter_tree.heading("maturity", text="Статус")
        self._adapter_tree.column("#0", width=270, stretch=True)
        self._adapter_tree.column("category", width=120, stretch=False)
        self._adapter_tree.column("maturity", width=160, stretch=False)
        self._adapter_tree.pack(fill="both", expand=True)
        self._adapter_tree.bind("<<TreeviewSelect>>", self._on_adapter_selected)
        self._adapter_tree.bind("<Double-1>", lambda _event: self._dispatch_selected_adapter())
        self._adapter_title = tk.StringVar(value="Выберите адаптер")
        self._adapter_status = tk.StringVar(value="")
        self._adapter_description = tk.StringVar(value="")
        ttk.Label(right, textvariable=self._adapter_title, style="Studio.Brand.TLabel").pack(anchor="w")
        ttk.Label(right, textvariable=self._adapter_status, style="Studio.Badge.TLabel").pack(anchor="w", pady=8)
        ttk.Label(right, textvariable=self._adapter_description, style="Studio.Meta.TLabel",
                  wraplength=440, justify="left").pack(anchor="w", fill="x", expand=True)
        self._adapter_open = ttk.Button(
            right, text="Открыть здесь", command=self._dispatch_selected_adapter,
            style="Studio.Primary.TButton", state="disabled",
        )
        self._adapter_open.pack(anchor="e", pady=(12, 0))
        self._refresh_adapter_list()

    def _refresh_adapter_list(self, *_args: object) -> None:
        tree = getattr(self, "_adapter_tree", None)
        if tree is None:
            return
        selected = tree.selection()
        selected_id = selected[0] if selected else None
        children = tree.get_children()
        if children:
            tree.delete(*children)
        query = self._adapter_filter.get().strip()
        entries = self.adapter_registry.search(query)
        for entry in entries:
            state = {"integrated": "Встроен", "protocol": "Protocol", "partial": "Частичный"}.get(
                entry.maturity, entry.maturity
            )
            tree.insert("", "end", iid=entry.adapter_id, text=entry.title,
                        values=(entry.category, state))
        if selected_id and tree.exists(selected_id):
            tree.selection_set(selected_id)
        elif entries:
            tree.selection_set(entries[0].adapter_id)
        self._on_adapter_selected()

    def _on_adapter_selected(self, _event: tk.Event | None = None) -> None:
        selection = self._adapter_tree.selection()
        if not selection:
            self._adapter_title.set("Выберите адаптер")
            self._adapter_status.set("")
            self._adapter_description.set("")
            self._adapter_open.configure(state="disabled")
            return
        entry = self.adapter_registry.get(selection[0])
        launchable = self.adapter_registry.can_launch(entry.adapter_id)
        status = {
            "integrated": "Встроен в единый Reaper Studio",
            "protocol": "Отдельный протокол · запускается клиентами",
            "partial": "Частичная реализация · не замещает основной host",
        }.get(entry.maturity, entry.maturity)
        self._adapter_title.set(entry.title)
        self._adapter_status.set(status)
        self._adapter_description.set(entry.description)
        self._adapter_open.configure(
            state="normal" if launchable else "disabled",
            text="Открыть здесь" if launchable else "Информация",
        )

    def _dispatch_selected_adapter(self) -> None:
        selection = self._adapter_tree.selection()
        if not selection:
            return
        try:
            self.adapter_registry.dispatch(selection[0])
        except Exception as error:
            messagebox.showerror("Reaper Studio", str(error), parent=self)

    def _build_plugins_page(self) -> None:
        frame = ttk.Frame(self.plugins_page, padding=12, style="Studio.Pane.TFrame")
        frame.pack(fill="both", expand=True)
        ttk.Label(frame, text="INTERNAL PRODUCTS", style="Studio.PaneTitle.TLabel").pack(anchor="w")
        ttk.Label(
            frame, text="Реестр внутренних продуктов и точек владения сервисами.",
            style="Studio.Meta.TLabel",
        ).pack(anchor="w", pady=(3, 10))
        table = ttk.Treeview(frame, columns=("domain", "purpose", "service"), show="tree headings")
        for column, heading, width, stretch in (
            ("#0", "Продукт", 145, False), ("domain", "Раздел", 145, False),
            ("purpose", "Назначение", 360, True), ("service", "Основной сервис", 190, False),
        ):
            table.heading(column, text=heading)
            table.column(column, width=width, stretch=stretch)
        for item in list_products():
            table.insert("", "end", text=item["name"],
                         values=(item["domain"], item["purpose"], item["primary_service"]))
        table.pack(fill="both", expand=True)
        ttk.Label(
            frame,
            text="Сервисы работают через существующий Reaper reference runtime; нативная C17-паритетность не заявляется.",
            style="Studio.Meta.TLabel",
        ).pack(anchor="w", pady=(8, 0))

    def _build_motion_page(self) -> None:
        root = ttk.Frame(self.motion_page, padding=14, style="Studio.Pane.TFrame")
        root.pack(fill="both", expand=True)
        ttk.Label(root, text="MOTION / ACCESSIBILITY", style="Studio.PaneTitle.TLabel").pack(anchor="w")
        ttk.Label(root, text="Настройки применяются к одному окну приложения.",
                  style="Studio.Meta.TLabel").pack(anchor="w", pady=(3, 12))
        preferences = self._motion.preferences
        self._motion_values = {
            "reduce": tk.BooleanVar(value=preferences.reduce_motion),
            "eco": tk.BooleanVar(value=preferences.eco_visuals),
            "mode": tk.StringVar(value=preferences.motion_mode),
            "stiffness": tk.IntVar(value=preferences.stiffness),
            "damping": tk.IntVar(value=preferences.damping),
            "stagger": tk.IntVar(value=preferences.stagger_ms),
        }
        mode = ttk.Combobox(root, textvariable=self._motion_values["mode"],
                            values=("normal", "expressive", "reduced"), state="readonly", width=18)
        mode.pack(anchor="w")
        def preset(_event: object = None) -> None:
            values = {
                "normal": (240, 22, 55, False),
                "expressive": (340, 14, 75, False),
                "reduced": (460, 42, 0, True),
            }[self._motion_values["mode"].get()]
            for key, value in zip(("stiffness", "damping", "stagger", "reduce"), values):
                self._motion_values[key].set(value)
        mode.bind("<<ComboboxSelected>>", preset)
        for key, label, low, high in (
            ("stiffness", "Stiffness", 80, 520), ("damping", "Damping", 6, 50),
            ("stagger", "Stagger (ms)", 0, 180),
        ):
            row = ttk.Frame(root, style="Studio.Pane.TFrame")
            row.pack(fill="x", pady=4)
            ttk.Label(row, text=label, width=22).pack(side="left")
            ttk.Scale(row, from_=low, to=high, variable=self._motion_values[key]).pack(
                side="left", fill="x", expand=True, padx=8
            )
            ttk.Label(row, textvariable=self._motion_values[key], width=5).pack(side="right")
        ttk.Checkbutton(root, text="Reduce Motion", variable=self._motion_values["reduce"]).pack(anchor="w", pady=(8, 2))
        ttk.Checkbutton(root, text="Eco / Low-CPU visuals", variable=self._motion_values["eco"]).pack(anchor="w", pady=2)
        ttk.Label(root, text="Transport/BPM sync is unavailable without a real Reaper transport API.",
                  style="Studio.Meta.TLabel").pack(anchor="w", pady=(8, 12))
        buttons = ttk.Frame(root, style="Studio.Pane.TFrame")
        buttons.pack(fill="x")
        def save() -> None:
            value = self._motion_values
            self._motion.update_preferences(MotionPreferences(
                value["reduce"].get(), value["eco"].get(), False, value["mode"].get(),
                value["stiffness"].get(), value["damping"].get(), value["stagger"].get(),
            ))
            self.show_ide()
        def reset() -> None:
            value = self._motion.preferences
            self._motion_values["reduce"].set(value.reduce_motion)
            self._motion_values["eco"].set(value.eco_visuals)
            self._motion_values["mode"].set(value.motion_mode)
            self._motion_values["stiffness"].set(value.stiffness)
            self._motion_values["damping"].set(value.damping)
            self._motion_values["stagger"].set(value.stagger_ms)
        ttk.Button(buttons, text="Сохранить", command=save, style="Studio.Primary.TButton").pack(side="right")
        ttk.Button(buttons, text="Сбросить", command=reset).pack(side="right", padx=6)

    def _build_command_palette_page(self) -> None:
        root = ttk.Frame(self.commands_page, padding=14, style="Studio.Pane.TFrame")
        root.pack(fill="both", expand=True)
        ttk.Label(root, text="COMMAND PALETTE", style="Studio.PaneTitle.TLabel").pack(anchor="w")
        ttk.Label(root, text="Ctrl+K · поиск по встроенным действиям Reaper Studio",
                  style="Studio.Meta.TLabel").pack(anchor="w", pady=(3, 9))
        self._command_query = tk.StringVar()
        self._command_search = ttk.Entry(root, textvariable=self._command_query)
        self._command_search.pack(fill="x", pady=(0, 8))
        self._command_results = tk.Listbox(root, height=18, activestyle="none", exportselection=False)
        self._command_results.pack(fill="both", expand=True)
        self._command_empty = ttk.Label(root, text="Команды не найдены.", style="Studio.Meta.TLabel")
        self._command_empty.pack(anchor="w", pady=(6, 0))
        self._command_entries = [
            ("Создать файл", self.new_file), ("Открыть файл", self.open_file),
            ("Открыть папку проекта", self.open_folder), ("Сохранить файл", self.save_file),
            ("Проверить исходный код", self.check_source), ("Инспекция AST", self.inspect_ast),
            ("Запустить программу", self.run_source), ("Запустить отладку", self.debug_source),
            ("IDE", self.show_ide), ("RPR File Editor", self.open_rpr_editor),
            ("Native Workbench", self.show_native_workbench), ("UI/UX Builder", self.show_uiux_builder),
            ("RGUI Designer", self.open_gui_builder), ("Native UI Builder", self.show_native_ui_builder),
            ("AST UI Builder", self.show_reaper_ui_builder), ("UI/UX Manifest Preview", self.show_uiux_manifest_picker),
            ("Portfolio Workspace", self.show_portfolio_workspace),
            ("Plugins", self.show_plugins), ("VHS-66", self.show_vhs66), ("Adapters", self.show_studio_adapters),
            ("Motion", self.show_motion_settings), ("Joystick", self.show_joystick_studio),
            ("Reaper Retro", self.show_retro_studio), ("Polyglot Studio", self.show_polyglot_studio),
            ("ImageForge Studio", self.show_imageforge_studio), ("Embedded C profiles", self.embedded_show_targets),
            ("Kaskad Research Workbench", self.open_kaskad_workspace), ("Node.js diagnostics", self.noo_tah_doctor),
            ("Toggle theme", self.toggle_ui_theme),
        ]
        self._command_visible: list[tuple[str, Any]] = []
        def refresh(*_args: object) -> None:
            query = self._command_query.get().strip().casefold()
            self._command_visible[:] = [
                entry for entry in self._command_entries
                if not query or query in entry[0].casefold()
            ]
            self._command_results.delete(0, "end")
            for label, _action in self._command_visible:
                self._command_results.insert("end", label)
            if self._command_visible:
                self._command_results.selection_set(0)
                self._command_results.activate(0)
            self._command_empty.configure(text="" if self._command_visible else "Команды не найдены.")
        self._refresh_commands = refresh
        self._command_query.trace_add("write", refresh)
        self._command_search.bind("<Return>", self._execute_command_selection)
        self._command_search.bind("<Down>", lambda _event: self._move_command_selection(1))
        self._command_search.bind("<Up>", lambda _event: self._move_command_selection(-1))
        self._command_results.bind("<Return>", self._execute_command_selection)
        self._command_results.bind("<Double-Button-1>", self._execute_command_selection)
        self._command_results.bind("<Up>", lambda _event: self._move_command_selection(-1))
        self._command_results.bind("<Down>", lambda _event: self._move_command_selection(1))
        self._command_search.bind("<Escape>", lambda _event: (self.show_ide(), "break")[1])
        refresh()

    def _move_command_selection(self, delta: int) -> str:
        if not self._command_visible:
            return "break"
        selected = self._command_results.curselection()
        index = selected[0] if selected else 0
        index = max(0, min(len(self._command_visible) - 1, index + delta))
        self._command_results.selection_clear(0, "end")
        self._command_results.selection_set(index)
        self._command_results.activate(index)
        self._command_results.see(index)
        return "break"

    def _execute_command_selection(self, _event: tk.Event | None = None) -> str:
        selected = self._command_results.curselection()
        if not selected or selected[0] >= len(self._command_visible):
            return "break"
        action = self._command_visible[selected[0]][1]
        self.after_idle(action)
        return "break"

    def _command_palette_shortcut(self, _event: tk.Event | None = None) -> str:
        self.show_command_palette()
        return "break"

    def use_keyboard_mode(self) -> None:
        """Return to the full source editor and its existing keyboard workflow."""
        window = self._joystick_window
        if window is not None:
            try:
                if window.winfo_exists():
                    window.close()
            except tk.TclError:
                pass
        self._joystick_window = None
        self._input_mode.set("keyboard")
        self.editor.focus_set()
        self.status.set("Режим «Клавиатура»: полный редактор Reaper готов к вводу кода.")

    def open_joystick_mode(self) -> None:
        """Open the visual block builder; it emits canonical Reaper source only."""
        window = self._joystick_window
        if window is not None:
            try:
                if window.winfo_exists():
                    window.lift()
                    window.focus_force()
                    return
            except tk.TclError:
                pass
        self._input_mode.set("joystick")
        self._joystick_window = JoystickStudio(
            self,
            on_insert=self._insert_joystick_source,
            on_close=self._on_joystick_closed,
        )
        self.status.set("Режим «Джойстик»: собирайте программу из готовых блоков.")

    def _insert_joystick_source(self, source: str) -> None:
        """Insert validated visual output at the caret without executing it."""
        before = self.editor.get("1.0", "insert")
        after = self.editor.get("insert", "end-1c")
        prefix = "" if not before or before.endswith("\n") else "\n"
        suffix = "" if not after or after.startswith("\n") else "\n"
        self.editor.insert("insert", prefix + source + suffix)
        self._input_mode.set("keyboard")
        self.editor.focus_set()
        self._schedule_highlight()
        self._update_cursor_status()
        self.status.set("Блоки преобразованы в исходный код Reaper и вставлены в редактор. Запуск — только вручную.")

    def _on_joystick_closed(self) -> None:
        self._joystick_window = None
        self._input_mode.set("keyboard")
        try:
            self.editor.focus_set()
        except tk.TclError:
            pass

    def show_command_palette(self) -> None:
        """Open a searchable, keyboard-first palette for frequent Studio actions."""
        existing = getattr(self, "_command_palette", None)
        if existing is not None and existing.winfo_exists():
            existing.lift()
            existing.focus_force()
            return
        window = tk.Toplevel(self)
        self._command_palette = window
        window.title("Палитра команд · Reaper Studio")
        window.transient(self)
        window.resizable(False, False)
        frame = ttk.Frame(window, padding=14)
        frame.pack(fill="both", expand=True)
        ttk.Label(frame, text="Быстрые команды", style="PaneTitle.TLabel").pack(anchor="w", pady=(0, 8))
        query_var = tk.StringVar()
        search = ttk.Entry(frame, textvariable=query_var, width=62)
        search.pack(fill="x", pady=(0, 8))
        results = tk.Listbox(frame, height=10, activestyle="none", exportselection=False)
        results.pack(fill="both", expand=True)
        empty = ttk.Label(frame, text="Команды не найдены. Измените поисковый запрос.")
        empty.pack(anchor="w", pady=(6, 0))
        commands = [
            ("Режим ввода: Клавиатура", self.use_keyboard_mode),
            ("Режим ввода: Джойстик", self.open_joystick_mode),
            ("Создать файл", self.new_file),
            ("Открыть файл", self.open_file),
            ("Открыть папку проекта", self.open_folder),
            ("Построить Project Atlas", self.open_project_atlas),
            ("Сохранить файл", self.save_file),
            ("UI/UX Builder · визуальный редактор экранов", self.open_ui_builder),
            ("Проверить исходный код", self.check_source),
            ("Сформировать Project Atlas", self.open_project_atlas),
            ("Инспекция AST", self.inspect_ast),
            ("Запустить программу", self.run_source),
            ("Запустить отладку", self.debug_source),
            ("Reaper Chat — ИИ пишет код по запросу", self.open_chat_assistant),
            ("Увеличить текст редактора", lambda: self.adjust_editor_font(1)),
            ("Уменьшить текст редактора", lambda: self.adjust_editor_font(-1)),
            ("Сбросить размер текста", self.reset_editor_font),
            ("Профили встроенной C", self.embedded_show_targets),
            ("Открыть Kaskad Research Workbench", self.open_kaskad_workspace),
            ("Проверить профиль MCU", self.embedded_inspect_project),
            ("Менеджер плагинов", self.show_plugins),
            ("Каталог встроенных JSON-приложений", self.show_app_suite),
            ("Настройки движения", self.show_motion_settings),
            ("Переключить атмосферу", self.toggle_ui_theme),
            ("Нативная рабочая среда", self.open_native_workbench),
        ]
        commands.extend(
            (
                f"Открыть модуль: {workspace.title}",
                lambda workspace_id=workspace.id: self.switch_workspace(workspace_id),
            )
            for workspace in STUDIO_WORKSPACES
        )
        visible: list[tuple[str, Any]] = []

        def refresh(*_args: object) -> None:
            query = query_var.get().strip().casefold()
            visible.clear()
            visible.extend(item for item in commands if not query or query in item[0].casefold())
            results.delete(0, "end")
            for label, _action in visible:
                results.insert("end", label)
            if visible:
                results.selection_set(0)
                results.activate(0)
            empty.configure(text="" if visible else "Команды не найдены. Измените поисковый запрос.")

        def close() -> None:
            release_popup(window, self.editor)
            self._command_palette = None

        def execute(_event: tk.Event | None = None) -> str:
            selection = results.curselection()
            if not selection or selection[0] >= len(visible):
                return "break"
            action = visible[selection[0]][1]
            close()
            self.after_idle(action)
            return "break"

        def move_selection(delta: int) -> str:
            if not visible:
                return "break"
            current = results.curselection()
            index = current[0] if current else 0
            next_index = max(0, min(len(visible) - 1, index + delta))
            results.selection_clear(0, "end")
            results.selection_set(next_index)
            results.activate(next_index)
            results.see(next_index)
            return "break"

        query_var.trace_add("write", refresh)
        results.bind("<Double-Button-1>", execute)
        search.bind("<Return>", execute)
        results.bind("<Return>", execute)
        search.bind("<Down>", lambda _event: move_selection(1))
        search.bind("<Up>", lambda _event: move_selection(-1))
        results.bind("<Up>", lambda _event: move_selection(-1))
        results.bind("<Down>", lambda _event: move_selection(1))
        window.bind("<Escape>", lambda _event: (close(), "break")[1])
        window.protocol("WM_DELETE_WINDOW", close)
        refresh()
        window.update_idletasks()
        width, height = 560, 390
        anchor = (
            self.winfo_rootx() + self.winfo_width() // 2,
            self.winfo_rooty() + 58,
        )
        place_popup_window(
            window,
            self,
            width,
            height,
            anchor=anchor,
            gap=12,
            center_horizontally=True,
        )
        window.grab_set()
        search.focus_set()

    def open_native_workbench(self) -> None:
        """Open the native source-driven workbench without replacing the editor."""
        existing = getattr(self, "_native_workbench", None)
        if existing is not None:
            try:
                if existing.window.winfo_exists():
                    existing.window.deiconify()
                    existing.window.lift()
                    existing.refresh()
                    return
            except tk.TclError:
                self._native_workbench = None
        try:
            self._native_workbench = NativeStudioWorkbench(self)
        except (ImportError, tk.TclError, OSError) as error:
            messagebox.showerror("Reaper Studio", f"Не удалось открыть нативную рабочую среду: {error}", parent=self)
\n    def show_motion_settings(self) -> None:
        """Configure motion intensity, spring response and accessible fallbacks."""
        window = tk.Toplevel(self)
        window.title("Настройки движения интерфейса")
        window.resizable(False, False)
        window.transient(self)
        current = self._motion.preferences
        reduce_var = tk.BooleanVar(value=current.reduce_motion)
        eco_var = tk.BooleanVar(value=current.eco_visuals)
        mode_var = tk.StringVar(value=current.motion_mode)
        stiffness_var = tk.IntVar(value=current.stiffness)
        damping_var = tk.IntVar(value=current.damping)
        stagger_var = tk.IntVar(value=current.stagger_ms)

        frame = ttk.Frame(window, padding=16)
        frame.pack(fill="both", expand=True)
        ttk.Label(frame, text="Кинетика интерфейса · Motion 2026", style="PaneTitle.TLabel").pack(anchor="w", pady=(0, 8))
        ttk.Label(frame, text="Интенсивность движения").pack(anchor="w")
        mode_box = ttk.Combobox(
            frame, textvariable=mode_var,
            values=("normal", "expressive", "reduced"),
            state="readonly",
        )
        mode_box.pack(fill="x", pady=(3, 7))

        def select_motion_preset(_event: object = None) -> None:
            selected = mode_var.get()
            if selected == "expressive":
                stiffness_var.set(340)
                damping_var.set(14)
                stagger_var.set(75)
                reduce_var.set(False)
            elif selected == "reduced":
                stiffness_var.set(460)
                damping_var.set(42)
                stagger_var.set(0)
                reduce_var.set(True)
            else:
                stiffness_var.set(240)
                damping_var.set(22)
                stagger_var.set(55)
                reduce_var.set(False)

        mode_box.bind("<<ComboboxSelected>>", select_motion_preset)

        def add_scale(label: str, variable: tk.IntVar, low: int, high: int) -> None:
            row = ttk.Frame(frame)
            row.pack(fill="x", pady=3)
            ttk.Label(row, text=label, width=24).pack(side="left")
            tk.Scale(
                row, from_=low, to=high, orient="horizontal",
                variable=variable, showvalue=True, resolution=1,
                length=250, highlightthickness=0,
            ).pack(side="right", fill="x", expand=True)

        add_scale("Stiffness", stiffness_var, 80, 520)
        add_scale("Damping", damping_var, 6, 50)
        add_scale("Stagger (ms)", stagger_var, 0, 180)
        ttk.Checkbutton(frame, text="Reduce Motion — убрать пространственное движение", variable=reduce_var).pack(anchor="w", pady=(7, 2))
        ttk.Checkbutton(frame, text="Eco / Low-CPU Visuals — отключить необязательные эффекты", variable=eco_var).pack(anchor="w", pady=2)
        ttk.Checkbutton(frame, text="Sync to Transport / BPM", state="disabled").pack(anchor="w", pady=2)
        ttk.Label(frame, text="REAPER Studio не содержит аудиотранспорта или мастер-BPM; синхронизация останется отключённой до появления реального transport API.", wraplength=480).pack(anchor="w", pady=(4, 10))
        buttons = ttk.Frame(frame)
        buttons.pack(fill="x")

        def apply() -> None:
            preferences = MotionPreferences(
                reduce_motion=reduce_var.get(),
                eco_visuals=eco_var.get(),
                sync_to_bpm=False,
                motion_mode=mode_var.get(),
                stiffness=stiffness_var.get(),
                damping=damping_var.get(),
                stagger_ms=stagger_var.get(),
            )
            self._motion.update_preferences(preferences)
            self._drapery_accent.set_preferences(preferences)
            window.destroy()

        ttk.Button(buttons, text="Сохранить", style="Primary.TButton", command=apply).pack(side="right")
        ttk.Button(buttons, text="Отмена", command=window.destroy).pack(side="right", padx=(0, 8))
        window.grab_set()
        window.update_idletasks()
        window.geometry(f"+{self.winfo_rootx() + 120}+{self.winfo_rooty() + 100}")

    def open_chat_assistant(self) -> None:
        """Open the local-only Reaper Chat code assistant."""
        existing = getattr(self, "_chat_window", None)
        if existing is not None:
            try:
                if existing.window.winfo_exists():
                    existing.window.lift()
                    existing.window.focus_force()
                    return
            except tk.TclError:
                self._chat_window = None
        try:
            from reaper.chat_assistant_ui import ReaperChatWindow
            self._chat_window = ReaperChatWindow(self)
        except (ImportError, tk.TclError) as error:
            messagebox.showerror(
                "Reaper Chat",
                f"Не удалось открыть ИИ-помощник: {error}",
                parent=self,
            )

    def open_gui_builder(self) -> None:
        """Open the visual RGUI designer without interrupting the code editor."""
        existing = getattr(self, "_gui_builder_window", None)
        if existing is not None:
            try:
                if existing.winfo_exists():
                    existing.lift()
                    existing.focus_force()
                    return
            except tk.TclError:
                self._gui_builder_window = None
        try:
            from reaper.gui_builder_studio import RguiDesignerWindow
            self._gui_builder_window = RguiDesignerWindow(self)
        except (ImportError, tk.TclError) as error:
            messagebox.showerror(
                "RGUI Studio",
                f"Cannot open the visual GUI Builder: {error}",
                parent=self,
            )

    def show_uiux_builder(self) -> None:
        """Open the UI/UX Builder as a reusable, non-modal Studio window."""
        existing = getattr(self, "_uiux_builder_window", None)
        if existing is not None:
            try:
                if existing.winfo_exists():
                    existing.lift()
                    existing.focus_force()
                    return
            except tk.TclError:
                self._uiux_builder_window = None
        try:
            self._uiux_builder_window = UIUXBuilderWindow(self)
        except (ImportError, tk.TclError) as error:
            messagebox.showerror(
                "UI/UX Builder",
                f"Cannot open the UI/UX Builder: {error}",
                parent=self,
            )

    def show_plugins(self) -> None:
        """Manage and run built-in plugins provided by the REAPER host."""
        window = tk.Toplevel(self)
        window.title("REAPER — внутренние продукты")
        window.geometry("820x560")
        window.minsize(640, 420)
        window.transient(self)
        frame = ttk.Frame(window, padding=12)
        frame.pack(fill="both", expand=True)
        ttk.Label(frame, text="Внутренние продукты REAPER", style="PaneTitle.TLabel").pack(anchor="w")
        ttk.Label(frame, text="Единая среда · общие API · отдельные зоны ответственности").pack(anchor="w", pady=(2, 10))
        table = ttk.Treeview(frame, columns=("domain", "purpose", "service"), show="tree headings")
        table.heading("#0", text="Продукт")
        table.heading("domain", text="Направление")
        table.heading("purpose", text="Назначение")
        table.heading("service", text="Основная операция")
        table.column("#0", width=130, stretch=False)
        table.column("domain", width=150, stretch=False)
        table.column("purpose", width=330, stretch=True)
        table.column("service", width=170, stretch=False)
        for item in list_products():
            table.insert("", "end", text=item["name"], values=(item["domain"], item["purpose"], item["primary_service"]))
        table.pack(fill="both", expand=True)
        ttk.Label(frame, text="Сервисы работают в Python reference runtime; нативная C17-паритетность не заявляется.").pack(anchor="w", pady=(8, 0))

    def show_app_suite(self) -> None:
        """Browse the exact built-in JSON application registry without executing it."""
        try:
            catalog = list_builtin_apps()
            applications = catalog.get("applications", [])
            if not isinstance(applications, list):
                raise ValueError("The application registry did not return a list.")
        except (OSError, ValueError, TypeError, RuntimeError) as exc:
            messagebox.showerror(
                "Application catalogue unavailable",
                str(exc),
                parent=self,
            )
            return

        window = tk.Toplevel(self)
        window.title("Reaper Studio · Built-in Applications")
        window.geometry("1080x680")
        window.minsize(820, 520)
        window.transient(self)

        root = ttk.Frame(window, padding=14)
        root.pack(fill="both", expand=True)
        header = ttk.Frame(root)
        header.pack(fill="x")
        ttk.Label(
            header,
            text="BUILT-IN APPLICATION SUITE",
            style="PaneTitle.TLabel",
        ).pack(side="left")
        ttk.Label(
            header,
            text=f"{len(applications)} registered handlers · {catalog.get('runtime', 'reference runtime')}",
            style="Muted.TLabel",
        ).pack(side="right")

        filter_row = ttk.Frame(root)
        filter_row.pack(fill="x", pady=(10, 8))
        query = tk.StringVar()
        ttk.Label(filter_row, text="Поиск").pack(side="left")
        search = ttk.Entry(filter_row, textvariable=query)
        search.pack(side="left", fill="x", expand=True, padx=(8, 0))

        split = ttk.Panedwindow(root, orient="horizontal")
        split.pack(fill="both", expand=True)
        left = ttk.Frame(split, padding=(0, 0, 8, 0))
        right = ttk.Frame(split, padding=(8, 0, 0, 0))
        split.add(left, weight=2)
        split.add(right, weight=3)

        table = ttk.Treeview(
            left,
            columns=("category", "scope"),
            show="tree headings",
            selectmode="browse",
        )
        table.heading("#0", text="Application")
        table.heading("category", text="Category")
        table.heading("scope", text="Execution boundary")
        table.column("#0", width=175, stretch=True)
        table.column("category", width=115, stretch=False)
        table.column("scope", width=165, stretch=True)
        scroll = ttk.Scrollbar(left, orient="vertical", command=table.yview)
        table.configure(yscrollcommand=scroll.set)
        table.pack(side="left", fill="both", expand=True)
        scroll.pack(side="right", fill="y")

        detail_title = tk.StringVar(value="Выберите приложение")
        detail_meta = tk.StringVar(value="Registry-backed application details")
        ttk.Label(
            right,
            textvariable=detail_title,
            style="PaneTitle.TLabel",
        ).pack(anchor="w")
        ttk.Label(
            right,
            textvariable=detail_meta,
            style="Muted.TLabel",
        ).pack(anchor="w", pady=(2, 10))

        details = ScrolledText(
            right,
            wrap="word",
            font=("Cascadia Mono", 9),
            height=18,
            state="disabled",
        )
        details.pack(fill="both", expand=True)
        details.configure(
            background="#0A0A0A",
            foreground="#FFFFFF",
            insertbackground="#FFE600",
            selectbackground="#CCA000",
            selectforeground="#0A0A0A",
            relief="flat",
            highlightthickness=1,
            highlightbackground="#4A4A4A",
            highlightcolor="#F7FF00",
        )

        by_id = {
            str(item.get("id", "")): item
            for item in applications
            if isinstance(item, dict) and item.get("id")
        }

        def write_details(value: str) -> None:
            details.configure(state="normal")
            details.delete("1.0", "end")
            details.insert("1.0", value)
            details.configure(state="disabled")

        def render_detail(app_id: str) -> None:
            item = by_id.get(app_id)
            if item is None:
                return
            title = str(item.get("title", app_id))
            category = str(item.get("category", "uncategorized"))
            description = str(item.get("description", ""))
            input_contract = str(item.get("input", "Not specified"))
            scope = str(item.get("scope", "Not specified"))
            detail_title.set(title)
            detail_meta.set(f"{app_id}  ·  {category}")
            write_details(
                f"APPLICATION\n{title}\n\n"
                f"ID\n{app_id}\n\n"
                f"DESCRIPTION\n{description}\n\n"
                f"INPUT CONTRACT\n{input_contract}\n\n"
                f"EXECUTION BOUNDARY\n{scope}\n\n"
                "RUNTIME\n"
                f"{catalog.get('runtime', 'Reaper reference runtime')}\n\n"
                "DISCOVERY COMMAND\n"
                f"python -m reaper apps describe {app_id}\n\n"
                "This catalogue reads the registered manifest only. "
                "Use the documented CLI input contract for an explicit invocation. "
                "Workspace mutation and build/verify handlers keep their plan-bound approval requirements."
            )

        def populate(*_args: object) -> None:
            term = query.get().strip().casefold()
            for row in table.get_children():
                table.delete(row)
            for app_id in sorted(by_id):
                item = by_id[app_id]
                searchable = " ".join(
                    str(item.get(key, ""))
                    for key in ("id", "title", "category", "description", "input", "scope")
                ).casefold()
                if term and term not in searchable:
                    continue
                table.insert(
                    "",
                    "end",
                    iid=app_id,
                    text=str(item.get("title", app_id)),
                    values=(
                        str(item.get("category", "")),
                        str(item.get("scope", "")),
                    ),
                )
            visible = table.get_children()
            if visible:
                table.selection_set(visible[0])
                table.focus(visible[0])
                render_detail(visible[0])
            else:
                detail_title.set("Совпадений нет")
                detail_meta.set("Измените поисковый запрос")
                write_details("No registered application matches the current filter.")

        def copy_selected_id() -> None:
            selection = table.selection()
            if not selection:
                return
            window.clipboard_clear()
            window.clipboard_append(selection[0])
            self.status.set(f"Copied application ID: {selection[0]}")

        def copy_discovery_command() -> None:
            selection = table.selection()
            if not selection:
                return
            command = f"python -m reaper apps describe {selection[0]}"
            window.clipboard_clear()
            window.clipboard_append(command)
            self.status.set(f"Copied: {command}")

        table.bind(
            "<<TreeviewSelect>>",
            lambda _event: render_detail(table.selection()[0]) if table.selection() else None,
        )
        query.trace_add("write", populate)
        buttons = ttk.Frame(right)
        buttons.pack(fill="x", pady=(8, 0))
        ttk.Button(buttons, text="Копировать ID", command=copy_selected_id).pack(side="left")
        ttk.Button(
            buttons,
            text="Копировать CLI-команду",
            command=copy_discovery_command,
            style="Primary.TButton",
        ).pack(side="left", padx=8)
        ttk.Label(
            root,
            text="19 JSON/CLI handlers · not 19 native GUI programs · host effects remain capability- and approval-gated.",
            style="Muted.TLabel",
        ).pack(anchor="w", pady=(9, 0))

        populate()
        search.focus_set()

    def _build_toolbar(self) -> None:
        bar = ttk.Frame(self, style="BrandHeader.TFrame", padding=(16, 0, 16, 12))
        bar.pack(fill="x")

        def make_group(parent: ttk.Frame, label: str) -> ttk.Frame:
            card = ttk.Frame(parent, style="ToolbarGroup.TFrame", padding=(9, 7))
            card.pack(side="left", padx=(0, 8), fill="y")
            ttk.Label(card, text=label, style="ToolbarGroupLabel.TLabel").pack(anchor="w")
            row = ttk.Frame(card, style="ToolbarGroupContent.TFrame")
            row.pack(fill="x")
            return row

        project_group = make_group(bar, "ПРОЕКТ")
        for label, command in (
            ("Создать", self.new_file),
            ("Открыть", self.open_file),
            ("Папка", self.open_folder),
            ("Kaskad", self.open_kaskad_workspace),
            ("Сохранить", self.save_file),
        ):
            ttk.Button(
                project_group,
                text=label,
                command=command,
                style="Toolbar.TButton",
            ).pack(side="left", padx=(0, 4))

        analysis_group = make_group(bar, "АНАЛИЗ")
        ttk.Button(
            analysis_group,
            text="Проверить",
            command=self.check_source,
            style="Toolbar.TButton",
        ).pack(side="left", padx=(0, 4))
        ttk.Button(
            analysis_group,
            text="AST",
            command=self.inspect_ast,
            style="Toolbar.TButton",
        ).pack(side="left")

        execute_group = make_group(bar, "ЗАПУСК")
        ttk.Button(
            execute_group,
            text="▶ Запустить",
            command=self.run_source,
            style="Primary.TButton",
        ).pack(side="left", padx=(0, 4))
        ttk.Button(
            execute_group,
            text="Отладка",
            command=self.debug_source,
            style="Toolbar.TButton",
        ).pack(side="left", padx=(0, 4))
        ttk.Button(
            execute_group,
            text="Точка останова",
            command=self.toggle_breakpoint,
            style="Toolbar.TButton",
        ).pack(side="left")

        runtime_group = make_group(bar, "СРЕДА")
        runtime_menu = self._make_menu(runtime_group)
        runtime_menu.add_command(label="Запустить JavaScript", command=self.run_node_source)
        runtime_menu.add_command(label="Проверить JavaScript", command=self.check_node_source)
        runtime_menu.add_command(
            label="Отладка JavaScript (Node Inspector)",
            command=lambda: self.run_node_source(inspect=True),
        )
        runtime_menu.add_command(label="Остановить процесс Node.js", command=self.stop_node_source)
        runtime_menu.add_separator()
        runtime_menu.add_command(label="Запустить npm-команду…", command=self.run_noo_tah_npm)
        runtime_menu.add_command(label="Диагностика Node.js", command=self.noo_tah_doctor)
        ttk.Menubutton(
            runtime_group,
            text="NOO TAH  ▾",
            menu=runtime_menu,
            style="Toolbar.TMenubutton",
        ).pack(side="left")

        self.file_label = tk.StringVar(value="Untitled.rpr")
        badge = ttk.Frame(bar, style="ToolbarGroup.TFrame", padding=(9, 7))
        badge.pack(side="right", padx=(8, 0), fill="y")
        ttk.Label(badge, text="АКТИВНЫЙ ФАЙЛ", style="ToolbarGroupLabel.TLabel").pack(anchor="w")
        ttk.Label(
            badge,
            textvariable=self.file_label,
            style="FileBadge.TLabel",
        ).pack(anchor="w")

    def _build_workspace(self) -> None:
        """Compose the three-zone Mora shell around the existing Reaper workspace."""
        outer = ttk.Panedwindow(self, orient="horizontal")
        outer.pack(fill="both", expand=True, padx=16, pady=(0, 10))
        project = ttk.Frame(outer, width=250, style="Pane.TFrame")
        main = ttk.Frame(outer, style="Workbench.TFrame")
        outer.add(project, weight=1)
        outer.add(main, weight=5)
        outer.add(inspector, weight=1)

        project_header = ttk.Frame(project, style="PaneHeader.TFrame", padding=(12, 9))
        project_header.pack(fill="x", padx=6, pady=(6, 4))
        ttk.Label(project_header, text="ОБЗОР ПРОЕКТА", style="PaneHeaderTitle.TLabel").pack(anchor="w")
        ttk.Label(project_header, text="ПАПКИ  /  ФАЙЛЫ", style="PaneHeaderMeta.TLabel").pack(anchor="w", pady=(2, 0))

        self.project_tree = ttk.Treeview(
            project,
            show="tree",
            selectmode="browse",
        )
        self.project_tree.pack(fill="both", expand=True, padx=6, pady=(0, 6))
        self.project_tree.bind("<Double-1>", self._open_tree_selection)
        self.project_tree.bind("<Return>", self._open_tree_selection)
        self.project_hint = ttk.Label(explorer, text="Open a folder to browse project files.",
                                      style="Studio.Meta.TLabel", wraplength=170, justify="left")
        self.project_hint.pack(anchor="w", padx=12, pady=(0, 12))

        self.project_empty = ttk.Frame(
            project,
            style="ProjectEmpty.TFrame",
            padding=(14, 15),
        )
        ttk.Label(
            self.project_empty,
            text="Проект не открыт",
            style="EmptyTitle.TLabel",
        ).pack(anchor="w")
        ttk.Label(
            self.project_empty,
            text="Откройте папку, чтобы увидеть исходники, модули и тесты.",
            style="EmptyBody.TLabel",
            wraplength=210,
            justify="left",
        ).pack(anchor="w", pady=(7, 13))
        ttk.Button(
            self.project_empty,
            text="Открыть папку проекта",
            command=self.open_folder,
            style="Primary.TButton",
        ).pack(fill="x")
        self.project_empty.place(relx=0.5, rely=0.53, relwidth=0.88, anchor="center")

        panes = ttk.Panedwindow(main, orient="vertical")
        panes.pack(fill="both", expand=True, padx=6, pady=6)
        editor_frame = ttk.Frame(panes, style="Pane.TFrame")
        output_frame = ttk.Frame(panes, style="Pane.TFrame")
        panes.add(editor_frame, weight=4)
        panes.add(output_frame, weight=1)

        editor_header = ttk.Frame(editor_frame, style="PaneHeader.TFrame", padding=(12, 8))
        editor_header.pack(fill="x", padx=5, pady=(5, 4))
        ttk.Label(
            editor_header,
            text="РЕДАКТОР ИСХОДНОГО КОДА",
            style="PaneHeaderTitle.TLabel",
        ).pack(side="left")
        self.editor_meta = tk.StringVar(value="UNTITLED.RPR  ·  UTF-8 / LF")
        ttk.Label(
            editor_header,
            textvariable=self.editor_meta,
            style="PaneHeaderMeta.TLabel",
        ).pack(side="right")

        editor_shell = ttk.Frame(editor_frame, style="Inset.TFrame")
        editor_shell.pack(fill="both", expand=True, padx=5, pady=(0, 5))
        palette = getattr(self, "_dak_palette", {})
        self.line_numbers = tk.Canvas(
            editor_shell,
            width=46,
            highlightthickness=0,
            background=palette.get("elevated", "#1F1F1F"),
            bd=0,
        )
        self.line_numbers.pack(side="left", fill="y")
        self.editor = ScrolledText(
            editor_shell,
            wrap="none",
            undo=True,
            maxundo=-1,
            font=self._editor_font,
            tabs=("4c",),
            padx=12,
            pady=12,
        )
        self.editor.pack(side="left", fill="both", expand=True)
        self.editor.configure(
            takefocus=True,
            highlightthickness=1,
            highlightbackground=palette.get("border", "#3A3A3A"),
            highlightcolor=palette.get("focus", "#FFE45C"),
            insertwidth=2,
        )
        self.editor.tag_configure("keyword", foreground="#7c3aed")
        self.editor.tag_configure("string", foreground="#0f766e")
        self.editor.tag_configure("number", foreground="#b45309")
        self.editor.tag_configure("comment", foreground="#64748b", font=("Cascadia Code", 10, "italic"))
        self.editor.bind("<<Modified>>", self._on_modified)
        self.editor.bind("<KeyRelease>", self._on_editor_key)
        self.editor.bind("<MouseWheel>", self._redraw_line_numbers)
        self.editor.bind("<ButtonRelease-1>", self._update_cursor_status)
        self.editor.bind("<Configure>", self._redraw_line_numbers)
        self.editor.bind("<Control-plus>", lambda _event: (self.adjust_editor_font(1), "break")[1])
        self.editor.bind("<Control-equal>", lambda _event: (self.adjust_editor_font(1), "break")[1])
        self.editor.bind("<Control-minus>", lambda _event: (self.adjust_editor_font(-1), "break")[1])
        self.editor.bind("<Control-0>", lambda _event: (self.reset_editor_font(), "break")[1])
        self.editor.bind("<Control-MouseWheel>", self._editor_zoom_wheel)
        self.editor.bind("<Control-Button-4>", lambda _event: (self.adjust_editor_font(1), "break")[1])
        self.editor.bind("<Control-Button-5>", lambda _event: (self.adjust_editor_font(-1), "break")[1])
        self.editor.bind("<Down>", self._completion_key)
        self.editor.bind("<Up>", self._completion_key)
        self.editor.bind("<Return>", self._completion_key, add="+")
        self.editor.bind("<Escape>", self._completion_key, add="+")

        output_header = ttk.Frame(output_frame, style="PaneHeader.TFrame", padding=(12, 7))
        output_header.pack(fill="x", padx=5, pady=(5, 4))
        ttk.Label(
            output_header,
            text="ВЫВОД / ОТЛАДКА",
            style="PaneHeaderTitle.TLabel",
        ).pack(side="left")
        ttk.Label(
            output_header,
            text="ЖУРНАЛ  ·  ПЕРЕМЕННЫЕ  ·  ДИАГНОСТИКА",
            style="PaneHeaderMeta.TLabel",
        ).pack(side="left", padx=(12, 0))
        ttk.Button(
            output_header,
            text="Очистить",
            command=self.clear_output,
            style="Toolbar.TButton",
        ).pack(side="right")

        tabs = ttk.Notebook(output_frame)
        tabs.pack(fill="both", expand=True, padx=5, pady=(0, 5))
        output_page = ttk.Frame(tabs)
        variables_page = ttk.Frame(tabs)
        stack_page = ttk.Frame(tabs)
        types_page = ttk.Frame(tabs)
        tabs.add(output_page, text="Output")
        tabs.add(variables_page, text="Variables")
        tabs.add(stack_page, text="Call Stack")
        tabs.add(types_page, text="Diagnostics")
        self.output_tabs = tabs
        self.output = ScrolledText(
            output_page,
            height=9,
            wrap="word",
            font=("Cascadia Code", 10),
            state="disabled",
            padx=10,
            pady=9,
        )
        self.output.pack(fill="both", expand=True)
        self.type_view = ttk.Treeview(
            types_page,
            columns=("file", "line", "column", "severity", "code", "message"),
            show="headings",
            selectmode="browse",
        )
        for column, heading, width, stretch in (
            ("file", "File", 190, False),
            ("line", "Line", 65, False),
            ("column", "Column", 70, False),
            ("severity", "Severity", 95, False),
            ("code", "Code", 110, False),
            ("message", "Diagnostic", 550, True),
        ):
            self.type_view.heading(column, text=heading)
            self.type_view.column(
                column,
                width=width,
                anchor="w" if column in {"file", "code", "message"} else "center",
                stretch=stretch,
            )
        self.type_view.pack(fill="both", expand=True)
        self.type_view.bind("<Double-1>", self._open_type_diagnostic)
        self.variables_view = ttk.Treeview(variables_page, columns=("value",), show="tree headings")
        self.variables_view.heading("#0", text="Name")
        self.variables_view.heading("value", text="Value")
        self.variables_view.column("#0", width=220, stretch=True)
        self.variables_view.column("value", width=520, stretch=True)
        self.variables_view.pack(fill="both", expand=True)
        self.stack_view = tk.Listbox(stack_page, font=("Cascadia Mono", 10))
        self.stack_view.pack(fill="both", expand=True)

        ttk.Label(inspector, text="ИНСПЕКТОР", style="PaneTitle.TLabel", padding=(8, 8)).pack(anchor="w")
        self.inspector_file = tk.StringVar(value="Untitled.rpr")
        self.inspector_project = tk.StringVar(value="Папка проекта не выбрана")
        self.inspector_cursor = tk.StringVar(value="Строка 1 · Колонка 1")
        self.inspector_runtime = tk.StringVar(value="Локальная среда готова")
        self.inspector_session = tk.StringVar(value="Ожидание команды")
        inspector_body = ttk.Frame(inspector, padding=(10, 6))
        inspector_body.pack(fill="both", expand=True)
        for heading, variable in (
            ("ТЕКУЩИЙ ФАЙЛ", self.inspector_file),
            ("ПРОЕКТ", self.inspector_project),
            ("КУРСОР", self.inspector_cursor),
            ("СРЕДА", self.inspector_runtime),
            ("СЕССИЯ", self.inspector_session),
        ):
            ttk.Label(inspector_body, text=heading, style="Muted.TLabel").pack(anchor="w", pady=(10, 2))
            ttk.Label(inspector_body, textvariable=variable, wraplength=220, justify="left").pack(anchor="w", fill="x")
        ttk.Separator(inspector_body).pack(fill="x", pady=14)
        ttk.Label(inspector_body, text="MORA SHELL", style="PaneTitle.TLabel").pack(anchor="w")
        ttk.Label(
            inspector_body,
            text="Навигация · рабочая область · инспектор\nЛокальная сессия · без скрытого сетевого обмена",
            wraplength=220, justify="left",
        ).pack(anchor="w", pady=(5, 0))
    def _build_statusbar(self) -> None:
        self.status = tk.StringVar(value="Готово · Reaper Studio")
        self.cursor_status = tk.StringVar(value="Стр. 1, Столб. 1")
        bar = ttk.Frame(self, style="Status.TFrame", padding=(12, 7))
        bar.pack(fill="x", padx=16, pady=(0, 10))
        ttk.Label(
            bar,
            textvariable=self.status,
            style="Status.TLabel",
            anchor="w",
        ).pack(side="left", fill="x", expand=True)
        ttk.Label(
            bar,
            text="UTF-8  ·  LF",
            style="Instrument.TLabel",
        ).pack(side="right", padx=(12, 0))
        ttk.Label(
            bar,
            textvariable=self.cursor_status,
            style="Status.TLabel",
            anchor="e",
        ).pack(side="right", padx=(12, 0))

    def _insert_starter(self) -> None:
        """Populate the editor with the checked-in starter sample."""
        self.editor.delete("1.0", "end")
        self.editor.insert("1.0", STARTER)
        self.editor.edit_modified(False)
        self._sync_language_document()
        self._dirty = False
        self._refresh_title()
        self._schedule_highlight()
        self._update_cursor_status()
        self.refresh_architecture_inspector()

    def _editor_zoom_wheel(self, event: tk.Event) -> str:
        if getattr(event, "delta", 0) == 0:
            return "break"
        self.adjust_editor_font(1 if event.delta > 0 else -1)
        return "break"

    def adjust_editor_font(self, delta: int) -> None:
        """Adjust code readability without changing source or panel geometry."""
        self._editor_font_size = bounded_editor_font_size(self._editor_font_size, delta)
        self._editor_font.configure(size=self._editor_font_size)
        self.status.set(f"Размер текста редактора: {self._editor_font_size} pt")
        self._redraw_line_numbers()

    def reset_editor_font(self) -> None:
        self._editor_font_size = 14
        self._editor_font.configure(size=self._editor_font_size)
        self.status.set("Размер текста редактора сброшен: 14 pt")
        self._redraw_line_numbers()

    def _bind_shortcuts(self) -> None:
        bindings = {
            "<Control-n>": self.new_file, "<Control-o>": self.open_file,
            "<Control-s>": self.save_file, "<Control-Shift-S>": self.save_as,
            "<Control-f>": self.find_text, "<Control-g>": self.goto_line,
            "<Control-Shift-I>": self.format_source,
            "<F5>": self.run_source, "<Shift-F5>": self.check_source,
            "<Control-Shift-a>": self.inspect_ast,
            "<Control-Alt-a>": self.show_app_suite,
            "<F9>": self.toggle_breakpoint,
            "<Control-plus>": lambda: self.adjust_editor_font(1),
            "<Control-equal>": lambda: self.adjust_editor_font(1),
            "<Control-minus>": lambda: self.adjust_editor_font(-1),
            "<Control-0>": self.reset_editor_font,
            "<Control-comma>": self.show_motion_settings,
            "<Control-Shift-p>": self.open_portfolio_workspace,
        }
        for sequence, callback in bindings.items():
            self.bind_all(sequence, lambda _event, fn=callback: (fn(), "break")[1])
        self.editor.bind("<Control-space>", self._open_completion_popup, add="+")
        try:
            self.editor.bind("<Command-space>", self._open_completion_popup, add="+")
        except tk.TclError:
            pass
        self.editor.bind("<Down>", lambda _event: self._move_completion_selection(1), add="+")
        self.editor.bind("<Up>", lambda _event: self._move_completion_selection(-1), add="+")
        self.editor.bind("<Return>", self._accept_completion, add="+")
        self.editor.bind("<Tab>", self._accept_completion, add="+")
        self.editor.bind("<Escape>", self._dismiss_completion, add="+")

    def apply_visual_theme(self) -> None:
        mode = self._theme_mode.get()
        if mode == "system":
            colors = apply_ui_theme(self, "system")
            self._theme_name = colors["mode"]
        else:
            self._theme_name = apply_theme(self, "reaper-studio", mode)
        self._configure_styles()
        self._apply_menu_theme()
        self._apply_brand_strip_theme()
        self._apply_editor_visuals()
        rpr_editor = getattr(self, "_rpr_file_editor_window", None)
        if self._widget_exists(rpr_editor):
            rpr_editor.apply_host_theme()
        if hasattr(self, "run_button"):
            self.run_button.set_palette(self._studio_palette)

    def _apply_editor_visuals(self) -> None:
        """Apply Reaper 2027 opaque source and syntax surfaces."""
        palette = getattr(self, "_dak_palette", {})
        theme_name = getattr(self, "_dak_theme", self._theme_name)
        dark = theme_name in {"dark", "night", "mora"}

        editor_bg = palette.get("editor_bg", palette.get("surface", "#101519" if dark else "#FFFFFF"))
        editor_fg = palette.get("fg", "#E8EDF2" if dark else "#122C45")
        gutter_bg = palette.get("editor_gutter", palette.get("elevated", "#1B242A" if dark else "#EAF1FA"))
        border = palette.get("metal_edge", palette.get("border", "#31516F" if dark else "#CAD8E8"))
        focus = palette.get("focus", palette.get("blue", "#70A5FF" if dark else "#004E98"))
        selection = palette.get("selection", "#244F82" if dark else "#D9E8FF")
        selection_fg = palette.get("selection_fg", editor_fg)

        self.editor.configure(
            background=editor_bg,
            foreground=editor_fg,
            insertbackground=editor_fg,
            selectbackground=selection,
            selectforeground=selection_fg,
            highlightbackground=border,
            highlightcolor=focus,
            highlightthickness=1,
            borderwidth=0,
        )
        self.line_numbers.configure(
            background=gutter_bg,
            highlightbackground=border,
            highlightcolor=focus,
            highlightthickness=1,
        )

        if theme_name == "mora":
            syntax = {
                "keyword": "#FFD700",
                "string": "#70D39A",
                "number": "#E8C66A",
                "comment": "#A6A9AF",
            }
        elif dark:
            syntax = {
                "keyword": "#9ACBFF",
                "string": "#8ED6B2",
                "number": "#EACB83",
                "comment": "#A1B6C1",
            }
        else:
            syntax = {
                "keyword": "#174EA6",
                "string": "#167B63",
                "number": "#825A12",
                "comment": "#617387",
            }
        for token, color in syntax.items():
            self.editor.tag_configure(token, foreground=color)
        self.editor.tag_configure(
            "syntax_comment", foreground=syntax["comment"],
            font=("Cascadia Code", 10, "italic")
        )
        self.editor.tag_configure(
            "syntax_reserved", foreground=syntax["reserved"],
            font=("Cascadia Code", 10, "italic")
        )
        for token, color in syntax.items():
            self.editor.tag_configure(f"syntax_{token}", foreground=color)
        self.editor.tag_configure(
            "syntax_comment", foreground=syntax["comment"],
            font=("Cascadia Code", 10, "italic")
        )
        self.editor.tag_configure(
            "syntax_reserved", foreground=syntax["reserved"],
            font=("Cascadia Code", 10, "italic")
        )
        self.editor.tag_configure("syntax_declaration", font=("Cascadia Code", 10, "bold"))
        self.editor.tag_configure("syntax_control", font=("Cascadia Code", 10, "bold"))
        self.editor.tag_configure("syntax_escape", font=("Cascadia Code", 10, "bold"))
        self.editor.tag_configure("syntax_invalid", underline=1)
        self.editor.tag_configure(
            "reference", background=selection, foreground=selection_fg
        )
        for widget in getattr(self, "_material_widgets", []):
            setter = getattr(widget, "set_palette", None)
            if callable(setter):
                setter(palette)
        self._draw_brand_strip()
        self._redraw_line_numbers()

    def apply_mora_persona(self) -> None:
        """Persist the selected character-derived MORA accent family."""
        self._mora_persona_name = set_persona_accent(
            self, "reaper-studio", self._mora_persona_mode.get()
        )
        self._apply_editor_visuals()

    def toggle_ui_theme(self) -> None:
        self._hide_completion_popup()
        self._theme_name = toggle_theme(self, "reaper-studio")
        self._theme_mode.set(self._theme_name)
        self._configure_styles()
        self._apply_menu_theme()
        self._apply_brand_strip_theme()
        self._apply_editor_visuals()
        rpr_editor = getattr(self, "_rpr_file_editor_window", None)
        if self._widget_exists(rpr_editor):
            rpr_editor.apply_host_theme()
        if hasattr(self, "run_button"):
            self.run_button.set_palette(self._studio_palette)



    def _offer_recovery(self) -> None:
        snapshot = self._recovery_store.load()
        if snapshot is None:
            return
        answer = messagebox.askyesno(
            "Восстановление Reaper Studio",
            "Найден локальный черновик после предыдущего сеанса.\n\n"
            "Восстановить его в редактор? Исходный файл не будет изменён.",
            parent=self,
        )
        if not answer:
            self._recovery_store.clear()
            return

        recovered_path = Path(snapshot.source_path) if snapshot.source_path else None
        external_conflict = False
        if recovered_path and recovered_path.exists():
            current_digest = file_digest(recovered_path) if recovered_path.is_file() else None
            if not snapshot.baseline_digest or current_digest != snapshot.baseline_digest:
                recovered_path = None
                external_conflict = True
                self._saved_disk_digest = None
            else:
                self._saved_disk_digest = snapshot.baseline_digest
        else:
            self._saved_disk_digest = snapshot.baseline_digest

        self.current_file = recovered_path
        self.editor.delete("1.0", "end")
        self.editor.insert("1.0", snapshot.content)
        self.editor.edit_modified(False)
        self._dirty = True
        self._refresh_title()
        if recovered_path:
            self.status.set(f"Восстановлен локальный черновик: {recovered_path}")
        elif external_conflict:
            self.status.set("Черновик восстановлен отдельно: исходный файл изменился или его версию нельзя проверить.")
        else:
            self.status.set("Восстановлен локальный черновик как новый файл.")
        self._schedule_highlight()

    def _schedule_recovery_checkpoint(self) -> None:
        if self._closing:
            return
        self._recovery_job = self.after(2000, self._checkpoint_recovery)

    def _checkpoint_recovery(self) -> None:
        self._recovery_job = None
        if self._closing:
            return
        content = self._source()
        if self._dirty:
            saved = self._recovery_store.save(
                content,
                self.current_file,
                self._saved_disk_digest,
            )
            if not saved:
                self.status.set(
                    "Локальное восстановление не обновлено: черновик слишком велик или хранилище недоступно."
                )
        else:
            self._recovery_store.clear()
        self._schedule_recovery_checkpoint()

    def _source_name(self) -> str:
        return str(self.current_file) if self.current_file else "<editor>"

    def _source(self) -> str:
        return self.editor.get("1.0", "end-1c")

    def _refresh_title(self) -> None:
        name = self.current_file.name if self.current_file else "Untitled.rpr"
        marker = " •" if self._dirty else ""
        self.file_label.set(name + marker)
        if hasattr(self, "editor_meta"):
            suffix = self.current_file.suffix.upper() if self.current_file else ".RPR"
            self.editor_meta.set(f"{name.upper()}  ·  {suffix}  ·  UTF-8 / LF")
        self.title(f"{APP_TITLE} — {name}{marker}")

    def _on_modified(self, _event: tk.Event | None = None) -> None:
        if self.editor.edit_modified():
            self._dirty = True
            self.editor.edit_modified(False)
            self._refresh_title()
            self._redraw_line_numbers()
            if hasattr(self, "editor_document_state"):
                self.editor_document_state.set("REAPER  /  .rpr  /  UNSAVED")
            if hasattr(self, "architecture_status"):
                self.architecture_status.set("SOURCE CHANGED  /  REFRESHING")
                self._schedule_architecture_refresh()


    def _open_completion_popup(self, _event: tk.Event | None = None) -> str:
        """Show local Reaper-language completions without taking editor focus."""
        if self.current_file and self.current_file.suffix.casefold() in {".js", ".mjs", ".cjs"}:
            return "break"

        source = self.editor.get("1.0", "end-1c")
        uri = (
            self.current_file.resolve().as_uri()
            if self.current_file
            else "untitled:///buffer.rpr"
        )
        if self._language_uri and self._language_uri != uri:
            self._language_service.close(self._language_uri)
        self._language_uri = uri
        self._language_version += 1
        self._language_service.open(uri, source, self._language_version)

        word_start = self.editor.index("insert wordstart")
        prefix = self.editor.get(word_start, "insert")
        self._completion_replace_start = (
            word_start if prefix else self.editor.index("insert")
        )
        try:
            items = self._language_service.completion(uri, prefix)
        except (KeyError, TypeError, ValueError):
            self.status.set("Автодополнение временно недоступно")
            return "break"

        self._completion_items = items[:14]
        if not self._completion_items:
            self._dismiss_completion()
            return "break"

        if self._completion_window is None or not self._completion_window.winfo_exists():
            popup = tk.Toplevel(self)
            self._completion_window = popup
            popup.transient(self)
            popup.overrideredirect(True)
            frame = tk.Frame(
                popup,
                bd=1,
                relief="solid",
                highlightthickness=1,
                highlightbackground="#777777",
            )
            frame.pack(fill="both", expand=True)
            listing = tk.Listbox(
                frame,
                height=min(10, len(self._completion_items)),
                width=46,
                activestyle="none",
                exportselection=False,
                takefocus=0,
                borderwidth=0,
                highlightthickness=0,
            )
            listing.pack(fill="both", expand=True)
            listing.bind("<ButtonRelease-1>", self._accept_completion, add="+")
            self._completion_list = listing
        else:
            self._completion_list.delete(0, "end")

        listing = self._completion_list
        if listing is None:
            return "break"
        listing.delete(0, "end")
        for item in self._completion_items:
            listing.insert("end", f"{item['label']}    · {item['kind']}")
        listing.selection_set(0)
        listing.activate(0)

        self._completion_window.update_idletasks()
        cursor_box = self.editor.bbox("insert")
        if cursor_box:
            cursor_x, cursor_y, _cursor_width, cursor_height = cursor_box
            anchor = (
                self.editor.winfo_rootx() + cursor_x,
                self.editor.winfo_rooty() + cursor_y + cursor_height,
            )
        else:
            anchor = (self.editor.winfo_rootx(), self.editor.winfo_rooty())
        place_popup_window(
            self._completion_window,
            self,
            360,
            min(280, max(72, 28 * min(10, len(self._completion_items)))),
            anchor=anchor,
            gap=2,
        )
        self.editor.focus_set()
        self.status.set(f"Автодополнение: {len(self._completion_items)} вариантов")
        return "break"

    def _move_completion_selection(self, delta: int) -> str | None:
        listing = self._completion_list
        if not self._completion_window or not self._completion_window.winfo_exists() or listing is None:
            return None
        if not self._completion_items:
            return "break"
        current = listing.curselection()
        index = current[0] if current else 0
        next_index = (index + delta) % len(self._completion_items)
        listing.selection_clear(0, "end")
        listing.selection_set(next_index)
        listing.activate(next_index)
        listing.see(next_index)
        return "break"

    def _accept_completion(self, _event: tk.Event | None = None) -> str | None:
        listing = self._completion_list
        if not self._completion_window or not self._completion_window.winfo_exists() or listing is None:
            return None
        selection = listing.curselection()
        if not selection or selection[0] >= len(self._completion_items):
            self._dismiss_completion()
            return "break"
        label = self._completion_items[selection[0]]["label"]
        start = self._completion_replace_start or self.editor.index("insert")
        self.editor.delete(start, "insert")
        self.editor.insert(start, label)
        self._dismiss_completion()
        self._schedule_highlight()
        self._update_cursor_status()
        return "break"

    def _dismiss_completion(self, _event: tk.Event | None = None) -> str:
        popup = self._completion_window
        self._completion_window = None
        self._completion_list = None
        self._completion_items = []
        self._completion_replace_start = None
        if popup is not None:
            try:
                if popup.winfo_exists():
                    popup.destroy()
            except tk.TclError:
                pass
        try:
            self.editor.focus_set()
        except tk.TclError:
            pass
        return "break"

    def _on_editor_key(self, _event: tk.Event | None = None) -> None:
        self._schedule_highlight()
        self._update_cursor_status()
        self._sync_language_document()
        character = getattr(event, "char", "") if event is not None else ""
        if character and (character.isalnum() or character == "_"):
            if self._completion_job is not None:
                self.after_cancel(self._completion_job)
            self._completion_job = self.after(180, self._show_completion_popup)
        else:
            self._hide_completion_popup()

    def _sync_language_document(self) -> None:
        """Keep the active editor buffer indexed by the existing language service."""
        text = self._source()
        self._language_version += 1
        if self._language_version == 1:
            self.language_service.open(self._language_uri, text, self._language_version)
        else:
            self.language_service.change(self._language_uri, self._language_version, [{"text": text}])

    def _show_completion_popup(self) -> None:
        self._completion_job = None
        try:
            word_start = self.editor.index("insert wordstart")
            prefix = self.editor.get(word_start, "insert")
            if len(prefix) < 2:
                self._hide_completion_popup()
                return
            candidates = self.language_service.completion(self._language_uri, prefix)
            self._completion_items = [
                item for item in candidates
                if item["label"].casefold().startswith(prefix.casefold())
            ][:8]
            if not self._completion_items:
                self._hide_completion_popup()
                return
            if self._completion_window is None or not self._completion_window.winfo_exists():
                self._completion_window = ttk.Frame(self._editor_frame, style="Studio.Pane.TFrame", padding=4)
                self._completion_frame = tk.Frame(
                    self._completion_window,
                    background=self._studio_palette["surface"],
                    highlightthickness=1,
                    highlightbackground=self._studio_palette["border"],
                )
                self._completion_frame.pack(fill="x", expand=True)
                self._completion_list = tk.Listbox(
                    self._completion_frame, height=5, width=31, activestyle="none",
                    exportselection=False, relief="flat", borderwidth=0,
                    font=(mono_font, 9), highlightthickness=0)
                self._completion_list.pack(side="left", fill="both", expand=True, padx=4, pady=4)
                detail = tk.Frame(
                    self._completion_frame, background=self._studio_palette["elevated"], width=175
                )
                detail.pack(side="left", fill="y", padx=(0, 4), pady=4)
                detail.pack_propagate(False)
                tk.Label(detail, text="RPR COMPLETION", anchor="w",
                         background=self._studio_palette["elevated"], foreground=self._studio_palette["muted"],
                         font=(ui_font, 8, "bold")).pack(fill="x", padx=9, pady=(9, 5))
                self._completion_name = tk.StringVar(value="Select a symbol")
                tk.Label(detail, textvariable=self._completion_name, anchor="w",
                         background=self._studio_palette["elevated"], foreground=self._studio_palette["fg"],
                         font=(mono_font, 10, "bold"), wraplength=150, justify="left").pack(fill="x", padx=9, pady=4)
                self._completion_kind = tk.StringVar(value="Language vocabulary")
                tk.Label(detail, textvariable=self._completion_kind, anchor="w",
                         background=self._studio_palette["elevated"], foreground=self._studio_palette["muted"],
                         font=(ui_font, 8)).pack(fill="x", padx=9, pady=(2, 9))
                self._completion_list.bind("<<ListboxSelect>>", self._completion_selection_changed)
                self._completion_list.bind("<Double-Button-1>", lambda _event: self._accept_completion())
                self._completion_list.bind("<Return>", lambda _event: self._accept_completion())
            palette = self._studio_palette
            self._completion_frame.configure(background=palette["surface"],
                                              highlightbackground=palette["border"])
            self._completion_list.configure(
                background=palette["surface"], foreground=palette["fg"],
                selectbackground=palette["selection"], selectforeground=palette["selection_fg"],
            )
            self._completion_list.delete(0, "end")
            for item in self._completion_items:
                self._completion_list.insert("end", f'{item["label"]:<22} {item["kind"]}')
            self._completion_list.selection_clear(0, "end")
            self._completion_list.selection_set(0)
            self._completion_list.activate(0)
            self._completion_selection_changed()
            if not self._completion_window.winfo_ismapped():
                self._completion_window.pack(fill="x", side="bottom", padx=5, pady=(0, 5))
        except (KeyError, tk.TclError, ValueError):
            self._hide_completion_popup()

    def _completion_selection_changed(self, _event: tk.Event | None = None) -> None:
        if not self._completion_items:
            return
        selection = self._completion_list.curselection()
        item = self._completion_items[selection[0] if selection else 0]
        self._completion_name.set(item["label"])
        self._completion_kind.set(f'{item["kind"].title()} · Reaper language service')

    def _completion_key(self, event: tk.Event) -> str | None:
        if (
            not self._completion_items
            or self._completion_window is None
            or not self._completion_window.winfo_exists()
            or not self._completion_window.winfo_ismapped()
        ):
            return None
        if event.keysym == "Escape":
            self._hide_completion_popup()
            return "break"
        if event.keysym == "Return":
            self._accept_completion()
            return "break"
        if event.keysym in {"Up", "Down"}:
            count = self._completion_list.size()
            if not count:
                return "break"
            selected = self._completion_list.curselection()
            current = selected[0] if selected else 0
            index = (current - 1 if event.keysym == "Up" else current + 1) % count
            self._completion_list.selection_clear(0, "end")
            self._completion_list.selection_set(index)
            self._completion_list.activate(index)
            self._completion_selection_changed()
            return "break"
        return None

    def _accept_completion(self) -> str:
        if not self._completion_items:
            return "break"
        selection = self._completion_list.curselection()
        label = self._completion_items[selection[0] if selection else 0]["label"]
        start = self.editor.index("insert wordstart")
        self.editor.delete(start, "insert")
        self.editor.insert(start, label)
        self.editor.mark_set("insert", f"{start}+{len(label)}c")
        self._hide_completion_popup()
        self.editor.focus_set()
        self._schedule_highlight()
        self._update_cursor_status()
        return "break"

    def _hide_completion_popup(self) -> None:
        if self._completion_job is not None:
            try:
                self.after_cancel(self._completion_job)
            except tk.TclError:
                pass
            self._completion_job = None
        self._completion_items = []
        if self._completion_window is not None:
            try:
                if self._completion_window.winfo_exists():
                    self._completion_window.pack_forget()
            except tk.TclError:
                pass

    def _confirm_discard(self) -> bool:
        if not self._dirty:
            return True
        answer = messagebox.askyesnocancel("Несохранённые изменения", "Сохранить изменения перед продолжением?", parent=self)
        if answer is None:
            return False
        if answer:
            return self.save_file()
        self._recovery_store.clear()
        return True

    def new_file(self) -> None:
        if not self._confirm_discard():
            return
        self.current_file = None
        self._document_snapshot = None
        self._studio_check_generation += 1
        self._studio_check_running = False
        self.editor.delete("1.0", "end")
        self._sync_language_document()
        self._dirty = False
        self._refresh_title()
        self.clear_output()
        self.status.set("Создан новый файл")
        if hasattr(self, "editor_document_state"):
            self.editor_document_state.set("REAPER  /  .rpr  /  UNSAVED")
        self._schedule_highlight()
        self.refresh_architecture_inspector()

    def open_file(self) -> None:
        if not self._confirm_discard():
            return
        filename = filedialog.askopenfilename(
            parent=self, filetypes=[("Reaper / JavaScript", "*.rpr *.most *.js *.mjs *.cjs"), ("Reaper / MOST", "*.rpr *.most"), ("JavaScript", "*.js *.mjs *.cjs"), ("Все файлы", "*.*")]
        )
        if filename:
            self._load_file(Path(filename))

    def _managed_relative_path(self, path: Path) -> str | None:
        if self._studio_backend is None or self._studio_project is None:
            return None
        try:
            relative = path.absolute().relative_to(self._studio_project.root)
        except ValueError:
            return None
        return relative.as_posix()

    def _load_file(self, path: Path) -> None:
        self._studio_check_generation += 1
        self._studio_check_running = False
        snapshot: DocumentSnapshot | None = None
        try:
            managed_path = self._managed_relative_path(path)
            if managed_path is not None and self._studio_backend is not None and self._studio_project is not None:
                snapshot = self._studio_backend.read_document(
                    self._studio_project.project_id,
                    managed_path,
                )
                content = snapshot.text
            else:
                content = path.read_text(encoding="utf-8")
        except (OSError, UnicodeError, StudioBackendError) as error:
            messagebox.showerror("Не удалось открыть файл", str(error), parent=self)
            return
        self.current_file = path
        self._document_snapshot = snapshot
        self.editor.delete("1.0", "end")
        self.editor.insert("1.0", content)
        self.editor.edit_modified(False)
        self._sync_language_document()
        self._dirty = False
        self._refresh_title()
        self.status.set(f"Открыт: {path}")
        self._schedule_highlight()
        self.refresh_architecture_inspector()

    def format_source(self) -> None:
        """Format the active Reaper source through the canonical bounded formatter."""
        if self.current_file is not None and self.current_file.suffix.lower() != ".rpr":
            messagebox.showinfo(
                "Форматирование Reaper",
                "Встроенный formatter предназначен только для канонических файлов .rpr.",
                parent=self,
            )
            return

        source = self.editor.get("1.0", "end-1c")
        try:
            formatted = format_document(source)
        except (TypeError, ValueError) as error:
            messagebox.showerror(
                "Не удалось форматировать Reaper-код", str(error), parent=self
            )
            return

        if formatted == source:
            self.status.set("Форматирование: изменений нет")
            return

        cursor = self.editor.index("insert")
        line_text, column_text = cursor.split(".", 1)
        line = max(1, int(line_text))
        column = max(0, int(column_text))

        self.editor.edit_separator()
        self.editor.delete("1.0", "end")
        self.editor.insert("1.0", formatted)
        self.editor.mark_set("insert", f"{line}.{column}")
        self.editor.see("insert")
        self.editor.edit_separator()
        self.editor.edit_modified(False)
        self._dirty = True
        self._refresh_title()
        self._redraw_line_numbers()
        self._schedule_highlight()
        self._update_cursor_status()
        self.status.set("Reaper-код отформатирован · изменения не сохранены")

    def save_file(self) -> bool:
        return self.save_as() if self.current_file is None else self._write_file(self.current_file)

    def save_as(self) -> bool:
        filename = filedialog.asksaveasfilename(
            parent=self, defaultextension=".rpr",
            filetypes=[("Reaper source", "*.rpr"), ("MOST source", "*.most"), ("Все файлы", "*.*")]
        )
        if not filename:
            return False
        path = Path(filename)
        if path.suffix.lower() not in SOURCE_EXTENSIONS and path.suffix.lower() not in {".js", ".mjs", ".cjs"}:
            path = path.with_suffix(".rpr")
        if not self._write_file(path):
            return False
        self.current_file = path
        self._refresh_title()
        if hasattr(self, "architecture_tree"):
            self.refresh_architecture_inspector()
        return True

    def _write_file(self, path: Path) -> bool:
        try:
            managed_path = self._managed_relative_path(path)
            if managed_path is not None and self._studio_backend is not None and self._studio_project is not None:
                previous = self._document_snapshot
                same_document = previous is not None and previous.relative_path == managed_path
                saved = self._studio_backend.save_document(
                    self._studio_project.project_id,
                    managed_path,
                    self._source(),
                    expected_sha256=previous.sha256 if same_document else None,
                    revision=previous.revision if same_document else 1,
                )
                self._document_snapshot = saved
            else:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(self._source(), encoding="utf-8", newline="\n")
                self._document_snapshot = None
        except (OSError, StudioBackendError) as error:
            messagebox.showerror("Не удалось сохранить файл", str(error), parent=self)
            return False
        self._dirty = False
        self.editor.edit_modified(False)
        self._saved_disk_digest = text_digest(self._source())
        self._recovery_store.clear()
        self._refresh_title()
        self.status.set(f"Сохранено: {path}")
        if hasattr(self, "editor_document_state"):
            self.editor_document_state.set("REAPER  /  .rpr  /  SAVED")
        if hasattr(self, "architecture_tree"):
            self.refresh_architecture_inspector()
        return True

    def open_portfolio_workspace(self) -> None:
        """Open the native, capability-aware workspace for linked repositories."""
        existing = getattr(self, "_portfolio_workspace_window", None)
        if existing is not None:
            try:
                if existing.window.winfo_exists():
                    existing.window.lift()
                    existing.window.focus_force()
                    return
            except tk.TclError:
                self._portfolio_workspace_window = None
        self._portfolio_workspace_window = PortfolioWorkspaceWindow(
            self,
            workspace_root=detect_workspace_root(),
        )

    def open_kaskad_workspace(self) -> None:
        """Open a Kaskad research repository through Reaper's canonical .rpr frontend."""
        if not self._confirm_discard():
            return
        folder = filedialog.askdirectory(
            parent=self, title="Выбрать корень репозитория Kaskad"
        )
        if not folder:
            return

        root = Path(folder).expanduser().resolve()
        contract = root / "research" / "experience_shell.rpr"
        required = (
            contract,
            root / "tests" / "research_experience_shell.rpr",
            root / "docs" / "NATIVE_LANGUAGE_POLICY.md",
            root / "docs" / "KASKAD_MATHEMATICAL_LANGUAGE_AND_WORKBENCH.md",
        )
        missing = [str(path.relative_to(root)) for path in required if not path.is_file()]
        if missing:
            messagebox.showerror(
                "Kaskad Research Workbench",
                "Выбранная папка не соответствует структуре Kaskad.\n\n"
                + "\n".join(missing),
                parent=self,
            )
            return

        self.project_root = root
        if hasattr(self, "project_context"):
            self.project_context.set(self.project_root.name.upper())
        self._populate_project_tree()
        self._load_file(contract)
        self.show_ide()
        self.status.set("Kaskad Workbench · Reaper canonical frontend · research scope")
        self._append_output(
            "KASKAD WORKSPACE OPENED\n"
            f"Root: {root}\n"
            f"Research policy: {contract}\n"
            "Formal proof, computational evidence and counterexamples remain separate. "
            "Reaper owns the executable mathematical semantics; Pytyliki supplies independent native checks."
        )

    def create_managed_project(self) -> None:
        if not self._confirm_discard():
            return
        workspace = filedialog.askdirectory(parent=self, title="Выбрать корень рабочих проектов Reaper Studio")
        if not workspace:
            return
        project_id = simpledialog.askstring("Новый проект Reaper Studio", "Project ID (lowercase):", parent=self)
        if project_id is None:
            return
        project_name = simpledialog.askstring("Новый проект Reaper Studio", "Название проекта:", parent=self)
        if project_name is None:
            return
        try:
            backend = StudioBackend(Path(workspace))
            project = backend.create_project(project_id, project_name)
        except (OSError, StudioBackendError, ValueError) as error:
            messagebox.showerror("Не удалось создать проект", str(error), parent=self)
            return
        self._studio_backend = backend
        self._studio_project = project
        self.project_root = project.root
        self._document_snapshot = None
        self._populate_project_tree()
        self._load_file(project.root / project.entrypoint)
        self.status.set(f"Reaper Studio · проект создан: {project.name}")

    def open_folder(self) -> None:
        if not self._confirm_discard():
            return
        folder = filedialog.askdirectory(parent=self, title="Открыть папку проекта")
        if not folder:
            return
        selected_root = Path(folder).expanduser()
        backend: StudioBackend | None = None
        project: ProjectInfo | None = None
        manifest_path = selected_root / "reaper.project.json"
        if manifest_path.exists() or manifest_path.is_symlink():
            try:
                backend = StudioBackend(selected_root.parent)
                project = backend.open_project(selected_root.name)
            except (OSError, StudioBackendError, ValueError) as error:
                messagebox.showerror("Проект Reaper Studio повреждён или недоступен", str(error), parent=self)
                return
        self._studio_backend = backend
        self._studio_project = project
        self._document_snapshot = None
        self._studio_check_generation += 1
        self._studio_check_running = False
        self.project_root = project.root if project is not None else selected_root
        self._populate_project_tree()
        label = f"Reaper Studio · {project.name}" if project is not None else f"Проект: {self.project_root}"
        self.status.set(label)

    def open_nexus_workbench(self) -> None:
        """Build and open the unified, non-executing project snapshot."""
        if not self._confirm_discard():
            return

        target = self.project_root
        if target is None and self.current_file is not None:
            target = (
                self.current_file
                if self.current_file.suffix.casefold() == ".rpr"
                else self.current_file.parent
            )
        if target is None:
            folder = filedialog.askdirectory(
                parent=self,
                title="Выбрать корень проекта для Reaper Nexus",
            )
            if not folder:
                return
            target = Path(folder).expanduser().resolve()
            self.project_root = target
            self._populate_project_tree()

        try:
            from reaper.nexus import build_nexus_report, write_artifacts

            target = target.expanduser().resolve(strict=True)
            artifact_root = target.parent if target.is_file() else target
            if not artifact_root.is_dir():
                raise ValueError(f"Project root is not a directory: {artifact_root}")
            report = build_nexus_report(target)
            artifacts = write_artifacts(
                report,
                artifact_root / "build" / "reaper-nexus",
            )
            dashboard = Path(artifacts["dashboard"])
            opened = webbrowser.open_new_tab(dashboard.as_uri())
        except (OSError, RuntimeError, ValueError, webbrowser.Error) as error:
            messagebox.showerror(
                "Reaper Nexus",
                f"Не удалось собрать рабочую панель проекта:\n{error}",
                parent=self,
            )
            return

        summary = report["summary"]
        self.status.set(
            f"Nexus · {report['status']} · {summary['modules']} modules · "
            f"{summary['edges']} connections"
        )
        self._append_output(
            "REAPER NEXUS SNAPSHOT READY\n"
            f"Project: {report['project']['name']}\n"
            f"Status: {report['status']}\n"
            f"Sources: {summary['sources']} · Modules: {summary['modules']} · "
            f"Connections: {summary['edges']}\n"
            f"Dashboard: {dashboard}\n"
            "Execution: not performed"
        )
        if not opened:
            messagebox.showinfo(
                "Reaper Nexus",
                f"Панель собрана, но браузер не открылся автоматически.\n\n{dashboard}",
                parent=self,
            )

    def _populate_project_tree(self) -> None:
        self.project_tree.delete(*self.project_tree.get_children())
        if self.project_root is None:
            self.project_empty.place(relx=0.5, rely=0.53, relwidth=0.88, anchor="center")
            return
        self.project_empty.place_forget()
        root_id = self.project_tree.insert("", "end", text=self.project_root.name, values=(str(self.project_root),), open=True)
        self._project_entries_remaining = 2000
        self._add_project_children(root_id, self.project_root, 0)

    def _update_breakpoints_view(self) -> None:
        if not hasattr(self, "breakpoints_view"):
            return
        self.breakpoints_view.delete(*self.breakpoints_view.get_children())
        source_name = self.current_file.name if self.current_file else "active buffer"
        for line in sorted(self.breakpoints):
            self.breakpoints_view.insert("", "end", values=(line, source_name))

    def _open_breakpoint_selection(self, _event: tk.Event | None = None) -> None:
        selected = self.breakpoints_view.selection()
        if not selected:
            return
        values = self.breakpoints_view.item(selected[0], "values")
        if not values:
            return
        try:
            line = int(values[0])
        except (TypeError, ValueError):
            return
        self.editor.mark_set("insert", f"{line}.0")
        self.editor.see(f"{line}.0")
        self.editor.focus_set()
        self._update_cursor_status()


    def _add_project_children(self, parent: str, folder: Path, depth: int) -> None:
        if depth >= 4 or self._project_entries_remaining <= 0:
            return
        for entry in iter_project_entries(folder, max_depth=1, max_entries=self._project_entries_remaining):
            self._project_entries_remaining -= 1
            item = self.project_tree.insert(
                parent, "end",
                text=("▸ " if entry.is_directory else "  ") + entry.path.name,
                values=(str(entry.path),),
            )
            if entry.is_directory:
                self._add_project_children(item, entry.path, depth + 1)

    def _open_tree_selection(self, _event: tk.Event | None = None) -> None:
        selected = self.project_tree.selection()
        if not selected:
            return
        values = self.project_tree.item(selected[0], "values")
        if values:
            path = Path(values[0])
            if path.is_file() and self._confirm_discard():
                self._load_file(path)

    def _append_output(self, line: str) -> None:
        self.output.configure(state="normal")
        self.output.insert("end", str(line) + "\n")
        self.output.see("end")
        self.output.configure(state="disabled")

    def clear_output(self) -> None:
        self.output.configure(state="normal")
        self.output.delete("1.0", "end")
        self.output.configure(state="disabled")

    def _open_type_diagnostic(self, _event: tk.Event | None = None) -> None:
        selected = self.type_view.selection()
        if not selected:
            return
        values = self.type_view.item(selected[0], "values")
        if not values:
            return
        try:
            line = max(1, int(values[1]))
            column = max(1, int(values[2]))
            location = f"{line}.{column - 1}"
            self.editor.mark_set("insert", location)
            self.editor.see(location)
            self.editor.focus_set()
            self._update_cursor_status()
        except (tk.TclError, ValueError, IndexError):
            return

    def _show_type_diagnostics(
        self,
        diagnostics: list[Any],
        *,
        source_file: str | Path | None = None,
    ) -> int:
        self.type_view.delete(*self.type_view.get_children())
        errors = 0
        records = normalize_diagnostics(
            source_file if source_file is not None else self._source_name(),
            diagnostics,
        )
        for index, item in enumerate(records):
            if item.severity == "error":
                errors += 1
            self.type_view.insert(
                "",
                "end",
                iid=f"type-{index}",
                values=(
                    item.file,
                    item.start_line,
                    item.start_column,
                    item.severity.upper(),
                    item.code,
                    item.message,
                ),
            )
        return errors

    def open_ui_builder(self) -> None:
        """Open the AST-backed visual UI editor for the current Reaper buffer."""
        existing = getattr(self, "_ui_builder", None)
        if existing is not None:
            try:
                if existing.winfo_exists():
                    existing.lift()
                    existing.focus_force()
                    return
            except tk.TclError:
                pass

        try:
            self._ui_builder = ReaperUIBuilder(
                self,
                source_provider=self._source,
                source_setter=self._replace_source_from_builder,
                source_name_provider=self._source_name,
            )
        except Exception as error:
            messagebox.showerror(
                "Reaper UI Builder",
                f"Не удалось открыть визуальный редактор: {error}",
                parent=self,
            )
            return
        self.status.set("UI Builder открыт · AST-backed .rpr design")

    def _replace_source_from_builder(self, source: str) -> None:
        """Apply a validated Builder edit to the canonical source buffer."""
        if not isinstance(source, str):
            raise TypeError("Builder source must be text")
        if source == self._source():
            return
        self.editor.delete("1.0", "end")
        self.editor.insert("1.0", source)
        self.editor.edit_modified(False)
        self._dirty = True
        self._refresh_title()
        self._schedule_highlight()
        self._redraw_line_numbers()
        self._update_cursor_status()
        self.status.set("UI Builder → Reaper source synchronized · Ctrl+S to save")

    def inspect_ast(self) -> None:
        """Render a bounded, read-only snapshot of the current Reaper syntax tree."""
        source = self._source()
        source_size = len(source.encode("utf-8"))
        if source_size > 262_144:
            messagebox.showwarning(
                "AST Inspector",
                "Инспекция ограничена 256 KiB UTF-8 исходника. Сначала сузьте документ.",
                parent=self,
            )
            return
        try:
            tree = parse(source, self._source_name())
            rendered = pprint.pformat(
                tree, width=100, depth=10, compact=False, sort_dicts=False
            )
        except ReaperError as error:
            self._append_output(f"AST INSPECTION FAILED: {error}")
            self.output_tabs.select(0)
            self.status.set("AST не построено: ошибка синтаксиса")
            return
        except Exception as error:
            self._append_output(
                f"AST INSPECTION FAILED: {type(error).__name__}: {error}"
            )
            self.output_tabs.select(0)
            self.status.set("AST не построено: внутренняя ошибка frontend")
            return

        limit = 120_000
        truncated = len(rendered) > limit
        if truncated:
            rendered = rendered[:limit] + "\n... AST output truncated at 120000 characters ..."
        self._append_output(
            f"REAPER AST · {self._source_name()} · {source_size} UTF-8 bytes"
        )
        self._append_output(rendered)
        if truncated:
            self._append_output("Инспекция ограничена по размеру вывода; исходный AST не изменён.")
        self.output_tabs.select(0)
        self.status.set("AST построено · read-only inspection")

    def _finish_studio_check(self, payload: dict[str, object] | None) -> None:
        if payload is None:
            return
        generation = payload.get("generation")
        if generation != self._studio_check_generation:
            return
        self._studio_check_running = False
        source_path = payload.get("path")
        if self.current_file is None or not isinstance(source_path, str):
            return
        if self._managed_relative_path(self.current_file) != source_path:
            self.status.set("Результат проверки устарел · открыт другой документ")
            return

        response = payload.get("response")
        status_code = payload.get("status_code")
        if not isinstance(response, dict):
            self._append_output("CHECK FAILED: invalid backend response")
            self.status.set("Проверка проекта завершилась ошибкой")
            return

        requested_digest = payload.get("source_sha256")
        returned_digest = response.get("document_sha256", requested_digest)
        try:
            current_source = self._source().encode("utf-8")
        except UnicodeEncodeError:
            current_source = b""
        current_digest = hashlib.sha256(current_source).hexdigest()
        if (
            not isinstance(requested_digest, str)
            or not isinstance(returned_digest, str)
            or not hmac.compare_digest(requested_digest, returned_digest)
            or not hmac.compare_digest(current_digest, requested_digest)
        ):
            self.type_view.delete(*self.type_view.get_children())
            self.status.set("Результат проверки устарел · исходник изменился")
            return

        if status_code != 200:
            error = response.get("error", {})
            if not isinstance(error, dict):
                error = {}
            nested_result = response.get("result", {})
            if not error and isinstance(nested_result, dict):
                nested_error = nested_result.get("error", {})
                if isinstance(nested_error, dict):
                    error = nested_error
            self.type_view.delete(*self.type_view.get_children())
            self._append_output(
                f"CHECK FAILED [{error.get('code', 'source_error')}]: "
                f"{error.get('message', 'language service rejected the source')}"
            )
            self.status.set("Проверка проекта не пройдена")
            self.output_tabs.select(0)
            return

        checked = response.get("result", {})
        if not isinstance(checked, dict):
            self._append_output("CHECK FAILED: invalid language-service result")
            self.status.set("Проверка проекта завершилась ошибкой")
            return
        diagnostics = list(checked.get("diagnostics", []))
        error_count = self._show_type_diagnostics(diagnostics, source_file=self._source_name())
        self._append_output(
            f"CHECK: {self._source_name()} — синтаксис обработан; "
            f"типовых ошибок: {error_count}; диагностик: {len(diagnostics)}"
        )
        if error_count or not checked.get("ok", False):
            self.output_tabs.select(3)
            self.status.set(f"Проверка типов не пройдена · {error_count} ошибок")
            return
        self.output_tabs.select(0)
        self.status.set("Синтаксис и поддерживаемые типы проверены · Studio Backend")

    def check_source(self) -> None:
        self.show_ide()
        if self.current_file and self.current_file.suffix.lower() in {".js", ".mjs", ".cjs"}:
            self.check_node_source()
            return
        managed_path = self._managed_relative_path(self.current_file) if self.current_file is not None else None
        if managed_path is not None and self._studio_backend is not None and self._studio_project is not None:
            if self._studio_check_running:
                self.status.set("Проверка этого проекта уже выполняется")
                return
            source = self._source()
            try:
                source_bytes = source.encode("utf-8")
            except UnicodeEncodeError:
                self.status.set("Проверка отклонена · некорректный UTF-8")
                return
            source_sha256 = hashlib.sha256(source_bytes).hexdigest()
            self.type_view.delete(*self.type_view.get_children())
            snapshot = self._document_snapshot
            revision = (
                snapshot.revision
                if snapshot is not None and snapshot.relative_path == managed_path
                else 1
            )
            backend = self._studio_backend
            project_id = self._studio_project.project_id
            self._studio_check_generation += 1
            generation = self._studio_check_generation
            self._studio_check_running = True
            self.status.set("Проверка текущего буфера в фоновом потоке…")

            def worker() -> None:
                try:
                    status_code, response = backend.check_source_text(
                        project_id,
                        managed_path,
                        source,
                        revision=revision,
                    )
                    self._run_queue.put((
                        "studio-check",
                        {
                            "generation": generation,
                            "path": managed_path,
                            "source_sha256": source_sha256,
                            "status_code": status_code,
                            "response": response,
                        },
                    ))
                except StudioBackendError as error:
                    self._run_queue.put((
                        "studio-check",
                        {
                            "generation": generation,
                            "path": managed_path,
                            "status_code": 400,
                            "response": {"error": error.as_dict()},
                        },
                    ))
                except Exception as error:
                    self._run_queue.put((
                        "studio-check",
                        {
                            "generation": generation,
                            "path": managed_path,
                            "status_code": 500,
                            "response": {
                                "error": {
                                    "code": "internal",
                                    "message": f"{type(error).__name__}: {error}",
                                }
                            },
                        },
                    ))

            threading.Thread(target=worker, name="reaper-studio-check", daemon=True).start()
            return
        try:
            tree = parse(self._source(), self._source_name())
            from reaper.typecheck import TypeChecker

            checked = TypeChecker(self._source_name()).check(tree)
        except ReaperError as error:
            self.type_view.delete(*self.type_view.get_children())
            self._append_output(f"CHECK FAILED: {error}")
            self.status.set("Проверка исходного кода не пройдена")
            self.output_tabs.select(0)
            return

        error_count = self._show_type_diagnostics(list(checked.diagnostics), source_file=self._source_name())
        self._append_output(
            f"CHECK: {self._source_name()} — синтаксис корректен; "
            f"типовых ошибок: {error_count}; диагностик: {len(checked.diagnostics)}"
        )
        if error_count:
            for item in checked.diagnostics:
                if item.severity == "error":
                    self._append_output(
                        f"{item.code} ({item.line}:{item.column}): {item.message}"
                    )
            self.output_tabs.select(3)
            self.status.set(f"Проверка типов не пройдена · {error_count} ошибок")
            return

        self.output_tabs.select(0)
        self.status.set("Синтаксис и поддерживаемые типы проверены")

    def run_source(self) -> None:
        self.show_ide()
        if self.current_file and self.current_file.suffix.lower() in {".js", ".mjs", ".cjs"}:
            self.run_node_source()
            return
        if self._running:
            self.status.set("Программа уже выполняется")
            return

        managed_path = self._managed_relative_path(self.current_file) if self.current_file is not None else None
        if managed_path is not None and self._studio_backend is not None and self._studio_project is not None:
            if self._dirty and not self.save_file():
                return
            confirmed = messagebox.askyesno(
                "Подтверждение выполнения",
                "Запустить сохранённый Reaper Studio source в ограниченном reference runtime?\n\n"
                "Импорты модулей, файловый ввод-вывод и native FFI отключены. "
                "Это ограничение runtime, а не изоляция отдельным процессом.",
                parent=self,
            )
            if not confirmed:
                return
            backend = self._studio_backend
            backend.allow_execution = True
            project_id = self._studio_project.project_id
            snapshot = self._document_snapshot
            revision = (
                snapshot.revision
                if snapshot is not None and snapshot.relative_path == managed_path
                else 1
            )
            self.clear_output()
            self._running = True
            self.status.set("Ограниченное выполнение Reaper Studio в фоновом потоке…")

            def managed_worker() -> None:
                try:
                    status_code, response = backend.run_document(
                        project_id,
                        managed_path,
                        confirmed=True,
                        revision=revision,
                    )
                    result = response.get("result", {})
                    if status_code != 200 or not isinstance(result, dict) or not result.get("ok", False):
                        error = result.get("error", {}) if isinstance(result, dict) else {}
                        if not isinstance(error, dict):
                            error = {}
                        self._run_queue.put((
                            "error",
                            f"[{error.get('code', 'runtime_error')}] "
                            f"{error.get('message', 'restricted runtime rejected the source')}",
                        ))
                        return
                    output_lines = result.get("output", [])
                    if isinstance(output_lines, list):
                        for line in output_lines:
                            self._run_queue.put(("line", str(line)))
                    self._run_queue.put((
                        "done",
                        f"Выполнение завершено · {result.get('steps', 0)} шагов · Studio Backend",
                    ))
                except StudioBackendError as error:
                    self._run_queue.put(("error", f"[{error.code}] {error.message}"))
                except Exception as error:
                    self._run_queue.put(("error", f"{type(error).__name__}: {error}"))

            threading.Thread(target=managed_worker, name="reaper-studio-managed-runner", daemon=True).start()
            return

        source, filename = self._source(), self._source_name()
        self.clear_output()
        self._running = True
        self.status.set("Выполнение в фоновом потоке…")

        def worker() -> None:
            try:
                Interpreter(output=lambda line: self._run_queue.put(("line", str(line)))).run(source, filename)
            except ReaperError as error:
                self._run_queue.put(("error", str(error)))
            except Exception as error:
                self._run_queue.put(("error", f"{type(error).__name__}: {error}"))
            else:
                self._run_queue.put(("done", "Выполнение завершено"))
        threading.Thread(target=worker, name="reaper-studio-runner", daemon=True).start()

    def _drain_run_queue(self) -> None:
        try:
            while True:
                kind, payload = self._run_queue.get_nowait()
                if kind == "line":
                    self._append_output(str(payload))
                elif kind == "error":
                    self._append_output(f"RUNTIME ERROR: {payload}")
                    self._running = False
                    self.status.set("Ошибка выполнения")
                elif kind == "done":
                    self._running = False
                    self._node_process = None
                    self.status.set(str(payload))
                elif kind == "node-error":
                    self._running = False
                    self._node_process = None
                    self._append_output(f"NOO TAH ERROR: {payload}")
                    self.status.set("Node.js process failed")
                elif kind == "embedded":
                    self._finish_embedded_build(payload if isinstance(payload, dict) else None, None)
                elif kind == "embedded-error":
                    self._finish_embedded_build(None, str(payload))
                elif kind == "studio-check":
                    self._finish_studio_check(payload if isinstance(payload, dict) else None)
        except queue.Empty:
            pass
        if not self._closing:
            self.after(50, self._drain_run_queue)

    def toggle_breakpoint(self) -> None:
        line = int(self.editor.index("insert").split(".")[0])
        if line in self.breakpoints:
            self.breakpoints.remove(line)
            self.status.set(f"Breakpoint removed: {line}")
        else:
            self.breakpoints.add(line)
            self.status.set(f"Breakpoint added: {line}")
        self._update_breakpoints_view()
        self._redraw_line_numbers()
        self._append_output("Breakpoints: " + (", ".join(map(str, sorted(self.breakpoints))) or "none"))


    def _pause_for_debug(self, snapshot: Any) -> None:
        self.variables_view.delete(*self.variables_view.get_children())
        for name, value in snapshot.variables.items():
            rendered = repr(value)
            self.variables_view.insert("", "end", text=name,
                values=(rendered[:237] + "..." if len(rendered) > 240 else rendered,))
        self.stack_view.delete(0, "end")
        for index, name in enumerate(snapshot.call_stack):
            self.stack_view.insert("end", f"{index}: {name}")
        if not snapshot.call_stack:
            self.stack_view.insert("end", "<module>")
        self.inspector_tabs.select(self.variables_page)
        self.debug_state_var.set(f"Paused · {Path(snapshot.filename).name}:{snapshot.line}")
        self._debug_line = int(snapshot.line)
        self.editor.tag_remove("debug-line", "1.0", "end")
        self.editor.tag_add("debug-line", f"{self._debug_line}.0", f"{self._debug_line}.end")
        self.editor.see(f"{self._debug_line}.0")
        self._redraw_line_numbers()
        self.status.set(f"Paused: {snapshot.filename}:{snapshot.line}:{snapshot.column}")
        self._debug_wait = True
        self._debug_signal.set(False)
        while self._debug_wait:
            self.wait_variable(self._debug_signal)



    def _release_debugger(self, step: bool = False, stop: bool = False) -> None:
        if self.debugger is None or not self._debug_wait:
            return
        if stop:
            self.debugger.stop()
            self.debug_state_var.set("Stopping")
        elif step:
            self.debugger.step()
            self.debug_state_var.set("Stepping")
        else:
            self.debugger.continue_execution()
            self.debug_state_var.set("Running")
        self._debug_wait = False
        self._debug_signal.set(True)


    def continue_debug(self) -> None:
        self._release_debugger()

    def step_debug(self) -> None:
        self._release_debugger(step=True)

    def stop_debug(self) -> None:
        self._release_debugger(stop=True)

    def _run_with_debugger(self, first_step: bool = False) -> None:
        if self._running:
            self.status.set("Другая программа уже выполняется")
            return
        self.clear_output()
        debugger = RuntimeDebugger(self.breakpoints, self._pause_for_debug)
        if first_step:
            debugger.step()
        self.debugger = debugger
        try:
            Interpreter(output=self._append_output, debugger=debugger).run(self._source(), self._source_name())
        except DebuggerStopped:
            self.status.set("Отладка остановлена")
        except ReaperError as error:
            self._append_output(f"RUNTIME ERROR: {error}")
            self.status.set("Ошибка выполнения")
            return
        finally:
            self.debugger = None
            self._debug_wait = False
            self._debug_line = None
            self.editor.tag_remove("debug-line", "1.0", "end")
            self.debug_state_var.set("Ready")
            self._redraw_line_numbers()
        if not debugger.stop_requested:
            self.status.set("Выполнение завершено")

    def debug_source(self) -> None:
        self.show_ide()
        if self.current_file and self.current_file.suffix.lower() in {".js", ".mjs", ".cjs"}:
            self.run_node_source(inspect=True)
            return
        managed_path = self._managed_relative_path(self.current_file) if self.current_file is not None else None
        if managed_path is not None:
            messagebox.showinfo(
                "Отладчик Reaper Studio",
                "Нативная debug-session ещё не подключена к Studio Backend. "
                "Для безопасного запуска используйте команду «Запустить» через ограниченный reference runtime.",
                parent=self,
            )
            self.status.set("Studio debugger: not bound")
            return
        self._run_with_debugger(first_step=True)


    def _node_file(self) -> Path | None:
        if self.current_file and self.current_file.suffix.lower() in {".js", ".mjs", ".cjs"}:
            return self.current_file
        filename = filedialog.askopenfilename(
            parent=self, filetypes=[("JavaScript", "*.js *.mjs *.cjs"), ("All files", "*.*")]
        )
        return Path(filename) if filename else None

    def check_node_source(self) -> None:
        file = self._node_file()
        if file is None:
            return
        if self._dirty and self.current_file == file and not self.save_file():
            return
        try:
            runtime = NooTahRuntime.discover()
            result = runtime.command(["--check", str(file)], cwd=file.parent)
        except (RuntimeError, OSError) as error:
            self._append_output(f"NOO TAH: {error}")
            self.status.set("Node.js runtime unavailable")
            return
        if result.stdout:
            self._append_output(result.stdout.rstrip())
        if result.stderr:
            self._append_output(result.stderr.rstrip())
        self._append_output("NOO TAH CHECK: passed" if result.returncode == 0 else f"NOO TAH CHECK: failed ({result.returncode})")
        self.status.set("JavaScript syntax check passed" if result.returncode == 0 else "JavaScript syntax check failed")

    def run_node_source(self, inspect: bool = False) -> None:
        file = self._node_file()
        if file is None:
            return
        if self._running:
            self.status.set("Другая программа уже выполняется")
            return
        if self._dirty and self.current_file == file and not self.save_file():
            return
        try:
            runtime = NooTahRuntime.discover()
            command = [runtime.node]
            if inspect:
                command.append("--inspect-brk=127.0.0.1:9229")
            command.append(str(file))
            process = subprocess.Popen(
                command, cwd=str(file.parent),
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                text=True, encoding="utf-8", errors="replace", bufsize=1,
            )
        except (RuntimeError, OSError) as error:
            self._append_output(f"NOO TAH: {error}")
            self.status.set("Node.js process could not start")
            return
        self._node_process = process
        self._running = True
        self.clear_output()
        self.status.set(f"NOO TAH running: {file.name}")
        self._append_output(f"NOO TAH START: {file}")
        if inspect:
            self._append_output("Node Inspector: open chrome://inspect and attach to 127.0.0.1:9229")
        def pump() -> None:
            try:
                assert process.stdout is not None
                for line in process.stdout:
                    self._run_queue.put(("line", line.rstrip("\r\n")))
                code = process.wait()
                self._run_queue.put(("done", f"Node.js process exited ({code})"))
            except Exception as error:
                self._run_queue.put(("node-error", f"{type(error).__name__}: {error}"))
        threading.Thread(target=pump, name="noo-tah-process", daemon=True).start()


    def run_noo_tah_npm(self) -> None:
        command_text = simpledialog.askstring(
            "NOO TAH / npm", "npm arguments (example: run build):",
            initialvalue="run build", parent=self,
        )
        if not command_text:
            return
        if self._running:
            self.status.set("Другая программа уже выполняется")
            return
        import shlex
        try:
            runtime = NooTahRuntime.discover()
            if not runtime.npm_cli:
                raise RuntimeError("npm CLI was not found in this Node.js installation")
            cwd = self.project_root or (self.current_file.parent if self.current_file else Path.cwd())
            process = subprocess.Popen(
                [runtime.node, runtime.npm_cli, *shlex.split(command_text)],
                cwd=str(cwd), stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                text=True, encoding="utf-8", errors="replace", bufsize=1,
            )
        except (RuntimeError, OSError, ValueError) as error:
            self._append_output(f"NOO TAH npm: {error}")
            self.status.set("npm command could not start")
            return
        self._node_process = process
        self._running = True
        self.status.set(f"npm: {command_text}")
        self._append_output(f"NOO TAH npm START: {command_text} ({cwd})")
        def pump() -> None:
            try:
                assert process.stdout is not None
                for line in process.stdout:
                    self._run_queue.put(("line", line.rstrip()))
                code = process.wait()
                self._run_queue.put(("done", f"npm exited ({code})"))
            except Exception as error:
                self._run_queue.put(("node-error", f"{type(error).__name__}: {error}"))
        threading.Thread(target=pump, name="noo-tah-npm", daemon=True).start()

    def stop_node_source(self) -> None:
        process = self._node_process
        if process is None or process.poll() is not None:
            self.status.set("No active NOO TAH process")
            return
        process.terminate()
        self._append_output("NOO TAH: termination requested")
        self.status.set("Stopping Node.js process")

    def noo_tah_doctor(self) -> None:
        self.show_ide()
        def worker() -> None:
            try:
                report = NooTahRuntime.discover().doctor()
                import json
                self._run_queue.put(("line", json.dumps(report, indent=2)))
                self._run_queue.put(("done", "NOO TAH runtime diagnostics completed"))
            except Exception as error:
                self._run_queue.put(("node-error", str(error)))
        if self._running:
            self.status.set("Другая программа уже выполняется")
            return
        self._running = True
        threading.Thread(target=worker, name="noo-tah-doctor", daemon=True).start()

    def find_text(self) -> None:
        needle = simpledialog.askstring("Найти", "Текст для поиска:", parent=self)
        if not needle:
            return
        self.editor.tag_remove("sel", "1.0", "end")
        start = self.editor.index("insert")
        found = self.editor.search(needle, start, stopindex="end", nocase=True)
        if not found:
            found = self.editor.search(needle, "1.0", stopindex=start, nocase=True)
        if found:
            end = f"{found}+{len(needle)}c"
            self.editor.tag_add("sel", found, end)
            self.editor.mark_set("insert", end)
            self.editor.see(found)
            self.editor.focus_set()
        else:
            self.status.set(f"Не найдено: {needle}")

    def goto_line(self) -> None:
        line = simpledialog.askinteger("Перейти к строке", "Номер строки:", parent=self, minvalue=1)
        if line is None:
            return
        self.editor.mark_set("insert", f"{line}.0")
        self.editor.see("insert")
        self.editor.focus_set()
        self._update_cursor_status()

    def _schedule_highlight(self, _event: tk.Event | None = None) -> None:
        if self._highlight_job is not None:
            try:
                self.after_cancel(self._highlight_job)
            except tk.TclError:
                pass
        self._highlight_job = self.after(120, self._highlight_source)

    def _highlight_source(self) -> None:
        self._highlight_job = None
        role_tags = (
            "declaration", "control", "import", "reserved", "type",
            "function", "builtin", "string", "escape", "number", "constant",
            "operator", "pipeline", "punctuation", "comment", "identifier",
            "property", "parameter", "invalid",
        )
        for tag in (
            "keyword", "string", "number", "comment", "operator",
            "punctuation", "function", "type", "builtin", "constant",
            "identifier", "parameter", "property", "pipeline", "escape",
            "invalid",
        ):
            self.editor.tag_remove(tag, "1.0", "end")
        for role in role_tags:
            self.editor.tag_remove(f"syntax_{role}", "1.0", "end")
        source = self._source()
        filename = str(self.current_file) if self.current_file else "untitled.rpr"
        for span in highlight_spans(source, filename=filename):
            start = f"1.0+{span.start}c"
            end = f"1.0+{span.end}c"
            if span.role:
                self.editor.tag_add(f"syntax_{span.role}", start, end)
            else:
                self.editor.tag_add(span.kind, start, end)
        self._redraw_line_numbers()

    def _redraw_line_numbers(self, _event: tk.Event | None = None) -> None:
        if not hasattr(self, "line_numbers"):
            return
        p = getattr(self, "_studio_palette", self._dak_palette)
        line_number_color, active_color = p.get("muted", "#5F6F85"), p.get("brand", "#175FE8")
        self.line_numbers.delete("all")
        try:
            index = self.editor.index("@0,0")
            while True:
                info = self.editor.dlineinfo(index)
                if info is None:
                    break
                line = int(index.split(".")[0])
                fill = active_color if line in self.breakpoints else line_number_color
                self.line_numbers.create_text(43, info[1], anchor="ne", text=str(line),
                                              fill=fill, font=(mono_font, 9))
                index = self.editor.index(f"{index}+1line")
                if self.editor.compare(index, ">", "end-1c"):
                    break
        except tk.TclError:
            return


    def _update_cursor_status(self, _event: tk.Event | None = None) -> None:
        try:
            line, column = self.editor.index("insert").split(".")
            position = f"Строка {line} · Колонка {int(column) + 1}"
            self.cursor_status.set(f"Стр. {line}, Столб. {int(column) + 1}")
            if hasattr(self, "inspector_cursor"):
                self.inspector_cursor.set(position)
        except (tk.TclError, ValueError):
            pass
        self._redraw_line_numbers()

    def embedded_show_targets(self) -> None:
        """List the bounded C profiles implemented by the embedded reference module."""
        self.show_ide()
        for profile in embedded_targets():
            toolchain = embedded_toolchain(profile["id"])
            availability = toolchain["executable"] or "not found on PATH"
            self._append_output(
                f"{profile['id']} | {profile['architecture']} | {profile['abi']} | "
                f"{profile['word_bits']} bit | compiler: {availability}"
            )

    def embedded_inspect_project(self) -> None:
        """Inspect one C source file with bounded lexical heuristics; never compile it."""
        self.show_ide()
        filename = filedialog.askopenfilename(
            parent=self,
            title="Инспекция исходника C",
            filetypes=(("C source", "*.c *.h"), ("All files", "*.*")),
        )
        if not filename:
            return
        try:
            source = Path(filename).read_text(encoding="utf-8")
            report = embedded_inspect(source)
        except (OSError, UnicodeError, ValueError, TypeError) as error:
            messagebox.showerror("Инспекция исходника C", str(error), parent=self)
            return
        self._append_output(
            f"EMBEDDED SOURCE: {filename}\n"
            f"bytes={report['source_bytes']} lines={report['line_count']} "
            f"includes={report['include_count']}\n"
            f"heap_calls={report['heap_calls']} blocking_calls={report['blocking_calls']} "
            f"register_markers={report['register_markers']} host_io_calls={report['host_io_calls']}\n"
            f"warnings={', '.join(report['warnings']) or 'none'}\n"
            "LEXICAL ADVISORY ONLY — source was not compiled or executed."
        )

    def extensions_analyze_current(self) -> None:
        """Show the semantic extension classifier report for the active source."""
        if self.current_file is None:
            messagebox.showinfo(
                "Анализ расширений",
                "Сначала откройте файл Reaper (.rpr).",
                parent=self,
            )
            return
        try:
            from .module_extensions import analyze_module
            report = analyze_module(self.current_file)
        except (OSError, UnicodeError, ValueError, TypeError) as error:
            messagebox.showerror("Анализ расширений", str(error), parent=self)
            return
        self._append_output(
            "REAPER EXTENSION ANALYSIS\n"
            + pprint.pformat(report, sort_dicts=True)
        )
        status = "нейрофункциональный" if report["is_neuro_dominant"] else "обычный"
        self.status.set(
            f"Extension analysis · {status} · score={report['neuro_score']:.2f}"
        )
        diagnostic_text = "\n".join(
            item["message"] for item in report["diagnostics"]
        )
        messagebox.showinfo(
            "Анализ расширений",
            f"Файл: {self.current_file.name}\n"
            f"Neuro score: {report['neuro_score']:.2f}\n"
            f"Классификация: {status}"
            + (f"\n\n{diagnostic_text}" if diagnostic_text else ""),
            parent=self,
        )

    def extensions_build(self, extension: str = "neka") -> None:
        """Build a .neka or .necp bundle from the selected source directory."""
        if extension not in {"neka", "necp"}:
            messagebox.showerror(
                "Синтез расширений",
                f"Неподдерживаемый режим: .{extension}",
                parent=self,
            )
            return
        initial_dir = (
            self.project_root
            or (self.current_file.parent if self.current_file is not None else Path.cwd())
        )
        target_name = f"code.{extension}.rpr"
        filename = filedialog.asksaveasfilename(
            parent=self,
            title=f"Синтезировать Reaper .{extension}",
            initialdir=str(initial_dir),
            initialfile=target_name,
            defaultextension=".rpr",
            filetypes=(
                (f"Reaper .{extension} bundle", f"*.{extension}.rpr"),
                ("Reaper source", "*.rpr"),
                ("All files", "*.*"),
            ),
        )
        if not filename:
            return
        try:
            from .module_extensions import build_bundle
            artifact = build_bundle(Path(filename), write=True)
        except (OSError, UnicodeError, ValueError, TypeError) as error:
            messagebox.showerror("Синтез расширений", str(error), parent=self)
            return

        self._append_output(
            "REAPER NEUROFUNCTION BUNDLE\n"
            + pprint.pformat(artifact.report(), sort_dicts=True)
        )
        self.status.set(
            f"Собран .{artifact.extension} · {len(artifact.stages)} нейрофункций"
        )
        if self.project_root is None:
            self.project_root = Path(filename).parent
            self._populate_project_tree()
        if messagebox.askyesno(
            "Сборка завершена",
            f"Создан исполняемый модуль:\n{filename}\n\nОткрыть его в редакторе?",
            parent=self,
        ) and self._confirm_discard():
            self._load_file(Path(filename))

    def embedded_build(self) -> None:
        """Create an argv-style build plan without starting a compiler process."""
        self.show_ide()
        target = simpledialog.askstring(
            "Профиль встроенной C",
            "Идентификатор target (например, native-c11):",
            initialvalue="native-c11",
            parent=self,
        )
        if not target:
            return
        source = filedialog.askopenfilename(
            parent=self,
            title="Исходный файл C",
            filetypes=(("C source", "*.c"), ("All files", "*.*")),
        )
        if not source:
            return
        output = filedialog.asksaveasfilename(
            parent=self,
            title="Путь выходного файла (план)",
            initialfile="firmware.elf",
            defaultextension=".elf",
        )
        if not output:
            return
        try:
            plan = embedded_build_plan(target, source, output)
        except (OSError, ValueError, TypeError) as error:
            messagebox.showerror("План компиляции C", str(error), parent=self)
            return
        command = subprocess.list2cmdline(plan["command"])
        self._append_output(
            f"EMBEDDED BUILD PLAN: {plan['target']}\n"
            f"compiler={plan['compiler']} available={plan['compiler_available']}\n"
            f"command={command}\n"
            f"shell={plan['shell']} executed={plan['executed']} "
            f"deployment={plan['deployment']}\n"
            f"{plan['note']}"
        )
        self.status.set("План компиляции сформирован; компилятор не запускался")

    def open_retro_studio(self) -> None:
        RetroStudioWindow(self)

    def _on_close(self) -> None:
        """Two-phase shutdown: confirm every document first, then release services."""
        if not self._confirm_discard():
            return
        if self._running and not messagebox.askyesno(
            "Программа выполняется", "Закрыть IDE во время выполнения?", parent=self
        ):
            return

        rpr_editor = getattr(self, "_rpr_file_editor_window", None)
        if self._widget_exists(rpr_editor) and not rpr_editor.confirm_close():
            return

        gui_builder = getattr(self, "_gui_builder_window", None)
        if self._widget_exists(gui_builder) and not gui_builder.confirm_close():
            return

        native_builder = getattr(self, "_native_ui_builder", None)
        if native_builder is not None and self._widget_exists(getattr(native_builder, "window", None)):
            if not native_builder._confirm_discard():
                return

        uiux_builder = getattr(self, "_uiux_builder_window", None)
        if self._widget_exists(uiux_builder) and not uiux_builder.confirm_close():
            return

        polyglot = getattr(self, "_polyglot_page", None)
        if polyglot is not None and self._widget_exists(getattr(polyglot, "container", None)):
            if not polyglot.confirm_close():
                return

        # Every unsaved-work prompt has been accepted. Only now stop workers and
        # destroy embedded surfaces, so cancelling a later prompt never loses a page.
        self._closing = True
        if self._debug_wait:
            self.stop_debug()
        if self._node_process and self._node_process.poll() is None:
            self._node_process.terminate()
        self._closing = True
        if self._recovery_job is not None:
            try:
                self.after_cancel(self._recovery_job)
            except tk.TclError:
                pass
            self._recovery_job = None
        self._recovery_store.clear()
        self.destroy()


def main() -> int:
    ReaperStudio().mainloop()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
