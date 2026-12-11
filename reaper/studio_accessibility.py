"""Accessible input and visual source-building primitives for Reaper Studio.

The visual builder emits ordinary Reaper source. It does not introduce a second
language or execute code while the user is composing a program.
"""
from __future__ import annotations

import ctypes
import ctypes.util
import math
import os
import re
import sys
from dataclasses import dataclass
from enum import Enum
from pathlib import Path

from .parser import parse


_IDENTIFIER = re.compile(r"[A-Za-z_][A-Za-z0-9_]*\Z")
_MAX_EXPRESSION_LENGTH = 512


class StudioBlockError(ValueError):
    """A visual block cannot be represented as valid, single-line Reaper source."""


class InputDirection(str, Enum):
    UP = "up"
    DOWN = "down"
    LEFT = "left"
    RIGHT = "right"


@dataclass(frozen=True, slots=True)
class StudioCodeBlock:
    """One beginner-friendly instruction backed by a normal Reaper statement."""

    kind: str
    expression: str
    name: str = ""
    parameter: str = ""

    @property
    def summary(self) -> str:
        if self.kind == "variable":
            return f"Переменная · {self.name} = {self.expression}"
        if self.kind == "output":
            return f"Показать · {self.expression}"
        if self.kind == "function":
            return f"Функция · {self.name}({self.parameter})"
        return "Неизвестный блок"

    def render(self) -> str:
        expression = _clean_expression(self.expression)

        if self.kind == "variable":
            name = _clean_identifier(self.name, "имя переменной")
            return f"make {name} := {expression}"

        if self.kind == "output":
            return f"emit {expression}"

        if self.kind == "function":
            name = _clean_identifier(self.name, "имя функции")
            parameter = _clean_identifier(self.parameter, "параметр функции")
            if name == parameter:
                raise StudioBlockError("Имя функции и её параметр должны различаться.")
            return f"craft {name}({parameter}) {{\n    yield {expression}\n}}"

        raise StudioBlockError(f"Неизвестный тип визуального блока: {self.kind!r}.")


def _clean_identifier(value: str, field_name: str) -> str:
    candidate = str(value).strip()
    if not _IDENTIFIER.fullmatch(candidate):
        raise StudioBlockError(
            f"{field_name.capitalize()} должно начинаться с латинской буквы "
            "или подчёркивания и содержать только буквы, цифры и подчёркивания."
        )
    return candidate


def _clean_expression(value: str) -> str:
    expression = str(value).strip()
    if not expression:
        raise StudioBlockError("Заполните выражение или значение.")
    if len(expression) > _MAX_EXPRESSION_LENGTH:
        raise StudioBlockError(
            f"Выражение слишком длинное: максимум {_MAX_EXPRESSION_LENGTH} символов."
        )
    if "\n" in expression or "\r" in expression or ";" in expression:
        raise StudioBlockError(
            "Одно поле блока должно содержать одно выражение. "
            "Переводы строк и разделители команд здесь не допускаются."
        )
    return expression


