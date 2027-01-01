"""Dedicated multi-document editor for Reaper (.rpr) source files.

The editor is hosted by Reaper Studio and uses the canonical Reaper lexer,
parser, formatter and type checker. It never executes a document implicitly.
"""
from __future__ import annotations

from dataclasses import dataclass
import os
from pathlib import Path
import tempfile
import tkinter as tk
from tkinter import filedialog, messagebox, simpledialog, ttk
from tkinter.scrolledtext import ScrolledText
from typing import Any

from .errors import ReaperError
from .formatter import format_document
from .ide_support import highlight_spans
from .ui_theme import syntax_palette_for
from .parser import parse
from .typecheck import TypeChecker

MAX_DOCUMENT_BYTES = 2 * 1024 * 1024


@dataclass(slots=True)
class _Document:
    frame: ttk.Frame
    editor: ScrolledText
    path: Path | None
    dirty: bool = False
    highlight_job: str | None = None


def normalize_source_text(source: str) -> str:
    """Normalize line endings while preserving the document's final-newline state."""
    return source.replace("\r\n", "\n").replace("\r", "\n")


def validate_rpr_source(source: str, filename: str = "<memory>") -> tuple[Any, ...]:
    """Run the canonical parser and type checker; return compiler diagnostics."""
    if len(source.encode("utf-8")) > MAX_DOCUMENT_BYTES:
        raise ValueError(f"RPR document exceeds {MAX_DOCUMENT_BYTES} UTF-8 bytes")
    tree = parse(source, filename)
    checked = TypeChecker(filename).check(tree)
    return tuple(checked.diagnostics)


