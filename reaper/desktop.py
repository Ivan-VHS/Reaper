"""Reaper Studio desktop IDE.

Tk widgets stay on the UI thread. Normal program execution and embedded builds
run in workers and report through a queue/after bridge. Debug pauses use the
existing runtime debugger's cooperative hook.
"""
from __future__ import annotations

import pprint
import queue
import re
import subprocess
import threading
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
from reaper.runtime import Interpreter
from reaper.debugger import DebuggerStopped, RuntimeDebugger
from reaper.plugins import PluginError, PluginManager
from reaper.ide_support import SOURCE_EXTENSIONS, highlight_spans, iter_project_entries, normalize_diagnostics
from reaper.language_service import LanguageService
from reaper.codex66 import export_json as export_codex66_json
from reaper.codex66_ui import Codex66Window
from reaper.ui_motion import DraperyAccent, MotionController, MotionPreferences
from reaper.ui_ux_builder import UIUXBuilderWindow
from reaper.ui_theme import apply_theme, apply_ui_theme, set_dpi_awareness, toggle_theme
from reaper.studio_2027_ui import apply_studio_2027_theme, studio_2027_responsive_profile

APP_TITLE = "Reaper Studio 2027 · Ivan-VHS"
EDITOR_FONT_MIN = 10
EDITOR_FONT_MAX = 22


def bounded_editor_font_size(current: int, delta: int) -> int:
    """Keep editor zoom predictable across high-DPI displays."""
    return max(EDITOR_FONT_MIN, min(EDITOR_FONT_MAX, int(current) + int(delta)))
STARTER = """craft double(value) {
    yield value * 2
}

make values := [1, 2, 3, 4]
emit values :: map(double)
"""

