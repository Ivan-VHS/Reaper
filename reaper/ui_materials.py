"""Native Tk drawing primitives for the Reaper Studio material system.

These controls are real widgets with keyboard and pointer behavior. The drawing
uses opaque, bounded layers rather than expensive or unsupported alpha effects.
"""
from __future__ import annotations

import tkinter as tk
from collections.abc import Mapping
from typing import Any, Callable

Palette = Mapping[str, str]

BUTTON_HEIGHT = 46
PANEL_INSET = 11


def mix_color(first: str, second: str, amount: float) -> str:
    """Blend two #RRGGBB colors with a bounded, deterministic amount."""
    if not isinstance(first, str) or not isinstance(second, str):
        raise ValueError("colors must be #RRGGBB strings")
    if len(first) != 7 or len(second) != 7 or first[0] != "#" or second[0] != "#":
        raise ValueError("colors must use #RRGGBB notation")
    if isinstance(amount, bool) or not isinstance(amount, (int, float)) or not 0.0 <= amount <= 1.0:
        raise ValueError("blend amount must be between 0 and 1")

    try:
        left = tuple(int(first[index:index + 2], 16) for index in (1, 3, 5))
        right = tuple(int(second[index:index + 2], 16) for index in (1, 3, 5))
    except ValueError as error:
        raise ValueError("colors must use hexadecimal RGB channels") from error

    channels = tuple(round(a + (b - a) * amount) for a, b in zip(left, right))
    return "#{:02X}{:02X}{:02X}".format(*channels)


def gradient_colors(start: str, end: str, steps: int) -> tuple[str, ...]:
    """Return inclusive vertical-gradient stops without zero-step division."""
    if isinstance(steps, bool) or not isinstance(steps, int) or not 2 <= steps <= 256:
        raise ValueError("gradient steps must be an integer between 2 and 256")
    return tuple(mix_color(start, end, index / (steps - 1)) for index in range(steps))


