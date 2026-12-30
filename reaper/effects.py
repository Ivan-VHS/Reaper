"""Task-local effect context propagation for host-side Reaper integrations."""
from __future__ import annotations

from contextlib import contextmanager
from contextvars import ContextVar, Token
from types import MappingProxyType
from collections.abc import Iterator, Mapping
from typing import Any


class EffectUnavailableError(LookupError):
    """Raised when code requests an effect absent from the active context."""


_EFFECTS: ContextVar[Mapping[str, Any]] = ContextVar("reaper_effects", default=MappingProxyType({}))


def current_effects() -> Mapping[str, Any]:
    """Return an immutable view of the current task-local effect bindings."""
    return _EFFECTS.get()


def get_effect(name: str) -> Any:
    if not isinstance(name, str) or not name:
        raise ValueError("effect name must be a non-empty string")
    try:
        return _EFFECTS.get()[name]
    except KeyError as error:
        raise EffectUnavailableError(f"effect '{name}' is not available in this context") from error


def require_effect(name: str, expected_type: type[Any] | tuple[type[Any], ...] | None = None) -> Any:
    value = get_effect(name)
    if expected_type is not None and not isinstance(value, expected_type):
        raise TypeError(f"effect '{name}' has an incompatible value type")
    return value


@contextmanager
def effect_scope(effects: Mapping[str, Any] | None = None, **bindings: Any) -> Iterator[Mapping[str, Any]]:
    """Temporarily extend the current context; nested scopes shadow outer names."""
    merged = dict(_EFFECTS.get())
    if effects is not None:
        if not isinstance(effects, Mapping):
            raise TypeError("effects must be a mapping")
        merged.update(effects)
    merged.update(bindings)
    if any(not isinstance(name, str) or not name for name in merged):
        raise ValueError("effect names must be non-empty strings")
    immutable = MappingProxyType(merged)
    token: Token[Mapping[str, Any]] = _EFFECTS.set(immutable)
    try:
        yield immutable
    finally:
        _EFFECTS.reset(token)



# Source-level effect vocabulary and builtin contracts. This deliberately
# matches selfhost/type_system.rpr; dotted resource subeffects are a later,
# versioned Semantic Core change.
SUPPORTED_EFFECTS = frozenset({
    "console", "filesystem", "network", "clock", "native",
    "process", "device", "unsafe", "allocate", "synchronize",
})

# A declared effect is a requirement contract, never a capability grant.
_BUILTIN_EFFECTS = {
    "say": frozenset({"console"}),
    "ask": frozenset({"console"}),
    "file_open": frozenset({"filesystem", "allocate"}),
    "file_read": frozenset({"filesystem"}),
    "file_write": frozenset({"filesystem"}),
    "file_close": frozenset({"filesystem"}),
    "with_file": frozenset({"filesystem", "allocate"}),
    "read_json": frozenset({"filesystem"}),
    "write_json": frozenset({"filesystem"}),
    "app_run": frozenset({"process"}),
    "ffi_open": frozenset({"native"}),
    "ffi_bind": frozenset({"native"}),
    "ffi_close": frozenset({"native"}),
    "pytyliki_open": frozenset({"native"}),
    "region_begin": frozenset({"allocate"}),
    "region_end": frozenset({"allocate"}),
    "heap_collect": frozenset({"allocate"}),
    "consent_revoke": frozenset({"synchronize"}),
    "maza_refresh": frozenset({"filesystem", "synchronize"}),
    "maza_detach": frozenset({"synchronize"}),
    "neko.pack": frozenset({"filesystem"}),
    "neko.verify": frozenset({"filesystem"}),
    "neko.inspect": frozenset({"filesystem"}),
    "neko.unpack": frozenset({"filesystem"}),
}
BUILTIN_EFFECTS = MappingProxyType(_BUILTIN_EFFECTS)

# Callback positions refer to explicit call arguments. Pipeline expressions
# inject their left value as argument zero before these positions are applied.
CALLBACK_ARGUMENTS = MappingProxyType({
    "map": (1,),
    "keep": (1,),
    "filter": (1,),
    "filter_entries": (1,),
    "sort_by": (1,),
    "fold": (2,),
    "reduce": (2,),
    "map_ok": (1,),
    "map_err": (1,),
    "result_map": (1,),
    "result_bind": (1,),
    "result_and_then": (1,),
    "result_recover": (1,),
    "with_file": (2,),
    "try_call": (0,),
})


def effects_for_builtin(name: str) -> frozenset[str]:
    """Return the immutable effect requirements for a known builtin."""
    return BUILTIN_EFFECTS.get(name, frozenset())


def validate_effect_set(values: object) -> tuple[str, ...]:
    """Validate a finite v1 effect set and return its stable lexical order."""
    if not isinstance(values, (list, tuple, set, frozenset)):
        raise TypeError("effect set must be a list, tuple, or set")
    if len(values) > 32:
        raise ValueError("effect set exceeds the v1 limit of 32 entries")
    invalid = [
        repr(value) for value in values
        if not isinstance(value, str) or value not in SUPPORTED_EFFECTS
    ]
    if invalid:
        raise ValueError("unknown effect name(s): " + ", ".join(sorted(invalid)))
    if len(set(values)) != len(values):
        raise ValueError("effect set contains duplicate entries")
    return tuple(sorted(values))
