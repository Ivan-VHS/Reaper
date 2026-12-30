"""Reaper2 desktop catalog and installer UI."""
from __future__ import annotations

import os
import queue
import subprocess
import sys
import threading
import tkinter as tk
from tkinter import messagebox, ttk
from pathlib import Path
from typing import Any, Callable

from .reaper2 import Reaper2Error, Reaper2Installer
from .ui_theme import apply_studio_surface, fit_studio_window, studio_font


PALETTE = {
    "background": "#F2F5FA",
    "sidebar": "#FFFFFF",
    "surface": "#FFFFFF",
    "card": "#FFFFFF",
    "card_hover": "#E6EFFF",
    "text": "#17243A",
    "muted": "#64748B",
    "line": "#D9E2EF",
    "accent": "#175FE8",
    "accent_text": "#FFFFFF",
    "good": "#167A4A",
    "warning": "#865300",
}


class Reaper2Launcher(tk.Tk):
    def __init__(self, root: str | Path | None = None) -> None:
        super().__init__()
        self.installer = Reaper2Installer(root)
        apply_studio_surface(self)
        self.title("Reaper Catalog")
        fit_studio_window(self, preferred_width=1440, preferred_height=900,
                          min_width=900, min_height=560, aspect_ratio=16 / 9)
        self.configure(background=PALETTE["background"])
        self._page = "catalog"
        self._query = tk.StringVar()
        self._category = tk.StringVar(value="Все категории")
        self._selected: dict[str, tk.BooleanVar] = {}
        self._busy = False
        self._jobs: queue.Queue[tuple[str, Any]] = queue.Queue()
        self._package_rows: list[dict[str, Any]] = []
        self._action_buttons: list[tk.Button] = []

        self._configure_styles()
        self._build_shell()
        self._refresh()
        self.after(120, self._drain_jobs)

    def _configure_styles(self) -> None:
        style = ttk.Style(self)
        try:
            style.theme_use("clam")
        except tk.TclError:
            pass
        style.configure(
            "Reaper2.TCombobox",
            fieldbackground=PALETTE["surface"],
            background=PALETTE["surface"],
            foreground=PALETTE["text"],
            arrowcolor=PALETTE["accent"],
            bordercolor=PALETTE["line"],
            lightcolor=PALETTE["line"],
            darkcolor=PALETTE["line"],
        )
        style.map(
            "Reaper2.TCombobox",
            fieldbackground=[("readonly", PALETTE["surface"])],
            foreground=[("readonly", PALETTE["text"])],
        )
        style.configure(
            "Reaper2.Vertical.TScrollbar",
            background=PALETTE["surface"],
            troughcolor=PALETTE["background"],
            bordercolor=PALETTE["background"],
            arrowcolor=PALETTE["muted"],
        )

    def _build_shell(self) -> None:
        shell = tk.Frame(self, background=PALETTE["background"])
        shell.pack(fill="both", expand=True)

        sidebar = tk.Frame(shell, width=224, background=PALETTE["sidebar"])
        sidebar.pack(side="left", fill="y")
        sidebar.pack_propagate(False)

        brand = tk.Frame(sidebar, background=PALETTE["sidebar"], padx=22, pady=25)
        brand.pack(fill="x")
        tk.Label(
            brand, text="Reaper2", background=PALETTE["sidebar"],
            foreground=PALETTE["text"], font=studio_font(self, "ui", 22, "bold"),
        ).pack(anchor="w")
        tk.Label(
            brand, text="ECOSYSTEM CLIENT", background=PALETTE["sidebar"],
            foreground=PALETTE["accent"], font=studio_font(self, "ui", 8, "bold"),
        ).pack(anchor="w", pady=(3, 0))
        tk.Frame(sidebar, background=PALETTE["accent"], height=2).pack(fill="x", padx=22, pady=(0, 20))

        self._nav_button(sidebar, "Каталог", "catalog")
        self._nav_button(sidebar, "Установлено", "installed")

        tk.Frame(sidebar, background=PALETTE["sidebar"]).pack(fill="both", expand=True)
        tk.Label(
            sidebar, text="REAPER ECOSYSTEM", background=PALETTE["sidebar"],
            foreground=PALETTE["muted"], font=studio_font(self, "ui", 8, "bold"),
        ).pack(anchor="w", padx=22, pady=(14, 5))
        tk.Button(
            sidebar, text="Открыть Clo Reaper Studio", command=self._launch_studio,
            background=PALETTE["accent"], foreground=PALETTE["accent_text"],
            activebackground="#0F4FCC", activeforeground=PALETTE["accent_text"],
            relief="flat", bd=0, cursor="hand2", padx=12, pady=10,
            font=studio_font(self, "ui", 9, "bold"),
        ).pack(fill="x", padx=18, pady=(0, 18))

        main = tk.Frame(shell, background=PALETTE["background"])
        main.pack(side="left", fill="both", expand=True)

        top = tk.Frame(main, background=PALETTE["background"], padx=28, pady=24)
        top.pack(fill="x")
        title_area = tk.Frame(top, background=PALETTE["background"])
        title_area.pack(side="left", fill="x", expand=True)
        self.page_title = tk.Label(
            title_area, text="Каталог программ", background=PALETTE["background"],
            foreground=PALETTE["text"], font=studio_font(self, "ui", 21, "bold"),
        )
        self.page_title.pack(anchor="w")
        self.page_subtitle = tk.Label(
            title_area, text="Выбирайте компоненты экосистемы и собирайте собственную установку.",
            background=PALETTE["background"], foreground=PALETTE["muted"],
            font=studio_font(self, "ui", 9),
        )
        self.page_subtitle.pack(anchor="w", pady=(5, 0))

        self.search = tk.Entry(
            top, textvariable=self._query, width=24, relief="flat",
            background=PALETTE["surface"], foreground=PALETTE["text"],
            insertbackground=PALETTE["accent"], highlightthickness=1,
            highlightbackground=PALETTE["line"], highlightcolor=PALETTE["accent"],
            font=studio_font(self, "ui", 9),
        )
        self.search.pack(side="right", padx=(12, 0), ipady=8, ipadx=7)
        self._query.trace_add("write", lambda *_: self._render_cards())

        self.category_box = ttk.Combobox(
            top, textvariable=self._category, state="readonly", width=21,
            style="Reaper2.TCombobox", values=("Все категории",),
        )
        self.category_box.pack(side="right", ipady=4)
        self.category_box.bind("<<ComboboxSelected>>", lambda _event: self._render_cards())

        tk.Frame(main, background=PALETTE["line"], height=1).pack(fill="x", padx=28)
        self.cards_host = tk.Frame(main, background=PALETTE["background"])
        self.cards_host.pack(fill="both", expand=True, padx=24, pady=(16, 10))

        footer = tk.Frame(main, background=PALETTE["sidebar"], padx=24, pady=13)
        footer.pack(fill="x", side="bottom")
        self.status_text = tk.StringVar(value="Reaper2 готов")
        tk.Label(
            footer, textvariable=self.status_text, background=PALETTE["sidebar"],
            foreground=PALETTE["muted"], font=studio_font(self, "ui", 9),
        ).pack(side="left")
        self.install_button = tk.Button(
            footer, text="УСТАНОВИТЬ ВЫБРАННОЕ", command=self._install_selected,
            background=PALETTE["accent"], foreground=PALETTE["accent_text"],
            activebackground="#0F4FCC", activeforeground=PALETTE["accent_text"],
            relief="flat", bd=0, cursor="hand2", padx=18, pady=10,
            font=studio_font(self, "ui", 9, "bold"),
        )
        self.install_button.pack(side="right")

    def _nav_button(self, parent: tk.Widget, label: str, page: str) -> None:
        tk.Button(
            parent, text=label, anchor="w", command=lambda: self._show_page(page),
            background=PALETTE["sidebar"], foreground=PALETTE["text"],
            activebackground=PALETTE["card"], activeforeground=PALETTE["accent"],
            relief="flat", bd=0, cursor="hand2", padx=24, pady=13,
            font=studio_font(self, "ui", 10),
        ).pack(fill="x")

    def _show_page(self, page: str) -> None:
        self._page = page
        if page == "installed":
            self.page_title.configure(text="Установленные программы")
            self.page_subtitle.configure(text="Управляйте подключёнными компонентами и локальными исходниками.")
        else:
            self.page_title.configure(text="Каталог программ")
            self.page_subtitle.configure(text="Выбирайте компоненты экосистемы и собирайте собственную установку.")
        self._refresh()

    def _refresh(self) -> None:
        try:
            self._package_rows = self.installer.catalog()
            categories = ["Все категории"] + sorted({str(item["category"]) for item in self._package_rows})
            self.category_box.configure(values=categories)
            if self._category.get() not in categories:
                self._category.set("Все категории")
            installed_count = sum(1 for item in self._package_rows if item["installed"])
            self.status_text.set(
                f"{installed_count} компонентов подключено · {len(self._package_rows)} доступно"
            )
            self.install_button.configure(
                state="disabled" if self._busy or self._page == "installed" else "normal"
            )
            self._render_cards()
        except (Reaper2Error, OSError) as error:
            self.status_text.set(f"Ошибка каталога: {error}")
            messagebox.showerror("Reaper2", str(error), parent=self)

    def _render_cards(self) -> None:
        self._action_buttons = []
        for child in self.cards_host.winfo_children():
            child.destroy()

        query = self._query.get().strip().casefold()
        category = self._category.get()
        rows = [
            item for item in self._package_rows
            if (self._page != "installed" or item["installed"])
            and (category == "Все категории" or item["category"] == category)
            and (
                not query
                or query in item["title"].casefold()
                or query in item["description"].casefold()
                or query in item["id"].casefold()
            )
        ]

        canvas = tk.Canvas(
            self.cards_host, background=PALETTE["background"],
            highlightthickness=0, bd=0,
        )
        scrollbar = ttk.Scrollbar(
            self.cards_host, orient="vertical", command=canvas.yview,
            style="Reaper2.Vertical.TScrollbar",
        )
        canvas.configure(yscrollcommand=scrollbar.set)
        scrollbar.pack(side="right", fill="y")
        canvas.pack(side="left", fill="both", expand=True)
        inner = tk.Frame(canvas, background=PALETTE["background"])
        window_id = canvas.create_window((0, 0), window=inner, anchor="nw")

        inner.bind("<Configure>", lambda _event: canvas.configure(scrollregion=canvas.bbox("all")))
        canvas.bind("<Configure>", lambda event: canvas.itemconfigure(window_id, width=event.width))
        canvas.bind_all("<MouseWheel>", lambda event: canvas.yview_scroll(int(-event.delta / 120), "units"))

        if not rows:
            tk.Label(
                inner, text="Ничего не найдено", background=PALETTE["background"],
                foreground=PALETTE["muted"], font=studio_font(self, "ui", 12),
            ).pack(anchor="w", padx=18, pady=28)
            return

        for index, item in enumerate(rows):
            card = self._create_card(inner, item)
            card.grid(row=index // 2, column=index % 2, sticky="nsew", padx=8, pady=8)
        inner.grid_columnconfigure(0, weight=1, uniform="reaper2-cards")
        inner.grid_columnconfigure(1, weight=1, uniform="reaper2-cards")

    def _create_card(self, parent: tk.Widget, item: dict[str, Any]) -> tk.Frame:
        card = tk.Frame(
            parent, background=PALETTE["card"],
            highlightthickness=1, highlightbackground=PALETTE["line"],
            padx=16, pady=15,
        )
        heading = tk.Frame(card, background=PALETTE["card"])
        heading.pack(fill="x")
        selected = self._selected.get(item["id"])
        if selected is None:
            selected = tk.BooleanVar(value=False)
            self._selected[item["id"]] = selected
        tk.Checkbutton(
            heading, variable=selected, background=PALETTE["card"],
            activebackground=PALETTE["card"], selectcolor=PALETTE["surface"],
            foreground=PALETTE["text"], activeforeground=PALETTE["text"],
            relief="flat", bd=0, cursor="hand2",
            state="normal" if self._page == "catalog" and not item["installed"] else "disabled",
        ).pack(side="right")

        kind = "ИСХОДНИКИ GIT" if item["kind"] == "source" else "ВСТРОЕННЫЙ КОМПОНЕНТ"
        tk.Label(
            heading, text=kind, background=PALETTE["card"],
            foreground=PALETTE["accent"], font=studio_font(self, "ui", 7, "bold"),
        ).pack(side="left")
        tk.Label(
            card, text=item["title"], background=PALETTE["card"],
            foreground=PALETTE["text"], font=studio_font(self, "ui", 14, "bold"),
        ).pack(anchor="w", pady=(9, 4))
        tk.Label(
            card, text=item["description"], background=PALETTE["card"],
            foreground=PALETTE["muted"], font=studio_font(self, "ui", 9),
            justify="left", wraplength=400, anchor="w",
        ).pack(fill="x", anchor="w")
        meta = f"{item['category']}  ·  {item.get('version', '')}"
        if item["kind"] == "source":
            meta += f"  ·  {item['commit'][:10]}"
        tk.Label(
            card, text=meta, background=PALETTE["card"],
            foreground=PALETTE["muted"], font=studio_font(self, "ui", 8),
        ).pack(anchor="w", pady=(12, 11))

        actions = tk.Frame(card, background=PALETTE["card"])
        actions.pack(fill="x")
        if item["installed"]:
            if item["kind"] == "source":
                self._action_button(actions, "ОТКРЫТЬ ПАПКУ", lambda p=item: self._open_source(p), primary=True)
                self._action_button(actions, "ОБНОВИТЬ", lambda p=item: self._update_package(p), primary=False)
            elif item["id"] == "reaper-studio":
                self._action_button(actions, "ЗАПУСТИТЬ", self._launch_studio, primary=True)
            else:
                self._action_button(actions, "ПОДКЛЮЧЕНО", lambda: None, primary=True, enabled=False)
            self._action_button(actions, "УДАЛИТЬ", lambda p=item: self._remove_package(p), primary=False)
            state = "Исходники установлены" if item["kind"] == "source" else "Компонент подключён"
            color = PALETTE["good"]
        else:
            label = "УСТАНОВИТЬ ИСХОДНИКИ" if item["kind"] == "source" else "ПОДКЛЮЧИТЬ"
            self._action_button(actions, label, lambda p=item: self._install_one(p), primary=True)
            state = "Доступно для установки"
            color = PALETTE["warning"]
        tk.Label(
            actions, text=state, background=PALETTE["card"],
            foreground=color, font=studio_font(self, "ui", 8),
        ).pack(side="right", padx=(8, 0))
        return card

    def _action_button(
        self,
        parent: tk.Widget,
        label: str,
        command: Callable[[], None],
        *,
        primary: bool,
        enabled: bool = True,
    ) -> None:
        button = tk.Button(
            parent, text=label, command=command,
            background=PALETTE["accent"] if primary else PALETTE["surface"],
            foreground=PALETTE["accent_text"] if primary else PALETTE["muted"],
            activebackground="#0F4FCC" if primary else PALETTE["card_hover"],
            activeforeground=PALETTE["accent_text"] if primary else PALETTE["text"],
            disabledforeground=PALETTE["muted"],
            state="normal" if enabled and not self._busy else "disabled",
            relief="flat", bd=0, cursor="hand2", padx=12, pady=8,
            font=studio_font(self, "ui", 8, "bold"),
        )
        button.pack(side="left", padx=(0, 6))
        self._action_buttons.append(button)

    def _install_one(self, item: dict[str, Any]) -> None:
        self._run_job(
            f"Установка {item['title']}",
            lambda: self.installer.install_many([item["id"]]),
        )

    def _install_selected(self) -> None:
        selected = [
            item["id"] for item in self._package_rows
            if self._selected.get(item["id"]) is not None
            and self._selected[item["id"]].get()
            and not item["installed"]
        ]
        if not selected:
            self.status_text.set("Сначала выберите компоненты для установки")
            return
        self._run_job(
            f"Установка {len(selected)} компонентов",
            lambda: self.installer.install_many(selected),
        )

    def _update_package(self, item: dict[str, Any]) -> None:
        self._run_job(
            f"Обновление {item['title']}",
            lambda: self.installer.update([item["id"]]),
        )

    def _remove_package(self, item: dict[str, Any]) -> None:
        action = "удалить исходники" if item["kind"] == "source" else "отключить компонент"
        if not messagebox.askyesno("Reaper2", f"Точно {action}: {item['title']}?", parent=self):
            return
        self._run_job(
            f"Удаление {item['title']}",
            lambda: self.installer.uninstall(item["id"]),
        )

    def _open_source(self, item: dict[str, Any]) -> None:
        source = self.installer.sources_dir / item["id"]
        try:
            resolved = source.resolve(strict=True)
            if source.is_symlink() or resolved.parent != self.installer.sources_dir.resolve(strict=True):
                raise Reaper2Error("source path is not inside the managed Reaper2 directory")
            if os.name == "nt":
                os.startfile(str(resolved))  # type: ignore[attr-defined]
            elif sys.platform == "darwin":
                subprocess.Popen(["open", str(resolved)])
            else:
                subprocess.Popen(["xdg-open", str(resolved)])
        except (OSError, Reaper2Error) as error:
            messagebox.showerror("Reaper2", str(error), parent=self)

    def _launch_studio(self) -> None:
        try:
            installed = self.installer.installed()
            if "reaper-studio" not in installed:
                self.status_text.set("Сначала подключите Clo Reaper Studio в каталоге")
                return
            subprocess.Popen([sys.executable, "-m", "reaper.desktop"])
        except OSError as error:
            messagebox.showerror("Reaper2", str(error), parent=self)

    def _run_job(self, label: str, action: Callable[[], Any]) -> None:
        if self._busy:
            return
        self._busy = True
        self.install_button.configure(state="disabled")
        for button in self._action_buttons:
            button.configure(state="disabled")
        self.status_text.set(label + "…")

        def worker() -> None:
            try:
                result = action()
            except Exception as error:
                self._jobs.put(("error", str(error)))
            else:
                self._jobs.put(("success", result))

        threading.Thread(target=worker, name="reaper2-installer", daemon=True).start()

    def _drain_jobs(self) -> None:
        try:
            while True:
                kind, payload = self._jobs.get_nowait()
                self._busy = False
                if kind == "error":
                    self.status_text.set("Операция завершилась с ошибкой")
                    messagebox.showerror("Reaper2", str(payload), parent=self)
                else:
                    self.status_text.set("Операция завершена")
                self._refresh()
        except queue.Empty:
            pass
        if self.winfo_exists():
            self.after(120, self._drain_jobs)


def main(root: str | Path | None = None) -> int:
    try:
        Reaper2Launcher(root).mainloop()
    except (Reaper2Error, tk.TclError, OSError) as error:
        print(f"Reaper2: {error}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
