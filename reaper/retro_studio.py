"""Native Tk workbench for Reaper Retro."""
from __future__ import annotations

from .ui_theme import apply_studio_surface, fit_studio_window, studio_font
import time
import tkinter as tk
from pathlib import Path
from typing import Callable
from tkinter import filedialog, messagebox, ttk
from reaper.retro import CHIP8_HEIGHT, CHIP8_WIDTH, SYSTEMS, RetroError, RetroLibrary, RetroSession

KEY_MAP = {"1":1,"2":2,"3":3,"4":12,"q":4,"w":5,"e":6,"r":13,
           "a":7,"s":8,"d":9,"f":14,"z":10,"x":0,"c":11,"v":15}


class RetroStudioWindow(tk.Frame):
    """Focused native frontend; guest CPU work is split into bounded UI ticks."""
    def __init__(self, master: tk.Misc, *, on_close: Callable[[], None] | None = None) -> None:
        super().__init__(master)
        apply_studio_surface(self)
        self.title("Reaper Retro · Game Workbench")
        fit_studio_window(self, preferred_width=1440, preferred_height=900,
                          min_width=900, min_height=560, aspect_ratio=16 / 9)
        self.transient(master)
        self._session: RetroSession | None = None
        self._library: RetroLibrary | None = None
        self._running = False
        self._frame_job: str | None = None
        self._rom_path: Path | None = None
        self._held_keys: set[str] = set()
        self._timer_accumulator = 0.0
        self._last_tick = time.perf_counter()
        self._image: tk.PhotoImage | None = None
        self._scaled_image: tk.PhotoImage | None = None
        self._library_error = ""
        try:
            self._library = RetroLibrary()
            self._session = self._library.create_session()
        except RetroError as error:
            self._library_error = str(error)
        self._build_shell()
        self._populate_platforms()
        self._refresh()
        self.bind("<KeyPress>", self._key_down)
        self.bind("<KeyRelease>", self._key_up)
        self.after(16, self._tick)

    def _build_shell(self) -> None:
        palette = getattr(self, "_studio_palette", {})
        self.configure(background=palette.get("bg", "#F2F5FA"))
        top = ttk.Frame(self, padding=(14,12)); top.pack(fill="x")
        ttk.Label(top, text="REAPER RETRO", font=studio_font(self, "heading",16)).pack(side="left")
        ttk.Label(top, text="NATIVE GAME WORKBENCH / ABI 1", foreground=palette.get("muted", "#64748B")).pack(side="left",padx=14)
        ttk.Button(top,text="Открыть ROM…",command=self.open_rom).pack(side="right")
        ttk.Button(top,text="Сброс",command=self.reset).pack(side="right",padx=6)
        self._play=ttk.Button(top,text="▶ Запустить",command=self.toggle_run); self._play.pack(side="right",padx=6)
        panes=ttk.Panedwindow(self,orient="horizontal"); panes.pack(fill="both",expand=True,padx=12,pady=(0,10))
        left,center,right=ttk.Frame(panes,padding=8),ttk.Frame(panes,padding=8),ttk.Frame(panes,padding=8)
        panes.add(left,weight=1); panes.add(center,weight=4); panes.add(right,weight=2)
        ttk.Label(left,text="ПЛАТФОРМЫ",font=studio_font(self, "heading",10)).pack(anchor="w",pady=(0,8))
        self._systems=ttk.Treeview(left,show="tree",selectmode="browse",height=18); self._systems.pack(fill="both",expand=True)
        self._systems.bind("<<TreeviewSelect>>",self._select_platform)
        heading=ttk.Frame(center); heading.pack(fill="x",pady=(0,8))
        self._title=tk.StringVar(value="Нет загруженной игры"); ttk.Label(heading,textvariable=self._title,font=studio_font(self, "heading",11)).pack(side="left")
        self._state=tk.StringVar(value="ОЖИДАНИЕ ROM"); ttk.Label(heading,textvariable=self._state,foreground="#84909d").pack(side="right")
        self._screen=tk.Canvas(center,background="#050608",highlightthickness=1,highlightbackground=palette.get("border", "#D9E2EF"),takefocus=True)
        self._screen.pack(fill="both",expand=True); self._screen.bind("<Configure>",lambda _e:self._render()); self._screen.bind("<Button-1>",lambda _e:self._screen.focus_set())
        controls=ttk.Frame(center,padding=(0,8,0,0)); controls.pack(fill="x")
        ttk.Label(controls,text="Клавиатура CHIP-8: 1234 / QWER / ASDF / ZXCV",foreground="#84909d").pack(side="left")
        ttk.Button(controls,text="Шаг",command=self.step).pack(side="right")
        ttk.Label(right,text="СОСТОЯНИЕ МАШИНЫ",font=studio_font(self, "heading",10)).pack(anchor="w",pady=(0,8))
        self._rom_info=tk.StringVar(value="ROM: —"); self._profile_info=tk.StringVar(value="Профиль: CHIP-8")
        self._stats=tk.StringVar(value="CPU: —\nPC: —\nI: —\nStack: —\nDT / ST: —")
        ttk.Label(right,textvariable=self._rom_info,wraplength=240).pack(anchor="w",pady=3)
        ttk.Label(right,textvariable=self._profile_info,wraplength=240).pack(anchor="w",pady=3)
        ttk.Separator(right).pack(fill="x",pady=8)
        ttk.Label(right,text="РЕГИСТРЫ",font=studio_font(self, "heading",9)).pack(anchor="w")
        self._registers=tk.Text(right,height=12,width=25,relief="flat",wrap="none",font=(getattr(self, "_studio_fonts", {}).get("mono", "TkFixedFont"), 9),state="disabled")
        self._registers.pack(fill="both",expand=True,pady=(5,8))
        ttk.Label(right,textvariable=self._stats,foreground="#84909d",justify="left").pack(anchor="w")
        footer=ttk.Frame(self,padding=(14,7)); footer.pack(fill="x")
        self._status=tk.StringVar(value="CHIP-8 готов к загрузке ROM." if self._session else self._library_error)
        ttk.Label(footer,textvariable=self._status,foreground="#84909d",wraplength=1000).pack(anchor="w")
        if self._session is None: self._play.configure(state="disabled")
        self._image=tk.PhotoImage(width=CHIP8_WIDTH,height=CHIP8_HEIGHT)

    def _populate_platforms(self) -> None:
        for system in SYSTEMS:
            state={"ready":"ГОТОВО","planned":"В ПЛАНЕ","external":"ВНЕШНИЙ ХОСТ"}[system["state"]]
            self._systems.insert("","end",iid=system["id"],text=f"{system['name']} · {state}")
        self._systems.selection_set("chip8"); self._systems.focus("chip8")
        self._systems.tag_configure("ready",foreground="#1f8a52"); self._systems.item("chip8",tags=("ready",))

    def _select_platform(self,_event:tk.Event|None=None)->None:
        selected=self._systems.selection()
        item=next((x for x in SYSTEMS if selected and x["id"]==selected[0]),None)
        if item is None:return
        self._profile_info.set(f"Профиль: {item['name']}\nСтатус: {item['state']}")
        self._status.set("CHIP-8 — действующий нативный C17 профиль." if item["id"]=="chip8" else
            f"{item['detail']}. Ядро пока не подключено; этот ROM не будет ошибочно запущен как другой формат.")

    def open_rom(self)->None:
        name=filedialog.askopenfilename(parent=self,title="Открыть ROM",
            filetypes=(("CHIP-8 images","*.ch8 *.c8"),("Все ROM-кандидаты","*.ch8 *.c8 *.gb *.gbc *.nes *.sfc *.sms *.md *.a26 *.gba *.rom")))
        if not name:return
        path=Path(name)
        if path.suffix.casefold() not in {".ch8",".c8"}:
            messagebox.showinfo("Профиль ещё не реализован","Сейчас исполняются только CHIP-8 .ch8/.c8 образы. Другие платформы находятся в каталоге со статусом «в плане».",parent=self); return
        if self._session is None:
            messagebox.showerror("Reaper Retro",self._library_error,parent=self); return
        try:self._session.load_file(path)
        except (OSError,RetroError) as error:
            messagebox.showerror("Не удалось открыть ROM",str(error),parent=self); self._status.set(str(error)); return
        self._rom_path=path; self._running=False; self._play.configure(text="▶ Запустить")
        self._title.set(path.stem); self._rom_info.set(f"ROM: {path.name}\nРазмер: {path.stat().st_size:,} байт")
        self._systems.selection_set("chip8"); self._state.set("CHIP-8 · PAUSED")
        self._status.set("ROM загружен в нативное ядро. Нажмите «Запустить» или «Шаг»."); self._refresh()

    def toggle_run(self)->None:
        if self._session is None or self._session.rom_name is None:
            self._status.set("Сначала откройте CHIP-8 ROM (.ch8/.c8)."); return
        self._running=not self._running; self._play.configure(text="Ⅱ Пауза" if self._running else "▶ Запустить")
        self._state.set("CHIP-8 · RUNNING" if self._running else "CHIP-8 · PAUSED"); self._screen.focus_set()

    def step(self)->None:
        if self._session is None or self._session.rom_name is None:
            self._status.set("Нет загруженной игры."); return
        self._running=False; self._play.configure(text="▶ Запустить")
        try:
            result=self._session.step(); self._status.set(f"Шаг: opcode 0x{result.opcode:04X}")
        except RetroError as error:self._status.set(str(error))
        self._refresh()

    def reset(self)->None:
        if self._session is None:return
        if self._rom_path is None:
            self._session.reset(); self._status.set("Машина сброшена; загрузите ROM.")
        else:
            try:self._session.load_file(self._rom_path)
            except (OSError,RetroError) as error:self._status.set(f"Не удалось перечитать ROM: {error}"); return
            self._status.set("Машина сброшена к начальному состоянию ROM.")
        self._running=False; self._play.configure(text="▶ Запустить"); self._state.set("CHIP-8 · PAUSED"); self._refresh()

    def _key_down(self,event:tk.Event)->None:
        key=str(event.keysym).casefold(); mapped=KEY_MAP.get(key)
        if mapped is not None and self._session is not None and key not in self._held_keys:
            self._held_keys.add(key)
            try:self._session.set_key(mapped,True)
            except RetroError as error:self._status.set(str(error))

    def _key_up(self,event:tk.Event)->None:
        key=str(event.keysym).casefold(); mapped=KEY_MAP.get(key); self._held_keys.discard(key)
        if mapped is not None and self._session is not None:
            try:self._session.set_key(mapped,False)
            except RetroError as error:self._status.set(str(error))

    def _tick(self)->None:
        if not self.winfo_exists():return
        now=time.perf_counter(); elapsed=min(max(now-self._last_tick,0.0),0.25); self._last_tick=now
        if self._running and self._session is not None:
            try:
                result=self._session.run_cycles(9); self._timer_accumulator+=elapsed
                ticks=int(self._timer_accumulator*60.0)
                if ticks:self._session.advance_timers(ticks); self._timer_accumulator-=ticks/60.0
                if result.halted:
                    self._running=False; self._play.configure(text="▶ Запустить"); self._state.set("CHIP-8 · HALTED")
                self._refresh()
            except RetroError as error:
                self._running=False; self._play.configure(text="▶ Запустить"); self._state.set("CHIP-8 · FAULT"); self._status.set(f"Остановка ядра: {error}")
        self._frame_job=self.after(16,self._tick)

    def _render(self)->None:
        if self._screen is None or self._image is None:return
        pixels=bytes(CHIP8_WIDTH*CHIP8_HEIGHT)
        if self._session is not None and self._session.rom_name is not None:
            try:pixels=self._session.framebuffer()
            except RetroError as error:self._status.set(str(error)); return
        for row in range(CHIP8_HEIGHT):
            line=" ".join("#f2f2e8" if pixels[row*CHIP8_WIDTH+col] else "#11151a" for col in range(CHIP8_WIDTH))
            self._image.put("{"+line+"}",to=(0,row))
        self._scaled_image=self._image.zoom(8,8); self._screen.delete("retro-frame")
        self._screen.create_image(max(1,self._screen.winfo_width()//2),max(1,self._screen.winfo_height()//2),
            image=self._scaled_image,anchor="center",tags=("retro-frame",))

    def _refresh(self)->None:
        self._render()
        if self._session is None or self._session.rom_name is None:
            text=" ".join(f"V{i:X}  —" for i in range(16)); self._stats.set("CPU: —\nPC: —\nI: —\nStack: —\nDT / ST: —")
        else:
            info=self._session.debug_info()
            text="\n".join(f"V{i:X}  {info.registers[i]:02X}" for i in range(16))
            self._stats.set(f"CPU: {info.total_instructions:,} инструкций\nPC: 0x{info.pc:03X}  I: 0x{info.index:03X}\nStack: {info.stack_depth}/16\nDT / ST: {info.delay_timer} / {info.sound_timer}")
        self._registers.configure(state="normal"); self._registers.delete("1.0","end")
        self._registers.insert("1.0",text); self._registers.configure(state="disabled")

    def _close(self)->None:
        self._running=False
        if self._frame_job is not None:
            try:self.after_cancel(self._frame_job)
            except tk.TclError:pass
        if self._session is not None:self._session.close(); self._session=None
        if self.on_close is not None:
            self.on_close()
        self.destroy()


def main()->int:
    from reaper.desktop import ReaperStudio
    root=ReaperStudio()
    root.after_idle(root.show_retro_studio)
    root.mainloop()
    return 0


if __name__=="__main__":
    raise SystemExit(main())
