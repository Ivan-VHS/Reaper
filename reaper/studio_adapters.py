"""One registry for the adapters exposed by the Reaper Studio desktop host.

The registry stores routing metadata only. Compiler semantics, diagnostics,
runtime execution and protocol behavior remain owned by their existing services.
"""
from __future__ import annotations

import re
from dataclasses import dataclass
from typing import Any, Callable


_ADAPTER_ID = re.compile(r"^[a-z0-9][a-z0-9.-]{1,63}$")
_ALLOWED_MATURITY = frozenset({"integrated", "protocol", "partial"})


class StudioAdapterError(ValueError):
    """Raised when an adapter registration or dispatch is invalid."""


@dataclass(frozen=True, slots=True)
class StudioAdapter:
    adapter_id: str
    title: str
    category: str
    description: str
    maturity: str = "integrated"

    def __post_init__(self) -> None:
        if not _ADAPTER_ID.fullmatch(self.adapter_id):
            raise StudioAdapterError("adapter_id must be a stable lowercase identifier")
        if not self.title.strip() or not self.category.strip() or not self.description.strip():
            raise StudioAdapterError("adapter title, category and description must be non-empty")
        if self.maturity not in _ALLOWED_MATURITY:
            raise StudioAdapterError(f"unsupported adapter maturity: {self.maturity}")


class StudioAdapterRegistry:
    """Deterministic registry with explicit launchability and searchable metadata."""

    def __init__(self) -> None:
        self._entries: dict[str, StudioAdapter] = {}
        self._handlers: dict[str, Callable[[], Any]] = {}

    def register(self, adapter: StudioAdapter, handler: Callable[[], Any] | None = None) -> None:
        if not isinstance(adapter, StudioAdapter):
            raise StudioAdapterError("adapter must be a StudioAdapter descriptor")
        if adapter.adapter_id in self._entries:
            raise StudioAdapterError(f"adapter already registered: {adapter.adapter_id}")
        if handler is not None and not callable(handler):
            raise StudioAdapterError("adapter handler must be callable")
        self._entries[adapter.adapter_id] = adapter
        if handler is not None:
            self._handlers[adapter.adapter_id] = handler

    def all(self) -> tuple[StudioAdapter, ...]:
        return tuple(sorted(self._entries.values(), key=lambda item: (item.category.casefold(), item.title.casefold())))

    def get(self, adapter_id: str) -> StudioAdapter:
        try:
            return self._entries[adapter_id]
        except KeyError as error:
            raise StudioAdapterError(f"unknown adapter: {adapter_id}") from error

    def can_launch(self, adapter_id: str) -> bool:
        self.get(adapter_id)
        return adapter_id in self._handlers

    def search(self, query: str = "") -> tuple[StudioAdapter, ...]:
        needle = query.strip().casefold()
        entries = self.all()
        if not needle:
            return entries
        return tuple(
            item for item in entries
            if needle in " ".join((item.adapter_id, item.title, item.category, item.description, item.maturity)).casefold()
        )

    def dispatch(self, adapter_id: str) -> Any:
        self.get(adapter_id)
        handler = self._handlers.get(adapter_id)
        if handler is None:
            raise StudioAdapterError(f"adapter is informational and has no in-process action: {adapter_id}")
        return handler()
