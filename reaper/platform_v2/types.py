"""Structured type expressions and compatibility rules for Reaper Core v2."""

from __future__ import annotations

from dataclasses import dataclass
import re
from typing import Iterable


class TypeParseError(ValueError):
    """A malformed Reaper type expression."""


@dataclass(frozen=True, slots=True)
class TypeRef:
    name: str
    arguments: tuple["TypeRef", ...] = ()
    reference: bool = False
    mutable: bool = False

    def __post_init__(self) -> None:
        if not self.name or not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", self.name):
            raise TypeParseError(f"invalid type name: {self.name!r}")
        if self.mutable and not self.reference:
            raise TypeParseError("a mutable type must also be a reference")

    @property
    def is_generic(self) -> bool:
        return bool(self.arguments)

    @property
    def form(self) -> str:
        if self.reference:
            return "reference"
        return "generic" if self.arguments else "primitive"

    def as_dict(self) -> dict[str, object]:
        return {
            "form": self.form,
            "name": self.name,
            "arguments": [item.as_dict() for item in self.arguments],
            "mutable": self.mutable,
        }

    def __str__(self) -> str:
        if self.reference:
            prefix = "&mut " if self.mutable else "&"
            return prefix + str(TypeRef(self.name, self.arguments))
        if self.arguments:
            return self.name + "<" + ", ".join(map(str, self.arguments)) + ">"
        return self.name


class _TypeParser:
    def __init__(self, source: str) -> None:
        self.source = source
        self.index = 0

    def _skip_space(self) -> None:
        while self.index < len(self.source) and self.source[self.index].isspace():
            self.index += 1

    def _take(self, value: str) -> bool:
        self._skip_space()
        if self.source.startswith(value, self.index):
            self.index += len(value)
            return True
        return False

    def _name(self) -> str:
        self._skip_space()
        match = re.match(r"[A-Za-z_][A-Za-z0-9_]*", self.source[self.index:])
        if match is None:
            raise TypeParseError(f"expected a type name at offset {self.index}")
        self.index += len(match.group(0))
        return match.group(0)

    def parse_one(self) -> TypeRef:
        borrowed = self._take("&")
        mutable = False
        if borrowed:
            self._skip_space()
            if self.source.startswith("mut", self.index):
                boundary = self.index + 3
                if boundary == len(self.source) or self.source[boundary].isspace():
                    self.index = boundary
                    mutable = True
        name = self._name()
        arguments: list[TypeRef] = []
        opening = "<" if self._take("<") else ("[" if self._take("[") else "")
        if opening:
            closing = ">" if opening == "<" else "]"
            if self._take(closing):
                raise TypeParseError("generic type arguments cannot be empty")
            while True:
                arguments.append(self.parse_one())
                if self._take(","):
                    continue
                if not self._take(closing):
                    raise TypeParseError(f"expected {closing!r} after generic arguments")
                break
        return TypeRef(name, tuple(arguments), borrowed, mutable)

    def parse(self) -> TypeRef:
        value = self.parse_one()
        self._skip_space()
        if self.index != len(self.source):
            raise TypeParseError(f"unexpected type syntax at offset {self.index}")
        return value


def parse_type(source: str | TypeRef) -> TypeRef:
    """Parse both Reaper's angle-bracket and legacy square-bracket type forms."""
    if isinstance(source, TypeRef):
        return source
    if not isinstance(source, str) or not source.strip():
        raise TypeParseError("type expression must be non-empty text")
    return _TypeParser(source).parse()


PRIMITIVES = frozenset({
    "Any", "Nothing", "Unit", "Bool", "Int", "Float", "Number", "Text",
    "Bytes", "Resource", "Library", "Bridge", "i8", "u8", "i16", "u16",
    "i32", "u32", "i64", "u64", "isize", "usize",
})
CONSTRUCTORS = {
    "List": 1,
    "Map": 2,
    "Option": 1,
    "Result": 2,
    "Stream": 1,
    "Range": 1,
    "Union": 2,
    "Function": None,
}
NUMERIC = frozenset({
    "Int", "Float", "Number", "i8", "u8", "i16", "u16", "i32", "u32",
    "i64", "u64", "isize", "usize",
})
TRAITS = frozenset({"Numeric", "Copy", "Clone", "Eq", "Ord", "Display"})


