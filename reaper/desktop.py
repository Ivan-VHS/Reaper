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
from reaper.runtime import Interpreter
from reaper.debugger import DebuggerStopped, RuntimeDebugger
from reaper.plugins import PluginError, PluginManager
from reaper.products import list_products
from reaper.ide_support import SOURCE_EXTENSIONS, highlight_spans, iter_project_entries, normalize_diagnostics
from reaper.language_service import LanguageService
from reaper.codex66 import export_json as export_codex66_json
from reaper.ui_motion import MotionController, MotionPreferences
from reaper.ui_ux_builder import UIUXBuilderWindow
from reaper.ui_theme import apply_theme, apply_ui_theme, set_dpi_awareness, syntax_palette_for, toggle_theme
from reaper.ui_materials import HardwareButton
from reaper.studio_visual import studio_palette_for
from reaper.studio_native import NativeStudioWorkbench
from reaper.studio_adapters import StudioAdapter, StudioAdapterRegistry

APP_TITLE = "Clo Reaper Studio 2027 · Ivan-VHS"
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
        if apply_sovereign_theme is not None:
            apply_sovereign_theme(self)
        self.title(APP_TITLE)
        screen_width = self.winfo_screenwidth()
        preferred_width = 2560 if screen_width >= 2560 else 1920 if screen_width >= 1920 else 1600
        preferred_height = round(preferred_width * 9 / 16)
        self._theme_name = apply_theme(self, "reaper-studio")
        self._studio_palette = apply_studio_surface(self, self._theme_name)
        fit_studio_window(
            self,
            preferred_width=preferred_width,
            preferred_height=preferred_height,
            min_width=800,
            min_height=450,
            aspect_ratio=16 / 9,
        )
        self.language_service = LanguageService(workers=1)
        self._language_uri = "reaper-studio://active-buffer.rpr"
        self._language_version = 0
        self._completion_window: ttk.Frame | None = None
        self._completion_items: list[dict[str, str]] = []
        self._completion_job: str | None = None
        self._debug_line: int | None = None
        self._editor_font_size = 14
        mono_family = getattr(self, "_studio_fonts", {}).get("mono", "TkFixedFont")
        self._editor_font = tkfont.Font(self, family=mono_family, size=self._editor_font_size)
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
        self._workspace_layout_mode: str | None = None
        self._workspace_layout_job: str | None = None
        self._compact_toolbar_controls: list[ttk.Widget] = []

        self._configure_styles()
        self.adapter_registry = StudioAdapterRegistry()
        self._register_studio_adapters()
        self._build_brand_strip()
        self._motion = MotionController(self, app_key="reaper-studio")
        self._build_menu()
        self._build_toolbar()
        self._build_main_views()
        self._apply_editor_visuals()
        self._build_statusbar()
        self._motion.fade_in()
        self._bind_shortcuts()
        self.bind_all("<Control-k>", self._command_palette_shortcut, add="+")
        self.bind_all("<Control-Shift-R>", lambda _event: self.open_rpr_editor(), add="+")
        self.bind_all("<Control-Shift-G>", lambda _event: self.open_gui_builder(), add="+")
        self.bind_all("<Control-Alt-w>", lambda _event: (self.show_native_workbench(), "break")[1], add="+")
        self.editor.bind("<Control-k>", self._command_palette_shortcut, add="+")
        self._insert_starter()
        self._native_workbench.refresh(log_event=False)
        self.after(50, self._drain_run_queue)
        self.after(900, self._refresh_runtime_badges)
        self.protocol("WM_DELETE_WINDOW", self._on_close)

    def _register_studio_adapters(self) -> None:
        """Register every Reaper IDE/Studio surface against the single-window host."""
        register = self.adapter_registry.register
        entries = (
            (StudioAdapter("reaper.ide", "Reaper IDE", "Workspace", "Main .rpr editor, project tree, diagnostics, runtime and debugger."), self.show_ide),
            (StudioAdapter("reaper.rpr-file-editor", "RPR File Editor", "Workspace", "Multi-document .rpr editing with canonical diagnostics and atomic saves."), self.open_rpr_editor),
            (StudioAdapter("reaper.native-workbench", "Native Studio Workbench", "Analysis", "AST, Program Flow, Quality Forge, theme inspection and source export."), self.show_native_workbench),
            (StudioAdapter("reaper.polyglot-studio", "Polyglot Studio", "Workspace", "Repository fleet IDE, Git, language toolchains and LSP/DAP sessions."), self.show_polyglot_studio),
            (StudioAdapter("reaper.imageforge", "ImageForge Studio", "Generative", "Local image generation, model catalogue and inference controls."), self.show_imageforge_studio),
            (StudioAdapter("reaper.portfolio", "Portfolio Workspace", "Workspace", "Local project portfolio and repository workbench hosted inside Reaper Studio."), self.show_portfolio_workspace),
            (StudioAdapter("reaper.uiux-builder", "UI/UX Builder", "Design", "Component tree, canvas, inspector and Reaper UI source workflow."), self.show_uiux_builder),
            (StudioAdapter("reaper.gui-builder", "RGUI Designer", "Design", "Native visual GUI designer for Reaper GUI declarations."), self.open_gui_builder),
            (StudioAdapter("reaper.native-ui-builder", "Native UI Builder", "Design", "Schema-backed native UI document editor and preview."), self.show_native_ui_builder),
            (StudioAdapter("reaper.ast-ui-builder", "AST UI Builder", "Design", "Edits the canonical make ui declaration through the Reaper parser."), self.show_reaper_ui_builder),
            (StudioAdapter("reaper.uiux-manifest", "UI/UX Manifest Preview", "Design", "Mounts validated Reaper UI/UX manifests in the shared design workspace."), self.show_uiux_manifest_picker),
            (StudioAdapter("reaper.plugins", "Plugin Catalog", "Tools", "Inspect the Reaper host's registered internal products and service ownership."), self.show_plugins),
            (StudioAdapter("reaper.vhs66", "VHS-66 Capability Browser", "Tools", "Search implementation maturity, constraints and linked IDE actions."), self.show_vhs66),
            (StudioAdapter("reaper.motion", "Motion Settings", "Tools", "Configure reduced motion, eco visuals and bounded spring response."), self.show_motion_settings),
            (StudioAdapter("reaper.joystick", "Joystick Authoring Mode", "Input", "Large-control block authoring mode using the canonical Reaper parser."), self.show_joystick_studio),
            (StudioAdapter("reaper.retro", "Reaper Retro Workbench", "Runtime", "Native retro runtime and game workbench inside the same host window."), self.show_retro_studio),
            (StudioAdapter("reaper.language-service", "Language Service / LSP", "Language", "Shared completion and current-document navigation/diagnostics service."), self.show_ide),
            (StudioAdapter("reaper.runtime-debugger", "Runtime Debugger", "Execution", "Breakpoints, stepping, variables and call stack on the existing debugger."), self.show_ide),
            (StudioAdapter("reaper.embedded-c", "Embedded C Workbench", "Targets", "MCU profiles, source inspection and explicit embedded build planning."), self.embedded_show_targets),
            (StudioAdapter("reaper.noo-tah", "NOO TAH / Node.js", "Runtime", "Node runtime diagnostics and explicit JavaScript check/run/debug actions."), self.noo_tah_doctor),
        )
        for adapter, handler in entries:
            register(adapter, handler)
        register(StudioAdapter(
            "reaper.lsp-stdio", "LSP stdio server", "Protocol",
            "Separate reaper-lsp transport for external clients; the embedded IDE uses LanguageService.",
            maturity="protocol",
        ))
        register(StudioAdapter(
            "reaper.dap-stdio", "DAP stdio server", "Protocol",
            "Separate reaper-dap transport; the embedded debugger uses RuntimeDebugger directly.",
            maturity="protocol",
        ))
        register(StudioAdapter(
            "reaper.native-c17-shell", "Native C17 Shell", "Platform",
            "Partial alternative host. It does not replace the qualified desktop shell.",
            maturity="partial",
        ))

    def _add_tool_page(self, notebook: ttk.Notebook, group: str, key: str, label: str) -> tk.Frame:
        page = ttk.Frame(notebook, style="Studio.Pane.TFrame")
        notebook.add(page, text=label)
        self._tool_views[key] = (group, notebook, page)
        return page

    def _select_tool(self, key: str) -> None:
        group, notebook, page = self._tool_views[key]
        group_page = self._tool_groups[group]
        self.main_views.select(group_page)
        notebook.select(page)

    def _build_main_views(self) -> None:
        """Mount Workspace, Design and Tools as nested pages in the only application window."""
        self.main_views = ttk.Notebook(self)
        self.main_views.pack(fill="both", expand=True, padx=10, pady=(8, 7))
        self._tool_views: dict[str, tuple[str, ttk.Notebook, tk.Misc]] = {}
        self._tool_groups: dict[str, tk.Misc] = {}

        for key, title in (("workspace", "Workspace"), ("design", "Design"), ("tools", "Tools")):
            group_page = ttk.Frame(self.main_views, style="Studio.Pane.TFrame")
            notebook = ttk.Notebook(group_page)
            notebook.pack(fill="both", expand=True, padx=5, pady=5)
            self.main_views.add(group_page, text=title)
            self._tool_groups[key] = group_page
            setattr(self, f"_{key}_views", notebook)

        workspace_views = self._workspace_views
        design_views = self._design_views
        tools_views = self._tools_views
        self.ide_page = self._add_tool_page(workspace_views, "workspace", "ide", "IDE")
        self.rpr_page = self._add_tool_page(workspace_views, "workspace", "rpr", "RPR Files")
        self.studio_page = self._add_tool_page(workspace_views, "workspace", "studio", "Studio Workbench")
        self.portfolio_page = self._add_tool_page(workspace_views, "workspace", "portfolio", "Portfolio")
        self.polyglot_page = self._add_tool_page(workspace_views, "workspace", "polyglot", "Polyglot")

        self.uiux_page = self._add_tool_page(design_views, "design", "uiux", "UI/UX")
        self.rgui_page = self._add_tool_page(design_views, "design", "rgui", "RGUI")
        self.native_ui_page = self._add_tool_page(design_views, "design", "native_ui", "Native UI")
        self.ast_ui_page = self._add_tool_page(design_views, "design", "ast_ui", "AST UI")
        self.uiux_manifest_page = self._add_tool_page(design_views, "design", "uiux_manifest", "UI/UX Manifest")

        self.adapters_page = self._add_tool_page(tools_views, "tools", "adapters", "Adapters")
        self.plugins_page = self._add_tool_page(tools_views, "tools", "plugins", "Plugins")
        self.motion_page = self._add_tool_page(tools_views, "tools", "motion", "Motion")
        self.commands_page = self._add_tool_page(tools_views, "tools", "commands", "Commands")
        self.codex_page = self._add_tool_page(tools_views, "tools", "codex", "VHS-66")
        self.joystick_page = self._add_tool_page(tools_views, "tools", "joystick", "Joystick")
        self.retro_page = self._add_tool_page(tools_views, "tools", "retro", "Retro")
        self.imageforge_page = self._add_tool_page(tools_views, "tools", "imageforge", "ImageForge")

        self._build_workspace(parent=self.ide_page)
        from reaper.rpr_editor import RprFileEditorWindow
        self._rpr_file_editor_window = RprFileEditorWindow(self.rpr_page, host=self)
        self._rpr_file_editor_window.pack(fill="both", expand=True)
        self._native_workbench = NativeStudioWorkbench(self, parent=self.studio_page)
        self._build_adapter_page()
        self._build_plugins_page()
        self._build_motion_page()
        self._build_command_palette_page()

    def show_ide(self) -> None:
        self._select_tool("ide")
        self.editor.focus_set()

    def show_native_workbench(self) -> None:
        self._select_tool("studio")
        self._native_workbench.refresh(log_event=False)

    def show_studio_adapters(self) -> None:
        self._select_tool("adapters")
        self._refresh_adapter_list()
        self._adapter_search.focus_set()

    def open_rpr_editor(self) -> None:
        """Select the embedded multi-document RPR editor page."""
        path = self.current_file
        if path is not None and path.suffix.lower() == ".rpr" and self._dirty:
            if not self.save_file():
                return
        if path is not None and path.suffix.lower() == ".rpr":
            try:
                self._rpr_file_editor_window.open_path(path)
            except (OSError, ValueError, tk.TclError) as error:
                messagebox.showerror("RPR File Editor", str(error), parent=self)
                return
        self._select_tool("rpr")

    def show_uiux_builder(self) -> None:
        """Select the embedded Reaper UI/UX Builder page."""
        if not hasattr(self, "_uiux_builder_window") or not self._uiux_builder_window.winfo_exists():
            self._uiux_builder_window = UIUXBuilderWindow(self.uiux_page, host=self)
            self._uiux_builder_window.pack(fill="both", expand=True)
        self._select_tool("uiux")

    def open_gui_builder(self, project_path: str | Path | None = None) -> None:
        """Select the embedded RGUI Designer page."""
        try:
            current = getattr(self, "_gui_builder_window", None)
            if current is None or not current.winfo_exists():
                from reaper.gui_builder_studio import RguiDesignerWindow
                current = RguiDesignerWindow(self.rgui_page, project_path, host=self)
                current.pack(fill="both", expand=True)
                self._gui_builder_window = current
            elif project_path is not None:
                current.open_project(project_path)
            self._select_tool("rgui")
        except (ImportError, tk.TclError, OSError, ValueError) as error:
            messagebox.showerror("RGUI Studio", str(error), parent=self)

    def show_native_ui_builder(self) -> None:
        """Select the schema-backed Native UI Builder."""
        try:
            builder = getattr(self, "_native_ui_builder", None)
            if builder is None or not builder.window.winfo_exists():
                from reaper.studio_ui_builder import NativeUIBuilder
                builder = NativeUIBuilder(self.native_ui_page, host=self)
                self._native_ui_builder = builder
            self._select_tool("native_ui")
        except (ImportError, tk.TclError, OSError, ValueError) as error:
            messagebox.showerror("Native UI Builder", str(error), parent=self)

    def show_reaper_ui_builder(self) -> None:
        """Select the AST-backed make ui builder, sharing the canonical editor buffer."""
        try:
            builder = getattr(self, "_reaper_ui_builder", None)
            if builder is None or not builder.winfo_exists():
                from reaper.ui_builder import ReaperUIBuilder
                builder = ReaperUIBuilder(
                    self.ast_ui_page,
                    self._source,
                    self._replace_source_from_builder,
                    self._source_name,
                    host=self,
                )
                builder.pack(fill="both", expand=True)
                self._reaper_ui_builder = builder
            self._select_tool("ast_ui")
        except (ImportError, tk.TclError, OSError, ValueError) as error:
            messagebox.showerror("AST UI Builder", str(error), parent=self)

    def show_uiux_manifest_picker(self) -> None:
        """Choose and mount a validated manifest in the embedded Design workspace."""
        filename = filedialog.askopenfilename(
            parent=self,
            title="Open Reaper UI/UX manifest",
            filetypes=(("UI/UX manifest", "*.json"), ("All files", "*.*")),
        )
        if not filename:
            return
        try:
            from reaper.uiux import load_manifest
            manifest = load_manifest(filename)
        except (ImportError, OSError, ValueError, RuntimeError) as error:
            messagebox.showerror("UI/UX Manifest", str(error), parent=self)
            return
        self.show_uiux_manifest(manifest)

    def show_uiux_manifest(self, manifest: dict[str, Any], *, theme: str | None = None) -> None:
        """Mount a validated manifest preview as a Design page in the single host."""
        try:
            from reaper.uiux import mount_tk
            mounted = getattr(self, "_uiux_manifest_app", None)
            if mounted is not None:
                mounted.frame.destroy()
            self._uiux_manifest_app = mount_tk(
                self.uiux_manifest_page,
                manifest,
                theme=theme,
                action_handler=self._dispatch_uiux_manifest_action,
            )
            self._select_tool("uiux_manifest")
        except (ImportError, tk.TclError, OSError, ValueError, RuntimeError) as error:
            messagebox.showerror("UI/UX Manifest", str(error), parent=self)

    def _dispatch_uiux_manifest_action(self, action: str) -> None:
        """Map manifest actions only to explicit Reaper Studio capabilities."""
        actions = {
            "open_ide": self.show_ide,
            "open_rpr_editor": self.open_rpr_editor,
            "open_uiux_builder": self.show_uiux_builder,
            "open_gui_builder": self.open_gui_builder,
            "open_workbench": self.show_native_workbench,
            "open_adapters": self.show_studio_adapters,
            "open_plugins": self.show_plugins,
            "run_source": self.run_source,
            "check_source": self.check_source,
            "debug_source": self.debug_source,
        }
        callback = actions.get(action)
        if callback is None:
            self.status.set(f"UI/UX action is not registered: {action}")
            return
        callback()

    def _replace_source_from_builder(self, source: str) -> None:
        if not self._confirm_discard():
            return
        self.editor.delete("1.0", "end")
        self.editor.insert("1.0", source)
        self.editor.edit_modified(True)
        self._on_modified()
        self._sync_language_document()
        self._schedule_highlight()
        self.show_ide()

    def show_plugins(self) -> None:
        self._select_tool("plugins")

    def show_motion_settings(self) -> None:
        self._select_tool("motion")

    def show_command_palette(self) -> None:
        self._select_tool("commands")
        self._command_search.focus_set()
        self._command_search.selection_range(0, "end")

    def show_vhs66(self) -> None:
        try:
            page = getattr(self, "_vhs66_page", None)
            if page is None or not page.winfo_exists():
                from reaper.codex66_ui import VHS66Window
                commands = {
                    "open_ide": self.show_ide,
                    "open_rpr_editor": self.open_rpr_editor,
                    "open_uiux_builder": self.show_uiux_builder,
                    "open_gui_builder": self.open_gui_builder,
                    "open_workbench": self.show_native_workbench,
                    "open_adapters": self.show_studio_adapters,
                    "open_plugins": self.show_plugins,
                    "open_kaskad": self.open_kaskad_workspace,
                    "run_source": self.run_source,
                    "check_source": self.check_source,
                    "debug_source": self.debug_source,
                }
                page = VHS66Window(self.codex_page, commands, host=self)
                page.pack(fill="both", expand=True)
                self._vhs66_page = page
            self._select_tool("codex")
        except (ImportError, tk.TclError, OSError, ValueError) as error:
            messagebox.showerror("VHS-66", str(error), parent=self)

    def show_portfolio_workspace(self) -> None:
        try:
            page = getattr(self, "_portfolio_workspace", None)
            if page is None:
                from reaper.studio_portfolio import PortfolioWorkspaceWindow
                page = PortfolioWorkspaceWindow(self.portfolio_page, host=self)
                self._portfolio_workspace = page
            self._select_tool("portfolio")
        except (ImportError, tk.TclError, OSError, ValueError) as error:
            messagebox.showerror("Portfolio Workspace", str(error), parent=self)

    def show_polyglot_studio(self, workspace: Path | str | None = None) -> None:
        """Mount the repository-fleet IDE inside the same Reaper Studio window."""
        try:
            page = getattr(self, "_polyglot_page", None)
            if page is None or not self._widget_exists(page.container):
                from reaper.polyglot_studio import launch_gui
                page = launch_gui(
                    Path(workspace) if workspace is not None else None,
                    parent=self.polyglot_page,
                    host=self,
                )
                self._polyglot_page = page
            elif workspace is not None:
                page._set_workspace(Path(workspace))
            self._select_tool("polyglot")
        except (ImportError, tk.TclError, OSError, ValueError) as error:
            messagebox.showerror("Polyglot Studio", str(error), parent=self)

    def show_imageforge_studio(
        self,
        models_dir: str = "models/image",
        output_dir: str = "output/image",
        device: str = "auto",
        low_vram: bool = False,
    ) -> None:
        """Mount local ImageForge generation controls inside Reaper Studio."""
        try:
            page = getattr(self, "_imageforge_studio", None)
            if page is None or not self._widget_exists(page):
                from reaper.imageforge.engine import ImageForge
                from reaper.imageforge.studio import ImageForgeStudio
                engine = ImageForge(models_dir, output_dir, device, low_vram)
                page = ImageForgeStudio(self.imageforge_page, engine, host=self)
                page.pack(fill="both", expand=True)
                self._imageforge_studio = page
            self._select_tool("imageforge")
        except (ImportError, tk.TclError, OSError, ValueError, RuntimeError) as error:
            messagebox.showerror("ImageForge Studio", str(error), parent=self)

    def _insert_tool_source(self, source: str) -> None:
        self.show_ide()
        self.editor.insert("insert", source)
        self.editor.edit_modified(True)
        self._on_modified()
        self._sync_language_document()
        self._schedule_highlight()

    def show_joystick_studio(self) -> None:
        try:
            page = getattr(self, "_joystick_studio", None)
            if page is None or not self._widget_exists(page):
                from reaper.input_modes_ui import JoystickStudio
                page = JoystickStudio(self.joystick_page, self._insert_tool_source, on_close=self.show_ide)
                page.pack(fill="both", expand=True)
                self._joystick_studio = page
            self._select_tool("joystick")
        except (ImportError, tk.TclError, OSError, ValueError) as error:
            messagebox.showerror("Joystick authoring mode", str(error), parent=self)

    def show_retro_studio(self) -> None:
        try:
            page = getattr(self, "_retro_studio", None)
            if page is None or not self._widget_exists(page):
                from reaper.retro_studio import RetroStudioWindow
                page = RetroStudioWindow(self.retro_page, on_close=self.show_ide)
                page.pack(fill="both", expand=True)
                self._retro_studio = page
            self._select_tool("retro")
        except (ImportError, tk.TclError, OSError, ValueError) as error:
            messagebox.showerror("Reaper Retro", str(error), parent=self)

    @staticmethod
    def _widget_exists(widget: Any) -> bool:
        try:
            return bool(widget.winfo_exists())
        except (AttributeError, tk.TclError):
            return False

    def _build_brand_strip(self) -> None:
        """Build the persistent Reaper Studio identity and global actions."""
        palette = self._studio_palette
        bar = ttk.Frame(self, style="Studio.Header.TFrame", padding=(16, 8))
        bar.pack(fill="x")
        mark = tk.Canvas(
            bar, width=40, height=40, background=palette["surface"],
            borderwidth=0, highlightthickness=0,
        )
        mark.pack(side="left", padx=(0, 11))
        mark.create_oval(5, 16, 30, 32, fill=palette["brand"], outline=palette["brand"])
        mark.create_oval(21, 7, 34, 23, fill=palette["brand"], outline=palette["brand"])
        mark.create_polygon(31, 13, 39, 15, 32, 19, fill="#E9AC32", outline="#E9AC32")
        mark.create_oval(28, 10, 30, 12, fill=palette["on_brand"], outline=palette["on_brand"])
        identity = ttk.Frame(bar, style="Studio.Header.TFrame")
        identity.pack(side="left", anchor="center")
        ttk.Label(identity, text="Reaper Studio", style="Studio.Brand.TLabel").pack(anchor="w")
        ttk.Label(identity, text="ONE APPLICATION · ONE LANGUAGE · ONE WORKSPACE",
                  style="Studio.Subtitle.TLabel").pack(anchor="w")
        nav = ttk.Frame(bar, style="Studio.Header.TFrame")
        nav.pack(side="left", padx=(32, 0), fill="y")
        for label, command in (
            ("CODE", self.show_ide),
            ("STUDIO", self.show_native_workbench),
            ("DESIGN", self.show_uiux_builder),
            ("TOOLS", self.show_studio_adapters),
        ):
            ttk.Button(nav, text=label, command=command, style="Studio.Nav.TButton").pack(side="left", padx=2)
        ttk.Button(
            bar, text="⌕  Commands", command=self.show_command_palette,
            style="Studio.Toolbar.TButton",
        ).pack(side="right", padx=(8, 0))
        ttk.Label(bar, text="RPR", style="Studio.Badge.TLabel").pack(side="right", padx=8)

    def _build_menu(self) -> None:
        menu = tk.Menu(self)
        file_menu = tk.Menu(menu, tearoff=False)
        file_menu.add_command(label="Новый файл", command=self.new_file, accelerator="Ctrl+N")
        file_menu.add_command(label="Открыть файл…", command=self.open_file, accelerator="Ctrl+O")
        file_menu.add_command(label="Открыть папку проекта…", command=self.open_folder)
        file_menu.add_command(label="Project Atlas…", command=self.open_project_atlas)
        file_menu.add_command(label="Сохранить", command=self.save_file, accelerator="Ctrl+S")
        file_menu.add_command(label="Сохранить как…", command=self.save_as, accelerator="Ctrl+Shift+S")
        file_menu.add_separator()
        file_menu.add_command(label="Закрыть Reaper Studio", command=self._on_close)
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
        run_menu.add_command(label="Остановить", command=self.stop_debug)
        run_menu.add_separator()
        run_menu.add_command(label="Запустить JavaScript", command=self.run_node_source)
        run_menu.add_command(label="Проверить JavaScript", command=self.check_node_source)
        run_menu.add_command(label="Node.js diagnostics", command=self.noo_tah_doctor)
        menu.add_cascade(label="Выполнение", menu=run_menu)

        design_menu = tk.Menu(menu, tearoff=False)
        design_menu.add_command(label="UI/UX Builder", command=self.show_uiux_builder)
        design_menu.add_command(label="RGUI Designer", command=self.open_gui_builder)
        design_menu.add_command(label="Native UI Builder", command=self.show_native_ui_builder)
        design_menu.add_command(label="AST UI Builder", command=self.show_reaper_ui_builder)
        design_menu.add_command(label="UI/UX Manifest Preview", command=self.show_uiux_manifest_picker)
        menu.add_cascade(label="Дизайн", menu=design_menu)

        workspace_menu = tk.Menu(menu, tearoff=False)
        workspace_menu.add_command(label="IDE · Editor", command=self.show_ide)
        workspace_menu.add_command(label="RPR File Editor", command=self.open_rpr_editor)
        workspace_menu.add_command(label="Native Workbench", command=self.show_native_workbench)
        workspace_menu.add_command(label="Portfolio Workspace", command=self.show_portfolio_workspace)
        workspace_menu.add_command(label="Polyglot Studio", command=self.show_polyglot_studio)
        workspace_menu.add_command(label="Joystick Authoring", command=self.show_joystick_studio)
        workspace_menu.add_command(label="Reaper Retro", command=self.show_retro_studio)
        menu.add_cascade(label="Рабочая область", menu=workspace_menu)

        tools_menu = tk.Menu(menu, tearoff=False)
        tools_menu.add_command(label="Адаптеры", command=self.show_studio_adapters)
        tools_menu.add_command(label="ImageForge Studio", command=self.show_imageforge_studio)
        tools_menu.add_command(label="Внутренние продукты", command=self.show_plugins)
        tools_menu.add_command(label="VHS-66", command=self.show_vhs66)
        tools_menu.add_command(label="Настройки движения", command=self.show_motion_settings)
        tools_menu.add_command(label="Профили встроенной C", command=self.embedded_show_targets)
        tools_menu.add_command(label="Инспекция C", command=self.embedded_inspect_project)
        tools_menu.add_command(label="План сборки C", command=self.embedded_build)
        tools_menu.add_command(label="Kaskad Workbench", command=self.open_kaskad_workspace)
        menu.add_cascade(label="Инструменты", menu=tools_menu)

        view_menu = tk.Menu(menu, tearoff=False)
        for mode, label in (
            ("system", "Системная"), ("light", "Светлая"), ("dark", "Тёмная"),
            ("dawn", "Рассвет"), ("sunset", "Закат"), ("night", "Ночь"),
        ):
            view_menu.add_radiobutton(
                label=label, variable=self._theme_mode, value=mode,
                command=self.apply_visual_theme,
            )
        view_menu.add_separator()
        view_menu.add_command(label="Увеличить текст", command=lambda: self.adjust_editor_font(1), accelerator="Ctrl++")
        view_menu.add_command(label="Уменьшить текст", command=lambda: self.adjust_editor_font(-1), accelerator="Ctrl+-")
        view_menu.add_command(label="Сбросить текст", command=self.reset_editor_font, accelerator="Ctrl+0")
        view_menu.add_command(label="Motion settings", command=self.show_motion_settings)
        menu.add_cascade(label="Вид", menu=view_menu)
        self.configure(menu=menu)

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

    def _build_toolbar(self) -> None:
        """Create a quiet command deck with one tactile primary action."""
        bar = ttk.Frame(self, style="Studio.Command.TFrame", padding=(12, 7))
        bar.pack(fill="x")
        for label, command in (("New", self.new_file), ("Open", self.open_file), ("Folder", self.open_folder), ("Atlas", self.open_project_atlas), ("Save", self.save_file)):
            ttk.Button(bar, text=label, command=command, style="Studio.Toolbar.TButton").pack(side="left", padx=(0, 5))
        ttk.Separator(bar, orient="vertical").pack(side="left", fill="y", padx=8, pady=4)
        ttk.Button(bar, text="UI Builder", command=self.open_gui_builder, style="Studio.Toolbar.TButton").pack(side="left", padx=4)
        ttk.Button(bar, text="RPR Editor", command=self.open_rpr_editor, style="Studio.Toolbar.TButton").pack(side="left", padx=4)
        ttk.Button(bar, text="Workbench", command=self.show_native_workbench, style="Studio.Toolbar.TButton").pack(side="left", padx=4)
        ttk.Button(bar, text="Adapters", command=self.show_studio_adapters, style="Studio.Toolbar.TButton").pack(side="left", padx=4)
        ttk.Button(bar, text="Plugins", command=self.show_plugins, style="Studio.Toolbar.TButton").pack(side="left", padx=4)
        ttk.Button(bar, text="Embedded build", command=self.embedded_build, style="Studio.Toolbar.TButton").pack(side="left", padx=4)
        self.run_button = HardwareButton(bar, text="Run  F5", command=self.run_source, palette=self._studio_palette, width=100, height=46, variant="primary")
        self.run_button.pack(side="left", padx=(12, 5))
        ttk.Button(bar, text="Check", command=self.check_source, style="Studio.Toolbar.TButton").pack(side="left", padx=4)
        ttk.Button(bar, text="Debug", command=self.debug_source, style="Studio.Toolbar.TButton").pack(side="left", padx=4)
        ttk.Button(bar, text="Break", command=self.toggle_breakpoint, style="Studio.Toolbar.TButton").pack(side="left", padx=4)
        self.file_label = tk.StringVar(value="Untitled.rpr")
        ttk.Label(bar, textvariable=self.file_label, style="Studio.Meta.TLabel").pack(side="right", padx=(10, 7))
        ttk.Button(bar, text="⌕", command=self.show_command_palette, style="Studio.Toolbar.TButton", width=3).pack(side="right", padx=3)
        ttk.Button(bar, text="Theme", command=self.toggle_ui_theme, style="Studio.Toolbar.TButton").pack(side="right", padx=3)


    def _build_workspace(self, parent: tk.Misc | None = None) -> None:
        """Compose explorer, editor, debugger and terminal inside the IDE page."""
        p = self._studio_palette
        host = parent if parent is not None else self
        self.workspace_layout = ttk.Panedwindow(host, orient="horizontal")
        self.workspace_layout.pack(fill="both", expand=True, padx=10, pady=(8, 7))
        project_shell = ttk.Frame(self.workspace_layout, style="Studio.Pane.TFrame", width=260)
        center_shell = ttk.Frame(self.workspace_layout, style="Studio.Pane.TFrame")
        inspector_shell = ttk.Frame(self.workspace_layout, style="Studio.Pane.TFrame", width=286)
        self.project_shell = project_shell
        self.center_shell = center_shell
        self.inspector_shell = inspector_shell
        self.workspace_layout.add(project_shell, weight=1)
        self.workspace_layout.add(center_shell, weight=5)
        self.workspace_layout.add(inspector_shell, weight=2)

        activity = ttk.Frame(project_shell, style="Studio.Pane.TFrame", width=62)
        activity.pack(side="left", fill="y")
        activity.pack_propagate(False)
        for label, command in (("Files", self._focus_project_tree), ("Search", self.find_text),
                               ("Plugins", self.show_plugins), ("Build", self.embedded_build),
                               ("Settings", self.show_motion_settings)):
            ttk.Button(activity, text=label, command=command, style="Studio.Rail.TButton").pack(fill="x", padx=3, pady=3)

        explorer = ttk.Frame(project_shell, style="Studio.Pane.TFrame")
        explorer.pack(side="left", fill="both", expand=True)
        project_heading = ttk.Frame(explorer, style="Studio.PaneHeader.TFrame", padding=(10, 11))
        project_heading.pack(fill="x")
        ttk.Label(project_heading, text="PROJECT EXPLORER", style="Studio.PaneTitle.TLabel").pack(side="left")
        ttk.Button(project_heading, text="＋", command=self.open_folder, style="Studio.Toolbar.TButton", width=3).pack(side="right")
        self.project_tree = ttk.Treeview(explorer, show="tree", selectmode="browse")
        self.project_tree.pack(fill="both", expand=True, padx=(6, 4), pady=(3, 8))
        self.project_tree.bind("<Double-1>", self._open_tree_selection)
        self.project_tree.bind("<Return>", self._open_tree_selection)
        self.project_hint = ttk.Label(explorer, text="Open a folder to browse project files.",
                                      style="Studio.Meta.TLabel", wraplength=170, justify="left")
        self.project_hint.pack(anchor="w", padx=12, pady=(0, 12))

        center_panes = ttk.Panedwindow(center_shell, orient="vertical")
        self.center_panes = center_panes
        center_panes.pack(fill="both", expand=True)
        editor_frame = ttk.Frame(center_panes, style="Studio.Pane.TFrame")
        self._editor_frame = editor_frame
        output_frame = ttk.Frame(center_panes, style="Studio.Pane.TFrame")
        center_panes.add(editor_frame, weight=5)
        center_panes.add(output_frame, weight=2)

        editor_heading = ttk.Frame(editor_frame, style="Studio.EditorHeader.TFrame", padding=(8, 5))
        editor_heading.pack(fill="x")
        ttk.Label(editor_heading, text="R", style="Studio.Badge.TLabel").pack(side="left", padx=(2, 8))
        ttk.Label(editor_heading, textvariable=self.file_label, style="Studio.FileTab.TLabel").pack(side="left")
        ttk.Label(editor_heading, text="RPR", style="Studio.Meta.TLabel").pack(side="left", padx=8)
        ttk.Button(editor_heading, text="+", command=self.new_file, style="Studio.Toolbar.TButton", width=3).pack(side="left", padx=4)
        ttk.Label(editor_heading, text="UTF-8  ·  LF", style="Studio.Meta.TLabel").pack(side="right", padx=8)

        editor_shell = tk.Frame(editor_frame, background=p["editor_bg"],
                                highlightthickness=1, highlightbackground=p["border"])
        editor_shell.pack(fill="both", expand=True, padx=5, pady=(0, 5))
        self.line_numbers = tk.Canvas(editor_shell, width=54, highlightthickness=0,
                                      background=p["editor_gutter"], borderwidth=0)
        self.line_numbers.pack(side="left", fill="y")
        self.editor = ScrolledText(editor_shell, wrap="none", undo=True, maxundo=-1,
                                   font=self._editor_font, tabs=("4c",), padx=15, pady=12,
                                   relief="flat", borderwidth=0)
        self.editor.pack(side="left", fill="both", expand=True)
        self.editor.configure(takefocus=True, highlightthickness=0, insertwidth=2)
        for tag, color in (("keyword", p["syntax_keyword"]), ("string", p["syntax_string"]),
                           ("number", p["syntax_number"]), ("comment", p["syntax_comment"])):
            self.editor.tag_configure(tag, foreground=color)
        self.editor.tag_configure("debug-line", background=p["selection"])
        self.editor.tag_configure("reference", background=p["selection"], foreground=p["selection_fg"])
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

        output_heading = ttk.Frame(output_frame, style="Studio.PaneHeader.TFrame", padding=(9, 7))
        output_heading.pack(fill="x")
        ttk.Label(output_heading, text="OUTPUT", style="Studio.PaneTitle.TLabel").pack(side="left")
        ttk.Button(output_heading, text="Clear", command=self.clear_output, style="Studio.Toolbar.TButton").pack(side="right")
        self.output_tabs = ttk.Notebook(output_frame)
        self.output_tabs.pack(fill="both", expand=True, padx=5, pady=(0, 5))
        terminal_page = ttk.Frame(self.output_tabs, style="Studio.Pane.TFrame")
        problems_page = ttk.Frame(self.output_tabs, style="Studio.Pane.TFrame")
        self.output_tabs.add(terminal_page, text="Terminal")
        self.output_tabs.add(problems_page, text="Problems")
        mono_family = getattr(self, "_studio_fonts", {}).get("mono", "TkFixedFont")
        self.output = ScrolledText(terminal_page, height=7, wrap="word", font=(mono_family, 10),
                                   state="disabled", relief="flat", borderwidth=0)
        self.output.pack(fill="both", expand=True, padx=7, pady=6)
        self.type_view = ttk.Treeview(problems_page, columns=("file", "line", "column", "severity", "code", "message"),
                                      show="headings", selectmode="browse")
        for column, heading, width, stretch in (
            ("file", "File", 160, False), ("line", "Line", 55, False), ("column", "Column", 65, False),
            ("severity", "Severity", 82, False), ("code", "Code", 96, False), ("message", "Diagnostic", 420, True),
        ):
            self.type_view.heading(column, text=heading)
            self.type_view.column(column, width=width, anchor="w" if column in {"file", "code", "message"} else "center", stretch=stretch)
        self.type_view.pack(fill="both", expand=True, padx=5, pady=5)
        self.type_view.bind("<Double-1>", self._open_type_diagnostic)

        debugger_heading = ttk.Frame(inspector_shell, style="Studio.PaneHeader.TFrame", padding=(11, 11))
        debugger_heading.pack(fill="x")
        ttk.Label(debugger_heading, text="DEBUGGER", style="Studio.PaneTitle.TLabel").pack(side="left")
        self.debug_state_var = tk.StringVar(value="Ready")
        ttk.Label(debugger_heading, textvariable=self.debug_state_var, style="Studio.Meta.TLabel").pack(side="right")
        debug_controls = ttk.Frame(inspector_shell, style="Studio.Pane.TFrame", padding=(8, 6))
        debug_controls.pack(fill="x")
        ttk.Button(debug_controls, text="Continue", command=self.continue_debug, style="Studio.Primary.TButton").pack(side="left", padx=2)
        ttk.Button(debug_controls, text="Step", command=self.step_debug, style="Studio.Toolbar.TButton").pack(side="left", padx=2)
        ttk.Button(debug_controls, text="Stop", command=self.stop_debug, style="Studio.Toolbar.TButton").pack(side="left", padx=2)

        self.inspector_tabs = ttk.Notebook(inspector_shell)
        self.inspector_tabs.pack(fill="both", expand=True, padx=5, pady=(2, 5))
        self.variables_page = ttk.Frame(self.inspector_tabs, style="Studio.Pane.TFrame")
        stack_page = ttk.Frame(self.inspector_tabs, style="Studio.Pane.TFrame")
        breakpoints_page = ttk.Frame(self.inspector_tabs, style="Studio.Pane.TFrame")
        self.inspector_tabs.add(self.variables_page, text="Variables")
        self.inspector_tabs.add(stack_page, text="Call stack")
        self.inspector_tabs.add(breakpoints_page, text="Breakpoints")
        self.variables_view = ttk.Treeview(self.variables_page, columns=("value",), show="tree headings", selectmode="browse")
        self.variables_view.heading("#0", text="Name")
        self.variables_view.heading("value", text="Value")
        self.variables_view.column("#0", width=105, stretch=False)
        self.variables_view.column("value", width=150, stretch=True)
        self.variables_view.pack(fill="both", expand=True, padx=5, pady=5)
        self.stack_view = tk.Listbox(stack_page, font=(mono_family, 9), relief="flat",
                                     borderwidth=0, activestyle="none", highlightthickness=0)
        self.stack_view.pack(fill="both", expand=True, padx=5, pady=5)
        self.breakpoints_view = ttk.Treeview(breakpoints_page, columns=("line", "file"),
                                             show="headings", selectmode="browse")
        self.breakpoints_view.heading("line", text="Line")
        self.breakpoints_view.heading("file", text="Source")
        self.breakpoints_view.column("line", width=50, stretch=False, anchor="center")
        self.breakpoints_view.column("file", width=160, stretch=True)
        self.breakpoints_view.pack(fill="both", expand=True, padx=5, pady=5)
        self.breakpoints_view.bind("<Double-1>", self._open_breakpoint_selection)
        self._update_breakpoints_view()

    def _queue_workspace_layout(self, event: tk.Event | None = None) -> None:
        """Debounce responsive pane sizing while a window is being resized."""
        if event is not None and getattr(event, "widget", None) is not self:
            return
        if self._workspace_layout_job is not None:
            try:
                self.after_cancel(self._workspace_layout_job)
            except tk.TclError:
                pass
        self._workspace_layout_job = self.after(90, self._apply_workspace_layout)

    def _apply_workspace_layout(self) -> None:
        """Rebalance side panes before the editor becomes cramped."""
        self._workspace_layout_job = None
        if not hasattr(self, "workspace_layout"):
            return
        width = self.workspace_layout.winfo_width()
        height = self.workspace_layout.winfo_height()
        if width < 240 or height < 200:
            return

        mode = studio_layout_for_viewport(width, height)
        compact = mode == "compact"
        if mode == self._workspace_layout_mode:
            return
        self._workspace_layout_mode = mode

        if mode == "compact":
            project_width, inspector_width = 190, 190
        elif mode == "balanced":
            project_width, inspector_width = 238, 240
        elif mode == "ultra":
            project_width, inspector_width = 340, 360
        else:
            project_width, inspector_width = 276, 300

        project_width = min(project_width, max(150, int(width * 0.28)))
        inspector_width = min(inspector_width, max(160, int(width * 0.30)))
        try:
            self.workspace_layout.sashpos(0, project_width)
            self.workspace_layout.sashpos(
                1,
                max(project_width + 360, width - inspector_width),
            )
            if hasattr(self, "center_panes"):
                output_height = 118 if compact else 160 if mode == "balanced" else 190 if mode == "wide" else 230
                self.center_panes.sashpos(0, max(220, height - output_height))
        except tk.TclError:
            pass

        for button in getattr(self, "_compact_toolbar_controls", ()):
            try:
                if compact and button.winfo_manager():
                    button.pack_forget()
                elif not compact and not button.winfo_manager():
                    button.pack(side="left", padx=4, before=self.run_button)
            except tk.TclError:
                continue

    def _focus_project_tree(self) -> None:
        self.project_tree.focus_set()


    def _build_statusbar(self) -> None:
        """Expose editor and language status in a quiet bottom strip."""
        self.status = tk.StringVar(value="Ready  ·  Reaper Studio")
        self.cursor_status = tk.StringVar(value="Ln 1, Col 1")
        bar = ttk.Frame(self, style="Studio.Status.TFrame", padding=(11, 5))
        bar.pack(fill="x")
        ttk.Label(bar, textvariable=self.status, style="Studio.Status.TLabel", anchor="w").pack(side="left", fill="x", expand=True)
        ttk.Label(bar, text="RPR  ·  UTF-8  ·  LF", style="Studio.Status.TLabel").pack(side="left", padx=12)
        ttk.Label(bar, textvariable=self.cursor_status, style="Studio.Status.TLabel", anchor="e").pack(side="right")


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
            "<F5>": self.run_source, "<Shift-F5>": self.check_source,
            "<Control-Shift-a>": self.inspect_ast,
            "<F9>": self.toggle_breakpoint,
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
        self._studio_palette = apply_studio_surface(self, self._theme_name)
        self._configure_styles()
        self._apply_editor_visuals()
        rpr_editor = getattr(self, "_rpr_file_editor_window", None)
        if self._widget_exists(rpr_editor):
            rpr_editor.apply_host_theme()
        if hasattr(self, "run_button"):
            self.run_button.set_palette(self._studio_palette)

    def _apply_editor_visuals(self) -> None:
        """Apply crisp opaque editor surfaces and syntax roles for the active skin."""
        p = self._studio_palette
        editor_bg, editor_fg = p.get("editor_bg", p["surface"]), p.get("editor_fg", p["fg"])
        gutter_bg, border, focus = p.get("editor_gutter", p["elevated"]), p["border"], p.get("focus", p["brand"])
        selection, selection_fg = p["selection"], p["selection_fg"]
        self.editor.configure(background=editor_bg, foreground=editor_fg, insertbackground=focus,
                              selectbackground=selection, selectforeground=selection_fg,
                              highlightbackground=border, highlightcolor=focus, highlightthickness=1, borderwidth=0)
        self.line_numbers.configure(background=gutter_bg, highlightbackground=border,
                                    highlightcolor=focus, highlightthickness=0)
        self.editor.tag_configure("debug-line", background=selection)
        syntax = syntax_palette_for(getattr(self, "_theme_name", "dark"))
        for token, color in syntax.items():
            self.editor.tag_configure(token, foreground=color)
        # Compatibility tag for non-Reaper documents shown in the same editor.
        self.editor.tag_configure("keyword", foreground=syntax["declaration"], font=("Cascadia Code", 10, "bold"))
        self.editor.tag_configure("comment", foreground=syntax["comment"], font=("Cascadia Code", 10, "italic"))
        self.editor.tag_configure("reserved", foreground=syntax["reserved"], font=("Cascadia Code", 10, "italic"))
        self.editor.tag_configure("declaration", foreground=syntax["declaration"], font=("Cascadia Code", 10, "bold"))
        self.editor.tag_configure("control", foreground=syntax["control"], font=("Cascadia Code", 10, "bold"))
        self.editor.tag_configure("pipeline", foreground=syntax["pipeline"], font=("Cascadia Code", 10, "bold"))
        self.editor.tag_configure("invalid", foreground=syntax["invalid"], underline=True)
        self.editor.tag_configure("reference", background=selection, foreground=selection_fg)
        if hasattr(self, "output"):
            self.output.configure(background=editor_bg, foreground=editor_fg, insertbackground=focus)
        self._redraw_line_numbers()

    def toggle_ui_theme(self) -> None:
        self._hide_completion_popup()
        self._theme_name = toggle_theme(self, "reaper-studio")
        self._theme_mode.set(self._theme_name)
        self._studio_palette = studio_palette_for(self._theme_name, self._dak_palette)
        self._configure_styles()
        self._apply_editor_visuals()
        rpr_editor = getattr(self, "_rpr_file_editor_window", None)
        if self._widget_exists(rpr_editor):
            rpr_editor.apply_host_theme()
        if hasattr(self, "run_button"):
            self.run_button.set_palette(self._studio_palette)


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

    def _on_editor_key(self, event: tk.Event | None = None) -> None:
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
                    font=("Cascadia Code", 9), highlightthickness=0,
                )
                self._completion_list.pack(side="left", fill="both", expand=True, padx=4, pady=4)
                detail = tk.Frame(
                    self._completion_frame, background=self._studio_palette["elevated"], width=175
                )
                detail.pack(side="left", fill="y", padx=(0, 4), pady=4)
                detail.pack_propagate(False)
                tk.Label(
                    detail, text="RPR COMPLETION", anchor="w",
                    background=self._studio_palette["elevated"],
                    foreground=self._studio_palette["muted"],
                    font=("Segoe UI", 8, "bold"),
                ).pack(fill="x", padx=9, pady=(9, 5))
                self._completion_name = tk.StringVar(value="Select a symbol")
                tk.Label(
                    detail, textvariable=self._completion_name, anchor="w",
                    background=self._studio_palette["elevated"],
                    foreground=self._studio_palette["fg"],
                    font=("Cascadia Code", 10, "bold"), wraplength=150, justify="left",
                ).pack(fill="x", padx=9, pady=4)
                self._completion_kind = tk.StringVar(value="Language vocabulary")
                tk.Label(
                    detail, textvariable=self._completion_kind, anchor="w",
                    background=self._studio_palette["elevated"],
                    foreground=self._studio_palette["muted"], font=("Segoe UI", 8),
                ).pack(fill="x", padx=9, pady=(2, 9))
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
        return self.save_file() if answer else True

    def new_file(self) -> None:
        if not self._confirm_discard():
            return
        self.current_file = None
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
        self._sync_language_document()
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
        self.show_ide()
        self.status.set("Kaskad Workbench · Reaper canonical frontend · research scope")
        self._append_output(
            "KASKAD WORKSPACE OPENED\n"
            f"Root: {root}\n"
            f"Research policy: {contract}\n"
            "Formal proof, computational evidence and counterexamples remain separate. "
            "Reaper owns the executable mathematical semantics; Pytyliki supplies independent native checks."
        )

    def open_project_atlas(self) -> None:
        """Generate and open a source-backed map for the active Reaper project."""
        if self._dirty and not self.save_file():
            return

        target: Path | None = None
        if self.project_root is not None:
            project_manifest = self.project_root / "reaper.project.json"
            if project_manifest.is_file():
                target = self.project_root
        if target is None and self.current_file is not None:
            target = self.current_file
        if target is None:
            selected = filedialog.askopenfilename(
                parent=self,
                title="Выберите Reaper project manifest или .rpr source",
                filetypes=[
                    ("Reaper project/source", "reaper.project.json *.rpr"),
                    ("Project manifest", "reaper.project.json"),
                    ("Reaper source", "*.rpr"),
                    ("All files", "*.*"),
                ],
            )
            if not selected:
                return
            target = Path(selected)

        try:
            from reaper.project_atlas import write_project_atlas

            atlas_path, report = write_project_atlas(target)
        except (ImportError, OSError, UnicodeError, ValueError, RuntimeError) as error:
            messagebox.showerror(
                "Project Atlas",
                f"Не удалось построить карту проекта:\n{error}",
                parent=self,
            )
            self.status.set("Project Atlas: generation failed")
            return

        try:
            opened = webbrowser.open(atlas_path.as_uri(), new=2)
        except Exception:
            opened = False
        if not opened:
            messagebox.showinfo(
                "Project Atlas",
                f"HTML-отчёт сохранён локально:\n{atlas_path}",
                parent=self,
            )
        if report.get("ok"):
            self.status.set(
                f"Project Atlas готов · {report.get('module_count', 0)} модулей · {atlas_path.name}"
            )
        else:
            self.status.set(
                f"Project Atlas построен · обнаружены проблемы статической проверки · {atlas_path.name}"
            )

    def open_folder(self) -> None:
        folder = filedialog.askdirectory(parent=self, title="Открыть папку проекта")
        if not folder:
            return
        self.project_root = Path(folder)
        self._populate_project_tree()
        self.status.set(f"Проект: {self.project_root}")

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
            self.project_hint.pack(anchor="w", padx=12, pady=(0, 12))
            return
        self.project_hint.pack_forget()
        root_id = self.project_tree.insert("", "end", text=self.project_root.name,
                                           values=(str(self.project_root),), open=True)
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
        self.show_ide()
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
        self.show_ide()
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
                try:
                    from reaper.runtime_repair import repair_runtime_source

                    repair = repair_runtime_source(source, filename, error)
                except Exception as repair_error:
                    self._run_queue.put(("error", f"{error}\nАвтоисправление остановлено: {type(repair_error).__name__}: {repair_error}"))
                    return

                if repair.verified and repair.repaired_source is not None:
                    self._run_queue.put(("runtime-repair", {
                        "original_source": source,
                        "repaired_source": repair.repaired_source,
                        "steps": repair.steps,
                        "output": repair.output,
                        "reason": repair.reason,
                    }))
                elif repair.suggested_source is not None:
                    self._run_queue.put(("runtime-repair-suggestion", {
                        "suggested_source": repair.suggested_source,
                        "steps": repair.steps,
                        "reason": repair.reason,
                        "error": str(error),
                    }))
                else:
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
                elif kind == "runtime-repair":
                    details = payload if isinstance(payload, dict) else {}
                    original_source = details.get("original_source", "")
                    repaired_source = details.get("repaired_source", "")
                    steps = details.get("steps", ())
                    self._running = False
                    self.clear_output()
                    if self._source() == original_source and isinstance(repaired_source, str):
                        self.editor.delete("1.0", "end")
                        self.editor.insert("1.0", repaired_source)
                        self.editor.edit_modified(False)
                        self._dirty = True
                        self._refresh_title()
                        self._schedule_highlight()
                        self._sync_language_document()
                        self._append_output("RUNTIME-TO-CODE: исправление применено.")
                        self._append_output("Проверка: полный кандидат успешно выполнен в изолированном runtime.")
                        for step in steps:
                            self._append_output(f"  {getattr(step, 'title', 'Исправление')}")
                        for line in details.get("output", ()):
                            self._append_output(str(line))
                        self.status.set("Ошибка исправлена · код проверен")
                    else:
                        self._append_output("RUNTIME-TO-CODE: исходник изменился во время проверки; кандидат не применён.")
                        self._append_output(str(repaired_source))
                        for line in details.get("output", ()):
                            self._append_output(str(line))
                        self.status.set("Исправление проверено, но не применено: исходник изменён")
                elif kind == "runtime-repair-suggestion":
                    details = payload if isinstance(payload, dict) else {}
                    self._running = False
                    self._append_output("RUNTIME-TO-CODE: найден кандидат, но автоматическая проверка не завершена.")
                    self._append_output(f"Причина: {details.get('reason', 'нет данных')}")
                    self._append_output(f"Исходная ошибка: {details.get('error', '')}")
                    for step in details.get("steps", ()):
                        self._append_output(f"  {getattr(step, 'title', 'Предлагаемое исправление')}")
                    suggested = details.get("suggested_source")
                    if isinstance(suggested, str):
                        self._append_output("--- Кандидат (не применён) ---")
                        for line in suggested.splitlines():
                            self._append_output(line)
                    self.status.set("Есть предложение исправления · требуется проверка")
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
        syntax = syntax_palette_for(getattr(self, "_theme_name", "dark"))
        for tag in (*syntax.keys(), "keyword"):
            self.editor.tag_remove(tag, "1.0", "end")
        source = self._source()
        filename = str(self.current_file) if self.current_file else "untitled.rpr"
        for span in highlight_spans(source, filename=filename):
            role = span.role or span.kind
            if role not in syntax and role != "keyword":
                role = "identifier"
            self.editor.tag_add(
                role,
                f"1.0+{span.start}c",
                f"1.0+{span.end}c",
            )
        self._redraw_line_numbers()

    def _redraw_line_numbers(self, _event: tk.Event | None = None) -> None:
        if not hasattr(self, "line_numbers"):
            return
        p = getattr(self, "_studio_palette", self._dak_palette)
        line_number_color, active_color = p.get("muted", "#64748B"), p.get("brand", "#175FE8")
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
                                              fill=fill, font=("Cascadia Code", 9))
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

        self._hide_completion_popup()
        self._motion.cancel()

        if self._widget_exists(rpr_editor):
            rpr_editor.close_window(confirmed=True)

        joystick = getattr(self, "_joystick_studio", None)
        if self._widget_exists(joystick):
            joystick.close()

        retro = getattr(self, "_retro_studio", None)
        if self._widget_exists(retro):
            retro._close()

        if polyglot is not None and self._widget_exists(getattr(polyglot, "container", None)):
            polyglot.close_for_host_shutdown(confirmed=True)

        portfolio = getattr(self, "_portfolio_workspace", None)
        if portfolio is not None:
            portfolio.close()

        imageforge = getattr(self, "_imageforge_studio", None)
        if imageforge is not None:
            imageforge.close_for_host_shutdown()

        workbench = getattr(self, "_native_workbench", None)
        if workbench is not None:
            workbench.close()

        self.language_service.shutdown()
        self.destroy()


def main() -> int:
    ReaperStudio().mainloop()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