class StudioVisualProgram:
    """An ordered visual program that serializes to canonical Reaper code."""

    def __init__(self) -> None:
        self._blocks: list[StudioCodeBlock] = []

    @property
    def blocks(self) -> tuple[StudioCodeBlock, ...]:
        return tuple(self._blocks)

    @property
    def source(self) -> str:
        return self._serialize(self._blocks)

    @staticmethod
    def _serialize(blocks: list[StudioCodeBlock]) -> str:
        source = "\n\n".join(block.render() for block in blocks)
        if source:
            # The canonical parser is the only grammar authority.
            parse(source, "<studio-joystick>")
        return source

    def _append(self, block: StudioCodeBlock) -> StudioCodeBlock:
        candidate = [*self._blocks, block]
        self._serialize(candidate)
        self._blocks = candidate
        return block

    def add_variable(self, name: str, expression: str) -> StudioCodeBlock:
        return self._append(
            StudioCodeBlock(
                "variable",
                _clean_expression(expression),
                name=_clean_identifier(name, "имя переменной"),
            )
        )

    def add_output(self, expression: str) -> StudioCodeBlock:
        return self._append(StudioCodeBlock("output", _clean_expression(expression)))

    def add_function(self, name: str, parameter: str, expression: str) -> StudioCodeBlock:
        return self._append(
            StudioCodeBlock(
                "function",
                _clean_expression(expression),
                name=_clean_identifier(name, "имя функции"),
                parameter=_clean_identifier(parameter, "параметр функции"),
            )
        )

    def remove(self, index: int) -> StudioCodeBlock:
        if index < 0 or index >= len(self._blocks):
            raise IndexError("Индекс визуального блока находится вне программы.")
        candidate = list(self._blocks)
        removed = candidate.pop(index)
        self._serialize(candidate)
        self._blocks = candidate
        return removed

    def move(self, index: int, offset: int) -> int:
        if index < 0 or index >= len(self._blocks):
            raise IndexError("Индекс визуального блока находится вне программы.")
        target = index + int(offset)
        if target < 0 or target >= len(self._blocks):
            return index
        candidate = list(self._blocks)
        candidate[index], candidate[target] = candidate[target], candidate[index]
        self._serialize(candidate)
        self._blocks = candidate
        return target

    def clear(self) -> None:
        self._blocks.clear()


class _CStudioInputGate(ctypes.Structure):
    _fields_ = [
        ("direction", ctypes.c_int),
        ("last_emit_ms", ctypes.c_uint64),
        ("repeat_count", ctypes.c_uint32),
        ("has_emitted", ctypes.c_int),
    ]


_C_DIRECTIONS = {
    1: InputDirection.UP,
    2: InputDirection.DOWN,
    3: InputDirection.LEFT,
    4: InputDirection.RIGHT,
}


def _native_library_names() -> tuple[str, ...]:
    if os.name == "nt":
        return ("reaper_studio_input.dll",)
    if sys.platform == "darwin":
        return ("libreaper_studio_input.dylib", "reaper_studio_input.dylib")
    return ("libreaper_studio_input.so",)


def _configure_native_library(library: ctypes.CDLL) -> None:
    library.reaper_studio_input_gate_reset.argtypes = [
        ctypes.POINTER(_CStudioInputGate)
    ]
    library.reaper_studio_input_gate_reset.restype = None
    library.reaper_studio_input_gate_update.argtypes = [
        ctypes.POINTER(_CStudioInputGate),
        ctypes.c_float,
        ctypes.c_float,
        ctypes.c_uint64,
        ctypes.c_float,
        ctypes.c_float,
        ctypes.c_uint32,
        ctypes.c_uint32,
    ]
    library.reaper_studio_input_gate_update.restype = ctypes.c_int


def _load_native_input_library() -> ctypes.CDLL | None:
    candidates: list[Path] = []
    configured = os.environ.get("REAPER_STUDIO_INPUT_LIBRARY")
    if configured:
        candidates.append(Path(configured).expanduser())

    root = Path(__file__).resolve().parent.parent
    build_directories = (
        root / "build",
        root / "build" / "Release",
        root / "cmake-build-debug",
        root / "cmake-build-release",
    )
    for directory in build_directories:
        candidates.extend(directory / name for name in _native_library_names())

    discovered = ctypes.util.find_library("reaper_studio_input")
    if discovered:
        try:
            library = ctypes.CDLL(discovered)
            _configure_native_library(library)
            return library
        except (OSError, AttributeError):
            pass

    for candidate in candidates:
        if not candidate.is_file():
            continue
        try:
            library = ctypes.CDLL(str(candidate))
            _configure_native_library(library)
            return library
        except (OSError, AttributeError):
            continue
    return None


