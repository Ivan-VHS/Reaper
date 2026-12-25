"""Opt-in C ABI bindings and the versioned Pytyliki native adapter.

Native libraries are trusted executable code. Callers must select an explicit
path and opt in to FFI before a Reaper program can open one.
"""

from __future__ import annotations

import ctypes
import math
import re
from pathlib import Path
from typing import Any

from .errors import ReaperRuntimeError


ABI_TYPES: dict[str, Any] = {
    "void": None,
    "i8": ctypes.c_int8,
    "u8": ctypes.c_uint8,
    "i16": ctypes.c_int16,
    "u16": ctypes.c_uint16,
    "i32": ctypes.c_int32,
    "u32": ctypes.c_uint32,
    "i64": ctypes.c_int64,
    "u64": ctypes.c_uint64,
    "f32": ctypes.c_float,
    "f64": ctypes.c_double,
    "bool": ctypes.c_bool,
    "size_t": ctypes.c_size_t,
    "cstr": ctypes.c_char_p,
}

_INTEGER_BOUNDS = {
    "i8": (-(1 << 7), (1 << 7) - 1),
    "u8": (0, (1 << 8) - 1),
    "i16": (-(1 << 15), (1 << 15) - 1),
    "u16": (0, (1 << 16) - 1),
    "i32": (-(1 << 31), (1 << 31) - 1),
    "u32": (0, (1 << 32) - 1),
    "i64": (-(1 << 63), (1 << 63) - 1),
    "u64": (0, (1 << 64) - 1),
    "size_t": (0, (1 << (ctypes.sizeof(ctypes.c_size_t) * 8)) - 1),
}
_C_IDENTIFIER = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


class FfiError(ReaperRuntimeError):
    """Raised when a native binding cannot be loaded or called safely."""


def _marshal_argument(value: Any, kind: str, symbol: str) -> Any:
    if kind in _INTEGER_BOUNDS:
        if isinstance(value, bool) or not isinstance(value, int):
            raise FfiError(f"{symbol}: {kind} argument must be an integer (not bool)")
        minimum, maximum = _INTEGER_BOUNDS[kind]
        if not minimum <= value <= maximum:
            raise FfiError(
                f"{symbol}: {kind} argument is outside [{minimum}, {maximum}]"
            )
        return value

    if kind == "bool":
        if not isinstance(value, bool):
            raise FfiError(f"{symbol}: bool argument must be bool")
        return value

    if kind in {"f32", "f64"}:
        if isinstance(value, bool) or not isinstance(value, (int, float)):
            raise FfiError(f"{symbol}: {kind} argument must be a real number")
        try:
            number = float(value)
            if not math.isfinite(number):
                raise FfiError(f"{symbol}: {kind} argument must be finite")
            if kind == "f32":
                number = ctypes.c_float(number).value
                if not math.isfinite(number):
                    raise FfiError(f"{symbol}: f32 argument is outside the finite range")
        except OverflowError as error:
            raise FfiError(f"{symbol}: {kind} argument is outside the finite range") from error
        return number

    if kind == "cstr":
        if isinstance(value, str):
            try:
                value = value.encode("utf-8")
            except UnicodeEncodeError as error:
                raise FfiError(f"{symbol}: cstr argument is not valid UTF-8 text") from error
        elif not isinstance(value, bytes):
            raise FfiError(f"{symbol}: cstr argument must be str or bytes")
        if b"\0" in value:
            raise FfiError(f"{symbol}: cstr argument must not contain NUL")
        return value

    raise FfiError(f"{symbol}: unsupported C ABI argument type: {kind}")


class NativeFunction:
    """A checked, fixed-signature native function binding."""

    __reaper_native__ = True

    def __init__(
        self,
        library: "CAbiLibrary",
        symbol: str,
        result_type: str,
        argument_types: list[str],
    ) -> None:
        self.library = library
        self.symbol = symbol
        self.result_type = result_type
        self.argument_types = argument_types

        try:
            self.function = getattr(library.handle, symbol)
            self.function.restype = ABI_TYPES[result_type]
            self.function.argtypes = [
                ABI_TYPES[argument_type] for argument_type in argument_types
            ]
        except AttributeError as error:
            raise FfiError(f"native symbol not found or unavailable: {symbol}") from error
        except (TypeError, ValueError) as error:
            raise FfiError(f"cannot configure native symbol {symbol}: {error}") from error

    def __call__(self, *arguments: Any) -> Any:
        if self.library.closed:
            raise FfiError("native library handle is closed")

        if len(arguments) != len(self.argument_types):
            expected = len(self.argument_types)
            raise FfiError(f"{self.symbol} expects {expected} argument(s)")

        converted = [
            _marshal_argument(value, kind, self.symbol)
            for value, kind in zip(arguments, self.argument_types)
        ]

        try:
            result = self.function(*converted)
        except (ctypes.ArgumentError, OverflowError, TypeError, ValueError, OSError) as error:
            raise FfiError(f"native call {self.symbol} failed: {error}") from error

        if self.result_type == "cstr" and result is not None:
            if not isinstance(result, bytes):
                raise FfiError(f"native symbol {self.symbol} returned a non-bytes cstr")
            try:
                return result.decode("utf-8")
            except UnicodeDecodeError as error:
                raise FfiError(
                    f"native symbol {self.symbol} returned invalid UTF-8"
                ) from error

        return result


