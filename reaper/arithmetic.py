"""Compatibility facade for Reaper's canonical arithmetic module.

The implementation lives in reaper/stdlib/arithmetic.rpr. This module preserves
the historical Python import surface for host applications during migration;
it intentionally contains no arithmetic policy or algorithms.
"""

from __future__ import annotations

from typing import Any


MAX_FACTOR_INPUT = 1_000_000_000_000


def _sequence(values: Any, label: str = "values") -> list[Any]:
    if not isinstance(values, (list, tuple, range)):
        raise TypeError(f"{label} must be a list, tuple, or range")
    return list(values)


def _invoke(name: str, *arguments: Any) -> Any:
    # Imports are lazy to avoid a runtime <-> compatibility-facade cycle.
    from .errors import ReaperRuntimeError
    from .lexer import Token
    from .runtime import Interpreter

    interpreter = Interpreter(
        output=lambda _line: None,
        max_steps=10_000_000,
        max_collection_items=1_000_000,
    )
    exports = interpreter.module_loader.load("stdlib/arithmetic.rpr", "<memory>")
    try:
        return interpreter._call(
            exports[name],
            list(arguments),
            Token("BUILTIN", name, 1, 1),
        )
    except ReaperRuntimeError as error:
        message = str(error)
        if "RPR-ARITH-TYPE" in message:
            raise TypeError(message) from error
        raise ValueError(message) from error


def multiply(left: Any, right: Any) -> int | float:
    return _invoke("multiply", left, right)


def product(values: Any) -> int | float:
    return _invoke("product", _sequence(values))


def compute(left: Any, right: Any, operation: Any = "multiply") -> int | float:
    return _invoke("compute", left, right, operation)


def scale(values: Any, factor: Any) -> list[int | float]:
    return _invoke("scale", _sequence(values), factor)


def amplify(value: Any, factor: Any) -> int | float:
    return _invoke("amplify", value, factor)


def compound(left: Any, right: Any) -> list[int | float]:
    return _invoke("compound", _sequence(left, "left"), _sequence(right, "right"))


def expand(values: Any, repetitions: Any) -> list[Any]:
    return _invoke("expand", _sequence(values), repetitions)


def accumulate(values: Any) -> list[int | float]:
    return _invoke("accumulate", _sequence(values))


def cross_multiply(left: Any, right: Any) -> list[list[int | float]]:
    return _invoke("cross_multiply", _sequence(left, "left"), _sequence(right, "right"))


def exponentiate(base: Any, exponent: Any) -> int | float:
    return _invoke("exponentiate", base, exponent)


def factor(value: Any) -> list[int]:
    return _invoke("factor", value)


def combine(left: Any, right: Any) -> list[int | float]:
    return _invoke("combine", _sequence(left, "left"), _sequence(right, "right"))


def fuse(left: Any, right: Any) -> list[Any]:
    return _invoke("fuse", _sequence(left, "left"), _sequence(right, "right"))


def aggregate(values: Any) -> dict[str, int | float]:
    return _invoke("aggregate", _sequence(values))


def pair(left: Any, right: Any) -> list[Any]:
    return _invoke("pair", left, right)


def couple(left: Any, right: Any) -> list[list[Any]]:
    return _invoke("couple", _sequence(left, "left"), _sequence(right, "right"))


def convolve(signal: Any, kernel: Any) -> list[int | float]:
    return _invoke("convolve", _sequence(signal, "signal"), _sequence(kernel, "kernel"))


def cartesianize(left: Any, right: Any) -> list[list[Any]]:
    return _invoke("cartesianize", _sequence(left, "left"), _sequence(right, "right"))