class JoystickAxisGate:
    """Debounce, suppress jitter and repeat a held gamepad direction."""

    def __init__(
        self,
        *,
        press_threshold: float = 0.55,
        release_threshold: float = 0.32,
        repeat_delay_ms: int = 360,
        repeat_interval_ms: int = 140,
        use_native: bool = True,
    ) -> None:
        self.press_threshold = float(press_threshold)
        self.release_threshold = float(release_threshold)
        self.repeat_delay_ms = int(repeat_delay_ms)
        self.repeat_interval_ms = int(repeat_interval_ms)
        self._validate_settings()
        self._direction: InputDirection | None = None
        self._last_emit_ms = 0
        self._repeat_count = 0
        self._native_library = _load_native_input_library() if use_native else None
        self._native_state = _CStudioInputGate()

    @property
    def native_available(self) -> bool:
        return self._native_library is not None

    def _validate_settings(self) -> None:
        if (
            not math.isfinite(self.press_threshold)
            or not math.isfinite(self.release_threshold)
            or not 0.0 <= self.release_threshold < self.press_threshold <= 1.0
        ):
            raise ValueError(
                "Порог отпускания должен быть ниже порога включения в диапазоне 0..1."
            )
        if not 1 <= self.repeat_delay_ms <= 10000:
            raise ValueError("Задержка повтора должна находиться в диапазоне 1..10000 мс.")
        if not 1 <= self.repeat_interval_ms <= 10000:
            raise ValueError("Интервал повтора должен находиться в диапазоне 1..10000 мс.")

    def reset(self) -> None:
        self._direction = None
        self._last_emit_ms = 0
        self._repeat_count = 0
        if self._native_library is not None:
            self._native_library.reaper_studio_input_gate_reset(
                ctypes.byref(self._native_state)
            )

    @staticmethod
    def _direction_for(x: float, y: float) -> InputDirection:
        if abs(x) > abs(y):
            return InputDirection.RIGHT if x > 0.0 else InputDirection.LEFT
        return InputDirection.DOWN if y > 0.0 else InputDirection.UP

    def update(
        self, axis_x: float, axis_y: float, now_ms: int
    ) -> InputDirection | None:
        x = float(axis_x)
        y = float(axis_y)
        now = int(now_ms)
        if (
            not math.isfinite(x)
            or not math.isfinite(y)
            or not -1.0 <= x <= 1.0
            or not -1.0 <= y <= 1.0
        ):
            raise ValueError("Оси джойстика должны быть конечными числами в диапазоне -1..1.")
        if now < 0:
            raise ValueError("Время монотонного таймера не может быть отрицательным.")

        if self._native_library is not None:
            result = self._native_library.reaper_studio_input_gate_update(
                ctypes.byref(self._native_state),
                x,
                y,
                now,
                self.press_threshold,
                self.release_threshold,
                self.repeat_delay_ms,
                self.repeat_interval_ms,
            )
            if result < 0:
                raise ValueError("Нативный фильтр ввода отклонил некорректное состояние.")
            return _C_DIRECTIONS.get(result)

        magnitude = max(abs(x), abs(y))
        threshold = (
            self.release_threshold if self._direction is not None else self.press_threshold
        )
        if magnitude < threshold:
            self._direction = None
            self._repeat_count = 0
            self._last_emit_ms = now
            return None

        direction = self._direction_for(x, y)
        if direction != self._direction:
            self._direction = direction
            self._last_emit_ms = now
            self._repeat_count = 0
            return direction

        if now < self._last_emit_ms:
            self._last_emit_ms = now
            return None

        delay = (
            self.repeat_delay_ms
            if self._repeat_count == 0
            else self.repeat_interval_ms
        )
        if now - self._last_emit_ms < delay:
            return None

        self._last_emit_ms = now
        self._repeat_count += 1
        return self._direction


def next_focus_index(
    current_index: int, item_count: int, step: int = 1
) -> int | None:
    """Return a wrapped focus index, or None when there is nothing to focus."""
    if item_count <= 0:
        return None
    return (int(current_index) + int(step)) % int(item_count)
