"""NEKO profile catalog and bounded reference-runtime integration.

The workbook is treated as a versioned catalog, not as proof that every
listed backend, SLA, ABI symbol or source construct is executable.
"""
from __future__ import annotations

import json
import re
from dataclasses import dataclass
from pathlib import Path
from types import MappingProxyType
from typing import Any, Callable, Iterable, Mapping

from reaper.epoch import EpochArena
from reaper.transactions import RuntimeTransaction, Snapshot


SCHEMA_ID = "reaper.neko-profile-registry.v1"
REGISTRY_VERSION = "2027.4"
_CANONICAL_LANGUAGE = "Reaper"
_CANONICAL_OPERATOR = "::"
_SPREADSHEET_OPERATOR = "~>"
_CATEGORIES = frozenset({"core-runtime", "language-adapter", "runtime-domain"})
_MODULE_ID = re.compile(r"[a-z][a-z0-9_]{0,31}\Z")
_SHA256 = re.compile(r"[0-9a-f]{64}\Z")


class NekoProfileError(ValueError):
    """Invalid NEKO profile catalog registry or execution request."""


class NekoUnknownModuleError(NekoProfileError):
    """A module ID is not present in the normalized catalog."""


@dataclass(frozen=True, slots=True)
class NekoProfileModule:
    id: str
    sheet: str
    title: str
    category: str
    vocabulary: tuple[str, ...]
    source_record_count: int
    adapter_readiness: str

    def as_dict(self) -> dict[str, Any]:
        return {
            "id": self.id,
            "sheet": self.sheet,
            "title": self.title,
            "category": self.category,
            "vocabulary": list(self.vocabulary),
            "source_record_count": self.source_record_count,
            "adapter_readiness": self.adapter_readiness,
        }


class NekoProfileRegistry:
    """Immutable, validated view of NEKO profile modules."""

    def __init__(self, document: Mapping[str, Any]) -> None:
        if not isinstance(document, Mapping):
            raise NekoProfileError("registry root must be an object")
        if document.get("schema") != SCHEMA_ID:
            raise NekoProfileError(f"unsupported registry schema: {document.get('schema')!r}")
        if document.get("version") != REGISTRY_VERSION:
            raise NekoProfileError(f"unsupported registry version: {document.get('version')!r}")

        source = document.get("source")
        language = document.get("language")
        if not isinstance(source, Mapping) or not isinstance(language, Mapping):
            raise NekoProfileError("registry source and language contracts must be objects")
        if source.get("catalog_identity") != "NEKO profile catalog":
            raise NekoProfileError("source catalog identity must be NEKO profile catalog")

        if language.get("canonical") != _CANONICAL_LANGUAGE:
            raise NekoProfileError("NEKO profile catalog must use the canonical Reaper language")
        if language.get("source_extension") != ".rpr":
            raise NekoProfileError("NEKO profile catalog source files must retain the .rpr extension")
        if language.get("canonical_flow_operator") != _CANONICAL_OPERATOR:
            raise NekoProfileError("NEKO profile catalog must preserve Reaper's canonical :: flow operator")
        if language.get("spreadsheet_flow_marker") != _SPREADSHEET_OPERATOR:
            raise NekoProfileError("spreadsheet flow marker does not match the source catalog")
        if language.get("spreadsheet_flow_marker_status") != "documentation-only; not a Reaper operator":
            raise NekoProfileError("the workbook's ~> marker must remain documentation-only")
        if language.get("bind_marker_status") != "catalog metadata; not a Reaper keyword or executable statement":
            raise NekoProfileError("bind! must remain catalog metadata until grammar and runtime support exist")

        digest = source.get("sha256")
        if not isinstance(digest, str) or not _SHA256.fullmatch(digest):
            raise NekoProfileError("source workbook SHA-256 is missing or malformed")

        raw_modules = document.get("modules")
        if not isinstance(raw_modules, list):
            raise NekoProfileError("modules must be an array")

        modules: list[NekoProfileModule] = []
        seen_ids: set[str] = set()
        seen_sheets: set[str] = set()
        for item in raw_modules:
            if not isinstance(item, Mapping):
                raise NekoProfileError("every module entry must be an object")
            module_id = item.get("id")
            sheet = item.get("sheet")
            title = item.get("title")
            category = item.get("category")
            vocabulary = item.get("vocabulary")
            record_count = item.get("source_record_count")
            readiness = item.get("adapter_readiness")

            if not isinstance(module_id, str) or not _MODULE_ID.fullmatch(module_id):
                raise NekoProfileError(f"invalid module ID: {module_id!r}")
            if module_id in seen_ids:
                raise NekoProfileError(f"duplicate module ID: {module_id}")
            if not isinstance(sheet, str) or not sheet or sheet in seen_sheets:
                raise NekoProfileError(f"invalid or duplicate worksheet for module {module_id}")
            if not isinstance(title, str) or not title.strip() or len(title) > 200:
                raise NekoProfileError(f"invalid title for module {module_id}")
            if category not in _CATEGORIES:
                raise NekoProfileError(f"invalid category for module {module_id}")
            if (
                not isinstance(vocabulary, list)
                or not 1 <= len(vocabulary) <= 16
                or any(not isinstance(token, str) or not token or len(token) > 64 for token in vocabulary)
                or len(set(vocabulary)) != len(vocabulary)
            ):
                raise NekoProfileError(f"invalid exact vocabulary for module {module_id}")
            if isinstance(record_count, bool) or not isinstance(record_count, int) or record_count < 1:
                raise NekoProfileError(f"invalid source record count for module {module_id}")
            expected_readiness = "catalog-only" if category == "language-adapter" else "not-an-executable-surface"
            if readiness != expected_readiness:
                raise NekoProfileError(f"invalid readiness declaration for module {module_id}")

            modules.append(NekoProfileModule(
                id=module_id,
                sheet=sheet,
                title=title.strip(),
                category=str(category),
                vocabulary=tuple(vocabulary),
                source_record_count=record_count,
                adapter_readiness=readiness,
            ))
            seen_ids.add(module_id)
            seen_sheets.add(sheet)

        expected_modules = source.get("module_worksheet_count")
        normalized_count = source.get("normalized_record_count")
        actual_records = sum(module.source_record_count for module in modules)
        if isinstance(expected_modules, bool) or expected_modules != len(modules):
            raise NekoProfileError("module worksheet count does not match the registry")
        if isinstance(normalized_count, bool) or normalized_count != actual_records:
            raise NekoProfileError("normalized source record count does not match the registry")
        if source.get("worksheet_count") != len(modules) + 1:
            raise NekoProfileError("the source workbook must contain its module sheets and one dashboard")

        self.version = REGISTRY_VERSION
        self.source = MappingProxyType(dict(source))
        self.language = MappingProxyType(dict(language))
        self.semantic_families = tuple(document.get("semantic_families", ()))
        self.source_levels = tuple(document.get("source_levels", ()))
        self.source_status_labels = tuple(document.get("source_status_labels", ()))
        self.illustrative_metrics = MappingProxyType(dict(document.get("illustrative_metrics", {})))
        self.abi_template = MappingProxyType(dict(document.get("abi_template", {})))
        self.modules = tuple(modules)
        self._by_id = MappingProxyType({module.id: module for module in modules})

    @classmethod
    def load(cls, path: str | Path | None = None) -> "NekoProfileRegistry":
        registry_path = Path(path) if path is not None else Path(__file__).with_name("neko_profiles.v1.json")
        try:
            with registry_path.open("r", encoding="utf-8") as stream:
                document = json.load(stream)
        except OSError as error:
            raise NekoProfileError(f"cannot read registry {registry_path}: {error}") from error
        except json.JSONDecodeError as error:
            raise NekoProfileError(f"registry JSON is invalid at line {error.lineno}: {error.msg}") from error
        return cls(document)

    def get(self, module_id: str) -> NekoProfileModule:
        try:
            return self._by_id[module_id]
        except KeyError as error:
            raise NekoUnknownModuleError(f"unknown NEKO profile catalog module: {module_id}") from error

    def list_modules(self, category: str | None = None) -> tuple[NekoProfileModule, ...]:
        if category is not None and category not in _CATEGORIES:
            raise NekoProfileError(f"unknown module category: {category}")
        if category is None:
            return self.modules
        return tuple(module for module in self.modules if module.category == category)

    def find_token(self, token: str) -> tuple[NekoProfileModule, ...]:
        """Find exact catalog occurrences; this does not grant grammar support."""
        if not isinstance(token, str) or not token:
            raise NekoProfileError("token lookup requires non-empty exact text")
        return tuple(module for module in self.modules if token in module.vocabulary)

    def adapter_modules(self) -> tuple[NekoProfileModule, ...]:
        """Return language families listed by the workbook, not available runtimes."""
        return self.list_modules("language-adapter")