class ReaperStudio(tk.Tk):
    def __init__(self) -> None:
        set_dpi_awareness()
        super().__init__()
        self.title(APP_TITLE)
        screen_width = self.winfo_screenwidth()
        screen_height = self.winfo_screenheight()
        target_width = min(
            2560,
            int(screen_width * 0.94),
            int(screen_height * 0.90 * 16 / 9),
        )
        target_width = max(640, target_width)
        target_height = round(target_width * 9 / 16)
        minimum_width = min(640, target_width)
        minimum_height = round(minimum_width * 9 / 16)
        left = max(0, (screen_width - target_width) // 2)
        top = max(0, (screen_height - target_height) // 2)
        self.geometry(f"{target_width}x{target_height}+{left}+{top}")
        self.minsize(minimum_width, minimum_height)
        try:
            self.aspect(16, 9, 16, 9)
        except tk.TclError:
            # Keep the 16:9 launch geometry when the window manager lacks aspect hints.
            pass
        self._theme_name = apply_theme(self, "reaper-studio")
        apply_studio_2027_theme(self)
        self._editor_font_size = 14
        self._editor_font = tkfont.Font(self, family="Cascadia Code", size=self._editor_font_size)
        self.plugin_manager = PluginManager()
        self._theme_mode = tk.StringVar(value=self._theme_name)
        self.current_file: Path | None = None
        self.project_root: Path | None = None
        self.breakpoints: set[int] = set()
        self.debugger: RuntimeDebugger | None = None
        self._debug_wait = False
        self._debug_signal = tk.BooleanVar(value=False)
        self._run_queue: queue.Queue[tuple[str, object]] = queue.Queue()
        self._running = False
        self._node_process: subprocess.Popen[str] | None = None
        self._closing = False
        self._dirty = False
        self._highlight_job: str | None = None
        self._inspector_refresh_job: str | None = None
        self._responsive_job: str | None = None
        self._responsive_mode: str | None = None
        self._project_visible = True
        self._inspector_visible = True

        self._configure_styles()
        self._build_brand_strip()
        self._build_menu()
        self._build_toolbar()
        self._build_workspace()
        self._apply_editor_visuals()
        self._build_statusbar()
        self._motion = MotionController(self, app_key="reaper-studio")
        self._motion.fade_in()
        self._bind_shortcuts()
        self.bind_all("<Control-k>", self._command_palette_shortcut, add="+")
        self.bind_all("<Control-Shift-G>", lambda _event: self.open_gui_builder(), add="+")
        self.editor.bind("<Control-k>", self._command_palette_shortcut, add="+")
        self._insert_starter()
        self.bind("<Configure>", self._on_window_configure, add="+")
        self.after_idle(self._apply_responsive_layout)
        self.after(50, self._drain_run_queue)
        self.after(900, self._refresh_runtime_badges)
        self.protocol("WM_DELETE_WINDOW", self._on_close)

    def _configure_styles(self) -> None:
        style = ttk.Style(self)
        try:
            style.theme_use("clam")
        except tk.TclError:
            pass

        palette = getattr(self, "_dak_palette", {})
        surface = palette.get("surface", "#101010")
        elevated = palette.get("elevated", "#181818")
        foreground = palette.get("fg", "#FFFFFF")
        secondary = palette.get("secondary", "#D8D8D8")
        muted = palette.get("muted", "#A3A3A3")
        border = palette.get("border", "#343434")
        accent = palette.get("brand", "#FFD700")
        selection = palette.get("selection", "#3B3000")
        selection_text = palette.get("selection_fg", "#FFFFFF")

        style.configure(
            "Treeview",
            background=surface,
            fieldbackground=surface,
            foreground=foreground,
            bordercolor=border,
            relief="flat",
            rowheight=31,
            font=("Segoe UI", 10),
        )
        style.map(
            "Treeview",
            background=[("selected", selection)],
            foreground=[("selected", selection_text)],
        )
        style.configure(
            "Treeview.Heading",
            background=elevated,
            foreground=foreground,
            bordercolor=border,
            relief="flat",
            padding=(12, 10),
            font=("Segoe UI Semibold", 9),
        )
        style.configure(
            "PaneTitle.TLabel",
            font=("Segoe UI Semibold", 12),
            foreground=foreground,
            padding=(0, 5),
        )
        style.configure(
            "Toolbar.TButton",
            padding=(10, 7),
            font=("Segoe UI Semibold", 9),
            focusthickness=2,
            focuscolor=accent,
        )
        style.configure(
            "TNotebook",
            background=surface,
            borderwidth=0,
            tabmargins=(0, 4, 0, 0),
        )
        style.configure(
            "TNotebook.Tab",
            background=elevated,
            foreground=secondary,
            padding=(11, 7),
            font=("Segoe UI Semibold", 9),
        )
        style.map(
            "TNotebook.Tab",
            background=[("selected", surface), ("active", selection)],
            foreground=[("selected", foreground), ("active", foreground)],
        )
        style.configure(
            "TEntry",
            fieldbackground=elevated,
            foreground=foreground,
            insertcolor=foreground,
            bordercolor=border,
            padding=(10, 9),
        )
        style.map(
            "TEntry",
            bordercolor=[("focus", accent)],
            fieldbackground=[("focus", elevated)],
        )
        style.configure(
            "TCombobox",
            fieldbackground=elevated,
            background=elevated,
            foreground=foreground,
            arrowcolor=accent,
            bordercolor=border,
            padding=(10, 8),
        )
        style.map(
            "TCombobox",
            fieldbackground=[("readonly", elevated), ("focus", elevated)],
            foreground=[("readonly", foreground)],
            bordercolor=[("focus", accent)],
        )
        style.configure(
            "TLabelFrame",
            background=surface,
            foreground=foreground,
            bordercolor=border,
            padding=(14, 12),
        )
        style.configure(
            "TLabelFrame.Label",
            background=surface,
            foreground=secondary,
            font=("Segoe UI Semibold", 10),
        )
        style.configure(
            "Horizontal.TProgressbar",
            background=accent,
            troughcolor=elevated,
            bordercolor=border,
            thickness=7,
        )
    def _build_brand_strip(self) -> None:
        """Draw a restrained graphite signal rail above the workbench."""
        palette = getattr(self, "_dak_palette", {})
        strip = tk.Frame(
            self,
            height=3,
            background=palette.get("border", "#30393D"),
            bd=0,
            highlightthickness=0,
        )
        strip.pack(fill="x")
        strip.pack_propagate(False)
        tk.Frame(
            strip,
            width=76,
            background=palette.get("brand", "#D1B45C"),
            bd=0,
            highlightthickness=0,
        ).pack(side="left", fill="y")

    def _build_menu(self) -> None:
        menu = tk.Menu(self)
        file_menu = tk.Menu(menu, tearoff=False)
        file_menu.add_command(label="Создать", command=self.new_file, accelerator="Ctrl+N")
        file_menu.add_command(label="Открыть…", command=self.open_file, accelerator="Ctrl+O")
        file_menu.add_command(label="Открыть папку проекта…", command=self.open_folder)
        file_menu.add_command(label="Сохранить", command=self.save_file, accelerator="Ctrl+S")
        file_menu.add_command(label="Сохранить как…", command=self.save_as, accelerator="Ctrl+Shift+S")
        file_menu.add_separator()
        file_menu.add_command(label="Выход", command=self._on_close)
        menu.add_cascade(label="Файл", menu=file_menu)

        edit_menu = tk.Menu(menu, tearoff=False)
        edit_menu.add_command(label="Найти…", command=self.find_text, accelerator="Ctrl+F")
        edit_menu.add_command(label="Перейти к строке…", command=self.goto_line, accelerator="Ctrl+G")
        edit_menu.add_command(label="Палитра команд…", command=self.show_command_palette, accelerator="Ctrl+K")
        edit_menu.add_separator()
        edit_menu.add_command(label="Выделить всё", command=lambda: self.editor.tag_add("sel", "1.0", "end-1c"))
        edit_menu.add_command(label="Отменить", command=lambda: self.editor.edit_undo(), accelerator="Ctrl+Z")
        edit_menu.add_command(label="Повторить", command=lambda: self.editor.edit_redo(), accelerator="Ctrl+Y")
        menu.add_cascade(label="Правка", menu=edit_menu)

        run_menu = tk.Menu(menu, tearoff=False)
        run_menu.add_command(label="Проверить синтаксис и типы", command=self.check_source, accelerator="Shift+F5")
        run_menu.add_command(label="Инспекция AST", command=self.inspect_ast, accelerator="Ctrl+Shift+A")
        run_menu.add_command(label="Запустить", command=self.run_source, accelerator="F5")
        run_menu.add_command(label="Отладка с первого шага", command=self.debug_source)
        run_menu.add_command(label="Точка останова", command=self.toggle_breakpoint, accelerator="F9")
        run_menu.add_command(label="Продолжить", command=self.continue_debug)
        run_menu.add_command(label="Шаг", command=self.step_debug)
        run_menu.add_command(label="Остановить отладку", command=self.stop_debug)
        run_menu.add_command(label="Очистить вывод", command=self.clear_output)
        menu.add_cascade(label="Выполнение", menu=run_menu)
        node_menu = tk.Menu(menu, tearoff=False)
        node_menu.add_command(label="Run JavaScript (NOO TAH)", command=self.run_node_source)
        node_menu.add_command(label="Check JavaScript", command=self.check_node_source)
        node_menu.add_command(label="Debug JavaScript (Node Inspector)", command=lambda: self.run_node_source(inspect=True))
        node_menu.add_command(label="Run npm command…", command=self.run_noo_tah_npm)
        node_menu.add_command(label="Node.js Runtime Diagnostics", command=self.noo_tah_doctor)
        node_menu.add_command(label="Stop Node.js Process", command=self.stop_node_source)
        menu.add_cascade(label="NOO TAH / Node.js", menu=node_menu)

        embedded_menu = tk.Menu(menu, tearoff=False)
        embedded_menu.add_command(label="Показать профили MCU…", command=self.embedded_show_targets)
        embedded_menu.add_command(label="Инспекция исходника C…", command=self.embedded_inspect_project)
        embedded_menu.add_command(label="Сформировать план компиляции…", command=self.embedded_build)
        menu.add_cascade(label="Встроенная C", menu=embedded_menu)

        product_menu = tk.Menu(menu, tearoff=False)
        product_menu.add_command(label="Показать зарегистрированные плагины…", command=self.show_plugins)
        product_menu.add_command(label="UI/UX Builder…", command=self.show_uiux_builder)
        menu.add_cascade(label="Внутренние продукты", menu=product_menu)

        tools_menu = tk.Menu(menu, tearoff=False)
        tools_menu.add_command(
            label="Визуальный GUI Builder…",
            command=self.open_gui_builder,
            accelerator="Ctrl+Shift+G",
        )
        tools_menu.add_separator()
        tools_menu.add_command(
            label="Палитра команд…",
            command=self.show_command_palette,
            accelerator="Ctrl+K",
        )
        tools_menu.add_command(
            label="Открыть Kaskad Research Workbench…",
            command=self.open_kaskad_workspace,
        )
        menu.add_cascade(label="Математические исследования", menu=research_menu)
        view_menu = tk.Menu(menu, tearoff=False)
        for mode, label in (
            ("system", "Системная"), ("light", "Светлая"), ("dark", "Тёмная"),
            ("dawn", "Рассвет"), ("sunset", "Закат"), ("night", "Ночь"),
        ):
            view_menu.add_radiobutton(label=label, variable=self._theme_mode, value=mode, command=self.apply_visual_theme)
        view_menu.add_separator()
        view_menu.add_command(label="Увеличить текст редактора", command=lambda: self.adjust_editor_font(1), accelerator="Ctrl++")
        view_menu.add_command(label="Уменьшить текст редактора", command=lambda: self.adjust_editor_font(-1), accelerator="Ctrl+-")
        view_menu.add_command(label="Сбросить размер текста", command=self.reset_editor_font, accelerator="Ctrl+0")
        view_menu.add_separator()
        view_menu.add_command(label="Настройки движения…", command=self.show_motion_settings)
        menu.add_cascade(label="Вид", menu=view_menu)
        self.configure(menu=menu)

    def _command_palette_shortcut(self, _event: tk.Event | None = None) -> str:
        self.show_command_palette()
        return "break"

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
            ("Создать файл", self.new_file),
            ("Открыть файл", self.open_file),
            ("Открыть папку проекта", self.open_folder),
            ("Сохранить файл", self.save_file),
            ("Проверить исходный код", self.check_source),
            ("Инспекция AST", self.inspect_ast),
            ("Запустить программу", self.run_source),
            ("Запустить отладку", self.debug_source),
            ("Увеличить текст редактора", lambda: self.adjust_editor_font(1)),
            ("Уменьшить текст редактора", lambda: self.adjust_editor_font(-1)),
            ("Сбросить размер текста", self.reset_editor_font),
            ("Профили встроенной C", self.embedded_show_targets),
            ("Открыть Kaskad Research Workbench", self.open_kaskad_workspace),
            ("Профили встроенной C", self.embedded_show_targets),
            ("Проверить профиль MCU", self.embedded_inspect_project),
            ("Менеджер плагинов", self.show_plugins),
            ("UI/UX Builder", self.show_uiux_builder),
            ("Настройки движения", self.show_motion_settings),
            ("Переключить атмосферу", self.toggle_ui_theme),
        ]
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
            if window.winfo_exists():
                window.destroy()
            self._command_palette = None
            try:
                self.editor.focus_set()
            except tk.TclError:
                pass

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
        x = self.winfo_rootx() + max(20, (self.winfo_width() - width) // 2)
        y = self.winfo_rooty() + 70
        window.geometry(f"{width}x{height}+{x}+{y}")
        window.grab_set()
        search.focus_set()

    def show_motion_settings(self) -> None:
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
            preferences = MotionPreferences(reduce_var.get(), eco_var.get(), False, expressive_var.get())
            self._motion.update_preferences(preferences)
            self._drapery_accent.set_preferences(preferences)
            window.destroy()

        ttk.Button(buttons, text="Сохранить", style="Primary.TButton", command=apply).pack(side="right")
        ttk.Button(buttons, text="Отмена", command=window.destroy).pack(side="right", padx=(0, 8))
        window.grab_set()
        window.update_idletasks()
        window.geometry(f"+{self.winfo_rootx() + 120}+{self.winfo_rooty() + 100}")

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

    def _build_toolbar(self) -> None:
        """Build a compact command deck; all buttons reuse existing Studio actions."""
        palette = getattr(self, "_dak_palette", {})
        bar = tk.Frame(
            self,
            background=palette.get("elevated", "#1A2023"),
            highlightthickness=1,
            highlightbackground=palette.get("border", "#30393D"),
            bd=0,
            padx=10,
            pady=7,
        )
        bar.pack(fill="x", padx=8, pady=(8, 7))

        identity = tk.Frame(bar, background=palette.get("elevated", "#1A2023"))
        identity.pack(side="left", padx=(2, 18))
        tk.Label(
            identity,
            text="REAPER",
            background=palette.get("elevated", "#1A2023"),
            foreground=palette.get("fg", "#F0F2EF"),
            font=("Segoe UI Semibold", 10),
        ).pack(anchor="w")
        tk.Label(
            identity,
            text="STUDIO 2027  /  WORKBENCH",
            background=palette.get("elevated", "#1A2023"),
            foreground=palette.get("muted", "#879391"),
            font=("Segoe UI", 7),
        ).pack(anchor="w")

        ttk.Button(bar, text="Open", command=self.open_file, style="Toolbar.TButton").pack(side="left", padx=2)
        ttk.Button(bar, text="Project", command=self.open_folder, style="Toolbar.TButton").pack(side="left", padx=2)
        ttk.Button(bar, text="Save", command=self.save_file, style="Toolbar.TButton").pack(side="left", padx=2)

        ttk.Separator(bar, orient="vertical").pack(side="left", fill="y", padx=8)
        ttk.Button(bar, text="Check", command=self.check_source, style="Toolbar.TButton").pack(side="left", padx=2)
        ttk.Button(bar, text="AST", command=self.inspect_ast, style="Toolbar.TButton").pack(side="left", padx=2)
        ttk.Button(bar, text="Run  F5", command=self.run_source, style="Primary.TButton").pack(side="left", padx=4)
        ttk.Button(bar, text="Debug", command=self.debug_source, style="Toolbar.TButton").pack(side="left", padx=2)

        ttk.Separator(bar, orient="vertical").pack(side="left", fill="y", padx=8)
        ttk.Button(
            bar,
            text="⌕  Commands",
            command=self.show_command_palette,
            style="Toolbar.TButton",
        ).pack(side="left", padx=2)
        self.inspector_button = ttk.Button(
            bar,
            text="Inspector",
            command=self.toggle_architecture_inspector,
            style="Toolbar.TButton",
        )
        self.inspector_button.pack(side="left", padx=2)
        ttk.Button(bar, text="Theme", command=self.toggle_ui_theme, style="Toolbar.TButton").pack(side="left", padx=2)

        self.file_label = tk.StringVar(value="Untitled.rpr")
        file_context = tk.Frame(bar, background=palette.get("elevated", "#1A2023"))
        file_context.pack(side="right", padx=(10, 2))
        tk.Label(
            file_context,
            text="ACTIVE SOURCE",
            background=palette.get("elevated", "#1A2023"),
            foreground=palette.get("muted", "#879391"),
            font=("Segoe UI", 7),
        ).pack(anchor="e")
        tk.Label(
            file_context,
            textvariable=self.file_label,
            background=palette.get("elevated", "#1A2023"),
            foreground=palette.get("fg", "#F0F2EF"),
            font=("Cascadia Code", 9),
        ).pack(anchor="e")

    def _build_workspace(self) -> None:
        """Compose the editor-first three-zone Studio workbench."""
        palette = getattr(self, "_dak_palette", {})
        bg = palette.get("bg", "#0C0F10")
        surface = palette.get("surface", "#121719")
        raised = palette.get("elevated", "#1A2023")
        inset = palette.get("surface_inset", "#0E1214")
        border = palette.get("border", "#30393D")
        text = palette.get("fg", "#F0F2EF")
        muted = palette.get("muted", "#879391")
        accent = palette.get("brand", "#D1B45C")

        outer = ttk.Panedwindow(self, orient="horizontal")
        outer.pack(fill="both", expand=True, padx=8, pady=(0, 7))
        self._layout_panes = outer

        # Global activity rail.
        activity = tk.Frame(outer, width=48, background=raised, bd=0, highlightthickness=0)
        activity.pack_propagate(False)
        tk.Label(
            activity, text="R", background=raised, foreground=accent,
            font=("Segoe UI Semibold", 17), pady=12,
        ).pack(fill="x")
        ttk.Separator(activity, orient="horizontal").pack(fill="x", padx=7, pady=(0, 7))
        for label, command in (
            ("FILE", self.toggle_project_explorer),
            ("SRC", lambda: self.editor.focus_set()),
            ("AST", self.toggle_architecture_inspector),
            ("CMD", self.show_command_palette),
        ):
            ttk.Button(
                activity, text=label, command=command, width=4, style="Toolbar.TButton"
            ).pack(fill="x", padx=4, pady=3)
        ttk.Separator(activity, orient="horizontal").pack(fill="x", padx=7, pady=7)
        ttk.Button(
            activity, text="CFG", command=self.show_motion_settings, width=4, style="Toolbar.TButton"
        ).pack(fill="x", padx=4, pady=3)

        # Project explorer.
        project = ttk.Frame(outer, width=230)
        self._project_panel = project
        project_header = tk.Frame(project, background=raised, padx=12, pady=10)
        project_header.pack(fill="x")
        tk.Label(
            project_header, text="PROJECT EXPLORER", background=raised,
            foreground=text, font=("Segoe UI Semibold", 9),
        ).pack(anchor="w")
        self.project_context = tk.StringVar(value="NO PROJECT FOLDER")
        tk.Label(
            project_header, textvariable=self.project_context, background=raised,
            foreground=muted, font=("Segoe UI", 7),
        ).pack(anchor="w", pady=(3, 0))
        self.project_tree = ttk.Treeview(project, show="tree", selectmode="browse")
        self.project_tree.pack(fill="both", expand=True, padx=5, pady=6)
        self.project_tree.bind("<Double-1>", self._open_tree_selection)
        self.project_tree.bind("<Return>", self._open_tree_selection)

        # Editor and the existing live output/diagnostic drawer.
        main = ttk.Frame(outer)
        self.main_column = main
        center = ttk.Panedwindow(main, orient="vertical")
        center.pack(fill="both", expand=True)

        editor_frame = ttk.Frame(center)
        output_frame = ttk.Frame(center)
        center.add(editor_frame, weight=5)
        center.add(output_frame, weight=2)
        self.center_panes = center

        editor_header = tk.Frame(editor_frame, background=raised, padx=12, pady=7)
        editor_header.pack(fill="x")
        tk.Label(
            editor_header, text="SOURCE EDITOR", background=raised,
            foreground=text, font=("Segoe UI Semibold", 9),
        ).pack(side="left")
        self.editor_document_state = tk.StringVar(value="REAPER  /  .rpr")
        tk.Label(
            editor_header, textvariable=self.editor_document_state,
            background=raised, foreground=muted, font=("Cascadia Code", 8),
        ).pack(side="right")

        editor_shell = tk.Frame(
            editor_frame,
            background=inset,
            highlightthickness=1,
            highlightbackground=border,
            bd=0,
        )
        editor_shell.pack(fill="both", expand=True, padx=4, pady=(0, 4))
        self.line_numbers = tk.Canvas(
            editor_shell, width=52, highlightthickness=0, background=raised, bd=0
        )
        self.line_numbers.pack(side="left", fill="y")
        self.editor = ScrolledText(
            editor_shell,
            wrap="none",
            undo=True,
            maxundo=-1,
            font=self._editor_font,
            tabs=("4c",),
            padx=14,
            pady=12,
            background=inset,
            foreground=text,
            insertbackground=text,
            selectbackground=palette.get("selection", "#34301F"),
            selectforeground=palette.get("selection_fg", "#F7F3E7"),
            borderwidth=0,
            highlightthickness=0,
        )
        self.editor.pack(side="left", fill="both", expand=True)
        self.editor.configure(takefocus=True, insertwidth=2)
        self.editor.tag_configure("keyword", foreground=palette.get("syntax_keyword", "#D7C17A"))
        self.editor.tag_configure("string", foreground=palette.get("syntax_string", "#9FBEA4"))
        self.editor.tag_configure("number", foreground=palette.get("syntax_number", "#D2A27A"))
        self.editor.tag_configure(
            "comment", foreground=palette.get("syntax_comment", "#81908F"),
            font=("Cascadia Code", 10, "italic"),
        )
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

        # Existing output, runtime and diagnostic services remain authoritative.
        output_header = tk.Frame(output_frame, background=raised, padx=12, pady=5)
        output_header.pack(fill="x")
        tk.Label(
            output_header, text="OUTPUT / DIAGNOSTICS", background=raised,
            foreground=text, font=("Segoe UI Semibold", 9),
        ).pack(side="left")
        ttk.Button(output_header, text="Clear", command=self.clear_output).pack(side="right")
        tabs = ttk.Notebook(output_frame)
        tabs.pack(fill="both", expand=True)
        output_page = ttk.Frame(tabs)
        variables_page = ttk.Frame(tabs)
        stack_page = ttk.Frame(tabs)
        types_page = ttk.Frame(tabs)
        tabs.add(output_page, text="Terminal")
        tabs.add(variables_page, text="Variables")
        tabs.add(stack_page, text="Call Stack")
        tabs.add(types_page, text="Problems")
        self.output_tabs = tabs
        self.output = ScrolledText(
            output_page,
            height=8,
            wrap="word",
            font=("Cascadia Code", 10),
            state="disabled",
            padx=10,
            pady=8,
            borderwidth=0,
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
            ("line", "Line", 58, False),
            ("column", "Column", 64, False),
            ("severity", "Level", 82, False),
            ("code", "Code", 105, False),
            ("message", "Diagnostic", 520, True),
        ):
            self.type_view.heading(column, text=heading)
            self.type_view.column(
                column, width=width,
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
        self.stack_view = tk.Listbox(stack_page, font=("Cascadia Code", 10), activestyle="none")
        self.stack_view.pack(fill="both", expand=True)

        # Source-derived architecture inspector; no canned graph or invented AI telemetry.
        inspector = ttk.Frame(outer, width=330)
        self._inspector_panel = inspector
        inspector_header = tk.Frame(inspector, background=raised, padx=12, pady=10)
        inspector_header.pack(fill="x")
        tk.Label(
            inspector_header, text="SYNTHESIS / ARCHITECTURE", background=raised,
            foreground=text, font=("Segoe UI Semibold", 9),
        ).pack(anchor="w")
        self.architecture_status = tk.StringVar(value="WAITING FOR SOURCE")
        tk.Label(
            inspector_header, textvariable=self.architecture_status,
            background=raised, foreground=muted, font=("Cascadia Code", 7),
        ).pack(anchor="w", pady=(3, 0))

        source_card = ttk.LabelFrame(inspector, text="ACTIVE DOCUMENT")
        source_card.pack(fill="x", padx=8, pady=(8, 5))
        self.document_status = tk.StringVar(value="Untitled.rpr")
        ttk.Label(
            source_card, textvariable=self.document_status, justify="left",
            wraplength=265, padding=(5, 3),
        ).pack(fill="x", padx=4, pady=4)

        ast_card = ttk.LabelFrame(inspector, text="SOURCE STRUCTURE  /  AST")
        ast_card.pack(fill="both", expand=True, padx=8, pady=5)
        self.architecture_tree = ttk.Treeview(
            ast_card, columns=("value",), show="tree headings", height=16,
        )
        self.architecture_tree.heading("#0", text="Node")
        self.architecture_tree.heading("value", text="Value / Shape")
        self.architecture_tree.column("#0", width=142, stretch=True)
        self.architecture_tree.column("value", width=135, stretch=True)
        self.architecture_tree.pack(fill="both", expand=True, padx=4, pady=4)
        self.architecture_tree.bind(
            "<Double-1>", lambda _event: self.refresh_architecture_inspector()
        )
        ttk.Button(
            ast_card, text="Refresh from source", command=self.refresh_architecture_inspector,
            style="Toolbar.TButton",
        ).pack(anchor="e", padx=6, pady=(0, 6))

        session_card = ttk.LabelFrame(inspector, text="RUNTIME SESSION")
        session_card.pack(fill="x", padx=8, pady=5)
        self.runtime_status = tk.StringVar(value="IDLE  /  REFERENCE RUNTIME")
        ttk.Label(
            session_card, textvariable=self.runtime_status, justify="left",
            wraplength=265, padding=(5, 3),
        ).pack(fill="x", padx=4, pady=3)

        telemetry_card = ttk.LabelFrame(inspector, text="PERFORMANCE  /  MEMORY")
        telemetry_card.pack(fill="x", padx=8, pady=5)
        self.memory_status = tk.StringVar(value="Memory footprint  ·  Not measured")
        self.profiler_status = tk.StringVar(value="CPU / latency  ·  Not measured")
        ttk.Label(telemetry_card, textvariable=self.memory_status, padding=(5, 3)).pack(fill="x")
        ttk.Label(telemetry_card, textvariable=self.profiler_status, padding=(5, 3)).pack(fill="x")

        ttk.Label(
            inspector, text="Evidence is read from Reaper services. Unsupported host data stays unavailable.",
            wraplength=286, justify="left", style="Muted.TLabel",
        ).pack(fill="x", padx=12, pady=(3, 10))

        outer.add(activity, weight=0)
        outer.add(project, weight=1)
        outer.add(main, weight=6)
        outer.add(inspector, weight=2)

    def _build_statusbar(self) -> None:
        """Show actual editor, operation and cursor state in a quiet status rail."""
        palette = getattr(self, "_dak_palette", {})
        self.status = tk.StringVar(value="Ready  /  Reaper Studio 2027")
        self.cursor_status = tk.StringVar(value="Ln 1, Col 1")
        bar = tk.Frame(
            self,
            background=palette.get("elevated", "#1A2023"),
            highlightthickness=1,
            highlightbackground=palette.get("border", "#30393D"),
            bd=0,
            padx=10,
            pady=5,
        )
        bar.pack(fill="x", padx=8, pady=(0, 7))
        tk.Label(
            bar, text="●", background=palette.get("elevated", "#1A2023"),
            foreground=palette.get("brand", "#D1B45C"), font=("Segoe UI", 8),
        ).pack(side="left", padx=(1, 7))
        tk.Label(
            bar, textvariable=self.status, anchor="w",
            background=palette.get("elevated", "#1A2023"),
            foreground=palette.get("secondary", "#C1CAC7"),
            font=("Segoe UI", 8),
        ).pack(side="left", fill="x", expand=True)
        tk.Label(
            bar, text="REAPER  /  UTF-8",
            background=palette.get("elevated", "#1A2023"),
            foreground=palette.get("muted", "#879391"),
            font=("Cascadia Code", 7),
        ).pack(side="right", padx=(10, 14))
        tk.Label(
            bar, textvariable=self.cursor_status, anchor="e",
            background=palette.get("elevated", "#1A2023"),
            foreground=palette.get("fg", "#F0F2EF"),
            font=("Cascadia Code", 8),
        ).pack(side="right")

    def _on_window_configure(self, event: tk.Event | None = None) -> None:
        """Debounce resize events before applying the manifest-defined pane profile."""
        if event is not None and getattr(event, "widget", self) is not self:
            return
        try:
            if self._responsive_job is not None:
                self.after_cancel(self._responsive_job)
        except tk.TclError:
            pass
        self._responsive_job = self.after_idle(self._apply_responsive_layout)

    def _apply_responsive_layout(self) -> None:
        """Collapse side panes at the Reaper contract's narrow and medium breakpoints."""
        self._responsive_job = None
        try:
            mode = studio_2027_responsive_profile(max(0, int(self.winfo_width())))
        except Exception:
            mode = "wide"
        if mode == self._responsive_mode:
            return
        self._responsive_mode = mode
        if mode == "narrow":
            self._set_project_explorer_visible(False)
            self._set_architecture_inspector_visible(False)
        elif mode == "medium":
            self._set_project_explorer_visible(True)
            self._set_architecture_inspector_visible(False)
        else:
            self._set_project_explorer_visible(True)
            self._set_architecture_inspector_visible(True)

    def _set_project_explorer_visible(self, visible: bool) -> None:
        """Show or hide the project pane while retaining its tree and selection."""
        pane = getattr(self, "_project_panel", None)
        panes = getattr(self, "_layout_panes", None)
        if pane is None or panes is None:
            return
        try:
            is_visible = str(pane) in panes.panes()
            if visible and not is_visible:
                panes.insert(1, pane, weight=1)
            elif not visible and is_visible:
                panes.forget(pane)
            self._project_visible = visible
        except tk.TclError:
            return

    def _set_architecture_inspector_visible(self, visible: bool) -> None:
        """Show or hide the architecture pane while preserving its parsed source tree."""
        pane = getattr(self, "_inspector_panel", None)
        panes = getattr(self, "_layout_panes", None)
        if pane is None or panes is None:
            return
        try:
            is_visible = str(pane) in panes.panes()
            if visible and not is_visible:
                panes.add(pane, weight=2)
            elif not visible and is_visible:
                panes.forget(pane)
            self._inspector_visible = visible
            if hasattr(self, "inspector_button"):
                self.inspector_button.configure(text="Inspector" if visible else "Show Inspector")
        except tk.TclError:
            return

    def toggle_project_explorer(self) -> None:
        """Toggle the project explorer from the persistent activity rail."""
        self._set_project_explorer_visible(not self._project_visible)

    def toggle_architecture_inspector(self) -> None:
        """Toggle the architecture inspector without discarding its source model."""
        self._set_architecture_inspector_visible(not self._inspector_visible)
        if self._inspector_visible:
            self.refresh_architecture_inspector()

    def _schedule_architecture_refresh(self) -> None:
        """Debounce source-derived AST refreshes while the user is typing."""
        try:
            if self._inspector_refresh_job is not None:
                self.after_cancel(self._inspector_refresh_job)
        except tk.TclError:
            pass
        self._inspector_refresh_job = self.after(420, self.refresh_architecture_inspector)

    def refresh_architecture_inspector(self) -> None:
        """Rebuild the inspector from the canonical parser and the current buffer."""
        if not hasattr(self, "architecture_tree"):
            return
        self._inspector_refresh_job = None
        source = self._source()
        source_bytes = len(source.encode("utf-8"))
        line_count = max(1, len(source.splitlines()))
        name = self.current_file.name if self.current_file else "Untitled.rpr"
        dirty = "UNSAVED" if self._dirty else "SAVED"
        self.document_status.set(
            f"{name}\n{source_bytes:,} UTF-8 bytes  /  {line_count:,} lines  /  {dirty}"
        )
        self.architecture_tree.delete(*self.architecture_tree.get_children())
        if source_bytes > 262_144:
            self.architecture_status.set("INSPECTION LIMITED  /  256 KiB")
            self.architecture_tree.insert(
                "", "end", text="Source too large",
                values=("Reduce the active buffer below 256 KiB for AST inspection.",),
            )
            return

        try:
            syntax_tree = parse(source, self._source_name())
        except ReaperError as error:
            self.architecture_status.set("PARSE FAILED  /  SOURCE NOT VALID")
            self.architecture_tree.insert(
                "", "end", text="Parser diagnostic",
                values=(str(error).replace("\n", " ")[:180],),
            )
            return
        except Exception as error:
            self.architecture_status.set("INSPECTION FAILED  /  UNEXPECTED ERROR")
            self.architecture_tree.insert(
                "", "end", text=type(error).__name__,
                values=(str(error).replace("\n", " ")[:180],),
            )
            return

        self.architecture_status.set("SOURCE-DERIVED  /  CANONICAL PARSER")
        roots = getattr(syntax_tree, "children", None) or []
        root_iid = self.architecture_tree.insert(
            "", "end", text="Program",
            values=(f"{len(roots)} top-level nodes",), open=True,
        )
        pending = [(root_iid, node, 0) for node in reversed(roots)]
        count = 0
        while pending and count < 360:
            parent, node, depth = pending.pop()
            if depth > 48:
                continue
            count += 1
            node_kind = str(getattr(node, "kind", type(node).__name__))
            value = getattr(node, "value", None)
            if value is None:
                detail = ""
            else:
                try:
                    detail = str(value).replace("\n", " ").replace("\r", " ")
                except Exception:
                    detail = "<value unavailable>"
                if len(detail) > 120:
                    detail = detail[:117] + "..."
            children = getattr(node, "children", None) or []
            iid = f"ast-{count}"
            self.architecture_tree.insert(
                parent, "end", iid=iid, text=node_kind,
                values=(detail or f"{len(children)} child nodes",),
                open=depth < 1,
            )
            for child in reversed(children):
                pending.append((iid, child, depth + 1))

        if pending:
            self.architecture_tree.insert(
                root_iid, "end", text="…",
                values=("AST preview capped at 360 nodes.",),
            )

    def _refresh_runtime_badges(self) -> None:
        """Reflect live worker/debugger state; never synthesize profiler readings."""
        try:
            if not self.winfo_exists():
                return
            if self._running:
                state = "RUNNING  /  REAPER REFERENCE RUNTIME"
            elif self._debug_wait:
                state = "PAUSED  /  RUNTIME DEBUGGER"
            elif self.debugger is not None:
                state = "DEBUG SESSION  /  REFERENCE RUNTIME"
            else:
                state = "IDLE  /  REFERENCE RUNTIME"
            if hasattr(self, "runtime_status"):
                self.runtime_status.set(state)
            if hasattr(self, "memory_status"):
                self.memory_status.set("Memory footprint  ·  Not measured")
            if hasattr(self, "profiler_status"):
                self.profiler_status.set("CPU / latency  ·  Not measured")
            self.after(900, self._refresh_runtime_badges)
        except tk.TclError:
            return

    def _insert_starter(self) -> None:
        """Populate the editor with the checked-in starter sample."""
        self.editor.delete("1.0", "end")
        self.editor.insert("1.0", STARTER)
        self.editor.edit_modified(False)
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
        self._editor_font_size = 22
        self._editor_font.configure(size=self._editor_font_size)
        self.status.set("Размер текста редактора сброшен: 11 pt")
        self._redraw_line_numbers()

    def _bind_shortcuts(self) -> None:
        bindings = {
            "<Control-n>": self.new_file, "<Control-o>": self.open_file,
            "<Control-s>": self.save_file, "<Control-Shift-S>": self.save_as,
            "<Control-f>": self.find_text, "<Control-g>": self.goto_line,
            "<F5>": self.run_source, "<Shift-F5>": self.check_source,
            "<Control-Shift-a>": self.inspect_ast,
            "<F9>": self.toggle_breakpoint,
            "<Control-plus>": lambda: self.adjust_editor_font(1),
            "<Control-equal>": lambda: self.adjust_editor_font(1),
            "<Control-minus>": lambda: self.adjust_editor_font(-1),
            "<Control-0>": self.reset_editor_font,
            "<Control-comma>": self.show_motion_settings,
            "<Control-Alt-i>": self.toggle_architecture_inspector,
        }
        for sequence, callback in bindings.items():
            self.bind_all(sequence, lambda _event, fn=callback: (fn(), "break")[1])

    def apply_visual_theme(self) -> None:
        mode = self._theme_mode.get()
        if mode == "system":
            colors = apply_ui_theme(self, "system")
            self._theme_name = colors["mode"]
        else:
            self._theme_name = apply_theme(self, "reaper-studio", mode)
        apply_studio_2027_theme(self)
        self._configure_styles()
        self._apply_editor_visuals()

    def _apply_editor_visuals(self) -> None:
        """Apply Reaper 2027 opaque source and syntax surfaces."""
        palette = getattr(self, "_dak_palette", {})
        theme_name = getattr(self, "_dak_theme", self._theme_name)
        dark = theme_name in {"dark", "night", "mora"}

        editor_bg = palette.get("surface_inset", palette.get("surface", "#0E1214"))
        editor_fg = palette.get("fg", "#F0F2EF") if dark else palette.get("fg", "#0A0A0A")
        gutter_bg = palette.get("elevated", "#1A2023")
        border = palette.get("border", "#30393D")
        focus = palette.get("focus", palette.get("brand", "#D1B45C"))
        selection = palette.get("selection", "#34301F")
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

        syntax = {
            "keyword": palette.get("syntax_keyword", "#D7C17A"),
            "string": palette.get("syntax_string", "#9FBEA4"),
            "number": palette.get("syntax_number", "#D2A27A"),
            "comment": palette.get("syntax_comment", "#81908F"),
        }
        if not dark:
            syntax = {
                "keyword": "#725A20",
                "string": "#326D49",
                "number": "#96551F",
                "comment": "#596663",
            }
        for token, color in syntax.items():
            self.editor.tag_configure(token, foreground=color)
        self.editor.tag_configure(
            "comment",
            foreground=syntax["comment"],
            font=("Cascadia Code", 10, "italic"),
        )
        self.editor.tag_configure(
            "reference", background=selection, foreground=selection_fg
        )
        self._redraw_line_numbers()

    def toggle_ui_theme(self) -> None:
        self._theme_name = toggle_theme(self, "reaper-studio")
        self._theme_mode.set(self._theme_name)
        apply_studio_2027_theme(self)
        self._configure_styles()
        self._apply_editor_visuals()

    def _source_name(self) -> str:
        return str(self.current_file) if self.current_file else "<editor>"

    def _source(self) -> str:
        return self.editor.get("1.0", "end-1c")

    def _refresh_title(self) -> None:
        name = self.current_file.name if self.current_file else "Untitled.rpr"
        marker = " •" if self._dirty else ""
        self.file_label.set(name + marker)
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

    def _on_editor_key(self, _event: tk.Event | None = None) -> None:
        self._schedule_highlight()
        self._update_cursor_status()

    def _confirm_discard(self) -> bool:
        if not self._dirty:
            return True
        answer = messagebox.askyesnocancel("Несохранённые изменения", "Сохранить изменения перед продолжением?", parent=self)
        if answer is None:
            return False
        return self.save_file() if answer else True

    def new_file(self) -> None:
        if not self._confirm_discard():
            return
        self.current_file = None
        self.editor.delete("1.0", "end")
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

    def _load_file(self, path: Path) -> None:
        try:
            content = path.read_text(encoding="utf-8")
        except (OSError, UnicodeError) as error:
            messagebox.showerror("Не удалось открыть файл", str(error), parent=self)
            return
        self.current_file = path
        self.editor.delete("1.0", "end")
        self.editor.insert("1.0", content)
        self.editor.edit_modified(False)
        self._dirty = False
        self._refresh_title()
        self.status.set(f"Открыт: {path}")
        self._schedule_highlight()
        self.refresh_architecture_inspector()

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
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(self._source(), encoding="utf-8", newline="\n")
        except OSError as error:
            messagebox.showerror("Не удалось сохранить файл", str(error), parent=self)
            return False
        self._dirty = False
        self.editor.edit_modified(False)
        self._refresh_title()
        self.status.set(f"Сохранено: {path}")
        if hasattr(self, "editor_document_state"):
            self.editor_document_state.set("REAPER  /  .rpr  /  SAVED")
        if hasattr(self, "architecture_tree"):
            self.refresh_architecture_inspector()
        return True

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
        self.status.set("Kaskad Workbench · Reaper canonical frontend · research scope")
        self._append_output(
            "KASKAD WORKSPACE OPENED\n"
            f"Root: {root}\n"
            f"Research policy: {contract}\n"
            "Formal proof, computational evidence and counterexamples remain separate. "
            "Reaper owns the executable mathematical semantics; Pytyliki supplies independent native checks."
        )

    def open_folder(self) -> None:
        folder = filedialog.askdirectory(parent=self, title="Открыть папку проекта")
        if not folder:
            return
        self.project_root = Path(folder)
        if hasattr(self, "project_context"):
            self.project_context.set(self.project_root.name.upper())
        self._populate_project_tree()
        self.status.set(f"Проект: {self.project_root}")

    def _populate_project_tree(self) -> None:
        self.project_tree.delete(*self.project_tree.get_children())
        if self.project_root is None:
            return
        root_id = self.project_tree.insert("", "end", text=self.project_root.name, values=(str(self.project_root),), open=True)
        self._project_entries_remaining = 2000
        self._add_project_children(root_id, self.project_root, 0)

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

    def check_source(self) -> None:
        if self.current_file and self.current_file.suffix.lower() in {".js", ".mjs", ".cjs"}:
            self.check_node_source()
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
        if self.current_file and self.current_file.suffix.lower() in {".js", ".mjs", ".cjs"}:
            self.run_node_source()
            return
        if self._running:
            self.status.set("Программа уже выполняется")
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
        except queue.Empty:
            pass
        if not self._closing:
            self.after(50, self._drain_run_queue)

    def toggle_breakpoint(self) -> None:
        line = int(self.editor.index("insert").split(".")[0])
        if line in self.breakpoints:
            self.breakpoints.remove(line)
            self.status.set(f"Точка останова удалена: {line}")
        else:
            self.breakpoints.add(line)
            self.status.set(f"Точка останова добавлена: {line}")
        self._append_output("Точки останова: " + (", ".join(map(str, sorted(self.breakpoints))) or "нет"))

    def _pause_for_debug(self, snapshot: Any) -> None:
        self.variables_view.delete(*self.variables_view.get_children())
        for name, value in snapshot.variables.items():
            rendered = repr(value)
            self.variables_view.insert("", "end", text=name, values=(rendered[:237] + "..." if len(rendered) > 240 else rendered,))
        self.stack_view.delete(0, "end")
        for index, name in enumerate(snapshot.call_stack):
            self.stack_view.insert("end", f"{index}: {name}")
        if not snapshot.call_stack:
            self.stack_view.insert("end", "<module>")
        self.output_tabs.select(1)
        self.status.set(f"Пауза: {snapshot.filename}:{snapshot.line}:{snapshot.column}")
        self._debug_wait = True
        self._debug_signal.set(False)
        while self._debug_wait:
            self.wait_variable(self._debug_signal)

    def _release_debugger(self, step: bool = False, stop: bool = False) -> None:
        if self.debugger is None or not self._debug_wait:
            return
        if stop:
            self.debugger.stop()
        elif step:
            self.debugger.step()
        else:
            self.debugger.continue_execution()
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
        if not debugger.stop_requested:
            self.status.set("Выполнение завершено")

    def debug_source(self) -> None:
        if self.current_file and self.current_file.suffix.lower() in {".js", ".mjs", ".cjs"}:
            self.run_node_source(inspect=True)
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
        for tag in ("keyword", "string", "number", "comment"):
            self.editor.tag_remove(tag, "1.0", "end")
        source = self._source()
        for span in highlight_spans(source):
            self.editor.tag_add(
                span.kind,
                f"1.0+{span.start}c",
                f"1.0+{span.end}c",
            )
        self._redraw_line_numbers()

    def _redraw_line_numbers(self, _event: tk.Event | None = None) -> None:
        if not hasattr(self, "line_numbers"):
            return
        palette = getattr(self, "_dak_palette", {})
        line_number_color = palette.get("muted", "#94a3b8")
        self.line_numbers.delete("all")
        try:
            index = self.editor.index("@0,0")
            while True:
                info = self.editor.dlineinfo(index)
                if info is None:
                    break
                self.line_numbers.create_text(
                    40,
                    info[1],
                    anchor="ne",
                    text=index.split(".")[0],
                    fill=line_number_color,
                    font=("Cascadia Code", 9),
                )
                index = self.editor.index(f"{index}+1line")
                if self.editor.compare(index, ">", "end-1c"):
                    break
        except tk.TclError:
            return

    def _update_cursor_status(self, _event: tk.Event | None = None) -> None:
        try:
            line, column = self.editor.index("insert").split(".")
            self.cursor_status.set(f"Стр. {line}, Столб. {int(column) + 1}")
        except (tk.TclError, ValueError):
            pass
        self._redraw_line_numbers()

    def embedded_show_targets(self) -> None:
        """List the bounded C profiles implemented by the embedded reference module."""
        for profile in embedded_targets():
            toolchain = embedded_toolchain(profile["id"])
            availability = toolchain["executable"] or "not found on PATH"
            self._append_output(
                f"{profile['id']} | {profile['architecture']} | {profile['abi']} | "
                f"{profile['word_bits']} bit | compiler: {availability}"
            )

    def embedded_inspect_project(self) -> None:
        """Inspect one C source file with bounded lexical heuristics; never compile it."""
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

    def embedded_build(self) -> None:
        """Create an argv-style build plan without starting a compiler process."""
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

    def _on_close(self) -> None:
        if not self._confirm_discard():
            return
        if self._running and not messagebox.askyesno("Программа выполняется", "Закрыть IDE во время выполнения?", parent=self):
            return
        if self._debug_wait:
            self.stop_debug()
        if self._node_process and self._node_process.poll() is None:
            self._node_process.terminate()
        self._closing = True
        self.destroy()


def main() -> int:
    ReaperStudio().mainloop()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
