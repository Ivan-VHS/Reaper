"""Native, source-driven workbench for Reaper Studio.

This module adds a Tk workbench around the existing editor and canonical Reaper
frontend. It deliberately does not introduce a second parser, a web runtime, or
simulated network/build services.
"""
from __future__ import annotations

import hashlib
import html
import json
from pathlib import Path
import zipfile
from typing import Any, Iterable

from .errors import ReaperError
from .formatter import format_document
from .ide_support import SOURCE_EXTENSIONS, iter_project_entries, normalize_diagnostics
from .parser import Node, parse

MAX_INSPECT_BYTES = 262_144
MAX_AST_NODES = 4_000
MAX_AST_DEPTH = 40
MAX_ARCHIVE_BYTES = 32 * 1024 * 1024
MAX_ARCHIVE_FILES = 2_000


def _export_stem(filename: str) -> str:
    candidate = Path(filename).stem
    return candidate if candidate and not candidate.startswith("<") else "Untitled"


def _short_value(value: Any, limit: int = 96) -> str:
    if value is None:
        return ""
    if isinstance(value, (str, int, float, bool)):
        rendered = str(value)
    else:
        rendered = repr(value)
    return rendered if len(rendered) <= limit else rendered[: limit - 1] + "…"


def _safe_json_value(value: Any, *, depth: int = 0) -> Any:
    """Project metadata into bounded JSON values without serializing host objects."""
    if depth > 8:
        return "<depth-limit>"
    if value is None or isinstance(value, (str, int, float, bool)):
        return value
    if isinstance(value, (list, tuple)):
        return [_safe_json_value(item, depth=depth + 1) for item in value[:256]]
    if isinstance(value, dict):
        return {
            str(key): _safe_json_value(item, depth=depth + 1)
            for key, item in list(value.items())[:256]
        }
    return _short_value(value, 240)


def serialize_ast(root: Node, *, max_nodes: int = MAX_AST_NODES,
                  max_depth: int = MAX_AST_DEPTH) -> dict[str, Any]:
    """Return a bounded, read-only JSON projection of the canonical Reaper AST."""
    if max_nodes < 1 or max_depth < 0:
        raise ValueError("AST limits must be positive nodes and non-negative depth")
    budget = [max_nodes]

    def visit(node: Node, depth: int) -> dict[str, Any]:
        budget[0] -= 1
        token = getattr(node, "token", None)
        span = getattr(node, "span", None)
        record: dict[str, Any] = {
            "kind": str(getattr(node, "kind", type(node).__name__)),
            "value": _safe_json_value(getattr(node, "value", None)),
            "location": {
                "line": getattr(span, "line", getattr(token, "line", None)),
                "column": getattr(span, "column", getattr(token, "column", None)),
                "end_line": getattr(span, "end_line", None),
                "end_column": getattr(span, "end_column", None),
                "start": getattr(span, "start", None),
                "end": getattr(span, "end", None),
            },
            "metadata": _safe_json_value(getattr(node, "metadata", None) or {}),
            "children": [],
        }
        children = getattr(node, "children", None) or []
        if depth >= max_depth and children:
            record["truncated"] = "depth-limit"
        else:
            for child in children:
                if budget[0] <= 0:
                    record["children"].append({"kind": "truncated", "reason": "node-limit"})
                    break
                if isinstance(child, Node):
                    record["children"].append(visit(child, depth + 1))
                else:
                    record["children"].append({
                        "kind": "non-node",
                        "value": _safe_json_value(child),
                        "children": [],
                    })
        return record

    return visit(root, 0)


def _pipeline_nodes(node: Node) -> Iterable[Node]:
    """Yield actual AST pipeline operators without inventing execution edges."""
    if node.kind == "binary" and node.value == "::":
        yield node
    for child in node.children or []:
        if isinstance(child, Node):
            yield from _pipeline_nodes(child)


def source_flow_rows(root: Node) -> tuple[dict[str, Any], ...]:
    """Describe top-level statements and explicit :: pipeline sites in source order."""
    rows: list[dict[str, Any]] = []
    for index, node in enumerate(root.children or [], start=1):
        span = getattr(node, "span", None)
        token = getattr(node, "token", None)
        pipeline_sites = tuple(_pipeline_nodes(node))
        rows.append({
            "index": index,
            "kind": str(node.kind),
            "value": _short_value(node.value),
            "line": getattr(span, "line", getattr(token, "line", 1)),
            "pipelines": len(pipeline_sites),
            "pipeline_lines": tuple(
                getattr(getattr(item, "span", None), "line",
                        getattr(getattr(item, "token", None), "line", 1))
                for item in pipeline_sites
            ),
            "node": node,
        })
    return tuple(rows)


