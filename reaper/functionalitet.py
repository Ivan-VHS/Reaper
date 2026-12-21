"""First-class, declarative functionality extensions for the Reaper language.

Functionalitet descriptors model language capabilities without executing plugin
code or mutating the parser at runtime. A host/compiler adapter remains the
explicit boundary for installing executable syntax, semantic, type or backend
extensions.
"""
from __future__ import annotations

import json
import math
import re
from dataclasses import dataclass
from threading import RLock
from typing import Any, Mapping


FUNCTIONALITET_SCHEMA = "reaper.functionalitet/v1"
_MAX_NAME_CHARS = 128
_MAX_DESCRIPTION_CHARS = 2_000
_MAX_PARAMETER_DEPTH = 8
_MAX_PARAMETER_NODES = 4_096
_MAX_PARAMETER_ITEMS = 1_024
_MAX_PARAMETER_TEXT = 4_096

_NAME_RE = re.compile(r"^[a-z][a-z0-9_.-]{0,127}$")
_VERSION_RE = re.compile(r"^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(?:[-+][0-9A-Za-z.-]+)?$")


@dataclass(frozen=True, slots=True)
class FunctionalitetKind:
    """A stable category and its Russian-language meaning."""

    identifier: str
    title: str
    meaning: str
    stage: str


_FUNCTIONALITET_KINDS = (
    FunctionalitetKind("language_extension", "Изменитель функционалитета", "Языковое расширение", "integration"),
    FunctionalitetKind("capability_modifier", "Преобразователь функционалитета", "Модификатор возможностей языка", "capabilities"),
    FunctionalitetKind("functionality_extender", "Корректор функционалитета", "Расширитель функциональности языка", "capabilities"),
    FunctionalitetKind("language_mechanism", "Регулятор функционалитета", "Языковой функциональный механизм", "runtime"),
    FunctionalitetKind("syntax_extension", "Настройщик функционалитета", "Синтаксическое расширение", "syntax"),
    FunctionalitetKind("semantic_extension", "Уточнитель функционалитета", "Семантическое расширение", "semantics"),
    FunctionalitetKind("language_model_extension", "Модифицирующий элемент функционалитета", "Расширение языковой модели", "model"),
    FunctionalitetKind("language_system_modifier", "Преобразующий компонент функционалитета", "Модификатор языковой системы", "system"),
    FunctionalitetKind("expressive_extension", "Корректирующий элемент функционалитета", "Расширение выразительных средств", "syntax"),
    FunctionalitetKind("language_operator", "Регулирующий механизм функционалитета", "Языковой оператор", "syntax"),
    FunctionalitetKind("language_construct", "Настроечный параметр функционалитета", "Языковая конструкция", "syntax"),
    FunctionalitetKind("functional_extension", "Корректирующий параметр функционалитета", "Функциональное расширение языка", "compiler"),
    FunctionalitetKind("type_system_extension", "Трансформатор функционалитета", "Расширение системы типов", "types"),
    FunctionalitetKind("grammar_extension", "Преобразующий модуль функционалитета", "Расширение грамматики языка", "syntax"),
    FunctionalitetKind("language_transformation", "Расширитель функционалитета", "Механизм языковой трансформации", "compiler"),
    FunctionalitetKind("language_adapter", "Дополнение функционалитета", "Языковой адаптер", "interop"),
    FunctionalitetKind("semantic_modifier", "Надстройка функционалитета", "Модификатор семантики", "semantics"),
    FunctionalitetKind("compiler_capability_extension", "Настройка функционалитета", "Расширение компиляционных возможностей", "compiler"),
    FunctionalitetKind("language_core_extension", "Видоизменитель функционалитета", "Расширение языкового ядра", "core"),
    FunctionalitetKind("language_capability_overlay", "Адаптирующий компонент функционалитета", "Надстройка языковых возможностей", "capabilities"),
)

_KIND_BY_ALIAS: dict[str, str] = {}
for _kind in _FUNCTIONALITET_KINDS:
    for _alias in (_kind.identifier, _kind.title, _kind.meaning):
        _KIND_BY_ALIAS[_alias.casefold()] = _kind.identifier

_ALLOWED_FIELDS = frozenset({
    "schema", "name", "id", "kind", "category", "version", "description",
    "requires", "provides", "parameters", "enabled",
})


class FunctionalitetError(ValueError):
    """Invalid functionalitet descriptor or registry transition."""


