"""Accessible input primitives for Reaper Studio.

The block builder emits only canonical, already-supported Reaper source.
Optional gamepad readers never require elevated privileges or execute programs.
"""
from __future__ import annotations

import ctypes
import json
import re
import sys
from dataclasses import dataclass, field
from typing import Any


@dataclass(frozen=True, slots=True)
class BlockField:
    key: str
    label: str
    choices: tuple[str, ...]
    default: str


@dataclass(frozen=True, slots=True)
class BlockSpec:
    kind: str
    title: str
    description: str
    fields: tuple[BlockField, ...]


@dataclass(slots=True)
class ProgramBlock:
    kind: str
    values: dict[str, str] = field(default_factory=dict)


BLOCK_SPECS: tuple[BlockSpec, ...] = (
    BlockSpec(
        "message",
        "Показать сообщение",
        "Выводит короткое сообщение в окне результата.",
        (BlockField("text", "Текст", ("Привет!", "Я создал программу!", "Reaper работает!"), "Привет!"),),
    ),
    BlockSpec(
        "number",
        "Создать число",
        "Создаёт переменную с числом, которое можно использовать дальше.",
        (BlockField("value", "Начальное значение", ("0", "1", "10", "42"), "10"),),
    ),
    BlockSpec(
        "counter",
        "Счётчик",
        "Повторяет действие несколько раз и показывает текущее значение счётчика.",
        (BlockField("limit", "Сколько раз", ("3", "5", "10"), "3"),),
    ),
    BlockSpec(
        "condition",
        "Проверить условие",
        "Выбирает одну из двух веток программы.",
        (BlockField("condition", "Условие", ("true", "false", "2 > 1", "3 < 1", "5 == 5"), "true"),),
    ),
    BlockSpec(
        "collection",
        "Перебрать список",
        "По очереди показывает каждый элемент списка.",
        (BlockField("items", "Список", ("[1, 2, 3]", '["кот", "пёс"]', "[10, 20, 30, 40]"), "[1, 2, 3]"),),
    ),
    BlockSpec(
        "function",
        "Создать функцию",
        "Создаёт функцию и сразу показывает результат её вызова.",
        (BlockField("operation", "Действие функции", ("double", "triple"), "double"),),
    ),
)

_BLOCKS_BY_KIND = {spec.kind: spec for spec in BLOCK_SPECS}
_IDENTIFIER = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


def block_specs() -> tuple[BlockSpec, ...]:
    """Return the immutable palette definition used by the visual editor."""
    return BLOCK_SPECS


def create_block(kind: str) -> ProgramBlock:
    """Create one block with its safe, valid default values."""
    try:
        spec = _BLOCKS_BY_KIND[kind]
    except KeyError as error:
        raise ValueError(f"unknown block type: {kind}") from error
    return ProgramBlock(kind, {item.key: item.default for item in spec.fields})


def set_block_field(block: ProgramBlock, key: str, value: str) -> None:
    """Set a field only to a value explicitly offered by its block specification."""
    spec = _BLOCKS_BY_KIND.get(block.kind)
    if spec is None:
        raise ValueError(f"unknown block type: {block.kind}")
    field_spec = next((item for item in spec.fields if item.key == key), None)
    if field_spec is None:
        raise ValueError(f"unknown field {key!r} for block {block.kind!r}")
    if value not in field_spec.choices:
        raise ValueError(f"unsupported value for {key!r}: {value!r}")
    block.values[key] = value


def cycle_block_field(block: ProgramBlock, key: str, direction: int = 1) -> str:
    """Cycle a choice field without requiring text entry or fine motor control."""
    spec = _BLOCKS_BY_KIND.get(block.kind)
    if spec is None:
        raise ValueError(f"unknown block type: {block.kind}")
    field_spec = next((item for item in spec.fields if item.key == key), None)
    if field_spec is None:
        raise ValueError(f"unknown field {key!r} for block {block.kind!r}")
    current = block.values.get(key, field_spec.default)
    try:
        index = field_spec.choices.index(current)
    except ValueError:
        index = 0
    block.values[key] = field_spec.choices[(index + (1 if direction >= 0 else -1)) % len(field_spec.choices)]
    return block.values[key]


def _selected(block: ProgramBlock, key: str) -> str:
    spec = _BLOCKS_BY_KIND.get(block.kind)
    if spec is None:
        raise ValueError(f"unknown block type: {block.kind}")
    field_spec = next((item for item in spec.fields if item.key == key), None)
    if field_spec is None:
        raise ValueError(f"missing field definition: {key}")
    value = block.values.get(key, field_spec.default)
    if value not in field_spec.choices:
        raise ValueError(f"invalid {key!r} value for block {block.kind!r}")
    return value