class CAbiLibrary:
    """An explicitly selected native library with checked scalar bindings."""

    def __init__(self, path: str | Path) -> None:
        if not isinstance(path, (str, Path)):
            raise FfiError("native library path must be text or a Path")
        try:
            target = Path(path).expanduser().resolve(strict=True)
        except (OSError, RuntimeError, ValueError) as error:
            raise FfiError(f"native library path cannot be resolved: {path}") from error
        if not target.is_file():
            raise FfiError(f"native library does not exist: {target}")

        try:
            self.handle = ctypes.CDLL(str(target))
        except OSError as error:
            raise FfiError(f"cannot load native library {target}: {error}") from error

        self.path = str(target)
        self.closed = False

    def bind(
        self,
        symbol: str,
        result_type: str,
        argument_types: str = "",
    ) -> NativeFunction:
        if self.closed:
            raise FfiError("native library handle is closed")
        if not isinstance(symbol, str) or not _C_IDENTIFIER.fullmatch(symbol):
            raise FfiError("native symbol must be an ASCII C identifier")
        if not isinstance(result_type, str):
            raise FfiError("C ABI return type must be text")
        if not isinstance(argument_types, str):
            raise FfiError("C ABI argument types must be text")

        result_type = result_type.strip().lower()
        if result_type not in ABI_TYPES:
            raise FfiError(f"unsupported C ABI return type: {result_type}")

        argument_text = argument_types.strip()
        if argument_text:
            arguments = [part.strip().lower() for part in argument_text.split(",")]
            if any(not part for part in arguments):
                raise FfiError("C ABI argument type list contains an empty entry")
        else:
            arguments = []

        if any(argument not in ABI_TYPES or argument == "void" for argument in arguments):
            raise FfiError("unsupported C ABI argument type")

        return NativeFunction(self, symbol, result_type, arguments)

    def close(self) -> None:
        # ctypes has no portable dlclose/FreeLibrary contract. Logical close
        # prevents new calls; the OS releases the handle at process teardown.
        self.closed = True


class PytylikiBridge:
    """Typed adapter for the public Pytyliki C ABI v1."""

    def __init__(self, path: str | Path) -> None:
        if not isinstance(path, (str, Path)):
            raise FfiError("Pytyliki library path must be text or a Path")
        target = Path(path).expanduser()
        if not target.is_absolute():
            raise FfiError("Pytyliki library path must be absolute and explicit")
        try:
            resolved = target.resolve(strict=True)
        except (OSError, RuntimeError, ValueError) as error:
            raise FfiError(f"Pytyliki native library does not exist: {target}") from error
        if not resolved.is_file():
            raise FfiError(f"Pytyliki native library path is not a file: {resolved}")

        try:
            from .native import _load_library

            self.handle = _load_library(str(resolved))
        except (OSError, TypeError, ValueError) as error:
            raise FfiError(
                f"cannot validate Pytyliki C ABI v1 library: {error}"
            ) from error

        self.path = str(resolved)
        self.closed = False

    def _ensure_open(self) -> None:
        if self.closed:
            raise FfiError("Pytyliki library handle is closed")

    def norm(self, values: Any) -> float:
        self._ensure_open()
        from .native import pytyliki_norm

        try:
            return pytyliki_norm(values, self.path)
        except (TypeError, ValueError, OSError) as error:
            raise FfiError(f"Pytyliki norm failed: {error}") from error

    def dot(self, left: Any, right: Any) -> float:
        self._ensure_open()
        from .native import pytyliki_dot

        try:
            return pytyliki_dot(left, right, self.path)
        except (TypeError, ValueError, OSError) as error:
            raise FfiError(f"Pytyliki dot product failed: {error}") from error

    def distance(self, left: Any, right: Any) -> float:
        self._ensure_open()
        from .native import pytyliki_distance

        try:
            return pytyliki_distance(left, right, self.path)
        except (TypeError, ValueError, OSError) as error:
            raise FfiError(f"Pytyliki distance failed: {error}") from error

    def orthogonal(
        self,
        left: Any,
        right: Any,
        tolerance: float,
    ) -> bool:
        self._ensure_open()
        from .native import pytyliki_orthogonal

        try:
            return pytyliki_orthogonal(left, right, tolerance, self.path)
        except (TypeError, ValueError, OSError) as error:
            raise FfiError(
                f"Pytyliki orthogonality check failed: {error}"
            ) from error

    def close(self) -> None:
        # Keep the ctypes handle alive until process teardown; logical close
        # prevents new calls without relying on platform-specific dlclose.
        self.closed = True