def inspect_source(source: str, filename: str = "<memory>") -> dict[str, Any]:
    """Parse and type-check using the same frontend used by the CLI and IDE."""
    encoded_size = len(source.encode("utf-8"))
    if encoded_size > MAX_INSPECT_BYTES:
        return {
            "tree": None, "diagnostics": (), "error":
                f"AST inspection is limited to {MAX_INSPECT_BYTES} UTF-8 bytes",
            "source_bytes": encoded_size, "node_count": 0,
        }
    try:
        tree = parse(source, filename)
        from .typecheck import TypeChecker

        checked = TypeChecker(filename).check(tree)
    except ReaperError as error:
        return {
            "tree": None, "diagnostics": (), "error": str(error),
            "source_bytes": encoded_size, "node_count": 0,
        }

    diagnostics = normalize_diagnostics(filename, checked.diagnostics)
    count = sum(1 for _ in _walk_nodes(tree))
    return {
        "tree": tree, "diagnostics": diagnostics, "error": None,
        "source_bytes": encoded_size, "node_count": count,
    }


def _walk_nodes(root: Node) -> Iterable[Node]:
    stack = [root]
    visited = 0
    while stack and visited < MAX_AST_NODES:
        node = stack.pop()
        if not isinstance(node, Node):
            continue
        visited += 1
        yield node
        children = node.children or []
        stack.extend(child for child in reversed(children) if isinstance(child, Node))


def source_html_document(source: str, filename: str) -> str:
    """Create an honest standalone source viewer, not an executable app bundle."""
    safe_name = html.escape(filename, quote=True)
    safe_source = html.escape(source, quote=False)
    return (
        "<!doctype html>\n<html lang=\"en\">\n<head>\n"
        "<meta charset=\"utf-8\">\n<meta name=\"viewport\" "
        "content=\"width=device-width, initial-scale=1\">\n"
        f"<title>Reaper source — {safe_name}</title>\n"
        "<style>body{margin:0;padding:2rem;background:#101820;color:#e8eef2;"
        "font:14px/1.6 system-ui,sans-serif}h1{font-size:1rem;font-weight:600}"
        "pre{overflow:auto;padding:1rem;border:1px solid #3b5361;border-radius:8px;"
        "background:#08121a;color:#d8e7ef}code{font:13px/1.6 ui-monospace,monospace}"
        "</style>\n</head>\n<body>\n"
        f"<h1>{safe_name}</h1>\n<pre><code>{safe_source}</code></pre>\n"
        "</body>\n</html>\n"
    )