def render_block(block: ProgramBlock, position: int = 0) -> str:
    """Render a block as canonical Reaper source; no alternate grammar is created."""
    if position < 0:
        raise ValueError("block position must be non-negative")
    suffix = str(position + 1)
    if block.kind == "message":
        return f"emit {json.dumps(_selected(block, 'text'), ensure_ascii=False)}"
    if block.kind == "number":
        return f"make score_{suffix} := {_selected(block, 'value')}"
    if block.kind == "counter":
        limit = _selected(block, "limit")
        return (
            f"vary steps_{suffix} := 0\n"
            f"loop while steps_{suffix} < {limit} {{\n"
            f"    change steps_{suffix} := steps_{suffix} + 1\n"
            f"    emit steps_{suffix}\n"
            f"}}"
        )
    if block.kind == "condition":
        condition = _selected(block, "condition")
        return (
            f"when {condition} {{\n"
            f"    emit \"Да, получилось!\"\n"
            f"}} otherwise {{\n"
            f"    emit \"Попробуй ещё раз.\"\n"
            f"}}"
        )
    if block.kind == "collection":
        items = _selected(block, "items")
        return f"each item_{suffix} in {items} {{\n    emit item_{suffix}\n}}"
    if block.kind == "function":
        operation = _selected(block, "operation")
        factor = "2" if operation == "double" else "3"
        name = f"{operation}_{suffix}"
        return (
            f"craft {name}(value) {{\n"
            f"    yield value * {factor}\n"
            f"}}\n"
            f"emit {name}(21)"
        )
    raise ValueError(f"unknown block type: {block.kind}")


def render_program(blocks: list[ProgramBlock] | tuple[ProgramBlock, ...]) -> str:
    """Render an ordered block list as a complete, newline-separated .rpr program."""
    return "\n\n".join(
        render_block(block, index) for index, block in enumerate(blocks)
    )


def validate_generated_source(source: str) -> tuple[bool, str]:
    """Validate generated text with the real Reaper parser without executing it."""
    if not source.strip():
        return False, "Добавьте хотя бы один блок."
    try:
        from .parser import parse

        parse(source, "<joystick>")
    except Exception as error:
        return False, str(error)
    return True, "Синтаксис Reaper корректен."


@dataclass(frozen=True, slots=True)
class GamepadInput:
    direction: str | None = None
    select: bool = False
    cancel: bool = False


class _XInputGamepad(ctypes.Structure):
    _fields_ = [
        ("wButtons", ctypes.c_uint16),
        ("bLeftTrigger", ctypes.c_uint8),
        ("bRightTrigger", ctypes.c_uint8),
        ("sThumbLX", ctypes.c_int16),
        ("sThumbLY", ctypes.c_int16),
        ("sThumbRX", ctypes.c_int16),
        ("sThumbRY", ctypes.c_int16),
    ]


class _XInputState(ctypes.Structure):
    _fields_ = [
        ("dwPacketNumber", ctypes.c_uint32),
        ("Gamepad", _XInputGamepad),
    ]


class _JoyInfoEx(ctypes.Structure):
    _fields_ = [
        ("dwSize", ctypes.c_uint32),
        ("dwFlags", ctypes.c_uint32),
        ("dwXpos", ctypes.c_uint32),
        ("dwYpos", ctypes.c_uint32),
        ("dwZpos", ctypes.c_uint32),
        ("dwRpos", ctypes.c_uint32),
        ("dwUpos", ctypes.c_uint32),
        ("dwVpos", ctypes.c_uint32),
        ("dwButtons", ctypes.c_uint32),
        ("dwButtonNumber", ctypes.c_uint32),
        ("dwPOV", ctypes.c_uint32),
        ("dwReserved1", ctypes.c_uint32),
        ("dwReserved2", ctypes.c_uint32),
    ]