class HardwareButton(tk.Canvas):
    """A tactile, focusable command button with a real pressed/released state."""

    def __init__(
        self,
        master: tk.Misc,
        *,
        text: str,
        command: Callable[[], object],
        palette: Palette,
        width: int = 76,
        height: int = BUTTON_HEIGHT,
        variant: str = "standard",
    ) -> None:
        if variant not in {"standard", "primary", "danger"}:
            raise ValueError("button variant must be standard, primary or danger")
        if width < 52 or height < BUTTON_HEIGHT:
            raise ValueError("hardware buttons must be at least 52 × 46 pixels")
        super().__init__(
            master,
            width=width,
            height=height,
            background=palette.get("surface", "#17191C"),
            borderwidth=0,
            highlightthickness=0,
            takefocus=True,
            cursor="hand2",
        )
        self.label = str(text)
        self.command = command
        self.variant = variant
        self.palette = dict(palette)
        self._pressed = False
        self._hover = False
        self._focused = False
        self._inside = False

        self.bind("<ButtonPress-1>", self._on_press)
        self.bind("<ButtonRelease-1>", self._on_release)
        self.bind("<Enter>", self._on_enter)
        self.bind("<Leave>", self._on_leave)
        self.bind("<FocusIn>", self._on_focus_in)
        self.bind("<FocusOut>", self._on_focus_out)
        self.bind("<space>", self._on_key_press)
        self.bind("<Return>", self._on_key_press)
        self.bind("<KeyRelease-space>", self._on_key_release)
        self.bind("<KeyRelease-Return>", self._on_key_release)
        self.bind("<Configure>", self._on_configure, add="+")
        self._draw()

    def set_palette(self, palette: Palette) -> None:
        self.palette = dict(palette)
        self.configure(background=self.palette.get("surface", "#17191C"))
        self._draw()

    def _on_configure(self, _event: tk.Event) -> None:
        self._draw()

    def _on_press(self, event: tk.Event) -> str:
        self.focus_set()
        self._inside = True
        self._pressed = True
        self._draw()
        return "break"

    def _on_release(self, event: tk.Event) -> str:
        was_pressed = self._pressed
        self._inside = 0 <= event.x <= self.winfo_width() and 0 <= event.y <= self.winfo_height()
        self._pressed = False
        self._draw()
        if was_pressed and self._inside:
            self.command()
        return "break"

    def _on_enter(self, _event: tk.Event) -> None:
        self._hover = True
        self._inside = True
        self._draw()

    def _on_leave(self, _event: tk.Event) -> None:
        self._hover = False
        self._inside = False
        if self._pressed:
            self._pressed = False
        self._draw()

    def _on_focus_in(self, _event: tk.Event) -> None:
        self._focused = True
        self._draw()

    def _on_focus_out(self, _event: tk.Event) -> None:
        self._focused = False
        self._pressed = False
        self._draw()

    def _on_key_press(self, _event: tk.Event) -> str:
        if not self._pressed:
            self._pressed = True
            self._draw()
        return "break"

    def _on_key_release(self, _event: tk.Event) -> str:
        if self._pressed:
            self._pressed = False
            self._draw()
            self.command()
        return "break"

    def _draw(self) -> None:
        self.delete("all")
        width = max(self.winfo_width(), self.winfo_reqwidth())
        height = max(self.winfo_height(), self.winfo_reqheight())
        palette = self.palette
        shift = 2 if self._pressed else 0

        shadow = palette.get("metal_shadow", "#050608")
        edge = palette.get("metal_edge", "#56616A")
        highlight = palette.get("metal_highlight", "#86929A")
        lowlight = palette.get("metal_lowlight", "#0B0E11")
        text_color = palette.get("fg", "#F5F2EB")
        lamp = palette.get("metal_lamp", "#84929A")

        if self.variant == "primary":
            top = palette.get("signal_top", "#FFF1B8")
            bottom = palette.get("signal_bottom", palette.get("brand", "#FFE600"))
            text_color = palette.get("signal_ink", "#18150A")
            lamp = palette.get("signal_ink", "#18150A")
        elif self.variant == "danger":
            top = palette.get("danger_top", "#F2A29A")
            bottom = palette.get("danger_bottom", palette.get("error", "#B51A10"))
            text_color = palette.get("on_red", "#FFFFFF")
            lamp = palette.get("on_red", "#FFFFFF")
        else:
            top = palette.get("metal_top", "#394148")
            bottom = palette.get("metal_bottom", "#1B2025")

        if self._hover and not self._pressed:
            top = mix_color(top, "#FFFFFF", 0.09)
            bottom = mix_color(bottom, "#FFFFFF", 0.045)
        if self._pressed:
            top = mix_color(top, shadow, 0.25)
            bottom = mix_color(bottom, shadow, 0.10)

        self.create_rectangle(
            1, 3, width - 2, height - 1,
            fill=shadow, outline=shadow,
        )
        self.create_rectangle(
            1, 1 + shift, width - 2, height - 4 + shift,
            fill=edge, outline=shadow, width=1,
        )
        face_top = 3 + shift
        face_bottom = height - 6 + shift
        stops = gradient_colors(top, bottom, max(4, min(18, (face_bottom - face_top) // 2)))
        step_height = max(1, (face_bottom - face_top) / len(stops))
        for index, color in enumerate(stops):
            y1 = face_top + index * step_height
            y2 = min(face_bottom, face_top + (index + 1) * step_height + 1)
            self.create_rectangle(4, y1, width - 5, y2, fill=color, outline=color)

        self.create_line(4, face_top, width - 5, face_top, fill=highlight, width=1)
        self.create_line(4, face_top + 1, 4, face_bottom - 1, fill=highlight)
        self.create_line(5, face_bottom, width - 5, face_bottom, fill=lowlight, width=1)
        self.create_rectangle(4, face_top, width - 5, face_bottom, outline=lowlight, width=1)

        lamp_x = 12
        lamp_y = height // 2 + shift
        self.create_oval(
            lamp_x - 5, lamp_y - 5, lamp_x + 5, lamp_y + 5,
            fill=shadow, outline=lowlight,
        )
        self.create_oval(
            lamp_x - 3, lamp_y - 3, lamp_x + 3, lamp_y + 3,
            fill=lamp, outline=highlight if self.variant == "primary" else lamp,
        )
        if self.variant == "primary":
            self.create_oval(
                lamp_x - 1, lamp_y - 1, lamp_x + 1, lamp_y + 1,
                fill=palette.get("signal_top", "#FFF1B8"), outline="",
            )

        self.create_text(
            width // 2 + 5,
            height // 2 + shift,
            text=self.label,
            fill=text_color,
            font=("Segoe UI", 8, "bold"),
            anchor="center",
        )
        if self._focused:
            self.create_rectangle(
                2, 2, width - 3, height - 5,
                outline=palette.get("focus", "#FFE600"), width=2,
            )


class TactilePanel(tk.Frame):
    """A beveled, textured panel with an inset content frame."""

    def __init__(
        self,
        master: tk.Misc,
        *,
        palette: Palette,
        kind: str = "metal",
        inset: int = PANEL_INSET,
        content_background: str | None = None,
        **kwargs: Any,
    ) -> None:
        if kind not in {"metal", "glass", "recessed"}:
            raise ValueError("panel kind must be metal, glass or recessed")
        if isinstance(inset, bool) or not isinstance(inset, int) or not 7 <= inset <= 24:
            raise ValueError("panel inset must be between 7 and 24 pixels")

        self.palette = dict(palette)
        self.kind = kind
        self.inset = inset
        self._content_background = content_background
        super().__init__(
            master,
            background=self.palette.get("bg", "#050505"),
            borderwidth=0,
            highlightthickness=0,
            **kwargs,
        )
        self.canvas = tk.Canvas(
            self,
            background=self.palette.get("bg", "#050505"),
            borderwidth=0,
            highlightthickness=0,
            takefocus=False,
        )
        self.canvas.place(x=0, y=0, relwidth=1, relheight=1)
        self.content = tk.Frame(
            self,
            background=self._resolve_content_background(),
            borderwidth=0,
            highlightthickness=0,
        )
        self.content.place(
            x=inset,
            y=inset,
            relwidth=1,
            relheight=1,
            width=-2 * inset,
            height=-2 * inset,
        )
        self.bind("<Configure>", self._on_configure, add="+")
        self._draw()

    def _resolve_content_background(self) -> str:
        if self._content_background:
            return self._content_background
        if self.kind == "recessed":
            return self.palette.get("editor_bg", self.palette.get("surface_low", "#0D0E0F"))
        if self.kind == "glass":
            return self.palette.get("glass", self.palette.get("surface", "#17191C"))
        return self.palette.get("surface", "#17191C")

    def set_palette(self, palette: Palette) -> None:
        self.palette = dict(palette)
        background = self.palette.get("bg", "#050505")
        self.configure(background=background)
        self.canvas.configure(background=background)
        self.content.configure(background=self._resolve_content_background())
        self._draw()

    def _on_configure(self, _event: tk.Event) -> None:
        self._draw()

    def _draw(self) -> None:
        canvas = self.canvas
        canvas.delete("all")
        width = max(self.winfo_width(), self.winfo_reqwidth())
        height = max(self.winfo_height(), self.winfo_reqheight())
        if width < 30 or height < 30:
            return

        p = self.palette
        shadow = p.get("metal_shadow", "#050608")
        edge = p.get("metal_edge", "#56616A")
        highlight = p.get("metal_highlight", "#86929A")
        lowlight = p.get("metal_lowlight", "#0B0E11")

        canvas.create_rectangle(0, 0, width, height, fill=shadow, outline=shadow)
        if self.kind == "recessed":
            top = p.get("editor_rim", "#2D353B")
            bottom = p.get("editor_bg", p.get("surface_low", "#0D0E0F"))
        elif self.kind == "glass":
            top = p.get("glass_top", "#34444F")
            bottom = p.get("glass_bottom", p.get("glass", "#23313B"))
        else:
            top = p.get("metal_top", "#394148")
            bottom = p.get("metal_bottom", "#1B2025")

        canvas.create_rectangle(1, 1, width - 2, height - 3, fill=edge, outline=shadow)
        stops = gradient_colors(top, bottom, max(5, min(28, height // 18)))
        step_height = max(1, (height - 8) / len(stops))
        for index, color in enumerate(stops):
            y1 = 4 + index * step_height
            y2 = min(height - 6, 4 + (index + 1) * step_height + 1)
            canvas.create_rectangle(4, y1, width - 5, y2, fill=color, outline=color)

        canvas.create_line(4, 4, width - 5, 4, fill=highlight, width=1)
        canvas.create_line(4, 4, 4, height - 6, fill=highlight, width=1)
        canvas.create_line(5, height - 6, width - 5, height - 6, fill=lowlight, width=2)
        canvas.create_line(width - 5, 5, width - 5, height - 6, fill=lowlight, width=1)

        if self.kind == "metal":
            grain_a = mix_color(top, bottom, 0.28)
            grain_b = mix_color(top, bottom, 0.62)
            for row in range(8, min(22, height - 8), 3):
                canvas.create_line(8, row, width - 9, row, fill=grain_a if row % 2 else grain_b)
        elif self.kind == "glass":
            glint = mix_color(top, p.get("glass_glint", "#A7C6D1"), 0.16)
            canvas.create_polygon(
                8, 7, width * 0.68, 7, width * 0.56, 12, 8, 12,
                fill=glint, outline="",
            )
            canvas.create_line(8, 14, width - 9, 14, fill=p.get("glass_border", highlight))

        if self.kind != "recessed" and width > 140 and height > 90:
            self._draw_fasteners(width, height, edge, highlight, shadow)

        if self.kind == "recessed":
            canvas.create_rectangle(
                self.inset - 3, self.inset - 3,
                width - self.inset + 2, height - self.inset + 2,
                outline=lowlight, width=2,
            )
            canvas.create_line(
                self.inset - 2, self.inset - 2,
                width - self.inset + 1, self.inset - 2,
                fill=highlight,
            )

    def _draw_fasteners(self, width: int, height: int, face: str, highlight: str, shadow: str) -> None:
        radius = 2
        for x, y in (
            (7, 7), (width - 8, 7),
            (7, height - 8), (width - 8, height - 8),
        ):
            self.canvas.create_oval(
                x - radius, y - radius, x + radius, y + radius,
                fill=face, outline=shadow,
            )
            self.canvas.create_line(x - 1, y + 1, x + 1, y - 1, fill=highlight, width=1)