def _checked_name(value: Any, label: str) -> str:
    if not isinstance(value, str):
        raise FunctionalitetError(f"{label} must be text")
    value = value.strip()
    if len(value) > _MAX_NAME_CHARS or not _NAME_RE.fullmatch(value):
        raise FunctionalitetError(
            f"{label} must match ^[a-z][a-z0-9_.-]{{0,127}}$"
        )
    return value


def normalize_functionalitet_kind(value: Any) -> str:
    if not isinstance(value, str):
        raise FunctionalitetError("kind must be text")
    normalized = _KIND_BY_ALIAS.get(value.strip().casefold())
    if normalized is None:
        allowed = ", ".join(item.identifier for item in _FUNCTIONALITET_KINDS)
        raise FunctionalitetError(f"unknown functionalitet kind {value!r}; expected one of: {allowed}")
    return normalized


def _copy_parameter_value(value: Any, *, depth: int, counter: list[int]) -> Any:
    counter[0] += 1
    if counter[0] > _MAX_PARAMETER_NODES:
        raise FunctionalitetError("parameters exceed the node limit")
    if depth > _MAX_PARAMETER_DEPTH:
        raise FunctionalitetError("parameters exceed the nesting limit")
    if value is None or isinstance(value, bool):
        return value
    if isinstance(value, int):
        return value
    if isinstance(value, float):
        if not math.isfinite(value):
            raise FunctionalitetError("parameters cannot contain non-finite numbers")
        return value
    if isinstance(value, str):
        if len(value) > _MAX_PARAMETER_TEXT:
            raise FunctionalitetError("parameter text exceeds the length limit")
        return value
    if isinstance(value, (list, tuple)):
        if len(value) > _MAX_PARAMETER_ITEMS:
            raise FunctionalitetError("parameter list exceeds the item limit")
        return [
            _copy_parameter_value(item, depth=depth + 1, counter=counter)
            for item in value
        ]
    if isinstance(value, Mapping):
        if len(value) > _MAX_PARAMETER_ITEMS:
            raise FunctionalitetError("parameter map exceeds the item limit")
        copied: dict[str, Any] = {}
        for key, item in value.items():
            if not isinstance(key, str) or not key or len(key) > _MAX_PARAMETER_TEXT:
                raise FunctionalitetError("parameter map keys must be non-empty text")
            copied[key] = _copy_parameter_value(
                item, depth=depth + 1, counter=counter
            )
        return copied
    raise FunctionalitetError(
        f"parameters must contain only JSON-compatible values, not {type(value).__name__}"
    )


def _string_list(value: Any, label: str) -> tuple[str, ...]:
    if value is None:
        return ()
    if not isinstance(value, (list, tuple)):
        raise FunctionalitetError(f"{label} must be a list of text values")
    if len(value) > _MAX_PARAMETER_ITEMS:
        raise FunctionalitetError(f"{label} exceeds the item limit")
    result: list[str] = []
    seen: set[str] = set()
    for item in value:
        checked = _checked_name(item, f"{label} entry")
        if checked in seen:
            raise FunctionalitetError(f"{label} contains duplicate value {checked!r}")
        seen.add(checked)
        result.append(checked)
    return tuple(result)


