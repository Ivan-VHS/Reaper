"""Cross-platform desktop window geometry and focus helpers.

The geometry functions are pure and use Tk's virtual-root coordinate space.
They deliberately avoid platform-specific window-manager calls so the same
placement contract is testable on Windows, macOS and Linux.
"""
from __future__ import annotations

from dataclasses import dataclass
import tkinter as tk


@dataclass(frozen=True, slots=True)
class Rect:
    x: int
    y: int
    width: int
    height: int

    @property
    def right(self) -> int:
        return self.x + self.width

    @property
    def bottom(self) -> int:
        return self.y + self.height


def place_popup(
    anchor: tuple[int, int],
    requested_size: tuple[int, int],
    work_area: Rect,
    *,
    gap: int = 12,
    prefer_below: bool = True,
    center_horizontally: bool = False,
) -> Rect:
    """Place a popup, flip it when needed, and clamp it to the work area."""
    values = (*anchor, *requested_size, work_area.x, work_area.y,
              work_area.width, work_area.height, gap)
    if any(isinstance(value, bool) or not isinstance(value, int) for value in values):
        raise TypeError("popup geometry values must be integers")
    if work_area.width <= 0 or work_area.height <= 0:
        raise ValueError("work area must have positive dimensions")
    if requested_size[0] <= 0 or requested_size[1] <= 0:
        raise ValueError("popup dimensions must be positive")
    if gap < 0:
        raise ValueError("popup gap cannot be negative")
    if not isinstance(prefer_below, bool) or not isinstance(center_horizontally, bool):
        raise TypeError("placement flags must be booleans")

    anchor_x, anchor_y = anchor
    width = min(requested_size[0], work_area.width)
    height = min(requested_size[1], work_area.height)

    x = anchor_x - width // 2 if center_horizontally else anchor_x + gap
    y = anchor_y + gap if prefer_below else anchor_y - gap - height

    if prefer_below and y + height > work_area.bottom:
        y = anchor_y - gap - height
    elif not prefer_below and y < work_area.y:
        y = anchor_y + gap

    if x + width > work_area.right and not center_horizontally:
        x = anchor_x - gap - width

    x = min(max(x, work_area.x), work_area.right - width)
    y = min(max(y, work_area.y), work_area.bottom - height)
    return Rect(x, y, width, height)


def virtual_work_area(widget: tk.Misc) -> Rect:
    """Return Tk's virtual desktop bounds, with a primary-screen fallback."""
    widget.update_idletasks()
    try:
        x = int(widget.winfo_vrootx())
        y = int(widget.winfo_vrooty())
        width = int(widget.winfo_vrootwidth())
        height = int(widget.winfo_vrootheight())
    except tk.TclError:
        x = y = 0
        width = int(widget.winfo_screenwidth())
        height = int(widget.winfo_screenheight())
    if width <= 0 or height <= 0:
        width = int(widget.winfo_screenwidth())
        height = int(widget.winfo_screenheight())
    return Rect(x, y, width, height)


def place_popup_window(
    window: tk.Toplevel,
    owner: tk.Misc,
    width: int,
    height: int,
    *,
    anchor: tuple[int, int] | None = None,
    gap: int = 12,
    center_horizontally: bool = False,
) -> Rect:
    """Apply a tested geometry policy to a real Tk toplevel."""
    owner.update_idletasks()
    if anchor is None:
        anchor = (owner.winfo_rootx(), owner.winfo_rooty())
    bounds = place_popup(
        anchor,
        (width, height),
        virtual_work_area(owner),
        gap=gap,
        center_horizontally=center_horizontally,
    )
    window.geometry(
        f"{bounds.width}x{bounds.height}{bounds.x:+d}{bounds.y:+d}"
    )
    return bounds


def release_popup(window: tk.Toplevel, restore: tk.Misc | None = None) -> None:
    """Release a modal grab before destruction and restore the prior editor."""
    try:
        current_grab = window.grab_current()
        if current_grab is not None and current_grab.winfo_toplevel() is window:
            window.grab_release()
    except tk.TclError:
        pass
    try:
        if window.winfo_exists():
            window.destroy()
    except tk.TclError:
        pass
    if restore is not None:
        try:
            if restore.winfo_exists():
                restore.after_idle(restore.focus_set)
        except tk.TclError:
            pass