class RprFileEditorWindow(tk.Frame):
    """Multi-document .rpr editor embedded in the Reaper Studio desktop."""

    def __init__(
        self,
        master: tk.Misc,
        initial_path: str | Path | None = None,
        *,
        host: tk.Misc | None = None,
    ) -> None:
        super().__init__(master)
        self.host = host or master
        self._documents: dict[str, _Document] = {}
        self._untitled_count = 0
        self._palette = getattr(self.host, "_studio_palette", {})
        self._syntax_palette = syntax_palette_for(getattr(self.host, "_theme_name", "dark"))
        self._surface = self._palette.get("surface", "#171A1D")
        self._foreground = self._palette.get("fg", "#F3F4F6")
        self._muted = self._palette.get("muted", "#8A929A")
        self._accent = self._palette.get("brand", "#FFD600")
        self._build_ui()
        self.bind("<Control-o>", lambda _event: self.open_files())
        self.bind("<Control-s>", lambda _event: self.save_current())
        self.bind("<Control-Shift-S>", lambda _event: self.save_current_as())
        self.bind("<Control-n>", lambda _event: self.new_document())
        self.bind("<Control-f>", lambda _event: self.find_in_document())
        self.bind("<F5>", lambda _event: self.check_current())
        self.bind("<Control-Shift-F>", lambda _event: self.format_current())

        if initial_path is not None:
            self.open_path(Path(initial_path))
        else:
            self.new_document()

    def _build_ui(self) -> None:
        outer = ttk.Frame(self, padding=8)
        outer.pack(fill="both", expand=True)

        toolbar = ttk.Frame(outer, padding=(10, 8))
        toolbar.pack(fill="x", pady=(0, 7))
        ttk.Button(
            toolbar, text="← IDE", command=self.host.show_ide,
            style="Studio.Toolbar.TButton",
        ).pack(side="right", padx=(8, 0))
        for label, action, primary in (
            ("New", self.new_document, False),
            ("Open .rpr", self.open_files, False),
            ("Save", self.save_current, True),
            ("Save as", self.save_current_as, False),
            ("Check  F5", self.check_current, False),
            ("Format", self.format_current, False),
            ("Find", self.find_in_document, False),
            ("Close tab", self.close_current, False),
        ):
            ttk.Button(
                toolbar, text=label, command=action,
                style="Studio.Primary.TButton" if primary else "Studio.Toolbar.TButton",
            ).pack(side="left", padx=(0, 5))

        self.notebook = ttk.Notebook(outer)
        self.notebook.pack(fill="both", expand=True)
        self.notebook.bind("<<NotebookTabChanged>>", self._update_status)

        diagnostics_shell = ttk.Frame(outer, padding=(0, 8, 0, 0))
        diagnostics_shell.pack(fill="x")
        header = ttk.Frame(diagnostics_shell)
        header.pack(fill="x")
        ttk.Label(header, text="DIAGNOSTICS", style="Studio.PaneTitle.TLabel").pack(side="left")
        self.diagnostic_count = tk.StringVar(value="No check yet")
        ttk.Label(header, textvariable=self.diagnostic_count, style="Studio.Meta.TLabel").pack(side="right")
        self.diagnostics = ttk.Treeview(
            diagnostics_shell,
            columns=("line", "severity", "code", "message"),
            show="headings",
            height=5,
        )
        for column, label, width in (
            ("line", "LINE", 68),
            ("severity", "LEVEL", 90),
            ("code", "CODE", 126),
            ("message", "MESSAGE", 760),
        ):
            self.diagnostics.heading(column, text=label)
            self.diagnostics.column(column, width=width, stretch=column == "message")
        self.diagnostics.pack(fill="x", pady=(5, 0))
        self.diagnostics.bind("<Double-1>", self._jump_to_diagnostic)

        self.status = tk.StringVar(value="Ready · Reaper source editor · UTF-8")
        ttk.Label(outer, textvariable=self.status, style="Studio.Status.TLabel", anchor="w").pack(fill="x", pady=(5, 0))

    def _current_key(self) -> str | None:
        selected = self.notebook.select()
        return selected if selected in self._documents else None

    def _current(self) -> _Document | None:
        key = self._current_key()
        return self._documents.get(key) if key else None

    def _tab_title(self, document: _Document) -> str:
        name = document.path.name if document.path else "Untitled.rpr"
        return name + (" •" if document.dirty else "")

    def _refresh_tab(self, document: _Document) -> None:
        key = str(document.frame)
        if key in self._documents:
            self.notebook.tab(key, text=self._tab_title(document))
        if self._current() is document:
            self._update_status()

    def new_document(self) -> str:
        self._untitled_count += 1
        return self._create_document(None, "# Reaper source\n\n")

    def _create_document(self, path: Path | None, source: str) -> str:
        frame = ttk.Frame(self.notebook)
        editor = ScrolledText(
            frame,
            wrap="none",
            undo=True,
            maxundo=-1,
            font=("Cascadia Code", 12),
            padx=12,
            pady=10,
            insertwidth=2,
            borderwidth=0,
            highlightthickness=1,
            highlightbackground=self._palette.get("border", "#343A40"),
            background=self._surface,
            foreground=self._foreground,
            insertbackground=self._accent,
            selectbackground=self._palette.get("selection", "#3A424A"),
            selectforeground=self._palette.get("selection_fg", "#FFFFFF"),
        )
        editor.pack(fill="both", expand=True)
        self._configure_syntax_tags(editor)
        editor.tag_configure("search-hit", background="#5A4A12", foreground="#FFF5C2")

        document = _Document(frame=frame, editor=editor, path=path)
        key = str(frame)
        self._documents[key] = document
        self.notebook.add(frame, text=self._tab_title(document))
        self.notebook.select(frame)
        editor.insert("1.0", normalize_source_text(source))
        editor.edit_modified(False)
        editor.bind("<<Modified>>", lambda _event, item=document: self._on_modified(item))
        editor.bind("<KeyRelease>", lambda _event, item=document: self._schedule_highlight(item))
        editor.bind("<ButtonRelease-1>", lambda _event: self._update_status())
        editor.focus_set()
        self._schedule_highlight(document)
        self._update_status()
        return key

    def _on_modified(self, document: _Document) -> None:
        try:
            if document.editor.edit_modified():
                document.dirty = True
                document.editor.edit_modified(False)
                self._refresh_tab(document)
        except tk.TclError:
            return

    def _schedule_highlight(self, document: _Document) -> None:
        if document.highlight_job:
            try:
                self.after_cancel(document.highlight_job)
            except tk.TclError:
                pass
        document.highlight_job = self.after(180, lambda: self._apply_highlight(document))

    def _configure_syntax_tags(self, editor: ScrolledText) -> None:
        """Apply Reaper Spectrum semantic roles to one RPR document editor."""
        palette = self._syntax_palette
        for role, color in palette.items():
            editor.tag_configure(role, foreground=color)
        editor.tag_configure(
            "keyword", foreground=palette["declaration"],
            font=("Cascadia Code", 12, "bold"),
        )
        editor.tag_configure(
            "comment", foreground=palette["comment"],
            font=("Cascadia Code", 12, "italic"),
        )
        editor.tag_configure(
            "reserved", foreground=palette["reserved"],
            font=("Cascadia Code", 12, "italic"),
        )
        editor.tag_configure(
            "declaration", foreground=palette["declaration"],
            font=("Cascadia Code", 12, "bold"),
        )
        editor.tag_configure(
            "control", foreground=palette["control"],
            font=("Cascadia Code", 12, "bold"),
        )
        editor.tag_configure(
            "pipeline", foreground=palette["pipeline"],
            font=("Cascadia Code", 12, "bold"),
        )
        editor.tag_configure("invalid", foreground=palette["invalid"], underline=True)
        editor.tag_configure("search-hit", background="#5A4A12", foreground="#FFF5C2")

    def apply_host_theme(self) -> None:
        """Refresh document surfaces and Spectrum roles after the host theme changes."""
        self._palette = getattr(self.host, "_studio_palette", self._palette)
        self._syntax_palette = syntax_palette_for(getattr(self.host, "_theme_name", "dark"))
        self._surface = self._palette.get("surface", self._surface)
        self._foreground = self._palette.get("fg", self._foreground)
        self._muted = self._palette.get("muted", self._muted)
        self._accent = self._palette.get("brand", self._accent)
        for document in self._documents.values():
            document.editor.configure(
                background=self._surface,
                foreground=self._foreground,
                insertbackground=self._accent,
                selectbackground=self._palette.get("selection", "#3A424A"),
                selectforeground=self._palette.get("selection_fg", "#FFFFFF"),
            )
            self._configure_syntax_tags(document.editor)
            self._schedule_highlight(document)

    def _apply_highlight(self, document: _Document) -> None:
        document.highlight_job = None
        editor = document.editor
        try:
            source = editor.get("1.0", "end-1c")
        except tk.TclError:
            return
        if len(source) > MAX_DOCUMENT_BYTES:
            self.status.set("Highlight paused · document exceeds 2 MiB")
            return
        for tag in (*self._syntax_palette.keys(), "keyword"):
            editor.tag_remove(tag, "1.0", "end")
        filename = str(document.path) if document.path else "Untitled.rpr"
        try:
            spans = highlight_spans(source, filename=filename)
            for span in spans:
                role = getattr(span, "role", None) or getattr(span, "kind", "")
                if role not in self._syntax_palette and role != "keyword":
                    role = "identifier"
                editor.tag_add(role, f"1.0+{int(span.start)}c", f"1.0+{int(span.end)}c")
            editor.tag_raise("sel")
        except (tk.TclError, ValueError, TypeError):
            return

    def _read_path(self, path: Path) -> str:
        if path.is_symlink():
            raise ValueError("Symbolic-link source files are not opened by this editor.")
        if path.stat().st_size > MAX_DOCUMENT_BYTES:
            raise ValueError(f"File exceeds the {MAX_DOCUMENT_BYTES}-byte editor limit.")
        return normalize_source_text(path.read_text(encoding="utf-8-sig"))

    def open_files(self) -> None:
        filenames = filedialog.askopenfilenames(
            parent=self,
            title="Open Reaper source files",
            filetypes=(("Reaper source files", "*.rpr"), ("All files", "*.*")),
        )
        for filename in filenames:
            self.open_path(Path(filename))

    def open_path(self, path: Path) -> None:
        try:
            candidate = path.expanduser()
            if candidate.is_symlink():
                raise ValueError("Symbolic-link source files are not opened by this editor.")
            resolved = candidate.resolve(strict=True)
            for key, document in self._documents.items():
                if document.path is not None and document.path.resolve() == resolved:
                    self.notebook.select(key)
                    return
            source = self._read_path(resolved)
        except (OSError, UnicodeError, ValueError) as error:
            messagebox.showerror("Cannot open RPR file", str(error), parent=self)
            return
        self._create_document(resolved, source)

    def save_current(self) -> bool:
        document = self._current()
        if document is None:
            return False
        if document.path is None:
            return self.save_current_as()
        return self._write_document(document, document.path)

    def save_current_as(self) -> bool:
        document = self._current()
        if document is None:
            return False
        filename = filedialog.asksaveasfilename(
            parent=self,
            title="Save Reaper source",
            defaultextension=".rpr",
            filetypes=(("Reaper source files", "*.rpr"), ("All files", "*.*")),
        )
        if not filename:
            return False
        path = Path(filename).expanduser()
        if path.suffix.lower() != ".rpr":
            path = path.with_suffix(".rpr")
        return self._write_document(document, path)

    def _write_document(self, document: _Document, path: Path) -> bool:
        temporary: str | None = None
        try:
            path = path.expanduser()
            path.parent.mkdir(parents=True, exist_ok=True)
            if path.is_symlink():
                raise ValueError("Refusing to replace a symbolic-link source file.")
            source = normalize_source_text(document.editor.get("1.0", "end-1c"))
            if len(source.encode("utf-8")) > MAX_DOCUMENT_BYTES:
                raise ValueError(f"Document exceeds the {MAX_DOCUMENT_BYTES}-byte save limit.")
            with tempfile.NamedTemporaryFile(
                "w", encoding="utf-8", newline="\n",
                dir=str(path.parent), prefix=f".{path.name}.", suffix=".tmp",
                delete=False,
            ) as stream:
                temporary = stream.name
                stream.write(source)
                stream.flush()
                os.fsync(stream.fileno())
            os.replace(temporary, path)
            temporary = None
        except (OSError, UnicodeError, ValueError) as error:
            if temporary:
                try:
                    os.unlink(temporary)
                except OSError:
                    pass
            messagebox.showerror("Cannot save RPR file", str(error), parent=self)
            return False

        document.path = path.resolve()
        document.dirty = False
        document.editor.edit_modified(False)
        self._refresh_tab(document)
        self.status.set(f"Saved · {document.path}")
        return True

    def check_current(self) -> None:
        document = self._current()
        if document is None:
            return
        source = document.editor.get("1.0", "end-1c")
        filename = str(document.path) if document.path else "Untitled.rpr"
        self.diagnostics.delete(*self.diagnostics.get_children())
        try:
            diagnostics = validate_rpr_source(source, filename)
        except ReaperError as error:
            self.diagnostics.insert(
                "", "end", values=(getattr(error, "line", 1), "ERROR", "RPR-PARSE", str(error))
            )
            self.diagnostic_count.set("1 error")
            self.status.set(f"Syntax check failed · {filename}")
            return
        except (ValueError, TypeError) as error:
            self.diagnostics.insert("", "end", values=("-", "ERROR", "RPR-LIMIT", str(error)))
            self.diagnostic_count.set("1 error")
            self.status.set("Validation stopped")
            return

        errors = 0
        for item in diagnostics:
            severity = str(getattr(item, "severity", "error")).upper()
            if severity == "ERROR":
                errors += 1
            self.diagnostics.insert(
                "", "end",
                values=(
                    getattr(item, "line", 1),
                    severity,
                    getattr(item, "code", "RPR-UNKNOWN"),
                    getattr(item, "message", ""),
                ),
            )
        self.diagnostic_count.set(
            f"{errors} errors · {len(diagnostics)} diagnostics"
            if diagnostics else "Clean · 0 diagnostics"
        )
        self.status.set(
            f"Check passed · {filename}" if errors == 0
            else f"Type check found {errors} errors · {filename}"
        )

    def format_current(self) -> None:
        document = self._current()
        if document is None:
            return
        source = document.editor.get("1.0", "end-1c")
        try:
            formatted = format_document(source, style="neo-modern")
        except (ValueError, TypeError) as error:
            messagebox.showwarning("Format not applied", str(error), parent=self)
            return
        if formatted == source:
            self.status.set("Format · no changes")
            return
        document.editor.delete("1.0", "end")
        document.editor.insert("1.0", formatted)
        document.editor.edit_modified(False)
        document.dirty = True
        self._refresh_tab(document)
        self._schedule_highlight(document)
        self.status.set("Formatted · review changes, then save")

    def find_in_document(self) -> None:
        document = self._current()
        if document is None:
            return
        query = simpledialog.askstring("Find", "Text to find:", parent=self)
        if not query:
            return
        editor = document.editor
        editor.tag_remove("search-hit", "1.0", "end")
        cursor = "1.0"
        count = 0
        while True:
            found = editor.search(query, cursor, stopindex="end", nocase=True)
            if not found:
                break
            end = f"{found}+{len(query)}c"
            editor.tag_add("search-hit", found, end)
            cursor = end
            count += 1
        if count:
            editor.see(editor.tag_ranges("search-hit")[0])
            self.status.set(f"Find · {count} matches")
        else:
            self.status.set("Find · no matches")

    def close_current(self) -> None:
        key = self._current_key()
        document = self._documents.get(key) if key else None
        if document is None or not self._confirm_document_close(document):
            return
        if document.highlight_job:
            try:
                self.after_cancel(document.highlight_job)
            except tk.TclError:
                pass
        self.notebook.forget(document.frame)
        self._documents.pop(str(document.frame), None)
        if not self._documents:
            self.new_document()
        self._update_status()

    def _confirm_document_close(self, document: _Document) -> bool:
        if not document.dirty:
            return True
        name = document.path.name if document.path else "Untitled.rpr"
        choice = messagebox.askyesnocancel(
            "Unsaved RPR changes",
            f"Save changes to {name} before closing?",
            parent=self,
        )
        if choice is None:
            return False
        if choice:
            self.notebook.select(str(document.frame))
            return self.save_current()
        return True

    def confirm_close(self) -> bool:
        """Ask about every dirty document without destroying the embedded page."""
        for document in list(self._documents.values()):
            if not self._confirm_document_close(document):
                return False
        return True

    def close_window(self, *, confirmed: bool = False) -> bool:
        """Close the embedded page after its host has completed shutdown preflight."""
        if not confirmed and not self.confirm_close():
            return False
        for document in list(self._documents.values()):
            if document.highlight_job:
                try:
                    self.after_cancel(document.highlight_job)
                except tk.TclError:
                    pass
        self._documents.clear()
        try:
            if getattr(self.host, "_rpr_file_editor_window", None) is self:
                self.host._rpr_file_editor_window = None
        except (AttributeError, tk.TclError):
            pass
        self.destroy()
        return True

    def _jump_to_diagnostic(self, _event: tk.Event | None = None) -> None:
        selection = self.diagnostics.selection()
        document = self._current()
        if not selection or document is None:
            return
        values = self.diagnostics.item(selection[0], "values")
        try:
            line = max(1, int(values[0]))
        except (TypeError, ValueError, IndexError):
            return
        document.editor.mark_set("insert", f"{line}.0")
        document.editor.see(f"{line}.0")
        document.editor.focus_set()
        self._update_status()

    def _update_status(self, _event: tk.Event | None = None) -> None:
        document = self._current()
        if document is None:
            return
        try:
            line, column = document.editor.index("insert").split(".")
            line_count = int(document.editor.index("end-1c").split(".")[0])
        except (tk.TclError, ValueError):
            return
        name = document.path.name if document.path else "Untitled.rpr"
        dirty = " · MODIFIED" if document.dirty else ""
        self.status.set(f"{name}{dirty}  ·  Ln {line}, Col {int(column) + 1}  ·  {line_count} lines  ·  UTF-8")