class GamepadReader:
    """Read a standard gamepad when a built-in or optional host backend exists.

    Windows uses XInput or the system WinMM joystick API. Other platforms may use pygame
    when it is already installed. A missing device is a normal, non-error state.
    """

    _CENTER = 32767
    _DEADZONE = 11500

    def __init__(self) -> None:
        self.backend = "нужен экранный ввод или клавиатура"
        self._winmm: Any = None
        self._xinput: Any = None
        self._pygame: Any = None
        self._joystick: Any = None
        self._previous: set[str] = set()
        self._open_backend()

    @property
    def available(self) -> bool:
        return self._xinput is not None or self._winmm is not None or self._joystick is not None

    def _open_backend(self) -> None:
        if sys.platform == "win32":
            for library_name in ("xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll"):
                try:
                    xinput = ctypes.WinDLL(library_name)
                    xinput.XInputGetState.argtypes = [ctypes.c_uint, ctypes.POINTER(_XInputState)]
                    xinput.XInputGetState.restype = ctypes.c_uint
                    probe = _XInputState()
                    if xinput.XInputGetState(0, ctypes.byref(probe)) == 0:
                        self._xinput = xinput
                        self.backend = "XInput Game Controller"
                        return
                except (AttributeError, OSError, TypeError, ValueError):
                    continue
            try:
                winmm = ctypes.WinDLL("winmm", use_last_error=True)
                winmm.joyGetPosEx.argtypes = [ctypes.c_uint, ctypes.POINTER(_JoyInfoEx)]
                winmm.joyGetPosEx.restype = ctypes.c_uint
                probe = _JoyInfoEx()
                probe.dwSize = ctypes.sizeof(_JoyInfoEx)
                probe.dwFlags = 0xFF
                if winmm.joyGetPosEx(0, ctypes.byref(probe)) == 0:
                    self._winmm = winmm
                    self.backend = "Windows Game Controller"
                    return
            except (AttributeError, OSError, TypeError, ValueError):
                pass

        try:
            import pygame  # type: ignore[import-not-found]

            pygame.joystick.init()
            if pygame.joystick.get_count() > 0:
                joystick = pygame.joystick.Joystick(0)
                joystick.init()
                self._pygame = pygame
                self._joystick = joystick
                self.backend = joystick.get_name() or "Game Controller"
        except (ImportError, OSError, RuntimeError, AttributeError):
            self._pygame = None
            self._joystick = None

    @staticmethod
    def _direction_from_axes(x: int, y: int) -> str | None:
        dx = int(x) - GamepadReader._CENTER
        dy = int(y) - GamepadReader._CENTER
        if max(abs(dx), abs(dy)) < GamepadReader._DEADZONE:
            return None
        if abs(dx) > abs(dy):
            return "right" if dx > 0 else "left"
        return "down" if dy > 0 else "up"

    @staticmethod
    def _direction_from_hat(x: int, y: int) -> str | None:
        if x:
            return "right" if x > 0 else "left"
        if y:
            return "up" if y > 0 else "down"
        return None

    def _read_xinput(self) -> tuple[str | None, bool, bool]:
        state = _XInputState()
        if self._xinput.XInputGetState(0, ctypes.byref(state)) != 0:
            return None, False, False
        pad = state.Gamepad
        buttons = int(pad.wButtons)
        direction = None
        for mask, name in (
            (0x0001, "up"),
            (0x0002, "down"),
            (0x0004, "left"),
            (0x0008, "right"),
        ):
            if buttons & mask:
                direction = name
                break
        if direction is None:
            x = self._CENTER + int(pad.sThumbLX)
            y = self._CENTER - int(pad.sThumbLY)
            direction = self._direction_from_axes(x, y)
        return direction, bool(buttons & 0x1000), bool(buttons & 0x2000)

    def _read_windows(self) -> tuple[str | None, bool, bool]:
        info = _JoyInfoEx()
        info.dwSize = ctypes.sizeof(_JoyInfoEx)
        info.dwFlags = 0xFF
        result = self._winmm.joyGetPosEx(0, ctypes.byref(info))
        if result != 0:
            return None, False, False
        direction = None
        if info.dwPOV != 0xFFFFFFFF:
            cardinal = ((int(info.dwPOV) + 4500) // 9000) % 4
            direction = ("up", "right", "down", "left")[cardinal]
        else:
            direction = self._direction_from_axes(info.dwXpos, info.dwYpos)
        buttons = int(info.dwButtons)
        return direction, bool(buttons & 0x01), bool(buttons & 0x02)

    def _read_pygame(self) -> tuple[str | None, bool, bool]:
        self._pygame.event.pump()
        joystick = self._joystick
        direction = None
        if joystick.get_numhats():
            direction = self._direction_from_hat(*joystick.get_hat(0))
        if direction is None and joystick.get_numaxes() >= 2:
            x = int((joystick.get_axis(0) + 1.0) * 32767.5)
            y = int((joystick.get_axis(1) + 1.0) * 32767.5)
            direction = self._direction_from_axes(x, y)
        select = bool(joystick.get_numbuttons() > 0 and joystick.get_button(0))
        cancel = bool(joystick.get_numbuttons() > 1 and joystick.get_button(1))
        return direction, select, cancel

    def close(self) -> None:
        """Release an optional joystick handle without shutting down the host app."""
        if self._joystick is not None:
            try:
                self._joystick.quit()
            except (OSError, RuntimeError, AttributeError):
                pass
        self._joystick = None
        self._pygame = None
        self._winmm = None
        self._xinput = None
        self._previous.clear()

    def poll(self) -> GamepadInput:
        """Return edge-triggered input so a held button never activates repeatedly."""
        try:
            if self._xinput is not None:
                direction, select, cancel = self._read_xinput()
            elif self._winmm is not None:
                direction, select, cancel = self._read_windows()
            elif self._joystick is not None:
                direction, select, cancel = self._read_pygame()
            else:
                return GamepadInput()
        except (OSError, RuntimeError, AttributeError, TypeError, ValueError):
            return GamepadInput()

        current = set()
        if direction:
            current.add(direction)
        if select:
            current.add("select")
        if cancel:
            current.add("cancel")
        pressed = current - self._previous
        self._previous = current
        return GamepadInput(
            direction=next((item for item in ("up", "down", "left", "right") if item in pressed), None),
            select="select" in pressed,
            cancel="cancel" in pressed,
        )
