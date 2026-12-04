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
import threading
from pathlib import Path
import tkinter as tk
from tkinter import filedialog, font as tkfont, messagebox, simpledialog, ttk
from tkinter.scrolledtext import ScrolledText

from reaper.noo_tah import Runtime as NooTahRuntime
from reaper.embedded import (
    EmbeddedError,
    build_project as embedded_build_project,
    init_project as embedded_init_project,
    inspect_project as embedded_inspect_project,
)
from reaper.errors import ReaperError
from reaper.parser import parse
from reaper.runtime import Interpreter
from reaper.debugger import DebuggerStopped, RuntimeDebugger
from reaper.plugins import PluginError, PluginManager
from reaper.ide_support import SOURCE_EXTENSIONS, highlight_spans, iter_project_entries, normalize_diagnostics
from reaper.studio_backend import DocumentSnapshot, ProjectInfo, StudioBackend, StudioBackendError
from reaper.language_service import LanguageService
from reaper.codex66 import export_json as export_codex66_json
from reaper.codex66_ui import Codex66Window
from reaper.ui_motion import DraperyAccent, MotionController, MotionPreferences, fade_in_window
from reaper.ui_theme import apply_theme, apply_ui_theme, set_dpi_awareness, toggle_theme

APP_TITLE = "Reaper Studio · Ivan-VHS"
EDITOR_FONT_MIN = 18
EDITOR_FONT_MAX = 48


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
        self.geometry("1320x860")
        self.minsize(920, 640)
        self._theme_name = apply_theme(self, "reaper-studio")
        self._editor_font_size = 22
        self._editor_font = tkfont.Font(self, family="Cascadia Code", size=self._editor_font_size)
        self.plugin_manager = PluginManager()
        self._theme_mode = tk.StringVar(value=self._theme_name)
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
        self.editor.bind("<Control-k>", self._command_palette_shortcut, add="+")
        self._insert_starter()
        self.after(50, self._drain_run_queue)
        self.protocol("WM_DELETE_WINDOW", self._on_close)

    def _configure_styles(self) -> None:
        style = ttk.Style(self)
        try:
            style.theme_use("clam")
        except tk.TclError:
            pass
        style.configure("Treeview", rowheight=42)
        try:
            installed = {family.casefold(): family for family in tkfont.families(self)}
        except tk.TclError:
            installed = {}
        heading_font = next(
            (installed[name.casefold()] for name in ("Caveat", "Marck Script", "Lobster") if name.casefold() in installed),
            "Segoe UI Semibold",
        )
        style.configure("PaneTitle.TLabel", font=(heading_font, 24))
        style.configure("Toolbar.TButton", padding=(12, 9), focusthickness=3)

    def _build_brand_strip(self) -> None:
        """Paint the shared white-blue-red identity without changing editor layout."""
        strip = tk.Frame(self, height=5, bd=0, highlightthickness=0)
        strip.pack(fill="x")
        strip.pack_propagate(False)
        for color in ("#0039A6", "#FFFFFF", "#D52B1E"):
            tk.Frame(strip, background=color, bd=0, highlightthickness=0).pack(
                side="left", fill="both", expand=True
            )

    def _build_menu(self) -> None:
        menu = tk.Menu(self)
        file_menu = tk.Menu(menu, tearoff=False)
        file_menu.add_command(label="Создать", command=self.new_file, accelerator="Ctrl+N")
        file_menu.add_command(label="Открыть…", command=self.open_file, accelerator="Ctrl+O")
        file_menu.add_command(label="Создать проект Reaper Studio…", command=self.create_managed_project)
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
        embedded_menu.add_command(label="Создать проект встроенной C…", command=self.embedded_new_project)
        embedded_menu.add_command(label="Проверить профиль микроконтроллера…", command=self.embedded_inspect_project)
        embedded_menu.add_command(label="Собрать прошивку…", command=self.embedded_build)
        menu.add_cascade(label="Встроенная C", menu=embedded_menu)

        product_menu = tk.Menu(menu, tearoff=False)
        product_menu.add_command(label="Обзор внутренних продуктов…", command=self.show_internal_products)
        menu.add_cascade(label="Внутренние продукты", menu=product_menu)

        research_menu = tk.Menu(menu, tearoff=False)
        research_menu.add_command(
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
            ("Системный язык и MMIO", self.show_hardware_overview),
            ("Открыть Kaskad Research Workbench", self.open_kaskad_workspace),
            ("Создать embedded-проект", self.embedded_new_project),
            ("Проверить профиль MCU", self.embedded_inspect_project),
            ("Менеджер плагинов", self.show_plugins),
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
        bar = ttk.Frame(self, padding=(10, 8))
        bar.pack(fill="x")
        for label, command in (
            ("Создать", self.new_file), ("Открыть", self.open_file),
            ("Папка", self.open_folder), ("Kaskad", self.open_kaskad_workspace), ("Сохранить", self.save_file),
        ):
            ttk.Button(bar, text=label, command=command, style="Toolbar.TButton").pack(side="left", padx=(0, 4))
        ttk.Separator(bar, orient="vertical").pack(side="left", fill="y", padx=7)
        ttk.Button(bar, text="Проверить", command=self.check_source, style="Toolbar.TButton").pack(side="left", padx=3)
        ttk.Button(bar, text="AST", command=self.inspect_ast, style="Toolbar.TButton").pack(side="left", padx=3)
        ttk.Button(bar, text="▶ Запустить", command=self.run_source, style="Toolbar.TButton").pack(side="left", padx=3)
        ttk.Button(bar, text="JS Run", command=self.run_node_source, style="Toolbar.TButton").pack(side="left", padx=3)
        ttk.Button(bar, text="JS Check", command=self.check_node_source, style="Toolbar.TButton").pack(side="left", padx=3)
        ttk.Button(bar, text="JS Debug", command=lambda: self.run_node_source(inspect=True), style="Toolbar.TButton").pack(side="left", padx=3)
        ttk.Button(bar, text="JS Stop", command=self.stop_node_source, style="Toolbar.TButton").pack(side="left", padx=3)
        ttk.Button(bar, text="Отладка", command=self.debug_source, style="Toolbar.TButton").pack(side="left", padx=3)
        ttk.Button(bar, text="Точка останова", command=self.toggle_breakpoint, style="Toolbar.TButton").pack(side="left", padx=3)
        ttk.Button(bar, text="Атмосфера", command=self.toggle_ui_theme, style="Toolbar.TButton").pack(side="left", padx=3)
        self.file_label = tk.StringVar(value="Untitled.rpr")
        ttk.Label(bar, textvariable=self.file_label, style="Muted.TLabel").pack(side="right", padx=8)

    def _build_workspace(self) -> None:
        outer = ttk.Panedwindow(self, orient="horizontal")
        outer.pack(fill="both", expand=True, padx=10, pady=(0, 8))
        project = ttk.Frame(outer, width=245)
        main = ttk.Frame(outer)
        outer.add(project, weight=1)
        outer.add(main, weight=4)

        ttk.Label(project, text="ПРОЕКТ", style="PaneTitle.TLabel", padding=(5, 7)).pack(anchor="w")
        self.project_tree = ttk.Treeview(project, show="tree", selectmode="browse")
        self.project_tree.pack(fill="both", expand=True)
        self.project_tree.bind("<Double-1>", self._open_tree_selection)
        self.project_tree.bind("<Return>", self._open_tree_selection)

        panes = ttk.Panedwindow(main, orient="vertical")
        panes.pack(fill="both", expand=True)
        editor_frame = ttk.Frame(panes)
        output_frame = ttk.Frame(panes)
        panes.add(editor_frame, weight=4)
        panes.add(output_frame, weight=1)
        ttk.Label(editor_frame, text="ИСХОДНЫЙ КОД", style="PaneTitle.TLabel", padding=(4, 5)).pack(anchor="w")

        editor_shell = ttk.Frame(editor_frame)
        editor_shell.pack(fill="both", expand=True)
        self.line_numbers = tk.Canvas(editor_shell, width=48, highlightthickness=0, background="#f1f5f9")
        self.line_numbers.pack(side="left", fill="y")
        self.editor = ScrolledText(
            editor_shell, wrap="none", undo=True, maxundo=-1,
            font=self._editor_font, tabs=("4c",), padx=10, pady=10,
        )
        self.editor.pack(side="left", fill="both", expand=True)
        self.editor.configure(takefocus=True, highlightthickness=2, highlightbackground="#3A3A3A",
                              highlightcolor="#FFE45C", insertwidth=2)
        self.editor.tag_configure("keyword", foreground="#7c3aed")
        self.editor.tag_configure("string", foreground="#0f766e")
        self.editor.tag_configure("number", foreground="#b45309")
        self.editor.tag_configure("comment", foreground="#64748b", font=("Cascadia Code", 20, "italic"))
        self.editor.bind("<<Modified>>", self._on_modified)
        self.editor.bind("<KeyRelease>", self._on_editor_key)
        self.editor.bind("<MouseWheel>", self._redraw_line_numbers)
        self.editor.bind("<ButtonRelease-1>", self._update_cursor_status)
        self.editor.bind("<Configure>", self._redraw_line_numbers)
        self.editor.bind("<Control-space>", self._completion_shortcut)
        self.editor.bind("<Control-plus>", lambda _event: (self.adjust_editor_font(1), "break")[1])
        self.editor.bind("<Control-equal>", lambda _event: (self.adjust_editor_font(1), "break")[1])
        self.editor.bind("<Control-minus>", lambda _event: (self.adjust_editor_font(-1), "break")[1])
        self.editor.bind("<Control-0>", lambda _event: (self.reset_editor_font(), "break")[1])
        self.editor.bind("<Control-MouseWheel>", self._editor_zoom_wheel)
        self.editor.bind("<Control-Button-4>", lambda _event: (self.adjust_editor_font(1), "break")[1])
        self.editor.bind("<Control-Button-5>", lambda _event: (self.adjust_editor_font(-1), "break")[1])

        header = ttk.Frame(output_frame)
        header.pack(fill="x")
        ttk.Label(header, text="ВЫВОД / ОТЛАДКА", style="PaneTitle.TLabel", padding=(5, 6)).pack(side="left")
        ttk.Button(header, text="Очистить", command=self.clear_output).pack(side="right", padx=4)
        tabs = ttk.Notebook(output_frame)
        tabs.pack(fill="both", expand=True)
        output_page = ttk.Frame(tabs)
        variables_page = ttk.Frame(tabs)
        stack_page = ttk.Frame(tabs)
        types_page = ttk.Frame(tabs)
        tabs.add(output_page, text="Вывод")
        tabs.add(variables_page, text="Переменные")
        tabs.add(stack_page, text="Стек вызовов")
        tabs.add(types_page, text="Типы / Диагностика")
        self.output_tabs = tabs
        self.output = ScrolledText(output_page, height=9, wrap="word", font=("Cascadia Code", 18), state="disabled")
        self.output.pack(fill="both", expand=True)
        self.type_view = ttk.Treeview(
            types_page,
            columns=("file", "line", "column", "severity", "code", "message"),
            show="headings",
            selectmode="browse",
        )
        for column, heading, width, stretch in (
            ("file", "Файл", 190, False),
            ("line", "Строка", 65, False),
            ("column", "Колонка", 70, False),
            ("severity", "Уровень", 95, False),
            ("code", "Код", 110, False),
            ("message", "Диагностика", 550, True),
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
        self.variables_view.heading("#0", text="Имя")
        self.variables_view.heading("value", text="Значение")
        self.variables_view.column("#0", width=220, stretch=True)
        self.variables_view.column("value", width=520, stretch=True)
        self.variables_view.pack(fill="both", expand=True)
        self.stack_view = tk.Listbox(stack_page, font=("Cascadia Code", 20))
        self.stack_view.pack(fill="both", expand=True)

    def _build_statusbar(self) -> None:
        self.status = tk.StringVar(value="Готово · Reaper Studio")
        self.cursor_status = tk.StringVar(value="Стр. 1, Столб. 1")
        bar = ttk.Frame(self, padding=(8, 4))
        bar.pack(fill="x")
        ttk.Label(bar, textvariable=self.status, anchor="w").pack(side="left", fill="x", expand=True)
        ttk.Label(bar, textvariable=self.cursor_status, anchor="e").pack(side="right")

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
            "<F9>": self.toggle_breakpoint, "<F12>": self.go_to_definition,
            "<Control-Shift-R>": self.rename_symbol,
            "<Control-Alt-k>": self.show_codex66,
            "<Control-plus>": lambda: self.adjust_editor_font(1),
            "<Control-equal>": lambda: self.adjust_editor_font(1),
            "<Control-minus>": lambda: self.adjust_editor_font(-1),
            "<Control-0>": self.reset_editor_font,
            "<Control-comma>": self.show_motion_settings,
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
        self._apply_editor_visuals()

    def _apply_editor_visuals(self) -> None:
        """Keep the code editor, syntax colors and line gutter in the active theme."""
        palette = getattr(self, "_dak_palette", {})
        theme_name = getattr(self, "_dak_theme", self._theme_name)
        dark = theme_name in {"dark", "night"}

        editor_bg = palette.get("surface", "#0F2A45" if dark else "#FFFFFF")
        editor_fg = palette.get("fg", "#E8EDF2" if dark else "#122C45")
        gutter_bg = palette.get("elevated", "#173A5E" if dark else "#EAF1FA")
        border = palette.get("border", "#31516F" if dark else "#CAD8E8")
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

        syntax = (
            {"keyword": "#C4B5FD", "string": "#5EEAD4",
             "number": "#FCD34D", "comment": "#A7B4C7"}
            if dark else
            {"keyword": "#6D28D9", "string": "#0F766E",
             "number": "#92400E", "comment": "#64748B"}
        )
        for token, color in syntax.items():
            self.editor.tag_configure(token, foreground=color)
        self.editor.tag_configure(
            "comment", foreground=syntax["comment"],
            font=("Cascadia Code", 10, "italic")
        )
        self.editor.tag_configure(
            "reference", background=selection, foreground=selection_fg
        )
        self._redraw_line_numbers()

    def toggle_ui_theme(self) -> None:
        self._theme_name = toggle_theme(self, "reaper-studio")
        self._theme_mode.set(self._theme_name)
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
        self._document_snapshot = None
        self._studio_check_generation += 1
        self._studio_check_running = False
        self.editor.delete("1.0", "end")
        self._dirty = False
        self._refresh_title()
        self.clear_output()
        self.status.set("Создан новый файл")
        self._schedule_highlight()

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
        self._dirty = False
        self._refresh_title()
        self.status.set(f"Открыт: {path}")
        self._schedule_highlight()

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
        self._refresh_title()
        self.status.set(f"Сохранено: {path}")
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
                "Запустить сохранённый Reaper Studio source в ограниченном reference runtime?\\n\\n"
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

    def embedded_new_project(self) -> None:
        directory = filedialog.askdirectory(parent=self, title="Создать проект встроенной C")
        if not directory:
            return
        try:
            root = embedded_init_project(directory)
        except (EmbeddedError, OSError, ValueError) as error:
            messagebox.showerror("Проект встроенной C", str(error), parent=self)
            return
        self._append_output(f"EMBEDDED: создан проект {root}")
        self._append_output("Проверьте embedded.json и linker.ld по документации конкретного MCU.")

    def embedded_inspect_project(self) -> None:
        directory = filedialog.askdirectory(parent=self, title="Выбрать проект встроенной C")
        if not directory:
            return
        try:
            report = embedded_inspect_project(directory)
        except (EmbeddedError, OSError, ValueError) as error:
            messagebox.showerror("Профиль встроенной C", str(error), parent=self)
            return
        profile = report["profile"]
        self._append_output(
            f"MCU: {profile['id']} | {profile['architecture']} | {profile['clock_hz']} Hz | "
            f"toolchain {'найден' if report['toolchain'] else 'не найден'}"
        )
        self._append_output(
            f"FLASH: {profile['flash']['size']} bytes | SRAM: {profile['sram']['size']} bytes | "
            f"stack reserve: {profile['stack_bytes']} bytes"
        )

    def embedded_build(self) -> None:
        directory = filedialog.askdirectory(parent=self, title="Выбрать проект встроенной C для сборки")
        if not directory:
            return
        self._append_output(f"EMBEDDED: сборка {directory}…")
        def worker() -> None:
            try:
                result = embedded_build_project(directory)
            except Exception as error:
                self._run_queue.put(("embedded-error", str(error)))
            else:
                self._run_queue.put(("embedded", result))
        threading.Thread(target=worker, name="reaper-embedded-build", daemon=True).start()

    def _finish_embedded_build(self, result: dict[str, object] | None, error: str | None) -> None:
        if error:
            self._append_output(f"EMBEDDED BUILD FAILED: {error}")
            self.status.set("Сборка встроенного проекта завершилась с ошибкой")
            return
        if result is None:
            return
        self._append_output(f"EMBEDDED BUILD: {'OVER BUDGET' if result['over_budget'] else 'success'}")
        for kind, path in result["artifacts"].items():
            self._append_output(f"{kind}: {path}")
        budget = result["budget"]
        self._append_output(
            f"FLASH: {budget['flash_used']}/{budget['flash_total']} bytes ({budget['flash_percent']}%) | "
            f"SRAM incl. stack: {budget['sram_used_with_stack']}/{budget['sram_total']} bytes ({budget['sram_percent']}%)"
        )
        self.status.set("Сборка встроенного проекта завершена" if not result["over_budget"] else "Образ превышает заданный объём памяти")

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
