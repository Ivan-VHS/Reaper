"""Local-only Tk chat workspace for Reaper Studio.

The assistant calls Reaper's own parser, type checker, language index and
formatter. No network transport, provider, model endpoint or API secret exists.
Generated code is previewed and reaches the editor or filesystem only on request.
"""
from __future__ import annotations

import queue
import threading
from pathlib import Path
import tkinter as tk
from tkinter import filedialog, messagebox, ttk
from tkinter.scrolledtext import ScrolledText

from .chat_assistant import AssistantReply, ReaperChatAssistant


class ReaperChatWindow:
    """A local programming workbench attached to the live Reaper Studio editor."""

    def __init__(self, app) -> None:
        self.app = app
        self.window = tk.Toplevel(app)
        self.window.title("Reaper Chat · Local Code Brain")
        self.window.geometry("1080x820")
        self.window.minsize(820, 620)
        self.window.transient(app)

        self.history: list[dict[str, str]] = []
        self.results: queue.Queue[tuple[str, object]] = queue.Queue()
        self.current_code = ""
        self.current_filename = ""
        self.current_language = "reaper"
        self.busy = False
        self.status_var = tk.StringVar(value="Локальное ядро готово · сеть не используется")
        self.assistant = ReaperChatAssistant()
        self._build()

        self.window.protocol("WM_DELETE_WINDOW", self.close)
        self.window.bind("<Control-Return>", self._send_shortcut)
        self.window.bind("<Escape>", lambda _event: self.close())
        self.window.after(100, self._drain_results)
        self.prompt.focus_set()

    def _build(self) -> None:
        root = ttk.Frame(self.window, padding=12)
        root.pack(fill="both", expand=True)

        header = ttk.Frame(root)
        header.pack(fill="x")
        ttk.Label(header, text="Reaper Chat", style="PaneTitle.TLabel").pack(side="left")
        self.train_button = ttk.Button(
            header,
            text="Обучить RVoid Transformer…",
            command=self.train_on_project,
        )
        self.train_button.pack(side="right", padx=(0, 8))
        ttk.Button(
            header,
            text="Возможности ядра",
            command=self.show_capabilities,
        ).pack(side="right")
        ttk.Label(
            root,
            text=(
                "Полностью локальный режим. Запросы обрабатываются внутренними "
                "анализаторами Reaper; исходник не покидает компьютер."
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
        ttk.Label(
            prompt_frame,
            text="Ctrl+Enter — отправить · Контекст редактора анализируется только локально",
        ).pack(anchor="w", pady=(6, 0))

        footer = ttk.Frame(root)
        footer.pack(fill="x", pady=(8, 0))
        ttk.Label(footer, textvariable=self.status_var).pack(side="left", fill="x", expand=True)
        self.save_button = ttk.Button(
            footer, text="Сохранить как файл…", command=self.save_code, state="disabled"
        )
        self.save_button.pack(side="right", padx=(6, 0))
        self.apply_button = ttk.Button(
            footer, text="Вставить в редактор", command=self.apply_code, state="disabled"
        )
        self.apply_button.pack(side="right", padx=(6, 0))
        self.send_button = ttk.Button(
            footer, text="Обработать запрос", command=self.send, style="Primary.TButton"
        )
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

    def _local_source_context(self) -> tuple[str, str]:
        editor = self.app.editor
        try:
            selection = editor.tag_ranges("sel")
            if len(selection) >= 2:
                return editor.get(selection[0], selection[1]), "выделенный фрагмент"
        except tk.TclError:
            pass
        return self.app._source(), self.app._source_name()

    def send(self) -> None:
        if self.busy:
            return
        prompt = self.prompt.get("1.0", "end-1c").strip()
        if not prompt:
            self.status_var.set("Введите запрос.")
            self.prompt.focus_set()
            return

        source_context, source_name = self._local_source_context()
        previous_history = list(self.history)
        self.prompt.delete("1.0", "end")
        self._append_message("ВЫ", prompt)
        self.busy = True
        self.send_button.configure(state="disabled")
        self.status_var.set("Выполняется локальный анализ Reaper…")

        def worker() -> None:
            try:
                reply = self.assistant.ask(
                    prompt,
                    history=previous_history,
                    source_context=source_context,
                    source_name=source_name,
                )
            except Exception as error:
                self.results.put(("error", f"{type(error).__name__}: {error}"))
            else:
                self.results.put(("success", (prompt, reply)))

        threading.Thread(target=worker, name="reaper-local-chat", daemon=True).start()

    def train_on_project(self) -> None:
        """Train RVoid from a user-selected local workspace; never uploads source."""
        if self.busy:
            return
        root = getattr(self.app, "project_root", None)
        if root is None:
            current_file = getattr(self.app, "current_file", None)
            root = current_file.parent if current_file is not None else None
        if root is None or not Path(root).is_dir():
            selected = filedialog.askdirectory(
                parent=self.window,
                title="Выбрать локальный проект для обучения RVoid Transformer",
            )
            if not selected:
                return
            root = Path(selected)
        else:
            root = Path(root)
        if not messagebox.askyesno(
            "Обучение RVoid Transformer",
            "RVoid локально проиндексирует исходники выбранной папки и сохранит веса "
            "в пользовательскую папку Reaper. Данные не отправляются по сети. "
            "Продолжить?\n\n" + str(root),
            parent=self.window,
        ):
            return

        self.busy = True
        self.send_button.configure(state="disabled")
        self.train_button.configure(state="disabled")
        self.status_var.set("RVoid Transformer обучается на локальных исходниках…")

        def worker() -> None:
            try:
                report, artifact, info = self.assistant.train_transformer_project(str(root), steps=100)
            except Exception as error:
                self.results.put(("error", f"RVoid training: {type(error).__name__}: {error}"))
            else:
                self.results.put(("trained", (report, artifact, info, str(root))))

        threading.Thread(target=worker, name="rvoid-local-training", daemon=True).start()

    def _drain_results(self) -> None:
        try:
            while True:
                kind, payload = self.results.get_nowait()
                self.busy = False
                self.send_button.configure(state="normal")
                self.train_button.configure(state="normal")
                if kind == "trained":
                    report, artifact, info, root = payload
                    message = (
                        "RVoid Transformer обучен на локальном корпусе проекта.\n"
                        f"Проект: {root}\n"
                        f"Документов: {report.documents}; байт-токенов: {report.training_tokens}; "
                        f"шагов AdamW: {report.steps}; начальный loss: {report.initial_loss:.4f}; "
                        f"итоговый loss: {report.final_loss:.4f}; validation loss: {report.validation_loss:.4f}\n"
                        f"Backend: {info.get('tensor_backend')}; параметры: {info.get('parameters')}\n"
                        f"SHA-256: {report.checkpoint_sha256}\n"
                        f"Checkpoint: {artifact}"
                    )
                    self._append_message("RVOID · ОБУЧЕНИЕ ЗАВЕРШЕНО", message)
                    self.status_var.set("Локальный RVoid Transformer обучен и сохранён.")
                    continue
                if kind == "error":
                    self.status_var.set("Локальная операция остановлена")
                    self._append_message("REAPER CHAT · ОШИБКА", str(payload))
                    continue

                prompt, reply = payload
                if not isinstance(reply, AssistantReply):
                    self._append_message("REAPER CHAT · ОШИБКА", "Получен неизвестный локальный результат.")
                    continue
                self.history.append({"role": "user", "content": prompt})
                assistant_history = reply.reply
                if reply.code:
                    assistant_history += "\n\nСгенерированный код:\n" + reply.code
                self.history.append({"role": "assistant", "content": assistant_history})
                self.history = self.history[-12:]

                self._append_message("REAPER CHAT · ЛОКАЛЬНО", reply.reply or "Обработка завершена.")
                self.current_code = reply.code
                self.current_filename = reply.filename
                self.current_language = reply.language
                self._show_code(reply)
                self.status_var.set(
                    "Локальный код проверен и готов к применению." if reply.code
                    else "Локальный анализ завершён."
                )
        except queue.Empty:
            pass
        try:
            if self.window.winfo_exists():
                self.window.after(100, self._drain_results)
        except tk.TclError:
            return

    def _show_code(self, reply: AssistantReply) -> None:
        self.code_preview.configure(state="normal")
        self.code_preview.delete("1.0", "end")
        if reply.code:
            self.code_preview.insert("1.0", reply.code)
            self.code_name_var.set(f"{reply.filename or 'без имени'} · {reply.language}")
            self.apply_button.configure(state="normal")
            self.save_button.configure(state="normal")
        else:
            self.code_preview.insert(
                "1.0",
                "Локальное ядро не создало исходник для этого запроса. "
                "См. ответ: неизвестные возможности не имитируются.",
            )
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
        if not self.app._confirm_discard():
            return
        default_name = self.current_filename or "generated.rpr"
        if not Path(default_name).suffix:
            default_name += ".rpr"
        filename = filedialog.asksaveasfilename(
            parent=self.window,
            title="Сохранить сгенерированный код",
            initialfile=default_name,
            defaultextension=".rpr",
            filetypes=[("Reaper source", "*.rpr"), ("All files", "*.*")],
        )
        if not filename:
            return
        path = Path(filename)
        try:
            path.write_text(self.current_code, encoding="utf-8", newline="\n")
        except OSError as error:
            messagebox.showerror("Не удалось сохранить код", str(error), parent=self.window)
            return
        self.app._load_file(path)
        self.status_var.set(f"Локальный файл создан и открыт в Studio: {path.name}")

    def show_capabilities(self) -> None:
        window = tk.Toplevel(self.window)
        window.title("Внутренние возможности Reaper Chat")
        window.geometry("640x420")
        window.transient(self.window)
        frame = ttk.Frame(window, padding=14)
        frame.pack(fill="both", expand=True)
        ttk.Label(
            frame,
            text="REAPER LOCAL CODE BRAIN",
            style="PaneTitle.TLabel",
        ).pack(anchor="w", pady=(0, 8))
        ttk.Label(
            frame,
            text="Все действия выполняются внутри процесса Reaper. Интернет и внешние AI-сервисы не используются.",
            wraplength=580,
        ).pack(anchor="w", pady=(0, 10))
        listing = ScrolledText(frame, wrap="word", height=12)
        listing.pack(fill="both", expand=True)
        listing.insert("1.0", "\n".join("• " + item for item in self.assistant.capabilities()))
        listing.configure(state="disabled")
        ttk.Button(frame, text="Закрыть", command=window.destroy).pack(anchor="e", pady=(10, 0))
        window.grab_set()

    def close(self) -> None:
        try:
            self.window.destroy()
        except tk.TclError:
            pass