@dataclass(frozen=True, slots=True)
class FunctionalitetSpec:
    name: str
    kind: str
    version: str
    description: str
    requires: tuple[str, ...]
    provides: tuple[str, ...]
    parameters: Mapping[str, Any]
    requested_enabled: bool = False

    @classmethod
    def from_mapping(cls, value: Any) -> "FunctionalitetSpec":
        if not isinstance(value, Mapping):
            raise FunctionalitetError("functionalitet() expects a map descriptor")
        unknown = sorted(set(value) - _ALLOWED_FIELDS)
        if unknown:
            raise FunctionalitetError(
                "unknown descriptor field(s): " + ", ".join(str(item) for item in unknown)
            )
        schema = value.get("schema", FUNCTIONALITET_SCHEMA)
        if schema != FUNCTIONALITET_SCHEMA:
            raise FunctionalitetError(
                f"unsupported schema {schema!r}; expected {FUNCTIONALITET_SCHEMA!r}"
            )
        if "name" in value and "id" in value and value["name"] != value["id"]:
            raise FunctionalitetError("descriptor 'name' and 'id' must match when both are supplied")
        name = _checked_name(value.get("name", value.get("id")), "name")
        if "kind" in value and "category" in value:
            if normalize_functionalitet_kind(value["kind"]) != normalize_functionalitet_kind(value["category"]):
                raise FunctionalitetError("descriptor 'kind' and 'category' disagree")
        kind = normalize_functionalitet_kind(value.get("kind", value.get("category")))
        version = value.get("version", "1.0.0")
        if not isinstance(version, str) or not _VERSION_RE.fullmatch(version):
            raise FunctionalitetError("version must be semantic version text (for example, 1.0.0)")
        description = value.get("description", "")
        if not isinstance(description, str) or len(description) > _MAX_DESCRIPTION_CHARS:
            raise FunctionalitetError("description must be text within the configured length limit")
        requested_enabled = value.get("enabled", False)
        if not isinstance(requested_enabled, bool):
            raise FunctionalitetError("enabled must be true or false")
        requires = _string_list(value.get("requires", []), "requires")
        provides = _string_list(value.get("provides", []), "provides")
        if name in requires:
            raise FunctionalitetError("a functionalitet cannot require itself")
        parameters = value.get("parameters", {})
        if not isinstance(parameters, Mapping):
            raise FunctionalitetError("parameters must be a map")
        copied_parameters = _copy_parameter_value(
            parameters, depth=0, counter=[0]
        )
        try:
            # Keep the data model JSON-safe and independent of caller mutation.
            json.dumps(copied_parameters, ensure_ascii=False, allow_nan=False)
        except (TypeError, ValueError) as error:
            raise FunctionalitetError(f"parameters are not valid JSON data: {error}") from error
        return cls(
            name=name,
            kind=kind,
            version=version,
            description=description,
            requires=requires,
            provides=provides,
            parameters=copied_parameters,
            requested_enabled=requested_enabled,
        )

    def as_dict(self, *, enabled: bool | None = None) -> dict[str, Any]:
        parameters = json.loads(
            json.dumps(self.parameters, ensure_ascii=False, allow_nan=False)
        )
        return {
            "schema": FUNCTIONALITET_SCHEMA,
            "name": self.name,
            "kind": self.kind,
            "version": self.version,
            "description": self.description,
            "requires": list(self.requires),
            "provides": list(self.provides),
            "parameters": parameters,
            "enabled": self.requested_enabled if enabled is None else enabled,
        }


def build_functionalitet(value: Any) -> dict[str, Any]:
    """Validate and normalize a descriptor for use as an ordinary Reaper map."""
    return FunctionalitetSpec.from_mapping(value).as_dict()


def functionalitet_kinds() -> list[dict[str, str]]:
    """Return the canonical, stable category catalogue."""
    return [
        {
            "id": item.identifier,
            "title": item.title,
            "meaning": item.meaning,
            "stage": item.stage,
        }
        for item in _FUNCTIONALITET_KINDS
    ]