class NekoEpochContext:
    """Staging-only view over Reaper's bounded epoch and transaction primitives."""

    __slots__ = ("_arena", "_transaction")

    def __init__(self, arena: EpochArena[object], transaction: RuntimeTransaction) -> None:
        self._arena = arena
        self._transaction = transaction

    @property
    def staged(self) -> Any:
        return self._transaction.staged

    def retain(self, value: object) -> object:
        """Keep a Python reference alive until this epoch closes (not native zero-copy)."""
        return self._arena.retain(value)

    def patch(self, path: Iterable[str | int], value: Any) -> "NekoEpochContext":
        self._transaction.patch(path, value)
        return self

    def bind(self, name: str, value: Any) -> "NekoEpochContext":
        self._transaction.rebind(name, value)
        return self


@dataclass(frozen=True, slots=True)
class NekoEpochReceipt:
    value: Any
    snapshot: Snapshot
    retained_objects: int
    released_objects: int
    epoch_generation: int


class NekoProfileExecution:
    """Run a bounded state transition with atomic commit or rollback."""

    @staticmethod
    def run_epoch(
        initial_state: Any,
        operation: Callable[[NekoEpochContext], Any],
        *,
        max_objects: int = 100_000,
        max_state_bytes: int = 4 * 1024 * 1024,
    ) -> NekoEpochReceipt:
        if not callable(operation):
            raise NekoProfileError("epoch operation must be callable")

        arena: EpochArena[object] = EpochArena(max_objects=max_objects)
        transaction = RuntimeTransaction(initial_state, max_bytes=max_state_bytes)
        context = NekoEpochContext(arena, transaction)
        try:
            value = operation(context)
            if not transaction.validate():
                raise NekoProfileError("staged transaction failed integrity validation")
            snapshot = transaction.sync()
            retained = arena.active_objects
            released = arena.close()
            return NekoEpochReceipt(
                value=value,
                snapshot=snapshot,
                retained_objects=retained,
                released_objects=released,
                epoch_generation=arena.generation,
            )
        except BaseException:
            transaction.rollback()
            raise
        finally:
            if not arena.closed:
                arena.close()


