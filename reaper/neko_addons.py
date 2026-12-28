"""NEKO polyglot add-on profile integration for the canonical Reaper runtime.

The workbook is treated as a versioned catalog, not as proof that every
listed backend, SLA, ABI symbol or source construct is executable.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from dataclasses import dataclass
from pathlib import Path
from types import MappingProxyType
from typing import Any, Callable, Iterable, Mapping

from reaper.epoch import EpochArena
from reaper.transactions import RuntimeTransaction, Snapshot


SCHEMA_ID = "reaper.neko-polyglot-addon.v1"
REGISTRY_VERSION = "2027.4"
_CANONICAL_LANGUAGE = "Reaper"
_CANONICAL_OPERATOR = "::"
_SPREADSHEET_OPERATOR = "~>"
_CATEGORIES = frozenset({"core-runtime", "language-adapter", "runtime-domain"})
_MODULE_ID = re.compile(r"[a-z][a-z0-9_]{0,31}\Z")
_SHA256 = re.compile(r"[0-9a-f]{64}\Z")


class NekoAddonError(ValueError):
    """Invalid NEKO polyglot add-on registry or execution request."""


class NekoAddonUnknownModule(NekoAddonError):
    """A module ID is not present in the normalized catalog."""


@dataclass(frozen=True, slots=True)
class NekoAddonModule:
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


class NekoAddonRegistry:
    """Immutable, validated view of the NEKO polyglot add-on module catalog."""

    def __init__(self, document: Mapping[str, Any]) -> None:
        if not isinstance(document, Mapping):
            raise NekoAddonError("registry root must be an object")
        if document.get("schema") != SCHEMA_ID:
            raise NekoAddonError(f"unsupported registry schema: {document.get('schema')!r}")
        if document.get("version") != REGISTRY_VERSION:
            raise NekoAddonError(f"unsupported registry version: {document.get('version')!r}")

        addon = document.get("addon")
        if not isinstance(addon, Mapping):
            raise NekoAddonError("registry add-on descriptor must be an object")
        expected_addon = {
            "id": "polyglot-profile",
            "host": "NEKO",
            "api_version": 1,
            "activation": "explicit-only",
            "foreign_adapters": "catalog-only",
        }
        if any(addon.get(key) != value for key, value in expected_addon.items()):
            raise NekoAddonError("registry add-on descriptor does not match the NEKO host contract")

        source = document.get("source")
        language = document.get("language")
        if not isinstance(source, Mapping) or not isinstance(language, Mapping):
            raise NekoAddonError("registry source and language contracts must be objects")

        if language.get("canonical") != _CANONICAL_LANGUAGE:
            raise NekoAddonError("NEKO add-on must use the canonical Reaper language")
        if language.get("source_extension") != ".rpr":
            raise NekoAddonError("NEKO polyglot add-on source files must retain the .rpr extension")
        if language.get("canonical_flow_operator") != _CANONICAL_OPERATOR:
            raise NekoAddonError("NEKO polyglot add-on must preserve Reaper's canonical :: flow operator")
        if language.get("spreadsheet_flow_marker") != _SPREADSHEET_OPERATOR:
            raise NekoAddonError("spreadsheet flow marker does not match the source catalog")
        if language.get("spreadsheet_flow_marker_status") != "documentation-only; not a Reaper operator":
            raise NekoAddonError("the workbook's ~> marker must remain documentation-only")
        if language.get("bind_marker_status") != "catalog metadata; not a Reaper keyword or executable statement":
            raise NekoAddonError("bind! must remain catalog metadata until grammar and runtime support exist")

        digest = source.get("sha256")
        if not isinstance(digest, str) or not _SHA256.fullmatch(digest):
            raise NekoAddonError("source workbook SHA-256 is missing or malformed")

        raw_modules = document.get("modules")
        if not isinstance(raw_modules, list):
            raise NekoAddonError("modules must be an array")

        modules: list[NekoAddonModule] = []
        seen_ids: set[str] = set()
        seen_sheets: set[str] = set()
        for item in raw_modules:
            if not isinstance(item, Mapping):
                raise NekoAddonError("every module entry must be an object")
            module_id = item.get("id")
            sheet = item.get("sheet")
            title = item.get("title")
            category = item.get("category")
            vocabulary = item.get("vocabulary")
            record_count = item.get("source_record_count")
            readiness = item.get("adapter_readiness")

            if not isinstance(module_id, str) or not _MODULE_ID.fullmatch(module_id):
                raise NekoAddonError(f"invalid module ID: {module_id!r}")
            if module_id in seen_ids:
                raise NekoAddonError(f"duplicate module ID: {module_id}")
            if not isinstance(sheet, str) or not sheet or sheet in seen_sheets:
                raise NekoAddonError(f"invalid or duplicate worksheet for module {module_id}")
            if not isinstance(title, str) or not title.strip() or len(title) > 200:
                raise NekoAddonError(f"invalid title for module {module_id}")
            if category not in _CATEGORIES:
                raise NekoAddonError(f"invalid category for module {module_id}")
            if (
                not isinstance(vocabulary, list)
                or not 1 <= len(vocabulary) <= 16
                or any(not isinstance(token, str) or not token or len(token) > 64 for token in vocabulary)
                or len(set(vocabulary)) != len(vocabulary)
            ):
                raise NekoAddonError(f"invalid exact vocabulary for module {module_id}")
            if isinstance(record_count, bool) or not isinstance(record_count, int) or record_count < 1:
                raise NekoAddonError(f"invalid source record count for module {module_id}")
            expected_readiness = "catalog-only" if category == "language-adapter" else "not-an-executable-surface"
            if readiness != expected_readiness:
                raise NekoAddonError(f"invalid readiness declaration for module {module_id}")

            modules.append(NekoAddonModule(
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
            raise NekoAddonError("module worksheet count does not match the registry")
        if isinstance(normalized_count, bool) or normalized_count != actual_records:
            raise NekoAddonError("normalized source record count does not match the registry")
        if source.get("worksheet_count") != len(modules) + 1:
            raise NekoAddonError("the source workbook must contain its module sheets and one dashboard")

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
    def load(cls, path: str | Path | None = None) -> "NekoAddonRegistry":
        registry_path = Path(path) if path is not None else Path(__file__).with_name("neko_addon_registry.v1.json")
        try:
            with registry_path.open("r", encoding="utf-8") as stream:
                document = json.load(stream)
        except OSError as error:
            raise NekoAddonError(f"cannot read registry {registry_path}: {error}") from error
        except json.JSONDecodeError as error:
            raise NekoAddonError(f"registry JSON is invalid at line {error.lineno}: {error.msg}") from error
        return cls(document)

    def get(self, module_id: str) -> NekoAddonModule:
        try:
            return self._by_id[module_id]
        except KeyError as error:
            raise NekoAddonUnknownModule(f"unknown NEKO polyglot add-on module: {module_id}") from error

    def list_modules(self, category: str | None = None) -> tuple[NekoAddonModule, ...]:
        if category is not None and category not in _CATEGORIES:
            raise NekoAddonError(f"unknown module category: {category}")
        if category is None:
            return self.modules
        return tuple(module for module in self.modules if module.category == category)

    def find_token(self, token: str) -> tuple[NekoAddonModule, ...]:
        """Find exact catalog occurrences; this does not grant grammar support."""
        if not isinstance(token, str) or not token:
            raise NekoAddonError("token lookup requires non-empty exact text")
        return tuple(module for module in self.modules if token in module.vocabulary)

    def adapter_modules(self) -> tuple[NekoAddonModule, ...]:
        """Return language families listed by the workbook, not available runtimes."""
        return self.list_modules("language-adapter")


class NekoAddonEpochContext:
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

    def patch(self, path: Iterable[str | int], value: Any) -> "NekoAddonEpochContext":
        self._transaction.patch(path, value)
        return self

    def bind(self, name: str, value: Any) -> "NekoAddonEpochContext":
        self._transaction.rebind(name, value)
        return self


@dataclass(frozen=True, slots=True)
class NekoAddonEpochReceipt:
    value: Any
    snapshot: Snapshot
    retained_objects: int
    released_objects: int
    epoch_generation: int


class NekoAddonExecution:
    """Run a bounded state transition with atomic commit or rollback."""

    @staticmethod
    def run_epoch(
        initial_state: Any,
        operation: Callable[[NekoAddonEpochContext], Any],
        *,
        max_objects: int = 100_000,
        max_state_bytes: int = 4 * 1024 * 1024,
    ) -> NekoAddonEpochReceipt:
        if not callable(operation):
            raise NekoAddonError("epoch operation must be callable")

        arena: EpochArena[object] = EpochArena(max_objects=max_objects)
        transaction = RuntimeTransaction(initial_state, max_bytes=max_state_bytes)
        context = NekoAddonEpochContext(arena, transaction)
        try:
            value = operation(context)
            if not transaction.validate():
                raise NekoAddonError("staged transaction failed integrity validation")
            snapshot = transaction.sync()
            retained = arena.active_objects
            released = arena.close()
            return NekoAddonEpochReceipt(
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


def _module_json(module: NekoAddonModule) -> dict[str, Any]:
    return module.as_dict()


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper-neko addon",
        description="Inspect and validate Reaper's NEKO polyglot add-on polyglot add-on catalog.",
    )
    commands = parser.add_subparsers(dest="command", required=True)

    list_parser = commands.add_parser("list", help="list normalized modules")
    list_parser.add_argument("--category", choices=sorted(_CATEGORIES))
    list_parser.add_argument("--json", action="store_true", dest="as_json")

    show_parser = commands.add_parser("show", help="show one module")
    show_parser.add_argument("module_id")
    show_parser.add_argument("--json", action="store_true", dest="as_json")

    commands.add_parser("validate", help="validate the packaged registry contract")

    args = parser.parse_args(argv)
    try:
        registry = NekoAddonRegistry.load()
        if args.command == "validate":
            print(
                f"NEKO polyglot add-on {registry.version}: {len(registry.modules)} modules; "
                f"{len(registry.adapter_modules())} adapter families are catalog-only."
            )
            return 0
        if args.command == "list":
            modules = registry.list_modules(args.category)
            if args.as_json:
                print(json.dumps([_module_json(item) for item in modules], ensure_ascii=False, indent=2))
            else:
                for item in modules:
                    print(f"{item.id:>5}  [{item.category}]  {item.title}")
            return 0

        module = registry.get(args.module_id)
        if args.as_json:
            print(json.dumps(_module_json(module), ensure_ascii=False, indent=2))
        else:
            print(f"{module.title} ({module.id})")
            print(f"Worksheet: {module.sheet}")
            print(f"Category: {module.category}")
            print(f"Vocabulary: {', '.join(module.vocabulary)}")
            print(f"Readiness: {module.adapter_readiness}")
        return 0
    except NekoAddonError as error:
        print(f"reaper-neko addon: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