def write_source_archive(project_root: Path | None, active_file: Path | None,
                         active_source: str, destination: Path) -> dict[str, Any]:
    """Write a bounded source-only ZIP, overlaying the active unsaved editor buffer."""
    if active_file is None and project_root is None:
        raise ValueError("open a source file or project before creating a source bundle")
    root = Path(project_root) if project_root is not None else Path(active_file).parent
    if active_file is not None and Path(active_file).is_symlink():
        raise ValueError("active source file is a symlink and cannot enter a source archive")
    if root.is_symlink() or not root.is_dir():
        raise ValueError("project root must be an existing non-symlink directory")
    current = Path(active_file).resolve() if active_file is not None else None
    files: dict[str, bytes] = {}
    total_bytes = 0
    included_current = False

    def add_file(path: Path, relative: str, data: bytes) -> None:
        nonlocal total_bytes
        if relative.startswith("/") or ".." in Path(relative).parts:
            raise ValueError("source archive path escapes the project root")
        if relative in files:
            files[relative] = data
            return
        if len(files) >= MAX_ARCHIVE_FILES:
            raise ValueError(f"source archive exceeds {MAX_ARCHIVE_FILES} files")
        total_bytes += len(data)
        if total_bytes > MAX_ARCHIVE_BYTES:
            raise ValueError(f"source archive exceeds {MAX_ARCHIVE_BYTES} bytes")
        files[relative] = data

    for entry in iter_project_entries(root, max_depth=8, max_entries=MAX_ARCHIVE_FILES):
        if entry.is_directory or entry.path.is_symlink():
            continue
        path = entry.path
        if path.suffix.lower() not in SOURCE_EXTENSIONS:
            continue
        resolved = path.resolve()
        relative = path.relative_to(root).as_posix()
        if current is not None and resolved == current:
            data = active_source.encode("utf-8")
            included_current = True
        else:
            if path.stat().st_size > MAX_ARCHIVE_BYTES:
                raise ValueError(f"source file is too large to package: {relative}")
            data = path.read_bytes()
        add_file(path, relative, data)

    if active_file is not None and current is not None and not included_current:
        try:
            relative = Path(active_file).resolve().relative_to(root.resolve()).as_posix()
        except ValueError:
            relative = f"external/{Path(active_file).name}"
        add_file(Path(active_file), relative, active_source.encode("utf-8"))

    manifest = {
        "format": "reaper-studio-source-bundle/v1",
        "kind": "source-only",
        "files": [
            {"path": name, "size": len(data), "sha256": hashlib.sha256(data).hexdigest()}
            for name, data in sorted(files.items())
        ],
        "notes": [
            "This archive contains source files only.",
            "It is not a compiled executable or a claim of native AOT support.",
        ],
    }
    destination = Path(destination)
    with zipfile.ZipFile(destination, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for name, data in sorted(files.items()):
            archive.writestr(name, data)
        archive.writestr("reaper-studio-manifest.json",
                         json.dumps(manifest, ensure_ascii=False, indent=2) + "\n")
    return {"path": destination, "file_count": len(files), "source_bytes": total_bytes}


class NativeStudioWorkbench:
    """Native Tk workbench linked to the live ReaperStudio source editor."""

    def __init__(self, app: Any, parent: Any) -> None:
        import tkinter as tk
        from tkinter import filedialog, messagebox, ttk
        from tkinter.scrolledtext import ScrolledText

        self.tk = tk
        self.ttk = ttk
        self.filedialog = filedialog
        self.messagebox = messagebox
        self.ScrolledText = ScrolledText
        self.app = app
        self.window = tk.Toplevel(app)
        from reaper.ui_theme import apply_studio_surface, fit_studio_window
        apply_studio_surface(self.window)
        self.window.title("Reaper Studio — Native Workbench")
        fit_studio_window(self.window, preferred_width=1440, preferred_height=900,
                          min_width=960, min_height=600, aspect_ratio=16 / 9)
        self._tree_nodes: dict[str, Node] = {}
        self._flow_nodes: dict[str, Node] = {}
        self._analysis: dict[str, Any] = {}
        self._last_analysis_error: str | None = None
        self._refresh_job: str | None = None
        self._events: list[str] = []
        self._terminal_lines: list[str] = []
        self._palette_actions = [
            ("Binding · make", "make value := 1\n"),
            ("Function · craft", "craft transform(value) {\n    yield value\n}\n"),
            ("Output · emit", "emit value\n"),
            ("Pipeline · ::", "make values := [1, 2, 3]\nemit values :: map(transform)\n"),
        ]
        self._build()
        self.refresh()
        try:
            self._editor_bind_id = app.editor.bind("<KeyRelease>", self._schedule_refresh, add="+")
        except Exception:
            self._editor_bind_id = None
    def _build(self) -> None:
        ttk = self.ttk
        root = ttk.Frame(self.window, padding=12)
        root.pack(fill="both", expand=True)

        header = ttk.Frame(root, style="StudioHeader.TFrame", padding=(14, 10))
        header.pack(fill="x", pady=(0, 8))
        identity = ttk.Frame(header, style="StudioHeader.TFrame")
        identity.pack(side="left", fill="x", expand=True)
        ttk.Label(identity, text="REAPER STUDIO", style="StudioBrand.TLabel").pack(anchor="w")
        ttk.Label(identity, text="NATIVE WORKBENCH  /  AST · FLOW · QUALITY", style="StudioMeta.TLabel").pack(anchor="w")
        source_name = Path(self.app._source_name()).name
        ttk.Label(header, text=f"{source_name}  ·  .RPR", style="FileContext.TLabel").pack(side="right")

        toolbar = ttk.Frame(root, style="Toolbar.TFrame", padding=(8, 7))
        toolbar.pack(fill="x", pady=(0, 8))
        for label, command, style_name in (
            ("Синхр. AST", self.refresh, "Toolbar.TButton"),
            ("UI Builder", self.open_ui_builder, "Toolbar.TButton"),
            ("Проверить", self.check_source, "Toolbar.TButton"),
            ("Формат", self.format_source, "Toolbar.TButton"),
            ("Сохранить", self.save_source, "Toolbar.TButton"),
            ("▶ Запустить", self.run_source, "Primary.TButton"),
            ("Отладка", self.debug_source, "Toolbar.TButton"),
            ("Пакет исходников", self.build_source_bundle, "Toolbar.TButton"),
        ):
            ttk.Button(toolbar, text=label, command=command, style=style_name).pack(
                side="left", padx=(0, 5)
            )
        ttk.Separator(root, orient="horizontal").pack(fill="x", pady=(0, 7))

        vertical = ttk.Panedwindow(root, orient="vertical")
        vertical.pack(fill="both", expand=True)
        horizontal = ttk.Panedwindow(vertical, orient="horizontal")
        vertical.add(horizontal, weight=5)

        left = ttk.Frame(horizontal, width=235)
        center = ttk.Frame(horizontal)
        right = ttk.Frame(horizontal, width=300)
        horizontal.add(left, weight=1)
        horizontal.add(center, weight=4)
        horizontal.add(right, weight=1)

        ttk.Label(left, text="COMMAND DECK", style="PaneTitle.TLabel").pack(anchor="w", pady=(0, 5))
        self.left_tabs = ttk.Notebook(left)
        self.left_tabs.pack(fill="both", expand=True)
        actions_page = ttk.Frame(self.left_tabs, padding=5)
        project_page = ttk.Frame(self.left_tabs, padding=5)
        theme_page = ttk.Frame(self.left_tabs, padding=5)
        self.left_tabs.add(actions_page, text="Действия")
        self.left_tabs.add(project_page, text="Проект")
        self.left_tabs.add(theme_page, text="Темы")

        self.action_list = self.tk.Listbox(actions_page, height=12, activestyle="underline",
                                           exportselection=False)
        self.action_list.pack(fill="both", expand=True)
        for label, _snippet in self._palette_actions:
            self.action_list.insert("end", label)
        self.action_list.bind("<Double-Button-1>", self._insert_selected_template)
        self.ttk.Button(actions_page, text="Вставить шаблон", command=self._insert_selected_template).pack(
            fill="x", pady=(6, 0)
        )
        for label, command in (
            ("Обновить структуру", self.refresh),
            ("Проверка качества", self.check_source),
            ("Экспорт AST JSON", self.export_ast_json),
        ):
            self.ttk.Button(actions_page, text=label, command=command).pack(fill="x", pady=(6, 0))

        self.project_tree = ttk.Treeview(project_page, show="tree", selectmode="browse")
        self.project_tree.pack(fill="both", expand=True)
        self.project_tree.bind("<Double-1>", self._open_project_selection)

        self.theme_tree = ttk.Treeview(theme_page, columns=("value", "contrast"), show="tree headings")
        self.theme_tree.heading("#0", text="Токен")
        self.theme_tree.heading("value", text="Значение")
        self.theme_tree.heading("contrast", text="Контраст")
        self.theme_tree.column("#0", width=125, stretch=True)
        self.theme_tree.column("value", width=85, stretch=False)
        self.theme_tree.column("contrast", width=65, stretch=False)
        self.theme_tree.pack(fill="both", expand=True)

        self.main_tabs = ttk.Notebook(center)
        self.main_tabs.pack(fill="both", expand=True)
        ast_page = ttk.Frame(self.main_tabs, padding=5)
        flow_page = ttk.Frame(self.main_tabs, padding=5)
        quality_page = ttk.Frame(self.main_tabs, padding=5)
        export_page = ttk.Frame(self.main_tabs, padding=10)
        self.main_tabs.add(ast_page, text="AST / Structure")
        self.main_tabs.add(flow_page, text="Program Flow")
        self.main_tabs.add(quality_page, text="Quality Forge")
        self.main_tabs.add(export_page, text="Export")

        ttk.Label(ast_page, text="Каноническое дерево Reaper AST · read-only").pack(anchor="w", pady=(0, 5))
        self.ast_tree = ttk.Treeview(ast_page, columns=("line", "value"), show="tree headings")
        self.ast_tree.heading("#0", text="Узел")
        self.ast_tree.heading("line", text="Строка")
        self.ast_tree.heading("value", text="Значение")
        self.ast_tree.column("#0", width=230, stretch=True)
        self.ast_tree.column("line", width=60, anchor="center", stretch=False)
        self.ast_tree.column("value", width=260, stretch=True)
        self.ast_tree.pack(fill="both", expand=True)
        self.ast_tree.bind("<<TreeviewSelect>>", self._select_ast_node)
        self.ast_tree.bind("<Double-1>", self._jump_selected_node)

        ttk.Label(flow_page, text="Порядок верхнеуровневых выражений и реальные операторы ::").pack(
            anchor="w", pady=(0, 5)
        )
        self.flow_tree = ttk.Treeview(flow_page, columns=("line", "kind", "pipelines", "value"),
                                      show="headings")
        for column, heading, width in (
            ("line", "Строка", 65), ("kind", "Узел", 130),
            ("pipelines", "Операторы ::", 90), ("value", "Значение", 360),
        ):
            self.flow_tree.heading(column, text=heading)
            self.flow_tree.column(column, width=width, anchor="w", stretch=column == "value")
        self.flow_tree.pack(fill="both", expand=True)
        self.flow_tree.bind("<Double-1>", self._jump_flow_selection)

        quality_header = ttk.Frame(quality_page)
        quality_header.pack(fill="x", pady=(0, 6))
        self.quality_summary = tk.StringVar(value="Ожидание проверки")
        ttk.Label(quality_header, textvariable=self.quality_summary).pack(side="left", fill="x", expand=True)
        ttk.Button(quality_header, text="Запустить аудит", command=self.check_source).pack(side="right")
        self.quality_tree = ttk.Treeview(
            quality_page, columns=("severity", "code", "line", "message"), show="headings"
        )
        for column, heading, width in (
            ("severity", "Уровень", 90), ("code", "Код", 120),
            ("line", "Строка", 65), ("message", "Диагностика / проверка", 500),
        ):
            self.quality_tree.heading(column, text=heading)
            self.quality_tree.column(column, width=width, stretch=column == "message")
        self.quality_tree.pack(fill="both", expand=True)

        export_buttons = (
            ("Исходник .rpr", self.export_source),
            ("AST / UI Schema JSON", self.export_ast_json),
            ("Standalone HTML · source viewer", self.export_html_viewer),
            ("ZIP проекта · только исходники", self.build_source_bundle),
        )
        for label, command in export_buttons:
            ttk.Button(export_page, text=label, command=command).pack(anchor="w", fill="x", pady=5)
        ttk.Label(
            export_page,
            text=("HTML экспортирует безопасную страницу просмотра исходника, а не исполняемое приложение. "
                  "ZIP содержит только исходные файлы и manifest; это не компилированный бинарный релиз."),
            wraplength=650,
        ).pack(anchor="w", pady=(12, 0))

        ttk.Label(right, text="REAPER INSPECTOR", style="PaneTitle.TLabel").pack(anchor="w", pady=(0, 5))
        self.inspector = self.ScrolledText(right, wrap="word", height=24, width=36, state="disabled")
        self.inspector.pack(fill="both", expand=True)

        dock = ttk.Notebook(vertical)
        vertical.add(dock, weight=2)
        terminal_page = ttk.Frame(dock, padding=5)
        problems_page = ttk.Frame(dock, padding=5)
        events_page = ttk.Frame(dock, padding=5)
        workspace_page = ttk.Frame(dock, padding=5)
        dock.add(terminal_page, text="Терминал")
        dock.add(problems_page, text="Проблемы")
        dock.add(events_page, text="События")
        dock.add(workspace_page, text="Workspace")

        self.terminal = self.ScrolledText(terminal_page, height=7, wrap="word", state="disabled")
        self.terminal.pack(fill="both", expand=True)
        self.problems_tree = ttk.Treeview(
            problems_page, columns=("severity", "code", "line", "message"), show="headings"
        )
        for column, heading, width in (
            ("severity", "Уровень", 90), ("code", "Код", 120),
            ("line", "Строка", 65), ("message", "Проблема", 500),
        ):
            self.problems_tree.heading(column, text=heading)
            self.problems_tree.column(column, width=width, stretch=column == "message")
        self.problems_tree.pack(fill="both", expand=True)
        self.events_view = self.ScrolledText(events_page, height=7, wrap="word", state="disabled")
        self.events_view.pack(fill="both", expand=True)
        self.workspace_view = self.ScrolledText(workspace_page, height=7, wrap="word", state="disabled")
        self.workspace_view.pack(fill="both", expand=True)

        self.status_var = tk.StringVar(value="Готово")
        ttk.Label(root, textvariable=self.status_var, anchor="w").pack(fill="x", pady=(6, 0))

    def open_ui_builder(self) -> None:
        """Switch to the native UI Builder page in the same Reaper Studio window."""
        try:
            self.app.show_native_ui_builder()
        except (AttributeError, self.tk.TclError, OSError, ValueError) as error:
            self.messagebox.showerror("Reaper Studio UI Builder", str(error), parent=self.window)

    def _source(self) -> tuple[str, str]:
        return self.app._source(), self.app._source_name()

    def _write_text(self, widget: Any, value: str) -> None:
        widget.configure(state="normal")
        widget.delete("1.0", "end")
        widget.insert("1.0", value)
        widget.configure(state="disabled")

    def _append_terminal(self, message: str) -> None:
        self._terminal_lines.append(str(message))
        self._terminal_lines = self._terminal_lines[-500:]
        self._write_text(self.terminal, "\n".join(self._terminal_lines))
        self.terminal.see("end")
        try:
            self.app._append_output(str(message))
        except Exception:
            pass

    def _event(self, message: str) -> None:
        from datetime import datetime
        self._events.insert(0, f"{datetime.now().astimezone().strftime('%H:%M:%S')} — {message}")
        del self._events[300:]
        self._write_text(self.events_view, "\n".join(self._events))

    def _schedule_refresh(self, _event: Any = None) -> None:
        try:
            if self._refresh_job is not None:
                self.window.after_cancel(self._refresh_job)
            self._refresh_job = self.window.after(350, lambda: self.refresh(log_event=False))
        except self.tk.TclError:
            self._refresh_job = None

    def refresh(self, *, log_event: bool = True) -> None:
        try:
            source, filename = self._source()
            self._analysis = inspect_source(source, filename)
            self._render_ast()
            self._render_flow()
            self._render_quality()
            self._render_theme_tokens()
            self._render_project_tree()
            self._render_workspace()
            error = self._analysis["error"]
            if error:
                self.status_var.set("AST не обновлено · ошибка frontend")
                if error != self._last_analysis_error:
                    self._append_terminal(f"AST: {error}")
                self._last_analysis_error = error
            else:
                self._last_analysis_error = None
                self.status_var.set(
                    f"AST: {self._analysis['node_count']} узлов · "
                    f"{self._analysis['source_bytes']} UTF-8 bytes"
                )
            if log_event:
                self._event(f"Синхронизирована структура {filename}")
        except self.tk.TclError:
            return

    def _render_ast(self) -> None:
        self.ast_tree.delete(*self.ast_tree.get_children())
        self._tree_nodes.clear()
        root = self._analysis.get("tree")
        if root is None:
            return
        serial = [0]

        def add(parent: str, node: Node, depth: int) -> None:
            if serial[0] >= MAX_AST_NODES:
                return
            serial[0] += 1
            iid = f"ast-{serial[0]}"
            self._tree_nodes[iid] = node
            span = getattr(node, "span", None)
            token = getattr(node, "token", None)
            line = getattr(span, "line", getattr(token, "line", ""))
            value = _short_value(getattr(node, "value", None), 72)
            label = str(node.kind) + (f" · {value}" if value else "")
            self.ast_tree.insert(parent, "end", iid=iid, text=label, values=(line, value))
            for child in node.children or []:
                if isinstance(child, Node):
                    add(iid, child, depth + 1)
                    if serial[0] >= MAX_AST_NODES:
                        break

        add("", root, 0)
        if self.ast_tree.get_children():
            first = self.ast_tree.get_children()[0]
            self.ast_tree.item(first, open=True)
            self.ast_tree.selection_set(first)
            self._select_ast_node()

    def _render_flow(self) -> None:
        self.flow_tree.delete(*self.flow_tree.get_children())
        self._flow_nodes.clear()
        tree = self._analysis.get("tree")
        if tree is None:
            return
        for index, row in enumerate(source_flow_rows(tree), start=1):
            iid = f"flow-{index}"
            self._flow_nodes[iid] = row["node"]
            pipeline_text = ", ".join(str(line) for line in row["pipeline_lines"])
            self.flow_tree.insert(
                "", "end", iid=iid,
                values=(row["line"], row["kind"], row["pipelines"],
                        row["value"] + (f" · :: at {pipeline_text}" if pipeline_text else "")),
            )

    def _render_quality(self) -> None:
        self.quality_tree.delete(*self.quality_tree.get_children())
        self.problems_tree.delete(*self.problems_tree.get_children())
        analysis = self._analysis
        if analysis.get("error"):
            values = ("ERROR", "RPR-PARSE", "", analysis["error"])
            self.quality_tree.insert("", "end", values=values)
            self.problems_tree.insert("", "end", values=values)
            self.quality_summary.set("Проверка не пройдена · ошибки frontend")
            return
        diagnostics = analysis.get("diagnostics", ())
        errors = sum(item.severity == "error" for item in diagnostics)
        warnings = sum(item.severity == "warning" for item in diagnostics)
        for item in diagnostics:
            values = (item.severity.upper(), item.code, item.start_line, item.message)
            self.quality_tree.insert("", "end", values=values)
            self.problems_tree.insert("", "end", values=values)
        self.quality_summary.set(
            f"Parser: OK · Type errors: {errors} · Warnings: {warnings} · "
            f"AST nodes: {analysis['node_count']}"
        )
        try:
            from .ui_theme import PALETTES, contrast_ratio
            theme = getattr(self.app, "_theme_name", "light")
            palette = PALETTES.get(theme, PALETTES["light"])
            for role in ("fg", "secondary", "muted", "heading"):
                ratio = contrast_ratio(palette[role], palette["bg"])
                severity = "PASS" if ratio >= 4.5 else "WARNING"
                values = (severity, f"THEME-{role.upper()}", "",
                          f"{theme}: {role} / bg = {ratio:.2f}:1 (text target 4.5:1)")
                self.quality_tree.insert("", "end", values=values)
        except (ImportError, KeyError, ValueError):
            pass

    def _render_theme_tokens(self) -> None:
        from .ui_theme import PALETTES, contrast_ratio
        self.theme_tree.delete(*self.theme_tree.get_children())
        theme = getattr(self.app, "_theme_name", "light")
        palette = PALETTES.get(theme, PALETTES["light"])
        for key, value in sorted(palette.items()):
            try:
                ratio = f"{contrast_ratio(value, palette['bg']):.2f}:1" if key in {
                    "fg", "secondary", "muted", "heading", "disabled"
                } else ""
            except (ValueError, KeyError):
                ratio = ""
            self.theme_tree.insert("", "end", text=key, values=(value, ratio))

    def _render_project_tree(self) -> None:
        self.project_tree.delete(*self.project_tree.get_children())
        self._project_paths: dict[str, Path] = {}
        root = getattr(self.app, "project_root", None)
        current = getattr(self.app, "current_file", None)
        if root is None:
            if current is not None:
                iid = "active-file"
                self.project_tree.insert("", "end", iid=iid, text=current.name)
                self._project_paths[iid] = current
            else:
                self.project_tree.insert("", "end", text="Откройте файл или папку проекта")
            return
        root = Path(root)
        root_iid = "project-root"
        self.project_tree.insert("", "end", iid=root_iid, text=root.name or str(root), open=True)
        self._project_paths: dict[str, Path] = {}
        directory_ids: dict[Path, str] = {root: root_iid}
        try:
            entries = iter_project_entries(root, max_depth=8, max_entries=MAX_ARCHIVE_FILES)
            for entry in entries:
                parent_path = entry.path.parent
                parent_iid = directory_ids.get(parent_path, root_iid)
                iid = f"project-{len(self._project_paths) + 1}"
                self.project_tree.insert(
                    parent_iid, "end", iid=iid,
                    text=entry.path.name + ("/" if entry.is_directory else ""),
                    open=False,
                )
                if entry.is_directory:
                    directory_ids[entry.path] = iid
                else:
                    self._project_paths[iid] = entry.path
        except (OSError, ValueError):
            self.project_tree.insert(root_iid, "end", text="Не удалось прочитать часть проекта")

    def _render_workspace(self) -> None:
        source, filename = self._source()
        root = getattr(self.app, "project_root", None)
        current = getattr(self.app, "current_file", None)
        runtime = "выполняется" if getattr(self.app, "_running", False) else "не выполняется"
        content = [
            f"Источник: {filename}",
            f"Путь: {current if current is not None else 'не сохранён'}",
            f"Проект: {root if root is not None else 'не открыт'}",
            f"Изменения: {'есть' if getattr(self.app, '_dirty', False) else 'нет'}",
            f"Размер: {len(source.encode('utf-8'))} UTF-8 bytes",
            f"Runtime: {runtime}",
            "Режим хранения: local-first",
            "Сетевой сервис синхронизации не настроен; сетевые статусы не симулируются.",
        ]
        self._write_text(self.workspace_view, "\n".join(content))

    def _select_ast_node(self, _event: Any = None) -> None:
        selected = self.ast_tree.selection()
        if not selected:
            return
        node = self._tree_nodes.get(selected[0])
        if node is None:
            return
        record = serialize_ast(node, max_nodes=500, max_depth=16)
        span = getattr(node, "span", None)
        if span is not None:
            record["source_excerpt"] = self._source_excerpt(span.line)
        self._write_text(self.inspector, json.dumps(record, ensure_ascii=False, indent=2))
        self.status_var.set(f"Выбран AST-узел: {node.kind}")

    def _source_excerpt(self, line: int) -> str:
        source, _filename = self._source()
        lines = source.splitlines()
        start = max(0, int(line) - 2)
        end = min(len(lines), int(line) + 1)
        return "\n".join(f"{index + 1}: {lines[index]}" for index in range(start, end))

    def _jump_to_node(self, node: Node | None) -> None:
        if node is None:
            return
        span = getattr(node, "span", None)
        if span is None:
            return
        location = f"{max(1, span.line)}.{max(0, span.column - 1)}"
        try:
            self.app.editor.mark_set("insert", location)
            self.app.editor.see(location)
            self.app.editor.focus_set()
            self.app._update_cursor_status()
        except (AttributeError, self.tk.TclError):
            return

    def _jump_selected_node(self, _event: Any = None) -> None:
        selected = self.ast_tree.selection()
        if selected:
            self._jump_to_node(self._tree_nodes.get(selected[0]))

    def _jump_flow_selection(self, _event: Any = None) -> None:
        selected = self.flow_tree.selection()
        if selected:
            self._jump_to_node(self._flow_nodes.get(selected[0]))

    def _insert_selected_template(self, _event: Any = None) -> None:
        selection = self.action_list.curselection()
        if not selection:
            return
        _label, snippet = self._palette_actions[selection[0]]
        try:
            self.app.editor.insert("insert", snippet)
            self.app.editor.focus_set()
            self.app.editor.edit_modified(True)
            self.app._on_modified()
            self._append_terminal("Вставлен Reaper language template.")
            self._event(f"Вставлен шаблон: {self._palette_actions[selection[0]][0]}")
            self._schedule_refresh()
        except self.tk.TclError as error:
            self.messagebox.showerror("Reaper Studio", str(error), parent=self.window)

    def format_source(self) -> None:
        source, filename = self._source()
        if getattr(self.app, "current_file", None) is not None and self.app.current_file.suffix.lower() in {".js", ".mjs", ".cjs"}:
            self.messagebox.showinfo("Форматирование", "Для JavaScript в этой сборке не подключён форматтер; исходник не изменён.", parent=self.window)
            return
        try:
            formatted = format_document(source)
        except (TypeError, ValueError) as error:
            self.messagebox.showerror("Форматирование Reaper", str(error), parent=self.window)
            self._append_terminal(f"FORMAT FAILED: {error}")
            return
        if formatted == source:
            self.status_var.set("Форматирование не изменило исходник")
            return
        try:
            line, column = map(int, self.app.editor.index("insert").split("."))
            self.app.editor.delete("1.0", "end")
            self.app.editor.insert("1.0", formatted)
            self.app.editor.mark_set("insert", f"{line}.{column}")
            self.app.editor.edit_modified(True)
            self.app._on_modified()
            self.app._schedule_highlight()
            self.refresh()
            self._append_terminal(f"FORMAT: {filename} · токены и их порядок сохранены formatter contract.")
            self._event(f"Форматирован исходник {filename}")
        except self.tk.TclError as error:
            self.messagebox.showerror("Форматирование Reaper", str(error), parent=self.window)

    def check_source(self) -> None:
        self.refresh()
        if self._analysis.get("error"):
            self._append_terminal(f"CHECK FAILED: {self._analysis['error']}")
            self.main_tabs.select(2)
            return
        diagnostics = self._analysis.get("diagnostics", ())
        self._append_terminal(
            f"CHECK: {self.app._source_name()} · parser OK · "
            f"{len(diagnostics)} type diagnostics"
        )
        self.main_tabs.select(2)
        self._event("Выполнена проверка синтаксиса и типов")

    def save_source(self) -> None:
        if self.app.save_file():
            self.refresh()
            self._append_terminal("Проект сохранён через штатный file service Reaper Studio.")
            self._event("Сохранён активный файл")

    def run_source(self) -> None:
        self.app.run_source()
        self._append_terminal("Запуск передан существующему Reaper runtime.")
        self._event("Запрошен запуск программы")

    def debug_source(self) -> None:
        self.app.debug_source()
        self._append_terminal("Отладка передана существующему RuntimeDebugger.")
        self._event("Запрошена отладка программы")

    def export_source(self) -> None:
        source, filename = self._source()
        path = self.filedialog.asksaveasfilename(
            parent=self.window, title="Экспорт исходника Reaper",
            initialfile=Path(filename).name if filename else "source.rpr",
            defaultextension=Path(filename).suffix or ".rpr",
            filetypes=(("Reaper source", "*.rpr"), ("All files", "*.*")),
        )
        if not path:
            return
        try:
            Path(path).write_text(source, encoding="utf-8", newline="\n")
        except OSError as error:
            self.messagebox.showerror("Экспорт", str(error), parent=self.window)
            return
        self._append_terminal(f"Исходник экспортирован: {path}")
        self._event(f"Экспортирован исходник {Path(path).name}")

    def export_ast_json(self) -> None:
        self.refresh()
        tree = self._analysis.get("tree")
        if tree is None:
            self.messagebox.showwarning("Экспорт AST", "Сначала исправьте ошибки парсера.", parent=self.window)
            return
        _source, filename = self._source()
        path = self.filedialog.asksaveasfilename(
            parent=self.window, title="Экспорт Reaper AST",
            initialfile=_export_stem(filename) + ".ast.json",
            defaultextension=".json", filetypes=(("JSON", "*.json"),),
        )
        if not path:
            return
        document = {
            "format": "reaper-studio-ast/v1",
            "source": filename,
            "source_bytes": self._analysis["source_bytes"],
            "ast": serialize_ast(tree),
        }
        try:
            Path(path).write_text(json.dumps(document, ensure_ascii=False, indent=2) + "\n",
                                  encoding="utf-8", newline="\n")
        except OSError as error:
            self.messagebox.showerror("Экспорт AST", str(error), parent=self.window)
            return
        self._append_terminal(f"AST JSON экспортирован: {path}")
        self._event("Экспортирован канонический AST JSON")

    def export_html_viewer(self) -> None:
        source, filename = self._source()
        path = self.filedialog.asksaveasfilename(
            parent=self.window, title="Экспорт source viewer",
            initialfile=_export_stem(filename) + ".html",
            defaultextension=".html", filetypes=(("HTML", "*.html"),),
        )
        if not path:
            return
        try:
            Path(path).write_text(source_html_document(source, filename), encoding="utf-8", newline="\n")
        except OSError as error:
            self.messagebox.showerror("HTML экспорт", str(error), parent=self.window)
            return
        self._append_terminal(f"Standalone HTML source viewer экспортирован: {path}")
        self._event("Экспортирована HTML-страница просмотра исходника")

    def build_source_bundle(self) -> None:
        current = getattr(self.app, "current_file", None)
        root = getattr(self.app, "project_root", None)
        if current is None and root is None:
            self.messagebox.showwarning("Пакет проекта", "Сначала откройте файл или папку проекта.", parent=self.window)
            return
        initial = (Path(current).stem if current else Path(root).name) + ".source.zip"
        path = self.filedialog.asksaveasfilename(
            parent=self.window, title="Создать ZIP исходников",
            initialfile=initial, defaultextension=".zip",
            filetypes=(("ZIP archive", "*.zip"),),
        )
        if not path:
            return
        source, _filename = self._source()
        try:
            result = write_source_archive(root, current, source, Path(path))
        except (OSError, ValueError, RuntimeError) as error:
            self.messagebox.showerror("Пакет исходников", str(error), parent=self.window)
            return
        self._append_terminal(
            f"SOURCE BUNDLE: {result['file_count']} files · {result['source_bytes']} bytes · {result['path']}"
        )
        self._event("Создан source-only архив проекта")

    def _open_project_selection(self, _event: Any = None) -> None:
        selected = self.project_tree.selection()
        if not selected:
            return
        path = getattr(self, "_project_paths", {}).get(selected[0])
        if path is None:
            return
        if not self.app._confirm_discard():
            return
        self.app._load_file(path)
        self.refresh()
        self._event(f"Открыт файл проекта: {path.name}")

    def close(self) -> None:
        """Release refresh hooks and destroy only a window owned by this workbench."""
        try:
            if self._refresh_job is not None:
                self.window.after_cancel(self._refresh_job)
        except self.tk.TclError:
            pass
        try:
            if self._editor_bind_id:
                self.app.editor.unbind("<KeyRelease>", self._editor_bind_id)
        except (AttributeError, self.tk.TclError):
            pass
        if self._owns_window:
            try:
                self.window.destroy()
            except self.tk.TclError:
                pass
        if getattr(self.app, "_native_workbench", None) is self:
            self.app._native_workbench = None
