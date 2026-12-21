"""Tk chat workspace for Reaper Studio.

The model runs in a worker thread. Generated code is previewed first and only
reaches the editor or filesystem after an explicit user action.
"""
from __future__ import annotations

import os
import queue
import threading
from pathlib import Path
import tkinter as tk
from tkinter import filedialog, messagebox, ttk
from tkinter.scrolledtext import ScrolledText

from .chat_assistant import (
    AssistantReply,
    AssistantSettings,
    ReaperChatAssistant,
    load_assistant_settings,
    save_assistant_settings,
)


_LANGUAGE_EXTENSIONS = {
    "reaper": ".rpr",
    "rpr": ".rpr",
    "python": ".py",
    "py": ".py",
    "c": ".c",
    "cpp": ".cpp",
    "c++": ".cpp",
    "csharp": ".cs",
    "c#": ".cs",
    "html": ".html",
    "css": ".css",
    "javascript": ".js",
    "typescript": ".ts",
    "json": ".json",
    "markdown": ".md",
    "text": ".txt",
}


class ReaperChatWindow:
    """A model-backed chat panel attached to the live Reaper Studio editor."""

    def __init__(self, app) -> None:
        self.app = app
        self.window = tk.Toplevel(app)
        self.window.title("Reaper Chat · AI Code Assistant")
        self.window.geometry("1080x820")
        self.window.minsize(820, 620)
        self.window.transient(app)

        self.settings = load_assistant_settings()
        self.session_key = os.environ.get("REAPER_ASSISTANT_API_KEY", "")
        self.history: list[dict[str, str]] = []
        self.results: queue.Queue[tuple[str, object]] = queue.Queue()
        self.current_code = ""
        self.current_filename = ""
        self.current_language = "text"
        self.busy = False
        self.include_source = tk.BooleanVar(value=False)
        self.status_var = tk.StringVar(value="Готов к запросу")
        self._build()

        self.window.protocol("WM_DELETE_WINDOW", self.close)
        self.window.bind("<Control-Return>", self._send_shortcut)
        self.window.bind("<Escape>", lambda _event: self.close())
        self.window.after(120, self._drain_results)
        self.prompt.focus_set()

    def _build(self) -> None:
        root = ttk.Frame(self.window, padding=12)
        root.pack(fill="both", expand=True)

        header = ttk.Frame(root)
        header.pack(fill="x")
        ttk.Label(header, text="Reaper Chat", style="PaneTitle.TLabel").pack(side="left")
        ttk.Button(header, text="Настройки модели…", command=self.show_settings).pack(side="right")
        ttk.Label(
            root,
            text=(
                "Чат пишет код по запросу. Исходник редактора отправляется провайдеру "
                "только при включённой галочке ниже."
            ),
            wraplength=1000,
        ).pack(anchor="w", pady=(3, 8))

        panes = ttk.Panedwindow(root, orient="vertical")
        panes.pack(fill="both", expand=True)

        conversation_frame = ttk.Frame(panes)
        code_frame = ttk.Frame(panes)
        panes.add(conversation_frame, weight=3)
        panes.add(code_frame, weight=2)

        ttk.Label(conversation_frame, text="ДИАЛОГ").pack(anchor="w", pady=(0, 4))
        self.conversation = ScrolledText(
            conversation_frame,
            wrap="word",
            height=14,
            state="disabled",
            font=("Segoe UI", 10),
            padx=10,
            pady=8,
        )
        self.conversation.pack(fill="both", expand=True)

        code_header = ttk.Frame(code_frame)
        code_header.pack(fill="x", pady=(8, 4))
        ttk.Label(code_header, text="ПРЕДПРОСМОТР КОДА").pack(side="left")
        self.code_name_var = tk.StringVar(value="Код пока не сгенерирован")
        ttk.Label(code_header, textvariable=self.code_name_var).pack(side="right")
        self.code_preview = ScrolledText(
            code_frame,
            wrap="none",
            height=9,
            state="disabled",
            font=("Cascadia Code", 10),
            padx=8,
            pady=6,
        )
        self.code_preview.pack(fill="both", expand=True)

        prompt_frame = ttk.LabelFrame(root, text="Ваш запрос", padding=8)
        prompt_frame.pack(fill="x", pady=(10, 0))
        self.prompt = ScrolledText(prompt_frame, wrap="word", height=4, font=("Segoe UI", 10))
        self.prompt.pack(fill="x", expand=False)
        options = ttk.Frame(prompt_frame)
        options.pack(fill="x", pady=(7, 0))
        ttk.Checkbutton(
            options,
            text="Передать выделение или текущий файл как контекст",
            variable=self.include_source,
        ).pack(side="left")
        ttk.Label(options, text="Ctrl+Enter — отправить").pack(side="right")

        footer = ttk.Frame(root)
        footer.pack(fill="x", pady=(8, 0))
        ttk.Label(footer, textvariable=self.status_var).pack(side="left", fill="x", expand=True)
        self.save_button = ttk.Button(footer, text="Сохранить как файл…", command=self.save_code, state="disabled")
        self.save_button.pack(side="right", padx=(6, 0))
        self.apply_button = ttk.Button(footer, text="Вставить в редактор", command=self.apply_code, state="disabled")
        self.apply_button.pack(side="right", padx=(6, 0))
        self.send_button = ttk.Button(footer, text="Отправить запрос", command=self.send, style="Primary.TButton")
        self.send_button.pack(side="right")

    def _append_message(self, speaker: str, message: str) -> None:
        self.conversation.configure(state="normal")
        if self.conversation.get("1.0", "end-1c").strip():
            self.conversation.insert("end", "\n\n")
        self.conversation.insert("end", f"{speaker}\n", ("speaker",))
        self.conversation.insert("end", message.strip())
        self.conversation.see("end")
        self.conversation.configure(state="disabled")

    def _send_shortcut(self, _event=None) -> str:
        self.send()
        return "break"

    def _selected_source_context(self) -> tuple[str, str]:
        if not self.include_source.get():
            return "", ""
        editor = self.app.editor
        try:
            selection = editor.tag_ranges("sel")
            if len(selection) >= 2:
                return editor.get(selection[0], selection[1]), "выделенный фрагмент"
        except tk.TclError:
            pass
        source = self.app._source()
        return source, self.app._source_name()

    def send(self) -> None:
        if self.busy:
            return
        prompt = self.prompt.get("1.0", "end-1c").strip()
        if not prompt:
            self.status_var.set("Введите запрос.")
            self.prompt.focus_set()
            return
        if not self.settings.model:
            self.show_settings()
            if not self.settings.model:
                self.status_var.set("Сначала настройте адрес провайдера и модель.")
                return

        source_context, source_name = self._selected_source_context()
        previous_history = list(self.history)
        self.prompt.delete("1.0", "end")
        self._append_message("ВЫ", prompt)
        self.busy = True
        self.send_button.configure(state="disabled")
        self.status_var.set("Модель пишет ответ…")

        def worker() -> None:
            try:
                assistant = ReaperChatAssistant(self.settings, api_key=self.session_key)
                reply = assistant.ask(
                    prompt,
                    history=previous_history,
                    source_context=source_context,
                    source_name=source_name,
                )
            except Exception as error:
                self.results.put(("error", f"{type(error).__name__}: {error}"))
            else:
                self.results.put(("success", (prompt, source_context, source_name, reply)))

        threading.Thread(target=worker, name="reaper-chat-request", daemon=True).start()

    def _drain_results(self) -> None:
        try:
            while True:
                kind, payload = self.results.get_nowait()
                self.busy = False
                self.send_button.configure(state="normal")
                if kind == "error":
                    self.status_var.set("Ошибка запроса")
                    self._append_message("REAPER CHAT · ОШИБКА", str(payload))
                    continue

                prompt, source_context, source_name, reply = payload
                if not isinstance(reply, AssistantReply):
                    self._append_message("REAPER CHAT · ОШИБКА", "Получен ответ неизвестного формата.")
                    continue
                self.history.append({"role": "user", "content": prompt})
                if source_context:
                    self.history[-1]["content"] += (
                        "\n[Контекст редактора был приложен: " + source_name[:160] + "]"
                    )
                assistant_history = reply.reply
                if reply.code:
                    assistant_history += "\n\nСгенерированный код:\n" + reply.code
                self.history.append({"role": "assistant", "content": assistant_history})
                self.history = self.history[-12:]

                self._append_message("REAPER CHAT", reply.reply or "Код подготовлен.")
                self.current_code = reply.code
                self.current_filename = reply.filename
                self.current_language = reply.language
                self._show_code(reply)
                self.status_var.set(
                    "Код готов к проверке и применению." if reply.code else "Ответ получен."
                )
        except queue.Empty:
            pass
        try:
            if self.window.winfo_exists():
                self.window.after(120, self._drain_results)
        except tk.TclError:
            return

    def _show_code(self, reply: AssistantReply) -> None:
        self.code_preview.configure(state="normal")
        self.code_preview.delete("1.0", "end")
        if reply.code:
            self.code_preview.insert("1.0", reply.code)
            self.code_name_var.set(
                f"{reply.filename or 'без имени'} · {reply.language}"
            )
            self.apply_button.configure(state="normal")
            self.save_button.configure(state="normal")
        else:
            self.code_preview.insert("1.0", "Модель не вернула отдельный блок исходного кода.")
            self.code_name_var.set("Нет исходного кода")
            self.apply_button.configure(state="disabled")
            self.save_button.configure(state="disabled")
        self.code_preview.configure(state="disabled")

    def apply_code(self) -> None:
        code = self.current_code
        if not code:
            return
        editor = self.app.editor
        try:
            selection = editor.tag_ranges("sel")
        except tk.TclError:
            selection = ()
        if len(selection) >= 2:
            editor.delete(selection[0], selection[1])
            editor.insert(selection[0], code)
            target = "выделенный фрагмент"
        else:
            approved = messagebox.askyesno(
                "Заменить содержимое редактора?",
                "Выделение не выбрано. Заменить весь текущий текст редактора сгенерированным кодом?",
                parent=self.window,
            )
            if not approved:
                return
            editor.delete("1.0", "end")
            editor.insert("1.0", code)
            target = "текущий документ"
        try:
            editor.edit_modified(True)
            self.app._on_modified()
            self.app._schedule_highlight()
            self.app.status.set("Reaper Chat · код вставлен в " + target)
        except (AttributeError, tk.TclError):
            self.status_var.set("Код вставлен в редактор.")
        self.status_var.set("Код вставлен. Сохраните и проверьте его перед запуском.")

    def save_code(self) -> None:
        if not self.current_code:
            return
        suffix = _LANGUAGE_EXTENSIONS.get(self.current_language.casefold(), ".txt")
        default_name = self.current_filename or ("generated" + suffix)
        if not Path(default_name).suffix:
            default_name += suffix
        filename = filedialog.asksaveasfilename(
            parent=self.window,
            title="Сохранить сгенерированный код",
            initialfile=default_name,
            defaultextension=suffix,
            filetypes=[("Исходный код", "*" + suffix), ("Все файлы", "*.*")],
        )
        if not filename:
            return
        if not self.app._confirm_discard():
            return
        path = Path(filename)
        try:
            path.write_text(self.current_code, encoding="utf-8", newline="\n")
        except OSError as error:
            messagebox.showerror("Не удалось сохранить код", str(error), parent=self.window)
            return
        self.app._load_file(path)
        self.status_var.set(f"Файл создан и открыт в Studio: {path.name}")

    def show_settings(self) -> None:
        window = tk.Toplevel(self.window)
        window.title("Настройки Reaper Chat")
        window.resizable(False, False)
        window.transient(self.window)

        frame = ttk.Frame(window, padding=16)
        frame.pack(fill="both", expand=True)
        url_var = tk.StringVar(value=self.settings.base_url)
        model_var = tk.StringVar(value=self.settings.model)
        key_var = tk.StringVar(value="")
        timeout_var = tk.IntVar(value=self.settings.timeout)

        ttk.Label(frame, text="OpenAI-compatible API Base URL").pack(anchor="w")
        ttk.Entry(frame, textvariable=url_var, width=58).pack(fill="x", pady=(3, 9))
        ttk.Label(frame, text="Model ID").pack(anchor="w")
        ttk.Entry(frame, textvariable=model_var, width=58).pack(fill="x", pady=(3, 9))
        ttk.Label(frame, text="API key (не сохраняется; пустое поле оставляет ключ сессии)").pack(anchor="w")
        ttk.Entry(frame, textvariable=key_var, show="•", width=58).pack(fill="x", pady=(3, 9))
        ttk.Label(frame, text="Timeout, seconds").pack(anchor="w")
        ttk.Spinbox(frame, from_=15, to=300, textvariable=timeout_var, width=12).pack(anchor="w", pady=(3, 9))
        ttk.Label(
            frame,
            text=(
                "Удалённые адреса должны использовать HTTPS; HTTP разрешён только для localhost. "
                "Ключ API хранится в памяти текущего окна и не записывается в файл настроек."
            ),
            wraplength=470,
        ).pack(anchor="w", pady=(0, 10))

        def save() -> None:
            try:
                settings = AssistantSettings(url_var.get(), model_var.get(), timeout_var.get()).validated()
                save_assistant_settings(settings)
            except (OSError, TypeError, ValueError) as error:
                messagebox.showerror("Некорректные настройки", str(error), parent=window)
                return
            new_key = key_var.get().strip()
            if new_key:
                self.session_key = new_key
            self.settings = settings
            self.status_var.set("Настройки сохранены; секретный ключ остался только в памяти.")
            window.destroy()

        buttons = ttk.Frame(frame)
        buttons.pack(fill="x")
        ttk.Button(buttons, text="Отмена", command=window.destroy).pack(side="right")
        ttk.Button(buttons, text="Сохранить", command=save).pack(side="right", padx=(0, 8))
        window.bind("<Return>", lambda _event: save())
        window.grab_set()
        window.update_idletasks()
        x = self.window.winfo_rootx() + 70
        y = self.window.winfo_rooty() + 70
        window.geometry(f"+{x}+{y}")

    def close(self) -> None:
        try:
            self.window.destroy()
        except tk.TclError:
            pass