class TypeSystem:
    """Deterministic type validation, assignability, unification and trait checks."""

    def __init__(
        self,
        declared_types: Iterable[str] = (),
        trait_impls: dict[str, Iterable[str]] | None = None,
    ) -> None:
        self.declared_types = frozenset(declared_types)
        self.trait_impls = {
            name: frozenset(traits)
            for name, traits in (trait_impls or {}).items()
        }

    def validate(
        self,
        expression: str | TypeRef,
        type_parameters: Iterable[str] = (),
    ) -> tuple[str, ...]:
        root = parse_type(expression)
        parameters = frozenset(type_parameters)
        errors: list[str] = []

        def visit(item: TypeRef) -> None:
            if item.reference:
                visit(TypeRef(item.name, item.arguments))
                return
            if item.name in parameters:
                if item.arguments:
                    errors.append(f"type parameter {item.name} cannot have type arguments")
                return
            arity = CONSTRUCTORS.get(item.name, "unknown")
            if arity == "unknown":
                if item.name not in PRIMITIVES and item.name not in self.declared_types:
                    errors.append(f"unknown type {item.name}")
            elif arity is not None and len(item.arguments) != arity:
                errors.append(f"{item.name} expects {arity} type argument(s), got {len(item.arguments)}")
            elif item.name == "Function" and len(item.arguments) < 1:
                errors.append("Function expects at least a return type argument")
            for argument in item.arguments:
                visit(argument)

        visit(root)
        return tuple(errors)

    def supports(self, type_name: str | TypeRef, trait: str) -> bool:
        item = parse_type(type_name)
        if trait not in TRAITS:
            return False
        if item.reference:
            return trait in {"Copy", "Clone"} and self.supports(
                TypeRef(item.name, item.arguments), trait
            )
        if trait == "Numeric":
            return item.name in NUMERIC and not item.arguments
        if trait == "Display":
            return item.name in PRIMITIVES and not item.arguments
        if trait in {"Copy", "Clone", "Eq", "Ord"}:
            primitive = item.name in PRIMITIVES and not item.arguments
            if primitive:
                return True
            return trait in self.trait_impls.get(str(item), frozenset())
        return False

    def assignable(self, expected: str | TypeRef, actual: str | TypeRef) -> bool:
        target = parse_type(expected)
        source = parse_type(actual)
        if target.name == "Any" or source.name == "Any":
            return True
        if target == source:
            return True
        if target.reference or source.reference:
            if target.reference and source.reference:
                same_value = self.assignable(
                    TypeRef(target.name, target.arguments),
                    TypeRef(source.name, source.arguments),
                )
                return same_value and (not target.mutable or source.mutable)
            return False
        if target.name == "Number" and source.name in NUMERIC:
            return not source.arguments
        if target.name == "Float" and source.name == "Int":
            return True
        if target.name == "Option" and source.name == "Nothing":
            return True
        if target.name == "Union":
            return any(self.assignable(choice, source) for choice in target.arguments)
        if source.name == "Union":
            return all(self.assignable(target, choice) for choice in source.arguments)
        if target.name != source.name or len(target.arguments) != len(source.arguments):
            return False
        if target.name in {"List", "Map", "Stream"}:
            return all(
                expected_arg.name == "Any" or expected_arg == actual_arg
                for expected_arg, actual_arg in zip(target.arguments, source.arguments)
            )
        return all(
            self.assignable(expected_arg, actual_arg)
            for expected_arg, actual_arg in zip(target.arguments, source.arguments)
        )

    def unify(self, left: str | TypeRef, right: str | TypeRef) -> TypeRef:
        first = parse_type(left)
        second = parse_type(right)
        if first == second:
            return first
        if first.name == "Any" or second.name == "Any":
            return TypeRef("Any")
        if first.name in NUMERIC and second.name in NUMERIC:
            return TypeRef("Float" if "Float" in {first.name, second.name} else "Number")
        if first.name == "Nothing":
            return TypeRef("Option", (second,))
        if second.name == "Nothing":
            return TypeRef("Option", (first,))
        if first.name == second.name and len(first.arguments) == len(second.arguments):
            return TypeRef(
                first.name,
                tuple(self.unify(a, b) for a, b in zip(first.arguments, second.arguments)),
            )
        return TypeRef("Union", tuple(sorted((first, second), key=str)))
