"""Accessible joystick and switch-driven source builder for Reaper Studio."""
from __future__ import annotations

from .ui_theme import apply_studio_surface, fit_studio_window, studio_font

import tkinter as tk
from tkinter import ttk
from tkinter.scrolledtext import ScrolledText
from typing import Callable

from .accessible_input import (
    GamepadReader,
    ProgramBlock,
    block_specs,
    create_block,
    cycle_block_field,
    render_program,
    validate_generated_source,
)


class JoystickStudio(tk.Toplevel):
    """A large-control, block-oriented authoring mode sharing Reaper's real parser."""

    def __init__(
        self,
        master: tk.Misc,
        on_insert: Callable[[str], None],
        on_close: Callable[[], None] | None = None,
    ) -> None:
        super().__init__(master)
        apply_studio_surface(self)
        self.master = master
        self.on_insert = on_insert
        self.on_close = on_close
        self._closed = False
        self.title("Reaper Studio · Джойстик")
        fit_studio_window(self, preferred_width=1280, preferred_height=900,
                          min_width=840, min_height=620, aspect_ratio=16 / 9)
        self.transient(master)

        self._blocks: list[ProgramBlock] = []
        self._current = -1
        self._scan_enabled = False
        self._scan_job: str | None = None
        self._poll_job: str | None = None
        self._reader = GamepadReader()
        self._field_buttons: list[ttk.Button] = []
        self._status = tk.StringVar(value="Выберите крупную кнопку, чтобы добавить блок программы.")
        self._position = tk.StringVar(value="Пока нет блоков")
        self._controller = tk.StringVar(
            value=f"Контроллер: {self._reader.backend}"
            if self._reader.available
            else "Нет геймпада — доступны кнопки на экране, клавиатура и один переключатель."
        )

        self._configure_style()
        self._build()
        self.protocol("WM_DELETE_WINDOW", self.close)
        self.bind("<Up>", lambda _event: self._focus_step(-1), add="+")
        self.bind("<Left>", lambda _event: self._focus_step(-1), add="+")
        self.bind("<Down>", lambda _event: self._focus_step(1), add="+")
        self.bind("<Right>", lambda _event: self._focus_step(1), add="+")
        self.bind("<Escape>", lambda _event: (self.close(), "break")[1], add="+")
        self.after(80, self._focus_first_button)
        self._poll_job = self.after(50, self._poll_gamepad)

    def _configure_style(self) -> None:
        style = ttk.Style(self)
        style.configure("Joystick.TButton", font=studio_font(self, "ui", 13, "bold"), padding=(14, 12))
        style.configure("JoystickAction.TButton", font=studio_font(self, "ui", 12, "bold"), padding=(12, 10))
        style.configure("JoystickTitle.TLabel", font=studio_font(self, "ui", 18, "bold"))
        style.configure("JoystickHelp.TLabel", font=studio_font(self, "ui", 11))

    def _bind_action_button(self, button: ttk.Button) -> None:
        """Let switch users activate a focused control with one deliberate press."""
        button.bind("<space>", lambda _event, target=button: (target.invoke(), "break")[1])
        button.bind("<Return>", lambda _event, target=button: (target.invoke(), "break")[1])

    def _build(self) -> None:
        root = ttk.Frame(self, padding=14)
        root.pack(fill="both", expand=True)

        ttk.Label(root, text="ДЖОЙСТИК · СОЗДАНИЕ ПРОГРАММЫ", style="JoystickTitle.TLabel").pack(anchor="w")
        ttk.Label(
            root,
            text=(
                "Собирайте программу из больших блоков. Не нужно знать синтаксис: "
                "выбирайте действия и варианты, а Reaper Studio создаст настоящий файл .rpr."
            ),
            style="JoystickHelp.TLabel",
            wraplength=970,
        ).pack(anchor="w", pady=(6, 12))

        self._controller_label = ttk.Label(root, textvariable=self._controller, wraplength=970)
        self._controller_label.pack(anchor="w", pady=(0, 8))

        body = ttk.Panedwindow(root, orient="horizontal")
        body.pack(fill="both", expand=True)

        palette = ttk.Frame(body, padding=(0, 0, 10, 0))
        inspector = ttk.Frame(body, padding=(10, 0, 0, 0))
        body.add(palette, weight=2)
        body.add(inspector, weight=3)

        ttk.Label(palette, text="1. ДОБАВЬТЕ БЛОК", font=studio_font(self, "ui", 12, "bold")).pack(anchor="w", pady=(0, 8))
        add_grid = ttk.Frame(palette)
        add_grid.pack(fill="x")
        self._add_buttons: list[ttk.Button] = []
        for index, spec in enumerate(block_specs()):
            button = ttk.Button(
                add_grid,
                text=spec.title,
                style="Joystick.TButton",
                command=lambda kind=spec.kind: self.add_block(kind),
            )
            self._bind_action_button(button)
            button.grid(row=index // 2, column=index % 2, sticky="nsew", padx=3, pady=4)
            self._add_buttons.append(button)
        add_grid.columnconfigure(0, weight=1)
        add_grid.columnconfigure(1, weight=1)

        ttk.Label(palette, text="2. ВЫБЕРИТЕ БЛОК", font=studio_font(self, "ui", 12, "bold")).pack(anchor="w", pady=(18, 8))
        navigation = ttk.Frame(palette)
        navigation.pack(fill="x")
        self._previous_button = ttk.Button(
            navigation, text="← Предыдущий", style="JoystickAction.TButton", command=lambda: self.select_relative(-1)
        )
        self._bind_action_button(self._previous_button)
        self._previous_button.pack(side="left", fill="x", expand=True, padx=(0, 3))
        self._next_button = ttk.Button(
            navigation, text="Следующий →", style="JoystickAction.TButton", command=lambda: self.select_relative(1)
        )
        self._bind_action_button(self._next_button)
        self._next_button.pack(side="left", fill="x", expand=True, padx=(3, 0))
        ttk.Label(palette, textvariable=self._position, style="JoystickHelp.TLabel").pack(anchor="w", pady=(8, 0))

        reorder = ttk.Frame(palette)
        reorder.pack(fill="x", pady=(10, 0))
        self._up_button = ttk.Button(
            reorder, text="Поднять блок", style="JoystickAction.TButton", command=lambda: self.move_current(-1)
        )
        self._bind_action_button(self._up_button)
        self._up_button.pack(side="left", fill="x", expand=True, padx=(0, 3))
        self._down_button = ttk.Button(
            reorder, text="Опустить блок", style="JoystickAction.TButton", command=lambda: self.move_current(1)
        )
        self._bind_action_button(self._down_button)
        self._down_button.pack(side="left", fill="x", expand=True, padx=(3, 0))
        self._remove_button = ttk.Button(
            palette, text="Удалить выбранный блок", style="JoystickAction.TButton", command=self.remove_current
        )
        self._bind_action_button(self._remove_button)
        self._remove_button.pack(fill="x", pady=(6, 0))

        ttk.Label(inspector, text="3. НАСТРОЙТЕ ВЫБРАННЫЙ БЛОК", font=studio_font(self, "ui", 12, "bold")).pack(anchor="w", pady=(0, 8))
        self._block_title = ttk.Label(inspector, text="Пока ничего не выбрано", font=studio_font(self, "ui", 14, "bold"))
        self._block_title.pack(anchor="w")
        self._block_description = ttk.Label(
            inspector, text="Добавьте блок слева. Здесь появятся крупные кнопки для выбора его параметров.",
            wraplength=510, style="JoystickHelp.TLabel",
        )
        self._block_description.pack(anchor="w", pady=(5, 10))
        self._fields_frame = ttk.Frame(inspector)
        self._fields_frame.pack(fill="x", anchor="n")
        ttk.Label(
            inspector,
            text="Каждая кнопка параметра переключает готовые варианты. Вводить текст и точно попадать курсором не требуется.",
            style="JoystickHelp.TLabel",
            wraplength=510,
        ).pack(anchor="w", pady=(12, 0))

        ttk.Label(root, text="ПРОГРАММА REAPER · ПРЕДПРОСМОТР", font=studio_font(self, "ui", 12, "bold")).pack(anchor="w", pady=(14, 5))
        self._preview = ScrolledText(root, height=8, wrap="none", font=studio_font(self, "mono", 11), state="disabled")
        self._preview.pack(fill="both", expand=False)

        footer = ttk.Frame(root)
        footer.pack(fill="x", pady=(10, 0))
        self._scan_button = ttk.Button(
            footer, text="Включить автосканирование", style="JoystickAction.TButton", command=self.toggle_scan
        )
        self._bind_action_button(self._scan_button)
        self._scan_button.pack(side="left", padx=(0, 5))
        self._check_button = ttk.Button(
            footer, text="Проверить код", style="JoystickAction.TButton", command=self.check_code
        )
        self._bind_action_button(self._check_button)
        self._check_button.pack(side="left", padx=5)
        self._insert_button = ttk.Button(
            footer, text="Вставить в редактор", style="JoystickAction.TButton", command=self.insert_code
        )
        self._bind_action_button(self._insert_button)
        self._insert_button.pack(side="left", padx=5)
        self._close_button = ttk.Button(
            footer, text="Закрыть", style="JoystickAction.TButton", command=self.close
        )
        self._bind_action_button(self._close_button)
        self._close_button.pack(side="right")
        ttk.Label(root, textvariable=self._status, wraplength=970).pack(anchor="w", pady=(8, 0))

        self._refresh()

    def _focus_first_button(self) -> None:
        targets = self._scan_targets()
        if targets:
            targets[0].focus_set()

    def _scan_targets(self) -> list[ttk.Button]:
        targets: list[ttk.Button] = []

        def walk(widget: tk.Misc) -> None:
            for child in widget.winfo_children():
                if isinstance(child, ttk.Button) and child.winfo_exists() and str(child.cget("state")) != "disabled":
                    targets.append(child)
                walk(child)

        walk(self)
        return targets

    def _focus_step(self, direction: int) -> str:
        targets = self._scan_targets()
        if not targets:
            return "break"
        focused = self.focus_get()
        try:
            index = targets.index(focused)  # type: ignore[arg-type]
        except ValueError:
            index = -1 if direction >= 0 else 0
        targets[(index + (1 if direction >= 0 else -1)) % len(targets)].focus_set()
        return "break"

    def _activate_focused(self, _event: tk.Event | None = None) -> str:
        widget = self.focus_get()
        if isinstance(widget, ttk.Button) and str(widget.cget("state")) != "disabled":
            widget.invoke()
        return "break"

    def _poll_gamepad(self) -> None:
        if not self.winfo_exists():
            return
        state = self._reader.poll()
        if state.direction in {"down", "right"}:
            self._focus_step(1)
        elif state.direction in {"up", "left"}:
            self._focus_step(-1)
        if state.select:
            self._activate_focused()
        if state.cancel:
            self.close()
            return
        self._poll_job = self.after(50, self._poll_gamepad)

    def add_block(self, kind: str) -> None:
        self._blocks.append(create_block(kind))
        self._current = len(self._blocks) - 1
        self._refresh()
        self._status.set("Блок добавлен. При необходимости переключите его параметры справа.")

    def select_relative(self, direction: int) -> None:
        if not self._blocks:
            self._status.set("Сначала добавьте блок.")
            return
        self._current = (self._current + direction) % len(self._blocks)
        self._refresh()

    def move_current(self, direction: int) -> None:
        if not (0 <= self._current < len(self._blocks)):
            return
        target = self._current + direction
        if not 0 <= target < len(self._blocks):
            self._status.set("Блок уже находится на этом краю списка.")
            return
        self._blocks[self._current], self._blocks[target] = self._blocks[target], self._blocks[self._current]
        self._current = target
        self._refresh()
        self._status.set("Порядок блоков изменён.")

    def remove_current(self) -> None:
        if not (0 <= self._current < len(self._blocks)):
            return
        self._blocks.pop(self._current)
        self._current = min(self._current, len(self._blocks) - 1)
        self._refresh()
        self._status.set("Блок удалён. Остальные блоки сохранены.")

    def _refresh(self) -> None:
        total = len(self._blocks)
        if total:
            self._position.set(f"Блок {self._current + 1} из {total}")
        else:
            self._position.set("Пока нет блоков")

        for button, enabled in (
            (getattr(self, "_previous_button", None), total > 1),
            (getattr(self, "_next_button", None), total > 1),
            (getattr(self, "_up_button", None), self._current > 0),
            (getattr(self, "_down_button", None), 0 <= self._current < total - 1),
            (getattr(self, "_remove_button", None), total > 0),
        ):
            if button is not None:
                button.configure(state="normal" if enabled else "disabled")

        for child in self._fields_frame.winfo_children():
            child.destroy()
        self._field_buttons.clear()

        if 0 <= self._current < total:
            block = self._blocks[self._current]
            spec = next(item for item in block_specs() if item.kind == block.kind)
            self._block_title.configure(text=spec.title)
            self._block_description.configure(text=spec.description)
            for field_spec in spec.fields:
                value = block.values.get(field_spec.key, field_spec.default)
                button = ttk.Button(
                    self._fields_frame,
                    text=f"{field_spec.label}: {value}  ↻",
                    style="Joystick.TButton",
                    command=lambda key=field_spec.key: self._cycle_field(key),
                )
                self._bind_action_button(button)
                button.pack(fill="x", pady=4)
                self._field_buttons.append(button)
        else:
            self._block_title.configure(text="Пока ничего не выбрано")
            self._block_description.configure(
                text="Добавьте блок слева. Затем выберите его и настройте параметры крупными кнопками."
            )

        source = render_program(self._blocks)
        self._preview.configure(state="normal")
        self._preview.delete("1.0", "end")
        self._preview.insert("1.0", source or "# Добавьте первый блок слева.")
        self._preview.configure(state="disabled")

    def _cycle_field(self, key: str) -> None:
        if not (0 <= self._current < len(self._blocks)):
            return
        block = self._blocks[self._current]
        cycle_block_field(block, key, 1)
        self._refresh()
        self._status.set("Параметр изменён. Предпросмотр обновлён.")

    def toggle_scan(self) -> None:
        self._scan_enabled = not self._scan_enabled
        self._scan_button.configure(
            text="Остановить автосканирование" if self._scan_enabled else "Включить автосканирование"
        )
        if self._scan_job is not None:
            try:
                self.after_cancel(self._scan_job)
            except tk.TclError:
                pass
            self._scan_job = None
        if self._scan_enabled:
            self._status.set(
                "Автосканирование включено. Когда подсветка дойдёт до нужной кнопки, нажмите переключатель или кнопку A."
            )
            self._scan_tick()
        else:
            self._status.set("Автосканирование остановлено.")
            self._scan_button.focus_set()

    def _scan_tick(self) -> None:
        if not self._scan_enabled or not self.winfo_exists():
            return
        self._focus_step(1)
        self._scan_job = self.after(1200, self._scan_tick)

    def check_code(self) -> None:
        source = render_program(self._blocks)
        valid, message = validate_generated_source(source)
        self._status.set(
            message if valid else f"{message} Добавьте или настройте блоки, затем проверьте снова."
        )

    def insert_code(self) -> None:
        source = render_program(self._blocks)
        valid, message = validate_generated_source(source)
        if not valid:
            self._status.set(f"{message} Исправьте программу перед вставкой.")
            return
        try:
            self.on_insert(source)
        except Exception as error:
            self._status.set(f"Не удалось вставить код: {error}")
            return
        self.close()

    def close(self) -> None:
        if self._closed:
            return
        self._closed = True
        self._scan_enabled = False
        for job in (self._scan_job, self._poll_job):
            if job is not None:
                try:
                    self.after_cancel(job)
                except tk.TclError:
                    pass
        self._reader.close()
        if self.on_close is not None:
            self.on_close()
        self.destroy()