class FunctionalitetRegistry:
    """Per-interpreter registry with deterministic dependency activation."""

    def __init__(self, *, max_entries: int = 4_096) -> None:
        if isinstance(max_entries, bool) or not isinstance(max_entries, int) or max_entries < 1:
            raise ValueError("max_entries must be a positive integer")
        self.max_entries = min(max_entries, 4_096)
        self._items: dict[str, FunctionalitetSpec] = {}
        self._enabled: set[str] = set()
        self._lock = RLock()

    def register(self, value: Any) -> bool:
        spec = FunctionalitetSpec.from_mapping(value)
        with self._lock:
            if spec.name in self._items:
                raise FunctionalitetError(f"functionalitet already registered: {spec.name}")
            if len(self._items) >= self.max_entries:
                raise FunctionalitetError(
                    f"functionalitet registry limit ({self.max_entries}) exceeded"
                )
            self._items[spec.name] = spec
            try:
                self._check_cycles()
                if spec.requested_enabled:
                    self._enable_locked(spec.name)
            except Exception:
                self._items.pop(spec.name, None)
                self._enabled.discard(spec.name)
                raise
        return True

    def enable(self, name: Any) -> bool:
        checked = _checked_name(name, "name")
        with self._lock:
            self._enable_locked(checked)
        return True

    def _enable_locked(self, name: str) -> None:
        activation_order: list[str] = []
        visiting: set[str] = set()
        visited: set[str] = set()

        def collect(current: str) -> None:
            if current in self._enabled or current in visited:
                return
            if current in visiting:
                raise FunctionalitetError(f"functionalitet dependency cycle includes {current!r}")
            spec = self._items.get(current)
            if spec is None:
                raise FunctionalitetError(f"required functionalitet is not registered: {current}")
            visiting.add(current)
            for dependency in spec.requires:
                collect(dependency)
            visiting.remove(current)
            visited.add(current)
            activation_order.append(current)

        collect(name)
        self._enabled.update(activation_order)

    def disable(self, name: Any) -> bool:
        checked = _checked_name(name, "name")
        with self._lock:
            if checked not in self._items:
                raise FunctionalitetError(f"unknown functionalitet: {checked}")
            if checked not in self._enabled:
                return False
            dependents = [
                candidate for candidate in sorted(self._enabled)
                if candidate != checked and self._depends_on(candidate, checked, set())
            ]
            if dependents:
                raise FunctionalitetError(
                    f"cannot disable {checked!r}; enabled dependents require it: "
                    + ", ".join(dependents)
                )
            self._enabled.remove(checked)
        return True

    def _depends_on(self, candidate: str, target: str, visited: set[str]) -> bool:
        if candidate in visited:
            return False
        visited.add(candidate)
        spec = self._items.get(candidate)
        if spec is None:
            return False
        if target in spec.requires:
            return True
        return any(
            self._depends_on(dependency, target, visited)
            for dependency in spec.requires
        )

    def _check_cycles(self) -> None:
        visiting: set[str] = set()
        visited: set[str] = set()

        def visit(name: str) -> None:
            if name in visiting:
                raise FunctionalitetError(f"functionalitet dependency cycle includes {name!r}")
            if name in visited:
                return
            visiting.add(name)
            spec = self._items[name]
            for dependency in spec.requires:
                if dependency in self._items:
                    visit(dependency)
            visiting.remove(name)
            visited.add(name)

        for name in sorted(self._items):
            visit(name)

    def get(self, name: Any) -> dict[str, Any] | None:
        checked = _checked_name(name, "name")
        with self._lock:
            spec = self._items.get(checked)
            if spec is None:
                return None
            return spec.as_dict(enabled=checked in self._enabled)

    def list(self) -> list[dict[str, Any]]:
        with self._lock:
            return [
                self._items[name].as_dict(enabled=name in self._enabled)
                for name in sorted(self._items)
            ]

    def supports(self, name: Any, capability: Any) -> bool:
        checked = _checked_name(name, "name")
        provided = _checked_name(capability, "capability")
        with self._lock:
            spec = self._items.get(checked)
            return spec is not None and checked in self._enabled and provided in spec.provides

    def extend(self, base_name: Any, patch: Any) -> dict[str, Any]:
        checked = _checked_name(base_name, "base name")
        if not isinstance(patch, Mapping):
            raise FunctionalitetError("functionalitet_extend() expects a map patch")
        allowed_patch_fields = {
            "name", "id", "kind", "category", "version",
            "description", "requires", "provides", "parameters", "enabled",
        }
        unknown_patch_fields = sorted(set(patch) - allowed_patch_fields)
        if unknown_patch_fields:
            raise FunctionalitetError(
                "unknown extension patch field(s): "
                + ", ".join(str(item) for item in unknown_patch_fields)
            )
        if "name" in patch and "id" in patch and patch["name"] != patch["id"]:
            raise FunctionalitetError(
                "extension patch 'name' and 'id' must match"
            )
        if "kind" in patch and "category" in patch:
            if normalize_functionalitet_kind(patch["kind"]) != normalize_functionalitet_kind(
                patch["category"]
            ):
                raise FunctionalitetError(
                    "extension patch 'kind' and 'category' disagree"
                )
        with self._lock:
            base = self._items.get(checked)
            if base is None:
                raise FunctionalitetError(f"unknown base functionalitet: {checked}")
            inherited_parameters = json.loads(
                json.dumps(base.parameters, ensure_ascii=False, allow_nan=False)
            )
            patch_parameters = patch.get("parameters", {})
            if not isinstance(patch_parameters, Mapping):
                raise FunctionalitetError("parameters patch must be a map")
            inherited_parameters.update(
                _copy_parameter_value(patch_parameters, depth=0, counter=[0])
            )
            requires = list(base.requires)
            if checked not in requires:
                requires.append(checked)
            requires.extend(item for item in _string_list(patch.get("requires", []), "requires") if item not in requires)
            provides = list(base.provides)
            provides.extend(item for item in _string_list(patch.get("provides", []), "provides") if item not in provides)
            descriptor = {
                "name": patch.get("name", patch.get("id")),
                "kind": patch.get("kind", patch.get("category", base.kind)),
                "version": patch.get("version", base.version),
                "description": patch.get("description", base.description),
                "requires": requires,
                "provides": provides,
                "parameters": inherited_parameters,
                "enabled": patch.get("enabled", False),
            }
            return build_functionalitet(descriptor)


__all__ = [
    "FUNCTIONALITET_SCHEMA",
    "FunctionalitetError",
    "FunctionalitetKind",
    "FunctionalitetRegistry",
    "FunctionalitetSpec",
    "build_functionalitet",
    "functionalitet_kinds",
    "normalize_functionalitet_kind",
]
